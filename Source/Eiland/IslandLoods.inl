// Made by Tools/plek/lucht.py. Do not edit: change the plan there and run it again.
// The hall on the airfield.
#pragma once
#include "IslandInside.h"
namespace island
{
namespace loods_
{
inline constexpr Slab Slabs[]={
    {-12.8,0.,0.2,10.,-1.,8.6},{-10.7,-10.025,2.3,0.325,-1.,7.5},{-11.6,0.2,1.,3.4,-1.,1.2},{12.8,0.,0.2,10.,-1.,8.6},{10.7,-10.025,2.3,0.325,-1.,7.5},
    {11.6,0.2,1.,3.4,-1.,2.2},{0.,9.8,13.,0.2,-1.,9.6},{0.,-10.,13.,0.3,6.2,10.2},{-9.75,0.,3.25,10.,8.5,9.},{9.75,0.,3.25,10.,8.5,9.},{0.,0.,6.5,10.,10.,10.6},
    {0.,-0.4,0.6,3.8,0.35,2.4},{0.,-1.95,4.3,0.75,0.9,2.7},{7.1,7.1,0.5,0.5,-1.,1.3},
};
inline constexpr Piece Pieces[]={
    {"SM_PlekLLoods",false,0.,0.,0.,0.},{"SM_PlekLStunt",false,0.,-0.4,0.,0.},
};
inline constexpr Door Doors[]={
    {"SM_PlekLDeurL",-4.2,-10.52,0.,1.571,7.7,1},{"SM_PlekLDeurR",4.2,-10.52,0.,-1.571,7.7,1},
};
inline constexpr Lamp Lamps[]={
    {-6.5,-5.,7.9,15.,1.,0.93,0.82,130.},{-6.5,4.5,7.9,15.,1.,0.93,0.82,130.},{6.5,-5.,7.9,15.,1.,0.93,0.82,130.},{6.5,4.5,7.9,15.,1.,0.93,0.82,130.},
    {0.,0.,8.6,16.,1.,0.93,0.82,150.},
};
inline constexpr Nook Nooks[]={
    {"loodsdeur",0.,-14.,0.,1.571,1.2},{"loodsmotor",0.,-6.3,0.,1.571,2.},
};
inline constexpr double HallX=at::VX(290.), HallY=at::VY(58.);
}
inline constexpr Inside LoodsInside{"vliegloods",loods_::HallX,loods_::HallY,3.,loods_::Slabs,14,nullptr,0,nullptr,0,nullptr,0,loods_::Pieces,2,loods_::Doors,2,loods_::Lamps,5,loods_::Nooks,2};
}
