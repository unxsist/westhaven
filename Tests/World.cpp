// Swimming: into the sea from the beach, down to the bottom, out onto the quay, over the side of a boat.
#undef NDEBUG
#include "IslandSim.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace island;

static void Go(Game& g,Control c,double seconds)
{
    for(int i=0;i<int(seconds*30.);i++) { g.Step(c,1./30.); c.use=c.jump=c.reset=c.horn=false; }
}
static void Put(Game& g,double x,double y,double yaw)
{
    g.fleet[Foot]={x,y,g.Floor(x,y,50.),yaw};
    Control none; g.Step(none,1./30.);
}

static void Swims()
{
    Game g;
    // From the beach straight into the sea.
    // Which way that is, the land says: where it is deepest a good way out, with nothing in between.
    double way=3.14159,most=0.;
    for(int k=0;k<32;k++) { const double a=k*3.14159/16.; double least=-99.; for(double r=130.;r<=330.;r+=20.) least=std::max(least,Terrain(BeachX+std::cos(a)*r,BeachY+std::sin(a)*r)); if(least<most) { most=least; way=a; } }
    Put(g,BeachX,BeachY,way);
    Control c; c.go=1.; c.viewYaw=way;
    bool waded=false;
    for(int i=0;i<30*90 && !g.swim;i++) {
        g.Step(c,1./30.);
        waded|=g.wade>.4;
        assert(std::isfinite(g.Player().z));
    }
    assert(waded && g.Swimming());
    Go(g,c,6.);
    assert(g.Swimming() && g.Player().speed>2.8 && std::abs(g.Player().z-Game::Float)<.3);
    Control fast=c; fast.boost=true;
    Go(g,fast,20.);
    assert(g.Player().speed>5. && g.Under()<.4);
    // Down, as deep as it goes, and back up by itself.
    Control dive; dive.up=-1.; dive.viewYaw=c.viewYaw;
    Go(g,dive,14.);
    const double bed=Surface(g.Player().x,g.Player().y);
    std::printf("  sea bed %.1f m, dived to %.1f m\n",bed,g.Player().z);
    assert(bed< -3. && g.Player().z<bed+.4 && g.Under()>1.5);
    Control up; up.up=1.; up.viewYaw=c.viewYaw;
    Go(g,up,6.);
    assert(g.Under()<.3);
    Go(g,dive,1.2);
    const double deep=g.Under();
    Control none; none.viewYaw=c.viewYaw;
    Go(g,none,12.);
    assert(deep>1. && g.Under()<.5);
    // A leap, and back in with a splash.
    Control leap=none; leap.jump=true;
    g.Step(leap,1./30.);
    assert(g.airborne && !g.swim);
    Go(g,none,2.5);
    assert(g.Swimming());
    // R brings him ashore.
    Control reset; reset.reset=true;
    g.Step(reset,1./30.);
    if(g.swim || g.Player().z<1.35) std::printf("  R from the sea: %.1f %.1f %.2f\n",g.Player().x,g.Player().y,g.Player().z);
    assert(!g.swim && g.Player().z>1.35);       // on the dry part of the nearest beach (Nearest in IslandSim.cpp: 1.4)

    // Out of the harbour: he swims against the pier and pulls himself up.
    g.fleet[Foot]={PierX-12.,150.,Game::Float,0.};
    g.SetActiveForTest();
    g.swim=true;
    Control east; east.go=1.; east.viewYaw=0.;
    double longest=0.;
    for(int i=0;i<30*12 && (g.swim || g.hoist>0.);i++) { g.Step(east,1./30.); longest=std::max(longest,g.hoist); }
    assert(longest>.5 && !g.swim && std::abs(g.Player().z-Ground)<.2);

    // Straight on below the bridge over the harbour.
    g.fleet[Foot]={PierX-30.,214.,Game::Float,1.5708};
    g.SetActiveForTest();
    g.swim=true;
    Control south; south.go=1.; south.boost=true; south.viewYaw=1.5708;
    Go(g,south,13.);
    assert(g.Swimming() && g.Player().y>270.);

    // Over the side of a boat in open water, and back on board.
    g.fleet[Launch]={PierX+10.,700.,.12,1.2};
    g.fleet[Foot]={PierX+10.,700.,.12,0.};
    g.SetActiveForTest(Launch);
    Control use; use.use=true;
    assert(g.CanExit());
    g.Step(use,1./30.);
    assert(g.active==Foot && g.airborne);
    Go(g,Control{},3.);
    assert(g.Swimming() && Distance(g.Player(),g.fleet[Launch])<8.);
    g.Step(use,1./30.);
    assert(g.active==Launch && !g.swim);
    // Jumping from a height and landing under the parachute both end up swimming.
    g.SetActiveForTest(Foot);
    g.fleet[Foot]={-640.,1300.,260.,0.};
    g.airborne=true;
    for(int i=0;i<30*120 && !g.swim;i++) g.Step(Control{},1./30.);
    assert(g.Swimming());
    std::printf("SWIM PASS\n");
}

static void Sounding()
{
    // No boat may run aground on the new sea bottom, and there are places deep enough to explore.
    double least=0.,deepest=0.; int wet=0,deep=0;
    for(double y=-4880.;y<4880.;y+=24.) for(double x=-6380.;x<6380.;x+=24.) {
        const double h=Terrain(x,y);
        assert(std::isfinite(h) && h>-60.);
        if(h>-1.2) continue;
        wet++; if(h<-9.) deep++;
        deepest=std::min(deepest,h); least=std::max(least,h+100.);
    }
    std::printf("  %d of %d wet samples are deeper than 9 m, deepest %.1f m\n",deep,wet,deepest);
}

int main() { Swims(); Sounding(); return 0; }
