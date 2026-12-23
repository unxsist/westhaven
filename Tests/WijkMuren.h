#pragma once
// The walls the game measures at the very end (Block::firm, IslandSolid.cpp), as they stand in Tests/World.txt, within a square. A robot that walks without them goes through
// doors that are shut in the game. WIJK_BARE=1 leaves them out.
#include "IslandSim.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
namespace wijkmuren
{
inline std::vector<island::Block> Read(double x0,double y0,double x1,double y1,bool all=false)
{
    std::vector<island::Block> w; FILE* f=std::fopen("Tests/World.txt","rb"); if(!f) { std::puts("no Tests/World.txt: without the measured walls"); return w; }
    static char line[4096];
    while(std::fgets(line,sizeof line,f)) if(line[0]=='W') {
        island::Block b{}; int deck=0,firm=0; double turn=0.; const int n=std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm);
        if(n<7 || (!firm && !all)) continue;
        const double r=std::hypot(b.halfX,b.halfY); if(b.x+r<x0 || b.x-r>x1 || b.y+r<y0 || b.y-r>y1) continue;
        b.turn=turn; b.deck=deck!=0; b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; w.push_back(b); }
    std::fclose(f); return w;
}
// Puts them in this game. How many.
inline int Lay(island::Game& g,double x0,double y0,double x1,double y1)
{
    if(std::getenv("WIJK_BARE")) return 0;
    const auto w=Read(x0,y0,x1,y1); g.walls.insert(g.walls.end(),w.begin(),w.end()); std::printf("%zu measured walls of the game stand here too\n",w.size()); return int(w.size());
}
}
