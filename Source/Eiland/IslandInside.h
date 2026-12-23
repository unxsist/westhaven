#pragma once

// Places he can walk around inside: his own house and the big cruise ship. This is the plain
// data that Tools/house and Tools/ship write next to their models (IslandHouse.inl, IslandShip.inl).
// Local metres around the origin of the place: x east, y south, z up, yaw clockwise seen from above
// (0 looks along +x, a quarter turn looks along +y). No engine types, so the tests can walk through it.
#include "IslandSim.h"

namespace island
{
// Solid box: a wall, a floor, a table. He stands on it, bumps into its sides and walks underneath it.
struct Slab { double x,y,halfX,halfY,low,top; };
// Stair (a walkable slope; the model shows real steps) and Basin (swimming water) are in IslandSim.h:
//   struct Stair { double x0,y0,z0,x1,y1,z1,half; };
//   struct Basin { double x,y,halfX,halfY,level,depth; };
// Carries him along by itself: a water slide down, or a lift from the first point to the last and back.
struct Glide { const char* id; const Waypoint* line; int count; double speed; bool lift; };
// A part of the model. `inside` parts are only drawn when he is near.
struct Piece { const char* mesh; bool inside; double x,y,z,yaw; };
// Opens by itself when he comes close. 0 turns around its origin, 1 slides along its own +y, 2 goes up.
// `x,y,z,yaw` is where the mesh origin stands when the door is shut; `width` is the opening.
struct Door { const char* mesh; double x,y,z,yaw,width; int sort; };
// A lamp that only burns when he is near. Colour 0 to 1, power in candela, reach in metres.
struct Lamp { double x,y,z,reach,red,green,blue,power; };
// Something to do or to look at there: where he stands for it and which way he looks.
struct Nook { const char* id; double x,y,z,yaw,reach; };
// Something soft he bounces on: a trampoline, a bed, a sofa, a pouf. `keep` is what a landing gives back, `lift` what his own jump adds, `most` how fast up at best.
struct Soft { double x,y,halfX,halfY,top,keep,lift,most; int kind; };

struct Inside
{
    const char* id;
    double x,y,z;      // where the origin stands in the world
    const Slab* slabs; int slabCount;
    const Stair* stairs; int stairCount;
    const Basin* basins; int basinCount;
    const Glide* glides; int glideCount;
    const Piece* pieces; int pieceCount;
    const Door* doors; int doorCount;
    const Lamp* lamps; int lampCount;
    const Nook* nooks; int nookCount;
    const Winding* windings=nullptr; int windingCount=0;
    const Soft* softs=nullptr; int softCount=0;
};
// He stands this far under the pivot of a gondola of the big wheel.
inline constexpr double WheelSeat=1.85;
// HomeX, HomeY, HomeZ (the house), LinerX, LinerY and QuayEdge (the ship and its quay) are in IslandSim.h.
}
