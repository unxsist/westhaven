// A liana to swing on (natuur-zuid). He runs into one, or reaches one in the air, and hangs on by himself: away he goes, over the stream. W makes it higher, A and D
// turn it aside, and space (or E) lets go: he flies on as fast as he was going, and the next liana catches him. No engine here. The hooks are in IslandRooms.inl (Carried).
#include "IslandSim.h"
#include "IslandInner.h"
#include <algorithm>
#include <cmath>
namespace island
{
bool Game::GrabVine(int i)
{
    Chute& r=chutes[size_t(i)]; const Waypoint top=r.line[1]; Pose& p=fleet[Foot]; const double end=top.z-r.rope;
    if(std::hypot(p.x-top.x,p.y-top.y)>(airborne?1.55:1.) || p.z<end-1.9 || p.z>end+2.8) return false;
    if(i==vineLast && time-vineOff<1.3 && time>=vineOff) return false;            // he has only just let go of this one
    // It goes the way he came, and never slower than a good push.
    const double fast=std::max(std::abs(p.speed),3.4),fx=std::cos(p.yaw),fy=std::sin(p.yaw);
    r.line[0]={top.x-fx,top.y-fy,end}; r.line[2]={top.x+fx,top.y+fy,end};
    riding=i; ridden=0.; rideSpeed=fast/r.rope; rideBack=false; swung=0.; rideFrom=p; leant=true; airborne=false; p.vz=0.; motion.landing=0.;
    sound=Cue::Lift;
    return true;
}

void Game::Vine(const Control& c,double dt)
{
    Pose& p=fleet[Foot]; Chute& r=chutes[size_t(riding)]; const Waypoint bar=r.line[1]; const double rope=r.rope;
    double way=std::atan2(r.line[2].y-r.line[0].y,r.line[2].x-r.line[0].x);
    swung+=dt;
    // Up it goes by itself, and higher when he leans into it. It swings as slowly as a rope this long does.
    const double pull=2.*9.81/rope,high=std::sqrt(rideSpeed*rideSpeed+pull*(1.-std::cos(ridden))),goal=std::sqrt(pull*(1.-std::cos(c.go>.2?.84:.62)));
    rideSpeed-=9.81/rope*std::sin(ridden)*dt;
    if(std::abs(rideSpeed)>.03) rideSpeed+=std::copysign(std::clamp((goal-high)*.45,-.3,.3),rideSpeed)*dt;
    ridden=std::clamp(ridden+rideSpeed*dt,-1.05,1.05);
    way=Wrap(way+std::clamp(c.steer,-1.,1.)*.75*inner::Ease(swung/.6)*dt); const double fx=std::cos(way),fy=std::sin(way);
    r.line[0]={bar.x-fx,bar.y-fy,bar.z-rope}; r.line[2]={bar.x+fx,bar.y+fy,bar.z-rope};
    const double in=inner::Ease(swung/.45),s=std::sin(ridden),k=std::cos(ridden);
    Pose to=p; to.x=rideFrom.x+(bar.x+fx*s*rope-rideFrom.x)*in; to.y=rideFrom.y+(bar.y+fy*s*rope-rideFrom.y)*in; to.z=rideFrom.z+(bar.z-k*rope-rideFrom.z)*in;
    // Something in the way: he puts his feet against it and goes back.
    if(swung>.5 && Obstructed(to.x,to.y,to.z+.35,.25,1.)) { ridden-=rideSpeed*dt; rideSpeed*=-.55; to.x=p.x; to.y=p.y; to.z=p.z; }
    p.x=to.x; p.y=to.y; p.z=std::max(to.z,Terrain(to.x,to.y)+.04);
    p.yaw=Wrap(p.yaw+Wrap(way-p.yaw)*(1.-std::exp(-dt*8.))); p.pitch=ridden*in; p.speed=p.vz=0.;
    motion.gait=Approach(motion.gait,0.,dt*12.); motion.lean=Approach(motion.lean,0.,dt*4.);
    const bool wants=c.jump || c.use,again=wants && !leant; leant=wants;
    if(swung<.35 || !again) return;
    vineLast=lastRide=riding; vineOff=time; riding=-1; p.pitch=0.; airborne=true;
    const double v=rideSpeed*rope; p.speed=std::clamp(v*k,2.2,9.5); p.vz=std::max(0.,v*s)+2.6; p.yaw=way;
    sound=Cue::Lift;
}
}
