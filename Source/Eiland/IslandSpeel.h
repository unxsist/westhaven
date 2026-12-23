#pragma once

// The arcade on the promenade of his ship. A floor of light where a glowing fish swims away from his feet: whoever stands on it plays, without a key.
// Two machines with a claw and cuddly toys in them; what he wins sits on his bed at home for ever. And a booth that takes four silly pictures.
// Places in the ship's own metres (the promenade is z 9). No engine types: Tests/Speel.cpp. The model is Tools/ship/speel.py.
#include <array>
#include <vector>

namespace island
{
class Game; struct Control;

struct Speel
{
    static constexpr double Ground=9.;
    // ---- The floor of light: six by six tiles.
    static constexpr double FloorX=-14.6,FloorY=-17.8,Tile=1.05; static constexpr int Side=6,Tiles=Side*Side,Shades=7,Goal=8,Sorts=5;
    struct Fish { bool on=false; double x=0.,y=0.,vx=0.,vy=0.,way=0.,born=0.,chased=0.,wait=0.,gone=-1.; int sort=0,taps=0; double phase=0.; };
    std::array<Fish,2> fish;                         // of light: 0 a fish, 1 a crab, 2 a squid that shoots away, 3 a star that hops, 4 a turtle that turns round twice
    std::array<double,Tiles> glow{}; std::array<int,Tiles> shade{};    // how bright a tile is, and in which colour
    struct Ring { double x=0.,y=0.,age=-1.; int shade=0; }; std::array<Ring,4> rings;
    struct Walker { int who=-1; double x=0.,y=0.; int tile=-1; }; std::array<Walker,5> walkers;     // he himself (who 0), and friends and dogs from outside
    double since=0.;                                 // how long he has stood on it: the one who was there first knows where the fish are
    double followed=9.;                              // since a friend's floor told where they are
    int caught=0,rounds=0,catches=0,steps=0,parties=0,giggles=0,lastTile=-1,lastBy=0; double party=0.,quiet=99.,note=0.; double lastX=0.,lastY=0.;
    bool tell=false;                                 // something was caught here: the others have to know
    void Friends(const std::vector<std::array<double,4>>& at);      // who, x, y, z of everybody else, every picture
    void Follow(double byside,int mix,double x0,double y0,double vx0,double vy0,double x1,double y1);       // what a friend's floor says
    int Mix() const;                                 // sorts and count in one number
    // ---- The machines with the claw. Box: 1.2 m wide (across, he sees it left to right), 1.0 m deep.
    static constexpr int Machines=2,Toys=8,InBox=9; static constexpr double BoxX=-19.62,StandX=-18.42,Beside=.86,Heap=1.02,Rail=2.02,HalfW=.50,HalfD=.40;
    static double BoxY(int machine) { return machine?-16.15:-19.45; }
    struct Toy { int kind=0; double u=0.,v=0.,up=0.,vup=0.,turn=0.,tip=0.; bool held=false; };
    struct Claw { double u=0.,v=0.,vu=0.,vv=0.,h=Rail,open=1.,t=0.,sway=0.,swayV=0.; int phase=0,has=-1; std::array<Toy,InBox> toys; unsigned dice=1u; };
    enum Phase { Free, Down, Close, Up, Carry, Drop, Out };
    std::array<Claw,Machines> claws;
    int machine=-1; double at=0.,won=-1.;            // which one he stands at; since when; since the toy came out
    int prize=-1; unsigned have=0; int fresh=0;      // the last one; every kind he owns, one bit each; new kinds
    int drops=0,grabs=0,misses=0,wins=0,slips=0,moves=0;
    int plays[Machines]{};
    void Fill(int m);
    void Far(int m,double u,double v);               // a friend lets his claw down there
    // In the ship's own metres: across is towards -y (he looks west), deep is towards -x.
    // ---- The booth.
    static constexpr double BoothX=-15.45,BoothY=-22.42,LensX=-13.35,LensZ=Ground+1.12; static constexpr double Flashes[4]={1.7,2.9,4.1,5.3};
    double booth=-1.; int flash=0,strips=0,beeps=0; double strip=99.;       // seconds in the booth; pictures taken; strips that came out; since the last one

    bool On() const { return machine>=0 || booth>=0.; }
    bool Begin(Game& g,const char* nook,double y);
    void Keys(Game& g,Control& c);
    bool Step(Game& g,const Control& c,double dt);
    void Around(Game& g,double dt);
    void Stop(Game& g);
private:
    bool use=false,jump=false; unsigned dice=77u;
    double Rand() { dice=dice*1664525u+1013904223u; return (dice>>8)*(1./16777216.); }
    static double Rand(Claw& c) { c.dice=c.dice*1664525u+1013904223u; return (c.dice>>8)*(1./16777216.); }
    void Hatch(int i);
    void Got(int i,int who);
    void Swim(Fish& f,double dt);
    void Machine(int m,double du,double dv,bool drop,double dt);
};
}
