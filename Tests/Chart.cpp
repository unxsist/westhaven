// The map is true: what is a road on it is a road in the game and the other way round, water is water and land is land, and every
// place that was ever made is on it. It asks the world itself, so it stays true when the cities, the coast or the railway move.
#include "ChartWorld.h"
#include "IslandDino.h"
#include "IslandRail.h"
#include "IslandShape.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>
#include <set>
using namespace island;
namespace
{
int bad=0;
void Check(bool ok,const char* what,double x=0.,double y=0.) { if(!ok && ++bad<=25) std::printf("CHART FAIL %s at %.0f %.0f\n",what,x,y); }
double Clock() { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
struct Look { int r,g,b,n,lit; };
Look At(const chart::Plan& plan,double x,double y,double cell=.5) { uint8_t p[4]{},l=0; plan.Paint(x-cell*.5,y-cell*.5,cell,1,1,p,4,&l,1); return {p[2],p[1],p[0],p[3],l}; }
bool Rails(double x,double y)
{
    static const std::vector<RailPoint> line=[] { std::vector<RailPoint> l; for(double s=0.;s<RailLength();s+=6.) l.push_back(RailAt(s)); return l; }();
    for(const RailPoint& q:line) if(std::abs(q.x-x)<11. && std::abs(q.y-y)<11.) return true;
    return false;
}
// A road of its own tunnel: from above there is a hill.
bool Under(double x,double y)
{
    static const std::vector<Waypoint> deep=[] { std::vector<Waypoint> l; for(const RoadSpan& r:RoadSpans()) if(r.look==2) for(double at=r.from;at<=r.to;at+=6.) l.push_back(RoadAt(CountryRoads()[size_t(r.way)],at)); return l; }();
    for(const Waypoint& q:deep) if(std::abs(q.x-x)<11. && std::abs(q.y-y)<11.) return true;
    return false;
}
bool Paper(double x,double y,double free=0.) { return std::abs(x-chart::MiddleX)<chart::Wide*.5-free && std::abs(y-chart::MiddleY)<chart::High*.5-free; }
}
int main()
{
    const double t0=Clock();
    auto net=std::make_unique<RoadNetwork>(); net->Build(); const Atlas atlas;
    auto plan=std::make_unique<chart::Plan>(); chartworld::Roads(*plan,*net,atlas); plan->Settle(chartworld::Crowd);
    const double t1=Clock(); std::mt19937 dice(5);
    // ---- Everything he can drive on is a road on the map.
    int looks=0,cars=0,rounds=0; const auto lines=net->Lines(); const auto meets=net->Meetings();
    for(const auto& m:meets) rounds+=m.island>0.;
    const auto isle=[&](double x,double y) { for(const auto& m:meets) if(m.island>0. && std::hypot(m.x-x,m.y-y)<m.island+1.) return true; return false; };     // the middle of a roundabout
    Check(lines.size()>20,"the network has roads");
    for(const auto& l:lines) for(size_t i=1;i<l.line.size();i++) {
        const Waypoint &a=l.line[i-1],&b=l.line[i]; const double long_=std::hypot(b.x-a.x,b.y-a.y); const int n=std::max(1,int(long_/6.));
        for(int k=0;k<n;k++) { const double x=a.x+(b.x-a.x)*k/n,y=a.y+(b.y-a.y)*k/n; if(isle(x,y)) { Check(!plan->OnRoad(x,y,-2.),"a road over the island of a roundabout",x,y); continue; } Check(plan->OnRoad(x,y),"a road that is not on the map",x,y); Check(Paper(x,y),"a road beside the paper",x,y); looks++; }
    }
    for(const Street& s:atlas.Roads()) for(const Waypoint& w:s.line) { if(isle(w.x,w.y)) continue; Check(plan->OnRoad(w.x,w.y,.1),"a way that is not on the map",w.x,w.y); looks++; }
    // Every car in the world drives on one, a while long.
    Pose him; him.x=0.; him.y=0.;
    for(int t=0;t<60*30;t++) { net->Step(1./30.,him,true,false); if(t%60==0) for(const Driver& d:net->Cars()) { Check(plan->OnRoad(d.p.x,d.p.y,.3),"a car beside every road of the map",d.p.x,d.p.y); cars++; } }
    // ---- And every road of the map is one in the game.
    int back=0;
    for(const chart::Course& c:plan->courses) for(size_t i=1;i<c.line.size();i++) {
        const Waypoint &a=c.line[i-1],&b=c.line[i]; const double long_=std::hypot(b.x-a.x,b.y-a.y); const int n=std::max(1,int(long_/8.));
        for(int k=0;k<n;k++) {
            Pose p; p.x=a.x+(b.x-a.x)*k/n; p.y=a.y+(b.y-a.y)*k/n; Pose found; if(isle(p.x,p.y)) continue;
            double off,high,along; int which; Check(net->Touches(p,1.,1.) || atlas.OnRoad(p.x,p.y,100.,found) || RoadNear(p.x,p.y,3.,off,high,which,along),"a road of the map that is none in the game",p.x,p.y); back++;
        }
    }
    // It is painted there too: asphalt, a line or a crossing, never grass or water.
    int painted=0;
    for(int k=0;k<500;k++) {
        const auto& l=lines[dice()%lines.size()]; if(l.line.size()<2) continue;
        const size_t i=1+dice()%(l.line.size()-1); const Waypoint &a=l.line[i-1],&b=l.line[i]; const double t=(dice()%1000)/1000.,d=std::max(.01,std::hypot(b.x-a.x,b.y-a.y)),off=l.half*.5;
        const double x=a.x+(b.x-a.x)*t-(b.y-a.y)/d*off,y=a.y+(b.y-a.y)*t+(b.x-a.x)/d*off; if(isle(x,y) || Rails(x,y) || Under(x,y) || (std::abs(x-PitchX)<56. && std::abs(y)<37.)) continue; const Look c=At(*plan,x,y);       // where the railway goes over it he sees the railway, over a tunnel the hill
        const int high=std::max({c.r,c.g,c.b}),low=std::min({c.r,c.g,c.b});
        Check(c.n>127 && (high-low<46 || (c.r>200 && c.g>150)),"a road that is painted like something else",x,y); painted++;
    }
    // ---- Water is water and land is land. Only the last metres of a beach may be either.
    int land=0,sea=0; std::uniform_real_distribution<double> wide(-chart::Wide*.5+5.,chart::Wide*.5-5.),high(-chart::High*.5+5.,chart::High*.5-5.);
    const auto bare=std::make_unique<chart::Plan>(); bare->Settle(chartworld::Crowd);
    for(int k=0;k<6000;k++) {
        const double x=chart::MiddleX+wide(dice),y=chart::MiddleY+high(dice),z=Terrain(x,y);
        bool edge=false; for(int i=0;i<8;i++) edge|=(Terrain(x+3.*std::cos(i*.7854),y+3.*std::sin(i*.7854))>0.)!=(z>0.);
        if(edge || Rails(x,y)) continue;                 // a bridge of the railway lies over the water
        const auto& n=chart::nature; const int bed=n.bed && z<=0.?n.bed(x,y):0;
        if(z>0. && n.stream && n.stream(x,y)<1.8) continue;      // a river is water on the land
        bool lake=false; if(z>0. && n.lakes) for(const auto& l:n.lakes()) lake|=std::hypot(x-l.x,y-l.y)<l.reach+4.; if(lake) continue;
        const Look c=At(*bare,x,y); Check((c.n>127)==(z>0.),z>0.?"land that is painted as water":"water that is painted as land",x,y); (z>0.?land:sea)++;
        if(z<=0. && bed!=19 && bed!=20) Check(c.b>c.r,"water that is not blue",x,y);
    }
    Check(land>800 && sea>800,"the dice saw both land and water");
    // ---- The places.
    const char* all[]={"Mijn huis","Cruiseschip","Grote sprong","Vliegveld","Haven","Brugsprint","Hoogbouw","Bergpas","Bergmeer","Zuidmeer","Westerstad","Stadion","Kermis","Boerderij","Strand","Kartbaan","Vulkaan","Schateiland",
        "Kasteel","Booreiland","Megasprong","Dorp","Waterval","Raketbasis","Containerhaven","Oude stad","Goudstad","Winterdorp","Boemterrein","Racebaan","Vuurtoren","Brandweer","Ziekenhuis","Dino-eiland","Grot"};
    const auto& spots=Atlas::Spots(); std::set<std::string> names;
    for(const Spot& s:spots) {
        names.insert(s.name); Check(Paper(s.x,s.y,60.),s.name,s.x,s.y);
        const double z=Surface(s.x,s.y);
        // A boat starts on the water, and a rig and a ship stand in it. Everything else has land under it.
        const std::string name=s.name; const bool afloat=s.sort==Sort::Boat || s.sort==Sort::Heli || name=="Waterval" || name=="Grot" || name=="Regenboogbaai" || name=="Blokkeneiland";     // a landing stage, a ledge of stone, the round deck of the fishing hamlet, and blocks
        if(!afloat && z<-.9) { std::printf("  %s: %.1f m deep\n",s.name,-z); Check(false,"a place on land that lies in the water",s.x,s.y); }
        // From above the map says the same as the place itself.
        const Look c=At(*bare,s.x,s.y); if(std::abs(Terrain(s.x,s.y))>.8) Check((c.n>127)==(Terrain(s.x,s.y)>0.),s.name,s.x,s.y);
    }
    for(const char* name:all) if(!names.count(name)) { std::printf("  there is no %s\n",name); Check(false,"a place that is missing"); }
    Check(names.size()==spots.size(),"every place has a name of its own"); for(const Spot& s:spots) Check(s.mark>=0 && s.mark<192,"room in his memory for every place",s.x,s.y);
    Check(std::string(spots[0].name)=="Mijn huis" && std::string(spots[33].name)=="Dino-eiland","the places kept their numbers, or what he found moves to another place");
    for(const Station& s:Stations()) { const RailPoint q=RailAt(s.at); Check(Paper(q.x,q.y,60.),"a station beside the paper",q.x,q.y); Check(Terrain(q.x,q.y)>0. || (q.z>4. && plan->Offing(q.x,q.y)<90.),"a station in the sea",q.x,q.y); }       // over the water it is allowed, on legs, close to the shore
    // ---- What sails is on the water of the map, all day long.
    int sails=0; for(int i=0;i<SeaCount;i++) for(double t=0.;t<1200.;t+=31.) { const Pose p=SeaTraffic(i,t).pose; Check(Terrain(p.x,p.y)<-1.2,"a ship in the shallows",p.x,p.y); if(!Paper(p.x,p.y,8.)) continue; const Look c=At(*bare,p.x,p.y,1.); Check(c.n<128 || Terrain(p.x,p.y)<=.0,"a ship on land",p.x,p.y); sails++; }
    // ---- How long a piece takes. It is made on the side, but it has to come in time.
    double worst=0.,sum=0.; std::vector<uint8_t> px(128*128*4),lit(128*128); int count=0;
    for(int k=0;k<24;k++) { const auto& l=lines[dice()%lines.size()]; const Waypoint& w=l.line[l.line.size()/2]; const double a=Clock(); plan->Paint(w.x-32.,w.y-32.,.5,128,128,px.data(),512,lit.data(),128); const double b=Clock()-a; worst=std::max(worst,b); sum+=b; count++; }
    std::printf("%d roundabouts\n",rounds); std::printf("map: %d spots of road and %d cars on it, %d back, %d painted; %d land, %d sea, %d ships; %d places; ready in %.0f ms, a block %.1f ms (at most %.1f)\n",looks,cars,back,painted,land,sea,sails,int(spots.size()),t1-t0,sum/count,worst);
    if(bad) { std::printf("%d wrong\n",bad); return 1; }
    std::printf("CHART PASS\n"); return 0;
}
