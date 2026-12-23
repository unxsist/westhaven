// Follow the centre and wheel paths over the railway and through the home gate.
#undef NDEBUG
#include "IslandInside.h"
#include "IslandHouse.inl"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace island;

int main()
{
    Game g; g.Furnish(HouseInside);
    const auto& lane=Drive(0);
    const Waypoint end=lane.back();
    assert(std::abs(end.x-(HomeX-34.))<.2 && end.y>=HomeY-53.);
    double worst=0.,at=0.,maxGap=0.,gapAt=0.;
    for(double side:{-3.5,-1.,0.,1.,3.5}) {
        for(size_t i=1;i<lane.size();++i) {
            const auto a=lane[i-1],b=lane[i];
            const double len=std::hypot(b.x-a.x,b.y-a.y);
            const int n=int(std::ceil(len/.05));
            double prev=0.;
            for(int j=0;j<=n;++j) {
                const double x=a.x+(b.x-a.x)*j/n-(b.y-a.y)*side/len;
                const double y=a.y+(b.y-a.y)*j/n+(b.x-a.x)*side/len;
                const double z=Surface(x,y);
                const double grade=std::abs(z-prev)*n/len;
                if(j && grade>worst) { worst=grade; at=y; }
                prev=z;
                // GroundMesh triangulates the 4 m terrain grid. Its diagonal
                // goes from the low-index corner to the high-index one.
                const double x0=std::floor(x/4.)*4.,y0=std::floor(y/4.)*4.;
                const double u=(x-x0)/4.,v=(y-y0)/4.;
                const auto mesh=[](double px,double py) {
                    double d=0.,h=0.;
                    Beside(Drive(0),false,px,py,10.,d,h);
                    const double f=std::clamp((d-4.)/6.,0.,1.);
                    return Terrain(px,py)-.105*(1.-f*f*(3.-2.*f));
                };
                const double meadow=(1.-std::max(u,v))*mesh(x0,y0)+std::min(u,v)*mesh(x0+4.,y0+4.)+
                    std::abs(u-v)*(u>v?mesh(x0+4.,y0):mesh(x0,y0+4.));
                if(meadow-z>maxGap) { maxGap=meadow-z; gapAt=y; }
            }
        }
        for(double y=HomeY-52.99;y<HomeY-28.;y+=.25) {
            const double x=end.x+side;
            assert(std::abs(g.Floor(x,y,HomeZ)-HomeZ)<.01);
            assert(!g.Obstructed(x,y,HomeZ,.25));
        }
    }
    std::printf("Driveway peak grade %.3f at %.1f, grass above surface %.3f m at %.1f\n",worst,at,maxGap,gapAt);
    assert(maxGap<.012 && worst<.18);
    std::puts("DRIVEWAY PASS");
}
