// What each of the things does with which the island remembers him (IslandWeet.h): the wall that is being painted, the statue under its sheet, the stall with
// the dolls, the gate of balloons, the tree with a fruit for every adventure, the book on its stand, and in the garden what every great deed brought home.
#include "IslandSim.h"
#include "IslandRegieSpul.h"
#include "IslandGeheim.h"
#include "IslandWeet.h"
#include <algorithm>
#include <cmath>

namespace island::regie::thing
{
// The garden of the later adventures: IslandWeetTuin.cpp.
namespace tuin { double Room(int gift); double Reach1(int gift); Can Offer(const Weet::Thing& q,const Act& a); bool Sits(const Weet::Thing& q,const Act& a,int k,double clock,Seat& s); void Show(const Game& g,Regie& r,const Weet::Thing& q,Act* a,Scene& s); }
namespace
{
using Kind=Weet::Kind; using Thing=Weet::Thing; using Gift=Regie::Gift;
double Bump(double t) { return t<=0. || t>=1.?0.:std::sin(t*Pi); }
double Hop(double t,double each) { return std::abs(std::sin(t/each*Pi)); }
double Mix(double a,double b,double t) { return a+(b-a)*t; }
double Dice(int k,int n) { uint32_t s=uint32_t(k+1)*2654435761u+uint32_t(n)*40503u; s^=s>>15; s*=2246822519u; s^=s>>13; s*=3266489917u; s^=s>>16; return double(s>>8)/16777216.; }
V At(const Thing& q,double ahead,double right,double up=0.) { const double c=std::cos(q.yaw),s=std::sin(q.yaw); return {q.x+ahead*c-right*s,q.y+ahead*s+right*c,q.z+up}; }
double Off(const Pose& p,const V& v) { return std::hypot(p.x-v.x,p.y-v.y); }
double Off(const Pose& p,const Thing& q) { return std::hypot(p.x-q.x,p.y-q.y); }
const Thing* Of(const Regie& r,const Act& a) { const int k=int(a.seed)-1; return r.weet && k>=0 && k<int(r.weet->things.size())?&r.weet->things[size_t(k)]:nullptr; }
struct Close { int who=-1; double d=1.e9; Body b; };
Close Nearby(const Game& g,double x,double y) { Close c; for(int k=0;k<Most;k++) { const Body b=Who(g,k); if(!b.here) continue; const double d=std::hypot(b.x-x,b.y-y); if(d<c.d) { c.d=d; c.who=k; c.b=b; } } return c; }
double To(double x,double y,const Close& c,double yaw) { return c.who>=0 && c.d<40.?std::atan2(c.b.y-y,c.b.x-x):yaw; }
int Taps(Act& a) { const int n=a.beats-int(std::floor(a.v[9]+.5)); a.v[9]=a.beats; return n>0 && n<60?n:0; }
double Since(const Regie& r,const Act* a) { return a?r.clock-a->beaten:99.; }
bool Mine(const Game& g,const Regie& r,const Thing& q,double within=60.) { const Body b=Who(g,r.self); return std::hypot(b.x-q.x,b.y-q.y)<within; }
constexpr uint32_t Bright[7]={0xff4a5au,0xffb02eu,0xffe23au,0x5ad05au,0x3aa8ffu,0x9a5ae8u,0xff86c0u};
}
Prop& Doll(Scene& s,double x,double y,double z,double yaw,double size,int who,double key,double lean)
{
    const auto part=[&](Model m,uint32_t tint) -> Prop& { Prop& p=s.Put(m,x,y,z,yaw,size); p.tint=tint; p.roll=lean; return p; };
    part(Model::DollLegs,Wears(3,who)); part(Model::DollHead,Wears(0,who)); part(Model::DollCap,Wears(4,who));
    // The key turns in the middle of his back.
    const double up=.27*size,c=std::cos(yaw),n=std::sin(yaw); Prop& k=s.Put(Model::Key,x-.13*size*c+up*std::sin(lean)*n,y-.13*size*n-up*std::sin(lean)*c,z+up*std::cos(lean),yaw+Pi,size); k.roll=key;
    return part(Model::DollCoat,Wears(2,who));
}

// ================================================================ the wall
namespace wall
{
enum : int { Rests, Paints, Proud }; constexpr double Long=27.;
void Run(Regie& r,Act& a)
{
    const double t=r.T(a);
    if(a.phase==Paints) { a.v[0]=std::min(1.,a.v[0]+.045*Taps(a)); if(t/Long+a.v[0]>=1.) r.Goes(a,Proud); }
    else if(a.phase==Proud) { Taps(a); if(t>9.) r.Goes(a,After); }
}
Can Offer(const Game& g,const Thing& q,const Act& a) { const V f=At(q,2.,0.); const double c=std::cos(q.yaw),s=std::sin(q.yaw),dx=g.Player().x-q.x,dy=g.Player().y-q.y,out=dx*c+dy*s,side=-dx*s+dy*c; (void)f; return a.phase!=Proud && out>.2 && out<3.4 && std::abs(side)<3.?Can{Word::Paint,0}:Can{}; }
void Show(const Game& g,Regie& r,const Thing& q,int k,Act* a,Scene& s)
{
    const int f=a?a->phase:After; const double t=a?r.T(*a):0.,now=r.clock; const Close c=Nearby(g,q.x,q.y); Weet& w=*r.weet; int& hung=w.painted[size_t(q.nth)];
    // The wall, thick enough to walk round.
    s.Put(Model::Wall,q.x,q.y,q.z,q.yaw,1.); for(int i=-2;i<=2;i++) { const V p=At(q,0.,i*1.12); Prop& b=s.Put(Model::Wall,p.x,p.y,p.z-90.,0.,.001); b.round=.5; b.tall=93.; }
    double done=1.; int deed=hung,under=0; if(f==Paints) { done=Clamp01(t/Long+a->v[0]); under=hung; deed=std::max(1,w.deeds); }
    if(f==Proud && r.Cue(*a,0,.02)) { if(w.deeds>0 && Mine(g,r,q)) { hung=w.deeds; w.changed=true; } deed=hung; const V p=At(q,.6,0.,2.6); r.Say(Hear::Fanfare,p.x,p.y,p.z,.8); r.Say(Hear::Confetti,p.x,p.y,p.z); }
    s.murals.push_back({q.nth,At(q,.19,0.,1.86),q.yaw,done,deed,under});
    // The pots of paint, the ladder, and who does it.
    for(int i=0;i<3;i++) { const V p=At(q,.75+.12*(i%2),2.9+.42*i); s.Put(Model::Paint,p.x,p.y,q.z,i*1.3,1.).tint=Bright[(q.nth+i*2)%7]; }
    if(!a) return;
    const int key=300+q.nth;
    if(f==Paints) {
        // Row after row from above, to and fro: the same as the picture shows (MI_Muur).
        const double rows=5.,row=std::min(std::floor(done*rows),rows-1.),u=done*rows-row,x=(int(row)%2?1.-2.*u:2.*u-1.)*2.1,z=1.5-3.*(row+.5)/rows; const V at=At(q,.3,x,1.86+z+.22*std::sin(t*9.)); s.Put(Model::Roller,at.x,at.y,at.z,q.yaw+Pi,1.).tint=Bright[(q.nth+int(done*17.))%7];
        const V l=At(q,1.05,x*.8); s.Put(Model::Ladder,l.x,l.y,q.z,q.yaw+Pi,1.); const double stand=std::max(0.,.95+z*.75); Actor& p=s.Who(Role::Child,key,l.x,l.y,q.z+stand,q.yaw+Pi,Act_::Wave); p.size=1.;
        for(int n=0;n<28;n++) if(r.Cue(*a,n,.6+.93*n)) r.Say(Hear::Brush,at.x,at.y,at.z,.7,n);
        if(r.Beaten(*a)) { r.Say(Hear::Splash,at.x,at.y,at.z,.3); r.Say(Hear::Giggle,l.x,l.y,q.z+2.,.8,1); }
        const V m=At(q,3.6,-2.3); s.Who(Role::Child,key+20,m.x,m.y,Surface(m.x,m.y),q.yaw+Pi,int(now/4.)%2?Act_::Clap:Act_::Point);
    } else if(f==Proud) {
        const V l=At(q,2.6,2.2); s.Who(Role::Child,key,l.x,l.y,Surface(l.x,l.y),t<3.?To(l.x,l.y,c,q.yaw):q.yaw+Pi*.75,t<3.?Act_::Hop:t<6.?Act_::Point:Act_::Cheer);
        for(int i=0;i<2;i++) { const V m=At(q,3.4+i,-2.2+.5*i); s.Who(Role::Child,key+20+i*20,m.x,m.y,Surface(m.x,m.y),i?To(m.x,m.y,c,q.yaw):q.yaw+Pi,i?Act_::Clap:Act_::Cheer); }
        if(r.Cue(*a,1,1.)) r.Say(Hear::Cheer,l.x,l.y,q.z+1.);
        if(r.Cue(*a,2,3.2)) r.Say(Hear::Call,l.x,l.y,q.z+1.,1.,0);
    } else {
        const V l=At(q,1.8,3.); if(c.d<26. && hung>0) s.Who(Role::Child,key,l.x,l.y,Surface(l.x,l.y),To(l.x,l.y,c,q.yaw),c.d<9. && std::fmod(now,9.)<3.5?Act_::Wave:Act_::Stand);
        // Whoever throws paint sees it stay for a while, and run down.
        if(r.Beaten(*a)) { r.Say(Hear::Splash,q.x,q.y,q.z+1.6,.45); r.Say(Hear::Giggle,l.x,l.y,q.z+1.,.8,a->beats); }
        const double b=now-a->beaten; if(b<26.) for(int n=0;n<7 && n<a->beats;n++) { const int i=a->beats-n; const double age=b+n*.6,out=1.-Soft((b-22.)/4.); const V p=At(q,.215+.002*(6-n),(Dice(k,i)-.5)*3.6,1.86+(Dice(k,i+500)-.5)*2.2); Prop& m=s.Put(Model::Splat,p.x,p.y,p.z-.03*std::min(age,8.),q.yaw,Spring(age/.35)*(.55+.5*Dice(k,i+900))*out); m.tint=Bright[i%7]; m.roll=Dice(k,i+77)*6.28; }
    }
}
}

// ================================================================ the statue
namespace statue
{
enum : int { Covered, Falls };
void Run(Regie& r,Act& a) { if(a.phase==Covered) { if(Taps(a)) r.Goes(a,Falls); } else if(a.phase==Falls) { Taps(a); if(r.T(a)>11.) r.Goes(a,After); } }
Can Offer(const Game& g,const Thing& q,const Act& a) { return Off(g.Player(),q)<3.1 && a.phase!=Falls?Can{a.phase==Covered?Word::Pull:Word::Hello,0}:Can{}; }
void Show(const Game& g,Regie& r,const Thing& q,Act* a,Scene& s)
{
    Weet& w=*r.weet; const bool shown=w.statues>>q.nth&1u; const int f=a?a->phase:shown?After:Covered; const double t=a?r.T(*a):0.,now=r.clock; const Close c=Nearby(g,q.x,q.y); const Pose me=g.Real();
    { Prop& p=s.Put(Model::Plinth,q.x,q.y,q.z,q.yaw,1.35); p.round=1.05; p.tall=1.6; }
    const double top=q.z+.92*1.35,pull=f==Falls?Soft(t/1.5):0.;
    if(f==Falls && r.Cue(*a,0,.02)) { if(Mine(g,r,q)) { w.statues|=1u<<q.nth; w.changed=true; } r.Say(Hear::Whoosh,q.x,q.y,q.z+2.,1.2); }
    if(f!=Covered || !a) if(f!=Covered && std::hypot(me.x-q.x,me.y-q.y)<95.) {
        // Of stone, until somebody says hello: then for a moment it is not.
        const double b=Since(r,a); const bool alive=f==After && b<4.6; constexpr Act_ Poses[5]={Act_::Cheer,Act_::Wave,Act_::Point,Act_::Hop,Act_::Clap};
        Actor& m=s.Who(Role::Self,-1,q.x,q.y,top,alive?To(q.x,q.y,c,q.yaw):q.yaw,alive?Act_::Dance:Poses[(q.nth+(a?a->beats:0))%5]); m.size=2.1; m.stone=!alive;
        if(a && r.Beaten(*a)) { r.Say(Hear::Rumble,q.x,q.y,top+1.,.7); r.Say(Hear::Giggle,q.x,q.y,top+2.,1.,2); }
        if(a && f==After && b>4.5 && b<4.9) r.Say(Hear::Pop,q.x,q.y,top+1.5,.8);
        // There is somebody on his head who will not go away.
        const double hz=top+2.1*1.36+(alive?.25*Hop(now,.35):0.),turn=now*.3; if(q.nth==0) s.Put(Model::Duckling,q.x,q.y,hz,turn,.55); else if(q.nth==1) { Prop& p=s.Put(Model::Crown,q.x,q.y,hz-.12,q.yaw,2.2); p.glow=.3; } else if(q.nth==2) { s.Put(Model::Frog,q.x,q.y,hz+.2*Bump(std::fmod(now*.5,3.)),turn,.8); } else { Prop& p=s.Put(Model::Crab,q.x,q.y,hz,turn,.8); p.roll=.1*std::sin(now*6.); }
    }
    if(pull<1. && f!=After) {
        // Under a sheet: it moves a little, as if somebody under it cannot wait.
        const V away=At(q,-6.*pull,0.,.0); Prop& p=s.Put(Model::Sheet,away.x,away.y,top-.3+4.2*pull,q.yaw,1.-.35*pull); p.pitch=1.3*pull; p.squash=1.+.03*std::sin(now*2.)+(c.d<9. && f==Covered?.05*std::sin(now*11.)*(std::fmod(now,3.)<.7):0.); p.tint=Bright[(q.nth*3)%7];
    }
    if(!a) return;
    if(f==Covered || f==Falls) {
        for(int i=0;i<2;i++) { const V p=At(q,2.6,i?2.6:-2.6); s.Who(Role::Drummer,360+i,p.x,p.y,Surface(p.x,p.y),To(p.x,p.y,c,q.yaw),f==Falls?Act_::Cheer:Act_::Stand); }
        for(int i=0;i<4;i++) { const V p=At(q,3.6+.4*(i%2),-4.4+(i/2)*7.4+1.3*(i%2)); s.Who(Role::Child,362+i,p.x,p.y,Surface(p.x,p.y),f==Falls?std::atan2(q.y-p.y,q.x-p.x):To(p.x,p.y,c,q.yaw),f==Falls?(i%2?Act_::Hop:Act_::Clap):c.d<12.?Act_::Point:Act_::Stand); }
        if(f==Covered && c.d<11. && std::fmod(now,6.)<r.step) r.Say(Hear::Drumroll,q.x,q.y,q.z+1.,.6);
    }
    if(f==Falls) {
        if(r.Cue(*a,1,.7)) r.Say(Hear::Fanfare,q.x,q.y,top+2.);
        for(int n=0;n<5;n++) if(r.Cue(*a,3+n,1.+.55*n)) { const V p=At(q,1.5,(n-2)*1.4,3.); r.Say(Hear::Confetti,p.x,p.y,p.z,1.2); }
        if(r.Cue(*a,2,1.5)) r.Say(Hear::Cheer,q.x+2.,q.y,q.z+1.);
        if(r.Cue(*a,9,3.5)) r.Say(Hear::Photo,q.x,q.y,top+1.5);
    }
}
}

// ================================================================ the stall with the dolls
namespace stall
{
void Run(Regie&,Act& a) { Taps(a); }
Can Offer(const Game& g,const Thing& q,const Act&) { return Off(g.Player(),At(q,1.7,0.))<2.1?Can{Word::Wind,0}:Can{}; }
void Show(const Game& g,Regie& r,const Thing& q,Act* a,Scene& s)
{
    const double now=r.clock; const Close c=Nearby(g,q.x,q.y);
    { Prop& p=s.Put(Model::Stall,q.x,q.y,q.z,q.yaw,1.); p.tint=Bright[(q.nth*2+4)%7]; p.round=1.25; p.tall=1.1; }
    // On the counter: he himself, five times, and small ones of what he met.
    const double b=Since(r,a); for(int i=0;i<5;i++) { const V p=At(q,.94,-1.+.5*i,1.06); const bool goes=b<1.2 && a && i==a->beats%5; Doll(s,p.x,p.y,p.z+(goes?1.1*Bump(b/1.2):.03*Hop(now+i*.3,.6)*(c.d<8.)),q.yaw+.25*std::sin(now*1.3+i),.62,r.self,goes?now*14.:now*(c.d<8.?3.:0.)); }
    constexpr Model Small[6]={Model::Saucer,Model::Duck,Model::Lantern,Model::Whale,Model::Star,Model::Drum}; constexpr double Size[6]={.05,.055,.5,.025,.35,.3};
    int n=0; for(int i=0;i<6;i++) if(r.gifts>>i&1u) { const V p=At(q,.66,-1.1+.44*n++,1.78+.02*std::sin(now*2.+i)); s.Put(Small[i],p.x,p.y,p.z,q.yaw+now*.5,Size[i]).glow=.35; }
    const V m=At(q,-.75,0.); if(a || c.d<60.) s.Who(Role::Grown,330+q.nth,m.x,m.y,Surface(m.x,m.y),To(m.x,m.y,c,q.yaw),b<3.?Act_::Cheer:c.d<9.?Act_::Wave:Act_::Stand);
    s.Light(At(q,.4,0.).x,At(q,.4,0.).y,q.z+2.1,0xffd08au,.6*g.weather.Night(),8.);
    if(a && r.Beaten(*a)) { r.Say(Hear::Click,q.x,q.y,q.z+1.2,1.); r.Say(Hear::Squeak,q.x,q.y,q.z+1.2,.8,a->beats); r.Say(Hear::Giggle,m.x,m.y,q.z+1.4,.6); }
}
}

// ================================================================ the gate at home, when he did something great
namespace gate
{
enum : int { Waits, Cheers };
void Run(const Game& g,Regie& r,Act& a) { Taps(a); const double d=r.Nearest(g,a.x,a.y); if(a.phase!=Cheers && d<8.) { if(a.phase!=After || a.v[0]<.5) { a.v[0]=1.; r.Goes(a,Cheers); } } else if(a.phase==Cheers && r.T(a)>7.) r.Goes(a,After); else if(a.phase==After && d>26.) a.v[0]=0.; }
void Show(const Game& g,Regie& r,const Thing& q,Act* a,Scene& s)
{
    const double now=r.clock,t=a?r.T(*a):0.; const Close c=Nearby(g,q.x,q.y); const int f=a?a->phase:After;
    // Two poles with bunches of balloons, a line of flags between them, and children who have been waiting for him.
    for(int i=0;i<2;i++) { const V p=At(q,0.,i?3.6:-3.6); { Prop& m=s.Put(Model::Pole,p.x,p.y,p.z,0.,1.); m.round=.2; m.tall=3.; } for(int n=0;n<5;n++) { const double b=n*1.257+now*.1; Prop& m=s.Put(Model::Balloon,p.x+.42*std::cos(b),p.y+.42*std::sin(b),p.z+3.4+.35*(n%2)+.05*std::sin(now*2.+n),b,.5); m.tint=Bright[(n+i*2)%7]; } }
    for(int n=0;n<9;n++) { const double u=(n+1)/10.; const V p=At(q,0.,-3.6+7.2*u,3.15-2.2*u*(1.-u)); Prop& m=s.Put(Model::Flag,p.x,p.y,p.z,q.yaw+.2*std::sin(now*3.+n),.5); m.tint=Bright[n%7]; }
    for(int i=0;i<4;i++) { const V p=At(q,1.4+.3*i,i%2?2.5:-2.5); s.Who(Role::Child,340+i,p.x,p.y,Surface(p.x,p.y),To(p.x,p.y,c,q.yaw),f==Cheers?(i%2?Act_::Hop:Act_::Cheer):c.d<30.?Act_::Wave:Act_::Stand); }
    if(f==Cheers && a) { for(int n=0;n<6;n++) if(r.Cue(*a,n,.1+.5*n)) { const V p=At(q,.4,(n%3-1)*2.4,3.); r.Say(Hear::Confetti,p.x,p.y,p.z,1.1); } if(r.Cue(*a,8,.1)) r.Say(Hear::Cheer,q.x,q.y,q.z+1.); if(r.Cue(*a,9,.4)) r.Say(Hear::Toot,q.x,q.y,q.z+1.5,1.); (void)t; }
}
}

// ================================================================ the tree that he plants
namespace tree
{
enum : int { Bare, Dug, Seeded, Springs };
constexpr double Tall=6.4; const V Hut{.0,.0,4.5};
constexpr double SlideLong=2.9;
double Big(const Regie& r,const Act* a) { return a && !r.Own(*a)?a->v[0]:r.weet->Size(); }
bool Grown(double big) { return big>.8; }
void Run(const Game& g,Regie& r,Act& a)
{
    const double t=r.T(a); Weet& w=*r.weet; a.v[0]=w.tree>=0.?w.Size():std::max(a.v[0],0.); (void)g;
    switch(a.phase) {
    case Bare: a.v[1]+=Taps(a); if(a.v[1]>=3.) { a.v[1]=0.; r.Goes(a,Dug); } break;
    case Dug: if(Taps(a)) r.Goes(a,Seeded); break;
    case Seeded: a.v[1]+=Taps(a); if(a.v[1]>=2.) { a.v[1]=0.; r.Goes(a,Springs); } break;
    case Springs: Taps(a); if(t>6.5) r.Goes(a,After); break;
    default: if(a.beats!=int(std::floor(a.v[9]+.5))) { if(a.struck>=2) a.v[size_t(2+std::clamp(a.struck-2,0,1))]=r.clock-a.began; Taps(a); } for(int k=0;k<2;k++) if(r.Rider(a,k)<0 && a.v[size_t(2+k)]>0. && r.clock-a.began>a.v[size_t(2+k)]+SlideLong+1.) a.v[size_t(2+k)]=0.; break;
    }
}
Can Offer(const Game& g,const Regie& r,const Thing& q,const Act& a)
{
    if(r.part.seat>=0 && r.part.owner==a.owner && r.part.id==a.id) return a.v[size_t(2+(r.part.seat&1))]>0.?Can{}:r.aboard>2.2?Can{Word::Slide,2+(r.part.seat&1)}:Can{};
    const double d=Off(g.Player(),q); if(a.phase==After && Grown(Big(r,&a)) && Off(g.Player(),At(q,1.7,-.2))<1.25) return {Word::Climb,0};
    if(d>2.9) return {};
    switch(a.phase) { case Bare: return {Word::Dig,0}; case Dug: return {Word::Plant,0}; case Seeded: return {Word::Water,0}; case After: return {Word::Shake,0}; default: return {}; }
}
bool Sits(const Thing& q,const Act& a,int k,double clock,double aboard,Seat& s)
{
    const double slide=a.v[size_t(2+k)]>0.?clock-a.began-a.v[size_t(2+k)]:-1.; const double side=k?.55:-.55;
    if(slide>SlideLong) return false;
    if(slide<0.) {       // up the ladder, and then he sits on the edge with his legs over it
        const double u=Clamp01(aboard/1.7); const V foot=At(q,1.55,side*.4),top=At(q,1.35,side); const double c=Soft((u-.8)/.2);
        s.at={Mix(foot.x,top.x,c),Mix(foot.y,top.y,c),q.z+Hut.z*Soft(u/.85)}; s.ahead=u<.85?V{-std::cos(q.yaw),-std::sin(q.yaw),0.}:V{std::cos(q.yaw),std::sin(q.yaw),0.}; s.back=6.5; s.rise=1.6; s.look={q.x+40.*std::cos(q.yaw),q.y+40.*std::sin(q.yaw),q.z+2.}; s.share=.3; return true;
    }
    // Down the slide beside the hut: round once, and off at the end.
    const double u=slide/SlideLong,e=u*u*(1.6-.6*u),b=q.yaw+1.1+e*4.4,rr=1.9+1.5*Soft(e*1.2); s.at={q.x+rr*std::cos(b),q.y+rr*std::sin(b),q.z+Hut.z*(1.-e)*(1.-.06*std::sin(e*9.))+.12};
    s.ahead={-std::sin(b),std::cos(b),-.35}; s.back=5.4; s.rise=2.2; s.up={.25*std::cos(b+Pi),.25*std::sin(b+Pi),1.}; return true;
}
void Show(const Game& g,Regie& r,const Thing& q,Act* a,Scene& s)
{
    Weet& w=*r.weet; const int f=a?a->phase:w.tree<0.?Bare:After; const double t=a?r.T(*a):99.,now=r.clock,b=Since(r,a); const Close c=Nearby(g,q.x,q.y);
    if(f<=Seeded) {
        s.Put(Model::Mound,q.x,q.y,q.z,q.yaw,1.); if(f==Bare) { const V p=At(q,.1,.75,.12); Prop& m=s.Put(Model::Spade,p.x,p.y,p.z+.35*Bump(b/.5),q.yaw+.4,1.); m.pitch=b<.5?.8*Bump(b/.5):0.; if(a) { const double hole=.25*a->v[1]; if(hole>0.) s.Put(Model::Pit,q.x,q.y,q.z+.16,0.,.45*hole+.05); if(r.Beaten(*a)) r.Say(Hear::Dig,q.x,q.y,q.z+.3,.7,a->beats); } }
        else { s.Put(Model::Pit,q.x,q.y,q.z+.16,0.,.4*(f==Dug?Spring(t/.4):1.-Soft(t/.6))); const V p=At(q,-.2,.95); s.Put(Model::Spade,p.x,p.y,q.z+.1,q.yaw+.4,1.).pitch=.2; }
        if(a && f==Seeded) { const double fall=Bounce(t/.8); if(t<1.2) { Prop& m=s.Put(Model::Star,q.x,q.y,q.z+.25+1.6*fall,now*3.,.18); m.glow=1.; } if(r.Cue(*a,0,.1)) r.Say(Hear::Magic,q.x,q.y,q.z+.5,.5); const V p=At(q,.8,-.5); Prop& m=s.Put(Model::Can,p.x,p.y,q.z+.2+(b<1.1?1.*Bump(b/1.1):0.),q.yaw+Pi*.85,1.); m.pitch=b<1.1?-.9*Bump(b/1.1):0.; if(r.Beaten(*a)) r.Say(Hear::Splash,q.x,q.y,q.z+.4,.4); if(b<1.2) for(int n=0;n<8;n++) { const double u=std::fmod(b*2.+n*.125,1.); s.Put(Model::Jet,q.x+.15*std::cos(n*2.4),q.y+.15*std::sin(n*2.4),q.z+1.1*(1.-u),0.,.14*Bump(b/1.2)); } }
        return;
    }
    double big=Big(r,a); if(f==Springs) {
        if(r.Cue(*a,0,.02) && w.tree<0. && Mine(g,r,q)) { w.tree=0.; w.changed=true; }
        if(r.Cue(*a,1,.4)) r.Say(Hear::Rumble,q.x,q.y,q.z,.5);
        if(r.Cue(*a,2,1.5)) { r.Say(Hear::Magic,q.x,q.y,q.z+1.,1.1); r.Say(Hear::Pop,q.x,q.y,q.z+.5); }
        if(r.Cue(*a,3,2.4)) r.Say(Hear::Chime,q.x,q.y,q.z+1.4,1.);
        big=.16*Spring((t-1.5)/1.2)*(1.+.12*std::sin(t*9.)*std::exp(-std::max(0.,t-1.5)));
    }
    const double shake=b<1.8 && f==After?.09*std::sin(b*17.)*std::exp(-1.6*b):0.,h=Tall*big; const bool small=big<.3;
    s.Put(Model::Mound,q.x,q.y,q.z,q.yaw,.8+.3*big);
    { Prop& p=s.Put(small?Model::Sprout:Model::Tree,q.x,q.y,q.z+.08,q.yaw,small?std::max(.02,big/.3)*1.05:h/Tall); p.roll=shake+.012*std::sin(now*.9); p.pitch=.010*std::sin(now*.7+1.); p.squash=1.+.02*std::sin(now*1.3); if(!small) { p.round=.42*big; p.tall=3.; } }
    // A fruit for every great deed: a small one of what it was. They swing, and each has its own note.
    constexpr int Kinds1=int(Gift::Count); constexpr Model Fruit[Kinds1]={Model::Saucer,Model::Duck,Model::Lantern,Model::Whale,Model::Star,Model::Trumpet,Model::Cap,Model::Balloon,Model::Zed,Model::Moon,Model::EggTop,Model::Mouse,Model::Loco,Model::Spark,Model::Cannon,Model::CloudGlad,Model::Duckling,Model::Frog,Model::Penguin,Model::Snail,Model::Pancake,Model::Bubble,Model::Letter,Model::Fish,Model::Coin,Model::Sheep,Model::Goose,Model::Cake,Model::StarLamp};
    constexpr double Size[Kinds1]={.075,.075,.8,.035,.42,.7,1.1,.55,.6,.34,.6,.9,.32,.8,.24,.26,.7,1.2,.62,.5,.9,.32,1.6,.8,2.2,.5,.5,.16,.3};
    int n=0; for(int i=0;i<int(Gift::Count);i++) if(r.gifts>>i&1u) {
        const int m=n++; const double out=small?.16+.03*(m%3):(1.15+.55*(m%3))*big,an=m*2.399963+q.yaw,z=small?.62*big/.3+.1*(m%2):h*(.50+.055*(m%6)); const double swing=.12*std::sin(now*1.6+m)+3.*shake*std::sin(m*2.);
        const bool falls=a && f==After && b<2.4 && m==a->beats%std::max(1,int(w.Size()*9.)+1); const double drop=falls?Clamp01(b/.8):0.,grow=falls && b>1.?Spring((b-1.6)/.8):1.;
        const double x=q.x+(out+.1*swing)*std::cos(an),y=q.y+(out+.1*swing)*std::sin(an),zz=q.z+z-(falls && b<1.?z*drop*drop:0.); Prop& p=s.Put(Fruit[size_t(i%Kinds1)],x,y,zz-.25*big,now*.5+m,Size[size_t(i%Kinds1)]*(small?.45:1.)*std::max(0.,grow)); p.roll=swing; p.glow=.55;
        if(falls && r.Cue(*a,(a->beats*2)%30,b>.8?0.:1.e9)) r.Say(Hear::Twinkle,x,y,q.z+.3,1.,m);
        if(a && f==After && b<1.6 && int(b*10.)==m && r.clock-a->beaten<1.6 && std::fmod(b*10.,1.)<.35) r.Say(Hear::Tone,x,y,zz,.7,m);
    }
    if(a && f==After && r.Beaten(*a) && a->struck==0) r.Say(Hear::Leaves,q.x,q.y,q.z+h*.6,.6+big,a->beats);
    if(big>.3) s.Light(q.x,q.y,q.z+h*.55,0xffe0a0u,.5*g.weather.Night()*big,7.);
    // Big enough: then there is a hut in it, with a ladder and a slide.
    if(Grown(big)) { Prop& p=s.Put(Model::TreeHouse,q.x,q.y,q.z,q.yaw,1.); p.roll=shake*.3; if(a) for(int k=0;k<2;k++) if(const double u=a->v[size_t(2+k)];u>0. && r.Rider(*a,k)>=0) { const double e=r.clock-a->began-u; if(e<.12 && c.d<30.) { r.Say(Hear::Whoosh,q.x,q.y,q.z+4.,1.); r.Say(Hear::Giggle,q.x,q.y,q.z+4.,1.,2); } } }
}
}

// ================================================================ the book on its stand
namespace book
{
Can Offer(const Game& g,const Thing& q,const Act&) { return Off(g.Player(),q)<2.1?Can{Word::Read,0}:Can{}; }
void Show(const Game& g,Regie& r,const Thing& q,Act*,Scene& s) { Prop& p=s.Put(Model::Lectern,q.x,q.y,q.z,q.yaw,1.); p.round=.35; p.tall=1.1; const Close c=Nearby(g,q.x,q.y); if(c.d<7.) for(int n=0;n<3;n++) { const double u=std::fmod(r.clock*.35+n*.333,1.); s.Put(Model::Spark,q.x+.3*std::sin(n*2.1+u),q.y+.3*std::cos(n*2.1+u),q.z+1.15+.8*u,r.clock,.16*Bump(u)).tint=0xfff0b0u; } }
}

// ================================================================ in the garden: what each great deed brought home
namespace toy
{
constexpr double Flight=30.;
bool Rides(int gift) { return gift==int(Gift::Saucer) || gift==int(Gift::Train); }
void Run(Regie& r,Act& a,const Thing& q)
{
    Taps(a);
    if(Rides(q.nth)) { if(r.Riders(a)==0) a.v[0]=0.; else if(a.v[0]<=0.) a.v[0]=r.clock-a.began; }
}
Can Offer(const Game& g,const Regie& r,const Thing& q,const Act& a)
{
    if(r.part.seat>=0) return {};
    if(q.nth>int(Gift::Giant)) return Off(g.Player(),q)<tuin::Reach1(q.nth)?tuin::Offer(q,a):Can{};
    if(Off(g.Player(),q)>(q.nth==int(Gift::Duckpond)?3.4:2.9)) return {};
    switch(Gift(q.nth)) {
    case Gift::Saucer: return a.v[0]>0.?Can{}:Can{Word::Board,0};
    case Gift::Duckpond: return {Word::Push,1}; case Gift::Lampion: return {Word::Up,1}; case Gift::Shell: return {Word::Hello,1}; case Gift::Stars: return {Word::Look,1}; case Gift::Giant: return {Word::Pull,1};
    default: return {Word::Push,1};
    }
}
bool Sits(const Thing& q,const Act& a,int k,double clock,Seat& s)
{
    if(q.nth!=int(Gift::Saucer)) return tuin::Sits(q,a,k,clock,s);
    // The little ship: up over the house, once round, and back on its legs.
    const double t=a.v[0]>0.?clock-a.began-a.v[0]:0.; if(k>0 || t>Flight) return false;
    const double up=Soft(t/5.)*(1.-Soft((t-Flight+5.5)/5.)),b=2.*Pi*Soft((t-3.)/(Flight-8.)),x0=q.x-HomeX,y0=q.y-HomeY,c=std::cos(b),n=std::sin(b); const auto at=[&](double e) { return V{HomeX+x0*std::cos(e)-y0*std::sin(e),HomeY+x0*std::sin(e)+y0*std::cos(e),0.}; };
    (void)c; (void)n; const V p=at(b),p2=at(b+.02); s.at={p.x,p.y,q.z+1.05+26.*up+.4*std::sin(t*2.)*up}; const double dx=p2.x-p.x,dy=p2.y-p.y,l=std::max(.01,std::hypot(dx,dy)); s.ahead={dx/l,dy/l,0.}; s.look={HomeX,HomeY,q.z+4.}; s.share=.45*up; s.back=9.; s.rise=3.4; return true;
}
void Show(const Game& g,Regie& r,const Thing& q,Act* a,Scene& s)
{
    const double now=r.clock,b=Since(r,a); const Close c=Nearby(g,q.x,q.y); const bool hit=a && r.Beaten(*a);
    switch(Gift(q.nth)) {
    case Gift::Saucer: {
        s.Put(Model::Pad,q.x,q.y,q.z,q.yaw,1.); Seat w; double x=q.x,y=q.y,z=q.z+.25,yaw=q.yaw; const bool flies=a && a->v[0]>0. && Sits(q,*a,0,r.clock,w); if(flies) { x=w.at.x; y=w.at.y; z=w.at.z-.8; yaw=now*1.5; s.hums.push_back({Loop::Hum,{x,y,z},.8,1.1}); if(r.clock-a->began-a->v[0]<.1) r.Say(Hear::Launch,x,y,z,.7); }
        Prop& p=s.Put(Model::Saucer,x,y,z,yaw,.42); p.glow=flies?1.:.35+.25*std::sin(now*2.); if(!flies) { p.round=1.5; p.tall=1.6; const V m=At(q,.2,2.2); s.Put(Model::Pilot,m.x,m.y,Surface(m.x,m.y)+.25*Hop(now,.4)*(c.d<8.),To(m.x,m.y,c,q.yaw),.8); }
        break; }
    case Gift::Duckpond: {
        { Prop& p=s.Put(Model::Pool,q.x,q.y,q.z,q.yaw,1.); p.round=2.; p.tall=.6; } const double u=b<1.6?Bump(b/1.6):0.; Prop& d=s.Put(Model::Duck,q.x,q.y,q.z+.35+.9*u+.03*std::sin(now*2.),q.yaw+now*.15+(b<1.6?2.*Pi*Soft(b/1.6):0.),.16); d.squash=1.-.25*Bump((b-1.6)/.4)+.02*std::sin(now*3.);
        for(int n=0;n<3;n++) { const double e=now*.5+n*2.094; s.Put(Model::Duckling,q.x+1.35*std::cos(e),q.y+1.35*std::sin(e),q.z+.40+.02*std::sin(now*4.+n),e+Pi*.5,.6); }
        if(hit) { r.Say(Hear::Quack,q.x,q.y,q.z+1.,.8,a->beats); r.Say(Hear::Splash,q.x,q.y,q.z+.5,.6); }
        if(a && b>1.5 && b<1.56) r.Say(Hear::Splash,q.x,q.y,q.z+.5,1.);
        break; }
    case Gift::Lampion: {
        // Four poles with lanterns; push, and one more goes up into the air and stays there for a while.
        for(int i=0;i<4;i++) { const double e=q.yaw+Pi*.25+i*Pi*.5; const V p{q.x+1.9*std::cos(e),q.y+1.9*std::sin(e),q.z}; { Prop& m=s.Put(Model::Pole,p.x,p.y,p.z,e,.8); m.round=.14; m.tall=2.4; } Prop& l=s.Put(Model::Lantern,p.x,p.y,p.z+2.2+.04*std::sin(now*1.4+i),now*.2,.8); l.tint=Bright[i]; l.glow=.35+.65*g.weather.Night(); }
        s.Light(q.x,q.y,q.z+2.2,0xffb46au,.9*g.weather.Night(),9.);
        if(a) for(int n=0;n<6 && n<a->beats;n++) { const double e=b+n*2.2; if(e>24.) continue; const int i=a->beats-n; Prop& l=s.Put(Model::Lantern,q.x+1.5*std::sin(i*1.9+e*.2),q.y+1.5*std::cos(i*1.9+e*.2),q.z+1.2+1.3*e,now*.3,.9*Spring(e/.5)*(1.-Soft((e-21.)/3.))); l.tint=Bright[i%7]; l.glow=1.; }
        if(hit) { r.Say(Hear::Whoosh,q.x,q.y,q.z+1.,.7); r.Say(Hear::Twinkle,q.x,q.y,q.z+1.5,.8,a->beats); }
        break; }
    case Gift::Shell: {
        Prop& p=s.Put(Model::Shell,q.x,q.y,q.z,q.yaw,1.); p.round=1.2; p.tall=1.3; p.squash=1.+(b<3.?.08*std::sin(b*8.)*std::exp(-b):.012*std::sin(now*1.5));
        if(hit) { const V m=At(q,.4,0.,1.2); r.Say(Hear::Song,m.x,m.y,m.z,.7,a->beats%4); r.Say(Hear::Blow,m.x,m.y,m.z,.45,a->beats%3==0); }
        if(a && b<9. && b>1.2) { const double u=(b-1.2)/7.8,e=q.yaw+u*5.; Prop& w=s.Put(Model::Calf,q.x+3.4*std::cos(e),q.y+3.4*std::sin(e),q.z+1.8+1.2*Bump(u),e+Pi*.5,.22*Spring(Clamp01(u*5.))*(1.-Soft((u-.88)/.12))); w.glow=.8; }          // and a small one of light swims round him
        break; }
    case Gift::Stars: {
        { Prop& p=s.Put(Model::Scope,q.x,q.y,q.z,q.yaw+Pi,1.); p.round=.6; p.tall=1.5; }
        if(c.d<7.) for(int n=0;n<5;n++) { const double u=std::fmod(now*.3+n*.2,1.); s.Put(Model::Spark,q.x+.5*std::cos(n*1.26+now*.3),q.y+.5*std::sin(n*1.26+now*.3),q.z+1.8+1.2*u,now,.2*Bump(u)); }
        if(a && b<14.) { const V eye=At(q,0.,0.,2.); Heaven(r.sky.empty()?0:r.sky[size_t(a->beats)%r.sky.size()],eye.x,eye.y,eye.z,q.yaw+Pi,b*3.5,1.-Soft((b-12.)/2.),s,120.,30.,.5); }
        if(hit) { r.Say(Hear::Click,q.x,q.y,q.z+1.4,1.); r.Say(Hear::Twinkle,q.x,q.y,q.z+2.,1.2,a->beats); }
        break; }
    case Gift::Giant: {
        // A balloon of himself on a line: pull, and he bounces.
        const double u=b<2.5?std::exp(-1.4*b)*std::cos(b*9.):0.,z=q.z+3.1-1.5*(b<2.5?std::abs(u):0.)+.15*std::sin(now*.9); s.Put(Model::Mound,q.x,q.y,q.z,0.,.4);
        Actor& m=s.Who(Role::Self,-1,q.x+.4*std::sin(now*.5),q.y+.4*std::cos(now*.4),z,To(q.x,q.y,c,q.yaw),b<4.?Act_::Dance:Act_::Wave); m.size=2.6; const double dz=z-q.z-.1; Prop& l=s.Put(Model::Rope,q.x,q.y,q.z+.1,0.,.3); l.pitch=Pi*.5; l.wide=dz/.3;
        if(hit) { r.Say(Hear::Squeak,q.x,q.y,z+1.,1.2,a->beats); r.Say(Hear::Giggle,q.x,q.y,z+2.,1.,2); }
        break; }
    default: tuin::Show(g,r,q,a,s); break;
    }
}
}

// ================================================================ all of them
void Run(Game& g,Regie& r,Act& a,double)
{
    const Thing* q=Of(r,a); if(!q) { r.Ends(a); return; }
    switch(q->kind) { case Kind::Wall: wall::Run(r,a); break; case Kind::Statue: statue::Run(r,a); break; case Kind::Stall: stall::Run(r,a); break; case Kind::Gate: gate::Run(g,r,a); break; case Kind::Tree: tree::Run(g,r,a); break; case Kind::Toy: toy::Run(r,a,*q); break; default: Taps(a); break; }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    const Thing* q=Of(r,a); if(!q || g.active!=Foot || g.Aloft()) return {};
    if(r.part.seat<0 && std::abs(g.Player().z-q->z)>3.) return {};
    switch(q->kind) { case Kind::Wall: return wall::Offer(g,*q,a); case Kind::Statue: return statue::Offer(g,*q,a); case Kind::Stall: return stall::Offer(g,*q,a); case Kind::Tree: return tree::Offer(g,r,*q,a); case Kind::Book: return book::Offer(g,*q,a); case Kind::Toy: return toy::Offer(g,r,*q,a); default: return {}; }
}
void Does(Game& g,Regie& r,Act& a,Can c)
{
    const Thing* q=Of(r,a); if(!q) return;
    if(c.word==Word::Climb || c.word==Word::Board) { r.Board(g,a); return; }
    if(c.word==Word::Read) { if(r.geheim) r.geheim->Browse(); r.Say(Hear::Click,q->x,q->y,q->z+1.); return; }
    if(q->kind==Kind::Stall && r.weet) r.weet->Wind(r.clock);
    r.Tap(g,a,c.n);
}
bool Sits(const Game& g,const Act& a,int k,double clock,Seat& s)
{
    const Thing* q=Of(g.regie,a); if(!q) return false;
    if(q->kind==Kind::Tree) return a.phase==After && k<2 && tree::Sits(*q,a,k,clock,g.regie.part.owner==a.owner && g.regie.part.seat==k?g.regie.aboard:9.,s);
    return q->kind==Kind::Toy && toy::Rides(q->nth) && toy::Sits(*q,a,k,clock,s);
}
bool Wants(const Game&,const Regie& r,const Act& a,int,Goal& to)
{
    const Thing* q=Of(r,a); if(!q) return false;
    switch(q->kind) {
    case Kind::Wall: { const V p=At(*q,2.2,0.); to={p.x,p.y,1.4}; return a.phase!=wall::Proud; }
    case Kind::Statue: { const V p=At(*q,2.4,0.); to={p.x,p.y,.6}; return a.phase==statue::Covered; }
    case Kind::Tree: { const V p=At(*q,1.7,-.2); to={p.x,p.y,.8}; return true; }
    case Kind::Stall: { const V p=At(*q,1.7,0.); to={p.x,p.y,1.6}; return true; }
    case Kind::Toy: { const V p=At(*q,2.3,0.); to={p.x,p.y,.5}; return true; }
    default: return false;
    }
}
void Show(const Game& g,Regie& r,int k,Act* a,Scene& s)
{
    const Thing& q=r.weet->things[size_t(k)]; if(!q.here) return;
    switch(q.kind) { case Kind::Wall: wall::Show(g,r,q,k,a,s); break; case Kind::Statue: statue::Show(g,r,q,a,s); break; case Kind::Stall: stall::Show(g,r,q,a,s); break; case Kind::Gate: gate::Show(g,r,q,a,s); break; case Kind::Tree: tree::Show(g,r,q,a,s); break; case Kind::Book: book::Show(g,r,q,a,s); break; case Kind::Toy: toy::Show(g,r,q,a,s); break; default: break; }
}
}
