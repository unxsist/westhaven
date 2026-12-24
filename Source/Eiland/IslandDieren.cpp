// The animals he rides on and lives with: see IslandDieren.h. No engine types.
#include "IslandSim.h"
#include "IslandDierenWild.h"
#include "IslandOutline.h"
#include "IslandView.h"
#if __has_include("IslandSites.h")
#include "IslandSites.h"
#define DIEREN_SITES 1
#endif
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace island
{
namespace beesten
{
using dino::V3;
using dino::Breed;
using Waar=Dieren::Waar;
using Aard=Dieren::Aard;
constexpr double Pi=3.14159265358979;
constexpr double Zwaar=11.;              // what pulls them down, metres a second squared
double Rond(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
double Zacht(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }
double Naar(double a,double b,double most) { return a+std::clamp(b-a,-most,most); }
double Ga(double a,double b,double rate,double dt) { return a+(b-a)*(1.-std::exp(-rate*dt)); }
// A place of the old island on the island that lies there now.
void Plek(double& x,double& y)
{
#ifdef DIEREN_SITES
    const Waypoint w=New(x,y); x=w.x; y=w.y;
#else
    (void)x; (void)y;
#endif
}
// Everybody. The order is that of Dieren::Soort. Who has no model yet is not there (`er`).
//   name          where       skeleton     size  er    walk run  fast push brake turn jump front rear  half tall step hang  seat                 behind him            bone     bone2  low   wild          range  on the meadow
constexpr Aard Aarden[Dieren::Count]={
    {"triceratops",Waar::Land, Breed::Tric, 1.0, true,  1.6, 8.0,12.5, 4.6, 9.0,1.55, 7.0, 2.9,-2.9, .95,2.7, .95,1.50,{0.,-.522,2.648},{0.,.34,2.74},"chest","back",0.,   -712.,674.,   26.,  9.,  6.},
    {"langnek",    Waar::Land, Breed::Lang, 1.0, true,  1.9, 5.2, 7.6, 2.0, 4.5, .62, 0.0, 3.4,-6.5,1.60,5.6,2.30,4.10,{0.,-6.80,12.89},{0.,-.9,6.35},"head","chest",0.,   -712.,674.,   24., -9.,-10.},
    {"renner",     Waar::Land, Breed::Klein,2.7, true,  1.7,13.0,20.0, 9.5,15.0,2.70, 9.6,  .45,-.55, .17, .8, .34, .52,{0.,.05,.725},   {0.,.21,.70}, "chest","hips",0.,   -815.,250.,   24.,  4., 21.},
    {"vlieger",    Waar::Lucht,Breed::Ptero,1.25,true,  1.4,24.0,36.0, 9.0,12.0,1.25, 7.0, 1.2,-1.1, .55,1.0, .60, .25,{0.,-.02,2.74},  {0.,.42,2.70},"hips","hips",1.93, -868.,700.,   16.,-22., 14.},
    {"kleintje",   Waar::Land, Breed::Baby, 1.0, true,  1.2, 8.5,13.0, 8.0,12.0,2.60, 6.6,  .45,-.45, .20, .6, .25, .34,{0.,-.117,.550},{0.,.10,.55}, "chest","back",0.,  Dieren::NestX,Dieren::NestY,8., 12.,-16.},
    {"dolfijn",    Waar::Zee,  Breed::Count,1.2, true,  2.0,15.0,23.0, 9.0,10.0,1.70, 9.0, 1.1,-1.1, .32, .6, .20, .10,{0.,-.10,.23},   {0.,.62,.14}, "","",0.,          -560.,610.,   60.,  0.,  0.},
    {"walvis",     Waar::Zee,  Breed::Count,1.0, true,  1.6, 8.5,13.0, 2.6, 3.5, .60, 9.5, 5.6,-6.0,1.70,3.2, .50, .95,{0.,-1.6,1.70},   {0.,.2,1.75}, "","",0.,          -470.,470.,  110.,  0.,  0.},
    {"manta",      Waar::Zee,  Breed::Count,1.35,true,  1.6,12.0,18.0, 6.0, 7.0,1.15, 7.6,  .9,-.9,  .90, .5, .20, .12,{0.,-.12,.17},   {0.,.34,.15}, "","",0.,          -590.,700.,   60.,  0.,  0.},
    {"schildpad",  Waar::Zee,  Breed::Count,2.1, true,  1.0, 6.0, 9.5, 4.0, 6.0,1.40, 4.2,  .5,-.5,  .42, .5, .20, .10,{0.,-.05,.24},   {0.,.20,.24}, "","",0.,          -640.,690.,   40.,  0.,  0.},
    {"paard",      Waar::Land, Breed::Paard,1.0, true,  1.7,10.0,17.0, 7.0,11.0,2.00, 8.6, 1.3,-.95, .32,1.75,.75,1.10,{0.,.02,1.455},   {0.,.40,1.45},"back","back",0.,         -1150.,-470.,  30., 18.,-12.},
    {"olifant",    Waar::Land, Breed::Olifant,1.15,true, 1.7, 6.5,10.0, 3.4, 7.0,1.10, 3.0, 1.9,-1.25,.80,2.6,1.00,2.00,{0.,-.41,2.605},  {0.,.12,2.58},"chest","back",0.,         1600.,-1700.,  26.,-20.,-16.},
    {"ijsbeer",    Waar::Land, Breed::Beer, 1.0, true,  1.5, 7.5,12.0, 5.0, 9.0,1.60, 7.0, 1.6,-1.15,.50,1.95,.70,1.05,{0.,-.203,1.66},  {0.,.36,1.62},"back","back",0.,         -520.,-1941.,  26., 22., 10.},
    {"lama",       Waar::Land, Breed::Lama, 1.0, true,  1.4, 7.5,12.0, 6.0, 9.0,1.90, 8.0,  .9,-.75, .30,1.9, .60, .95,{0.,-.004,1.39},  {0.,.34,1.36},"back","hips",0.,         -600.,-1500.,  24.,-14., 22.},
    {"draak",      Waar::Lucht,Breed::Draak,1.3, true,  1.8,28.0,42.0,10.0,12.0,1.15, 7.5, 1.9,-2.2, .65,2.4, .85,1.30,{0.,-.211,2.01},  {0.,.30,1.90},"back","back",0.,         1200.,2380.,   30.,-28., -4.},
    // Of the wild. The lion, the zebra, the reindeer of the snow (it can do something), the crocodile, the giraffe, the brown bear.
    {"leeuw",      Waar::Land, Breed::Leeuw,1.0, false, 1.7,10.0,16.0, 8.0,12.0,2.30, 9.0,  .85,-.75,.30,1.2, .60, .75,{0.,-.02,1.02},   {0.,.34,1.00},"back","back",0.,         0.,0.,         20.,  0.,  0.},
    {"zebra",      Waar::Land, Breed::Zebra,1.0, false, 1.7,11.0,18.0, 7.5,11.0,2.10, 8.4, 1.2,-.95, .32,1.7, .75,1.00,{0.,.02,1.35},    {0.,.38,1.34},"back","back",0.,         0.,0.,         20.,  0.,  0.},
    {"rendier",    Waar::Land, Breed::Hert, 1.0, false,1.6,10.5,17.0, 7.0,11.0,2.10, 9.0, 1.1,-.80, .30,1.6, .80, .95,{0.,.02,1.285},   {0.,.36,1.27},"back","back",0.,         0.,0.,         20.,  0.,  0.},
    {"krokodil",   Waar::Land, Breed::Krokodil,1.0,false,1.2,5.5, 8.5, 5.0, 8.0,1.50, 3.6, 1.6,-2.1, .42, .6, .45, .30,{0.,.0,.44},      {0.,.42,.43}, "back","back",0.,         0.,0.,         20.,  0.,  0.},
    {"giraf",      Waar::Land, Breed::Giraf,1.0, false, 1.9, 8.5,13.0, 4.0, 8.0,1.25, 4.4, 1.2,-.90, .42,3.4,1.20,2.20,{0.,.08,2.77},    {0.,.48,2.67},"back","back",0.,         0.,0.,         20.,  0.,  0.},
    {"bruine",     Waar::Land, Breed::Beer, 1.0, false, 1.5, 7.5,12.0, 5.0, 9.0,1.60, 7.0, 1.6,-1.15,.50,1.95,.70,1.05,{0.,-.203,1.66},  {0.,.36,1.62},"back","back",0.,         0.,0.,         20.,  0.,  0.},
    {"reus",       Waar::Land, Breed::Olifant,1.0,false,1.7, 6.5,10.0, 3.4, 7.0,1.10, 3.0, 1.9,-1.25,.80,2.6,1.00,2.00,{0.,-.41,2.605},  {0.,.12,2.58},"chest","back",0.,         0.,0.,         20.,  0.,  0.},
    {"mustang",    Waar::Land, Breed::Paard,1.05,false, 1.7,11.0,18.5, 7.5,11.0,2.05, 8.8, 1.3,-.95, .32,1.75,.75,1.10,{0.,.02,1.455},   {0.,.40,1.45},"back","back",0.,         0.,0.,         20.,  0.,  0.},
};
bool Zeedier(const Dieren::Dier& b) { return Aarden[size_t(b.soort)].waar==Waar::Zee; }
constexpr double AaiLang=1.75, AaiKort=.85, HopLang=.46, RijstLang=.8, AfLang=.42;
// How far a place is from its side.
double Naast(const Aard& a,double k,double x,double y,double yaw,double px,double py)
{
    const double c=std::cos(yaw),s=std::sin(yaw),dx=px-x,dy=py-y,u=std::clamp(dx*c+dy*s,a.rear*k,a.front*k);
    return std::hypot(dx-u*c,dy-u*s)-a.half*k;
}
}
using namespace beesten;

const Dieren::Aard& Dieren::Van(int i) { return Aarden[size_t(std::clamp(i,0,Count-1))]; }
void Dieren::WeiPlek(double& x,double& y) { Plek(x,y); }
bool Dieren::Wei(double x,double y,double more) { double wx=WeiX,wy=WeiY; Plek(wx,wy); return std::hypot(x-wx,y-wy)<WeiStraal+more; }
double Dieren::Gap(const Dier& b,double x,double y) const { return Naast(Van(int(b.soort)),b.scale,b.x,b.y,b.yaw,x,y); }

// ---- What he knows of them and they of him.
std::string Dieren::Pack() const
{
    return std::to_string(kent)+","+std::to_string(last)+","+std::to_string(uit?1:0)+","+std::to_string(int(std::lround(groei*1000.)))+","+std::to_string(wild->kent2);
}
void Dieren::Unpack(const std::string& s)
{
    int v[5]={0,-1,0,0,0},n=0; const char* p=s.c_str();
    while(*p && n<5) { char* e=nullptr; const long q=std::strtol(p,&e,10); if(e==p) break; v[n++]=int(q); p=*e==','?e+1:e; }
    kent=unsigned(std::max(0,v[0]))&(((1u<<Vast)-1u)|(((1u<<Wild::Oude)-1u)<<16)|(1u<<Wild::UilBit)); last=v[1]>=0 && v[1]<Count && Er(v[1])?v[1]:-1; uit=v[2]!=0; groei=std::clamp(v[3]*.001,0.,1.); wild->kent2=unsigned(std::max(0,v[4]))&((1u<<(Wild::Volken-Wild::Oude))-1u);
    awake=false;
}

// Where the wild ones among his own live: as near as can be to the place in the table, but in their own kind of country, on dry and level ground.
static void Streekplek(const Game& g,int i,double& x,double& y)
{
    using shape::Biome; Biome een=Biome::Meadow,twee=Biome::Meadow; double steil=.22;
    switch(i) { case Dieren::Olifant: een=twee=Biome::Savanna; break; case Dieren::Beer: een=Biome::Snow; twee=Biome::Tundra; break; case Dieren::Lama: een=Biome::Tundra; twee=Biome::Heath; steil=.34; break; case Dieren::Draak: een=Biome::Lava; twee=Biome::Lava; steil=.40; break;
        case Dieren::Paard: een=Biome::Meadow; twee=Biome::Flowers; break; default: return; }
    const double x0=x,y0=y; for(double r=0.;r<4200.;r+=r<800.?45.:90.) for(int k=0;k<(r<1.?1:18);k++) {
        const double px=x0+r*std::cos(k*.349+r),py=y0+r*std::sin(k*.349+r); if(shape::Part(een,px,py)+(twee!=een?shape::Part(twee,px,py):0.)<.7) continue;
        const double z=Terrain(px,py); if(z<2. || Reserved(px,py)) continue; bool goed=true; for(int q=0;q<8 && goed;q++) for(double d:{4.,9.}) goed&=std::abs(Terrain(px+d*std::cos(q*.785),py+d*std::sin(q*.785))-z)<steil*d;
        if(!goed || g.Obstructed(px,py,z+1.,3.,2.)) continue;
        x=px; y=py; return;
    }
}
// And those of the sea: as near as can be to the place in the table, deep enough, with nothing built there, and open water on at least half its sides.
static void Zeeplek(const Game& g,const Dieren::Aard& a,double k,double& x,double& y)
{
    const double diep=-(a.hang+a.tall)*k-.8,wijd=a.half*k+.8,x0=x,y0=y;
    for(double r=0.;r<320.;r+=8.) for(int q=0;q<(r<1.?1:16);q++) {
        const double px=x0+r*std::cos(q*.3927+r),py=y0+r*std::sin(q*.3927+r); if(Terrain(px,py)>diep || g.Obstructed(px,py,-.4,wijd+a.front*k,1.)) continue;
        int open=0; for(int n=0;n<8;n++) { bool vrij=true; for(double d:{9.,18.,30.}) { const double ox=px+d*std::cos(n*.7854),oy=py+d*std::sin(n*.7854); vrij=vrij && Terrain(ox,oy)<diep && !g.Obstructed(ox,oy,-.4,wijd,1.); } open+=vrij; }
        if(open<4) continue;
        x=px; y=py; return;
    }
}
// Everybody where he belongs: at home, or on the meadow when he knows him.
void Dieren::Thuis(const Game& g,Dier& b,int i,bool far)
{
    const Aard& a=Van(i);
    double x=a.wildX,y=a.wildY; Plek(x,y); b.range=a.range;
    if(a.waar!=Waar::Zee && Kent(i) && i!=Drie && i!=Lang) { x=WeiX; y=WeiY; Plek(x,y); x+=a.weiX; y+=a.weiY; b.range=12.; }
    else if(a.waar!=Waar::Zee && i!=Drie && i!=Lang && i!=Klein) { auto& q=streek[size_t(i)]; if(q.z<1.) { Streekplek(g,i,x,y); q={x,y,1.}; } x=q.x; y=q.y; }
    else if(i==Drie || i==Lang) { x=WeiX; y=WeiY; Plek(x,y); x+=a.weiX; y+=a.weiY; b.range=15.; }
    if(a.waar==Waar::Zee && Kent(i)) { x=-575.+14.*(i-Dolfijn); y=640.+22.*(i-Dolfijn); Plek(x,y); b.range=i==Walvis?70.:45.; }
    if(a.waar==Waar::Zee) { auto& q=streek[size_t(i)]; const double welk=Kent(i)?2.:1.; if(q.z!=welk) { zelf=i; Zeeplek(g,a,b.scale,x,y); zelf=-1; q={x,y,welk}; } x=q.x; y=q.y; }
    if(i==Klein) { x=NestX; y=NestY; Plek(x,y); b.range=9.; }
    b.hx=x; b.hy=y;
    if(!far) return;
    b.x=x; b.y=y; b.speed=b.spin=b.vz=b.pitch=b.bank=b.deep=0.; b.air=b.swims=false; b.stuck=b.leap=b.trip=0.; b.body.Forget(); b.what=Doet::Staat; b.clock=0.; b.wait=1.+3.*b.luck;
    b.z=a.waar==Waar::Zee?Water(g,x,y,0.)-a.hang*b.scale:Hoog(g,b,x,y,Surface(x,y)+1.); b.gz=b.z; b.gv=0.; b.swims=a.waar==Waar::Zee;
    if(i==Klein && !uit) { b.what=Doet::Ei; b.scale=Maat(0.); }
}
void Dieren::Settle(const Game& g)
{
    wild->leen=-1; wild->zweef=0.; awake=true; blobs.clear(); knikken.clear(); stap=Stap::Niets; mount=-1;
    for(int i=0;i<Count;i++) {
        Dier& b=all[size_t(i)]; const Aard& a=Van(i); if(!a.er) { b.soort=Soort(i); continue; }
        b.soort=Soort(i); b.scale=i==Klein?Maat(groei):a.scale; b.luck=Rand(); b.yaw=Rand()*6.28; b.met=0.;
        if(a.body!=Breed::Count) b.body.Make(a.body);
        Thuis(g,b,i,true);
    }
}
void Dieren::PutForTest(int i,double px,double py,double toward,const Game& g)
{
    if(!awake) Settle(g);
    Dier& b=all[size_t(i)]; const Aard& a=Van(i); b.x=px; b.y=py; b.yaw=toward; b.speed=b.spin=b.vz=b.deep=0.; b.air=false; b.swims=a.waar==Waar::Zee; b.body.Forget(); b.what=Doet::Staat; b.wait=20.;
    b.z=a.waar==Waar::Zee?Water(g,px,py,0.)-a.hang*b.scale:Hoog(g,b,px,py,Surface(px,py)+1.); b.gz=b.z; b.gv=0.;
}

// ---- The ground and the water.
double Dieren::Hoog(const Game& g,const Dier& b,double x,double y,double z) const
{
    const Aard& a=Van(int(b.soort)); double f=g.Floor(x,y,z+std::max(.1,a.step*b.scale-.55));
    if(f>z+a.step*b.scale+1.2 && f-Terrain(x,y)>2.4) f=Terrain(x,y);      // the bridge is over its head
    return f;
}
double Dieren::Water(const Game& g,double x,double y,double z) const { return g.Water(x,y,z); }

// Does something stand there that it cannot walk through or over?
bool Dieren::Vol(const Game& g,const Dier& b,double x,double y,double yaw,double z) const
{
    const int who=int(b.soort); const Aard& a=Van(who); const double k=b.scale,c=std::cos(yaw),s=std::sin(yaw),c0=std::cos(b.yaw),s0=std::sin(b.yaw),r=a.half*k;
    const bool sea=a.waar==Waar::Zee; const double at=z+(sea?-.3*k:a.step*k);
    const double u[3]={a.front*k-r*.6,(a.front+a.rear)*.5*k,a.rear*k*.72+r*.4}; const int n=u[0]-u[2]>1.7*std::max(.55,r)?3:2;        // and its middle, when a post or the corner of a wall would fit between the two others
    zelf=who; bool full=false;
    for(int q=0;q<3 && !full;q++) {
        if(n==2 && q==1) continue;
        const double px=x+c*u[q],py=y+s*u[q];
        Pose from; from.x=b.x+c0*u[q]; from.y=b.y+s0*u[q]; from.z=b.z; from.yaw=b.yaw;
        full=g.Hits(from,px,py,at,std::max(.55,r));
        // A roof over it, or the road of a bridge: she can stoop, but only so far.
        if(!full && !sea) { const double low=g.Roof(px,py,z+.3); if(low<z+a.tall*k && low<g.Roof(from.x,from.y,b.z+.3)+1.e-6 && low>z+.9) full=true; }
        // Cars, parked or not. The long-neck steps over those: with him on her back over all of them, by herself not over a bus.
        if(!full && (who!=Lang || mount!=Lang)) for(const Kar& w:karren) {
            if(z+a.tall*k<w.z || z+a.step*k>w.z+w.high) continue;
            const auto deep=[&](double qx,double qy) { const double dx=qx-w.x,dy=qy-w.y; return std::min(w.halfL+r-std::abs(dx*w.cs+dy*w.sn),w.halfW+r-std::abs(dy*w.cs-dx*w.sn)); };
            const double in=deep(px,py); if(in>0. && in>std::max(0.,deep(from.x,from.y))+1.e-9) { full=true; break; }
        }
    }
    zelf=-1;
    return full;
}

// Would it stand over a car there? The long-neck steps over them, but that is no place to rest.
bool Dieren::OpKar(const Dier& b,double x,double y,double yaw) const
{
    const Aard& a=Van(int(b.soort)); const double k=b.scale,c=std::cos(yaw),s=std::sin(yaw),r=a.half*k;
    for(const Kar& w:karren) for(double u=a.rear*k*.8;u<=a.front*k;u+=r) {
        const double dx=x+c*u-w.x,dy=y+s*u-w.y; if(std::abs(dx*w.cs+dy*w.sn)<w.halfL+r && std::abs(dy*w.cs-dx*w.sn)<w.halfW+r) return true;
    }
    return false;
}

// One step on. When something is in the way it goes along it: the smallest turn that is free, and it turns that way itself.
// `lost`: how much of its speed the wall took. False when there is no way on at all.
bool Dieren::Schuif(Game& g,Dier& b,double yaw,double dt,double* lost)
{
    const Aard& a=Van(int(b.soort)); const double k=b.scale,go=b.speed*dt,way=b.speed<0.?-1.:1.;
    if(lost) *lost=0.;
    const auto fine=[&](double x,double y,double dir,double turned) {
        const double nose=(way>0.?a.front:-a.rear)*k; 
        if(Zeedier(b)) { const double draft=(a.hang+.55*a.tall)*k+.25, deep=-Terrain(x+std::cos(dir)*nose*.8,y+std::sin(dir)*nose*.8); if(deep<draft && deep<-Terrain(b.x+std::cos(dir)*nose*.8,b.y+std::sin(dir)*nose*.8)) return false; }
        else if(!b.air) {
            const double reach=std::max(1.,nose*.6),z=b.swims?std::max(b.z,-a.step*k):b.z, here=Hoog(g,b,x,y,z), ahead=Hoog(g,b,x+std::cos(dir)*reach,y+std::sin(dir)*reach,std::max(here,z)+.4);
            if(here>b.z+a.step*k+.4 && !b.swims) return false;
            if(b.swims && here>z+a.step*k+a.hang*k*.6) return false;
            if(ahead-std::max(here,b.swims?-.2:here)>1.05*reach+.2) return false;                                   // a wall of rock
        }
        return !Vol(g,b,x,y,turned,b.z); };
    const double dir=way>0.?yaw:yaw+Pi;
    if(fine(b.x+std::cos(dir)*go*way,b.y+std::sin(dir)*go*way,dir,yaw)) { b.x+=std::cos(yaw)*go; b.y+=std::sin(yaw)*go; b.yaw=yaw; b.stuck=std::max(0.,b.stuck-2.*dt); return true; }
    if(std::abs(go)>1.e-7) for(double off:{.25,.55,.9,1.25}) for(double q:{b.spin>=0.?1.:-1.,b.spin>=0.?-1.:1.}) {
        const double turn=q*off,len=std::abs(go)*std::cos(off),x=b.x+std::cos(dir+turn)*len,y=b.y+std::sin(dir+turn)*len;
        if(!fine(x,y,dir+turn,b.yaw)) continue;
        b.x=x; b.y=y; const double yaw2=Rond(b.yaw+way*std::clamp(turn,-1.,1.)*std::min(1.,std::abs(b.speed)*.16)*dt*2.2); if(!Vol(g,b,x,y,yaw2,b.z)) b.yaw=yaw2;
        if(lost) *lost=1.-std::cos(off);
        b.stuck=std::max(0.,b.stuck-dt); return true;
    }
    // It can still turn on the spot, or with a small step aside.
    if(!Vol(g,b,b.x,b.y,yaw,b.z)) b.yaw=yaw;
    else for(double q:{1.,-1.}) { const double x=b.x-std::sin(yaw)*q*.8*dt,y=b.y+std::cos(yaw)*q*.8*dt; if(!Vol(g,b,x,y,yaw,b.z)) { b.x=x; b.y=y; b.yaw=yaw; break; } }
    if(lost) *lost=1.;
    b.stuck+=dt;
    return std::abs(go)<1.e-7;
}

// Cars or a wall between him and whoever comes to him: a few steps back, and then it walks round him in short pieces, on the side that is shortest, until the way to him
// lies open. True while it does.
bool Dieren::Omweg(Game& g,Dier& b,double d,double dt)
{
    const Aard& a=Van(int(b.soort)); if(a.waar!=Waar::Land || !him.foot || d>45.) { b.omweg=b.achter=0.; b.benen=0; return false; }
    const auto stukje=[](double r) { return std::clamp(6./r,.25,.75); };
    if(b.omweg>0.) {
        b.omweg=std::max(0.,b.omweg-dt);
        if(b.achter>0.) {
            // With its nose against it there is no room to turn. It stood still there, whatever pace it still wanted: else the first step back is one forwards, and shut.
            b.speed=Naar(std::min(b.speed,0.),-1.4*a.walk,a.push*dt); b.spin=Naar(b.spin,0.,a.turn*4.*dt); b.achter-=std::abs(b.speed)*dt; if(!Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,nullptr)) b.achter=0.;
            b.stuck=0.; Zak(g,b,dt); if(b.achter>0.) return true;
            b.gx=b.x; b.gy=b.y;
        }
        const bool er=std::hypot(b.gx-b.x,b.gy-b.y)<1.;
        if(b.stuck>1.2 || (er && b.benen<=0)) { if(!er) ++b.poging; b.omweg=0.; b.benen=0; b.stuck=0.; return true; }
        if(er) { const double r=std::max(d,a.front*b.scale+2.5),way=std::atan2(b.y-him.y,b.x-him.x)+b.wijk*stukje(r); b.gx=him.x+r*std::cos(way); b.gy=him.y+r*std::sin(way); --b.benen; b.omweg=8.; }
        Loop(g,b,b.gx,b.gy,std::clamp(.5*d,a.walk,.6*a.run),.6,dt); return true;
    }
    if(b.omweg<0.) { b.omweg=std::min(0.,b.omweg+dt); return false; }
    if(b.stuck<.6) return false;
    // In thought, with its whole body, the turning too. One look at a time: next time it steps back further.
    static constexpr double Terug[3]={1.2,2.6,4.2};
    Dier t=b; t.x+=300.; const double kant=b.wijk<0.?-1.:b.wijk>0.?1.:b.luck>.5?1.:-1.,l=Terug[b.poging%3],c0=std::cos(b.yaw),s0=std::sin(b.yaw),bx=b.x-l*c0,by=b.y-l*s0;
    const auto open=[&](double x0,double y0,double x1,double y1,double yaw) {
        const int n=std::clamp(int(std::ceil(std::hypot(x1-x0,y1-y0)/1.4)),1,14); double z=b.z;
        for(int k=1;k<=n;k++) { const double x=x0+(x1-x0)*k/n,y=y0+(y1-y0)*k/n,f=Hoog(g,b,x,y,z+.4); if(f<.4 || std::abs(f-z)>1.6 || Vol(g,t,x,y,yaw,f)) return false; z=f; }
        return true; };
    const auto draait=[&](double x,double y,double van,double naar) {
        const double e=Rond(naar-van),z=Hoog(g,b,x,y,b.z+.4); const int n=int(std::abs(e)/.45); for(int k=1;k<=n;k++) if(Vol(g,t,x,y,van+e*k/(n+1),z)) return false;
        return true; };
    bool er=false; const auto neem=[&](double q,int m) { b.wijk=q; b.benen=m; b.achter=l+.3; er=true; };
    if(open(b.x-.6*l*c0,b.y-.6*l*s0,bx,by,b.yaw)) {
        struct Rondje { double q,x,y,yaw; int m; bool mee; } zij[2]={{kant,bx,by,b.yaw,0,true},{-kant,bx,by,b.yaw,0,true}};
        const double hier=std::atan2(by-him.y,bx-him.x),ver=std::hypot(bx-him.x,by-him.y),bij=std::min(ver-1.,a.front*b.scale+1.8);
        for(int m=1;m<=6 && !er;m++) for(Rondje& q:zij) {
            if(er || !q.mee) continue;
            const double way=hier+q.q*stukje(ver)*m,c=std::cos(way),s=std::sin(way),x=him.x+ver*c,y=him.y+ver*s,yaw=std::atan2(y-q.y,x-q.x);
            if(!draait(q.x,q.y,q.yaw,yaw) || !open(q.x,q.y,x,y,yaw)) { q.mee=false; continue; }
            q.x=x; q.y=y; q.yaw=yaw; q.m=m; if(draait(x,y,yaw,way+Pi) && open(x,y,him.x+bij*c,him.y+bij*s,way+Pi)) neem(q.q,m);
        }
        if(!er) { const Rondje& q=zij[0].m>=zij[1].m?zij[0]:zij[1]; if(q.m>=2) neem(q.q,q.m); }
    }
    if(er) { b.omweg=10.; b.stuck=0.; } else b.omweg=++b.poging%3?-.3:-2.5;
    return er;
}

// It looks where it goes: before a wall it bends off by itself, to the side that is open. Nought when the way is free.
double Dieren::Wijkt(const Game& g,const Dier& b) const
{
    const Aard& a=Van(int(b.soort)); const double k=b.scale,reach=.35*a.front*k+std::clamp(std::abs(b.speed)*.8,1.4,10.);
    const auto open=[&](double off) {
        const double dir=b.yaw+off,cs=std::cos(dir),sn=std::sin(dir);
        for(double t:{.45,1.}) { const double x=b.x+cs*reach*t,y=b.y+sn*reach*t,z=b.swims?b.z:Hoog(g,b,x,y,b.z+.3); if(z>b.z+reach*t+a.step*k || Vol(g,b,x,y,dir,std::max(b.z,z))) return false; }
        return true; };
    if(open(0.)) return 0.;
    const double first=b.wijk>0.?1.:b.wijk<0.?-1.:b.luck>.5?1.:-1.;
    for(double off:{.3,.6,1.,1.5,2.1}) for(double q:{first,-first}) if(open(q*off)) return q*std::min(1.,.4+off);
    return first;
}

// Up and down: it follows the ground, flies over the top of a hill when it goes fast, falls, lands on its feet and floats.
void Dieren::Zak(Game& g,Dier& b,double dt)
{
    const int who=int(b.soort); const Aard& a=Van(who); const double k=b.scale,f=Hoog(g,b,b.x,b.y,b.z),w=f<.6 || g.Pool(b.x,b.y,b.z)?Water(g,b.x,b.y,b.z):-99.,hang=a.hang*k;
    const bool floats=w-f>hang; const double at=w-hang;
    if(b.air) {
        const bool licht=who==Rendier && mount==who && wild->zweef>0.; b.air0+=dt; b.vz-=(licht?3.7:Zwaar)*dt; b.vz=std::max(b.vz,-42.); b.z+=b.vz*dt;
        if(floats && b.z<=at) {
            // Into the water: it goes under for a moment and comes up again.
            b.air=false; b.swims=true; ++splashes; Tell(Zeg::Plons,b.x,b.y,w,std::clamp(-b.vz*.12,.3,2.2)*std::sqrt(a.half*k+.3),who); b.vz=std::max(-7.,b.vz*.45);
        } else if(b.z<=f) {
            if(licht) wild->zweef=0.;
            b.z=f; b.air=false; b.swims=false; const double hard=-b.vz; b.vz=0.; b.gz=f; b.gv=0.;
            if(who==Beer && Busy() && mount==who && b.speed>.55*a.run && w<f+.1) b.buik=.01;                       // on its belly, and it slides on
            Tell(Zeg::Land,b.x,b.y,b.z,std::clamp(hard*.1,.2,2.4),who); if(w>f+.1) Tell(Zeg::Plons,b.x,b.y,w,.5,who);
            if(hard>11.) { b.shake=.9; b.joy=1.4; }
        }
        return;
    }
    if(b.swims) {
        // On the water it bobs like a cork; where its feet touch the bottom it walks on.
        b.vz+=((at-b.z)*26.-b.vz*6.5)*dt; b.z+=b.vz*dt; 
        if(b.z<=f) { b.z=f; if(!floats) { b.swims=false; b.vz=0.; b.gz=f; b.gv=0.; if(w<f+.3*hang) { b.shake=1.3; Tell(Zeg::Spuit,b.x,b.y,b.z+a.tall*k*.6,.6,who); } } }
        else if(!floats) { b.swims=b.z>f+.12; if(!b.swims) { b.vz=0.; b.gz=b.z; b.gv=0.; } }
        return;
    }
    if(floats) { b.swims=true; b.vz=std::min(0.,b.gv); if(b.speed>3.) Tell(Zeg::Plons,b.x,b.y,w,.35*std::sqrt(a.half*k+.3),who); return; }
    // The way a stone would go from here: when the ground falls away under that, so does it, but not for every bump.
    b.gv-=Zwaar*dt; b.gz+=b.gv*dt;
    if(b.gz<=f) { b.gv=std::clamp((f-b.gz)/std::max(1.e-4,dt)*.12+b.gv*.88,-6.,4.5); b.gz=f; }
    if(b.gz-f>std::max(.35,.30*a.step*k+.12)) { b.air=true; b.air0=0.; b.z=std::max(b.z,b.gz); b.vz=b.gv; return; }
    b.z=std::abs(f-b.z)>3.?f:Ga(b.z,f,f>b.z?15.:20.,dt);
    if(b.z<f-.6*a.step*k) b.z=f-.6*a.step*k;
}

// Its voice: every third time a little dance comes with it.
void Dieren::Stem(Game& g,Dier& b)
{
    const int who=int(b.soort); const Aard& a=Van(who); b.call=who==Lang || who==Walvis?1.9:1.05; ++b.voices; b.joy=std::max(b.joy,b.voices%3==0?2.6:1.);
    const V3 q=a.body!=Breed::Count?b.body.Mouth():V3{b.x+std::cos(b.yaw)*a.front*b.scale,b.y+std::sin(b.yaw)*a.front*b.scale,b.z+.4};
    Tell(Zeg::Stem,q.x,q.y,q.z,b.scale,who); if(b.voices%3==0) Tell(Zeg::Dans,q.x,q.y,q.z,1.,who);
    Horn(g,b.x,b.y); wild->Roept(*this);
    if(who==Walvis && mount==who && stap==Stap::Rijdt && b.voices%3==0 && b.deep<.5 && !b.air) b.fontein=.001;       // the third time he goes up with it
    else if(who==Walvis && b.deep<.5) Tell(Zeg::Spuit,b.x+std::cos(b.yaw)*3.9,b.y+std::sin(b.yaw)*3.9,b.z+1.6,2.2,who);
}
void Dieren::Horn(const Game&,double x,double y)
{
    wild->Hoort(x,y);
    for(int i=0;i<Count;i++) {
        Dier& b=all[size_t(i)]; if(!Er(i) || i==mount || b.what>=Doet::Komt || b.what==Doet::Slaapt || wild->Rij(i)>=0) continue;
        const double d=std::hypot(b.x-x,b.y-y); if(d>70. || d<.5) continue;
        b.what=Doet::Kijkt; b.clock=-.2-d/80.; b.wait=2.5+b.luck; b.met=20.; b.call=-.5-d/50.-.7*b.luck;                // below nought: it answers when that is over
    }
}

// ---- He rides: on the ground.
void Dieren::Draaf(Game& g,const Control& c,Dier& b,double dt)
{
    const int who=int(b.soort); const Aard& a=Van(who); const double k=who==Klein?std::sqrt(b.scale/2.):1.;
    double gas=std::clamp(c.go,0.,1.),brake=std::clamp(c.brake,0.,1.),steer=std::clamp(c.steer,-1.,1.);
    if(stap==Stap::Rijst && since<.35) gas=brake=0.;
    b.steigert=std::max(0.,b.steigert-dt);
    if(who==Beer && Glijdt(g,c,b,dt)) return;
    if(b.steigert>.15) gas=brake=0.; else if(b.steigert>0. && gas>.3) b.speed=std::max(b.speed,.55*a.run);            // down again, and off it goes
    if((gas>.3 || (pad.gaat && gas>0.)) && std::abs(steer)<.25 && !b.air) { if(--b.kijk<=0) { b.kijk=10; b.wijk=Wijkt(g,b); } steer=std::clamp(steer+b.wijk,-1.,1.); } else { b.kijk=0; b.wijk=0.; }
    const double water=b.swims?.52:1.;
    double want=gas*(c.boost?a.fast:a.run)*k*water; if(brake>.05) want=b.speed>.5?0.:-1.1*a.walk*brake;
    // With its nose in a corner it takes a few steps back and looks for the open side.
    const bool wil=gas>.3 || (pad.gaat && gas>0.);
    if(b.stuck>.9 && wil && !b.swims && b.terug<=0.) { b.terug=.9; b.stuck=0.; if(b.wijk==0.) b.wijk=b.luck>.5?1.:-1.; }
    if(b.terug>0.) { b.terug-=dt; if(wil) { want=-1.5*a.walk; steer=-(b.wijk!=0.?std::copysign(1.,b.wijk):steer); } else b.terug=0.; }
    const double step=.55*a.walk; if(std::abs(steer)>.1 && std::abs(want)<step && brake<.05) want=step*std::abs(steer);                   // it turns by taking a few steps
    // Uphill it works harder.
    if(!b.air && !b.swims && want>2.) { const double r=1.2*a.front*b.scale+.8, up=(Hoog(g,b,b.x+std::cos(b.yaw)*r,b.y+std::sin(b.yaw)*r,b.z+.5)-b.z)/r; want*=std::clamp(1.1-.55*std::max(0.,up),.45,1.); }
    const double pull=b.air?who==Rendier && wild->zweef>0.?4.:.6:std::abs(want)<std::abs(b.speed) || want*b.speed<0.?(brake>.05 || want*b.speed<0.?a.brake:a.brake*.5):a.push*(b.speed<.35*a.run?1.35:1.)*(c.boost?1.15:1.);
    b.push=Ga(b.push,pull,b.push<pull?14.:30.,dt); b.speed=Naar(b.speed,want,b.push*dt);
    // The faster the wider the bend; a big one takes its time to swing round.
    const double v=std::abs(b.speed),rate=a.turn/(1.+v/(who==Lang?9.:14.))*std::clamp(v/(.6*a.walk)+.15,.3,1.)*(b.speed<-.2?-1.:1.)*(b.swims?.75:1.);
    const bool licht=who==Rendier && b.air && wild->zweef>0.; b.spin=Ga(b.spin,steer*rate,b.air?licht?4.:1.2:who==Lang?2.2:who==Drie?4.6:7.,dt);
    // A leap. In the water it jumps out like a dog that wants a stick, onto the quay when that is there.
    if(b.leap>0.) {
        b.leap-=dt; b.x+=b.leapX*dt; b.y+=b.leapY*dt; Zak(g,b,dt); if(b.leap<=0.) b.speed=std::hypot(b.leapX,b.leapY); return;
    }
    const auto ledge=[&](double most) {
        const double base=b.swims?Water(g,b.x,b.y,b.z)-.4*a.hang*b.scale:b.z;
        for(double d=a.front*b.scale+.4;d<a.front*b.scale+4.2;d+=.7) {
            const double x=b.x+std::cos(b.yaw)*d,y=b.y+std::sin(b.yaw)*d; double f=g.Floor(x,y,base+most-.5); f=std::max(f,Terrain(x,y)<base+most?Terrain(x,y):f);
            if(f<base+.25 || f>base+most || f<.1) continue;
            const double z0=b.z; Dier t=b; t.x=x; t.y=y; t.z=f; if(Vol(g,t,x,y,b.yaw,f)) { t.x=x+100.; if(Vol(g,t,x,y,b.yaw,f)) continue; }
            const double up=std::max(.3,f+.55-z0),vz=std::sqrt(2.*Zwaar*up),t1=(vz+std::sqrt(std::max(.1,vz*vz-2.*Zwaar*(f-z0))))/Zwaar;
            b.vz=vz; b.air=true; b.swims=false; b.air0=0.; b.leap=t1; b.leapX=(x-b.x)/t1; b.leapY=(y-b.y)/t1; b.stuck=0.; ++leaps; ++b.jumps; Tell(Zeg::Sprong,b.x,b.y,b.z,1.,who); return true;
        }
        return false; };
    const double climb=who==Lang?1.2:2.1+a.jump*.16;
    // Up there it gallops on: another kick, and another one. After three it comes down.
    if(c.jump && licht && b.air0>.25 && wild->zweef<4.) { wild->zweef+=1.; b.vz=std::max(b.vz,0.)+6.4; ++b.jumps; Tell(Zeg::Sprong,b.x,b.y,b.z,1.,who); Tell(Zeg::Dans,b.x,b.y,b.z+.6,.5,who); cheer=std::max(cheer,1.4); }
    if(c.jump && !b.air && a.jump>0. && stap==Stap::Rijdt) {
        ++b.jumps;
        // The elephant does not jump: it blows water out of its trunk, over everybody. Standing still the others go up on their hind legs.
        if(Slurf(who) && !(b.swims && ledge(climb+.8))) { if(b.douche<=0.) { b.douche=1.7; b.joy=2.; Tell(Zeg::Zacht,b.x,b.y,b.z+2.,1.,who); cheer=std::max(cheer,1.); } return; }
        if(who!=Klein && who!=Ren && v<1.6 && b.stuck<.1 && !b.swims && gas<.3) { if(b.steigert<=0.) { b.steigert=who==Beer?1.9:1.5; b.speed=0.; b.call=0.; Stem(g,b); cheer=std::max(cheer,1.3); } return; }
        if(!(b.swims && ledge(climb+.8))) {
            b.vz=a.jump*k*(b.swims?.72:1.)*(b.jumps%3==0?1.13:1.); b.air=true; b.swims=false; b.air0=0.; ++leaps; b.gv=0.;
            if(who==Rendier && v>.5*a.run && !wild->zweef) { wild->zweef=1.; cheer=std::max(cheer,1.8); }
            Tell(Zeg::Sprong,b.x,b.y,b.z,b.scale,who); if(v>.7*a.run) cheer=std::max(cheer,1.1);
        }
    }
    // It pushes against something it can climb: from the water at once, on land after a moment.
    if(gas>.5 && !b.air && a.jump>0. && b.stuck>(b.swims?.15:.55) && (b.swims || b.stuck<.55+2.5*dt)) { if(ledge(climb+(b.swims?.8:0.))) return; if(b.swims) b.stuck=0.; }
    double lost=0.; const double was=b.speed;
    if(!Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,&lost)) {
        if(std::abs(was)>3.5) { ++bonks; b.shake=.6; Tell(Zeg::Bonk,b.x+std::cos(b.yaw)*a.front*b.scale,b.y+std::sin(b.yaw)*a.front*b.scale,b.z+.8*a.tall*b.scale,std::min(1.6,std::abs(was)*.1),who); }
        b.speed=-.12*was;
    } else b.speed*=1.-std::min(.9,2.6*lost*dt);
    Zak(g,b,dt);
    if(!b.air && v>.85*a.run*k && cheer<=0. && Rand()<dt*.10) cheer=1.4;
}

// The llama listens, mostly. Now and then it stands still and looks at him, hops, turns a round or sits down. Whoever calls or jumps
// has its attention again at once, and then it goes twice as gladly. It never lasts longer than a moment.
bool Dieren::Gril(Game& g,Control& c,Dier& b,double dt)
{
    if(stap!=Stap::Rijdt || b.air || b.swims) return false;
    if(!b.gril) {
        if((b.rustig-=dt)>0.) return false;
        b.gril=1+b.grillen++%4; b.eigen=b.gril==1?1.7:b.gril==2?2.2:b.gril==3?2.4:1.9; Tell(Zeg::Zacht,b.x,b.y,b.z+1.6,1.,Lama); if(b.gril==2) Tell(Zeg::Dans,b.x,b.y,b.z+1.6,.6,Lama);
    }
    b.eigen-=dt; const bool hears=c.horn || c.jump;
    if(hears || b.eigen<=0.) { b.gril=0; b.rustig=13.+15.*Rand(); if(hears) { b.joy=2.; b.speed=std::max(b.speed,.8*Van(Lama).run); c.jump=true; cheer=1.2; } return false; }
    switch(b.gril) {
    case 1: case 4: c.go=c.steer=0.; c.brake=b.speed>.3?1.:0.; break;                                                // no. Look at him. Or just sit
    case 2: c.go=.55; c.boost=false; if(!b.air && std::abs(std::fmod(b.eigen,.55))<dt) { b.vz=3.6; b.air=true; b.air0=0.; b.gv=0.; Tell(Zeg::Sprong,b.x,b.y,b.z,.4,Lama); } break;      // hop, hop, hop
    default: c.go=.45; c.boost=false; c.steer=b.grillen%2?1.:-1.; c.brake=0.; break;                                  // round and round
    }
    (void)g; return true;
}

// The snow bear on its belly: down a white slope for as long as it goes down, on the grass only a little way. Space is another leap.
bool Dieren::Glijdt(Game& g,const Control& c,Dier& b,double dt)
{
    if(b.buik<=0.) return false;
    const Aard& a=Van(Beer); const double was=b.buik; b.buik+=dt;
    if(b.swims) { b.buik=0.; return false; }
    if(c.jump && !b.air) { b.vz=a.jump*(b.jumps%3==2?1.13:1.); b.air=true; b.air0=0.; b.gv=0.; ++b.jumps; ++leaps; Tell(Zeg::Sprong,b.x,b.y,b.z,1.,Beer); cheer=std::max(cheer,1.2); }
    const double r=1.6,cs=std::cos(b.yaw),sn=std::sin(b.yaw),steep=(Hoog(g,b,b.x+r*cs,b.y+r*sn,b.z+.6)-Hoog(g,b,b.x-r*cs,b.y-r*sn,b.z+.6))/(2.*r),white=std::max(g.weather.white,Snowfield(b.x,b.y,b.z)),v=std::abs(b.speed);
    if(!b.air) { b.speed+=(-9.8*std::clamp(steep,-.9,.9)-(white>.3?.55:2.8)-(white>.3?.0016:.004)*v*v+(c.go>.3 && white>.3?.5:0.))*dt; b.speed=std::clamp(b.speed,0.,27.); }
    b.spin=Ga(b.spin,std::clamp(c.steer,-1.,1.)*1.25,b.air?1.:3.,dt); if(v>9. && cheer<=0. && Rand()<dt*.4) cheer=1.4;
    double lost=0.; if(!Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,&lost)) { if(v>3.5) { ++bonks; b.shake=.6; Tell(Zeg::Bonk,b.x+cs*a.front,b.y+sn*a.front,b.z+.6,std::min(1.4,v*.1),Beer); } b.speed=0.; } b.speed*=1.-std::min(.9,1.4*lost*dt);
    const bool air=b.air; Zak(g,b,dt); if(air && !b.air) b.buik=std::max(b.buik,.01);
    if(!b.air && int(was*12.)!=int(b.buik*12.)) Tell(Zeg::Buik,b.x+cs*.8,b.y+sn*.8,b.z,std::clamp(v/12.,.2,1.6),white>.3?Beer:-1);
    if(!b.air && (v<(c.go>.5?.42*a.run:1.4) || (c.brake>.3 && b.buik>.3))) { b.buik=0.; b.shake=.5; b.gz=b.z; b.gv=0.; }
    return true;
}

// ---- He rides: up in the head of the long-neck. She walks like the others; her head goes its own way, over the roofs.
void Dieren::Nek(Game& g,const Control& c,Dier& b,double dt)
{
    const double k=b.scale,steer=std::clamp(c.steer,-1.,1.);
    const double under=stap==Stap::Aai || stap==Stap::Sprong || stap==Stap::Eraf?1.:0.;
    // In her own space: before her, to her left, and up.
    V3 want{.0,0.,0.}; double ahead=7.9,side=-steer*2.1*(.35+.65*Zacht(std::abs(b.speed)/3.)),up=11.9;
    if(under>0.) { const double c0=std::cos(b.yaw),s0=std::sin(b.yaw),dx=him.x-b.x,dy=him.y-b.y,l=std::max(.5,std::hypot(dx,dy)); (void)l; ahead=std::clamp((dx*c0+dy*s0)/k,2.2,9.5); side=std::clamp((dx*s0-dy*c0)/k,-7.,7.); up=(fromZ+.75-b.z)/k; }
    else {
        // Not through a house or a bridge: she holds her head beside it, over it or nearer to her.
        const auto open=[&](double f,double l,double h) {
            const double cs=std::cos(b.yaw),sn=std::sin(b.yaw);
            for(double t:{1.,.62}) { const double z0=5.2,x=b.x+(cs*f+sn*l)*k*t+cs*1.8*(1.-t)*k,y=b.y+(sn*f-cs*l)*k*t+sn*1.8*(1.-t)*k,z=b.z+(z0+(h-z0)*t)*k; zelf=Lang; const bool shut=g.Obstructed(x,y,z-.9,1.15,2.6); zelf=-1; if(shut || Terrain(x,y)>z-1.4) return false; }
            return true; };
        static constexpr double Try[10][3]={{0.,0.,0.},{0.,2.2,0.},{0.,-2.2,0.},{-1.5,3.6,.4},{-1.5,-3.6,.4},{-3.,0.,1.7},{-3.2,4.2,1.},{-3.2,-4.2,1.},{-4.6,0.,2.4},{-1.,0.,-5.2}};
        for(const auto& t:Try) if(open(ahead+t[0],side+t[1],up+t[2])) { ahead+=t[0]; side+=t[1]; up+=t[2]; break; }
    }
    want={side,-ahead,up};
    // A long neck goes slowly and never stops at once.
    const double w=under>0.?2.9:stap==Stap::Rijst?1.9:2.0;
    const auto swing=[&](double& at,double& vel,double goal) { vel+=(w*w*(goal-at)-2.*w*vel)*dt; at+=vel*dt; };
    swing(b.top.x,b.topV.x,want.x); swing(b.top.y,b.topV.y,want.y); swing(b.top.z,b.topV.z,want.z);
}

// ---- He rides: through the air.
void Dieren::Zweef(Game& g,const Control& c,Dier& b,double dt)
{
    const int who=int(b.soort); const Aard& a=Van(who); const double k=b.scale;
    const double gas=std::clamp(c.go,0.,1.),brake=std::clamp(c.brake,0.,1.),steer=std::clamp(c.steer,-1.,1.);
    const bool ready=stap==Stap::Rijdt;
    if(!b.air && !b.flap) {
        // On its feet it hobbles, and as soon as it has some speed it is up.
        const double hold=b.speed;
        const double most=who==Draak?9.:5.5,want=gas*most-(brake>.05?(hold>.5?hold:1.2*brake):0.); b.speed=Naar(b.speed,want,(want>b.speed?6.:10.)*dt);
        b.spin=Ga(b.spin,steer*1.9*std::clamp(std::abs(b.speed)+.4,.4,1.),6.,dt);
        double lost=0.; Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,&lost); Zak(g,b,dt); b.pitch=Ga(b.pitch,0.,5.,dt); b.bank=Ga(b.bank,0.,5.,dt);
        if(b.air || (ready && (c.jump || c.up>.3 || (gas>.5 && since>.5 && (b.speed>.66*most || b.stuck>.3))))) { b.air=true; b.flap=1.; b.vz=std::max(b.vz,7.5); b.speed=std::max(b.speed,7.); b.air0=0.; ++leaps; Tell(Zeg::Vleugel,b.x,b.y,b.z,1.6,who); Tell(Zeg::Sprong,b.x,b.y,b.z,1.,who); cheer=1.6; }
        return;
    }
    b.air0+=dt;
    const double f=Hoog(g,b,b.x,b.y,b.z),w=f<.6?Water(g,b.x,b.y,b.z):-99.,under=std::max(f,w),high=b.z-under;
    const double want=gas>.05?gas*(c.boost?a.fast:a.run):brake>.05?4.5:14.; b.speed=Naar(b.speed,want,(want>b.speed?a.push:brake>.05?a.brake:5.)*dt);
    b.speed=std::clamp(b.speed-b.pitch*7.*dt,0.,a.fast*1.35);
    double climb=c.up>.05?(c.boost?12.:8.5)*c.up:c.up<-.05?15.*c.up:gas>.05?0.:brake>.05?-3.2:-1.2;
    // It looks ahead: over what it can fly over, and it never touches the ground when he does not want to land.
    const bool lands=(brake>.05 || c.up<-.05 || gas<.05) && b.air0>1.2;
    const double see=std::max(6.,b.speed*1.25); double top=under;
    for(double t:{.35,.7,1.}) { const double x=b.x+std::cos(b.yaw)*see*t,y=b.y+std::sin(b.yaw)*see*t; top=std::max(top,std::max(0.,Terrain(x,y))); }
    const double room=lands?0.:3.2; if(b.z<top+room) climb=std::max(climb,std::min(16.,(top+room-b.z)*2.2));
    zelf=who; bool wall=false; for(double t:{.4,.8}) { Pose from; from.x=b.x; from.y=b.y; from.z=b.z; wall=wall || g.Hits(from,b.x+std::cos(b.yaw)*see*t,b.y+std::sin(b.yaw)*see*t,b.z,1.6); } zelf=-1;
    if(wall) climb=std::max(climb,13.);
    if(b.z>1400.) climb=std::min(climb,-2.);
    b.vz=Ga(b.vz,climb,std::abs(climb)>std::abs(b.vz)?2.6:3.4,dt);
    b.bank=Ga(b.bank,steer*std::clamp(.25+b.speed*.03,.3,.85),3.8,dt); b.spin=Ga(b.spin,steer*a.turn/(1.+b.speed/46.),3.6,dt);
    b.pitch=Ga(b.pitch,std::clamp(std::atan2(b.vz,std::max(8.,b.speed)),-.75,.75)+(brake>.05?.22:0.),4.,dt);
    b.flap=std::clamp(.12+std::max(0.,b.vz)*.13+(want>b.speed+1.?.55:0.)+(b.speed<9.?.7:0.)+(c.boost && gas>.05?.3:0.),.12,1.);
    if(ready && c.jump) { b.vz=std::max(b.vz,6.5); b.flap=1.; Tell(Zeg::Vleugel,b.x,b.y,b.z,1.,who); }
    double lost=0.; const double was=b.speed; if(!Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,&lost)) { b.speed=std::max(2.,.4*was); b.vz=std::max(b.vz,5.); if(b.stuck>.6) b.yaw=Rond(b.yaw+(b.luck>.5?1.6:-1.6)*dt); }
    b.speed*=1.-std::min(.9,1.6*lost*dt);
    b.z+=b.vz*dt;
    const double g2=std::max(Hoog(g,b,b.x,b.y,b.z),w>-9.?w-a.hang*k:-99.);
    if(b.z<=g2+.02) {
        if(b.vz<-1. || lands) { b.z=g2; b.air=false; b.flap=0.; b.swims=w>f+.3; const double hard=-b.vz; b.vz=0.; b.gz=b.z; b.gv=0.; b.speed=std::min(b.speed,6.); Tell(b.swims?Zeg::Plons:Zeg::Land,b.x,b.y,b.z,std::clamp(hard*.08,.2,1.),who); }
        else { b.z=g2+.02; b.vz=std::max(0.,b.vz); }
    }
    if(high<2.4 && w>-9. && b.speed>9. && Rand()<dt*6.) Tell(Zeg::Spuit,b.x,b.y,w,.35,who);
}

// ---- He rides: through the sea.
void Dieren::Zwemt(Game& g,const Control& c,Dier& b,double dt)
{
    const int who=int(b.soort); const Aard& a=Van(who); const double k=b.scale;
    const double gas=std::clamp(c.go,0.,1.),brake=std::clamp(c.brake,0.,1.),steer=std::clamp(c.steer,-1.,1.),w=Water(g,b.x,b.y,0.),bottom=Terrain(b.x,b.y);
    double want=gas*(c.boost?a.fast:a.run); if(brake>.05) want=b.speed>.5?0.:-1.2*brake;
    if(std::abs(steer)>.1 && std::abs(want)<1.4 && brake<.05) want=1.4*std::abs(steer);
    if(!b.air) b.speed=Naar(b.speed,want,(want>b.speed?a.push:brake>.05?a.brake:a.brake*.35)*dt);
    b.spin=Ga(b.spin,steer*a.turn/(1.+std::abs(b.speed)/16.)*std::clamp(std::abs(b.speed)/1.5,.35,1.)*(b.speed<-.2?-1.:1.),b.air?.8:who==Walvis?1.8:5.,dt);
    b.bank=Ga(b.bank,steer*std::min(.55,.10+.035*std::abs(b.speed)),3.,dt);
    double lost=0.; const double was=b.speed;
    if(!Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,&lost)) { if(std::abs(was)>4.) { ++bonks; Tell(Zeg::Bonk,b.x+std::cos(b.yaw)*a.front*k,b.y+std::sin(b.yaw)*a.front*k,b.z,.4,who); } b.speed=-.1*was; if(b.stuck>.5) b.yaw=Rond(b.yaw+(b.luck>.5?.9:-.9)*dt); }
    b.speed*=1.-std::min(.9,2.*lost*dt);
    b.swim+=dt*(who==Walvis?.35:who==Schildpad?.6:.9)*(.45+std::abs(b.speed)/a.run);
    // Down while he holds the button, up again by itself. A leap takes along what it had of depth.
    const double most=std::max(0.,w-bottom-(a.hang+.75*a.tall)*k-.7);
    const bool down=c.up<-.05 && !b.air;
    b.deep=std::clamp(b.deep+(down?a.run*.30:-a.run*.26)*dt,0.,std::min(most,60.));
    const double at=w-a.hang*k-b.deep;
    const double pulls=who==Manta && b.vz<0.?.45:1.;
    if(b.air) {
        b.air0+=dt; b.vz-=Zwaar*pulls*dt; b.z+=b.vz*dt; if(b.roll>0.) b.roll=std::max(0.,b.roll-dt*1.15);
        b.pitch=Ga(b.pitch,std::clamp(std::atan2(b.vz,std::max(5.,std::abs(b.speed))),-.95,.95),who==Walvis?2.6:6.,dt);
        if(b.z<=at && b.vz<0.) { b.air=false; ++splashes; Tell(Zeg::Plons,b.x,b.y,w,std::clamp(-b.vz*.11,.3,1.4)*(who==Walvis?3.2:who==Manta?1.4:1.),who); b.vz*=.62; b.since=0.; b.roll=0.; }
    } else {
        b.since+=dt; const double r=who==Walvis?1.5:3.2; b.vz+=((at-b.z)*r*r*1.6-b.vz*2.1*r)*dt; b.z+=b.vz*dt; b.pitch=Ga(b.pitch,std::clamp(b.vz/std::max(3.,std::abs(b.speed)),-.7,.7)*.85,4.,dt);
        if(b.z<bottom+.55*a.tall*k) { b.z=bottom+.55*a.tall*k; b.vz=std::max(0.,b.vz); }
        if(c.jump && stap==Stap::Rijdt) {
            // Three leaps one after another: the third is the highest, with a corkscrew in it.
            b.jumps=b.since<2.4?b.jumps+1:1; const bool third=b.jumps%3==0;
            b.vz=a.jump*(.70+.30*std::min(1.,std::abs(b.speed)/a.run))*(third?1.2:1.)+std::min(5.,std::max(0.,w-b.z)*.55); b.air=true; b.air0=0.; b.deep=0.; ++leaps; b.speed=std::max(b.speed,.45*a.run); cheer=std::max(cheer,1.5);
            if(third && (who==Dolfijn || who==Manta)) b.roll=1.;
            Tell(Zeg::Sprong,b.x,b.y,w,who==Walvis?2.6:1.,who); Tell(Zeg::Spuit,b.x,b.y,w,who==Walvis?2.:.7,who);
        }
    }
}

// ---- Getting on and off. One press: it goes down and looks at him, he strokes it, up he hops, and it stands.
bool Dieren::Afstap(const Game& g,const Dier& b,double& x,double& y,double& z) const
{
    const Aard& a=Van(int(b.soort)); const double k=b.scale; zelf=int(b.soort);
    for(double r:{0.,.9,2.,3.6,5.5}) for(double way:{1.57,-1.57,2.4,-2.4,.7,-.7,3.14,0.}) {
        const double d=a.half*k+1.+r+(std::abs(way)<1.?std::max(0.,a.front*k-.5):std::abs(way)>2.?std::max(0.,-a.rear*k-1.):0.),px=b.x+d*std::cos(b.yaw+way),py=b.y+d*std::sin(b.yaw+way),pz=g.Floor(px,py,b.z+1.4+(a.waar==Waar::Zee?1.8:0.));
        if(pz<.25 || std::abs(pz-b.z)>(a.waar==Waar::Zee?3.6:2.4) || g.Obstructed(px,py,pz+.05,.35)) continue;
        x=px; y=py; z=pz; zelf=-1; return true;
    }
    zelf=-1;
    // Into the water then, beside it.
    x=b.x+(a.half*k+.9)*std::cos(b.yaw+1.57); y=b.y+(a.half*k+.9)*std::sin(b.yaw+1.57); const double f=g.Floor(x,y,b.z+1.),w=Water(g,x,y,b.z); z=w-f>Game::Chest?w+Game::Float:f;
    return false;
}

void Dieren::Klim(Game& g,const Control&,double dt)
{
    Dier& b=Me(); const Aard& a=Van(mount); since+=dt;
    b.feel={}; b.at.reach=0.; b.at.watching=false;
    if(stap==Stap::Aai) {
        // It comes down to him, and he strokes it.
        const double slow=Kent(mount)?AaiKort:AaiLang; Halt(g,b,dt);
        b.feel.lie=mount==Lang?.0:1.; b.feel.stroke=1.; b.feel.happy=1.; b.at.watching=true; b.at.look={him.x,him.y,him.z+1.2};
        if(Slurf(mount)) b.yaw=Rond(b.yaw+std::clamp(Rond(std::atan2(him.y-b.y,him.x-b.x)-b.yaw),-1.5*dt,1.5*dt));       // she turns her trunk to him
        bool ready=since>slow && !(Slurf(mount) && since<3. && std::abs(Rond(std::atan2(him.y-b.y,him.x-b.x)-b.yaw))>.35); if(mount==Lang) { const V3 q=b.body.Mouth(); ready=since>.8 && (std::hypot(q.x-him.x,q.y-him.y)<3.6 && q.z<him.z+2.6); ready=ready || since>4.2; }
        else if(!Zeedier(b) && since>.35) { const V3 to=b.body.In({him.x,him.y,him.z}); if(to.y<-.3*a.front && a.waar==Waar::Land) { const double dx=b.x-him.x,dy=b.y-him.y,l=std::max(.1,std::hypot(dx,dy)); b.at.reach=.7*Zacht((slow-since)/.5); b.at.to={him.x+dx/l*1.1,him.y+dy/l*1.1,him.z+1.15}; b.at.nose=.1; } }
        if(ready) { stap=Stap::Sprong; since=0.; fromX=g.fleet[Foot].x; fromY=g.fleet[Foot].y; fromZ=g.fleet[Foot].z; fromYaw=g.fleet[Foot].yaw; took=Slurf(mount)?3.7:HopLang; Tell(Zeg::Op,fromX,fromY,fromZ,b.scale,mount); }
    } else if(Vangt()) {
        // He falls on, slower and slower; it comes up under him along a bow and has him on its back.
        auto& w=*wild; const double t=std::clamp(since/took,0.,1.),r=(1.-t)*(1.-t),e=1.-std::exp(-1.6*dt); w.valX+=(6.*std::cos(fromYaw)-w.valX)*e; w.valY+=(6.*std::sin(fromYaw)-w.valY)*e; w.valZ+=(-4.5-w.valZ)*e; fromX+=w.valX*dt; fromY+=w.valY*dt; fromZ+=w.valZ*dt;
        const Seat on=Sits(mount,false); const dino::Place& lijf=b.body.Where(); const double high=on.z-lijf.z-a.low*b.scale,x=fromX+w.vanX*r-(on.x-lijf.x),y=fromY+w.vanY*r-(on.y-lijf.y),z=fromZ+.75+w.vanZ*r-3.2*std::sin(Pi*t)*(1.-t)-high,was=b.yaw;
        const double far=std::hypot(x-b.x,y-b.y); if(far>1.e-4) b.yaw=Rond(b.yaw+std::clamp(Rond((t<.8?std::atan2(y-b.y,x-b.x):fromYaw)-b.yaw),-2.4*dt,2.4*dt));
        b.vz=(z-b.z)/std::max(1.e-4,dt); b.speed=std::clamp(far/std::max(1.e-4,dt),8.,60.); b.x=x; b.y=y; b.z=z; b.gz=z; b.gv=0.; b.pitch=Ga(b.pitch,.22*(1.-t),4.,dt); b.bank=Ga(b.bank,std::clamp(Rond(b.yaw-was)/std::max(1.e-4,dt)*.3,-.5,.5),4.,dt); b.air=true; b.flap=1.; b.feel.flap=1.; b.feel.happy=1.; b.at.watching=true; b.at.look={fromX,fromY,fromZ+.8};
        if(since>=took) { w.vangt=false; stap=Stap::Rijst; since=0.; cheer=2.4; ++rides; b.joy=1.2; b.speed=std::max(b.speed,14.); b.vz=-1.; if(!Kent(mount)) Tell(Zeg::Dans,b.x,b.y,b.z+1.,1.,mount); kent|=1u<<mount; Stem(g,b); Tell(Zeg::Vleugel,b.x,b.y,b.z,1.6,mount); Tell(Zeg::Dans,b.x,b.y,b.z+1.6,.7,mount); }
    } else if(stap==Stap::Sprong) {
        Halt(g,b,dt); b.feel.lie=mount==Lang?0.:1.; b.feel.happy=1.;
        if(Slurf(mount)) {                                       // she lifts him up with her trunk, over her head, and sets him down behind her ears
            const Seat on=Sits(mount,false); const double t=since/took,k=Zacht((t-.32)/.46),c=std::cos(b.yaw),s=std::sin(b.yaw),x1=on.x+1.15*c,y1=on.y+1.15*s,z1=on.z+.95; b.feel.lie=1.-Zacht(t*2.); b.at.reach=t<.86?1.:0.; b.at.nose=-.4*k;
            { const V3 m=b.body.Mouth(); const double l=std::sqrt((m.x-b.punt.x)*(m.x-b.punt.x)+(m.y-b.punt.y)*(m.y-b.punt.y)+(m.z-b.punt.z)*(m.z-b.punt.z)),e=b.vast?std::min(1.-std::exp(-32.*dt),6.5*dt/std::max(1.e-6,l)):1.; b.punt={b.punt.x+(m.x-b.punt.x)*e,b.punt.y+(m.y-b.punt.y)*e,b.punt.z+(m.z-b.punt.z)*e}; b.vast=true; }
            b.at.to={fromX+(x1-fromX)*k+.7*c*std::sin(Pi*k),fromY+(y1-fromY)*k+.7*s*std::sin(Pi*k),fromZ+.42+(z1-fromZ-.42)*std::min(1.,k*1.25)+.35*std::sin(Pi*k)};
        }
        if(since>=took) { b.vast=false; stap=Stap::Rijst; since=0.; cheer=1.3; ++rides; b.joy=1.2; if(!Kent(mount)) Tell(Zeg::Dans,b.x,b.y,b.z+a.tall*b.scale,1.,mount); if(mount<Vast) { kent|=1u<<mount; last=mount; } Stem(g,b); }
    } else if(stap==Stap::Eraf) {
        Halt(g,b,dt); b.feel.lie=mount==Lang?0.:.5; b.feel.happy=1.;
        if(since>=took) {
            Pose& p=g.fleet[Foot]; p.x=toX; p.y=toY; p.z=toZ; p.speed=p.vz=0.; g.airborne=false; if(Zeedier(b) || g.Water(toX,toY,toZ)-g.Floor(toX,toY,toZ+.5)>Game::Chest) g.swim=true;
            Tell(Zeg::Af,toX,toY,toZ,1.,mount); b.what=Doet::Volgt; b.clock=0.; b.wait=26.; stap=Stap::Niets; mount=-1; g.sound=Cue::Switch;
        }
    } else if(stap==Stap::Glijdt) {
        // Down her neck, over her back and along her tail.
        Halt(g,b,dt); b.feel.happy=1.; const double l=b.body.SlideLong(); const V3 q=b.body.Slide(slide),n=b.body.Slide(std::min(1.,slide+.03));
        const double drop=std::clamp((q.z-n.z)/std::max(.1,std::hypot(std::hypot(n.x-q.x,n.y-q.y),n.z-q.z)),-.3,1.);
        slideV=std::clamp(slideV+(9.81*drop-1.1-.09*slideV*slideV)*dt,1.6,9.5); if(since>.9) slide+=slideV*dt/std::max(1.,l); cheer=.5;
        if(slide>=1.) {
            const V3 e=b.body.Slide(1.); double x=e.x-std::cos(b.yaw)*1.4,y=e.y-std::sin(b.yaw)*1.4,z=g.Floor(x,y,b.z+1.); zelf=mount;
            if(z<.25 || std::abs(z-b.z)>2.6 || g.Obstructed(x,y,z+.05,.35)) Afstap(g,b,x,y,z);
            zelf=-1; Pose& p=g.fleet[Foot]; p.x=x; p.y=y; p.z=z; p.yaw=Rond(b.yaw+Pi); p.speed=p.vz=0.; g.airborne=false; Tell(Zeg::Land,x,y,z,.3,-1); Tell(Zeg::Af,x,y,z,1.,mount); b.what=Doet::Volgt; b.clock=0.; b.wait=26.; stap=Stap::Niets; mount=-1; g.sound=Cue::Switch;
        }
    }
}

Dieren::Offer Dieren::Near(const Game& g,int* who) const
{
    if(who) *who=Wat();
    if(!awake) return Offer::Nothing;
    if(Busy()) return Rides()?Offer::Off:Offer::Nothing;
    if(g.active!=Foot || g.riding>=0 || g.hoist>0. || g.space.Busy() || g.rail.aboard>=0 || g.fair.Busy() || g.dinos.Busy()) return Offer::Nothing;
    const Pose& p=g.fleet[Foot];
    const Dier& egg=all[size_t(Klein)];
    if(!uit) { if(who) *who=Klein; if(egg.what==Doet::Hand) return Offer::Rub; if(egg.what==Doet::Ei && std::hypot(p.x-egg.x,p.y-egg.y)<1.9 && std::abs(p.z-egg.z)<1.6 && !g.airborne) return Offer::Pick; }
    if(appel<=0. && worp.er && worp.ligt && !g.airborne && std::hypot(p.x-worp.x,p.y-worp.y)<1.3 && std::abs(p.z-worp.z)<1.2) return Offer::Appel;        // there it lies
    if(double kx=0.,ky=0.,kz=0.;appel<=0. && !g.airborne && Kist(kx,ky,kz) && std::hypot(p.x-kx,p.y-ky)<1.75 && std::abs(p.z-kz)<1.4) return Offer::Appel;
    int best=-1; double near=9.;
    for(int i=0;i<Count;i++) {
        const Dier& b=all[size_t(i)]; const Aard& a=Van(i); if(!a.er || b.what==Doet::Ei || b.what==Doet::Hand || b.what==Doet::Breekt) continue;
        const bool sea=a.waar==Waar::Zee; const double reach=sea?(i==Walvis?5.5:3.6):i==Lang?2.6:2.2;
        double d=Gap(b,p.x,p.y); if(i==Lang && b.what!=Doet::Slaapt) { const V3 q=b.body.Mouth(); if(q.z<p.z+3.4) d=std::min(d,std::hypot(q.x-p.x,q.y-p.y)-1.5); }
        if(d>reach || std::abs(p.z-b.z)>(sea?4.5:2.6) || (b.air && !sea) || (g.airborne && !sea)) continue;
        d+=i==Klein?.35:0.; if(d<near) { near=d; best=i; }
    }
    // Behind a friend, when his animal stands still or goes slowly.
    if(!g.airborne) for(const Wild::Ander& q:wild->anderen) {
        const Dier& b=q.dier; if(q.klein || !q.vrij || std::abs(b.speed)>3. || (b.air && !Zeedier(b))) continue;
        const double d=Naast(Van(int(b.soort)),b.scale,b.x,b.y,b.yaw,p.x,p.y); if(d<2.6 && d<near && std::abs(p.z-b.z)<(Zeedier(b)?4.5:2.8)) { if(who) *who=q.who; return Offer::Achter; }
    }
    if(best<0) {
        // One of those that live in the wild came to him.
        const int w=g.airborne?-1:wild->Dichtbij(*this,p.x,p.y,p.z,1.15); if(w<0) return appel>0. && !g.airborne?Offer::Gooi:Offer::Nothing;
        if(who) *who=Wilde+w;
        if(const Wild::Wezen& q=wild->alle[size_t(w)];!q.jong && Wild::Rijdbaar(q.volk)>=0 && Wild::Kent(*this,q.volk) && q.stroke<=1.5 && !q.vliegt && q.deep<.1) return Offer::Mount;
        return Offer::Stroke;
    }
    if(who) *who=best;
    return best==Klein && groei<Groot?Offer::Stroke:Offer::Mount;
}

bool Dieren::Use(Game& g)
{
    int who=-1; const Offer o=Near(g,&who); Pose& p=g.fleet[Foot];
    switch(o) {
    case Offer::Nothing: return Busy();
    case Offer::Achter: { mee=who; stap=Stap::Mee; mount=-1; since=0.; petting=0.; cheer=1.3; p.speed=p.vz=0.; g.airborne=false; g.swim=false; Tell(Zeg::Op,p.x,p.y,p.z,1.,Wat()); g.sound=Cue::Switch; return true; }
    case Offer::Off: {
        if(stap==Stap::Mee) { if(since>.4) Drop(g); return true; }
        if(stap==Stap::Rijst && since<.4) return true;
        Dier& b=Me();
        if(b.air && b.z-std::max(0.,Hoog(g,b,b.x,b.y,b.z))>14. && Van(mount).waar==Waar::Lucht) {
            // High in the air: he lets go, falls and hangs under his parachute, and it flies along with him.
            const Seat s=Sits(); p.x=s.x; p.y=s.y; p.z=s.z-1.2; p.yaw=b.yaw; p.speed=std::min(14.,b.speed*.5); p.vz=0.; g.airborne=true; g.skydive=true; g.chute=false; b.what=Doet::Volgt; b.clock=0.; b.wait=40.; stap=Stap::Niets; mount=-1; g.sound=Cue::Switch; return true;
        }
        if(b.air && Van(mount).waar!=Waar::Zee && b.z-Hoog(g,b,b.x,b.y,b.z)>2.) return true;            // in the middle of a jump: a moment
        const Seat s=Sits(); fromX=s.x; fromY=s.y; fromZ=s.z-.85; fromYaw=std::atan2(s.fy,s.fx);
        if(mount==Lang) { stap=Stap::Glijdt; since=0.; slide=0.; slideV=1.6; cheer=5.; Tell(Zeg::Glij,s.x,s.y,s.z,1.,mount); return true; }
        Afstap(g,b,toX,toY,toZ); stap=Stap::Eraf; since=0.; took=AfLang+(b.fontein>0.?.09:.02)*std::abs(fromZ-toZ); if(b.fontein>0.) { b.fontein=0.; cheer=std::max(cheer,1.4); } return true; }
    case Offer::Appel: { appel=1.; ++gepakt; hapt=-1; g.sound=Cue::Switch; if(worp.er && worp.ligt && std::hypot(p.x-worp.x,p.y-worp.y)<1.3) { worp.er=false; return true; } double kx=0.,ky=0.,kz=0.; if(Kist(kx,ky,kz)) p.yaw=std::atan2(ky-p.y,kx-p.x); return true; }
    case Offer::Gooi: return Gooi(g);
    case Offer::Pick: { Dier& b=all[size_t(Klein)]; b.what=Doet::Hand; b.clock=0.; handen=0.; Tell(Zeg::Op,b.x,b.y,b.z,.4,Klein); Tell(Zeg::Tik,b.x,b.y,b.z,1.,Klein); g.sound=Cue::Switch; return true; }
    case Offer::Rub: { Dier& b=all[size_t(Klein)]; warm=std::min(1.,warm+.16); b.shake=.7; petting=.9; pats=Klein; Tell(Zeg::Tik,b.x,b.y,b.z,1.2,Klein); return true; }
    case Offer::Stroke: {
        if(who>=Wilde) { if(const Wild::Wezen& q=wild->alle[size_t(who-Wilde)];q.stroke>1.5 && Wild::Rijdbaar(q.volk)>=0) return true; wild->Aait(*this,who-Wilde,p.x,p.y); petting=2.4; pats=who; const V3 q=Geaaid(); p.yaw=std::atan2(q.y-p.y,q.x-p.x); p.speed=0.; Tell(Zeg::Aai,q.x,q.y,q.z+.3,1.,who); Tell(Zeg::Zacht,q.x,q.y,q.z+.3,1.,who); return true; }
        Dier& b=all[size_t(who)]; b.stroke=2.4; petting=2.4; pats=who; b.joy=3.; p.yaw=std::atan2(b.y-p.y,b.x-p.x); p.speed=0.; kent|=1u<<who; Tell(Zeg::Aai,b.x,b.y,b.z+.5,1.,who); Tell(Zeg::Zacht,b.x,b.y,b.z+.5,b.scale,who); if(who==Klein) Groeit(.05); return true; }
    case Offer::Mount: {
        if(who>=Wilde) { const int i=who-Wilde; who=Wild::Rijdbaar(wild->alle[size_t(i)].volk); if(who<0 || !wild->Leent(*this,i)) return false; }
        mount=who; Dier& b=Me(); stap=Stap::Aai; since=0.; b.what=Doet::Draagt; b.clock=0.; b.stuck=b.leap=b.push=b.trip=0.; b.call=0.; b.flap=0.; b.fontein=0.; if(!Zeedier(b)) { b.air=false; }
        petting=0.; fromX=p.x; fromY=p.y; fromZ=p.z; p.yaw=std::atan2(b.y-p.y,b.x-p.x); fromYaw=p.yaw; p.speed=p.vz=0.; g.airborne=false; g.swim=false;
        Tell(Zeg::Aai,b.x,b.y,b.z+1.,1.,who); Tell(Zeg::Zacht,b.x,b.y,b.z+1.,b.scale,who);
        // He climbed onto a chair or stands on a roof: the place he comes from may be anywhere, the hop starts there.
        return true; }
    }
    return false;
}

void Dieren::Drop(Game& g)
{
    if(!Busy()) return;
    wild->vangt=false;
    Dier& b=Me(); Pose& p=g.fleet[Foot]; double x=0.,y=0.,z=0.; b.fontein=0.; Afstap(g,b,x,y,z);
    p.x=x; p.y=y; p.z=z; p.yaw=b.yaw; p.pitch=p.bank=p.speed=p.vz=0.; g.airborne=false; if(stap==Stap::Mee) { stap=Stap::Niets; mee=-1; g.sound=Cue::Switch; return; } b.what=Doet::Volgt; b.clock=0.; b.wait=10.; b.speed=0.; stap=Stap::Niets; mount=-1; g.sound=Cue::Switch;
}

// He falls, he whistles, and there it is: from behind him and from below, right under him. Nobody ever hits the ground.
bool Dieren::Vangt() const { return wild->vangt && stap==Stap::Sprong; }
bool Dieren::Vang(Game& g,int who)
{
    Pose& p=g.fleet[Foot]; if(!Er(who)) return false;
    const double under=std::max(0.,g.Floor(p.x,p.y,p.z)); if(p.z-under<24.+std::max(0.,-p.vz-5.)*.7) return false;
    auto& w=*wild; mount=who; last=who; Dier& b=Me(); stap=Stap::Sprong; since=0.; took=1.9; petting=0.; cheer=.9;
    fromX=p.x; fromY=p.y; fromZ=p.z; fromYaw=p.yaw; w.vangt=true; w.valX=p.speed*std::cos(p.yaw); w.valY=p.speed*std::sin(p.yaw); w.valZ=p.vz;
    const double side=Rand()<.5?-1.:1.,c=std::cos(p.yaw),s=std::sin(p.yaw); w.vanX=-44.*c-side*17.*s; w.vanY=-44.*s+side*17.*c; w.vanZ=-7.;
    const Dier leeg=b; b.body.Forget(); b.what=Doet::Draagt; b.clock=0.; b.stuck=b.leap=b.push=b.trip=b.roll=0.; b.luck=leeg.luck; b.scale=leeg.scale; b.air=true; b.swims=false; b.flap=1.; b.air0=1.; b.gv=b.vz=0.; b.x=fromX+w.vanX; b.y=fromY+w.vanY; b.z=fromZ+w.vanZ-2.; b.gz=b.z; b.yaw=p.yaw; b.speed=30.;
    p.speed=p.vz=0.; g.airborne=g.chute=g.skydive=false; Stem(g,b); Tell(Zeg::Vleugel,b.x,b.y,b.z,2.,who); g.sound=Cue::Switch; return true;
}

// Whom he rode last comes to him, from wherever that is: round the corner, out of the sky, or up out of the sea.
void Dieren::Whistle(Game& g)
{
    if(!awake || Busy()) return;
    if(g.active==Foot && g.airborne && (g.chute || g.skydive || g.fleet[Foot].vz<-7.)) { const bool vliegt=last>=0 && Van(last).waar==Waar::Lucht; if(Vang(g,vliegt?last:!Kent(Draak) && Kent(Vlieg)?Vlieg:Draak)) return; }
    Wild& W=*wild; W.fluit=clock-W.fluitT<4.5?W.fluit+1:1; W.fluitT=clock;
    if(W.fluit>=3) { W.fluit=0; W.komT=.2; for(int i=0;i<Vast;i++) if(Er(i) && Kent(i) && i!=last && i!=Klein && (Van(i).waar!=Waar::Zee || him.swims || Terrain(him.x,him.y)<3.)) W.komen|=1u<<i; }
    if(last>=0) Haal(g,last);
}
void Dieren::Haal(Game& g,int who)
{
    if(who<0 || who>=Count || !Er(who)) return;
    Dier& b=all[size_t(who)]; const Aard& a=Van(who); if(b.what==Doet::Ei || b.what==Doet::Hand || b.what==Doet::Breekt) return;
    const double d=std::hypot(b.x-him.x,b.y-him.y);
    if(d<7.) { b.met=0.; b.joy=1.5; b.call=-.3; return; }
    if(a.waar==Waar::Zee && d>140. && Terrain(him.x,him.y)>.4) return;
    if(d>75.) {
        // Out of sight, at the end of a free way to him. Not on his own height (a roof, a tower): then at the foot of it.
        bool found=false; const double voet=std::max(.4,Terrain(him.x,him.y)); const int keer=him.z-voet>5.?80:40;
        for(int n=0;n<keer && !found;n++) {
            const double grond=n<40?him.z:voet,way=him.yaw+Pi+(Rand()-.5)*(n%40<12?2.4:6.),r=30.+22.*Rand()+(a.waar==Waar::Lucht?25.:0.),x=him.x+r*std::cos(way),y=him.y+r*std::sin(way);
            if(a.waar==Waar::Zee) { if(Terrain(x,y)>-(a.hang+a.tall)*b.scale-1.) continue; b.x=x; b.y=y; b.z=-a.hang*b.scale-1.5; b.deep=1.5; b.swims=true; found=true; break; }
            const double f=Hoog(g,b,x,y,grond+1.); if(f<.4 || std::abs(f-grond)>9.) continue;
            Dier t=b; t.x=x+300.; t.y=y; t.z=f; t.yaw=way+Pi; if(Vol(g,t,x,y,way+Pi,f)) continue;
            if(n%40<30 && a.waar==Waar::Land) { t.x=x; if(Vrij(g,t,way+Pi,r-5.)<r-8.) continue; }          // a way without a house in it goes before one round the corner
            b.x=x; b.y=y; b.z=f+(a.waar==Waar::Lucht?26.:0.); b.air=a.waar==Waar::Lucht; b.flap=b.air?1.:0.; found=true;
        }
        if(!found) return;
        b.yaw=std::atan2(him.y-b.y,him.x-b.x); b.speed=.5*a.run; b.gz=b.z; b.gv=b.vz=0.; b.body.Forget(); b.swims=a.waar==Waar::Zee;
    }
    b.what=Doet::Komt; b.clock=0.; b.stuck=b.omweg=b.achter=0.; b.benen=b.poging=0; b.call=-.25;
}

// ---- What they do by themselves.
void Dieren::Halt(Game& g,Dier& b,double dt)
{
    const Aard& a=Van(int(b.soort)); b.speed=Naar(b.speed,0.,a.brake*dt); b.spin=Naar(b.spin,0.,a.turn*4.*dt);
    if(std::abs(b.speed)>.01) { if(!Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,nullptr)) b.speed=0.; }
    if(a.waar==Waar::Zee) {
        const double at=Water(g,b.x,b.y,0.)-a.hang*b.scale-b.deep; b.deep=std::max(0.,b.deep-1.5*dt); if(b.air) { b.vz-=Zwaar*dt; b.z+=b.vz*dt; if(b.z<at) { b.air=false; Tell(Zeg::Plons,b.x,b.y,at+a.hang*b.scale,int(b.soort)==Walvis?2.6:.8,int(b.soort)); } }
        else { b.vz+=((at-b.z)*9.-b.vz*6.)*dt; b.z+=b.vz*dt; } b.pitch=Ga(b.pitch,0.,3.,dt); b.bank=Ga(b.bank,0.,3.,dt); b.swim+=dt*.35;
    } else if(b.flap<=0. || a.waar!=Waar::Lucht) Zak(g,b,dt);
    else {
        b.vz=Ga(b.vz,-3.,2.,dt); b.z+=b.vz*dt; const double f=std::max(Hoog(g,b,b.x,b.y,b.z),0.);
        if(b.z<=f) { b.z=f; b.air=false; b.flap=0.; b.vz=0.; b.gz=f; b.gv=0.; } }
}

// One step of the way to a place. True when it is there.
bool Dieren::Loop(Game& g,Dier& b,double x,double y,double pace,double near,double dt)
{
    const Aard& a=Van(int(b.soort)); const double dx=x-b.x,dy=y-b.y,d=std::hypot(dx,dy);
    if(d<near) { Halt(g,b,dt); return true; }
    const double e=Rond(std::atan2(dy,dx)-b.yaw),v=std::abs(b.speed),slow=.6*v*v/std::max(1.,a.brake)+near;
    double want=pace*std::clamp(1.25-std::abs(e)*.8,.12,1.); if(d<slow) want=std::min(want,std::max(.5*a.walk,pace*(d-near*.7)/std::max(.1,slow)));
    b.speed=Naar(b.speed,want,(want>b.speed?a.push:a.brake)*dt);
    const double turn=a.turn*(1.3-std::min(.7,v/std::max(4.,a.fast))); b.spin=Naar(b.spin,std::clamp(e*2.6,-turn,turn),turn*5.*dt);
    const bool went=Schuif(g,b,Rond(b.yaw+b.spin*dt),dt,nullptr); if(!went) b.speed*=1.-std::min(1.,4.*dt);
    if(a.waar==Waar::Zee) { const double at=Water(g,b.x,b.y,0.)-a.hang*b.scale-b.deep; if(b.air) { b.vz-=Zwaar*dt; b.z+=b.vz*dt; b.pitch=Ga(b.pitch,std::clamp(std::atan2(b.vz,std::max(4.,b.speed)),-.9,.9),5.,dt); if(b.z<at) { b.air=false; Tell(Zeg::Plons,b.x,b.y,at+a.hang*b.scale,int(b.soort)==Walvis?2.6:.8,int(b.soort)); } }
        else { b.vz+=((at-b.z)*7.-b.vz*5.)*dt; b.z+=b.vz*dt; b.pitch=Ga(b.pitch,std::clamp(b.vz/std::max(2.,b.speed),-.5,.5),3.,dt); } b.bank=Ga(b.bank,b.spin*.35,3.,dt); b.swim+=dt*(int(b.soort)==Walvis?.35:.8)*(.45+b.speed/a.run); }
    else Zak(g,b,dt);
    return false;
}

void Dieren::Leeft(Game& g,Dier& b,int i,double dt)
{
    const Aard& a=Van(i); const double gap=Gap(b,him.x,him.y),d=std::hypot(b.x-him.x,b.y-him.y),home=std::hypot(b.x-b.hx,b.y-b.hy);
    b.feel={}; b.at.reach=0.; b.at.nose=0.; b.at.watching=false; b.clock+=dt; b.wait-=dt; b.met=std::max(0.,b.met-dt); b.stroke=std::max(0.,b.stroke-dt);
    const auto look=[&]() { b.at.watching=true; b.at.look={him.x,him.y,him.z+(him.foot?1.15:1.3)}; };
    const auto turned=[&](double x,double y,double most) { const double e=Rond(std::atan2(y-b.y,x-b.x)-b.yaw); if(std::abs(e)<most) return; const double yaw=Rond(b.yaw+std::clamp(e*1.6,-.8*a.turn,.8*a.turn)*dt); if(!Vol(g,b,b.x,b.y,yaw,b.z)) { b.yaw=yaw; b.speed=Naar(b.speed,.35*a.walk,a.push*dt); } };
    if(b.call<0.) { b.call+=dt; if(b.call>=0.) { b.call=.9; ++b.voices; b.joy=std::max(b.joy,1.); const V3 q=b.body.Mouth(); Tell(d<30.?Zeg::Stem:Zeg::Zacht,q.x,q.y,q.z,b.scale,i); } }
    else b.call=std::max(0.,b.call-dt);
    // A flyer that is still up comes down round him in a wide bend.
    if(a.waar==Waar::Lucht && b.air) {
        const double r=him.flies?9.:std::max(4.,.35*(b.z-him.z)),way=clock*.5+b.luck*6.,x=him.x+r*std::cos(way),y=him.y+r*std::sin(way),e=Rond(std::atan2(y-b.y,x-b.x)-b.yaw),far=std::hypot(x-b.x,y-b.y);
        b.speed=Naar(b.speed,std::clamp(far*.9,him.flies?10.:5.,26.),9.*dt); b.spin=Ga(b.spin,std::clamp(e*1.8,-1.5,1.5),3.,dt); b.bank=Ga(b.bank,std::clamp(e,-.7,.7),3.,dt); const double yaw=Rond(b.yaw+b.spin*dt); b.x+=std::cos(yaw)*b.speed*dt; b.y+=std::sin(yaw)*b.speed*dt; b.yaw=yaw;
        const double f=std::max(0.,Hoog(g,b,b.x,b.y,b.z)),goal=him.flies?him.z-3.:far<9.+.4*(b.z-him.z)?f-1.:std::max(f+4.,std::min(b.z,him.z+.35*far)); b.vz=Ga(b.vz,std::clamp((goal-b.z)*.9,-9.,8.),2.5,dt); b.z+=b.vz*dt; b.pitch=Ga(b.pitch,std::clamp(b.vz/std::max(6.,b.speed),-.6,.6),3.,dt);
        b.flap=std::clamp(.25+.1*b.vz+(b.speed<8.?.6:0.),.1,1.); if(b.z<=f) { b.z=f; b.air=false; b.flap=0.; b.vz=0.; b.speed=std::min(3.,b.speed); b.gz=f; b.gv=0.; Tell(Zeg::Land,b.x,b.y,b.z,.4,i); if(b.what==Doet::Komt) { b.what=Doet::Volgt; b.clock=0.; b.wait=30.; } }
        return;
    }
    if(wild->Loopt(g,*this,b,i,dt)) return;             // in the parade
    if(Ruikt(g,b,i,dt)) return;
    b.pitch=Ga(b.pitch,0.,4.,dt); b.bank=Ga(b.bank,0.,4.,dt);
    if(b.what==Doet::Komt) {
        const double pace=std::clamp(d*.55,a.walk,a.fast*.9); b.feel.happy=d<14.?1.:0.; look();
        // Somebody who knows him goes round a corner by himself when nobody sees it.
        if(Omweg(g,b,d,dt)) return;
        if(b.stuck>1.6 && d>9. && !OpKar(b,b.x+(him.x-b.x)*.06,b.y+(him.y-b.y)*.06,b.yaw)) { b.x+=(him.x-b.x)*.06; b.y+=(him.y-b.y)*.06; b.z=Hoog(g,b,b.x,b.y,std::min(him.z,b.z+4.)+1.); b.gz=b.z; b.stuck=.8; }
        if(Loop(g,b,him.x,him.y,pace,a.front*b.scale+1.5,dt) || b.clock>25.) { b.what=Doet::Volgt; b.going=false; b.opzij=b.omweg=b.achter=0.; b.benen=b.poging=0; b.clock=0.; b.wait=30.; b.joy=3.; }
        return;
    }
    if(b.what==Doet::Volgt) {
        // It walks along with him for a while, and stays with him when he stands still.
        look(); b.feel.happy=b.joy>0. || d<8.?1.:0.; const double keep=a.front*b.scale+(i==Lang?6.:2.6);
        if(i==Lang) {
            // Over a car she does not come to rest: a place round him where she can stand with her whole body, looking at him.
            b.opzij=std::max(0.,b.opzij-dt); if(b.going && (b.opzij<=0. || b.stuck>2.5 || !him.foot || him.speed>1.5)) b.going=false;
            if(!b.going && b.opzij<=0. && him.foot && him.speed<.6 && d<keep+2.5 && OpKar(b,b.x,b.y,b.yaw)) {
                b.opzij=14.; b.stuck=b.omweg=b.achter=0.; Dier t=b; t.x+=300.; const double hier=std::atan2(b.y-him.y,b.x-him.x);
                for(int n=0;n<32 && !b.going;n++) {
                    const double way=hier+(n%16+1)/2*.3927*(n&1?1.:-1.),r=keep+(n<16?.6:2.2),x=him.x+r*std::cos(way),y=him.y+r*std::sin(way),z=Hoog(g,b,x,y,b.z+.5);
                    if(z<.4 || std::abs(z-b.z)>2. || OpKar(b,x,y,way+Pi) || Vol(g,t,x,y,way+Pi,z)) continue;
                    b.gx=x; b.gy=y; b.going=true;
                }
            }
            if(b.going) { if(Loop(g,b,b.gx,b.gy,1.6*a.walk,1.,dt)) b.going=false; return; }
        }
        if(d>keep+2.5 && him.foot) { if(!Omweg(g,b,d,dt)) Loop(g,b,him.x,him.y,std::clamp((d-keep)*.8,.8*a.walk,a.run*.8),keep,dt); } else { b.omweg=b.achter=0.; b.benen=0; Halt(g,b,dt); if(d<14. && b.straal==0.) turned(him.x,him.y,.5); }
        if(b.wait<0. || d>65. || b.stuck>3. || (!him.foot && !him.swims)) { b.what=Doet::Staat; b.wait=2.+4.*b.luck; b.stuck=0.; }
        return;
    }
    if(b.stroke>0.) { Halt(g,b,dt); look(); b.feel.stroke=1.; b.feel.happy=1.; b.feel.lie=.35; return; }
    if(nightly>.6 && gap>7. && b.what!=Doet::Kijkt) {
        Halt(g,b,dt); if(b.what!=Doet::Slaapt) { b.what=Doet::Slaapt; b.clock=0.; } b.feel.lie=1.; b.feel.sleep=b.clock>2.5?1.:0.; return;
    }
    if(b.what==Doet::Slaapt) { b.what=Doet::Kijkt; b.clock=0.; b.wait=4.; }
    // He is here. Whoever knows him comes to him; the others look up, and wait to see what he does.
    if(b.met<=0. && gap<26. && him.foot) { b.met=40.+30.*b.luck; b.what=Doet::Kijkt; b.clock=0.; b.wait=4.; if(b.call==0.) b.call=-.2-.5*b.luck; if(Kent(i)) { b.what=Doet::Komt; b.clock=0.; } }
    if(b.what==Doet::Kijkt) { look(); Halt(g,b,dt); b.feel.happy=b.clock>.8 && gap<16.?.9:0.; b.feel.alert=std::clamp(1.2-b.clock,0.,1.); turned(him.x,him.y,.9); if(b.wait<0.) { b.what=Doet::Staat; b.wait=1.+2.*Rand(); } return; }
    // Close by it waits for him: he is about to climb on.
    if(him.foot && gap<4.5 && him.speed<4.5) {
        Halt(g,b,dt); look(); b.feel.happy=.7; 
        if(b.what==Doet::Loopt) b.what=Doet::Staat;
        b.wait=std::max(b.wait,1.5); return;
    }
    if(b.what==Doet::Loopt) { const bool there=Loop(g,b,b.gx,b.gy,b.pace,1.2,dt); if(there || b.stuck>1.4 || b.clock>45.) { b.stuck=0.; b.clock=0.; const bool eats=Rand()<.72; b.what=eats?Doet::Eet:Doet::Staat; b.wait=eats?6.+9.*Rand():2.+4.*Rand(); } return; }
    Halt(g,b,dt);
    if(b.what==Doet::Eet && b.wait>0. && a.body!=Breed::Count) { static constexpr V3 Gras[4]={{.1,-2.45,.16},{1.,-6.8,.5},{0.,-.46,.04},{0.,-.33,.03}}; const dino::Rig& rig=dino::Skeleton(a.body); const V3 m=a.body==Breed::Tric?Gras[0]:a.body==Breed::Lang?Gras[1]:a.body==Breed::Baby?Gras[3]:a.body>Breed::Count?V3{0.,rig.mouth[1]*(i==Olifant?1.15:1.02),.05*b.body.high}:Gras[2]; if(a.waar==Waar::Land || i==Draak) { b.at.reach=1.; b.at.nose=.95; b.feel.chew=std::sin(clock*.9+b.luck*6.)>-.5?1.:0.; b.at.to=b.body.Out({m.x+.1*a.half*std::sin(clock*.5+b.luck*9.),m.y,m.z+.05*(1.+std::sin(clock*1.1))}); } return; }
    if(b.wait>0.) return;
    for(int n=0;n<8;n++) {
        const double w=Rand()*2.*Pi,r=b.range*std::sqrt(Rand()),x=b.hx+r*std::cos(w),y=b.hy+r*std::sin(w); if(std::hypot(x-b.x,y-b.y)<3.+a.front*b.scale || Surface(x,y)<.4 || std::abs(Surface(x,y)-b.z)>9.) continue;
        b.gx=x; b.gy=y; b.pace=a.walk*(home>b.range+12.?3.:i==Ren && Rand()<.4?3.2:1.); b.what=Doet::Loopt; b.clock=b.stuck=0.; return;
    }
    b.wait=2.;
}

// The sea animals swim their rounds, look up when he is near the water, and come to him.
void Dieren::Zee(Game& g,Dier& b,int i,double dt)
{ b.kauwt=std::max(0.,b.kauwt-dt);
    const Aard& a=Van(i); const double d=std::hypot(b.x-him.x,b.y-him.y); b.clock+=dt; b.wait-=dt; b.met=std::max(0.,b.met-dt); b.stroke=std::max(0.,b.stroke-dt);
    if(b.call<0.) { b.call=std::min(0.,b.call+dt); if(b.call==0.) { b.call=1.; Tell(Zeg::Stem,b.x,b.y,b.z,1.,i); if(i==Walvis) Tell(Zeg::Spuit,b.x+std::cos(b.yaw)*3.9,b.y+std::sin(b.yaw)*3.9,b.z+1.6,2.2,i); } } else b.call=std::max(0.,b.call-dt);
    const bool shore=him.swims || (him.foot && him.z<4.5 && him.speed<5.), wants=shore && d<(b.what==Doet::Komt?160.:i==Walvis?120.:60.);
    if(wants || b.what==Doet::Volgt) {
        // As close to him as its belly allows.
        double tx=him.x,ty=him.y; const double need=(a.hang+a.tall*.6)*b.scale+.35; 
        if(-Terrain(tx,ty)<need) { double best=1.e9; for(int n=0;n<16;n++) { const double w=n*Pi/8.; for(double r=1.5;r<26.;r+=1.5) { const double x=him.x+r*std::cos(w),y=him.y+r*std::sin(w); if(-Terrain(x,y)>need) { if(r+.05*std::hypot(x-b.x,y-b.y)<best) { best=r+.05*std::hypot(x-b.x,y-b.y); tx=x; ty=y; } break; } } } if(best>1.e8) { tx=b.hx; ty=b.hy; } }
        const double keep=him.swims?a.half*b.scale+a.front*b.scale*.5+1.2:1.6; const double far=std::hypot(tx-b.x,ty-b.y);
        if(b.met<=0. && far<30.) { b.met=25.+20.*b.luck; b.call=-.1; if(i!=Walvis && i!=Schildpad && b.speed>4. && !b.air) { b.vz=.75*a.jump; b.air=true; Tell(Zeg::Sprong,b.x,b.y,0.,.8,i); } }
        // Alongside, so that he can climb on: it turns its flank to him.
        if(far<keep+2.) { Halt(g,b,dt); const double e=Rond(std::atan2(him.y-b.y,him.x-b.x)+1.57-b.yaw),q=std::abs(e)<1.57?e:Rond(e+Pi); b.yaw=Rond(b.yaw+std::clamp(q,-.5,.5)*dt*.8); }
        else Loop(g,b,tx,ty,std::clamp(far*.5,1.2,a.run),keep,dt);
        if(b.what==Doet::Volgt && b.wait<0.) b.what=Doet::Staat; else if(b.what==Doet::Komt && b.clock>25.) b.what=Doet::Staat;
        return;
    }
    if(!b.going || b.stuck>1.2 || b.clock>60.) { b.going=false; b.stuck=0.; for(int n=0;n<8 && !b.going;n++) { const double w=Rand()*2.*Pi,r=b.range*std::sqrt(Rand()); b.gx=b.hx+r*std::cos(w); b.gy=b.hy+r*std::sin(w); b.going=-Terrain(b.gx,b.gy)>(a.hang+a.tall)*b.scale+1.; } b.clock=0.; b.pace=a.walk*(1.+1.5*Rand()); if(!b.going) { Halt(g,b,dt); return; } }
    if(Loop(g,b,b.gx,b.gy,b.pace,4.+a.front*b.scale,dt)) b.going=false;
    // Now and then one leaps, just because.
    if(!b.air && i!=Schildpad && d<220. && b.deep<.5 && Rand()<dt*(i==Walvis?.018:.05) && -Terrain(b.x,b.y)>2.+3.*a.tall*b.scale) { b.vz=a.jump*(i==Walvis?.9:.85); b.air=true; b.speed=std::max(b.speed,.5*a.run); Tell(Zeg::Sprong,b.x,b.y,0.,i==Walvis?2.2:.8,i); }
}

// ---- The egg, and the little one that comes out of it.
void Dieren::Groeit(double much)
{
    if(!uit || rust>0. || groei>=1.) return;
    const double was=groei; groei=std::min(1.,groei+much); rust=9.; Dier& b=all[size_t(Klein)]; b.joy=2.6; Tell(Zeg::Dans,b.x,b.y,b.z+.6*b.scale,was<Groot && groei>=Groot?2.:1.,Klein);
}
// Where somebody can sit on what he drives. Closed cabins: on the roof (Daken: how far behind the middle, how high; measured from the models with the
// film channel `dierdak`). Open ones: beside the dog's own place, or in it when the dog is not there. Not on anything with a propeller.
namespace {
struct Dak { const char* id; double along,up; };
constexpr Dak Daken[]={
#include "IslandDierenDak.inl"
    {"",0.,0.}
};
}
bool Dieren::Zitplaats(const Game& g,int nr,Zit& q)
{
    if(g.active==Foot) return false;          // a lift, a crane or the car train carries his car: whoever sits on it stays where it is
    const Model& m=g.Ride(g.active); const Pet::Place3* p=Pet::PlaceIn(m.id); const bool stand=p && p->how==Pet::Perch::Stand; q={};
    if(((m.kind==Kind::Plane || m.kind==Kind::Heli) && !stand) || !std::strcmp(m.id,"Duikboot")) return false;
    if(!p || p->how==Pet::Perch::Window) {
        const Dak* found=nullptr; for(const Dak& k:Daken) if(*k.id && !std::strcmp(k.id,m.id)) found=&k;
        q.up=found?found->up:p && m.length<5.2?p->z+.24:m.width>2.3?2.75:p?p->z+.75:1.45; if(!found) if(const double top=OutlineOf(m).rims[0].high; top>.6 && top<2.29) q.up=std::min(q.up,top);      // no higher than the car itself is (IslandOutline.inl, which stops counting at 2.30)
        q.along=found?found->along:-.10*m.length; const double room=std::min(1.,m.length/4.4);
        if(nr) { q.along-=.55*room; q.side=nr==1?.27:-.27; }
        return true;
    }
    q.up=p->z; q.along=p->x; q.side=p->y;
    if(m.length<3.4 || stand) { if(nr) return false; if(g.pet.met && g.pet.ride==int(g.active)) { if(!stand) return false; q.side=p->y>0.?p->y-.62:p->y+.62; } return true; }
    q.side=p->y>.2?p->y-.75:p->y+.75; q.along-=.7*nr; if(std::abs(q.side)>.42*m.width) q.side=std::copysign(.42*m.width,q.side); return true;
}
V3 Dieren::Opzit(const Pose& p,double along,double side,double up)
{
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),cp=std::cos(p.pitch),sp=std::sin(p.pitch),cb=std::cos(p.bank),sb=std::sin(p.bank),u=up*cb-side*sb,w=side*cb+up*sb,a=along*cp-u*sp,h=along*sp+u*cp;
    return {p.x+a*cy-w*sy,p.y+a*sy+w*cy,p.z+h};
}
// He gets in: it comes running, up it goes in a bow, and there it sits, leans in the bends, opens its mouth in the wind and shouts when they fly. He gets out: down it hops,
// beside him, and falls over its own feet.
// Where it is on his car at this moment: on its way up along a bow, or sitting there.
// A long way up takes longer: on a truck it is a real leap, on a kart a hop.
static double Sprongduur(const Dieren::Dier& b,const Dieren::Zit& q) { return .5+.075*std::hypot(std::hypot(q.along-b.van.x,q.side-b.van.y),q.up-b.van.z); }
void Dieren::Opgezeten(const Pose& p,Dier& b,const Zit& q)
{
    const double up=std::min(1.,b.clock/Sprongduur(b,q)),k=Zacht(up); const V3 at=Opzit(p,b.van.x+(q.along-b.van.x)*k,b.van.y+(q.side-b.van.y)*k,b.van.z+(q.up-b.van.z)*k);
    b.x=at.x; b.y=at.y; b.z=at.z+(up<1.?(.35+.45*std::max(0.,q.up-b.van.z))*std::sin(Pi*up):0.); b.gz=b.z; b.gv=0.;
}
bool Dieren::Meerijden(Game& g,Dier& b,double dt)
{
    const Pose& p=g.Player(); Zit q; const bool can=!Busy() && groei<Past && Zitplaats(g,0,q);
    if(b.what!=Doet::Mee) {
        if(!can || g.Hauled() || b.trip>0. || (b.swims && g.Ride(g.active).kind!=Kind::Boat) || std::abs(b.z-p.z)>3.5) return false;
        const Model& m=g.Ride(g.active); const double c=std::cos(p.yaw),s=std::sin(p.yaw),dx=b.x-p.x,dy=b.y-p.y,a=dx*c+dy*s,r=dy*c-dx*s,off=std::hypot(std::max(0.,std::abs(a)-m.length*.5),std::max(0.,std::abs(r)-m.width*.5));
        if(off>30.) return false;
        if(off>2.4 || std::abs(p.speed)>9.) { if(std::abs(p.speed)>1.) return false; b.stroke=0.; b.feel={}; b.at.watching=true; b.at.look={p.x,p.y,p.z+1.2}; Loop(g,b,p.x,p.y,Van(Klein).run*.8,.4,dt); if(b.stuck>1.2 && off<9.) b.stuck=0.; else return true; }
        b.what=Doet::Mee; b.nr=int(g.active); b.van={a,r,b.z-p.z}; b.clock=0.; b.stroke=0.; b.speed=b.vz=b.spin=0.; b.air=true; b.swims=false; b.going=false; b.deep=0.; Tell(Zeg::Sprong,b.x,b.y,b.z,.4,Klein); ++b.jumps;
    }
    b.scale=Ga(b.scale,Maat(groei),.5,dt); b.feel={}; b.at.reach=b.at.nose=0.; b.at.watching=true; b.clock+=dt; b.speed=0.; b.stuck=0.;
    if(b.nr>=0 && b.nr==int(g.active) && can) {
        const double up=std::min(1.,b.clock/Sprongduur(b,q)),v=std::abs(p.speed),turn=Rond(p.yaw-b.wijk)/std::max(1.e-4,dt),lat=std::clamp(p.speed*std::clamp(turn,-3.,3.),-14.,14.); b.wijk=p.yaw;
        Opgezeten(p,b,q);
        b.yaw=Rond(b.yaw+std::clamp(Rond(p.yaw+q.yaw-b.yaw)*7.,-9.,9.)*dt+(up>=1.?std::clamp(turn,-3.,3.)*dt:0.)); b.bank=Ga(b.bank,p.bank+std::clamp(lat*.026,-.32,.32),5.,dt); b.pitch=Ga(b.pitch,p.pitch,9.,dt);
        const bool was=b.air; b.air=up<1.; if(was && !b.air) { b.joy=2.2; Tell(Zeg::Land,b.x,b.y,b.z,.25,Klein); Tell(Zeg::Zacht,b.x,b.y,b.z+.4,b.scale,Klein); cheer=std::max(cheer,1.); }
        const bool fly=g.airborne && !b.air; b.feel.sit=b.air?0.:1.; b.feel.happy=v>4. || b.joy>0.?1.:.5; b.feel.open=fly?.95:v>13.?.55+.25*std::sin(b.clock*2.1):0.; b.feel.roar=fly?.6:0.; b.feel.dance=b.joy>0. && !fly && v<3.?1.:0.; b.feel.rise=fly?.8:0.;
        if(fly && b.call==0. && p.z-Surface(p.x,p.y)>1.2) { b.call=3.; ++b.voices; Tell(Zeg::Stem,b.x,b.y,b.z+.4,b.scale,Klein); } b.call=std::max(0.,b.call-dt);
        // It looks where they go, beside the road, and now and then over its shoulder: is he still there?
        const double turnt=std::fmod(b.clock+b.luck*9.,11.),way=turnt<2.?p.yaw+Pi:p.yaw+.9*std::sin(b.clock*.5)+std::clamp(turn*.6,-.8,.8); b.at.look={b.x+9.*std::cos(way),b.y+9.*std::sin(way),b.z+(turnt<2.?2.:.6)};
        if(v>4.) { b.met+=dt; if(b.met>22.) { b.met=0.; Groeit(.02); } }
        return true;
    }
    // Down again, to a free place beside him. When he was put on his feet somewhere else: beside the car, and then it comes running.
    if(b.nr>=0) {
        const bool ver=std::hypot(b.x-p.x,b.y-p.y)>13.;             // a yacht is long: from the back of it to him is still one leap
        const double px=ver?b.x:p.x,py=ver?b.y:p.y,pz=ver?g.Floor(b.x,b.y,b.z+.3):p.z;
        b.nr=-1; b.clock=0.; b.van={b.x,b.y,b.z}; b.gx=px; b.gy=py; b.leapX=pz; b.leapY=0.; for(double r:{1.4,2.,2.8,3.8}) { bool free=false; for(int n=0;n<10 && !free;n++) { const double w=p.yaw+Pi+(n&1?-1.:1.)*.63*((n+1)/2),x=px+r*std::cos(w),y=py+r*std::sin(w),f=g.Floor(x,y,pz+.8); if(std::abs(f-pz)<(ver?2.4:1.2) && !g.Obstructed(x,y,f+.1,.4,.8)) { b.gx=x; b.gy=y; free=true; } } if(free) break; }
        Tell(Zeg::Sprong,b.x,b.y,b.z,.4,Klein); b.air=true;
    }
    const double weg=std::hypot(b.gx-b.van.x,b.gy-b.van.y),u=std::min(1.,b.clock/std::clamp(weg/8.,.7,1.7)),f=std::max(g.Floor(b.gx,b.gy,b.leapX+.8),g.Water(b.gx,b.gy,0.)-.3*b.scale); b.x=b.van.x+(b.gx-b.van.x)*u; b.y=b.van.y+(b.gy-b.van.y)*u; b.z=b.van.z+(f-b.van.z)*u*u+(.9+b.leapY+.12*std::max(0.,weg-5.))*std::sin(Pi*u)*(1.-.4*u); b.gz=b.z; b.bank=Ga(b.bank,0.,6.,dt); b.pitch=Ga(b.pitch,0.,6.,dt);
    if(const double e=Rond(std::atan2(b.gy-b.van.y,b.gx-b.van.x)-b.yaw); std::hypot(b.gx-b.van.x,b.gy-b.van.y)>.3) b.yaw=Rond(b.yaw+std::clamp(e*6.,-7.,7.)*dt);
    b.at.look={p.x,p.y,p.z+1.2}; b.feel.happy=1.; b.feel.open=.4;
    if(u>=1.) { b.air=false; b.vz=b.gv=0.; b.gz=b.z=f; b.what=Doet::Volgt; b.clock=0.; b.joy=2.; b.pitch=b.bank=0.; Tell(Zeg::Land,b.x,b.y,b.z,.3,Klein); if(groei<.3 && !g.Swimming() && (++b.jumps%3)!=0) { b.trip=1.3; Tell(Zeg::Bonk,b.x,b.y,b.z+.2,.25,Klein); } }
    return true;
}
// Within what he sees, with some room beside it. Without a lens: the way he looks himself.
bool Dieren::Gezien(const Dier& b) const
{
    if(std::hypot(b.x-him.x,b.y-him.y)>120.) return false;
    double x=him.x,y=him.y,way=him.yaw; if(const V3& lens=wild->lens; wild->lensOud<=.5 && std::hypot(him.x-lens.x,him.y-lens.y)>.5) { x=lens.x; y=lens.y; way=std::atan2(him.y-y,him.x-x); }
    return std::abs(Rond(std::atan2(b.y-y,b.x-x)-way))<1.15;
}
// A hop towards him, over a car, a fence or a bench: never through a wall that is higher than the hop.
bool Dieren::Hopt(Game& g,Dier& b,double d)
{
    const double way=std::atan2(him.y-b.y,him.x-b.x),c=std::cos(way),s=std::sin(way),most=std::min(d-1.8,7.); Pose from; from.x=b.x+300.; from.y=b.y; from.z=b.z; from.yaw=way; Dier t=b; t.x+=300.;      // from elsewhere: what it leans on already counts as well
    for(double r=.4;r<=most;r+=.4) {
        const double x=b.x+r*c,y=b.y+r*s,z=g.Floor(x,y,b.z+1.2); zelf=Klein; const bool hoog=g.Hits(from,x,y,b.z+1.6,.3); zelf=-1; if(hoog || z>b.z+1.5) return false;
        for(const Kar& w:karren) { const double dx=x-w.x,dy=y-w.y; if(w.z+w.high>b.z+1.75 && w.z<b.z+2.5 && std::abs(dx*w.cs+dy*w.sn)<w.halfL+.3 && std::abs(dy*w.cs-dx*w.sn)<w.halfW+.3) return false; }      // a bus is too high
        if(r<2.4 || z<.4 || std::abs(z-b.z)>1.5 || OpKar(b,x,y,way) || Vol(g,t,x,y,way,z)) continue;
        b.what=Doet::Mee; b.nr=-1; b.clock=0.; b.van={b.x,b.y,b.z}; b.gx=x; b.gy=y; b.leapX=z; b.leapY=.9; b.speed=b.spin=b.vz=b.stuck=b.omweg=b.achter=0.; b.benen=0; b.air=true; b.swims=false; b.stroke=0.; ++b.jumps; Tell(Zeg::Sprong,b.x,b.y,b.z,.4,Klein); return true;
    }
    return false;
}
void Dieren::Kleine(Game& g,Dier& b,double dt)
{
    const Pose& p=g.fleet[Foot]; const double d=std::hypot(b.x-him.x,b.y-him.y); rust=std::max(0.,rust-dt); b.shake=std::max(0.,b.shake-dt); if(d<5.) { b.omweg=b.achter=0.; b.benen=0; }
    if(b.what==Doet::Ei) {
        // It rocks when he comes near, more and more.
        const double near=std::clamp((9.-d)/7.,0.,1.); b.shake=near>0.?std::max(b.shake,.0):0.; b.clock+=dt*(near>0.?1.:0.); if(near>0. && b.clock>2.6-1.9*near) { b.clock=0.; b.shake=.7; Tell(Zeg::Tik,b.x,b.y,b.z+.2,.4+.6*near,Klein); }
        return;
    }
    if(b.what==Doet::Hand) {
        // In his hands it gets warm; walking about with it helps, and rubbing it still more.
        const double c=std::cos(p.yaw),s=std::sin(p.yaw); b.x=p.x+c*.42; b.y=p.y+s*.42; b.z=p.z+1.02; b.yaw=p.yaw; handen+=dt; b.clock+=dt;
        warm=std::min(1.,warm+dt*.075); if(b.clock>1.7-1.2*warm) { b.clock=0.; b.shake=.7; Tell(Zeg::Tik,b.x,b.y,b.z,.7+.6*warm,Klein); }
        if(g.active!=Foot) { b.x=g.Player().x; b.y=g.Player().y; b.z=g.Player().z+1.; }
        if(warm>=1. && g.active==Foot && !g.airborne && !g.Swimming()) { b.what=Doet::Breekt; b.clock=0.; crack=0.; Tell(Zeg::Breek,b.x,b.y,b.z,1.,Klein); }
        return;
    }
    if(b.what==Doet::Breekt) {
        // The lid goes up, it looks at him, and hops out of his hands.
        b.clock+=dt; crack=std::min(1.,b.clock/1.1); const double c=std::cos(p.yaw),s=std::sin(p.yaw); b.scale=Maat(0.)*(.45+.55*Zacht(b.clock/2.6)); b.feel={}; b.feel.happy=1.; b.at.watching=true; b.at.look={p.x,p.y,p.z+1.45}; b.yaw=p.yaw+Pi;
        const double out=Zacht((b.clock-2.2)/.7),x=p.x+c*(.42+.95*out),y=p.y+s*(.42+.95*out),f=g.Floor(x,y,p.z+.6); b.x=x; b.y=y; b.z=(p.z+1.0)*(1.-out)+f*out+.35*std::sin(Pi*out);
        if(b.clock>1.1 && b.clock-dt<=1.1) { Tell(Zeg::Zacht,b.x,b.y,b.z,1.,Klein); cheer=1.6; }
        if(b.clock>3.) { uit=true; kent|=1u<<Klein; groei=0.; rust=4.; b.what=Doet::Volgt; b.clock=0.; b.joy=3.; b.gz=b.z=f; b.gv=b.vz=0.; b.air=b.swims=false; b.trip=1.1; b.body.Forget(); last=last<0?Klein:last; }
        return;
    }
    if(Meerijden(g,b,dt)) return;
    b.scale=Ga(b.scale,Maat(groei),.5,dt); b.feel={}; b.at.reach=0.; b.at.watching=true; b.at.look={him.x,him.y,him.z+1.2}; b.clock+=dt; b.stroke=std::max(0.,b.stroke-dt); b.call=b.call<0.?std::min(0.,b.call+dt):std::max(0.,b.call-dt); b.pitch=b.bank=0.;
    if(b.trip>0.) { b.trip-=dt; b.feel.sit=1.; b.feel.lie=b.trip>.5?.8:.2; Halt(g,b,dt); if(b.trip<=0.) { b.shake=.5; Tell(Zeg::Zacht,b.x,b.y,b.z,b.scale,Klein); } return; }
    if(b.stroke>0.) { Halt(g,b,dt); b.feel.stroke=1.; b.feel.happy=1.; b.feel.dance=b.stroke<1.2?1.:0.; return; }
    if(Ruikt(g,b,Klein,dt)) return;
    if(nightly>.6 && him.speed<.4 && him.quiet>6.) { Halt(g,b,dt); b.feel.lie=1.; b.feel.sleep=1.; return; }
    const bool foot=him.foot || him.swims; const double small=std::clamp(1.-groei*1.4,0.,1.);
    // He drives off without it: it runs along as long as it can, and is home before him. Later it comes to him again.
    if(!foot || him.flies || d>90.) {
        b.going=false; if(d<45. && !him.flies && him.speed>1.) { Loop(g,b,him.x,him.y,Van(Klein).fast,4.,dt); return; }
        Halt(g,b,dt); if(d>70. && foot && him.quiet>2.5 && !him.swims && him.z<900.) { Haal(g,Klein); if(b.what!=Doet::Komt) him.quiet=-6.; else { b.what=Doet::Volgt; b.clock=0.; } }
        return;
    }
    // With the dog: they chase each other round him.
    const bool dog=g.pet.met && std::hypot(g.pet.x-b.x,g.pet.y-b.y)<18. && std::sin(clock*.13+1.)>.1 && him.speed<1.5;
    const double keep=1.5+.55*b.scale; double x=him.x-std::cos(him.yaw)*keep,y=him.y-std::sin(him.yaw)*keep,pace=std::clamp((d-keep)*1.6,.9,Van(Klein).fast*std::sqrt(b.scale/1.2));
    if(dog) { const double w=clock*1.15; x=him.x+(3.4+.6*b.scale)*std::cos(w); y=him.y+(3.4+.6*b.scale)*std::sin(w); pace=3.4*std::sqrt(b.scale); b.feel.happy=1.; b.met+=dt; if(b.met>9.) { b.met=0.; Groeit(.03); } }
    else if(d<keep+(std::abs(b.speed)<.05?1.2:.25) && him.speed<.7) { Halt(g,b,dt); b.feel.happy=std::sin(clock*.7)>.1?1.:0.; if(b.call==0. && Rand()<dt*.16) { b.call=2.; b.feel.open=1.; Tell(Zeg::Zacht,b.x,b.y,b.z+.4,b.scale,Klein); } return; }
    else if(him.speed>4.) { b.met+=dt; if(b.met>14.) { b.met=0.; Groeit(.03); } }
    if(b.swims) pace=std::min(pace,4.);
    if(d>5. && !b.swims && !b.air && Omweg(g,b,d,dt)) return;
    Loop(g,b,x,y,pace,.5,dt);
    // It falls over its own feet when it goes too fast. Later no more.
    if(b.speed>3.2 && !b.air && !b.swims && small>.05 && Rand()<dt*.16*small) { b.trip=1.5; b.speed*=.5; Tell(Zeg::Bonk,b.x,b.y,b.z+.2,.25,Klein); }
    // Held up, and no way round: over it. Put somewhere else only when he looks the other way, or when nothing else has helped for a long time.
    if(d<5.) b.opzij=0.;
    if(b.stuck>1.5 && d>5.) {
        b.stuck=.7; b.opzij+=.8; if(!b.swims && !b.air && Hopt(g,b,d)) return;
        if(!Gezien(b) || b.opzij>8.) { b.opzij=0.; b.stuck=0.; b.x+=(him.x-b.x)*.35; b.y+=(him.y-b.y)*.35; b.z=Hoog(g,b,b.x,b.y,him.z+.6); b.gz=b.z; b.body.Forget(); }
    }
}

double Dieren::Rijk() const { if(mount<0) return 3.2; const Aard& a=Van(mount); return std::clamp(.5*(a.front-a.rear)*Onder().scale+1.6,3.2,9.); }
double Dieren::Boven(double z) const { if(!Busy()) return 1.e9; const double low=Onder().z,high=Sits().z+1.; return z<low?low-z:z>high?z-high:0.; }
// An arrow on the road, or a ring in the sky: off it goes, whoops, faster than it can by itself.
bool Dieren::Vaart(double yaw,bool pijl)
{
    if(stap!=Stap::Rijdt || mount<0) return false;
    Dier& b=all[size_t(mount)]; if((pijl && (b.air || b.swims)) || pad.gaat) return false;             // strolling by itself, with him looking about, it walks over an arrow and under a ring at its own pace
    if(pijl && std::cos(b.yaw-yaw)>.3) b.yaw=Rond(b.yaw+Rond(yaw-b.yaw)*.25);
    vaart=pijl?1.5:1.1; ++vaarten; b.joy=std::max(b.joy,1.1); cheer=std::max(cheer,1.6); if(b.call<=0. && (vaarten&1)) { b.call=.9; ++b.voices; const V3 q=b.body.Mouth(); Tell(Zeg::Stem,q.x,q.y,q.z,b.scale,mount); } return true;
}
bool Dieren::Duwt(Duw& q) const
{
    if(mount<0 || (stap!=Stap::Rijst && stap!=Stap::Rijdt)) return false;
    const Dier& b=all[size_t(mount)]; const Aard& a=Van(mount); const double k=b.scale,c=std::cos(b.yaw),s=std::sin(b.yaw),mid=(a.front+a.rear)*.5*k;
    q={b.x+c*mid,b.y+s*mid,b.z,b.yaw,std::max(.3,(a.front-a.rear)*.46*k),std::max(.18,a.half*.85*k),std::max(.25,a.tall*.42*k),b.speed*c,b.speed*s}; return true;
}

void Dieren::Opweg(const Game& g,std::vector<Pose>& to) const
{
    for(int i=0;i<Count;i++) {
        const Dier& b=all[size_t(i)]; if((!Er(i) && i!=mount) || Van(i).waar==Waar::Zee || b.air || b.swims || std::hypot(b.x-him.x,b.y-him.y)>160. || std::abs(Surface(b.x,b.y)-b.z)>1.5) continue;
        if(i==mount || b.what==Doet::Volgt || b.what==Doet::Komt || b.what==Doet::Loopt) { Pose q; q.x=b.x; q.y=b.y; q.z=b.z; q.yaw=b.yaw; to.push_back(q); }
    }
    wild->Opweg(g,to);
}

// ---- Water out of her trunk. When something burns she takes aim by herself, and it is out in one breath; when she only walks along with him she does it without being asked.
void Dieren::Sproeit(Game& g,Dier& b,double dt)
{
    const int who=int(b.soort); const bool rijdt=who==mount; int fire=-1; double near=19.;
    for(int i=0;i<int(g.fires.size());i++) {
        const Blaze& f=g.fires[size_t(i)]; const double d=std::hypot(f.x-b.x,f.y-b.y); if(f.heat<=0. || d>near || d<1. || std::abs(f.z-b.z)>9. || (rijdt && std::abs(Rond(std::atan2(f.y-b.y,f.x-b.x)-b.yaw))>1.5)) continue;
        near=d; fire=i;
    }
    if(!rijdt && fire>=0) if(const double e=Rond(std::atan2(g.fires[size_t(fire)].y-b.y,g.fires[size_t(fire)].x-b.x)-b.yaw);std::abs(e)>.7) { const double yaw=Rond(b.yaw+std::clamp(e*2.,-1.4,1.4)*dt); if(!Vol(g,b,b.x,b.y,yaw,b.z)) { b.yaw=yaw; b.speed=std::max(b.speed,.5); } if(std::abs(e)>1.4) { b.straal=std::min(b.straal,-.3); return; } }      // by herself she turns to it first
    if(!rijdt && b.douche<=0.) { if(fire<0) { b.straal=0.; return; } if(b.straal>=0.) b.straal=-1.2; b.straal=std::min(0.,b.straal+dt); if(b.straal<0.) return; b.douche=1.7; b.joy=2.; }
    if(b.douche<=0.) { b.mik=b.straal=0.; return; }
    if(!rijdt) { b.feel.hoist=1.; b.feel.happy=1.; }
    b.mik=Ga(b.mik,fire>=0?std::clamp(Rond(std::atan2(g.fires[size_t(fire)].y-b.y,g.fires[size_t(fire)].x-b.x)-b.yaw),-1.6,1.6):0.,9.,dt); b.straal=fire>=0?near:0.;
    b.douche-=dt; if(int((b.douche+dt)*14.)!=int(b.douche*14.) && b.douche<1.35 && b.douche>.1) { const V3 q=b.body.Mouth(); Tell(Zeg::Douche,q.x,q.y,q.z,1.,who); }
    if(fire<0 || b.douche>1.2 || b.douche<.1) return;
    Blaze& f=g.fires[size_t(fire)]; f.heat-=dt*1.02; if(f.heat>0.) return;
    const bool called=fire==g.callFire; f.heat=called?-1.e9:-45.; ++geblust; b.joy=3.; b.straal=0.; cheer=std::max(cheer,2.); if(!called) { g.toast=Toast::Fire; g.toastValue=0; g.toastTime=3.4; g.sound=Cue::Cheer; }      // the same as the fire engine
}

// ---- Lamps, signs, fences and young trees bend out of their way, and spring back when they are past.
void Dieren::Buigt(Game& g,double dt)
{
    Crash& C=g.crash; constexpr double Under=5000.;
    const Dier* groot[Count+12]; int many=0;
    for(int i=0;i<Count;i++) if((Er(i) || i==mount) && Van(i).waar!=Waar::Zee && (i==mount || all[size_t(i)].what==Doet::Komt || all[size_t(i)].what==Doet::Volgt || all[size_t(i)].what==Doet::Loopt)) groot[many++]=&all[size_t(i)];
    for(const Wild::Ander& q:wild->anderen) if(many<Count+12 && !Zeedier(q.dier)) groot[many++]=&q.dier;
    for(int n=0;n<many;n++) {
        const Dier& b=*groot[n]; const int i=int(b.soort); const Aard& a=Van(i); if(std::hypot(b.x-him.x,b.y-him.y)>90. || a.half*b.scale<.3) continue;
        const double long1=(a.front-a.rear)*.5*b.scale+3.;
        C.Posts(b.x,b.y,long1,[&](int id,const Frail& f) {
            if(f.down || f.kind==Brittle::Oak || f.kind==Brittle::Chimney || f.kind==Brittle::Scrapped || f.kind==Brittle::Glass || b.z>f.z+f.high || b.z+a.tall*b.scale<f.z) return;
            const double ahead=(f.x-b.x)*std::cos(b.yaw)+(f.y-b.y)*std::sin(b.yaw),room=.35+std::min(.9,std::abs(b.speed)*.10)*(ahead*b.speed>0.?1.:0.);
            const double thick=std::max(f.wide,std::min(.6,std::max(f.halfX,f.halfY))); if(Gap(b,f.x,f.y)>room+thick) return;
            if(b.what!=Doet::Draagt && f.high>1.2 && b.speed<1.) return;
            Frail& q=C.frails[size_t(id)]; q.down=true; q.still=false; q.tilt=0.; q.q={}; q.dx=q.dy=q.dz=0.; q.body=-1;
            const double away=(f.x-b.x)*-std::sin(b.yaw)+(f.y-b.y)*std::cos(b.yaw); Knik t; t.id=id; t.dir=b.yaw+(away<0.?-1.:1.)*(std::abs(away)>.6*a.half*b.scale?1.15:.45); if(b.speed<0.) t.dir+=Pi; t.rate=1.+.25*std::abs(b.speed); q.dir=t.dir;
            if(q.wall>=0 && q.wall<int(g.walls.size()) && g.walls[size_t(q.wall)].top>-Under*.5) g.walls[size_t(q.wall)].top-=Under;
            knikken.push_back(t); nieuw[size_t(geknikt&15)]=id; ++geknikt; Tell(Zeg::Boing,f.x,f.y,f.z+.5*f.high,std::clamp(f.high*.2,.3,1.4),i);
        });
    }
    for(size_t n=0;n<knikken.size();) {
        Knik& q=knikken[n]; if(q.id<0 || q.id>=int(C.frails.size())) { q=knikken.back(); knikken.pop_back(); continue; }
        Frail& f=C.frails[size_t(q.id)]; double press=0.;
        if(f.body>=0) { q=knikken.back(); knikken.pop_back(); continue; }                 // something else knocked it over meanwhile
        for(int m=0;m<many;m++) { const Dier& b=*groot[m]; if(b.z>f.z+f.high) continue; const double gap=Gap(b,f.x,f.y)-std::max(f.wide,.1); press=std::max(press,std::clamp((.75-gap)/1.1,0.,1.)); }
        // How far it is pushed over; and when it is let go it swings to and fro.
        const double most=f.high>2.4?1.12:1.25,goal=press*most; q.held=press>.02;
        q.rate+=((goal-q.tilt)*(q.held?120.:46.)-q.rate*(q.held?17.:2.7))*dt; q.tilt+=q.rate*dt; q.tilt=std::clamp(q.tilt,-.9,1.4);
        if(!q.held && std::abs(q.tilt)<.012 && std::abs(q.rate)<.06) {
            f.down=f.still=false; f.dx=f.dy=f.dz=f.tilt=f.rest=0.; f.q={}; if(f.wall>=0 && f.wall<int(g.walls.size()) && g.walls[size_t(f.wall)].top<-Under*.5) g.walls[size_t(f.wall)].top+=Under;
            q=knikken.back(); knikken.pop_back(); continue;
        }
        const double c=std::cos(q.dir),s=std::sin(q.dir),h=f.high*.5; f.tilt=std::abs(q.tilt); f.q=body::Turned({-s,c,0.},q.tilt); f.dx=c*std::sin(q.tilt)*h; f.dy=s*std::sin(q.tilt)*h; f.dz=(std::cos(q.tilt)-1.)*h;
        ++n;
    }
}

void Dieren::Step(Game& g,const Control& c,double dt)
{
    const Pose& me=g.Player();
    if(!awake) Settle(g);
    clock+=dt; cheer=std::max(0.,cheer-dt); nightly=g.weather.Night();
    him.x=me.x; him.y=me.y; him.z=me.z; him.yaw=me.yaw; him.foot=g.active==Foot && !g.Hauled() && !g.Swimming(); him.swims=g.active==Foot && g.Swimming() && !Busy(); him.speed=Busy()?Pace():std::abs(me.speed);
    him.flies=(g.active!=Foot && g.airborne && g.Aloft()) || (g.active==Foot && !Busy() && g.airborne && (g.chute || g.skydive)); him.quiet=him.speed<.8?him.quiet+dt:std::min(0.,him.quiet);
    petting=him.speed>.6?0.:std::max(0.,petting-dt);
    if((karClock-=dt)<=0.) { karClock=.05; karren.clear(); bool telt=Busy() || std::hypot(all[size_t(Klein)].x-him.x,all[size_t(Klein)].y-him.y)<60.; for(int i=0;i<Vast && !telt;i++) { const Dier& q=all[size_t(i)]; telt=Er(i) && Van(i).waar==Waar::Land && (q.what==Doet::Komt || q.what==Doet::Volgt) && std::hypot(q.x-him.x,q.y-him.y)<45.; }          // whoever comes to him goes round them too
        if(telt) sight::Crates(g,him.x,him.y,24.,[&](const sight::Crate& k) { karren.push_back({k.x,k.y,k.z,k.cs,k.sn,k.halfL,k.halfW,k.high}); }); }
    if(stap==Stap::Mee) Achterop(g,c,dt);
    else if(Busy()) {
        Dier& b=Me(); const Aard& a=Van(mount); b.joy=std::max(0.,b.joy-dt); b.shake=std::max(0.,b.shake-dt); b.call=std::max(0.,b.call-dt); b.clock+=dt;
        if(stap==Stap::Rijst || stap==Stap::Rijdt) {
            since+=dt; if(stap==Stap::Rijst && since>RijstLang) { stap=Stap::Rijdt; since=0.; }
            b.feel={}; b.at.reach=0.; b.at.nose=0.; b.at.watching=false;
            if(vaart>0.) { vaart-=dt; const double most=a.fast*1.4*(mount==Klein?std::sqrt(b.scale/2.):1.); if(b.speed>-.5 && b.speed<most) b.speed=std::min(most,b.speed+34.*dt); }
            if(a.waar==Waar::Zee) { Control now=c; if(b.fontein>0.) { now.jump=false; now.up=0.; now.go*=.5; now.boost=false; } Zwemt(g,now,b,dt); if(b.fontein>0.) Spuit(b,dt); } else if(a.waar==Waar::Lucht) Zweef(g,c,b,dt); else { Control now=c; if(!Dwaalt(g,now,b,dt) && mount==Lama) Gril(g,now,b,dt); Draaf(g,now,b,dt); }
            if(c.horn && b.call<=0.) { Stem(g,b); if(mount==Leeuw) wild->Hoort(b.x,b.y); if(mount==Draak) b.vuur=1.5; }
            if(mount==Lang && c.jump && stap==Stap::Rijdt) Use(g);                     // no jumping with a neck like that: down the slide
            b.feel.lie=stap==Stap::Rijst && since<.12?1.:0.; b.feel.open=b.call>.35?.9:0.; b.feel.roar=b.call>.35?.6:0.; b.feel.happy=b.joy>0. || std::abs(b.speed)<.3?.8:0.; b.feel.dance=b.joy>1.2 && b.voices%3==0 && std::abs(b.speed)<.5?1.:0.; b.feel.hiccup=b.shake>0.?.5+.5*std::sin(clock*31.):0.;
            // Up on its hind legs, on its belly, its trunk in the air, its ears back when it goes fast.
            b.feel.rise=b.steigert>.35?1.:0.; b.feel.belly=b.buik>0.?1.:0.; b.feel.hoist=b.douche>0. || (Slurf(mount) && b.call>.2)?1.:0.; b.feel.ears=b.steigert>0. || std::abs(b.speed)>.8*a.run?.8:b.joy>0.?-.8:0.;
            if(b.gril==1) { b.at.watching=true; b.at.look={him.x-6.*std::cos(b.yaw),him.y-6.*std::sin(b.yaw)+1.,him.z+.8}; b.feel.ears=.9; b.feel.chew=1.; } else if(b.gril==4) { b.feel.sit=1.; b.feel.chew=1.; } else if(b.gril) b.feel.happy=1.;
            if(Slurf(mount)) Sproeit(g,b,dt);
            if(b.vuur>0.) { b.vuur-=dt; b.feel.open=1.; b.feel.roar=.8; if(int((b.vuur+dt)*22.)!=int(b.vuur*22.) && b.vuur<1.3) { const V3 q=b.body.Mouth(); Tell(Zeg::Vuur,q.x,q.y,q.z,b.voices%3==0?3.:b.voices%3==1?1.:2.,mount); } }
            if(mount==Klein && std::abs(b.speed)>5.) { b.met+=dt; if(b.met>10.) { b.met=0.; Groeit(.03); } }
            if(mount==Klein) { b.scale=Ga(b.scale,Maat(groei),.5,dt); rust=std::max(0.,rust-dt); }
        } else Klim(g,c,dt);
        if(mount==Lang || stap==Stap::Glijdt) { Dier& t=all[size_t(Lang)]; Nek(g,c,t,dt); }
    }
    Voert(g,dt);
    for(int i=0;i<Count;i++) {
        if(!Er(i) || i==mount) continue;
        Dier& b=all[size_t(i)]; const double d=std::hypot(b.x-him.x,b.y-him.y); b.joy=std::max(0.,b.joy-dt); if(i!=Klein) b.shake=std::max(0.,b.shake-dt);
        if(d>260. && !(i==Klein && (b.what==Doet::Hand || b.what==Doet::Mee))) {
            // Nobody sees it: it is at home, and that is the meadow when it knows him.
            const double home=std::hypot(b.x-b.hx,b.y-b.hy); if((home>b.range+10. || b.what==Doet::Volgt || b.what==Doet::Komt) && b.what!=Doet::Ei) { Thuis(g,b,i,false); if(std::hypot(b.hx-him.x,b.hy-him.y)>150.) { if(i==Klein) { b.x=b.hx; b.y=b.hy; b.what=Doet::Volgt; } else Thuis(g,b,i,true); } }
            if(i==Klein && uit) Kleine(g,b,dt);
            continue;
        }
        if(i==Klein) Kleine(g,b,dt); else if(Van(i).waar==Waar::Zee) Zee(g,b,i,dt); else Leeft(g,b,i,dt);
        if(i==Olifant && (b.what==Doet::Volgt || b.what==Doet::Komt || b.douche>0.)) Sproeit(g,b,dt);
        if(i==Lang) {
            // Her head: at rest up in the air, down to him when he comes to her.
            const bool low=him.foot && Gap(b,him.x,him.y)<9. && nightly<.6; const double c0=std::cos(b.yaw),s0=std::sin(b.yaw),dx=him.x-b.x,dy=him.y-b.y; const double f=(dx*c0+dy*s0)/b.scale,l=(dx*s0-dy*c0)/b.scale;
            V3 want{.5*std::sin(clock*.21),-7.9,11.6+.3*std::sin(clock*.17)}; const bool can=low && f>-2.; if(can) { const double r=std::max(.1,std::hypot(f-3.,l)),k=std::min(1.,(r-1.3)/r); want={l*k,-std::clamp(3.+(f-3.)*k,2.4,9.5),1.5+(him.z-b.z)/b.scale}; }
            if(can && geurt>0. && b.zat<=0.) want=b.body.In(geur);                      // straight to the apple
            const double w=can?1.7:1.1; const auto swing=[&](double& at,double& vel,double goal) { vel+=(w*w*(goal-at)-2.*w*vel)*dt; at+=vel*dt; }; swing(b.top.x,b.topV.x,want.x); swing(b.top.y,b.topV.y,want.y); swing(b.top.z,b.topV.z,want.z);
        }
    }
    if(wild->komen && (wild->komT-=dt)<=0.) { wild->komT=.32+.2*Rand(); int who=-1; double near=1.e9; for(int i=0;i<Vast;i++) if(wild->komen>>i&1u) { const double q=std::hypot(all[size_t(i)].x-him.x,all[size_t(i)].y-him.y); if(q<near) { near=q; who=i; } } wild->komen&=~(1u<<who); if(!Busy()) Haal(g,who); }      // here they all come, the nearest first
    Buigt(g,dt);
    if(mount<0 && wild->leen>=0) wild->Terug(g,*this);
    wild->Stoet(*this,dt);
    wild->Step(g,*this,dt);
    if(Busy()) Draag(g);
}

// Once for every picture: where they are goes to the bones, and what is solid is measured again.
// ---- The line from the lens to him (IslandDieren.h).
void Dieren::Kijkt(double x,double y,double z) { wild->lens={x,y,z}; wild->lensOud=0.; }
double Dieren::Lijn(double x,double y,double z,V3& op,V3& langs,double& deel) const
{
    const V3& lens=wild->lens;
    const V3 b{him.x-lens.x,him.y-lens.y,him.z+.8-lens.z}; const double len=std::sqrt(b.x*b.x+b.y*b.y+b.z*b.z); langs=len>1.e-6?V3{b.x/len,b.y/len,b.z/len}:V3{0.,0.,0.};
    const double t=std::clamp((x-lens.x)*langs.x+(y-lens.y)*langs.y+(z-lens.z)*langs.z,0.,len); deel=len>1.e-6?t/len:0.; op={lens.x+langs.x*t,lens.y+langs.y*t,lens.z+langs.z*t};
    return std::sqrt((x-op.x)*(x-op.x)+(y-op.y)*(y-op.y)+(z-op.z)*(z-op.z));
}
double Dieren::Lijn(double x,double y,double z) const { V3 op,langs; double t=0.; return wild->lensOud>.5?1.e9:Lijn(x,y,z,op,langs,t); }
void Dieren::Ruimt(double& x,double& y,double& z,double r) const
{
    if(wild->lensOud>.5 || r<=.01) return;
    V3 op,a; double t=0.; const double d=Lijn(x,y,z,op,a,t),ver=1.3*r; if(d>=ver) return;
    // From the edge inwards everything is squeezed into the rim; whoever comes right at the line goes over it.
    const V3 n=d>1.e-9?V3{(x-op.x)/d,(y-op.y)/d,(z-op.z)/d}:V3{0.,0.,0.}; const double wil=r+(ver-r)*d/ver,weg=wil-d,zij=std::min(1.,d/(.5*r));
    V3 v{d*n.x+weg*n.x*zij,d*n.y+weg*n.y*zij,d*n.z+weg*(.6+.4*(1.-zij))};
    const double gaatmee=v.x*a.x+v.y*a.y+v.z*a.z; if((t>0. && t<1.) || (t>=1. && gaatmee<0.) || (t<=0. && gaatmee>0.)) v={v.x-gaatmee*a.x,v.y-gaatmee*a.y,v.z-gaatmee*a.z};
    double l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); if(l<1.e-6) { const double q=std::hypot(a.x,a.y); v=q>1.e-3?V3{-a.y/q,a.x/q,0.}:V3{1.,0.,0.}; l=1.; }
    x=op.x+v.x*wil/l; y=op.y+v.y*wil/l; z=op.z+v.z*wil/l;
}

void Dieren::Show(Game& g,double dt)
{
    wild->lensOud+=dt;
    if(!awake) return;
    if(mount<0 && wild->leen>=0) wild->Terug(g,*this);
    blobs.clear(); beatAt++;
    for(int i=0;i<Count;i++) {
        if(!Er(i) && i!=mount) continue;
        Dier& b=all[size_t(i)]; const Aard& a=Van(i); if(b.what==Doet::Ei || b.what==Doet::Hand) continue;
        // The car has moved on since this was worked out: what sits on it goes along in the same picture.
        if(Zit q; b.what==Doet::Mee && b.nr>=0 && b.nr==int(g.active) && Zitplaats(g,0,q)) Opgezeten(g.Player(),b,q);
        const double d=std::hypot(b.x-him.x,b.y-him.y),k=b.scale; b.lag+=dt; if(d>420.) { b.lag=0.; continue; }
        if(d>160. && i!=mount && ((beatAt+i)&1)) continue;
        if(a.body!=Breed::Count) {
            dino::Place p=b.at; p.x=b.x; p.y=b.y; p.z=b.z-a.low*k; p.yaw=b.yaw; p.scale=k; p.speed=b.speed; p.pitch=b.pitch; p.bank=b.bank; p.flying=(b.air && !(i==Rendier && wild->zweef>0.)) || (b.swims && a.waar==Waar::Land);
            dino::Feel feel=b.feel;
            if(a.waar==Waar::Lucht) { p.flying=true; feel.flap=b.air?b.flap:0.; feel.fold=b.air?0.:.82; }
            if(i!=mount && b.air && a.waar==Waar::Lucht) Ruimt(p.x,p.y,p.z,(Vrijuit+a.half*k)*(him.flies?1.:std::clamp((b.z-him.z)/3.,0.,1.)));       // it comes down round him, not past the lens
            if(i==Draak) { p.flying=b.air; feel.fold=b.air || feel.rise>0.?0.:b.joy>0. || feel.happy>.95?.35:1.; if(feel.rise>0.) feel.flap=.5; }
            if(i==Lang) { const bool eats=b.what==Doet::Eet && b.at.reach>0.; const bool sleeps=b.what==Doet::Slaapt; if(!eats && !sleeps) { p.reach=1.; p.nose=.06; p.to=b.body.Out(b.top); p.watching=false; } }
            if(b.air && a.waar==Waar::Land) p.speed=.35*b.speed;
            if(b.swims && a.waar==Waar::Land) p.speed=std::max(1.4*std::sqrt(k),.55*b.speed);                         // it paddles
            const int falls=b.body.falls; const double level=b.z;
            b.body.Step(p,feel,b.lag,[&](double x,double y) {
                if(b.swims || b.what==Doet::Mee) return level;
                double f=g.Floor(x,y,level+.9*k*b.body.high); if(f>level+1.6*k*b.body.high) f=level;
                if(i==Lang) for(const Kar& w:karren) { const double dx=x-w.x,dy=y-w.y; if(std::abs(dx*w.cs+dy*w.sn)<w.halfL+.2 && std::abs(dy*w.cs-dx*w.sn)<w.halfW+.2) f=std::max(f,w.z+w.high); }
                return f; });
            if(!b.air && !b.swims && d<130. && a.waar==Waar::Land && k*b.body.high>.8) for(int f=std::max(falls,b.body.falls-2);f<b.body.falls;f++) { const V3 q=b.body.fallAt[f&3]; Tell(Zeg::Stap,q.x,q.y,q.z,b.body.fallHard[f&3]*b.body.high*k*.29,i); }
        }
        b.lag=0.;
        if(d>140. || a.half*k<.12) continue;
        const double c=std::cos(b.yaw),s=std::sin(b.yaw); const auto disc=[&](double ahead,double r,double high) { blobs.push_back({b.x+c*ahead*k,b.y+s*ahead*k,r*k,b.z-1.,b.z+high*k,i}); };
        if(i==Lang) { for(int f=0;f<b.body.feet;f++) if(b.body.planted[f]) blobs.push_back({b.body.foot[f].x,b.body.foot[f].y,.55*k,b.z-1.,b.z+3.*k,i}); }
        else if(i==Drie) { disc(1.9,.50,2.2); disc(.8,.86,2.5); disc(-.7,.86,2.5); disc(-2.1,.36,2.); }
        else if(i==Walvis) for(double u:{4.6,2.4,0.,-2.4,-4.4}) disc(u,u>4. || u<-4.?.9:1.45,1.4);
        else if(i!=Klein || k>1.6) { disc(a.front*.45,a.half,a.tall*.8); disc(a.rear*.45,a.half,a.tall*.8); }
    }
    wild->Show(g,*this,dt);
    int n=0; for(const Wild::Ander& q:wild->anderen) { const Dier& b=q.dier; const Aard& a=Van(int(b.soort)); ++n; if(q.klein && b.scale<1.6) continue; const double c=std::cos(b.yaw),s=std::sin(b.yaw),k=b.scale; for(double u:{a.front*.45,a.rear*.45}) blobs.push_back({b.x+c*u*k,b.y+s*u*k,a.half*k,b.z-1.,b.z+.8*a.tall*k,100+n}); }
    if(Busy()) Draag(g);
    Framed(g);
}

// While he strokes one or the egg opens, that belongs in the picture with him. Only while he stands still.
void Dieren::Framed(Game& g) const
{
    if(Busy() || !him.foot || him.speed>.8 || g.framing.share>0. || g.framing.hold) return;
    int who=-1; const Dier& e=all[size_t(Klein)]; if(e.what==Doet::Breekt) who=Klein; else if(petting>0. && pats>=0) who=pats; if(who<0) return;
    const V3 b=who>=Wilde?Geaaid():V3{all[size_t(who)].x,all[size_t(who)].y,all[size_t(who)].z}; const double dx=b.x-him.x,dy=b.y-him.y,d=std::hypot(dx,dy); if(d>12. || d<.1) return;
    Framing& f=g.framing; f.x=b.x; f.y=b.y; f.z=std::max(b.z+.35*(who>=Wilde?.5:all[size_t(who)].scale),him.z+.5); f.share=.55; f.range=-.9; f.pitch=.03;
}

dino::V3 Dieren::Geaaid(double* high) const
{
    if(pats>=Wilde) { const Wild::Wezen& w=wild->alle[size_t(std::min(pats-Wilde,Wild::Meest-1))]; if(high) *high=w.scale*w.body.high; return {w.x,w.y,w.z}; }
    const int i=std::clamp(pats,0,Count-1); const Dier& b=all[size_t(i)]; if(high) *high=Van(i).tall*b.scale; return {b.x,b.y,b.z};
}

bool Dieren::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    for(const Blob& b:blobs) {
        if(b.who==zelf || (Busy() && (b.who==mount || (stap==Stap::Mee && b.who>=100)))) continue;
        const double r=b.r+radius,dx=x-b.x,dy=y-b.y;
        if(std::abs(dx)>r || std::abs(dy)>r || z>b.high || z+tall<b.low || dx*dx+dy*dy>=r*r) continue;
        if(from) { const double was=std::hypot(from->x-b.x,from->y-b.y); if(was<r && std::hypot(dx,dy)>=was-1.e-9) continue; }
        return true;
    }
    return false;
}

// ---- Behind a friend: the animal is his friend's, he only holds on. E lets him off beside it.
const Dieren::Dier& Dieren::Me() const
{
    if(stap==Stap::Mee) { if(const Wild::Ander* a=wild->Van(mee,false)) return a->dier; }
    return all[size_t(mount<0?0:mount)];
}
int Dieren::Wat() const { if(stap==Stap::Mee) { const Wild::Ander* a=wild->Van(mee,false); return a?int(a->dier.soort):-1; } return mount; }
void Dieren::Achterop(Game& g,const Control& c,double dt)
{
    since+=dt; if(!wild->Van(mee,false)) { Off(); Pose& p=g.fleet[Foot]; p.z=std::max(p.z,g.Floor(p.x,p.y,p.z+.5)); g.airborne=true; return; }
    const Dier& b=Me(); if((std::abs(b.speed)>8. || b.air) && cheer<=0. && Rand()<dt*.25) cheer=1.4;
    if(c.horn) cheer=1.4;
}

// ---- Where he sits.
Dieren::Seat Dieren::Op(int soort,const dino::Body* body,double x,double y,double z,double yaw,double pitch,double lean,double k,bool second)
{
    const Aard& a=Van(soort); const V3 q=second?a.seat2:a.seat;
    if(a.body!=Breed::Count && body) {
        const double c=std::cos(body->Where().yaw),s=std::sin(body->Where().yaw);
        const int bone=std::max(0,body->Find(second?a.bone2:a.bone)); const dino::M3 m=body->Turn(bone);
        const auto way=[&](V3 v) { const V3 d{m.m[0][0]*v.x+m.m[0][1]*v.y+m.m[0][2]*v.z,m.m[1][0]*v.x+m.m[1][1]*v.y+m.m[1][2]*v.z,m.m[2][0]*v.x+m.m[2][1]*v.y+m.m[2][2]*v.z}; return V3{-d.y*c+d.x*s,-d.y*s-d.x*c,d.z}; };
        const V3 p=body->World(bone,q),f=way({0.,-1.,0.}),u=way({0.,0.,1.}); return {p.x,p.y,p.z,f.x,f.y,f.z,u.x,u.y,u.z};
    }
    // A sea animal is stiff here: its place, its yaw, how steep it goes and how it leans.
    const double cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),cb=std::cos(lean),sb=std::sin(lean);
    const V3 f{cy*cp,sy*cp,sp},u0{-cy*sp,-sy*sp,cp},r{-sy,cy,0.}; const V3 u{u0.x*cb+r.x*sb,u0.y*cb+r.y*sb,u0.z*cb+r.z*sb};
    return {x+(f.x*-q.y+u.x*q.z)*k,y+(f.y*-q.y+u.y*q.z)*k,z+(f.z*-q.y+u.z*q.z)*k,f.x,f.y,f.z,u.x,u.y,u.z};
}
Dieren::Seat Dieren::Sits(int i,bool second) const
{
    const Dier& b=all[size_t(std::clamp(i,0,Count-1))]; const double lean=b.bank*.8+(b.roll>0.?2.*Pi*(1.-b.roll):0.);
    return Op(i,&b.body,b.x,b.y,b.z,b.yaw,b.pitch,lean,b.scale,second);
}
Dieren::Seat Dieren::Sits() const
{
    if(!Busy()) return {};
    const Dier& b=Me(); Seat on=stap==Stap::Mee?Op(int(b.soort),&b.body,b.x,b.y,b.z,b.yaw,b.pitch,b.bank*.8,b.scale,true):Sits(mount,false);
    if(b.fontein>0.) Opgetild(on,b,stap==Stap::Mee);
    const auto mix=[&](double t,double x0,double y0,double z0,double yaw0,double x1,double y1,double z1,double yaw1,double high) {
        const double e=Zacht(t),yaw=yaw0+Rond(yaw1-yaw0)*e; Seat s; s.x=x0+(x1-x0)*e; s.y=y0+(y1-y0)*e; s.z=z0+(z1-z0)*e+high*std::sin(Pi*std::clamp(t,0.,1.)); s.fx=std::cos(yaw); s.fy=std::sin(yaw); return s; };
    if(stap==Stap::Aai) { Seat s; s.x=fromX; s.y=fromY; s.z=fromZ+.85; s.fx=std::cos(fromYaw); s.fy=std::sin(fromYaw); return s; }
    if(Vangt()) return mix((since/took-.72)/.28,fromX,fromY,fromZ+.85,fromYaw,on.x,on.y,on.z,std::atan2(on.fy,on.fx),0.);
    if(stap==Stap::Sprong && Slurf(mount)) {                     // on the end of her trunk
        const double t=since/took,a=Zacht((t-.10)/.24),e=Zacht((t-.76)/.24); const V3 m=b.vast?b.punt:b.body.Mouth(); const double hx=fromX+(m.x-fromX)*a,hy=fromY+(m.y-fromY)*a,hz=fromZ+.85+(m.z+.16-fromZ-.85)*a,yaw=fromYaw+Rond(b.yaw-fromYaw)*Zacht((t-.24)/.5); Seat s; s.x=hx+(on.x-hx)*e; s.y=hy+(on.y-hy)*e; s.z=hz+(on.z-hz)*e; s.fx=std::cos(yaw); s.fy=std::sin(yaw); return s;
    }
    if(stap==Stap::Sprong) return mix(since/took,fromX,fromY,fromZ+.85,fromYaw,on.x,on.y,on.z,std::atan2(on.fy,on.fx),.55);
    if(stap==Stap::Eraf) return mix(since/took,fromX,fromY,fromZ+.85,fromYaw,toX,toY,toZ+.85,fromYaw,.35);
    if(stap==Stap::Glijdt) {
        V3 p=b.body.Slide(slide); const V3 q=b.body.Slide(std::min(1.,slide+.035)),o=b.body.Slide(std::max(0.,slide-.035)); V3 f{q.x-o.x,q.y-o.y,q.z-o.z}; const double l=std::max(1.e-6,std::sqrt(f.x*f.x+f.y*f.y+f.z*f.z)); f={f.x/l,f.y/l,f.z/l};
        const double k=Zacht(since/.9),a0=std::atan2(on.fy,on.fx),way=a0+Rond(std::atan2(f.y,f.x)-a0)*k,ez=on.fz+(f.z-on.fz)*k,eh=std::sqrt(std::max(.01,1.-ez*ez)); f={eh*std::cos(way),eh*std::sin(way),ez}; p={on.x+(p.x-on.x)*k,on.y+(p.y-on.y)*k,on.z+(p.z-on.z)*k};
        const double h=std::max(1.e-6,std::hypot(f.x,f.y)); const V3 side{-f.y/h,f.x/h,0.},u{f.y*side.z-f.z*side.y,f.z*side.x-f.x*side.z,f.x*side.y-f.y*side.x}; return {p.x,p.y,p.z+.05,f.x,f.y,f.z,-u.x,-u.y,-u.z};
    }
    return on;
}
// The fountain of the whale: up like a cork, once round up there, and down again as it runs dry.
double Dieren::Hoogte(double t)
{
    if(t<=0. || t>=4.6) return 0.;
    return 7.5*(Zacht((t-.15)/1.1)-Zacht((t-3.2)/1.35))+.32*std::sin(t*5.5)*Zacht((t-1.1)/.5)*(1.-Zacht((t-2.9)/.4));
}
void Dieren::Opgetild(Seat& s,const Dier& b,bool second)
{
    const double h=Hoogte(b.fontein); if(h<=0.) return;
    const double e=Zacht(h/1.6),k=b.scale,turn=2.*Pi*Zacht((b.fontein-1.)/2.1),way=std::atan2(s.fy,s.fx)+turn,back=second?-.75:0.,x=b.x+3.9*k*std::cos(b.yaw)+back*std::cos(way),y=b.y+3.9*k*std::sin(b.yaw)+back*std::sin(way); s.x+=(x-s.x)*e; s.y+=(y-s.y)*e; s.z+=h;
    const double lean=.16*std::sin(b.fontein*4.1)*e,fz=s.fz*(1.-e)+lean*e,fh=std::sqrt(std::max(.01,1.-fz*fz)); s.fx=fh*std::cos(way); s.fy=fh*std::sin(way); s.fz=fz; const double ux=-fz*std::cos(way),uy=-fz*std::sin(way); s.ux+=(ux-s.ux)*e; s.uy+=(uy-s.uy)*e; s.uz+=(fh-s.uz)*e; const double l=std::max(.1,std::sqrt(s.ux*s.ux+s.uy*s.uy+s.uz*s.uz)); s.ux/=l; s.uy/=l; s.uz/=l;
}
void Dieren::Spuit(Dier& b,double dt)
{
    const double was=b.fontein; b.fontein+=dt; const double t=b.fontein,h=Hoogte(t),x=b.x+std::cos(b.yaw)*3.9*b.scale,y=b.y+std::sin(b.yaw)*3.9*b.scale;
    if(int(was*18.)!=int(t*18.) && t<3.9) Tell(Zeg::Fontein,x,y,b.z+1.6,std::max(1.2,h),Walvis);
    if(was<1.2 && t>=1.2) { cheer=std::max(cheer,2.4); b.joy=std::max(b.joy,2.4); Tell(Zeg::Dans,x,y,b.z+h+1.,1.,Walvis); }
    if(t>=4.6) { b.fontein=0.; Tell(Zeg::Plons,b.x,b.y,b.z+.8,.5,Walvis); Tell(Zeg::Zacht,b.x,b.y,b.z+2.2,1.,Walvis); }
}
double Dieren::Pace() const { return !Busy()?0.:stap==Stap::Glijdt?slideV:std::abs(Me().speed); }
void Dieren::Draag(Game& g)
{
    if(!Busy()) return;
    Pose& p=g.fleet[Foot]; const Seat s=Sits(); if(stap==Stap::Aai) { p.x=fromX; p.y=fromY; p.z=fromZ; p.yaw=fromYaw; } else { p.x=s.x; p.y=s.y; p.z=s.z-(Rides() || stap==Stap::Glijdt?.25:.85); p.yaw=std::atan2(s.fy,s.fx); }
    p.pitch=p.bank=0.; p.speed=p.vz=0.; g.airborne=false; g.swim=false; g.skydive=g.chute=false;
}
bool Dieren::Schaduw(Schim& s) const
{
    if(!Rides()) return false;
    const Dier& b=Me(); const Aard& a=Van(Wat()); if(a.waar==Waar::Zee) return false;
    s={b.x,b.y,b.z,b.yaw,b.speed,(a.front-a.rear)*b.scale+.6,2.*a.half*b.scale+.4,b.air}; return true;
}

bool Dieren::OpLand() const { return Busy() && Wat()>=0 && Van(Wat()).waar==Waar::Land; }
bool Dieren::Hoedt(double& x,double& y,double& z) const
{
    if(!OpLand()) return false;
    const Dier& b=Me(); const double off=Van(Wat()).half*b.scale+1.5; x=b.x-off*std::sin(b.yaw); y=b.y+off*std::cos(b.yaw); z=b.z; return true;
}
}
