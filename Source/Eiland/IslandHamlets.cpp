#include "IslandHamlets.h"
#include "IslandCityPlan.h"
#include "IslandHamletSpel.h"
#include <algorithm>
#include <cmath>
#include <cstring>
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
const std::vector<Guest>& Guests()
{
    static const std::vector<Guest> made=[] {
        std::vector<Guest> out; const auto toys=Plays(); const Made& a=All();
        for(const Place& P:PlaceTable) {
            const size_t first=out.size(); std::vector<int> here; for(int k=0;k<int(toys.size());k++) if(std::hypot(toys[size_t(k)].x-P.x,toys[size_t(k)].y-P.y)<34.) here.push_back(k);
            // Dry and nearly level, beside the houses, the toys, the paths, the lanterns and each other, and on no road.
            const auto fits=[&](double x,double y) {
                const double z=Terrain(x,y); if(z<.45) return false;
                for(int h=P.house;h<P.house+P.houses;h++) if(Off(HouseTable[h],x,y)<.95) return false;
                for(int k:here) if(std::hypot(toys[size_t(k)].x-x,toys[size_t(k)].y-y)<WideOf(toys[size_t(k)])+(toys[size_t(k)].kind==Toy::Swing || toys[size_t(k)].kind==Toy::Seesaw?2.4:.75)) return false;
                for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(const auto it=a.rows.find(Key(x+i*Cell,y+j*Cell));it!=a.rows.end()) for(int k:it->second) if(std::hypot(a.treads[size_t(k)].x-x,a.treads[size_t(k)].y-y)<.80) return false;
                for(const Lamp& l:a.lamps) if(std::hypot(l.x-x,l.y-y)<.7) return false;
                for(size_t k=first;k<out.size();k++) if(std::hypot(out[k].x-x,out[k].y-y)<1.15) return false;
                for(int k=0;k<8;k++) if(std::abs(Terrain(x+.6*std::cos(k*.7854),y+.6*std::sin(k*.7854))-z)>.26) return false;
                for(int t:{0,1}) if(wijk::Clear(wijk::Of(t),x,y,12.)<1.4) return false;
                return true; };
            const auto stand=[&](double x,double y,double tx,double ty,bool child,const char* does,int holds) { out.push_back({x,y,Terrain(x,y),std::atan2(ty-y,tx-x),child,does,holds}); };
            // Somebody at a distance r from (mx,my) who looks at it; where, the number decides.
            const auto round=[&](double mx,double my,double r,int n,bool child,const char* does,int holds) { for(double far=r;far<r+2.6;far+=.5) for(int k=0;k<16;k++) { const double w=(n*2.4+Dice(mx,my,7)*6.28)+(k%2?1:-1)*(k+1)/2*.3927,x=mx+far*std::cos(w),y=my+far*std::sin(w); if(fits(x,y)) { stand(x,y,mx,my,child,does,holds); return true; } } return false; };
            int fire=-1; for(int k:here) if(toys[size_t(k)].kind==Toy::Fire) { fire=k; break; }
            if(fire>=0) { const Play& F=toys[size_t(fire)]; round(F.x,F.y,2.3,0,false,"Talk",1); round(F.x,F.y,2.3,1,true,"Eat",2); round(F.x,F.y,2.3,2,false,"Hips",0); }
            // A child at what sounds, and one that cannot wait.
            std::vector<int> groups; for(int k:here) { const Play& T=toys[size_t(k)]; bool had=T.kind==Toy::Fire || T.kind==Toy::Honk; for(int g:groups) had=had || g==T.group; if(!had) groups.push_back(T.group); }
            for(size_t g=0;g<groups.size() && g<2;g++) { double mx=0.,my=0.; int n=0; for(int k:here) if(toys[size_t(k)].group==groups[g]) { mx+=toys[size_t(k)].x; my+=toys[size_t(k)].y; n++; } mx/=n; my/=n;
                const Play* one=nullptr; for(int k:here) if(toys[size_t(k)].group==groups[g] && (!one || Dice(toys[size_t(k)].x,toys[size_t(k)].y,5)<Dice(one->x,one->y,5))) one=&toys[size_t(k)];
                round(one->x,one->y,WideOf(*one)+1.1,int(g)+1,true,g?"Clap":"Dance",0); if(!g) round(one->x,one->y,WideOf(*one)+1.5,3,true,"Hop",0); if(!g && fire<0) round(mx,my,5.4,4,false,"Photo",3); }
            // Two who have not seen each other for an hour.
            for(int k=0;k<40;k++) { const double w=k*2.4+Dice(P.x,P.y,9)*6.28,r=6.5+(k%8),x=P.x+r*std::cos(w),y=P.y+r*std::sin(w),v=w+1.2,u=x+1.35*std::cos(v),q=y+1.35*std::sin(v); if(!fits(x,y) || !fits(u,q) || std::abs(Terrain(x,y)-Terrain(u,q))>.3) continue; stand(x,y,u,q,false,"Talk",0); stand(u,q,x,y,false,k%2?"Hips":"Talk",k%2?0:1); break; }
            // Whoever lives there, before his door, waves at who comes.
            for(int h=P.house,n=0;h<P.house+P.houses && n<2;h++) { const House& H=HouseTable[h]; const double ox=std::cos(H.yaw),oy=std::sin(H.yaw); for(double e:{2.1,-2.1,2.9,-2.9}) { const double v=double(H.y1)+1.7,x=H.x+oy*e+ox*v,y=H.y-ox*e+oy*v; if(!fits(x,y) || std::abs(Terrain(x,y)-H.z)>1.6) continue; stand(x,y,x+ox,y+oy,false,n?"Stand":"Wave",0); n++; break; } }
        }
        return out; }();
    return made;
}
// The grass as Tools/gevel/verre2.py draws it (heuvel1 and turf1: `hoogte`). What carries him there is a stair of flat blocks under it: he stood in the grass up to his knees.
namespace
{
double Heuvel(double u,double v)
{
    if(v>-.80 || v<-10.5 || std::abs(u)>6.7) return -9.;
    const double r=std::hypot(u/6.3,(v+5.2)/(v<-5.2?5.1:9.)); if(r>=1.) return -9.;
    return 3.7*std::pow(1.-std::pow(r,2.6),.8)+.05*std::sin(u*1.7)*std::cos(v*1.3);
}
double Zoden(double u,double v)
{
    if(v>-.42 || v<-9.08 || u<-6.98 || u>7.55) return -9.;
    constexpr double Eave=2.15,Rise=2.15,Wide=3.05,Left=-6.7,Last=Left+Wide*2.5;
    double z=-9.; for(int k=0;k<3;k++) z=std::max(z,Eave+Rise-Rise*std::abs(u-(Left+Wide*(k+.5)))/(Wide*.5));
    if(u<Left+Wide*3.) z=std::max(z,Eave-.10);
    if(u>Last) z=std::max(Eave+Rise-(u-Last)*.655,-.3);
    const double back=std::clamp((-4.4-v)/1.2,0.,1.),flat=u<Last?Eave+Rise-.25:z;
    return z*(1.-back)+std::max(z,flat)*back+.10+.035*std::sin(u*3.1)*std::cos(v*2.7);
}
}
double Rug(double x,double y,double z)
{
    for(const House& h:HouseTable) {
        const double dx=x-h.x,dy=y-h.y; if(dx*dx+dy*dy>196.) continue;
        const char* const name=h.model+6; const bool hill=!std::strcmp(name,"Heuvel1"); if(!hill && std::strcmp(name,"Turf1")) continue;
        const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),u=dx*oy-dy*ox,v=dx*ox+dy*oy,low=z-h.z;
        if(hill && std::abs(u)<2.6 && v>-6.7 && low<1.6) return 0.;       // in the room, under the hill
        const double over=(hill?Heuvel(u,v):Zoden(u,v))-low; return over>0. && over<1.6?over:0.;
    }
    return 0.;
}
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
