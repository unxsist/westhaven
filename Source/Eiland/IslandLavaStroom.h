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
constexpr double Shin=.45;                                    // no stream fills a hollow higher than this
// The lake in the crater. There is one, and it lies as high as it carries him (IslandTochtHol.h: he bounces on it): round the little cone with the chimney, from shore to shore, with every
// rock that is higher as an island in it. A field of squares of `step` metres.
struct Lake {
    double x0=0.,y0=0.,level=0.; int nx=0,ny=0; static constexpr double step=2.;
    std::vector<float> top;                                   // how high the sheet lies at that corner, also on under the shore: level, and falling along the tongue in the north; -1e9 inside the cone
    double Top(int i,int j) const { return top[size_t(j)*size_t(nx)+size_t(i)]; }
    bool Wet(int i,int j,double land) const { return Top(i,j)>land+.02; }
};
const Lake& Crater();
bool InLake(double x,double y,double more=0.);                 // is there lava in the crater here, or within `more` metres
}
