#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace mate
{
constexpr double Pi=3.14159265358979323846,Near=26.,Field=17.,Strikes=.30;
double Around(double a) { return std::remainder(a,2.*Pi); }
}
using namespace mate;

int Mates::Add(Game& g,double x,double y,double yaw)
{
    Mate m;
    m.homeX=m.x=x; m.homeY=m.y=y; m.homeZ=m.z=g.Floor(x,y,1000.); m.homeYaw=m.yaw=yaw;
    m.ball=g.AddProp(Toy::Ball,x+.62*std::cos(yaw),y+.62*std::sin(yaw),yaw,Size);
    all.push_back(m);
    return int(all.size())-1;
}

void Mates::Restart()
{
    for(Mate& m:all) {
        Mate at;
        at.homeX=at.x=m.homeX; at.homeY=at.y=m.homeY; at.homeZ=at.z=m.homeZ; at.homeYaw=at.yaw=m.homeYaw; at.ball=m.ball;
        m=at;
    }
    last=-1;
}

bool Mates::Holds(int prop) const
{
    for(const Mate& m:all) if(m.ball==prop) return true;
    return false;
}

// Straight there, as far as nothing is in the way. False when it cannot get on.
bool Mates::Go(const Game& g,Mate& m,double toX,double toY,double most,double dt)
{
    const double dx=toX-m.x,dy=toY-m.y,d=std::hypot(dx,dy);
    if(d<.02) { m.speed=std::max(0.,m.speed-9.*dt); return true; }
    m.speed=std::min({most,m.speed+7.*dt,std::sqrt(2.*6.*d)+.25});
    const double to=std::atan2(dy,dx),step=std::min(d,m.speed*dt);
    m.yaw=Around(m.yaw+std::clamp(Around(to-m.yaw),-11.*dt,11.*dt));
    const double nx=m.x+dx/d*step,ny=m.y+dy/d*step,ax=m.x+dx/d*.35,ay=m.y+dy/d*.35;
    const double land=g.Floor(ax,ay,m.z+.5);
    if(g.Obstructed(ax,ay,m.z+.45,.25) || std::abs(land-m.z)>.55 || land<.35) { m.speed=0.; return false; }
    m.x=nx; m.y=ny; m.z=g.Floor(nx,ny,m.z+.5);
    return true;
}

// To where he is, or a little ahead of him when he runs; softer when he is close.
void Mates::Pass(Game& g,Mate& m)
{
    Prop& p=g.props[size_t(m.ball)];
    if(p.body<0) return;
    const Pose& he=g.fleet[Foot];
    body::Body& b=g.bodies.bodies[size_t(p.body)];
    const double tx=he.x+std::cos(he.yaw)*he.speed*.5,ty=he.y+std::sin(he.yaw)*he.speed*.5;
    const double dx=tx-p.x,dy=ty-p.y,d=std::max(.4,std::hypot(dx,dy)),v=std::min(8.,2.2+.42*d);
    b.v={dx/d*v,dy/d*v,std::min(1.5,.25+.07*d)};
    b.w={-dy/d*v/(.6*Size),dx/d*v/(.6*Size),0.};
    b.calm=0.; b.touched=false;
    g.bodies.Wake(p.body);
    p.awake=true; p.rest=0.;
    ++passes; ++m.turn; last=int(&m-all.data()); m.bored=0.;
}

void Mates::Step(Game& g,double dt)
{
    if(all.empty()) return;
    const Pose& p=g.Player();
    const bool walks=g.active==Foot && !g.space.aboard && g.rail.aboard<0 && !g.Swimming();
    const double half=walks?.3:g.Ride().width*.5,nose=walks?.3:g.Ride().length*.5,go=p.speed,dirX=std::cos(p.yaw)*(go<0.?-1.:1.),dirY=std::sin(p.yaw)*(go<0.?-1.:1.),fast=std::abs(go);
    for(Mate& m:all) {
        const double hisX=p.x-m.homeX,hisY=p.y-m.homeY;
        if(std::abs(hisX)+std::abs(hisY)>120.) { if(m.plays) { m.plays=false; m.x=m.homeX; m.y=m.homeY; m.z=m.homeZ; m.yaw=m.homeYaw; m.speed=0.; m.doing=Doing::Stand; m.turn=0; } continue; }
        m.age+=dt; m.met+=dt;
        if(m.ball<0 || m.ball>=int(g.props.size())) continue;
        Prop& ball=g.props[size_t(m.ball)];
        if(ball.gone || ball.body<0) { m.plays=false; continue; }
        // Out of the way of what he drives, or when he runs right through: to the side, in good time.
        const double ox=m.x-p.x,oy=m.y-p.y,ahead=ox*dirX+oy*dirY,side=dirX*oy-dirY*ox,clear=half+(walks?.45:1.5);
        if(fast>(walks?4.:1.2) && std::abs(p.z-m.z)<3. && ahead>-nose-.8 && ahead<nose+2.5+fast*1.2 && std::abs(side)<clear) {
            const double way=side<0.?-1.:1.,time=std::max(.10,(ahead-nose-.5)/std::max(1.,fast)),need=clear-std::abs(side)+.2,v=std::clamp(need/time,3.,13.);
            m.x-=dirY*way*v*dt; m.y+=dirX*way*v*dt; m.z=g.Floor(m.x,m.y,m.z+.6);
            m.yaw=Around(std::atan2(dirX*way,-dirY*way)); m.speed=v; m.doing=Doing::Run; m.age=0.; m.plays=true; ++dodged;
            continue;
        }
        const double far=std::hypot(p.x-m.x,p.y-m.y),bx=ball.x-m.x,by=ball.y-m.y,toBall=std::hypot(bx,by),hisBall=std::hypot(ball.x-p.x,ball.y-p.y);
        const double rolls=std::hypot(ball.vx,ball.vy),ballOut=std::hypot(ball.x-m.homeX,ball.y-m.homeY);
        const auto say=[&](Doing what) { if(m.doing!=what) { m.doing=what; m.age=0.; } };
        const auto face=[&](double a,double quick) { m.yaw=Around(m.yaw+std::clamp(Around(a-m.yaw),-quick*dt,quick*dt)); };
        if(m.doing==Doing::Kick) {
            // The foot meets the ball a moment after it began to swing.
            m.speed=0.;
            if(!m.struck) face(std::atan2(p.y-m.y,p.x-m.x),9.);
            if(!m.struck && m.age>=Strikes) { m.struck=true; if(toBall<1.15) Pass(g,m); }
            if(m.age>.72) say(m.turn%4==0 && m.struck?Doing::Cheer:Doing::Stand);
            continue;
        }
        const bool plays=walks && far<Near && std::hypot(hisX,hisY)<Field+6.;
        if(plays && !m.plays) { m.plays=true; m.turn=0; m.bored=0.; say(Doing::Wave); }
        if(!plays) {
            // Home, and the ball with it when nobody looks for it any more.
            m.bored+=dt;
            if(std::hypot(m.x-m.homeX,m.y-m.homeY)>.35 && m.stuck<2.) { if(!Go(g,m,m.homeX,m.homeY,2.6,dt)) m.stuck+=dt; say(Doing::Run); }
            else {
                m.stuck=0.; m.speed=0.; say(Doing::Stand); face(m.homeYaw,4.);
                if(m.plays && std::hypot(m.x-m.homeX,m.y-m.homeY)<.4) { m.plays=false; m.turn=0; }
            }
            continue;
        }
        if((m.doing==Doing::Cheer && m.age<1.9) || (m.doing==Doing::Wave && m.age<2.1 && toBall>1.2)) { m.speed=0.; face(std::atan2(p.y-m.y,p.x-m.x),8.); continue; }
        m.left=std::max(0.,m.left-dt);
        // Whose ball is it? The child's, when it comes this way, or when he has let it lie.
        const double comes=rolls>.4?-(ball.vx*bx+ball.vy*by)/(rolls*std::max(.1,toBall)):0.;
        const bool his=hisBall<1.5 && hisBall<toBall;
        m.bored=his || toBall<1.2?m.bored+dt:0.;
        const bool mine=ballOut<Field && std::abs(ball.z-m.z)<1.2 && !his && ((comes>.55 && toBall<16.) || hisBall>2.2) && m.left<=0.;
        if(mine) {
            // Behind the ball as seen from him, and then a kick.
            const double ux=(ball.x-p.x)/std::max(.1,hisBall),uy=(ball.y-p.y)/std::max(.1,hisBall),lead=std::min(.6,toBall*.12);
            const double tx=ball.x+ball.vx*lead+ux*.46,ty=ball.y+ball.vy*lead+uy*.46;
            if(toBall<.95 && rolls<4.5) {
                // What still rolls is stopped with a foot first.
                if(rolls>.5) { body::Body& b=g.bodies.bodies[size_t(ball.body)]; const double keep=std::exp(-7.*dt); b.v.x*=keep; b.v.y*=keep; b.w=b.w*keep; }
                if(std::hypot(tx-m.x,ty-m.y)<.40 || m.stuck>.5) {
                    m.speed=0.; face(std::atan2(ball.y-m.y,ball.x-m.x),10.);
                    if(rolls<.8) { say(Doing::Kick); m.age=0.; m.struck=false; m.left=1.3; m.stuck=0.; }
                    else say(Doing::Stand);
                    continue;
                }
            }
            if(Go(g,m,tx,ty,toBall>4.?4.6:3.2,dt)) m.stuck=0.; else { m.stuck+=dt; if(m.stuck>1.5) { m.left=3.; m.stuck=0.; } }
            say(Doing::Run);
            continue;
        }
        // It lies too far out: the ball comes back by itself as soon as he does not look, and until then the child points where it is.
        if(ballOut>Field+4. && hisBall>5.) { m.met=m.met>30.?0.:m.met; if(m.met>5. && m.met-dt<=5.) { g.PutBack(ball); m.met=6.; } }
        // His ball: a few metres away from him, ready for it.
        const double hx=m.x-p.x,hy=m.y-p.y,h=std::max(.2,std::hypot(hx,hy));
        double wx=p.x+hx/h*6.5,wy=p.y+hy/h*6.5;
        const double wide=std::hypot(wx-m.homeX,wy-m.homeY);
        if(wide>9.) { wx=m.homeX+(wx-m.homeX)*9./wide; wy=m.homeY+(wy-m.homeY)*9./wide; }
        if((h<3.6 || h>10. || m.doing==Doing::Run) && std::hypot(wx-m.x,wy-m.y)>.5 && m.stuck<.6) { if(!Go(g,m,wx,wy,2.8,dt)) m.stuck+=dt; say(Doing::Run); }
        else {
            m.stuck=std::max(0.,m.stuck-dt*.3); m.speed=0.; face(std::atan2(p.y-m.y,p.x-m.x),6.);
            if(m.bored>9.) { m.bored=0.; say(Doing::Wave); } else say(Doing::Stand);
        }
    }
}
}
