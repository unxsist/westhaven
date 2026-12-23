// Made by Tools/plek/rig.py. Do not edit: change the plan there and run it again.
// The platform at sea.
#pragma once
#include "IslandInside.h"
namespace island
{
namespace boor_
{
inline constexpr Slab Slabs[]={
    {-17.,-18.,4.4,4.4,-0.1,3.},{-17.,-22.3,4.4,0.1,2.8,4.1},{-17.,-13.7,4.4,0.1,2.8,4.1},{-21.3,-18.,0.1,4.4,2.8,4.1},{-12.7,-19.35,0.1,3.05,2.8,4.1},
    {-20.4,-21.4,0.22,0.22,3.,9.},{-20.4,-14.6,0.22,0.22,3.,9.},{-13.6,-21.4,0.22,0.22,3.,9.},{-13.6,-14.6,0.22,0.22,3.,9.},{-17.,-18.,0.7,0.7,3.,28.},
    {-14.25,-20.8,1.45,1.4,3.,5.7},{-20.15,-20.65,0.45,0.45,3.,14.},{-17.,-16.5,0.45,0.4,3.,3.95},{-17.,-18.,3.,3.,9.5,17.},{-17.,-18.,2.1,2.1,17.,29.4},
    {-22.,18.2,7.45,3.65,-0.1,6.8},{-22.,25.6,3.4,1.3,1.1,3.6},
};
inline constexpr Stair Stairs[]={
    {-8.1,-15.2,0.,-12.7,-15.2,3.,1.,0.3},
};
inline constexpr Piece Pieces[]={
    {"SM_PlekODek",false,0.,0.,0.,0.},{"SM_PlekOToren",false,-17.,-18.,0.,0.},{"SM_PlekOHuis",false,-22.,18.2,0.,0.},
};
inline constexpr Lamp Lamps[]={
    {-10.5,-12.8,3.6,10.,1.,0.82,0.55,40.},{-20.8,13.2,3.2,9.,1.,0.8,0.5,34.},{-17.,-16.5,7.4,9.,1.,0.9,0.7,60.},
};
inline constexpr Nook Nooks[]={
    {"boordek",8.,-8.,0.,0.,1.2},{"boorknop",-17.,-15.45,3.,-1.571,1.7},
};
inline constexpr double TowerX=-17, TowerY=-18, FloorZ=3;
}
inline constexpr Inside BoorInside{"booreiland",RigX,RigY,RigDeck,boor_::Slabs,17,boor_::Stairs,1,nullptr,0,nullptr,0,boor_::Pieces,3,nullptr,0,boor_::Lamps,3,boor_::Nooks,2};
}
