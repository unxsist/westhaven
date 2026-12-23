// What he has in his hand: a tower of ice that sways, balloons that make him light, juice and what comes of it.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandShip.inl"
#include "../Source/Eiland/IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;

static bool At(Game& g,const char* nook)
{
    for(const Spot3& s:g.spots) if(!std::strcmp(s.id,nook)) { Pose p{}; p.x=s.x; p.y=s.y; p.z=s.z; p.yaw=s.yaw; g.fleet[Foot]=p; g.airborne=g.swim=false; for(int i=0;i<20;i++) g.Step({},Dt); return g.nook>=0; }
    return false;
}
static void Press(Game& g,double after=.4) { Control c; c.use=true; g.Step(c,Dt); for(int i=0;i<int(after/Dt);i++) g.Step({},Dt); }

int main()
{
    {   // ---- Ice: thirteen times E is a cone with twelve on top; walking keeps most of them, racing about does not; and he eats it all.
        for(int way=0;way<3;way++) {
            Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot);
            CHECK(At(g,"ijswinkel")); for(int i=0;i<13;i++) Press(g);
            const int had=g.lekker.scoops; CHECK(had==12 && g.lekker.towers==1 && g.fair.treats.holds==Treats::Cornet);
            { Pose p{}; p.x=LinerX; p.y=LinerY+40.; p.z=21.; p.yaw=1.57; g.fleet[Foot]=p; for(int i=0;i<30;i++) g.Step({},Dt); }
            double far=0.;
            for(int i=0;i<60*12;i++) { Control c; if(way==1) { c.go=.45; c.viewYaw=1.57+.5*std::sin(i*.01); } if(way==2) { c.go=1.; c.boost=true; c.viewYaw=1.57+(i/40%2?1.2:-1.2); } g.Step(c,Dt); far=std::fmax(far,std::hypot(g.lekker.leanX,g.lekker.leanY)); }
            std::printf("ice, %s: %d of %d left after 12 s, hung over %.2f m at most, %d fell, %d on the floor\n",way==0?"standing":way==1?"walking":"racing",g.lekker.scoops,had,far,g.lekker.fell,g.lekker.splats);
            CHECK(way==0?g.lekker.scoops==12:way==1?g.lekker.scoops>=8:g.lekker.scoops<=9 && g.lekker.fell>=3);
            if(way==0) {
                CHECK(At(g,"ijswinkel")); Press(g); CHECK(g.lekker.fell>=1);                 // one too many
                int t=0; for(;t<60*160 && g.fair.treats.holds==Treats::Cornet;t++) g.Step({},Dt);
                std::printf("     all eaten after %.0f s, %d licks\n",t*Dt,g.lekker.licks); CHECK(g.fair.treats.holds==Treats::Nothing && g.lekker.scoops==0);
            }
        } }
    {   // ---- Balloons: higher and slower with every one, on the open boulevard at the stern.
        double before=0.;
        for(int n=0;n<=5;n++) {
            Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot);
            if(n) { CHECK(At(g,"speelgoed")); for(int i=0;i<n;i++) Press(g); } CHECK(g.lekker.Balloons(g)==n);
            Pose p{}; p.x=LinerX; p.y=LinerY+150.; p.z=21.; p.yaw=1.57; g.fleet[Foot]=p; for(int i=0;i<30;i++) g.Step({},Dt);
            Pose& me=g.fleet[Foot]; const double ground=me.z; double high=0.,down=0.; int t=0;
            { Control c; c.jump=true; g.Step(c,Dt); }
            for(;t<60*20 && (t<4 || g.airborne);t++) { g.Step({},Dt); high=std::fmax(high,me.z-ground); down=std::fmin(down,me.vz); }
            std::printf("%d balloons: %.2f m high, %.1f s in the air, down at %.1f m/s\n",n,high,t*Dt,-down);
            CHECK(high>before && high<15. && !g.chute); before=high;
            if(n==5) {   // off the highest deck: no parachute, and soft
                p.x=LinerX; p.y=LinerY+133.; p.z=52.; p.yaw=1.57; me=p; for(int i=0;i<10;i++) g.Step({},Dt);
                double hard=0.; bool umbrella=false; int k=0; for(;k<60*40;k++) { Control c; if(k<200) { c.go=1.; c.viewYaw=1.57; c.jump=k==20; } const double was=me.vz; g.Step(c,Dt); umbrella=umbrella || g.chute; hard=std::fmax(hard,-was); if(k>220 && !g.airborne) break; }
                std::printf("   off the roof: %.1f s, at most %.1f m/s down, ends at %.1f %.1f %.1f%s\n",k*Dt,hard,me.x-LinerX,me.y-LinerY,me.z,umbrella?", with a parachute":""); CHECK(hard<3.2 && !umbrella && k*Dt>5.);
                CHECK(At(g,"speelgoed")); for(int i=0;i<3 && !g.lekker.freed;i++) Press(g); CHECK(g.lekker.freed==5 && g.lekker.Balloons(g)==1);
            }
        }
        // They go by themselves in the end, one after the other; and another thing in his hand frees them.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); CHECK(At(g,"speelgoed")); for(int i=0;i<4;i++) { Press(g); }
        int t=0; for(;t<60*400 && g.lekker.more>0;t++) { g.Step({},Dt); }
        std::printf("the last extra one after %.0f s\n",t*Dt); CHECK(g.lekker.more==0 && t*Dt>90. && t*Dt<200.);
        for(int i=0;i<3;i++) { Press(g); }
        CHECK(g.lekker.more==3); const int freed=g.lekker.freed; CHECK(At(g,"ijswinkel")); Press(g); CHECK(g.lekker.more==0 && g.lekker.freed==freed+3 && g.lekker.Balloons(g)==0); }
    {   // ---- Juice: a burp, a bigger one, an enormous one; with balloons he goes up.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
        CHECK(At(g,"sapbar")); for(int i=0;i<3;i++) { Press(g,3.); CHECK(g.lekker.burps==i+1 && g.lekker.big==i); }
        CHECK(std::fabs(me.z-43.)<.05);
        CHECK(At(g,"speelgoed")); for(int i=0;i<5;i++) Press(g); CHECK(At(g,"sapbar")); { Control c; c.use=true; g.Step(c,Dt); }
        double high=0.; for(int i=0;i<60*12;i++) { g.Step({},Dt); high=std::fmax(high,me.z-43.); }
        std::printf("a burp under five balloons: %.1f m up, back at %.2f\n",high,me.z); CHECK(high>4. && high<16. && !g.airborne); }
    {   // ---- The trampoline under a bunch of balloons.
        Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
        for(int i=0;i<5;i++) { g.fair.treats.Give(Treats::Balloon); for(int k=0;k<4;k++) g.Step({},Dt); } CHECK(g.lekker.Balloons(g)==5);
        CHECK(At(g,"trampoline")); double high=0.,wide=0.; const Pose from=me; int falls=0;
        for(int i=0;i<60*40;i++) { Control c; c.up=1.; c.jump=i==0; g.Step(c,Dt); high=std::fmax(high,me.z-from.z); wide=std::fmax(wide,std::hypot(me.x-from.x,me.y-from.y)); falls+=g.chute; }
        std::printf("trampoline with five balloons: %.1f m high, %.1f m aside, %d bounces\n",high,wide,g.bounced); CHECK(high>8. && high<15. && wide<2.6 && !falls); }
    std::printf(bad?"Lekker: %d WRONG\n":"Lekker ok\n",bad);
    return bad?1:0;
}
