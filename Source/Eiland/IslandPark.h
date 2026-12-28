#pragma once
// The fair, and everything in it that he can ride: De Draak (IslandCoaster.h), the carousel, the swings, the drop tower, the
// swinging ship and the bumper cars. E gets him in and E gets him out; the button that helps him out of trouble always sets him
// down beside the ride. Nobody is ever hurt, nothing here can keep him. Plain arithmetic; the pictures are in IslandParkShow.cpp.
#include "IslandCoaster.h"
#include "IslandSites.h"
#include "IslandTreats.h"
#include "IslandFlume.h"
#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;

// A place to sit, in the world: under his hips, and which way he is turned, all the way round.
struct Perched { double x,y,z, fx,fy,fz, ux,uy,uz; };

struct Bumper {
    double x=0.,y=0.,yaw=0.,vx=0.,vy=0.,spin=0.;
    double wheel=0.;                     // where its front wheel points
    double spark=0.,laugh=0.;            // seconds that it still does so
    double aimX=0.,aimY=0.,think=0.,back=0.;
};

struct Park
{
    enum Ride : uint8_t { None, Draak, Horses, Swings, Tower, Ship, Bumpers, Wheel, Logs, Rides };
    // ---- Where everything stands. Tools/park/build.py and IslandPark.inl use the same numbers.
    static constexpr double Ground=3.;
    static constexpr double GateX=at::KX(-601.),GateY=at::KY(67.);
    static constexpr double HorseX=at::KX(-601.),HorseY=at::KY(99.),HorseR=5.9,HorseIn=4.1; static constexpr int HorsesOut=10,HorsesAll=18;
    static constexpr double SwingX=at::KX(-659.),SwingY=at::KY(79.),SwingTop=11.6,SwingDrop=4.45,SwingR=5.2,SwingL=6.6; static constexpr int SwingSeats=16;
    static constexpr double TowerX=at::KX(-570.),TowerY=at::KY(122.),TowerR=2.35,TowerHigh=41.; static constexpr int TowerSeats=12;
    static constexpr double ShipX=at::KX(-659.),ShipY=at::KY(117.),ShipPivot=10.3,ShipArm=8.6; static constexpr int ShipRows=6;
    static constexpr double RinkX=at::KX(-566.),RinkY=at::KY(85.),RinkL=12.6,RinkW=8.;      // half the floor
    static constexpr double WheelX=at::KX(-634.),WheelY=at::KY(97.),WheelHub=25.5,WheelR=21.; static constexpr int Cabins=12;
    static constexpr double StageX=at::KX(-633.),StageY=at::KY(74.);        // the middle of the front of the stage; the public stands at +y
    static constexpr int BumperCount=9;
    static constexpr double BumperR=.98;
    static constexpr double DeckY0=at::KY(139.4),DeckY1=at::KY(144.55),DeckX0=at::KX(-625.),DeckX1=at::KX(-597.);       // the platform of De Draak

    Coaster dragon;
    Flume stream;                        // the log ride
    Treats treats;                       // the counters: balloons, sweets and the cans
    Ride on=None;
    int seat=0,train=0;                  // which place, and in De Draak which train
    double clock=0.;                     // since he sat down
    double cheer=0.;                     // his arms are up for this long
    bool leaving=false;                  // he asked to get out: the ride brings him down first
    double angle[Rides]={},rate[Rides]={};      // how far the ride has turned and how fast. The ship: angle is how far it hangs over
    double phase=0.,sway=.9,pump=0.;            // of the ship: where in its swing, and how wide that is
    double fling=0.;                     // of the swings: how far the chains hang out
    double hoist=1.;                     // and how far its crown has climbed the mast: down where they get on, up where they fly
    double Crown() const { return Ground+SwingTop-SwingDrop*(1.-hoist*hoist*(3.-2.*hoist)); }
    double high=0.,sink=0.,stage=0.;     // of the tower: metres up, its speed, seconds in this part
    enum Lift : uint8_t { Down, Up, Top, Fall, Bob } lift=Down;
    std::array<Bumper,BumperCount> cars;
    Ride called=None;                    // he stands at this ride: it stops and waits for him

    // ---- With friends (IslandSpelKermis.cpp): what each of them does at the fair, as he says so himself. Alone there is nobody here, and
    // everything is as it always was. A ride waits a moment for a friend who comes running, he sits beside him, and it is one ride.
    struct Mate {
        bool here=false;                 // he is at the fair, or on one of its rides
        Ride on=None,at=None,asks=None;  // in which he sits, at which one he stands, and into which he wants while it goes round
        int seat=0,train=0; bool leaving=false,more=false;
        bool still=false,learns=false;   // he looks at a menu; and he has only just come and does not know yet how far the rides are
        double since=0.,cheer=0.;        // seconds that he sits; and his arms are up for this long
    };
    static constexpr int Mates=8;
    std::array<Mate,Mates> mates{};
    int self=-1;                         // his own number, or -1
    Ride asks=None;                      // he wants into this one: it comes to rest first, and then he is in
    bool more=false;                     // once more!
    bool coming=false;                   // somebody comes running for the ride he sits in
    static constexpr double Patience=8.; // seconds that a ride waits for him
    struct Berth { double waited=0.,runs=0.,stood=0.; bool away=false,wants=false; };      // a ride, one of the two trains, or a log: how long it waited, that it waits no more, since when it goes, and that somebody wants it to go
    std::array<Berth,size_t(Rides)+2+Flume::Logs> berths{};
    static size_t Dock(Ride ride,int train_) { return ride==Draak?size_t(Rides)+size_t(train_&1):ride==Logs?size_t(Rides)+2+size_t(train_%Flume::Logs):size_t(ride); }
    static bool Trains(Ride ride) { return ride==Draak || ride==Logs; }
    int Riders(Ride ride,int which=-1) const;                      // how many of them sit in it: he and his friends (`which`: in this train or log)
    bool With(Ride ride,int which=-1) const;                       // a friend sits in it
    bool Mated(Ride ride,int which) const;                         // a friend sits on this place (numbered as in Place)
    int MatePlace(int who) const;                                  // on which place, in the same numbers
    double Youngest(Ride ride,int which=-1) const;                 // since the last one of them sat down
    int Buddy() const;                                             // the friend who sits nearest to him in the same ride, or -1
    int Beside(Ride ride,int seat_,bool people=false) const;       // the free place next to this one. `people`: free of children as well
    double Waits() const;                                          // how long the ride he sits in still waits for a friend; 0: it does not
    bool Rests(Ride ride) const;                                   // so still that somebody can get in
    int togethers=0,leaps=0,finals=0,calls=0;    // counters: both have their arms up; he got out while the other stays, and sails down; a ride for two is over (and begins again)
    static constexpr double Lasts=95.;   // seconds that a ride goes round for two before it comes to rest by itself: confetti, and once more
    // The bumper cars: whose is which, and the bumps that travel.
    int Owner(int car) const;                                      // his own: Mates; a friend: his number; -1: a child of the town
    struct Knock { int who=-1,car=0; double vx=0.,vy=0.,spin=0.,hard=0.,x=0.,y=0.; };
    std::vector<Knock> knocks;                                     // to be told
    struct Follows { double x=0.,y=0.,yaw=0.,vx=0.,vy=0.,spin=0.,wheel=0.,age=9.,loose=0.,struck=9.,felt=9.; };      // where a car of somebody else really is; felt: since the last bump of him and that friend
    std::array<Follows,size_t(BumperCount)> far{};
    int bops=0; double bopX=0.,bopY=0.,bopHard=0.; int bopped=-1;  // he and a friend, against each other
    void Knocked(const Knock& k);                                  // a friend says that he drove into him
    double rink=0.; int rounds=0;                                  // seconds in this round on the floor, and how many there were: with friends it ends with a bell, and starts again
    static constexpr double RinkRound=110.,RinkRest=6.;
    bool RinkRests() const { return rink>RinkRound; }
    // One of them decides for all: the lowest number that is there. The others correct towards what he says.
    bool leads=true;
    void Alone();
    void Hears(Game& g);
    void Tells(Game& g);
    void Paused(Game& g);                // he looks at a menu
    bool learns=false;                   // he has only just come (back): first he takes over how far everything is, then he may decide
    // ---- Counters: a new value is a new sound or picture.
    int boards=0,offs=0,cheers=0,bangs=0,falls=0,bells=0,hoots=0;
    double bangX=0.,bangY=0.,bangHard=0.; bool bangHis=false;
    double ridden[Rides]={};             // seconds he spent on each, for the tests

    Park();
    bool Busy() const { return on!=None; }
    Ride Near(const Game& g) const;      // what E would get him into, standing where he stands
    bool Use(Game& g);                   // the E key: true when it was for a ride
    bool Asks() const;                   // E does something for him now: he can get out
    void Step(Game& g,const Control& c,double dt);
    void Drop(Game& g);                  // out at once, beside the ride
    void Off();                          // he is somewhere else already
    Perched Seat() const { return Place(on,seat); }
    Perched Place(Ride ride,int which) const;
    bool Taken(Ride ride,int which) const;                       // somebody else sits there
    Pose Gate(Ride ride) const;          // where he gets on and off
    double Pace() const;                 // how fast he goes, m/s
    static const char* Name(Ride ride);
private:
    void Carry(Game& g);
    void Bump(double dt,const Control* his);
    void Board(Game& g,Ride to);
    void Leap(Game& g);                  // out in the middle of it, while a friend stays in: from high up under his parachute
    bool Comes(const Game& g,Ride ride) const;
    bool Company() const;
    void Docks(const Game& g,double dt);
    bool Still(Ride ride) const;         // it stands for somebody: it waits, somebody has just sat down, or wants in or out
    bool Everybody(Ride ride) const;     // who is in it wants out
    int First(Ride ride,int which=-1) const;                       // the place of the lowest number that sits in it, or -1
    bool Crowd(Ride ride,int which) const;                         // there a child of the town sits on other days
    bool Calls(Ride ride) const;         // nobody is in it, and somebody stands before it
    int Platform() const;                // the train that he can step into
    // What the one who decides says of the rides: numbers that run, and what they do.
    static constexpr int Runs=32,Does=6;
    struct Moment { double at=0.; std::array<double,size_t(Runs)> v{}; std::array<uint8_t,size_t(Does)> d{}; };
    Moment Now(double at) const;
    void Set(const Moment& m,bool all);
    void Follow(Game& g,double dt);
    struct Then { Moment m; std::array<double,size_t(Runs)> given{}; };
    Moment said; std::deque<Then> past; std::array<double,size_t(Runs)> gap{},given{}; std::array<int,size_t(Does)> apart{};
    double local=0.,lastSaid=-9.; bool follows=false,bothUp=false; std::array<int,size_t(Mates)> hadOn{}; std::string told,spoke; bool up1=false; double learning=0.,heardAt=-9.;
    unsigned dice=20261221u;
    double Rand() { dice=dice*1664525u+1013904223u; return (dice>>8)*(1./16777216.); }
};

// The picture while he is on a ride: from behind him, along with the ride. The mouse looks round, and lets go again.
struct ParkView
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,fov=78.;
    double lookX=0.,lookY=0.,still=9.,zoom=1.;
    // `dx`, `dy`: what his hand did, in radians. `fresh`: the first picture on this ride.
    void Step(const Park& p,double dx,double dy,int wheel,double dt,bool fresh);
    double both=0.;                      // 0 to 1: the picture shows the two of them, because a friend sits beside him
private:
    double front=0.;                     // how far it is round to the front, where their faces are
    int was=-1;                          // the place of that friend, also just after he got out: from there the picture goes back
    double glideZ=0.,glideV=0.,aimZ=0.,aimV=0.;                      // behind a log: it goes over the edge more softly than he does
    double turned=0.,swing=0.,midX=0.,midY=0.,goX=0.,goY=0.;        // behind a bumper car
};
}
