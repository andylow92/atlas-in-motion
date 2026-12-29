#import <ScreenSaver/ScreenSaver.h>
#import <CoreVideo/CoreVideo.h>
#import <QuartzCore/QuartzCore.h>
#import <os/log.h>
#import "Renderer.h"
#include <algorithm>
#include <cmath>

// The screen saver host may take a bitmap snapshot of the view, including
// before startAnimation or after an initial layout with zero bounds. Draw
// the actual pixels in drawRect: so a separate Metal layer isn't required.
@interface ATInMotionScreenSaver : ScreenSaverView
@end

// The provider owns the buffer until Quartz is finished with its bytes, even
// when drawing into a deferred context. Only then can it return to the pool.
static void finishFrame(void *info, const void *, size_t) {
    auto pixels=static_cast<CVPixelBufferRef>(info);
    CVPixelBufferUnlockBaseAddress(pixels,kCVPixelBufferLock_ReadOnly);
    CVPixelBufferRelease(pixels);
}

@implementation ATInMotionScreenSaver {
    ATCelestialRenderer *_engine;
    CVMetalTextureCacheRef _textureCache;
    CVPixelBufferPoolRef _pool;
    CGColorSpaceRef _colors;
    size_t _width, _height;
    CFTimeInterval _started;
    NSUInteger _framesDrawn;
    NSImage *_poster;
    BOOL _reportedFailure;
}

- (instancetype)initWithFrame:(NSRect)frame isPreview:(BOOL)preview {
    if (!(self=[super initWithFrame:frame isPreview:preview])) return nil;
    NSBundle *bundle=[NSBundle bundleForClass:ATInMotionScreenSaver.class];
    _poster=[[NSImage alloc] initByReferencingURL:[bundle URLForResource:@"thumbnail@2x" withExtension:@"png"]];
    _colors=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    if(device && CVMetalTextureCacheCreate(NULL,NULL,device,NULL,&_textureCache)==kCVReturnSuccess)
        _engine=[[ATCelestialRenderer alloc] initWithDevice:device resources:bundle.resourceURL];
    self.animationTimeInterval=(preview || NSProcessInfo.processInfo.lowPowerModeEnabled) ? 1./30. : 1./60.;
    self.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    self.needsDisplay=YES;
    return self;
}

- (void)dealloc {
    if (_pool) CVPixelBufferPoolRelease(_pool);
    if (_textureCache) CFRelease(_textureCache);
    if (_colors) CGColorSpaceRelease(_colors);
}

- (void)startAnimation {
    _started=CACurrentMediaTime();
    _framesDrawn=0;
    [super startAnimation];
    self.needsDisplay=YES;
}

- (void)stopAnimation {
    [super stopAnimation];
    _started=0;
    if (_pool) {CVPixelBufferPoolRelease(_pool); _pool=NULL;}
    if (_textureCache) CVMetalTextureCacheFlush(_textureCache,0);
}

- (void)animateOneFrame {
    self.needsDisplay=YES;
}

- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    self.needsDisplay=YES;
}

- (void)viewDidMoveToSuperview {
    [super viewDidMoveToSuperview];
    if(self.superview && !NSIsEmptyRect(self.superview.bounds)) self.frame=self.superview.bounds;
    self.needsDisplay=YES;
}

- (void)resizeWithOldSuperviewSize:(NSSize)oldSize {
    if (self.superview) self.frame=self.superview.bounds;
    else [super resizeWithOldSuperviewSize:oldSize];
}

- (void)viewDidChangeBackingProperties {
    [super viewDidChangeBackingProperties];
    self.needsDisplay=YES;
}

- (BOOL)prepareWidth:(size_t)w height:(size_t)h {
    if (!_engine || !w || !h) return NO;
    if (_pool && w==_width && h==_height) return YES;
    if (_pool) {CVPixelBufferPoolRelease(_pool); _pool=NULL;}
    CVMetalTextureCacheFlush(_textureCache,0);
    NSDictionary *attrs=@{(id)kCVPixelBufferWidthKey:@(w), (id)kCVPixelBufferHeightKey:@(h),
        (id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
        (id)kCVPixelBufferMetalCompatibilityKey:@YES, (id)kCVPixelBufferIOSurfacePropertiesKey:@{}};
    if(CVPixelBufferPoolCreate(NULL,NULL,(__bridge CFDictionaryRef)attrs,&_pool)!=kCVReturnSuccess)
        return NO;
    _width=w; _height=h;
    return YES;
}

- (CGImageRef)makeFrameAt:(double)seconds CF_RETURNS_RETAINED {
    CVPixelBufferRef pixels=NULL;
    if(CVPixelBufferPoolCreatePixelBuffer(NULL,_pool,&pixels)!=kCVReturnSuccess) return NULL;
    CVMetalTextureRef wrapper=NULL;
    NSDictionary *usage=@{(id)kCVMetalTextureUsage:@(MTLTextureUsageRenderTarget)};
    CVReturn status=CVMetalTextureCacheCreateTextureFromImage(NULL,_textureCache,pixels,
            (__bridge CFDictionaryRef)usage,MTLPixelFormatBGRA8Unorm,_width,_height,0,&wrapper);
    if(status!=kCVReturnSuccess || !wrapper) {
        CVPixelBufferRelease(pixels);
        return NULL;
    }
    id<MTLTexture> tex=CVMetalTextureGetTexture(wrapper);
    id<MTLCommandBuffer> work=tex?[_engine drawToTexture:tex atSeconds:seconds looping:NO]:nil;
    [work commit];
    [work waitUntilCompleted];
    CFRelease(wrapper);
    if(work.status!=MTLCommandBufferStatusCompleted ||
       CVPixelBufferLockBaseAddress(pixels,kCVPixelBufferLock_ReadOnly)!=kCVReturnSuccess) {
        CVPixelBufferRelease(pixels);
        return NULL;
    }
    size_t row=CVPixelBufferGetBytesPerRow(pixels);
    void *base=CVPixelBufferGetBaseAddress(pixels);
    auto provider=CGDataProviderCreateWithData(pixels,base,row*_height,finishFrame);
    if(!provider) {finishFrame(pixels,base,row*_height);return NULL;}
    CGImageRef img=CGImageCreate(_width,_height,8,32,row,_colors,
        (CGBitmapInfo)kCGImageAlphaNoneSkipFirst | (CGBitmapInfo)kCGBitmapByteOrder32Little,
        provider,NULL,false,kCGRenderingIntentDefault);
    CGDataProviderRelease(provider);
    return img;
}

- (void)drawRect:(NSRect)dirty {
    NSRect rect=self.bounds;
    if(NSIsEmptyRect(rect)) return;
    auto ctx=NSGraphicsContext.currentContext.CGContext;
    if(!ctx) return;
    // Measure both axes on every display change. A point may represent
    // multiple pixels on Retina or in a scaled, remote host context.
    NSSize size=[self convertRectToBacking:rect].size;
    auto deviceRect=CGContextConvertRectToDeviceSpace(ctx,rect);
    size.width=std::max(size.width,CGRectGetWidth(deviceRect));
    size.height=std::max(size.height,CGRectGetHeight(deviceRect));
    double scale=std::min(1.,16384./std::max(1.,std::max(size.width,size.height)));
    size_t w=std::max(1L,lround(size.width*scale)), h=std::max(1L,lround(size.height*scale));
    double elapsed=_started?CACurrentMediaTime()-_started:0.;
    auto image=[self prepareWidth:w height:h]?[self makeFrameAt:elapsed]:NULL;
    if(!image) {
        if(!_reportedFailure) {
            os_log_error(OS_LOG_DEFAULT,"Atlas in Motion: render unavailable, using bundled artwork");
            _reportedFailure=YES;
        }
        CGFloat z=std::max(rect.size.width/_poster.size.width,rect.size.height/_poster.size.height);
        NSSize target=NSMakeSize(z*_poster.size.width,z*_poster.size.height);
        [_poster drawInRect:NSMakeRect(NSMidX(rect)-target.width/2.,NSMidY(rect)-target.height/2.,
                                      target.width,target.height)];
        return;
    }
    CGContextSaveGState(ctx);
    CGContextSetBlendMode(ctx,kCGBlendModeCopy);
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    if(self.isFlipped) {
        CGContextTranslateCTM(ctx,0,NSMinY(rect)+NSMaxY(rect));
        CGContextScaleCTM(ctx,1,-1);
    }
    CGContextDrawImage(ctx,NSRectToCGRect(rect),image);
    CGContextRestoreGState(ctx);
    CGImageRelease(image);
    _framesDrawn++;
    if(_framesDrawn==1 || _framesDrawn==45)
        os_log(OS_LOG_DEFAULT,"Atlas in Motion 1.3: painted frame %lu (%lux%lu) at %.3f seconds",
               (unsigned long)_framesDrawn,(unsigned long)w,(unsigned long)h,elapsed);
}
@end
