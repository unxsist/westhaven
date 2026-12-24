#pragma once
// A small harbour on every island that has no bridge: a jetty over the shallows, a boat that lies there, a name. Whoever comes there by water or out of the air
// can always go home again. No engine types. The spots were searched on the land (vorm/werk/land/haven2.py): calm water, deep soon, level ground behind it.
#include "IslandSim.h"
#include <cmath>

namespace island
{
struct Haven
{
    static constexpr double Circle=6.283185307179586;
    const char* name; double x,y,dir,deep;             // where the jetty begins on the beach, which way it runs (degrees, 0 east, 90 south), metres to deep water
    const char* ride;                                  // what lies there
    double Along(double at,double beside) const { const double a=dir*Circle/360.; return x+std::cos(a)*at-std::sin(a)*beside; }
    double Across(double at,double beside) const { const double a=dir*Circle/360.; return y+std::sin(a)*at+std::cos(a)*beside; }
    double Long() const { return deep+9.; }
    Pose Berth() const { return {Along(Long()-6.,5.2),Across(Long()-6.,5.2),.13,dir*Circle/360.}; }
};
// Only add at the end: their boats and their places on the map are stored by number.
inline constexpr Haven Havens[]={
    {"Bloemeneiland",-4520.,560.,45.,25.,"Boat"},{"Stenen Woud",5370.,-530.,248.,20.,"Boat"},{"Papegaaiduikereiland",-4689.2,-1279.2,45.,20.,"Boat"},
    {"Pinguineiland",2580.,-3970.,90.,30.,"Boat"},{"IJsbergeiland",1179.4,-4199.4,135.,15.,"Boat"},{"Atol",4830.,4320.,45.,40.,"Waverunner"},
    {"Palmenring",5430.,1990.,158.,45.,"Waverunner"},{"Schildpadstrand",2230.,3510.,135.,45.,"Waverunner"},{"Gletsjerhaven",-590.,-3900.,45.,25.,"Boat"},
    {"Reuzenrots",-4370.3,-3599.3,112.,35.,"Boat"},{"Karsteiland",1820.,1390.,0.,30.,"Boat"},
};
constexpr int HavenCount=int(sizeof(Havens)/sizeof(Havens[0]));
}
