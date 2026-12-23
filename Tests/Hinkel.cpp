// The hopscotch on his roof: it lies free, walking over it is the scale, the sun throws him up and he comes down on his own roof, two make a feast, and no way of running over it is wrong.
#include "../Source/Eiland/IslandHinkel.h"
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <vector>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)

int main()
{
    Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot);
    // ---- It lies on the roof, and nothing stands on it.
    for(const auto& q:Hinkel::At) for(int i=0;i<9;i++) {
        const double x=HomeX+q.x+(i%3-1)*.4,y=HomeY+q.y+(i/3-1)*.4,z=HomeZ+Hinkel::Floor;
        if(std::fabs(g.Floor(x,y,z+.3)-z)>.03 || g.Obstructed(x,y,z+.1,.3,1.)) { ++bad; std::printf("  WRONG square at %.2f %.2f: floor %.2f, free %d\n",q.x,q.y,g.Floor(x,y,z+.3)-HomeZ,int(!g.Obstructed(x,y,z+.1,.3,1.))); }
    }
    for(int i=0;i<Hinkel::Squares;i++) CHECK(Hinkel::Under(Hinkel::At[i].x,Hinkel::At[i].y,Hinkel::Floor)==i);
    CHECK(Hinkel::Under(Hinkel::X+3.,Hinkel::Y0,Hinkel::Floor)==-1 && Hinkel::Under(Hinkel::X,Hinkel::Y0,0.)==-1);
    // ---- He walks and runs over it, at 144, 60, 30 and 9 pictures a second.
    for(const double dt:{1./144,1./60,1./30,1./9}) for(const bool run:{false,true}) {
        Hinkel h; Pose p{}; p.x=HomeX+Hinkel::X+.12; p.y=HomeY+Hinkel::Y0-1.6; p.z=HomeZ+Hinkel::Floor; p.yaw=1.5707963; g.fleet[Foot]=p; g.salto=0.; g.airborne=false;
        for(int i=0;i<int(.5/dt);i++) { g.Step({},dt); h.Around(g,dt); }
        std::vector<int> notes; double top=0.,t=0.,far=0.; Control go; go.go=1.; go.boost=run; go.viewYaw=1.5707963;
        for(;t<6.;t+=dt) { g.Step(go,dt); h.Around(g,dt); for(const auto& s:h.steps) if(h.throws<2) { notes.push_back(s.half); CHECK(s.right); } const Pose& q=g.fleet[Foot]; if(h.throws) { top=std::fmax(top,q.z-HomeZ-Hinkel::Floor); if(!g.airborne && h.since>.4) break; } far=std::fmax(far,q.y-HomeY); }
        bool climbs=notes.size()>=8; for(size_t i=1;i<notes.size();i++) climbs&=notes[i]>notes[i-1]; const Pose& q=g.fleet[Foot];
        std::printf("%3.0f a second, %s: %zu notes, up %.1f m, down at y %.1f, %.1f s\n",1./dt,run?"runs ":"walks",notes.size(),top,q.y-HomeY,t);
        CHECK(climbs); CHECK(h.throws==1 && h.rounds==1 && h.whole); CHECK(top>2.6 && top<4.6); CHECK(q.y-HomeY<21.5 && std::fabs(q.z-HomeZ-Hinkel::Floor)<.1);
    }
    // ---- Backwards, round and round on one square, and straight across: notes, and never more than a small hop.
    {
        Hinkel h; const double dt=1./60.; Pose p{}; p.x=HomeX+Hinkel::X-3.; p.y=HomeY+Hinkel::Y0+3*Hinkel::Pitch; p.z=HomeZ+Hinkel::Floor; g.fleet[Foot]=p; g.salto=0.; int n=0; Control go; go.go=1.; go.viewYaw=0.;
        for(int i=0;i<90;i++) { g.Step(go,dt); h.Around(g,dt); n+=int(h.steps.size()); } CHECK(n==2); CHECK(h.rounds==0);
        Pose s{}; s.x=HomeX+Hinkel::X; s.y=HomeY+Hinkel::Y0+Hinkel::Pitch; s.z=HomeZ+Hinkel::Floor; g.fleet[Foot]=s; n=0; for(int i=0;i<600;i++) { g.Step({},dt); h.Around(g,dt); n+=int(h.steps.size()); } CHECK(n==1);
        // He jumps on the spot: every landing sounds.
        n=0; for(int i=0;i<300;i++) { Control c; c.jump=i%60==0; g.Step(c,dt); h.Around(g,dt); n+=int(h.steps.size()); } CHECK(n==5);
        // Near it and nobody on it: the light runs. Far away it does not.
        g.fleet[Foot].x+=3.; int waves=0; bool was=false; for(int i=0;i<60*20;i++) { g.Step({},dt); h.Around(g,dt); const bool on=h.wave>=0.; waves+=on && !was; was=on; } CHECK(waves>=2 && waves<=4);
        g.fleet[Foot].x+=60.; for(int i=0;i<600;i++) h.Around(g,dt); CHECK(h.wave<0.);
    }
    // ---- With a friend who goes just before him: a feast, and higher.
    {
        Hinkel h; const double dt=1./60.; Pose p{}; p.x=HomeX+Hinkel::X+.12; p.y=HomeY+Hinkel::Y0-1.6; p.z=HomeZ+Hinkel::Floor; g.fleet[Foot]=p; g.salto=0.; g.airborne=false; Control go; go.go=1.; go.viewYaw=1.5707963; double top=0.;
        for(int i=0;i<60*6 && !(h.throws>=2 && !g.airborne && h.since>.4);i++) { const double y=std::fmin(Hinkel::Y0+i*dt*4.6,Hinkel::At[9].y); h.Friends({{7.,Hinkel::X-.1,y,h.by==7?Hinkel::Floor+1.5:Hinkel::Floor}}); g.Step(go,dt); h.Around(g,dt); top=std::fmax(top,g.fleet[Foot].z-HomeZ-Hinkel::Floor); }
        std::printf("together: %d throws, %d rounds, %d feasts, up %.1f m, down at y %.1f\n",h.throws,h.rounds,h.feasts,top,g.fleet[Foot].y-HomeY); CHECK(h.rounds==2 && h.feasts==1); CHECK(top>3.4 && top<6.); CHECK(std::fabs(g.fleet[Foot].z-HomeZ-Hinkel::Floor)<.1);
    }
    std::printf(bad?"Hinkel: %d WRONG\n":"Hinkel: ok\n",bad); return bad!=0;
}
