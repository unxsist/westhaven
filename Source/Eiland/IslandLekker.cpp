#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
double Lekker::Gravity(int n) { constexpr double left[]={1.,.62,.45,.34,.27,.22}; return left[std::min(5,std::max(0,n))]; }
double Lekker::Falls(int n) { constexpr double most[]={99.,7.,5.2,4.,3.2,2.6}; return most[std::min(5,std::max(0,n))]; }
double Lekker::Bend(double k) const { return k*std::sqrt(std::max(0.,k)); }

int Lekker::Balloons(const Game& g) const { return g.fair.treats.holds==Treats::Balloon?1+more:0; }

void Lekker::Fall(const Game& g,double& vz,double dt) const
{
    const int n=Balloons(g);
    const double pull=16.*Gravity(n);
    if(n && vz>0.) vz=std::min(vz,std::sqrt(2.*pull*14.));             // never higher than a tall house
    vz-=dt*pull;
    if(n) { const double most=-Falls(n); if(vz<most) vz=std::min(most,vz+dt*40.); }
}

bool Lekker::Use(Game& g,const char* nook)
{
    if(!std::strcmp(nook,"ijswinkel")) { g.fair.treats.Give(Treats::Cornet); return true; }
    if(!std::strcmp(nook,"speelgoed") || !std::strcmp(nook,"ballonnen")) { g.fair.treats.Give(Treats::Balloon); return true; }
    if(!std::strcmp(nook,"sapbar")) { if(drinks<0.) { drinks=0.; ++sips; } return true; }
    return false;
}

void Lekker::Free(double x,double y,double z,int shade)
{
    Loose* oldest=&loose[0];
    for(Loose& b:loose) { if(b.age<0.) { oldest=&b; break; } if(b.age>oldest->age) oldest=&b; }
    *oldest={x+(Rand()-.5)*.5,y+(Rand()-.5)*.5,z+1.9+Rand()*.3,0.,shade}; ++freed;
}

// The top scoop goes its own way.
void Lekker::Topple(Game& g)
{
    if(scoops<=0) return;
    const Pose& p=g.fleet[Foot];
    Drop* free=&drops[0]; for(Drop& d:drops) { if(d.age<0.) { free=&d; break; } if(d.age>free->age) free=&d; }
    const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    *free=Drop{}; free->x=p.x+c*.30-s*.19+leanX; free->y=p.y+s*.30+c*.19+leanY; free->z=p.z+.72+Above+scoops*Scoop;
    free->vx=p.speed*c*.6+leanVX*.7; free->vy=p.speed*s*.6+leanVY*.7; free->vz=1.6+Rand()*.8; free->age=0.; free->taste=tastes[size_t(scoops-1)];
    --scoops; ++fell; quiet=std::min(quiet,4.);
}

void Lekker::Step(Game& g,double dt)
{
    Treats& t=g.fair.treats; const Pose& p=g.fleet[Foot];
    if(dt<=0.) return;
    // ---- What he was given since the last time: the same again is more of it, something else puts it away.
    if(!known) { gifts=t.gifts; held=int(t.holds); wasX=p.x; wasY=p.y; known=true; }
    if(t.gifts!=gifts) {
        const bool again=int(t.holds)==held;
        if(t.holds==Treats::Cornet) {
            if(!again) scoops=0;
            else if(scoops<MostScoops) { tastes[size_t(scoops++)]=t.gifts%8; leanVX+=(Rand()-.5)*.8; leanVY+=(Rand()-.5)*.8; if(scoops==MostScoops) ++towers; }
            else for(int k=0;k<4;k++) Topple(g);                          // one too many: there it goes
            ++stacked; quiet=0.; t.left=1.;
        } else if(t.holds==Treats::Balloon) {
            if(!again) more=0;
            else if(more<MostBalloons-1) { ++more; if(more==MostBalloons-1) ++bunches; }
            else { for(int k=0;k<=more;k++) Free(p.x,p.y,p.z,t.shade+k); more=0; }       // all of them up into the sky, and a new one in his hand
            kept=0.;
        }
        gifts=t.gifts;
    }
    if(int(t.holds)!=held) { if(t.holds!=Treats::Cornet) scoops=0; if(held==Treats::Balloon && more) for(int k=1;k<=more;k++) Free(p.x,p.y,p.z,t.shade+k); if(t.holds!=Treats::Balloon) more=0; held=int(t.holds); }
    const bool foot=g.active==Foot && g.riding<0 && !g.swim;
    // ---- The tower sways with every change of his pace, and with every bend.
    const double jump=std::hypot(p.x-wasX,p.y-wasY);
    double vx=jump<2.?(p.x-wasX)/dt:0.,vy=jump<2.?(p.y-wasY)/dt:0.;
    const double soft=1.-std::exp(-dt*14.); vx=wasVX+(vx-wasVX)*soft; vy=wasVY+(vy-wasVY)*soft;
    if(scoops>0) {
        const double full=double(scoops)/MostScoops, ax=(vx-wasVX)/dt, ay=(vy-wasVY)/dt;
        const double stiff=52.-30.*full, damp=2.7;
        for(int k=0;k<2;k++) {
            double& at=k?leanY:leanX; double& v=k?leanVY:leanVX;
            v+=(-stiff*at-damp*v-(k?ay:ax)*(.10+.95*full))*dt; at+=v*dt;
        }
        const double far=std::hypot(leanX,leanY), most=.26+.46*full;
        if(far>most) { if(scoops>1 || far>most*1.6) Topple(g); leanX*=.82; leanY*=.82; leanVX*=-.35; leanVY*=-.35; }
        quiet+=dt; t.left=1.;
        if(quiet>14. && foot && !g.airborne) { quiet=9.5; --scoops; ++licks; }                       // he eats it from the top down
    } else { leanX=leanY=leanVX=leanVY=0.; }
    wasX=p.x; wasY=p.y; wasVX=vx; wasVY=vy;
    for(Drop& d:drops) if(d.age>=0.) {
        d.age+=dt; if(d.age>9.) { d.age=-1.; continue; }
        if(d.lies) continue;
        d.vz-=9.81*dt; d.x+=d.vx*dt; d.y+=d.vy*dt; d.z+=d.vz*dt;
        const double floor=g.Floor(d.x,d.y,d.z+.6);
        if(d.z<=floor+.02) { d.z=floor+.02; d.lies=true; ++splats; }
    }
    // ---- Balloons stay with him for a good while; then one after the other wants to see the sky.
    if(more>0) { kept+=dt; if(kept>95.) { kept=83.; Free(p.x,p.y,p.z,t.shade+more); --more; } }
    for(Loose& b:loose) if(b.age>=0.) { b.age+=dt; b.z+=dt*std::min(2.4,.6+b.age*1.4); b.x+=dt*.5*std::sin(b.age*1.3+b.shade); b.y+=dt*.5*std::cos(b.age*1.1+b.shade*2.); if(b.age>14.) b.age=-1.; }
    // ---- Juice: three gulps, a moment of nothing at all, and then.
    burped+=dt; fizz=std::max(0.,fizz-dt);
    if(drinks>=0.) {
        const double was=drinks; drinks+=dt;
        if(was<1.55 && drinks>=1.55) {
            big=burped<14.?std::min(2,big+1):0; ++burps; burped=0.; fizz=6.+3.*big;
            Pose& me=g.fleet[Foot];
            if(const int n=Balloons(g);n>0 && foot && !g.towing) { me.vz=std::max(me.vz,2.6+1.1*n+1.2*big); g.airborne=true; me.z+=.02; }
        }
        if(drinks>2.1) drinks=-1.;
    }
}
}
