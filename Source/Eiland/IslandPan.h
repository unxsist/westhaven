#pragma once

// Pancakes, for one or two. He takes the pan from the hob on the island in his kitchen; Space throws the pancake up, it turns over and he catches it. Every catch in a row
// sends the next one higher, until it sticks to the ceiling and peels off again. What he misses is for the dog. Three times caught and it is done: it flies to the stack,
// and there is new batter. With a friend before him it flies to the friend: into the pan, or onto the head.
// Places in the world. No engine types: Tests/Pan.cpp.
#include <array>

namespace island
{
class Game; struct Control; struct Pet;

struct Pan
{
    static constexpr double HobX=1.83,HobY=-15.83,HobZ=.945;               // where the pan stands, and where the stack grows: metres from the middle of the house
    static constexpr double PlateX=2.80,PlateY=-15.42,PlateZ=.93,Thick=.021;
    static constexpr double Pull=6.6,Out=.56,High=.76,Crown=1.33;                     // how fast it falls (slower than real: he has to be able to run after it), and where his pan is before him
    static constexpr int Room=12,Most=5,Done=3,Full=20;                    // cakes at once, cakes in one pan, how often it goes over, and how high the stack gets
    enum class Is { Off, Air, Ceiling, Head, Floor, Plate };
    struct Cake {
        Is is=Is::Off; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,t=0.;
        double flip=0.,roll=0.,yaw=0.;                                     // how far over it is, how fast, and which way he looked when it left
        int load=1,sides=0; double long_=0.,fromX=0.,fromY=0.,fromZ=0.;    // on its way to the stack
        bool gift=false,away=false;                                        // from a friend; or to one: that one catches it (thanks counts those he caught)
    };
    std::array<Cake,Room> cakes;
    bool holds=false; int load=0,sides=0; double batter=0.,flick=9.,plop=9.;  // what is in his pan; seconds until there is new batter; since he threw, since something came down in it
    int row=0,best=0,stack=0;
    // Counts for the sounds, the pictures and the others.
    int tosses=0,catches=0,stuck=0,peels=0,splats=0,heads=0,plates=0,feasts=0,gifts=0,eaten=0,pours=0,served=0,thanks=0;
    double atX=0.,atY=0.,atZ=0.;                                           // where the last of those was
    Cake sent;                                                             // what went to a friend
    // Whom he could throw it to: the one who draws the others writes it down at every step.
    struct Mate { bool here=false; double x=0.,y=0.,z=0.; } mate;
    bool Aimed(const Game& g) const;                                       // that friend stands before him now
    bool Begin(Game& g,const char* nook);
    void Keys(Game& g,Control& c);
    void Around(Game& g,double dt);
    bool Hound(Game& g,Pet& dog,double dt);                                // his dog cleans up
    void Gift(const Cake& cake,bool mine=true);                            // a friend throws one: to him, or to another
    void Stacked(int now) { if(now>=0 && now<=Full) stack=now; }
    void Drop();
    void Mine(const Game& g,double& x,double& y,double& z) const;          // the middle of his pan
private:
    double fromX=0.,fromY=0.,chew=0.; unsigned seed=77u;
    double Rand();
    Cake* Free();
    void Toss(Game& g);
    bool Serve(Game& g);                                                   // what is done goes to the stack, when that is near
    void Lands(Game& g,Cake& cake);
};
}
