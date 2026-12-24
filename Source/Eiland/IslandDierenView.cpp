// The camera while one of his animals carries him: see IslandDierenView.h. No engine types.
#include "IslandDierenView.h"
#include "IslandView.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace beestblik
{
constexpr double Pi=3.14159265358979;
double Rond(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
double Zacht(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }
}
using namespace beestblik;

// ---- The picture. Behind him, over the animal, from as far as that needs; calm however it goes.
void DierenView::Step(const Game& g,const Dieren& d,double dx,double dy,double dt,bool fresh)
{
    if(!d.Busy()) return;
    const int wat=d.Wat(); if(wat<0) return; const Dieren::Dier& b=d.Onder(); const Dieren::Aard& a=Dieren::Van(wat); const Dieren::Seat s=d.Sits(); const double k=b.scale,v=std::abs(b.speed);
    const bool neck=wat==Dieren::Lang,sea=a.waar==Dieren::Waar::Zee,air=a.waar==Dieren::Waar::Lucht,on=d.Rides(),slides=d.stap==Dieren::Stap::Glijdt;
    if(dx!=0. || dy!=0.) still=0.; else still+=dt;
    // Where it should be.
    const double big=std::max(1.5,(neck?1.6:(a.front-a.rear)*k*.5+a.tall*k*.25));
    double farther=neck?(slides?8.:7.2+.25*v):sea?3.6+1.25*big+.10*v:air?6.2+.11*v:2.6+1.25*big+.12*v,higher=neck?1.5:.75+.22*big,down=neck?-.24:sea?-.24:air?-.17:-.19;
    double wx=s.x,wy=s.y;
    if(d.Vangt()) farther=std::max(farther*.8,6.5);                                            // it comes from behind him: he stays in the middle
    else if(!on && !slides) { wx=.5*(s.x+b.x); wy=.5*(s.y+b.y); farther=std::max(farther*.85,4.6); }
    double heading=neck?std::atan2(s.fy,s.fx):b.yaw; if(on && b.speed<-.6 && still>1.) heading=b.yaw;
    if(neck && !slides) heading=b.yaw+.5*Rond(heading-b.yaw);
    if(!on && !slides) heading=way;                                                            // while he climbs on it does not turn
    if(slides) heading+=.55;
    if(fresh) {
        lookX=lookY=0.; still=9.; way=yaw; swing=0.; back=std::max(2.,std::hypot(x-wx,y-wy)); tilt=std::clamp(pitch,-.6,.3); fx=x+std::cos(yaw)*back; fy=y+std::sin(yaw)*back; back/=std::max(.3,std::cos(tilt)); fz=z+std::sin(tilt)*back; vx=vy=vz=0.; arm=1.; lift=0.; wet=0.; near=0.;
        if(!on && !slides) heading=way;
    }
    lookX=std::clamp(lookX+dx,-3.1,3.1); lookY=std::clamp(lookY+dy,-.95,.8);
    if(still>2. && (v>1. || still>7.)) { const double e=1.-std::exp(-dt*1.5*Zacht((still-2.)/1.5)); lookX-=lookX*e; lookY-=lookY*e; }
    // It comes round after him like something on a rope: it gathers speed and slows down.
    const double e=Rond(heading-way),w=(neck?1.9:sea?2.2:air?2.2:2.9)*(fresh?.3:1.); swing+=(w*w*e-2.*w*swing)*dt; swing=std::clamp(swing,-1.75,1.75); way=Rond(way+swing*dt);
    // Its steps rock him, not the picture: sideways it goes along at once, up and down it takes its time.
    const double px=wx-(neck?0.:.35*std::cos(b.yaw)),py=wy-(neck?0.:.35*std::sin(b.yaw)); double pz=neck?s.z+.35:(sea?b.z:b.z+(air?.7*k:.62*a.tall*k))+higher; if(!on && !slides) pz=s.z+.6;
    if(const double jet=Dieren::Hoogte(b.fontein);jet>0.) { pz+=.72*jet; farther+=.42*jet; }       // the fountain of the whale: he goes up in the picture, and the picture goes along
    const double bx=neck?0.:std::cos(b.yaw)*b.speed,by=neck?0.:std::sin(b.yaw)*b.speed,r=neck?3.6:on?9.:4.5,q=1.-std::exp(-dt*r);
    fx+=bx*dt*(on && !neck?1.:0.); fy+=by*dt*(on && !neck?1.:0.); fx+=(px-fx)*q; fy+=(py-fy)*q;
    const double h=sea?(b.air?1.5:3.):air?5.:b.air?2.4:4.6; vz+=(h*h*(pz-fz)-2.*h*vz)*dt; fz+=vz*dt; if(std::abs(pz-fz)>7.) fz=pz-std::copysign(7.,pz-fz);
    back+=(farther-back)*(1.-std::exp(-dt*1.5)); const double lean=air?std::clamp(b.pitch*.45,-.28,.2):0.; tilt+=(down+lean-tilt)*(1.-std::exp(-dt*1.6));
    yaw=way+lookX; const double low=std::clamp(tilt+lookY,-1.25,.85);
    const double ex=std::cos(yaw)*std::cos(low),ey=std::sin(yaw)*std::cos(low),ez=std::sin(low);
    // Never in a wall, a hill or a bridge: it looks where it will be in a moment, comes nearer in time and goes further away slowly;
    // and over the land rather than against it.
    const bool under=sea && b.deep>1.2; const double water=under?-1.e9:.25;
    const sight::Point from{fx,fy,fz},to{fx-ex*back,fy-ey*back,fz-ez*back+lift}; double rise=0.,least=0.;
    sight::Land(g,from,to,water,3.5,&rise,&least);
    const auto open=[&](const sight::Point& o,const sight::Point& e2) { return std::min({sight::Walls(g,o,e2,.3),sight::Trains(g,o,e2,.3),sight::Land(g,o,e2,water,0.)}); };
    const double hard=std::min(sight::Walls(g,from,to,.3),sight::Trains(g,from,to,.3)); double free=std::min(hard,sight::Land(g,from,to,water,0.));
    if(v>1. || std::abs(swing)>.2) {
        const double t=.38,wy2=yaw+swing*t; const sight::Point o{fx+std::cos(b.yaw)*b.speed*t,fy+std::sin(b.yaw)*b.speed*t,fz},e2{o.x-std::cos(wy2)*std::cos(low)*back,o.y-std::sin(wy2)*std::cos(low)*back,to.z};
        if(sight::Walls(g,from,o,.3)>.99) free=std::min(free,std::max(free-.5,open(o,e2)));
    }
    free=std::clamp(free,.14,1.);
    { const double want=free<arm?-std::min(3.4,(arm-free)*12.):std::min(.55,(free-arm)*1.8); near+=(want-near)*(1.-std::exp(-dt*(want<near?24.:5.))); arm=std::clamp(arm+near*dt,.14,1.); if(hard<arm-.42) arm=std::max(.14,hard)+.42; }
    x=fx-ex*back*arm; y=fy-ey*back*arm; const double bare=fz-ez*back*arm+(1.-arm)*.9;
    // What it stands over: a roof, a hill, the quay.
    const double floor=under?-1.e9:std::max(g.Floor(x,y,bare+lift+.4),sight::Bottom({x,y,bare+lift+1.}))+.5,need=std::clamp(std::max(std::min(3.5,rise)*arm,floor-bare),0.,9.);
    lift+=(need-lift)*(1.-std::exp(-dt*(need>lift?9.:1.3))); z=bare+lift; if(z<floor-.35) { z=floor-.35; lift=z-bare; }
    // Above the water or below it, not with the surface through the lens.
    if(sea || Terrain(x,y)<-.4) {
        const double top=g.Water(x,y,0.); wet+=((under?1.:0.)-wet)*(1.-std::exp(-dt*4.5)); const double bed=Terrain(x,y)+.5;
        const double high=std::max(z,top+.45),deep2=std::max(std::min(z,top-.45),std::min(bed,top-.45)); z=high+(deep2-high)*Zacht(wet); if(std::abs(z-top)<.22) z=top+(wet<.5?.22:-.22);
    } else wet=0.;
    pitch=std::atan2(fz+.25*higher-z,std::max(.4,std::hypot(fx-x,fy-y))); if(std::abs(lookY)>.02) pitch=low;
    const double lens=(neck?84.:air?80.+.28*v:78.+.45*v); fov+=(std::min(lens,96.)-fov)*(1.-std::exp(-dt*1.8));
}
}
