#pragma once
// Dino-eiland: the land itself, and where everything on it is. In the mouth of the bay, where no ship, race or flight goes.
// No engine types. Metres; places below are measured from the middle of the island: +x east, +y south. North is the side
// of the mainland: there are the jetty, the gate, the airstrip and the helipad; the volcano stands at the back.
#include <vector>

namespace island
{
struct Waypoint;
namespace dino
{
constexpr double X=at::dinoeiland.X(-960.),Y=at::dinoeiland.Y(3225.),Rx=350.,Ry=292.;
struct At { double x,y; constexpr double X() const { return dino::X+x; } constexpr double Y() const { return dino::Y+y; } };
constexpr At Gate{20.,-196.}, Jetty{20.,-262.}, JettyEnd{20.,-338.}, Pad{92.,-206.}, StripWest{-226.,-204.}, StripEast{-14.,-204.};
constexpr At Volcano{70.,150.}, Falls{-62.,62.}, Pool{-62.,30.}, Valley{-14.,-92.}, Horns{132.,-78.}, RexField{198.,16.}, Plates{-222.,34.}, Nest{-136.,66.}, Swamp{-262.,-52.};
constexpr At Melons{225.,17.}, Troop{62.,-110.}, Ford{-128.,-33.};               // the pile of melons beside the way, the meadow of the small ones, where the way goes through the river
constexpr At StepsMid{-97.,-20.5}; constexpr int StepCount=8;                      // the stepping stones, straight across the river, well away from the way of the jeep
inline At StepStone(int i) { const double d=-6.6+i*1.9,w=i%3==1?.16:i%3==2?-.13:0.; return {StepsMid.x-.391*d+.92*w,StepsMid.y+.920*d+.391*w}; }
constexpr double StepBlocks[3][3]={{1.95,1.78,-.55},{1.48,1.33,-.10},{1.02,.87,.33}};    // what is solid of each: half as wide, half as deep, how high; a ledge is never more than a step up
constexpr double ConeR=142.,ConeHigh=104.,CraterR=17.,Lava=ConeHigh*.78;      // the cone over the land round it; the lava lies in its crater
constexpr double FallTop=27.;                                                   // the edge the river falls over
inline bool Near(double x,double y,double more=0.) { return x>X-Rx*1.16-more && x<X+Rx*1.16+more && y>Y-Ry*1.2-more && y<Y+Ry*1.16+more; }
bool Isle(double x,double y,double& h,double& sea);          // the height, when this is over the island or its shallows; `sea` 0..1: how much of the bottom beside it shows already
const std::vector<Waypoint>& Track();                       // the way of the jeep, a closed loop, world metres
const std::vector<Waypoint>& Path();                        // from the jetty through the gate to the loop
double TrackOff(double x,double y);                         // how far from the middle of either, up to 40
bool Fords(double x,double y);                              // the ford and a strip beside it: shallow enough for whatever has wheels
double River(double x,double y);                            // how far from the middle of the river, as a part of its half width
inline bool Isle(double x,double y,double& h) { double sea=0.; return Isle(x,y,h,sea); }
double Rim(double x,double y);                              // 0 in the middle, .91 where the sea begins, 1 where the shallows do
double Sand(double x,double y);                             // how much beach, 0..1
double Shore(double x,double y,double h);                   // how sandy the ground is at height h: along the coast wide, along the river only the edge
double Calm(double x,double y);                             // still water: the pool, the river and the swamp, 0..1
void Soil(double x,double y,double h,double& edge,double& wild,double& damp);    // for the map of what lies and grows where (AIslandPilot::MapLand)
}
}
