// The great lamps that he aims himself: see IslandSchijn.h.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace { constexpr double PI_=3.141592653589793; double Turn(double a) { return std::remainder(a,2.*PI_); } }

const Schijn::Foot_ Schijn::Feet[Lamps]={
    {RocketX-124.,RocketY+27.,Ground,-.30},{RocketX-106.,RocketY+36.,Ground,-.55},       // on the lawn beside the avenue: together for two
    {PierX+20.,98.,3.,-1.2},{at::VX(420.),at::VY(60.),3.,-2.6},{1485.,240.,3.,-2.9},{RigX+22.,RigY+8.,RigDeck,.4}};

Schijn::V Schijn::Way(int i) const { const Lamp& l=lamps[size_t(i)]; const double c=std::cos(l.pitch); return {std::cos(l.yaw)*c,std::sin(l.yaw)*c,std::sin(l.pitch)}; }
Schijn::V Schijn::From(int i) const { const V d=Way(i); const Foot_& f=Feet[i]; return {f.x+d.x*.8,f.y+d.y*.8,f.z+Axle+d.z*.8}; }
bool Schijn::Paints(int i) const { return lamps[size_t(i)].lit>.02 && lamps[size_t(i)].pitch>.30; }
double Schijn::Far(int i) const { const double s=std::sin(lamps[size_t(i)].pitch); return s>.28?std::min(800.,(Cloud-Feet[i].z-Axle)/s):800.; }     // so far that the lamps of the airfield and the marina reach each other
Schijn::V Schijn::Sky(int i) const { const V d=Way(i),f=From(i); const double r=Far(i); return {f.x+d.x*r,f.y+d.y*r,f.z+d.z*r}; }
Schijn::V Schijn::Stands(int i) const { const Lamp& l=lamps[size_t(i)]; const Foot_& f=Feet[i]; return {f.x-std::cos(l.yaw)*Behind,f.y-std::sin(l.yaw)*Behind,f.z+Step_}; }

void Schijn::Stand(Game& g)
{
    for(const Foot_& f:Feet) { g.walls.push_back({f.x,f.y,1.95,1.95,f.z+Step_,f.z-.3,true}); g.walls.push_back({f.x,f.y,.62,.62,f.z+2.2,f.z-.1}); }
}

int Schijn::Near(const Game& g) const
{
    if(gone || g.active!=Foot || g.airborne || g.Swimming()) return -1;
    const Pose& p=g.fleet[size_t(Foot)];
    for(int i=0;i<Lamps;i++) if(const Foot_& f=Feet[i];std::hypot(p.x-f.x,p.y-f.y)<Reach && std::abs(p.z-f.z)<.8 && !lamps[size_t(i)].guest) return i;
    return -1;
}

void Schijn::Say_(Werf& w,int i,int kind) const { const Lamp& l=lamps[size_t(i)]; w.told.push_back({kind,i|l.picture<<3|int(mine==i)<<6,l.yaw,l.pitch,l.left,0.}); }

bool Schijn::Use(Game& g,Werf& w)
{
    const int i=Near(g); if(i<0) return false;
    Lamp& l=lamps[size_t(i)]; mine=i; since=0.; held=1; wait=.35;
    if(l.left<=0.) { l.slide=0.; l.shown=0.; Tell(Say::On,From(i),l.picture,true); }
    l.left=Burns; l.his=true; Say_(w,i,Lights); return true;
}
void Schijn::Leave(Game& g,Werf& w,Pose& p)
{
    const int i=mine; if(i<0) return;
    const V s=Stands(i); mine=-1; since=0.; lamps[size_t(i)].left=Burns; Say_(w,i,Lights); p.x=s.x; p.y=s.y; p.z=g.Floor(s.x,s.y,s.z+.4); p.yaw=lamps[size_t(i)].yaw;
}

void Schijn::Hear(int kind,int which,double a,double b,double c)
{
    const int i=which&7,picture=which>>3&7; if((kind!=Aims && kind!=Lights) || which<0 || i>=Lamps || !std::isfinite(a+b+c) || i==mine) return;
    Lamp& l=lamps[size_t(i)]; const bool was=l.left>0.,flows=was && kind==Aims && l.heard<.4;
    // How fast it turns over there: between two messages it goes on like that.
    const double gap=std::clamp(l.heard,.05,.4),to=std::clamp(b,Low,High); const double fy=flows?std::clamp(Turn(a-l.saidYaw)/gap,-1.5,1.5):0.,fp=flows?std::clamp((to-l.saidPitch)/gap,-1.,1.):0.; l.fastYaw=flows?l.fastYaw+(fy-l.fastYaw)*.6:0.; l.fastPitch=flows?l.fastPitch+(fp-l.fastPitch)*.6:0.; l.heard=0.; l.saidYaw=Turn(a); l.saidPitch=to;
    l.toYaw=Turn(a+l.fastYaw*.08); l.toPitch=std::clamp(to+l.fastPitch*.08,Low,High); l.left=std::clamp(c,0.,Burns); l.guest=(which>>6&1)!=0; l.his=false;
    if(!was) { l.yaw=l.toYaw; l.pitch=l.toPitch; l.slide=0.; l.shown=0.; l.picture=picture; Tell(Say::On,From(i),picture); }
    else if(picture!=l.picture) { l.picture=picture; l.slide=0.; l.shown=0.; Tell(Say::Slide,From(i),picture); }
}
void Schijn::Greets(const Game& g,Werf& w) const { for(int i=0;i<Lamps;i++) if(const Lamp& l=lamps[size_t(i)];l.left>1. && (i==mine || (l.his && !l.guest) || (!l.guest && g.words.Leads()))) Say_(w,i,Lights); }

void Schijn::Step(Game& g,Werf& w,const Control& c,double dt)
{
    since+=dt; keys=0.;
    if(mine>=0 && w.on!=Werf::Beam) { const int i=mine; mine=-1; Say_(w,i,Lights); }      // something else took him away from it
    for(int i=0;i<Lamps;i++) {
        Lamp& l=lamps[size_t(i)]; l.slide+=dt;
        if(i==mine) {
            l.guest=false; l.left=Burns; keys=c.steer; const double k=std::min(1.,dt*15.); l.yaw=Turn(l.yaw+Turn(c.viewYaw-l.yaw)*k); l.pitch+=(std::clamp(c.viewPitch+.05,Low,High)-l.pitch)*k; l.toYaw=l.yaw; l.toPitch=l.pitch;
            // Every push puts another glass before the lamp; backwards goes back.
            const bool next=c.go>.5 || c.jump || c.boost,back=c.brake>.5 && !next; const int way=next?1:back?-1:0; wait-=dt;
            if(way && (held!=way || wait<=0.)) { l.picture=(l.picture+(next?1:Pictures-1))%Pictures; l.slide=0.; l.shown=0.; wait=.55; ++changes; Tell(Say::Slide,From(i),l.picture,true); told=0.; }
            held=way; if((told-=dt)<=0.) { told=.1; Say_(w,i,Aims); }
        } else {
            l.heard+=dt; if(l.guest && l.heard<.16) { l.toYaw=Turn(l.toYaw+l.fastYaw*dt); l.toPitch=std::clamp(l.toPitch+l.fastPitch*dt,Low,High); }
            const double k=1.-std::exp(-dt*13.); l.yaw=Turn(l.yaw+Turn(l.toYaw-l.yaw)*k); l.pitch+=(l.toPitch-l.pitch)*k; if(l.left>0. && (l.left-=dt)<=0.) { l.left=0.; l.guest=false; }
            if(l.guest && l.left<Burns-12.) l.guest=false;                               // nothing heard any more: whoever stood there is gone
        }
        l.lit+=((l.left>0.?1.:0.)-l.lit)*(1.-std::exp(-dt*(l.left>0.?7.:1.2))); if(l.lit<.004 && l.left<=0.) l.lit=0.;
        const bool there=Paints(i); l.shown=there && l.slide>.16?std::min(1.,l.shown+dt*2.6):std::max(0.,l.shown-dt*4.);
    }
    // Two pictures that find each other; they stay together until they are clearly apart.
    int a=-1,b=-1; double least=Close*(one>=0?1.35:1.);
    for(int i=0;i<Lamps;i++) for(int j=i+1;j<Lamps;j++) if(Paints(i) && Paints(j) && lamps[size_t(i)].shown>.5 && lamps[size_t(j)].shown>.5) {
        const V p=Sky(i),q=Sky(j); const double d=std::hypot(std::hypot(p.x-q.x,p.y-q.y),p.z-q.z)-(i==one && j==two?6.:0.); if(d<least) { least=d; a=i; b=j; } }
    if(a!=one || b!=two) { one=a; two=b; together=0.; } else if(a>=0) {
        const double was=together; together+=dt; if(was<.35 && together>=.35) { const V p=Sky(a),q=Sky(b); ++meets; Tell(Say::Meet,{(p.x+q.x)*.5,(p.y+q.y)*.5,(p.z+q.z)*.5},meets,a==mine || b==mine); } }
    // Who stands in the light.
    for(int who=0;who<=Friends;who++) {
        double& t=bathes[size_t(who)]; bool in=false,his=false; V at;
        if(who==Friends) { const Pose& p=g.Player(); at={p.x,p.y,p.z+.8}; } else if(who<int(w.others.size())) at={w.others[size_t(who)].x,w.others[size_t(who)].y,w.others[size_t(who)].z+.8}; else { t=-1.; continue; }
        for(int i=0;i<Lamps && !in;i++) {
            if(lamps[size_t(i)].lit<.3 || (who==Friends && i==mine)) continue;
            const V f=From(i),d=Way(i); const double x=at.x-f.x,y=at.y-f.y,z=at.z-f.z,l=x*d.x+y*d.y+z*d.z; if(l<4. || l>Far(i)) continue;
            const double off=std::sqrt(std::max(0.,x*x+y*y+z*z-l*l)); if(off<1.4+l*Wide+(t>=0.?.8:0.)) { in=true; his=i==mine; }
        }
        if(in) { if(t<0.) { t=0.; ++caught; Tell(Say::Catch,at,who,his || who==Friends); } else t+=dt; } else if(t>=0.) t=-1.;
    }
}
}
