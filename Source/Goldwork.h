#pragma once
#import <CoreGraphics/CoreGraphics.h>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdlib>

// The original emblem is reconstructed in paths. The metal and enamel are
// painted separately from the animated lighting. These two small tiles are
// rasterized once at a density chosen for the current display.
namespace atlasart {
using RGB=std::array<CGFloat,4>;
inline RGB pigment(double level) {
    // From blue-black enamel through shaded brass to pale polished gold.
    static constexpr int palette[]={0x020815,0x0b1626,0x321f18,0x593219,0x804817,0xa36426,
         0xcb893d,0xe3aa54,0xf5c775,0xffe6a8,0xfff9e1,0xffffff};
    double x=std::clamp(level,0.,1.099)*10.;
    int i=int(x); x-=i;
    RGB out={0,0,0,1};
    for(int k=0;k<3;k++){
        int shift=16-8*k;
        out[k]=(((palette[i]>>shift)&255)*(1-x)+((palette[i+1]>>shift)&255)*x)/255.;
    }
    return out;
}

struct Pen {
    CGContextRef ctx;
    CGColorSpaceRef colors;
    Pen(CGContextRef canvas, CGColorSpaceRef space):ctx(canvas),colors(space) {
        CGContextSetFillColorSpace(ctx,space);
        CGContextSetStrokeColorSpace(ctx,space);
        CGContextSetLineJoin(ctx,kCGLineJoinMiter);
        CGContextSetMiterLimit(ctx,3.);
        CGContextSetAllowsAntialiasing(ctx,true);
        CGContextSetShouldAntialias(ctx,true);
    }
    void save(){CGContextSaveGState(ctx);}
    void restore(){CGContextRestoreGState(ctx);}
    void mirror(){CGContextScaleCTM(ctx,-1,1);}
    // Simple absolute path notation. Consecutive coordinates are connected
    // by straight segments unless prefixed with Q (quadratic) or C (cubic).
    void trace(const char *s){
        auto number=[&](){
            char *end=nullptr;
            double v=std::strtod(s,&end);
            assert(end!=s);
            s=end; return v;
        };
        auto point=[&](){ double x=number(),y=number();return CGPoint{x,y}; };
        CGContextBeginPath(ctx);
        CGPoint p=point();
        CGContextMoveToPoint(ctx,p.x,p.y);
        while(*s){
            if(*s==' '){s++;continue;}
            if(*s=='Q'){s++;auto a=point(),b=point();CGContextAddQuadCurveToPoint(ctx,a.x,a.y,b.x,b.y);}
            else if(*s=='C'){s++;auto a=point(),b=point(),c=point();CGContextAddCurveToPoint(ctx,a.x,a.y,b.x,b.y,c.x,c.y);}
            else {auto a=point();CGContextAddLineToPoint(ctx,a.x,a.y);}
        }
    }
    void stroke(double l,double w){
        auto c=pigment(l);
        CGContextSetStrokeColor(ctx,c.data());
        CGContextSetLineWidth(ctx,w);
        CGContextStrokePath(ctx);
    }
    void line(const char *s,double l,double w=.85){trace(s);stroke(l,w);}
    void rule(double x,double y,double X,double Y,double l,double w=.85){
        CGContextBeginPath(ctx);
        CGContextMoveToPoint(ctx,x,y);
        CGContextAddLineToPoint(ctx,X,Y);
        stroke(l,w);
    }
    void shade(double a,double b,int dir){
        auto c=pigment(a),d=pigment(b);
        if(a==b) {
            CGContextSetFillColor(ctx,c.data()); CGContextFillPath(ctx); return;
        }
        auto rect=CGContextGetPathBoundingBox(ctx);
        double x=CGRectGetMinX(rect),y=CGRectGetMinY(rect),X=CGRectGetMaxX(rect),Y=CGRectGetMaxY(rect);
        CGPoint p={x,y},q={X,Y};
        if(dir==1) q.y=y;
        if(dir==2) q.x=x;
        if(dir==3) {p.x=X;q.x=x;}
        CGFloat tones[]={c[0],c[1],c[2],1,d[0],d[1],d[2],1};
        auto g=CGGradientCreateWithColorComponents(colors,tones,nullptr,2);
        save();CGContextClip(ctx);
        CGContextDrawLinearGradient(ctx,g,p,q,kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);
        restore();CGGradientRelease(g);
    }
    void facet(const char *s,double a,double b,int dir=0){
        trace(s); CGContextClosePath(ctx);shade(a,b,dir);
    }
    void slab(double x,double y,double w,double h,double a,double b,int dir=2){
        CGContextBeginPath(ctx);
        CGContextAddRect(ctx,CGRectMake(x,y,w,h));shade(a,b,dir);
    }
    void disk(double x,double y,double r,double a,double b){
        CGContextBeginPath(ctx);
        CGContextAddEllipseInRect(ctx,CGRectMake(x-r,y-r,2*r,2*r));shade(a,b,0);
    }
};

// The angular hand, elbow and shoulder are built in one continuous shape
// to lock the contact with the rotating sphere at every pixel density.
inline void arm(Pen &p,bool right){
    p.save();
    if(right) p.mirror();
    double d=right?-.035:0.;
    p.facet("-18 505 Q-48 472 -81 467 Q-90 455 -114 455 -126 375 -130 365 -148 346 -152 324 -156 324 -157 337 -161 314 -165 318 -168 329 -168 352 -148 377 -156 470 -80 516 -66 527 -42 510",.062,.003);
    // Palm and individual folded fingers.
    p.facet("-168 352 -168 329 Q-166 309 -162 311 -161 351",.94,.39,1);
    p.facet("-162 311 Q-159 312 -159 324 -157 349 -161 351",.55,.18,1);
    p.line("-168 351 -168 329 Q-166 309 -162 311 -161 350",.99,.85);
    p.facet("-157 349 -157 324 Q-156 315 -153.8 318 -150 349",.97,.45,1);
    p.facet("-154 318 -151 322 -147 350 -152 348",.67,.22);
    p.line("-156.5 349 -157 324 Q-156 317 -154 318",.95,.72);
    p.facet("-168 352 -161 350 -145 374 -148 377",.35,.2);
    p.facet("-161 350 -155 349 -138 374 -145 375",.18,.025);
    p.facet("-155 349 Q-147 345 -134 358 Q-127 364 -125 375 -136 375",.89+d,.38,3);
    p.facet("-155 349 Q-147 345 -134 358 -142 355 -133 371",1.,.79);
    p.line("-168 352 -148 376 -126 374",.57,1.05);
    p.line("-155 349 -135 374",.98,.85);
    p.line("-161 350 -145 375",.47,.72);
    // Broad, cut edges on the forearm.
    p.facet("-145 377 -128 375 -115 456 -139 467 -156 470",.47,.2);
    p.facet("-145 377 -136 376 -139 464 -155 469",.98+d,.54+d,2);
    p.facet("-145 377 -139 464 -155 469 -151 416",.82,.50,2);
    p.facet("-135 376 -128 375 -115 456 -138 465",.55,.25,2);
    p.facet("-130 376 -125 376 -114 456 -120 457",.28,.13);
    p.line("-156 469 -145 377 -136 376 -139 465 -156 469",.89,1.28);
    p.line("-126 376 -115 456",.92,1.18);
    p.line("-145 378 -126 376",.94,.95);
    // Deltoid, triceps and biceps.
    p.facet("-139 466 Q-107 446 -85 465 -73 488",.94+d,.52,2);
    p.facet("-138 466 Q-112 448 -91 461 -109 460 -126 462",.98,.82);
    p.facet("-125 465 -103 463 -85 466 -75 486",.8+d,.51,3);
    p.facet("-139 466 -73 488 -65 500",.47,.19,2);
    p.facet("-156 470 -139 466 -63 502 -74 515",.02,.12);
    p.facet("-80 469 Q-42 472 -18 502 -63 499",.85+d,.43,0);
    p.facet("-80 469 -43 485 -63 499",.69,.41,2);
    p.facet("-43 485 -19 501 -63 499",.46,.24);
    p.facet("-80 469 Q-47 471 -23 497 -45 485",1.+d,.79,0);
    p.line("-156 470 -80 516",.61,.94);
    p.line("-139 466 Q-110 448 -85 465 -74 487 -139 466",.96+d,1.02);
    p.line("-81 469 -63 499 -19 502",.11,1.1);
    p.line("-80 469 -44 485 -22 499",.935,.84);
    p.line("-80 469 Q-43 472 -22 499",.95,1.05);
    p.restore();
}

inline void head(Pen &p){
    // The neck stays in the shoulder coordinate system. The face is drawn in
    // profile about the ear, so the cuts of the nose, mouth and eyelids keep
    // their proportions as the head tips back to look at the globe.
    p.facet("-23 498 Q-18 491 -20 470 -11 461 19 472 Q14 482 22 501 1 511",.13,.013,2);
    p.facet("-22 496 Q-17 489 -20 470 -13 474 -5 504",.69,.36,3);
    p.facet("-22 496 -15 485 -5 504",.93,.54,2);
    p.facet("-16 473 -9 474 -2 494 0 506 -5 503",.52,.23,1);
    p.facet("-12 476 -6 478 1 499 -2 504",.39,.14,2);
    p.facet("-6 480 14 480 5 488 0 501",.009,.12,3);
    p.facet("0 506 8 490 16 482 18 492 20 499",.41,.107,1);
    p.facet("5 502 15 485 13 497",.14,.043);
    p.facet("15 482 20 498 15 493",.68,.22);
    p.line("-23 497 Q-17 489 -20 475",.86,.97);
    p.line("-15 479 -13 487 -5 503",.96,.89);
    p.line("-22 497 0 508 8 491 16 481 Q18 493 21 498",.6,.89);
    p.save();
    CGContextTranslateCTM(p.ctx,-1,468.6);
    CGContextRotateCTM(p.ctx,-.64);
    CGContextScaleCTM(p.ctx,1.036,1.036);
    CGContextSetLineJoin(p.ctx,kCGLineJoinRound);
    CGContextSetLineCap(p.ctx,kCGLineCapRound);
    // Outer silhouette. A single cut from the forehead to the bridge, with
    // a small break at the glabella. The chin turns under into deep bronze.
    const char *contour="13 -21 Q16 -18 17.5 -11 Q18 -8 19 -6.8 Q19.3 -5.8 18.5 -4.7 "
        "Q18.6 -3.4 20.2 -.65 24.2 5.4 Q24.9 6.5 23.3 7 19 7.6 19 8.6 "
        "20.8 10.4 Q21.3 11.2 19.9 11.85 Q21 12.6 20.2 13.6 18.7 14.7 "
        "Q18.35 15.5 19.75 17.5 Q21.55 20 19 22 Q17 23.65 13.2 22.9 "
        "1 20 -6.6 17 Q-13 12 -16 3 -17 -16 -2 -23";
    p.facet(contour,.55,.18,2);
    p.save();p.trace(contour);CGContextClip(p.ctx);
    // Facets change from a cool dark temple to a gilded forehead and brow.
    p.facet("-10 -15 5 -25 17 -22 21 -4 5 -5 -5 1",.9,.46,2);
    p.facet("-3 -14 14 -21 19 -7 14 -10 8 -11",.99,.64,1);
    p.facet("14 -20 17 -19 20 -6 17 -7 12 -11",.95,.7);
    p.facet("-8 -9 -5 -15 5 -10 4 -5 -1 4 -7 6",.45,.17,3);
    p.facet("-6 -1 1 -8 4 -4 2 .8 -5 5",.65,.28,2);
    p.facet("-.5 -6 Q4 -10 11 -10 Q16 -10 19 -7 19 -4 6 -2",.98,.59,2);
    p.facet("1 -6 Q7 -11 15 -8.7 18.75 -6.8 13 -7.3 9 -7.3",.64,.26,2);
    p.line("1 -6.3 Q9 -11.9 17.9 -7.7",.98,.77);
    // The shadow of the superciliary ridge gives the small eye a clean
    // outline even at laptop preview sizes.
    p.facet(".9 -5.7 Q7 -8.4 14 -7.3 18.6 -5.8 16 -1.6 12 1 4 0",.012,.23,2);
    p.facet("3.6 -4.5 Q9.5 -6.25 14.8 -4.8 10.6 -4.2 5.5 -2",.58,.22,2);
    p.facet("5 -.8 Q10 -4.9 15.7 -4.5 15.1 -1.1 11 .5",.08,.005,2);
    p.facet("7.2 -1 Q10.8 -3.55 14.45 -3.45 13 -.75 11.3 -.35",.81,.42,2);
    p.facet("11.9 -3.2 14.6 -3.65 Q15 -.8 12.95 -.9 11.7 -1.6",.36,.055,2);
    p.line("6.9 -.95 Q10 -4.1 15 -3.85",.069,.66);
    p.disk(13.45,-2.61,.39,.99,.67);
    p.line("7.6 -.4 Q11 1.1 14.6 -1.05",.84,.53);
    // Bridge, triangular side plane, wing and recessed nostril.
    p.facet("16 -5.55 19 -6 25.5 6.5 19.5 6.7 15.1 4.7 15.1 .2",.84,.47,1);
    p.facet("17.8 -6.3 19.6 -7 25.5 5.9 22.4 5.25",1.01,.79,2);
    p.facet("17.8 -4.5 22.4 5.25 18 4.65 15.6 1.6",.79,.44,3);
    p.facet("14 3.2 17.65 2.85 20 5.45 17.9 6.8 13.7 5.6",.84,.44,2);
    p.facet("14.6 6.1 Q15.8 4.9 17.8 5.4 21.3 6.6 24.7 6 22 8 18.2 8.3",.14,.26,2);
    p.facet("14.8 6.4 Q16.4 4.6 19 6.4 17.8 6.6",.09,.009);
    p.line("14 5.85 Q15.6 2.6 19.15 5.8",.86,.58);
    p.line("18.3 -4.8 Q18.7 -3.1 20.1 -.7 24.15 5.6 22.8 6.2",1.,.88);
    // Cheekbone, hollow of the cheek and the masseter above the jaw.
    p.facet("-6 1 2 -2 7 0 12.5 .4 16 .3 13.9 4.9 9 10 3 12 -5 10",.77,.385,2);
    p.facet("-5 4 1 -.7 7 .1 13 .7 7 4",.98,.62,2);
    p.facet("-5 5 3 3.6 10 4.5 4.6 9 -1 11",.64,.31,2);
    p.facet("-4 5 -1 10 6 14 11 19 3 17 -7 14",.37,.17,1);
    p.facet("-.7 10 6.2 8.1 13.6 4.2 15 7 8.35 15.5",.49,.23,2);
    p.facet("-7 8 3 14 11.9 17.3 20.4 19 16 22.5 2 20 -5.8 17.4",.57,.19,2);
    p.facet("-9 10 -5 15 6 19 16 21.9 20 20.5 20 24 11 23.6 -8 18",.12,.025,2);
    p.line("-5.7 14.6 4.2 18.3 13.8 20.5",.64,.72);
    p.line("-4.6 3.3 1.1 -.5 5.3 -.2",.94,.76);
    p.line("-2.9 4.65 5.6 3.8 10.7 3",.81,.58);
    // A restrained closed mouth. Leave the dark lip separation unbroken.
    p.facet("13.5 5.5 18.8 7.8 20.7 10.2 14 10.6 11 11",.76,.39,3);
    p.facet("13.5 5.5 14.1 8.5 10.8 11 8.1 15",.26,.14);
    p.facet("18.4 7.5 20.8 10 16.8 9.5",.97,.57,1);
    p.facet("10 11.55 16.85 9.65 20.8 10 21 11.6 14 11.55",.56,.19,2);
    p.facet("9.8 11.7 Q13 10.4 16.5 11 21.8 11.25 20.4 12.7 15 12.5",.04,.015,2);
    p.facet("12.4 12.1 17.8 12.1 21.6 12.5 20.1 14.2 16.7 14.1",.96,.42,2);
    p.facet("12 12 15 14 21 13.7 18.7 15.6 13 16",.28,.071,2);
    p.facet("8.5 14 14 15.8 20 14.8 21.5 20.5 18 21 12.2 18.6",.74,.34,2);
    p.facet("14 16.1 19 15.25 21 18.9 17.9 19",.94,.58,2);
    p.line("15.2 9.7 18.3 9.45 20.4 10.45",.92,.52);
    p.line("16.3 12.38 20.1 12.7",.92,.52);
    p.restore();
    p.line("14 -19 Q16.1 -16.8 17.45 -11 Q18 -8 19 -6.8 18.5 -4.7",.97,.83);
    p.line("23.7 6.6 19 7.6 19.1 8.55 20.85 10.49",.76,.57);
    p.line("20 12.2 Q21 13.1 18.8 14.7 Q18.2 15.6 20 18 Q21.4 20.2 18.65 22.15",.88,.75);
    p.line("18.65 22.15 Q17 23.55 13.2 22.9 1 20 -6.6 17",.47,.66);

    // Swept, overlapping locks. A light ridge and a dark undercut define
    // each wave, with progressively shorter curves towards the nape.
    const char *hair="-9 1 Q-6.5 3 -5.9 6 -3.7 1.7 -3.5 -6 Q-2 -10 2 -10 "
        "Q7.5 -11 9.7 -16 Q14 -15.7 16.2 -20.6 Q20 -23 16.5 -25.9 "
        "Q13 -29 7 -27.8 Q2 -32 -6 -29.8 Q-11 -30.5 -16 -27.5 "
        "Q-22 -26 -24 -20 Q-29 -15 -27 -10 Q-31 -5 -27 0 Q-27 4.6 -24 7 "
        "Q-24 13 -18 13.6 Q-14.5 11 -13.1 8.4";
    p.facet(hair,.345,.034,2);
    p.facet("-26 -10 Q-23 -22 -12 -27 Q-3 -31 6 -27 Q-6 -26 -11 -17 -19 -12",.76,.23,2);
    p.facet("15 -24 Q5 -26 0 -18 Q-3 -13 -14 -12 Q-9 -16 -7 -21 Q3 -32 15 -24",.91,.37,2);
    p.facet("7 -27.8 Q18.8 -29.5 17.6 -22.8 Q14 -27 6.4 -23 Q2.5 -21 -2.6 -17 Q-1 -24 7 -27.8",1.,.57,2);
    p.facet("17 -24 Q18.5 -19 12.5 -17 Q8 -15 6.5 -18 10 -17.2 13.4 -19.2 Q14 -22.1 11 -22",.88,.27,2);
    p.facet("11.5 -22 Q9.4 -22 6.5 -17.2 Q1 -10 -10 -12.35 Q-4.1 -12.4 .3 -17.85 Q5 -23 11.5 -22",.81,.34,2);
    p.facet("3 -29 Q-6 -28 -11 -20 Q-15 -15 -23.6 -14.1 Q-19 -15 -15 -22 Q-9.2 -31 3 -29",.93,.42,2);
    p.facet("-9 -28 Q-16 -23 -18 -20 Q-25 -15 -27 -9 Q-27 -20 -19.2 -24.4",.84,.22,2);
    p.facet("-8.3 -18.4 Q-9.1 -13 -18 -10.3 Q-24 -8 -25 -.4 Q-27 -11 -18 -13 Q-13 -13.4 -8.3 -18.4",.65,.28,2);
    p.facet("-1 -11 Q-6.6 -10.4 -8 -2.2 Q-13 -3 -17 1.3 Q-15 -7 -8.8 -9",.68,.18,2);
    p.facet("-11 -10.5 Q-17 -9 -19 -2 Q-21.4 3 -25 3.5 Q-23.2 -8.6 -11 -10.5",.58,.18,2);
    p.facet("-16 -.9 Q-20 1 -20 5.2 Q-20 9.5 -23.8 8.4 Q-20 14 -17 7",.45,.12,2);
    p.line("-27 0 Q-31 -5 -27 -10 Q-29 -15 -24 -20 Q-21 -26.6 -16 -27.5 Q-11 -30.5 -6 -29.8 Q2 -32 7 -27.8 Q16 -29.9 17.6 -24.5",.965,1.);
    p.line("-21 -17 Q-16 -26 -9 -27.8",.94,.7);
    p.line("-19.5 -14 Q-14 -16 -10 -22 Q-4 -28 2 -28.5",.9,.87);
    p.line("-3 -18.4 Q4.5 -28.4 14 -26.2",1.,1.);
    p.line("-8.6 -12.5 Q-2.7 -13.5 2 -18.7 Q7 -24 13 -22.8",.95,.88);
    p.line("16 -24.4 Q17 -20 10.5 -18",.91,.75);
    p.line("-25 -4 Q-23 -11 -17.1 -11.8 Q-13 -12 -9 -16",.82,.8);
    p.line("-22 .4 Q-19 -6 -15 -8",.71,.8);
    p.line("-15 -.45 Q-10 -9.5 -3 -10.5",.82,.85);
    p.line("-27 -.1 Q-27 5 -24 7 Q-24 13 -18 13.65",.64,.76);
    p.line("-17 1.2 Q-20.2 4.5 -19 8",.61,.74);
    // Relief of the ear. The helix and the lobe follow different arcs.
    p.facet("-7 2 C-9 -2.2 -15.6 -2.2 -14.65 3.8 Q-13.6 9.6 -9.8 10.5 Q-7.5 11.4 -7.25 8",.83,.35,2);
    p.facet("-8 3 Q-10.5 -.55 -13.1 2 Q-14 4.1 -11.2 7.4 -10.3 5.7 -9.4 8.1 -7.7 6.9",.23,.06,2);
    p.line("-7.7 2 C-11 -2.6 -16 -1 -14 5 Q-12 10 -9.8 10",.91,.84);
    p.line("-12.8 3.1 Q-11 1.2 -9.2 4.2",.8,.75);
    p.line("-9.35 4.3 -10.9 5.25 -9.6 7.6 -8.2 7.5",.69,.71);
    p.restore();
}

inline void torso(Pen &p){
    p.facet("-82 510 -55 497 -21 499 0 508 32 499 63 495 81 516 59 556 37 587 42 633 -1 678 -47 650 -33 592 -59 557",.07,.008);
    for(int side=0;side<2;side++){
        p.save();
        if(side) p.mirror();
        double v=side?-.062:0.;
        p.facet("-80 516 -63 500 -60 534 -53 553",.27,.045);
        p.facet("-63 500 -29 502 0 509 0 534 -30 533",1.02+v,.62+v,2);
        p.facet("-63 500 -26 504 0 509 -30 531",1.01+v,.73+v);
        p.facet("-30 531 0 509 0 534",.74+v,.41+v,2);
        p.facet("-64 501 -31 533 -34 552 -63 521",.44,.15);
        p.facet("-31 533 0 535 -32 548",.25,.04);
        p.facet("-63 522 -34 551 -57 551",.58+v,.22);
        p.facet("-33 552 -1 540 -1 554 -25 563",.93+v,.56+v);
        p.facet("-55 554 -26 563 -25 574 -46 563",.38,.13);
        p.facet("-55 555 -28 560 -32 553",.16,.025);
        p.facet("-31 575 0 564 0 606 -34 593",.6+v,.27,2);
        p.facet("-32 575 -17 581 -16 599 -35 593",.87+v,.43);
        p.facet("-17 572 0 565 -1 602 -14 586",.46+v,.23);
        p.facet("-31 575 -17 572 -18 581",.43,.18);
        p.facet("-33 596 -17 602 -8 618 -4 640",.87+v,.26,2);
        p.facet("-17 602 0 610 -5 642 -13 625",.26,.04);
        p.line("-81 515 -58 555 -34 588",.57,1.03);
        p.line("-62 500 -30 531 0 534",.91+v,1.18);
        p.line("-62 500 -30 502 0 509 -30 531",1.016+v,.99);
        p.line("-64 521 -34 551",.86+v,1.);
        p.line("-34 552 -1 540 -1 554 -26 563",.89+v,.99);
        p.line("-56 555 -26 563",.69,.75);
        p.line("-35 593 -31 575 0 564",.95+v,1.06);
        p.line("-31 575 -17 582 -15 599",.82+v,.75);
        p.line("-35 593 -3 605",.12,1.15);
        p.restore();
    }
    p.line("0 509 0 536",.16,1.66);
    p.line(".8 509 .8 533",.93,.7);
    p.line("0 565 0 606",.07,1.28);
    p.facet("4 566 26 574 31 602 13 586",.29,.08);
    p.facet("0 606 25 598 12 625 -5 640",.04,.004);
}

inline void legs(Pen &p){
    // Lowered foot and the far shin, partly hidden by the supporting knee.
    p.facet("-146 769 -135 746 -111 736 -96 745 -58 726 -40 726 -3 766 -111 766 -142 781",.12,.01);
    p.facet("-141 761 -135 746 -111 736 -121 756",.96,.5,2);
    p.facet("-111 736 -96 745 -121 756",.54,.21,2);
    p.facet("-141 761 -135 746 -122 756 -130 765",.55,.18);
    p.facet("-144 765 -120 756 -119 765",.42,.13);
    p.facet("-141 768 -117 768 -141 782",.17,.08);
    p.facet("-101 752 Q-66 722 -43 726 -33 752",.92,.49,2);
    p.facet("-102 752 Q-78 732 -49 726 -62 735",1.,.72,1);
    p.facet("-101 752 Q-70 739 -46 741 -32 752",.48,.21,2);
    p.line("-142 760 -135 746 -111 736 -97 745",.93,1.22);
    p.line("-112 737 -121 756 -134 751",.88,1.11);
    p.line("-133 764 -119 756 -97 748",.66,.86);
    p.line("-103 752 Q-71 722 -44 726",1.,1.4);
    p.line("-100 751 Q-72 740 -45 741",.85,.88);
    p.line("-101 752 -35 753",.47,.76);
    p.line("-142 781 -146 769 -142 765 -119 765",.76,1.);
    p.line("-142 781 -112 767",.44,.95);
    // The foreshortened thigh on the left.
    p.facet("-32 592 Q-55 649 -50 687 -41 752 -34 765 -14 765 -1 748 15 676 -11 646 -14 600",.36,.055,2);
    p.facet("-32 594 -27 633 -42 621",.95,.58);
    p.facet("-32 594 -15 600 -24 613",.86,.51);
    p.facet("-25 614 -14 600 -12 641",.57,.22);
    p.facet("-43 623 -28 636 -48 687 Q-54 658 -43 623",.996,.53,2);
    p.facet("-28 636 -48 687 -40 752 -30 751",.53,.22,2);
    p.facet("-28 636 -7 653 -28 712",.63,.32,2);
    p.facet("-28 712 -7 652 -18 750 -30 763",.29,.115,2);
    p.facet("-6 654 15 674 1 733 -14 765 -21 765",.09,.01);
    p.line("-32 594 Q-56 650 -48 694 -40 753 -31 752 -28 636",.83,1.13);
    p.line("-34 597 -23 615 -11 646",.92,.98);
    p.line("-42 622 -7 651 -16 744 -20 760",.79,1.05);
    p.line("-48 687 -29 636",1.,1.18);
    p.line("14 678 1 733 -14 765 -29 765 -40 752",.54,1.1);
    // Raised knee, long diagonal quadriceps and planted foot.
    p.facet("-10 644 Q33 583 111 587 125 599 Q118 657 68 745 101 766 36 766 48 721 Q38 690 49 659 14 678 -7 656",.11,.008);
    p.facet("-10 648 -1 614 28 601",.58,.22,2);
    p.facet("-8 648 23 602 Q64 583 111 587 95 598",.99,.51,2);
    p.facet("-3 638 Q36 601 110 588 81 605 -8 649",.80,.4);
    p.facet("19 608 Q55 585 108 588 72 595 49 600",1.,.77,2);
    p.facet("-8 649 78 605 6 669",.49,.20,3);
    p.facet("-5 649 76 607 30 635",.36,.15,2);
    p.facet("6 669 79 604 96 598 64 631",.37,.093,2);
    p.line("-8 641 22 603 Q64 583 111 587",.975,1.24);
    p.line("-8 650 Q40 621 97 598",.955,1.45);
    p.line("6 669 76 606",.78,1.12);
    p.line("6 669 -8 651",.72,1.);
    p.line("14 678 52 660",.39,.89);
    p.facet("95 598 111 587 125 599 109 603 100 618 92 615",.95,.44,2);
    p.facet("98 599 111 587 112 603",.99,.66,1);
    p.facet("111 587 125 599 112 603",.83,.48,1);
    p.facet("110 604 125 599 117 635 101 618",.40,.12);
    p.facet("92 616 Q32 640 52 725 59 746 84 651",.85,.24);
    p.facet("92 616 Q32 640 52 725 Q60 666 92 616",.93,.36,2);
    p.facet("92 616 101 620 79 689 59 746 53 725",.55,.17,2);
    p.facet("101 619 118 628 68 745 59 746",.15,.015);
    p.facet("118 628 Q105 688 68 744 93 680",.59,.23,1);
    p.line("95 598 111 587 125 599 109 603 101 619 92 616 97 598",.9,1.15);
    p.line("93 616 Q32 640 52 725 59 746 101 619",.82,1.1);
    p.line("92 616 Q61 668 53 725",.975,1.23);
    p.line("125 600 Q117 658 68 745",.68,1.1);
    p.facet("37 752 69 745 101 765 66 765",.61,.14,2);
    p.facet("48 750 69 745 101 765",.96,.65,2);
    p.facet("37 752 48 721 54 747",.49,.23);
    p.line("37 766 48 723",.70,1.2);
    p.line("37 766 100 766",.41,.84);
    p.line("37 752 69 745 101 765 48 750",.97,1.20);
}

inline void sculpt(Pen &p){
    arm(p,false);arm(p,true);
    head(p);torso(p);legs(p);
}

// One wing of the skyline. Keep widths of the engraved edges constant as
// the towers spread or fold together to fit the available space.
inline void architecture(Pen &p,float wing){
    auto X=[=](double x){return x<220?x:220+(x-220)*wing;};
    bool slim=wing<.50, compact=wing<.24;
    double end=X(660);
    // Shadowed central niche and its gilded archivolt.
    p.facet("-4 84 Q102 84 162 156 Q216 218 216 301 216 800 -4 800",.11,.008,2);
    p.facet("-4 99 Q101 99 154 170 Q206 236 206 309 206 795 -4 795",.07,.011,2);
    // Narrow flutes fan out from behind the shoulders. Keep the area
    // immediately behind the profile dark to preserve the silhouette.
    for(int i=1;i<14;i++){
        double x=i*14.75;
        double top=526.-i*12.;
        p.slab(x-9.,top+7.,9.,768-top,.127,.039,1);
        p.rule(x,top,x,779,.214,.79);
        p.rule(x+.9,top,x+.9,776,.045,1.);
        p.rule(x,top,x-14.75,top+12.,.355,.84);
        p.rule(x,top+3.,x-14.75,top+15.,.26,.73);
        if(i>2) {
            p.rule(x-2.8,top+5.7,x-2.8,top+20.,.29,.88);
            p.rule(x-5.8,top+9.,x-5.8,top+27.,.215,.71);
        }
    }
    auto arch=[&](double r,double tone,double w){
        constexpr double k=.55228474983;
        CGContextBeginPath(p.ctx);
        CGContextMoveToPoint(p.ctx,-4,303-r);
        CGContextAddLineToPoint(p.ctx,0,303-r);
        CGContextAddCurveToPoint(p.ctx,k*r,303-r,r,303-r*k,r,303);
        CGContextAddLineToPoint(p.ctx,r,356);
        p.stroke(tone,w);
    };
    arch(218,.70,1.35);arch(214,.2,.7);arch(209,.40,9.);
    arch(211,.61,4.6);arch(213,.96,.96);arch(209,.78,.85);
    arch(204.5,.87,1.2);arch(199,.41,.62);
    // Vertical fins around the central statue.
    for(int i=0;i<4;i++){
        double left=129+15.5*i, h=638.-i*43;
        p.slab(left,h,10,794-h,.29,.12,2);
        p.slab(left+3,h,6,794-h,.11,.015,2);
        p.rule(left,h,left,791,.5,1.05);
        p.rule(left,h,left+10,h-9,.74,1.);
        p.rule(left+10,h-9,left+10,791,.34,.8);
    }
    // Projected columns, with a bright shoulder and fluted inset.
    auto pillar=[&](double l,double r,double top,double foot,double sheen){
        double w=r-l;
        if(w<2) return;
        p.slab(l,top,w,foot-top,sheen,.21,2);
        p.slab(l,top,w*.18,foot-top,.61,.26,2);
        p.slab(l+.77*w,top,w*.23,foot-top,.255,.088,2);
        p.rule(l,top,l,foot,.81,1.1);p.rule(r,top,r,foot,.55,.88);
        p.rule(l,top,r,top,.97,1.08);p.rule(l+.77*w,top,l+.77*w,foot,.69,.8);
        p.rule(l,top+3,r,top+3,.29,.8);
        int n=int(w*.5/4);
        for(int i=0;i<n;i++){
            double x=l+w*(.23+.46*(i+.5)/n);
            p.rule(x,top+11,x,foot-8,.30,.67);
            p.rule(x+.63,top+11,x+.63,foot-8,.58,.53);
        }
        if(w>11.) {
            // Alternating glossy and satin planes on the crown and plinth.
            for(double v:{top+6.5,foot-24.}) {
                p.slab(l+.45,v-.8,w-.9,4.2,.27,.095,2);
                p.rule(l,v-.8,r,v-.8,.93,.8);
                p.rule(l,v+3.6,r,v+3.6,.69,.66);
                p.slab(l+.45,v+4,w-.9,2.2,.78,.26,2);
            }
            for(double u:{.05,.14,.78,.88}) {
                p.slab(l+w*u,top+13,.93,foot-top-38,.91-u*.4,.26,2);
                p.slab(l+w*u+.96,top+13,.74,foot-top-38,.31,.16,2);
            }
            if(w>19.) {
                double mid=l+.475*w;
                for(int i=0;i<3;i++) {
                    double y=top+18+i*5., span=(.23-.04*i)*w;
                    p.rule(mid-span,y,mid,y+span*1.6,.33,1.77);
                    p.rule(mid+span,y,mid,y+span*1.6,.31,1.77);
                    p.rule(mid-span,y-.9,mid,y+span*1.6-.9,.91,.72);
                    p.rule(mid+span,y-.9,mid,y+span*1.6-.9,.85,.72);
                }
                p.slab(mid-.92,top+35.,1.84,foot-top-73.,.27,.14,2);
                p.slab(mid-.98,top+35.,.75,foot-top-73.,.87,.41,2);
            }
        }
    };
    pillar(202,X(232),327,802,.61);
    p.facet("202 315 217 319 217 326 202 326",.91,.54);
    p.line("202 326 202 315 217 319 217 326",.97,1);
    if(!compact){
        pillar(X(241),X(249),371,801,.23);
        pillar(X(251),X(277),418,801,.52);
        if(!slim) pillar(X(282),X(294),533,801,.24);
    }
    if(!slim) {
        // A second skyline, seen through the gaps between the nearer towers.
        // Its narrower lights and lower contrast keep it at the horizon.
        uint32_t seed=41735;
        auto random=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.;};
        for(double q=292;q<637;) {
            double w=6+random()*11;
            double l=X(q),r=X(q+w),mid=(l+r)*.5;
            double reach=1.-(q-290.)/351.;
            double top=844-(47+134*reach)*(.18+.82*random());
            double base=860;
            p.slab(l,top,r-l,base-top,.123,.032,2);
            p.slab(l,top,(r-l)*.18,base-top,.27,.12,2);
            p.rule(l,top,r,top,.384,.74);
            if(random()<.67) {
                double tip=top-random()*16-2.;
                p.slab(l+1.4,tip,r-l-2.8,top-tip,.152,.066,1);
                p.rule(l+1.4,tip,r-1.4,tip,.36,.78);
                p.rule(mid,tip,mid,tip-random()*18,.35,.65);
            }
            for(double x=l+3.1;x<r-1.;x+=3.8) {
                double tone=random()>.36?.39:.18;
                for(double y=top+4.;y<base-4.;y+=4.3)
                    if(random()>.46) p.slab(x,y,1.3,1.75,tone,tone);
            }
            q+=w+random()*3.;
        }
    }
    auto tower=[&](double l,double r,double t,double y,bool spire=false){
        l=X(l);r=X(r);
        double w=r-l, mid=(l+r)*.5;
        if(w<3) return;
        // Stepped pediment. The width follows the display, while its vertical
        // setbacks, brass string courses, and lamps retain their proportions.
        if(w>9.) {
            for(int i=1;i<=(spire?3:2);i++) {
                double half=w*(.5-.105*i);
                double top=t-i*(spire?9.:5.);
                p.slab(mid-half,top,2*half,t-top-(i-1)*(spire?9.:5.),.27,.065,1);
                p.rule(mid-half,top,mid+half,top,.56-.033*i,.97);
                p.rule(mid-half,top,mid-half,top+(spire?9.:5.),.46,1.);
                for(int j=-1;j<2;j++)
                    p.rule(mid+j*half*.43,top+1.5,mid+j*half*.43,top+(spire?8.:4.),.48-.12*j,.64);
            }
            if(spire) {
                double cut=w*.18;
                p.save();CGContextTranslateCTM(p.ctx,mid,t-27.);
                CGContextScaleCTM(p.ctx,cut/6.,1.);
                p.facet("-6 0 -3 -12 0 -21 0 0",.85,.29,1);
                p.facet("6 0 3 -12 0 -21 0 0",.37,.11,1);
                p.line("-6 0 -3 -12 0 -21 0 -32",.87,.74);
                p.rule(0,-21,0,0,.79,1.);
                p.disk(0,-32,1.56,1.,.51);
                p.restore();
            }
        }
        p.slab(l,t,w,y-t,.21,.03,2);
        p.slab(l,t,w*.18,y-t,.55,.105,2);
        p.slab(l+w*.81,t,w*.19,y-t,.225,.043,2);
        p.slab(l+w*.18,t,w*.63,y-t,.122,.017,2);
        p.rule(l,t,l,y,.61,.97);p.rule(r,t,r,y,.36,.84);
        p.rule(l,t,r,t,.74,1.05);
        if(w>8) {
            for(double u:{.17,.82}) {
                double x=l+w*u;
                p.rule(x,t+2,x,y,u<.5?.47:.29,.86);
                p.rule(x,t+2,x,t+15,.71,.83);
            }
            p.rule(l+.85,t+2.7,r-.85,t+2.7,.54,.88);
            p.rule(l+.85,t+6.6,r-.85,t+6.6,.24,.64);
        }
        if(w>12){
            uint32_t seed=int(t*93);
            auto chosen=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.;};
            int bays=std::min(7,std::max(1,int(w*.62/4.7)));
            double width=w*.61/bays;
            for(int j=0;j<bays;j++){
                double x=l+.195*w+width*j;
                if(j) p.rule(x,t+7,x,y,.245,.68);
                p.slab(x+width*.29,t+5,width*.42,9,.70,.28,2);
                for(double h=t+16;h<y-5.8;h+=6.4){
                    double tone=chosen()>.58 ? .36+.29*chosen() : .126+.069*chosen();
                    p.slab(x+width*.3,h,width*.4,3.8,tone,tone);
                }
            }
        }
        // Three fins catch light at different heights on the upper facade.
        if(w>22. && spire) {
            for(int j=-1;j<=1;j++){
                double x=mid+j*w*.185;
                double length=(y-t)*(.41-.09*abs(j));
                p.slab(x-1.3,t-10,2.6,length,.68,.161,2);
                p.rule(x-1.3,t-12,x-1.3,t+.46*length,.77,.71);
                p.rule(x-.16,t-14,x-.16,t+length-11,.33,.79);
            }
        }
    };
    if(!slim){
        tower(303,316,650,818);tower(327,353,713,845,true);
        tower(452,465,728,864);tower(469,493,688,864,true);
        tower(493,517,760,864);tower(543,565,789,864);
        tower(568,590,756,864,true);tower(594,622,821,864);
    }
    if(!compact){
        auto circuit=[&](std::initializer_list<CGPoint> list){
            auto route=[&](double offset,double l,double w){
                CGContextBeginPath(p.ctx);
                auto a=list.begin();
                CGContextMoveToPoint(p.ctx,X(a->x)+offset,a->y);
                while(++a!=list.end()) CGContextAddLineToPoint(p.ctx,X(a->x)+offset,a->y);
                p.stroke(l,w);
            };
            route(0,.27,2.);route(-.32,.78,1.04);
            auto tip=*(list.end()-1); double x=X(tip.x), y=tip.y, r=slim?4.7:6.25;
            p.disk(x,y,r,.97,.45);p.disk(x,y,r-1.75,.15,.016);
            p.disk(x,y,1.45,.88,.34);
        };
        circuit({{426,849},{426,753},{390,716},{390,596},{359.5,566},{359.5,451},{389.5,421},{389.5,336.5}});
        circuit({{410,848},{410,761},{372.5,724},{372.5,610},{339.5,579},{339.5,376.5}});
        circuit({{372.5,634},{312.5,587},{312.5,486.5}});
        circuit({{444,865},{444,741},{403.5,703},{403.5,522.5}});
        circuit({{444,741},{444,661}});circuit({{533,865},{533,731}});
        if(!slim) circuit({{387,863},{387,808.5}});
    }
    // Receding steps and full-width sills tie the skyline to the frame.
    for(int i=0;i<4;i++){
        double y=798+15*i, x=X(295+23*i);
        p.slab(122,y,x-122,16,.14,.012);
        p.slab(122,y,x-122,3.8,.89,.28);
        p.rule(122,y,x,y,.935,.91);
        p.rule(x,y,x,y+14,.55,.8);
    }
    p.slab(-4,767,147,94,.12,.028);
    p.slab(121,771,24,90,.2,.046);
    for(double x:{6.,103.}){
        p.slab(x,767,13,94,.61,.30,2);
        p.slab(x+10.5,767,2.5,94,.25,.19,2);
        p.rule(x,767,x,861,.90,1.15);
        p.rule(x+10.5,767,x+10.5,861,.72,.95);
    }
    p.rule(-4,767,117,767,.98,1.66);p.rule(117,767,144,779,.55,.93);
    p.rule(0,771,0,884,.42,.8);
    p.slab(25,773,72,78,.065,.016);
    // Recessed bas-relief of a fluted sun on each pedestal panel.
    p.save();
    CGContextTranslateCTM(p.ctx,61.,855.);
    p.slab(-37.5,-81.,75,80,.145,.05,2);
    p.slab(-34.5,-78.,69,77,.026,.097,2);
    p.line("-37 -2 -37 -74 -31 -80 31 -80 37 -74 37 -2",.42,.97);
    p.line("-34 -2 -34 -72 -29 -77 29 -77 34 -72 34 -2",.25,.84);
    p.save();
    CGContextClipToRect(p.ctx,CGRectMake(-33,-75,66,74));
    for(int ray=-8;ray<=8;ray++) {
        p.save();
        CGContextRotateCTM(p.ctx,ray*.183);
        p.facet("0 -8 -2.35 -33 0 -87",.43,.21,2);
        p.facet("0 -8 2.35 -33 0 -87",.26,.105,2);
        p.rule(0,-11,0,-85,ray%2?.334:.48,.59);
        p.restore();
    }
    p.disk(0,0,18.3,.52,.24);
    p.disk(0,0,17.1,.14,.026);
    p.disk(0,0,14.4,.62,.3);
    p.disk(0,0,13.4,.13,.027);
    p.facet("0 -12 -3 -2 0 -1 3 -2",.76,.21,2);
    p.restore();
    p.rule(-37.5,-1,37.5,-1,.49,1.);
    p.restore();
    for(int i=0;i<3;i++){
        double y=858+i*14., x=X(432+93*i);
        double a=39.+18.*i;
        p.slab(a,y,x-a,4.3,.77-.075*i,.20);
        p.rule(a,y,x,y,.96-i*.067,1.03);
        p.rule(a,y,9+8*i,924+4*i,.49,3.);
        p.rule(a,y,9+8*i,924+4*i,.93,1.05);
        p.rule(x,y,x,y+4,.65,.7);
        p.rule(x+4,y+2,end,y+2,.28,.7);
    }
    p.facet("-4 974 0 974 148 902 173 902 0 984 -4 984",.70,.22,1);
    p.line("0 981 171 902 211 902",.87,1.26);
    p.line("0 973 148 902 208 902",.68,1.15);
    p.line("10 958 108 902 149 902",.84,1.0);
    p.facet("0 901 16 928 0 964 -3 964 -3 901",.82,.29,2);
    p.facet("0 928 16 928 0 964",.41,.17,2);
    p.line("0 901 16 928 0 964",.9,1.08);
    p.rule(0,928,16,928,1.,1.);
    p.rule(0,901,0,964,.91,1.);
}

// Cache at greater than the maximum on-screen sampling density. Mipmaps
// ensure that thin edges stay smooth as the camera moves between pixels.
inline id<MTLTexture> plate(id<MTLDevice> device, id<MTLCommandQueue> queue,
                              double width, double height, double scale,
                              double originX, double originY, double wing, bool figure){
    int w=std::min(16384,int(ceil(width*scale))),h=std::min(16384,int(ceil(height*scale)));
    auto space=CGColorSpaceCreateDeviceRGB();
    auto ctx=CGBitmapContextCreate(NULL,w,h,8,0,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast |
                                                       (CGBitmapInfo)kCGBitmapByteOrder32Big);
    if(!ctx){CGColorSpaceRelease(space);return nil;}
    CGContextClearRect(ctx,CGRectMake(0,0,w,h));
    CGContextScaleCTM(ctx,w/width,h/height);
    CGContextTranslateCTM(ctx,-originX,-originY);
    Pen pen(ctx,space);
    if(figure) sculpt(pen);
    else architecture(pen,wing);
    auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                width:w height:h mipmapped:YES];
    desc.storageMode=MTLStorageModeShared;
    desc.usage=MTLTextureUsageShaderRead;
    auto tex=[device newTextureWithDescriptor:desc];
    [tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:CGBitmapContextGetData(ctx)
           bytesPerRow:CGBitmapContextGetBytesPerRow(ctx)];
    CGContextRelease(ctx);
    CGColorSpaceRelease(space);
    if(!tex) return nil;
    auto command=[queue commandBuffer];
    auto blit=[command blitCommandEncoder];
    [blit generateMipmapsForTexture:tex];
    [blit endEncoding];[command commit];
    return tex;
}
}
