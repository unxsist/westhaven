// The arcade of his ship: the floor of light, the claw, the booth.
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

static void Put(Game& g,double x,double y,double yaw=0.) { Pose p{}; p.x=LinerX+x; p.y=LinerY+y; p.z=Speel::Ground; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=g.swim=false; for(int i=0;i<20;i++) g.Step({},Dt); }
static bool At(Game& g,const char* nook,int nth=0)
{
    for(const Spot3& s:g.spots) if(!std::strcmp(s.id,nook) && nth--==0) { Pose p{}; p.x=s.x; p.y=s.y; p.z=s.z; p.yaw=s.yaw; g.fleet[Foot]=p; g.airborne=g.swim=false; for(int i=0;i<20;i++) g.Step({},Dt); return g.nook>=0; }
    return false;
}
static void Press(Game& g,double after=.5) { Control c; c.use=true; g.Step(c,Dt); for(int i=0;i<int(after/Dt);i++) g.Step({},Dt); }
// A child that runs after the nearest light: not too cleverly, and it only looks four times a second.
struct Child { double way=0.; int count=0;
    void Run(Game& g,double run) {
        const Pose& me=g.fleet[Foot]; Control c;
        if(count++%15==0) { double near=99.; for(const auto& f:g.speel.fish) if(f.on && f.gone<0.) { const double x=LinerX+f.x-me.x,y=LinerY+f.y-me.y,d=std::hypot(x,y); if(d<near) { near=d; way=std::atan2(y,x)+.25*std::sin(count*.37); } } if(near>90.) way=std::atan2(LinerY+Speel::FloorY-me.y,LinerX+Speel::FloorX-me.x); }
        c.go=run; c.viewYaw=way; g.Step(c,Dt);
    } };

int main()
{
    {   // ---- The floor: no key; it wakes when he steps on it, and a child has it dancing within a minute or so.
        for(double run:{.45,1.}) {
            Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Speel& s=g.speel;
            Put(g,-10.2,-17.8,3.14);
            CHECK(!s.fish[0].on);
            Child kid; double first=-1.,party=-1.,second=-1.,worst=0.,since=0.; int was=0,sorts=0; double out=0.;
            for(int i=0;i<60*240;i++) {
                kid.Run(g,run);
                if(s.catches!=was) { if(first<0.) first=i*Dt; worst=std::fmax(worst,since); since=0.; was=s.catches; sorts|=1<<s.fish[0].sort|1<<s.fish[1].sort; } else if(s.party<=0.) since+=Dt;
                if(s.parties==1 && party<0.) party=i*Dt;
                if(s.parties==2 && second<0.) second=i*Dt;
                for(const auto& f:s.fish) if(f.on) out=std::fmax(out,std::fmax(std::fabs(f.x-Speel::FloorX),std::fabs(f.y-Speel::FloorY)));
            }
            std::printf("floor, keys at %.2f: first catch after %.1f s, party after %.0f s, the next after %.0f, longest wait %.1f s, %d caught in 4 min, %d giggles, kinds %x, furthest %.2f\n",run,first,party,second,worst,s.catches,s.giggles,sorts,out);
            CHECK(first>0. && first<14. && party>8. && party<90. && second>0. && worst<20. && out<3.15);
        } }
    {   // ---- Standing still, the first one still comes to look; and off the floor all goes quiet.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Speel& s=g.speel; Put(g,Speel::FloorX,Speel::FloorY);
        for(int i=0;i<60*6;i++) g.Step({},Dt);
        CHECK(s.fish[0].on && s.steps>=1);
        Put(g,-6.,-10.); for(int i=0;i<60*24;i++) g.Step({},Dt);
        CHECK(!s.fish[0].on && s.caught==0); double light=0.; for(double v:s.glow) light+=v;
        CHECK(light<.01); }
    {   // ---- Two floors, two games: they agree where the fish swims, and a catch counts on both.
        Game a,b; for(Game* g:{&a,&b}) { g->Furnish(ShipInside); g->SetActiveForTest(Foot); }
        Put(a,-14.,-16.); for(int i=0;i<60;i++) a.Step({},Dt); Put(b,-16.,-19.);
        Child ka,kb; double worst=0.; int n=0; double sum=0.; double nextA=0.,nextB=0.;
        for(int i=0;i<60*60;i++) {
            for(int k=0;k<2;k++) { Game& me=k?b:a; Game& other=k?a:b; const Pose& o=other.fleet[Foot]; me.speel.Friends({{{1.,o.x-LinerX,o.y-LinerY,o.z}}}); (k?kb:ka).Run(me,k?.45:.6);
                double& next=k?nextB:nextA; next-=Dt; Speel& s=me.speel;
                if(next<=0. || s.tell) { next=.3; s.tell=false; other.speel.Follow(s.since,s.Mix(),s.fish[0].x,s.fish[0].y,s.fish[0].vx,s.fish[0].vy,s.fish[1].x,s.fish[1].y); } }
            for(int f=0;f<2;f++) if(a.speel.fish[size_t(f)].on && b.speel.fish[size_t(f)].on && a.speel.fish[size_t(f)].gone<0. && b.speel.fish[size_t(f)].gone<0. && a.speel.fish[size_t(f)].born>.6 && b.speel.fish[size_t(f)].born>.6) { const double d=std::hypot(a.speel.fish[size_t(f)].x-b.speel.fish[size_t(f)].x,a.speel.fish[size_t(f)].y-b.speel.fish[size_t(f)].y); worst=std::fmax(worst,d); sum+=d; n++; }
        }
        std::printf("two together: %d and %d caught, %d and %d parties, the fish %.2f m apart on average, %.2f at worst\n",a.speel.catches,b.speel.catches,a.speel.parties,b.speel.parties,sum/std::max(1,n),worst);
        CHECK(std::abs(a.speel.catches-b.speel.catches)<=1 && a.speel.parties>=1 && a.speel.parties==b.speel.parties && sum/std::max(1,n)<.35); }
    {   // ---- The claw: aim roughly, press, and it comes out. Who aims at nothing sees them all jump.
        for(int m=0;m<2;m++) {
            Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Speel& s=g.speel;
            CHECK(At(g,"grijper",m)); Press(g); CHECK(s.machine==m); if(s.machine<0) continue;
            int tries=0; double longest=0.;
            for(;tries<24 && s.wins<12;tries++) {
                // Towards one of them for a moment, not precisely.
                const auto& toy=s.claws[size_t(m)].toys[size_t(tries*5%Speel::InBox)]; int i=0;
                for(;i<60*4;i++) { const auto& c=s.claws[size_t(m)]; const double u=toy.u+.09-c.u,v=toy.v-.07-c.v; Control k; if(std::hypot(u,v)<.05) break; k.steer=std::fabs(u)>.03?(u>0.?1.:-1.):0.; if(v>.03) k.go=1.; else if(v<-.03) k.brake=1.; g.Step(k,Dt); }
                { Control k; k.jump=true; g.Step(k,Dt); }
                int t=0; for(;t<60*20;t++) { g.Step({},Dt); if(s.claws[size_t(m)].phase==Speel::Free) break; } longest=std::fmax(longest,t*Dt);
                for(int k=0;k<60;k++) g.Step({},Dt);
            }
            double low=9.,wide=0.; for(const auto& t:s.claws[size_t(m)].toys) { low=std::fmin(low,t.up); wide=std::fmax(wide,std::fmax(std::fabs(t.u),std::fabs(t.v))); }
            const Pose& me=g.fleet[Foot];
            std::printf("claw %d: %d tries, %d out, %d slipped, %d missed, %d kinds, longest turn %.1f s; he stands at %.2f %.2f\n",m,tries,s.wins,s.slips,s.misses,s.fresh,longest,me.x-LinerX,me.y-LinerY);
            CHECK(s.wins>=12 && s.slips>=1 && s.fresh>=6 && longest<9. && low>=0. && wide<.45);
            // Into a corner without anything: still an answer.
            for(int i=0;i<120;i++) { Control k; k.steer=1.; k.brake=1.; g.Step(k,Dt); }
            const int was=s.misses+s.wins+s.slips; Control k; k.jump=true; g.Step(k,Dt); for(int i=0;i<60*9;i++) g.Step({},Dt);
            CHECK(s.misses+s.wins+s.slips>was);
            Press(g); CHECK(s.machine<0); double x=me.x; for(int i=0;i<60;i++) { Control c; c.go=1.; c.viewYaw=0.; g.Step(c,Dt); }
            CHECK(me.x>x+1.);
        } }
    {   // ---- The booth.
        Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Speel& s=g.speel; CHECK(At(g,"fotohokje")); Press(g); CHECK(s.booth>=0.);
        int t=0; for(;t<60*12 && s.booth>=0.;t++) g.Step({},Dt);
        std::printf("booth: %d pictures in %.1f s, %d strip\n",s.flash,t*Dt,s.strips); CHECK(s.flash==4 && s.strips==1 && t*Dt<7.5);
        const Pose& me=g.fleet[Foot]; for(int i=0;i<90;i++) { Control c; c.go=1.; c.viewYaw=1.57; g.Step(c,Dt); } std::printf("   and out again at %.2f %.2f\n",me.x-LinerX,me.y-LinerY); CHECK(me.y-LinerY>-21.); }
    std::printf(bad?"%d WRONG\n":"Speel ok\n",bad);
    return bad!=0;
}
