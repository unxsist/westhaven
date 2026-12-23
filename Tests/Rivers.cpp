// The rivers: the water has a way from every spring to the sea, he floats down it without touching a key, and wherever he pushes in between he never ends under the ground.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace island;
#define CHECK(ok,...) do { if(!(ok)) { std::printf("FAIL  " __VA_ARGS__); std::printf("\n"); std::exit(1); } } while(0)
namespace {
// Nothing lies across it, nowhere does it run uphill, and he fits under every bridge.
void Beds()
{
    double longest=0.; int many=0;
    for(const auto& r:shape::Rivers()) {
        CHECK(r.size()>20,"a river of %zu points",r.size()); ++many; longest=std::max(longest,r.back().run);
        for(size_t i=0;i+1<r.size();i++) {
            const auto &a=r[i],&b=r[i+1]; CHECK(b.z<=a.z+1.e-6,"the water runs uphill at %.0f,%.0f",a.x,a.y);
            for(double t=0.;t<1.;t+=.5) {
                const double x=a.x+(b.x-a.x)*t,y=a.y+(b.y-a.y)*t,z=a.z+(b.z-a.z)*t; if(z<.3) continue;
                double bed=shape::Land(x,y); if(a.under || bed>z) bed=shape::Below(x,y,z,bed);
                CHECK(bed<z-.6,"something lies across the river at %.0f,%.0f: ground %.2f, water %.2f",x,y,bed,z);
                if(double deck=0.;shape::Deck(x,y,deck)) CHECK(deck>z+1.8,"too low a bridge over the river at %.0f,%.0f: %.2f over the water",x,y,deck-z);
            }
        }
    }
    std::printf("PASS  rivers: %d of them, the longest %.1f km, nothing in the way\n",many,longest/1000.);
}
void Float()
{
    for(const auto& r:shape::Rivers()) {
        auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot); Pose& p=g->fleet[Foot]; p.x=r[2].x; p.y=r[2].y; p.z=r[2].z-.6; g->airborne=true;
        double still=0.,t=0.,way=0.; Pose mark=g->Player(); bool sea=false;
        for(;t<2400. && !sea;t+=1./60.) {
            const Pose was=g->Player(); g->Step(Control{},1./60.); const Pose& now=g->Player(); way+=Distance(was,now);
            if(Distance(mark,now)>1.5) { mark=now; still=0.; } else still+=1./60.;
            CHECK(still<8.,"in his ring he lies still at %.0f,%.0f,%.1f after %.0f m",now.x,now.y,now.z,way);
            sea=g->swim && g->tide==0. && Terrain(now.x,now.y)<-1.;
        }
        CHECK(sea,"after %.0f s he is not in the sea but at %.0f,%.0f,%.1f",t,g->Player().x,g->Player().y,g->Player().z);
        std::printf("      %.0f m in %.0f s\n",way,t);
    }
    std::printf("PASS  rivers: without a key he floats from every spring to the sea\n");
}
// Wherever he lies in it and whichever way he pushes: over the ground, and not held anywhere.
void Child()
{
    unsigned seed=4711u; const auto dice=[&]() { seed=seed*1664525u+1013904223u; return (seed>>8)/16777216.; }; int out=0,tries=0;
    for(const auto& r:shape::Rivers()) for(double at=60.;at<r.back().run-20.;at+=170.) {
        size_t k=0; while(k+1<r.size() && r[k].run<at) ++k;
        auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot); Pose& p=g->fleet[Foot]; p.x=r[k].x; p.y=r[k].y; p.z=r[k].z-.6; g->airborne=true; Control c; ++tries; bool dry=false; double still=0.; Pose mark=p;
        for(int i=0;i<60*45;i++) {
            if(i%80==0) { c.viewYaw=dice()*6.283; c.go=dice()<.85?1.:0.; c.jump=dice()<.2; c.boost=dice()<.5; } else c.jump=false;
            g->Step(c,1./60.); const Pose& q=g->Player(); CHECK(std::isfinite(q.x+q.y+q.z),"lost at %.0f,%.0f",r[k].x,r[k].y);
            const double floor=shape::Below(q.x,q.y,q.z+.6,Terrain(q.x,q.y)); CHECK(q.z>floor-1.2,"under the ground at %.1f,%.1f: %.2f, floor %.2f",q.x,q.y,q.z,floor);
            dry|=!g->swim && !g->airborne; if(Distance(mark,q)>1.2 || c.go<.5) { mark=q; still=0.; } else still+=1./60.; CHECK(still<20.,"held in the river at %.1f,%.1f,%.1f",q.x,q.y,q.z);
        }
        out+=dry;
    }
    std::printf("PASS  rivers: %d times pushed about in the water for 45 s, never under the ground, %d times he climbed out\n",tries,out);
    CHECK(out*2>tries,"only %d of %d times he got out onto the bank",out,tries);
}
}
int main() { Beds(); Float(); Child(); std::puts("RIVERS PASS"); }
