// The streams of lava on the volcano: they come out high, run down, reach the sea, keep off roads, rails, places and the finds of the island, and hang together.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandLavaStroom.h"
#include "IslandZuidHart.h"
#include "IslandRail.h"
#include "IslandAtlas.h"
#include "IslandTochtHol.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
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
    // The lake in the crater: one, as high as what he bounces on. Whoever goes into it is carried by it everywhere, nobody comes under it, and where the rim is open it runs out in a tongue.
    const auto& lake=stroom::Crater(); namespace hol=tocht::hol; auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot); int wet=0,under=0,tried=0,rock=0,tong=0;
    for(int j=0;j<lake.ny;j++) for(int i=0;i<lake.nx;i++) {
        const double x=lake.x0+i*lake.step,y=lake.y0+j*lake.step,z=Terrain(x,y),r=std::hypot(x-hol::Cx,y-hol::Cy),top=lake.Top(i,j); if(!lake.Wet(i,j,z)) continue;
        wet++; if(r<hol::KegelR+.5) continue;
        if(r>hol::TongR-1.) { Check(top<z+1.2,"the lava ends in the air",x,y,top-z); continue; }
        tong+=r>hol::MeerR; if(g->Floor(x,y,top+.1)<top-.05) under++;
        if((i+j*3)%23==0 && !g->Obstructed(x,y,top+.2,.6)) {
            tried++; g->Teleport(x,y,0.); Pose& p=g->fleet[Foot]; p.x=x; p.y=y; p.z=top+1.; p.vz=0.; g->airborne=true; double high=0.,low=1e9; Control none;
            for(int k=0;k<90;k++) { g->Step(none,1./30.); const Pose& q=g->Player(); const double R=std::hypot(q.x-hol::Cx,q.y-hol::Cy),h=std::max(Terrain(q.x,q.y),R<hol::KegelR?lake.level:hol::KraterVloer(R)); high=std::max(high,q.z-h); low=std::min(low,q.z-h); }
            Check(low>-.6,"he goes through the lava",x,y,low);
            // (On a ledge of a rock that comes just out of the lava he stands still, and in the shallows along the shore, less than 25 cm deep, he walks.)
            const Pose& q=g->Player(); if(g->Floor(q.x,q.y,q.z+1.2)>top+.1 || Terrain(q.x,q.y)>top-.25) rock++; else if(stroom::InLake(q.x,q.y)) Check(high>1.5,"he does not bounce on the lava",x,y,high);
        }
    }
    Check(wet>1200,"there is a lake in the crater",wet); Check(!under,"it does not carry him everywhere",under); Check(tried-rock>40,"he tried it",tried,rock); Check(tong>40,"it runs out in the north",tong);
    // Whoever comes walking in through the pass hops up along the tongue and never gets under the lake.
    int came=0; for(double a=278.;a<=296.;a+=2.) {
        const double A=a*hol::Rad,x=hol::Cx+94.*std::cos(A),y=hol::Cy+94.*std::sin(A); if(g->Obstructed(x,y,Terrain(x,y)+.2,.6)) continue;
        g->SetActiveForTest(Foot); g->Teleport(x,y,A+3.14159265); double deep=0.; bool up=false; Control c; c.go=1.;
        for(int k=0;k<1200 && !up;k++) { const Pose& p=g->Player(); c.viewYaw=std::atan2(hol::Cy-p.y,hol::Cx-p.x); g->Step(c,1./30.); const Pose& q=g->Player(); const double R=std::hypot(q.x-hol::Cx,q.y-hol::Cy); if(R<hol::TongR && R>hol::KegelR) deep=std::max(deep,hol::KraterVloer(R)-std::max(q.z,Terrain(q.x,q.y))); up=R<54. && q.z>lake.level-.1; }
        const Pose& q=g->Player(); std::printf("  through the pass at %.0f degrees: from height %.1f to %.1f at %.0f m from the middle, at most %.2f m under the lava\n",a,Terrain(x,y),q.z,std::hypot(q.x-hol::Cx,q.y-hol::Cy),deep); came+=up; Check(deep<.7,"he walks in under the lava",a,deep);
    }
    Check(came>=2,"nobody comes in through the pass",came);
    // What stands in the crater comes out of it far enough to be seen, and whoever travels there comes to stand on dry rock.
    int finds=0; for(const auto& w:zuid::Wonders()) if(std::hypot(w.x-hol::Cx,w.y-hol::Cy)<62. && w.name && !std::strncmp(w.name,"stone_rots_",11)) {
        finds++; double top=0.; for(double dx=-9.;dx<=9.;dx+=1.) for(double dy=-9.;dy<=9.;dy+=1.) top=std::max(top,g->Floor(w.x+dx,w.y+dy,400.)); std::printf("  %s comes %.1f m out of the lava\n",w.name,top-lake.level); Check(top>lake.level+3.,w.name,w.x,w.y,top-lake.level);
    }
    Check(finds>=2,"what stands in the crater was looked at",finds);
    for(const Spot& s:Atlas::Spots()) if(std::hypot(s.x-hol::Cx,s.y-hol::Cy)<160.) { std::printf("  %s: he stands at %.0f %.0f, height %.1f, %.0f m from it\n",s.name,s.x,s.y,Terrain(s.x,s.y),std::hypot(s.x-s.lookX,s.y-s.lookY)); Check(!stroom::InLake(s.x,s.y,2.),s.name,s.x,s.y); }
    std::printf("the lake in the crater: %d corners, level %.2f, %d finds, tried %d times, %d of them on a rock or in the shallows; %d corners of the tongue\n",wet,lake.level,finds,tried,rock,tong);
    std::printf("%s LAVASTROOM: %zu streams, %.0f m, %d into the sea\n",wrong?"FAIL":"PASS",all.size(),metres,sea); return wrong?1:0;
}
