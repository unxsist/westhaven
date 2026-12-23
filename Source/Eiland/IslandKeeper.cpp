#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace keep
{
constexpr double Pi=3.14159265358979323846,Reach=78.,Fall=.44,Down=9.81;
double Turned(double a) { return std::remainder(a,2.*Pi); }
double Smooth(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
}

double Keeper::GoalX(int side) { return PitchX+(side?52.5:-52.5); }

void Keeper::Restart()
{
    const int b=ball;
    *this=Keeper();
    ball=b;
}

void Keeper::Step(Game& g,double dt)
{
    using namespace keep;
    const Pose& p=g.Player();
    if(g.stadion.open) { plays=false; if(std::abs(p.x-PitchX)<Reach+40.) Nets(g,dt); return; }      // there are two whole teams now; the nets still hold the big ball
    if(ball<0) {
        // The small football near the east goal is his.
        for(int i=0;i<int(g.props.size());i++) if(g.props[size_t(i)].kind==Toy::Football && g.props[size_t(i)].size<.6 && std::abs(g.props[size_t(i)].hx-GoalX(1))<20.) ball=i;
        if(ball<0) { ball=-2; }
        x=GoalX(1)-.9; y=0.; z=Ground+.16; yaw=Pi; scored_=g.goals;
    }
    if(ball<0) return;
    plays=std::abs(p.x-PitchX)<Reach && std::abs(p.y)<64. && p.z<Ground+30.;
    if(!plays) { if(tilt!=0. || std::abs(y)>.01) { const int b=ball,s=shots,k=kicks,h=held; Restart(); ball=b; shots=s; kicks=k; held=h; x=GoalX(1)-.9; z=Ground+.16; yaw=Pi; } scored_=g.goals; return; }
    Kick(g,dt);
    Nets(g,dt);
    Mind(g,dt);
}

// Running into the ball is a kick. When he looks at a goal it is a shot, a little better aimed than he did.
void Keeper::Kick(Game& g,double dt)
{
    using namespace keep;
    Prop& toy=g.props[size_t(ball)];
    if(toy.gone || toy.body<0) return;
    body::Body& b=g.bodies.bodies[size_t(toy.body)];
    const Pose& p=g.Player();
    wait_=std::max(0.,wait_-dt);
    const double ox=toy.x-p.x,oy=toy.y-p.y,d=std::hypot(ox,oy),fx=std::cos(p.yaw),fy=std::sin(p.yaw);
    if(fly_>0.) {
        // On its way: straight to where it was aimed, as a ball flies.
        fly_-=dt;
        const double left=fly_+.02;
        if(b.touched && fly_<.0) fly_=0.;
        const double vx=(aimX_-b.x.x)/left,vy=(aimY_-b.x.y)/left;
        if(left>.12 && vx*b.v.x+vy*b.v.y>0. && std::hypot(vx,vy)<34.) { b.v.x=vx; b.v.y=vy; b.v.z=(aimZ_-b.x.z)/left+.5*Down*left; }
        else fly_=0.;
    }
    const bool walks=g.active==Foot && !g.space.aboard && g.rail.aboard<0 && !g.Swimming();
    if(walks && wait_<=0. && d<.86 && p.speed>1.7 && ox*fx+oy*fy>-.05 && std::abs(p.z-toy.z)<.9) {
        ++kicks; wait_=.55; idle_=0.; clap_=0.;
        int goal=-1; double best=.52;
        for(int s=0;s<2;s++) {
            const double gx=GoalX(s)-toy.x,far=std::hypot(gx,toy.y),off=std::abs(Turned(std::atan2(-toy.y,gx)-p.yaw));
            const double wide=std::atan2(4.,far)+.78;
            if(far<48. && std::abs(gx)>1.5 && (s?gx>0.:gx<0.) && off<wide && off/wide<best+.6) { best=off/wide; goal=s; }
        }
        if(goal>=0) {
            const double gx=GoalX(goal)+(goal?1.:-1.)*.8,run=gx-toy.x,far=std::hypot(run,toy.y);
            const double where=toy.y+run*std::tan(std::clamp(Turned(p.yaw-(goal?0.:Pi)),-1.2,1.2));
            // Straight at the middle is dull: a shot goes to a side.
            const double side=std::abs(where)>.6?(where>0.?1.:-1.):((shots&1)?1.:-1.);
            aimX_=gx; aimY_=side*std::clamp(std::abs(where),1.7,3.1); aimZ_=Ground+.5+.45*double((shots*7+3)%4);
            fly_=far/std::clamp(10.+.22*far,11.,19.);
            b.v={(aimX_-b.x.x)/fly_,(aimY_-b.x.y)/fly_,(aimZ_-b.x.z)/fly_+.5*Down*fly_};
        } else {
            const double v=std::min(9.,4.5+p.speed);
            b.v={fx*v,fy*v,2.2};
        }
        b.w={-b.v.y/Size*.5,b.v.x/Size*.5,0.};
        b.calm=0.;
        g.bodies.Wake(toy.body);
        toy.awake=true; toy.rest=0.;
        return;
    }
    // He runs past it by a step or so: the ball rolls to his foot. A young child aims at the ball, not at the middle of it.
    if(walks && wait_<=0. && p.speed>1.7 && std::abs(p.z-toy.z)<.9 && std::hypot(b.v.x,b.v.y)<3.4) {
        const double ahead=ox*fx+oy*fy,side=fx*oy-fy*ox;
        if(ahead>.15 && ahead<1.6+p.speed*.5 && std::abs(side)>.4 && std::abs(side)<1.9) {
            const double go=std::min(3.2,(std::abs(side)-.3)/std::max(.12,(ahead-.5)/p.speed)),to=side>0.?-1.:1.,keep=std::exp(-14.*dt);
            b.v.x=b.v.x*keep-fy*to*go*(1.-keep); b.v.y=b.v.y*keep+fx*to*go*(1.-keep);
            b.w={-b.v.y/Size,b.v.x/Size,0.}; b.calm=0.;
            g.bodies.Wake(toy.body); toy.awake=true; toy.rest=0.;
        }
    }
    // The big ball comes past: the small one skips aside, or it would throw it off its line.
    for(const Prop& other:g.props) {
        if(&other==&toy || other.kind!=Toy::Football || !other.awake || other.body<0) continue;
        const double ax=b.x.x-other.x,ay=b.x.y-other.y,far=std::hypot(ax,ay);
        if(far>3.2 || ax*other.vx+ay*other.vy<0. || std::hypot(other.vx,other.vy)<1.) continue;
        const double v=std::hypot(other.vx,other.vy),side=other.vx*ay-other.vy*ax>=0.?1.:-1.;
        if(b.ghost<=0.) { b.v={-other.vy/v*side*5.,other.vx/v*side*5.,1.6}; g.bodies.Wake(toy.body); toy.awake=true; fly_=0.; }
        b.ghost=std::max(b.ghost,.5);
    }
    // Lying about while he does something else, or far away: back on the spot.
    const bool home=std::hypot(toy.x-toy.hx,toy.y-toy.hy)<.6,rolls=std::hypot(b.v.x,b.v.y)>.5;
    idle_=home || rolls || d<2.6?0.:idle_+dt;
    const bool out=std::abs(toy.x-PitchX)>52.6 || std::abs(toy.y)>39.;
    if(idle_>(out?1.6:7.) && g.ballTimer<=0.) {
        idle_=0.; fly_=0.;
        g.PutBack(toy);
        b.x.z+=1.1; g.bodies.Moved(toy.body); g.bodies.Wake(toy.body); toy.z+=1.1; toy.awake=true;
    }
}

// The nets give way and hold what flies in.
void Keeper::Nets(Game& g,double dt)
{
    for(Net& n:net) n.push*=std::exp(-2.6*dt);
    for(Prop& toy:g.props) {
        if(toy.kind!=Toy::Football || toy.body<0 || !toy.awake) continue;
        body::Body& b=g.bodies.bodies[size_t(toy.body)];
        const int s=b.x.x>PitchX;
        const double out=s?1.:-1.,deep=(b.x.x-GoalX(s))*out,r=toy.size;
        if(deep<.2 || deep>3.4 || std::abs(b.x.y)>4.2 || b.x.z>Ground+3.4) continue;
        const double back=1.3+1.4*std::clamp((Ground+3.3-b.x.z)/3.24,0.,1.)-std::min(r,.5)*.9,v=b.v.x*out;
        if(deep>back && v>0.) {
            if(v>2.) { net[s]={b.x.x,b.x.y,b.x.z,std::min(1.1,v*.055),net[s].hits+1}; if(toy.size<.6) fly_=0.; }
            b.v.x*=-.10; b.v.y*=.25; b.v.z*=.4; b.w=b.w*.2;
        }
        if(std::abs(b.x.y)>4.-r*.8 && b.x.y*b.v.y>0. && deep>.3) { b.v.y*=-.2; }
    }
}

void Keeper::Mind(Game& g,double dt)
{
    using namespace keep;
    const Pose& p=g.Player();
    age+=dt;
    const double line=GoalX(1)-.9;
    const auto say=[&](Doing what) { if(doing!=what) { doing=what; age=0.; } };
    const auto face=[&](double a,double quick) { yaw=Turned(yaw+std::clamp(Turned(a-yaw),-quick*dt,quick*dt)); };
    z=std::max(Ground+.16,g.Floor(x,y,z+.6));
    // Out of the way of what he drives.
    const bool walks=g.active==Foot;
    if(!walks) {
        const double half=g.Ride().width*.5,nose=g.Ride().length*.5,go=p.speed,way=go<0.?-1.:1.,dx=std::cos(p.yaw)*way,dy=std::sin(p.yaw)*way,fast=std::abs(go);
        const double ox=x-p.x,oy=y-p.y,ahead=ox*dx+oy*dy,side=dx*oy-dy*ox,clear=half+1.7;
        if(fast>1.2 && std::abs(p.z-z)<4. && ahead>-nose-1. && ahead<nose+3.+fast*1.25 && std::abs(side)<clear) {
            const double to=side<0.?-1.:1.,time=std::max(.10,(ahead-nose-.5)/std::max(1.,fast)),need=clear-std::abs(side)+.2,v=std::clamp(need/time,3.,14.);
            x-=dy*to*v*dt; y+=dx*to*v*dt; yaw=Turned(std::atan2(dx*to,-dy*to)); speed=v;
            tilt*=std::exp(-9.*dt); hop=0.; ++dodged; comes_=false;
            say(Doing::Aside); return;
        }
    }
    // Does a ball come? The first one that will be over the line soon.
    double when=9.,where=0.; bool big=false;
    for(const Prop& toy:g.props) {
        if(toy.kind!=Toy::Football || toy.body<0 || !toy.awake) continue;
        const body::Body& b=g.bodies.bodies[size_t(toy.body)];
        if(b.v.x<3.5 || b.x.x>line) continue;
        const double t=(line-toy.size-b.x.x)/b.v.x,at=b.x.y+b.v.y*t;
        if(t<when && t<1.6 && std::abs(at)<4.6) { when=t; where=at; big=toy.size>.6; }
    }
    if(when<9. && !comes_ && (doing==Doing::Stand || doing==Doing::Jog || doing==Doing::Clap || doing==Doing::Cheer) && std::abs(x-line)<1.2) {
        comes_=true; ++shots;
        // One in four at the most is his, never two in a row, and never the first two.
        saves_=!big && shots>2 && misses>=2 && (misses>=4 || (shots*5)%7<2);
        from_=y;
        const double s=where>=0.?1.:-1.;
        if(big) to_=where-s*3.6;                                   // aside, with a jump
        else if(saves_) to_=where;
        else if(shots%3==0) to_=-s*2.4;                            // the wrong corner
        else to_=where-s*1.5;                                      // the right one, and just too short
        late_=saves_?0.:.06;
    }
    if(comes_ && doing!=Doing::Dive && doing!=Doing::Lie && when<Fall+.03-late_*.5) say(Doing::Dive);
    if(comes_ && doing!=Doing::Dive && when>8.) comes_=false;
    const double s=to_>=from_?1.:-1.;
    const double body_=std::max(0.,std::abs(to_-from_)-1.35);      // the arms do the rest
    if(doing==Doing::Dive) {
        const double t=age/Fall;
        y=from_+s*body_*Smooth(t); hop=.50*std::sin(Pi*std::clamp(t,0.,1.)); tilt=s*1.42*Smooth(t*1.25); speed=0.;
        face(Pi,12.);
        // In his hands?
        if(saves_ && ball>=0) {
            Prop& toy=g.props[size_t(ball)];
            if(toy.body>=0) {
                body::Body& b=g.bodies.bodies[size_t(toy.body)];
                if(b.x.x>line-.75 && b.v.x>0.) {
                    b.v={-4.6,-1.5*s,2.4}; b.w={0.,-6.,0.}; fly_=0.; saves_=false; misses=-1; ++saves; ++held; sad_=0.; clap_=0.;
                }
            }
        }
        if(t>=1.) say(Doing::Lie);
        return;
    }
    if(doing==Doing::Lie) { hop=0.; tilt=s*1.42; if(age>.75) say(Doing::Rise); return; }
    if(doing==Doing::Rise) {
        tilt=s*1.42*(1.-Smooth(age/.6));
        if(age>.62) { tilt=0.; comes_=false; if(misses<0) { misses=0; say(Doing::Cheer); } else { ++misses; say(Doing::Clap); } }
        return;
    }
    tilt=0.; hop=0.;
    const double his=std::atan2(p.y-y,p.x-x);
    if((doing==Doing::Clap || doing==Doing::Cheer) && age<(doing==Doing::Clap?1.7:2.)) { speed=0.; face(his,8.); return; }
    // Back to the middle of his goal, a little to the side the ball lies on.
    double want=0.;
    if(ball>=0) want=std::clamp(g.props[size_t(ball)].y*.10,-.9,.9);
    const double dx=line-x,dy=want-y,d=std::hypot(dx,dy);
    if(d>(doing==Doing::Jog?.08:.35)) {
        speed=std::min({4.2,speed+8.*dt,std::sqrt(8.*d)+.2});
        const double step=std::min(d,speed*dt);
        x+=dx/d*step; y+=dy/d*step; face(std::atan2(dy,dx),10.); say(Doing::Jog);
        return;
    }
    speed=0.; say(Doing::Stand); face(ball>=0?std::atan2(g.props[size_t(ball)].y-y,g.props[size_t(ball)].x-x):his,6.);
}
}
