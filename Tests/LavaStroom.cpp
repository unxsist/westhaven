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
    std::printf("%s LAVASTROOM: %zu streams, %.0f m, %d into the sea\n",wrong?"FAIL":"PASS",all.size(),metres,sea); return wrong?1:0;
}
