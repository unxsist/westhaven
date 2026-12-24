// Down the great dunes on a sled: he walks up to every lane by the easy side, gets on, comes down over the sand and not through it, stands at the foot, and can do it again.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <cmath>
#include <cstdio>
using namespace island;
static int bad=0; static void Must(bool ok,const char* what,double got=0.) { if(!ok && ++bad<20) std::printf("  FAIL %s (%.2f)\n",what,got); }
int main()
{
    const auto& lanes=zuid::SandLanes(); std::vector<Chute> all; int great=0;
    for(const auto& l:lanes) { Chute c{"duinglijbaan",{},l.far,l.great?11.5:9.,false}; for(const auto& d:l.line) c.line.push_back({d.x,d.y,d.z}); all.push_back(c); great+=l.great; }
    for(size_t i=0;i<lanes.size();i++) {
        const auto& l=lanes[i]; const auto &a=l.line.front(),&b=l.line.back(); Game g; g.chutes=all; const double c=std::cos(l.yaw),s=std::sin(l.yaw);
        Pose& p=g.fleet[Foot]; p=Pose{}; p.x=a.x-14.*c; p.y=a.y-14.*s; p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+.5); p.yaw=l.yaw;
        double on=-1.,off=-1.,under=0.,over=0.,quick=0.,jolt=0.,was=0.; for(int k=0;k<120*40;k++) { const double t=k/120.; Control u; u.viewYaw=l.yaw; u.go=on<0.?1.:0.; g.Step(u,1./120.);
            if(g.Sliding()) { if(on<0.) { on=t; Must(g.riding==int(i),"he gets on the wrong lane",g.riding); was=p.pitch; } else if(t>on+.4) { under=std::max(under,Terrain(p.x,p.y)-p.z); over=std::max(over,p.z-Terrain(p.x,p.y)); jolt=std::max(jolt,std::abs(p.pitch-was)); was=p.pitch; } else was=p.pitch; quick=std::max(quick,g.rideSpeed); }
            else if(on>=0. && off<0.) off=t;
            if(off>=0. && t>off+2.) break; }
        double steep=0.; for(size_t k=1;k<l.line.size();k++) steep=std::max(steep,(l.line[k-1].z-l.line[k].z)/std::max(.1,std::hypot(l.line[k].x-l.line[k-1].x,l.line[k].y-l.line[k-1].y)));
        std::printf("%s lane at (%.0f, %.0f, %.1f) down to %.1f: %.0f m in %.1f s, %.1f m/s, slope %.2f, %.2f over the sand, on after %.1f s\n",l.great?"great":"dune ",a.x,a.y,a.z,b.z,l.far.back(),off-on,quick,steep,over,on);
        Must(on>=0.,"a slide he walks up to and does not get on"); Must(off>0.,"a slide that never lets go of him"); Must(under<.05,"through the sand",under); Must(over<.75,"high over the sand",over); Must(jolt<.45,"a jolt",jolt); Must(std::hypot(p.x-b.x,p.y-b.y)<9. && !g.airborne,"he does not stand at the foot of it"); Must(off-on>2.2,"over before it began",off-on);
        // And again: round the horn is far, so he goes straight back up beside it.
        for(int k=0;k<120*60 && !g.Sliding();k++) { Control u; const double way=std::atan2(a.y-9.*s-p.y,a.x-9.*c-p.x); const bool behind=(p.x-a.x)*c+(p.y-a.y)*s<-6.; u.viewYaw=behind?l.yaw:way; u.go=1.; g.Step(u,1./120.); if(behind && std::abs((p.y-a.y)*c-(p.x-a.x)*s)>.8) { u.viewYaw=std::atan2(a.y-p.y,a.x-p.x); } }
        Must(g.Sliding(),"he cannot climb back for another go");
    }
    std::printf("%zu lanes, %d on the great dune\n",lanes.size(),great); Must(great==2,"the great dune has no two lanes",great); Must(lanes.size()>=8,"too few lanes",double(lanes.size()));
    std::puts(bad?"DUINSLEE FAIL":"DUINSLEE OK"); return bad!=0;
}
