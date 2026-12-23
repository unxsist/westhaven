#pragma once

// Children who play football with him. Each stands at a place of its own with a ball. When he kicks it, or walks into it, the child runs
// after it and passes it back, straight to his feet and never hard. If he does not feel like it, the child keeps the ball up for a while and
// waits. Nobody is hit: for whatever he drives the child is out of the way long before.
//
// No engine types. Metres, seconds, radians. Only the child whose place he is near does anything.
#include <vector>

namespace island
{
class Game;

struct Mates
{
    enum class Doing : unsigned char { Stand, Run, Kick, Cheer, Wave };
    struct Mate {
        double homeX=0.,homeY=0.,homeZ=0.,homeYaw=0.;
        double x=0.,y=0.,z=0.,yaw=0.,speed=0.;
        int ball=-1;                        // in Game::props
        Doing doing=Doing::Stand;
        double age=99.;                     // seconds in this movement
        double bored=0.,stuck=0.,left=0.,met=99.;
        int turn=0;                         // passes since he came
        bool plays=false,struck=false;
    };
    std::vector<Mate> all;
    int passes=0;                           // a new number is a new pass: IslandFolk.cpp gives it a sound
    int last=-1;
    int dodged=0;

    int Add(Game& g,double x,double y,double yaw);
    void Step(Game& g,double dt);
    void Restart();                         // everybody back at his own place
    bool Holds(int prop) const;             // his dog leaves this ball alone
    static constexpr double Size=.27;       // of the ball: 16 cm
private:
    bool Go(const Game& g,Mate& m,double toX,double toY,double most,double dt);
    void Pass(Game& g,Mate& m);
};
}
