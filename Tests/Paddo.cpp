// The toadstools (IslandPaddo.h): the one that calls is always one he can reach, every song can be played to its end, alone and by two, and nothing shoots away.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include "../Source/Eiland/IslandPaddo.h"
#include <cstdio>
using namespace island;
static int wrong=0;
static void Check(bool ok,const char* what) { if(!ok) { wrong++; std::printf("  WRONG %s\n",what); } }
static int Row(Paddo& p) { int n=0; for(int i=0;i<HouseInside.softCount;i++) if(const Soft& s=HouseInside.softs[i]; s.kind==5 && n<Paddo::Many) { p.hats[n]={}; p.hats[n].x=s.x; p.hats[n].y=s.y; p.hats[n].top=s.top; n++; } return n; }
int main()
{
    Paddo row; Check(Row(row)==Paddo::Many,"eight of them in the garden");
    for(int k=0;k+1<Paddo::Many;k++) { const double d=std::hypot(row.hats[k+1].x-row.hats[k].x,row.hats[k+1].y-row.hats[k].y); Check(d>1.7 && d<2.9,"one jump apart"); }
    for(int s=0;s<Paddo::Songs;s++) for(int i=0;i<Paddo::Book(s).count;i++) Check(Paddo::Book(s).note[i]>=0 && Paddo::Book(s).note[i]<Paddo::Many && Paddo::Book(s).beat[i]>0.f,"a note that is there");
    // Four songs played by jumping on the one that calls, with a wrong one in between now and then.
    { Paddo p; Row(p); int right=0,start=0,done=0,sung=0,want=0; for(int s=0;s<Paddo::Songs;s++) want+=Paddo::Book(s).count;
      double worst=0.; int frames=0;
      while(p.played<Paddo::Songs && frames<60*240) {
          if(frames%50==0 && p.sing<0.) { const int k=p.Calls(); if(frames%350==0) p.Bounce((k+3)%8,0); p.Bounce(k,0); }
          p.Step({{0,p.hats[0].x+2.,p.hats[0].y,0.,0.}},1./60.); ++frames;
          for(const auto& e:p.events) { right+=e.what==Paddo::Event::Right; start+=e.what==Paddo::Event::Start; done+=e.what==Paddo::Event::Done; sung+=e.what==Paddo::Event::Sing; } p.events.clear();
          for(const auto& h:p.hats) { worst=std::max({worst,std::fabs(h.squash),std::fabs(h.tilt),h.up}); Check(std::isfinite(h.squash+h.tilt+h.up+h.yaw),"numbers"); }
      }
      Check(p.played==Paddo::Songs && start==Paddo::Songs && done==Paddo::Songs,"four songs to the end"); Check(right==want && sung==want,"every note once, and once sung back"); Check(worst<.27,"nothing shoots away");
      std::printf("  %d notes, four songs in %.0f s, moved at most %.2f\n",right,frames/60.,worst); }
    // Together: two within half a second on two different ones; not when one of them jumps twice.
    { Paddo p; Row(p); p.Step({},.05); p.Bounce(2,0); p.Step({},.05); p.Bounce(5,3); int t=0; for(const auto& e:p.events) t+=e.what==Paddo::Event::Together; Check(t==1,"together"); p.events.clear(); p.Bounce(6,3); t=0; for(const auto& e:p.events) t+=e.what==Paddo::Event::Together; Check(t==0,"one alone is not together"); }
    // The face turns to him, and walking into the stem is heard once, not sixty times.
    { Paddo p; Row(p); int t=0; for(int i=0;i<150;i++) { p.Step({{0,p.hats[3].x-.9,p.hats[3].y,p.hats[3].top-.6,2.}},1./60.); for(const auto& e:p.events) t+=e.what==Paddo::Event::Touch && e.k==3; p.events.clear(); } Check(t>=2 && t<=3,"it hums when he walks into it"); Check(std::fabs(std::remainder(p.hats[3].yaw-3.14159265,2.*3.14159265))<.1,"it looks at him"); }
    // In the real garden: he runs at each from the grass, jumps with the key held, and is thrown up.
    { Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); int thrown=0,tries=0;
      for(int k=0;k<Paddo::Many;k++) for(int turn=0;turn<12;turn++) {
          const double way=turn*.5235988; Pose p{}; p.x=HomeX+row.hats[k].x-1.9*std::cos(way); p.y=HomeY+row.hats[k].y-1.9*std::sin(way); p.yaw=way;
          bool open=true; for(const auto& h:row.hats) open&=std::hypot(HomeX+h.x-p.x,HomeY+h.y-p.y)>1.1;   // Not from under another hat.
          p.z=g.Floor(p.x,p.y,HomeZ+.4); open&=std::fabs(p.z-HomeZ)<.15 && !g.Obstructed(p.x,p.y,p.z+.1,.3,1.); if(!open) continue;
          g.fleet[Foot]=p; g.riding=-1; g.airborne=false; g.salto=0.; Pose& me=g.fleet[Foot]; tries++;
          const int was=g.bounced; bool hit=false; double high=0.,near=9.,most=0.;
          for(int i=0;i<240 && !hit;i++) { Control c; const double dx=HomeX+row.hats[k].x-me.x,dy=HomeY+row.hats[k].y-me.y,d=std::hypot(dx,dy); near=std::min(near,d); most=std::max(most,me.z-HomeZ); c.viewYaw=std::atan2(dy,dx); c.go=d>.15?1.:0.; c.jump=!g.airborne; c.up=1.; g.Step(c,1./60.); hit=g.bounced!=was && g.bouncedOn==5; }
          if(hit) for(int i=0;i<30;i++) { Control c; g.Step(c,1./60.); high=std::max(high,me.z-HomeZ-row.hats[k].top); }
          if(!hit || high<.8) std::printf("  hat %d from %3.0f degrees: hit %d, nearest %.2f, highest %.2f, thrown %.2f\n",k,way*57.3,int(hit),near,most,high);
          thrown+=hit && high>.8;
      }
      std::printf("  thrown up %d of %d times\n",thrown,tries); Check(tries>=40 && thrown>=tries*.9,"a jump from the grass lands on it"); }
    std::printf(wrong?"Paddo: %d WRONG\n":"Paddo: ok\n",wrong);
    return wrong?1:0;
}
