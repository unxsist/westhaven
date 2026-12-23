// Asks a baked map of his house:  vraag < "x y z" per line -> floor roof open: the open space that holds that point. Used by Tools/klein/baan.py.
#include "IslandKleinKaart.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
using namespace island::klein;
#include KAART
int main()
{
    std::vector<std::unique_ptr<Tile>> tiles(size_t(MapW*MapH)); double x,y,z;
    while(std::scanf("%lf %lf %lf",&x,&y,&z)==3) {
        const int a=int(std::floor((x-MapX)*Side)),b=int(std::floor((y-MapY)*Side)); double floor=-99.,roof=99.; int open=1;
        if(a>=0 && b>=0 && a<MapW*Side && b<MapH*Side) {
            const size_t k=size_t(b/Side*MapW+a/Side); if(MapAt[k]!=0xffffffffu) {
                if(!tiles[k]) { tiles[k]=std::make_unique<Tile>(); Unpack(reinterpret_cast<const uint8_t*>(MapBytes)+MapAt[k],*tiles[k]); }
                const Tile& t=*tiles[k]; const size_t at=size_t(b%Side*Side+a%Side); open=0; double lo=-99.,hi=99.;
                for(int q=t.first[at];q<t.first[at+1];q++) { const Gap g=t.gaps[size_t(q)]; const double f=g.floor?Deep+Unit*g.floor:-9.,r=g.roof==Sky?99.:Deep+Unit*g.roof; if(z>=f && z<=r) { floor=f; roof=r; open=1; break; } if(r<z) lo=r; else if(f>z && hi>98.) hi=f; }
                if(!open) { floor=lo; roof=hi; }
            }
        }
        std::printf("%.4f %.4f %d\n",floor,roof,open);
    }
}
