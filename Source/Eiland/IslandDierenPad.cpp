// It knows the way (IslandDieren.h). He sits on its back and does nothing for a while: it looks round, calls once, and walks on by itself, at its ease, to
// something worth seeing not far from here: a wonder of the land, the home of a family, the meadow beside his house. There it stands still, looks at it
// and eats a little, and then it knows something else. One touch of a key and he rides again; when he pulls it in it stays where it is until he has ridden
// himself. Never over a cliff, into the water or through a wall, and never while it swims or flies. No engine types.
#include "IslandDierenKudde.h"
#if __has_include("IslandZuidHart.h")
#include "IslandZuidHart.h"
#endif
#if __has_include("IslandNoordHart.h")
#include "IslandNoordHart.h"
#endif
#include <algorithm>
#include <vector>

namespace island
{
using namespace wildernis;
namespace
{
constexpr double Stilte=8.,Ver=320.,Langst=170.;              // so long he does nothing; so far it knows its way; so long it goes on by itself
struct Doel { double x,y,r; };
const std::vector<Doel>& Wonderen()
{
    static const std::vector<Doel> all=[]() {
        std::vector<Doel> t; [[maybe_unused]] const auto add=[&](double x,double y,double r) { for(const Doel& q:t) if(std::hypot(q.x-x,q.y-y)<16.) return; t.push_back({x,y,std::clamp(r,1.,18.)}); };
#if __has_include("IslandZuidHart.h")
        for(const auto& w:zuid::Wonders()) add(w.x,w.y,w.size);
#endif
#if __has_include("IslandNoordHart.h")
        for(const auto& w:noord::Wonders()) add(w.x,w.y,1.5*w.size);
#endif
        return t; }();
    return all;
}
}

// How far one can walk straight on in that direction, as this animal is, up to `most`.
double Dieren::Vrij(const Game& g,const Dier& b,double way,double most) const
{
    const Aard& a=Van(int(b.soort)); const double c=std::cos(way),s=std::sin(way),wide=a.half*b.scale+.35,stap2=2.5; double z=b.z;
    for(double r=a.front*b.scale+1.;r<most;r+=stap2) {
        const double x=b.x+r*c,y=b.y+r*s,h=Terrain(x,y),f=Surface(x,y); if(h<.45 || std::abs(f-z)>.62*stap2 || Diep(g,x,y)>.25 || g.Obstructed(x,y,f+a.step*b.scale*.6,wide,std::min(2.2,a.tall*b.scale))) return r-stap2; z=f;
    }
    return most;
}

// True: it goes by itself now, and these are the reins as it would hold them.
bool Dieren::Dwaalt(Game& g,Control& c,Dier& b,double dt)
{
    Pad& p=pad; const Aard& a=Van(int(b.soort)); const bool hand=std::abs(c.go)>.05 || std::abs(c.steer)>.05 || c.brake>.05 || std::abs(c.up)>.05 || c.jump || c.horn || c.use || c.whistle;
    if(hand || stap!=Stap::Rijdt || b.air || b.swims || g.space.Busy()) {
        if(p.gaat) { p.mag=!(c.brake>.05); p.gaat=false; } if(c.go>.3 || since<.1) p.mag=true;           // he pulls it in: then it waits for him
        p.stil=0.; return false;
    }
    p.stil+=dt; if(!p.mag) return false;
    if(!p.gaat) {
        if(p.stil<Stilte || std::abs(b.speed)>.3) return false;
        p.gaat=true; p.bij=-1; p.lang=0.; p.rust=.9; p.kiest=true; b.joy=2.; Stem(g,b);
    }
    p.lang+=dt; if(p.lang>Langst) { p.gaat=false; p.mag=false; return false; }
    if(p.kiest) {
        // What lies near here, the nearest first, without what it has just shown him.
        p.kiest=false; p.bij=0; p.verst=11.; p.er=false; p.keus.clear();
        const auto kan=[&](double x,double y,double r) {
            const double d=std::hypot(x-b.x,y-b.y); if(d<r+a.front*b.scale+5. || d>Ver) return;
            for(const auto& q:p.was) if(std::hypot(q.x-x,q.y-y)<14.) return;
            p.keus.push_back({x,y,r}); };
        for(const Doel& w:Wonderen()) kan(w.x,w.y,w.r);
        for(const auto& list:wild->huizen) for(const auto& h:list) if(h.goed) kan(h.x,h.y,5.);
        { double wx=WeiX,wy=WeiY; WeiPlek(wx,wy); kan(wx,wy,8.); }
        std::sort(p.keus.begin(),p.keus.end(),[&](const V3& q,const V3& w) { return std::hypot(q.x-b.x,q.y-b.y)<std::hypot(w.x-b.x,w.y-b.y); }); if(p.keus.size()>26) p.keus.resize(26);
    }
    if(p.bij>=0) {
        // One look at a time (each is a walk over the land in thought): the first with a free way to it is it. Nothing free: wherever one can go furthest.
        const int n=int(p.keus.size()),i=p.bij++; p.rust=std::max(0.,p.rust-dt); c.go=0.; c.brake=0.; c.steer=0.; c.boost=false;
        if(i<n) {
            const V3 q=p.keus[size_t(i)]; const double d=std::hypot(q.x-b.x,q.y-b.y),near=q.z+a.front*b.scale+2.;
            if(Vrij(g,b,std::atan2(q.y-b.y,q.x-b.x),d-near)>=d-near-3.) { p.x=q.x; p.y=q.y; p.r=near+1.; p.echt=true; p.bij=-1; }
        } else if(i<n+16) {
            const int k=i-n; const double off=(k+1)/2*.3927*(k&1?1.:-1.),way=b.yaw+off,free=Vrij(g,b,way,85.)-3.; if(free-4.*std::abs(off)>p.verst) { p.verst=free-4.*std::abs(off); p.x=b.x+free*std::cos(way); p.y=b.y+free*std::sin(way); p.r=2.5; p.echt=false; }
        } else if(p.verst>11.) p.bij=-1;
        else { p.gaat=false; p.mag=false; p.bij=-1; return false; }                    // nowhere to go: it stays
        return true;
    }
    const double dx=p.x-b.x,dy=p.y-b.y,d=std::hypot(dx,dy),e=Rond(std::atan2(dy,dx)-b.yaw);
    const double kalm=std::min(.75,1./std::max(.5,a.turn));                       // never faster round than 57 degrees a second: he looks about, and the picture is his
    b.at.watching=true; b.at.look={p.x,p.y,Terrain(p.x,p.y)+1.4}; c.go=0.; c.boost=false; c.brake=0.; c.steer=0.;
    if(p.rust>0.) {
        p.rust-=dt; b.feel.alert=p.echt?.6:0.; if(p.rust<=0. && p.er) { p.er=false; p.kiest=true; }
        if(p.er && p.echt && std::abs(e)>.35) c.steer=std::clamp(e,-kalm,kalm);           // it turns to it, so that he sees it too
        return true;
    }
    // Something holds it: it steps back (Rijdt), and when that does not help it goes somewhere else.
    p.vast=std::abs(b.speed)<.35 || b.terug>0.?p.vast+dt:std::max(0.,p.vast-dt);
    if(d<p.r || b.stuck>1.6 || p.vast>5.) {
        p.vast=0.;
        p.was[size_t(p.nr++%int(p.was.size()))]={p.x,p.y,0.}; p.er=true; p.rust=p.echt?7.:2.6; b.stuck=0.; if(p.echt && d<p.r+1.) { ++p.getoond; b.joy=2.; Stem(g,b); } return true;
    }
    c.steer=std::clamp(e*1.5,-kalm,kalm); c.go=std::clamp(1.35*a.walk/a.run*(1.2-std::min(1.,std::abs(e))),.06,1.); return true;
}
}
