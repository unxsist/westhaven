#pragma once

// Blow-up animals in his swimming pool and in the one on his ship: a duck, a flamingo, a doughnut, a crocodile and a unicorn. He pushes them along while he swims,
// jumps on from the side, paddles about, bumps into the others, and makes waves by bouncing: three times in a row is a leap with a turn. From high up they throw him back.
// Places in the world (on board: at her berth). No engine types: Tests/Drijf.cpp.
#include <array>

namespace island
{
class Game; struct Control;

struct Drijf
{
    enum Sort : int { Eend, Flamingo, Donut, Krokodil, Eenhoorn, Sorts };
    static constexpr int Many=9,AtHome=5;                  // the first five lie in his own pool
    struct Toy {
        int kind=0,pool=-1,spot=-1,who=-1;                 // who: the friend who sits on it
        double x=0.,y=0.,yaw=0.,vx=0.,vy=0.,w=0.;
        double up=0.,vup=0.,nod=0.,vnod=0.,lean=0.,vlean=0.;       // out of the water, nose up, to the side
        double told=9.,ex=0.,ey=0.,eyaw=0.;                // since a friend told where it is, and how far off I still am
        double pushed=0.;                                  // I moved it a moment ago: I tell the others
        int hops=0;                                        // counts the leaps of whoever sits on it
    };
    std::array<Toy,Many> toys; bool ready=false;
    int mine=-1;                                           // the one he sits on
    double at=0.,stroke=0.,rest=9.,away=0.,clock=0.; int row=0;
    // What there is to hear and to see: how often, how hard, and with which one.
    int strokes=0,bumps=0,splashes=0,leaps=0,throws=0,mounts=0,off=0; double bumped=0.,splashed=0.; int bumpA=0,bumpB=-1,wet=0;
    static double Radius(int kind) { return kind==Krokodil?.86:kind==Donut?.74:.78; }
    bool Begin(Game& g,const char* nook);
    void Keys(Game& g,Control& c);
    bool Step(Game& g,const Control& c,double dt);         // true: he sits on one, nothing else moves him
    void Around(Game& g,double dt);
    void Heard(Game& g,int toy,int who,bool rides,double x,double y,double yaw,double vx,double vy,double w,int hops,double since);
    void Stop(Game& g);
private:
    bool use=false,jump=false;
    void Ready(Game& g);
    void Mount(Game& g,int toy);
    void Off(Game& g);
    void Carry(Game& g);
};
}
