#pragma once

#include "IslandSim.h"
#include <cmath>

// The plan of the two cities, without the engine: their streets, squares, canals and quays. The land, the traffic,
// the map and everything that is built there ask this file, so that they always tell the same story.
// The streets are grown over the land itself by plan/groei/groei.cpp of round six, and stand in IslandCityGrown.inl: main streets are the
// easiest ways from the gates to the harbour, the squares and the ridge, side streets follow the slope or climb it. A city has no edge.
namespace island
{
// The land with the streets, squares, quays and canals of a city worked into it: `land` is how it lies there without them. In open country
// it comes back untouched.
double CityGround(double x,double y,double land);
// The same as a height above Ground, on the land as the rivers left it.
double CityLift(double x,double y);
// Is there a city here: a street, a square, a yard or a garden within some forty metres?
bool InCityZone(double x,double y);

namespace wijk
{
enum class Way : uint8_t { Boulevard, Avenue, Street, Walk };   // three with cars, and one for feet only
constexpr double Water=0.,CanalHalf=8.,CanalFloor=-2.4;

// The middle of a street, every few metres. `z` is the height above Ground of the street itself, also on a bridge.
struct Street {
    const char* name="";
    Way way=Way::Street;
    double half=5.6,walk=3.4;       // half the asphalt, and the pavement beside it
    std::vector<Waypoint> line;
    std::vector<double> run;        // metres from its beginning, for every point
    double x0=0.,x1=0.,y0=0.,y1=0.;
    bool calm=false;                // no traffic: a narrow road he has for himself
    bool steps=false;               // stairs
    bool lane=false;                // an alley: calm, and so narrow that the washing hangs across
    double Length() const { return run.empty()?0.:run.back(); }
    Waypoint At(double s) const;
    double Yaw(double s) const;
};
// Where streets meet. `ring` is the radius of the island in the middle of a roundabout.
struct Node { double x=0.,y=0.,z=0.,ring=0.; bool lamps=false; const char* name=""; };
// Where a street arrives at a node: how far it is cut off there, and its two kerbs.
struct Arm { int street=-1,node=-1; double s=0.; int dir=1; double yaw=0.,trim=0.; bool through=false; };      // through: one of the two that have green together with the boulevard
// A closed shape that is not a street: a square, a park, a court.
enum class Field : uint8_t { Square, Park, Garden };      // Garden: a court inside a block, with two ways out ("Hof 1" ...)
inline bool Paved(Field f) { return f!=Field::Park; }
struct Patch { const char* name=""; Field kind=Field::Square; std::vector<Waypoint> edge; double x=0.,y=0.,z=0.; };      // its heart, and how high it lies
struct Canal { std::vector<Waypoint> line; std::vector<double> run; bool closed=false; double half=CanalHalf; bool sea=false; };   // sea: deep water along a quay, open to the other side
struct Bridge { int street=-1,canal=-1; double s=0.,x=0.,y=0.,yaw=0.,half=0.,reach=0.; };   // reach: from the middle to both quays
// A street that goes over another one: from `from` to `to` it is a deck in the air, `z` above Ground, and level.
struct Flyover { int street=-1,under=-1; double s=0.,from=0.,to=0.,x=0.,y=0.,z=0.; };

struct NameTag { const char* name; int node; };
enum class Kind : uint8_t { New, Old, Fisher, Desert, Mountain, Jungle };      // in what manner a place is built
struct Plan {
    int town=0;                     // which town this is
    const char* name="";
    Kind kind=Kind::New;
    double x=0.,y=0.,reach=0.;      // its heart, and how far it goes about
    std::vector<Street> streets;
    std::vector<Node> nodes;
    std::vector<Arm> arms;
    std::vector<Patch> patches;
    std::vector<Canal> canals;
    std::vector<Bridge> bridges;
    std::vector<Flyover> overs;
    std::vector<NameTag> called;                // the crossings with a name; two names may be the same crossing
    double x0=0.,x1=0.,y0=0.,y1=0.;
};
// The towns of the island: 0 the new city, 1 the old one, and then the small places.
int Towns();
const Plan& Of(int town);
int TownAt(double x,double y);        // the town at this place; in open country the nearest one
inline const Plan& West() { return Of(OldTown); }
inline const Plan& East() { return Of(NewTown); }

// THE PLACING TABLE: every building of a city, with where its front stands and where it looks. A new model only has to
// fit `front` by `depth`; a longer list of names in IslandCityLots.cpp is all that it takes to see it in the streets.
enum class Build : uint8_t { Row,       // a narrow house shoulder to shoulder with its neighbours: shop or home, storeys, roof
                             Gate,      // a house with an open gate to the courtyard behind it
                             Free,      // a building of its own with room round it, `name` from the library
                             Tower,     // a tall one
                             Mark };    // something there is only one of: the church, the windmill, the police
struct Lot {
    const char* name="";            // which model; empty for the houses of the kit
    Build kind=Build::Row;
    double x=0.,y=0.,z=0.,yaw=0.;   // the middle of its front on the pavement, its floor above Ground, and where it looks
    double front=7.8,depth=8.6,low=0.;   // low: how far its foot goes down below the floor, so that no gap shows on a slope
    double scale=1.;
    int storeys=2,seed=0;
    bool home=false,gables=true,garden=false;
    int street=-1;
};
const std::vector<Lot>& Lots(int town);
// The gates: where a road from the country comes in, the way out seen from the city, half its asphalt, and how high above Ground. `mouth`: it
// ends in a crossing of the plan; otherwise a street simply goes on as that road. No house or tree stands on it.
struct Approach { double x,y,yaw,half; bool mouth=true; double z=0.; };
#include "IslandCityGates.inl"
// The middle of a building.
inline Waypoint Heart(const Lot& l) { return {l.x-std::cos(l.yaw)*l.depth*.5,l.y-std::sin(l.yaw)*l.depth*.5,l.z}; }
bool Housed(double x,double y);         // is there a house here?
// Open places between the houses, the largest first: `r` is how far everything stays away. For parks, courts and trees.
struct Opening { double x,y,z,r; bool park; };
const std::vector<Opening>& Openings(int town);
// What hangs on the side walls that show (IslandCityWalls.cpp). The middle of its foot on the wall, height above Ground, and where the wall looks.
// Window: stad/Zij<pick>; Foot: stad/Laag<pick>, stands on the ground; Ivy: a whole storey; Painted: stad/Verf<pick>; Painting: the large ones.
enum class Hang : uint8_t { Window, Foot, Ivy, Painted, Painting };
struct Dressing { double x,y,z,yaw; Hang what; double size; int pick,lot; };
const std::vector<Dressing>& Walls(int town);
bool Planned(double x,double y);       // the same question as InCityZone
inline double Amid(double x,double y) { double n=0.; for(int k=0;k<5;k++) n+=Planned(x+(k==1?170.:k==2?-170.:0.),y+(k==3?170.:k==4?-170.:0.))?.2:0.; return n; }       // 0 out in the country, 1 in the middle of a town: for what is heard and lit
double Lawn(double x,double y);          // 1 close to the streets and the houses, 0 where the wild wood begins: there CountryAt says Town
double Built(double x,double y);         // how much town there is here, 0..1: it fades out over a hundred metres and more

// The race through a city: a closed line from the start on (z above Ground), and how far beside it one can drive.
struct Course { std::vector<Waypoint> line; std::vector<double> room; };
Course RaceCourse(int town);
struct RacePlace { Waypoint line,ring; double yaw=0.; };       // the start on the street, and where he stands beside it to begin
const RacePlace& RaceStart(int town);
const std::vector<int>& RaceNodes(int town);           // the crossings the race goes through, in order

// The nearest street with everything he wants to know about it. Negative `side` is left of its direction.
struct Near { int street=-1; double s=0.,side=0.,away=1.e9; };
// `air`: also the deck of a street that flies over another one; without it, only what lies on the ground.
Near Nearest(const Plan& plan,double x,double y,double within,bool feet=true,bool air=true);
// Metres to the edge of the nearest pavement: below zero on a street or pavement.
double Clear(const Plan& plan,double x,double y,double within=60.,bool feet=true,bool air=true);
// Metres to the wall of a canal or a harbour basin: below zero in the water. Far away it says `within`.
double Canalside(const Plan& plan,double x,double y,double within=40.);
// The land of the plan without its canals, above Ground: what streets, quays and bridges lie on.
double Level(double x,double y);
// The deck of a bridge in the city, above Ground; false where there is none.
bool Deck(double x,double y,double& lift);
// The same for a street that goes over another one: how high its deck is above Ground.
bool Over(double x,double y,double& lift);
// A walk round the water, `off` metres from its middle line (along a closed canal: only along that line). How long it is, and where
// he is after so many metres; `out` gets the direction away from the middle.
double Circuit(const Canal& c,double off);
Waypoint Round(const Canal& c,double off,double s,Waypoint* out=nullptr);
// The lamps of the boulevard; and does somebody who arrives at this crossing in direction `yaw` get green together with the boulevard?
bool Lamps(double x,double y);
double Beat(double x,double y);       // how many seconds those lamps run late, so that green follows green; below zero: no lamps here
bool Through(double x,double y,double yaw);
bool Inside(const std::vector<Waypoint>& edge,double x,double y);
}
}
