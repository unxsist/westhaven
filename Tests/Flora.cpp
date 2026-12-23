// Flora.cpp: sows the whole world without the engine: how many of each row there are, how many a hectare in each biome, how long it takes, and whether the same square gives the same plants.
#include "IslandBiomes.h"
#include "IslandSim.h"
#include "IslandSites.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
using namespace island;
int main(int n,char**)
{
    const auto t0=std::chrono::steady_clock::now(); std::vector<flora::Grown> all; const auto rows=flora::Plants();
    const auto taken=[](double x,double y,double within) { double a,z,s; int w; return RoadNear(x,y,within+7.,a,z,w,s); };
    int squares=0; double worst=0.; for(double y=-world::HalfY;y<world::HalfY;y+=flora::Square) for(double x=-world::HalfX;x<world::HalfX;x+=flora::Square) { const auto a=std::chrono::steady_clock::now(); flora::Sow(x,y,taken,all); worst=std::max(worst,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()); squares++; }
    const double took=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    double land[shape::Biomes]={}; for(double y=-world::HalfY;y<world::HalfY;y+=20.) for(double x=-world::HalfX;x<world::HalfX;x+=20.) if(LandShape(x,y)>0.) land[int(shape::CountryAt(x,y).first)]+=.04;
    std::vector<int> many(rows.size()); int trees=0,bushes=0,stones=0,wet=0; for(const auto& g:all) { many[g.row]++; const flora::Plant& p=rows[g.row]; if(p.high<0.) wet++; else if(p.rock) stones++; else if(p.apart>0.) trees++; else bushes++; }
    for(int b=0;b<shape::Biomes;b++) { int sum=0; for(size_t r=0;r<rows.size();r++) if(int(rows[r].biome)==b) sum+=many[r]; printf("%-12s %7.0f ha %7d plants, %5.0f a hectare\n",shape::BiomeNames[b],land[b],sum,sum/std::max(1.,land[b]));
        if(n>1) for(size_t r=0;r<rows.size();r++) if(int(rows[r].biome)==b) printf("      %-22s asked %5.0f got %6d  %5.1f a hectare\n",rows[r].model,rows[r].many,many[r],many[r]/std::max(1.,land[b])); }
    std::vector<flora::Grown> again; flora::Sow(-1024.,-2048.,taken,again); std::vector<flora::Grown> twice; flora::Sow(-1024.,-2048.,taken,twice); bool same=again.size()==twice.size(); for(size_t k=0;same && k<again.size();k++) same=again[k].x==twice[k].x && again[k].size==twice[k].size;
    printf("%d trees (at most 140000), %d bushes (120000), %d stones (60000), %d in the sea; %d squares in %.1f s, the slowest %.0f ms; the same twice: %s\n",trees,bushes,stones,wet,squares,took,worst*1000.,same?"yes":"NO");
    const bool fine=same && trees<=140000 && bushes<=120000 && stones<=60000; puts(fine?"FLORA OK":"FLORA FAIL"); return fine?0:1;
}
