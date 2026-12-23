// dicht [spots per biome] [name of one biome]: is it a carpet with separate plants on it, or a country? From many spots where he may walk: what stands round him, small (< .6 m, within 5 m), knee to head (within 14 m), over his head (within 45 m), how
// many different ones, and how often one of the three is missing altogether. STEIL=1: only slopes of 30 to 49 degrees. Prints the emptiest spots too, so that I can go and look there.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandCityPlan.h"
#include "IslandBiomes.h"
#include "IslandNoordHart.h"
#if __has_include("IslandZuidHart.h")
#include "IslandZuidHart.h"
#define ZUID(x,y,in) zuid::Taken(x,y,in)
#else
#define ZUID(x,y,in) false
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>
using namespace island; using shape::Biome;
static double hash(int a,int b) { unsigned h=unsigned(a)*374761393u+unsigned(b)*668265263u; h=(h^(h>>13))*1274126177u; return ((h^(h>>16))&0xffffff)/16777216.; }
int main(int c,char** a)
{
    const int want=c>1?atoi(a[1]):16; int bad=0; const bool steep=getenv("STEIL"); struct Of { Biome b; const char* name; }; const Of of[]={{Biome::Giants,"giants"},{Biome::Pine,"pine"},{Biome::Snow,"snow"},{Biome::Tundra,"tundra"},{Biome::Heath,"heath"},{Biome::Meadow,"meadow"},{Biome::Wood,"wood"},{Biome::Flowers,"blossom"},{Biome::Steppe,"steppe"}};
    const auto rows=flora::Plants(); const auto lows=flora::Lows(); std::map<long,std::vector<flora::Grown>> squares;
    printf("%-9s %5s | small: per m2 kinds none | middle: n kinds none | big: n kinds none | two missing\n","biome","spots");
    for(const Of& o:of) {
        if(c>2 && std::string(a[2])!=o.name) continue;
        struct Spot { double x,y,score; int s,m,b; }; std::vector<Spot> spots; double sn=0,sk=0,mn=0,mk=0,bn=0,bk=0; int s0=0,m0=0,b0=0,two=0,tries=0;
        while(int(spots.size())<want && tries<60000) {
            tries++; const double x=(hash(tries,int(o.b)*7+1)*2-1)*world::HalfX,y=(hash(tries,int(o.b)*7+2)*2-1)*world::HalfY; const shape::Country k=shape::CountryAt(x,y); if(k.first!=o.b || k.share>.3) continue; const double z=Terrain(x,y); double away,q,w; int which;
            const double slope=std::hypot(Terrain(x+4,y)-Terrain(x-4,y),Terrain(x,y+4)-Terrain(x,y-4))/8.; if(z<1.5 || (steep?slope<.55 || slope>1.15:slope>.55) || shape::Kept(x,y)>.1 || InCityZone(x,y) || RoadNear(x,y,14.,away,q,which,w) || noord::Polar(x,y)) continue;
            std::set<std::string> small,middle,big; int s=0,m=0,b=0; std::vector<std::array<double,3>> crowns;
            for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) { const int u=int(std::floor(x/flora::Square))+i,v=int(std::floor(y/flora::Square))+j; auto [at,fresh]=squares.try_emplace(long(u)*100000+v); if(fresh) flora::Sow(u*flora::Square,v*flora::Square,[](double px,double py,double in) { return ZUID(px,py,in) || noord::Near(px,py,in); },at->second);
                for(const auto& g:at->second) { const flora::Plant& p=rows[g.row]; const double d=std::hypot(g.x-x,g.y-y),h=p.tall>0?p.tall*g.size:p.rock?1.*g.size:p.trunk>0?6.:1.*g.size; if(p.crown>0 && d<40) crowns.push_back({g.x,g.y,p.crown*g.size}); if(h>=2.6) { if(d<45) { b++; big.insert(p.model); } } else if(d<14) { m++; middle.insert(p.model); } } }
            for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) for(int turn=0;turn<3;turn++) { const int ci=int(std::floor(x/2.3))+i,cj=int(std::floor(y/2.3))+j; const double u=(ci+hash(ci,cj+turn*977))*2.3,v=(cj+hash(ci+turn*991,cj))*2.3; if(std::hypot(u-x,v-y)>5.) continue; const double h=Terrain(u,v); double shade=0; for(const auto& r:crowns) shade=std::max(shade,1.-std::hypot(r[0]-u,r[1]-v)/std::max(.1,r[2]));
                const double dice[3]={hash(ci+turn*31,cj+5),hash(ci+turn*37,cj+77),hash(ci+turn*41,cj+177)},sl=std::hypot(Terrain(u+1.5,v)-h,Terrain(u,v+1.5)-h)/1.5; const int n=flora::LowAt(u,v,h,sl,turn,shade,dice); if(n>=0) { s++; small.insert(lows[size_t(n)].model); } }
            sn+=s/78.5; sk+=double(small.size()); mn+=m; mk+=double(middle.size()); bn+=b; bk+=double(big.size()); s0+=!s; m0+=!m; b0+=!b; two+=(!s)+(!m)+(!b)>=2;
            spots.push_back({x,y,std::min(1.,double(small.size())/3.)+std::min(1.,m/6.)+std::min(1.,b/5.),s,m,b});
        }
        const double n=std::max<double>(1.,double(spots.size())); printf("%-9s %5zu | %5.2f %5.1f %4.0f%% | %6.1f %5.1f %4.0f%% | %6.1f %5.1f %4.0f%% | %3.0f%%\n",o.name,spots.size(),sn/n,sk/n,100*s0/n,mn/n,mk/n,100*m0/n,bn/n,bk/n,100*b0/n,100*two/n);
        std::sort(spots.begin(),spots.end(),[](const Spot& p,const Spot& q) { return p.score<q.score; }); printf("          emptiest:"); for(size_t k=0;k<std::min<size_t>(4,spots.size());k++) printf(" (%.0f, %.0f: %d/%d/%d)",spots[k].x,spots[k].y,spots[k].s,spots[k].m,spots[k].b); puts(""); fflush(stdout);
        if(!steep && 100*two/n>25.) { printf("DICHT_FAIL %s is a carpet with separate plants on it\n",o.name); bad=1; }
    }
    puts(bad?"DICHT FAIL":"DICHT OK"); return bad;
}
