// The places of the archipelago (IslandSpots.cpp): each has a number and a name of its own, lies on dry level ground, and whoever jumps there stands
// there, on his feet, with what there is to see in front of him. Prints them all; `Plekken lijst` writes the cameras for their photographs as well.
#include "IslandAtlas.h"
#include "IslandTraffic.h"
#include "WijkMuren.h"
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
    auto g=std::make_unique<Game>(); const Atlas atlas; int steep=0; double steepest=0.;
    { Block b{FallX-11.4,FallY-4.5,3.8,15.5,Ground,Ground-8.}; b.deck=true; g->walls.push_back(b); }      // the stone ledge behind the waterfall, which the game builds itself (Falls() in IslandGrowth.inl)
    if(!list) { wijkmuren::Lay(*g,-1.e5,-1.e5,1.e5,1.e5); g->Settle(); }      // and everything the game measures: trunks and roots, rocks, houses
    for(const Spot& s:all) {
        check(s.mark>=0 && s.mark<192 && marks.insert(s.mark).second,s,"its number is not its own"); check(names.insert(s.name).second,s,"its name is not its own");
        // With a car, the way the map itself brings him: on level ground or a level road, he does not slide away, does not end up in the water, and can drive on.
        if(!list) {
            g->SetActiveForTest(Rally); Control none; for(int k=0;k<10;k++) g->Step(none,1./30.);
            if(s.trip>=0) g->Travel(s.trip); else atlas.Bring(*g,s.x,s.y,0.,s.floor);
            const Pose p=g->Player(); for(int k=0;k<60;k++) g->Step(none,1./30.);
            const Pose q=g->Player(); const bool drives=g->Driving(); check(std::hypot(q.x-p.x,q.y-p.y)<2.5 && std::abs(q.z-p.z)<1.5,s,"his car does not stay where it stands"); check(!g->Swimming(),s,"he swims after coming with a car");
            if(drives) {
                const double slope=Atlas::Aslant(q.x,q.y,2.2); steepest=std::max(steepest,slope); if(slope>.2) { steep++; std::printf("  his car hangs aslant at %s: %.2f at (%.0f %.0f)\n",s.name,slope,q.x,q.y); }
                double gone=0.; for(int back=0;back<2 && gone<6.;back++) { Control go; (back?go.brake:go.go)=1.; const Pose a=g->Player(); for(int k=0;k<100;k++) g->Step(go,1./30.); const Pose b=g->Player(); gone=std::max(gone,std::hypot(b.x-a.x,b.y-a.y)); }
                check(gone>=6.,s,"his car cannot drive away");
            }
            // The cave and the ledge under the climbing tree: a floor of their own, which is not the ground.
            if(s.floor>-90.) for(const Vehicle with:{Foot,Rally}) {
                g->SetActiveForTest(with); atlas.Bring(*g,s.x,s.y,0.,s.floor); for(int k=0;k<60;k++) g->Step(none,1./30.);
                check(g->active==(s.mark==189?with:Foot) && std::abs(g->Player().z-s.floor)<.6 && std::hypot(g->Player().x-s.x,g->Player().y-s.y)<2.,s,with==Foot?"he does not stand on its own floor":"with a car he does not come to stand on its own floor");
                check(!g->Obstructed(g->Player().x,g->Player().y,g->Player().z,.28),s,"he stands inside something");
            }
        }
        if(s.mark<64) continue;
        far++; const double z=Surface(s.x,s.y),look=std::hypot(s.lookX-s.x,s.lookY-s.y);
        check(Terrain(s.x,s.y)>.5 || s.mark==189,s,"it lies in the water");      // 189: the island of blocks, that is no terrain (BlokSpel looks at it)
        g->SetActiveForTest(Foot); atlas.Bring(*g,s.x,s.y,s.yaw<8.?s.yaw:0.,s.floor); const Pose p=g->Player(); const double off=std::hypot(p.x-s.x,p.y-s.y);
        Control none; for(int k=0;k<90;k++) g->Step(none,1./30.);
        const Pose q=g->Player(); check(off<12.,s,"he comes to stand somewhere else"); check(std::hypot(q.x-p.x,q.y-p.y)<2. && std::abs(q.z-p.z)<1.5,s,"he does not stay where he stands"); check(!g->Swimming(),s,"he swims"); check(!g->Obstructed(q.x,q.y,q.z,.27),s,"he stands inside something");
        { double gone=0.; for(int way=0;way<8 && gone<5.;way++) { g->Teleport(q.x,q.y,0.); Pose& me=g->fleet[Foot]; me=q; Control go; go.go=1.; go.viewYaw=way*.7853981634; for(int k=0;k<75;k++) g->Step(go,1./30.); gone=std::max(gone,std::hypot(g->Player().x-q.x,g->Player().y-q.y)); } check(gone>=5.,s,"he cannot walk away from there"); }
        if(list) std::printf("p%03d,%.1f,%.1f,%.1f,%.3f,%.0f,%s\n",s.mark,s.x,s.y,z,s.yaw,look,s.name); else std::printf("  %3d %d %-22s %6.0f %6.0f %5.1f  looks %4.0f deg over %3.0f m, stands %.1f m off\n",s.mark,s.rank,s.name,s.x,s.y,z,s.yaw*57.3,look,off);
    }
    if(!list) std::printf("%zu places, %d of them on the archipelago; found in %.0f ms\n",all.size(),far,t1-t0);
    if(!list) std::printf("%d cars aslant\n",steep); if(steepest>.35) bad++;      // (three places high in the mountains have no level ground within 130 m)
    if(bad) { std::printf("%d wrong\n",bad); return 1; }
    if(!list) std::printf("PLEKKEN PASS\n");
    return 0;
}
