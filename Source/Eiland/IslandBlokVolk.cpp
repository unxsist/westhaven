// See IslandBlokVolk.h.
#include "IslandBlokWereld.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::blok
{
namespace
{
constexpr double Pi=3.14159265358979;
int Vl(double a) { return int(std::floor(a)); }
double Om(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
double Mee(double k,double dt) { return 1.-std::exp(-k*dt); }
struct Woont { Dier dier; uint8_t kleur; double x,y,z,ruim; };
// The farm, the meadows, the village, the pink wood, the jungle, the desert, the strip.
constexpr Woont Wonen[]={
    {Dier::Koe,0,45.5,48.5,9.,4.},{Dier::Koe,1,42.5,50.5,9.,4.},{Dier::Koe,0,62.5,56.5,9.,9.},{Dier::Koe,1,67.5,62.5,9.,9.},
    {Dier::Varken,0,44.5,46.5,9.,4.},{Dier::Varken,1,34.5,53.5,9.,5.},{Dier::Varken,0,41.5,55.5,9.,6.},
    {Dier::Kip,0,31.5,53.5,9.,4.},{Dier::Kip,1,33.5,56.5,9.,4.},{Dier::Kip,2,38.5,56.5,9.,5.},{Dier::Kip,0,40.5,58.5,9.,5.},{Dier::Kip,1,46.5,98.5,9.,6.},
    {Dier::Schaap,WolWit,74.5,56.5,9.,9.},{Dier::Schaap,WolWit,79.5,53.5,9.,9.},{Dier::Schaap,WolGrijs,71.5,50.5,9.,9.},{Dier::Schaap,WolWit,83.5,60.5,9.,9.},{Dier::Schaap,WolRoze,62.5,34.5,9.,9.},{Dier::Schaap,WolWit,64.5,105.5,9.,8.},{Dier::Schaap,WolGrijs,69.5,110.5,9.,8.},
    {Dier::Bij,0,46.5,64.5,9.,6.},{Dier::Bij,0,58.5,30.5,9.,7.},{Dier::Bij,0,68.5,38.5,9.,7.},{Dier::Bij,0,82.5,72.5,9.,7.},{Dier::Bij,0,52.5,112.5,9.,7.},{Dier::Bij,0,103.5,86.5,42.,5.},
    {Dier::Kat,0,57.5,79.5,9.,7.},{Dier::Kat,1,30.5,46.5,9.,6.},{Dier::Kat,2,92.5,84.5,42.,5.},
    {Dier::Mens,0,48.5,80.5,9.,4.},{Dier::Mens,1,35.5,53.5,9.,5.},{Dier::Mens,2,20.5,85.5,2.,4.},{Dier::Mens,3,58.5,88.5,9.,6.},{Dier::Mens,4,31.5,38.5,5.,5.},{Dier::Mens,5,61.5,124.5,9.,6.},{Dier::Mens,6,120.5,146.5,8.,6.},{Dier::Mens,7,66.5,177.5,2.,8.},{Dier::Mens,8,101.5,66.5,9.,5.}};
constexpr double Tempo[]={.9,1.0,.8,1.1,1.5,1.3,1.15},Hoogte[]={1.05,.75,1.25,.6,.5,.55,1.55},Dik[]={.42,.36,.5,.2,.18,.18,.26};
bool Lekker(uint8_t s) { return s==Hooi || s==Koren || s==BloemRood || s==BloemGeel || s==BloemBlauw || s==Pompoen || s==HoogGras; }
bool Staat(const Grond& g,double x,double y,double z,Dier d) { return Past(g,x,y,z+.02,Hoogte[int(d)],Dik[int(d)]*.9) && !g.Nat(Vl(x),Vl(y),Vl(z+.1-Onder)); }
}
bool Erin(const Grond& g,double x,double y,double z) { const int k=Vl(z-Onder); const Aard& a=Van(g.At(Vl(x),Vl(y),k)); return a.Vast() && a.vorm!=Vorm::Paal && z<Onder+k+a.Top(); }      // this point is in a block
double Lengte(Dier d) { return Hoogte[int(d)]; }
double Straal(Dier d) { return Dik[int(d)]; }

void Volk::Maak()
{
    for(const Woont& t:Wonen) { Wezen q; q.dier=t.dier; q.kleur=t.kleur; q.hx=t.x; q.hy=t.y; q.hz=t.z; q.ruim=t.ruim; q.tijd=Lot(0.,40.); q.yaw=Lot(-3.,3.); q.rust=Lot(0.,6.); q.stem=Lot(3.,25.); wie.push_back(q); }
}

// Down on a place near there where it can stand: from the middle outwards.
bool Volk::Neer(const Wereld& w,Wezen& q,double x,double y,double z)
{
    for(int n=0;n<90;n++) {
        const double r=.75*std::sqrt(double(n)),a=n*2.39996,px=Vl(x+r*std::cos(a))+.5,py=Vl(y+r*std::sin(a))+.5; if(r>std::max(3.,q.ruim)) break;
        for(double van:{z+1.5,z+7.,z-3.}) { const double h=Stahoogte(w.g,px,py,van); if(h<-50. || std::abs(h-z)>9. || !Staat(w.g,px,py,h,q.dier)) continue; q.x=px; q.y=py; q.z=h; q.vz=0.; q.gaat=false; q.rust=Lot(.5,3.); q.is=true; return true; }
    }
    return false;
}

// A step on the way: a block up or down it walks; anything else stops it, and then it wants to go somewhere else.
void Volk::Loop(const Wereld& w,Wezen& q,double tx,double ty,double tempo,double dt)
{
    const double dx=tx-q.x,dy=ty-q.y,ver=std::hypot(dx,dy),wil=ver<.15?0.:std::min(tempo,ver*2.4); q.snel+=(wil-q.snel)*Mee(5.,dt); if(ver<.15) { q.gaat=false; return; }
    const double richt=std::atan2(dy,dx),draai=Om(richt-q.yaw); q.yaw=Om(q.yaw+std::clamp(draai,-dt*4.5,dt*4.5)); const double kan=std::max(0.,std::cos(draai)),stap=std::min(ver,q.snel*kan*dt); if(stap<1.e-6) return;
    const double cx=dx/ver,cy=dy/ver,ahead=Dik[int(q.dier)]+.12; bool goed=true; double h=Stahoogte(w.g,q.x+cx*(stap+ahead*.7),q.y+cy*(stap+ahead*.7),q.z+.46);
    if(h<-50. || h<q.z-1.1 || w.g.Nat(Vl(q.x+cx*(stap+ahead*.7)),Vl(q.y+cy*(stap+ahead*.7)),Vl(h+.1-Onder)) || !Staat(w.g,q.x+cx*stap,q.y+cy*stap,std::max(h,q.z),q.dier)) goed=false;
    if(!goed) { q.vast+=dt; q.snel*=1.-Mee(10.,dt); return; }
    q.vast=std::max(0.,q.vast-dt*2.); q.x+=cx*stap; q.y+=cy*stap; q.pas+=stap; if(h>q.z+.02 && h<q.z+1.06) { q.z=std::min(h,q.z+std::max(2.6,q.snel*1.6)*dt); q.vz=0.; }
}

void Volk::Stap(Wereld& w,double px,double py,double pz,double pyaw,bool hij,double dt)
{
    if(wie.empty()) Maak();
    dt=std::min(dt,.1); bij=-1; kost=1.e9; kijkt=pyaw; double beste=1.e9; const uint8_t hand=w.Hand();
    for(size_t n=0;n<wie.size();n++) {
        Wezen& q=wie[n]; q.tijd+=dt; const bool vliegt=q.dier==Dier::Bij; const double ver=std::hypot(q.is?q.x-px:q.hx-px,q.is?q.y-py:q.hy-py);
        if(ver>85. && q.leidt<0) continue;                       // nobody sees it: it waits
        if(!q.is) { if((q.zoekt-=dt)<0.) { q.zoekt=3.+Lot(0.,2.); if(Neer(w,q,q.hx,q.hy,q.hz)) { q.maat=ver>40.?1.:0.; if(vliegt) q.z+=1.4; } } continue; }
        q.maat=std::min(1.,q.maat+dt*3.); q.blij=std::max(0.,q.blij-dt); q.hoi=std::max(0.,q.hoi-dt); q.ja=std::max(0.,q.ja-dt); q.wijst=std::max(0.,q.wijst-dt);
        const double dx=px-q.x,dy=py-q.y,dz=pz-q.z,naar=std::atan2(dy,dx); const bool ziet=hij && ver<7. && std::abs(dz)<4.; q.zag=ziet?q.zag:q.zag+dt;
        double wilkijk=0.,wileet=0.,wilzit=0.,wilknik=0.;

        if(vliegt) {
            // A bee: round and round over the flowers, never still.
            if((q.rust-=dt)<0.) { q.rust=Lot(1.2,3.6); q.dx=q.hx+Lot(-1.,1.)*q.ruim; q.dy=q.hy+Lot(-1.,1.)*q.ruim; } const double tx=q.dx-q.x,ty=q.dy-q.y,tv=std::hypot(tx,ty); double tempo=std::min(Tempo[4],tv*1.5); if(ziet && ver<1.6) { q.dx=q.x-dx*2.; q.dy=q.y-dy*2.; }
            q.snel+=(tempo-q.snel)*Mee(2.5,dt); if(tv>.05) q.yaw=Om(q.yaw+Om(std::atan2(ty,tx)-q.yaw)*Mee(4.,dt)); const double nx=q.x+q.snel*std::cos(q.yaw)*dt,ny=q.y+q.snel*std::sin(q.yaw)*dt; const double h=Stahoogte(w.g,nx,ny,q.z); const double wz=std::max(h,-50.)<-40.?q.z:std::max(h,0.)+1.15+.35*std::sin(q.tijd*1.1);
            if(!Dicht(w.g,nx,ny,q.z,.2,.4)) { q.x=nx; q.y=ny; } else { q.rust=0.; if(Dicht(w.g,q.x,q.y,q.z,.15,.35)) { q.z+=dt*3.; if(q.z>Onder+Hoog-2.) q.is=false; } }
            q.z+=(wz-q.z)*Mee(2.,dt); if(std::hypot(q.x-q.hx,q.y-q.hy)>q.ruim*3.) q.is=false; continue;
        }

        // ---- What is under it: he may have dug it away, or put a block where it stands.
        const double vloer=Stahoogte(w.g,q.x,q.y,q.z+.02);
        if(Dicht(w.g,q.x,q.y,q.z+.08,Dik[int(q.dier)]*.5,.35)) {
            // Only with its side against an edge that it stepped off: a little aside. Else lifted onto what was put there, or home.
            if(!Erin(w.g,q.x,q.y,q.z+.08) && !Erin(w.g,q.x,q.y,q.z+.4)) {
                double wx=0.,wy=0.; for(int d=0;d<8;d++) { const double a=d*Pi/4.; if(Dicht(w.g,q.x+.3*std::cos(a),q.y+.3*std::sin(a),q.z+.08,.05,.35)) { wx-=std::cos(a); wy-=std::sin(a); } } const double lang=std::hypot(wx,wy);
                if(const double nx=q.x+wx/std::max(.01,lang)*.3,ny=q.y+wy/std::max(.01,lang)*.3;lang>.1 && !w.g.Nat(Vl(nx),Vl(ny),Vl(std::max(Onder+.1,Stahoogte(w.g,nx,ny,q.z+.02)+.1)-Onder))) { q.x+=wx/lang*1.6*dt; q.y+=wy/lang*1.6*dt; const double onder=Stahoogte(w.g,q.x,q.y,q.z+.02); if(onder>-50. && q.z>onder+.01) { q.vz-=17.*dt; q.z=std::max(onder,q.z+q.vz*dt); if(q.z<=onder) q.vz=0.; } if((q.vast+=dt)<1.) continue; }
            }
            const double op=Stahoogte(w.g,q.x,q.y,q.z+1.5); if(op>q.z+.1 && op<q.z+2.2 && Staat(w.g,q.x,q.y,op,q.dier)) { q.z=std::min(op,q.z+6.*dt); q.vz=0.; } else if((q.vast+=dt)>.3) { q.vast=0.; if(!Neer(w,q,q.x,q.y,q.z)) q.is=false; }
            q.gaat=false; continue;
        }
        if(vloer<-50. || q.z<Onder+1.) { q.is=false; continue; }
        if(q.z>vloer+.01) { q.vz-=17.*dt; q.z=std::max(vloer,q.z+q.vz*dt); if(q.z<=vloer) q.vz=0.; }
        if(w.g.Nat(Vl(q.x),Vl(q.y),Vl(q.z+.1-Onder)) && (q.vast+=dt)>2.) { q.vast=0.; if(!Neer(w,q,q.hx,q.hy,q.hz)) q.is=false; }

        if(q.leidt>=0) Leidt(w,q,px,py,dt);
        else {
            // ---- Something tasty in his hand: whoever sees it comes along.
            const bool eter=q.dier!=Dier::Mens && q.dier!=Dier::Kat; const bool wil=eter && hij && !w.muur && Lekker(hand) && ver<(q.volgt?13.:8.) && std::abs(dz)<3.; if(wil && !q.volgt) { q.blij=.7; w.Meld(Wat::Dier,uint8_t(q.dier),q.x,q.y,q.z+.6); } q.volgt=wil;
            if(q.volgt) {
                const double af=1.5+.55*double(n%4); if(ver>af+.3) { q.gaat=true; const double hoek=naar+.5*std::sin(double(n)*2.4); Loop(w,q,px-af*std::cos(hoek),py-af*std::sin(hoek),ver>5.?3.4:2.1,dt); if(q.vast>1.2 && ver>3.) { q.vast=0.; q.volgt=false; } } else { q.gaat=false; q.snel*=1.-Mee(8.,dt); q.yaw=Om(q.yaw+Om(naar-q.yaw)*Mee(3.,dt)); wilknik=.35+.2*std::sin(q.tijd*7.); }
            } else if(ziet && (q.dier==Dier::Mens || q.dier==Dier::Kat) && ver<4.2) {
                // It stops for him and turns to him.
                q.gaat=false; q.snel*=1.-Mee(6.,dt); if(std::abs(Om(naar-q.yaw))>.7 || ver<2.6) q.yaw=Om(q.yaw+std::clamp(Om(naar-q.yaw),-dt*3.,dt*3.)); if(q.dier==Dier::Kat) wilzit=1.; q.rust=std::max(q.rust,1.5);
            } else if(q.gaat) {
                Loop(w,q,q.dx,q.dy,Tempo[int(q.dier)],dt); if(q.vast>.5) { q.vast=0.; q.gaat=false; q.rust=Lot(.4,2.); if(++q.mis>5 && ver>12.) { q.mis=0; if(Neer(w,q,q.hx,q.hy,q.hz)) q.maat=0.; } } else if(q.pas>q.pas0+1.5) { q.pas0=q.pas; q.mis=0; }      // shut in for a long time: home, when nobody stands beside it

            } else {
                q.snel*=1.-Mee(8.,dt); q.rust-=dt; const double maal=std::fmod(q.tijd,9.+double(n%5));
                if(q.dier==Dier::Koe || q.dier==Dier::Schaap) wileet=maal>2.5?1.:0.; else if(q.dier==Dier::Kip) wileet=maal>2. && std::fmod(q.tijd,1.1)<.75?.5+.5*std::sin(q.tijd*12.):0.; else if(q.dier==Dier::Varken) wileet=maal>4.?.75+.2*std::sin(q.tijd*6.):0.; else if(q.dier==Dier::Kat) wilzit=maal>2.?1.:0.;
                if(q.rust<0.) { q.rust=Lot(3.,q.dier==Dier::Kip?6.:11.); const double a=Lot(-Pi,Pi),r=Lot(1.5,q.ruim); q.dx=q.hx+r*std::cos(a); q.dy=q.hy+r*std::sin(a); const double lang=std::hypot(q.dx-q.x,q.dy-q.y); if(lang>7.) { q.dx=q.x+(q.dx-q.x)*7./lang; q.dy=q.y+(q.dy-q.y)*7./lang; } q.gaat=true; q.vast=0.; }
            }
        }
        // ---- They do not walk through each other, and make room for him.
        const auto Duw=[&](double vx,double vy,double hoeveel) { const double x=q.x+vx*hoeveel,y=q.y+vy*hoeveel; const double h=Stahoogte(w.g,x,y,q.z+.46); if(h>-50. && h>q.z-1.2 && h<q.z+.6 && Staat(w.g,x,y,std::max(q.z,h),q.dier)) { q.x=x; q.y=y; } };
        const double hier=Dik[int(q.dier)]+.30; if(hij && ver<hier && ver>1.e-6 && std::abs(dz)<1.3) Duw(-dx/ver,-dy/ver,std::min(hier-ver,3.5*dt));
        for(size_t m=0;m<wie.size();m++) if(m!=n && wie[m].is && wie[m].dier!=Dier::Bij) { const double ax=q.x-wie[m].x,ay=q.y-wie[m].y,s=Dik[int(q.dier)]+Dik[int(wie[m].dier)]+.12,d=std::hypot(ax,ay); if(d<s && d>1.e-6 && std::abs(q.z-wie[m].z)<1.) Duw(ax/d,ay/d,std::min((s-d)*.5,1.2*dt)); }

        // ---- What it says and does when he comes near.
        if(ziet) {
            wilkijk=std::clamp(Om(naar-q.yaw),-1.15,1.15); if(q.dier!=Dier::Mens && !q.volgt && ver>3.5) wilkijk*=wileet>0.?0.:1.;
            if(q.zag>14. && q.dier==Dier::Mens) { q.hoi=2.1; w.Meld(Wat::Hoi,q.kleur,q.x,q.y,q.z+1.5); } q.zag=0.;
        }
        if((q.stem-=dt)<0. && ver<22.) { q.stem=Lot(14.,38.); if(q.dier!=Dier::Mens) w.Meld(Wat::Dier,uint8_t(q.dier),q.x,q.y,q.z+.6); }
        if(q.blij>0. || q.volgt) wileet=0.;
        q.kijk+=(wilkijk-q.kijk)*Mee(5.,dt); q.knik+=(wilknik-q.knik)*Mee(9.,dt); q.eet+=(wileet-q.eet)*Mee(q.dier==Dier::Kip?14.:4.,dt); q.zit+=(wilzit*(q.snel<.2?1.:0.)-q.zit)*Mee(5.,dt);
        if(hij && ver<2.3 && std::abs(dz)<1.6) { const double hoek=std::abs(Om(std::atan2(q.y-py,q.x-px)-pyaw)),af=ver+hoek*.9; if((hoek<1.15 || ver<1.) && af<beste) { beste=kost=af; bij=int(n); } }
    }
}

bool Volk::Aai(Wereld& w)
{
    if(bij<0 || size_t(bij)>=wie.size()) return false;
    Wezen& q=wie[size_t(bij)]; if(!q.is) return false;
    if(q.dier==Dier::Mens || q.dier==Dier::Kat) {
        // The nearest chest that is still shut: the one points to it, the other walks there with him.
        int kist=-1; double beste=1.e9; for(size_t n=0;n<Kisten().size();n++) if(!(w.open>>n&1)) { const Cel c=Uit(Kisten()[n]); if(w.g.At(c)!=Kist) continue; const double d=std::hypot(c.i+.5-q.x,c.j+.5-q.y)+std::abs(Onder+c.k-q.z)*1.5; if(d<beste) { beste=d; kist=int(n); } }
        q.ja=1.5; q.blij=.5; w.Meld(q.dier==Dier::Mens?Wat::Ja:Wat::Aai,q.dier==Dier::Mens?q.kleur:uint8_t(q.dier),q.x,q.y,q.z+(q.dier==Dier::Mens?1.6:.6));
        if(kist<0) { q.blij=1.6; return true; }
        const Cel c=Uit(Kisten()[size_t(kist)]);
        if(q.dier==Dier::Mens) { q.wijst=4.; q.wyaw=std::atan2(c.j+.5-q.y,c.i+.5-q.x); w.Meld(Wat::Wijs,uint8_t(kist),q.x,q.y,q.z+1.2); wijs.clear(); ++wees; for(const auto& d:{std::pair{1,0},{-1,0},{0,1},{0,-1}}) if(Route(w.g,{Vl(q.x),Vl(q.y),Vl(q.z+.05-Onder)},{c.i+d.first,c.j+d.second,c.k},wijs)) { const Cel& e=wijs[std::min(wijs.size()-1,size_t(6))]; q.wyaw=std::atan2(e.j+.5-q.y,e.i+.5-q.x); break; } return true; }
        const Cel van{Vl(q.x),Vl(q.y),Vl(q.z+.05-Onder)}; std::vector<Cel> pad; for(const auto& d:{std::pair{1,0},{-1,0},{0,1},{0,-1}}) if(Route(w.g,van,{c.i+d.first,c.j+d.second,c.k},pad)) { for(Wezen& a:wie) if(a.leidt>=0) { a.leidt=-1; a.is=false; a.zoekt=1.; } spoor=std::move(pad); q.leidt=kist; q.pad=0; q.wacht=0.; q.zit=0.; return true; }
        q.blij=1.6; return true;
    }
    q.blij=1.5; q.vz=0.; const uint8_t hand=w.Hand(); if(q.dier==Dier::Schaap && Van(hand).vorm==Vorm::Vol && hand!=Kist && hand!=q.kleur) { q.kleur=hand; ++stempel; }
    w.Meld(Wat::Aai,uint8_t(q.dier),q.x,q.y,q.z+Hoogte[int(q.dier)]); return true;
}

// The cat walks to the chest, and waits when he stays behind: it sits down, looks round and calls.
void Volk::Leidt(Wereld& w,Wezen& q,double px,double py,double dt)
{
    const bool dicht=!(w.open>>q.leidt&1) && w.g.At(Uit(Kisten()[size_t(q.leidt)]))==Kist; const double ver=std::hypot(px-q.x,py-q.y); if(!dicht || ver>70. || spoor.empty()) { q.leidt=-1; q.blij=dicht?0.:2.; q.hx=q.x; q.hy=q.y; q.hz=q.z; q.gaat=false; q.rust=4.; return; }
    if(q.pad+1>=spoor.size()) { q.snel*=1.-Mee(8.,dt); const Cel c=Uit(Kisten()[size_t(q.leidt)]); q.yaw=Om(q.yaw+Om(std::atan2(c.j+.5-q.y,c.i+.5-q.x)-q.yaw)*Mee(5.,dt)); q.zit+=(1.-q.zit)*Mee(4.,dt); if((q.wacht+=dt)>5.) { q.wacht=0.; w.Meld(Wat::Dier,uint8_t(q.dier),q.x,q.y,q.z+.5); q.blij=.6; } return; }
    if(ver>(q.wacht>0.?4.5:9.)) { q.snel*=1.-Mee(8.,dt); q.yaw=Om(q.yaw+std::clamp(Om(std::atan2(py-q.y,px-q.x)-q.yaw),-dt*4.,dt*4.)); if((q.wacht+=dt)>4.5) { q.wacht=.01; w.Meld(Wat::Dier,uint8_t(q.dier),q.x,q.y,q.z+.5); q.blij=.5; } q.wacht=std::max(q.wacht,.01); return; }
    q.wacht=0.; const Cel& c=spoor[q.pad+1]; const double tx=c.i+.5,ty=c.j+.5,rest=std::hypot(tx-q.x,ty-q.y),tempo=std::clamp(5.4-ver*.28,2.2,4.8); q.snel+=(tempo-q.snel)*Mee(4.,dt); const double stap=std::min(rest,q.snel*dt);
    // On its way it follows the cells themselves, so nothing holds it; when something was built across it, it looks for another one.
    if(!Staat(w.g,tx,ty,Onder+c.k+.0,Dier::Kat) || Stahoogte(w.g,tx,ty,Onder+c.k)<Onder+c.k-1.1) { if((q.vast+=dt)>.6) { q.vast=0.; const Cel eind=spoor.back(); std::vector<Cel> pad; if(Route(w.g,{Vl(q.x),Vl(q.y),Vl(q.z+.05-Onder)},eind,pad)) { spoor=std::move(pad); q.pad=0; } else { q.leidt=-1; q.hx=q.x; q.hy=q.y; q.hz=q.z; } } return; }
    if(rest>1.e-6) { q.x+=(tx-q.x)/rest*stap; q.y+=(ty-q.y)/rest*stap; q.yaw=Om(q.yaw+Om(std::atan2(ty-q.y,tx-q.x)-q.yaw)*Mee(10.,dt)); q.pas+=stap; } const double h=Stahoogte(w.g,tx,ty,Onder+c.k); if(h>q.z) q.z=std::min(h,q.z+std::max(4.,q.snel*1.5)*dt); if(rest<.12) ++q.pad;
}

bool Route(const Grond& g,const Cel& van,const Cel& naar,std::vector<Cel>& uit)
{
    // From the goal back, a cell a step, in layers: a place is a cell that somebody can stand in.
    uit.clear(); const auto voet=[&](int i,int j,int k) { return Binnen(i,j,k) && k>0 && g.Vast(i,j,k-1) && Van(g.At(i,j,k-1)).vorm!=Vorm::Paal && !g.Vast(i,j,k) && !g.Vast(i,j,k+1) && !g.Nat(i,j,k); }; if(!voet(van.i,van.j,van.k) || !voet(naar.i,naar.j,naar.k)) return false;
    static thread_local std::vector<int32_t> uitw; uitw.assign(size_t(Cellen),-1); std::vector<int> rij{Plek(naar.i,naar.j,naar.k)}; uitw[size_t(rij[0])]=rij[0]; const int doel=Plek(van.i,van.j,van.k);
    for(size_t n=0;n<rij.size() && uitw[size_t(doel)]<0 && rij.size()<260000;n++) {
        const Cel c=blok::Uit(rij[n]); for(int d=0;d<4;d++) for(int h=-1;h<=3;h++) {
            // Walked the other way: from (a) it goes to (c). Up one with room above his head, down three with a free shaft.
            const Cel a{c.i+(d==0)-(d==1),c.j+(d==2)-(d==3),c.k+h}; if(!voet(a.i,a.j,a.k)) continue; const int p=Plek(a.i,a.j,a.k); if(uitw[size_t(p)]>=0) continue;
            if(h==-1 && g.Vast(a.i,a.j,a.k+2)) continue;
            bool vrij=true; for(int k=c.k+2;k<=a.k+1 && vrij;k++) vrij=!g.Vast(c.i,c.j,k); if(!vrij) continue; uitw[size_t(p)]=rij[n]; rij.push_back(p);
        }
    }
    if(uitw[size_t(doel)]<0) return false;
    int p=doel; for(;;) { uit.push_back(blok::Uit(p)); if(uitw[size_t(p)]==p) break; p=uitw[size_t(p)]; } return true;
}

std::string Volk::Bewaar() const { std::string s="VOLK1"; for(size_t n=0;n<wie.size();n++) if(wie[n].dier==Dier::Schaap) { s+=char(n); s+=char(wie[n].kleur); } return s; }
bool Volk::Lees(const std::string& b)
{
    if(b.size()<5 || std::memcmp(b.data(),"VOLK1",5)) return false;
    if(wie.empty()) Maak();
    for(size_t p=5;p+1<b.size();p+=2) { const size_t n=uint8_t(b[p]); const uint8_t s=uint8_t(b[p+1]); if(n<wie.size() && wie[n].dier==Dier::Schaap && s>0 && s<Soorten && Van(s).vorm==Vorm::Vol) wie[n].kleur=s; }
    return true;
}
}
