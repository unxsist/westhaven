// Good night: into each of the three beds, a whole night, morning at once, out again, walking off, turning over, and whether he stands on the floor afterwards.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include "../Source/Eiland/IslandShip.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;
static void Wait(Game& g,const Control& c,double time) { for(int i=0;i<int(time/Dt);i++) g.Step(c,Dt); }
static void Press(Game& g,bool use,bool jump=false) { Control c; c.use=use; c.jump=jump; g.Step(c,Dt); }

int main()
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.SetActiveForTest(Foot); Slaap& s=g.slaap;
    int beds=0; bool seen[Slaap::Beds]{};
    for(size_t n=0;n<g.spots.size();n++) {
        const Spot3 spot=g.spots[n]; if(std::strcmp(spot.id,"bed")) continue;
        ++beds;
        const auto place=[&] { Pose p{}; p.x=spot.x; p.y=spot.y; p.z=spot.z; p.yaw=spot.yaw; g.fleet[Foot]=p; g.swim=false; Wait(g,{},.4); };
        const auto standing=[&](const char* what) {
            const Pose& p=g.fleet[Foot]; const double off=std::hypot(p.x-spot.x,p.y-spot.y);
            const bool good=!s.On() && off<1.2 && std::fabs(p.z-g.Floor(p.x,p.y,p.z+.3))<.08 && std::fabs(p.z-spot.z)<.2 && !g.Obstructed(p.x,p.y,p.z+.1,.25,1.) && !g.swim;
            if(!good) { ++bad; std::printf("  WRONG %s: at %.2f %.2f %.2f, %.2f m off\n",what,p.x,p.y,p.z,off); }
        };
        place(); CHECK(g.nook>=0 && !std::strcmp(g.spots[size_t(g.nook)].id,"bed"));
        // A whole night.
        const int lies=s.lies,mornings=s.mornings,ups=s.ups; Press(g,true); CHECK(s.On()); CHECK(g.Playing()); const int bed=s.bed; if(bed<0) continue; seen[bed]=true;
        const auto& b=Slaap::Bed(bed); double dark=0.,lids=0.,dream=0.; int frames=0; double jump=0.; Pose was=g.fleet[Foot];
        while(s.On() && frames<60*30) { g.Step({},Dt); ++frames; dark=std::fmax(dark,s.Dark()); lids=std::fmax(lids,s.Lids()); dream=std::fmax(dream,s.Dream());
            const Pose& p=g.fleet[Foot]; jump=std::fmax(jump,std::hypot(p.x-was.x,p.y-was.y)); was=p;
            if(s.On() && s.at>.1) { CHECK(std::hypot(p.x-b.x,p.y-b.y)<.05 && std::fabs(p.z-b.z)<.05); CHECK(g.framing.hold); if(bad>9) return 1; } }
        std::printf("bed %d: a night of %.1f s, dark %.2f, eyes %.2f, dream %.2f, never faster than %.1f m/s\n",bed,frames*Dt,dark,lids,dream,jump/Dt);
        CHECK(frames<60*20 && frames>60*14); CHECK(dark>.99 && lids>.99 && dream>.99); CHECK(jump/Dt<9.); CHECK(s.lies==lies+1 && s.mornings==mornings+1 && s.ups==ups+1);
        Wait(g,{},1.5); standing("after a night"); CHECK(!g.framing.hold);
        // Morning at once; and hammering every key.
        place(); Press(g,true); Wait(g,{},1.5); CHECK(s.On()); Press(g,false,true); double t=0.; while(s.On() && t<20.) { g.Step({},Dt); t+=Dt; } std::printf("   Space: awake after %.1f s\n",t); CHECK(t<3.2); CHECK(s.mornings==mornings+2); Wait(g,{},1.5); standing("after Space");
        // The same key again: out, and it is not morning.
        place(); Press(g,true); Wait(g,{},2.); Press(g,true); g.Step({},Dt); Wait(g,{},1.5); standing("after E"); CHECK(s.mornings==mornings+2);
        // Walking off.
        place(); Press(g,true); Wait(g,{},2.); Control go; go.go=1.; go.viewYaw=spot.yaw+3.14159; for(int i=0;i<60 && s.On();i++) g.Step(go,Dt); CHECK(!s.On()); Wait(g,{},1.5); standing("after walking off"); CHECK(s.mornings==mornings+2);
        // Turning over, both ways, and the keys all at once.
        place(); Press(g,true); Wait(g,{},1.5); Control side; side.steer=1.; const int w=s.wriggles; Wait(g,side,1.); CHECK(s.turn>.9); side.steer=-1.; Wait(g,side,1.); CHECK(s.turn<-.9); CHECK(s.wriggles==w+2);
        for(int i=0;i<60*8;i++) { Control c; c.use=i%7==0; c.jump=i%5==0; c.go=i%90<20; c.steer=(i/30)%3-1.; g.Step(c,Dt); }
        for(int i=0;i<60*20 && s.On();i++) g.Step({},Dt);
        Wait(g,{},1.); CHECK(!s.On()); { const Pose& p=g.fleet[Foot]; CHECK(std::fabs(p.z-g.Floor(p.x,p.y,p.z+.3))<.7); }
        // From the middle of the bed he comes back in front of it.
        Pose on{}; on.x=b.x+.3; on.y=b.y; on.z=b.z+.3; g.fleet[Foot]=on; if(s.Begin(g,"bed")) { Wait(g,{},2.); Press(g,false,true); Wait(g,{},5.); standing("from on top of it"); } else CHECK(false);
        // Taken away in the middle of it: nothing holds him.
        place(); Press(g,true); Wait(g,{},2.); Pose far{}; far.x=HomeX-20.; far.y=HomeY; far.z=HomeZ; g.fleet[Foot]=far; Wait(g,{},.5); CHECK(!s.On());
    }
    // A friend lies in it already: he takes the other bed of that room, and gets up in front of it again. Both taken: beside him.
    for(size_t n=0;n<g.spots.size();n++) {
        const Spot3 spot=g.spots[n]; if(std::strcmp(spot.id,"bed")) continue;
        for(int both=0;both<2;both++) {
            Pose p{}; p.x=spot.x; p.y=spot.y; p.z=spot.z; p.yaw=spot.yaw; g.fleet[Foot]=p; for(bool& each:s.taken) each=false; Wait(g,{},.4);
            Press(g,true); const int own=s.bed; CHECK(own>=0); Wait(g,{},1.5); Press(g,true); Wait(g,{},2.); if(own<0) continue; s.taken[own]=true; if(both) for(bool& each:s.taken) each=true;
            g.fleet[Foot]=p; Wait(g,{},.4); Press(g,true); const int other=s.bed; if(both) CHECK(other==own); else { CHECK(other>=0 && other!=own && (other<2)==(own<2)); if(other>=0) seen[other]=true; }
            Wait(g,{},2.); CHECK(s.On()); Press(g,false,true); Wait(g,{},6.); const Pose& q=g.fleet[Foot]; CHECK(!s.On()); double off=99.; for(const auto& each:g.spots) if(!std::strcmp(each.id,"bed") && std::fabs(q.z-each.z)<.2) off=std::fmin(off,std::hypot(q.x-each.x,q.y-each.y)); CHECK(off<1.2);
        }
    }
    // ---- The next day: the game begins in the bed where the last one ended.
    for(int bed=0;bed<Slaap::Beds;bed++) for(const bool key:{false,true}) {
        Game day; day.Furnish(HouseInside); day.Furnish(ShipInside); day.SetActiveForTest(Foot); Slaap& zz=day.slaap; double x=0.,y=0.,z=0.,yaw=0.;
        CHECK(Slaap::Beside(day,bed,x,y,z,yaw)); CHECK(zz.Wake(day,bed)); CHECK(zz.On() && zz.bed==bed); CHECK(!zz.Wake(day,bed)); Wait(day,{},.1); CHECK(zz.Dark()>.95); CHECK(zz.Lids()>.95);
        double lay=.1; Control c; if(key) c.go=1.; while(zz.On() && lay<20.) { if(lay>1.) day.Step(c,Dt); else day.Step({},Dt); lay+=Dt; }
        Wait(day,{},3.); const Pose& q=day.fleet[Foot]; CHECK(!zz.On()); CHECK(zz.mornings==0); CHECK(key?lay<1.2:lay>3. && lay<4.5); CHECK(std::hypot(q.x-x,q.y-y)<2.5); CHECK(std::fabs(q.z-z)<.4);
        if(!key) std::printf("wakes up in bed %d after %.1f s\n",bed+1,lay);
    }
    { Game day; day.Furnish(HouseInside); day.SetActiveForTest(Foot); CHECK(!day.slaap.Wake(day,-1)); CHECK(!day.slaap.Wake(day,9)); day.slaap.taken[0]=true; CHECK(!day.slaap.Wake(day,0)); CHECK(!day.slaap.Wake(day,2)); }
    std::printf("%d beds\n",beds); CHECK(beds==3); for(bool each:seen) CHECK(each);
    if(bad) std::printf("Slaap: %d WRONG\n",bad); else std::printf("Slaap ok\n");
    return bad?1:0;
}
