#pragma once

// A pillow fight, for one or two. He takes a pillow from the window seat of his room (or from the bunk in his cabin), Space swings it and he hops with it. Whoever it
// comes down on flies up and turns round, feathers everywhere; every eighth time in a row it bursts. A penguin that always gets up again stands there to practise on:
// it rocks when it is hit, when he walks into it, and it throws him up when he lands on its head.
// Places in the world (on board: at her berth). No engine types: Tests/Kussen.cpp.
#include <array>

namespace island
{
class Game; struct Control;

struct Kussen
{
    static constexpr double Long=.90,Strikes=.38,Reach=1.7,Burst=8.;      // of one swing: how long, when it comes down, how far; and after how many blows in a row it bursts
    bool holds=false; double swing=-1.,rest=9.; int swings=0;
    int blows=0,hits=0,row=0,bursts=0; double empty=0.,power=1.;           // blows: every time it comes down; hits: on something; empty: seconds until there is a new one
    double blowX=0.,blowY=0.,blowZ=0.,blowYaw=0.;                          // where it came down
    // The penguin.
    static constexpr double Round=.40,Tall=1.22;                           // its round foot, its height
    struct Pop {
        double x=0.,y=0.,z=0.; bool deck=false;
        double ax=0.,ay=0.,vx=0.,vy=0.,turn=0.,spin=0.;                    // how far it leans to the east and to the south (radians), and how it turns
        double near=0.; int knocks=0,floors=0,bounces=0; double hard=0.;   // counts for the sounds
        int mine=0;                                                       // counts what I did to it: the others are told
    };
    std::array<Pop,2> pops; bool ready=false;
    // He himself is hit.
    int struck=0; double reel=9.,pushX=0.,pushY=0.,way=1.;                 // reel: seconds since
    bool Begin(Game& g,const char* nook);
    void Keys(Game& g,Control& c);
    void Around(Game& g,double dt);
    bool Struck(Game& g,double x,double y,double z,double yaw,double hard);      // a friend's pillow comes down here: true when it was on him
    void Knock(int pop,double dx,double dy,double hard);
    void Heard(int pop,double ax,double ay,double vx,double vy,double turn,double spin);
    void Drop() { holds=false; swing=-1.; }
private:
    double fromX=0.,fromY=0.;
    void Ready(Game& g);
    void Blow(Game& g);
};
}
