#include "IslandSim.h"
#include "IslandShape.h"
#include <cstdio>
#include <cmath>
using namespace island;
// The land round his house, metre by metre: heights, roads, and what lies under it already.
int main()
{
    std::printf("heights, every 12 m; x from %.0f to %.0f\n",HomeX-240.,HomeX+240.);
    for(int dy=-240;dy<=300;dy+=12) { std::printf("%5.0f:",HomeY+dy); for(int dx=-240;dx<=240;dx+=12) { const double x=HomeX+dx,y=HomeY+dy,h=Terrain(x,y); double away=0.,z=0.,along=0.; int which=0; const bool road=RoadNear(x,y,6.,away,z,which,along) && away<5.; double top=0.; std::printf("%4.0f%c",h,road?'=':shape::Vault(x,y,top)?'o':RailKeep(x,y)?'#':' '); } std::printf("\n"); }
}
