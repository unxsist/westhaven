#pragma once
// What friends on another island have to know of his ride besides where it goes (Topic::Wagens in IslandSamenWoord.h): the trick, how it
// leans, the sail, and every wagon behind it. No engine. Everything that comes in is somebody else's: every number is held between bounds.
#include "IslandWagens.h"
#include "IslandSamenWoord.h"
#include <algorithm>
#include <cmath>

namespace island { namespace wagen
{
constexpr double Turned=6.283185307179586/65536.;
constexpr uint32_t Version=2;
// `model`: a word about the ride he just left must not move the one he has now.
inline std::string Pack(const Show& s,int model,const Pose& at)
{
    const double held=std::isfinite(s.act)?s.act:-1.;
    Bag b; b.Byte(Version).Byte(uint32_t(model)&255u).Byte(uint32_t(s.count)&255u);
    b.Fix(held<0.?-.02:std::min(held,300.),.02,2).Byte(uint32_t(std::clamp(s.open,0.,1.)*255.+.5)).Fix(s.lean,.012,1).Fix(s.boom,.015,1).Fix(s.heel,.012,1).Byte(uint32_t(std::clamp(s.together,0.,1.)*255.+.5));
    const int cars=std::clamp(s.wagons,0,MostWagons); b.Byte(uint32_t(cars));
    for(int i=0;i<cars;i++) {
        const Wagon& w=s.train[size_t(i)];
        b.Fix(w.x-at.x,.01,2).Fix(w.y-at.y,.01,2).Fix(w.z-at.z,.01,2).Fix(std::remainder(w.yaw,65536.*Turned),Turned,2).Fix(w.pitch,.012,1);
    }
    return b.bytes;
}
// false: not for this ride, or no sense in it; then `s` is as it was. The wagons stand in the world again, behind `at`.
inline bool Read(const std::string& bytes,int model,const Pose& at,Show& s)
{
    Unbag u(bytes); Show n;
    if(u.Byte()!=Version || u.Byte()!=(uint32_t(model)&255u)) return false;
    n.count=int(u.Byte()); n.act=u.Fix(.02,2); if(n.act<0.) n.act=-1.;
    n.open=u.Byte()/255.; n.lean=u.Fix(.012,1); n.boom=u.Fix(.015,1); n.heel=u.Fix(.012,1); n.together=u.Byte()/255.;
    n.wagons=int(u.Byte()); if(n.wagons>MostWagons) return false;
    for(int i=0;i<n.wagons;i++) {
        Wagon& w=n.train[size_t(i)];
        w.x=at.x+u.Fix(.01,2); w.y=at.y+u.Fix(.01,2); w.z=at.z+u.Fix(.01,2); w.yaw=u.Fix(Turned,2); w.pitch=u.Fix(.012,1);
    }
    if(!u.End()) return false;
    s=n; return true;
}
// Between two of them.
inline Show Between(const Show& a,const Show& b,double k)
{
    Show s=k<.5?a:b;
    const auto mix=[k](double p,double q) { return p+(q-p)*k; };
    if(a.act>=0. && b.act>=a.act) s.act=mix(a.act,b.act);
    s.open=mix(a.open,b.open); s.lean=mix(a.lean,b.lean); s.boom=mix(a.boom,b.boom); s.heel=mix(a.heel,b.heel); s.together=mix(a.together,b.together);
    if(a.wagons==b.wagons) for(int i=0;i<s.wagons;i++) {
        const Wagon &p=a.train[size_t(i)],&q=b.train[size_t(i)]; Wagon& w=s.train[size_t(i)];
        w.x=mix(p.x,q.x); w.y=mix(p.y,q.y); w.z=mix(p.z,q.z); w.pitch=mix(p.pitch,q.pitch); w.yaw=p.yaw+std::remainder(q.yaw-p.yaw,65536.*Turned)*k;
    }
    return s;
}
} }
