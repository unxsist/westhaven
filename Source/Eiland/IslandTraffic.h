#pragma once

#include "IslandCityPlan.h"
#include "IslandSim.h"
#include <cstdint>
#include <utility>

namespace island
{
// The busy roads keep running outside the camera's view. The renderer attaches
// models to nearby drivers, never using a respawn timer or wrapping an open road.
enum class Body : uint8_t { Sedan, Coupe, Crossover, Van, Cab, Bus, Count };
enum class Signal : uint8_t { Stop, Amber, Go };
Signal TrafficLight(double x,double y,bool eastWest,double clock);
// What a driver makes of the player.
enum class Mood : uint8_t { Calm, Waits, MakesRoom, GoesRound };

struct Driver
{
    Pose p;
    Body type=Body::Sedan;
    int paint=0;
    double wheels=0.,steer=0.,brake=0.,indicate=0.;
    bool highway=false;
    bool loose=false;   // knocked out of its lane: IslandCrash moves it
    // For the eye and the ear. Add `lean` to the bank and `dive` to the pitch of the body only,
    // the wheels stay on the road. Both have the signs of Pose: nose up and right side down.
    // `heave` is how far the body is up or down on its springs, in metres.
    double lean=0.,dive=0.,heave=0.;
    double honk=0.;     // seconds of horn still to come: a new blast each time it leaves zero
    double flash=0.;    // 1 while it flashes its headlights at him
    double waiting=0.;  // seconds it has been standing because of him
    Mood mood=Mood::Calm;
};

// A road to join to the network. Where it ends near another road, or crosses one at the same
// height, there will be a junction. Any other end is a dead end, where cars turn round.
struct RoadPlan
{
    enum Rise : uint8_t { Flat, Land, Own, Laid };
    std::vector<Waypoint> line;   // the middle of the road, from one end to the other
    double speed=15.;             // on a straight piece
    double gap=110.;              // metres of lane for each car
    double offset=2.9,half=5.5;   // the lane beside the middle, and half the width of the asphalt
    Rise rise=Land;               // its height: Ground, Surface(), the z of the points, or that of one of CountryRoads() with its asphalt
    int way=-1;                   // and which one that is
    int rank=1;                   // who goes first on a crossing: 1 street, 2 avenue, 3 boulevard
    bool coach=false;             // wide enough for a bus
    double outer=0.;              // a second lane each way, this far from the middle
    double soft=5.;               // rounds off sharp corners, in metres
    double crust=-1.;             // how far the asphalt lies above the land; below zero: what is usual for such a road
};

// A directed graph of lanes. Junctions hold a connector for every turn that can be made, and
// know which of those get in each other's way. Every driver picks his own route through it.
class RoadNetwork
{
public:
    void Build();
    // Add a road of your own. Call it before Build(), which keeps these roads every time.
    void AddRoad(RoadPlan plan) { added.push_back(std::move(plan)); }
    void Step(double dt,const Pose& player,bool onFoot,bool horn);
    const std::vector<Driver>& Cars() const { return cars; }
    double Clock() const { return clock; }
    double MinimumGap() const;
    // A car that is hit leaves its lane, and the ones behind it follow the next one.
    Driver& Car(int i) { return cars[i]; }
    void Leave(int car);
    // Drive back into the lane from where it stands. False while there is no room.
    bool Return(int car);
    // Back on the road somewhere out of sight.
    void Respawn(int car,const Pose& away);
    // The streets of a city are closed for a race: 0 the old city, 1 the new one, -1 none. Who drives there is gone at once, who wants to
    // go in waits at the gate, and afterwards everybody comes back where he does not see it.
    void Close(int city);
    int Closed() const { return shut; }
    // A light tap: it rolls on, or swerves a little inside its lane.
    void Nudge(int car,double along,double aside);
    static double HalfLength(Body type);
    static double HalfWidth(Body type);
    std::vector<Pose> hazards;   // whatever stands on the road, for the others to drive around
    // What he built himself, with its own size. Loose things they push aside when they have waited long enough; for
    // what stands fast they turn round and go another way.
    struct Lump { Pose at; double halfL=.5,halfW=.5; bool loose=false; };
    std::vector<Lump> built;
    bool Touches(const Pose& at,double halfL,double halfW) const;   // does it stand on a road?
    int Turned() const { return abouts; }                           // how many turned round for it, for the tests
    // Level crossings of the railway: while a gate is shut every car stops in front of its barriers.
    // Give them before Build(); `yaw` is the way the rails run, `half` half the width of the road.
    struct Gate { double x=0.,y=0.,yaw=0.,half=7.; bool shut=false; };
    std::vector<Gate> gates;
    // People on a zebra crossing: whoever comes stops in front of it until they are over. Set before every step (IslandBurgers); `yaw` is along
    // the street, `half` half its asphalt.
    struct Stripe { double x=0.,y=0.,yaw=0.,half=5.6; };
    std::vector<Stripe> stripes;
    // A roundabout: the junction in this place has an island of so many metres in its middle, and everybody goes round it.
    struct Round { double x=0.,y=0.,island=11.; };
    std::vector<Round> rounds;
    int GateLanes() const { return int(bars.size()); }   // the lanes and turns that cross a gate
    bool lookout=false;          // he is on a timed run: every driver waits for him at a crossing
    // Two games on one road (IslandTrafficSamen.cpp; IslandSamenVerkeer.h carries it): friends, for whom everybody brakes as well; what the
    // traffic lights add to the clock, so they show the same in both; and cars that think in the other game and here only drive along.
    struct Other { Pose p; double halfL=.3,halfW=.3; bool foot=false; };
    std::vector<Other> others;
    double lamps=0.;
    bool afoot=true;                                           // he walks or drives here himself; false: he sits beside the one who leads
    struct Place { int path=-1,next=-1; double s=0.,speed=0.,e=0.,slope=0.; bool honks=false,winks=false; };
    bool Tells(int car,Place& at) const;                       // where it is in its lane, for the other game; false: it is not in one
    bool Stands(const Place& at,Pose& where) const;            // where that is in the world; false: that place is not on these roads
    bool Heeds(int car,const Place& at,double late,bool leaps); // from now on it goes along with the one over there, which was at that place `late` seconds ago; `leaps`: nobody would see it if it came from elsewhere
    int inWay=-1;                                              // who stood where it had to come (Heeds said no), or -1
    bool Guided(int car) const { return size_t(car)<guests.size() && guests[size_t(car)].until>clock; }
    void Frees(int car);                                       // it thinks for itself again
    bool Steers(int car) const { return states[size_t(car)].back>0.; }      // on its way back into its lane
    bool Lands(int car,const Place& at);                       // whoever was knocked over there is in his lane again
    bool Slips(int car,double speed);                          // the same, when only its place in the world is known
    int Turn(int path,int nth) const;                          // the nth way on at the end of a lane, or -1
    int Nth(int path,int next) const;
    void Away(int car,double x,double y,double least);         // to somewhere at least that far from there
    uint32_t Stamp() const;                                    // the same roads and the same cars give the same number
    double rideLength=4.9,rideWidth=2.1;   // what he drives, if the game cares to tell
    // For the tests and for maps: how the network is put together, and where a car is in it.
    struct Route { int road=-1,junction=-1,turn=0; bool wide=false,lamps=false,eastWest=false; double still=0.; };
    Route Where(int car) const;
    int Roads() const { return roadCount; }
    int Junctions() const { return int(nodes.size()); }
    // The roads as they lie, for whoever draws them: the line down the middle, half the width, the second lane, the rank.
    struct Laid { std::vector<Waypoint> line; double half=5.5,outer=0.; int rank=1; };
    std::vector<Laid> Lines() const;
    // Where they meet, with the island of a roundabout (its radius, 0 when there is none), and the lanes that turn there.
    struct Meeting { double x=0.,y=0.; bool lamps=false; double island=0.; };
    std::vector<Meeting> Meetings() const;
    std::vector<std::vector<Waypoint>> Turns() const;
private:
    struct Point { float x,y,z,yaw,pitch,speed,bend; };
    struct Spot { double x,y,z,yaw,pitch,speed,bend; };
    // Where two connectors get in each other's way: from here to there on mine, and on the other.
    // Once for two cars, and once for when one of them is a bus.
    // `along`: on a roundabout they share a piece of the ring and go the same way there, so the second one only has to follow.
    struct Zone { float from=1e9f,until=-1.f,enter=1e9f,leave=-1.f; bool along=false; };
    struct Clash { int other; Zone zone[2]; };
    // A lane between two junctions, or a connector from one lane to the next through a junction.
    struct Path {
        int first=0,count=0;             // its points, evenly spaced
        double length=0.,step=1.;
        double x0=0.,x1=0.,y0=0.,y1=0.;
        int node=-1;                     // a connector lies in this junction, a lane ends there
        int from=-1,into=-1;             // connector: the lanes on both sides
        int ways=-1,choices=0;           // lane: the connectors at its end
        int beside=-1,side=0,facing=-1;  // lane: the next lane and where it lies, and the oncoming one
        double offset=0.,right=0.,left=0.; // lane: distance to the middle, and room to swerve
        double want=0.;                  // cars it should have
        double share=0.;                 // connector: the part of the cars of its lane that takes it
        double filled=0.;                // metres its cars would need if they stood in a queue
        double booked=0.;                // and metres promised to cars that are on their way to it
        double halt=0.,asks=0.,calm=0.;  // lane: who comes here waits before the first until the second, so that somebody from the other side gets past what stands in his way; and not again before the third
        int head=-1,tail=-1,busy=0,astray=0;
        int road=-1,turn=0,rank=1,yield=0;
        bool eastWest=false,wide=false,coach=false;
        int city=-1;                     // the city with a plan it lies in: 0 the old one, 1 the new one
        std::vector<Clash> clashes;
    };
    struct Node {
        double x=0.,y=0.;
        bool lamps=false;
        int top=0;                       // the right of way of the biggest road here
        double open=0.,calm=0.;          // who waits may push in until the first, and not again before the second
        std::vector<int> inside;         // cars with permission to cross, oldest first
        int claim=-1;                    // who waited too long for something in the way has it next,
        double until=0.;                 // until then
    };
    struct State {
        int path=-1,next=-1,conn=-1;     // the connector it will take, and the one it may take
        int ahead=-1,behind=-1;          // its neighbours on the same path
        double s=0.,acc=0.,room=0.;
        double e=0.,slope=0.,bow=0.,goal=0.;   // sideways in the lane: offset, slope, curvature, wish
        double pace=1.,headway=1.3,pull=1.8,ease=2.2,react=.5,patience=8.,phase=0.;   // his character
        double trip=0.,still=0.,ready=0.,asked=-1.,since=0.,booked=0.,tried=0.;
        double thought=0.,moved=0.;
        double mind=0.,blink=0.;         // lane changes: when to think about one, and the time until it goes
        int shift=0;
        double courtesy=0.,stand=0.,quiet=0.,wink=0.,reverse=0.,backed=0.;
        double squeezes=-1.;   // until then he turns the wheel as far as it goes: he stood too long with no room to back up
        Sway sprung;                     // the body on its springs
        double height=0.;                // where the road was in the last step, for the bumps in it
        double wasX=0.,wasY=0.;          // where it was, for the wheels of a car that is pushed
        Pose start{};                    // while it drives back to its lane: where it came from
        double back=0.;                  // and the seconds that still takes
        uint32_t order=0;
        uint8_t tier=1;                  // how closely he is followed: 0 every step, 2 far away
        bool able=false,waits=false,over=false,strays=false,jam=false,shut=false,shy=false,tight=false;
        double extra=0.;                 // he did not fit past something: next time he takes it wider
        double hold=0.;                  // he backed up for somebody, and stays there until this moment
        bool wall=false;                 // something stands on the crossing, right in his way
        bool wide=false;                 // he goes a long way round something on a crossing, alone
        double shove=0.,stuck=0.;        // until when he pushes on through what the player built, and how long it has kept him
        bool about=false;                // he is going to turn round for it
    };
    // Something in the way: the player, a wreck, a parked car.
    struct Thing { double x,y,z,yaw,vx,vy,halfL,halfW; bool him,foot,level; int made=0; };     // made: he built it, 1 fast, 2 loose
    struct Scene {
        Pose last{};
        double held=0.,way=0.,pace=0.,gain=0.,reach=0.,quiet=0.;
        bool siren=false,horn=false,keen=false,rush=false,opening=false,foot=false;
        int landed=0;      // steps since he was set down somewhere else, counted down
    };
    struct Wish { double limit,acc; bool sudden,hurry; };

    void Town(int town);         // the streets of one of the towns (IslandCityPlan.h)
    void Country();
    void Weave();
    void Balance();
    void Populate();
    int Lay(const std::vector<Waypoint>& raw,bool given,double step,double limit,double grip,const double* ends);
    Spot At(const Path& p,double s) const;
    bool Along(int car,double d,Spot& out) const;
    const Zone* Between(int mine,int me,int other,int him) const;
    double Progress(int car) const;
    double Breadth(int car) const;
    double Arrival(int car,const Zone& k) const;

    void Tick(double dt,const Pose& player,bool onFoot,bool horn);
    void Look(const Pose& player,bool onFoot,bool horn,double dt);
    void Think(int car,double dt);
    void Mind(int car,double dt,Wish& wish);
    void Mirror(int car,double along,double side,double speed,double need,Wish& wish,double& goal);
    void Cross(int car,const Thing& him,Wish& wish,bool& stopped);
    void Change(int car,double dt,const Wish& wish);
    void Move(int car,double dt);
    void Show(int car,double dt,double travel);
    double Follow(int car,double limit,double gap,double lead,double rest) const;
    bool May(int car);
    bool First(int other,int me) const;
    bool Pushes(const State& s,const Node& node) const;
    bool Safe(int car) const;
    double Abreast(const Path& p,double s,const Path& q) const;
    bool Clear(int car,double stretch) const;
    bool Blocked(int car,int way) const;
    double Free(const Path& lane,int car) const;
    bool Alone(int car) const;
    double Behind(int car,int& who) const;
    void Grant(int car);
    void Release(int car);
    int Choose(int car,int avoid=-1);
    void Link(int car,int path,double s);
    void Unlink(int car);
    bool Insert(int car,int path,double s);
    bool Room(int car,int path,double s) const;
    void About(int car);
    void Empty(const Pose& player);
    struct Guest { double until=0.; Place at; bool held=false; };                // empty as long as nobody leads him
    std::vector<Guest> guests;
    void Guide(int car,double dt);
    bool Before(int car) const;                                // is he right in front of it?
    std::vector<int> lone;                                      // while others are led: who near him is not, or is held up by one of those, so whoever is led has to mind them
    double Clear(int car) const;                               // how many metres are free before it, of those
    void Rolls(Place& at,double far) const;
    bool Reach(int car,const Place& at,double& gap,int& way) const;
    bool Puts(int car,const Place& at,bool steers);

    std::vector<RoadPlan> added,plans;
    std::vector<Point> points;
    std::vector<Path> paths;
    struct Bar { int path,gate; double along; };   // where a lane or a turn crosses the rails
    std::vector<Bar> bars;
    void Bars();
    void Barriers(int car,double half,Wish& wish) const;
    struct Halt { double x=0.,y=0.; std::vector<Bar> bars; bool shut=false; };       // where the lanes cross a zebra: looked up once
    std::vector<Halt> halts;
    void Stripes();
    void Yield(int car,double half,Wish& wish) const;
    std::vector<Node> nodes;
    std::vector<Driver> cars;
    std::vector<State> states;
    std::vector<Thing> things;
    std::vector<int> due,adrift;        // who thinks in this step, and who is loose
    Scene scene;
    uint32_t seed=1,frame=0,ticket=0;
    int roadCount=0,abouts=0,shut=-1;
    std::vector<int> elsewhere;              // cars that are gone while their city is closed
    double clock=0.;
    double Random();
};

// The player can fly across both cities. Keep stable slots near the camera,
// including the visible stretch of highway, without animating 2,000 detailed cars.
struct VehicleSlot {
    Body type;
    int driver=-1;
};
class TrafficView {
public:
    TrafficView();
    void Focus(const std::vector<Driver>& cars,const Pose& listener);
    const std::vector<VehicleSlot>& Slots() const { return slots; }
private:
    std::vector<VehicleSlot> slots;
    std::vector<int> owners;
};
Pose JumpPartner(int index,double seconds);
struct PaceGroup {
    Run course=Free;
    Pose racers[2];
    double along[2]{}, speed[2]{};
    bool leading=false;
    void Step(const Game& game,double dt);
};
enum class Vessel : uint8_t { Runabout, Sailing, Yacht, Ferry };
struct SailingRoute {
    Vessel model;
    int colour;
    double size;
    Pose pose;
};
enum class Airframe : uint8_t { Trainer, Jet, Amphibian, Balloon };
struct Flyby {
    Airframe model;
    int colour;
    double size;
    Pose pose;
    bool smoke;
};

// Regattas are choreographed in navigable water. Aircraft are on continuous
// banked flight paths. These functions are also driven by the headless tests.
constexpr int CanalBoat=66,HarbourBoat=68;      // two sail up and down the canal of the old town, and two through the new city
constexpr int SeaCount=70;
constexpr int AirCount=29;
SailingRoute SeaTraffic(int index,double seconds);
Flyby AirTraffic(int index,double seconds);
}

