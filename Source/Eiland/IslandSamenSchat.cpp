#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace schat
{
constexpr double Pi1=3.14159265358979;
// The best one comes first.
constexpr Schat::Gift Order[]={Schat::Gift::Swap,Schat::Gift::Duck,Schat::Gift::Spring,Schat::Gift::Party,Schat::Gift::Quick,Schat::Gift::Trail};
double Soft1(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
}

double Schat::Luck() { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }
double Schat::Age(const Game& g) const { return g.words.clock-since; }
double Schat::Lasts(Gift what)
{
    switch(what) { case Gift::Swap: return 90.; case Gift::Duck: return 60.; case Gift::Spring: return 60.; case Gift::Party: return 24.; case Gift::Quick: return 50.; case Gift::Trail: return 90.; default: return 0.; }
}
void Schat::Goes(Phase to,double when) { phase=to; since=when; }

bool Schat::Near(const Game& g) const
{
    if(phase!=Phase::Stands || mine || g.active!=Foot || g.words.me<0 || g.company.Busy() || g.twosome.Busy() || (locks>>g.words.me&1)) return false;
    const Pose& p=g.fleet[Foot]; return std::hypot(p.x-x,p.y-y)<Reach && std::abs(p.z-z)<2.5;
}

bool Schat::Solid(const Game& g,double px,double py,double pz,double radius,double tall,const Pose* from) const
{
    if(radius>.5 || !There(g)) return false;      // a car it jumps out of the way of (IslandSamenSchatShow.cpp)
    const double r=.86+radius,dx=px-x,dy=py-y;
    if(std::abs(dx)>r || std::abs(dy)>r || pz>z+1.9 || pz+tall<z || dx*dx+dy*dy>=r*r) return false;
    if(from) { const double was=std::hypot(from->x-x,from->y-y); if(was<r && std::hypot(dx,dy)>=was-1.e-9) return false; }
    return true;
}

double Schat::Tall(const Game& g,int who,double usual) const
{
    if(phase!=Phase::Gift || gift!=Gift::Swap || who<0 || who>=8) return usual;
    // The children are big first and the fathers small; without a father the one who opened the first lock. Halfway they change.
    bool any=false,all=true; for(int i=0;i<8;i++) if(who==i || i==g.words.me || (g.words.who>>i&1u)) { any|=grown[size_t(i)]; all&=grown[size_t(i)]; }
    int nth=0; for(int i=0;i<who;i++) nth+=i==g.words.me || (g.words.who>>i&1u);
    const bool big=any && !all?!grown[size_t(who)]:nth%2==0;
    constexpr double Big=2.9,Small=.42; const double t=Age(g),whole=Lasts(gift),half=whole*.5;
    const double a=big?Big:Small,b=big?Small:Big;
    if(t<half) return usual+(a-usual)*schat::Soft1(t/1.1);
    if(t<whole-1.2) return a+(b-a)*schat::Soft1((t-half)/1.3);
    return b+(usual-b)*schat::Soft1((t-whole+1.2)/1.1);
}

// Somewhere between them, close enough to walk to: dry, level, nothing in the way, and in sight of the sky.
bool Schat::Pick(const Game& g,double& px,double& py,double& pz)
{
    const Pose& me=g.Player(); double mx=me.x,my=me.y; int n=1;
    for(int i=0;i<Company::Most;i++) { const auto& f=g.company.all[size_t(i)]; if(f.here && std::hypot(f.x-me.x,f.y-me.y)<420.) { mx+=f.x; my+=f.y; n++; } }
    if(n<2) return false;                          // they are too far apart
    mx/=n; my/=n;
    for(int tries=0;tries<60;tries++) {
        const double way=Luck()*2.*schat::Pi1, far=(asks?9.:28.)+(asks?6.:50.)*Luck()+tries*.8; const double x1=mx+far*std::cos(way), y1=my+far*std::sin(way), z1=Surface(x1,y1);
        if(z1<.6 || g.Obstructed(x1,y1,z1,1.6,4.) || g.Obstructed(x1,y1,z1+3.,3.6,14.)) continue;      // and room for its parachute
        bool flat=true; for(int k=0;k<8;k++) { const double a=k*schat::Pi1*.25; flat&=std::abs(g.Floor(x1+2.2*std::cos(a),y1+2.2*std::sin(a),z1+1.)-z1)<.35; }
        if(!flat || std::abs(g.Floor(x1,y1,z1+30.)-z1)>.3) continue;      // not under a roof
        bool free=true; for(const auto& f:g.company.all) if(f.here && std::hypot(f.x-x1,f.y-y1)<7.) free=false;
        if(!free || std::hypot(me.x-x1,me.y-y1)<7.) continue;
        px=x1; py=y1; pz=z1; return true;
    }
    return false;
}

void Schat::Step(Game& g,Control& c,double dt)
{
    Words& w=g.words;
    if(!w.on || w.me<0 || !w.who) {
        // Alone again. What was going on ends by itself.
        if(phase!=Phase::None) { if(phase==Phase::Gift) moments.push_back({What::Over}); *this=Schat(); }
        for(Words::Word old;w.Take(Topic::Schat,old);) {}
        rest=First; return;
    }
    // Whoever has only just come in first looks at what the others have, also when he is the one who decides from now on.
    if(early<1.6) early+=dt;
    const bool leads=w.Leads() && early>=1.6;
    // ---- His own lock, at once.
    if((c.use || press) && Near(g)) {
        c.use=press=false; mine=true; Bag b; b.Byte(1).Byte(uint32_t(id)); w.Tell(Topic::Schat,b.bytes); moments.push_back({What::Lock,w.me}); had|=uint8_t(1u<<w.me);
        if(leads) locks|=uint8_t(1u<<w.me);
    }
    if(wish) { wish=false; if(phase==Phase::None) { if(leads) asks=100; else { Bag b; b.Byte(2).Byte(0); w.Tell(Topic::Schat,b.bytes); } } }
    for(Words::Word said1;w.Take(Topic::Schat,said1);) {
        Unbag u(said1.bytes); const uint32_t what=u.Byte(),which=u.Byte(); if(!u.End() || said1.who<0 || said1.who>7) continue;
        if(what==2u && leads && phase==Phase::None && !asks) asks=100;
        if(what!=1u) continue;
        if(leads && phase==Phase::Stands && int(which)==id) locks|=uint8_t(1u<<said1.who);
    }
    if(leads) {
        if(mine && phase==Phase::Stands) locks|=uint8_t(1u<<w.me);      // he opened one when somebody else still decided
        if(phase==Phase::None) {
            if(!busy) rest-=dt;
            if(rest<=0. || asks) {
                double px=0.,py=0.,pz=0.; rest=8.;
                if(dice==9u) dice=uint32_t(std::fmod(w.clock,60000.)*1000.)|1u;
                if(Pick(g,px,py,pz)) { id=id%250+1; x=px; y=py; z=pz; locks=0; mine=false; gift=schat::Order[size_t(id-1)%std::size(schat::Order)]; if(asks>0 && asks<=int(std::size(schat::Order))) gift=schat::Order[asks-1]; asks=0; Goes(Phase::Falls,w.clock+.6); }
            }
        }
        if(phase==Phase::Stands) {
            int n=0; for(int i=0;i<8;i++) n+=locks>>i&1;
            if(n>=2) Goes(Phase::Opens,w.clock+.42);
            else if(Age(g)>Waits) { Goes(Phase::None,w.clock); rest=Rest*.6; gift=Gift::None; }
        }
    }
    if(leads || (phase!=Phase::None && early>=1.6)) {
        told-=dt;
        if(told<=0. || phase!=seen || locks!=had) {
            told=.25; Bag b; b.Byte(uint32_t(phase)).Byte(uint32_t(id)).Byte(uint32_t(gift)).Byte(locks).Fix(x,.01,3).Fix(y,.01,3).Fix(z,.01,3).Fix(since,.001,5).Byte(uint32_t(std::clamp(rest,0.,250.)));
            w.Show(Topic::Schat,b.bytes);
        }
    }
    if(!leads) for(int from=0;from<8;from++) {
        // Listen to the lowest number that says something; one who has just come in says nothing yet.
        if(from==w.me || !(w.who>>from&1u)) continue;
        if(const auto* s=w.See(Topic::Schat,from)) {
            Unbag u(s->bytes); const uint32_t p=u.Byte(),n=u.Byte(),what=u.Byte(),open=u.Byte(); const double x1=u.Fix(.01,3),y1=u.Fix(.01,3),z1=u.Fix(.01,3),when=u.Fix(.001,5); const double left=u.Byte();
            const bool sane=u.End() && p<=uint32_t(Phase::Gift) && what<uint32_t(Gift::Count) && std::abs(x1)<20000. && std::abs(y1)<20000. && z1>-5. && z1<2000. && std::abs(when-w.clock)<4000.;
            // The parts that only follow from the clock he knows himself; an older message does not turn that back.
            // What is over does not come back either.
            if(sane && !(int(n)==id && p!=0u && (p<uint32_t(phase) || phase==Phase::None))) {
                if(int(n)!=id) mine=false;
                id=int(n); x=x1; y=y1; z=z1; gift=Gift(what); locks=uint8_t(open); rest=left;
                if(Phase(p)!=phase || std::abs(when-since)>.002) Goes(Phase(p),when);
            }
            break;
        }
    }
    if(!leads) {
        if(mine && phase==Phase::Stands && !(locks>>w.me&1)) { said-=dt; if(said<=0.) { said=1.2; Bag b; b.Byte(1).Byte(uint32_t(id)); w.Tell(Topic::Schat,b.bytes); } }      // the one who decides went home just then: once more to the next
    }
    // ---- What follows from the clock.
    if(phase==Phase::Falls && Age(g)>=Drop) Goes(Phase::Stands,since+Drop);
    if(phase==Phase::Opens && Age(g)>=Lid) Goes(Phase::Gift,since+Lid);
    if(phase==Phase::Gift && Age(g)>=Lasts(gift)) { Goes(Phase::None,since+Lasts(gift)); mine=false; locks=0; if(leads) rest=Rest+60.*Luck(); }
    // ---- What there is to hear and to see.
    for(int i=0;i<8;i++) if((locks&~had)>>i&1) moments.push_back({What::Lock,i});
    had=uint8_t(locks|(mine && phase==Phase::Stands?1u<<w.me:0u));
    if(phase==Phase::None) had=0;
    if(phase!=seen && Age(g)>=0.) {
        if(phase==Phase::Falls) moments.push_back({What::Comes});
        else if(phase==Phase::Stands && seen==Phase::Falls) moments.push_back({What::Lands});
        else if(phase==Phase::Opens) moments.push_back({What::Open});
        else if(phase==Phase::Gift) turned=false;
        else if(phase==Phase::None) moments.push_back({seen==Phase::Gift?What::Over:What::Poof});
        seen=phase;
    }
    if(phase==Phase::Gift && gift==Gift::Swap && !turned && Age(g)>Lasts(gift)*.5) { turned=true; moments.push_back({What::Turn}); }
    // The moment it opens he sees it past his own back, not behind it.
    if(g.active==Foot && !g.framing.hold && ((phase==Phase::Opens && Age(g)>=0.) || (phase==Phase::Gift && Age(g)<2.2))) {
        const Pose& p=g.fleet[Foot]; if(std::hypot(p.x-x,p.y-y)<7.) { Framing& f=g.framing; f.aside=.85; f.range=std::max(f.range,.9); f.x=x; f.y=y; f.z=z+1.1; f.share=.5; }
    }
    if(moments.size()>40) moments.erase(moments.begin(),moments.begin()+20);
}
}
