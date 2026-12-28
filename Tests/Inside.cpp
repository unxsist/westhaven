// The car that drives, floats and flies; and walking around in a place with floors, stairs, a pool, a slide and a lift.
#undef NDEBUG
#include "IslandInside.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>

using namespace island;

static void Go(Game& g,Control c,double seconds)
{
    for(int i=0;i<int(seconds*30.);i++) { g.Step(c,1./30.); c.use=c.jump=c.reset=c.horn=false; assert(std::isfinite(g.Player().z)); }
}

static void Car()
{
    const int magic=FindModel("Vliegauto");
    assert(magic>0 && ModelAt(magic).shifts && ModelAt(magic).garage);
    Game g;
    g.fleet[Foot]={at::PX(-1300.),at::PY(0.),Ground,0.};
    g.SetActiveForTest(Foot);
    g.Summon(magic);
    assert(g.Shifter() && g.Driving());
    Control gas; gas.go=1.;
    Go(g,gas,4.);
    assert(g.Driving() && !g.airborne && g.Player().speed>40.);
    // Up it goes, at full speed, and it stays up.
    Control leap=gas; leap.jump=true;
    g.Step(leap,1./30.);
    assert(g.Hovering() && g.airborne);
    Go(g,gas,5.);
    assert(g.Hovering() && g.Player().z>Surface(g.Player().x,g.Player().y)+8. && g.Player().speed>60.);
    const double cruising=g.Player().speed;
    Control up=gas; up.up=1.;
    Go(g,up,4.);
    assert(g.Player().z>70.);
    // Down onto the land: it drives on, without a bump in its speed.
    Control none;
    g.fleet[Garage]={at::PX(-1300.),at::PY(0.),30.,0.,0.,0.,40.,0.};
    Control down=gas; down.up=-1.;
    for(int i=0;i<30*12 && g.Hovering();i++) g.Step(down,1./30.);
    assert(g.Driving() && !g.airborne && g.Player().speed>38.);
    Go(g,none,6.);
    assert(g.Driving() && std::abs(g.Player().speed)<1. && std::abs(g.Player().z-g.Floor(g.Player().x,g.Player().y,g.Player().z+.3))<.1);
    // From the beach into the sea, out to sea, and back up the beach: from its east side, where the open sea is.
    const double side=BeachY+50.; double edge=BeachX+140.; while(Surface(edge,side)>-.1 && edge<BeachX+500.) edge+=1.;
    g.fleet[Garage]={edge-60.,side,Surface(edge-60.,side),0.};
    g.SetActiveForTest(Garage);
    bool afloat=false;
    for(int i=0;i<30*30 && !afloat;i++) { g.Step(gas,1./30.); afloat=g.Sailing(); }
    assert(afloat && g.Player().speed>4.);
    Go(g,gas,5.);
    assert(g.Sailing() && g.Player().z>-.3 && g.Player().z<.6 && g.Player().speed>25.);
    Control turn=gas; turn.steer=1.;
    for(int i=0;i<30*8 && std::cos(g.Player().yaw)>-.97;i++) g.Step(turn,1./30.);
    bool ashore=false;
    for(int i=0;i<30*60 && !ashore;i++) {
        Control home=gas; home.steer=std::fmax(-1.,std::fmin(1.,2.*Wrap(std::atan2(side-g.Player().y,edge-70.-g.Player().x)-g.Player().yaw)));
        g.Step(home,1./30.); ashore=g.Driving();
    }
    assert(ashore);
    Go(g,gas,1.);
    assert(g.Driving() && g.Player().z>0.);
    // From the water straight into the air, and back down onto the water.
    g.fleet[Garage]={-404.,700.,.12,1.57};
    g.SetActiveForTest(Garage);
    assert(g.Sailing());
    Go(g,gas,2.);
    g.Step(leap,1./30.);
    assert(g.Hovering() && g.airborne);
    Go(g,gas,3.);
    assert(g.Hovering() && g.Player().z>6.);
    for(int i=0;i<30*12 && !g.Sailing();i++) g.Step(down,1./30.);
    assert(g.Sailing() && !g.airborne);
    // High up he can still jump out, and the car waits on the ground or the water.
    g.fleet[Garage]={at::PX(-1300.),at::PY(-40.),200.,0.,0.,0.,40.,0.};
    g.form[Garage]=Kind::Heli; g.airborne=true;
    Control use=none; use.use=true;
    g.Step(use,1./30.);
    assert(g.active==Foot && g.skydive && g.KindOf(Garage)==Kind::Car);
    // During a race it stays on the road.
    g.fleet[Garage]={at::PX(-1300.),at::PY(0.),Ground,0.}; g.SetActiveForTest(Garage); g.mayFly=false;
    Go(g,leap,.1);
    assert(g.Driving());
    g.mayFly=true;
    // Driving off a pier: no bath for the driver, it floats.
    std::printf("  flying car: cruises at %.0f km/h\n",cruising*3.6);
}

// A little house: two floors, a stair, a wall with an opening, a pool beside it, a slide and a lift.
static const Waypoint Trough[]={{0.,-4.,4.},{4.,-4.,3.},{8.,-4.,2.},{12.,-2.,1.2}};
static const Waypoint Shaft[]={{-4.,4.,0.},{-4.,4.,4.}};
static const Slab Rooms[]={
    {0.,0.,20.,20.,-1.,0.},                       // the ground
    {-4.,0.,4.,6.,3.7,4.},                        // upstairs, next to the stair
    {3.,-4.5,3.,2.5,3.7,4.},                        // the landing of the slide
    {0.,8.,8.,.15,0.,3.5},                        // a wall
};
static const Stair Flight[]={{6.,3.,0.,0.,3.,4.,1.5}};
static const Basin Water[]={{14.,-2.,4.,4.,-.1,2.2}};
static const Glide Rides[]={{"glijbaan",Trough,4,9.,false},{"lift",Shaft,2,2.5,true}};
static const Nook Corners[]={{"bed",-6.,-4.,4.,0.,1.5}};
static const Inside Cabin={"hut",-715.,520.,5.,Rooms,4,Flight,1,Water,1,Rides,2,nullptr,0,nullptr,0,nullptr,0,Corners,1};

static void Rooms_()
{
    Game g;
    g.Furnish(Cabin);
    const auto put=[&](double x,double y,double z,double yaw) { g.SetActiveForTest(Foot); g.fleet[Foot]={x-715.,y+520.,z+5.,yaw}; Control n; g.Step(n,1./30.); };
    const auto local=[&] { Pose p=g.Player(); p.x+=715.; p.y-=520.; p.z-=5.; return p; };
    put(-2.,0.,0.,0.);
    assert(std::abs(local().z)<.02);
    // Under the upper floor he stands on the ground, and he walks below it.
    Control west; west.go=1.; west.viewYaw=3.14159;
    put(-1.,-5.,0.,3.14159);
    Go(g,west,1.5);
    assert(local().x< -5. && std::abs(local().z)<.02);
    // Up the stairs.
    put(8.,3.,0.,3.14159);
    for(int i=0;i<30*9 && local().x>-3.;i++) g.Step(west,1./30.);
    std::printf("  up the stairs: %.2f, %.2f, %.2f\n",local().x,local().y,local().z);
    assert(std::abs(local().z-4.)<.05 && local().x<-2.9);
    // He sees what there is to do there.
    Control north; north.go=1.; north.viewYaw=-1.5708;
    put(-6.,-2.,4.,-1.57);
    Go(g,north,.6);
    assert(g.nook==0 && !std::strcmp(g.spots[0].id,"bed"));
    Control use; use.use=true; use.viewYaw=-1.57;
    g.Step(use,1./30.);
    assert(g.used==0);
    // The wall stops him.
    Control south; south.go=1.; south.viewYaw=1.5708;
    put(3.,6.,0.,1.57);
    Go(g,south,2.);
    assert(local().y<7.7);
    // The lift: up, and it lets him go there.
    put(-2.,4.,0.,3.14159);
    for(int i=0;i<60 && !g.Lifting();i++) g.Step(west,1./30.);
    assert(g.Lifting());
    Control none;
    for(int i=0;i<300 && g.Lifting();i++) g.Step(none,1./30.);
    assert(std::abs(local().z-4.)<.05 && !g.airborne);
    Go(g,none,1.);
    assert(!g.Lifting() && std::abs(local().z-4.)<.05);
    // The slide, into the pool, under water, and out again.
    put(3.,-4.,4.,3.14159);
    for(int i=0;i<90 && !g.Sliding();i++) g.Step(west,1./30.);
    assert(g.Sliding());
    for(int i=0;i<300 && !g.Swimming();i++) { g.Step(none,1./30.); if(getenv("V")) std::printf("%d ride %d %.2f %.2f %.2f air %d swim %d tide %.2f\n",i,g.riding,local().x,local().y,local().z,g.airborne,g.swim,g.tide); }
    std::printf("  down the slide into the pool: %.2f, %.2f, %.2f\n",local().x,local().y,local().z);
    assert(g.Swimming() && std::abs(g.tide-4.9)<.01);
    Go(g,none,3.);
    assert(g.Swimming() && std::abs(local().z+1.1)<.25);
    Control dive; dive.up=-1.;
    Go(g,dive,3.);
    assert(g.Under()>.6 && local().z>-2.7);
    Go(g,none,6.);
    Control east; east.go=1.; east.viewYaw=0.;
    for(int i=0;i<30*12 && (g.swim || g.hoist>0.);i++) g.Step(east,1./30.);
    std::printf("  out of the pool: %.2f, %.2f, %.2f\n",local().x,local().y,local().z);
    assert(!g.swim && std::abs(local().z)<.1 && local().x>17.9);
    assert(g.tide==0.);
}

int main()
{
    Car();
    Rooms_();
    std::puts("INSIDE PASS");
}
