// The game boxes on his ship: standing at one, playing as a child does, taking off, two on two boxes, and getting away from it.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandShip.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.,Tau=6.283185307179586;
static void Place(Game& g,double x,double y,double yaw) { Pose p{}; p.x=x; p.y=y; p.z=Kast::Ground+.05; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=true; g.fleet[Foot].vz=0.; for(int i=0;i<24;i++) g.Step({},Dt); }
static bool Here(const Game& g) { return g.nook>=0 && !std::strcmp(g.spots[size_t(g.nook)].id,"speelkast"); }
static int Lowest(const Kast& k) { int to=-1; double low=0.; const int n=int((k.tau-1.1)/k.Gap()); for(int i=n>9?n-9:0;i<=n;i++) if(!k.done[size_t(i%Kast::Falls)] && k.Drop(i)>low) { low=k.Drop(i); to=k.Column(i); } return to; }

int main(int count,char**)
{
    Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Kast& k=g.kast;
    // ---- By itself it plays, and draws.
    for(int i=0;i<60*20;i++) g.Step({},Dt);
    CHECK(!k.On()); CHECK(!k.Played()); CHECK(k.launches==0 && k.catches==0); k.Draw(); int seen[16]{}; for(const auto d:k.dots) { CHECK(d<16); ++seen[d]; } int many=0; for(const int n:seen) many+=n>0; CHECK(many>=4);
    for(int box=0;box<2;box++) {
        Place(g,LinerX+Kast::BoxX(box),LinerY-13.75,Tau*.25); CHECK(Here(g));
        Control c; c.use=true; g.Step(c,Dt); CHECK(k.mine==box); CHECK(k.world==0 && k.caught==0);
        // A child: sees where it falls a moment late, and holds a key or does not.
        int side=0; double worst=0.; const int t0=k.launches; double first=0.;
        for(int i=0;i<60*150;i++) {
            if(i%18==0) { const int to=Lowest(k); const double off=to<0?0.:to-k.crew[size_t(box)].x; side=off>2.?1:off<-2.?-1:0; }
            Control q; q.steer=side; q.jump=i%400==0; g.Step(q,Dt); k.Draw();
            worst=std::max(worst,std::hypot(g.fleet[Foot].x-LinerX-Kast::BoxX(box),g.fleet[Foot].y-LinerY-Kast::StandY)); if(k.launches>t0 && first==0.) first=i*Dt;
            for(const auto d:k.dots) if(d>=16) { CHECK(d<16); break; }
        }
        std::printf("box %d: first take off after %.0f s, %d in 150 s, world %d, caught %d, bounced %d, hens %d\n",box,first,k.launches-t0,k.world,k.catches,k.bonks,k.hens);
        CHECK(first>6. && first<45.); CHECK(k.launches-t0>=4); CHECK(worst<1.3); CHECK(g.framing.hold);
        // E lets go, and he can walk away.
        c=Control{}; c.use=true; g.Step(c,Dt); CHECK(!k.On()); const double x0=g.fleet[Foot].x,y0=g.fleet[Foot].y; Control w; w.go=1.; w.viewYaw=-Tau*.25; for(int i=0;i<60*2;i++) g.Step(w,Dt); CHECK(std::hypot(g.fleet[Foot].x-x0,g.fleet[Foot].y-y0)>2.5); CHECK(!g.framing.hold);
    }
    // ---- Who does nothing at all is not told off: nothing ends, everything bounces.
    { Game h; h.Furnish(ShipInside); h.SetActiveForTest(Foot); Place(h,LinerX+Kast::BoxX(0),LinerY-13.75,Tau*.25); Control c; c.use=true; h.Step(c,Dt); for(int i=0;i<60*60;i++) h.Step({},Dt); CHECK(h.kast.On()); std::printf("nobody touches it: %d worlds in a minute, %d bounced\n",h.kast.world,h.kast.bonks); CHECK(h.kast.world<=3); CHECK(h.kast.bonks>8); }
    // ---- Two games that tell each other five times a second, .15 s late: one sky.
    {
        Kast a,b; a.crew[0].here=true; a.mine=0; b.mine=1; double old[64][4]{}; int n=0; int same=0,all=0; b.quiet=9.;
        for(int i=0;i<60*90;i++) {
            const auto Play=[&](Kast& q,int box) { const int to=Lowest(q); auto& he=q.crew[size_t(box)]; const double off=to<0?0.:to-he.x; he.v=0.; he.x+=(off>1.?1:off<-1.?-1:0)*(box?9.:14.)*Dt; };
            if(i==60*12) b.crew[1].here=true;                                // the second comes later
            Play(a,0); if(b.crew[1].here) Play(b,1); a.Around(Dt); b.Around(Dt);
            if(i%12==0) { double* o=old[n%64]; o[0]=a.crew[0].x; o[1]=a.tau; o[2]=a.world; o[3]=a.caught; if(n>0 && b.crew[1].here) { const double* p=old[(n-1)%64]; b.Follow(0,p[0],p[1],int(p[2]),int(p[3])); a.Follow(1,b.crew[1].x,b.tau,b.world,b.caught); } ++n; }
            if(i>60*20) { ++all; same+=a.world==b.world && std::fabs(a.tau-b.tau)<.75; }
        }
        std::printf("two: worlds %d and %d, the same %.0f%% of the time, taken off %d and %d\n",a.world,b.world,100.*same/std::max(1,all),a.launches,b.launches);
        CHECK(same>.80*all); CHECK(a.launches>=4); CHECK(std::abs(a.world-b.world)<=1);
        // Rubbish from outside does nothing.
        a.Follow(1,std::nan(""),1.,2,3); a.Follow(1,5.,-3.,2,3); a.Follow(1,5.,1.e300,a.world,3); a.Around(Dt); a.Draw(); CHECK(a.tau<1.e7);
    }
    if(count>1) for(int w=0;w<4;w++) { Kast q; q.world=w; q.mine=0; q.crew[0].here=q.crew[1].here=true; q.crew[1].x=24.; for(int i=0;i<60*7;i++) { q.crew[1].heard=0.; q.Around(Dt); } q.caught=5; if(w==2) q.crew[0].beam=.1; for(int s=0;s<2;s++) { if(s) { q.launch=1.1; } q.Draw(); std::printf("PIC %d\n",w*2+s); for(int y=0;y<Kast::High;y++) { for(int x=0;x<Kast::Wide;x++) std::printf("%x",q.dots[size_t(y*Kast::Wide+x)]); std::printf("\n"); } } }
    std::printf(bad?"Kast %d WRONG\n":"Kast ok\n",bad); return bad?1:0;
}
