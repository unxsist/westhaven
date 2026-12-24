// The belt of the suitcases: see IslandKoffer.h.
#include "IslandKoffer.h"
#include "IslandInside.h"
#include "IslandShip.inl"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace
{
constexpr double High=2.6,Down=.10,Rest=.16,Back=.62;            // the stamp: how high it hangs, when it hits, how long it stays, when it is up again
constexpr int Sorts[]={1,2,0,3,4,5,2,1,3,0,5,4};
constexpr double Tall[Koffer::Kinds]={.36,.42,.30,.50,.40,.36};
struct Way
{
    std::vector<Waypoint> p; std::vector<double> far; double scan=0.,gate=0.;
    Way()
    {
        for(int i=0;i<ShipInside.glideCount;i++) if(const Glide& g=ShipInside.glides[i]; !std::strcmp(g.id,"koffers")) p.assign(g.line,g.line+g.count);
        if(p.size()<2) p={{0.,0.,-900.},{1.,0.,-900.}};
        far.push_back(0.);
        for(size_t i=1;i<p.size();i++) far.push_back(far.back()+std::sqrt((p[i].x-p[i-1].x)*(p[i].x-p[i-1].x)+(p[i].y-p[i-1].y)*(p[i].y-p[i-1].y)+(p[i].z-p[i-1].z)*(p[i].z-p[i-1].z)));
        scan=Cross(2.6); gate=Cross(-11.6);
    }
    double Cross(double y) const { for(size_t i=1;i<p.size();i++) if(p[i].y<=y) return far[i-1]+(far[i]-far[i-1])*(p[i-1].y-y)/std::max(1e-6,p[i-1].y-p[i].y); return 0.; }
};
const Way& Belt() { static const Way w; return w; }
}

double Koffer::Long() { return Belt().far.back(); }
double Koffer::Scan() { return Belt().scan; }
double Koffer::Gate() { return Belt().gate; }

Koffer::Spot Koffer::At(double s)
{
    const Way& w=Belt(); s=std::clamp(s,0.,w.far.back());
    size_t k=size_t(std::upper_bound(w.far.begin(),w.far.end(),s)-w.far.begin()); k=std::clamp<size_t>(k,1,w.p.size()-1);
    const auto dir=[&](size_t i) { const Waypoint &a=w.p[i-1],&b=w.p[i]; return std::array<double,3>{b.x-a.x,b.y-a.y,b.z-a.z}; };
    const Waypoint &a=w.p[k-1],&b=w.p[k]; const double t=(s-w.far[k-1])/std::max(1e-6,w.far[k]-w.far[k-1]);
    // Round the bend without a jerk: the direction changes over the whole piece.
    const auto d0=dir(k>1?k-1:k),d1=dir(k),d2=dir(k+1<w.p.size()?k+1:k); std::array<double,3> d{};
    for(size_t i=0;i<3;i++) { const double in=(d0[i]+d1[i])*.5,out=(d1[i]+d2[i])*.5; d[i]=in+(out-in)*t; }
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,std::atan2(d[1],d[0]),std::atan2(d[2],std::hypot(d[0],d[1]))};
}

double Koffer::Along(double x,double y,double z)
{
    const Way& w=Belt(); double best=1.1,s=-1.;
    for(size_t i=1;i<w.p.size();i++) {
        const Waypoint &a=w.p[i-1],&b=w.p[i]; const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy+(z-a.z)*dz)/std::max(1e-9,dx*dx+dy*dy+dz*dz),0.,1.);
        const double off=std::sqrt(std::pow(a.x+dx*t-x,2)+std::pow(a.y+dy*t-y,2)+std::pow((a.z+dz*t-z)*1.3,2));
        if(off<best) { best=off; s=w.far[i-1]+(w.far[i]-w.far[i-1])*t; }
    }
    return s;
}

double Koffer::Head() const
{
    const auto ease=[](double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); };
    if(stamp<Down) return High+(low-High)*ease(stamp/Down);
    if(stamp<Rest) return low;
    return low+(High-low)*ease((stamp-Rest)/(Back-Rest));
}

void Koffer::Friends(const std::vector<std::array<double,4>>& at)
{
    for(size_t i=1;i<riders.size();i++) riders[i].seen=-1.;
    for(const auto& a:at) {
        const int who=int(a[0]); const double s=Along(a[1],a[2],a[3]); if(who<=0 || s<0.) continue;
        Rider* seat=nullptr;
        for(size_t i=1;i<riders.size();i++) if(riders[i].who==who) seat=&riders[i];
        if(!seat) for(size_t i=1;i<riders.size();i++) if(riders[i].who<0) { seat=&riders[i]; *seat=Rider{}; seat->who=who; seat->s=seat->was=s; break; }
        if(!seat) continue;
        seat->seen=1.; seat->s=s;
    }
    for(size_t i=1;i<riders.size();i++) if(riders[i].seen<0.) riders[i]=Rider{};
}

void Koffer::Look(Shows what,bool now)
{
    if(now) { picture=what; shown=0.; return; }
    if(next.size()<3) next.push_back(what);
}

void Koffer::Put(double s)
{
    for(Bag& b:bags) if(b.kind<0) { b=Bag{}; b.kind=Sorts[size_t(turn++)%std::size(Sorts)]; b.s=s; return; }
}

void Koffer::Press(double from)
{
    if(quiet<.7) return;                                             // first let them land
    quiet=0.;
    for(Bag& b:bags) if(b.kind>=0 && b.up<=0. && b.wait<0.) { b.wait=std::fabs(b.s-from)/16.; b.flips=true; }
}

void Koffer::Step(double dt)
{
    const double whole=Long(),scan=Scan(),gate=Gate(),before=pace;
    shown+=dt; stamp+=dt; quiet+=dt;
    // As fast as whoever rides; the fastest counts.
    double want=open?Slow:0.; bool taken=false,rides=false;
    for(Rider& r:riders) if(r.who>=0) { want=std::max(want,r.pace); rides|=r.who!=Dog; taken|=r.s<Pops+Room+2.2; }
    pace+=(want-pace)*(1.-std::exp(-dt*(want>pace?9.:2.2))); const double go=(before+pace)*.5*dt;
    for(Bag& b:bags) if(b.kind>=0) {
        const double was=b.s; b.age+=dt; b.s+=go;
        if(b.wait>=0. && (b.wait-=dt)<0.) { b.rise=b.flips?4.6:1.7; b.up=1e-4; b.air=0.; b.wait=-1.; if(b.flips) events.push_back({Event::Hop,-1,b.kind,b.s}); }
        if(b.up>0.) {
            b.air+=dt; b.rise-=15.*dt; b.up+=b.rise*dt;
            b.turn=b.flips?6.2831853*std::clamp(b.air/.613,0.,1.):0.;
            if(b.up<=0.) { b.turn=0.; const bool again=b.flips; b.flips=false; b.rise=again?1.5:0.; b.up=again?1e-4:0.; b.air=0.; }
        }
        // Past the scanner, under the stamp, out at the end.
        if(was<scan-.6 && b.s>=scan-.6 && !rides && shown>1.4) Look(b.kind==2 || b.kind==0?Shows::Duck:b.kind==3?Shows::Dino:b.kind==5?Shows::Octopus:Shows::Teddy,true);
        const double soon=pace*Down;
        if(was<gate-soon && b.s>=gate-soon && stamp>Back && pace>.2) { stamp=0.; low=Tall[b.kind]+.05; events.push_back({Event::Stamped,-1,b.kind,gate}); b.wait=Down+.03; }
        if(b.s>whole-.9) b.going+=dt/.25;
        if(b.going>=1.) { events.push_back({Event::Gone,-1,b.kind,b.s}); b.kind=-1; }
    }
    // Whoever rides keeps his seat free: a suitcase that comes too near is pushed along, and what it pushes goes along as well.
    std::vector<Bag*> row; for(Bag& b:bags) if(b.kind>=0) row.push_back(&b);
    std::sort(row.begin(),row.end(),[](const Bag* a,const Bag* b) { return a->s<b->s; });
    std::vector<double> seats; for(const Rider& r:riders) if(r.who>=0) seats.push_back(r.s);
    std::sort(seats.begin(),seats.end());
    for(const double s:seats) {
        double edge=s+Room; for(Bag* b:row) if(b->s>=s) { if(b->s<edge) b->s=edge; edge=b->s+1.2; }
        edge=s-Room; for(size_t i=row.size();i-->0;) if(row[i]->s<s) { if(row[i]->s>edge) row[i]->s=edge; edge=row[i]->s-1.2; }
    }
    // Between two who sit close together there is no room for one: it hops off with a pop.
    for(Bag* b:row) { bool squeezed=b->s<.2; for(const double s:seats) squeezed|=std::fabs(b->s-s)<Room-.2; if(squeezed && b->kind>=0) { events.push_back({Event::Gone,-1,b->kind,b->s}); b->kind=-1; } }
    // A new one pops up as soon as there is room, and never where somebody is about to sit down.
    fresh+=dt; double nearest=99.; for(const Bag& b:bags) if(b.kind>=0) nearest=std::min(nearest,b.s-Pops);
    if(open && !taken && fresh>.5 && nearest>(ordered?1.5:Apart)) { fresh=0.; ordered=0; Put(Pops); events.push_back({Event::Pop,-1,Sorts[size_t(turn-1)%std::size(Sorts)],Pops}); }
    // The scanner looks at everybody who comes past; the stamp comes down right above his hair.
    for(Rider& r:riders) if(r.who>=0) {
        if(r.was>=0. && r.was<scan-1.3 && r.s>=scan-1.3) {
            const Rider* mate=nullptr; for(const Rider& o:riders) if(&o!=&r && o.who>=0 && o.who!=Dog && std::fabs(o.s-r.s)<4.2) mate=&o;
            if(r.who==Dog) { std::erase(next,Shows::Dog_); Look(Shows::Dog_,false); }
            else if(const Shows what=mate?Shows::Both:Shows::Himself; picture!=what || shown>2.6) { const bool dog=std::find(next.begin(),next.end(),Shows::Dog_)!=next.end(); next.clear(); if(dog) next.push_back(Shows::Dog_); Look(what,true); }      // his dog still gets a turn
            events.push_back({Event::Scanned,r.who,0,scan});
        }
        const double soon=std::max(r.pace,.5)*Down;
        if(r.was>=0. && r.was<gate-soon && r.s>=gate-soon && (stamp>Back || low<1.)) { stamp=0.; low=r.who==Dog?.86:1.04; events.push_back({Event::Stamped,r.who,0,gate}); }
        r.was=r.s;
    }
    if(!next.empty() && shown>1.5) { Look(next.front(),true); next.erase(next.begin()); }
}

void Koffer::Around(Game& g,double dt)
{
    events.clear(); if(dt<=0.) return;
    open=g.berth.deep!=1;
    if(!filled) { filled=true; for(double s=Long()-3.;s>Pops+1.;s-=Apart) Put(s); for(Bag& b:bags) b.age=9.; }
    const bool rides=g.riding>=0 && !std::strcmp(g.chutes[size_t(g.riding)].id,"koffers");
    Rider& me=riders[0]; const Rider then=me;
    if(rides) { me.s=std::clamp(g.ridden,0.,Long()); if(me.who<0) { me=Rider{}; me.who=0; me.s=std::clamp(g.ridden,0.,Long()); me.was=me.s-1e-6; } me.pace=g.rideSpeed; } else me=Rider{};
    for(size_t i=1;i<riders.size();i++) if(riders[i].who>=0) {
        Rider& r=riders[i];
        if(r.who==Dog) { r.pace=me.pace; continue; }
        const double step=r.s-r.was; r.told=std::min(r.told,5.2)*std::exp(-dt*3.)+(step>0. && step<2.?step*3.:0.); r.pace=std::min(r.told,5.2);      // over the line he comes in jerks: what counts is how far he got in the last third of a second
    }
    // A slow picture goes in small steps, whoever rides goes evenly along with it.
    const int n=std::max(1,int(std::ceil(dt/.034))); std::array<double,People> from{},to{};
    for(size_t i=0;i<riders.size();i++) { to[i]=riders[i].s; from[i]=i==0 && then.who<0?riders[i].s:riders[i].was; }
    for(int k=1;k<=n;k++) { for(size_t i=0;i<riders.size();i++) if(riders[i].who>=0) riders[i].s=from[i]+(to[i]-from[i])*k/n; Step(dt/n); }
    for(size_t i=0;i<riders.size();i++) if(riders[i].who>=0) riders[i].was=riders[i].s=to[i];
    // Two behind each other: once in every ride they notice.
    if(me.who==0 && !me.both && me.s>6.) for(size_t i=1;i<riders.size();i++) if(riders[i].who>0 && riders[i].who!=Dog && std::fabs(riders[i].s-me.s)<7. && riders[i].pace>1.8) { me.both=true; ++duos; events.push_back({Event::Together,riders[i].who,0,me.s}); break; }
}
}
