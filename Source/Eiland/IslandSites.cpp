// Where the places of the old island lie now: see IslandSites.h.
#include "IslandSim.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
double Off(double x,double y,double cx,double cy,const Site& s)
{
    const double a=std::max(0.,std::abs(x-cx)-s.hx+s.round),b=std::max(0.,std::abs(y-cy)-s.hy+s.round); return std::hypot(a,b)-s.round;
}
}
const Site* SiteOld(double x,double y)
{
    // The first row that holds it: on the old island the places of the middle lay inside each other. A metre beside one is good enough when none holds it.
    const Site* best=nullptr; double least=1.;
    for(const Site& s:Sites()) if(const double d=Off(x,y,s.x,s.y,s);d<least) { if(d<=0.) return &s; least=d; best=&s; }
    return best;
}
const Site* SiteAt(double x,double y,double more)
{
    const Site* best=nullptr; double least=more+1.e-6; for(const Site& s:Sites()) if(const double d=Off(x,y,s.nx,s.ny,s);d<least) { least=d; best=&s; }
    return best;
}
Waypoint New(double x,double y,double z) { const Site* s=SiteOld(x,y); return s?Waypoint{x-s->x+s->nx,y-s->y+s->ny,z+s->lift}:Waypoint{x,y,z}; }
Waypoint Old(double x,double y,double z) { const Site* s=SiteAt(x,y,40.); return s?Waypoint{x-s->nx+s->x,y-s->ny+s->y,z-s->lift}:Waypoint{x+1.e6,y+1.e6,z}; }
}
