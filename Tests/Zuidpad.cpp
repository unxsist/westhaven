// What he walks on in the south that grows or floats: the palms that lie over the water, out along the trunk as far as the crown and back; and the trays of the giant
// water lily, from bank to bank with a hop where the gap is wide. He never sinks into one, never gets stuck, and whoever falls in swims.
#include "IslandSim.h"
#include "IslandZuidHart.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace island; using namespace island::zuid;
int main()
{
    std::setvbuf(stdout,nullptr,_IOLBF,0); int bad=0; const double dt=1./120.;
    auto world=std::make_unique<Game>(); RockWalls(world->walls); int palms=0,out=0,back=0;
    for(const Wonder& w:Wonders()) if(!std::strcmp(w.name,"tree_kokos_e")) {
        palms++; auto g=std::make_unique<Game>(*world); Pose& p=g->fleet[Foot]; p=Pose{}; const double c=std::cos(w.yaw),s=std::sin(w.yaw); p.x=w.x-1.6*c; p.y=w.y-1.6*s; p.yaw=w.yaw; p.z=g->Floor(p.x,p.y,w.z+2.); double far=0.,high=-9.,t=0.; bool wet=false;
        const auto along=[&] { const Pose& q=g->fleet[Foot]; return (q.x-w.x)*c+(q.y-w.y)*s; };
        const auto walk=[&](double way,double to,double seconds) { for(double e=t+seconds;t<e;t+=dt) { const Pose& q=g->fleet[Foot]; const double u=along(),v=-(q.x-w.x)*s+(q.y-w.y)*c; if((to-u)*way<0.) return true; const double aim=(way>0.?w.yaw:w.yaw+3.14159265)-way*std::atan2(v,1.6); Control k; k.viewYaw=aim; k.go=.6; g->Step(k,dt); const Pose& n=g->fleet[Foot]; far=std::max(far,along()); high=std::max(high,n.z-w.z); if(g->Swimming()) { wet=true; return false; } } return false; };
        const bool there=walk(1.,5.0*w.size,14.); if(there) out++; bool home=false; if(there) { home=walk(-1.,-1.,16.); if(home) back++; }
        printf("palm %.0f %.0f size %.2f: %.1f m out, %.1f m up, %s%s%s\n",w.x,w.y,w.size,far,high,there?"there":"NOT THERE",home?", and back":", not back",wet?", fell in":"");
    }
    if(out<palms-1 || back<palms-2) { printf("  FAIL palms: %d of %d out, %d back\n",out,palms,back); bad++; }
    // Across the lilies: he looks at the next tray, walks, and jumps when the edge comes.
    int pools=0,across=0; for(size_t i=0;i<Lilies().size();) {
        size_t j=i; std::vector<Lily> row; const double z=Lilies()[i].z; while(j<Lilies().size() && Lilies()[j].z==z && !Lilies()[j].kind) row.push_back(Lilies()[j++]); while(j<Lilies().size() && Lilies()[j].kind) j++;
        if(j==i) j++;
        i=j; if(row.size()<4) continue; pools++;
        auto g=std::make_unique<Game>(*world); Pose& p=g->fleet[Foot]; p=Pose{}; p.x=row[0].x; p.y=row[0].y; p.z=g->Floor(p.x,p.y,z+1.); size_t at=1; int wet=0; double t=0.; bool lost=false;
        for(;t<60. && at<row.size();t+=dt) { const Pose& q=g->fleet[Foot]; const double dx=row[at].x-q.x,dy=row[at].y-q.y,d=std::hypot(dx,dy); if(d<.45 && !g->airborne) { at++; continue; } Control k; k.viewYaw=std::atan2(dy,dx); k.go=1.; const Lily& on=row[at-1]; k.jump=!g->airborne && std::hypot(q.x-on.x,q.y-on.y)>Tray*on.size*.55 && d>Tray*row[at].size*.9; g->Step(k,dt); if(g->Swimming()) { wet++; if(wet>1500) { lost=true; break; } } if(g->fleet[Foot].z<z-3.) { lost=true; break; } }
        const bool ok=at>=row.size(); across+=ok; printf("pool with %zu trays: %zu reached in %.1f s, %.1f s in the water%s\n",row.size(),at,t,wet*dt,lost?", LOST":"");
    }
    if(pools<3 || across<pools-1) { printf("  FAIL lilies: %d of %d pools crossed\n",across,pools); bad++; }
    printf(bad?"ZUIDPAD %d BAD\n":"ZUIDPAD PASS\n",bad); return bad!=0;
}
