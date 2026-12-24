// And eleven more: the animals that sleep through Vader Jakob, the penguins that wait for a bus, the snails that want to be cheered on, the glutton, the soap
// machine, the letter box that hops, the fish that swim through the air, the slide of rainbow, the sheep that everybody counts, the geese beside his
// aeroplane and the cake that stands there for no reason at all. What a script is: IslandRegie.h; the small tools: IslandRegieHulp.h.
#include "IslandRegieHulp.h"

namespace island::regie
{
using namespace hulp;
namespace
{
using Gift=Regie::Gift;
Prop& Down1(Scene& s,Model m,double x,double y,double z,double yaw,double size,double squash) { Prop& p=s.Put(m,x,y,z,yaw,size); p.squash=squash; return p; }
void Zees(Scene& s,double x,double y,double z,double now,double k,double size) { for(int n=0;n<2;n++) { const double u=std::fmod(now*.30+k*.37+n*.5,1.); s.Put(Model::Zed,x+.35*u,y+.2*std::sin(u*5.),z+1.1*u,0.,size*(.5+.7*u)*Bump(u)).tint=0xbfe0ffu; } }
// Going along behind somebody over the places where he went: every screen its own.
void Trail(Regie& r,const Body& b,double now,bool fresh,double each) { auto& way=r.track; if(fresh) way.clear(); if(!b.here) return; const double d=way.empty()?1.e9:std::hypot(way.back().x-b.x,way.back().y-b.y); if(d<each) return; if(d>each*40.+12.) way.clear(); way.push_back({b.x,b.y,b.z,now}); if(way.size()>90) way.erase(way.begin()); }
V Behind(const Regie& r,const Body& b,double d,double& yaw) { V p{b.x,b.y,b.z}; const auto& way=r.track; for(size_t i=way.size();i-->0;) { const double e=std::hypot(way[i].x-p.x,way[i].y-p.y); if(e>1.e-6) yaw=std::atan2(p.y-way[i].y,p.x-way[i].x); if(e>=d) { const double u=d/std::max(e,1.e-6); return {Mix(p.x,way[i].x,u),Mix(p.y,way[i].y,u),Mix(p.z,way[i].z,u)}; } d-=e; p={way[i].x,way[i].y,way[i].z}; } const V q=Off(p.x,p.y,yaw+Pi,d); return {q.x,q.y,p.z}; }

// ================================================================ Vader Jakob, slaapt gij nog?
namespace choir
{
enum : int { Sleeps, Sings, Bows, Goes }; constexpr double Beat1=.40; constexpr int Notes=32;
// The song in beats: what is sung and when, as steps of the scale (Tune), 99 below the ground note.
struct N1 { double at; int step; };
constexpr N1 Song[Notes]={{0,0},{1,1},{2,2},{3,0},{4,0},{5,1},{6,2},{7,0},{8,2},{9,3},{10,4},{12,2},{13,3},{14,4},{16,4},{16.5,5},{17,4},{17.5,3},{18,2},{19,0},{20,4},{20.5,5},{21,4},{21.5,3},{22,2},{23,0},{24,0},{25,-3},{26,0},{28,0},{29,-3},{30,0}};
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && Spot(g,r,a,3.,.6,.8); }
void Run(Game&,Regie& r,Act& a,double)
{
    const double t=r.T(a);
    switch(a.phase) { case Sleeps: if(a.Count(0,4)==4) { if(r.clock-*std::max_element(a.when.begin(),a.when.begin()+4)>2.2) r.Goes(a,Sings); } else if(a.lonely>55. || Idle(r,a)>200.) r.Goes(a,Goes); break;
    case Sings: Taps(a); if(t>56.*Beat1+1.) { a.v[0]=1.; r.Goes(a,Bows); } break; case Bows: if(t>6.) r.Goes(a,Goes); break; default: if(t>4.) r.Ends(a); break; }
}
V Place(const Act& a,int k) { constexpr double Q[4][2]={{.9,-2.1},{.1,-.75},{.1,.75},{.9,2.1}}; return From(a,Q[k][0],Q[k][1]); }
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(!Stands(g,r)) return {};
    if(a.phase==Sleeps) { int best=-1; double d=2.; for(int k=0;k<4;k++) if(!a.Has(k)) { const V p=Place(a,k); const double e=Away(g.Player(),p.x,p.y); if(e<d) { d=e; best=k; } } if(best>=0) return {Word::Wake,best}; }
    return a.phase==Sings && Away(g.Player(),a.x,a.y)<7.?Can{Word::Hello,9}:Can{};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Wake) r.Deed(g,a,c.n); else r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int who,Goal& to) { if(a.phase!=Sleeps) { const V p=From(a,3.4); to={p.x,p.y,1.5}; return a.phase==Sings; } for(int n=0;n<4;n++) { const int k=(n+who*2)%4; if(!a.Has(k)) { const V p=Place(a,k); to={p.x,p.y,1.3}; return true; } } return false; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); const double in=a.phase==Sleeps?Spring((t-.2)/.9):a.phase==Goes?1.-Soft((t-1.6)/1.4):1.; constexpr Hear Voice[4]={Hear::Croak,Hear::Peep,Hear::Quack,Hear::Hoot};
    { Prop& p=s.Put(Model::Carpet,From(a,-.7,-2.6).x,From(a,-.7,-2.6).y,a.z+.03,a.yaw+Pi*.5,1.); p.wide=1.3*in; }
    for(int k=0;k<4;k++) {
        const V p=Place(a,k); const bool up1=a.Has(k); const double woke=up1?now-a.when[size_t(k)]:-1.; double up=0.,sq=1.,nod=0.; const double yaw=To(p.x,p.y,c,a.yaw);
        if(!up1) { sq=.72+.05*std::sin(now*1.6+k); if(int(now/3.1)%4==k && std::fmod(now,3.1)<.03 && c.d<40.) r.Say(Hear::Snore,p.x,p.y,p.z+.5,.5,k==3?2:0); Zees(s,p.x,p.y,p.z+(k==3?1.4:1.),now,k,.24); if(a.phase==Goes) sq=.7; }
        else if(woke<.9) { up=.8*Bump(woke/.6); sq=1.+.25*Bump(woke/.35); if(r.Fresh(a,k)) { r.Say(Voice[k],p.x,p.y,p.z+.7,1.,k); r.Say(Hear::Pop,p.x,p.y,p.z+1.,.7); } }
        else if(a.phase==Sleeps) up=.10*Hop(now+k*.2,.5);
        // Four voices, each two bars behind the other: a real canon. Every voice remembers its last note, so none is sung twice, however fast the pictures come.
        if(a.phase==Sings) for(int n=0;n<Notes;n++) { const double at=(Song[n].at+8.*k)*Beat1+.3,u=(t-at)/.34; if(u>=0. && u<1.) { up=.26*Bump(u); sq=1.+.16*Bump(u); nod=-.18*Bump(u); if(u<.5 && (a.heard>>(8+k*4)&15)!=n%15+1) { a.heard=(a.heard&~(15<<(8+k*4)))|(n%15+1)<<(8+k*4); r.Say(Voice[k],p.x,p.y,p.z+.7,.8,Song[n].step+4); r.Say(Hear::Note,p.x,p.y,p.z+1.,k==3?.7:1.,(Song[n].step<0?-5:Tune[Song[n].step])+(k==0?-12:k==3?-12:k==1?12:0)); } } }
        if(a.phase==Bows) { nod=.6*Bump((t-.5)/1.4); up=t>2.?.35*Hop(t+k*.15,.4):0.; }
        const double z=p.z+up*in,w=in; if(k==0) { Prop& q=Down1(s,Model::Frog,p.x,p.y,z,yaw,2.4*w,sq); q.pitch=nod; } else if(k==1) { Prop& q=Down1(s,Model::Mouse,p.x,p.y,z,yaw,1.5*w,sq); q.pitch=nod; } else if(k==2) { Prop& q=Down1(s,Model::Duckling,p.x,p.y,z,yaw,1.5*w,sq); q.pitch=nod; }
        else { Prop& q=Down1(s,Model::Owl,p.x,p.y,z,yaw,1.55*w,sq); q.pitch=nod; const V h=Off(p.x,p.y,yaw,std::sin(nod)*.8*w); Prop& e=s.Put(Model::OwlHead,h.x,h.y,z+.52*1.55*w*sq,up1?yaw+.3*std::sin(now*1.3):yaw,1.55*w); e.pitch=nod+(up1?0.:.45); }
        if(!up1 && a.phase==Sleeps) { const V cap=Off(p.x,p.y,yaw,-.02); s.Put(Model::Cap,cap.x,cap.y,z+(k==0?.62:k==1?.80:k==2?.72:1.28)*sq*w,yaw,(k==3?1.2:1.)*w).tint=Bright[k*2]; }
        if(r.Has(Gift::Choir) && false) {}
    }
    if(a.phase==Sleeps && r.Cue(a,0,.2)) r.Say(Hear::Snore,a.x,a.y,a.z+1.,1.2,2);
    if(a.phase==Sings) { if(r.Beaten(a)) {} if(r.Cue(a,1,8.)) r.Say(Hear::Photo,a.x,a.y,a.z); for(int k=0;k<8;k++) { const double b=now*1.2+k*Pi/4.; const V p=Off(a.x,a.y,b,3.6); s.Put(Model::Spark,p.x,p.y,p.z+a.z+1.2+.5*std::sin(now*3.+k*2.),now,.3).tint=Bright[k%7]; } }
    if(a.phase==Bows) { if(r.Cue(a,0,.2)) r.Say(Hear::Cheer,a.x,a.y,a.z+1.); if(r.Cue(a,1,2.)) r.Say(Hear::Confetti,a.x,a.y,a.z+2.); Brings(g,r,a,2,Gift::Choir,1.); }
    if(a.phase==Goes && r.Cue(a,0,.3)) r.Say(a.v[0]>.5?Hear::Goodbye:Hear::Snore,a.x,a.y,a.z+1.,.7,2);
}
}

// ================================================================ the penguins that wait for a bus
namespace penguins
{
enum : int { Waits, Boards, Rides, Party, Goes }; constexpr int Many=5; constexpr double Hopping=.38;
V Floe(const Act& a) { return {a.x+a.v[0],a.y+a.v[1],Surface(a.x+a.v[0],a.y+a.v[1])}; }
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g) || r.pace>24. || g.Player().z>140. || !Spot(g,r,a,2.4,.6,1.)) return false;
    const bool rides=g.active!=Foot;
    for(int n=0;n<26;n++) { const double b=r.Luck()*2.*Pi,d=rides?110.+80.*r.Luck():44.+26.*r.Luck(); const V p=Off(a.x,a.y,b,d); double z=0.; if(!Flat(g,p.x,p.y,5.,.7,z) || OnWay(g,p.x,p.y,5.5) || !Roomy(g,p.x,p.y,5.)) continue; if(rides?!OnWay(g,p.x,p.y,17.):!Walks(g,a.x,a.y,p.x,p.y)) continue; a.v[0]=p.x-a.x; a.v[1]=p.y-a.y; return true; }
    return false;
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Waits: {
        int one=-1,two=-1; for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && !b.flies && std::hypot(b.x-a.x,b.y-a.y)<(b.rides?8.5+b.length*.5:3.8) && b.speed<(b.rides?6.5:9.)) (one<0?one:two)=k;
        if(one>=0 && t>1.2) { a.v[2]=one; a.v[3]=two; r.Goes(a,Boards); } else if(a.lonely>60. || Idle(r,a)>190.) r.Goes(a,Goes); break; }
    case Boards: if(t>Many*Hopping+.7) r.Goes(a,Rides); break;
    case Rides: { const V f=Floe(a); const Body b=Who(g,std::clamp(int(a.v[2]+.5),0,Most-1)); if(b.here) { a.lonely=0.; a.missed=0.; if(std::hypot(b.x-f.x,b.y-f.y)<(b.rides?13.:6.5) && b.z<f.z+9.) { a.v[4]=1.; r.Goes(a,Party); } } else r.Goes(a,Goes); if(t>300.) r.Goes(a,Goes); break; }
    case Party: if(t>16.) r.Goes(a,Goes); break;
    default: if(t>4.) r.Ends(a); break;
    }
}
Can Offer(const Game&,const Regie&,const Act&) { return {}; }
void Does(Game&,Regie&,Act&,Can) {}
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { if(a.phase==Waits) { to={a.x,a.y,3.3}; return true; } const V f=Floe(a); to={f.x,f.y,5.8}; return a.phase==Rides; }
int Carrier(const Act& a,int n) { const int two=int(std::floor(a.v[3]+.5)); return two>=0 && n%2?two:std::clamp(int(a.v[2]+.5),0,Most-1); }
// Where penguin n is while somebody takes them along: in a tower on his head, or on the roof one behind the other.
V Rests(const Game& g,const Act& a,int n,double now,double& yaw,double& lean)
{
    const int who=Carrier(a,n); const bool pair=a.v[3]>-.5; const int row=pair?n/2:n,all=pair?(n%2?2:3):Many; const Body b=Who(g,who); yaw=b.yaw; lean=0.;
    if(b.rides && b.length>2.6) { const double each=std::min(.62,(b.length*.55)/std::max(1,all)); const V p=Off(b.x,b.y,b.yaw,(row-(all-1)*.5)*-each-.1); return {p.x,p.y,b.z+b.high+.05*std::abs(std::sin(now*7.+n*1.7))*Clamp01(b.speed*.1)}; }
    const double sway=(.05+.02*std::min(6.,b.speed))*std::sin(now*4.2)*row; const V p=Off(b.x,b.y,b.yaw,-.03*std::min(6.,b.speed)*row*.5,sway); lean=sway*.4; return {p.x,p.y,b.z+b.high+.47*row};
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); const V f=Floe(a); const double gone=a.phase==Goes?Soft((t-2.)/1.8):0.,in=a.phase==Waits?Spring(t/.9):1.;
    const auto stands=[&](int n) { return From(a,.55+.12*(n%2),-1.5+.62*n); }; const double face=a.yaw;
    // The stop, and far away the ice with its balloon above it, so high that he sees it from here.
    if(a.phase<=Boards || (a.phase==Rides && t<3.)) { const V p=From(a,.2,1.9); s.Put(Model::BusStop,p.x,p.y,p.z,a.yaw,in*(a.phase==Rides?1.-Soft(t/2.):1.)).round=a.phase<Rides?.18:0.; }
    if(a.phase>=Boards) { const double grow=(a.phase==Boards?Spring(t/1.4):1.)*(1.-gone); Prop& p=s.Put(Model::Floe,f.x,f.y,f.z+.02,a.yaw,grow); if(a.phase<Goes) { p.round=0.; } const V h=Off(f.x,f.y,a.yaw+2.2,3.1); Prop& e=s.Put(Model::Igloo,h.x,h.y,Surface(h.x,h.y),std::atan2(f.y-h.y,f.x-h.x),grow); if(a.phase<Goes) { e.round=1.3; e.tall=1.6; }
        if(a.phase<Party) { const double z=f.z+15.+.6*std::sin(now*.8); Prop& q=s.Put(Model::Balloon,f.x,f.y,z,now*.3,5.*grow); q.tint=0x8ad8ffu; q.glow=.25+.35*g.weather.Night(); Prop& w=s.Put(Model::Rope,f.x,f.y,f.z+.2,0.,.5); w.pitch=Pi*.5; w.wide=(z-f.z-2.7)/.5; w.tint=0xffffffu; } }
    if(a.phase==Waits) { if(r.Cue(a,0,.2)) r.Say(Hear::Ring,a.x,a.y,a.z+1.5,1.); if(std::fmod(now,6.5)<.03 && c.d<70.) r.Say(Hear::Honk,a.x,a.y,a.z+1.,.8,int(now)%3); }
    if(a.phase==Boards && r.Cue(a,10,.05)) r.Say(Hear::Ring,a.x,a.y,a.z+1.5,1.);
    if(a.phase==Rides) { if(r.Cue(a,0,1.5)) r.Say(Hear::Photo,Who(g,Carrier(a,0)).x,Who(g,Carrier(a,0)).y,Who(g,Carrier(a,0)).z); }
    const double toward=std::atan2(f.y-Who(g,Carrier(a,0)).y,f.x-Who(g,Carrier(a,0)).x);
    for(int n=0;n<Many;n++) {
        V p=stands(n); double yaw=face,sq=1.,pitch=0.,roll=.10*std::sin(now*2.2+n*1.3),size=.95*in; bool bag=true;
        if(a.phase==Waits) { yaw=c.d<16.?To(p.x,p.y,c,face):face+.9*std::sin(now*.7+n*.1); p.z+=c.d<16.?.16*Hop(now+n*.13,.42):0.; }
        else if(a.phase==Boards) { double w,l; const V q=Rests(g,a,n,now,w,l); const double u=Clamp01((t-n*Hopping)/.62); p={Mix(p.x,q.x,Soft(u)),Mix(p.y,q.y,Soft(u)),Mix(p.z,q.z,u)+1.5*Bump(u)}; yaw=face+Angle(w-face)*u; roll+=l; if(r.Cue(a,n,n*Hopping+.6)) { r.Say(Hear::Squeak,p.x,p.y,p.z+.5,.8,n); r.Say(Hear::Thud,p.x,p.y,p.z,.2); } }
        else if(a.phase==Rides) { double w,l; p=Rests(g,a,n,now,w,l); yaw=w; roll=l+.05*std::sin(now*6.+n); if(n==(a.v[3]>-.5?4:Many-1)) yaw=w+Angle(toward-w); sq=1.+.04*std::sin(now*9.+n); }
        else {
            // Down on the ice, and round and round on their bellies.
            const double far=std::hypot(Who(g,Carrier(a,n)).x-f.x,Who(g,Carrier(a,n)).y-f.y); double w,l; V q=Rests(g,a,n,now,w,l); if(far>45.) q={f.x,f.y,f.z+14.}; const double u=Clamp01((t-n*.3)/.8),b=n*2.*Pi/Many+t*1.35,rr=1.5+.75*(n%2); const V e=Off(f.x,f.y,b,rr); const double land=Clamp01((t-n*.3-.8)/.5);
            p=a.phase==Party?V{Mix(q.x,e.x,Soft(u)),Mix(q.y,e.y,Soft(u)),Mix(q.z,f.z+.13,u)+2.2*Bump(u)}:V{e.x,e.y,f.z+.13}; yaw=u<1.?std::atan2(e.y-q.y,e.x-q.x):b+Pi*.5; pitch=a.phase==Party && t<13.?-1.25*land:-1.25*(1.-Soft((t-13.)/.6))*(a.phase==Party); bag=false; if(a.phase==Party && r.Cue(a,n,n*.3+.75)) { r.Say(Hear::Splash,e.x,e.y,f.z+.2,.4); r.Say(Hear::Squeak,e.x,e.y,f.z+.5,1.,n); }
            if(a.phase==Goes) { size*=1.-gone; yaw=To(p.x,p.y,Nearby(g,p.x,p.y),yaw); p.z+=.2*Hop(now+n*.1,.4); }
        }
        Prop& q=s.Put(Model::Penguin,p.x,p.y,p.z,yaw,size); q.squash=sq; q.pitch=pitch; q.roll=roll; q.tint=Bright[(n*2+1)%7]; if(a.phase==Waits) { q.round=.24; q.tall=.7; }
        if(bag) { const V h=Off(p.x,p.y,yaw,.12,.36*size); s.Put(Model::Suitcase,h.x,h.y,p.z+(a.phase==Waits?0.:.12),yaw,.9*in).tint=Bright[(n*2)%7]; } else if(a.phase==Party) { const V h=Off(f.x,f.y,a.yaw+2.2+.35*(n-2),2.9-.2*(n%2)-.9); s.Put(Model::Suitcase,h.x,h.y,f.z+.1,n,.9*Clamp01((t-1.)*2.)).tint=Bright[(n*2)%7]; }
    }
    if(a.phase==Party) { if(r.Cue(a,10,2.6)) { r.Say(Hear::Fanfare,f.x,f.y,f.z+1.,.6); r.Say(Hear::Confetti,f.x,f.y,f.z+2.5); } if(r.Cue(a,11,4.)) r.Say(Hear::Photo,f.x,f.y,f.z+.5); s.hums.push_back({Loop::Musicbox,f,.6,1.3}); for(int n=0;n<16;n++) { const double u=std::fmod(now*.35+Dice(n,1),1.); const V p=Off(f.x,f.y,n*2.4,3.4*std::sqrt(Dice(n,2))); s.Put(Model::Spark,p.x,p.y,f.z+4.*(1.-u),now+n,.16*Bump(u)).tint=0xeaf6ffu; } }
    if(a.phase==Goes) { if(a.v[4]>.5) Brings(g,r,a,0,Gift::Penguins,.2); if(r.Cue(a,1,.5)) r.Say(Hear::Goodbye,f.x,f.y,f.z+1.,.8); }
}
}

// ================================================================ the snails that want to be cheered on
namespace snails
{
enum : int { Ready, Race, Wins, Goes }; constexpr double Long=9.5;
bool Fits(const Game& g,Regie& r,Act& a)
{
    const Range q=Reach(g,r); double z=0.; if(!Fair(g)) return false;
    int n=0; return Seek(g,r,q.near*.6,q.far*.75,24,[&](double x,double y,double way) { const bool easy=g.active==Foot && n++<16; if(!Flat(g,x,y,2.6,.5,z) || OnWay(g,x,y,3.) || !Roomy(g,x,y,3.) || !Sees(g,x,y,z+1.) || !Open(g,x,y,4.) || (easy && !Straight(g,x,y,2.6))) return false; for(double b:{Pi*.5,-Pi*.5,Pi*.7,-Pi*.7}) if(Path(g,x,y,way+b,Long+2.5,2.1,1.2,.5)) { a.x=x; a.y=y; a.z=z; a.yaw=way+b; return true; } return false; });
}
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); (void)g;
    switch(a.phase) {
    case Ready: if(Taps(a)) { a.v[3+std::clamp(a.struck,0,2)]=r.clock-a.began+3.4; r.Goes(a,Race); } else if(a.lonely>50. || Idle(r,a)>160.) r.Goes(a,Goes); break;
    case Race: {
        if(Taps(a)) a.v[3+std::clamp(a.struck,0,2)]=r.clock-a.began+.95;
        if(t<2.2) break;
        for(int k=0;k<3;k++) { const bool cheered=a.v[size_t(3+k)]>r.clock-a.began; a.v[size_t(k)]+=dt*(cheered?.95:.24+.10*std::sin(r.clock*.7+k*2.1+a.Luck(k)*6.)); }
        for(int k=0;k<3;k++) if(a.v[size_t(k)]>=Long) { a.v[6]=k; r.Goes(a,Wins); break; }
        break; }
    case Wins: if(t>10.) { a.v[7]=1.; r.Goes(a,Goes); } break;
    default: if(t>3.5) r.Ends(a); break;
    }
}
V Snail(const Act& a,int k) { return From(a,a.v[size_t(k)],(k-1)*1.25); }
Can Offer(const Game& g,const Regie& r,const Act& a) { if(!Stands(g,r) || a.phase>Race) return {}; int best=-1; double d=2.7; for(int k=0;k<3;k++) { const V p=Snail(a,k); const double e=Away(g.Player(),p.x,p.y); if(e<d) { d=e; best=k; } } return best<0?Can{}:Can{Word::Cheer,best}; }
void Does(Game& g,Regie& r,Act& a,Can c) { r.Tap(g,a,c.n); }
bool Wants(const Game&,const Regie&,const Act& a,int who,Goal& to) { const int k=who%2?0:2; const V p=Off(Snail(a,k).x,Snail(a,k).y,a.yaw+(k?Pi*.5:-Pi*.5),1.3); to={p.x,p.y,1.}; return a.phase<=Race; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=a.phase==Ready?Spring(t/.9):a.phase==Goes?1.-Soft((t-1.5)/1.6):1.; const Close c=Nearby(g,a.x,a.y); constexpr uint32_t Shell1[3]={0xff4a5au,0xffc22eu,0x3aa8ffu};
    for(int e=0;e<2;e++) for(int k=0;k<2;k++) { const V p=From(a,e?Long+.4:-.7,k?2.3:-2.3); s.Put(Model::Pole,p.x,p.y,p.z,a.yaw,.55*in); Prop& f=s.Put(Model::Flag,p.x,p.y,p.z+1.55*in,a.yaw+.4*std::sin(now*2.+k),.55*in); f.tint=Bright[(k*3+e*2)%7]; }
    { const V p=From(a,Long+.4,-2.3); const double broke=a.phase==Wins?Soft(t/.5):a.phase==Goes?1.:0.; if(broke<.99) { Prop& q=s.Put(Model::Rope,p.x,p.y,p.z+.55*in,a.yaw+Pi*.5,.6); q.wide=4.6/.6*(1.-broke); q.tint=0xff5a5au; } }
    if(a.phase==Ready) { if(r.Cue(a,0,.2)) r.Say(Hear::Toot,a.x,a.y,a.z+1.,1.); } else if(a.phase==Race) { for(int n=0;n<3;n++) if(r.Cue(a,n,.3+.6*n)) r.Say(Hear::Note,a.x,a.y,a.z+1.5,1.,n==2?12:0); if(r.Cue(a,4,2.2)) r.Say(Hear::Bang,a.x,a.y,a.z+1.,.3); if(r.Beaten(a)) { const V p=Snail(a,std::clamp(a.struck,0,2)); r.Say(Hear::Squeak,p.x,p.y,p.z+.6,1.,a.beats); if(a.beats%5==1) r.Say(Hear::Cheer,p.x,p.y,p.z+1.,.6); } if(r.Cue(a,5,7.)) r.Say(Hear::Photo,Snail(a,1).x,Snail(a,1).y,a.z); }
    const int win=int(a.v[6]+.5); for(int k=0;k<3;k++) {
        V p=Snail(a,k); const bool hot=a.phase==Race && t>2.2 && a.v[size_t(3+k)]>r.clock-a.began; const double pace1=hot?11.:3.6; double wide=1.,up=0.,yaw=a.yaw,sq=1.; if(a.phase==Race && t>2.2) { wide=1.+(hot?.16:.08)*std::sin(now*pace1+k); sq=1./wide; if(hot) { up=.05*Hop(now,.12); for(int n=0;n<4;n++) { const double u=std::fmod(now*2.6+n*.25,1.); const V d=Off(p.x,p.y,a.yaw+Pi,.6+.8*u,.25*(n-1.5)); s.Put(Model::Smoke,d.x,d.y,p.z+.1+.25*u,n,.26*Bump(u)).tint=0xf4ead8u; } } } else if(a.phase==Ready) { yaw=a.yaw+.25*std::sin(now*.8+k*2.); sq=1.+.05*std::sin(now*2.+k); }
        if(a.phase==Wins) { yaw=To(p.x,p.y,c,a.yaw); up=(k==win?.75:.28)*Hop(t+k*.17,k==win?.55:.42)*Clamp01(t*2.); if(k==win) yaw+=t*2.2*Soft(t-.5)*(t<5.); }
        Prop& q=s.Put(Model::Snail,p.x,p.y,p.z+up,yaw,.95*in); q.wide=wide; q.squash=sq; q.tint=Shell1[k]; if(a.phase==Ready) { q.round=.4; q.tall=.6; }
        if(a.phase==Wins && k==win) s.Put(Model::Crown,Off(p.x,p.y,yaw,-.10).x,Off(p.x,p.y,yaw,-.10).y,p.z+up+.76+1.4*(1.-Clamp01(t/.8)),yaw,.5);
    }
    // Somebody always comes to look: mice along the side.
    for(int n=0;n<6;n++) { const V p=From(a,1.+n*1.5,n%2?2.5:-2.5); s.Put(Model::Mouse,p.x,p.y,p.z+(a.phase==Race || a.phase==Wins?.22*Hop(now+n*.13,.34):0.),a.yaw+(n%2?-Pi*.5:Pi*.5),.8*in*Clamp01((r.clock-a.began-.3*n)*2.)); }
    if(a.phase==Wins) { const V p=Snail(a,win); if(r.Cue(a,0,.05)) { r.Say(Hear::Fanfare,p.x,p.y,p.z+1.,.7); r.Say(Hear::Confetti,p.x,p.y,p.z+1.8); } if(r.Cue(a,1,1.)) r.Say(Hear::Cheer,p.x,p.y,p.z+1.); Brings(g,r,a,2,Gift::Snail,2.); } if(a.phase==Goes && r.Cue(a,0,.3)) r.Say(Hear::Goodbye,a.x,a.y,a.z+1.,.6);
}
}

// ================================================================ the glutton
namespace glutton
{
enum : int { Hungry, Burps, Small, Goes }; constexpr int All=6; constexpr double Fly=.62;
V Table(const Act& a) { return From(a,2.7,2.9); }
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && Spot(g,r,a,4.3,.7,.9); }
void Run(Game&,Regie& r,Act& a,double)
{
    const double t=r.T(a); if(a.phase==Hungry && a.items==0) { a.items=All; const V p=Table(a); for(int k=0;k<All;k++) a.item[size_t(k)]={p.x,p.y,p.z+.62+.07*k}; }
    if(a.phase==Hungry) for(int k=0;k<All;k++) if(!a.Has(k) && a.holder[size_t(k)]<0) { const V p=Table(a); a.item[size_t(k)]={p.x,p.y,p.z+.62+.07*k}; }
    Taps(a); switch(a.phase) { case Hungry: if(a.Count(0,All)==All) { double last=0.; for(int k=0;k<All;k++) last=std::max(last,a.when[size_t(k)]); if(r.clock-last>2.6) r.Goes(a,Burps); } else if(a.lonely>60. || Idle(r,a)>210.) r.Goes(a,Goes); break; case Burps: if(t>4.6) r.Goes(a,Small); break; case Small: if(t>11.) { a.v[0]=1.; r.Goes(a,Goes); } break; default: if(t>3.4) r.Ends(a); break; }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(g.active!=Foot || g.airborne || r.part.seat>=0) return {};
    if(a.phase==Small && Away(g.Player(),a.x,a.y)<4.5 && r.T(a)>2.) return {Word::Stroke,9};
    if(a.phase!=Hungry) return {};
    if(r.Holds(g,a)>=0) return Away(g.Player(),a.x,a.y)<6.5?Can{Word::Throw,r.Holds(g,a)}:Can{};
    const V p=Table(a); if(Away(g.Player(),p.x,p.y)<2.2) for(int k=All;k-->0;) if(!a.Has(k) && a.holder[size_t(k)]<0) return {Word::Take,k}; return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Take) r.Grab(g,a,c.n); else if(c.word==Word::Throw) { r.Deed(g,a,c.n); r.LetGo(); } else r.Tap(g,a); }
bool Wants(const Game& g,const Regie& r,const Act& a,int,Goal& to) { if(a.phase==Small) { to={a.x,a.y,4.}; return true; } if(a.phase!=Hungry) return false; if(r.Holds(g,a)>=0) { to={a.x,a.y,6.}; return true; } const V p=Table(a); to={p.x,p.y,1.7}; return a.Count(0,All)<All; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); const uint32_t fur=0xb46af0u; double eaten=0.,chew=0.,last=1.e9; for(int k=0;k<All;k++) if(a.Has(k)) { const double q=now-a.when[size_t(k)]-Fly; eaten+=Spring(q/.6); if(q>=0.) last=std::min(last,q); }
    if(last<1.6) chew=std::sin(last*17.)*(1.-last/1.6);
    double size=1.5+.30*eaten,up=0.,sq=1.+.025*std::sin(now*2.)+.10*chew,yaw=To(a.x,a.y,c,a.yaw),x=a.x,y=a.y,roll=0.; const V tb=Table(a); const double in=a.phase==Goes?1.-Soft((t-1.)/1.6):a.phase==Hungry?Spring(t/1.):1.;
    { Prop& p=s.Put(Model::Crate,tb.x,tb.y,tb.z,a.yaw,.72*in); p.round=.5; p.tall=.7; } for(int k=0;k<All;k++) {
        const int h=a.holder[size_t(k)]; if(a.Has(k)) { const double u=(now-a.when[size_t(k)])/Fly; if(u>=1.) { if(r.Fresh(a,k) || r.Cue(a,20+k,1.e9)) {} if(!(a.said[14]>>k&1u)) { a.said[14]|=1u<<k; if(u<2.) { r.Say(Hear::Munch,x,y,a.z+size,.9,k); r.Say(Hear::Thud,x,y,a.z,.5); } } continue; } const V q=a.item[size_t(k)]; const double m=a.z+.62*size; Prop& p=s.Put(Model::Pancake,Mix(q.x,a.x,u),Mix(q.y,a.y,u),Mix(q.z,m,u)+1.6*Bump(u),now*6.,1.25); p.pitch=now*9.; if(r.Fresh(a,k)) r.Say(Hear::Whoosh,q.x,q.y,q.z,.7); }
        else if(h>=0) { const V p=Hands(g,h,now*6.); s.Put(Model::Pancake,p.x,p.y,p.z,now,1.25); } else if(a.items>0 || a.phase==Hungry) s.Put(Model::Pancake,tb.x+.02*std::sin(k*2.),tb.y+.02*std::cos(k*3.),tb.z+(.60+.07*k)*in,k,1.15*in); }
    if(a.phase==Hungry) { if(r.Cue(a,0,.2)) r.Say(Hear::Growl,x,y,a.z+1.5,1.2); if(std::fmod(now,8.)<.03 && last>3.) r.Say(Hear::Growl,x,y,a.z+1.,.8); for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here) for(int i=0;i<a.items;i++) if(a.holder[size_t(i)]==k) { up=.35*Hop(now,.38); sq*=1.+.08*std::sin(now*16.); } }
    if(a.phase==Burps) {       // it comes from far down, and everything comes with it
        const double u=Clamp01(t/2.1); size=1.5+.30*All; if(t<2.1) { sq=1.-.10*u+.05*std::sin(t*22.)*u; size*=1.+.10*u; roll=.05*std::sin(t*13.)*u; for(int k=0;k<3;k++) if(r.Cue(a,k,.2+.65*k)) r.Say(Hear::Boom,x,y,a.z+1.,.5+.2*k,k); } else { const double w=Clamp01((t-2.1)/1.6); size=Mix(size*1.10,.62,Spring(w)); sq=1.+.2*std::sin(t*18.)*(1.-w); up=1.3*Bump(w); if(r.Cue(a,3,2.1)) { r.Say(Hear::Burp,x,y,a.z+2.,1.6); r.Say(Hear::Confetti,x,y,a.z+3.,1.8); } if(r.Cue(a,4,2.7)) r.Say(Hear::Giggle,x,y,a.z+1.,1.,1); if(r.Cue(a,5,3.)) r.Say(Hear::Photo,x,y,a.z);
            for(int k=0;k<9;k++) { const double e=(t-2.1-.06*k)/1.7; if(e<=0. || e>=1.) continue; const V p=Off(x,y,yaw+.5*std::sin(k*2.1),1.2+9.*Soft(e)); s.Put(k%3?Model::Smoke:Model::Star,p.x,p.y,a.z+2.2+3.*e+.6*std::sin(k*1.7),now+k,(.6+1.1*e)*(1.-e)).tint=k%3?0xffe6f6u:Bright[k%7]; } } }
    if(a.phase==Small || a.phase==Goes) { size=.62*(a.v[0]>.5 || a.phase==Small?1.:0.)+(a.phase==Goes && a.v[0]<.5?1.5+.30*eaten:0.); up=.35*Hop(now,.42); const double b=now*1.3; if(a.phase==Small) { const V p=Off(a.x,a.y,b,1.6); x=p.x; y=p.y; yaw=b+Pi*.5; if(t<2.5) r.Cue(a,1,2.4); if(c.d<3.) yaw+=0.; if(r.Beaten(a)) { r.Say(Hear::Squeak,x,y,a.z+.6,1.,a.beats); r.Say(Hear::Goodbye,x,y,a.z+.8,.4); } if(r.Cue(a,0,.4)) r.Say(Hear::Giggle,x,y,a.z+.6,.9,1); Brings(g,r,a,2,Gift::Glutton,2.); } else { const V p=Off(a.x,a.y,a.yaw+Pi,9.*Soft(t/2.6)); x=p.x; y=p.y; yaw=a.yaw+Pi; roll=0.; if(r.Cue(a,0,.3)) r.Say(Hear::Goodbye,x,y,a.z+.8,.7); } size*=a.phase==Goes?1.-Soft((t-1.8)/1.):1.; }
    Prop& p=s.Put(Model::Fuzzy,x,y,(a.phase>=Small?Surface(x,y):a.z)+up,yaw,size*(a.phase==Hungry?in:1.)); p.squash=sq; p.roll=roll; p.tint=fur; if(a.phase<=Burps) { p.round=.52*size; p.tall=1.2*size; }
}
}

// ================================================================ the soap machine
namespace soap
{
enum : int { Waits, Floats, Rides, Goes }; constexpr double Long=42.; constexpr int Pumps=4;
double Full(const Act& a) { return a.v[1]<.5?.62:a.v[1]<1.5?.80:1.45; }
V Drift(const Act& a,double t);
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && g.weather.wind<.8 && g.Player().z<80. && Spot(g,r,a,3.4,.6,.85) && Open(g,a.x,a.y,8.) && Clear(g,a,Long,Drift); }
V Mouth(const Act& a) { V p=From(a,1.55); p.z=a.z+1.25; return p; }
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false;
    switch(a.phase) {
    case Waits:
        if(a.v[1]>1.5 && a.v[0]>=Pumps) { Taps(a); if(Aboard(r,a,g,a.x,a.y,45.,left)) r.Goes(a,Rides); else if(left) r.Goes(a,Goes); break; }
        a.v[0]=std::min(double(Pumps),a.v[0]+Taps(a)); if(Ready(r,a,a.v[0]>=Pumps && a.v[1]<1.5,.9)) r.Goes(a,Floats); else if(a.lonely>55. || Idle(r,a)>150.) r.Goes(a,Goes); break;
    case Floats: Taps(a); if(t>6.4) { a.v[0]=0.; a.v[1]+=1.; r.Goes(a,Waits); } break;
    case Rides: Taps(a); if(t>Long || r.Riders(a)==0) r.Goes(a,Goes); break;
    default: if(t>4.) r.Ends(a); break;
    }
}
V Drift(const Act& a,double t) { const V m=Mouth(a); const double e=Soft((t-.5)/9.)*Soft((Long-t)/10.),b=a.yaw+2.*Pi*Soft((t-3.)/(Long-6.)),w=20.*Soft((t-3.)/10.)*Soft((Long-3.-t)/10.); return {m.x+w*(std::cos(b)-std::cos(a.yaw))+1.5*std::sin(t*.8)*e,m.y+w*(std::sin(b)-std::sin(a.yaw))+1.5*std::cos(t*.63)*e-1.5*e,a.z+1.55+23.*e+1.1*std::sin(t*.9)*e}; }
bool Sits(const Game& g,const Act& a,int k,double clock,Seat& q)
{
    if(k>1 || !(a.phase==Rides || (a.phase==Waits && a.v[1]>1.5 && a.v[0]>=Pumps))) return false;
    const double t=a.phase==Rides?clock-a.since:0.; const V p=Drift(a,t); const double yaw=a.yaw+.5*t*.35,floor=std::max({Terrain(p.x,p.y),0.,g.Floor(p.x,p.y,p.z+.6)}); const V o=Off(p.x,p.y,yaw,0.,k?.42:-.42); q.at={o.x,o.y,std::max(p.z,floor+1.4)-.35}; q.ahead={std::cos(yaw),std::sin(yaw),0.}; q.up={.12*std::sin(clock*1.1),.12*std::cos(clock*.9),1.}; q.back=8.; q.rise=2.; return true;
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(r.part.seat>=0 && r.part.owner==a.owner) return a.phase==Rides && r.aboard>2.?Can{Word::Pop,1}:Can{};
    if(a.phase!=Waits || !Stands(g,r)) return {};
    if(a.v[1]>1.5 && a.v[0]>=Pumps) { const V m=Mouth(a); return Away(g.Player(),m.x,m.y)<3.2?Can{Word::Climb,0}:Can{}; }
    const V p=From(a,-.9,.4); return a.v[0]<Pumps && Away(g.Player(),p.x,p.y)<2.6?Can{Word::Pump,2}:Can{};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Pop) { r.Say(Hear::Pop,g.Player().x,g.Player().y,g.Player().z+1.,1.5); r.Drop(g); } else if(c.word==Word::Climb) r.Board(g,a); else r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { if(a.phase!=Waits) return false; const bool big=a.v[1]>1.5 && a.v[0]>=Pumps; const V p=big?Mouth(a):From(a,-1.7,.6); to={p.x,p.y,big?2.6:1.3}; return true; }
void Bub(Scene& s,double x,double y,double z,double now,double size,double sq=1.) { Prop& p=s.Put(Model::Bubble,x,y,z,now*.4,size); p.squash=sq; p.wide=1./std::sqrt(sq); p.glow=.5; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,b=Since(r,a),in=a.phase==Waits && a.v[1]<.5?Spring(t/.9):a.phase==Goes?1.-Soft((t-2.)/1.5):1.; const V m=Mouth(a); const double push=a.phase==Waits && b<.45?Bump(b/.45):0.;
    { Prop& p=s.Put(Model::Blower,a.x,a.y,a.z,a.yaw,in); p.squash=1.-.12*push; p.round=.75; p.tall=1.4; Prop& h=s.Put(Model::BlowerArm,From(a,-.62).x,From(a,-.62).y,a.z+1.05*in,a.yaw,in); h.pitch=-.35+.75*push; }
    for(int n=0;n<9;n++) { const double u=std::fmod(now*.16+n/9.,1.); const V p=Off(m.x,m.y,a.yaw+.9*std::sin(n*2.),.3+4.5*u,.4*std::sin(now+n)); Bub(s,p.x,p.y,m.z+.2+3.4*u+.2*std::sin(now*1.4+n),now+n,(.07+.13*Dice(n,1))*Clamp01(u*8.)*(u<.97)*in); }
    if(a.phase==Waits) {
        if(r.Cue(a,0,.2) && a.v[1]<.5) r.Say(Hear::Bubbles,m.x,m.y,m.z,1.);
        if(r.Beaten(a)) { r.Say(Hear::Heave,a.x,a.y,a.z+1.,1.,a.beats); r.Say(Hear::Bubbles,m.x,m.y,m.z,.7+.15*a.v[0]); }
        const double full=a.v[0]>=1.?Full(a)*(.30+.70*Mix((a.v[0]-1.),a.v[0],Spring(b/.5))/Pumps):0.; if(full>0.) { const double w=1.+.10*std::sin(now*5.)*(.4+std::exp(-3.*b)); const bool big=a.v[1]>1.5 && a.v[0]>=Pumps; const V p=big?Drift(a,0.):V{m.x+(full-.1)*std::cos(a.yaw),m.y+(full-.1)*std::sin(a.yaw),m.z}; Bub(s,p.x,p.y,p.z,now,full,w); }
        if(a.v[1]<1.5 && a.v[0]>=2.) { const V p{m.x+.5*std::cos(a.yaw),m.y+.5*std::sin(a.yaw),m.z-.28}; const double z=.8*Clamp01((a.v[0]-1.)/3.); if(a.v[1]<.5) s.Put(Model::Hedgehog,p.x,p.y,p.z,a.yaw,1.4*z); else s.Put(Model::Frog,p.x,p.y,p.z,a.yaw,1.5*z); }
    }
    if(a.phase==Floats) {      // up it goes with somebody in it, and pop: down he comes on his little umbrella of a balloon
        const double up=Soft(t/3.8),h=7.*up,x=m.x+(Full(a)+2.6*up)*std::cos(a.yaw)+.4*std::sin(t*1.6),y=m.y+(Full(a)+2.6*up)*std::sin(a.yaw)+.4*std::cos(t*1.3); if(r.Cue(a,0,.05)) r.Say(Hear::Bubbles,m.x,m.y,m.z,1.); if(r.Cue(a,1,4.)) { r.Say(Hear::Pop,x,y,m.z+h,1.4); r.Say(a.v[1]<.5?Hear::Peep:Hear::Croak,x,y,m.z+h,1.); }
        const double fall=Clamp01((t-4.)/2.1),z=Mix(m.z+h-.25,Surface(x,y),fall); if(t<4.) Bub(s,x,y,m.z+h,now,Full(a),1.+.07*std::sin(now*4.)); else { Prop& p=s.Put(Model::Balloon,x,y,z+1.15,0.,.5*Spring((t-4.)/.4)*(1.-Soft((t-6.1)/.25))); p.tint=0xff86c0u; }
        const Model who=a.v[1]<.5?Model::Hedgehog:Model::Frog; Prop& q=s.Put(who,x,y,z,a.yaw+t*1.5*(t<4.),1.4); q.roll=t<4.?.5*std::sin(t*2.):0.; if(r.Cue(a,2,6.1)) { r.Say(Hear::Thud,x,y,z,.3); r.Say(Hear::Giggle,x,y,z+.5,.8,1); }
    }
    if(a.phase==Rides) { V p=Drift(a,t); const double floor=std::max({Terrain(p.x,p.y),0.}); p.z=std::max(p.z,floor+1.4); Bub(s,p.x,p.y,p.z+.15,now,1.45,1.+.05*std::sin(now*2.6)); if(r.Cue(a,0,.1)) r.Say(Hear::Whoosh,p.x,p.y,p.z,.8); if(r.Cue(a,1,9.)) r.Say(Hear::Photo,p.x,p.y,p.z); s.hums.push_back({Loop::Shimmer,p,.6,1.}); for(int n=0;n<8;n++) { const double e=now*.5+n*Pi/4.; Bub(s,p.x+(3.+.8*std::sin(now+n))*std::cos(e),p.y+(3.+.8*std::sin(now+n))*std::sin(e),p.z+1.3*std::sin(now*.7+n*2.),now,.16+.1*Dice(n,4)); } }
    if(a.phase==Goes) { if(r.Cue(a,0,.05) && a.v[1]>1.5) r.Say(Hear::Pop,m.x,m.y,m.z,1.2); if(a.v[0]>=Pumps && a.v[1]>1.5) Brings(g,r,a,1,Gift::Bubbles,.4); if(r.Cue(a,2,1.)) r.Say(Hear::Goodbye,a.x,a.y,a.z+1.5,.7); }
}
}

// ================================================================ the letter box that hops
namespace post
{
enum : int { Comes, Waits, Last, Goes };
V Door(const Act& a,int k) { return {a.x+a.v[size_t(1+k*2)],a.y+a.v[size_t(2+k*2)],Surface(a.x+a.v[size_t(1+k*2)],a.y+a.v[size_t(2+k*2)])}; }
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g) || r.pace>9. || !Spot(g,r,a,1.6,.5,.7)) return false;
    double turn=r.Luck()*6.28; int n=0; for(int tries=0;tries<36 && n<3;tries++) { const double b=turn+2.1*n+(r.Luck()-.5)*1.5,d=10.+11.*r.Luck(); const V p=Off(a.x,a.y,b,d); double z=0.; if(!Flat(g,p.x,p.y,1.2,.5,z) || OnWay(g,p.x,p.y,1.6) || !Walks(g,a.x,a.y,p.x,p.y) || !Roomy(g,p.x,p.y,1.8)) continue; a.v[size_t(1+n*2)]=p.x-a.x; a.v[size_t(2+n*2)]=p.y-a.y; n++; }
    return n==3;
}
void Run(Game&,Regie& r,Act& a,double)
{
    const double t=r.T(a); Taps(a); if(a.phase==Waits) { a.items=3; for(int k=0;k<3;k++) if(!a.Has(k) && a.holder[size_t(k)]<0) { const V p=From(a,.5,-.35+.35*k); a.item[size_t(k)]={p.x,p.y,a.z+.95}; } }
    switch(a.phase) { case Comes: if(t>4.8) r.Goes(a,Waits); break; case Waits: if(a.Count(0,3)==3) { const double last=std::max({a.when[0],a.when[1],a.when[2]}); if(r.clock-last>2.8) r.Goes(a,Last); } else if(a.lonely>60. || Idle(r,a)>240.) r.Goes(a,Goes); break; case Last: if(t>9.) { a.v[0]=1.; r.Goes(a,Goes); } break; default: if(t>4.) r.Ends(a); break; }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(g.active!=Foot || g.airborne || a.phase!=Waits) return {};
    if(const int h=r.Holds(g,a);h>=0) { const V d=Door(a,h); return Away(g.Player(),d.x,d.y)<2.6?Can{Word::Give,h}:Can{}; }
    if(Away(g.Player(),a.x,a.y)<2.3) for(int k=0;k<3;k++) if(!a.Has(k) && a.holder[size_t(k)]<0) return {Word::Take,k};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Take) r.Grab(g,a,c.n); else { r.Deed(g,a,c.n); r.LetGo(); } }
bool Wants(const Game& g,const Regie& r,const Act& a,int,Goal& to) { if(a.phase!=Waits) return false; if(const int h=r.Holds(g,a);h>=0) { const V d=Door(a,h); to={d.x,d.y,1.9}; return true; } for(int k=0;k<3;k++) if(!a.Has(k) && a.holder[size_t(k)]<0) { to={a.x,a.y,1.7}; return true; } return false; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); constexpr uint32_t Ink[3]={0xffc22eu,0x3aa8ffu,0x5ad05au}; double x=a.x,y=a.y,z=a.z,yaw=To(a.x,a.y,c,a.yaw),up=0.,sq=1.,size=1.;
    if(a.phase==Comes) { const double each=.6,u=Clamp01(t/4.8),hops=std::floor(t/each),f=t/each-hops; const V p=Off(a.x,a.y,a.yaw+Pi*.8,13.*(1.-std::min(1.,(hops+Soft(f))*each/4.8))); x=p.x; y=p.y; z=Surface(x,y); up=.7*Bump(f)*(u<1.); sq=f<.15?.85:1.05; yaw=std::atan2(a.y-y,a.x-x); size=Spring(t/.5); if(int(hops)!=a.heard-500) { a.heard=int(hops)+500; r.Say(Hear::Thud,x,y,z,.45); } if(r.Cue(a,0,.3)) r.Say(Hear::Ring,x,y,z+1.2,1.); }
    else if(a.phase==Waits) { sq=1.+.04*std::sin(now*3.); if(r.Cue(a,0,.1)) { r.Say(Hear::Pop,x,y,z+1.2,1.); r.Say(Hear::Babble,x,y,z+1.2,1.,2); } }
    else if(a.phase==Last) { sq=t<1.4?1.-.12*std::abs(std::sin(t*9.)):1.; up=t>1.4?.4*Hop(t,.45):0.; if(r.Cue(a,0,1.4)) { r.Say(Hear::Fanfare,x,y,z+1.5,.7); r.Say(Hear::Pop,x,y,z+1.5,1.4); } const double e=Spring((t-1.4)/.8); if(t>1.4) { const V p=From(a,.9); Prop& q=s.Put(Model::Letter,p.x,p.y,a.z+2.2+.1*std::sin(now*2.),To(p.x,p.y,c,a.yaw),2.6*e); q.tint=0xffd23cu; q.glow=.25; for(int n=0;n<9;n++) { const double u=std::fmod(now*.4+n/9.,1.); const V h=Off(p.x,p.y,n*2.4,.4+1.3*u); s.Put(Model::Heart,h.x,h.y,a.z+2.3+1.9*u,To(h.x,h.y,c,a.yaw),.42*Bump(u)).glow=.5; } } if(r.Cue(a,1,2.)) r.Say(Hear::Photo,x,y,z+.5); if(r.Cue(a,2,2.)) r.Say(Hear::Confetti,x,y,z+2.5); Brings(g,r,a,3,Gift::Post,3.); }
    else { const double f=t/.6-std::floor(t/.6); const V p=Off(a.x,a.y,a.yaw+Pi*.8,3.6*(std::floor(t/.6)+Soft(f))); x=p.x; y=p.y; z=Surface(x,y); up=.7*Bump(f); yaw=a.yaw+Pi*.8; size=1.-Soft((t-2.8)/1.1); if(r.Cue(a,0,.2)) r.Say(Hear::Goodbye,x,y,z+1.,.8); if(r.Cue(a,1,.6) || r.Cue(a,2,1.2) || r.Cue(a,3,1.8)) r.Say(Hear::Thud,x,y,z,.4); }
    { Prop& p=s.Put(Model::Letterbox,x,y,z+up,yaw,size); p.squash=sq; p.tint=0xff3a3au; if(a.phase==Waits || a.phase==Last) { p.round=.4; p.tall=1.4; } }
    if(a.phase==Comes) return;
    for(int k=0;k<3;k++) {
        const V d=Door(a,k); const bool got=a.Has(k); const double e=got?now-a.when[size_t(k)]:0.,in=(a.phase==Waits?Spring((t-.3-.25*k)/.8):1.)*(a.phase==Goes?1.-Soft((t-1.5)/1.5):1.); const Close n=Nearby(g,d.x,d.y); const double yd=std::atan2(a.y-d.y,a.x-d.x); bool mine1=false; if(const int h=a.holder[size_t(k)];h>=0) mine1=true;
        const double hop=got?(e<5.?.5*Hop(e,.45):0.):mine1?.45*Hop(now,.36):.05*Hop(now+k,.6); const V w=Off(d.x,d.y,yd,k==1?0.:.85,k==1?0.:.6); const double face=To(w.x,w.y,n,yd);
        if(k==0) { Prop& p=s.Put(Model::Stump,d.x,d.y,d.z,yd,1.05*in); p.round=.6; p.tall=.6; s.Put(Model::Mouse,w.x,w.y,d.z+hop,face,1.25*in); } else if(k==1) { Prop& p=s.Put(Model::Pole,d.x,d.y,d.z,yd,.62*in); p.round=.15; p.tall=1.5; Prop& o=s.Put(Model::Owl,d.x,d.y,d.z+1.86*in+hop*.6,yd,1.35*in); (void)o; s.Put(Model::OwlHead,d.x,d.y,d.z+(1.86+.70)*in+hop*.6,yd+std::clamp(Angle(face-yd),-1.5,1.5),1.35*in); } else { Prop& p=s.Put(Model::Toadstool,d.x,d.y,d.z,yd,2.1*in); p.round=.4; p.tall=1.3; secret::Gnome(s,w.x,w.y,d.z,face,.95*in,0x3f8fe0u,Ink[2],hop); }
        { Prop& p=s.Put(Model::Balloon,d.x-.5*std::sin(yd),d.y+.5*std::cos(yd),d.z+(k==1?3.6:2.8)+.1*std::sin(now+k),0.,.85*in); p.tint=Ink[k]; p.glow=.2; }
        if(mine1 && Beat(r,now,2.6)) r.Say(k==0?Hear::Peep:k==1?Hear::Hoot:Hear::Babble,d.x,d.y,d.z+1.,1.3,k);
        if(r.Fresh(a,k)) { r.Say(Hear::Chime,d.x,d.y,d.z+1.,1.,k); r.Say(Hear::Confetti,d.x,d.y,d.z+1.5,.7); r.Say(k==0?Hear::Peep:k==1?Hear::Hoot:Hear::Giggle,d.x,d.y,d.z+1.,1.,1); }
        if(got && e<5.) for(int i=0;i<5;i++) { const double u=std::fmod(e*.5+i*.2,1.); const V h=Off(d.x,d.y,i*1.3,.3+.8*u); s.Put(Model::Heart,h.x,h.y,d.z+(k==1?2.6:1.4)+1.4*u,face,.3*Bump(u)*Clamp01(5.-e)); }
        if(a.phase==Waits && !got) { const int h=a.holder[size_t(k)]; if(h>=0) { const V p=Hands(g,h,now*6.); s.Put(Model::Letter,p.x,p.y,p.z+.15,now*.8,1.15).tint=Ink[k]; } else { const V p=Off(x,y,yaw,.30,-.30+.30*k); Prop& q=s.Put(Model::Letter,p.x,p.y,z+.98+.06*std::sin(now*4.+k),yaw,.62); q.tint=Ink[k]; q.roll=.25*(k-1)+.1*std::sin(now*3.+k); } }
    }
}
}

// ================================================================ the fish that swim through the air
namespace skyfish
{
enum : int { Swims, Whale1, Goes }; constexpr int Many=30;
constexpr double Clear=4.7,Length=.72;       // never nearer than that to the line from the lens to him; and how long a fish is
// They swim round him, so round his lens too: beside the line between the two, and over it in a bow. The nearer, the further it is put aside; from twice that distance on nothing changes.
V Aside(const V& p,const V& eye,const V& him)
{
    const V w{him.x-eye.x,him.y-eye.y,him.z-eye.z}; const double l2=w.x*w.x+w.y*w.y+w.z*w.z,u=l2>1.e-4?Clamp01(((p.x-eye.x)*w.x+(p.y-eye.y)*w.y+(p.z-eye.z)*w.z)/l2):0.; const V q{eye.x+w.x*u,eye.y+w.y*u,eye.z+w.z*u};
    V o{p.x-q.x,p.y-q.y,p.z-q.z}; const double d=std::sqrt(o.x*o.x+o.y*o.y+o.z*o.z); if(d>=2.*Clear) return p;
    if(o.z<0.) o.z*=1.-2.*Soft((2.*Clear-d)/Clear);          // the ground is under them: up, not down
    if(l2>1.e-4) { const double along=(o.x*w.x+o.y*w.y+o.z*w.z)/l2; if((u>0. && u<1.) || (u<=0. && along>0.) || (u>=1. && along<0.)) { o.x-=w.x*along; o.y-=w.y*along; o.z-=w.z*along; } }
    const double e=std::sqrt(o.x*o.x+o.y*o.y+o.z*o.z),to=Clear+d*d/(4.*Clear); if(e<1.e-3) return {q.x,q.y,q.z+to};
    return {q.x+o.x/e*to,q.y+o.y/e*to,q.z+o.z/e*to};
}
bool Fits(const Game& g,Regie& r,Act& a) { if(!Fair(g) || r.pace>34. || g.Aloft() || g.Swimming()) return false; const Body b=Who(g,r.self); const Pose& p=g.Player(); if(g.Obstructed(p.x,p.y,p.z+3.2,3.5,3.)) return false; const V q=Off(b.x,b.y,r.look<1.e8?r.look:b.yaw,18.); a.x=q.x; a.y=q.y; a.z=b.z; a.yaw=b.yaw; a.v[0]=r.self; return Sees(g,q.x,q.y,b.z+4.); }
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); Taps(a); Body b=Who(g,std::clamp(int(a.v[0]+.5),0,Most-1)); if(!b.here) { const Close c=Nearby(g,a.x,a.y); if(c.who>=0) { a.v[0]=c.who; b=c.b; } }
    if(b.here && a.phase<Goes && t>1. && std::hypot(b.x-a.x,b.y-a.y)>60.) { const Close c=Nearby(g,a.x,a.y); if(c.who>=0 && c.d<60.) { a.v[0]=c.who; b=c.b; } else { r.Ends(a); return; } }          // he is somewhere else all at once
    if(b.here && a.phase<Goes) { a.x=b.x; a.y=b.y; a.z=b.z; }
    // Something else begins, or he goes in somewhere: then they swim on. (A menu or the photo camera is not something else.)
    a.v[5]=int(a.v[0]+.5)==r.self && !r.busy && !r.Calm(g)?a.v[5]+dt:0.; if(a.phase<Goes && a.v[5]>2.5) { r.Goes(a,Goes); return; }
   
    if(a.phase==Swims && (t>40. || (t>8. && r.pace>40.))) { a.v[1]=b.x; a.v[2]=b.y; a.v[3]=b.yaw+Pi*.5; r.Goes(a,b.flies?Goes:Whale1); } else if(a.phase==Whale1 && t>25.) { a.v[4]=1.; r.Goes(a,Goes); } else if(a.phase==Goes && t>7.) r.Ends(a);
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Swims && r.T(a)>3. && Stands(g,r)?Can{Word::Hello,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act&,int,Goal&) { return false; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,b1=Since(r,a); const Body b=Who(g,std::clamp(int(a.v[0]+.5),0,Most-1)); const double fast=Soft(b.speed/7.),burst=b1<2.?Bump(b1/2.):0.; const double floor=std::max(Terrain(b.x,b.y),0.);
    if(a.phase==Swims && r.Cue(a,0,.1)) r.Say(Hear::Bubbles,b.x,b.y,b.z+3.,1.2);
    if(a.phase==Swims && r.Cue(a,1,9.)) r.Say(Hear::Photo,b.x,b.y,b.z);
    if(r.Beaten(a)) r.Say(Hear::Twinkle,b.x,b.y,b.z+3.,.5,a.beats);          // small: the rays hid the fish
    const Pose me=g.Real(); const V eye=r.Lens(g),him{me.x,me.y,me.z+.9}; const double far=std::max(3.5,std::sqrt((him.x-eye.x)*(him.x-eye.x)+(him.y-eye.y)*(him.y-eye.y)+(him.z-eye.z)*(him.z-eye.z)));
    for(int n=0;n<Many;n++) {
        const int school=n%3; const double rr=(3.4+1.5*school+.8*Dice(n,1))*(1.+.8*burst),dir=school%2?-1.:1.,e=n*2.4+dir*now*(.85-.15*school),h=(1.9+1.1*school+.9*Dice(n,2)+.35*std::sin(now*1.3+n))*(1.+.35*burst); V o{b.x+rr*std::cos(e),b.y+rr*std::sin(e),0.}; double yaw=e+dir*Pi*.5;
        // Beside him when he drives: a stream on either side, never before his eyes.
        const double side=(n%2?1.:-1.)*(b.length*.32+2.4+1.5*Dice(n,3)+.4*std::sin(now*1.7+n)),along=-6.+13.*Dice(n,4)+1.4*std::sin(now*.6+n*1.3); const V q=Off(b.x,b.y,b.yaw,along,side); const V p{Mix(o.x,q.x,fast),Mix(o.y,q.y,fast),0.}; yaw+=Angle(b.yaw-yaw)*fast; double z=b.z+h; z=std::max(z,floor+.8);
        double x=p.x,y=p.y,size=(.55+.45*Dice(n,5))*(school==2?1.3:1.); if(a.phase==Swims) { const double u=Soft((t-n*.08)/2.6); const V f=Off(b.x,b.y,a.yaw+(n%2?1.9:-1.9),26.); x=Mix(f.x,x,u); y=Mix(f.y,y,u); z=Mix(z+7.,z,u); if(u<1.) yaw=std::atan2(p.y-f.y,p.x-f.x); size*=Clamp01(u*5.); } else if(a.phase==Goes) { const double u=Soft((t-n*.05)/5.); const V f=Off(x,y,a.yaw,60.*u); x=f.x; y=f.y; z+=30.*u*u; yaw=a.yaw; size*=1.-Soft((t-4.5)/2.); }
        { const V o1=Aside({x,y,z},eye,him); x=o1.x; y=o1.y; z=std::max(o1.z,floor+.8); size=std::min(size,1.2*std::sqrt((x-eye.x)*(x-eye.x)+(y-eye.y)*(y-eye.y)+(z-eye.z)*(z-eye.z))/(far*Length)); }          // and never bigger on his screen than he is himself
        Prop& q1=s.Put(Model::Fish,x,y,z,yaw+.16*std::sin(now*8.+n*2.),size); q1.tint=Bright[(n*3+school)%7]; q1.roll=.12*std::sin(now*2.+n); q1.glow=.12+.3*g.weather.Night();
        if(n%5==0) { const double u=std::fmod(now*.5+n*.13,1.); s.Put(Model::Bubble,x,y,z+.3+2.4*u,0.,(.08+.05*Dice(n,6))*Bump(u*.95+.03)*size).glow=.4; }
    }
    if(a.phase==Whale1) {      // and then the light goes for a moment: it is the biggest one of all
        const double u=t/25.,d=-95.+190.*u; const V p=Off(a.v[1],a.v[2],a.v[3],d); const double z=std::max({a.z,Terrain(p.x,p.y)})+23.+2.*std::sin(t*.5),sway=.05*std::sin(t*1.1); Prop& w=s.Put(Model::Whale,p.x,p.y,z,a.v[3]+sway,1.15*Clamp01(t*.8)*Clamp01((25.-t)*.8)); w.pitch=.07*std::sin(t*.7); w.roll=.06*std::sin(t*.5); w.glow=.08;
        const V k=Off(p.x,p.y,a.v[3]-.0,-9.,9.); Prop& c=s.Put(Model::Calf,k.x,k.y,z-3.+1.5*std::sin(t*.9),a.v[3]+.1*std::sin(t*1.7),1.15*Clamp01(t*.8)*Clamp01((25.-t)*.8)); c.pitch=.14*std::sin(t*1.1);
        if(r.Cue(a,0,1.5)) r.Say(Hear::Song,p.x,p.y,z,1.6);
        if(r.Cue(a,1,9.)) r.Say(Hear::Song,p.x,p.y,z,1.4,1);
        if(r.Cue(a,2,12.)) { r.Say(Hear::Photo,b.x,b.y,b.z); r.Say(Hear::Song,p.x,p.y,z,1.5,3); } for(int n=0;n<10;n++) { const double e=std::fmod(now*.22+n*.1,1.); const V q=Off(p.x,p.y,a.v[3],-6.-1.5*n,3.*std::sin(n*2.)); s.Put(Model::Bubble,q.x,q.y,z+2.+9.*e,0.,(.3+.4*Dice(n,7))*Bump(e)).glow=.4; }
    }
    if(a.phase==Goes) { if(a.v[4]>.5) Brings(g,r,a,0,Gift::Fish,.3); if(r.Cue(a,1,.5)) r.Say(Hear::Goodbye,b.x,b.y,b.z+3.,.7); }
}
}

// ================================================================ the slide of rainbow
namespace slide
{
enum : int { Comes, Waits, Rides, Pot, Goes }; constexpr double High=19.,Lift=7.5,Down=5.2,Wide=2.6;
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Fair(g) || Evening(g) || g.Player().z>90. || !Spot(g,r,a,2.8,.7,.85,20)) return false;
    for(int n=0;n<16;n++) { const double b=r.Luck()*2.*Pi,d=46.+14.*r.Luck(); const V p=Off(a.x,a.y,b,d); double z=0.; if(!Flat(g,p.x,p.y,3.6,.8,z) || OnWay(g,p.x,p.y,4.4) || std::abs(z-a.z)>8. || !Roomy(g,p.x,p.y,4.)) continue; bool ok=true; for(double u=.05;ok && u<.98;u+=.04) { const V q=Off(a.x,a.y,b,d*u); const double h=Mix(a.z,z,u)+High*4.*u*(1.-u)+.6; ok=Terrain(q.x,q.y)+.6<h && !g.Obstructed(q.x,q.y,h-.6,1.7,3.); } if(!ok) continue; a.yaw=b; a.v[0]=d; a.v[1]=z-a.z; return true; }
    return false;
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false; Taps(a);
    switch(a.phase) { case Comes: if(t>3.4) r.Goes(a,Waits); break; case Waits: if(Aboard(r,a,g,a.x,a.y,a.v[2]>.5?26.:100.,left)) r.Goes(a,Rides); else if(left) r.Goes(a,Goes); break;
    case Rides: if(t>Lift+Down+.6) { a.v[2]+=1.; r.Goes(a,Pot); } else if(r.Riders(a)==0) r.Goes(a,Waits); break; case Pot: if(t>9.) r.Goes(a,a.v[2]>2.5?Goes:Waits); break; default: if(t>5.) r.Ends(a); break; }
}
V Way(const Act& a,double u) { const V p=Off(a.x,a.y,a.yaw,a.v[0]*u); return {p.x,p.y,a.z+a.v[1]*u+High*4.*u*(1.-u)}; }
double Where1(double t) { if(t<Lift) return .5*Soft(t/Lift); const double e=Clamp01((t-Lift)/Down); return .5+.49*(e*e*.75+.25*e*e*e); }
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    if(k>1 || !(a.phase==Waits || a.phase==Rides || (a.phase==Pot && clock-a.since<1.2))) return false;
    const double t=clock-a.since,u=a.phase==Rides?Where1(t):a.phase==Waits?.004:.99; const V p=Way(a,u),n=Way(a,std::min(1.,u+.004)); const double side=k?.55:-.55,up=std::atan2(n.z-p.z,std::hypot(n.x-p.x,n.y-p.y)); const V o=Off(p.x,p.y,a.yaw,0.,side); q.at={o.x,o.y,p.z+(a.phase==Rides && t<Lift?1.15:.85)}; const double e=a.phase==Rides && t<Lift?0.:up*.8; q.ahead={std::cos(a.yaw)*std::cos(e),std::sin(a.yaw)*std::cos(e),std::sin(e)}; q.up={0.,0.,1.}; q.back=8.5; q.rise=2.8; return true;
}
Can Offer(const Game& g,const Regie& r,const Act& a) { return a.phase==Waits && Stands(g,r) && Away(g.Player(),a.x,a.y)<3.2?Can{Word::Climb,0}:Can{}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Board(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { to={a.x,a.y,2.4}; return a.phase==Waits && a.v[2]<.5; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    (void)g; const double t=r.T(a),now=r.clock,grow=a.phase==Comes?Soft(t/3.2):1.,gone=a.phase==Goes?Soft((t-1.)/3.4):0.; const int all=30; const double foot=Surface(a.x,a.y);
    for(int n=0;n<all;n++) { const double u0=double(n)/all,u1=double(n+1)/all; if(u0>grow || u0<gone) continue; const V p=Way(a,u0),q=Way(a,u1); const double l=std::hypot(q.x-p.x,q.y-p.y,q.z-p.z); Prop& m=s.Put(Model::Bow,(p.x+q.x)*.5,(p.y+q.y)*.5,(p.z+q.z)*.5+.1,a.yaw,1.); m.pitch=std::atan2(q.z-p.z,std::hypot(q.x-p.x,q.y-p.y)); m.wide=l*1.03; m.glow=.35+.1*std::sin(now*3.-n*.4); }
    const V e=Way(a,1.); { const double in=(a.phase==Comes?Spring((t-3.)/.6):1.)*(1.-Soft((t-3.)/1.5)*(a.phase==Goes)); const V p=Off(e.x,e.y,a.yaw,1.9); Prop& q=s.Put(Model::GoldPot,p.x,p.y,Surface(p.x,p.y),a.yaw+Pi,1.25*in); q.round=.8; q.tall=1.; q.squash=a.phase==Pot && t<5.?1.+.12*std::sin(t*14.):1.; if(a.phase==Pot) for(int n=0;n<34;n++) { const double u=(t-.3-.07*n)/1.7; if(u<=0. || u>=1.) continue; const double b=n*2.4,f=.4+3.4*u*Dice(n,1); Prop& c=s.Put(Model::Coin,p.x+f*std::cos(b),p.y+f*std::sin(b),std::max(Surface(p.x,p.y)+.05,Surface(p.x,p.y)+1.2+4.2*Bump(u*.92)*(.6+.5*Dice(n,2))-1.2*u),b,.9); c.pitch=now*9.+n; c.glow=.2; } }
    // What carries him up, and the light at its foot.
    if(a.phase==Waits || (a.phase==Rides && t<Lift+1.)) { const double u=a.phase==Rides?Where1(std::min(t,Lift)):.004; V p=Way(a,u); if(a.phase==Rides && t>Lift) p.z+=9.*Soft((t-Lift))*.6; Prop& q=s.Put(Model::CloudGlad,p.x,p.y,p.z+.12,a.yaw+Pi,.62*(a.phase==Waits?Spring(t/.7):1.-Soft(t-Lift))); q.tint=0xffffffu; q.squash=.8; }
    s.Light(a.x,a.y,foot+1.2,0xffe0f0u,.9*(1.-gone),9.); for(int n=0;n<7;n++) { const double u=std::fmod(now*.4+n/7.,1.); const V p=Off(a.x,a.y,n*2.4,1.2); s.Put(Model::Spark,p.x,p.y,foot+2.6*u,now,.26*Bump(u)*(1.-gone)*grow).tint=Bright[n]; }
    if(a.phase==Comes) { if(r.Cue(a,0,.1)) r.Say(Hear::Magic,a.x,a.y,a.z+1.,1.3); for(int k=0;k<7;k++) if(r.Cue(a,1+k,.3+.38*k)) { const V p=Way(a,(k+.5)/7.); r.Say(Hear::Note,p.x,p.y,p.z,1.,Tune[k]); } }
    if(a.phase==Rides) { const V p=Way(a,Where1(t)); for(int k=0;k<6;k++) if(r.Cue(a,k,.4+1.15*k)) r.Say(Hear::Note,p.x,p.y,p.z+1.,1.,Tune[k]); if(r.Cue(a,7,Lift)) { r.Say(Hear::Whoosh,p.x,p.y,p.z,1.3); r.Say(Hear::Cheer,p.x,p.y,p.z+1.); } if(r.Cue(a,8,Lift+1.6)) r.Say(Hear::Photo,p.x,p.y,p.z); if(t>Lift) for(int n=0;n<9;n++) { const double v=std::max(.5,Where1(t)-.012*n); const V q=Way(a,v); s.Put(Model::Spark,q.x,q.y,q.z+.4,now+n,.5-.05*n).tint=Bright[n%7]; } }
    if(a.phase==Pot) { if(r.Cue(a,0,.1)) r.Say(Hear::Thud,e.x,e.y,e.z,.8); if(r.Cue(a,1,.3)) { r.Say(Hear::Magic,e.x,e.y,e.z+1.); r.Say(Hear::Fanfare,e.x,e.y,e.z+1.,.6); } for(int k=0;k<5;k++) if(r.Cue(a,3+k,.6+.5*k)) r.Say(Hear::Twinkle,e.x,e.y,e.z+1.,1.,k*2); Brings(g,r,a,2,Gift::Rainbow,1.5); }
    if(a.phase==Goes && r.Cue(a,0,.4)) r.Say(Hear::Goodbye,a.x,a.y,a.z+2.,.8);
}
}

// ================================================================ the sheep that everybody counts
namespace sheep
{
enum : int { Counts, Stuck, Over, Dreams, Goes }; constexpr int Many=6; constexpr double Each=2.1,Pace=2.6,Run0=6.5;
bool Fits(const Game& g,Regie& r,Act& a)
{
    const Range q=Reach(g,r); double z=0.; if(!Fair(g) || !Evening(g)) return false;
    return Seek(g,r,q.near*.55,q.far*.7,18,[&](double x,double y,double way) { if(!Flat(g,x,y,3.4,.5,z) || OnWay(g,x,y,3.6) || !Roomy(g,x,y,3.) || !Sees(g,x,y,z+1.)) return false; for(double b:{Pi*.5,-Pi*.5,Pi*.7,-Pi*.7}) if(Path(g,x,y,way+b,6.,1.2,1.,.5) && Path(g,x,y,way+b+Pi,Run0+1.,1.,1.,.5)) { a.x=x; a.y=y; a.z=z; a.yaw=way+b; return true; } return false; });
}
void Run(Game&,Regie& r,Act& a,double)
{
    const double t=r.T(a); switch(a.phase) { case Counts: Taps(a); if(t>Many*Each+Run0/Pace+1.6) r.Goes(a,Stuck); break; case Stuck: a.v[0]+=Taps(a); if(a.v[0]>=5.) r.Goes(a,Over); else if(a.lonely>55. || Idle(r,a)>150.) r.Goes(a,Goes); break; case Over: Taps(a); if(t>3.4) r.Goes(a,Dreams); break; case Dreams: Taps(a); if(t>15.) { a.v[1]=1.; r.Goes(a,Goes); } break; default: if(t>12.) r.Ends(a); break; }
}
V Bed(const Act& a,int n) { constexpr double Q[Many+1][2]={{4.9,-1.2},{4.2,1.3},{5.5,.4},{3.4,-1.6},{3.3,2.2},{5.4,2.},{3.9,.05}}; return From(a,Q[n][0],Q[n][1]); }
Can Offer(const Game& g,const Regie& r,const Act& a) { if(!Stands(g,r)) return {}; if(a.phase==Stuck && r.T(a)>1. && Away(g.Player(),From(a,-1.3).x,From(a,-1.3).y)<2.7) return {Word::Push,0}; if(a.phase==Dreams && Away(g.Player(),Bed(a,Many).x,Bed(a,Many).y)<3.) return {Word::Stroke,1}; return {}; }
void Does(Game& g,Regie& r,Act& a,Can) { r.Tap(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to) { const V p=a.phase==Dreams?Bed(a,Many):From(a,-2.7); to={p.x,p.y,a.phase==Dreams?2.6:1.2}; return a.phase==Stuck || a.phase==Dreams; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock,in=a.phase==Counts?Spring(t/.8):1.,gone=a.phase==Goes?Soft((t-2.)/9.):0.; (void)g; if(a.phase!=Goes || t<4.) { Prop& f=s.Put(Model::Fence,a.x,a.y,a.z,a.yaw,in*(a.phase==Goes?1.-Soft((t-2.)/1.5):1.)); f.round=0.; for(int k=-1;k<=1 && a.phase<Over;k++) { const V p=From(a,0.,k*1.1); Prop& w=s.Put(Model::Grip,p.x,p.y,p.z-3.,0.,.01); w.round=.32; w.tall=3.8; } }
    const double boom=a.phase==Over?t-2.2:a.phase==Dreams?99.:-1.; const bool dream=a.phase>=Over;
    for(int n=0;n<=Many;n++) {
        const bool fat=n==Many; const V b=Bed(a,n); double x=b.x,y=b.y,z=b.z,yaw=a.yaw+n*1.1,pitch=0.,size=fat?1.75:1.,sq=1.,roll=0.; bool sleeps=true;
        if(a.phase==Counts || (fat && a.phase==Stuck)) {
            const double e=a.phase==Counts?t-n*Each:99.; if(e<=0.) continue; const double d=-Run0+Pace*e; if(fat && d>-2.) { const V p=From(a,-1.55); x=p.x; y=p.y; z=p.z; yaw=a.yaw; sleeps=false; const double hit=Since(r,a); sq=1.+.03*std::sin(now*2.); if(a.phase==Stuck) { if(hit<.6) { pitch=.16*Bump(hit/.6); sq-=.10*std::sin(hit*20.)*(1.-hit/.6); } else { const double q=std::fmod(now,3.4); z+=q<.4?.16*Bump(q/.4):0.; if(q<r.step) r.Say(Hear::Baa,x,y,z+1.,1.,2); } } }
            else if(d<4.) { const V p=From(a,d,.15*std::sin(n*2.)); const double u=Clamp01((d+1.2)/2.4); x=p.x; y=p.y; z=p.z+1.35*Bump(u)+.10*Hop(e,.28)*(u<=0. || u>=1.); pitch=.5*std::cos(u*Pi)*(u>0. && u<1.); yaw=a.yaw; sleeps=false; size*=Clamp01(e*3.); if(r.Cue(a,n,n*Each+(Run0-.6)/Pace)) { r.Say(Hear::Note,x,y,z+1.,1.,Tune[n]); r.Say(Hear::Baa,x,y,z+1.,.7,n%3); } }
            else { const double u=Soft((d-4.)/2.); const V p=From(a,4.,.15*std::sin(n*2.)); x=Mix(p.x,b.x,u); y=Mix(p.y,b.y,u); z=Surface(x,y); yaw=a.yaw+n*1.1*u; sleeps=u>=1.; }
        } else if(fat && a.phase==Over) { const double u=Clamp01(t/2.2); const V p=From(a,-1.55); x=Mix(p.x,b.x,u); y=Mix(p.y,b.y,u); z=Mix(p.z,b.z,u)+4.2*Bump(u); pitch=-2.*Pi*Soft(u); yaw=a.yaw; sleeps=u>=1.; sq=u>=1.?1.-.35*std::exp(-4.*(t-2.2))*std::cos((t-2.2)*16.):1.08; if(r.Cue(a,8,.05)) { r.Say(Hear::Launch,x,y,z,.8); r.Say(Hear::Baa,x,y,z+1.,1.3,1); } if(r.Cue(a,9,2.2)) { r.Say(Hear::Thud,b.x,b.y,b.z,1.8); r.Say(Hear::Rumble,b.x,b.y,b.z,.8); } if(r.Cue(a,10,2.6)) r.Say(Hear::Photo,b.x,b.y,b.z); }
        if(!fat && boom>=0. && boom<1.) z+=.75*Bump(boom/.5)+.2*Bump((boom-.5)/.3);
        if(sleeps) { sq*=.72+.05*std::sin(now*1.3+n); if(dream && gone<=0. && (n%2==0 || fat)) Zees(s,x,y,z+.9*size,now,n,.22); roll=fat && a.phase>=Dreams?.12*std::sin(now*.9):0.; if(fat && a.phase==Dreams) { const double hit=Since(r,a); if(hit<.6) sq*=1.+.08*std::sin(hit*20.); } }
        if(gone>0.) { const double u=Soft((t-2.-n*.4)/7.); const V p=Off(x,y,a.yaw+.3*n,14.*u); x=p.x; y=p.y; z+=52.*u*u; sq=Mix(.75,.95,u); size*=1.-Soft((t-9.-.3*n)/2.); }
        Prop& p=s.Put(Model::Sheep,x,y,z,yaw,size*.95); p.pitch=pitch; p.squash=sq; p.roll=roll; p.glow=.06+.12*g.weather.Night()+.25*(gone>0.); if(fat && a.phase==Stuck) { p.round=.75; p.tall=1.3; }
    }
    if(a.phase==Counts && r.Cue(a,12,.1)) r.Say(Hear::Baa,a.x,a.y,a.z+1.,1.,0);
    if(a.phase==Stuck) { if(r.Beaten(a)) { r.Say(Hear::Heave,a.x,a.y,a.z+1.,1.,int(a.v[0])); r.Say(Hear::Baa,a.x,a.y,a.z+1.,.8,2); } }
    if(a.phase==Dreams) { s.hums.push_back({Loop::Musicbox,{a.x,a.y,a.z+1.},.8,.75}); if(r.Beaten(a)) r.Say(Hear::Snore,Bed(a,Many).x,Bed(a,Many).y,a.z+1.,1.2,0); if(Beat(r,now,3.6)) r.Say(Hear::Snore,Bed(a,Many).x,Bed(a,Many).y,a.z+1.,.8,2); Brings(g,r,a,3,Gift::Sheep,3.); }
    if(a.phase==Goes && r.Cue(a,0,2.)) { r.Say(Hear::Magic,Bed(a,Many).x,Bed(a,Many).y,a.z+1.,.8); r.Say(Hear::Goodbye,Bed(a,Many).x,Bed(a,Many).y,a.z+2.,.6); }
}
}

// ================================================================ the geese beside his aeroplane
namespace geese
{
enum : int { Comes, Flies, Goes }; constexpr int Many=6;
bool Fits(const Game& g,Regie& r,Act& a) { const Body b=Who(g,r.self); if(!b.flies || b.z<std::max(0.,Terrain(b.x,b.y))+28. || r.pace<7. || r.pace>75. || g.weather.rain>.7) return false; a.x=b.x; a.y=b.y; a.z=b.z; a.yaw=b.yaw; a.v[0]=r.self; return true; }
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); Taps(a); Body b=Who(g,std::clamp(int(a.v[0]+.5),0,Most-1)); if(b.here) { a.x=b.x; a.y=b.y; a.z=b.z; } const bool up=b.here && b.flies && b.z>std::max(0.,Terrain(b.x,b.y))+9.; if(a.phase<Goes) a.yaw=b.yaw;
    switch(a.phase) { case Comes: if(t>5.) r.Goes(a,Flies); else if(!up) r.Goes(a,Goes); break; case Flies: if(!up || t>65. || r.pace>95.) { a.v[1]=t>20.?1.:0.; r.Goes(a,Goes); } break; default: if(t>7.) r.Ends(a); break; }
}
Can Offer(const Game&,const Regie&,const Act&) { return {}; }
void Does(Game&,Regie&,Act&,Can) {}
bool Wants(const Game&,const Regie&,const Act&,int,Goal&) { return false; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Body b=Who(g,std::clamp(int(a.v[0]+.5),0,Most-1)); if(Away(g.Player(),a.x,a.y)>500.) return; Trail(r,b,now,a.phase==Comes && t<.1,.8+.03*b.speed);
    if(a.phase==Comes && r.Cue(a,0,.3)) r.Say(Hear::Honk,b.x,b.y,b.z+1.,1.2,1);
    if(a.phase==Flies) { if(r.Cue(a,0,3.)) r.Say(Hear::Photo,b.x,b.y,b.z); const int k=int(now/3.4); if(k!=a.heard-1000) { a.heard=k+1000; r.Say(Hear::Honk,b.x,b.y,b.z+1.,.9,k%4); if(k%3==0) r.Say(Hear::Honk,b.x,b.y,b.z,.7,3); } }
    for(int n=0;n<Many;n++) {
        // A v with him at its point: just far enough beside the wings, and a little behind.
        const double side=n%2?1.:-1.,row=1+n/2,lag=b.length*.10+2.1*row+.5*std::sin(now*.7+n); double w=b.yaw; const V p=Behind(r,b,lag,w); const V o=Off(p.x,p.y,w,0.,side*(b.length*.42+2.+1.9*row+.3*std::sin(now*.9+n*2.))); double x=o.x,y=o.y,z=p.z+b.high*.4+.5+.35*std::sin(now*1.1+n*1.7),yaw=w,in=1.;
        if(a.phase==Comes) { const double u=Soft((t-n*.25)/3.6); const V f=Off(b.x,b.y,b.yaw,-30.,side*26.); x=Mix(f.x,x,u); y=Mix(f.y,y,u); z=Mix(z-9.,z,u); in=Clamp01(u*6.); } else if(a.phase==Goes) { const double u=Soft(t/6.); const V f=Off(x,y,a.yaw+side*.9,70.*u); x=f.x; y=f.y; z+=26.*u; yaw=a.yaw+side*.9*Clamp01(t); in=1.-Soft((t-5.)/2.); }
        const double beat=now*8.5+n*.8,flap=std::sin(beat); Prop& q=s.Put(Model::Goose,x,y,z-.10*flap,yaw,1.15*in); q.roll=side*.06*std::sin(now+n); q.tint=Bright[(n*2)%7]; for(int k=0;k<2;k++) { const double e=k?-1.:1.; const V m=Off(x,y,yaw,.05,e*.13*in); Prop& v=s.Put(Model::GooseWing,m.x,m.y,z-.10*flap+.10*in,k?yaw+Pi:yaw,1.15*in); v.roll=-(.10+.62*flap); }
    }
    if(a.phase==Goes) { if(r.Cue(a,0,.4)) { r.Say(Hear::Honk,b.x,b.y,b.z,1.,2); r.Say(Hear::Goodbye,b.x,b.y,b.z+1.,.7); } if(a.v[1]>.5) Brings(g,r,a,1,Gift::Geese,.6); }
}
}

// ================================================================ the cake
namespace cake
{
enum : int { Rises, Burns, Jumps, Feast, Goes }; constexpr int Lights=7;
V Candle(const Act& a,int k) { const double b=k*2.*Pi/Lights; V p=From(a,1.42*std::cos(b),1.42*std::sin(b)); p.z=a.z+.98; return p; }
bool Fits(const Game& g,Regie& r,Act& a) { return Fair(g) && Spot(g,r,a,4.2,.6,.95,20); }
bool Out(const Act& a,int k,double clock) { if(k==3) return a.Has(7) || (a.Has(3) && clock-a.when[3]<1.7); return a.Has(k); }
void Run(Game&,Regie& r,Act& a,double)
{
    const double t=r.T(a); Taps(a); switch(a.phase) { case Rises: if(t>4.4) r.Goes(a,Burns); break; case Burns: if(a.Count(0,8)==8) { double last=0.; for(int k=0;k<8;k++) last=std::max(last,a.when[size_t(k)]); if(r.clock-last>1.2) r.Goes(a,Jumps); } else if(a.lonely>60. || Idle(r,a)>200.) r.Goes(a,Goes); break; case Jumps: if(t>6.) r.Goes(a,Feast); break; case Feast: if(t>14.) { a.v[0]=1.; r.Goes(a,Goes); } break; default: if(t>3.4) r.Ends(a); break; }
}
Can Offer(const Game& g,const Regie& r,const Act& a) { if(a.phase!=Burns || !Stands(g,r)) return {}; int best=-1; double d=2.5; for(int k=0;k<Lights;k++) if(!Out(a,k,r.clock)) { const V p=Candle(a,k); const double e=Away(g.Player(),p.x,p.y); if(e<d) { d=e; best=k; } } return best<0?Can{}:Can{Word::Blow,best==3 && a.Has(3)?7:best}; }
void Does(Game& g,Regie& r,Act& a,Can c) { r.Deed(g,a,c.n); }
bool Wants(const Game&,const Regie& r,const Act& a,int who,Goal& to) { if(a.phase!=Burns) return false; for(int n=0;n<Lights;n++) { const int k=who%2?Lights-1-n:n; if(!Out(a,k,r.clock)) { const V p=Off(a.x,a.y,std::atan2(Candle(a,k).y-a.y,Candle(a,k).x-a.x),3.1); to={p.x,p.y,.9}; return true; } } return false; }
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),now=r.clock; const Close c=Nearby(g,a.x,a.y); double size=1.,low=0.,sq=1.,lid=0.; if(a.phase==Rises) { low=3.4*(1.-Spring(t/3.6)); sq=1.+.06*std::sin(t*9.)*(1.-Clamp01(t/3.6)); if(r.Cue(a,0,.05)) r.Say(Hear::Rumble,a.x,a.y,a.z,1.); if(r.Cue(a,1,3.)) { r.Say(Hear::Fanfare,a.x,a.y,a.z+2.,.8); r.Say(Hear::Confetti,a.x,a.y,a.z+3.4,1.2); } }
    const double bite=a.phase==Feast?Clamp01(t/12.):a.phase==Goes && a.v[0]>.5?1.:0.; if(a.phase==Feast) sq=1.+.03*std::sin(now*14.); if(a.phase==Goes && a.v[0]<.5) low=3.4*Soft(t/2.6);
    // They eat it from above to below, in steps, as fast as they can.
    const double left=1.-std::floor(bite*7.999)/8.*.93; size=a.phase==Goes && a.v[0]>.5?1.-Soft((t-1.)/1.6):1.; { Prop& p=s.Put(Model::Cake,a.x,a.y,a.z-low,a.yaw,size); p.squash=sq*left; p.wide=.6+.4*left; p.round=1.75*(low<1.); p.tall=1.2*left; }
    if(a.phase>=Jumps) lid=a.phase==Jumps?Spring((t-1.3)/.5):1.;
    if(left>.95) for(int k=0;k<Lights;k++) { const V p=Candle(a,k); Prop& q=s.Put(Model::Candle,p.x,p.y,p.z-low,a.yaw,1.); q.tint=Bright[k]; const bool out=Out(a,k,now); if(a.phase>=Burns || (a.phase==Rises && t>3.2)) { if(!out && a.phase<=Burns) { const V e=Off(p.x,p.y,now*3.+k,.02); Prop& f=s.Put(Model::Flame,e.x,e.y,p.z+.62-low,now+k,1.+.14*std::sin(now*17.+k*3.)); f.glow=1.; } else if(a.Has(k)) { const double e=now-a.when[size_t(k)]; if(e<1.8) for(int n=0;n<3;n++) { const double u=std::fmod(e*.8+n*.33,1.); s.Put(Model::Smoke,p.x+.1*std::sin(u*6.+n),p.y,p.z+.65+.9*u,now,.18*Bump(u)).tint=0xf0f0f0u; } } } }
    if(a.phase==Burns) { s.Light(a.x,a.y,a.z+2.2,0xffb860u,1.3,11.); for(int k=0;k<8;k++) if(r.Fresh(a,k)) { const V p=Candle(a,k==7?3:k); r.Say(Hear::Puff,p.x,p.y,p.z+.6,1.,k); if(k!=3) r.Say(Hear::Note,p.x,p.y,p.z+.8,1.,Tune[std::min(7,a.Count(0,8))]); } if(a.Has(3) && !a.Has(7) && now-a.when[3]>1.7 && !(a.said[13]&1u)) { a.said[13]|=1u; const V p=Candle(a,3); r.Say(Hear::Fizz,p.x,p.y,p.z+.6,.8); r.Say(Hear::Giggle,p.x,p.y,p.z+.8,.8,1); } }
    if(a.phase==Jumps || a.phase==Feast) {      // the top flies off, and look who sat in it all the time
        const double u=Clamp01((t-1.3)/1.5); if(a.phase==Jumps) { sq=1.; if(r.Cue(a,0,.1)) r.Say(Hear::Drumroll,a.x,a.y,a.z+2.); if(r.Cue(a,1,1.3)) { r.Say(Hear::Pop,a.x,a.y,a.z+2.6,1.8); r.Say(Hear::Confetti,a.x,a.y,a.z+3.6,2.); r.Say(Hear::Cheer,a.x,a.y,a.z+2.); } if(r.Cue(a,2,2.2)) r.Say(Hear::Photo,a.x,a.y,a.z); }
        const bool in=a.phase==Feast; const double hop=in?.35*Hop(now,.45):1.5*Bump(u); const V down=From(a,2.9,-1.2); const double go=in?Soft(t/1.):0.; const double z=Mix(a.z+1.75*lid,down.z,go)+hop*(lid>0.)+1.4*Bump(go); if(lid>0.) { Prop& p=s.Put(Model::Fuzzy,Mix(a.x,down.x,go),Mix(a.y,down.y,go),z,To(a.x,a.y,c,a.yaw)+(in?0.:t*4.*(1.-u)),.95); p.tint=0xffb02eu; const V h{Mix(a.x,down.x,go),Mix(a.y,down.y,go),z+1.12}; s.Put(Model::Cap,h.x,h.y,h.z,a.yaw,1.5).tint=0xff4a8au; }
    }
    if(a.phase==Feast || a.phase==Goes) for(int n=0;n<8;n++) { const double b=n*Pi/4.+.2,u=a.phase==Feast?Soft((t-n*.12)/1.4):1.-Soft(t/2.),d=Mix(9.,.6+1.45*(.6+.4*left),u); const V p=Off(a.x,a.y,b,d); const double hop=.16*Hop(now+n*.11,.22),z=Surface(p.x,p.y)+hop,yaw=u<1. && a.phase==Goes?b:b+Pi; if(u<=0.02) continue; const double z1=Clamp01(u*5.); if(n%2) s.Put(Model::Mouse,p.x,p.y,z,yaw,1.1*z1).pitch=.25*Hop(now+n,.17); else secret::Gnome(s,p.x,p.y,z,yaw,.9*z1,Bright[(n*2+3)%7],Bright[(n*2)%7],0.,.25*Hop(now+n,.17)); }
    if(a.phase==Feast) { if(int(now*3.)!=a.heard-1000) { a.heard=int(now*3.)+1000; if(t<12.) r.Say(Hear::Munch,a.x,a.y,a.z+1.,.7,a.heard%4); } Brings(g,r,a,3,Gift::Cake,5.); if(r.Cue(a,4,12.6)) r.Say(Hear::Burp,a.x,a.y,a.z+1.,.7,2); }
    if(a.phase==Goes && r.Cue(a,0,.4)) r.Say(Hear::Goodbye,a.x,a.y,a.z+1.5,.8);
}
}
}
const Script* EvenMoreOf(Story s)
{
    static const Script all[]={
        {Story::Choir,"jakob",1.,true,200.,choir::Fits,choir::Run,choir::Offer,choir::Does,choir::Draw,0,nullptr,choir::Wants},
        {Story::Penguins,"pinguins",1.2,true,190.,penguins::Fits,penguins::Run,penguins::Offer,penguins::Does,penguins::Draw,0,nullptr,penguins::Wants},
        {Story::Snails,"slakken",1.,true,160.,snails::Fits,snails::Run,snails::Offer,snails::Does,snails::Draw,0,nullptr,snails::Wants},
        {Story::Glutton,"veelvraat",1.1,true,210.,glutton::Fits,glutton::Run,glutton::Offer,glutton::Does,glutton::Draw,0,nullptr,glutton::Wants},
        {Story::Soap,"bellen",1.,true,150.,soap::Fits,soap::Run,soap::Offer,soap::Does,soap::Draw,2,soap::Sits,soap::Wants},
        {Story::Post,"brievenbus",1.,true,240.,post::Fits,post::Run,post::Offer,post::Does,post::Draw,0,nullptr,post::Wants},
        {Story::SkyFish,"luchtvissen",1.1,false,40.,skyfish::Fits,skyfish::Run,skyfish::Offer,skyfish::Does,skyfish::Draw,0,nullptr,skyfish::Wants},
        {Story::Slide,"regenboog",1.1,true,100.,slide::Fits,slide::Run,slide::Offer,slide::Does,slide::Draw,2,slide::Sits,slide::Wants},
        {Story::Sheep,"schaapjes",1.2,false,150.,sheep::Fits,sheep::Run,sheep::Offer,sheep::Does,sheep::Draw,0,nullptr,sheep::Wants},
        {Story::Geese,"ganzen",1.6,false,60.,geese::Fits,geese::Run,geese::Offer,geese::Does,geese::Draw,0,nullptr,geese::Wants},
        {Story::Cake,"taart",.9,true,200.,cake::Fits,cake::Run,cake::Offer,cake::Does,cake::Draw,0,nullptr,cake::Wants},
    };
    for(const Script& q:all) if(q.what==s) return &q;
    return nullptr;
}
}
