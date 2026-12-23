#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// The gold of Goudstad. Beside the track stands a bin on timber legs with a chute over the rails (Tools/rail/goud.py); when the goods train
// stops there its sand wagon stands exactly under it. Whoever turns the red wheel on the platform lets the gold run; if nobody does, a miner does it.
// At the harbour it is tipped out again, so that the next round there is room for more. The wagon he filled is the one he sees go by later.
namespace island
{
namespace railgoud                                   // a name of its own: the game puts several files into one parcel for the compiler
{
int Town() { static const int k=[] { for(int i=0;i<StationCount;i++) if(!std::strcmp(Stations()[size_t(i)].id,"goudstad")) return i; return 0; }(); return k; }
int Harbour() { static const int k=[] { for(int i=0;i<StationCount;i++) if(!std::strcmp(Stations()[size_t(i)].id,"containerhaven")) return i; return 0; }(); return k; }
}

bool Railway::Works(int station) { return Stations()[size_t(station)].yard || station==railgoud::Town(); }

// The goods train stops with its nose at the mark: there its fifth wagon has its middle.
double Railway::BinAt() { Train t; t.look=Train::Freight; t.s=StopMark(railgoud::Town()); return t.Middle(GoldCar); }

Pose Railway::WheelAt()
{
    const double s=BinAt()-2.2; const RailPoint r=RailAt(s); const int side=Stations()[size_t(railgoud::Town())].side; const double out=side*2.75;
    Pose p; p.x=r.x-std::sin(r.yaw)*out; p.y=r.y+std::cos(r.yaw)*out; p.z=r.z+Rail::Floor; p.yaw=r.yaw+(side>0?0.:3.141592653589793);
    return p;
}

bool Railway::AtWheel(const Game& g) const
{
    if(aboard>=0 || g.active!=Foot || g.airborne || g.Swimming()) return false;
    const Pose &p=g.fleet[Foot],at=WheelAt();
    return std::hypot(p.x-at.x,p.y-at.y)<1.8 && std::abs(p.z-at.z)<1.2;
}

int Railway::Under() const
{
    const double at=BinAt(),L=RailLength();
    for(int i=0;i<TrainCount;i++) {
        const Train& t=trains[size_t(i)];
        if(t.look!=Train::Freight || t.speed>.05) continue;
        const double d=RailAhead(at,std::fmod(t.Middle(GoldCar)+L,L));
        if(std::min(d,L-d)<6.) return i;                          // the wagon is thirteen metres long: anywhere in it will do
    }
    return -1;
}

void Railway::Crank(Game& g)
{
    if(!AtWheel(g)) return;
    Does(Deed::Gold,0);
    if(const int u=Under();u>=0) trains[size_t(u)].dwell=std::max(trains[size_t(u)].dwell,7.);
    events|=Pulled; g.sound=Cue::Switch;
    if(g.words.on) g.words.Tell(Topic::Spoor,Bag().Byte(uint32_t(Deed::Gold)).Byte(0).Byte(0).bytes);
}

bool Railway::Busy(int train) const
{
    const Train& t=trains[size_t(train)]; const double has=gold[size_t(train)];
    return t.look==Train::Freight && t.stop>=0 && t.dwell<24.5 && ((t.stop==railgoud::Town() && has<.9) || (t.stop==railgoud::Harbour() && has>.02));
}

void Railway::Gold(double dt)
{
    pour=std::max(0.,pour-dt);
    const int u=Under();
    for(int i=0;i<TrainCount;i++) {
        const Train& t=trains[size_t(i)]; double& has=gold[size_t(i)];
        if(t.look!=Train::Freight) continue;
        if(i==u) {
            if(pour>0.) has=std::min(1.,has+dt/6.);
            else if(!Theirs(i) && has<.9 && (t.driven?t.stood>1.2:t.stop>=0 && t.stood>6. && t.dwell>3.)) Does(Deed::Gold,0);          // nobody turned the wheel: the miner does
        }
        if(t.stop==railgoud::Harbour() && t.stood>3.) has=std::max(0.,has-dt/10.);
    }
}
}
