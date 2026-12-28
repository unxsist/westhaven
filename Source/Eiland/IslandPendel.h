#pragma once

// The little train of the airport: a nose with wings and two open cars. From the station it goes over the road and right across the runway to the doors of
// the hall, and back. He steps on wherever he likes and off again, nobody asks for a ticket. Its rides are riders of the airfield (IslandWerf.h): they
// follow the clock of the world, brake for whoever stands in the way and carry whoever stands on them. Here is what is its own: the way, the two
// crossings with their barriers, keeping apart, and a moment's patience for somebody who comes running. No engine types; drawn in IslandKleedShow.cpp.
#include <array>
#include <vector>
#include "IslandSites.h"

namespace island
{
class Game;
struct Werf;
namespace werf { struct Rider; }
// Places as they lie on the map of 28 December; `at` moves them along when the airfield is moved.
namespace pendel { constexpr double X(double x) { return at::VX(x-392.); } constexpr double Y(double y) { return at::VY(y+1128.); } }

struct Pendel
{
    static constexpr int Trains=6,Cars=2;
    static constexpr double Gap=4.5,Nose=2.10,Tail=2.05,Half=1.04,Deck=.42;      // metres: from car to car, from the middle to the front and to the back
    static constexpr double X(double x) { return pendel::X(x); } static constexpr double Y(double y) { return pendel::Y(y); }
    static constexpr double Up=pendel::X(1090.),Down=pendel::X(1086.),StopX=pendel::X(1018.),StopY=pendel::Y(-938.),HallX=pendel::X(829.),HallY=pendel::Y(-1211.);      // the lane to the hall, the lane back, where it stops
    static constexpr double Patience=8.;
    // Two paved squares: before the station, and before the hall. How high the ground is on which it rolls (the squares, the runway, the roads, the land).
    struct Square { double x0,y0,x1,y1; bool Has(double x,double y,double more=0.) const { return x>x0-more && x<x1+more && y>y0-more && y<y1+more; } };
    static constexpr Square Station{pendel::X(972.),pendel::Y(-953.5),pendel::X(1044.),pendel::Y(-914.)},Hall{pendel::X(790.),pendel::Y(-1235.4),pendel::X(902.),pendel::Y(-1206.3)};
    static double Ground(double x,double y);

    struct Cross
    {
        double x=0.,y=0.,reach=0.;                    // its middle; metres from there to the edge of what it crosses
        double before[2]{},after[2]{};                // along the way, for the lane up and the lane down: where a nose waits, and where the last car is over it
        double shut=0.,closed=0.; bool want=false,busy=false;      // 0 the arms stand up, 1 they are down; how long already; `busy`: a car stands on it (whoever drives the traffic says so)
    };
    static Cross Road();                              // where it crosses the ring road: the traffic has to know that before anything else is laid
    std::array<Cross,2> cross;                        // 0: over the ring road, the cars wait; 1: over the runway, the little train waits for a plane
    double whole=0.; bool plane=false;                // a plane is on the runway near the crossing

    struct Post { double x=0.,y=0.,z=0.,yaw=0.; };    // where an arm turns, and which way it lies when it is down
    static constexpr int Arms=2; Post Arm(int crossing,int arm) const;             // two at each: one for either lane of what has to wait there

    void Lay(Werf& w);                                // adds the trains to the riders of the airfield
    void Step(const Game& g,const Werf& w,double dt);
    // How fast this train may go at most: for the arms, for the train ahead, and for him when he comes to it.
    struct Him { double x=0.,y=0.,speed=0.; bool foot=false,aboard=false; };
    double Most(const Werf& w,werf::Rider& r,const Him& him,double dt) const;
    double Ahead(double from,double to) const;        // metres along the way, between minus and plus half a round
};
}
