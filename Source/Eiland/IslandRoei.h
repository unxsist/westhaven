#pragma once

// SPUTTER, the dragon boat of the harbour. Six penguins row, a beaver beats the drum, and he sits on the last bench with a paddle of his own: the arrows row and steer,
// the space bar is one mighty pull. Two on that bench who pull together make the dragon leap out of the water and roar bubbles. In the bay lies a ring of bells on
// buoys, one for every note of Vader Jacob, as far apart as the notes last: whoever sails round it plays the song, and the faster they go together the better it
// sounds. Alone, the boat dives and comes up at its own place again. Part of Game.werf (IslandWerf.h). No engine types.
// Pictures: IslandRoeiShow.cpp; models: Tools/werf/roei.py, with the same numbers.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Roei
{
    struct V { double x=0.,y=0.,z=0.; };
    struct Body { V at; double yaw=0.,pitch=0.,roll=0.; };
    static constexpr double HomeX=-411.6,HomeY=163.6,HomeYaw=1.5707963267948966,Bow=5.7,Half=.92,Water=-.02;          // west of the pier, its nose to the sea
    static constexpr double HeadX=6.22,HeadZ=2.74; static constexpr double Rows[3]={2.35,1.10,-.15};                                   // where its head sits on the neck, and the benches of the penguins
    static constexpr double RingX=-500.,RingY=386.,RingR=35.65; static constexpr int Notes=32;                       // seven metres for every beat
    static int Pitch(int i); static double Beat(int i); static double Angle(int i); static V Buoy(int i);            // of one bell: its tone above the lowest one, when it sounds, where it lies
    static void Stand(Game& g);

    Body boat{{HomeX,HomeY,Water},HomeYaw,0.,0.}; double v=0.,turn=0.,phase=0.,hop=9.,bump=9.,dive=-1.,idle=99.;      // phase: of the stroke, 1 is one; hop: since it leapt; dive: seconds under way to its place below the water
    int pulls=0,doubles=0; double pulled=99.,theirs=99.,paired=99.;                                                   // his own pull, that of the other, and since they did it together
    std::array<double,Notes> rang; unsigned heard=0u; int rounds=0; double song=99.;                                  // since when every bell sounded; which ones he had; how often the whole song was played
    Roei() { rang.fill(99.); }

    int place=0; std::array<int8_t,8> mates{-1,-1,-1,-1,-1,-1,-1,-1};
    bool Other(int which) const { for(int8_t m:mates) if(m==which) return true; return false; }
    bool Mates() const { return Other(0) || Other(1); }
    static V Point(const Body& b,double x,double y,double z);                                                         // from the boat to the world
    static V Sits(const Body& b,int which) { return Point(b,-3.05,which?-.44:.44,.60); }
    Body Now() const;                                                                                                 // with the swell, the leap and the dive in it
    double Leaps() const;                                                                                             // 0 to 1: how far out of the water

    enum class Say : uint8_t { Aboard, Out, Pull, Double, Bump, Bell, Song, Dive, Up, Hup };
    struct Event { Say what=Say::Aboard; double x=0.,y=0.,z=0.,size=1.; int which=0; };
    std::array<Event,32> ring; int events=0;
    void Tell(Say what,const V& at,double size=1.,int which=0) { ring[size_t(events&31)]={what,at.x,at.y,at.z,size,which}; ++events; }

    enum Kind_ : int { Sails=8, Sitting=9, Pulls=10 };                                                                // Werf::Note::kind; of the first only the newest counts
    void Hear(int kind,int which,double a,double b,double c,double d,double clock);
    bool Near(const Game& g) const;                                                                                   // may he get in
    bool Use(Game& g,Werf& w);
    void Leave(const Game& g,Pose& p) const;                                                                          // onto the pier or the quay when that is close, else into the water
    void Step(Game& g,Werf& w,const Control& c,double dt);
    bool Solid(double x,double y,double z,double radius,double tall) const;
private:
    mutable bool itself=false;                                                                                         // it does not stand in its own way
    struct Track { double angle=0.; bool near=false; double x=0.,y=0.; }; std::array<Track,10> tracks;
    Body aim; double send=0.,aside=0.,theirSteer=0.,steerSaid=0.,steerWait=0.,since=0.; bool jumped=false,fresh=false;
    bool Free(const Game& g,double x,double y,double yaw) const;
    void Bells(Game& g,double dt);
    void Together(const V& at);
};
}
