// Rides every slide, pole and lift of his house or the ship, and looks where he ends.
#include "IslandSim.h"
#include "IslandInside.h"
#include LAYOUT
#include <cstdio>
#include <cmath>
#include <cstring>
using namespace island;
int main()
{
    const Inside& P=PLACE;
    int bad=0;
    for(int k=0;k<P.glideCount;k++) {
        const Glide& G=P.glides[k];
        for(int dir=0;dir<(G.lift?2:1);dir++) {
            Game g; g.Furnish(P);
            const Waypoint a=dir?G.line[G.count-1]:G.line[0], b=dir?G.line[0]:G.line[G.count-1];
            g.SetActiveForTest(Foot);
            auto& me=g.fleet[Foot]; me.x=P.x+a.x; me.y=P.y+a.y; me.z=P.z+a.z; me.speed=0.;
            Control none; bool rode=false; double t=0.,took=0.;
            for(;t<40.;t+=1./30.) { g.Step(none,1./30.); if(g.riding>=0) { rode=true; took=t; } else if(rode && t>took+2.) break; }
            const double end=std::hypot(me.x-P.x-b.x,me.y-P.y-b.y), up=me.z-P.z-b.z;
            if(!rode || g.airborne || end>6. || up< -2.3 || up>.1) { bad++; std::printf("FAIL "); }
            std::printf("%-14s %s rode %d %.1fs end off %.1f up %.2f swim %d floor %.2f air %d\n",G.id,G.lift?dir?"lift down":"lift up":"slide",rode,took,end,up,g.swim,g.Floor(me.x,me.y,me.z+.5)-P.z,g.airborne);
        }
    }
    return bad?1:0;
}
