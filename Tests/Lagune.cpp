// The village on piles in the lagoon (IslandLagune.h), engine-free and with the game's own rules: he walks from the beach over every jetty to every house, up the
// diving tower, jumps from each board, gets his three cards, swims to a jetty and is out of the water again. Exit code 1 when anything does not work.
#include "IslandSim.h"
#include "IslandLagune.h"
#include "WijkMuren.h"
#include <cmath>
#include <cstdio>
#include <vector>
using namespace island;
static int bad=0; static constexpr double Pi_=3.14159265358979;
static void Check(bool ok,const char* what,double a=0.,double b=0.) { std::printf("%s  %s (%.2f, %.2f)\n",ok?"PASS":"FAIL",what,a,b); bad+=!ok; }
static Control To(const Game& g,double x,double y,double gas=1.) { Control c; c.go=gas; c.viewYaw=std::atan2(y-g.Player().y,x-g.Player().x); return c; }
static void Put(Game& g,double x,double y,double z,double yaw=0.) { Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.SetActiveForTest(); }
// Walks to a place; the seconds it took, or -1.
static double Walk(Game& g,double x,double y,double near=.8,double most=90.) {
    for(double t=0.;t<most;t+=1./60.) { if(std::hypot(g.Player().x-x,g.Player().y-y)<near) return t; g.Step(To(g,x,y),1./60.); }
    return -1.;
}
int main() {
    Game g; lagune::Build(g); wijkmuren::Lay(g,2360.,2560.,2600.,2820.,{{"SM_StadDuiktoren",lagune::TowerX,lagune::TowerY,-90.}});
    // ---- The place: water under the village, sand under the ramp.
    { double least=99.,most=-99.; for(size_t j=0;j<lagune::Jetties().size();j++) for(const Waypoint& q:lagune::Jetties()[j].line) { const double h=Terrain(q.x,q.y); if(j) { least=std::min(least,-h); } most=std::max(most,h-q.z); }
      Check(most<.02,"the ground nowhere comes through the boards",most); Check(least>.35,"there is water under the village, metres at least",least); }
    { double least=99.; for(const lagune::House& h:lagune::Houses()) for(double v=0.;v>-11.;v-=1.) for(double u=-5.;u<=5.;u+=1.) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),x=h.x+oy*u+ox*v,y=h.y-ox*u+oy*v; least=std::min(least,h.z-Terrain(x,y)); }
      Check(least>.3,"no house touches the bottom of its floor",least); }
    { double least=99.; for(double x=-5.;x<=1.5;x+=.5) for(double y=5.;y<=9.5;y+=.5) least=std::min(least,-Terrain(lagune::TowerX+x,lagune::TowerY+y)); for(double y=-5.;y<=-2.;y+=.5) for(double x=-9.;x<=-4.5;x+=.5) least=std::min(least,-Terrain(lagune::TowerX+x,lagune::TowerY+y));
      Check(least>1.5,"deep enough to dive, metres",least); }
    // No two houses in each other, and none on a jetty of another branch.
    { int hit=0; const auto& H=lagune::Houses(); const auto in=[](const lagune::House& h,double x,double y) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),dx=x-h.x,dy=y-h.y,u=dx*oy-dy*ox,v=dx*ox+dy*oy; return std::abs(u)<5.6 && v<-.05 && v>-11.; };
      for(size_t a=0;a<H.size();a++) { for(size_t b=0;b<H.size();b++) if(a!=b) for(double v=0.;v>-11.;v-=.5) for(double u=-5.5;u<=5.5;u+=.5) { const double ox=std::cos(H[b].yaw),oy=std::sin(H[b].yaw); if(in(H[a],H[b].x+oy*u+ox*v,H[b].y-ox*u+oy*v)) { std::printf("  house %zu in %zu\n",b,a); hit++; v=-99.; break; } }
        for(const auto& j:lagune::Jetties()) for(const Waypoint& q:j.line) if(in(H[a],q.x,q.y)) { std::printf("  jetty through house %zu at %.1f %.1f\n",a,q.x,q.y); hit++; break; } }
      Check(!hit,"the houses stand free",hit); }
    // ---- On foot from the beach to every end and every door.
    const Waypoint shore=lagune::Jetties()[0].line.front();
    Put(g,shore.x,shore.y-3.,Terrain(shore.x,shore.y-3.));
    for(size_t j=0;j<lagune::Jetties().size();j++) {
        const auto& l=lagune::Jetties()[j].line; bool ok=true; double lowest=99.; if(j) ok=Walk(g,l.front().x,l.front().y,1.2)>=0.;
        for(size_t k=0;k<l.size() && ok;k+=6) { ok=Walk(g,l[k].x,l[k].y,.7,12.)>=0.; if(k>14) lowest=std::min(lowest,g.Player().z); }
        Check(ok && lowest>lagune::Deck-.25,"he walks over this jetty to its end, and never lower than",double(j),lowest);
        if(!ok) std::printf("  he stands at %.1f %.1f %.1f\n",g.Player().x,g.Player().y,g.Player().z);
        for(size_t k=l.size();k-- && ok;) if(k%6==0) ok=Walk(g,l[k].x,l[k].y,.8,12.)>=0.;
        if(!j) for(size_t k=0;k<l.size() && ok;k+=6) ok=Walk(g,l[k].x,l[k].y,.8,12.)>=0.;      // the way from the beach is not straight
        ok=ok && Walk(g,lagune::PlazaX,lagune::PlazaY,1.6)>=0. && g.Player().z>lagune::Deck-.1; Check(ok,"and back to the round deck",double(j),g.Player().z);
    }
    for(size_t h=0;h<lagune::Houses().size();h++) {
        const lagune::House& H=lagune::Houses()[h]; const double x=H.x+std::cos(H.yaw)*.9,y=H.y+std::sin(H.yaw)*.9;
        const double z=g.Floor(x,y,lagune::Deck+.4); if(std::abs(z-lagune::Deck)>.02 || g.Obstructed(x,y,z+.05,.3)) Check(false,"there is room before the door of house",double(h),z);
    }
    // ---- Up the tower.
    const double X=lagune::TowerX,Y=lagune::TowerY,D=lagune::Deck;
    { Put(g,X,Y-4.,D); bool ok=Walk(g,X-2.45,Y-3.5,.35,20.)>=0. && Walk(g,X-2.45,Y+3.2,.5,20.)>=0.; Check(ok && std::abs(g.Player().z-D-3.)<.1,"up the first stairs to three metres",g.Player().z-D);
      ok=ok && Walk(g,X+2.45,Y+3.2,.4,20.)>=0. && Walk(g,X+2.45,Y-4.,.5,20.)>=0.; Check(ok && std::abs(g.Player().z-D-6.)<.1,"and up the second to six",g.Player().z-D); }
    // ---- Into the water from each of the boards: walking off, with a run, and after three jumps on the end of it.
    struct Leap { double x,y,z,yaw; const char* name; }; const Leap leaps[]={{X+1.5,Y+3.6,D+3.,Pi_*.5,"blue board"},{X-1.5,Y+3.6,D+3.,Pi_*.5,"pink board"},{X-2.4,Y-4.,D+6.,Pi_,"green board, six metres"}};
    lagune::Jury jury; std::vector<lagune::Event> out; int cards=0,least=99,most=0,dives=0,together=0;
    const auto judge=[&](Game& w,double seconds,const Control& c) { for(double t=0.;t<seconds;t+=1./60.) { w.Step(c,1./60.); const Pose& p=w.Player(); const lagune::Swimmer me{p.x,p.y,p.z,w.salto>0.,0}; out.clear(); jury.Step(1./60.,std::span<const lagune::Swimmer>(&me,1),out); for(const auto& e:out) { if(e.what==lagune::Says::Card) { cards++; least=std::min(least,e.points); most=std::max(most,e.points); } dives+=e.what==lagune::Says::Splash; } } };
    for(const Leap& l:leaps) for(int way=0;way<2;way++) {
        Put(g,l.x,l.y,l.z,l.yaw); const int before=dives; Control c; c.go=1.; c.viewYaw=l.yaw; c.boost=way==1;
        double high=0.,t=0.; for(;t<14. && !g.Swimming();t+=1./60.) { judge(g,1./60.,c); high=std::max(high,g.Player().z); }
        judge(g,3.,{}); Check(g.Swimming() && dives==before+1,l.name,t,high); if(!g.Swimming()) std::printf("  he is at %.1f %.1f %.1f\n",g.Player().x,g.Player().y,g.Player().z);
    }
    for(const Leap& l:leaps) {      // bouncing: he stands on the end and holds the key
        const double ex=l.yaw>2.?X-4.6:l.x,ey=l.yaw>2.?Y-4.:Y+5.5; Put(g,ex,ey,l.z+.17,l.yaw); const int before=dives; double high=0.; Control up; up.up=1.; up.viewYaw=l.yaw;
        up.jump=true; judge(g,1./60.,up); up.jump=false; for(double t=0.;t<9.;t+=1./60.) { judge(g,1./60.,up); high=std::max(high,g.Player().z); } Control go=up; go.go=1.; for(double t=0.;t<6. && !g.Swimming();t+=1./60.) judge(g,1./60.,go);
        judge(g,3.,{}); Check(high>l.z+1.6 && dives==before+1,"he bounces on the end, metres above the board, and dives",high-l.z,double(dives-before));
    }
    Check(cards>=3*dives-4 && least>=6 && most==10,"three cards for every dive, from six to ten",cards,most);
    // ---- Two at once: ten points from everybody.
    { lagune::Jury two; std::vector<lagune::Event> e; for(int k=0;k<200;k++) { const double t=k/60.,z1=D+3.-9.*std::max(0.,t-.5)*std::max(0.,t-.5),z2=D+3.-9.*std::max(0.,t-.9)*std::max(0.,t-.9); const lagune::Swimmer s[2]={{X+1.5,Y+7.,std::max(z1,-.8),false,0},{X-1.5,Y+7.,std::max(z2,-.8),false,1}}; e.clear(); two.Step(1./60.,s,e); for(const auto& q:e) { together+=q.what==lagune::Says::Together; if(q.what==lagune::Says::Card && q.points!=10) together=-99; } } Check(together==1,"two together: once, and all tens",together); }
    // ---- And out of the water again, by himself, from all round the village.
    { int tries=0,out_=0; double longest=0.; for(double x=lagune::PlazaX-80.;x<=lagune::PlazaX+84.;x+=11.) for(double y=lagune::PlazaY-26.;y<=lagune::PlazaY+62.;y+=11.) { if(Terrain(x,y)>-.7 || lagune::Taken(x,y,1.)) continue; ++tries; Put(g,x,y,-.6);
        // To the nearest boards, straight on.
        double bx=0.,by=0.,near=1e9; for(const auto& j:lagune::Jetties()) for(const Waypoint& q:j.line) if(const double d=std::hypot(q.x-x,q.y-y);d<near) { near=d; bx=q.x; by=q.y; }
        double t=0.; for(;t<70.;t+=1./60.) { g.Step(To(g,bx,by),1./60.); if(!g.Swimming() && g.Player().z>.9) break; } if(t<70.) { out_++; longest=std::max(longest,t); } else std::printf("  not out from %.0f %.0f: he is at %.1f %.1f %.1f\n",x,y,g.Player().x,g.Player().y,g.Player().z); }
      Check(tries>40 && out_>=tries-1,"swimmers who climb out by themselves",out_,tries); std::printf("  the slowest after %.0f s\n",longest); }
    std::printf(bad?"LAGUNE: %d WRONG\n":"LAGUNE PASS\n",bad); return bad?1:0;
}
