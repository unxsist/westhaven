// Butterflies (natuur-zuid): a cloud of them drifts past. No engine types; Tests/Strand.cpp drives it too. See IslandZuidHart.h.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
namespace island::zuid
{
namespace { double Chance(uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return h/4294967296.; } }
void Swarm::Step(double dt,const Sky& sky,const Hand& him,bool land)
{
    const double speed=std::hypot(him.vx,him.vy); still=speed<.25?still+dt:0.;
    if(!on) {
        const bool fine=land && sky.hour>8. && sky.hour<18.2 && sky.wet<.35 && sky.snow<.05; if(!fine) return; wait-=dt; if(wait>0. || speed>9. || him.z>Terrain(him.x,him.y)+12.) return;
        on=true; t=0.; sat=0.; dice+=77u; const double l=std::max(.01,std::hypot(sky.wx,sky.wy)); wx=sky.wx/l; wy=sky.wy/l; mx=him.x-wx*34.; my=him.y-wy*34.;
        for(int i=0;i<Many;i++) { Wing& b=all[size_t(i)]; b=Wing{}; const double u=(Chance(dice+uint32_t(i)*7u)-.5)*26.,v=(Chance(dice+uint32_t(i)*11u)-.5)*20.; b.x=mx+wx*u-wy*v; b.y=my+wy*u+wx*v; b.z=Terrain(b.x,b.y)+1.; b.beat=6.*Chance(uint32_t(i)); }
        return;
    }
    // The cloud goes with the wind, past him; when he walks along it lingers.
    t+=dt; const double ahead=(mx-him.x)*wx+(my-him.y)*wy,go=ahead>-4. && ahead<6. && t<46.?.45:1.9; mx+=wx*go*dt; my+=wy*go*dt; mx+=(him.x-mx+wx*ahead)*.10*dt; my+=(him.y-my+wy*ahead)*.10*dt;
    if(ahead>38. || t>95. || std::hypot(mx-him.x,my-him.y)>70.) { on=false; t=-1.; wait=150.+260.*Chance(dice+5u); return; }
    for(int i=0;i<Many;i++) {
        Wing& b=all[size_t(i)]; const double a=Chance(dice+uint32_t(i)*7u),c=Chance(dice+uint32_t(i)*11u),d=Chance(dice+uint32_t(i)*13u),e=t*(.55+.5*c)+a*6.28;
        double gx=mx+wx*(a-.5)*22.-wy*(c-.5)*18.+2.3*std::sin(e*1.3+d*6.)+.9*std::sin(e*3.7),gy=my+wy*(a-.5)*22.+wx*(c-.5)*18.+2.3*std::cos(e*1.1+a*5.)+.9*std::cos(e*3.1+d*4.),up=.7+2.8*d*d+.5*std::sin(e*2.1)+.22*std::sin(e*7.3);
        if(i%5==0 && std::hypot(b.x-him.x,b.y-him.y)<9. && !him.wheels) { const double r=.9+.5*c,q=e*2.2; gx=him.x+std::cos(q)*r; gy=him.y+std::sin(q)*r; up=.9+.5*std::sin(e*1.7+c*4.)+.3; }      // round him
        double gz=Terrain(gx,gy)+up; const bool guest=i==0 && still>2.5 && !him.wheels && std::hypot(b.x-him.x,b.y-him.y)<14.;
        if(guest) { gx=him.x; gy=him.y; gz=him.z+him.tall*.90; }
        const double dx=gx-b.x,dy=gy-b.y,dz=gz-b.z,l=std::sqrt(dx*dx+dy*dy+dz*dz),v=std::min(l*2.2,guest?1.9:2.6); b.sits=guest && l<.06;
        if(l>1e-4) { b.x+=dx/l*v*dt; b.y+=dy/l*v*dt; b.z+=dz/l*v*dt; } b.z=std::max(b.z,Terrain(b.x,b.y)+.12);
        if(std::hypot(dx,dy)>.05 && !b.sits) { const double way=std::atan2(dy,dx); b.yaw+=std::remainder(way-b.yaw,6.283185307179586)*std::min(1.,dt*6.); }
        b.beat+=dt*(b.sits?2.2:(15.+7.*c)*(1.+.35*std::sin(e*5.)));
    }
}
}
