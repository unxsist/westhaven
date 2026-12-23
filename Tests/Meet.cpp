// The measuring giraffe (IslandMeet.h): a jump in the real hall is measured, a lower one never takes the bird down, two together reach her nose, one alone does not.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include "../Source/Eiland/IslandMeet.h"
#include <cstdio>
#include <cstring>
using namespace island;
static int wrong=0;
static void Check(bool ok,const char* what) { if(!ok) { wrong++; std::printf("  WRONG %s\n",what); } }
static double Arc(double t) { return t<0. || t>.8625?0.:6.9*t-8.*t*t; }
int main()
{
    bool nook=false; for(int i=0;i<HouseInside.nookCount;i++) nook=nook || !std::strcmp(HouseInside.nooks[i].id,"giraf"); Check(nook,"there is a spot before the giraffe");
    // One alone, at 60 and at 9 pictures a second.
    for(double fps:{60.,20.,9.}) { Meetlat m; int kiss=0,higher=0; for(double t=0.;t<8.;t+=1./fps) { m.Step({{0,Meetlat::X,Meetlat::Y-.8,Arc(std::fmod(t,1.6)-.3)}},1./fps); for(const auto& e:m.events) { kiss+=e.what==Meetlat::Event::Kiss; higher+=e.what==Meetlat::Event::Higher; } m.events.clear(); }
      Check(kiss==0 && higher>=1 && m.sides[0].best>2.55 && m.sides[0].best<2.8,"alone he is measured, and does not reach her nose"); Check(std::fabs(m.sides[0].at-m.sides[0].best)<.03,"his bird sits there"); Check(m.sides[1].best==1.6,"the other bird stays"); std::printf("  %2.0f a second: %.2f m\n",fps,m.sides[0].best); }
    // Two at (nearly) the same moment.
    { Meetlat m; int kiss=0,both=0; for(double t=0.;t<4.;t+=1./60.) { m.Step({{0,Meetlat::X-.4,Meetlat::Y-.8,Arc(t-1.)},{7,Meetlat::X+.4,Meetlat::Y-.9,Arc(t-1.25)}},1./60.); for(const auto& e:m.events) { kiss+=e.what==Meetlat::Event::Kiss; both+=e.what==Meetlat::Event::Together; } m.events.clear(); }
      Check(kiss==1 && both==1,"together they get one kiss"); Check(m.sides[0].best>Meetlat::Nose && m.sides[1].best>Meetlat::Nose,"both birds are up there"); }
    { Meetlat m; int both=0; for(double t=0.;t<5.;t+=1./60.) { m.Step({{0,Meetlat::X-.4,Meetlat::Y-.8,Arc(t-1.)},{7,Meetlat::X+.4,Meetlat::Y-.9,Arc(t-2.6)}},1./60.); for(const auto& e:m.events) both+=e.what==Meetlat::Event::Together; m.events.clear(); } Check(both==0,"after each other is not together"); }
    // He himself in his own hall.
    { Game g; g.Furnish(HouseInside); g.active=Foot; g.riding=-1; g.airborne=false; Pose& me=g.fleet[Foot]; me=Pose{}; me.x=HomeX+Meetlat::X; me.y=HomeY+Meetlat::Y-.85; me.yaw=1.5707963; me.z=HomeZ+.01; for(int i=0;i<20;i++) g.Step(Control{},1./60.); std::printf("  he stands %.3f above the floor of the hall\n",me.z-HomeZ); Check(std::fabs(me.z-HomeZ)<.05,"he stands on the floor of the hall");
      Meetlat m; int n=0; for(int i=0;i<240;i++) { Control c; c.viewYaw=1.5707963; c.jump=i==30; g.Step(c,1./60.); m.Step({{0,me.x-HomeX,me.y-HomeY,me.z-HomeZ}},1./60.); for(const auto& e:m.events) n+=e.what==Meetlat::Event::Higher; m.events.clear(); }
      Check(n==1 && m.sides[0].best>2.5,"his own jump is measured"); std::printf("  in the hall: %.2f m\n",m.sides[0].best); }
    std::printf(wrong?"Meet: %d WRONG\n":"Meet: ok\n",wrong);
    return wrong?1:0;
}
