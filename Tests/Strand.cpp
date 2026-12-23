// The beach: crabs dive into their own hole when he comes and look out again, a turtle climbs up at night and goes back, her young all reach the sea in the morning.
#include "IslandZuidHart.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <cmath>
#include <cstdio>
using namespace island; using namespace island::zuid;
static int bad=0; static void Must(bool ok,const char* what,double got=0.) { if(!ok && ++bad<9) printf("  FAIL %s (%.3f)\n",what,got); }
int main()
{
    int beaches=0,nights=0,mornings=0,crabs=0,hid=0; double up=0.,down=0.; uint32_t h=7;
    for(int n=0;n<400000 && beaches<14;n++) {
        h=h*1664525u+1013904223u; const double x=((h>>8)%12600)-6300.; h=h*1664525u+1013904223u; const double y=((h>>8)%9600)-4800.; const double z=Terrain(x,y); if(z<1. || z>2.2 || shape::Part(shape::Biome::Palms,x,y)<.7 || Taken(x,y,12.)) continue; beaches++;
        Beach b; Sky sky; Hand me{x,y,z,0,0,0,.38,1.5,false}; const double dt=1./60.; int most=0;
        // Quiet: they come out. Then he runs through them.
        for(int i=0;i<60*20;i++) { b.Step(dt,sky,me,1,0); int on=0; for(const Crab& c:b.crabs) if(c.on) { on++; Must(std::hypot(c.x-c.hx,c.y-c.hy)<1.5,"a crab strays",std::hypot(c.x-c.hx,c.y-c.hy)); } most=std::max(most,on); }
        crabs+=most; const int was=b.popped; for(int i=0;i<60*6;i++) { me.vx=4.; me.x=x+4.*i*dt; me.y=y; me.z=Terrain(me.x,me.y); b.Step(dt,sky,me,1,0); for(const Crab& c:b.crabs) if(c.on && i>60 && std::hypot(c.x-me.x,c.y-me.y)<.35) Must(c.up<.75,"a crab under his feet",c.up); } hid+=b.popped-was; me.vx=0.;
        // Night, and morning: he walks along the beach until somebody comes.
        for(const bool night:{true,false}) for(double way=0.;way<6.2;way+=.785) {
            b.Reset(); sky.hour=night?22.5:7.; me.x=x; me.y=y; me.z=z; bool saw=false; double t=0.; int young=0; double fast=0.; Turtle last[Beach::Young+1]; bool had[Beach::Young+1]={};
            for(;t<420.;t+=dt) { b.Step(dt,sky,me,std::cos(way),std::sin(way)); if(b.tale!=Beach::None) saw=true; else if(saw) break; if(!saw && t>16.) break; for(size_t i=0;i<b.turtles.size();i++) { const Turtle& q=b.turtles[i]; if(!q.on) { had[i]=false; continue; } if(had[i]) fast=std::max(fast,std::hypot(q.x-last[i].x,q.y-last[i].y)/dt); had[i]=true; last[i]=q; if(i<size_t(Beach::Young)) young=std::max(young,int(i)+1); Must(q.z<-.03?q.z>Terrain(q.x,q.y)-.35:std::abs(q.z-Terrain(q.x,q.y))<.35,"a turtle off the ground",q.z-Terrain(q.x,q.y)); } }
            if(!saw) continue;
            Must(t<419.,night?"she never comes home":"they never reach the sea",t); Must(fast<1.6,"a turtle jumps",fast); if(night) { nights++; up+=t; } else { mornings++; down+=t; Must(young==Beach::Young,"some never hatched",young); } break; }
    }
    // Butterflies: they come, pass, go again; one sits on his head when he stands still.
    { Swarm w; Sky sky; sky.hour=12.; Hand me{0,0,0,0,0,0,.38,1.3,false}; for(double x=-3000.;x<0.;x+=50.) if(Terrain(x,1300.)>3.) { me.x=x; me.y=1300.; me.z=Terrain(x,1300.); break; } int came=0; bool was=false,sat=false; double fast=0.,shown=0.; const double dt=1./60.; std::array<Swarm::Wing,Swarm::Many> last=w.all;
      for(double t=0.;t<900.;t+=dt) { w.Step(dt,sky,me,true); if(w.on && !was) came++; if(w.on) { shown+=dt; if(was) for(size_t i=0;i<w.all.size();i++) { fast=std::max(fast,std::hypot(w.all[i].x-last[i].x,w.all[i].y-last[i].y,w.all[i].z-last[i].z)/dt); Must(w.all[i].z>Terrain(w.all[i].x,w.all[i].y)+.05,"a butterfly under the ground"); } if(w.all[0].sits) sat=true; } was=w.on; last=w.all; }
      printf("  butterflies: %d clouds in a quarter of an hour, %.0f s each, fastest %.1f m/s, one sat on his head: %s\n",came,shown/std::max(1,came),fast,sat?"yes":"no"); Must(came>=2 && came<=6,"clouds",came); Must(fast<9.,"too fast",fast); Must(sat,"nobody sat down"); }
    printf("  %d beaches: %.1f crabs each, %d dived in when he ran past; at night a turtle on %d (%.0f s), young in the morning on %d (%.0f s)\n",beaches,crabs/std::max(1.,double(beaches)),hid,nights,up/std::max(1,nights),mornings,down/std::max(1,mornings));
    Must(beaches>=10,"no beaches",beaches); Must(crabs>beaches*3,"hardly any crabs",crabs); Must(nights>=beaches/2,"no turtle",nights); Must(mornings>=beaches/2,"no young",mornings); printf(bad?"STRAND %d BAD\n":"STRAND OK\n",bad); return bad!=0;
}
