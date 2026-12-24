#pragma once

// ZOEF, the little plane of the old airfield that does what his arms say. He stands on the yellow dot with a wand of light: where he points it rolls, after a
// moment it knocks down the pins, and with both arms up (jump) it races off, does something mad in the air with a tail of coloured smoke, and comes home to his feet.
// Whoever sits in it is carried along: his friend, or he himself while the man with the ear muffs waves. Which trick it is follows from how often it went, and
// the whole flight from the moment and the place where it began, so everybody sees the same with one message. Part of Game.werf (IslandWerf.h). No engine types.
// Pictures: IslandZwaaiShow.cpp; models: Tools/werf/zoef.py.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Zwaai
{
    struct V { double x=0.,y=0.,z=0.; };
    struct Body { V at; double yaw=0.,pitch=0.,roll=0.; };                            // pitch above zero: its nose up
    // ---- The field: a round floor of concrete beside the taxiway of the old town. North is where he stands, so that he looks over the plane at the runway.
    static constexpr double X=-124.,Y=-66.,Round=24.,Room=17.,Floor=3.06,SpotX=X,SpotY=Y-Round-1.6,ManX=X+3.4,ManY=SpotY-.4,HomeX=X,HomeY=Y+2.;
    static constexpr double PinX=X+11.,PinY=Y+3.,BallX=X-10.,BallY=Y+4.,StripY=-6.,Sky=15.;       // the pins, the great ball, over which line it does its tricks, and how high above the ground
    static constexpr double Nose=2.75,Half=1.0,High=2.3,ShedX=X+33.,ShedY=Y-6.,BenchX=X+13.,BenchY=SpotY+.2;
    static void Stand(Game& g);                                                        // the floor, the shed, the seat: what he stands on and bumps into

    // ---- On the ground.
    Body plane{{HomeX,HomeY,Floor},-1.5707963267948966,0.,0.}; double v=0.,spin=0.,prop=0.,idle=99.,nod=99.,knock=99.;                // spin: how fast it turns; prop: how fast its propeller goes, 0 to 1; nod: since it shook its nose because it could not go on
    enum class Arm : uint8_t { Down, Away, Come, Left, Right, Up };
    Arm arm=Arm::Down; int by=-1; double heard=99.;                                    // who waves: himself, or a friend (his number); and since when nothing came from him
    bool mine=false,show=false; double since=0.;                                                  // he waves himself; show: for the pictures, his arms stay as they are
    bool Waving() const { return mine || by>=0; }

    // ---- In the air: seconds since both arms went up. Everything follows from `began`, `count` and `from`.
    enum Trick : int { Loop, Rolls, Eight, Twice, Tricks };
    double t=1e6,began=-1e6; int count=0; Body from;
    bool Flies() const { return t<lasts; }
    double lasts=0.;
    int Which() const { return (count+Tricks-1)%Tricks; }
    int Smoke() const { return (count+5)%6; }                                          // the colour of its tail
    double Tricky(double at) const { const double q=(at-smokeFrom+1.8)/3.,r=(smokeTo+.8-at)/3.,k=q<r?q:r,u=k<0.?0.:k>1.?1.:k; return u*u*(3.-2.*u); }      // 0 to 1: how much of it is a trick now
    double TailFrom() const { return smokeFrom; }
    Body Where(double at) const;
    double Speed(double at) const;
    bool Smokes(double at) const { return at>smokeFrom && at<smokeTo; }

    // ---- Who sits in it: two places, one behind the other.
    int place=0; std::array<int8_t,8> mates{-1,-1,-1,-1,-1,-1,-1,-1}; double alone=0.;
    bool Other(int which) const { for(int8_t m:mates) if(m==which) return true; return false; }
    V Point(const Body& b,double x,double y,double z) const;                          // from the plane to the world
    V Sits(int which) const { return Point(plane,which?-.95:.12,0.,1.28); }
    V Calm(double at) const;                                                           // where it is without the loops and the rolls: for whoever films it

    enum class Say : uint8_t { Take, Give, Point, Nod, Rev, Off, Trick, Low, Land, Home, Pins, Ball, Aboard, Out, Toot };
    struct Event { Say what=Say::Take; double x=0.,y=0.,z=0.,size=1.; int which=0; };
    std::array<Event,32> ring; int events=0;
    void Tell(Say what,const V& at,double size=1.,int which=0) { ring[size_t(events&31)]={what,at.x,at.y,at.z,size,which}; ++events; }

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, Wave, In };
    Offer Near(const Game& g) const;
    bool Use(Game& g,Werf& w);                                                         // true: he got in (Wave is done here)
    enum Kind_ : int { Rolls_=3, Goes=4, Sitting=5 };                                  // Werf::Note::kind; 3 is the newest place of the plane while somebody waves
    void Hear(int kind,int which,double a,double b,double c,double d,double clock);
    void Keys(Game& g,Control& c);                                                     // before he walks: his arms do it now
    void Step(Game& g,Werf& w,const Control& c,double dt);
    bool Solid(double x,double y,double z,double radius,double tall) const;
    void Leave(Pose& p) const;
    void Start(double clock);                                                          // both arms up
private:
    struct Dot { V p; double s=0.,t=0.,v=0.; V up; };
    std::vector<Dot> way; double smokeFrom=0.,smokeTo=0.,turns=0.,rollFrom=0.,rollTo=0.; int planned=-1; Body plannedFrom;
    void Plan();
    bool Clear(const Game& g,double x,double y) const;
    double go=0.,steer=0.,send=0.,near_=0.,aimYaw=0.; bool jump=false,toots=false,stop=false,low=false,landed=false; V aim;
};
}
