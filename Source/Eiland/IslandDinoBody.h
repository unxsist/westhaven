#pragma once

// How the dinosaurs move: one mover for all of them, from the long-neck to the little one out of the egg. Every bone is worked
// out from where the animal stands, how fast it goes and what it feels like; nothing is played back. The bigger the animal, the
// slower everything goes, the way it is with real weight. A foot that is down stays where it is until it is lifted again.
// No engine types. Metres and radians. Skeletons: Tools/dino -> Tools/dino/table.py -> IslandDinoRig.inl; they look at -y,
// their left is +x, up is +z.
#include "IslandPaws.h"
#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace island
{
namespace dino
{
using paws::V3;
using paws::M3;
using paws::Bend;
// Up to Count: the dinosaurs of Dino-eiland. After it the other animals he rides on or meets (Tools/dieren, IslandDierenRig.inl); Count itself is nobody.
enum class Breed : uint8_t { Rex, Tric, Stego, Lang, Klein, Ptero, Baby, Count, Paard, Olifant, Beer, Lama, Draak, Vos, Hert, Otter, Welp, Kalf, Pinguin, Uil, Ooievaar, Zebra, Giraf, Leeuw, Leeuwin, Leeuwwelp, Stokstaart, Konijn, Krokodil, Aap, Eend, Eendje, Flamingo, Zeehond, Zeehondje, Toekan, Alle };
constexpr int BreedCount=int(Breed::Count), MostBones=33;

struct Joint { const char* name; int parent; double x,y,z; };
struct Ridge { double y,z; int a,b; double w; };              // the line he slides along: between which two bones it lies
struct Rig {
    const char* name; const Joint* joint; int count;
    double gape,lidturn;                                      // degrees: how far the mouth stands open in the model, how far a lid comes down
    double lidL[3],lidR[3],eye[3],mouth[3],seat[3],hind[3],fore[3];
    const Ridge* slide; int slides;
};
const Rig& Skeleton(Breed b);

// What it looks like it is doing: 0 to 1, made smooth here, so whoever sets it may jump.
struct Feel {
    double lie=0., sleep=0., sit=0., happy=0., dance=0., alert=0., stroke=0.;
    double open=0.;            // the mouth: 1 is as wide as it goes
    double chew=0.;
    double roar=0.;            // breast out, neck forward, arms wide
    double flap=0.;            // of the wings: how hard they beat
    double fold=0.;            // and whether they are folded
    double hiccup=0.;          // the whole animal jumps up a little
    double hoist=0.;           // the trunk of an elephant goes up
    double ears=0.;            // 1 flat back, -1 forward: it pricks them up
    double curl=0.;            // it lies rolled up like a fox, its nose under its tail
    double rise=0.;            // up on its hind legs
    double belly=0.;           // flat on its belly, its legs out before and behind it: that is how it slides
};
struct Place {
    double x=0.,y=0.,z=0.,yaw=0.,scale=1.;                    // the ground under its middle
    double speed=0.,pitch=0.,bank=0.;                         // pitch: nose up. Only for what flies
    bool flying=false;
    bool watching=false; V3 look;                             // it looks at this
    double reach=0.; V3 to; double nose=0.;                   // the mouth goes there; `nose`: how far the head points down then
};
class Body
{
public:
    using Ground=std::function<double(double,double)>;
    explicit Body(Breed b=Breed::Rex) { Make(b); }
    void Make(Breed b);
    void Step(const Place& at,const Feel& wish,double dt,const Ground& floor);
    void Forget() { fresh=true; }                             // it turned up somewhere else
    std::array<Bend,MostBones> bones;
    void Export(float* out) const;                            // three rows of four for each bone, centimetres, y the other way
    V3 World(int bone,V3 rest) const;                         // where a point that belongs to a bone is now
    M3 Turn(int bone) const { return bones[size_t(bone)].r; }
    V3 Mouth() const { return World(trunk.empty()?head:trunk.back(),mouthAt); }
    V3 Out(V3 p) const; V3 In(V3 w) const;                    // from its own space to the world and back
    // A place along the back, 0 at the head and 1 at the end of the tail, and the way down there.
    V3 Slide(double s) const; double SlideLong() const;
    int Find(const char* name) const;
    const Place& Where() const { return on; }
    Breed breed=Breed::Rex;
    int feet=0;
    V3 foot[4]; bool planted[4]{true,true,true,true};
    double slid=0.;                                           // how far a planted foot moved in the last step
    double phase=0.,high=1.;                                  // high: of the hips, in its own size
    double beat=0.;                                           // strides a second
    int falls=0; V3 fallAt[4]; double fallHard[4]{};          // feet put down, for the dust and the sound
    double wing=0.;                                           // where the wings are in their beat
    int beats=0;                                              // wing beats
    Feel now;
    int head=0;
    double sunk=0.;                                           // how far the sole of a leg fell short of the ground
private:
    struct Leg { int up=0,low=0,end=0,toes=-1; bool fore=false,hoof=false; double q=1.; V3 sole,pole; double la=0.,lb=0.,tail=0.; };
    const Rig* rig=nullptr;
    std::vector<Leg> legs; std::vector<int> neck,tail;
    int hips=0,back=-1,chest=0,jaw=0,arm[2]{-1,-1},eye[2]{-1,-1},lids[2]{-1,-1},ear[2]{-1,-1},wingAt[2]{-1,-1},wingLong=0;
    std::vector<int> trunk; std::array<double,8> trunkNod{},trunkYaw{}; double flick[2]{},flickNext=1.;
    V3 mouthAt;
    Place on;
    std::array<M3,MostBones> R; std::array<V3,MostBones> T;
    bool fresh=true,jumped=false;
    double pace=0.,turn=0.,lastYaw=0.,lastZ=0.,lift=0.,slope=0.,tilt=0.,clock=0.,breath=0.,blink=2.,lid=0.,mouth=0.,trot=0.,run=0.;
    double lookYaw=0.,lookPitch=0.,bendA=0.,bendB=0.,bendY=0.,nod=0.,reached=0.,glance=0.,glanceUp=0.,nextGlance=1.,wag=0.,chewing=0.;
    double trailY=0.,trailYV=0.,trailP=0.,trailPV=0.,jolt=0.,joltV=0.,beatNow=0.;
    struct Foot { V3 at,from; double t=0.,took=.2; bool down=true,quick=false; } step[4];
    unsigned seed=77u;
    double Rand() { seed=seed*1664525u+1013904223u; return double(seed>>8&0xffffff)/16777216.; }
    V3 Rest(int b) const { const Joint& j=rig->joint[b]; return {j.x,j.y,j.z}; }
    void Child(int b,const M3& local);
    void Legs(const Place& at,double dt,const Ground& floor,double duty,double moving,double u);
    void Wings(const Place& at,double dt);
    void Rob(const Place& at,double dt,const Ground& floor);      // the seal: no legs, one long wave
    void Trunk(const Place& at,double dt,double moving);
    void Feathers(double hard,double folded,double bank);      // the wings of a dragon
};
}
}
