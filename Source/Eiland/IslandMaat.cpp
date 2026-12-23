#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
double Sq(double v) { return v*v; }
double Turned(double a) { return std::remainder(a,2.*3.14159265358979); }
}

Helper::Toy Helper::ToyOf(const Model& m)
{
    if((m.trick==Trick::Hose && m.kind==Kind::Car) || (m.wagen && m.wagen->hose[1]>0.)) return Toy::Jet;
    return Toy::Ball;
}

Helper::Point Helper::Nozzle(const Model& m) { if(m.wagen && m.wagen->hose[1]>0.) return {m.wagen->hose[0],0.,m.wagen->hose[1]}; return {m.beacon[0]-.55,0.,m.beacon[2]+.42}; }

// A press lasts long enough to be in six packets, and there is always a moment between two of them.
Helper::Ask Helper::Press(const Control& c,double yaw,double pitch,double dt)
{
    const bool down[2]={c.horn,c.jump};
    Ask out; out.yaw=Turned(yaw); out.pitch=std::clamp(pitch,-1.2,1.2);
    for(int i=0;i<2;i++) {
        hold[i]=std::max(0.,hold[i]-dt); low[i]=std::max(0.,low[i]-dt);
        if(down[i] && hold[i]<=0. && low[i]<=0.) { hold[i]=.21; low[i]=.31; }
        if(hold[i]>0.) out.bits=(unsigned char)(out.bits|(1u<<i));
    }
    if(c.go>.3) out.bits=(unsigned char)(out.bits|Work);
    return out;
}

void Helper::Hear(int who,const Ask& ask)
{
    if(who<0 || who>=Most) return;
    are[size_t(who)]=ask.bits; silent[size_t(who)]=0.; here[size_t(who)]=.6;
}

void Helper::Mix(const Game& g,Control& c,double dt)
{
    since+=dt; hopped=std::max(0.,hopped-dt); horned=std::max(0.,horned-dt);
    for(int i=0;i<Most;i++) {
        const size_t k=size_t(i);
        silent[k]+=dt; if(silent[k]>.6) are[k]=0;
        here[k]=std::max(0.,here[k]-dt);
        const unsigned char now=are[k],fresh=(unsigned char)(now&~were[k]);
        were[k]=now;
        if(!fresh || g.active==Foot) continue;
        const bool aloft=g.Flying() && g.airborne;
        // In the air the same button is a roll: one now and then is a joke for both of them, ten in a row is not.
        if((fresh&Horn) && horned<=0.) { c.horn=true; horned=aloft && g.Ride().trick!=Trick::Hose?7.:.3; pressed=i; since=0.; what=Horn; }
        // A hop, never a somersault: whoever steers must not lose his way by it.
        if((fresh&Hop) && hopped<=0. && g.Driving() && !g.airborne && !g.Ride().shifts && std::abs(g.Player().speed)<26.) {
            c.jump=true; hopped=2.2; pressed=i; since=0.; what=Hop;
        }
    }
}

Helper::Point Helper::Target(const Game& g,const Point& eye,double yaw,double pitch,double skip,double reach)
{
    const double c=std::cos(pitch); const Point way{std::cos(yaw)*c,std::sin(yaw)*c,std::sin(pitch)};
    double d=skip;
    for(;d<reach;d+=.35+d*.02) {
        const Point p=eye+way*d;
        if(p.z<=g.Floor(p.x,p.y,p.z+.6) || g.Obstructed(p.x,p.y,p.z,.05,.1)) break;
    }
    return eye+way*std::min(d,reach);
}

void Helper::Toward(const Point& from,const Point& goal,double& yaw,double& pitch)
{
    const Point d=goal-from;
    yaw=std::atan2(d.y,d.x); pitch=std::atan2(d.z,std::max(.01,std::hypot(d.x,d.y)));
}

double Helper::Steep(double far,double up,double speed,double falls)
{
    const double v=speed*speed, d=std::max(.5,far), under=v*v-falls*(falls*d*d+2.*up*v);
    return under<=0.?std::atan2(v,falls*d):std::atan2(v-std::sqrt(under),falls*d);
}

void Helper::Aim(int who,const Point& from,double yaw,double pitch,double vx,double vy)
{
    if(!std::isfinite(from.x+from.y+from.z+yaw+pitch+vx+vy)) return;
    Jet& j=jets[size_t(who<0 || who>=Most?Most:who)];
    if(!j.on) { j.grown=0.; j.age=-1.; }
    j.on=j.told=true; j.from=from; j.yaw=Turned(yaw); j.pitch=std::clamp(pitch,-1.2,1.1); j.vx=vx; j.vy=vy;
}

void Helper::Step(Game& g,double dt)
{
    soaked=std::max(0.,soaked-dt*.45); arm=std::max(0.,arm-dt);
    for(size_t i=0;i<jets.size();i++) {
        Jet& j=jets[i];
        if(!j.told) j.on=false;
        j.told=false;
        if(!j.on) continue;
        // It comes down where he points, near by and far away: the barrel finds out how steep that is, and never jerks.
        Point p=Target(g,j.from,j.yaw,j.pitch,.6);
        // A fire that he nearly points at is what he means.
        const double cp=std::cos(j.pitch); const Point way{std::cos(j.yaw)*cp,std::sin(j.yaw)*cp,std::sin(j.pitch)};
        double near=1.e9;
        for(const Blaze& f:g.fires) if(f.heat>0.) {
            const Point to{f.x-j.from.x,f.y-j.from.y,f.z+.7-j.from.z}; const double along=body::Dot(to,way), off=body::Size(to-way*along);
            if(along>1. && along<62. && off<1.8+along*.06 && along<near && along<body::Size(p-j.from)+9.) { near=along; p={f.x,f.y,f.z+.3}; }
        }
        const double steep=std::clamp(Steep(std::hypot(p.x-j.from.x,p.y-j.from.y),p.z-j.from.z,Speed,Falls),-1.2,1.1);
        j.lift+=(steep-j.lift)*(j.age<0.?1.:1.-std::exp(-dt*14.));
        j.age=std::max(0.,j.age);
        j.go={j.vx+std::cos(j.yaw)*std::cos(j.lift)*Speed,j.vy+std::sin(j.yaw)*std::cos(j.lift)*Speed,std::sin(j.lift)*Speed};
        Rain(g,int(i),j,dt);
    }
}

void Helper::Rain(Game& g,int who,Jet& j,double dt)
{
    j.age+=dt; j.grown+=dt; j.laugh=std::max(0.,j.laugh-dt); j.wets=false;
    const bool his=who==Most;
    const Pose me=g.Player();
    const double tall=g.active==Foot?1.3:std::min(3.,g.Ride().width*.9), wide=g.active==Foot?.7:g.Ride().length*.42;
    // Along the arc until it meets something.
    constexpr double Beat=.05;
    double t=0.; bool lands=false;
    Point at=j.from;
    while(t<std::min(2.8,j.grown)) {
        t+=Beat;
        const Point p{j.from.x+j.go.x*t,j.from.y+j.go.y*t,j.from.z+j.go.z*t-.5*Falls*t*t};
        at=p;
        if(!his && Sq(p.x-me.x)+Sq(p.y-me.y)<wide*wide && p.z>me.z-.2 && p.z<me.z+tall) { soaked=std::min(1.,soaked+dt*4.); j.wets=true; lands=true; break; }
        if(t<.12) continue;
        if(p.z<=g.Floor(p.x,p.y,p.z+1.)) { at.z=g.Floor(p.x,p.y,p.z+1.); lands=true; break; }
        if(g.Obstructed(p.x,p.y,p.z,.05,.1)) { lands=true; break; }
    }
    j.to=at; j.flight=t;
    if(!lands) return;
    // Fires: aimed by hand it is quicker than the engine does it by itself.
    for(int i=0;i<int(g.fires.size());i++) {
        Blaze& f=g.fires[size_t(i)];
        if(f.heat<=0. || Sq(f.x-at.x)+Sq(f.y-at.y)>Sq(3.4) || std::abs(f.z-at.z)>6.) continue;
        j.wets=true; f.heat-=dt/1.7;
        if(f.heat>0.) continue;
        const bool called=i==g.callFire;
        f.heat=called?-1.e9:-45.;
        if(!called) { g.Announce(Toast::Fire,0); g.sound=Cue::Cheer; }
    }
    // Whatever is loose rolls and slides away before it.
    const double v=std::max(1.,std::hypot(j.go.x,j.go.y)), hx=j.go.x/v, hy=j.go.y/v;
    int hit[12]; int hits=0;
    g.bodies.Near(at.x,at.y,1.6,[&](int k) { if(hits<12) hit[hits++]=k; });
    for(int n=0;n<hits;n++) {
        const int k=hit[n]; body::Body& b=g.bodies.bodies[size_t(k)];
        if(b.inv<=0. || b.mover || Sq(b.x.x-at.x)+Sq(b.x.y-at.y)>Sq(b.reach+.9) || std::abs(b.x.z-at.z)>b.reach+1.2) continue;
        if(!b.awake) g.bodies.Wake(k);
        const double push=std::min(b.mass*17.,.9)*dt;
        b.Push(b.x,{hx*push,hy*push,push*.12}); b.touched=true; j.wets=true;
    }
    for(Yule::Snowman& m:g.kerst.men) if(m.hat<0. && g.kerst.Stands(m) && Sq(m.x-at.x)+Sq(m.y-at.y)<Sq(1.3) && std::abs(m.z-at.z)<2.6) {
        m.wobble=1.; m.push=std::atan2(hy,hx); m.hat=0.; g.kerst.hats++; j.wets=true;
    }
    // Who stands there gets a shower and laughs.
    if(j.laugh<=0. && g.kerst.someone) {
        const int one=g.kerst.someone(at.x,at.y,at.z+.9,1.7);
        if(one>=0) { j.laugh=1.6; j.wets=true; g.kerst.laughs++; g.kerst.amused=one; g.kerst.amusedX=at.x; g.kerst.amusedY=at.y; g.kerst.amusedZ=at.z+1.; }
    }
}

bool Helper::Throw(Game& g,const Point& from,const Point& goal,double vx,double vy,double vz)
{
    if(arm>0. || g.kerst.balls.size()>30) return false;
    double yaw=0.,pitch=0.; Toward(from,goal,yaw,pitch);
    const double speed=17., up=std::clamp(Steep(std::hypot(goal.x-from.x,goal.y-from.y),goal.z-from.z,speed,9.8),-1.2,.9), c=std::cos(up);
    g.kerst.balls.push_back({from.x,from.y,from.z,vx+std::cos(yaw)*c*speed,vy+std::sin(yaw)*c*speed,vz+std::sin(up)*speed,0.,0});
    thrown++; arm=.42;
    return true;
}
}
