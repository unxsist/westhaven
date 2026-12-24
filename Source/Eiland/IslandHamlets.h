#pragma once
// The hamlets on the islands and coasts that have no city: which houses stand there, the paths between them, their lanterns (gevel). No engine types: the same
// house stands at the same spot on every computer, and a test walks to every door (Tests/Hamlets.cpp). The places are looked up on the land by land/gehucht.cpp
// and stand in IslandHamletsTable.inl; the drawing is IslandHamlets.inl. Metres; angles in radians.
#include "IslandSim.h"
#include <cstdint>
#include <span>
#include <vector>

namespace island::hamlet
{
// A house: the model, the middle of its front, where it looks, its floor, and its outline (x to the right of who looks at it, y towards them).
struct House { const char* model; double x,y,yaw,z; int hue; float x0,x1,y0,y1; };
// One of them: its name, its middle (what they do there together), what its paths are made of (0 flat stones, 1 boards, 2 shells, 3 snow with poles, 4 round wood).
struct Place { const char* name; double x,y,z; int look,house,houses,path,paths; };
std::span<const Place> Places();
std::span<const House> Houses();
const std::vector<std::vector<Waypoint>>& Paths();
// A stone of a path, and a lantern beside it; `tilt`: how the ground lies there (rise to the east, to the south).
struct Tread { double x,y,z,yaw,size,east,south; int look; };
struct Lamp { double x,y,z,yaw; int look; };
const std::vector<Tread>& Treads();
const std::vector<Lamp>& Lamps();
// Somebody who lives there: round the fire, beside what sounds, before a door. does: as IslandTown::EDo calls it; holds: 0 nothing, 1 a cup, 2 an ice cream, 3 a camera.
struct Guest { double x,y,z,yaw; bool child; const char* does; int holds; };
const std::vector<Guest>& Guests();
double Rug(double x,double y,double z);               // how much higher the grass on the back of a hill house or a grass roof is drawn than the step at z that carries him: for his shoes (IslandRoadDeck.h)
bool Taken(double x,double y,double within);          // a house, a path or the middle of a hamlet, or within so many metres of one: nothing grows there
}
