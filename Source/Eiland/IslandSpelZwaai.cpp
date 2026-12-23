// The swing with stiff arms: one sits on it, the other pushes. See IslandSpelWeide.h. Pushed well five times or so it goes right over the
// top, and the one on it lets go whenever he likes: into the hay, or onto the cushion that makes a rude noise.
// A swing that nobody touches goes the same way everywhere, so only what somebody does is said: from that moment, at that angle, that fast.
// Whoever pushes decides about the push and whoever leaps about the leap, each at once on his own screen.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Pi=3.14159265358979323846,Pull=15.,K=Pull/Weide::ZwaaiArm,Tick=1./240.,Shove=.32,Reach=-.80;
double Soft(double a,double b,double t) { const double k=std::clamp((t-a)/(b-a),0.,1.); return k*k*(3.-2.*k); }
// A moment of the swing itself. Over the top it never hangs: it always just makes it.
void Swings(double& a,double& w,double extra,double brake,int& over)
{
    w+=(-K*std::sin(a)-brake*w+extra)*Tick; if(std::abs(a)>2.6 && std::abs(w)<.55) w=w<0.?-.55:.55;
    a+=w*Tick; if(a>Pi) { a-=2.*Pi; over++; } else if(a<-Pi) { a+=2.*Pi; over++; }
}
}

double Weide::Swing::Power() const { return rw*rw*.5/K+1.-std::cos(ra); }

// Until he can push: the seat starts forward and is within his reach. 0: now; negative when it takes longer than a second.
double Weide::Ripe() const
{
    double a=swing.ra,w=swing.rw; int over=0; if(swing.Power()<.03) return 0.;
    for(int i=0;i<240;i++) { if(w>=0. && a>Reach && a<.05) return i*Tick; Swings(a,w,0.,.05,over); }
    return -1.;
}

// Where he comes down when he lets go like this. Far away it gets harder and harder to come any further, so there is always something soft.
Weide::Leap Weide::Leaps() const
{
    Leap l; const double v=std::min(11.,swing.w*ZwaaiArm); l.x0=ZwaaiArm*std::sin(swing.a); l.z0=ZwaaiTop-ZwaaiArm*std::cos(swing.a); l.vz=std::clamp(v*std::sin(swing.a)+2.2,1.2,8.6); const double vx=std::max(1.,v*std::cos(swing.a)+1.2);
    const auto lasts=[&](double z) { return (l.vz+std::sqrt(std::max(0.,l.vz*l.vz+2.*LeapG*(l.z0-z))))/LeapG; };
    const double far=std::max(0.,l.x0+vx*lasts(.7)-3.6); l.x1=3.6+10.4*(1.-std::exp(-far/7.5)); l.zone=l.x1<6.1?0:l.x1<10.6?1:2; if(l.zone==2) l.x1=12.6+(l.x1-12.6)*.5;
    l.z1=l.zone==0?.35:l.zone==1?.95:.85; l.flies=lasts(l.z1); l.vx=(l.x1-l.x0)/l.flies; return l;
}
double Weide::Ends() const { return Leaps().flies+(Leaps().zone==2?Bounce:0.)+LiesLong+WalksLong; }

// The one who let go, from then on: he flies, lies in it (off the cushion he bounces once more), and walks back.
void Weide::Flight(double s,double& x,double& y,double& z,int& part,double& part01) const
{
    const Leap l=Leaps(); y=0.;
    if(s<l.flies) { x=l.x0+l.vx*s; z=l.z0+l.vz*s-.5*LeapG*s*s; part=0; part01=s/l.flies; return; }
    s-=l.flies; double at=l.x1,from=l.zone==2?.6:l.z1; const double low=l.zone==0?.10:l.zone==1?.35:.30;
    if(l.zone==2) { if(s<Bounce) { const double k=s/Bounce; x=l.x1+(16.2-l.x1)*k; z=l.z1+(.6-l.z1)*k+13.*k*(1.-k); part=1; part01=k; return; } s-=Bounce; at=16.2; }
    if(s<LiesLong) { x=at; z=low+(from-low)*std::max(0.,1.-s/.16); part=2; part01=s/LiesLong; return; }
    const double k=Soft(0.,1.,(s-LiesLong)/WalksLong); x=at+(-2.35-at)*k; y=1.15+(2.9-1.15)*std::sin(Pi*std::min(1.,k*1.02)); y*=std::min(1.,k*5.); z=low*std::max(0.,1.-k*6.); part=3; part01=k;
}

void Weide::Zwaait(Control& c,double dt)
{
    auto& s=swing; s.slip*=std::exp(-dt*6.); s.offX*=std::exp(-dt*5.); s.offZ*=std::exp(-dt*5.);
    const int sitter=Who(Zwaai,0),pusher=Who(Zwaai,1); const bool boss=Mine(Zwaai),his=me.on==Zwaai;
    const auto event=[&] { s.n++; s.t=now; s.a=s.ra; s.w=s.rw; s.kick=0.; urgent[Zwaai]=true; };
    // ---- It goes on by itself.
    if(now-s.rt>20. || now<s.rt-1.) { s.ra=s.rw=0.; s.rt=now; }
    while(s.rt+Tick<=now) { const int was=s.loops; const double since=s.rt-s.t; Swings(s.ra,s.rw,since>=0. && since<Shove?s.kick/Shove:0.,s.away?.9:.05,s.loops); s.rt+=Tick; if(s.loops!=was) { s.over=s.rt; wins+=s.loops-s.sat==1; if(his) me.joy=2.; } }
    if(his) { me.c=std::max(0.,me.c-dt*2.6); if(c.jump) { me.taps++; me.c=1.; } me.holds=me.c>.3; }
    // ---- Off, and back again on foot; then the other one may.
    if(s.away) {
        if(now-s.t>=Ends()) { s.away=false; s.sat=s.loops; s.shoves=0; s.wants=s.early=-9.; turns[Zwaai]++; swaps++; if(his) { me.a=me.b=me.c=0.; aimX=aimY=0.; } }
        return;
    }
    if(!Both(Zwaai)) { s.sat=s.loops; s.shoves=0; s.wants=s.early=-9.; return; }
    // ---- Whoever pushes. A little too soon: he waits with his hands ready. Much too soon, and it comes at him: he sits down with a bump.
    if((pusher==Self || (pusher==Town && boss)) && now-s.pushed>1.) {
        const double ripe=Ripe(); bool goes=false; double well=1.;
        if(pusher==Self) {
            const bool hammers=now-s.pressed<.45; if(c.jump) s.pressed=now;
            if(c.jump && now-s.swept>1.5) {
                if(ripe==0.) { goes=true; well=s.Power()<.2 || s.ra<-.5?1.:.45+.55*std::clamp(-s.ra/.5,0.,1.); }
                else if(ripe>0. && ripe<(hammers?.9:.36)) { s.early=now+ripe; s.well=1.-.5*ripe/.36; }
                else if(s.rw*ZwaaiArm<-2.4 && s.ra<.5 && s.ra>-1.1 && (!hammers || now-s.swept>9.)) { event(); s.w=s.rw*=.84; s.swept=now; s.sweeps++; me.joy=1.6; s.kind=2; }
            }
            if(s.early>0. && now>=s.early) { goes=true; well=s.well; s.early=-9.; }
        } else if(ripe==0. && now-me.since>1.) { goes=true; well=.6+.4*double((uint32_t(s.n)*2654435761u>>13)%5u)/4.; }
        if(goes) {
            event(); const double add=std::min((.27+.25*well)*K,std::max(.1,(2.75-s.Power())*K)); s.kick=std::sqrt(s.w*s.w+2.*add)-s.w; s.pushed=now; s.pushes++; s.shoves++; s.kind=1; if(well>.93) s.good++;
        }
    }
    // ---- Whoever sits lets go, as soon as it goes forward. Until then he already holds his arms up.
    if(sitter==Self && c.jump && now-me.since>.7 && (s.shoves>=4 || (s.Power()<.06 && now-std::max(s.pushed,me.since)>5.))) s.wants=now;                    // first it has to go
    if(sitter==Town && boss && s.wants<now-5. && (s.loops-s.sat>=1+int(uint32_t(s.n)%2u) || s.shoves>=9)) s.wants=now+.6;
    if((sitter==Self || (sitter==Town && boss)) && now>=s.wants && now-s.wants<5. && s.rw>.2 && s.ra>.12 && s.ra<1.5) { event(); s.rw*=.5; s.away=true; s.wants=-9.; s.leaps++; s.kind=3; wins++; if(his) me.joy=2.5; }
    if((sitter==Self || (sitter==Town && boss)) && now>=s.wants && now-s.wants<5. && s.Power()<.06 && s.ra>-.1) { event(); s.a=.35; s.w=.4; s.away=true; s.wants=-9.; s.leaps++; s.kind=3; }      // it hangs still: he just hops off
}

void Weide::TellsSwing(Bag& b) const
{
    const auto& s=swing; b.Two(uint32_t(s.n)).Byte(uint32_t(s.away)|uint32_t(s.kind)<<1).Four(uint32_t(int64_t(std::llround(s.t*1000.)))).Fix(s.a,.0002,2).Fix(s.w,.0005,2).Fix(s.kick,.0005,2);
}
void Weide::HearsSwing(Unbag& b,int who)
{
    const int n=int(b.Two()); const uint32_t f=b.Byte(); const int32_t d=int32_t(b.Four()-uint32_t(int64_t(std::llround(now*1000.)))); const double t=now+std::clamp(d*.001,-900.,900.),a=b.Fix(.0002,2),w=b.Fix(.0005,2),kick=b.Fix(.0005,2);
    if(!b.End()) return;
    auto& s=swing; const bool away=f&1u; const int ahead=int(int16_t(uint16_t(n-s.n)));
    if(ahead<0) return;
    if(std::abs(t-s.t)<.002 && s.kind==int(f>>1&3u)) { s.n=n; return; }              // that is known
    // He is already flying here, and over there they pushed the empty seat a moment before they knew.
    if(s.away && !away && t<s.t+1.5 && Who(Zwaai,0)==Self) { s.n=n+1; urgent[Zwaai]=true; return; }
    if(ahead==0 && (s.away!=away?s.away:who>number && number>=0 && me.on==Zwaai)) return;                                    // both at the same moment: the leap counts, and otherwise the lowest number
    const double was=s.ra+s.slip,wasX=ZwaaiArm*std::sin(was),wasZ=ZwaaiTop-ZwaaiArm*std::cos(was); const bool leapt=away && !s.away,old=now-t>12.; s.n=n; s.t=t; s.a=a; s.w=w; s.kick=kick; s.away=away && now-t<Ends(); s.kind=int(f>>1&3u); s.ra=a; s.rw=away?w*.5:w; s.rt=t; if(old) { s.ra=s.rw=0.; s.rt=now; }
    if(!old) { if(s.kind==1) { s.pushed=now; s.pushes++; s.shoves++; } if(s.kind==2) { s.swept=now; s.sweeps++; } if(s.kind==3) { s.leaps++; if(me.on==Zwaai) me.joy=2.5; } }
    int over=0; while(s.rt+Tick<=now) { const double since=s.rt-s.t; Swings(s.ra,s.rw,since>=0. && since<Shove?s.kick/Shove:0.,s.away?.9:.05,over); s.rt+=Tick; }
    double off=was-s.ra; while(off>Pi) off-=2.*Pi; while(off<-Pi) off+=2.*Pi; s.slip=std::clamp(off,-1.2,1.2);
    // He let go a moment ago over there: here he leaves from where he was seen, and is where he should be before he comes down.
    if(leapt && s.away && now-t<.6) { double x=0.,y=0.,z=0.,k=0.; int part=0; Flight(now-t,x,y,z,part,k); s.offX=wasX-x; s.offZ=wasZ-z; }
}
}
