#pragma once

// High over the islands: the space station with its rooms, everything that floats there and that he can push, the sledge, and the moon. In the station he
// swims in every direction and bumps softly off walls that are really where he sees them (a distance to the hull instead of boxes). With the sledge he
// flies to the moon by himself; there he walks, and jumps six metres high. Everybody up there is weightless together: whoever pushes something tells it
// to the others. No engine types. The pictures are in IslandRuimteShow.cpp, the models come from Tools/werf/ruimte.py and maan.py, which use the
// same numbers (Tools/werf/ruimteplan.py). Included by IslandSim.h.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;

struct Ruimte
{
    struct V { double x=0.,y=0.,z=0.; };
    // ---- The station, seen from its middle (Spaceport::StationX, Y, Z): x east, y south, z up.
    static double Hull(double x,double y,double z);          // metres to the nearest solid thing; below zero: inside it
    static double Rooms(double x,double y,double z);         // metres to the inside of the rooms; below zero: in a room
    // The moon: the middle of the piece where he can walk, the height of its ground at a place of the world, and how far one can walk.
    static constexpr double MoonX=-2000.,MoonY=-1600.,MoonZ=10800.,MoonRound=420.,MoonEdge=185.;
    static double Moon(double x,double y);

    // ---- What floats about.
    enum Kind : uint8_t { Ball, Bear, Banana, Water, Book, Cube, Star, Duck, Helper };
    struct Thing { Kind kind=Ball; double x=0.,y=0.,z=0.,r=.4,vx=0.,vy=0.,vz=0.,turn=0.,spin=0.,age=9.; int home=0; bool there=true; double mine=0.,tell=0.; };      // mine: seconds that he answers for it, because he pushed it last
    std::vector<Thing> things;

    // ---- What happened, for the pictures and the sounds.
    enum class Say : uint8_t { Bump, Push, Burst, Home, Glow, Aboard, Hop, Step, Touch, Squeak, Flag, Bite, Sing, Membrane, Dance, Puff };
    struct Event { Say what=Say::Bump; double x=0.,y=0.,z=0.,size=1.; int which=-1; };
    std::array<Event,24> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int which=-1) { ring[size_t(events%24)]={what,x,y,z,size,which}; ++events; }

    // ---- The sledge for two.
    struct Sledge { double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,v=0.,lean=0.; bool stands=false; } sledge;
    bool rides=false;                                        // he sits on it
    bool walks=false;                                        // he stands on the moon
    double low=0.;                                           // metres that he is above the ground of the moon
    double still=0.;                                         // seconds that he stands there without moving

    // ---- The moon mice. They look out of the holes of the cheese crater; whoever comes running sees them dive, whoever stands still gets a visit.
    struct Mouse { double out=0.,x=0.,y=0.,yaw=0.,hop=0.,wait=0.; int hole=0; bool comes=false; };
    static constexpr int MouseCount=6,HoleCount=11;
    std::array<Mouse,MouseCount> mice; int squeaks=0; double dance=0.;
    static const double Holes[HoleCount][2];                 // seen from the middle of the moon
    static constexpr double FlagX=9.,FlagY=-7.,CheeseX=-52.,CheeseY=38.,EagleX=14.,EagleY=6.,SetDownX=0.,SetDownY=0.;
    bool flag=false; double flagAge=0.;                      // his own flag stands there
    double bite=0.; int bites=0;
    double lights=0.; int colour=0;                          // the lamps of the play room

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, Sledge, Off, Lights, Flag, Bite, Home, Zoef };
    Offer Near(const Game& g) const;
    bool Use(Game& g);                                       // false: he stands at the door of the capsule, and the button takes him home
    // The way home: the hatch in the floor of the hall, and the capsule that hangs below it. Not in the first moments: he comes in through that very hatch
    // with his finger still on the button; and not while he is puffing about, or one puff too many would end his trip.
    static constexpr double DoorZ=-6.,DoorWide=3.,CapsuleZ=-11.5,CapsuleWide=5.,Early=5.,Calm=1.6;
    bool AtDoor(const Pose& p) const;
    double spent=0.;                                         // seconds that he has been up here
    // Everywhere else the button is a puff of the little jets on his back: he shoots off to where he looks. The third in a row turns him head over heels.
    double puff=9.,roll=9.,lookYaw=0.,lookPitch=0.; int puffs=0;
    static constexpr double PuffFast=7.5,PuffRest=.35,RollTime=1.15;
    void Arrive(Game& g);
    void Leave(Game& g);
    void Swim(Game& g,const Control& c,double dt);

    // ---- What he did that his friends must see too (the same notes as those of Werf), and what they did.
    struct Note { int kind=0,which=0; double a=0.,b=0.,c=0.,d=0.; };
    enum Kind_ : int { Place=20, Speed=21, Lamps=22, Planted=23, Ride=24 };
    std::vector<Note> told; bool Hear(const Note& n);
    bool ready=false;
private:
    double said=0.;
    void Settle();
    void Fly(Game& g,const Control& c,double dt);
    void Walk(Game& g,const Control& c,double dt);
    void Drift(Game& g,double dt);
    void Mice(Game& g,double dt);
    double Rand() { dice=dice*1664525u+1013904223u; return double(dice>>8)*(1./16777216.); }
    unsigned dice=20261224u;
};
}
