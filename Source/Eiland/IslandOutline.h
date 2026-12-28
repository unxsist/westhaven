#pragma once

// The whole ride is solid. The circles in the middle and at the nose (Crash::Met) make him bounce and slide; here is the real outline
// of every ride seen from above, from its own model (IslandOutline.inl), and what keeps the corners, the flanks, the tail and the
// wings of it out of whatever stands fast. Plain arithmetic in metres, like the rest of the simulation.
#include "IslandSim.h"

namespace island
{
// A convex shape seen from above, going round against the clock, between two heights above the ground it stands on.
struct Rim {
    static constexpr int Most=16;
    double low=0.,high=0.;
    int count=0;
    double x[Most]={},y[Most]={};              // the corners, from the place of the ride: ahead and to the left
    double nx[Most]={},ny[Most]={},off[Most]={};   // the side that starts at that corner: which way is out, and how far out it lies
};
struct Outline {
    int count=0;
    Rim rims[3];                               // the body; of an aircraft with wings those as well, and the tail
    double reach=0.;                           // from its place to the furthest corner
    double round=1.;                           // how unwilling it is to turn, in square metres
};
const Outline& OutlineOf(const Model& ride);

// One place where an outline is in something: how deep, how deep it was before this step, which way is out, and where they touch.
// `shore`: it is the land itself, and `land`: steep land, as hard as a wall. `fell`: he came into it from above (1) or from below (-1), and not from the side.
// `mine`: it is a side of the ride against the corner of a wall, and not the other way round.
struct Dent { double deep=0.,was=0.,nx=0.,ny=0.,x=0.,y=0.; bool mine=false; int post=-1; bool land=false,shore=false; int fell=0; };
bool Dented(const Rim& rim,const Pose& p,const Pose& was,const Block& b,Dent& d);
// The height at which this ride would meet that wall: on a slope its nose is higher than its tail. False when it passes over or under it.
bool Meets(const Rim& rim,const Pose& p,double reach,const Block& b);
namespace oud { bool Meets(const Rim& rim,const Pose& p,double reach,const Block& b); }        // as it was in package 8, for Game::wens.oud
// For the tests: how deep a ride is in anything that stands fast, walls and railway.
double Buried(const Game& g,Vehicle ride,const Pose& p,int* wall=nullptr);
// The shortest way aside, at most `far`, to where all of it is clear of everything: for what was shoved or tilted into something. False when there is none.
bool Aside(const Game& g,Vehicle ride,const Pose& p,double far,double& ox,double& oy,double& gone);
// A tree stands where it would stand.
bool Rooted(const Game& g,Vehicle ride,const Pose& p);
}
