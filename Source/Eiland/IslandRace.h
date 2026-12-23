#pragma once
// Real races: a starting grid, lights, laps and opponents who steer, brake, overtake and bump.
// Nobody is ever left behind: whoever is far ahead takes it easy, whoever is behind hurries.
// Plain arithmetic in metres and seconds, without the renderer, like the rest of the simulation.
#include "IslandSim.h"
#include <string>

namespace island
{
enum class Arena : uint8_t { Grand, Oval, Bay, Sky, Old, New, Count };   // the racetrack, the karts, the boats, the aeroplanes, and the streets of both cities

// A closed line with everything a driver wants to know about the next bend.
struct Loop
{
    struct Point { double x,y,z,yaw,bend,pitch,room=0.; };   // bend: 1/radius, positive to the left hand side of travel; room: less than `half` where it is narrow
    std::vector<Point> points;
    double length=0., step=4., half=7.5;             // half the width that may be used
    Kind kind=Kind::Car;
    const char* name="";
    Point At(double along) const;
    // The place on the line nearest to x,y, searched around `hint`, or everywhere when it is negative.
    double Find(double x,double y,double hint,double& aside) const;
};
const Loop& ArenaLoop(Arena which);

struct Racer
{
    int model=0, paint=-1;
    const char* name="";
    Pose p;
    double along=0., lane=0., want=0., steer=0., wheels=0.;
    double pace=1., top=60., power=18., grip=10.;
    double bumpX=0., bumpY=0., finish=-1., mood=0., brake=0., heel=0.;
    int lap=0;
    int guest=-1;                       // a friend on another PC drives this one: which one. He is where he says he is
    std::array<double,3> passed{};      // and when he came by a quarter, a half and three quarters of the race
};

class Contest
{
public:
    enum Stage : uint8_t { Idle, Grid, Lights, Running, Finished };
    static constexpr int Rivals=7;
    static constexpr double GridTime=3.2, LightTime=4.;
    Stage stage=Idle;
    Arena arena=Arena::Grand;
    int laps=2, lap=0, place=1, starters=1;
    double clock=0., since=0.;          // the race clock, and the seconds this stage lasts
    int lamps=0;                        // red lamps that are lit, 0 to 5
    bool green=false, wrong=false, lost=false, flying=false;
    double along=0., aside=0.;          // how far he drove since the line, and beside the middle
    double lapTime=0., lastLap=0., bestLap=0., finishTime=0.;
    int result=0;                       // his place at the finish
    double off=0.;                      // seconds beside the track
    int finished=0;                     // counts every race he finished, so others can notice
    std::vector<Racer> racers;
    // What just happened, one bit each. Whoever reads them clears them.
    enum Event : uint16_t { OnGrid=1, Lamp=2, Go=4, NewLap=8, LastLap=16, Won=32, Done=64, Bump=128, Passed=256, Overtaken=512, Rocket=1024 };
    int events=0;

    // Puts him on the grid. Without a fitting ride he gets the one that belongs here.
    // `skill` goes from 0, very easy, to 1. `model` forces his ride, -1 leaves the choice.
    bool Begin(Game& g,Arena where,int rounds,double skill,int model=-1);
    // With friends (playing together): only they race, everybody from his own place on the same grid, and the lamp turns green for all of
    // them at the same moment. `left`: seconds until then, told again before every step. `spots`: who stands where, -1 is he himself.
    struct Rival { int guest=-1, model=0, paint=-1; };
    bool Meet(Game& g,Arena where,int rounds,const std::vector<Rival>& spots,double left);
    void Follow(int guest,const Pose& p,int model);      // where a friend is now
    void Arrives(int guest,double time);                 // he crossed the line
    void Drop(int guest);                                // he went away
    double wait=0.;                                      // `left`; below zero once it is green
    bool shared=false;
    // How the wind stands for him in a race with friends: from .12 when he is far behind to -.10 for a grown-up who is far ahead. A boy who
    // is in front keeps all his speed: he has earned it.
    double Wind(bool grown) const;
    // Once they are in, they all stand on a stage together, at the same moment on every screen, and each of them has a cup. This is how long
    // they have been there, in seconds; -1 before it and after it. Whoever is still on his way after `Lingers` gets it when he is in.
    static constexpr double Lingers=25., Shows=10.;
    // At a quarter, a half and three quarters: how many seconds he is behind that friend (below zero: ahead of him), and how long ago that was.
    struct Split { int guest=-1; double behind=0.,ago=99.; } split;
    std::array<double,3> passed{};
    double Podium() const { return fete<0.?-1.:-wait-fete; }
    bool Shared() const { return shared; }
    void Quit(Game& g);
    bool Active() const { return stage!=Idle; }
    bool Holding() const { return stage==Grid || stage==Lights; }
    void Before(Game& g,Control& c,double dt);   // ahead of Game::Step: the brakes stay on until green
    void Step(Game& g,double dt);                // after it
    const Loop& Line() const { return ArenaLoop(arena); }
    // The city whose streets are closed for it: 0 the old one, 1 the new one, -1 none.
    int City() const { return !Active() || (arena!=Arena::Old && arena!=Arena::New)?-1:arena==Arena::New?wijk::NewTown:wijk::OldTown; }
    // The order of the field: -1 is him, otherwise the index of a racer.
    std::vector<int> Order() const;
    static int RideFor(Arena where);
private:
    void Drive(Racer& r,int index,const Game& g,double dt);
    void Knock(Game& g);
    void Spread();
    void Mark(const Game& g,double dt);
    double ease=0., throttle=-1., idle=0., fete=-1.;
    uint32_t seed=7u;
    double Luck();
};
}
