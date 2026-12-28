// His own hangar on the island of the airport, behind the ring road: a round roof with a star, open to the south, where his little aeroplane stands ready in front
// of a strip of its own. The model: Tools/rail/eiland2.py (`hangar`); its numbers are the same. Local metres, x east, y south.
#pragma once
#include "IslandInside.h"
#include "IslandSkate.h"
namespace island
{
namespace hangar_
{
inline constexpr Slab Slabs[]={
    {-9.4,0.,.16,7.5,-1.,4.6},{9.4,0.,.16,7.5,-1.,4.6},{0.,-7.36,9.4,.18,-1.,7.8},                                        // the sides and the back
    {-8.6,0.,.95,7.5,4.0,5.6},{8.6,0.,.95,7.5,4.0,5.6},{-6.6,0.,1.1,7.5,5.5,6.9},{6.6,0.,1.1,7.5,5.5,6.9},{-4.,0.,1.6,7.5,6.6,7.6},{4.,0.,1.6,7.5,6.6,7.6},{0.,0.,2.5,7.5,7.3,7.95},      // the round roof
    {-11.95,7.68,2.35,.16,-1.,4.2},{11.95,7.68,2.35,.16,-1.,4.2},                                                          // the doors, slid open
    {0.,-6.65,1.95,.5,-1.,.95},{7.7,-5.6,.55,.55,-1.,.84},{-7.5,-5.7,.6,.45,-1.,1.08},                                      // the bench, the tyres, the chest
};
inline constexpr Piece Pieces[]={{"SM_RailEilHangar",false,0.,0.,0.,1.5707963}};
inline constexpr Lamp Lamps[]={{-3.6,-4.5,5.2,15.,1.,.90,.72,150.},{3.6,-4.5,5.2,15.,1.,.90,.72,150.},{-3.6,3.6,5.2,15.,1.,.90,.72,150.},{3.6,3.6,5.2,15.,1.,.90,.72,150.}};
}
inline constexpr Inside HangarInside{"hangar",skate::Home.x,skate::Home.y,skate::Home.z,hangar_::Slabs,int(std::size(hangar_::Slabs)),nullptr,0,nullptr,0,nullptr,0,hangar_::Pieces,1,nullptr,0,hangar_::Lamps,4,nullptr,0};
}
