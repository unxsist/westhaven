// Under water: the cannon drops him into the strait between the volcano and the lagoon. There lies a sunken city. A lantern fish swims ahead through its streets, waits
// for him and shows him the gate of pearl; a bubble carries him through it into a dry cave under the sea floor with a treasure hall, and the big jellyfish
// takes him from there straight up, through the sea and on into the sky, where the great bird is waiting.
#include "IslandTochtKern.h"

namespace island::tocht
{
using namespace hol;
const Baan& Diep::Licht()
{
    static const Baan b=[] { Baan p; p.Trek({{1836.,2462.,-5.},{1832.,2446.,-13.},{1829.,2424.,-20.},{1820.,2402.,-21.},{1829.,2382.,-19.},{1842.,2362.,-21.},{1836.,2338.,-15.},{1822.,2322.,-20.},{1828.,2300.,-21.},{SchatX,SchatN+13.,-21.5}},5.); for(V& q:p.p) q.z=std::max(q.z,Terrain(q.x,q.y)+2.2); return p; }();
    return b;
}
V Diep::Poort() { return {SchatX,SchatN+8.,Terrain(SchatX,SchatN+8.)+2.6}; }
V Diep::Troon() { return {SchatX,SchatZ_-13.,SchatVloer+1.1}; }
V Diep::Kwal() { return {SchatX+9.,SchatZ_+3.,SchatVloer-.2}; }
const Baan& Diep::Bel()
{
    static const Baan b=[] { Baan p; const V q=Poort(); p.Trek({q,{SchatX,SchatN+5.,-23.6},{SchatX+.2,SchatN+1.,-28.2},{SchatX+.2,SchatN-2.,-32.6},{SchatX,SchatN-5.,-37.2},{SchatX,SchatN-8.5,-42.2},{SchatX,SchatN-12.,SchatVloer+.6}},3.); return p; }();
    return b;
}
const Baan& Diep::Kwalbaan() { static const Baan b=[] { Baan p; const V q=Kwal(); p.Trek({{q.x,q.y,q.z+1.4},{q.x,q.y,q.z+9.},{q.x,q.y,q.z+22.},{q.x-1.,q.y-2.,-4.},{q.x-3.,q.y-8.,20.},{q.x-12.,q.y-30.,82.},{q.x-26.,q.y-62.,116.}},6.); return p; }(); return b; }
double Diep::Vloer(double x,double y,double z,double f)
{
    // The heaps of gold in the hall: soft hills that he may slide down.
    if(z>SchatVloer+12. || std::abs(x-SchatX)>16. || std::abs(y-SchatZ_)>26.) return f;
    for(const auto& b:Bergen) { const double d=std::hypot(x-b.x,y-b.y)/b.r; if(d<1.) { const double h=SchatVloer+b.hoog*(1.-Zacht(d)); if(h>f && h<=z+1.4) f=h; } }
    return f;
}
bool Diep::Vast(double x,double y,double z,double radius,double tall)
{
    // What stands on the bottom of the sea; a swimmer slides round it.
    if(x<1780. || x>1885. || y<SchatN-4. || y>2475. || z>-2.) return false;
    for(const auto& s:Stad) { const double c=std::cos(s.yaw),n=std::sin(s.yaw),dx=x-s.x,dy=y-s.y,a=std::abs(dx*c+dy*n),b=std::abs(-dx*n+dy*c); if(a<s.hx+radius && b<s.hy+radius && z<Terrain(s.x,s.y)+s.top && z+tall>Terrain(s.x,s.y)+s.onder) return true; }
    return false;
}
Zit Diep::Zitten(const Kern& k) const
{
    Punt q=(k.on==Rit::Kwal?Kwalbaan():Bel()).Op(s); if(k.on==Rit::Kwal) { const double w=.35*std::sin(k.klok*.5)-1.57; return {Plus(q.at,{0.,0.,.9}),{std::cos(w),std::sin(w),0.},Een({.06*std::sin(k.klok*1.1),.06*std::cos(k.klok*.9),1.})}; }
    if(k.since<1.4 && vanaf.z!=0.) q.at=Plus(vanaf,Plus(q.at,vanaf,-1.),Zacht(k.since/1.4));      // from where he swam it draws him in
    return {q.at,Een({q.ahead.x,q.ahead.y,q.ahead.z*.3}),{0.,0.,1.}};
}

void Diep::Step(Kern& k,Game& g,const Control& c,double dt)
{
    const V& h=k.hij.at; const V stad{SchatX,2350.,-20.}; hier=k.on==Rit::Bel || k.on==Rit::Kwal || k.Iemand([&](const V& p) { return std::hypot(p.x-stad.x,p.y-stad.y)<260. && p.z<90.; }); if(!hier) { vs=0.; wacht=true; kist=0.; return; }
    binnen=std::hypot(h.x-SchatX,h.y-SchatZ_)<30. && h.z<SchatVloer+13. && h.z>SchatVloer-3.; kist=std::max(0.,kist-dt*.0); blij=std::max(0.,blij-dt);
    // The lantern fish: always a little ahead of him along the streets; does he stay behind, it comes back and swims round him.
    const Baan& L=Licht(); const bool zwemt=g.active==Foot && h.z<1.5 && !binnen && k.on==Rit::Geen; const double zijn=L.Dichtst(h.x,h.y,vs-26.,vs+16.); const V plek=L.Op(vs).at; const double ver=Weg(plek,h);
    if(zwemt) { if(ver<9.) { if(wacht) { k.Tell(Zeg::Licht,vis); wacht=false; } vs=std::min(L.lang,std::max(vs,Naar(vs,zijn+10.,dt*5.2))); } else if(ver>17.) { wacht=true; vs=Naar(vs,std::max(0.,zijn+4.),dt*6.); } } else if(k.on==Rit::Geen && h.z>20.) vs=Naar(vs,0.,dt*9.);
    V doel=L.Op(vs).at; doel.z+=.35*std::sin(k.klok*1.7); if(zwemt && wacht && Weg(h,vis)<60.) { const double a=k.klok*1.5; doel=Plus(h,{std::cos(a)*2.6,std::sin(a)*2.6,.6+.4*std::sin(k.klok)}); }
    if(vis.x==0. && vis.y==0.) vis=doel;
    const double e=3.4,rem=3.6; vx+=((doel.x-vis.x)*e-vx*rem)*dt; vy+=((doel.y-vis.y)*e-vy*rem)*dt; vz+=((doel.z-vis.z)*e-vz*rem)*dt; const double sn=std::sqrt(vx*vx+vy*vy+vz*vz),mx=sn>7.5?7.5/sn:1.; vis=Plus(vis,{vx*mx,vy*mx,vz*mx},dt); vis.z=std::min(vis.z,-.8); if(vx*vx+vy*vy>.02) vk=Rond(vk+Rond(std::atan2(vy,vx)-vk)*Traag(dt,5.)); else if(zwemt) vk=Rond(vk+Rond(std::atan2(h.y-vis.y,h.x-vis.x)-vk)*Traag(dt,2.));
    // Near the gate the bubble takes him up by itself.
    if(open::Schat && zwemt && Weg(h,Poort())<5.8) { s=0.; v=.8; vanaf=h; k.Stap(g,Rit::Bel); k.Tell(Zeg::Bel,Poort()); k.juich=1.4; return; }
    if(k.on==Rit::Bel) { const Baan& b=Bel(); v+=(3.6-v)*Traag(dt,1.2); s+=std::min(v,.8+(b.lang-s)*.8)*dt; if(s>=b.lang-.15) { const V q=b.p.back(); k.gedaan|=8192u; k.Tell(Zeg::Knap,Plus(q,{0.,0.,1.})); k.Tell(Zeg::Lach,q); k.juich=1.5; k.Los(g,{q.x,q.y,SchatVloer+.05},-1.5708,0.,0.); g.airborne=false; } return; }
    if(k.on==Rit::Kwal) {
        const Baan& b=Kwalbaan(); const double pols=.72+.28*std::sin(k.klok*2.7); const double z=b.Op(s).at.z; v+=((z<0.?6.2:9.5)*pols+1.6*std::max(0.,c.go)-v)*Traag(dt,1.4); const double was=z; s+=v*dt; const double nu=b.Op(s).at.z; if(was<0. && nu>=0.) { k.Tell(Zeg::Plons,{b.Op(s).at.x,b.Op(s).at.y,0.},2.6); k.Tell(Zeg::Lach,b.Op(s).at); k.juich=2.; }
        if(s>=b.lang-.5) { k.gedaan|=16384u; k.Tell(Zeg::Vogel,b.p.back()); Lucht& l=k.lucht; const Baan& r=Lucht::Route(2); const Punt q=r.Op(0.); l.route=2; l.gs=0.; l.x=q.at.x; l.y=q.at.y; l.z=q.at.z; l.koers=std::atan2(q.ahead.y,q.ahead.x); l.v=6.; l.vz=l.rol=l.neus=l.in=l.warm=l.wind=0.; l.zucht=3.; k.Stap(g,Rit::Vogel); k.juich=2.; }
        return; }
    if(binnen && k.hij.voet && !k.hij.lucht) { const double op=Vloer(h.x,h.y,h.z,-99.); if(op>SchatVloer+.4 && (glijdt-=dt)<=0.) { glijdt=.5; k.Tell(Zeg::Munt,h); } }
}
}
