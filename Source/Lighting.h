#pragma once
#include <initializer_list>

// Coordinates here follow the original movie, with Y increasing downwards.
namespace {
float unit(float a){return a-floorf(a);}
float ramp(float v){return std::clamp(v,0.f,1.f);}
float2 rotate2(float2 p,float a){
    return {p.x*cosf(a)-p.y*sinf(a),p.x*sinf(a)+p.y*cosf(a)};
}
float2 along(std::initializer_list<float2> path,float progress) {
    auto p=path.begin();
    float total=0;
    for(auto q=p+1;q<path.end();q++) total+=length(*q-q[-1]);
    float target=total*ramp(progress);
    for(auto q=p+1;q<path.end();q++){
        float len=length(*q-q[-1]);
        if(target<=len) return q[-1]+(*q-q[-1])*(target/len);
        target-=len;
    }
    return *(path.end()-1);
}

void lighting(AtlasFrame f,std::vector<AtlasLight>& lights) {
    lights.clear();
    auto add=[&](float2 p,float radius,float glow,float3 tint,float star=0.f){
        if(tint.x>.005f || tint.z>.005f)
            lights.push_back({{p.x,p.y,radius,glow},{tint.x,tint.y,tint.z,star}});
    };
    float2 cam=f.camera.xy, center={959,f.stage.z}, g={959,272.6f};
    float z=f.camera.z;
    auto local=[&](float2 p,float radius,float glow,float3 tint,float star=0.f){
        add(cam+(p-center)*z,radius*z,glow*z,tint,star*z);
    };
    const float3 gold={1.f,.63f,.24f}, pale={1.f,.79f,.43f}, cool={.48f,.78f,1.f};
    float a=f.phase.z, b=f.phase.y, c=f.phase.w;
    float2 half=f.canvas.xy;
    // Star positions are reproducible for any time, including on loop wrap.
    uint32_t seed=9462;
    auto rng=[&](){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.f;};
    int count=int(1770*half.x*half.y/(960*540));
    for(int i=0;i<count;i++){
        float depth=rng(), far=rng(), size=rng(), phase=rng()*tau;
        float twinkle=.5f+.5f*cosf((3+int(7*rng()))*b+phase);
        float2 p={(2*rng()-1)*half.x,(2*rng()-1)*half.y};
        bool mote=(i%5==0);
        float fade=1;
        if(mote){
            float d=unit(far-a/tau*(2+i%3));
            p.y=(2*d-1)*half.y;
            fade=sinf(d*tau*.5f);
            p.x+=48*sinf(2*a+phase)+37*sinf(a+depth*tau)-14*cosf(4*a+phase);
        }
        float amp=.14f+.53f*depth;
        p=rotate2(p,(.017f+.038f*depth)*sinf(a+far*.95f));
        p+=cam*amp+float2{7*cosf(a+phase),11*sinf(2*a+phase)}*depth;
        float margin=simd_reduce_min(half-abs(p))-f.canvas.w;
        fade*=ramp((margin-54)/38);
        float2 rel=(p-cam)/z+center;
        float dx=fabsf(rel.x-960.f);
        fade*=ramp((length(rel-g)-173.f)/63.f);
        float limit=217.f+(56.f*ramp((rel.y-365)/100)+143.f*ramp((rel.y-762)/100))*f.stage.y;
        fade*=ramp((dx-limit)/115.f);
        float light=(.23f+.77f*twinkle)*(.095f+.49f*size*size)*(mote?1.57f:1.f);
        float r=.35f+.82f*size*size+(mote?.47f:0);
        float3 tint=mote || far>.57f ? pale : cool;
        if(i%41==0) {
            add(p,1.17f+size,10+5*twinkle,tint*(.24f+.61f*twinkle)*fade,7+14*twinkle);
        } else {
            add(p,r,(mote || size>.84f)?r*4.8f:0.f,tint*light*fade);
        }
    }

    // Two pairs of highlights move in opposing directions on the faint
    // astronomical scales. Fade at the frame and behind the skyline.
    for(int band=0;band<2;band++) for(int side=0;side<2;side++) {
        float radius=band?642.f:496.f;
        float direction=band?1.f:-1.f;
        float lead=direction*(band?2.f:3.f)*a+side*tau*.5f+(band?.19f:-.64f);
        float3 hue=band?pale:cool;
        for(int j=0;j<90;j++) {
            float angle=lead-direction*j*.0024f;
            float2 arc=rotate2(float2{cosf(angle)*radius/.85f,sinf(angle)*radius},-.135f*sinf(a));
            float2 pos=arc+cam*.38f-float2{0,20};
            float fade=ramp((simd_reduce_min(half-abs(pos))-f.canvas.w-60)/65);
            fade*=ramp((fabsf(pos.x-cam.x)-382.f)/163.f);
            if(!j) add(pos,1.98f,18.f,hue*fade*.87f,14.f);
            else add(pos,1.1f,4.4f,hue*fade*.42f*expf(-j*.041f));
        }
    }

    // One point of light and a diminishing golden wake on the tilted ring.
    auto orbit=[&](float angle){
        return rotate2(float2{f.orbit.y*cosf(angle),f.orbit.z*sinf(angle)},f.orbit.x);
    };
    float2 lead=orbit(f.orbit.w);
    float visible=sinf(f.orbit.w)>0?1.f:ramp((length(lead)-157)/9);
    local(g+lead,3.35,23,pale*visible*1.28f,21);
    local(g+lead,1.8,58,gold*visible*.61f);
    for(int j=1;j<=65;j++){
        float angle=f.orbit.w-.005f*j;
        float2 p=orbit(angle);
        float v=sinf(angle)>0?1.f:ramp((length(p)-157)/9);
        local(g+p,1.4f,3.5f,gold*expf(-.055f*j)*.4f*v);
    }
    // Etched radials align with the index marks on the rotating chapter ring.
    for(int i=0;i<12;i++){
        float angle=i*tau/12.-a/12.;
        float2 p={sinf(angle)*233,-cosf(angle)*233};
        float margin=half.y+cam.y+(g.y+p.y-center.y)*z-f.canvas.w;
        float k=ramp((85.f-p.y)/60.f)*ramp((margin-24)/35);
        local(g+p,1.65f,10.f,pale*k*(.48f+.31f*cosf(b*4+angle*2)),8.f);
    }
    for(int side:{-1,1}) {
        auto mirror=[&](float2 p)->float2 {
            float delta=960-p.x;
            if(fabsf(delta)>220.f) delta=copysignf(220.f+(fabsf(delta)-220.f)*f.stage.y,delta);
            return float2{959+side*delta,p.y};
        };
        // A single pulse follows each etched circuit from the stairs to
        // its terminal. The lead flares at the terminal and gently decays.
        auto trace=[&](std::initializer_list<float2> path,int n,float offset) {
            if (f.stage.y<.24f || (f.stage.y<.50f && n==11)) return;
            float phase=unit(n*c/tau+offset+.035f*side);
            float progress=phase/.71f;
            float w=ramp(phase*14)*ramp((1-phase)*4.5f);
            float arrive=expf(-powf((phase-.736f)/.075f,2));
            float2 tip=mirror(along(path,progress));
            if(progress<1.22f) {
                for(int j=0;j<52;j++) {
                    float d=progress-j*.0029f;
                    if(d<0 || d>1) continue;
                    local(mirror(along(path,d)),1.18,3.1,gold*w*.55f*expf(-.063f*j));
                }
            }
            float2 end=mirror(*(path.end()-1));
            local(end,2.4,10,gold*(.23f+.14f*sinf(n*c+offset*9)));
            local(tip,2.25f+1.4f*arrive,14+10*arrive,pale*w*(.83f+.66f*arrive),15*arrive);
            local(tip,1.7,47,gold*w*(.25f+.57f*arrive));
        };
        trace({float2{427,865},float2{427,731}},8,.464);
        trace({float2{516,865},float2{516,661}},10,.253);
        trace({float2{516,865},float2{516,741},float2{556.5f,703},float2{556.5f,522.5f}},7,.76);
        trace({float2{534,849},float2{534,753},float2{570,716},float2{570,596},float2{600.5f,566},float2{600.5f,451},float2{570.5f,421},float2{570.5f,336.5f}},6,.601);
        trace({float2{550,848},float2{550,761},float2{587.5f,724},float2{587.5f,610},float2{620.5f,579},float2{620.5f,376.5f}},8,.19);
        trace({float2{550,848},float2{550,761},float2{587.5f,724},float2{587.5f,634},float2{647.5f,587},float2{647.5f,486.5f}},6,.91);
        trace({float2{573,863},float2{573,808.5f}},11,.036);
        // Arch and steps carry slower, broader reflected highlights.
        for(int i=0;i<2;i++){
            float phase=unit((3+i)*b/tau+.21f+i*.54f);
            float angle=phase*1.54f;
            float2 p={960-210*cosf(angle),303-210*sinf(angle)};
            float k=powf(sinf(phase*tau*.5),.64f);
            local(mirror(p),3.7,24,pale*k*.90f,12);
            local(mirror(p),2,64,gold*k*.49f);
        }
        for(int step=0;step<4;step++) {
            float phase=unit(b*5/tau-step*.049f+.34f);
            float x=817-phase*(152+step*23);
            local(mirror(float2{x,798.5f+step*15.f}),2.25,12,gold*sinf(phase*tau*.5f)*.71f);
        }
        float near=unit(4*c/tau+.76f);
        float2 p=along({float2{960,981},float2{1131,902},float2{1171,902}},near);
        local(mirror(p),2.3,17,pale*sinf(near*tau*.5f)*.9f);
        float2 hand=mirror(float2{809,350});
        float w=.52f+.48f*sinf(4*b+1.34f*side);
        local(hand,2,23,gold*w*.83f,10*w);
        local(hand,3,56,gold*w*.35f);
        // Glints on the inset border. They describe whole circuits, with
        // no pause or reversal at a corner.
        float2 d=half-(9*f.stage.w+f.canvas.w);
        float2 mark=along({float2{-d.x,-d.y},float2{d.x,-d.y},float2{d.x,d.y},float2{-d.x,d.y},float2{-d.x,-d.y}},unit(2*b/tau+.34f))*float(side);
        add(mark,2.35,22,pale*1.10f,16);
        add(mark,1.4,56,gold*.37f);
    }
    local(float2{959,928},3,28,pale*(.64f+.37f*cosf(b*5)),12);
}
}
