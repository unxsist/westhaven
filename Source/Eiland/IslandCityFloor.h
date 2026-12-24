#pragma once

#include "IslandCityPlan.h"
#include <vector>

// The floor of the cities as it is drawn: streets that bend, corners, roundabouts, pavements with their kerbs, quays,
// squares and stairs. Without the engine, so that a test can look at it. Everything lies on `Level`, the land of the plan.
namespace island::wijk
{
constexpr double RoadTop=.03,WalkTop=.155,PathTop=.10,SquareTop=.13;     // how far each floor lies above the ground
enum class Skin : uint8_t { Road,       // u: metres right of the middle, v: along, s: metres to the crossing, t: half its width
                            Side,       // u: metres from the kerb, v: along, s: metres to the crossing, t: half the street
                            Path,       // quays and walks, in the pattern of `kind`
                            Square,     // a square, in the pattern of `kind`
                            Stone,      // walls of quays, stairs
                            Grass };
struct Corner { float x,y,z,nx,ny,nz,u,v,s,t,r,g,b,a; };
struct Sheet { Skin skin=Skin::Road; int kind=0; double x=0.,y=0.; std::vector<Corner> corners; std::vector<int> faces; };
std::vector<Sheet> Floor(int town);
// Begins with every town on a core of its own, while the rest of the world is built.
void Warm();
// How far the drawn floor stands above the ground of the game here; 0 in the grass.
double Crust(double x,double y);
bool Driven(double x,double y);        // on the asphalt
bool Beyond(double x,double y,double from=.3);        // just past the gate of a town, where its street is over and the road of the country begins; from: metres outside the line of the gate
// The asphalt of a crossing, as a closed line.
struct Crossroad { int node=-1; double x=0.,y=0.,reach=0.; std::vector<Waypoint> edge; };
const std::vector<Crossroad>& Crossroads(int town);
// The stretches of a street between its crossings. `zebra`: is there a crossing at that end?
struct Stretch { int street=-1; double from=0.,to=0.; bool first=false,last=false; };
const std::vector<Stretch>& Stretches(int town);
// The steps of the stairs, from the beginning of each street to its end. There once `Floor` of that city has been taken.
struct Step { int street=-1; double x=0.,y=0.,z=0.,yaw=0.,tread=0.,half=0.; };      // z: its top above Ground
const std::vector<Step>& StairSteps(int town);
// The pattern of the pavement in this part of the city, 0 to 4.
int Quarter(double x,double y);
// How far the street called for goes about: 0 in the heart of its town, 1 where the last houses stand.
double Far(const Plan& plan,double x,double y);
}
