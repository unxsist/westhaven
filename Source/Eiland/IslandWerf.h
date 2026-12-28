#pragma once

// The working places: what drives, taxies, lifts and flies on the airfield and in the ports, and what he can do with it. Everything follows a clock
// that is the same on every PC (the time of the world outside), so two who play together see the same plane at the same place without a message;
// only what somebody does himself is told (`told`, `Hear`). Whatever drives sees him, his ride, his friends and what he left standing: it brakes, waits,
// toots, and makes up for the time later. He can step onto carts and containers and ride along. Nobody can be kept here: E always lets him off.
// No engine types. The pictures are in IslandWerfShow.cpp, the places in IslandWerfVeld.inl and IslandWerfKade.inl.
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "IslandSloop.h"
#include "IslandVangst.h"
#include "IslandRedding.h"
#include "IslandJachten.h"
#include "IslandZwaai.h"
#include "IslandToren.h"
#include "IslandRoei.h"
#include "IslandSchijn.h"
#include "IslandAarde.h"
#include "IslandWindhal.h"
#include "IslandPendel.h"
#include "IslandVeer.h"

namespace island
{
class Game;
struct Control;
struct Pose;

namespace werf
{
struct V { double x=0.,y=0.,z=0.; };
struct At { double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.; };
double Turned(double a);                                        // between -PI and PI
double Glad(double t);                                          // 0 to 1, soft at both ends

// A way of straight lines with round corners, and where one is on it.
struct Way
{
    std::vector<V> p; std::vector<double> far; bool loop=false;
    void Set(const std::vector<V>& corners,double round,bool closed);
    void Trace(const std::vector<V>& points);                    // a closed way through exactly these points
    double Long() const { return far.empty()?0.:far.back(); }
    At On(double s) const;
};
// When one is where: s for every tenth of a second, for one round.
struct Table
{
    std::vector<double> s; double step=.1,round=1.;
    double S(double t) const; double Pace(double t) const;
};
struct Halt { double s,rest; };

enum class What : uint8_t { Train, Tank, Truck, Straddle, Fork, Pendel, Veer, Spook };
// The size of each: from its middle to its front and its back, half its width, its height, and the floor one can stand on (0: none).
struct Shape { double front,back,half,tall,deck; };
const Shape& Of(What w);

struct Rider
{
    What what=What::Train; Way way; Table when; std::vector<Halt> halts;
    double phase=0.,s=0.,v=0.,top=4.; int wagons=0; double gap=0.;     // what it pulls, and how far each is behind the one before
    double blocked=0.,toot=0.,look=0.; bool load=false,shoves=false; int colour=0;     // shoves: it pushes aside what was left in its way
    int lap=0,cargo=0; double hold=0.,room=1.e9;                                          // how often it went round; how high it holds what it carries, 0 to 1
    At Pose(int wagon=0) const;
};
void Plan(Rider& r,double round,double up=1.4,double down=1.8);      // its table of times: gently off, gently to a stop, slower in a bend
}

struct Werf
{
    using V=werf::V; using At=werf::At;
    enum class Say : uint8_t { Toot, Brake, Beep, Bridge, Door, Engine, Touch, Gate, Clank, Grab, Set, Lift, Splash, Cheer, Ding, Roll, Wave, Scan, Steps, Chute };
    struct Event { Say what=Say::Toot; double x=0.,y=0.,z=0.,size=1.; int who=-1; };
    std::array<Event,32> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int who=-1) { ring[size_t(events&31)]={what,x,y,z,size,who}; ++events; }

    // What he did that his friends must see too, and what they did.
    struct Note { int kind=0,which=0; double a=0.,b=0.,c=0.,d=0.; };
    enum Kind_ : int { JetAway=1, Hoist=2, Wand=3 };
    std::vector<Note> told,heard; void Hear(const Note& n);               // `heard`: what is for the rocket and the station waits for the next step
    static bool Newest(int kind) { return kind==Hoist || kind==Wand || kind==Roei::Sails || kind==Schijn::Aims; }      // of these only the last one counts; every other must arrive, once and in order

    double clock=0.;                                                    // seconds of the world outside; whoever draws sets it, the tests let it run
    bool outside=false;                                                 // `clock` is set from outside
    std::vector<V> others;                                              // his friends in the world
    bool ready=false;
    void Settle(const Game& g);                                         // lays the ways, once

    // ---- The airfield.
    struct Jet
    {
        enum Leg : uint8_t { Stand, Push, Out, Up, Round, Down, In };
        werf::Way way; werf::Table when;                                 // from the taxiway into the air, round the island and back to the stand
        werf::Way push,loop; double pushLong=0.,standFor=100.,pushFor=24.,loopS=-1.,lift=0.,touch=0.,stop=0.;
        double shift=0.;                                                // how far this jet runs ahead of the clock
        double lag=0.,over=0.,join=0.,loopV=62.; bool again=false;                        // somebody stood on the runway: it goes round once more
        double t=0.,s=0.,v=0.; Leg leg=Stand; At at;
        double bridge=1.,door=1.,wheels=1.,fan=0.,steer=0.,sway=0.,tilt=0.,rolls=0.,gone=0.;
    } jet;
    static constexpr double JetRound=300.,StandX=at::VX(496.57),StandY=at::VY(-57.3),TurnX=at::VX(572.),LineY=at::VY(0.);      // TurnX: where the taxiway meets the runway
    static constexpr double CabinFloor=2.40;
    At InJet(double x,double y,double z) const;                         // a place in the plane, in the world
    double Until(double s) const;
    double Left() const;                                                // seconds before it leaves
    std::vector<werf::Rider> riders;
    At Tug() const; At Loader() const; double Loads() const;            // what works beside it: the pushback, the belt loader and how far that is against the hull

    // ---- Riding along in the plane: at a window, or in front with the wheel in his hands.
    enum Ride : uint8_t { None, Window, Cockpit, Crane, Cannon, Scooped, Plons, Eend, Zoef, Draak, Beam, Earth, Blown };      // Scooped: he hangs in the net above the sea; Plons: in the lifeboat of the oil rig; Eend: in the duck that goes through the wash; Zoef: in the little plane; Draak: on the bench of the dragon boat; Beam: behind one of the great lamps
    Ride on=None; int side=-1; double since=0.; int trips=0;
    bool Busy() const { return on!=None; }
    struct Seat { double x,y,z,fx,fy,fz,ux,uy,uz; };
    Seat Sits() const;
    enum class Offer : uint8_t { Nothing, Board, Off, Jump, Crane, Wand, Lever, Flat, Pipe, Cannon, Winch, Boat, Valve, Sail, Strike, Duck, Foam, Zoef, Row, Shine, Drill, Hole, Swap, Wheel, Float };
    Offer Near(const Game& g) const;
    bool Use(Game& g);
    void Drop(Game& g);
    void Off() { on=None; }

    // ---- The scales beside the hall, and the scanner.
    double weight=0.,pointer=0.,swing=0.; double scan=0.; bool scanning=false;
    static constexpr double ScaleX=at::VX(398.),ScaleY=at::VY(-44.);

    // ---- The port: a crane that he can work himself. Trolley, height, along the quay; what hangs in it.
    struct Box { double x=0.,y=0.,z=0.,yaw=0.; int colour=0; bool held=false; double vz=0.; };
    std::vector<Box> boxes;
    struct Hoister { double along=0.,out=20.,high=20.,va=0.,vo=0.,vh=0.; int holds=-1,work=0; double wait=0.,swayX=0.,swayY=0.,sx=0.,sy=0.; bool mine=false; double idle=99.;
        double toA=0.,toO=20.,toH=20.,fastA=0.,fastO=0.,fastH=0.,saidA=0.,saidO=0.,saidH=0.,told=9.; bool guest=false; int had=-1; double offX=0.,offY=0.,offZ=0.; } hoist;      // while a friend works it: where it is there and how fast it goes; guest: somebody stands on the box in it
    // The cranes that work by themselves, every one its own round.
    struct Lifter { double y=0.,phase=0.,out=0.,high=0.; bool holds=false; int colour=0,round=0; };
    std::array<Lifter,2> lifters;
    // The box that the carrier on high legs moves from one row to the other and back: true while it hangs in it.
    bool Carries(const werf::Rider& r,At& box) const;
    int HoldColour(int crane) const;
    double Rises(int crane) const;                                       // the next box in the hold comes up from below: its floor above the sea
    static constexpr double LorryBed=4.15,HallY=-19.,ShipX=-13.,ShipDeck=4.5,HoldFloor=.2;      // seen from the edge and the middle of the port
    double glance=0.; int inside=-1;                                     // the hall that looks through things: 1 a lorry, 2 he on foot, 3 he in a ride; which picture
    static constexpr double CraneDoorX=20.6,CraneDoorY=8.;
    double Beside(double x) const;                                       // the nearest place over which a box may be let down
    static constexpr double HoistRound=64.;

    Sloop sloop;                                                         // the Boemterrein
    Vangst vangst;                                                       // the net at the end of the pier
    Redding redding;                                                     // the lifeboat and the flame of the oil rig
    Jachten jachten;                                                     // the marina: sails, the little boats, the duck and its wash
    Zwaai zwaai;                                                         // the little plane that does what his arms say
    Roei roei;                                                           // the dragon boat at the pier, and the bells in the bay
    Schijn schijn;                                                       // the great lamps and their pictures on the clouds
    Windhal wind;                                                        // the hangar where he lies on the wind, and is blown out of the roof
    Aarde aarde;                                                         // the drill on the oil rig, and the hole right through the earth
    Pendel pendel;                                                       // the little train of the airport and its crossings
    Toren toren;                                                         // the control tower: the gate of water, and what flies past the glass

    // ---- What it means to him.
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;
    double Floor(double x,double y,double z,double f) const;
    void Step(Game& g,const Control& c,double dt);
    uint8_t met=0; double greet=0.;                                      // the friends he knows of; soon he tells the new ones how things stand here
    int carried=0;                                                       // for the tests: how often something carried him

private:
    struct Him { double x=0.,y=0.,z=0.,speed=0.,yaw=0.,size=.3; bool foot=true,flies=false; } him;
    struct Blob { double x,y,r,z; };
    std::vector<Blob> blobs,sea; double sight=0.; bool awakeField=false,awakePort=false,awakeRide=false;
    int cut=-1,cutWagon=0; At was;                                       // what he stood on in the last step
    void Look(const Game& g);
    bool Taken(const At& a,double front,double half,double reach,double& gap,bool boards=false) const;
    void Run(Game& g,werf::Rider& r,int i,double dt);
    void Fly(Game& g,const Control& c,double dt);
    void Carry(Game& g);
    void Port(Game& g,const Control& c,double dt);
    void Work(Game& g,const Control& c,double dt);
    struct Slab { At a; double front,back,half,low,high; bool deck; };   // everything solid, in its own frame
    template<class F> void Each(double x,double y,double reach,F f) const;
    double Rand() { dice=dice*1664525u+1013904223u; return double(dice>>8)*(1./16777216.); }
    unsigned dice=20261223u;
};
}
