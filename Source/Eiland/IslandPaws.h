#pragma once

// How a dog moves: every bone is worked out here, sixty times a second, from where it stands, how fast it goes and what
// it feels like doing. Nothing is played back. A paw that is put down stays where it is in the world until it is lifted
// again, so it never slides, on the flat, on stairs and in a bend. The pictures only copy the bones (IslandPetShow.cpp).
// No engine types. Metres and radians. The skeleton itself comes from Tools/pet/dog.py (IslandPaws.inl): in its own space the
// dog looks at -y, its left is +x, up is +z.
#include <array>
#include <cmath>
#include <functional>

namespace island
{
namespace paws
{
#include "IslandPaws.inl"
constexpr int BoneCount=int(Bone::Count);

struct V3 { double x=0.,y=0.,z=0.; };
struct M3 { double m[3][3]={{1,0,0},{0,1,0},{0,0,1}}; };
struct Bend { M3 r; V3 t; };                  // where a point of the standing dog goes

// What it looks like it is doing. Everything runs from 0 to 1 and is made smooth here: whoever sets it may jump.
struct Mood {
    double sit=0., lie=0., sleep=0., bow=0., sniff=0., dig=0., shake=0., swim=0., air=0., tuck=0.;
    double wag=0., pant=0., carry=0., happy=0., alert=0., stroke=0., head=0.;    // head: in the wind
    double sill=0.;                            // it sits inside and puts its neck out of the window
    double bark=0.;                            // seconds of the bark that is left
};
// Where it stands and where it looks. World metres, angles as in Pose.
struct Stance {
    double x=0.,y=0.,z=0.,yaw=0.;              // the ground under its middle
    double pitch=0.,bank=0.;                   // of what it stands on, or of its flight
    double speed=0.,vz=0.;                     // forwards, upwards
    bool flying=false;                         // no ground under the paws
    bool rides=false;                          // it sits in something: x, y and z are places in there, and the paws go along
    bool watching=false; double lookX=0.,lookY=0.,lookZ=0.;
    double curl=0.;                            // of the tail, for the breed
    double large=1.18;                         // the head, against the size it was made in
};
class Dog
{
public:
    using Ground=std::function<double(double,double,double)>;     // the height of the floor at a place, seen from a height
    void Step(const Stance& at,const Mood& wish,double dt,const Ground& floor);
    void Forget() { fresh=true; }                                 // it turned up somewhere else
    std::array<Bend,BoneCount> bones;
    // For Unreal: three rows of four for each bone, centimetres, y the other way.
    void Export(float* out) const;
    V3 World(Bone b,V3 rest) const;                               // where a point that belongs to a bone is now
    V3 paw[4];                                                    // hind left, fore left, hind right, fore right, in the world
    bool planted[4]{true,true,true,true};
    Mood now;                                                     // as it is shown
    double gait=0.,phase=0.;                                      // 0 walk, 1 trot, 2 gallop
    double slid=0.;                                               // how far a planted paw moved in the last step (for the test: nothing)
    int steps=0;                                                  // paws put down, for the sound
private:
    Stance on;
    bool fresh=true;
    double pace=0.,turn=0.,slopeP=0.,slopeB=0.,rise=0.,lift=0.,lastYaw=0.,lastZ=0.,lastV=0.;
    double lookYaw=0.,lookPitch=0.,tilt=0.,nextTilt=0.,wagging=0.,clock=0.,blink=2.,lid=0.,jaw=0.,panting=0.,tongue=0.,digging=0.,shaking=0.,paddling=0.,flop=0.,flopV=0.,earTwitch=0.,trailP=0.,trailV=0.,sway=0.,breath=0.,bounce=0.,bounceV=0.;
    struct Foot { V3 at,from; double t=0.,took=.2; bool down=true; bool quick=false; double high=0.; } foot[4];
    double Rand();
    unsigned seed=77u;
};
}
}
