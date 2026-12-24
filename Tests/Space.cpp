// The launch centre and the trip into space: the big red button, the suit, in at the hatch on top of
// the tower, up to the space station, floating around it, and home in the capsule. He can get out at
// every moment, nothing leaves him stuck, and afterwards everything is as it was.
#undef NDEBUG
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#include "IslandInside.h"
#include "IslandSpace.inl"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <tuple>
#include <vector>

using namespace island;

namespace {
constexpr double Dt=1./30.;
Control none;
Control Pressed() { Control c; c.use=true; return c; }
// Up there the way home is the hatch he came in by: he waits beside it until it says so, and presses.
void Leave(Game& g)
{
    for(int i=0;i<int(12./Dt) && g.ruimte.Near(g)!=Ruimte::Offer::Home;i++) g.Step({},Dt);
    assert(g.space.trip==Spaceport::Floating && g.ruimte.Near(g)==Ruimte::Offer::Home); g.Step(Pressed(),Dt); assert(g.space.trip==Spaceport::Returning);
}
void Go(Game& g,double seconds,Control c=none) { for(int i=0;i<int(seconds/Dt);i++) g.Step(c,Dt); }

const Nook& Find(const char* id)
{
    for(int i=0;i<SpaceInside.nookCount;i++) if(!std::strcmp(SpaceInside.nooks[i].id,id)) return SpaceInside.nooks[i];
    std::printf("no nook %s\n",id);
    assert(false);
    return SpaceInside.nooks[0];
}
// A fresh game with the launch centre in it, him on foot at one of its nooks.
void At(Game& g,const char* id)
{
    const Nook& n=Find(id);
    Pose p; p.x=SpaceInside.x+n.x; p.y=SpaceInside.y+n.y; p.yaw=n.yaw;
    p.z=g.Floor(p.x,p.y,n.z+.5);
    g.fleet[Foot]=p;
    g.SetActiveForTest(Foot);
    g.airborne=false;
    g.Step(none,Dt);   // he looks around: what is there to do here
}
Game Fresh()
{
    Game g;
    if(g.active!=Foot) g.SetActiveForTest(Foot);
    g.Furnish(SpaceInside);
    return g;
}
// The rocket is ready for him: on its pad, waiting or early in its countdown.
void Ready(Game& g)
{
    for(int i=0;i<int(300./Dt) && !(g.space.stage==Spaceport::Waiting && g.space.clock>4.5 && g.space.Whole() && g.space.bridge>=1.);i++) g.Step(none,Dt);
    assert(g.space.stage==Spaceport::Waiting && g.space.Whole());
}
// How far it is to dry land, 1e9 when there is none within four hundred metres.
double Shore(double x,double y)
{
    for(double r=0.;r<=400.;r+=5.) for(int k=0;k<48;k++) if(Terrain(x+r*std::cos(k*.1309),y+r*std::sin(k*.1309))>.3) return r;
    return 1e9;
}
// He is himself again: on his feet, on the ground or a floor, in his own clothes, nothing carrying him. The rocket stands on a cape: whoever comes down
// beside it swims, with his head above the water and the beach near.
void Normal(const Game& g,const char* after)
{
    const Pose& p=g.Player();
    const double floor=g.Floor(p.x,p.y,p.z+.5); const bool swims=g.Swimming() && Shore(p.x,p.y)<=400.;
    if(swims) std::printf("  after %s he swims, %.0f m from the shore\n",after,Shore(p.x,p.y));
    if(!(!g.space.Busy() && g.active==Foot && !g.airborne && !g.skydive && !g.chute && !g.space.suit && (swims || std::abs(p.z-floor)<.3) && p.z>-.5)) {
        std::printf("FAIL after %s: busy %d active %d air %d suit %d z %.2f floor %.2f\n",after,int(g.space.Busy()),int(g.active),
                    int(g.airborne),int(g.space.suit),p.z,floor);
        assert(false);
    }
}
// Down by parachute: he opens it himself after a few seconds, and lands.
void Fall(Game& g,const char* after)
{
    int i=0;
    for(;i<int(240./Dt) && g.airborne;i++) g.Step(i==int(3./Dt)?Pressed():none,Dt);
    if(g.airborne) { std::printf("FAIL after %s: still falling at %.0f m\n",after,g.Player().z); assert(false); }
    g.Step(none,Dt);   // and his own clothes are back
    Normal(g,after);
}
void Board(Game& g,const char* where)
{
    Ready(g);
    At(g,where);
    assert(g.space.AtLift(g));
    g.Step(Pressed(),Dt);
    assert(g.space.aboard && g.space.suit && g.space.Hidden() && (g.space.events&Spaceport::Suited));
}

void Layout()
{
    // The hatch the game knows is the one at the end of the arm; the lift below is on open ground.
    const Nook& h=Find("luik");
    assert(std::abs(SpaceInside.x+h.x-Spaceport::HatchX)<.01 && std::abs(SpaceInside.y+h.y-Spaceport::HatchY)<.01 && std::abs(h.z-Spaceport::HatchZ)<.01);
    Game g=Fresh();
    assert(std::abs(g.Floor(Spaceport::HatchX,Spaceport::HatchY-1.,Spaceport::HatchZ+.5)-Spaceport::HatchZ)<.01);
    assert(std::abs(g.Floor(Spaceport::LiftX,Spaceport::LiftY,Ground+2.)-Ground)<.1);
    assert(std::abs(g.Floor(Spaceport::LandX-4.5,Spaceport::LandY,Ground+4.)-Ground-Spaceport::CushionHigh)<.1);
    // Nothing grows on the buildings, and the land under them is level.
    for(const char* id:{"knop","pak","galerij","toren","dakkijker","rookkleur"}) {
        const Nook& n=Find(id);
        assert(Launching(SpaceInside.x+n.x,SpaceInside.y+n.y));
    }
    for(double x=-60.;x<=30.;x+=10.) for(double y=-228.;y<=162.;y+=10.) assert(std::abs(Terrain(RocketX+x,RocketY+y)-Ground)<.05);
    std::puts("PASS  launch centre: hatch, lift and landing ground where the game expects them, on level land");
}

// The boosters that are home stand on their circles as solid as they look: he cannot walk through the hull, up a leg he can, and whoever stood under one when it
// came down walks out of it.
void Boosters()
{
    int wrong=0;          // says everything that is wrong, not only the first
#define HOLDS(...) do { if(!(__VA_ARGS__)) { ++wrong; const Pose& him=g.Player(); std::printf("  NOT (line %d, he at %.2f %.2f %.2f): %s\n",__LINE__,him.x-RocketX,him.y-RocketY,him.z-Ground,#__VA_ARGS__); } } while(false)
    Game g=Fresh(); auto& s=g.space;
    const auto Put=[&](double x,double y) { Pose p; p.x=x; p.y=y; p.z=g.Floor(x,y,Ground+.5); g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.airborne=false; };
    const auto Go=[&](double x,double y,double most) { bool there=false; for(double t=0.;t<most && !there;t+=Dt) { const Pose& me=g.Player(); Control c; c.go=1.; c.viewYaw=std::atan2(y-me.y,x-me.x); g.Step(c,Dt); there=std::hypot(x-me.x,y-me.y)<.4; } return there; };
    const auto Rest=[&](double most) { for(double t=0.;t<most;t+=Dt) { Control c; g.Step(c,Dt); } };
    for(int i=0;i<2;i++) {
        const double X=Spaceport::PadX[i],Y=Spaceport::PadY[i],D=std::sqrt(.5);
        Put(X+.6,Y); s.stage=Spaceport::Away; s.clock=1e6; s.apart=Spaceport::SideDown-.2; Rest(4.);           // the wind of the flame carries him out from under it
        { const Pose& me=g.Player(); HOLDS(std::hypot(me.x-X,me.y-Y)>Spaceport::Hull+1. && !g.airborne && s.stands[0] && s.stands[1]); }
        Put(X+.6,Y); s.stands={}; Rest(.3); HOLDS(!s.stands[size_t(i)] && s.stands[size_t(1-i)]);                // and who joins a friend whose booster stands there already
        HOLDS(Go(X,Y-13.,9.)); HOLDS(s.stands[size_t(i)]);
        HOLDS(g.Obstructed(X,Y,Ground+.03,.3) && g.Obstructed(X,Y,Ground+30.,.3) && g.Obstructed(X+4.*D,Y+4.*D,Ground+.03,2.) && !g.Obstructed(X,Y-8.,Ground+.03,.3));
        HOLDS(!Go(X,Y,6.)); { const Pose& me=g.Player(); HOLDS(std::hypot(me.x-X,me.y-Y)>Spaceport::Hull); }
        Put(X+13.*D,Y+13.*D); HOLDS(Go(X+3.4*D,Y+3.4*D,12.)); Rest(.4);
        { const Pose& me=g.Player(); std::printf("  booster %d: at the top of a leg he stands at %.2f\n",i,me.z-Ground); HOLDS(std::abs(me.z-Spaceport::LegHigh(std::hypot(me.x-X,me.y-Y)))<.12); }
        HOLDS(Go(X,Y+13.,12.)); Rest(1.); HOLDS(std::abs(g.Player().z-Ground)<.1);
        Put(X,Y+6.); Go(X+6.,Y,3.); { const Pose& me=g.Player(); HOLDS(me.y-Y>me.x-X); }                 // not straight through a leg
        s.stage=Spaceport::Waiting; s.made=2.9; s.apart=-1.; Rest(.2); HOLDS(!s.stands[size_t(i)] && !g.Obstructed(X,Y,Ground+.03,.3));
    }
    // The rocket itself, for whoever comes flying: not through it, past it on both sides, and the hatch stays open.
    Ready(g); Put(RocketX,RocketY-60.); Rest(.2); HOLDS(s.stands[2]);
    using P=Spaceport; for(double up:{1.,20.,50.,66.}) HOLDS(g.Obstructed(RocketX,RocketY,P::Table+up,2.) && !g.Obstructed(RocketX,RocketY+9.,P::Table+up,2.));
    HOLDS(g.Obstructed(RocketX+P::SideX,RocketY,P::Table+20.,2.) && !g.Obstructed(RocketX+P::SideX,RocketY,P::Table+50.,1.));
    // Out of the capsule while it still hangs under its parachutes: it comes down after him, stays, and is no air either. Far away it is gone.
    s.clock=1e6; s.trip=P::Returning; s.tripClock=P::Glow+1.; s.driftX=3.; s.driftY=-2.; s.Land(g); HOLDS(s.trip==P::Grounded && s.rest>=P::Glow && !s.stands[3]);
    const double cx=P::LandX+3.,cy=P::LandY-2.; HOLDS(P::CapsuleAt(s.rest,3.,-2.).z>Ground+P::CushionHigh+20. && !g.Obstructed(cx,cy,Ground+P::CushionHigh+.05,.3));
    Put(cx-9.,cy); Rest(P::Bounce+5.-s.rest); HOLDS(s.stands[3] && std::abs(P::CapsuleAt(s.rest,3.,-2.).z-Ground-P::CushionHigh)<.01 && g.Obstructed(cx,cy,Ground+P::CushionHigh+.05,.3));
    HOLDS(!Go(cx,cy,6.)); { const Pose& me=g.Player(); HOLDS(std::hypot(me.x-cx,me.y-cy)>2.4); }
    Put(P::LandX-200.,P::LandY); Rest(.2); HOLDS(s.rest<0. && !s.stands[3]);
    assert(wrong==0);
#undef HOLDS
    std::puts("PASS  boosters: solid as they stand, up a leg he walks, and nobody is caught in one");
}

// The two islands where the boosters come down: a floor everywhere he sees one, and he walks from the path over both of them, down the steps to the sea and back.
void Islands()
{
    Game g=Fresh(); int holes=0,looked=0;
    for(int i=0;i<2;i++) for(double u=-16.7;u<16.8;u+=.35) for(double v=-16.7;v<16.8;v+=.35) if(std::hypot(u,v)<16.7) {
        const double x=Spaceport::PadX[i]+u,y=Spaceport::PadY[i]+v; ++looked; if(std::abs(g.Floor(x,y,Ground+.4)-Ground)<.05 && (std::hypot(u,v)>15.5 || !g.Obstructed(x,y,Ground+.03,.28))) continue;       // (at the rim stand the railings of the walkway)
        if(holes++<12) std::printf("  island %d: no floor at (%.1f,%.1f): %.2f\n",i,u,v,g.Floor(x,y,Ground+.4));
    }
    std::printf("  %d places on the landing islands, %d without a floor\n",looked,holes); assert(holes==0);
    Pose p; p.x=RocketX+96.; p.y=RocketY+188.; p.z=g.Floor(p.x,p.y,Ground+.5); p.yaw=1.5707963; g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.airborne=false;
    static const double way[][3]={{96.,195.,3.},{110.,206.,3.},{112.,224.,3.},{112.,266.,3.},{112.,285.,3.},{98.,285.,3.},{91.5,285.,1.2},{98.,285.,3.},{112.,285.,3.},{112.,224.,3.},{96.,195.,3.},{96.,186.,3.}};
    for(const auto& to:way) {
        const double x=RocketX+to[0],y=RocketY+to[1]; bool there=false;
        for(double t=0.;t<40. && !there;t+=Dt) { const Pose& me=g.Player(); Control c; c.go=1.; c.viewYaw=std::atan2(y-me.y,x-me.x); g.Step(c,Dt); there=std::hypot(x-me.x,y-me.y)<.5; }
        const Pose& me=g.Player();
        if(!there || std::abs(me.z-to[2])>.5) { std::printf("FAIL islands: on his way to (%.1f,%.1f) he is at (%.2f,%.2f,%.2f)\n",to[0],to[1],me.x-RocketX,me.y-RocketY,me.z); assert(false); }
    }
    std::puts("PASS  landing islands: a floor everywhere, on foot from the path to the sea steps and back");
}

void Button()
{
    Game g=Fresh();
    Ready(g);
    At(g,"knop");
    assert(g.space.AtButton(g));
    g.space.events=0;
    g.Step(Pressed(),Dt);
    assert(g.space.stage==Spaceport::Counting && std::abs(g.space.clock-Spaceport::Count)<.1 && (g.space.events&Spaceport::Button) && g.space.presses==1);
    // He watches it go through the window, and it comes back by itself.
    int seen=0;
    for(int i=0;i<int(200./Dt) && !(g.space.events&Spaceport::Touchdown);i++) { g.Step(none,Dt); seen|=1<<g.space.stage; }
    assert(seen==31 && g.space.flights==1 && !g.space.Busy());
    Normal(g,"the button");
    // The suit: on, off.
    At(g,"pak");
    assert(g.space.AtSuit(g));
    g.Step(Pressed(),Dt); assert(g.space.suit);
    g.Step(Pressed(),Dt); assert(!g.space.suit);
    // Starting again from the menu keeps the rooms: the button still works afterwards.
    const size_t spots=g.spots.size(), stairs=g.stairs.size(), lifts=g.chutes.size();
    g.Restart();
    assert(g.spots.size()==spots && g.stairs.size()==stairs && g.chutes.size()==lifts && spots>0);
    Ready(g);
    At(g,"knop");
    assert(g.space.AtButton(g));
    g.Step(Pressed(),Dt);
    assert(g.space.stage==Spaceport::Counting);
    std::puts("PASS  the big red button starts a launch; the suit goes on and off; both still work after starting again");
}

void Hatch()
{
    // In at the top of the tower, and out again there before it goes.
    Game g=Fresh();
    Board(g,"luik");
    assert(g.space.hatch);
    Go(g,1.);
    g.Step(Pressed(),Dt);
    assert(!g.space.aboard && std::abs(g.Player().z-Spaceport::HatchZ)<.1);
    g.space.suit=false;
    Go(g,1.);
    Normal(g,"getting out at the hatch");
    std::puts("PASS  in and out at the hatch on top of the tower");
}

void Leave()
{
    // Before the engines light: back where he came in.
    {
        Game g=Fresh();
        Board(g,"lift");
        g.Step(Pressed(),Dt);
        assert(!g.space.aboard && std::hypot(g.Player().x-Spaceport::LiftX,g.Player().y-Spaceport::LiftY)<2.);
        g.space.suit=false;
        Go(g,1.);
        Normal(g,"getting out on the pad");
    }
    // After ignition, low, high, higher than the rocket ever goes alone: out with the parachute.
    for(double at:{-1.,60.,800.,5000.}) {
        Game g=Fresh();
        Board(g,"lift");
        if(at<0.) { for(int i=0;i<int(60./Dt) && !(g.space.stage==Spaceport::Counting && g.space.clock<1.);i++) g.Step(none,Dt); }
        else for(int i=0;i<int(120./Dt) && !(g.space.stage==Spaceport::Rising && g.space.height>at);i++) g.Step(none,Dt);
        assert(g.space.aboard);
        g.Step(Pressed(),Dt);
        for(int i=0;i<int(30./Dt) && g.space.aboard;i++) g.Step(none,Dt);
        assert(!g.space.aboard && g.skydive && g.space.trips==1 && g.Player().z<Spaceport::Seat+Spaceport::TopHeight+1.);
        char what[64]; std::snprintf(what,sizeof what,"jumping out at %.0f m",at);
        Fall(g,what);
    }
    // The reset button at every moment of the flight.
    for(double at:{-1.,60.,2000.,-2.,-3.}) {
        Game g=Fresh();
        Board(g,"lift");
        if(at==-1.) Go(g,9.);
        else if(at>0.) for(int i=0;i<int(120./Dt) && !(g.space.stage==Spaceport::Rising && g.space.height>at);i++) g.Step(none,Dt);
        else {
            for(int i=0;i<int(120./Dt) && g.space.trip!=Spaceport::Floating;i++) g.Step(none,Dt);
            if(at==-3.) { Leave(g); Go(g,5.); assert(g.space.trip==Spaceport::Returning); }
        }
        Control reset; reset.reset=true;
        g.Step(reset,Dt);
        Go(g,1.);
        Normal(g,"the reset button");
    }
    // The map takes him anywhere, also from the station.
    {
        Game g=Fresh();
        Board(g,"lift");
        for(int i=0;i<int(120./Dt) && g.space.trip!=Spaceport::Floating;i++) g.Step(none,Dt);
        assert(g.space.trip==Spaceport::Floating);
        g.Teleport(-1500.,-1500.,0.);
        Go(g,1.);
        Normal(g,"the map");
        assert(std::hypot(g.Player().x+1500.,g.Player().y+1500.)<60.);
    }
    std::puts("PASS  out at every moment: on the pad, with the parachute, the reset button, the map");
}

void Trip()
{
    Game g=Fresh();
    for(int i=0;i<5;i++) g.AddPickup(Item::Star,Spaceport::StationX+SpaceStars[i][0],Spaceport::StationY+SpaceStars[i][1],Spaceport::StationZ+SpaceStars[i][2]);
    Board(g,"lift");
    const int trips=g.space.trips;
    int steps=0;
    for(;steps<int(120./Dt) && g.space.trip!=Spaceport::Floating;steps++) g.Step(none,Dt);
    std::printf("  at the station %.0f s after boarding\n",steps*Dt);
    assert(g.space.trip==Spaceport::Floating && !g.space.aboard && !g.space.Hidden() && g.space.suit);
    const auto away=[&] { const Pose& p=g.Player(); return std::sqrt(std::pow(p.x-Spaceport::StationX,2)+std::pow(p.y-Spaceport::StationY,2)+std::pow(p.z-Spaceport::StationZ,2)); };
    // Out of the hall through the door in its roof: where he came in, straight up.
    const auto Swim=[&](double x,double y,double z,double reach) {
        for(int k=0;k<int(60./Dt);k++) {
            const Pose& p=g.Player(); const double dx=Spaceport::StationX+x-p.x,dy=Spaceport::StationY+y-p.y,dz=Spaceport::StationZ+z-p.z-.6,flat=std::hypot(dx,dy);
            if(std::hypot(flat,dz)<reach) return true;
            Control c; c.viewYaw=std::atan2(dy,dx); c.go=std::min(1.,flat/4.); c.up=std::clamp(dz/3.,-1.,1.); g.Step(c,Dt);
        }
        return false;
    };
    for(const auto& s:{std::array{0.,0.,0.,1.},std::array{0.,0.,12.6,1.},std::array{11.,-11.,12.6,2.},std::array{9.,-9.,9.5,2.}})
        if(!Swim(s[0],s[1],s[2],s[3])) { const Pose& p=g.Player(); std::printf("FAIL he does not get to %.0f %.0f %.0f: he is at %.1f %.1f %.1f\n",s[0],s[1],s[2],p.x-Spaceport::StationX,p.y-Spaceport::StationY,p.z+.6-Spaceport::StationZ); assert(false); }
    // He swims off as fast as he can, straight away from it: he is drawn back, and never gets lost.
    Control out; out.go=1.; out.boost=true; out.viewYaw=0.;
    double farthest=0.;
    for(int i=0;i<int(90./Dt);i++) { g.Step(out,Dt); farthest=std::max(farthest,away()); }
    Go(g,40.);
    std::printf("  swam out to %.0f m, back at %.0f m\n",farthest,away());
    assert(farthest<Spaceport::Roam*2.+1. && away()<Spaceport::Roam*1.3);
    // Up, down, every way: and straight into the station, which stays solid.
    for(int k=0;k<5;k++) {
        Control c; c.up=k%2?1.:-1.; c.go=.5;
        c.viewYaw=k*1.3;
        Go(g,6.,c);
    }
    // To every star in turn, over the top of the station.
    const int before=g.stars;
    for(int i=0;i<5;i++) {
        const double hand=SpaceStars[i][1]<0.?-1.:1.; Swim(SpaceStars[i][0]*.5,hand*24.,10.,3.);
        const double tx=Spaceport::StationX+SpaceStars[i][0],ty=Spaceport::StationY+SpaceStars[i][1],tz=Spaceport::StationZ+SpaceStars[i][2]-1.;
        for(int k=0;k<int(80./Dt) && g.stars==before+i;k++) {
            const Pose& p=g.Player();
            Control c;
            c.viewYaw=std::atan2(ty-p.y,tx-p.x);
            const double flat=std::hypot(tx-p.x,ty-p.y);
            c.go=std::min(1.,flat/6.); c.up=std::clamp((tz-p.z)/4.,-1.,1.);
            g.Step(c,Dt);
            // Never inside a wall.
            assert(Ruimte::Hull(p.x-Spaceport::StationX,p.y-Spaceport::StationY,p.z+.6-Spaceport::StationZ)>.35);
        }
    }
    std::printf("  %d of 5 space stars\n",g.stars-before);
    assert(g.stars==before+5);
    // The button up there is a puff, wherever he is and however often he presses: it never ends his trip by accident.
    for(int k=0;k<60;k++) { g.Step(Pressed(),Dt); assert(g.space.trip==Spaceport::Floating); Control c; c.viewYaw=k*.7; c.go=k%3?1.:0.; Go(g,.3,c); }
    { const Pose p=g.Player(); if(!Swim(p.x-Spaceport::StationX,p.y-Spaceport::StationY,-26.,3.) || !Swim(0.,0.,-24.,3.) || !Swim(0.,0.,-16.,1.)) { std::printf("FAIL he does not get back to the capsule: %.1f %.1f %.1f\n",g.Player().x-Spaceport::StationX,g.Player().y-Spaceport::StationY,g.Player().z-Spaceport::StationZ); assert(false); } }
    for(int i=0;i<int(4./Dt) && g.ruimte.Near(g)!=Ruimte::Offer::Home;i++) g.Step({},Dt);
    assert(g.ruimte.Near(g)==Ruimte::Offer::Home);
    // Home: one button, the capsule glows, the parachutes open, it lands, he steps out.
    g.space.events=0;
    g.Step(Pressed(),Dt);
    assert(g.space.trip==Spaceport::Returning && g.space.Hidden() && (g.space.events&Spaceport::Homebound));
    int events=0; double low=1e9;
    for(steps=0;steps<int(60./Dt) && g.space.trip==Spaceport::Returning;steps++) { g.Step(none,Dt); events|=g.space.events; low=std::min(low,g.space.Capsule().z); }
    std::printf("  home %.0f s after leaving the station\n",steps*Dt);
    assert((events&Spaceport::Parachutes) && (events&Spaceport::Landed) && g.space.trips==trips+1 && low>Ground);
    Go(g,1.);
    Normal(g,"coming home");
    assert(std::hypot(g.Player().x-Spaceport::LandX,g.Player().y-Spaceport::LandY)<8. && std::abs(g.Player().z-Ground-Spaceport::CushionHigh)<.2);
    // The rocket is back on its pad and flies again.
    for(int i=0;i<int(200./Dt) && g.space.stage!=Spaceport::Waiting;i++) g.Step(none,Dt);
    assert(g.space.stage==Spaceport::Waiting && g.space.height==0.);
    // Once more, and this time he skips the ride home.
    Board(g,"lift");
    for(int i=0;i<int(120./Dt) && g.space.trip!=Spaceport::Floating;i++) g.Step(none,Dt);
    // Whoever keeps hammering the button when he arrives stays up there.
    for(int k=0;k<12;k++) { g.Step(Pressed(),Dt); Go(g,.35); assert(g.space.trip==Spaceport::Floating); }
    if(!Swim(0.,0.,0.,1.5) || !Swim(0.,0.,-5.,1.2)) { std::puts("FAIL he does not find the hatch"); assert(false); }
    Leave(g); Go(g,3.); g.Step(Pressed(),Dt); assert(g.space.trip==Spaceport::Returning);        // not by accident: first the sky glows
    Go(g,Spaceport::Glow); g.Step(Pressed(),Dt);
    Go(g,1.);
    Normal(g,"skipping the ride home");
    std::puts("PASS  to the space station, swim around it, every space star, and home in the capsule");
}
}

// Where every part of the rocket is, all the way round: nothing jumps, the boosters stand on their circles, the arms are closed when they hold it, the nose
// comes up out of its shaft and stands where it belongs; and nothing flies through the tower or through something else.
void Parts()
{
    Game g=Fresh();
    Spaceport::Loose was[4]; bool begun=false; double worst=0.,hook=0.,way=0.; int stage=-1; double tower=1e9,sides=1e9; unsigned seen=0;
    g.fleet[Foot]={RocketX-150.,RocketY+20.,Ground,0.};
    for(int i=0;i<int(420./Dt);i++) {
        g.Step(none,Dt); const Spaceport& s=g.space; seen|=s.events; g.space.events=0;
        const Spaceport::Loose now[4]={s.Body(),s.Side(0),s.Side(1),s.Nose()};
        const double fast=s.speed*Dt;
        if(begun) for(int k=0;k<4;k++) if(was[k].seen && now[k].seen) {
            const double step=std::hypot(std::hypot(now[k].x-was[k].x,now[k].y-was[k].y),now[k].z-was[k].z),allowed=s.stage==Spaceport::Rising?fast+7.:s.stage==Spaceport::Landing?9.:7.;
            if(step>allowed) { std::printf("FAIL part %d steps %.1f m in stage %d at %.1f s (made %.2f, apart %.2f)\n",k,step,int(s.stage),s.clock,s.made,s.apart); assert(false); }
            if(s.stage==Spaceport::Waiting) worst=std::max(worst,step);
        }
        if(begun && s.stage==Spaceport::Waiting) { hook=std::max(hook,std::abs(s.HookHigh()-was[0].legs)); way=std::max(way,std::abs(s.CraneWay()-was[1].legs)); }
        // The boosters keep away from the tower, from each other and from the body until they hang on it again.
        for(int k=0;k<2;k++) { const auto& b=now[k+1]; if(b.z<Ground+100.) tower=std::min(tower,std::max(std::abs(b.x-RocketX)-5.,std::abs(b.y-Spaceport::TowerY)-5.)-2.4); }
        if(s.apart>=0.) sides=std::min(sides,std::hypot(std::hypot(now[1].x-now[2].x,now[1].y-now[2].y),now[1].z-now[2].z));
        for(int k=0;k<4;k++) was[k]=now[k];
        was[0].legs=s.HookHigh(); was[1].legs=s.CraneWay(); begun=true;
        if(int(s.stage)!=stage) { stage=s.stage; if(stage==Spaceport::Counting) for(int k=1;k<4;k++) assert(now[k].seen && std::abs(now[k].z-(k==3?Spaceport::Table+Spaceport::NoseFoot:Spaceport::Table))<.01); }
        if(s.stage==Spaceport::Landing && s.clock>Spaceport::Held) assert(s.ArmsOpen()<1. && std::abs(s.height-s.ArmsHigh())<.05);
    }
    std::printf("  putting it together: largest step %.2f m, the hook %.2f m, the crane %.3f rad; boosters %.1f m from the tower, %.1f m from each other; flights %d\n",worst,hook,way,tower,sides,g.space.flights);
    assert(tower>3. && sides>6. && hook<1.2 && way<.05 && g.space.flights>=2);
    for(unsigned e:{Spaceport::Parted,Spaceport::SidesDown,Spaceport::Clasped,Spaceport::NoseOn,Spaceport::SideOn}) assert(seen&e);
    std::puts("PASS  every part of the rocket goes up, comes home and is put together again");
}

// Under the engines, on the platform, on the table, beside the circles: the steam carries him off and he stands on his feet again. In the control room nothing happens.
void Steam()
{
    const double spots[][3]={{0.,0.,Ground+.1},{-12.,0.,Spaceport::Deck},{-20.,-24.,Spaceport::Deck},{14.,2.,Ground+.1},{-40.,3.,Ground+.1},{112.,205.,Ground+.1},{105.,212.,Ground+.1},{9.,137.1,Ground+.1}};
    for(int i=0;i<8;i++) {
        Game g=Fresh(); Ready(g); g.space.clock=.02; Go(g,.1); assert(g.space.stage==Spaceport::Counting); g.space.clock=5.;
        Pose p; p.x=RocketX+spots[i][0]; p.y=RocketY+spots[i][1]; p.z=g.Floor(p.x,p.y,spots[i][2]+.5); g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.airborne=false;
        double high=0.; unsigned seen=0; int leaps=0; for(int k=0;k<int(110./Dt);k++) { g.Step(none,Dt); high=std::max(high,g.Player().z-p.z); seen|=g.space.events; leaps+=(g.space.events&Spaceport::Blown)!=0; g.space.events=0; }
        const double away=std::hypot(g.Player().x-p.x,g.Player().y-p.y);
        std::printf("  at %.0f,%.0f: %s in %d leaps, %.0f m further, %.1f m up\n",spots[i][0],spots[i][1],seen&Spaceport::Blown?"blown":"not blown",leaps,away,high);
        assert(!g.airborne && ((seen&Spaceport::Blown)!=0)==(i<7) && (i==7?away<.5:away>6. && away<140.) && high<14. && leaps<=3);
    }
    std::puts("PASS  nobody stays under the flames");
}

// He steers the parachutes: onto the cushion, or beside it into the grass; it is always good.
void Chutes()
{
    for(int k=0;k<4;k++) {
        Game g=Fresh(); g.space.trip=Spaceport::Floating; g.space.suit=true; g.fleet[Foot]={Spaceport::StationX,Spaceport::StationY,Spaceport::StationZ-5.,0.}; g.Step(none,Dt); g.space.Return(g);
        Pose was=g.space.Capsule(); double worst=0.; for(int i=0;i<int(60./Dt) && g.space.trip==Spaceport::Returning;i++) { Control c; c.go=k>0 && k<3?1.:0.; c.steer=k==2?1.:0.; c.viewYaw=k*1.7; if(k==3) { c.go=i%60<30?1.:0.; c.viewYaw=i*.01; } g.Step(c,Dt); const Pose now=g.space.Capsule(); if(g.space.trip==Spaceport::Returning && g.space.tripClock>Spaceport::Glow) worst=std::max(worst,std::hypot(std::hypot(now.x-was.x,now.y-was.y),now.z-was.z)); was=now; }
        Go(g,1.); const double off=std::hypot(g.space.driftX,g.space.driftY); std::printf("  chutes %d: %.0f m from the middle, he stands at %.1f m, largest step %.2f m\n",k,off,g.Player().z-Ground,worst); assert(worst<2.5 && (k==0?off<.1:true) && off<=Spaceport::Drifts); Normal(g,"landing with the parachutes");
    }
    std::puts("PASS  he steers the capsule home");
}

// Two of them, each on his own computer: the news is late, their pictures do not go at the same pace. One sits on top, the other counts down in mission
// control; the rocket goes at the same moment for both. Then both on top; and home together.
struct Two
{
    Game a,b; double late=.09; std::vector<std::tuple<double,int,Werf::Note>> post; double now=100.; int step=0;
    Two():a(Fresh()),b(Fresh()) { a.words.me=0; b.words.me=1; a.werf.outside=b.werf.outside=true; a.werf.Settle(a); b.werf.Settle(b); }
    void Step(Control ca,Control cb,double dt=Dt)
    {
        now+=dt; ++step; a.werf.clock=now; b.werf.clock=now+.004;
        a.werf.others={{b.Player().x,b.Player().y,b.Player().z}}; b.werf.others={{a.Player().x,a.Player().y,a.Player().z}};
        for(auto& [at,to,n]:post) if(at<=now && to>=0) { (to?b:a).werf.Hear(n); to=-1; }
        std::erase_if(post,[](const auto& one) { return std::get<1>(one)<0; });
        a.Step(ca,dt); b.Step(cb,dt*.5); b.Step({},dt*.5);
        for(const auto& n:a.werf.told) post.push_back({now+late,1,n}); for(const auto& n:b.werf.told) post.push_back({now+late,0,n});
        a.werf.told.clear(); b.werf.told.clear();
    }
    double Gap() const { return a.space.stage!=b.space.stage?9.:std::abs(a.space.clock-b.space.clock); }
};
void Friends()
{
    const auto Expect=[](bool good,const char* what) { if(!good) { std::printf("FAIL together: %s\n",what); assert(false); } };
    for(int who=0;who<2;who++) {
        Two t; Game &top=who?t.b:t.a,&room=who?t.a:t.b; int guard=0;
        // The two rockets stand differently at first; within a few seconds they are the same.
        top.space.clock=40.; room.space.stage=Spaceport::Rising; room.space.clock=9.; room.space.height=400.; room.space.coat=3; room.space.hat=4;
        At(top,"lift"); At(room,"knop"); for(int i=0;i<30*8;i++) t.Step({},{}); Expect(t.Gap()<.1 && t.a.space.coat==t.b.space.coat && t.a.space.hat==t.b.space.hat,"they do not see the same rocket");
        room.space.hat=who?5:2; for(int i=0;i<30;i++) t.Step({},{}); Expect(t.a.space.hat==(who?5:2) && t.b.space.hat==t.a.space.hat,"the other does not see the new hat");
        while(!(top.space.stage==Spaceport::Waiting && top.space.clock>4.5 && top.space.Whole() && top.space.bridge>=1.) && ++guard<9000) t.Step({},{});
        Expect(guard<9000,"the rocket is never ready"); At(top,"lift"); At(room,"knop"); if(!top.space.AtLift(top)) std::printf("stage %d clock %.2f made %.1f bridge %.2f at %.1f %.1f %.1f, air %d, active %d\n",int(top.space.stage),top.space.clock,top.space.made,top.space.bridge,top.Player().x-Spaceport::LiftX,top.Player().y-Spaceport::LiftY,top.Player().z,int(top.airborne),int(top.active)); Expect(top.space.AtLift(top),"he cannot get in");
        const auto Step=[&](bool one,bool two) { if(who) t.Step(two?Pressed():none,one?Pressed():none); else t.Step(one?Pressed():none,two?Pressed():none); };
        Step(true,false); Expect(top.space.aboard,"he does not sit in it"); for(int i=0;i<30*3;i++) Step(false,false);
        Expect(room.space.mates[size_t(who)].aboard && room.space.stage==Spaceport::Counting && t.Gap()<.1 && room.space.hand && top.space.hand,"the other does not see him sitting there");
        // He counts: a number for every press, and both see it.
        int pressed=0; for(;room.space.clock>4. && pressed<20;pressed++) { const double before=std::ceil(room.space.clock-1e-6); Step(false,true); Expect(std::ceil(room.space.clock-1e-6)<=before-1.,"a press is no number"); for(int i=0;i<9;i++) Step(false,false); Expect(t.Gap()<.12,"they count differently"); }
        double worst=0.,apart=0.; int still=0; for(int i=0;i<30*24;i++) { Step(false,false); if(t.a.space.stage!=t.b.space.stage) ++still; else if(t.a.space.stage==Spaceport::Rising && t.a.space.height<2400.) worst=std::max(worst,std::abs(t.a.space.height-t.b.space.height)); apart=std::max(apart,std::abs(t.a.space.apart-t.b.space.apart)); if(t.a.space.stage==Spaceport::Rising && t.a.space.height>2400.) break; }
        std::printf("%d on top: %d presses, the rockets at most %.1f m apart, %d pictures in another part, boosters %.2f s\n",who,pressed,worst,still,apart);
        Expect(pressed>=5 && worst<60. && still<10,"it does not go at the same moment");
        for(int i=0;i<30*90 && top.space.trip!=Spaceport::Floating;i++) Step(false,false); Expect(top.space.trip==Spaceport::Floating,"he does not arrive"); Expect(!room.space.Busy(),"and takes the other along");
        for(int i=0;i<30*8;i++) Step(false,false); Expect(t.Gap()<.1,"afterwards they are not the same again");
        top.space.Return(top); for(int i=0;i<30*3;i++) Step(false,false); Expect(room.space.Homing(who,room.werf.clock)>2.5,"nobody sees him coming home");
        for(int i=0;i<30*50 && top.space.trip!=Spaceport::Grounded;i++) Step(false,false); Expect(room.space.Homing(who,room.werf.clock)<0. || top.space.trip==Spaceport::Grounded,"he never lands");
    }
    // Both on top, both to the station, both home in one capsule.
    Two t; int guard=0; At(t.a,"lift"); At(t.b,"lift"); while(!(t.Gap()<.1 && t.a.space.stage==Spaceport::Waiting && t.a.space.clock>4.5 && t.a.space.Whole() && t.a.space.bridge>=1. && t.b.space.bridge>=1.) && ++guard<9000) t.Step({},{});
    At(t.a,"lift"); At(t.b,"lift"); t.Step(Pressed(),{}); for(int i=0;i<40;i++) t.Step({},{}); t.Step({},Pressed()); for(int i=0;i<30*4;i++) t.Step({},{});
    Expect(t.a.space.aboard && t.b.space.aboard && t.a.space.Together() && t.b.space.Together() && !t.a.space.hand,"they do not sit beside each other"); double worst=0.; double docked[2]{};
    for(int i=0;i<30*120 && !(t.a.space.trip==Spaceport::Floating && t.b.space.trip==Spaceport::Floating);i++) { t.Step({},{}); if(t.a.space.aboard && t.b.space.aboard) worst=std::max(worst,std::abs(t.a.space.height-t.b.space.height)); if(t.a.space.aboard) docked[0]=t.now; if(t.b.space.aboard) docked[1]=t.now; }
    std::printf("both on top: at most %.1f m apart, they dock %.2f s after each other\n",worst,std::abs(docked[0]-docked[1])); Expect(t.a.space.trip==Spaceport::Floating && t.b.space.trip==Spaceport::Floating && worst<60.,"they do not go up together");
    for(int i=0;i<30*5;i++) t.Step({},{}); t.b.space.Return(t.b); for(int i=0;i<30*3;i++) t.Step({},{}); t.a.space.Return(t.a); for(int i=0;i<30*2;i++) t.Step({},{});
    Expect(t.a.space.Together() && t.b.space.Together() && std::abs(t.a.space.tripClock-t.b.space.tripClock)<.1,"they do not sit in one capsule");
    for(int i=0;i<30*50 && (t.a.space.Busy() || t.b.space.Busy());i++) t.Step({},{}); t.Step({},{}); Normal(t.a,"home together"); Normal(t.b,"home together");
    // The other goes away in the middle of it: whoever is left goes on alone.
    t.a.werf.outside=false; for(int i=0;i<30*3;i++) t.Step({},{}); Expect(!t.a.space.Together() && !t.a.space.hand,"he waits for somebody who has gone");
    std::puts("together PASS");
}

int main(int n,char** a)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const std::pair<const char*,void(*)()> all[]={{"plan",Layout},{"eilanden",Islands},{"zijden",Boosters},{"knop",Button},{"luik",Hatch},{"weg",Leave},{"reis",Trip},{"delen",Parts},{"stoom",Steam},{"parachute",Chutes},{"samen",Friends}};
    for(const auto& [name,run]:all) { bool mine=n<2; for(int i=1;i<n;i++) mine|=!std::strcmp(a[i],name); if(mine) run(); }          // Space weg reis: only those
    std::puts("SPACE PASS");
}
