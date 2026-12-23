// What rolls, whirls, blows and flies up in the warm half. No engine types; the tests drive it. See IslandZuidHart.h.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>

namespace island::zuid
{
namespace
{
// radius, how much of its fall comes back up, how fast rolling dies out (a second), how much the wind takes it (0..1), floats
struct Nature { double r,bounce,drag,wind; bool floats; };
constexpr Nature Kinds[int(Round::Sorts)]={{.42,.58,.35,1.,true},{.13,.46,1.1,.02,true},{.16,.38,1.3,.03,true},{.17,.10,1.6,.0,false},{.07,.34,2.2,.06,true},{.08,.30,2.4,0.,false}};
constexpr double G=9.81;
double Ease(double a,double b,double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x); }
void Ground(double x,double y,double& z,double& nx,double& ny,double& nz)
{
    z=Surface(x,y); const double e=.35; nx=(Surface(x-e,y)-Surface(x+e,y))/(2.*e); ny=(Surface(x,y-e)-Surface(x,y+e))/(2.*e);
    const double l=std::sqrt(nx*nx+ny*ny+1.); nx/=l; ny/=l; nz=1./l;
}
// Turns a ball about an axis (a rotation vector in radians).
void Spin(double q[4],double ax,double ay,double az)
{
    const double a=std::sqrt(ax*ax+ay*ay+az*az); if(a<1.e-9) return;
    const double s=std::sin(a*.5)/a,w=std::cos(a*.5),x=ax*s,y=ay*s,z=az*s; const double p[4]={q[0],q[1],q[2],q[3]};
    q[0]=w*p[0]+x*p[3]+y*p[2]-z*p[1]; q[1]=w*p[1]-x*p[2]+y*p[3]+z*p[0]; q[2]=w*p[2]+x*p[1]-y*p[0]+z*p[3]; q[3]=w*p[3]-x*p[0]-y*p[1]-z*p[2];
    const double l=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]); for(int i=0;i<4;i++) q[i]/=l;
}
double Hash(uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return h/4294967296.; }
}
double Size(Round sort) { return Kinds[int(sort)].r; }
double Warm::Luck() { seed+=0x9e3779b9u; return Hash(seed); }

int Warm::Roll(Round sort,double x,double y,double z,double vx,double vy,double vz,double r)
{
    int free=-1; for(int i=0;i<Rollers;i++) if(!balls[size_t(i)].on) { free=i; break; }
    if(free<0) return -1;
    Roller& b=balls[size_t(free)]; b=Roller{}; b.on=true; b.sort=sort; b.x=x; b.y=y; b.z=z; b.vx=vx; b.vy=vy; b.vz=vz; b.r=r>0.?r:Kinds[int(sort)].r;
    Spin(b.q,Luck()*3.,Luck()*3.,Luck()*3.); return free;
}

void Warm::Balls(double dt,const Sky& sky,std::span<const Hand> hands,const Solid& solid)
{
    const double blow=2.2+11.*sky.wind,dry=1.-std::min(1.,sky.wet*1.4+sky.snow);
    for(Roller& b:balls) {
        if(!b.on) continue;
        const Nature& k=Kinds[int(b.sort)]; b.age+=dt;
        // Far from everybody it goes; it shrinks, so that nobody sees it disappear.
        double near=1.e9; for(const Hand& h:hands) near=std::min(near,std::hypot(h.x-b.x,h.y-b.y));
        if(near>(b.sort==Round::Tumble?150.:110.) || (b.sort==Round::Snowball && b.age>40.)) { b.gone+=dt*1.5; if(b.gone>=1.) { b.on=false; continue; } }
        // Somebody runs or drives into it.
        for(const Hand& h:hands) {
            const double dx=b.x-h.x,dy=b.y-h.y,d=std::hypot(dx,dy),reach=h.half+b.r;
            if(d>=reach || b.z-b.r>h.z+h.tall || b.z+b.r<h.z-.1) continue;
            const double ux=d>1.e-4?dx/d:1.,uy=d>1.e-4?dy/d:0.,speed=std::hypot(h.vx,h.vy),into=(h.vx-b.vx)*ux+(h.vy-b.vy)*uy;
            b.x=h.x+ux*reach; b.y=h.y+uy*reach; b.sleeps=false;
            if(into>0.) {
                const double give=b.sort==Round::Tumble?1.25:1.35; b.vx+=ux*into*give; b.vy+=uy*into*give;
                // A car throws it up, over the bonnet; a foot lifts it a little.
                b.vz=std::max(b.vz,h.wheels?std::min(9.,1.2+speed*.42):std::min(3.4,.5+speed*.42));
                if(into>.8) signs.push_back({Sign::Kick,b.x,b.y,b.z,std::min(1.,into/9.),int(b.sort)});
            }
        }
        // In a whirl of dust everything light goes round and up.
        if(k.wind>.5) for(const Whirl& w:whirls) if(w.on) {
            const double dx=b.x-w.x,dy=b.y-w.y,d=std::hypot(dx,dy); if(d>w.r*3.2 || d<.05) continue;
            const double pull=w.much*(1.-Ease(w.r*1.2,w.r*3.2,d)); b.sleeps=false;
            b.vx+=(-dy/d*9.-dx/d*(d>w.r?7.:-1.5))*pull*dt*2.2; b.vy+=(dx/d*9.-dy/d*(d>w.r?7.:-1.5))*pull*dt*2.2; if(b.z-w.z<w.high*.45) b.vz+=17.*pull*dt;
        }
        if(b.sleeps && (k.wind<.5 || dry<.2)) continue;
        double gz,nx,ny,nz; Ground(b.x,b.y,gz,nx,ny,nz);
        const bool sea=gz<-.05 && Terrain(b.x,b.y)<0.; const bool down=b.z-b.r<=gz+.02;
        // The wind takes a tumbleweed in gusts, each its own.
        const double gust=.35+.65*std::max(0.,std::sin(sky.time*.41+b.x*.011+b.r*37.)*.6+std::sin(sky.time*.97+b.y*.017)*.4);
        const double wx=sky.wx*blow*gust*k.wind*dry,wy=sky.wy*blow*gust*k.wind*dry,take=k.wind*(down?.75:.5);
        b.vx+=(wx-b.vx)*take*dt; b.vy+=(wy-b.vy)*take*dt; b.vz-=G*(k.wind>.5?.55:1.)*dt;
        if(sea && k.floats && b.z<b.r*.4) { // it bobs
            const double deep=(b.r*.35-b.z)/b.r; b.vz+=(G+deep*9.)*dt; b.vz*=std::exp(-3.2*dt); const double s=std::exp(-.9*dt); b.vx*=s; b.vy*=s; b.vx+=sky.wx*.10*dt; b.vy+=sky.wy*.10*dt;
        }
        double px=b.x+b.vx*dt,py=b.y+b.vy*dt; const double from=b.z; b.z+=b.vz*dt;
        if(solid) { double ox=0.,oy=0.; if(solid(px,py,b.z,b.r,ox,oy)) { const double into=b.vx*ox+b.vy*oy; if(into<0.) { b.vx-=ox*into*(1.+k.bounce); b.vy-=oy*into*(1.+k.bounce); if(into<-1.5) signs.push_back({Sign::Bounce,px,py,b.z,std::min(1.,-into/8.),int(b.sort)}); } px=b.x+b.vx*dt; py=b.y+b.vy*dt; } }
        const double mx=px-b.x,my=py-b.y; b.x=px; b.y=py;
        Ground(b.x,b.y,gz,nx,ny,nz); const double floor=(sea && k.floats)?-1.e9:std::max(gz,sea?-6.:gz)+b.r;
        if(b.z<floor) {
            b.z=floor; const double into=b.vx*nx+b.vy*ny+b.vz*nz;
            if(into<0.) {
                const double back=into<-.7?k.bounce*(b.sort==Round::Tumble?.8+.5*Luck():1.):0.; b.vx-=nx*into*(1.+back); b.vy-=ny*into*(1.+back); b.vz-=nz*into*(1.+back);
                if(into<-1.3) signs.push_back({Sign::Bounce,b.x,b.y,b.z-b.r,std::min(1.,-into/8.),int(b.sort)});
                if(b.sort==Round::Snowball && into<-3.5) b.gone=1.;
            }
            double roll=std::exp(-k.drag*(nz>.985?1.:.45)*dt); if(k.wind<.5) { const double was=std::hypot(b.vx,b.vy); roll*=was>1.e-6?std::max(0.,1.-.8*dt/was):0.; } b.vx*=roll; b.vy*=roll;      // sand and grass hold a nut: it comes to rest on all but steep ground
            // A tumbleweed is not round: it hops on its corners.
            if(b.sort==Round::Tumble) { const double v=std::hypot(b.vx,b.vy); if(v>1.6 && Luck()<dt*v*.55) b.vz+=.5+Luck()*std::min(2.6,v*.42); }
            const double v=std::hypot(b.vx,b.vy); if(v<.06 && std::abs(b.vz)<.3 && nz>.95 && k.wind<.5) { b.sleeps=true; b.vx=b.vy=b.vz=0.; }
            Spin(b.q,-my/b.r,mx/b.r,0.);
        } else Spin(b.q,-b.vy*dt/b.r*.6,b.vx*dt/b.r*.6,0.);
        if(sea && k.floats && from>b.r*.5 && b.z<=b.r*.5 && b.vz<-1.2) signs.push_back({Sign::Splash,b.x,b.y,0.,std::min(1.,-b.vz/6.),int(b.sort)});
        if(b.gone>=1.) b.on=false;
    }
    // New tumbleweeds come in upwind, where he does not look yet, and only over dry open land of the desert and its edge.
    nextTumble-=dt; if(nextTumble>0. || hands.empty()) return;
    nextTumble=1.4+Luck()*3.6/std::max(.25,sky.wind*2.2); if(dry<.4) return;
    int now=0; for(const Roller& b:balls) now+=b.on && b.sort==Round::Tumble; if(now>=9) return;
    const Hand& h=hands[size_t(Luck()*.999*double(hands.size()))]; const double far=62.+Luck()*42.,side=(Luck()-.5)*85.,x=h.x-sky.wx*far-sky.wy*side,y=h.y-sky.wy*far+sky.wx*side;
    if(shape::Part(shape::Biome::Desert,x,y)+.6*shape::Part(shape::Biome::Steppe,x,y)<.45 || shape::Stream(x,y)<2.5 || Surface(x,y)<1.) return;
    double nx=0.,ny=0.; const double r=.30+Luck()*.24; if(solid && solid(x,y,Surface(x,y)+r,r+.4,nx,ny)) return;
    Roll(Round::Tumble,x,y,Surface(x,y)+r+.3,sky.wx*blow*.4,sky.wy*blow*.4,1.,r);
}

void Warm::Dust(double dt,const Sky& sky,std::span<const Hand> hands)
{
    const double heat=Ease(9.5,12.,sky.hour)*(1.-Ease(16.5,18.5,sky.hour))*(1.-std::min(1.,sky.wet*3.+sky.snow*3.));
    for(Whirl& w:whirls) {
        if(!w.on) continue;
        w.age+=dt; double near=1.e9; for(const Hand& h:hands) near=std::min(near,std::hypot(h.x-w.x,h.y-w.y));
        const bool ends=heat<.05 || near>380. || shape::Part(shape::Biome::Desert,w.x,w.y)+shape::Part(shape::Biome::Savanna,w.x,w.y)<.4; if(ends) w.life=std::min(w.life,w.age+3.);
        w.much=Ease(0.,4.,w.age)*(1.-Ease(w.life-4.,w.life,w.age)); if(w.age>=w.life) { w.on=false; continue; }
        // It wanders: with the wind, in bends, a little towards him when he is close, for he wants to be in it.
        w.way+=(std::sin(w.age*.37+w.r*9.)*.7+std::sin(w.age*.83+w.high)*.5)*dt; double vx=sky.wx*1.6+std::cos(w.way)*2.4,vy=sky.wy*1.6+std::sin(w.way)*2.4;
        for(const Hand& h:hands) { const double dx=h.x-w.x,dy=h.y-w.y,d=std::hypot(dx,dy); if(d>8. && d<70.) { vx+=dx/d*1.1; vy+=dy/d*1.1; } }
        w.x+=vx*dt; w.y+=vy*dt; w.z+=(Surface(w.x,w.y)-w.z)*std::min(1.,dt*4.);
    }
    nextWhirl-=dt; if(nextWhirl>0. || hands.empty()) return;
    nextWhirl=9.+Luck()*16.; if(heat<.3) return;
    for(Whirl& w:whirls) if(!w.on) {
        const Hand& h=hands[size_t(Luck()*.999*double(hands.size()))]; const double a=Luck()*6.2832,far=70.+Luck()*150.,x=h.x+std::cos(a)*far,y=h.y+std::sin(a)*far;
        if(shape::Part(shape::Biome::Desert,x,y)+.7*shape::Part(shape::Biome::Savanna,x,y)<.6 || shape::Stream(x,y)<3. || Surface(x,y)<1.) return;
        w=Whirl{}; w.on=true; w.x=x; w.y=y; w.z=Surface(x,y); w.way=Luck()*6.28; w.r=1.1+Luck()*1.9; w.high=16.+Luck()*30.; w.life=35.+Luck()*50.; return;
    }
}

void Warm::Springs(double dt,std::span<const Hand> hands)
{
    for(Geyser& g:geysers) {
        double near=1.e9; for(const Hand& h:hands) near=std::min(near,std::hypot(h.x-g.x,h.y-g.y)); if(near>600.) continue;
        g.t+=dt; const auto to=[&](Geyser::State s) { g.state=s; g.t=0.; };
        if(g.sea) {      // the sea has its own beat: it sucks, it holds its breath, it blows. Whoever stands beside it hardly waits
            if(g.state==Geyser::Sleeps) { g.high=0.; if(g.t>(near<14.?3.2:g.wait)) { to(Geyser::Stirs); signs.push_back({Sign::Rumble,g.x,g.y,g.z,g.size,1}); } }
            else if(g.state==Geyser::Stirs) { g.high=0.; if(g.t>1.1) { to(Geyser::Blows); g.wait=5.+Luck()*7.; signs.push_back({Sign::Blow,g.x,g.y,g.z,g.size,1}); } }
            else { g.high=g.size*10.5*Ease(0.,.28,g.t)*(1.-Ease(1.1,2.6,g.t)); if(g.t>2.7) to(Geyser::Sleeps); }
            continue;
        }
        switch(g.state) {
        case Geyser::Sleeps: g.high=0.; if((near<13.+g.size*2. && g.t>2.) || g.t>g.wait) { to(Geyser::Stirs); signs.push_back({Sign::Rumble,g.x,g.y,g.z,g.size,0}); } break;
        case Geyser::Stirs: g.high=.6*g.size*Ease(.2,2.2,g.t)*(.6+.4*std::sin(g.t*11.)); if(g.t>2.4) { to(Geyser::Blows); signs.push_back({Sign::Blow,g.x,g.y,g.z,g.size,0}); } break;
        case Geyser::Blows: g.high=g.size*(15.+3.*std::sin(g.t*3.1))*Ease(0.,.7,g.t)*(1.-Ease(4.6,6.6,g.t)); if(g.t>6.6) to(Geyser::Rests); break;
        case Geyser::Rests: g.high=0.; if(g.t>9.) { to(Geyser::Sleeps); g.wait=45.+Luck()*70.; } break;
        }
    }
}
double Warm::Lift(double x,double y,double z) const
{
    for(const Geyser& g:geysers) if(g.state==Geyser::Blows && std::hypot(x-g.x,y-g.y)<.9+.7*g.size && z<g.z+g.high*.75) return 4.+7.*(1.-std::clamp((z-g.z)/std::max(1.,g.high*.75),0.,1.));
    return 0.;
}

void Warm::Flush(double x,double y,double z,int sort,int many,bool back)
{
    Covey* use=nullptr; for(Covey& c:coveys) { if(c.t>=0. && std::hypot(c.x-x,c.y-y)<9. && c.t<14.) return; if(c.t<0. && !use) use=&c; }
    if(!use) return;
    *use=Covey{x,y,z,0.,Luck()*6.2832,sort,std::clamp(many,3,16),uint32_t(Luck()*4.e9)|1u,back}; signs.push_back({Sign::Birds,x,y,z,many/14.,sort});
}
Bird Warm::At(const Covey& c,int i)
{
    const auto d=[&](int k) { return Hash(c.dice+uint32_t(i)*7919u+uint32_t(k)*104729u); };
    const auto at=[&](double t,double& x,double& y,double& z) {
        t=std::max(0.,t-d(0)*.55); const double side=(d(1)-.5)*2.,turn=c.turn+side*.55,up=9.+7.*d(2);
        // Out of the crown in all directions, then together in one bend, then on.
        const double burst=5.5*(1.-std::exp(-t*1.5)),a=d(3)*6.2832; const double fly=8.5+1.5*d(4); double hx,hy;
        const double R=26.+8.*d(5),w=fly/R; if(t<11.) { hx=R*(std::sin(turn+w*t)-std::sin(turn)); hy=-R*(std::cos(turn+w*t)-std::cos(turn)); }
        else { const double e=t-11.,q=turn+w*11.; hx=R*(std::sin(q)-std::sin(turn))+std::cos(q)*fly*e; hy=-R*(std::cos(q)-std::cos(turn))+std::sin(q)*fly*e; }
        x=c.x+std::cos(a)*burst+hx; y=c.y+std::sin(a)*burst+hy; z=c.z+(d(6)-.5)*2.5+up*(1.-std::exp(-t*.55))+std::max(0.,t-11.)*1.1+.35*std::sin(t*2.1+d(7)*6.);
        if(c.back) { const double k=Ease(10.,17.,t); x+=(c.x+std::cos(a)*1.6-x)*k; y+=(c.y+std::sin(a)*1.6-y)*k; z+=(c.z+(d(6)-.5)*1.5-z)*k; }
    };
    double x,y,z,x1,y1,z1; at(c.t,x,y,z); at(c.t+.12,x1,y1,z1); double x2,y2,z2; at(c.t+.6,x2,y2,z2);
    const double yaw=std::atan2(y1-y,x1-x),on=std::atan2(y2-y1,x2-x1); double bend=on-yaw; while(bend>3.14159265) bend-=6.2831853; while(bend<-3.14159265) bend+=6.2831853;
    const double climb=z1-z; const double rate=climb>.02?17.:9.; return {x,y,z,yaw,std::clamp(bend*1.3,-1.,1.),c.t*rate+d(8)*6.28};
}

void Warm::Step(double dt,const Sky& sky,std::span<const Hand> hands,const Solid& solid)
{
    signs.clear(); if(dt<=0.) return;
    dt=std::min(dt,.05); Balls(dt,sky,hands,solid); Dust(dt,sky,hands); Springs(dt,hands);
    for(Covey& c:coveys) if(c.t>=0.) { c.t+=dt; if(c.t>(c.back?19.:26.)) c.t=-1.; }
}
}
