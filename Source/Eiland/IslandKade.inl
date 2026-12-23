// Made by Tools/werf/kadeplan.py. Do not edit: change the plan there and run it again.
// The container port: the box full of toys, the steps up the stacks and the chute down.
#pragma once
#include "IslandInside.h"
namespace island
{
namespace kade_
{
inline constexpr Slab Slabs[]={
    {73.4,150.,6.095,1.22,-1.,0.165},{73.4,148.78,6.095,0.05,0.,2.59},{73.4,151.22,6.095,0.05,0.,2.59},{79.42,150.,0.075,1.22,0.,2.59},
    {73.4,150.,6.095,1.22,2.49,2.59},{78.,118.8,1.22,6.1,-1.,2.59},{78.,106.45,1.22,6.1,-1.,5.18},{78.,94.1,1.22,6.1,-1.,7.77},
    {76.14,119.07,0.6,0.55,2.47,2.59},{79.2,94.1,0.04,6.1,7.77,8.82},{78.,88.,1.22,0.04,7.77,8.82},{76.8,95.85,0.04,4.35,7.77,8.82},
    {76.8,88.8,0.04,0.8,7.77,8.82},
};
inline constexpr Stair Stairs[]={
    {76.14,123.4,0.,76.14,119.62,2.59,0.6},{77.5,116.4,2.59,77.5,112.62,5.18,0.6},{77.5,104.05,5.18,77.5,100.27,7.77,0.6},
};
inline constexpr Waypoint Koker[]={
    {77.3,90.6,8.07},{76.,90.3,7.89},{74.4,90.4,7.15},{72.9,91.4,6.35},{72.,93.3,5.45},{71.9,95.8,4.55},{72.7,98.4,3.7},{73.6,101.,2.85},{73.7,103.9,2.},
    {72.8,106.6,1.25},{71.7,109.2,0.72},{71.2,112.,0.45},{71.2,114.4,0.36},
};
inline constexpr Piece Pieces[]={
    {"SM_WerfKadeTrap",false,76.14,123.4,0.,-1.571},{"SM_WerfKadeTrapKort",false,77.5,116.4,2.59,-1.571},{"SM_WerfKadeTrapKort",false,77.5,104.05,5.18,-1.571},
    {"SM_WerfBakHol",false,73.4,150.,0.,3.142},{"SM_WerfKoker",false,0.,0.,0.,0.},
};
inline constexpr Door Doors[]={
    {"SM_WerfBakDeurL",67.317,148.905,0.,3.142,2.2,0},{"SM_WerfBakDeur",67.317,151.095,0.,3.142,2.2,0},
};
inline constexpr Lamp Lamps[]={
    {74.4,150.,2.24,8.,1.,0.82,0.55,45.},
};
inline constexpr Nook Nooks[]={
    {"bakeend",69.8,150.,0.165,0.,1.6},{"schipkijker",78.2,93.1,7.77,3.142,1.2},
};
inline constexpr Glide Glides[]={{"havenkoker",Koker,13,7.5,false}};
inline constexpr double ToyX=73.4,ToyY=150,TopX=78,TopY=94.1,TopZ=7.77;
}
inline constexpr Inside KadeInside{"havenspel",PortEdge,PortY,3.09,kade_::Slabs,13,kade_::Stairs,3,nullptr,0,kade_::Glides,1,kade_::Pieces,5,kade_::Doors,2,kade_::Lamps,1,kade_::Nooks,2};
}
