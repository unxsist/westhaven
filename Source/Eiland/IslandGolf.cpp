#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace golf
{
constexpr double Circle=6.283185307179586;
double Held(double v,double a,double b) { return std::min(b,std::max(a,v)); }
double Bent(double a) { while(a>Circle*.5) a-=Circle; while(a<-Circle*.5) a+=Circle; return a; }
// How far out it lies on its green: below 1 it is on the grass.
double Out(const Golf::Green& g,double x,double y)
{
    const double u=(x-g.cx)/g.a,v=(y-g.cy)/g.b;
    if(g.wave<0) return std::max(std::fabs(u),std::fabs(v));
    // The same line as golf() in Tools/ship/sport.py.
    const double X=std::pow(std::fabs(u),1./.7),Y=std::pow(std::fabs(v),1./.7),far=std::pow(X*X+Y*Y,.35);
    const double way=std::atan2(v<0.?-Y:Y,u<0.?-X:X);
    return far/(1.+.10*std::sin(way*3.+g.wave)+.06*std::sin(way*5.+2.*g.wave));
}
// The red block on the roof of his house, with a tunnel through it.
constexpr double BlockX0=.2,BlockX1=.5,BlockY0=19.,BlockY1=20.4,GateY=19.7,GateHalf=.17;
}
using namespace golf;

Golf::Green Golf::Of(int course,int hole)
{
    if(course) {
        constexpr double g[6][4]={{12.2,22.8,1.15,2.3},{16.6,21.6,1.4,3.6},{11.9,17.2,1.2,2.2},{16.9,14.2,1.3,2.6},{11.8,10.4,1.2,3.4},{16.2,7.6,1.9,2.}};
        const int k=std::min(5,std::max(0,hole));
        return {g[k][0],g[k][1],g[k][2],g[k][3],k,g[k][0]+.3*std::sin(k*2.),g[k][1]-g[k][3]*.55,g[k][0]-.1,g[k][1]+g[k][3]*.58};
    }
    constexpr double h[3][4]={{-3.4,20.4,-.9,18.3},{.3,17.4,-3.3,19.7},{3.6,20.1,-2.2,19.55}};
    const int k=std::min(2,std::max(0,hole));
    return {.1,18.9,4.5,2.5,-1,h[k][0],h[k][1],h[k][2],h[k][3]};
}
double Golf::Floor(int course) { return course?43.055:HomeZ+9.814; }
double Golf::BaseX(int course) { return course?LinerX:HomeX; }
double Golf::BaseY(int course) { return course?LinerY:HomeY; }

bool Golf::Roll(Ball& b,double dt)
{
    b.t+=dt;
    if(b.sunk>=0.) { b.sunk+=dt; return false; }
    const Green g=Of(b.course,b.hole);
    const int parts=std::max(1,int(std::ceil(std::hypot(b.vx,b.vy)*dt/.03)));
    const double s=dt/parts;
    for(int i=0;i<parts;i++) {
        const double dx=g.hx-b.x,dy=g.hy-b.y,far=std::hypot(dx,dy),pace=std::hypot(b.vx,b.vy);
        if(far<Cup+.05 && pace<3.6) { b.sunk=0.; b.x=g.hx; b.y=g.hy; b.vx=b.vy=0.; return false; }
        // The hole pulls a little at a ball that comes by slowly.
        if(far<.62 && pace<2.4 && far>.01) { b.vx+=dx/far*3.1*s; b.vy+=dy/far*3.1*s; }
        const double slow=std::max(0.,pace-1.45*s)/std::max(1.e-6,pace);
        b.vx*=slow; b.vy*=slow;
        const double wasX=b.x,wasY=b.y;
        b.x+=b.vx*s; b.y+=b.vy*s;
        const double edge=1.-(Radius+.05)/std::min(g.a,g.b);
        if(Out(g,b.x,b.y)>edge) {
            // Back off the wooden rim.
            const double e=.01,nx=(Out(g,b.x+e,b.y)-Out(g,b.x-e,b.y)),ny=(Out(g,b.x,b.y+e)-Out(g,b.x,b.y-e)),n=std::max(1.e-9,std::hypot(nx,ny));
            const double into=(b.vx*nx+b.vy*ny)/n;
            if(into>0.) { b.vx-=1.72*into*nx/n; b.vy-=1.72*into*ny/n; if(into>.25) ++b.walls; }
            b.x=wasX; b.y=wasY;
            for(int k=0;k<8 && Out(g,b.x,b.y)>edge;k++) { b.x-=.01*nx/n; b.y-=.01*ny/n; }
        }
        if(b.course==0 && b.x>BlockX0-Radius && b.x<BlockX1+Radius && b.y>BlockY0-Radius && b.y<BlockY1+Radius) {
            const bool was=wasX>BlockX0-Radius && wasX<BlockX1+Radius;
            if(std::fabs(b.y-GateY)<GateHalf) { if(was) { b.vy*=std::exp(-s*20.); b.y+=(GateY-b.y)*std::min(1.,s*12.); } }      // through the tunnel
            else { if(was) b.vy*=-.72; else b.vx*=-.72; b.x=wasX; b.y=wasY; ++b.walls; }
        }
    }
    return std::hypot(b.vx,b.vy)>.04;
}

double Golf::Aimed() const
{
    const Green g=Of(course,hole);
    const double to=std::atan2(g.hy-ball.y,g.hx-ball.x),off=Bent(aim-to);
    return std::fabs(off)<.17?Bent(to+off*.35):aim;
}

void Golf::Tee()
{
    const Green g=Of(course,hole);
    const int walls0=ball.walls;
    ball=Ball{}; ball.on=true; ball.course=course; ball.hole=hole; ball.x=g.tx; ball.y=g.ty; ball.walls=walls0;
    aim=std::atan2(g.hy-g.ty,g.hx-g.tx)+(hole%2?.3:-.3);                // not quite right: turning the arrow is the game
    state=Aim; at=0.; strokes=0; hold=power=0.; charging=there=false; swing=0.;
}

void Golf::Begin(Game& g)
{
    if(state!=Off) return;
    course=g.fleet[Foot].z>30.?1:0; hole=0; total=0; leave=false;
    Tee();
}

void Golf::Keys(Game& g,Control& c)
{
    if(state==Off) return;
    const Pose& me=g.fleet[Foot];
    if(g.active!=Foot || g.riding>=0 || g.swim || std::hypot(me.x-BaseX(course)-ball.x,me.y-BaseY(course)-ball.y)>30.) { state=Off; ball.on=false; return; }
    leave=leave || c.use;
    c.use=c.jump=c.boost=c.build=false;
}

void Golf::Leave(Game& g)
{
    state=Off; ball.on=false; leave=false;
    Pose& me=g.fleet[Foot];
    for(const Spot3& s:g.spots) if(!std::strcmp(s.id,"minigolf") && std::fabs(s.z-me.z)<2.) {
        g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=s.x; g.hoistTo.y=s.y; g.hoistTo.z=s.z; g.hoistTo.yaw=me.yaw; g.hoist=g.hoistTime=.55; g.hoistArc=.5;
    }
}

bool Golf::Step(Game& g,const Control& c,double dt)
{
    if(state==Off) return false;
    at+=dt;
    Pose& me=g.fleet[Foot];
    if(leave && at>.3) { Leave(g); return true; }
    leave=false;
    const double bx=BaseX(course),by=BaseY(course);
    if(state==Aim) {
        aim=Bent(aim+Held(c.steer,-1.,1.)*(charging?.5:1.25)*dt);
        const bool down=c.up>.5 || c.go>.5;
        if(down && at>.35 && there) {
            charging=true; hold+=dt;
            const double turn=std::fmod(hold/1.25,2.); power=turn<1.?turn:2.-turn;
        } else if(charging) {
            charging=false; hold=0.;
            const double way=Aimed(),pace=1.25+4.5*power;
            ball.vx=pace*std::cos(way); ball.vy=pace*std::sin(way); ball.t=0.;
            state=Hit; at=0.; ++strokes; ++total;
        }
        swing+=((charging?-.35-.95*power:0.)-swing)*(1.-std::exp(-dt*14.));
    } else if(state==Hit) {
        // The club comes down; the ball goes when it is there.
        swing+=11.*dt;
        if(swing>=0.) { state=Rolls; at=0.; ++hits; hard=power; told=false; tell=ball; power=0.; }
    } else {
        swing+=((state==Rolls && at<.5?.7:0.)-swing)*(1.-std::exp(-dt*9.));
        const int before=ball.walls;
        const bool moves=Roll(ball,dt);
        if(ball.walls!=before) ++walls;
        if(state==Rolls) {
            if(ball.sunk>=0.) { state=Sunk; at=0.; ++sinks; if(strokes==1) ++aces; }
            else if(!moves || at>14.) {
                // It lies still: he walks up to it and may go again, with the arrow half on its way to the hole.
                const Green q=Of(course,hole);
                ball.vx=ball.vy=0.; aim=std::atan2(q.hy-ball.y,q.hx-ball.x)+(strokes%2?-.22:.22); state=Aim; at=0.; there=false;
            }
        } else if(at>2.1) {
            if(++hole<Holes(course)) Tee();
            else { hole=0; ++rounds; Leave(g); return true; }
        }
    }
    // He stands behind the ball and looks where the arrow points.
    const double k=1.-std::exp(-dt*12.),back=.62;
    double gait=0.;
    if(state==Aim || state==Hit) {
        const double dx=bx+ball.x-back*std::cos(aim)-me.x,dy=by+ball.y-back*std::sin(aim)-me.y,far=std::hypot(dx,dy);
        there=there?far<1.:far<.12;
        if(there) { me.x+=dx*k; me.y+=dy*k; me.yaw=Bent(me.yaw+Bent(aim-me.yaw)*k); }
        else { gait=Held(far*3.,1.2,4.4); me.x+=dx/far*std::min(far,gait*dt); me.y+=dy/far*std::min(far,gait*dt); me.yaw=Bent(me.yaw+Bent((far>.7?std::atan2(dy,dx):aim)-me.yaw)*k); }
    }
    me.z+=(Floor(course)-me.z)*k;
    me.speed=me.vz=me.pitch=me.bank=0.; g.airborne=false; g.airTime=0.; g.motion.gait=gait; g.motion.squat=0.; g.motion.lean*=std::exp(-dt*8.);
    const double ahead=state==Aim || state==Hit?.9:0.;
    g.framing.hold=true; g.framing.x=bx+ball.x+ahead*std::cos(aim); g.framing.y=by+ball.y+ahead*std::sin(aim); g.framing.z=Floor(course)+.45; g.framing.yaw=aim; g.framing.tilt=-.36; g.framing.away=state==Aim || state==Hit?4.1:4.6;
    return true;
}

void Golf::Heard(int who,const Ball& b)
{
    if(who<0 || who>=int(others.size()) || !std::isfinite(b.x+b.y+b.vx+b.vy)) return;
    Ball& o=others[size_t(who)];
    o=b; o.on=true; o.course=b.course?1:0; o.hole=std::min(Holes(o.course)-1,std::max(0,b.hole)); o.t=0.; o.sunk=-1.; o.walls=0;
    const Green g=Of(o.course,o.hole);
    o.x=Held(o.x,g.cx-g.a,g.cx+g.a); o.y=Held(o.y,g.cy-g.b,g.cy+g.b);
    const double pace=std::hypot(o.vx,o.vy); if(pace>6.) { o.vx*=6./pace; o.vy*=6./pace; }
}

void Golf::Around(double dt)
{
    for(Ball& o:others) if(o.on) {
        const bool in=o.sunk>=0.;
        Roll(o,dt);
        if(!in && o.sunk>=0.) ++sinks;
        if(o.sunk>1.6 || o.t>60.) o.on=false;
    }
}
}
