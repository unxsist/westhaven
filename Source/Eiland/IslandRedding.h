#pragma once

// The orange lifeboat on the oil rig (PLONS): step in at the back, three lamps, and off it goes: down the slide, through the air, head first into the sea, under
// water, out of it like a dolphin. Then it sails round by itself to the rope, and the trolley pulls it up again with everybody in it. He may jump out whenever
// he likes. It is also the way back up for whoever jumps off the rig: when somebody swims there, it comes down by itself, sails to its rope and waits, tooting,
// until he has climbed in. Where it is follows from the seconds since somebody stepped in, so two who sit in it, or one who watches from the rail, see the same with one
// message. What sits on its roof when it comes up is something else every time. And the two valves of the flame: one makes it another colour, two at
// the same time make it as high as the tower. Part of Game.werf (IslandWerf.h). No engine types. Pictures: IslandReddingShow.cpp; models: Tools/werf/boor.py.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Redding
{
    struct V { double x=0.,y=0.,z=0.; };
    struct Body { V at; double yaw=0.,pitch=0.,roll=0.; };                            // pitch above zero: its nose up
    // ---- Where it stands: from the middle of the rig. The numbers of Tools/werf/boor.py.
    static constexpr double LieX=29.6,LieY=-5.6,LieZ=4.8,Slope=.57595865,Platform=6.1,HatchX=LieX-5.25,Beam=11.,Deep=-27.2,Water=-.55;      // Water: how deep it lies in the sea
    // ---- One trip, in seconds since somebody stepped in.
    static constexpr double Waits=4.4,Lamp=1.1,Rail=10.6;                             // three lamps, one after another; and how long the slide is
    double Slides=0.,Falls=0.,Under=0.,Leaps=0.,Rocks=0.,Turns=0.,Sails=0.,Hangs=0.,Up=0.,Home=0.;       // when each part is over (Plan)
    double t=1e6; int count=0; bool gone=false;                                       // gone: he is on the way
    bool Away() const { return t<Home; }
    Body Where(double at) const; Body Now() const { return Where(t); }
    double Speed(double at) const;
    double Rope(double at) const;                                                     // how far below the beam the hook hangs, and
    double Trolley(double at) const;                                                  // where the trolley is, from the rig
    bool Hooked(double at) const { return at>Hangs && at<Home-.4; }
    int Lit() const { return !Away() || t>=Slides?0:t>=Waits?3:int(t/Lamp); }         // how many of the three lamps burn
    // ---- Somebody in the water by the rig.
    static constexpr double Round_=60.,Climbs=5.4;                                    // so far from the edge of the deck it sees him; and from where he can climb in
    double wet=0.,rest=99.,waits=0.,held=0.,pace=1.,toots=0.,says=0.; int missed=0;    // waits: so long it still waits for him; held: how long it has waited; missed: how often it came for nothing
    bool Floats() const { return t>Leaps+1.4 && t<Hangs+.1; }
    int Guest() const { return count%4; }                                             // who sits on the roof when it comes up: nobody, ducks, the octopus, a crab with a flag
    V Sits(int place,double at) const;                                                // his chair: 0 or 1
    V Point(const Body& b,double x,double y,double z) const;                          // from the boat to the world

    // ---- The flame.
    static constexpr double ValveX[2]={-9.4,-9.4},ValveY[2]={7.6,-6.6};               // the two valves, from the rig
    int colour=0; double burst=99.,both=99.,turned[2]={99.,99.}; double wheel[2]={0.,0.};
    double Flame() const;                                                             // how high it burns: 1 as always

    enum class Say : uint8_t { Aboard, Lamp, Go, Dive, Burst, Fall, Bob, Hook, Lift, Dock, Out, Flame, Both, Toot };
    struct Event { Say what=Say::Aboard; double x=0.,y=0.,z=0.,size=1.; int which=0; };
    std::array<Event,32> ring; int events=0;
    void Tell(Say what,const V& at,double size=1.,int which=0) { ring[size_t(events&31)]={what,at.x,at.y,at.z,size,which}; ++events; }

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, In, Valve };
    Offer Near(const Game& g,int* which=nullptr) const;
    bool Use(Game& g,Werf& w);
    enum Kind_ : int { Goes=60, Burns=61, Sitting=62, Holds=63 };                               // Werf::Note::kind; Sitting: who sits where, or not any more
    void Hear(int kind,int which,double a);
    void Step(Game& g,Werf& w,const Control& c,double dt);
    bool Solid(double x,double y,double z,double radius,double tall) const;           // the boat itself, where it lies and where it sails
    bool Rim(double x,double y,double z,double radius) const;                         // the rail round the deck
    void Leave(Pose& p) const;                                                        // out of it: where he comes to stand, or which way he jumps
    int place=0; std::array<int8_t,8> mates{-1,-1,-1,-1,-1,-1,-1,-1};                 // his chair, and those of his friends (-1: not in it)
    bool Other(int which) const { for(int8_t m:mates) if(m==which) return true; return false; }
    static void Stand(Game& g);                                                       // the landing at the hatch with its rails and its stairs, and the slide: once, with the world
    Redding();
private:
    void Fetch(const Game& g,Werf& w,double dt); void Turn(int which); V deck;
};
}
