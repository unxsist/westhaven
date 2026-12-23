// The pools in the shelves of rock: every shelf has life in it, everything on its own height, and the small fish shoot away from him without ever leaving the water.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
using namespace island; using namespace island::zuid;
static int bad=0; static void Must(bool ok,const char* what,double got=0.) { if(!ok && ++bad<9) printf("  FAIL %s (%.3f)\n",what,got); }
int main()
{
    struct Place { double x=0.,y=0.; int n=0; }; std::vector<Place> shelves; std::vector<std::array<double,2>> spots; const auto t0=std::chrono::steady_clock::now(); PoolNear(0.,0.,1.); const double first=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    for(double y=-world::HalfY;y<world::HalfY;y+=8.) for(double x=-world::HalfX;x<world::HalfX;x+=8.) if(shape::Shelved(x,y)>.5) spots.push_back({x,y});
    for(const auto& s:spots) { Place* to=nullptr; for(auto& p:shelves) if(std::hypot(p.x/p.n-s[0],p.y/p.n-s[1])<130.) to=&p; if(!to) { shelves.push_back({}); to=&shelves.back(); } to->x+=s[0]; to->y+=s[1]; to->n++; }
    int most=0,poor=0,shy=0,fish=0,met=0; double slow=0.; std::map<std::string,int> kinds;
    for(auto& p:shelves) {
        p.x/=p.n; p.y/=p.n; int all=0,wet=0; const int cx=int(std::floor(p.x/GardenCell)),cy=int(std::floor(p.y/GardenCell)); double bx=0.,by=0.,low=1.e9;
        for(int j=-7;j<=7;j++) for(int i=-7;i<=7;i++) { std::vector<Sprout> in; const auto a=std::chrono::steady_clock::now(); zuid::Garden(cx+i,cy+j,in); slow=std::max(slow,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());
            for(const Sprout& s:in) { const Coral& c=Corals()[s.row]; if(!c.pool) continue; all++; kinds[c.model]++; const double z=Terrain(s.x,s.y); wet+=z<-.14; Must(std::abs(s.z-z)<.12,"it hangs or is buried",s.z-z); Must(z>=c.low-.02 && z<=c.high+.02,"on the wrong height",z); Must(shape::Shelved(s.x,s.y)>.3,"beside its rock"); if(!std::strncmp(c.model,"poel_anemoon",12)) shy++; if(z<low && !std::strncmp(c.model,"poel_anemoon",12)) { low=z; bx=s.x; by=s.y; } } }
        most=std::max(most,all); poor+=wet<25; printf("  shelf (%5.0f,%5.0f): %4d living things, %4d under water, an anemone at (%.1f,%.1f) %.2f deep\n",p.x,p.y,all,wet,bx,by,-low);
        // He stands still beside the deepest pool, then wades across it.
        if(low>-.3) continue; Beach b; Sky sky; sky.hour=12.; Hand me{bx-5.,by,.2,0,0,0,.38,1.5,false}; const double dt=1./60.; std::array<Goby,Beach::Gobies> was{};
        for(int i=0;i<60*16;i++) { if(i>60*5) { me.vx=1.8; me.x=std::min(bx+5.,bx-5.+1.8*(i-300)*dt); } me.z=Terrain(me.x,me.y); b.Step(dt,sky,me,1,0); int on=0;
            for(size_t k=0;k<b.gobies.size();k++) { const Goby& g=b.gobies[k]; if(!g.on) { was[k].on=false; continue; } on++; Must(Terrain(g.x,g.y)<-.20,"a fish on dry rock",Terrain(g.x,g.y)); Must(g.z<-.1,"a fish out of the water",g.z); if(was[k].on && was[k].cx==g.cx && was[k].cy==g.cy) Must(std::hypot(g.x-was[k].x,g.y-was[k].y)<.075,"a fish jumps",std::hypot(g.x-was[k].x,g.y-was[k].y)); was[k]=g; }
            if(i==299) fish+=on; }
        met+=b.darted; }
    for(const auto& [n,k]:kinds) printf("  %-18s %5d\n",n.c_str(),k);
    printf("  %d shelves, at most %d things on one, %d anemones, %.1f small fish round him, %d times one shot away; the shelves are found in %.0f ms, the slowest square takes %.1f ms\n",int(shelves.size()),most,shy,fish/std::max(1.,double(shelves.size())),met,first,slow);
    Must(shelves.size()>=12,"too few shelves",double(shelves.size())); Must(poor*4<=int(shelves.size()),"shelves without life in the water",poor); Must(most<9000,"far too much",most); Must(fish>int(shelves.size()),"no fish",fish); Must(met>int(shelves.size()),"nobody is afraid",met); Must(kinds.size()>=8,"a sort is missing",double(kinds.size()));
    printf(bad?"POELEN %d BAD\n":"POELEN OK\n",bad); return bad!=0;
}
