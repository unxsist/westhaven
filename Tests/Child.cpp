// A robot young child plays Westhaven. It holds the stick against things, turns at random, jumps, gets in and out
// everywhere, calls rides, jumps on the map, drives into water, pools, houses, garages, the ship, stations, tunnels, the
// launch centre, stairs, quays and mountains, and rides the lifts, slides, trains and the rocket. Every episode follows
// from its number alone, so whatever goes wrong can be played again.
//   (nothing)            a short fixed run, for Tests/run.sh: fails above the limits at the bottom
//   CHILD_HOURS=40       plays that many hours of the game (CHILD_JOBS threads, CHILD_FROM first episode) and prints every sort of trouble
//   CHILD_SEED=123       one episode again; CHILD_TRACE=1 prints what he presses and where he is, CHILD_AT=12.5 every step round that moment
//   CHILD_BUILD=0        without the toy box, to see what that changes
//   CHILD_AREA=huis      only there; CHILD_SORT=vast only that sort; CHILD_WORLD=file another Tests/World.txt
// Tests/World.txt is the plan of everything solid that the real game writes next to its test pictures (SolidPlan in IslandWorld.cpp).
#undef NDEBUG
#include "IslandCityPlan.h"
#include "IslandInside.h"
#include "IslandGrounding.h"
#include "IslandOutline.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include "IslandTraffic.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandHangar.inl"
#include "IslandSpook.inl"
#include "IslandBroer.inl"
#include "IslandBoor.inl"
#include "PetWatch.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace island;

namespace
{
constexpr double Pi=3.14159265358979,Turn=2.*Pi,Degree=Pi/180.;

struct Dice
{
    uint64_t s;
    explicit Dice(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); }
    uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; }
    double R() { return double(Next()>>11)/9007199254740992.; }
    double R(double a,double b) { return a+(b-a)*R(); }
    int N(int n) { return n>0?int(R()*n):0; }
    bool Chance(double p) { return R()<p; }
};

// ---- The world he plays in

int cityWalls=0;
void Load(Game& g,const char* file)
{
    std::ifstream in(file);
    if(!in) { std::printf("no %s: only his house, the ship and the launch centre stand there\n",file); return; }
    const int first=int(g.walls.size()),firstToy=int(g.props.size()); cityWalls=0; // loaded twice (Pet.cpp) it would count double
    std::string line;
    while(std::getline(in,line)) {
        std::istringstream s(line);
        char sort=0; s>>sort;
        if(sort=='W') { Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) { b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; } if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g.walls.push_back(b); ++cityWalls; }
        else if(sort=='S') { Stair t{}; s>>t.x0>>t.y0>>t.z0>>t.x1>>t.y1>>t.z1>>t.half; g.stairs.push_back(t); }
        else if(sort=='C') {
            static std::deque<std::string> names;
            std::string id; double speed=0.; int lift=0,n=0; s>>id>>speed>>lift>>n; names.push_back(id);
            Chute c{names.back().c_str(),{},{},speed,lift!=0,true};
            for(int i=0;i<n;i++) {
                Waypoint w{}; s>>w.x>>w.y>>w.z;
                c.far.push_back(i?c.far.back()+std::sqrt((w.x-c.line[i-1].x)*(w.x-c.line[i-1].x)+(w.y-c.line[i-1].y)*(w.y-c.line[i-1].y)+(w.z-c.line[i-1].z)*(w.z-c.line[i-1].z)):0.);
                c.line.push_back(w);
            }
            g.chutes.push_back(c);
        }
        else if(sort=='F') { int kind=0,wall=-1; double x,y,z,high,wide,hx,hy; s>>kind>>x>>y>>z>>high>>wide>>hx>>hy>>wall; const int id=g.crash.AddFrail(Brittle(kind),x,y,z,high,wide,hx,hy,wall<0?-1:first+wall); if(double core,cx,cy; s>>core>>cx>>cy) g.crash.Core(id,core,cx,cy); }
        else if(sort=='P') { int kind=0,group=-1; double x,y,z,yaw,size; s>>kind>>x>>y>>z>>yaw>>size>>group; Prop& p=g.props[size_t(g.AddProp(Toy(kind),x,y,yaw,size,group,z))]; if(body::Quat q; s>>q.x>>q.y>>q.z>>q.w) p.q=p.hq=q;
            // The footballs of the children who play with him: with the child, as in the game (his dog leaves those alone).
            if(Toy(kind)==Toy::Ball && std::abs(size-Mates::Size)<.005) { Mates::Mate m; m.homeX=m.x=x-.62*std::cos(yaw); m.homeY=m.y=y-.62*std::sin(yaw); m.homeZ=m.z=z; m.homeYaw=m.yaw=yaw; m.ball=int(g.props.size())-1; g.mates.all.push_back(m); }
        }
        else if(sort=='H') { Game::Hook h{}; s>>h.prop>>h.x>>h.y>>h.z>>h.length; h.prop+=firstToy; g.props[size_t(h.prop)].held=true; g.hooks.push_back(h); }
        else if(sort=='K') { int kind=0; double x,y,z,yaw; s>>kind>>x>>y>>z>>yaw; g.AddPickup(Item(kind),x,y,z,yaw); }
    }
}
std::unique_ptr<Game> Build()
{
    auto g=std::make_unique<Game>();
    g->Furnish(HouseInside); g->Furnish(ShipInside); g->Furnish(SpaceInside); g->Furnish(CastleInside); g->Furnish(VuurInside); g->Furnish(PiraatInside); g->Furnish(LoodsInside); g->Furnish(BoorInside); g->Furnish(HangarInside); g->Furnish(SpookInside); g->Furnish(BroerInside);
    const char* file=std::getenv("CHILD_WORLD");
    Load(*g,file?file:"Tests/World.txt");
    g->Settle();
    return g;
}

// ---- Where he plays

enum Area { Anywhere, Roads_, House, Ship, Space, Stations_, Track, Tunnels, City, Shore, Lakes_, Hills, Pools, Parked_, Air, Landmarks, Yards_, Kermis, Streets_, Isles_, Quays_, Areas };
const char* AreaName[Areas]={"overal","weg","huis","schip","lanceercentrum","station","spoor","tunnel","stad","kust","meer","bergen","zwembad","geparkeerd","lucht","bezienswaardig","werf","kermis","wijk","eiland","kade"};
// Out of a hundred episodes. The whole map evenly, and the places where he is most of the time extra.
const int AreaShare[Areas]={16,6,11,6,6,4,4,3,5,4,2,3,3,4,2,2,2,0,8,6,3};       // four of the first twenty go to the fair
Area AreaOf(uint64_t seed)
{
    int k=int(seed*37%100);
    if(k<4) return Kermis;
    for(int a=0;a<Areas;a++) { if(k<AreaShare[a]) return Area(a); k-=AreaShare[a]; }
    return Anywhere;
}

struct Finding { std::string sort; uint64_t seed; Area area; double t,x,y,z; std::string ride,what; double weight=1.; };

struct Result
{
    double seconds=0.;
    std::vector<Finding> found;
    std::map<std::string,double> measure;      // seconds and counters that are not trouble by themselves
    void Add(const Result& r)
    {
        seconds+=r.seconds;
        found.insert(found.end(),r.found.begin(),r.found.end());
        for(const auto& m:r.measure) measure[m.first]+=m.second;
    }
};

bool trace=false;
bool withPet=false;  // CHILD_PET=1: his dog comes along
double fine=-1.;       // CHILD_AT=12.5: every step round that moment
bool builds=true;      // he plays with the toy box too

class Episode
{
public:
    Episode(const Game& master,uint64_t number,Area only):g(master),dice(number),hand(number+900001),seed(number),area(only==Areas?AreaOf(number):only) {}
    Result Play();
private:
    Game g;
    Dice dice,hand;        // the second one builds, so that the rest of what he does stays what it was
    uint64_t seed;
    Area area;
    Result out;
    double t=0.,dt=1./60.;
    // What he wants just now.
    Control c;
    double hold=0.,still=0.,wild=0.,pushed=0.,nextUse=0.,nextJump=0.,mapAt=0.,callAt=0.,goalTime=0.;
    Pose goal; bool going=false;
    int tries=0;
    double boxAt=0.,putAt=0.,aimU=6.,aimV=0.; bool rows=false;
    // What the watcher remembers.
    struct Sample { double t,x,y,z; int dir; bool push,back,left,right,hop; };
    std::deque<Sample> window;
    std::map<std::string,std::pair<double,Pose>> said;
    double buried=0.,sunk=0.,crooked=0.,stuckTime=0.,gasTime=0.; Pose gasFrom; Vehicle gasRide=Foot; double poking=0.,poked=0.,gave=0.;
    struct Flip { double last=0.; std::deque<double> at; };
    Flip yawFlip,speedFlip,pitchFlip,zFlip,bankFlip;
    std::deque<Sample> roam;
    PetWatch dog;
    Vehicle was=Foot; Pose before,netFrom; int nets=0; bool lifting=false;

    void Start();
    void Think();
    void Toybox();
    void ThinkFoot(); void ThinkWheels(); void ThinkWings(); void ThinkBoat();
    int door=0;
    void Watch(const Control& given,const Pose& old,Vehicle rode,double splashing,bool carried,int railBits);
    void Report(const char* sort,const std::string& what,double again=12.,double weight=1.);
    Pose parked; double parkedAt=-1.;
    bool Excused() const { return g.fair.Busy() || g.toybox.round.piece>=0 || g.space.Busy() || g.rail.aboard>=0 || g.riding>=0 || g.Splashing() || g.hoist>0. || (g.active!=Foot && g.crash.lost==g.active); }
    int RandomRide();
    void Call(int model);
    Pose Spot(); Pose OnLand();
    bool Shake(Flip& f,double v,double least);
    bool Evenly(const Pose& a,const Pose& b) const;
};

int Episode::RandomRide()
{
    const double k=dice.R();
    const Kind want=k<.74?Kind::Car:k<.84?Kind::Heli:k<.93?Kind::Plane:Kind::Boat;
    // CHILD_RIDE=<name>: always that one. CHILD_FIRST=<number>: only the rides from there on (KindWagens: those of round six).
    static const char* one=std::getenv("CHILD_RIDE"); static const int first=std::getenv("CHILD_FIRST")?std::max(1,std::atoi(std::getenv("CHILD_FIRST"))):1;
    if(one) return FindModel(one);
    for(int i=0;i<200;i++) { const int m=first+dice.N(ModelCount()-first); if(ModelAt(m).kind==want) return m; }
    return FindModel("Sport");
}

void Episode::Report(const char* sort,const std::string& what,double again,double weight)
{
    const Pose& p=g.Player();
    auto it=said.find(sort);
    if(it!=said.end() && t-it->second.first<again) { it->second.first=t; return; }
    said[sort]={t,p};
    out.found.push_back({sort,seed,area,t,p.x,p.y,p.z,g.active==Foot?"te voet":g.Ride().id,what,weight});
    if(trace) std::printf("%7.2f  *** %s: %s\n",t,sort,what.c_str());
}

// Somewhere on one of the islands, evenly over all the land there is.
Pose Episode::OnLand()
{
    Pose p;
    for(int i=0;i<400;i++) { p.x=dice.R(-world::HalfX,world::HalfX); p.y=dice.R(-world::HalfY,world::HalfY); if(Terrain(p.x,p.y)>.5) break; }
    p.z=std::max(0.,Surface(p.x,p.y)); return p;
}
// Somewhere in his area, as a first wish. Place() and the map put him on firm ground.
Pose Episode::Spot()
{
    Pose p;
    const auto in=[&](const Inside& i,double hx,double hy) {
        if(dice.Chance(.6) && i.nookCount) { const Nook& n=i.nooks[dice.N(i.nookCount)]; p.x=i.x+n.x; p.y=i.y+n.y; p.z=i.z+n.z; p.yaw=n.yaw; }
        else if(dice.Chance(.4) && i.stairCount) { const Stair& s=i.stairs[dice.N(i.stairCount)]; p.x=i.x+s.x0; p.y=i.y+s.y0; p.z=i.z+s.z0+.1; }
        else { p.x=i.x+dice.R(-hx,hx); p.y=i.y+dice.R(-hy,hy); p.z=i.z+dice.R(0.,12.); }
    };
    const auto rail=[&](double s,double out_) { const RailPoint r=RailAt(s); p.x=r.x-std::sin(r.yaw)*out_; p.y=r.y+std::cos(r.yaw)*out_; p.z=r.z+.4; p.yaw=r.yaw+(dice.Chance(.5)?Pi:0.); };
    p.yaw=dice.R(-Pi,Pi);
    switch(area) {
    case House: if(dice.Chance(.3)) { p.x=HomeX+dice.R(-70.,70.); p.y=HomeY+dice.R(-60.,60.); p.z=HomeZ+.5; } else in(HouseInside,60.,50.); return p;
    case Ship: if(dice.Chance(.2)) { p.x=LinerX+dice.R(30.,80.); p.y=LinerY+dice.R(-190.,190.); p.z=Ground+.2; } else in(ShipInside,20.,170.); return p;
    case Space: if(dice.Chance(.4)) { p.x=LaunchX+dice.R(-LaunchHalfX,LaunchHalfX); p.y=LaunchY+dice.R(-LaunchHalfY,LaunchHalfY); p.z=Ground+.2; } else in(SpaceInside,60.,200.); return p;
    case Stations_: { const Station& s=Stations()[dice.N(StationCount)]; rail(s.at+dice.R(-70.,70.),s.side*dice.R(-6.,16.)); p.z+=1.; return p; }
    case Track: rail(dice.R(0.,RailLength()),dice.R(-9.,9.)); return p;
    case Tunnels: {
        const auto& spans=RailSpans(); const RailSpan* r=&spans[dice.N(int(spans.size()))];
        for(int i=0;i<20 && r->on!=Footing::Tunnel;i++) r=&spans[dice.N(int(spans.size()))];
        rail((dice.Chance(.5)?r->from+dice.R(-30.,40.):r->to-dice.R(-30.,40.)),dice.R(-12.,12.));
        if(dice.Chance(.3)) p.z=Surface(p.x,p.y);
        return p;
    }
    case City: if(cityWalls>0) {
        // Beside something that stands there.
        for(int i=0;i<40;i++) {
            const Block& b=g.walls[g.walls.size()-1-size_t(dice.N(cityWalls))];
            if(std::abs(b.x)>world::HalfX || std::abs(b.y)>world::HalfY) continue;
            const double a=dice.R(-Pi,Pi); p.x=b.x+std::cos(a)*(b.halfX+dice.R(1.,6.)); p.y=b.y+std::sin(a)*(b.halfY+dice.R(1.,6.)); break;
        }
        p.z=Surface(p.x,p.y); return p; }
        break;
    case Shore: case Lakes_: {
        const double a=dice.R(-Pi,Pi);
        double r=area==Shore?1800.:60.,x0=0.,y0=0.;
        if(area==Lakes_) { const Lake& l=Lakes[dice.N(2)]; x0=l.x; y0=l.y; }
        else if(const Pose q=OnLand();true) { x0=q.x; y0=q.y; }       // from anywhere on one of the islands: straight out, back from far away until there is land
        for(int i=0;i<900;i++) {
            const bool wet=Terrain(x0+std::cos(a)*r,y0+std::sin(a)*r)<-.3;
            if(area==Shore?!wet:(!wet && r>80.)) break;
            r+=area==Shore?-5.:5.;
        }
        r+=dice.R(-12.,12.); p.x=x0+std::cos(a)*r; p.y=y0+std::sin(a)*r; p.z=std::max(0.,Surface(p.x,p.y)); return p; }
    case Hills: for(int i=0;i<200;i++) { p.x=dice.R(-world::HalfX,world::HalfX); p.y=dice.R(-world::HalfY,world::HalfY); if(Terrain(p.x,p.y)>25.) break; } p.z=Surface(p.x,p.y); return p;
    case Pools: { const Basin& b=g.basins[size_t(dice.N(int(g.basins.size())))]; p.x=b.x+dice.R(-b.halfX-3.,b.halfX+3.); p.y=b.y+dice.R(-b.halfY-3.,b.halfY+3.); p.z=b.level+.3; return p; }
    case Parked_: { const Pose& b=g.base[Parked+dice.N(ParkedCount)]; p=b; p.x+=dice.R(-8.,8.); p.y+=dice.R(-8.,8.); p.yaw=dice.R(-Pi,Pi); return p; }
    case Landmarks: { const Pose q=Trip(dice.N(TripCount)).start; p.x=q.x+dice.R(-30.,30.); p.y=q.y+dice.R(-30.,30.); p.z=Surface(p.x,p.y); return p; }
    case Yards_: {                                  // the sand yards, the garbage yard and the field behind the farm
        if(dice.N(4)==0) { p.x=Work::FarmLeft+dice.R(-30.,190.); p.y=Work::FarmTop+dice.R(-40.,100.); }
        else { const auto& s=g.yards.sites[size_t(dice.N(Work::Sites))]; const bool dump=dice.N(5)==0; p.x=s.pit.x+(dump?Work::DumpX+dice.R(-8.,8.):dice.R(-12.,46.)); p.y=s.pit.y+(dump?Work::DumpY+dice.R(-8.,4.):dice.R(-4.,38.)); }
        p.z=g.Floor(p.x,p.y,9.); return p;
    }
    case Kermis: {                                  // at the way into a ride, or anywhere between them and under De Draak
        if(dice.Chance(.6)) { p=g.fair.Gate(Park::Ride(1+dice.N(Park::Rides-1))); p.x+=dice.R(-2.5,2.5); p.y+=dice.R(-2.5,2.5); }
        else { p.x=dice.R(-672.,-545.); p.y=dice.R(50.,dice.Chance(.3)?228.:150.); }
        p.yaw=dice.R(-Pi,Pi); p.z=g.Floor(p.x,p.y,6.); return p;
    }
    case Roads_: {
        const int k=dice.N(int(CountryRoads().size())+Drives+1),all=int(CountryRoads().size());
        const auto& line=k<all?CountryRoads()[size_t(k)].line:k<all+Drives?Drive(k-all):TrackLine();
        const Waypoint& w=line[size_t(dice.N(int(line.size())))]; p.x=w.x+dice.R(-9.,9.); p.y=w.y+dice.R(-9.,9.); p.z=w.z+.3; return p; }
    case Streets_: {                                // in one of the cities and towns: on the street, the pavement, before a door, on a square or beside a canal
        const wijk::Plan& w=wijk::Of(dice.Chance(.65)?dice.N(2):dice.N(wijk::Towns())); const int k=dice.N(4);
        if(k==0 && !w.patches.empty()) { const wijk::Patch& q=w.patches[size_t(dice.N(int(w.patches.size())))]; p.x=q.x+dice.R(-20.,20.); p.y=q.y+dice.R(-20.,20.); p.z=Ground+q.z+.5; }
        else if(k==1 && !w.bridges.empty()) { const wijk::Bridge& q=w.bridges[size_t(dice.N(int(w.bridges.size())))]; const double d=dice.R(-q.reach-8.,q.reach+8.),o=dice.R(-q.half-3.,q.half+3.); p.x=q.x+std::cos(q.yaw)*d-std::sin(q.yaw)*o; p.y=q.y+std::sin(q.yaw)*d+std::cos(q.yaw)*o; p.z=Surface(p.x,p.y)+.3; }
        else if(!w.streets.empty()) { const wijk::Street& q=w.streets[size_t(dice.N(int(w.streets.size())))]; const double d=dice.R(0.,q.Length()); const Waypoint m=q.At(d); const double yaw=q.Yaw(d),o=dice.R(-q.half-q.walk-3.,q.half+q.walk+3.); p.x=m.x-std::sin(yaw)*o; p.y=m.y+std::cos(yaw)*o; p.z=Ground+m.z+.4; }
        return p; }
    case Isles_: {                                  // on one of the places that moved, or anywhere on an island
        if(dice.Chance(.5)) { const Site& s=Sites()[size_t(dice.N(int(Sites().size())))]; if(s.hx>0.) { p.x=s.nx+dice.R(-s.hx,s.hx); p.y=s.ny+dice.R(-s.hy,s.hy); p.z=std::max(0.,Surface(p.x,p.y))+.2; return p; } }
        const Pose q=OnLand(); p.x=q.x; p.y=q.y; p.z=Surface(p.x,p.y); return p; }
    case Quays_: {                                  // where a wall stands at the water: quays, jetties, bridges, the ships beside them
        for(int i=0;i<400 && cityWalls>0;i++) {
            const Block& b=g.walls[g.walls.size()-1-size_t(dice.N(cityWalls))]; const double a=dice.R(-Pi,Pi),x=b.x+std::cos(a)*(b.halfX+dice.R(1.,6.)),y=b.y+std::sin(a)*(b.halfY+dice.R(1.,6.));
            if(b.halfX>200. || b.halfY>200. || Terrain(x,y)>.3 || Terrain(x,y)<-14.) continue;
            p.x=x; p.y=y; p.z=std::max(0.,Surface(x,y)); return p;
        }
        break; }
    default: break;
    }
    // Evenly over the map: every episode its own square. Out at sea mostly from the nearest land there is.
    const int n=24,cell=int(seed*7919%uint64_t(n*n));
    p.x=world::HalfX*(-1.+2.*(cell%n+dice.R())/n); p.y=world::HalfY*(-1.+2.*(cell/n+dice.R())/n);
    if(Terrain(p.x,p.y)<-.5 && dice.Chance(.75)) { const Pose q=OnLand(); p.x=q.x; p.y=q.y; }
    p.z=std::max(0.,Surface(p.x,p.y));
    return p;
}

void Episode::Call(int model)
{
    if(trace) std::printf("%7.2f  belt %s\n",t,ModelAt(model).id);
    g.Summon(model);
    window.clear(); roam.clear(); gasTime=0.;
}

void Episode::Start()
{
    g.Step({},dt);
    const Pose want=Spot();
    // Where he can walk to, he may stand. The map only knows the ground, the rest he walked.
    Pose p=want;
    p.z=g.Floor(p.x,p.y,p.z+.3);
    if(p.z<.3 || g.Obstructed(p.x,p.y,p.z+.05,.3)) p=g.Place(Kind::Walk,want);
    p.speed=p.vz=p.pitch=p.bank=0.;
    g.fleet[Foot]=p; g.SetActiveForTest(Foot);
    const double how=dice.R();
    if(area==Air) { Call(dice.Chance(.5)?FindModel("Vliegauto"):RandomRide()); }
    else if(area==Parked_ && how<.8) { c.use=true; }
    else if(area==Yards_ && how<.8) { static const char* Machines[]={"Graafmachine","Vuilniswagen","Hijskraan","Tractor"}; g.yards.turn.fill(dice.N(4)); Call(FindModel(Machines[dice.N(4)])); }
    else if(how<.72) Call(dice.Chance(.12)?FindModel("Vliegauto"):RandomRide());
    g.space.clock=dice.R(5.,60.);
    for(Train& train:g.rail.trains) train.s=std::fmod(train.s+seed%97*40.,RailLength());
    c.viewYaw=g.Player().yaw; nextUse=dice.R(4.,30.); nextJump=dice.R(1.,6.); mapAt=dice.R(25.,160.); callAt=dice.R(12.,60.);
    wild=dice.R();
    boxAt=hand.R(3.,50.);
    if(withPet) { dog.Start(g,unsigned(seed)); dog.tell=trace; }
}

// Stuck as a child feels it: he pushes and nothing happens. Then he tries something else, quicker and quicker.
void Episode::Think()
{
    c.use=c.jump=c.horn=c.reset=false;
    hold-=dt; nextUse-=dt; nextJump-=dt; mapAt-=dt; callAt-=dt; goalTime-=dt;
    const Pose& p=g.Player();
    const double pace=std::hypot(p.x-before.x,p.y-before.y)/dt;
    const bool pushing=std::abs(c.go)+std::abs(c.brake)+(g.active==Foot?std::abs(c.steer):0.)>.3;
    if(!Excused() && pushing && pace<.35 && std::abs(p.vz)<.6) still+=dt; else if(pace>.8 || std::abs(p.vz)>2.) { still=0.; tries=0; }
    if(still>.9) { still=.25; hold=0.; ++tries; }
    if(stuckTime>9.) {
        // He gives up on it: the button that puts him back.
        c.reset=true; stuckTime=0.; tries=0; still=0.; window.clear(); out.measure["reset gedrukt"]+=1.;
        return;
    }
    if(mapAt<=0. && !g.space.Busy()) {
        mapAt=dice.R(60.,200.);
        if(dice.Chance(.5)) { const Pose to=Spot(); if(trace) std::printf("%7.2f  kaart naar %.1f %.1f\n",t,to.x,to.y); g.Teleport(to.x,to.y,to.yaw); window.clear(); roam.clear(); gasTime=0.; }
    }
    if(callAt<=0. && g.rail.aboard<0 && !g.space.Busy() && g.riding<0) { callAt=dice.R(25.,80.); Call(dice.Chance(.12)?FindModel("Vliegauto"):RandomRide()); }
    Toybox();
    if(g.riding>=0) return;
    if(g.active==Foot) ThinkFoot();
    else if(g.Aloft()) ThinkWings();
    else if(g.Sailing()) ThinkBoat();
    else ThinkWheels();
}

// He opens the toy box, puts down whatever the pictures show, close by, on the road, against a wall, in the house and in
// the water, turns it, lays rows while he walks on, takes some of it back, and forgets to close it.
void Episode::Toybox()
{
    c.build=false; c.make={};
    if(!builds) return;
    boxAt-=dt; putAt-=dt;
    const Pose& p=g.Player();
    if(!g.toybox.open) {
        if(boxAt>0. || g.fair.Busy() || g.rail.aboard>=0 || g.space.Busy() || g.riding>=0 || std::abs(p.speed)>8.) return;
        c.build=true; boxAt=hand.R(4.,16.); putAt=.4; rows=hand.Chance(.25); c.make.pick=hand.N(build::Offered);
        return;
    }
    if(boxAt<=0.) { c.build=true; boxAt=hand.R(15.,70.); out.measure["gebouwd"]+=double(g.toybox.pieces.size()); if(g.toybox.pieces.size()>60 || hand.Chance(.15)) g.toybox.Clear(g); return; }
    // He points somewhere in front of him; the box finds the ground there.
    const double a=p.yaw+aimV,x=p.x+aimU*std::cos(a),y=p.y+aimU*std::sin(a),z=g.Floor(x,y,p.z+3.);
    const double ex=p.x-6.*std::cos(c.viewYaw),ey=p.y-6.*std::sin(c.viewYaw),ez=p.z+4.,n=std::sqrt((x-ex)*(x-ex)+(y-ey)*(y-ey)+(z-ez)*(z-ez));
    c.make.aimed=true; c.make.eye[0]=ex; c.make.eye[1]=ey; c.make.eye[2]=ez; c.make.line[0]=(x-ex)/n; c.make.line[1]=(y-ey)/n; c.make.line[2]=(z-ez)/n;
    c.make.hold=rows;
    if(putAt>0.) return;
    putAt=hand.R(.12,1.1);
    const double k=hand.R();
    if(k<.16) { c.make.pick=hand.N(build::Offered); rows=hand.Chance(.25); }
    else if(k<.26) { aimU=hand.R(1.,14.); aimV=hand.R(-1.4,1.4); }
    else if(k<.33) c.make.turn=true;
    else if(k<.38) c.make.undo=true;
    else if(k<.41) c.make.upright=true;
    else c.make.place=true;
    if(trace && c.make.place) std::printf("%7.2f  bouwt %s\n",t,build::Name(g.toybox.Chosen()));
}

void Episode::ThinkFoot()
{
    const Pose& p=g.Player();
    if(g.rail.aboard>=0 || g.space.Busy() || g.fair.Busy()) {
        if(g.fair.Busy()) out.measure[std::string("kermis: ")+Park::Name(g.fair.on)]+=dt;
        if(hold<=0.) { hold=dice.R(1.,4.); c.go=dice.Chance(.7)?1.:0.; c.steer=dice.Chance(.3)?dice.R(-1.,1.):0.; c.brake=0.; c.up=dice.Chance(.4)?dice.R(-1.,1.):0.; c.viewYaw+=dice.R(-1.5,1.5); }
        if(nextUse<=0.) { nextUse=dice.R(6.,25.); c.use=true; }
        if(g.fair.Busy() && nextJump<=0.) { nextJump=dice.R(1.,9.); c.jump=true; }
        return;
    }
    // Now and then he wants to go somewhere: to a ride, a wall, a stair, something to do.
    if(goalTime<=0. && !tries) {
        goalTime=dice.R(4.,16.); going=dice.Chance(.55);
        if(going) {
            const double k=dice.R();
            if(k<.35) { double near=90.; for(int v=1;v<VehicleCount;v++) if(g.present[v] && Distance(g.fleet[v],p)<near*dice.R(.6,1.4)) { near=Distance(g.fleet[v],p); goal=g.fleet[v]; } going=near<90.; }
            else if(k<.7 && !g.spots.empty()) { double near=60.; going=false; for(const Spot3& s:g.spots) { const double d=std::hypot(s.x-p.x,s.y-p.y)*dice.R(.5,1.5)+std::abs(s.z-p.z)*3.; if(d<near) { near=d; goal.x=s.x; goal.y=s.y; going=true; } } }
            else if(k<.85) { double near=50.; going=false; for(const Stair& s:g.stairs) { const double d=std::hypot(s.x0-p.x,s.y0-p.y)+std::abs(s.z0-p.z)*4.; if(d<near*dice.R(.5,1.5)) { near=d; goal.x=s.x1; goal.y=s.y1; going=true; } } }
            else { const double a=dice.R(-Pi,Pi); goal.x=p.x+std::cos(a)*60.; goal.y=p.y+std::sin(a)*60.; }
            if(area==Kermis && k>.3) { const Pose to=g.fair.Gate(Park::Ride(1+int(seed+uint64_t(t))%(Park::Rides-1))); goal.x=to.x; goal.y=to.y; going=true; }
        }
    }
    if(hold<=0.) {
        hold=tries?dice.R(.5,1.1):dice.R(.6,3.5);
        const double k=dice.R();
        c.boost=dice.Chance(.45); c.up=0.;
        if(tries) { c.go=1.; c.brake=0.; c.steer=0.; c.viewYaw=Wrap(c.viewYaw+dice.R(1.2,5.)); if(dice.Chance(.5)) c.jump=true; if(dice.Chance(.25)) c.use=true; }
        else if(k<.1) { c.go=c.brake=c.steer=0.; }
        else if(k<.17) { c.go=0.; c.brake=1.; c.steer=dice.Chance(.5)?dice.R(-1.,1.):0.; }
        else {
            c.go=1.; c.brake=0.; c.steer=dice.Chance(.3)?dice.R(-1.,1.):0.;
            if(going) c.viewYaw=std::atan2(goal.y-p.y,goal.x-p.x)+dice.R(-.15,.15);
            else c.viewYaw=Wrap(c.viewYaw+dice.R(-1.1,1.1));
        }
        if(g.Swimming()) {
            c.up=dice.Chance(.3)?-1.:dice.Chance(.4)?1.:0.;
            // Enough of the water: to the nearest shore he sees.
            if(dice.Chance(.6) && g.tide==0.) for(double r=10.;r<500.;r+=10.) { bool seen=false; for(int i=0;i<16 && !seen;i++) { const double a=Turn*i/16.; if(Terrain(p.x+r*std::cos(a),p.y+r*std::sin(a))>.3) { c.viewYaw=a; c.go=1.; c.brake=c.steer=0.; seen=true; hold=dice.R(2.,6.); } } if(seen) break; }
        }
    }
    if(nextJump<=0.) { nextJump=dice.Chance(.3)?dice.R(.4,1.2):dice.R(2.,9.); c.jump=true; }
    if(nextUse<=0.) { nextUse=dice.R(2.,20.); c.use=true; }
    if(area==Kermis && g.fair.Near(g)!=Park::None && dice.Chance(dt*.6)) c.use=true;           // the picture of a ride with an E in it: he presses it
    if(g.skydive && dice.Chance(dt*.3)) c.use=true;
    if(going && std::hypot(goal.x-p.x,goal.y-p.y)<2.5) { going=false; if(dice.Chance(.7)) c.use=true; }
    if(g.used>=0 && !std::strcmp(g.spots[size_t(g.used)].id,"reuzenrad")) g.RoundTrip("reuzenrad");
    if(g.used>=0 && !std::strcmp(g.spots[size_t(g.used)].id,"draaimolen")) g.RoundTrip("draaimolen");
}

void Episode::ThinkWheels()
{
    if(hold<=0.) {
        hold=tries?dice.R(.6,1.5):dice.R(.4,3.2);
        const double k=dice.R();
        c.boost=dice.Chance(.2); c.up=0.;
        if(tries) {
            const bool back=tries%2==1?dice.Chance(.75):dice.Chance(.25);
            c.go=back?0.:1.; c.brake=back?1.:0.; c.steer=dice.Chance(.3)?0.:dice.Chance(.5)?1.:-1.;
            if(dice.Chance(.25)) c.jump=true;
        } else {
            c.go=k<.8?1.:0.; c.brake=k>.88?1.:0.;
            c.steer=dice.Chance(.45)?0.:dice.Chance(.6)?(dice.Chance(.5)?1.:-1.):dice.R(-1.,1.);
            if(dice.Chance(.07)) c.up=-1.;
        }
    }
    if(nextJump<=0.) { nextJump=dice.R(3.,25.); c.jump=true; }
    if(nextUse<=0.) { nextUse=dice.R(15.,70.); c.use=true; }
    if(dice.Chance(dt*.05)) c.horn=true;
}

void Episode::ThinkBoat()
{
    ThinkWheels();
    if(c.up<0.) c.up=0.;
}

void Episode::ThinkWings()
{
    if(hold<=0.) {
        hold=tries?dice.R(.6,1.4):dice.R(.6,4.);
        c.go=dice.Chance(.8)?1.:0.; c.brake=c.go==0. && dice.Chance(.5)?1.:0.;
        c.steer=dice.Chance(.5)?0.:dice.R(-1.,1.); c.boost=dice.Chance(.2);
        c.up=dice.Chance(g.airborne?.45:.8)?0.:dice.Chance(g.airborne && g.Player().z>70.?.7:.45)?-1.:1.;
        if(tries) { c.go=dice.Chance(.6)?1.:0.; c.brake=c.go==0.?1.:0.; c.up=dice.Chance(.5)?1.:0.; c.steer=dice.Chance(.5)?1.:-1.; }
    }
    if(nextJump<=0.) { nextJump=dice.R(3.,25.); c.jump=true; }
    if(nextUse<=0.) { nextUse=dice.R(10.,40.); c.use=true; }
}

// Sign changes of a rate, each time by more than `least`, in the last second.
bool Episode::Shake(Flip& f,double v,double least)
{
    while(!f.at.empty() && t-f.at.front()>1.) f.at.pop_front();
    if(std::abs(v)<least) return f.at.size()>=8;
    if(f.last*v<0.) f.at.push_back(t);
    f.last=v;
    return f.at.size()>=8;
}

// Steep land rises evenly between the two places. A jump does it all at once.
bool Episode::Evenly(const Pose& a,const Pose& b) const
{
    double most=0.,last=a.z;
    const int parts=8;
    for(int k=1;k<=parts;k++) {
        const double f=g.Floor(a.x+(b.x-a.x)*k/parts,a.y+(b.y-a.y)*k/parts,std::max(a.z,b.z));
        most=std::max(most,std::abs(f-last)); last=f;
    }
    return most<std::max(.3,std::abs(b.z-a.z)*.45);
}

// ---- The father who watches
void Episode::Watch(const Control& given,const Pose& old,Vehicle rode,double splashing,bool carried,int railBits)
{
    const Pose& p=g.Player();
    if(!std::isfinite(p.x+p.y+p.z+p.yaw+p.pitch+p.bank+p.speed+p.vz)) { Report("geen getal","NaN in zijn plaats"); hold=-1.; stuckTime=100.; return; }
    const bool foot=g.active==Foot,car=g.Driving();
    char text[240];
    // Somebody or something put him somewhere else: that is not a jump.
    const bool gate=g.blokken.door!=door; door=g.blokken.door;                 // through the gate of blocks, from his garden to the island or back
    const bool moved=gate || rode!=g.active || given.reset || given.use || splashing>0. || carried || g.riding>=0 || g.hoist>0. || g.space.Busy() || g.rail.aboard>=0 || g.fair.Busy();
    const bool hopped=(railBits&(Railway::Hopped|Railway::Tossed|Railway::Left|Railway::Boarded))!=0;
    const double far=std::hypot(p.x-old.x,p.y-old.y),up=std::abs(p.z-old.z);
    const double pace=std::max({std::abs(old.speed),std::abs(p.speed),0.})+std::hypot(g.crash.kickX,g.crash.kickY);
    if(!moved && !hopped) {                                  // (in a looping it goes straight up, as fast as it flies)
        if(far-pace*dt*1.3>1.5) { std::snprintf(text,sizeof text,"%.1f m opzij in een stap, van %.1f %.1f %.2f",far,old.x,old.y,old.z); Report("sprong in plaats",text,4.); }
        else if(up-std::max({std::abs(old.vz),std::abs(p.vz),g.wagens.loop>=0.?pace:0.})*dt*1.3-far*.75>.6 && !Evenly(old,p)) { std::snprintf(text,sizeof text,"%+.2f m hoogte in een stap, van z %.2f",p.z-old.z,old.z); Report("sprong in hoogte",text,4.); }
    }
    // In a wall, or halfway down into something he stands on.
    bool in=false; const Block* where=nullptr;
    const auto inside=[&](double x,double y,double deep,double low,double high) {
        g.crash.Walls(g.walls).Near(x,y,0.,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(b.Away(x,y)<-deep && p.z<b.top-low && p.z+high>b.low) { in=true; where=&b; }
        });
    };
    if(!Excused() && !carried) {
        if(foot) inside(p.x,p.y,0.,.32,1.2);
        else if(!g.airborne) { const double n=std::max(0.,g.Ride().length*.5-.9); for(double d:{-n,0.,n}) inside(p.x+d*std::cos(p.yaw),p.y+d*std::sin(p.yaw),.35,.6,1.); }
    }
    buried=in?buried+dt:0.;
    if(buried>.4) { std::snprintf(text,sizeof text,"in blok %.2f %.2f half %.2f %.2f van %.2f tot %.2f",where->x,where->y,where->halfX,where->halfY,where->low,where->top); Report(foot?"in een meubel of muur (voet)":"in een muur (rit)",text); buried=0.; }
    // No corner of his ride through anything that stands there: the walls are as it is drawn (Tests/Solid.cpp guards that). How far
    // the sides give while he is wedged and works himself loose (IslandOutline.cpp) is not a fault; more than that is.
    if(!foot && !moved && !hopped && !Excused() && !g.Resting()) {
        int wall=-1; const double poke=Buried(g,g.active,p,&wall),over=poke-std::max(gave,g.crash.Given());
        gave=std::max(g.crash.Given(),poke>.05?gave:0.);
        poked=over>.05?std::max(poked,over):0.; poking=over>.05?poking+dt:0.;
        if(trace && poke>.05 && std::getenv("CHILD_POKE")) std::printf("  %6.2f  steekt %.2f (mag %.2f) wand %d top %.2f | %.2f %.2f %.2f yaw %.2f p %.1f b %.1f v %.1f vz %.1f %s kick %.1f %.1f gas %.0f\n",t,poke,g.crash.Given(),wall,wall>=0?g.walls[size_t(wall)].top:0.,p.x,p.y,p.z,p.yaw,p.pitch*57.3,p.bank*57.3,p.speed,p.vz,g.airborne?"lucht":"",g.crash.kickX,g.crash.kickY,c.go);
        if(trace && poke>.05 && wall>=0 && std::getenv("CHILD_POKE")) {                     // and why: how deep in plan, how high his underside is above its top, and how high it stands there
            const Block& b=g.walls[size_t(wall)]; const Outline& o=OutlineOf(g.Ride()); double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
            for(int r=0;r<o.count;r++) { Dent d; const bool meets=Meets(o.rims[r],p,o.reach,b); if(Dented(o.rims[r],p,old,b,d)) std::printf("            ring %d (%.2f-%.2f) raakt %d nu %.2f was %.2f | top-z %.2f vloer %.2f land %.2f deck %d\n",r,o.rims[r].low,o.rims[r].high,int(meets),d.deep,d.was,b.top-p.z,g.Floor(qx,qy,p.z+.3)-p.z,Surface(qx,qy)-p.z,int(b.deck)); }
        }
        if(poking>.3 && wall>=0) { const Block& at=g.walls[size_t(wall)]; std::snprintf(text,sizeof text,"%.2f m in blok %.2f %.2f half %.2f %.2f van %.2f tot %.2f",poked,at.x,at.y,at.halfX,at.halfY,at.low,at.top); Report("steekt ergens in (rit)",text); poking=0.; }
    } else { poking=poked=0.; gave=0.; }
    // Below the ground: not in a tunnel, a pool, the sea or under a bridge.
    const double land=Terrain(p.x,p.y);
    const bool under=!Excused() && !g.Aloft() && land-p.z>.45 && !InTunnel(p.x,p.y,p.z) && !g.Pool(p.x,p.y,p.z+.1) && !(g.Sailing() || g.Swimming()) && land>.2;
    sunk=under?sunk+dt:0.;
    if(sunk>.3) { std::snprintf(text,sizeof text,"%.2f m onder de grond",land-p.z); Report("onder de grond",text); sunk=0.; }
    // A car that stands still on a level floor stands level.
    if(car && !g.airborne && std::abs(p.speed)<.15 && far<.01) crooked+=dt; else crooked=0.;
    if(crooked>1.2) {
        const Model& m=g.Ride(); const double f=g.Floor(p.x,p.y,p.z); bool flat=true;
        for(double a:{-.5,.5}) for(double b:{-.5,.5}) {
            const double x=p.x+a*m.wheelbase*std::cos(p.yaw)-b*m.track*std::sin(p.yaw),y=p.y+a*m.wheelbase*std::sin(p.yaw)+b*m.track*std::cos(p.yaw);
            flat&=std::abs(g.Floor(x,y,p.z)-f)<.05;
        }
        if(flat && std::max(std::abs(p.pitch),std::abs(Wrap(p.bank)))>4.*Degree) { std::snprintf(text,sizeof text,"pitch %.1f bank %.1f graden op een vlakke vloer",p.pitch/Degree,p.bank/Degree); Report("scheef op vlakke grond",text); }
        crooked=0.;
    }
    // Shaking.
    if(!moved && !hopped && !(foot && g.Swimming())) {
        // Fast over rough land everything moves. On level ground, or slowly, nothing may.
        double low=1e9,high=-1e9;
        for(auto i=window.rbegin();i!=window.rend() && t-i->t<1.;++i) { low=std::min(low,i->z); high=std::max(high,i->z); }
        const double swift=std::abs(p.speed);
        const bool rough=!foot && (swift>9.?high-low>.35-.006*std::min(swift,50.):high-low>1. || std::abs(p.pitch)>10.*Degree || std::abs(p.bank)>10.*Degree);
        const bool a=Shake(yawFlip,Wrap(p.yaw-old.yaw),.3*Degree),b=Shake(speedFlip,((p.x-old.x)*std::cos(p.yaw)+(p.y-old.y)*std::sin(p.yaw))/dt,.6),d=Shake(zFlip,p.z-old.z,.02);
        const bool e=Shake(pitchFlip,p.pitch-old.pitch,.35*Degree),f=Shake(bankFlip,Wrap(p.bank-old.bank),.35*Degree);
        if(a || b || (!rough && (d || e || f))) { std::snprintf(text,sizeof text,"%s%s%s%s%s",a?"draaien ":"",b?"snelheid ":"",d?"hoogte ":"",e?"neus ":"",f?"kantelen ":""); Report(foot?"trillen (voet)":"trillen (rit)",text,20.); }
    } else { yawFlip.at.clear(); speedFlip.at.clear(); pitchFlip.at.clear(); zFlip.at.clear(); bankFlip.at.clear(); }
    // Not getting anywhere while he tries.
    const bool push=given.go>.5 || given.brake>.5 || (foot && std::abs(given.steer)>.5);
    // While the arm of a work machine does a step, or its legs come in, it stands still: that is the work (Tests/Work.cpp).
    const bool works=g.active!=Foot && g.yards.Claims(g) && (g.yards.Busy() || g.yards.arm.legs>.04);
    if(moved || works || Excused()) { window.clear(); roam.clear(); stuckTime=0.; gasTime=0.; return; }
    const double way=foot?given.viewYaw+std::atan2(given.steer,given.go-given.brake):0.;
    window.push_back({t,p.x,p.y,p.z,foot?int(std::floor(Wrap(way)/(Pi/4.))):0,push,given.brake>.5,given.steer<-.3,given.steer>.3,given.jump || given.up>.5});
    while(!window.empty() && t-window.front().t>4.) window.pop_front();
    double most=0.,held=0.; std::set<int> dirs; bool back=false,ahead=false,left=false,right=false;
    for(const Sample& s:window) {
        most=std::max(most,std::hypot(s.x-p.x,s.y-p.y)); held+=s.push?dt:0.;
        if(!s.push) continue;
        dirs.insert(s.dir); (s.back?back:ahead)=true; left|=s.left; right|=s.right;
    }
    bool round=dirs.size()>=3;      // the ways he tried lie all around him, not only towards a corner
    if(round) { std::vector<int> d(dirs.begin(),dirs.end()); for(size_t i=0;i<d.size();i++) if((i+1<d.size()?d[i+1]:d[0]+8)-d[i]>3) round=false; }
    const bool tried=foot?round:(back && ahead) || (left && right);
    const bool stuck=window.size()>3 && t-window.front().t>3.9 && most<(foot?.6:1.) && held>3. && tried && !(g.Aloft() && g.airborne && g.Player().z-g.Floor(p.x,p.y,p.z)>4.);
    if(stuck) {
        stuckTime+=dt; out.measure["vast, seconden"]+=dt;
        std::snprintf(text,sizeof text,"4 s geen meter: vloer %.2f land %.2f %s%s%s",g.Floor(p.x,p.y,p.z),land,g.Pool(p.x,p.y,p.z+.1)?"in het bad ":"",g.airborne?"in de lucht ":"",g.Swimming()?"zwemt ":"");
        Report(foot?"vast (voet)":"vast (rit)",text);
    } else if(most>2.) stuckTime=0.;
    // A roof or a hole without a way out: half a minute of trying within a few metres.
    if(roam.empty() || t-roam.back().t>.5) roam.push_back({t,p.x,p.y,p.z,0,push,false,false,false,false});
    while(!roam.empty() && t-roam.front().t>30.) roam.pop_front();
    if(roam.size()>55) {
        double wide=0.,tall=0.; int n=0; for(const Sample& s:roam) { wide=std::max(wide,std::hypot(s.x-p.x,s.y-p.y)); tall=std::max(tall,std::abs(s.z-p.z)); n+=s.push; }
        if(wide<(foot?4.:9.) && tall<3. && n>40) { std::snprintf(text,sizeof text,"30 s niet verder dan %.1f m, %.1f m boven de grond",wide,p.z-land); Report(foot?"opgesloten (voet)":"opgesloten (rit)",text,30.); roam.clear(); }
    }
    // Full throttle, and nothing: how long until it goes.
    if(!foot && g.active==gasRide && given.go>.9 && given.brake<.1 && !g.Aloft() && !g.airborne && !g.Resting() && std::hypot(p.x-gasFrom.x,p.y-gasFrom.y)<.8) {
        gasTime+=dt;
    } else {
        if(gasTime>1.5) {
            out.measure["vol gas en stil, seconden"]+=gasTime;
            if(gasTime>3.) { std::snprintf(text,sizeof text,"%.1f s vol gas zonder vooruit te komen",gasTime); Report("wachten met vol gas",text,0.); }
        }
        gasTime=0.; gasFrom=p; gasRide=g.active;
    }
}

Result Episode::Play()
{
    dt=seed%3==0?1./30.:1./60.;
    // In the city with everybody on the road, one time in four.
    std::unique_ptr<RoadNetwork> roads;
    const bool traffic=area!=House && area!=Ship && seed%4==1;
    if(traffic) { roads=std::make_unique<RoadNetwork>(); roads->Build(); }
    g.crash.roads=roads.get();
    Start();
    const double length=seed%5==0?150.:75.;
    before=g.Player();
    for(t=0.;t<length;t+=dt) {
        const bool first=t==0. && c.use;
        Think();
        if(first) c.use=true;
        const Pose old=g.Player(); const Vehicle rode=g.active; const double splashing=g.Splashing()?1.:0.; const bool carried=g.riding>=0 || g.hoist>0. || g.fair.Busy();
        before=old;
        g.rail.events=0;
        if(withPet) dog.Wish(g,c,dt);
        const Control given=c;
        if(roads) roads->Step(dt,g.Player(),g.active==Foot,g.sound==Cue::Horn || g.siren);
        if(withPet) PetWatch::Eye(g,c.viewYaw);
        const Pose stood=g.Player();
        g.Step(given,dt);
        if(withPet) dog.Look(g,dt,given.reset || Distance(stood,g.Player())>20. || rode!=g.active,[&](const char* sort,const std::string& what,double again) { Report(sort,what,again); });
        if(trace && (given.use || given.jump || given.reset || int(t*2.)!=int((t-dt)*2.))) {
            const Pose& p=g.Player();
            std::printf("%7.2f %-10s %8.2f %8.2f %6.2f yaw %5.2f v %5.1f vz %5.1f p %4.1f b %4.1f %s| gas %.0f rem %.0f stuur %4.1f op %.0f kijk %5.2f%s%s%s%s\n",t,g.active==Foot?"voet":g.Ride().id,p.x,p.y,p.z,p.yaw,p.speed,p.vz,p.pitch/Degree,p.bank/Degree,
                g.airborne?"lucht ":g.Swimming()?"zwemt ":g.riding>=0?"glijdt ":g.rail.aboard>=0?"trein ":g.space.Busy()?"raket ":"",given.go,given.brake,given.steer,given.up,given.viewYaw,given.boost?" turbo":"",given.use?" E":"",given.jump?" SPRING":"",given.reset?" R":"");
        }
        // His own ride while he is out of it: when it moves, somebody shoved it.
        if(trace && g.active!=Garage && g.present[Garage]) {
            const Pose& q=g.fleet[Garage];
            if(std::hypot(q.x-parked.x,q.y-parked.y)+std::abs(q.z-parked.z)>.02 && t>=parkedAt+.25) { std::printf("%7.2f   (%s staat op %.2f %.2f %.2f yaw %.2f%s, %.2f m in iets)\n",t,g.Ride(Garage).id,q.x,q.y,q.z,q.yaw,g.crash.Tossed(Garage)?" los":"",Buried(g,Garage,q)); parked=q; parkedAt=t; }
        }
        // CHILD_NEAR=1: and what he touches.
        static const bool near=std::getenv("CHILD_NEAR")!=nullptr;
        if(trace && near && g.active!=Foot && int(t*2.)!=int((t-dt)*2.)) {
            const Pose& q=g.Player(); const Outline& o=OutlineOf(g.Ride()); int deepest=-1; const double in=Buried(g,g.active,q,&deepest);
            if(in>.01) std::printf("           %.3f m in wall %d\n",in,deepest);
            { const double r=g.Radius(g.active),ca=std::cos(q.yaw),sa=std::sin(q.yaw); std::string who; for(double d:{.3,-.3}) { const double x=q.x+ca*d,y=q.y+sa*d; who+=d>0.?" ahead":" behind";
                if(g.toybox.Solid(x,y,q.z,r,1.6,&q)) who+=" toys";
                if(g.dinos.Solid(x,y,q.z,r,1.6,&q)) who+=" dino";
                if(g.dieren.Solid(x,y,q.z,r,1.6,&q)) who+=" beast"; if(g.schat.Solid(g,x,y,q.z,r,1.6,&q)) who+=" treasure"; if(g.stadion.Solid(x,y,q.z,r,&q)) who+=" stadium"; if(g.rail.hef.Solid(x,y,q.z,r,&q)) who+=" lift";
                if(g.werf.Solid(x,y,q.z,r,1.6,&q)) who+=" werf"; if(g.dorp.Solid(x,y,q.z,r,1.6)) who+=" dorp"; if(g.tocht.Solid(x,y,q.z,r,1.6)) who+=" tocht"; if(g.space.Solid(x,y,q.z,r,1.6,&q)) who+=" space"; if(g.pencil.Solid(x,y,q.z,r,1.6,&q)) who+=" pencil"; if(g.regie.Solid(x,y,q.z,r,1.6,&q)) who+=" story";
                if(g.rail.Solid(x,y,q.z,r)) who+=" rail";
                if(g.crash.Post(q,x,y,q.z,r)) who+=" post";
                if(g.Hits(q,x,y,q.z,r)) who+=" hits";
                g.crash.Walls(g.walls).Near(x,y,r+.1,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.At(q.z) && b.Touches(x,y,r) && !b.Leaves(q.x,q.y,x,y,r)) who+=" wall "+std::to_string(i); }); }
                for(int v=1;v<VehicleCount;v++) if(v!=g.active && g.present[size_t(v)] && Distance(g.fleet[size_t(v)],q)<12.) who+=" parked "+std::string(g.Ride(Vehicle(v)).id);
                std::printf("           pressed %.2f loose %zu%s\n",g.crash.Pressed(),g.crash.loose.size(),who.c_str()); }
            Pose wide=q; wide.x+=.01;
            g.crash.Walls(g.walls).Near(q.x,q.y,o.reach+.5,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.Away(q.x,q.y)>o.reach || !Meets(o.rims[0],q,o.reach,b)) return; Block grown=b; grown.halfX+=.15; grown.halfY+=.15; Dent d; if(Dented(o.rims[0],q,q,grown,d)) std::printf("           wall %d  %.2f %.2f half %.2f %.2f turn %.2f top %.2f low %.2f, out %.1f %.1f, gap %.2f\n",i,b.x,b.y,b.halfX,b.halfY,b.turn.angle,b.top,b.low,d.nx,d.ny,.15-d.deep); });
        }
        if(trace && fine>=0. && std::abs(t-fine)<.25) {
            const Pose& p=g.Player();
            std::printf("    %8.3f x %.3f y %.3f z %.3f yaw %.4f v %.3f pitch %.3f bank %.3f kick %.2f %.2f gas %.0f rem %.0f stuur %.1f\n",t,p.x,p.y,p.z,p.yaw,p.speed,p.pitch/Degree,p.bank/Degree,g.crash.kickX,g.crash.kickY,given.go,given.brake,given.steer);
        }
        Watch(given,old,rode,splashing,carried,g.rail.events);
        const double ride=g.active==Foot?0.:dt; out.measure["in een rit, seconden"]+=ride;
        if(g.nets>nets) { nets=g.nets; netFrom=old; lifting=true; }
        if(lifting && g.hoist<=0.) {
            char text[80]; std::snprintf(text,sizeof text,"opgetild, %.1f m verder en %+.1f m hoger",Distance(netFrom,g.Player()),g.Player().z-netFrom.z);
            lifting=false; Report(g.active==Foot?"vangnet (voet)":"vangnet (rit)",text,0.);
        }
    }
    out.seconds=length;
    if(withPet) dog.Tell(g,out.measure);
    return out;
}

// ---- The spots where it went wrong before, played out one by one

int wrong=0;
void Check(bool good,const char* what,const char* measured)
{
    std::printf("%s  %s: %s\n",good?"PASS":"FAIL",what,measured);
    wrong+=!good;
}
void Put(Game& g,const char* id,double x,double y,double z,double yaw)
{
    g.model[Garage]=FindModel(id); g.present[Garage]=true;
    Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw;
    g.SetActiveForTest(Garage);
}
void Walker(Game& g,double x,double y,double z,double yaw)
{
    Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw;
    g.SetActiveForTest();
}

void Spots(const Game& world)
{
    char text[200];
    constexpr double dt=1./60.;
    // Into every pool with a car: a splash, and back on the edge with a way on.
    {
        int tries=0,out=0; double longest=0.;
        for(const Basin& b:world.basins) if(b.depth>.7) for(const char* id:{"Kever","Bus","MonsterTruck"}) {
            Game g(world);
            Put(g,id,b.x,b.y,b.level-b.depth,.4); ++tries;
            Control go; go.go=1.;
            double free=20.;
            for(double t=0.;t<20.;t+=dt) {
                g.Step(go,dt);
                const Pose& p=g.Player();
                if(!g.Splashing() && !g.airborne && !g.Pool(p.x,p.y,p.z+.1) && p.z>.5 && (std::abs(p.x-b.x)>b.halfX || std::abs(p.y-b.y)>b.halfY)) { free=t; break; }
            }
            longest=std::max(longest,free); out+=free<20.;
        }
        std::snprintf(text,sizeof text,"%d of %d out, the slowest after %.1f s",out,tries,longest);
        Check(tries>0 && out==tries,"a car in a swimming pool",text);
    }
    // Out of the pools on foot, every way round: wading out of the shallow ones, swimming to the edge of the deep ones.
    {
        // Straight on. Something may stand in his way (a toy in the paddling pool, the castle itself in its moat): then he turns, as a child does, and he gets out every time.
        int tries=0,out=0,shut=0;
        for(const Basin& b:world.basins) for(int k=0;k<8;k++) {
            const auto walk=[&](bool turns) {
                Game g(world);
                Walker(g,b.x,b.y,b.level-b.depth,0.);
                Control go; go.go=1.; go.viewYaw=k*Turn/8.;
                Pose stood=g.Player(); double still=0.; int tried=0;
                for(double t=0.;t<(b.depth>.7?turns?60.:25.:turns?10.:4.);t+=dt) {
                    g.Step(go,dt);
                    const Pose& p=g.Player();
                    if(g.hoist<=0. && !g.swim && !g.airborne && !g.Pool(p.x,p.y,p.z+.1)) return true;
                    if(Distance(p,stood)>.4) { stood=p; still=0.; } else if(turns && (still+=dt)>.7) { still=0.; ++tried; go.viewYaw=k*Turn/8.+(tried&1?1.:-1.)*.7*((tried+1)/2); }
                }
                if(turns) std::printf("  pool %.1f %.1f level %.2f depth %.2f half %.1f %.1f way %d: he ends at %.2f %.2f %.2f\n",b.x,b.y,b.level,b.depth,b.halfX,b.halfY,k,g.Player().x,g.Player().y,g.Player().z);
                return false;
            };
            ++tries;
            if(walk(false) || walk(true)) ++out; else shut+=b.depth<=.7;
        }
        std::snprintf(text,sizeof text,"%d of %d walks got out, and %d times he stayed in a shallow one",out,tries,shut);
        Check(out==tries && !shut,"a child in a pool",text);
    }
    // Backwards up the railway embankment, from all sides.
    {
        int tries=0,below=0; double deepest=0.;
        for(int k=0;k<24;k++) for(double off:{-4.,0.,4.}) {
            Game g(world);
            const double x=-825.1+off,y=385.3-off,yaw=k*Turn/24.;
            Put(g,"Suv",x+9.*std::cos(yaw),y+9.*std::sin(yaw),0.,yaw);
            Pose& p=g.fleet[Garage]; p.z=g.Floor(p.x,p.y,9.); ++tries;
            Control back; back.brake=1.;
            double deep=0.;
            for(double t=0.;t<4.;t+=dt) { g.Step(back,dt); const Pose& q=g.Player(); deep=std::max(deep,g.Floor(q.x,q.y,q.z+1.)-q.z); }
            below+=deep>.45; deepest=std::max(deepest,deep);
        }
        std::snprintf(text,sizeof text,"%d of %d ended below a floor, the deepest %.2f m",below,tries,deepest);
        Check(below==0,"backwards up the railway embankment",text);
    }
    // Round the mouth of every tunnel, on foot and in a car, from everywhere to everywhere: no lift up the hill.
    {
        int tries=0,lifted=0; double most=0.,sunk=0.; Dice dice(5);
        for(const RailSpan& r:RailSpans()) if(r.on==Footing::Tunnel) for(int end=0;end<2;end++) for(int k=0;k<40;k++) {
            const double along=dice.R(-16.,12.),side=dice.R(-13.,13.),head=dice.R(-Pi,Pi);
            const RailPoint a=RailAt(end?r.to-along:r.from+along);
            Pose from; from.x=a.x-std::sin(a.yaw)*side; from.y=a.y+std::cos(a.yaw)*side; from.z=world.Floor(from.x,from.y,a.z+dice.R(1.,5.));
            if(std::abs(from.z-a.z)>9. || world.Obstructed(from.x,from.y,from.z+.05,1.)) continue;
            Game g(world);
            if(k%2) Put(g,"Kever",from.x,from.y,from.z,head); else Walker(g,from.x,from.y,from.z,head);
            ++tries;
            Control go; go.go=1.; go.viewYaw=head;
            double step=0.; Pose old=g.Player();
            // As it is drawn: on its springs, a car on a wall of rock stands higher or lower than the ground it is counted to be on.
            const auto drawn=[&] { return g.Player().z-g.motion.compression; };
            double was=drawn();
            for(double t=0.;t<4.;t+=dt) {
                g.Step(go,dt); const Pose& q=g.Player();
                // Steep land lifts him too, but evenly.
                const double now=drawn();
                if(g.hoist<=0. && now-was-1.2*std::abs(Surface(q.x,q.y)-Surface(old.x,old.y))>step) {
                    step=now-was;
                    if(step>.8) std::printf("  mouth at %.1f %.1f, %s heading %.2f: after %.2f s from %.2f %.2f %.2f to %.2f %.2f %.2f, land %.2f and %.2f\n",a.x,a.y,k%2?"car":"on foot",head,t,old.x,old.y,old.z,q.x,q.y,q.z,Surface(old.x,old.y),Surface(q.x,q.y));
                }
                // Nor does he sink through the ground that is drawn beside the vault.
                double s=0.,off=0.,rails=0.; if(const double lid=RailLid(q.x,q.y); !(k%2) && lid>-1.e8 && RailNear(q.x,q.y,13.,s,off,rails) && std::abs(off)>5.2 && q.z>rails+2.) sunk=std::max(sunk,lid-q.z);
                old=q; was=now;
            }
            lifted+=step>.8; most=std::max(most,step);
        }
        std::snprintf(text,sizeof text,"%d of %d times lifted at once, the most %.2f m; on foot at most %.2f m under the ground beside a vault",lifted,tries,most,sunk);
        Check(tries>150 && lifted==0 && sunk<.5,"the mouths of the tunnels",text);
    }
    // Onto the furniture: he stands on it and does not sink into it.
    {
        int tries=0,sunk=0; double deepest=0.;
        for(const Block& b:world.walls) {
            if(b.low<-100. || b.deck || b.top-b.low<.35 || b.top-b.low>1.3 || std::min(b.halfX,b.halfY)<.3 || (b.halfX>2.2 && b.halfY>2.2) || tries>=400) continue;
            if(std::hypot(b.x-HomeX,b.y-HomeY)>90. || world.Stand(b.x,b.y,b.top+.3)>b.top+.01 || world.Obstructed(b.x,b.y,b.top+.05,.3) || world.Pool(b.x,b.y,b.top)) continue;
            Game g(world);
            Walker(g,b.x,b.y,b.top+.25,0.); g.airborne=true; ++tries;
            for(double t=0.;t<1.;t+=dt) g.Step({},dt);
            if(g.riding>=0 || Distance(g.Player(),Pose{b.x,b.y})>.3) continue;
            const double deep=b.top-g.Player().z;
            sunk+=deep>.1; deepest=std::max(deepest,deep);
        }
        std::snprintf(text,sizeof text,"%d of %d times in it, the deepest %.2f m",sunk,tries,deepest);
        Check(tries>50 && sunk==0,"on top of a table, a bench or a sofa",text);
    }
    // The flying car comes down: with its nose no lower than a landing looks.
    {
        double lowest=0.; int landed=0;
        for(double high:{15.,40.,90.}) for(double speed:{0.,30.,70.}) {
            Game g(world);
            Put(g,"Vliegauto",-1300.,-300.,0.,.5);
            Pose& p=g.fleet[Garage]; p.z=g.Floor(p.x,p.y,50.);
            Control up; up.jump=true; up.go=speed>0.?1.:0.;
            g.Step(up,dt); up.jump=false; up.up=1.;
            for(double t=0.;t<20. && g.Player().z<Surface(g.Player().x,g.Player().y)+high;t+=dt) g.Step(up,dt);
            Control down; down.up=-1.; down.go=speed/70.;
            for(double t=0.;t<30.;t+=dt) {
                const double before=g.Player().pitch; const bool flew=g.airborne;
                g.Step(down,dt);
                if(flew && !g.airborne) { lowest=std::min(lowest,before/Degree); ++landed; break; }
            }
        }
        std::snprintf(text,sizeof text,"%d landings, the nose at most %.1f degrees down when the wheels touch",landed,-lowest);
        Check(landed>=6 && lowest>-8.,"landing with the flying car",text);
    }
    // After a bang his new ride stands in nothing, by its own outline: on 24 December 2026 a helicopter came back with its tail in a hedge and a boat with its bow in a ship.
    {
        struct At { double x,y; bool sea; };
        int tries=0,in=0,none=0; double most=0.,slowest=0.; std::string where;
        for(const At& at:{At{2143.,17.,false},{-698.,534.,false},{-699.,580.,false},{at::KX(-584.),at::KY(100.),false},{2185.,598.,false},{-274.,538.,true},{-415.,128.,true},{-397.,593.,true},{2123.,377.,true},{-243.,650.,true}})
            for(const char* id:at.sea?std::vector<const char*>{"SeaRay","Ferry","Vikingschip"}:std::vector<const char*>{"AW139","Boeing747","Luchtschip","Schoolbus"}) for(const double yaw:{.4,2.2}) {
                Game g(world);
                Put(g,id,at.x,at.y,at.sea?0.:g.Floor(at.x,at.y,Surface(at.x,at.y)+.3),yaw); g.Step(Control{},dt);
                if(g.active!=Garage) continue;
                const auto began=std::chrono::steady_clock::now();
                g.crash.Boom(g); ++tries;
                slowest=std::max(slowest,std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count());
                bool back=false; for(double t=0.;t<60. && !back;t+=dt) { const auto step=std::chrono::steady_clock::now(); g.Step(Control{},dt); slowest=std::max(slowest,std::chrono::duration<double>(std::chrono::steady_clock::now()-step).count()); back=g.crash.lost<0 && g.present[Garage]; }
                if(!back) { ++none; continue; }
                const double deep=Buried(g,Garage,g.fleet[Garage]); in+=deep>.05;
                if(deep>most) { most=deep; std::snprintf(text,sizeof text," (%s at %.1f %.1f)",id,g.fleet[Garage].x,g.fleet[Garage].y); where=text; }
            }
        std::snprintf(text,sizeof text,"%d of %d stand in something, the deepest %.2f m%s; %d did not come back; the slowest step %.0f ms",in,tries,most,where.c_str(),none,slowest*1000.);
        Check(!in && !none && tries>40,"a new ride after a bang",text);
    }
    // A hop in the flying car below the gangway of the cruise ship: he bumps against it, and can still get away.
    {
        double least=1e9;
        for(int k=0;k<8;k++) {
            Game g(world); Put(g,"Vliegauto",-243.15,735.81,g.Floor(-243.15,735.81,3.5),k*Turn/8.); const Pose start=g.Player();
            Control up; up.jump=true; g.Step(up,dt); up.jump=false; up.up=1.; for(double t=0.;t<1.5;t+=dt) g.Step(up,dt);
            // (Ahead there is the wall of the terminal at some of them: then he goes back, as a child does.)
            double far=0.; for(double t=0.;t<10. && far<5.;t+=dt) { Control c; (t<4.?c.go:c.brake)=1.; g.Step(c,dt); far=std::max(far,Distance(start,g.Player())); }
            least=std::min(least,far);
        }
        std::snprintf(text,sizeof text,"at least %.1f m away within ten seconds, ahead or back, eight ways round",least);
        Check(least>4.,"a flying car below a gangway",text);
    }
    // In the hall of his house the flying car stays below the ceiling, however long he holds the key; and it comes down and drives on.
    {
        double high=0.,far=0.;
        for(int k=0;k<8;k++) {
            Game g(world); Put(g,"Vliegauto",-698.5,528.2,g.Floor(-698.5,528.2,5.4),k*Turn/8.); const double floor=g.Player().z;
            Control up; up.jump=true; g.Step(up,dt); up.jump=false;
            for(double t=0.;t<3.;t+=dt) { g.Step(Control{},dt); high=std::max(high,g.Player().z-floor); }
            up.up=1.; for(double t=0.;t<6.;t+=dt) { g.Step(up,dt); high=std::max(high,g.Player().z-floor); }
            Control down; down.up=-1.; for(double t=0.;t<4.;t+=dt) g.Step(down,dt);
            const Pose start=g.Player(); Control go; go.go=1.; double gone=0.; for(double t=0.;t<5.;t+=dt) { g.Step(go,dt); gone=std::max(gone,Distance(start,g.Player())); }
            far=k?std::min(far,gone):gone;
        }
        std::snprintf(text,sizeof text,"at most %.2f m above the floor, and at least %.1f m on after it",high,far);
        Check(high<3.2 && far>1.,"a flying car below the ceiling of his house",text);
    }
    // Big rides at the fountain and round the house: full throttle, and how long nothing happens.
    {
        int tries=0,slow=0; double longest=0.,sum=0.;
        for(const char* id:{"Bus","Schoolbus","Scania","MonsterTruck","Suv"}) for(int k=0;k<24;k++) {
            Game g(world);
            const double a=k*Turn/24.,x=HomeX-29.+9.*std::cos(a),y=HomeY+9.*std::sin(a);
            if(g.Obstructed(x,y,g.Floor(x,y,8.)+.05,2.)) continue;
            Put(g,id,x,y,g.Floor(x,y,8.),Wrap(a+Pi)); ++tries;
            Control go; go.go=1.;
            double wait=0.,most=0.; Pose from=g.Player();
            for(double t=0.;t<10.;t+=dt) { g.Step(go,dt); if(Distance(from,g.Player())>.8) { from=g.Player(); wait=0.; } else wait+=dt; most=std::max(most,wait); }
            longest=std::max(longest,most); sum+=most; slow+=most>3.;
        }
        std::snprintf(text,sizeof text,"%d of %d wait more than 3 s, the longest %.1f s, %.1f s on average",slow,tries,longest,sum/std::max(1,tries));
        Check(slow*10<=tries,"a big ride against the fountain",text);
    }
    // The net: out of a cage he can never leave, and not when he leans against a wall for fun.
    {
        Game g(world);
        const double x=-1300.,y=-300.,z=g.Floor(x,y,50.);
        for(int k=0;k<4;k++) { Block b{}; b.x=x+(k==0?.7:k==1?-.7:0.); b.y=y+(k==2?.7:k==3?-.7:0.); b.halfX=k<2?.1:.8; b.halfY=k<2?.8:.1; b.low=z-1.; b.top=z+6.; g.walls.push_back(b); }
        Game leans(g);
        Walker(g,x,y,z,0.);
        double out=99.;
        for(double t=0.;t<12.;t+=dt) { Control go; go.go=1.; go.viewYaw=std::floor(t*2.)*Turn/4.; g.Step(go,dt); if(Distance(g.Player(),Pose{x,y})>2.) { out=t; break; } }
        Walker(leans,x-2.5,y,z,0.);
        for(double t=0.;t<60.;t+=dt) { Control go; go.go=1.; go.steer=.4*std::sin(t); leans.Step(go,dt); }
        std::snprintf(text,sizeof text,"out of a cage after %.1f s; a minute of leaning against a wall lifts him %d times",out,leans.nets);
        Check(out<9. && leans.nets==0,"the last net",text);
    }
}
}

int main()
{
    const auto number=[](const char* name,double otherwise) { const char* s=std::getenv(name); return s?std::atof(s):otherwise; };
    const std::unique_ptr<Game> world=Build();
    trace=std::getenv("CHILD_TRACE")!=nullptr;
    if(std::getenv("CHILD_SPOTS")) { Spots(*world); std::puts(wrong?"CHILD SPOTS WRONG":"CHILD SPOTS PASS"); return wrong!=0; }      // only the single places
    builds=number("CHILD_BUILD",1.)>0.;
    withPet|=std::getenv("CHILD_PET")!=nullptr;
    fine=number("CHILD_AT",-1.);
    Area only=Areas;
    if(const char* a=std::getenv("CHILD_AREA")) for(int i=0;i<Areas;i++) if(!std::strcmp(a,AreaName[i])) only=Area(i);
    const double hours=number("CHILD_HOURS",0.);
    const uint64_t from=uint64_t(number("CHILD_FROM",1.));
    uint64_t seed=from;
    uint64_t count=hours>0.?uint64_t(hours*3600./90.):320;      // eight hours: in four one unlucky afternoon decides
    const int jobs=hours>0.?int(number("CHILD_JOBS",4.)):4;
    // One afternoon again, or several: CHILD_SEED="48 275", one after the other, for with CHILD_TRACE each tells its own story.
    std::vector<uint64_t> these;
    if(const char* at=std::getenv("CHILD_SEED")) { char* end=nullptr; for(uint64_t n=std::strtoull(at,&end,10);end!=at;n=std::strtoull(at,&end,10)) { these.push_back(n); at=end; } count=std::max<uint64_t>(1,these.size()); if(these.empty()) these.push_back(1); }
    std::vector<Result> parts(count);
    std::atomic<uint64_t> next{0};
    std::vector<std::thread> crew;
    for(int j=0;j<std::max(1,std::min(these.empty()?jobs:1,int(count)));j++) crew.emplace_back([&] {
        for(uint64_t k=next++;k<count;k=next++) { const uint64_t mine=these.empty()?seed+k:these[k]; if(!these.empty()) std::printf("\n==== seed %llu\n",(unsigned long long)mine); auto e=std::make_unique<Episode>(*world,mine,only); parts[k]=e->Play(); }
    });
    for(std::thread& w:crew) w.join();
    Result all;
    for(const Result& r:parts) all.Add(r);
    const double played=all.seconds/3600.;
    std::map<std::string,std::vector<const Finding*>> sorts;
    for(const Finding& f:all.found) sorts[f.sort].push_back(&f);
    std::printf("%.1f hours in %d episodes, %d walls of the real city\n",played,int(count),cityWalls);
    std::vector<std::pair<std::string,std::vector<const Finding*>>> ranked(sorts.begin(),sorts.end());
    std::sort(ranked.begin(),ranked.end(),[](const auto& a,const auto& b) { return a.second.size()>b.second.size(); });
    const char* pick=std::getenv("CHILD_SORT");
    for(const auto& s:ranked) {
        std::printf("%-32s %5d  %7.2f per hour\n",s.first.c_str(),int(s.second.size()),s.second.size()/played);
        if(pick && s.first.find(pick)==std::string::npos) continue;
        // The same spot again and again counts first.
        std::map<std::string,std::vector<const Finding*>> spots;
        for(const Finding* f:s.second) { char key[90]; std::snprintf(key,sizeof key,"%s %d %d",AreaName[f->area],int(std::floor(f->x/12.)),int(std::floor(f->y/12.))); spots[key].push_back(f); }
        std::vector<std::vector<const Finding*>> list; for(const auto& q:spots) list.push_back(q.second);
        std::stable_sort(list.begin(),list.end(),[](const auto& a,const auto& b) { return a.size()>b.size(); });
        int shown=0;
        for(const auto& q:list) {
            if(++shown>(pick?60:12)) break;
            const Finding& f=*q.front();
            std::printf("    %3dx %-10s seed %llu t %.1f  %.2f %.2f %.2f  %s: %s\n",int(q.size()),AreaName[f.area],(unsigned long long)f.seed,f.t,f.x,f.y,f.z,f.ride.c_str(),f.what.c_str());
        }
    }
    for(const auto& m:all.measure) std::printf("  %-32s %9.1f  %7.2f per hour\n",m.first.c_str(),m.second,m.second/played);
    if(std::getenv("CHILD_SEED")) return 0;
    // So much may go wrong in an hour of play. A little above what it is, for a short run is not exact.
    const std::map<std::string,double> most={{"geen getal",0.},{"onder de grond",0.},{"opgesloten (voet)",0.},{"opgesloten (rit)",.3},{"sprong in plaats",.3},{"sprong in hoogte",.6},
        {"vast (voet)",.3},{"vast (rit)",1.3},{"wachten met vol gas",1.3},{"trillen (rit)",3.},{"trillen (voet)",.8},{"in een muur (rit)",1.3},{"in een meubel of muur (voet)",.8},{"steekt ergens in (rit)",.5},
        {"scheef op vlakke grond",.3},{"vangnet (voet)",.3},{"vangnet (rit)",1.},
        {"hond: geen getal",0.},{"hond: onder de grond",.3},{"hond: loopt onder water",.3},{"hond: in een muur",.6},{"hond: onder een auto",.6},{"hond: verspringt in beeld",.4},{"hond: kwijt",2.2}};
    // A handful of cases in a few hours is a throw of the dice: two where 1.2 is allowed happens one time in three. Wrong is what chance
    // explains less than one time in twenty; what lies in between is told. To know for certain: CHILD_HOURS=16 (nine minutes), and look at the spots.
    const auto Chance=[](int seen,double usual) { double p=std::exp(-usual), below=0.; for(int i=0;i<seen;i++) { below+=p; p*=usual/(i+1); } return 1.-below; };   // of seeing so many or more
    for(const auto& q:sorts) {
        const auto limit=most.find(q.first); const int seen=int(q.second.size()); if(limit==most.end() || seen/played<=limit->second) continue;
        const double chance=Chance(seen,limit->second*played); const bool bad=limit->second<=0. || chance<.05; wrong+=bad;
        std::printf("%s  too often: %s, %d in %.1f hours where %.1f is allowed (chance %.0f%%)\n",bad?"FAIL":"note",q.first.c_str(),seen,played,limit->second*played,chance*100.);
    }
    if(withPet && all.measure["hond teruggezet in beeld"]>0.) { std::printf("FAIL  the dog was put back where he could see it\n"); ++wrong; }
    if(!pick && only==Areas && !withPet) Spots(*world);
    if(wrong) { std::printf("CHILD: %d WRONG\n",wrong); return 1; }
    std::puts("CHILD PASS");
    return 0;
}
