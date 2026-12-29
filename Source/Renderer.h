#import <Metal/Metal.h>

@interface ATCelestialRenderer : NSObject
@property(nonatomic, readonly) id<MTLDevice> device;
- (instancetype)initWithDevice:(id<MTLDevice>)device resources:(NSURL *)directory;
- (id<MTLCommandBuffer>)drawToTexture:(id<MTLTexture>)texture
                           atSeconds:(double)seconds
                             looping:(BOOL)looping;
@end
