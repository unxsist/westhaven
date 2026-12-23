// Life on the warm beach (natuur-zuid): crabs with a hole of their own, and the sea turtle. No engine types; Tests/Strand.cpp drives it. See IslandZuidHart.h.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>
namespace island::zuid
{
namespace
{
double Chance(uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return h/4294967296.; }
double Next(uint32_t& h) { h=h*1664525u+1013904223u; return Chance(h); }
double Turn(double a) { return std::remainder(a,6.283185307179586); }
bool Warm3(double x,double y) { const auto b=shape::CountryAt(x,y).first; return b==shape::Biome::Palms || b==shape::Biome::Swamp || b==shape::Biome::Jungle || b==shape::Biome::Savanna; }
constexpr double Hole=3.6;                                      // one square of sand, at most one hole
bool Dug(int cx,int cy,double& x,double& y,double& z)
{
    const uint32_t h=uint32_t(cx)*73856093u^uint32_t(cy)*19349663u; if(Chance(h+5)>.46) return false;
    x=(cx+.15+.7*Chance(h+1))*Hole; y=(cy+.15+.7*Chance(h+2))*Hole; z=Terrain(x,y); if(z<.22 || z>1.9) return false;
    const double gx=Terrain(x+1.,y)-z,gy=Terrain(x,y+1.)-z; return gx*gx+gy*gy<.09 && (Warm3(x,y) || shape::Shelved(x,y)>.3) && !Taken(x,y,1.5);
}
}
void Beach::Few(double dt,const Hand& him,const Sky& sky)
{
    // Which holes are near: looked up four times a second, not every picture.
    next-=dt;
    if(next<=0.) {
        next=.25; for(Crab& c:crabs) if(c.on && std::hypot(c.hx-him.x,c.hy-him.y)>24.) c.on=false;
        const double ground=Terrain(him.x,him.y);
        if(ground>-3. && ground<6. && him.z<ground+9.) {
            const int mx=int(std::floor(him.x/Hole)),my=int(std::floor(him.y/Hole));
            for(int r=0;r<=5;r++) for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) if(std::max(std::abs(i),std::abs(j))==r) {
                bool have=false; Crab* free=nullptr; for(Crab& c:crabs) { if(c.on && c.cx==mx+i && c.cy==my+j) { have=true; break; } if(!c.on && !free) free=&c; } if(have || !free) continue;
                double x,y,z; if(!Dug(mx+i,my+j,x,y,z)) continue; Crab c; c.on=true; c.cx=mx+i; c.cy=my+j; c.hx=c.x=c.goX=x; c.hy=c.y=c.goY=y; c.z=z; c.dice=uint32_t(c.cx)*2654435761u^uint32_t(c.cy)*40503u; c.yaw=6.283*Next(c.dice); c.up=std::hypot(x-him.x,y-him.y)>8. && Next(c.dice)<.7?1.:0.; c.calm=1.5+3.*Next(c.dice); *free=c; }
        }
    }
    const double speed=std::hypot(him.vx,him.vy),scare=him.wheels?9.:speed<1.6?1.9:3.1+.35*std::min(6.,speed);       // who comes softly may come closer
    for(Crab& c:crabs) if(c.on) {
        const double far=std::hypot(c.x-him.x,c.y-him.y); const bool cold=sky.snow>.4;
        if((far<scare && him.z<c.z+4.) || cold) { if(!c.flees && c.up>.5) popped++; c.flees=true; c.calm=1.6+3.5*Next(c.dice); } else if(c.flees && (c.calm-=dt)<=0. && std::hypot(c.hx-him.x,c.hy-him.y)>scare+.8) c.flees=false;
        const double tx=c.flees?c.hx:c.goX,ty=c.flees?c.hy:c.goY,dx=tx-c.x,dy=ty-c.y,to=std::hypot(dx,dy),run=c.flees?2.6:.38;
        if(to>.03 && (c.up>.6 || to>.1)) {
            const double go=std::min(to,run*dt); c.x+=dx/to*go; c.y+=dy/to*go;
            // It goes sideways: whichever flank is nearer to where it wants to go leads.
            const double way=std::atan2(dy,dx),a=Turn(way-1.5708-c.yaw),b=Turn(way+1.5708-c.yaw),turn=std::abs(a)<std::abs(b)?a:b; c.yaw=Turn(c.yaw+std::clamp(turn,-dt*(c.flees?14.:5.),dt*(c.flees?14.:5.))); c.wave=0.;
        } else if(!c.flees) {
            c.wave+=dt; if(far<9.) c.yaw=Turn(c.yaw+std::clamp(Turn(std::atan2(him.y-c.y,him.x-c.x)-c.yaw),-dt*2.5,dt*2.5));        // it keeps an eye on him, and waves
            if((c.wait-=dt)<=0.) { c.wait=1.2+4.*Next(c.dice); const double a=6.283*Next(c.dice),r=.2+1.1*Next(c.dice); c.goX=c.hx+std::cos(a)*r; c.goY=c.hy+std::sin(a)*r; }
        }
        const bool home=std::hypot(c.x-c.hx,c.y-c.hy)<.07; const double want=c.flees && home?0.:1.; c.up=std::clamp(c.up+(want>c.up?1.6:-5.)*dt,0.,1.); c.z=Terrain(c.x,c.y);
    }
}
// The pools in the shelves of rock: at most one small fish to every square of a metre and a half that is deep enough.
void Beach::Small(double dt,const Hand& him)
{
    constexpr double Square=1.6,Deep=-.34; const auto wet=[](double x,double y) { return Terrain(x,y)<Deep && shape::Shelved(x,y)>.4; };
    after-=dt; if(after<=0.) {
        after=.3; bool any=false; for(Goby& g:gobies) if(g.on) { if(std::hypot(g.x-him.x,g.y-him.y)>17.) g.on=false; else any=true; }
        if((any || PoolNear(him.x,him.y,26.)) && him.z<9.) {
            const int mx=int(std::floor(him.x/Square)),my=int(std::floor(him.y/Square));
            for(int j=-7;j<=7;j++) for(int i=-7;i<=7;i++) {
                const int cx=mx+i,cy=my+j; const uint32_t h=uint32_t(cx)*73856093u^uint32_t(cy)*19349663u^0x60b1u; if(Chance(h+1)>.42) continue;
                bool have=false; Goby* free=nullptr; for(Goby& g:gobies) { if(g.on && g.cx==cx && g.cy==cy) { have=true; break; } if(!g.on && !free) free=&g; } if(have) continue; if(!free) return;
                const double x=(cx+.1+.8*Chance(h+2))*Square,y=(cy+.1+.8*Chance(h+3))*Square; if(!wet(x,y)) continue;
                Goby g; g.on=true; g.cx=cx; g.cy=cy; g.x=g.goX=x; g.y=g.goY=y; g.dice=h|1u; g.yaw=6.283*Next(g.dice); g.wait=2.*Next(g.dice); g.z=std::min(-.16,Terrain(x,y)+.12); *free=g; }
        }
    }
    const double speed=std::hypot(him.vx,him.vy);
    for(Goby& g:gobies) if(g.on) {
        const double far=std::hypot(g.x-him.x,g.y-him.y); g.wait-=dt; const bool fright=far<.75+.28*std::min(5.,speed) && him.z<g.z+1.9;
        if((fright && g.fast<.4) || (g.wait<=0. && !fright)) {
            const double away=std::atan2(g.y-him.y,g.x-him.x),was=g.goX; const uint32_t old=g.dice; bool found=false;
            for(int k=0;k<7 && !found;k++) { const double a=fright?away+(Next(g.dice)-.5)*(.9+.45*k):6.283*Next(g.dice),l=fright?(1.1+1.3*Next(g.dice))*(1.-.09*k):.15+.6*Next(g.dice),x=g.x+std::cos(a)*l,y=g.y+std::sin(a)*l; if(wet(x,y) && wet((x+g.x)*.5,(y+g.y)*.5)) { g.goX=x; g.goY=y; found=true; } }
            if(found && fright) { g.fast=1.; if(old!=g.dice && was!=g.goX) darted++; } g.wait=fright?.5+Next(g.dice):.8+3.5*Next(g.dice); }
        const double dx=g.goX-g.x,dy=g.goY-g.y,to=std::hypot(dx,dy),run=std::min(to*(g.fast>.1?9.:1.6),g.fast>.1?3.6:.22);
        if(to>.02) { g.x+=dx/to*std::min(to,run*dt); g.y+=dy/to*std::min(to,run*dt); g.yaw=Turn(g.yaw+std::clamp(Turn(std::atan2(dy,dx)-g.yaw),-dt*(g.fast>.1?26.:4.),dt*(g.fast>.1?26.:4.))); }
        g.fast=std::max(0.,g.fast-dt*(to<.05?4.:.8)); g.beat+=dt*(5.+run*14.); const double bed=std::min(-.16,Terrain(g.x,g.y)+.12+.03*std::sin(g.beat*.13)); g.z+=(bed-g.z)*std::min(1.,dt*6.);
    }
}
// From dry sand straight down to water that carries her: the way the land falls, a step at a time.
bool Beach::Path(double x,double y)
{
    std::vector<Dot> down; double wx=0.,wy=0.;
    for(int k=0;k<56;k++) {
        const double z=Terrain(x,y); down.push_back({x,y,z}); if(z<-.75) { std::reverse(down.begin(),down.end()); path=std::move(down); return path.size()>9; }
        if(Taken(x,y,2.)) return false;
        double gx=(Terrain(x-2.5,y)-Terrain(x+2.5,y))/5.,gy=(Terrain(x,y-2.5)-Terrain(x,y+2.5))/5.; const double g=std::hypot(gx,gy); if(g<.004 || g>.6) return false; gx/=g; gy/=g;
        wx=wx*.6+gx*.4; wy=wy*.6+gy*.4; const double l=std::hypot(wx,wy); if(l<.05) return false; x+=wx/l*.8; y+=wy/l*.8;
    }
    return false;
}
void Beach::Along(Turtle& a,double dt,bool swims)
{
    const double whole=(path.size()-1)*.8,s=std::clamp(a.s,0.,whole)/.8; const size_t k=std::min(path.size()-2,size_t(s)); const double f=s-k; const Dot &p=path[k],&q=path[k+1];
    const double dx=q.x-p.x,dy=q.y-p.y,l=std::max(1e-6,std::hypot(dx,dy)); double nx=p.x+dx*f-dy/l*a.side,ny=p.y+dy*f+dx/l*a.side;
    if(dt>0.) { const double mx=nx-a.x,my=ny-a.y,far=std::hypot(mx,my),most=1.1*dt; if(far>most) { nx=a.x+mx/far*most; ny=a.y+my/far*most; } }      // round a bend of her path she goes, she does not jump
    a.x=nx; a.y=ny; const double z=Terrain(a.x,a.y);
    a.z=swims && z<-.12*a.size?std::max(z,-.24*a.size):z; const double way=std::atan2(dy,dx)+(a.way>0?0.:3.14159265); a.yaw=Turn(a.yaw+std::clamp(Turn(way-a.yaw),-dt*1.4,dt*1.4));
    const double e=.45*a.size,cx=std::cos(a.yaw)*e,cy=std::sin(a.yaw)*e; if(z>-.12*a.size) { const double up=std::atan2(Terrain(a.x+cx,a.y+cy)-Terrain(a.x-cx,a.y-cy),2.*e); a.pitch+=(up-a.pitch)*std::min(1.,dt*5.); } else a.pitch*=std::exp(-dt*3.);
}
void Beach::Slow(double dt,const Sky& sky,const Hand& him,double lookX,double lookY)
{
    if(tale==None) {
        rest-=dt; if(rest>0.) return; rest=2.5; const bool night=sky.hour>21. || sky.hour<4.,dawn=sky.hour>5.6 && sky.hour<9.8; if((!night && !dawn) || sky.snow>.2) return;
        const double here=Terrain(him.x,him.y); if(here<-2. || here>9. || him.z>here+14.) return;
        // Dry sand in front of him, near enough to see and far enough not to be on top of it.
        for(int k=0;k<10;k++) { const double a=std::atan2(lookY,lookX)+(k-4.5)*.16,r=dawn?13.+1.3*k:20.+1.7*k,x=him.x+std::cos(a)*r,y=him.y+std::sin(a)*r,z=Terrain(x,y); if(z<1.15 || z>2.6 || shape::Part(shape::Biome::Palms,x,y)<.35 || Taken(x,y,4.) || !Path(x,y)) continue;
            t=0.; tale=night?Up:Hatch; for(Turtle& q:turtles) q=Turtle{}; const double whole=(path.size()-1)*.8;
            if(night) { Turtle& m=turtles.back(); m.on=true; m.s=0.; m.way=1; m.yaw=std::atan2(path[1].y-path[0].y,path[1].x-path[0].x); } else for(int i=0;i<Young;i++) { Turtle& q=turtles[size_t(i)]; q.on=true; q.size=.17+.03*Chance(uint32_t(i)+9u); q.s=whole; q.way=-1; q.late=i*1.3+1.5*Chance(uint32_t(i)); q.side=(Chance(uint32_t(i)+77u)-.5)*.7; q.yaw=6.283*Chance(uint32_t(i)+31u); }
            for(Turtle& q:turtles) if(q.on) Along(q,0.,true);
            break; }
        return;
    }
    t+=dt; const double whole=(path.size()-1)*.8; const auto far=[&](double x,double y) { return std::hypot(x-him.x,y-him.y); };
    if(far(path.back().x,path.back().y)>140.) { tale=None; rest=30.; for(Turtle& q:turtles) q.on=false; return; }
    if(tale==Hatch) {
        bool any=false; for(int i=0;i<Young;i++) { Turtle& q=turtles[size_t(i)]; if(!q.on) continue; any=true; if(t<q.late) { Along(q,0.,true); q.z-=.20*(1.-std::clamp((t-q.late+1.)/1.,0.,1.)); q.beat+=dt*2.; continue; }
            const double wet=Terrain(q.x,q.y); const double go=(wet<-.1?.55:.20+.09*std::sin(t*1.7+i*2.1))*(1.+.25*Chance(uint32_t(i)+3u)); q.s-=go*dt; q.beat+=dt*(wet<-.1?7.:11.); q.side+=std::sin(t*.8+i*1.9)*.10*dt+(i%2?1.:-1.)*.012*dt; q.roll=.10*std::sin(q.beat);
            // Round his feet, not under them.
            const double d=far(q.x,q.y); if(d<1. && wet>-.3) { const double dx=q.x-him.x,dy=q.y-him.y,side=-(dx*std::sin(q.yaw)-dy*std::cos(q.yaw)); q.side-=(side>0.?1.:-1.)*.5*dt*(1.-d); }
            Along(q,dt,true); if(q.s<=0.1 || q.z<-1.) q.on=false; }
        if(!any) { tale=None; rest=240.; } return;
    }
    Turtle& m=turtles.back(); const double wet=Terrain(m.x,m.y);
    if(tale==Digs) { m.digs+=dt; m.beat+=dt*5.; const double was=std::sin(m.beat-dt*5.); if(was<0. && std::sin(m.beat)>=0.) dug++; m.roll=.05*std::sin(m.beat); m.pitch+=(.10-m.pitch)*std::min(1.,dt); m.z=Terrain(m.x,m.y)-.10*std::clamp(m.digs/8.,0.,1.); m.yaw=Turn(m.yaw+3.14159265/26.*dt); if(m.digs>26.) { tale=Down; m.way=-1; } return; }
    // She hauls herself up in pushes: forward with every stroke of her flippers, and a breath between.
    const double push=wet<-.1?1.:std::pow(std::max(0.,std::sin(m.beat)),.7); m.beat+=dt*(wet<-.1?2.2:3.0); m.s+=m.way*dt*(wet<-.1?.75:.92*push); m.roll=wet<-.1?0.:.05*std::sin(m.beat*.5); Along(m,dt,true);
    if(tale==Up && m.s>=whole-.3) { tale=Digs; m.digs=0.; } else if(tale==Down && m.s<=.1) { m.on=false; tale=None; rest=300.; }
}
void Beach::Step(double dt,const Sky& sky,const Hand& him,double lookX,double lookY) { Few(dt,him,sky); Small(dt,him); Slow(dt,sky,him,lookX,lookY); }
}
