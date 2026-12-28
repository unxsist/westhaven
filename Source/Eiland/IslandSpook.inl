// The ghost house of the fair: its walls, as Tools/rail/eiland3.py (`huis`) draws them. x to the east, y to the south, the front on y 0 looks north to the boats.
// Its little train is in IslandVeer.cpp, the ghosts are in IslandKleedShow.cpp.
#pragma once
#include "IslandInside.h"
#include "IslandVeer.h"
namespace island
{
namespace spook_
{
inline constexpr Slab Slabs[]={
    {-12.95,0.,1.05,.3,-1.,8.6},{0.,0.,8.5,.3,-1.,9.},{12.95,0.,1.05,.3,-1.,8.6},{-10.2,0.,1.7,.3,3.1,9.},{10.2,0.,1.7,.3,3.1,9.},{0.,-.1,3.6,.2,9.,12.},        // the front, with two doors
    {-13.85,10.,.15,10.,-1.,6.4},{13.85,10.,.15,10.,-1.,6.4},{0.,19.85,14.,.15,-1.,6.4},                                                                      // sides and back
    {0.,10.2,14.4,10.2,6.05,6.9},{0.,10.2,10.4,10.2,6.9,8.2},{0.,10.2,6.8,10.2,8.2,9.6},{0.,10.2,3.2,10.2,9.6,11.},                                          // the roof, in steps
    {6.8,6.75,.13,6.75,-1.,6.05},{0.,13.2,.13,6.6,-1.,6.05},{-6.8,6.75,.13,6.75,-1.,6.05},                                                                    // the three walls inside
    {0.,-4.3,7.2,1.3,-1.,.30},{-7.,-5.4,.1,.1,.3,3.2},{7.,-5.4,.1,.1,.3,3.2},                                                                                  // the platform and its lamps
    {13.,1.7,1.7,1.7,6.9,16.},{-12.8,1.7,1.7,1.7,6.9,15.},{6.7,3.6,1.8,1.8,6.9,14.5},                                                                          // the towers and the large ghost
    {12.5,18.7,.95,.75,-1.,.75},{12.5,19.25,1.,.25,-1.,1.9},{-5.3,10.2,.85,.85,-1.,.95},{-12.4,9.9,1.1,.95,-1.,.86},{-13.55,9.9,.1,1.,-1.,1.7},              // the chest, the table, the bed
    {5.9,11.5,.25,.3,-1.,3.2},{.95,14.6,.30,.30,-1.,.5},{1.,8.6,.34,.34,-1.,.58},{5.9,14.4,.28,.28,-1.,.46},{5.9,8.2,.36,.36,-1.,.6},{0.,1.7,.42,.42,-1.,.7},{6.1,15.6,.12,.38,-1.,.95},{.8,16.6,.12,.38,-1.,.95},
};
inline constexpr Piece Pieces[]={{"SM_RailEilSpookhuis",false,0.,0.,0.,0.}};
// Green over the gallery, violet in the garden, warm over the tea, blue in the bedroom: dark, but never black.
inline constexpr Lamp Lamps[]={
    {10.2,5.5,4.9,12.,.62,1.,.55,70.},{10.2,13.5,4.9,12.,.62,1.,.55,60.},{3.4,13.,4.9,12.,.78,.58,1.,80.},{2.2,4.6,4.4,10.,1.,.62,.95,70.},{-4.6,9.6,3.9,11.,1.,.74,.42,90.},{-2.6,15.,4.9,11.,.70,.55,1.,60.},
    {-10.4,14.,4.9,12.,.50,.66,1.,70.},{-10.8,6.6,4.9,12.,.50,.66,1.,90.},
};
// Where one stands for what there is (Tests/Walk.cpp goes to each of them): before the house, on the platform, and with the ghosts in all four rooms.
inline constexpr Nook Nooks[]={{"spookplein",0.,-9.,0.,1.571,1.5},{"spookperron",0.,-4.3,.30,1.571,1.5},{"spookgalerij",10.2,9.,0.,1.571,1.5},{"spooktuin",3.4,6.,0.,-1.571,1.5},{"spookthee",-3.4,9.,0.,3.1416,1.5},{"spookbed",-10.2,9.9,0.,3.1416,1.5}};
}
inline constexpr Inside SpookInside{"spookhuis",spook::X,spook::Y,spook::Z,spook_::Slabs,int(std::size(spook_::Slabs)),nullptr,0,nullptr,0,nullptr,0,spook_::Pieces,1,nullptr,0,spook_::Lamps,int(std::size(spook_::Lamps)),spook_::Nooks,int(std::size(spook_::Nooks))};
}
