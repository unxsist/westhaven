// The meadow opposite the fair: who is on what, where he is then, and what is said about it. See IslandSpelWeide.h.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace meadow
{
constexpr double Pi=3.14159265358979323846;
constexpr double Comes=2.2;                                               // a child of the town waits this long: maybe his friend is on his way
double Ease(double a,double b,double t) { const double k=std::clamp((t-a)/(b-a),0.,1.); return k*k*(3.-2.*k); }
struct Way { double x,y,reach; };
Way Beside(Weide::Toy t,int side)
{
    switch(t) {
    case Weide::Reus: return side?Way{-6.2,0.,2.6}:Way{-.3,2.3,2.2};
    case Weide::Wip: return {side?2.5:-2.5,-1.25,1.8};
    case Weide::Plons: return side?Way{-.3,0.,2.}:Way{8.5,-2.5,2.};
    case Weide::Trek: return {side?4.7:-4.7,0.,2.5};
    case Weide::Baan: return {-1.7,0.,1.35};
    case Weide::Koe: return {side?-1.5:.5,1.3,1.35};
    case Weide::Zwaai: return side?Way{-2.35,1.15,1.9}:Way{.4,1.5,1.7};
    default: return {0.,0.,0.};
    }
}
}
using namespace meadow;

Weide::Frame Weide::Stands(Toy t,int lane)
{
    switch(t) {
    case Reus: return {at::KX(-704.),at::KY(124.),Pi*.5};
    case Wip: return {at::KX(-722.),at::KY(84.),0.};
    case Plons: return {at::KX(-700.),at::KY(74.5),Pi*.5};
    case Trek: return {at::KX(-714.),at::KY(104.),0.};
    case Zwaai: return {at::KX(-723.),at::KY(117.),Pi*.5};
    case Koe: return {at::KX(-724.),at::KY(141.5),Pi*.5};
    default: return {at::KX(-714.5),at::KY(lane>1?60.9:59.),Pi};       // clear of the bay road, which is seven metres wide to either side
    }
}
void Weide::Out(const Frame& f,double x,double y,double& wx,double& wy) { const double c=std::cos(f.yaw),s=std::sin(f.yaw); wx=f.x+x*c-y*s; wy=f.y+x*s+y*c; }
Weide::Frame Weide::Spot(Toy t,int side)
{
    const Frame f=Stands(t,1+side); const Way w=Beside(t,side); Frame at{0.,0.,f.yaw}; Out(f,w.x,w.y,at.x,at.y);
    if(t==Wip || (t==Plons && !side)) at.yaw=f.yaw+Pi*.5;
    else if(t==Reus && !side) at.yaw=f.yaw-Pi*.5;
    else if(t==Trek && side) at.yaw=f.yaw+Pi;
    return at;
}

// The other one let go of the swing: whoever pushed runs along, round the bale, and is there when he comes down; then he is the one who walks back to the seat.
static double RunsAlong(const Weide& m,double s,double& x,double& y,double& z)
{
    const Weide::Leap l=m.Leaps(); const double end=m.Ends(),there=std::max(1.7,end-Weide::WalksLong-Weide::LiesLong+.1),run=Ease(.25,there,s),aside=Ease(.25,.25+.55*(there-.25),s),back=Ease(end-Weide::WalksLong,end-.25,s),seen=(l.zone==2?16.2:l.x1)-1.9;
    x+=(seen-x)*run*(1.-back); y+=(3.05-y)*aside;
    if(back>0.) { const double a=m.swing.Angle(),on=Ease(.8,1.,back); x=seen*(1.-back)+Weide::ZwaaiArm*std::sin(a)*on; y=3.05*(1.-Ease(.04,1.,back)); z=(Weide::ZwaaiTop-Weide::ZwaaiArm*std::cos(a))*on; }
    return back;
}

int Weide::Who(Toy t,int place) const
{
    if(me.on==t && Place(me)==place) return Self;
    for(int i=0;i<Friends;i++) if(mates[size_t(i)].on==t && Place(mates[size_t(i)])==place) return i;
    return t!=Baan && t!=None && lone[t]>-1.e8 && now-lone[t]>Comes?int(Town):int(Nobody);
}
int Weide::Boss(Toy t) const
{
    for(int i=0;i<Friends;i++) { if(me.on==t && i==number) return Self; if(mates[size_t(i)].on==t) return i; }
    return me.on==t?int(Self):int(Nobody);
}
double Weide::Alone(Toy t) const { return lone[t]>-1.e8?now-lone[t]:-1.; }

bool Weide::Near(const Game& g,Toy& t,int& side) const
{
    if(me.on!=None || g.active!=Foot || g.airborne || g.swim || g.Hauled() || g.space.Busy() || g.riding>=0) return false;
    const Pose& p=g.Player(); if(p.x<at::KX(-740.) || p.x>at::KX(-684.) || p.y<at::KY(40.) || p.y>at::KY(150.)) return false;
    double best=1.; bool any=false;
    for(int i=1;i<Toys;i++) for(int s=0;s<2;s++) { const Frame f=Spot(Toy(i),s); const double d=std::hypot(p.x-f.x,p.y-f.y)/Beside(Toy(i),s).reach; if(d<best) { best=d; t=Toy(i); side=s; any=true; } }
    if(!any) return false;
    // His friend has that place: then the other one is his.
    if(Real(Who(t,side))) { if(t==Baan || Real(Who(t,1-side))) return false; side=1-side; }
    return true;
}

bool Weide::Use(Game& g)
{
    if(me.on!=None) { if(CanLeave()) Leave(g); return true; }
    Toy t=None; int side=0; if(!Near(g,t,side)) return false;
    me=Kid(); me.on=t; me.base=side^(turns[t]&1); me.since=now; aimX=aimY=0.; gotIn++; urgent[None]=true; g.spel.busy=true; Puts(g);
    return true;
}

void Weide::Leave(Game& g)
{
    if(me.on==None) { g.spel.busy=false; return; }
    const int side=Place(me); Frame f=Spot(me.on,side);
    // Out of the ball in the middle of the lane: beside it, not all the way back.
    if(me.on==Reus && !side && lanes[0].phase!=Lane::Ready) { const Frame s=Stands(Reus); Out(s,std::clamp(lanes[0].sim.ball.at.x,0.,30.),6.4,f.x,f.y); }
    if(me.on==Trek && rope.phase>=Rope::Mud) { const Frame s=Stands(Trek); Out(s,side?3.6:-3.6,-3.4,f.x,f.y); }
    me=Kid(); gotOut++; urgent[None]=true; left=now; g.spel.busy=false;
    Pose& p=g.fleet[Foot]; p.x=f.x; p.y=f.y; p.z=g.Floor(f.x,f.y,Ground+.5); p.yaw=f.yaw; p.speed=p.vz=0.; g.airborne=false;
}

// ---------------------------------------------------------------- where everybody is
Perched Weide::Seat(Toy t,int place) const
{
    const Frame f=Stands(t,1+place); double x=0.,y=0.,z=0.,way=0.,px=0.,pz=1.;                         // px, pz: which way his head points, in the plane ahead
    switch(t) {
    case Reus: {
        const Lane& l=lanes[0]; const double back=l.pull*4.2,s=now-l.since;
        if(!place) {
            if(l.phase==Lane::Ready) { x=-back; z=l.sim.ballR; }
            else if(l.phase==Lane::Back) {
                // Home along the side, in its own gutter, while the pins jump up again.
                // From where the ball came to rest: against pins that lie there that is up to a metre before the curtain.
                double bx=0.,by=0.,bz=0.; Ball(l,bx,by,bz); const double k=Ease(0.,1.,s/Lasts(l,true,Lane::Back)),rest=std::max(0.,1.-k*4.); x=bx*(1.-k); y=6.*std::min(1.,3.2*std::min(k,1.-k))+by*rest; z=l.sim.ballR+(bz-l.sim.ballR)*rest; way=Pi*Ease(0.,.12,k)*(1.-Ease(.9,1.,k));
            } else Ball(l,x,y,z);
            z-=.82;                                                       // he stands on the inside of the ball
        } else if(l.phase==Lane::Ready) x=-back-1.75; else x=-1.75-(4.2*l.drawn+.5*std::min(1.,s*4.))*(1.-Ease(.9,2.4,now-l.thrown));       // he is thrown back when he lets go, and then runs to the line to see it
        break; }
    case Wip: {
        x=place?WipArm:-WipArm; y=0.; way=place?Pi:0.; const double tip=Tilt()*(place?1.:-1.);         // 1: his own side is down
        z=WipHigh+(WipLow-WipHigh)*(tip*.5+.5);
        if(board.going && board.flyer==place && now>=board.t0) z=std::max(z,Height(now));
        // The hop with which it all begins: he jumps on the high end, and off flies the other one.
        if(board.going && board.flyer!=place && now<board.t0) { const double k=std::clamp(1.-(board.t0-now)/.55,0.,1.); z=WipHigh+3.2*k*(1.-k); }
        break; }
    case Plons:
        if(place) { x=-.2; break; }
        { const double s=Fell(); x=PlonsFar; way=Pi; z=1.55;
          if(s>=0. && s<FellLong) { z=s<.42?1.55-8.2*s*s:s<1.05?.10:s<3.05?.10+.36*Ease(1.05,1.3,s):.46+(1.55-.46)*Ease(3.05,3.6,s)+1.1*std::max(0.,1.-std::pow((s-3.32)/.3,2)); }
          break; }
    case Trek: {
        const double s=now-rope.since; way=place?Pi:0.; const double side=place?1.:-1.; x=side*(TrekEdge+.55)+rope.at;
        if(rope.phase==Rope::Mud) {
            const bool first=rope.ends==place || rope.ends==2; const double from=x,to=side*(rope.ends==2?1.7:first?.7:1.1),t0=rope.ends==2?.9:first?0.:1.15,t1=t0+(rope.ends==2?.7:first?.55:.8);
            const double k=Ease(t0,t1,s); x=from+(to-from)*k; z=(rope.ends==2?.9:first?.3:2.1)*4.*k*(1.-k)-.22*k; if(rope.ends==2) x=side*(std::abs(from)+.7*Ease(0.,.3,s)*(1.-k)-(std::abs(from)-1.7)*k);
        } else if(rope.phase==Rope::Washes) { const double k=Ease(1.5,2.5,s),from=rope.ends==2?1.7:rope.ends==place?.7:1.1; x=side*(from+(TrekEdge+.55-from)*k); z=-.22*(1.-k)+1.6*k*(1.-k); }
        break; }
    case Baan: {
        const Lane& l=lanes[size_t(1+place)]; const double s=now-l.since,pull=l.phase==Lane::Ready?l.pull:l.phase==Lane::Rolls?std::clamp((l.speed-5.)/4.2,0.,1.):0.,k=l.phase==Lane::Ready?0.:l.phase==Lane::Rolls?Ease(0.,.4,s):l.phase==Lane::Back?1.-Ease(.2,1.3,s):1.;
        x=-.95-.25*pull; x+=(-.55-x)*k; y=l.phase==Lane::Back?k*(l.y*.6+.18):l.y+(.18-l.y*.4)*k; break; }       // a step along with the ball, and a little aside to look past it
    case Koe: CowAt(place,x,y,z,way); break;
    case Zwaai: {
        const auto& w=swing; const double s=now-w.t; int part=0; double k=0.;
        if(!place) {
            if(w.away) { Flight(s,x,y,z,part,k); x+=w.offX; z+=w.offZ; if(part==0) { const double turn=-2.*Pi*std::floor(w.leaps%3==0?1.:Leaps().flies>1.9?1.:0.)*Ease(.15,.85,k); px=std::sin(-turn); pz=std::cos(turn); } else if(part==3) way=Pi*(1.-Ease(.86,1.,k)); }
            else { const double a=w.Angle(); x=ZwaaiArm*std::sin(a); z=ZwaaiTop-ZwaaiArm*std::cos(a); px=-std::sin(a); pz=std::cos(a); }
        } else {
            // Beside the way of the seat; he leans in to push, and when the other flies he runs along to see it. Afterwards he may sit on it himself.
            const double in=Ease(0.,.12,now-w.pushed)*(1.-Ease(.3,.8,now-w.pushed)); x=-2.35+1.05*in; y=1.15-.38*in;
            if(const double fell=now-w.swept; fell<1.6) { const double o=Ease(0.,.18,fell)*(1.-Ease(1.15,1.6,fell)); x-=.9*o; y+=.35*o; }
            if(w.away) { const double back=RunsAlong(*this,s,x,y,z); way=back>0. && back<.9?Pi:0.; }
        }
        break; }
    default: break;
    }
    Perched p{}; const double yaw=f.yaw+way; Out(f,x,y,p.x,p.y); p.z=Ground+z; const double c=std::cos(yaw),s=std::sin(yaw);
    p.fx=c*pz; p.fy=s*pz; p.fz=-px; p.ux=c*px; p.uy=s*px; p.uz=pz; return p;
}

void Weide::Puts(Game& g)
{
    if(me.on==None) return;
    const Perched s=Seat(me.on,Place(me)); Pose& p=g.fleet[Foot]; p.x=s.x; p.y=s.y; p.z=s.z; p.yaw=std::atan2(s.fy,s.fx); p.speed=p.vz=0.; g.airborne=false;
}

// From where he sees it: chosen so that the face of his friend is in the picture when it gets funny. His own hand turns it from there.
void Weide::Watch(double lookX,double lookY,double wide,double& ex,double& ey,double& ez,double& yaw,double& pitch,double& fov) const
{
    if(me.on==None) return;
    const int place=Place(me); const Frame f=Stands(me.on,1+place); double x=0.,y=0.,z=2.,tx=1.,ty=0.,tz=1.; fov=74.; (void)wide;
    switch(me.on) {
    case Reus: case Baan: {
        const bool big=me.on==Reus; const Lane& l=lanes[size_t(LaneOf(me.on,place))]; const auto& ball=l.sim.ball.at; const double k=big?1.:.27,run=l.sim.run,s=now-l.since;
        if(l.phase==Lane::Ready) {
            if(big && !place) { x=6.2; y=2.9; z=1.9; tx=-3.-2.*l.pull; ty=0.; tz=1.35; fov=66.; }       // both faces: his own in the ball, and behind it the one who pulls
            else if(big) { x=-l.pull*4.2-7.; y=1.3; z=3.1; tx=run; tz=1.9; fov=70.; }
            else { x=-3.2; y=l.y*.5+.42; z=1.78; tx=run; ty=0.; tz=.1; fov=52.; }
        } else if(l.phase==Lane::Rolls || l.phase==Lane::Falls) {
            const double stops=run-(big?7.4:2.9); x=std::min(ball.x-(big?place?8.5:6.2:2.6),stops); y=ball.y*.55+(big?0.:.1); z=(big?2.7:1.15)+(big?1.4:.45)*Ease(stops-8.*k,stops+3.*k,ball.x);      // under the crown of the last lamps
             tx=std::max(ball.x+4.*k,run+1.5*k*3.); ty=ball.y*.3; tz=big?1.4:.12; fov=big?76.:60.;
        } else if(l.phase==Lane::Shows) {
            // Within the lane, before the posts and the fence: it glides aside past what lies there, and looks at whoever sits in the ball.
            const double g=Ease(0.,big?3.2:2.4,s); if(big) { x=run-7.4+1.5*g; y=ball.y*.3*(1.-g)-2.9*g; z=3.9-1.2*g; tx=run+3.4+.35*(ball.x-run-3.4); ty=ball.y*.45; tz=1.35; fov=74.; } else { const double turn=.15+.5*g; x=run+.45-std::cos(turn)*2.4; y=std::sin(turn)*1.5; z=1.25; tx=run+.5; tz=.14; fov=54.; }
        }
        // Home beside the ball, and at first before the pins, which jump up again now.
        else { const Perched b=Seat(Reus,0); const Frame o=Stands(Reus); if(big) { const double dx=b.x-o.x,dy=b.y-o.y,cs=std::cos(o.yaw),sn=std::sin(o.yaw); tx=dx*cs+dy*sn; ty=-dx*sn+dy*cs; x=std::min(tx-6.5,run-7.4); y=ty+4.; z=3.2+2.4*std::exp(-(ty-2.6)*(ty-2.6)/5.); tz=1.2; } else { x=-3.2; y=.42; z=1.78; tx=run; tz=.1; fov=52.; } }
        break; }
    case Wip: {
        // Whoever flies is always in it, up to his hat; the board and the other one as well, until he is higher than eight metres. A little ahead in time, because the
        // lens comes after. From somewhat behind his own end: so he looks his friend in the face.
        const auto more=[](double a,double b,double soft) { return .5*(a+b+std::sqrt((a-b)*(a-b)+soft*soft)); };
        const double h=board.going?std::max(WipLow,Height(now+.17)):WipLow,low=more(-.35,h-8.4,1.2),high=more(3.6,h+2.35,.8),tall=high-low; fov=68.; const double far1=tall*.5/.379*1.05,mine=place?1.:-1.;
        x=mine*.30*far1; y=-.954*far1; z=1.5+.5*std::max(0.,low+.36*tall-1.5); tx=0.; ty=0.; tz=low+.5*tall; break; }
    case Plons: {
        const double s=Fell(); const bool falls=s>-.02 && s<FellLong-.95;
        if(place) { x=-2.6; y=.5; z=2.2; tx=PlonsFar; ty=.45; tz=1.75; fov=falls?40.:62.; if(falls) { ty=0.; tz=1.1; } }
        else if(falls) { x=PlonsFar-3.5; y=-1.5; z=2.05; tx=PlonsFar; ty=0.; tz=.95; fov=54.; }
        else { x=PlonsFar+2.7; y=1.25; z=3.15; tx=0.; ty=-.1; tz=1.3; fov=68.; }
        break; }
    case Trek: {
        // While they pull: from just behind his own shoulder, along the rope at the face of the other one. In the mud: from between the posts, near enough for what hangs on their heads.
        const bool in=rope.phase>=Rope::Mud; const double mine=place?1.:-1.; if(in) { const double wash=rope.phase==Rope::Washes?1.:Ease(3.,3.6,now-rope.since); x=mine*.15; y=-2.95-.35*wash; z=1.75+.2*wash; tx=0.; ty=.1; tz=.50+.30*wash; fov=78.; } else { x=mine*4.7+rope.at*.8; y=-2.7; z=1.95; tx=mine*.55+rope.at*.8; ty=.25; tz=.95; fov=76.; }
        break; }
    case Koe: {
        // He runs along beside them, a little ahead: both faces, the rubber in between, and behind them the sheep.
        const auto& r=cow; const double s=now-r.since,mid=.5*(r.x[0]+r.x[1])+.5*(r.slip[0]+r.slip[1]),longer=std::max(0.,r.x[0]-r.x[1]-CowLong); double at=mid,off=5.2+.9*longer; tz=.85; fov=62.;
        // On the way home they are fast, and his camera comes a fifth of a second behind whatever it follows: so it leaves that much earlier.
        if(r.phase==Cow::Falls) { const double k=Ease(0.,.8,s); at=mid+(CowRun+2.2-mid)*k; off=5.2-1.1*k; tz=.85-.15*k; } else if(r.phase==Cow::Back) { const double k=Ease(.2,Lasts(Cow::Back)-.1,s+.2); at=CowRun+2.2+(-.5-CowRun-2.2)*k; off=4.1+1.9*k; }
        x=at+2.7; y=off; z=1.65; tx=at+.35; ty=-.4; break; }
    case Zwaai: {
        // From well in front: the face of whoever swings comes at him, and behind it stands the one who pushes. As near as both just fit in, however high it goes.
        const auto& w=swing; const double s=now-w.t,power=std::clamp(w.Power(),0.,2.),reach=power>=1.98?Pi:std::acos(1.-power),along=ZwaaiArm*std::sin(std::min(reach,Pi*.5)),top=ZwaaiTop-ZwaaiArm*std::cos(reach)+1.1,x0=std::min(-2.9,-along-.5),x1=along+.8,goes=.15*Ease(.25,1.3,power);
        const double near1=std::max((x1-x0)*.5*.52/.625,(top-.1)*.5/.351)*(1.-goes*.9)+.9+.45*along; double hx=(x0+x1)*.5*(1.-goes)+goes*ZwaaiArm*std::sin(w.Angle()),hy=0.,hz=std::max(1.05,(top+.1)*.5)*(1.-goes)+goes*(ZwaaiTop-ZwaaiArm*std::cos(w.Angle()));
        x=(x0+x1)*.5+near1*.857; y=near1*.515; z=1.35+.10*near1+.5*power; fov=64.;
        if(w.away) {
            // He let go: aside of the two, him in the air and the other one running below, and then side by side at the hay. A fifth of a second ahead, because the lens comes after.
            const double end=Ends(),ahead=std::min(s+.2,end),home=1.-Ease(end-1.4,end,s),on=Ease(0.,.5,s)*home,goes1=Ease(0.,.7,s)*home; double fx=0.,fy=0.,fz=0.,part01=0.,qx=-2.35,qy=1.15,qz=0.; int part=0; Flight(ahead,fx,fy,fz,part,part01); RunsAlong(*this,ahead,qx,qy,qz);
            const double mid=.5*(fx+qx),off=std::min(13.,std::max({7.,1.3*std::abs(fx-qx)+4.5,1.7*std::min(fz,7.5)+6.}));
            x+=(mid+.95-x)*goes1; y+=(off-y)*goes1; z+=(2.3-z)*goes1; hx+=(mid-hx)*on; hy=.5*(fy+qy)*on; hz+=(std::max(1.,.45*std::min(fz,8.)+.7)-hz)*on; fov+=6.*on;
        }
        tx=hx; ty=hy; tz=hz; break; }
    default: break;
    }
    Out(f,x,y,ex,ey); ez=Ground+z; double lx=0.,ly=0.; Out(f,tx,ty,lx,ly); yaw=std::atan2(ly-ey,lx-ex)+lookX; pitch=std::atan2(Ground+tz-ez,std::hypot(lx-ex,ly-ey))+lookY;
}

// ---------------------------------------------------------------- one step
void Weide::Shift(double by)
{
    me.since+=by; left+=by; for(Kid& k:mates) { k.since+=by; k.told+=by; } for(Lane& l:lanes) { l.since+=by; l.thrown+=by; l.slipped+=by; } for(double& l:lone) l+=by;
    board.t0+=by; board.pressed+=by; board.from+=by; tub.t0+=by; tub.fell+=by; tub.next+=by; rope.since+=by; rope.nextHelp+=by; rope.told+=by; clash+=by;
    swing.t+=by; swing.rt+=by; swing.pushed+=by; swing.swept+=by; swing.wants+=by; swing.early+=swing.early>0.?by:0.; swing.over+=by;
    cow.since+=by; cow.flat+=by; cow.tapped+=by; cow.stepped+=by; cow.together+=by; cow.called[0]+=by; cow.called[1]+=by;
}

void Weide::Step(Game& g,Control& c,double dt)
{
    const double clock=g.words.on?g.words.clock:g.time;
    if(clockWas<0.) { now=clock; for(Lane& l:lanes) l.since=now; } else if(std::abs(clock-now)>.6) Shift(clock-now);
    clockWas=now=clock; number=g.words.on?g.words.me:-1; grown=g.twosome.grown; for(int i=0;i<Friends;i++) bigs[size_t(i)]=g.twosome.bigs[size_t(i)];
    if(!g.words.on) for(Kid& k:mates) k=Kid();
    for(int i=0;i<Friends;i++) if(Kid& k=mates[size_t(i)]; k.on!=None) { if(i==number || now-k.told>1.4) k=Kid(); else k.joy=std::max(0.,k.joy-dt); }
    me.joy=std::max(0.,me.joy-dt);
    for(int t=1;t<Toys;t++) { int n=me.on==t; for(const Kid& k:mates) n+=k.on==t; if(n!=1) lone[t]=-1.e9; else if(lone[t]<-1.e8) lone[t]=now; }
    if(me.on!=None) {
        // Something else took him away: the rocket, a story, a reset.
        if(g.active!=Foot || g.space.Busy() || g.rail.aboard>=0 || g.fair.Busy() || g.dinos.Busy() || g.company.Busy()) { me=Kid(); g.spel.busy=false; urgent[None]=true; left=now; }
        // Two on one place, because both pressed at the same moment: the higher number moves over.
        bool same=false; for(int i=0;i<Friends;i++) same|=i<number && mates[size_t(i)].on==me.on && Place(mates[size_t(i)])==Place(me); if(!same) clash=now; else if(now-clash>.2) { if(me.on==Baan || !Real(Who(me.on,1-Place(me)))) { me.base^=1; me.since=now; } clash=now; urgent[None]=true; }
    }
    Control his; if(me.on!=None) { his=c; c.go=c.steer=c.up=c.brake=0.; c.jump=c.boost=c.build=c.horn=false; }
    Kegel(his,dt); Wipt(his,dt); Plonst(his,dt); Trekt(his,dt); Zwaait(his,dt); Koeit(his,dt);
    for(double& s:cow.slip) s*=std::exp(-dt*7.);
    for(double& s:cow.lift) s*=std::exp(-dt*7.);
    Puts(g);
}

// ---------------------------------------------------------------- what is said
namespace meadow
{
Bag& Time(Bag& b,double t) { return b.Four(uint32_t(int64_t(std::llround(t*1000.)))); }
double Time(Unbag& b,double now) { const int32_t d=int32_t(b.Four()-uint32_t(int64_t(std::llround(now*1000.)))); return now+std::clamp(d*.001,-900.,900.); }
}

void Weide::Tells(Game& g,Spel& s)
{
    Words& w=g.words; const double clock=w.clock;
    if(me.on!=None || now-left<1.) if(urgent[None] || s.Due(Spel::Plek,clock,me.on!=None?.045:.2)) {
        urgent[None]=false; Bag b; b.Byte(uint32_t(me.on)|uint32_t(me.base&1)<<4|uint32_t(me.holds)<<5);
        if(me.on!=None) b.Byte(uint32_t(turns[me.on])).Byte(uint32_t(std::clamp((now-me.since)*4.,0.,255.))).Fix(me.a,.0005,2).Fix(me.b,.0005,2).Fix(me.c,.0005,2).Byte(uint32_t(me.taps)).Byte(uint32_t(me.joy*50.));
        s.Say(Spel::Plek,b);
    }
    if(me.on==Reus || me.on==Baan) {
        const int l=LaneOf(me.on,Place(me)); if(urgent[Reus] || s.Due(Spel::Kegel,clock,.12)) { urgent[Reus]=false; Bag b; TellsLane(b,l); s.Say(Spel::Kegel,b); }
        const Lane& a=lanes[size_t(l)]; if(a.mine && a.phase==Lane::Rolls && s.Due(Spel::Bal,clock,.036)) { Bag b; b.Byte(uint32_t(l)).Two(uint32_t(a.turn)).Fix(a.sim.ball.at.x,.002,2).Fix(a.sim.ball.at.y,.001,2).Fix(a.sim.ball.v.x,.002,2).Fix(a.sim.ball.v.y,.002,2); s.Say(Spel::Bal,b); }
    }
    if(me.on==Wip && !board.guess && (urgent[Wip] || s.Due(Spel::Wip,clock,.1))) { urgent[Wip]=false; Bag b; Time(b.Two(uint32_t(board.n)).Byte(uint32_t(board.going)|uint32_t(board.flyer)<<1),board.t0).Fix(board.v,.001,2); s.Say(Spel::Wip,b); }
    if(me.on==Plons && (urgent[Plons] || s.Due(Spel::Plons,clock,.15))) { urgent[Plons]=false; Bag b; Time(Time(b.Two(uint32_t(tub.n)).Byte(uint32_t(tub.hits)|uint32_t(tub.dunks&127)<<1),tub.t0),tub.fell).Fix(tub.py,.001,2).Fix(tub.pz,.001,2); s.Say(Spel::Plons,b); }
    if(me.on==Zwaai && (urgent[Zwaai] || s.Due(Schommel,clock,.12))) { urgent[Zwaai]=false; Bag b; TellsSwing(b); s.Say(Schommel,b); }
    if(me.on==Koe && (urgent[Koe] || s.Due(Spel::Koe,clock,.05))) { urgent[Koe]=false; Bag b; TellsCow(b); s.Say(Spel::Koe,b); }
    if(Mine(Trek) && (urgent[Trek] || s.Due(Spel::Trek,clock,.06))) { urgent[Trek]=false; Bag b; Time(b.Two(uint32_t(rope.n)).Byte(uint32_t(rope.phase)|uint32_t(rope.ends)<<4),rope.since).Fix(rope.at,.001,2).Fix(rope.v,.001,2).Byte(uint32_t(rope.drive[0]*100.)).Byte(uint32_t(rope.drive[1]*100.)).Byte(uint32_t(rope.help[0])|uint32_t(rope.help[1])<<4); s.Say(Spel::Trek,b); }
}

void Weide::Hears(Game& g,const Spel& s)
{
    Words& w=g.words; const double clock=w.clock;
    for(int who=0;who<Friends;who++) {
        if(who==w.me || !w.There(who)) { mates[size_t(who)]=Kid(); continue; }
        Kid& k=mates[size_t(who)]; const auto fresh=[&](Spel::Deel d) -> const Spel::Heard* { const auto* h=s.Last(who,d,clock,1.2); double& was=heard[size_t(who)][size_t(d)]; if(!h || h->at==was) return nullptr; was=h->at; return h; };
        if(const auto* h=fresh(Spel::Plek)) {
            Unbag b(h->bytes); const uint32_t head=b.Byte(); const Toy t=Toy(head&15u);
            if(t==None || t>=Toys) k=Kid(); else {
                const int turn=int(b.Byte()); const double age=b.Byte()*.25; Kid n; n.on=t; n.base=int(head>>4&1u); n.holds=head>>5&1u; n.a=b.Fix(.0005,2); n.b=b.Fix(.0005,2); n.c=b.Fix(.0005,2); n.taps=int(b.Byte()); n.joy=b.Byte()*.02;
                if(b.End()) {
                    // How often they changed places: whoever has seen the most of it is right. His own place stays the same with that.
                    if(const int ahead=int(int8_t(uint8_t(turn-turns[t]))); ahead>0) { if(me.on==t) me.base^=ahead&1; for(Kid& m:mates) if(m.on==t) m.base^=ahead&1; turns[t]+=ahead; }
                    n.since=k.on==t && age>60.?k.since:clock-age; n.told=clock; k=n;
                }
            }
        }
        if(const auto* h=fresh(Spel::Kegel)) { Unbag b(h->bytes); HearsLane(b); }
        if(const auto* h=fresh(Spel::Bal)) {
            Unbag b(h->bytes); const uint32_t l=b.Byte(),turn=b.Two(); const double x=b.Fix(.002,2),y=b.Fix(.001,2),vx=b.Fix(.002,2),vy=b.Fix(.002,2);
            if(b.End() && l<3u) { Lane& a=lanes[l]; if(!a.mine && a.phase==Lane::Rolls && uint16_t(a.turn)==turn) {
                // Where it is by now over there, and a little of the way towards that: it never jumps.
                const double late=std::clamp(clock-h->at,0.,.3)+.02; auto& q=a.sim.ball; a.behind=std::clamp((x+vx*late-q.at.x)/std::max(3.,vx),-.3,.4); q.at.y+=std::clamp(y+vy*late-q.at.y,-.8,.8)*.3; q.v.x+=(vx-q.v.x)*.3; q.v.y+=(vy-q.v.y)*.4; a.waits=0.; } }
        }
        if(const auto* h=fresh(Spel::Wip)) {
            Unbag b(h->bytes); const int n=int(b.Two()); const uint32_t f=b.Byte(); const double t0=meadow::Time(b,now),v=b.Fix(.001,2);
            if(b.End() && v>=0. && v<20.) { const int ahead=int(int16_t(uint16_t(n-board.n)));
                if(ahead>0 || (ahead==0 && board.guess)) {
                    const double was=board.going?Height(now):0.; const bool same=ahead==0 && board.going && board.flyer==int(f>>1&1u); board.n+=ahead; board.going=f&1u; board.flyer=int(f>>1&1u); board.t0=t0; board.v=std::clamp(v,3.,WipMost+1.); board.guess=false; board.slip=0.;
                    if(same) board.slip=std::clamp(was-Height(now),-2.,2.);
                    if(ahead>0) board.from=t0; } }
        }
        if(const auto* h=fresh(Spel::Plons)) {
            Unbag b(h->bytes); const int n=int(b.Two()); const uint32_t f=b.Byte(); const double t0=meadow::Time(b,now),fell=meadow::Time(b,now),py=b.Fix(.001,2),pz=b.Fix(.001,2);
            if(b.End()) if(const int ahead=int(int16_t(uint16_t(n-tub.n))); ahead>0) { tub.n+=ahead; tub.t0=t0; tub.hits=f&1u; tub.py=py; tub.pz=pz; tub.dunks=int(f>>1); if(fell<=now && fell>tub.fell+.3) tub.fell=fell; }
        }
        if(const auto* h=fresh(Schommel)) { Unbag b(h->bytes); HearsSwing(b,who); }
        if(const auto* h=fresh(Spel::Koe)) { Unbag b(h->bytes); HearsCow(b,who,h->at); }
        if(const auto* h=fresh(Spel::Trek); h && me.on!=Trek?true:h && Boss(Trek)==who) {
            Unbag b(h->bytes); const int n=int(b.Two()); const uint32_t f=b.Byte(); const double since=meadow::Time(b,now),at=b.Fix(.001,2),v=b.Fix(.001,2),d0=b.Byte()*.01,d1=b.Byte()*.01; const uint32_t help=b.Byte();
            if(b.End() && (f&15u)<=Rope::Washes) { rope.n=n; rope.phase=Rope::Phase(f&15u); rope.ends=int(f>>4)%3; rope.since=since; rope.v=std::clamp(v,-9.,9.); const double there=std::clamp(at+rope.v*std::clamp(clock-h->at,0.,.25),-3.,3.); rope.at+=(there-rope.at)*(std::abs(there-rope.at)>1.5?1.:.35); rope.drive[0]=d0; rope.drive[1]=d1; rope.help[0]=int(help&15u); rope.help[1]=int(help>>4); rope.told=now; }
        }
    }
}
}
