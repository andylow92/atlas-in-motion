// Take snapshots of the actual ScreenSaverView in an off-screen test window.
// A submitted Metal command alone says nothing about AppKit's visible pixels.
#import <ScreenSaver/ScreenSaver.h>
#import <QuartzCore/QuartzCore.h>
#include <cmath>
#include <cstdio>
#include <vector>

struct AtlasSnapshot {
    int w,h;
    double average, globe;
    std::vector<unsigned char> red;
};

static AtlasSnapshot capture(ScreenSaverView *view, NSString *path) {
    NSRect rect=view.bounds;
    NSBitmapImageRep *rep=[view bitmapImageRepForCachingDisplayInRect:rect];
    [view cacheDisplayInRect:rect toBitmapImageRep:rep];
    if(path) [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES];
    AtlasSnapshot result={int(rep.pixelsWide),int(rep.pixelsHigh),0,0,{}};
    int globePixels=0;
    for(int y=0;y<result.h;y+=2) for(int x=0;x<result.w;x+=2) {
        NSUInteger components[5]={};
        [rep getPixel:components atX:x y:y];
        unsigned char r=components[0];
        result.average+=r;
        result.red.push_back(r);
        if(fabs(x-result.w*.5)<result.w*.084 && fabs(y-result.h*.26)<result.h*.12) {
            result.globe+=r;
            globePixels++;
        }
    }
    result.average/=std::max(size_t(1),result.red.size());
    result.globe/=std::max(1,globePixels);
    return result;
}

static void waitFor(double seconds) {
    NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:seconds];
    while (deadline.timeIntervalSinceNow>0)
        @autoreleasepool {[[NSRunLoop mainRunLoop] runMode:NSDefaultRunLoopMode beforeDate:deadline];}
}

int main(int argc,char **argv){
    @autoreleasepool {
        if(argc<2 || argc>3) return 1;
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
        auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[1]] isDirectory:YES];
        auto bundle=[NSBundle bundleWithURL:url];
        Class klass=bundle.principalClass;
        if(!klass || ![klass isSubclassOfClass:ScreenSaverView.class]) return 2;
        int failures=0;
        for(int i=0;i<2;i++) @autoreleasepool {
            NSRect rect=i?NSMakeRect(0,0,320,200):NSScreen.mainScreen.frame;
            auto host=[[NSWindow alloc] initWithContentRect:rect styleMask:NSWindowStyleMaskBorderless
                            backing:NSBackingStoreBuffered defer:NO];
            host.alphaValue=0;
            host.ignoresMouseEvents=YES;
            host.releasedWhenClosed=NO;
            auto view=(ScreenSaverView *)[[klass alloc] initWithFrame:i?NSZeroRect:host.contentView.bounds isPreview:i];
            if(!view) return 3;
            auto path=[&](int n) -> NSString * {
                if(argc<3) return nil;
                return [NSString stringWithFormat:@"%s/%s-%d.png",argv[2],i?"small":"full",n];
            };
            [host.contentView addSubview:view];
            [host orderFront:nil];
            if(i) {
                [view startAnimation];
                [view setFrameSize:NSMakeSize(90,16)];
                waitFor(.1);
                [view setFrame:host.contentView.bounds];
            }
            AtlasSnapshot first=capture(view,path(0));
            if(!i) [view startAnimation];
            waitFor(.27);
            AtlasSnapshot a=capture(view,path(1));
            auto frames=[&](){return [[view valueForKey:@"framesDrawn"] unsignedIntegerValue];};
            NSUInteger before=frames();
            waitFor(.67);
            NSUInteger automatic=frames()-before;
            AtlasSnapshot b=capture(view,path(2));
            if(a.w!=b.w || a.h!=b.h || a.red.empty()) return 4;
            size_t changed=0,globeChanges=0;
            for(size_t j=0;j<a.red.size();j++) {
                if(abs(int(a.red[j])-int(b.red[j]))>15){
                    changed++;
                    int x=(j%((a.w+1)/2))*2,y=(j/((a.w+1)/2))*2;
                    if(fabs(x-a.w*.5)<a.w*.084 && fabs(y-a.h*.26)<a.h*.12) globeChanges++;
                }
            }
            double pct=100.*changed/a.red.size(), globePct=100.*globeChanges/(a.red.size()*.168*.24);
            printf("%s %dx%d, %lu automatic draws, first frame %.1f, red means %.1f/%.1f, globe %.1f/%.1f, changed pixels %.1f%% (globe %.1f%%)\n",
                   i?"Preview":"Display",a.w,a.h,(unsigned long)automatic,first.average,a.average,b.average,a.globe,b.globe,pct,globePct);
            if(!view.isAnimating || automatic<4 || first.average<9 || std::min(a.average,b.average)<9 ||
               std::min(a.globe,b.globe)<30 || pct<2 || globePct<8) failures++;
            if(!i) {
                // Change only the container's dimensions. The running saver
                // must track it and actually allocate the new backing size.
                const NSSize targets[]={{3024,1964},{3440,1440},{1800,2880},{5120,2880},{3840,2160}};
                CGFloat backing=host.backingScaleFactor;
                int n=3;
                for(auto target:targets) @autoreleasepool {
                    [host setContentSize:NSMakeSize(target.width/backing,target.height/backing)];
                    [host.contentView layoutSubtreeIfNeeded];
                    auto current=capture(view,path(n++));
                    int w=[[view valueForKey:@"width"] intValue];
                    int h=[[view valueForKey:@"height"] intValue];
                    printf("On resize: %dx%d in %dx%d, mean %.1f, globe %.1f\n",
                           w,h,current.w,current.h,current.average,current.globe);
                    if(w!=target.width || h!=target.height || current.w!=w || current.h!=h ||
                       current.average<8 || current.globe<23 || !NSEqualRects(view.frame,host.contentView.bounds))
                        failures++;
                }
            }
            [view stopAnimation];
            NSUInteger stopped=frames();
            waitFor(.13);
            if(view.isAnimating || frames()>stopped+1) failures++;
            [host close];
        }
        return failures?5:0;
    }
}
