#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace slaap
{
double Soft(double a,double b,double v) { const double k=std::min(1.,std::max(0.,(v-a)/(b-a))); return k*k*(3.-2.*k); }
constexpr double West=3.141592653589793;
// The beds as they are drawn (Tools/house/bedroom.py and samen.py, Tools/ship/speel.py). In his room the picture shows the other bed as well.
constexpr Slaap::Place Places[Slaap::Beds]={
    {HomeX+2.72,HomeY+14.60,HomeZ+5.58, HomeX+2.75,HomeY+14.65,HomeZ+6.42,West-.62,-.34,3.5, HomeX+2.35,HomeY+15.05,HomeZ+7.12,1.},
    {HomeX+2.72,HomeY+20.75,HomeZ+5.58, HomeX+2.75,HomeY+20.65,HomeZ+6.42,West+.46,-.34,3.5, HomeX+2.35,HomeY+20.35,HomeZ+7.12,1.},
    {LinerX-22.13,LinerY-5.02,9.65, LinerX-21.55,LinerY-4.85,10.28,-West*.5-.42,-.20,2.7, LinerX-21.30,LinerY-4.15,10.88,.62},
    {LinerX-22.13,LinerY-5.02,11.05, LinerX-21.55,LinerY-4.85,11.50,-West*.5-.42,-.17,2.7, LinerX-21.30,LinerY-4.15,12.02,.58}};
}
using namespace slaap;

const Slaap::Place& Slaap::Bed(int which) { return Places[std::min(Beds-1,std::max(0,which))]; }
double Slaap::Dark() const { return !On()?0.:Soft(Dims,Night-.25,at)*(1.-Soft(Night+.15,Wakes-.1,at)); }
double Slaap::Lids() const { return !On()?0.:Soft(Shuts-.9,Shuts,at)*(1.-Soft(Night+.45,Night+.9,at)); }
double Slaap::Dream() const { return !On()?0.:Soft(Dreams,Dreams+1.1,at)*(1.-Soft(Dims-.3,Dims+.6,at)); }

bool Slaap::Begin(Game& g,const char* nook)
{
    if(std::strcmp(nook,"bed") || On() || g.active!=Foot) return false;
    const Pose& me=g.fleet[Foot]; double best=4.;
    for(int i=0;i<Beds;i++) { const Place& b=Places[i]; const double d=std::hypot(b.x-me.x,b.y-me.y); if(std::fabs(b.z-me.z)<1.6 && d<best) { best=d; bed=i; } }
    if(!On()) return false;
    bool across=false;
    if(const int other=bed<2?1-bed:5-bed; taken[bed] && !taken[other]) { bed=other; across=true; }
    const Place& b=Places[bed];
    // Where he gets up again: in front of the bed, where he stood; out of the middle of the bed, or in the other one: where its E is.
    fromX=me.x; fromY=me.y; fromZ=me.z; fromYaw=me.yaw;
    if(across || me.z>b.z-.3) for(const Spot3& s:g.spots) if(!std::strcmp(s.id,"bed") && std::hypot(s.x-b.x,s.y-b.y)<3. && std::fabs(s.z-b.z)<1.5) { fromX=s.x; fromY=s.y; fromZ=s.z; fromYaw=s.yaw; }
    at=turn=goal=wish=0.; use=jump=early=false; ++lies;
    Pose to{}; to.x=b.x; to.y=b.y; to.z=b.z; to.yaw=0.;
    g.hoistFrom=me; g.hoistTo=to; g.hoist=g.hoistTime=.6+.06*std::max(0.,std::hypot(me.x-b.x,me.y-b.y)-2.); g.hoistArc=.5;
    g.swim=g.airborne=false;
    return true;
}

bool Slaap::Beside(const Game& g,int which,double& x,double& y,double& z,double& yaw)
{
    if(which<0 || which>=Beds) return false;
    const Place& b=Places[which];
    for(const Spot3& s:g.spots) if(!std::strcmp(s.id,"bed") && std::hypot(s.x-b.x,s.y-b.y)<3. && std::fabs(s.z-b.z)<2.4) { x=s.x; y=s.y; z=s.z; yaw=s.yaw; return true; }
    return false;
}

bool Slaap::Wake(Game& g,int which)
{
    if(On() || g.active!=Foot || g.riding>=0 || which<0 || which>=Beds || taken[which] || !Beside(g,which,fromX,fromY,fromZ,fromYaw)) return false;
    const Place& b=Places[which]; Pose& me=g.fleet[Foot];
    bed=which; at=Night; early=true; ++earlies; turn=goal=wish=0.; use=jump=false;
    me.x=b.x; me.y=b.y; me.z=b.z; me.yaw=me.speed=me.vz=me.pitch=me.bank=0.; g.hoist=0.; g.swim=g.airborne=false; g.feetX=me.x; g.feetY=me.y;
    return true;
}

void Slaap::Keys(Game& g,Control& c)
{
    if(!On()) return;
    const Pose& me=g.fleet[Foot]; const Place& b=Places[bed];
    // Taken somewhere else, or into something: then he does not lie there any more.
    if(g.active!=Foot || g.riding>=0 || g.swim || (g.hoist<=0. && (std::hypot(me.x-b.x,me.y-b.y)>4.5 || std::fabs(me.z-b.z)>3.))) { bed=-1; return; }
    use=use || (c.use && at>.4); jump=jump || (c.jump && at>.2);
    c.use=c.jump=c.boost=c.build=c.horn=false;
}

// Out of bed with a leap, to where he came from.
void Slaap::Up(Game& g,double high)
{
    Pose& me=g.fleet[Foot]; Pose to{}; to.x=fromX; to.y=fromY; to.z=fromZ; to.yaw=fromYaw+West;
    bed=-1; use=jump=early=false; ++ups;
    me.pitch=me.bank=me.speed=me.vz=0.; g.motion.lean=0.;
    g.hoistFrom=me; g.hoistTo=to; g.hoist=g.hoistTime=.62; g.hoistArc=high;
}

bool Slaap::Step(Game& g,const Control& c,double dt)
{
    if(!On()) return false;
    const Place& b=Places[bed]; Pose& me=g.fleet[Foot];
    const double was=at; at+=early?dt*.36:dt;                              // that morning goes slowly: first the light, then his eyes, then up
    if(early && (use || jump || std::fabs(c.go-c.brake)>.5)) { Up(g,.95); return true; }
    if(jump) { jump=false; if(at<Dims) at=Dims; }
    if(was<Night && at>=Night) ++mornings;
    // The key that means enough, or walking off for a moment. In the dark that has to wait: then he is awake already.
    wish=std::fabs(c.go-c.brake)>.5 && at>1.?wish+dt:0.;
    if((use || wish>.4) && at<Dims) { Up(g,.45); return true; }
    if(at>=Wakes) { Up(g,.95); return true; }
    use=false;
    if(std::fabs(c.steer)>.5 && at<Dims) { const double to=c.steer>0.?1.:-1.; if(to!=goal) { goal=to; ++wriggles; } }
    turn+=(goal-turn)*(1.-std::exp(-dt*5.));
    me.x=b.x; me.y=b.y; me.z=b.z; me.yaw=0.; me.speed=me.vz=me.pitch=me.bank=0.;
    g.swim=g.airborne=false; g.airTime=0.; g.tide=g.wade=0.; g.motion.gait=0.; g.motion.lean*=std::exp(-dt*8.); g.motion.squat*=std::exp(-dt*8.);
    // The picture stands still beside his bed, and comes a little closer while he dreams.
    Framing& f=g.framing; const double near=Soft(1.,Dims,at);
    f.hold=true; f.x=b.lookX; f.y=b.lookY; f.z=b.lookZ; f.yaw=b.yaw; f.tilt=b.tilt; f.away=b.away-.35*near;
    return true;
}
}
