#pragma once
// The walls the game measures at the very end (Block::firm, IslandSolid.cpp), as they stand in Tests/World.txt, within a square. A robot that walks without them goes through
// doors that are shut in the game. WIJK_BARE=1 leaves them out.
#include "IslandSim.h"
#include "IslandSolid.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
namespace wijkmuren
{
namespace raw { using island::Cut; struct Owned { const char* mesh; int count; };
#undef CUT_NAMES
inline const Cut CutRows[]={
#include "IslandCuts.inl"
};
#define CUT_NAMES
inline const Owned Names[]={
#include "IslandCuts.inl"
};
#undef CUT_NAMES
}
// A model of mine as the builder puts it down (Stad() turns it by its heading less 90 degrees). Tests/World.txt is as old as the last dump: what the table gave then and gives no more (OwnPlan, OwnTown) goes out here.
struct Stand { std::string mesh; double x,y,heading; };
inline void Gone(std::vector<island::Block>& w,const std::vector<Stand>& put)
{
    size_t many=0;
    for(const Stand& s:put) {
        const auto* now=island::CutsOf(s.mesh); size_t first=0,count=0; for(const auto& n:raw::Names) { if(s.mesh==n.mesh) { count=size_t(n.count); break; } first+=size_t(n.count); }
        const double a=(s.heading-90.)*.017453292519943295,c=std::cos(a),e=std::sin(a);
        for(size_t k=first;k<first+count;k++) { const island::Cut& q=raw::CutRows[k];
            if(now && std::any_of(now->begin(),now->end(),[&](const island::Cut& o) { return o.x==q.x && o.y==q.y && o.halfX==q.halfX && o.halfY==q.halfY && o.low==q.low; })) continue;
            const double x=s.x+q.x*c-q.y*e,y=s.y+q.x*e+q.y*c;
            many+=std::erase_if(w,[&](const island::Block& b) { return b.firm && std::abs(b.x-x)<.05 && std::abs(b.y-y)<.05 && ((std::abs(b.halfX-q.halfX)<.03 && std::abs(b.halfY-q.halfY)<.03) || (std::abs(b.halfX-q.halfY)<.03 && std::abs(b.halfY-q.halfX)<.03)); }); }
    }
    std::printf("%zu walls of the last dump are not laid any more\n",many);
}
inline std::vector<island::Block> Read(double x0,double y0,double x1,double y1,bool all=false,const char* file="Tests/World.txt")
{
    std::vector<island::Block> w; FILE* f=std::fopen(file,"rb"); if(!f) { std::printf("no %s: without the measured walls\n",file); return w; }
    static char line[4096];
    while(std::fgets(line,sizeof line,f)) if(line[0]=='W') {
        island::Block b{}; int deck=0,firm=0; double turn=0.; const int n=std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm);
        if(n<7 || (!firm && !all)) continue;
        const double r=std::hypot(b.halfX,b.halfY); if(b.x+r<x0 || b.x-r>x1 || b.y+r<y0 || b.y-r>y1) continue;
        b.turn=turn; b.deck=deck!=0; b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; w.push_back(b); }
    std::fclose(f); return w;
}
// Puts them in this game. How many.
inline int Lay(island::Game& g,double x0,double y0,double x1,double y1,const std::vector<Stand>& put={},const std::vector<island::Waypoint>& free={})
{
    if(std::getenv("WIJK_BARE")) return 0;
    auto w=Read(x0,y0,x1,y1); if(!put.empty()) Gone(w,put);
    for(const island::Waypoint& p:free) std::erase_if(w,[&](const island::Block& b) { return p.z<b.top-.12 && p.z+1.6>b.low && b.Touches(p.x,p.y,.34); });       // as Firm::Stands does
    g.walls.insert(g.walls.end(),w.begin(),w.end()); std::printf("%zu measured walls of the game stand here too\n",w.size()); return int(w.size());
}
}
