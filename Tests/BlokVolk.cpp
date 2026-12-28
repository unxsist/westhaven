// Who lives on the island of blocks (IslandBlokVolk.cpp), and the block that goes boom (IslandBlokWereld.cpp).
//   BlokVolk [leven|graven|hand|kist|boem|dozen]
#include "IslandBlokWereld.h"
#include "IslandBlokPop.h"
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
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
constexpr double Dt=1./60.; int slecht=0;
std::string S(const char* f,...) { char b[400]; va_list a; va_start(a,f); std::vsnprintf(b,sizeof b,f,a); va_end(a); return b; }
void Must(bool goed,const std::string& wat,const std::string& erbij="") { std::printf("  %s  %s%s%s\n",goed?"ok  ":"FAIL",wat.c_str(),erbij.empty()?"":": ",erbij.c_str()); slecht+=!goed; }
int Vl(double a) { return int(std::floor(a)); }
struct Spel { Wereld w; Spel() { w.g=Basis(); } void Zet(double x,double y,double z) { w.v=Voeten{}; w.v.x=x; w.v.y=y; w.v.z=w.v.grond=Stahoogte(w.g,x,y,z); } void Tik(double yaw=0.,bool hij=true) { w.volk.Stap(w,w.v.x,w.v.y,w.v.z,yaw,hij,Dt); w.Leeft(Dt); } };
bool In(const Wereld& w,const Wezen& q) { return Dicht(w.g,q.x,q.y,q.z+.12,Straal(q.dier)*.45,.3); }

void Leven()
{
    std::puts("they live there:"); auto s=std::make_unique<Spel>(); Wereld& w=s->w; std::mt19937 r(5); int nooit=0,nat=0,muur=0,weg=0,sprong=0,thuis=0; double ver=0.; std::vector<int> gezien; std::vector<double> liep;
    // Round the island by the places where somebody lives, two minutes at each: he stands there and looks.
    const double plek[][3]={{45.,56.,12.},{74.,56.,12.},{54.,88.,12.},{62.,34.,12.},{66.,106.,12.},{26.,86.,6.},{70.,122.,12.},{120.,150.,12.},{76.,177.,4.},{100.,68.,12.},{98.,86.,46.}}; long beeld=0; const auto t0=std::chrono::steady_clock::now();
    for(const auto& p:plek) {
        s->Zet(p[0],p[1],p[2]); if(gezien.empty()) { s->Tik(); gezien.assign(w.volk.wie.size(),0); liep.assign(w.volk.wie.size(),0.); } std::vector<double> kort(w.volk.wie.size(),0.);
        for(double t=0.;t<60.;t+=Dt) { const auto was=w.volk.wie; s->Tik(t*.3); ++beeld;
            for(size_t n=0;n<w.volk.wie.size();n++) { const Wezen& q=w.volk.wie[n]; if(!q.is || std::hypot(q.x-p[0],q.y-p[1])>50.) continue; if(t>5.) ++gezien[n]; if(q.dier==Dier::Bij) continue; if(was[n].is && q.maat<was[n].maat) ++thuis; else if(was[n].is && q.maat<1.) {} else if(was[n].is) { const double d=std::hypot(q.x-was[n].x,q.y-was[n].y); liep[n]+=d; if(d>.2 || std::abs(q.z-was[n].z)>.3) { if(++sprong<6) std::printf("    %d of kind %d from %.2f %.2f %.2f to %.2f %.2f %.2f, leads %d\n",int(n),int(q.dier),was[n].x,was[n].y,was[n].z,q.x,q.y,q.z,q.leidt); } }
                if(In(w,q)) { kort[n]+=Dt; if(kort[n]>.5) ++muur; } else kort[n]=0.; if(w.g.Nat(Vl(q.x),Vl(q.y),Vl(q.z+.1-Onder))) { if(nat++%600==0) std::printf("    %d of kind %d in the water at %.2f %.2f %.2f\n",int(n),int(q.dier),q.x,q.y,q.z); } ver=std::max(ver,std::hypot(q.x-q.hx,q.y-q.hy)-q.ruim); } }
    }
    const double kost=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()/double(beeld)*1.e6; double stil=1.e9,tot=0.; int wie=0; for(size_t n=0;n<gezien.size();n++) { nooit+=!gezien[n]; if(!gezien[n]) std::printf("    never seen: %d of kind %d at %.0f %.0f\n",int(n),int(w.volk.wie[n].dier),w.volk.wie[n].hx,w.volk.wie[n].hy); if(w.volk.wie[n].dier!=Dier::Bij) { tot+=liep[n]; if(liep[n]<stil) { stil=liep[n]; wie=int(n); } } }
    Must(!nooit,"every one of them is there",S("%d of them, %d never seen",int(gezien.size()),nooit)); Must(!muur && !nat && !weg,"nobody in a wall or in the water",S("%d and %d pictures",muur,nat)); Must(!sprong,"and nobody jumps from one place to another",S("%d times; put back at home %d times",sprong,thuis)); Must(ver<3.,"they stay round their own place",S("%.1f m too far at the most",ver)); if(stil<2.) { const Wezen& q=w.volk.wie[size_t(wie)]; std::printf("    lazy: %d at %.2f %.2f %.2f goes %d to %.1f %.1f stuck %.2f rest %.1f speed %.2f\n",wie,q.x,q.y,q.z,q.gaat,q.dx,q.dy,q.vast,q.rust,q.snel); } Must(stil>1.,"and all of them walk about",S("%.0f m together, the laziest %.1f m (%d)",tot,stil,wie)); std::printf("    %.1f us a picture\n",kost); Must(kost<400.,"it costs next to nothing");
}

void Graven()
{
    std::puts("he digs and builds round them:"); std::mt19937 r(11); long muur=0,beelden=0; int weg=0,terug=0; double ergst=0.;
    for(int beurt=0;beurt<6;beurt++) {
        auto s=std::make_unique<Spel>(); Wereld& w=s->w; const double px=beurt%3==0?45.:beurt%3==1?74.:52.,py=beurt%3==0?50.:beurt%3==1?56.:82.; s->Zet(px,py,12.); w.stappen.emplace_back(); for(int n=0;n<60;n++) s->Tik(); std::vector<double> kort(w.volk.wie.size(),0.);
        for(double t=0.;t<40.;t+=Dt) {
            if(r()%4==0) for(const Wezen& q:w.volk.wie) if(q.is && std::hypot(q.x-px,q.y-py)<25. && r()%50==0) { const int i=Vl(q.x)+int(r()%3)-1,j=Vl(q.y)+int(r()%3)-1,k=Vl(q.z+.1-Onder)+int(r()%4)-2; if(Binnen(i,j,k) && k>0 && w.g.At(i,j,k)!=Kist && w.g.At(i,j,k)!=Bodem) w.Zet(Plek(i,j,k),r()%2?uint8_t(Lucht):r()%3?uint8_t(Steen):uint8_t(Plank),&w.stappen.back()); }
            s->Tik(); for(size_t n=0;n<w.volk.wie.size();n++) { const Wezen& q=w.volk.wie[n]; if(!q.is || q.dier==Dier::Bij || std::hypot(q.x-px,q.y-py)>25.) { kort[n]=0.; continue; } ++beelden; if(In(w,q)) { kort[n]+=Dt; ergst=std::max(ergst,kort[n]); if(kort[n]>1.) ++muur; } else kort[n]=0.; }
        }
        for(int n=0;n<600;n++) s->Tik();
        for(const Wezen& q:w.volk.wie) if(std::hypot(q.hx-px,q.hy-py)<25.) { ++weg; terug+=q.is; }
    }
    Must(muur<beelden/2000,"what is built through them lets them go",S("longest in a block %.2f s",ergst)); Must(terug>=weg-2,"and they are there still",S("%d of %d",terug,weg));
}

void Hand()
{
    std::puts("with something in his hand:"); auto s=std::make_unique<Spel>(); Wereld& w=s->w; s->Zet(75.,56.,12.); w.rij[0]=Hooi; w.vak=0; for(int n=0;n<60*12;n++) s->Tik(); int bij=0; for(const Wezen& q:w.volk.wie) bij+=q.volgt; Must(bij>=2,"with hay in his hand they come to him",S("%d come",bij));
    // He walks away over the meadow and they come along.
    double x=75.,y=56.; for(double t=0.;t<12.;t+=Dt) { x-=1.2*Dt; const double h=Stahoogte(w.g,x,y,w.v.z); w.v.x=x; w.v.z=h; s->Tik(3.1); } int mee=0; for(const Wezen& q:w.volk.wie) mee+=q.volgt && std::hypot(q.x-x,q.y-y)<6.; Must(mee>=1,"and walk along with him",S("%d",mee));
    // A stroke with a block of gold in his hand, and that is its wool.
    int schaap=-1; w.rij[0]=Goud; for(size_t n=0;n<w.volk.wie.size() && schaap<0;n++) if(w.volk.wie[n].dier==Dier::Schaap && w.volk.wie[n].is) schaap=int(n); { const Wezen q=w.volk.wie[size_t(schaap)]; for(int d=0;d<8;d++) { const double a=d*.785,bx=q.x+1.3*std::cos(a),by=q.y+1.3*std::sin(a); if(Past(w.g,bx,by,Stahoogte(w.g,bx,by,q.z)+.02)) { s->Zet(bx,by,q.z); s->Tik(a+3.14159); if(w.volk.bij==schaap) break; } } }
    const bool kan=w.volk.bij==schaap && w.Knop()==3; const unsigned was=w.volk.stempel; w.volk.Aai(w); Must(kan && w.volk.wie[size_t(schaap)].kleur==Goud && w.volk.stempel!=was,"a sheep of gold"); const std::string b=w.BewaarLeven(); auto s2=std::make_unique<Spel>(); Must(s2->w.LeesLeven(b) && s2->w.volk.wie[size_t(schaap)].kleur==Goud,"and it is that again tomorrow",S("%.0f bytes",double(b.size()))); Must(!s2->w.LeesLeven("LEVEN1") && !s2->w.LeesLeven("onzin"),"nonsense is not read");
}

void Kisten_()
{
    std::puts("the chests:"); auto s=std::make_unique<Spel>(); Wereld& w=s->w; int heen=0; double tijd=0.; std::vector<Cel> pad; for(size_t n=0;n<Kisten().size();n++) { const Cel c=Uit(Kisten()[n]); bool is=false; const Cel van{57,79,Vl(Stahoogte(w.g,57.5,79.5,10.)-Onder+.05)}; for(const auto& d:{std::pair{1,0},{-1,0},{0,1},{0,-1}}) { const auto t0=std::chrono::steady_clock::now(); if(!is && Route(w.g,van,{c.i+d.first,c.j+d.second,c.k},pad)) is=true; tijd=std::max(tijd,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1.e3); } heen+=is; std::printf("    chest %2d at %3d %3d %3d: %s\n",int(n),c.i,c.j,c.k,is?S("%d steps from the square",int(pad.size())).c_str():"no way on foot"); }
    Must(heen>=int(Kisten().size())*3/5,"there is a way to most of them",S("%d of %d, %.1f ms at the most",heen,int(Kisten().size()),tijd));
    // The cat on the square walks to the nearest, and he walks after it, with a rest on the way.
    s->Zet(57.,81.,10.); int kat=-1; for(int n=0;n<120;n++) s->Tik(); for(size_t n=0;n<w.volk.wie.size() && kat<0;n++) if(w.volk.wie[n].dier==Dier::Kat && w.volk.wie[n].is) kat=int(n); const auto naar=[&] { const Wezen& q=w.volk.wie[size_t(kat)]; return std::atan2(q.y-w.v.y,q.x-w.v.x); };
    { const Wezen& q=w.volk.wie[size_t(kat)]; w.v.x=q.x-1.2; w.v.y=q.y; w.v.z=q.z; s->Tik(naar()); } w.volk.bij=kat; Must(w.volk.Aai(w) && w.volk.wie[size_t(kat)].leidt>=0,"stroked, the cat goes ahead"); const int kist=w.volk.wie[size_t(kat)].leidt; double t=0.; bool er=false,wacht=true; if(kist>=0) { const Cel c=Uit(Kisten()[size_t(kist)]);
        for(;t<180. && !er;t+=Dt) { const Wezen q=w.volk.wie[size_t(kat)]; if(q.leidt<0) break; const double a=std::atan2(q.y-w.v.y,q.x-w.v.x),d=std::hypot(q.y-w.v.y,q.x-w.v.x); if(t>4. && t<12.) { wacht&=d<14.; } else if(d>1.5) { w.v.x+=4.2*Dt*std::cos(a); w.v.y+=4.2*Dt*std::sin(a); w.v.z=q.z; } s->Tik(a); er=std::hypot(w.v.x-c.i-.5,w.v.y-c.j-.5)<3.2; }
        Must(er && wacht,"it waits when he stays behind, and they get there",S("%.0f s, %d steps",t,int(w.volk.spoor.size()))); w.Open(kist); for(int n=0;n<60;n++) s->Tik(); Must(w.volk.wie[size_t(kat)].leidt<0 && w.volk.wie[size_t(kat)].blij>0.,"and then it is glad"); }
    // And somebody of the village points the way.
    int mens=-1; for(size_t n=0;n<w.volk.wie.size();n++) if(w.volk.wie[n].dier==Dier::Mens && w.volk.wie[n].kleur==3) mens=int(n); s->Zet(w.volk.wie[size_t(mens)].hx,w.volk.wie[size_t(mens)].hy,10.); for(int n=0;n<120;n++) s->Tik(); int hoi=0; for(const auto& g:w.gebeurd) hoi+=g.wat==Wat::Hoi; w.volk.bij=mens; Must(hoi>0 && w.volk.Aai(w) && w.volk.wijs.size()>2,"the people wave, and point the way",S("%d waves, %d steps",hoi,int(w.volk.wijs.size())));
}

void Boemt()
{
    std::puts("boom:"); std::mt19937 r(3); int ergst=0,kapot=0,drempel=0,vast=0; double hoogst=0.; int ketting=0;
    for(int n=0;n<40;n++) {
        auto s=std::make_unique<Spel>(); Wereld& w=s->w; double x=10.+double(r()%170u),y=10.+double(r()%170u); if(n==0) { x=39.5; y=84.5; } if(n==1) { const Cel c=Uit(Kisten()[0]); x=c.i+1.5; y=c.j+.5; } const double h=Stahoogte(w.g,x,y,55.); if(h<0.) continue; s->Zet(x,y,55.); const std::vector<uint8_t> was=w.g.Alles(); const Cel c{Vl(x)+2,Vl(y),Vl(h-Onder+.05)}; if(!Binnen(c.i,c.j,c.k+6)) continue;
        w.stappen.emplace_back(); const int stuks=n%4==3?5:1; for(int q=0;q<stuks;q++) if(Binnen(c.i+q*2,c.j,c.k)) w.Zet(Plek(c.i+q*2,c.j,c.k),Boemblok,&w.stappen.back()); const std::vector<uint8_t> met=w.g.Alles(); const size_t stap=w.stappen.size();
        w.Steek(Plek(c.i,c.j,c.k)); int knallen=0; const size_t eerst=w.gebeurd.size(); for(double t=0.;t<7.;t+=Dt) { Wil wil; Loop(w.g,w.v,wil,Dt); s->Tik(); hoogst=std::max(hoogst,w.v.z-h); } for(size_t q=eerst;q<w.gebeurd.size();q++) knallen+=w.gebeurd[q].wat==Wat::Boem; ketting=std::max(ketting,knallen); int weg=0; for(size_t q=0;q<was.size();q++) { weg+=met[q]!=w.g.Alles()[q]; kapot+=met[q]==Kist && w.g.Alles()[q]!=Kist; } ergst=std::max(ergst,weg); for(int j=-1;j<=1;j++) if(n==0) drempel+=met[size_t(Plek(38,84+j,11))]!=w.g.Alles()[size_t(Plek(38,84+j,11))];
        if(w.v.klem>.3 || w.g.Vast(Vl(w.v.x),Vl(w.v.y),Vl(w.v.z+.9-Onder))) { ++vast; std::printf("    he is stuck at %.2f %.2f %.2f, bang at %d %d %d\n",w.v.x,w.v.y,w.v.z,c.i,c.j,c.k); } if(!w.boem.empty()) { ++vast; std::puts("    still trembling"); } if(weg<1) { ++vast; std::printf("    nothing happened at %d %d %d\n",c.i,c.j,c.k); } int keer=0; while(w.stappen.size()>stap && keer++<4) w.Terug(); int over=0; for(size_t q=0;q<was.size();q++) over+=met[q]!=w.g.Alles()[q]; if(over || keer>1) { std::printf("    %d blocks not back after %d times R\n",over,keer); ++slecht; }
    }
    Must(!kapot && !drempel,"no chest is lost, and the threshold of the gate stays"); Must(ergst>20 && ergst<700,"a good hole, and R brings back all of it",S("%d blocks at the most, %d bangs in a row",ergst,ketting)); Must(hoogst>2. && hoogst<9. && !vast,"he makes a leap and comes down well",S("%.1f m up",hoogst)); Must(ketting>=4,"one sets off the next");
}

void Dozen_()
{
    std::puts("the boxes:"); Volk v; v.Lees("VOLK1"); std::mt19937 r(2); const auto u=[&](double a,double b) { return a+(b-a)*double(r()%10000)*.0001; }; int anders=0; size_t meest=0,tot=0; double laagst=0.; std::vector<Doos> d;
    for(Wezen q:v.wie) { size_t eerst=0; for(int n=0;n<300;n++) { q.is=true; q.maat=n?u(.3,1.):1.; q.tijd=u(0.,60.); q.pas=u(0.,9.); q.snel=u(0.,3.); q.kijk=u(-1.,1.); q.eet=u(0.,1.); q.zit=u(0.,1.); q.blij=n%3?0.:u(0.,1.); q.hoi=n%4?0.:u(0.,2.); q.ja=n%5?0.:u(0.,1.5); q.wijst=n%6?0.:u(0.,4.); q.wyaw=u(-3.,3.); d.clear(); WezenDozen(q,d); if(!n) { eerst=d.size(); tot+=eerst; } anders+=d.size()!=eerst; meest=std::max(meest,d.size()); for(const Doos& e:d) { laagst=std::min(laagst,e.p[2]-e.s[2]*.72); if(!std::isfinite(e.p[0]+e.q[0]+e.s[0])) ++anders; } } }
    Must(!anders && meest<=size_t(Hoogstens),"as many boxes whatever it does",S("%d at the most, %d together",int(meest),int(tot))); Must(laagst>-.25,"and none of them under the ground",S("%.2f m",laagst));
}
}
int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IOLBF,1024); const auto doe=[&](const char* w) { return argc<2 || !std::strcmp(argv[1],w); };
    if(doe("leven")) Leven();
    if(doe("graven")) Graven();
    if(doe("hand")) Hand();
    if(doe("kist")) Kisten_();
    if(doe("boem")) Boemt();
    if(doe("dozen")) Dozen_();
    std::printf(slecht?"BlokVolk: %d WRONG\n":"BlokVolk: good\n",slecht); return slecht?1:0;
}
