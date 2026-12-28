#include "IslandSim.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <iterator>
using namespace island;

// All of it in one go: what is wrong is said and counted, and the rest goes on. It used to stop at the first one, and behind that a second fault lay hidden (23 December).
static int Faults=0;
static void Fault(const char* what,int line) { static int seen[4096]={}; ++Faults; if(++seen[line&4095]<=3) std::fprintf(stderr,"WRONG in line %d: %s\n",line,what); }      // three of each: one line that is wrong ten thousand times must not hide the next
#undef assert
#define assert(...) ((__VA_ARGS__)?void(0):Fault(#__VA_ARGS__,__LINE__))

// The runway as the world itself has it: from where his plane stands and takes off, `ahead` metres on, level and free for `need` metres. A number written here lay inside a hill one day.
static Pose Runway(const Game& g,double ahead,double need,int mine)
{
    Pose p=Game::Home(Aircraft); const double c=std::cos(p.yaw),s=std::sin(p.yaw); p.x+=c*ahead; p.y+=s*ahead; p.z=Surface(p.x,p.y);
    for(double d=0.;d<=need;d+=2.) {
        const Pose at{p.x+c*d,p.y+s*d,p.z}; bool open=std::abs(Surface(at.x,at.y)-p.z)<.05 && !g.Obstructed(at.x,at.y,p.z+.2,2.);
        for(int i=1;i<VehicleCount;i++) open=open && (i==mine || !g.present[i] || Distance(g.fleet[i],at)>4.);
        if(!open) { std::fprintf(stderr,"The runway is not level or not free at %.1f %.1f\n",at.x,at.y); Fault("a free runway",__LINE__); break; }
    }
    return p;
}

static void drive(Game& g,int fps) {
    // The world hangs a line of rings off the runway. The first flight passes through them.
    for(int i=0;i<7;i++) g.AddPickup(Item::Ring,at::VX(40.)+i*110.,JumpY+i*i*2.2,26.+i*13.,std::atan2(4.4*i,110.));
    auto wait=[&](auto condition,Control c,int limit) {
        for(int i=0;i<fps*limit && !condition();++i) g.Step(c,1./fps);
        if (!condition()) {
            const Pose& p=g.Player();
            std::fprintf(stderr,"Timeout ride=%d pos=%.2f %.2f %.2f v=%.2f\n",int(g.active),p.x,p.y,p.z,p.speed);
            std::abort();
        }
    };
    auto use=[&](){Control u;u.use=true;g.Step(u,1./fps);};
    Control gas; gas.go=1.;
    assert(g.Nearby()==Rally);
    use();
    wait([&]{return g.didJump;},gas,7);
    assert(g.Player().z>12.);
    Control roll=gas; roll.jump=true; g.Step(roll,1./fps);
    assert(g.flip);
    wait([&]{return g.Player().speed==0.;},gas,8);
    assert(!g.flip && !g.airborne && Distance(g.Player(),g.fleet[Aircraft])<10.);
    use();
    wait([&]{return g.Nearby()==Aircraft;},gas,3);
    use();
    wait([&]{return g.airborne;},gas,5);
    wait([&]{return g.Player().z>60.;},gas,8);
    wait([&]{return g.touchedDown;},gas,17);
    assert(!g.airborne);
    const double landing=g.Player().x;
    use();
    // The stadium lies on an island of its own since 27 December: he comes there another way, and his other car stands before its gate.
    assert(g.match==Game::Match::Arrived); g.fleet[Foot]={at::SX(645.),at::SY(0.)};
    wait([&]{return g.Nearby()==Striker;},gas,5);
    use();
    assert(g.active==Striker);
    wait([&]{return g.Player().x>PitchX-10.;},gas,14);
    if(!Faults) std::printf("PASS  %d fps   landing %.2f m   stadium %.2f s\n",fps,landing,g.time);
}

static void check_region() {
    Control use; use.use=true;
    Control gas; gas.go=1.;
    for (const auto& l:Lakes) {
        Game g;
        g.fleet[Foot]={l.x,l.y-l.side*(l.ry-40.)};
        g.Step(use,.02);
        assert(g.active==(l.side>0?EastLakeBoat:WestLakeBoat));
        for(int i=0;i<600;++i)g.Step(gas,.02);
        assert(std::abs(g.Player().y-l.y)<l.ry*.43);
        g.Recover(); g.Step(use,.02);
        assert(g.active==Foot && g.Player().z>2.);
    }
    // Sample both lanes, including joints between the flat approaches and the decks.
    for(double offset:{-4.,0.,4.}) for(int i=0;i<=4096;i++) {
        const double t=i/4096.;
        const double east=EastBridgeStart+(EastBridgeEnd-EastBridgeStart)*t;
        const double west=-680.+539.*t;
        assert(std::abs(Surface(east,-90.+offset)-Crossing(east))<.001);
        assert(std::abs(Surface(west,242.+offset)-Bridge(west))<.001);
    }
    // From the berth of each lake he comes dry, and without a wall in his way, to a road or a street. (It used to be a straight road from the middle of the old island.)
    for(const auto& l:Lakes) {
        const double x=l.x,from=l.y-l.side*(l.ry-41.); double was=Surface(x,from),far=-1.;
        for(double d=0.;d<=260. && far<0.;d+=1.) {
            const double y=from-l.side*d,z=Surface(x,y); bool there=wijk::Planned(x,y);
            for(const CountryRoad& w:CountryRoads()) if(w.rank<3) for(const Waypoint& q:w.line) there=there || std::hypot(q.x-x,q.y-y)<w.half+4.;
            if(!(z>1.5 && std::abs(z-was)<.6)) { std::fprintf(stderr,"From the lake at %.0f %.0f: %.2f m high at %.0f %.0f\n",l.x,l.y,z,x,y); assert(z>1.5 && std::abs(z-was)<.6); break; }
            was=z; if(there) far=d;
        }
        assert(far>=0.);
    }
    // Every road outside the cities lies level from one side to the other, at the height the traffic drives at: the asphalt is drawn
    // eight centimetres over it. Where another road or the railway joins in, the two find each other within a step he does not feel.
    bool level=true; double roof=0.;
    for(const CountryRoad& w:CountryRoads()) {
        double worst=0.,at=0.,middle=0.,steep=0.; const double long_=RoadLength(w);
        for(double s=0.;s<=long_;s+=2.) {
            double yaw=0.; const Waypoint p=RoadAt(w,s,&yaw);
            if(s+6.<=long_) steep=std::max(steep,std::abs(RoadAt(w,s+6.).z-p.z)/6.);
            double rs=0.,side=0.,z=0.; if(RailNear(p.x,p.y,45.,rs,side,z) && !RailSpanAt(rs)) continue;                 // the ramps of a level crossing belong to the railway
            for(double part:{-.6,0.,.6}) {
                const double off=part*w.half,x=p.x-std::sin(yaw)*off,y=p.y+std::cos(yaw)*off;
                bool other=false; for(const CountryRoad& o:CountryRoads()) if(&o!=&w) for(size_t k=0;k<o.line.size();k+=2) other|=std::hypot(o.line[k].x-x,o.line[k].y-y)<o.half+16.;
                const double off_=std::abs((shape::Roofed(x,y,p.z+1.,roof)?shape::Below(x,y,p.z+1.,Surface(x,y)):Surface(x,y))-p.z); if(!other && part==0.) middle=std::max(middle,off_); if(!other && off_>worst) { worst=off_; at=s; }
            }
        }
        const Waypoint p=RoadAt(w,at);
        std::printf("  %-11s %5.0f m, steepest %.1f %%, at most %.3f m from its own height at (%.0f,%.0f)\n",w.id,long_,steep*100.,worst,p.x,p.y);
        // Across the lookout of the pass and along the beach by his house the ground is that of before, with the slant it always had.
        const bool lies=shape::Kept(p.x,p.y)>.95;
        // A footpath may climb like a stair does (the Reuzenpad 34 in a hundred, and 38 where the rope bridge of the Kloofpad hangs through); a road for cars never.
        // No road for cars climbs more than one in nine; the one over the hill behind the airfield is as steep as it always was.
        const double most=!std::strcmp(w.id,"heuvel")?.6:w.rank==3?.4:.11,off=w.rank==3?2.5:lies?.12:.1;
        // Four metres aside, beside a bank that goes down steeply, the smooth net of the land swings up a little (22 cm on `hoog` at (1530,-2205)). Drawn it is pressed under the asphalt; only the outer wheel of a car rides that much higher there.
        const double side=w.rank==3?2.5:.26;
        // Nobody drives along a footpath at the height of its line: it is drawn on the ground, over stones and roots, and he walks on that. There no step may be higher than he climbs.
        const auto high=[&](double s) { const Waypoint q=RoadAt(w,s); return shape::Roofed(q.x,q.y,q.z+1.,roof)?shape::Below(q.x,q.y,q.z+1.,Surface(q.x,q.y)):Surface(q.x,q.y); };
        double stair=0.,where=0.; if(w.rank==3) for(double s=0.;s+.4<=long_;s+=.4) if(const double d=std::abs(high(s+.4)-high(s));d>stair) { stair=d; where=s; }
        if(w.rank==3) { const Waypoint q=RoadAt(w,where); std::printf("  %-11s highest step %.2f m at (%.1f,%.1f)\n",w.id,stair,q.x,q.y); }
        const bool good=steep<most && middle<off && worst<side && stair<.55; if(!good) std::fprintf(stderr,"Road %s: steepest %.1f %%, its middle %.3f and its side %.3f m from its own height at (%.0f,%.0f), a step of %.2f m\n",w.id,steep*100.,middle,worst,p.x,p.y,stair);
        level=level && good;
    }
    assert(level);
    if(!Faults) std::puts("PASS  lake boats, docks, shore roads, mountain highway and bridge decks");
}

static void check_activities() {
    Control use; use.use=true;
    Control turbo; turbo.go=1.; turbo.boost=true;
    for(int fps:{15,30,60,144}) {
        Game g;
        for(int i=0;i<TripCount;i++) {
            if(i==2 || i==6) g=Game{};   // a fresh morning, so that no ship crosses his way
            g.Travel(i);
            assert(g.active==Foot && g.Nearby()==Trip(i).ride);
            g.Step(use,1./fps);
            assert(g.active==Trip(i).ride);
            const Run goal=i==3?CrossingRun:i==2?HarbourRun:i==6?NorthRun:i==7?SouthRun:i==4||i==8||i==0?Jump:Free;
            if(goal!=Free) {
                for(int f=0;f<fps*36 && g.show==0.;f++) g.Step(turbo,1./fps);
                if (g.show==0. || g.result!=goal)
                    std::fprintf(stderr,"Trip %d ended x %.3f y %.3f z %.3f\n",i,g.Player().x,g.Player().y,g.Player().z);
                assert(g.show>0. && g.result==goal && g.records[goal]>0.);
                if(goal==Jump) { if(!(g.score>(i==0?140.:60.))) std::fprintf(stderr,"Trip %d at %d: %.1f m\n",i,fps,g.score); assert(g.score>(i==0?140.:60.)); }      // the two in the towns are lower ramps (9 and 7.5 m) that bring him down in their own street or port: Tests/CityPlan.cpp asks the same of them
                if(fps==30 && !Faults) std::printf("PASS  trip %d   result %.2f%s\n",i,g.score,goal==Jump?"m":"s");
            } else if (i==1) {
                for(int f=0;f<fps*6;f++) g.Step(turbo,1./fps);
                assert(g.airborne && g.Player().speed>80.);
                Control roll=turbo;roll.horn=true;
                g.Step(roll,1./fps);
                assert(g.roll>0.);
                for(int f=0;f<fps*2;f++) g.Step(turbo,1./fps);
                assert(g.roll==0. && g.airborne);
            }
            g.Recover();
            assert(Distance(g.Player(),Trip(i).start)<.01 && g.boost==0. && g.run==Free);
        }
        g=Game{};   // a fresh morning, so that no ship crosses his way
        g.Travel(2);g.Step(use,1./fps);
        for(int f=0;f<fps*28 && !g.CanTow();f++)g.Step(turbo,1./fps);
        assert(g.CanTow());
        Control horn; horn.horn=true;
        g.Step(horn,1./fps); assert(g.towing);
        g.Step(horn,1./fps); assert(!g.towing);
        g.Step(horn,1./fps); assert(g.towing);
        for(int f=0;f<fps*43 && !g.delivered;f++)g.Step(turbo,1./fps);
        assert(g.delivered>0. && !g.towing && Distance(g.Player(),Game::Home(Launch))<23.);
        assert(g.CanExit());
        g.Step(use,1./fps);assert(g.active==Foot);
        g.Travel(3);g.Step(use,1./fps);
        for(int f=0;f<fps*6;f++)g.Step(turbo,1./fps);
        assert(g.run==CrossingRun);
        g.fleet[Striker].y+=25.;
        g.Step({},1./fps);
        assert(g.run==Free && !g.show);
    }
    if(!Faults) std::puts("PASS  all 11 starts, boost, air roll, personal records, retries and leaving a run");
}

static void check_motion() {
    for(int fps : {15,30,60,90,144}) {
        const double dt=1./fps;
        auto move=[&](Game& g,Control c,double seconds) {
            for(int i=0;i<int(std::round(fps*seconds));i++) g.Step(c,dt);
        };
        Game walk;
        Control jog;jog.go=1.;
        walk.Step(jog,dt);
        assert(walk.Player().speed>0. && walk.Player().speed<1.6);
        move(walk,jog,1.);
        assert(std::abs(walk.Player().speed-5.)<.01);
        const double phase=walk.motion.stride;
        assert(phase>1.8 && phase<2.6);   // the short legs of a boy: two strides a second at a jog
        Control sprint=jog; sprint.boost=true;
        move(walk,sprint,.5);assert(walk.Player().speed>7.);
        const auto start=walk.Player();
        move(walk,{},.55);
        assert(Distance(start,walk.Player())>.6 && Distance(start,walk.Player())<1.1 && walk.Player().speed==0.);
        Control reverse; reverse.brake=1.;
        walk.Step(reverse,dt);
        assert(std::abs(walk.Player().yaw)<.8 && walk.Player().speed==0.);
        move(walk,reverse,.7);assert(std::abs(walk.Player().yaw)>3.);
        Control jump;jump.jump=true;
        walk.Step(jump,dt);assert(walk.airborne);
        const double before=walk.motion.stride;
        move(walk,jog,.54);
        assert(walk.Player().z>3.9 && walk.motion.stride==before);
        move(walk,{},.36);
        assert(!walk.airborne && walk.motion.landing>.1);
        Game g;
        g.active=Striker;const Pose from=Runway(g,20.,110.,Striker);g.fleet[Striker]=from;
        Control turn;turn.steer=1.;
        move(g,turn,.6);
        assert(g.Player().yaw==from.yaw);
        move(g,{},.5);
        move(g,jog,2.);
        assert(g.Player().speed>29. && g.motion.gear>=2);
        Control slide=jog;slide.up=-1.;slide.steer=1.;
        move(g,slide,.83);
        assert(g.motion.slip>.5 && g.motion.skid>.74 && g.motion.lean<0.);
        const auto speed=g.Player().speed;
        move(g,{},.5);
        assert(g.Player().speed>speed*.68 && g.Player().speed<speed && std::abs(g.motion.slip)<.04);
        move(g,reverse,.32);
        assert(g.motion.braking>.95 && g.motion.squat<-.02);
        g.Recover();assert(g.motion.gear==1 && g.motion.slip==0. && !g.motion.braking);
        g.Travel(3);
        Control board;board.use=true;g.Step(board,dt);
        move(g,sprint,6.);
        assert(g.motion.gear==6 && g.Player().speed>90.);
        g.Travel(10);g.Step(board,dt);assert(g.active==Rio);
        move(g,jog,2.);
        assert(g.Player().speed>15. && g.Player().speed<21.);
        g.Step(board,dt);assert(g.active==Foot && g.motion.stride==0.);
    }
    if(!Faults) std::puts("PASS  stride phase, sprint, turn, jump, suspension, braking, drift recovery, gearing and Kia");
}

// Everything added for free play: the garage, hovering, roofs, the parachute,
// collecting, loose toys, the football and the floating ramps.
static void check_sandbox() {
    Control use; use.use=true;
    Control gas; gas.go=1.;
    Control none;
    for(int fps:{20,60,144}) {
        const double dt=1./fps;
        auto move=[&](Game& g,Control c,double seconds) {
            for(int i=0;i<int(std::round(fps*seconds));i++) g.Step(c,dt);
        };
        // Every ride in the garage can be summoned from anywhere and behaves like its family.
        for(int m=1;m<ModelCount();m++) {
            Game g;
            g.Summon(m);
            const Model& ride=ModelAt(m);
            assert(g.active==Garage && g.present[Garage] && &g.Ride()==&ride);
            if(ride.kind==Kind::Boat) assert(Terrain(g.Player().x,g.Player().y)< -1.);
            else assert(g.Player().z>2.5 && Distance(g.Player(),Game::Home(Foot))<12.);
            const Pose start=g.Player();
            move(g,gas,4.);
            if(Distance(start,g.Player())<=12.)
                std::fprintf(stderr,"%s stayed at %.1f %.1f %.1f\n",ride.id,g.Player().x,g.Player().y,g.Player().z);
            assert(Distance(start,g.Player())>12.);
            assert(g.airborne==(ride.kind==Kind::Plane || ride.kind==Kind::Heli) || ride.kind==Kind::Car);
            g.Step({.reset=true},dt);
            assert(g.active==Garage && g.Player().speed==0. && !g.airborne);
            // A boat in open water first has to be sailed to the side.
            if(ride.kind==Kind::Boat && !g.CanExit()) continue;
            g.Step(use,dt);
            assert(g.active==Foot && g.Nearby()==Garage);
        }
        // A helicopter climbs, hangs still hands-off, lands on a roof and lets him walk there.
        Game g;
        g.walls.push_back({at::VX(200.),at::VY(60.),15.,15.,40.});
        g.Summon(PickModel({"Heli","Chopper"}));
        Control climb; climb.up=1.;
        move(g,climb,6.);
        assert(g.airborne && g.Player().z>55.);
        const double height=g.Player().z;
        move(g,none,2.);
        assert(g.airborne && std::abs(g.Player().z-height)<5. && std::abs(g.Player().vz)<.6 && std::abs(g.Player().speed)<.5);
        g.fleet[Garage].x=at::VX(200.); g.fleet[Garage].y=at::VY(60.);
        Control sink; sink.up=-1.;
        move(g,sink,9.);
        assert(!g.airborne && std::abs(g.Player().z-40.)<.01);
        g.Step(use,dt);
        assert(g.active==Foot && std::abs(g.Player().z-40.)<.01);
        // Walking off the edge opens the parachute by itself.
        Control west=gas; west.viewYaw=3.14159265;
        for(int i=0;i<fps*20 && !g.chute;i++) g.Step(west,dt);
        assert(g.chute && g.airborne);
        for(int i=0;i<fps*20 && g.airborne;i++) { g.Step(west,dt); assert(g.Player().vz>-16.5); }
        assert(!g.airborne && !g.chute && g.Player().z<4. && g.toast==Toast::Landed);
        // Leaving an aircraft high up is a skydive. The aircraft waits below.
        g.Summon(FindModel("Plane"));
        move(g,gas,3.);
        Control up=gas; up.up=1.;
        move(g,up,9.);
        assert(g.airborne && g.Player().z>150.);
        g.Step(use,dt);
        assert(g.active==Foot && g.skydive && g.airborne && !g.fleet[Garage].speed);
        assert(g.fleet[Garage].z<60. && g.present[Garage]);
        for(int i=0;i<fps*60 && g.airborne;i++) g.Step(none,dt);
        assert(!g.airborne && !g.splash);
        // Stars stay collected, rings and pads return.
        Game c;
        c.AddPickup(Item::Star,at::VX(-540.),at::VY(0.),Ground+1.2);
        c.AddPickup(Item::Star,-380.,-300.,Ground+1.2);
        c.AddPickup(Item::Pad,at::VX(-520.),at::VY(0.),Ground,0.);
        c.AddPickup(Item::Ring,at::VX(-430.),at::VY(0.),Ground+9.,0.);
        assert(c.starTotal==2);
        c.Step(use,dt);
        const double before=c.records[Jump];
        for(int i=0;i<fps*5 && c.rings==0;i++) c.Step(gas,dt);
        assert(c.stars==1 && c.pickups[0].taken && c.rings==1 && c.pickups[3].gone>0. && before==0.);
        assert(c.toast==Toast::Ring && c.pickups[2].gone>0. && c.Player().speed>40.);
        for(int i=0;i<fps*3;i++) c.Step(none,dt);
        assert(c.pickups[2].gone==0. && c.pickups[3].gone>0. && c.stars==1);
        // Toys fly, are counted once, settle and tidy themselves away.
        Game t;
        int pins[10],n=0;
        for(int row=0;row<4;row++) for(int k=0;k<=row;k++)
            pins[n++]=t.AddProp(Toy::Pin,at::VX(-520.)+row*.95,at::VY(0.)+(k-row*.5)*.95,0.,1.,0);   // as far apart as they stand in the game
        t.Step(use,dt);
        move(t,gas,4.4);
        if(t.smashed!=10 || t.toast!=Toast::Strike) std::fprintf(stderr,"smashed %d toast %d\n",t.smashed,int(t.toast));
        assert(t.smashed==10 && t.toast==Toast::Strike);
        for(int i:pins) assert(t.props[i].moved && Distance({t.props[i].x,t.props[i].y},{at::VX(-520.),at::VY(0.)})>1.5);
        t.Recover();
        move(t,none,2.);
        t.fleet[Rally].x=at::VX(-560.); t.fleet[Rally].y=at::VY(40.);
        move(t,none,26.);
        for(int i:pins) assert(!t.props[i].moved && !t.props[i].awake && t.props[i].x==t.props[i].hx);
        // A car can dribble the football into either goal, as often as he likes.
        Game f;
        const int ball=f.AddProp(Toy::Football,PitchX+20.,0.,0.,1.);
        f.active=Striker; f.fleet[Striker]={PitchX-20.,0.};
        for(int i=0;i<fps*12 && f.goals==0;i++) f.Step(gas,dt);
        assert(f.goals==1 && f.toast==Toast::Goal && f.celebration>0.);
        f.fleet[Striker]={PitchX-20.,30.};
        move(f,none,8.);
        assert(std::abs(f.props[ball].x-PitchX-20.)<.5 && std::abs(f.props[ball].z-Ground)<.2);
        // A boat rides up a floating ramp, flies and splashes down.
        Game b;
        const Ramp& ramp=Ramps[LandRamps];
        b.fleet[Launch]={ramp.y,ramp.start-60.,Afloat,1.57079633};
        b.active=Launch;
        double top=0.;
        bool flew=false;
        for(int i=0;i<fps*8;i++) { b.Step(gas,dt); top=std::max(top,b.Player().z); flew|=b.airborne; }
        assert(flew && top>ramp.rise && !b.airborne && b.Player().y>ramp.start+ramp.run+15. && std::abs(b.Player().z-Afloat-b.Water(b.Player().x,b.Player().y))<.6);
        // Fires go out under the hose and light again later.
        Game h;
        h.fires.push_back({at::VX(-540.),at::VY(12.),Ground});
        h.Summon(1);
        Control horn; horn.horn=true;
        h.Step(horn,dt);
        assert(!h.siren);
    }
    // Parked discoveries never start inside scenery or on the wrong surface.
    Game g;
    g.walls.push_back({Game::Home(Vehicle(Parked+1)).x,Game::Home(Vehicle(Parked+1)).y,6.,6.,30.});
    g.Settle();
    for(int i=Parked;i<VehicleCount;i++) {
        const Pose& p=g.fleet[i];
        if(g.KindOf(Vehicle(i))==Kind::Boat) assert(Terrain(p.x,p.y)< -.6);
        else {
            const Model& ride=g.Ride(Vehicle(i)); const double least=ride.shifts || (ride.wagen && ride.wagen->floats)?.3:2.;      // what floats as well (the hovercraft) may wait on the beach itself
            if(!(p.z>least && !g.Obstructed(p.x,p.y,p.z+.2,2.2)))
                std::fprintf(stderr,"Lot %d at %.1f %.1f %.1f\n",i-Parked,p.x,p.y,p.z);
            assert(p.z>least && !g.Obstructed(p.x,p.y,p.z+.2,2.2));
        }
        // Only in his own garage they stand side by side.
        for(int k=1;k<i;k++) if(k!=Garage) assert(Distance(p,g.fleet[k])>(i>=Parked+61?5.:9.));
    }
    for(int i=LandRamps;i<int(std::size(Ramps))-HighRamps;i++) {
        const Ramp& r=Ramps[i];
        for(double a:{-30.,0.,r.run,r.run+60.}) assert(Terrain(r.y,r.start+a*r.dir)< -1.);
    }
    for(int i=4;i<LandRamps;i++) {
        const Ramp& r=Ramps[i];
        for(double a:{-60.,0.,r.run,r.run+140.}) assert(std::abs(Terrain(r.start+a*r.dir,r.y)-Ground)<.05);
    }
    if(!Faults) std::puts("PASS  garage, hovering, roofs, parachute, skydive, stars, rings, toys, football and boat ramps");
}

// Police, fire and ambulance calls: every ride gets one, none can fail, all of them end.
static void check_calls() {
    const double dt=1./30.;
    Control none, horn; horn.horn=true;
    Control use; use.use=true;
    int finished=0;
    for(const char* id:{"PoliceSuv","FireVan","Politie","Ecureuil","Brandweer","Ambulance","AW139"}) {
        const int ride=FindModel(id);
        if(ride<0) continue;
        Game g;
        g.walls.push_back({HospitalX+22.,HospitalY+4.,13.,13.,24.9});
        g.heliport={HospitalX+22.,HospitalY+4.,24.9,0.};
        const Service duty=Game::ServiceOf(ModelAt(ride));
        assert(duty!=Service::None);
        for(int round=0;round<9;round++) {
            g.Summon(ride);
            const bool heli=g.Is(Kind::Heli);
            g.Step(horn,dt);
            assert(g.siren && g.call.stage==1 && g.call.service==duty && g.toast==Toast::Call);
            const Story& story=StoryAt(g.call.story);
            assert(story.service==duty && (story.ride==Kind::Heli)==heli);
            assert(Distance(g.Player(),g.call.scene)>150. && g.call.par>20.);
            assert((Terrain(g.call.scene.x,g.call.scene.y)< -1.)==(story.task==Task::Hoist));
            // Park at the scene the way he would, then at the place it has to go.
            auto rest=[&](Pose at,double lift,double seconds) {
                for(int i=0;i<int(seconds/dt);i++) {
                    Pose& p=g.fleet[g.active];
                    p.x=at.x+(heli?0.:4.); p.y=at.y; p.z=at.z+lift; p.speed=p.vz=0.;
                    if(heli) g.airborne=true;
                    g.Step(none,dt);
                }
            };
            const int before=g.rescues[int(duty)];
            if(story.task==Task::Catch) {
                // It keeps moving, so being near is not enough. He has to reach it.
                rest(g.call.scene,0.,2.);
                assert(g.call.stage==1 || g.call.stage==2);
                for(int i=0;i<300 && g.call.stage<4;i++) {
                    Pose& p=g.fleet[g.active];
                    p.x=g.call.guest.x; p.y=g.call.guest.y; p.speed=0.;
                    g.Step(none,dt);
                }
            } else {
                rest(g.call.scene,heli?18.:0.,story.task==Task::Douse?7.:g.call.need+.6);
                if(story.deliver) {
                    assert(g.call.stage==3 && g.call.aboard);
                    assert(Distance(g.call.goal,g.call.scene)>150.);
                    rest(g.call.goal,heli?6.:0.,.5);
                }
            }
            assert(g.call.stage==4 && g.call.medals>=1 && g.call.medals<=3 && g.toast==Toast::Rescue);
            assert(g.rescues[int(duty)]==before+1 && !g.siren);
            if(story.task==Task::Douse) assert(g.fires[g.callFire].heat< -1.e6);
            for(int i=0;i<int(5.2/dt);i++) g.Step(none,dt);
            assert(g.call.stage==0);
            ++finished;
        }
        // Stepping out keeps the call. Another ride gives it back. A restart keeps the count.
        g.Summon(ride);
        g.Step(horn,dt);
        assert(g.call.stage==1);
        if(!g.Is(Kind::Heli)) {
            g.Step(use,dt);
            assert(g.active==Foot && g.call.stage==1);
        }
        g.Summon(FindModel("Sport"));
        g.Step(none,dt);
        assert(g.call.stage==0);
        const int total=g.rescues[int(duty)];
        g.Restart();
        assert(g.rescues[int(duty)]==total && g.call.stage==0);
    }
    // An ordinary ride never gets a call.
    Game plain;
    plain.Summon(FindModel("Sport"));
    plain.Step(horn,dt);
    assert(plain.call.stage==0 && plain.Duty()==Service::None);
    if(!Faults) std::printf("PASS  %d emergency calls for police, fire brigade and ambulance\n",finished);
}

// The sky: days pass, every kind of weather comes by, everything changes gently, a
// rainbow follows rain, lightning keeps its distance, and both buttons work.
static void check_weather() {
    Control none;
    for(int fps:{15,60,144}) {
        Game g;
        const double dt=1./fps;
        bool seen[int(Climate::Count)]{}, night=false, day=false, bow=false;
        int days=0;
        double last=g.weather.hour, dayStart=0., longest=0., shortest=1.e9;
        Weather was=g.weather;
        for(double t=0.;t<4200.;t+=dt) {
            g.Step(none,dt);
            const Weather& w=g.weather;
            assert(w.hour>=0. && w.hour<24.);
            for(double v:{w.cover,w.rain,w.mist,w.wet,w.wind,w.bow,w.flash,w.Daylight(),w.Night()}) assert(v>=0. && v<=1.);
            assert(w.Sun()>=-1. && w.Sun()<=1.);
            // Nothing jumps: the heaviest change is the rush after a button, and no button here.
            assert(std::abs(w.cover-was.cover)<=dt*.05 && std::abs(w.rain-was.rain)<=dt*.08);
            assert(std::abs(w.mist-was.mist)<=dt*.04 && std::abs(w.bow-was.bow)<=dt*.23);
            if(w.rain>0.) assert(w.cover>.5);
            if(w.bolts>was.bolts) {
                assert(w.now==Climate::Storm && w.flash==1.);
                assert(std::hypot(w.boltX-g.Player().x,w.boltY-g.Player().y)>300.);
            }
            assert(w.booms<=w.bolts && w.bolts-w.booms<=1);
            if(w.hour<last) {
                if(days++) { longest=std::max(longest,t-dayStart); shortest=std::min(shortest,t-dayStart); }
                dayStart=t;
            }
            last=w.hour;
            seen[int(w.now)]=true;
            night|=w.Night()>.99 && w.Daylight()<.01;
            day|=w.Daylight()>.99 && w.Night()<.01;
            bow|=w.bow>.9;
            was=w;
        }
        assert(days>=4 && night && day && bow);
        assert(shortest>700. && longest<1000.);
        // Every kind comes by itself, but for snow: that waits for the weeks round Christmas (Tests/Kerst.cpp).
        for(int k=0;k<int(Climate::Count);k++) assert(seen[k]==(Climate(k)!=Climate::Snow));
        assert(g.weather.bolts>3 && g.weather.booms>=g.weather.bolts-1);
    }
    // The weather button goes round all six and the change shows within seconds.
    Game g;
    Control sky; sky.weather=true;
    Control clock; clock.clock=true;
    const double dt=1./60.;
    for(int k=1;k<=int(Climate::Count);k++) {
        g.Step(sky,dt);
        assert(int(g.weather.now)==k%int(Climate::Count));
        assert(g.toast==Toast::Weather && g.toastValue==int(g.weather.now) && g.sound==Cue::Chime);
        for(int i=0;i<60*14;i++) g.Step(none,dt);
        const Weather& w=g.weather;
        if(w.now==Climate::Rain || w.now==Climate::Storm) assert(w.rain>.5 && w.wet>.4);
        if(w.now==Climate::Mist) assert(w.mist>.9 && w.rain<.05);
        if(w.now==Climate::Snow) assert(w.snow>.5 && w.rain<.05 && w.white>.3);
        if(w.now==Climate::Storm) assert(w.bolts>0);
        if(w.now==Climate::Sunny) assert(w.rain==0. && w.cover<.4);
    }
    // The clock button: evening, night, morning, noon, and it is dark only at night.
    Game d;
    assert(d.weather.Part()==Daypart::Morning && d.weather.Night()==0.);
    const Daypart order[]={Daypart::Noon,Daypart::Evening,Daypart::Night,Daypart::Morning};
    for(Daypart part:order) {
        d.Step(clock,dt);
        assert(d.toast==Toast::Daytime && d.toastValue==int(part));
        for(int i=0;i<60*8;i++) d.Step(none,dt);
        assert(d.weather.Part()==part && d.weather.warp<0.);
        assert((d.weather.Night()>.9)==(part==Daypart::Night));
        if(part==Daypart::Evening) assert(d.weather.Sun()>.05 && d.weather.Sun()<.3);
    }
    // A new session keeps the sky as it was.
    d.Step(sky,dt);
    const Climate kept=d.weather.now;
    d.Restart();
    assert(d.weather.now==kept);
    Weather fixed; fixed.Set(Climate::Storm,22.);
    assert(fixed.rain==1. && fixed.wet==1. && fixed.Night()==1. && fixed.dark);
    if(!Faults) std::puts("PASS weather: days and nights, five kinds of weather, rainbow, lightning, both buttons");
}

// The rocket: a countdown, a flight, a landing on its own pad, and a ride up with him in it.
void check_rocket() {
    Control none, use, jump; use.use=true; jump.jump=true;
    const double dt=1./60.;
    Game g;
    g.fleet[Foot]={RocketX-200.,RocketY,Ground,0.};
    g.Step(use,dt);
    int seen=0;
    double high=0.;
    for(int i=0;i<60*150 && !(g.space.events&Spaceport::Touchdown);i++) { g.Step(none,dt); seen|=1<<g.space.stage; high=std::max(high,g.space.height); }
    assert(seen==31 && g.space.flights==1 && high>3000. && g.space.height==0.);
    // Aboard: the short countdown, up, out through the hatch and down on his parachute.
    Game r;
    if(r.active!=Foot) r.Step(use,dt);
    assert(r.active==Foot);
    r.fleet[Foot]={Spaceport::LiftX,Spaceport::LiftY,Ground,0.};
    assert(r.space.AtLift(r));
    r.Step(use,dt);
    assert(r.space.aboard && r.space.stage==Spaceport::Counting);
    r.Step(use,dt);
    assert(!r.space.aboard && Terrain(r.Player().x,r.Player().y)>0.);
    r.Step(use,dt);
    assert(r.space.aboard);
    // He is not thrown out by himself any more: he jumps when he is high enough.
    double top=0.; int steps=0; bool jumped=false;
    for(;steps<60*200 && (r.space.aboard || r.airborne);steps++) {
        const bool now=!jumped && r.space.aboard && r.space.height>Spaceport::Jump;
        jumped|=now;
        r.Step(now?use:none,dt); top=std::max(top,r.Player().z);
    }
    assert(jumped && !r.space.aboard && r.space.trips==1 && top>1400. && !r.airborne && steps<60*100);
    // Anything that takes him elsewhere also takes him out of the rocket.
    r.fleet[Foot]={Spaceport::LiftX,Spaceport::LiftY,Ground,0.};
    for(int i=0;i<60*200 && !r.space.AtLift(r);i++) r.Step(none,dt);
    r.Step(use,dt); assert(r.space.aboard);
    r.Travel(11); assert(!r.space.aboard);
    if(!Faults) std::printf("PASS rocket: flies itself home, and a ride to %.0f m and back in %.0f s\n",top,steps*dt);
}

void check_crashes();

int main() {
    check_rocket();
    check_crashes();
    check_weather();
    check_calls();
    check_sandbox();
    check_motion();
    check_activities();
    check_region();
    for(int fps:{15,30,60,90,144}) {Game g;drive(g,fps);}
    Control gas; gas.go=1.;
    Control use; use.use=true;
    Game g; g.Step(use,.02);
    g.walls.push_back({at::VX(-533.),at::VY(0.),1.,3.,15.});
    for(int i=0;i<150;++i)g.Step(gas,.02);
    assert(g.Player().x<at::VX(-534.));
    g.walls.clear(); g.Recover();
    g.fleet[Rally].yaw=1.570796;
    g.fleet[Rally].x=at::VX(-380.);
    for(int i=0;i<800 && !g.splash;++i)g.Step(gas,.02);
    assert(g.splash>0.);
    for(int i=0;i<45;++i)g.Step({},.02);
    assert(g.Player().z>2.6 && g.Player().speed==0.);
    g.Recover();
    assert(g.active==Rally && Distance(g.Player(),Game::Home(Rally))<.01);
    g.Step(use,.02);
    g.fleet[Foot]={PierX,172.};
    g.Step(use,.02);
    assert(g.active==Launch);
    for(int i=0;i<150;++i)g.Step(gas,.02);
    assert(g.Player().y>215.);
    g.Recover(); g.Step(use,.02);
    assert(g.active==Foot && g.Player().z>2.);
    g.fleet[Foot]=Game::Home(Aircraft);g.Step(use,.02);
    for(int i=0;i<200;++i)g.Step(gas,.02);
    assert(g.airborne); g.Step(use,.02); assert(g.active==Aircraft);
    Control brake; brake.brake=1.;
    for(int i=0;i<250;++i)g.Step(brake,.02);
    assert(!g.airborne);g.Step(use,.02);assert(g.active==Foot);
    if(Faults) { std::printf("%d things wrong\n",Faults); return 1; }
    if(!Faults) std::puts("PASS  walls, sea recovery, reset, boat trip, assisted landing and safe exit");
}
