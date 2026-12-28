#pragma once
// What every boat and aircraft can do, measured through the controls only, so that the same sums run on the
// old simulation (the numbers of it stand in Water.cpp and Wings.cpp) and on the new one.
#include "IslandSim.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace measure
{
using namespace island;
constexpr double Dt=1./60.;
inline bool MineActive(const Game& g) { return g.active==Garage; }
// Open deep water with two kilometres free ahead, and a long strip for wheels and rotors.
inline Pose Open() { return {5500.,-3600.,Afloat,3.1416}; }
inline Game Seated(const char* id,const Pose& at,double wind=-1.)
{
    Game g;
    if(wind>=0.) { g.weather.Set(wind>.6?Climate::Storm:Climate::Sunny,12.); g.weather.hold=1.e9; }
    g.Summon(FindModel(id));
    g.fleet[Garage]=at;
    g.SetActiveForTest(Garage);
    return g;
}
struct Sailing { double top,quick,boost,back,coastTime,coast,brakeTime,brake,turnStill,turnFast,circle,lean; };
inline Sailing Boat(const char* id)
{
    Sailing r{};
    Control gas,none,back,bend; gas.go=1.; back.brake=1.; bend.go=1.; bend.steer=1.;
    {
        Game g=Seated(id,Open());
        for(int i=0;i<60*25;i++) g.Step(gas,Dt);
        for(int i=0;i<60*5;i++) { g.Step(gas,Dt); r.top+=g.Player().speed/300.; }
        Game h=g; const Pose from=h.Player();
        while(h.Player().speed>1. && r.coastTime<60.) { h.Step(none,Dt); r.coastTime+=Dt; }
        r.coast=Distance(from,h.Player());
        h=g; const Pose was=h.Player();
        while(h.Player().speed>.5 && r.brakeTime<60.) { h.Step(back,Dt); r.brakeTime+=Dt; }
        r.brake=Distance(was,h.Player());
        for(int i=0;i<60*8;i++) h.Step(back,Dt);
        r.back=h.Player().speed;
        h=g; h.fleet[Garage].y-=300.;
        for(int i=0;i<60*3;i++) h.Step(bend,Dt);
        double yaw=h.Player().yaw,turn=0.,way=0.,lean=0.;
        for(int i=0;i<60*4;i++) { const Pose p=h.Player(); h.Step(bend,Dt); turn+=Wrap(h.Player().yaw-yaw); yaw=h.Player().yaw; way+=Distance(p,h.Player()); lean+=h.Player().bank/240.; }
        r.turnFast=turn/4.; r.circle=way/std::max(.01,std::abs(turn)); r.lean=lean;
        Control fast=gas; fast.boost=true;
        for(int i=0;i<60*14;i++) g.Step(fast,Dt);
        for(int i=0;i<60*4;i++) { g.Step(fast,Dt); r.boost+=g.Player().speed/240.; }
    }
    {
        Game g=Seated(id,Open());
        while(g.Player().speed<.9*r.top && r.quick<60.) { g.Step(gas,Dt); r.quick+=Dt; }
        Game h=Seated(id,Open());
        Control spin; spin.steer=1.;
        double yaw=h.Player().yaw,turn=0.;
        for(int i=0;i<60*4;i++) { h.Step(spin,Dt); turn+=Wrap(h.Player().yaw-yaw); yaw=h.Player().yaw; }
        r.turnStill=turn/4.;
    }
    return r;
}
struct Flying { double run,runTime,top,quick,cruise,boost,up50,climb,dive,turn,landTime,land,trip; };
inline Flying Plane(const char* id)
{
    Flying r{};
    Control gas,none,up,down,bend,use,fast; gas.go=1.; up.go=up.up=1.; down.go=1.; down.up=-1.; bend.go=bend.steer=1.; use.use=true; fast.go=1.; fast.boost=true;
    const Pose strip{5500.,-3600.,Ground,0.};      // high in the air over the sea, or from the runway
    {
        Game g=Seated(id,{at::VX(-140.),at::VY(0.),Ground,0.});
        const Pose from=g.Player();
        while(!g.airborne && r.runTime<30.) { g.Step(gas,Dt); r.runTime+=Dt; }
        r.run=Distance(from,g.Player());
        r.quick=r.runTime; r.up50=r.runTime;
        Game h=g;
        while(h.Player().speed<.9*h.Ride().drive.top && r.quick<60.) { h.Step(gas,Dt); r.quick+=Dt; }
        while(g.Player().z<Ground+50. && r.up50<60.) { g.Step(up,Dt); r.up50+=Dt; }
    }
    const auto aloft=[&](double z) { Pose p=strip; p.z=z; p.speed=FindModel(id)>=0?ModelAt(FindModel(id)).drive.top*.8:40.; Game g=Seated(id,p); g.airborne=true; return g; };
    {
        Game g=aloft(300.);
        for(int i=0;i<60*18;i++) g.Step(gas,Dt);
        r.top=g.Player().speed;
        Game h=g;
        for(int i=0;i<60*18;i++) h.Step(none,Dt);
        r.cruise=h.Player().speed;
        h=g; double yaw=h.Player().yaw,turn=0.;
        for(int i=0;i<60*2;i++) h.Step(bend,Dt);
        yaw=h.Player().yaw;
        for(int i=0;i<60*6;i++) { h.Step(bend,Dt); turn+=Wrap(h.Player().yaw-yaw); yaw=h.Player().yaw; }
        r.turn=turn/6.;
        h=g;
        for(int i=0;i<60*12;i++) h.Step(fast,Dt);
        r.boost=h.Player().speed;
        h=g; for(int i=0;i<60*4;i++) h.Step(up,Dt);
        const double z=h.Player().z; for(int i=0;i<60*8;i++) h.Step(up,Dt);
        r.climb=(h.Player().z-z)/8.;
        h=aloft(600.); for(int i=0;i<60*4;i++) h.Step(down,Dt);
        const double w=h.Player().z; for(int i=0;i<60*8;i++) h.Step(down,Dt);
        r.dive=(h.Player().z-w)/8.;
    }
    {
        // The way to somewhere else: off from the strip, 3 km away over the land and the landing by itself.
        Game g=Seated(id,{at::VX(-140.),at::VY(0.),Ground,0.});
        double t=0.;
        while(Distance(g.Player(),{at::VX(-140.),at::VY(0.)})<2000. && t<120.) { g.Step(gas,Dt); t+=Dt; }
        r.trip=t;
        Game h=Seated(id,{at::VX(-380.),at::VY(0.),Ground+64.,0.}); h.fleet[Garage].speed=h.Ride().drive.top*.56; h.airborne=true;
        h.Step(none,Dt);
        const Pose from=h.Player();
        Control land; land.brake=1.;
        while(h.airborne && r.landTime<60.) { h.Step(land,Dt); r.landTime+=Dt; }
        while(h.Player().speed>.5 && r.landTime<60.) { h.Step(land,Dt); r.landTime+=Dt; }
        r.land=Distance(from,h.Player());
    }
    return r;
}
struct Hovering { double top,quick,boost,stopTime,stop,climb,sink,turn,lean,trip; };
inline Hovering Heli(const char* id)
{
    Hovering r{};
    Control gas,none,up,down,spin,fast; gas.go=1.; up.up=1.; down.up=-1.; spin.steer=1.; fast.go=1.; fast.boost=true;
    const auto aloft=[&](double z) { Game g=Seated(id,{5500.,-3600.,z,0.}); if(g.Shifter()) g.form[Garage]=Kind::Heli; g.SetActiveForTest(Garage); if(g.Shifter()) { g.form[Garage]=Kind::Heli; } g.airborne=true; g.hold=z; return g; };
    Game g=aloft(200.);
    const double want=g.Ride().drive.top*(g.Shifter()?1.2:1.);
    while(g.Player().speed<.9*want && r.quick<60.) { g.Step(gas,Dt); r.quick+=Dt; }
    for(int i=0;i<60*16;i++) g.Step(gas,Dt);
    r.top=g.Player().speed; r.lean=g.Player().pitch;
    Game h=g; const Pose from=h.Player();
    while(std::abs(h.Player().speed)>1. && r.stopTime<60.) { h.Step(none,Dt); r.stopTime+=Dt; }
    r.stop=Distance(from,h.Player());
    h=g; for(int i=0;i<60*12;i++) h.Step(fast,Dt);
    r.boost=h.Player().speed;
    h=aloft(100.); for(int i=0;i<60*2;i++) h.Step(up,Dt);
    double z=h.Player().z; for(int i=0;i<60*6;i++) h.Step(up,Dt); r.climb=(h.Player().z-z)/6.;
    h=aloft(300.); for(int i=0;i<60*2;i++) h.Step(down,Dt);
    z=h.Player().z; for(int i=0;i<60*6;i++) h.Step(down,Dt); r.sink=(h.Player().z-z)/6.;
    h=aloft(200.); double yaw=h.Player().yaw,turn=0.;
    for(int i=0;i<60*4;i++) { h.Step(spin,Dt); turn+=Wrap(h.Player().yaw-yaw); yaw=h.Player().yaw; } r.turn=turn/4.;
    h=aloft(200.); const Pose start=h.Player();
    while(Distance(start,h.Player())<1000. && r.trip<200.) { h.Step(gas,Dt); r.trip+=Dt; }
    return r;
}
inline const char* const Boats[]={"Boat","Tecnomar","Waverunner","SeaRay","Yacht","Ferry","Sail"};
inline const char* const Planes[]={"Plane","Cessna172","Liner","Gulfstream","Boeing747","Canadair","Watervliegtuig"};
inline const char* const Helis[]={"Chopper","Ecureuil","AW139","Vliegauto","Balloon"};
}
