#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import "Renderer.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

// Save the Metal output with the same channel order and color profile used
// in the live AppKit view. A basic screen saver build needs no video tools.
static bool writePNG(const std::vector<uint8_t>& pixels, int width, int height, const char *path) {
    auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
    auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,NULL);
    if(!dst) return false;
    auto provider=CGDataProviderCreateWithData(NULL,pixels.data(),pixels.size(),NULL);
    auto colors=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto image=CGImageCreate(width,height,8,32,width*4,colors,
        (CGBitmapInfo)kCGImageAlphaNoneSkipFirst | (CGBitmapInfo)kCGBitmapByteOrder32Little,
        provider,NULL,false,kCGRenderingIntentDefault);
    bool ok=false;
    if(image){
        CGImageDestinationAddImage(dst,image,NULL);
        ok=CGImageDestinationFinalize(dst);
        CGImageRelease(image);
    }
    CGColorSpaceRelease(colors);
    CGDataProviderRelease(provider);
    CFRelease(dst);
    return ok;
}

// Write tightly packed frames for the movie encoder or a single PNG.
int main(int argc, char **argv){
    @autoreleasepool {
        if (argc!=7 && argc!=8) {
            fprintf(stderr, "Usage: render RESOURCES WIDTH HEIGHT FPS START_SECONDS FRAME_COUNT [OUTPUT.png]\n");
            return 1;
        }
        int width=atoi(argv[2]), height=atoi(argv[3]), count=atoi(argv[6]);
        double fps=atof(argv[4]), start=atof(argv[5]);
        if(width<1 || width>16384 || height<1 || height>16384 || fps<=0 || count<1 ||
           (argc==8 && count!=1)) return 1;
        auto device=MTLCreateSystemDefaultDevice();
        auto directory=[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[1]] isDirectory:YES];
        auto engine=[[ATCelestialRenderer alloc] initWithDevice:device resources:directory];
        if(!engine) return 2;
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                              width:width height:height mipmapped:NO];
        desc.usage=MTLTextureUsageRenderTarget;
        desc.storageMode=MTLStorageModeShared;
        const int N=count==1 ? 1 : 3;
        id<MTLTexture> output[3];
        id<MTLCommandBuffer> commands[3];
        for(int k=0;k<N;k++) {
            output[k]=[device newTextureWithDescriptor:desc];
            if(!output[k]) return 2;
        }
        std::vector<uint8_t> pixels(4*width*height);
        double total=0;
        for(int i=0;i<count+N;i++) {
            @autoreleasepool {
                int k=i%N;
                if(i>=N) {
                    [commands[k] waitUntilCompleted];
                    if(commands[k].error){NSLog(@"Render error %@",commands[k].error);return 3;}
                    total+=commands[k].GPUEndTime-commands[k].GPUStartTime;
                    auto rect=MTLRegionMake2D(0,0,width,height);
                    [output[k] getBytes:pixels.data() bytesPerRow:4*width fromRegion:rect mipmapLevel:0];
                    if(argc==8) {
                        if(!writePNG(pixels,width,height,argv[7])) return 4;
                    } else if(fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size()) return 4;
                }
                if(i<count) {
                    commands[k]=[engine drawToTexture:output[k] atSeconds:start+i/fps looping:YES];
                    if(!commands[k]) return 3;
                    [commands[k] commit];
                }
            }
        }
        fprintf(stderr,"%d frames, %.2f ms GPU per frame\n",count,total*1000./count);
    }
    return 0;
}
