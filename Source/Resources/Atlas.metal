#include <metal_stdlib>
using namespace metal;
#include "ATFrame.h"

constant float TAU=6.28318530718f;
constant float2 globeCenter=float2(959,272.6);
constant float radius=159.5;
constant float3 amber=float3(1,.58,.21);
constant float3 gold=float3(1,.76,.39);
constant float3 ivory=float3(1,.92,.72);
constant float3 ink=float3(.006,.018,.036);
constexpr sampler paper(coord::normalized,filter::linear,mip_filter::linear,address::clamp_to_edge);
constexpr sampler repeatable(coord::normalized,filter::linear,mip_filter::linear,address::repeat);
constexpr sampler earth(coord::normalized,filter::linear,mip_filter::linear,
                        s_address::repeat,t_address::clamp_to_edge,max_anisotropy(4));

float sq(float x) {return x*x;}
float bell(float x) {return exp2(-x*x);}
float power(float x,float y) {return pow(saturate(x),y);}
float2 rotate(float2 xy, float a) {
    return float2(xy.x*cos(a)-xy.y*sin(a),xy.x*sin(a)+xy.y*cos(a));
}
float line(float dist,float width,float px) {
    return saturate(.5+(width-abs(dist))/px) * min(1.,2.*width/px);
}
float noise(texture2d<float> tex,float2 p) {
    float2 f=fract(p);
    return tex.sample(repeatable,(floor(p)+.5+f*f*(3.-2.*f))/512.,level(0)).r;
}
float3 metalColor(float k) {
    return mix(mix(float3(.18,.087,.033),float3(.84,.574,.251),saturate(k*1.65)),
                 float3(1.075,.964,.718),saturate(k*2.35-1.37));
}

vertex float4 canvasVertex(uint i [[vertex_id]]) {
    return float4(i==1?3.:-1.,i==2?3.:-1.,0,1);
}

struct Flare {
    float4 position [[position]];
    float2 local;
    float3 tint [[flat]];
    float3 scales [[flat]];
};
vertex Flare lightVertex(uint i [[vertex_id]],uint id [[instance_id]],
        const device AtlasLight *points [[buffer(0)]],constant AtlasFrame &f [[buffer(1)]]) {
    AtlasLight p=points[id];
    float core=max(p.point.z,.55*f.canvas.z);
    float intensity=min(1.,p.point.z/core);
    float size=max(max(2.4*p.point.w,1.3*p.tint.w),core*2.8);
    float2 offset=float2((i&1)?1.:-1.,(i&2)?1.:-1.)*size;
    float2 xy=(p.point.xy+offset)/f.canvas.xy*float2(1,-1);
    return {float4(xy,0,1),offset,p.tint.rgb*intensity,float3(core,p.point.w,p.tint.w)};
}
fragment half4 sparkle(Flare in [[stage_in]]) {
    float2 d=abs(in.local);
    float r2=dot(d,d);
    float3 s=in.scales;
    float core=exp2(-r2/(s.x*s.x));
    float glow=.0;
    if(s.y>0) glow=.20*exp2(-2.2*r2/(s.y*s.y))+.42*exp2(-13.*r2/(s.y*s.y));
    float cross=.0;
    if(s.z>0) {
        float2 h=d/s.z;
        cross=exp2(-4.2*h.x-2.*d.y/s.x)+exp2(-3.1*h.y-2.2*d.x/s.x);
        cross*=saturate(1.2-max(h.x,h.y));
    }
    float3 c=(glow+cross*.80)*in.tint+core*mix(in.tint,float3(in.tint.r),.56);
    return half4(half3(c),0.h);
}

// Specular reflection from the curved enamel, then the raised metal inlay.
// The spherical derivatives are explicit across the longitude seam.
float3 armillary(float2 q,float px,float4 phases,texture2d<float> map,texture2d<float> grain) {
    float t=phases.x, l=phases.y;
    float tilt=-.20+.205*sin(t*2+.37)+.047*cos(t*3);
    float lat0=.206+.13*sin(t+1.3);
    float meridian=.16-3.*t-.082*sin(t*3.);
    float2 projected=rotate(float2(q.x,-q.y)/radius,-tilt);
    float z=sqrt(max(.00001,1.-dot(projected,projected)));
    float3 n=float3(projected,z);
    float3 p=float3(n.x,rotate(n.yz,-lat0));
    float phi=asin(clamp(p.y,-.999999,.999999));
    float theta=atan2(p.x,p.z)+meridian;
    float c=max(.002,cos(phi));
    float2 uv=float2(.5+theta/TAU,.5-2.*phi/TAU);
    float3 du=float3(p.z,0,-p.x)/(TAU*c*c);
    float3 dv=float3(0,-2./(TAU*c),0);
    float3 dpdx=dfdx(p), dpdy=dfdy(p);
    float2 dx=float2(dot(du,dpdx),dot(dv,dpdx));
    float2 dy=float2(dot(du,dpdy),dot(dv,dpdy));
    float3 continents=map.sample(earth,uv,gradient2d(dx,dy)).rgb;
    float land=continents.r;
    float coast=4.*continents.g*(1.-continents.g);
    float3 N=float3(q.x/radius,-q.y/radius,z);
    float3 L=normalize(float3(-.72+.29*sin(l*3.),.76+.15*cos(l*2),.53+.25*sin(l*2.)));
    float3 H=normalize(L+float3(0,0,1));
    float diffuse=saturate(dot(L,N)*.55+.45);
    float spec=saturate(dot(N,H));
    float rim=power(1.-z,2.4);
    float3 bounce=normalize(float3(.71,-.5,.19));
    float back=power(dot(bounce,N),6);
    float silk=noise(grain,c*float2(sin(theta),cos(theta))*23.+p.y*float2(4,17))-.5;
    float grit=grain.sample(repeatable,uv*float2(4,2),gradient2d(dx*float2(4,2),dy*float2(4,2))).r-.5;
    float3 ocean=float3(.003,.017,.046)+float3(.021,.116,.221)*sq(diffuse)
                 +float3(.06,.172,.31)*back +float3(.09,.27,.39)*rim;
    ocean+=float3(.09,.18,.23)*power(spec,12.)+float3(.52,.63,.69)*power(spec,117.);
    ocean+=float3(.015,.033,.05)*(silk+grit*.5);
    ocean*=1.-.49*continents.b;
    float brushed=.013*sin(phi*351.+silk*4.)*smoothstep(.38,.75,z);
    float glint=power(spec,24.);
    float refl=power(.5+.5*cos(N.x*8.+N.y*3.+l*3.),6.);
    float plated=.029+.55*diffuse+.16*back+.137*glint+.104*refl+.073*silk+.149*grit+brushed;
    float3 ore=metalColor(plated)*(.81+.11*diffuse)+.132*ivory*glint;
    ore+=.24*gold*rim;
    float3 col=mix(ocean,ore,land);
    col+=mix(.26,.65,diffuse)*coast*gold*(1.-.48*glint);

    // Every meridian rotates with the metalwork. Signed arc distances
    // give both the convex faces and their recessed dark keylines.
    float u=asin(sin(6.*theta))*c*radius/6.;
    float v=asin(sin(6.*phi))*radius/6.;
    float duScreen=clamp(length(float2(dx.x,dy.x))*TAU*c*radius,.7*px,16.*px);
    float dvScreen=clamp(length(float2(dx.y,dy.y))*TAU*.5*radius,.7*px,16.*px);
    float hw=1.30*smoothstep(.035,.25,c);
    float vh=1.27+.54*bell(phi*20.);
    float uDist=(abs(u)-hw)/duScreen;
    float vDist=(abs(v)-vh)/dvScreen;
    float d=min(uDist,vDist);
    float face=saturate(.5-d);
    float edge=saturate(.5-min(uDist-1.08/duScreen,vDist-1.08/dvScreen));
    float bias=uDist<vDist?sin(6.*theta)*c:sin(6.*phi);
    float bevel=.5+.5*clamp(bias*radius/8.,-1.,1.);
    float enamel=.19+.53*diffuse+.08*sin(N.x*5.-N.y*6.+l*3.)+.31*bevel+.19*back;
    float3 bar=metalColor(enamel)+.26*ivory*power(spec,18.);
    float cap=line((1.57079633-abs(phi))*radius,5.,px);
    face=max(face,cap);
    col=mix(col,float3(.049,.024,.014),edge*.86);
    col=mix(col,bar,face);
    float inside=radius-length(q);
    float angle=atan2(q.y,q.x);
    float reflect=.58+.24*cos(angle*3.+l*2)+.18*sin(angle*5.-l*4.);
    col+=gold*.23*exp2(-max(0.,inside)*.22)*(.22+reflect);
    col=mix(col,metalColor(reflect+.22*bell((inside-.8)*1.5)),line(inside-1.12,1.45,px));
    return col;
}

// Layered, slowly passing star clouds. All texture coordinates are in the
// scene's own units so a change of window shape reveals more of the sky.
float cloud(texture2d<float> grain, float2 p) {
    // Different, non-axial directions on successive octaves avoid a visible
    // pixel lattice in the high-contrast boundaries of the dust clouds.
    float result=0.;
    float amp=.57;
    for(int i=0;i<7;++i) {
        result+=(noise(grain,p)-.5)*amp;
        p=float2(1.63*p.x-1.29*p.y,1.29*p.x+1.63*p.y)+float2(7.84,5.08);
        amp*=.575;
    }
    return result;
}

// Distant star grains, finer than the animated lights. A compact, filtered
// point spread keeps subpixel stars visible and stable while the camera pans.
float pinpoints(texture2d<float> grain,float2 p,float spacing,float px,float a) {
    float2 cell=floor(p/spacing);
    float2 box=p-spacing*(cell+.5);
    uint2 index=uint2(int2(cell)) & 511u;
    float u=grain.read(index).r;
    float v=grain.read((index+uint2(133,99))&511u).r;
    float w=grain.read((index+uint2(36,152))&511u).r;
    float2 d=box-spacing*.68*(float2(v,w)-.5);
    float r=.25+.42*u*u;
    float variance=r*r+.108*px*px;
    float star=exp2(-dot(d,d)/variance)*r*r/variance;
    return star*(.49+.21*cos(u*34.+a*2.)+.30*u)*sq(u);
}

float3 firmament(float2 pos,float2 local,constant AtlasFrame &f,texture2d<float> grain) {
    float a=f.phase.z, b=f.phase.y;
    float2 s=pos-f.camera.xy*.38;
    float2 h=pos-f.camera.xy*.7+float2(0,288);
    float2 p=h/410.;
    float2 flow=float2(cos(a),sin(a));
    float rad=length(p);
    float beamAngle=atan2(h.x,-h.y);
    float rays=power(.5+.5*cos(beamAngle*44.+2.*a),9.)
              +.55*power(.5+.5*cos(beamAngle*88.+4.*a),3.);
    float shaft=.56+.44*cos(beamAngle*7.+sin(2.*a)*3.-a);
    float2 sky=s+float2(37.,18.)*flow+float2(14.,21.)*flow.yx;
    float2 axis=rotate(sky,.336);
    axis.y+=119.-61.*sin(axis.x*.0046-.46);
    float2 st=axis*float2(.0041,.0069)+float2(9.8,13.21);
    float2 drift=float2(cloud(grain,st*.63+.11*flow),cloud(grain,st*.79+8.8-.17*flow.yx));
    float nebula=cloud(grain,st+1.29*drift+.08*flow.yx);
    float dust=cloud(grain,st*2.7+float2(2.46,1.62)*drift-.09*flow);
    float lane=axis.y+drift.x*178.+nebula*107.;
    float milk=bell(lane/129.);
    float heart=bell((lane+26.-dust*58.)/42.);
    float dark=bell((lane-5.+dust*95.)/24.)*smoothstep(-.24,.34,dust+drift.y);
    float shadow=mix(.29,1.,smoothstep(-.32,.19,drift.y+nebula*.67+dust*.37));
    float scatter=milk*shadow*(.66+.86*nebula+.69*dust);
    float gas=max(0.,(.39+nebula+drift.x*.4)*bell(axis.y/286.)+scatter+heart*.65*shadow)*(1.-.94*dark);
    float bright=power(gas*.69,2.38);
    float3 col=float3(.006,.018,.048);
    col+=float3(.017,.077,.148)*(.66*bell(rad*.91)+.46*bell(rad*1.6)+.52*(.55+drift.y));
    col+=float3(.031,.090,.179)*gas;
    col+=float3(.145,.19,.245)*bright;
    col+=float3(.243,.158,.064)*powr(max(.0,heart*shadow*(.49+dust+.54*nebula)),1.6);
    float v=pinpoints(grain,sky,12.7,f.canvas.z,a);
    float u=pinpoints(grain,rotate(sky,-.226),5.87,f.canvas.z,-a);
    col+=float3(.71,.85,1.)*v*(.54+.64*gas)+float3(.96,.88,.72)*u*(.041+.61*gas);
    col+=float3(.034,.073,.117)*rays*shaft*bell(rad*.84);
    col+=float3(.016,.054,.105)*bell((s.y-245.)/270.)*bell(s.x/580.);
    float2 q=local-globeCenter;
    float r=length(q);
    float angle=atan2(q.x,-q.y);
    float px=f.canvas.z/f.camera.z;
    // The thin rotating chapter ring clears the hands and the skyline.
    float show=(1.-smoothstep(27.,160.,q.y))*smoothstep(23.,76.,pos.y+f.canvas.y-f.canvas.w);
    float ticks=abs(fract(angle*180./TAU+a/TAU*15.+.5)-.5)*TAU/180.*r;
    float big=abs(fract(angle*12./TAU+a/TAU+.5)-.5)*TAU/12.*r;
    float tick=line(ticks,.48,px)*line(r-229.,4.8,px);
    tick=max(tick,line(big,.8,px)*line(r-232.,9.,px));
    float sweep=.5+.5*cos(angle*3.+3.*b);
    col+=gold*show*(.16+.30*sweep)*(tick*.94+line(r-218.,.53,px)+.69*line(r-243.,.51,px));
    col+=float3(.04,.115,.167)*bell((r-208.)/76.);
    col+=amber*(.12+.09*sweep)*bell((r-164.)/22.);
    col+=gold*.27*exp2(-abs(r-radius)*.21);
    // Faint, widely spaced arcs on the outer celestial vault.
    float2 field=rotate(s+float2(0,20),.135*sin(a));
    float rr=length(field*float2(.85,1.));
    float aa=atan2(field.y,field.x);
    float grey=.45+.55*sq(cos(aa*3.-a));
    float mask=smoothstep(328.,612.,abs(s.x));
    float arc=0.;
    for(int i=0;i<3;i++) {
        float R=496.+i*(122.+24.*i);
        float spoke=abs(fract((aa+(.4-i*.38)*sin(a)+.11*i)*48./TAU+.5)-.5)*TAU/48.*rr;
        arc+=line(rr-R,.42,f.canvas.z)*.65;
        arc+=line(spoke,.56,f.canvas.z)*line(rr-R,4.,f.canvas.z);
    }
    col+=float3(.40,.29,.145)*mask*grey*arc*.53;
    return col;
}

// The cropped, transparent vector plates have enough samples to resolve
// the finest engraving. Use a mild negative LOD bias for crisp highlights.
float4 samplePlate(texture2d<float> tex,float2 p,float2 dim,float px) {
    if(any(p<0.) || any(p>=dim)) return float4(0.);
    float lod=max(0.,log2(max(1.,float(tex.get_height())*px/dim.y))-1.);
    float2 uv=float2(p.x,dim.y-p.y)/dim;
    float2 u=float2(.125,.375)*px/dim,v=float2(-.375,.125)*px/dim;
    return .25*(tex.sample(paper,uv-u,level(lod))+tex.sample(paper,uv+u,level(lod))
              + tex.sample(paper,uv-v,level(lod))+tex.sample(paper,uv+v,level(lod)));
}

float3 gild(float3 color,float2 g,float t,float actor,texture2d<float> grain,float px) {
    float wave=.5+.5*cos(.015*g.y+.009*g.x+3.*t);
    float shimmer=power(.5+.5*sin(.013*g.x-.004*g.y-4.*t),8.);
    float vertical=power(.5+.5*cos(g.y*.025+2.*t+.9*sin(g.x*.016)),5.);
    float angle=atan2(g.x,-g.y);
    float arch=power(.5+.5*sin(angle*4.+t*4.),9.)*bell((length(g)-211.)/18.);
    float near=bell((length(g)-169.)/31.);
    float bevel=smoothstep(.03,.44,color.r);
    // Keep the original polish on the hands where they meet the globe.
    float finish=smoothstep(164.,190.,length(g));
    float lod=mix(.35,max(.35,log2(px*(512./225.))),finish);
    float rough=grain.sample(repeatable,g/225.,level(lod)).r-.5;
    // The texture belongs to the relief. Sample it in model coordinates to
    // keep the patina in the cuts as the camera moves across the surface.
    float patina=noise(grain,rotate(g,.71)*float2(.21,.46))-.5;
    float grainLine=noise(grain,rotate(g,-.45)*float2(.076,1.08))-.5;
    float lum=.83+.17*wave+.19*shimmer+.14*vertical+.14*actor;
    float3 c=color*mix(1.,lum,bevel);
    c+=bevel*gold*(.108*vertical+.093*shimmer+.26*arch+.21*near+rough*.034);
    c+=finish*bevel*(float3(1.,.89,.57)*(.105*rough+.046*patina+.04*grainLine)-gold*rough*.034);
    c+=actor*color.r*ivory*(.084*shimmer+.075*vertical);
    c+=float3(.025,.051,.081)*bell((g.x+155.*sin(t*3.))/56.)*(1.-color.r)*bevel;
    float top=max(c.r,max(c.g,c.b));
    float l=.76+.30*(1.-exp(-max(0.,top-.76)/.30));
    return c*min(1.,l/max(.001,top));
}
float3 monument(float3 sky,float2 p,constant AtlasFrame &f,texture2d<float> stage,
                texture2d<float> map,texture2d<float> grain,texture2d<float> actor) {
    float px=f.canvas.z/f.camera.z;
    float t=f.phase.y;
    float2 g=p-globeCenter;
    float r=length(g);
    float3 col=sky;
    float4 arch=samplePlate(stage,float2(abs(g.x),p.y-66.),float2(f.stage.x,932),px);
    if(arch.a>.001) {
        float3 rgb=arch.rgb/arch.a;
        float3 relief=gild(rgb,g,t,0.,grain,px);
        float gleam=power(.5+.5*cos(.021*abs(g.x)-.019*g.y-4.*t),9.);
        relief+=gold*gleam*.24*rgb.r*smoothstep(520.,630.,g.y);
        col=mix(sky,relief,arch.a);
    }
    col+=gold*(.17+.083*sin(t*4.+g.x*.03))*bell((r-159.)/16.);
    col+=float3(.05,.101,.144)*bell((r-166.)/40.);
    // One thin, tilted orbit: only the near section passes in front.
    float2 plane=rotate(g,-f.orbit.x);
    float2 e=plane/f.orbit.yz;
    float d=(length(e)-1.)/max(.0001,length(normalize(e+.00001)/f.orbit.yz));
    float ang=atan2(e.y,e.x);
    float tail=fract((f.orbit.w-ang)/TAU)*TAU;
    float falloff=exp2(-tail*2.7)+bell((TAU-tail)*32.);
    float shine=.25+.23*sq(cos(ang*2.-t))+.61*falloff;
    float3 ring=gold*shine*(line(d,.74,px)+.24*bell(d/3.2));
    ring+=amber*falloff*.28*bell(d/9.);
    ring*=1.-smoothstep(6.,24.,abs(d));
    if(plane.y<0.) col+=ring;
    if(r<radius+px*1.5) {
        float3 world=armillary(g,px,f.phase,map,grain);
        col=mix(col,world,saturate(.5+(radius-r)/px));
    }
    float4 figure=samplePlate(actor,float2(g.x+180.,p.y-300.),float2(360,496),px);
    if(figure.a>.001) {
        float3 lit=gild(figure.rgb/figure.a,g,t,1.,grain,px);
        col=mix(col,lit,figure.a);
    }
    if(plane.y>=0.) col+=ring;
    return col;
}
float3 fillet(float3 under,float d,float hw,float strength,float px) {
    float x=d/hw;
    float shade=strength+(.48-.55*abs(x))*.59+.37*bell((x+.64)*3.)-.24*bell((x-.59)*3.);
    return mix(under,metalColor(shade),line(d,hw,px));
}
float3 frame(float3 col,float2 pos,constant AtlasFrame &f) {
    float2 edge=(f.canvas.xy-abs(pos)-f.canvas.w)/f.stage.w;
    float m=min(edge.x,edge.y);
    if(m>87.) return col;
    float px=f.canvas.z/f.stage.w;
    float t=f.phase.y;
    float glow=.5+.5*cos(.0034*pos.x+.0036*pos.y+t*2.);
    float sweep=power(.5+.5*cos(.006*pos.x-.008*pos.y+t*3.),8.);
    float lum=.145+.255*glow+.22*sweep;
    float diagonal=(edge.x+edge.y-92.)*.7071068;
    col=mix(ink*.28+col*.72,col,smoothstep(12.,38.,m));
    col=fillet(col,m-9.,1.66,lum,px);
    if(m<10.65) return col;
    col=fillet(col,m-16.,.7,lum+.01,px);
    if(diagonal>0.) col=fillet(col,m-22.,.51,lum-.10,px);
    if(diagonal<6.) {
        col=mix(col,ink,.96*smoothstep(-22.,-18.,diagonal));
        col=fillet(col,diagonal+13.,1.89,lum+.11,px);
        col=fillet(col,diagonal,.92,lum+.09,px);
    }
    return col;
}

fragment half4 scene(float4 coord [[position]],constant AtlasFrame &f [[buffer(0)]],
    texture2d<float> tex [[texture(0)]],texture2d<float> map [[texture(1)]],
    texture2d<float> grain [[texture(2)]],texture2d<float> actor [[texture(3)]]) {
    float2 pos=coord.xy*f.canvas.z-f.canvas.xy;
    float2 local=(pos-f.camera.xy)/f.camera.z+float2(959,f.stage.z);
    float3 col=firmament(pos,local,f,grain);
    col=monument(col,local,f,tex,map,grain,actor);
    col=frame(col,pos,f);
    // Fine stationary dither keeps the blue-black gradients smooth.
    float dith=grain.read(uint2(coord.xy)%512).r-.5;
    col+=.0055*dith;
    return half4(half3(saturate(col)),1.h);
}
