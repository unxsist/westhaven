// Collisions, damage, explosions and whatever comes back afterwards.
#include "IslandTraffic.h"
#include "IslandCityFloor.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace island;

static int bad=0;       // it goes on after a fault: so one run shows them all
static void need(bool ok,const char* what,double a=0.,double b=0.) {
    if(ok || ++bad>30) return;
    std::printf("FAIL crash: %s  (%g, %g)\n",what,a,b);
}

// A lonely stretch of level ground beside the stunt park's road, without parked rides.
static void seat(Game& g,const char* id,double x,double y,double yaw,double speed) {
    g.crash.Renew(g); g.crash.loose.clear();
    const double z=std::max(Ground,g.Floor(x,y,Surface(x,y)+.5));       // the streets of the cities go up and down
    g.fleet[Foot]={x,y,z,yaw};
    g.Summon(FindModel(id));
    g.fleet[Garage]={x,y,z,yaw,0.,0.,speed,0.};
    g.airborne=false;
    for(int i=0;i<60;i++) g.crash.Step(g,1./60.);   // the first moments of a new ride are protected
    g.fleet[Garage]={x,y,z,yaw,0.,0.,speed,0.};
}

static void momentum() {
    Body2 a,b;
    a.x=0.; a.vx=20.; a.mass=1.5;
    b.x=4.4; b.vx=-4.; b.mass=3.; b.y=.4;
    Contact c;
    need(Touching(a,b,c),"two cars nose to nose touch");
    need(c.nx>.99,"the normal points from one to the other",c.nx);
    const double mx=a.mass*a.vx+b.mass*b.vx,my=a.mass*a.vy+b.mass*b.vy;
    const double energy=a.mass*a.vx*a.vx+b.mass*b.vx*b.vx;
    const double s=Collide(a,b,c,.26);
    need(std::abs(s-24.)<1e-6,"closing speed",s);
    need(std::abs(a.mass*a.vx+b.mass*b.vx-mx)<1e-9 && std::abs(a.mass*a.vy+b.mass*b.vy-my)<1e-9,"momentum is kept");
    need(a.mass*(a.vx*a.vx+a.vy*a.vy)+b.mass*(b.vx*b.vx+b.vy*b.vy)<energy,"energy is not created");
    need(a.vx<b.vx,"they part");
    b.y=9.;
    need(!Touching(a,b,c),"a car in the next lane does not touch");
    b.y=0.; b.z=5.;
    need(!Touching(a,b,c),"a car on the bridge above does not touch");
    std::puts("PASS  crash: momentum, contact and height");
}

// Ram the first ordinary car that comes by. Returns its number.
static int ram(Game& g,RoadNetwork& roads,const char* id,double speed,bool side) {
    int target=-1;
    for(int wait=0;wait<1200 && target<0;wait++) {              // it is busy there: a moment later there is room
        if(wait) roads.Step(1./60.,{},true,false);
        for(int i=0;i<int(roads.Cars().size()) && target<0;i++) {
            const Driver& c=roads.Cars()[i];
            if(c.loose || c.type!=Body::Sedan || !wijk::Planned(c.p.x,c.p.y) || c.p.speed<4. || roads.Where(i).junction>=0) continue;
            // On the level, with a street as wide as he needs beside him.
            bool level=true; for(double u:{-12.,0.,12.,30.}) for(double v:{-9.,0.,9.}) level=level && std::abs(Terrain(c.p.x+u*std::cos(c.p.yaw)-v*std::sin(c.p.yaw),c.p.y+u*std::sin(c.p.yaw)+v*std::cos(c.p.yaw))-Terrain(c.p.x,c.p.y))<.35;
            if(!level) continue;
            // From the side he starts in the other lane: nobody may be driving on that very spot.
            const double sx=c.p.x+7.*std::sin(c.p.yaw),sy=c.p.y-7.*std::cos(c.p.yaw);
            bool room=true;
            for(int k=0;k<int(roads.Cars().size()) && side;k++)
                if(k!=i && std::hypot(roads.Cars()[k].p.x-sx,roads.Cars()[k].p.y-sy)<7.) room=false;
            if(room) target=i;
        }
    }
    need(target>=0,"there is traffic in the city"); if(target<0) std::exit(1);
    const Pose c=roads.Cars()[target].p;
    const double yaw=side?c.yaw+1.5708:c.yaw;
    const double back=side?7.:9.;
    seat(g,id,c.x-back*std::cos(yaw),c.y-back*std::sin(yaw),yaw,speed);
    Control go; go.go=1.;
    for(int i=0;i<60 && !roads.Cars()[target].loose;i++) {
        g.Step(go,1./60.);
        if(g.active==Foot) break;
    }
    return target;
}

static void traffic() {
    RoadNetwork roads;
    roads.Build();
    Game g;
    g.crash.roads=&roads;
    const int car=ram(g,roads,"Sport",34.,true);
    need(roads.Cars()[car].loose,"a hard hit knocks a car out of its lane");
    need(g.crash.loose.size()>=1,"and it is loose");
    need(g.Player().speed<33. && g.Player().speed>6.,"the player slows down but keeps going",g.Player().speed);
    double flies=0.;
    for(const Loose& l:g.crash.loose) if(l.id==car) flies=std::hypot(l.vx,l.vy);
    need(flies>5.,"it flies away",flies);      // the bus in the lane between them rolls over against it, and leans on it
    need(roads.MinimumGap()>-.01,"the others close up safely",roads.MinimumGap());
    // It comes to rest, gets back on its wheels and drives on, or leaves when nobody looks.
    double highest=0.;
    bool poof=false;
    g.fleet[g.active].speed=0.;
    int steps=0;
    Control stay;
    for(;steps<60*60 && (roads.Cars()[car].loose || g.crash.loose.size());steps++) {
        g.Step(stay,1./60.);
        for(const auto& e:g.crash.events) poof|=e.type==Happening::Poof;
        roads.Step(1./60.,g.Player(),false,false);
        for(const Loose& l:g.crash.loose) highest=std::max(highest,l.z-std::max(Ground,Terrain(l.x,l.y)));
    }
    need(!roads.Cars()[car].loose,"it finds its lane again");
    need(highest>1.2,"it left the ground",highest);
    need(steps<60*50,"within a minute",steps/60.);
    for(int i=0;i<900;i++) roads.Step(1./60.,g.Player(),false,false);
    need(roads.MinimumGap()>-.01,"and the lane is orderly",roads.MinimumGap());
    double pace=0.;
    for(int i=0;i<60*40;i++) { roads.Step(1./60.,{},true,false); pace=std::max(pace,roads.Cars()[car].p.speed); }
    need(pace>3.,"it drives",pace);

    // Heavy rides hardly notice. Small ones do.
    // (Each time in a street of its own, at eight moments: behind the wreck of the one before a kart keeps its speed.)
    for(int k=0;k<8;k++) {
        RoadNetwork street; street.Build(); Game h; h.crash.roads=&street; for(int i=0;i<k*200;i++) street.Step(1./60.,{},true,false);
        ram(h,street,"Schoolbus",24.,true); const double bus=h.Player().speed;
        ram(h,street,"Kart",24.,true); const double kart=h.Player().speed;
        need(bus>20. && kart<bus-6.,"a bus ploughs on, a kart is stopped",bus,kart);
    }

    // A tap only nudges, and the other honks.
    int taps=0,honks=0;
    const int other=ram(g,roads,"Sport",0.,false);
    (void)other;
    for(int i=0;i<150;i++) g.Step({},1./60.);   // whoever honked just now is quiet again
    for(int tries=0;tries<1;tries++) {
        g.crash.loose.clear();
        int t=-1;
        for(int i=0;i<int(roads.Cars().size());i++) if(!roads.Cars()[i].loose && roads.Cars()[i].p.speed<.3 && roads.Cars()[i].type==Body::Sedan) { t=i; break; }
        need(t>=0,"somebody waits at a light"); if(t<0) std::exit(1);
        const Pose c=roads.Cars()[t].p;
        seat(g,"Sport",c.x-5.4*std::cos(c.yaw),c.y-5.4*std::sin(c.yaw),c.yaw,3.2);
        for(int i=0;i<30;i++) {
            g.fleet[g.active].speed=std::max(g.fleet[g.active].speed,0.);
            g.Step({},1./60.);
            for(const auto& e:g.crash.events) { taps+=e.type==Happening::Tap; honks+=e.type==Happening::Honk; }
        }
        need(!roads.Cars()[t].loose,"a light tap leaves it in its lane");
        need(taps>0 && honks>0,"but it is felt, and heard",taps,honks);
        need(g.crash.condition[Garage]>=1.,"without damage");
    }
    (void)poof;
    std::puts("PASS  crash: traffic is knocked loose and finds its lane again");
}

static void walls() {      // on the level ground of the old middle: where the city was the land goes up and down now
    Game g;
    g.walls.push_back({at::PX(-1100.),at::PY(62.),200.,1.,12.});   // a long wall along x, its face at y=61
    Control go; go.go=1.;
    // A shallow angle: slide along it without losing much.
    seat(g,"Sport",at::PX(-1200.),at::PY(57.4),.25,40.);      // close to it: from further away he is led along it before he ever touches it
    bool scraped=false;
    double far=-1e9;
    for(int i=0;i<90;i++) {
        g.Step(go,1./60.);
        for(const auto& e:g.crash.events) scraped|=e.type==Happening::Scrape || e.type==Happening::Wall;
        far=std::max(far,g.Player().y);
    }
    need(scraped,"grazing a wall throws sparks");
    need(far<at::PY(61.),"the wall holds",far);
    need(g.Player().speed>28. && g.Player().x>at::PX(-1160.),"and he slides on along it",g.Player().speed,g.Player().x);
    need(g.crash.condition[Garage]>.7,"a graze is no disaster",g.crash.condition[Garage]);
    // Straight on: a bounce, and damage that heals.
    seat(g,"Sport",at::PX(-1100.),at::PY(37.),1.5708,30.);
    for(int i=0;i<60;i++) g.Step({},1./60.);
    const double worn=g.crash.condition[Garage];
    need(worn<.85 && worn>.2,"one hard crash dents it",worn);
    need(g.Player().y<at::PY(58.),"he bounced off",g.Player().y);
    for(int i=0;i<60*20;i++) g.Step({},1./60.);
    need(g.crash.condition[Garage]>.99,"and it heals",g.crash.condition[Garage]);
    // Driving gently against it does nothing at all.
    seat(g,"Sport",at::PX(-1100.),at::PY(56.),1.5708,4.);
    for(int i=0;i<30;i++) g.Step({},1./60.);
    need(g.crash.condition[Garage]==1.,"a bump does no damage");
    // With the throttle down he never stays stuck: nose first into the end of a building.
    for(double yaw:{0.,.26,-.26,.02}) for(double off:{0.,4.,-4.}) {
        Game h;
        h.walls.push_back({at::PX(-1090.),at::PY(62.),10.,6.,12.});
        seat(h,"Sport",at::PX(-1106.),at::PY(62.)+off,yaw,8.);
        double most=-1e9,away=0.;      // how far he got from it at any moment: there is sea in the south, and who drives into that is put back towards the wall
        for(int i=0;i<60*12;i++) { h.Step(go,1./60.); most=std::max(most,h.Player().x); away=std::max(away,std::hypot(h.Player().x-at::PX(-1090.),h.Player().y-at::PY(62.))); }
        need(most>at::PX(-1070.) || away>60.,"he swings clear of a wall by himself",yaw,off);      // past it, or away from it
    }
    std::puts("PASS  crash: sliding along walls, dents and healing");
}

static void bang() {
    Game g;
    g.walls.push_back({at::PX(-1100.),at::PY(92.),60.,2.,12.});
    seat(g,"Sport",at::PX(-1100.),at::PY(62.),1.5708,20.);
    g.crash.condition[Garage]=.05;
    int beeps=0,blasts=0,ejected=0,fresh=0;
    double fuse=-1.,flew=0.,back=-1.;
    const double begin=g.time;
    Control go; go.go=1.;
    for(int i=0;i<60*20 && back<0.;i++) {
        g.Step(g.active==Foot || g.crash.fuse>0.?Control{}:go,1./60.);
        for(const auto& e:g.crash.events) {
            beeps+=e.type==Happening::Beep; blasts+=e.type==Happening::Blast;
            ejected+=e.type==Happening::Eject; fresh+=e.type==Happening::Fresh;
        }
        if(g.crash.fuse>0. && fuse<0.) fuse=g.time;
        if(blasts && flew==0.) flew=g.time;
        if(fresh) back=g.time;
        if(blasts) need(g.active==Foot,"he is out of it");
    }
    need(fuse>begin && beeps>=6,"it beeps first",beeps);
    need(std::abs(flew-fuse-Crash::Fuse)<.1,"for two seconds",flew-fuse);
    need(blasts==1 && ejected==1 && fresh==1,"one bang, one flight, one new ride");
    need(back-flew<9.,"soon after",back-flew);
    need(!g.airborne && g.Player().z>2.4,"he stands on his feet",g.Player().z);
    const double near=Distance(g.Player(),g.fleet[Garage]);
    need(g.present[Garage] && near<16. && near>1.5,"and the new one is beside him",near);
    need(g.crash.condition[Garage]==1.,"as good as new");
    need(g.Nearby()==Garage,"and he can get in");
    Control use; use.use=true;
    g.Step(use,1./60.);
    need(g.active==Garage,"and drive on");
    std::printf("PASS  crash: fuse, bang, parachute and a new ride %.1f s later\n",back-flew);
}

// Fly down onto level ground in every way a child might.
static bool landing(const char* id,const Control& c,double height,double speed,double yaw=0.,double x=at::PX(-1400.),double y=at::PY(62.)) {          // a dive takes 600 metres: from one end of the park to the other
    Game g;
    seat(g,id,x,y,yaw,0.);
    g.fleet[Garage]={x,y,Ground+height,yaw,0.,0.,speed,0.};
    g.airborne=true;
    for(int i=0;i<60*30 && g.active!=Foot && g.airborne;i++) g.Step(c,1./60.);
    return g.active!=Foot;
}

static void landings() {
    Control brake,gentle,dive,red,plummet;
    brake.brake=1.;
    gentle.up=-.6; gentle.go=.6;
    red.up=-1.;
    dive.up=-1.; dive.go=1.;
    plummet=dive; plummet.boost=true;
    for(const char* id:{"Plane","Liner"}) {
        need(landing(id,brake,120.,50.),"a landing with the brake is fine");
        need(landing(id,gentle,60.,50.),"a gentle descent is fine");
        need(landing(id,red,150.,50.),"holding only the red button is fine");
        need(!landing(id,dive,150.,50.),"a full dive with the throttle open goes bang");
        need(!landing(id,plummet,100.,50.),"and on the turbo too");
    }
    for(const char* id:{"Chopper"}) {
        need(landing(id,red,80.,0.),"a helicopter may come down as fast as it can");
        need(landing(id,dive,80.,20.),"moving or not");
    }
    // Into a building: hard is a bang, brushing past is not.
    Game g;
    g.walls.push_back({at::PX(-1000.),at::PY(62.),20.,20.,400.});
    seat(g,"Plane",at::PX(-1300.),at::PY(62.),0.,0.);
    g.fleet[Garage]={at::PX(-1200.),at::PY(62.),43.,0.,0.,0.,55.,0.}; g.airborne=true; g.hold=43.;
    Control go; go.go=1.;
    int bangs=0;
    for(int i=0;i<60*12 && g.active==Garage;i++) g.Step(go,1./60.);
    bangs=g.crash.blasts;
    need(bangs==1 && g.active==Foot,"a plane into a tower goes bang",bangs);
    for(int i=0;i<60*40 && g.crash.lost>=0;i++) g.Step({},1./60.);
    need(g.crash.lost<0 && g.present[Garage],"and a new plane waits");
    need(!g.airborne,"with the pilot safely down");
    // However far the parachute took him, the new ride comes to him: next to him, not on top of him.
    for(const char* id:{"Plane","Liner","Cessna172","Boeing747","Chopper","Sport"}) {
        Game far;
        seat(far,id,at::PX(-1300.),at::PY(62.),0.,0.);
        const double half=std::max(far.Ride(Garage).length,far.Ride(Garage).width)*.5;
        far.crash.Boom(far);
        far.fleet[Foot]={at::PX(-900.),at::PY(62.),Surface(at::PX(-900.),at::PY(62.))}; far.airborne=false;
        for(int i=0;i<60*10 && far.crash.lost>=0;i++) far.Step({},1./60.);
        const double away=std::hypot(far.fleet[Garage].x-far.fleet[Foot].x,far.fleet[Garage].y-far.fleet[Foot].y);
        need(far.crash.lost<0 && away<half+12. && away>half*.8,"the new ride waits beside him",away,half);
    }
    std::printf("PASS  crash: rough landings up to %.0f m/s are forgiven, dives and towers are not\n",Crash::DiveLimit);
}

static void barrels() {
    Game g;
    for(int i=0;i<8;i++) g.AddBarrel(at::PX(-1000.+i*5.),at::PY(62.+(i%2)*2.));
    g.AddBarrel(at::PX(-900.),at::PY(62.));                              // too far to be part of it
    const int crate=g.AddProp(Toy::Box,at::PX(-1002.),at::PY(66.));
    seat(g,"Sport",at::PX(-1030.),at::PY(62.),0.,30.);
    Control go; go.go=1.;
    double first=-1.,last=-1.;
    for(int i=0;i<60*6;i++) {
        g.Step(g.crash.blasts?Control{}:go,1./60.);
        for(const auto& e:g.crash.events) if(e.type==Happening::Blast) { if(first<0.) first=g.time; last=g.time; }
        if(g.crash.blasts && g.active!=Foot) g.fleet[g.active].speed=0.;
    }
    need(g.crash.blasts>=8,"one barrel sets off the rest",g.crash.blasts);
    need(last-first>.3 && last-first<4.,"one after the other",last-first);
    need(g.props[8].z>0.,"the far one stands");
    need(g.props[crate].moved,"loose things are blown about");
    // On foot a barrel just rolls.
    Game w;
    w.AddBarrel(at::PX(-1000.),at::PY(62.));
    w.fleet[Foot]={at::PX(-1003.),at::PY(62.),Ground,0.};
    Control run; run.go=1.; run.boost=true;
    for(int i=0;i<90;i++) w.Step(run,1./60.);
    need(w.crash.blasts==0 && w.props[0].moved,"walking into one is harmless");
    std::puts("PASS  crash: red barrels, chain reactions and harmless kicks");
}

static void scenery() {
    Game g;
    g.walls.push_back({at::PX(-1000.),at::PY(62.),.5,3.,4.});
    const int post=g.crash.AddFrail(Brittle::Lamp,at::PX(-1040.),at::PY(62.),Ground,8.,.15);
    const int fence=g.crash.AddFrail(Brittle::Barrier,at::PX(-1000.),at::PY(62.),Ground,.9,.3,.3,1.6,0);
    Control go; go.go=1.;
    seat(g,"Sport",at::PX(-1070.),at::PY(62.),0.,30.);
    for(int i=0;i<150;i++) g.Step(go,1./60.);
    need(g.crash.frails[post].down,"a lamp post goes over");
    need(std::abs(g.crash.frails[post].tilt-1.5708)<.2,"and lies flat along the way he went",g.crash.frails[post].tilt);
    need(g.crash.frails[fence].down && g.walls[0].top<0.,"a barrier gives way, and its wall with it");
    need(g.Player().x>at::PX(-995.) && g.Player().speed>20.,"he drove straight through",g.Player().x,g.Player().speed);
    need(g.crash.condition[g.active]==1.,"without damage");
    // Standing again a minute later, when he is gone.
    g.fleet[g.active]={at::VX(-300.),at::VY(62.),Ground};
    for(int i=0;i<60*70;i++) g.Step({},1./60.);
    need(!g.crash.frails[post].down && !g.crash.frails[fence].down && g.walls[0].top==4.,"everything stands again");
    // Slowly, the barrier just stops him.
    seat(g,"Sport",at::PX(-1012.),at::PY(62.),0.,5.);
    for(int i=0;i<60;i++) { g.fleet[g.active].speed=std::min(g.fleet[g.active].speed,5.); g.Step(go,1./60.); }
    need(!g.crash.frails[fence].down && g.Player().x<at::PX(-1001.),"at walking pace it holds",g.Player().x);
    // A restart puts everything back at once.
    seat(g,"Sport",at::PX(-1030.),at::PY(62.),0.,30.);
    for(int i=0;i<90;i++) g.Step(go,1./60.);
    need(g.crash.frails[fence].down,"down again");
    g.Restart();
    need(!g.crash.frails[fence].down && g.walls[0].top==4. && g.present[Rally],"a restart tidies up");
    // A whole row of crates side by side: whichever of them he catches, with the middle or with one corner, he goes on. And a railing that he
    // only scrapes along stays where it is.
    for(const char* id:{"MonsterTruck","Sport","Schoolbus"}) for(double off:{0.,.7,1.3,-1.}) {
        Game h;
        for(int i=-3;i<4;i++) { h.walls.push_back({-2430.,-120.+i*2.6,1.1,1.1,9.}); h.crash.AddFrail(Brittle::Stall,-2430.,-120.+i*2.6,Ground,6.1,.6,1.22,1.22,i+3); }
        seat(h,id,-2460.,-120.+off,0.,35.);
        for(int i=0;i<90;i++) h.Step(go,1./60.);
        need(h.crash.broken>=1 && h.crash.hits==0 && h.Player().speed>20. && h.Player().x>-2420.,"a row of crates flies aside",h.Player().x+2430.,h.Player().speed);
    }
    Game r;
    for(int i=0;i<30;i++) { r.walls.push_back({-2470.+i*4.,-123.,1.9,.12,4.}); r.crash.AddFrail(Brittle::Barrier,-2470.+i*4.,-123.,Ground,1.,.3,1.95,.3,i); }
    seat(r,"Sport",-2460.,-121.4,-.06,20.);
    Control along; along.go=.6;
    for(int i=0;i<60*4;i++) r.Step(along,1./60.);
    need(r.crash.broken==0,"a railing that he scrapes along stays",r.crash.broken);
    std::puts("PASS  crash: posts and barriers fall, and stand again when nobody looks");
}

static void caps() {
    RoadNetwork roads;
    roads.Build();
    Game g;
    g.crash.roads=&roads;
    seat(g,"Sport",850.,-60.,0.,0.);        // beside the foot of the great bridge
    size_t most=0;
    int bits=0;
    for(int n=0;n<14;n++) {
        g.crash.Blast(g,900.+n*36.,-90.,Crossing(900.+n*36.)+.5,1.6);
        for(int i=0;i<20;i++) {
            g.Step({},1./60.);
            roads.Step(1./60.,g.Player(),false,false);
            most=std::max(most,g.crash.loose.size());
            need(g.crash.events.size()<=96,"events are capped",double(g.crash.events.size()));
        }
        int alive=0;
        for(const Bit& b:g.crash.bits) alive+=b.life>0.;
        bits=std::max(bits,alive);
    }
    need(most>8 && int(most)<=Crash::MostLoose,"never more loose cars than the cap",double(most));
    need(bits>60 && bits<=Crash::MostBits,"nor debris",bits);
    for(int i=0;i<60*75;i++) { g.Step({},1./60.); roads.Step(1./60.,g.Player(),false,false); }
    need(g.crash.loose.empty(),"the road is clear again",double(g.crash.loose.size()));
    int adrift=0;
    for(const Driver& c:roads.Cars()) adrift+=c.loose;
    need(adrift==0,"and nobody is left behind",adrift);
    need(roads.MinimumGap()>-.01,"with room between the cars",roads.MinimumGap());
    std::printf("PASS  crash: %d loose cars and %d pieces at most, and the road clears\n",int(most),bits);
}

// A call goes on when the ride blows up half way.
static void duty() {
    Game g;
    g.fleet[Foot]={at::PX(-1085.),at::PY(62.),Ground,0.};
    g.Summon(PickModel({"Politie","PoliceSuv"}));
    Control horn; horn.horn=true;
    g.Step(horn,1./60.);
    need(g.call.stage==1,"a call comes in",g.call.stage);
    const int story=g.call.story;
    for(int i=0;i<90;i++) g.Step({},1./60.);
    g.crash.Boom(g);
    need(g.active==Foot,"the car is gone");
    for(int i=0;i<60*15 && g.crash.lost>=0;i++) g.Step({},1./60.);
    need(g.crash.lost<0 && g.call.stage>=1 && g.call.story==story,"the call is still on",g.call.stage,g.crash.lost);
    Control use; use.use=true;
    g.Step(use,1./60.);
    for(int i=0;i<30;i++) g.Step({},1./60.);
    need(g.active==Garage && g.call.stage>=1 && g.call.story==story,"and goes on in the new car",g.call.stage);
    std::puts("PASS  crash: an emergency call survives the bang");
}

// Out at sea the new boat is right under him.
static void afloat() {
    Game g;
    g.fleet[Foot]={Lakes[0].x,Lakes[0].y,Ground,0.};
    g.Summon(FindModel("Boat"));
    for(int i=0;i<90;i++) g.Step({},1./60.);
    const double size=std::hypot(g.Player().x-Lakes[0].x,g.Player().y-Lakes[0].y);
    g.crash.Boom(g);
    bool wet=false;
    for(int i=0;i<60*15 && g.active==Foot;i++) { g.Step({},1./60.); wet|=g.splash>0.; }
    need(g.active==Garage && !wet,"he floats down into the new boat",g.active,size);
    std::puts("PASS  crash: a new boat catches him");
}

// The first straight run: hold the throttle and nothing else, whatever comes by.
static void opening() {
    int runs=0;
    for(double wait=0.;wait<75.;wait+=1.5,++runs) {
        RoadNetwork roads;
        roads.Build();
        Game g;
        g.crash.roads=&roads;
        for(double t=0.;t<wait;t+=1./30.) roads.Step(1./30.,g.Player(),true,false);
        g.active=Rally;
        g.fleet[Rally]={at::VX(-553.),at::VY(0.),3.};
        Control go; go.go=1.;
        for(int i=0;i<30*9 && !g.didJump;i++) { roads.Step(1./30.,g.Player(),false,false); g.Step(go,1./30.); }
        need(g.didJump,"the first run reaches the jump",wait,g.Player().x);
        need(g.crash.hits==0,"and nobody drives into him",wait,g.crash.hits);
    }
    std::printf("PASS  crash: the first run is clear, %d times out of %d\n",runs,runs);
    // The trips on the turbo, straight through live traffic. Now and then somebody is too late.
    int trips=0,done=0;
    for(int trip:{0,3,4,8}) for(double wait:{0.,20.,40.}) {
        RoadNetwork roads;
        roads.Build();
        Game g;
        g.crash.roads=&roads;
        g.Travel(trip);
        for(double t=0.;t<wait;t+=1./30.) roads.Step(1./30.,g.Player(),true,false);
        Control go;
        go.use=true;
        g.Step(go,1./30.);
        go={}; go.go=1.; go.boost=true;
        for(int i=0;i<30*33 && g.show<=0.;i++) {
            roads.lookout=g.run!=Free;
            roads.Step(1./30.,g.Player(),g.active==Foot,false);
            g.Step(go,1./30.);
        }
        ++trips; done+=g.show>0.;
    }
    need(done>=trips-1,"traffic makes way for a trip",done,trips);
    std::printf("PASS  crash: %d of %d trips get through live traffic\n",done,trips);
}

// ---- Slow contacts: nothing may hold him, shake him or let him through.

// The same, without any parked ride on the island.
static void alone(Game& g,const char* id,double x,double y,double yaw,double speed,double z=Ground) {
    for(int v=1;v<VehicleCount;v++) g.present[v]=false;
    seat(g,id,x,y,yaw,speed);
    g.fleet[Garage]={x,y,z,yaw,0.,0.,speed,0.};
}
// How far the middle of the ride is inside a wall.
static double within(const Game& g) {
    const Pose& p=g.Player();
    double deep=-1e9;
    for(const Block& b:g.walls) if(b.At(p.z) && !(b.deck && b.top<=p.z+.55))
        deep=std::max(deep,std::min(b.halfX-std::abs(p.x-b.x),b.halfY-std::abs(p.y-b.y)));
    return deep;
}
struct Ridden { double still=0.,twitch=0.,deep=-1e9,moved=0.; };   // the longest wait, jumps of the steering, the deepest in a wall
static Ridden hold(Game& g,const Control& c,double seconds,int rate=60) {
    Ridden r;
    double quiet=0.,turning=0.;
    const Pose begin=g.Player();
    for(int i=0;i<int(seconds*rate);i++) {
        const Pose was=g.Player();
        g.Step(c,1./rate);
        const Pose& p=g.Player();
        quiet=std::hypot(p.x-was.x,p.y-was.y)*rate<.5?quiet+1./rate:0.;
        const double turn=Wrap(p.yaw-was.yaw)*rate;
        r.still=std::max(r.still,quiet);
        r.twitch+=std::abs(turn)>.4 && std::abs(turning)>.4 && turn*turning<0.;
        r.deep=std::max(r.deep,within(g));
        turning=turn;
    }
    r.moved=std::hypot(g.Player().x-begin.x,g.Player().y-begin.y);
    return r;
}
static const char* const Rides[]={"Sport","Kart","Schoolbus","MonsterTruck"};

// Uphill along the railing of the west bridge. He used to keep his height while he touched it,
// and was thrown back as soon as the road was half a metre higher.
static void uphill() {
    for(const char* id:Rides) for(int rate:{30,60,144}) {
        Game g;
        g.walls.push_back({-410.,246.5,280.,1.,60.});
        alone(g,id,-660.,242.,.12,12.,Surface(-660.,242.));
        Control c; c.go=.6; c.steer=.2;
        double off=0.,least=1e9;
        for(int i=0;i<rate*6;i++) {
            g.Step(c,1./rate);
            const Pose& p=g.Player();
            off=std::max(off,std::abs(p.z-Surface(p.x,p.y)));
            least=std::min(least,p.speed);
        }
        need(g.Player().z>Ground+9.,"he gets up the bridge along the railing",rate,g.Player().z);
        need(off<.12 && least>7.,"on the road, and without being thrown back",off,least);
    }
    std::puts("PASS  crash: uphill along a railing");
}

// (All of this on a field that is level for 445 m, west of the old town: x -2665 to -2220, y -345 to 100. The land changes hands; whether
// the field is still a field is looked at first, so that a step in the ground is not taken for a wall that holds him.)
static void field() {
    Game g;
    int shut=0;
    double off=0.;
    for(double x=-2480.;x<=-2380.;x+=4.) for(double y=-240.;y<=-60.;y+=4.) { off=std::max(off,std::abs(Surface(x,y)-Ground)); shut+=g.Obstructed(x,y,Ground,2.); }
    need(off<1e-6 && !shut,"the field of these tests is level and empty",off,shut);
}
static void wedged() {
    Control go,back;
    go.go=1.; back.brake=1.;
    // Against a long wall, forwards and backwards, steering or not: he comes off it by himself.
    for(const char* id:Rides) for(double yaw:{0.,.3,-.3}) for(double steer:{0.,.8,-.8}) for(bool rear:{false,true}) for(int rate:{30,60}) {
        Game g;
        g.walls.push_back({-2440.,-150.,1.,40.,12.});
        alone(g,id,rear?-2430.:-2450.,-150.,yaw,0.);
        Control c=rear?back:go;
        c.steer=steer;
        const Ridden r=hold(g,c,9.,rate);
        char say[96]; std::snprintf(say,sizeof say,"%s: %s, %d steps a second",id,rear?"he backs away from a wall":"he turns away from a wall",rate);
        need(r.still<2.2,say,yaw+steer*10.,r.still);
        need(r.deep<0.,"and it holds him",r.deep);
        need(r.twitch<=6.,"without shaking",r.twitch,yaw+steer*10.);
    }
    // Steering into a wall beside him: along it he goes, with a steady nose.
    for(const char* id:Rides) for(double steer:{-1.,-.5}) for(bool rear:{false,true}) {
        Game g;
        g.walls.push_back({-2455.,-150.,30.,1.,12.});
        alone(g,id,-2455.,-146.4,0.,rear?0.:6.);
        Control c=rear?back:go;
        c.steer=steer;
        const Ridden r=hold(g,c,3.);
        need(r.twitch<=12.,"his nose does not hop along the wall",r.twitch,steer);
        need(r.deep<0. && r.still<1.5,"and he gets on",r.deep,r.still);
    }
    // Boats against a quay, whose rudder turns the other way as soon as they back up.
    for(const char* id:{"Boat","Yacht","Ferry"}) for(double yaw:{0.,.4,1.2}) for(double steer:{0.,.8,-.8}) for(bool rear:{false,true}) {
        Game g;
        const double x=Lakes[0].x,y=Lakes[0].y;
        g.walls.push_back({x+30.,y,1.5,60.,3.});
        alone(g,id,x+(rear?50.:10.),y,yaw,0.,Afloat);
        Control c=rear?back:go;
        c.steer=steer;
        const Ridden r=hold(g,c,10.);
        need(r.still<2.2 && r.deep<0.,"a boat comes off a quay",yaw+steer*10.,r.still);
        need(r.twitch<=20.,"without shivering",r.twitch,yaw+steer*10.);
    }
    // Into a corner: out of it again with the throttle down, and at once in reverse.
    for(const char* id:Rides) for(double yaw:{.4,.785,1.2}) {
        Game g;
        g.walls.push_back({-2430.,-144.,20.,1.,12.});
        g.walls.push_back({-2416.,-160.,1.,20.,12.});
        alone(g,id,-2435.,-160.,yaw,6.);
        Ridden r=hold(g,go,9.);
        need(r.still<2.2 && r.deep<0.,"he finds his way out of a corner",yaw,r.still);
        alone(g,id,-2435.,-160.,yaw,6.);
        hold(g,go,2.);
        r=hold(g,back,2.5);
        need(r.moved>8.,"and can always back out",yaw,r.moved);
    }
    std::puts("PASS  crash: nobody stays stuck against a wall, forwards or backwards");
}

// A door as wide as that of his garage: 4.4 m between two posts, with walls beside them that
// stick out a little less than the posts do.
static void doorposts() {
    Control go; go.go=.5;
    for(const char* id:{"Sport","Kart","LaFerrari","Suv"}) if(FindModel(id)>0) for(double off:{0.,.9,1.2,1.5,1.9,-1.3,-1.7}) {
        Game g;
        for(double way:{1.,-1.}) {
            g.walls.push_back({-2440.,-120.+way*2.5,.15,.3,7.5});
            g.walls.push_back({-2439.95,-120.+way*5.8,.15,3.,7.5});
        }
        alone(g,id,-2448.,-120.+off,0.,3.);
        double at=-1.;
        Ridden r;
        for(int i=0;i<60*5 && at<0.;i++) {
            const Ridden one=hold(g,go,1./60.);
            r.deep=std::max(r.deep,one.deep);
            if(g.Player().x>-2437.) at=i/60.;
        }
        need(at>=0. && at<4.,"a door post does not stop him",off,at);
        need(r.deep<0. && std::abs(g.Player().y+120.)<2.4,"and he is in through the door",r.deep,g.Player().y+120.);
    }
    // Clipping the edge of a post at speed is a scrape. Right into it is still a crash.
    double speed[2];
    for(int full=0;full<2;full++) {
        Game g;
        g.walls.push_back({-2430.,-120.,.3,.3,7.5});
        alone(g,"Sport",-2440.,full?-120.:-120.+.3+1.05-.08,0.,20.);
        hold(g,go,.7);
        speed[full]=g.Player().speed;
        need(full==(g.crash.hits>0),"only a real hit is one",full,g.crash.hits);
    }
    need(speed[0]>17. && speed[1]<8.,"an edge turns him aside, a post stops him",speed[0],speed[1]);
    std::puts("PASS  crash: door posts and corners let him by");
}

// Nothing above may open a way through a wall, however thin, fast or crooked.
static void solid() {
    Control c; c.go=1.; c.boost=true;
    double deepest=-1e9;
    for(const char* id:Rides) for(double speed:{3.,20.,54.}) for(double yaw:{0.,.5,1.1,-1.4}) for(double steer:{0.,1.,-1.}) for(int rate:{30,120}) {
        Game g;
        g.walls.push_back({-2440.,-120.,.08,400.,200.});       // high enough everywhere
        alone(g,id,-2446.,-120.,yaw,speed);
        c.steer=steer;
        for(int i=0;i<rate*4 && g.active==Garage;i++) {
            g.Step(c,1./rate);
            if(std::abs(g.Player().y+120.)>380.) break;
            deepest=std::max(deepest,g.Player().x+2440.);
        }
    }
    need(deepest<-.9,"a thin wall holds whoever drives into it",deepest);
    std::puts("PASS  crash: no way through a thin wall");
}

// Leaning on a car: it rolls along. Not a crash at every step, and never one car inside the other.
static void pushing() {
    for(const char* id:Rides) for(double gas:{.3,1.}) for(double aside:{0.,.9}) for(double across:{0.,1.5708}) {
        Game g;
        alone(g,id,-2450.,-120.,0.,0.);
        const double half=g.Ride().length*.5;
        if(g.Ride().wheel>.8) continue;             // big wheels roll over it
        g.present[Rio]=true;
        g.fleet[Rio]={-2450.+half+(across>0.?.9:2.2)+.3,-120.+aside,Ground,across};
        Control c; c.go=gas;
        double deep=0.;
        int crunches=0;
        for(int i=0;i<60*4;i++) {
            g.Step(c,1./60.);
            for(const auto& e:g.crash.events) crunches+=e.type==Happening::Crunch;
            const Pose& q=g.fleet[Rio];
            const Pose& p=g.Player();
            Body2 a,b;
            a.x=p.x; a.y=p.y; a.z=p.z; a.yaw=p.yaw; a.halfL=half; a.halfW=g.Ride().width*.5;
            b.x=q.x; b.y=q.y; b.z=q.z; b.yaw=q.yaw; b.halfL=2.2; b.halfW=.87;
            Contact touch;
            if(Touching(a,b,touch)) deep=std::max(deep,touch.depth);
        }
        need(g.crash.hits<=3 && crunches<=3,"a push is no pile-up",g.crash.hits,crunches);
        need(deep<.45,"and one car does not sink into the other",deep,across);
        need(g.Player().x>-2443. && g.Player().speed>2.5,"he gets on",g.Player().x,g.Player().speed);
        need(g.crash.condition[Garage]==1.,"without damage");
    }
    // A car that stands partly in a wall can be moved like any other.
    Game g;
    g.walls.push_back({-2430.,-120.,30.,1.,12.});
    alone(g,"Sport",-2446.,-118.1,0.,0.);
    g.present[Rio]=true;
    g.fleet[Rio]={-2440.,-118.4,Ground,0.};
    Control c; c.go=.5;
    hold(g,c,4.);
    need(g.fleet[Rio].x>-2437.,"a car in the edge of a wall is no rock",g.fleet[Rio].x+2440.);
    need(g.Player().x>-2441.,"and he is past the spot",g.Player().x+2440.);
    // With a car right under him the monster truck climbs onto it and drives off.
    Game h;
    alone(h,"MonsterTruck",-2440.,-120.,1.,0.);
    h.present[Rio]=true;
    h.fleet[Rio]={-2439.3,-119.6,Ground,0.};
    c.go=1.;
    const Ridden r=hold(h,c,3.);
    need(r.still<.8 && r.moved>10.,"a car under the big wheels is no trap",r.still,r.moved);
    // A car he has shoved against the wall of the garage, with another behind it or not: he swings
    // clear of it by himself, forwards and backwards, and to the side he steers to.
    for(const char* id:{"Sport","Kart","Suv"}) for(double across:{0.,1.5708}) for(double aside:{0.,.6}) for(double steer:{0.,.6,-.6}) for(bool rear:{false,true}) {
        Game j;
        const double front=-2430.-1.-(across>0.?.9:2.2)-.1;
        j.walls.push_back({-2430.,-120.,1.,14.,12.});
        alone(j,id,front-(across>0.?.9:2.2)-j.Ride().length*.5-3.5,-120.+aside,rear?3.14159:0.,0.);
        j.present[Rio]=true;
        j.fleet[Rio]={front,-120.,Ground,across};
        Control k;
        k.steer=steer;
        (rear?k.brake:k.go)=1.;
        const Ridden q=hold(j,k,8.);
        need(q.still<1.6,"a car against the wall is no trap",q.still,steer+(rear?10.:0.)+across*100.);
        need(q.deep<0.,"and he stays out of the wall",q.deep);
    }
    std::puts("PASS  crash: pushing a car along");
}

// A child at the wheel around his own house: he holds a button for a while, and then another.
static void court() {
    uint32_t seed=7u;
    const auto any=[&] { seed=1664525u*seed+1013904223u; return (seed>>8)*(1./16777216.); };
    double total=0.,waited=0.,longest=0.,twitch=0.,deep=-1e9;
    int waits=0;
    for(const char* id:{"Sport","Kart","LaFerrari","Suv"}) if(FindModel(id)>0) for(int trial=0;trial<30;trial++) {
        Game g;
        g.Furnish(HouseInside);
        g.Settle();
        for(int v=1;v<VehicleCount;v++) if(v<Parked+61 || v>Parked+64) g.present[v]=false;
        Pose s;
        do s={HomeX-50.+any()*36.,HomeY-42.+any()*84.,HomeZ,any()*6.283};
        while(g.Obstructed(s.x,s.y,s.z,2.8) || g.Floor(s.x,s.y,s.z)<HomeZ-.1);
        g.fleet[Foot]=s;
        g.Summon(FindModel(id));
        g.fleet[Garage]=s;
        g.airborne=false;
        Control c;
        double left=0.,quiet=0.,turning=0.;
        for(int i=0;i<60*20;i++) {
            if((left-=1./60.)<0.) {
                left=1.+any()*4.;
                c={};
                const double way=any(),wheel=any();
                if(way<.72) c.go=way<.2?.5:1.; else if(way<.93) c.brake=1.;
                c.steer=wheel<.45?0.:wheel<.72?-any():any();
            }
            const Pose was=g.Player();
            g.Step(c,1./60.);
            const Pose& p=g.Player();
            // The court and the garage: not the pool behind the house, nor the world beyond.
            if(g.active!=Garage || std::abs(p.y-HomeY)>44. || p.x>HomeX-2. || p.x<HomeX-58. || p.z<HomeZ-.3) break;
            total+=1./60.;
            const bool wants=c.go>.3 || c.brake>.3;
            const double turn=Wrap(p.yaw-was.yaw)*60.;
            twitch+=std::abs(turn-turning)>1.6;
            turning=turn;
            deep=std::max(deep,within(g));
            if(wants && std::hypot(p.x-was.x,p.y-was.y)*60.<.5) {
                quiet+=1./60.; waited+=1./60.; longest=std::max(longest,quiet);
            } else { waits+=quiet>2.; quiet=0.; }
        }
    }
    need(total>300.,"he drives about in the court",total);
    need(waits<=3 && longest<5.,"and hardly ever waits for a wall",waits,longest);
    need(twitch/total<.12,"nor jerks about",twitch/total);
    need(deep<0.,"nor goes through one",deep);
    std::printf("PASS  crash: %.0f s around his house, %.1f%% of it against something, %.1f s at most\n",total,100.*waited/total,longest);
}

// Pieces that come down on his car slide off it: he never drives round with a sheet in front of his window.
static void shed() {
    for(const char* id:{"Sport","MonsterTruck","Schoolbus"}) for(double speed:{0.,9.,20.}) {
        Game g;
        alone(g,id,speed>0.?-2560.:-2440.,-150.,0.,speed);
        const Model& type=g.Ride(); const double halfL=type.length*.5,halfW=type.width*.5;
        const auto above=[&] {
            int n=0; const Pose& p=g.Player();
            for(const Bit& b:g.crash.bits) if(b.life>.4 && b.kind!=Scrap::Glass) {
                const double dx=b.x-p.x,dy=b.y-p.y,c=std::cos(p.yaw),k=std::sin(p.yaw);
                n+=std::abs(dx*c+dy*k)<halfL && std::abs(dy*c-dx*k)<halfW && b.z>p.z+.6;
            }
            return n;
        };
        Control c; c.go=speed>0.?.35:0.;
        int most=0,left=0;
        for(int i=0;i<5*60;i++) {
            if(i==10) for(int n=0;n<6;n++) {
                Bit& b=g.crash.bits[size_t(n)]; const Pose& p=g.Player();
                b=Bit(); b.kind=n%3==2?Scrap::Stone:n%3?Scrap::Bar:Scrap::Panel; b.size[0]=.6; b.size[1]=n%3==1?.13:.4; b.size[2]=.13; b.life=9.;
                b.x=p.x+(n-2.5)*halfL*.28*std::cos(p.yaw); b.y=p.y+(n%2?.25:-.25)*halfW; b.z=p.z+3.7+.1*n; b.vx=p.speed*std::cos(p.yaw); b.vy=p.speed*std::sin(p.yaw);
            }
            g.Step(c,1./60.);
            const int now=above(); most=std::max(most,now);
            if(i>10+150) left=std::max(left,now);
        }
        need(most>=3,"pieces come down on his car",most,speed);
        need(!left,"and two and a half seconds later none lies there",left,speed);
    }
}
static void contacts() {
    uphill();
    field();
    wedged();
    shed();
    doorposts();
    solid();
    pushing();
    court();
}

void check_crashes() {
    opening();
    momentum();
    traffic();
    walls();
    contacts();
    bang();
    landings();
    barrels();
    scenery();
    caps();
    duty();
    afloat();
    if(bad) { std::printf("CRASHES: %d faults\n",bad); std::exit(1); }
}
