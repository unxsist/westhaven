#pragma once

// Right through the earth. On the oil rig he drills, one layer with every pull of the lever, and out of the yellow pipe beside it comes whatever lies down there:
// fish, bones, crystals, a dragon's snore, sweets, lost socks, a mole. Whoever stands on the lid is thrown up, higher every time. The ninth goes right through, and
// then the hole is open: jump in, fall past everything he drilled through, round the heart of the earth, and out of the ground at the other side, at his rocket.
// The way back is always open. Two who jump after each other find each other on the way; two who come from the two ends meet at the heart. Where a friend is follows
// from where his figure is, so nothing of it is told. Part of Game.werf (IslandWerf.h). No engine types. Pictures: IslandAardeShow.cpp; models: Tools/werf/aarde.py.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Werf;

struct Aarde
{
    struct V { double x=0.,y=0.,z=0.; };
    struct End_ { double x,y,z,yaw; };                                                  // the middle of the pipe, what it stands on, and which way he comes out of it
    static constexpr int Layers=9,Friends=8,Toys=32;
    static const End_ Ends[2];                                                          // 0 the oil rig, 1 the rocket base
    static constexpr double Rim=.40,Wide=1.12,Round=1.72,LeverX=-4.2,LeverY=2.6,BoardY=-5.2;      // how high the pipe stands, its hole, its outside; the lever and the board, from the pipe
    // ---- The way: down one shaft, half a circle round the heart, up the other. All of it hangs high above the rig, where nobody comes, and is only there for who falls.
    static constexpr double Side=15.,High=140.,Cave=20.,Tube=High-Cave,Free=3.7,Hop=.85,Half=High+Side*1.5707963267949,Long=2.*Half;
    static const V Mid;                                                                 // the heart
    struct Frame { V at,ahead,up,right; };
    static Frame On(double q,int from);                                                 // q: metres from the rig's end; from: which way he goes
    static bool Finds(const V& p,double& q,double& right,double& up);                   // the other way round: false when he is not in it. `right` and `up` for who comes from the rig
    static int Room(double q);                                                          // 0 to 3 from the rig down, 4 the heart, 5 to 8 up to the rocket
    static double Pace(double s);                                                       // how fast one falls there, metres a second

    // ---- Drilling.
    int depth=0; bool boring=false; double drills=99.,pulled=99.; int burps=0;
    double popped[2]={99.,99.}; int what[2]={0,0};                                      // since when something flew out of each pipe, and out of which room
    bool Open() const { return depth>=Layers; }
    double Drilled() const;                                                             // how far the drill is on the board: 0 to 9, in between while it turns

    // ---- His fall.
    static constexpr double Waits=.45;                                                  // in the dark below the other end, before he is thrown out of it
    double out=-1.;                                                                     // since when he is there; below nought: not yet
    int from=-1; double t=0.,s=0.,v=0.,rate=1.; double right=0.,up=0.,vr=0.,vu=0.,still=9.; double flip=9.; int flips=0,trips=0,touched=0; V start;
    bool Falls() const { return from>=0; }
    bool Inside() const { return from>=0 && t>=Hop && out<0.; }
    double Q() const { return from==1?Long-s:s; }
    Frame Body() const;                                                                 // where he is, which way is ahead and which way is up for the lens
    double Turned() const;                                                              // his somersault, 0 to 1
    struct Mate { bool in=false; double q=0.,right=0.,up=0.,fast=0.; bool Back() const { return fast<0.; } };
    std::array<Mate,Friends> mates; int with=-1,meets=0; double together=0.;            // who is near him, and how long already
    struct Toy { double q=0.,side=0.,in=0.,gone=99.; };                                 // what floats in each room: in the way of whoever steers for it
    std::array<Toy,Toys> toys; V At(const Toy& o) const;
    bool gone=false;                                                                    // the models are not there, so nothing stands here

    enum class Say : uint8_t { Lever, Burst, Through, Burp, In, Enter, Touch, Flip, Heart, Meet, Out, Bump };
    struct Event { Say what=Say::Lever; double x=0.,y=0.,z=0.; int which=0; bool his=false; };
    std::array<Event,32> ring; int events=0;
    void Tell(Say what_,const V& at,int which=0,bool his=false) { ring[size_t(events&31)]={what_,at.x,at.y,at.z,which,his}; ++events; }

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, Lever, Hole };
    Offer Near(const Game& g,int* end=nullptr) const;
    bool Use(Game& g,Werf& w);                                                          // true: he is on his way
    void Tumble();                                                                      // head over heels, as often as he likes
    void Leave(Game& g,bool through);                                                   // out of it: at the other end, or (somebody called him away) where he came in
    static void Stand(Game& g);
    enum Kind_ : int { Drills=90, Pops=91 };                                            // Werf::Note::kind; Drills: this layer now; Pops: at which end, a: 0 somebody came out, 1 went in, 2 it burped
    void Hear(int kind,int which,double a,double b);
    void Greets(const Game& g,Werf& w) const;
    void Step(Game& g,Werf& w,const Control& c,double dt);
private:
    void Burst(Game& g); void Throw(Game& g,int end,double fast,bool over);
    bool held=false;
};
}
