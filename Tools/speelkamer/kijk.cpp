// A picture of the track as it is really built (IslandSpeelkamerBouw.cpp), without the engine: a sun, a sky and a floor. Only to judge shapes; the light of the game is better.
//   kijk <0 small | 1 great | huis | los> <out.ppm> ox oy oz  kx ky kz  [fov] [breed hoog]
#include "IslandSpeelkamerBouw.h"
#include "RacebaanWereld.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
using namespace island::speelkamer; using island::racebaan::V3; using namespace island::racebaan;
struct Beeld { int w,h; std::vector<float> z; std::vector<V3> kl; };
int main(int n,char** a)
{
    const std::string wat=a[1]; const V3 oog{atof(a[3]),atof(a[4]),atof(a[5])},naar{atof(a[6]),atof(a[7]),atof(a[8])}; const double fov=n>9?atof(a[9]):70.; constexpr int M=2; const int W=(n>10?atoi(a[10]):1280)*M,H=(n>11?atoi(a[11]):720)*M;
    racetest::Huis huis; std::vector<Deel> al; if(wat=="huis") { al.push_back(Huisje()); al.push_back(Wagentje()); } else if(wat=="los") { Deel q[]={Duwblok(),Veer(),Schotel()}; double x=0.; for(Deel& d:q) { for(Net& t:d.net) for(size_t i=0;i<t.p.size();i+=3) { t.p[i+1]+=float(x); if(&d==q+1) t.p[i]*=.2f; } x+=.5; al.push_back(d); } }
    else { Racebaan b; Klaar(b,atoi(wat.c_str()),{{6.7,15.1,5.1},0.}); b.Reken(&huis); al=Bouw(b,huis); }
    size_t pt=0,dr=0; for(const Deel& d:al) for(const Net& t:d.net) { pt+=t.k.size(); dr+=t.h.size()/3; } std::printf("%zu parts, %zu points, %zu triangles\n",al.size(),pt,dr);
    const V3 f=Een(naar-oog),r=Een(Kruis({0.,0.,1.},f)),u=Kruis(f,r); const double tw=std::tan(fov*.5*3.14159265/180.),foc=W*.5/tw; std::vector<float> z(size_t(W*H),1.e9f); std::vector<V3> kl(size_t(W*H)); const V3 zon=Een(V3{-.45,.35,.82});
    const auto lin=[](uint32_t k) { const auto c=[](uint32_t v) { const double x=v/255.; return x<=.04045?x/12.92:std::pow((x+.055)/1.055,2.4); }; return V3{c(k>>16&255),c(k>>8&255),c(k&255)}; };
    // The floor and the walls of the house, by ray.
    if(wat!="huis" && wat!="los") { std::vector<std::thread> t; for(int q=0;q<8;q++) t.emplace_back([&,q] { racetest::Huis eigen; for(int j=q*H/8/M;j<(q+1)*H/8/M;j++) for(int i=0;i<W/M;i++) { const V3 d=Een(f+r*(((i+.5)*M-W*.5)/foc)-u*(((j+.5)*M-H*.5)/foc)); double s=.05; for(;s<14.;s+=.012+.004*s) if(!eigen.Vrij(oog+d*s)) break; const V3 p=oog+d*s; const bool vloer=eigen.Vrij(p+V3{0.,0.,.03}); const double g=s>=14.?.75:vloer?.52+.03*((int(std::floor(p.x*2.))+int(std::floor(p.y*2.)))&1):.40+.10*std::abs(d.x); for(int y=0;y<M;y++) for(int x=0;x<M;x++) { const size_t c=size_t((j*M+y)*W+i*M+x); kl[c]=V3{g,g*.95,g*.86}*.8; z[c]=float(s*Dot(d,f)); } } }); for(auto& e:t) e.join(); }
    else for(int j=0;j<H;j++) for(int i=0;i<W;i++) { const V3 d=Een(f+r*((i-W*.5)/foc)-u*((j-H*.5)/foc)); V3 c{.55,.62,.70}; if(d.z<-1.e-3) { const double s=-oog.z/d.z; const V3 p=oog+d*s; if(Lang(p)<6.) { c=V3{.5,.46,.40}; z[size_t(j*W+i)]=float(s*Dot(d,f)); } } kl[size_t(j*W+i)]=c; }
    for(const Deel& d:al) for(int s=0;s<Stoffen;s++) { const Net& t=d.net[size_t(s)]; for(size_t h=0;h+2<t.h.size();h+=3) {
        double sx[3],sy[3],sz[3]; V3 nn[3],pp[3]; bool weg=false; for(int q=0;q<3;q++) { const size_t i=t.h[h+size_t(q)]; const V3 p{t.p[i*3],t.p[i*3+1],t.p[i*3+2]},v=p-oog; pp[q]=p; nn[q]={t.n[i*3],t.n[i*3+1],t.n[i*3+2]}; sz[q]=Dot(v,f); if(sz[q]<.02) { weg=true; break; } sx[q]=W*.5+foc*Dot(v,r)/sz[q]; sy[q]=H*.5-foc*Dot(v,u)/sz[q]; } if(weg) continue;
        const double op=(sx[1]-sx[0])*(sy[2]-sy[0])-(sx[2]-sx[0])*(sy[1]-sy[0]); if(op>=0.) continue;      // seen from behind: not drawn, as in the engine
        const V3 kleur=lin(t.k[t.h[h]]); const int x0=std::max(0,int(std::min({sx[0],sx[1],sx[2]}))),x1=std::min(W-1,int(std::max({sx[0],sx[1],sx[2]}))+1),y0=std::max(0,int(std::min({sy[0],sy[1],sy[2]}))),y1=std::min(H-1,int(std::max({sy[0],sy[1],sy[2]}))+1);
        for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) { const double px=x+.5,py=y+.5,w0=((sx[1]-px)*(sy[2]-py)-(sx[2]-px)*(sy[1]-py))/op,w1=((sx[2]-px)*(sy[0]-py)-(sx[0]-px)*(sy[2]-py))/op,w2=1.-w0-w1; if(w0<0. || w1<0. || w2<0.) continue; const double iz=w0/sz[0]+w1/sz[1]+w2/sz[2],zz=1./iz; const size_t c=size_t(y*W+x); if(zz>=z[c]) continue; z[c]=float(zz);
            const V3 nr=Een((nn[0]*(w0/sz[0])+nn[1]*(w1/sz[1])+nn[2]*(w2/sz[2]))*zz),p=(pp[0]*(w0/sz[0])+pp[1]*(w1/sz[1])+pp[2]*(w2/sz[2]))*zz,v=Een(oog-p),hh=Een(v+zon); const double di=std::max(0.,Dot(nr,zon)),sp=s==Mat?.05*std::pow(std::max(0.,Dot(nr,hh)),24.):.55*std::pow(std::max(0.,Dot(nr,hh)),160.)+.10*std::pow(1.-std::max(0.,Dot(nr,v)),4.); const double licht=s>=Licht0 && s<=Lamp?1.3:.95*di+.28+.14*nr.z; kl[c]=kleur*licht+V3{sp,sp,sp}; } } }
    std::FILE* o=std::fopen(a[2],"wb"); std::fprintf(o,"P6\n%d %d\n255\n",W/M,H/M); for(int j=0;j<H/M;j++) for(int i=0;i<W/M;i++) { V3 c; for(int y=0;y<M;y++) for(int x=0;x<M;x++) c=c+kl[size_t((j*M+y)*W+i*M+x)]; for(double q:{c.x,c.y,c.z}) { q/=M*M; q=q<.0031308?q*12.92:1.055*std::pow(q,1./2.4)-.055; std::fputc(int(std::clamp(q,0.,1.)*255.+.5),o); } } std::fclose(o);
}
