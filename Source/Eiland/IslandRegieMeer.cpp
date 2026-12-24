// Eleven more stories of the hidden director: the gnome that only moves when nobody looks, the bunch of balloons that takes him up, the giant asleep, the moon
// that fell, the egg, the mice that move house, the train that lays its own rails, the fireflies, the cannon, the sad little cloud and the ducklings from
// the sky. What a script is: IslandRegie.h. What is seen and heard follows from the state and the clock alone, so it is the same on every screen.
#include "IslandRegieHulp.h"
#include "IslandWeet.h"

namespace island::regie
{
using namespace hulp;
namespace
{
using Gift=Regie::Gift;

// ================================================================ the gnome that only moves when nobody looks
namespace gnome
{
enum : int { Sneaks, Caught, Dances, Goes }; constexpr double Leap=.42;
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && g.active==Foot && Spot(g,r,a,1.1,.5,.72) && Straight(g,a.x,a.y,1.1); }      // he has to come all the way to him
bool Watched(const Game& g,const Regie& r,double x,double y)
{
    for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && std::hypot(b.x-x,b.y-y)<70.) { const double eye=k==r.self && r.look<1.e8?r.look:k!=r.self && r.parts[size_t(k)].gaze<1.e8?r.parts[size_t(k)].gaze:b.yaw; if(std::abs(Angle(std::atan2(y-b.y,x-b.x)-eye))<.80) return true; }
    return false;
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a),x=a.x+a.v[0],y=a.y+a.v[1],now=r.clock-a.began; const Close c=Nearby(g,x,y); Taps(a);
    switch(a.phase) {
    case Sneaks: {
        if(a.lonely>40. || Idle(r,a)>170.) { r.Goes(a,Goes); break; }
        const bool seen=Watched(g,r,x,y); if(seen) a.v[6]=now; if(seen && c.d<3.4 && a.v[5]>1.5) { r.Goes(a,Caught); break; }
        if(seen || now-a.v[2]<Leap+.95 || now-a.v[6]<.35 || c.d<2. || c.d>55. || now<3.) break;
        // One leap nearer: straight on, or a little aside when something is in the way. Over the stones of a street only to whoever stands on them.
        const double way=std::atan2(c.b.y-y,c.b.x-x),far=std::min(3.4,std::max(.6,c.d-1.7)); const bool street=OnWay(g,c.b.x,c.b.y,3.); for(int n=0;n<7;n++) { const V p=Off(x,y,way+(n%2?-1.:1.)*.38*((n+1)/2),far); if(!Free(g,p.x,p.y) || (!street && OnWay(g,p.x,p.y,.5)) || !Walks(g,x,y,p.x,p.y)) continue; a.v[3]=a.v[0]; a.v[4]=a.v[1]; a.v[0]=p.x-a.x; a.v[1]=p.y-a.y; a.v[2]=now; a.v[5]+=1.; break; }
        break; }
    case Caught: if(t>2.2) r.Goes(a,Dances); break;
    case Dances: if(t>11.) r.Goes(a,Goes); break;
    default: if(t>2.4) r.Ends(a); break;
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Dances && Stands(g,r) && Away(g.Player(),a.x+a.v[0],a.y+a.v[1])<3.2?Can{Word::Hello,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x+a.v[0],a.y+a.v[1],2.4}; return a.phase>=Caught; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock-a.began,u=Clamp01((now-a.v[2])/Leap); const double x=a.x+Mix(a.v[3],a.v[0],u),y=a.y+Mix(a.v[4],a.v[1],u),z=Mix(Surface(a.x+a.v[3],a.y+a.v[4]),Surface(x,y),u)+.8*Bump(u); const Close c=Nearby(g,x,y); const int n=int(a.v[5]+.5);
    const double face=To(x,y,c,a.yaw); double up=0.,nod=0.,yaw=face,size=.95; const uint32_t coat=0x3f8fe0u,cap=0xe8463cu;
    if(a.phase==Sneaks) { nod=u<1.?0.:n%3==1?.25:n%3==2?-.18:0.; yaw+=n%4==3?Pi*.5:0.; if(n!=a.heard) { a.heard=n; if(n) { r.Say(Hear::Babble,x,y,z+.8,.55,n); r.Say(Hear::Thud,x,y,z,.35); } } }
    else if(a.phase==Caught) { up=.9*Bump(t/.5); size*=1.+.1*Bump(t/.5); if(r.Cue(a,0,.05)) r.Say(Hear::Pop,x,y,z+1.,1.); if(r.Cue(a,1,.6)) r.Say(Hear::Giggle,x,y,z+1.,1.2,1); }
    else if(a.phase==Dances) { up=.5*Hop(t,.42); yaw+=t*3.*Soft(t-1.); if(r.Beaten(a)) r.Say(Hear::Giggle,x,y,z+1.,1.,1); if(Since(r,a)<1.) { up+=.6*Bump(Since(r,a)); nod=2.*Pi*Soft(Since(r,a)); } s.hums.push_back({Loop::Musicbox,{x,y,z+1.},.6,1.2}); if(r.Cue(a,0,1.)) r.Say(Hear::Photo,x,y,z); Brings(g,r,a,3,Gift::Gnome,4.); }
    else { const double q=Clamp01(t/2.); yaw+=q*20.; size*=1.-Soft((q-.3)/.6); up=1.6*Soft(q); if(r.Cue(a,0,.1)) r.Say(Hear::Whoosh,x,y,z+1.,.7); if(r.Cue(a,1,1.7)) r.Say(Hear::Magic,x,y,z+1.6,.6); }
    if(size>.02) secret::Gnome(s,x,y,z,yaw,size,coat,cap,up,nod).round=a.phase<Goes && u>=1.?.28:0.;
    // Every time there is something else about him.
    const V h=Off(x,y,yaw,.3,.28); if(a.phase<=Dances && size>.5) { const double hz=z+up; if(n%5==1) s.Put(Model::Balloon,h.x,h.y,hz+1.5,0.,.4).tint=Bright[n%7]; else if(n%5==2) s.Put(Model::Pancake,x,y,hz+1.18,0.,.8); else if(n%5==3) s.Put(Model::Trumpet,h.x,h.y,hz+.45,yaw,.6); else if(n%5==4) s.Put(Model::Shrub,x,y,hz,0.,.62); }
}
}

// ================================================================ the balloons that take him up
namespace bunch
{
enum : int { Waits, Rides, Goes }; constexpr double Long=54.,High=34.,Wide=30.; constexpr int Many=22;
V Hangs(const Act& a,double t);
bool Fits(const Game& g,Regie& r,Act& a) { if(!Fair(g) || g.weather.wind>.8 || !Spot(g,r,a,3.2,.6,.9)) return false; return Terrain(a.x,a.y)<70. && Clear(g,a,Long,Hangs); }
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false; a.v[0]+=Taps(a);
    if(a.phase==Waits) { if(Aboard(r,a,g,a.x,a.y,130.,left)) r.Goes(a,Rides); else if(left) r.Goes(a,Goes); }
    else if(a.phase==Rides) { if(t>Long || r.Riders(a)==0) r.Goes(a,Goes); }
    else if(t>13.) r.Ends(a);
}
V Hangs(const Act& a,double t) { const double e=Soft(t/12.)*Soft((Long-t)/12.),b=a.yaw+2.*Pi*Soft((t-4.)/(Long-8.)),w=Wide*Soft((t-4.)/12.)*Soft((Long-4.-t)/12.); return {a.x+w*(std::cos(b)-std::cos(a.yaw)),a.y+w*(std::sin(b)-std::sin(a.yaw)),a.z+High*e+.5*std::sin(t*.9)*e}; }
bool Sits(const Game& g,const Act& a,int k,double clock,Seat& q)
{
    if(a.phase>Rides || k>1) return false;
    const double t=a.phase==Rides?clock-a.since:0.; const V p=Hangs(a,t),n=Hangs(a,t+.1); const double yaw=t>5. && t<Long-5.?std::atan2(n.y-p.y,n.x-p.x):a.yaw,floor=std::max({Terrain(p.x,p.y),0.,g.Floor(p.x,p.y,p.z+.6)}),sway=.10*std::sin(clock*1.3);
    const double hit=clock-a.beaten,drop=hit<1.2?-1.1*std::exp(-3.*hit)*std::abs(std::sin(hit*8.)):0.; const V o=Off(p.x,p.y,yaw,0.,k?.55:-.55); q.at={o.x,o.y,std::max(p.z+.55+(t>1.?drop:0.),floor+.55)}; q.ahead={std::cos(yaw),std::sin(yaw),0.}; q.up={sway,0.,1.}; q.back=9.; q.rise=2.6; q.share=0.; return true;
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(r.part.seat>=0 && r.part.owner==a.owner) return a.phase==Rides && r.T(a)>8. && a.v[0]<Many-8 && r.T(a)<Long-10.?Can{Word::Pop,1}:Can{};
    return a.phase==Waits && Stands(g,r) && Away(g.Player(),a.x,a.y)<2.9?Can{Word::Up,0}:Can{};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Pop) r.Tap(g,a,1); else r.Board(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,2.}; return a.phase==Waits; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; V p{a.x,a.y,a.z}; if(a.phase==Rides) p=Hangs(a,t); p.z+=2.; const double in=a.phase==Waits?Spring(t/1.):1.; if(a.phase==Goes) p=Hangs(a,Long); const int gone=int(a.v[0]+.5);
    if(a.phase==Waits) { s.Put(Model::Crate,a.x,a.y,a.z,a.yaw,.7*in).round=.45; if(r.Cue(a,0,.1)) r.Say(Hear::Whoosh,p.x,p.y,p.z+2.); }
    if(a.phase==Rides) { if(r.Cue(a,0,.2)) r.Say(Hear::Cheer,p.x,p.y,p.z); if(r.Beaten(a)) r.Say(Hear::Pop,p.x,p.y,p.z+3.,1.4,gone); s.hums.push_back({Loop::Musicbox,p,.5,1.}); if(r.Cue(a,1,7.)) r.Say(Hear::Photo,p.x,p.y,p.z+1.); }
    for(int n=0;n<Many-gone;n++) {
        const double h=1.-2.*(n+.5)/Many,b=n*2.399963+.1*std::sin(now*.6+n),w=std::sqrt(1.-h*h)*1.45; double x=p.x+w*std::cos(b),y=p.y+w*std::sin(b),z=p.z+2.4+1.15*h+.07*std::sin(now*1.6+n); double size=.62*in;
        if(a.phase==Goes) {      // they let go of each other, and as they rise they make a heart
            const double e=Soft(t/7.),q=2.*Pi*n/Many,hx=16.*std::pow(std::sin(q),3.)*.42,hz=(13.*std::cos(q)-5.*std::cos(2.*q)-2.*std::cos(3.*q)-std::cos(4.*q))*.42; const V o=Off(p.x,p.y,a.yaw+Pi*.5,hx); x=Mix(x,o.x,e); y=Mix(y,o.y,e); z=Mix(z+t*1.2,p.z+12.+hz+t*2.4,e); size*=1.-Soft((t-10.)/3.);
        }
        Prop& q=s.Put(Model::Balloon,x,y,z,b,size); q.tint=Bright[n%7]; q.glow=.12+.25*g.weather.Night();
        if(a.phase!=Goes) { const double dx=x-p.x,dy=y-p.y,dz=z-p.z,l=std::hypot(dx,dy,dz); Prop& e=s.Put(Model::Rope,p.x,p.y,p.z,std::atan2(dy,dx),.16); e.pitch=std::atan2(dz,std::hypot(dx,dy)); e.wide=l/.16; }
    }
    if(a.phase!=Goes) { Prop& e=s.Put(Model::Rope,p.x,p.y,p.z,0.,.4); e.pitch=-Pi*.5; e.wide=(a.phase==Waits?1.4:1.5)/.4; if(a.phase==Rides) { Prop& w=s.Put(Model::Grip,p.x,p.y,p.z-1.1,std::atan2(Hangs(a,t+.1).y-p.y,Hangs(a,t+.1).x-p.x),1.); w.wide=1.2; } }
    else { if(r.Cue(a,0,.4)) r.Say(Hear::Goodbye,p.x,p.y,p.z+3.,.8); if(a.v[9]>-1.) Brings(g,r,a,1,Gift::Bunch,.6); }
}
}

// ================================================================ the giant asleep
namespace giant
{
enum : int { Rises, Sleeps, Sneezes, Wakes, Lifts, Sinks }; constexpr double Trip=30.,Big=1.;
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && g.Player().z<70. && Spot(g,r,a,7.2,1.,1.15,24); }
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false;
    switch(a.phase) {
    case Rises: if(t>6.5) r.Goes(a,Sleeps); break;
    case Sleeps: a.v[0]+=Taps(a); if(a.v[0]>=4.) r.Goes(a,Sneezes); else if(a.lonely>60. || Idle(r,a)>200.) r.Goes(a,Sinks); break;
    case Sneezes: if(t>5.2) r.Goes(a,Wakes); break;
    case Wakes: Taps(a); { const V h=From(a,6.4,3.4); if(Aboard(r,a,g,h.x,h.y,45.,left)) r.Goes(a,Lifts); else if(left) r.Goes(a,Sinks); } break;
    case Lifts: Taps(a); if(t>Trip || r.Riders(a)==0) r.Goes(a,Sinks); break;
    default: if(t>9.) r.Ends(a); break;
    }
}
double Up(double t) { return 17.*Soft((t-.8)/8.)*Soft((Trip-.8-t)/8.); }
V Palm(const Act& a,double t) { const double e=Soft((t-7.)/5.)*Soft((Trip-7.-t)/5.); const V p=From(a,6.4-1.5*e+2.*e*std::sin(t*.5),3.4-3.*e*std::cos(t*.5)); return {p.x,p.y,a.z+1.35+Up(t)}; }
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    if((a.phase!=Wakes && a.phase!=Lifts) || k>1) return false;
    const double t=a.phase==Lifts?clock-a.since:0.,yaw=a.yaw+.8*std::sin(t*.35); const V p=Palm(a,t),o=Off(p.x,p.y,yaw,-.1,k?.5:-.5); q.at={o.x,o.y,p.z+.55}; q.ahead={std::cos(yaw),std::sin(yaw),0.}; q.up={0.,0.,1.}; q.look={a.x,a.y,a.z+3.}; q.share=.25; q.back=10.; q.rise=3.; return true;
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(!Stands(g,r)) return {};
    const V n=From(a,4.6,0.),h=From(a,6.4,3.4); if(a.phase==Sleeps && Away(g.Player(),n.x,n.y)<2.6) return {Word::Tickle,0}; if(a.phase==Wakes && r.T(a)>2.5 && Away(g.Player(),h.x,h.y)<3.2) return {Word::Climb,1}; return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.n==1) r.Board(g,a); else r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { const V p=a.phase==Sleeps?From(a,4.6,0.):From(a,6.4,3.4); to={p.x,p.y,a.phase==Sleeps?1.6:2.4}; return a.phase==Sleeps || a.phase==Wakes; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; double low=0.,breath=.5+.5*std::sin(now*1.25),lids=1.,sq=1.,lean=0.; const V n=From(a,3.6,0.);
    if(a.phase==Rises) { low=5.5*(1.-Spring(t/6.)); if(r.Cue(a,0,.05)) r.Say(Hear::Rumble,a.x,a.y,a.z,2.); for(int k=0;k<5;k++) if(r.Cue(a,1+k,.8+k)) { const V p=From(a,4.*std::cos(k*1.3),4.*std::sin(k*1.3)); r.Say(Hear::Thud,p.x,p.y,p.z,1.2); } }
    if(a.phase==Sinks) { low=6.*Soft((t-2.5)/6.); lids=Soft(t/1.4); if(r.Cue(a,0,1.)) r.Say(Hear::Snore,n.x,n.y,a.z+2.,2.,2); if(r.Cue(a,1,3.)) r.Say(Hear::Rumble,a.x,a.y,a.z,1.6); Brings(g,r,a,2,Gift::Slipper,.3); if(a.v[0]<4. && a.said[Sinks]>>2&1u) {} }
    if(a.phase==Sleeps || (a.phase==Rises && t>4.)) { const int k=int(now*1.25/(2.*Pi)); if(k!=a.heard-1000) { a.heard=k+1000; if(a.phase==Sleeps) r.Say(Hear::Snore,n.x,n.y,a.z+2.,1.9,2); } }
    if(a.phase==Sleeps) { const double b=Since(r,a); lean=b<1.2?.05*std::sin(b*24.)*std::exp(-3.*b):0.; if(b<r.step) r.Say(Hear::Giggle,n.x,n.y,a.z+1.2,.8,1); for(int k=0;k<3;k++) { const double u=std::fmod(now*.22+k*.333,1.); const V p=From(a,3.-1.5*u,1.6*u); s.Put(Model::Zed,p.x,p.y,a.z+3.4+3.*u,a.yaw,(.35+.7*u)*Bump(u)).tint=0xbfe0ffu; } }
    if(a.phase==Sneezes) {      // ha... ha... and then everything blows away
        breath=1.; const double in=Clamp01(t/2.6),out=Clamp01((t-2.7)/.25)*(1.-Soft((t-3.2)/1.)); sq=1.+.16*Soft(in)*(t<2.7)-.14*out; lean=.12*Soft(in)*(t<2.7)-.22*out; lids=t<3.4?1.:1.-Soft((t-3.6)/.5);
        for(int k=0;k<3;k++) if(r.Cue(a,k,.2+.8*k)) r.Say(Hear::Heave,n.x,n.y,a.z+2.,1.,k*3);
        if(r.Cue(a,4,2.7)) { r.Say(Hear::Bang,n.x,n.y,a.z+1.6,1.1); r.Say(Hear::Launch,n.x,n.y,a.z+1.6,1.5); } if(r.Cue(a,5,3.6)) r.Say(Hear::Giggle,n.x,n.y,a.z+1.,1.2,2);
        if(t>2.7) for(int k=0;k<46;k++) { const double u=(t-2.7)/(1.4+.8*Dice(k,1)),b=(Dice(k,2)-.5)*1.1; if(u>=1.) continue; const V p=From(a,4.6+15.*Soft(u)*(.4+.6*Dice(k,3)),(4.6+15.*u)*b); Prop& q=s.Put(k%3?Model::Leaf:Model::Smoke,p.x,p.y,std::max(p.z+.05,a.z+1.5+2.*Dice(k,4)*Bump(u*.9)-1.4*u*u),now*4.+k,k%3?.9:.5); q.roll=t*7.+k; q.tint=k%3?Bright[2+k%2]:0xffffffu; }
    }
    if(a.phase==Wakes || a.phase==Lifts) { lids=std::fmod(now,4.3)<.16?1.:a.phase==Wakes && t<.6?1.-t/.6:.05; breath=.5+.3*std::sin(now*2.); if(a.phase==Wakes && r.Cue(a,0,.5)) r.Say(Hear::Call,n.x,n.y,a.z+2.,1.,2); if(a.phase==Lifts) { if(r.Cue(a,0,.6)) r.Say(Hear::Heave,n.x,n.y,a.z+2.,1.,0); if(r.Cue(a,1,9.)) r.Say(Hear::Cheer,n.x,n.y,a.z+15.); if(r.Cue(a,2,12.)) { const V p=Palm(a,t); r.Say(Hear::Photo,p.x,p.y,p.z+1.); } } }
    const double z=a.z-low; { Prop& p=s.Put(Model::Sleeper,a.x,a.y,z,a.yaw,Big); p.squash=sq; p.pitch=lean; p.round=2.3; p.tall=3.; } { Prop& p=s.Put(Model::Lids,a.x,a.y,z,a.yaw,Big); p.squash=sq; p.pitch=lean; if(lids<.5) p.size=.0; }
    { const V b=From(a,-3.6,0.); Prop& p=s.Put(Model::Blanket,b.x,b.y,z,a.yaw,Big); p.squash=.9+.22*breath; p.round=2.6; p.tall=2.2; }
    if(a.phase==Wakes || a.phase==Lifts || (a.phase==Sinks && t<2.5 && a.v[0]>=4.)) { const V p=a.phase==Lifts?Palm(a,t):Palm(a,0.); const double in=a.phase==Wakes?Spring((t-1.)/1.2):a.phase==Sinks?1.-Soft(t/2.):1.; Prop& h=s.Put(Model::Palm,p.x,p.y,p.z-3.2*(1.-in),a.yaw,1.); if(a.phase==Wakes) h.round=1.; h.tall=.9; }
}
}

// ================================================================ the moon that fell
namespace moon
{
enum : int { Falls, Lies, Bounces, Up, Shines }; constexpr double Drop=4.6,Rise=7.,Full=12.;
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && Evening(g) && g.weather.mist<.6 && Spot(g,r,a,3.,.5,.8); }
void Run(Game&,Regie& r,Act& a,double dt)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Falls: if(t>Drop+1.4) r.Goes(a,Lies); break;
    case Lies: if(Taps(a)) { a.v[0]=1.; r.Goes(a,Bounces); } else if(a.lonely>50. || Idle(r,a)>170.) { a.v[1]=1.; r.Goes(a,Up); } break;
    case Bounces: { const int n=Taps(a); a.v[0]=std::min(Full,a.v[0]+n); if(r.clock-a.beaten>4.) a.v[0]=std::max(1.,a.v[0]-dt*1.2); if(a.v[0]>=Full) r.Goes(a,Up); else if(a.lonely>40. || Idle(r,a)>150.) { a.v[1]=1.; r.Goes(a,Up); } break; }
    case Up: if(t>Rise) r.Goes(a,Shines); break;
    default: if(t>13.) r.Ends(a); break;
    }
}
double Height(const Act& a,double clock) { const double h=.35+.62*a.v[0],T=.62+.13*std::sqrt(a.v[0])*1.5; return h*std::abs(std::sin((clock-a.since)/T*Pi)); }
Can Offer(const Game& g,const Regie& r,const Act& a) { return (a.phase==Lies || a.phase==Bounces) && Stands(g,r) && Away(g.Player(),a.x,a.y)<3.4?Can{Word::Heave,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,2.5}; return a.phase==Lies || a.phase==Bounces; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); double x=a.x,y=a.y,z=a.z+1.1,size=1.15,sq=1.,roll=0.,glow=.75,yaw=To(a.x,a.y,c,a.yaw);
    if(a.phase==Falls) { const double u=Clamp01(t/Drop); const V o=Off(a.x,a.y,a.yaw+2.2,130.*(1.-u)); x=o.x; y=o.y; z=a.z+1.1+150.*(1.-u*u)+(t>Drop?1.5*Bump((t-Drop)/.8):0.); roll=t*3.*(1.-u); if(r.Cue(a,0,.05)) r.Say(Hear::Whistle,x,y,z); if(r.Cue(a,1,Drop)) { r.Say(Hear::Bang,a.x,a.y,a.z,.8); r.Say(Hear::Twinkle,a.x,a.y,a.z+1.,1.6,3); } if(u<1.) for(int k=1;k<12;k++) { const double v=std::max(0.,u-.012*k); const V q=Off(a.x,a.y,a.yaw+2.2,130.*(1.-v)); s.Put(Model::Spark,q.x,q.y,a.z+1.1+150.*(1.-v*v),now+k,1.6-.12*k).tint=0xfff0b0u; } }
    else if(a.phase==Lies) { roll=.22*std::sin(now*1.1); const double u=std::fmod(now*.45,1.); const V e=Off(a.x,a.y,yaw,.95,.42); s.Put(Model::Jet,e.x,e.y,a.z+1.45-1.3*u,0.,.16*Bump(u*.9+.1)).tint=0xa8dcffu; if(r.Cue(a,0,2.) || r.Cue(a,1,11.)) r.Say(Hear::Call,a.x,a.y,a.z+1.,.7,1); }
    else if(a.phase==Bounces) { const double h=Height(a,r.clock); z+=h; sq=h<.25?.80+.8*h:1.+.05*Clamp01(h/4.); glow=.8+.02*a.v[0]; roll=.3*std::sin(now*2.); if(r.Beaten(a)) { const int k=std::min(7,int(a.v[0]*.62)); r.Say(Hear::Note,x,y,z,1.,Tune[k]); r.Say(Hear::Thud,a.x,a.y,a.z,.8); if(int(a.v[0])%4==0) r.Say(Hear::Giggle,x,y,z,1.,1); } if(r.Cue(a,1,3.)) r.Say(Hear::Photo,x,y,a.z+1.); }
    else { const double u=a.phase==Up?Clamp01(t/Rise):1.,e=u*u*(1.6-.6*u); const V o=Off(a.x,a.y,a.yaw+Pi,170.*e); x=o.x; y=o.y; z=a.z+1.5+150.*e; size=1.15+15.*Soft(u*1.1-.1); glow=1.; if(a.phase==Up) { if(r.Cue(a,0,.05)) r.Say(Hear::Launch,a.x,a.y,a.z+1.,1.); for(int k=1;k<16;k++) { const double v=std::max(0.,u-.018*k),f=v*v*(1.6-.6*v); const V q=Off(a.x,a.y,a.yaw+Pi,170.*f); s.Put(Model::Spark,q.x+std::sin(k*2.4),q.y+std::cos(k*2.4),a.z+1.5+150.*f,now+k,1.4).tint=k%2?0xfff0b0u:0xbfe4ffu; } if(a.v[1]<.5) Brings(g,r,a,3,Gift::Moon,.3); }
        else { size*=1.-Soft((t-11.)/2.); sq=t>3. && t<3.5?1.-.12*Bump((t-3.)/.5):1.; if(r.Cue(a,0,.1)) r.Say(Hear::Magic,a.x,a.y,a.z+6.,1.6); if(r.Cue(a,1,3.)) r.Say(Hear::Twinkle,a.x,a.y,a.z+4.,1.,5); for(int k=0;k<14;k++) { const double b=k*2.4,f=size*(1.15+.2*std::sin(now+k)); s.Put(Model::Spark,x+f*std::cos(b)*-std::sin(a.yaw),y+f*std::cos(b)*std::cos(a.yaw),z+f*std::sin(b),now+k,2.2*(1.-Soft((t-11.)/2.))).tint=0xfff4c8u; } } }
    Prop& p=s.Put(Model::Moon,x,y,z,yaw,size); p.glow=glow; p.squash=sq; p.roll=roll; if(a.phase==Lies) { p.round=1.; p.tall=2.; } if(size<4.) s.Light(x,y,z+.4,0xfff0c0u,2.2,18.);
}
}

// ================================================================ the egg
namespace egg
{
enum : int { Lies, Answers, Warms, Hatches, Baby, Flies };
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && Spot(g,r,a,1.8,.5,.75); }
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); const Close c=Nearby(g,a.x+a.v[1],a.y+a.v[2]);
    switch(a.phase) {
    case Lies: if(Taps(a)) r.Goes(a,Answers); else if(a.lonely>50. || Idle(r,a)>170.) r.Ends(a); break;
    case Answers: if(t>2.6) { Taps(a); a.v[3]+=1.; r.Goes(a,a.v[3]>2.5?Warms:Lies); } break;
    case Warms: Taps(a); a.v[0]+=(c.d<3.6?dt/8.:-dt/30.); a.v[0]=std::max(0.,a.v[0]); if(a.v[0]>=1.) r.Goes(a,Hatches); else if(a.lonely>50. || Idle(r,a)>150.) r.Ends(a); break;
    case Hatches: if(t>4.) { a.v[0]=0.; r.Goes(a,Baby); } break;
    case Baby: {
        // She thinks he is her mother: wherever he goes, she goes; and three times she tries to fly.
        const int n=Taps(a); if(n && r.clock-a.began-a.v[5]>2.2) { a.v[4]+=1.; a.v[5]=r.clock-a.began; }
        const double x=a.x+a.v[1],y=a.y+a.v[2],go=std::min(5.5,(c.d-1.7)*2.); if(c.d>1.75 && c.d<60.) { const double nx=x+(c.b.x-x)/c.d*go*dt,ny=y+(c.b.y-y)/c.d*go*dt; if(Dry(nx,ny) && !g.Obstructed(nx,ny,Surface(nx,ny)+.1,.25)) { a.v[1]=nx-a.x; a.v[2]=ny-a.y; } }
        a.v[6]+=(std::clamp(c.d>1.75?go:0.,0.,6.)-a.v[6])*(1.-std::exp(-dt*6.)); if((a.v[4]>2.5 && r.clock-a.began-a.v[5]>2.) || t>110. || a.lonely>30.) r.Goes(a,Flies); break; }
    default: if(t>15.) r.Ends(a); break;
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(!Stands(g,r) || Away(g.Player(),a.x+a.v[1],a.y+a.v[2])>2.8) return {};
    if(a.phase==Lies) return {Word::Knock,0};
    if(a.phase==Baby && r.T(a)>4. && r.clock-a.began-a.v[5]>2.2) return {Word::Launch,0};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x+a.v[1],a.y+a.v[2],1.9}; return a.phase<=Baby; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,b=Since(r,a); if(a.phase<=Hatches) {
        double roll=.03*std::sin(now*1.7),up=0.; if(a.phase==Lies) { if(r.Cue(a,0,.2) && a.v[3]<.5) r.Say(Hear::Twinkle,a.x,a.y,a.z+1.,1.2,2); const double q=std::fmod(now,3.2); roll+=q<.6?.16*std::sin(q*26.)*(.6-q):0.; }
        if(a.phase==Answers) { if(r.Beaten(a) || r.Cue(a,0,.0)) r.Say(Hear::Knock,a.x,a.y,a.z+1.,.9,1); for(int k=0;k<3;k++) if(k<=int(a.v[3]+.1) && r.Cue(a,1+k,1.+.3*k)) r.Say(Hear::Knock,a.x,a.y,a.z+.8,.6,0); if(t>1.) roll+=.14*std::sin(t*20.)*std::exp(-2.*(t-1.)); (void)b; }
        double glow=0.; if(a.phase==Warms) { const double beat=std::pow(std::max(0.,std::sin(now*(3.+6.*a.v[0]))),4.); glow=.15+.6*a.v[0]*(.6+.4*beat); up=.04*beat; const int k=int(now*(3.+6.*a.v[0])/(2.*Pi)); if(k!=a.heard-1000) { a.heard=k+1000; r.Say(Hear::Boom,a.x,a.y,a.z+.6,.4,0); } roll+=.05*a.v[0]*std::sin(now*15.); s.Light(a.x,a.y,a.z+1.,0xffb060u,1.4*glow,8.); for(int n=0;n<4;n++) { const double u=std::fmod(now*.5+n*.25,1.); s.Put(Model::Spark,a.x+.7*std::cos(n*1.6+u),a.y+.7*std::sin(n*1.6+u),a.z+.4+1.4*u,now,.22*Bump(u)*a.v[0]).tint=0xffc060u; } }
        const double crack=a.phase==Hatches?t:0.; if(crack>0.) { roll+=.2*std::sin(t*30.)*(t<1.8); for(int k=0;k<3;k++) if(r.Cue(a,k,.2+.6*k)) r.Say(Hear::Creak,a.x,a.y,a.z+1.,.8); if(r.Cue(a,4,1.9)) { r.Say(Hear::Pop,a.x,a.y,a.z+1.2,1.5); r.Say(Hear::Magic,a.x,a.y,a.z+1.2,.8); } if(r.Cue(a,5,2.6)) r.Say(Hear::Peep,a.x,a.y,a.z+1.,1.2,0); if(r.Cue(a,6,3.)) r.Say(Hear::Photo,a.x,a.y,a.z); }
        { Prop& p=s.Put(Model::Egg,a.x,a.y,a.z+up,a.yaw,1.); p.roll=roll; p.glow=glow; p.round=.55; p.tall=1.; } const double fly=Clamp01((t-1.9)/1.1); Prop& p=s.Put(Model::EggTop,a.x-(crack>1.9?2.2*fly:0.)*std::cos(a.yaw),a.y-(crack>1.9?2.2*fly:0.)*std::sin(a.yaw),a.z+up+(crack>1.9?.0+1.8*Bump(fly)-.62*fly*fly:0.),a.yaw,1.); p.roll=roll+(crack>1.9?7.*fly:0.); p.glow=glow;
        if(crack>1.9) { const V e=Off(a.x,a.y,a.yaw,0.); Prop& d=s.Put(Model::Dragon,e.x,e.y,a.z+.32+.35*Bump((t-1.9)/.8),To(a.x,a.y,Nearby(g,a.x,a.y),a.yaw),.8*Spring((t-1.9)/.8)); d.squash=1.+.1*std::sin(t*9.); }
        return;
    }
    s.Put(Model::Egg,a.x,a.y,a.z,a.yaw,1.-Soft((r.clock-a.began-60.)/2.)); double x=a.x+a.v[1],y=a.y+a.v[2],z=Surface(x,y),yaw,wing=now*3.,pitch=0.; const Close c=Nearby(g,x,y); yaw=To(x,y,c,a.yaw);
    if(a.phase==Baby) {
        const double go=a.v[6],f=r.clock-a.began-a.v[5]; z+=.10*Hop(now,.24)*Clamp01(go); if(r.Beaten(a)) r.Say(Hear::Peep,x,y,z+.8,1.2,int(a.v[4])*2); if(a.v[4]>.5 && f<2.) { const double h=(.7+.8*a.v[4])*Bump(std::min(1.,f/1.5)); z+=h; wing=now*34.; pitch=f>1.5?.8*Bump((f-1.5)/.5):.25*Bump(f/1.5); if(f>1.45 && f<1.5) r.Say(Hear::Thud,x,y,z,.5); if(f>1.6 && f<1.65) r.Say(Hear::Giggle,x,y,z+.6,.8,1); }
        // Now and then a sneeze, with a little fire; out of it comes popcorn.
        const double q=std::fmod(t+.01,9.); if(q>5. && q<6.2 && (a.v[4]<.5 || f>2.)) { const double u=(q-5.)/1.2; pitch=u<.4?-.3*u/.4:.25*(1.-u); if(q<5.02+.02) a.heard=a.beats; const V m=Off(x,y,yaw,.55); if(u>.4) for(int k=0;k<8;k++) { const double e=(u-.4)/.6; Prop& w=s.Put(k%2?Model::Popcorn:Model::Spark,m.x+(1.6*e+.2)*std::cos(yaw+(k-3.5)*.12),m.y+(1.6*e+.2)*std::sin(yaw+(k-3.5)*.12),z+.6+.9*Bump(e)*Dice(k,3),k,k%2?1.:.6*(1.-e)); w.tint=k%2?0xffffffu:0xff8a2au; w.glow=k%2?0.:1.; } if(r.Cue(a,8+int(t/9.)%8,5.48+9.*int(t/9.))) r.Say(Hear::Popcorn,m.x,m.y,z+.6,.8); }
    } else {
        // She can: once round over his head, and away; in the sky she leaves a heart.
        const double u=Clamp01(t/9.),e=a.yaw+t*1.25,w=2.+12.*Soft(u); const double nx=x+w*(std::cos(e)-std::cos(a.yaw)),ny=y+w*(std::sin(e)-std::sin(a.yaw)); x=nx+60.*Soft((t-9.)/6.)*std::cos(a.yaw); y=ny+60.*Soft((t-9.)/6.)*std::sin(a.yaw); z=std::max(z,a.z)+2.+13.*Soft(u)+30.*Soft((t-9.)/6.); yaw=e+Pi*.5; wing=now*16.; pitch=.2; if(r.Cue(a,0,.1)) r.Say(Hear::Whoosh,x,y,z,1.2); if(r.Cue(a,1,2.)) r.Say(Hear::Cheer,x,y,z); if(r.Cue(a,2,9.)) r.Say(Hear::Goodbye,x,y,z,1.); if(a.v[3]>2.5) Brings(g,r,a,3,Gift::Dragon,1.);
    }
    const double size=.8*(1.-Soft((t-13.)/2.)*(a.phase==Flies)); Prop& d=s.Put(Model::Dragon,x,y,z,yaw,size); d.pitch=pitch; d.squash=1.+.03*std::sin(now*4.); for(int k=0;k<2;k++) { const V m=Off(x,y,yaw,-.06*size,(k?-1.:1.)*.13*size); Prop& w=s.Put(Model::Wing,m.x,m.y,z+.50*size,yaw,size); w.roll=-(.35+.65*std::sin(wing)); if(k) w.yaw=yaw+Pi; }
}
}

// ================================================================ the mice that move house
namespace mice
{
enum : int { March, Waits, Feast, Goes }; constexpr int Line=8; constexpr double Far=19.,Pace=1.7;
bool Fits(const Game& g,Regie& r,Act& a)
{
    const Range q=Reach(g,r); double z=0.; if(!Fair(g)) return false;
    return Seek(g,r,q.near*.45,q.far*.6,18,[&](double x,double y,double way) {
        if(!Flat(g,x,y,1.6,.5,z) || OnWay(g,x,y,2.) || !Roomy(g,x,y,3.) || !Sees(g,x,y,z+.8)) return false;
        for(double b:{Pi*.5,-Pi*.5,Pi*.65,-Pi*.65}) if(Path(g,x,y,way+b,Far+2.,.5,1.,.5)) { a.x=x; a.y=y; a.z=z; a.yaw=way+b; for(int k=0;k<3;k++) { const V p=Off(x,y,a.yaw,Far-5.-4.6*k,.7*(k%2?-1.:1.)); a.item[size_t(k)]={p.x,p.y,Surface(p.x,p.y)}; } a.items=3; return true; }         // the stump is where he looks, they come from aside
        return false;
    });
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); (void)g; Taps(a);
    switch(a.phase) {
    case March: if(t>(Far+Line*.9)/Pace+1.) r.Goes(a,Waits); break;
    case Waits: if(a.Count(0,3)==3) r.Goes(a,Feast); else if(a.lonely>70. || Idle(r,a)>240.) r.Goes(a,Goes); break;
    case Feast: if(t>13.) { a.v[0]=1.; r.Goes(a,Goes); } break;
    default: if(t>3.) r.Ends(a); break;
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(g.active!=Foot || g.airborne || a.phase!=Waits) return {};
    const Pose& p=g.Player(); if(r.Holds(g,a)>=0) return Away(p,a.x,a.y)<2.6?Can{Word::Give,r.Holds(g,a)}:Can{};
    for(int k=0;k<3;k++) if(!a.Has(k) && a.holder[size_t(k)]<0 && Away(p,a.item[size_t(k)].x,a.item[size_t(k)].y)<1.7) return {Word::Take,k};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Take) { r.Grab(g,a,c.n); r.Say(Hear::Peep,g.Player().x,g.Player().y,g.Player().z+1.,.8,c.n); } else { r.Deed(g,a,c.n); r.LetGo(); } }
bool Wants(const Game& g,const Regie& r,const Act& a,int who,Goal& to)
{
    if(a.phase!=Waits) return false;
    if(r.Holds(g,a)>=0) { to={a.x,a.y,1.9}; return true; }
    for(int n=0;n<3;n++) { const int k=(n+who)%3; if(!a.Has(k) && a.holder[size_t(k)]<0) { to={a.item[size_t(k)].x,a.item[size_t(k)].y,1.1}; return true; } } return false;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,out=a.phase==Goes?1.-Soft((t-1.5)/1.2):1.; const Close c=Nearby(g,a.x,a.y); constexpr Model Load[3]={Model::Crate,Model::Lamp,Model::Drum}; constexpr double Size[3]={.32,.34,.36};
    { Prop& p=s.Put(Model::Stump,a.x,a.y,a.z,a.yaw,1.*(a.phase==March?Spring(t/.7):1.)*out); p.round=.6; p.tall=.5; } s.Light(a.x,a.y,a.z+.9,0xffc46au,.6,6.); if(a.phase==March && r.Cue(a,0,.1)) r.Say(Hear::Pop,a.x,a.y,a.z+.4);
    for(int k=0;k<3;k++) { const V& q=a.item[size_t(k)]; const int h=a.holder[size_t(k)]; const double drop=a.phase==March?(t-(Far+(k*2+1)*.9-(5.+4.6*k))/Pace):9.; if(a.phase==March && drop<0.) continue;
        if(a.Has(k)) { const double b=k*2.1,u=Clamp01((now-a.when[size_t(k)])/.7); const V p=Off(a.x,a.y,b,1.35); s.Put(Load[k],p.x,p.y,Surface(p.x,p.y)+1.2*Bump(u),b,Size[k]*out); if(r.Fresh(a,k)) { r.Say(Hear::Chime,a.x,a.y,a.z+1.,.9,k); r.Say(Hear::Peep,a.x,a.y,a.z+.5,1.,k); } }
        else if(h>=0) { const V p=Hands(g,h,now*6.); s.Put(Load[k],p.x,p.y,p.z,now*.4,Size[k]*1.1); }
        else { s.Put(Load[k],q.x,q.y,q.z+(drop<.6?.5*Bounce(drop/.6):0.),k*1.1,Size[k]); if(a.phase==March && r.Cue(a,4+k,t-drop+.1)) r.Say(Hear::Thud,q.x,q.y,q.z,.4); }
        if(!a.Has(k) && h<0 && a.phase==Waits) {       // its owner tugs at it, and calls
            const V p=Off(q.x,q.y,a.yaw+Pi,.55); s.Put(Model::Mouse,p.x,p.y,q.z+.10*Hop(now+k,.5),a.yaw+.3*std::sin(now*3.+k),.95).pitch=.3*Hop(now+k*.3,.35); const double each=6.+k; if(Beat(r,now+k*2.,each)) r.Say(Hear::Peep,q.x,q.y,q.z+.4,.9,k*2); } }
    for(int n=0;n<Line;n++) {
        double at=Far+n*.9-(t*Pace),x,y,z,yaw=a.yaw+Pi,hop=0.; if(a.phase==March) { if(at<=1.1 || at>Far) continue; const V p=Off(a.x,a.y,a.yaw,at,.12*std::sin(at*2.)); x=p.x; y=p.y; z=Surface(x,y); hop=.08*Hop(now+n*.1,.22); }
        else { if(n%2==1 && n<6 && a.phase==Waits && !a.Has(n/2)) continue; const double b=n*2.*Pi/Line+(a.phase==Feast?t*1.1:0.); const V p=Off(a.x,a.y,b,a.phase==Feast?1.9:1.7); x=p.x; y=p.y; z=Surface(x,y); yaw=a.phase==Feast?b+Pi*.5:To(x,y,c,b); hop=a.phase==Feast?.3*Hop(t+n*.2,.4):c.d<8.?.12*Hop(now+n*.13,.45):0.; }
        Prop& p=s.Put(Model::Mouse,x,y,z+hop,yaw,(n==0?1.15:.85)*out); p.roll=.07*std::sin(now*9.+n);
        if(a.phase==March) { constexpr Model Pack[5]={Model::Lantern,Model::Pancake,Model::Star,Model::Balloon,Model::Cap}; if(n%2==0) { Prop& q=s.Put(Pack[(n/2)%5],x,y,z+hop+.62,yaw,(n/2)%5==1?.5:.26); q.tint=Bright[n%7]; q.glow=.3; } else if(at>Far-(5.+4.6*(n/2)) && n<6) s.Put(Load[n/2],x,y,z+hop+.6,yaw,Size[n/2]); }
    }
    if(a.phase==Feast) { s.hums.push_back({Loop::Musicbox,{a.x,a.y,a.z+1.},.8,1.35}); if(r.Cue(a,0,.05)) { r.Say(Hear::Fanfare,a.x,a.y,a.z+1.,.5); r.Say(Hear::Confetti,a.x,a.y,a.z+1.5); } if(r.Cue(a,1,1.2)) r.Say(Hear::Photo,a.x,a.y,a.z); Brings(g,r,a,2,Gift::Mice,2.); }
    if(a.phase==Goes && r.Cue(a,0,.2)) r.Say(a.v[0]>.5?Hear::Goodbye:Hear::Peep,a.x,a.y,a.z+1.,.8);
}
}

// ================================================================ the little train that lays its own rails
namespace train
{
enum : int { Comes, Stops, Rides, Leaves }; constexpr double Pace=5.2;
double Radius(const Act& a,double b) { return a.v[0]*(1.+.16*std::sin(2.*b+a.v[1])+.06*std::sin(3.*b+2.*a.v[1])); }
V Rail(const Act& a,double b) { const double w=Radius(a,b); const double x=a.x+w*std::cos(b),y=a.y+w*std::sin(b); return {x,y,Surface(x,y)}; }
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(g.weather.rain>.7 || g.Player().z>100. || r.pace>14.) return false;
    const Body me=Who(g,r.self);
    for(int n=0;n<16;n++) {
        a.v[0]=10.+8.*r.Luck(); a.v[1]=r.Luck()*6.28; const double way=(r.look<1.e8?r.look:me.yaw)+(r.Luck()-.5)*1.0; const V m=Off(me.x,me.y,way,a.v[0]+5.+6.*r.Luck()); a.x=m.x; a.y=m.y; a.z=Surface(m.x,m.y); bool ok=true; double was=Rail(a,0.).z;          // no tree within four metres of the rails: the picture behind him was full of leaves
        for(double b=0.;ok && b<2.*Pi+.05;b+=1.6/a.v[0]) { const V p=Rail(a,b); ok=Dry(p.x,p.y) && std::abs(p.z-was)<.62 && !g.Obstructed(p.x,p.y,p.z+.2,.95,2.) && !g.crash.Post(Pose{1.e6,1.e6},p.x,p.y,p.z+.1,.8) && Open(g,p.x,p.y,4.5) && std::abs(g.Floor(p.x,p.y,p.z+10.)-p.z)<.3 && !OnWay(g,p.x,p.y,1.4) && Roomy(g,p.x,p.y,1.5); was=p.z; }
        if(!ok) continue;
        const double near=std::atan2(me.y-a.y,me.x-a.x); a.v[2]=near-2.*Pi*.9; a.v[3]=near; a.yaw=near; return true;
    }
    return false;
}
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); bool left=false; double want=Pace; const V p=Rail(a,a.v[2]);
    // Whoever stands on the rails: it waits, and whistles.
    { const V f=Rail(a,a.v[2]+3./a.v[0]); for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && !(r.Rider(a,0)==k || r.Rider(a,1)==k || r.Rider(a,2)==k || r.Rider(a,3)==k) && std::hypot(b.x-f.x,b.y-f.y)<1.9+b.length*.5) want=0.; }
    a.v[5]+=Taps(a);
    switch(a.phase) {
    case Comes: { const double to=a.v[3]-a.v[2]; if(to*a.v[0]<7.) want=std::min(want,.5+to*a.v[0]*.8); if(to<.05) { a.v[4]=0.; r.Goes(a,Stops); } break; }
    case Stops: want=0.; if(Aboard(r,a,g,p.x,p.y,55.,left)) { a.v[3]=a.v[2]+4.*Pi+.4; r.Goes(a,Rides); } else if(left) r.Goes(a,Leaves); break;
    case Rides: { const double to=a.v[3]-a.v[2]; if(to*a.v[0]<8.) want=std::min(want,.4+to*a.v[0]*.8); if(to<.05 || r.Riders(a)==0) { a.v[6]=1.; a.v[4]=0.; r.Goes(a,Leaves); } break; }
    default: if(t>13.) r.Ends(a); break;
    }
    a.v[4]+=(want-a.v[4])*(1.-std::exp(-dt*2.2)); if(a.phase!=Stops) a.v[2]+=a.v[4]*dt/a.v[0];
}
struct Car { V at; double yaw,pitch; };
Car Cart(const Act& a,double back) { const double b=a.v[2]-back/a.v[0]; const V p=Rail(a,b+.35/a.v[0]),q=Rail(a,b-.35/a.v[0]); return {{(p.x+q.x)*.5,(p.y+q.y)*.5,(p.z+q.z)*.5},std::atan2(p.y-q.y,p.x-q.x),std::atan2(p.z-q.z,.7)}; }
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q) { (void)clock; if((a.phase!=Stops && a.phase!=Rides) || k>3) return false; const Car w=Cart(a,2.15+1.75*(k/2)+(k%2?.38:-.30)); q.at={w.at.x,w.at.y,w.at.z+1.02}; q.ahead={std::cos(w.yaw),std::sin(w.yaw),std::sin(w.pitch)}; q.up={0.,0.,1.}; q.back=7.; q.rise=2.3; return true; }
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(r.part.seat>=0 && r.part.owner==a.owner) return a.phase==Rides && r.aboard>1.5?Can{Word::Toot,1}:Can{};
    const Car w=Cart(a,2.6); return a.phase==Stops && Stands(g,r) && Away(g.Player(),w.at.x,w.at.y)<3.2?Can{Word::Board,0}:Can{};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Toot) r.Tap(g,a,1); else r.Board(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { const Car w=Cart(a,2.6); to={w.at.x+1.6*std::cos(a.v[2]),w.at.y+1.6*std::sin(a.v[2]),1.}; return a.phase==Stops; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,R=a.v[0],gone=a.phase==Leaves?Soft((t-8.)/4.):0.,in=a.phase==Comes?Clamp01(t/1.2):1.; const double go=a.v[4];
    // The rails jump out of the ground before it, and roll up again behind it.
    const double first=a.v[2]-7.2/R,last=a.v[2]+4.6/R; const int k0=int(std::ceil(first*R/1.)),k1=int(std::floor(last*R/1.)); for(int k=k0;k<=k1;k++) { const double b=k*1./R,ends=std::min(Clamp01((last-b)*R/1.6),Clamp01((b-first)*R/1.6)); const V p=Rail(a,b-.35/R),q=Rail(a,b+.35/R); Prop& m=s.Put(Model::Rail,(p.x+q.x)*.5,(p.y+q.y)*.5,(p.z+q.z)*.5+.02+.5*(1.-Spring(ends)),std::atan2(q.y-p.y,q.x-p.x),Spring(ends)*in*(1.-gone)); m.pitch=std::atan2(q.z-p.z,.7); m.roll=2.*(1.-ends); }
    for(int n=0;n<3;n++) { const Car w=Cart(a,n==0?0.:.4+1.75*n); const double hop=.03*Hop(now*go*.5+n*.3,.3); Prop& p=s.Put(n?Model::Wagon:Model::Loco,w.at.x,w.at.y,w.at.z+.06+hop,w.yaw,in*(1.-gone)); p.pitch=w.pitch; p.tint=n==1?0xffc22eu:0x4ab0f0u; if(a.phase==Stops) { p.round=.55; p.tall=1.; } }
    const Car w=Cart(a,-.35); const V f=Off(w.at.x,w.at.y,w.yaw,0.); for(int n=0;n<6;n++) { const double u=std::fmod(now*.7+n/6.,1.); s.Put(Model::Smoke,f.x-go*u*1.1*std::cos(w.yaw),f.y-go*u*1.1*std::sin(w.yaw),f.z+1.35+1.7*u,now,(.18+.42*u)*Bump(u*.9+.1)*(1.-gone)*in).tint=0xffffffu; }
    if(a.phase==Comes && r.Cue(a,0,.4)) r.Say(Hear::Toot,f.x,f.y,f.z+1.,1.,1);
    if(a.phase==Stops && r.Cue(a,0,.2)) { r.Say(Hear::Fizz,f.x,f.y,f.z+.4,.8); r.Say(Hear::Toot,f.x,f.y,f.z+1.,1.,1); } if(a.phase==Rides) { if(r.Cue(a,0,.1)) r.Say(Hear::Toot,f.x,f.y,f.z+1.,1.,1); if(r.Beaten(a)) r.Say(Hear::Toot,f.x,f.y,f.z+1.2,1.,1); s.hums.push_back({Loop::Musicbox,f,.45,1.1}); }
    const int chug=int(a.v[2]*R/1.4); if(chug!=a.heard-100000 && go>.4) { a.heard=chug+100000; r.Say(Hear::Click,f.x,f.y,f.z+.3,.7); } if(a.phase==Leaves) { if(a.v[6]>.5) Brings(g,r,a,3,Gift::Train,.3); if(r.Cue(a,4,1.)) r.Say(Hear::Goodbye,f.x,f.y,f.z+1.2,.9); }
}
}

// ================================================================ the fireflies that copy him
namespace glow
{
enum : int { Swarm, Copies, Five, Scatters }; constexpr int Many=54;
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && Evening(g) && g.active==Foot && Spot(g,r,a,2.2,.8,.42); }
void Run(Game&,Regie& r,Act& a,double) { const double t=r.T(a); a.v[0]+=Taps(a); switch(a.phase) { case Swarm: if(t>5.) r.Goes(a,Copies); break; case Copies: if(t>48. || a.lonely>20.) r.Goes(a,a.lonely>20.?Scatters:Five); break; case Five: if(t>20. || Since(r,a)<.2) { if(t>1.6) r.Goes(a,Scatters); } break; default: if(t>9.) r.Ends(a); break; } }
Can Offer(const Game& g,const Regie& r,const Act& a) { if(!Stands(g,r) || Away(g.Player(),a.x,a.y)>16.) return {}; return a.phase==Copies && r.T(a)>2.?Can{Word::Hello,0}:a.phase==Five && r.T(a)>1.6?Can{Word::Five,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,4.}; return a.phase==Copies || a.phase==Five; }
// Light number n of a child of light, 1.0 high; `step` swings arms and legs, `wave` lifts the right arm.
V Point(int n,double step,double wave) {
    const auto on=[](V a,V b,double u) { return V{Mix(a.x,b.x,u),Mix(a.y,b.y,u),Mix(a.z,b.z,u)}; }; const double sw=.30*std::sin(step);
    if(n<16) { const double b=n*2.*Pi/16; return {0.,.17*std::cos(b),.80+.18*std::sin(b)}; } if(n<18) return {.03,n==16?.06:-.06,.83}; if(n<21) return {.03,(n-19)*.05,.73+(n==19?-.02:0.)};
    if(n<28) return on({0.,0.,.62},{0.,0.,.32},(n-21)/6.);
    if(n<34) return on({0.,.02,.57},{sw*.8,.26,.36+.1*std::abs(sw)},(n-27)/6.);
    if(n<40) { const double u=(n-33)/6.; return on({0.,-.02,.57},{Mix(-sw*.8,.05,wave),-.26-.03*wave,Mix(.36,.86+.05*std::sin(step*3.),wave)},u); }
    if(n<47) return on({0.,.02,.32},{sw,.10,0.},(n-39)/7.);
    return on({0.,-.02,.32},{-sw,-.10,0.},(n-46)/7.);
}
V Hand(int n) { constexpr double X[5]={-.34,-.18,0.,.18,.36},Y[5]={.55,.86,.95,.88,.42}; if(n<14) { const double b=n*2.*Pi/14; return {0.,.24*std::cos(b),.22+.22*std::sin(b)}; } const int f=(n-14)/8; const double u=((n-14)%8)/7.; return {0.,Mix(X[f%5]*.55,X[f%5],u),Mix(.30,Y[f%5],u)}; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); const double yaw=To(a.x,a.y,c,a.yaw),b=Since(r,a); const double jump=c.who>=0?std::clamp(c.b.z-std::max(g.Floor(c.b.x,c.b.y,c.b.z+.6),0.),0.,4.):0.,step=now*(2.+std::min(c.b.speed,6.)*1.6),big=2.3;
    if(a.phase==Swarm && r.Cue(a,0,.2)) r.Say(Hear::Twinkle,a.x,a.y,a.z+1.5,.5,2);      // half a twinkle: only the sound, the rays of a whole one would hide the little lights
    if(a.phase==Copies) { if(r.Cue(a,0,.1)) r.Say(Hear::Twinkle,a.x,a.y,a.z+1.5,.5,4); if(r.Beaten(a)) r.Say(Hear::Twinkle,a.x,a.y,a.z+2.,.5,a.beats); if(r.Cue(a,1,6.)) r.Say(Hear::Photo,a.x,a.y,a.z+.5); }
    if(a.phase==Five) { if(r.Cue(a,0,.1)) r.Say(Hear::Whoosh,a.x,a.y,a.z+2.,.8); if(r.Beaten(a) && t>1.) { r.Say(Hear::Bang,a.x,a.y,a.z+1.5,.6); r.Say(Hear::Cheer,a.x,a.y,a.z+1.); } } s.hums.push_back({Loop::Shimmer,{a.x,a.y,a.z+2.},.7,1.2});
    if(a.phase==Scatters) Brings(g,r,a,0,Gift::Fireflies,.2);
    for(int n=0;n<Many;n++) {
        const double w=2.+3.4*Dice(n,1),e=now*(.5+.6*Dice(n,2))+n*2.4; const V wild{a.x+w*std::cos(e),a.y+w*std::sin(e),a.z+.8+2.6*Dice(n,3)+.5*std::sin(now*.9+n)}; const auto form=[&](V q,double up) { const V p=Off(a.x,a.y,yaw,q.x*big,q.y*big); return V{p.x,p.y,a.z+.15+q.z*big+up+.03*std::sin(now*5.+n)}; };
        const V child=form(Point(n,c.b.speed>.4?step:0.,b<3. || c.b.speed<.3?Soft(b<3.?1.:std::sin(now*.7)):0.),jump*1.6),hand=form(Hand(n),t<1.6 && a.phase==Five?0.:.15*std::sin(now*3.)); V p; double in=1.;
        if(a.phase==Swarm) { p=wild; in=Clamp01(t*2.-n*.06); } else if(a.phase==Copies) { const double u=Soft((t-n*.012)/1.4); p={Mix(wild.x,child.x,u),Mix(wild.y,child.y,u),Mix(wild.z,child.z,u)}; } else if(a.phase==Five) { const double u=Soft(t/1.2); p={Mix(child.x,hand.x,u),Mix(child.y,hand.y,u),Mix(child.z,hand.z,u)}; }
        else { const double u=Soft(t/2.),f=1.+9.*u; p={a.x+(wild.x-a.x)*f,a.y+(wild.y-a.y)*f,wild.z+5.*u*Dice(n,5)}; in=1.-Soft((t-6.)/3.); }
        Prop& q=s.Put(Model::Spark,p.x,p.y,p.z,now*1.5+n,(.60+.16*std::sin(now*4.+n*1.7))*in); q.tint=n%5==0?0xfff6a0u:0xc8ff6au; q.glow=1.;
    }
    s.Light(a.x,a.y,a.z+2.,0xd8ff8au,1.1,12.);
}
}

// ================================================================ the cannon
namespace cannon
{
enum : int { Waits, Loads, Shoots, Lands, Goes }; constexpr double Air=4.4;
double Far(const Act& a) { return a.v[0]; }
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g) || Evening(g) || !Spot(g,r,a,3.2,.6,.8,20)) return false;
    for(int n=0;n<14;n++) { const double b=r.Luck()*2.*Pi,d=44.+16.*r.Luck(); const V p=Off(a.x,a.y,b,d); double z=0.; if(!Flat(g,p.x,p.y,4.,.8,z) || OnWay(g,p.x,p.y,5.) || std::abs(z-a.z)>9. || !Roomy(g,p.x,p.y,5.)) continue; bool ok=true; for(double u=.06;ok && u<.99;u+=.05) { const V q=Off(a.x,a.y,b,d*u); const double h=Mix(a.z+2.,z+1.4,u)+26.*4.*u*(1.-u); ok=Terrain(q.x,q.y)+3.<h && !g.Obstructed(q.x,q.y,h-1.,1.2,2.5); } if(!ok) continue; a.yaw=b; a.v[0]=d; a.v[1]=z-a.z; return true; }
    return false;
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false; Taps(a);
    switch(a.phase) {
    case Waits: if(Aboard(r,a,g,a.x,a.y,a.v[2]>.5?28.:110.,left)) r.Goes(a,Loads); else if(left) r.Goes(a,Goes); break;
    case Loads: if(t>4.2) r.Goes(a,Shoots); else if(r.Riders(a)==0) r.Goes(a,Waits); break;
    case Shoots: if(t>Air) r.Goes(a,Lands); break;
    case Lands: if(t>5.) { a.v[2]+=1.; r.Goes(a,a.v[2]>2.5?Goes:Waits); } break;
    default: if(t>4.) r.Ends(a); break;
    }
}
double Tilt(const Act& a,double t) { return a.phase==Waits?.18:a.phase==Loads?.18+.86*Soft((t-.8)/2.2):1.04-.86*Soft((t-1.)/2.)*(a.phase!=Shoots || t>1.); }
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    const double t=clock-a.since,side=k?.55:-.55; if(k>1 || a.phase==Goes || (a.phase==Lands && t>3.4)) return false;
    const V to=Off(a.x,a.y,a.yaw,Far(a)); q.back=8.; q.rise=2.3; q.up={0.,0.,1.};
    if(a.phase<=Loads) { const double e=Tilt(a,t); const V p=Off(a.x,a.y,a.yaw,.2+1.5*std::cos(e),side*.6); q.at={p.x,p.y,a.z+1.15+1.5*std::sin(e)}; q.ahead={std::cos(a.yaw),std::sin(a.yaw),.2}; return true; }
    if(a.phase==Shoots) { const double u=Clamp01(t/Air),d=1.; const V p=Off(a.x,a.y,a.yaw,1.+(Far(a)-1.)*u,side*(.6+d*Bump(u))); q.at={p.x,p.y,Mix(a.z+2.4,a.z+a.v[1]+1.5,u)+26.*4.*u*(1.-u)}; const double turn=u>.25 && u<.75?2.*Pi*Soft((u-.25)/.5):0.; q.ahead={std::cos(a.yaw)*std::cos(turn),std::sin(a.yaw)*std::cos(turn),-std::sin(turn)}; q.up={std::cos(a.yaw)*std::sin(turn),std::sin(a.yaw)*std::sin(turn),std::cos(turn)}; q.back=12.; return true; }
    const double b=std::exp(-1.5*t)*std::abs(std::sin(t*4.6)); q.at={to.x-side*std::sin(a.yaw),to.y+side*std::cos(a.yaw),a.z+a.v[1]+1.25+2.6*b}; q.ahead={std::cos(a.yaw),std::sin(a.yaw),0.}; return true;
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Waits && Stands(g,r) && Away(g.Player(),a.x,a.y)<3.4?Can{Word::Board,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Board(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,2.5}; return a.phase==Waits && a.v[2]<.5; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=a.phase==Waits && a.v[2]<.5?Spring(t/1.):a.phase==Goes?1.-Soft((t-2.)/1.5):1.,e=Tilt(a,t); const V to=Off(a.x,a.y,a.yaw,Far(a)); const double tz=a.z+a.v[1]; const double kick=a.phase==Shoots && t<.6?-.7*Bump(t/.6):0.; const Close c=Nearby(g,a.x,a.y);
    { const V p=Off(a.x,a.y,a.yaw,kick); Prop& w=s.Put(Model::CannonCart,p.x,p.y,a.z,a.yaw,in); w.round=1.1; w.tall=1.1; Prop& b=s.Put(Model::Cannon,p.x,p.y,a.z+1.02*in,a.yaw,in); b.pitch=e; b.squash=a.phase==Loads?1.+.08*std::sin(t*20.)*Clamp01(t-2.6):1.; }
    { Prop& q=s.Put(Model::Pillows,to.x,to.y,tz,a.yaw,in); q.squash=a.phase==Lands?1.-.45*std::exp(-1.5*t)*std::abs(std::cos(t*4.6)):1.; if(a.phase==Waits) { q.round=2.; q.tall=.9; } }
    for(int n=0;n<4;n++) { const double b=a.yaw+Pi*.25+n*Pi*.5; const V p=Off(to.x,to.y,b,3.4); s.Put(Model::Balloon,p.x,p.y,Surface(p.x,p.y)+1.8+.1*std::sin(now*1.5+n),b,.7*in).tint=Bright[n*2%7]; }
    const V w=From(a,-1.7,1.5); s.Who(Role::Clown,470,w.x,w.y,w.z,a.phase==Waits?To(w.x,w.y,c,a.yaw):a.yaw,a.phase==Waits?Act_::Wave:a.phase==Loads?Act_::Point:Act_::Cheer);
    if(a.phase==Waits && a.v[2]<.5 && r.Cue(a,0,.2)) r.Say(Hear::Toot,a.x,a.y,a.z+1.5,1.);
    if(a.phase==Loads) { if(r.Cue(a,0,.6)) r.Say(Hear::Drumroll,a.x,a.y,a.z+1.); if(r.Cue(a,1,.8)) r.Say(Hear::Creak,a.x,a.y,a.z+1.,1.); const double u=Clamp01((t-1.)/3.); const V f=Off(a.x,a.y,a.yaw,-.95); s.Put(Model::Spark,f.x,f.y,a.z+1.2+.35*(1.-u),now*9.,.5).tint=0xffc040u; if(r.Cue(a,2,1.2) || r.Cue(a,3,2.6)) r.Say(Hear::Fizz,f.x,f.y,a.z+1.3,.4); }
    if(a.phase==Shoots) { const V m=Off(a.x,a.y,a.yaw,2.4); if(r.Cue(a,0,.0)) { r.Say(Hear::Bang,m.x,m.y,a.z+2.6,1.2); r.Say(Hear::Confetti,m.x,m.y,a.z+3.2,1.6); } if(r.Cue(a,1,.5)) r.Say(Hear::Cheer,m.x,m.y,a.z+2.); if(r.Cue(a,2,2.)) { const V h=Off(a.x,a.y,a.yaw,Far(a)*.5); r.Say(Hear::Photo,h.x,h.y,a.z+26.); } }
    if(a.phase==Lands) { if(r.Cue(a,0,.0)) { r.Say(Hear::Thud,to.x,to.y,tz+1.,1.4); r.Say(Hear::Squeak,to.x,to.y,tz+1.,1.,1); } if(r.Cue(a,1,.6)) r.Say(Hear::Giggle,to.x,to.y,tz+1.5,1.,2); if(t<4.) for(int n=0;n<22;n++) { const double u=t/4.,b=Dice(n,1)*6.28,f=1.+3.*Dice(n,2)*Soft(u*2.); s.Put(Model::Feather,to.x+f*std::cos(b),to.y+f*std::sin(b),tz+.6+(2.6*Dice(n,3)+1.)*(Soft(u*5.)-u*.9),now+n,1.).roll=std::sin(now*2.+n); } Brings(g,r,a,3,Gift::Cannon,1.); }
    if(a.phase==Goes && r.Cue(a,0,.5)) r.Say(Hear::Goodbye,a.x,a.y,a.z+2.);
}
}

// ================================================================ the sad little cloud
namespace cloud
{
enum : int { Cries, Laughs, Rides, Goes }; constexpr double Long=46.,Low=2.35;
V Floats(const Act& a,double t);
bool Fits(const Game& g,Regie& r,Act& a) { return g.weather.rain<.4 && !Evening(g) && g.Player().z<80. && Spot(g,r,a,3.2,.7,.75) && Open(g,a.x,a.y,8.) && Clear(g,a,Long,Floats); }
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false;
    switch(a.phase) {
    case Cries: a.v[0]+=Taps(a); if(a.v[0]>=5.) r.Goes(a,Laughs); else if(a.lonely>55. || Idle(r,a)>170.) r.Goes(a,Goes); break;
    case Laughs: Taps(a); if(t>3. && Aboard(r,a,g,a.x,a.y,48.,left)) r.Goes(a,Rides); else if(t>3. && left) r.Goes(a,Goes); break;
    case Rides: Taps(a); if(t>Long || r.Riders(a)==0) r.Goes(a,Goes); break;
    default: if(t>12.) r.Ends(a); break;
    }
}
V Floats(const Act& a,double t) { const double e=Soft((t-1.)/9.)*Soft((Long-1.-t)/9.),b=a.yaw-2.*Pi*Soft((t-3.)/(Long-6.)),w=34.*Soft((t-3.)/12.)*Soft((Long-3.-t)/12.); return {a.x+w*(std::cos(b)-std::cos(a.yaw)),a.y+w*(std::sin(b)-std::sin(a.yaw)),a.z+.75+24.*e+1.2*std::sin(t*.7)*e}; }
bool Sits(const Game& g,const Act& a,int k,double clock,Seat& q)
{
    if((a.phase!=Laughs && a.phase!=Rides) || k>1) return false;
    const double t=a.phase==Rides?clock-a.since:0.; const V p=Floats(a,t),n=Floats(a,t+.1); const double yaw=t>4. && t<Long-4.?std::atan2(n.y-p.y,n.x-p.x):a.yaw,floor=std::max({Terrain(p.x,p.y),0.,g.Floor(p.x,p.y,p.z+.6)}); const V o=Off(p.x,p.y,yaw,-.1,k?.62:-.62); q.at={o.x,o.y,std::max(p.z,floor+.6)+1.3}; q.ahead={std::cos(yaw),std::sin(yaw),0.}; q.up={0.,0.,1.}; q.back=9.; q.rise=2.6; return true;
}
Can Offer(const Game& g,const Regie& r,const Act& a) { if(!Stands(g,r) || Away(g.Player(),a.x,a.y)>3.2) return {}; return a.phase==Cries?Can{Word::Tickle,0}:a.phase==Laughs && r.T(a)>2.6?Can{Word::Climb,1}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.n==1) r.Board(g,a); else r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,2.2}; return a.phase<=Laughs; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,b=Since(r,a); const Close c=Nearby(g,a.x,a.y); const double joy=a.phase==Cries?a.v[0]/5.:1.; V p{a.x,a.y,a.z+Low}; double yaw=To(a.x,a.y,c,a.yaw),sq=1.+.04*std::sin(now*2.),size=1.;
    if(a.phase==Cries) { size=Spring(t/1.2); if(r.Cue(a,0,.1)) r.Say(Hear::Call,a.x,a.y,a.z+2.,.8,1); sq+=b<.8?.18*std::sin(b*22.)*std::exp(-4.*b):0.; if(r.Beaten(a)) { r.Say(Hear::Giggle,a.x,a.y,a.z+2.,.6+.1*a.v[0],1); r.Say(Hear::Squeak,a.x,a.y,a.z+2.,.6,a.beats); } if(std::fmod(now,7.)<.03 && joy<.4) r.Say(Hear::Splash,a.x,a.y,a.z+.1,.35); }
    else if(a.phase==Laughs) { const double u=Soft((t-1.6)/1.); p.z=a.z+Mix(Low,.75,u); sq+=t<1.6?.10*std::sin(t*16.):0.; if(r.Cue(a,0,.1)) r.Say(Hear::Giggle,a.x,a.y,a.z+2.,1.3,2); if(r.Cue(a,1,.6)) r.Say(Hear::Magic,a.x,a.y,a.z+2.4,1.); }
    else if(a.phase==Rides) { p=Floats(a,t); const V n=Floats(a,t+.1); if(t>4. && t<Long-4.) yaw=std::atan2(n.y-p.y,n.x-p.x); else yaw=a.yaw; p.z=std::max(p.z,std::max(Terrain(p.x,p.y),0.)+.6); if(r.Cue(a,0,12.)) r.Say(Hear::Photo,p.x,p.y,p.z+1.); s.hums.push_back({Loop::Shimmer,p,.5,1.3}); if(r.Cue(a,1,20.)) r.Say(Hear::Giggle,p.x,p.y,p.z,1.,1); }
    else { const double u=Soft(t/11.); p={a.x+30.*u*std::cos(a.yaw+2.),a.y+30.*u*std::sin(a.yaw+2.),a.z+(a.v[0]>=5.?.75:Low)+42.*u*u}; size=1.-Soft((t-9.)/3.); if(r.Cue(a,0,.4)) r.Say(Hear::Goodbye,p.x,p.y,p.z+1.,.8); if(a.v[0]>=5.) Brings(g,r,a,1,Gift::Cloud,.6); }
    const uint32_t tint=joy<.3?0xa8b4c4u:joy<.7?0xd4dde8u:a.phase==Laughs || a.phase==Rides?0xfff0f6u:0xf4f8fcu; Prop& q=s.Put(joy<.99?Model::CloudSad:Model::CloudGlad,p.x,p.y,p.z,yaw,size); q.tint=tint; q.squash=sq; q.glow=.05+.12*joy;
    // Under it the rain, and where it falls flowers come up.
    const double rain=a.phase==Cries?1.-.8*joy:0.; for(int n=0;n<int(26*rain);n++) { const double u=std::fmod(now*1.4+Dice(n,1),1.),w=1.1*std::sqrt(Dice(n,2)),e=n*2.4; s.Put(Model::Jet,p.x+w*std::cos(e),p.y+w*std::sin(e),p.z-.2-(Low-.1)*u,0.,.09).tint=0x9ad8ffu; }
    for(int n=0;n<12;n++) { const double e=n*2.4,w=.6+1.6*Dice(n,7),grow=a.phase==Cries?Spring((r.clock-a.began-4.-n*1.3)/1.):1.; if(grow<=0.) continue; const V f=Off(a.x,a.y,e,w); const double gone1=a.phase==Goes?1.-Soft((t-8.)/3.):1.; s.Put(Model::Flowers,f.x,f.y,Surface(f.x,f.y),e,(.6+.5*Dice(n,8))*grow*gone1).tint=Bright[n%7]; }
    if(a.phase>=Laughs && a.phase<=Rides) { const double u=a.phase==Laughs?Soft((t-.6)/1.6):1.-Soft((t-3.)/4.); if(u>.01) for(int n=0;n<15;n++) { const double e=Pi*(n+.5)/15.; if(e/Pi>u*1.05) continue; const V f=Off(a.x,a.y,a.yaw+Pi*.5,4.6*std::cos(e)); Prop& m=s.Put(Model::Bow,f.x,f.y,a.z+4.6*std::sin(e),a.yaw+Pi*.5,.5); m.pitch=e+Pi*.5; m.wide=4.6*Pi/15./.5*1.04; m.glow=.5*u; } }
}
}

// ================================================================ the ducklings that fall out of the sky
namespace ducks
{
enum : int { Rain, Follow, Bath, Goes }; constexpr int Many=9;
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g) || g.active!=Foot || !Spot(g,r,a,2.6,.5,.95,20)) return false;            // the bath with their mother
    return true;
}
V Lands(const Act& a,int n) { const double b=n*2.399963+a.Luck(3)*6.; const V p=Off(a.x+a.v[1],a.y+a.v[2],b,2.2+3.2*a.Luck(20+n)); return {p.x,p.y,std::max(Surface(p.x,p.y),0.)}; }
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); Taps(a);
    if(a.phase==Rain && t<.05) { const Body b=Who(g,r.self); a.v[0]=r.self; a.v[1]=b.x-a.x; a.v[2]=b.y-a.y; }
    switch(a.phase) {
    case Rain: if(t>Many*.6+4.6) r.Goes(a,Follow); break;
    case Follow: { const Body b=Who(g,int(a.v[0]+.5)); if(!b.here) { const Close c=Nearby(g,a.x,a.y); a.v[0]=std::max(0,c.who); } if(b.here && std::hypot(b.x-a.x,b.y-a.y)<4.6) r.Goes(a,Bath); else if(t>200. || a.lonely>70.) r.Goes(a,Goes); break; }
    case Bath: if(t>17.) { a.v[3]=1.; r.Goes(a,Goes); } break;
    default: if(t>3.) r.Ends(a); break;
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Bath && Stands(g,r) && Away(g.Player(),a.x,a.y)<4.?Can{Word::Hello,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,3.3}; return a.phase==Follow || a.phase==Bath; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,out=a.phase==Goes?1.-Soft((t-1.2)/1.5):a.phase==Rain?Spring((t-1.)/.9):1.; const Close c=Nearby(g,a.x,a.y); const Body b=Who(g,std::clamp(int(a.v[0]+.5),0,Most-1));
    { Prop& p=s.Put(Model::Pool,a.x,a.y,a.z,a.yaw,out); p.round=a.phase<Goes?2.:0.; p.tall=.5; } { const double e=now*.3; Prop& p=s.Put(Model::Duck,a.x,a.y,a.z+.35+.04*std::sin(now*2.)+(a.phase==Bath?.4*Hop(t,.6)*(t<4.):0.),a.phase==Bath?a.yaw+e:To(a.x,a.y,c,a.yaw),.19*out); p.squash=1.+.04*std::sin(now*3.); }
    if(a.phase==Follow && Beat(r,now,5.5)) r.Say(Hear::Quack,a.x,a.y,a.z+1.,1.05,int(now)%4);
    if(a.phase==Rain && r.Cue(a,0,1.)) r.Say(Hear::Splash,a.x,a.y,a.z+.4,.8);
    // Where he went: one behind the other over the same places.
    auto& way=r.track; if(a.phase==Rain && t<.2) way.clear(); if(b.here && (way.empty() || std::hypot(way.back().x-b.x,way.back().y-b.y)>.22)) { if(!way.empty() && std::hypot(way.back().x-b.x,way.back().y-b.y)>12.) way.clear(); way.push_back({b.x,b.y,b.z,now}); if(way.size()>90) way.erase(way.begin()); }
    const auto along=[&](double d,double& yaw) { V p{b.x,b.y,b.z}; for(size_t i=way.size();i-->0;) { const double e=std::hypot(way[i].x-p.x,way[i].y-p.y); if(e>1.e-6) yaw=std::atan2(p.y-way[i].y,p.x-way[i].x); if(e>=d) { const double u=d/std::max(e,1.e-6); return V{Mix(p.x,way[i].x,u),Mix(p.y,way[i].y,u),0.}; } d-=e; p={way[i].x,way[i].y,0.}; } const V q=Off(p.x,p.y,yaw+Pi,std::min(d,3.)); return q; };
    for(int n=0;n<Many;n++) {
        const V l=Lands(a,n); double x=l.x,y=l.y,z=l.z,yaw=n*1.3,fall=(t-.6*n)/3.8; if(a.phase==Rain) {
            if(fall<=0.) continue;
            if(fall<1.) { z+=26.*(1.-fall); x+=1.2*std::sin(t*1.4+n)*(1.-fall); Prop& p=s.Put(Model::Balloon,x,y,z+1.25,0.,.55); p.tint=Bright[n%7]; Prop& e=s.Put(Model::Rope,x,y,z+.3,0.,.12); e.pitch=Pi*.5; e.wide=.95/.12; } else { z+=.35*Bump((fall-1.)*4.); if(r.Cue(a,1+n,.6*n+3.8)) { r.Say(Hear::Pop,x,y,z+.9,.9,n); r.Say(Hear::Peep,x,y,z+.3,1.,n); } yaw=std::atan2(b.y-y,b.x-x); } }
        else if(a.phase==Follow) { double w=b.yaw; const V p=along(1.35+.52*n,w); const double u=Soft((t-n*.12)/1.5); x=Mix(x,p.x,u); y=Mix(y,p.y,u); z=std::max(g.Floor(x,y,b.z+1.2),0.)+.09*Hop(now+n*.11,.2)*Clamp01(b.speed); yaw=u<1.?std::atan2(p.y-y,p.x-x):w; if(int(now*1.3)%Many==n && Beat(r,now*1.3,1.,1.3)) r.Say(Hear::Peep,x,y,z+.3,.7,n); }
        else { double w=b.yaw; const V p=along(1.35+.52*n,w); const double u=Clamp01((t-n*.35)/.8),e=n*2.*Pi/Many+now*.5,rr=1.35-.35*(n%2); x=Mix(p.x,a.x+rr*std::cos(e),u); y=Mix(p.y,a.y+rr*std::sin(e),u); z=Mix(std::max(g.Floor(x,y,b.z+1.2),0.),a.z+.40,u)+1.3*Bump(u); yaw=e+Pi*.5; if(a.phase==Bath && r.Cue(a,1+n,n*.35+.8)) { r.Say(Hear::Splash,x,y,z,.5); r.Say(Hear::Note,x,y,z,.7,Tune[n%8]); } }
        s.Put(Model::Duckling,x,y,z,yaw,.72*(a.phase==Goes?out:1.));
    }
    if(a.phase==Bath) { if(r.Beaten(a)) { r.Say(Hear::Quack,a.x,a.y,a.z+1.,1.05,a.beats); r.Say(Hear::Splash,a.x,a.y,a.z+.5,1.); } if(r.Cue(a,12,4.4)) { r.Say(Hear::Fanfare,a.x,a.y,a.z+1.5,.6); r.Say(Hear::Confetti,a.x,a.y,a.z+2.); } if(r.Cue(a,13,5.)) r.Say(Hear::Photo,a.x,a.y,a.z+.5); Brings(g,r,a,14,Gift::Ducklings,6.); }
    if(a.phase==Goes && r.Cue(a,0,.2)) r.Say(Hear::Goodbye,a.x,a.y,a.z+1.5,.7);
}
}
}
const Script* MoreOf(Story s)
{
    static const Script all[]={
        {Story::Gnome,"sluipkabouter",1.1,false,120.,gnome::Fits,gnome::Run,gnome::Offer,gnome::Does,gnome::Draw,0,nullptr,gnome::Wants},
        {Story::Bunch,"ballonnen",1.,true,130.,bunch::Fits,bunch::Run,bunch::Offer,bunch::Does,bunch::Draw,2,bunch::Sits,bunch::Wants},
        {Story::Giant,"reus",1.1,true,200.,giant::Fits,giant::Run,giant::Offer,giant::Does,giant::Draw,2,giant::Sits,giant::Wants},
        {Story::Moon,"maan",1.2,true,170.,moon::Fits,moon::Run,moon::Offer,moon::Does,moon::Draw,0,nullptr,moon::Wants},
        {Story::Egg,"ei",1.1,false,170.,egg::Fits,egg::Run,egg::Offer,egg::Does,egg::Draw,0,nullptr,egg::Wants},
        {Story::Mice,"muizen",1.,true,240.,mice::Fits,mice::Run,mice::Offer,mice::Does,mice::Draw,0,nullptr,mice::Wants},
        {Story::Train,"treintje",1.1,true,55.,train::Fits,train::Run,train::Offer,train::Does,train::Draw,4,train::Sits,train::Wants},
        {Story::Fireflies,"vuurvliegjes",1.1,true,20.,glow::Fits,glow::Run,glow::Offer,glow::Does,glow::Draw,0,nullptr,glow::Wants},
        {Story::Cannon,"kanon",1.,true,110.,cannon::Fits,cannon::Run,cannon::Offer,cannon::Does,cannon::Draw,2,cannon::Sits,cannon::Wants},
        {Story::Cloud,"wolkje",1.,true,170.,cloud::Fits,cloud::Run,cloud::Offer,cloud::Does,cloud::Draw,2,cloud::Sits,cloud::Wants},
        {Story::Ducklings,"eendjes",1.,true,200.,ducks::Fits,ducks::Run,ducks::Offer,ducks::Does,ducks::Draw,0,nullptr,ducks::Wants},
    };
    for(const Script& q:all) if(q.what==s) return &q;
    return nullptr;
}
}
