// How cars stand on the ground: level on a floor, along a slope, across a slope, and still when nobody touches them.
// His own rides wait in their own bays. Ramps throw a car up only at the tall end.
#include "IslandGrounding.h"
#include "IslandInside.h"
#include "IslandOutline.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandBoor.inl"
#include <cstdio>
#include <cstring>
#include <iterator>
using namespace island;
static int wrong=0;
static void need(bool ok,const char* what,double a=0.,double b=0.)
{
    if(ok) return;
    ++wrong;
    if(wrong<40) std::printf("FAIL  %s (%.3f, %.3f)\n",what,a,b);
}
static void passed(const char* what)
{
    static int before=0;
    std::printf("%s  %s\n",wrong>before?"FAIL":"PASS",what);
    before=wrong;
}
static constexpr double Degree=3.14159265358979/180.;
static const char* const Rides[]={"Kart","Sport","Vliegauto","MonsterTruck","Van","Schoolbus"};

static void enter(Game& g,const char* id,double x,double y,double yaw,double near_)
{
    g.model[Garage]=FindModel(id); g.present[Garage]=true;
    Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.z=g.Floor(x,y,near_);
    g.SetActiveForTest(Garage);
}
static void wait(Game& g,double seconds,int fps=60) { const Control idle; for(int i=0;i<int(seconds*fps);i++) g.Step(idle,1./fps); }

// The largest gap between a wheel and the ground, with the car turned the way Unreal turns it: yaw, pitch, roll.
static double gap(const Game& g)
{
    const Pose& p=g.Player(); const Model& m=g.Ride();
    const WheelStance s=StandOnWheels(g,p,m);
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),cp=std::cos(p.pitch),sp=std::sin(p.pitch),cr=std::cos(p.bank),sr=std::sin(p.bank);
    double worst=0.;
    for(int k=0;k<4;k++) if(s.held[k]) {
        const double a=(k<2?.5:-.5)*m.wheelbase,b=(k%2?.5:-.5)*m.track;
        const double x=p.x+a*cp*cy+b*(sr*sp*cy-cr*sy),y=p.y+a*cp*sy+b*(sr*sp*sy+cr*cy),z=p.z+s.lift+a*sp-b*sr*cp;
        worst=std::max(worst,std::abs(z-g.Floor(x,y,z+.3)));
    }
    return worst;
}

static void check_home()
{
    static const struct { int lot; const char* nook; } own[]={{61,"oprit"},{62,"garageplek_1"},{63,"garageplek_2"},{64,"garageplek_3"},{65,"helidek"}};
    for(int fps:{30,60,144}) {
        Game g; g.Furnish(HouseInside); g.Settle(); g.Settle();
        for(const auto& o:own) {
            const Nook* n=nullptr;
            for(int i=0;i<HouseInside.nookCount;i++) if(!std::strcmp(HouseInside.nooks[i].id,o.nook)) n=HouseInside.nooks+i;
            const Vehicle v=Vehicle(Parked+o.lot); const Pose start=g.fleet[v];
            need(n && std::hypot(start.x-HomeX-n->x,start.y-HomeY-n->y)<.01 && std::abs(start.z-HomeZ-n->z)<.01 && std::abs(Wrap(start.yaw-n->yaw))<.01,"waits on its own spot",o.lot,start.z);
            need(start.pitch==0. && start.bank==0.,"stands level there",start.pitch/Degree,start.bank/Degree);
            if(o.lot==65) continue;
            // Room on every side: nothing of the house goes through the body.
            const Model& m=g.Ride(v);
            for(double a=-.5;a<=.51;a+=.25) for(double b:{-.5,0.,.5}) {
                const double x=start.x+a*m.length*std::cos(start.yaw)-b*m.width*std::sin(start.yaw),y=start.y+a*m.length*std::sin(start.yaw)+b*m.width*std::cos(start.yaw);
                need(!g.Obstructed(x,y,start.z+.05,.05),"nothing sticks into the car",o.lot,a);
            }
            g.SetActiveForTest(v);
            for(int i=0;i<fps*3;i++) {
                g.Step({},1./fps);
                const Pose& p=g.Player();
                need(!g.airborne && std::abs(p.pitch)+std::abs(p.bank)<1e-9 && Distance(p,start)<1e-9 && std::abs(p.z-start.z)<1e-9,"nothing moves while he waits",p.pitch/Degree,p.z);
            }
            const WheelStance s=StandOnWheels(g,g.Player(),m);
            for(int k=0;k<4;k++) need(s.held[k] && std::abs(s.ground[k]-HomeZ)<1e-9,"four wheels on the floor, not the floor above",o.lot,s.ground[k]);
            // And out, without a bump into the door.
            Control gas; gas.go=.4; bool thud=false;
            for(int i=0;i<fps*4 && Distance(g.Player(),start)<9.;i++) { g.Step(gas,1./fps); thud|=g.sound==Cue::Thud; }
            need(!thud && !g.airborne && Distance(g.Player(),start)>=9. && std::abs(g.Player().pitch)<.1*Degree,"drives straight out",o.lot,Distance(g.Player(),start));
        }
    }
    passed("his own rides: in their bays, level and still, free to leave");
}

// The stone court lies a hand above the garden. Over that edge it must not rear up, jump or snap.
static void check_kerb()
{
    for(const char* id:Rides) for(int fps:{30,60,144}) for(double pace:{2.,8.,20.}) for(double yaw:{180.,90.,-140.,20.}) {
        Game g; g.Furnish(HouseInside);
        // Both ways over the round west end and the long side, from a clear bit of garden or court.
        const double c=std::cos(yaw*Degree),s=std::sin(yaw*Degree);
        const double ex=HomeX+(yaw==90.?-46.:-56.),ey=HomeY+(yaw==90.?28.:yaw==20.?9.:yaw==180.?12.5:-11.);
        enter(g,id,ex-c*9.,ey-s*9.,yaw*Degree,5.2);
        Pose& p=g.fleet[Garage]; p.speed=pace;
        Control gas; double before=p.z,worst=0.,tilt=0.; bool flew=false;
        for(int i=0;i<int(fps*16./pace);i++) {
            gas.go=p.speed<pace?.5:0.; g.Step(gas,1./fps);
            worst=std::max(worst,std::abs(p.z-before)*fps/60.); before=p.z; flew|=g.airborne;
            if(p.x>HomeX-70. && p.x<HomeX) tilt=std::max(tilt,std::max(std::abs(p.pitch),std::abs(p.bank)));
        }
        const double most=std::atan(.08/std::min(g.Ride().wheelbase,g.Ride().track))/Degree+1.;
        need(!flew,"a low edge does not make him fly",pace,yaw);
        need(tilt/Degree<most,"a low edge is a small tilt",tilt/Degree,most);
        need(worst<.035,"the height does not snap",worst,pace);
    }
    passed("the edge of the court: a small tilt, no jump and no snap");
}

static void check_slopes()
{
    // On a ramp every way round: nose up, nose down, and leaning sideways in between.
    for(int r:{0,2,4,7,11}) for(const char* id:Rides) for(int turn=0;turn<12;turn++) {
        const Ramp& q=Ramps[r];
        Game g; const double yaw=turn*30.*Degree;
        enter(g,id,q.start+q.dir*q.run*.5,q.y,yaw,1000.);
        wait(g,1.5);
        const Pose still=g.Player();
        const double grade=q.rise/q.run*q.dir,up=std::atan(grade*std::cos(yaw)),side=-std::atan(-grade*std::sin(yaw)*std::cos(up));
        need(std::abs(still.pitch-up)<.2*Degree,"lies along the slope",still.pitch/Degree,up/Degree);
        need(std::abs(still.bank-side)<.2*Degree,"leans with the slope",still.bank/Degree,side/Degree);
        need(gap(g)<.02,"every wheel touches the slope",gap(g),r);
        wait(g,2.);
        need(std::abs(g.Player().pitch-still.pitch)+std::abs(g.Player().bank-still.bank)+std::abs(g.Player().z-still.z)<1e-4 && !g.airborne,"and then nothing moves",r,turn);
    }
    // The stairs of the house are a slope to the wheels too, with a floor below and a floor above.
    {
        Game g; g.Furnish(HouseInside);
        const Stair& s=HouseInside.stairs[1];
        enter(g,"Kart",HomeX+(s.x0+s.x1)*.5,HomeY+s.y0,0.,HomeZ+(s.z0+s.z1)*.5);
        wait(g,1.);
        need(std::abs(g.Player().pitch-std::atan((s.z1-s.z0)/(s.x1-s.x0)))<.5*Degree,"follows a stair",g.Player().pitch/Degree);
    }
    passed("slopes: along, across and askew, all wheels down");
}

static void check_layers()
{
    // Three floors above each other. A car on any of them knows only its own.
    for(const char* id:Rides) for(int k=0;k<3;k++) {
        Game g; const double x=PitchX+120.,y=0.,base=Surface(x,y);
        g.walls.clear();
        for(int i=0;i<2;i++) { Block b{x,y,14.,14.,base+3.4*(i+1),base+3.4*(i+1)-.3}; b.deck=true; g.walls.push_back(b); }
        enter(g,id,x,y,.7,base+3.4*k+.2);
        const double at=base+3.4*k;
        wait(g,1.);
        const WheelStance s=StandOnWheels(g,g.Player(),g.Ride());
        for(double h:s.ground) need(std::abs(h-at)<1e-6,"the wheels are on his own floor",h,at);
        need(std::abs(g.Player().pitch)+std::abs(g.Player().bank)<1e-9 && std::abs(g.Player().z-at)<1e-6,"level on every floor",k,g.Player().z-at);
        if(!k) continue;
        // Half over the edge of the top floor: the wheels that hang there do not pull him down.
        Pose& p=g.fleet[Garage]; p.x=x+13.6; p.y=y; p.yaw=0.; p.z=at;
        wait(g,1.);
        const WheelStance e=StandOnWheels(g,p,g.Ride());
        need(!e.held[0] && !e.held[1] && e.held[2] && e.held[3],"the front wheels hang",k);
        need(!g.airborne && std::abs(p.pitch)<1e-6 && std::abs(p.bank)<1e-6,"and the car stays level",p.pitch/Degree,p.bank/Degree);
        p.yaw=90.*Degree; p.x=x+13.9;
        wait(g,1.);
        need(!g.airborne && std::abs(p.pitch)+std::abs(p.bank)<1e-6,"also with one side over the edge",p.pitch/Degree,p.bank/Degree);
    }
    // One step of a low platform: no more tilt than the step is high.
    for(double step:{.08,.2,.34}) for(const char* id:Rides) {
        Game g; const double x=PitchX+120.,base=Surface(x,0.);
        g.walls.clear(); Block b{x+10.,0.,10.,10.,base+step,base-1.}; b.deck=true; g.walls.push_back(b);
        enter(g,id,x-12.,0.,0.,base+.1);
        Control gas; double most=0.,high=0.; bool flew=false;
        for(int i=0;i<60*14;i++) { gas.go=g.Player().speed<3.?.4:0.; g.Step(gas,1./60.); most=std::max(most,std::abs(g.Player().pitch)); high=std::max(high,g.Player().z); flew|=g.airborne; if(g.Player().x>x+12.) break; }
        need(most<=std::atan(step/g.Ride().wheelbase)+.1*Degree && most>.3*std::atan(step/g.Ride().wheelbase),"a step tilts the car by its own height",most/Degree,step);
        need(!flew && high<base+step+1e-6 && std::abs(g.Player().z-base-step)<.02,"and never lifts it above the step",high-base,step);
    }
    passed("floors above each other, edges and steps");
}

static void check_lips()
{
    // Creeping up to the lip: the nose keeps the line of the ramp until the car goes over, then it flies.
    for(int r:{0,2,4,7,11}) for(const char* id:{"Sport","Schoolbus"}) {
        const Ramp& q=Ramps[r]; Game g;
        enter(g,id,q.start+q.dir*(q.run-12.),q.y,q.dir>0?0.:180.*Degree,1000.);
        wait(g,1.);
        Pose& p=g.fleet[Garage]; const double slope=std::atan(q.rise/q.run);
        Control gas; double off=0.; 
        for(int i=0;i<60*20 && !g.airborne;i++) { gas.go=p.speed<3.?.6:0.; const double was=p.pitch; g.Step(gas,1./60.); if(!g.airborne) off=std::max(off,std::abs(was-slope)); }
        need(g.airborne && p.vz>1.5,"the tall end of a ramp still throws him up",p.vz,r);
        need(off<.5*Degree,"straight up to the lip",off/Degree,r);
    }
    // Off the side of a ramp he falls. He is not thrown up first.
    for(int r:{0,2,4,7}) for(int way:{-1,1}) for(double down:{0.,40.}) {
        const Ramp& q=Ramps[r]; Game g;
        const double yaw=way*(90.+down*q.dir)*Degree;
        enter(g,"Sport",q.start+q.dir*q.run*.6,q.y+way*(q.half-4.),yaw,1000.);
        wait(g,1.);
        Control gas; gas.go=.4; double top=g.Player().z; bool flew=false;
        const double start=top;
        for(int i=0;i<60*5;i++) { g.Step(gas,1./60.); top=std::max(top,g.Player().z); flew|=g.airborne; if(flew && !g.airborne) break; }
        need(flew && top<start+.02,"over the side he goes down, not up",top-start,r);
    }
    // The end of a level deck: the platform at sea and the landing stage.
    for(int r:{12,13}) {
        const Ramp& q=Ramps[r]; Game g;
        enter(g,"Sport",q.start+q.run-9.,q.y,0.,q.base+.1);
        Control gas; gas.go=.3; double top=0.; bool flew=false;
        for(int i=0;i<60*4 && !flew;i++) { g.Step(gas,1./60.); top=std::max(top,g.Player().z); flew|=g.airborne; }
        for(int i=0;i<20;i++) { g.Step(gas,1./60.); if(g.airborne) top=std::max(top,g.Player().z); }
        need(flew && top<q.base+.01,"off a level deck he falls",top-q.base,r);
    }
    // A hop and a somersault end on four wheels, on the flat and on a slope.
    for(double at:{-60.,JumpEnd-JumpStart-14.}) {
        Game g; enter(g,"Sport",JumpStart+at,0.,0.,1000.); wait(g,1.);
        const Pose before=g.Player();
        Control hop; hop.jump=true; g.Step(hop,1./60.); need(g.airborne,"hops");
        wait(g,.1); g.Step(hop,1./60.); need(g.flip,"somersaults");
        wait(g,4.);
        need(!g.airborne && std::abs(g.Player().pitch-before.pitch)<.01*Degree && std::abs(g.Player().bank)<.01*Degree && std::abs(g.Player().z-before.z)<.02,"lands on its wheels",g.Player().pitch/Degree,g.Player().bank/Degree);
    }
    // The flying car: up from the court, and down again on its wheels.
    {
        Game g; g.Furnish(HouseInside); g.Settle(); g.SetActiveForTest(Vehicle(Parked+61));
        Control up; up.jump=true; g.Step(up,1./60.); need(g.Hovering() && g.airborne,"the flying car takes off");
        wait(g,2.); Control down; down.up=-1.;
        for(int i=0;i<60*20 && g.airborne;i++) g.Step(down,1./60.);
        wait(g,1.5);
        need(g.Driving() && !g.airborne && std::abs(g.Player().z-HomeZ)<.001 && std::abs(g.Player().pitch)+std::abs(g.Player().bank)<.05*Degree,"and stands level on the court again",g.Player().z,g.Player().pitch/Degree);
    }
    passed("lips: thrown up at the tall end only, hops, somersaults and the flying car");
}

// The hills: some are steeper than 35 degrees. He can drive there, so the wheels have to stand there too, and after a
// jump the car lies along the slope from the very first frame.
static void check_hills()
{
    Game g; g.Settle();
    int steep=0,fallen=0;
    double worst=0.;
    for(double x=-3300.;x<3300. && steep<60;x+=37.) for(double y=-2400.;y<2400. && steep<60;y+=41.) {
        const double h=Terrain(x,y);
        if(h<6.) continue;
        const double sx=(Terrain(x+2.,y)-Terrain(x-2.,y))*.25,sy=(Terrain(x,y+2.)-Terrain(x,y-2.))*.25,slope=std::hypot(sx,sy);
        // An even slope, and nothing on it.
        if(slope<.72 || slope>.95 || std::abs(g.Floor(x,y,h+1.)-h)>.01 || g.Obstructed(x,y,h+.6,6.)) continue;
        const double ux=sx/slope,uy=sy/slope;
        bool even=true;
        for(double d:{-4.,-2.,2.,4.}) even&=std::abs(Terrain(x+ux*d,y+uy*d)-h-slope*d)<.25 && std::abs(Terrain(x-uy*d,y+ux*d)-h)<.35;
        if(!even) continue;
        ++steep;
        for(int way=0;way<3;way++) {
            enter(g,"Sport",x,y,std::atan2(sy,sx)+way*90.*Degree,1000.);
            g.fleet[Garage].pitch=StandOnWheels(g,g.Player(),g.Ride()).pitch; g.fleet[Garage].bank=StandOnWheels(g,g.Player(),g.Ride()).bank;
            worst=std::max(worst,gap(g));
            need(gap(g)<.3,"on a steep hillside the wheels are on the ground",x,y);
        }
        enter(g,"Sport",x,y,std::atan2(sy,sx),1000.);
        g.fleet[Garage].z+=3.; g.airborne=true;
        for(int i=0;i<120 && g.airborne;i++) g.Step({},1./60.);
        if(g.active!=Garage || g.airborne) continue;
        ++fallen;
        const WheelStance stance=StandOnWheels(g,g.Player(),g.Ride());
        need(std::abs(g.Player().pitch-stance.pitch)<2.*Degree && std::abs(g.Player().bank-stance.bank)<2.*Degree,"lands along the slope and not level",g.Player().pitch/Degree,stance.pitch/Degree);
    }
    need(steep>10 && fallen>10,"enough steep places",steep,fallen);
    passed("steep hillsides and landing on them");
}

// Onto a ramp at full speed: the nose comes along with the front wheels.
static void check_onset()
{
    for(int fps:{30,60,144}) for(double speed:{12.,30.,50.}) {
        const Ramp* best=nullptr;
        for(const Ramp& r:Ramps) if(r.base>1. && r.rise>1. && r.run>8. && !r.north && r.dir>0.) { best=&r; break; }
        if(!best) { need(false,"a ramp to try"); return; }
        Game g; g.Settle();
        enter(g,"Sport",best->start-best->dir*(speed*.4+6.),best->y,0.,5.);
        const double line=std::atan(best->rise/best->run);
        g.fleet[Garage].speed=speed;
        double late=0.; bool on=false;
        Control gas; gas.go=1.;
        for(int i=0;i<fps*2 && !g.airborne;i++) {
            g.Step(gas,1./fps);
            if(const double up=(g.Player().x-best->start)*best->dir; up>0. && up<best->run) { on=true; const WheelStance s=StandOnWheels(g,g.Player(),g.Ride()); if(!g.airborne) late=std::max(late,(s.pitch-g.Player().pitch)*g.Ride().wheelbase); }
        }
        need(on,"drives up the ramp",fps,speed);
        need(late<line*g.Ride().wheelbase,"the nose comes up with the wheels",late,speed);
    }
    passed("onto a ramp at speed");
}

// A boat comes down, or is pushed onto a floating ramp from the side: quick, but never all in one frame.
static void check_boats()
{
    for(const char* id:{"Tecnomar","SeaRay"}) for(int fps:{30,60}) {
        Game g; g.Settle();
        enter(g,id,-4100.,44.,Degree*180.,0.);
        Pose& p=g.fleet[Garage];
        wait(g,.5,fps);
        p.z+=5.; p.speed=20.; g.airborne=true;
        double most=0.; bool down=false; Pose last=p;
        for(int i=0;i<fps*3;i++) {
            g.Step({},1./fps);
            if(down) most=std::max(most,std::abs(p.pitch-last.pitch)*fps);
            down|=!g.airborne; last=p;
        }
        need(down,"comes down on the water");
        need(most<260.*Degree,"the bow comes up smoothly after the splash",most/Degree,fps);
        need(std::abs(p.pitch)<4.*Degree,"and lies level afterwards",p.pitch/Degree,fps);
    }
    passed("boats come down softly");
}

// The flying car from the beach into the sea, up from there, and down on it again: its height goes on smoothly.
static void check_changes()
{
    for(int fps:{30,60,144}) {
        Game g; g.Settle();
        const double y=BeachY+50.; double x=BeachX+140.; while(Surface(x,y)>-.1 && x<BeachX+500.) x+=1.;      // the east side of his beach: open sea before him
        enter(g,"Vliegauto",x-25.,y,0.,0.);
        wait(g,.4,fps);
        Pose last=g.Player(); double most=0.,nods=0.; int boats=0; Kind was=g.KindOf(g.active);
        for(int i=0;i<fps*16;i++) {
            const double t=double(i)/fps; Control c; c.go=1.;
            if(t>=5. && t<7.5) { c.up=1.; c.jump=i==int(std::ceil(5.*fps)); }
            if(t>8.) { c.up=-1.; c.go=.4; }
            g.Step(c,1./fps);
            const Pose& p=g.Player(); const Kind now=g.KindOf(g.active);
            if(now!=was) {
                boats+=now==Kind::Boat;
                most=std::max(most,std::abs(p.z-last.z)-std::abs(last.vz)/fps-std::abs(p.vz)/fps);
                if(now==Kind::Boat) nods=std::max(nods,std::abs(p.pitch));
            }
            was=now; last=p;
        }
        need(boats==2,"into the sea over the beach, and down on it from the air",boats,fps);
        need(most<.12,"no step in its height when it changes",most,fps);
        need(nods<12.*Degree,"it comes down level",nods/Degree,fps);
    }
    passed("the flying car changes without a step");
}

// Cars put down all over the island and on every floor of the house, the quay and the launch centre.
static void check_everywhere()
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.Furnish(SpaceInside); g.Furnish(CastleInside); g.Furnish(VuurInside); g.Furnish(PiraatInside); g.Furnish(LoodsInside); g.Furnish(BoorInside); g.Settle();
    for(int i=Parked;i<VehicleCount;i++) if(g.KindOf(Vehicle(i))==Kind::Car) {
        const Pose was=g.fleet[i];
        g.SetActiveForTest(Vehicle(i)); wait(g,1.);
        const Pose& p=g.Player();
        need(std::abs(p.pitch-was.pitch)+std::abs(p.bank-was.bank)<1e-6 && std::abs(p.z-was.z)<1e-6,"a parked car does not move when he gets in",i-Parked,p.pitch/Degree);
    }
    uint32_t seed=77123u;
    const auto chance=[&]() { seed=seed*1664525u+1013904223u; return (seed>>8)/16777216.; };
    int count=0,deck=0,across=0,inside=0,restless=0;
    for(int n=0;n<2100;n++) {
        double x,y,near_=1000.;
        if(n%3) {
            const Inside& in=n%9<3?HouseInside:n%9<6?ShipInside:SpaceInside;
            const Slab& s=in.slabs[int(chance()*in.slabCount)];
            x=in.x+s.x+(chance()*2.-1.)*s.halfX; y=in.y+s.y+(chance()*2.-1.)*s.halfY; near_=in.z+s.top;
        } else { x=(chance()-.5)*7000.; y=(chance()-.5)*5800.; }
        const double z=g.Floor(x,y,near_);
        if(z<1.) continue;
        enter(g,Rides[n%int(std::size(Rides))],x,y,chance()*6.283,near_);
        Pose& p=g.fleet[Garage];
        const Pose put=p;
        wait(g,.8);
        if(Distance(put,p)>2.) wait(g,.8);      // it stood in a river and was lifted onto the bank: from there on nothing may creep
        // Put down in the middle of a wall or a sofa (only this test does that): it slides out by itself, and after that nothing creeps any more.
        if(g.active==Garage && Buried(g,Garage,put)>.04) { double quiet=0.; for(double t=0.;t<10. && quiet<1.2;t+=1./60.) { const Pose was=p; g.Step(Control{},1./60.); quiet=g.crash.Sliding()>0. || g.airborne || Distance(was,p)>.002 || std::abs(was.z-p.z)>.0005?0.:quiet+1./60.; } ++inside; if(quiet<1.2) { ++restless; std::printf("      RESTLESS: %s put at %.2f %.2f %.2f, after ten seconds at %.2f %.2f %.2f\n",Rides[n%int(std::size(Rides))],put.x,put.y,put.z,p.x,p.y,p.z); } }
        if(!g.airborne && g.motion.chassis.astride) { wait(g,5.2); ++across; }      // over an edge with its middle: it is put down inside the edge, comes up on its springs and rocks on two wheels until the third carries; after that it stands like every other car
        const Pose still=p;
        const bool flies=g.airborne;
        wait(g,.3);
        if(flies || g.active!=Garage || g.airborne || p.z<.5) continue;
        ++count; deck+=std::abs(p.z-Surface(p.x,p.y))>.01;
        if(std::abs(p.pitch-still.pitch)+std::abs(p.bank-still.bank)>=.002 || std::abs(p.z-still.z)>=.004) std::printf("      %s at %.1f %.1f: pitch %.4f bank %.4f z %.4f in .3 s, moved %.2f m, speed %.2f, steep %.2f, river %.2f\n",Rides[n%int(std::size(Rides))],p.x,p.y,p.pitch-still.pitch,p.bank-still.bank,p.z-still.z,Distance(p,still),p.speed,std::hypot(Terrain(x+1.,y)-Terrain(x-1.,y),Terrain(x,y+1.)-Terrain(x,y-1.))*.5,shape::Stream(x,y));
        need(std::abs(p.pitch-still.pitch)+std::abs(p.bank-still.bank)<.002 && std::abs(p.z-still.z)<.004,"no creeping tilt",x,y);
        const WheelStance s=StandOnWheels(g,p,g.Ride());
        double low=1e9,high=-1e9; bool all=true;
        for(int k=0;k<4;k++) { all&=s.held[k]; low=std::min(low,s.ground[k]); high=std::max(high,s.ground[k]); }
        if(all && high-low<1e-6) { if(std::abs(p.pitch)+std::abs(p.bank)>=.01*Degree) std::printf("      tilted: %s put at %.2f %.2f %.2f, now %.2f %.2f %.3f pitch %.4f bank %.4f deep %.3f, ground %.3f\n",Rides[n%int(std::size(Rides))],put.x,put.y,put.z,p.x,p.y,p.z,p.pitch,p.bank,Buried(g,Garage,p),low); need(std::abs(p.pitch)+std::abs(p.bank)<.01*Degree,"level ground under four wheels, so a level car",x,y); }
        need(std::abs(p.pitch)<=std::atan(grounding::Steep)+1e-6 && std::abs(p.bank)<=std::atan(grounding::Aslant)+1e-6,"never steeper than a car can stand",p.pitch/Degree,p.bank/Degree);
    }
    need(count>1500 && deck>800,"enough places",count,deck);
    need(!restless,"what slides out of a wall comes to rest",restless,inside);
    std::printf("      %d places, %d on a floor, %d over an edge, %d put down in something\n",count,deck,across,inside);
    passed("cars put down all over the island and on every floor");
}

int main()
{
    check_home(); check_kerb(); check_slopes(); check_layers(); check_lips(); check_hills(); check_onset(); check_boats(); check_changes(); check_everywhere();
    if(wrong) { std::printf("GROUNDING: %d WRONG\n",wrong); return 1; }
    std::puts("GROUNDING OK");
    return 0;
}
