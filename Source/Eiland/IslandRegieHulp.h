#pragma once
// The small tools that all files with stories share (IslandRegieMeer*.cpp). See IslandRegieEerst.cpp for the first six.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandRegieSpul.h"
#include <algorithm>
#include <cmath>
namespace island::regie::hulp
{
inline double Mix(double a,double b,double t) { return a+(b-a)*t; }
inline double Bump(double t) { return t<=0. || t>=1.?0.:std::sin(t*Pi); }
inline double Hop(double t,double each) { return std::abs(std::sin(t/each*Pi)); }
inline double Dice(int k,int n) { uint32_t s=uint32_t(k+1)*2654435761u+uint32_t(n)*40503u; s^=s>>15; s*=2246822519u; s^=s>>13; s*=3266489917u; s^=s>>16; return double(s>>8)/16777216.; }
inline bool Evening(const Game& g) { const double h=g.weather.hour; return h>19. || h<5.4; }
inline V Off(double x,double y,double yaw,double ahead,double right=0.) { const double c=std::cos(yaw),s=std::sin(yaw); return {x+ahead*c-right*s,y+ahead*s+right*c,0.}; }
inline V From(const Act& a,double ahead,double right=0.) { V v=Off(a.x,a.y,a.yaw,ahead,right); v.z=Surface(v.x,v.y); return v; }
inline double Away(const Pose& p,double x,double y) { return std::hypot(p.x-x,p.y-y); }
struct Close { int who=-1; double d=1.e9; Body b; };
inline Close Nearby(const Game& g,double x,double y) { Close c; for(int k=0;k<Most;k++) { const Body b=Who(g,k); if(!b.here) continue; const double d=std::hypot(b.x-x,b.y-y); if(d<c.d) { c.d=d; c.who=k; c.b=b; } } return c; }
inline double To(double x,double y,const Close& c,double yaw) { return c.who>=0 && c.d<60.?std::atan2(c.b.y-y,c.b.x-x):yaw; }
inline void Brings(const Game& g,Regie& r,Act& a,int key,Regie::Gift what,double at=.05) { if(r.Cue(a,key,at)) { const Body me=Who(g,r.self); if(std::hypot(me.x-a.x,me.y-a.y)<260.) r.Give(what); } }
// How often he pressed since the last look: only for the owner, in the last free number.
// It is full: now it waits until he takes his hand away for a moment, but whoever keeps hammering does not have to wait longer than two seconds (v[8]: since when).
inline bool Ready(const Regie& r,Act& a,bool full,double pause) { const double t=r.T(a); if(!full) { a.v[8]=0.; return false; } if(a.v[8]<=0. || a.v[8]>t) a.v[8]=std::max(.01,t); return r.clock-a.beaten>pause || t-a.v[8]>2.; }
inline int Taps(Act& a) { const int n=a.beats-int(std::floor(a.v[9]+.5)); a.v[9]=a.beats; return n>0 && n<60?n:0; }
inline bool Beat(const Regie& r,double x,double each,double rate=1.) { return std::fmod(x,each)<r.step*rate; }             // once every so often, however fast the pictures come
inline double Since(const Regie& r,const Act& a) { return r.clock-a.beaten; }
// How long nobody did anything in it.
inline double Idle(const Regie& r,const Act& a) { double last=std::max(a.since,a.beaten); for(int k=0;k<Deeds;k++) if(a.Has(k)) last=std::max(last,a.when[size_t(k)]); for(int k=0;k<a.items;k++) if(a.holder[size_t(k)]>=0) return 0.; return r.clock-last; }
constexpr uint32_t Bright[7]={0xff4a5au,0xffb02eu,0xffe23au,0x5ad05au,0x3aa8ffu,0x9a5ae8u,0xff86c0u};
constexpr int Tune[8]={0,2,4,5,7,9,11,12};
// A place at the edge of his picture where a round of level ground is free.
// Nothing stands between him and the edge of that place.
inline bool Straight(const Game& g,double x,double y,double radius) { const Pose& p=g.Player(); const double d=std::hypot(x-p.x,y-p.y),u=d>radius?(d-radius)/d:0.; return Walks(g,p.x,p.y,p.x+(x-p.x)*u,p.y+(y-p.y)*u); }
inline bool Spot(const Game& g,Regie& r,Act& a,double radius,double bend,double far=1.,int tries=16)
{
    const Range q=Reach(g,r); double z=0.; int n=0;       // on foot rather where he can walk to in a straight line
    return Seek(g,r,q.near*far,q.far*far,tries,[&](double x,double y,double way) { const bool easy=g.active==Foot && !g.Swimming() && n++<tries*2/3; if(!Flat(g,x,y,radius,bend,z) || OnWay(g,x,y,radius+1.2) || !Roomy(g,x,y,radius+2.) || !Sees(g,x,y,z+1.6)) return false; if(easy && !Straight(g,x,y,radius)) return false; a.x=x; a.y=y; a.z=z; a.yaw=way+Pi; return true; });
}
// Open sky: no tree near enough to hang over him. Where something takes him up, leaves would fill his whole picture.
inline bool Open(const Game& g,double x,double y,double radius)
{
    const double z=Surface(x,y); bool open=!g.Obstructed(x,y,z+1.6,radius*.8,3.); if(!open) return false;
    g.crash.Posts(x,y,radius,[&](int,const Frail& f) { open&=(f.kind!=Brittle::Tree && f.kind!=Brittle::Oak) || f.down || std::hypot(f.x-x,f.y-y)>radius; }); return open;
}
// The whole round of something that carries him, `at` seconds after it left, is free: no roof, bridge or tower in it (over a low roof it would shoot up in one picture). It may leave in six directions.
template<class F> bool Clear(const Game& g,Act& a,double until,F&& at)
{
    for(int n=0;n<6;n++,a.yaw+=Pi/3.) {
        bool ok=true; for(double t=0.;ok && t<=until;t+=.5) { const V p=at(a,t); const double land=std::max(Surface(p.x,p.y),0.),on=g.Floor(p.x,p.y,p.z+25.); ok=(on<land+.6 || on<p.z-1.2) && !g.Obstructed(p.x,p.y,std::max(p.z,land+.6)+.2,1.6,3.); }
        if(ok) return true;
    }
    return false;
}
inline bool Fair(const Game& g) { return g.weather.rain<.6 && g.Player().z<110.; }
inline bool Free(const Game& g,double x,double y,double r=.4) { const double z=Surface(x,y); return Dry(x,y) && !g.Obstructed(x,y,z+.08,r) && std::abs(g.Floor(x,y,z+8.)-z)<.4; }
inline bool Stands(const Game& g,const Regie& r) { return g.active==Foot && !g.airborne && !g.Swimming() && r.part.seat<0; }
inline void Dizzy(Scene& s,double x,double y,double z,double now,double size=1.) { for(int n=0;n<4;n++) { const double b=now*3.+n*Pi*.5; Prop& p=s.Put(Model::Star,x+.42*size*std::cos(b),y+.42*size*std::sin(b),z,now*2.,.13*size); p.glow=.8; } }
// Beside a story that carries him nobody has to do anything but look.
inline bool Path(const Game& g,double x,double y,double yaw,double far,double wide,double step,double bend) { double was=Surface(x,y); for(double d=0.;d<=far;d+=step) { const V p=Off(x,y,yaw,d); const double z=Surface(p.x,p.y); if(!Dry(p.x,p.y) || std::abs(z-was)>bend || std::abs(g.Floor(p.x,p.y,z+12.)-z)>.3 || g.Obstructed(p.x,p.y,z+.2,wide,3.) || g.crash.Post(Pose{1.e6,1.e6},p.x,p.y,z+.1,wide*.8) || OnWay(g,p.x,p.y,wide)) return false; was=z; } return true; }
}
