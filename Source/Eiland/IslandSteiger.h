#pragma once
// Jetties of loose boards over the water (wijk): give it lines and it lays the boards, drives the piles, hangs the lanterns, closes the sides down to the water
// so that a swimmer comes up against them and climbs out, and makes the floors he walks on. The lagoon village (IslandLagune) and the fishing hamlet
// (IslandRegenboog) are built with it. No engine types. Metres; x east, y south, z above the sea; angles in radians.
#include "IslandSim.h"
#include <vector>

namespace island::steiger
{
constexpr double Wet=.35;                                                           // how low the side of a deck is closed
struct Jetty { std::vector<Waypoint> line; double half=1.5; };                      // a place every half metre; z: the boards
struct Board { double x,y,z,yaw,pitch; int look; double wide; };                    // one board, right across; wide: 1 is three metres
struct Post { double x,y,z; };
struct Lamp { double x,y,z,yaw; };                                                  // yaw: the way it hangs out
struct Rim { double x,y,z,yaw,length; };                                            // the boards that close the side
struct House { const char* model; double x,y,yaw,z; int hue; double wide=12.6,deep=11.6; };      // the middle of its front, and where it looks
std::vector<Waypoint> Smooth(const std::vector<Waypoint>& through);                 // as smooth as rope, a place every half metre
Waypoint On(const std::vector<Waypoint>& line,double run,double* yaw=nullptr);
struct Works
{
    std::vector<Jetty> jetties; std::vector<Board> boards; std::vector<Post> posts; std::vector<Lamp> lamps; std::vector<Rim> rims; std::vector<House> houses;
    // Boards, piles, lanterns and sides for every jetty; `bare(x,y)`: no pile there. Call it when jetties and houses stand.
    template<class F> void Lay(F&& bare) { for(size_t j=0;j<jetties.size();j++) Lay_(j,[](const void* f,double x,double y) { return (*static_cast<const std::remove_reference_t<F>*>(f))(x,y); },&bare); }
    void Floors(Game& game) const;                                                  // what he walks on, and what he bumps into
    bool Taken(double x,double y,double within) const;
private:
    void Lay_(size_t jetty,bool(*bare)(const void*,double,double),const void* what);
};
}
