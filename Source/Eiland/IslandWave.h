#pragma once

// The sea that moves: one sum of a few travelling waves for everybody, the wakes of boats on top of it, and what a
// hull knows about itself. The renderer lays the same heights under him (IslandSea.cpp). No engine types; the sums
// are in IslandHull.cpp. Included by IslandSim.h, so include that one.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
struct Model;
struct Pose;

// The surface at one place: how high it stands, and how it slopes to the east and to the north.
struct Swell { double z=0.,sx=0.,sy=0.; };

// What the coast does to the waves, from a map made once: how open the sea is there (0 in a small water, 1 far out),
// how far the land is and how deep it is, in metres.
// `nx`, `ny` point away from it.
struct Coast { double open=0.,near=0.,deep=0.,nx=0.,ny=0.; };
Coast CoastAt(double x,double y);

// The waves without any wake. `strong` is the wind of the weather, 0 to 1. Waves shorter than `fine` metres are left
// out: far away the drawn sea has no points for them.
Swell Seaway(double x,double y,double time,double strong,double fine=0.);

// The V behind a boat: where it was, every so often, and how high the water stands up there.
class Wake
{
public:
    static constexpr int Most=44;
    static constexpr double Every=.1,Life=4.2;
    int id=-1;
    double wide=1.,high=.2;
    double x0=0.,y0=0.,x1=0.,y1=0.;              // the square it lies in
    struct Knot { double x=0.,y=0.,time=0.,speed=0.; };
    std::array<Knot,Most> knots{};
    int count=0,head=0;                          // `head` is the newest
    void Pass(double x,double y,double speed,double time);
    void Fit(double time);
    void Add(double x,double y,double time,Swell& out) const;
};

// What a hull does in the water, next to its Pose. The same for his own boat and for those that lie at their moorings.
struct Buoy
{
    double vz=0.,nod=0.,roll=0.,turn=0.;         // metres and radians a second
    double wet=1.;                               // how much of it is in the water
    double thrust=0.;                            // the engine takes a moment
    std::array<double,6> last{};                 // the water under each corner a step ago
    bool fresh=true;                             // just put there: nothing to compare with
    double dry=0.,slam=0.;                       // seconds in the air, and how hard it last came down
    double ax=0.,ay=0.,ayaw=0.,vx=0.,vy=0.;      // where it lies moored, and how it swings there
    bool moored=false;
};

// And what he flies does in the air: rates in radians a second, `lift` in m/s2, `nose` how far the rotor leans forward.
// `x`, `y` are the spot a helicopter holds, or how the wind carries a balloon. `touch` runs from the first touch of the
// wheels until it stays down.
struct Airs { double roll=0.,nod=0.,turn=0.,lift=0.,nose=0.,x=0.,y=0.,touch=0.,back=0.; bool held=false; };

// What sort of boat it is. Lengths in metres, rates per second.
struct Keel
{
    double draft;        // how deep the springs of the water reach: small hops, large wallows
    double damp;         // how fast it stops bobbing
    double trim;         // how far the bow comes up under power
    double plane;        // how far it lifts out at speed
    double lean;         // into the bend
    double grip;         // how fast a skid ends
    double helm;         // how fast it answers the rudder
    double coast,drag;   // m/s2 at rest, and per m/s, with the gas let go
    double brake;        // m/s2
};
Keel KeelOf(const Model& m);
}
