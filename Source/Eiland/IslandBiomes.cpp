// The machine that sows: see IslandBiomes.h. Every plant throws dice that belong to its place and its model, so that both computers grow the same
// wood, and a row more in a table moves nothing of the others.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include "IslandBiomes.h"
#include "IslandNoordHart.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::flora
{
#if __has_include("IslandBiomeNoord.inl")
#include "IslandBiomeNoord.inl"
#define NOORD 1
#else
#define NOORD 0
#endif
#if __has_include("IslandBiomeZuid.inl")
#include "IslandBiomeZuid.inl"
#define ZUID 1
#else
#define ZUID 0
#endif
#include "IslandBiomeEerst.inl"
namespace
{
uint32_t Mix(uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
struct Dice { uint32_t s; double operator()() { s=Mix(s+0x9e3779b9u); return s/4294967296.; } };
uint32_t Name(const char* t) { uint32_t h=2166136261u; while(*t) h=(h^uint8_t(*t++))*16777619u; return h; }
double Lattice(int i,int j,uint32_t seed) { return Mix(uint32_t(i)*374761393u+uint32_t(j)*668265263u+seed*2246822519u)/4294967296.; }
double Smooth(double a,double b,double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x); }
double Field(double x,double y,uint32_t seed)
{
    const int i=int(std::floor(x)),j=int(std::floor(y)); double u=x-i,v=y-j; u=u*u*(3.-2.*u); v=v*v*(3.-2.*v);
    return (Lattice(i,j,seed)*(1.-u)+Lattice(i+1,j,seed)*u)*(1.-v)+(Lattice(i,j+1,seed)*(1.-u)+Lattice(i+1,j+1,seed)*u)*v;
}
// 1 in a grove, 0 between them: about four tenths of the land is grove, and the edges fray.
double Grove(double x,double y,double wide,int kin,uint32_t own)
{
    const uint32_t seed=kin?uint32_t(std::abs(kin))*7919u:own; const double f=.68*Field(x/wide,y/wide,seed)+.32*Field(x/wide*2.7+9.,y/wide*2.7,seed+1u);
    const double g=Smooth(.47,.60,f); return kin<0?1.-g:g;
}
// Inside from .. to, fading out over a tenth of the way (at least `least`).
double Between(double v,double from,double to,double least)
{
    const double soft=std::clamp((to-from)*.1,least,least*12.); return Smooth(from-soft*.2,from+soft,v)*(1.-Smooth(to-soft,to+soft*.2,v));
}
template<class Row> bool Has(std::span<const Row> rows,Biome what) { for(const Row& r:rows) if(r.biome==what) return true; return false; }
template<class Row> std::vector<Row> Join([[maybe_unused]] std::span<const Row> north,[[maybe_unused]] std::span<const Row> south,std::span<const Row> first)
{
    std::vector<Row> out(north.begin(),north.end()); out.insert(out.end(),south.begin(),south.end()); const std::vector<Row> given=out;
    for(const Row& r:first) if(!Has(std::span<const Row>(given),r.biome)) out.push_back(r);
    return out;
}
double Damp(double x,double y,double shore,double z,const shape::Country& c)
{
    const double stream=1.-Smooth(1.2,4.,shape::Stream(x,y)),low=(1.-Smooth(10.,45.,shore))*(1.-Smooth(1.6,3.2,z));
    const double bog=(c.first==Biome::Swamp?1.-c.share:0.)+(c.second==Biome::Swamp?c.share:0.); return std::max({stream,low*.7,bog});
}
double Share(const shape::Country& c,Biome b) { return (c.first==b?1.-c.share:0.)+(c.second==b && c.second!=c.first?c.share:0.); }
double Likes(double damp,double wet) { return damp>0.?1.-damp*(1.-wet):1.+damp*wet; }
}
std::span<const Plant> Plants()
{
    static const std::vector<Plant> all=Join<Plant>(
#if NOORD
        NoordPlants,
#else
        {},
#endif
#if ZUID
        ZuidPlants,
#else
        {},
#endif
        EerstPlants);
    return all;
}
std::span<const Low> Lows()
{
    static const std::vector<Low> all=Join<Low>(
#if NOORD
        NoordLows,
#else
        {},
#endif
#if ZUID
        ZuidLows,
#else
        {},
#endif
        EerstLows);
    return all;
}
const Soil& SoilOf(Biome what)
{
    static const std::vector<Soil> all=Join<Soil>(
#if NOORD
        NoordSoils,
#else
        {},
#endif
#if ZUID
        ZuidSoils,
#else
        {},
#endif
        EerstSoils);
    for(const Soil& s:all) if(s.biome==what) return s;
    return all.front();
}
// Beside a runway and under the way in no trees grow, as at every airfield: a strip along it, and past its ends a wedge that gets wider.
static bool WayIn(double x,double y)
{
    const double west=at::VX(-645.),east=at::VX(860.),past=std::max({0.,west-x,x-east});
    return past<420. && std::abs(y-at::VY(0.))<130.+past*.12;
}
// The valley where people live, from the old town to the great bridge, is a meadow with groves in it and no closed wood: 1 in the middle of it, 0 outside.
static double Valley(double x,double y) { return 1.-Smooth(.72,1.05,std::hypot((x+150.)/900.,(y-20.)/370.)); }
// Between the house where he lives and the hills it stays the open field it always was: a tree here and there. 1 on it, 0 outside.
static double Field(double x,double y) { const auto In=[](double v,double a,double b) { return Smooth(a-30.,a+10.,v)*(1.-Smooth(b-10.,b+30.,v)); }; return In(x,-790.,-505.)*In(y,-128.,335.); }
void Sow(double x0,double y0,const std::function<bool(double,double,double)>& taken,std::vector<Grown>& out)
{
    const auto rows=Plants(); static const std::vector<uint32_t> names=[&] { std::vector<uint32_t> n; for(const Plant& p:rows) n.push_back(Name(p.model)^(uint32_t(p.biome)*2654435761u)); return n; }();
    // Which biomes are there at all in this square, and is there land, and sea?
    uint32_t here=0; bool land=false,sea=false;
    for(int j=0;j<=6;j++) for(int i=0;i<=6;i++) { const double x=x0+Square*i/6.,y=y0+Square*j/6.,z=Terrain(x,y); const shape::Country c=shape::CountryAt(x,y); here|=1u<<int(c.first)|1u<<int(c.second); (z>-1.?land:sea)=true; sea|=z<.5; }
    here|=sea?1u:0u; const int a=int(std::floor(x0/Square+.5)),b=int(std::floor(y0/Square+.5)); constexpr double Ha=Square*Square/10000.;
    struct Stand { float x,y,r; }; std::vector<Stand> trees; const size_t from=out.size();
    for(size_t r=0;r<rows.size();r++) {
        const Plant& p=rows[r]; if(!(here>>int(p.biome)&1u) || (p.high<0.?!sea:!land)) continue;
        Dice dice{Mix(names[r]+uint32_t(a+512)*73856093u)^Mix(uint32_t(b+512)*19349663u+names[r])}; const double want=p.many*Ha; const int n=int(want)+(dice()<want-std::floor(want)?1:0);
        const double edge=p.apart*.5;                          // nothing with a crown on the line between two squares, so that they need not know of each other
        for(int k=0;k<n;k++) {
            const double x=x0+edge+dice()*(Square-2.*edge),y=y0+edge+dice()*(Square-2.*edge),luck=dice(),turn=dice(),yaw=p.spin>0.?turn*360.*p.spin:(turn-.5)*24.,t=(dice()+dice())*.5;
            double may=1.; if(p.clump>0.) may*=1.-p.clump*(1.-Grove(x,y,p.wide,p.kin,names[r]));
            if(luck>=may) continue;
            const double z=Terrain(x,y); if(p.high<0.) { if(z>=0.) continue; } else if(z<=0.) continue;
            if(p.apart>0. && p.high>0. && (WayIn(x,y) || std::hypot(x-690.,y-890.)<40.)) continue;      // and none on the south-east cape: there the bridge to the island of blocks comes down
            if(p.apart>0. && p.high>0. && !p.rock) { may*=(1.-.88*Valley(x,y)*(1.-Grove(x,y,85.,41,0u)))*(1.-.86*Field(x,y)); if(luck>=may) continue; }
            may*=p.high<0.?Between(z,p.low,p.high,.5):Between(z,p.low,p.high,.4); if(luck>=may) continue;
            const shape::Country c=shape::CountryAt(x,y); if(!(p.biome==Biome::Sea && z<0.)) { may*=Share(c,p.biome); if(luck>=may) continue; }
            if(p.bed!=Bed::Any && shape::SeabedAt(x,y)!=p.bed) continue;
            const double slope=std::hypot(Terrain(x+2.,y)-Terrain(x-2.,y),Terrain(x,y+2.)-Terrain(x,y-2.))*.25;
            may*=(p.flat>0.?Smooth(p.flat*.8,p.flat*1.15,slope):1.)*(1.-Smooth(p.steep*.85,p.steep*1.1,slope)); if(luck>=may) continue;
            if(p.high>0.) { may*=noord::Fits(p.tall,p.rock,x,y,z); if(luck>=may) continue; }
            const double shore=z<0.?-shape::Shore(x,y):shape::Shore(x,y);
            if(p.shore>=0. || p.inland<1.e8) { may*=(p.shore>=0.?Smooth(p.shore*.9-1.,p.shore*1.1+1.,shore):1.)*(p.inland<1.e8?1.-Smooth(p.inland*.85,p.inland*1.1,shore):1.); if(luck>=may) continue; }
            if(p.damp!=0.) { may*=Likes(p.damp,Damp(x,y,shore,z,c)); if(luck>=may) continue; }
            if(z>0. && (shape::Stream(x,y)<1.1 || shape::Shelved(x,y)>.25 || (shape::Kept(x,y)>.5 && !zuid::Garden(x,y)) || zuid::Dunes(x,y)>.9)) continue;          // not in a river nor on a dune that wanders, and the places have gardens of their own
            const double size=p.small+(p.big-p.small)*t; if(p.apart>0.) { bool free=true; for(const Stand& s:trees) free=free && std::hypot(s.x-x,s.y-y)>=.5*(s.r+p.apart); if(!free) continue; }
            if(taken(x,y,p.road+p.trunk*size)) continue;
            if(p.apart>0.) trees.push_back({float(x),float(y),float(p.apart)});
            out.push_back({float(x),float(y),float(z),float(yaw),float(size),uint16_t(r)});
        }
    }
    (void)from;
}
int LowAt(double x,double y,double z,double slope,int turn,double shade,const double dice[3])
{
    if(noord::Polar(x,y) || noord::Track(x,y)<.46) return -1;
    const double brink=z>0.?shape::Stream(x,y):9.; if(brink<.93) return -1;          // nothing grows in running water; in its rim only what likes wet feet
    const auto rows=Lows(); static const std::vector<uint32_t> names=[&] { std::vector<uint32_t> n; for(const Low& p:rows) n.push_back(Name(p.model)^(uint32_t(p.biome)*2654435761u)); return n; }();
    const shape::Country c=shape::CountryAt(x,y); const Biome b=z<-.1?Biome::Sea:dice[0]<c.share?c.second:c.first; if(b!=Biome::Sea && zuid::Dunes(x,y)>.7) return -1; double sum=0.,shore=-1.e9,wet=-1.;
    for(size_t r=0;r<rows.size();r++) {
        const Low& p=rows[r]; if(p.biome!=b || p.turn!=turn || (brink<1.12 && p.damp<.8)) continue;
        double may=p.share; if(p.clump>0.) may*=1.-p.clump*(1.-Grove(x,y,p.wide,p.kin,names[r]));
        may*=p.high<0.?(z<0.?Between(z,p.low,p.high,.5):0.):Between(z,p.low,p.high,.3); may*=1.-Smooth(p.steep*.85,p.steep*1.1,slope); if(may<=0.) continue;
        if(p.shore>=0. || p.inland<1.e8 || p.damp!=0.) { if(shore<-1.e8) shore=std::abs(shape::Shore(x,y)); may*=(p.shore>=0.?Smooth(p.shore*.9-1.,p.shore*1.1+1.,shore):1.)*(p.inland<1.e8?1.-Smooth(p.inland*.85,p.inland*1.1,shore):1.); }
        if(p.damp!=0.) { if(wet<0.) wet=Damp(x,y,shore,z,c); may*=Likes(p.damp,wet); }
        may*=p.shade>0.?1.-p.shade*(1.-shade):1.+p.shade*shade;
        sum+=may; if(dice[1]<sum) return int(r);
    }
    return -1;
}
}
