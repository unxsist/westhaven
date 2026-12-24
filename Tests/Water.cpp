// The water and what floats on it: waves, hulls, wakes, storms, and the table of every boat against what it was.
#include "Measure.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include <algorithm>
#include <cassert>
#include <chrono>
using namespace measure;

namespace
{
constexpr double Pi=3.14159265358979;
// The old simulation, measured with the same sums: top quick boost back coastTime coast brakeTime brake turnStill turnFast circle lean
struct Row { const char* id; Sailing was; };
const Row Table[]={
    {"Boat",{27.00,1.63,39.15,-10.00,1.63,22.6,0.75,10.0,1.120,0.680,39.7,0.190}},
    {"Tecnomar",{39.00,1.85,56.55,-10.00,2.38,47.3,1.08,21.0,1.075,0.555,70.2,0.190}},
    {"Waverunner",{33.00,1.57,47.85,-10.00,2.02,33.9,0.92,15.0,1.400,0.781,42.2,0.190}},
    {"SeaRay",{24.00,2.17,34.80,-10.00,1.45,17.9,0.67,7.9,0.896,0.569,42.2,0.190}},
    {"Yacht",{19.00,2.15,27.55,-10.00,1.13,11.2,0.52,4.9,0.806,0.554,34.3,0.190}},
    {"Ferry",{14.00,2.53,20.30,-10.00,0.82,6.0,0.38,2.7,0.560,0.419,33.4,0.190}},
    {"Sail",{12.00,2.17,17.40,-10.00,0.70,4.4,0.33,2.0,0.952,0.739,16.2,0.190}}};
double Above(const Game& g) { const Pose& p=g.Player(); return p.z-g.Water(p.x,p.y); }

void waves()
{
    const struct { const char* name; double x,y; } spots[]={{"open sea",Open().x,Open().y},{"bay",-420.,1040.},{"his jetty",-575.,526.},{"harbour pier",PierX+7.,172.},{"west lake",Lakes[0].x+40.,Lakes[0].y+60.},{"cruise ship",LinerX-26.,LinerY}};
    std::puts("   waves, m above and below still water       fine day        rain         storm");
    for(const auto& s:spots) {
        std::printf("   %-36s",s.name);
        double was=0.;
        for(double wind:{.22,.55,1.}) {
            double low=0.,high=0.,steep=0.;
            for(int i=0;i<6000;i++) { const double t=i*.1; const Swell w=Seaway(s.x+(i%7)*3.,s.y+(i%5)*4.,t,wind); low=std::min(low,w.z); high=std::max(high,w.z); steep=std::max(steep,std::hypot(w.sx,w.sy)); }
            std::printf(" %5.2f..%4.2f",low,high);
            assert(high-low>=was && steep<.5 && high<1.6 && low>-1.4);
            was=high-low;
        }
        std::puts("");
    }
    // The higher the wind the higher the sea; on the beach nothing, and under every deck there is room.
    for(int i=0;i<3000;i++) {
        const double t=i*.2;
        assert(Seaway(BeachX-110.,BeachY,t,1.).z==0. || Terrain(BeachX-110.,BeachY)<0.);
        assert(std::abs(Seaway(LinerX,LinerY+20.,t,1.).z)<.01);
        assert(Seaway(-588.,526.,t,1.).z<.6);
    }
    // The slope belongs to the height, and nothing jumps from one place or moment to the next.
    double worst=0.;
    for(int i=0;i<40000;i++) {
        const double x=-3000.+std::fmod(i*137.31,6000.),y=-3000.+std::fmod(i*71.77,6000.),t=i*.37;
        const Swell a=Seaway(x,y,t,1.),b=Seaway(x+.02,y,t,1.),c=Seaway(x,y,t+1./120.,1.);
        assert(std::abs(b.z-a.z)<.02*.75 && std::abs(c.z-a.z)<.05);
        worst=std::max(worst,std::abs((b.z-a.z)/.02-a.sx));
    }
    assert(worst<.3);
    // Pools are flat.
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.weather.Set(Climate::Storm,12.);
    int pools=0;
    for(const Basin& b:g.basins) { const double x=b.x,y=b.y,z=b.level-.2; if(const Basin* p=g.Pool(x,y,z)) { ++pools; assert(g.Water(x,y,z)==p->level); } }
    assert(pools>0);
    std::puts("PASS  waves: higher with the wind, flat in pools, nothing on the beach and beside the ship, smooth everywhere");
}

void rest()
{
    std::puts("   at rest in the bay        depth m   tilt rad     open sea, storm: tilt    up and down against the water");
    for(const char* id:Boats) {
        Control none;
        Game g=Seated(id,{-420.,1040.,Afloat,.6},.2);
        for(int i=0;i<60*20;i++) g.Step(none,Dt);
        double deep=0.,tilt=0.; Pose last=g.Player(); double shake=0.;
        for(int i=0;i<60*20;i++) {
            g.Step(none,Dt);
            const Pose& p=g.Player();
            deep+=Above(g)/1200.; tilt=std::max(tilt,std::max(std::abs(p.pitch),std::abs(p.bank)));
            shake=std::max(shake,std::abs(p.z-last.z)); last=p;
        }
        assert(std::abs(deep-Afloat)<.12 && tilt<.09 && shake<.012 && !g.airborne);
        Game s=Seated(id,Open(),1.);
        for(int i=0;i<60*8;i++) s.Step(none,Dt);
        double roll=0.,low=9.,high=-9.;
        for(int i=0;i<60*60;i++) { s.Step(none,Dt); const Pose& p=s.Player(); roll=std::max(roll,std::max(std::abs(p.pitch),std::abs(p.bank))); low=std::min(low,Above(s)); high=std::max(high,Above(s)); }
        std::printf("   %-24s %7.2f %9.3f %24.2f %14.2f..%.2f\n",id,deep,tilt,roll,low,high);
        assert(roll>.02 && roll<.45 && low>-1.3 && high<1.6);
    }
    std::puts("PASS  floating: every boat lies at its own depth, hardly moves in the bay and rolls with the sea");
}

// Left alone on flat water a hull comes to rest from any push, and never gains anything.
void quiet()
{
    for(const char* id:Boats) {
        Game g; Pose p{0.,0.,Afloat+.9,.3,.25,.3}; Buoy h; h.nod=.6; h.roll=-.8;
        g.weather.wind=0.;
        const Model& m=ModelAt(FindModel(id)); const Keel k=KeelOf(m);
        // In a pool of its own: the middle of the island, where the chart has no waves at all.
        p.x=-60.; p.y=300.;
        double before=1.e9,now=0.;
        for(int i=0;i<120*14;i++) {
            g.HeaveForTest(p,h,m.length,m.width,k,1./120.);
            const double e=15.*std::abs(p.z-Afloat)+.5*p.vz*p.vz+2.*(p.pitch*p.pitch+p.bank*p.bank)+h.nod*h.nod+h.roll*h.roll;
            now=std::max(now,e);
            if(i%240==239) { assert(now<=before*1.001+1.e-6); before=now; now=0.; }
        }
        assert(std::abs(p.z-Afloat)<.004 && std::abs(p.vz)<.002 && std::abs(p.pitch)<.002 && std::abs(p.bank)<.002 && std::abs(h.nod)+std::abs(h.roll)<.004);
    }
    std::puts("PASS  damping: pushed, tilted and dropped, every hull loses its energy and lies still");
}

void storm()
{
    std::puts("   ten minutes in a storm    tilt rad   in the air   jumps/min   deepest m   highest m   seconds under way");
    for(const char* id:Boats) {
        Game g=Seated(id,Open(),1.);
        double tilt=0.,low=9.,top=0.,fast=0.; int air=0,hops=0,steps=0; bool was=false;
        for(int i=0;i<60*600;i++) {
            Control c; const double t=i/60.;
            c.go=std::fmod(t,40.)<32.?1.:0.; c.steer=std::fmod(t,17.)<4.?(int(t/17.)%2?1.:-1.)*.8:0.; c.boost=std::fmod(t,40.)>20.;
            Pose& p=g.fleet[Garage];
            // Round and round over the same deep water.
            const Pose sea=Open(); if(std::hypot(p.x-sea.x,p.y-sea.y)>900.) c.steer=std::clamp(Wrap(std::atan2(sea.y-p.y,sea.x-p.x)-p.yaw)*2.,-1.,1.);
            g.weather.hold=1.e9;
            g.Step(c,Dt);
            assert(g.active==Garage && g.Sailing() && !g.Splashing());
            const Pose& q=g.Player();
            assert(std::isfinite(q.z) && std::isfinite(q.pitch) && std::isfinite(q.bank) && g.hulls[Garage].fresh==false);
            top=std::max(top,Above(g)); fast=std::max(fast,std::abs(q.vz));
            tilt=std::max(tilt,std::max(std::abs(q.bank),std::abs(q.pitch))); low=std::min(low,Above(g));
            air+=g.airborne; hops+=g.airborne && !was; was=g.airborne; ++steps;
        }
        std::printf("   %-24s %9.2f %11.0f%% %11.1f %11.2f %11.2f %12d\n",id,tilt,100.*air/steps,hops/10.,low,top,steps/60);
        assert(low>-1.9 && tilt<.95 && top<7. && fast<26.);
    }
    std::puts("PASS  storm: ten minutes of it in every boat, upright and on the water");
}

void wakes()
{
    // A jet ski that lies still, and a yacht that comes past.
    Game g=Seated("Waverunner",{-420.,720.,Afloat,1.5708},0.);
    Control none;
    for(int i=0;i<60*6;i++) g.Step(none,Dt);
    double calm=0.,rocked=0.;
    for(int i=0;i<60*3;i++) { g.Step(none,Dt); calm=std::max(calm,std::abs(g.Player().bank)+std::abs(g.Player().pitch)); }
    Pose ship{-520.,714.,Afloat,0.}; ship.speed=15.;
    for(int i=0;i<60*10;i++) { ship.x+=15.*Dt; if(ship.x<-330.) g.Furrow(900,ship,14.,4.); g.Step(none,Dt); rocked=std::max(rocked,std::abs(g.Player().bank)+std::abs(g.Player().pitch)); }
    std::printf("   beside a passing yacht the jet ski tilts %.3f rad, before that %.3f\n",rocked,calm);
    assert(rocked>calm+.05 && rocked<.8);
    for(int i=0;i<60*8;i++) g.Step(none,Dt);
    assert(g.wakes.empty() || g.wakes.size()<9);
    std::puts("PASS  wakes: they rock what lies beside them, and die out");
}

void rates()
{
    for(const char* id:{"Waverunner","Boat","Ferry"}) {
        // The same trip in four places: one wave more or less under him says nothing, all four together do.
        double off[2]={},up[2]={};
        for(const Waypoint d:{Waypoint{0.,0.,0.},Waypoint{310.,170.,0.},Waypoint{-260.,390.,0.},Waypoint{520.,-240.,0.}}) {
        double ends[3][3]; int k=0;
        for(int fps:{30,60,144}) {
            Pose from=Open(); from.x+=d.x; from.y+=d.y; Game g=Seated(id,from,1.);
            for(int i=0;i<fps*12;i++) { Control c; const double t=i/double(fps); c.go=t<8.?1.:0.; c.steer=t>3. && t<5.?1.:0.; g.Step(c,1./fps); }
            ends[k][0]=g.Player().x; ends[k][1]=g.Player().y; ends[k][2]=g.Player().z; ++k;
        }
        for(int i:{0,1}) { off[i]+=.25*std::hypot(ends[i*2][0]-ends[1][0],ends[i*2][1]-ends[1][1]); up[i]+=.25*std::abs(ends[i*2][2]-ends[1][2]); }
        }
        for(int i:{0,1}) { std::printf("  %s: at %d pictures a second %.2f m aside, %.2f in height\n",id,i?144:30,off[i],up[i]); assert(off[i]<5.5 && up[i]<.5);      // two hundredths of the way: a jet ski that leaps from wave to wave on the open ocean comes down on another one
        }
    }
    std::puts("PASS  the same at 30, 60 and 144 pictures a second");
}

void table()
{
    std::puts("   boat        top: was now     boost: was now     to 90%: was now   coasts m: was now   brakes m: was now   turn rad/s: was now");
    for(const Row& r:Table) {
        const Sailing a=r.was,b=Boat(r.id);
        std::printf("   %-11s %6.1f %5.1f %10.1f %6.1f %10.2f %5.2f %11.0f %5.0f %12.0f %5.0f %13.2f %5.2f\n",r.id,a.top,b.top,a.boost,b.boost,a.quick,b.quick,a.coast,b.coast,a.brake,b.brake,a.turnFast,b.turnFast);
        assert(std::abs(b.top/a.top-1.)<.05 && std::abs(b.boost/a.boost-1.)<.05 && std::abs(b.turnFast/a.turnFast-1.)<.05 && std::abs(b.circle/a.circle-1.)<.05);
        assert(b.quick/a.quick<1.12 && b.turnStill/a.turnStill>.78 && b.back<-9.);
        assert(b.coast>a.coast && b.coastTime<9. && b.brakeTime<2.5);       // it carries on, and it stops
    }
    std::puts("PASS  every boat: as fast and as handy as before, and it carries on when he lets go");
}

// Off his jetty and back, out of the boat and onto the planks.
void jetty()
{
    for(double wind:{.0,1.}) {
        Game g; if(wind>0.) g.weather.Set(Climate::Storm,12.); g.weather.hold=1.e9;
        Vehicle mine=Foot;
        for(int v=1;v<VehicleCount;v++) if(g.KindOf(Vehicle(v))==Kind::Boat && std::hypot(g.fleet[v].x+588.,g.fleet[v].y-526.)<2.) mine=Vehicle(v);
        assert(mine!=Foot);
        const Pose berth=g.fleet[mine];
        g.SetActiveForTest(mine);
        Control c; c.go=1.;
        for(int i=0;i<60*5;i++) g.Step(c,Dt);
        assert(Distance(berth,g.Player())>30. && g.Sailing());
        // Straight back to where it lay, slowly at the end, the way a child does it.
        double t=0.;
        for(;t<60. && Distance(berth,g.Player())>5.;t+=Dt) {
            const Pose& p=g.Player(); const double d=Distance(berth,p),turn=Wrap(std::atan2(berth.y-p.y,berth.x-p.x)-p.yaw);
            Control b; b.steer=std::clamp(turn*2.2,-1.,1.); b.go=std::abs(turn)>1.?.35:d>40.?.8:d>12.?.35:.2;
            g.Step(b,Dt);
        }
        assert(t<60.);
        Control stop; for(int i=0;i<60*4;i++) g.Step(stop,Dt);
        assert(g.Sailing() && g.CanExit());
        Control use; use.use=true; g.Step(use,Dt);
        assert(g.active==Foot);
        Control none; for(int i=0;i<60*3;i++) g.Step(none,Dt);
        std::printf("   %s: back at the jetty after %.0f s, then %s\n",wind>0.?"storm":"fine day",t,g.Player().z>.8?"on the planks":"in the water beside it");
    }
    std::puts("PASS  off his jetty, back again and out, on a fine day and in a storm");
}

// A walk into the sea and a swim: he goes up and down with the waves, and far under it is calm.
void swim()
{
    Game g; g.weather.Set(Climate::Storm,12.); g.weather.hold=1.e9;
    g.fleet[Foot]=Open(); g.fleet[Foot].z=0.; g.SetActiveForTest(Foot); g.airborne=true;
    Control none,dive; dive.up=-1.;
    for(int i=0;i<60*5;i++) g.Step(none,Dt);
    assert(g.Swimming());
    double low=9.,high=-9.,off=0.;
    for(int i=0;i<60*40;i++) { g.Step(none,Dt); const Pose& p=g.Player(); low=std::min(low,p.z); high=std::max(high,p.z); off=std::max(off,std::abs(p.z-Game::Float-g.Water(p.x,p.y))); }
    std::printf("   swimming in a storm: up and down %.2f m, never more than %.2f m off the water\n",high-low,off);
    assert(high-low>.5 && off<.6);
    for(int i=0;i<60*6;i++) g.Step(dive,Dt);
    const double at=g.Player().z;
    assert(at<-3.);
    double moved=0.; Pose was=g.Player();
    for(int i=0;i<60;i++) { g.Step(dive,Dt); moved=std::max(moved,std::abs(g.Player().z-was.z)); was=g.Player(); }
    assert(moved<.12);
    std::puts("PASS  swimming: with the waves on top, calm below");
}

void cost()
{
    Game g=Seated("Tecnomar",{-420.,1040.,Afloat,.6},1.);
    Control c; c.go=.7; c.steer=.3;
    for(int i=0;i<600;i++) g.Step(c,Dt);
    const auto go=std::chrono::steady_clock::now();
    for(int i=0;i<3000;i++) g.Step(c,Dt);
    const double each=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-go).count()/3000.;
    double sum=0.; const auto from=std::chrono::steady_clock::now();
    for(int i=0;i<200000;i++) sum+=g.Surf(-420.+i%400,1040.+i%300).z;
    const double call=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-from).count()/200000.;
    std::printf("   in the bay, storm: %.0f us a picture for the whole simulation, %.0f ns for one look at the water (%.1f)\n",each,call,sum*0.);
    assert(each<600. && call<2500.);
}
}

// Bumped into from the side, and run up a beach with the gas held down whatever he does with the rudder.
void bumps()
{
    std::puts("   a push of 3 m/s on the side, above the waterline");
    for(const char* id:{"Waverunner","Boat","Tecnomar","Yacht","Ferry","Ecureuil"}) {
        const bool air=!std::strcmp(id,"Ecureuil");
        Pose at=Open(); if(air) at.z=40.;
        Game g=Seated(id,at,0.);
        Control none,up; up.up=1.;
        if(air) { g.airborne=true; for(int i=0;i<60*3;i++) g.Step(up,Dt); }
        for(int i=0;i<60*8;i++) g.Step(none,Dt);
        const Pose was=g.Player();
        const double mass=Crash::Mass(g.Ride()),half=g.Ride().width*.5;
        g.Jolt(was.x+std::sin(was.yaw)*half,was.y-std::cos(was.yaw)*half,was.z+1.3,-std::sin(was.yaw)*3.*mass,std::cos(was.yaw)*3.*mass,0.);
        double most=0.,late=0.,far=0.;
        for(int i=0;i<60*12;i++) { g.Step(none,Dt); const Pose& p=g.Player(); most=std::max(most,std::abs(p.bank)); if(i>60*10) late=std::max(late,std::abs(p.bank)); far=std::max(far,Distance(was,p)); }
        std::printf("   %-11s leans over %.3f, after ten seconds %.3f, goes %.1f m\n",id,most,late,far);
        assert(most>.012 && most<.8 && late<.09 && far>.3 && far<12.);
    }
    int pinned=0,tried=0; double worst=0.;
    for(const char* id:{"Waverunner","Boat","SeaRay","Ferry"}) for(int spot=0;spot<24;spot++) {
        // From deep water towards the land, in all directions, until the beach.
        const double way=spot*2.*Pi/24.;
        Pose at; at.x=-420.; at.y=1040.; at.z=Afloat; at.yaw=way;
        Game g=Seated(id,at,0.);
        Control c; c.go=1.;
        double held=0.,longest=0.; Pose mark=g.Player();
        for(int i=0;i<60*60;i++) {
            c.steer=i<60*20?0.:(i/90)%3-1.;      // and then he waves the stick about
            g.Step(c,Dt);
            if(g.active!=Garage) break;
            if(Distance(mark,g.Player())>1.5 || Terrain(g.Player().x,g.Player().y)<-3.) {         // the end of the pier is a wall, not a beach
                mark=g.Player(); held=0.; } else held+=Dt;
            longest=std::max(longest,held);
        }
        tried++; pinned+=longest>4.; worst=std::max(worst,longest);
    }
    std::printf("   full gas into the shore, %d times a minute: %d stood still for more than 4 s, the longest %.1f s\n",tried,pinned,worst);
    assert(pinned==0);
    std::puts("PASS  bumps: a push makes it rock and it comes to rest, and no beach holds it");
}

// The submarine goes down when he asks for it, keeps off the bottom and out of the coast whatever he does with the
// stick, comes up again, and lets him out under water and in again.
void dive()
{
    double lowest=1.e9,deepest=0.,tilt=0.,quick=0.;
    for(int spot=0;spot<16;spot++) {
        Pose at; at.x=-360.; at.y=1120.; at.z=Afloat; at.yaw=spot*2.*Pi/16.;
        Game g=Seated("Duikboot",at,spot%2?1.:0.);
        Control none,c; c.go=1.;
        for(int i=0;i<60*4;i++) g.Step(none,Dt);
        assert(g.diver && !g.dives && g.fathoms==0.);
        c.jump=true; g.Step(c,Dt); c.jump=false;
        assert(g.dives);
        double most=0.; Pose was=g.Player();
        for(int i=0;i<60*150;i++) {
            c.steer=i<60*12?0.:((i/110+spot)%3-1.)*.8; c.boost=(i/700)%3==2;
            g.Step(c,Dt);
            assert(g.active==Garage);
            const Pose& p=g.Player();
            if(g.Submerged()) lowest=std::min(lowest,p.z-Game::Bed(p.x,p.y));
            most=std::max(most,g.fathoms); tilt=std::max(tilt,std::max(std::abs(p.pitch),std::abs(p.bank)));
            quick=std::max(quick,std::abs(p.z-was.z)/Dt); was=p;
        }
        assert(most>2.); deepest=std::max(deepest,most);
        if(g.dives) { c.jump=true; g.Step(c,Dt); c.jump=false; }
        c.go=0.; c.steer=0.;
        for(int i=0;i<60*20;i++) g.Step(c,Dt);
        assert(g.fathoms==0. && std::abs(Above(g))<1.6 && !g.airborne);
    }
    std::printf("   submarine: %.1f m deep, never nearer to the bottom than %.1f m, tilts %.2f at most, up and down %.1f m/s\n",deepest,lowest,tilt,quick);
    assert(deepest>9. && lowest>.9 && tilt<.75 && quick<12.);
    // Out of the hatch, a swim, and back in.
    Pose at; at.x=-360.; at.y=1120.; at.z=Afloat;
    Game g=Seated("Duikboot",at,0.);
    Control none,c; c.jump=true; g.Step(c,Dt);
    for(int i=0;i<60*14;i++) g.Step(none,Dt);
    assert(g.Submerged());
    const double under=g.Player().z;
    Control e; e.use=true; g.Step(e,Dt);
    assert(g.active==Foot && g.swim && std::abs(g.Player().z-under)<1.5);
    Control down; down.up=-1.;
    for(int i=0;i<60*2;i++) g.Step(down,Dt);
    assert(g.Swimming() && std::abs(g.fleet[Garage].z-under)<.1);
    g.Step(e,Dt);
    assert(g.active==Garage && g.dives && g.fathoms>1.);
    for(int i=0;i<60*3;i++) g.Step(none,Dt);
    // He swims up and away: it comes up by itself.
    g.Step(e,Dt); assert(g.Swimming());
    Control up; up.up=1.; up.go=1.;
    for(int i=0;i<60*60;i++) g.Step(up,Dt);
    assert(g.fleet[Garage].z>-1.);
    std::puts("PASS  submarine: down and up with one button, never on the bottom, out and in under water");
}

int main()
{
    std::setvbuf(stdout,nullptr,_IOLBF,0);
    waves(); rest(); quiet(); storm(); wakes(); rates(); table(); jetty(); swim(); dive(); bumps(); cost();
    (void)Pi;
}
