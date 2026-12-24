// The herds where IslandCrowd.inl sets them out, for the tests that have no engine.
#pragma once
#include "IslandSim.h"
#include <cmath>

namespace meadows
{
using namespace island;
struct Meadow { double x,y; Herds::Kind kind; int count; };
inline const Meadow All[]={{-860.,690.,Herds::Kind::Cow,9},{-590.,-575.,Herds::Kind::Sheep,12},{420.,360.,Herds::Kind::Horse,5},{2760.,-620.,Herds::Kind::Cow,8},{2680.,620.,Herds::Kind::Sheep,10},
    {-1490.,900.,Herds::Kind::Horse,5},{908.,-632.,Herds::Kind::Sheep,9},{TownX-84.,TownY-67.,Herds::Kind::Hen,4},{FarmX+36.,FarmY+76.,Herds::Kind::Hen,9},{Lakes[0].x,Lakes[0].y-250.,Herds::Kind::Duck,12}};
template<class Dice> void Fill(Game& g,Dice&& Roll)
{
    for(const Meadow& m:All) for(int i=0,tries=0;i<m.count && tries<200;tries++) {
        const double r=m.kind==Herds::Kind::Hen?3.:m.kind==Herds::Kind::Duck?38.:(m.kind==Herds::Kind::Sheep?13.:m.kind==Herds::Kind::Cow?22.:26.)+tries*.6,x=m.x+Roll(-r,r),y=m.y+Roll(-r,r),land=Terrain(x,y);
        if(m.kind==Herds::Kind::Duck?land>-.6:land<.5) continue;
        g.herds.Add(m.kind,x,y,m.kind==Herds::Kind::Duck?0.:land,Roll(0.,6.28),m.kind!=Herds::Kind::Horse && m.kind!=Herds::Kind::Hen && m.kind!=Herds::Kind::Duck && i%4==3,Roll(0.,1.));
        ++i;
    }
    g.herds.Gather(g);
}
}
