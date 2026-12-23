#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace toneel
{
constexpr double Tau=6.283185307179586;
double Clamp(double v,double a,double b) { return std::min(b,std::max(a,v)); }
double Smooth(double k) { k=Clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
constexpr double StepTime=.34,StepLong=.92;
constexpr double Times[]={1.,StepTime,.82,1.05,1.15};
}
using namespace toneel;

// Tools/ship/toneel.py and park.py (stage).
const Toneel::Stage Toneel::Places[2]={{-38.4,9.5,4.4,-33.1,9.},{125.05,21.5,4.5,129.2,21.}};

bool Toneel::Begin(Game& g,const char* nook)
{
    const int where=!std::strcmp(nook,"theater")?0:!std::strcmp(nook,"podium")?1:-1;
    if(where<0) return false;
    const Stage& s=Places[where]; const Pose& me=g.fleet[Foot];
    place=where; at=0.; x=Clamp(me.x-LinerX,-s.half,s.half); going=0.; act=None; t=0.; hop=spin=lean=0.; idle=0.; next=None; wants=0.; up=down=true; use=jump=false; before={};
    warm=std::min(warm,.3); if(finale>6.) finale=-1.;
    // Up onto the boards with a leap.
    g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+x; g.hoistTo.y=LinerY+s.y; g.hoistTo.z=s.z; g.hoistTo.yaw=Tau*.25; g.hoist=g.hoistTime=.95; g.hoistArc=1.05;
    return true;
}

void Toneel::Keys(Game& g,Control& c)
{
    if(place<0) return;
    if(g.active!=Foot || g.riding>=0 || g.swim) { place=-1; return; }
    use=use || c.use; jump=jump || c.jump;
    c.use=c.jump=c.boost=c.build=false;
}

void Toneel::Stop(Game& g)
{
    if(place<0) return;
    place=-1; use=jump=false; act=None; hop=spin=lean=0.;
    g.fleet[Foot].speed=g.fleet[Foot].vz=g.fleet[Foot].pitch=g.fleet[Foot].bank=0.; g.motion.lean=0.; g.motion.gait=0.;
}

void Toneel::Do(Act what,double way)
{
    act=what; t=0.; time=Times[what]; idle=0.;
    // Something else than just now is worth more to the hall; but everything is worth something.
    int same=0; for(Act a:before) same+=a==what;
    before={what,before[0],before[1]};
    const double worth[]={0.,.012,.050,.050,.085};
    bool two=false; for(const Heard& h:friends) two=two || (h.who>=0 && h.ago<8.);
    if(finale<0.) warm=std::min(1.,warm+worth[what]*(same==0?1.6:same==1?1.:.6)*(two?1.4:1.));
    if(what==Step1) { ++steps; going=way; }
    else if(what==Leap) { ++leaps; kind=(leaps-1)%3; going=way*.8; }
    else if(what==Bow) { ++bows; kind=(bows-1)%2; going=0.; }
    else if(what==Magic) { ++tricks; kind=(tricks-1)%Tricks; going=0.; }
    lastTold=0.;
    for(Heard& h:friends) if(h.who>=0 && h.act==what && h.ago<.9 && what!=Step1) { ++together; h.ago=5.; warm=std::min(1.,warm+.12); }
}

void Toneel::Does(int who,Act what)
{
    if(what<=None || what>=Acts) return;
    Heard* seat=nullptr;
    for(Heard& h:friends) if(h.who==who) seat=&h;
    if(!seat) for(Heard& h:friends) if(h.who<0 || h.ago>20.) { seat=&h; break; }
    if(!seat) return;
    *seat={who,what,0.};
    if(place>=0 && what!=Step1 && act==what && t<.9) { ++together; seat->ago=5.; warm=std::min(1.,warm+.12); }
}

void Toneel::Around(double dt)
{
    for(Heard& h:friends) if(h.who>=0) { h.ago+=dt; if(h.ago>25.) h=Heard{}; }
    if(finale>=0.) { finale+=dt; if(finale>7.5) { finale=-1.; warm=place>=0?.2:0.; } }
    else if(place<0) warm=std::max(0.,warm-dt*.12);
}

bool Toneel::Step(Game& g,const Control& c,double dt)
{
    if(place<0) return false;
    if(g.active!=Foot || g.riding>=0 || g.swim) { place=-1; return false; }
    const Stage& s=Places[place];
    Pose& me=g.fleet[Foot];
    at+=dt; idle+=dt; lastTold+=dt;
    if(use && at>.4) {
        // One more bow, and down again to the others.
        Stop(g);
        const int was=int(&s-Places);
        g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+x*.35; g.hoistTo.y=LinerY+Places[was].foot; g.hoistTo.z=Places[was].ground; g.hoistTo.yaw=Tau*.25; g.hoist=g.hoistTime=.9; g.hoistArc=.7;
        ++bows;
        return true;
    }
    const double go=Clamp(c.go-c.brake+c.up,-1.,1.),side=Clamp(c.steer,-1.,1.);        // we look north at him: right is east
    // ---- The keys. A new one is remembered until the old movement is nearly over, so that none is lost.
    if(jump) { next=Magic; wants=0.; }
    if(go>.5 && !up) { next=Leap; wants=0.; }
    if(go<-.5 && !down) { next=Bow; wants=0.; }
    up=go>.5; down=go<-.5; use=jump=false;
    wants+=dt; if(wants>.7) next=None;
    if(act!=None) { t+=dt; if(t>=time) { if(act==Leap || act==Step1) ++landings; act=None; } }
    const bool free=act==None || (act==Step1 && t>.10) || (act>Leap && t>time*.72);
    if(next!=None && free) { Do(next,side); next=None; }
    else if(act==None && std::fabs(side)>.3) Do(Step1,side>0.?1.:-1.);
    else if(act==None && go>.5 && idle>.10) Do(Leap,side);                              // held down: again and again
    // ---- The movement.
    const double k=act==None?0.:Clamp(t/time,0.,1.);
    double pace=0.,wantHop=0.,wantLean=0.;
    if(act==Step1) { pace=going*StepLong/StepTime*(.55+.9*std::sin(k*Tau*.5)*.785); wantHop=.13*std::sin(k*Tau*.5); }
    if(act==Leap) { const double tall[]={.62,.95,.62}; pace=going*1.9; wantHop=tall[kind]*4.*k*(1.-k); spin=(kind==1?1.:2.)*Tau*Smooth(k*1.08)*(going<0.?-1.:1.); if(k>=.93) spin=0.; }
    else spin=0.;
    if(act==Bow) wantLean=Smooth(k*3.2)*Smooth((1.-k)*3.4);
    x+=pace*dt;
    if(std::fabs(x)>s.half) { x=x>0.?s.half:-s.half; }
    hop=wantHop; lean+=(wantLean-lean)*(1.-std::exp(-dt*14.));
    // ---- The hall: warm enough, then the grand finale.
    if(finale<0.) { if(warm>=1.) { finale=0.; ++finales; } else warm=std::max(0.,warm-dt*(idle>6.?.02:.004)); }
    me.x+=(LinerX+x-me.x)*(1.-std::exp(-dt*26.)); me.y+=(LinerY+s.y-me.y)*(1.-std::exp(-dt*12.)); me.z=s.z+hop;
    const double looks=Tau*.25-(act==Step1?going*1.05:0.);
    if(act==Leap) me.yaw=Turned(looks+spin); else me.yaw=Turned(me.yaw+Turned(looks-me.yaw)*(1.-std::exp(-dt*18.)));
    me.speed=me.vz=me.pitch=me.bank=0.; g.airborne=false; g.airTime=0.; g.motion.gait=0.; g.motion.squat=0.; g.motion.landing=0.;
    g.motion.lean+=(0.-g.motion.lean)*(1.-std::exp(-dt*7.));
    g.framing.hold=true; g.framing.x=LinerX+x*.45; g.framing.y=LinerY+s.y; g.framing.z=s.z+(place?1.7:1.55); g.framing.yaw=-Tau*.25; g.framing.tilt=place?.13:.12; g.framing.away=place?8.4:8.;       // over the heads of the people
    return true;
}
}
