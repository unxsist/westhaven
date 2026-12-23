#pragma once

// Good night: he climbs into one of his beds (two at home, two bunks in his cabin), lies on his back under a blanket, falls asleep and dreams of what he did today.
// Then it is morning (or, when he slept by day, evening) and he jumps out. Space: that other part of the day at once. E, or walking off: out of bed, nothing changed.
// Left and right: he turns over. Places in the world (on board: at her berth). No engine types: Tests/Slaap.cpp.
namespace island
{
class Game; struct Control;

struct Slaap
{
    static constexpr int Beds=4;                           // his own, the one for who stays the night, and on his ship the lower and the upper bunk
    static constexpr double Shuts=2.4,Dreams=3.2,Dims=14.6,Night=16.,Wakes=17.3;    // seconds in bed: his eyes close, the dream comes, it goes dark, the hour changes, he gets up
    struct Place {
        double x,y,z;                                      // his middle on the blanket; his head lies to the west
        double lookX,lookY,lookZ,yaw,tilt,away;            // what the picture looks at, which way, how steep and from how far
        double cloudX,cloudY,cloudZ,big;                   // where his dream hangs
    };
    static const Place& Bed(int which);
    int bed=-1; double at=0.;                              // which one he lies in, and since when
    bool taken[Beds]{};                                    // a friend lies there: then he takes the other one
    int lies=0,mornings=0,ups=0,wriggles=0,earlies=0;      // counted for the sounds
    bool early=false;                                      // he slept through the night that the game was off: only the waking up is left
    double turn=0.;                                        // how far he has turned over: -1 to 1
    bool On() const { return bed>=0; }
    double Dark() const;                                   // how dark the picture is, 0 to 1
    double Lids() const;                                   // his eyes: 1 = closed
    double Dream() const;                                  // how far the cloud has come, 0 to 1
    bool Begin(Game& g,const char* nook);
    bool Wake(Game& g,int which);                          // the game begins in the bed where the last one ended
    static bool Beside(const Game& g,int which,double& x,double& y,double& z,double& yaw);      // where the button of that bed is
    void Keys(Game& g,Control& c);
    bool Step(Game& g,const Control& c,double dt);         // true: he lies there, nothing else moves him
private:
    double fromX=0.,fromY=0.,fromZ=0.,fromYaw=0.,wish=0.,goal=0.; bool use=false,jump=false;
    void Up(Game& g,double high);
};
}
