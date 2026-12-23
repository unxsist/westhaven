#pragma once

// The Boemterrein: the press that is a hungry mouth, the flat and the chimney that he may blow up and that build themselves again, and the two cannons
// that shoot balloons full of paint. Nothing is lost here and nobody gets hurt: what is squeezed flat pops back, what falls down stands up again, and the
// blast only blows whoever stands too close a little way off. Where every piece of the flat is follows from the seconds since the plunger went down, so
// two who play together see the same; what somebody does himself is told (`Werf::told`). Part of Game.werf (IslandWerf.h). No engine types. The pictures
// are in IslandSloopShow.cpp, the place is laid out in IslandSloop.inl; the models (Tools/werf/sloop.py) read their measures from this file.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Sloop
{
    struct Spot { double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,size=1.; };           // pitch and roll: forward and sideways over; in the world

    // ---- The press, seen from the middle of the ground (BoomX, BoomY). Its mouth looks north, to whoever comes in, and is open at the back as well.
    static constexpr double HapX=-36.,HapY=-40.,HapHalf=2.9,HapDeep=4.6,HapHigh=4.7,HapWall=2.4;
    static constexpr double LeverX=8.4,LeverY=-2.;                                   // the handle for whoever helps, seen from the press
    struct Mouth { double t=99.; int kind=0,count=0; bool empty=true; double look=0.,near=0.; } hap;      // kind 0: chews, 1: sneezes, 2: bites air
    double flat=0.; int flatRide=-1; double popped=9.;                               // seconds that his ride stays flat, and since it popped back
    double Jaw() const;                                                              // 1 wide open, 0 shut
    double Squash() const;                                                           // 1 as it was, .3 as flat as it gets
    static constexpr double Slam=.16,Chewed=1.75,Sneeze=1.05,FlatFor=14.;
    void Bite(Game& g,int kind);

    // ---- The flat and the chimney.
    static constexpr double FlatX=-16.,FlatY=96.5,Bay=4.4,Storey=3.2,FlatDeep=9.;    // six bays wide, five storeys high
    static constexpr int Bays=6,Storeys=5;
    static constexpr double PipeX=46.,PipeY=98.,PipeHigh=26.; static constexpr int Rings=8;
    static constexpr double KnobX=4.,KnobY=52.,KnobGap=2.6;                          // the bunker; the red plunger to the left of its middle, the blue one to the right
    static constexpr double Bang=3.2,Rest=15.,Back=5.4,Whole=Rest+Back;              // seconds: the siren, then the bang; when it starts to rise, and how long that takes
    struct Fall { double t=99.; int count=0; bool both=false; } falls[2];            // 0 the flat, 1 the chimney
    static constexpr int Panels=Bays*Storeys*2+Storeys*4,Slabs=Storeys*3,Pieces=Panels+Slabs;
    static int Side(int k);                                                          // 0 front, 1 back, 2 left, 3 right, 4 a floor
    Spot Piece(int k) const;                                                         // where one of the pieces of the flat is
    Spot Ring(int k) const;                                                          // and of the chimney
    double Heap() const;                                                             // how much of the heap of rubble lies there, 0 to 1
    double High() const;                                                             // the roof of the flat above the ground
    double Shiver() const;                                                           // it giggles before it goes, 0 to 1
    static constexpr int Things=64;
    enum class Inside : uint8_t { Balloons, Ducks, Popcorn, Everything };            // what was in it this time
    Inside Holds() const { return falls[0].both?Inside::Everything:Inside(falls[0].count<=0?0:(falls[0].count-1)%3); }
    bool Thing(int i,Spot& at) const;                                                // what flew out of it
    bool Push(Game& g,int which,bool told=false);
    double Wait(int which) const { const Fall& f=falls[which]; return f.t<Whole?Whole-f.t:0.; }

    // ---- The paint cannons, the white wall, and what is on it.
    static constexpr double GunX=30.,GunY[2]={42.,54.},GunZ=1.2,GunLong=2.6,GunHigh=1.55;     // GunZ: the floor of the platform above the ground
    static constexpr double WallX=50.,WallFrom=16.,WallTo=66.,WallHigh=8.;
    struct Gun { double yaw=0.,pitch=.2,kick=0.,load=0.; int colour=0; } guns[2];
    struct Shot { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,age=99.; int colour=0; bool mine=false; };
    std::array<Shot,24> shots; int shot=0;
    struct Splat { double x=0.,y=0.,z=0.,nx=0.,ny=0.,nz=1.,turn=0.,size=1.,age=1e9; int colour=0,on=0; };    // on: 1 on the flat, 2 on the chimney
    static constexpr int MostSplats=220;
    std::array<Splat,MostSplats> splats; int splat=0;
    static constexpr int Colours=6; static constexpr double Speed=50.,Weight=7.;
    double keys=0.;                                                                  // left and right on the keys turn it too
    int gun=-1;                                                                      // the cannon he stands at
    Spot Muzzle(int which) const; Spot Stands(int which) const;
    void Fire(Game& g,Werf& w,int which,double yaw,double pitch,int colour,bool mine);

    // ---- What happened, for the pictures and the sounds.
    enum class Say : uint8_t { Snap, Chew, Burp, Sneeze, Sniff, Air, Pop, Plunge, Siren, Charge, Crash, Thud, Plop, Ready, Giggle, Shoot, Splash, Colour, Finale, Steps };
    struct Event { Say what=Say::Snap; double x=0.,y=0.,z=0.,size=1.; int which=0; };
    std::array<Event,48> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int which=0) { ring[size_t(events%48)]={what,x,y,z,size,which}; ++events; }

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, Lever, Flat, Pipe, Gun };
    Offer Near(const Game& g) const;
    bool Use(Game& g,Werf& w);
    void Hear(Game* g,int kind,int which,double a,double b,double c,double d);
    enum Kind_ : int { Bitten=30, Pushed=31, Shoots=32 };                             // Werf::Note::kind
    void Settle(const Game& g);                                                            // finds its walls among those of the world
    void Step(Game& g,Werf& w,const Control& c,double dt);
    int flatWall=-1,pipeWall=-1,lieWall=-1;                                          // which blocks of Game::walls they are: the flat, the chimney, and where that lies
    bool awake=false; double clock=0.;
    int waiting=-1,heard=0;                                                          // somebody pulled the handle, or a friend pushed: done in the next step
private:
    bool armed=true,held=false; double heldX=0.,heldY=0.,heldYaw=0.,heldSpeed=0.; bool blew[2]={false,false}; int pending[3]={-1,-1,-1};
    void Paint(Game& g,Werf& w,double dt); void Tumble(Game& g,double dt); void Eat(Game& g,double dt);
    void Mark(const Game& g,double x,double y,double z,double nx,double ny,double nz,int colour,int on);
};
}
