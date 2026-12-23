#pragma once
// Ten pins and a ball that really tumble over each other, in any size: a bowling pin of 38 centimetres, or one of three metres with a ball
// that he sits in himself. Every step is the same length and nothing in here is left to chance, so two PCs that begin alike end alike:
// only the throw has to be told. No engine, and nothing of the game.
// The lane has its own frame: x runs from the line to the pins, y to the side, z up; the floor is z=0, the first pin stands at (`run`,0).
#include <array>
#include <cstdint>

namespace island::pins
{
struct V { double x=0.,y=0.,z=0.; };
struct Q { double x=0.,y=0.,z=0.,w=1.; };
V Turned(const Q& q,const V& v);

struct Body { V at,v,w; Q q; double rest=0.; bool still=true; V then,up; };      // `at`: its heaviest point, for a pin at .42 of its height

struct Alley
{
    static constexpr int Count=10; static constexpr double Tick=1./240.;
    double high=.38,run=12.,half=.53,ballR=.108,ballM=4.2;             // of a pin; from the line to the first one; half the lane; the ball, and how many pins it weighs
    std::array<Body,Count> pin{}; Body ball; bool rolls=false;         // the ball is there
    std::array<bool,Count> gone{};                                     // that one is taken away
    double curve=0.;                                                   // -1 to 1: which way he leans, and the ball goes there
    int knocks=0; double loud=0.; V where;                             // a new number is a new clack: how hard and where
    int first=0;                                                       // ticks since the ball met the first pin, 0 before that
    long ticks=0; double left=0.;

    static V Spot(int which);                                          // where a pin stands, in pin heights from the first one
    V Home(int which) const { const V s=Spot(which); return {run+s.x*high,s.y*high,.42*high}; }
    double End() const { return run+4.3*high; }                        // the soft curtain behind the pins
    void Rack(unsigned which=1023u);                                   // these stand again, the others are away
    void Throw(double y,double way,double speed,double spin);          // from the line: how far aside, which way (radians), how fast, and how it turns about its own top
    void Step(double seconds);                                         // whole ticks; what is left over waits
    // The last bit is the same everywhere: from this line on, just before the first pin, the ball goes on from the numbers that were told.
    double Line() const;
    bool Meets() const;
    void Hits(double y,double vx,double vy,double wx,double wy,double wz);
    bool Beat(long until,int most);                                    // up to that tick, but no more than so many at once; true: everything lies still, and it stops there
    unsigned Down() const;                                             // one bit for each pin that lies
    bool Calm() const;                                                 // everything has come to rest
    double Upright(int which) const;                                   // 1: straight up, 0: it lies
    double Tilt(int which) const;                                      // how far it leans, radians
private:
    void Once();
};
}
