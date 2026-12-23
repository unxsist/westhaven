#pragma once
// What the game hands to the painter of the map, but from a file: the dump that `-IslandDump` writes (IslandDump.cpp). So the map
// can be painted and looked at without the game. Without a dump there are the land, the roads, the rails and Tests/World.txt.
#include "IslandAtlas.h"
#include "IslandChart.h"
#include "IslandTraffic.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <atomic>

namespace chartworld
{
using namespace island;
inline void Crowd(int n,const std::function<void(int)>& job)
{
    std::atomic<int> next{0}; std::vector<std::thread> hands;
    for(int k=0;k<4;k++) hands.emplace_back([&] { for(int i;(i=next++)<n;) job(i); });
    for(auto& h:hands) h.join();
}
// The ground as the builder marked it: bit 4 is where cars drive (Mark in IslandKit.inl).
inline std::vector<uint8_t> Cover(const std::string& folder)
{
    std::vector<uint8_t> c(4500*3700); FILE* f=std::fopen((folder+"/Cover.bin").c_str(),"rb"); if(!f) return {};
    const size_t n=std::fread(c.data(),1,c.size(),f); std::fclose(f); if(n!=c.size()) c.clear();
    return c;
}
inline bool Paved(const std::vector<uint8_t>& c,double x,double y,int bits=4)
{
    const int i=int(x/2.+2250),j=int(y/2.+1850); return i>=0 && j>=0 && i<4500 && j<3700 && (c[size_t(j)*4500+i]&bits);
}
inline void Roads(chart::Plan& plan,const RoadNetwork& net,const Atlas& atlas,const std::vector<uint8_t>& cover={})
{
    std::vector<chart::Course> roads,ways; std::vector<chart::Corner> corners;
    for(const auto& l:net.Lines()) roads.push_back({l.line,l.half,l.outer,l.rank,false,chart::Sort::Road});
    for(const auto& m:net.Meetings()) corners.push_back({m.x,m.y,m.lamps,m.island});
    const auto& track=TrackLine();
    for(const Street& s:atlas.Roads()) {
        const bool race=s.closed && s.width==TrackWidth && std::hypot(s.line[0].x-track[0].x,s.line[0].y-track[0].y)<1.;
        ways.push_back({s.line,s.width*.5,0.,0,s.closed,race?chart::Sort::Track:s.width<6.?chart::Sort::Path:chart::Sort::Road});
    }
    if(cover.empty()) plan.AddRoads(roads,corners,ways,{},net.Turns()); else plan.AddRoads(roads,corners,ways,[&](double x,double y) { return Paved(cover,x,y); },net.Turns());
}
inline bool Dump(chart::Plan& plan,const std::string& folder)
{
    FILE* f=std::fopen((folder+"/World.txt").c_str(),"rb"); if(!f) return false;
    struct Model { std::string mesh,skin; bool seen; double lo[3],hi[3]; };
    std::map<unsigned,Model> models; static char line[4096];
    while(std::fgets(line,sizeof line,f)) {
        unsigned id; char mesh[512],skin[512]; int seen,shadow,index; double a[13];
        if(line[0]=='m' && std::sscanf(line,"m %u %511s %511s %d %d %lf %lf %lf %lf %lf %lf",&id,mesh,skin,&seen,&shadow,a,a+1,a+2,a+3,a+4,a+5)==11)
            models[id]={mesh,skin,seen!=0,{a[0],a[1],a[2]},{a[3],a[4],a[5]}};
        else if((line[0]=='i' || line[0]=='s' || line[0]=='c') && std::sscanf(line+1,"%u %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",&id,&index,a,a+1,a+2,a+3,a+4,a+5,a+6,a+7,a+8,a+9)==12) {
            const auto it=models.find(id); if(it==models.end() || !it->second.seen) continue;
            const Model& m=it->second; const double x=a[3],y=a[4],z=a[5],w=a[6];
            if(line[0]=='c' && m.mesh.find("/Mods/")!=std::string::npos) continue;
            const double fx=1.-2.*(y*y+z*z),fy=2.*(x*y+w*z),size=std::hypot(fx,fy),up=1.-2.*(x*x+y*y);
            plan.Add(m.mesh.c_str(),m.skin.c_str(),m.lo,m.hi,a[0],a[1],a[2],size>1e-6?fx/size:1.,size>1e-6?fy/size:0.,up,a+7);
        } else if(line[0]=='l') { double x,y,z,p; if(std::sscanf(line,"l %lf %lf %lf %lf",&x,&y,&z,&p)==4) plan.lamps.push_back({float(x),float(y),p>500.?11.f:7.f}); }
    }
    std::fclose(f);
    if(FILE* b=std::fopen((folder+"/World.bin").c_str(),"rb")) {
        char name[33]{}; int count[2];
        while(std::fread(name,32,1,b)==1 && std::fread(count,4,2,b)==2) {
            std::vector<float> p; std::vector<int> i; p.resize(size_t(count[0])*3); i.resize(size_t(count[1]));
            if((count[0] && std::fread(p.data(),12,size_t(count[0]),b)!=size_t(count[0])) || (count[1] && std::fread(i.data(),4,size_t(count[1]),b)!=size_t(count[1]))) break;
            plan.AddFacets(name,p.data(),count[0],i.data(),count[1]);
        }
        std::fclose(b);
    }
    return true;
}
}
