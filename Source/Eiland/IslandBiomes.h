#pragma once
// What grows and lies in each kind of country. The tables stand in IslandBiomeNoord.inl (natuur-noord) and IslandBiomeZuid.inl (natuur-zuid); the machine
// that sows them is IslandBiomes.cpp (vorm). No engine types: the same plants stand at the same spot on every computer, and a test can count them.
// Metres; heights above the sea; `many` is always per hectare (100 x 100 m) in the best place for it.
#include <cstdint>
#include <functional>
#include <span>
#include <vector>
#include "IslandSim.h"
#include "IslandShape.h"

namespace island::flora
{
using shape::Biome;
using Bed=shape::Seabed;                                              // the bottom of the sea (.zee): Any, Reef, White (lagoon sand), Kelp, Ice (pack ice floats above it), Mud (falls dry)

// Stays where it is: trees, bushes, stones, things of the sea. One row for each model in each biome.
struct Plant
{
    Biome biome=Biome::Meadow;
    const char* model="";              // /Game/Land/Plants/SM_<model>. A tree is made of parts with the same origin: SM_<model>_wood, _foliage and, when there is one, _blossom
    double many=0.;                    // per hectare where it likes it best
    double small=.85, big=1.2;         // size: between these two, most of them in the middle
    double clump=0., wide=60.;         // 0 evenly .. 1 only in groves; how wide a grove is
    int kin=0;                         // rows with the same number (not 0) share their groves; the negative number stands where the other does not
    double low=1.2, high=1000.;        // from how high to how high above the sea it grows. Under water both are negative
    double flat=0., steep=.55;         // how steep the ground may be: rise over run, 1 = 45 degrees
    double shore=-1., inland=1.e9;     // metres from the water's edge: from .. to
    double damp=0.;                    // +1 only on river banks and in wet ground, -1 only where it is dry, 0 does not mind
    double road=4.;                    // metres it stays away from asphalt, floors and houses
    double trunk=0.;                   // half as thick as what stops him. 0: he walks and drives through it
    bool rock=false;                   // with a trunk: false goes down when a car means it, true never does
    double tall=0.;                    // how high the model is at size 1 (trees: needed for the shade under it and for who bumps into it)
    double crown=0.;                   // half as wide as the shade it throws: under it grows what likes shade
    double tilt=0., sink=.05;          // 0 upright .. 1 square to the slope; metres it stands in the ground
    double apart=0.;                   // metres to the next one of ANY row that has this too (trees: about 3 to 5)
    float far=0.f;                     // drawn up to so many metres; 0: always. Bushes 260, stones below a metre 180, flowers in beds 120
    bool shadow=true;
    Bed bed=Bed::Any;                  // for the sea
    double spin=1.;                    // 1: turned any way; 0: all the same way (within 12 degrees), for what the west wind bent
};

// Travels with him, within 60 metres: grass, ferns, flowers, leaves, shells, pebbles. In every square of 2.3 m each biome throws its dice once over the rows with the same `turn`.
struct Low
{
    Biome biome=Biome::Meadow;
    const char* model="";              // SM_<model>, one part
    double share=0.;                   // the part of the squares that gets one, 0..1. Rows of one biome with the same turn together at most 1
    int turn=0;                        // 0 the cover itself, 1 what stands between it (flowers, mushrooms), 2 something rare
    double small=.9, big=1.2;
    double clump=0., wide=20.; int kin=0;
    double low=.9, high=1000., steep=.9;
    double shore=-1., inland=1.e9;
    double shade=0.;                   // +1 only under trees, -1 only in the open, 0 does not mind
    double damp=0.;
    double road=.4;
};

struct Rgb { float r=1.f,g=1.f,b=1.f; };
// The ground of a biome: which of the ground pictures lie there (Art/Ground/G00..; the list is in notes/natuur.md) and in what colour. One row for each biome.
struct Soil
{
    Biome biome=Biome::Meadow;
    int floor=1, patch=2;              // what covers it, and what lies between in patches
    double patches=.35;                // how much of that, 0..1
    int shade=6, wet=3, earth=4, rock=10, rock2=11, sand=8;    // under trees, along water, where the turf is broken, the walls, the second sort of wall, the beach
    Rgb grass{}, dirt{}, stone{}, beach{};                     // multiplies the pictures. Grass counts for the grass that travels with him as well
    double wild=.5;                    // how high the grass stands: 0 a lawn, 1 a hay field
    double snow=400.;                  // from this height on there is snow; below zero: down to the sea
};

struct Grown { float x,y,z,yaw,size; uint16_t row; };                    // one plant; row counts in Plants()
std::span<const Plant> Plants();                                          // the tables behind each other: north, south, and the first ones of vorm for the biomes that have none yet
std::span<const Low> Lows();
const Soil& SoilOf(Biome what);
// Everything of the first table in the square of 128 m with this north-west corner; the same every time. `taken`: is there a road, floor or house within so many metres?
constexpr double Square=128.;
// Which of the rows of `Lows` stands at this spot in this turn, or -1. shade: how much crown there is above it, 0..1; dice: three numbers 0..1 of the spot itself.
int LowAt(double x,double y,double z,double slope,int turn,double shade,const double dice[3]);
void Sow(double x,double y,const std::function<bool(double x,double y,double within)>& taken,std::vector<Grown>& out);
}
