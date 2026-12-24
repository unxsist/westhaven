#pragma once
// What he finds on the map: every road, every place with a name, and the way from here to there.
// Over the road for whatever has wheels, over open water for boats, as the crow flies for the rest.
// With the game at hand the way also keeps clear of everything solid: it goes round a wall, in by
// the door and up by the stairs or the lift, and it stops where this ride can get no further.
#include "IslandRace.h"
#include <cmath>
#include <memory>

namespace island
{
struct Street { std::vector<Waypoint> line; double width; bool closed; };

// Which picture belongs to a place. The interface has one for each of them.
enum class Sort : uint8_t { Home, Car, Race, Plane, Heli, Boat, Star, Town, Nature, Fun, Rescue, Rocket, Beach, Swim, Person, Count };
struct Spot
{
    const char* name; double x,y; Sort sort; int trip;              // trip: the travel card, or -1
    int mark=-1;                      // the number under which it is kept that he found it: it stays the same for ever, whatever is put in between (0..191)
    int rank=0;                       // 0: on the map from any distance; 1: from closer by (hamlets, squares); 2: from near (bridges, wonders)
    double yaw=9.,lookX=0.,lookY=0.;  // which way he looks when he comes there, and at what; yaw above 8: as he was looking
    double floor=-99.;                // the floor he stands on, when that is not the ground or the deck on top of it: a cave, a ledge
};
void FarSpots(std::vector<Spot>& out);        // IslandSpots.cpp: everything there is to find on the archipelago, with marks from 64 on

struct Route
{
    std::vector<Waypoint> line;       // from him to the goal, every few metres; z is the floor he walks or drives on there
    double length=0., goalX=0., goalY=0., goalZ=0.;
    Kind kind=Kind::Walk;
    bool roads=false;                 // it follows the road, so arrows can lie on the asphalt
    bool possible=true;               // false when this kind of ride cannot get there
    double gap=0.;                    // how far the end of the line stays from the goal: 0 when it gets all the way
    int looks=0;                      // what it cost to find: spots looked at, about a microsecond each
    bool pending=false;               // still looking: ask again with the same sketch
    bool Valid() const { return line.size()>1; }
};

class Feeler;
struct Foothold;

class Atlas
{
public:
    Atlas();
    const std::vector<Street>& Roads() const { return roads; }
    static const std::vector<Spot>& Spots();
    // The nearest bit of road: where, and which way it runs. False when there is none within reach.
    bool OnRoad(double x,double y,double within,Pose& out) const;
    // Puts him down at a place of the map, with whatever he rides: a car on the nearest road that lies level, and where there is none on level ground, never aslant on a slope.
    void Bring(Game& game,double x,double y,double yaw,double under=-99.) const;
    // How steep the ground is there, over a circle of that radius.
    static double Aslant(double x,double y,double radius);
    // Holds a long search between two steps. `Allow` sets what the next step may cost.
    struct Sketch;
    static std::shared_ptr<Sketch> Blank();
    static void Allow(Sketch& sketch,int looks,bool sameGoal);
    // The way to a goal. Without `game` only the land, the roads and the water count. `reach` is how
    // close is close enough. When there is no way the line ends as near as he can get, or is empty.
    // With a sketch a long search is cut into steps: the route is `pending` until it is done.
    Route Find(const Pose& from,double x,double y,double z,Kind how,const Game* game=nullptr,double reach=0.,Sketch* sketch=nullptr) const;
    // Nothing stands between these two, and the floor runs on without a ledge or deep water. `spare` is
    // how much room he keeps beside him; without it he only just fits.
    static bool Open(const Game& game,const Waypoint& from,const Waypoint& to,Kind how,double spare=0.);
    bool Afloat(double x,double y) const;    // room for a boat
    static double Footing(double x,double y);        // where he stands who is sent here: the land, or the deck of a station up in the air
private:
    struct Way { int first; float second; bool cut; };      // to which point, how far, and whether a ramp or a ledge lies across it
    struct Node { double x,y,z; std::vector<Way> ways; };
    // Where he comes onto the road, or leaves it: on the piece from a to b, and the way between there and him.
    struct Join { int a=-1,b=-1; double x=0.,y=0.,z=0.,toll=0.; std::vector<Waypoint> leg; };
    struct Knot { double x,y,z; int node; };                // a corner of the way; node -1 is off the road
    void Add(std::vector<Waypoint> line,double width,bool closed=false);
    void Link();
    int Nearest(double x,double y,double within) const;
    std::vector<Join> Joins(const Feeler& feel,const Foothold& at,double within,int most) const;
    double Along(const std::vector<Join>& on,const std::vector<Join>& off,const Pose& from,bool turns,
                 const std::vector<std::pair<int,int>>& shut,std::vector<Knot>& out) const;
    bool ByRoad(const Feeler& feel,const Pose& from,const Foothold& at,const std::vector<Join>& on,const std::vector<Join>& off,double most,std::vector<Knot>& out) const;
    bool Mend(const Feeler& feel,const Foothold& at,std::vector<Knot>& way,std::pair<int,int>& block) const;
    void Straighten(const Feeler& feel,const Foothold& at,std::vector<Knot>& way) const;
    bool ByWater(const Feeler& feel,const Foothold& at,double x,double y,std::vector<Knot>& out) const;
    bool Sail(const Feeler& feel,const Foothold& at,const std::vector<Foothold>& depart,const std::vector<Foothold>& arrive,int start,int end,std::vector<Knot>& out) const;
    bool Clear(double ax,double ay,double bx,double by) const;
    std::vector<Street> roads;
    std::vector<Node> nodes;
    std::vector<int> drive;                  // which net of roads a node belongs to: an island without a bridge has its own
    static constexpr double Cell=60., Edge=7200.;
    static constexpr int Side=240;
    std::vector<std::vector<int>> cells;
    static constexpr double Pool=36.;        // the water is looked at in squares of this size
    static constexpr int Pools=392;
    std::vector<uint8_t> water;
    std::vector<int16_t> lake;               // which water a square belongs to
};

// Keeps the way to one goal up to date while he moves.
class Guide
{
public:
    Route route;
    double left=0.;             // metres still to go
    Waypoint ahead{};           // the point to steer for: always one he can go to in a straight line
    double turn=0.; double turnIn=0.;   // the next corner, in radians, and how far away it is
    bool on=false, there=false;
    void To(double x,double y,double z,double radius) { if(led) Off(); goal={x,y,z}; reach=radius; if(!on) again=0.; on=true; there=false; }
    void Off() { on=false; led=false; route=Route(); far.clear(); left=0.; there=false; index=0; }
    // A line that is known already, like the course of a race: it is not looked for, only followed.
    void Lead(const std::vector<Waypoint>& line,const Game& g);
    bool Led() const { return led; }
    void Step(const Atlas& atlas,const Game& g,double dt);
    size_t Index() const { return index; }
    int Plans() const { return plans; }  // how often it looked for the way
    bool Looking() const { return looking; }
    // Whether `route` is the answer for this goal and this ride, and not still the one before it.
    bool Knows(double x,double y,Kind ride) const { return plans>0 && !looking && kind==ride && std::abs(sought.x-x)+std::abs(sought.y-y)<3.; }
private:
    bool Plan(const Atlas& atlas,const Game& g);
    void Keep(const Game& g,double moved,double dt);
    Waypoint At(double run) const;
    // The nearest point of the line between two distances along it; a point on another floor counts as far away.
    double Closest(const Pose& p,double from,double to,double& run) const;
    Waypoint goal{}, spot{};             // spot: the floor the goal stands on
    double reach=10., again=0., stray=0.;
    size_t index=0;
    Kind kind=Kind::Walk;
    bool wet=false, gliding=false, led=false;
    std::vector<double> far;             // how far along the line each of its points lies
    double along=0., off=0.;             // how far along it he is, and how far beside it
    double peek=0., sight=1.e9, age=0., patience=2.2;
    bool hidden=false;                   // something stands between him and the way
    Pose was, planned;                   // where he was last time, and at the last plan
    int plans=0;
    std::shared_ptr<Atlas::Sketch> sketch;   // the way he is still looking for
    Kind wanted=Kind::Walk;
    bool looking=false, known=false;     // known: the sketch is about this goal and this ride
    Waypoint sought{};                   // the goal it looked for last
    double held=0.;                      // how long the sketch has known it
};
}
