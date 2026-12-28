// Everything that flies: every aircraft against what it was, and what happens when he lets go or never does.
#include "Measure.h"
#include <algorithm>
#include <cassert>
#include <chrono>
using namespace measure;

namespace
{
// The old simulation, measured with the same sums.
struct Wing { const char* id; Flying was; };         // run runTime top quick cruise boost up50 climb dive turn landTime land trip
const Wing Planes0[]={
    {"Plane",{17.4,1.63,57.00,3.95,31.92,91.20,4.07,24.00,-24.00,0.890,4.03,25.3,37.28}},
    {"Cessna172",{18.0,1.60,60.00,3.87,33.60,96.00,4.03,24.00,-24.00,0.890,4.03,28.1,35.48}},
    {"Liner",{33.8,1.88,96.00,4.55,53.76,153.60,4.32,24.00,-24.00,0.765,4.03,72.0,23.37}},
    {"Gulfstream",{37.0,1.68,118.00,4.10,66.08,188.80,4.13,24.00,-24.00,0.845,4.03,108.9,19.22}},
    {"Boeing747",{33.8,1.88,96.00,4.55,53.76,153.60,4.32,24.00,-24.00,0.730,4.03,72.0,23.37}}};
struct Rotor { const char* id; Hovering was; };      // top quick boost stopTime stop climb sink turn lean trip
const Rotor Rotors0[]={
    {"Chopper",{46.00,2.45,69.00,1.77,41.3,15.00,-12.00,1.500,-0.200,23.10}},
    {"Ecureuil",{52.00,2.62,78.00,1.90,49.9,15.00,-12.00,1.500,-0.200,20.68}},
    {"AW139",{58.00,2.75,87.00,2.02,58.8,15.00,-12.00,1.410,-0.200,18.77}},
    {"Vliegauto",{93.60,3.52,140.40,2.58,121.3,24.00,-18.00,1.620,0.000,12.63}},
    {"Balloon",{13.00,2.35,19.50,1.60,11.2,15.00,-12.00,1.200,-0.200,78.23}}};

// In the air over open sea, or wherever it is asked for.
Game Up(const char* id,Pose at,double speed,double wind)
{
    Game g=Seated(id,at,wind);
    if(g.Shifter()) { g.form[Garage]=Kind::Heli; g.SetActiveForTest(Garage); g.form[Garage]=Kind::Heli; }
    g.fleet[Garage]=at; g.fleet[Garage].speed=speed; g.airborne=true; g.hold=at.z;
    return g;
}
double High(const Game& g) { const Pose& p=g.Player(); return p.z-std::max(0.,g.Floor(p.x,p.y,p.z)); }

void table()
{
    std::puts("   plane       off the ground s: was now   top: was now     turbo: was now    climb: was now    turn rad/s: was now   2 km s: was now   landing s: was now");
    for(const Wing& r:Planes0) {
        const Flying a=r.was,b=Plane(r.id);
        std::printf("   %-11s %13.2f %5.2f %12.1f %6.1f %10.1f %6.1f %9.1f %6.1f %13.3f %6.3f %10.1f %6.1f %10.1f %5.1f\n",r.id,a.runTime,b.runTime,a.top,b.top,a.boost,b.boost,a.climb,b.climb,a.turn,b.turn,a.trip,b.trip,a.landTime,b.landTime);
        assert(std::abs(b.runTime/a.runTime-1.)<.10 && std::abs(b.up50/a.up50-1.)<.10 && std::abs(b.trip/a.trip-1.)<.10);
        assert(std::abs(b.top/a.top-1.)<.05 && std::abs(b.boost/a.boost-1.)<.05 && std::abs(b.cruise/a.cruise-1.)<.05);
        assert(std::abs(b.climb/a.climb-1.)<.10 && std::abs(b.dive/a.dive-1.)<.10 && std::abs(b.turn/a.turn-1.)<.05);
    }
    std::puts("   rotor       top: was now     turbo: was now    stops in m: was now    climb: was now    turn: was now    1 km s: was now");
    for(const Rotor& r:Rotors0) {
        const Hovering a=r.was,b=Heli(r.id);
        std::printf("   %-11s %6.1f %5.1f %10.1f %6.1f %12.0f %6.0f %11.1f %6.1f %10.2f %5.2f %10.1f %5.1f\n",r.id,a.top,b.top,a.boost,b.boost,a.stop,b.stop,a.climb,b.climb,a.turn,b.turn,a.trip,b.trip);
        const bool balloon=!std::strcmp(r.id,"Balloon");
        assert(std::abs(b.top/a.top-1.)<.05 && std::abs(b.boost/a.boost-1.)<.05 && std::abs(b.trip/a.trip-1.)<.10);
        assert(balloon || (std::abs(b.climb/a.climb-1.)<.05 && std::abs(b.sink/a.sink-1.)<.05 && std::abs(b.turn/a.turn-1.)<.08 && b.stop<a.stop*1.1));
    }
    std::puts("PASS  every aircraft: as fast, as handy and as soon there as before");
}

// Sixty seconds without a hand on the controls, from a bend or a climb, on a fine day and in a storm.
void letgo()
{
    std::puts("   hands off for 60 s        fine day: height, place       storm: height, place");
    for(const char* const* list:{Planes,Helis}) for(int n=0;n<5;n++) {
        const char* id=list[n];
        const bool plane=list==Planes;
        std::printf("   %-24s",id);
        for(double wind:{.0,1.}) {
            Game g=Up(id,{5500.,-3600.,180.,0.},plane?ModelAt(FindModel(id)).drive.top*.8:0.,wind);
            Control c,none; c.go=1.; c.steer=.7; c.up=.5;
            for(int i=0;i<60*3;i++) g.Step(c,Dt);
            for(int i=0;i<60*8;i++) g.Step(none,Dt);
            const Pose at=g.Player();
            double off=0.,low=9.e9,tilt=0.;
            for(int i=0;i<60*60;i++) { g.Step(none,Dt); const Pose& p=g.Player(); off=std::max(off,std::abs(p.z-at.z)); low=std::min(low,High(g)); tilt=std::max(tilt,std::abs(p.bank)); }
            const double went=Distance(at,g.Player());
            std::printf("  %8.1f m %8.1f m    ",off,went);
            assert(g.active==Garage && g.airborne && !g.crash.blasts && low>60. && tilt<.5);
            assert(off<(plane?14.:!std::strcmp(id,"Balloon")?4.:1.5));
            if(!plane && std::strcmp(id,"Balloon")) assert(went<4.);
        }
        std::puts("");
    }
    // Stopped dead in the air a plane puts its nose down, finds its speed and flies on.
    for(const char* id:Planes) {
        Game g=Up(id,{5500.,-3600.,200.,0.},0.,0.);
        Control none; double low=1.e9;
        for(int i=0;i<60*20;i++) { g.Step(none,Dt); low=std::min(low,g.Player().z); }
        std::printf("   %-11s without any speed: loses %.0f m, flies on at %.0f m/s\n",id,200.-low,g.Player().speed);
        assert(low>140. && g.airborne && std::abs(g.Player().vz)<.5 && g.Player().speed>.5*g.Ride().drive.top);
    }
    std::puts("PASS  letting go: planes fly on level, helicopters stay over one spot, the balloon drifts");
}

// The stick in a corner for a minute: nothing spins, falls or ends up in the ground. The same with a mountain in the way.
void corners()
{
    int flights=0,bangs=0;
    for(const char* const* list:{Planes,Helis}) for(int n=0;n<5;n++) for(double steer:{-1.,0.,1.}) for(double up:{0.,1.,-.15}) for(double go:{0.,1.}) for(int place=0;place<2;place++) {
        const char* id=list[n];
        if(up<0. && place) continue;
        Game g=Up(id,place?Pose{-900.,-900.,200.,-1.2}:Pose{5500.,-3600.,400.,0.},list==Planes?ModelAt(FindModel(id)).drive.top*.8:0.,n%2?1.:.2);
        Control c; c.steer=steer; c.up=up; c.go=go; c.boost=n==1;
        double low=1.e9;
        for(int i=0;i<60*60;i++) {
            g.Step(c,Dt);
            const Pose& p=g.Player();
            assert(std::isfinite(p.x) && std::isfinite(p.z) && std::abs(p.pitch)<1.3 && std::abs(p.bank)<1.3 && p.z<880.);
            if(up>=0.) low=std::min(low,High(g));
            if(up<0. && High(g)<3.) break;
        }
        if(!g.crash.blasts) { if(up>=0. && !place) assert(low>120. && g.airborne); }
        if(g.crash.blasts) { std::printf("   BANG %s steer %.0f up %.1f go %.0f place %d at %.0f %.0f %.0f after %.1f s\n",id,steer,up,go,place,g.Player().x,g.Player().y,g.Player().z,g.time); ++bangs; }
        ++flights;
    }
    assert(bangs==0);
    std::printf("PASS  the stick in a corner for a minute, %d times, over the sea and among the hills: nothing falls, spins or breaks\n",flights);
}

void feel()
{
    for(const char* id:Planes) {
        const double top=ModelAt(FindModel(id)).drive.top;
        Game g=Up(id,{5500.,-3600.,300.,0.},top*.9,0.);
        Control gas,up,down,bend; gas.go=up.go=down.go=bend.go=1.; up.up=1.; down.up=-1.; bend.steer=1.;
        for(int i=0;i<60*10;i++) g.Step(gas,Dt);
        Game a=g,b=g,c=g;
        for(int i=0;i<60*6;i++) { a.Step(up,Dt); b.Step(down,Dt); }
        // First it leans, then it turns, and after he lets go it rolls level again.
        double lean=0.,half=0.; const double yaw=c.Player().yaw;
        for(int i=0;i<60*4;i++) { c.Step(bend,Dt); if(lean==0. && std::abs(Wrap(c.Player().yaw-yaw))>.1) lean=c.Player().bank; if(half==0. && c.Player().bank>.4) half=i*Dt; }
        for(int i=0;i<60*4;i++) c.Step(gas,Dt);
        std::printf("   %-11s climbing %.0f m/s, level %.0f, diving %.0f; leans over in %.2f s, %.2f when it has turned 6 degrees, %.3f after he let go\n",id,a.Player().speed,g.Player().speed,b.Player().speed,half,lean,std::abs(c.Player().bank));
        assert(a.Player().speed<.975*g.Player().speed && b.Player().speed>1.015*g.Player().speed && lean>.1 && std::abs(c.Player().bank)<.02 && std::abs(c.Player().vz)<1.);
    }
    Game small=Up("Plane",{5500.,-3600.,300.,0.},50.,0.),big=Up("Boeing747",{5500.,-3600.,300.,0.},80.,0.);
    Control bend; bend.go=bend.steer=1.;
    for(int i=0;i<30;i++) { small.Step(bend,Dt); big.Step(bend,Dt); }
    assert(small.Player().bank>2.5*big.Player().bank);
    // A rotor leans forward to go and back to stop, swings on for a moment and then hangs still.
    for(const char* id:{"Chopper","Ecureuil","AW139"}) {
        Game g=Up(id,{5500.,-3600.,200.,0.},0.,0.);
        Control gas,none; gas.go=1.;
        double front=0.,back=0.,swing=0.,still=0.;
        for(int i=0;i<60*8;i++) { g.Step(gas,Dt); front=std::min(front,g.Player().pitch); }
        for(int i=0;i<60*14;i++) { g.Step(none,Dt); const double p=g.Player().pitch; back=std::max(back,p); if(i>60*2) swing=std::min(swing,p); if(i>60*11) still=std::max(still,std::abs(p)+std::abs(g.Player().speed)*.1); }
        std::printf("   %-11s leans %.2f to go, %.2f back to stop, swings %.2f, after 11 s %.3f\n",id,-front,back,-swing,still);
        assert(front<-.3 && back>.3 && swing<-.015 && still<.06);
    }
    std::puts("PASS  feel: climbing costs speed, banks before it turns, big ones are slow, rotors lean and swing");
}

// Off and on again at every strip, however many pictures a second there are.
void strips()
{
    const struct { const char* name; Pose at; double out; } fields[]={
        {"first strip, east",{at::VX(-140.),at::VY(0.),Ground,0.},420.},{"second strip, east",{at::VX(420.),at::VY(0.),Ground,0.},420.},{"first strip, west",{at::VX(60.),at::VY(0.),Ground,3.14159265},420.}};
    std::puts("   strip, plane                   off after m    over the edge at m/s   hops   rolls out m   stands on");
    for(const auto& f:fields) for(const char* id:{"Plane","Cessna172","Liner","Gulfstream","Boeing747"}) {
        double ends[3]; int k=0;
        for(int fps:{30,60,144}) {
            const double step=1./fps;
            Game g=Seated(id,f.at,0.);
            Control gas,land; gas.go=1.; land.brake=1.;
            while(!g.airborne && g.time<20.) g.Step(gas,step);
            const double run=Distance(f.at,g.Player());
            assert(g.airborne && run<90.);
            while(g.Player().z<Ground+40. && g.time<30.) g.Step(gas,step);
            assert(g.Player().z>=Ground+40. && !g.crash.blasts);
            // Turned round it comes back over the same strip, and he holds the brake.
            g.fleet[Garage]={f.at.x-120.*std::cos(f.at.yaw),f.at.y,Ground+50.,f.at.yaw,0.,0.,g.Ride().drive.top*.5,0.};
            int hops=0; double touch=0.,fall=0.; Pose first{}; bool high=true;
            const double from=g.time;
            while((g.airborne || g.Player().speed>.2) && g.time-from<25.) {
                const double vz=g.Player().vz;
                g.Step(land,step);
                if(g.airborne && vz<-.2 && g.Player().vz>.3 && High(g)<.6) { if(!hops) { fall=-vz; touch=g.Player().speed; first=g.Player(); } ++hops; }
                if(!g.airborne && high) { high=false; if(!hops) { fall=-vz; touch=g.Player().speed; first=g.Player(); } }
            }
            const Pose& p=g.Player();
            assert(!g.airborne && g.active==Garage && !g.crash.blasts && g.time-from<20. && std::abs(p.z-g.Floor(p.x,p.y,p.z+.1))<.05);
            if(!(fall<3. && hops>=1 && hops<=3 && Distance(first,p)>2. && Distance(first,p)<60. && p.pitch==0. && p.bank==0.)) std::printf("   ?? %s %s fps %d: fall %.2f hops %d rolls %.1f at %.0f %.0f bank %.2f\n",f.name,id,fps,fall,hops,Distance(first,p),p.x,p.y,p.bank);
            assert(fall<3. && hops>=1 && hops<=3 && Distance(first,p)>2. && Distance(first,p)<60. && p.pitch==0. && p.bank==0.);
            ends[k++]=p.x;
            if(fps==60) std::printf("   %-20s %-10s %9.0f %16.0f %12d %12.0f %12.0f, %.0f\n",f.name,id,run,touch,hops,Distance(first,p),p.x,p.y);
        }
        assert(std::abs(ends[0]-ends[1])<4. && std::abs(ends[2]-ends[1])<4.);
    }
    std::puts("PASS  take-off and landing on every strip: it floats, hops softly and rolls out, the same at 30, 60 and 144 fps");
}

// Let go of the throttle on the ground and it stays there, however fast it still rolls. And the first flight of all, which
// is flown for him, ends on the strip before the car that waits there, whether he lets go or not.
void rollout()
{
    for(const char* id:{"Plane","Cessna172","Liner","Gulfstream","Boeing747"}) {
        Game g=Seated(id,{at::VX(-140.),at::VY(0.),Ground,0.},0.);
        g.fleet[Garage].speed=g.Ride().drive.top*.6;
        const Control none; Control gas; gas.go=1.;
        Game h=g;
        while(g.Player().speed>.1 && g.time<20.) { g.Step(none,Dt); assert(!g.airborne); }
        assert(g.Player().speed<.2);
        for(int i=0;i<60 && !h.airborne;i++) h.Step(gas,Dt);
        assert(h.airborne);
    }
    for(const bool holds:{false,true}) {
        Game g; g.SetActiveForTest(Aircraft);
        Control c; c.go=1.;
        while(!g.touchedDown && g.time<40.) g.Step(c,Dt);
        assert(g.touchedDown && !g.airborne);
        if(!holds) c.go=0.;
        const double from=g.time;
        while(g.Player().speed>.1 && g.time-from<10.) { g.Step(c,Dt); assert(!g.airborne); }
        std::printf("   first flight, %s: down after %.1f s, stands still %.1f s later at %.0f\n",holds?"holding on":"letting go",from,g.time-from,g.Player().x);
        assert(g.Player().x>at::VX(560.) && g.Player().x<at::VX(604.) && std::abs(g.Player().y-at::VY(0.))<6.);
    }
    std::puts("PASS  rolling out: without the throttle it stays on the ground, and the first flight stops before the car");
}

void chute()
{
    for(double wind:{.0,1.}) {
        Game g=Up("Chopper",{4180.,-1900.,300.,0.},20.,wind);      // over the flat land of the race track: in the sea he would swim
        Control use,none,bend; use.use=true; bend.go=1.; bend.steer=1.;
        g.Step(use,Dt); g.Step(none,Dt);
        assert(g.active==Foot && g.skydive);
        for(int i=0;i<60*2;i++) g.Step(none,Dt);
        g.Step(use,Dt);
        assert(g.chute);
        double swing=0.,calm=0.;
        for(int i=0;i<60*3;i++) { g.Step(none,Dt); swing=std::max(swing,std::abs(g.Player().pitch)); }
        for(int i=0;i<60*4;i++) { g.Step(bend,Dt); swing=std::max(swing,std::abs(g.Player().bank)); }
        const Pose at=g.Player();
        for(int i=0;i<60*60 && g.airborne;i++) { g.Step(none,Dt); if(i>60*9) calm=std::max(calm,std::abs(g.Player().bank)); }
        assert(!g.airborne && !g.chute);
        for(int i=0;i<60;i++) g.Step(none,Dt);
        std::printf("   parachute, %s: swings %.2f rad, later %.2f, comes down %.0f m further\n",wind>0.?"storm":"no wind",swing,calm,Distance(at,g.Player()));
        assert(swing>.1 && swing<.62 && calm<(wind>0.?.3:.1) && g.Player().bank==0. && g.Player().pitch==0.);
    }
    std::puts("PASS  parachute: he swings under it, it dies out, the wind takes him along, and he stands straight on the ground");
}

void breeze()
{
    Game g; double least=1.e9,most=0.;
    for(Climate w:{Climate::Sunny,Climate::Rain,Climate::Storm}) {
        g.weather.Set(w,12.); double low=1.e9,high=0.,sum=0.;
        for(int i=0;i<6000;i++) { g.time=i*.1; const Breeze b=g.Wind(40.); const double v=std::hypot(b.x,b.y); low=std::min(low,v); high=std::max(high,v); sum+=v/6000.; }
        std::printf("   wind at 40 m: %.1f m/s, between %.1f and %.1f\n",sum,low,high);
        assert(sum>most); most=sum; least=std::min(least,low);
    }
    assert(least>.5 && most<14.);
    std::puts("PASS  wind: harder with the weather and higher up, in gusts");
}

void cost()
{
    for(const char* id:{"Plane","Chopper","Balloon"}) {
        Game g=Up(id,{5500.,-3600.,200.,0.},30.,1.);
        Control c; c.go=.8; c.steer=.2;
        const auto go=std::chrono::steady_clock::now();
        for(int i=0;i<3000;i++) g.Step(c,Dt);
        std::printf("   %-8s %.0f us a picture for the whole simulation\n",id,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-go).count()/3000.);
    }
}
}

// Nose against a wall he holds the brake and it rolls back, at a walk, for as long as he holds it. Letting go stops it, the
// throttle takes it off as ever, and with something behind it, it gets no further.
void backwards()
{
    double least=1e9;
    for(const char* id:{"Plane","Cessna172","Liner","Gulfstream","Boeing747"}) for(int fps:{30,60,144}) {
        const double step=1./fps;
        Game g=Seated(id,{-60.,0.,Ground,0.},0.);
        Control gas,back; gas.go=1.; back.brake=1.; const Control none;
        // A wall across the strip, right in front of the nose.
        const double nose=g.Ride().length*.5;
        g.walls.push_back({-60.+nose+3.,0.,1.,20.,12.}); g.Settle();
        const double from=g.time; double slow=0.;
        while(g.time-from<3.) g.Step(gas,step);
        const Pose stuck=g.Player();
        if(g.active!=Garage) { std::printf("   ?? %s is no longer flown\n",id); assert(false); }
        for(double t=0.;t<8.;t+=step) { g.Step(back,step); slow=std::min(slow,g.Player().speed); }
        const Pose free=g.Player();
        const double gone=Distance(stuck,free);
        least=std::min(least,gone);
        if(!(slow>-3.8 && gone>8. && !g.airborne)) std::printf("   ?? %s %d: back %.1f m, %.1f m/s\n",id,fps,gone,slow);
        assert(slow>-3.8 && gone>8. && !g.airborne);
        for(double t=0.;t<1.5;t+=step) g.Step(none,step);
        assert(std::abs(g.Player().speed)<.05);
        // And something behind it.
        Game h=Seated(id,{-60.,0.,Ground,0.},0.);
        h.walls.push_back({-60.-nose-8.,0.,1.,20.,12.}); h.Settle();
        for(double t=0.;t<10.;t+=step) h.Step(back,step);
        // It slides along it perhaps, but never into it.
        const Pose still=h.Player();
        if(!(still.x<-61. && still.x>-60.-nose-7. && h.active==Garage)) std::printf("   ?? %s %d: behind it a wall, at %.1f %.1f\n",id,fps,still.x,still.y);
        assert(still.x<-61. && still.x>-60.-nose-7. && h.active==Garage && !h.airborne && !h.Hits(still,still.x,still.y,still.z,1.));
        double run=0.; const Pose start=h.Player();
        while(!h.airborne && run<20.) { h.Step(gas,step); run+=step; }
        assert(h.airborne && Distance(start,h.Player())<100.);
    }
    std::printf("PASS  nose against a wall: holding the brake rolls it back at least %.0f m in 8 s, letting go stops it\n",least);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    table(); letgo(); corners(); feel(); strips(); rollout(); backwards(); chute(); breeze(); cost();
}
