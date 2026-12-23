// The jellyfish on the roof of the terminal, and the way there and back: the lift, the roof he walks over, five bells that throw him up, the tongue of the dragon.
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandKwal.h"
#include "../Source/Eiland/IslandShip.inl"
#include "../Source/Eiland/IslandSim.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static double RoofAt(double y) { return 15.9+1.5*std::cos(2.*3.14159265358979*(y-14.)/116.); }

static void Put(Game& g,double x,double y,double z,double yaw)
{
    Pose p{}; p.x=LinerX+x; p.y=LinerY+y; p.z=z; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=false; g.riding=-1; g.salto=0.;
}

int main()
{
    Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot);
    const auto& bells=Kwal::Bells();
    for(size_t i=0;i<bells.size();i++) { CHECK(bells[i].top>14.); CHECK(Kwal::Over(bells[i].x,bells[i].y)==int(i)); }
    // ---- Up with the lift, walking in from the quay: he comes out on the roof by going on the same way.
    {
        Put(g,40.,-6.,ShipInside.z+3.03,0.); Control go; go.go=1.; go.viewYaw=0.; double t=0.; bool rode=false;
        for(;t<14.;t+=1./60.) { g.Step(go,1./60.); rode|=g.riding>=0; if(g.fleet[Foot].x>LinerX+48.5) break; }
        const Pose& p=g.fleet[Foot]; std::printf("lift: %s, out at x %.1f y %.1f z %.2f after %.1f s\n",rode?"rode":"walked",p.x-LinerX,p.y-LinerY,p.z,t);
        CHECK(rode && t<14. && std::fabs(p.z-RoofAt(p.y-LinerY))<.12);
        CHECK(std::fabs(g.Floor(LinerX+44.95,LinerY-6.,ShipInside.z+17.1)-RoofAt(-6.))<.05);          // upstairs there is a floor in it, also for a friend and the dog
    }
    // ---- All over the roof his feet are on what is drawn, and nothing shuts him in.
    {
        int off=0,steps=0; double worst=0.;
        for(double y=-43.5;y<71.5;y+=.9) for(double x=48.;x<77.;x+=.9) { const double z=RoofAt(y),f=g.Floor(LinerX+x,LinerY+y,z+.4); if(std::fabs(f-z)>.06 && !g.Obstructed(LinerX+x,LinerY+y,z+.1,.3,1.)) { ++off; worst=std::fmax(worst,std::fabs(f-z)); } ++steps; }
        std::printf("roof: %d of %d places off, worst %.2f m\n",off,steps,worst); CHECK(off<steps/60 && worst<.5);
        for(const bool run:{false,true}) for(double y:{-30.,24.,46.}) for(const double way:{1.,-1.}) {          // straight on along it, up and down the wave
            Put(g,58.2,y,RoofAt(y),way*1.5707963); Control go; go.go=1.; go.boost=run; go.viewYaw=way*1.5707963; double air=0.,gone=0.,y0=y;
            for(int i=0;i<150;i++) { g.Step(go,1./60.); air+=g.airborne?1./60.:0.; } gone=std::fabs(g.fleet[Foot].y-LinerY-y0); CHECK(air<.35); CHECK(gone>3.5);
        }
    }
    // ---- He jumps from one to the next, held as he would hold it, and at 9 pictures a second as well.
    for(const double dt:{1./144.,1./60.,1./30.,1./9.}) {
        Kwal k; Put(g,bells[0].x,bells[0].y,bells[0].top+2.,0.); g.airborne=true; int on=0,hits=0,fresh=0; double t=0.,most=0.;
        for(;t<60. && k.dances==0;t+=dt) {
            const Pose& p=g.fleet[Foot]; const double x=p.x-LinerX,y=p.y-LinerY; const Kwal::Bell& b=bells[size_t(on)]; const double far=std::hypot(b.x-x,b.y-y);
            Control c; c.viewYaw=std::atan2(b.y-y,b.x-x); c.go=far>.5?std::fmin(1.,far*.5):0.; c.up=1.; c.jump=!g.airborne; g.Step(c,dt); k.Around(g,dt);
            for(const auto& h:k.hits) { ++hits; fresh+=h.fresh; if(h.bell==on && on<4) ++on; } for(double d:k.deep) { most=std::fmax(most,std::fabs(d)); CHECK(std::isfinite(d)); }
        }
        std::printf("%3.0f a second: %d bounces, %d different, a dance after %.1f s, pressed in %.2f\n",1./dt,hits,fresh,t,most); CHECK(k.dances==1 && k.by==0 && k.dancing>5.); CHECK(most>.3 && most<=1.25);
        for(int i=0;i<int(9./dt);i++) { k.Around(g,dt); }
        CHECK(k.dancing<=0.); for(double d:k.deep) CHECK(std::fabs(d)<.05);
    }
    // ---- With a friend: in the same beat they sing together; a friend who only walks past makes no sound.
    {
        Kwal k; Put(g,bells[1].x,bells[1].y,bells[1].top+2.2,0.); g.airborne=true; const double dt=1./60.; int mine=0,his=0;
        for(double t=0.;t<20.;t+=dt) {
            Control c; c.up=1.; g.Step(c,dt); const double z=g.fleet[Foot].z-ShipInside.z-bells[1].top;
            k.Friends({{3.,bells[2].x+.2,bells[2].y,bells[2].top+z},{4.,bells[3].x-3.+std::fmod(t,6.),bells[3].y,RoofAt(bells[3].y)}}); k.Around(g,dt); for(const auto& h:k.hits) { mine+=h.who==0; his+=h.who==3; CHECK(h.who!=4); }
        }
        std::printf("together: %d and %d bounces, %d duets\n",mine,his,k.duets); CHECK(mine>=5 && his>=mine-2 && k.duets>=mine-2);
        k.Friends({}); Put(g,bells[2].x-6.,bells[2].y+4.,RoofAt(bells[2].y+4.),0.); int waves=0; bool was=false; for(int i=0;i<60*20;i++) { g.Step({},dt); k.Around(g,dt); const bool now=k.wave>=0.; waves+=now && !was; was=now; } CHECK(waves>=2 && waves<=5);
    }
    // ---- Through the mouth of the dragon and down over her tongue, to the quay.
    {
        Put(g,53.6,27.,RoofAt(27.),3.14159265); Control go; go.go=1.; go.viewYaw=3.14159265; double t=0.; int slid=-1; double low=99.;
        for(;t<25.;t+=1./60.) { if(slid>=0 && g.riding<0 && !g.airborne) break; if(g.riding>=0) { slid=g.riding; go.go=.4; } else if(slid>=0) go.go=0.; g.Step(go,1./60.); low=std::fmin(low,g.fleet[Foot].z); }
        const Pose& p=g.fleet[Foot]; std::printf("tongue: %s, down at x %.1f y %.1f z %.2f after %.1f s\n",slid>=0?g.chutes[size_t(slid)].id:"-",p.x-LinerX,p.y-LinerY,p.z,t);
        CHECK(slid>=0 && !std::strcmp(g.chutes[size_t(slid)].id,"draaktong")); CHECK(std::fabs(p.z-ShipInside.z-3.03)<.1 && p.x-LinerX>28.5 && p.x-LinerX<42.); CHECK(!g.Obstructed(p.x,p.y,p.z+.1,.3,1.));
    }
    // ---- When she sails, the roof, the tongue and the lift stay behind.
    {
        const auto high=[&](const char* id) { for(const auto& c:g.chutes) if(!std::strcmp(c.id,id)) return c.line.front().z; return -9999.; };
        const double tongue=high("draaktong"),lift=high("lift_7"),slide=high("glijbaan_1"); g.Deepen(1); CHECK(high("draaktong")==tongue && high("lift_7")==lift && high("glijbaan_1")<slide-1000.);
        CHECK(std::fabs(g.Floor(LinerX+58.,LinerY+20.,RoofAt(20.)+.4)-RoofAt(20.))<.06); g.Deepen(0); CHECK(std::fabs(high("glijbaan_1")-slide)<1e-6);
        g.Deepen(2); CHECK(high("draaktong")<tongue-1000. && std::fabs(high("glijbaan_1")-slide)<1e-6); g.Deepen(0); CHECK(std::fabs(high("draaktong")-tongue)<1e-6);
    }
    // ---- And after a voyage everything stands where it stood: walls, stairs, pools and what there is to do, on board and on the quay.
    {
        const auto walls=g.walls; const auto stairs=g.stairs; const auto spots=g.spots;
        for(const int side:{1,0,2,0,1,2,0}) g.Deepen(side);
        int off=0; for(size_t i=0;i<walls.size();i++) off+=std::fabs(walls[i].low-g.walls[i].low)>1e-6 || std::fabs(walls[i].top-g.walls[i].top)>1e-6;
        for(size_t i=0;i<stairs.size();i++) off+=std::fabs(stairs[i].z0-g.stairs[i].z0)>1e-6;
        for(size_t i=0;i<spots.size();i++) off+=std::fabs(spots[i].z-g.spots[i].z)>1e-6;
        std::printf("after a voyage: %d pieces out of place\n",off); CHECK(off==0);
    }
    std::printf(bad?"Kwal: %d WRONG\n":"Kwal: ok\n",bad); return bad!=0;
}
