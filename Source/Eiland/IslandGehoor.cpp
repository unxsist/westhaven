// What he hears: see IslandGehoor.h.
#include "IslandGehoor.h"
#if __has_include("IslandZuidHart.h")
#include "IslandZuidHart.h"
#endif
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>
// The new shape of the island and the new city, once they are there: rivers, caves in the rock, a mill and a church.
#if __has_include("IslandShape.h")
#include "IslandShape.h"
#endif
#if __has_include("IslandBiomes.h")
#include "IslandBiomes.h"
#define KLANK_LANDS 1
#endif
// The new island: its places are pieces of the old one that moved.
#if __has_include("IslandSites.h")
#include "IslandSites.h"
#endif
#if __has_include("IslandCityLots.cpp")          // the plan with its houses, not only the ground under it
#include "IslandCityPlan.h"
#define KLANK_CITY 1
#if __has_include("IslandCityGrown.inl")
#define KLANK_TOWNS 1                      // towns that grew over the land: any number of them, each says what stands in it
constexpr bool NewCity=true, NewEast=true;
#else
constexpr bool NewCity=true, NewEast=island::wijk::EastPlanned;
#endif
#else
constexpr bool NewCity=false, NewEast=false;
#endif

namespace gehoor
{
using namespace island;
using klank::Bus;

namespace
{
constexpr double Half=3.14159265358979;
constexpr const char* Names[]={
#define X(Name,Instead) #Name,
    GEHOOR_SOUNDS(X)
#undef X
};
constexpr const char* Others[]={
#define X(Name,Instead) Instead,
    GEHOOR_SOUNDS(X)
#undef X
};
constexpr const char* EngineNames[]={"v12","v8","sport","zes","klein","kever","f1","vracht","trekker","cross","kart","boot","buiten","jetski","schip","prop","rotor","straal","elektrisch",
    "twin","tweetakt","ster","drag","brommer","reus","sleep","acht","drone"};
constexpr Range Ranges[]={{900.f,8600.f},{680.f,6400.f},{850.f,7600.f},{820.f,8300.f},{820.f,6200.f},{780.f,5000.f},{3600.f,16000.f},{560.f,2500.f},{600.f,2300.f},{1500.f,9000.f},{1900.f,12000.f},
    {620.f,3800.f},{800.f,5600.f},{1300.f,8000.f},{150.f,600.f},{700.f,2700.f},{120.f,420.f},{3000.f,10000.f},{300.f,9000.f},
    {720.f,5700.f},{1500.f,8000.f},{450.f,2200.f},{900.f,7600.f},{1000.f,5400.f},{420.f,1850.f},{190.f,500.f},{850.f,7000.f},{1500.f,4800.f}};
static_assert(sizeof(EngineNames)/sizeof(EngineNames[0])==Engines && sizeof(Ranges)/sizeof(Ranges[0])==Engines);
#include "IslandRitten.inl"
double Clip(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Part(double v,double a,double b) { return Clip((v-a)/(b-a),0.,1.); }
bool Is(const Model& m,std::initializer_list<const char*> ids) { for(const char* id:ids) if(!std::strcmp(m.id,id)) return true; return false; }
double Away(double x,double y,double X,double Y) { return std::hypot(x-X,y-Y); }
// Every place my ears know by name, in one table: when the land is laid anew only this has to move (Moved).
enum Place : int { AtTown, AtPier, AtPort, AtFarm, AtStation, AtRig, AtRocket, AtCastle, AtHome, AtPirates, AtMarket, AtMill, AtChurch, AtPark, AtPark2, AtFountain, AtQuay, AtQuay2, AtFall, PlaceCount };
const Point& Where(Place place)
{
    static const auto all=[] {
        std::array<Point,PlaceCount> a{{{TownX,TownY},{PierX,150.},{PortX,PortY},{FarmX,FarmY},{StationX,StationY},{RigX,RigY},{RocketX,RocketY},{CastleX,CastleY},{HomeX,HomeY},{PirateX,PirateY},
            {-2100.,-20.},{-1846.,-320.},{-2086.,330.},{-1700.,-20.},{2573.,283.},{2210.,-262.},{2004.,-130.},{2418.,-130.},{FallX-10.,FallY}}};
        // The names of IslandSim.h lie on the land of today already; only the bare numbers behind them are places of the old island.
        for(int i=AtMarket;i<AtFall;i++) a[size_t(i)]=Moved(a[size_t(i)].x,a[size_t(i)].y);
#ifdef KLANK_TOWNS
        // What stands in a city its plan says: the first square and park of each, the church and the mill.
        for(int town:{wijk::OldTown,wijk::NewTown}) {
            const bool old=town==wijk::OldTown; bool square=false, park=false;
            for(const auto& patch:wijk::Of(town).patches) {
                if(patch.kind==wijk::Field::Square && !square) { a[old?AtMarket:AtFountain]={patch.x,patch.y}; square=true; }
                if(patch.kind==wijk::Field::Park && !park) { a[old?AtPark:AtPark2]={patch.x,patch.y}; park=true; }
            }
            if(!park) a[old?AtPark:AtPark2]={1.e9,1.e9};
            if(old) { a[AtChurch]=a[AtMill]={1.e9,1.e9}; a[AtQuay]=a[AtQuay2]={1.e9,1.e9}; }
            for(const auto& lot:wijk::Lots(town)) if(lot.kind==wijk::Build::Mark) {
                const auto heart=wijk::Heart(lot); const std::string_view name=lot.name;
                if(name.find("Kerk")!=name.npos) a[AtChurch]={heart.x,heart.y};
                if(name.find("molen")!=name.npos) a[AtMill]={heart.x,heart.y};
            }
        }
#endif
        return a;
    }();
    return all[size_t(place)];
}
double From(double x,double y,Place place) { const Point& p=Where(place); return Away(x,y,p.x,p.y); }
// The nearest river, in halves of its width from its middle: below 1 he stands in it, 9 is far away.
double River([[maybe_unused]] double x,[[maybe_unused]] double y)
{
#if __has_include("IslandShape.h")
    return shape::Stream(x,y);
#else
    return 9.;
#endif
}
// What kind of town it is here: streets to stroll in, or wide avenues.
struct City { double stroll=0., wide=0.; };
City Town([[maybe_unused]] double x,[[maybe_unused]] double y)
{
#ifdef KLANK_TOWNS
    // The plan knows what kind of town it is and the street he is in: cars on a boulevard, only feet in a lane.
    City c; const wijk::Plan& plan=wijk::Of(wijk::TownAt(x,y));
    c.stroll=plan.kind==wijk::Kind::New?.15:.8; c.wide=plan.kind==wijk::Kind::New?.85:plan.kind==wijk::Kind::Old?.1:0.;
    if(const auto n=wijk::Nearest(plan,x,y,30.);n.street>=0) {
        const wijk::Way way=plan.streets[size_t(n.street)].way;
        if(way==wijk::Way::Walk) { c.stroll=1.; c.wide*=.4; } else if(way==wijk::Way::Boulevard) { c.stroll*=.5; c.wide=std::max(.5,c.wide); }
    }
    return c;
#else
    City c; const bool west=x<0.;
    c.stroll=west?.8:.15; c.wide=west?.1:.85;
#ifdef KLANK_CITY
    if(const auto n=wijk::Nearest(wijk::Of(west),x,y,30.);n.street>=0) {
        const wijk::Way way=wijk::Of(west).streets[size_t(n.street)].way;
        if(way==wijk::Way::Walk) { c.stroll=1.; c.wide*=.4; } else if(way==wijk::Way::Boulevard) { c.stroll*=.5; c.wide=std::max(.5,c.wide); }
    }
#endif
    return c;
#endif
}
// The crater of the volcano, and how high the lava in it stands.
struct Peak { double x,y,z; };
const Peak& Crater()
{
    static const Peak peak{VolcanoX,VolcanoY,LavaHeight};
    return peak;
}
// One of the caves in the rock. (To the rest of the game they are tunnels.)
bool Cavern([[maybe_unused]] double x,[[maybe_unused]] double y)
{
#if __has_include("IslandShape.h")
    for(const auto& hall:shape::Halls()) if(hall.cave) for(size_t i=0;i<hall.line.size();i++) if(Away(x,y,hall.line[i].x,hall.line[i].y)<hall.half[std::min(i,hall.half.size()-1)]+7.) return true;
#endif
    return false;
}
// A roof over his head and glass round him.
bool Closed(const Game& g)
{
    if(g.rail.aboard>=0) return true;
    if(g.active==Foot) return false;
    const Model& m=g.Ride(); const Kind kind=g.KindOf(g.active);
    if(kind==Kind::Boat) return Is(m,{"Yacht","Duikboot","SeaRay"});
    return m.length>=2.8 && !Is(m,{"Buggy","Tractor","RedBullF1","HotRod","Kart","Quad","Crossmotor","Arrenslee","Balloon","Dinojeep"});
}
}
int Lost()
{
    const Point real[]={{TownX,TownY},{PierX,150.},{PortX,PortY},{FarmX,FarmY},{StationX,StationY},{RigX,RigY},{RocketX,RocketY},{CastleX,CastleY},{HomeX,HomeY},{PirateX,PirateY}};
    int lost=From(FallX,FallY,AtFall)>20.;
    for(int i=0;i<10;i++) lost+=From(real[i].x,real[i].y,Place(i))>5.;
    return lost;
}
Point Moved(double x,double y)
{
#if __has_include("IslandSites.h")
    if(!SiteOld(x,y)) return {1.e9,1.e9};
    const Waypoint now=New(x,y); return {now.x,now.y};
#else
    return {x,y};
#endif
}
#ifdef KLANK_LANDS
const bool Archipelago=true;
namespace { Kinds LandAt(double x,double y) { const shape::Country c=shape::CountryAt(x,y); return {int(c.first),int(c.second),c.share}; } }
Ears::Ears():kinds(LandAt) { engine.fill(-1); }
#else
const bool Archipelago=false;
Ears::Ears():kinds(nullptr) { engine.fill(-1); }
#endif
const char* NameOf(int key) { return Names[key]; }
const char* InsteadOf(int key) { return Others[key]; }
const char* EngineName(int v) { return EngineNames[v]; }
Range RangeOf(Voice v) { return Ranges[v]; }

bool Heard(const Model& m) { const int row=RitOf(m); return VoiceOf(m)!=Silent || (row>=0 && (Ritten[row].loop>=0 || Ritten[row].lands>=0)); }
Voice VoiceOf(const Model& m)
{
    if(const int row=RitOf(m);row>=0) return Ritten[row].voice;
    if(m.kind==Kind::Walk || Is(m,{"Balloon","Sail","Arrenslee"})) return Silent;
    if(Is(m,{"Vliegauto","Duikboot"})) return elektrisch;
    if(m.kind==Kind::Heli) return rotor;
    if(m.kind==Kind::Plane) return m.drive.top>=90. || m.length>21.?straal:prop;
    if(m.kind==Kind::Boat) return Is(m,{"Waverunner"})?jetski:Is(m,{"Ferry"})?schip:boot;
    if(Is(m,{"RedBullF1"})) return f1;
    if(Is(m,{"Aventador","LaFerrari","Chiron"})) return v12;
    if(Is(m,{"HotRod","MonsterTruck","GKlasse","Raptor","McLarenP1","SportGT"})) return v8;
    if(Is(m,{"Porsche911","Politie"})) return zes;
    if(Is(m,{"Sport","Rally","PoliceSuv"})) return sport;
    if(Is(m,{"Kever","Buggy"})) return kever;
    if(Is(m,{"Kart"})) return kart;
    if(Is(m,{"Crossmotor","Quad"})) return cross;
    if(Is(m,{"Tractor","Graafmachine"})) return trekker;
    if(m.length>6. || m.drive.top<34.) return Is(m,{"Ambulance"})?klein:vracht;
    return m.drive.top>=68.?v12:klein;
}

// ---------------------------------------------------------------- the sounds themselves

void Ears::One(int key,double gain,const How& h)
{
    const auto& all=bank[size_t(key)];
    if(all.empty() || gain<=.003 || !mixer) return;
    int pick=int(Luck()*double(all.size()))%int(all.size());
    if(all.size()>1 && pick==last[size_t(key)]) pick=(pick+1)%int(all.size());
    last[size_t(key)]=pick; ++told[size_t(key)];
    mixer->Shot(all[size_t(pick)],float(gain),float(h.rate),float(h.pan),h.bus,float(h.cut),float(h.send),float(h.delay),float(h.thump));
}

std::string Ears::Tell(double least)
{
    std::string out; char line[96];
    for(int i=0;i<Keys;i++) if(const Kept& k=kept[size_t(i)];k.on && double(k.gain)>=least) { std::snprintf(line,sizeof line," %s %.2f",Names[i],double(k.gain)); out+=line; }
    for(int i=0;i<Keys;i++) if(told[size_t(i)]) { std::snprintf(line,sizeof line," %s x%d",Names[i],int(told[size_t(i)])); out+=line; }
    told.fill(0); return out;
}

void Ears::At(int key,double gain,double dx,double dy,double dz,double near,double rate)
{
    const double far=std::sqrt(dx*dx+dy*dy+dz*dz), k=1./(1.+(far/near)*(far/near));
    const double side=(dy*std::cos(yaw)-dx*std::sin(yaw))/std::max(3.,far);
    // The air keeps the high tones; what is far off sounds more through the place than by itself.
    One(key,gain*std::max(k,.12*near/std::max(near,far)),{rate,.85*side,Bus::World,Clip(17000./(1.+far/70.),700.,17000.),std::min(.9,.2+far/260.),std::min(2.6,far/340.),0.});
}

void Ears::Hold(int key,double gain,double rate,double cut,double send,double pan,Bus bus,bool wander)
{
    const auto& all=bank[size_t(key)];
    if(all.empty() || !mixer) return;
    Kept& k=kept[size_t(key)];
    if(gain<.0015 || (k.asked && float(gain)<=k.to)) return;      // two countries may ask for the same bed: the nearest one counts, and Step() silences whatever nobody asked for
    k.asked=true; k.to=float(gain); k.toRate=float(rate); k.toPan=float(pan); k.toCut=float(cut); k.send=float(send); k.bus=bus; k.wander=wander;
}

void Ears::Step(const Game& g,const Scene& s,double dt)
{
    if(!mixer || dt<=0.) return;
    if(s.menu) return;                        // the mixer holds its breath; afterwards everything goes on where it was
    clock+=dt; yaw=s.yaw;
    for(Kept& k:kept) k.asked=false;
    Walls(g,s,dt);
    Feet(g,s,dt);
    Motor(g,s,dt);
    Wheels(g,s,dt);
    if(!second) { Around(g,s,dt); Traffic(s,dt); }
    for(int i=0;i<Keys;i++) {
        Kept& k=kept[size_t(i)];
        if(!k.asked) { if(k.on) { k.on=false; mixer->Loop(slot0+i,-1,0.f,1.f,0.f,Bus::Near); } continue; }
        if(k.on && std::abs(k.to-k.gain)<.003f+.02f*k.gain && std::abs(k.toRate-k.rate)<.004f && std::abs(k.toPan-k.pan)<.02f && std::abs(k.toCut-k.cut)<.03f*k.cut) continue;
        k.gain=k.to; k.rate=k.toRate; k.pan=k.toPan; k.cut=k.toCut; k.on=true;
        mixer->Loop(slot0+i,bank[size_t(i)][0],k.gain,k.rate,k.pan,k.bus,k.cut,k.send,k.wander);
    }
}

// ---------------------------------------------------------------- his feet

Ground GroundAt(const Game& g,double x,double y,double z,double trees)
{
    const double land=Surface(x,y);
    if(g.toybox.On(x,y) && z>land+.05) return Ground::Wood;                       // what he built himself
    // Under the ground it does not snow or rain: rock and asphalt, and between the rails stones.
    if(InTunnel(x,y,z+1.)) { double s=0.,side=0.,rail=0.; return RailNear(x,y,4.,s,side,rail) && std::abs(rail-z)<1.5?Ground::Gravel:Ground::Stone; }
#if __has_include("IslandShape.h")
    // The rope bridge is made of planks, and a footpath of gravel.
    { double away=0.,high=0.,along=0.; int which=-1;
      if(RoadNear(x,y,3.,away,high,which,along) && std::abs(high-z)<1.2) {
          const RoadSpan* span=RoadSpanAt(which,along);
          if(span && span->look==3) return Ground::Wood;
          if(!span && CountryRoads()[size_t(which)].rank==3 && std::max(g.weather.white,Snowfield(x,y,z))<.42) return Ground::Gravel;
      } }
#endif
    if(z>land+.12) {
        // On something that was made: a deck, a floor, a roof.
        if(From(x,y,AtRig)<90. || From(x,y,AtRocket)<34.) return Ground::Metal;
        if(From(x,y,AtCastle)<110.) return Ground::Stone;
        if(From(x,y,AtHome)<30.) return z>HomeZ+3.5?Ground::Soft:Ground::Wood;
        if(land<.1 || From(x,y,AtPirates)<30.) return Ground::Wood;         // over the water: a pier, a ship
        if(g.Roof(x,y,z)<z+5.) return Ground::Wood;
        return Ground::Stone;
    }
    if(land<-.06 && z<.5) return Ground::Water;                                    // a ford
    const double white=std::max(g.weather.white,Snowfield(x,y,z));
    const bool road=!g.paved || g.paved(x,y,z);
    if(OnIce(x,y,z)) return Ground::Ice;
    if(white>.42 && !(road && white<.75)) return Ground::Snow;
    if(road) return Ground::Stone;
    if(std::max(Strand(x,y),Desert(x,y))>.45) return Ground::Sand;
    double s=0.,side=0.,rail=0.;
    if(RailNear(x,y,4.,s,side,rail) && std::abs(rail-z)<1.5) return Ground::Gravel;
    if(z>300.) return Ground::Gravel;                                             // bare rock high up
    if(z>25. && std::hypot(Surface(x+3.,y)-land,Surface(x,y+3.)-land)>2.2) return Ground::Gravel;    // and wherever it is steep
#ifdef KLANK_LANDS
    switch(const shape::Country c=shape::CountryAt(x,y);int(c.first)) {
    case soort::Lava: return Ground::Lava; case soort::Desert: case soort::Palms: return Ground::Sand; case soort::Swamp: return Ground::Mud; case soort::Snow: return Ground::Snow; case soort::Tundra: return Ground::Gravel;
    case soort::Jungle: case soort::Giants: return Ground::Leaves; default: break; }
#endif
    if(g.weather.wet>.75 && g.weather.rain>.3) return Ground::Mud;
    return trees>.45?Ground::Leaves:Ground::Grass;
}

void Ears::Feet(const Game& g,const Scene& s,double dt)
{
    const Pose& p=g.Player();
    if(g.active!=Foot || g.Hauled() || g.swim || g.Lifting() || g.Sliding()) { stride=g.motion.stride; wasAir=false; air=0.; return; }
    const auto& m=g.motion;
    constexpr int Under[]={stap_steen,stap_gras,stap_grind,stap_hout,stap_sneeuw,stap_zand,stap_metaal,stap_modder,stap_blad,stap_zacht,stap_water,stap_ijs,stap_lava};
    constexpr double Loud[]={.52,.5,.56,.6,.62,.5,.56,.6,.56,.46,.5,.5,.56};
    const auto sound=[&](Ground w,double gain,double rate,double pan,double delay) {
        if(w==Ground::None) return;
        const int i=int(w);
        One(Under[i],Loud[i]*gain*(1.+.3*s.eyes),{rate*(1.-.03*s.eyes),pan,Bus::Near,20000.,.3-.12*s.eyes,delay,0.});
    };
    const double pace=std::abs(m.gait);
    if(g.airborne) {
        if(!wasAir) {
            feet=g.wade>.12?Ground::Water:GroundAt(g,p.x,p.y,p.z-.3,s.trees);
            if(p.vz>2.) { sound(feet,.9,1.12,0.,0.); One(sprong,.42,{Some(.95,1.07),0.,Bus::Near,20000.,.2,.015,0.}); }
        }
        wasAir=true; air+=dt; fell=std::min(fell,p.vz);
        stride=m.stride;
        return;
    }
    if(wasAir) {
        // Down again: two feet, and the harder the deeper.
        wasAir=false;
        const double hard=Part(-fell,2.,16.);
        feet=g.wade>.12?Ground::Water:GroundAt(g,p.x,p.y,p.z,s.trees);
        if(air>.12) {
            sound(feet,.9+.5*hard,Some(.84,.9),-.07,0.); sound(feet,.7+.5*hard,Some(.88,.95),.07,.028);
            One(neerkomen,.1+.42*hard,{Some(1.02,1.12)-.22*hard,0.,Bus::Near,20000.,.25,0.,.25*hard});
        }
        fell=0.; air=0.; stride=m.stride;
        return;
    }
    if(int(stride*2.)!=int(m.stride*2.) && pace>.25) {
        foot^=1; steps++;
        feet=g.wade>.12?Ground::Water:GroundAt(g,p.x,p.y,p.z,s.trees);
        const double run=Part(pace,2.,8.);
        sound(feet,(.42+.58*run)*Some(.85,1.08),Some(.94,1.05)+.05*run,foot?.09:-.09,0.);
        // Wet streets splash a little under his shoes.
        if(feet==Ground::Stone && g.weather.wet>.5 && shut<.6) sound(Ground::Water,.22*g.weather.wet,Some(1.35,1.6),foot?.09:-.09,.01);
    }
    stride=m.stride;
}

// ---------------------------------------------------------------- what he drives

void Ears::Motor(const Game& g,const Scene& s,double dt)
{
    const bool riding=g.active!=Foot;
    const int now=riding?int(g.active)*1000+g.model[g.active]:-1;
    const Pose& p=g.Player();
    const Model& type=g.Ride();
    const auto& m=g.motion;
    const double speed=std::abs(p.speed);
    if(now!=was) {
        const bool first=was==-1 && clock<.5;            // the game begins: nothing slams
        const Voice old=voice;
        voice=riding?VoiceOf(type):Silent;
        const Kind kind=riding?g.KindOf(g.active):Kind::Walk;
        const bool slammed=slams;
        own=riding?RitOf(type):-1; rolled=0.;
        slams=own>=0?Ritten[own].doors:kind!=Kind::Boat && type.length>=2.8;
        const bool heavy=voice==reus || voice==vracht || voice==trekker || kind==Kind::Plane || kind==Kind::Heli;
        since=0.; alive=riding && (speed>6. || first)?1.:0.; spool=cruise=gasWas=backing=0.; hiss=0.; turn=0.; gearWas=m.gear; shiftWas=0.;
        if(!first && riding) {
            const bool open=!slams;
            if(!open) One(heavy?zwaar_deur:autodeur_dicht,.55,{Some(.95,1.05)*(heavy?.9:1.),-.25,Bus::Near,20000.,.3,0.,0.});
            const int start=voice==v8 || voice==v12 || voice==f1 || voice==boot || voice==drag || voice==acht?start_v8:voice==vracht || voice==trekker || voice==schip || voice==reus || voice==sleep?start_diesel:voice==twin || voice==tweetakt || voice==ster || voice==brommer || voice==cross || voice==kart || voice==jetski || voice==kever?start_motor:voice==elektrisch || voice==drone?stroom_aan:start_auto;
            if(voice>=0 && voice!=rotor && voice!=straal) One(Has(start)?start:start_auto,.42,{Some(.96,1.04)*(voice==f1?1.3:voice==boot?.86:1.),0.,Bus::Near,20000.,.2,open?.02:.2,0.});
        } else if(!first) {
            if(old>=0 && old!=rotor && old!=straal && old!=elektrisch && old!=drone) One(motor_uit,.34,{old==vracht || old==schip?.8:1.,0.,Bus::Near,9000.,.25,0.,0.});
            if(slammed) One(old==vracht || old==trekker || old==reus?zwaar_deur:autodeur_dicht,.5,{Some(.96,1.06),.2,Bus::Near,20000.,.3,.22,0.});
        }
        was=now;
    }
    since+=dt;
    if(own>=0) Loose(g,s,dt);
    klank::Rev r;
    if(!riding || voice==Silent) {
        r.engine=-1; r.gain=0.f; rev=r; mixer->Motor(0,r); waits=settle=0.;
        if(riding && !std::strcmp(type.id,"Balloon")) {
            // The burner of the balloon: a long warm breath of fire whenever it climbs.
            const double climb=Part(p.vz,.3,2.);
            Hold(brander,.5*climb,.9+.1*climb,9000.,.2);
        }
        if(riding && !std::strcmp(type.id,"Arrenslee")) Hold(bellen,.1+.35*Part(speed,1.,14.),.9+.004*speed,16000.,.2);
        if(riding && !std::strcmp(type.id,"Sail")) Hold(zeil,.12+.3*g.weather.wind,.85+.3*g.weather.wind,9000.,.12);
        return;
    }
    r.engine=engine[size_t(voice)];
    const Range range=Ranges[voice];
    const Kind kind=g.KindOf(g.active);
    double gas=0., turns=0., gain=.6;
    if(kind==Kind::Car) {
        // It pulls hard while it gathers speed. At an even speed it eases off: he hears it for hours.
        const double pull=Part(m.acceleration,-1.,5.);
        gas=m.throttle*(m.shift>.04?.12:1.)*(.5+.5*pull);
        turns=std::max(double(range.idle),range.top*Clip(m.revs+.14*g.boost*(voice==f1?.2:1.),0.,1.04));
        // Standing still and stepping on it: the engine answers at once.
        if(speed<2.5 && m.throttle>.1) turns=std::max(turns,range.idle+(range.top-range.idle)*.32*m.throttle);
        cruise+=((m.throttle>.8 && pull<.35?1.:0.)-cruise)*(1.-std::exp(-dt*(pull<.35?.25:3.)));
        gain=(.46+.32*m.throttle+.1*g.boost)*(1.-.22*cruise);
    } else if(kind==Kind::Boat) {
        const double ask=std::max(m.throttle,Part(speed,0.,std::max(6.,type.drive.top)));
        turns=range.idle+(range.top-range.idle)*(.1+.9*Part(speed,0.,type.drive.top*1.05))*std::max(.25,ask); gas=.25+.75*ask; gain=.5+.18*ask;
        if(voice==elektrisch) gain=.3+.2*ask;
        if(g.Submerged()) gain*=.7;
    } else if(kind==Kind::Heli) {
        if(voice==elektrisch) { turns=1500.+4200.*Part(speed,0.,95.)+900.*Clip(p.vz/15.,-1.,1.)+900.*g.boost; gas=.6; gain=.44; }
        else if(voice!=rotor) {
            turn+=((g.airborne?1.:.45)-turn)*(1.-std::exp(-dt*(g.airborne?2.6:1.4)));
            const double push=Clip(.42+.3*Part(speed,0.,type.drive.top)+.05*p.vz+.2*g.boost,.1,1.);
            turns=range.idle+(range.top-range.idle)*push*turn; gas=.3+.6*push; gain=.22+.3*turn;
        }
        else {
            // The rotor comes up to speed, and slaps when it climbs, brakes or leans into a bend.
            turn+=((g.airborne?1.:.72)-turn)*(1.-std::exp(-dt*(g.airborne?1.6:.55)));
            const double slap=Clip(.35+.3*std::abs(p.bank)*2.+.05*std::max(0.,p.vz)+.25*Part(speed,8.,40.)+.2*std::abs(p.pitch)*2.,0.,1.);
            turns=(type.length>11.?330.:390.)*turn; gas=g.airborne?slap:.15; gain=.2+.45*turn;
            r.whine=float(.011*turn); r.whineHz=float(420.+1150.*turn);
        }
    } else {
        const double ask=std::max(m.throttle,Part(speed,0.,type.drive.top));
        if(voice==straal) { turn+=((.2+.8*ask)-turn)*(1.-std::exp(-dt*.8)); turns=range.idle+(range.top-range.idle)*turn; gas=.35+.65*turn; gain=.44+.24*turn; }
        else { turns=range.idle+(range.top-range.idle)*(.25+.75*ask)*(g.airborne || speed>3.?1.:.7); gas=.3+.7*ask; gain=.42+.22*ask+.06*Part(-p.pitch,0.,.5); }
    }
    // It starts, and after that it lives.
    const double ready=since<.55 && alive<1. && m.throttle<.3?0.:1.;
    alive+=(ready-alive)*(1.-std::exp(-dt*(m.throttle>.3?14.:5.)));
    if(own>=0) gain*=Ritten[own].loud;
    // Standing still: after a moment the engine sinks back to half and the country round him comes forward. One touch of the gas and it is there again.
    waits=(kind==Kind::Car || kind==Kind::Boat) && speed<.8 && m.throttle<.06?waits+dt:0.;
    settle+=((waits>1.5?1.:0.)-settle)*(1.-std::exp(-dt*(waits>1.5?.8:7.)));
    r.gain=float(gain*alive*(1.-s.gone)*(1.-.5*settle)); r.rpm=float(turns); r.load=float(Clip(gas,0.,1.)); r.send=.26f;
    const double revs=Part(turns,range.idle,range.top);
    r.breath=float(voice==v8 || voice==v12 || voice==sport || voice==zes?.05*gas*revs:0.);
    if(kind==Kind::Car) {
        // The compressor of a turbo: it winds up under load, and lets go with a sigh when he lifts his foot.
        const bool turbo=voice==vracht || voice==trekker || voice==reus || voice==sport || voice==klein || !std::strcmp(type.id,"Chiron") || !std::strcmp(type.id,"McLarenP1");
        if(turbo) {
            const double aim=gas*Clip(.2+revs,0.,1.);
            spool+=(aim-spool)*(1.-std::exp(-dt*(aim>spool?1.7:3.2)));
            r.turbo=float(.028*spool*spool*(voice==klein?.5:1.)); r.turboHz=float((voice==reus?1700.:voice==vracht || voice==trekker?2600.:3900.)+4600.*spool);
            if(gasWas>.5 && m.throttle<.25 && spool>.38 && hiss<=0.) { One(turbo_af,.3*spool*(voice==klein?.5:1.),{Some(.92,1.1)*(voice==vracht?.8:1.),0.,Bus::Near,15000.,.25,0.,0.}); hiss=1.2; }
        }
        // The gears: a racing car sings with them, going back everything whines a little.
        const bool back=p.speed<-.4;
        r.whine=float(voice==f1?.02*Part(speed,5.,60.):voice==cross || voice==kart?0.:back?.009*Part(speed,.5,5.):.0028*Part(speed,3.,20.));
        r.whineHz=float(back?120.+speed*42.:220.+speed*(voice==f1?46.:38.));
        const bool loud=voice==drag || voice==twin || voice==acht || voice==v8 || voice==v12 || voice==f1 || voice==zes || voice==sport || voice==cross;
        popAt-=dt;
        if(m.shift>.05 && shiftWas<=.05) {
            shifts++;
            // One clunk at a time: a slow machine on rough ground hunts between two gears.
            if(clock-clunked>(type.drive.top<12.?2.4:type.drive.top<40.?1.:.4)) { clunked=clock; One(schakel,.16+.1*m.throttle,{Some(.92,1.08)*(voice==vracht?.75:1.),0.,Bus::Near,12000.,.2,0.,0.}); }
            // A gear higher at full throttle: one round thump from the exhaust.
            if(loud && m.gear>gearWas && m.throttle>.7 && Has(plof)) { One(plof,.34+.2*revs,{Some(.72,.9),0.,Bus::Near,9000.,.45,.03,0.}); pops++; }
        }
        // Off the gas at high revs: it crackles on the way down.
        if(loud && gasWas>.6 && m.throttle<.3 && revs>.42 && popAt<=0.) { mixer->Pops(0,float(voice==cross?9.:15.),float(.35+.75*revs),float(.3+.28*revs)); popAt=.8; pops++; }
        shiftWas=m.shift; gearWas=m.gear;
        // Trucks and buses breathe out when they come to a stop, and beep on the way back.
        hiss=std::max(0.,hiss-dt);
        if(voice==vracht || voice==reus) {
            if(speed>5.) drops=1.;                    // his speed of this moment: after a hard stop he sighs once
            if(speed<.5 && drops>0.) { drops=0.; One(remlucht,.4,{Some(.93,1.07),.1,Bus::Near,16000.,.35,0.,0.}); }
        }
        backing=(voice==vracht || voice==trekker || voice==reus) && p.speed<-.6?backing+dt:0.;
        if(backing>.25) Hold(achteruit,.13,1.,7000.,.3);
    }
    gasWas=m.throttle;
    if(s.under || g.Submerged()) r.cut=2400.f;
    // From his seat the engine is closer, warmer and rounder.
    else if(cabin>.01) { r.cut=float(20000.*std::pow(.19,cabin)); r.gain*=float(1.+.12*cabin); r.turbo*=float(1.-.4*cabin); r.breath*=float(1.-.6*cabin); r.send*=float(1.-.6*cabin); }
    rev=r;
    mixer->Motor(0,r);
}

// Runners on snow, a sail, a row of oars, a chain: what goes along with him and is no engine.
void Ears::Loose(const Game& g,const Scene& s,double dt)
{
    const Rit& rit=Ritten[own];
    const Pose& p=g.Player();
    const Model& type=g.Ride();
    const Kind kind=g.KindOf(g.active);
    const double speed=std::abs(p.speed), pace=Clip(speed/std::max(1.,type.drive.top),0.,1.1), wake=Clip(since*1.6,0.,1.)*(1.-s.gone);
    const bool touches=kind!=Kind::Car || !g.airborne;
    if(rit.loop>=0 && (rit.low>0. || touches)) {
        // A sail lives by the wind, also when he lies still. What floats in the air works harder when it climbs.
        const bool flaps=rit.loop==wagen_zeil_wapper;
        const double up=kind==Kind::Heli?.35*Part(p.vz,0.,8.):0.;
        const double much=(rit.low+(rit.high-rit.low)*Clip(std::pow(pace,rit.low>0.?1.:.6)+up,0.,1.))*(flaps?.55+.7*g.weather.wind:1.);
        const double stroke=rit.loop==wagen_peddel || rit.loop==wagen_zwaan_trap || rit.loop==wagen_viking_riem || rit.loop==wagen_skeeler?.45+.55*std::max(g.motion.throttle,.35*(speed>1.)):1.;      // his arms and legs rest when he lets go
        const double here=cabin>.01?1.-.35*cabin:1.;
        Hold(rit.loop,much*stroke*wake*here,rit.slow+(rit.fast-rit.slow)*Clip(pace+.5*up,0.,1.),cabin>.01?20000.*std::pow(.25,cabin):20000.,.14);
    }
    // Runners on a street scrape; on snow they only hiss.
    if((rit.loop==wagen_slee_glij || rit.loop==wagen_bobslee) && touches && speed>1. && GroundAt(g,p.x,p.y,p.z,s.trees)==Ground::Stone) Hold(band_schuif,.3*Part(speed,1.,12.),.9+.01*speed,5200.,.12);
    // The little steam engine: four puffs in every turn of its wheels, hard when it pulls.
    if(!std::strcmp(type.id,"Treintje")) {
        Hold(stoom,(.1+.08*g.motion.throttle)*wake,1.1,7000.,.1);
        const double before=rolled; rolled+=speed*dt/std::max(1.15,speed/4.6);     // in puffs: never more than four or five a second, or it purrs like a cat
        if(int(before)!=int(rolled)) One(spoor_puf,(.2+.34*g.motion.throttle)*(int(rolled)%4==0?1.15:.9),{Some(1.18,1.26)+.006*speed,0.,Bus::Near,9000.,.24,0.,0.});
    }
}

// ---------------------------------------------------------------- the wheels, the wind and the water

void Ears::Wheels(const Game& g,const Scene& s,double dt)
{
    const Pose& p=g.Player();
    const auto& m=g.motion;
    const double speed=std::abs(p.speed), still=1.-s.gone;
    if(g.active==Foot) {
        if(g.airborne && (g.skydive || g.chute)) Hold(wind_rit,still*(g.skydive?.75:.3),g.skydive?1.15:.85,g.skydive?9000.:3200.,.02);
        else if(g.Sliding() && speed>1.) {}
        return;
    }
    const Kind kind=g.KindOf(g.active);
    const Model& type=g.Ride();
    const double tyres=own>=0?Ritten[own].tyres:1.;
    const bool wheels=kind==Kind::Car && tyres>0. && std::strcmp(type.id,"Arrenslee");
    // The wind past his ears: a breath at first, a rush at the end. High tones come with the speed.
    const double from=kind==Kind::Boat?9.:kind==Kind::Car?14.:18., rush=Part(speed,from,from+62.);
    Hold(wind_rit,still*(1.-.35*cabin)*(kind==Kind::Plane || kind==Kind::Heli?.4:.34)*std::pow(rush,1.2),.82+.0045*speed,(1100.+95.*speed)*(1.-.55*cabin),.02);
    if(wheels && !g.airborne) {
        const double roll=Part(speed,.6,38.), pitch=.72+.0095*speed, big=type.length>6.?.8:1.;
        const Ground under=GroundAt(g,p.x,p.y,p.z,s.trees);
        const bool over=p.z>Surface(p.x,p.y)+.12;
        const double wet=g.weather.wet*(shut>.6?0.:1.);
        if(under==Ground::Stone || over) {
            Hold(band_rol,.3*tyres*std::pow(roll,.8),pitch*big,2200.+150.*speed,.1);
            Hold(band_nat,.42*wet*std::min(1.,tyres+.2)*Part(speed,3.,30.),.85+.006*speed,16000.,.05);
        } else {
            // Through a ford: water that is thrown aside.
            const bool ford=under==Ground::Water;
            const int which=ford?band_nat:under==Ground::Snow?band_sneeuw:under==Ground::Sand?band_zand:under==Ground::Mud?band_modder:under==Ground::Gravel?band_grind:band_gras;
            Hold(which,(ford?.75:.5*std::min(1.2,tyres+.15))*std::pow(roll,ford?.5:.7),.7+.011*speed,3000.+220.*speed,.08);
        }
        // Rubber sings on a road; on anything loose it scrapes and throws.
        const double slide=Clip((m.skid-.18)*1.7,0.,1.), firm=under==Ground::Stone?1.-.75*wet:0.;
        if(!OnIce(p.x,p.y,p.z)) Hold(band_piep,.42*std::min(1.,tyres*1.2)*slide*firm*Part(speed,2.,9.),(.9+.003*speed)*big,8500.,.22);
        Hold(band_schuif,.5*slide*(1.-firm)*Part(speed,1.5,9.),.85+.006*speed,9000.,.12);
    }
    if(kind==Kind::Car || kind==Kind::Plane) {
        // Down after a jump: the springs, all the way in.
        if(g.airborne) { air+=dt; fell=std::min(fell,p.vz); }
        else if(wasAir) {
            const double hard=Part(-fell,1.5,15.);
            const int down=own>=0?Ritten[own].lands:-1;
            if(air>(down>=0?.08:.16) && down>=0) One(down,.22+.4*hard,{Some(.94,1.07),0.,Bus::Near,16000.,.3,0.,.2*hard});
            else if(air>.16 && (own<0 || tyres>0.)) {
                One(veer,.28+.5*hard,{Some(.92,1.06)*(type.length>6.?.76:type.length<3.?1.25:1.),0.,Bus::Near,20000.,.3,0.,.3*hard});
            }
            air=0.; fell=0.;
        }
        wasAir=g.airborne;
    }
    if(kind==Kind::Boat) {
        const bool deep=g.Submerged();
        Hold(boeg,deep?0.:.5*std::pow(Part(speed,.8,24.),.7),.75+.013*speed,2500.+260.*speed,.05);
        Hold(bubbels,deep?.24:0.,.9,6000.,.2);
        // The hull comes down on a wave.
        const double up=(p.z-lastRise)/dt; lastRise=p.z;
        const double hit=up-heaveWas; heaveWas+=(up-heaveWas)*(1.-std::exp(-dt*22.));
        spat-=dt;
        if(!deep && spat<=0. && std::abs(hit)>1.1 && speed>7.) { One(romp_klap,(type.length<4.?.6:1.)*(.16+.3*Part(std::abs(hit),1.,4.)),{Some(.75,.95)*(type.length>10.?.7:1.),Some(-.2,.2),Bus::Near,9000.,.2,0.,0.}); spat=.35; }
    }
}

// ---------------------------------------------------------------- the others on the road and in the air

void Ears::Traffic(const Scene& s,double dt)
{
    (void)dt;
    for(int k=1;k<3;k++) {
        const Scene::Passer& q=k==1?s.car:s.plane;
        klank::Rev r;
        if(q.on && engine[size_t(q.voice)]>=0) {
            const Range range=Ranges[q.voice];
            const double near=k==1?9.:70., close=1./(1.+(q.away/near)*(q.away/near));
            // It comes higher and goes lower.
            const double bend=340./std::max(200.,340.-Clip(q.closing,-70.,70.));
            const double gear=k==1?.24+.42*std::fmod(q.speed/11.,1.):.55+.3*Part(q.speed,20.,90.);
            r.engine=engine[size_t(q.voice)]; r.gain=float((k==1?.55:.62)*close*(1.-s.gone)); r.rpm=float((range.idle+(range.top-range.idle)*gear)*bend); r.load=k==1?.45f:.8f;
            r.pan=float(.9*Clip(q.side,-1.,1.)); r.cut=float(Clip(14000./(1.+q.away/(k==1?22.:140.)),600.,14000.)); r.send=float(.2+.5*(1.-close));
            if(r.gain<.004f) { r.gain=0.f; r.engine=-1; }
        }
        mixer->Motor(k,r);
    }
}

// ---------------------------------------------------------------- walls: how the place answers

void Ears::Walls(const Game& g,const Scene& s,double dt)
{
    const Pose& p=g.Player();
    // On the ship at sea he is told where he is in the world; her walls and ceilings stand where she lies at her quay (IslandReis.h).
    Pose berth=p;
#if __has_include("IslandReis.h")
    if(g.voyage.Away() && !g.aboard && p.z>1. && g.voyage.Hits(p.x,p.y,1.)) g.voyage.In(berth.x,berth.y,berth.z);
#endif
    // One look a frame, in sixteen directions by turns: how far is it to a wall.
    const double a=(ray*7%16)*Half/8., cx=std::cos(a), cy=std::sin(a);
    double far=30.;
    for(double d=1.2+.4*(g.active==Foot?0.:g.Ride().length);d<26.;d*=1.45) if(g.Obstructed(berth.x+cx*d,berth.y+cy*d,berth.z+1.2,.25,.4)) { far=d; break; }
    ring[ray*7%16]=far; ray=(ray+1)%16;
    if(ray%4==0) { const double top=g.Roof(berth.x,berth.y,berth.z+.4); roof+=(std::min(60.,top-berth.z)-roof)*.6; }
    double closed=0., mean=0., nearest=30.;
    for(double d:ring) { closed+=d<25.?1.:0.; mean+=std::min(d,25.)/16.; if(d>0.) nearest=std::min(nearest,d); }
    closed/=16.;
    const bool covered=roof<24.;
    const double aim=covered?Part(closed,.3,.75)*(p.z<7.?1.-.85*Stadion::Mouth(p.x,p.y):1.):0.;      // in the tunnel of the stadium the noise swells with every step
    shut+=(aim-shut)*(1.-std::exp(-dt*3.));
    hall+=(Part(roof,3.,14.)-hall)*(1.-std::exp(-dt*3.));
    shell=(own>=0 && g.rail.aboard<0?Ritten[own].roof:Closed(g))?1.:0.;
    cabin+=(shell*Clip(s.inside,0.,1.)-cabin)*(1.-std::exp(-dt*8.));
    klank::Room r;
    const bool under=InTunnel(p.x,p.y,p.z+1.);
    if(!under) cave=covered && p.z<Surface(p.x,p.y)-2.5; else if(ray%8==3) cave=Cavern(p.x,p.y);
    const bool tunnel=under && !cave;
    // Where the river runs, and on which side.
    if(ray%8==5) {
        const double v=River(p.x,p.y); brookAim=0.;
        if(v<8.9) {
            // How wide it is, how far off, and how steep: a stream babbles, a torrent roars and is heard twice as far.
            const double ex=v-River(p.x+3.,p.y), ey=v-River(p.x,p.y+3.), size=std::hypot(ex,ey);
            const double wide=size>.02?Clip(3./size,1.5,40.):6., gap=std::max(0.,v-1.)*wide, nx=size>1.e-6?ex/size:0., ny=size>1.e-6?ey/size:0.;
            const double mx=p.x+nx*v*wide, my=p.y+ny*v*wide;
            torrentAim=Part(std::abs(Surface(mx-ny*25.,my+nx*25.)-Surface(mx+ny*25.,my-nx*25.))/50.,.02,.13);
            const double away=std::hypot(gap,std::max(0.,p.z-Surface(p.x,p.y))), reach=9.+3.*std::sqrt(wide)+24.*torrentAim;
            brookAim=Part(8.9-v,0.,2.)/(1.+(away/reach)*(away/reach));
            brookPan=.8*Clip(v-1.,0.,1.)*(ny*std::cos(yaw)-nx*std::sin(yaw));
        }
    }
    brook+=(brookAim-brook)*(1.-std::exp(-dt*2.)); torrent+=(torrentAim-torrent)*(1.-std::exp(-dt*.9));
    // The land round him: a few spots of ground a frame.
    if(!under && !cave) { rondom.ground=Surface; rondom.kinds=kinds; rondom.Feel(p.x,p.y,p.z,dt); }
    const Lie& lie=rondom.now;
    if(g.werf.aarde.Inside()) { r.wet=.5f; r.seconds=2.9f; r.dull=3000.f; r.slap=.3f; r.slapTime=.032f; r.worldCut=420.f; r.worldGain=.1f; }      // right through the earth: a deep warm shaft, and nothing of the sea
    else if(s.under) { r.wet=.3f; r.seconds=1.6f; r.dull=700.f; r.nearCut=900.f; r.worldCut=420.f; r.worldGain=.8f; }
    else if(g.Submerged()) { r.wet=.24f; r.seconds=1.1f; r.dull=1200.f; r.worldCut=500.f; r.worldGain=.5f; }
    else if(tunnel) { r.wet=.62f; r.seconds=2.3f; r.dull=3400.f; r.slap=.4f; r.slapTime=.021f; r.worldCut=1500.f; r.worldGain=.4f; }
    else if(cave) { r.wet=.5f; r.seconds=2.7f; r.dull=2600.f; r.slap=.22f; r.slapTime=.034f; r.worldCut=700.f; r.worldGain=.3f; }
    else {
        // A gorge and a mountain face answer after as long as the sound is on its way there and back. On a top nothing answers.
        const double wood=s.trees, tight=Part(closed,.25,.8), near=1.-Part(p.z-Surface(p.x,p.y),30.,160.);
        const double gorge=lie.gorge*near, call=std::max({.4*gorge,.32*lie.face*near,.12*Part(p.z,90.,260.)*(1.-lie.top)})*(1.-.7*wood);
        // A room: small and soft, or high like a hall. The world outside comes through the walls.
        const double inWet=.14+.34*hall, inTime=.38+1.9*hall*hall+.02*mean;
        // Outside: a street answers from its walls, a wood is full of soft echoes, a mountain calls back once.
        const double outWet=.05+.1*wood+.13*tight+.13*gorge, outTime=.55+.5*wood+.7*tight+1.1*gorge;
        const auto mix=[&](double out,double in) { return float(out+(in-out)*shut); };
        r.wet=mix(outWet,inWet); r.seconds=mix(outTime,inTime); r.dull=mix(3800.-1200.*wood,3000.+1800.*hall);
        r.slap=mix(covered?.42:std::max(.3*tight,.2*gorge),.1+.12*hall); r.slapTime=float(tight<.2 && !covered && gorge>.2?Clip(2.*lie.wall/340.,.05,.3):Clip(2.*std::min(mean,nearest*2.)/340.,.006,.12));
        r.echo=mix(call,0.); r.echoTime=float(lie.wall<299.?Clip(std::round(2.*lie.wall/34.)*.1,.2,1.25):.95);
        r.worldCut=mix(20000.,1100.+1500.*hall); r.worldGain=mix(1.,.34+.25*hall);
        // Fresh snow swallows every echo, and the high tones of what is far off.
        const double hush=std::max(g.weather.white,Snowfield(p.x,p.y,p.z))*(1.-shut)*(covered?.3:1.);
        r.wet*=float(1.-.6*hush); r.seconds*=float(1.-.4*hush); r.slap*=float(1.-.6*hush); r.echo*=float(1.-.35*hush);
        r.worldCut=std::min(r.worldCut,float(20000.*std::pow(.3,hush))); r.worldGain*=float(1.-.2*hush);
    }
    // Behind the windows: the world duller and further off, the answers of the street short.
    if(cabin>.01 && !s.under) {
        r.worldCut=float(r.worldCut+(std::min(1900.f,r.worldCut)-r.worldCut)*std::sqrt(cabin)); r.worldGain*=float(1.-.42*cabin);
        r.wet*=float(1.-.55*cabin); r.slap*=float(1.-.5*cabin); r.echo*=float(1.-cabin);
    }
    const auto off=[](float a0,float b0,float by) { return std::abs(a0-b0)>by; };
    if(off(r.wet,room.wet,.012f) || off(r.seconds,room.seconds,.06f) || off(r.dull,room.dull,150.f) || off(r.slap,room.slap,.03f) || off(r.slapTime,room.slapTime,.004f) ||
       off(r.echo,room.echo,.03f) || (r.echo>.03f && off(r.echoTime,room.echoTime,.05f)) || off(r.worldGain,room.worldGain,.03f) || off(r.worldCut,room.worldCut,.06f*room.worldCut) || off(r.nearCut,room.nearCut,200.f)) { room=r; mixer->Place(r); }
}

// ---------------------------------------------------------------- the place round him

void Ears::Around(const Game& g,const Scene& s,double dt)
{
    (void)dt;
    const Pose& p=g.Player();
    const Weather& w=g.weather;
    if(s.under || s.gone>.98 || g.werf.aarde.Inside()) {
        // Under water the sea has its own places: snapping shrimps on a reef, ice that groans overhead in the north.
        if(s.under) {
            double ice=0., reef=0.;
#ifdef KLANK_LANDS
            // What the bottom is made of there; it glides, so that a border on the map is no border to the ear.
            const shape::Seabed floor=shape::SeabedAt(p.x,p.y); const double k=1.-std::exp(-dt*.8), shallow=Part(Surface(p.x,p.y),-34.,-12.);
            icy+=((floor==shape::Seabed::Ice?1.:0.)-icy)*k; reefy+=((floor==shape::Seabed::Reef?shallow:floor==shape::Seabed::White?.6*shallow:0.)-reefy)*k; ice=icy; reef=reefy;
#endif
            Hold(bed_diep,.6*(1.-.6*std::max(ice,reef)),1.,20000.,.1,0.,Bus::Near,true); Hold(bed_rif,.5*reef,1.,20000.,.1,0.,Bus::Near,true); Hold(bed_onderijs,.5*ice,1.,20000.,.2,0.,Bus::Near,true);
        }
        return;
    }
    const double x=p.x, y=p.y, land=Surface(x,y), here=1.-s.gone;
    const double day=w.Daylight(), dark=w.Night(), dry=1.-std::min(1.,w.rain*3.);
    const double city=std::max(s.city,Part(1.-From(x,y,AtTown)/330.,0.,.6)), sand=std::max(Strand(x,y),0.);
    // What kind of country lies about him. Without a map of it only the desert is known, and everywhere else it is home.
    const Lie& lie=rondom.now;
    const bool mapped=rondom.kinds!=nullptr;
    const double solid=std::max(.2,1.-double(lie.country[soort::Sea]));
    const auto of=[&](int land_) { return mapped?Clip(lie.country[size_t(land_)]/solid,0.,1.):0.; };
    double garden=mapped?0.:1.; if(mapped) for(int k=1;k<soort::Count;k++) garden+=of(k)*Natures()[size_t(k)].home;
    garden=Clip(garden,0.,1.);
    const double desert=(mapped?of(soort::Desert):Desert(x,y))*(1.-city);
    const double white=std::max(w.white,Snowfield(x,y,p.z)), high=Part(p.z,170.,330.), low=Clip(1.5-(p.z-std::max(0.,land))/70.,0.,1.);
    // The water: how far its edge is, what it breaks on, and how far it reaches. Round a lake or in a fjord it only laps; at the open sea there is surf.
    const double edge=lie.water<1.e8?std::hypot(lie.water,std::max(0.,p.z-2.)):1.e9, swell=Part(lie.wide,150.,900.), cliff=Part(lie.edge,2.7,6.2), beach=1.-Part(lie.edge,.9,2.3);
    const auto by=[&](double reach) { return 1./(1.+(edge/reach)*(edge/reach)); };
    const double cold=std::max(Clip(w.white,0.,1.),w.winter?.7:0.);
    const double sea=std::max({sand,s.shore,by(60.),lie.afloat?1.:0.}), trees=s.trees*(1.-.35*white), ground=1.-Part(p.z-std::max(0.,land),12.,70.);
    const double wild=(1.-city)*(1.-desert)*(1.-high)*(1.-white)*garden;
    const double farm=Clip(1.3-From(x,y,AtFarm)/300.,0.,1.), harbour=std::max({Clip(1.3-From(x,y,AtPier)/190.,0.,1.),Clip(1.3-From(x,y,AtPort)/260.,0.,1.),NewEast?.8*Clip(1.3-std::min(From(x,y,AtQuay),From(x,y,AtQuay2))/170.,0.,1.):0.});
    // The station, and the market of the new city: people who talk and walk.
    static const std::vector<Point> halts=[] { std::vector<Point> h; for(const auto& one:Stations()) { const RailPoint at=RailAt(one.at-30.); h.push_back({at.x,at.y}); } return h; }();
    double halt=0.; for(const Point& one:halts) halt=std::max(halt,Clip(1.25-Away(x,y,one.x,one.y)/70.,0.,1.));
    const double station=std::max(halt,NewCity?.8*Clip(1.25-From(x,y,AtMarket)/70.,0.,1.)*day*dry:0.);
    // The faster he goes the less he hears of it.
    const double ears=Clip(1.35-std::abs(p.speed)*.045,.0,1.)*(g.active==Foot?1.:.75+.4*settle)*here, gust=.6+.4*std::sin(clock*.31)*std::sin(clock*.117+2.);
    const auto bed=[&](int key,double gain,double rate=1.,double cut=20000.) { Hold(key,gain*here,rate,cut,.03,0.,Bus::World,true); };
    bed(bed_bos,.34*trees*wild*day*dry*low*ears);
    // High up and in the north stand pines: they hush where leaves rustle.
    const double pine=mapped?Clip(of(soort::Pine)+of(soort::Snow)+of(soort::Tundra)+.6*of(soort::Giants),0.,1.):std::max(Part(p.z,60.,150.),Snowfield(x,y,p.z)), breeze=(.1+.42*w.wind)*gust*low*ears*(1.-.5*white);
    bed(blad_wind,breeze*std::max(trees*(1.-pine)*(1.-of(soort::Palms)-of(soort::Savanna)),.25*wild),.85+.3*w.wind);
    bed(bed_naald,1.15*breeze*trees*pine,.88+.24*w.wind);
    // The crickets of a hot afternoon.
    bed(bed_cicade,.2*(1.-cold)*day*dry*Part(w.hour,10.5,12.)*(1.-Part(w.hour,17.5,19.))*std::max({.5*desert,of(soort::Savanna),.4*trees*wild*(1.-pine)})*low*ears);
    bed(bed_weide,.26*wild*(1.-trees)*day*dry*(1.-sea)*low*ears);
    bed(bed_woestijn,(.16+.3*w.wind)*desert*low*std::max(.4,ears),.8+.3*w.wind*gust);
    bed(bed_berg,(.2+.4*w.wind)*std::max(high,.4*white*(1.-city))*(1.-.7*lie.top*ground)*(1.-.5*of(soort::Tundra))*std::max(.35,ears)*here,.8+.25*gust);
    // On a top the wind comes from everywhere; between two walls it only hums.
    bed(bed_top,(.13+.42*w.wind)*lie.top*ground*std::max(.4,ears),.88+.2*w.wind+.05*gust);
    bed(kloof,(.14+.2*w.wind)*lie.gorge*ground*std::max(.4,ears),.95+.1*gust);
    const double sees=.35+.65*ears, dull=Clip(15000./(1.+edge/80.),1200.,15000.);
    bed(bed_strand,.42*std::max(by(48.)*beach*(.22+.78*swell),lie.afloat?.3*swell:0.)*sees,1.,dull);
    bed(bed_rots,.44*by(75.)*cliff*(.15+.85*swell)*sees,1.,dull);
    bed(bed_oever,.34*std::max(by(20.)*(1.-.85*swell*std::max(beach,cliff)),lie.afloat?.5:0.)*ears,1.);
    bed(bed_haven,.3*harbour*low*ears);
    // An evening in a town by the water: terraces, glasses, small waves against the boats.
    const double evening=Part(w.hour,17.,18.5)*(1.-Part(w.hour,22.3,23.8));
    bed(bed_avond,.36*evening*dry*by(90.)*std::max(city,.8*harbour)*(1.-.6*white)*low*ears);
    // A park, a square with a fountain, the mill: there the city steps back.
    double calm=0.;
    if constexpr(NewCity) for(const auto& [place,wide]:{std::pair{AtPark,75.},{AtMarket,60.},{AtMill,70.},{AtChurch,80.},{NewEast?AtFountain:AtPark,55.},{NewEast?AtPark2:AtPark,75.}})
        calm=std::max(calm,Clip(1.4-From(x,y,place)/wide,0.,1.));
    // The old city has streets to stroll in, the new one wide avenues between glass; both hum from afar.
    const City now=Town(x,y);
    const double street=now.stroll, over=Clip(1.4-(p.z-std::max(0.,land))/150.,0.,1.)*(.4+.6*ears);
    bed(bed_stad,.4*(1.-.55*calm)*(1.-.45*street)*city*day*over);
    bed(bed_stad_nacht,.36*(1.-.4*calm)*(1.-.75*street)*city*(1.-day)*over);
    bed(bed_oude_nacht,.42*street*city*(1.-day)*(.3+.7*dry)*low*(.3+.7*ears));                       // a fountain and a courtyard: the old one
    bed(bed_winkelstraat,.34*city*street*day*dry*(1.-.4*calm)*low*ears);
    bed(bed_nacht,.34*dark*dry*std::max(wild,.2*city*street*(1.-white)*(1.-cold))*low*ears);        // the meadows, and the gardens behind the lanes of the old town
    bed(bed_nieuwestad,.36*city*now.wide*(.4+.6*day)*(1.-.4*calm)*over);
    bed(bed_station,.34*station*ears*(.4+.6*day));
    bed(bed_boerderij,.34*farm*day*dry*low*ears);
    // Inside: the room itself, and the rain on the roof.
    Hold(bed_kamer,.12*shut*(cave?0.:1.)*here,1.-.2*hall,20000.,.15,0.,Bus::Near,true);
    Hold(bed_grot,cave?.4*here:0.,1.,20000.,.3,0.,Bus::Near,true);
    // Tin over his head patters bright and close, the tiles of a house are far up and dull, a big van booms a little.
    const double tin=shell*(1.-shut)*(.35+.65*cabin), tiles=shut*(1.-hall*.4), big=g.active==Foot?1.:Part(g.Ride().length,3.,9.);
    if(const double drum=.42*Part(w.rain,.1,.8)*(1.-.95*white)*here;tin>tiles) Hold(regen_dak,tin*drum,1.22-.34*big,12000.-6000.*big,.06,0.,Bus::Near,true);
    else Hold(regen_dak,tiles*drum,.84-.1*hall,4200.,.1+.25*hall,0.,Bus::Near,true);

    // Rain on whatever is there: on leaves, on water, on the cloth of a stall or a boat. Under snow nothing patters.
    const double wet=Part(w.rain,.08,.7)*(1.-white)*here, outdoors=1.-shut;
    bed(regen_blad,.4*wet*trees*low*outdoors*std::max(.35,ears));
    bed(regen_water,.34*wet*std::max(lie.afloat?1.:0.,by(14.))*outdoors*std::max(.35,ears));
    Hold(regen_doek,.4*wet*(roof<9. && shell<.5?1.:0.)*outdoors,1.,9000.,.1,0.,Bus::Near,true);
    // At home: the clock in the hall, the fridge in the kitchen, the bubbles of the aquarium.
    if(const Point& home=Where(AtHome);Away(x,y,home.x,home.y)<34. && shut>.15) {
        const auto beside=[&](double px,double py,double reach) { const double d=Away(x,y,home.x+px,home.y+py)/reach; return shut/(1.+d*d*d); };
        const auto side=[&](double px,double py) { const double ox=home.x+px-x, oy=home.y+py-y; return .7*(oy*std::cos(yaw)-ox*std::sin(yaw))/std::max(2.,std::hypot(ox,oy)); };
        Hold(tik,.16*beside(0.,0.,5.5)*(1.-.35*day),1.,7000.,.2,side(0.,0.),Bus::Near); Hold(koel,.2*beside(-.6,-14.,4.),1.,5000.,.1,side(-.6,-14.),Bus::Near,true); Hold(aquarium,.26*beside(8.2,5.75,2.8),1.,9000.,.1,side(8.2,5.75),Bus::Near,true);
        if(dark>.5) Now(47,houtkraak,34.,40.,.2,3.,9.,3.,shut);
    }
    // The cruise ship hums under his feet, deeper in the ship and when she sails; on deck the bow wave and the wind of her speed go along.
#if __has_include("IslandReis.h")
    if(const double pace=g.voyage.Away()?Part(g.voyage.speed,1.,30.):0.;p.z>1. && g.voyage.Hits(x,y,1.)) {
        Hold(bed_schip,(.1+.24*shut)*(1.+.5*pace),1.+.14*pace,6000.,.1,0.,Bus::Near,true);
        if(pace>0. && g.active==Foot) { Hold(boeg,.3*std::pow(pace,.7)*(1.-shut)*Clip(1.4-p.z/40.,.35,1.)*here,.62+.2*pace,3200.,.08,0.,Bus::World); Hold(wind_rit,.24*pace*(1.-shut)*here,.86,2400.,.02); }
    }
#else
    if(std::abs(x-LinerX)<40. && std::abs(y-LinerY)<190. && p.z>1.) Hold(bed_schip,.1+.24*shut,1.,6000.,.1,0.,Bus::Near,true);
#endif

    // What stands or runs in one place.
    const auto towards=[&](Place place) { const Point& to=Where(place); return ((to.y-y)*std::cos(yaw)-(to.x-x)*std::sin(yaw))/std::max(6.,From(x,y,place)); };
    const double jet=NewEast?Clip(1.2-From(x,y,AtFountain)/55.,0.,1.):0.;      // the star fountain of the east
#if __has_include("IslandShape.h")
    // The hot springs bubble: the nearest of them.
    static const std::vector<Point> springs=[] {
        std::vector<Point> v;
#if __has_include("IslandZuidHart.h")
        for(const auto& found:zuid::Wonders()) if(found.what==zuid::Find::Pool) v.push_back({found.x,found.y});
#endif
        return v; }();
    { double away=1.e9; Point one{}; for(const Point& q:springs) if(const double d=Away(x,y,q.x,q.y);d<away) { away=d; one=q; }
      if(const double warm=Clip(1.2-away/75.,0.,1.); warm>0.) Hold(bubbels,.34*warm*warm*(1.-shut)*std::max(.35,ears)*here,.8,3200.,.06,.6*((one.y-y)*std::cos(yaw)-(one.x-x)*std::sin(yaw))/std::max(6.,away),Bus::World,true); }
#endif
    // A torrent in the mountains, a waterfall and the volcano, each from its own side; far off only their low voice is left.
    Hold(rivier,.5*brook*torrent*(1.-shut)*std::max(.35,ears)*here,.94+.1*torrent,20000.,.07,brookPan,Bus::World,true);
    if(const double fx=Where(AtFall).x-x, fy=Where(AtFall).y-y, far=std::hypot(fx,fy);far<900.) {
        const double side=.8*(fy*std::cos(yaw)-fx*std::sin(yaw))/std::max(12.,far), open=(1.-.7*shut)*here;
        Hold(waterval,.62/(1.+far*far/2000.)*std::max(.45,ears)*open,1.,Clip(18000./(1.+far/70.),900.,18000.),.12,side,Bus::World,true);
        Hold(waterval_ver,.4/(1.+far*far/36000.)*std::max(.3,ears)*open*Part(900.-far,0.,300.),1.,20000.,.1,.7*side,Bus::World,true);
    }
    if(const Peak& top=Crater();std::hypot(top.x-x,top.y-y)<2200.) {
        const double fx=top.x-x, fy=top.y-y, flat=std::hypot(fx,fy), far=std::hypot(flat,top.z-p.z), side=.8*(fy*std::cos(yaw)-fx*std::sin(yaw))/std::max(30.,flat);
        Hold(volcano_rumble,(.5/(1.+far*far/52000.)+.035*Part(2200.-far,0.,1200.)*ears)*(1.-.5*shut)*here,1.,20000.,.08,side,Bus::World,true);
        Hold(stoom,.3/(1.+far*far/8100.)*Part(420.-far,0.,200.)*(1.-shut)*std::max(.4,ears)*here,.95+.08*gust,20000.,.1,side,Bus::World,true);
        Hold(lava,.4/(1.+far*far/3600.)*Part(300.-far,0.,150.)*(1.-shut)*std::max(.4,ears)*here,.85,20000.,.12,side,Bus::World,true);
    }
    if(jet>brook) Hold(beek,.5*jet*jet*(1.-shut)*std::max(.35,ears)*here,1.28,20000.,.1,.7*towards(AtFountain),Bus::World,true);
    else Hold(beek,.36*brook*(1.-.75*torrent)*(1.-shut)*std::max(.35,ears)*here,.96+.05*std::sin(clock*.2),20000.,.05,brookPan,Bus::World,true);
    if constexpr(NewCity) {
        const Place park=NewEast && From(x,y,AtPark2)<From(x,y,AtPark)?AtPark2:AtPark;
        const double mill=From(x,y,AtMill);
        if(mill<160.) Hold(molen,.8/(1.+mill*mill/900.)*std::max(.4,ears)*(1.-shut)*here,.75+.5*w.wind,Clip(16000./(1.+mill/50.),900.,16000.),.12,.8*towards(AtMill),Bus::World);
        // Children in the park, by day.
        Hold(bed_speeltuin,.55*Clip(1.3-From(x,y,park)/75.,0.,1.)*day*dry*ears*(w.hour>8.5 && w.hour<18.5?1.:0.),1.,7000.,.12,.4*towards(park),Bus::World,true);
        // The church strikes the hour: nine, twelve, three and six. He can count along.
        const int full=int(w.hour);
        if(full!=struck) { if(struck>=0 && (full==9 || full==12 || full==15 || full==18)) { strokes=(full-1)%12+1; strokeAt=clock; } struck=full; }
        if(strokes>0 && clock>=strokeAt) {
            const double far=From(x,y,AtChurch); strokes--; strokeAt=clock+1.9;
            if(far<650.) One(kerk,.62/(1.+far*far/52000.),{1.,.8*towards(AtChurch),Bus::World,Clip(9000./(1.+far/160.),900.,9000.),std::min(.8,.3+far/500.),0.,0.});
        }
    }
    // And everything that calls now and then, from somewhere.
    struct Caller { int key; double every,spread,gain,close,away,high,chance; int times; double pause; bool shore=false; };
    const double birds=day*dry*wild*low, quiet=shut>.7?0.:ears;
    const double hour=w.hour, dawn=hour>4.5 && hour<9.5?1.6:1., park=city*day*dry;
    // Cold keeps the songbirds quiet; some only come then. In the heat of the day the crickets in the trees sing instead.
    const double song=birds*(1.-.8*cold);
    const double meadow=wild*(1.-trees)*(1.-sea), water=by(45.)*(1.-swell), dusk=(1.-cold)*dry*std::max(dark,evening);
    const Caller all[]={
        {specht,13.,15.,.5,18.,70.,7.,birds*trees,2,1.7},          {merel,9.,10.,.42,10.,45.,6.,song*std::max(trees,.4)*dawn,1,0.},
        {vink,8.,9.,.36,8.,40.,6.,song*std::max(.5,trees),2,2.6}, {koekoek,34.,30.,.42,60.,170.,8.,song*trees,2,1.9},
        {duif,17.,16.,.32,14.,60.,8.,(birds*.6+park*.8)*(1.-.4*trees),1,0.}, {kraai,24.,24.,.34,30.,120.,15.,(birds+.4*high)*(1.-.5*city),2,1.1},
        {leeuwerik,15.,14.,.32,30.,90.,30.,song*(1.-trees)*(1.-sea),1,0.},  {roofvogel,44.,40.,.34,60.,160.,45.,(birds*.5+high+desert)*day*dry,1,0.},
        {uil,21.,22.,.42,30.,110.,7.,dark*dry*wild*std::max(.3,trees)*low,2,3.1}, {kikker,7.,8.,.32,8.,35.,0.,(1.-cold)*dark*dry*low*std::max(Part(1.-land/6.,0.,1.)*wild,water),3,.7},
        {krekel,6.,8.,.25,5.,18.,0.,(1.-cold)*std::max(dark,.35*day)*dry*(wild*(1.-trees)+desert)*low,1,0.}, {bij,16.,16.,.3,2.,7.,1.,song*(1.-trees)*(g.active==Foot?1.:0.),1,0.},
        {meeuw,8.,10.,.4,16.,80.,12.,std::max(sea,harbour)*(.3+.7*day)*low,2,.9}, {golf,6.5,3.5,.44,12.,34.,0.,beach*by(55.)*(.2+.8*swell),1,0.,true},
        {golf_rots,8.,6.,.5,20.,60.,0.,cliff*by(90.)*swell*(.6+.5*w.wind),1,0.,true}, {meeuw_klif,14.,16.,.36,30.,90.,20.,Part(lie.edge,4.5,10.)*by(130.)*(.25+.75*day)*(1.-.6*w.rain),1,0.,true},
        {ritsel,9.,10.,.34,3.,12.,0.,wild*low*(g.active==Foot?1.:0.),1,0.}, {tak,23.,22.,.36,8.,30.,2.,trees*wild*low,1,0.},
        {steentje,17.,16.,.36,8.,30.,4.,high+.6*(cave?1.:0.),1,0.},
        {tram,38.,34.,.42,60.,190.,0.,city*(.4+.6*day),1,0.},      {fietsbel,15.,17.,.34,7.,32.,0.,park,1,0.},
        {toeter_ver,29.,30.,.3,60.,180.,0.,city*(.35+.65*day),1,0.}, {klok_ver,95.,60.,.34,120.,320.,20.,std::max(city,.25*wild)*(.3+.7*day),1,0.},
        {hond_ver,36.,36.,.34,40.,140.,0.,std::max(city,.8*farm)*dry,2,.6}, {kat_ver,60.,60.,.26,8.,30.,0.,city*std::max(dark,.3),1,0.},
        {kinderen_ver,31.,28.,.34,40.,110.,0.,park*(hour>8. && hour<19.?1.:0.),1,0.}, {vlag,11.,12.,.32,8.,26.,8.,std::max(harbour,.4*city)*Part(w.wind,.3,.7),1,0.},
        {hoorn_ver,64.,50.,.44,260.,600.,5.,std::max(harbour,.5*sea),1,0.}, {boei,15.,14.,.36,50.,160.,0.,std::max(harbour,.6*(land<-.3?1.:0.)),2,2.7},
        {kraan,27.,24.,.32,60.,160.,20.,harbour*day,1,0.},           {koe_ver,26.,26.,.4,40.,150.,0.,std::max(farm,.35*wild*(1.-trees)*(1.-sea))*day,1,0.},
        {schaap_ver,33.,30.,.36,30.,120.,0.,std::max(farm,.3*wild*(1.-trees)*(1.-sea))*day,2,1.4}, {eend,24.,24.,.34,10.,50.,0.,wild*day*Part(1.-land/5.,0.,1.),2,.5},
        {druppel,1.5,1.9,.42,2.,12.,3.,cave?1.:.5*Part(w.wet,.3,.8)*(1.-w.rain)*trees,1,0.}, {vlieger,70.,70.,.3,300.,700.,250.,(1.-shut)*day,1,0.},
        {mast,9.,10.,.34,8.,36.,6.,harbour*Part(w.wind,.12,.5),2,1.6},
        {gans,75.,60.,.4,90.,220.,60.,cold*(1.-shut)*std::max(day,.4)*(1.-high),1,0.}, {zwaluw,14.,14.,.34,15.,50.,22.,(1.-cold)*dry*std::max(city,.5*farm)*Part(hour,15.,17.5)*(1.-Part(hour,20.5,21.8)),1,0.},
        {roodborst,16.,15.,.36,8.,30.,4.,cold*day*std::max(trees,.4*wild)*low,1,0.}, {raaf,26.,24.,.38,40.,140.,24.,std::max(high*(1.-lie.top*.5),.6*cold*wild)*day,1,0.},
        {nachtegaal,19.,16.,.36,18.,60.,5.,(1.-cold)*dark*dry*std::max(trees,.3*farm)*(1.-high)*low,1,0.}, {duiker,38.,36.,.42,120.,320.,0.,dusk*water*(1.-city)*(1.-harbour),1,0.},
        {koebel,17.,16.,.3,40.,150.,0.,(1.-cold)*day*meadow*Part(p.z,45.,90.)*(1.-Part(p.z,280.,340.)),1,0.}, {sneeuw_val,21.,20.,.42,6.,26.,5.,white*trees*low,1,0.},
        {ijs_zing,34.,30.,.4,60.,200.,0.,Part(white,.5,.9)*water*(1.-harbour),1,0.}, {winkelbel,24.,24.,.26,8.,30.,1.,street*park,1,0.},
        {accordeon_ver,52.,30.,.36,34.,70.,5.,g.active==Foot?street*city*dry*std::max(evening,dark):0.,1,0.},             // somebody plays behind an open window, two streets away
    };
    static_assert(sizeof(all)/sizeof(all[0])<=47);            // 47 is the wood of his house
    for(size_t i=0;i<sizeof(all)/sizeof(all[0]);i++) {
        const Caller& c=all[i];
        // What belongs to the shore comes from there.
        const double from=std::max(c.close,edge), upto=c.shore?from+c.close:c.away;
        Now(int(i),c.key,c.every,c.spread,c.gain*(c.shore?std::sqrt(c.close/from):1.),c.shore?from:c.close,upto,c.high,c.chance*(c.key==druppel || c.key==steentje?here:quiet),c.times,c.pause,c.shore?std::atan2(lie.sideY,lie.sideX):99.);
    }
    // ---- The regions: each has its own voice.
    const double warm=1.-cold, fog=std::max(w.mist>.25?1.:0.,.55*dark);
    const auto when=[&](When t) {
        switch(t) {
        case When::Day: return day*(.4+.6*dry); case When::Night: return dark*dry; case When::Evening: return evening*dry; case When::Summer: return warm*day*dry;
        case When::Winter: return cold; case When::Fog: return fog; case When::Windy: return Part(w.wind,.12,.45); default: return 1.; }
    };
    int slot=48;
    if(mapped) {
        const auto& natures=Natures();
        for(int k=1;k<soort::Count;k++) {
            const Nature& n=natures[size_t(k)]; const double here_=Part(of(k),.03,.6)*(1.-.85*city);
            // By day one voice, by night another; in the rain the animals keep quiet and the leaves are heard.
            if(here_>0.) { const double open=low*std::max(.3,ears)*(1.-.35*w.rain)*(1.-.5*white*(k==soort::Snow || k==soort::Tundra?0.:1.));
                if(n.day==n.night && n.day>=0) bed(n.day,(n.loud*day+n.dark*(1.-day))*here_*open); else { if(n.day>=0) bed(n.day,n.loud*here_*day*open); if(n.night>=0) bed(n.night,n.dark*here_*(1.-day)*open); } }
            for(const Call& call:n.calls) { if(here_>0.) Now(slot,call.key,call.every,call.every*.9,call.gain,call.close,call.away,call.high,here_*low*when(call.when)*quiet); slot++; }
        }
    }
    for(const Region& r:Regions()) {
        const double dx=std::max(0.,std::abs(x-r.x)-r.along), dy=y-r.y, there=Clip(1.35-std::hypot(dx,dy)/r.reach,0.,1.)*Clip(1.5-(p.z-std::max(0.,land))/90.,0.,1.);
        if(there>0. && r.bed>=0) bed(r.bed,r.loud*there*when(r.when)*(1.-(1.-r.late)*(1.-day))*std::max(.3,ears));
        for(const Call& call:r.calls) { if(there>0.) Now(slot,call.key,call.every,call.every*.9,call.gain,call.close,call.away,call.high,there*when(call.when)*quiet); slot++; }
    }
}

void Ears::Now(int slot,int key,double every,double spread,double gain,double close,double away,double high,double chance,int times,double pause,double aim)
{
    double& due=next[size_t(slot)];
    chance=Clip(chance,0.,1.6);
    if(due==0.) due=clock+every*Luck()+.5;
    if(chance<.06) { due=std::max(due,clock+.2*every*Luck()); return; }
    if(clock<due) return;
    due=clock+(every+spread*Luck())/std::max(.3,chance);
    if(!Has(key) || Luck()>chance+.35) return;
    const double a=aim<90.?aim+Some(-.6,.6):Luck()*2.*Half, d=close+(away-close)*Luck(), loud=gain*std::min(1.,.35+chance), tune=Some(.94,1.06);
    calls++;
    double wait=0.;
    for(int n=0;n<1+int(Luck()*times);n++) {
        // From its own place, as far off as it is: softer and duller with the distance, but these are chosen to be heard.
        const double up=high*(.5+Luck()), far=std::hypot(d,up), side=(std::sin(a)*std::cos(yaw)-std::cos(a)*std::sin(yaw));
        One(key,loud*std::sqrt(std::max(1.,close)/std::max({1.,close,d})),{tune*Some(.985,1.015),.85*side*std::min(1.,d/6.),Bus::World,Clip(17000./(1.+far/90.),900.,17000.),std::min(.9,.2+far/200.),std::min(2.4,far/340.)+wait,0.});
        wait+=pause*Some(.85,1.3);
    }
}
}
