// Can he still go everywhere? What looks solid gets a wall by itself (IslandSolid.cpp), measured from the drawn models, and on 23 December that had shut halls,
// doors and stairs. So here everybody's own places are asked, with those walls and without them: where somebody stands or waits, platforms and stairs, every
// floor that somebody laid, the roads, the rails and the race lines. The world is Tests/World.txt, as the game wrote it down.
//   Open [world] [lines]
#undef NDEBUG
#define main ChildMain
#include "Child.cpp"
#undef main
#include "IslandAtlas.h"
#include "IslandOpen.h"
#include "IslandRace.h"
#include "IslandRail.h"
#include "OpenCore.h"
#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>

namespace
{
// The nearest of the measured walls that stands in somebody's way there: higher than `step` above the floor. On a path something small does not count, he walks round it.
bool Mine(const Game& g,double x,double y,double z,double r,double step=.08,bool way=false,Block* by=nullptr)
{
    bool hit=false; double near=1e9;
    g.crash.Walls(g.walls).Near(x,y,r,[&](int i) { const Block& b=g.walls[size_t(i)]; if(!b.firm || b.top<=z+step || b.low>=z+1.6 || (way && std::max(b.halfX,b.halfY)<open::Small) || !b.Touches(x,y,r)) return; hit=true; if(by && b.Away(x,y)<near) { near=b.Away(x,y); *by=b; } });
    return hit;
}
}
int main(int argc,char** argv)
{
    const auto began=std::chrono::steady_clock::now(); const auto gone=[&] { return std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count(); };
    const int lines=argc>2?std::atoi(argv[2]):12;
    auto g=std::make_unique<Game>();
    for(const Inside* at:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside,&HangarInside,&SpookInside,&BroerInside}) g->Furnish(*at);
    Load(*g,argc>1?argv[1]:"Tests/World.txt"); g->Settle(); g->crash.Walls(g->walls); const auto own=open::Owners(*g);
    size_t mine=0; for(const Block& b:g->walls) mine+=b.firm; std::printf("%zu walls, %zu of them measured, %.1f s\n",g->walls.size(),mine,gone()); assert(mine>1000);

    // ---- The places of their plans.
    struct Ask : open::Place { bool shut=false; Block by{}; }; std::vector<Ask> asks; for(auto& p:open::Places(*g)) { Ask a; static_cast<open::Place&>(a)=std::move(p); asks.push_back(std::move(a)); }
    const auto add=[&](std::string who,double x,double y,double z,double r=.28) { Ask a; a.who=std::move(who); a.x=x; a.y=y; a.z=z; a.r=r; asks.push_back(std::move(a)); };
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
        const double z=std::max(-.1,f); if(open::Free(*own,a.x,a.y,z+.06,a.r) && Mine(*g,a.x,a.y,z,a.r,.08,a.way,&a.by)) { a.shut=true; a.z=z; } } }); for(auto& c:crew) c.join(); }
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
        for(double t=.2;t<l && !blocked;t+=.35) { bool was=false,is=false; const double z=s.z0+(s.z1-s.z0)*t/l; for(double e=-s.half+.3;e<=s.half-.29 && !is;e+=.2) { const double x=s.x0+dx*t-dy*e,y=s.y0+dy*t+dx*e,f=own->Floor(x,y,z+.4); if(std::abs(f-z)>.5) continue; if(open::Free(*own,x,y,f)) { was=true; is|=!Mine(*g,x,y,f,.28,.36); bx=x; by=y; bz=f; } } blocked=was && !is; }
        if(blocked && flights++<lines) { Block b{}; Mine(*g,bx,by,bz,.28,.36,false,&b); std::printf("  A STAIR is shut at %.1f %.1f %.1f by a wall at %.1f %.1f half %.1f %.1f from %.1f to %.1f\n",bx,by,bz,b.x,b.y,b.halfX,b.halfY,std::max(-99.,b.low),b.top); }
    }
    // ---- Floors somebody laid: something may stand on one, but not all over it.
    struct Bad { double area,all; Block deck,by; }; std::vector<Bad> bad; double laid=0.,over=0.;
    for(const Block& d:own->walls) {
        if(!d.deck || d.top<-.5 || std::min(d.halfX,d.halfY)<.3) continue;
        const int nx=std::clamp(int(std::ceil(d.halfX/.35)),1,120),ny=std::clamp(int(std::ceil(d.halfY/.35)),1,120); const double cell=4.*d.halfX*d.halfY/(nx*ny); int was=0,is=0; double bx=0.,by=0.;
        for(int i=0;i<nx;i++) for(int j=0;j<ny;j++) { double x,y; d.Out(d.halfX*((2.*i+1.)/nx-1.),d.halfY*((2.*j+1.)/ny-1.),x,y); if(std::abs(own->Floor(x,y,d.top+.05)-d.top)>.02 || !open::Free(*own,x,y,d.top)) continue; ++was; if(!Mine(*g,x,y,d.top,.28,.36)) ++is; else { bx=x; by=y; } }
        laid+=was*cell; over+=(was-is)*cell; if((was-is)*cell>2.5 && is*5<was*2) { Block b{}; Mine(*g,bx,by,d.top,.28,.36,false,&b); bad.push_back({(was-is)*cell,was*cell,d,b}); }
    }
    std::sort(bad.begin(),bad.end(),[](const Bad& a,const Bad& b) { return a.area>b.area; });
    for(size_t i=0;i<std::min(bad.size(),size_t(lines*2));i++) { const Bad& b=bad[i]; std::printf("  A FLOOR is shut, %.1f of %.1f m2 at %.1f %.1f %.1f by a wall at %.1f %.1f half %.1f %.1f from %.1f to %.1f\n",b.area,b.all,b.deck.x,b.deck.y,b.deck.top,b.by.x,b.by.y,b.by.halfX,b.by.halfY,std::max(-99.,b.by.low),b.by.top); }
    std::printf("%.0f m2 of floors somebody laid, %.0f m2 of that has something of mine on it; %zu floors shut, %d of %zu stairs, %d m of rails; %.1f s\n",laid,over,bad.size(),flights,own->stairs.size(),rails,gone());
    const bool good=places==0 && bad.empty() && flights==0 && rails==0;
    std::printf("OPEN %s\n",good?"PASS":"FAIL"); return good?0:1;
}
