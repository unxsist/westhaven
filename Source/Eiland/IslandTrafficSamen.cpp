// Two games on one road. A father and his child look at the same street, each on his own half of the screen, or sit in one car: then the red
// taxi on the left has to be the red taxi on the right. One of the two games leads (IslandSamenVerkeer.h says which): there the drivers
// think. In the other one the same cars, for they are the same ones with the same numbers, drive along with them in their lanes. They keep
// their place in the queues and on the crossings of their own network, so the moment the line goes silent they think for themselves again
// and nobody sees it. Who plays alone never comes here.
#include "IslandTraffic.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Silent=1.1;       // seconds without news, and he thinks for himself
constexpr double Reaches=14.;      // so many metres behind or ahead he catches up on the road; from further away he comes unseen
constexpr double SteerTime=2.8;      // seconds to steer over into another lane (BackTime)
double Straight(double a) { return std::remainder(a,6.283185307179586); }
}

uint32_t RoadNetwork::Stamp() const
{
    uint32_t h=2166136261u; const auto add=[&](uint32_t v) { h=(h^v)*16777619u; };
    add(uint32_t(paths.size())); add(uint32_t(cars.size()));
    for(const Path& p:paths) add(uint32_t(int64_t(p.length*50.)));
    for(const Driver& c:cars) add(uint32_t(c.type)*32u+uint32_t(c.paint));
    return h;
}

bool RoadNetwork::Tells(int car,Place& at) const
{
    if(car<0 || car>=int(cars.size()) || cars[size_t(car)].loose) return false;
    const State& s=states[size_t(car)]; if(s.path<0 || s.back>0.) return false;
    at.path=s.path; at.next=paths[size_t(s.path)].from<0?(s.conn>=0 && paths[size_t(s.conn)].from==s.path?s.conn:s.next):-1;
    at.s=s.s; at.speed=cars[size_t(car)].p.speed; at.e=s.e; at.slope=s.slope;
    at.honks=cars[size_t(car)].honk>0.; at.winks=s.wink>0.;
    return true;
}

bool RoadNetwork::Stands(const Place& at,Pose& where) const
{
    if(at.path<0 || at.path>=int(paths.size()) || !(at.s>=0.)) return false;
    const Path& p=paths[size_t(at.path)]; if(at.s>p.length+.1) return false;
    const Spot q=At(p,std::min(at.s,p.length));
    where={q.x-std::sin(q.yaw)*at.e,q.y+std::cos(q.yaw)*at.e,q.z,Straight(q.yaw+std::atan(at.slope)),q.pitch,0.,at.speed,0.};
    return true;
}

int RoadNetwork::Turn(int path,int nth) const { return path<0 || path>=int(paths.size()) || nth<0 || nth>=paths[size_t(path)].choices?-1:paths[size_t(path)].ways+nth; }
int RoadNetwork::Nth(int path,int next) const { return path<0 || path>=int(paths.size()) || next<paths[size_t(path)].ways || next>=paths[size_t(path)].ways+paths[size_t(path)].choices?-1:next-paths[size_t(path)].ways; }

// Further along its way.
void RoadNetwork::Rolls(Place& at,double far) const
{
    at.s=std::max(0.,at.s+far);
    for(int k=0;k<8;k++) {
        const Path& p=paths[size_t(at.path)]; if(at.s<p.length) return;
        if(p.from>=0) { at.s-=p.length; at.path=p.into; at.next=-1; }
        else if(at.next>=0) { at.s-=p.length; at.path=at.next; at.next=-1; }
        else { at.s=p.length-.001; return; }
    }
}

// How far that place is ahead of him along the road (behind him: below zero), and which turn leads there.
bool RoadNetwork::Reach(int car,const Place& at,double& gap,int& way) const
{
    const State& s=states[size_t(car)]; if(s.path<0) return false;
    const Path &p=paths[size_t(s.path)],&q=paths[size_t(at.path)]; const double left=p.length-s.s;
    way=-1;
    if(at.path==s.path) { gap=at.s-s.s; way=at.next; return true; }
    if(p.from<0) {
        if(q.from==s.path) { gap=left+at.s; way=at.path; return true; }
        if(q.from<0) for(int k=0;k<p.choices;k++) if(paths[size_t(p.ways+k)].into==at.path) { gap=left+paths[size_t(p.ways+k)].length+at.s; way=p.ways+k; return true; }
        if(q.from>=0 && q.into==s.path) { gap=at.s-q.length-s.s; return true; }
        if(q.from<0) for(int k=0;k<q.choices;k++) if(paths[size_t(q.ways+k)].into==s.path) { gap=at.s-q.length-paths[size_t(q.ways+k)].length-s.s; return true; }
        return false;
    }
    if(p.into==at.path) { gap=left+at.s; return true; }
    if(q.from==p.into) { gap=left+paths[size_t(p.into)].length+at.s; return true; }
    if(p.from==at.path) { gap=at.s-q.length-s.s; return true; }
    return false;
}

// Into that place, from wherever he was. `steers`: he can be seen, and drives over to it.
bool RoadNetwork::Puts(int car,const Place& at,bool steers)
{
    const Path& to=paths[size_t(at.path)]; Driver& c=cars[size_t(car)]; State& s=states[size_t(car)];
    const double half=HalfLength(c.type);
    // Somebody who thinks for himself stands there: not through him.
    for(int j=to.tail;j>=0;j=states[size_t(j)].ahead) if(j!=car && !Guided(j) && std::abs(states[size_t(j)].s-at.s)<half+HalfLength(cars[size_t(j)].type)+1.) { inWay=j; return false; }
    const Pose from=c.p;
    Release(car); Unlink(car);
    s.acc=s.room=s.bow=0.; s.e=s.goal=at.e; s.slope=at.slope; s.shift=0; s.next=s.conn=-1; s.asked=-1.;
    s.still=s.stand=s.ready=s.reverse=s.courtesy=s.back=0.; s.strays=s.waits=s.over=s.jam=s.able=s.wide=s.about=false; s.extra=s.hold=0.; s.mind=3.; s.tier=1;
    s.thought=s.moved=clock;
    Link(car,at.path,at.s);
    if(to.from>=0) { s.next=at.path; Grant(car); } else s.next=at.next>=0?at.next:Choose(car);
    if(steers) { s.start=from; s.back=SteerTime; }
    else if(Pose p;Stands(at,p)) { c.p=p; s.height=p.z; s.sprung=Sway{}; c.lean=c.dive=c.heave=0.; }
    c.p.speed=at.speed;
    return true;
}

bool RoadNetwork::Heeds(int car,const Place& told,double late,bool leaps)
{
    inWay=-1;
    // It comes over the line: every number is looked at.
    if(car<0 || car>=int(cars.size()) || told.path<0 || told.path>=int(paths.size()) || !(std::abs(told.s)<1e5) || !(std::abs(told.speed)<60.) || !(std::abs(told.e)<12.) || !(std::abs(told.slope)<3.) || !(late>=0.) || late>3.) return false;
    Driver& c=cars[size_t(car)]; State& s=states[size_t(car)];
    if(c.loose || s.path<0) return false;
    const bool minds=Before(car); if(minds && !leaps) { if(Guided(car)) Frees(car); return false; }      // unseen he may still go to where he belongs
    if(guests.size()!=cars.size()) guests.assign(cars.size(),{});
    Guest& g=guests[size_t(car)];
    Place at=told; const Path& to=paths[size_t(at.path)];
    at.s=std::clamp(at.s,0.,to.length-.001);
    if(at.next>=int(paths.size()) || at.next<0 || to.from>=0 || paths[size_t(at.next)].from!=at.path) at.next=-1;
    Rolls(at,at.speed*late);
    const auto with=[&] { g.at=at; g.until=clock+Silent; return true; };
    double gap=0.; int way=-1;
    if(Reach(car,at,gap,way)) {
        if(std::abs(gap)<(Guided(car)?3.*Reaches:Reaches)) { if(!minds) return with(); if(Guided(car)) Frees(car); return false; }
    } else if(const Path& p=paths[size_t(s.path)]; p.from<0 && p.beside==at.path && std::abs(s.s/p.length-at.s/paths[size_t(at.path)].length)*p.length<Reaches && !minds) {
        // He has changed lanes over there. The place beside him is not at the same share of its length in a bend.
        const Path& q=paths[size_t(at.path)]; const double e=s.e-(q.offset-p.offset); double t=s.s/p.length*q.length; const Spot mine=At(p,s.s);
        for(int k=0;k<3;k++) { const Spot there=At(q,t); t=std::clamp(t+(mine.x-there.x)*std::cos(there.yaw)+(mine.y-there.y)*std::sin(there.yaw),.01,q.length-.01); }
        const int into=at.path;
        Release(car); Unlink(car); s.e=e; s.shift=0; s.asked=-1.; s.strays=true; Link(car,into,t); s.next=at.next>=0?at.next:Choose(car);
        return with();
    }
    // Somewhere else altogether: he turned round there, or he was never the same. Unseen he is there at once; close by he drives over.
    if(leaps && Puts(car,at,false)) return with();
    if(Pose p;Guided(car) && Stands(at,p) && std::hypot(p.x-c.p.x,p.y-c.p.y)<16. && std::abs(p.z-c.p.z)<2. && Puts(car,at,true)) return with();
    g.until=0.;
    return false;
}

bool RoadNetwork::Lands(int car,const Place& at)
{
    if(car<0 || car>=int(cars.size()) || !cars[size_t(car)].loose || at.path<0 || at.path>=int(paths.size()) || !(at.s>=0.) || at.s>=paths[size_t(at.path)].length || guests.size()!=cars.size()) return false;
    Pose p; if(!Stands(at,p) || std::hypot(p.x-cars[size_t(car)].p.x,p.y-cars[size_t(car)].p.y)>30.) return false;
    if(!Puts(car,at,true)) return false;
    cars[size_t(car)].loose=false; adrift.erase(std::remove(adrift.begin(),adrift.end(),car),adrift.end());
    guests[size_t(car)]={clock+Silent,at};
    return true;
}

// It was knocked over by a friend, and over there it drives again and has just steered into its lane: here it does so too, just as fast.
// Return() wants more room than that, as if it came out of the verge.
bool RoadNetwork::Slips(int car,double speed)
{
    if(car<0 || car>=int(cars.size()) || !cars[size_t(car)].loose) return false;
    const Pose& c=cars[size_t(car)].p; Place at; double best=3.2; at.speed=std::clamp(speed,0.,14.);
    for(int k=0;k<int(paths.size());++k) {
        const Path& p=paths[size_t(k)]; if(p.from>=0 || c.x<p.x0-4. || c.x>p.x1+4. || c.y<p.y0-4. || c.y>p.y1+4. || (cars[size_t(car)].type==Body::Bus && !p.coach)) continue;
        const int n=std::max(2,int(p.length));
        for(int i=0;i<=n;i++) {
            const Spot q=At(p,p.length*i/n); if(std::abs(q.z-c.z)>2.5 || std::cos(q.yaw-c.yaw)<.6) continue;
            if(const double d=std::hypot(q.x-c.x,q.y-c.y); d<best) { best=d; at.path=k; at.s=p.length*i/n; }
        }
    }
    if(at.path<0 || !Puts(car,at,true)) return false;
    cars[size_t(car)].loose=false; adrift.erase(std::remove(adrift.begin(),adrift.end(),car),adrift.end());
    return true;
}

void RoadNetwork::Frees(int car)
{
    if(size_t(car)>=guests.size()) return;
    guests[size_t(car)].until=0.;
    // So close before a crossing that he could not stop any more: then it is his.
    State& s=states[size_t(car)];
    if(cars[size_t(car)].loose || s.path<0 || paths[size_t(s.path)].from>=0 || s.next<0 || s.conn>=0) return;
    const double v=cars[size_t(car)].p.speed;
    if(paths[size_t(s.path)].length-s.s<v*v/9.) Grant(car);
}

void RoadNetwork::Away(int car,double x,double y,double least)
{
    Driver& c=cars[size_t(car)]; State& s=states[size_t(car)]; if(c.loose) return;
    const int n=int(paths.size()),first=int(Random()*n);
    for(int k=0;k<n;k++) {
        const int id=(first+k*37)%n; const Path& p=paths[size_t(id)];
        if(p.from>=0 || (c.type==Body::Bus && !p.coach) || p.busy>=p.want+1. || (shut>=0 && p.city==shut)) continue;
        const Spot q=At(p,p.length*.5);
        if(std::hypot(q.x-x,q.y-y)<least || !Room(car,id,p.length*.5)) continue;
        Release(car); Unlink(car);
        if(!Insert(car,id,p.length*.5)) continue;      // there is room: that was just asked
        c.p={q.x,q.y,q.z,Straight(q.yaw),q.pitch,0.,q.speed*.7,0.}; s.sprung=Sway{}; s.height=q.z;
        c.brake=c.lean=c.dive=c.heave=c.honk=c.flash=c.waiting=0.;
        return;
    }
}

// Whoever drives towards him minds him himself, at once: what the other game knows of him is a moment old, and nobody ever drives over him.
bool RoadNetwork::Before(int car) const
{
    // And whoever comes up behind somebody who thinks for himself does so too, in time to brake.
    if(const State& me=states[size_t(car)]; me.path>=0) {
        const Path& p0=paths[size_t(me.path)]; const int on=p0.from<0?me.next:p0.into; double base=0.; int j=me.ahead; if(j<0 && on>=0) { j=paths[size_t(on)].tail; base=p0.length; }
        if(j>=0 && !Guided(j)) { const double u=cars[size_t(car)].p.speed,w=std::max(0.,cars[size_t(j)].p.speed),room=base+states[size_t(j)].s-me.s-HalfLength(cars[size_t(car)].type)-HalfLength(cars[size_t(j)].type); if(room<std::max(0.,u*u-w*w)/8.+1.+.3*u) return true; }
    }
    if(!afoot || things.empty() || !things[0].him) return false;
    const Thing& h=things[0]; const Pose& p=cars[size_t(car)].p; const double dx=h.x-p.x,dy=h.y-p.y; if(std::abs(dx)>70. || std::abs(dy)>70. || std::abs(h.z-p.z)>3.5) return false;
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),v=std::max(0.,p.speed),half=HalfLength(cars[size_t(car)].type),along=dx*c+dy*s-half-h.halfL,side=std::abs(dy*c-dx*s)-HalfWidth(cars[size_t(car)].type);
    return along>-half*2. && along<v*1.6+(h.foot?5.:9.) && side<(h.foot?3.2:h.halfW+.8);
}

// Whoever is led keeps its place among all others who are led. But somebody who thinks for himself may stand on the crossing it comes to.
double RoadNetwork::Clear(int car) const
{
    const Driver& c=cars[size_t(car)]; const double ca=std::cos(c.p.yaw),sa=std::sin(c.p.yaw),half=HalfLength(c.type),wide=HalfWidth(c.type),v=std::max(0.,c.p.speed); double room=1e9;
    for(int i:lone) {
        const Driver& o=cars[size_t(i)]; if(i==car || o.loose || (Guided(i) && !guests[size_t(i)].held)) continue;
        const double dx=o.p.x-c.p.x,dy=o.p.y-c.p.y; if(std::abs(dx)>30. || std::abs(dy)>30. || std::abs(o.p.z-c.p.z)>2.) continue;
        const double turn=o.p.yaw-c.p.yaw,cb=std::cos(turn),sb=std::abs(std::sin(turn)),l=HalfLength(o.type)*std::abs(cb)+HalfWidth(o.type)*sb,w=HalfLength(o.type)*sb+HalfWidth(o.type)*std::abs(cb);
        const double along=dx*ca+dy*sa,side=std::abs(dy*ca-dx*sa); if(along<=0. || side>wide+w+.15) continue;
        const double free=along-half-l; if(free<-2. || free>v*1.4+4. || (cb>.7 && o.p.speed>v+.5)) continue;
        room=std::min(room,std::max(0.,free-1.));
    }
    return room;
}

// One picture along with the car over there.
void RoadNetwork::Guide(int car,double dt)
{
    State& s=states[size_t(car)]; Driver& c=cars[size_t(car)]; Place& at=guests[size_t(car)].at;
    const double fast=at.speed; Rolls(at,fast*dt);
    double gap=0.; int way=-1; s.room=1e9;
    if(!Reach(car,at,gap,way) || std::abs(gap)>4.*Reaches || Before(car)) { Frees(car); return; }
    if(way>=0) s.next=way;
    guests[size_t(car)].held=gap>2.2;                          // somebody stands before it here who does not over there: whoever comes behind it minds that
    // Just as fast, and a little faster or slower for as long as it is not beside itself.
    const double was=c.p.speed,want=fast+std::clamp(gap*2.5,-6.,6.);
    double v=was+std::clamp(want-was,-18.*dt,12.*dt);
    if(!lone.empty() && v>0.) if(const double room=Clear(car); room<1e8) v=std::min(v,std::max(was-11.*dt,std::sqrt(2.*7.*room)));
    if(fast>=0. && v<0.) v=std::min(0.,was+3.*dt);
    double travel=.5*(was+v)*dt;
    s.thought=s.moved=clock; s.tier=std::hypot(c.p.x-scene.last.x,c.p.y-scene.last.y)<850.?1:2;
    s.acc+=((dt>0.?(v-was)/dt:0.)-s.acc)*(1.-std::exp(-dt*7.));
    s.still=v<.2?s.still+dt:0.;
    const double k=1.-std::exp(-dt*7.);
    s.e+=(at.e-s.e)*k; s.slope+=(at.slope-s.slope)*k; s.bow=0.; s.goal=at.e;
    s.s=std::max(0.,s.s+travel); s.trip+=travel; c.p.speed=v;
    if(const Path& p=paths[size_t(s.path)]; p.from<0 && s.next>=0 && p.length-s.s<3. && s.conn!=s.next) { Release(car); Grant(car); }
    for(int n=0;n<6 && s.s>=paths[size_t(s.path)].length;n++) {
        const Path& p=paths[size_t(s.path)]; const double rest=s.s-p.length;
        if(p.from<0) {
            if(s.next<0) { s.s=p.length-.001; c.p.speed=0.; break; }
            if(s.conn!=s.next) { Release(car); Grant(car); }
            const int turn=s.next; Unlink(car); Link(car,turn,rest);
        } else {
            const int into=p.into; Unlink(car); Link(car,into,rest);
            paths[size_t(into)].booked=paths[size_t(into)].booked-s.booked<.01?0.:paths[size_t(into)].booked-s.booked; s.booked=0.; s.next=-1; s.asked=-1.; s.wide=false; s.extra=0.;
        }
    }
    if(s.conn>=0 && s.booked<=0. && s.s>HalfLength(c.type)+.4) Release(car);
    if(paths[size_t(s.path)].from<0 && s.next<0) s.next=at.path==s.path && at.next>=0?at.next:Choose(car);
    Show(car,dt,travel);
    c.indicate=paths[size_t(s.path)].from>=0?paths[size_t(s.path)].turn:s.next>=0 && paths[size_t(s.next)].turn && paths[size_t(s.path)].length-s.s<std::max(34.,v*3.6)?paths[size_t(s.next)].turn:std::abs(at.e-s.e)>.6?std::copysign(1.,at.e-s.e):0.;
    c.mood=Mood::Calm; c.waiting=0.;
    if(at.honks && c.honk<=0.) c.honk=.45;
    if(at.winks && s.wink<=0.) s.wink=.9;
    at.honks=at.winks=false;
}
}
