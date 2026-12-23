#pragma once
// The counters of the fair: a balloon that goes with him, candyfloss, ice, chips and a yellow duck, and the cans he throws a ball
// at until a teddy bear is his. Everything is free, nothing can be lost. Plain arithmetic; IslandParkShow.cpp draws it.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Treats
{
    enum Kind : uint8_t { Nothing, Balloon, Sugar, Cornet, Chips, Teddy, Duck, Kinds };
    struct Stall { double x,y,turn; Kind gives; };       // turn in degrees; he stands before its -y side
    static constexpr int Stalls=6,Throwing=2;
    static const Stall At[Stalls];
    static constexpr int CanCount=12,BearsAll=5;
    struct Can { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,tip=0.,turn=0.,spin=0.; bool loose=false; };

    Kind holds=Nothing; int shade=0;     // what is in his hand, and which colour
    double left=1.;                      // how much of it is not eaten yet
    int bears=0;                         // teddy bears he has won: they live in his room, and are saved
    std::array<Can,CanCount> cans;
    double ballX=0.,ballY=0.,ballZ=0.,ballVX=0.,ballVY=0.,ballVZ=0.; bool flies=false;
    double again=0.;                     // seconds until somebody has put the cans back
    int gifts=0,bites=0,throws=0,clangs=0,wins=0,homes=0;       // counters: a new value is a new sound or picture

    Treats() { Stack(); }
    int Near(const Game& g) const;       // the counter he stands at, or -1
    bool Use(Game& g);                   // the E key
    void Give(Kind what);                // into his hand; the same again is another colour (and one more of it: IslandLekker.h)
    void Step(Game& g,double dt);
    int Standing() const { int n=0; for(const Can& c:cans) n+=!c.loose; return n; }
private:
    double chew=0.,rest=0.;
    unsigned dice=77123u;
    double Rand() { dice=dice*1664525u+1013904223u; return (dice>>8)*(1./16777216.); }
    void Stack();
    void Knock(int i,double vx,double vy,double vz);
};
}
