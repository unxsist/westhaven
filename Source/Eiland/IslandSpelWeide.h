#pragma once
// The meadow opposite the fair: toys that are twice as funny with two. A giant ball he sits in himself, shot by his friend at ten pins as
// high as a house; a board that throws them up in turns; a plank above a tub of water with a target beside it; a rope across a pool of mud;
// and two ordinary bowling lanes. Every toy has two places. Is he alone, then a child of the town takes the other one.
// One way to play everything: the space bar does it (press or hold), his hand aims, left and right lean over, E gets out. Nobody loses.
// Everything runs on the clock the friends share (`now`): whoever does something says when, and it happens at that moment on both screens.
#include <array>
#include <cstdint>
#include "IslandSpel.h"
#include "IslandSpelPins.h"

namespace island
{
struct Perched;

struct Weide
{
    enum Toy : uint8_t { None, Reus, Wip, Plons, Trek, Baan, Zwaai, Koe, Toys };      // the giant pins, the board, the tub, the rope, the two lanes, the swing, the two in one cow. A new one: before Toys
    static constexpr int Friends=8, Town=8, Self=9, Nobody=-1;             // who is there: a friend by his number, a child of the town, himself
    static constexpr double Ground=3.045;                                    // the floors of the meadow, a thumb above the grass
    static constexpr Spel::Deel Schommel=Spel::Zwaai;                      // its part of the message

    // ---- Where it stands. Every toy has a frame of its own: x ahead, y to the right.
    struct Frame { double x,y,yaw; };
    static Frame Stands(Toy t,int lane=0);
    static void Out(const Frame& f,double x,double y,double& wx,double& wy);      // from that frame into the world
    static Frame Spot(Toy t,int side);                                    // where he stands to get in, in the world

    // ---- Who is on what. What his hands do goes along: everybody sees him pull, lean and aim.
    struct Kid { Toy on=None; int base=0; double since=0.; double a=0.,b=0.,c=0.; bool holds=false; int taps=0; double joy=0.; double told=-9.; };
    Kid me; std::array<Kid,size_t(Friends)> mates{};
    int number=-1; double now=0.;                                         // his number among the friends; the clock
    bool grown=false; std::array<bool,size_t(Friends)> bigs{};            // he is a father; and which friends are
    bool Big(int who) const { return who==Self?grown:who>=0 && who<Friends && bigs[size_t(who)]; }
    double aimX=0.,aimY=0.;                                               // what his hand did since he got in, radians; 0: straight at it. Put in by the camera
    int turns[Toys]{};                                                    // how often they changed places on it
    int Place(const Kid& k) const { return k.base^(turns[k.on]&1); }
    int Who(Toy t,int place) const;                                       // Self, a friend, Town or Nobody
    bool Both(Toy t) const { return Who(t,0)!=Nobody && Who(t,1)!=Nobody; }
    bool Real(int who) const { return who>=0 && who!=Town; }
    const Kid* Of(int who) const { return who==Self?&me:who>=0 && who<Friends?&mates[size_t(who)]:nullptr; }
    int Boss(Toy t) const;                                                // who decides about what is nobody's: the lowest number on it
    bool Mine(Toy t) const { return Boss(t)==Self; }
    double Alone(Toy t) const;                                            // since when there is only one on it; the child of the town comes after a moment
    Perched Seat(Toy t,int place) const;                                  // where that child is now, in the world
    bool Near(const Game& g,Toy& t,int& side) const;                      // what he could get into here
    bool CanLeave() const { return me.on!=None && now-me.since>.5; }

    // ---- Bowling (IslandSpelKegel.cpp). Lane 0 is the giant one: place 0 sits in the ball, place 1 holds the sling. Lanes 1 and 2: one child each.
    struct Lane
    {
        enum Phase : uint8_t { Ready, Rolls, Falls, Shows, Back };
        pins::Alley sim; Phase phase=Ready; double since=0.; int turn=0; bool second=false;      // the second ball at what is still there
        unsigned up=1023u,down=0u;                                        // who stood when the ball came; who fell
        double y=0.,way=0.,speed=0.,thrown=-99.; std::array<float,6> hit{};           // the throw; the ball just before the first pin
        double pull=0.,waits=0.,lean=0.; bool mine=false;                 // how far the sling is pulled; the ball waits for word; here it is steered
        int strikes=0,throws=0; double idle=0.;
        double drawn=0.;                                                  // how far the sling was pulled when he let go, as it is seen here
        double slipX=0.,slipY=0.,slipZ=0.,slipped=-99.,behind=0.;        // word came late: the ball glides to where it is, and rolls a little faster until it is on time
        unsigned All() const { return up&down; }
        bool Clean() const { return down==up; }                           // nothing stands any more
    };
    std::array<Lane,3> lanes{};
    void Ball(const Lane& l,double& x,double& y,double& z) const;         // where it is seen, along its lane
    static int LaneOf(Toy t,int place) { return t==Reus?0:1+place; }
    static double Shoots(const Lane& l,double pull);                      // how fast it goes when he lets go
    static int Dodger(const Lane& l,bool big,int& side);                  // the pin that hops aside this time, or -1
    double Dodges(const Lane& l) const;                                   // 0 to 1: how far it has hopped
    static double Lasts(const Lane& l,bool big,Lane::Phase p);

    // ---- The board (IslandSpelWip.cpp): one lands, the other flies.
    struct Board
    {
        int n=0; bool going=false; int flyer=0; double t0=0.,v=0.;        // the how manieth jump, who is in the air, from when, how fast
        bool guess=false; double slip=0.; int good=0,perfect=0,top=0;     // nobody told him yet; what has to be set right; for the ears
        double pressed=-9.; double from=0.;                               // his last stamp; when it began to tip over
    } board;
    static constexpr double WipG=7.5,WipArm=2.7,WipLow=.34,WipHigh=1.36,WipMost=12.4;
    static double Airtime(double v);
    double Height(double t) const;                                        // of whoever flies, above the low end
    int First() const;
    double Tilt() const;                                                  // of the board: -1 place 0 is down, 1 place 1 is down

    // ---- The plank over the water (IslandSpelPlons.cpp): place 0 sits, place 1 throws.
    struct Tub
    {
        int n=0; double t0=-99.,flies=.6,py=0.,pz=0.; bool hits=false;    // the ball: when, how long, where it comes, and whether that is the target
        double fell=-99.; int dunks=0,misses=0; double wet=0.; int squirts=0,painted=0; double next=0.;
    } tub;
    static constexpr double PlonsFar=8.5,DiscY=1.75,DiscZ=2.15,DiscR=.42,FellLong=3.9; static constexpr int PlonsRound=3;
    void Disc(double t,double& y,double& z) const;                        // where the target is at that moment
    double Fell() const { return now-tub.fell; }
    int Hat() const { return (tub.n*7+tub.dunks)%7; }                      // what is on his head when he comes up

    // ---- The rope (IslandSpelTrek.cpp).
    struct Rope
    {
        enum Phase : uint8_t { Waits, Counts, Pulls, Mud, Washes };
        Phase phase=Waits; int n=0; double since=0.,at=0.,v=0.,drive[2]={}; int help[2]={}; int ends=0,seen[2]={},heaves=0;      // ends: 0, 1 that side goes in first; 2 the rope breaks
        double nextHelp=0.,told=-9.;
    } rope;
    static constexpr double TrekEdge=2.5; static constexpr int HelpMost=4;
    static double Lasts(Rope::Phase p,int ends);

    // ---- The swing that goes over the top (IslandSpelZwaai.cpp): place 0 sits, place 1 pushes.
    struct Swing
    {
        int n=0; double t=-99.,a=0.,w=0.,kick=0.; int kind=0;             // what somebody did last: when, at which angle (0 hangs, ahead is positive), how fast it went, and how hard he pushed. kind: 1 a push, 2 he was knocked over, 3 a leap
        double ra=0.,rw=0.,rt=0.,slip=0.,offX=0.,offZ=0.; bool away=false;                // how it goes now; away: whoever sat on it has let go
        double pushed=-9.,swept=-9.,wants=-9.,early=-9.,well=0.,over=-9.,pressed=-9.; int pushes=0,good=0,sweeps=0,loops=0,leaps=0,shoves=0,sat=0;
        double Angle() const { return ra+slip; }
        double Power() const;                                             // 0 it hangs, 2 it can just go over the top
    } swing;
    struct Leap { double x0=0.,z0=0.,vx=0.,vz=0.,flies=1.,x1=0.,z1=0.; int zone=0; };      // zone: the small hay, the big heap, the cushion
    static constexpr double ZwaaiTop=4.6,ZwaaiArm=3.95,LeapG=8.5,Bounce=1.35,LiesLong=2.5,WalksLong=1.7;
    Leap Leaps() const;
    double Ends() const;                                                  // how long it takes until he is back
    void Flight(double s,double& x,double& y,double& z,int& part,double& part01) const;      // part: 0 flies, 1 off the cushion, 2 lies, 3 walks back
    double Ripe() const;                                                  // until the seat is where he can push it

    // ---- Two in one cow (IslandSpelKoe.cpp): place 0 is the front, place 1 the back.
    struct Cow
    {
        enum Phase : uint8_t { Waits, Counts, Runs, Falls, Back };
        Phase phase=Waits; int n=0; double since=0.,x[2]={0.,-1.05},v[2]={},drive[2]={},slip[2]={},lift[2]={},fellX[2]={};      // both halves: how far, how fast, how hard he taps
        double sheep=-.5,sheepV=0.,flat=-9.,fellSheep=0.; int state=0,seen[2]={},heard[2]={-1,-1},cheered=-1; bool held=false;    // the sheep: how far, and until when it lies flat; state: 1 long and thin, -1 short and fat
        double tapped=-9.,stepped=-9.,together=-9.,called[2]={-9.,-9.}; int calls[2]={},inStep=0,stretches=0,bumps=0,tumbles=0;
    } cow;
    static constexpr double CowLong=1.05,CowMost=1.7,CowLeast=.62,CowRun=30.,PuddleX=25.5; static constexpr int Hurdles=3;
    static double Hurdle(int i);
    static double Hops(double x);
    static double Lasts(Cow::Phase p);
    void CowAt(int p,double& x,double& y,double& z,double& way) const;

    // ---- One step, and what is said.
    bool Use(Game& g);
    void Leave(Game& g);
    void Off() { if(me.on!=None) { me=Kid(); urgent[None]=true; left=now; } }
    void Hears(Game& g,const Spel& s);
    void Step(Game& g,Control& c,double dt);                              // he may take the keys
    void Puts(Game& g);                                                   // his own place in the world follows from where the toy has him
    void Tells(Game& g,Spel& s);
    void Shift(double by);                                                // another clock: every moment moves along
    void Watch(double lookX,double lookY,double wide,double& ex,double& ey,double& ez,double& yaw,double& pitch,double& fov) const;      // from where he sees it

    int gotIn=0,gotOut=0,swaps=0,wins=0;                                  // for the ears
    bool urgent[Toys]{};                                                  // that has to be said now
private:
    double clockWas=-1.,left=-1.e6,clash=0.; std::array<double,size_t(Toys)> lone{{-1.e9,-1.e9,-1.e9,-1.e9,-1.e9,-1.e9,-1.e9,-1.e9}};
    std::array<std::array<double,size_t(Spel::Delen)>,size_t(Friends)> heard{};
    void Kegel(Control& c,double dt); void Wipt(Control& c,double dt); void Plonst(Control& c,double dt); void Trekt(Control& c,double dt); void Zwaait(Control& c,double dt); void Koeit(Control& c,double dt); void Tumbles();
    void Throw(int lane,double y,double way,double speed); void Meets(Lane& l,bool big); void Falls(Lane& l,bool big);
    void TellsLane(Bag& b,int lane) const; bool HearsLane(Unbag& b); void TellsSwing(Bag& b) const; void HearsSwing(Unbag& b,int who); void TellsCow(Bag& b) const; void HearsCow(Unbag& b,int who,double at);
    void Jumps(int who,double t,double v,bool guess);
    friend struct SpelProbe;
};
}
