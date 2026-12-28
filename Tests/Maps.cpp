// The way to every place on the map, by road, by water and through the air. And the way in between things:
// round a wall, in by the door, up the stairs, and what the guide says to somebody who follows it.
#undef NDEBUG
#include "IslandAtlas.h"
#include "IslandRail.h"
#include "IslandTraffic.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <cstring>
#include <ctime>
#include <string>
#include <utility>
using namespace island;

static double Now() { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
#ifdef _WIN32      // there is no such clock there: the time since the program began (std::clock counts wall time on Windows) is what comes closest
static double Cpu() { return double(std::clock())*1.e3/CLOCKS_PER_SEC; }
#else
static double Cpu() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t); return double(t.tv_sec)*1.e3+double(t.tv_nsec)*1.e-6; }
#endif
static double Far(const Waypoint& a,const Waypoint& b) { return std::hypot(a.x-b.x,a.y-b.y); }

// ---- Walks a route with code of its own, by the rules of Game::Move. How many metres of it are wrong?
static bool Solid(const Game& g,double x,double y,double z,double radius)
{
    bool hit=false;
    g.crash.Walls(g.walls).Near(x,y,radius,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        hit|=b.At(z) && !(b.deck && b.top<=z+.55) && b.Touches(x,y,radius);
    });
    return hit || RailSolid(x,y,z,radius);
}
static double Wrong(const Game& g,const Route& r,double radius)
{
    double bad=0.;
    if(r.line.size()<2) return 0.;
    double z=g.Floor(r.line[0].x,r.line[0].y,r.line[0].z+.2);
    for(size_t k=1;k<r.line.size();k++) {
        const Waypoint &a=r.line[k-1],&b=r.line[k];
        const double d=Far(a,b);
        if(d<.05) { z=b.z; continue; }                    // a lift
        const int n=int(std::ceil(d/.2));
        for(int i=1;i<=n;i++) {
            const double x=a.x+(b.x-a.x)*i/n,y=a.y+(b.y-a.y)*i/n,f=g.Floor(x,y,z);
            const Waypoint here{x,y,f};
            const bool ends=std::min(Far(here,r.line.front()),Far(here,r.line.back()))<1.5;
            bool step=f>z+.55 || f<z-1.3;
            if(step) {      // looked at again every two centimetres, as he walks: the slope of a stair he steps onto from aside does not count as part of the ledge
                double low=z; step=false;
                for(int j=1;j<=10 && !step;j++) { const double q=(i-1+j*.1)/n,h=g.Floor(a.x+(b.x-a.x)*q,a.y+(b.y-a.y)*q,low); step=h>low+.55 || h<low-1.3; low=h; }
            }
            const bool wet=r.kind==Kind::Car?f<.14:f<-.95 && !g.Pool(x,y,f+.02);
            if(step || wet || (!ends && Solid(g,x,y,f,radius))) { bad+=d/n; std::printf("    %s at (%.2f %.2f %.2f), floor before it %.2f\n",step?"a step":wet?"water":"against something",x,y,f,z);
                std::printf("      along the line:"); for(double q=-1.2;q<=1.21;q+=.1) std::printf(" %.2f",g.Floor(x+(b.x-a.x)/d*q,y+(b.y-a.y)/d*q,std::max(f,z)+.1)); std::printf("\n");
                for(const Stair& t:g.stairs) if(std::hypot((t.x0+t.x1)*.5-x,(t.y0+t.y1)*.5-y)<14.) std::printf("      stair from (%.2f %.2f %.2f) to (%.2f %.2f %.2f), half %.2f\n",t.x0,t.y0,t.z0,t.x1,t.y1,t.z1,t.half); }
            z=step?g.Floor(x,y,f+.6):f;
        }
        if(std::abs(z-b.z)>=1.3 && r.kind!=Kind::Car) { bad+=1.; std::printf("    the line lies at %.2f where he walks at %.2f (%.1f %.1f)\n",b.z,z,b.x,b.y); z=b.z; }      // the line lies on the floor he walks on
    }
    return bad;
}
static Route Way(const Atlas& atlas,Game& g,Waypoint from,Waypoint to,Kind how=Kind::Walk,double reach=2.)
{
    g.active=how==Kind::Car?Rally:Foot;
    g.fleet[g.active]={from.x,from.y,g.Floor(from.x,from.y,from.z+.3)};
    Route r=atlas.Find(g.Player(),to.x,to.y,to.z,how,&g,reach);
    assert(r.goalX==to.x && r.goalY==to.y && r.goalZ==to.z && !r.pending);
    for(size_t i=1;i<r.line.size();i++) assert(Far(r.line[i-1],r.line[i])<12.);
    if(r.Valid()) assert(Far(r.line.front(),from)<.5 && std::abs(Far(r.line.back(),to)-r.gap)<(r.possible || how==Kind::Car?.6:1.e9));
    const double wrong=Wrong(g,r,how==Kind::Car?g.Radius(Rally)*.95:.27);
    if(wrong>0.) { std::printf("  FAIL %.1f m of it goes through something: from (%.1f %.1f %.1f) to (%.1f %.1f %.1f), possible %d, gap %.1f, %d looks\n",wrong,from.x,from.y,from.z,to.x,to.y,to.z,r.possible,r.gap,r.looks); for(const Waypoint& w:r.line) std::printf(" (%.1f %.1f %.1f)",w.x,w.y,w.z); std::printf("\n"); }
    assert(wrong==0.);
    return r;
}

// ---- Somebody who steers for what the guide points at, with the controls of the game
struct Outcome { bool there=false; double seconds=0.,walked=0.,back=0.,slowest=0.; int plans=0,empty=0; };
template<class F> static Outcome Follow(Game& g,const Atlas& atlas,Guide& guide,Waypoint goal,double reach,double limit,F&& meanwhile)
{
    Outcome o;
    const double dt=1./30.;
    const int first=guide.Plans();
    Pose last=g.Player();
    double before=0.;
    int plans=-1; bool had=false;
    for(int i=0;i<int(limit/dt);i++) {
        meanwhile(i*dt,goal);
        guide.To(goal.x,goal.y,goal.z,reach);
        const double a=Now();
        guide.Step(atlas,g,dt);
        o.slowest=std::max(o.slowest,Now()-a);
        o.plans=guide.Plans()-first; o.seconds=i*dt;
        assert(std::isfinite(guide.left) && std::isfinite(guide.ahead.x) && std::isfinite(guide.turnIn));
        assert(!guide.route.Valid() || guide.Index()<guide.route.line.size());
        if(guide.there) { o.there=true; break; }
        const bool has=guide.route.Valid();
        o.empty+=had && !has;
        // On the same way he does not suddenly have further to go.
        if(has && had && guide.Plans()==plans) o.back=std::max(o.back,guide.left-before);
        before=guide.left; plans=guide.Plans(); had=has;
        const Pose p=g.Player();
        Control c;
        const double aim=std::atan2(guide.ahead.y-p.y,guide.ahead.x-p.x);
        if(g.active==Foot) { c.go=has?1.:0.; c.viewYaw=aim; }
        else {
            const double off=Wrap(aim-p.yaw);
            const bool back=std::abs(off)>1.9 && std::hypot(guide.ahead.x-p.x,guide.ahead.y-p.y)<12.;
            const double want=std::abs(off)>.9?5.:guide.turnIn>0. && guide.turnIn<30.?9.:std::min(22.,5.+guide.left*.5);
            if(back) c.brake=1.; else if(!has || std::abs(p.speed)>=want) c.brake=.3; else c.go=.8;
            c.steer=std::clamp(off*(back?-1.6:1.6),-1.,1.);
        }
        g.Step(c,dt);
        o.walked+=std::hypot(g.Player().x-last.x,g.Player().y-last.y);
        last=g.Player();
    }
    return o;
}
static Outcome Follow(Game& g,const Atlas& atlas,Guide& guide,Waypoint goal,double reach,double limit) { return Follow(g,atlas,guide,goal,reach,limit,[](double,Waypoint&) {}); }
static void Put(Game& g,Vehicle v,Waypoint at,double yaw=0.) { g.active=v; g.fleet[v]={at.x,at.y,g.Floor(at.x,at.y,at.z+.3)}; g.fleet[v].yaw=yaw; }

// The heavy rounds go from several starts to every place: of the hundred small ones of the archipelago (Tests/Plekken.cpp looks at each of them) one in five.
static const std::vector<Spot>& Main() { static const std::vector<Spot> main=[] { std::vector<Spot> m; for(const Spot& s:Atlas::Spots()) if(s.mark<64 || s.mark%5==0) m.push_back(s); return m; }(); return main; }
// ---- The whole map, with only the land, the roads and the water
static void Everywhere(const Atlas& atlas)
{
    const Pose home=Game::Home(Rally);
    int roads=0,by=0,apart=0; double slow=0.;
    for(const Spot& s:Atlas::Spots()) {
        const double a=Now();
        const Route r=atlas.Find(home,s.x,s.y,Surface(s.x,s.y),Kind::Car);
        const double ms=Now()-a;
        slow=std::max(slow,ms);
        if(!r.Valid()) std::printf("  no way at all to %s (%.0f %.0f)\n",s.name,s.x,s.y);
        assert(r.Valid());
        const double straight=std::hypot(s.x-home.x,s.y-home.y);
        double off=0.; int wet=0;
        for(size_t i=1;i+1<r.line.size();i++) { assert(Far(r.line[i],r.line[i-1])<12.); if(Surface(r.line[i].x,r.line[i].y)<.14) wet++; }
        Pose road; if(atlas.OnRoad(s.x,s.y,900.,road)) off=Distance(road,{s.x,s.y});
        std::printf("  %-16s straight %5.0f route %5.0f %s last %4.0f m off road, %d wet%s\n",s.name,straight,r.length,r.roads?"road":"----",off,wet,r.possible?"":"  (not by car)");
        assert(wet==0 && r.length>=straight-r.gap-1.);
        assert(std::abs(Far(r.line.back(),{s.x,s.y,0.})-r.gap)<.6);
        roads+=r.roads; by+=r.possible || std::string(s.name)=="Grot";      // nobody drives behind the waterfall: planks lead there
    }
    std::printf("  %d by road, %d all the way, slowest %.1f ms\n",roads,by,slow);
    // What no road leads to lies on an island without a bridge: there he comes by boat, up to a shore or a jetty near it.
    for(const Spot& s:Atlas::Spots()) {
        if(atlas.Find(home,s.x,s.y,Surface(s.x,s.y),Kind::Car).possible) continue;
        double near=1e9; const char* where="";
        for(const Spot& b:Atlas::Spots()) if(b.sort==Sort::Boat && std::hypot(b.x-s.x,b.y-s.y)<near && atlas.Find(Game::Home(Launch),b.x,b.y,0.,Kind::Boat).possible) { near=std::hypot(b.x-s.x,b.y-s.y); where=b.name; }
        const Route direct=atlas.Find(Game::Home(Launch),s.x,s.y,0.,Kind::Boat);
        if(direct.possible || (s.mark>=64 && direct.Valid())) near=std::min(near,direct.gap);       // (inland on a large island: from the shore he walks)
        std::printf("  no road to %-16s by boat up to %.0f m from it (%s)\n",s.name,near,where);
        if(std::strcmp(s.name,"Megasprong") && std::strcmp(s.name,"Bergtop") && std::strcmp(s.name,"Wildwater") && !(near<900.)) { apart++; std::printf("  too far from everything: %s\n",s.name); }      // (the summit, the ramp on it and the spring of the wild river, high in the mountains: there he comes through the air, with the trip, or with a click on the map)
    }
    assert(!apart);
    for(const Spot& s:Atlas::Spots()) if(s.sort==Sort::Boat || s.sort==Sort::Star || s.sort==Sort::Beach) {
        const double a=Now();
        const Route r=atlas.Find(Game::Home(Launch),s.x,s.y,0.,Kind::Boat);
        const double ms=Now()-a;
        int dry=0; for(const auto& p:r.line) if(Terrain(p.x,p.y)>-.6) { dry++; std::printf("  dry at (%.0f,%.0f) %.2f\n",p.x,p.y,Terrain(p.x,p.y)); }
        std::printf("  by boat to %-14s %5.0f m in %zu points, %d dry, %.1f ms%s\n",s.name,r.length,r.line.size(),dry,ms,r.possible?"":"  (not by boat)");
        assert(dry==0);
    }
}

// ---- His own house, as it is built
static void House(const Atlas& atlas)
{
    Game g;
    g.Furnish(HouseInside);
    const auto at=[](double x,double y,double z) { return Waypoint{HomeX+x,HomeY+y,HomeZ+z}; };
    const Waypoint front=at(-18.,0.,0.),hall=at(-4.,0.,0.),bed=at(3.3,13.,5.),roof=at(-3.2,-15.85,10.05),beach=at(60.,2.,0.),garden=at(-10.,60.,0.);
    const struct { const char* name; Waypoint from,to; double longest; } trips[]={
        {"in by the front door",front,hall,20.},{"from the hall to bed",at(-7.4,0.,0.),bed,40.},{"and down again",bed,at(-7.4,0.,0.),40.},
        {"from the beach to bed",beach,bed,130.},{"up to the helicopter",front,roof,70.},{"from the roof to the front",roof,front,70.},
        {"from the garden into the hall",garden,hall,120.},{"round the house",front,at(30.,10.,0.),140.}};
    for(const auto& t:trips) {
        const Route r=Way(atlas,g,t.from,t.to);
        std::printf("  %-30s %4.0f m in a straight line, %4.0f m to walk, %5d looks\n",t.name,Far(t.from,t.to),r.length,r.looks);
        assert(r.possible && r.gap<1. && r.length<t.longest && r.looks<30000);
        assert(std::abs(r.line.back().z-t.to.z)<.4);
        // And somebody who follows the guide gets there.
        Put(g,Foot,t.from);
        Guide guide;
        const Outcome o=Follow(g,atlas,guide,t.to,2.,120.);
        assert(o.there && o.plans<=2 && o.back<3. && std::abs(g.Player().z-t.to.z)<4.5);
    }
    // From the hall to the garden behind the side wall: out by a door.
    assert(Way(atlas,g,hall,at(0.,28.,0.)).length>35.);
    // A car stops before the door, and parks below when it is upstairs.
    for(const Waypoint& to:{hall,bed}) {
        const Route r=Way(atlas,g,at(-34.,-60.,0.),to,Kind::Car,6.);
        assert(r.Valid() && r.possible && r.gap>2. && r.gap<30. && std::abs(r.line.back().z-HomeZ)<.6);
        for(const Waypoint& p:r.line) assert(!(std::abs(p.x-HomeX)<12. && std::abs(p.y-HomeY)<6.));
    }
    // Right below the bed he is not there yet.
    Put(g,Foot,at(3.3,13.,0.));
    Guide guide;
    guide.To(bed.x,bed.y,bed.z,3.);
    for(int i=0;i<40;i++) guide.Step(atlas,g,1./30.);
    assert(!guide.there && guide.route.possible && guide.left>8.);
}

// ---- Things that stand in the way on an empty field
static void Blocks(const Atlas& atlas)
{
    const double x=4300.,y=-1740.,z=3.;          // flat and empty for sixty metres round, and for five hundred from north to south: beside the race track
    const Waypoint here{x-10.,y,z},there{x+10.,y,z};
    { Game g; const Route r=Way(atlas,g,here,there); assert(r.possible && r.gap==0. && std::abs(r.length-20.)<.2); }
    // A wall right across: round the end of it, on foot and by car.
    for(Kind how:{Kind::Walk,Kind::Car}) {
        Game g; g.walls.push_back({x,y+4.,.4,12.,z+5.});
        const Route r=Way(atlas,g,here,there,how);
        assert(r.possible && r.gap<.1 && r.length>25. && r.length<50.);
        assert(!Atlas::Open(g,here,there,how) && Atlas::Open(g,here,r.line[2],how));
    }
    // A gap a walker fits through, and a car does not.
    {
        Game g; g.walls.push_back({x,y-15.8,.4,15.,z+5.}); g.walls.push_back({x,y+15.8,.4,15.,z+5.});
        assert(std::abs(Way(atlas,g,here,there).length-20.)<.5);
        assert(Way(atlas,g,here,there,Kind::Car).length>60.);
    }
    // Shut in on all sides: not possible, and the way does not pretend that it is.
    {
        Game g;
        for(int k=0;k<4;k++) g.walls.push_back({there.x+(k==0?5.:k==1?-5.:0.),there.y+(k==2?5.:k==3?-5.:0.),k<2?.3:5.3,k<2?5.3:.3,z+5.});
        const Route r=Way(atlas,g,here,there);
        assert(!r.possible && r.gap>3. && r.gap<21.);
        // He walks up to it, and the guide does not keep looking.
        Put(g,Foot,here);
        Guide guide;
        const Outcome o=Follow(g,atlas,guide,there,2.,60.);
        assert(!o.there && !guide.there && o.plans<=14 && guide.left<9.);
    }
    // The goal lies in the wall: beside it will do.
    { Game g; g.walls.push_back({there.x,there.y,1.,1.,z+3.}); const Route r=Way(atlas,g,here,there); assert(r.possible && r.gap>1. && r.gap<2.6); }
    // Without stairs nobody gets onto a deck, and underneath he walks on.
    {
        Game g; g.walls.push_back({there.x,there.y,6.,6.,z+4.,z+3.6,true});
        const Route up=Way(atlas,g,here,{there.x,there.y,z+4.}), under=Way(atlas,g,here,there);
        assert(!up.possible && under.possible && std::abs(under.line.back().z-z)<.1);
        // A car waits below.
        const Route car=Way(atlas,g,here,{there.x,there.y,z+4.},Kind::Car,6.);
        assert(car.possible && car.gap<12.);
        // With stairs he does, and not up the side of them.
        g.stairs.push_back({there.x+14.,there.y,z,there.x+6.,there.y,z+4.,1.2});
        const Route stairs=Way(atlas,g,here,{there.x,there.y,z+4.});
        if(!stairs.possible || stairs.length<=30. || std::abs(stairs.line.back().z-z-4.)>=.1) { std::printf("  FAIL the stair to a deck: possible %d, %.1f m, gap %.1f, %d looks\n",stairs.possible,stairs.length,stairs.gap,stairs.looks); for(const Waypoint& w:stairs.line) std::printf(" (%.1f %.1f %.2f)",w.x-there.x,w.y-there.y,w.z-z); std::printf("\n"); }
        assert(stairs.possible && stairs.length>30. && std::abs(stairs.line.back().z-z-4.)<.1);
        for(size_t i=1;i<stairs.line.size();i++) assert(stairs.line[i].z<z+.8 || stairs.line[i].x>there.x-.1);
    }
    // A lift: two points above one another.
    {
        Game g; g.walls.push_back({there.x,there.y,6.,6.,z+12.,z+11.6,true});
        g.chutes.push_back({"lift",{{there.x+7.,there.y,z},{there.x+7.,there.y,z+12.}},{0.,12.},2.5,true});
        g.walls.push_back({there.x+7.,there.y,1.,1.,z+12.,z+11.6,true});
        const Route r=Way(atlas,g,here,{there.x,there.y,z+12.});
        int rides=0;
        for(size_t i=1;i<r.line.size();i++) rides+=Far(r.line[i],r.line[i-1])<.05 && r.line[i].z-r.line[i-1].z>11.;
        assert(r.possible && rides==1);
    }
    // A road that is shut: another way round, and never through the barrier.
    {
        Game g;
        Pose road;
        assert(atlas.OnRoad(at::VX(-553.),at::VY(0.),60.,road));
        const Waypoint from{road.x,road.y,3.},to{TownX+30.,TownY-30.,3.};
        const Route free=Way(atlas,g,from,to,Kind::Car,15.);
        assert(free.possible && free.roads && free.line.size()>40);
        const Waypoint mid=free.line[free.line.size()*4/5];      // in the streets of the old town: halfway lies the only crossing for miles (Omweg)
        g.walls.push_back({mid.x,mid.y,9.,9.,mid.z+6.});
        const Route round=Way(atlas,g,from,to,Kind::Car,15.);
        assert(round.possible && round.length>free.length-1. && round.length<free.length*3.);
    }
    // No road leads over the sea, and nobody swims that far.
    for(Kind how:{Kind::Walk,Kind::Car}) {
        Game g;
        const Route r=Way(atlas,g,{at::VX(-553.),at::VY(0.),3.},{TreasureX,TreasureY,Surface(TreasureX,TreasureY)},how);
        assert(!r.possible && r.gap>50.);
    }
}

// ---- What the guide says on the way
static void Along(const Atlas& atlas)
{
    const double x=4300.,y=-1740.,z=3.;          // flat and empty for sixty metres round, and for five hundred from north to south: beside the race track
    // A long fence: there along one side of it, and back along the other. The way back lies a metre away.
    {
        Game g; g.walls.push_back({x,y+200.,.15,230.,z+5.});
        Put(g,Foot,{x-1.2,y+60.,z});
        Guide guide;
        double least=1.e9;
        const Outcome o=Follow(g,atlas,guide,{x+1.2,y+60.,z},.8,200.,[&](double,Waypoint&) {
            if(guide.route.Valid() && g.Player().x<x) least=std::min(least,guide.left);
        });
        std::printf("  round the fence: %.0f m, %d plans, at most %.1f m back, %s\n",o.walked,o.plans,o.back,o.there?"there":"lost");
        assert(o.there && o.walked>150. && o.back<3.);
        assert(least>60.);                                 // not before he is round the end of it
    }
    // Something new stands in the way: round it, with a new way when he needs one.
    {
        Game g; Put(g,Foot,{x-30.,y,z});
        Guide guide;
        bool built=false;
        const Outcome o=Follow(g,atlas,guide,{x+30.,y,z},2.,60.,[&](double now,Waypoint&) { if(now>3. && !built) { built=true; g.walls.push_back({x,y+3.,.4,12.,z+5.}); } });
        assert(o.there && o.plans<=4);
    }
    // He takes a short cut and comes back to the way further on: that is where he is, without looking again.
    {
        Game g; Put(g,Foot,{x-40.,y,z});
        Guide guide;
        guide.To(x+40.,y,z,2.);
        for(int i=0;i<30;i++) guide.Step(atlas,g,1./30.);
        assert(guide.route.Valid() && std::abs(guide.left-80.)<1. && guide.Plans()==1);
        for(int i=0;i<60;i++) { g.fleet[Foot].x+=.8; g.fleet[Foot].y=y+8.*std::sin(i/59.*3.14159265); guide.To(x+40.,y,z,2.); guide.Step(atlas,g,1./30.); }
        assert(guide.Plans()==1 && std::abs(guide.left-32.)<3.);
        // Put down somewhere else he is shown the way from there.
        g.fleet[Foot].x=x+40.; g.fleet[Foot].y=y+90.;
        for(int i=0;i<30;i++) { guide.To(x+40.,y,z,2.); guide.Step(atlas,g,1./30.); }
        assert(guide.Plans()==2 && std::abs(guide.left-90.)<2.);
    }
    // A goal that walks away from him: the line stays, and it is not looked for every time.
    {
        Game g; Put(g,Foot,{x-40.,y,z});
        Guide guide;
        const Outcome o=Follow(g,atlas,guide,{x-10.,y,z},1.,20.,[&](double now,Waypoint& goal) { goal.x=x-10.+now*4.; });
        assert(o.empty==0 && o.plans<=34 && guide.route.Valid() && guide.left<30.);
    }
    // By car, over the road and off it again.
    {
        Game g; g.Furnish(HouseInside); Put(g,Rally,{at::VX(-557.),at::VY(-3.),3.});
        Guide guide;
        const Outcome o=Follow(g,atlas,guide,{HomeX-16.,HomeY+3.,HomeZ},8.,300.);         // two kilometres and a half from the airfield island
        std::printf("  home by car: %.0f m in %.0f s, %d times looked, slowest step %.1f ms\n",o.walked,o.seconds,o.plans,o.slowest);
        assert(o.there && o.plans<=3 && o.back<8.);
    }
    // And out of the harbour.
    {
        Game g; Put(g,Launch,{Game::Home(Launch).x,Game::Home(Launch).y,0.},Game::Home(Launch).yaw);
        g.fleet[Launch].z=0.;
        Guide guide;
        const Outcome o=Follow(g,atlas,guide,{LinerX-60.,LinerY,0.},20.,120.);
        assert(o.there && o.plans<=3 && o.back<30.);
    }
    // Far out at sea he is shown the shore within a quarter of a second, and the rest of the way after that.
    // Then the map puts him down at the station, still wet: the platform is round the corner.
    {
        Game g; g.Furnish(HouseInside); Put(g,Foot,{-558.,306.,-.4});
        for(int i=0;i<60;i++) g.Step({},1./60.);
        assert(g.Swimming());
        Guide guide;
        guide.To(wijk::Place("taxi").x,wijk::Place("taxi").y,wijk::Place("taxi").z,5.);
        int steps=0;
        while(!guide.route.Valid() && steps<60) { guide.Step(atlas,g,1./60.); steps++; }
        std::printf("  from the open sea: a way after %d steps, %.0f m\n",steps,guide.left);
        assert(steps<=15 && guide.route.possible && guide.left<2100.);
        g.fleet[Foot].x=3254.; g.fleet[Foot].y=-262.5; g.fleet[Foot].z=Surface(3254.,-262.5);
        for(int i=0;i<60;i++) { guide.To(3280.,-274.5,9.1,5.); guide.Step(atlas,g,1./60.); }
        assert(guide.route.possible && guide.left<40.);
    }
}

// ---- However far it is, no step takes long
static void Steps(const Atlas& atlas)
{
    Game g; g.Furnish(HouseInside);
    const Waypoint starts[]={{at::VX(-557.),at::VY(-3.),3.},{HomeX+3.3,HomeY+13.,HomeZ+5.},{VillageX,VillageY+10.,3.}};
    int most=0,long_=0; double slow=0.;
    for(Kind how:{Kind::Walk,Kind::Car}) for(const Waypoint& s:starts) for(const Spot& to:Main()) {
        if(how==Kind::Car && s.z>HomeZ+1.) continue;
        g.active=how==Kind::Car?Rally:Foot;
        g.fleet[g.active]={s.x,s.y,g.Floor(s.x,s.y,s.z+.3)};
        const Route whole=atlas.Find(g.Player(),to.x,to.y,Surface(to.x,to.y),how,&g,6.);
        const auto sketch=Atlas::Blank();
        Route r;
        int n=0;
        do {
            Atlas::Allow(*sketch,1800,n>0);
            const double a=Now();
            r=atlas.Find(g.Player(),to.x,to.y,Surface(to.x,to.y),how,&g,6.,sketch.get());
            slow=std::max(slow,Now()-a);
            most=std::max(most,r.looks);
            ++n; if(r.pending && r.possible) std::printf("  half a way passes for a whole one: %s\n",to.name);
            assert(!r.pending || !r.possible);
        } while(r.pending && n<600);
        if(n>=45) std::printf("  %s to %s from (%.0f %.0f %.0f): %d steps, %d looks when done in one go, possible %d\n",how==Kind::Car?"by car":"on foot",to.name,s.x,s.y,s.z,n,whole.looks,int(whole.possible));
        assert(n<90);                                    // a step a picture: a second and a half at most, and the game goes on meanwhile
        long_=std::max(long_,n);
        // In pieces it finds the same way.
        assert(r.possible==whole.possible && r.line.size()==whole.line.size() && std::abs(r.length-whole.length)<1.e-6);
    }
    std::printf("  a way takes up to %d steps of at most %d looks, slowest %.1f ms\n",long_,most,slow);
    assert(most<16000);
}

// On a boat the arrows bring him ashore where the rest is short: never no way at all, and never round the world
// for a place that lies on land.
static void Ashore(const Atlas& atlas)
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.Settle();
    const Waypoint starts[]={{-398.,240.,0.},{-560.,600.,0.},{LinerX-60.,LinerY,0.},{1200.,300.,0.},{TreasureX-200.,TreasureY+60.,0.}};
    int ends=0,stranded=0,other=0,long_=0; double slow=0.,longest=0.,step=0.;
    std::vector<double> took;
    for(const Waypoint& s:starts) for(const Spot& to:Main()) {
        g.active=Launch; g.fleet[Launch]={s.x,s.y,0.};
        const double a=Now(),straight=std::hypot(to.x-s.x,to.y-s.y);
        const Route r=atlas.Find(g.Player(),to.x,to.y,Surface(to.x,to.y),Kind::Boat,&g,14.);
        slow=std::max(slow,Now()-a);
        assert(r.Valid());
        if(!r.possible) { ends++; longest=std::max(longest,r.length+2.5*r.gap-2.5*straight); }
        // In the game it comes in pieces, and it finds the same way: no piece so long that he feels it.
        {
            const auto sketch=Atlas::Blank(); Route p; int n=0;
            do { Atlas::Allow(*sketch,1800,n>0); const double b=Cpu(); p=atlas.Find(g.Player(),to.x,to.y,Surface(to.x,to.y),Kind::Boat,&g,14.,sketch.get()); const double t=Cpu()-b; took.push_back(t); step=std::max(step,t); } while(p.pending && ++n<900);
            long_=std::max(long_,n+1);
            if(p.pending || p.possible!=r.possible || std::abs(p.length-r.length)>1.e-6) { other++; std::printf("  from %.0f %.0f by boat to %s in pieces: %s %.0f m, at once %.0f m\n",s.x,s.y,to.name,p.pending?"never ready,":"",p.length,r.length); }
        }
        // Where it puts him ashore he can walk on, also when he jumps out some way from the beach.
        if(!r.possible && Surface(to.x,to.y)<200.) {
            Pose out; out.x=r.line.back().x; out.y=r.line.back().y; out.z=-1.;
            g.active=Foot; g.fleet[Foot]=out;
            if(!atlas.Find(out,to.x,to.y,Surface(to.x,to.y),Kind::Walk,&g,14.).possible) { stranded++; std::printf("  from %.0f %.0f by boat to %s he is stranded at %.0f %.0f\n",s.x,s.y,to.name,out.x,out.y); }
        }
        // Every bit of it is water he can sail on.
        for(size_t k=1;k+1<r.line.size();k++) assert(Surface(r.line[k].x,r.line[k].y)<0. || Terrain(r.line[k].x,r.line[k].y)<-1.);
    }
    std::printf("  by boat: %d of %zu end on a shore, at worst %.0f m more than going ashore at once, slowest %.1f ms\n",ends,std::size(starts)*Main().size(),longest,slow);
    std::printf("  %d of them put him on a shore he cannot walk on from\n",stranded);
    std::sort(took.begin(),took.end());
    std::printf("  in up to %d pieces: processor time half under %.2f ms, 99 of 100 under %.2f, the longest %.1f\n",long_,took[took.size()/2],took[took.size()*99/100],step);
    assert(other==0); assert(stranded==0);
}

// Where two decks meet there is a floor, also exactly on the seam, and every duck on the ship can be walked to.
static void Aboard(const Atlas& atlas)
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.Settle();
    for(double x=-281.5;x<-280.;x+=.25) assert(std::abs(g.Floor(x,LinerY+138.,43.)-43.)<.01);
    const Waypoint ducks[]={{LinerX+12.4,LinerY+12.8,9.},{LinerX+12.2,LinerY+25.4,43.},{LinerX,LinerY-98.4,43.},{LinerX,LinerY+170.,21.},{LinerX+4.6,LinerY-130.9,37.5},{LinerX,LinerY+124.6,21.5}};
    const Waypoint starts[]={{at::VX(-557.),at::VY(-3.),3.},{LinerX+38.5,LinerY-8.,3.03},{LinerX,LinerY+33.,9.}};
    for(const Waypoint& s:starts) for(const Waypoint& d:ducks) {
        g.active=Foot; g.fleet[Foot]={s.x,s.y,g.Floor(s.x,s.y,s.z+.3)};
        const Route r=atlas.Find(g.Player(),d.x,d.y,d.z,Kind::Walk,&g,2.6);
        if(!r.possible) std::printf("  from %.0f %.0f to the duck at %.0f %.0f: %.0f m short\n",s.x,s.y,d.x,d.y,r.gap);
        assert(r.possible);
    }
    std::puts("  every duck on the ship can be walked to");
}

// Nobody is sent to a corner of the road and then straight back past himself: not on the village square
// (18 m to the west and back for the platform in the east), and not from any place to any other.
static void Onward(const Atlas& atlas)
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.Settle();
    // The machinist's station of the village: the goal has the height of the ground inside the platform. He has to get onto
    // it from the side of the village, and not round over the crossing to the rails behind it.
    const auto at=std::find_if(Stations().begin(),Stations().end(),[](const Station& s) { return !std::strcmp(s.id,"dorp"); });
    assert(at!=Stations().end());
    const RailPoint mid=RailAt(at->at); const double ex=std::cos(mid.yaw),ey=std::sin(mid.yaw),ox=-ey*at->side,oy=ex*at->side,edge=Rail::Edge+1.6,top=mid.z+Rail::Floor;
    const double gx=mid.x+ox*edge,gy=mid.y+oy*edge;
    int onto=0;
    for(const double along:{-24.,0.,24.}) for(const double out:{22.,34.}) {
        const double x=mid.x+ex*along+ox*out,y=mid.y+ey*along+oy*out;
        g.active=Foot; g.fleet[Foot]={x,y,Surface(x,y)};
        const Route r=atlas.Find(g.Player(),gx,gy,Surface(gx,gy),Kind::Walk,&g,14.);
        std::printf("  from %.0f along and %.0f out onto the platform of the village: possible %d, %.0f m, ends at %.2f (platform %.2f)\n",along,out,r.possible,r.length,r.Valid()?r.line.back().z:-99.,top);
        onto+=r.possible && r.length<std::hypot(along,out)+45. && r.line.back().z>top-.35;
    }
    assert(onto==6);
    int routes=0; double worst=0.;
    for(size_t a=0;a<Main().size();a+=3) for(const Spot& to:Main()) {
        const Spot& s=Main()[a];
        if(Surface(s.x,s.y)<.5) continue;
        g.fleet[Foot]={s.x+25.,s.y,0.}; g.fleet[Foot].z=g.Floor(s.x+25.,s.y,Surface(s.x+25.,s.y)+.3);
        const Route r=atlas.Find(g.Player(),to.x,to.y,Surface(to.x,to.y),Kind::Walk,&g,14.);
        if(!r.Valid()) continue;
        routes++;
        std::vector<double> far(1,0.);
        for(size_t i=1;i<r.line.size();i++) far.push_back(far.back()+std::hypot(r.line[i].x-r.line[i-1].x,r.line[i].y-r.line[i-1].y));
        for(size_t i=0;i<far.size();i++) for(size_t j=i+1;j<far.size() && far[j]-far[i]<200.;j++)
            if(std::hypot(r.line[j].x-r.line[i].x,r.line[j].y-r.line[i].y)<3. && std::abs(r.line[j].z-r.line[i].z)<1.) worst=std::max(worst,far[j]-far[i]);
    }
    std::printf("  %d walks, the longest trip for nothing %.0f m\n",routes,worst);
    assert(worst<16.);
}

// The stations up in the air: from the street up their stairs onto the platform, and down again to the street. He walks it, too.
static void Lofts(const Atlas& atlas)
{
    Game g; RailDecks(g); g.Settle();
    int found=0,walks=0; double longest=0.,slow=0.;
    for(int k=0;k<StationCount;k++) if(const RailDeck* d=RailDeckAt(k)) {
        found++;
        const char* id=Stations()[size_t(k)].id; const double rails=RailAt(Stations()[size_t(k)].at).z,top=rails+Rail::Floor;
        const Waypoint onto=d->At(-30.,Rail::Edge+3.2,top),middle=d->At(3.,Rail::Edge+4.,top);
        assert(std::abs(g.Floor(onto.x,onto.y,top+.3)-top)<.1);
        assert(Atlas::Footing(onto.x,onto.y)>top-.6);
        const Waypoint foot=d->At(d->foot.x+d->du*3.,d->foot.y+d->dv*3.);
        std::vector<Waypoint> below;
        for(const auto& [u,v]:{std::pair{-30.,34.},{30.,34.},{0.,46.},{-60.,30.},{60.,30.}}) { Waypoint p=d->At(u,v); p.z=Surface(p.x,p.y); if(p.z>.6 && p.z<d->top-3. && !Solid(g,p.x,p.y,p.z,.5)) below.push_back(p); }
        if(below.empty()) below.push_back({foot.x,foot.y,Surface(foot.x,foot.y)});
        for(const Waypoint& p:below) for(const Waypoint& q:{onto,middle}) for(const bool up:{true,false}) {
            const Waypoint a=up?p:q,b=up?q:p;
            const Route r=Way(atlas,g,a,b); longest=std::max(longest,r.length);
            if(!r.possible || std::abs(r.line.back().z-b.z)>1.2) { std::printf("  FAIL %s %s: from %.1f,%.1f,%.1f to %.1f,%.1f,%.1f possible %d ends %.1f,%.1f,%.1f\n",id,up?"up":"down",a.x,a.y,a.z,b.x,b.y,b.z,r.possible,r.line.empty()?0.:r.line.back().x,r.line.empty()?0.:r.line.back().y,r.line.empty()?0.:r.line.back().z); assert(false); }
            Guide guide; Game w; RailDecks(w); w.Settle(); w.active=Foot; w.fleet[Foot]={a.x,a.y,w.Floor(a.x,a.y,a.z+.3)};
            const Outcome o=Follow(w,atlas,guide,b,3.,40.+r.length,[](double,Waypoint&) {});
            slow=std::max(slow,o.slowest); walks++;
            if(!o.there || std::abs(w.Player().z-b.z)>1.3) { std::printf("  FAIL %s %s: walked %.0f m in %.0f s, stands at %.1f,%.1f,%.1f for %.1f,%.1f,%.1f\n",id,up?"up":"down",o.walked,o.seconds,w.Player().x,w.Player().y,w.Player().z,b.x,b.y,b.z); assert(false); }
        }
        std::printf("  %s: from %zu places below, up and down\n",id,below.size());
    }
    std::printf("  %d stations up in the air, %d walks, the longest %.0f m, at most %.1f ms in a step\n",found,walks,longest,slow);
    assert(found>=1);
}

// The world goes on while he looks at the big map: the sky and the trains, but not he himself when he drives.
void Meanwhile()
{
    Game g;
    assert(g.Rests());                                    // he stands somewhere, and nothing asks for him
    g.fleet[g.active].speed=22.; assert(!g.Rests());
    const Pose me=g.Player(); const double hour=g.weather.hour, from=g.rail.trains[0].s, began=g.time; const Climate sky=g.weather.now;
    double last=from, run=0., most=0.;
    for(int i=0;i<60*90;i++) {
        g.Elsewhere(1./60.,i==600,i==1200);
        const double step=RailAhead(last,g.rail.trains[0].s); last=g.rail.trains[0].s; run+=step; most=std::max(most,step);
        if(i==600) assert(g.weather.now!=sky);
    }
    std::printf("  over the map: train 0 went %.0f m in 90 s (most %.2f m a picture), the clock from %.1f to %.1f\n",run,most,hour,g.weather.hour);
    assert(run>300. && most<2. && g.weather.hour!=hour && std::abs(g.time-began-90.)<.01);
    assert(g.Player().x==me.x && g.Player().y==me.y && g.Player().z==me.z && g.Player().speed==me.speed);
    g.fleet[g.active].speed=0.; assert(g.Rests());
    for(int i=0;i<600;i++) g.Step(Control(),1./60.);
    assert(std::hypot(g.Player().x-me.x,g.Player().y-me.y)<3.);
}

// From the map into what moves there: every train, beside every ship and beside every plane, at different hours. A while later he is still well.
void Catching()
{
    int trains=0,ships=0,refused=0,planes=0,late=0; double widest=0.;
    for(int k=0;k<int(Game().rail.trains.size());k++) {
        Game g; g.SetActiveForTest(k%2?Aircraft:Rally);
        for(int i=0;i<60*(5+k*7);i++) g.Elsewhere(1./60.,false,false);
        assert(g.Catch(k) && g.rail.aboard==k && g.active==Foot);
        double rode=0.; for(int i=0;i<60*20;i++) { const Pose was=g.Player(); g.Step(Control(),1./60.); const double step=std::hypot(g.Player().x-was.x,g.Player().y-was.y); assert(step<1.5); rode+=step; }
        assert(g.rail.aboard==k); trains++;
        Control out; out.use=true; g.Step(out,1./60.);                       // and he can always get out again
        for(int i=0;i<60*400 && g.rail.aboard>=0;i++) { Control c; c.brake=g.rail.cab?1.:0.; g.Step(c,1./60.); if(g.rail.cab && i%60==0) { Control again; again.use=true; g.Step(again,1./60.); } }
        if(g.rail.aboard>=0) { late++; std::printf("  CATCH FAIL train %d (%s): he pressed to get off and still sits in it after 400 s\n",k,g.rail.cab?"in the cab":"in a carriage"); }
        (void)rode;
    }
    for(int j=0;j<SeaCount;j++) {
        Game g; g.SetActiveForTest(j%3?Rally:Foot); const double t=37.*j; const SailingRoute s=SeaTraffic(j,t); if(s.model==Vessel::Runabout) continue;
        if(!g.Escort(s.pose,false)) { refused++; assert(g.active==(j%3?Rally:Foot)); continue; }
        const double off=std::hypot(g.Player().x-s.pose.x,g.Player().y-s.pose.y); widest=std::max(widest,off);
        assert(g.Sailing() && Terrain(g.Player().x,g.Player().y)<-1. && off>12.); ships++;
        for(int i=0;i<60*4;i++) g.Step(Control(),1./60.);
        assert(g.Sailing() && Terrain(g.Player().x,g.Player().y)<0.);
    }
    for(int j=0;j<AirCount;j++) {
        Game g; g.SetActiveForTest(j%3?Rally:Launch); const Flyby f=AirTraffic(j,53.*j);
        assert(g.Escort(f.pose,true) && g.airborne && g.Is(Kind::Plane)); planes++;
        for(int i=0;i<60*4;i++) { Control c; c.go=1.; g.Step(c,1./60.); }
        if(!(g.airborne && g.Player().z>Terrain(g.Player().x,g.Player().y)+8.)) std::printf("  CATCH FAIL plane %d\n",j);
        assert(g.airborne && g.Player().z>Terrain(g.Player().x,g.Player().y)+8.);
    }
    std::printf("  from the map: into %d trains, beside %d ships (%d refused, at most %.0f m off) and %d planes\n",trains,ships,refused,widest,planes);
    assert(trains>=4 && ships>10 && refused<ships/4 && planes==AirCount);
    assert(!late);                                       // last, so that it hides nothing of the rest
}

// tMaps: everything. tMaps <part> ...: these parts only, so that what fails in one does not hide the others.
int main(int count,char** names)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const double t0=Now();
    Atlas atlas;
    std::printf("  atlas in %.0f ms, %zu roads\n",Now()-t0,atlas.Roads().size());
    const std::pair<const char*,std::function<void()>> parts[]={{"Everywhere",[&] { Everywhere(atlas); }},{"House",[&] { House(atlas); }},{"Blocks",[&] { Blocks(atlas); }},{"Along",[&] { Along(atlas); }},
        {"Steps",[&] { Steps(atlas); }},{"Ashore",[&] { Ashore(atlas); }},{"Aboard",[&] { Aboard(atlas); }},{"Onward",[&] { Onward(atlas); }},{"Lofts",[&] { Lofts(atlas); }},{"Meanwhile",Meanwhile},{"Catching",Catching}};
    for(const auto& part:parts) {
        bool wanted=count<2; for(int i=1;i<count;i++) wanted|=std::strcmp(names[i],part.first)==0;
        if(!wanted) continue;
        part.second(); if(count>1) std::printf("  %s ok\n",part.first);
    }
    std::puts("ATLAS PASS");
}
