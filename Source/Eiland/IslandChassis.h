#pragma once

// What a car is made of, and what its body, its springs and its tyres are doing at this moment.
// Forces are divided by the mass, so they are in metres a second squared. Lengths in metres.
//
// The body is one stiff thing: it goes up and down, its nose goes up and down, and it rolls. Every wheel stands on the
// ground it really touches and pushes the body up through a spring and a damper. The weight on a wheel decides how much
// grip it has. Braking, steering and slopes pull at the tyres, below the middle of gravity, and that is why the nose dips
// and the body leans: nobody tells it to.
//
// Pose stays what everybody else knows: the ground under the middle of the car and the plane of its wheels while it
// drives, and the body itself while it flies. Motion::compression, squat and lean say where the body is above that.
#include <array>

namespace island
{
struct Model;

struct Undercart
{
    double front=1.4, rear=1.4, third=0., half=.8;   // the axles ahead of and behind the middle, half the track
    int wheels=4;
    double high=.27;                  // how high the middle of gravity counts. Low, like a toy car with lead in its floor
    double Middle() const { return high<.14?.3:high>.56?1.3:2.3*high; }   // and where it really is, for a blow from outside
    double spring=12., damp=.4;       // of one wheel with its part of the weight: radians a second, part of critical
    double bump=.12, droop=.11;       // how far a wheel can go up and hang down from where it stands at rest
    double bar=.5;                    // how much stiffer it is in roll
    double longWay=1.3, sideWay=.75, round=1.35;     // radii of inertia: nodding, rolling and turning
    double side=30., along=40.;       // the grip in a bend, and for pulling away and braking, at rest on dry asphalt
    double peak=.12;                  // the slip angle where a tyre holds best
    double nose=0.;                   // the part of the engine that drives the front wheels
    double lock=.65;                  // how far the front wheels can turn
    double radius[2]={.35,.35};       // of the front and the rear wheels
    std::array<double,6> a{}, b{}, share{};          // where each wheel is, ahead and to the right, and its part of the weight
};
const Undercart& UndercartOf(const Model& ride);

struct Chassis
{
    bool live=false;                  // false: put it down at rest where it stands
    double z=0., vz=0.;               // the body: where the ground would be under it if it stood at rest
    double nose=0., nod=0.;           // how much it rises ahead, and to the right, for every metre, and how fast that changes
    double side=0., rock=0.;
    // Front left, front right, rear left, rear right, and a third axle where there is one.
    std::array<double,6> ground{}, edge{}, foot{}, hang{}, load{}, speed{}, turn{}, slide{}, grip{1.,1.,1.,1.,1.,1.}, rough{};
    std::array<bool,6> held{};
    double pull=0., push=0.;          // what the tyres did to it in this step: forward, and to the right
    double steer=0.;                  // the angle of the front wheels
    double daze=0.;                   // seconds after a blow in which nobody helps him keep it straight
    double swung=0.;                  // seconds in which what he leans against turns him, and his tyres just scrub along
    double nick=0.;                   // a little time since the last thud
    double x=0., y=0., at=0.;         // where the last step left the car
    int look=0;
    bool astride=false;               // its wheels carry it on both sides of a gully and its middle touches nothing: it stands, and still hangs
    double rest=0.;                   // for how long they have carried it
};

// The same springs for a car of the traffic, for next to nothing: three numbers that swing.
struct Sway
{
    double heave=0., dive=0., lean=0., up=0., dip=0., roll=0.;
    // `pull` forward and `push` to the right, as above. `lift` is how fast the ground under it changes its height.
    // `tipLong` and `tipSide` are how hard such a pull tips it, against the stiffness that brings it back.
    void Step(double spring,double damp,double stiffLong,double stiffSide,double tipLong,double tipSide,double pull,double push,double lift,double dt);
    void Step(const Undercart& f,double pull,double push,double lift,double dt);
};
}
