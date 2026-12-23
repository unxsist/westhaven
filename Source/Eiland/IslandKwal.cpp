// The jellyfish on the roof of the terminal: see IslandKwal.h.
#include "IslandKwal.h"
#include "IslandInside.h"
#include "IslandShip.inl"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace { constexpr int Notes[Kwal::Many]={0,2,4,7,9}; }       // whatever comes after whatever, it is a tune

const std::array<Kwal::Bell,Kwal::Many>& Kwal::Bells()
{
    static const std::array<Bell,Many> all=[] {
        std::array<Bell,Many> a{}; size_t n=0;
        for(int i=0;i<ShipInside.softCount && n<a.size();i++) if(const Soft& s=ShipInside.softs[i]; s.kind==0) a[n++]={s.x,s.y,s.top};
        return a;
    }();
    return all;
}

int Kwal::Over(double x,double y)
{
    const auto& all=Bells();
    for(size_t i=0;i<all.size(); i++) if(std::hypot(x-all[i].x,y-all[i].y)<Round) return int(i);
    return -1;
}

void Kwal::Friends(const std::vector<std::array<double,4>>& at)
{
    for(size_t i=1;i<jumpers.size();i++) jumpers[i].seen=-1.;
    for(const auto& a:at) {
        Jumper* seat=nullptr; const int who=int(a[0]);
        for(size_t i=1;i<jumpers.size();i++) if(jumpers[i].who==who) seat=&jumpers[i];
        if(!seat) for(size_t i=1;i<jumpers.size();i++) if(jumpers[i].who<0) { seat=&jumpers[i]; *seat=Jumper{}; seat->z=a[3]; break; }
        if(!seat) continue;
        seat->who=who; seat->x=a[1]; seat->y=a[2]; seat->z=a[3]; seat->seen=1.;
    }
    for(size_t i=1;i<jumpers.size();i++) if(jumpers[i].seen<0.) jumpers[i]=Jumper{};
}

void Kwal::Land(Jumper& j,int bell,double hard)
{
    const auto n=size_t(bell); hard=std::clamp(hard,.15,1.);
    rate[n]+=17.*hard; lit[n]=1.; wave=-1.; quiet=0.;
    const bool fresh=!(j.been&(1u<<bell)); j.been|=1u<<bell; j.lost=0.; j.last=bell;
    hits.push_back({bell,Notes[bell],hard,j.who,fresh});
    if(since<.30 && lastWho!=j.who && lastWho>=0) ++duets;
    since=0.; lastWho=j.who;
    if(j.been==(1u<<Many)-1u) { j.been=0; ++dances; by=j.who; dancing=6.; }
}

void Kwal::Around(Game& g,double dt)
{
    hits.clear(); if(dt<=0.) return;
    clock+=dt; since+=dt; dancing=std::max(0.,dancing-dt);
    const auto& all=Bells(); const Pose& p=g.Player(); Jumper& me=jumpers[0];
    me.who=0; me.x=p.x-ShipInside.x; me.y=p.y-ShipInside.y; me.z=p.z-ShipInside.z;
    // He himself: the simulation says when something soft threw him up.
    if(seen<0) seen=g.bounced;
    if(g.bounced!=seen) {
        seen=g.bounced; const int bell=Over(me.x,me.y);
        if(bell>=0 && g.bouncedOn==0 && std::fabs(me.z-all[size_t(bell)].top)<1.6) Land(me,bell,g.bouncedHard/12.6);
    }
    // The others: up in the air, and then down on one of them.
    bool any=false;
    for(size_t i=0;i<jumpers.size();i++) {
        Jumper& j=jumpers[i]; if(j.who<0) continue;
        const int bell=Over(j.x,j.y); const double high=bell>=0?j.z-all[size_t(bell)].top:9.; any|=bell>=0 && high<9. && high>-.6;
        if(i>0) {
            if(high<9. && high>.45) { j.aloft=true; j.fell=std::max(j.fell,high); }
            else if(j.aloft && bell>=0 && high<.22 && high>-.6) { Land(j,bell,std::sqrt(2.*16.*j.fell)/12.6); j.aloft=false; j.fell=0.; }
            else if(bell<0) j.fell=0.;
        }
        // A round lasts as long as he goes on: a few steps over the roof from one to the next are allowed.
        j.lost+=dt; if(j.lost>5.) { j.been=0; j.last=-1; }
    }
    // They spring back, and when they dance each goes up and down in its turn.
    for(double left=dt;left>1e-9;) {
        const double h=std::min(left,1./240.); left-=h;
        for(size_t i=0;i<deep.size();i++) {
            const double want=dancing>0.?.42*std::sin(clock*7.+double(i)*1.2566)*std::min(1.,dancing):0.;
            rate[i]+=(-290.*(deep[i]-want)-10.*rate[i])*h; deep[i]=std::clamp(deep[i]+rate[i]*h,-1.1,1.25);
        }
    }
    for(double& l:lit) l=std::max(0.,l-dt/.7);
    // Nobody jumps and he is near: a light hops over them.
    const double far=std::hypot(me.x-all[2].x,me.y-all[2].y);
    if(any || dancing>0. || far>40.) { quiet=0.; if(far>40.) wave=-1.; }
    else if(wave>=0.) { wave+=dt/1.8; if(wave>1.2) { wave=-1.; quiet=0.; } }
    else if((quiet+=dt)>3.5) wave=0.;
}
}
