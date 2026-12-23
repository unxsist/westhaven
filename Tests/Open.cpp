// Can he still go everywhere? What looks solid gets a wall by itself (IslandSolid.cpp), measured from the drawn models, and on 23 December that had shut halls,
// doors and stairs. So here everybody's own places are asked, with those walls and without them: where somebody stands or waits, platforms and stairs, every
// floor that somebody laid, the roads, the rails and the race lines. The world is Tests/World.txt, as the game wrote it down.
//   Open [world] [lines]
#undef NDEBUG
#define main ChildMain
#include "Child.cpp"
#undef main
#include "IslandAarde.h"
#include "IslandAtlas.h"
#include "IslandCityPlaces.h"
#include "IslandDorp.h"
#include "IslandHamlets.h"
#include "IslandHof.h"
#include "IslandKoepel.h"
#include "IslandLagune.h"
#include "IslandRace.h"
#include "IslandRail.h"
#include "IslandRegenboog.h"
#include "IslandTochtKern.h"
#include "OpenCore.h"
#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>

namespace
{
struct Ask { std::string who; double x,y,z,r; bool shut=false; Block by{}; };
Block Behind(const Game& g,double x,double y,double z,double r)
{
    Block by{}; double near=1e9;
    g.crash.Walls(g.walls).Near(x,y,r,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.firm && b.At(z+.02,1.6) && b.Touches(x,y,r) && b.Away(x,y)<near) { near=b.Away(x,y); by=b; } });
    return by;
}
}
int main(int argc,char** argv)
{
    const auto began=std::chrono::steady_clock::now(); const auto gone=[&] { return std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count(); };
    const int lines=argc>2?std::atoi(argv[2]):12;
    auto g=std::make_unique<Game>();
    for(const Inside* at:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside}) g->Furnish(*at);
    Load(*g,argc>1?argv[1]:"Tests/World.txt"); g->Settle(); g->crash.Walls(g->walls); const auto own=open::Owners(*g);
    size_t mine=0; for(const Block& b:g->walls) mine+=b.firm; std::printf("%zu walls, %zu of them measured, %.1f s\n",g->walls.size(),mine,gone()); assert(mine>1000);

    // ---- The places of their plans.
    std::vector<Ask> asks; const auto add=[&](std::string who,double x,double y,double z,double r=.28) { asks.push_back({std::move(who),x,y,z,r}); };
    for(const auto& p:hamlet::Guests()) add("gevel: somebody of a hamlet",p.x,p.y,p.z);
    for(const auto& p:hamlet::Places()) add("gevel: the middle of a hamlet",p.x,p.y,p.z);
    for(const auto& line:hamlet::Paths()) for(const Waypoint& p:line) add("gevel: a path of a hamlet",p.x,p.y,p.z);
    for(const auto& p:hof::Visitors()) add("gevel: a visitor of a garden",p.x,p.y,p.z);
    for(const auto& p:hof::Gardens()) add("gevel: the heart of a garden",p.mx,p.my,p.z+.05);
    for(const auto& w:hof::Ways()) for(const auto& p:w.stones) add("gevel: the way to a garden",p.x,p.y,p.z);
    for(const auto& h:dorp::Huizen()) if(h.vorm) for(int k=0;k<h.vorm->nPlekken;k++) { const auto& p=h.vorm->plekken[k]; const dorp::V at=dorp::Buiten(h,p.x,p.y,p.z); add(std::string("dorp: ")+h.naam+" "+p.naam,at.x,at.y,at.z); }
    for(const auto& p:dorp::Kijkers()) add("dorp: somebody along the great jump",p.at.x,p.at.y,p.at.z);
    for(const auto& p:dorp::Voetpaden()) add("dorp: trodden ground",p.x,p.y,Surface(p.x,p.y));
    for(double s=0.;s<dorp::OvaalLang();s+=1.) { const dorp::V2 p=dorp::Ovaal(s); add("dorp: the rails of the little train",p.x,p.y,Surface(p.x,p.y),.8); }
    for(size_t i=0;i<Stations().size();i++) {
        const Station& s=Stations()[i];
        for(double u=-Rail::Halfway+3.;u<Rail::Halfway-2.;u+=3.) for(double v:{1.,3.,5.}) { const RailPoint p=RailAt(s.at+u); const double e=s.side*(Rail::Edge+v); add(std::string("spoor: platform of ")+s.name,p.x-std::sin(p.yaw)*e,p.y+std::cos(p.yaw)*e,p.z+Rail::Floor); }
        if(const RailDeck* d=RailDeckAt(int(i))) {
            const auto at=[&](const char* what,double u,double v,double z) { const Waypoint p=d->At(u,v,z); add(std::string("spoor: ")+what+" of "+s.name,p.x,p.y,p.z); };
            at("foot of the stairs",d->foot.x,d->foot.y,d->foot.z); at("foot of the lift",d->lift.x,d->lift.y,d->lift.z); for(const auto& p:d->panels) at("deck",p.u+2.7,p.v+2.4,d->top);
        }
    }
    for(const auto& p:koepel::Boats()) add("gevel: a boat of the white town",p.x,p.y,-.1);
    for(const auto& f:lagune::Jetties()) for(const Waypoint& p:f.line) add("gevel: a jetty of the lagoon",p.x,p.y,p.z);
    for(const auto& f:regenboog::Works().jetties) for(const Waypoint& p:f.line) add("gevel: a jetty of the rainbow village",p.x,p.y,p.z);
    for(const auto& p:wijk::Steden) add(std::string("stad: ")+p.name,p.x,p.y,p.z);
    for(const auto& p:tocht::Kern::Beginnen()) add("tocht: a place to begin",p.at.x,p.at.y,p.at.z-p.hoog);
    for(const auto& f:Aarde::Ends) for(int k=0;k<9;k++) { const double r=k?1.:0.; add("werf: the mouth of the pipe through the earth",f.x+r*std::cos(k*.7854),f.y+r*std::sin(k*.7854),f.z); }
    for(const Spot& s:Atlas::Spots()) add(std::string("map: ")+s.name,s.x,s.y,s.floor>-90.?s.floor:Surface(s.x,s.y));
    for(const Spot3& s:g->spots) add(std::string("to do: ")+s.id,s.x,s.y,s.z);
    for(const Pickup& p:g->pickups) add("something to pick up",p.x,p.y,p.z);
    for(const Chute& c:g->chutes) for(const Waypoint& p:{c.line.front(),c.line.back()}) add(std::string("end of ")+c.id,p.x,p.y,p.z);
    for(int v=1;v<VehicleCount;v++) { const Pose& p=g->base[size_t(v)]; add("parked: ride "+std::to_string(v),p.x,p.y,p.z,.9); if(g->KindOf(Vehicle(v))!=Kind::Boat) for(double d:{2.5,4.5}) add("in front of: ride "+std::to_string(v),p.x+d*std::cos(p.yaw),p.y+d*std::sin(p.yaw),p.z,.9); }
    // ---- What runs on a line.
    const Atlas atlas;
    for(const Street& r:atlas.Roads()) for(size_t i=1;i<r.line.size()+size_t(r.closed);i++) {
        const Waypoint &a=r.line[i-1],&b=r.line[i%r.line.size()]; const double l=std::hypot(b.x-a.x,b.y-a.y); if(l<.1) continue;
        for(double s=0.;s<l;s+=2.) for(double e:{0.,-1.,1.}) { const double t=s/l,off=e*std::max(0.,r.width*.5-1.8); add("a road",a.x+(b.x-a.x)*t-(b.y-a.y)/l*off,a.y+(b.y-a.y)*t+(b.x-a.x)/l*off,a.z+(b.z-a.z)*t,1.1); }
    }
    for(int k=0;k<int(Arena::Sky);k++) for(const auto& p:ArenaLoop(Arena(k)).points) add("a race line",p.x,p.y,p.z,1.1);
    { std::atomic<size_t> next{0}; std::vector<std::thread> crew; for(int k=0;k<3;k++) crew.emplace_back([&] { for(size_t i;(i=next++)<asks.size();) { Ask& a=asks[i];
        const double f=own->Floor(a.x,a.y,a.z+.6); if(std::abs(f-a.z)>1.4 && a.z>.2) continue;         // it is no place to stand: a chimney, a lamp
        const double z=std::max(-.1,f); if(open::Free(*own,a.x,a.y,z,a.r) && !open::Free(*g,a.x,a.y,z,a.r)) { a.shut=true; a.z=z; a.by=Behind(*g,a.x,a.y,z,a.r); } } }); for(auto& c:crew) c.join(); }
    std::map<std::string,std::array<int,2>> per; std::map<std::string,int> said; int places=0;
    for(const Ask& a:asks) { const std::string who=a.who.substr(0,a.who.find(' ',a.who.find(':')==std::string::npos?0:a.who.find(':')+2)); auto& p=per[who]; p[0]++; if(!a.shut) continue; p[1]++; places++;
        if(said[who]++<lines) std::printf("  SHUT %-42s at %.1f %.1f %.1f by a wall at %.1f %.1f half %.1f %.1f from %.1f to %.1f\n",a.who.c_str(),a.x,a.y,a.z,a.by.x,a.by.y,a.by.halfX,a.by.halfY,std::max(-99.,a.by.low),a.by.top); }
    std::printf("%zu places of their plans, %d shut:",asks.size(),places); for(const auto& [who,p]:per) if(p[1]) std::printf(" %s %d of %d;",who.c_str(),p[1],p[0]); std::printf(" %.1f s\n",gone());

    // ---- The trains: nothing of mine as far out as a carriage and a hand, from above the sleepers to its roof.
    int rails=0; for(double s=0.;s<RailLength();s+=1.) { const RailPoint p=RailAt(s); Block by{}; bool hit=false; g->crash.Walls(g->walls).Near(p.x,p.y,Rail::Body+.1,[&](int i) { const Block& b=g->walls[size_t(i)]; if(b.firm && b.top>p.z+.5 && b.low<p.z+3.9 && b.Touches(p.x,p.y,Rail::Body+.1)) { hit=true; by=b; } });
        if(hit && rails++<lines) std::printf("  ON THE RAILS at %.1f %.1f %.1f: a wall at %.1f %.1f half %.1f %.1f from %.1f to %.1f\n",p.x,p.y,p.z,by.x,by.y,by.halfX,by.halfY,std::max(-99.,by.low),by.top); }

    // ---- Stairs: at every step of them there is a place to go by, if there was one.
    int flights=0;
    for(const Stair& s:own->stairs) {
        const double l=std::hypot(s.x1-s.x0,s.y1-s.y0); if(l<.3) continue; const double dx=(s.x1-s.x0)/l,dy=(s.y1-s.y0)/l; bool blocked=false; double bx=0.,by=0.,bz=0.;
        for(double t=.2;t<l && !blocked;t+=.35) { bool was=false,is=false; const double z=s.z0+(s.z1-s.z0)*t/l; for(double e=-s.half+.3;e<=s.half-.29 && !is;e+=.2) { const double x=s.x0+dx*t-dy*e,y=s.y0+dy*t+dx*e,f=own->Floor(x,y,z+.4); if(std::abs(f-z)>.5) continue; if(open::Free(*own,x,y,f)) { was=true; is|=open::Free(*g,x,y,f); bx=x; by=y; bz=f; } } blocked=was && !is; }
        if(blocked && flights++<lines) { const Block b=Behind(*g,bx,by,bz,.28); std::printf("  A STAIR is shut at %.1f %.1f %.1f by a wall at %.1f %.1f half %.1f %.1f from %.1f to %.1f\n",bx,by,bz,b.x,b.y,b.halfX,b.halfY,std::max(-99.,b.low),b.top); }
    }
    // ---- Floors somebody laid: something may stand on one, but not all over it.
    struct Bad { double area,all; Block deck,by; }; std::vector<Bad> bad; double laid=0.,over=0.;
    for(const Block& d:own->walls) {
        if(!d.deck || d.top<-.5 || std::min(d.halfX,d.halfY)<.3) continue;
        const int nx=std::clamp(int(std::ceil(d.halfX/.35)),1,120),ny=std::clamp(int(std::ceil(d.halfY/.35)),1,120); const double cell=4.*d.halfX*d.halfY/(nx*ny); int was=0,is=0; double bx=0.,by=0.;
        for(int i=0;i<nx;i++) for(int j=0;j<ny;j++) { double x,y; d.Out(d.halfX*((2.*i+1.)/nx-1.),d.halfY*((2.*j+1.)/ny-1.),x,y); if(std::abs(own->Floor(x,y,d.top+.05)-d.top)>.02 || !open::Free(*own,x,y,d.top)) continue; ++was; if(open::Free(*g,x,y,d.top)) ++is; else { bx=x; by=y; } }
        laid+=was*cell; over+=(was-is)*cell; if((was-is)*cell>2.5 && is*5<was*3) bad.push_back({(was-is)*cell,was*cell,d,Behind(*g,bx,by,d.top,.28)});
    }
    std::sort(bad.begin(),bad.end(),[](const Bad& a,const Bad& b) { return a.area>b.area; });
    for(size_t i=0;i<std::min(bad.size(),size_t(lines*2));i++) { const Bad& b=bad[i]; std::printf("  A FLOOR is shut, %.1f of %.1f m2 at %.1f %.1f %.1f by a wall at %.1f %.1f half %.1f %.1f from %.1f to %.1f\n",b.area,b.all,b.deck.x,b.deck.y,b.deck.top,b.by.x,b.by.y,b.by.halfX,b.by.halfY,std::max(-99.,b.by.low),b.by.top); }
    std::printf("%.0f m2 of floors somebody laid, %.0f m2 of that has something of mine on it; %zu floors shut, %d of %zu stairs, %d m of rails; %.1f s\n",laid,over,bad.size(),flights,own->stairs.size(),rails,gone());
    const bool good=places==0 && bad.empty() && flights==0 && rails==0;
    std::printf("OPEN %s\n",good?"PASS":"FAIL"); return good?0:1;
}
