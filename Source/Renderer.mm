#import "Renderer.h"
#import <MetalKit/MetalKit.h>
#include "Resources/ATFrame.h"
#include <algorithm>
#include <cmath>
#include <vector>

using simd::float2;
using simd::float3;
using namespace simd;
static constexpr float tau=M_PI*2;

static AtlasFrame layout(int width, int height, double t, bool loop) {
    // All clocks close together in the movie. In the live saver each
    // element has its own period, so the complete composition keeps changing.
    auto phase = [=](double period) -> float {
        return float(tau * (fmod(t,loop ? 48.0 : period)/(loop ? 48.0 : period)));
    };
    float a=phase(48), b=phase(45.31), c=phase(43.37), d=phase(40.43);
    // Fit the sculpture vertically. Reflow the two wings independently
    // instead of squeezing the whole monument to fit a landscape rectangle.
    float px=std::max(1080.f/height,645.f/width);
    float halfWidth=width*.5f*px;
    float scale=1.105f+.019f*sinf(2*c+.23f);
    // Keep the crossing at the loop point gentle. The fastest part of the
    // camera move occurs halfway around, away from the first keyframe.
    float drift=std::clamp((halfWidth-330.f)*.074f,0.f,63.f);
    float x=(sinf(c)-.11f*sinf(2*c))*drift;
    float y=4.2f*sinf(2*c-.82f)+1.85f*sinf(3*c);
    float extent=std::floor((halfWidth-30.f-drift*1.04f)/1.125f);
    float wing=(extent-220.f)/440.f;
    return {{halfWidth,height*.5f*px,px,1.3f*sinf(c*3+.4f)},
            {x,y,scale,cosf(c)}, {a,b,c,d},
            {-.25f+.18f*sinf(d*2+.7f),260+11*sinf(d*3),58+21*cosf(d*3+.5f),8*d+.85f},
            {extent+8.f,wing,534.f,std::clamp(halfWidth/620.f,.63f,1.f)}};
}

#include "Lighting.h"
#include "Goldwork.h"

@implementation ATCelestialRenderer {
    id<MTLCommandQueue> _queue;
    id<MTLRenderPipelineState> _scene,_lights;
    id<MTLTexture> _stage,_figure,_map,_noise;
    float _plateWidth, _density;
    std::vector<AtlasLight> _points;
}
- (instancetype)initWithDevice:(id<MTLDevice>)device resources:(NSURL *)directory {
    if (!(self=[super init]) || !device) return nil;
    _device=device;
    _queue=[device newCommandQueue];
    auto file=[&](NSString *s) {return [directory URLByAppendingPathComponent:s];};
    auto source=[&](NSString *s) {
        return [NSString stringWithContentsOfURL:file(s) encoding:NSUTF8StringEncoding error:nil];
    };
    NSString *code=source(@"Atlas.metal"), *header=source(@"ATFrame.h");
    if (!code || !header) {NSLog(@"Atlas shader files missing at %@",directory);return nil;}
    code=[code stringByReplacingOccurrencesOfString:@"#include \"ATFrame.h\"" withString:header];
    NSError *err=nil;
    id<MTLLibrary> lib=[device newLibraryWithSource:code options:nil error:&err];
    if(!lib) {NSLog(@"Atlas shader error %@",err);return nil;}
    auto pipeline=[&](NSString *v,NSString *f,bool additive) {
        MTLRenderPipelineDescriptor *desc=[MTLRenderPipelineDescriptor new];
        desc.vertexFunction=[lib newFunctionWithName:v];
        desc.fragmentFunction=[lib newFunctionWithName:f];
        auto a=desc.colorAttachments[0];
        a.pixelFormat=MTLPixelFormatBGRA8Unorm;
        if(additive){
            a.blendingEnabled=YES;
            a.sourceRGBBlendFactor=MTLBlendFactorOne;
            a.destinationRGBBlendFactor=MTLBlendFactorOne;
            a.writeMask=MTLColorWriteMaskRed|MTLColorWriteMaskGreen|MTLColorWriteMaskBlue;
        }
        NSError *problem=nil;
        auto p=[device newRenderPipelineStateWithDescriptor:desc error:&problem];
        if(!p) NSLog(@"Atlas pipeline %@",problem);
        return p;
    };
    _scene=pipeline(@"canvasVertex",@"scene",false);
    _lights=pipeline(@"lightVertex",@"sparkle",true);
    if(!_scene || !_lights) return nil;
    auto loader=[[MTKTextureLoader alloc] initWithDevice:device];
    auto texture=[&](NSString *s) {
        NSError *problem=nil;
        auto tex=[loader newTextureWithContentsOfURL:file(s)
            options:@{MTKTextureLoaderOptionSRGB:@NO,MTKTextureLoaderOptionGenerateMipmaps:@YES,
                      MTKTextureLoaderOptionOrigin:MTKTextureLoaderOriginTopLeft}
            error:&problem];
        if(!tex) NSLog(@"Atlas texture %@",problem);
        return tex;
    };
    _map=texture(@"Geography.png");
    auto nd=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm
                                                width:512 height:512 mipmapped:YES];
    nd.storageMode=MTLStorageModeShared;
    _noise=[device newTextureWithDescriptor:nd];
    std::vector<uint8_t> v(512*512);
    uint32_t seed=307364;
    for(auto &k:v) {seed=1664525u*seed+1013904223u;k=seed>>24;}
    [_noise replaceRegion:MTLRegionMake2D(0,0,512,512) mipmapLevel:0 withBytes:v.data() bytesPerRow:512];
    auto command=[_queue commandBuffer];
    auto blit=[command blitCommandEncoder];
    [blit generateMipmapsForTexture:_noise];
    [blit endEncoding];
    [command commit];
    if (!_map || !_noise) return nil;
    _points.reserve(4800);
    return self;
}
- (id<MTLCommandBuffer>)drawToTexture:(id<MTLTexture>)texture
                           atSeconds:(double)seconds looping:(BOOL)looping {
    AtlasFrame f=layout((int)texture.width,(int)texture.height,seconds,looping);
    float density=std::max(1.5f,ceilf(1.82f/f.canvas.z*4.f)*.25f);
    if(!_figure || density!=_density) {
        _figure=atlasart::plate(_device,_queue,360,496,density*1.18,-180,300,0,true);
    }
    if(!_stage || density!=_density || _plateWidth!=f.stage.x){
        _stage=atlasart::plate(_device,_queue,f.stage.x,932,density,0,66,f.stage.y,false);
    }
    if(!_figure || !_stage) return nil;
    _plateWidth=f.stage.x; _density=density;
    lighting(f,_points);
    auto command=[_queue commandBuffer];
    MTLRenderPassDescriptor *pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture=texture;
    pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
    pass.colorAttachments[0].storeAction=MTLStoreActionStore;
    auto encoder=[command renderCommandEncoderWithDescriptor:pass];
    [encoder setRenderPipelineState:_scene];
    [encoder setFragmentTexture:_stage atIndex:0];
    [encoder setFragmentTexture:_map atIndex:1];
    [encoder setFragmentTexture:_noise atIndex:2];
    [encoder setFragmentTexture:_figure atIndex:3];
    [encoder setFragmentBytes:&f length:sizeof f atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    id<MTLBuffer> data=[_device newBufferWithBytes:_points.data() length:_points.size()*sizeof(AtlasLight)
                                      options:MTLResourceStorageModeShared];
    [encoder setRenderPipelineState:_lights];
    [encoder setVertexBuffer:data offset:0 atIndex:0];
    [encoder setVertexBytes:&f length:sizeof f atIndex:1];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4
             instanceCount:_points.size()];
    [encoder endEncoding];
    return command;
}
@end
