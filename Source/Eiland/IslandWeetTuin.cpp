// What the later adventures brought home (IslandRegieMeer.cpp and IslandRegieNogMeer.cpp): each a small thing in his garden that does something for him every
// time. Nothing is ever asked for, nothing is ever missing. See IslandWeet.h; the first six are in IslandWeetSpel.cpp.
#include "IslandRegieHulp.h"
#include "IslandWeet.h"

namespace island::regie::thing::tuin
{
using namespace hulp;
using Thing=Weet::Thing; using Gift=Regie::Gift;
namespace
{
V At(const Thing& q,double ahead,double right,double up=0.) { const V p=hulp::Off(q.x,q.y,q.yaw,ahead,right); return {p.x,p.y,q.z+up}; }
constexpr double Ring1=4.3,Whole=30.;
double Along(double t) { return 2.*Pi*3.*Soft(t/Whole); }          // three times round
struct Set1 { double x,y,yaw; };
Set1 On(const Thing& q,double b) { return {q.x+Ring1*std::cos(b),q.y+Ring1*std::sin(b),b+Pi*.5}; }
}
double Room(int gift)
{
    switch(Gift(gift)) { case Gift::Saucer: case Gift::Duckpond: case Gift::Lampion: case Gift::Shell: case Gift::Stars: case Gift::Giant: return 2.; case Gift::Train: return 5.6; case Gift::Penguins: case Gift::Choir: return 2.3; case Gift::Geese: case Gift::Snail: return 2.; default: return 1.5; }
}
double Reach1(int gift) { return Gift(gift)==Gift::Train?6.4:Room(gift)+1.4; }
Can Offer(const Thing& q,const Act& a)
{
    switch(Gift(q.nth)) {
    case Gift::Gnome: return {Word::Hello,1}; case Gift::Bunch: return {Word::Up,1}; case Gift::Slipper: return {Word::Tickle,1}; case Gift::Moon: return {Word::Heave,1}; case Gift::Dragon: return {Word::Stroke,1}; case Gift::Mice: return {Word::Knock,1};
    case Gift::Train: return a.v[0]>0.?Can{}:Can{Word::Board,0}; case Gift::Fireflies: return {Word::Hello,1}; case Gift::Cannon: return {Word::Launch,1}; case Gift::Cloud: return {Word::Tickle,1}; case Gift::Ducklings: return {Word::Hello,1};
    case Gift::Choir: return {Word::Sing,1}; case Gift::Penguins: return {Word::Push,1}; case Gift::Snail: return {Word::Cheer,1}; case Gift::Glutton: return {Word::Give,1}; case Gift::Bubbles: return {Word::Pump,1}; case Gift::Post: return {Word::Hello,1};
    case Gift::Fish: return {Word::Hello,1}; case Gift::Rainbow: return {Word::Knock,1}; case Gift::Sheep: return {Word::Stroke,1}; case Gift::Geese: return {Word::Hello,1}; case Gift::Cake: return {Word::Blow,1}; case Gift::Hero: return {Word::Look,1}; default: return {Word::Push,1};
    }
}
bool Sits(const Thing& q,const Act& a,int k,double clock,Seat& s)
{
    const double t=a.v[0]>0.?clock-a.began-a.v[0]:0.; if(k>1 || t>Whole) return false;
    const double b=Along(t)-(k?1.05:.0)/Ring1-1.75/Ring1; const Set1 p=On(q,b); s.at={p.x,p.y,Surface(p.x,p.y)+1.06}; s.ahead={std::cos(p.yaw),std::sin(p.yaw),0.}; s.up={0.,0.,1.}; s.back=6.5; s.rise=2.4; return true;
}
void Show(const Game& g,Regie& r,const Thing& q,Act* a,Scene& s)
{
    const double now=r.clock,b=a?now-a->beaten:99.,night=g.weather.Night(); const Close c=Nearby(g,q.x,q.y); const bool hit=a && r.Beaten(*a),close=c.d<9.; const int n0=a?a->beats:0; const double yaw=To(q.x,q.y,c,q.yaw);
    switch(Gift(q.nth)) {
    case Gift::Gnome: {         // he still cannot stand still: now and then he tiptoes on around his toadstool
        const double hop=Clamp01(std::fmod(now,21.)/1.3),w=(std::floor(now/21.)-1.+Soft(hop))*2.4,lift=.2*std::abs(std::sin(hop*Pi*3.)); const V p=hulp::Off(q.x,q.y,q.yaw+w,1.); { Prop& m=s.Put(Model::Toadstool,q.x,q.y,q.z,0.,1.1); m.round=.3; m.tall=.7; m.tint=0xe8463cu; }
        secret::Gnome(s,p.x,p.y,Surface(p.x,p.y)+lift,To(p.x,p.y,c,q.yaw),.9,0x3f8fe0u,0xe8463cu,b<1.2?1.*Bump(b/1.):0.,b<1.?2.*Pi*Soft(b):0.); if(hit) { r.Say(Hear::Babble,p.x,p.y,q.z+1.,.8,n0); r.Say(Hear::Giggle,p.x,p.y,q.z+1.,.8,1); }
        break; }
    case Gift::Bunch: {
        { Prop& m=s.Put(Model::Crate,q.x,q.y,q.z,q.yaw,.6); m.round=.4; m.tall=.6; } for(int n=0;n<9;n++) { const double h=1.-2.*(n+.5)/9.,e=n*2.4+.1*std::sin(now*.7+n),w=std::sqrt(1.-h*h)*.75; double x=q.x+w*std::cos(e),y=q.y+w*std::sin(e),z=q.z+2.5+.7*h+.05*std::sin(now*1.5+n),size=.5; const int up=n0-1-n; if(a && up>=0 && up<9 && n==((n0-1)%9) && b<8.) { z+=1.1*b*b*.35+b; size*=1.-Soft((b-6.)/2.); }
            Prop& m=s.Put(Model::Balloon,x,y,z,e,size); m.tint=Bright[n%7]; m.glow=.1+.25*night; const double dx=x-q.x,dy=y-q.y,dz=z-q.z-.5,l=std::hypot(dx,dy,dz); if(l<4.) { Prop& k=s.Put(Model::Rope,q.x,q.y,q.z+.5,std::atan2(dy,dx),.12); k.pitch=std::atan2(dz,std::hypot(dx,dy)); k.wide=l/.12; } }
        if(hit) { r.Say(Hear::Whoosh,q.x,q.y,q.z+2.,.6); r.Say(Hear::Twinkle,q.x,q.y,q.z+2.5,.7,n0); } break; }
    case Gift::Slipper: {       // his hand sticks out of the grass, and waves
        const double shake=b<1.5?std::exp(-2.*b)*std::sin(b*22.):0.; Prop& p=s.Put(Model::Palm,q.x,q.y,q.z+.45+.05*std::sin(now*.9)+(close?.12*Hop(now,1.3):0.),q.yaw,.62); p.pitch=.12*std::sin(now*.6)+.25*shake; p.roll=.2*shake; p.round=.8; p.tall=.7; if(hit) { r.Say(Hear::Snore,q.x,q.y,q.z+.6,.8,2); r.Say(Hear::Giggle,q.x,q.y,q.z+1.,1.2,2); }
        break; }
    case Gift::Moon: {
        { Prop& m=s.Put(Model::Pole,q.x,q.y,q.z,q.yaw,.75); m.round=.14; m.tall=2.2; } const double up=b<2.?1.6*Bump(b/1.4):0.,z=q.z+2.55+up+.06*std::sin(now*.9); Prop& p=s.Put(Model::Moon,q.x,q.y,z,yaw+(b<1.4?2.*Pi*Soft(b/1.4):0.),.52); p.glow=.35+.65*night; p.roll=.1*std::sin(now*.7); s.Light(q.x,q.y,z,0xfff0c0u,1.2*night,11.);
        if(hit) { r.Say(Hear::Note,q.x,q.y,z,1.,Tune[n0%8]); r.Say(Hear::Twinkle,q.x,q.y,z,.7,n0); } break; }
    case Gift::Dragon: {        // she sleeps in her egg until he comes
        { Prop& m=s.Put(Model::Egg,q.x,q.y,q.z,q.yaw,1.); m.round=.5; m.tall=.7; m.glow=.15+.2*std::pow(std::max(0.,std::sin(now*2.)),4.); } const bool up=c.d<7.; const double u=up?1.:0.,wing=now*(b<2.?26.:3.); const double z=q.z+.30+.10*u*Hop(now,.5)+(b<2.?1.3*Bump(b/2.):0.),y1=up?yaw:q.yaw; Prop& d=s.Put(Model::Dragon,q.x,q.y,z-(up?0.:.22),y1,.66); d.squash=up?1.+.03*std::sin(now*4.):.72+.03*std::sin(now*1.4);
        for(int k=0;k<2;k++) { const V m=hulp::Off(q.x,q.y,y1,-.04,(k?-1.:1.)*.09); Prop& w=s.Put(Model::Wing,m.x,m.y,z-(up?0.:.22)+.33,k?y1+Pi:y1,.66); w.roll=up?-(.3+.6*std::sin(wing)):.5; }
        if(!up) { const double e=std::fmod(now*.3,1.); s.Put(Model::Zed,q.x+.3*e,q.y,q.z+1.2+.8*e,0.,.2*Bump(e)).tint=0xbfe0ffu; } if(hit) { r.Say(Hear::Peep,q.x,q.y,z+.5,1.2,n0); if(n0%2==0) r.Say(Hear::Popcorn,q.x,q.y,z+.6,.8); } if(a && n0%2==0 && b<1.) for(int n=0;n<7;n++) { const V m=hulp::Off(q.x,q.y,y1,.4+1.4*b,(n-3)*.10*b*2.); Prop& w=s.Put(n%2?Model::Popcorn:Model::Spark,m.x,m.y,z+.6+.5*Bump(b)-.3*b*b,n,n%2?1.:.5*(1.-b)); w.tint=n%2?0xffffffu:0xff8a2au; w.glow=n%2?0.:1.; }
        break; }
    case Gift::Mice: {
        { Prop& m=s.Put(Model::Stump,q.x,q.y,q.z,q.yaw,1.); m.round=.6; m.tall=.5; } s.Light(q.x,q.y,q.z+.8,0xffc46au,.4+.4*night,5.); for(int n=0;n<5;n++) { const double party=b<6.?1.:0.,e=n*2.*Pi/5.+(party>0.?b*1.6:.2*std::sin(now*.4)); const V p=hulp::Off(q.x,q.y,e,1.15); const double in=party>0.?Spring((b-.12*n)/.4)*(1.-Soft((b-5.4)/.5)):n<2?1.:0.; if(in<=.02) continue; Prop& m=s.Put(Model::Mouse,p.x,p.y,Surface(p.x,p.y)+(party>0.?.28*Hop(b+n*.1,.36):0.),party>0.?e+Pi*.5:To(p.x,p.y,c,e),.75*in); m.roll=.08*std::sin(now*7.+n); }
        if(hit) { r.Say(Hear::Knock,q.x,q.y,q.z+.6,.7,1); r.Say(Hear::Peep,q.x,q.y,q.z+.6,1.,n0); } if(a && b<6. && b>.3) s.hums.push_back({Loop::Musicbox,{q.x,q.y,q.z+.6},.5,1.35}); break; }
    case Gift::Train: {
        const double t=a && a->v[0]>0.?now-a->began-a->v[0]:0.,w=Along(t); const bool goes=t>0. && t<Whole; const int all=27; for(int n=0;n<all;n++) { const Set1 p=On(q,n*2.*Pi/all); s.Put(Model::Rail,p.x,p.y,Surface(p.x,p.y)+.02,p.yaw,1.); }
        for(int n=0;n<2;n++) { const Set1 p=On(q,w-n*1.95/Ring1); Prop& m=s.Put(n?Model::Wagon:Model::Loco,p.x,p.y,Surface(p.x,p.y)+.08+(goes?.02*Hop(now+n*.2,.2):0.),p.yaw,.98); m.tint=n?0xffc22eu:0xee3b45u; if(!goes) { m.round=.5; m.tall=.9; } } const Set1 f=On(q,w+.4/Ring1); for(int n=0;n<4;n++) { const double u=std::fmod(now*.6+n*.25,1.); s.Put(Model::Smoke,f.x,f.y,q.z+1.4+1.2*u,now,(goes?.30:.14)*Bump(u)).tint=0xffffffu; }
        if(a && goes && hulp::Beat(r,t,7.)) r.Say(Hear::Toot,f.x,f.y,q.z+1.,.9,1);
        if(goes) s.hums.push_back({Loop::Musicbox,{f.x,f.y,q.z+1.},.35,1.1});
        const int chug=int(w*Ring1/1.3); if(a && goes && chug%2==0 && chug!=int(Along(t-r.step)*Ring1/1.3)) r.Say(Hear::Click,f.x,f.y,q.z+.3,.5);
        break; }
    case Gift::Fireflies: {     // by day they sleep in the bush; clap, and they make him something
        { Prop& m=s.Put(Model::Shrub,q.x,q.y,q.z,q.yaw,1.1); m.round=.5; m.tall=1.; } const double wake=std::max(night,b<9.?1.:.0); if(wake>.05) for(int n=0;n<30;n++) { const double w=1.1+1.3*Dice(n,1),e=now*(.4+.5*Dice(n,2))+n*2.4,u=a?Soft(b/1.2)*(1.-Soft((b-7.)/1.5)):0.,p1=2.*Pi*n/30.; const double hx=16.*std::pow(std::sin(p1),3.)*.07,hz=(13.*std::cos(p1)-5.*std::cos(2.*p1)-2.*std::cos(3.*p1)-std::cos(4.*p1))*.07; const V h=hulp::Off(q.x,q.y,yaw+Pi*.5,hx); Prop& m=s.Put(Model::Spark,Mix(q.x+w*std::cos(e),h.x,u),Mix(q.y+w*std::sin(e),h.y,u),Mix(q.z+.6+1.6*Dice(n,3)+.3*std::sin(now+n),q.z+2.6+hz,u),now+n,.18*wake); m.tint=0xd0ff7au; m.glow=1.; }
        if(hit) { r.Say(Hear::Twinkle,q.x,q.y,q.z+2.,1.2,n0); r.Say(Hear::Magic,q.x,q.y,q.z+2.,.5); } s.Light(q.x,q.y,q.z+1.6,0xd8ff8au,.7*wake,8.); break; }
    case Gift::Cannon: {
        const double e=.75+(b<1.2?.25*std::exp(-3.*b)*std::cos(b*14.):0.); { Prop& m=s.Put(Model::CannonCart,q.x,q.y,q.z,q.yaw,.55); m.round=.7; m.tall=.8; Prop& k=s.Put(Model::Cannon,q.x,q.y,q.z+.56,q.yaw,.55); k.pitch=e; k.squash=b<.5?1.+.15*std::sin(b*26.):1.; } if(hit) { const V m=At(q,1.2,0.,1.6); r.Say(Hear::Bang,m.x,m.y,m.z,.5); r.Say(Hear::Confetti,m.x,m.y,m.z+.8,1.4); }
        if(a && b<2.6) for(int n=0;n<12;n++) { const double f=1.+4.5*b*(.6+.6*Dice(n,n0)); const V p=At(q,f,(Dice(n,3)-.5)*3.*b); Prop& k=s.Put(n%3?Model::Star:Model::Balloon,p.x,p.y,q.z+1.5+4.6*b-2.3*b*b*(n%3?1.:.3),now*3.+n,(n%3?.10:.34)*(1.-Soft((b-2.)/.6))); k.tint=Bright[n%7]; k.glow=.5; }
        break; }
    case Gift::Cloud: {         // it waters his flowers
        const double rain=b<7.?1.-Soft((b-6.)/1.):0.,z=q.z+2.2+.08*std::sin(now*1.1)+(b<.8?.12*std::sin(b*24.)*(1.-b/.8):0.); { Prop& m=s.Put(Model::CloudGlad,q.x,q.y,z,yaw,.72); m.tint=rain>.1?0xd4dde8u:0xfff4f8u; m.squash=1.+.04*std::sin(now*2.)+(b<.8?.1*std::sin(b*20.):0.); } for(int n=0;n<int(16*rain);n++) { const double u=std::fmod(now*1.4+Dice(n,1),1.),w=.8*std::sqrt(Dice(n,2)),e=n*2.4; s.Put(Model::Jet,q.x+w*std::cos(e),q.y+w*std::sin(e),z-.2-1.9*u,0.,.07).tint=0x9ad8ffu; }
        const double grow=a?Clamp01(b/5.)*(1.-Soft((b-50.)/20.)):0.; for(int n=0;n<10;n++) { const double e=n*2.4,w=.25+.9*Dice(n,7); const V f=hulp::Off(q.x,q.y,e,w); s.Put(Model::Flowers,f.x,f.y,Surface(f.x,f.y),e,(.55+.35*Dice(n,8))*(1.+.6*grow)).tint=Bright[n%7]; } if(hit) { r.Say(Hear::Giggle,q.x,q.y,z,.8,1); r.Say(Hear::Splash,q.x,q.y,q.z+.2,.3); } break; }
    case Gift::Ducklings: for(int n=0;n<5;n++) { const double jump=b<2.?.6*Bump((b-.14*n)/.5):0.,e=now*.5-n*.42+q.yaw; const V p=hulp::Off(q.x,q.y,e,1.15); s.Put(Model::Duckling,p.x,p.y,Surface(p.x,p.y)+.04*Hop(now+n*.1,.2)+jump,e+Pi*.5,.62); if(a && n0 && b>=.14*n && b-r.step<.14*n) r.Say(Hear::Note,p.x,p.y,q.z+.6,.8,Tune[n]+12); } s.Put(Model::Flowers,q.x,q.y,q.z,0.,1.1).tint=0xffe23au; if(hit) r.Say(Hear::Peep,q.x,q.y,q.z+.5,1.,n0); break;
    case Gift::Choir: {         // the first line of Vader Jakob, in the voices of a frog, a mouse, a duckling and an owl
        constexpr int Line1[8]={0,2,4,0,0,2,4,0}; constexpr Model Who1[4]={Model::Frog,Model::Mouse,Model::Duckling,Model::Owl}; constexpr Hear Voice[4]={Hear::Croak,Hear::Peep,Hear::Quack,Hear::Hoot}; { const V p=At(q,-.25,-1.7,.03); s.Put(Model::Carpet,p.x,p.y,p.z,q.yaw+Pi*.5,.7).wide=1.2; }
        for(int k=0;k<4;k++) { const V p=At(q,.1*(k%3!=0),-1.2+.8*k); double up=0.,sq=1.; for(int n=0;n<8;n++) if(n%4==k) { const double u=(b-.2-.42*n)/.4; if(u>0. && u<1.) { up=.25*Bump(u); sq=1.+.15*Bump(u); if(a && b-r.step<.2+.42*n) { r.Say(Voice[k],p.x,p.y,p.z+.5,.7,Line1[n]/2); r.Say(Hear::Note,p.x,p.y,p.z+.8,.9,Line1[n]); } } } const bool sleeps=c.d>14. && b>5.; if(sleeps) sq=.75+.04*std::sin(now*1.5+k); Prop& m=s.Put(Who1[k],p.x,p.y,p.z+up,To(p.x,p.y,c,q.yaw),k==0?1.7:k==3?1.05:1.); m.squash=sq; if(k==3) s.Put(Model::OwlHead,p.x,p.y,p.z+up+.55*sq,To(p.x,p.y,c,q.yaw),1.05); } break; }
    case Gift::Penguins: {
        s.Put(Model::Floe,q.x,q.y,q.z+.02,q.yaw,.6); { const V h=At(q,-1.7,.9); Prop& m=s.Put(Model::Igloo,h.x,h.y,q.z,q.yaw,.62); m.round=.75; m.tall=.8; } const double turn=b<4.?Soft(b/4.)*9.:0.; for(int n=0;n<2;n++) { const double e=now*.8+n*Pi+turn; const V p=hulp::Off(q.x,q.y,e,.95); Prop& m=s.Put(Model::Penguin,p.x,p.y,q.z+.10,e+Pi*.5+(b<4.?turn*2.:0.),.8); m.pitch=-1.25; m.tint=Bright[n*3]; } if(hit) { r.Say(Hear::Honk,q.x,q.y,q.z+.5,.7,n0); r.Say(Hear::Splash,q.x,q.y,q.z+.2,.35); } break; }
    case Gift::Snail: {
        const double w=now*.10+(a?a->beats:0)*1.1-(b<2.?1.1*(1.-Soft(b/2.)):0.); const V p=hulp::Off(q.x,q.y,w,1.25); const bool hot=b<2.; Prop& m=s.Put(Model::Snail,p.x,p.y,Surface(p.x,p.y),w+Pi*.5,.8); m.wide=1.+(hot?.16:.05)*std::sin(now*(hot?14.:3.)); m.squash=1./m.wide; m.tint=0xff4a5au; const V k=hulp::Off(p.x,p.y,w+Pi*.5,-.08); s.Put(Model::Crown,k.x,k.y,p.z+.62/m.wide,w,.42); for(int n=0;n<5;n++) { const V f=hulp::Off(q.x,q.y,n*1.26,.45); s.Put(Model::Flowers,f.x,f.y,Surface(f.x,f.y),n,.9).tint=Bright[n]; } if(hot) for(int n=0;n<3;n++) { const double u=std::fmod(now*2.6+n*.33,1.); const V d=hulp::Off(p.x,p.y,w-Pi*.5,.5+.7*u); s.Put(Model::Smoke,d.x,d.y,p.z+.1+.2*u,n,.22*Bump(u)); } if(hit) r.Say(Hear::Squeak,p.x,p.y,p.z+.5,1.,n0); break; }
    case Gift::Glutton: {
        const V t=At(q,.9,.9); { Prop& m=s.Put(Model::Crate,t.x,t.y,t.z,q.yaw,.42); m.round=.3; m.tall=.4; } const double u=b/.5,chew=b>.5 && b<2.?std::sin(b*18.)*(1.-b/2.):0.,size=.85+(a?.05*(a->beats%5):0.); const bool full=a && a->beats%5==0 && a->beats>0; for(int n=0;n<4;n++) s.Put(Model::Pancake,t.x,t.y,t.z+.36+.05*n,n,.8); if(u<1.) { Prop& p=s.Put(Model::Pancake,Mix(t.x,q.x,u),Mix(t.y,q.y,u),Mix(t.z+.6,q.z+.6,u)+.9*Bump(u),now*7.,.8); p.pitch=now*8.; }
        Prop& m=s.Put(Model::Fuzzy,q.x,q.y,q.z+(close?.06*Hop(now,.6):0.),yaw,size); m.squash=1.+.03*std::sin(now*2.)+.12*chew; m.tint=0xb46af0u; m.round=.45; m.tall=1.; if(hit) r.Say(Hear::Whoosh,t.x,t.y,t.z+.6,.4); if(a && b>.5 && b<.5168) r.Say(Hear::Munch,q.x,q.y,q.z+.7,.8,n0); if(full && b>1.8 && b<1.8168) { r.Say(Hear::Burp,q.x,q.y,q.z+1.,1.); r.Say(Hear::Confetti,q.x,q.y,q.z+1.4,.7); } break; }
    case Gift::Bubbles: {
        const double push=b<.45?Bump(b/.45):0.; { Prop& m=s.Put(Model::Blower,q.x,q.y,q.z,q.yaw,.75); m.squash=1.-.1*push; m.round=.6; m.tall=1.; const V h=At(q,-.47,0.,.79); s.Put(Model::BlowerArm,h.x,h.y,h.z,q.yaw,.75).pitch=-.35+.75*push; } const V m=At(q,1.16,0.,.95); const int many=b<9.?14:3; for(int n=0;n<many;n++) { const double u=many>3?(b-.12*n)/(5.+3.*Dice(n,2)):std::fmod(now*.13+n/3.,1.); if(u<=0. || u>=1.) continue; const V p=hulp::Off(m.x,m.y,q.yaw+1.1*std::sin(n*2.),.2+3.6*u,.4*std::sin(now+n)); Prop& k=s.Put(Model::Bubble,p.x,p.y,m.z+.1+3.6*u+.2*std::sin(now*1.3+n),now+n,(.10+.26*Dice(n,1))*Clamp01(u*9.)); k.glow=.5; k.squash=1.+.08*std::sin(now*5.+n); } if(hit) r.Say(Hear::Bubbles,m.x,m.y,m.z,1.); break; }
    case Gift::Post: {
        const double hop=b<1.?.4*Bump(b/.6):close?.06*Hop(now,.7):0.; { Prop& m=s.Put(Model::Letterbox,q.x,q.y,q.z+hop,yaw,.92); m.tint=0xff3a3au; m.round=.4; m.tall=1.3; m.squash=1.+(b<1.?.12*std::sin(b*18.)*(1.-b):.015*std::sin(now*2.)); } if(a && b<5.) { const double u=Spring(b/.8); const V p=hulp::Off(q.x,q.y,yaw,.3+.6*u); Prop& m=s.Put(Model::Letter,p.x,p.y,q.z+.95+.75*u,yaw,(.6+.9*u)*(1.-Soft((b-4.4)/.6))); m.tint=Bright[n0%7]; for(int n=0;n<5;n++) { const double e=std::fmod(b*.5+n*.2,1.); const V h=hulp::Off(p.x,p.y,n*1.3,.2+.6*e); s.Put(Model::Heart,h.x,h.y,q.z+1.8+1.3*e,yaw,.26*Bump(e)*Clamp01(5.-b)).glow=.5; } } if(hit) { r.Say(Hear::Pop,q.x,q.y,q.z+1.2,.9); r.Say(Hear::Babble,q.x,q.y,q.z+1.2,.8,2); } break; }
    case Gift::Fish: {
        { Prop& m=s.Put(Model::Shell,q.x,q.y,q.z,q.yaw,.45); m.round=.5; m.tall=.6; } const double burst=b<2.?Bump(b/2.):0.; for(int n=0;n<8;n++) { const double e=n*Pi*.25+now*(.7+2.*burst),w=(1.1+.3*(n%2))*(1.+.7*burst); Prop& m=s.Put(Model::Fish,q.x+w*std::cos(e),q.y+w*std::sin(e),q.z+1.2+.45*(n%3)+.12*std::sin(now*1.4+n)+.8*burst,e+Pi*.5+.15*std::sin(now*8.+n),.62); m.tint=Bright[(n*3)%7]; m.glow=.15+.4*night; } if(hit) { r.Say(Hear::Bubbles,q.x,q.y,q.z+1.,1.); r.Say(Hear::Twinkle,q.x,q.y,q.z+1.6,.8,n0); } break; }
    case Gift::Rainbow: {
        for(int n=0;n<13;n++) { const double e=Pi*(n+.5)/13.; const V f=At(q,-.5,1.75*std::cos(e)); Prop& m=s.Put(Model::Bow,f.x,f.y,q.z+1.75*std::sin(e),q.yaw+Pi*.5,.2); m.pitch=e+Pi*.5; m.wide=1.75*Pi/13./.2*1.05; m.glow=.35+(b<3.?.6*Bump((b-.08*n)/1.):0.); } { Prop& m=s.Put(Model::GoldPot,q.x,q.y,q.z,q.yaw,.75); m.round=.5; m.tall=.7; m.squash=b<1.?1.+.15*std::sin(b*18.)*(1.-b):1.; } if(a && b<2.4) for(int n=0;n<16;n++) { const double u=(b-.05*n)/1.3; if(u<=0. || u>=1.) continue; const double e=n*2.4+n0,f=.3+1.7*u*Dice(n,1); Prop& m=s.Put(Model::Coin,q.x+f*std::cos(e),q.y+f*std::sin(e),q.z+.7+2.2*Bump(u*.92)*(.6+.5*Dice(n,2))-.6*u,e,.8); m.pitch=now*9.+n; m.glow=.2; } if(hit) { r.Say(Hear::Chime,q.x,q.y,q.z+1.,.8,n0); r.Say(Hear::Note,q.x,q.y,q.z+1.,1.,Tune[n0%8]); } break; }
    case Gift::Sheep: for(int n=0;n<2;n++) { const V p=At(q,n?-.5:.3,n?.8:-.6); const double e=b-.25*n,jump=e>0. && e<.6?.8*Bump(e/.6):0.; const bool sleeps=night>.5 && b>6.; const double graze=!sleeps && c.d>5.?.18*std::max(0.,std::sin(now*.7+n*2.)):0.; Prop& m=s.Put(Model::Sheep,p.x,p.y,Surface(p.x,p.y)+jump,c.d<5.?To(p.x,p.y,c,q.yaw):q.yaw+n*1.7+.3*std::sin(now*.2+n),n?.72:.95); m.squash=sleeps?.74+.04*std::sin(now*1.3+n):1.; m.pitch=-graze; m.round=.42; m.tall=.8; if(sleeps) { const double u=std::fmod(now*.3+n*.5,1.); s.Put(Model::Zed,p.x,p.y,q.z+1.+.9*u,0.,.2*Bump(u)).tint=0xbfe0ffu; } } if(hit) r.Say(Hear::Baa,q.x,q.y,q.z+.8,1.,n0%3); break;
    case Gift::Geese: {         // she sits in the grass with her goggles on; say hello, and she flies a round
        const double u=a && b<7.?Soft(b/7.):0.; const bool up=a && b<7.; const double e=q.yaw+2.*Pi*2.*u,w=up?2.6*Soft(b/1.2)*(1.-Soft((b-5.8)/1.2)):0.,z=q.z+.20+(up?2.4*Soft(b/1.6)*(1.-Soft((b-5.2)/1.8)):0.),y1=up && w>.3?e+Pi*.5:yaw,flap=std::sin(now*(up?10.:1.4)); const V p=hulp::Off(q.x,q.y,e,w); if(!up) { Prop& m=s.Put(Model::GooseSits,q.x,q.y,q.z+.02+.05*Hop(now,.7)*(close && b>9.),yaw,1.05); m.tint=0xe8463cu; m.round=.35; m.tall=.7; m.squash=1.+.02*std::sin(now*1.6)+(a && b<7.6?.12*std::sin((b-7.)*18.)*(7.6-b):0.); if(hit) r.Say(Hear::Honk,q.x,q.y,q.z+.6,.9,n0); break; } Prop& m=s.Put(Model::Goose,p.x,p.y,z,y1,.95); m.tint=0xe8463cu; for(int k=0;k<2;k++) { const V h=hulp::Off(p.x,p.y,y1,.05,(k?-1.:1.)*.12); Prop& v=s.Put(Model::GooseWing,h.x,h.y,z+.09,k?y1+Pi:y1,.95); v.roll=-(.1+.6*flap); } if(hit) r.Say(Hear::Honk,q.x,q.y,q.z+.6,.9,n0); break; }
    case Gift::Cake: {
        { Prop& m=s.Put(Model::Crate,q.x,q.y,q.z,q.yaw,.7); m.round=.5; m.tall=1.1; } const double top=q.z+.56,size=.27; s.Put(Model::Cake,q.x,q.y,top,q.yaw,size); for(int k=0;k<7;k++) { const double e=q.yaw+k*2.*Pi/7.; const V p=hulp::Off(q.x,q.y,e,1.42*size); s.Put(Model::Candle,p.x,p.y,top+.98*size,0.,.42).tint=Bright[k]; const bool out=a && a->beats>0 && b<7.+.5*k; if(!out) { Prop& f=s.Put(Model::Flame,p.x,p.y,top+.98*size+.26,now+k,.5+.07*std::sin(now*17.+k*3.)); f.glow=1.; } else if(b<1.6) { const double u=b/1.6; s.Put(Model::Smoke,p.x,p.y,top+.7+.7*u,now,.09*Bump(u)); } } s.Light(q.x,q.y,top+1.,0xffb860u,(b<7. && a && n0?0.:.7)*(.3+.7*night),6.); if(hit) { r.Say(Hear::Puff,q.x,q.y,top+.8,1.,n0); r.Say(Hear::Cheer,q.x,q.y,top+1.,.4); } break; }
    case Gift::Hero: {          // the lamp that puts his star on the clouds: then somebody needs him, soon
        const double on=b<16.?Soft(b/1.)*Soft((16.-b)/3.):0.; Prop& p=s.Put(Model::StarLamp,q.x,q.y,q.z,q.yaw+(b<1.2?2.*Pi*Soft(b/1.2):0.),1.); p.round=.5; p.tall=1.2; p.glow=std::max(.12+.25*night,on); if(on>.02) { Beacon(g,s,q.x,q.y,q.z,now,on*(.35+.65*night)); s.Light(q.x,q.y,q.z+1.4,0xffe9a8u,1.2*on,9.); }
        if(hit) { r.Say(Hear::Click,q.x,q.y,q.z+1.,1.); r.Say(Hear::Magic,q.x,q.y,q.z+1.4,1.); if(a->beater==r.self) r.asked=600.; } break; }
    default: break;
    }
}
}
