// Something to be a hero for: seven small stories of the hidden director in which somebody needs a hand. A kitten that sails off under a balloon, a tram
// that will not stop, a bridge that sags, an elephant full of air above the roofs, a kite on a high roof, a whale with a net round its tail, a clown on a
// tower that wobbles. Every one of them can be done with every suit (come near in the air, or the net or the rope: Scene::calls) and just as well without
// one, with the button and his own hands. Nobody is bad, nothing breaks, nothing runs out: whoever does nothing sees it end well by itself.
// Afterwards they cheer, and the next day one of the walls shows what he did (IslandWeet.h).
#include "IslandRegieHulp.h"
#include "IslandHeldKern.h"

namespace island::regie
{
using namespace hulp;
namespace nood
{
// The same five for all: somebody calls, it comes right, they cheer, they go; and Self: nobody came, so it comes right by itself.
enum : int { Calls, Right, Cheers, Goes, Self }; constexpr int Done=20;
struct Times { double right,cheer,goes; };
double Off3(const V& a,const V& b) { return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z); }
bool Suit(const Game& g) { return g.heldpak.pak!=held::Pak::Geen; }
// His suit is there: he himself, in the air or on a wall, within `hand`; or his net or the hook of his rope just now, within `far`.
bool Reaches(const Game& g,const V& p,double hand,double far=3.)
{
    const held::Kern* k=g.heldpak.operator->(); if(!k || !Suit(g)) return false;
    if(k->raakte<.3 && Off3({k->raakt.x,k->raakt.y,k->raakt.z},p)<far) return true;
    if(!g.heldpak.Busy()) return false;                          // on his feet he does it with his hands, as everybody
    const Pose m=g.Real(); return Off3({m.x,m.y,m.z+.9},p)<hand;
}
// On his own feet, for the button; in a suit E lets go of the rope as long as he hangs on it.
bool Feet(const Game& g,const Regie& r) { return Stands(g,r) && !g.heldpak.Busy(); }
void Runs(Regie& r,Act& a,const Times& q,bool ready)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Calls: if(ready) { a.done|=1u<<Done; a.when[size_t(Done)]=r.clock; r.Goes(a,Right); } else if(a.lonely>90. || Idle(r,a)>190.) r.Goes(a,Self); break;
    case Right: if(t>q.right) r.Goes(a,Cheers); break;
    case Cheers: if(t>q.cheer) r.Goes(a,Goes); break;
    case Self: if(t>q.right) r.Goes(a,Goes); break;
    default: if(t>q.goes) r.Ends(a); break;
    }
}
// How far it has come right, 0 to 1, over so many seconds; and how far everybody has gone.
double Well(const Regie& r,const Act& a,double over) { return a.phase==Calls?0.:a.phase==Right || a.phase==Self?Clamp01(r.T(a)/over):1.; }
double Gone(const Regie& r,const Act& a,double from,double over) { return a.phase==Goes?Soft((r.T(a)-from)/over):0.; }
double In(const Regie& r,const Act& a) { return a.phase==Calls?Clamp01(r.T(a)/.9):1.; }
// A line from here to there: a string, a rope, a cable.
Prop& Line(Scene& s,const V& a,const V& b,double thick,uint32_t tint=0xffffffu) { const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,l=std::max(.01,std::hypot(dx,dy,dz)); Prop& p=s.Put(Model::Rope,a.x,a.y,a.z,std::atan2(dy,dx),thick); p.pitch=std::atan2(dz,std::hypot(dx,dy)); p.wide=l/thick; p.tint=tint; return p; }
void Slack(Scene& s,const V& a,const V& b,double sag,int n,double thick,double wave=0.,double now=0.) { V was=a; for(int k=1;k<=n;k++) { const double u=double(k)/n,m=4.*u*(1.-u); const V p{Mix(a.x,b.x,u)+wave*m*std::sin(now*1.7+u*3.),Mix(a.y,b.y,u)+wave*m*std::cos(now*1.4+u*4.),Mix(a.z,b.z,u)-sag*m}; Line(s,was,p,thick); was=p; } }
// Somebody calls. In the evening his star stands on the clouds above the place, by day two lights climb up from it now and then, for whoever is not there
// yet. `top` is where it is to be done: there his net and his rope may aim.
void Call(const Game& g,Regie& r,Act& a,Scene& s,const V& top)
{
    if(a.phase!=Calls) { if(Evening(g) && a.phase==Right && r.T(a)<2.5) Beacon(g,s,a.x,a.y,a.z,r.clock,1.-Soft(r.T(a)/2.5)); return; }
    s.calls.push_back(top); const Pose me=g.Real(); const double t=r.T(a),far=std::hypot(me.x-a.x,me.y-a.y);
    if(Evening(g)) Beacon(g,s,a.x,a.y,a.z,r.clock,Soft((t-.6)/2.2));
    const double each=std::fmod(t,7.),up=each/1.7; if(far>22. && each<2.6) for(int k=0;k<2;k++) {
        const double u=Clamp01(up-.18*k),b=a.yaw+k*Pi+u*2.2,z=a.z+2.+30.*(1.-(1.-u)*(1.-u)),fade=1.-Soft((each-1.8)/.8); Prop& p=s.Put(Model::Star,a.x+(1.+.8*u)*std::cos(b),a.y+(1.+.8*u)*std::sin(b),z,r.clock*5.,(.5+.9*u)*fade); p.glow=1.; p.tint=k?0x7fd8ffu:0xffe27au; }
    if(const int n=int(t/7.);Beat(r,t,7.)) { if(far>12.) r.Say(Hear::Launch,a.x,a.y,a.z+3.,.55,n); r.Say(Hear::Call,a.x,a.y,a.z+1.4,.8,n); }
}
// Whoever stood there and cheers: one shows the drawing that he made of him.
void Crowd(const Game& g,Regie& r,Act& a,Scene& s,int n,double wide,double from,const V& look)
{
    const double now=r.clock,t=r.T(a),gone=Gone(r,a,1.5,4.5);
    for(int k=0;k<n;k++) {
        const double b=from+(k-.5*(n-1))*.62; const V p=Off(a.x,a.y,b,wide+.4*(k%2)+9.*gone); const bool hop=a.phase==Cheers,call=a.phase==Calls; const double z=Surface(p.x,p.y)+(hop?.26*Hop(now+k*.21,.52):0.);
        const double yaw=gone>.02?b:std::atan2(look.y-p.y,look.x-p.x); if(gone>.98) continue;
        s.Who(k%3==1?Role::Grown:Role::Child,10+k,p.x,p.y,z,yaw,gone>.02?Act_::Walk:hop?(k%2?Act_::Cheer:Act_::Clap):call?(k==0?Act_::Point:k%2?Act_::Wave:Act_::Hop):Act_::Clap).size=In(r,a);
        if(k==0 && a.phase>=Cheers && a.phase!=Self && gone<.02 && t>.6) { const V h=Off(p.x,p.y,yaw,.34); Prop& d=s.Put(Model::Drawing,h.x,h.y,z+1.25,yaw,.8*Spring((t-(a.phase==Cheers?.6:-9.))/.7)); d.roll=.10*std::sin(now*6.); }
    }
    if(a.phase==Cheers) { if(r.Cue(a,20,.05)) { r.Say(Hear::Cheer,look.x,look.y,a.z+1.6,1.2); r.Say(Hear::Confetti,look.x,look.y,a.z+3.4,1.5); r.Say(Hear::Fanfare,look.x,look.y,a.z+2.,.8); } if(r.Cue(a,21,2.6)) r.Say(Hear::Confetti,look.x,look.y,a.z+3.,1.2); Brings(g,r,a,22,Regie::Gift::Hero,.4); }
    if(a.phase==Goes && r.Cue(a,20,.5)) r.Say(Hear::Goodbye,look.x,look.y,a.z+1.4,.7);
}
// A place for one of these. Whoever flies does not have to be able to walk there.
bool Place(const Game& g,Regie& r,Act& a,double radius,double bend,double open,int tries=22)
{
    if(!Fair(g)) return false;
    const Range q=Reach(g,r); double z=0.; int n=0; const bool walks=g.active==Foot && !g.Swimming() && !g.heldpak.Busy();
    return Seek(g,r,q.near,q.far,tries,[&](double x,double y,double way) {
        const bool easy=walks && n++<tries*2/3; if(!Flat(g,x,y,radius,bend,z) || OnWay(g,x,y,radius+1.) || !Roomy(g,x,y,radius+2.) || !Sees(g,x,y,z+2.) || !Open(g,x,y,open)) return false;
        if(easy && !Straight(g,x,y,radius+.6)) return false;
        a.x=x; a.y=y; a.z=z; a.yaw=way+Pi; return true; });
}
double Toward(const Game& g,const Regie& r,const Act& a) { (void)r; const Pose p=g.Real(); return std::atan2(p.y-a.y,p.x-a.x); }

// ================================================================ the kitten under the balloon
namespace kitten
{
constexpr Times Q{5.2,10.,7.}; constexpr double Low=1.05;
// v[0]: how high the basket hangs, v[1]: how far it is pulled down.
bool Fits(const Game& g,Regie& r,Act& a) { if(!Place(g,r,a,2.6,.8,7.)) return false; a.v[0]=9.+4.*r.Luck(); return true; }
double High(const Regie& r,const Act& a) { const double t=r.T(a),hung=std::max(Low,a.v[0]-a.v[1]); if(a.phase==Calls) return hung*Soft(t/2.4)+.22*std::sin(r.clock*.9); return Mix(hung,Low-.72,Soft(t/2.6))*(a.phase==Right || a.phase==Self?1.:0.)+(a.phase>=Cheers && a.phase!=Self?Low-.72:0.); }
V Basket(const Regie& r,const Act& a) { const double h=High(r,a),w=.5*Clamp01(h/6.); return {a.x+w*std::sin(r.clock*.5),a.y+w*std::cos(r.clock*.37),a.z+h}; }
void Run(Game&,Regie& r,Act& a,double dt)
{
    const int n=Taps(a); if(a.phase==Calls) { a.v[1]=std::min(a.v[0]-Low,a.v[1]+1.15*n); if(Since(r,a)>2.5) a.v[1]=std::max(0.,a.v[1]-.22*dt); }
    Runs(r,a,Q,a.Has(0) || a.v[1]>=a.v[0]-Low-.05);
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Calls && r.T(a)>1.5 && Feet(g,r) && Away(g.Player(),a.x,a.y)<2.8?Can{Word::Pull,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); r.Say(Hear::Heave,a.x,a.y,a.z+1.4,.8,a.beats); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,1.6}; return a.phase==Calls; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=In(r,a),b=Since(r,a); V m=Basket(r,a); const double from=a.yaw+.5; const V kid=From(a,2.3,1.); const bool well=a.phase!=Calls;
    if(a.phase==Calls && Reaches(g,{m.x,m.y,m.z+.8},3.6)) r.Deed(g,a,0);
    if(!well && b<.5) m.z-=.18*Bump(b/.5);
    // The balloon: once she is out of it, up and away.
    const double away=(a.phase==Right || a.phase==Self)?Clamp01((t-3.6)/9.):a.phase==Cheers?Clamp01((t+Q.right-3.6)/9.):a.phase==Goes?1.:0.; const V top{m.x,m.y,m.z+60.*away*away};
    if(away<1.) { Prop& p=s.Put(Model::Balloon,top.x,top.y,top.z+2.5,now*.1,3.2*in); p.tint=0xff5f7au; p.glow=.1+.3*g.weather.Night(); Prop& q=s.Put(Model::Basket,top.x,top.y,top.z,.3*std::sin(now*.4),in); q.roll=.07*std::sin(now*1.1); q.pitch=.06*std::cos(now*.9);
        for(int k=0;k<4;k++) { const V e=Off(top.x,top.y,k*Pi*.5+.78,.42); Line(s,{e.x,e.y,top.z+.52},{top.x,top.y,top.z+1.75},.16); }
        if(a.phase==Calls) Slack(s,{top.x,top.y,top.z+.05},{a.x+.25*std::sin(now*.8),a.y+.2*std::cos(now*.7),a.z+Mix(1.15,.35,Clamp01(a.v[1]/a.v[0]))},.0,6,.34,.16,now); }
    // She looks over the edge; and with one leap into the arms of the child that called.
    const double leap=well?Clamp01((t-(a.phase>=Cheers && a.phase!=Self?-9.:2.7))/.8):0.,gone=Gone(r,a,1.5,4.5); const V arms=Off(kid.x,kid.y,std::atan2(a.y-kid.y,a.x-kid.x),.34); const double lap=Surface(kid.x,kid.y)+.98+(a.phase==Cheers?.26*Hop(now+.0,.52):0.);
    { V p{Mix(top.x,arms.x,leap),Mix(top.y,arms.y,leap),Mix(m.z+.36+.10*std::max(0.,std::sin(now*2.3)),lap,leap)+1.3*Bump(leap)}; if(gone>.02) { const V e=Off(kid.x,kid.y,from,9.*gone); p.x=e.x; p.y=e.y; } if(gone<.98) { Prop& c=s.Put(Model::Kitten,p.x,p.y,p.z,leap>0.?To(p.x,p.y,Nearby(g,a.x,a.y),a.yaw):To(p.x,p.y,Nearby(g,a.x,a.y),now*.4),in); c.roll=.12*std::sin(now*3.)*(1.-leap); c.squash=1.+.04*std::sin(now*5.); } }
    { const double yaw=gone>.02?from:std::atan2(a.y-kid.y,a.x-kid.x); const V e=Off(kid.x,kid.y,from,9.*gone); if(gone<.98) s.Who(Role::Child,3,e.x,e.y,Surface(e.x,e.y)+(a.phase==Cheers?.26*Hop(now,.52):0.),yaw,gone>.02?Act_::Walk:a.phase==Calls?(std::fmod(t,5.)<2.5?Act_::Point:Act_::Hop):Act_::Talk).size=in; }
    if(a.phase==Calls) { if(t>1. && Beat(r,t,3.4)) r.Say(Hear::Meow,m.x,m.y,m.z+.5,1.,int(t/3.4)); }
    if((a.phase==Right || a.phase==Self) && r.Cue(a,1,2.7)) { r.Say(Hear::Whoosh,m.x,m.y,m.z+.6,.6); r.Say(Hear::Meow,m.x,m.y,m.z+.6,.8,1); } if((a.phase==Right || a.phase==Self) && r.Cue(a,2,3.6)) { r.Say(Hear::Twinkle,arms.x,arms.y,lap,1.); r.Say(Hear::Giggle,kid.x,kid.y,lap,1.); }
    Crowd(g,r,a,s,3,4.6,a.yaw-.9,{a.x,a.y,0.}); Call(g,r,a,s,{m.x,m.y,m.z+.8});
}
}

// ================================================================ the tram that will not stop
namespace tram
{
// v[0]: the round it runs in, v[1]: how far round it is, v[2]: how fast it goes (m/s), v[3]: pulls at the brake.
constexpr Times Q{3.4,10.,9.}; constexpr double Fast=8.6; constexpr int Notches=4,Each=3; constexpr double Leverout=2.5;
V Rail(const Act& a,double b) { const V p=Off(a.x,a.y,b,a.v[0]); return {p.x,p.y,Surface(p.x,p.y)}; }
int Slowed(const Act& a) { return std::min(Notches,a.Count(0,Notches)+int(a.v[3]+.01)/Each); }
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g)) return false;
    const Range q=Reach(g,r); a.v[0]=7.6+1.6*r.Luck(); const bool walks=g.active==Foot && !g.heldpak.Busy();
    return Seek(g,r,q.near+3.,q.far+4.,22,[&](double x,double y,double way) {
        a.x=x; a.y=y; a.z=Surface(x,y); a.yaw=way+Pi; double was=Rail(a,0.).z; if(!Dry(x,y) || Reserved(x,y) || !Sees(g,x,y,a.z+2.)) return false;
        for(double b=0.;b<2.*Pi+.05;b+=1.4/a.v[0]) { const V p=Rail(a,b); if(!Dry(p.x,p.y) || std::abs(p.z-was)>.55 || g.Obstructed(p.x,p.y,p.z+.2,1.1,2.6) || g.crash.Post(Pose{1.e6,1.e6},p.x,p.y,p.z+.1,1.) || !Open(g,p.x,p.y,3.) || std::abs(g.Floor(p.x,p.y,p.z+10.)-p.z)>.3 || OnWay(g,p.x,p.y,1.4) || !Roomy(g,p.x,p.y,2.)) return false; was=p.z; }
        const V l=Off(x,y,a.yaw,a.v[0]+Leverout); if(!Free(g,l.x,l.y,.6)) return false;
        if(walks && !Walks(g,g.Player().x,g.Player().y,l.x+1.2*std::cos(a.yaw),l.y+1.2*std::sin(a.yaw))) return false;
        a.v[1]=a.yaw+Pi; a.v[2]=Fast; return true; });
}
struct Car { V at; double yaw,pitch; };
Car Now(const Act& a,double back=0.) { const double b=a.v[1]-back/a.v[0]; const V p=Rail(a,b+1.1/a.v[0]),q=Rail(a,b-1.1/a.v[0]); return {{.5*(p.x+q.x),.5*(p.y+q.y),.5*(p.z+q.z)},std::atan2(p.y-q.y,p.x-q.x),std::atan2(p.z-q.z,2.2)}; }
void Run(Game&,Regie& r,Act& a,double dt)
{
    const int n=Taps(a); if(a.phase==Calls) a.v[3]=std::min(double(Notches*Each),a.v[3]+n);
    const double want=a.phase==Calls?Fast*(1.-double(Slowed(a))/Notches):a.phase==Self?std::max(0.,Fast*(1.-r.T(a)/2.6)):a.phase==Goes?1.5*Soft(r.T(a)-1.5):0.;
    a.v[2]+=std::clamp(want-a.v[2],-3.4*dt,2.*dt); a.v[1]+=a.v[2]*dt/a.v[0];
    Runs(r,a,Q,Slowed(a)>=Notches && a.v[2]<.35);
}
V Lever(const Act& a) { return Off(a.x,a.y,a.yaw,a.v[0]+Leverout); }
Can Offer(const Game& g,const Regie& r,const Act& a) { const V l=Lever(a); return a.phase==Calls && Slowed(a)<Notches && Feet(g,r) && Away(g.Player(),l.x,l.y)<2.6?Can{Word::Pull,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); const V l=Lever(a); r.Say(Hear::Creak,l.x,l.y,a.z+1.,.9,a.beats); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { const V l=Off(a.x,a.y,a.yaw,a.v[0]+Leverout+1.); to={l.x,l.y,1.2}; return a.phase==Calls; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=In(r,a),gone=Gone(r,a,3.,4.),go=a.v[2],R=a.v[0]; const Car w=Now(a); const int slow=Slowed(a);
    // His arms round it, his net or his rope on it: every time a quarter slower.
    if(a.phase==Calls && slow<Notches && Reaches(g,{w.at.x,w.at.y,w.at.z+1.4},4.4,5.)) { double last=a.since; int next=-1; for(int k=0;k<Notches;k++) if(a.Has(k)) last=std::max(last,a.when[size_t(k)]); else if(next<0) next=k; if(next>=0 && now>last+.8) r.Deed(g,a,next); }
    for(int k=0;k<Notches;k++) if(r.Fresh(a,k)) { r.Say(Hear::Squeak,w.at.x,w.at.y,w.at.z+.4,1.3,k); r.Say(Hear::Heave,w.at.x,w.at.y,w.at.z+1.4,1.,k); }
    // The rails are there all round; they roll up at the end.
    const int n=int(std::round(2.*Pi*R)); for(int k=0;k<n;k++) { const double b=k*2.*Pi/n,u=Spring((a.phase==Calls?t-.5*double(k)/n:9.)/.5)*(1.-Soft(gone*2.-double(k)/n)); if(u<.02) continue; const V p=Rail(a,b-.5/R),q=Rail(a,b+.5/R); Prop& m=s.Put(Model::Rail,.5*(p.x+q.x),.5*(p.y+q.y),.5*(p.z+q.z)+.02,std::atan2(q.y-p.y,q.x-p.x),u*1.15); m.pitch=std::atan2(q.z-p.z,std::hypot(q.x-p.x,q.y-p.y)); }
    // It hops over whoever stands on its rails: nobody is ever hit.
    double lift=0.; for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && b.z<w.at.z+2.5) { const double d=std::hypot(b.x-w.at.x,b.y-w.at.y)-b.length*.5-2.2; if(d<3. && go>.6) lift=std::max(lift,Soft(1.-d/3.)*(b.high+1.1)); }
    const double lean=-.13*go/Fast+.05*std::sin(now*9.)*go/Fast,bob=.05*Hop(now*go*.3,.4),z=w.at.z+.06+bob+lift,size=in*(1.-gone);
    if(size>.02) { Prop& p=s.Put(Model::Tram,w.at.x,w.at.y,z,w.yaw,size); p.pitch=w.pitch; p.roll=lean; p.glow=.2+.8*g.weather.Night(); if(go<.3 && lift<.05) { p.round=1.; p.tall=2.8; } }
    const bool out=a.phase==Cheers || a.phase==Goes; for(int k=0;k<3;k++) { const V e=out?Off(w.at.x,w.at.y,w.yaw+Pi*.5*(k%2?-1.:1.),2.+.5*k):Off(w.at.x,w.at.y,w.yaw,1.15-1.15*k,.0); const double u=out?Soft((a.phase==Goes?9.:t)/1.1):0.; const V at=Off(w.at.x,w.at.y,w.yaw,1.15-1.15*k); const double px=Mix(at.x,e.x,u),py=Mix(at.y,e.y,u);
        if(gone<.02 || !out) s.Who(Role::Child,20+k,px,py,out?Surface(px,py)+1.*Bump(u)+(1.-u)*.62+.24*u*Hop(now+k*.2,.5):z+.62,out?std::atan2(a.y-py,a.x-px):w.yaw,out?Act_::Cheer:go>1.?Act_::Cheer:Act_::Wave).size=in*(out?1.-gone:size); }
    if(go>2. && slow>0) for(int k=0;k<4;k++) { const double u=std::fmod(now*3.+k*.25,1.); const V e=Off(w.at.x,w.at.y,w.yaw,-1.2-1.4*u,(k%2?.42:-.42)); s.Put(Model::Spark,e.x,e.y,w.at.z+.12+.5*Bump(u),now,.8*(1.-u)).tint=0xffd060u; }
    // The lever of the brake, with the driver beside it, who cannot do it alone.
    const V l=Lever(a); const double lz=Surface(l.x,l.y),b=Since(r,a),pull=Clamp01(a.v[3]/(Notches*Each)),tip=-.55+1.1*std::max(pull,double(slow)/Notches)+(b<.45?.22*Bump(b/.45):0.); { Prop& p=s.Put(Model::LeverPost,l.x,l.y,lz,a.yaw+Pi*.5,1.35*in*(1.-gone)); p.round=.36; p.tall=1.; Prop& q=s.Put(Model::LeverArm,l.x,l.y,lz+1.0,a.yaw+Pi*.5,1.35*in*(1.-gone)); q.pitch=tip; q.tint=0xff4a5au; q.glow=a.phase==Calls?.4+.4*std::sin(now*5.):0.; }
    { const V d=Off(l.x,l.y,a.yaw+Pi*.5,1.7); if(gone<.95) s.Who(Role::Grown,4,d.x,d.y,Surface(d.x,d.y),a.phase==Calls?std::atan2(w.at.y-d.y,w.at.x-d.x):std::atan2(a.y-d.y,a.x-d.x),a.phase==Calls?(std::fmod(t,6.)<3.?Act_::Wave:Act_::Point):a.phase==Goes?Act_::Wave:Act_::Clap).size=in*(1.-gone); }
    if(const int ring=int(t/.55);a.phase==Calls && go>1. && Beat(r,t,.55)) { if(ring%4<2) r.Say(Hear::Ring,w.at.x,w.at.y,w.at.z+2.4,.6,ring); else r.Say(Hear::Click,w.at.x,w.at.y,w.at.z+.3,.8); }
    if((a.phase==Right || a.phase==Self) && r.Cue(a,1,.1)) { r.Say(Hear::Fizz,w.at.x,w.at.y,w.at.z+.4,1.1); r.Say(Hear::Ring,w.at.x,w.at.y,w.at.z+2.4,.9,0); }
    Crowd(g,r,a,s,3,R+4.2,a.yaw-.55,{w.at.x,w.at.y,0.}); Call(g,r,a,s,{w.at.x,w.at.y,w.at.z+1.6});
}
}

// ================================================================ the bridge that sags
namespace bridge
{
// v[0]: how far it is up again (0 to 1); v[1]: pushes. Has(0): his net or his arms hold it.
constexpr Times Q{15.,9.,7.}; constexpr double Half=4.4,High=2.35,Deep=1.85; constexpr int Planks=11;
bool Fits(const Game& g,Regie& r,Act& a) { if(!Place(g,r,a,7.2,.7,7.5)) return false; a.yaw+=Pi*.5; return true; }
double Sag(const Act& a,double u,double now) { const double m=4.*u*(1.-u); return Deep*(1.-a.v[0])*m+.05*m*std::sin(now*2.2+u*5.); }
V Deck(const Act& a,double u,double now) { const V p=Off(a.x,a.y,a.yaw,(u-.5)*2.*Half); return {p.x,p.y,a.z+High-Sag(a,u,now)}; }
void Run(Game&,Regie& r,Act& a,double dt)
{
    const int n=Taps(a); if(a.phase==Calls) { a.v[1]=std::clamp(a.v[1]+.145*n-(Since(r,a)>2.5?.03*dt:0.),0.,1.); }
    const double want=a.phase!=Calls || a.Has(0)?1.:a.v[1]; a.v[0]+=(want-a.v[0])*(1.-std::exp(-dt*(a.phase==Self?1.2:3.2)));
    Runs(r,a,Q,a.v[0]>.93);
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Calls && Feet(g,r) && Away(g.Player(),a.x,a.y)<3.4?Can{Word::Heave,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); r.Say(Hear::Heave,a.x,a.y,a.z+1.,1.,a.beats); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { const V p=Off(a.x,a.y,a.yaw+Pi*.5,2.); to={p.x,p.y,1.2}; return a.phase==Calls; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=In(r,a),gone=Gone(r,a,3.,3.),size=in*(1.-gone),b=Since(r,a); const V mid=Deck(a,.5,now); if(size<.02) return;
    if(a.phase==Calls && Reaches(g,mid,3.8,4.)) r.Deed(g,a,0);
    if(r.Fresh(a,0)) { r.Say(Hear::Whoosh,mid.x,mid.y,mid.z,1.); r.Say(Hear::Magic,mid.x,mid.y,mid.z,.9); }
    // Two towers of crates with steps behind them, planks between, and a rope to hold on to.
    for(int e=0;e<2;e++) { const double out=e?1.:-1.; for(int k=0;k<3;k++) { const V p=Off(a.x,a.y,a.yaw,out*(Half+.75+1.15*k)); const double h=High-.05-.78*k,pz=Surface(p.x,p.y); Prop& m=s.Put(Model::Crate,p.x,p.y,pz,a.yaw,1.05*size); m.squash=std::max(.2,h/1.13); m.round=.7; m.tall=h; }
        for(int side=0;side<2;side++) { const V p=Off(a.x,a.y,a.yaw,out*(Half+.25),(side?1.:-1.)*.62); Prop& m=s.Put(Model::Pole,p.x,p.y,a.z+High-.05,a.yaw,.30*size); m.tint=0xffffffu; } }
    for(int k=0;k<Planks;k++) { const double u=(k+.5)/Planks; const V p=Deck(a,u,now),q=Deck(a,u+.02,now),o=Deck(a,u-.02,now); Prop& m=s.Put(Model::Plank,p.x,p.y,p.z,a.yaw,size); m.pitch=std::atan2(q.z-o.z,.04*2.*Half); }
    for(int side=0;side<2;side++) { const double w=(side?1.:-1.)*.62; V was{}; for(int k=0;k<=8;k++) { const double u=k/8.; V p=Off(a.x,a.y,a.yaw,(u-.5)*2.*(Half+.25),w); p.z=a.z+High+1.05-.9*Sag(a,u,now)-.12*4.*u*(1.-u); if(k) Line(s,was,p,.42*size); was=p; } }
    { Prop& p=s.Put(Model::Pool,a.x,a.y,a.z-.12,a.yaw,1.15*size); p.squash=.35; p.wide=.9; const V d=Off(a.x,a.y,now*.35,.9); Prop& q=s.Put(Model::Duckling,d.x,d.y,a.z+.12+.03*std::sin(now*2.),now*.35+Pi*.5,1.1*size); q.roll=.06*std::sin(now*2.); }
    // What holds it: his net under it, or the post that he pushed up.
    if(a.Has(0)) { const double u=Spring((now-a.when[0])/.7); Prop& p=s.Put(Model::Net,a.x,a.y,mid.z-.16,a.yaw,2.2*u*size); p.squash=.6+.25*std::sin(now*3.)*std::exp(-2.*(now-a.when[0])); for(int k=0;k<4;k++) { const V e=Off(a.x,a.y,a.yaw,(k%2?1.:-1.)*Half,(k/2?1.:-1.)*.8),f=Off(a.x,a.y,a.yaw,(k%2?1.:-1.)*2.*u,(k/2?1.:-1.)*.7); Line(s,{f.x,f.y,mid.z-.14},{e.x,e.y,a.z+High+.5},.3*size); } }
    else if(a.v[0]>.02) { Prop& p=s.Put(Model::Pole,a.x,a.y,a.z-.1,0.,.55*size); p.squash=std::max(.05,(mid.z-a.z)/(3.99*.55*std::max(.05,size))); }
    // Four who want to go over with a cake: they wait until it is up, and then they walk.
    const bool over=a.phase!=Calls; const double walk=a.phase==Calls?0.:a.phase==Right || a.phase==Self?Clamp01((t-1.2)/(Q.right-2.)):1.; double cx=0.,cy=0.,cz=0.;
    for(int k=0;k<4;k++) {
        const double u=Mix(-.24-.085*k,1.50-.085*k,walk); V p=Off(a.x,a.y,a.yaw,(u-.5)*2.*Half); double z=Surface(p.x,p.y); if(u>=0. && u<=1.) z=Deck(a,u,now).z+.05; else { const double d=(u<0.?-u:u-1.)*2.*Half; z=std::max(z,a.z+High-.05-.78*std::floor(std::max(0.,(d-.18)/1.15))); if(d>3.6) z=Surface(p.x,p.y); }
        const bool goes=over && walk>0. && walk<1.; const double hop=a.phase==Cheers?.24*Hop(now+k*.2,.5):0.; const double yaw=a.phase==Cheers?To(p.x,p.y,Nearby(g,a.x,a.y),a.yaw+Pi*.5):a.yaw;
        const Role who=k==0?Role::Drummer:k==3?Role::Clown:Role::Child; if(gone<.5) s.Who(who,k==0?1:k==3?0:30+k,p.x,p.y,z+hop,yaw,goes?Act_::Walk:a.phase==Cheers?Act_::Cheer:k==1?Act_::Point:k==2?Act_::Hop:Act_::Wave).size=size; if(k==1 || k==2) { cx+=.5*p.x; cy+=.5*p.y; cz+=.5*z; } }
    if(gone<.5) { Prop& p=s.Put(Model::Cake,cx,cy,cz+1.12+.05*std::sin(now*3.),a.yaw,.2*size); p.roll=.10*std::sin(now*2.3)*(over?1.:1.6); }
    if(a.phase==Calls) { if(Beat(r,t,2.8)) r.Say(Hear::Creak,mid.x,mid.y,mid.z,.9,int(t/2.8)); if(r.Beaten(a)) r.Say(Hear::Knock,mid.x,mid.y,mid.z,.8); if(b<.3) s.Put(Model::Smoke,mid.x,mid.y,mid.z-.3,now,.5*Bump(b/.3)); }
    if((a.phase==Right || a.phase==Self) && r.Cue(a,1,1.)) { r.Say(Hear::Drumroll,mid.x,mid.y,mid.z+1.,.8); r.Say(Hear::Toot,mid.x,mid.y,mid.z+1.,.8); }
    Crowd(g,r,a,s,2,6.4,a.yaw-Pi*.5+.5,{a.x,a.y,0.}); Call(g,r,a,s,mid);
}
}

// ================================================================ the elephant full of air
namespace elephant
{
constexpr Times Q{5.,11.,8.}; constexpr int Ropes=3; constexpr double Ring=5.2;
// v[0]: how high he hangs now. Has(k): rope k is fast.
bool Fits(const Game& g,Regie& r,Act& a) { if(!Place(g,r,a,6.4,1.,11.)) return false; a.v[0]=19.; return true; }
double Height(const Act& a) { constexpr double H[4]={17.,11.5,6.,0.}; return H[std::min(3,a.Count(0,Ropes))]; }
V Belly(const Regie& r,const Act& a) { const double w=Clamp01(a.v[0]/12.)*1.7,t=r.clock; return {a.x+w*std::sin(t*.31),a.y+w*std::sin(t*.23+1.),a.z+a.v[0]+.3*w*std::sin(t*.8)}; }
V Peg(const Act& a,int k) { const V p=Off(a.x,a.y,a.yaw+.4+k*2.*Pi/Ropes,Ring); return {p.x,p.y,Surface(p.x,p.y)}; }
void Run(Game&,Regie& r,Act& a,double dt)
{
    Taps(a); const double want=a.phase==Goes?46.*Soft((r.T(a)-1.5)/6.):a.phase==Calls?Height(a):0.; a.v[0]+=std::clamp((want-a.v[0])*(1.-std::exp(-dt*1.5)),-7.*dt,9.*dt);
    Runs(r,a,Q,a.Count(0,Ropes)==Ropes && a.v[0]<.5);
}
int Loose(const Game& g,const Act& a,double* away=nullptr) { int best=-1; double least=1.e9; const Pose p=g.Real(); for(int k=0;k<Ropes;k++) if(!a.Has(k)) { const V e=Peg(a,k); const double d=std::hypot(p.x-e.x,p.y-e.y); if(d<least) { least=d; best=k; } } if(away) *away=least; return best; }
Can Offer(const Game& g,const Regie& r,const Act& a) { double d=0.; const int k=Loose(g,a,&d); return a.phase==Calls && k>=0 && d<2.6 && Feet(g,r)?Can{Word::Pull,k}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can c) { r.Deed(g,a,c.n); const V p=Peg(a,c.n); r.Say(Hear::Heave,p.x,p.y,p.z+1.2,1.,c.n); }
bool Wants(const Game& g,const Regie&,const Act& a,int,Goal& to) { const int k=Loose(g,a); if(a.phase!=Calls || k<0) return false; const V p=Peg(a,k); to={p.x,p.y,1.3}; return true; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=In(r,a),gone=a.phase==Goes?Soft((t-5.5)/2.):0.; const V m=Belly(r,a); const bool down=a.v[0]<1.2;
    if(a.phase==Calls) {
        const int k=Loose(g,a); if(k>=0) { const V p=Peg(a,k); bool on=Reaches(g,{m.x,m.y,m.z+1.6},4.4,5.); for(int n=0;n<=6 && !on;n++) on=Reaches(g,{Mix(p.x,m.x,n/6.),Mix(p.y,m.y,n/6.),Mix(p.z+1.,m.z+.4,n/6.)},2.4,2.4); double last=a.since; for(int n=0;n<Ropes;n++) if(a.Has(n)) last=std::max(last,a.when[size_t(n)]); if(on && now>last+.9) r.Deed(g,a,k); } }
    for(int k=0;k<Ropes;k++) { const V p=Peg(a,k); const double b=a.yaw+.4+k*2.*Pi/Ropes; const V side=Off(m.x,m.y,b,1.25); const bool fast=a.Has(k); if(gone>.9) break;
        if(a.phase==Goes) { Slack(s,{side.x,side.y,m.z+1.},{side.x+.4*std::sin(now+k),side.y+.4*std::cos(now*.8+k),m.z-3.5},0.,3,.36*in,.2,now); continue; }
        const double u=fast?Soft((now-a.when[size_t(k)])/.6):0.; const V end{p.x+(1.-u)*.4*std::sin(now*.7+k),p.y+(1.-u)*.4*std::cos(now*.6+k),p.z+Mix(1.25,.2,u)}; Slack(s,{side.x,side.y,m.z+1.},end,(1.-u)*.6,5,.4*in,(1.-u)*.35,now);
        if(!fast) { Prop& q=s.Put(Model::Grip,end.x,end.y,end.z,now*.6+k,.42*in); q.glow=.3+.3*std::sin(now*4.+k); }
        if(r.Fresh(a,k)) { r.Say(Hear::Knock,p.x,p.y,p.z+.3,1.,k); r.Say(Hear::Toot,m.x,m.y,m.z+1.5,.7,k); r.Say(Hear::Tone,p.x,p.y,p.z+1.,1.,k*2); } }
    double sq=1.; if(a.phase==Right || a.phase==Cheers || a.phase==Self) { const double q=a.phase==Cheers?t+Q.right:t; sq=1.-.30*std::exp(-1.1*q)*std::cos(q*7.); } else sq=1.+.03*std::sin(now*1.7);
    if(gone<.98) { Prop& p=s.Put(Model::Elephant,m.x,m.y,m.z,a.yaw+.35*std::sin(now*.17)*(down?.2:1.),in*(1.-gone)); p.roll=.06*std::sin(now*.6)*(down?.2:1.); p.pitch=.05*std::sin(now*.5+1.); p.squash=sq; p.glow=.05+.25*g.weather.Night(); if(down && a.phase!=Goes) { p.round=1.9; p.tall=3.6; } }
    if(a.phase==Calls && r.Cue(a,1,.6)) r.Say(Hear::Toot,m.x,m.y,m.z+1.5,1.2); if((a.phase==Right || a.phase==Self) && r.Cue(a,1,.15)) { r.Say(Hear::Thud,a.x,a.y,a.z+1.,1.3); r.Say(Hear::Toot,a.x,a.y,a.z+2.4,1.3); }
    if(a.phase==Cheers && Beat(r,t,2.4)) r.Say(Hear::Toot,m.x,m.y,m.z+2.,.7,int(t/2.4)); if(a.phase==Goes && r.Cue(a,1,1.4)) { r.Say(Hear::Whoosh,a.x,a.y,a.z+3.,1.2); r.Say(Hear::Toot,a.x,a.y,a.z+5.,1.); }
    Crowd(g,r,a,s,5,7.6,a.yaw,{a.x,a.y,0.}); Call(g,r,a,s,{m.x,m.y,m.z+1.4});
}
}

// ================================================================ the kite on the roof
namespace kite
{
// v[0..2]: where it hangs, v[3]: how loose it is. a.x, a.y: where its string comes down and the child stands.
constexpr Times Q{4.5,12.,8.}; constexpr int Tugs=6;
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g)) return false;
    const Range q=Reach(g,r); const Pose me=g.Real(); const bool walks=g.active==Foot && !g.Swimming() && !g.heldpak.Busy();
    return Seek(g,r,q.near*.7,q.far*1.2,60,[&](double x,double y,double way) {
        const double land=Surface(x,y); if(!Dry(x,y)) return false; const double top=g.Floor(x,y,land+46.); if(top<land+6. || top>land+44.) return false;
        // Down from the roof towards him: the first free ground at the foot of the wall.
        const double back=std::atan2(me.y-y,me.x-x); for(double d=2.;d<26.;d+=.8) { const V p=Off(x,y,back,d); double z=0.; if(!Free(g,p.x,p.y,1.) || !Flat(g,p.x,p.y,1.6,.5,z) || OnWay(g,p.x,p.y,.4)) continue;
            // His lens has to see it hang, and at the edge nothing sticks out over it.
            const V e=Off(p.x,p.y,back,1.6); if(!Roomy(g,p.x,p.y,3.) || g.Roof(e.x,e.y,z)<z+20. || (walks && !Straight(g,p.x,p.y,1.6))) return false;
            double rim=0.; for(double k=0.;k<d;k+=.4) { const V o=Off(x,y,back,k); if(g.Floor(o.x,o.y,land+46.)>top-1.2) rim=k; } const V w=Off(x,y,back,std::max(0.,rim-.3)); const double zz=g.Floor(w.x,w.y,land+46.); if(zz<z+6. || g.Obstructed(w.x,w.y,zz+.5,.5,1.4)) return false;
            if(!Sees(g,w.x,w.y,zz+1.5)) return false;
            a.x=p.x; a.y=p.y; a.z=z; a.yaw=way+Pi; a.v[0]=w.x; a.v[1]=w.y; a.v[2]=zz+.75; return true; }
        return false; });
}
void Run(Game&,Regie& r,Act& a,double dt) { const int n=Taps(a); if(a.phase==Calls) a.v[3]=std::clamp(a.v[3]+n-(Since(r,a)>3.?.12*dt:0.),0.,double(Tugs)); Runs(r,a,Q,a.Has(0) || a.v[3]>=Tugs-.01); }
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Calls && Feet(g,r) && Away(g.Player(),a.x,a.y)<2.8?Can{Word::Pull,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); r.Say(Hear::Heave,a.x,a.y,a.z+1.4,.8,a.beats); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,1.6}; return a.phase==Calls; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=In(r,a),b=Since(r,a),gone=Gone(r,a,1.5,5.); const V hang{a.v[0],a.v[1],a.v[2]}; if(a.phase==Calls && Reaches(g,hang,3.8)) r.Deed(g,a,0);
    const double fly=a.phase==Calls?0.:a.phase==Right || a.phase==Self?t:a.phase==Cheers?t+Q.right:t+Q.right+Q.cheer,free=Soft(fly/3.2); const V kid=From(a,-1.1,.6), far=Off(kid.x,kid.y,a.yaw,14.*gone);
    // Free: up, and round in the wind above the child, once in a while with a loop.
    const double wide=5.+2.*std::sin(fly*.3),w=fly*.75,z0=a.z+std::max(17.,hang.z-a.z+5.); const V sky{far.x+wide*std::cos(w),far.y+wide*std::sin(w),z0+2.6*std::sin(fly*1.3)}; const double tug=b<.6?std::sin(b*24.)*std::exp(-5.*b):0.;
    const V at{Mix(hang.x,sky.x,free),Mix(hang.y,sky.y,free),Mix(hang.z,sky.z,free)+2.*Bump(free)}; const double yaw=a.phase==Calls?a.yaw+.25*std::sin(now*1.3):Mix(a.yaw,w+Pi*.5,free);
    { Prop& p=s.Put(Model::Kite,at.x,at.y,at.z,yaw,1.25*in); p.pitch=a.phase==Calls?.55+.12*std::sin(now*2.1)+.35*tug:.35+.2*std::sin(fly*1.7); p.roll=a.phase==Calls?.45+.10*std::sin(now*3.3)+.3*tug:.35*std::sin(fly*1.1); p.glow=.1+.3*g.weather.Night(); }
    // Its string, over the edge and down to his hands.
    { const V hand{far.x+.3*std::cos(a.yaw),far.y+.3*std::sin(a.yaw),Surface(far.x,far.y)+1.25}; if(free<.02) { const V low{a.x,a.y,a.z+1.1+.1*std::sin(now)}; Slack(s,at,low,-.0,7,.20*in,.10,now); } else Slack(s,at,hand,1.2,8,.20*in,.15,now); }
    if(gone<.98) s.Who(Role::Child,5,far.x,far.y,Surface(far.x,far.y)+(a.phase==Cheers?.24*Hop(now,.5):0.),gone>.02?a.yaw:std::atan2(at.y-far.y,at.x-far.x),gone>.02?Act_::Walk:a.phase==Calls?(std::fmod(t,5.)<2.6?Act_::Point:Act_::Hop):Act_::Cheer).size=in;
    if(a.phase==Calls && r.Beaten(a)) { r.Say(Hear::Rub,at.x,at.y,at.z,1.,a.beats); r.Say(Hear::Tone,at.x,at.y,at.z,.7,a.beats%8); } if((a.phase==Right || a.phase==Self) && r.Cue(a,1,.05)) { r.Say(Hear::Whoosh,at.x,at.y,at.z,1.2); r.Say(Hear::Twinkle,at.x,at.y,at.z,1.2); }
    Crowd(g,r,a,s,2,3.4,a.yaw-.8,{a.x,a.y,0.}); Call(g,r,a,s,hang);
}
}

// ================================================================ the whale with a net round its tail
namespace tail
{
// a.x, a.y: on the beach, where the end of the net lies. v[0], v[1]: the whale. v[2]: pulls. Has(0..2): the three knots.
constexpr Times Q{8.5,13.,8.}; constexpr int Knots=3,Each=3;
int Off1(const Act& a) { return std::min(Knots,a.Count(0,Knots)+int(a.v[2]+.01)/Each); }
bool Fits(const Game& g,Regie& r,Act& a)
{
    Cove c; if(!Bay(g,r,26.,3.,c)) return false;
    double d=0.; while(d<14. && Terrain(c.sx+d*std::cos(c.out),c.sy+d*std::sin(c.out))>.25) d+=.5;
    if(d>=14.) return false;
    a.x=c.sx+(d-.5)*std::cos(c.out); a.y=c.sy+(d-.5)*std::sin(c.out); const Body me=Who(g,Me(g)); if(std::hypot(a.x-me.x,a.y-me.y)<6.) return false;
    a.z=std::max(.05,Terrain(a.x,a.y)); a.yaw=c.out; const double far=std::min(c.round+16.,std::hypot(c.cx-a.x,c.cy-a.y)); a.v[0]=a.x+far*std::cos(c.out); a.v[1]=a.y+far*std::sin(c.out); return Terrain(a.v[0],a.v[1])<-2.6 && Sees(g,a.v[0],a.v[1],3.);
}
struct At { double x,y,z,yaw,pitch,roll; };
At Whale1(const Regie& r,const Act& a)
{
    const double t=r.T(a),now=r.clock,wave=.2*std::sin(now*.9); At m{a.v[0],a.v[1],-1.1+wave,a.yaw+Pi*.5,-.10+.03*std::sin(now*.7),.03*std::sin(now*.6)};
    if(a.phase==Calls) { m.z-=7.*(1.-Soft(t/3.)); m.pitch-=.05*std::sin(now*2.)*(1.+Off1(a)); return m; }
    const double q=a.phase==Goes?t:0.;
    if(a.phase==Right || a.phase==Self) { m.z-=6.5*Bump(Clamp01((t-1.4)/3.)); const double u=(t-4.)/2.3; if(u>0. && u<1.) { m.z+=10.5*Bump(u); m.pitch=1.15*std::cos(u*Pi); const double s=11.*(u-.5); m.x+=s*std::cos(m.yaw); m.y+=s*std::sin(m.yaw); m.roll=.5*Bump(u); } else if(u>=1.) { const double s=5.5*(1.-Soft((t-6.3)/2.)); m.x+=s*std::cos(m.yaw); m.y+=s*std::sin(m.yaw); m.z-=1.2*Bump((u-1.)/1.); } }
    if(a.phase==Cheers) { m.roll=.35*Bump(Clamp01((t-2.)/3.)); m.pitch=.06*std::sin(now); }
    if(q>1.) { m.pitch=-1.2*Soft((q-1.)/1.8); m.z-=17.*Soft((q-3.4)/3.); m.z+=1.5*Bump((q-1.)/2.4); }
    return m;
}
V Fluke1(const At& m) { return {m.x-7.4*std::cos(m.yaw)*std::cos(m.pitch),m.y-7.4*std::sin(m.yaw)*std::cos(m.pitch),m.z+.3-7.4*std::sin(m.pitch)}; }
void Run(Game&,Regie& r,Act& a,double) { const int n=Taps(a); if(a.phase==Calls) a.v[2]=std::min(double(Knots*Each),a.v[2]+n); Runs(r,a,Q,Off1(a)>=Knots); }
bool Hands1(const Game& g,const Regie& r,const Act& a) { if(g.active!=Foot || r.part.seat>=0 || g.heldpak.Busy()) return false; const V f=Fluke1(Whale1(r,a)); const Pose& p=g.Player(); return Away(p,a.x,a.y)<3.4 || std::hypot(p.x-f.x,p.y-f.y)<4.6; }          // on the beach, or he swam there
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Calls && r.T(a)>2. && Hands1(g,r,a)?Can{Word::Pull,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); const Pose& p=g.Player(); r.Say(Hear::Heave,p.x,p.y,p.z+1.,1.,a.beats); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x+1.2*std::cos(a.yaw+Pi),a.y+1.2*std::sin(a.yaw+Pi),1.4}; return a.phase==Calls; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,b=Since(r,a); const At m=Whale1(r,a); const V f=Fluke1(m); const int off=Off1(a);
    if(a.phase==Calls && off<Knots && t>2. && Reaches(g,{f.x,f.y,f.z+.6},5.,5.)) { double last=a.since; int next=-1; for(int k=0;k<Knots;k++) if(a.Has(k)) last=std::max(last,a.when[size_t(k)]); else if(next<0) next=k; if(next>=0 && now>last+.8) r.Deed(g,a,next); }
    if(a.phase==Goes && t>6.8) { Crowd(g,r,a,s,3,2.8,a.yaw+Pi,{f.x,f.y,0.}); return; }
    { Prop& p=s.Put(Model::Whale,m.x,m.y,m.z,m.yaw,1.); p.pitch=m.pitch; p.roll=m.roll; if(m.z>-3. && m.z<1.) s.Put(Model::Ring,m.x,m.y,.05,now*.1,8.+.6*std::sin(now*1.3)); }
    // The net with its floats, tight round the tail; every knot that goes makes it slip a little further off.
    const double slip=a.phase==Calls?double(off)/Knots:1.; const double pull=(a.phase==Calls?0.:Soft(t/2.4)); const V n{Mix(f.x,a.x,pull)+.5*slip*std::cos(m.yaw+Pi),Mix(f.y,a.y,pull)+.5*slip*std::sin(m.yaw+Pi),Mix(f.z+.2-.5*slip,a.z+.15,pull)};
    if(a.phase<=Cheers || a.phase==Self) { Prop& p=s.Put(Model::Net,n.x,n.y,n.z,m.yaw,(1.9+.5*slip)*(1.-.35*pull)*In(r,a)); p.squash=Mix(1.9,.25,pull)*(1.+.05*std::sin(now*3.));
        Slack(s,{n.x,n.y,std::max(n.z,.2)},{a.x,a.y,a.z+.35+(b<.5?.3*Bump(b/.5):0.)},.0,9,.5,.5*(1.-pull),now); }
    for(int k=0;k<Knots;k++) if(r.Fresh(a,k)) { r.Say(Hear::Pop,f.x,f.y,1.,1.2,k); r.Say(Hear::Splash,f.x,f.y,.2,.8); r.Say(Hear::Tone,f.x,f.y,1.,1.2,2*k); }
    if(a.phase==Calls) { if(r.Beaten(a)) r.Say(Hear::Splash,f.x,f.y,.2,.5); if(t>2. && Beat(r,t,6.)) { r.Say(Hear::Song,m.x,m.y,1.,.9,int(t/6.)); r.Say(Hear::Blow,m.x+4.*std::cos(m.yaw),m.y+4.*std::sin(m.yaw),1.8,.6); } }
    if(a.phase==Right || a.phase==Self) { if(r.Cue(a,1,.1)) { r.Say(Hear::Pop,f.x,f.y,1.,1.6); r.Say(Hear::Magic,f.x,f.y,1.,1.); } if(r.Cue(a,2,4.)) r.Say(Hear::Splash,m.x,m.y,.2,2.2); if(r.Cue(a,3,6.3)) { r.Say(Hear::Splash,m.x,m.y,.2,3.); r.Say(Hear::Song,m.x,m.y,2.,1.2,3); } }
    // Then a fountain with a rainbow in it, high enough to rain on everybody who stands there.
    if(a.phase==Cheers) { const double f1=Soft((t-3.)/1.)*Soft((11.5-t)/1.5); const V h=Off(m.x,m.y,m.yaw,4.6); if(f1>.02) { for(int k=0;k<14;k++) { const double u=std::fmod(now*.8+k/14.,1.),c=k*2.4; const V e=Off(h.x,h.y,c,1.6*u*(1.+.3*(k%3))); s.Put(Model::Jet,e.x,e.y,1.2+8.5*f1*4.*u*(1.-u)*.9,now+k,.55*f1).tint=0xbfe8ffu; } Prop& p=s.Put(Model::Bow,Mix(m.x,a.x,.35),Mix(m.y,a.y,.35),.2,a.yaw+Pi*.5,.5*f1); p.glow=.5; } if(r.Cue(a,1,3.)) { r.Say(Hear::Blow,h.x,h.y,2.,1.6); r.Say(Hear::Twinkle,h.x,h.y,6.,1.2); } }
    if(a.phase==Goes && r.Cue(a,1,1.2)) r.Say(Hear::Song,m.x,m.y,1.,1.,5);
    Crowd(g,r,a,s,3,2.8,a.yaw+Pi,{f.x,f.y,0.}); Call(g,r,a,s,{f.x,f.y,std::max(.9,f.z+.6)});
}
}

// ================================================================ the clown on the tower of crates
namespace tower
{
// v[0]: how still it stands (0 to 1). Has(0): his net is round it, or his arms.
constexpr Times Q{5.5,11.,7.}; constexpr int Crates=7; constexpr double Tall=.95;
bool Fits(const Game& g,Regie& r,Act& a) { return Place(g,r,a,3.2,.6,5.); }
void Run(Game&,Regie& r,Act& a,double dt) { const int n=Taps(a); if(a.phase==Calls) a.v[0]=a.Has(0)?std::min(1.,a.v[0]+1.2*dt):std::clamp(a.v[0]+.13*n-(Since(r,a)>2.5?.03*dt:0.),0.,1.); else if(a.phase==Self) a.v[0]=std::min(1.,a.v[0]+.5*dt); else a.v[0]=1.; Runs(r,a,Q,a.v[0]>=.999); }
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Calls && Feet(g,r) && Away(g.Player(),a.x,a.y)<3.?Can{Word::Push,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); r.Say(Hear::Heave,a.x,a.y,a.z+1.,.9,a.beats); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,1.9}; return a.phase==Calls; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=In(r,a),b=Since(r,a),gone=Gone(r,a,3.,3.),wild=1.-Soft(a.v[0]); double x=a.x,y=a.y,z=a.z; const double way=a.yaw+Pi*.5; const double lean=wild*(.55*std::sin(now*1.25)+.18*std::sin(now*3.1));
    if(a.phase==Calls) for(int k=2;k<=Crates;k+=2) if(Reaches(g,{a.x,a.y,a.z+Tall*k},3.4,3.4)) r.Deed(g,a,0);
    for(int k=0;k<Crates;k++) { const double u=double(k)/(Crates-1),off=2.4*lean*u*u; const V p=Off(a.x,a.y,way,off); const double fall=a.phase==Goes?Soft((t-3.-.2*(Crates-k))/.5):0.; Prop& q=s.Put(Model::Crate,p.x,p.y,z,a.yaw+.5*wild*std::sin(k*2.3)+.08*k*wild,(1.03-.045*k)*in*(1.-fall)); q.roll=-(.30*lean*u); q.tint=Bright[k%7]; if(k<3 && gone<.1) { q.round=.62; q.tall=Tall; } z+=Tall*(1.-.0*u); x=p.x; y=p.y; if(b<.5 && a.phase==Calls && k<4) q.squash=1.-.10*Bump(b/.5); }
    if(a.Has(0) && gone<.9) { const double u=Spring((now-a.when[0])/.7); for(int k=0;k<3;k++) { Prop& p=s.Put(Model::Net,a.x,a.y,a.z+Tall*(1.3+2.*k),a.yaw+k*.5,.95*u*(1.-gone)); p.squash=1.6; } if(r.Fresh(a,0)) { r.Say(Hear::Whoosh,a.x,a.y,a.z+3.,1.); r.Say(Hear::Magic,a.x,a.y,a.z+3.,.8); } }
    // The clown up there with his balloons: he waves his arms, and when it stands he comes down like a feather.
    const double down=a.phase==Calls?0.:a.phase==Right || a.phase==Self?Soft((t-1.2)/3.6):1.; const V foot=From(a,2.4,-.6); const double cx=Mix(x,foot.x,down),cy=Mix(y,foot.y,down),cz=Mix(z+.05,Surface(foot.x,foot.y),down)+(a.phase==Cheers?.24*Hop(now,.5):0.);
    if(gone<.6) { const double yaw=down>.98?To(cx,cy,Nearby(g,a.x,a.y),a.yaw):a.yaw; s.Who(Role::Clown,0,cx,cy,cz,yaw,a.phase==Calls?(wild>.4?Act_::Cheer:Act_::Wave):down<1.?Act_::Wave:Act_::Cheer).size=in; for(int k=0;k<5;k++) { const V e=Off(cx,cy,yaw+k*1.26,.32+.05*k); Prop& p=s.Put(Model::Balloon,e.x,e.y,cz+2.5+.18*(k%3)+.05*std::sin(now*1.6+k),k,.75*in); p.tint=Bright[k]; p.roll=.10*std::sin(now*1.3+k)+.3*lean; p.glow=.1+.25*g.weather.Night(); } }
    if(a.phase==Calls) { if(const int n=int(t/1.9);Beat(r,t,1.9)) r.Say(n%3?Hear::Creak:Hear::Giggle,x,y,z,.8,n); if(r.Beaten(a)) { r.Say(Hear::Knock,a.x,a.y,a.z+1.,1.); r.Say(Hear::Tone,a.x,a.y,a.z+2.,.8,int(a.v[0]*7.)); } }
    if((a.phase==Right || a.phase==Self) && r.Cue(a,1,1.2)) r.Say(Hear::Whoosh,x,y,z,.8); if((a.phase==Right || a.phase==Self) && r.Cue(a,2,4.8)) r.Say(Hear::Honk,foot.x,foot.y,a.z+1.2,.8); if(a.phase==Goes) for(int k=0;k<Crates;k+=2) if(r.Cue(a,2+k,3.+.2*(Crates-k))) r.Say(Hear::Pop,a.x,a.y,a.z+Tall*k,.8,k);
    Crowd(g,r,a,s,4,4.8,a.yaw+.9,{a.x,a.y,0.}); Call(g,r,a,s,{x,y,z-.8});
}
}
}
// Which of all stories are his work, as a hero.
bool Heroic(Story s) { return s>=Story::Kitten && s<=Story::Tower; }
const Script* HeroOf(Story s)
{
    using namespace nood;
    static const Script all[]={
        {Story::Kitten,"poesje",.9,true,120.,kitten::Fits,kitten::Run,kitten::Offer,kitten::Does,kitten::Draw,0,nullptr,kitten::Wants},
        {Story::Tram,"tram",.9,true,120.,tram::Fits,tram::Run,tram::Offer,tram::Does,tram::Draw,0,nullptr,tram::Wants},
        {Story::Bridge,"brug",.9,true,120.,bridge::Fits,bridge::Run,bridge::Offer,bridge::Does,bridge::Draw,0,nullptr,bridge::Wants},
        {Story::Elephant,"olifant",.9,true,120.,elephant::Fits,elephant::Run,elephant::Offer,elephant::Does,elephant::Draw,0,nullptr,elephant::Wants},
        {Story::Kite,"vlieger",.9,true,120.,kite::Fits,kite::Run,kite::Offer,kite::Does,kite::Draw,0,nullptr,kite::Wants},
        {Story::Tail,"netstaart",.9,true,120.,tail::Fits,tail::Run,tail::Offer,tail::Does,tail::Draw,0,nullptr,tail::Wants},
        {Story::Tower,"toren",.9,true,120.,tower::Fits,tower::Run,tower::Offer,tower::Does,tower::Draw,0,nullptr,tower::Wants},
    };
    for(const Script& q:all) if(q.what==s) return &q;
    return nullptr;
}
// His star on the clouds above a place: large, soft, turned to whoever looks up.
void Beacon(const Game& g,Scene& s,double x,double y,double z,double now,double bright)
{
    if(bright<.01) return;
    const Pose me=g.Real(); const double away=std::hypot(me.x-x,me.y-y),yaw=away>1.?std::atan2(me.y-y,me.x-x):0.; const V at=Off(x,y,yaw+Pi,60.); Prop& p=s.Put(Model::Beacon,at.x,at.y,std::max(z,0.)+165.+4.*std::sin(now*.3),yaw,46.*(1.+.02*std::sin(now*1.1))); p.glow=bright*(.85+.15*std::sin(now*1.9)); p.squash=1.;
    Prop& q=s.Put(Model::Beam,x,y,std::max(z,0.)+1.,yaw,1.); q.glow=.35*bright; q.squash=11.; q.tint=0xffe9a8u; q.pitch=std::atan2(60.,165.)*-1.;
}
}
