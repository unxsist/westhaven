// A picture of the map on mouse height:  kaartbeeld <z> <x0> <y0> <x1> <y1> <pixels per metre> <out.ppm> [low high]: from the feet height z (metres of the house) the floor he would stand on.
#include "IslandKleinKaart.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace island::klein;
#include "IslandKleinKaart.inl"
int main(int c,char** v)
{
    if(c<8) return 1; const double z=std::atof(v[1]),x0=std::atof(v[2]),y0=std::atof(v[3]),x1=std::atof(v[4]),y1=std::atof(v[5]),S=std::atof(v[6]); const double lo=c>9?std::atof(v[8]):z-.1,hi=c>9?std::atof(v[9]):z+2.2;
    const int W=int((x1-x0)*S),H=int((y1-y0)*S); std::vector<unsigned char> im(size_t(W*H*3)); std::vector<std::unique_ptr<Tile>> tiles(size_t(MapW*MapH));
    std::vector<float> top(size_t(W*H),-99.f);
    for(int j=0;j<H;j++) for(int i=0;i<W;i++) {
        const int a=int(((x0+(i+.5)/S)-MapX)*Side),b=int(((y0+(j+.5)/S)-MapY)*Side); if(a<0 || b<0 || a>=MapW*Side || b>=MapH*Side) continue; const size_t k=size_t(b/Side*MapW+a/Side); if(MapAt[k]==0xffffffffu) { top[size_t(j*W+i)]=-50.f; continue; }
        if(!tiles[k]) { tiles[k]=std::make_unique<Tile>(); Unpack(reinterpret_cast<const uint8_t*>(MapBytes)+MapAt[k],*tiles[k]); }
        const Tile& t=*tiles[k]; const size_t at=size_t(b%Side*Side+a%Side); float best=-99.f; for(int q=t.first[at];q<t.first[at+1];q++) { const double f=Deep+Unit*t.gaps[size_t(q)].floor,r=t.gaps[size_t(q)].roof==Sky?99.:Deep+Unit*t.gaps[size_t(q)].roof; if(f<=hi && r>=z) best=t.gaps[size_t(q)].floor?float(f):-50.f; } top[size_t(j*W+i)]=best;
    }
    static const double P[9][3]={{40,44,60},{60,70,120},{70,120,170},{70,165,140},{140,190,90},{230,200,80},{235,140,60},{220,70,60},{250,250,250}};
    for(int j=0;j<H;j++) for(int i=0;i<W;i++) { const float t=top[size_t(j*W+i)]; double c3[3]={0,0,0}; if(t<-60.f) {} else if(t<-40.f) { c3[0]=30; c3[1]=90; c3[2]=40; } else { const double h=std::clamp((t-lo)/(hi-lo),0.,.9999)*8; const int q=int(h); const float l=i?top[size_t(j*W+i-1)]:t,u=j?top[size_t((j-1)*W+i)]:t; const double sh=std::clamp(1.+(t-l+t-u)*3.,.5,1.35); for(int k=0;k<3;k++) c3[k]=std::min(255.,(P[q][k]+(P[q+1][k]-P[q][k])*(h-q))*sh); }
        const double wx=x0+i/S,wy=y0+j/S; const bool gx=std::floor(wx)!=std::floor(wx-1./S),gy=std::floor(wy)!=std::floor(wy-1./S); const bool g5=(gx && int(std::floor(wx))%5==0) || (gy && int(std::floor(wy))%5==0); if(g5) for(double& q:c3) q=q*.35+165; else if(gx || gy) for(double& q:c3) q*=.72;
        for(int k=0;k<3;k++) im[size_t((j*W+i)*3+k)]=(unsigned char)c3[k]; }
    FILE* f=std::fopen(v[7],"wb"); std::fprintf(f,"P6\n%d %d\n255\n",W,H); std::fwrite(im.data(),1,im.size(),f); std::fclose(f); return 0;
}
