// A hundred places where a boy really stands, spread over the archipelago: lay-bys, country roads, beaches and meadows, each turned to where the view is longest.
// Prints a list for the build script ... shots: his own camera, on foot. Six hours and every kind of weather go round. Built and run by tmp/hier.sh's way: c++ Tools/mooi/plekken.cpp obj/alles.a
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace island;
struct Spot { double x,y,yaw; const char* what; double score; };
// How far he sees that way, and how much there is to see: water, land behind water, high mountains.
static double View(double x,double y,double& yaw)
{
    const double z=std::max(0.,Terrain(x,y))+2.4; double best=-1.;
    double ray[24];
    for(int k=0;k<24;k++) {
        const double a=k*.2618; double least=-9.,seen=0.; int kinds=0; bool was=false;
        for(double d=25.;d<5200.;d*=1.14) {
            const double h=std::max(0.,LandShape(x+std::cos(a)*d,y+std::sin(a)*d)),tilt=(h-z)/d; if(tilt<least) continue;
            least=tilt; seen+=d<120.?.2:1.; const bool wet=h<=0.; if(wet!=was) { kinds++; was=wet; } if(h>200. && d>700.) seen+=.8;
        }
        ray[k]=seen+1.6*std::min(kinds,6);
    }
    for(int k=0;k<24;k++) { const double s=.5*ray[(k+22)%24]+ray[(k+23)%24]+1.2*ray[k]+ray[(k+1)%24]+.5*ray[(k+2)%24]; if(s>best) { best=s; yaw=k*.2618; } }
    return best;
}
int main()
{
    std::vector<Spot> all; const auto put=[&](double x,double y,const char* what) { if(LandShape(x,y)>.35 || Terrain(x,y)>.35) all.push_back({x,y,0.,what,0.}); };
    for(const auto& b:shape::Laybys()) put(b.x,b.y,"uitzicht");
    for(const auto& w:CountryRoads()) for(size_t i=6;i+6<w.line.size();i+=9) put(w.line[i].x+7.,w.line[i].y+7.,"weg");
    for(double y=-4400.;y<4600.;y+=130.) for(double x=-6200.;x<6200.;x+=130.) { const double s=shape::Shore(x,y); if(s>3. && s<14.) put(x,y,"strand"); else if(s>90. && LandShape(x,y)>3.) put(x,y,"land"); }
    for(auto& s:all) s.score=View(s.x,s.y,s.yaw);
    // The best view of each stretch first, and then always one that lies far from all that are chosen: every country gets its turn.
    std::vector<Spot> out; std::vector<double> away(all.size(),1.e9);
    while(out.size()<100 && out.size()<all.size()) {
        size_t pick=0; double most=-1.; for(size_t i=0;i<all.size();i++) { const double v=std::min(away[i],1600.)*(.35+all[i].score*.012); if(v>most) { most=v; pick=i; } }
        out.push_back(all[pick]); for(size_t i=0;i<all.size();i++) away[i]=std::min(away[i],std::hypot(all[i].x-all[pick].x,all[i].y-all[pick].y));
    }
    static const double Hour[]={12.,7.,17.6,15.,18.7,10.,21.5,6.4}; static const int Sky[]={0,0,0,1,0,2,0,0,0,4,0,0,3,0};
    int n=0; for(const auto& s:out) { const auto c=shape::CountryAt(s.x,s.y); std::printf("p%02d-%s-%s,%.1f,%d,,,,,,,,3,atx=%.0f,aty=%.0f,yaw=%.2f\n",n,shape::BiomeNames[int(c.first)],s.what,Hour[n%8],Sky[n%14],s.x,s.y,s.yaw); n++; }
}
