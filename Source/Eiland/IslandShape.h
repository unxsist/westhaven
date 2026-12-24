#pragma once
// The shape of the island: its coast, hills, rivers and the roads outside the cities (IslandShape.cpp, the plan itself in IslandShapePlan.inl).
// The land came out of a simulation of rivers, waves and a sea that rose (Tools/land); the places of the game stand in it as sites (IslandSites.h),
// and the roads found their own way over it (Tools/land/wegen.cpp). Metres; +x east, +y south.
// No engine types. Terrain() is the only one who should ask Land(): everybody else asks Terrain() or Surface().
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
struct Waypoint; struct Basin; struct Site;

// A road outside the cities. The line is smooth, a point every six metres, z is the top of the ground under the asphalt.
struct CountryRoad
{
    const char* id; const char* name;
    std::vector<Waypoint> line;
    double half=5.5, speed=16., gap=150., offset=2.9;     // half the asphalt, how fast the traffic drives, metres of lane for each car
    int rank=1;                                           // 2: goes before the others on a crossing; 3: a footpath, no traffic
    bool loop=false;
    std::vector<double> run;                              // metres from the start to every point
    std::vector<double> lift;                             // how far the road lies above (or below) the land as it would be without it
};
// A bridge in such a road. From and to in metres along it.
struct RoadSpan { int way; double from,to; const char* name; int look; };       // look 0: a low bridge over water, 1: a high viaduct, 2: a tunnel, 3: a rope bridge for walkers
const std::vector<RoadSpan>& RoadSpans();
const RoadSpan* RoadSpanAt(int way,double along);
const std::vector<CountryRoad>& CountryRoads();
const CountryRoad& RoadOf(const char* id);                         // the road with that name
// The nearest road within reach: how far its middle is, how high it lies, which one and where on it (metres from its start).
bool RoadNear(double x,double y,double within,double& away,double& z,int& which,double& along);
Waypoint RoadAt(const CountryRoad& way,double along,double* yaw=nullptr);
double RoadLength(const CountryRoad& way);

double LandShape(double x,double y);                       // the land as rivers left it: without places, cities, roads or railway. May be asked at any moment.
double WildLand(double x,double y);                        // the same with the places of the old island set down in it: what the towns are built on (wijk)

namespace shape
{
double Land(double x,double y);           // the new land and sea floor, with the roads in it
bool Fords(double x,double y);             // the sandbar between two islands, with its shallow places: whatever has wheels drives on
const std::vector<Waypoint>& Bar();        // its middle line, or nothing
double Avenue(double x);                 // the middle of the boulevard: between the west city and the harbour it swings round the fields
double Kept(double x,double y);           // 1 where the ground of the old island stays exactly as it was, 0 where it is new
double SiteGround(const Site& s,double x,double y);      // the ground a place brought along, where it stands now
double Shore(double x,double y);          // metres from the water's edge: above zero on land
double Rocky(double x,double y);          // 0 a beach, 1 a cliff
bool Handmade(double x,double y);         // a shelf of rock or a headland that was set down by hand lies here
double Shelved(double x,double y);        // 0 to 1: the bare rock of a shelf with pools at the edge of the sea
double Stream(double x,double y);         // the rivers: metres from the middle, as a part of half the width there (9: far away)
bool River(double x,double y,double& z,double& half,double& dx,double& dy);   // in the water of a river: how high it stands, half its width, which way it runs
// One river from its spring to its mouth, in steps of four metres: how high the water, half its width, metres from the spring, how steeply it goes down here, and does it run underground?
struct Reach { double x,y,z,half,run,slope,gorge; bool under; };
const std::vector<std::vector<Reach>>& Rivers();
struct Flow { double z=0.,half=1.,away=0.,side=0.,dx=0.,dy=0.,pace=0.,deep=0.; bool under=false; };       // away: metres from the middle; side: the same with a sign; pace: metres a second in the middle; deep: how deep there
bool Current(double x,double y,Flow& f);     // in the water of a river
// The two ends of the long trip down the Duck River: the jetty by the high road where he gets in, and the beach where it comes to the sea. Looks: which way the water lies.
Waypoint DuckStart(double* looks=nullptr);
Waypoint DuckEnd(double* looks=nullptr);
double Lava(double x,double y);           // fresh black lava of the volcano, 0..1
constexpr bool PackIceAt(double x,double y) { return y<-3860. && x>880. && x<3800.; }      // the islands of ice: plates with lanes of water between them
double RedRock(double x,double y);             // 0..1: the layered plateau, where every bare cliff is red, also under green trees and under snow
// What kind of country it is. The numbers are those of the map (Tools/land: <land>.biome): only add at the end.
enum class Biome : uint8_t { Sea, Meadow, Wood, Pine, Snow, Desert, Jungle, Swamp, Lava, Heath, Flowers, Town, Savanna, Giants, Palms, Tundra, Steppe };
constexpr int Biomes=17;
struct Peak { double x,y; };
const std::array<Peak,2>& Peaks();                       // the highest tops besides the summit
extern const char* const BiomeNames[Biomes];
struct Country { Biome first=Biome::Sea,second=Biome::Sea; double share=0.; };      // the two that meet here; share: how much there is of the second, 0 to 0.5
Country CountryAt(double x,double y);
enum class Seabed : uint8_t { Any, Reef, White, Kelp, Ice, Mud };          // what the bottom of the sea is made of (Ice: pack ice floats above it)
Seabed SeabedAt(double x,double y);
bool BedNear(Seabed bed,double x0,double y0,double x1,double y1);      // can this sort lie anywhere in this rectangle? No is certain, yes is perhaps: to skip what lies far away without asking spot by spot
double Part(Biome what,double x,double y);                     // how much of one of them, 0..1
double Open(double x,double y);           // how open the sea lies here: 0 a cove or a lake, 1 the ocean coast
double Calm(double x,double y);           // still water without surf: lakes, coves, the lagoon, 0..1
bool Deck(double x,double y,double& z);   // on a bridge of a country road, and how high it is
// ---- Hollow under the land: caves, and the tunnels of the roads (those of the railway are in IslandRail.cpp).
double Below(double x,double y,double z,double floor);        // the floor for somebody at height z, `floor` being that of the open land
bool Roofed(double x,double y,double z,double& top);          // is he inside? And how high the vault is there
bool Vault(double x,double y,double& top);                    // the same for whatever height
bool Mouth(double x,double y,double z);                       // the land itself would close the way in here: it is left out when it is drawn
struct Hall { const char* name; bool cave; std::vector<Waypoint> line; std::vector<double> half,high; bool open0,open1; };
struct Bay { double x,y,z,yaw; bool glass; };             // a lay-by with a view: yaw in degrees, where one looks
const std::vector<Bay>& Laybys();
struct Guard { Waypoint a,b; bool wood; };                     // one piece of guard rail beside a road, on the ground; wood: the handrail of a footpath
const std::vector<Guard>& Guards();                           // where the land falls away, and along the outside of a sharp bend
const std::vector<Hall>& Halls();                             // for who draws them
const std::vector<Basin>& Tarns();                            // lakes with a level of their own: the eye of the dragon, hot springs, the lake in the cave
}
}
