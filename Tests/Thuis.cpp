// His own house: what it remembers, the train, the oven, the keys and the book that opens the secret room.
#include "IslandSim.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include "IslandThuisRules.h"
#include <cmath>
#include <cstdio>

using namespace island;
static int bad=0;
#define CHECK(What) do { if(!(What)) { std::printf("FAILED %s:%d %s\n",__FILE__,__LINE__,#What); bad++; } } while(0)

static void Walk(Game& g,Thuis& t,double yaw,double seconds)
{
    g.fleet[Foot].yaw=yaw;
    for(double s=0.;s<seconds;s+=1./60.) { Control c; c.go=1.; c.viewYaw=yaw; g.Step(c,1./60.); t.Door(g,1./60.); }
}
static double South(const Game& g) { return g.fleet[Foot].y-HomeY; }

int main()
{
    // The save takes everything, and gives back what it was.
    { Thuis t; t.been=0x0a000f1u; t.cakes=17; Thuis u; u.Load(t.Save()); CHECK(u.been==t.been && u.cakes==17);
      for(const char* s:{"","zzz",",,,","ffffffffffffffff,-4","1;2;3","-1,999999999999"}) { u.Load(s); CHECK(u.cakes>=0 && u.cakes<=99999 && u.been<(1u<<TripCount)); } }
    // The train: no jumps, and it looks where it goes.
    { double x0,y0,a0; Thuis::Rail(0.,x0,y0,a0); double worst=0.,bend=0.;
      for(double s=.01;s<=Thuis::Around()+.005;s+=.01) { double x,y,a; Thuis::Rail(s,x,y,a); worst=std::fmax(worst,std::abs(std::hypot(x-x0,y-y0)-.01));
          bend=std::fmax(bend,std::abs(std::remainder(std::atan2(y-y0,x-x0)-a,2.*3.14159265))); x0=x; y0=y; }
      std::printf("train: %.2f m round, step off by %.5f, looks off by %.3f\n",Thuis::Around(),worst,bend); CHECK(worst<.0005 && bend<.02); }
    { Thuis t; for(int i=0;i<600;i++) t.Roll(1./60.,true); CHECK(std::abs(t.pace-.8)<.01); t.Toot(); for(int i=0;i<200;i++) t.Roll(1./60.,true); CHECK(t.pace>1.9); for(int i=0;i<1200;i++) t.Roll(1./60.,false); CHECK(t.pace<.01); }
    // The oven: one cake for one press, never two at a time.
    { Thuis t; CHECK(t.Bake()); int landed=0; for(int i=0;i<900;i++) { CHECK(t.baking<0. || !t.Bake()); if(t.Bakes(1./60.)) landed++; if(i>600) break; } CHECK(landed==1 && t.cakes==1 && t.baking<0. && t.Stand()==0);
      for(int k=0;k<7;k++) { CHECK(t.Bake()); CHECK(t.recipe==(k+1)%5); while(t.baking>=0.) t.Bakes(.05); } CHECK(t.cakes==8 && t.Stand()==2); }
    // The keys lie side by side.
    { CHECK(Thuis::Key(-21.4,0.,0.)==0 && Thuis::Key(-15.7,1.,0.)==7 && Thuis::Key(-15.5,0.,0.)<0 && Thuis::Key(-21.6,0.,0.)<0 && Thuis::Key(-20.,2.1,0.)<0 && Thuis::Key(-20.,0.,1.)<0); CHECK(std::abs(Thuis::Note(7)-2.)<1.e-9); }
    // The book: shut he does not get in, opened he does, and from inside he always gets out.
    { Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Thuis t; Pose& me=g.fleet[Foot];
      me.x=HomeX-9.2; me.y=HomeY-5.; me.z=HomeZ+5.; me.speed=0.;
      Walk(g,t,-3.14159265/2.,3.); std::printf("shut: he stands at %.2f\n",South(g)); CHECK(South(g)>-6.8 && South(g)<-6.);
      t.Pull(); Walk(g,t,-3.14159265/2.,2.4); std::printf("open: he stands at %.2f\n",South(g)); CHECK(South(g)<-9.);
      for(int i=0;i<900;i++) { Control c; g.Step(c,1./60.); t.Door(g,1./60.); } CHECK(!t.Open());
      Walk(g,t,3.14159265/2.,4.); std::printf("out again: %.2f\n",South(g)); CHECK(South(g)>-6.7);
      me.x=HomeX-9.2; me.y=HomeY-7.3; me.z=HomeZ+5.; t.open=0.; for(int i=0;i<30;i++) { Control c; g.Step(c,1./60.); t.Door(g,1./60.); } CHECK(South(g)>-6.8); }
    // Trampoline, beds, sofas, poufs: with the key held higher every time up to what each can give, by itself down to rest on top of it.
    { Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; double best[5]={0.,0.,0.,0.,0.}; int seen[5]={0,0,0,0,0},flips=0;
      for(const auto& b:g.bouncies) {
          me=Pose{}; me.x=b.x; me.y=b.y; me.z=b.top; g.airborne=g.swim=false; ++seen[b.kind]; double high=0.; const int before=g.bounced; double was=0.;
          for(int i=0;i<60*14;i++) { Control c; c.up=1.; c.jump=i==0; g.Step(c,1./60.); high=std::fmax(high,me.z-b.top); if(was<=0. && g.salto>0.) ++flips; was=g.salto; }
          CHECK(g.bounced-before>5); CHECK(std::hypot(me.x-b.x,me.y-b.y)<.3); best[b.kind]=std::fmax(best[b.kind],high);
          if(!(high<6.2 && high>1.2)) { std::printf("  soft at %.1f %.1f kind %d: %.2f m\n",b.x-HomeX,b.y-HomeY,b.kind,high); CHECK(false); }
          for(int i=0;i<60*9;i++) g.Step({},1./60.);
          CHECK(!g.airborne && std::abs(me.z-b.top)<.02);
      }
      std::printf("bounces: trampoline %.2f m (%d somersaults), bed %.2f, sofa %.2f, pouf %.2f, ball pit %.2f; %d %d %d %d %d of them\n",best[0],flips,best[1],best[2],best[3],best[4],seen[0],seen[1],seen[2],seen[3],seen[4]);
      CHECK(best[0]>4.4 && best[1]<2.6 && seen[0]==1 && seen[1]>=2 && seen[2]>=6 && seen[3]>=5 && seen[4]==1); }
    // A photograph for every place, once.
    { Game g; Thuis t; g.SetActiveForTest(Foot); int n=0; for(int i=0;i<TripCount;i++) { const Pose at=Trip(i).start; g.fleet[Foot].x=at.x; g.fleet[Foot].y=at.y; for(int k=0;k<9;k++) if(t.Visit(g)>=0) n++; CHECK(t.Visit(g)<0); }
      std::printf("photographs: %d of %d\n",n,TripCount); CHECK(n==TripCount && t.been==(1u<<TripCount)-1u); }
    std::puts(bad?"THUIS FAILED":"Thuis ok");
    return bad?1:0;
}
