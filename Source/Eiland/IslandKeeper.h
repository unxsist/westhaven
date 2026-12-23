#pragma once

// Playing football in the stadium: a small ball on the penalty spot of the east goal and a friendly goalkeeper. He runs into the ball
// and it flies at the goal he looks at; the keeper dives after it and is often too late. The ball comes back to the spot by itself.
// Nobody is hit: for whatever he drives the keeper is out of the way long before. The nets hold every ball, also the big one.
//
// No engine types. Metres, seconds, radians. Nothing happens while he is far away.
namespace island
{
class Game;

struct Keeper
{
    enum class Doing : unsigned char { Stand, Jog, Dive, Lie, Rise, Cheer, Clap, Aside };
    double x=0.,y=0.,z=0.,yaw=0.,speed=0.;
    double tilt=0.,hop=0.;                  // how far he lies over to his side (radians, towards +y), and off the ground
    Doing doing=Doing::Stand;
    double age=99.;                         // seconds in this movement
    int ball=-1;                            // the small one, in Game::props
    int shots=0,saves=0,misses=0,dodged=0;  // misses: since his last save
    int kicks=0,held=0;                     // a new number is a new kick, or a new ball in his hands: IslandPlek.cpp gives it a sound
    // What hit the nets last: west and east.
    struct Net { double x=0.,y=0.,z=0.,push=0.; int hits=0; } net[2];
    bool plays=false;                       // he is in the stadium

    void Step(Game& g,double dt);
    void Restart();
    static constexpr double Size=.26;       // of the ball
    static double GoalX(int side);          // the line of the west (0) or east (1) goal
private:
    double from_=0.,to_=0.,late_=0.,wait_=0.,fly_=0.,aimX_=0.,aimY_=0.,aimZ_=0.,idle_=0.,sad_=0.,clap_=0.;
    int scored_=0;
    bool comes_=false,saves_=false;
    void Kick(Game& g,double dt);
    void Nets(Game& g,double dt);
    void Mind(Game& g,double dt);
};
}
