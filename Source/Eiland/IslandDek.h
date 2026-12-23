#pragma once

// To play on the pool deck of his cruise ship: a climbing wall with a bell at the top of every rope, a wave he can surf on, chessmen as big as his little
// brother that fall over and jump up again, and a basket that never misses. Places in the ship's own metres (z 43 is the deck). No engine types: Tests/Dek.cpp.
#include <array>
#include <vector>

namespace island
{
class Game; struct Control;

struct Dek
{
    enum Does : unsigned char { Nothing, Climb, Surf };
    static constexpr double Deck=43.;
    Does does=Nothing;
    double at=0.;                                   // since when
    // ---- The climbing wall: his place on it, sideways and how high his feet are.
    static constexpr double WallY=123.30,WallHalf=5.9,WallTop=6.95,Rope0=-4.8,RopeStep=3.2,RoofZ=52.;
    double across=0.,high=0.,climbed=0.;            // climbed: metres of hand over hand, for the figure
    double off=0.,offSpeed=0.,sideSpeed=0.;         // swung away from the wall on his rope
    bool lowering=false;                            // E: down on the rope
    int bell=-1,rung=0,rang=0;                      // the bell he hangs beside; which of the four he has rung; how often one rang
    double pushing=0.;                              // how long he has wanted to go on up at the top
    bool over=false;                                // this step he went over the edge, onto the roof
    int kicks=0;                                    // how often he jumped away from the wall
    // ---- The wave: u from its middle (+ is east), w up the wave from its foot.
    static constexpr double WaveX=-13.1,WaveY=42.,WaveHalf=4.05,WaveLow=1.,WaveHigh=12.9;
    double u=0.,w=0.,vu=0.,vw=0.,air=0.,vair=0.,carve=0.;
    double trick=0.,trickTime=0.; int trickKind=0,trickWay=1;       // 0 no trick, else how far it is, up to 1. Kinds: turn, somersault, double turn
    int tricks=0,launches=0,splashes=0; double splashed=0.;         // counts for the sounds, and how hard he came down
    static double Wave(double w);                   // the water above the deck there
    static double Steep(double w);                  // and how much it rises
    // ---- The chessmen.
    struct Man { double x=0.,y=0.; int kind=0; bool black=false; double tilt=0.,way=0.,turn=0.,vt=0.,up=0.,vup=0.,dx=0.,dy=0.,vx=0.,vy=0.,spin=0.,down=0.,wait=-1.; int hops=0; bool still=true; };
    static constexpr double ChessX=14.4,ChessY=112.5,Square=.48;
    std::array<Man,32> men; bool set=false;
    static double Tall(int kind);
    int clacks=0,jumps=0,parties=0; double clacked=0.;             // for the sounds
    bool chessBusy=false;                           // something moves there
    struct Push { double x,y,z,vx,vy,r; };          // whoever walks through them, in the ship's own metres
    std::vector<Push> pushes;                       // friends and dogs: filled by whoever knows them, every picture
    double wasX=0.,wasY=0.;
    // ---- The basket.
    struct Shot { double t=-1.,time=1.,x=0.,y=0.,z=0.; int side=1,kind=0; bool in=false; double bx=0.,by=0.,bz=0.,vx=0.,vy=0.,vz=0.; };
    std::array<Shot,3> shots; int thrown=0,scored=0,rims=0; double throwing=0.;
    static constexpr double HoopX=11.07,HoopY=114.,HoopZ=46.2;

    bool Begin(Game& g,const char* nook);           // one of mine?
    void Keys(Game& g,Control& c);                  // E and the jump key are mine while he is busy
    bool Step(Game& g,const Control& c,double dt);  // true: he is busy here, nothing else moves him
    void Around(Game& g,double dt);                 // chessmen and balls, whatever he does
    void Party(double x,double y);                  // the chessmen come alive
    void Throw(double x,double y,double z,double yaw);
    void Stop(Game& g);
    void Set();                                     // the chessmen on their squares
private:
    bool use=false,jump=false;
    void Climbing(Game& g,const Control& c,double dt);
    void Surfing(Game& g,const Control& c,double dt);
    void Men(Game& g,double dt);
    void Balls(double dt);
};
using DekGame=Dek;                                  // for whoever has a `Dek` of its own
}
