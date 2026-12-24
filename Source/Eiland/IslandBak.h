#pragma once

// The window on the sea: the corner of the terminal where he arrives is one great aquarium. Two schools of fish swim along with whoever walks past, they jump when he jumps, and when he
// knocks on the glass they shoot apart and come back as a drawing: a heart, a car, a star. Two at the glass have a school each; if they knock together it is one heart as high as the
// window. A turtle comes to look at who stands still, and a crab walks along on the sand.
// Places in the ship's own metres (the quay is z 3.03). No engine types: Tests/Bak.cpp. The model is Tools/ship/bak.py.
#include <array>
#include <vector>

namespace island
{
struct Bak
{
    // ---- The water: along the window (u: from the hall, round the corner, to the east), away from the wall at the back (w: the glass is at Deep) and up.
    static constexpr double Ground=3.03,Deep=5.,WallX=56.,WallY=-37.,Round=1.6,South=-28.5,East=75.9,Leg=6.9,Bend=6.,Long=Leg+Bend+(East-WallX-Round),Low=.35,High=5.15,Side=.45,Back=.35,Front=.40;
    struct Spot { double x=0.,y=0.,z=0.,yaw=0.; };
    static Spot At(double u,double w,double up);          // yaw: the way along the window
    static void Of(double x,double y,double& u,double& w);
    // ---- Who swims there.
    enum Sort { Gold, Blue, Yellow, Striped, Parrot, Sorts };
    static constexpr int School=44,Many=2*School+10+8+6,First[Sorts+1]={0,School,2*School,2*School+10,2*School+18,Many};
    struct Fish { double u=0.,w=0.,z=0.,vu=0.,vw=0.,vz=0.,yaw=0.,pitch=0.,beat=0.,a=0.,b=0.,c=0.; };     // yaw counts from the way along the window
    std::array<Fish,Many> fish;
    struct Turtle { double u=20.,w=1.9,z=3.,vu=.4,vw=0.,vz=0.,yaw=0.,pitch=0.,beat=0.,rest=8.,stays=-1.; int with=-1; } turtle;
    struct Crab { double u=Leg+Bend+3.,up=0.,vup=0.,v=0.,in=0.,wave=-1.; } crab;                        // in: how deep in the sand
    // ---- Who looks.
    struct Watcher { int who=-1; double u=0.,far=0.,up=0.,eye=1.2,v=0.,since=0.,still=0.; bool seen=false; };
    std::vector<Watcher> watchers;                        // in the order in which they came
    // ---- The drawings.
    enum Drawing { Heart, Car, Star, Smile, Rocket, Whale, Drawings };
    struct Show { int what=-1; double u=0.,age=0.,size=1.; bool both=false; }; std::array<Show,2> shows;             // one for each school, or one for both
    static constexpr double Flees=.55,Holds=7.5;
    struct Event { enum What { Knock, Drawn, Together, Hello, Hop } what=Knock; double u=0.,z=0.; int kind=0; }; std::vector<Event> events;
    int knocks=0,hearts=0,hellos=0; double time=0.;

    Bak();
    // who, x, y and z of the feet, how high above the ground: everybody, he himself is 0.
    void Friends(const std::vector<std::array<double,5>>& at,double dt);
    void Knock(int who,double u);
    void Step(double dt);
    bool Watched() const { return !watchers.empty(); }
    static int Points(int drawing);                       // how many strokes; for the test
private:
    struct Tap { int who=-1; double t=-99.,u=0.; } last;
    bool drawn[2]={};
    const Watcher* Whose(int school) const;
    void Aim(int i,double& u,double& w,double& z,double& fast) const;
    bool OnLine(int drawing,double part,double along,double& x,double& y) const;
};
}
