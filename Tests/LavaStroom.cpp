// The streams of lava on the volcano: they come out high, run down, reach the sea, keep off roads, rails, places and the finds of the island, and hang together.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandLavaStroom.h"
#include "IslandZuidHart.h"
#include "IslandRail.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace island;
static int wrong=0;
static void Check(bool ok,const char* what,double a=0.,double b=0.,double c=0.) { if(!ok) { wrong++; std::printf("WRONG %s (%g, %g, %g)\n",what,a,b,c); } }
int main()
{
    const auto& all=stroom::Flows(); int sea=0,nth=0; double metres=0.;
    Check(all.size()==6,"six streams",double(all.size()));
    for(const auto& f:all) {
        Check(f.line.size()>26,"a stream that is long enough to be one",nth,double(f.line.size())); if(f.line.empty()) continue;
        double low=1e9; sea+=f.sea; metres+=f.line.back().run;
        for(size_t i=0;i<f.line.size();i++) {
            const auto& s=f.line[i]; const double z=Terrain(s.x,s.y),top=z+s.lift; low=std::min(low,top);
            Check(top<low+2.6,"it runs downhill, or over a sill no higher than a man",s.x,s.y,top-low);
            Check(s.half>.1 && s.half<11. && s.hot>0. && s.hot<=1. && s.lift>=0. && s.lift<=.81,"sizes that make sense",s.half,s.hot,s.lift);
            if(i) { const auto& q=f.line[i-1]; Check(std::hypot(s.x-q.x,s.y-q.y)<2.6 && s.ax*q.ax+s.ay*q.ay>.86,"no gap and no corner",s.x,s.y); Check(std::abs(s.half-q.half)<1.6,"no step in its width",s.x,s.y,s.half-q.half); }
            double away,rz,along; int which; if(RoadNear(s.x,s.y,s.half+5.,away,rz,which,along)) Check(false,"not over a road",s.x,s.y,away);
            double rs,side,rail; if(RailNear(s.x,s.y,s.half+6.,rs,side,rail)) Check(false,"not over the railway",s.x,s.y);
            for(const auto& w:zuid::Wonders()) if(std::hypot(w.x-s.x,w.y-s.y)<s.half+2.) Check(false,w.name?w.name:"a find of the island",s.x,s.y,std::hypot(w.x-s.x,w.y-s.y));
        }
        nth++;
    }
    Check(sea>=3,"at least three reach the sea",sea);
    // Down in the crater and on the road nobody has hot feet, on the stream he has.
    const auto& p=all[0].line[40]; Check(stroom::Hot(p.x,p.y),"on it it is hot"); Check(!stroom::Hot(p.x+40.,p.y),"beside it it is not"); Check(stroom::Near(p.x+p.half*1.3,p.y),"nothing grows on its bank");
    // The lake in the crater: over the ground and never over his shins, half of the floor dry, and nothing that stands there has its feet in it.
    const auto& lake=stroom::Crater(); int floor_=0,wet=0; double most=0.;
    const auto top=[&](double x,double y) { const int i=int(std::floor((x-lake.x0)/lake.step)),j=int(std::floor((y-lake.y0)/lake.step)); double h=-1e9; for(int k=0;k<4;k++) { const int u=i+(k&1),v=j+(k>>1); if(u<0 || v<0 || u>=lake.nx || v>=lake.ny) continue; const double g=Terrain(lake.x0+u*lake.step,lake.y0+v*lake.step); if(lake.Wet(u,v,g)) h=std::max(h,lake.Top(u,v,g)); } return h; };
    for(int j=0;j<lake.ny;j++) for(int i=0;i<lake.nx;i++) if(lake.in[size_t(j*lake.nx+i)]) { const double g=Terrain(lake.x0+i*lake.step,lake.y0+j*lake.step); floor_++; if(lake.Wet(i,j,g)) { wet++; most=std::max(most,lake.Top(i,j,g)-g); } }
    Check(floor_>1200,"the crater has a floor",floor_); Check(wet>.2*floor_ && wet<.6*floor_,"a part of it is lava, a part is dry",wet,floor_); Check(most<=stroom::Shin+1e-9,"no lava higher than his shins",most);
    int finds=0; for(const auto& w:zuid::Wonders()) if(std::hypot(w.x-VolcanoX,w.y-VolcanoY)<60.) { finds++; Check(top(w.x,w.y)<-1e8,w.name?w.name:"a find in the crater",w.x,w.y); }
    Check(finds>=3,"what stands in the crater was looked at",finds); Check(top(787.9,2284.6)<Terrain(787.9,2284.6)+1.,"nobody looks up at the lava",top(787.9,2284.6));
    std::printf("the lake in the crater: %d of %d squares, level %.2f, at most %.2f over the ground, round %d finds\n",wet,floor_,lake.level,most,finds);
    std::printf("%s LAVASTROOM: %zu streams, %.0f m, %d into the sea\n",wrong?"FAIL":"PASS",all.size(),metres,sea); return wrong?1:0;
}
