#pragma once

// The bowl for skateboards and small bikes on the island of sports, by the ring road near the bay. It is ground like any other: whoever drives, walks or falls into it feels
// the same slopes, and comes out by himself on every side (nowhere steeper than 45 degrees). Terrain() asks here; the picture is made from the same numbers
// (Tools/rail/eiland2.py, `bak`), and three children ride in it (IslandKleedShow.cpp). No engine types.
#include "IslandSites.h"

namespace island::skate
{
inline constexpr double X=at::SX(533.),Y=at::SY(98.),Turn=-1.04,Floor=3.05;                    // its middle on the map of 28 December (3701, 98); its long side lies along the road
inline constexpr double Radius=5.6,Run=3.96,High=1.64,Deck=3.2,Slope=.30,Reach=36.;               // the round of its sides, how wide and how high these are, the edge one stands on, the bank behind that
struct Round { double x,y,r; };
inline constexpr Round Rounds[]={{-13.,0.,9.},{1.,2.5,8.5},{14.,-1.,9.}};                       // three pools that flow together, in its own axes
inline constexpr double Flow=6.,VolcanoX=-13.,VolcanoY=0.,VolcanoR=3.0,VolcanoH=.70;
double Edge(double u,double v);                                                                // metres outside the edge, below zero inside it
double Rise(double u,double v);                                                                // how high above its floor: inside, on the edge and on the bank
void Own(double x,double y,double& u,double& v);                                               // from the map to its own axes
void Map(double u,double v,double& x,double& y);
double Ground(double x,double y,double land);
// Flat places: the look-out on the hill and the ground of his own hangar on the island of the airport
struct Pad { double x,y,z,r,soft; };
inline constexpr Pad Lookout{18.,-1370.,24.6,6.6,9.},Home{206.,-1340.,3.92,14.5,14.},Fright{at::KX(-484.),at::KY(-11.),3.,19.8,9.},Broer{-474.,-47.,4.58,17.,9.};      // and the ghost house of the fair (IslandVeer.h), and the house of his brother in the valley
inline constexpr double LookoutTurn=.35;                                                       // which way its rail looks: over the runway to the hall; it is open behind
// Where a lane or a square of the dressing leaves a road there are no posts along it: he drives in there.
constexpr bool Mouth(double x,double y)
{
    constexpr Round All[]={{at::PX(-1455.),at::PY(62.),22.},{at::SX(637.),at::SY(-34.),7.},{at::KX(-685.),at::KY(34.),6.5},{at::KX(-690.),at::KY(52.),6.},{3659.,80.5,5.},{-475.2,-21.8,4.},{-597.,4.,90.},
        {at::VX(409.),at::VY(-108.),13.},{at::VX(431.),at::VY(-108.),13.},{at::VX(453.),at::VY(-108.),13.},{at::VX(475.),at::VY(-108.),13.},{at::VX(498.),at::VY(-108.),13.}};
    for(const Round& m:All) if((x-m.x)*(x-m.x)+(y-m.y)*(y-m.y)<m.r*m.r) return true;
    return false;
}
// The children who ride in the bowl: one round through all three pools, faster at the bottom than up on the side. `s` in metres along it.
struct Rit { double x,y,z,yaw,pitch,roll,v; };
double Long();
Rit On(double s);
}
