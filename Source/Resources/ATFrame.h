#ifndef __METAL_VERSION__
#include <simd/simd.h>
using simd::float4;
#endif

struct AtlasFrame {
    float4 canvas;      // half width, half height, canvas units per pixel, border drift
    float4 camera;      // monument x, y, magnification, parallax
    float4 phase;       // earth, lighting, sky and clockwork, in radians
    float4 orbit;       // orbital plane angle, radius, minor radius and sun longitude
    float4 stage;       // half-plate width, wing expansion, design midpoint and trim scale
};

struct AtlasLight {
    float4 point;       // projected location, core radius and glow radius
    float4 tint;        // RGB radiance, length of four-point glint
};
