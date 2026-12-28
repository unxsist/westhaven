// Where the rides of round six stand in the world (IslandWagensLots.inl): each at a place where it belongs, so that he comes across it.
// Without arguments: does every one still stand well, on this land, with these roads and walls? "zoek": looks for a good spot near every wish and
// prints the rows of IslandWagensLots.inl, in the order of the table of rides. After every change of the land: run it, and "zoek" if it complains.
#include "IslandAtlas.h"
#include "IslandBlokWereld.h"
#include "IslandCityPlan.h"
#include "IslandRace.h"
#include "IslandRail.h"
#include "IslandShape.h"
#include "IslandSim.h"
#include "IslandSites.h"
#include "IslandWagens.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
using namespace island;
namespace
{
constexpr double Tau2=6.283185307179586;
enum class On { Land, Water, Road, Blok };                // Road: beside a road, so that he sees it from there
struct Wish { const char* id; double x,y; On on; double yaw; const char* why; const char* place=nullptr; };       // yaw above 9: looks along the road. place: x and y count from this place in one of the towns (IslandCityPlaces.inl)
const Wish Wishes[]={
    {"Motor",at::VX(-556.),at::VY(17.),On::Land,0.,"where the game begins"},{"Skateboard",at::PX(-1352.),at::PY(20.),On::Land,0.,"the stunt park"},{"Badkuip",-768.,560.,On::Land,2.4,"in his own garden"},
    {"Bed",-776.,536.,On::Land,1.2,"in his own garden"},{"Sneeuwscooter",-930.,-2010.,On::Land,.4,"winter village"},{"Slee",-1080.,-2035.,On::Land,1.8,"winter village, on the slope"},
    {"Hovercraft",-2230.,-820.,On::Land,-1.57,"the edge of the mud flats"},{"Badeend",-420.,520.,On::Water,0.,"the harbour"},{"Dubbeldekker",-1890.,-620.,On::Land,0.,"the meadow behind the farm"},
    {"Tapijt",-1400.,3330.,On::Land,2.,"the castle"},{"Scooter",6.,8.,On::Land,.6,"in front of the pizza shop of the old city","pizza"},{"Bakfiets",10.,6.,On::Land,.4,"the market of the old city","oud/Markt"},
    {"Tandem",-1560.,-420.,On::Road,99.,"the flower fields"},{"Rolschaatsen",0.,0.,On::Land,0.,"the square at the cape: smooth stone by the sea","nieuw/Kaapplein"},{"Ballonquad",FairX+34.,FairY+30.,On::Land,1.,"the fair"},
    {"Dragster",3900.,-1560.,On::Land,1.57,"the paddock of the racetrack"},{"Zilverpijl",3925.,-1500.,On::Land,1.57,"the paddock of the racetrack"},{"Tuktuk",2350.,2190.,On::Road,99.,"the lagoon village"},
    {"Kampeerbus",2900.,840.,On::Road,99.,"the beach"},{"Treintje",FairX+44.,FairY-44.,On::Land,0.,"the gate of the fair"},{"Roadtrain",2560.,-1960.,On::Road,99.,"the red road by the gold town"},
    {"Mijntruck",2330.,-2110.,On::Land,.8,"the gold town"},{"Maaidorser",-1840.,-500.,On::Land,0.,"the fields of the farm"},{"Popcornwagen",at::SX(660.2),at::SY(-59.6),On::Land,3.14,"the stadium"},
    {"Hotdogwagen",12.,8.,On::Land,0.,"the square of the new city","nieuw/plein"},{"Bank",0.,0.,On::Land,2.2,"the hill over the old city: somebody left it there with the view","oud/Burchtplein"},{"Winkelwagen",10.,10.,On::Land,0.,"the harbour square of the new city: somebody forgot it there","nieuw/Havenplein"},
    {"Schoen",at::PX(-1300.),at::PY(90.),On::Land,1.,"the stunt park"},{"Skippybal",-742.,585.,On::Land,0.,"in his own garden"},{"Monowiel",-2440.,-60.,On::Land,0.,"the kart track"},
    {"Hamsterbal",60.,-330.,On::Land,0.,"the green hills"},{"Zeilwagen",2600.,-2480.,On::Land,0.,"the salt lake"},{"Bobslee",-1130.,-2700.,On::Land,0.,"the summit"},
    {"Hondenslee",-1010.,-2160.,On::Land,3.14,"winter village"},{"Pistenbully",-1060.,-2300.,On::Land,1.57,"the slopes over the winter village"},{"Rupsauto",-620.,-3850.,On::Land,-1.57,"the harbour of the glacier"},
    {"Zwaan",-2050.,760.,On::Water,0.,"the inner bay of the old city"},{"Kajak",-3080.,-2420.,On::Water,3.14,"the fjord"},{"Catamaran",3170.,900.,On::Water,.4,"the beach"},
    {"Vleugelboot",1290.,260.,On::Water,1.57,"the marina"},{"Moerasboot",3330.,-840.,On::Water,0.,"the delta"},{"Sleepboot",1180.,-330.,On::Water,-1.57,"the container port"},
    {"Vikingschip",-3400.,-1960.,On::Water,3.14,"the fjord coast"},{"Surfplank",3130.,1010.,On::Water,1.2,"the surf by the beach"},{"Zweefvliegtuig",420.,-2030.,On::Land,0.,"the steppe"},
    {"Deltavlieger",-4900.,820.,On::Land,2.4,"the flower island"},{"Gyrocopter",5230.,-60.,On::Land,2.,"the Stone Forest"},{"Stuntjet",at::VX(235.),at::VY(-52.),On::Land,0.,"the airfield"},
    {"Luchtschip",-2620.,560.,On::Land,0.,"the heath on the west coast"},{"Jetpack",4060.,2440.,On::Land,0.,"the rocket base"},{"Drone",0.,0.,On::Land,0.,"the sun park of the new city","nieuw/Zonnepark"},
    {"Schotel",1500.,-2900.,On::Land,0.,"the red desert, where nobody comes: it crashed there"},
    {"Zijspan",-10.,14.,On::Land,.8,"the park of the old city: somebody went for a picnic","oud/Stadspark"},{"Spuitwagen",StationX+20.,StationY+5.,On::Land,1.57,"the yard of the fire station, beside its great-grandchildren"},
    {"Harmonicabus",-12.,-16.,On::Land,0.,"the piano square of the new city","piano/nieuw"},
    {"Blokkenwagen",1106.,1092.3,On::Blok,1.77,"beside the fountain on the square of the island of blocks, at the mouth of the street"},{"Blokkenrobot",1105.6,1107.7,On::Blok,-1.92,"and across from it"},
};
struct Judge
{
    Game g; Atlas atlas; std::vector<Pose> taken;
    struct Tree { double x,y,high; }; std::vector<Tree> trees;                  // only the high ones
    std::vector<Block> walls,near;                      // everything solid in the world as it is drawn, and what of it is round here
    void Load(const char* file)
    {
        walls=g.walls; std::ifstream in(file); std::string line; int read=0;
        while(std::getline(in,line)) {
            std::istringstream l(line); char sort=0; l>>sort; Block b{};
            if(sort=='W') { int deck=0; l>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;l>>turn) b.turn=turn; if(b.low<-98.) b.low=-1.e9; }
            else if(sort=='F') { int kind=0; double z=0.,high=0.,wide=0.; l>>kind>>b.x>>b.y>>z>>high>>wide>>b.halfX>>b.halfY; b.low=z; b.top=z+high; if((kind==int(Brittle::Tree) || kind==int(Brittle::Oak)) && high>6.) trees.push_back({b.x,b.y,high}); }
            else if(sort=='P') { int kind=0; double z=0.,yaw=0.,size=1.; l>>kind>>b.x>>b.y>>z>>yaw>>size; b.halfX=b.halfY=.6*size; b.low=z-1.; b.top=z+1.5; }
            else continue;
            walls.push_back(b); read++;
        }
        std::printf("// %d solid things out of %s\n",read,file);
    }
    void Look(double x,double y,double far) { near.clear(); for(const Block& b:walls) if(std::abs(b.x-x)<far+b.halfX+b.halfY && std::abs(b.y-y)<far+b.halfX+b.halfY) near.push_back(b); }
    // He sits in it and presses the button that puts him on a good spot: then it has to stay where it is, or he loses his place for nothing.
    // Every time a world as new. The old one with other walls in it is wrong: the game remembers in which square each wall stands, by its number
    // (Crash, `counted`), and goes on with the walls of the ride before it. What costs time the first time is done once, in `warm`.
    std::unique_ptr<Game> tried,warm;
    Game& Fresh()
    {
        if(!warm) { warm=std::make_unique<Game>(g); warm->Step(Control{},1./60.); }
        tried=std::make_unique<Game>(*warm); return *tried;
    }
    std::string Jumps(int v,const Pose& at)
    {
        Game& q=Fresh();
        for(const Block& b:near) if(std::abs(b.x-at.x)<90.+b.halfX+b.halfY && std::abs(b.y-at.y)<90.+b.halfX+b.halfY) q.walls.push_back(b);
        const Pose was=q.fleet[size_t(v)]; q.fleet[size_t(v)]=at; q.SetActiveForTest(Vehicle(v));
        Control c; c.reset=true; q.Step(c,1./60.);
        const Pose p=q.Player(); q.fleet[size_t(v)]=was; q.SetActiveForTest(Foot);
        const double off=std::hypot(p.x-at.x,p.y-at.y); if(off<.1) return {};
        char why[80]; std::snprintf(why,sizeof why,"reset takes it %.0f m away",off); return why;
    }
    // He gets in and gives full gas: it has to go somewhere, and not with its nose against a wall. Five seconds, straight ahead.
    // (On the island of blocks he stands in a village: there the other side of the square is far enough.)
    // How far that brings it in the open, on flat land, at sea or in the air: a mining truck needs longer than a motorbike.
    std::map<int,double> open;
    double Open(int v)
    {
        if(const auto it=open.find(v);it!=open.end()) return it->second;
        if(!empty) { empty=std::make_unique<Game>(g); empty->walls.clear(); }
        Game& q=*empty; const Kind kind=q.Ride(Vehicle(v)).kind; Pose at; if(kind==Kind::Boat) { at.x=-1500.; at.y=3900.; at.z=.13; } else { at.x=0.; at.y=0.; at.z=Terrain(0.,0.); }
        const Pose was=q.fleet[size_t(v)]; q.fleet[size_t(v)]=at; q.SetActiveForTest(Vehicle(v)); q.airborne=false;
        for(int i=0;i<300;i++) { Control c; c.go=1.; c.up=kind==Kind::Plane || (kind==Kind::Heli && i<90)?1.:0.; q.Step(c,1./60.); }
        const double far=std::hypot(q.Player().x-at.x,q.Player().y-at.y); q.fleet[size_t(v)]=was; q.SetActiveForTest(Foot); return open[v]=far;
    }
    std::unique_ptr<Game> empty;
    std::string Goes(int v,const Pose& at)
    {
        Game& q=Fresh();
        for(const Block& b:near) if(std::abs(b.x-at.x)<150.+b.halfX+b.halfY && std::abs(b.y-at.y)<150.+b.halfX+b.halfY) q.walls.push_back(b);
        const Pose was=q.fleet[size_t(v)]; q.fleet[size_t(v)]=at; q.fleet[size_t(v)].speed=0.; q.SetActiveForTest(Vehicle(v)); q.airborne=false;
        const Kind kind=q.Ride(Vehicle(v)).kind; double way=0.,lost=0.,last=0.,when=0.;
        for(int i=0;i<300;i++) {
            Control c; c.go=1.; c.up=kind==Kind::Plane || (kind==Kind::Heli && i<90)?1.:0.; q.Step(c,1./60.);
            const Pose& p=q.Player(); way=std::hypot(p.x-at.x,p.y-at.y); if(last-p.speed>lost) { lost=last-p.speed; when=i/60.; } last=p.speed;
        }
        q.fleet[size_t(v)]=was; q.SetActiveForTest(Foot);
        char why[90]; const double far=Open(v),least=blok::Eiland::Boven(at.x,at.y,0.)?12.:28.; if(way<std::min(least,.72*far)) { std::snprintf(why,sizeof why,"full gas brings it %.0f m further in 5 s (in the open %.0f)",way,far); return why; }
        if(lost>6. && when<3.) { std::snprintf(why,sizeof why,"it runs into something after %.1f s",when); return why; }
        return {};
    }
    // And his camera behind it sees it: no wall, no cliff in between.
    std::string Seen(const Model& m,const Pose& at) const
    {
        const wagen::Lens* l=wagen::LensFor(m.id); const bool flies=m.kind==Kind::Plane || m.kind==Kind::Heli;
        const double bulk=std::clamp(std::max(m.length/(flies?7.6:m.kind==Kind::Boat?7.2:4.9),m.width/(flies?12.5:2.4)),.82,5.2),back=l?l->Far():bulk*(m.kind==Kind::Plane?16.8:flies?14.2:m.kind==Kind::Boat?9.4:6.57),tilt=l && !flies?l->Down():flies?.3:.16;
        for(int i=2;i<=16;i++) {
            const double d=back*i/16.,x=at.x-std::cos(at.yaw)*d,y=at.y-std::sin(at.yaw)*d,z=at.z+1.1+d*std::sin(tilt);
            if(z<Terrain(x,y)+.35) return "the hill hides it from his camera";
            for(const Block& b:near) if(b.At(z-.1,.2) && b.Touches(x,y,.25)) return "a wall hides it from his camera";
            for(const Tree& t:trees) if(t.high>12. && std::abs(t.x-x)<4.5 && std::abs(t.y-y)<4.5 && std::hypot(t.x-x,t.y-y)<.17*t.high) return "his camera is in a tree";
        }
        return {};
    }
    // With what hangs behind it: that needs room as well.
    std::string Wrong(const Model& m,double x,double y,double yaw,On on) const
    {
        std::string why=Own(m,x,y,yaw,on);
        if(!why.empty() || !m.wagen || m.wagen->train<1) return why;
        Model one=m; one.length=4.;
        for(double d=2.;d<wagen::Reach(m)-m.length+1.;d+=4.) { const double back=m.length*.5+d; why=Own(one,x-std::cos(yaw)*back,y-std::sin(yaw)*back,yaw,on); if(!why.empty()) return why+", what hangs behind it"; }
        return {};
    }
    // Why it cannot stand there, or an empty text. round: half its diagonal.
    std::string Own(const Model& m,double x,double y,double yaw,On on) const
    {
        const double round=.5*std::hypot(m.length,m.width),c=std::cos(yaw),s=std::sin(yaw);
        if(on==On::Blok) {
            // On the island of blocks, as it was made: flat stone under all of it, nothing against it and nothing over it.
            const blok::Grond& w=blok::Basis(); const double mid=blok::Stahoogte(w,x-blok::HoekX,y-blok::HoekY,40.);
            for(int i=-3;i<=3;i++) for(int j=-2;j<=2;j++) { const double u=i/3.*(m.length*.5+.6),v=j/2.*(m.width*.5+.6),a=x+c*u-s*v-blok::HoekX,b=y+s*u+c*v-blok::HoekY; if(std::abs(blok::Stahoogte(w,a,b,40.)-mid)>.01) return "no flat square of blocks"; }
            if(blok::Dicht(w,x-blok::HoekX,y-blok::HoekY,mid+.1,round,6.)) return "against blocks";
            for(const Pose& p:taken) if(std::hypot(p.x-x,p.y-y)<round+2.5) return "beside another";
            return {};
        }
        double low=1.e9,high=-1.e9;
        for(int i=-3;i<=3;i++) for(int j=-2;j<=2;j++) {
            const double u=i/3.*(m.length*.5+.8),v=j/2.*(m.width*.5+.8),h=Terrain(x+c*u-s*v,y+s*u+c*v);
            low=std::min(low,h); high=std::max(high,h);
        }
        if(on==On::Water) { if(high>-1.1-.12*m.width) return "too shallow"; if(high<-30.) return "too far out"; }
        else {
            if(low<(m.wagen && m.wagen->floats && m.wagen->gait==wagen::Gait::Cushion?.3:.9)) return "wet";       // a hovercraft belongs on the mud
            if(Terrain(x,y)<2.1 && !m.shifts && !(m.wagen && m.wagen->floats)) return "too low above the sea";      // the same rule as in Tests/Simulation.cpp: a parked ride stands above 2 m
            if(high-low>.10*2.*round+.12) return "slope";
            double away=0.,z=0.,along=0.; int which=0;
            if(RoadNear(x,y,round+9.,away,z,which,along) && away<CountryRoads()[size_t(which)].half+round+.9) return "on the road";
        }
        if(on!=On::Water) {
            // The rails, the racetrack, the pads of the rockets, and the streets of the towns.
            double run=0.,side=0.,high2=0.; if(RailNear(x,y,round+7.,run,side,high2)) return "by the railway";
            Pose street; if(atlas.OnRoad(x,y,round+4.5,street)) return "on a street";
            if(TrackDistance(x,y)<round+9.) return "on the racetrack";
        }
        if(Launching(x,y)) return "by the rockets";
        // The run-up, the ramp and the landing of every jump; the timed stretches; and the lines the races follow. He comes along there with all he has.
        for(const Ramp& r:Ramps) {
            const double u=((r.north?y:x)-r.start)*r.dir,v=std::abs((r.north?x:y)-r.y);
            if(u>-140.-round && u<0. && v<r.half+round+8.) return "in the run-up of a jump";
            if(u>=0. && u<r.run+(r.rise>1.?14.*r.rise:0.)+round+20. && v<r.half+round+8.) return "where a jump lands";
        }
        for(const Course& q:Courses) { const double u=(x-q.x)*q.dx+(y-q.y)*q.dy,v=std::abs((x-q.x)*q.dy-(y-q.y)*q.dx); if(u>-60.-round && u<q.length+60.+round && v<q.width+round+2.) return "on a timed stretch"; }
        for(int i=0;i<int(Arena::Count);i++) {
            if(Arena(i)==Arena::Sky) continue;
            const Loop& line=ArenaLoop(Arena(i)); if(line.points.empty() || (line.kind==Kind::Boat)!=(on==On::Water)) continue;
            for(const Loop::Point& q:line.points) if(std::hypot(q.x-x,q.y-y)<line.half+round+2.) return "on a racing line";
        }
        // Slides, sledge runs, zip lines and lifts: nothing under them as far as they come near the ground, and room where he comes off.
        for(const Chute& q:g.chutes) {
            const double here=on==On::Water?0.:Terrain(x,y);
            for(const Waypoint& w:q.line) if(std::hypot(w.x-x,w.y-y)<round+2.5 && w.z<here+4. && w.z>here-3.) return "under a slide or a lift";
            if(!q.line.empty()) for(const Waypoint& w:{q.line.front(),q.line.back()}) if(std::hypot(w.x-x,w.y-y)<round+6. && w.z<here+4. && w.z>here-3.) return "where a slide or a lift ends";
        }
        for(const build::Stand& t:build::Stands) if(std::hypot(t.x-x,t.y-y)<round+16.) return "by a toy box";
        // Where he lands, jumps, starts a race or arrives when he travels nothing may stand in his way.
        if(on!=On::Water && std::abs(y-at::VY(0.))<27.+round && x>at::VX(-340.) && x<at::VX(570.)) return "on the runway";
        if(std::abs(y-SummitY)<24.+round && x>SummitX-40. && x<SummitX+1250.) return "on the great jump";
        for(int i=0;i<TripCount;i++) { const Pose at=Trip(i).start; if(std::hypot(at.x-x,at.y-y)<round+9.) return "where he arrives"; }
        for(const wijk::Stek& t:wijk::Steden) { const std::string n=t.name; for(const char* busy:{"race","sprong","anloop","anding","reis/","poort","rijden"}) if(n.find(busy)!=std::string::npos && std::hypot(t.x-x,t.y-y)<round+11.) return "at a start or a gate"; }
        const bool own=!std::strcmp(m.id,"Badkuip") || !std::strcmp(m.id,"Bed") || !std::strcmp(m.id,"Skippybal");        // in his own garden
        if(!own && Reserved(x,y)) return "kept free";
        if(on!=On::Water) for(const Tree& t:trees) if(t.high>12. && std::hypot(t.x-x,t.y-y)<round+.22*t.high) return "in the dark under a tree";
        const double z=on==On::Water?0.:Terrain(x,y);
        for(const Block& b:near) if(b.At(z+.25,3.) && b.Touches(x,y,round+.9)) return "against a wall";
        for(const Pose& p:taken) if(std::hypot(p.x-x,p.y-y)<round+6.5) return "beside another";
        return {};
    }
};
}
int main(int argc,char** argv)
{
    Judge j; const char* world=std::getenv("CHILD_WORLD"); j.Load(world?world:"Tests/World.txt");
    bool search=argc>1 && !std::strcmp(argv[1],"zoek");
    std::vector<int> mine;
    for(int i=0;i<ParkedCount;i++) {
        const Model& m=j.g.Ride(Vehicle(Parked+i));
        if(m.wagen) mine.push_back(Parked+i); else j.taken.push_back(j.g.fleet[size_t(Parked+i)]);
    }
    if(argc>1 && !std::strcmp(argv[1],"lijst")) {                   // for the lists of films: which ride stands where
        for(int v:mine) { const Pose& p=j.g.fleet[size_t(v)]; const Model& m=j.g.Ride(Vehicle(v)); std::printf("LOT %d %s %d %.1f %.1f %.2f %.3f %.2f\n",v,m.id,int(m.kind),p.x,p.y,p.z,p.yaw,wagen::Reach(m)); }
        return 0;
    }
    int bad=0;
    if(!search && mine.size()<std::size(Wishes)) { std::printf("FAIL  only %zu of %zu rides stand somewhere in the world; good spots for all of them:\n",mine.size(),std::size(Wishes)); search=true; bad=1; }
    if(!search) {
        for(int v:mine) {
            const Pose& p=j.g.fleet[size_t(v)]; const Model& m=j.g.Ride(Vehicle(v));
            j.Look(p.x,p.y,90.);
            std::string why=j.Wrong(m,p.x,p.y,p.yaw,m.kind==Kind::Boat?On::Water:blok::Eiland::Boven(p.x,p.y,0.)?On::Blok:On::Land);
            if(why.empty() && !std::getenv("PLAATS_SNEL")) why=j.Jumps(v,p);      // PLAATS_SNEL=1: only looks, without driving: seconds instead of a minute
            if(why.empty() && !std::getenv("PLAATS_SNEL")) why=j.Goes(v,p);
            if(why.empty()) why=j.Seen(m,p);
            j.taken.push_back(p);
            if(!why.empty()) { ++bad; std::printf("FAIL  %-14s at %.0f %.0f: %s\n",m.id,p.x,p.y,why.c_str()); }
        }
        if(!bad) std::printf("PASS  %zu rides of round six stand on a good spot in the world\n",mine.size());
        return bad?1:0;
    }
    const char* only=argc>2?argv[2]:nullptr;                      // zoek <names, with commas>: only those; the others stay where they are
    if(only) for(int v:mine) if(!std::strstr(only,j.g.Ride(Vehicle(v)).id)) j.taken.push_back(j.g.fleet[size_t(v)]);
    for(Wish w:Wishes) {
        if(only && !std::strstr(only,w.id)) continue;
        const wijk::Stek* town=nullptr;
        if(w.place) { for(const wijk::Stek& t:wijk::Steden) if(!std::strcmp(t.name,w.place)) town=&t; if(!town) { std::printf("// no such place: %s\n",w.place); ++bad; continue; } w.x+=town->x; w.y+=town->y; }
        // Those that stand somewhere already stay as near to that as they can; with one word more ("zoek Bed wens") it begins at the wish again.
        int stands=-1; for(int v:mine) if(!std::strcmp(j.g.Ride(Vehicle(v)).id,w.id)) { stands=v; if(argc>3) break; const Pose& p=j.g.fleet[size_t(v)]; w.x=p.x; w.y=p.y; if(w.on!=On::Road) w.yaw=p.yaw; }
        j.Look(w.x,w.y,460.);
        const int k=FindModel(w.id);
        if(k<0) { std::printf("// no such ride: %s\n",w.id); ++bad; continue; }
        const Model& m=ModelAt(k);
        Pose best; double least=1.e9; std::string last; std::map<std::string,int> reasons;
        for(double r=0.;r<420. && least>1.e8;r+=r<60.?3.:8.) {
            const int n=std::max(1,int(Tau2*r/(r<60.?3.:8.)));
            for(int i=0;i<n;i++) {
                const double a=Tau2*i/n,x=std::round(10.*(w.x+std::cos(a)*r))/10.,y=std::round(10.*(w.y+std::sin(a)*r))/10.;      // as it will be written
                double yaw=w.yaw,cost=0.;
                if(w.on==On::Road) {
                    double away=0.,z=0.,along=0.; int which=0;
                    if(!RoadNear(x,y,26.,away,z,which,along)) { last="no road here"; continue; }
                    double way=0.; RoadAt(CountryRoads()[size_t(which)],along,&way); yaw=way; cost=away*.2;
                }
                // Straight as he wished first, and then turned ever further, to either side: along a road only the other way round.
                for(int t=0;t<(w.on==On::Road?2:24) && r+cost<least;t++) {
                    const double turned=Wrap(yaw+(w.on==On::Road?t*Tau2*.5:(t%2?1.:-1.)*((t+1)/2)*Tau2/24.));
                    last=j.Wrong(m,x,y,turned,w.on);
                    Pose here; here.x=x; here.y=y; here.z=w.on==On::Water?.13:Terrain(x,y); here.yaw=std::round(100.*turned)/100.;
                    if(last.empty()) last=j.Seen(m,here);
                    if(last.empty() && stands>=0) last=j.Jumps(stands,here);
                    if(last.empty() && stands>=0) last=j.Goes(stands,here);
                    if(last.empty()) { least=r+cost; best=here; break; }
                    if(r<220.) ++reasons[last.substr(0,24)];
                    bool turns=false; for(const char* why:{"hides it","full gas","runs into","hangs behind","slope"}) turns|=last.find(why)!=std::string::npos;
                    if(!turns) break;                              // no other heading helps there
                }
            }
        }
        if(least>1.e8) { std::printf("// NOT FOUND %s near %.0f %.0f: %s\n",w.id,w.x,w.y,last.c_str()); ++bad; continue; }
        if(std::hypot(best.x-w.x,best.y-w.y)>70.) for(const auto& q:reasons) std::printf("//    not nearer: %d times %s\n",q.second,q.first.c_str());
        j.taken.push_back(best);
        // On a place that moved with the island it is written as a place of that site, so that it moves along the next time as well.
        const Site* on=SiteAt(best.x,best.y,25.); char where[160];
        const bool named=on && (on->nx!=on->x || on->ny!=on->y);
        if(town) std::snprintf(where,sizeof where,"Stand(\"%s\",%.1f,%.1f,%.2f)",w.place,best.x-town->x,best.y-town->y,Wrap(best.yaw));
        else if(named) std::snprintf(where,sizeof where,"at::%s.X(%.1f),at::%s.Y(%.1f)",on->name,best.x-on->nx+on->x,on->name,best.y-on->ny+on->y);
        else std::snprintf(where,sizeof where,"%.1f,%.1f",best.x,best.y);
        if(town) std::printf("    {{\"%s\",\"Sport\"},%s},      // %s (%.0f m from the wish)\n",w.id,where,w.why,std::hypot(best.x-w.x,best.y-w.y));
        else std::printf("    {{\"%s\",\"%s\"},{%s,%s,%.2f}},      // %s (%.0f m from the wish)\n",w.id,w.on==On::Water?"Boat":"Sport",where,w.on==On::Water?".13":"Ground",Wrap(best.yaw),w.why,std::hypot(best.x-w.x,best.y-w.y));
    }
    return bad?1:0;
}
