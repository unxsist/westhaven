#include "IslandNevel.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>

namespace island::nevel
{
namespace
{
double Glide(double a,double b,double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3.-2.*t); }
constexpr double Cell=160.;
// How willingly mist lies in each kind of country: woods and wet land, not the red desert or the ice.
double Damp(double x,double y)
{
    using shape::Biome;
    const shape::Country c=shape::CountryAt(x,y);
    const auto one=[](Biome b) {
        switch(b) {
        case Biome::Giants: return 1.4;
        case Biome::Pine: case Biome::Swamp: case Biome::Jungle: return 1.;
        case Biome::Wood: case Biome::Flowers: return .85;
        case Biome::Meadow: case Biome::Heath: return .7;
        case Biome::Tundra: return .5;
        case Biome::Snow: return .35;
        default: return 0.;
        }
    };
    return one(c.first)*(1.-c.share)+one(c.second)*c.share;
}
std::vector<Bank> Find()
{
    const int nx=int(world::HalfX/Cell)*2+1,ny=int(world::HalfY/Cell)*2+1;
    std::vector<double> high(size_t(nx*ny));
    const auto X=[&](int i) { return (i-nx/2)*Cell; }; const auto Y=[&](int j) { return (j-ny/2)*Cell; };
    for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) high[size_t(j*nx+i)]=std::max(0.,LandShape(X(i),Y(j)));
    std::vector<Bank> all;
    for(int j=3;j<ny-3;j++) for(int i=3;i<nx-3;i++) {
        const double z=high[size_t(j*nx+i)]; if(z<4.) continue;
        const double damp=Damp(X(i),Y(j)); if(damp<=0.) continue;
        // How deep it lies: the land half a kilometre round it, compared with the floor. One open side is enough for a valley, a bare plain is none.
        double sum=0.,least=1.e9; int n=0,walls=0;
        for(int b=-3;b<=3;b++) for(int a=-3;a<=3;a++) if(a*a+b*b>=5 && a*a+b*b<=10) { const double h=high[size_t((j+b)*nx+i+a)]; sum+=std::min(h,z+160.)-z; least=std::min(least,h); walls+=h>z+18.; n++; }
        const double deep=sum/n; if(deep<14. || walls*2<n) continue;
        all.push_back({X(i),Y(j),z,std::clamp(260.+deep*2.2,300.,520.),std::clamp(damp*(.45+deep*.008),0.,1.)});
    }
    std::stable_sort(all.begin(),all.end(),[](const Bank& a,const Bank& b) { return a.thick*a.reach>b.thick*b.reach; });
    std::vector<Bank> out;
    // The forest of giants beside the harbour on the lake always has some: that is what it lives on. (There are more forests of giants: those are found as valleys like any other.)
    double gx=0.,gy=0.,gz=0.; int trees=0; const double hx=at::meerhaven.X(-2063.)+200.,hy=at::meerhaven.Y(-1010.);
    for(int j=-6;j<=6;j++) for(int i=-6;i<=6;i++) { const double x=hx+i*80.,y=hy+j*80.; if(std::hypot(x-hx,y-hy)>480. || shape::Part(shape::Biome::Giants,x,y)<.6) continue; gx+=x; gy+=y; gz+=std::max(0.,LandShape(x,y)); trees++; }
    if(trees) out.push_back({gx/trees,gy/trees,gz/trees-6.,460.,1.});
    for(const Bank& b:all) {
        if(int(out.size())>=Most) break;
        if(std::none_of(out.begin(),out.end(),[&](const Bank& o) { return std::hypot(o.x-b.x,o.y-b.y)<(o.reach+b.reach)*.62; })) out.push_back(b);
    }
    return out;
}
}

const std::vector<Bank>& Banks() { static const std::vector<Bank> all=Find(); return all; }
double Morning(double hour) { return Glide(4.6,6.,hour)*Glide(10.2,7.6,hour); }
double Much(const Weather& now)
{
    const double early=Morning(now.hour),steam=.55*now.wet*(1.-now.rain)*now.Daylight();
    return std::clamp(std::max({early,steam,.8*now.mist})*(1.-Glide(.5,.9,now.wind))*(1.-.7*now.rain),0.,1.);
}
}
