#pragma once

// The net at the end of the pier (Vangst): one turn at a winch and it goes down, the rope trembles, and up it comes with something that nobody expected: a boot
// that squirts, fish that hop back, a cross crab, a chest, a bicycle that rides off by itself, a duck to bounce on. Two at the two winches, and up comes who
// lives down there. Whoever swims below it is scooped up and laid on the planks. What happens follows from the seconds since the turn and from how often it
// was turned, so two who play together see the same with one message. Part of Game.werf (IslandWerf.h). No engine types. The pictures are in
// IslandVisserShow.cpp, the pier is laid out in IslandVisser.inl, the models are made by Tools/werf/visser.py.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Vangst
{
    struct V { double x=0.,y=0.,z=0.; };
    struct Body { double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,size=1.; };
    // ---- Where it stands: the mast in the middle of the head of the pier, a winch on both sides.
    static constexpr double Edge=5.,EndY=178.,Deck=3.09,MastY=174.9,WinchX=3.2,WinchY=174.4,ArmLong=7.4,TipHigh=5.22,TurnHigh=4.3,NetLong=2.26,Sea=-.2;
    static constexpr double DropX=-1.3,DropY=167.6;                                  // where it opens, from the middle of the pier; in the world
    // ---- One turn, in seconds.
    static constexpr double Under=.75,Lift=2.,High=3.05,Over=4.3,Lands=4.72,Home=5.3,Back=6.7,Ready=5.6;
    enum class Catch : uint8_t { Boot, Fish, Crab, Chest, Bike, Octopus, Duck, Friend, Nothing };
    double t=99.; int count=0,by=0; bool both=false; Catch kind=Catch::Nothing;
    static Catch Turnip(int n);                                                      // what the n-th turn brings when he is alone
    bool Octo() const { return kind==Catch::Octopus && t>=Lift && t<Lift+OctoLong; }
    static constexpr double OctoLong=13.4;
    double Yaw() const;                                                              // of the arm, in the world: out over the sea, or back over the planks
    double Rope() const;                                                             // from the wheel at its tip down to the ring of the net
    double Open() const;                                                             // the net: 0 shut, 1 open
    double Tug() const;                                                              // how hard something pulls down there, 0 to 1
    double Handle(int which) const;                                                  // how far the handle of a winch is turned
    V Tip() const; V Ring() const;
    double swayX=0.,swayY=0.;                                                        // the net swings below the tip
    // ---- What came up. It lies on the planks until the next turn, and gives way when somebody pushes it.
    struct Thing { Catch kind=Catch::Nothing; Body at; double vx=0.,vy=0.,vz=0.,spin=0.,tilt=0.,tiltV=0.,age=0.,busy=0.,pressed=0.; int count=0,step=0; bool lies=false,wet=false; } now,old;
    static constexpr int Fishes=14;
    bool FishAt(int i,double age,int n,Body& at) const;                              // where a fish is, so many seconds after the net opened
    double Lid() const;                                                              // of the chest, 0 shut
    // ---- Who lives down there.
    double hop=0.,hopV=0.,gaze=0.,gazeUp=0.,slap=9.; V hand; V Head() const; double Up() const;
    static constexpr int Arms=6; V Arm(int i,double u) const;                        // u from 0, in the water, to 1, the tip
    static constexpr double HeadSize=1.8;

    enum class Say : uint8_t { Crank, Plunge, Bubble, Tug, Rise, Creak, Open, Thud, Squirt, Coins, Lid, Bell, Click, Hop, Plip, Splash, Squeak, Scoop, Both, OctoUp, OctoLaugh, OctoSpout, Five, OctoClap, OctoDown };
    struct Event { Say what=Say::Crank; double x=0.,y=0.,z=0.,size=1.; int which=0; };
    std::array<Event,48> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int which=0) { ring[size_t(events%48)]={what,x,y,z,size,which}; ++events; }

    // ---- What it means to him.
    int Near(const Game& g) const;                                                   // the winch that he can turn: 0, 1, or -1
    bool Use(Game& g,Werf& w);
    void Hear(int kind,int which,double a);
    enum Kind_ : int { Turned=40, Joined=41, Counts=42 };                            // Werf::Note::kind; Counts: how often it was turned, for who comes in later
    void Step(Game& g,Werf& w,const Control& c,double dt);
    bool scoops=false;                                                               // he hangs in the net himself
    V Hangs() const;                                                                 // where he sits in it
    bool awake=false; double clock=0.;
private:
    void Turn(int which,int n); void Join();
    void Bring(Game& g,Werf& w); void Lie(Game& g,Werf& w,double dt); void Leave(double dt); void Rises(Game& g,Werf& w,double dt); void Splashes(Thing& o);
    double oldTipX=0.,oldTipY=0.,vX=0.,vY=0.; bool fresh=true; int heard=0; double airs=0.;
};
}
