// Convert the Natural Earth 1:50m land polygons to a wrapping equirectangular
// texture. R is coverage, G is the rounded coast and B is the rolled edge.
// This build helper takes ne_50m_land.shp and writes raw RGB to stdout.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

constexpr int W=4096, H=2048;
using Plane=std::vector<unsigned char>;
int at(int x,int y) { return std::clamp(y,0,H-1)*W + (x&(W-1)); }
int32_t le(const unsigned char *p) { int32_t n; memcpy(&n,p,4); return n; }
double coord(const unsigned char *p) { double n; memcpy(&n,p,8); return n; }
Plane blur(const Plane &a, float sigma) {
    Plane b(W*H), c(W*H);
    int radius = int(ceil(sigma*3));
    std::vector<float> k;
    float sum=0;
    for(int i=-radius;i<=radius;i++) {k.push_back(exp(-.5f*i*i/(sigma*sigma)));sum+=k.back();}
    for(int axis=0;axis<2;axis++) {
        const auto &src=axis?b:a;
        auto &out=axis?c:b;
        for(int y=0;y<H;y++) for(int x=0;x<W;x++) {
            float v=0;
            for(int i=-radius;i<=radius;i++) v+= k[i+radius]*src[at(x+(axis?0:i),y+(axis?i:0))];
            out[at(x,y)]=static_cast<unsigned char>(v/sum+.5f);
        }
    }
    return c;
}
int main(int argc,char **argv) {
    if (argc!=2) return 1;
    auto fp=fopen(argv[1],"rb");
    if (!fp) return 1;
    fseek(fp,100,SEEK_SET);
    Plane land(W*H);
    unsigned char head[8];
    while(fread(head,1,8,fp)==8) {
        size_t size=__builtin_bswap32(le(head+4))*2ull;
        if(size<44||size>64*1024*1024) return 2;
        std::vector<unsigned char> data(size);
        if(fread(data.data(),1,size,fp)!=size) return 3;
        const auto *s=data.data();
        if(le(s)!=5) return 4;
        int n=le(s+36), count=le(s+40);
        if (n<1||count<3||44ull+4ull*n+16ull*count>size) return 5;
        auto *pts=s+44+4*n;
        std::vector<std::vector<double>> lines(H);
        for(int r=0;r<n;r++) {
            int begin=le(s+44+4*r), end=r==n-1?count:le(s+48+4*r);
            if(begin<0 || begin>=end || end>count) return 6;
            for(int j=begin+1;j<end;j++){
                auto *p=pts+j*16;
                double x0=(.5+coord(p-16)/360)*W, y0=(.5-coord(p-8)/180)*H;
                double x1=(.5+coord(p)/360)*W, y1=(.5-coord(p+8)/180)*H;
                if(y1<y0) {std::swap(y1,y0);std::swap(x1,x0);}
                int start=std::max(0,int(ceil(y0-.5)));
                for(int y=start;y+.5<y1 && y<H;y++)
                    lines[y].push_back(x0+(x1-x0)*(y+.5-y0)/(y1-y0));
            }
        }
        for(int y=0;y<H;y++){
            auto &a=lines[y];
            std::sort(a.begin(),a.end());
            for(size_t j=1;j<a.size();j+=2){
                int left=std::max(0,int(ceil(a[j-1]-.5))),right=std::min(W,int(ceil(a[j]-.5)));
                for(int x=left;x<right;x++) land[at(x,y)]=255;
            }
        }
    }
    fclose(fp);
    auto soft=blur(land,2.1f), wide=blur(land,5.7f);
    Plane out(3*W*H);
    for(int i=0;i<W*H;i++){out[i*3]=land[i];out[i*3+1]=soft[i];out[i*3+2]=wide[i];}
    return fwrite(out.data(),1,out.size(),stdout)==out.size()?0:1;
}
