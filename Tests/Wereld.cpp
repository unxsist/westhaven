// The little world (IslandWereld.h): the train stays on its rails and comes round, the ships follow whoever walks past, stay in their water and greet.
#include "../Source/Eiland/IslandWereld.h"
#include <cstdio>
using namespace island;
static int wrong=0;
static void Check(bool ok,const char* what) { if(!ok) { wrong++; std::printf("  WRONG %s\n",what); } }
static bool Water(const Wereld& w) { for(const auto& s:w.ships) if(!(s.y>=WereldFrom+.89 && s.y<=WereldTo-.89 && std::isfinite(s.yaw+s.v+s.roll))) return false; return true; }
int main()
{
    // The rails: no jump, no kink, inside the window, and the two lanes free.
    { double turn=0.,least=99.; Wereld::Spot was=Wereld::On(0.); bool ok=true; for(double s=.05;s<WereldLong+.2;s+=.05) { const auto q=Wereld::On(s); ok=ok && std::hypot(q.x-was.x,q.y-was.y)<.08 && q.x>51.3 && q.x<55.9 && q.y>WereldFrom && q.y<WereldTo; turn=std::max(turn,std::fabs(std::remainder(q.yaw-was.yaw,2.*Wereld::Pi))); least=std::min(least,q.x); was=q; }
      Check(ok,"the rails go round without a gap"); Check(turn<.09,"no kink"); Check(least-WereldLane[1]>.25,"the ships stay clear of the bridge"); std::printf("  %.1f m of rails, steepest turn %.3f per 5 cm, nearest pier %.2f m from the second ship\n",WereldLong,turn,least-WereldLane[1]); }
    // Nobody there: everything goes round for ten minutes.
    { Wereld w; bool ok=true; int in=0,out=0; for(int i=0;i<36000;i++) { w.Step({},1./60.); ok=ok && Water(w); for(const auto& e:w.events) { in+=e.what==Wereld::Event::InHill; out+=e.what==Wereld::Event::OutHill; } w.events.clear(); } Check(ok,"alone, in the water"); Check(in>5 && std::abs(in-out)<=2,"in and out of the mountains"); std::printf("  ten minutes: %d times into a mountain\n",in); }
    // He walks to the south, stops, walks a little back (she goes astern), and all the way back (she turns round).
    for(double fps:{60.,15.}) { Wereld w; const double dt=1./fps; double y=WereldFrom+1.,late=0.; bool ok=true; double yaw0=0.,yaw1=0.,yaw2=0.;
      const auto Go=[&](double to,double v,double rest) { const double d=to>y?1.:-1.; while((to-y)*d>0.) { y+=d*v*dt; w.Step({{0,48.,y}},dt); ok=ok && Water(w); late=std::max(late,std::fabs(w.ships[0].y-y)); } for(double t=0.;t<rest;t+=dt) { w.Step({{0,48.,y}},dt); ok=ok && Water(w); } };
      for(double t=0.;t<12.;t+=dt) w.Step({{0,48.,y}},dt);
      Go(WereldFrom+22.,3.4,2.5); yaw0=w.ships[0].yaw; Check(std::fabs(w.ships[0].y-y)<.1,"she lies before him"); Go(WereldFrom+21.,2.,2.); yaw1=w.ships[0].yaw; Go(WereldFrom+4.,3.4,3.); yaw2=w.ships[0].yaw;
      Check(ok,"in the water with him"); Check(late<4.,"she keeps up with him"); Check(std::fabs(yaw0-Wereld::Pi*.5)<.05 && std::fabs(yaw1-Wereld::Pi*.5)<.05,"bow to the south, and astern for a little way back"); Check(std::fabs(yaw2+Wereld::Pi*.5)<.05,"turned round"); std::printf("  %2.0f a second: at most %.2f m behind him\n",fps,late); }
    // Two of them: side by side they greet once, and nobody turns through the other.
    { Wereld w; int greet=0; bool ok=true; for(int i=0;i<60*40;i++) { const double t=i/60.; w.Step({{0,48.,WereldFrom+20.+3.*std::sin(std::min(t,22.)*.5)},{5,47.,WereldFrom+17.2}},1./60.); ok=ok && Water(w); const bool turning=std::fabs(std::fabs(w.ships[0].yaw)-Wereld::Pi*.5)>.05 || std::fabs(std::fabs(w.ships[1].yaw)-Wereld::Pi*.5)>.05; if(t>8. && turning && std::fabs(w.ships[0].y-w.ships[1].y)<.7) ok=false; for(const auto& e:w.events) greet+=e.what==Wereld::Event::Greet; w.events.clear(); } Check(ok,"two ships beside each other"); Check(greet>=1 && greet<=2,"they greet, not over and over"); }
    // He knocks.
    { Wereld w; w.Press(0,WereldFire[1]); int a=0,b=0,c=0; for(const auto& e:w.events) { a+=e.what==Wereld::Event::Toot; b+=e.what==Wereld::Event::Whistle; c+=e.what==Wereld::Event::Fire; } Check(a==1 && b==1 && c==1,"the ship, the train and the volcano answer"); w.events.clear(); w.Press(0,WereldFrom+2.); c=0; for(const auto& e:w.events) c+=e.what!=Wereld::Event::Toot; Check(c==0,"and not all of it again at once"); }
    std::printf(wrong?"Wereld: %d WRONG\n":"Wereld: ok\n",wrong);
    return wrong?1:0;
}
