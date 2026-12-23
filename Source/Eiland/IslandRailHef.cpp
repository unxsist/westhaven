#include "IslandSim.h"
#include "IslandRailHef.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace railhef                                    // names of its own: the game puts several files into one parcel for the compiler
{
constexpr double Half=3.14159265358979;
// Its ground: beside the building of Containerhaven, on the square behind the platform.
struct Yard { double x=0.,y=0.,z=0.,yaw=0.; };
const Yard& Ground_()
{
    static const Yard yard=[] {
        Yard y; const Station* st=&Stations()[0];
        for(const Station& one:Stations()) if(!std::strcmp(one.id,"containerhaven")) st=&one;
        const RailPoint r=RailAt(st->at+23.); const double out=st->side*14.6;
        y.x=r.x-std::sin(r.yaw)*out; y.y=r.y+std::cos(r.yaw)*out; y.yaw=r.yaw;
        y.z=Terrain(y.x,y.y);
        return y;
    }();
    return yard;
}
double Ease(double was,double want,double most) { return was<want?std::min(want,was+most):std::max(want,was-most); }
}

Heftruck::Heftruck()
{
    for(int i=0;i<Crates;i++) { pile[0][size_t(i)]=int8_t(i); pile[1][size_t(i)]=-1; }
}

int Heftruck::Count(int stack) const { int n=0; for(int8_t c:pile[size_t(stack)]) n+=c>=0; return n; }

Pose Heftruck::Stack(int which)
{
    const auto& g=railhef::Ground_(); const double d=which?Apart:0.;
    Pose p; p.x=g.x+d*std::cos(g.yaw); p.y=g.y+d*std::sin(g.yaw); p.z=Terrain(p.x,p.y); p.yaw=g.yaw;
    return p;
}

Pose Heftruck::At() const
{
    const auto& g=railhef::Ground_();
    Pose p; p.x=g.x+along*std::cos(g.yaw); p.y=g.y+along*std::sin(g.yaw); p.z=Terrain(p.x,p.y); p.yaw=g.yaw+turn; p.speed=speed;
    return p;
}

Pose Heftruck::Crate(int which) const
{
    if(which==holds) { Pose p=At(); p.x+=Reach*std::cos(p.yaw); p.y+=Reach*std::sin(p.yaw); p.z+=fork; return p; }
    for(int s=0;s<2;s++) for(int i=0;i<Crates;i++) if(pile[size_t(s)][size_t(i)]==which) { Pose p=Stack(s); p.z+=i*High; return p; }
    return Stack(0);
}

bool Heftruck::Solid(double x,double y,double z,double radius,const Pose* before) const
{
    const auto& g=railhef::Ground_();
    if(std::abs(x-g.x)>40. || std::abs(y-g.y)>40. || z<g.z-1.2 || z>g.z+3.4) return false;
    const auto in=[&](const Pose& p,double front,double back,double half,double top,double px,double py) {
        if(z>p.z+top) return false;
        const double dx=px-p.x,dy=py-p.y,u=dx*std::cos(p.yaw)+dy*std::sin(p.yaw),v=std::abs(dy*std::cos(p.yaw)-dx*std::sin(p.yaw));
        return u<front+radius && u>-back-radius && v<half+radius;
    };
    const auto shut=[&](const Pose& p,double front,double back,double half,double top) {
        return in(p,front,back,half,top,x,y) && !(before && in(p,front,back,half,top,before->x,before->y));        // whoever is in it already may get out
    };
    if(shut(At(),holds>=0?Reach+.6:1.75,1.25,.62,2.1)) return true;
    for(int s=0;s<2;s++) if(const int n=Count(s)) if(shut(Stack(s),.6,.6,.6,n*High)) return true;
    return false;
}

bool Heftruck::Free(const Game& g,double way) const
{
    const Pose p=At(); const double c=std::cos(p.yaw),d=std::sin(p.yaw);
    const auto near=[&](double x,double y,double z,double more) {
        if(std::abs(z-p.z)>3.) return false;
        const double dx=x-p.x,dy=y-p.y,u=dx*c+dy*d,v=std::abs(dy*c-dx*d);
        if(way==0.) return std::hypot(dx,dy)<3.1+more;
        return v<1.5+more && u*way>0. && u*way<(way>0.?5.2:4.2)+more;
    };
    if(g.rail.aboard<0 && near(g.Player().x,g.Player().y,g.Player().z,g.active==Foot?0.:g.Ride().length*.5)) return false;
    if(g.words.on) for(const auto& f:g.company.all) if(f.here && near(f.x,f.y,f.z,f.rides?2.:0.)) return false;
    for(int v=1;v<VehicleCount;v++) if(g.present[v] && v!=int(g.active) && near(g.fleet[v].x,g.fleet[v].y,g.fleet[v].z,1.4)) return false;
    return !near(g.pet.x,g.pet.y,g.pet.z,0.);
}

// Along its line to that place: it pulls up and brakes gently.
bool Heftruck::Roll(const Game& g,double to,double top,double dt)
{
    const double left=to-along, face=std::cos(turn)>0.?1.:-1., way=left*face>0.?1.:-1.;         // forward or back
    waits=!Free(g,way);
    const double want=waits?0.:std::min(top,std::sqrt(2.*.7*std::max(0.,std::abs(left)-.004))+.03)*way;
    speed=railhef::Ease(speed,want,dt*(waits?4.5:std::abs(want)<std::abs(speed)?1.6:.9));
    const double step=speed*face*dt;
    if(std::abs(step)>=std::abs(left) || std::abs(left)<.006) { if(!waits) { along=to; speed=0.; return true; } }
    else along+=step;
    return false;
}

bool Heftruck::Hoist(double to,double dt)
{
    speed=0.; waits=false; fork=railhef::Ease(fork,to,dt*.5);
    return fork==to;
}

void Heftruck::Step(const Game& g,double dt)
{
    // Far away nobody sees it: it stands still.
    const auto& yard=railhef::Ground_();
    if(std::hypot(g.Player().x-yard.x,g.Player().y-yard.y)>260.) return;
    waited=waits?waited+dt:0.;
    if(waits && waited-dt<.7 && waited>=.7) ++hoots;
    if(waits && std::fmod(waited,7.)<dt && waited>1. && waited<30.) ++hoots;
    if(pause>0.) { pause-=dt; return; }
    const int to=1-from; const auto place=[](int stack,double away) { return stack?Apart-away:away; };
    const double source=(Count(from)-(holds>=0?0:1))*High, goal=Count(to)*High;                    // the foot of the crate it takes, and where it comes
    bool done=false;
    switch(stage) {
    case Aim: done=Hoist(source,dt); break;
    case In: done=Roll(g,place(from,Reach),.75,dt); break;
    case Pick:
        if(holds<0) { const int n=Count(from)-1; holds=pile[size_t(from)][size_t(n)]; pile[size_t(from)][size_t(n)]=-1; }
        done=Hoist(Count(from)*High+.16,dt); break;
    case Out: case Back: done=Roll(g,place(stage==Out?from:to,Clear),.85,dt); break;
    case Tuck: done=Hoist(.24,dt); break;
    case Fold: done=Hoist(.10,dt); break;
    case Spin: {
        // Round on the spot, always the same way: its back wheels steer.
        speed=0.; waits=!Free(g,0.); if(waits) break;
        const bool first=holds>=0; const int look=first?to:from; const double want=look?2.*railhef::Half:railhef::Half, left=want-turn;
        const double way=std::min(1.25*dt,std::max(.10*dt,std::sqrt(2.*.9*std::max(0.,left))*dt)); turn=std::min(want,turn+way);
        if(turn>=want) { if(turn>railhef::Half*1.5) turn=0.; done=true; }
        break;
    }
    case Ride: done=Roll(g,place(holds>=0?to:from,Clear),2.3,dt); break;
    case Rise: done=Hoist(goal+.16,dt); break;
    case Set: done=Roll(g,place(to,Reach),.6,dt); break;
    case Put: done=Hoist(goal,dt); if(done) { pile[size_t(to)][size_t(Count(to))]=int8_t(holds); holds=-1; ++thuds; } break;
    }
    if(!done) return;
    pause=.35;
    switch(stage) {
    case Fold:                                       // empty: the next one, or, when they are all over, the same way back
        if(Count(from)==0) { from=1-from; stage=Aim; pause=3.5; } else stage=Spin;
        break;
    case Spin: stage=Ride; break;
    case Ride: stage=holds>=0?Rise:Aim; break;
    default: stage=Stage(int(stage)+1); break;
    }
}
}
