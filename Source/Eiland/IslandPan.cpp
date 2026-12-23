#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace pan
{
constexpr double Tau=6.283185307179586;
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
}
using namespace pan;

double Pan::Rand() { seed=seed*1664525u+1013904223u; return double(seed>>8)/16777216.; }

void Pan::Mine(const Game& g,double& x,double& y,double& z) const
{
    const Pose& p=g.fleet[Foot]; x=p.x+Out*std::cos(p.yaw); y=p.y+Out*std::sin(p.yaw); z=p.z+High;
}

Pan::Cake* Pan::Free()
{
    for(Cake& c:cakes) if(c.is==Is::Off) return &c;
    for(Cake& c:cakes) if(c.is==Is::Floor) return &c;
    return nullptr;
}

void Pan::Drop() { holds=false; load=sides=0; batter=0.; row=0; }

bool Pan::Begin(Game& g,const char* nook)
{
    if(std::strcmp(nook,"pannenkoek")) return false;
    if(holds) { Drop(); return true; }
    g.fair.treats.holds=Treats::Nothing; g.kussen.Drop();
    holds=true; load=sides=0; row=0; batter=.55; flick=9.; plop=9.; fromX=g.fleet[Foot].x; fromY=g.fleet[Foot].y;
    return true;
}

bool Pan::Aimed(const Game& g) const
{
    if(!mate.here) return false;
    const Pose& p=g.fleet[Foot]; const double dx=mate.x-p.x,dy=mate.y-p.y,d=std::hypot(dx,dy);
    return d>1.3 && d<9. && std::fabs(mate.z-p.z)<2.5 && std::fabs(Turned(std::atan2(dy,dx)-p.yaw))<.55;
}

void Pan::Keys(Game& g,Control& c)
{
    if(!holds) return;
    const Pose& p=g.fleet[Foot];
    // It stays in and about the house; in the car, in the water and with something else in his hand he has put it back.
    if(g.active!=Foot || g.riding>=0 || g.swim || g.throne>0. || g.Playing() || g.space.Busy() || g.fair.Busy() || g.kussen.holds || g.fair.treats.holds!=Treats::Nothing || std::hypot(p.x-fromX,p.y-fromY)>45.) { Drop(); return; }
    if(c.jump && load>0 && flick>.35) { Toss(g); c.jump=false; }           // with nothing in it Space is a jump: he can catch it from the air
}

bool Pan::Serve(Game& g)
{
    const Pose& p=g.fleet[Foot]; const double sx=HomeX+PlateX,sy=HomeY+PlateY; double x,y,z; Mine(g,x,y,z);
    if(std::hypot(p.x-sx,p.y-sy)>9. || std::fabs(p.z-HomeZ)>1.5) return false;
    Cake* one=Free(); if(!one) return false;
    Cake& c=*one; c=Cake{}; c.is=Is::Plate; c.x=c.fromX=x; c.y=c.fromY=y; c.z=c.fromZ=z+.05; c.yaw=p.yaw; c.load=load; c.sides=sides; c.long_=.75+.05*std::hypot(x-sx,y-sy); c.roll=Tau/c.long_; ++served; flick=0.; load=sides=0; batter=.8;
    return true;
}

void Pan::Toss(Game& g)
{
    if(sides>=Done && !Aimed(g) && Serve(g)) return;
    Cake* one=Free(); if(!one) return;
    const Pose& p=g.fleet[Foot]; double x,y,z; Mine(g,x,y,z);
    Cake& c=*one; c=Cake{}; c.is=Is::Air; c.x=x; c.y=y; c.z=z+.05; c.yaw=p.yaw; c.load=load; c.sides=sides; c.fromZ=p.z; ++tosses; flick=0.; atX=x; atY=y; atZ=z;
    if(Aimed(g)) {
        // To the friend, in a high curve.
        const double tx=mate.x,ty=mate.y,tz=mate.z+High,d=std::hypot(tx-x,ty-y),up=std::max(0.,tz-c.z)+.75+.16*d;
        c.vz=std::sqrt(2.*Pull*up); const double took=(c.vz+std::sqrt(std::max(0.,c.vz*c.vz-2.*Pull*(tz-c.z))))/Pull;
        c.vx=(tx-x)/took; c.vy=(ty-y)/took; c.roll=Tau*1.5/took; c.away=true; ++gifts; sent=c;
        load=sides=0; batter=.9; ++row; best=std::max(best,row);
        return;
    }
    // Straight up, higher with every catch in a row, and then never quite straight.
    const double up=row<9?.95+.42*row:row%3==2?4.6:1.3+2.*Rand(),drift=std::min(1.15,.10+.11*row),way=Tau*Rand();
    c.vz=std::sqrt(2.*Pull*up); const double took=2.*c.vz/Pull;
    c.vx=drift/took*std::cos(way); c.vy=drift/took*std::sin(way);
    c.roll=Tau*(.5+std::min(4,row/2))/took;                                // always over onto its other side
    load=sides=0;
}

void Pan::Gift(const Cake& cake,bool mine)
{
    Cake* one=Free(); if(!one) return;
    const auto Fine=[](double a,double most) { return std::isfinite(a) && std::fabs(a)<most; };
    if(!Fine(cake.x,1.e5) || !Fine(cake.y,1.e5) || !Fine(cake.z,1.e4) || !Fine(cake.vx,15.) || !Fine(cake.vy,15.) || !Fine(cake.vz,15.)) return;
    *one=cake; one->is=Is::Air; one->gift=mine; one->away=!mine; one->t=0.; one->load=std::clamp(cake.load,1,Most); one->sides=std::clamp(cake.sides,0,Done); one->flip=0.; one->fromZ=cake.z-High;
    one->roll=Tau*1.5/std::max(.4,2.*cake.vz/Pull);
}

// It comes down in the pan.
void Pan::Lands(Game&,Cake& c)
{
    load=std::min(Most,load+c.load); sides=std::max(sides,c.sides)+1; ++catches; thanks+=c.gift; ++row; best=std::max(best,row); plop=0.; batter=0.; atX=c.x; atY=c.y; atZ=c.z; c.is=Is::Off;
}

void Pan::Around(Game& g,double dt)
{
    if(dt<=0.) return;
    flick+=dt; plop+=dt; chew=std::max(0.,chew-dt);
    const Pose& p=g.fleet[Foot]; double x,y,z; Mine(g,x,y,z);
    const bool foot=g.active==Foot && g.riding<0;
    // ---- New batter, when there is nothing in the pan and nothing of his in the air.
    if(holds && load==0) {
        bool flies=false; for(const Cake& c:cakes) flies|=!c.away && (c.is==Is::Air || c.is==Is::Ceiling || c.is==Is::Head);
        if(!flies) { if(batter<=0.) batter=.7; batter-=dt; if(batter<=0.) { batter=0.; load=1; sides=0; ++pours; plop=0.; } }
    }
    // The higher it goes, the higher the lens looks. It goes by the row and not by the pancake: a picture that nods with every throw makes one seasick.
    if(holds && row>=3 && flick<4. && std::fabs(p.speed)<1.5 && g.framing.share<=0. && !g.framing.hold) { g.framing.x=x; g.framing.y=y; g.framing.z=p.z+1.2+.36*std::min(row,8); g.framing.share=.62; }
    // ---- Three times over: done. It hops to the stack by itself, as long as that is near.
    const double sx=HomeX+PlateX,sy=HomeY+PlateY,sz=HomeZ+PlateZ;
    if(holds && load>0 && sides>=Done && plop>.8 && flick>.35) Serve(g);      // by itself, when he waits
    for(Cake& c:cakes) {
        if(c.is==Is::Off) continue;
        c.t+=dt;
        if(c.is==Is::Plate) {
            const double k=std::min(1.,c.t/c.long_),top=sz+stack*Thick; c.flip+=c.roll*dt;
            c.x=c.fromX+(sx-c.fromX)*k; c.y=c.fromY+(sy-c.fromY)*k; c.z=c.fromZ+(top-c.fromZ)*k+4.*1.05*k*(1.-k);
            if(k>=1.) { atX=sx; atY=sy; atZ=top; stack+=c.load; ++plates; c.is=Is::Off; if(stack>=Full) { stack=0; ++feasts; } }
            continue;
        }
        if(c.is==Is::Ceiling) { if(c.t>1.25) { c.is=Is::Air; c.t=0.; c.vx=c.vy=0.; c.vz=-.05; c.roll=Tau*.5; ++peels; atX=c.x; atY=c.y; atZ=c.z; } continue; }
        if(c.is==Is::Head) {
            // It lies on his head like a cap; then it slides off, into the pan if he has one.
            c.x=p.x; c.y=p.y; c.z=p.z+Crown; c.yaw=p.yaw;
            if(!foot || c.t>2.6) { c.is=Is::Air; c.t=0.; c.vz=1.9; c.vx=(foot?p.speed:0.)*std::cos(p.yaw)+.9*std::cos(p.yaw); c.vy=(foot?p.speed:0.)*std::sin(p.yaw)+.9*std::sin(p.yaw); c.roll=Tau*.5/.8; c.gift=false; }
            continue;
        }
        if(c.is==Is::Floor) { if(c.t>14.) c.is=Is::Off; continue; }
        // ---- In the air.
        const double was=c.z; c.vz-=Pull*dt; if(c.vz<-7.) c.vz=-7.;
        c.flip+=c.roll*dt;
        if(c.away) {      // the friend catches it in his own game; here it is gone when it is there
            c.x+=c.vx*dt; c.y+=c.vy*dt; c.z+=c.vz*dt; if(c.vz<0. && (c.z<c.fromZ+High || c.t>5.)) c.is=Is::Off;
            continue;
        }
        if(c.vz<0. && foot && !g.swim) {
            // The pan pulls it in a little, and a friend's cake finds his head when he has no pan.
            const double tx=holds?x:p.x,ty=holds?y:p.y,tz=holds?z:p.z+Crown,dx=tx-c.x,dy=ty-c.y,d=std::hypot(dx,dy),above=c.z-tz;
            if((holds || c.gift) && above>0. && d<(c.gift?2.6:1.7)) {
                const double left=std::max(.05,(c.vz+std::sqrt(c.vz*c.vz+2.*Pull*above))/Pull),k=std::min(1.,(c.gift?9.:4.4)/std::max(1.e-6,d/left)),ease=1.-std::exp(-dt*14.);
                c.vx+=(dx/left*k-c.vx)*ease; c.vy+=(dy/left*k-c.vy)*ease;
            }
        }
        // When he walks it goes along with him, in a sprint he runs away from it.
        const double along=foot && holds && !c.gift && std::hypot(c.x-x,c.y-y)<3.?p.speed*std::clamp(1.28-.10*std::fabs(p.speed),.50,.96):0.;
        double nx=c.x+(c.vx+along*std::cos(p.yaw))*dt,ny=c.y+(c.vy+along*std::sin(p.yaw))*dt; if(g.Obstructed(nx,ny,c.z-.05,.10,.12)) { nx=c.x; ny=c.y; c.vx*=-.25; c.vy*=-.25; }
        c.x=nx; c.y=ny; c.z+=c.vz*dt;
        if(c.vz>0.) {
            const double roof=g.Roof(c.x,c.y,c.fromZ);           // seen from where it was thrown: near the ceiling Roof no longer sees it
            if(c.z>roof-.03) { c.z=roof-.02; if(c.vz>1.1) { c.is=Is::Ceiling; c.t=0.; c.vx=c.vy=c.vz=0.; ++stuck; atX=c.x; atY=c.y; atZ=c.z; } else c.vz=0.; }
            continue;
        }
        if(foot && holds && was>=z-.02 && c.z<=z+.03 && std::hypot(c.x-x,c.y-y)<.40) { Lands(g,c); continue; }
        if(foot && !g.swim && was>=p.z+Crown-.04 && c.z<=p.z+Crown+.02 && std::hypot(c.x-p.x,c.y-p.y)<.27) { c.is=Is::Head; c.t=0.; ++heads; atX=c.x; atY=c.y; atZ=c.z; continue; }
        const double floor=g.Floor(c.x,c.y,c.z+(c.z>c.fromZ+1.2?-.7:.2));       // high up: not the floor above the ceiling
        if(c.z<=floor+.012 || c.t>12.) { c.z=floor+.012; c.is=c.t>12.?Is::Off:Is::Floor; c.t=0.; c.flip=std::cos(c.flip)>0.?0.:Tau*.5; row=0; ++splats; atX=c.x; atY=c.y; atZ=c.z; }
    }
}

// What lies on the floor is for the dog: it runs to it and it is gone.
bool Pan::Hound(Game& g,Pet& dog,double dt)
{
    if(chew>0.) { dog.mood.wag=1.; dog.mood.happy=1.; dog.mood.sniff=1.; return true; }
    Cake* near=nullptr; double reach=14.;
    for(Cake& c:cakes) if(c.is==Is::Floor && c.t>.35 && std::fabs(c.z-dog.z)<1.) { const double d=std::hypot(c.x-dog.x,c.y-dog.y); if(d<reach) { reach=d; near=&c; } }
    if(!near) return false;
    dog.doing=Pet::Doing::Nothing; dog.Look(near->x,near->y,near->z); dog.mood.wag=1.; dog.mood.alert=.6;
    if(reach<.62) { near->is=Is::Off; ++eaten; atX=near->x; atY=near->y; atZ=near->z; chew=1.1; return true; }
    dog.Walk(g,near->x,near->y,reach>1.5?6.5:3.,dt,false);
    return true;
}
}
