// The hopscotch on the roof: see IslandHinkel.h.
#include "IslandHinkel.h"
#include "IslandInside.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace { constexpr double S=Hinkel::Pitch*.5,X_=Hinkel::X,Y_=Hinkel::Y0,D_=Hinkel::Pitch; constexpr int Scale[Hinkel::Rows]={0,2,4,5,7,9,11,12}; }
const Hinkel::Square Hinkel::At[Squares]={{X_,Y_,0},{X_,Y_+D_,1},{X_,Y_+2*D_,2},{X_+S,Y_+3*D_,3},{X_-S,Y_+3*D_,3},{X_,Y_+4*D_,4},{X_+S,Y_+5*D_,5},{X_-S,Y_+5*D_,5},{X_,Y_+6*D_,6},{X_,Y_+7*D_+.36,7}};

int Hinkel::Under(double x,double y,double z)
{
    if(std::fabs(z-Floor)>.35) return -1;
    if(std::hypot(x-At[Squares-1].x,y-At[Squares-1].y)<Sun) return Squares-1;
    for(int i=0;i<Squares-1;i++) if(std::fabs(x-At[i].x)<Pitch*.5 && std::fabs(y-At[i].y)<Pitch*.5) return i;
    return -1;
}

void Hinkel::Friends(const std::vector<std::array<double,4>>& at)
{
    for(int i=1;i<Many;i++) walkers[size_t(i)].seen=-1.;
    for(const auto& a:at) {
        Walker* seat=nullptr; const int who=int(a[0]);
        for(int i=1;i<Many;i++) if(walkers[size_t(i)].who==who) seat=&walkers[size_t(i)];
        if(!seat) for(int i=1;i<Many;i++) if(walkers[size_t(i)].who<0) { seat=&walkers[size_t(i)]; *seat=Walker{}; break; }
        if(!seat) continue;
        // Nobody tells whether a friend stands: whoever does not go up or down does.
        seat->down=std::fabs(a[3]-Floor)<.12; seat->who=who; seat->x=a[1]; seat->y=a[2]; seat->z=a[3]; seat->seen=1.;
    }
    for(int i=1;i<Many;i++) if(walkers[size_t(i)].seen<0.) walkers[size_t(i)]=Walker{};
}

void Hinkel::Around(Game& g,double dt)
{
    steps.clear(); if(dt<=0.) return;
    clock+=dt; since+=dt; for(double& l:lit) l=std::max(0.,l-dt/.5);
    const Pose& p=g.Player(); Walker& me=walkers[0]; const bool foot=g.active==Foot && g.riding<0 && !g.swim;
    me.who=0; me.x=p.x-HomeX; me.y=p.y-HomeY; me.z=p.z-HomeZ; me.down=foot && !g.airborne;
    bool any=false;
    for(int i=0;i<Many;i++) {
        Walker& w=walkers[size_t(i)]; if(w.who<0 && i>0) continue;
        const int now=w.down?Under(w.x,w.y,w.z):-1; any|=now>=0;
        if(now<0) { if(!w.down || Under(w.x,w.y,Floor)<0) w.on=-1; continue; }           // in the air he lands on it anew
        if(now==w.on) continue;
        w.on=now; const int row=At[now].row; const bool second=now==4 || now==7;
        // The first square always begins a new round; beside the row he only makes music.
        const bool right=row==w.next || row==0 || (row>0 && row==w.next-1);
        if(row==0) w.next=1; else if(row==w.next) ++w.next;
        lit[size_t(now)]=1.; steps.push_back({now,Scale[row]+(second?4:0),right,w.who}); wave=-1.;
        if(now!=Squares-1) continue;
        // The sun: up with him, and higher when he came all the way. Of a friend his own game does that.
        const bool all=w.next==Rows, both=since<4. && by!=w.who; w.next=0;
        whole=all; by=w.who; since=0.; ++throws; if(all) ++rounds; if(all && both) ++feasts;
        if(i==0) { Pose& m=g.fleet[Foot]; m.vz=all?both?11.4:9.9:6.6; m.speed*=.35; m.z+=.02; g.airborne=true; g.airTime=0.; if(all) { g.salto=1.; g.saltoTime=2.*m.vz/16.*.82; g.saltoWay=1; } w.on=-1; }
    }
    // Up there he hangs above the terrace: running on he would come down in the planter behind the sun.
    if(foot && g.airborne && throws>0 && by==0 && since<1.6) g.fleet[Foot].speed=std::min(g.fleet[Foot].speed,2.4);
    // Nobody on it and he is near: a light runs over it, from the first square to the sun.
    const bool near=std::hypot(me.x-X,me.y-(Y0+3.5*Pitch))<13. && std::fabs(me.z-Floor)<4.;
    if(any || !near) { quiet=0.; if(!near) wave=-1.; }
    else if(wave>=0.) { wave+=dt/1.5; if(wave>1.25) { wave=-1.; quiet=0.; } }
    else if((quiet+=dt)>4.) wave=0.;
}
}
