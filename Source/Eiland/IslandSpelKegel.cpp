// Bowling on the meadow: the giant lane, where one of them sits in the ball, and two small ones. See IslandSpelWeide.h.
// Who throws decides about the throw, at once on his own screen. Who sits in the ball steers it. Just before the first pin the ball is told
// in numbers, and from there every screen reckons the same fall by itself, on the shared clock: ten pins never have to go over the line.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace kegels
{
uint32_t Dice(uint32_t n) { n=(n^61u)^(n>>16); n*=9u; n^=n>>4; n*=0x27d4eb2du; return n^(n>>15); }
double Part(uint32_t n) { return double(Dice(n)&65535u)/65536.; }
void Size(pins::Alley& a,bool big)
{
    if(big) { a.high=3.; a.run=34.; a.half=4.2; a.ballR=1.1; a.ballM=3.4; } else { a.high=.38; a.run=11.; a.half=.53; a.ballR=.108; a.ballM=4.2; }
}
uint32_t Bits(float f) { uint32_t u; std::memcpy(&u,&f,4); return u; }
float Real(uint32_t u) { float f; std::memcpy(&f,&u,4); return std::isfinite(f)?std::clamp(f,-90.f,90.f):0.f; }
}
using namespace kegels;
using pins::Alley;

double Weide::Shoots(const Lane& l,double pull) { const bool big=l.sim.high>1.; return big?9.5+7.5*pull:5.+4.2*pull; }
double Weide::Lasts(const Lane& l,bool big,Lane::Phase p) { return p==Lane::Shows?(l.Clean()?big?4.2:3.2:big?2.8:1.7):p==Lane::Back?big?3.6:1.8:1.e9; }

// Now and then the front one hops aside when the ball comes. It laughs, and a moment later it falls over by itself.
int Weide::Dodger(const Lane& l,bool big,int& side)
{
    if(!big) return -1;
    int stand=0,first=-1; for(int i=0;i<Alley::Count;i++) if(l.up>>i&1u) { if(first<0) first=i; stand++; }
    const uint32_t d=Dice(uint32_t(l.turn)*7u+3u); side=d&16u?1:-1;
    return first>=0 && (stand==1?d%3u==0u:d%4u==1u && first==0)?first:-1;
}
double Weide::Dodges(const Lane& l) const
{
    if(l.phase!=Lane::Rolls) return l.phase==Lane::Falls || l.phase==Lane::Shows?1.:0.;
    return std::clamp((l.sim.ball.at.x-(l.sim.run-17.))/7.5,0.,1.);
}

void Weide::Ball(const Lane& l,double& x,double& y,double& z) const
{
    const auto& at=l.sim.ball.at; const double k=std::clamp((now-l.slipped)/.35,0.,1.),rest=(1.-k)*(1.-k)*(1.+2.*k); x=at.x+l.slipX*rest; y=at.y+l.slipY*rest; z=at.z+l.slipZ*rest;
}

void Weide::Throw(int lane,double y,double way,double speed)
{
    Lane& l=lanes[size_t(lane)]; const bool big=!lane;
    l.y=y; l.way=way; l.speed=speed; l.sim.Rack(l.up); l.sim.Throw(y,way,speed,0.); if(big) { l.sim.ball.at.x=-l.pull*4.2; }
    l.drawn=l.pull; l.phase=Lane::Rolls; l.since=l.thrown=now; l.throws++; l.waits=0.; l.idle=0.; l.down=0u; l.behind=0.; l.slipped=-99.;
}

// The ball is at the line before the pins: from here on it is the same everywhere.
void Weide::Meets(Lane& l,bool big)
{
    const auto& b=l.sim.ball; l.hit={float(b.at.y),float(b.v.x),float(b.v.y),float(b.w.x),float(b.w.y),float(b.w.z)}; l.since=now; Falls(l,big);
}
void Weide::Falls(Lane& l,bool big)
{
    l.phase=Lane::Falls; l.down=0u; l.sim.Rack(l.up); int side=0;
    if(const int d=Dodger(l,big,side); d>=0) l.sim.pin[size_t(d)].at.y+=side*1.12*l.sim.high;
    l.sim.Hits(std::clamp(double(l.hit[0]),-l.sim.half,l.sim.half),std::max(1.,double(l.hit[1])),l.hit[2],l.hit[3],l.hit[4],l.hit[5]);
}

void Weide::Kegel(Control& c,double dt)
{
    for(int i=0;i<3;i++) {
        Lane& l=lanes[size_t(i)]; const bool big=!i; const Toy t=big?Reus:Baan; if(l.sim.high!=(big?3.:.38)) { Size(l.sim,big); l.sim.Rack(l.up); }
        const int thrower=big?Who(Reus,1):Who(Baan,i-1),rider=big?Who(Reus,0):thrower; const bool here=thrower!=Nobody || rider!=Nobody;
        if(!here && l.phase==Lane::Ready) { l.waits+=dt; l.idle=0.; l.pull=0.; if(l.waits>20. && l.up!=1023u) { l.up=1023u; l.second=false; l.sim.Rack(); } continue; }
        const bool boss=big?Mine(Reus):thrower==Self;
        switch(l.phase) {
        case Lane::Ready: {
            l.idle+=dt; l.waits=0.; l.mine=false; const double was=l.pull; bool holds=false,his=false;
            if(thrower==Self || (rider==Self && thrower==Town)) {
                // He pulls the sling as long as he holds the key. In the ball without a friend it is the same key: the child of the town pulls when he says so.
                holds=c.up>.5; his=true; if(rider==Self && thrower==Town && l.idle>7.) holds=holds || std::fmod(l.idle-7.,5.)<1.35;
                if(!big && std::abs(c.steer)>.1) l.y=std::clamp(l.y+c.steer*.55*dt,-.36,.36);
                if(thrower==Self) { me.a=l.pull; me.b=std::clamp(aimX,big?-.10:-.075,big?.10:.075); me.c=l.y; me.holds=holds; }
            } else if(const Kid* k=Of(thrower)) { l.pull+=std::clamp((std::clamp(k->a,0.,1.)-l.pull)*(1.-std::exp(-dt*18.)),-2.6*dt,5.*dt); l.y=big?0.:k->c; }
            else if(thrower==Town && boss) { holds=std::fmod(l.idle,6.)>1.4 && std::fmod(l.idle,6.)<2.9; his=true; }
            if(his) {
                if(holds) l.pull=std::min(1.,l.pull+dt/1.25);
                else if(was>.1) {
                    const double way=thrower==Self?me.b:(Part(uint32_t(l.turn)+77u)-.5)*.05; Throw(i,big?0.:l.y,way,Shoots(l,was)); l.pull=0.; me.a=0.; me.holds=false; urgent[Reus]=true; if(me.on==t) me.joy=1.; l.mine=!Of(rider) || rider==Self;
                } else l.pull=0.;
            }
            break; }
        case Lane::Rolls: {
            // Whoever sits in it leans over; on a small lane he does it with his whole body, and that helps as well.
            if(rider==Self) { me.a=c.steer; l.lean=c.steer; } else if(const Kid* k=Of(rider)) l.lean=k->a; else l.lean=std::clamp(-l.sim.ball.at.y*(big?.35:3.)+.5*std::sin(now*2.3+l.turn),-.7,.7);
            if(rider==Self || (rider==Town && boss)) l.mine=true;
            l.sim.curve=l.lean*(big?1.:.62); if(l.pull>0.) l.pull=std::max(0.,l.pull-dt*3.);
            const double hurry=std::clamp(l.behind,-dt*.14,dt*.14); l.behind-=hurry; l.sim.Step(dt+hurry);
            if(l.sim.Meets()) {
                if(l.mine) { Meets(l,big); urgent[Reus]=true; }
                else { l.waits+=dt; auto& b=l.sim.ball; b.at.x=l.sim.Line(); if(l.waits>.9) { l.mine=true; Meets(l,big); } }       // he who steers it has not said it yet, or has gone
            }
            break; }
        case Lane::Falls: {
            const long due=long(std::max(0.,now-l.since)/Alley::Tick); const bool rests=l.sim.Beat(due,std::max(6,int(dt/Alley::Tick*3.)));
            if(rests || l.sim.ticks>=2400) {
                l.down=l.sim.Down(); int side=0; if(const int d=Dodger(l,big,side); d>=0) l.down|=1u<<d;
                l.phase=Lane::Shows; l.since+=l.sim.ticks*Alley::Tick; if(l.Clean()) { l.strikes++; wins++; if(me.on==t) me.joy=1.8; } urgent[Reus]=true;
            }
            break; }
        case Lane::Shows:
            if(now-l.since>Lasts(l,big,Lane::Shows)) {
                // What still stands gets a second ball. After that, or when nothing stands any more, they all jump up again.
                l.phase=Lane::Back; l.since+=Lasts(l,big,Lane::Shows);
                if(!l.second && !l.Clean()) { l.up&=~l.down; l.second=true; } else { l.up=1023u; l.second=false; }
            }
            break;
        case Lane::Back:
            if(now-l.since>Lasts(l,big,Lane::Back)) { l.phase=Lane::Ready; l.since+=Lasts(l,big,Lane::Back); l.turn++; l.idle=0.; l.pull=0.; l.y=0.; l.mine=false; l.sim.Rack(l.up); if(big) { turns[Reus]++; swaps++; if(me.on==Reus) { aimX=aimY=0.; me.a=me.b=0.; } } }
            break;
        }
    }
}

// ---------------------------------------------------------------- what is said about a lane
void Weide::TellsLane(Bag& b,int lane) const
{
    const Lane& l=lanes[size_t(lane)];
    b.Byte(uint32_t(lane)).Byte(uint32_t(l.phase)|uint32_t(l.second)<<3).Two(uint32_t(l.turn)).Two(l.up).Two(l.down).Four(uint32_t(int64_t(std::llround(l.since*1000.)))).Fix(l.y,.001,2).Fix(l.way,.0001,2).Fix(l.speed,.001,2);
    for(float f:l.hit) b.Four(Bits(f));
}
bool Weide::HearsLane(Unbag& b)
{
    const uint32_t lane=b.Byte(),f=b.Byte(); const int turn=int(b.Two()); const unsigned up=b.Two()&1023u,down=b.Two()&1023u; const int32_t ago=int32_t(b.Four()-uint32_t(int64_t(std::llround(now*1000.))));
    const double y=b.Fix(.001,2),way=b.Fix(.0001,2),speed=b.Fix(.001,2); std::array<float,6> hit{}; for(float& h:hit) h=kegels::Real(b.Four());
    const int phase=int(f&7u); if(!b.End() || lane>2u || phase>Lane::Back) return false;
    Lane& l=lanes[lane]; const bool big=!lane; const int turned=int(int16_t(uint16_t(turn-l.turn))),ahead=turned*8+phase-int(l.phase);
    if(l.sim.high!=(big?3.:.38)) Size(l.sim,big);
    if(ahead<=0) { if(!ahead && phase==Lane::Shows && !l.mine) l.down=down; return false; }
    // Something that moves on by itself here is only a moment behind: no need to hurry it.
    if(!turned && ahead==1 && (phase==Lane::Shows || phase==Lane::Back) && l.phase>=Lane::Falls && !l.mine) { if(phase==Lane::Shows && now+ago*.001<now-.6) {} else return false; }
    const double since=now+std::clamp(ago*.001,-60.,.2); l.turn+=turned; l.second=f>>3&1u; l.y=std::clamp(y,-4.,4.); l.way=way; l.speed=std::clamp(speed,3.,20.); l.up=up?up:1023u; l.down=down&l.up; l.hit=hit; l.mine=false; l.idle=0.; l.waits=0.; l.behind=0.;
    double wasX=0.,wasY=0.,wasZ=0.; Ball(l,wasX,wasY,wasZ); const bool rolled=!turned && l.phase>=Lane::Rolls && l.phase<Lane::Back;
    switch(phase) {
    case Lane::Rolls: { const double from=l.drawn=l.pull; l.sim.Rack(l.up); l.sim.Throw(l.y,l.way,l.speed,0.); if(big) l.sim.ball.at.x=-from*4.2; l.phase=Lane::Rolls; l.since=l.thrown=now; l.behind=std::clamp(now-since,0.,.4); l.throws++; break; }
    case Lane::Falls: if(l.phase!=Lane::Rolls) { l.throws++; l.thrown=since-3.; } l.since=since; Falls(l,big); l.sim.Beat(long(std::max(0.,now-since)/Alley::Tick),160); break;
    case Lane::Shows: l.phase=Lane::Shows; l.since=since; l.sim.Rack(l.up&~l.down); l.sim.ball.at={l.sim.End()-l.sim.ballR,0.,l.sim.ballR}; if(l.Clean()) l.strikes++; break;
    default: l.phase=Lane::Phase(phase); l.since=since; l.sim.Rack(l.up); l.pull=0.; if(phase==Lane::Back) l.sim.ball.at={l.sim.End()-l.sim.ballR,0.,l.sim.ballR}; break;
    }
    if(rolled && phase>Lane::Rolls) { const auto& at=l.sim.ball.at; l.slipX=wasX-at.x; l.slipY=wasY-at.y; l.slipZ=wasZ-at.z; l.slipped=std::abs(l.slipX)<9.?now:-99.; }
    return true;
}
}
