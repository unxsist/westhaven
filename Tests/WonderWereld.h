#pragma once
// The world as it stands in the game (Tests/World.txt: houses, the walls the game measures at the end, stairs, everything that can break), for the tests of the secrets, of what
// the island remembers and of "tot morgen". Read once; a whole world for finding places, and only what is near for playing. WONDER_KAAL=1 leaves it out.
#include "IslandSim.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
namespace wonderwereld
{
struct Post { int kind=0,wall=-1; double x=0.,y=0.,z=0.,high=0.,wide=0.,hx=0.,hy=0.,core=-1.,cx=0.,cy=0.; };
struct World { std::vector<island::Block> walls; std::vector<island::Stair> stairs; std::vector<Post> posts; };
inline const World& All()
{
    static const World whole=[] {
        World w; if(std::getenv("WONDER_KAAL")) return w; FILE* f=std::fopen("Tests/World.txt","rb"); if(!f) { std::puts("no Tests/World.txt: only what the simulation knows by itself"); return w; }
        static char line[1<<16]; while(std::fgets(line,sizeof line,f)) {
            if(line[0]=='W') { island::Block b{}; int deck=0,firm=0; double turn=0.; if(std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm)<7) continue; b.turn=turn; b.deck=deck!=0; b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; w.walls.push_back(b); }
            else if(line[0]=='S') { island::Stair t{}; if(std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %lf",&t.x0,&t.y0,&t.z0,&t.x1,&t.y1,&t.z1,&t.half)==7) w.stairs.push_back(t); }
            else if(line[0]=='F') { Post p; if(std::sscanf(line+1,"%d %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf",&p.kind,&p.x,&p.y,&p.z,&p.high,&p.wide,&p.hx,&p.hy,&p.wall,&p.core,&p.cx,&p.cy)>=9) w.posts.push_back(p); } }
        std::fclose(f); std::printf("the world of the game: %zu walls, %zu stairs, %zu things that can break\n",w.walls.size(),w.stairs.size(),w.posts.size()); return w; }();
    return whole;
}
// Puts it in this game; within so many metres of a place, or all of it.
inline void Lay(island::Game& g,double x=0.,double y=0.,double reach=1.e9)
{
    const World& w=All(); if(w.walls.empty()) return; std::vector<int> now(w.walls.size(),-1);
    for(size_t k=0;k<w.walls.size();k++) { const auto& b=w.walls[k]; const double r=reach+std::hypot(b.halfX,b.halfY); if(std::abs(b.x-x)>r || std::abs(b.y-y)>r) continue; now[k]=int(g.walls.size()); g.walls.push_back(b); }
    g.stairs.insert(g.stairs.end(),w.stairs.begin(),w.stairs.end());
    for(const Post& p:w.posts) { if(std::abs(p.x-x)>reach+4. || std::abs(p.y-y)>reach+4.) continue; const int wall=p.wall>=0 && size_t(p.wall)<now.size()?now[size_t(p.wall)]:-1; const int id=g.crash.AddFrail(island::Brittle(p.kind),p.x,p.y,p.z,p.high,p.wide,p.hx,p.hy,wall); if(p.core>=0.) g.crash.Core(id,p.core,p.cx,p.cy); }
}
}
