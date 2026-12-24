// Vissen.cpp: the shoals of the warm reef. They live at the same places every time, never in the coral and never out of the water; a shoal opens before whoever swims through it, nobody is
// touched, and it closes again; the silver ring stays round him when he hangs still in it, the striped ones come to look. And what it costs.
#include "IslandBiomes.h"
#include "IslandZuidVis.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>
using namespace island; using namespace island::zuid;
static int bad=0; static void Must(bool ok,const char* what,double got=0.) { if(!ok) { if(bad<30) printf("  FAIL %s (%.3f)\n",what,got); bad++; } }
static const char* const Names[]={"gold","blue","yellow","silver","striped","parrot"};
// Its own time only, in millionths of a second: other work on this machine does not count.
static double Clock() { return double(std::clock())*1.e6/CLOCKS_PER_SEC; }
struct Watch { double low=1.e9,high=-1.e9,fast=0.; long steps=0; double cost=0.,worst=0.; };
static void Look(const Shoals& q,Watch& w,double calm)
{
    for(const auto& s:q.all) if(s.on && s.known>=19*19 && s.t>0. && !s.fresh) for(int i=0;i<s.n;i++) {
        const auto& f=s.fish[size_t(i)]; Must(std::isfinite(f.x+f.y+f.z+f.yaw+f.pitch),"a fish is nowhere"); if(s.grow<calm) continue; const double up=f.z-s.Floor(f.x,f.y); w.low=std::min(w.low,up); w.high=std::max(w.high,f.z); const double v=std::sqrt(f.vx*f.vx+f.vy*f.vy+f.vz*f.vz); w.fast=std::max(w.fast,v);
    }
}
int main(int argc,char**)
{
    const double dt=1./60.; std::vector<Shoals::Home> of[6]; int cells=0,good=0,twice=0;
    // Where they live
    for(int j=-105;j<=105;j++) for(int i=-105;i<=105;i++) { const double x=(i+.5)*Shoals::Cell,y=(j+.5)*Shoals::Cell; if(!OwnReef(x,y)) continue; cells++; const auto h=Shoals::Find(i,j); if(!h.good) continue; good++; of[int(h.sort)].push_back(h); const auto g=Shoals::Find(i,j); twice+=g.x!=h.x || g.sort!=h.sort;
        Must(OwnReef(h.x,h.y),"a home outside the reef"); Must(h.z<-1.2,"a home without water over it",h.z); }
    printf("%d squares of reef, %d with a shoal:",cells,good); for(int k=0;k<6;k++) printf(" %s %zu",Names[k],of[k].size()); printf("\n"); Must(twice==0,"another place the second time",twice); Must(good>cells/3,"an empty reef",good); for(int k=0;k<6;k++) Must(of[k].size()>=6,"a kind that hardly lives anywhere",k);
    if(argc>2) { for(int k=0;k<6;k++) for(const auto& h:of[k]) if(h.z-Terrain(h.x,h.y)>.9) printf("%s %.1f %.1f floor %.1f home %.1f\n",Names[k],h.x,h.y,Terrain(h.x,h.y),h.z); return 0; }
    if(argc>1) { for(int k=0;k<6;k++) for(size_t n=0;n<of[k].size();n+=std::max<size_t>(1,of[k].size()/6)) printf("%s %.1f %.1f floor %.1f home %.1f\n",Names[k],of[k][n].x,of[k][n].y,Terrain(of[k][n].x,of[k][n].y),of[k][n].z); return 0; }
    Sky day; day.hour=13.; Sky dark=day; dark.hour=1.; dark.night=1.;
    for(int k=0;k<6;k++) for(size_t n=0;n<of[k].size();n+=std::max<size_t>(1,of[k].size()/4)) {
        const auto h=of[k][n]; Shoals q; Hand him{h.x-30.,h.y,-2.4,0.,0.,0.,.38,1.5,false}; Watch w; double t=0.; const auto turn=[&](const Sky& sky,int steps,double vx,double vy,double vz) { for(int i=0;i<steps;i++) { t+=dt; him.vx=vx; him.vy=vy; him.vz=vz; him.x+=vx*dt; him.y+=vy*dt; him.z+=vz*dt; him.z=std::max(him.z,Terrain(him.x,him.y)+.1); const Hand a[1]={him};
            const double b=Clock(); q.Step(dt,sky,a,him.x,him.y,him.z+1.,true); const double c=Clock()-b; w.cost+=c; w.worst=std::max(w.worst,c); w.steps++; if(i%2==0) Look(q,w,.9); } };
        turn(day,60*8,0.,0.,0.); Shoals::Shoal* s=nullptr; for(auto& a:q.all) if(a.on && a.home.x==h.x && a.home.y==h.y) s=&a;
        Must(s!=nullptr,"a shoal that does not come",k); if(!s) continue; double wide=0.; for(int i=0;i<s->n;i++) wide=std::max(wide,std::hypot(s->fish[size_t(i)].x-h.x,s->fish[size_t(i)].y-h.y)); Must(wide<13.5,"a fish far from home",wide);
        // Straight through its middle at the pace he swims; then he is gone, and it is whole again.
        him.z=std::clamp(h.z+.6,Terrain(h.x,h.y)+.2,-1.6); if(k==int(Fin::Silver)) him.z=s->mz-.7; const auto gap=[&] { double least=1.e9; for(int i=0;i<s->n;i++) { const auto& f=s->fish[size_t(i)]; const double mid=std::clamp(f.z,him.z,him.z+him.tall); least=std::min(least,std::sqrt((f.x-him.x)*(f.x-him.x)+(f.y-him.y)*(f.y-him.y)+(f.z-mid)*(f.z-mid))); } return least; };
        double least=1.e9; const double keep=him.z; for(int i=0;i<60*24;i++) { him.z=std::max(keep,ReefTop(him.x,him.y)+.1); turn(day,1,2.5,0.,0.); least=std::min(least,gap()); } Must(least>.38+.18,"a fish touches him",least);
        turn(day,60*6,0.,0.,0.); int away=0; for(int i=0;i<s->n;i++) { const auto& f=s->fish[size_t(i)]; away+=std::hypot(f.x-h.x,f.y-h.y)>12. || f.fright>.1; } Must(away<=s->n/8,"it does not close behind him",away);
        // He hangs still in the ring, or beside the striped ones.
        if(k==int(Fin::Silver)) { him.x=s->mx; him.y=s->my; him.z=s->mz-.7; turn(day,60*12,0.,0.,0.); int round=0; double q0[8]={}; for(int i=0;i<s->n;i++) { const auto& f=s->fish[size_t(i)]; const double r=std::hypot(f.x-him.x,f.y-him.y); round+=r>1.5 && r<5.; q0[int((std::atan2(f.y-him.y,f.x-him.x)+3.1416)/6.2833*7.999)]++; } int sides=0; for(double v:q0) sides+=v>0.; Must(round>=s->n*8/10,"no ring round him",round); Must(sides==8,"the ring has a hole",sides); }
        if(k==int(Fin::Striped)) { him.x=h.x+6.; him.y=h.y; him.z=std::max(h.z+.5,ReefTop(him.x,him.y)+.1); him.z=std::min(him.z,-1.6); if(ReefTop(him.x,him.y)<-2.) { turn(day,60*14,0.,0.,0.); int come=0,eye=0; for(int i=0;i<s->n;i++) { const auto& f=s->fish[size_t(i)]; const double r=std::hypot(f.x-him.x,f.y-him.y); come+=r<3.4; eye+=std::cos(f.yaw-std::atan2(him.y-f.y,him.x-f.x))>.6; } Must(come>=s->n-2,"they do not come to look",come); Must(eye>=s->n-3,"they do not look at him",eye); } }
        // A night, and a boat that goes over it at full speed.
        him.x=h.x+20.; turn(dark,60*10,0.,0.,0.); him.x=h.x-40.; him.y=h.y+1.; him.z=-.5; him.half=1.2; him.wheels=true; turn(day,60*4,20.,0.,0.);
        const bool ok=w.low>-.02 && w.high<-.3 && w.fast<7.; Must(w.low>-.10,"a fish in the coral",w.low); Must(w.high<-.3,"a fish out of the water",w.high); Must(w.fast<7.,"a fish like a bullet",w.fast);
        printf("%-8s %7.0f %7.0f  %d fish round him, lowest %.2f over the coral, highest %.2f, fastest %.1f m/s, nearest %.2f; %.1f us a step, worst %.0f%s\n",Names[k],h.x,h.y,q.Count(),w.low,w.high,w.fast,least,w.cost/double(w.steps),w.worst,ok?"":"  <--");
        him.x=h.x+400.; turn(day,60*6,0.,0.,0.); for(const auto& a:q.all) if(a.on) Must(std::hypot(a.home.x-him.x,a.home.y-him.y)<70.,"a shoal that stays behind");
    }
    // Away from the reef there is nothing, and it costs nothing.
    { Shoals q; Hand him{0.,0.,10.,0.,0.,0.,.38,1.5,false}; const Hand a[1]={him}; const double b=Clock(); for(int i=0;i<6000;i++) q.Step(dt,day,a,0.,0.,10.,false); printf("on land: %.2f us a step\n",(Clock()-b)/6000.); Must(q.Count()==0,"fish on land"); }
    printf("VISSEN %s\n",bad?"FAIL":"OK"); return bad!=0;
}
