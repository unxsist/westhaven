// The control tower of the airfield: see IslandToren.h.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace { constexpr double PI_=3.141592653589793; double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); } }

Toren::V Toren::Down(int lane,double u)
{
    // Off the gallery to the southwest, in a bend to the west, and then straight along the fence. In between it goes over three waves.
    const auto Middle=[](double q) {
        constexpr double Bend=.30; V p; if(q<Bend) { const double k=q/Bend,n=1.-k; const double x[4]={-2.95,-4.6,-7.2,-11.2},y[4]={5.95,9.3,13.6,13.6}; p.x=n*n*n*x[0]+3.*n*n*k*x[1]+3.*n*k*k*x[2]+k*k*k*x[3]; p.y=n*n*n*y[0]+3.*n*n*k*y[1]+3.*n*k*k*y[2]+k*k*k*y[3]; }
        else { p.x=-11.2-(q-Bend)/(1.-Bend)*26.; p.y=13.6; }
        p.z=.32+(Deck-Below-.32)*(1.-Soft((q-.03)/.93))+.42*std::sin(q*18.85)*std::sin(PI_*std::clamp(q,0.,1.)); return p; };
    const V a=Middle(std::max(0.,u-.01)),b=Middle(std::min(1.,u+.01)),m=Middle(u); const double dx=b.x-a.x,dy=b.y-a.y,l=std::max(1e-9,std::hypot(dx,dy)),s=lane?Lane:-Lane;
    return {X+m.x-dy/l*s,Y+m.y+dx/l*s,Below+m.z};
}
Toren::V Toren::Drop(int side,double u,double force)
{
    // A bow of water: steep out of the hose, over the middle at its highest. With little force it does not get there.
    const double s=side?1.:-1.,reach=.25+.75*force,k=std::clamp(u,0.,1.); return {GateX,LineY+s*(GateY-2.4)*(1.-k*reach),Nozzle+(High-Nozzle)*force*(1.-(1.-k)*(1.-k))};
}

void Toren::Stand(Game& g)
{
    const auto Floor=[&](double x,double y,double hx,double hy,double top,double thick) { g.walls.push_back({x,y,hx,hy,top,top-thick,true}); };
    const auto Wall=[&](double x,double y,double hx,double hy,double top,double low,double turn=0.) { g.walls.push_back({x,y,hx,hy,top,low,false,turn}); };
    Wall(X,Y,5.3,5.3,Below+4.4,Below-1.); Wall(X,Y,3.1,3.1,Deck-.5,Below);
    // The gallery is round: plates laid over each other, so close that he finds a floor everywhere inside the railing.
    constexpr double Plate[4][2]={{6.75,2.75},{6.4,3.4},{6.0,3.9},{5.5,4.4}}; Floor(X,Y,4.95,4.95,Deck,.5); for(const auto& q:Plate) { Floor(X,Y,q[0],q[1],Deck,.5); Floor(X,Y,q[1],q[0],Deck,.5); }
    constexpr int Rails=48; for(int k=0;k<Rails;k++) {
        const double a=2.*PI_*(k+.5)/Rails,half=(Ring-.12)*std::tan(PI_/Rails),lift=std::remainder(a-1.060,2.*PI_),slide=std::remainder(a-2.031,2.*PI_); if(std::abs(lift)<.145 || std::abs(slide)<.25) continue;
        Wall(X+(Ring-.12)*std::cos(a),Y+(Ring-.12)*std::sin(a),half,.06,Deck+1.12,Deck-.1,a+PI_*.5);
    }
    constexpr int Panes=12; for(int k=0;k<Panes;k++) { const double a=2.*PI_*k/Panes; if(k==3) continue; Wall(X+Room*std::cos(a),Y+Room*std::sin(a),Room*std::tan(PI_/Panes),.10,Deck+3.6,Deck-.1,a+PI_*.5); }      // open to the south
    Wall(X,Y,5.2,5.2,Deck+4.4,Deck+3.6); Wall(X,Y,3.4,3.4,Deck+6.,Deck+4.3);
    for(int k=-2;k<=2;k++) { const double a=-PI_*.5+k*.52; Wall(X+3.72*std::cos(a),Y+3.72*std::sin(a),.98,.42,Deck+.95,Deck,a+PI_*.5); }                                                                              // the desks
    Wall(X,Y+.9,.70,.70,Deck+.8,Deck);                                                    // the table with the airfield in small
    // The lift before the south side, and the slide.
    Floor(LiftX,Y+6.55,.95,.55,Deck,.14); for(double s:{-1.,1.}) { Wall(LiftX+s*1.16,LiftY,.10,.10,Deck+2.6,Below); Wall(LiftX+s*.98,Y+(s>0.?6.21:6.74),.06,s>0.?.91:.38,Deck+1.05,Deck-.2); Wall(LiftX+s*1.02,LiftY,.05,.92,Deck+1.05,Deck-.1); }
    Floor(LiftX,LiftY,.95,.95,Deck,.14); Wall(LiftX,LiftY+1.02,1.0,.05,Deck+1.05,Deck-.1);                 // he steps out of it onto something
    { Chute c; c.id="torenlift2"; c.line={{LiftX,LiftY,Below+.02},{LiftX,LiftY,Deck}}; c.far={0.,Deck-Below-.02}; c.speed=4.6; c.lift=true; g.chutes.push_back(std::move(c)); }
    for(int lane=0;lane<2;lane++) { Chute c; c.id=lane?"torenglij1":"torenglij0"; double far_=0.; V was{}; constexpr int N=54; for(int i=0;i<=N;i++) { const V p=Down(lane,double(i)/N); if(i) far_+=std::sqrt((p.x-was.x)*(p.x-was.x)+(p.y-was.y)*(p.y-was.y)+(p.z-was.z)*(p.z-was.z)); c.line.push_back({p.x,p.y,p.z}); c.far.push_back(far_); was=p; } c.speed=8.; c.lift=false; g.chutes.push_back(std::move(c)); }
    // The slide is something: a floor under both lanes from below the door to a metre before the mat, closed to the ground where he would walk through it.
    for(int k=3;k<50;k++) { const V a=Down(0,k/52.),b=Down(1,k/52.),c=Down(0,(k+1)/52.),d=Down(1,(k+1)/52.); const double x=(a.x+b.x+c.x+d.x)*.25,y=(a.y+b.y+c.y+d.y)*.25,dx=(c.x+d.x-a.x-b.x)*.5,dy=(c.y+d.y-a.y-b.y)*.5,z=std::min(a.z,c.z)-.10,low=z-.60;
        if(z>Below+.05) Wall(x,y,std::hypot(dx,dy)*.5+.04,1.95,z,low>Below+.55?low:Below-.2,std::atan2(dy,dx)); }
    Floor(X-38.8,Y+13.6,1.9,2.2,Below+.13,.3);                                                              // the thick mat it ends on
    for(double u:{.47,.66}) { const V p=Down(0,u),q=Down(1,u); Wall(p.x,(p.y+q.y)*.5,.55,1.5,p.z-1.,Below-.2); }                                                                                                           // what holds it up
    // The two engines, each at its own side of the runway.
    for(double s:{-1.,1.}) Wall(GateX,LineY+s*(GateY+.4),1.42,3.8,Below+3.2,Below-.2);
    g.spots.push_back({Button,X,Y-2.62,Deck,-PI_*.5,1.5}); g.spots.push_back({Radio,X+2.15,Y-1.45,Deck,-.60,1.3}); g.spots.push_back({Glass,X-2.6,Y-5.75,Deck,-2.0,1.4});
}

void Toren::Open(Game& g,bool tell)
{
    if(t<Lasts-4.) return;                                                               // it is on: water enough
    t=0.; ++count; rests=150.; Tell(Say::Gate,GateX,0.,High,count);
    if(tell && g.werf.outside) g.werf.told.push_back({Opens,g.words.me&7,g.werf.clock,0.,0.,0.});
}
void Toren::Call(Game& g)
{
    ++calls; Tell(Say::Call,X,Y,Deck,calls,true); if(g.werf.outside) g.werf.told.push_back({Opens,(g.words.me&7)|8,g.werf.clock,0.,0.,0.});
}
void Toren::Hear(int kind,int which,double a,double clock)
{
    if(kind!=Opens || !std::isfinite(a) || std::abs(clock-a)>20.) return;
    if(which&8) { ++calls; Tell(Say::Call,X,Y,Deck,calls,false); return; }
    if(t<Lasts-4.) return;
    t=std::max(0.,clock-a); ++count; rests=150.; Tell(Say::Gate,GateX,0.,High,count);
}

void Toren::Step(Game& g,double dt)
{
    t+=dt; ducks+=dt; rests=std::max(0.,rests-dt);
    if(g.used>=0 && g.used<int(g.spots.size())) { const char* id=g.spots[size_t(g.used)].id; if(!std::strcmp(id,Button)) Open(g,true); else if(!std::strcmp(id,Radio)) Call(g); }
    const Pose& p=g.Player(); const bool rides=g.active!=Foot;
    const auto Looks=[&](size_t who,const V& now,bool his,bool flies) {
        Track& w=tracks[who]; const V was=w.at; const bool known=w.known; w.at=now; w.known=true; w.quiet=std::max(0.,w.quiet-dt); if(!known || dt<=0.) return;
        const double vx=(now.x-was.x)/dt,vy=(now.y-was.y)/dt,pace=std::hypot(vx,vy); if(pace>260.) return;                 // it was put somewhere else
        // Through the gate.
        if((was.x-GateX)*(now.x-GateX)<=0. && was.x!=now.x && std::abs(now.y-LineY)<GateY-3. && now.z<High-1. && Force()>.55 && w.quiet<=0.) { w.quiet=2.5; ++through; Tell(Say::Through,GateX,now.y,now.z,through,his); }
        // Close past the glass.
        const double dx=now.x-X,dy=now.y-Y,dz=now.z-(Deck+2.),d=std::sqrt(dx*dx+dy*dy+dz*dz); if(flies && pace>17. && d<27. && dx*vx+dy*vy>=0. && w.quiet<=0.) { w.quiet=5.; ducks=0.; ++past; Tell(Say::Past,now.x,now.y,now.z,past,his); if(past%3==0 && his) Open(g,true); }
    };
    Looks(8,{p.x,p.y,p.z},true,rides && g.Flying() && g.airborne);
    for(size_t i=0;i<8;i++) { if(i<g.werf.others.size()) { const auto& o=g.werf.others[i]; Looks(i,{o.x,o.y,o.z},false,o.z>Below+8.); } else tracks[i].known=false; }
    // He comes in to land: then they do it by themselves, once in a while.
    if(rides && g.airborne && g.Flying() && rests<=0. && p.z<Below+60. && std::abs(p.y-LineY)<45. && std::abs(p.x-GateX)<420. && std::abs(p.x-GateX)>60.) { const double way=(GateX-p.x)*std::cos(p.yaw); if(way>0. && std::abs(std::sin(p.yaw))<.3 && p.speed>12.) Open(g,true); }
}
}
