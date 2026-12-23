#pragma once
// The lava that runs down the volcano: where every stream goes, how wide and how hot it is there. Without the engine, so that the course can be tested
// (Tests/LavaStroom.cpp); IslandLavaStroom.inl lays it on the land as it is drawn, IslandVulkaan.cpp gives it light and steam.
#include <vector>

namespace island::stroom
{
struct Spot {
    double x,y;          // the middle of the stream
    double ax,ay;        // which way it runs, one metre long
    double half;         // half the width of what glows
    double run;          // metres from its spring
    double hot;          // 1 at the spring, 0 where it is a black crust
    double steep;        // how much it falls per metre here
    double lift;         // how high it stands above the land: it fills the hollows on its way
};
struct Flow { std::vector<Spot> line; bool sea=false; int from=-1; };      // from: the stream it splits off from
const std::vector<Flow>& Flows();
// Does a stream run here (or within `more` metres of its edge)?
bool Near(double x,double y,double more=0.);
// And is it still glowing there, so that whoever stands on it wants to be off again?
bool Hot(double x,double y);
// The lake in the crater: lava in the lowest hollows of its floor, with bays and islands, and dry ground round everything that stands there. A field of squares of `step` metres.
constexpr double Shin=.45;                                    // nowhere higher above the ground than this: nobody ever sees it from below
struct Lake {
    double x0=0.,y0=0.,level=0.; int nx=0,ny=0; static constexpr double step=2.;
    std::vector<unsigned char> in;                            // 1: the floor of the crater
    std::vector<float> dry;                                   // how far it keeps away there from something that stands on the floor: 0 not at all, 1 altogether
    double Top(int i,int j,double land) const;                // how high the lava lies at that corner, over ground that is drawn at `land`; under the ground where there is none
    bool Wet(int i,int j,double land) const { return Top(i,j,land)>land+.02; }
};
const Lake& Crater();
}
