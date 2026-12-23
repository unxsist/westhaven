#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace kussen
{
constexpr double Tau=6.283185307179586;
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
// Where the two penguins stand: in his room, and on the promenade of his ship before his own cabin.
constexpr double Home[3]={10.2,19.2,5.},Deck[3]={-6.6,6.6,9.};
}
using namespace kussen;

void Kussen::Ready(Game& g)
{
    if(g.spots.size()<20) return;                                  // the house is not there yet
    pops[0].x=HomeX+Home[0]; pops[0].y=HomeY+Home[1]; pops[0].z=HomeZ+Home[2]; pops[0].turn=-2.4;
    pops[1].x=LinerX+Deck[0]; pops[1].y=LinerY+Deck[1]; pops[1].z=Deck[2]; pops[1].turn=.6; pops[1].deck=true;
    ready=true;
}

bool Kussen::Begin(Game& g,const char* nook)
{
    if(std::strcmp(nook,"kussens")) return false;
    holds=!holds; swing=-1.; rest=0.; row=0; empty=0.;
    if(holds) { g.fair.treats.holds=Treats::Nothing; fromX=g.fleet[Foot].x; fromY=g.fleet[Foot].y; }
    return true;
}

void Kussen::Keys(Game& g,Control& c)
{
    if(!holds) return;
    const Pose& p=g.fleet[Foot];
    // It stays indoors: on the stairs and in the hall he still has it, in the car and in the water he has not.
    if(g.active!=Foot || g.riding>=0 || g.swim || g.throne>0. || g.reading.on || g.space.Busy() || g.fair.Busy() || g.fair.treats.holds!=Treats::Nothing || std::hypot(p.x-fromX,p.y-fromY)>60.) { Drop(); return; }
    if(c.jump && swing<0. && empty<=0.) { swing=0.; ++swings; }
    else if(c.jump && swing>=0. && swing<Long*.75) c.jump=false;             // one hop to a swing
}

void Kussen::Knock(int pop,double dx,double dy,double hard)
{
    if(pop<0 || pop>=int(pops.size())) return;
    Pop& q=pops[size_t(pop)]; const double d=std::max(1.e-6,std::hypot(dx,dy));
    q.vx+=dx/d*4.3*hard; q.vy+=dy/d*4.3*hard; q.spin+=(q.knocks&1?-1.:1.)*3.2*hard; q.hard=hard; ++q.knocks; ++q.mine;
}

void Kussen::Heard(int pop,double ax,double ay,double vx,double vy,double turn,double spin)
{
    if(pop<0 || pop>=int(pops.size())) return;
    Pop& q=pops[size_t(pop)]; q.ax=std::clamp(ax,-1.28,1.28); q.ay=std::clamp(ay,-1.28,1.28); q.vx=std::clamp(vx,-12.,12.); q.vy=std::clamp(vy,-12.,12.); q.turn=turn; q.spin=std::clamp(spin,-20.,20.);
    q.hard=std::min(1.5,std::hypot(q.vx,q.vy)/4.3); ++q.knocks;
}

// The pillow comes down.
void Kussen::Blow(Game& g)
{
    const Pose& p=g.fleet[Foot]; const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    blowX=p.x+c*.95; blowY=p.y+s*.95; blowZ=p.z+.75; blowYaw=p.yaw; ++blows;
    // From a jump it is harder, and the longer the row, the harder.
    power=.85+(g.airborne?.25:0.)+.07*std::min(row,7);
    bool on=false;
    for(int i=0;i<int(pops.size());i++) {
        const Pop& q=pops[size_t(i)]; const double dx=q.x-p.x,dy=q.y-p.y,d=std::hypot(dx,dy);
        if(d>Reach || std::fabs(q.z-p.z)>1.7 || (d>.5 && std::fabs(Turned(std::atan2(dy,dx)-p.yaw))>1.15)) continue;
        Knock(i,dx+c*.4,dy+s*.4,power); on=true;
    }
    if(on) { ++hits; ++row; rest=0.; }
    if(row>=int(Burst)) { row=0; ++bursts; empty=1.7; }
}

bool Kussen::Struck(Game& g,double x,double y,double z,double yaw,double hard)
{
    Pose& p=g.fleet[Foot];
    if(g.active!=Foot || g.riding>=0 || g.Playing() || g.swim || g.throne>0. || reel<.55) return false;
    if(std::hypot(p.x-x,p.y-y)>1.05 || std::fabs(p.z+.75-z)>1.3) return false;
    hard=std::clamp(hard,.5,1.7);
    reel=0.; ++struck; pushX=std::cos(yaw)*3.6*hard; pushY=std::sin(yaw)*3.6*hard; way=struck&1?1.:-1.;
    if(!g.airborne) { p.vz=2.1+.7*hard; p.z+=.02; g.airborne=true; } else p.vz=std::max(p.vz,1.6);
    return true;
}

void Kussen::Around(Game& g,double dt)
{
    if(!ready) Ready(g);
    if(dt<=0. || !ready) return;
    Pose& p=g.fleet[Foot];
    const bool foot=g.active==Foot && g.riding<0 && !g.swim;
    // ---- His own swing.
    rest+=dt; if(rest>2.6) row=0;
    empty=std::max(0.,empty-dt);
    if(swing>=0.) {
        const double was=swing; swing+=dt;
        if(!holds) swing=-1.;
        else { if(was<Strikes && swing>=Strikes) Blow(g); if(swing>=Long) swing=-1.; }
    }
    // ---- He was hit: a step or two back, never into or through anything.
    reel+=dt;
    if(reel<.5 && foot) {
        const double left=1.-reel/.5,nx=p.x+pushX*left*dt,ny=p.y+pushY*left*dt;
        if(!g.Obstructed(nx,ny,p.z+.1,.34,1.1) && g.Floor(nx,ny,p.z+.4)>p.z-1.2) { p.x=nx; p.y=ny; } else pushX=pushY=0.;
    }
    // ---- The penguins: heavy below, so they always come back.
    for(int i=0;i<int(pops.size());i++) {
        Pop& q=pops[size_t(i)];
        if(std::hypot(p.x-q.x,p.y-q.y)>60.) { q.ax=q.ay=q.vx=q.vy=q.spin=0.; continue; }
        const double lean=std::hypot(q.ax,q.ay),pull=lean>1.e-6?std::sin(lean)/lean:1.;
        q.vx-=(27.*pull*q.ax+.62*q.vx)*dt; q.vy-=(27.*pull*q.ay+.62*q.vy)*dt; q.ax+=q.vx*dt; q.ay+=q.vy*dt;
        q.turn=Turned(q.turn+q.spin*dt); q.spin*=std::exp(-dt*.9);
        const double far=std::hypot(q.ax,q.ay),most=1.28;
        if(far>most) {          // flat on the floor, and up again
            const double ux=q.ax/far,uy=q.ay/far,out=q.vx*ux+q.vy*uy; q.ax=ux*most; q.ay=uy*most;
            if(out>0.) { q.vx-=ux*out*1.45; q.vy-=uy*out*1.45; q.hard=std::min(1.6,out/4.); ++q.floors; }
        }
        q.near=std::max(0.,q.near-dt);
        if(!foot) continue;
        // He walks into it, or lands on its head.
        const double bx=q.x+Round*q.ax,by=q.y+Round*q.ay,dx=p.x-bx,dy=p.y-by,d=std::max(1.e-4,std::hypot(dx,dy)),up=p.z-q.z;
        if(g.airborne && p.vz<0. && up>.55 && up<Tall+.1 && d<.62) { p.vz=5.4; ++q.bounces; Knock(i,-dx,-dy,.55); q.near=.3; continue; }
        constexpr double Room=.36+.27;
        if(d<Room && up>-.5 && up<Tall*.8) {
            if(q.near<=0. && p.speed>.6 && (std::cos(p.yaw)*dx+std::sin(p.yaw)*dy)<0.) { Knock(i,-dx,-dy,std::min(1.,.16*p.speed)); q.near=.45; }
            const double nx=bx+dx/d*Room,ny=by+dy/d*Room;
            if(!g.Obstructed(nx,ny,p.z+.1,.30,1.1)) { p.x=nx; p.y=ny; }
        }
        // His dog rubs past it.
        if(q.near<=0. && g.pet.Visible()) { const Pose o=g.pet.World(g); if(std::hypot(o.x-bx,o.y-by)<.55 && std::fabs(o.z-q.z)<1.) { Knock(i,bx-o.x,by-o.y,.28); q.near=.8; } }
    }
}
}
