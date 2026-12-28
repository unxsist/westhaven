// The house of his brother on the green of the valley at home (Tools/rail/eiland4.py, the same numbers): two floors, stairs in seven colours, a balcony with a slide into the
// sandpit. The front looks to the sun, so everything is turned half round here: T() takes the numbers of the model.
#pragma once
#include "IslandInside.h"
#include "IslandSkate.h"
namespace island
{
namespace broer_
{
constexpr Slab T(double x0,double x1,double y0,double y1,double low,double top) { return {-(x0+x1)*.5,-(y0+y1)*.5,(x1-x0)*.5,(y1-y0)*.5,low,top}; }
inline constexpr double Up=3.6,Under=3.35,Eave=6.7;
inline constexpr Slab Slabs[]={
    T(-6.,6.,0.,10.,-1.,0.),T(-1.25,1.25,-1.25,0.,-1.,-.015),                                                                   // the floor, the doorstep
    T(-6.,6.,0.,8.2,Under,Up),T(1.9,6.,8.2,10.,Under,Up),T(-6.,-4.6,8.2,10.,Under,Up),                                       // the floor upstairs, round the stairs
    T(-6.,-.95,0.,.3,-1.,Eave),T(.95,6.,0.,.3,-1.,Eave),T(-.95,.95,0.,.3,2.45,Eave),                                          // front, with the door
    T(-6.,6.,9.7,10.,-1.,Eave),T(-6.,-5.7,0.,10.,-1.,Eave),T(5.7,6.,0.,10.,-1.,Under),T(5.7,6.,0.,2.1,Under,Eave),T(5.7,6.,3.7,10.,Under,Eave),T(5.7,6.,2.1,3.7,5.85,Eave),      // back, sides, the door to the balcony
    T(-6.,-5.7,1.2,8.8,Eave,7.7),T(-6.,-5.7,2.9,7.1,7.7,8.7),T(5.7,6.,1.2,8.8,Eave,7.7),T(5.7,6.,2.9,7.1,7.7,8.7),            // the gables
    T(-6.6,6.6,-.7,.3,6.2,6.8),T(-6.6,6.6,.3,1.3,6.8,7.4),T(-6.6,6.6,1.3,2.3,7.4,8.),T(-6.6,6.6,2.3,3.3,8.,8.6),T(-6.6,6.6,3.3,4.3,8.6,9.2),T(-6.6,6.6,4.3,5.7,9.2,9.85),        // the roof, in steps
    T(-6.6,6.6,9.7,10.7,6.2,6.8),T(-6.6,6.6,8.7,9.7,6.8,7.4),T(-6.6,6.6,7.7,8.7,7.4,8.),T(-6.6,6.6,6.7,7.7,8.,8.6),T(-6.6,6.6,5.7,6.7,8.6,9.2),T(3.4,4.2,6.6,7.4,8.4,10.5),
    T(-3.35,-2.3,8.24,8.36,-1.,1.7),T(-2.3,-1.25,8.24,8.36,-1.,2.3),T(-1.25,-.2,8.24,8.36,-1.,2.9),T(-.2,.85,8.24,8.36,-1.,3.5),T(.85,1.9,8.24,8.36,-1.,Under),T(1.84,1.94,8.24,9.7,-1.,Under),      // under and beside the stairs
    T(-4.6,1.9,8.08,8.20,Up,4.55),T(-4.72,-4.6,8.2,9.7,Up,4.55),                                                                // the rail round the opening
    T(6.,7.95,1.2,4.4,3.4,Up),T(7.82,7.94,1.2,4.4,Up,4.55),T(6.,7.95,4.27,4.38,Up,4.55),T(7.52,7.95,1.22,1.34,Up,4.55),T(7.7,7.9,1.2,1.4,-1.,3.4),T(7.7,7.9,4.2,4.4,-1.,3.4),      // the balcony
    T(-5.62,-4.62,2.07,5.33,-1.,.44),T(-5.70,-5.36,2.07,5.33,-1.,.98),T(2.55,3.65,4.65,5.75,-1.,.75),T(2.26,4.88,8.97,9.7,-1.,.92),T(4.92,5.66,8.98,9.7,-1.,1.92),T(5.4,5.7,2.4,4.8,-1.,1.3),        // sofa, table, kitchen, shelf
    T(3.98,4.42,5.58,6.02,-1.,.46),T(2.25,2.69,6.06,6.5,-1.,.46),T(1.82,2.26,4.32,4.76,-1.,.46),T(3.47,3.91,3.88,4.32,-1.,.46),                                                                       // the stools
    T(-5.66,-4.54,.5,2.8,Up,4.07),T(-5.66,-4.54,.5,2.8,4.98,5.27),T(-5.67,-5.57,2.7,2.8,Up,5.95),T(-4.63,-4.53,2.7,2.8,Up,5.95),T(-4.63,-4.53,.5,.6,Up,5.95),                                       // the beds
    T(4.15,5.55,.4,1.2,Up,4.18),T(-2.6,-1.3,.42,1.02,Up,4.32),T(-2.15,-1.75,1.25,1.65,Up,4.05),T(.51,1.31,5.7,6.1,Up,3.98),T(.71,1.09,5.7,6.1,3.98,4.36),T(1.4,1.8,5.1,5.5,Up,3.98),T(0.,.4,6.3,6.7,Up,3.98),      // chest, desk, blocks
    T(-9.,-1.3,-10.05,-9.95,-1.,.9),T(1.3,10.,-10.05,-9.95,-1.,.9),T(-9.05,-8.95,-10.,1.,-1.,.9),T(9.95,10.05,-10.,1.,-1.,.9),T(-1.46,-1.14,-10.16,-8.9,-1.,1.),T(1.14,1.46,-10.16,-8.9,-1.,1.),    // the fence
    T(5.,9.,-9.4,-9.2,-1.,.24),T(5.,9.,-6.5,-6.3,-1.,.24),T(5.,5.2,-9.4,-6.3,-1.,.24),T(8.8,9.,-9.4,-6.3,-1.,.24),T(5.1,8.9,-9.3,-6.4,-1.,.12),T(1.84,2.36,-9.86,-9.54,-1.,1.25),               // the sandpit, the letter box
};
inline constexpr Stair Stairs[]={{4.4,-9.,0.,-1.9,-9.,Up,.7}};
inline constexpr Waypoint Slide[]={{-6.95,-1.5,3.62},{-6.95,-.7,3.57},{-6.95,.6,3.05},{-6.95,2.2,2.15},{-6.95,3.8,1.28},{-6.95,5.2,.68},{-6.95,6.4,.42},{-6.95,7.4,.30},{-6.95,8.0,.14}};
inline constexpr Glide Glides[]={{"glijbaan",Slide,int(std::size(Slide)),4.6,false}};
inline constexpr Piece Pieces[]={{"SM_RailEilHuisje",false,0.,0.,0.,3.14159265},{"SM_RailEilTuin",false,0.,0.,-.15,3.14159265},{"SM_RailEilHuisjeIn",true,0.,0.,0.,3.14159265}};
inline constexpr Door Doors[]={{"SM_RailEilVoordeur",.93,-.12,0.,1.5707963,1.86,0}};
inline constexpr Lamp Lamps[]={{-3.1,-5.2,2.2,9.,1.,.86,.66,46.},{1.9,-4.6,2.4,9.,1.,.88,.70,46.},{0.,-5.,6.6,11.,1.,.92,.78,70.},{3.6,-8.6,5.9,7.,.80,.90,1.,24.},{-1.75,.6,2.1,8.,1.,.80,.50,30.}};
// Where one stands for what there is (Tests/Walk.cpp goes to each of them): the gate, the table, the carpet with the trains, the beds, the tent, the balcony.
inline constexpr Nook Nooks[]={{"broerhek",0.,11.4,0.,-1.571,1.2},{"broertafel",-3.1,-3.4,0.,-1.571,1.2},{"broertrein",1.9,-2.2,0.,-1.571,1.2},{"broerbed",3.8,-1.7,Up,0.,1.2},{"broertent",-3.9,-5.1,Up,-1.571,1.2},{"broerbalkon",-6.9,-3.4,Up,1.571,1.}};
inline constexpr Soft Softs[]={{4.99,-3.7,.5,1.5,.44,.5,1.1,7.8,2},{5.1,-1.65,.5,1.05,4.07,.5,1.1,7.8,2},{5.1,-1.65,.5,1.05,5.27,.5,1.1,7.8,2}};
}
inline constexpr Inside BroerInside{"broer",skate::Broer.x,skate::Broer.y+3.,skate::Broer.z+.15,broer_::Slabs,int(std::size(broer_::Slabs)),broer_::Stairs,1,nullptr,0,broer_::Glides,1,broer_::Pieces,3,broer_::Doors,1,
    broer_::Lamps,int(std::size(broer_::Lamps)),broer_::Nooks,int(std::size(broer_::Nooks)),nullptr,0,broer_::Softs,3};
}
