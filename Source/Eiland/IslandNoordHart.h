#pragma once
// The cold half without the engine: the wonders of the north and where they stand, the pack ice, and what of all that is solid. No engine types: the same thing stands at the same
// spot on every computer, and a test can walk round it. Metres; angles in radians.
#include <cstdint>
#include <vector>

namespace island
{
struct Block;
namespace noord
{
// One place each, found on the land by natuur-noord/land/vinder.cpp (IslandNoordPlekken.inl).
// What it does when he is there (IslandNoordSpel.h): Still: nothing, it is there to climb on, walk under, look at. Rocker: a great stone that rocks when he pushes it.
// Heap: petals to jump in. Mole: a heap from which somebody looks. Ring: toadstools that light up one by one when he steps into it. Ribs: every rib has its own tone.
// Front: ice of which now and then a piece breaks off and rolls into the sea. Lantern: burns when it gets dark. Bell: icicles that ring when he comes past. Door: a hollow with light in it.
enum class What : uint8_t { Still, Rocker, Heap, Mole, Ring, Ribs, Front, Lantern, Bell, Door };
struct Wonder { What what; const char* name; double x,y,z,yaw,size; int group; };          // z: where its foot stands; group: things that belong together have the same number
const std::vector<Wonder>& Wonders();
extern bool Bare;                                               // the finder asks for the land without them
constexpr double RockOn=1.27;                                   // a rocking stone stands on its foot (stone_wiebel_voet) at this height, at size 1
// A floe of the pack ice. kind 0..2: the model ijs_schots_a/b/c; tall: how much of its thickness it has. It floats: z 0 is the water.
struct Floe { float x,y,yaw,size,tall; int8_t kind; };
const std::vector<Floe>& Floes();
constexpr double FloeWide[3]={3.0,1.95,4.5};                    // how far one can stand from its middle, at size 1
constexpr double FloeHigh=.36;                                  // how high its floor lies, at tall 1
void Walls(std::vector<Block>& out);                            // what stops him and what he can stand on: once, before anything grows
bool Near(double x,double y,double within);                     // does a wonder stand here, or within so many metres: nothing else takes root there
double Wide(const char* model); double High(const char* model); // of its solid parts, at size 1; 0: nobody measured it
double Relief(double x,double y,double h);                      // the gullies of the mud flats: called once by shape::Hollows
// What lives and stands on the mud: mussel banks in long bent rows along the gullies (kind 0), the little heaps the worms leave behind on the bare flats (1), birch branches that show boats the deep
// water (2, 3), and what grows there: glasswort on the bare mud (4, 5), cordgrass (6, 7), sea lavender on the highest parts (8, 9), loose shells (10, 11), and the line of weed where the last tide turned (12, 13).
struct Shell { float x,y,z,yaw,size; int8_t kind; };
const std::vector<Shell>& Shells();
constexpr int ShellKinds=14; extern const char* const ShellName[ShellKinds]; extern const float ShellFar[ShellKinds];      // the model, and how far away it is still drawn (metres)
double Fairway(double x,double y);                               // how far it is to the middle of the dredged way from the harbour of the bay to the open sea, metres (at most 400)
// Penguin island and its neighbours: bare ice of the sea, where nothing takes root.
bool Polar(double x,double y);
// What wind and pressure make of snow and ice: ridges of broken plates and plates on edge (hard), and banks of snow, all the same way (soft).
struct Crag { float x,y,z,yaw,size; int8_t kind; };
constexpr int CragKinds=9; extern const char* const CragName[CragKinds]; const std::vector<Crag>& Crags();
// The narrow paths that sheep, deer and horses keep open: how far it is to the middle of the nearest one, metres (99: there are none here); way: along which direction it runs. The ground picture shows the
// same lines (M_Meadow in Tools/Land.py), and nothing grows on them. Animals that wander may follow them.
double Track(double x,double y,double* way=nullptr);
// Slides of ice: from the top of a white slope down where water would run, 35 to 70 metres. He goes through the gate of ice blocks at the first point, and off he is. The ice trough lies on the line.
struct Dot { double x,y,z; };
const std::vector<std::vector<Dot>>& Slides();
// How well a plant likes this spot besides what its own row says, 0..1: nothing on the ice; on a narrow ledge in a cliff trees stand in clumps with gaps, never as a hedge. tall: metres, 0 for a stone.
double Fits(double tall,bool rock,double x,double y,double z);
double Tide(double hours);                                      // how high the sea stands on the mud flats, metres above its usual level (0 .. .34); twice a day, as on the Wadden
std::vector<double> TideNet(int a0,int b0,int cols,int rows,double step);      // the same for a whole net at once, row after row: (a0+i)*step, (b0+j)*step
double TideShare(double x,double y);                            // how much of that this spot gets: 1 on the flats, less and less towards the open sea, so that the sheet of water has no edge
}
}
