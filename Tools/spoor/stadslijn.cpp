// The railway through the towns, a point every four metres: writes the rows of IslandCityRails.inl. Only when the track in a town itself has moved: the plan of the towns
// (IslandCityLots.cpp) keeps the houses clear of these points, and with other points other houses stand in the streets. ../beest.sh <workshop> Tools/spoor/stadslijn.cpp
#include <vector>
#include <string>
#include "IslandSim.h"
#include "IslandRail.h"
#include "IslandCityPlan.h"
#include <cstdio>
using namespace island;
int main()
{
    int many=0;
    for(double s=0.;s<RailLength();s+=4.) { const RailPoint q=RailAt(s); bool in=false; for(int t=0;t<wijk::Towns();t++) { const auto& p=wijk::Of(t); in|=q.x>p.x0-20. && q.x<p.x1+20. && q.y>p.y0-20. && q.y<p.y1+20.; }
        if(in) { std::printf("{%.17g,%.17g,%.17g},\n",q.x,q.y,q.z); many++; } }
    std::fprintf(stderr,"%d points\n",many);
}
