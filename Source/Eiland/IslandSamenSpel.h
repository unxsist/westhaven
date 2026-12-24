#pragma once

// The friends, as the rules of his own island know them (playing together: IslandSamen.h). Everybody's game moves only its own
// child. So all of this is about him: what happens to him when a friend drives into him, walks up to him or takes him along.
// Nobody can hurt, hold or trap anybody: a push is short and never over an edge, and whoever stays in the way becomes air.
// Without friends nothing of this does anything.
#include <array>
#include <vector>
#include "IslandSamen.h"

namespace island
{
class Game;
struct Control;
struct Pose;
struct Chute;

struct Company
{
    static constexpr int Most=samen::Most;
    struct Friend {
        bool here=false, rides=false, guest=false, aloft=false, swims=false, still=false;      // still: he looks at a menu
        int model=0;
        double x=0.,y=0.,z=0.,yaw=0.,vx=0.,vy=0.,vz=0.;      // where he stands, or his ride; metres
        double length=.5,width=.5,high=1.3;
        double solid=1.;                       // 0: air. After a second against each other nobody stops anybody any more
        double held=0., free=9.;               // seconds that they touch, and that they did not
        int guests=0;                          // how many sit with him
        bool dog=false; double dogX=0.,dogY=0.,dogZ=0.;      // his dog stands or sits there quietly
    };
    std::array<Friend,Most> all{};
    int host=-1, seat=0;                       // with whom he rides along, and on which place
    double aboard=0.;                          // for how long
    bool Busy() const { return host>=0; }

    // ---- What he asks for with one press, for the game to pass on. Emptied by whoever reads it.
    int asks=-1;                               // to get in with this friend
    int claps=-1;                              // a high five with this one
    bool leaves=false;                         // he got out
    // ---- The ride went off under the two of them.
    bool thrown=false;                         // he goes up, and on the way down his parachute opens
    int again=-1; double since=0.;             // with whom, and how long ago: if that one has his boat back, he is pulled out of the water
    // ---- What the button would do now.
    int lift=-1, hand=-1;                      // the friend whose ride has room for him, and the one he can give a hand
    int paw=-1;                                // the friend whose dog he can stroke now
    int patted=-1; double pats=0.; bool strokes=false; int hearts=0;      // whose dog he strokes, for how long still; it began just now, for the game to pass on
    int knocks=0; double knock=0., knockX=0., knockY=0.;      // a bump: how hard, and where
    int leaps=0;                               // he jumped aside for a car

    bool Alone() const { for(const Friend& f:all) if(f.here) return false; return true; }
    bool Use(Game& g);                         // the button to get in and out. True: it was for this
    void Sit(Game& g,int who,int place);       // the server says that he may
    void Out(Game& g);                         // back on his own feet, wherever they are
    // Changing places while it goes on: he gives the ride away and sits beside, or he gets it as it is at that moment.
    void Give(Game& g,int who,int place);
    void Take(Game& g,int model,uint32_t paint,const Pose& at,bool aloft);
    void Step(Game& g,const Control& c,double dt);
    void Forget() { *this=Company(); }
    // The balls that lie on the island: whoever is nearest to one has it, and in the other games it does what he says. So a kick
    // is felt at once, and the ball is in one place for everybody.
    int Balls(const Game& g,samen::Thing* out,int most);       // those that are his, to be told
    void Roll(Game& g,int who,const samen::Thing& t,double dt); // and one that a friend has
    double Near(double x,double y,double z,int but=-1) const;   // how far the nearest friend is from there
    int Struck(double x,double y,double z,int from) const;      // a snowball that is right before somebody: the friend, 8 for he himself, -1 for nobody
    // ---- A lift for two. Whoever is in it first waits a moment for a friend who comes running; they stand beside each other and go up as one.
    int InLift(const Chute& r,double& z) const;                 // a friend who is in there now, and how high; -1 for nobody
    bool Waits(const Game& g,const Chute& r,double dt);         // not yet!
    void Even(Game& g,const Chute& r,double dt);                // the two of them at one height; `aside`: how far he stands out of the middle, across the way he came in
    double aside=0., waited=0.;
    static int Seats(int model);               // how many can ride along in this
private:
    double hopX=0.,hopY=0.,hop=0.,parted=0.;
    void Flung(Game& g);
    void Look(Game& g);
    void Meet(Game& g,double dt);
};
}
