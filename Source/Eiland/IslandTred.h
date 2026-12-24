#pragma once

// How the hero stands and goes. The movement itself is that of real people, recorded (IslandOpname.inl): their backs, their arms, and also the
// way their feet go. What a recording cannot know is worked out here, every picture anew:
//  - a foot that is put down stays where it is in the world until it is lifted again. It rolls over its ball, or turns on it, and never
//    slides: not when he sets off, not in a bend, not on stairs. Where it comes down follows from where he will be by then;
//  - standing still he steps after himself when he turns, one foot and then the other;
//  - from one movement into another every bone keeps the speed it had: nothing starts or stops from one picture to the next;
//  - his body sinks through his knees when he lands, floats over the steps of a staircase, and turns a moment after he is steered.
// The simulation knows nothing of it: where he is and how fast he goes stays exactly as it was, and so does the camera.
// No engine types. Metres and radians; the figure looks along +y, its left is +x, up is +z (Unreal's space of the mesh, but in metres).
#include <cmath>
#include <functional>

namespace island
{
namespace tred
{
struct V { double x=0.,y=0.,z=0.; };
struct Q { double x=0.,y=0.,z=0.,w=1.; };

// How far one whole stride of the simulation brings him (IslandSim.cpp, motion.stride). The feet keep the same time, and so do the sounds.
double Stride(double speed);

constexpr int Most=96;                             // bones at most

// From one movement into another without a jump: what is drawn keeps its place and its speed, and the difference dies away.
class Flow
{
public:
    // `turn` and `shift` are the new pose, bone by bone against its parent, and come back as they are drawn. `soon` is the same movement
    // a moment later (`ahead` seconds): the speed it has by itself. `cut`: from here on it is another movement; `rate`: how quickly the
    // difference goes (a second to the minus one) and `lazy` by how much less for each bone (1 = as given).
    void Step(Q* turn,V* shift,int turns,int shifts,const Q* soon,double ahead,bool cut,double rate,const float* lazy,double dt);
    void Forget() { fresh=true; }
private:
    bool fresh=true;
    Q was[Most]; V left[Most],pace[Most],drawn[Most];         // left: the turn that is still to go (axis times angle); drawn: how fast it turned
    V put[8],far[8],farPace[8],ran[8];
};

struct Limb { int hip,knee,ankle,toe; };
struct Body                                         // where the bones of the legs are in the lists, and the figure at rest
{
    Limb leg[2];                                    // left, right
    int pelvis=0,bones=0;
    const V* rest=nullptr;                          // metres
};

// How the feet of somebody real go in one kind of stride, measured from recordings and brought to his size (Tools/hero/opname/maak.py). Metres and radians.
struct Tread
{
    float duty,front,back,side,yaw;                 // the part of a stride that a foot stands; how far it comes down ahead of his hips and leaves behind them; how far beside the middle; toes out
    float go[25],high[25],out[25],tip[25],turn[25]; // through the air: how far it has come (0 to 1), how high, how far outward, heel up, and turned
    float roll[17];                                 // on the ground: from the heel to the toes
};

struct On                                           // what is asked of him in this picture
{
    const Tread* tread=nullptr;                     // how his feet go at this speed
    double dt=0.;
    Q turn; V at;                                   // from the space of the mesh to the world, as he is drawn
    double phase=0.;                                // of his stride: 0 = the left heel comes down, .5 = the right one
    double speed=0.;                                // metres a second ahead
    bool goes=false;                                // he walks or runs
    bool ground=true;                               // he stands on something
    bool own=true;                                  // the feet are ours; or else they belong to the movement (a dance, a swim)
    bool plain=false; V home[2]; double toes[2]={0.,0.};          // he just stands or goes: where his feet are when he stands, and which way they point
    bool water=false;                               // there is no ground to keep out of
    double climb=0.;                                // metres a second up or down, in the air
    std::function<double(double,double,double)> floor;          // the height of the ground at a place, seen from a height
};

class Walker
{
public:
    // The height and the heading he is drawn with, from those of the simulation.
    double Height(double z,double climb,bool ground,double dt);
    double Heading(double yaw,double dt,double rate=30.);
    // The bones of the whole figure in the space of the mesh (metres), as the movement has them: the legs are put on the ground, and all
    // of him goes down as far as they need.
    void Step(const On& on,const Body& body,Q* turned,V* place);
    void Forget() { fresh=freshZ=freshYaw=true; }
    // For the tests and the sound.
    struct Foot
    {
        bool down=true,over=false,odd=false; double soak=0.;      // soak: seconds for the first step out of the water
        double x=0.,y=0.,z=0.,yaw=0.,tip=0.;        // the flat place under the ankle in the world, and how far the heel is up
        double fx=0.,fy=0.,fz=0.,fz0=0.,fyaw=0.,ftip=0.;   // where the step began
        double s=0.,u0=0.,took=.25,nudge=0.,up=0.,swapped=9.; bool timed=false; double lands=0.,since=9.;
        double slopeP=0.,slopeR=0.,aside=0.,twist=0.;
        V ankle,ran,axis,axisOff; Q turn; V off,offPace,offTurn,offSpin;
        double slid=0.;                             // how far it slid while it was down, in this picture
    } foot[2];
    double sunk=0.;                                 // how far his body is lower than the movement has it
    double knock=0.;
private:
    bool flew=false,fresh=true,freshZ=true,freshYaw=true,owned=false,grounded=true,swam=false;
    double zs=0.,zv=0.,zg=0.,lastZ=0.; double yawOff=0.,yawV=0.,lastYaw=0.;
    double ax=0.,ay=0.,steps=0.,vx=0.,vy=0.,lastX=0.,lastY=0.,lastPhase=0.,beat=0.,drop=0.,bounce=0.,bounceV=0.,lastClimb=0.,quiet=0.,ready=0.,stands=1.;
};
}
}
