#pragma once
// What hangs and falls in the air round him: petals, larch needles, leaves, seeds, clumps of snow out of a branch, fireflies. At most `Most` pieces together, within
// `Far` metres of the camera. North and south both fill in rows (IslandDriftNoord.inl, IslandDriftZuid.inl). No engine types; metres and seconds. Who draws it: IslandNoord.cpp.
#include <cstdint>
#include <functional>
#include <span>
#include <vector>
#include "IslandSim.h"
#include "IslandShape.h"
namespace island::drift
{
constexpr int Most=220; constexpr double Far=28.;
enum class Go : uint8_t { Fall, Hover, Blow };            // comes down swinging; stays about (fireflies, midges); goes with the wind over the ground (snow, sand)
enum class When : uint8_t { Always, Dry, Cold, Gust };    // Dry: no rain; Cold: where snow lies; Gust: only in a gust
struct Sort
{
    shape::Biome biome; const char* model;                // SM_<model>, one part
    double many=0.;                                       // pieces round him where it is thickest
    double fall=.5, sway=.5;                              // metres a second down (Blow: how fast it goes, as a part of the wind); how far it swings
    double from=0., to=24.;                               // hours of the day; from > to goes past midnight
    When when=When::Always; Go go=Go::Fall;
    double low=2., high=9.;                               // born so high above the ground
    double size=1.; bool glow=false;
    double shade=0.;                                      // +1 only under trees, -1 only in the open
    bool sticks=false;                                    // stays lying on his car for a while
};
std::span<const Sort> Sorts();
// The same wave of wind as in the material of all that grows (ROLL in Tools/Land.py): 0..1, how hard it blows at this spot at this moment.
double Gust(double x,double y,double t);
constexpr double WindX=.911,WindY=.412;                   // where it goes to

struct Bit
{
    double x=0,y=0,z=0,vx=0,vy=0,vz=0,age=0,life=1,phase=0,yaw=0,pitch=0,roll=0; float size=1.f; uint8_t sort=0,state=0; uint32_t id=0; double floor=0,ask=0;     // floor: the ground under it, asked again now and then; state 0 in the air, 1 lies on the ground, 2 lies on his car
    double a=0,b=0,c=0;                                   // on the car: ahead, aside, up
    double Shown() const;                                 // how big it is now: it comes and goes softly
};
struct Look
{
    double x=0,y=0,z=0,fx=1,fy=0;                         // the camera and where it looks
    double hx=0,hy=0,hz=0,yaw=0,speed=0; bool foot=true; double half=2.,wide=.9,high=1.3;     // he, or his ride and its size
    double hour=12,rain=0,snow=0,wind=.3,shade=0,still=0,time=0;                              // still: how many seconds he has not moved
};
class Air
{
public:
    std::vector<Bit> bits;
    void Step(double dt,const Look& v,const std::function<double(double,double)>& ground);
    // Something was hit or touched: `n` pieces come out of the crown above this spot. what: the row, or -1 for whatever belongs to the biome there.
    void Shake(double x,double y,double z,double high,int n,int what=-1);
    // Thrown up from the ground: the leaves behind a fast car.
    void Toss(double x,double y,double z,double vx,double vy,double vz,int n,int what=-1);
    int Count(int sort) const; int Stuck() const;
    void Clear() { bits.clear(); }
private:
    int Local(double x,double y,int what) const; Bit& Make(int what);
    double Rand() { dice=dice*1664525u+1013904223u; return (dice>>8)/16777216.; }
    uint32_t dice=77771u,born=0; std::vector<double> due,share; double calm=0.,again=0.;
};
}
