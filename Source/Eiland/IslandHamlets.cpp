#include "IslandHamlets.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace island::hamlet
{
namespace
{
#include "IslandHamletsTable.inl"
// The same number for the same thing, everywhere.
double Dice(double x,double y,int n) { uint32_t h=uint32_t(int(std::lround(x*8.)))*73856093U ^ uint32_t(int(std::lround(y*8.)))*19349663U ^ uint32_t(n)*83492791U; h^=h>>15; h*=2246822519U; h^=h>>13; h*=3266489917U; h^=h>>16; return double(h%100000U)/100000.; }
// How far a place lies outside the outline of a house. Below zero: inside.
double Off(const House& h,double x,double y)
{
    const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),dx=x-h.x,dy=y-h.y,u=dx*oy-dy*ox,v=dx*ox+dy*oy;
    const double a=std::max(double(h.x0)-u,u-double(h.x1)),b=std::max(double(h.y0)-v,v-double(h.y1));
    return a>0. && b>0.?std::hypot(a,b):std::max(a,b);
}
constexpr double Cell=16.;
int64_t Key(double x,double y) { return (int64_t(std::floor(x/Cell))<<32) ^ int64_t(uint32_t(int(std::floor(y/Cell)))); }
struct Made
{
    std::vector<Tread> treads; std::vector<Lamp> lamps;
    std::unordered_map<int64_t,std::vector<int>> rows,near;             // the stones, and the houses, by square
    Made()
    {
        for(int h=0;h<int(std::size(HouseTable));h++) { const House& H=HouseTable[h]; for(double x=H.x-32.;x<=H.x+32.;x+=Cell) for(double y=H.y-32.;y<=H.y+32.;y+=Cell) near[Key(x,y)].push_back(h); }
        for(const Place& P:PlaceTable) {
            const auto inside=[&](double x,double y,double by) { for(int h=P.house;h<P.house+P.houses;h++) if(Off(HouseTable[h],x,y)<by) return true; return false; };
            const auto close=[&](double x,double y,double by) { for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(const auto it=rows.find(Key(x+i*Cell,y+j*Cell));it!=rows.end()) for(int k:it->second) if(std::hypot(treads[size_t(k)].x-x,treads[size_t(k)].y-y)<by) return true; return false; };
            for(int w=P.path;w<P.path+P.paths;w++) {
                const auto& L=PathTable[size_t(w)]; double left=.4,lamp=7.; int nth=0;
                for(size_t i=1;i<L.size();i++) {
                    const double dx=L[i].x-L[i-1].x,dy=L[i].y-L[i-1].y,len=std::hypot(dx,dy); if(len<.01) continue;
                    const double ux=dx/len,uy=dy/len;
                    for(;left<len;left+=P.look==1?.46:.80) {
                        const double side=(Dice(L[i].x+left,L[i].y,3)-.5)*(P.look==1?.05:.30),x=L[i-1].x+ux*left-uy*side,y=L[i-1].y+uy*left+ux*side;
                        lamp-=P.look==1?.46:.80; nth++;
                        if(inside(x,y,.05) || close(x,y,P.look==1?.40:.62) || std::hypot(x-P.x,y-P.y)<4.2) continue;
                        const double z=Terrain(x,y),e=(Terrain(x+.5,y)-Terrain(x-.5,y)),s=(Terrain(x,y+.5)-Terrain(x,y-.5));
                        if(z<.16) continue;
                        rows[Key(x,y)].push_back(int(treads.size()));
                        treads.push_back({x,y,z,std::atan2(uy,ux)+(P.look==1?(Dice(x,y,5)-.5)*.10:(Dice(x,y,5)-.5)*1.4),.86+.30*Dice(x,y,7),e,s,P.look});
                        if(lamp<0. && !inside(x,y,1.8)) {
                            const double q=nth%2?1.25:-1.25,lx=x-uy*q,ly=y+ux*q;
                            if(!inside(lx,ly,.9) && Terrain(lx,ly)>.5 && std::hypot(lx-P.x,ly-P.y)>7.) { bool free=true; for(const Lamp& o:lamps) free&=std::hypot(o.x-lx,o.y-ly)>7.; if(free) { lamps.push_back({lx,ly,Terrain(lx,ly),std::atan2(uy,ux),P.look}); lamp=11.; } }
                        }
                    }
                    left-=len;
                }
            }
        }
        // No lantern in the way of a path that came later.
        std::erase_if(lamps,[&](const Lamp& l) { for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(const auto it=rows.find(Key(l.x+i*Cell,l.y+j*Cell));it!=rows.end()) for(int k:it->second) if(std::hypot(treads[size_t(k)].x-l.x,treads[size_t(k)].y-l.y)<.85) return true; return false; });
    }
};
const Made& All() { static const Made one; return one; }
}
std::span<const Place> Places() { return PlaceTable; }
std::span<const House> Houses() { return HouseTable; }
const std::vector<std::vector<Waypoint>>& Paths() { return PathTable; }
const std::vector<Tread>& Treads() { return All().treads; }
const std::vector<Lamp>& Lamps() { return All().lamps; }
bool Taken(double x,double y,double within)
{
    bool any=false; for(const Place& P:PlaceTable) { const double dx=x-P.x,dy=y-P.y; if(dx*dx+dy*dy<170.*170.) { any=true; if(dx*dx+dy*dy<(within+7.)*(within+7.)) return true; } }
    if(!any) return false;
    const Made& a=All();
    if(const auto it=a.near.find(Key(x,y));it!=a.near.end()) for(int h:it->second) if(Off(HouseTable[h],x,y)<within+.6) return true;
    // Before a door it stays open for two steps; along a path as wide as somebody is.
    const double reach=std::min(within,3.)+.9;
    for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(const auto it=a.rows.find(Key(x+i*Cell,y+j*Cell));it!=a.rows.end()) for(int k:it->second) if(std::hypot(a.treads[size_t(k)].x-x,a.treads[size_t(k)].y-y)<reach) return true;
    return false;
}
}
