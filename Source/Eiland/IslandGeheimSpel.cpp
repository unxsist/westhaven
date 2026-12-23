// The twelve kinds of secrets, each a small play for whoever comes by (IslandGeheim.h), and the feast at night where a whole chain has been found.
// One script for all of them: a secret that is awake is an Act whose seed is its number. What is seen and heard follows from the state and the clock, so it is
// the same on every screen; at rest (no Act) each stands there as he left it.
#include "IslandSim.h"
#include "IslandRegieSpul.h"
#include "IslandGeheim.h"
#include <algorithm>
#include <cmath>

namespace island::regie::secret
{
namespace
{
using Kind=Geheim::Kind; using Spot=Geheim::Spot;
double Bump(double t) { return t<=0. || t>=1.?0.:std::sin(t*Pi); }
double Hop(double t,double each) { return std::abs(std::sin(t/each*Pi)); }
double Mix(double a,double b,double t) { return a+(b-a)*t; }
double Dice(int k,int n) { uint32_t s=uint32_t(k+1)*2654435761u+uint32_t(n)*40503u; s^=s>>15; s*=2246822519u; s^=s>>13; s*=3266489917u; s^=s>>16; return double(s>>8)/16777216.; }
double Ground(double x,double y) { return Surface(x,y); }
V At(double x,double y,double yaw,double ahead,double right) { const double c=std::cos(yaw),s=std::sin(yaw); return {x+ahead*c-right*s,y+ahead*s+right*c,0.}; }
V At(const Spot& q,double ahead,double right) { V v=At(q.x,q.y,q.yaw,ahead,right); v.z=q.z; return v; }
double Off(const Pose& p,double x,double y) { return std::hypot(p.x-x,p.y-y); }
const Spot* Of(const Regie& r,const Act& a) { const int k=int(a.seed)-1; return r.geheim && k>=0 && k<int(r.geheim->spots.size())?&r.geheim->spots[size_t(k)]:nullptr; }
int Number(const Act& a) { return int(a.seed)-1; }
struct Close { int who=-1; double d=1.e9; Body b; };
Close Nearby(const Game& g,double x,double y) { Close c; for(int k=0;k<Most;k++) { const Body b=Who(g,k); if(!b.here) continue; const double d=std::hypot(b.x-x,b.y-y); if(d<c.d) { c.d=d; c.who=k; c.b=b; } } return c; }
double To(double x,double y,const Close& c,double yaw) { return c.who>=0 && c.d<40.?std::atan2(c.b.y-y,c.b.x-x):yaw; }
constexpr uint32_t Coats[6]={0x3f8fe0u,0x46b45au,0xe8a02eu,0x9a5ad2u,0xd84a5cu,0x2fb3b0u},Caps[6]={0xe8463cu,0xffc832u,0x3aa0ffu,0x58c04cu,0xff7ab8u,0xf07828u};
// Small ones come out of something in a line, round, and stand there: where number n of them is after t seconds.
// Taps since the last look; only the owner counts.
// It is full: now it waits until he takes his hand away for a moment, but whoever keeps hammering does not have to wait longer than two seconds (v[8]: since when).
bool Ready(const Regie& r,Act& a,bool full,double pause) { const double t=r.T(a); if(!full) { a.v[8]=0.; return false; } if(a.v[8]<=0. || a.v[8]>t) a.v[8]=std::max(.01,t); return r.clock-a.beaten>pause || t-a.v[8]>2.; }
int Taps(Act& a) { const int n=a.beats-int(std::floor(a.v[9]+.5)); a.v[9]=a.beats; return n>0 && n<60?n:0; }
constexpr int Tune[13]={0,2,4,7,4,2,0,4,7,9,7,4,0};
double Since(const Regie& r,const Act* a) { return a?r.clock-a->beaten:99.; }
double Shake(double since,double wide,double fast=26.) { return since<0. || since>1.4?0.:wide*std::sin(since*fast)*std::exp(-4.5*since); }
}

Prop& Gnome(Scene& s,double x,double y,double z,double yaw,double size,uint32_t coat,uint32_t cap,double up,double nod)
{
    if(cap) { const double c=std::cos(yaw),n=std::sin(yaw),lean=.72*size*std::sin(nod); Prop& h=s.Put(Model::Cap,x+lean*c,y+lean*n,z+up+.76*size*std::cos(nod),yaw,size); h.tint=cap; h.pitch=-nod; }
    Prop& p=s.Put(Model::Gnome,x,y,z+up,yaw,size); p.tint=coat; p.pitch=-nod; return p;
}

// ================================================================ the little round door
namespace door
{
enum : int { Shut, Knocks, Opens }; constexpr double Long=13.;
int Echo(const Act& a) { return std::clamp(int(a.v[1]+.5),1,6); }
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Shut: if(const int n=Taps(a)) a.v[1]+=n; if(a.v[1]>.5 && (a.v[1]>5.5 || r.clock-a.beaten>1.3)) r.Goes(a,a.v[1]>1.5?Knocks:Opens+1); break;
    case Opens+1: a.v[1]=0.; if(t>1.4) r.Goes(a,Shut); break;            // one knock: something moves inside, that is all
    case Knocks: if(t>1.+.3*Echo(a)+1.3) r.Goes(a,Opens); break;
    case Opens: if(t>1.6) r.Goes(a,Shown); break;
    case Shown: Taps(a); a.v[1]=0.; if(t>Long) r.Goes(a,After); break;
    default: if(Taps(a)>0) r.Goes(a,Shown); break;
    }
}
Can Offer(const Game& g,const Spot& q,const Act& a) { const V d=At(q,2.7,0.); const Pose& p=g.Player(); return (a.phase==Shut || a.phase==After) && Off(p,d.x,d.y)<2.1?Can{Word::Knock,0}:Can{}; }
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Shut; const double t=a?r.T(*a):r.clock,now=r.clock; const Close c=Nearby(g,q.x,q.y); const double beat=Since(r,a);
    double open=0.; if(f==Opens) open=1.75*Spring(t/1.6); else if(f==Shown) open=1.75; else if(f==After) open=a?1.15+.6*(1.-Soft(t/2.)):1.15;
    if(f==Shown && q.like==4) open=t<.5?1.75*(1.-Soft(t/.3)):t<2.6?0.:1.75*Spring((t-2.6)/1.);          // he shuts it again before his nose, and is only joking
    { Prop& p=s.Put(Model::Boulder,q.x,q.y,q.z,q.yaw,1.); p.round=1.85; p.tall=3.2; p.roll=Shake(beat,.012); }
    const V hinge=At(q,1.72,-.62); { Prop& p=s.Put(Model::RockDoor,hinge.x,hinge.y,q.z+.02,q.yaw-open+(f==Shut?Shake(beat,.03):0.),1.); p.tint=Coats[(k+2)%6]; }
    const V step=At(q,1.2,0.); if(open>.1) s.Light(step.x,step.y,q.z+1.,q.like==3 && f==Shown?(int(now*3.)%3==0?0xff5aa0u:int(now*3.)%3==1?0x5ad0ffu:0xfff05au):0xffc46au,.9*Clamp01(open),8.);
    // Behind the door it is never quite still.
    if(f==Shut && c.d<14.) { const int n=int(now/5.5); if(a && r.Cue(*a,n&31,n*5.5-(a->since)+.05)) r.Say(Hear::Creak,step.x,step.y,q.z+.8,.5,n); }
    if(!a) { if(!found) return; }
    else {
        if(r.Beaten(*a) && f!=Shown) r.Say(Hear::Knock,hinge.x,hinge.y,q.z+1.,1.,1);
        if(f==Opens+1 && r.Cue(*a,0,.5)) r.Say(Hear::Giggle,step.x,step.y,q.z+.8,.7,1);
        if(f==Knocks) for(int n=0;n<=Echo(*a);n++) if(r.Cue(*a,n,.8+.3*n+(n==Echo(*a)?.5:0.))) r.Say(Hear::Knock,step.x,step.y,q.z+.9,.7,0);
        if(f==Opens) { if(r.Cue(*a,0,.02)) r.Say(Hear::Creak,hinge.x,hinge.y,q.z+1.,1.); if(r.Cue(*a,1,.7)) r.Say(Hear::Chime,step.x,step.y,q.z+1.,.8); }
    }
    const V seat=At(q,2.2,1.75);
    if(f==After) {
        // He sits before his door on a toadstool, and gets up when somebody comes.
        const double sz=Ground(seat.x,seat.y); { Prop& p=s.Put(Model::Toadstool,seat.x,seat.y,sz,0.,.8); p.tint=Caps[k%6]; p.round=.25; p.tall=.5; }
        const bool near=c.d<9.; const double look=near?To(seat.x,seat.y,c,q.yaw):q.yaw+.4*std::sin(now*.4+k); Gnome(s,seat.x,seat.y,sz+.42,look,.75,Coats[k%6],Caps[k%6],near && c.d>3.?.25*Hop(now,.5):0.,near?0.:.25+.06*std::sin(now*1.5));
        if(!near && c.d<30.) { const double u=std::fmod(now*.5+k,1.); Prop& p=s.Put(Model::Smoke,seat.x+.2*std::sin(now),seat.y,sz+1.2+u*.9,now,.22*Bump(u)); p.tint=0xffffffu; }
        return;
    }
    if(f!=Shown || !a) return;
    const auto line=[&](int n,double gap,double turns,double wide,double& x,double& y,double& yaw) {
        // Out of the door, round before it, and in again.
        const double u=(t-.6-gap*n)/(Long-1.4-gap*8.); if(u<=0. || u>=1.) return false;
        const V m=At(q,1.4+wide,0.); const auto at=[&](double e) { const double b=q.yaw+Pi+2.*Pi*turns*e; return V{m.x+wide*std::cos(b),m.y+wide*std::sin(b),0.}; };
        const V p=at(u),p2=at(u+.004); x=p.x; y=p.y; yaw=std::atan2(p2.y-p.y,p2.x-p.x); return true;
    };
    double x,y,yaw;
    switch(q.like%6) {
    case 0: {       // the gnome comes out, stretches, bows so deeply that he falls over, and shows how he dances
        const V p=At(q,1.4+1.9*Soft((t-.4)/1.5),0.); const double z=Mix(q.z,Ground(p.x,p.y),Soft(t)),bow=1.1*Bump((t-2.4)/1.6),roll=t>4.2 && t<5.4?2.*Pi*Soft((t-4.2)/1.2):0.,spin=t>6.?(t-6.)*5.*Soft((t-6.)/1.):0.;
        Prop& m=Gnome(s,p.x,p.y,z,To(p.x,p.y,c,q.yaw)+(t>6. && t<11.?spin:0.),.85,Coats[k%6],Caps[k%6],t>6.?.45*Hop(t,.42):0.,t>4.2 && t<5.4?roll:bow); m.squash=1.+.12*Bump((t-1.8)/.7);
        if(r.Cue(*a,1,4.8)) r.Say(Hear::Thud,p.x,p.y,z,.5);
        if(r.Cue(*a,2,5.2)) r.Say(Hear::Giggle,p.x,p.y,z+1.,1.,1);
        if(t>6.) s.hums.push_back({Loop::Musicbox,{p.x,p.y,z+1.},.6,1.15});
        if(r.Cue(*a,3,2.5)) r.Say(Hear::Babble,p.x,p.y,z+1.,.8,k);
        break; }
    case 1:         // hedgehogs, one behind the other, on an outing
        for(int n=0;n<8;n++) if(line(n,.55,1.,2.7,x,y,yaw)) { Prop& p=s.Put(Model::Hedgehog,x,y,Ground(x,y)+.10*Hop(t+n*.13,.26),yaw,n==0?1.3:.55+.09*n); p.roll=.12*std::sin(t*12.+n); }
        for(int n=0;n<8;n++) if(r.Cue(*a,1+n,.7+.55*n)) r.Say(Hear::Peep,step.x,step.y,q.z+.4,.6,n);
        break;
    case 2: {       // two terrible eyes and a growl; and then it is the mouse
        const V in=At(q,.95,0.); const double big=1.8*Soft(t/.8)*(1.-Soft((t-4.6)/.3)); if(big>.05) { Prop& p=s.Put(Model::Eyes,in.x,in.y,q.z+1.05+.05*std::sin(t*3.),q.yaw,big); p.glow=1.; p.tint=0xffd23cu; p.squash=1.-.9*Bump((t-2.4)/.3); }
        if(r.Cue(*a,1,.5)) r.Say(Hear::Rumble,in.x,in.y,q.z+1.,1.);
        if(r.Cue(*a,2,2.8)) r.Say(Hear::Snore,in.x,in.y,q.z+1.,1.6);
        const V p=At(q,1.3+2.2*Soft((t-5.)/2.2),.0); if(t>4.9) { Prop& m=s.Put(Model::Mouse,p.x,p.y,Mix(q.z,Ground(p.x,p.y),Soft(t-5.))+.18*Hop(t,.3)*(t<7.5 || t>10.),To(p.x,p.y,c,q.yaw),.8); m.squash=1.+.15*std::sin(t*9.)*std::exp(-(t-5.)); }
        if(r.Cue(*a,3,5.)) r.Say(Hear::Peep,p.x,p.y,q.z+.4,1.,4);
        if(r.Cue(*a,4,7.6)) r.Say(Hear::Peep,p.x,p.y,q.z+.4,1.2,2);
        if(r.Cue(*a,5,8.2)) r.Say(Hear::Giggle,p.x,p.y,q.z+.6,.8,2);
        break; }
    case 3: {       // it is a party in there, and it comes out
        s.hums.push_back({Loop::Musicbox,{step.x,step.y,q.z+1.},1.,1.35}); s.hums.push_back({Loop::Murmur,{step.x,step.y,q.z+1.},.35,1.4});
        for(int n=0;n<5;n++) { const double u=Soft((t-.5-.35*n)/1.2)*(1.-Soft((t-Long+1.6-.2*n)/1.)); if(u<=0.) continue; const double b=-1.1+.55*n; const V p=At(q,Mix(1.2,3.6+.5*(n%2),u),u*3.1*std::sin(b)); Gnome(s,p.x,p.y,Mix(q.z,Ground(p.x,p.y),u),q.yaw+t*(n%2?4.:-4.)*(int(t/1.7)%2?1.:.2),.7+.05*n,Coats[n],Caps[(n+k)%6],.4*Hop(t+.21*n,.43),.2*std::sin(t*7.+n)); }
        for(int n=0;n<4;n++) if(r.Cue(*a,2+n,1.4+2.4*n)) r.Say(Hear::Confetti,step.x,step.y,q.z+1.6,.7);
        break; }
    case 4: {       // the joker
        const V p=At(q,1.35+.6*Soft((t-3.2)/.6),0.); if(t>2.5) { Gnome(s,p.x,p.y,q.z,q.yaw+.2*std::sin(t*9.),.85,Coats[k%6],Caps[k%6],.35*Hop(t,.33),.35*std::abs(std::sin(t*8.))); }
        if(r.Cue(*a,1,.3)) r.Say(Hear::Bang,step.x,step.y,q.z+1.,.3);
        if(r.Cue(*a,2,1.3)) r.Say(Hear::Giggle,step.x,step.y,q.z+1.,.7,2);
        if(r.Cue(*a,3,2.6)) r.Say(Hear::Confetti,step.x,step.y,q.z+1.4,1.);
        for(int n=0;n<4;n++) if(r.Cue(*a,4+n,3.2+2.1*n)) r.Say(Hear::Giggle,p.x,p.y,q.z+1.,.9,1+n%2);
        break; }
    default: {      // whoever blew up all those balloons would like his room back
        for(int n=0;n<22;n++) { const double u=t-.35*n; if(u<=0.) continue; const double out=Soft(u/1.3); const V p=At(q,Mix(1.2,2.6+2.*Dice(k,n),out),(Dice(k,n+40)-.5)*4.*out+.5*std::sin(u*1.3+n)); Prop& b=s.Put(Model::Balloon,p.x,p.y,q.z+.5+(u>1.?(u-1.)*(1.4+.8*Dice(k,n+80)):0.),u,.8); b.tint=Caps[n%6]; if(u<1.) b.squash=.6+.4*Spring(u); }
        for(int n=0;n<10;n++) if(r.Cue(*a,1+n,.35+.7*n)) r.Say(Hear::Pop,step.x,step.y,q.z+1.,.6,n);
        const V p=At(q,2.4,0.); if(t>8.4) Gnome(s,p.x,p.y,Ground(p.x,p.y),To(p.x,p.y,c,q.yaw),.85,Coats[k%6],Caps[k%6],.3*Hop(t,.5),t>10.?1.*Bump((t-10.)/1.6):0.); if(r.Cue(*a,12,8.8)) r.Say(Hear::Giggle,p.x,p.y,q.z+1.,.9,1);
        break; }
    }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { if(a.phase!=Shut && a.phase!=After) return false; const V d=At(q,2.9,0.); to={d.x,d.y,1.2}; return true; }
}

// ================================================================ the lamp
namespace lamp
{
enum : int { Lies }; constexpr double Long=15.,High=.62;
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    if(a.phase==Lies) { a.v[1]+=Taps(a); if(Ready(r,a,a.v[1]>2.5,.5)) r.Goes(a,Shown); else if(a.v[1]>.5 && r.clock-a.beaten>30.) a.v[1]=0.; }
    else if(a.phase==Shown) { Taps(a); a.v[1]=0.; if(t>Long) r.Goes(a,After); }
    else if(Taps(a)>0) r.Goes(a,Shown);
}
Can Offer(const Game& g,const Spot& q,const Act& a) { return a.phase!=Shown && Off(g.Player(),q.x,q.y)<2.1?Can{Word::Rub,0}:Can{}; }
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Lies; const double t=a?r.T(*a):r.clock,now=r.clock,beat=Since(r,a); const Close c=Nearby(g,q.x,q.y); const double n=a?a->v[1]:0.;
    { Prop& p=s.Put(Model::Stump,q.x,q.y,q.z,q.yaw,1.); p.round=.55; p.tall=High; }
    const double top=q.z+High; Prop& l=s.Put(Model::OilLamp,q.x,q.y,top+(beat<.6?.12*Bump(beat/.35):0.)+(f==Shown?.03*std::sin(t*31.):0.),q.yaw+Shake(beat,.5),1.15); l.roll=Shake(beat,.35,31.); l.squash=1.+Shake(beat,.2,20.); l.glow=f==After?.55+.12*std::sin(now*2.):f==Shown?.9:.12+.3*n/3.+.2*(std::sin(now*2.3+k)>.93);
    if(f!=Lies || n>1.5) s.Light(q.x,q.y,top+.6,0xffcf6au,f==Lies?.4:.8,7.);
    if(!a) return;
    if(r.Beaten(*a)) { r.Say(Hear::Rub,q.x,q.y,top+.3,1.,int(n)); if(f==Lies) r.Say(Hear::Fizz,q.x,q.y,top+.5,.5+.3*n); }
    if(f==Lies) { for(int i=0;i<std::min(4,int(n+.5))*2;i++) { const double u=std::fmod(now*.7+i*.31,1.); s.Put(Model::Smoke,q.x+.12*std::sin(now*2.+i),q.y,top+.35+u*(.5+.3*std::min(n,4.)),now+i,.3*Bump(u)*std::min(n,4.)/2.).tint=0x9fc8ffu; } return; }
    if(f!=Shown) return;
    const double out=Spring(t/1.6)*(1.-Soft((t-Long+1.8)/1.5)); const int joke=q.like%5; const double face=To(q.x,q.y,c,q.yaw); double size=1.15*out,up=.35,bow=.5*Bump((t-2.2)/1.4),spin=0.,wide=1.,sq=1.+.05*std::sin(t*4.);
    if(t>Long-1.8) spin=(t-Long+1.8)*(t-Long+1.8)*9.;
    if(joke==1) { const double w=Clamp01((t-4.6)/1.4); sq+=.35*w*(t<6.); wide+=.35*w*(t<6.); if(t>6.) sq-=.45*std::exp(-5.*(t-6.)); }                       // he has to sneeze
    if(joke==4) size*=t>4.4 && t<9.?Mix(1.,.24,Spring((t-4.4)/.7)):t>=9.?Mix(.24,1.,Spring((t-9.)/.9)):1.;                                               // he makes himself as small as a mouse
    if(size>.02) { Prop& p=s.Put(Model::Genie,q.x,q.y,top+up+.1*std::sin(t*2.),face+spin+.12*std::sin(t*1.4),size); p.pitch=-bow; p.squash=sq; p.wide=wide; p.glow=.35; p.tint=Coats[(k+3)%6]; }
    if(r.Cue(*a,0,.02)) { r.Say(Hear::Magic,q.x,q.y,top+1.2,1.4); r.Say(Hear::Whoosh,q.x,q.y,top+1.,1.2); }
    if(r.Cue(*a,1,2.2)) r.Say(Hear::Babble,q.x,q.y,top+2.6,1.4,k);
    if(r.Cue(*a,2,Long-1.7)) { r.Say(Hear::Goodbye,q.x,q.y,top+2.,1.); r.Say(Hear::Whoosh,q.x,q.y,top+1.,1.); }
    if(r.Cue(*a,3,Long-.3)) r.Say(Hear::Pop,q.x,q.y,top+.3,1.);
    const auto rain=[&](Model m,int many,double from,double size1,uint32_t tint,bool gay,double spin1) {
        for(int i=0;i<many;i++) { const double go=from+.16*i,u=t-go; if(u<0. || u>6.) continue; const double b=i*2.399,d=1.7+.32*std::sqrt(double(i))*1.6,x=q.x+d*std::cos(b),y=q.y+d*std::sin(b),z0=Ground(x,y),fall=7.*std::max(0.,1.-u*u/1.2); Prop& p=s.Put(m,x,y,z0+.05+fall,b+u*spin1*(fall>0.),size1*(1.-Soft((u-4.6)/1.2))); p.squash=fall>0.?1.15:1.-.35*std::exp(-7.*(u-1.095))*std::cos(16.*(u-1.095)); p.tint=gay?Caps[i%6]:tint; if(i%4==0 && r.Cue(*a,5+i/4,go+1.1)) r.Say(m==Model::Star?Hear::Twinkle:Hear::Thud,x,y,z0,.5,i/4); }
    };
    if(t>3.6 && t<4.4 && joke!=1) { const double b=face+1.1; s.Put(Model::Spark,q.x+1.3*std::cos(b),q.y+1.3*std::sin(b),top+2.4,t*9.,1.6*Bump((t-3.6)/.8)).tint=0xffe27au; }
    if(joke==0) rain(Model::Pancake,26,4.4,.55,0xffffffu,false,5.);
    else if(joke==1) { if(r.Cue(*a,5,6.)) { r.Say(Hear::Blow,q.x+std::cos(face),q.y+std::sin(face),top+2.4,.5); r.Say(Hear::Bang,q.x,q.y,top+2.,.35); } if(r.Cue(*a,6,4.7)) r.Say(Hear::Creak,q.x,q.y,top+2.4,1.); if(r.Cue(*a,7,7.4)) r.Say(Hear::Giggle,q.x,q.y,top+2.4,1.2,2);
        for(int i=0;i<18;i++) { const double u=(t-6.)-.02*i; if(u<=0. || u>2.6) continue; const double d=7.*(1.-std::exp(-1.6*u))*(.5+.5*Dice(k,i)),b=face+(Dice(k,i+30)-.5)*.9; Prop& p=s.Put(Model::Smoke,q.x+d*std::cos(b),q.y+d*std::sin(b),top+2.4-.3*u+Dice(k,i+60)*.8*u,i,.8*Soft(u/.3)*(1.-Soft((u-1.4)/1.2))); p.tint=0xe8f4ffu; } }
    else if(joke==2) rain(Model::Star,30,4.4,.45,0xffc83cu,false,7.);
    else if(joke==3) for(int i=0;i<14;i++) { const double u=t-4.4-.22*i; if(u<=0.) continue; const double b=i*2.399,d=1.6+.18*i; Prop& p=s.Put(Model::Lantern,q.x+d*std::cos(b+.1*u),q.y+d*std::sin(b+.1*u),top+.2+2.6*Soft(u/3.)+.9*std::max(0.,u-3.)+.2*std::sin(u*1.7+i),u,.55*Spring(u/.8)); p.glow=.9; p.tint=Caps[i%6]; if(i%2==0 && r.Cue(*a,5+i/2,4.4+.22*i)) r.Say(Hear::Tone,p.x,p.y,p.z,.6,i/2); }
    else { if(r.Cue(*a,5,4.4)) r.Say(Hear::Pop,q.x,q.y,top+1.,.6,5); if(r.Cue(*a,6,5.4)) r.Say(Hear::Peep,q.x,q.y,top+.6,1.,4); if(r.Cue(*a,7,7.)) r.Say(Hear::Peep,q.x,q.y,top+.6,1.,2); if(r.Cue(*a,8,9.)) { r.Say(Hear::Pop,q.x,q.y,top+1.4,1.5); r.Say(Hear::Giggle,q.x,q.y,top+2.4,1.2,0); } }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { to={q.x,q.y,1.5}; return a.phase!=Shown; }
}

// ================================================================ five stones that sing
namespace stones
{
enum : int { Sings }; constexpr double Long=11.; constexpr int Notes[5]={0,2,4,7,9};
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    if(a.phase==Sings) { if(Taps(a)>0 && a.struck==int(a.v[0]+.5)) { a.v[0]=std::floor(a.v[0]+1.5); a.v[1]=0.; } if(Ready(r,a,a.v[0]>4.5,.9)) r.Goes(a,Shown); }
    else if(a.phase==Shown) { Taps(a); a.v[0]=0.; if(t>Long) r.Goes(a,After); }
    else Taps(a);
}
int Which(const Game& g,const Spot& q) { const Pose& p=g.Player(); int k=-1; double least=1.9; for(size_t n=0;n<q.way.size();n++) if(const double d=Off(p,q.way[n].x,q.way[n].y);d<least) { least=d; k=int(n); } return k; }
Can Offer(const Game& g,const Spot& q,const Act& a) { const int k=a.phase==Shown?-1:Which(g,q); return k>=0?Can{Word::Sing,k}:Can{}; }
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Sings; const double t=a?r.T(*a):r.clock,now=r.clock; const Close c=Nearby(g,q.x,q.y); const int lead=a && f==Sings?int(a->v[0]+.5):-1; const double beat=Since(r,a);
    const bool hit=a && r.Beaten(*a);
    for(size_t n=0;n<q.way.size();n++) {
        const V& w=q.way[n]; const int note=Notes[n%5]; bool sings=false; double hop=0.,sq=1.,glow=f==After?.25:.05,yaw=To(w.x,w.y,Close{c.who,c.d+(f==Sings?0.:20.),c.b},q.yaw);
        if(a && a->struck==int(n) && beat<.9) { sings=true; hop=.5*Bump(beat/.45); sq=1.+Shake(beat,.25,15.); glow=1.; }
        if(f==Sings && int(n)==lead) { const double u=std::fmod(now,1.1); sings|=u<.45; hop+=.22*Bump(u/.4); glow=std::max(glow,.55+.45*Bump(u/.7)); }
        if(f==Sings && int(n)<lead) { glow=std::max(glow,.45); sq+=.03*std::sin(now*3.+double(n)); }
        if(f==Shown) for(int m=0;m<26;m++) { const double at=.4+m*.38; if(Tune[m%13]%5==int(n)%5 || Notes[n%5]==Tune[m%13]) if(t>=at && t<at+.36 && Notes[n%5]==Tune[m%13]) { sings=true; hop=.7*Bump((t-at)/.36); glow=1.; } }
        if(f==Shown) { yaw+=.3*std::sin(t*5.+double(n)); hop=std::max(hop,.18*Hop(t+.1*double(n),.38)); glow=std::max(glow,.5); }
        // Whoever walks past them later is sung at, by each stone in turn.
        if(f==After && c.d<14.) { double d=1.e9; for(int i=0;i<Most;i++) if(const Body b=Who(g,i);b.here) d=std::min(d,std::hypot(b.x-w.x,b.y-w.y)); if(d<1.7) { sings=true; glow=.9; hop=std::max(hop,.12*Hop(now,.3)); } }
        const double z=Ground(w.x,w.y); Prop& p=s.Put(sings?Model::StoneSings:Model::Stone,w.x,w.y,z+hop,yaw,1.15-.1*double(n)); p.squash=sq; p.glow=glow; p.tint=Caps[n%6]; p.round=.5; p.tall=1.;
        if(glow>.5) s.Light(w.x,w.y,z+1.3,Caps[n%6],.5*glow,5.);
        if(a && hit && a->struck==int(n)) { r.Say(Hear::Tone,w.x,w.y,z+1.2,1.,note); if(f==Sings && int(n)!=lead && int(n)!=lead-1) { r.Say(Hear::Croak,w.x,w.y,z+1.,.7,int(n)); } }
        if(a && f==Shown) for(int m=0;m<26;m++) if(Notes[n%5]==Tune[m%13] && r.Cue(*a,m,.4+m*.38)) r.Say(Hear::Tone,w.x,w.y,z+1.3,1.,Tune[m%13]);
    }
    if(a && f==Sings && lead>=0 && lead<int(q.way.size()) && c.d<30.) { const V& w=q.way[size_t(lead)]; const int m=int(std::floor(t/2.2)); if(m<31 && r.Cue(*a,m,m*2.2)) r.Say(Hear::Tone,w.x,w.y,Ground(w.x,w.y)+1.2,.6,Notes[lead%5]); }
    if(f==Shown || f==After) for(int n=0;n<9;n++) { const double b=n*2.*Pi/9.+.3,x=q.x+1.5*std::cos(b),y=q.y+1.5*std::sin(b),u=f==After?1.:Spring((t-1.-.5*n)/.7); if(u<=0.) continue; Prop& p=s.Put(Model::Toadstool,x,y,Ground(x,y),b,u*(.35+.1*(n%3))); p.tint=Caps[(n+k)%6]; p.glow=f==After?.25:.6; }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { if(a.phase!=Sings || q.way.empty()) return false; const V& w=q.way[size_t(std::clamp(int(a.v[0]+.5),0,int(q.way.size())-1))]; to={w.x,w.y,1.3}; return true; }
}

// ================================================================ the telephone box
namespace phone
{
enum : int { Rings, Talk }; constexpr double Long=11.;       // 2 is secret::Trip
int Other(const Regie& r,int k)
{
    // The next box that he knows; none: nobody is there.
    const auto& all=r.geheim->spots; const int n=int(all.size()); for(int i=1;i<n;i++) { const int j=(k+i)%n; if(all[size_t(j)].kind==Kind::Phone && all[size_t(j)].here && r.geheim->Found(j)) return j; } return -1;
}
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Rings: if(Taps(a)>0) r.Goes(a,Talk); break;
    case Talk: Taps(a); if(t>4.6) r.Goes(a,Shown); break;
    case Shown: Taps(a); if(t>Long) r.Goes(a,After); break;
    case Trip: Taps(a); if(t>3.4) r.Goes(a,After); break;
    default: if(Taps(a)>0) r.Goes(a,a.struck==1?Trip:Talk); break;
    }
}
Can Offer(const Game& g,const Regie& r,const Spot& q,const Act& a)
{
    const V d=At(q,.9,0.); if(Off(g.Player(),d.x,d.y)>1.9) return {};
    if(a.phase==Rings) return {Word::Answer,0};
    return a.phase==After?Other(r,Number(a))>=0?Can{Word::Phone,1}:Can{Word::Answer,0}:Can{};
}
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Rings; const double t=a?r.T(*a):r.clock,now=r.clock; const Close c=Nearby(g,q.x,q.y); constexpr double Top=2.42;
    const double beat=std::fmod(now,3.2); const bool rings=f==Rings && c.d<45. && beat<1.8; const double jig=rings?std::sin(now*38.)*.03*(std::fmod(beat,.9)<.7):0.;
    { Prop& p=s.Put(Model::Phone,q.x,q.y,q.z+(rings?.06*Hop(now,.11):0.),q.yaw+jig,1.); p.roll=jig*1.4; p.squash=1.+(rings?.03*std::sin(now*30.):0.)+(f==Trip?.12*std::sin(t*22.)*Bump(t/3.4):0.); p.glow=rings?.9:f==Trip?1.:.45; p.round=.48; p.tall=2.3; }
    s.Light(q.x,q.y,q.z+2.,f==Trip?0x9fe0ffu:0xfff0c0u,rings || f==Trip?1.:.45,8.);
    const V hook=At(q,.28,-.22); bool held=false;
    if(a && f==Talk && a->beater>=0) if(const Body b=Who(g,a->beater);b.here && std::hypot(b.x-q.x,b.y-q.y)<4.) { held=true; const V h=At(b.x,b.y,b.yaw,.08,.24); Prop& p=s.Put(Model::Receiver,h.x,h.y,b.z+1.18+.02*std::sin(t*9.),b.yaw,1.15); p.roll=.25+.05*std::sin(t*11.); }
    if(!held) { Prop& p=s.Put(Model::Receiver,hook.x,hook.y,q.z+1.25+(rings?.16*Hop(now,.13):0.),q.yaw,1.); p.roll=rings?.5*std::sin(now*33.):0.; }
    if(!a) { if(!found) return; }
    else {
        if(f==Rings) { const int m=int(std::floor(t/1.6)); if(m<31 && m%2==0 && r.Cue(*a,m,m*1.6)) r.Say(Hear::Ring,q.x,q.y,q.z+1.6,1.,m); }
        if(f==Talk) { if(r.Cue(*a,0,.05)) r.Say(Hear::Click,hook.x,hook.y,q.z+1.3); for(int n=0;n<4;n++) if(r.Cue(*a,1+n,.5+1.*n)) r.Say(Hear::Babble,hook.x,hook.y,q.z+1.4,.7,k+n); if(r.Cue(*a,6,4.2)) r.Say(Hear::Giggle,q.x,q.y,q.z+Top+.4,.8,2); }
        if(f==Trip) { if(r.Cue(*a,0,.05)) r.Say(Hear::Magic,q.x,q.y,q.z+1.2,1.); if(r.Cue(*a,1,1.3)) r.Say(Hear::Whoosh,q.x,q.y,q.z+1.2,1.4); for(int n=0;n<10;n++) { const double b=t*7.+n*.628; s.Put(Model::Star,q.x+1.*std::cos(b),q.y+1.*std::sin(b),q.z+.2+.25*n,b,.35*Bump(t/3.)).tint=Caps[n%6]; } }
    }
    // Who had rung up? He sat on top of it all the time.
    static constexpr Model Who1[7]={Model::Frog,Model::Mouse,Model::Owl,Model::Hedgehog,Model::Crab,Model::Duckling,Model::Gnome}; const int w=q.like%7;
    const double up=f==Shown?Spring(t/.8):f==After || f==Trip?1.:f==Talk && t>3.4?.35*Soft((t-3.4)/.5):0.; if(up<=0.) return;
    const double z=q.z+Top-.8*(1.-up),yaw=To(q.x,q.y,c,q.yaw)+.15*std::sin(now*1.3),jump=f==Shown?.45*Hop(t,.5)*(t>1.5 && t<8.):c.d<12. && f==After?.08*Hop(now,.6):0.;
    if(w==6) Gnome(s,q.x,q.y,z,yaw,.7,Coats[k%6],Caps[k%6],jump); else { Prop& p=s.Put(Who1[w],q.x,q.y,z+jump,yaw,w==1 || w==3?1.1:w==5?.9:1.3); p.squash=.4+.6*up+.05*std::sin(now*5.); if(w==2) { s.Put(Model::OwlHead,q.x,q.y,z+jump+.52*1.3,yaw+.6*std::sin(now*.9),1.3); } }
    { const V h=At(q.x,q.y,yaw,.1,.34); Prop& p=s.Put(Model::Receiver,h.x,h.y,z+jump+.42,yaw,1.); p.roll=.3; }
    if(a && f==Shown) { if(r.Cue(*a,0,.05)) { r.Say(Hear::Pop,q.x,q.y,q.z+Top,1.); r.Say(Hear::Giggle,q.x,q.y,q.z+Top+.4,1.,1); } static constexpr Hear Voice[7]={Hear::Croak,Hear::Peep,Hear::Hoot,Hear::Peep,Hear::Click,Hear::Quack,Hear::Babble}; for(int n=0;n<6;n++) if(r.Cue(*a,1+n,1.6+1.3*n)) r.Say(Voice[w],q.x,q.y,q.z+Top+.4,.8,n); if(r.Cue(*a,8,9.6)) r.Say(Hear::Click,q.x,q.y,q.z+Top,1.); }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { const V d=At(q,1.3,0.); to={d.x,d.y,.9}; return a.phase==Rings; }
}

// ================================================================ the lion that wants to look at his friend
namespace statue
{
enum : int { Turns }; constexpr double Long=12.; int Need(const Spot& q) { return 3+q.like%3; }
double Way(const Spot& q) { return q.way.empty()?q.yaw:std::atan2(q.way[0].y-q.y,q.way[0].x-q.x); }
void Run(Game&,Regie& r,Act& a,const Spot& q,double)
{
    const double t=r.T(a);
    if(a.phase==Turns) { if(a.v[0]<Need(q)-.5) a.v[0]=std::min(double(Need(q)),std::floor(a.v[0]+.5)+Taps(a)); else Taps(a); if(Ready(r,a,a.v[0]>Need(q)-.5,.9)) r.Goes(a,Shown); }
    else if(a.phase==Shown) { Taps(a); if(t>Long) r.Goes(a,After); }
    else Taps(a);
}
Can Offer(const Game& g,const Spot& q,const Act& a) { return a.phase==Turns && a.v[0]>Need(q)-.5?Can{}:a.phase!=Shown && Off(g.Player(),q.x,q.y)<2.7?Can{a.phase==After?Word::Stroke:Word::Turn,0}:Can{}; }
void Show(const Game&,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Turns; const double t=a?r.T(*a):r.clock,now=r.clock,beat=Since(r,a),way=Way(q); if(q.way.empty()) return;
    const bool glad=f!=Turns; const double turned=f==Turns?(a?a->v[0]-(beat<.8 && a->v[0]>.5?1.-Soft(beat/.7):0.):0.):Need(q); const double yaw=way-(Need(q)-turned)*Pi*.25;
    const V& o=q.way[0]; const double hop=f==Shown && t>1.2?.3*Hop(t,.55):0.;
    for(int n=0;n<2;n++) {
        const double x=n?o.x:q.x,y=n?o.y:q.y,z=n?o.z:q.z,head=n?way+Pi:yaw; { Prop& p=s.Put(Model::Plinth,x,y,z,head,1.); p.round=.95; p.tall=.5; p.tint=n?0xc8d4e6u:0xe6d8c0u; }
        Prop& p=s.Put(glad?Model::LionGlad:Model::Lion,x,y,z+.5+(n?std::max(0.,hop-.02):hop),head+(glad && f==Shown?.12*std::sin(t*6.+n):0.),1.); p.roll=f==Turns && n==0?Shake(beat,.02,40.):0.; p.squash=1.+(f==After && beat<1.6?.05*std::sin(beat*30.):0.)+(f==Shown?.06*std::sin(t*11.4+n):0.)+.008*std::sin(now*1.3+n*2.); p.glow=f==Shown?.35:0.; p.round=.75; p.tall=1.8;
        if(!glad && n==1) { const double u=std::fmod(now*.4,1.); const V e=At(x,y,head,.62,.16); s.Put(Model::Jet,e.x,e.y,z+1.9-1.3*u*u,0.,.16*(u<.9)).tint=0x7ac8ffu; }             // he misses him
    }
    if(!a) return;
    if(r.Beaten(*a)) { r.Say(f==After?Hear::Snore:Hear::Rumble,q.x,q.y,q.z+.6,f==After?1.2:.7,int(a->v[0])); if(f==After) r.Say(Hear::Giggle,o.x,o.y,o.z+1.6,.7,1); }
    if(f!=Shown) { if(f==After) for(int n=0;n<7;n++) { const double u=(n+.5)/7.,x=Mix(q.x,o.x,u),y=Mix(q.y,o.y,u); s.Put(Model::Bloom,x+.4*std::sin(n*5.),y+.4*std::cos(n*4.),Ground(x,y),n,.9).tint=Caps[(n+k)%6]; } return; }
    if(r.Cue(*a,0,.05)) { r.Say(Hear::Magic,Mix(q.x,o.x,.5),Mix(q.y,o.y,.5),q.z+1.8,1.3); r.Say(Hear::Chime,q.x,q.y,q.z+2.,1.); }
    if(r.Cue(*a,1,1.2)) r.Say(Hear::Snore,q.x,q.y,q.z+2.,1.8);
    if(r.Cue(*a,2,2.2)) r.Say(Hear::Snore,o.x,o.y,o.z+2.,1.8,1);
    for(int n=0;n<4;n++) if(r.Cue(*a,3+n,3.4+1.9*n)) r.Say(Hear::Goodbye,Mix(q.x,o.x,.5),Mix(q.y,o.y,.5),q.z+2.2,.7);
    for(int n=0;n<7;n++) { const double u=(n+.5)/7.,x=Mix(q.x,o.x,u),y=Mix(q.y,o.y,u),e=Spring((t-1.6-.3*n)/.7); if(e<=0.) continue; s.Put(Model::Bloom,x+.4*std::sin(n*5.),y+.4*std::cos(n*4.),Ground(x,y),n,.9*e).tint=Caps[(n+k)%6]; }
    s.Light(Mix(q.x,o.x,.5),Mix(q.y,o.y,.5),q.z+2.,0xffd0a0u,1.*Bump(t/Long),12.);
}
bool Wants(const Spot& q,const Act& a,Goal& to) { to={q.x,q.y,2.2}; return a.phase==Turns; }
}

// ================================================================ footprints that go somewhere
namespace tracks
{
enum : int { Lead, Shrub, Boo }; constexpr double Long=9.;
void Run(Game& g,Regie& r,Act& a,const Spot& q,double dt)
{
    const double t=r.T(a); if(q.way.size()<4) return;
    const V& end=q.way.back(); const int last=int(q.way.size())-1;
    switch(a.phase) {
    case Lead:
        for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here) for(int n=int(a.v[0]+.5);n<=std::min(last,int(a.v[0]+.5)+7);n++) if(std::hypot(b.x-q.way[size_t(n)].x,b.y-q.way[size_t(n)].y)<3.2) a.v[0]=n;
        { const V& w=q.way[size_t(std::clamp(int(a.v[0]+.5),0,last))]; a.x=w.x; a.y=w.y; }
        if(a.v[0]>last-1.5) r.Goes(a,Shrub);
        break;
    case Shrub: if(t>2.4) r.Goes(a,Boo); break;
    case Boo: if(Taps(a)>0 && t>2.4) r.Goes(a,Shown); else if(t>40.) r.Goes(a,Shown); a.v[1]=end.x-q.x; a.v[2]=end.y-q.y; break;
    case Shown: Taps(a); if(t>Long) r.Goes(a,After); break;
    default: {
        // A while he waddles along behind whoever found him; then he goes home.
        Taps(a); double x=q.x+a.v[1],y=q.y+a.v[2]; const Close c=Nearby(g,x,y); const bool along=t<150. && c.who>=0 && c.d<34. && !c.b.rides && !c.b.swims && !c.b.flies; const double tx=along?c.b.x-1.9*std::cos(c.b.yaw):end.x,ty=along?c.b.y-1.9*std::sin(c.b.yaw):end.y,d=std::hypot(tx-x,ty-y);
        if(d>.7) { const double v=std::min(along?5.2:3.,d*1.4)*dt; const double nx=x+(tx-x)/d*v,ny=y+(ty-y)/d*v; if(Dry(nx,ny)) { a.v[3]=std::atan2(ty-y,tx-x); x=nx; y=ny; } } else if(along) a.v[3]=std::atan2(c.b.y-y,c.b.x-x);
        a.v[4]=d>.7?1.:0.; a.v[1]=x-q.x; a.v[2]=y-q.y; a.x=x; a.y=y; break; }
    }
}
Can Offer(const Game& g,const Spot& q,const Regie& r,const Act& a) { if(q.way.empty()) return {}; const V& e=q.way.back(); return a.phase==Boo && r.T(a)>2.4 && Off(g.Player(),e.x,e.y)<5.?Can{Word::Hello,0}:Can{}; }
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    if(q.way.size()<4) return;
    const int f=a?a->phase:found?After:Lead; const double t=a?r.T(*a):r.clock,now=r.clock; const V& end=q.way.back(); const int last=int(q.way.size())-1; const double came=a?a->v[0]:0.; const uint32_t fur=Coats[(k+3)%6];
    // As if somebody walks before him whom he cannot see: every step comes when he is near enough.
    if(f!=After) for(int n=0;n<last;n++) {
        if(double(n)>came+4.5) break;
        const V &w=q.way[size_t(n)],&u=q.way[size_t(n+1)]; const double yaw=std::atan2(u.y-w.y,u.x-w.x),side=n%2?.22:-.22; const V p=At(w.x,w.y,yaw,0.,side); const bool fresh=double(n)>came; Prop& m=s.Put(Model::Step,p.x,p.y,Ground(p.x,p.y)+.03,yaw,1.15); m.glow=fresh?.75+.25*std::sin(now*6.-n):.3; m.tint=fur;
        if(a && f==Lead && double(n)>came+3.4) { if(r.Cue(*a,n&31,t-.01)) r.Say(Hear::Thud,p.x,p.y,m.z,.35,n); }
    }
    { Prop& p=s.Put(Model::Shrub,end.x,end.y,end.z,q.yaw,1.); const double shake=f==Shrub?std::sin(t*24.)*.09*Bump(t/2.4):f==Lead && came>last-6.?.02*std::sin(now*19.):0.; p.roll=shake; p.squash=1.+shake; }
    const V& w=q.way[size_t(last-1)]; const double front=std::atan2(w.y-end.y,w.x-end.x);
    if(f==Lead || f==Shrub) { const V e=At(end.x,end.y,front,.75,0.); const double blink=std::fmod(now+k,3.1)<.14?.1:1.; if(f==Shrub || came>last*.5) { Prop& p=s.Put(Model::Eyes,e.x,e.y,end.z+.85,front,.9); p.glow=.9; p.squash=blink; p.tint=0xfff6c8u; } if(a && f==Shrub && r.Cue(*a,0,.1)) r.Say(Hear::Rumble,end.x,end.y,end.z+.6,.4); return; }
    // The terrible monster.
    const Close c=Nearby(g,end.x,end.y); double x=end.x,y=end.y,z=end.z,yaw=To(x,y,c,front),sq=1.+.03*std::sin(now*4.),up=0.,roll=0.,size=1.;
    if(f==Boo) {
        const double out=1.9*Soft(t/.7); const V p=At(end.x,end.y,front,out,0.); x=p.x; y=p.y; z=Ground(x,y); up=2.2*Bump(t/.8); size=t<1.5?1.35:1.; sq=t<.8?1.25:t<1.5?1.-.3*std::exp(-6.*(t-.8)):.72+.04*std::sin(t*37.);          // BOO! And then he is frightened himself.
        if(a) { if(r.Cue(*a,0,.02)) { r.Say(Hear::Snore,x,y,z+1.,1.5); r.Say(Hear::Whoosh,x,y,z+1.,1.); } if(r.Cue(*a,1,.8)) r.Say(Hear::Thud,x,y,z,1.); if(r.Cue(*a,2,1.7)) r.Say(Hear::Peep,x,y,z+.8,1.4,0); if(r.Cue(*a,3,4.)) r.Say(Hear::Peep,x,y,z+.8,.8,1); }
        if(t>1.6) for(int n=0;n<2;n++) { const V e=At(x,y,yaw,.4,n?.75:-.75); s.Put(Model::Jet,e.x,e.y,z+1.3-.5*std::fmod(t*1.6+n*.5,1.),0.,.12).tint=0x9fe0ffu; }
    } else if(f==Shown) {
        const V p=At(end.x,end.y,front,1.9,0.); const double u=Soft(t/2.),tx=c.who>=0?c.b.x-1.3*std::cos(yaw):p.x,ty=c.who>=0?c.b.y-1.3*std::sin(yaw):p.y; x=Mix(p.x,tx,u*(c.d<8.)); y=Mix(p.y,ty,u*(c.d<8.)); z=Ground(x,y); sq=Mix(.72,1.,Soft(t))+.12*std::sin(t*9.)*(t>2.); up=t>2.?.5*Hop(t,.46):0.; roll=.12*std::sin(t*6.8);
        if(a) { for(int n=0;n<4;n++) if(r.Cue(*a,n,2.+1.5*n)) r.Say(n%2?Hear::Giggle:Hear::Goodbye,x,y,z+1.6,.9,2); if(r.Cue(*a,6,.1)) r.Say(Hear::Peep,x,y,z+1.,1.,5); }
    } else if(a) { x=q.x+a->v[1]; y=q.y+a->v[2]; z=Ground(x,y); yaw=a->v[3]; if(a->v[4]>.5) { up=.16*Hop(now,.24); roll=.2*std::sin(now*13.1); } else roll=.05*std::sin(now*2.); }
    else { const V p=At(end.x,end.y,front,1.5,0.); x=p.x; y=p.y; z=Ground(x,y); yaw=To(x,y,c,front); if(c.d<16.) up=.25*Hop(now,.5); }
    Prop& p=s.Put(Model::Fuzzy,x,y,z+up,yaw,size); p.squash=sq; p.roll=roll; p.tint=fur;
}
bool Wants(const Regie& r,const Spot& q,const Act& a,Goal& to)
{
    if(q.way.size()<4) return false;
    const int last=int(q.way.size())-1;
    if(a.phase==Lead) { const V& w=q.way[size_t(std::min(last,int(a.v[0]+.5)+1))]; to={w.x,w.y,1.2}; return true; }
    (void)r; const V& w=q.way[size_t(last-1)]; to={w.x,w.y,1.4}; return a.phase==Shrub || a.phase==Boo;
}
}

// ================================================================ the mouse hole with light
namespace mouse
{
enum : int { Hums }; constexpr double Long=16.,Deep=46.;
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    if(a.phase==Hums) { if(Taps(a)>0) r.Goes(a,Shown); } else if(a.phase==Shown) { if(Taps(a)>0 && t>Long-2.) r.Goes(a,Shown); if(t>Long) r.Goes(a,After); } else if(Taps(a)>0) r.Goes(a,Shown);
}
Can Offer(const Game& g,const Spot& q,const Act&) { const V d=At(q,1.3,0.); return Off(g.Player(),d.x,d.y)<1.7?Can{Word::Look,0}:Can{}; }
void Peeps(Regie& r,const Spot& q)
{
    // The room lies deep under the stump, as large as a real one: from close by he sees it as if he were as small as they are.
    const V eye=At(q,3.3,0.),to=At(q,-.6,0.); if(!r.peeping) r.aboard=0.; r.peeping=true; r.peepAt={eye.x,eye.y,q.z-Deep+1.35}; r.peepTo={to.x,to.y,q.z-Deep+.85}; r.peepFov=54.;
}
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Hums; const double t=a?r.T(*a):0.,now=r.clock; const Close c=Nearby(g,q.x,q.y); { Prop& p=s.Put(Model::Stump,q.x,q.y,q.z,q.yaw,2.1); p.round=1.; p.tall=1.2; }
    const V hole=At(q,1.16,0.); { Prop& p=s.Put(Model::MouseRoom,hole.x,hole.y,q.z+.02,q.yaw,.13); p.glow=.8; } s.Light(At(q,1.5,0.).x,At(q,1.5,0.).y,q.z+.25,0xffb850u,.5+.1*std::sin(now*7.),3.5);
    if(c.d<26.) s.hums.push_back({Loop::Musicbox,{hole.x,hole.y,q.z+.3},.35,1.6});
    if(a && (f==Hums || f==After)) { const int m=int(std::floor(t/4.3)); if(m<31 && r.Cue(*a,m,m*4.3+1.)) r.Say(Hear::Peep,hole.x,hole.y,q.z+.3,.5,m); r.Beaten(*a); }
    // Every now and then one of them puts his head out.
    if(f!=Shown) { const double u=std::fmod(now+k*3.,9.)-6.; const double e=c.d<3.?0.:Bump(u/2.4); if(e>.05) { const V p=At(q,.9+.45*e,0.); s.Put(Model::Mouse,p.x,p.y,q.z+.02,q.yaw+.5*std::sin(now*3.),.42); } }
    if(f!=Shown || !a) return;
    // ---- What they are doing down there.
    const double z=q.z-Deep; { Prop& p=s.Put(Model::MouseRoom,q.x,q.y,z,q.yaw,1.); p.glow=1.; } { const V p=At(q,.9,0.); s.Light(p.x,p.y,z+2.1,0xffd9a0u,1.6,9.); }
    if(r.peeping) s.hums.push_back({Loop::Musicbox,{r.peepAt.x,r.peepAt.y,r.peepAt.z},.7,1.25});
    const int joke=q.like%5; const bool seen=t>7.6; const double me=q.yaw;            // after a while they see that somebody is looking
    const auto one=[&](double ahead,double right,double up,double yaw,double size,double sq) { const V p=At(q,ahead,right); Prop& m=s.Put(Model::Mouse,p.x,p.y,z+up,yaw,size); m.squash=sq; };
    if(seen) {
        for(int n=0;n<4;n++) { const double jump=t<9.?.5*Bump((t-7.6-.08*n)/.5):t<12.5?.16*Hop(t+.13*n,.3):0.; one(.5+.5*(n%2),-1.2+.8*n,jump,me+(t<12.5?.12*std::sin(t*11.+n):0.),n==1?1.15:.9,1.+(t<9.?Shake(t-8.1,.3,18.):.05*std::sin(t*9.+n))); }
        if(r.Cue(*a,1,7.65)) { r.Say(Hear::Peep,r.peepAt.x,r.peepAt.y,r.peepAt.z,1.2,5); r.Say(Hear::Drumroll,r.peepAt.x,r.peepAt.y,r.peepAt.z,.5); }
        if(r.Cue(*a,2,9.4)) r.Say(Hear::Giggle,r.peepAt.x,r.peepAt.y,r.peepAt.z,.8,2);
        if(r.Cue(*a,3,11.)) r.Say(Hear::Giggle,r.peepAt.x,r.peepAt.y,r.peepAt.z,.8,1);
        // And the curtain falls.
        const double shut=Bounce((t-13.)/1.6); if(t>13.) { const V p=At(q,1.75,0.); Prop& m=s.Put(Model::Curtain,p.x,p.y,z+3.*shut,me,.5); m.wide=1.; }
        return;
    }
    if(joke==0) for(int n=0;n<4;n++) { const double b=t*1.6+n*Pi*.5; one(.25+.7*std::cos(b),.95*std::sin(b),.2*Hop(t+.1*n,.36),-b*2.,.85+.1*n,1.+.1*std::sin(t*9.+n)); }                   // they dance
    else if(joke==1) { one(.2,-.7,0.,me+1.2,1.1,1.+.05*std::sin(t*6.)); one(.5,1.,0.,me-1.4,.9,1.); const V p=At(q,.3,.15); const double u=std::fmod(t,1.8)/1.8; Prop& m=s.Put(Model::Pancake,p.x,p.y,z+.7+1.5*4.*u*(1.-u),0.,.34); m.pitch=u*2.*Pi; if(t>5.6) { Prop& h=s.Put(Model::Pancake,At(q,.5,1.).x,At(q,.5,1.).y,z+.62,.4,.34); h.roll=.2; } }          // pancakes, and one lands on somebody
    else if(joke==2) { for(int n=0;n<3;n++) { one(-.1,-1.+.75*n,.32,me+Pi*.5,.8,.75+.12*std::sin(t*2.2+n)); } one(1.,.9,0.,me+Pi+.6*std::sin(t*.8),.7,1.); for(int n=0;n<3;n++) { const double u=std::fmod(t*.45+n*.33,1.); const V p=At(q,.1,-1.+.75*n); s.Put(Model::Smoke,p.x,p.y,z+.9+u*.8,0.,.18*Bump(u)); } if(int(t/2.6)<3 && r.Cue(*a,5+int(t/2.6),std::floor(t/2.6)*2.6+.1)) r.Say(Hear::Snore,r.peepAt.x,r.peepAt.y,r.peepAt.z,.5,2); }        // they sleep, except one
    else if(joke==3) { for(int n=0;n<3;n++) one(.1+.1*n,-.9+.8*n,0.,me+Pi+.1*std::sin(t+n),.8+.1*n,1.); const V p=At(q,-1.1,.0); s.Put(Model::Moon,p.x,p.y,z+1.45,me,.34).glow=.8; Gnome(s,p.x+.35*std::cos(me),p.y+.35*std::sin(me),z+1.1,me,.55,Coats[1],Caps[0],.12*Hop(t,.4),.2*std::sin(t*5.)); }                // the pictures: a film about a gnome
    else { const V p=At(q,.2,0.); { Prop& m=s.Put(Model::Bucket,p.x,p.y,z,me,2.2); m.tint=0x9fd8ffu; } one(.2,0.,.62,me,1.,1.+.05*std::sin(t*7.)); one(.9,-1.1,0.,me+Pi*.6,.8,1.+.1*std::sin(t*8.)); for(int n=0;n<16;n++) { const double u=std::fmod(t*.35+Dice(k,n),1.); const V b=At(q,.2+.8*(Dice(k,n+20)-.5),1.1*(Dice(k,n+50)-.5)); s.Put(Model::Smoke,b.x+.1*std::sin(t+n),b.y,z+.8+u*1.3,n,.26*Bump(u)).tint=n%2?0xbfe8ffu:0xffd0ecu; } }        // bath time
}
bool Wants(const Spot& q,const Act& a,Goal& to) { const V d=At(q,1.75,0.); to={d.x,d.y,.9}; return a.phase!=Shown; }
}

// ================================================================ the lever that nobody explains
namespace lever
{
enum : int { Waits, Works }; constexpr double Long=9.5; constexpr int Jokes=6;
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    if(a.phase==Waits || a.phase==After) { if(Taps(a)>0) { a.v[0]=std::floor(a.v[0]+1.5); r.Goes(a,Works); } }
    else if(a.phase==Works) { Taps(a); if(t>2.6) r.Goes(a,Shown); }
    else { Taps(a); if(t>Long) r.Goes(a,After); }
}
Can Offer(const Game& g,const Spot& q,const Act& a) { return (a.phase==Waits || a.phase==After) && Off(g.Player(),q.x,q.y)<2.?Can{Word::Pull,0}:Can{}; }
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Waits; const double t=a?r.T(*a):0.,now=r.clock; if(q.way.empty()) return;
    { Prop& p=s.Put(Model::LeverPost,q.x,q.y,q.z,q.yaw,1.); p.round=.3; p.tall=.9; p.roll=f==Works && t>1.4?.03*std::sin(t*50.):0.; }
    double lean=-.7; if(f==Works) lean=Mix(-.7,.75,Spring(t/.7)); else if(f==Shown) lean=Mix(.75,-.7,Soft((t-Long+2.)/1.6)); { Prop& p=s.Put(Model::LeverArm,q.x,q.y,q.z+.72,q.yaw,1.); p.pitch=-lean; p.tint=0xe8463cu; }
    if(f==Waits || f==After) { if(std::sin(now*.9+k)>.96) s.Put(Model::Spark,q.x,q.y,q.z+1.6,now*3.,.5).tint=0xffe27au; }
    if(!a) return;
    if(r.Beaten(*a)) r.Say(Hear::Creak,q.x,q.y,q.z+1.,1.);
    if(f==Works) { if(r.Cue(*a,0,.6)) r.Say(Hear::Click,q.x,q.y,q.z+.7,1.2); if(r.Cue(*a,1,1.3)) r.Say(Hear::Rumble,q.x,q.y,q.z,.7); if(r.Cue(*a,2,1.9)) r.Say(Hear::Rumble,q.way[0].x,q.way[0].y,q.way[0].z,1.); const V& w=q.way[0]; 
        // Puffs run over the ground from the lever to where it will happen: his eyes go along with them, also when it is behind him.
        for(int n=0;n<9;n++) { const double go=.6+.13*n,u=(t-go)/.9,e=(n+1)/10.,x=Mix(q.x,w.x,e),y=Mix(q.y,w.y,e); if(u<=0. || u>=1.) continue; s.Put(Model::Smoke,x,y,Ground(x,y)+.15+.5*u,n,.62*Bump(u)).tint=0xe8d8b8u; if(n%3==0 && r.Cue(*a,3+n/3,go)) r.Say(Hear::Pop,x,y,Ground(x,y)+.2,.5,n); }
        if(t>1.6) for(int n=0;n<5;n++) { const double b=n*1.257,u=std::fmod(t*2.+n*.2,1.); s.Put(Model::Smoke,w.x+.9*std::cos(b),w.y+.9*std::sin(b),w.z+.2+u*.5,n,.5*Bump(u)).tint=0xd8c8a8u; } }
    if(f!=Shown) return;
    const V& w=q.way[0]; const Close c=Nearby(g,w.x,w.y); const double out=Spring(t/.9)*(1.-Soft((t-Long+1.6)/1.)),face=To(w.x,w.y,c,std::atan2(q.y-w.y,q.x-w.x)); const int joke=(q.like+int(a->v[0]+.5)-1)%Jokes;
    if(r.Cue(*a,0,.02)) { r.Say(Hear::Pop,w.x,w.y,w.z+1.,1.6); r.Say(Hear::Whoosh,w.x,w.y,w.z+2.,1.); } if(r.Cue(*a,1,Long-1.6)) r.Say(Hear::Whoosh,w.x,w.y,w.z+1.,.8);
    switch(joke) {
    case 0: { Prop& p=s.Put(Model::GiantHand,w.x,w.y,w.z-3.6*(1.-out),face,1.); p.roll=t>1.2 && t<7.?.38*std::sin(t*5.):0.; p.squash=1.+.05*std::sin(t*8.); if(r.Cue(*a,2,1.4)) r.Say(Hear::Giggle,w.x,w.y,w.z+3.,1.6,0); break; }             // a hand that waves
    case 1: { const double turn=t<1.2?0.:t<4.4?2.*Pi*Soft((t-1.2)/3.2):0.,dip=t>5.4 && t<6.2?.9*Bump((t-5.4)/.8):0.; Prop& p=s.Put(Model::Periscope,w.x,w.y,w.z-3.8*(1.-out)-dip,face+(t<4.4?1.4+turn:1.4*(1.-Spring((t-4.4)/.5))),1.); p.glow=t>4.6?.8:.3; if(r.Cue(*a,2,4.7)) r.Say(Hear::Toot,w.x,w.y,w.z+3.,.8,1); if(r.Cue(*a,3,1.3)) r.Say(Hear::Creak,w.x,w.y,w.z+3.,1.); break; }       // somebody looks round, and sees him
    case 2: { { Prop& p=s.Put(Model::JackBox,w.x,w.y,w.z-1.5*(1.-Soft(t/.6))-1.5*Soft((t-Long+1.1)/1.),face,1.); p.round=.8; p.tall=1.3; } const double jump=Spring((t-1.4)/1.1)*(1.-Soft((t-Long+1.9)/.6)); if(jump>.02) { Prop& p=s.Put(Model::JackHead,w.x,w.y,w.z+1.1,face,1.); p.squash=jump*(1.+.10*std::sin(t*9.)); p.roll=.22*std::sin(t*5.6)*std::exp(-.25*(t-1.4)); p.glow=.1; } if(r.Cue(*a,2,1.4)) { r.Say(Hear::Toot,w.x,w.y,w.z+2.,1.); r.Say(Hear::Confetti,w.x,w.y,w.z+2.6,1.); } if(r.Cue(*a,3,2.4)) r.Say(Hear::Giggle,w.x,w.y,w.z+2.6,1.2,2); break; }
    case 3: for(int n=0;n<9;n++) { const double go=.3*n,u=t-go; if(u<=0. || t>Long-.3) continue; const double b=n*2.399,d=1.+.35*n,x=w.x+d*std::cos(b),y=w.y+d*std::sin(b),z0=Ground(x,y),h=std::max(0.,11.-2.6*u); if(h>.01) s.Put(Model::Balloon,x,y,z0+h+.9,u,1.1).tint=Caps[n%6]; Prop& p=s.Put(Model::Duckling,x+(h>0.?.1*std::sin(u*3.):0.),y,z0+h+(h<=0.?.2*Hop(t+n*.1,.3):0.),h>0.?u*.7:face,1.1*(1.-Soft((t-Long+1.)/.6))); p.roll=h>0.?.15*std::sin(u*3.):0.; if(r.Cue(*a,3+n,go+4.25)) r.Say(Hear::Peep,x,y,z0+.4,.8,n); } break;            // ducklings on balloons
    case 4: for(int n=0;n<34;n++) { const double go=.4+.17*n,u=t-go; if(u<=0. || u>3.4) continue; const double b=n*2.399,v=1.2+1.6*Dice(k,n),x=w.x+v*u*std::cos(b),y=w.y+v*u*std::sin(b),z0=Ground(x,y),h=std::max(0.,9.*u-4.9*u*u); Prop& p=s.Put(Model::Popcorn,x,y,z0+h,u*5.*(h>0.),1.1*(1.-Soft((u-2.6)/.7))); p.pitch=u*6.*(h>0.); if(n%3==0 && r.Cue(*a,3+n/3,go)) r.Say(Hear::Popcorn,w.x,w.y,w.z+.4,1.); } { Prop& p=s.Put(Model::Kettle,w.x,w.y,w.z-1.*(1.-out),0.,1.); p.squash=1.+.08*std::sin(t*19.); } break;          // it pops popcorn
    default: for(int n=0;n<3;n++) { const double go=.8+2.1*n,u=t-go,x=w.x+1.2*(n-1),y=w.y; if(u<0.) { s.Put(Model::Rocket,x,y,w.z,0.,1.*Spring(t/.6)); continue; } if(u<1.3) { const double h=3.*u+13.*u*u; Prop& p=s.Put(Model::Rocket,x+.4*std::sin(u*9.),y,w.z+h,0.,1.); p.glow=1.; if(r.Cue(*a,3+n,go)) r.Say(Hear::Launch,x,y,w.z+1.,.6); } else if(u<4.) { const double e=u-1.3,rad=6.*(1.-std::exp(-3.*e)); for(int i=0;i<22;i++) { const double v1=2.*(i+.5)/22.-1.,rr=std::sqrt(1.-v1*v1),b=i*2.399; Prop& p=s.Put(Model::Star,x+rad*rr*std::cos(b),y+rad*rr*std::sin(b),w.z+26.+rad*v1-1.2*e*e,b+e*3.,1.*(1.-Soft((e-1.4)/1.2))); p.glow=1.; p.tint=Caps[(n*2+i%2)%6]; } if(r.Cue(*a,7+n,go+1.3)) r.Say(Hear::Boom,x,y,w.z+26.,1.6,n); } } break;
    }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { to={q.x,q.y,1.5}; return a.phase==Waits; }
}

// ================================================================ the well that answers
namespace well
{
enum : int { Calls, Comes }; constexpr double Long=11.;
void Run(Game&,Regie& r,Act& a,const Spot&,double)
{
    const double t=r.T(a);
    if(a.phase==Calls) { a.v[0]+=Taps(a); if(Ready(r,a,a.v[0]>2.5,a.v[0]>3.5?1.2:3.)) r.Goes(a,Comes); }
    else if(a.phase==Comes) { Taps(a); a.v[0]=0.; if(t>3.) r.Goes(a,Shown); }
    else if(a.phase==Shown) { Taps(a); if(t>Long) r.Goes(a,After); }
    else Taps(a);
}
Can Offer(const Game& g,const Spot& q,const Act& a) { return (a.phase==Calls || a.phase==After) && Off(g.Player(),q.x,q.y)<2.6?Can{Word::Call,0}:Can{}; }
void Creature(Regie& r,const Spot& q,int k,double x,double y,double z,double yaw,double up,double sq,Scene& s,Act* a,bool shown)
{
    static constexpr Hear Voice[5]={Hear::Croak,Hear::Babble,Hear::Quack,Hear::Peep,Hear::Hoot}; const int w=q.like%5;
    if(w==0) { Prop& p=s.Put(Model::Frog,x,y,z+up,yaw,1.35); p.squash=sq; s.Put(Model::Crown,x,y,z+up+.42*sq,yaw,.9).glow=.3; }
    else if(w==1) { Gnome(s,x,y,z+up,yaw,.62,Coats[k%6],Caps[k%6],0.); for(int n=0;n<5;n++) { const double u=std::fmod(r.clock*.5+n*.2,1.); s.Put(Model::Smoke,x+.35*std::sin(n*2.4),y+.35*std::cos(n*2.4),z+.35+u*.9,n,.2*Bump(u)).tint=0xbfe8ffu; } }
    else if(w==2) for(int n=0;n<3;n++) { Prop& p=s.Put(Model::Duckling,x+.2*std::cos(n*2.1),y+.2*std::sin(n*2.1),z+up*(n==0?1.:.6),yaw+.4*(n-1),.8); p.squash=sq; }
    else if(w==3) { Prop& p=s.Put(Model::Hedgehog,x,y,z+up,yaw,1.1); p.squash=sq; }
    else { Prop& p=s.Put(Model::Moon,x,y,z+.3+up,yaw,.34); p.glow=.9; p.squash=sq; s.Light(x,y,z+.6,0xfff0c0u,.7,5.); }                    // it was the moon he saw down there
    if(a && shown) for(int n=0;n<5;n++) if(r.Cue(*a,1+n,1.2+1.7*n)) r.Say(Voice[w],x,y,z+.5,1.,n);
}
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Calls; const double t=a?r.T(*a):0.,now=r.clock,beat=Since(r,a); const Close c=Nearby(g,q.x,q.y);
    { Prop& p=s.Put(Model::Well,q.x,q.y,q.z,q.yaw,1.); p.round=1.1; p.tall=1.; p.squash=1.+(f==Comes?.015*std::sin(t*40.):0.); }
    const double yaw=To(q.x,q.y,c,q.yaw);
    double lift=f==Shown?Mix(-1.2,1.15,Spring(t/1.2)):f==After?.95:-1.2; if(f==Shown && t>Long-1.) lift=Mix(1.15,.95,Soft(t-Long+1.));
    if(lift>-1.) { Prop& p=s.Put(Model::Bucket,q.x,q.y,q.z+lift-.1,q.yaw+.2*std::sin(now),1.15); p.roll=f==Shown?.1*std::sin(t*7.)*std::exp(-.3*t):.03*std::sin(now*1.2); Prop& l=s.Put(Model::Line,q.x,q.y,q.z+.5*(lift+.35+2.25),0.,1.); l.pitch=Pi*.5; l.size=.5*std::max(.1,2.25-lift-.35); l.tint=0xc8a878u; l.glow=0.;
        const double hop=f==Shown && t>1.?.4*Hop(t,.5):a && f==After && beat<2.4?.35*Hop(beat,.4):0.; Creature(r,q,k,q.x,q.y,q.z+lift+.18,yaw,hop,1.+.07*std::sin(now*6.)+(f==Shown?Shake(t-1.,.3,14.):0.),s,a,f==Shown); }
    if(!a) return;
    // He calls; it calls back, deeper, and deeper still. Then somebody down there has had enough.
    const int n=int(a->v[0]+.5); if(r.Beaten(*a)) { r.Say(Hear::Call,q.x,q.y,q.z+1.2,1.,0); }
    if(f==Calls || f==After) {
        const double e=beat; const auto at=[&](double when,int key) { const uint32_t bit=1u<<key; if(e<when) { a->said[12]&=~bit; return false; } if(a->said[12]&bit) return false; a->said[12]|=bit; return e<when+.4; };
        if(at(.75,0)) r.Say(Hear::Call,q.x,q.y,q.z-1.,.7,1);
        if(at(1.5,1)) r.Say(f==After?Hear::Croak:Hear::Call,q.x,q.y,q.z-1.,.45,2);
        if(f==Calls && n==2 && at(2.2,2)) r.Say(Hear::Giggle,q.x,q.y,q.z-1.,.7,2);
        if(f==Calls && n>=3 && at(2.1,3)) r.Say(Hear::Babble,q.x,q.y,q.z-1.,1.,k);
    }
    if(f==Comes) { if(r.Cue(*a,0,.1)) r.Say(Hear::Rumble,q.x,q.y,q.z,.8); if(r.Cue(*a,1,1.2)) r.Say(Hear::Splash,q.x,q.y,q.z+.6,1.2); if(r.Cue(*a,2,1.9)) r.Say(Hear::Creak,q.x,q.y,q.z+2.,1.); }
    if(f==Shown) { if(r.Cue(*a,0,.05)) r.Say(Hear::Splash,q.x,q.y,q.z+1.,1.6); if(r.Cue(*a,9,.6)) r.Say(Hear::Chime,q.x,q.y,q.z+1.6,.8); for(int i=0;i<12;i++) { const double u=t-.02*i; if(u<=0. || u>1.4) continue; const double b=i*.5236; s.Put(Model::Jet,q.x+(.5+1.5*u)*std::cos(b),q.y+(.5+1.5*u)*std::sin(b),q.z+1.+4.6*u-4.9*u*u,b,.3*(1.-u/1.4)).tint=0x9fdcffu; } }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { to={q.x,q.y,2.1}; return a.phase==Calls; }
}

// ================================================================ the owl who only comes when it is still
namespace owl
{
enum : int { Hides }; constexpr double Long=13.,Hole=2.62; 
void Run(Game& g,Regie& r,Act& a,const Spot& q,double dt)
{
    const double t=r.T(a); Taps(a);
    if(a.phase==Hides) {
        // Whoever is near stands still: then her eyes go open, further and further. One step, and they are shut.
        bool any=false,still=true; for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && std::hypot(b.x-q.x,b.y-q.y)<13.) { any=true; if(b.speed>.35 || b.rides) still=false; }
        if(any && still) a.v[0]=std::min(4.,a.v[0]+dt); else a.v[0]=std::max(0.,a.v[0]-(any?5.*dt:.4*dt));
        if(a.v[0]>3.6) r.Goes(a,Shown);
    } else if(a.phase==Shown) { a.v[0]=0.; if(t>Long) r.Goes(a,After); }
}
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Hides; const double t=a?r.T(*a):0.,now=r.clock; const Close c=Nearby(g,q.x,q.y); { Prop& p=s.Put(Model::HollowTree,q.x,q.y,q.z,q.yaw,1.); p.round=.72; p.tall=5.; }
    const V in=At(q,.42,0.),out=At(q,1.05,0.); const double hz=q.z+Hole;
    if(f==Hides) {
        const double e=a?a->v[0]:0.; double wide=c.d>13.?.75:Soft(e/1.4)*(.45+.55*Soft((e-1.4)/2.)); if(std::fmod(now+k,4.7)<.16) wide*=.1; if(wide>.04) { const V p=At(q,.62+.22*Soft((e-1.8)/1.6),0.); Prop& m=s.Put(Model::Eyes,p.x,p.y,hz,q.yaw,.72+.25*Soft(e/3.)); m.glow=1.; m.squash=wide; m.tint=0xffc83cu; }
        if(a && c.d<34.) { const int m=int(std::floor(t/6.)); if(c.d>12. && m<31 && r.Cue(*a,m,m*6.+.8)) r.Say(Hear::Hoot,in.x,in.y,hz,.7,m); }
        return;
    }
    double x=out.x,y=out.y,z=hz-.30,yaw=To(x,y,c,q.yaw),head=yaw,up=0.,sq=1.,flap=0.;
    if(f==Shown) {
        // Out of the tree and down before him; she looks him over from top to toe, turns her head right round, and does whatever he does.
        const double tx=c.d<12.?c.b.x+1.9*std::cos(std::atan2(q.y-c.b.y,q.x-c.b.x)):out.x+2.*std::cos(q.yaw),ty=c.d<12.?c.b.y+1.9*std::sin(std::atan2(q.y-c.b.y,q.x-c.b.x)):out.y+2.*std::sin(q.yaw); const double go=Soft((t-.8)/1.2)*(1.-Soft((t-Long+1.8)/1.3)); (void)in;
        x=Mix(out.x,tx,go); y=Mix(out.y,ty,go); z=Mix(hz-.3,Ground(tx,ty),go)+.7*Bump(go); yaw=To(x,y,c,q.yaw); head=yaw; if(t>3. && t<5.4) head+=2.*Pi*Soft((t-3.)/2.4); if(t>5.4) head+=.5*std::sin(t*2.1); flap=go>.02 && go<.98?std::sin(t*30.):0.; sq=1.+.08*flap; up=c.d<12.?std::max(0.,c.b.z-Ground(c.b.x,c.b.y))+(t>6.5 && t<10.?.35*Hop(t,.45):0.):0.;
        if(a) { if(r.Cue(*a,0,.05)) r.Say(Hear::Pop,x,y,z+.4,.8); if(r.Cue(*a,1,.9)) r.Say(Hear::Whoosh,x,y,z,.8); if(r.Cue(*a,2,2.4)) r.Say(Hear::Hoot,x,y,z+.6,1.,0); if(r.Cue(*a,3,3.1)) r.Say(Hear::Creak,x,y,z+.6,.7); if(r.Cue(*a,4,5.6)) r.Say(Hear::Hoot,x,y,z+.6,1.,3); if(r.Cue(*a,5,6.6)) r.Say(Hear::Giggle,x,y,z+.6,.8,2); if(r.Cue(*a,6,Long-1.8)) { r.Say(Hear::Hoot,x,y,z+.6,1.,5); r.Say(Hear::Whoosh,x,y,z,.8); } }
    } else { if(c.d<16.) up=.05*Hop(now,.7)*(c.d<5.); else sq=.94+.03*std::sin(now*1.6); if(a && c.d<20.) { const int m=int(std::floor(t/9.)); if(m<31 && r.Cue(*a,m,m*9.+3.)) r.Say(Hear::Hoot,x,y,z+.5,.7,m); } }
    { Prop& p=s.Put(Model::Owl,x,y,z+up,yaw,1.25); p.squash=sq; p.wide=1.+.25*std::abs(flap); } { Prop& p=s.Put(Model::OwlHead,x,y,z+up+.52*1.25*sq,head,1.25); p.roll=.22*std::sin(now*.8); p.glow=.15; }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { const V d=At(q,3.4,0.); to={d.x,d.y,1.2}; return a.phase==Hides; }
}

// ================================================================ the cross of shells
namespace digs
{
enum : int { Lies, Runs }; constexpr double Long=7.; constexpr int Deep=4;
V Crab(const Spot& q,const Act& a) { const double b=a.v[1],d=3.1+1.3*std::sin(b*1.7); return {q.x+d*std::cos(b),q.y+d*std::sin(b),0.}; }
void Run(Game& g,Regie& r,Act& a,const Spot& q,double dt)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Lies: a.v[0]=std::min(double(Deep),a.v[0]+Taps(a)); if(Ready(r,a,a.v[0]>Deep-.5,.7)) { a.v[1]=q.yaw; r.Goes(a,Runs); } break;
    case Runs: {
        Taps(a); if(t<1.6) break;
        const double tired=1.-.75*Soft((t-9.)/14.); a.v[1]+=dt*1.05*tired*(std::fmod(t,3.4)<2.6?1.:-.35);
        const V c=Crab(q,a); for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && !b.rides && std::hypot(b.x-c.x,b.y-c.y)<1.15) { a.v[2]=k; r.Goes(a,Shown); return; }
        if(t>38.) { const Close n=Nearby(g,c.x,c.y); a.v[2]=n.d<25.?n.who:-1.; r.Goes(a,Shown); }
        break; }
    case Shown: Taps(a); if(t>Long) r.Goes(a,After); break;
    default: Taps(a);
    }
}
Can Offer(const Game& g,const Spot& q,const Act& a) { return a.phase==Lies && a.v[0]<Deep-.5 && Off(g.Player(),q.x,q.y)<1.9?Can{Word::Dig,0}:Can{}; }
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    const int f=a?a->phase:found?After:Lies; const double t=a?r.T(*a):0.,now=r.clock,beat=Since(r,a),dug=f==Lies?(a?a->v[0]-(beat<.4 && a->v[0]>.5?1.-Soft(beat/.4):0.):0.):Deep; (void)g;
    if(dug<.5) { Prop& p=s.Put(Model::ShellCross,q.x,q.y,q.z+.02,q.yaw,1.2); p.glow=.12+.12*std::sin(now*2.); if(std::sin(now*1.3+k)>.9) s.Put(Model::Spark,q.x,q.y,q.z+.5,now*3.,.6*Bump((std::sin(now*1.3+k)-.9)*10.)).tint=0xffe27au; }
    if(dug>.01) { s.Put(Model::Pit,q.x,q.y,q.z+.02,q.yaw,.35+.2*dug); }
    if(a && r.Beaten(*a) && f==Lies) { r.Say(Hear::Dig,q.x,q.y,q.z+.2,1.,int(a->v[0])); if(a->v[0]>Deep-.5) r.Say(Hear::Knock,q.x,q.y,q.z,1.,0); }
    if(a && f==Lies && beat<.9) for(int n=0;n<9;n++) { const double b=n*.7+a->v[0]*2.,u=beat; const double h=.2+3.4*u-4.9*u*u; if(h>0.) s.Put(Model::Smoke,q.x+(.4+1.7*u)*std::cos(b),q.y+(.4+1.7*u)*std::sin(b),q.z+h,b,.24).tint=0xe8cf9au; }
    if(f==Lies) return;
    const double rise=f==Runs?Spring(t/.9):1.,open=f==Runs?Spring((t-.9)/.7):1.; const double z=q.z-.55*(1.-rise)-.08; { Prop& p=s.Put(Model::Chest,q.x,q.y,z,q.yaw,1.15); p.round=.55; p.tall=.6; } { const V h=At(q,-.4,0.); Prop& p=s.Put(Model::Lid,h.x,h.y,z+.62,q.yaw,1.15); p.pitch=1.9*open*(f==Runs?1.:.95); }
    s.Light(q.x,q.y,z+1.1,0xffd86au,.8*open,7.); for(int n=0;n<5;n++) { const double u=std::fmod(now*.45+n*.2,1.); s.Put(Model::Spark,q.x+.3*std::sin(n*2.4),q.y+.3*std::cos(n*2.4),z+.6+u*.8,now+n,.35*Bump(u)*open).tint=0xffe27au; }
    if(a && f==Runs) { if(r.Cue(*a,0,.05)) r.Say(Hear::Thud,q.x,q.y,q.z,.8); if(r.Cue(*a,1,.9)) { r.Say(Hear::Creak,q.x,q.y,q.z+.6,1.); r.Say(Hear::Chime,q.x,q.y,q.z+.8,1.); } if(r.Cue(*a,2,1.6)) r.Say(Hear::Giggle,q.x,q.y,q.z+.6,.7,2); for(int n=0;n<20;n++) if(r.Cue(*a,3+n,2.2+1.7*n)) { const V c=Crab(q,*a); r.Say(Hear::Click,c.x,c.y,q.z+.3,.6,n); } }
    // The crab had the crown on already, and wants to keep it.
    V c=a?Crab(q,*a):V{}; double yaw=q.yaw,cz=0.,up=0.; bool crown=true;
    if(f==Runs) { const double hop=Soft((t-1.4)/.6); const V from{q.x,q.y,0.}; c={Mix(from.x,c.x,hop),Mix(from.y,c.y,hop),0.}; cz=Mix(z+.5,Ground(c.x,c.y),hop)+.9*Bump(hop); yaw=std::atan2(c.y-q.y,c.x-q.x); up=t>2.?.06*Hop(t,.09):0.; if(open<.05) return; }
    else if(f==Shown) {
        cz=Ground(c.x,c.y); const int who=int(std::floor(a->v[2]+.5)); const Body b=Who(g,who); if(b.here) yaw=std::atan2(b.y-c.y,b.x-c.x); up=t<1.?0.:.25*Hop(t,.5); crown=t<1.2 || !b.here;
        if(b.here && t>=1.2 && t<2.1) { const double u=(t-1.2)/.9; Prop& p=s.Put(Model::Crown,Mix(c.x,b.x,u),Mix(c.y,b.y,u),Mix(cz+.4,b.z+b.high+.02,u)+1.4*Bump(u),u*12.,1.3); p.glow=.5; }
        if(r.Cue(*a,0,.05)) { r.Say(Hear::Pop,c.x,c.y,cz+.4,1.); r.Say(Hear::Giggle,c.x,c.y,cz+.4,.8,2); }
        if(r.Cue(*a,1,1.2)) r.Say(Hear::Whoosh,c.x,c.y,cz+.5,.7);
        if(r.Cue(*a,2,2.1)) r.Say(Hear::Fanfare,b.here?b.x:c.x,b.here?b.y:c.y,cz+1.6,1.);
        if(r.Cue(*a,3,2.2)) r.Say(Hear::Confetti,b.here?b.x:c.x,b.here?b.y:c.y,cz+1.9,.7);
    } else { c=At(q,.15,.1); cz=z+.45; up=.02*std::sin(now*2.); yaw=To(q.x,q.y,Nearby(g,q.x,q.y),q.yaw); crown=false; }
    Prop& p=s.Put(Model::Crab,c.x,c.y,cz+up,yaw,1.); p.roll=f==Runs?.08*std::sin(t*34.):0.; if(crown) { Prop& h=s.Put(Model::Crown,c.x,c.y,cz+up+.30,yaw,1.); h.glow=.35; h.roll=.12*std::sin(now*9.); }
}
bool Wants(const Spot& q,const Act& a,Goal& to) { if(a.phase==Lies) { to={q.x,q.y,1.4}; return true; } if(a.phase!=Runs) return false; const V c=Crab(q,a); to={c.x,c.y,.5}; return true; }
}

// ================================================================ a pointed hat, and nobody under it
namespace hat
{
enum : int { Lost }; constexpr double Long=10.;
void Run(Game& g,Regie& r,Act& a,const Spot& q,double)
{
    const double t=r.T(a); if(q.way.empty()) return;
    if(a.phase==Lost) {
        if(a.items==0) { a.items=1; a.item[0]={q.x,q.y,q.z}; a.holder[0]=-1; }
        // Something sits under it: the first time that somebody comes near it hops away, twice.
        if(a.holder[0]<0 && a.v[0]<1.5) { const Close c=Nearby(g,a.item[0].x,a.item[0].y); if(c.d<2.2 && r.clock-a.when[1]>1.1) { const double b=std::atan2(a.item[0].y-c.b.y,a.item[0].x-c.b.x),x=a.item[0].x+1.9*std::cos(b),y=a.item[0].y+1.9*std::sin(b); a.v[0]+=1.; a.when[1]=r.clock; if(Dry(x,y) && !g.Obstructed(x,y,Ground(x,y)+.1,.4)) { a.v[2]=a.item[0].x-q.x; a.v[3]=a.item[0].y-q.y; a.item[0]={x,y,Ground(x,y)}; a.v[4]=r.clock-a.began; } } }
        if(a.Has(0)) r.Goes(a,Shown);
    } else if(a.phase==Shown) { if(t>Long) r.Goes(a,After); }
    Taps(a);
}
Can Offer(const Game& g,const Regie& r,const Spot& q,const Act& a)
{
    if(a.phase!=Lost || a.items<1 || q.way.empty()) return {};
    const Pose& p=g.Player(); if(r.Holds(g,a)==0) return Off(p,q.way[0].x,q.way[0].y)<2.8?Can{Word::Give,0}:Can{};
    return a.holder[0]<0 && a.v[0]>1.5 && Off(p,a.item[0].x,a.item[0].y)<1.8?Can{Word::Take,0}:Can{};
}
void Show(const Game& g,Regie& r,const Spot& q,int k,Act* a,bool found,Scene& s)
{
    if(q.way.empty()) return;
    const int f=a?a->phase:found?After:Lost; const double t=a?r.T(*a):0.,now=r.clock; const V& o=q.way[0]; const Close c=Nearby(g,o.x,o.y); const uint32_t cap=Caps[k%6],coat=Coats[k%6]; const double away=std::atan2(o.y-q.y,o.x-q.x);
    { const V p=At(o.x,o.y,away+Pi,.55,0.); if(f==Lost) { Prop& m=s.Put(Model::Toadstool,p.x,p.y,Ground(p.x,p.y),0.,1.15); m.tint=0xe8463cu; m.round=.2; m.tall=.6; } }
    if(f==Lost) {
        const int h=a && a->items>0?a->holder[0]:-1; V at=a && a->items>0?a->item[0]:V{q.x,q.y,q.z}; double yaw=now*.3,up=0.;
        if(h>=0) { const V p=Hands(g,h,now*7.); Prop& m=s.Put(Model::Cap,p.x,p.y,p.z+.05,Who(g,h).yaw,1.); m.tint=cap; m.roll=.08*std::sin(now*5.); }
        else {
            if(a && a->v[0]>.5) { const double u=Clamp01((r.clock-a->began-a->v[4])/.55); at={Mix(q.x+a->v[2],at.x,u),Mix(q.y+a->v[3],at.y,u),0.}; up=.8*Bump(u); if(u>0. && u<1. && a->v[0]<2.5) { const int key=int(a->v[0]+.5); if(!(a->said[11]>>key&1u)) { a->said[11]|=1u<<key; r.Say(Hear::Croak,at.x,at.y,Ground(at.x,at.y)+.3,.8,key); } } if(a->v[0]>1.5 && u>=1.) { const V p=At(at.x,at.y,away+1.2,.55,0.); s.Put(Model::Frog,p.x,p.y,Ground(p.x,p.y)+.12*Hop(now,.8)*(std::sin(now)>0.),away+Pi,.8); } }          // it was the frog
            Prop& m=s.Put(Model::Cap,at.x,at.y,Ground(at.x,at.y)+up,yaw,1.05); m.tint=cap; m.glow=.25; m.roll=a && a->v[0]<1.5?.09*std::sin(now*11.)*(std::sin(now*1.4)>.2):0.; m.squash=1.+.05*std::sin(now*5.);
        }
        // Whose is it? He is ashamed: he hides behind his toadstool, and looks round it when somebody comes with his hat.
        const double brave=h>=0?1.:c.d<9.?0.:.35+.35*std::sin(now*.9); const V p=At(o.x,o.y,away+Pi*.5,-.05+.5*brave,0.); Gnome(s,p.x,p.y,Ground(p.x,p.y),To(p.x,p.y,c,away+Pi),.8,coat,0u,h>=0 && c.d>2.?.28*Hop(now,.36):0.,h>=0?0.:.2);
        if(a) { const int m=int(std::floor(t/5.)); if(m<31 && c.d<26. && r.Cue(*a,m,m*5.+2.)) r.Say(h>=0?Hear::Giggle:Hear::Peep,p.x,p.y,o.z+.7,.6,1); }
        return;
    }
    const double z=Ground(o.x,o.y);
    if(f==Shown) {
        const double on=Clamp01(t/.5),spin=t>1.2 && t<4.6?2.*Pi*2.*Soft((t-1.2)/3.4):0.; if(on<1.) { const Close h=c; s.Put(Model::Cap,Mix(h.b.x,o.x,on),Mix(h.b.y,o.y,on),Mix(z+1.6,z+.61,on)+.8*Bump(on),on*9.,1.).tint=cap; Gnome(s,o.x,o.y,z,To(o.x,o.y,c,away),.8,coat,0u); }
        else Gnome(s,o.x,o.y,z,To(o.x,o.y,c,away)+(t>7.?.3*std::sin(t*9.):0.),.8,coat,cap,t>1.2 && t<4.6?.75*Hop(t-1.2,.85):t>4.6?.2*Hop(t,.4):0.,spin);
        if(a) { if(r.Cue(*a,0,.5)) { r.Say(Hear::Chime,o.x,o.y,z+1.2,1.); r.Say(Hear::Giggle,o.x,o.y,z+1.,1.,1); } for(int n=0;n<4;n++) if(r.Cue(*a,1+n,1.2+.85*n)) r.Say(Hear::Whoosh,o.x,o.y,z+.6,.4,n); if(r.Cue(*a,6,4.8)) r.Say(Hear::Goodbye,o.x,o.y,z+1.4,1.); }
    } else { { Prop& m=s.Put(Model::Toadstool,o.x,o.y,z,0.,.85); m.tint=cap; m.round=.25; m.tall=.5; } const bool near=c.d<10.; Gnome(s,o.x,o.y,z+.44,near?To(o.x,o.y,c,away):away+.4*std::sin(now*.5),.8,coat,cap,near && c.d>2.5?.2*Hop(now,.5):0.,near?0.:.12*std::sin(now)); }
    for(int n=0;n<11;n++) { const double b=n*2.*Pi/11.,d=2.1,x=o.x+d*std::cos(b),y=o.y+d*std::sin(b),u=f==After?1.:Spring((t-2.-.3*n)/.6); if(u<=0.) continue; Prop& m=s.Put(Model::Toadstool,x,y,Ground(x,y),b,u*(.3+.13*(n%3))); m.tint=Caps[(k+n%2)%6]; m.glow=.35; if(a && f==Shown && r.Cue(*a,8+n,2.+.3*n)) r.Say(Hear::Tone,x,y,z+.3,.6,n%8); }
    s.Light(o.x,o.y,z+1.2,0xffd0a0u,.45,6.);
}
bool Wants(const Game& g,const Regie& r,const Spot& q,const Act& a,Goal& to)
{
    if(a.phase!=Lost || q.way.empty()) return false;
    if(r.Holds(g,a)==0) to={q.way[0].x,q.way[0].y,1.6}; else if(a.items>0 && a.holder[0]<0) to={a.item[0].x,a.item[0].y,1.}; else return false;
    return true;
}
}

// ================================================================ the feast at night
void Party(const Game& g,Regie& r,int chain,Act* a,Scene& s)
{
    const auto& all=r.geheim->spots; const size_t k=size_t(Geheim::Chains()*Geheim::Chain+chain); if(k>=all.size() || !all[k].here) return;
    const Spot& q=all[k]; const double t=a?r.T(*a):r.clock; const double now=r.clock; const Close c=Nearby(g,q.x,q.y); const int f=a?a->phase:After;
    // A fire, lanterns in a ring, and everybody who was found, round and round.
    for(int n=0;n<5;n++) { const double b=n*1.257; Prop& p=s.Put(Model::Pole,q.x+.35*std::cos(b),q.y+.35*std::sin(b),q.z-.1,b,.35); p.roll=.9; }
    const double fire=f==0?Soft(t/1.5):1.; for(int n=0;n<7;n++) { const double u=std::fmod(now*1.1+n*.143,1.); Prop& p=s.Put(Model::Spark,q.x+.25*std::sin(n*2.4+now),q.y+.25*std::cos(n*2.4),q.z+.2+u*1.7,now*2.+n,fire*(1.1-.7*u)); p.tint=n%2?0xffa030u:0xffd050u; p.glow=1.; } s.Light(q.x,q.y,q.z+1.4,0xff9a40u,(1.4+.2*std::sin(now*13.))*fire,18.);
    for(int n=0;n<9;n++) { const double b=n*2.*Pi/9.,x=q.x+5.4*std::cos(b),y=q.y+5.4*std::sin(b),z=Ground(x,y); { Prop& p=s.Put(Model::Pole,x,y,z,b,.75); p.round=.1; p.tall=2.; } Prop& p=s.Put(Model::Lantern,x,y,z+2.2+.05*std::sin(now*2.+n),b,.5*fire); p.glow=.9; p.tint=Caps[(n+chain)%6]; }
    const double pace1=f==0?1.:.35; static constexpr Model Guests[5]={Model::Hedgehog,Model::Mouse,Model::Frog,Model::Crab,Model::Fuzzy};
    for(int n=0;n<12;n++) { const double b=now*.55*pace1+n*Pi/6.,x=q.x+2.9*std::cos(b),y=q.y+2.9*std::sin(b),z=Ground(x,y),up=.3*Hop(now+.12*n,.42),yaw=b+Pi*.5+.4*std::sin(now*2.+n); if(n%2==0) Gnome(s,x,y,z,yaw,.75,Coats[(n/2+chain)%6],Caps[(n/2+chain*2)%6],up,.15*std::sin(now*6.+n)); else { const Model m=Guests[size_t(n/2)%5]; Prop& p=s.Put(m,x,y,z+up,yaw,m==Model::Fuzzy?.75:1.2); p.squash=1.+.1*std::sin(now*15.+n); p.tint=m==Model::Fuzzy?Coats[(chain+3)%6]:0xffffffu; } }
    for(int n=0;n<3;n++) { const double b=n*2.1+.5,x=q.x+4.3*std::cos(b),y=q.y+4.3*std::sin(b),z=Ground(x,y); { Prop& p=s.Put(Model::Toadstool,x,y,z,b,1.); p.tint=Caps[(n+2)%6]; p.round=.3; p.tall=.5; } Gnome(s,x,y,z+.52,b+Pi,.7,Coats[(n+2)%6],Caps[(n+4)%6],0.,.3*std::abs(std::sin(now*4.8+n))); Prop& p=s.Put(n==0?Model::Trumpet:Model::SideDrum,x-.35*std::cos(b),y-.35*std::sin(b),z+1.,b+Pi,.6); p.pitch=.1*std::sin(now*4.8); }
    if(c.d<70.) { s.hums.push_back({Loop::Musicbox,{q.x,q.y,q.z+1.5},1.,1.2}); s.hums.push_back({Loop::Murmur,{q.x,q.y,q.z+1.},.35,1.3}); }
    if(!a) return;
    if(f==0) {
        if(r.Cue(*a,0,.1)) r.Say(Hear::Cheer,q.x,q.y,q.z+1.5,1.);
        if(r.Cue(*a,1,1.)) r.Say(Hear::Fanfare,q.x,q.y,q.z+2.,1.);
        for(int n=0;n<8;n++) if(r.Cue(*a,2+n,5.+5.5*n)) { r.Say(Hear::Confetti,q.x+2.*std::cos(n*2.4),q.y+2.*std::sin(n*2.4),q.z+2.4,.9); if(n%2) r.Say(Hear::Giggle,q.x,q.y,q.z+1.2,1.,n%3); }
        for(int n=0;n<6;n++) { const double go=8.+7.*n,u=t-go; if(u<0. || u>4.) continue; const double x=q.x+3.*std::sin(n*2.),y=q.y+3.*std::cos(n*2.); if(u<1.4) { Prop& p=s.Put(Model::Rocket,x,y,q.z+4.*u+14.*u*u,0.,1.); p.glow=1.; if(r.Cue(*a,12+n,go)) r.Say(Hear::Launch,x,y,q.z+1.,.6); } else { const double e=u-1.4,rad=8.*(1.-std::exp(-3.*e)); for(int i=0;i<26;i++) { const double v1=2.*(i+.5)/26.-1.,rr=std::sqrt(1.-v1*v1),b=i*2.399; Prop& p=s.Put(Model::Star,x+rad*rr*std::cos(b),y+rad*rr*std::sin(b),q.z+33.+rad*v1-1.2*e*e,b+e*3.,1.2*(1.-Soft((e-1.4)/1.1))); p.glow=1.; p.tint=Caps[(n+i%2)%6]; } if(r.Cue(*a,20+n,go+1.4)) r.Say(Hear::Boom,x,y,q.z+33.,1.6,n); } }
    }
}

// ================================================================ all of them
void Run(Game& g,Regie& r,Act& a,double dt)
{
    if(int(a.seed)>Feast) { if(a.phase==0 && r.T(a)>56.) r.Goes(a,After); return; }
    const Spot* q=Of(r,a); if(!q) { r.Ends(a); return; }
    if(q->kind!=Kind::Tracks) { a.x=q->x; a.y=q->y; }
    switch(q->kind) {
    case Kind::Door: door::Run(g,r,a,*q,dt); break; case Kind::Lamp: lamp::Run(g,r,a,*q,dt); break; case Kind::Stones: stones::Run(g,r,a,*q,dt); break; case Kind::Phone: phone::Run(g,r,a,*q,dt); break;
    case Kind::Statue: statue::Run(g,r,a,*q,dt); break; case Kind::Tracks: tracks::Run(g,r,a,*q,dt); break; case Kind::Mouse: mouse::Run(g,r,a,*q,dt); break; case Kind::Lever: lever::Run(g,r,a,*q,dt); break;
    case Kind::Well: well::Run(g,r,a,*q,dt); break; case Kind::Owl: owl::Run(g,r,a,*q,dt); break; case Kind::Digs: digs::Run(g,r,a,*q,dt); break; case Kind::Hat: hat::Run(g,r,a,*q,dt); break; default: break;
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    const Spot* q=Of(r,a); if(!q || g.active!=Foot || g.Aloft() || std::abs(g.Player().z-(q->kind==Kind::Tracks?g.Player().z:q->z))>3.) return {};
    switch(q->kind) {
    case Kind::Door: return door::Offer(g,*q,a); case Kind::Lamp: return lamp::Offer(g,*q,a); case Kind::Stones: return stones::Offer(g,*q,a); case Kind::Phone: return phone::Offer(g,r,*q,a);
    case Kind::Statue: return statue::Offer(g,*q,a); case Kind::Tracks: return tracks::Offer(g,*q,r,a); case Kind::Mouse: return mouse::Offer(g,*q,a); case Kind::Lever: return lever::Offer(g,*q,a);
    case Kind::Well: return well::Offer(g,*q,a); case Kind::Digs: return digs::Offer(g,*q,a); case Kind::Hat: return hat::Offer(g,r,*q,a); default: return {};
    }
}
void Does(Game& g,Regie& r,Act& a,Can c)
{
    const Spot* q=Of(r,a); if(!q) return;
    if(c.word==Word::Take) { r.Grab(g,a,0); r.Say(Hear::Pop,g.Player().x,g.Player().y,g.Player().z+1.); return; }
    if(c.word==Word::Give) { r.Deed(g,a,0); r.LetGo(); return; }
    if(c.word==Word::Look) mouse::Peeps(r,*q);
    r.Tap(g,a,c.n);
}
bool Wants(const Game& g,const Regie& r,const Act& a,int,Goal& to)
{
    const Spot* q=Of(r,a); if(!q) return false;
    switch(q->kind) {
    case Kind::Door: return door::Wants(*q,a,to); case Kind::Lamp: return lamp::Wants(*q,a,to); case Kind::Stones: return stones::Wants(*q,a,to); case Kind::Phone: return phone::Wants(*q,a,to);
    case Kind::Statue: return statue::Wants(*q,a,to); case Kind::Tracks: return tracks::Wants(r,*q,a,to); case Kind::Mouse: return mouse::Wants(*q,a,to); case Kind::Lever: return lever::Wants(*q,a,to);
    case Kind::Well: return well::Wants(*q,a,to); case Kind::Owl: return owl::Wants(*q,a,to); case Kind::Digs: return digs::Wants(*q,a,to); case Kind::Hat: return hat::Wants(g,r,*q,a,to); default: return false;
    }
}
int Dials(const Regie& r,int k) { return phone::Other(r,k); }
void Show(const Game& g,Regie& r,int k,Act* a,bool found,Scene& s)
{
    const Spot& q=r.geheim->spots[size_t(k)]; if(!q.here) return;
    switch(q.kind) {
    case Kind::Door: door::Show(g,r,q,k,a,found,s); break; case Kind::Lamp: lamp::Show(g,r,q,k,a,found,s); break; case Kind::Stones: stones::Show(g,r,q,k,a,found,s); break; case Kind::Phone: phone::Show(g,r,q,k,a,found,s); break;
    case Kind::Statue: statue::Show(g,r,q,k,a,found,s); break; case Kind::Tracks: tracks::Show(g,r,q,k,a,found,s); break; case Kind::Mouse: mouse::Show(g,r,q,k,a,found,s); break; case Kind::Lever: lever::Show(g,r,q,k,a,found,s); break;
    case Kind::Well: well::Show(g,r,q,k,a,found,s); break; case Kind::Owl: owl::Show(g,r,q,k,a,found,s); break; case Kind::Digs: digs::Show(g,r,q,k,a,found,s); break; case Kind::Hat: hat::Show(g,r,q,k,a,found,s); break; default: break;
    }
}
}
