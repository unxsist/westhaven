// Tools/dorp/hoogte.cpp: where a paving of tmp/vloer.txt lies under the land, in squares of 8 m; and the height of the land on a grid.
// MEE=tmp/vloer.txt ../beest.sh dorp Tools/dorp/hoogte.cpp goud 2478 -2100 2512 -2060 2
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
using namespace island;
int main(int n,char** a)
{
    if(n<2) return 1;
    struct Vak { int n=0; double sum=0.,worst=0.; }; std::map<std::pair<int,int>,Vak> low; char name[32]; int x,y; double z;
    FILE* f=std::fopen("tmp/vloer.txt","r"); if(!f) return 2;
    while(std::fscanf(f,"%31s %d %d %lf",name,&x,&y,&z)==4) if(std::string(name)==a[1]) {
        const double land=Terrain(x,y),top=Surface(x,y),d=z-(top-land<1.?top:land); if(d<-.02) { Vak& v=low[{int(std::floor(x/8.)),int(std::floor(y/8.))}]; ++v.n; v.sum+=d; v.worst=std::min(v.worst,d); }
    }
    std::fclose(f);
    for(const auto& [k,v]:low) std::printf("under the land: (%d..%d, %d..%d) %d points, mean %.2f, worst %.2f\n",k.first*8,k.first*8+8,k.second*8,k.second*8+8,v.n,v.sum/v.n,v.worst);
    if(n<7) return 0;
    const int x0=std::atoi(a[2]),y0=std::atoi(a[3]),x1=std::atoi(a[4]),y1=std::atoi(a[5]),s=std::max(1,std::atoi(a[6]));
    std::printf("%7s",""); for(x=x0;x<=x1;x+=s) std::printf("%7d",x); std::puts("");
    for(y=y0;y<=y1;y+=s) { std::printf("%7d",y); for(x=x0;x<=x1;x+=s) std::printf("%7.2f",Surface(x,y)); std::puts(""); }
    return 0;
}
