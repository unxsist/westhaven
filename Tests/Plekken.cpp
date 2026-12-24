// The places of the archipelago (IslandSpots.cpp): each has a number and a name of its own, lies on dry level ground, and whoever jumps there stands
// there, on his feet, with what there is to see in front of him. Prints them all; `Plekken lijst` writes the cameras for their photographs as well.
#include "IslandAtlas.h"
#include "IslandTraffic.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
using namespace island;
int main(int n,char** a)
{
    const auto now=[] { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    Terrain(0.,0.); const double t0=now(); const auto& all=Atlas::Spots(); const double t1=now();
    int bad=0; const auto check=[&](bool ok,const Spot& s,const char* what) { if(!ok) { std::printf("PLEKKEN FAIL %s: %s (%.0f %.0f)\n",s.name,what,s.x,s.y); bad++; } };
    std::set<int> marks; std::set<std::string> names; int far=0; const bool list=n>1 && !std::strcmp(a[1],"lijst");
    auto g=std::make_unique<Game>();
    for(const Spot& s:all) {
        check(s.mark>=0 && s.mark<192 && marks.insert(s.mark).second,s,"its number is not its own"); check(names.insert(s.name).second,s,"its name is not its own");
        if(s.mark<64) continue;
        far++; const double z=Surface(s.x,s.y),look=std::hypot(s.lookX-s.x,s.lookY-s.y);
        check(Terrain(s.x,s.y)>.5,s,"it lies in the water");
        g->SetActiveForTest(Foot); g->Teleport(s.x,s.y,s.yaw<8.?s.yaw:0.); const Pose p=g->Player(); const double off=std::hypot(p.x-s.x,p.y-s.y);
        Control none; for(int k=0;k<90;k++) g->Step(none,1./30.);
        const Pose q=g->Player(); check(off<12.,s,"he comes to stand somewhere else"); check(std::hypot(q.x-p.x,q.y-p.y)<2. && std::abs(q.z-p.z)<1.5,s,"he does not stay where he stands"); check(!g->Swimming(),s,"he swims");
        if(list) std::printf("p%03d,%.1f,%.1f,%.1f,%.3f,%.0f,%s\n",s.mark,s.x,s.y,z,s.yaw,look,s.name); else std::printf("  %3d %d %-22s %6.0f %6.0f %5.1f  looks %4.0f deg over %3.0f m, stands %.1f m off\n",s.mark,s.rank,s.name,s.x,s.y,z,s.yaw*57.3,look,off);
    }
    if(!list) std::printf("%zu places, %d of them on the archipelago; found in %.0f ms\n",all.size(),far,t1-t0);
    if(bad) { std::printf("%d wrong\n",bad); return 1; }
    if(!list) std::printf("PLEKKEN PASS\n");
    return 0;
}
