#pragma once

// What he has in his hand from the shops on his ship, the balloon cart in his garden and the stalls of the fair (IslandTreats.h), and what comes of it.
// Every time he asks for ice there is another scoop on top: it sways while he walks and drops when he runs too wildly. Every balloon makes him
// lighter: with a bunch of five he jumps over a house and floats down again. Juice bubbles, and then comes the burp. One thing works on the other: a burp
// under a bunch of balloons is a rocket. No engine types: Tests/Lekker.cpp.
#include <array>
#include <vector>

namespace island
{
class Game; struct Control;

struct Lekker
{
    // ---- Ice.
    static constexpr int MostScoops=12;
    static constexpr double Scoop=.105,Above=.17;            // a scoop higher, and the first extra one above his hand (metres)
    int scoops=0; std::array<int,MostScoops> tastes{};       // on top of the one that is always on the cone
    double leanX=0.,leanY=0.,leanVX=0.,leanVY=0.,quiet=0.;   // how far the top hangs over, in metres for a full tower; seconds since the last scoop came on
    struct Drop { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,age=-1.; int taste=0; bool lies=false; }; std::array<Drop,6> drops;
    int stacked=0,fell=0,splats=0,licks=0,towers=0;          // counts for sounds and pictures
    double Bend(double high) const;                          // how far a scoop hangs over, 0..1 of the lean, by its height in the tower
    // ---- Balloons.
    static constexpr int MostBalloons=5;
    int more=0;                                              // beside the one in his hand
    double kept=0.;                                          // seconds since the last one
    struct Loose { double x=0.,y=0.,z=0.,age=-1.; int shade=0; }; std::array<Loose,8> loose; int freed=0,bunches=0;
    static double Gravity(int balloons);                     // how much of his weight is left
    static double Falls(int balloons);                       // and how fast he comes down at most (m/s)
    // ---- Juice.
    double drinks=-1.,burped=99.; int sips=0,burps=0,big=0;  // big: 0 small, 1, 2 enormous
    double fizz=0.;                                          // seconds of bubbles that come up while he walks

    bool Use(Game& g,const char* nook);                      // one of mine?
    void Step(Game& g,double dt);
    int Balloons(const Game& g) const;                       // how many he holds
    void Fall(const Game& g,double& vz,double dt) const;     // his fall through the air; the usual one when he holds none
private:
    int gifts=0,held=0; double wasX=0.,wasY=0.,wasVX=0.,wasVY=0.; bool known=false; unsigned dice=4711u;
    double Rand() { dice=dice*1664525u+1013904223u; return (dice>>8)*(1./16777216.); }
    void Topple(Game& g);
    void Free(double x,double y,double z,int shade);
};
}
