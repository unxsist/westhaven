#pragma once
// The lens on the island of blocks: over his right shoulder, so that he does not stand in front of what he points at. In a gallery it comes closer by itself; it is never in a
// block, not even for one picture, and it comes and goes without a jerk. Plain arithmetic: Tests/Blok.cpp walks through the mine with it.
#include "IslandBlokIn.h"

namespace island::blok
{
struct Oog
{
    double x=0.,y=0.,z=0.;                                     // where the lens is: metres from the corner, z above the sea
    double ver=4.4,op=0.,opv=0.,zij=.5,hoog=.4,hoogte=0.;      // how far behind him, his height as the lens follows it, how far beside and above his head
    bool vers=true;                                            // begin anew
    double zoom=1.;
    double achter=0.;                                          // how long something slim has stood between them
    // He stands at (x,y,z), looks to yaw and pitch, and is so tall (1 as always).
    void Stap(const Grond& g,double hx,double hy,double hz,double yaw,double pitch,double lang,double dt);
private:
    double was=0.,klim=0.;                                     // his height a picture ago, and how fast he climbs
    double wasX=0.,wasY=0.,wasYaw=0.,staat=0.,naast=0.;        // where he was, how long he stands still, and how far the lens came past what stands beside it
};
constexpr double OogVer=4.4;
}
