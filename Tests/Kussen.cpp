// The pillow fight: taking a pillow, swinging, the penguin that gets up again, landing on its head, the burst, being hit, and two at once.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include "../Source/Eiland/IslandShip.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;

static void Place(Game& g,double x,double y,double z,double yaw,double wait=.4) { Pose p{}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=true; g.swim=false; for(int i=0;i<int(wait/Dt);i++) g.Step({},Dt); }
static void Wait(Game& g,const Control& c,double time) { for(int i=0;i<int(time/Dt);i++) g.Step(c,Dt); }
static void Press(Game& g,bool use,bool jump=false) { Control c; c.use=use; c.jump=jump; g.Step(c,Dt); }

int main()
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.SetActiveForTest(Foot); Kussen& k=g.kussen;
    Wait(g,{},.2); CHECK(k.ready);
    // ---- Both penguins stand on a floor, with room to rock all round.
    for(const auto& q:k.pops) {
        CHECK(std::fabs(g.Floor(q.x,q.y,q.z+.4)-q.z)<.06); int shut=0; for(int a=0;a<16;a++) for(double r:{.5,.9,1.2}) shut+=g.Obstructed(q.x+r*std::cos(a*.3927),q.y+r*std::sin(a*.3927),q.z+.1,.28,1.2);
        std::printf("penguin at %.1f %.1f %.1f: %d of 48 places round it shut\n",q.x,q.y,q.z,shut); CHECK(shut<6);
    }
    // ---- The pillow lies on the window seat; without one Space is only a hop.
    const Spot3* seat=nullptr; for(const auto& s:g.spots) if(!std::strcmp(s.id,"kussens") && s.x<HomeX+40.) seat=&s;
    CHECK(seat); if(!seat) { std::printf("Kussen: no pillows\n"); return 1; }
    Press(g,false,true); Wait(g,{},1.); CHECK(k.swings==0);
    Place(g,seat->x,seat->y,seat->z+.05,seat->yaw); CHECK(g.nook>=0 && !std::strcmp(g.spots[size_t(g.nook)].id,"kussens"));
    Press(g,true); CHECK(k.holds); Wait(g,{},.3);
    // ---- Down on the penguin: it rocks far, comes back, and is still where it was.
    for(int i=0;i<2;i++) {
        const Kussen::Pop& q=k.pops[size_t(i)]; const double far=1.25;
        Place(g,q.x-far,q.y,q.z+.02,0.); if(!k.holds) { k.Begin(g,"kussens"); }
        const int was=k.hits; double most=0.; Press(g,false,true); for(int n=0;n<60*2;n++) { g.Step({},Dt); most=std::fmax(most,q.ax); }
        CHECK(k.hits==was+1); CHECK(most>.45 && most<1.29); Wait(g,{},9.); const double rest=std::hypot(q.ax,q.ay);
        std::printf("penguin %d: leans %.2f after one blow, %.3f after eleven seconds\n",i,most,rest); CHECK(rest<.10);
        // Eight in a row: harder and harder, flat on the floor, and the pillow bursts.
        const int floors=q.floors,burst=k.bursts; for(int n=0;n<9 && k.bursts==burst;n++) { Press(g,false,true); for(int m=0;m<62;m++) { Control c; const Pose& p=g.fleet[Foot]; if(std::hypot(q.x-p.x,q.y-p.y)>1.35) { c.go=.5; c.viewYaw=std::atan2(q.y-p.y,q.x-p.x); } g.Step(c,Dt); } }
        std::printf("   flat on the floor %d times, burst %d\n",q.floors-floors,k.bursts-burst); CHECK(k.bursts==burst+1); CHECK(q.floors>floors);
        CHECK(k.empty>0.); const int swings=k.swings; Press(g,false,true); CHECK(k.swings==swings); Wait(g,{},2.); Press(g,false,true); CHECK(k.swings==swings+1); Wait(g,{},4.);
        // He walks into it: it rocks, he stays out of it. He lands on its head: up he goes.
        k.Drop(); Place(g,q.x-1.6,q.y,q.z+.02,0.); Wait(g,{},8.); const int knocks=q.knocks; double in=9.; Control c; c.go=1.; c.viewYaw=0.; for(int n=0;n<60*2;n++) { g.Step(c,Dt); in=std::fmin(in,std::hypot(g.fleet[Foot].x-q.x-Kussen::Round*q.ax,g.fleet[Foot].y-q.y-Kussen::Round*q.ay)); }
        std::printf("   walked into: %d knocks, never nearer than %.2f m\n",q.knocks-knocks,in); CHECK(q.knocks>knocks); CHECK(in>.5);
        Wait(g,{},3.); const int up=q.bounces; Place(g,q.x+.1,q.y,q.z+2.4,0.,0.); double high=0.; for(int n=0;n<60*2;n++) { g.Step({},Dt); if(q.bounces>up) high=std::fmax(high,g.fleet[Foot].z-q.z); }
        std::printf("   on its head: %d, up to %.2f m\n",q.bounces-up,high); CHECK(q.bounces>up); CHECK(high>1.6 && high<3.2);
    }
    // ---- A friend hits him: he flies back a step or two, stands again, and is not hit twice at once. All over the room, to every side: never into a wall.
    double most=0.,least=9.; int in=0;
    for(int n=0;n<120;n++) {
        const double x=HomeX+3.+10.5*((n*37)%100)/100.,y=HomeY+9.+12.*((n*53)%100)/100.,z=HomeZ+5.; if(std::fabs(g.Floor(x,y,z+.4)-z)>.06 || g.Obstructed(x,y,z+.1,.36,1.2)) continue;
        const double yaw=n*.7; Place(g,x,y,z+.02,yaw+3.1,.3); const Pose a=g.fleet[Foot];
        CHECK(k.Struck(g,a.x,a.y,a.z+.75,yaw,1.7)); CHECK(!k.Struck(g,a.x,a.y,a.z+.75,yaw,1.7)); Wait(g,{},1.6);
        const Pose& b=g.fleet[Foot]; const double d=std::hypot(b.x-a.x,b.y-a.y); most=std::fmax(most,d); least=std::fmin(least,d); in+=g.Obstructed(b.x,b.y,b.z+.1,.2,1.) || std::fabs(b.z-z)>1.; CHECK(!g.airborne);
    }
    std::printf("struck: thrown back %.2f to %.2f m, %d times into something\n",least,most,in); CHECK(most>.5 && most<2.6); CHECK(in==0);
    // ---- Out of reach nothing happens; away from home the pillow goes back by itself.
    CHECK(!k.Struck(g,g.fleet[Foot].x+3.,g.fleet[Foot].y,g.fleet[Foot].z+.75,0.,1.));
    k.Begin(g,"kussens"); CHECK(k.holds); Place(g,HomeX-120.,HomeY,HomeZ+.5,0.); CHECK(!k.holds);
    std::printf(bad?"Kussen: %d WRONG\n":"Kussen ok\n",bad); return bad!=0;
}
