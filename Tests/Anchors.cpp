// Every place he can go to took its ground along to where it lies now (IslandSites.h), whatever happens to the land between them. IslandAnchors.inl holds the old island.
#include "IslandSim.h"
#include "IslandCityPlan.h"
#include "IslandSites.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace island;
namespace { struct Anchor { const char* name; double x,y,radius,height; int sort; }; const Anchor Anchors[]={
#include "IslandAnchors.inl"
}; }
int main()
{
    int bad=0,count=0,free=0;
    for(const Anchor& old:Anchors) {
        // What belonged to no place is open country now, in the towns wijk makes the ground, and the stations went along with the new line (Tests/Rail.cpp).
        const Site* s=SiteOld(old.x,old.y); const bool wreck=!std::strcmp(old.name,"wrak");
        if(!wreck && (!s || s->hx<0. || std::strstr(old.name,"station"))) { ++free; continue; }
        Anchor a=old; const Waypoint now=New(old.x,old.y,old.height); if(std::strcmp(old.name,"brug_west")) { a.x=now.x; a.y=now.y; a.height=now.z; }      // the great bridge did not go along with the airfield that lay against its foot
        if(wijk::Planned(a.x,a.y)) { ++free; continue; }
        ++count;
        const double here=Surface(a.x,a.y);
        if(a.sort!=1 && std::abs(here-a.height)>.05) { std::printf("  %s (%.0f, %.0f) lies at %.2f and lay at %.2f\n",a.name,a.x,a.y,here,a.height); ++bad; }
        // Water a boat can sail on, over the whole circle; the edge may be a hand less deep than it was.
        if(a.sort==1) for(double r=0.;r<=a.radius;r+=std::max(4.,a.radius/12.)) for(int k=0;k<24;k++) {
            const double z=Terrain(a.x+r*std::cos(k*.2618),a.y+r*std::sin(k*.2618));
            if(z>-1.4) { std::printf("  %s: no water at %.0f, %.0f (%.2f)\n",a.name,a.x+r*std::cos(k*.2618),a.y+r*std::sin(k*.2618),z); ++bad; r=1.e9; break; }
        }
    }
    std::printf("%d of %d places kept their ground, %d lay in open country or a town\n",count-bad,count,free);
    return bad?1:0;
}
