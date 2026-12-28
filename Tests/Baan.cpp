// Every five metres along every lane of the traffic, all over the world: is there really a road drawn under the wheels, or the deck of a bridge?
// And does the land lie where that road lies? What is drawn is asked of what draws it: the sheets of the cities (IslandCityFloor), and the rule of
// Countryside() in IslandWegen.inl. That nothing solid stands on a lane is looked at by Tests/Solid.cpp and vast::Lanes; that nothing grows there is
// marked by FIslandBuilder::KeepLanes(), which also counts in the game itself what this test can not see (WESTHAVEN_BAAN in the log).
#include "IslandBruggen.h"
#include "IslandCityFloor.h"
#include "IslandRace.h"
#include "IslandShape.h"
#include "IslandTraffic.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
using namespace island;

namespace
{
struct Drawn
{
    struct Tri { float x[3],y[3]; }; std::vector<Tri> all; std::unordered_map<long,std::vector<int>> cells;
    static long Key(double x,double y) { return long((x+9000.)/8.)*100000L+long((y+9000.)/8.); }
    Drawn()
    {
        for(int town=0;town<wijk::Towns();town++) for(const auto& s:wijk::Floor(town)) if(s.skin==wijk::Skin::Road || s.skin==wijk::Skin::Square) for(size_t k=0;k+2<s.faces.size();k+=3) {
            Tri t; for(size_t i=0;i<3;i++) { t.x[i]=s.corners[size_t(s.faces[k+i])].x; t.y[i]=s.corners[size_t(s.faces[k+i])].y; }
            const int id=int(all.size()); all.push_back(t); const double x0=std::min({t.x[0],t.x[1],t.x[2]}),x1=std::max({t.x[0],t.x[1],t.x[2]}),y0=std::min({t.y[0],t.y[1],t.y[2]}),y1=std::max({t.y[0],t.y[1],t.y[2]});
            for(double x=std::floor((x0+9000.)/8.)*8.-9000.;x<=x1;x+=8.) for(double y=std::floor((y0+9000.)/8.)*8.-9000.;y<=y1;y+=8.) cells[Key(x+4.,y+4.)].push_back(id);
        }
    }
    bool At(double x,double y) const
    {
        const auto f=cells.find(Key(x,y)); if(f==cells.end()) return false;
        for(int id:f->second) { const Tri& t=all[size_t(id)]; const auto side=[&](int a,int b) { return double(t.x[b]-t.x[a])*(y-t.y[a])-double(t.y[b]-t.y[a])*(x-t.x[a]); }; const double a=side(0,1),b=side(1,2),c=side(2,0); if((a>=-.02 && b>=-.02 && c>=-.02) || (a<=.02 && b<=.02 && c<=.02)) return true; }
        return false;
    }
};
}

int main()
{
    RoadNetwork roads; roads.Build(); const Drawn city; const auto& all=CountryRoads();
    int looked=0,bare=0,other=0; std::map<std::string,int> where;
    const auto line=roads.Lines();
    for(const auto& road:line) for(size_t i=0;i+1<road.line.size();i++) {
        const Waypoint &p=road.line[i],&q=road.line[i+1]; const double long_=std::hypot(q.x-p.x,q.y-p.y); if(long_<.01) continue;
        const double ax=(q.x-p.x)/long_,ay=(q.y-p.y)/long_;
        for(double s=0.;s<long_;s+=5.) for(double v:{-1.,-.35,.35,1.}) {
            const double off=v*(road.half-1.1),x=p.x+ax*s-ay*off,y=p.y+ay*s+ax*off; ++looked;
            if(city.At(x,y)) continue;
            // The road of the country, from where the city's asphalt ends (wijk::Crust) as far as its own half width goes.
            bool on=false,mine=false; double away=0.,along=0.,near=1.e9; int which=-1;      // near: to the edge of its asphalt. A lane of a broad road passes the middle of a narrow one that begins there
            if(wijk::Planned(x,y)) for(const auto& n:wijk::Of(wijk::TownAt(x,y)).nodes) on|=n.ring>0. && std::hypot(n.x-x,n.y-y)<n.ring+.6;       // the line of the map goes over a roundabout, the cars go round it
            if(!on) for(size_t w=0;w<all.size();w++) if(all[w].rank<3) { const auto& l=all[w].line; for(size_t k=0;k+1<l.size();k++) { if(std::abs(l[k].x-x)>40. || std::abs(l[k].y-y)>40.) continue; const double dx=l[k+1].x-l[k].x,dy=l[k+1].y-l[k].y,t=std::clamp(((x-l[k].x)*dx+(y-l[k].y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.),d=std::hypot(x-l[k].x-t*dx,y-l[k].y-t*dy); if(d<all[w].half+3. && d-all[w].half<near) { which=int(w); near=d-all[w].half; away=d; along=all[w].run[k]+(all[w].run[k+1]-all[w].run[k])*t; } } }
            if(which>=0) { const CountryRoad& w=all[size_t(which)]; mine=true; on=away<w.half+.4; const Waypoint mid=RoadAt(w,along); if(on && wijk::Planned(mid.x,mid.y) && wijk::Crust(mid.x,mid.y)>0.) on=false; for(const auto& g:brug::Overgangen().gat) on|=g.weg==which && along>=g.van-1. && along<=g.tot+1.; }
            if(on) continue;
            if(std::abs(y+90.)<11.7 && x>871. && x<wijk::Place("nieuw/poort-west").x) continue;            // the boulevard over the great bridge
            if(std::abs(y-242.)<8.4 && x>-681. && x<-140.) continue;             // the deck of the red bridge
            if(!mine && !wijk::Planned(x,y)) { ++other; continue; }              // round the harbour and the field: laid by hand, looked at in the game itself
            if(!mine && shape::Kept(x,y)>.5 && x>-1430. && x<900. && y>-100. && y<570.) { ++other; continue; }
            ++bare; const std::string key=std::to_string(int(std::floor(x/25.))*25)+","+std::to_string(int(std::floor(y/25.))*25)+(mine?std::string(" ")+all[size_t(which)].id:std::string(" a street")); if(!where[key]++) std::printf("  no road drawn under the lane at %.1f %.1f (%s, %.1f from its middle; planned %d, crust %.2f)\n",x,y,mine?all[size_t(which)].id:"a street",away,int(wijk::Planned(x,y)),wijk::Crust(x,y));
        }
    }
    std::printf("%s %d of %d points on the lanes without a road under them, in %d places (%d laid by hand: see WESTHAVEN_BAAN)\n",bare?"FAIL":"BAAN PASS",bare,looked,int(where.size()),other);
    return bare!=0;
}
