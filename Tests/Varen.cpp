// He sails along: aboard at the lobby, casting off, walking about while she turns, overboard and up again on a line, away with the helicopter and
// back on the round deck, a parachute on the pool deck, and ashore at the end.
#include "IslandInner.h"
#include "IslandSim.h"
#include "IslandInside.h"
#include "IslandShip.inl"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <vector>
using namespace island;
namespace island { namespace reis { extern double (*Bottom)(double,double); } }
static int bad=0;
static void Say(bool ok,const char* what) { std::printf("  %s %s\n",ok?"ok   ":"WRONG",what); if(!ok) ++bad; }
static void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; me=Pose{}; me.x=LinerX+x; me.y=LinerY+y; me.z=z; me.yaw=yaw; g.airborne=g.swim=false; }
static void Laat(Game& g,double seconds,Control c={}) { for(double t=0.;t<seconds;t+=1./60.) { g.Step(c,1./60.); c.use=c.jump=false; } }
static void Tell(const Game& g,const char* what) { const Pose& p=g.fleet[g.active]; const Pose r=g.Real(); std::printf("%-34s part %d s %.0f, %s, on her %.1f %.1f %.2f, in the world %.0f %.0f %.1f swim %d air %d ride %d\n",what,g.voyage.stage,g.voyage.s,g.aboard?"aboard":"not aboard",p.x-LinerX,p.y-LinerY,p.z,r.x,r.y,r.z,g.swim,g.airborne,int(g.active)); }
// Over the rail where nothing sticks out below him.
static void Over(Game& g) { Pose& me=g.fleet[Foot]; me.x=LinerX-26.5; me.yaw=inner::Tau*.5; for(double y=LinerY+30.;y<LinerY+110.;y+=2.) if(g.Floor(me.x,y,43.5)<0.) { me.y=y; break; } g.airborne=true; }
static void Leave(Game& g) { g.voyage.Cast(); for(int i=0;i<60*30 && g.voyage.stage!=Voyage::Ahead && g.voyage.stage!=Voyage::Astern;i++) g.Step({},1./60.); }
int main(int n,char** v)
{
    const int only=n>1?std::atoi(v[1]):0;
    if(!only || only==1) {
        Game g; g.Furnish(ShipInside); Put(g,20.5,-19.,9.,inner::Tau*.5); g.Step({},1./60.);
        Say(g.nook>=0 && !std::strcmp(g.spots[size_t(g.nook)].id,"entree"),"in the lobby is something to do");
        Control c; c.use=true; g.Step(c,1./60.); Say(g.voyage.stage==Voyage::Casting,"E lets her cast off");
        Laat(g,12.); Tell(g,"off"); Say(g.aboard && g.voyage.Away(),"he is aboard"); Say(std::abs(g.fleet[Foot].z-9.)<.05,"he stands where he stood");
        // the doors to the quay are shut
        Control w; w.viewYaw=0.; w.go=1.; g.fleet[Foot].yaw=0.; Laat(g,3.,w); Tell(g,"walks to the door"); Say(g.fleet[Foot].x<LinerX+24. && g.aboard && g.fleet[Foot].z>8.9,"he cannot step out where the quay was");
        // round the promenade while she turns
        double low=99.; for(double a=0.;a<60.;a+=1./60.) { Control k; k.go=1.; k.steer=std::sin(a*.4); g.Step(k,1./60.); low=std::min(low,g.fleet[Foot].z); } Tell(g,"a minute on foot"); Say(g.aboard && low>2.9,"a minute of walking about keeps him on board");
        // steering
        Put(g,0.,-134.7,37.5,-inner::Tau*.25); g.Step({},1./60.); Control e; e.use=true; g.Step(e,1./60.); Say(g.helming,"E at the wheel: he steers");
        while(g.voyage.stage!=Voyage::Ahead || g.voyage.s<900.) { Control h; h.go=1.; g.Step(h,1./60.); }
        const double before=g.voyage.side; Control r; r.steer=1.; r.go=1.; Laat(g,14.,r); Tell(g,"14 s to starboard"); std::printf("     speed %.1f m/s, aside %.1f -> %.1f m\n",g.voyage.speed,before,g.voyage.side); Say(g.voyage.side>before+15.,"the wheel does something");
        Say(g.helming,"he still holds the wheel"); Control q; q.use=true; g.Step(q,1./60.); g.Step({},1./60.); Say(!g.helming,"E again: he lets go");
        // home, at full speed
        g.voyage.wish=1.; double t=0.; for(;t<900. && g.voyage.stage!=Voyage::Moored;t+=1./60.) g.Step({},1./60.);
        Tell(g,"home"); std::printf("     after %.1f minutes\n",t/60.); Say(!g.aboard && g.voyage.stage==Voyage::Moored && g.berth.deep==0,"moored, and everything back in its place");
        Put(g,20.5,-19.,9.,0.); Control o; o.go=1.; o.viewYaw=0.; Laat(g,3.,o); Tell(g,"and out"); Say(g.fleet[Foot].x>LinerX+25. && g.fleet[Foot].z>8.,"the way to the quay is open again");
    }
    if(!only || only==2) {
        Game g; g.Furnish(ShipInside); Put(g,-20.5,-18.,43.,inner::Tau*.5); Leave(g); while(g.voyage.stage!=Voyage::Ahead || g.voyage.s<700.) g.Step({},1./60.);
        Tell(g,"at the rail"); Over(g); for(int i=0;i<600 && g.aboard;i++) g.Step({},1./60.); Tell(g,"overboard"); Say(!g.aboard,"he falls into the real sea");
        for(int i=0;i<900 && !g.swim;i++) g.Step({},1./60.);
        const Pose at=g.fleet[Foot]; Laat(g,1.); Tell(g,"three seconds later"); Say(g.swim && g.fleet[Foot].z<1.,"he swims"); Say(std::hypot(g.fleet[Foot].x-at.x,g.fleet[Foot].y-at.y)<20.,"she does not drag him along"); Say(!g.voyage.Hits(g.fleet[Foot].x,g.fleet[Foot].y,.3),"he is not in her hull");
        Say(g.Hail(),"she can take him up"); Control e; e.use=true; g.Step(e,1./60.); Tell(g,"on the line"); double most=0.; Pose last=g.Real(); for(int i=0;i<600;i++) { g.Step({},1./60.); const Pose now=g.Real(); most=std::max(most,std::sqrt((now.x-last.x)*(now.x-last.x)+(now.y-last.y)*(now.y-last.y)+(now.z-last.z)*(now.z-last.z))*60.); last=now; }
        Tell(g,"up"); std::printf("     at most %.0f m/s on the line\n",most); Say(g.aboard && std::abs(g.fleet[Foot].z-43.)<.2 && !g.swim,"he stands on the pool deck"); Say(most<70.,"no jump");
        // left alone in the sea, far away: nothing happens to him
        Over(g);
        for(int i=0;i<600 && g.aboard;i++) g.Step({},1./60.);
        Laat(g,40.); Tell(g,"40 s later"); Say(!g.aboard && g.swim,"he may stay in the sea"); Say(!g.Hail(),"she is too far off by then");
        for(double t=0.;t<900. && g.voyage.stage!=Voyage::Moored;t+=1./60.) g.Step({},1./60.);
        Say(g.voyage.stage==Voyage::Moored && g.berth.deep==0,"she comes home without him");
    }
    if(!only || only==3) {
        Game g; g.Furnish(ShipInside); for(int i=Parked;i<VehicleCount;i++) g.fleet[i]=g.base[i];
        const Vehicle chopper=Vehicle(Parked+66); Put(g,0.,-150.,21.,0.); Leave(g); while(g.voyage.stage!=Voyage::Ahead || g.voyage.s<700.) g.Step({},1./60.);
        g.SetActiveForTest(chopper); Tell(g,"in the helicopter"); Say(g.aboard,"aboard");
        Control up; up.up=1.; for(int i=0;i<60*20 && g.aboard;i++) g.Step(up,1./60.); Tell(g,"taken off"); Say(!g.aboard && g.fleet[chopper].z>25.,"he flies in the world");
        Laat(g,6.,up); Tell(g,"6 s later");
        // and back: high over the bow, and only let down. Her deck draws him along.
        { Pose p; p.x=LinerX+12.; p.y=LinerY-152.; p.z=52.; p=g.Out(p); Pose& he=g.fleet[chopper]; he.x=p.x; he.y=p.y; he.z=p.z; he.speed=0.; }
        Control down; down.up=-1.; for(double t=0.;t<4. && !g.aboard;t+=1./60.) g.Step(down,1./60.);
        Tell(g,"over the round deck"); Say(g.aboard,"back on board"); Laat(g,8.,down); Tell(g,"down"); Say(g.aboard && g.active==chopper && std::abs(g.fleet[chopper].z-21.)<1.5,"it stands on her deck");
        // a plane against her funnels in the open sea: a bang, and he hangs from his parachute
        { g.SetActiveForTest(Aircraft); Pose p; p.x=LinerX; p.y=LinerY-175.; p.z=60.; p.yaw=inner::Tau*.25; p=g.Out(p); g.aboard=false; g.Deepen(1); Pose& he=g.fleet[Aircraft]; he=p; he.speed=50.; g.airborne=true; bool bang=false;
          for(int i=0;i<60*12 && !bang;i++) { g.Step({},1./60.); bang=g.active==Foot; } Tell(g,"flown into her"); Say(bang && g.airborne,"she is solid in the air as well"); }
        // a parachute
        Put(g,0.,0.,0.); g.aboard=false; g.Deepen(1); Pose j; j.x=LinerX-14.; j.y=LinerY+40.; j.z=90.; j=g.Out(j); g.fleet[Foot]=j; g.airborne=true; g.chute=true; for(int i=0;i<60*40 && g.airborne;i++) { Pose q; q.x=LinerX-14.; q.y=LinerY+40.; q.z=80.; const Pose w=g.Out(q); if(!g.aboard) { g.fleet[Foot].x=w.x; g.fleet[Foot].y=w.y; } g.Step({},1./60.); }
        Tell(g,"with a parachute"); Say(g.aboard && g.fleet[Foot].z>20.,"he lands on her");
        // a boat in her way
    }
    if(!only || only==4) {
        Game g; g.Furnish(ShipInside); Put(g,40.,-60.,3.03); Leave(g); Tell(g,"on the quay as she leaves"); Say(!g.aboard && g.fleet[Foot].z>2.9,"he stays on the quay");
        while(g.voyage.stage!=Voyage::Ahead || g.voyage.s<1500.) g.Step({},1./60.);
        const auto& c=TheSeaWay(); const auto spot=SeaWay::On(c.ahead,g.voyage.s+420.); g.SetActiveForTest(Launch); Pose& b=g.fleet[Launch]; b=Pose{}; b.x=spot.x; b.y=spot.y; b.z=.12; b.yaw=1.; double in=0.,most=0.; Pose was=b;
        for(int i=0;i<60*70;i++) { g.Step({},1./60.); double x=b.x,y=b.y,z=0.; g.voyage.In(x,y,z); if(Voyage::Round(x,y,-1.5)) in+=1./60.; most=std::max(most,std::hypot(b.x-was.x,b.y-was.y)*60.); was=b; }
        Tell(g,"a boat in her way"); std::printf("     inside her line %.2f s, pushed at %.1f m/s at most\n",in,most); Say(in<2.5,"she pushes him aside");
    }
    std::printf(bad?"Varen: %d wrong\n":"Varen ok\n",bad);
    return bad?1:0;
}
