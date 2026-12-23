#pragma once
// What the wonders of the north do when he is there: a stone of ten tons that rocks, moles that look out of another heap each time, toadstools that light up one after another, the ribs
// of the whale that each have a tone, ice that breaks off the glacier, a floe that dips under him. No engine types: decided here, drawn and heard by IslandNoord.cpp.
// Nothing here can hurt him, nothing is against the clock, and everything comes back by itself. Metres, seconds, radians.
#include "IslandNoordHart.h"
#include <array>
#include <span>
#include <vector>
namespace island::noord
{
// Whoever can touch something: he, his father, the dog, whatever they drive.
struct Hand { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,half=.35; bool foot=true; };
struct Air { double time=0.,hour=12.,night=0.,wind=.3,rain=0.; bool horn=false; };             // horn: he sounds it now
// Something that happened this step, for the ears and the dust. tone: which note of a row (0 is the lowest), or which kind.
struct Sign { enum What : uint8_t { Tok, Peek, Hide, Note, Glow, Tune, Chime, Heap, Crack, Break, Plunge, Dip, Whirl } what; double x,y,z,much; int tone; };
struct Rocker { int id; double tx=0.,ty=0.,vx=0.,vy=0.; bool on=false; };              // how far it leans to x and to y
struct Moles { int from,many; int at=-1; double up=0.,wait=1.,look=0.; bool out=false; };   // one mole for every group of heaps; up: how far it is out, 0..1; look: where it looks
struct Ring { int id; double run=-1.,rest=0.; };                                        // run: how many of its toadstools burn, 0..Caps
struct Heap { int id; double flat=0.,again=0.; };                                       // 1: scattered all over the place
struct Ribs { int id; std::array<bool,18> in{}; };
struct Bell { int id; double next=0.; };
struct Lump { bool on=false,wet=false; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,size=1.,pitch=0.,roll=0.,yaw=0.,vp=0.,vr=0.,age=0.; int kind=0; double Shown() const; };      // ice that broke off
struct Dip { int floe=-1; double down=0.,v=0.,lx=0.,ly=0.; };                           // a floe somebody stands on: how far it is pushed down, and to which side it leans
// A snow devil: a whirl of loose snow (or of dust on the steppe) that wanders over the open field on a clear cold day. When he runs into it, it dances round him, and then it is gone.
struct Devil { bool on=false,dust=false; double x=0.,y=0.,z=0.,way=0.,age=0.,life=30.,high=6.,with=0.; double Shown() const; };
class Play
{
public:
    static constexpr int Caps=16,Lumps=40; static constexpr double Lean=.105;            // a rocking stone never leans further
    std::vector<Rocker> rockers; std::vector<Moles> moles; std::vector<Ring> rings; std::vector<Heap> heaps; std::vector<Ribs> ribs; std::vector<Bell> bells; std::vector<int> fronts;
    std::array<Lump,Lumps> lumps; std::array<Dip,4> dips; std::array<Devil,2> devils; std::vector<int> bobs; std::vector<Sign> signs;       // signs: of the last Step
    double nextBreak=25.;
    void Step(double dt,const Air& air,std::span<const Hand> hands);
    static void Bob(int floe,double time,double& down,double& lx,double& ly);             // every floe round him (`bobs`) goes up and down a hand's breadth with the swell, each at its own pace
    static int FloeAt(double x,double y);                                                // the floe under this spot, or -1
    static void Cap(const Wonder& ring,int k,double& x,double& y);                       // where the k-th light of a ring of toadstools burns
private:
    bool ready=false; double look=0.,nextDevil=12.; uint32_t dice=20261u; double Luck() { dice=dice*1664525u+1013904223u; return (dice>>8)/16777216.; }
    void Start(); void Crash(int front,std::span<const Hand> hands);
};
}
