// Walks through a place with the game's own rules: which nooks, stairs, slides, lifts and pools can he reach?
// Local coordinates in the report. Exit code 1 when something important cannot be reached.
#include "IslandInside.h"
#include LAYOUT
#include "WijkMuren.h"
#include "HuisMuren.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <tuple>
using namespace island;
static const Inside& P=PLACE;
struct Cell { int x,y,z; bool operator<(const Cell& o) const { return std::tie(x,y,z)<std::tie(o.x,o.y,o.z); } };
int main()
{
    Game g;
    const size_t before=g.walls.size();
    g.Furnish(P);
    const size_t own=g.walls.size()-before;
    // The walls the game itself measures from all that is drawn (IslandSolid.cpp) stand there too: without them the robot walks through a door that is shut for him.
    if(!std::getenv("WIJK_BARE")) { auto firm=wijkmuren::Read(P.x-260.,P.y-260.,P.x+260.,P.y+260.); huismuren::Gone(firm,P); for(const Block& b:firm) g.walls.push_back(b); }
    std::printf("%zu measured walls round it\n",g.walls.size()-before-own);
    std::printf("%s: %d slabs (%zu after the pools are cut), %d stairs, %d pools, %d slides and lifts, %d pieces, %d doors, %d lamps, %d nooks\n",
        P.id,P.slabCount,own,P.stairCount,P.basinCount,P.glideCount,P.pieceCount,P.doorCount,P.lampCount,P.nookCount);
    const double S=.4;
    const auto nook=[&](const char* id) -> const Nook* { for(int i=0;i<P.nookCount;i++) if(!std::strcmp(P.nooks[i].id,id)) return &P.nooks[i]; return nullptr; };
    const Nook* start=nook(START);
    if(!start) { std::printf("FAIL: no nook called %s to start from\n",START); return 1; }
    std::map<Cell,Pose> seen;
    std::deque<Cell> todo;
    const auto key=[&](const Pose& p) { return Cell{int(std::lround((p.x-P.x)/S)),int(std::lround((p.y-P.y)/S)),int(std::lround((p.z-P.z)/.5))}; };      // less than a step: else the ground below the foot of a stair hides the stair
#ifndef REACH
#define REACH 1.e9
#endif
    // On bare ground, with nothing within three metres, he takes three steps at once: the launch centre covers half a cape.
    constexpr int Wide=240; std::vector<char> bare(size_t(Wide*Wide),1);
    const auto taken=[&](double x0,double x1,double y0,double y1) {
        for(int i=std::max(0,int(std::floor((x0-P.x-3.)/2.))+Wide/2);i<=std::min(Wide-1,int(std::floor((x1-P.x+3.)/2.))+Wide/2);i++)
            for(int j=std::max(0,int(std::floor((y0-P.y-3.)/2.))+Wide/2);j<=std::min(Wide-1,int(std::floor((y1-P.y+3.)/2.))+Wide/2);j++) bare[size_t(j*Wide+i)]=0;
    };
    for(const Block& w:g.walls) { const double r=std::hypot(w.halfX,w.halfY); if(std::hypot(w.x-P.x,w.y-P.y)<r+260.) { if(w.turn.s==0.) taken(w.x-w.halfX,w.x+w.halfX,w.y-w.halfY,w.y+w.halfY); else taken(w.x-r,w.x+r,w.y-r,w.y+r); } }
    for(const Stair& s:g.stairs) taken(std::min(s.x0,s.x1)-s.half,std::max(s.x0,s.x1)+s.half,std::min(s.y0,s.y1)-s.half,std::max(s.y0,s.y1)+s.half);
    for(const Basin& k:g.basins) taken(k.x-k.halfX,k.x+k.halfX,k.y-k.halfY,k.y+k.halfY);
    for(const Chute& c:g.chutes) for(const Waypoint& w:c.line) taken(w.x-1.,w.x+1.,w.y-1.,w.y+1.);
    for(int i=0;i<P.nookCount;i++) { const Nook& n=P.nooks[i]; taken(P.x+n.x-n.reach,P.x+n.x+n.reach,P.y+n.y-n.reach,P.y+n.y+n.reach); }
    const auto open=[&](const Pose& p) {
        const int i=int(std::floor((p.x-P.x)/2.))+Wide/2,j=int(std::floor((p.y-P.y)/2.))+Wide/2;
        return i>=0 && j>=0 && i<Wide && j<Wide && bare[size_t(j*Wide+i)] && std::abs(p.z-Terrain(p.x,p.y))<.05;
    };
    // A place that stands open on the mainland: no further than this from its middle.
    const auto add=[&](Pose p) {
        if(std::hypot(p.x-P.x,p.y-P.y)>REACH) return;
        if(open(p)) { Pose q=p; q.x=P.x+3.*S*std::round((p.x-P.x)/(3.*S)); q.y=P.y+3.*S*std::round((p.y-P.y)/(3.*S)); q.z=Terrain(q.x,q.y); if(open(q)) p=q; }
        const Cell c=key(p);
        if(!seen.count(c)) { seen[c]=p; todo.push_back(c); }
    };
    double Rim=230.; for(int i=0;i<P.stairCount;i++) { const Stair& t=P.stairs[i]; for(double v:{t.x0,t.y0,t.x1,t.y1}) Rim=std::max(Rim,std::abs(v)+9.); } for(int i=0;i<P.nookCount;i++) Rim=std::max(Rim,std::max(std::abs(P.nooks[i].x),std::abs(P.nooks[i].y))+9.);
    Pose first; first.x=P.x+start->x; first.y=P.y+start->y; first.z=g.Floor(first.x,first.y,P.z+start->z+.5);
    std::printf("start at %s: floor %.2f (asked %.2f)\n",START,first.z-P.z,start->z);
    add(first);
    std::map<std::pair<int,int>,double> edges;
    struct Low { double x,y,z,room; }; std::vector<Low> low;
    std::vector<int> rode(P.glideCount,0);
    // A slide or a lift takes him as soon as he comes near enough, also halfway a step of this search.
    const auto takes=[&](const Pose& p) {
        for(size_t i=0;i<g.chutes.size();i++) {
            const Chute& c=g.chutes[i];
            for(int end=0;end<(c.lift?2:1);end++) {
                const Waypoint &a=end?c.line.back():c.line.front(),&b=end?c.line.front():c.line.back();
                if(std::hypot(p.x-a.x,p.y-a.y)<1.1 && std::abs(p.z-a.z)<1.3 && !(rode[i]&(1<<end))) {
                    rode[i]|=1<<end;
                    Pose q=p; q.x=b.x; q.y=b.y; q.z=b.z;
                    if(c.lift) { q.z=g.Floor(b.x,b.y,b.z+.4); if(std::abs(q.z-b.z)>.3) std::printf("WARN lift %s: no floor at its end (%.1f %.1f %.1f)\n",c.id,b.x-P.x,b.y-P.y,b.z-P.z); add(q); }
                    else {
                        // He leaves the slide with some speed and falls into the water or onto a floor.
                        const Waypoint& w=c.line[c.line.size()-2];
                        const double run=std::max(.01,std::hypot(b.x-w.x,b.y-w.y));
                        for(double d=0.;d<9.;d+=.2) {
                            q.x=b.x+(b.x-w.x)/run*d; q.y=b.y+(b.y-w.y)/run*d; q.z=b.z-.5*16.*(d/(c.speed*.75))*(d/(c.speed*.75));
                            const Basin* pool=nullptr; for(const Basin& k:g.basins) if(std::abs(q.x-k.x)<k.halfX && std::abs(q.y-k.y)<k.halfY && q.z<k.level-.2 && q.z>k.level-k.depth) pool=&k;
                            const double f=g.Floor(q.x,q.y,q.z+.3);
                            if(pool) { std::printf("  slide %s ends in water %.1f m further\n",c.id,d); q.z=pool->level-.3; add(q); break; }
                            if(q.z<=f) { std::printf("  slide %s ends on a floor at %.1f, %.1f m further\n",c.id,f-P.z,d); q.z=f; add(q); break; }
                        }
                    }
                }
            }
        }
    };
    while(!todo.empty() && seen.size()<3000000) {
        const Pose p=seen[todo.front()]; todo.pop_front();
        if(std::abs(p.x-P.x)>Rim || std::abs(p.y-P.y)>Rim) continue;
        if(const Basin* b=g.Pool(p.x,p.y,p.z)) if(b->depth>.95) {
            // Swimming: he gets anywhere in the pool (and in the next one with the same water) and out over its edges.
            for(int k=0;k<8;k++) {
                Pose q=p; const double a=k*.785398; q.x+=S*std::cos(a); q.y+=S*std::sin(a);
                if(const Basin* o=g.Pool(q.x,q.y,b->level-.3); o==b || (o && std::abs(o->level-b->level)<.1 && o->depth>.95)) { q.z=b->level-.3; if(!g.Hits(p,q.x,q.y,q.z,.3)) add(q); continue; }
                for(double d:{.6,1.1,1.9,2.8}) {
                    Pose o=p; o.x+=d*std::cos(a); o.y+=d*std::sin(a); o.z=g.Floor(o.x,o.y,b->level+1.4);
                    if(o.z<b->level-.45 || o.z>b->level+1.9 || g.Obstructed(o.x,o.y,o.z+.05,.3)) continue;
                    add(o); break;
                }
            }
            continue;
        }
        takes(p);
        // The climbing wall on the ship takes him over its edge onto the roof (IslandDek.cpp; Tests/Dek.cpp climbs it).
        for(int i=0;i<P.nookCount;i++) if(!std::strcmp(P.nooks[i].id,"klimmuur") && std::hypot(p.x-P.x-P.nooks[i].x,p.y-P.y-P.nooks[i].y)<.8 && std::abs(p.z-P.z-P.nooks[i].z)<.5) { Pose q=p; q.y=P.y+124.9; q.z=Dek::RoofZ; if(std::abs(g.Floor(q.x,q.y,q.z+.3)-q.z)<.05 && !g.Obstructed(q.x,q.y,q.z+.05,.3)) add(q); }
        const double Step=open(p)?3.*S:S;
        for(int k=0;k<8;k++) {
            const double a=k*.785398;
            Pose q=p; bool shut=false;
            const double len=k%2?Step*1.41421356:Step;
            for(double d=.1;d<=len+1e-6 && !shut;d+=.1) {
                Pose n=q; n.x=p.x+d*std::cos(a); n.y=p.y+d*std::sin(a);
                const double f=g.Floor(n.x,n.y,q.z);
                if(f>q.z+.55) { shut=true; break; }
                if(q.z-f>.38) {
                    if(g.Hits(q,n.x,n.y,q.z,.28)) { shut=true; break; }
                    const Basin* pool=g.Pool(n.x,n.y,f+.1);
                    if(q.z-f>3. && !pool) { edges[{int(std::floor((n.x-P.x)/6.)),int(std::floor((n.y-P.y)/6.))}]=std::max(edges[{int(std::floor((n.x-P.x)/6.)),int(std::floor((n.y-P.y)/6.))}],q.z-f); shut=true; break; }
                    n.z=pool && pool->depth>.95?pool->level-.3:f; q=n; add(n); shut=true; break;
                }
                n.z=f;
                if(g.Hits(q,n.x,n.y,n.z,.28)) { shut=true; break; }
                q=n;
                takes(q);
            }
            if(!shut) add(q);
        }
        // Headroom for him and the camera.
        double ceiling=1e9;
        for(size_t i=before;i<g.walls.size();i++) { const Block& b=g.walls[i]; if(b.low>p.z+1.2 && b.low-p.z<ceiling && b.Touches(p.x,p.y)) ceiling=b.low-p.z; }
        if(ceiling<2.6 && low.size()<4000) low.push_back({p.x-P.x,p.y-P.y,p.z-P.z,ceiling});
    }
    std::printf("%zu spots reached on foot\n",seen.size());
    int bad=0;
    const auto reached=[&](double x,double y,double z,double r) {
        for(const auto& [c,p]:seen) if(std::hypot(p.x-P.x-x,p.y-P.y-y)<r && std::abs(p.z-P.z-z)<1.6) return true;
        return false;
    };
    for(int i=0;i<P.nookCount;i++) { const Nook& n=P.nooks[i]; if(!reached(n.x,n.y,n.z,std::max(.5,n.reach))) { std::printf("FAIL nook %s (%.1f %.1f %.1f) cannot be reached\n",n.id,n.x,n.y,n.z); bad++; } }
    for(int i=0;i<P.stairCount;i++) { const Stair& s=P.stairs[i];
        const double slope=std::atan2(s.z1-s.z0,std::hypot(s.x1-s.x0,s.y1-s.y0))*57.3;
        const bool a=reached(s.x0,s.y0,s.z0,.8),b=reached(s.x1,s.y1,s.z1,.8);
        if(!a || !b) { std::printf("FAIL stair %d (%.1f %.1f %.1f -> %.1f %.1f %.1f): bottom %s, top %s\n",i,s.x0,s.y0,s.z0,s.x1,s.y1,s.z1,a?"ok":"not reached",b?"ok":"not reached"); bad++; }
        if(slope>36.) std::printf("WARN stair %d is steep: %.0f degrees\n",i,slope); }
    for(int i=0;i<P.glideCount;i++) { if(!rode[i]) { std::printf("FAIL %s %s: he never gets to its start\n",P.glides[i].lift?"lift":"slide",P.glides[i].id); bad++; }
        if(!P.glides[i].lift) for(int k=1;k<P.glides[i].count;k++) if(P.glides[i].line[k].z>P.glides[i].line[k-1].z+.02) { std::printf("WARN slide %s goes up at point %d\n",P.glides[i].id,k); break; } }
    for(int i=0;i<P.basinCount;i++) { const Basin& b=P.basins[i]; bool in=false;
        for(const auto& [c,p]:seen) if(std::abs(p.x-P.x-b.x)<b.halfX && std::abs(p.y-P.y-b.y)<b.halfY && p.z-P.z<b.level && p.z-P.z>b.level-b.depth-.6) { in=true; break; }
        if(!in) { std::printf("FAIL pool %d (%.1f %.1f, level %.1f): he never gets in\n",i,b.x,b.y,b.level); bad++; } }
    if(!edges.empty()) {
        std::printf("WARN %zu places (squares of 6 m) without a railing where he falls more than 3 m:",edges.size());
        int n=0; for(const auto& [c,h]:edges) if(n++<24) std::printf(" (%d,%d: %.0f m)",c.first*6+3,c.second*6+3,h);
        std::printf("\n");
    }
    if(!low.empty()) { std::printf("WARN %zu spots with less than 2.6 m of headroom, for example:",low.size()); for(size_t i=0;i<low.size();i+=std::max<size_t>(1,low.size()/10)) std::printf(" (%.1f %.1f %.1f: %.1f)",low[i].x,low[i].y,low[i].z,low[i].room); std::printf("\n"); }
    std::puts(bad?"NOT YET":"INSIDE OK");
    return bad?1:0;
}
