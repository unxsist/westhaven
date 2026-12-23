// The games on the pool deck of his ship: climbing wall, wave, chessmen, basket.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandShip.inl"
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
static void Press(Game& g) { Control c; c.use=true; g.Step(c,Dt); }
static bool Fine(const Game& g) { const Pose& p=g.fleet[Foot]; return std::isfinite(p.x+p.y+p.z+p.yaw); }

int main()
{
    {   // ---- The wall: up in ten seconds, four bells, a leap away from it, and over the edge onto the roof.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
        CHECK(At(g,"klimmuur")); Press(g); CHECK(g.dek.does==Dek::Climb);
        double most=0.; int t=0; Pose was=me;
        for(;t<60*30 && g.dek.rang<1;t++) { Control c; c.go=1.; if(t%200==150) c.jump=true; g.Step(c,Dt); if(t>40) most=std::fmax(most,std::hypot(std::hypot(me.x-was.x,me.y-was.y),me.z-was.z)/Dt); was=me; CHECK(Fine(g)); if(g.dek.pushing>.3) { Control d; d.steer=1.; for(int i=0;i<30;i++) g.Step(d,Dt); was=me; } }
        std::printf("wall: first bell after %.1f s, never faster than %.1f m/s, %d leaps\n",t*Dt,most,g.dek.kicks); CHECK(g.dek.rang>=1 && t*Dt<25. && most<9. && g.dek.kicks>0);
        for(int way:{1,-1}) for(int i=0;i<60*9;i++) { Control c; c.steer=way; g.Step(c,Dt); }
        std::printf("      bells rung %d, sorts %d\n",g.dek.rang,g.dek.rung); CHECK(g.dek.rung==15);
        for(int i=0;i<60*3 && g.dek.does==Dek::Climb;i++) { Control c; c.go=1.; g.Step(c,Dt); }
        for(int i=0;i<90;i++) g.Step({},Dt);
        std::printf("      on the roof at %.2f %.2f %.2f\n",me.x-LinerX,me.y-LinerY,me.z); CHECK(g.dek.does==Dek::Nothing && std::fabs(me.z-52.)<.05);
        // Off the roof by himself with a jump, and on his feet below.
        for(int i=0;i<60*6;i++) { Control c; c.go=1.; c.viewYaw=-1.5708; c.jump=i==5; g.Step(c,Dt); }
        std::printf("      and down again at %.2f %.2f %.2f\n",me.x-LinerX,me.y-LinerY,me.z); CHECK(me.z<43.6 && me.z>42.9);
        // E halfway lets him down on the rope.
        CHECK(At(g,"klimmuur")); Press(g); for(int i=0;i<60*3;i++) { Control c; c.go=1.; g.Step(c,Dt); } CHECK(me.z>45.); Press(g);
        int down=0; for(;down<60*8 && g.dek.does!=Dek::Nothing;down++) g.Step({},Dt);
        std::printf("      let down in %.1f s\n",down*Dt); CHECK(g.dek.does==Dek::Nothing && down*Dt<5. && std::fabs(me.z-43.)<.1);
        for(int i=0;i<60;i++) g.Step({},Dt);
        CHECK(std::fabs(me.z-43.)<.1 && !g.airborne); }
    {   // ---- The wave: he stays on it whatever he does, tricks end on his feet, E brings him back.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
        CHECK(At(g,"surfen")); Press(g); CHECK(g.dek.does==Dek::Surf);
        unsigned seed=5; const auto Dice=[&] { seed=seed*1103515245u+12345u; return ((seed>>16)&32767)/32767.; };
        double go=0.,side=0.,high=0.,most=0.,under=9.; Pose was=me;
        for(int i=0;i<60*90;i++) {
            if(i%40==0) { go=Dice()*2.-1.; side=Dice()*2.-1.; }
            Control c; c.go=std::fmax(0.,go); c.brake=std::fmax(0.,-go); c.steer=side; c.jump=i%97==50; g.Step(c,Dt);
            const double foot=me.z-43.-Dek::Wave(g.dek.w); if(i>60) { high=std::fmax(high,foot); under=std::fmin(under,foot); most=std::fmax(most,std::hypot(std::hypot(me.x-was.x,me.y-was.y),me.z-was.z)/Dt); } was=me;
            CHECK(Fine(g) && std::fabs(g.dek.u)<=Dek::WaveHalf+.001 && g.dek.w>=Dek::WaveLow-.001 && g.dek.w<=Dek::WaveHigh+.001);
        }
        std::printf("wave: %d tricks, %d times up, at most %.2f m high, %.2f m under the water at worst, %.1f m/s\n",g.dek.tricks,g.dek.launches,high,-under,most);
        CHECK(g.dek.tricks>20 && high>1. && high<4. && under>-.25 && most<16.);
        for(int i=0;i<240;i++) g.Step({},Dt);
        std::printf("      without a hand on the keys he hangs at %.1f m up the wave\n",g.dek.w); CHECK(g.dek.w>3. && g.dek.w<9.);
        Press(g); for(int i=0;i<150;i++) g.Step({},Dt);
        std::printf("      off it at %.2f %.2f %.2f\n",me.x-LinerX,me.y-LinerY,me.z); CHECK(g.dek.does==Dek::Nothing && std::fabs(me.z-43.)<.1 && std::fabs(me.y-LinerY-40.6)<.3); }
    {   // ---- The chessmen: run through them, they fall, and all of them stand again.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
        for(int which=0;which<4;which++) {
            CHECK(At(g,"schaken"));
            if(which<3) Press(g); else for(int i=0;i<60*4;i++) { Control c; c.go=1.; c.viewYaw=i<120?1.5708:-1.5708; if(i==0) { me.x=LinerX+14.4+.7; me.y=LinerY+110.2; } g.Step(c,Dt); }
            int fell=0,down=0,air=0; double busy=0.;
            for(int i=0;i<60*30;i++) { g.Step({},Dt); down=air=0; for(const auto& m:g.dek.men) { down+=m.tilt>1.2; air+=m.up>.1; CHECK(std::isfinite(m.tilt+m.up+m.dx)); CHECK(m.up<2.4); } fell=std::max(fell,down); if(g.dek.chessBusy) busy=i*Dt; }
            int stand=0; for(const auto& m:g.dek.men) stand+=m.still && m.tilt==0. && m.up<=0.;
            std::printf("chess %d: at most %d lying at once, %d jumps, quiet after %.1f s, %d stand\n",which,fell,g.dek.jumps,busy,stand);
            CHECK(stand==32 && busy<20. && busy>.5); if(which==2) CHECK(fell>8); if(which==3) CHECK(fell>1);
        } }
    {   // ---- The basket: always in.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; int n=0;
        for(double x:{-9.,-3.,0.,4.,9.}) for(double y:{109.,114.,119.}) for(double yaw:{0.,3.14}) { me=Pose{}; me.x=LinerX+x; me.y=LinerY+y; me.z=43.; me.yaw=yaw; g.dek.Throw(x,y,43.,yaw); ++n; for(int i=0;i<60*4;i++) g.dek.Around(g,Dt); }
        std::printf("basket: %d of %d in\n",g.dek.scored,n); CHECK(g.dek.scored==n); }
    std::puts(bad?"DEK FAILED":"Dek ok");
    return bad?1:0;
}
