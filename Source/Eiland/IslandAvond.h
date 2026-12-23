#pragma once

// The other evenings of the stadium: monster trucks over car wrecks, football with cars and a giant ball, a concert where he plays the
// drums, and tractor pulling. What drives here drives of itself, takes turns, and gets out of his way; he joins in with whatever he sits in.
// Nobody loses: whatever he does for a while ends in a cup.
//
// No engine types and nothing of Game: Tests/Avond.cpp plays it. Metres, seconds, radians. The middle of the pitch is (0,0), its grass is z=0.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
namespace avond
{
enum class Kind : uint8_t { None, Monster, CarBall, Concert, Pull, Count };
constexpr int People=4, MostRigs=6, MostWrecks=12;

// Somebody of flesh and blood: on foot or in a ride.
struct Him
{
    bool here=false,foot=true,air=false;
    double x=0.,y=0.,z=0.,yaw=0.,speed=0.;
    double half=.3,nose=.3;                        // half as wide and half as long as what he sits in
    bool press=false;                              // on foot: kicks the big ball
    double aim=0.;
    // ---- what the evening gives him
    double up=0.,fromX=0.,fromY=0.,high=0.;        // his jump: seconds in the air, where it began, how high
    double touch=0.;                               // until he can bump into the same thing again
};
// What drives of itself.
struct Rig
{
    double x=0.,y=0.,z=0.,yaw=0.,speed=0.,vz=0.,pitch=0.,roll=0.;
    double squat=0.,squatV=0.;                     // how far it sinks through its springs
    double rear=0.,rearV=0.;                       // on its hind wheels
    double lean=0.,leanV=0.;                       // over to the side after a bump
    double vx=0.,vy=0.;                            // pushed aside, on top of its own driving
    double way=0.,steer=0.;                        // metres rolled, and where the front wheels point
    double homeX=0.,homeY=0.,homeYaw=0.;
    bool air=false,gone=false; double fly=0.;
    int look=0,team=0;                             // which body it has, and which colours
    int step=-1; double rest=0.,spin=0.,stuck=0.;  // where it is in its tour, and how long it still waits
    double honk=0.;
};
struct Wreck { double x=0.,y=0.,yaw=0.,flat=0.,hop=0.,hopV=0.,since=0.; int look=0; };
struct Bal { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.; double qx=0.,qy=0.,qz=0.,qw=1.; double squash=0.; };
enum class Says : uint8_t { None, Go, Crunch, Land, Big, Horn, Bump, Boing, Goal, Theirs, Cup, Hook, Strain, Off, Full, Drum, Beep, Count };
struct Word { Says what=Says::None; int who=-1; double x=0.,y=0.,z=0.,hard=0.; };

constexpr double BallR=1.5;                        // of the giant ball
constexpr double EndX=53., SideY=35.;              // where it bounces back
constexpr double StageX0=30.,StageX1=46.,StageY=11.,StageH=1.15,StageRamp=5.;      // the stage, and the slopes at both ends of it
constexpr double DrumX=38.4,DrumY=0.;              // where the drummer sits, looking to -x
constexpr double SledX=-36.,FullPull=80.;          // where the sled waits, and how far is all the way
constexpr double Bpm=112.;

class Arena
{
public:
    Kind kind=Kind::None;
    double rise=0.;                                // 0 to 1: how far what stands on the pitch has come up out of it
    std::array<Rig,MostRigs> rigs; int rigCount=0;
    std::array<Wreck,MostWrecks> wrecks; int wreckCount=0;
    std::array<Him,People> him;
    Bal ball;
    double clock=0.;
    int score[2]={0,0};
    int stars=0;                                   // towards the cup: jumps, goals or pulls
    int cups=0;                                    // of this evening
    double feast=0.;                               // seconds of joy left
    double heat=0.;                                // 0 to 1, for the crowd
    double best=0.,last=0.;                        // metres: of the jump or the pull, for the screen
    std::vector<Word> words; int said=0;           // whoever reads them empties it; said counts on
    bool guest=false;                              // another PC decides; this one only moves on

    void Start(Kind what,uint32_t luck=1u);
    void Close() { Start(Kind::None); }
    void Step(double dt);
    double Raised(double x,double y) const { return rise>0. && kind!=Kind::None?rise*Shape(kind,x,y)+Heap(x,y):0.; }
    static double Shape(Kind what,double x,double y);          // what stands on the pitch, without the wrecks
    // Against something that stands there: a parked truck, the front of the stage. Out of it is always free.
    bool Solid(double x,double y,double z,double radius,double fromX,double fromY) const;

    // ---- The sled of the tractor pull.
    struct Sled { double x=SledX,y=0.,yaw=0.; double box=0.; int by=-1; double gone=0.,slow=0.,home=0.,limit=0.,was=0.,chain=0.; } sled;    // by: a rig, or MostRigs+i for one of the people
    int pulls=0;
    double Hold(int who,double speed) const;       // how fast he may go now with the sled behind him, at most; large: no sled
    // ---- The drums.
    int drummer=-1;                                // one of the people
    double Beat() const { return clock*Bpm/60.; }  // the music counts from the start of the evening
    double hits=0.;                                // how much is being drummed
    // A blow on the drums. When does it sound: at once, or so many seconds later, so that it is always in time.
    double Drum(int who,int which);
    bool Strike(int& which);                       // it sounds now: true once for every blow

    int Pack(uint8_t* into,int room) const;
    bool Unpack(const uint8_t* from,int size);
private:
    uint32_t dice=1u; int whose=0; double next=0.; bool waits=false; double back=0.,idle=0.;
    struct Blow { double at=0.; int which=0; }; std::vector<Blow> blows; int lastSlot=-1;
    double Chance() { dice=dice*1664525u+1013904223u; return double(dice>>8&0xffffff)/16777216.; }
    void Say(Says what,int who,double x,double y,double z,double hard=0.) { if(words.size()<64) { words.push_back({what,who,x,y,z,hard}); ++said; } }
    double Heap(double x,double y) const;          // the wrecks
    void Roll(Rig& r,double go,double steer,double dt);       // one step of something with wheels: over the ramps, through the air, down again
    bool Go(Rig& r,double x,double y,double pace,double near,double dt);
    void Bounce(Rig& r,double x,double y,double hard);
    void Apart(double dt);                         // they never drive into him or into each other
    bool Clear(const Rig& r,double ahead) const;   // nobody on its way
    void Monsters(double dt); void Balls(double dt); void Pulls(double dt); void Music(double dt);
    void Tour(int i,double dt);
    void Crush(double x,double y,double z,double yaw,double half,double nose,int who);
    void Hit(double x,double y,double z,double yaw,double half,double nose,double tall,double vx,double vy,int team,int who,double help);
    void Kickoff(bool jump);
    void Win();
};
}
}
