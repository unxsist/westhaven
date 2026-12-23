#include "IslandVoetbal.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace voetbal
{
namespace
{
constexpr double Pi=3.14159265358979323846, Down=9.81, Roll=.42, Stop=.55, Reach=.80, HisReach=1.30, KeeperLine=.9, Dives=.46;
double Around(double a) { return std::remainder(a,2.*Pi); }
double Hold(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Smooth(double t) { t=Hold(t,0.,1.); return t*t*(3.-2.*t); }
double Toward(double from,double to,double step) { return from+Hold(Around(to-from),-step,step); }
struct Spot { double u,v; int number; };
// Where they belong, as seen by a team that plays towards +x: the goalkeeper, three at the back, two in the middle, two on the wings.
constexpr Spot Places[Eleven]={{-51.6,0.,1},{-27.,17.,2},{-31.,0.,3},{-27.,-17.,4},{-7.,9.,6},{-5.,-9.,8},{15.,20.,7},{15.,-20.,11}};
}

double Match::VelX(int who) const { if(who>=Men) { const Human& h=humans[size_t(who-Men)]; return h.speed*std::cos(h.yaw); } return men[size_t(who)].vx; }
double Match::VelY(int who) const { if(who>=Men) { const Human& h=humans[size_t(who-Men)]; return h.speed*std::sin(h.yaw); } return men[size_t(who)].vy; }

double Match::Space(int who) const
{
    double best=99.; const int t=Team(who); const double x=PosX(who),y=PosY(who);
    for(int i=0;i<Everyone;i++) if(On(i) && Team(i)!=t) best=std::min(best,std::hypot(PosX(i)-x,PosY(i)-y));
    return best;
}

int Match::Nearest(double x,double y,int team,bool keepers,bool people) const
{
    int who=-1; double best=1.e9;
    for(int i=0;i<(people?Everyone:Men);i++) {
        if(!On(i) || Team(i)!=team || (!keepers && i<Men && i%Eleven==0)) continue;
        const double d=std::hypot(PosX(i)-x,PosY(i)-y);
        if(d<best) { best=d; who=i; }
    }
    return who;
}

void Match::Open(uint32_t luck)
{
    dice=luck*2654435761u+7u;
    for(int i=0;i<Men;i++) {
        Man& m=men[size_t(i)]; m=Man();
        m.team=i/Eleven; m.number=Places[i%Eleven].number; m.luck=Chance();
        const double d=Dir(m.team);
        m.x=std::min(Places[i%Eleven].u*.8,-1.5)*d; m.y=Places[i%Eleven].v*d; m.yaw=m.team?Pi:0.;
        if(i%Eleven==0) m.x=Places[0].u*d;
        m.toX=m.x; m.toY=m.y; m.think=Chance();
    }
    for(Human& h:humans) { h.has=h.shy=h.calls=h.joined=0.; h.does=Do::Count; h.age=99.; h.here=false; }
    ball=Ball(); score[0]=score[1]=0; kit=int(luck%6u); played=heat=0.; cup=false; bearer=-1; words.clear(); film.clear(); filmGoal=-1; filled=next=0; tick=0.;
    shotsHis=missedHis=shotsTheirs=0; sinceKeeper=0.; sinceTheft=0.; takes=0; scorer=helper=-1; taker=-1; told=Told(); counted=false;
    for(Net& n:net) n=Net();
    Start(Phase::Kickoff);
}

void Match::Close() { phase=Phase::Empty; clock=0.; words.clear(); cup=false; bearer=-1; ball=Ball(); for(Human& h:humans) { h.here=false; h.does=Do::Count; } }

void Match::Start(Phase what)
{
    phase=what; clock=0.; wait=0.; counted=false; taker=-1;
    if(what==Phase::Kickoff || what==Phase::Penalties) { ball.shot=false; ball.fly=0.; ball.to=-1; }
    if(what==Phase::Cup) { cup=true; bearer=-1; cupX=0.; cupY=0.; cupZ=16.; Say(Says::Cup,-1,0.,0.,0.); }
    if(what==Phase::Penalties) spot=0;
}

// ---------------------------------------------------------------- the ball
void Match::Give(int who)
{
    const int was=ball.holder;
    if(was==who) return;
    const bool caught=who<Men && who%Eleven==0;
    if(ball.last!=who) { ball.before=ball.last>=0 && Team(ball.last)==Team(who)?ball.last:-1; ball.last=who; }
    ball.holder=who; ball.to=-1; ball.shot=false; ball.fly=0.; ball.curl=0.; ball.free=0.; ball.net=false; slow=0.;
    ball.vx=ball.vy=ball.vz=0.;
    if(who>=Men) { Human& h=humans[size_t(who-Men)]; h.has=0.; h.calls=0.; }
    else {
        Man& m=men[size_t(who)]; m.think=.30+.35*Chance(); m.runs=0.;
        if(caught) { Set(m,Do::Hold); m.think=.8+.5*Chance(); }
    }
    if(was>=0 && was<Men && men[size_t(was)].doing==Do::Hold) Set(men[size_t(was)],Do::Stand);
}

// A ball to somebody, a little ahead of where he runs. `lift` in seconds: through the air.
void Match::Pass(int from,int to,double lift)
{
    double tx=PosX(to),ty=PosY(to);
    const double bx=ball.x,by=ball.y;
    double t=lift;
    for(int k=0;k<4;k++) {
        const double d=std::hypot(tx-bx,ty-by),v0=std::max(7.5,d*Roll+4.6);
        if(lift<=0.) t=-std::log(std::max(.12,1.-d*Roll/v0))/Roll;
        const double ahead=to>=Men?.62:.85;                        // he may turn: not too far ahead of him
        tx=Hold(PosX(to)+VelX(to)*t*ahead,-Long+1.,Long-1.); ty=Hold(PosY(to)+VelY(to)*t*ahead,-Wide+.5,Wide-.5);
    }
    const double dx=tx-bx,dy=ty-by,d=std::max(.3,std::hypot(dx,dy));
    ball.holder=-1; ball.free=0.; ball.net=false; ball.curl=0.;
    if(ball.last!=from) { ball.before=ball.last>=0 && Team(ball.last)==Team(from)?ball.last:-1; ball.last=from; }
    if(lift>0.) { ball.vx=dx/lift; ball.vy=dy/lift; ball.vz=.5*Down*lift+(1.15-ball.z)/lift; }
    else { const double v=std::max(7.5,d*Roll+4.6); ball.vx=dx/d*v; ball.vy=dy/d*v; ball.vz=.4+.03*d; }
    ball.to=to; ball.shot=false; ball.fly=0.; ball.aimX=tx; ball.aimY=ty;
    if(from<Men) { Man& m=men[size_t(from)]; m.shy=.55; if(m.doing!=Do::Throw) Set(m,Do::Pass); m.yaw=std::atan2(dy,dx); m.think=.2; }
    else humans[size_t(from-Men)].shy=.45;
    Say(Says::Pass,from,bx,by,ball.z,std::hypot(ball.vx,ball.vy));
}

// What becomes of a shot is known when it leaves the foot, so that the goalkeeper can play his part.
int Match::Verdict(int from,bool human)
{
    const int t=Team(from); const double d=std::hypot(Dir(t)*Long-ball.x,ball.y);
    bool played_=false; for(const Human& h:humans) played_|=h.here;
    for(int i=0;i<Humans;i++) if(humans[size_t(i)].here && humans[size_t(i)].keeper && Men+i!=from && (humans[size_t(i)].team!=t || phase==Phase::Penalties)) return 5;      // it is up to him
    if(human) {
        ++shotsHis;
        if(shotsHis<=2) return 1;
        const double miss=missedHis<1?0.:d>34.?.66:d>24.?.50:.38;      // never two in a row that do not go in
        if(Chance()<miss) { missedHis=0; return Chance()<.75?2:4; }
        ++missedHis;
        return shotsHis%7==4?3:1;
    }
    if(!played_) { const double r=Chance(); return r<.34?1:r<.74?2:r<.80?3:4; }
    int his=0; for(const Human& h:humans) if(h.here) his=h.team;
    bool both=false; for(const Human& h:humans) if(h.here && h.team!=his) both=true;
    if(both) { const double r=Chance(); return r<.30?1:r<.78?2:4; }
    if(t==his) {                                                   // a team mate: nearly always good after his pass
        const bool help=ball.before>=Men;
        return Chance()<(help?.85:.45)?1:Chance()<.7?2:4;
    }
    // The other side only scores when it is behind, and never the last one.
    ++shotsTheirs;
    if(score[t]<score[1-t] && score[t]<First-2 && Chance()<.7) return 1;
    return Chance()<.72?2:4;
}

void Match::Shoot(int from,double yaw,bool human)
{
    const int t=Team(from); const double dir=phase==Phase::Penalties?1.:Dir(t),gx=dir*(Long+.55),run=gx-ball.x,far=std::hypot(run,ball.y);
    const int say=Verdict(from,human);
    if(ball.last!=from) { ball.before=ball.last>=0 && Team(ball.last)==t?ball.last:-1; ball.last=from; }
    ball.holder=-1; ball.to=-1; ball.free=0.; ball.shot=true; ball.verdict=say; ball.net=false;
    const double his=ball.y+run*std::tan(Hold(Around(yaw-(dir>0.?0.:Pi)),-1.2,1.2));
    double side=std::abs(his)>.6?(his>0.?1.:-1.):(Chance()<.5?1.:-1.);
    double ay=side*Hold(std::abs(his),1.9,GoalWide-BallR-.35),az=.45+Chance()*(Chance()<.5?.6:GoalHigh-1.0);
    if(say==2) { ay*=.86; az=std::min(az,2.); }
    if(say==3) { az=GoalHigh+.05; ay*=.8; }
    if(say==4) { if(Chance()<.5) { az=GoalHigh+.5+Chance()*1.1; } else ay=side*(GoalWide+.55+Chance()*.9); }
    const double pace=Hold(15.5+.20*far,16.,23.5);
    ball.fly=std::max(.30,far/pace); ball.aimX=gx; ball.aimY=ay; ball.aimZ=az;
    ball.curl=far>13.?-side*Hold((far-10.)*.32,0.,6.5):0.;         // a long one swings
    ball.vx=run/ball.fly; ball.vy=(ay-ball.y)/ball.fly-.5*ball.curl*ball.fly*1.; ball.vz=(az-ball.z)/ball.fly+.5*Down*ball.fly;
    // The goalkeeper makes up his mind.
    Man& k=men[size_t((phase==Phase::Penalties?1:1-t)*Eleven)];
    k.driftX=k.y;
    if(say==2) k.driftY=ay; else if(say==5) k.driftY=k.y; else k.driftY=Chance()<.28?-side*2.4:ay-side*(1.15+.5*Chance());
    if(from<Men) { Man& m=men[size_t(from)]; m.shy=.8; if(m.doing!=Do::Head && m.doing!=Do::Volley) Set(m,Do::Shoot); m.yaw=std::atan2(ay-ball.y,run); m.think=.7; }
    else { Human& h=humans[size_t(from-Men)]; h.shy=.8; ++h.kicks; }
    Say(Says::Shot,from,ball.x,ball.y,ball.z,pace);
}

// From the wing: high, before the goal.
void Match::Cross(int from,int to)
{
    const double d=std::hypot(PosX(to)-ball.x,PosY(to)-ball.y);
    Pass(from,to,Hold(.75+d*.030,1.,1.9));
}

int Match::Wants(int team) const
{
    int who=-1; double most=-1.;
    for(int i=0;i<Humans;i++) { const Human& h=humans[size_t(i)]; if(!h.here || h.keeper || h.team!=team) continue; const double w=h.waits+(h.calls>0.?20.:0.); if(w>most) { most=w; who=i; } }
    return who;
}

int Match::Mate(int from,double yaw,double cone) const
{
    const int t=Team(from); const double x=PosX(from),y=PosY(from);
    int who=-1; double best=1.e9;
    for(int i=0;i<Everyone;i++) {
        if(i==from || !On(i) || Team(i)!=t || i==t*Eleven || (i>=Men && humans[size_t(i-Men)].keeper)) continue;
        const double dx=PosX(i)-x,dy=PosY(i)-y,d=std::hypot(dx,dy),off=std::abs(Around(std::atan2(dy,dx)-yaw));
        if(d<3. || d>42. || off>cone) continue;
        const double cost=off*14.+std::abs(d-14.)*.35-(i>=Men?6.+std::min(4.,humans[size_t(i-Men)].waits*.1):0.);
        if(cost<best) { best=cost; who=i; }
    }
    return who;
}

int Match::Target(int human) const
{
    const Human& h=humans[size_t(human)];
    const double gx=Dir(h.team)*Long-h.x,far=std::hypot(gx,h.y),off=std::abs(Around(std::atan2(-h.y,gx)-h.aim));
    if(gx*Dir(h.team)>-1. && far<44. && off<std::atan2(4.,std::max(1.,far))+(far<16.?.85:.62)) return -2;
    return Mate(Men+human,h.aim,.95);
}

bool Match::KickFrom(int human,double yaw) { Human& h=humans[size_t(human)]; h.yaw=h.aim=yaw; return Press(human); }

// His one button. With the ball it is a shot or a pass; without it he calls, and somebody gives it to him.
bool Match::Press(int human)
{
    Human& h=humans[size_t(human)]; const int me=Men+human;
    const double d=std::hypot(ball.x-h.x,ball.y-h.y);
    const auto act=[&](Do what,double way) { h.does=what; h.age=0.; h.face=way; h.turns=true; };
    if(phase==Phase::Goal || phase==Phase::Cup || phase==Phase::Aside || phase==Phase::Empty) return false;
    // In goal with the ball in his hands: he throws it back to the spot.
    if(h.keeper && phase==Phase::Penalties && ball.holder==me) { act(Do::Pass,h.x>0.?Pi:0.); wait=99.; return true; }
    if(h.keeper && ball.shot) {
        if(h.does==Do::Dive && h.age<1.1) return true;
        const double left=ball.fly,side=ball.aimY>h.y?1.:-1.;
        if(left<1.2) { act(Do::Dive,h.x>0.?Pi:0.); h.calls=side*std::max(.1,.75); Say(Says::Slide,me,h.x,h.y,0.); return true; }
        return true;
    }
    const bool his=ball.holder==me,close=ball.holder<0 && d<1.8 && ball.z<2.7 && h.shy<=0. && !(ball.shot && Team(ball.last)==h.team);
    if(his || close) {
        const int to=phase==Phase::Penalties?-2:Target(human);
        const bool high=ball.z>1.05,nods=ball.z>1.5 && ball.vz>-1.;
        if(phase==Phase::Kickoff || phase==Phase::Restart) { phase=Phase::Play; clock=0.; }
        if(ball.last!=me) { ball.before=ball.last>=0 && Team(ball.last)==h.team?ball.last:-1; ball.last=me; }
        if(to==-2) {
            const double way=std::atan2(-h.y,(phase==Phase::Penalties?1.:Dir(h.team))*Long-h.x);
            act(high?(nods?Do::Head:Do::Volley):Do::Shoot,way);
            Shoot(me,h.aim,true);
            if(high) Say(Says::Header,me,h.x,h.y,1.4);
        } else if(to>=0) {
            const double d2=std::hypot(PosX(to)-h.x,PosY(to)-h.y);
            act(high?Do::Head:Do::Pass,std::atan2(PosY(to)-h.y,PosX(to)-h.x));
            ++h.kicks;
            Pass(me,to,d2>24.?Hold(.6+d2*.035,1.,1.9):0.);
        } else {
            // Nobody there: a good kick ahead.
            act(Do::Shoot,h.aim); ++h.kicks;
            ball.holder=-1; ball.free=0.; ball.to=-1; ball.shot=false; ball.fly=0.; ball.curl=0.;
            ball.vx=std::cos(h.aim)*14.; ball.vy=std::sin(h.aim)*14.; ball.vz=5.; h.shy=.6;
            Say(Says::Kick,me,ball.x,ball.y,ball.z,14.);
        }
        return true;
    }
    // It is in the air and on its way to him: the kick is for when it arrives.
    if(ball.holder<0 && ball.to==me && d<16.) { h.calls=-.55-std::min(1.6,d/12.); return true; }
    if(!his) { h.calls=3.; if(h.does==Do::Count || h.age>.9) act(Do::Wave,std::atan2(ball.y-h.y,ball.x-h.x)); h.turns=false; Say(Says::Called,me,h.x,h.y,1.3); }
    return !his;
}

void Match::Move(double dt)
{
    Ball& b=ball;
    const double px=b.x,py=b.y;
    for(int s=0;s<2;s++) net[s].push*=std::exp(-2.4*dt);
    if(b.holder>=0) { Dribble(dt); b.spinX+=(b.x-px)/BallR; b.spinY+=(b.y-py)/BallR; b.free=0.; return; }
    b.free+=dt;
    if(b.fly>0.) {
        const double left=b.fly; b.fly-=dt;
        // Straight to where it was aimed: gravity and the swing are in the first push.
        b.x+=b.vx*dt; b.y+=b.vy*dt+.5*b.curl*dt*dt; b.z=std::max(BallR,b.z+b.vz*dt-.5*Down*dt*dt);
        b.vy+=b.curl*dt; b.vz-=Down*dt;
        if(left<=dt) { b.fly=0.; b.curl=0.; if(!b.net) b.shot=false; }
    } else {
        const bool air=b.z>BallR+.02 || b.vz>.3;
        b.x+=b.vx*dt; b.y+=b.vy*dt; b.z+=b.vz*dt;
        if(air) { b.vz-=Down*dt; const double k=std::exp(-.05*dt); b.vx*=k; b.vy*=k; }
        else {
            const double v=std::hypot(b.vx,b.vy),k=v>.01?std::max(0.,v*std::exp(-Roll*dt)-Stop*.35*dt)/v:0.; b.vx*=k; b.vy*=k;
        }
        if(b.z<BallR) {
            b.z=BallR;
            if(b.vz<-1.2) { Say(Says::Bounce,-1,b.x,b.y,0.,-b.vz); b.vz*=-.55; b.vx*=.86; b.vy*=.86; } else b.vz=0.;
        }
    }
    const double side=b.x>0.?1.:-1.; const int s=b.x>0.?1:0; const double deep=b.x*side-Long;
    // The bar, and in.
    if(b.shot && b.verdict==3 && deep>-.05 && px*side-Long<=-.05) {
        Say(Says::Post,b.last,b.x,b.y,b.z,1.); b.fly=0.; b.curl=0.; b.vx=side*5.; b.vy*=.2; b.vz=-7.; b.z=GoalHigh-.12; b.x=side*(Long+.05); b.verdict=1; 
    }
    const bool mouth=std::abs(b.y)<GoalWide && b.z<GoalHigh;
    if(!b.net && deep>.05 && px*side-Long<=.05 && mouth) {
        b.net=true;
        if(phase==Phase::Play || phase==Phase::Restart || phase==Phase::Kickoff || phase==Phase::Penalties) Goal(s);
    }
    if(b.net) {
        // The net gives way and holds it.
        const double back=1.2+1.3*Hold((GoalHigh-b.z)/GoalHigh,0.,1.);
        if(deep>back && b.vx*side>0.) {
            const double v=std::abs(b.vx);
            if(v>2.) { net[s]={b.x,b.y,b.z,std::min(1.2,v*.055),net[s].hits+1}; Say(Says::Net,-1,b.x,b.y,b.z,v); }
            b.fly=0.; b.curl=0.; b.vx*=-.08; b.vy*=.2; b.vz*=.3; b.shot=false;
        }
        if(std::abs(b.y)>GoalWide-.25) { b.y=Hold(b.y,-GoalWide+.25,GoalWide-.25); b.vy*=-.2; }
        if(deep<.35 && b.vx*side<0.) { b.vx=0.; }
        b.x=side*Hold(b.x*side,Long+.05,Long+2.6);
        b.z=std::min(b.z,GoalHigh-.1);
    } else {
        if(deep>.0 && px*side-Long<=0. && std::abs(std::abs(b.y)-GoalWide)<.06+BallR && b.z<GoalHigh+.2) { Say(Says::Post,b.last,b.x,b.y,b.z,1.); b.vx*=-.6; b.x=side*(Long-.02); b.fly=0.; b.shot=false; b.vy+=(b.y>0.?1.:-1.)*2.; }
        else if(deep>.1 && std::abs(b.y)<GoalWide+.4 && b.z<GoalHigh+.6 && deep<2.8 && b.z>GoalHigh-.1 && b.vz<0.) { b.vx=side*2.; }        // it lies on the net: it rolls off behind
        if(std::abs(b.y)>BoardY) { b.y=Hold(b.y,-BoardY,BoardY); if(std::abs(b.vy)>1.) Say(Says::Bounce,-1,b.x,b.y,b.z,std::abs(b.vy)); b.vy*=-.55; b.vx*=.8; b.fly=0.; b.shot=false; }
        if(std::abs(b.x)>BoardX) { b.x=Hold(b.x,-BoardX,BoardX); b.vx*=-.35; b.vy*=.6; b.fly=0.; b.shot=false; }
        if(phase==Phase::Play && deep>.9) Out(side);
    }
    b.spinX+=(b.x-px)/BallR; b.spinY+=(b.y-py)/BallR;
}

// At his feet: a touch at every other step, ahead of him when he runs, under his foot when he stands.
void Match::Dribble(double dt)
{
    Ball& b=ball; const int w=b.holder;
    double x=PosX(w),y=PosY(w),yaw,speed,way,hold=0.;
    if(w>=Men) { const Human& h=humans[size_t(w-Men)]; yaw=h.yaw; speed=h.speed; way=h.has*std::max(1.,speed); }
    else { const Man& m=men[size_t(w)]; yaw=m.yaw; speed=m.speed; way=m.way; if(m.doing==Do::Hold || m.doing==Do::Aside || m.doing==Do::Throw) hold=1.; }
    if(hold>0.) {
        const double k=1.-std::exp(-14.*dt);
        b.x+=(x+.27*std::cos(yaw)-b.x)*k; b.y+=(y+.27*std::sin(yaw)-b.y)*k; b.z+=(.78-b.z)*k; b.vx=b.vy=b.vz=0.; return;
    }
    const double step=way/2.2-std::floor(way/2.2),out=.40+std::min(1.,speed/5.)*(.16+.42*4.*step*(1.-step));
    const double side=speed<1.?.10:0.;
    const double tx=x+out*std::cos(yaw)+side*std::sin(yaw),ty=y+out*std::sin(yaw)-side*std::cos(yaw),k=1.-std::exp(-(w>=Men?15.:18.)*dt);
    const double vx=VelX(w),vy=VelY(w);
    b.x+=vx*dt; b.y+=vy*dt; b.x+=(tx-b.x)*k; b.y+=(ty-b.y)*k; b.z+=(BallR-b.z)*(1.-std::exp(-20.*dt));
    b.vx=vx; b.vy=vy; b.vz=0.;
}

// His dog at the ball: a push with the nose, and it rolls to whoever of the people is nearest.
void Match::Nose(double dt)
{
    hound.shy=std::max(0.,hound.shy-dt);
    if(!hound.here || hound.shy>0. || phase!=Phase::Play || ball.holder>=0 || ball.net || ball.shot || ball.z>.7 || std::hypot(ball.x-hound.x,ball.y-hound.y)>.85) return;
    int who=-1; double least=45.; for(int i=0;i<Humans;i++) if(humans[size_t(i)].here && !humans[size_t(i)].keeper) if(const double d=std::hypot(humans[size_t(i)].x-hound.x,humans[size_t(i)].y-hound.y); d<least) { least=d; who=i; }
    if(who<0) return;
    const double dx=humans[size_t(who)].x-ball.x,dy=humans[size_t(who)].y-ball.y,d=std::max(.4,std::hypot(dx,dy)),v=std::max(4.5,d*Roll+3.2);
    ball.vx=dx/d*v; ball.vy=dy/d*v; ball.vz=.9; ball.to=Men+who; ball.shot=false; ball.fly=0.; ball.curl=0.; ball.aimX=humans[size_t(who)].x; ball.aimY=humans[size_t(who)].y;
    hound.shy=2.5; ++hound.nosed; Say(Says::Dog,Men+who,ball.x,ball.y,ball.z,v);
}

void Match::Take(double dt)
{
    Ball& b=ball;
    if(phase==Phase::Goal || phase==Phase::Cup || phase==Phase::Aside || b.net) return;
    // Out of the feet of the other side: he only has to run up to it.
    if(b.holder>=0 && b.holder<Men && phase!=Phase::Penalties) {
        Man& m=men[size_t(b.holder)];
        for(int i=0;i<Humans;i++) {
            Human& h=humans[size_t(i)];
            if(!h.here || h.keeper || h.shy>0. || m.doing==Do::Hold) continue;
            const double d=std::hypot(b.x-h.x,b.y-h.y);
            if(h.team!=m.team?d<1.25:(d<.8 && phase!=Phase::Kickoff)) {
                const int was=b.holder;
                if(h.team!=m.team) { m.rest=1.1; m.shy=1.6; if(Chance()<.30) Set(m,Do::Tumble); else Set(m,Do::Stand); Say(Says::Slide,was,m.x,m.y,0.); }
                else m.shy=1.;
                if(phase==Phase::Kickoff || phase==Phase::Restart) { phase=Phase::Play; clock=0.; }
                Give(Men+i); Say(Says::Caught,Men+i,h.x,h.y,0.);
                return;
            }
        }
        return;
    }
    if(b.holder>=0 || (b.to==-3 && phase==Phase::Penalties)) return;                            // -3: on its way to the penalty spot
    // Free. He comes first.
    for(int i=0;i<Humans;i++) {
        Human& h=humans[size_t(i)];
        if(!h.here || h.shy>0.) continue;
        const double dx=b.x-h.x,dy=b.y-h.y,d=std::hypot(dx,dy);
        if(b.shot) {
            if(!h.keeper || h.team==Team(std::max(0,b.last))) continue;
            continue;
        }
        const double gx=Dir(h.team)*Long-h.x,far=std::hypot(gx,h.y);
        if(b.to==Men+i && b.z>.95 && b.z<2.5 && b.vz<1. && d<1.35 && (h.calls<0. || far<21.)) {
            // A high one before the goal: with his head, or in the air when he pressed.
            const bool wants=h.calls<0.; h.calls=0.;
            const double way=std::atan2(-h.y,gx);
            if(far<34.) {
                h.does=wants?Do::Volley:Do::Head; h.age=0.; h.face=way; h.turns=true;
                b.before=b.last>=0 && Team(b.last)==h.team && b.last!=Men+i?b.last:-1; b.last=Men+i;
                Shoot(Men+i,way+(Chance()-.5)*.3,true); Say(Says::Header,Men+i,h.x,h.y,1.4,wants?1.:0.);
                return;
            }
        }
        if(d<HisReach && b.z<1.75) {
            if(phase==Phase::Kickoff || phase==Phase::Restart) { phase=Phase::Play; clock=0.; }
            const bool wants=h.calls<0. && h.calls>-9.;
            Give(Men+i); Say(Says::Caught,Men+i,h.x,h.y,b.z);
            if(wants) Press(i);
            return;
        }
    }
    if(phase==Phase::Penalties) return;
    // The goalkeepers have their hands.
    for(int t=0;t<2;t++) {
        Man& k=men[size_t(t*Eleven)];
        if(b.shot || k.shy>0. || k.doing==Do::Lie || std::abs(b.x)<Long-15. || (b.x>0.)!=(k.x>0.)) continue;
        if(std::hypot(b.x-k.x,b.y-k.y)<1.0 && b.z<2.2 && (b.last<0 || Team(b.last)!=t || b.last<Men)) { Give(t*Eleven); Say(Says::Caught,t*Eleven,k.x,k.y,1.); if(phase==Phase::Restart) { phase=Phase::Play; clock=0.; } return; }
    }
    if(b.shot) return;
    const bool forHim=b.to>=Men;
    int who=-1; double best=1.e9;
    for(int i=0;i<Men;i++) {
        Man& m=men[size_t(i)];
        if(i%Eleven==0 || m.shy>0. || m.rest>0. || m.doing==Do::Tumble || m.doing==Do::Slide) continue;
        const double d=std::hypot(b.x-m.x,b.y-m.y);
        if(i==b.to && b.z>1.1 && b.z<2.4 && d<1.1 && b.vz<1. && (m.team?-1.:1.)*b.x>Long-16.) {
            const double way=std::atan2(-m.y,Dir(m.team)*Long-m.x);
            Set(m,Chance()<.4?Do::Volley:Do::Head); b.before=b.last>=0 && Team(b.last)==m.team?b.last:-1; b.last=i; Shoot(i,way+(Chance()-.5)*.4,false); Say(Says::Header,i,m.x,m.y,1.4); return;
        }
        if(b.z>1.15 || d>Reach+(i==b.to?.25:0.)) continue;
        if(forHim && Team(b.to)!=m.team && b.free<3.2) continue;       // nobody takes a ball that is meant for him
        if(forHim && Team(b.to)==m.team && b.free<2.2) continue;
        if(i!=b.to && b.to>=0 && b.to<Men && Team(b.to)==m.team && b.free<1.5) continue;
        if(i!=b.to && Chance()>1.-std::exp(-7.*dt)) continue;           // not every ball that goes past
        if(d<best) { best=d; who=i; }
    }
    if(who>=0) { if(phase==Phase::Kickoff || phase==Phase::Restart) { phase=Phase::Play; clock=0.; } Give(who); }
}

void Match::Out(double side)
{
    const int behind=side>0.?1:0,home=behind?1:0;                     // the team that defends that goal: 1 at the east side
    const bool cornerKick=ball.last>=0 && Team(ball.last)==home;
    if(ball.shot) Say(Says::Near,ball.last,ball.x,ball.y,ball.z);
    ball.shot=false;
    cornerY=ball.y>0.?1.:-1.; corner=cornerKick?1:0; takes=cornerKick?1-home:home;
    Start(Phase::Restart); goalSide=behind;
    if(cornerKick) Say(Says::Corner,-1,side*Long,cornerY*Wide,0.);
}

void Match::Goal(int side)
{
    const bool shootout=phase==Phase::Penalties;
    const int team=shootout?(ball.last>=0?Team(ball.last):0):side?0:1;    // the east goal is for the black and whites; penalties are all shot there
    ++score[team];
    goalSide=side; scorer=ball.last; helper=ball.before;
    if(scorer>=0 && Team(scorer)!=team) scorer=-1;
    if(scorer<0) { for(int i=0;i<Humans;i++) if(humans[size_t(i)].here && humans[size_t(i)].team==team) scorer=Men+i; if(scorer<0) scorer=team*Eleven+6; }
    if(helper==scorer || (helper>=0 && Team(helper)!=team)) helper=-1;
    if(scorer>=Men) ++humans[size_t(scorer-Men)].goals;
    if(helper>=Men) ++humans[size_t(helper-Men)].assists;
    bool his=false; for(const Human& h:humans) his|=h.here && h.team==team;
    bool any=false; for(const Human& h:humans) any|=h.here;
    Say(any && !his?Says::Theirs:Says::Goal,scorer,ball.x,ball.y,ball.z);
    // What came before it, for the big screen; the rest of the film follows.
    film.clear();
    const int back=std::min(filled,Beats*5);
    for(int k=back;k>0;k--) film.push_back(reel[size_t((next-k+Kept)%Kept)]);
    filmGoal=int(film.size());
    heat=1.;
    feast=shootout?(any && !his?2.8:6.):any && !his?5.:any?10.5:6.5;
    takes=1-team; ball.shot=false;
    Start(Phase::Goal); counted=shootout;                                // `counted`: after it the penalties go on
}

// ---------------------------------------------------------------- the children
void Match::Go(Man& m,double x,double y,double pace,double dt)
{
    const double dx=x-m.x,dy=y-m.y,d=std::hypot(dx,dy);
    double want=std::min(pace,std::sqrt(2.*4.5*d)); if(d<.12) want=0.;
    double wx=d>1.e-6?dx/d*want:0.,wy=d>1.e-6?dy/d*want:0.;
    // Not through each other.
    for(int i=0;i<Everyone;i++) {
        if(!On(i) || (i<Men && &men[size_t(i)]==&m)) continue;
        const double ox=m.x-PosX(i),oy=m.y-PosY(i),o=std::hypot(ox,oy),room=i>=Men?1.05:.85;
        if(o<room && o>1.e-4) { const double push=(room-o)/room*4.5; wx+=ox/o*push; wy+=oy/o*push; }
    }
    const double ax=wx-m.vx,ay=wy-m.vy,a=std::hypot(ax,ay),most=11.*dt;
    if(a>most) { m.vx+=ax/a*most; m.vy+=ay/a*most; } else { m.vx=wx; m.vy=wy; }
    m.speed=std::hypot(m.vx,m.vy);
    m.x+=m.vx*dt; m.y+=m.vy*dt; m.way+=m.speed*dt;
    if(m.speed>.55) { m.yaw=Around(Toward(m.yaw,std::atan2(m.vy,m.vx),9.*dt)); if(m.doing!=Do::Aside) Set(m,Do::Move); }
    else if(m.doing==Do::Move || m.doing==Do::Aside) Set(m,Do::Stand);
}

// Out of the way of what drives here.
bool Match::Dodge(Man& m,double dt)
{
    for(const Car& c:cars) {
        const double go=c.speed<0.?-1.:1.,dx=std::cos(c.yaw)*go,dy=std::sin(c.yaw)*go,fast=std::abs(c.speed);
        const double ox=m.x-c.x,oy=m.y-c.y,ahead=ox*dx+oy*dy,side=dx*oy-dy*ox,clear=c.half+1.6;
        if(fast<1. || ahead<-c.nose-1. || ahead>c.nose+3.+fast*1.3 || std::abs(side)>clear) continue;
        const double to=side<0.?-1.:1.,time=std::max(.10,(ahead-c.nose-.5)/std::max(1.,fast)),need=clear-std::abs(side)+.2,v=Hold(need/time,3.,14.);
        m.x-=dy*to*v*dt; m.y+=dx*to*v*dt; m.yaw=Around(std::atan2(dx*to,-dy*to)); m.vx=-dy*to*v; m.vy=dx*to*v; m.speed=v; m.way+=v*dt; m.tilt=m.hop=0.; Set(m,Do::Aside);
        return true;
    }
    return false;
}

void Match::Place(int i,double& x,double& y) const
{
    const Man& m=men[size_t(i)]; const Spot& s=Places[i%Eleven]; const double d=Dir(m.team);
    const double bu=Hold(ball.x*d,-46.,46.),bv=ball.y*d;
    const int has=ball.holder>=0?ball.holder:ball.to>=0?ball.to:ball.last;
    const bool ours=has>=0 && Team(has)==m.team;
    double u=s.u*.62+bu*.60+(ours?8.:-4.),v=s.v*(ours?1.08:.70)+bv*.34;
    const int k=i%Eleven;
    if(k<=3) { u=std::min(u,ours?14.:bu-3.); u=std::max(u,-43.); }
    else if(k<=5) u=Hold(u,-32.,34.);
    else { u=Hold(u,-22.,43.); if(ours && bu>18.) v=std::copysign(k==6 || k==7?std::max(8.,std::abs(v)*.72):v,v); }
    bool people=false; for(const Human& h:humans) people|=h.here && h.team==m.team && !h.keeper;
    if(!people && k==5) u=std::min(42.,u+13.);                       // nobody plays centre forward
    u+=m.driftX; v+=m.driftY;
    // He gets the room.
    for(const Human& h:humans) if(h.here && h.team==m.team && !h.keeper) {
        const double ox=u-h.x*d,oy=v-h.y*d,o=std::hypot(ox,oy);
        if(o<8.5) { const double p=8.5-o; u+=(o>.01?ox/o:0.)*p; v+=(o>.01?oy/o:1.)*p; }
    }
    x=Hold(u,-Long+3.,Long-3.)*d; y=Hold(v,-Wide+1.5,Wide-1.5)*d;
}

int Match::Best(int from,double& worth) const
{
    const int t=Team(from); const double d=Dir(t),x=PosX(from),y=PosY(from);
    int who=-1; worth=-9.;
    for(int i=0;i<Everyone;i++) {
        if(i==from || !On(i) || Team(i)!=t || i==t*Eleven || (i>=Men && humans[size_t(i-Men)].keeper)) continue;
        if(i<Men && (men[size_t(i)].rest>0. || men[size_t(i)].doing==Do::Tumble)) continue;
        const double px=PosX(i)+VelX(i)*.6,py=PosY(i)+VelY(i)*.6,dx=px-x,dy=py-y,l=std::hypot(dx,dy);
        if(l<6. || l>36.) continue;
        double clear=9.;
        for(int j=0;j<Everyone;j++) if(On(j) && Team(j)!=t) {
            const double ox=PosX(j)-x,oy=PosY(j)-y,a=Hold((ox*dx+oy*dy)/(l*l),0.,1.); if(a<=.02) continue;
            clear=std::min(clear,std::hypot(ox-dx*a,oy-dy*a)-a*1.2);
        }
        const double w=.9*Hold((clear-.5)/3.,0.,1.)+.55*Hold(Space(i)/7.,0.,1.)+1.0*(px-x)*d/30.-std::abs(l-15.)/45.+(i>=Men?.8+std::min(.8,humans[size_t(i-Men)].waits*.03):0.);
        if(w>worth) { worth=w; who=i; }
    }
    return who;
}

// One with the ball at his feet.
void Match::Carry(int i,double dt)
{
    Man& m=men[size_t(i)]; const double d=Dir(m.team),u=m.x*d,far=std::hypot(Long-u,m.y);
    if(m.doing==Do::Hold) return;
    m.think-=dt;
    const int him=Wants(m.team);
    if(m.think<=0.) {
        m.think=.22+.25*Chance();
        const double press=Space(i);
        if(him>=0) {
            const Human& h=humans[size_t(him)]; const double l=std::hypot(h.x-m.x,h.y-m.y);
            const bool called=h.calls>0.;
            if(l>2.5 && l<(called?60.:42.) && (called || slow>.7) && !(ball.before==Men+him && far<24.)) {
                const bool box=h.x*d>Long-19. && std::abs(h.y)<13.,wing=u>24. && std::abs(m.y)>13.;
                if(box && wing) { Cross(i,Men+him); return; }
                bool open=true; for(int j=0;j<Men;j++) if(men[size_t(j)].team!=m.team && j%Eleven) { const double dx=h.x-m.x,dy=h.y-m.y,ox=men[size_t(j)].x-m.x,oy=men[size_t(j)].y-m.y,a=(ox*dx+oy*dy)/(l*l); if(a>.05 && a<.95 && std::hypot(ox-dx*a,oy-dy*a)<1.2) open=false; }
                Pass(i,Men+him,open && l<30.?0.:Hold(.6+l*.035,.9,2.)); return;
            }
        }
        const double see=std::atan2(GoalWide,std::max(1.,Long-u));
        const bool his=him>=0 && ball.before==Men+him;                  // he gave it: then it is a shot, and nearly always a goal
        if(him<0?(far<23. && see>.17 && Chance()<(far<14.?.85:.34)):his?far<24. && see>.12:(far<13. && Chance()<.5)) { Shoot(i,std::atan2(-m.y,d*Long-m.x),false); return; }
        if(u>31. && std::abs(m.y)>15.) {
            // Before the goal with it.
            int to=-1; double best=1.e9;
            for(int j=m.team*Eleven+1;j<(m.team+1)*Eleven;j++) if(j!=i) { const Man& o=men[size_t(j)]; const double c=std::hypot(o.x*d-(Long-8.),o.y)+Chance()*2.; if(c<best && c<13.) { best=c; to=j; } }
            if(to>=0 && Chance()<.7) { Cross(i,to); return; }
        }
        double worth; const int to=Best(i,worth);
        const double need=.95-std::min(.8,slow*.16)-(press<2.2?.45:press<4.?.15:0.);
        if(to>=0 && (worth+Chance()*.25>need || slow>5.)) { const double l=std::hypot(PosX(to)-m.x,PosY(to)-m.y); Pass(i,to,l>27.?Hold(.55+l*.035,1.,1.9):0.); return; }
    }
    // Ahead with it, round whoever stands there.
    double way=std::atan2(-m.y*Hold((u-18.)/22.,0.,1.)*1.3,d*(Long+3.)-m.x);
    double turn=0.;
    for(int j=0;j<Everyone;j++) if(On(j) && Team(j)!=m.team) {
        const double ox=PosX(j)-m.x,oy=PosY(j)-m.y,o=std::hypot(ox,oy),off=Around(std::atan2(oy,ox)-way);
        if(o<6. && std::abs(off)<1.1) turn+=(off>0.?-1.:1.)*(1.-o/6.)*1.35;
    }
    way+=Hold(turn,-1.3,1.3);
    if(std::abs(m.y)>Wide-3. && std::sin(way)*m.y>0.) way=d>0.?0.:Pi;
    Go(m,m.x+std::cos(way)*6.,m.y+std::sin(way)*6.,3.9+.5*m.luck,dt);
}

void Match::Think(int i,double dt)
{
    Man& m=men[size_t(i)]; const double d=Dir(m.team);
    m.runs=std::max(0.,m.runs-dt);
    m.think-=dt;
    const int has=ball.holder; const bool free=has<0,theirs=has>=0 && Team(has)!=m.team;
    const int k=i%Eleven;
    // The nearest two of each side have something to do with the ball, the others keep their place.
    int rank=0; const double mine=std::hypot(m.x+m.vx*.3-ball.x-ball.vx*.25,m.y+m.vy*.3-ball.y-ball.vy*.25);
    for(int j=m.team*Eleven+1;j<(m.team+1)*Eleven;j++) if(j!=i) { const Man& o=men[size_t(j)]; if(o.rest<=0. && std::hypot(o.x+o.vx*.3-ball.x-ball.vx*.25,o.y+o.vy*.3-ball.y-ball.vy*.25)<mine) ++rank; }
    const bool forHim=ball.to>=Men && Team(ball.to)==m.team && ball.free<2.5;
    if(free && !ball.net && !ball.shot && (ball.to==i || (rank==0 && !forHim && (ball.to<0 || ball.to>=Men || Team(ball.to)!=m.team || ball.free>1.6)))) {
        // To where it will be when he can be there.
        double tx=ball.x,ty=ball.y; const double pace=ball.to==i?Quick:Quick-.3;
        for(double t=0.;t<3.2;t+=.16) {
            const double r=ball.z>BallR+.1 || ball.vz>1.?t:(1.-std::exp(-Roll*t))/Roll;
            tx=ball.x+ball.vx*r; ty=ball.y+ball.vy*r;
            if(std::hypot(tx-m.x,ty-m.y)<pace*t+.3) break;
        }
        if(ball.to==i && ball.vz>1. ) { tx=ball.aimX; ty=ball.aimY; }
        Go(m,Hold(tx,-Long-3.,Long+3.),Hold(ty,-BoardY+.6,BoardY-.6),pace,dt);
        return;
    }
    if(theirs || (free && ball.to>=0 && Team(ball.to)!=m.team)) {
        const int who=theirs?has:ball.to; const double hx=PosX(who),hy=PosY(who); const bool him=who>=Men;
        const double gx=-d*Long-hx,gy=-hy,g=std::max(.5,std::hypot(gx,gy));
        if(rank==0) {
            // Between him and the goal. Before the child of flesh and blood they keep a step more away.
            const double off=him?2.3:1.05,lead=him?.55:.25;
            Go(m,hx+VelX(who)*lead+gx/g*off,hy+VelY(who)*lead+gy/g*off,him?Quick-.5:Quick-.2,dt);
            const double at=std::hypot(ball.x-m.x,ball.y-m.y);
            if(theirs && !him && at<1.35 && m.shy<=0. && m.rest<=0. && has%Eleven && Chance()<1.-std::exp(-.85*dt)) {
                Man& o=men[size_t(has)];
                if(Chance()<.55) { o.shy=1.; o.rest=.5; if(Chance()<.25) Set(o,Do::Tumble); Give(i); Say(Says::Slide,i,m.x,m.y,0.); }
                else { Set(m,Do::Slide); m.rest=1.1; m.shy=1.2; ball.holder=-1; ball.free=0.; const double a=m.yaw+(Chance()-.5)*1.6; ball.vx=std::cos(a)*6.; ball.vy=std::sin(a)*6.; ball.vz=1.2; ball.to=-1; ball.last=i; Say(Says::Slide,i,m.x,m.y,1.); }
            }
            // From him only when he has stood still with it for a while, and then it only rolls away a little: he can go after it.
            if(theirs && him && at<2.2 && sinceTheft>18.) {
                const Human& h=humans[size_t(who-Men)];
                if(h.has>6. && h.speed<1.2 && m.rest<=0.) {
                    sinceTheft=0.; Set(m,Do::Slide); m.rest=1.3; m.shy=2.2; const double a=std::atan2(ball.y-m.y,ball.x-m.x)+(Chance()-.5)*.8;
                    ball.holder=-1; ball.free=0.; ball.to=-1; ball.vx=std::cos(a)*5.5; ball.vy=std::sin(a)*5.5; ball.vz=1.; ball.last=i; Say(Says::Slide,i,m.x,m.y,1.);
                }
            }
            return;
        }
        if(rank==1) { Go(m,hx+gx/g*7.,hy+gy/g*7.+3.*(m.y>hy?1.:-1.),Quick-.7,dt); return; }
    }
    if(m.think<=0.) {
        m.think=.5+.7*Chance();
        if(Chance()<.4) { m.driftX=(Chance()-.5)*6.; m.driftY=(Chance()-.5)*6.; }
        // Into the space behind them.
        const bool ours=has>=0 && Team(has)==m.team;
        if(ours && k>=4 && m.runs<=0. && ball.x*d>-18. && Chance()<.30) { m.runs=1.6+1.4*Chance(); m.toX=d*std::min(Long-6.,m.x*d+13.+6.*Chance()); m.toY=m.y*.72+(Chance()-.5)*7.; }
        else if(m.runs<=0.) {
            Place(i,m.toX,m.toY);
            if(!ours && k<=5) {
                // Goal side of the nearest of them.
                int o=-1; double best=11.; for(int j=0;j<Everyone;j++) if(On(j) && Team(j)!=m.team && !(j<Men && j%Eleven==0)) { const double l=std::hypot(PosX(j)-m.toX,PosY(j)-m.toY); if(l<best) { best=l; o=j; } }
                if(o>=0) { m.toX+=(PosX(o)-d*1.8-m.toX)*.5; m.toY+=(PosY(o)*.94-m.toY)*.5; }
            }
        }
    }
    const double l=std::hypot(m.toX-m.x,m.toY-m.y);
    if(m.pace<=0.?l>2.6:l>.5) m.pace=m.runs>0.?Quick+.3:l>13.?Quick-.4:l>6.?4.2:2.4; else if(l<.5) m.pace=0.;
    if(m.pace>0.) Go(m,m.toX,m.toY,m.pace,dt);
    else { Go(m,m.x,m.y,0.,dt); m.yaw=Around(Toward(m.yaw,std::atan2(ball.y-m.y,ball.x-m.x),5.*dt)); }
}

// The goalkeeper: before his goal, over to the side of the ball; he dives, and is often just too late.
void Match::Keep(int i,double dt)
{
    Man& m=men[size_t(i)]; const double d=Dir(m.team),line=-d*(Long-KeeperLine);
    bool human=false; for(const Human& h:humans) human|=h.here && h.keeper && h.team==m.team;
    if(ball.shot && (ball.vx*d<0.) && !human) {
        if(m.doing!=Do::Dive && m.doing!=Do::Lie && ball.fly<Dives+.02) { Set(m,Do::Dive); m.vx=m.vy=0.; }
    }
    const double s=m.driftY>=m.driftX?1.:-1.,body=std::max(0.,std::abs(m.driftY-m.driftX)-1.15);
    if(m.doing==Do::Dive) {
        const double t=m.age/Dives;
        m.y=m.driftX+s*body*Smooth(t); m.hop=.52*std::sin(Pi*Hold(t,0.,1.)); m.tilt=s*d*1.40*Smooth(t*1.25); m.speed=0.; m.yaw=Around(Toward(m.yaw,d>0.?0.:Pi,12.*dt));
        if(ball.shot && ball.verdict==2 && ball.fly<=.045+std::abs(line-ball.x)*.0 && std::abs(ball.x-d*-Long)<2.6) {
            // Has him. Now and then he holds it, mostly it comes back to where there is something to do with it.
            const int from=ball.last; ball.shot=false; ball.fly=0.; ball.curl=0.; sinceKeeper=0.;
            const bool near=from>=Men;
            Say(Says::Save,i,ball.x,ball.y,ball.z,1.);
            const double what=Chance();
            if(what<(near?.25:.5)) { m.shy=0.; Give(i); }
            else if(what<(near?.60:.75)) { const double y=std::abs(ball.y); ball.last=i; ball.to=-1; ball.free=0.; m.shy=1.8; ball.vx=-d*2.6; if(y>2.3) { ball.vy=(ball.y>0.?1.:-1.)*9.; ball.vz=2.; } else { ball.vy*=.3; ball.vz=10.5; } }      // round the post or over the bar: a corner
            else {
                const double hx=near?PosX(from):d*-1.*(Long-14.),hy=near?PosY(from):(Chance()-.5)*20.,dx=hx-ball.x,dy=hy-ball.y,l=std::max(1.,std::hypot(dx,dy)),v=near?7.:8.;
                ball.vx=dx/l*v; ball.vy=dy/l*v+(Chance()-.5)*2.; ball.vz=3.; ball.last=i; ball.to=-1; ball.free=0.; m.shy=1.8;
            }
        }
        if(t>=1.) Set(m,Do::Lie);
        return;
    }
    if(m.doing==Do::Lie) { m.hop=0.; m.tilt=s*d*1.40; if(m.age>.7) Set(m,Do::Rise); return; }
    if(m.doing==Do::Rise) { m.tilt=s*d*1.40*(1.-Smooth(m.age/.55)); if(m.age>.58) { m.tilt=0.; Set(m,ball.holder==i?Do::Hold:Do::Stand); m.think=.5; } return; }
    m.tilt=m.hop=0.;
    if(ball.holder==i) {
        if(m.doing!=Do::Hold && m.doing!=Do::Throw) Set(m,Do::Hold);
        m.vx=m.vy=m.speed=0.;
        m.think-=dt;
        double worth; int to=Best(i,worth); if(to<0) to=Nearest(m.x+d*20.,0.,m.team,false,true);
        if(to>=0) m.yaw=Around(Toward(m.yaw,std::atan2(PosY(to)-m.y,PosX(to)-m.x),5.*dt));
        if(m.think<=0. && to>=0) {
            const double l=std::hypot(PosX(to)-m.x,PosY(to)-m.y);
            Set(m,Do::Throw); Pass(i,to,Hold(.5+l*.036,.7,1.9)); m.shy=1.5;
        }
        return;
    }
    if(human) { Go(m,-d*(Long+2.6),7.5,3.,dt); if(m.speed<.5) { m.yaw=Around(Toward(m.yaw,std::atan2(ball.y-m.y,ball.x-m.x),5.*dt)); if(ball.x*d<-30. && m.doing==Do::Stand) Set(m,Do::Clap); else if(m.doing==Do::Clap && m.age>2.) Set(m,Do::Stand); } return; }
    // A little out when the ball is far away, and between it and the middle of his goal.
    const double u=ball.x*d,out=Hold((u+30.)*.10,0.,6.5),bx=ball.x-(-d*Long),by=ball.y,b=std::max(1.,std::hypot(bx,by));
    double tx=line+d*out,ty=Hold(by/b*(1.2+out*.5),-2.3,2.3);
    // A ball that lies loose near him is his.
    if(ball.holder<0 && !ball.shot && !ball.net && phase==Phase::Play && ball.x*d<-Long+13. && std::abs(ball.y)<16. && m.shy<=0. && ball.to<Men && (Nearest(ball.x,ball.y,1-m.team,false,true)<0 || std::hypot(ball.x-m.x,ball.y-m.y)<Space(i)+1.)) { tx=ball.x; ty=ball.y; }
    Go(m,tx,ty,std::hypot(tx-m.x,ty-m.y)>2.?4.2:2.,dt);
    if(m.speed<.55) m.yaw=Around(Toward(m.yaw,std::atan2(ball.y-m.y,ball.x-m.x),6.*dt));
}

// What takes its time: nobody does anything else meanwhile. True as long as it lasts.
void Match::Busy(Man& m,double dt)
{
    const auto over=[&](double most) { if(m.age>most) Set(m,Do::Stand); };
    const double keep=std::exp(-(m.doing==Do::Slide?2.6:7.)*dt);
    m.vx*=keep; m.vy*=keep; m.speed=std::hypot(m.vx,m.vy); m.x+=m.vx*dt; m.y+=m.vy*dt;
    switch(m.doing) {
    case Do::Pass: over(.42); break;
    case Do::Shoot: over(.62); break;
    case Do::Head: m.hop=.32*std::sin(Pi*Hold(m.age/.5,0.,1.)); if(m.age>.6) m.hop=0.; over(.6); break;
    case Do::Volley: m.hop=.55*std::sin(Pi*Hold(m.age/.7,0.,1.)); if(m.age>.7) m.hop=0.; over(1.5); break;
    case Do::Slide: over(1.15); break;
    case Do::Tumble: over(1.5); break;
    case Do::Throw: over(.6); break;
    case Do::Knees: over(2.2); break;
    default: break;
    }
}

// ---------------------------------------------------------------- the match
void Match::People(double dt)
{
    int k=0;
    for(Human& h:humans) {
        const int me=Men+k; ++k;
        h.age+=dt; h.shy=std::max(0.,h.shy-dt);
        if(h.calls>0.) h.calls=std::max(0.,h.calls-dt); else if(h.calls<0.) h.calls=std::min(0.,h.calls+dt);
        const double most=h.does==Do::Shoot?.55:h.does==Do::Pass?.40:h.does==Do::Head?.55:h.does==Do::Volley?1.5:h.does==Do::Dive?1.5:h.does==Do::Wave?1.1:99.;
        if(h.age>.30) h.turns=false;
        if(h.age>most) h.does=Do::Count;
        if(!h.here) { h.joined=0.; h.has=0.; h.does=Do::Count; if(ball.holder==me) { ball.holder=-1; ball.free=0.; ball.vx=ball.vy=0.; } h.press=false; if(bearer==me && phase==Phase::Cup) bearer=-1; continue; }
        if(h.joined<=0.) { Say(Says::Joined,me,h.x,h.y,0.); sinceTheft=0.; }
        h.joined+=dt;
        if(ball.holder==me) h.has+=dt; else h.has=0.;
        if(ball.holder==me) h.waits=0.; else if(phase==Phase::Play) h.waits+=dt;
        // In goal with it in his hands and no button: after a while he throws it out by himself, to whoever waits for it.
        if(h.keeper && ball.holder==me && phase==Phase::Play && h.has>3.5 && h.x*Dir(h.team)<-Long+17.) {
            int to=Wants(h.team); double worth; if(to>=0) to+=Men;
            if(to<0 || std::hypot(PosX(to)-h.x,PosY(to)-h.y)>45. || std::hypot(PosX(to)-h.x,PosY(to)-h.y)<4.) to=Best(me,worth);
            if(to<0) to=Nearest(h.x+Dir(h.team)*20.,0.,h.team,false,true);
            if(to>=0) { const double l=std::hypot(PosX(to)-h.x,PosY(to)-h.y); h.does=Do::Pass; h.age=0.; h.face=std::atan2(PosY(to)-h.y,PosX(to)-h.x); h.turns=true; ++h.kicks; ball.last=me; Pass(me,to,l>12.?Hold(.5+l*.036,.7,1.9):0.); h.shy=1.2; }
        }
        if(h.press) { h.press=false; Press(k-1); }
        // The ball on the spot: whoever runs into it kicks it, button or no button.
        if(phase==Phase::Penalties && !h.keeper && h.speed>1.6 && ball.holder<0 && !ball.shot && ball.to==-1 && h.shy<=0. && std::hypot(ball.vx,ball.vy)<.3 && std::hypot(ball.x-h.x,ball.y-h.y)<.8) Press(k-1);
        // Right before the goal with it and no button: then the ball goes in by itself, as it always did here.
        if(ball.holder==me && h.has>.25 && phase!=Phase::Penalties) {
            const double gx=Dir(h.team)*Long-h.x,far=std::hypot(gx,h.y);
            if(far<7.5 && h.speed>1.5 && Target(k-1)==-2) Press(k-1);
        }
        // In goal: whatever comes near him is his.
        if(h.keeper && ball.shot && ball.verdict==5 && ball.vx*(phase==Phase::Penalties?-1.:Dir(h.team))<0. && ball.fly<.05) {
            const double reach=h.does==Do::Dive?3.4:1.5;
            const bool there=std::abs(ball.x-h.x)<4.5 && std::abs(ball.aimY-h.y)<reach;
            const bool may=score[1-h.team]<score[h.team] || phase==Phase::Penalties;
            if(there) { ball.shot=false; ball.fly=0.; ball.curl=0.; ++h.saves; Say(Says::Save,me,ball.x,ball.y,ball.z,1.); h.shy=0.; Give(me); }
            else if(!may) { ball.shot=false; ball.fly=0.; ball.curl=0.; ball.vx*=-.55; ball.vy*=.6; Say(Says::Post,ball.last,ball.x,ball.y,ball.z,1.); }
            else ball.verdict=1;
        }
    }
}

void Match::Heat(double dt)
{
    double want=.12;
    if(phase==Phase::Play) {
        const double near=Hold((std::abs(ball.x)-14.)/34.,0.,1.);
        want=.15+.6*near*near+(ball.shot?.5:0.)+(ball.holder>=Men?.15+.25*near:0.);
    } else if(phase==Phase::Goal) want=clock<feast-2.?1.:.5; else if(phase==Phase::Cup) want=.9; else if(phase==Phase::Aside) want=cars.empty()?.2:.6; else if(phase==Phase::Penalties) want=ball.shot?1.:.5;
    heat+=(Hold(want,0.,1.)-heat)*(1.-std::exp(-(want>heat?2.8:.55)*dt));
}

Moment Match::Now() const
{
    Moment n;
    for(int i=0;i<Men;i++) { const Man& m=men[size_t(i)]; n.who[size_t(i)]={float(m.x),float(m.y),float(m.hop),float(m.yaw),float(m.speed),float(m.tilt),float(m.age),float(m.way),uint8_t(m.doing),true}; }
    for(int i=0;i<Humans;i++) { const Human& h=humans[size_t(i)]; n.who[size_t(Men+i)]={float(h.x),float(h.y),float(h.z),float(h.yaw),float(h.speed),0.f,float(h.age),float(h.joined),uint8_t(h.does),h.here}; }
    n.bx=float(ball.x); n.by=float(ball.y); n.bz=float(ball.z); n.sx=float(ball.spinX); n.sy=float(ball.spinY);
    return n;
}

const Moment& Match::Back(double seconds) const { const int k=std::clamp(int(seconds*Beats)+1,1,std::max(1,filled)); return reel[size_t((next-k+2*Kept)%Kept)]; }

void Match::Record(double dt)
{
    tick+=dt;
    if(tick<1./Beats) return;
    tick=std::fmod(tick,1./Beats);
    reel[size_t(next)]=Now(); next=(next+1)%Kept; filled=std::min(filled+1,Kept);
    if(phase==Phase::Goal && clock<1.3 && filmGoal>=0) film.push_back(Now());
}

void Match::Phases(double dt)
{
    clock+=dt;
    const auto gather=[&](Man& m,int slot,int of,double cx,double cy,double wide,Do does) {
        const double a=2.*Pi*(slot+.35*m.luck)/std::max(1,of),x=cx+std::cos(a)*wide,y=cy+std::sin(a)*wide;
        if(std::hypot(x-m.x,y-m.y)>.55) Go(m,x,y,std::hypot(cx-m.x,cy-m.y)>3.?Quick:2.6,dt);
        else { m.vx=m.vy=m.speed=0.; m.yaw=Around(Toward(m.yaw,std::atan2(cy-m.y,cx-m.x),9.*dt)); Set(m,does); }
    };
    bool there=false; for(const Car& c:cars) there|=c.stops && std::abs(c.x)<Long+3. && std::abs(c.y)<Wide+2.5;
    if(there && phase!=Phase::Aside && phase!=Phase::Empty) {
        Start(Phase::Aside); cup=false; bearer=-1;
        if(ball.holder>=Men) ball.holder=-1;
        ball.shot=false; ball.fly=0.;
        const int who=Nearest(ball.x,ball.y,ball.y>0.?0:1,false); if(who>=0) { ball.net=false; ball.holder=who; ball.last=who; }
    }
    switch(phase) {
    case Phase::Kickoff: {
        // The ball comes to the middle by itself: the goalkeeper kicks it there.
        const double off=std::hypot(ball.x,ball.y);
        if(ball.holder>=0 && ball.holder<Men && ball.holder%Eleven) { ball.holder=-1; ball.to=-1; }
        if(off>.6 && ball.holder<Men && ball.to!=-3) {
            const double t=Hold(.8+off*.028,1.,2.3);
            if(clock>.5) {
                Man& k=men[size_t((ball.x>0.?1:0)*Eleven)]; ball.net=false; ball.holder=-1; ball.shot=false; ball.fly=0.; ball.curl=0.;
                if(std::hypot(k.x-ball.x,k.y-ball.y)<9.) { Set(k,Do::Shoot); k.yaw=std::atan2(-ball.y,-ball.x); }
                ball.vx=-ball.x/t; ball.vy=-ball.y/t; ball.vz=.5*Down*t; ball.to=-3; wait=t; ball.last=-1; ball.before=-1; Say(Says::Kick,-1,ball.x,ball.y,ball.z,15.);
                ball.fly=t; ball.aimX=ball.aimY=0.;
            }
        } else if(ball.to==-3) { if(ball.fly<=0.) { ball.vx=ball.vy=0.; ball.x*=.9; ball.y*=.9; if(ball.z<=BallR+.01 && off<.05) { ball.to=-1; ball.x=ball.y=0.; } } }
        taker=takes*Eleven+4;
        int ready=0;
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)]; const double d=Dir(m.team);
            if(m.doing==Do::Shoot && m.age<.6) { Busy(m,dt); continue; }
            if(Dodge(m,dt)) continue;
            m.tilt=m.hop=0.;
            double x=std::min(Places[i%Eleven].u*.72,-3.2)*d,y=Places[i%Eleven].v*.9*d;
            if(i%Eleven==0) { x=-d*(Long-1.2); y=0.; }
            if(i%Eleven==4) { x=-d*(i==taker?.62:9.4); y=i==taker?0.:2.5; }
            if(i%Eleven==5 && m.team==takes) { x=-d*7.; y=-5.*d; }
            const double l=std::hypot(x-m.x,y-m.y);
            if(l>.4) Go(m,x,y,l>18.?Quick+1.:l>7.?4.9:3.2,dt); else { m.vx=m.vy=m.speed=0.; if(m.doing==Do::Move || m.doing==Do::Aside) Set(m,Do::Stand); m.yaw=Around(Toward(m.yaw,std::atan2(-m.y,-m.x),6.*dt)); ++ready; }
        }
        const Man& t=men[size_t(taker)];
        if(clock>1.8 && ball.to==-1 && std::hypot(ball.x,ball.y)<.1 && std::hypot(t.x,t.y)<1.1 && (ready>=Men-6 || clock>7.)) {
            phase=Phase::Play; clock=0.; ball.last=-1; Say(Says::Kickoff,taker,0.,0.,0.);
            int him=Wants(takes); if(him>=0 && std::hypot(humans[size_t(him)].x,humans[size_t(him)].y)>32.) him=-1;
            Pass(taker,him>=0?Men+him:takes*Eleven+5);
        }
        break;
    }
    case Phase::Play: {
        played+=dt; slow+=dt; sinceTheft+=dt; sinceKeeper+=dt;
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)];
            if(Dodge(m,dt)) continue;
            if(i%Eleven==0) { if(m.doing==Do::Shoot) { Busy(m,dt); continue; } Keep(i,dt); continue; }
            if(m.doing!=Do::Stand && m.doing!=Do::Move && m.doing!=Do::Aside) { Busy(m,dt); if(m.doing!=Do::Stand) continue; }
            if(m.rest>0.) { Go(m,m.x,m.y,0.,dt); continue; }
            if(ball.holder==i) Carry(i,dt); else Think(i,dt);
        }
        // Long enough: whoever is ahead, there is a cup.
        if(played>600. && Plays() && ball.holder<0 && !ball.shot) { Start(Phase::Cup); }
        // Nothing comes of it.
        if(ball.holder<0 && ball.free>9.) { ball.vx=ball.vy=0.; if(ball.free>14.) { takes=Chance()<.5?0:1; Start(Phase::Kickoff); } }
        break;
    }
    case Phase::Restart: {
        const double side=goalSide?1.:-1.;
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)]; const double d=Dir(m.team);
            if(Dodge(m,dt)) continue;
            if(i%Eleven==0 && m.doing!=Do::Shoot) { Keep(i,dt); if(corner || m.team!=takes) continue; }
            if(m.doing!=Do::Stand && m.doing!=Do::Move && m.doing!=Do::Aside) { if(m.doing!=Do::Hold) Busy(m,dt); if(m.doing!=Do::Stand) continue; }
            if(i%Eleven==0 || i==taker) continue;
            double x,y;
            if(corner) {
                // Before the goal: those who attack and those who mark them.
                const int k=i%Eleven; const bool attack=m.team==takes;
                x=side*(Long-(attack?5.5+2.4*((k*5)%4):4.+2.6*((k*3)%4))); y=((k*37)%13-6)*(attack?1.05:.85);
                if(k<=2 && attack) { x=side*18.; y=(k-1.5)*16.; }
                if(k>=6 && !attack) { x=side*20.; y=(k-6.5)*22.; }
            } else { Place(i,x,y); (void)d; }
            const double l=std::hypot(x-m.x,y-m.y);
            if(l>.5) Go(m,x,y,l>7.?Quick:3.4,dt); else { Go(m,m.x,m.y,0.,dt); m.yaw=Around(Toward(m.yaw,std::atan2(ball.y-m.y,ball.x-m.x),6.*dt)); }
        }
        if(corner) {
            const double cx=side*(Long-.35),cy=cornerY*(Wide-.35);
            if(clock>.9 && ball.to!=-3 && std::hypot(ball.x-cx,ball.y-cy)>.3) { const double t=.95; ball.net=false; ball.vx=(cx-ball.x)/t; ball.vy=(cy-ball.y)/t; ball.vz=.5*Down*t; ball.fly=t; ball.curl=0.; ball.to=-3; }
            if(ball.to==-3 && ball.fly<=0.) { ball.x=cx; ball.y=cy; ball.vx=ball.vy=0.; if(ball.z<=BallR+.02) { ball.z=BallR; ball.vz=0.; ball.to=-1; } }
            if(taker<0) {
                taker=Nearest(cx,cy,takes,false);
                for(int h=0;h<Humans;h++) if(humans[size_t(h)].here && humans[size_t(h)].team==takes && std::hypot(humans[size_t(h)].x-cx,humans[size_t(h)].y-cy)<9.) taker=Men+h;
            }
            if(taker<Men) {
                Man& m=men[size_t(taker)]; const double tx=cx+side*.45,ty=cy+cornerY*.55;
                if(m.doing==Do::Stand || m.doing==Do::Move) {
                    if(std::hypot(tx-m.x,ty-m.y)>.3) Go(m,tx,ty,Quick+.6,dt);
                    else {
                        m.yaw=Around(Toward(m.yaw,std::atan2(-m.y,side*(Long-8.)-m.x),7.*dt));
                        if(ball.to==-1 && clock>3.) {
                            int to=-1; double best=1.e9;
                            for(int h=0;h<Humans;h++) if(humans[size_t(h)].here && humans[size_t(h)].team==takes && !humans[size_t(h)].keeper && std::hypot(humans[size_t(h)].x-side*Long,humans[size_t(h)].y)<24.) to=Men+h;
                            if(to<0) for(int j=takes*Eleven+3;j<(takes+1)*Eleven;j++) if(j!=taker) { const double c=std::hypot(men[size_t(j)].x-side*(Long-8.),men[size_t(j)].y)+Chance()*5.; if(c<best) { best=c; to=j; } }
                            phase=Phase::Play; clock=0.; ball.last=taker; Cross(taker,to<0?takes*Eleven+7:to);
                        }
                    }
                }
            }
            if(clock>11.) { ball.to=-1; phase=Phase::Play; clock=0.; }
        } else {
            // The goalkeeper gets another ball, and throws it.
            const int k=takes*Eleven; Man& m=men[size_t(k)];
            if(clock>.8 && ball.holder!=k && ball.to!=-3) { const double t=.85; ball.net=false; ball.x=side*(Long+5.); ball.y=cornerY*9.; ball.z=1.; ball.vx=(m.x-ball.x)/t; ball.vy=(m.y-ball.y)/t; ball.vz=.5*Down*t; ball.fly=t; ball.curl=0.; ball.to=-3; }
            if(ball.to==-3 && ball.fly<=0.) { ball.to=-1; m.shy=0.; ball.last=-1; Give(k); m.think=.7; phase=Phase::Play; clock=0.; }
            if(clock>4.) { phase=Phase::Play; clock=0.; ball.to=-1; }
        }
        break;
    }
    case Phase::Goal: {
        const int team=scorer>=0?Team(scorer):goalSide?0:1;
        // To whoever scored, or who gave the ball: he is the one of flesh and blood if there is one in it.
        int hero=scorer; if(hero<Men && helper>=Men) hero=helper;
        const double hx=PosX(hero),hy=PosY(hero);
        int slot=0;
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)];
            if(Dodge(m,dt)) { continue; }
            if(i%Eleven==0 && (m.doing==Do::Dive || m.doing==Do::Lie || m.doing==Do::Rise)) { Keep(i,dt); continue; }
            if(m.doing==Do::Shoot || m.doing==Do::Head || m.doing==Do::Volley || m.doing==Do::Slide || m.doing==Do::Tumble || m.doing==Do::Pass || m.doing==Do::Throw) { Busy(m,dt); if(m.doing!=Do::Stand) continue; }
            m.tilt=m.hop=0.;
            if(m.team==team && clock<feast-1.5) {
                if(i==hero) {
                    // On his knees before the stand, and then they are all there.
                    if(clock<1.7 && m.doing!=Do::Knees) { Go(m,m.x+(goalSide?4.:-4.),m.y+(m.y>0.?6.:-6.),Quick,dt); m.x=Hold(m.x,-Long-2.,Long+2.); m.y=Hold(m.y,-Wide-1.,Wide+1.); if(clock>1.55) Set(m,Do::Knees); }
                    else if(m.doing==Do::Knees) Busy(m,dt);
                    else { m.vx=m.vy=m.speed=0.; Set(m,Do::Cheer); }
                    continue;
                }
                if(i%Eleven==0) { m.vx=m.vy=m.speed=0.; Set(m,Do::Cheer); continue; }
                const int of=Eleven-1-(hero<Men?1:0);
                gather(m,slot++,of,hx,hy,hero>=Men?1.45:1.15,(i+int(clock/2.2))%3==0?Do::Hug:Do::Cheer);
                continue;
            }
            if(m.team!=team) {
                // Well done: they clap for him, and go back.
                if(clock<2.4+m.luck) { Go(m,m.x,m.y,0.,dt); if(m.speed<.3) { m.yaw=Around(Toward(m.yaw,std::atan2(hy-m.y,hx-m.x),6.*dt)); if(clock>.6+m.luck*.5) Set(m,i%3==0?Do::Clap:Do::Stand); } }
                else { double x=std::min(Places[i%Eleven].u*.72,-3.2)*Dir(m.team),y=Places[i%Eleven].v*.9*Dir(m.team); if(std::hypot(x-m.x,y-m.y)>.5) Go(m,x,y,2.6,dt); else Go(m,m.x,m.y,0.,dt); }
                continue;
            }
            Go(m,m.x,m.y,0.,dt); if(m.doing!=Do::Move) Set(m,Do::Stand);
        }
        if(clock>=feast) {
            const bool end=score[team]>=First;
            if(end) Start(Phase::Cup); else if(counted) Start(Phase::Penalties); else Start(Phase::Kickoff);
        }
        break;
    }
    case Phase::Cup: {
        // It comes down slowly in the middle; whoever gets there first holds it up, and that is mostly him.
        const bool people=Plays();
        if(bearer<0) {
            cupZ+=(1.02-cupZ)*(1.-std::exp(-.95*dt));
            if(cupZ<2.2) for(int h=0;h<Humans;h++) if(humans[size_t(h)].here && std::hypot(humans[size_t(h)].x-cupX,humans[size_t(h)].y-cupY)<1.5 && bearer<0) { bearer=Men+h; wait=clock; humans[size_t(h)].does=Do::Count; Say(Says::Lifted,bearer,cupX,cupY,1.6); }
            if(clock>(people?40.:7.) && bearer<0) { bearer=score[1]>score[0]?Eleven+4:4; wait=clock; Say(Says::Lifted,bearer,cupX,cupY,1.6); }
        }
        const double cx=bearer>=0?PosX(bearer):0.,cy=bearer>=0?PosY(bearer):0.;
        if(bearer>=0) { cupX=cx; cupY=cy; cupZ=1.75; }
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)];
            if(Dodge(m,dt)) continue;
            if(m.doing!=Do::Stand && m.doing!=Do::Move && m.doing!=Do::Aside && m.doing!=Do::Cheer && m.doing!=Do::Hug && m.doing!=Do::Clap && m.doing!=Do::Lift && m.doing!=Do::Hold) { if(m.doing==Do::Dive || m.doing==Do::Lie || m.doing==Do::Rise) { Keep(i,dt); continue; } Busy(m,dt); if(m.doing!=Do::Stand) continue; }
            m.tilt=m.hop=0.;
            if(i==bearer) { m.vx=m.vy=m.speed=0.; if(std::hypot(m.x,m.y)>1.2) Go(m,0.,0.,3.6,dt); else Set(m,Do::Lift); continue; }
            const bool inner=m.team==0;                                   // both teams round it: everybody is glad
            gather(m,i%Eleven,Eleven,cx,cy,bearer>=0?(inner?2.1:3.5):(inner?3.4:4.8),bearer>=0?((i+int(clock/1.7))%4==0?Do::Hug:Do::Cheer):Do::Clap);
        }
        if(bearer>=0 && !counted) { counted=true; ++matches; if(bearer>=Men) ++cups; }
        if(bearer>=0 && clock>wait+(people?16.:6.)) {
            cup=false; bearer=-1; score[0]=score[1]=0; played=0.; shotsHis=std::min(shotsHis,2); takes=Chance()<.5?0:1; kit=(kit+1+int(Chance()*4.))%6; Start(Phase::Kickoff);
        }
        break;
    }
    case Phase::Aside: {
        // To the side lines, and there they cheer for what he does.
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)];
            if(Dodge(m,dt)) continue;
            m.tilt=m.hop=0.;
            const double y=(m.y>=0.?1.:-1.)*35.9,x=Hold((i%Eleven-3.5)*3.1+(m.team?14.:-14.),-50.,50.);
            if(std::hypot(x-m.x,y-m.y)>.6) Go(m,x,y,Quick,dt);
            else {
                m.vx=m.vy=m.speed=0.; double fast=0.,cx=0.,cy=0.; for(const Car& c:cars) if(std::abs(c.speed)>=fast) { fast=std::abs(c.speed); cx=c.x; cy=c.y; }
                m.yaw=Around(Toward(m.yaw,std::atan2(cy-m.y,cx-m.x),5.*dt));
                if(ball.holder==i) Set(m,Do::Hold); else if(m.doing==Do::Stand || m.age>2.2+m.luck*2.) Set(m,fast>6.?(Chance()<.6?Do::Cheer:Do::Clap):Chance()<.3?Do::Wave:Do::Clap);
            }
        }
        if(there) wait=0.; else wait+=dt;
        if(wait>2.2) { if(ball.holder>=0) { ball.holder=-1; ball.vx=ball.vy=0.; } takes=Chance()<.5?0:1; Start(Phase::Kickoff); }
        break;
    }
    case Phase::Penalties: {
        // The ball on the spot, the others in a row along the edge of the box. Who is in goal: a child, or a player of flesh and blood.
        const double sx=Long-11.;
        int shooter=-1; bool guard=false;
        for(int h=0;h<Humans;h++) if(humans[size_t(h)].here) { if(humans[size_t(h)].keeper) guard=true; else shooter=h; }
        const bool ownTurn=shooter<0;                                    // he stands in goal by himself: the children shoot at him
        int team=0; for(const Human& h:humans) if(h.here && h.keeper) team=1-h.team;
        for(int i=0;i<Men;i++) {
            Man& m=men[size_t(i)];
            if(Dodge(m,dt)) continue;
            if(i==Eleven) { if(m.doing==Do::Shoot) { Busy(m,dt); continue; } if(guard) { Go(m,Long+2.6,8.,3.,dt); if(m.speed<.4) Set(m,Do::Clap); continue; } if(ball.holder==i) ball.holder=-1; Keep(i,dt); continue; }
            if(m.doing==Do::Shoot || m.doing==Do::Tumble || m.doing==Do::Slide || m.doing==Do::Pass || m.doing==Do::Head || m.doing==Do::Volley || m.doing==Do::Knees || m.doing==Do::Throw) { Busy(m,dt); if(m.doing!=Do::Stand) continue; }
            if(i==taker) continue;
            m.tilt=m.hop=0.;
            const int k=i%Eleven; const double x=Long-17.6-(k%2)*.7,y=(m.team?1.:-1.)*(2.4+1.35*k);
            if(std::hypot(x-m.x,y-m.y)>.4) Go(m,x,y,4.2,dt); else { m.vx=m.vy=m.speed=0.; m.yaw=Around(Toward(m.yaw,std::atan2(-m.y,Long-m.x),6.*dt)); if(m.doing==Do::Move) Set(m,Do::Stand); if(m.age>3.+m.luck*4.) Set(m,m.doing==Do::Stand && Chance()<.5?Do::Clap:Do::Stand); }
        }
        const double off=std::hypot(ball.x-sx,ball.y);
        const bool idle=ball.holder<0 && !ball.shot && std::hypot(ball.vx,ball.vy)<.4;
        const bool caught=ball.holder>=Men && humans[size_t(ball.holder-Men)].keeper;
        if((idle || caught || ball.net) && ball.to!=-3 && off>.3) {
            wait+=dt; double close=99.; for(const Human& h:humans) if(h.here && !h.keeper) close=std::min(close,std::hypot(h.x-ball.x,h.y-ball.y));
            if(wait>(caught || ball.net || off>9.?1.1:close<3.?9.:2.5)) { const double t=Hold(.7+off*.03,.8,1.6); if(caught) humans[size_t(ball.holder-Men)].shy=1.6; ball.holder=-1; ball.net=false; ball.vx=(sx-ball.x)/t; ball.vy=-ball.y/t; ball.vz=.5*Down*t; ball.fly=t; ball.curl=0.; ball.to=-3; ball.last=-1; ball.before=-1; wait=0.; }
        } else if(ball.to!=-3 && off<=.3) wait=0.;
        if(ball.to==-3 && ball.fly<=0.) { ball.vx=ball.vy=0.; ball.x+=(sx-ball.x)*.2; ball.y*=.8; if(ball.z<=BallR+.02) { ball.x=sx; ball.y=0.; ball.to=-1; ball.z=BallR; ball.vz=0.; } }
        if(ownTurn && guard) {
            if(taker<0) { spot=(spot+1)%(Eleven-1); taker=team*Eleven+1+spot; slow=0.; }
            Man& m=men[size_t(taker)]; slow+=dt;
            if(m.doing==Do::Stand || m.doing==Do::Move || m.doing==Do::Clap) {
                if(off<.1 && !ball.shot && ball.to==-1) {
                    if(slow<4.) { if(std::hypot(sx-3.2-m.x,.8-m.y)>.3) { Go(m,sx-3.2,.8,4.,dt); slow=std::min(slow,2.6); } else { m.vx=m.vy=m.speed=0.; m.yaw=Around(Toward(m.yaw,0.,6.*dt)); if(slow>3.4) slow=4.; } }
                    else { Go(m,sx-.1,0.,4.,dt); if(std::hypot(sx-m.x,m.y)<.75) { ball.last=taker; Shoot(taker,(Chance()-.5)*.5,false); taker=-1; } }
                }
            }
        }
        break;
    }
    default: break;
    }
}

// What the other PC told, a little late and smooth.
void Match::Follow(double dt)
{
    clock+=dt;
    for(Net& n:net) n.push*=std::exp(-2.4*dt);
    for(Human& h:humans) { h.age+=dt; h.shy=std::max(0.,h.shy-dt); h.calls=h.calls>0.?std::max(0.,h.calls-dt):std::min(0.,h.calls+dt); if(h.here) h.joined+=dt; else h.joined=0.; h.has=0.; if(h.press && &h==&humans[size_t(std::max(0,self))] && self>=0) Ahead(self); h.press=false; if(h.age>.30) h.turns=false; }
    if(ball.holder>=Men) humans[size_t(ball.holder-Men)].has=1.;
    if(!told.any) return;
    told.at+=dt; const double s=Hold(told.at/std::max(.02,told.span),0.,1.25);
    for(int i=0;i<Men;i++) {
        Man& m=men[size_t(i)]; const Shape &a=told.from[size_t(i)],&b=told.to[size_t(i)];
        const double x=m.x,y=m.y;
        m.x=a.x+(b.x-a.x)*s; m.y=a.y+(b.y-a.y)*s; m.hop=std::max(0.,a.z+(b.z-a.z)*s); m.yaw=Around(a.yaw+Around(b.yaw-a.yaw)*s); m.tilt=a.tilt+(b.tilt-a.tilt)*s;
        m.speed=b.speed; m.vx=(m.x-x)/std::max(1.e-4,dt); m.vy=(m.y-y)/std::max(1.e-4,dt); m.way+=std::min(.5,std::hypot(m.x-x,m.y-y)); m.age+=dt;
    }
    const double px=ball.x,py=ball.y;
    if(ball.holder<Men || !humans[size_t(ball.holder-Men)].here) { const double r=Hold(told.at/std::max(.02,told.roll),0.,1.25); ball.x=told.b0[0]+(told.b1[0]-told.b0[0])*r; ball.y=told.b0[1]+(told.b1[1]-told.b0[1])*r; ball.z=std::max(BallR,told.b0[2]+(told.b1[2]-told.b0[2])*r); }
    else Dribble(dt);
    if(fore.on) {
        // His own kick goes at once; within half a second it has become the ball that the other PC tells of.
        fore.age+=dt; fore.x+=fore.vx*dt; fore.y+=fore.vy*dt; fore.z=std::max(BallR,fore.z+fore.vz*dt); fore.vz-=Down*dt;
        const double k=Hold((fore.age-.12)/.42,0.,1.),e=k*k*(3.-2.*k);
        ball.x=fore.x+(ball.x-fore.x)*e; ball.y=fore.y+(ball.y-fore.y)*e; ball.z=fore.z+(ball.z-fore.z)*e;
        if(k>=1.) fore.on=false;
    }
    ball.spinX+=(ball.x-px)/BallR; ball.spinY+=(ball.y-py)/BallR;
    if(cup && bearer>=0) { cupX=PosX(bearer); cupY=PosY(bearer); cupZ=1.75; }
}

// As a guest: what his press will do over there, shown here straight away.
void Match::Ahead(int human)
{
    Human& h=humans[size_t(human)]; const int me=Men+human;
    const auto act=[&](Do what,double way) { h.does=what; h.age=0.; h.face=way; h.turns=true; };
    if(phase==Phase::Goal || phase==Phase::Cup || phase==Phase::Aside || phase==Phase::Empty) return;
    if(h.keeper && ball.shot) { if(h.does!=Do::Dive || h.age>1.1) { act(Do::Dive,h.x>0.?Pi:0.); h.calls=(ball.y>h.y?1.:-1.)*.75; Say(Says::Slide,me,h.x,h.y,0.); } return; }
    if(ball.holder!=me || fore.on) { if(ball.holder!=me && (h.does==Do::Count || h.age>.9)) { act(Do::Wave,std::atan2(ball.y-h.y,ball.x-h.x)); h.turns=false; } return; }
    const int to=phase==Phase::Penalties?-2:Target(human);
    const double tx=to==-2?(phase==Phase::Penalties?1.:Dir(h.team))*Long:to>=0?PosX(to):h.x+std::cos(h.aim)*12.,ty=to==-2?0.:to>=0?PosY(to):h.y+std::sin(h.aim)*12.;
    const double way=std::atan2(ty-h.y,tx-h.x),v=to>=0?12.:19.;
    act(to>=0?Do::Pass:Do::Shoot,way); fore={true,0.,ball.x,ball.y,ball.z,std::cos(way)*v,std::sin(way)*v,to>=0?.5:3.};
    Say(to>=0?Says::Pass:Says::Shot,me,ball.x,ball.y,ball.z,to>=0?10.:18.);
}

void Match::Lead()
{
    guest=false; fore.on=false; told.any=false;
    ball.vx=ball.vy=ball.vz=ball.curl=ball.fly=0.; ball.shot=false; if(ball.holder<0) ball.to=-1;
    for(Man& m:men) { m.think=0.; m.shy=0.; m.pace=0.; m.toX=m.x; m.toY=m.y; }
    counted=phase==Phase::Cup && bearer>=0; wait=0.;
    if(phase==Phase::Penalties) Start(Phase::Penalties);
    else if(phase==Phase::Kickoff || phase==Phase::Restart || (phase==Phase::Play && ball.net)) Start(Phase::Kickoff);
}

void Match::Swap(int a,int b)
{
    if(a==b || a<0 || b<0 || a>=Humans || b>=Humans) return;
    std::swap(humans[size_t(a)],humans[size_t(b)]);
    for(int* who:{&ball.holder,&ball.last,&ball.before,&ball.to,&scorer,&helper,&bearer}) { if(*who==Men+a) *who=Men+b; else if(*who==Men+b) *who=Men+a; }
}

void Match::Step(double dt)
{
    if(phase==Phase::Empty) return;
    for(Man& m:men) { m.age+=dt; m.shy=std::max(0.,m.shy-dt); m.rest=std::max(0.,m.rest-dt); }
    if(guest) { for(Man& m:men) m.age-=dt; Follow(dt); Record(dt); return; }
    People(dt);
    Phases(dt);
    Move(dt);
    Nose(dt); Take(dt);
    for(Man& m:men) { m.x=Hold(m.x,-BoardX+.8,BoardX-.8); m.y=Hold(m.y,-BoardY+.5,BoardY-.5); }
    Heat(dt);
    Record(dt);
}

// ---------------------------------------------------------------- to the other PC
namespace
{
struct Out_ { uint8_t* at; int room,used=0; void B(uint32_t v) { if(used<room) at[used]=uint8_t(v); ++used; } void W(double v,double step) { const int k=int(Hold(std::round(v/step),-32767.,32767.)); B(uint32_t(k)); B(uint32_t(k)>>8); } void A(double v) { B(uint32_t(int(std::floor(v/(2.*Pi)*256.+.5)))); } };
struct In_ { const uint8_t* at; int size,used=0; uint32_t B() { const uint32_t v=used<size?at[used]:0u; ++used; return v; } double W(double step) { const uint32_t a=B(); return double(int16_t(uint16_t(a|B()<<8)))*step; } double A() { return Around(double(B())*2.*Pi/256.); } };
}
int Match::Pack(uint8_t* into,int room) const
{
    Out_ o{into,room};
    o.B(0x56); o.B(uint32_t(phase)); o.W(clock,.02); o.B(uint32_t(score[0])); o.B(uint32_t(score[1])); o.B(uint32_t(ball.holder+4)); o.B(uint32_t(ball.last+4)); o.B(uint32_t(scorer+4)); o.B(uint32_t(helper+4));
    o.B((cup?1u:0u)|(goalSide?2u:0u)|(ball.shot?4u:0u)|(ball.net?8u:0u)); o.B(uint32_t(bearer+4)); o.B(uint32_t(ball.to+4)); o.B(uint32_t(heat*255.)); o.B(uint32_t(kit));
    o.W(cupX,.01); o.W(cupY,.01); o.W(cupZ,.01); o.W(ball.x,.01); o.W(ball.y,.01); o.W(ball.z,.01); o.W(played,.05);
    for(const Man& m:men) { o.W(m.x,.01); o.W(m.y,.01); o.A(m.yaw); o.B(uint32_t(Hold(m.speed*20.,0.,255.))); o.B(uint32_t(int(Hold(m.tilt*60.,-127.,127.)))); o.B(uint32_t(Hold(m.hop*200.,0.,255.))); o.B(uint32_t(m.doing)); o.B(uint32_t(Hold(m.age*40.,0.,255.))); }
    for(const Human& h:humans) { o.B((h.here?1u:0u)|(h.team?2u:0u)|(h.keeper?4u:0u)); o.B(uint32_t(h.does)); o.B(uint32_t(h.goals)); }
    return o.used<=room?o.used:0;
}
bool Match::Unpack(const uint8_t* from,int size)
{
    In_ in{from,size};
    if(size<29+Men*10+Humans*3 || in.B()!=0x56) return false;
    const uint32_t ph=in.B(); if(ph>=uint32_t(Phase::Count)) return false;
    for(int i=0;i<Men;i++) if(from[29+i*10+8]>=uint8_t(Do::Count)) return false;
    const int held=bearer; const Phase was=phase; phase=Phase(ph); clock=in.W(.02);
    const int s0=int(in.B()),s1=int(in.B()); const auto who=[&]() { const int v=int(in.B())-4; return v>=Everyone?-1:v; };
    const int holder=std::max(-1,who()); const int last=std::max(-1,who()); scorer=std::max(-1,who()); helper=std::max(-1,who());
    const uint32_t bits=in.B(); cup=bits&1; goalSide=bits&2?1:0; const bool shot=bits&4,inNet=bits&8;
    bearer=std::max(-1,who()); ball.to=who(); heat=in.B()/255.; kit=int(in.B()%6);
    cupX=in.W(.01); cupY=in.W(.01); cupZ=in.W(.01); const double bx=in.W(.01),by=in.W(.01),bz=in.W(.01); played=in.W(.05);
    // The same words as at the other side, so that it sounds and sparkles here as well.
    const bool own=self>=0 && last==Men+self && (fore.on || humans[size_t(self)].age<.7);        // that one he heard already
    if(shot && !ball.shot && !own) Say(Says::Shot,last,bx,by,bz,18.);
    if(holder>=0 && holder!=ball.holder) Say(Says::Caught,holder,bx,by,bz);
    if(holder<0 && ball.holder>=0 && !shot && !own) Say(Says::Pass,ball.holder,bx,by,bz,10.);
    if(inNet && !ball.net) { const int s=bx>0.?1:0; net[s]={bx,by,bz,.9,net[s].hits+1}; Say(Says::Net,-1,bx,by,bz,15.); }
    if(phase!=was) {
        if(phase==Phase::Goal) {
            Say(Says::Goal,scorer,bx,by,bz); film.clear(); const int back=std::min(filled,Beats*5); for(int k=back;k>0;k--) film.push_back(reel[size_t((next-k+Kept)%Kept)]); filmGoal=int(film.size());
        } else if(phase==Phase::Cup) Say(Says::Cup,-1,0.,0.,0.); else if(phase==Phase::Play && was==Phase::Kickoff) Say(Says::Kickoff,last,0.,0.,0.);
    }
    if(phase==Phase::Cup && bearer>=0 && (held<0 || was!=Phase::Cup)) { ++matches; if(bearer>=Men) ++cups; }
    score[0]=s0; score[1]=s1; ball.holder=holder; ball.last=last; ball.shot=shot; ball.net=inNet;
    const bool first=!told.any;
    for(int i=0;i<Men;i++) {
        Man& m=men[size_t(i)]; Shape b; b.x=float(in.W(.01)); b.y=float(in.W(.01)); b.yaw=float(in.A()); b.speed=float(in.B()/20.); b.tilt=float(int8_t(uint8_t(in.B())))/60.f; b.z=float(in.B()/200.); const Do does=Do(in.B()); const double age=in.B()/40.;
        Shape a=b; if(!first && std::hypot(m.x-b.x,m.y-b.y)<6.) { a.x=float(m.x); a.y=float(m.y); a.yaw=float(m.yaw); a.tilt=float(m.tilt); a.z=float(m.hop); }
        told.from[size_t(i)]=a; told.to[size_t(i)]=b;
        if(does!=m.doing || age<m.age-.5) { m.doing=does; m.age=age; }
    }
    for(int i=0;i<Humans;i++) { const uint32_t f=in.B(); humans[size_t(i)].team=f&2?1:0; humans[size_t(i)].keeper=f&4; const Do d=Do(in.B()); Human& h=humans[size_t(i)]; if(d<=Do::Count && d!=h.does && !(i==self && h.does!=Do::Count && h.age<.6)) { if(d!=Do::Count) h.age=0.; h.does=d; } h.goals=int(in.B()); }
    // Somebody stopped the ball that was already far on here: it flies back quickly, and does not vanish. Only for a new kick-off or a corner it lies there at once.
    const double gap=std::hypot(ball.x-bx,ball.y-by); const bool jump=gap>(phase!=was?9.:20.);
    told.b0[0]=float(first || jump?bx:ball.x); told.b0[1]=float(first || jump?by:ball.y); told.b0[2]=float(first || jump?bz:ball.z); told.b1[0]=float(bx); told.b1[1]=float(by); told.b1[2]=float(bz);
    told.span=first?.066:Hold(told.at,.03,.25); told.roll=first || jump?told.span:Hold(gap/45.,told.span,.3); told.at=0.; told.any=true;
    return in.used<=size;
}
}
}
