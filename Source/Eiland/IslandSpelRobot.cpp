// The child of tin (IslandSpelRobot.h).
#include "IslandSpelRobot.h"
#include "IslandRace.h"
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
bool SpelRobot::Brings(Game& g,int what,int side)
{
    Pose p=g.fleet[Foot];
    if(what>10 && what-10<int(Park::Rides)) p=g.fair.Gate(Park::Ride(what-10));
    else if(what>0 && what<int(Weide::Toys)) { const auto f=Weide::Spot(Weide::Toy(what),side); p.x=f.x; p.y=f.y; p.z=Weide::Ground; p.yaw=f.yaw; }
    else return false;
    p.speed=p.vz=0.; g.fleet[Foot]=p; g.airborne=false; return true;
}

void SpelRobot::Step(Game& g,Control& c,double now,double dt)
{
    Weide& m=g.spel.Play().weide; const bool fair=wants>10; const bool on=fair?g.fair.on!=Park::None:m.me.on!=Weide::None;
    if(!on) {      // to the gate, and in
        if(off>0. && now>=off && !g.fair.Busy() && !g.spel.busy) { off=0.; c.use=true; return; }      // and there he presses E
        if(now<from || now<tries || g.fair.Busy() || g.spel.busy) return;
        if(Brings(g,wants,side)) { tries=now+.5; off=now+.12; }
        return;
    }
    if(off>0.) off=0.;
    if(fair) {
        if(g.fair.on==Park::Bumpers) {      // straight at his friend, or at whoever is near
            const int mine=g.fair.seat; int his=-1; for(int i=0;i<Park::BumperCount;i++) if(i!=mine && g.fair.Owner(i)>=0 && g.fair.Owner(i)<Park::Mates) his=i;
            const Bumper& a=g.fair.cars[size_t(mine)]; const Bumper& b=g.fair.cars[size_t(his>=0?his:(mine+1)%Park::BumperCount)]; const double way=std::remainder(std::atan2(b.y-a.y,b.x-a.x)-a.yaw,6.283185307);
            c.go=std::abs(way)<1.2?1.:std::abs(way)<2.2?.45:0.; c.brake=c.go>0.?0.:1.; c.steer=std::clamp(way*1.6,-1.,1.);
            if(std::fmod(now,5.)>3.5) { c.go=0.; c.brake=1.; c.steer=side?.7:-.7; }      // and back for a new run: otherwise the two stand and push
        } else c.up=std::fmod(now+double(side)*.7,5.)<2.6?1.:0.;                         // hands up, now and then
        return;
    }
    const int place=m.Place(m.me); if(turn!=m.turns[m.me.on]) { turn=m.turns[m.me.on]; hold=0.; hop=-1; next=now+.6; }
    switch(m.me.on) {
    case Weide::Reus: case Weide::Baan: {
        const Weide::Lane& l=m.lanes[size_t(Weide::LaneOf(m.me.on,place))];
        if((m.me.on==Weide::Baan || place) && l.phase==Weide::Lane::Ready) { if(hold<=0.) { hold=now+1.1+.8*Part(); aim=(Part()-.5)*(.03+.12*(1.-skill)); } m.aimX=aim; c.up=now<hold?1.:0.; }
        else { hold=0.; if(now>next) { next=now+.5+Part(); lean=(Part()-.5)*1.4; } if(l.phase==Weide::Lane::Rolls) c.steer=std::clamp(-l.sim.ball.at.y*.8+lean,-1.,1.); }
        break; }
    case Weide::Wip: {
        const auto& b=m.board; if(!b.going || b.flyer!=place) break;
        if(hop!=b.n) { hop=b.n; hold=.04+.12*Part()+(1.-skill)*.2*Part(); lean=Part()<.5?-1.:1.; }
        if(hold>0. && m.now>b.t0+Weide::Airtime(b.v)-hold) { c.jump=true; hold=-9.; }
        if(m.now>b.t0+.12 && m.now<b.t0+.3) c.steer=lean;
        break; }
    case Weide::Plons:
        if(place) { double y=0.,z=0.; m.Disc(m.now+.6,y,z); const double wide=Weide::PlonsFar+2.6; m.aimX=std::atan2(y+aim-.5,wide)-std::atan2(-.05,wide); m.aimY=std::atan2(z-2.2,wide)-std::atan2(-.45,wide); if(now>next) { next=now+1.7; aim=(Part()-.5)*(.5+2.*(1.-skill)); c.jump=true; } }
        else { m.aimX=.05*std::sin(now); m.aimY=.02*std::sin(now*1.7); c.up=std::fmod(now,5.)<1.8?1.:0.; }
        break;
    case Weide::Trek: if(now>next) { next=now+(.16+.08*Part())/(.5+.5*skill); c.jump=true; } break;
    case Weide::Koe: if(now>next) { next=now+(.21+.09*Part())/(.5+.5*skill); c.jump=true; } if(Part()<dt*.25) c.up=1.; break;
    case Weide::Zwaai: {
        // Pushes when it is there, and lets go some time after it went over the top.
        if(place) { const double r=m.Ripe(); if(r!=0. || (hold<0. && now>-hold)) hold=0.; else if(hold==0.) hold=now+(.02+.1*Part())/(.4+.6*skill); if(hold>0. && now>hold) { c.jump=true; hold=-now-1.8; } }      // and once more, when his friend was not on it yet
        else if(m.swing.away) hold=0.; else if(hold==0. && m.swing.loops>m.swing.sat) hold=now+.5+3.*Part(); else if(hold>0. && now>hold) { c.jump=true; hold=now+2.; }
        break; }
    default: break;
    }
    (void)dt;
}

void SpelRobot::Drives(Game& g,const Contest& race,Control& c,double now)
{
    const Loop& line=race.Line(); const Pose& p=g.Player(); const Karts& k=g.spel.Play().kart;
    if(now>next) { next=now+1.5+2.*Part(); lean=(int(Part()*2.999)-1)*4.1; }
    const auto at=line.At(race.along+13.+std::abs(p.speed)*.45); const double x=at.x-lean*std::sin(at.yaw), y=at.y+lean*std::cos(at.yaw);
    c.steer=std::clamp(Wrap(std::atan2(y-p.y,x-p.x)-p.yaw)*2.4,-1.,1.); c.go=skill;
    if(k.me.holds!=Karts::None && k.now-k.me.got>1.2) c.jump=true;
}
}
