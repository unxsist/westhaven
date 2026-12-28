// The mine cart on the island of blocks (IslandBlokKar.cpp).      BlokKar [mijn|eigen|stuk|wild n]
#include "IslandBlokWereld.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
#include <string>
using namespace island::blok;
#ifdef LOS
namespace island::blok { const Doorgang& Hier() { static const Doorgang d{HoekX+38.5,HoekY+84.5,9.,0.,2.5,5.}; return d; } const Doorgang& Tuin() { return Hier(); } }
#endif
namespace
{
constexpr double Dt=1./60.,Pi=3.14159265; int slecht=0;
std::string S(const char* f,...) { char b[400]; va_list a; va_start(a,f); std::vsnprintf(b,sizeof b,f,a); va_end(a); return b; }
void Must(bool goed,const std::string& wat,const std::string& erbij="") { std::printf("  %s  %s%s%s\n",goed?"ok  ":"FAIL",wat.c_str(),erbij.empty()?"":": ",erbij.c_str()); slecht+=!goed; }
double Om(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
// One ride, and how smooth it is: the sharpest bend, how hard it goes up and down, and whether it ever jumps.
struct Rit1
{
    std::unique_ptr<Wereld> w=std::make_unique<Wereld>(); double px=0.,py=0.,pz=0.; double snelst=0.,bocht=0.,sprong=0.,knik=0.,ver=0.; double wyaw=0.,wx=0.,wy=0.,wz=0.,wh=0.; bool had=false; int muur=0,stoot=0;
    Rit1() { w->g=Basis(); }
    void Hier1(double x,double y,double z) { px=x; py=y; pz=Stahoogte(w->g,x,y,z); }
    void Tik(double gas=0.) { Kar& k=w->kar; k.Stap(*w,gas,px,py,pz,0.,true,Dt); if(k.zit) { px=k.x; py=k.y; pz=k.z+Kar::Zit; } if(k.is && k.zit) { if(had) { const double d=std::sqrt((k.x-wx)*(k.x-wx)+(k.y-wy)*(k.y-wy)+(k.z-wz)*(k.z-wz)); ver+=d; sprong=std::max(sprong,d); bocht=std::max(bocht,std::abs(Om(k.yaw-wyaw))/Dt); knik=std::max(knik,std::abs(k.helt-wh)/Dt); } snelst=std::max(snelst,std::abs(k.v)); wx=k.x; wy=k.y; wz=k.z; wyaw=k.yaw; wh=k.helt; had=true; muur+=w->g.Vast(int(std::floor(k.x)),int(std::floor(k.y)),int(std::floor(k.z+.5-Onder))); } else had=false; }
    void Rail(int i,int j,int z) { const int k=int(z-Onder); w->g.Zet(i,j,k-1,Plank); w->Zet(Plek(i,j,k),Spoor,nullptr); }
};
void Mijn()
{
    std::puts("in the mine:"); Rit1 r; r.Hier1(103.5,61.5,12.); for(int n=0;n<60;n++) r.Tik(); Kar& k=r.w->kar; Must(k.is && !k.zit,"the cart stands at the gate of the mine",S("at %.1f %.1f %.1f, %d rails, %.0f m",k.x,k.y,k.z,k.Baan().stukken,k.Baan().Lang())); if(!k.is) return;
    k.In(*r.w); double laagst=99.,t=0.; int keer=0; double tk=0.; for(;t<40.;t+=Dt) { const double v=k.v; r.Tik(t>3.?1.:0.); laagst=std::min(laagst,k.z); if(std::abs(k.v)<.05 && std::abs(v)>.05 && t>1.) { ++keer; if(keer==1) { tk=t; std::printf("    first stop at %.1f %.1f %.1f, %.1f m along\n",k.x,k.y,k.z,k.Waar()); } } }
    Must(k.Baan().Lang()>25. && laagst<4.5,"down into the great hall",S("%.0f m, down to %.1f, first at the end after %.1f s",k.Baan().Lang(),laagst,tk)); Must(keer>=2 && k.zit,"and back by itself, and down again",S("%d times at an end",keer)); Must(r.snelst<13. && r.sprong<.3,"never faster than is nice",S("%.1f m/s",r.snelst)); Must(r.bocht<6.5 && r.knik<4.,"smooth",S("turns %.1f rad/s, tips %.1f rad/s at the most",r.bocht,r.knik)); Must(!r.muur,"never through a wall",S("%d pictures",r.muur));
    double x=0.,y=0.,z=0.; k.Uit(*r.w,x,y,z); Must(!k.zit && Past(r.w->g,x,y,z+.02) && std::hypot(x-k.x,y-k.y)>.8,"he steps out beside it");
}
void Eigen()
{
    std::puts("rails of his own:"); Rit1 r; const int x0=60,y0=48; for(int j=-3;j<12;j++) for(int i=-3;i<16;i++) for(int k=0;k<9;k++) r.w->g.Zet(x0+i,y0+j,int(9-Onder)-1+k,k?Lucht:Gras);
    // Round: twelve by eight, with a hill of three.
    const int hoog[13]={0,0,1,2,3,3,3,2,1,0,0,0,0}; for(int i=0;i<=12;i++) r.Rail(x0+i,y0,9+hoog[i]); for(int j=1;j<=8;j++) { r.Rail(x0+12,y0+j,9); r.Rail(x0,y0+j,9); } for(int i=1;i<12;i++) r.Rail(x0+i,y0+8,9);
    r.Hier1(x0+4.5,y0+6.5,9.); for(int n=0;n<60;n++) r.Tik(); Kar& k=r.w->kar; Must(k.is && k.Baan().rond,"the cart comes to the rails that he laid himself, and they go round",S("%d rails, %.0f m",k.Baan().stukken,k.Baan().Lang())); if(!k.is) return;
    k.In(*r.w); double hoogst=0.; for(double t=0.;t<30.;t+=Dt) { r.Tik(t>15.?1.:0.); hoogst=std::max(hoogst,k.z); } Must(r.ver>150. && hoogst>11.5,"round and round, over the hill",S("%.0f m in 30 s, up to %.1f",r.ver,hoogst)); Must(r.bocht<9. && r.sprong<.3 && !r.muur,"smooth",S("turns %.1f rad/s, tips %.1f, %.2f m in a picture",r.bocht,r.knik,r.sprong));
    for(double t=0.;t<4.;t+=Dt) r.Tik(-1.);
    Must(k.v<-2.,"back it goes backwards",S("%.1f m/s",k.v));
    // Somebody lays a block on the rails, and somebody takes a rail away.
    r.w->Zet(Plek(x0+6,y0+8,int(9-Onder)),Steen,nullptr); for(double t=0.;t<20.;t+=Dt) r.Tik(); Must(k.is && k.zit && !r.muur,"with a block on the rails it goes to and fro",S("%.1f %.1f, %d pictures in a block",k.x-x0,k.y-y0,r.muur));
    double x=0.,y=0.,z=0.; k.Uit(*r.w,x,y,z); Must(Past(r.w->g,x,y,z+.02),"and out"); r.Hier1(101.5,60.5,12.); for(int n=0;n<90;n++) r.Tik(); Must(k.is && std::hypot(k.x-100.,k.y-61.)<5.,"at the mine it stands there again",S("%.1f %.1f",k.x,k.y));
}
int Wild(int n0,int veel)
{
    int stuk=0; double meest=0.,schoks=0.; for(int n=n0;n<n0+veel;n++) {
        std::mt19937 q(unsigned(n)*7919u+1u); Rit1 r; const int x0=60,y0=50; for(int j=-14;j<=14;j++) for(int i=-14;i<=14;i++) for(int k=0;k<14;k++) r.w->g.Zet(x0+i,y0+j,int(9-Onder)-1+k,k?Lucht:Gras);
        // A row that somebody of four lays: on and on, corners, up and down, gaps, over itself.
        int i=0,j=0,d=0,z=9; for(int s=0;s<60;s++) { if(std::abs(i)<13 && std::abs(j)<13 && q()%14) r.Rail(x0+i,y0+j,z); if(q()%5==0) d=(d+(q()%2?1:3))%4; if(q()%4==0) z=std::max(9,std::min(15,z+(q()%2?1:-1))); i=std::max(-13,std::min(13,i+(d==0)-(d==2))); j=std::max(-13,std::min(13,j+(d==1)-(d==3))); }
        r.px=x0+.5; r.py=y0+.5; r.pz=9.; for(int m=0;m<60;m++) r.Tik(); Kar& k=r.w->kar; if(!k.is) continue; k.In(*r.w); double gas=0.,klok=0.; for(double t=0.;t<40.;t+=Dt) { if((klok-=Dt)<0.) { klok=.3+double(q()%30)*.1; gas=double(q()%21)*.1-1.; if(q()%3==0) { const int a=x0+int(q()%27)-13,b=y0+int(q()%27)-13,c=int(9-Onder)+int(q()%5); r.w->Zet(Plek(a,b,c),q()%2?uint8_t(Lucht):q()%2?uint8_t(Steen):uint8_t(Spoor),nullptr); } } r.Tik(gas); if(!std::isfinite(k.x+k.y+k.z+k.v+k.yaw)) { std::printf("  FAIL  not a number, %d\n",n); return 1; } }
        meest=std::max(meest,r.bocht); schoks=std::max(schoks,r.sprong); if(r.sprong>.8 || std::abs(k.x-x0)>30.) { ++stuk; std::printf("    %d: %.2f m in one picture, now %.1f %.1f %.1f\n",n,r.sprong,k.x-x0,k.y-y0,k.z); }
    }
    std::printf("  %d rows of rails: %d wrong, turns %.1f rad/s, %.2f m in a picture at the most\n",veel,stuk,meest,schoks); return stuk;
}
}
int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IOLBF,1024); const auto doe=[&](const char* w) { return argc<2 || !std::strcmp(argv[1],w); };
    if(doe("mijn")) Mijn();
    if(doe("eigen")) Eigen();
    if(doe("wild")) slecht+=Wild(argc>2?std::atoi(argv[2]):1,argc>3?std::atoi(argv[3]):60);
    std::printf(slecht?"BlokKar: %d WRONG\n":"BlokKar: good\n",slecht); return slecht?1:0;
}
