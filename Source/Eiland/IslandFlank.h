#pragma once
// The side walls of the houses. Where no neighbour stands against one it gets something to look at: windows with somebody behind them, a balcony, ivy, a rain
// pipe over a barrel, a stair for the cat, or a painting as high as the house. No engine types (IslandFlank.inl hangs the models up, Tools/gevel/flank.py made them).
#include <functional>
#include <vector>

namespace island::flank
{
// A flat bare rectangle of a wall: its middle on the plane of the wall, the way it looks, half its width, its lower and upper edge, the floor of the house (the
// storeys are counted from there), and whether this is the old city. `half` to both sides of the middle; right is right for whoever looks at it.
struct Wall { double x=0.,y=0.,yaw=0.,half=0.,low=0.,high=0.,floor=0.; bool old=true; };
enum What : int { Raam1, Raam2, Raam3, Raam4, Raam5, Raam6, Raam7, Raam8, RaamRond, Balkon1, Balkon2, Klimop1, Klimop2, Klimop3, Pijp, PijpTon, Katten, Potten, Lampje,
    Walvis, Giraf, Octopus, Ballon, Vos, Vogel, Maan, Dino, Many };
extern const char* const Names[Many];                             // gevel/Flank<Name>
struct Piece { int what=0; double x=0.,y=0.,z=0.,yaw=0.,scale=1.; };      // the middle of its lower edge on the wall
struct Sum { double bare=0.,dressed=0.; int walls=0,paintings=0,windows=0; };   // square metres that could be seen and had nothing, and how much of that is dressed now
// `solid`: is there a wall, a roof or a floor at this point? `ground`: how high the street or the grass lies there.
std::vector<Piece> Dress(const std::vector<Wall>& walls,const std::function<bool(double x,double y,double z)>& solid,const std::function<double(double x,double y)>& ground,Sum* sum=nullptr);
}
