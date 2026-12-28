#include "IslandStrook.h"
#include "IslandInside.h"
#include "IslandTred.h"
#include "IslandCityPlan.h"
#include "IslandDinoLand.h"
#include "IslandKoepel.h"
#include "IslandGrounding.h"
#include "IslandShape.h"
#include "IslandBiomes.h"
#include "IslandHavens.h"
#include "IslandCityPlan.h"
#include "IslandOutline.h"
#include "IslandTochtHol.h"
#include "IslandStandIn.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include "IslandSnel.h"

namespace island
{
using std::abs;
using std::clamp;
using std::max;
using std::min;
namespace
{
constexpr double Tau = 6.283185307179586;
double Square(double a) { return a*a; }
double Ease(double p)
{
    p = clamp(p, 0., 1.);
    return p*p*(3.-2.*p);
}
double Hash(int x,int y)
{
    uint32_t h=uint32_t(x)*1619U+uint32_t(y)*31337U+1500450271U;
    h=(h^(h>>13))*1274126177U;
    return double(h^(h>>16))/4294967295.;
}
double Noise(double x,double y)
{
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    const double u=Ease(x-ix),v=Ease(y-iy);
    return (Hash(ix,iy)*(1.-u)+Hash(ix+1,iy)*u)*(1.-v)+
           (Hash(ix,iy+1)*(1.-u)+Hash(ix+1,iy+1)*u)*v;
}
double Along(const Ramp& r,double x,double y) { return ((r.north?y:x)-r.start)*r.dir; }
const Ramp* OnRamp(double x,double y) {
    for(const Ramp& r:Ramps) {
        const double a=Along(r,x,y);
        if(a>=0. && a<=r.run && abs((r.north?x:y)-r.y)<=r.half) return &r;
    }
    return nullptr;
}
}

double Wrap(double a) { return std::remainder(a, Tau); }

namespace
{
// The built-in rides, followed by whatever the art pipeline imported.
const std::vector<Model>& Table()
{
    using K=Kind;
    using T=Trick;
    static const std::vector<Model> table=[] { std::vector<Model> all={
        {"Walker","Lopen","Walker",K::Walk,{0.,0.,0.,0.},.6,.6,0.,0.,0.,T::Horn,0,false},
        {"Sport","Racer","Mod",K::Car,{54.,16.8,8.6,1.},4.9,2.1,2.82,1.76,.393,T::Horn,0xc80a08,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"DaytonaSP3"},
        {"SportGT","GT Racer","Mod",K::Car,{66.,18.5,10.4,1.04},4.9,2.1,2.82,1.76,.393,T::Horn,0xe8e8e4,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Jesko"},
        {"Buggy","Buggy","Buggy",K::Car,{43.,13.,6.6,1.15},4.4,2.3,2.9,1.9,.511,T::Hop,0x2d5fae,true},
        {"Rio","Kia Stinger","Mod",K::Car,{46.,10.4,8.9,1.08},4.4,1.75,2.66,1.55,.312,T::Horn,0x275680,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Stinger"},
        {"Taxi","Taxi","Mod",K::Car,{44.,10.,8.6,1.05},4.4,1.75,2.66,1.55,.312,T::Horn,0xf9b020,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"YellowCab"},
        {"Suv","Jeep","Mod",K::Car,{45.,11.8,7.8,1.02},4.8,1.95,2.98,1.86,.335,T::Horn,0x1d6b69,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Wrangler"},
        {"Van","Bestelbus","Mod",K::Car,{39.,9.4,7.4,.95},5.6,2.05,3.58,2.,.335,T::Horn,0xe7e6dc,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Sprinter"},
        {"Bus","Stadsbus","Mod",K::Car,{31.,6.8,7.,.8},10.9,2.55,5.41,2.46,.465,T::Horn,0x1d76ad,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"LionsCity"},
        {"FireVan","Brandweer","Mod",K::Car,{41.,10.,7.6,.95},5.6,2.05,3.58,2.,.335,T::Hose,0xd21f1f,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"SprinterBrand"},
        {"PoliceSuv","Politie","Mod",K::Car,{52.,13.5,8.4,1.04},4.8,1.95,2.98,1.86,.335,T::Siren,0xf4f4f0,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"AmarokPolitie"},
        {"Plane","Vliegtuig","Mod",K::Plane,{57.,13.,0.,1.},7.6,12.5,0.,0.,0.,T::Horn,0xf2f2ee,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Cirrus"},
        {"Liner","Straaljager","Mod",K::Plane,{96.,19.,0.,.86},19.,17.,0.,0.,0.,T::Horn,0x24427a,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Hornet"},
        {"Chopper","Helikopter","Mod",K::Heli,{46.,17.,0.,1.},8.3,1.9,0.,0.,0.,T::Horn,0xe82118,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Bell407"},
        {"Balloon","Luchtballon","Mod",K::Heli,{13.,5.,0.,.8},5.,5.,0.,0.,0.,T::Horn,0xffffff,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Luchtballon"},
        {"Boat","Speedboot","Mod",K::Boat,{27.,15.,0.,1.},7.2,2.4,0.,0.,0.,T::Horn,0xe2261c,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Niniette"},
        {"Yacht","Jacht","Mod",K::Boat,{19.,8.,0.,.72},14.,4.6,0.,0.,0.,T::Horn,0xedf2fb,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"SeaRay510"},
        {"Ferry","Veerboot","Ferry",K::Boat,{14.,5.,0.,.5},24.,8.,0.,0.,0.,T::Horn,0x0451c7,true},
        {"Sail","Zeilboot","Sail",K::Boat,{12.,5.,0.,.85},9.,3.,0.,0.,0.,T::Horn,0xe82118,true},
#if __has_include("Mine/IslandMods.inl")
#include "Mine/IslandMods.inl"
#else
#include "IslandMods.inl"
#endif
        {"Vliegauto","Vliegauto","Mod",K::Car,{78.,24.,11.6,1.08},5.074,2.343,2.773,1.746,0.33,T::Horn,0x12a8ff,true,{0.,0.,0.},{0.,0.,0.},0.,0.376,{0.25,0.42,1.202},"Aventador",true},
        // The work machines: IslandWork.h. Always at the end, a save counts on the places.
        {"Graafmachine","Graafmachine","Mod",K::Car,{10.,7.,8.5,1.7},4.7,3.1,2.9,2.6,.5,T::Horn,0xf2a516,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{-.6,.5,3.2}},
        {"Vuilniswagen","Vuilniswagen","Mod",K::Car,{30.,8.2,7.6,1.15},7.1,2.6,3.733,2.1,.58,T::Horn,0xf4f6f2,true,{0.,0.,0.},{0.,0.,0.},0.,.531,{.25,.42,2.65},"Scania"},
        {"Hijskraan","Hijskraan","Mod",K::Car,{28.,7.6,7.4,1.},8.4,2.55,5.8,2.12,.535,T::Horn,0xf2b61c,true,{0.,0.,0.},{0.,0.,0.},-1.55,0.,{2.6,.5,2.7}},
        // Everything that came later, in the order in which it came.
#if __has_include("Mine/IslandNewMods.inl")
#include "Mine/IslandNewMods.inl"
#else
#include "IslandNewMods.inl"
#endif
        // Our own: a van that sells ice cream, and a plane on floats (Tools/ritten).
        {"IJscowagen","IJscowagen","Mod",K::Car,{39.,9.4,7.4,.95},5.6,2.05,3.58,2.,.335,T::Horn,0xff8fb8,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Sprinter"},
        {"Watervliegtuig","Watervliegtuig","Mod",K::Plane,{56.,14.,0.,1.},8.306,11.009,0.,0.,0.,T::Horn,0xffffff,true,{2.548,-.001,1.328},{0.,0.,0.},0.,0.,{.25,.42,2.4},"Cessna172"},
        {"Duikboot","Duikboot","Kit",K::Boat,{15.,9.,0.,1.15},5.8,3.2,0.,0.,0.,T::Horn,0xffc81e,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4}},
        // The sleigh of the Kerstman: three rows of reindeer in front of it. On the road it glides, one press and it flies (IslandKerst.h).
        {"Arrenslee","Arrenslee","Kit",K::Car,{50.,17.,9.,1.},9.2,2.1,4.4,1.5,.33,T::Gift,0xd3202a,true,{0.,0.,0.},{0.,0.,0.},0.,0.,{.25,.42,2.4},nullptr,true},
        // The open jeep of the dinosaur island (Tools/dino/jeep.py, IslandDino.inl).
        {"Dinojeep","Dino-jeep","Kit",K::Car,{44.,12.4,8.2,1.12},4.15,1.95,2.70,1.66,.42,T::Horn,0x3fa34a,true},
#include "IslandWagens.inl"
        // What whoever plays imported himself and is not on our list (Tools/Mods/own.json).
#if __has_include("Mine/IslandOwnMods.inl")
#include "Mine/IslandOwnMods.inl"
#else
#include "IslandOwnMods.inl"
#endif
    }; for(Model& m:all) if((m.wagen=wagen::Find(m.id))) { int pieces=0; wagen::PiecesOf(m.id,pieces); m.garage=m.garage && pieces>0; } standin::Dress(all); return all; }();
    return table;
}
}

int ModelCount() { return int(Table().size()); }
const Model& ModelAt(int index) { return Table()[clamp(index,0,ModelCount()-1)]; }
int FindModel(const char* id)
{
    const auto& table=Table();
    for(int i=0;i<int(table.size());i++) if(!std::strcmp(table[i].id,id)) return i;
    return -1;
}
int PickModel(std::initializer_list<const char*> ids)
{
    for(const char* id:ids) if(const int found=FindModel(id); found>=0) return found;
    return 1;
}

namespace
{
// Extra rides parked where he can stumble on them. Each lists its preferred
// models first, so a spot still has something to drive before the imports exist.
struct Lot { const char* models[4]; Pose pose; };
const Lot Lots[ParkedCount]={
    {{"Chopper"},{at::VX(-232.),at::VY(-14.),Ground,0.}},                                  // apron by the hangars
    {{"MonsterTruck","Buggy"},{at::SX(650.),at::SY(-15.),Ground,0.}},                     // stadium forecourt
    {{"Brandweer","FireVan"},{StationX,StationY,Ground,Tau*.5}},          // fire station yard
    {{"Politie","PoliceSuv"},Stand("politie")},                    // west city
    {{"RedBullF1","SportGT"},{884.,-103.5,Ground,0.}},                    // bridge sprint grid
    {{"Gulfstream","Liner"},{at::VX(505.),at::VY(36.),Ground,Tau*.5+.34}},                // its own stand beside the second runway, nose towards it
    {{"Waverunner","Boat"},{PierX-9.,150.,.13,Tau*.25}},                  // harbour pier
    {{"SeaRay","Yacht"},{1300.,218.,.13,Tau*.5}},                         // east marina
    {{"Ambulance","Van"},Stand("ambulance")},                         // east city
    {{"Tractor","Buggy"},{at::PX(-1380.),at::PY(62.),Ground,0.}},                         // stunt park gate
    {{"Aventador","Sport"},{at::PX(-1345.),at::PY(38.),Ground,0.}},
    {{"Chiron","SportGT"},{at::PX(-1325.),at::PY(62.),Ground,0.}},
    {{"McLarenP1","Sport"},{at::PX(-1305.),at::PY(88.),Ground,0.}},
    {{"Schoolbus","Bus"},Stand("schoolbus")},
    {{"Taxi"},Stand("taxi")},
    {{"Balloon"},{52.,-330.,0.,0.}},                                      // hilltop
    {{"Ecureuil","Chopper"},{at::VX(-250.),at::VY(-24.),Ground,0.}},                      // the world puts it on the roof of its tower; until then beside the building
    {{"Porsche911","SportGT"},Stand("porsche")},
    {{"Raptor","Suv"},{FarmX-50.,FarmY-230.,Ground,-Tau*.25}},
    {{"Borismaster","Scania","Van"},Stand("borismaster")},
    {{"Sail"},{Lakes[0].x-30.,Lakes[0].y+320.,.13,-Tau*.25}},
    {{"Ferry"},{1200.,-420.,.13,Tau*.25}},
    {{"Kart","Buggy"},{at::SX(660.),at::SY(15.),Ground,0.}},
    {{"GKlasse","Suv"},{440.,-2429.,0.,0.}},                              // the high road over the steppe, snapped to the road
    {{"Yacht","Boat"},{Lakes[1].x-30.,Lakes[1].y-350.,.13,Tau*.25}},                          // beside the course, not on it
    {{"Mini","Sport"},{at::SX(840.),at::SY(96.),Ground,0.}},
    {{"Cessna172","Plane"},{at::VX(-104.),at::VY(-27.),Ground,0.}},                       // taxiway of the first strip
    {{"AW139","Chopper"},{at::VX(-138.),at::VY(-27.),Ground,0.}},
    {{"Boeing747","Liner"},{JumboX,JumboY,Ground,Tau*.5+.45}},            // its own apron, nose to the runway
    {{"LaFerrari","SportGT"},{at::PX(-1285.),at::PY(114.),Ground,0.}},
    {{"Rally","Rio"},{FarmX-50.,FarmY-218.,Ground,-Tau*.25}},
    {{"Crossmotor","Quad","Buggy"},{at::SX(640.),at::SY(-15.),Ground,0.}},
    {{"HotRod","Kever","Rio"},{at::SX(852.),at::SY(96.),Ground,0.}},
    {{"Tecnomar","Boat"},{PierX+22.,165.,.13,Tau*.25}},
    // The far corners.
    {{"Kart","Buggy"},{at::KX(-599.),at::KY(48.),Ground,Tau*.25}},                      // 34 fairground
    {{"Tractor","Buggy"},{FarmX+16.,FarmY+94.,Ground,-Tau*.25}},                 // 35 farm yard
    {{"Quad","Buggy"},{FarmX+44.,FarmY+94.,Ground,0.}},
    {{"IJscowagen","Raptor","Suv"},{BeachX+dorp::PierVan+6.,BeachY+dorp::PierY,Ground,Tau*.5}}, // 37 beach: at the root of the pier, full gas leads over the jump on its head into the bay
    {{"Waverunner","Boat"},{BeachX-56.,BeachY+88.,.13,Tau*.5}},
    {{"RedBullF1","SportGT"},{CircuitX-30.,CircuitY+113.,Ground,0.}},      // 39 starting grid
    {{"Kart","Buggy"},{CircuitX-44.,CircuitY+107.,Ground,0.}},
    {{"Aventador","Sport"},{CircuitX-58.,CircuitY+113.,Ground,0.}},
    {{"Chopper"},{at::vulkaanstrand.X(2964.),at::vulkaanstrand.Y(2332.),Ground,0.}},                 // 42 foot of the volcano
    {{"Boat"},{at::vulkaanstrand.X(2888.),at::vulkaanstrand.Y(2252.),.13,Tau*.625}},
    {{"Duikboot","Boat"},{TreasureX,TreasureY-184.,.13,-Tau*.25}},                    // 44 treasure island jetty
    {{"Quad","Buggy"},{CastleX,CastleY-62.,Ground,Tau*.25}},           // 45 castle gate
    {{"Yacht","Boat"},{CastleX,CastleY-164.,.13,-Tau*.25}},           // its stern just clear of the quay
    {{"Chopper"},{RigX+8.,RigY,RigDeck,0.}},                               // 47 platform at sea
    {{"MonsterTruck","Buggy"},{SummitX-61.,SummitY,SummitTop+14.,0.}},     // 48 summit: on the platform, in front of the run-in
    {{"Quad","Buggy"},{TreasureX+30.,TreasureY-40.,Ground,0.}},            // 49 treasure island
    {{"Kever","Rio"},{VillageX-24.,VillageY+1.,Ground,2.69}},                // 50 village square
    {{"Tecnomar","Boat"},{FallX-27.5,FallY-26.,.13,Tau*.25}},               // 51 under the waterfall
    // The new towns and yards.
    {{"Raptor","Suv"},{RocketX-190.,RocketY+12.,Ground,0.}},               // 52 rocket base, in front of the stand
    {{"Scania","Van"},{PortEdge+34.,PortY-205.,Ground,Tau*.25}},           // 53 container port
    {{"Mini","Sport"},{TownX+29.5,TownY-17.5,Ground,Tau*.5}},               // 54 old town square: far enough from the houses for the camera behind him
    {{"Buggy","Quad"},{WestX-84.,WestY+9.4,WestHigh,-.11}},                // 55 frontier town
    {{"Rally","Rio"},{WinterX,WinterY+56.,WinterHigh,-Tau*.25}},           // 56 winter village
    {{"MonsterTruck","Buggy"},{BoomX,BoomY-98.,Ground,Tau*.25}},           // 57 the yard where things may break
    {{"Chopper"},{RocketX-128.,RocketY+52.,Ground,0.}},
    {{"Kart","Buggy"},{PondX+12.,PondY+34.,WinterHigh,Tau*.5}},            // 59 on the ice
    {{"Waverunner","Boat"},{PortEdge-46.,PortY+96.,.13,-Tau*.25}},
    // At his own house and at the cruise ship. Furnish() puts them in their exact places.
    {{"Vliegauto","Sport"},{HomeX-40.,HomeY,HomeZ,-Tau*.25}},              // 61 in front of the door
    {{"LaFerrari","Sport"},{HomeX-30.,HomeY-24.,HomeZ,Tau*.5}},            // 62 his garage
    {{"McLarenP1","SportGT"},{HomeX-30.,HomeY-30.,HomeZ,Tau*.5}},
    {{"Porsche911","Sport"},{HomeX-30.,HomeY-36.,HomeZ,Tau*.5}},
    {{"Ecureuil","Chopper"},{HomeX-44.,HomeY+40.,HomeZ,0.}},               // 65 his roof
    {{"AW139","Chopper"},{LinerX+44.,LinerY-150.,Ground,-Tau*.25}},        // 66 the deck behind the bow
    {{"Vliegauto","Sport"},{LinerX+59.,LinerY-92.,Ground,Tau*.5}},         // 67 the quay
    {{"Tecnomar","Boat"},{-588.,HomeY+6.,.13,0.}},                         // 68 his jetty
    {{"Duikboot","Waverunner","Boat"},{-588.,HomeY-6.,.13,0.}},
    {{"Vliegauto","Sport"},{at::VX(-543.),at::VY(5.2),Ground,0.}},                         // 70 where the game begins
    // The two sand yards: near his house and near the stadium (IslandWork.cpp).
    {{"Graafmachine","Tractor"},{at::zandbak.X(-643.5),at::zandbak.Y(30.),Ground,0.}},                   // 71 its bucket over the heap
    {{"Hijskraan","Scania"},{at::zandbak.X(-659.5),at::zandbak.Y(30.),Ground,-Tau*.25}},
    {{"Vuilniswagen","Scania"},{at::zandbak.X(-664.),at::zandbak.Y(16.5),Ground,0.}},
    {{"Graafmachine","Tractor"},{at::VX(584.5),at::VY(118.),Ground,0.}},                   // 74
    {{"Hijskraan","Scania"},{at::VX(568.5),at::VY(118.),Ground,-Tau*.25}},
    {{"Arrenslee","Vliegauto","Sport"},{WinterX+8.,WinterY-7.,WinterHigh,Tau*.25}},      // 76 the winter village, in front of the workshop of the Kerstman
    {{"Dinojeep","Suv","Buggy"},{dino::X+14.,dino::Y-181.,Ground,Tau*.25}},   // 77 just inside the gate of the dinosaur island, its nose to the track
    // 78 to 88: the boats at the small harbours of the islands without a bridge (IslandHavens.h).
    {{Havens[0].ride,"Boat"},Havens[0].Berth()},
    {{Havens[1].ride,"Boat"},Havens[1].Berth()},
    {{Havens[2].ride,"Boat"},Havens[2].Berth()},
    {{Havens[3].ride,"Boat"},Havens[3].Berth()},
    {{Havens[4].ride,"Boat"},Havens[4].Berth()},
    {{Havens[5].ride,"Boat"},Havens[5].Berth()},
    {{Havens[6].ride,"Boat"},Havens[6].Berth()},
    {{Havens[7].ride,"Boat"},Havens[7].Berth()},
    {{Havens[8].ride,"Boat"},Havens[8].Berth()},
    {{Havens[9].ride,"Boat"},Havens[9].Berth()},
    {{Havens[10].ride,"Boat"},Havens[10].Berth()},
#include "IslandWagensLots.inl"
};

}

double Approach(double v,double target,double delta) { return v + clamp(target-v,-delta,delta); }
double Distance(const Pose& a,const Pose& b) { return std::hypot(a.x-b.x,a.y-b.y); }

double PassY(double x)
{
    const double t=clamp((x+500.)/840.,0.,1.);
    return -90.-242.*std::sin(t*Tau*.5)+27.*std::sin(2.*t*Tau);
}

double Bridge(double x)
{
    return Ground+19.*Ease(min(x+680.,-141.-x)/174.);
}

double Ridge(double x,double y)
{
    double h=0.,scale=1./520.,weight=1.;
    for(int i=0;i<7;i++) {
        const double n=Noise((x+y*.52)*scale+127.34,(y-x*.37)*scale+21.);
        h+=weight*Square(1.-abs(n*2.-1.));
        scale*=2.065; weight*=.435;
    }
    return h;
}

double Crossing(double x)
{
    return Ground+32.*Ease(min(x-EastBridgeStart,EastBridgeEnd-x)/218.);
}
void Railings(std::vector<Block>& walls,bool east)
{
    // The kerb under it stands from 0.36 to 0.02 m inside the edge of the deck, the round rail lies 1.58 m above the road.
    const double from=east?EastBridgeStart:-680.,to=east?EastBridgeEnd:-141.,y=east?-90.:242.,edge=(east?11.7:8.4)-.19;
    const int pieces=int(std::lround((to-from)/2.));
    const double half=(to-from)/pieces*.5;
    for(int i=0;i<pieces;i++) {
        const double x=from+half*(2*i+1),a=east?Crossing(x-half):Bridge(x-half),b=east?Crossing(x+half):Bridge(x+half);
        for(const double side:{-1.,1.}) walls.push_back({x,y+side*edge,half,.17,max(a,b)+1.58,min(a,b)-1.});
    }
}

int WallAlong(std::vector<Block>& walls,const std::vector<Waypoint>& line,double half,double high,double deep,double rise,bool closed)
{
    const size_t before=walls.size(),n=line.size();
    for(size_t i=0;n>1 && i+(closed?0:1)<n;i++) {
        const Waypoint &a=line[i],&b=line[(i+1)%n];
        const double dx=b.x-a.x,dy=b.y-a.y,long_=std::hypot(dx,dy);
        if(long_<.001) continue;
        const int parts=max(1,int(std::ceil(abs(b.z-a.z)/max(.02,rise)-1e-9)));
        // Never exactly zero: the pieces that happen to lie straight are round at the corners like the others.
        double way=std::atan2(dy,dx);
        if(way==0.) way=Tau;
        for(int k=0;k<parts;k++) {
            const double t0=double(k)/parts,t1=double(k+1)/parts,z0=a.z+(b.z-a.z)*t0,z1=a.z+(b.z-a.z)*t1,t=(t0+t1)*.5;
            Block w{a.x+dx*t,a.y+dy*t,long_/parts*.5,half,max(z0,z1)+high,min(z0,z1)-deep};
            w.turn=way;
            walls.push_back(w);
        }
    }
    return int(walls.size()-before);
}

double Gateway(double x,double y,double land)
{
    // The foot of the great bridge lies level, as wide as the boulevard that begins there.
    if(x>830. && x<950. && y>-150. && y<-30.) { const double dx=max(0.,max(866.-x,x-912.)),dy=max(0.,abs(y+90.)-14.); return Ground+(land-Ground)*Ease(std::sqrt(dx*dx+dy*dy)/30.); }
    return land;
}
double Terrain(double x,double y)
{
    double h=Gateway(x,y,koepel::Ground(x,y,CityGround(x,y,shape::Land(x,y))));      // the streets, squares and quays of the cities; the bowl of the white village (wijk)
    // Through a town the trains go on a viaduct; only where the track lies on the ground of the town itself, at its edge, that ground takes its height.
    if(!wijk::Planned(x,y)) h=RailGround(x,y,h);
    else if(double s_=0.,side_=0.,z_=0.;RailNear(x,y,13.,s_,side_,z_) && !RailSpanAt(s_) && abs(h-z_)<1.3) h+=(RailGround(x,y,h)-h)*Ease((13.-abs(side_))/7.);
    // Keep the crossing flat between its barriers. The track cutting and the
    // adjacent station square otherwise put a 60 cm step across this driveway.
    // Taper into the surrounding land only beyond the width of the asphalt.
    if(x>-798. && x<-722. && y>255. && y<470.) {
        double away=0.,grade=0.;
        if(Beside(Drive(0),false,x,y,18.,away,grade)) {
            // The lane runs north. At a bend the nearest segment can switch
            // under the left tyre before the right, so grade by northing.
            const auto& line=Drive(0);
            const auto next=std::upper_bound(line.begin(),line.end(),y,[](double at,const Waypoint& k) { return at<k.y; });
            if(next!=line.begin() && next!=line.end()) {
                const auto& prev=*(next-1);
                grade=prev.z+(next->z-prev.z)*(y-prev.y)/(next->y-prev.y);
            }
            const double weight=Ease((y-255.)/32.)*(1.-Ease((away-6.)/12.));
            h+=(grade-h)*weight;
        }
    }
    return h;
}

// How high the snow begins: at the sea in the snow country, elsewhere where it is cold enough: some 90 m in the far north, 210 m beside the Great Mountain, never in the south.
// A kind of country may shift that a little (flora::Soil.snow: 400 is as it comes, below zero lies snow down to the sea).
double Snowline(double x,double y)
{
    static const auto shift=[] { std::array<double,shape::Biomes> all{}; for(int i=0;i<shape::Biomes;i++) all[size_t(i)]=flora::SoilOf(shape::Biome(i)).snow; return all; }();
    const double cold=(23.7-22.5*std::pow(clamp((4300.-y)/8800.,0.,1.),1.15))/.029; const shape::Country c=shape::CountryAt(x,y);
    const auto line=[&](shape::Biome b) { const double s=shift[size_t(b)]; return s<0.?s-65.:cold+(s-400.)*.4; };
    const double a=line(c.first); return a+(line(c.second)-a)*c.share;
}
double Snowfield(double x,double y,double z)
{
    if(y>-900. && z<200.) return 0.;                                       // south of the snow country it never lies this low: asked very often
    if(shape::PackIceAt(x,y)) return Ease((z+.4)/.5);                      // the floes in the far north are ice down to the water
    return Ease((z-Snowline(x,y))/62.);
}
double Desert(double x,double y) { return shape::Part(shape::Biome::Desert,x,y); }
double Strand(double x,double y)
{
    if(dino::Near(x,y)) return dino::Sand(x,y);
    // From the boardwalk down to the water (IslandDorp.cpp), and a little further along the bay on both ends.
    const double u=x-BeachX,v=y-BeachY; if(u<-178. || u>116. || v<-90. || v>172.) return 0.;
    return Ease((-3.-dorp::Landzij(u,v))/3.)*Ease((u+178.)/24.)*Ease((172.-v)/18.);
}
bool OnIce(double x,double y,double z)
{
    return std::hypot(x-PondX,y-PondY)<PondSize-2. && abs(z-WinterHigh)<2.;
}

namespace {
// A smooth curve through a few points, cut into short pieces.
std::vector<Waypoint> Curve(const std::vector<Waypoint>& p,bool closed,double piece)
{
    std::vector<Waypoint> out;
    const int n=int(p.size()),legs=closed?n:n-1;
    const auto at=[&](int i) -> const Waypoint& { return closed?p[(i%n+n)%n]:p[clamp(i,0,n-1)]; };
    for(int k=0;k<legs;k++) {
        const Waypoint &a=at(k-1),&b=at(k),&q=at(k+1),&d=at(k+2);
        const int pieces=max(2,int(std::hypot(q.x-b.x,q.y-b.y)/piece));
        for(int i=0;i<pieces;i++) {
            const double t=double(i)/pieces;
            const auto mix=[&](double e,double u,double v,double w) {
                return .5*(2.*u+(v-e)*t+(2.*e-5.*u+4.*v-w)*t*t+(3.*u-e-3.*v+w)*t*t*t);
            };
            out.push_back({mix(a.x,b.x,q.x,d.x),mix(a.y,b.y,q.y,d.y),b.z+(q.z-b.z)*Ease(t)});
        }
    }
    if(!closed) out.push_back(p.back());
    return out;
}
}

bool Beside(const std::vector<Waypoint>& line,bool closed,double x,double y,double within,double& away,double& height)
{
    double best=within;
    bool found=false;
    const size_t n=line.size();
    for(size_t k=0;k+(closed?0:1)<n;k++) {
        const Waypoint &a=line[k],&b=line[k+1<n?k+1:0];
        if(min(a.x,b.x)-x>best || x-max(a.x,b.x)>best || min(a.y,b.y)-y>best || y-max(a.y,b.y)>best) continue;
        const double dx=b.x-a.x,dy=b.y-a.y;
        const double t=clamp(((x-a.x)*dx+(y-a.y)*dy)/max(1e-6,dx*dx+dy*dy),0.,1.);
        const double d=std::hypot(a.x+dx*t-x,a.y+dy*t-y);
        if(d<best) { best=d; height=a.z+(b.z-a.z)*t; found=true; }
    }
    away=best;
    return found;
}

double TrackDistance(double x,double y)
{
    if(x<at::racebaan.X(-3520.) || x>at::racebaan.X(-2740.) || y<at::racebaan.Y(-700.) || y>at::racebaan.Y(760.)) return 1.e9;
    double away=0.,height=0.;
    return Beside(TrackLine(),true,x,y,110.,away,height)?away:1.e9;
}

const std::vector<Waypoint>& SideRoad(int index)
{
    static const char* const names[SideRoads]={"goud","winter","strand"};
    return RoadOf(names[clamp(index,0,SideRoads-1)]).line;
}

const std::vector<Waypoint>& Drive(int index)
{
    static const std::array<std::vector<Waypoint>,Drives> lanes={
        // The last straight meets the eight metre wide tiled drive at the gate
        // (Tools/house/outside.py). The meadow sits 8 cm below the tiles.
        Curve({{-757.,243.,5.32},{-756.,280.,5.2},{-759.,326.,Ground},{-762.,345.,Ground},{-764.6,357.,3.60},
               {-769.,397.,4.18},{-759.,427.,4.82},{HomeX-34.,HomeY-68.,HomeZ-.08},
               {HomeX-34.,HomeY-52.6,HomeZ-.08}},false,8.),
        Curve({{-146.,316.,Ground},{-149.,370.,Ground},{-160.,430.,Ground},{-182.,486.,Ground},{-206.,528.,Ground},{-215.,552.,Ground}},false,10.)};
    return lanes[clamp(index,0,Drives-1)];
}

bool Reserved(double x,double y)
{
    if(RailKeep(x,y) || Launching(x,y)) return true;
    if(x>-800. && x<-628. && abs(y-HomeY)<88.) return true;
    if(x>-350. && x<-196. && abs(y-LinerY)<204.) return true;
    if(x<-860. || x>-130. || y<236. || y>560.) return false;
    for(int i=0;i<Drives;i++) {
        double away=0.,at=0.;
        if(Beside(Drive(i),false,x,y,DriveWidth*.5+3.,away,at)) return true;
    }
    return false;
}

double Surface(double x,double y)
{
    if(x>=QuayEdge && x<=-205. && abs(y-LinerY)<=196.) return Ground;
    if (x>=EastBridgeStart && x<=EastBridgeEnd && abs(y+90.)<=11.7) return Crossing(x);
    if (x>=-680. && x<=-141. && abs(y-242.)<=8.4) return Bridge(x);
    if (const Ramp* r=OnRamp(x,y)) return r->base+r->rise*Along(*r,x,y)/r->run;
    if (abs(x-PierX)<5. && y>=85 && y<178) return Ground;
    for(const Lake& l:Lakes) {
        const double d=(l.y-y)*l.side;
        if (abs(x-l.x)<5. && d>=l.ry-46. && d<l.ry+125.) { const double t=Terrain(x,y); return t>Ground+.15?t:Ground; }      // where the hill begins the jetty ends
    }
    if(double lift=0.;InCityZone(x,y) && wijk::Deck(x,y,lift)) return Ground+lift;
    double deck=0.; if(shape::Deck(x,y,deck)) return deck;
    return Terrain(x,y);
}

Pose Game::Home(Vehicle id)
{
    switch(id) {
    case Rally: return {at::VX(-553.),JumpY};
    case Aircraft: return {at::VX(-181.),JumpY};
    case Rio: return island::Stand("rio");
    case Striker: return {at::SX(610.+50.),at::SY(0.)};
    case Trail: return {-410.,82.,Ground,Tau/4.};
    case WestLakeBoat:
    case EastLakeBoat: {
        const Lake& l=Lakes[id==EastLakeBoat?1:0];
        return {l.x+7.,l.y-l.side*(l.ry-40.),.12,l.side*Tau/4.};
    }
    case Launch: return {PierX+7.,172.,.12,Tau/4.};
    case Foot: return {at::VX(-557.),at::VY(-3.)};
    default: break;
    }
    if(id>=Parked && id<VehicleCount) return Lots[id-Parked].pose;
    return {at::VX(-557.),at::VY(-3.)};
}

Outing Trip(int index)
{
    switch(index) {
    case 1:return {Aircraft,Game::Home(Aircraft)};
    case 2:return {Launch,Game::Home(Launch)};
    case 3:return {Striker,{874.,-87.}};                    // at the foot of the great bridge, ready for the sprint
    case 4:return {Rally,Stand("reis/nieuw")};
    case 5: { double yaw=0.; const Waypoint p=RoadAt(RoadOf("pas"),1560.,&yaw); return {Trail,{p.x-2.4*std::sin(yaw),p.y+2.4*std::cos(yaw),p.z,yaw}}; }      // on the mountain road, looking up to the winter village
    case 6:return {WestLakeBoat,Game::Home(WestLakeBoat)};
    case 7:return {EastLakeBoat,Game::Home(EastLakeBoat)};
    case 8:return {Striker,Stand("reis/oud")};
    case 10:return {Rio,Game::Home(Rio)};
    case 9:return {Striker,Game::Home(Striker)};
    case 11:return {Vehicle(Parked+34),Lots[34].pose};
    case 12:return {Vehicle(Parked+35),Lots[35].pose};
    case 13:return {Vehicle(Parked+37),Lots[37].pose};
    case 14:return {Vehicle(Parked+39),Lots[39].pose};
    case 15:return {Vehicle(Parked+42),Lots[42].pose};
    case 16:return {Vehicle(Parked+49),Lots[49].pose};
    case 17:return {Vehicle(Parked+45),Lots[45].pose};
    case 18:return {Vehicle(Parked+47),Lots[47].pose};
    case 19:return {Vehicle(Parked+48),Lots[48].pose};
    case 20:return {Vehicle(Parked+50),Lots[50].pose};
    case 21:return {Vehicle(Parked+51),Lots[51].pose};
    case 22:case 23:case 24:case 25:case 26:case 27:
        return {Vehicle(Parked+52+index-22),Lots[52+index-22].pose};
    default:return {Rally,Game::Home(Rally)};
    }
}

void Game::Travel(int index)
{
    if(index<0 || index>=TripCount) return;
    outing=index;
    space.Off(*this);
    rail.Off();
    fair.Off(); spel.Off();
    fair.Off();
    pencil.Off();
    dinos.Off(); dieren.Off(); werf.Off(); dorp.Off(); tocht.Off(); regie.Off(); speelkamer.Off(); klein.Off(); heldpak.Off(); LetGo();
    crash.Renew(*this);
    if(index==0 || index==1) { match=Match::Waiting; celebration=matchNotice=0.; }
    if(index==0) for(int i=1;i<VehicleCount;i++) if(i!=Garage && i!=active) fleet[i]=base[i];
    if(index==2 || index==0) { tender=Mooring; delivered=0.; }
    const auto trip=Trip(index);
    Pose p=trip.start;
    // A parked ride waits where Settle() stood it: on its mound, deck or summit.
    if(trip.ride>=Parked) p=base[trip.ride];
    fleet[trip.ride]=p;
    if (KindOf(trip.ride)==Kind::Boat) { p.x-=7.; p.z=Ground; }
    else {
        p.x-=4.*std::cos(p.yaw)-3.*std::sin(p.yaw);
        p.y-=4.*std::sin(p.yaw)+3.*std::cos(p.yaw);
        if(trip.ride>=Parked) p.z=Floor(p.x,p.y,p.z+2.);
    }
    fleet[Foot]=p;
    SetActive(Foot);
    splash=show=notice=0.;
    firstStop=touchedDown=didJump=false;
    convoyTime=flightTime=-1.;
    sound=Cue::Reset;
}

Game::Game()
{
    for (int i=0;i<VehicleCount;i++) {
        fleet[i]=base[i]=Home(Vehicle(i));
        present[i]=i!=Garage;
    }
    const int sport=FindModel("Sport"),boat=FindModel("Boat");
    model.fill(sport);
    model[Foot]=FindModel("Walker");
    model[Aircraft]=FindModel("Plane");
    model[Striker]=FindModel("SportGT");
    model[Trail]=FindModel("Buggy");
    model[Rio]=FindModel("Rio");
    model[Launch]=model[WestLakeBoat]=model[EastLakeBoat]=boat;
    for(int i=0;i<ParkedCount;i++) {
        int found=-1;
        for(const char* id:Lots[i].models) if(id && found<0) found=FindModel(id);
        model[Parked+i]=found<0?sport:found;
    }
    for(int i=0;i<VehicleCount;i++) paint[i]=ModelAt(model[i]).paint;
    ball={PitchX,0.,Ground+1.15};
    Settle();
    safe=Player();
}

void Game::AddPickup(Item kind,double x,double y,double z,double yaw)
{
    pickups.push_back({x,y,z,yaw,kind});
    if(kind==Item::Star) ++starTotal;
}

int Game::AddProp(Toy kind,double x,double y,double yaw,double size,int group,double z)
{
    Prop item;
    item.kind=kind; item.size=size; item.group=group;
    item.x=item.hx=x; item.y=item.hy=y; item.yaw=item.hyaw=yaw;
    item.z=item.hz=z>-999.?z:Floor(x,y,1000.);
    item.q=item.hq=body::Attitude(yaw,0.,0.);
    props.push_back(item);
    if(group>=int(groupClock.size())) groupClock.resize(group+1,-1.);
    return int(props.size())-1;
}

int Game::AddBarrel(double x,double y,double size,double z)
{
    return AddProp(Toy::Fuel,x,y,0.,size,-1,z);
}

// A fresh session in the same world. Scenery, pickup spots and toy homes stay,
// and so do the stars he already found.
void Game::Restart()
{
    Game fresh;
    Deepen(0); fresh.berth=berth;
    // The rooms stay furnished: their floors, stairs, pools, lifts and the things to do in them.
    fresh.walls=std::move(walls);
    fresh.stairs=std::move(stairs);
    fresh.basins=std::move(basins);
    fresh.windings=std::move(windings);
    fresh.chutes=std::move(chutes);
    fresh.spots=std::move(spots);
    fresh.bouncies=std::move(bouncies);
    fresh.drijf=drijf; fresh.drijf.mine=-1; fresh.kussen=kussen; fresh.kussen.Drop(); fresh.pan.stack=pan.stack; fresh.pan.best=pan.best; fresh.speel.have=speel.have;
    fresh.pickups=std::move(pickups);
    fresh.props=std::move(props);
    fresh.fires=std::move(fires);
    fresh.groupClock.assign(groupClock.size(),-1.);
    fresh.starTotal=starTotal;
    fresh.stars=stars;
    fresh.rescues=rescues;
    fresh.callTurn=callTurn;
    fresh.callFire=callFire;
    fresh.heliport=heliport;
    fresh.weather=weather;
    fresh.base=base;
    fresh.ball=ball;
    fresh.yards=std::move(yards);
    fresh.yards.Restart(fresh);
    for(auto& item:fresh.pickups) item.gone=0.;
    fresh.hooks=std::move(hooks);
    fresh.toybox=std::move(toybox); fresh.loads=std::move(loads);
    for(auto& toy:fresh.props) {
        toy.x=toy.hx; toy.y=toy.hy; toy.z=toy.hz; toy.yaw=toy.hyaw; toy.q=toy.hq;
        toy.vx=toy.vy=toy.vz=toy.rest=0.; toy.body=-1;
        toy.awake=toy.moved=false;
    }
    for(int i=0;i<int(fresh.fires.size());i++) fresh.fires[i].heat=i==callFire?-1.e9:1.;
    for(int i=Parked;i<VehicleCount;i++) fresh.fleet[i]=fresh.base[i];
    // His dog comes along, and the beasts and the gulls live on.
    fresh.pet=std::move(pet);
    fresh.dinos=std::move(dinos); fresh.dinos.Off(); fresh.dieren=std::move(dieren); fresh.dieren.Off(); fresh.werf=std::move(werf); fresh.werf.Off();
    pencil.Lift(*this); fresh.pencil=std::move(pencil); fresh.pencil.Off();      // what he drew stays
    fresh.dorp=std::move(dorp); fresh.dorp.Off();
    fresh.tocht=std::move(tocht); fresh.tocht.Off();
    fresh.blokken=std::move(blokken); fresh.blokken.Off();
    fresh.speelkamer=std::move(speelkamer); fresh.speelkamer.Off();
    fresh.regie=std::move(regie); fresh.regie.Restart();
    fresh.fair=fair; fresh.fair.Off();           // the rides turn on, and what he won stays won
    fresh.spel=spel; fresh.spel.Off();
    fresh.herds=std::move(herds);
    fresh.gulls=std::move(gulls);
    fresh.mates=std::move(mates);
    fresh.mates.Restart();
    fresh.kerst=std::move(kerst); fresh.kerst.Restart();
    fresh.keeper.ball=keeper.ball; fresh.keeper.Restart();
    fresh.stadion=std::move(stadion); fresh.stadion.Restart();
    fresh.crash=std::move(crash);
    fresh.crash.Renew(fresh);
    fresh.crash.Clear(fresh);
    fresh.toybox.Moved(fresh);
    *this=std::move(fresh);
}

namespace
{
// ---- Never stuck. Where he or a ride may be put down, and whether there is a way on from there.
// The steps follow Move(): up a kerb, down a drop, and never through a wall.
// Rides of round six that drive into the water and go on (of the flying car the wheels come first, as before).
bool Wades(const Model& m) { return m.wagen && m.wagen->floats && m.kind==Kind::Car; }
struct Refuge
{
    enum class Going : uint8_t { Shut, On, Water };
    const Game& g;
    const Kind kind;
    const bool foot, boat;
    bool wings=false;        // a flying car also leaves straight up
    bool open=false;         // came from the air: only under the open sky
    bool mud=false;          // a hovercraft, a bath tub: it floats, so the beach and the mud flats are as good as a meadow
    double reach, radius, nose;
    double run=50.;          // what a plane needs to take off
    bool lanes=true;         // with its wings clear of everything, and a helicopter with nothing right before its nose
    const double size;
    int mover=-1;            // the ride that is put down, so that it can stay clear of the others
    double beam=0.;          // half its width, when it only has to fit where it already is
    double dry=2.4;          // how high the ground must lie: behind the beach, but on a mud flat as wide as a field just out of the waves
    std::vector<Waypoint> dead;      // looked at before, and they lead nowhere
    const Pose* stuck=nullptr;       // only where no wall stands in between, seen from above the furniture

    Refuge(const Game& game,Kind what,double length):g(game),kind(what),foot(what==Kind::Walk),boat(what==Kind::Boat),
        reach(foot?1.:max(boat?4.5:2.6,length*(boat?.5:.3))),radius(foot?.3:what==Kind::Plane?1.9:length>8.?2.6:length>5.2?1.9:1.6),nose(min(length*.5,20.)-.5),size(length) {}

    // The slides and lifts that take him along as soon as he stands there.
    bool Carries(double x,double y,double z,double within) const
    {
        for(const Chute& c:g.chutes) {
            if(c.called) continue;
            const auto at=[&](const Waypoint& w) { return std::hypot(x-w.x,y-w.y)<within && abs(z-w.z)<1.4; };
            if(at(c.line.front()) || (c.lift && at(c.line.back()))) return true;
        }
        return false;
    }
    // Room above his head: not below a stair, where its low end shuts him in.
    bool Head(double x,double y,double z) const
    {
        for(const Stair& s:g.stairs) {
            const double dx=s.x1-s.x0,dy=s.y1-s.y0,flat=std::hypot(dx,dy);
            if(flat<.1 || abs(x-s.x0)>flat+s.half || abs(y-s.y0)>flat+s.half) continue;
            const double t=((x-s.x0)*dx+(y-s.y0)*dy)/(flat*flat),h=s.z0+(s.z1-s.z0)*t;
            if(t>=0. && t<=1. && abs((x-s.x0)*dy-(y-s.y0)*dx)<=s.half*flat && h>z+.1 && h<z+2.1) return false;
        }
        return true;
    }
    // In a pool; but the thin water on a salt lake he stands in with dry knees.
    bool Wet(double x,double y,double z) const { const Basin* q=g.Pool(x,y,z+.1); return q && !(q->lake && z>=q->level-.5); }
    Going Walk(Waypoint& p,double x,double y,double wide) const
    {
        const Waypoint start=p;
        const int parts=max(1,int(std::ceil(std::hypot(x-p.x,y-p.y)/.5)));
        for(int k=1;k<=parts;k++) {
            Pose from; from.x=p.x; from.y=p.y; from.z=p.z;
            const double qx=start.x+(x-start.x)*k/parts,qy=start.y+(y-start.y)*k/parts;
            const double f=g.Floor(qx,qy,p.z);
            if(f>p.z+.55 || !Head(qx,qy,f) || g.Hits(from,qx,qy,p.z-f>.38?p.z:f,wide,true)) return Going::Shut;
            if(!foot) {
                if(f<.2) return Going::Water;
                if(Wet(qx,qy,f)) return Going::Shut;
            }
            p={qx,qy,f};
        }
        return Going::On;
    }
    // How far he gets straight ahead, with dry feet.
    double Run(double x,double y,double z,double yaw,double most,double wide) const
    {
        Waypoint p{x,y,z};
        double far=0.;
        while(far<most && Walk(p,x+std::cos(yaw)*(far+2.),y+std::sin(yaw)*(far+2.),wide)==Going::On) far+=2.;
        return far;
    }
    // Can he get well away from here? Straight on in some direction, or else round the corners.
    bool Dead(double x,double y,double z) const { for(const Waypoint& d:dead) if(abs(d.x-x)<1. && abs(d.y-y)<1. && abs(d.z-z)<1.) return true; return false; }
    bool Leads(double x,double y,double z)
    {
        if(Dead(x,y,z)) return false;
        const double far=foot?30.:60.,room=12.;
        for(int k=0;k<16;k++) {
            const double a=Tau*(k*7%16)/16.;
            Waypoint p{x,y,z};
            Going got=Going::On;
            double gone=0.;
            while(gone<far && got==Going::On) { gone+=3.; got=Walk(p,x+std::cos(a)*gone,y+std::sin(a)*gone,radius); }
            if(got==Going::On || (got==Going::Water && gone>room)) return true;
        }
        // Round the corners, always on from the spot that is furthest away.
        const double step=foot?.7:1.4;
        const int half=int(far/step)+1,row=2*half+1;
        std::vector<uint8_t> seen(size_t(row)*row);
        struct Cell { double gone,z; int i,j; };
        const auto nearer=[](const Cell& a,const Cell& b) { return a.gone<b.gone; };
        const auto storey=[&](double height) { return uint8_t(1u<<(unsigned(int(std::floor((height-z)/2.4+.5))+64)&7u)); };
        std::vector<Cell> todo{{0.,z,half,half}};
        const size_t known=dead.size();
        bool water=false;
        double most=0.;
        while(!todo.empty()) {
            std::pop_heap(todo.begin(),todo.end(),nearer);
            const Cell c=todo.back();
            todo.pop_back();
            const double cx=x+(c.i-half)*step,cy=y+(c.j-half)*step;
            most=max(most,c.gone);
            if(c.gone>=far || (water && most>room) || (foot && c.gone>0. && Carries(cx,cy,c.z,1.))) { dead.resize(known); return true; }
            dead.push_back({cx,cy,c.z});
            static constexpr int Side[8][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
            for(const auto& s:Side) {
                const int i=c.i+s[0],j=c.j+s[1];
                if(i<0 || j<0 || i>=row || j>=row || (seen[size_t(j)*row+i]&storey(c.z))) continue;
                Waypoint p{cx,cy,c.z};
                const Going got=Walk(p,x+(i-half)*step,y+(j-half)*step,radius);
                water|=got==Going::Water;
                if(got!=Going::On) continue;
                uint8_t& mark=seen[size_t(j)*row+i];
                if(mark&storey(p.z)) continue;
                mark=uint8_t(mark|storey(p.z));
                todo.push_back({std::hypot((i-half)*step,(j-half)*step),p.z,i,j});
                std::push_heap(todo.begin(),todo.end(),nearer);
            }
        }
        return false;
    }
    // The real outline of that ride, wings and all, standing there. And how far a plane can roll from there before a wing touches something.
    bool Sunken(double x,double y,double z,double yaw) const
    {
        if(mover<0) return false;
        Pose p; p.x=x; p.y=y; p.z=z; p.yaw=yaw;
        return Buried(g,Vehicle(mover),p)>.03;
    }
    // Trees he could only leave by breaking them: where it stands, or right before its nose.
    bool Wooded(double x,double y,double z,double yaw) const
    {
        if(mover<0) return false;
        Pose p; p.z=z; p.yaw=yaw;
        for(double far:{0.,2.5,5.}) { p.x=x+std::cos(yaw)*far; p.y=y+std::sin(yaw)*far; if(Rooted(g,Vehicle(mover),p)) return true; }
        return false;
    }
    double Lane(double x,double y,double z,double yaw,double most) const
    {
        double far=0.;
        while(far<most) {
            const double qx=x+std::cos(yaw)*(far+1.5),qy=y+std::sin(yaw)*(far+1.5);
            z=g.Floor(qx,qy,z+.2);
            if(Sunken(qx,qy,z,yaw)) break;
            far+=1.5;
        }
        return far;
    }
    bool Sky(double x,double y,double z,bool here) const { return !InTunnel(x,y,z) && !g.Obstructed(x,y,z+.2,here?beam:reach,80.); }
    // Does its whole length fit, this way round?
    bool Fits(double x,double y,double z,double yaw,bool here) const
    {
        const double wide=here?beam:1.;
        for(double d=here?nose+.5-wide:nose;d>(here?-.1:reach);d-=here?1.:2.5) for(double s:{-1.,1.})
            if(g.Obstructed(x+s*d*std::cos(yaw),y+s*d*std::sin(yaw),z+.2,wide)) return false;
        return true;
    }
    // Just off the ground: how far it can fly straight on.
    double Air(double x,double y,double z,double yaw,double most) const
    {
        double far=0.;
        while(far<most && !g.Obstructed(x+std::cos(yaw)*(far+3.),y+std::sin(yaw)*(far+3.),z+2.,reach*.8,4.)) far+=3.;
        return far;
    }
    // With full throttle, up and away: over a garden wall, but not into a house.
    bool Climbs(double x,double y,double z,double yaw) const
    {
        // A plane is off the ground after some forty metres, and then it takes a while.
        if(kind==Kind::Plane) for(double d=50.;d<=150.;d+=10.) { if(g.Obstructed(x+std::cos(yaw)*d,y+std::sin(yaw)*d,z+1.+(d-45.)*.3,5.,6.)) return false; }
        else for(double d=3.;d<=15.;d+=3.) if(g.Obstructed(x+std::cos(yaw)*d,y+std::sin(yaw)*d,z+2.+d,reach*.8,4.)) return false;
        return true;
    }
    // One of his other rides stands there. The very big ones do not mind.
    bool Crowded(double x,double y,double z,double yaw) const
    {
        if(mover<0 || size>26.) return false;
        Body2 me;
        me.x=x; me.y=y; me.z=z; me.yaw=yaw; me.halfL=size*.5+.2; me.halfW=clamp(size*.2,1.1,1.8)+.2;
        for(int v=1;v<VehicleCount;v++) {
            const Pose& p=g.fleet[v];
            if(v==mover || !g.present[v] || abs(p.x-x)>40. || abs(p.y-y)>40.) continue;
            const Model& m=g.Ride(Vehicle(v));
            Body2 other;
            other.x=p.x; other.y=p.y; other.z=p.z; other.yaw=p.yaw; other.halfL=m.length*.5;
            other.halfW=g.KindOf(Vehicle(v))==Kind::Plane?1.6:m.width*.5;
            Contact touch;
            if(Touching(me,other,touch)) return true;
        }
        return false;
    }
    bool Stands(double x,double y,double z,bool here) const
    {
        // Above the beach, or on a jetty.
        if(z<=(mud?.3:here && !foot?.9:dry) && !(foot && z>=1. && z>Surface(x,y)+.5)) return false;      // who waits on the beach already is fine there
        if(reach>6. && !here && g.Obstructed(x,y,z+.2,3.)) return false;       // something right at its middle: no need to feel for its wings
        if(Wet(x,y,z) || !Head(x,y,z) || (foot && Carries(x,y,z,2.3))) return false;
        // Level enough, and no corner over an edge.
        const double e=foot?.5:2.,drop=foot?.5:1.1;
        double h[4];
        for(int k=0;k<4;k++) {
            const double qx=x+(k==0?e:k==1?-e:0.),qy=y+(k==2?e:k==3?-e:0.);
            h[k]=g.Floor(qx,qy,z+.2);
            if(abs(h[k]-z)>drop) return false;
            // Not on the bank of a moat with its wheels under the water that begins right beside it.
            if(!foot) if(const Basin* q=g.Pool(qx,qy,h[k]+.1);q && !q->lake && z<q->level-.3) return false;
        }
        if(abs(h[0]-h[1])>.8*e || abs(h[2]-h[3])>.8*e) return false;
        for(double s:{-1.,1.}) if(reach>3.5 && (g.Floor(x+s*reach,y,z+.2)<.6 || g.Floor(x,y+s*reach,z+.2)<.6)) return false;
        // Wings stay clear of the walls as well.
        return here || !g.Obstructed(x,y,z+.2,kind==Kind::Plane?max(reach,(nose+.5)*.9):reach);
    }
    // Deep enough, and beside the piers and jetties instead of below them.
    bool Deep(double x,double y) const
    {
        for(double dx:{-reach,0.,reach}) for(double dy:{-reach,0.,reach}) if(Terrain(x+dx,y+dy)>=-1.1) return false;
        return true;
    }
    bool Hull(double x,double y,double yaw) const
    {
        const double side=clamp((nose+.5)*.34,1.2,4.);
        for(double d=-nose;d<=nose;d+=max(1.,nose*.25)) {
            const double qx=x+d*std::cos(yaw),qy=y+d*std::sin(yaw);
            if(Surface(qx,qy)>.2 || g.Obstructed(qx,qy,.13,side)) return false;
        }
        return true;
    }
    double Sail(double x,double y,double yaw,double most) const
    {
        double far=0.;
        while(far<most && Terrain(x+std::cos(yaw)*(far+6.),y+std::sin(yaw)*(far+6.))< -1.1 &&
              !g.Obstructed(x+std::cos(yaw)*(far+6.),y+std::sin(yaw)*(far+6.),.13,2.)) far+=6.;
        return far;
    }
    // The bow at open water, keeping his own heading when that is as good and when he fits that way: `lies` is how he was put down.
    double Seaward(double x,double y,double yaw,double lies) const
    {
        const auto fits=[&](double way) { return Hull(x,y,way) && !Sunken(x,y,Afloat,way); };
        double best=fits(yaw)?yaw:lies,room=Sail(x,y,best,90.);
        for(int k=1;k<16 && room<90.;k++) {
            const double other=yaw+Tau*((k+1)/2)/16.*(k%2?1.:-1.),clear=Sail(x,y,other,90.);
            if(clear>room*1.25+3. && fits(other)) { best=other; room=clear; }
        }
        return Wrap(best);
    }
    // From the seat to where he would stand: no wall in between?
    bool Door(const Pose& seat,const Pose& stand) const
    {
        const double z=max(seat.z,stand.z)+(g.Sailing()?.95:.1);          // out of a boat he climbs over the railing of a jetty
        const int parts=max(1,int(std::ceil(Distance(seat,stand)/.15)));
        Pose from=seat;
        for(int k=1;k<=parts;k++) {
            const double x=seat.x+(stand.x-seat.x)*k/parts,y=seat.y+(stand.y-seat.y)*k/parts;
            if(g.Hits(from,x,y,z,.1,true)) return false;
            from.x=x; from.y=y;
        }
        return true;
    }
    bool Walled(const Pose& a,double x,double y,double z) const
    {
        const int parts=max(1,int(std::ceil(std::hypot(x-a.x,y-a.y)/.2)));
        for(int k=1;k<=parts;k++) if(g.Obstructed(a.x+(x-a.x)*k/parts,a.y+(y-a.y)*k/parts,z,.05,.2)) return true;
        return false;
    }
    // A spot that suits him, and a heading he can leave by. His own heading when that is as good.
    bool Takes(double x,double y,double z,double& yaw,bool here)
    {
        const auto turned=[&](int k) { return Wrap(yaw+Tau*((k+1)/2)/16.*(k%2?1.:-1.)); };
        if(boat) {
            if(!Deep(x,y) || (wings && g.Obstructed(x,y,.13,2.,80.))) return false;
            const bool lies=Hull(x,y,yaw) && !Sunken(x,y,Afloat,yaw);
            for(int k=0;k<16;k++) if((lies || Hull(x,y,turned(k))) && !Sunken(x,y,Afloat,turned(k)) && Sail(x,y,turned(k),36.)>=36.) { if(!lies) yaw=turned(k); return !Crowded(x,y,Afloat,yaw); }
            return false;
        }
        if(!Stands(x,y,z,here)) return false;
        if(open && !Sky(x,y,z,here)) return false;
        if(foot) return Leads(x,y,z);
        if(kind==Kind::Car && !wings && Dead(x,y,z)) return false;          // that room was looked at before and has no way out: no need to try sixteen headings there
        if((kind==Kind::Heli || kind==Kind::Plane) && !Sky(x,y,z,here)) return false;
        // Not with its nose against a wall or over the water, when it can just as well stand the other way.
        // Anything with wings also needs room to get off the ground. Whoever only asks for a place keeps his heading.
        const double most=kind==Kind::Plane?50.:here?nose+4.:kind==Kind::Heli?24.:nose+12.;
        double way=yaw,best=-1.;
        for(int k=0;k<(mover<0?1:16) && best<most;k++) {
            if(!Fits(x,y,z,turned(k),here) || (!here && (Sunken(x,y,z,turned(k)) || Wooded(x,y,z,turned(k))))) continue;
            if(kind==Kind::Heli && lanes && !here && mover>=0 && !Climbs(x,y,z,turned(k))) continue;
            const double lane=kind==Kind::Plane && lanes && run>0.?(Climbs(x,y,z,turned(k))?Lane(x,y,z,turned(k),most):0.):1e9;
            const double far=lane<run?0.:kind==Kind::Heli?Air(x,y,z,turned(k),most):Run(x,y,z,turned(k),most,here?beam:min(radius,1.9));
            if(far>best+(k?3.:0.)) { best=far; way=turned(k); }
        }
        if(best<(mover<0?0.:kind==Kind::Heli?0.:kind==Kind::Plane?run:here?nose+1.:max(nose+5.,10.))) return false;      // ten metres to drive off, or it waits further on: not between the benches of a hall
        if(kind==Kind::Car && !(wings && Sky(x,y,z,here)) && !Leads(x,y,z)) return false;
        if(Crowded(x,y,z,way)) return false;
        yaw=way;
        return true;
    }
    // Search outwards. First on his own level, so that he stays on the deck or the floor where he was.
    bool Nearest(const Pose& around,Pose& spot)
    {
        // Out of the water means onto the edge of it.
        double level=foot?max(around.z,.5):around.z;
        const Basin* pool=Wet(around.x,around.y,around.z)?g.Pool(around.x,around.y,around.z+.1):nullptr;
        if(pool) level=max(level,pool->level+.5);
        const bool aloft=!pool && level-g.Floor(around.x,around.y,level+.2)>3.;
        open=open || (aloft && !foot);
        for(int ring=0;ring<=(stuck?8:kind==Kind::Plane && run>0.?80:220);ring++) {
            // Small steps close by, and about half a kilometre in the end.
            const double r=boat?ring*5.:foot?ring*1.4+max(0,ring-40)*1.22:ring*2.4;
            dry=!ring?1.4:r<40.?2.4:1.5;
            const int spokes=ring?16:1;
            for(int k=0;k<spokes;k++) {
                const double a=around.yaw+Tau*k/spokes+ring*.37;
                const double x=around.x+r*std::cos(a),y=around.y+r*std::sin(a);
                if(Outward(x,y)>4700.) continue;
                // From high up in the air it is the ground that counts, or for a helicopter the roof right below.
                double z=Afloat;
                if(!boat) { z=g.Floor(x,y,(aloft && (ring || kind!=Kind::Heli)?Surface(x,y):level)+.2); z=g.Floor(x,y,z+.2); }
                // Not up a cliff because that happens to be near on the map: then rather further along its foot.
                if(!boat && !aloft && abs(z-level)>10.+r) continue;
                if(stuck && (abs(z-stuck->z)>3. || Walled(*stuck,x,y,max(stuck->z,z)+2.))) continue;
                // On a bank that goes on up he would only roll back in: the dry side of it.
                if(pool && !foot && z<pool->level-.05 && Surface(x+6.*std::cos(a),y+6.*std::sin(a))>pool->level) continue;
                double yaw=around.yaw;
                if(!Takes(x,y,z,yaw,!ring && beam>0.)) continue;
                spot=around;
                spot.x=x; spot.y=y; spot.z=z; spot.yaw=yaw;
                spot.pitch=spot.bank=spot.speed=spot.vz=0.;
                return true;
            }
        }
        return false;
    }
    Pose Find(const Pose& around)
    {
        Pose spot;
        if(Nearest(around,spot)) return spot;
        if(lanes && (kind==Kind::Plane || kind==Kind::Heli)) { lanes=false; if(Nearest(around,spot)) return spot; }
        run=0.;      // no room for a take-off anywhere near: then just a spot to stand
        return kind==Kind::Plane && Nearest(around,spot)?spot:Game::Home(foot?Foot:boat?Launch:Rally);
    }
};
}

Vehicle Game::Nearby() const
{
    Vehicle best=Foot;
    double nearest=11.;
    for (int i=1;i<VehicleCount;i++) {
        if(!present[i] || (Swimming() && fleet[i].z>1.3+max(0.,crest))) continue;
        // Long vehicles can be boarded anywhere along their side.
        // (A ship to the end of her hull: he steps off where the quay is nearest, and that can be well before her bow.)
        const double reach=max(0.,ModelAt(model[i]).length*.5-(ModelAt(model[i]).kind==Kind::Boat?0.:2.4));
        const double d=max(0.,Distance(Player(),fleet[i])-reach);
        if (d<nearest && abs(Player().z-fleet[i].z)<5. && !WalledOff(fleet[i],ModelAt(model[i]).length)) { best=Vehicle(i); nearest=d; }
    }
    return best;
}

// Nobody gets into a car that stands on the other side of a house wall. Only what is higher than he is counts (a
// hedge, a rail and a quay do not), and only when nose, middle and tail are all behind it, so that a post never matters.
bool Game::WalledOff(const Pose& ride,double length) const
{
    const Pose& he=Player();
    const double eye=max(he.z,ride.z)+1.95;
    for(const double part:{0.,.42,-.42}) {
        const double x=ride.x+std::cos(ride.yaw)*length*part,y=ride.y+std::sin(ride.yaw)*length*part;
        const double far=std::hypot(x-he.x,y-he.y);
        bool shut=false;
        // Not the last bit: a ride can stand with its side against a wall.
        for(double gone=.3;gone<far-1.3 && !shut;gone+=.25) shut=Obstructed(he.x+(x-he.x)*gone/far,he.y+(y-he.y)*gone/far,eye,.02,.1);
        if(!shut) return false;
    }
    return true;
}

bool Game::Besides(double x,double y,double z,double radius,double tall) const
{
    return rail.Solid(x,y,z,radius) || rail.hef.Solid(x,y,z,radius) || toybox.Solid(x,y,z,radius,tall) || dinos.Solid(x,y,z,radius,tall) || dieren.Solid(x,y,z,radius,tall) || schat.Solid(*this,x,y,z,radius,tall) || stadion.Solid(x,y,z,radius) || werf.Solid(x,y,z,radius,tall) || dorp.Solid(x,y,z,radius,tall) || tocht.Solid(x,y,z,radius,tall) || blokken.Solid(x,y,z,radius,tall) || space.Solid(x,y,z,radius,tall) || pencil.Solid(x,y,z,radius,tall) || regie.Solid(x,y,z,radius,tall) || speelkamer.Solid(x,y,z,radius,tall);
}
bool Game::Obstructed(double x,double y,double z,double radius,double tall) const
{
    bool found=Besides(x,y,z,radius,tall);
    crash.Walls(walls).Near(x,y,radius,[&](int i) {
        if(found) return;
        const Block& b=walls[i];
        found=b.At(z,tall) && !(tall>1. && b.deck && b.top<=z+.55) && b.Touches(x,y,radius);
    });
    return found;
}

// The filling under a stair is a pile of blocks, and the front of each sticks out a little above
// the slope where he touches it. Whoever walks on the stair has nothing to do with them.
static bool UnderStair(const std::vector<Stair>& stairs,const Block& b,double x,double y,double z)
{
    if(b.top>z+.3) return false;
    double nearX=0.,nearY=0.;
    b.Nearest(x,y,nearX,nearY);
    for(const Stair& s:stairs) {
        const double runX=s.x1-s.x0,runY=s.y1-s.y0,flat=std::hypot(runX,runY);
        if(flat<.1 || abs(x-s.x0)>flat+s.half || abs(y-s.y0)>flat+s.half) continue;
        const auto slope=[&](double qx,double qy,double& high) {
            const double t=((qx-s.x0)*runX+(qy-s.y0)*runY)/(flat*flat);
            high=s.z0+(s.z1-s.z0)*t;
            return t>=0. && t<=1. && abs((qx-s.x0)*runY-(qy-s.y0)*runX)/flat<=s.half+.01;
        };
        double here=0.,there=0.;
        if(slope(x,y,here) && z>here-.1 && slope(nearX,nearY,there) && b.top<=there+.02) return true;
    }
    return false;
}

// How deep a circle is in the solid things round it, or 0.
double Game::Sunk(double x,double y,double z,double radius) const
{
    double deep=0.;
    crash.Walls(walls).Near(x,y,radius,[&](int i) {
        const Block& b=walls[i];
        if(b.At(z) && !(b.deck && b.top<=z+.55) && !(radius<.5 && b.top<=z+.55 && b.halfX>2.2 && b.halfY>2.2)) deep=max(deep,radius-b.Away(x,y));
    });
    return deep;
}

bool Game::Hits(const Pose& from,double x,double y,double z,double radius,bool built,bool rides) const
{
    bool found=(built && toybox.Solid(x,y,z,radius,1.6,&from)) || dinos.Solid(x,y,z,radius,1.6,&from) || dieren.Solid(x,y,z,radius,1.6,&from) || schat.Solid(*this,x,y,z,radius,1.6,&from) || stadion.Solid(x,y,z,radius,&from) || rail.hef.Solid(x,y,z,radius,&from) || werf.Solid(x,y,z,radius,1.6,&from) || dorp.Solid(x,y,z,radius,1.6,&from) || tocht.Solid(x,y,z,radius,1.6,&from) || blokken.Solid(x,y,z,radius,1.6,&from) || space.Solid(x,y,z,radius,1.6,&from) || pencil.Solid(x,y,z,radius,1.6,&from) || regie.Solid(x,y,z,radius,1.6,&from) || speelkamer.Solid(x,y,z,radius,1.6,&from);
    const bool walker=radius<.5;     // every ride is wider
    double sunk=-1.;                 // how deep he is in what he touches already: looked up when it matters
    crash.Walls(walls).Near(x,y,radius,[&](int i) {
        const Block& b=walls[i];
        if (found || !b.At(z) || (b.deck && b.top<=z+.55)) return;
        // A hair less than its size against what stands askew: whoever slides along it touches it no more than a straight wall.
        if (!b.Touches(x,y,b.turn.angle!=0.?radius-1.e-7:radius)) return;
        // On foot he steps onto whatever Floor() would let him stand on.
        if (walker && ((b.top<=z+.55 && b.halfX>2.2 && b.halfY>2.2) || UnderStair(stairs,b,x,y,z))) return;
        // Standing on the roof or already overlapping: only block moving deeper in. (Not what hangs over his head: uphill under an overhang he would walk up into the rock.)
        if (b.Leaves(from.x,from.y,x,y,radius) && !(walker && b.firm && z>from.z && b.low>from.z+1.2 && !b.At(from.z))) return;
        // The next piece of a row he leans on already is no new wall: no deeper than he is in the one before it, he goes on.
        if (b.turn.angle!=0.) {
            if(sunk<0.) sunk=min(.12,Sunk(from.x,from.y,z,radius));
            if(radius-b.Away(x,y)<=sunk+1e-6 && b.Away(from.x,from.y)>0.) return;
        }
        found=true;
    });
    // The trains and what stands beside the line; once inside, he may always move out.
    // Already against it, only further in is shut.
    if(!found && rail.Solid(x,y,z,radius)) for(double part:{1.,.75,.5,.25,.05}) {
        const double body=part<1.?part*min(radius,1.):radius;
        if(rail.Solid(x,y,z,body) && !rail.Solid(from.x,from.y,z,body)) { found=true; break; }
        if(part<.1) found=UnderPlatform(x,y,z)>UnderPlatform(from.x,from.y,z)+1e-9;
    }
    return found || (walker && (crash.Post(from,x,y,z,radius) || (rides && crash.Parked(*this,from,x,y,z,radius))));
}

// The turned blocks that shut a place to him: the way out of each and how deep it is, the deepest first. Three at the most.
int Game::Askance(const Pose& from,double x,double y,double z,double radius,double (&out)[3][3]) const
{
    int count=0;
    const bool walker=radius<.5;
    int seen[8],looked=0;
    crash.Walls(walls).Near(x,y,radius,[&](int i) {
        const Block& b=walls[i];
        if(b.turn.angle==0. || !b.At(z) || (b.deck && b.top<=z+.55) || !b.Touches(x,y,radius)) return;
        if(walker && ((b.top<=z+.55 && b.halfX>2.2 && b.halfY>2.2) || UnderStair(stairs,b,x,y,z))) return;
        for(int k=0;k<looked;k++) if(seen[k]==i) return;
        if(looked<8) seen[looked++]=i;
        // Out from the place on it that is nearest to where he was: he was outside of it.
        double px,py;
        b.Nearest(from.x,from.y,px,py);
        double nx=from.x-px,ny=from.y-py,size=std::hypot(nx,ny);
        if(size<1e-6) { nx=from.x-b.x; ny=from.y-b.y; size=max(1e-9,std::hypot(nx,ny)); }
        const double deep=radius-b.Away(x,y);
        int at=min(count,2);
        if(count==3 && out[2][2]>=deep) return;
        for(;at>0 && out[at-1][2]<deep;at--) for(int k=0;k<3;k++) out[at][k]=out[at-1][k];
        out[at][0]=nx/size; out[at][1]=ny/size; out[at][2]=deep;
        count=min(3,count+1);
    });
    return walker && active==Foot?crash.Parking(*this,x,y,z,radius,out,count):count;
}

double Game::Floor(double x,double y,double z) const
{
    double f=RailFloor(x,y,z,Surface(x,y))+yards.Raised(x,y)+stadion.Raised(x,y);
    // A pool is dug into the ground.
    for(const Basin& b:basins)
        if(abs(x-b.x)<b.halfX && abs(y-b.y)<b.halfY && f>b.level-b.depth && f<b.level+.8 && z>b.level-b.depth-.6) f=b.level-b.depth;
    crash.Walls(walls).Near(x,y,0.,[&](int i) {
        const Block& b=walls[i];
        // Two floors that meet leave no gap: exactly on the seam he stands on one of them.
        if (b.top>f && b.top<=z+.6 && (b.deck || (b.halfX>2.2 && b.halfY>2.2)) && b.Touches(x,y,1.e-5)) f=b.top;
    });
    if(!stairs.empty()) f=max(f,Steps(x,y,z,f));
    return blokken.Floor(x,y,z,tocht.Floor(x,y,z,dorp.Floor(x,y,z,toybox.Floor(x,y,z,space.Floor(x,y,z,werf.Floor(x,y,z,pencil.Floor(x,y,z,f)))))));
}

// The underside of whatever is above his head, for when he goes up.
double Game::Roof(double x,double y,double z) const
{
    double low=InTunnel(x,y,z)?TunnelTop(x,y):1.e9;
    if(const double deck=Surface(x,y);deck>z+2.2 && deck-Terrain(x,y)>3.) low=min(low,deck-.8);      // below a bridge
    crash.Walls(walls).Near(x,y,0.,[&](int i) {
        const Block& b=walls[i];
        if (b.low<low && b.low>z+1. && b.top>z+1.6 && b.Touches(x,y)) low=b.low;
    });
    if(active==Foot) low=min(low,crash.Under(*this,x,y,z));               // below the wing of a plane that is parked there
    return low;
}

// Down on something soft: up he goes again. With the key held (or pressed just before) higher every time, by itself lower every time.
bool Game::BounceUp(Pose& p,double fell,const Control& c)
{
    const Bouncy* on=nullptr;
    for(const Bouncy& b:bouncies) if(abs(p.z-b.top)<.12 && abs(p.x-b.x)<b.halfX && abs(p.y-b.y)<b.halfY) { on=&b; break; }
    if(!on || swim || fell<1.6) { bouncesInRow=0; return false; }
    const bool wants=c.up>.5 || jumpAsked>0.;
    const double most=on->most*(bounceMates>0?1.14:1.);          // together they go higher
    const double up=wants?min(most,max(6.9,fell)*max(on->keep,.9)+on->lift):min(most,fell*on->keep);
    jumpAsked=0.;
    if(up<1.5) { bouncesInRow=0; return false; }
    p.vz=up; airborne=true; airTime=0.;
    ++bounced; ++bouncesInRow; bouncedOn=on->kind; bouncedHard=up;
    // High enough: head over heels, forwards when he moves and backwards when he stands still. Never two in a row.
    if(on->kind==0 && wants && up>10.5 && bouncesInRow%2==0) { salto=1.; saltoTime=2.*up/(16.*Lekker::Gravity(lekker.Balloons(*this)))*.82; saltoWay=p.speed>1.?1:-1; }
    return true;
}

// What carries his feet. He also stands on a table, a bench or a low wall he jumped onto, instead of sinking into it.
double Game::Stand(double x,double y,double z) const
{
    double f=Floor(x,y,z);
    crash.Walls(walls).Near(x,y,0.,[&](int i) {
        const Block& b=walls[i];
        if (b.top>f && b.top<=z+.02 && b.Touches(x,y)) f=b.top;
    });
    // On what stands there without a wall as well: a bench, a bale of hay. Not on a pole.
    crash.Posts(x,y,0.,[&](int,const Frail& p) {
        Block b{};
        if(p.z+p.high>f && p.z+p.high<=z+.02 && p.halfX>.12 && p.halfY>.12 && Crash::Upright(p,b) && b.halfX==p.halfX && b.Touches(x,y)) f=b.top;
    });
    return max(f,bodies.Top(x,y,z));        // and on a crate, as long as that stays put
}

// Search outwards for a spot that suits the ride: open water for boats, firm ground clear of scenery
// for everything else, and always with a way on from there. He never comes back in a closed room,
// behind a wall or at the bottom of a pool.
Pose Game::Place(Kind kind,const Pose& around,double size,int mover,std::vector<Waypoint>* dead) const
{
    Refuge way(*this,kind,size);
    way.mover=mover;
    if(dead) way.dead.swap(*dead);         // what a search close by found shut a moment ago
    if(mover>=0) way.lanes=false;          // where all of it fits, and near him: a plane still gets its fifty metres, not a whole lane as wide as its wings
    const Pose found=way.Find(around);
    if(dead) way.dead.swap(*dead);
    return found;
}

// Swap into any ride on the spot. Staying in the same family keeps the motion,
// so changing aircraft in flight simply carries on flying.
// Every place where he plays along with his keys holds him there itself. Whoever puts him somewhere else says so here, or it would pull him back across the whole map.
void Game::LetGo()
{
    hoist=0.; throne=0.; helming=reading.on=false;
    if(hockey.mine>=0) hockey.Leave();
    if(dek.does!=Dek::Nothing) dek.Stop(*this);
    if(golf.state!=Golf::Off) { golf.state=Golf::Off; golf.ball.on=false; }
    toneel.Stop(*this); speel.Stop(*this); kast.Stop(*this); slaap.bed=-1;
    if(drijf.mine>=0) drijf.Stop(*this);
}

void Game::Teleport(double x,double y,double yaw)
{
    // Looked at first: getting out of the rocket also puts him on his feet.
    const Kind now=KindOf(active);
    const bool flying=airborne && (now==Kind::Plane || now==Kind::Heli);
    space.Off(*this);
    rail.Off();
    fair.Off(); spel.Off();
    fair.Off();
    pencil.Off();
    dinos.Off(); dieren.Off(); werf.Off(); dorp.Off(); tocht.Off(); regie.Off(); speelkamer.Off(); klein.Off(); heldpak.Off(); LetGo();
    crash.Renew(*this);
    outing=-1; convoyTime=-1.;
    Pose to; to.x=x; to.y=y; to.yaw=yaw; to.z=Surface(x,y);
    const double speed=Player().speed;
    if(flying) {
        // He keeps flying, high enough to clear whatever stands there.
        double top=max(0.,to.z);
        for(double d=0.;d<=(now==Kind::Plane?240.:0.);d+=20.)
            crash.Walls(walls).Near(x+d*std::cos(yaw),y+d*std::sin(yaw),12.,[&](int i) { top=max(top,walls[i].top-(now==Kind::Plane?110.:40.)); });
        to.z=top+(now==Kind::Plane?150.:70.);
        to.speed=now==Kind::Plane?max(abs(speed),Ride().drive.top*.6):0.;
        fleet[active]=to;
        SetActive(active);
        if(now==Kind::Heli && Shifter()) Shift(Kind::Heli);      // SetActive looked at the ground far below and gave it its wheels back
        airborne=true; hold=to.z;
    } else {
        Refuge way(*this,Shifter()?(Surface(x,y)< -1.5?Kind::Boat:Kind::Car):now,Ride().length);
        way.wings=Shifter(); way.mover=active; way.mud=Wades(Ride());
        Pose spot; if(!blokken.Kom(to,spot,now,Ride().length)) spot=way.Find(to);
        // A boat without water nearby stays behind, and so does everything that ended up far away.
        if(active!=Foot && std::hypot(spot.x-x,spot.y-y)>320.) {
            fleet[active]=base[active];
            spot=Place(Kind::Walk,to);
            fleet[Foot]=spot;
            SetActive(Foot);
        } else { fleet[active]=spot; SetActive(active); }
    }
    splash=show=notice=0.;
    sound=Cue::Reset;
}

void Game::Summon(int index)
{
    if(space.Busy()) return;
    rail.Off();
    if(fair.Busy()) fair.Drop(*this);
    if(spel.busy) spel.Drop(*this);
    if(dinos.Busy()) dinos.Drop(*this);
    if(dieren.Busy()) dieren.Drop(*this);
    if(werf.Busy()) werf.Drop(*this);
    if(pencil.Busy()) pencil.Drop(*this);
    if(dorp.Busy()) dorp.Drop(*this);
    if(tocht.Busy()) tocht.Drop(*this);
    if(regie.Busy()) regie.Drop(*this);
    if(speelkamer.Busy()) speelkamer.Drop(*this);
    if(klein.Busy()) klein.Drop(*this);
    if(heldpak.Busy()) heldpak.Drop(*this);
    index=clamp(index,1,ModelCount()-1);
    const Kind next=ModelAt(index).kind;
    const Kind now=KindOf(active);
    const Pose here=Player();
    const bool magic=ModelAt(index).shifts;
    const bool flying=airborne && (now==Kind::Plane || now==Kind::Heli) && (next==Kind::Plane || next==Kind::Heli || magic);
    const bool same=now==next && active!=Foot;
    const double carried=same?here.speed:0.;
    if(active!=Foot && active!=Garage) fleet[active]=base[active];
    model[Garage]=index;                                   // its outline has to fit where it is put down
    Refuge way(*this,magic && Terrain(here.x,here.y)< -1.5 && here.z<2.?Kind::Boat:next,ModelAt(index).length);
    way.wings=magic; way.mover=Garage; way.mud=Wades(ModelAt(index));
    // High on the rocket tower or the control tower: his ride waits below at its foot, not somewhere on the way down.
    Pose from=here;
    if(!flying && here.z>Ground+8.) {
        if(std::hypot(here.x-RocketX,here.y-RocketY)<34.) { from.x=RocketX-62.; from.y=RocketY+14.; from.z=Ground; from.yaw=3.14159265; }
        else if(std::hypot(here.x-Toren::X,here.y-Toren::Y)<11.) { from.x=Toren::X-9.; from.y=Toren::Y-10.; from.z=Ground; from.yaw=3.14159265; }
    }
    Pose spot=flying?here:way.Find(from);
    if(!flying && way.boat) spot.yaw=way.Seaward(spot.x,spot.y,here.yaw,spot.yaw);
    spot.pitch=spot.bank=0.;
    spot.vz=0.;
    spot.speed=flying?here.speed:(same && !airborne?carried:0.);
    fleet[Garage]=spot;
    paint[Garage]=ModelAt(index).paint;
    present[Garage]=true;
    crash.condition[Garage]=1.;
    SetActive(Garage);
    if(flying) {
        airborne=true;
        hold=spot.z;
        if(magic) form[Garage]=Kind::Heli;
        if(next==Kind::Plane) fleet[Garage].speed=max(fleet[Garage].speed,ModelAt(index).drive.top*.6);
    }
    sound=Cue::Switch;
    notice=0.;
}

bool Game::CanExit() const
{
    // From a boat he can always jump into the water.
    return !(Aloft() || Sailing()) || !airborne;
}

double Game::Radius(Vehicle v) const
{
    return v==Foot?.28:clamp(Ride(v).width*.5,1.,1.7);
}

void Game::Settle()
{
    werf.Settle(*this);
    // The rides are put down before the last walls come (IslandSolid.cpp), and those keep clear of them: so also in the tests, which have
    // them all at once.
    std::vector<Block> late;
    while(!walls.empty() && walls.back().firm) { late.push_back(walls.back()); walls.pop_back(); }
    for(int i=Parked;i<VehicleCount;i++) {
        Pose& p=base[i];
        const Kind kind=KindOf(Vehicle(i));
        if(kind==Kind::Boat) {
            if(Terrain(p.x,p.y)>-.6 || Obstructed(p.x,p.y,1.,3.)) p=Place(kind,p);
        } else {
            // A lot may name a roof or a hill by its height. Zero means the road.
            p.z=p.z>Ground+.5?Floor(p.x,p.y,p.z+2.):Surface(p.x,p.y);
            bool clear=!Obstructed(p.x,p.y,p.z+.2,2.2);
            if(!clear && i>=Parked+61 && i<=Parked+64) {
                // His own bays have a workbench right beside them. There the car itself has to fit, not a circle around it.
                const Model& own=Ride(Vehicle(i));
                const double half=own.width*.5,out=max(0.,own.length*.5-half);
                clear=true;
                for(int k=-2;k<=2;k++)
                    clear=clear && !Obstructed(p.x+out*.5*k*std::cos(p.yaw),p.y+out*.5*k*std::sin(p.yaw),p.z+.2,half);
            }
            if(p.z<.6 || !clear) p=Place(kind,p);
            if(kind==Kind::Car) {
                // It waits the way it will stand when he gets in, also on a floor just above the road: no tipping or
                // rising the moment he does.
                p.z=Floor(p.x,p.y,p.z);
                const WheelStance stance=StandOnWheels(*this,p,Ride(Vehicle(i)),p.z);
                p.pitch=stance.pitch; p.bank=stance.bank;
            }
        }
        fleet[i]=p;
    }
    walls.insert(walls.end(),late.rbegin(),late.rend());
}

void Game::Announce(Toast what,int value)
{
    toast=what; toastValue=value; toastTime=3.4;
}

void Game::SetActive(Vehicle next)
{
    if(next!=active && hoist>0. && hoistArc>0.) fleet[active]=hoistTo;       // he gets out halfway the lift: it stands there already
    crash.Boarded(*this,next);
    active=next;
    motion={};
    towing=false; hitch=0.;
    flip=false; flipClock=airTime=boost=roll=0.;
    chute=skydive=siren=false;
    hose=-1; padBoost=hop=0.;
    run=Free;
    if (next==Aircraft) {
        flightTime=-1.;
        if(match==Match::Waiting && Distance(Player(),Home(Aircraft))<36.) {
            match=Match::Flying;
            matchNotice=3.1;
        }
    }
    if(next==Striker && match==Match::Arrived && Distance(Player(),Home(Striker))<124.) {
        match=Match::Driving;
        matchNotice=2.;
    }
    airborne=autoLand=guided=swim=false;
    tide=heave=crest=0.; riding=-1; aloft=Airs{};
    hulls[next].fresh=true; hulls[next].moored=false; hulls[next].nod=hulls[next].roll=hulls[next].turn=0.; hulls[next].wet=1.;
    if(Floater()) Shape(active);
    wagens.Board(*this);
    diver=Dives(active); sinking=0.;
    fathoms=diver && Player().z<-1.?Afloat-Player().z:0.; dives=fathoms>0.;
    hoist=hoistArc=wade=jam=0.;
    pause=splashTimer=0;
    hold=Player().z;
    safe=Player();
}

// Leave an aircraft in mid-air. The empty machine waits on the ground below.
void Game::Bail()
{
    const Vehicle ride=active;
    Pose jumper=fleet[ride];
    jumper.pitch=jumper.bank=0.;
    jumper.speed=min(jumper.speed,16.);
    jumper.vz=min(jumper.vz,0.);
    jumper.z-=1.6;
    // On the ground, not on the roof he happens to be over. Over the sea the flying car floats.
    Pose below=fleet[ride];
    below.z=Surface(below.x,below.y);
    const bool magic=Ride(ride).shifts;
    Refuge way(*this,!magic?KindOf(ride):below.z< -1.5?Kind::Boat:Kind::Car,Ride(ride).length);
    way.wings=magic; way.open=true; way.mover=ride;
    const Pose parked=way.Find(below);
    fleet[ride]=parked;
    if(Ride(ride).shifts || (Ride(ride).wagen && Ride(ride).wagen->floats)) Shape(ride);
    fleet[Foot]=jumper;
    SetActive(Foot);
    safe=parked;
    safe.x-=4.*std::cos(parked.yaw)-3.*std::sin(parked.yaw);
    safe.y-=4.*std::sin(parked.yaw)+3.*std::cos(parked.yaw);
    safe.z=Surface(safe.x,safe.y);
    if(safe.z<.6) safe=parked;
    airborne=skydive=true;
    Announce(Toast::Skydive,0);
    sound=Cue::Lift;
}

void Game::Interact()
{
    if (dieren.Busy()) { dieren.Use(*this); return; }           // on the back of an animal: nothing beside the road goes before getting off
    if (speelkamer.Use(*this)) return;                          // his toy car (IslandSpeelkamer.h)
    if (grip==2) { used=nook; return; }                         // the square of a controller: what stands here, and no ride
    if (klein.Use(*this)) return;
    if (space.Use(*this)) return;
    bool front=false;
    if (rail.aboard>=0) { rail.Leave(*this); return; }
    if (rail.Boardable(*this,front)>=0) { rail.Board(*this); return; }
    if (rail.AtLever(*this)>=0) { rail.Pull(*this); return; }
    if (fair.Use(*this) || spel.Use(*this)) return;
    if (rail.AtWheel(*this)) { rail.Crank(*this); return; }
    if (fair.Use(*this)) return;
    if (dinos.Use(*this) || dieren.Use(*this)) return;
    if (werf.Use(*this)) return;
    if (pencil.Use(*this)) return;
    if (dorp.Use(*this)) return;
    if (tocht.Use(*this) || blokken.Use(*this)) return;
    if (active==Foot) {
        if(airborne) {
            if(skydive) { skydive=false; chute=true; sound=Cue::Chute; }
            return;
        }
        const Vehicle next=Nearby();
        if (grip==1 && next!=Foot) { SetActive(next); sound=Cue::Switch; return; }            // and the triangle: the ride before anything beside it
        if (pet.strokable && (next==Foot || Distance(fleet[Foot],fleet[next])>Ride(next).length*.5+1.6) && pet.Stroke(*this)) return;
        if (next==Foot || (nook>=0 && Distance(fleet[Foot],fleet[next])>Ride(next).length*.5+1.6)) { used=nook; return; }
        SetActive(next);
        sound=Cue::Switch;
        return;
    }
    if (Aloft() && airborne) {
        const Pose& v=Player();
        if(v.z-Floor(v.x,v.y,v.z)>45.) { Bail(); return; }
        autoLand=true; notice=2.;
        return;
    }
    if (!CanExit()) { notice=2.; return; }
    if (airborne) return;
    Pose& v=fleet[active];
    v.speed=v.vz=0.;
    Pose exit=v;
    exit.bank=exit.pitch=0.;
    const double side=max(2.7,Ride().width*.5+1.5);
    Refuge way(*this,Kind::Walk,0.);
    bool level=true;
    auto clear=[&](double x,double y) {
        exit.x=x; exit.y=y;
        exit.z=Floor(x,y,v.z+(Sailing() && dino::Near(v.x,v.y)?3.2:.5));      // beside the jetty of Dino-eiland: up onto the planks
        if(exit.z<=.32 || exit.z>=v.z+4. || exit.z<=v.z-(level?1.2:6.) || Obstructed(x,y,exit.z,.35)) return false;
        // Not into a pool or onto a slide, not through a wall, and only where he can walk on.
        return !way.Wet(x,y,exit.z) && !way.Carries(x,y,exit.z,1.4) && way.Head(x,y,exit.z) && way.Door(v,exit) && way.Leads(x,y,exit.z);
    };
    if (Submerged()) {
        // Out through the hatch, and he swims.
        for(int k:{-1,1,2,0}) {
            const double a=v.yaw+k*Tau/4.,reach=(k%2?Ride().width:Ride().length)*.5+1.2;
            exit.x=v.x+reach*std::cos(a); exit.y=v.y+reach*std::sin(a); exit.z=v.z-.4;
            if(Obstructed(exit.x,exit.y,exit.z,.35) || Bed(exit.x,exit.y)>exit.z-.6) continue;
            fleet[Foot]=exit;
            SetActive(Foot);
            swim=true; tide=0.;
            sound=Cue::Switch;
            return;
        }
    }
    // Choose a clear door, preferring the pier or the beach for a moored boat. On his own level when he can.
    bool found=false;
    for (int go=0;go<2 && !found;go++) {
        level=go==0;
        if (Flying()) {
            // Start in front of the wing so the follow camera can see the pilot.
            const double ahead=Ride().length*.5+2.3;
            found=clear(v.x+ahead*std::cos(v.yaw)+3.*std::sin(v.yaw),v.y+ahead*std::sin(v.yaw)-3.*std::cos(v.yaw));
        }
        // Where it stands too tight for the wings, he comes out below them.
        for (double d:{side,side+2.,side+4.3,side+7.3,min(side,4.5)}) {
            if (found) break;
            for (int k:{-2,2,0,4,-1,1,-3,3}) {
                const double a=v.yaw+k*Tau/8.;
                // Step out beside the body, further along for a long vehicle.
                const double reach=d+(k==0||k==4?max(0.,Ride().length*.5-2.):0.);
                if (clear(v.x+reach*std::cos(a),v.y+reach*std::sin(a))) { found=true; break; }
            }
        }
    }
    bool swims=false;
    if (!found && Sailing()) for(int k:{-1,1,2,0}) {
        // No shore near: over the side he goes, or over the bow when there is a wall beside him.
        const double a=v.yaw+k*Tau/4.,reach=(k%2?Ride().width:Ride().length)*.5+1.1;
        exit.x=v.x+reach*std::cos(a); exit.y=v.y+reach*std::sin(a);
        if(Obstructed(exit.x,exit.y,.2,.35) || Surface(exit.x,exit.y)>= -1.2) continue;
        swims=true;
        break;
    }
    if (swims) {
        exit.z=1.3; exit.speed=1.5; exit.vz=4.4;
        fleet[Foot]=exit;
        SetActive(Foot);
        airborne=true;
        sound=Cue::Switch;
        return;
    }
    // Shut in on every side: he steps out at the nearest place where he can walk on.
    if (!found) { if(!blokken.Land(v,exit,false)) exit=Place(Kind::Walk,v); exit.yaw=v.yaw; }
    fleet[Foot]=exit;
    SetActive(Foot);
    sound=Cue::Switch;
}

void Game::Recover()
{
    if (space.Busy()) { space.Recover(*this); return; }
    if (rail.aboard>=0) { rail.Drop(*this); sound=Cue::Reset; return; }
    if (fair.Busy()) { fair.Drop(*this); sound=Cue::Reset; return; }
    if (spel.busy) { spel.Drop(*this); sound=Cue::Reset; return; }
    if (dinos.Busy()) { dinos.Drop(*this); sound=Cue::Reset; return; }
    if (dieren.Busy()) { dieren.Drop(*this); sound=Cue::Reset; return; }
    if (werf.Busy()) { werf.Drop(*this); sound=Cue::Reset; return; }
    if (pencil.Busy()) { pencil.Drop(*this); sound=Cue::Reset; return; }
    if (dorp.Busy()) { dorp.Drop(*this); sound=Cue::Reset; return; }
    if (tocht.Busy()) { tocht.Drop(*this); sound=Cue::Reset; return; }
    if (regie.Busy()) { regie.Drop(*this); sound=Cue::Reset; return; }
    if (speelkamer.Busy()) { speelkamer.Drop(*this); return; }
    if (klein.Busy()) { klein.Drop(*this); sound=Cue::Star; return; }
    if (heldpak.Busy()) { heldpak.Drop(*this); sound=Cue::Star; return; }
    if (blokken.Help(*this)) return;
    // The button that puts him back on his wheels also gives him a fresh ride.
    crash.Renew(*this);
    if (active>=Garage) {
        // Set the ride upright on the nearest clear ground or water.
        // Where it is, unless it got itself into a place without a way out.
        Refuge way(*this,Shifter() && !Sailing()?Kind::Car:KindOf(active),Ride().length);
        way.wings=Shifter();
        way.mover=active;
        way.mud=Wades(Ride());
        way.beam=Ride().width*.5+.1;
        Pose p=way.Find(Player());
        if(way.boat && way.Sail(p.x,p.y,p.yaw,36.)<36.) p.yaw=way.Seaward(p.x,p.y,p.yaw,p.yaw);
        fleet[active]=p;
        SetActive(active);
        sound=Cue::Reset; notice=show=splash=0.;
        return;
    }
    if (Swimming()) {
        // Out of the water, onto the nearest bit of land.
        const Pose shore=Place(Kind::Walk,Player());
        fleet[Foot]=shore;
        SetActive(Foot);
        sound=Cue::Reset; notice=show=splash=0.;
        return;
    }
    if (active==Foot && outing>=0) { Travel(outing); return; }
    Pose p=outing>=0 && Trip(outing).ride==active?Trip(outing).start:Home(active);
    if(active==Rally || active==Foot) convoyTime=-1.;
    if (active==Foot) {
        // A vehicle brought back from a remote beach makes the starting area usable again.
        fleet[Rally]=Home(Rally);
    }
    if (active==Rally || active==Foot) firstStop=false;
    if (active==Aircraft) {
        touchedDown=false;
        if(match==Match::Arrived) match=Match::Flying;
    }
    if (active==Launch) { tender=Mooring; delivered=0.; }
    fleet[active]=p;
    SetActive(active);
    sound=Cue::Reset; notice=show=splash=0.;
}

bool Game::Floats(Vehicle v) const
{
    const Model& m=Ride(v);
    return m.kind==Kind::Plane && (!std::strcmp(m.id,"Watervliegtuig") || !std::strcmp(m.id,"Canadair"));
}

void Game::Wet()
{
    spray=Player(); splash=.95; splashTimer=.65;
    sound=Cue::Splash;
    fleet[active].speed=0.;
}

bool Game::CanTow() const
{
    return active==Launch && delivered<=0. && !towing && Distance(Player(),tender)<93.;
}

void Game::Step(const Control& asked,double seconds)
{
    // With the toy box open his hands are in there, and in the loop he holds on tight.
    Control c=asked;
    if(toybox.open || toybox.round.piece>=0) c.use=false;
    if(toybox.round.piece>=0) c.jump=c.build=false;
    sound=Cue::None;
    lastPickup=lastProp=-1;
    framing={};
    romp.Step(*this,c,seconds);
    schat.Step(*this,c,seconds); if(schat.Ducks() && active==Foot && !swim && !romp.Busy()) romp.guise=Guise::Duck;
    regie.Step(*this,c,seconds);                                            // the hidden director (IslandRegie.h)
    twosome.Step(*this,c,seconds);
    stadion.Listen(*this,c);
    spel.Before(*this,c,seconds);
    toybox.Step(*this,c,seconds);
    pencil.Step(*this,c,seconds);
    blokken.Before(*this,c,seconds);
    if(pencil.Paves(*this)) { c.jump=false; c.up=0.; }                      // up and down are for the road that unrolls before him
    heldpak.Keys(*this,c);                                                     // his suit (IslandHeld.h)
    Play(c,seconds);
    Sail(c,seconds);
    if(!toybox.open) yards.Listen(*this,c,seconds);
    Tide();
    crash.Begin(*this,seconds);
    Skies(seconds);
    if (c.weather) NextWeather();
    if (c.clock) NextDaypart();
    if (c.reset) { Recover(); return; }
    if (c.whistle) pet.Whistle(*this);
    if (c.whistle || (c.horn && active!=Foot)) { dinos.Horn(*this); dieren.Horn(*this,Player().x,Player().y); }
    if (c.whistle) dieren.Whistle(*this);
    used=-1;
    if(active==Foot && (Playing() || throne>0.) && std::hypot(fleet[Foot].x-feetX,fleet[Foot].y-feetY)>9.) LetGo();
    feetX=fleet[Foot].x; feetY=fleet[Foot].y;
    if(throne>0.) { if(throne>.8 && (c.use || c.jump)) c.go=1.; c.use=c.jump=false; }       // from the throne every key means: get up
    dek.Keys(*this,c); golf.Keys(*this,c); toneel.Keys(*this,c); speel.Keys(*this,c); kast.Keys(*this,c); drijf.Keys(*this,c); kussen.Keys(*this,c); slaap.Keys(*this,c); pan.Keys(*this,c); werf.zwaai.Keys(*this,c);
    if (c.use && splashTimer<=0 && riding<0 && company.Use(*this)) c.use=false;          // for a friend
    grip=c.grip;
    if (c.use && splashTimer<=0 && riding<0) Interact();
    if (used>=0 && (!std::strcmp(spots[size_t(used)].id,"troon") || !std::strcmp(spots[size_t(used)].id,"bioscoop"))) { throne=1.e-6; throneFrom=fleet[Foot]; }
    if (used>=0 && !std::strcmp(spots[size_t(used)].id,"airhockey")) hockey.Sit(std::cos(spots[size_t(used)].yaw)>0.?0:1);
    if (used>=0 && !std::strcmp(spots[size_t(used)].id,"album")) { reading.on=true; reading.at=0.; reading.again=.5; }
    if (used>=0 && !std::strcmp(spots[size_t(used)].id,"stuurwiel")) { if(voyage.stage==Voyage::Moored) voyage.Cast(); helming=true; helmAt=0.; }
    if (used>=0 && !std::strcmp(spots[size_t(used)].id,"entree")) voyage.Cast();
    if (used>=0) lekker.Use(*this,spots[size_t(used)].id);
    if (used>=0 && !dek.Begin(*this,spots[size_t(used)].id) && !toneel.Begin(*this,spots[size_t(used)].id) && !speel.Begin(*this,spots[size_t(used)].id,spots[size_t(used)].y) && !kast.Begin(*this,spots[size_t(used)].id,spots[size_t(used)].x) && !drijf.Begin(*this,spots[size_t(used)].id) && !kussen.Begin(*this,spots[size_t(used)].id) && !slaap.Begin(*this,spots[size_t(used)].id) && !pan.Begin(*this,spots[size_t(used)].id) && !std::strcmp(spots[size_t(used)].id,"minigolf")) golf.Begin(*this);
    if (yards.Claims(*this)) c.horn=c.jump=false;                          // in a work machine those two do the work
    const Trick trick=Ride().trick;
    if (c.horn && active==Launch && (towing || CanTow())) {
        towing=!towing;
        if(towing) {
            fleet[Launch].speed=0.;
            hitch=1.8;
            run=Free;
            show=0.;
        }
        sound=Cue::Switch;
    } else if (c.horn && active!=Foot && trick==Trick::Gift) kerst.Drop(*this);
    else if (c.horn && active!=Foot && trick==Trick::Own) { wagens.Press(*this); sound=Cue::Horn; }
    else if (c.horn && Flying() && airborne && trick==Trick::Hose) { if(pour<=0.) { pour=2.8; sound=Cue::Splash; } }        // the fire plane drops its water
    else if (c.horn && !wens.oud && c.up>.5 && Flying() && airborne && wagens.Loop(*this)) sound=Cue::Lift;      // pulling it up and that button: a looping
    else if (c.horn && Flying() && airborne && roll==0. && Player().z>25. && (wens.oud || wagens.loop<0.)) roll=.001;
    else if (c.horn && active!=Foot) {
        if(trick==Trick::Siren || trick==Trick::Hose) siren=!siren;
        sound=Cue::Horn;
        if(siren && call.stage==0) Dispatch();
    }
    if (convoyTime<0. && active==Rally && c.go>.05 && Distance(Player(),Home(Rally))<16.) convoyTime=0.;
    if (c.jump && diver) {
        // Too shallow to dive: it only bobs.
        if(!dives && Depth(Player())<=0.) hulls[active].nod-=.5;
        else dives=!dives;
    }
    if (c.jump && space.aboard) space.Leave(*this);
    else if (c.jump && active==Foot && !space.Busy() && !fair.Busy() && !dinos.Busy() && !dieren.Busy() && !werf.Busy() && !dorp.Busy() && !tocht.Busy() && !company.Busy() && !pencil.Busy() && !regie.Busy() && !klein.Busy() && !speelkamer.Busy() && !heldpak.Busy() && !blokken.loopt) {
        if(hoist>0. || riding>=0) {}
        else if(swim) {
            // At the surface he leaps like a dolphin, or pulls himself onto whatever is in front of him.
            Pose& me=fleet[Foot];
            if(Under()<.5) {
                if(Ledge(me.yaw,hoistTo)) { hoistFrom=me; hoist=hoistTime=.65+.1*(hoistTo.z-me.z); }
                else { me.vz=std::sqrt(5.6*5.6+32.*max(0.,tide-.5-me.z)); airborne=true; swim=false; }     // as high from a little deeper
                sound=Cue::Splash; spray=me; spray.z=tide;
            }
        }
        else if(!airborne) { fleet[Foot].vz=(6.9-2.*wade)*schat.Jump(); airborne=true; }
        else if(!skydive && !chute) jumpAsked=.3;               // just before he lands on something soft
        else if(skydive) { skydive=false; chute=true; sound=Cue::Chute; }
    }
    if (c.jump && Shifter() && mayFly && !(Hovering() && airborne)) TakeOff();
    else if (c.jump && Driving()) {
        if(airborne) { if(!flip) { flip=true; flipClock=0.; } }
        else if(hop<=0. && pause<=0.) {
            // Every car can hop. The big-wheeled ones jump over a bus.
            fleet[active].vz=trick==Trick::Hop?10.5:6.6;
            airborne=true; hop=.8;
            sound=Cue::Lift;
        }
    }
    for (double* t:{&toastTime,&streak}) *t=max(0.,*t-seconds);
    if (toastTime<=0.) toast=Toast::None;
    if (streak<=0.) combo=0;
    for (Pickup& item:pickups) item.gone=max(0.,item.gone-seconds);
    // Substeps keep a low frame rate from tunnelling through the ramp or a wall.
    const int count=max(1,int(std::ceil(seconds*120.)));
    const double dt=seconds/count;
    Control held=c; held.use=held.jump=held.horn=held.whistle=false;      // a press counts once, in the first part of the picture
    for (int i=0;i<count;i++) {
        time+=dt;
        if (convoyTime>=0.) convoyTime+=dt;
        if (flightTime>=0.) flightTime+=dt;
        if (delivered>0.) {
            delivered-=dt;
            if(delivered<=0.) tender=Mooring;
        }
        for (double* t:{&notice,&pause,&splash,&bounceCooldown,&recenter,&show,&padBoost,&hop,&jumpAsked})
            *t=max(0.,*t-dt);
        if (splashTimer>0.) {
            splashTimer-=dt;
            if (splashTimer<=0.) {
                // Not back into something that stands there by now, or that it was in before: from there it would only slide into the water again.
                if(active!=Foot && !wens.oud && KindOf(active)!=Kind::Boat && Buried(*this,active,safe)>.1) {
                    Refuge way(*this,Shifter()?Kind::Car:KindOf(active),Ride().length);
                    way.wings=Shifter(); way.mover=active; way.mud=Wades(Ride());
                    safe=way.Find(safe);
                }
                fleet[active]=safe;
                SetActive(active);
            }
            Toys(dt);
            crash.Step(*this,dt);
            continue;
        }
        Vehicle driven=Foot;                                            // what he drove in this step, and where it was before
        Pose was;
        Control hands;
        space.Step(*this,c,dt);
        { Control keys=c; if(i) keys.horn=keys.jump=false; rail.Step(*this,keys,dt); }          // one press is one shovel, not one for every part of the step
        fair.Step(*this,c,dt);
        lekker.Step(*this,dt);
        dinos.Step(*this,c,dt);
        { Control keys=i==0?c:held; if(dieren.Rides()) stuurhand.Beast(*this,keys,dt); dieren.Step(*this,keys,dt); }
        werf.Step(*this,c,dt);
        pencil.Beat(*this,c,dt);
        dorp.Step(*this,c,dt); regie.Beat(*this,c,dt);
        tocht.Step(*this,c,dt); blokken.Step(*this,dt);
        { Control keys=c; if(i) keys.jump=false; speelkamer.Step(*this,keys,dt); if(!speelkamer.Busy()) klein.Step(*this,keys,dt); }
        heldpak.Step(*this,c,dt);
        company.Step(*this,c,dt);
        if (space.trip==Spaceport::Floating) space.Float(*this,c,dt);
        else if (!space.Busy() && !Hauled() && !toybox.Ride(*this,c,dt)) {
            driven=active;
            was=fleet[active];
            hands=yards.Hands(*this,c);
            if(!blokken.rit.robot) stuurhand.Ride(*this,hands,dt);            // on its own feet nobody steers along
            wagens.Step(*this,hands,dt);
            Move(hands,dt);
            wagens.Follow(*this,dt);
            if(active==driven) toybox.Fend(*this,was,hands,dt);
            Net(hands,dt);
        }
        toybox.Beat(*this,c,dt);
        Fold(dt);
        Moor(dt);
        yards.Step(*this,dt);
        dek.Around(*this,dt); golf.Around(dt); toneel.Around(dt); speel.Around(*this,dt); kast.Around(dt); drijf.Around(*this,dt); kussen.Around(*this,dt); pan.Around(*this,dt); stoep.Around(*this,dt);
        crash.Step(*this,dt);
        if(active==driven && active==Foot) crash.Afoot(*this,was,hands,dt);
        if(active==driven && !wens.oud && !blokken.rit.robot) stuurhand.vrij.Step(*this,hands,dt);                 // he pushes and gets nowhere: on he goes
        if(active==driven && !blokken.rit.robot) crash.Contour(*this,was,hands,dt);           // after everything that moved him or turned him
        // Against the side of a tunnel: whatever pushes him there, never by a hair into the mountain. After a hop he would land on top of it at once, and on his wheels he would be shoved right into it.
        if(Pose& q=fleet[active];active==driven && Is(Kind::Car) && (q.x!=was.x || q.y!=was.y)) {
            const double high=max(q.z,was.z);
            if(Floor(q.x,q.y,high)>high+1.5 && Floor(was.x,was.y,high)<=high+.6) { q.x=was.x; q.y=was.y; crash.kickX=crash.kickY=0.; }
        }
        Collect();
        Toys(dt);
        pet.Step(*this,c,dt);
        herds.Step(*this,dt);
        mates.Step(*this,dt);
        keeper.Step(*this,dt);
        stadion.Step(*this,c,dt);
        gulls.Step(*this,dt);
        Activities(dt);
        Calls(dt);
        MatchDay(dt);
    }
    dinos.Show(*this,seconds);
    dieren.Show(*this,seconds);
    kerst.Step(*this,c,seconds);
    spel.After(*this,seconds);
}

// Walking, jumping, free fall and the parachute.
// Up and down a steep hillside he goes no faster over the ground than on the flat, so slower across the map: running at
// full tilt over a crag he would else shoot up at 13 and down at 28 metres a second. Stairs and gentle hills cost nothing.
static double Toil(const Pose& p)
{
    const double here=Terrain(p.x,p.y);
    if(abs(here-p.z)>.6) return 1.;                    // on a deck, a stair, a rock
    const double cs=std::cos(p.yaw),sn=std::sin(p.yaw);
    double steep=0.,low=here;
    for(double far:{.8,1.6,2.4}) { const double h=Terrain(p.x+cs*far,p.y+sn*far); steep=max(steep,abs(h-low)/.8); low=h; }
    return 1./std::hypot(1.,1.2*max(0.,steep-.42));
}

void Game::Stroll(const Control& c,double dt)
{
    Pose& p=fleet[Foot];
    const double gas=clamp(c.go,0.,1.), brake=clamp(c.brake,0.,1.);
    const double steer=clamp(c.steer,-1.,1.);
    const double before=p.speed;
    const double forward=gas-brake;
    const double move=min(1.,std::hypot(forward,steer));
    // Follow camera-relative input. A reversal plants the lead foot before turning.
    const double turn=move>.04?Wrap(c.viewYaw+std::atan2(steer,forward)-p.yaw):0.;
    const double rate=chute?2.4:skydive?3.4:11.;
    const double angle=clamp(turn,-dt*rate,dt*rate);
    p.yaw=Wrap(p.yaw+angle);
    if (chute || skydive) {
        // Glide gently forwards under the canopy. Dive to cover ground in free fall.
        const double target=chute?4.5+7.5*move:6.+16.*move;
        p.speed=Approach(p.speed,target*max(.25,std::cos(turn)),dt*9.);
        Dangle(angle/dt,(p.speed-before)/dt,dt);
        return;
    }
    if(p.pitch!=0. || p.bank!=0.) { p.pitch=Approach(p.pitch,0.,dt*5.); p.bank=Approach(p.bank,0.,dt*5.); aloft=Airs{}; }       // from under the parachute
    // Wading is slow, and the deeper it gets the slower he goes. Against a bale he leans, and shoves it along step by step.
    const double pace=romp.pace*schat.Pace()*(move<.5?move*3.6:1.8+(move-.5)*(c.boost?11.2:6.4))*(1.-.5*wade)/(1.+1.9*max(0.,shoving-.16));
    const double target=pace*max(.0,std::cos(turn))*(airborne?1.:Toil(p));
    // He is off at once, and a little later at full speed. Not slower than this, and stopping as short as ever: he jumps from lily to lily, and rolls off a slide onto a ledge.
    const double accel=airborne?6.:target>p.speed?20.-7.*Ease((p.speed-1.2)/2.6):27.;
    p.speed=Approach(p.speed,target,accel*dt);
    motion.lean+=(clamp(angle/dt*.032,-.18,.18)*min(1.,p.speed/3.)-motion.lean)*(1.-std::exp(-dt*12.));
    motion.squat+=((p.speed-before)/dt*.003+min(.2,.3*max(0.,shoving-.1))*move-motion.squat)*(1.-std::exp(-dt*12.));
}

// What he can climb onto: a quay, a pier, a deck or a steep bank right in front of him.
// Is what he bumps into there no more than a post, a pole or the trunk of a tree? Then he goes round it.
bool Game::Slim(double x,double y,double z,double radius) const
{
    int found=0; bool all=true;
    const auto see=[&](const Block& b) { if(b.top<z+.5 || b.low>z+1.4 || b.Away(x,y)>radius) return; ++found; all&=b.halfX<.62 && b.halfY<.62; };
    crash.Walls(walls).Near(x,y,radius,[&](int i) { see(walls[size_t(i)]); });
    crash.Posts(x,y,radius,[&](int,const Frail& f) { Block b{}; if(Crash::Upright(f,b)) see(b); });
    return found>0 && found<4 && all;
}

bool Game::Ledge(double yaw,Pose& out) const
{
    const Pose& p=fleet[Foot];
    for(double d:{1.1,1.9,2.8,3.8}) {
        const double up=tide==0.?4.2:1.4;        // the edge of a pool is low, a quay may be high
        const double x=p.x+d*std::cos(yaw),y=p.y+d*std::sin(yaw),h=Floor(x,y,tide+up);
        if(h<tide-.45 || h>tide+up+.5 || Obstructed(x,y,h+.05,.3)) continue;
        out=p; out.x=x; out.y=y; out.z=h; out.yaw=yaw; out.speed=out.vz=out.pitch=out.bank=0.;
        return true;
    }
    return false;
}

// Into the water, however he got there. The faster, the bigger the splash and the deeper he goes.
void Game::Plunge(double speed)
{
    Pose& p=fleet[Foot];
    swim=true; airborne=chute=skydive=false;
    p.vz=-clamp(speed*.55,0.,7.)*(1.-.6*raft.band);
    p.speed*=.6;
    p.pitch=p.bank=0.;
    spray=p; spray.z=tide; splash=.95;
    sound=Cue::Splash;
}

// What a swimmer feels below him: the bottom, also where a bridge passes overhead.
double Game::Bed(double x,double y)
{
    const double top=Surface(x,y);
    if(top<4.5) return top;
    const double low=Terrain(x,y);
    return low<-.5 && top-low>8.?low:top;
}

void Game::Swim(const Control& c,double dt)
{
    Pose& p=fleet[Foot];
    const double forward=clamp(c.go,0.,1.)-clamp(c.brake,0.,1.),steer=clamp(c.steer,-1.,1.);
    const double move=min(1.,std::hypot(forward,steer)),depth=Under();
    const double turn=move>.04?Wrap(c.viewYaw+std::atan2(steer,forward)-p.yaw):0.;
    const double angle=clamp(turn,-dt*4.6,dt*4.6);
    p.yaw=Wrap(p.yaw+angle);
    const double target=move*(c.boost?5.8:3.3)*max(0.,std::cos(turn));
    p.speed=Approach(p.speed,target,dt*(target>p.speed?5.5:3.2));
    motion.lean+=(clamp(angle/dt*.07,-.3,.3)-motion.lean)*(1.-std::exp(-dt*5.));
    motion.gait+=(p.speed-motion.gait)*(1.-std::exp(-dt*7.));
    paddle+=dt*(p.speed<.4?.55:.5+.24*p.speed);
    double climbing;
    if(c.up<-.2) climbing=c.up*(c.boost?4.6:3.1);
    else if(c.up>.2) climbing=c.up*(c.boost?4.6:3.4);
    else climbing=depth>.3?.35:0.;          // he drifts up very slowly when he does nothing
    const double top=tide+crest+Float+.35*raft.band;        // in his ring he sits higher
    if(depth<(abs(c.up)>.2?.35:.6) && climbing>=0.) {
        // Bobbing at the surface, on a soft spring, up and down with the waves.
        p.vz+=((top-p.z)*26.-(p.vz-surge)*6.5)*dt;
    } else p.vz=Approach(p.vz,climbing,dt*11.);
    const double was=p.z;
    p.z+=p.vz*dt;
    if(p.z>top && climbing>0.) {
        p.z=max(top,min(p.z,was-3.2*dt));       // who jumps in with the key still down sinks to his neck, not in one step
        if(p.z<=top) p.vz=0.;
    }
    p.pitch=Approach(p.pitch,clamp(std::atan2(p.vz,max(1.6,p.speed)),-1.1,1.1)*Ease(depth/.8),dt*2.6);
}

// The current. Without a key he drifts down the middle to the sea; with one he swims where he likes, and to the bank he always gets.
void Game::Downstream(const Control& c,double dt)
{
    Pose& p=fleet[Foot]; shape::Flow f; const bool in=tide!=0. && shape::Current(p.x,p.y,f) && abs(f.z-tide)<.6;
    const double move=min(1.,std::hypot(c.go-c.brake,c.steer)),dive=in && c.up<-.2?0.:1.;
    raft.band=Approach(raft.band,in?dive:0.,dt*(in && dive>0.?2.2:1.4));
    // A stone or a post in the stream: he slides past it, first on the side of the middle and otherwise on the other.
    raft.held=in && raft.pace>.5 && std::hypot(p.x-raft.atx,p.y-raft.aty)<.35*raft.pace*dt?raft.held+dt:max(0.,raft.held-dt*1.5); raft.atx=p.x; raft.aty=p.y;
    const double past=raft.held>.2?2.6*(std::fmod(raft.held,4.4)<2.2?1.:-1.)*(f.side>0.?-1.:1.):0.;
    const double pull=in?f.pace*(raft.held>.2?.45:1.):0.,back=in?past!=0.?past:clamp(-f.side/max(1.,f.half),-1.,1.)*1.3*(1.-move):0.;
    raft.vx=Approach(raft.vx,pull*f.dx-back*f.dy,dt*4.5); raft.vy=Approach(raft.vy,pull*f.dy+back*f.dx,dt*4.5); raft.pace=std::hypot(raft.vx,raft.vy);
    if(!in && raft.pace<.02) { raft.run=0.; raft.calm=9.; return; }
    p.x+=raft.vx*dt; p.y+=raft.vy*dt; raft.run+=raft.pace*dt; raft.calm+=dt;
    if(!in) return;
    // Idle he turns slowly round towards where he goes; in a rapid the water flies up.
    if(move<.05 && raft.pace>.4) p.yaw=Wrap(p.yaw+clamp(Wrap(std::atan2(f.dy,f.dx)-p.yaw),-dt*1.1,dt*1.1));
    if(f.pace>3.6 && raft.calm>1.3) { raft.calm=0.; spray=p; spray.z=tide; splash=max(splash,.6); sound=Cue::Splash; }
}

// Everything that stops him should let him go again by itself. Where that fails after all, he is lifted to the
// nearest good spot, in full view and without a black screen. Leaning against a wall for fun is not being stuck:
// on foot he has to have tried all ways round him, and a ride has to have gone forwards as well as backwards.
void Game::Net(const Control& c,double dt)
{
    const Pose& p=fleet[active];
    const bool foot=active==Foot;
    if((foot && blokken.loopt) || (blokken.rit.robot && blokken.rit.duw<6.)) { jamFrom=p; jam=0.; return; }          // there he digs himself out
    jamGoes+=(min(20.,Distance(p,jamWas)/max(dt,1.e-4))-jamGoes)*(1.-std::exp(-dt*5.)); jamWas=p;
    const double ahead=c.go-c.brake;
    const bool push=foot?std::hypot(ahead,c.steer)>.5:abs(ahead)>.5;
    const bool carried=hoist>0. || Playing() || riding>=0 || pause>0. || splashTimer>0. || towing || guided || chute || skydive ||
        crash.lost==active || (Aloft() && airborne) || (airborne && p.z-Floor(p.x,p.y,p.z)>4.);
    idle=push?0.:idle+dt;
    // A ride that comes down gets on too: the fall off a wall is no time in which it was stuck.
    const int shut=!foot && !wens.oud && push && crash.Pressed()<=0.?stuurhand.vrij.shut:0;                // it has been looked at (IslandHulpVrij.cpp): there is no way out
    if(carried || idle>1.5 || (shut<2 && (Distance(p,jamFrom)>(foot?.7:1.3) || abs(p.z-jamFrom.z)>3. || (!foot && p.z<jamFrom.z-.4)))) {
        jamFrom=p; jam=0.;
        for(double& w:jamWays) w=0.;
        return;
    }
    if(!push) return;
    jam+=dt;
    jamWays[foot?(int(std::floor(Wrap(c.viewYaw+std::atan2(c.steer,ahead))/(Tau/8.)))+4)&7:ahead>0.?1:0]+=dt;
    if(jam<(shut==2?0.:shut==1?1.6:3.2)) return;
    if(shut) {}
    else if(foot) {
        // No three neighbouring directions that he left out.
        int skipped=0,most=0;
        for(int k=0;k<16;k++) { skipped=jamWays[k&7]>.25?0:skipped+1; most=max(most,skipped); }
        if(most>2) return;
    } else {
        // In a queue, or with another car against him, he has to wait a little longer.
        const bool both=jamWays[0]>.6 && jamWays[1]>.6;
        if(!both && (jam<5. || crash.Pressed()>0.)) return;
        if(crash.Pressed()>0. && jam<6.) return;
        // Rocking to and fro he has just got going again: then he does it himself.
        if((jamGoes>.6 || Distance(p,jamFrom)>.7) && jam<6.) return;
    }
    Refuge to(*this,Shifter() && !Sailing()?Kind::Car:KindOf(active),Ride().length);
    to.wings=Shifter(); to.mover=foot?-1:int(active); to.mud=!foot && Wades(Ride());
    if(!foot) to.beam=Ride().width*.5+.1;
    Pose spot;
    const Pose here=p;
    to.stuck=&here;
    if(!to.Nearest(p,spot)) { to.stuck=nullptr; spot=to.Find(p); }
    if(Distance(spot,p)<.8 && abs(Wrap(spot.yaw-p.yaw))<.7) {
        // He already stands on what looks like a good spot. Then a little further on.
        Pose back=p;
        back.x-=(foot?2.:5.)*std::cos(p.yaw); back.y-=(foot?2.:5.)*std::sin(p.yaw);
        if(to.stuck && !to.Nearest(back,spot)) to.stuck=nullptr;
        if(!to.stuck) spot=to.Find(back);
    }
    if(to.boat) spot.z=p.z;
    ++nets;
    jam=0.; stuurhand.vrij.Out();
    hoistFrom=p; hoistTo=spot; hoistArc=.9;
    hoist=hoistTime=clamp(.8+.05*Distance(p,spot)+.04*abs(p.z-spot.z),.9,3.2);
    sound=Cue::Lift;
}

void Game::Move(const Control& c,double dt)
{
    Pose& p=fleet[active];
    const Pose prev=p;
    const Kind kind=KindOf(active);
    const bool foot=kind==Kind::Walk, plane=kind==Kind::Plane, boat=kind==Kind::Boat;
    const bool car=kind==Kind::Car, heli=kind==Kind::Heli;
    const double gas=clamp(c.go,0.,1.), brake=clamp(c.brake,0.,1.);
    const double steer=clamp(c.steer,-1.,1.);
    motion.landing=max(0.,motion.landing-dt);
    boost=Approach(boost,(c.boost && !foot && gas>.1 && brake<.1) || padBoost>0.?1.:0.,dt*3.4);
    const bool freeInput=abs(steer)>.19 || abs(c.up)>.2 || c.boost;
    if (gas<.1 || freeInput || brake>.1) pause=0.;
    if (hoist>0. && hoistArc>0.) {
        // Out of a tight spot: up a little, across, and softly down again. A ride as well.
        hoist=max(0.,hoist-dt);
        // To another storey (a ship's deck to the quay): round the edge, not slanting through it.
        const double t=1.-hoist/hoistTime,rise=hoistTo.z-hoistFrom.z;
        const double over=Ease(clamp(rise>2.?t*2.-1.:rise<-2.?t*2.:t,0.,1.)),high=Ease(clamp(rise>2.?t*2.:rise<-2.?t*2.-1.:t,0.,1.));
        p.x=hoistFrom.x+(hoistTo.x-hoistFrom.x)*over; p.y=hoistFrom.y+(hoistTo.y-hoistFrom.y)*over;
        p.z=hoistFrom.z+rise*high+hoistArc*std::sin(Tau*.5*t);
        p.yaw=Wrap(hoistFrom.yaw+Wrap(hoistTo.yaw-hoistFrom.yaw)*over);
        p.pitch=hoistFrom.pitch*(1.-over); p.bank=Wrap(hoistFrom.bank)*(1.-over);
        p.speed=p.vz=0.; crash.kickX=crash.kickY=crash.twist=0.;
        if(hoist<=0.) { p=hoistTo; swim=airborne=false; heave=hoistArc=0.; hold=p.z; safe=p; motion.landing=.28; }
        return;
    }
    if (foot && hoist>0.) {
        // Up first, then over the edge.
        hoist=max(0.,hoist-dt);
        const double t=1.-hoist/hoistTime,up=Ease(t*1.45),over=Ease(t*1.9-.9);
        p.x=hoistFrom.x+(hoistTo.x-hoistFrom.x)*over; p.y=hoistFrom.y+(hoistTo.y-hoistFrom.y)*over;
        p.z=hoistFrom.z+(hoistTo.z-hoistFrom.z)*up; p.yaw=hoistTo.yaw;
        p.speed=p.vz=p.pitch=0.;
        if(hoist<=0.) { p=hoistTo; swim=airborne=false; safe=p; motion.landing=.28; }
        return;
    }
    if ((foot || blokken.rit.robot) && blokken.Walk(*this,c,dt)) return;
    if (foot && swim) {
        const double wave=tide==0.?Surf(p.x,p.y).z:0.;
        surge=clamp((wave-crest)/dt,-3.,3.); crest=wave;
        if(tide!=0.) if(shape::Flow f;shape::Current(p.x,p.y,f) && abs(f.z-tide)<2.5) tide=f.z;      // a river goes down under him
        Swim(c,dt);
        if(p.z>prev.z) if(const double roof=Roof(prev.x,prev.y,prev.z)-1.6; p.z>roof) { p.z=max(prev.z,roof); p.vz=min(0.,p.vz); }     // below a ship
        p.x+=p.speed*std::cos(p.yaw)*dt; p.y+=p.speed*std::sin(p.yaw)*dt;
        Downstream(c,dt);
        // Walls and steep banks stop him, but he slides along them.
        const Basin* pool=tide!=0.?Pool(p.x,p.y,p.z):nullptr;
        const auto shut=[&](double x,double y) { return Hits(prev,x,y,p.z,.35) || (tide==0. && Bed(x,y)>max(p.z,prev.z)+1.1) ||
            (tide!=0. && !Pool(x,y,p.z) && Pool(prev.x,prev.y,prev.z) && Floor(x,y,p.z)>p.z+.3); };      // the side of a pool
        if(shut(p.x,p.y)) {
            const double x=p.x,y=p.y;
            p.x=prev.x; p.y=prev.y;
            const bool byX=!shut(x,prev.y),byY=!byX && !shut(prev.x,y); bool round=false;
            // A pole of a jetty right in front of him: he swims round it. (Straight at it the way that is left along it is no way at all: there he hung.)
            // Also when he leans on the jetty itself: its poles stand out a hand's breadth, and he stuck behind every one.
            const auto pole=[&](double at,double to) { bool one=false; crash.Walls(walls).Near(at,to,.35,[&](int i) { const Block& b=walls[size_t(i)]; one|=b.top>=prev.z+.5 && b.low<=prev.z+1.4 && b.halfX<.62 && b.halfY<.62 && b.Away(at,to)<=.35; }); return one; };
            if((byX?abs(x-prev.x):byY?abs(y-prev.y):0.)<.4*std::hypot(x-prev.x,y-prev.y)) if(const double fx=std::cos(p.yaw),fy=std::sin(p.yaw);Slim(prev.x+fx*.45,prev.y+fy*.45,prev.z,.35) || pole(prev.x+fx*.45,prev.y+fy*.45)) {
                for(int k=1;k<=10;k++) { const double off=(k%2?.18:-.18)*((k+1)/2); if(shut(prev.x-fy*off,prev.y+fx*off) || shut(prev.x-fy*off+fx*.3,prev.y+fx*off+fy*.3)) continue; const double pace=clamp(off,-1.2*dt,1.2*dt); if(!shut(prev.x-fy*pace,prev.y+fx*pace)) { p.x-=fy*pace; p.y+=fx*pace; round=true; } break; }
            }
            if(!round) { if(byX) p.x=x; else if(byY) p.y=y; }
            p.speed*=1.-min(1.,dt*4.);
            // Pushing on against the edge pulls him out.
            press+=dt;
            if(press>.35 && Under()<.7 && Ledge(p.yaw,hoistTo)) { hoistFrom=p; hoist=hoistTime=.65+.1*(hoistTo.z-p.z); press=0.; sound=Cue::Splash; spray=p; spray.z=tide; }
        } else press=max(0.,press-dt*2.);
        if(tide!=0. && !pool) { // over the edge of a fall he goes on as fast as the water did
            if(raft.pace>.5) { const double vx=p.speed*std::cos(p.yaw)+raft.vx,vy=p.speed*std::sin(p.yaw)+raft.vy; p.speed=min(7.5,std::hypot(vx,vy)); if(p.speed>.5) p.yaw=std::atan2(vy,vx); }
            swim=false; airborne=true; tide=0.; return; }
        const double bed=pool?PoolBed(*pool,p.x,p.y,p.z):Bed(p.x,p.y);
        if(p.z<bed-.25) { p.z=min(bed-.25,max(p.z,prev.z+7.*dt)); p.vz=max(0.,p.vz); }       // over a sill, not in one jump
        // It gets shallow: his feet find the bottom, and he stands up.
        if(bed>tide-Chest+.05+.45*raft.band) {
            if(p.z>bed-.12) { swim=false; p.z=bed; p.vz=p.pitch=0.; wade=1.; }
            else { p.z=min(bed,max(p.z,prev.z+6.*dt)); p.vz=max(0.,p.vz); }
        }
        // Nor does he dive into what stands on the bottom: he comes to rest on top of it.
        if(p.z<prev.z) {
            double under=p.z;
            crash.Walls(walls).Near(p.x,p.y,0.,[&](int i) { const Block& b=walls[size_t(i)]; if(b.top>under && b.top<=prev.z+.02 && b.Touches(p.x,p.y)) under=b.top; });
            if(under>p.z) { p.z=under; p.vz=max(0.,p.vz); }
        }
        motion.path+=Distance(prev,p);
        if(Outward(p.x,p.y)>4850. && recenter<=0.) { p.yaw=std::atan2(-p.y,110.-p.x); recenter=1.; }
        airTime=0.;
        return;
    }
    if(raft.band>0. || raft.pace>0.) { if(!foot || !airborne) raft.band=Approach(raft.band,0.,dt*1.4); raft.vx=raft.vy=raft.pace=0.; }      // on a fall he keeps his ring
    if (foot && (hockey.mine>=0 || reading.on || helming || dek.Step(*this,c,dt) || golf.Step(*this,c,dt) || toneel.Step(*this,c,dt) || speel.Step(*this,c,dt) || kast.Step(*this,c,dt) || drijf.Step(*this,c,dt) || slaap.Step(*this,c,dt) || Reign(c,dt))) return;
    if (foot && Carried(c,dt)) return;
    const bool stood=foot && !airborne;
    if (foot) { crash.Tread(prev,dt); Control way=c; if(stood && !wens.oud) stuurhand.voet.Step(*this,way,dt); Stroll(way,dt); }      // where he gets nowhere: round it (IslandHulpVoet.cpp)
    else if (plane) { if(!wagens.Looping(*this,dt)) Fly(c,dt); }
    else if (heli) Hover(c,dt);
    else if (car) {
        Drive(c,dt);
        // Off the ground in a jump from standstill (a trampoline, or his own hop) the throttle still counts for something, or he would come down on the same spot for ever.
        if(airborne && hop>0. && max(gas,brake)>.3 && abs(p.speed)<3.) p.speed=Approach(p.speed,gas>=brake?3.:-3.,14.*dt);
    }
    else Sail(c,dt);
    const double dx=std::cos(p.yaw-motion.slip), dy=std::sin(p.yaw-motion.slip);
    p.x+=(p.speed*dx+crash.kickX)*dt; p.y+=(p.speed*dy+crash.kickY)*dt;
    if(!windings.empty()) { winding=0.; if(foot && !chute && !skydive) Wind(c,prev,dt); }
    const bool UnderBridge=(plane || heli) && ((p.z<Bridge(p.x)-2.5 && abs(p.y-242.)<10. && p.x>=-680. && p.x<=-141.) ||
                           (p.z<Crossing(p.x)-3. && abs(p.y+90.)<12. && p.x>=EastBridgeStart && p.x<=EastBridgeEnd));
    if ((plane || heli) && airborne && p.z>prev.z && InTunnel(prev.x,prev.y,prev.z)) {
        // Below the vault, until it is out again.
        double along=0.,aside=0.,rails=0.;
        if (RailNear(p.x,p.y,Rail::Bore+1.,along,aside,rails) && p.z>rails+3.6) { p.z=max(min(prev.z,p.z),rails+3.6); p.vz=min(0.,p.vz); hold=p.z; }
    }
    double floor=UnderBridge?Terrain(p.x,p.y):boat?Surface(p.x,p.y):foot?Stand(p.x,p.y,max(p.z,prev.z)):Floor(p.x,p.y,max(p.z,prev.z));
    if (plane && floor<.15 && Floats(active)) floor=.15;           // the sea carries a seaplane
    if (car) floor=crash.Hump(*this,p,floor);
    // What is under his feet. A bridge high overhead is not: not above water, and not once he is below it.
    const auto sole=[&](double x,double y) {
        const double high=max(p.z,prev.z),f=Stand(x,y,high);
        if(f<=high+2.2) return f;
        const double low=Terrain(x,y);
        const bool below=high>=1.3 && f-low>3. && f<=Surface(x,y)+.01;        // with room between him and the deck
        if(f<=high+4.7 && !below) return f;
        return low<=high+.55 && (below || low<-.5 || Floor(prev.x,prev.y,high)>high+4.7)?low:f;
    };
    // On foot he slides along whatever stops him: a wall, a corner, or a step that is too high.
    const auto sidle=[&] {
        constexpr double body=.28;
        double go[2]={p.speed*dx*dt,p.speed*dy*dt};
        // Walls that stand askew: which way is out of them, the deepest first. Without any, everything here goes along the axes.
        double facing[3][3];
        const int askew=Askance(prev,prev.x+go[0],prev.y+go[1],p.z,body+.004,facing);
        double ex=1.,ey=0.;                               // the directions in which he feels round: along the wall and away from it
        if(askew) { ex=facing[0][1]; ey=-facing[0][0]; const double a=go[0]*ex+go[1]*ey,b=go[1]*ex-go[0]*ey; go[0]=a; go[1]=b; }
        const int axis=abs(go[0])>=abs(go[1])?0:1;        // the one he mostly walks along
        p.x=prev.x; p.y=prev.y;
        const auto settle=[&](double x,double y,double under) {
            p.x=x; p.y=y;
            if(!stood) return;
            airborne=prev.z-under>.38; p.vz=0.;
            p.z=airborne || under>prev.z+.55?prev.z:under;
        };
        // Can he stand there? `level` also rules out walking off an edge.
        const auto open=[&](double x,double y,bool level,double& under) {
            if(!stood) return !Hits(prev,x,y,p.z,body,true) && sole(x,y)<=max(p.z,prev.z)+.6;
            if(level && Hits(prev,x,y,prev.z+.1,body,true)) return false;
            under=sole(x,y);
            if(under>prev.z+.55 || (level && prev.z-under>.38)) return false;
            return !Hits(prev,x,y,prev.z-under>.38?prev.z:under,body,true);
        };
        const auto step=[&](double ahead,double aside,bool level,double& under) {
            const double u=axis?aside:ahead,v=axis?ahead:aside;
            return open(prev.x+(u*ex-v*ey),prev.y+(u*ey+v*ex),level,under);
        };
        const auto moved=[&](double ahead,double aside,double under) {
            const double u=axis?aside:ahead,v=axis?ahead:aside;
            settle(prev.x+(u*ex-v*ey),prev.y+(u*ey+v*ex),under);
        };
        double under=prev.z;
        // Along each of them in turn. In a bend the next piece comes towards him: then a hair away from it as well.
        for(int k=0;k<askew;k++) {
            const double tx=facing[k][1],ty=-facing[k][0],gx=go[0]*ex-go[1]*ey,gy=go[0]*ey+go[1]*ex,part=gx*tx+gy*ty;
            if(abs(part)<.12*std::hypot(gx,gy)) continue;
            for(double off:{0.,.002+.15*abs(part),.004+.4*abs(part)}) {
                const double x=prev.x+tx*part+facing[k][0]*off,y=prev.y+ty*part+facing[k][1]*off;
                if(!open(x,y,false,under)) continue;
                // From the one wall back to the other: he is in a corner. There he stands still, and does not hop between them.
                if(crash.Back(x-prev.x,y-prev.y)) { settle(prev.x,prev.y,sole(prev.x,prev.y)); p.speed=0.; return; }
                settle(x,y,under);
                return;
            }
        }
        // Everything along the railway lies askew: there he slides along the wall itself.
        double along=0.,aside=0.,rails=0.;
        if(RailNear(prev.x,prev.y,24.,along,aside,rails) &&
           (rail.Solid(prev.x+(go[0]*ex-go[1]*ey),prev.y+(go[0]*ey+go[1]*ex),prev.z,body) || InTunnel(prev.x,prev.y,prev.z))) {
            const double line=RailAt(along).yaw;
            for(double turn:{0.,Tau*.25}) {
                const double ux=std::cos(line+turn),uy=std::sin(line+turn),part=(go[0]*ex-go[1]*ey)*ux+(go[0]*ey+go[1]*ex)*uy;
                if(abs(part)<.15*std::hypot(go[0],go[1])) continue;
                // In a bend the wall comes towards him, so a hair away from it as well.
                for(double off:{0.,.004+.2*abs(part),-.004-.2*abs(part)}) {
                    const double x=prev.x+ux*part-uy*off,y=prev.y+uy*part+ux*off;
                    if(!open(x,y,false,under)) continue;
                    settle(x,y,under);
                    return;
                }
            }
            settle(prev.x,prev.y,sole(prev.x,prev.y));
            p.speed=0.;
            return;
        }
        if(step(go[axis],0.,false,under)) { moved(go[axis],0.,under); return; }
        // Caught on the edge of a doorway or a post: he slips around it when there is room right beside it.
        const double ahead=go[axis],side=go[1-axis],way=ahead<0.?-1.:1.,pace=abs(ahead);
        // (From standing still his first step is shorter the more pictures a second: with a fixed .004 m nothing helped him past a doorpost above seventy of them.)
        if(stood && pace>(wens.oud?.004:14.4*dt*dt)) {
            // Right in front of a tree or a lamp post he walks round it as well: that is no wall.
            const double fx=axis?-way*ey:way*ex,fy=axis?way*ex:way*ey;
            const int most=Slim(prev.x+fx*.35,prev.y+fy*.35,prev.z,body)?20:6;
            for(int k=1;k<=most;k++) for(int turn:{1,-1}) {
                const double lean=(side<0.?-turn:turn),shift=lean*.045*k;
                // Not against the way he steers, except past a ridge he can clear in this very step.
                const bool against=turn<0 && abs(side)>.35*pace;
                if(against && k>1) continue;
                double there=0.;
                if(!step(0.,shift,true,there) || !step(way*.02,shift,true,there) || !step(way*.15,shift,true,there) || !step(way*.3,shift,true,there)) continue;
                const double move=abs(shift)<=pace?shift:lean*pace*.7;
                const double on=abs(shift)<=pace?ahead:0.;
                if(!step(on,move,true,there)) continue;
                moved(on,move,there);
                return;
            }
        }
        if(step(0.,side,false,under) && abs(side)>1.e-9) { moved(0.,side,under); return; }
        // Leaning into a wall with a ridge in it: back off the width of that ridge, and on.
        if(stood && abs(side)>1.e-9 && step(-way*.045,side,true,under) && crash.Ridge(prev)) {
            moved(-way*.045,side,under);
            return;
        }
        if(stood && !wens.oud && stuurhand.voet.Hop(*this,prev,dx,dy)) return;                     // a low step: up he hops (IslandHulpVoet.cpp)
        settle(prev.x,prev.y,sole(prev.x,prev.y));
        p.speed=0.;
    };
    if (foot) {
        const double high=max(p.z,prev.z);
        if (floor>high+2.2) floor=sole(p.x,p.y);
        // A wall of rock or the side of a bridge is not a step, however high he jumps. Out of the water he pulls himself up.
        if (!stood && floor>high+.6 && sole(prev.x,prev.y)<=prev.z+.6) {
            if (prev.z<1.3 && floor<=high+4.7 && !Obstructed(p.x,p.y,floor+.05,.3)) {
                hoistFrom=hoistTo=prev;
                hoistTo.x=p.x; hoistTo.y=p.y; hoistTo.z=floor;
                hoistTo.speed=hoistTo.vz=hoistTo.pitch=hoistTo.bank=0.;
                hoist=hoistTime=.3+.11*(floor-prev.z);
                chute=skydive=false;
                p=prev;
                return;
            }
            sidle();
            floor=sole(p.x,p.y);
        }
    }
    if (boat) {
        if (!Wallow(c,prev,floor,dt)) return;
    } else if (plane || heli) {
        if (heli && Shifter()) {
            // It lands on its wheels and simply drives on.
            if (airborne && floor>-.34 && p.z<=floor+.05 && p.vz<=.05 && floor-prev.z<=50.*dt+.3) {
                const double fall=-p.vz;
                Shift(Kind::Car);
                airborne=autoLand=false; p.z=floor; p.vz=0.;
                motion.springSpeed=min(3.2,fall*.17); motion.landing=.39;
                if(fall>3.) sound=Cue::Thud;
            } else if (p.z<floor) {
                // Up a cliff he climbs fast, but he does not jump: until he is over it he goes on no further than that.
                const double most=prev.z+50.*dt;
                const double mx=p.x-prev.x,my=p.y-prev.y;
                for(double part:{.6,.3,.1,0.}) {
                    if(floor<=most) break;
                    p.x=prev.x+mx*part; p.y=prev.y+my*part;
                    floor=Floor(p.x,p.y,max(p.z,prev.z));
                    if(part==0.) { floor=min(floor,most); p.vz=max(p.vz,14.); hold=max(hold,p.z+4.); }     // straight up in front of him
                }
                if(airborne && floor>prev.z+.1) p.vz=max(p.vz,12.);
                p.z=max(p.z,floor);
            }
        } else {
        if (airborne && p.z<=floor+.13 && crash.Touchdown(*this,prev,gas)) return;
        if (airborne && p.z<=floor+.13 && p.vz<=.05 && Alight(floor)) {
            airborne=autoLand=false;
            if (active==Aircraft && p.x>=strook::Strips[0].x0+612. && p.x<strook::Strips[0].x0+1009. && abs(p.y-strook::Strips[0].y0)<91.) touchedDown=true;
            pause=guided?4.:.8;
            guided=false;
        }
        if (!airborne && prev.z-floor>1.+abs(p.speed)*dt) { airborne=true; p.z=prev.z; p.vz=0.; hold=p.z; }       // off the edge of a roof
        else if (!airborne && floor-prev.z>1.+abs(p.speed)*dt && Floor(prev.x,prev.y,prev.z)<=prev.z+1.) { p.x=prev.x; p.y=prev.y; p.z=prev.z; p.speed*=-.3; }
        else if (!airborne) { p.z=floor; if(plane) p.pitch=0.; if(plane) p.bank=0.; roll=0.; hold=p.z; }
        else if (p.z<floor+.13) p.z=min(floor+.13,max({p.z,Terrain(p.x,p.y)+.13,prev.z+(20.+2.*abs(p.speed))*dt}));       // up under the edge of a roof: fast, but not in one jump (the ground does put it on top at once)
        }
    } else if (car) {
        if (!Roll(prev,floor,gas,steer,dt)) return;       // IslandDrive.cpp: springs, jumps and landings
    } else {
        if (!airborne) {
            const Ramp* ramp=OnRamp(prev.x,prev.y);
            if (ramp && ramp->base<1.) ramp=nullptr;
            const build::Kick kick=toybox.Under(prev,p,dx,dy);
            if (prev.z-heave-floor>grounding::Drop || (ramp && Along(*ramp,p.x,p.y)>ramp->run)) {
                airborne=true;
                const double climb=ramp?p.speed*(ramp->north?dy:dx)*ramp->dir*ramp->rise/ramp->run:kick.lip?p.speed*kick.slope:0.;
                p.vz=max(ramp || kick.lip?2.:0.,climb);
            } else if (floor>prev.z-heave+grounding::Climb) sidle();
            else { p.z=floor; p.pitch=0.; }
        }
        if (airborne) {
            if (!chute && !skydive && p.vz< -15. && p.z-floor>12.) { chute=true; sound=Cue::Chute; }
            if (skydive && p.z-floor<75.) { skydive=false; chute=true; sound=Cue::Chute; }
            // From very high up he comes down faster, so that the way home never gets dull.
            if (chute) p.vz=Approach(p.vz,-5.4-clamp((p.z-floor-150.)*.06,0.,24.),dt*30.);
            else if (skydive) p.vz=Approach(p.vz,-38.-clamp((p.z-floor-400.)*.05,0.,34.),dt*15.);
            else if(foot) lekker.Fall(*this,p.vz,dt);                          // 16 m/s2, and less with balloons in his hand
            else p.vz-=dt*16.;
            p.z+=dt*p.vz;
            if (p.vz>0.) if(const double roof=Roof(p.x,p.y,prev.z)-1.6; p.z>roof) { p.z=max(prev.z,roof); p.vz=0.; }
            if (p.z<=floor) {
                p.z=floor; p.pitch=0.; p.bank=0.;
                if(p.vz< -2.) motion.landing=.28;
                const double fell=-p.vz;
                if(chute && floor>.14) Announce(Toast::Landed,0);
                airborne=chute=skydive=false; p.vz=0.;
                if(foot && p.speed>1.) motion.stride=std::floor(motion.stride*2.+1.)*.5;          // off one foot, down on the other
                if(foot) BounceUp(p,fell,c);
            }
        }
    }
    const double radius=Radius(active);
    if (!foot) crash.Plough(*this,prev);
    if (foot?Hits(prev,p.x,p.y,p.z,radius,true):crash.Met(*this,prev,radius) && !crash.Bounce(*this,prev,radius,gas,clamp(c.steer,-1.,1.),dt)) {
        p.x=prev.x; p.y=prev.y;
        if (plane && airborne) { p.z=max(p.z,prev.z); p.vz=13.; crash.twist=max(crash.twist,1.4); }          // up, and swinging away from it: never a jump of its wings through something else
        else if (heli && airborne) { p.z=max(p.z,prev.z); p.vz=max(p.vz,7.); p.speed*=-.3; hold=max(hold,p.z+4.); }
        else if(foot) sidle();
        if (!foot && bounceCooldown<=0.) { sound=Cue::Thud; bounceCooldown=.6; }
    }
    if (&p!=&fleet[active]) return;   // the ride blew up: he is on his parachute now
    motion.path+=Distance(prev,p);
    if (foot) {
        // Count real steps after the wall slide, so a held stick cannot keep
        // his legs, head and footsteps running while he stands still.
        const double walked=min(Distance(prev,p),dt*8.);
        const double pace=walked/max(.00001,dt);
        motion.gait+=(pace-motion.gait)*(1.-std::exp(-dt*18.));
        motion.beside+=((!airborne && pace>1.?clamp(Wrap(std::atan2(p.y-prev.y,p.x-prev.x)-p.yaw),-1.3,1.3):0.)-motion.beside)*(1.-std::exp(-dt*9.));
        // He sets off with the foot whose turn it is: it leaves the ground at once.
        if(!airborne && pace>.05 && motion.gait-pace*(1.-std::exp(-dt*18.))<.02) { const double part=motion.stride-std::floor(motion.stride); motion.stride+=(part<.08?.08:part<.16?part:part<.58?.58:part<.66?part:1.08)-part; }
        if(!airborne) motion.stride+=walked/tred::Stride(pace);
        const Basin* pool=Pool(p.x,p.y,p.z);
        const double level=pool?pool->level:tocht::hol::Droog(p.x,p.y,p.z)?-1.e3:0.;      // in the treasure hall under the sunken city it is dry
        const double bed=pool?PoolBed(*pool,p.x,p.y,p.z):p.z<1.?Bed(p.x,p.y):Surface(p.x,p.y);
        if (bed<level-Chest && p.z<level-(airborne?.35:Chest) && (!airborne || p.vz<=0.)) { tide=level; Plunge(airborne?-p.vz:0.); return; }
        const double was=wade;
        wade=airborne || (!pool && p.z>0.)?0.:clamp((level-p.z)/Chest,0.,1.);
        if (was<=.02 && wade>.02 && p.speed>2.5) { spray=p; spray.z=level; splash=max(splash,.4); }
        tide=swim || wade>0.?level:0.;
    }
    else if (const Basin* pool=boat || (airborne && !car)?nullptr:Pool(p.x,p.y,p.z+.05); pool && pool->depth>.7 && p.z<pool->level-.5) {
        // Nothing drives out of a swimming pool: a splash, and it stands on the edge again.
        Refuge way(*this,Shifter()?Kind::Car:KindOf(active),Ride().length);
        way.wings=Shifter(); way.mover=active; way.mud=Wades(Ride());
        const Pose edge=way.Find(p);
        Wet();
        spray.z=pool->level; airborne=false; p.vz=0.;
        safe=edge;
        return;
    }
    else if (Floater()) {
        // Wheels reach the bottom, or it floats. Under way between the two it does not lose its speed.
        if (car && p.z<-.34) { const double speed=p.speed; heave=0.; hulls[active]=Buoy{}; Shift(Kind::Boat); if(airborne || speed>9.) { spray=p; splash=.95; sound=Cue::Splash; } airborne=false; p.vz=max(p.vz,-7.); }
        else if (heli && airborne && floor<-.34 && p.z<=Afloat+.1+Surf(p.x,p.y).z && p.vz<=.05) {
            // Near the water it is drawn level already: from there it goes down on its floats and comes up.
            hulls[active]=Buoy{}; hulls[active].slam=-p.vz; Shift(Kind::Boat); airborne=autoLand=false; p.vz=max(p.vz,-7.); heave=0.;
            spray=p; splash=.95; sound=Cue::Splash; motion.landing=.39;
        }
    }
    else if (!boat && p.z<.14 && (floor<.14 || !airborne) && !(car && (dino::Fords(p.x,p.y) || shape::Fords(p.x,p.y) || blokken.Droog(p.x,p.y,p.z)))) { Wet(); return; }      // through a ford it drives on
    // (Where he goes back to out of the sea. Not halfway up a rock or with his nose in one; and turned round, what was up is down.)
    if (!airborne && !boat && p.z>2.65 && !OnRamp(p.x,p.y) && Distance(safe,p)>14. && !toybox.On(p.x,p.y) && !(p.z>Surface(p.x,p.y)+2. && (pencil.carpet.on || pencil.Floor(p.x,p.y,p.z+.5,-1.e3)>p.z-1.)) && (wens.oud || abs(p.pitch)+abs(p.bank)<.6)) {
        Pose back=p; back.speed=0.; back.yaw=Wrap(p.yaw+Tau*.5); if(!wens.oud) { back.pitch=-p.pitch; back.bank=-p.bank; }
        if(foot || wens.oud || Buried(*this,active,back)<.1) safe=back;
    }
    if (Outward(p.x,p.y)>4850. && recenter<=0.) {
        p.yaw=std::atan2(-p.y,110.-p.x); recenter=1.;
    }
    airTime=airborne?airTime+dt:0.;
    salto=foot && airborne && saltoTime>0.?max(0.,salto-dt/saltoTime):0.;
}

// Stars are kept. Rings and boost pads come back a little later.
void Game::Collect()
{
    const Pose& p=Player();
    const Kind kind=KindOf(active);
    const bool dier=dieren.Rides(); const double reach=dier?dieren.Rijk():kind==Kind::Walk?3.2:kind==Kind::Car?3.8:kind==Kind::Boat?5.2:9.5;      // on the back of an animal (IslandDieren.h)
    const double mid=p.z+(kind==Kind::Walk?1.:.9);
    for (int i=0;i<int(pickups.size());i++) {
        Pickup& item=pickups[i];
        if (item.taken || item.gone>0.) continue;
        const double d=std::hypot(item.x-p.x,item.y-p.y), dz=dier?dieren.Boven(item.z):abs(item.z-mid);
        if (d>16.) continue;
        if (item.kind==Item::Star) {
            if (d>reach || dz>reach+1.) continue;
            item.taken=true; ++stars;
            Announce(stars>=starTotal?Toast::AllStars:Toast::Star,stars);
            sound=stars>=starTotal?Cue::Cheer:Cue::Star;
        } else if (item.kind==Item::Ring) {
            const double hoop=Aloft()?13.:8.;
            if (d>hoop || dz>hoop) continue;
            item.gone=18.;
            ++rings; combo=streak>0.?combo+1:1; streak=9.;
            if(dier) dieren.Vaart(p.yaw,false); else padBoost=max(padBoost,1.6);
            Announce(Toast::Ring,combo);
            sound=Cue::Ring;
        } else {
            if (dier) { if(d<reach && dz<1.2 && dieren.Vaart(item.yaw,true)) { item.gone=2.5; sound=Cue::Pad; lastPickup=i; } continue; }
            if (airborne || kind==Kind::Walk || d>4.6 || dz>2.6) continue;
            item.gone=2.5;
            padBoost=2.6;
            Pose& ride=fleet[active];
            // Line up with the arrow a little, then shove.
            if (std::cos(ride.yaw-item.yaw)>.3) ride.yaw=Wrap(ride.yaw+Wrap(item.yaw-ride.yaw)*.35);
            ride.speed=max(ride.speed,min(Ride().drive.top*1.28,ride.speed+17.));
            sound=Cue::Pad;
        }
        lastPickup=i;
    }
}

namespace
{
// Places a call can happen. `room` is the half length of the loop a runaway toy drives.
const Venue Venues[]={
    {"stadion","bij het stadion",at::SX(652.),at::SY(-32.),Setting::Road,0.},
    {"stuntpark","in het stuntpark",at::PX(-1365.),at::PY(52.),Setting::Road,0.},
    {"weststad","in West-stad",wijk::Place("weststad").x,wijk::Place("weststad").y,Setting::Road,0.},
    {"ooststad","in Oost-stad",wijk::Place("ooststad").x,wijk::Place("ooststad").y,Setting::Road,0.},
    {"haven","bij de haven",PierX-24.,70.,Setting::Road,0.},
    {"vliegveld","op het vliegveld",at::VX(-150.),at::VY(2.),Setting::Road,62.},
    {"brug","bij de brug",866.,-104.,Setting::Road,0.},
    {"oostkust","aan de oostkust",wijk::Place("oostkust").x,wijk::Place("oostkust").y,Setting::Road,0.},
    {"bos","bij het bos",-1200.,-716.,Setting::Road,0.},
    {"plein","op het plein",at::SX(826.),at::SY(98.),Setting::Road,0.},
    {"westkust","aan de westkust",wijk::Place("westkust").x,wijk::Place("westkust").y,Setting::Road,0.},
    {"landing","op de landingsbaan",at::VX(470.),at::VY(4.),Setting::Road,90.},
    {"zee","op zee",1150.,-470.,Setting::Water,0.},
    {"westmeer","op het westmeer",Lakes[0].x-80.,Lakes[0].y+40.,Setting::Water,0.},
    {"oostmeer","op het oostmeer",Lakes[1].x+90.,Lakes[1].y-30.,Setting::Water,0.},
    {"baai","in de baai",-330.,520.,Setting::Water,0.},
    {"heuvel","op de heuvel",52.,-330.,Setting::Wild,0.},
    {"bergpas","op de bergpas",60.,-2420.,Setting::Wild,0.},
    {"bergwei","in de bergen",730.,-2490.,Setting::Wild,0.},
    {"ziekenhuis","naar het ziekenhuis",HospitalX,HospitalY,Setting::Road,0.},
};
constexpr int HospitalVenue=int(std::size(Venues))-1;
const Story Stories[]={
    // Police: finding and bringing back, never chasing people.
    {Service::Police,Kind::Car,Task::Catch,Subject::Toycar,-1,false,
        "De speelgoedauto van Tim is op hol geslagen!","Vang hem","Hebbes!","","Tim is superblij!"},
    {Service::Police,Kind::Car,Task::Fetch,Subject::Duck,-1,true,
        "Reuze-eend Kwak is weggewaaid!","Haal Kwak op","Kwak klimt aan boord...","Breng Kwak terug","Kwak is weer thuis!"},
    {Service::Police,Kind::Car,Task::Fetch,Subject::Person,-1,true,
        "Sam is verdwaald en zoekt zijn mama.","Haal Sam op","Sam stapt in...","Breng Sam naar mama","Mama is heel blij!"},
    {Service::Police,Kind::Car,Task::Fetch,Subject::Ball,-1,true,
        "De wedstrijdbal is weggerold!","Haal de bal op","Bal aan boord...","Breng de bal","De wedstrijd kan beginnen!"},
    {Service::Police,Kind::Heli,Task::Stay,Subject::Person,-1,false,
        "Een wandelaar is verdwaald.","Zoek hem","Gevonden! Schijn met je lamp...","","De wandelaar weet de weg weer!"},
    {Service::Police,Kind::Heli,Task::Stay,Subject::Balloon,-1,false,
        "Een ballon is losgeraakt!","Vlieg ernaartoe","Je wijst hem de weg...","","De ballon landt veilig!"},
    // Fire: small fires and things that are stuck up high.
    {Service::Fire,Kind::Car,Task::Douse,Subject::Flames,-1,false,
        "Brand! Een container staat in brand.","Rijd erheen","Blussen! Blijf dichtbij...","","Brand meester!"},
    {Service::Fire,Kind::Car,Task::Douse,Subject::Flames,-1,false,
        "Het kampvuur is veel te groot geworden.","Rijd erheen","Blussen! Blijf dichtbij...","","Het vuur is uit!"},
    {Service::Fire,Kind::Car,Task::Stay,Subject::Ball,-1,false,
        "De strandbal zit vast in de palmboom.","Rijd erheen","De ladder gaat omhoog...","","De bal is weer beneden!"},
    {Service::Fire,Kind::Car,Task::Douse,Subject::Flames,-1,false,
        "De hooibalen roken!","Rijd erheen","Blussen! Blijf dichtbij...","","Alles is weer veilig!"},
    // Ambulance: small troubles, always a good ending.
    {Service::Medic,Kind::Car,Task::Fetch,Subject::Person,0,true,
        "Een voetballer heeft zijn enkel verzwikt.","Haal hem op","Voorzichtig instappen...","Breng hem","De dokter helpt hem. Top!"},
    {Service::Medic,Kind::Car,Task::Fetch,Subject::Person,-1,true,
        "Opa is een beetje duizelig.","Haal opa op","Opa stapt rustig in...","Breng opa","Opa voelt zich al beter!"},
    {Service::Medic,Kind::Car,Task::Fetch,Subject::Person,-1,true,
        "Een fietser is gevallen en heeft een pleister nodig.","Haal haar op","Instappen maar...","Breng haar","Pleister erop. Klaar!"},
    {Service::Medic,Kind::Heli,Task::Hoist,Subject::Person,-1,true,
        "Een zwemmer is moe geworden.","Vlieg laag boven hem","Takelen! Blijf hangen...","Vlieg hem","Gered! Goed gedaan!"},
    {Service::Medic,Kind::Heli,Task::Hoist,Subject::Person,-1,true,
        "Iemand zit vast op een bootje.","Vlieg laag erboven","Takelen! Blijf hangen...","Vlieg haar","Veilig aan land!"},
};
}
int VenueCount() { return int(std::size(Venues)); }
const Venue& VenueAt(int index) { return Venues[clamp(index,0,VenueCount()-1)]; }
int StoryCount() { return int(std::size(Stories)); }
const Story& StoryAt(int index) { return Stories[clamp(index,0,StoryCount()-1)]; }

Service Game::ServiceOf(const Model& ride)
{
    for(const char* id:{"Politie","PoliceSuv","Ecureuil"}) if(!std::strcmp(ride.id,id)) return Service::Police;
    for(const char* id:{"Brandweer","FireVan","Spuitwagen"}) if(!std::strcmp(ride.id,id)) return Service::Fire;
    for(const char* id:{"Ambulance","AW139"}) if(!std::strcmp(ride.id,id)) return Service::Medic;
    return Service::None;
}

void Game::EndCall()
{
    if(callFire>=0 && callFire<int(fires.size())) fires[callFire].heat=-1.e9;
    call={};
}

// The next call for the ride he sits in. Stories and places take turns, so every
// call is a different trip and the same list comes back in the same order.
void Game::Dispatch()
{
    const Service duty=Duty();
    if(duty==Service::None) return;
    const Kind family=KindOf(active)==Kind::Heli?Kind::Heli:Kind::Car;
    std::vector<int> fitting;
    for(int i=0;i<StoryCount();i++) if(Stories[i].service==duty && Stories[i].ride==family) fitting.push_back(i);
    if(fitting.empty()) return;
    int& turn=callTurn[int(duty)];
    const Pose& p=Player();
    Call next;
    next.service=duty;
    next.story=fitting[turn%fitting.size()];
    const Story& story=Stories[next.story];
    // A place of the right sort that is a real trip away, and another one to end at.
    // Not too far either: the island is big and he is small.
    const auto pick=[&](Setting sort,bool roomy,int skip,const Pose& from,int serial) {
        std::vector<int> local,distant;
        for(int i=0;i<VenueCount();i++) {
            const Venue& place=Venues[i];
            if(i==skip || i==HospitalVenue || place.sort!=sort || roomy!=(place.room>0.)) continue;
            const double away=std::hypot(place.x-from.x,place.y-from.y);
            if(away<170.) continue;
            // The ambulance works the side of the island its hospital is on.
            if(duty==Service::Medic && family==Kind::Car && std::hypot(place.x-HospitalX,place.y-HospitalY)>1600.) continue;
            (away<(family==Kind::Heli?2900.:1500.)?local:distant).push_back(i);
        }
        const auto& list=local.empty()?distant:local;
        return list.empty()?-1:list[serial%list.size()];
    };
    const bool afloat=story.task==Task::Hoist;
    const Setting sort=afloat?Setting::Water:family==Kind::Heli && story.guest==Subject::Person?Setting::Wild:Setting::Road;
    next.place=story.scene>=0?story.scene:pick(sort,story.task==Task::Catch,-1,p,turn/int(fitting.size())+turn);
    if(next.place<0) return;
    const Venue& where=Venues[next.place];
    const Pose around{where.x,where.y,Ground,0.};
    next.scene=afloat?Place(Kind::Boat,around,6.):Place(Kind::Car,around,5.);
    next.guest=next.scene;
    if(story.guest==Subject::Balloon) next.guest.z+=58.;
    next.goal=next.scene;
    if(story.deliver) {
        next.home=duty==Service::Medic?HospitalVenue:pick(Setting::Road,false,next.place,next.scene,turn+1);
        if(next.home<0) next.home=HospitalVenue;
        const Venue& end=Venues[next.home];
        // The rescue helicopter sets down on the hospital's own pad.
        next.goal=duty==Service::Medic && family==Kind::Heli?heliport:
            Place(Kind::Car,{end.x,end.y,Ground,0.},5.);
    }
    next.stage=1;
    next.need=story.task==Task::Stay?4.5:story.task==Task::Hoist?4.:story.task==Task::Fetch?2.2:0.;
    const double pace=max(16.,Ride().drive.top*.5);
    next.par=18.+next.need+(Distance(p,next.scene)+(story.deliver?Distance(next.scene,next.goal):0.))/pace;
    if(story.task==Task::Douse) {
        if(callFire<0 || callFire>=int(fires.size())) { callFire=int(fires.size()); fires.push_back({}); }
        fires[callFire]={next.scene.x,next.scene.y,next.scene.z,1.};
    }
    ++turn;
    call=next;
    Announce(Toast::Call,next.story);
    sound=Cue::Radio;
}

// The call of a friend, as he tells it. `heat`: how much of a fire is left there.
void Game::Theirs(const Call& his,double heat)
{
    if(his.story<0 || his.story>=StoryCount() || his.stage<1 || his.stage>4) return;
    const int was=call.theirs && call.story==his.story?call.stage:0;
    if(was==4) return;
    const double clock=was?call.clock:0.;
    if(!was) EndCall();
    call=his; call.theirs=true; call.clock=clock;
    if(Stories[his.story].task==Task::Douse && his.stage<4) {
        if(callFire<0 || callFire>=int(fires.size())) { callFire=int(fires.size()); fires.push_back({}); }
        if(was) fires[callFire].heat=min(fires[callFire].heat,heat); else fires[callFire]={his.scene.x,his.scene.y,his.scene.z,heat};
    }
    if(!was) { Announce(Toast::Call,his.story); sound=Cue::Radio; }
    if(his.stage==3 && was!=3) { Announce(Toast::Aboard,his.story); sound=Cue::Aboard; }
    if(his.stage==4) {
        call.done=5.; ++rescues[int(his.service)];
        if(callFire>=0 && callFire<int(fires.size())) fires[callFire].heat=-1.e9;
        Announce(Toast::Rescue,his.medals); sound=Cue::Cheer;
    }
}

void Game::Calls(double dt)
{
    if(call.stage==0) return;
    if(call.stage==4) {
        call.done-=dt;
        if(call.done<=0.) {
            EndCall();
            // He already switched the siren back on: the next call comes at once.
            if(siren) Dispatch();
        }
        return;
    }
    if(call.theirs) { call.clock+=dt; if(callFire>=0 && call.stage<3 && Stories[call.story].task==Task::Douse) call.busy=1.-clamp(fires[callFire].heat,0.,1.); return; }
    const Service duty=Duty();
    // Stepping out keeps the call. Driving off in something else gives it back.
    if(active!=Foot && duty!=call.service) { EndCall(); return; }
    if(duty!=call.service) return;
    const Story& story=Stories[call.story];
    const Pose& p=Player();
    call.clock+=dt;
    const bool heli=Is(Kind::Heli);
    const auto finish=[&] {
        call.stage=4; call.done=5.;
        call.medals=call.clock<=call.par?3:call.clock<=call.par*1.6?2:1;
        ++rescues[int(call.service)];
        siren=false;
        if(callFire>=0 && callFire<int(fires.size())) fires[callFire].heat=-1.e9;
        Announce(Toast::Rescue,call.medals);
        sound=Cue::Cheer;
    };
    if(call.stage==3) {
        call.guest=p;
        const double away=std::hypot(call.goal.x-p.x,call.goal.y-p.y);
        const bool there=heli?away<26. && p.z-Floor(p.x,p.y,p.z)<14.:away<11. && abs(p.speed)<5.;
        if(there) finish();
        return;
    }
    if(story.task==Task::Catch) {
        // The toy car laps a long loop and sprints a little when he comes close.
        const double room=max(30.,Venues[call.place].room),flat=room*.2;
        const double range=std::hypot(call.guest.x-p.x,call.guest.y-p.y);
        call.turn+=dt*(range<30.?15.:10.5)/room;
        const double a=call.turn;
        call.guest.x=call.scene.x+room*std::cos(a);
        call.guest.y=call.scene.y+flat*std::sin(a);
        call.guest.yaw=std::atan2(flat*std::cos(a),-room*std::sin(a));
        call.guest.z=Surface(call.guest.x,call.guest.y);
        call.stage=range<60.?2:1;
        if(range<5.2+Ride().length*.4) finish();
        return;
    }
    if(story.task==Task::Douse) {
        const bool spraying=hose==callFire && callFire>=0;
        call.stage=spraying?2:1;
        call.busy=callFire>=0?1.-clamp(fires[callFire].heat,0.,1.):0.;
        if(callFire>=0 && fires[callFire].heat<=0.) finish();
        return;
    }
    const double flat=std::hypot(call.guest.x-p.x,call.guest.y-p.y);
    bool close=false;
    if(story.task==Task::Hoist) close=flat<20. && p.z-call.guest.z<38. && abs(p.speed)<9.;
    else if(heli) close=flat<46. && abs(p.z-call.guest.z)<70.;
    else close=flat<10.+Ride().length*.4 && abs(p.speed)<(story.task==Task::Stay?6.:4.5);
    call.stage=close?2:1;
    call.busy=close?call.busy+dt/call.need:max(0.,call.busy-dt*.25);
    if(call.busy<1.) return;
    call.busy=0.;
    if(!story.deliver) { finish(); return; }
    call.stage=3; call.aboard=true;
    Announce(Toast::Aboard,call.story);
    sound=Cue::Aboard;
}

namespace {
struct Outlook { double cover,rain,mist,wind,least,most,snow=0.; };
// Sunny, cloudy, rain, storm, mist, snow: what each one aims for and how long it stays.
constexpr Outlook Outlooks[]={
    {.2,0.,0.,.22,150.,230.},{.6,0.,.05,.4,80.,130.},{.86,.62,.16,.55,65.,100.},
    {1.,1.,.22,1.,55.,80.},{.34,0.,1.,.08,55.,85.},{.6,0.,.13,.16,110.,170.,1.}};
double Smooth(double a,double b,double x)
{
    const double t=clamp((x-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}
constexpr double Sunrise=6.25, Sunset=18.75;
// When each part of the day starts for the clock button.
constexpr double Dayparts[]={8.,12.5,18.1,22.};
}

double Weather::Sun() const
{
    if(hour>=Sunrise && hour<=Sunset) return std::sin((hour-Sunrise)/(Sunset-Sunrise)*Tau*.5);
    const double late=hour>Sunset?hour-Sunset:hour+24.-Sunset;
    return -.62*std::sin(late/(24.-Sunset+Sunrise)*Tau*.5);
}
double Weather::Daylight() const { return Smooth(-.1,.22,Sun()); }
double Weather::Night() const { return 1.-Smooth(-.13,.07,Sun()); }
Daypart Weather::Part() const
{
    return hour<5.5 || hour>=20.2?Daypart::Night:hour<11.?Daypart::Morning:hour<17.2?Daypart::Noon:Daypart::Evening;
}
void Weather::Set(Climate kind,double at)
{
    const Outlook& aim=Outlooks[int(kind)];
    now=kind; hour=at;
    cover=aim.cover; rain=aim.rain; mist=aim.mist; wind=aim.wind;
    wet=aim.rain>0.?1.:0.;
    snow=aim.snow; white=aim.snow>0. || (winter && aim.rain<=0.)?1.:0.;
    hold=aim.most; rush=bowTime=bow=flash=0.; warp=thunder=-1.; strike=2.5;
    bowShown=false; dark=Night()>.5;
}

void Weather::Winter(bool on)
{
    if(on==winter) return;
    winter=on;
    if(on) { if(rain<=0.) white=1.; wet=0.; } else hold=min(hold,20.);
}

void Game::NextWeather()
{
    Weather& w=weather;
    const Climate before=w.now;
    w.now=Climate((int(w.now)+1)%int(Climate::Count));
    if(w.now==Climate::Snow && kerst.Snowless()) w.now=Climate::Sunny;        // it was turned off
    w.hold=Outlooks[int(w.now)].most;
    w.rush=9.;
    if((before==Climate::Rain || before==Climate::Storm) && w.now!=Climate::Rain && w.now!=Climate::Storm) { w.bowTime=55.; w.bowShown=false; }
    Announce(Toast::Weather,int(w.now));
    sound=Cue::Chime;
}

// He points at the weather he wants: that one, without a word about it. It stays for as long as such weather can.
void Game::SkyTo(Climate kind)
{
    Weather& w=weather; const Climate before=w.now;
    if(kind==Climate::Snow && kerst.Snowless()) w.thaw=0.;
    w.now=kind; w.hold=Outlooks[int(kind)].most; w.rush=9.;
    if((before==Climate::Rain || before==Climate::Storm) && kind!=Climate::Rain && kind!=Climate::Storm) { w.bowTime=55.; w.bowShown=false; }
}
void Game::HourTo(Daypart part)
{
    if(weather.warp<0.?weather.Part()!=part:weather.warp!=Dayparts[int(part)]) weather.warp=Dayparts[int(part)];      // it is that already: then the sun does not go all the way round
}

void Game::NextDaypart()
{
    Weather& w=weather;
    const int next=(int(w.Part())+1)%int(Daypart::Count);
    w.warp=Dayparts[next];
    Announce(Toast::Daytime,next);
    sound=Cue::Chime;
}

// While he looks at the big map. What he does himself waits for him: a race, a fall, a call, a ride at speed.
bool Game::Rests() const
{
    if(airborne || skydive || chute || flip || splashTimer>0. || hoist>0. || riding>=0 || towing || call.stage>0) return false;
    if(space.Busy() || space.stage!=Spaceport::Waiting || fair.Busy() || dinos.Busy() || dorp.Busy() || tocht.Busy() || toybox.open || toybox.round.piece>=0 || yards.Busy() || yards.task.job!=Work::Free) return false;
    if(werf.on==Werf::Earth) return false;                          // he does not fall on while he looks at the map
    return rail.aboard>=0?!rail.cab && !rail.mate:std::abs(Player().speed)<.6;
}
namespace
{
// Where the driver stands: a train may say so itself.
template<class T> double CabOf(const T& t) { if constexpr(requires { t.Cab(); }) return t.Cab(); else return 3.; }
}
bool Game::Catch(int train)
{
    if(train<0 || train>=int(rail.trains.size()) || space.Busy()) return false;
    rail.Off(); fair.Off(); spel.Off(); dinos.Off(); dieren.Off(); dorp.Off(); tocht.Off(); speelkamer.Off(); klein.Off(); heldpak.Off();
    crash.Renew(*this);
    outing=-1; convoyTime=-1.;
    if(active!=Foot && airborne) fleet[active]=base[active];       // his plane does not stay hanging in the air
    SetActive(Foot);
    werf.Off();                                                    // nor does he sit in the crane and in the train at once
    Train& t=rail.trains[size_t(train)];
    rail.aboard=train; rail.cab=!t.Passengers() && rail.Driver(train)<0; rail.mate=!t.Passengers() && !rail.cab; rail.leaving=false; rail.look=0.; rail.next=-1;
    rail.seat=rail.cab || rail.mate?CabOf(t):t.Engine()+6.;
    if(rail.cab) { t.driven=true; t.dwell=0.; } else if(t.stop>=0) t.dwell=max(t.dwell,3.);
    rail.events|=Railway::Boarded|(rail.cab?Railway::Cab:0);
    fleet[Foot]=rail.Seat();
    splash=show=notice=0.;
    sound=Cue::Aboard;
    return true;
}
bool Game::Escort(const Pose& other,bool air)
{
    if(space.Busy()) return false;
    const Kind kind=air?Kind::Plane:Kind::Boat;
    const Vehicle ride=KindOf(active)==kind?active:air?Aircraft:Launch;
    if(!present[ride] || KindOf(ride)!=kind) return false;
    const double co=std::cos(other.yaw),si=std::sin(other.yaw),top=ModelAt(model[ride]).drive.top;
    Pose to=other; to.pitch=to.bank=0.; to.vz=0.;
    if(!air) {
        // On the side where the water is deepest, a little behind it.
        double best=0.;
        for(const double side:{-1.,1.}) for(const double off:{26.,38.}) for(const double back:{-6.,-30.}) {
            const double x=other.x+co*back-si*side*off,y=other.y+si*back+co*side*off; double deep=1e9;
            for(double ahead=-10.;ahead<=70.;ahead+=10.) deep=min(deep,-Terrain(x+co*ahead,y+si*ahead));
            if(min(deep,9.)>best+.3) { best=min(deep,9.); to.x=x; to.y=y; }
        }
        if(best<1.8) return false;
    }
    rail.Off(); fair.Off(); spel.Off(); dinos.Off(); dieren.Off(); dorp.Off(); tocht.Off(); speelkamer.Off(); klein.Off(); heldpak.Off();
    crash.Renew(*this);
    outing=-1; convoyTime=-1.;
    if(active!=Foot && active!=ride && airborne) fleet[active]=base[active];
    werf.Off();
    if(air) {
        to.x+=-co*55.-si*22.; to.y+=-si*55.+co*22.;
        for(double d=0.;d<=320.;d+=20.) to.z=max(to.z,max(0.,Terrain(to.x+co*d,to.y+si*d))+45.);
        for(double d=0.;d<=240.;d+=20.) crash.Walls(walls).Near(to.x+co*d,to.y+si*d,14.,[&](int i) { to.z=max(to.z,walls[size_t(i)].top+25.); });
        to.speed=clamp(other.speed,top*.55,top);
        fleet[ride]=to; SetActive(ride);
        airborne=true; hold=to.z;
    } else {
        Refuge way(*this,kind,ModelAt(model[ride]).length); way.mover=ride;
        const Pose spot=way.Find(to);
        if(std::hypot(spot.x-other.x,spot.y-other.y)>140.) return false;
        fleet[ride]=spot; fleet[ride].yaw=other.yaw; fleet[ride].speed=clamp(other.speed,0.,top*.5);
        SetActive(ride);
    }
    splash=show=notice=0.;
    sound=Cue::Reset;
    return true;
}
void Game::Elsewhere(double seconds,bool other,bool later)
{
    Skies(seconds);
    if(other) NextWeather();
    if(later) NextDaypart();
    toastTime=max(0.,toastTime-seconds);
    if(toastTime<=0.) toast=Toast::None;
    if(rail.aboard>=0) return;
    // The same small steps as in the game, so that no train runs past its platform.
    const int count=max(1,int(std::ceil(seconds*120.)));
    for(int i=0;i<count;i++) { time+=seconds/count; rail.Step(*this,Control(),seconds/count); }
}

// One step of the sky. A day takes about a quarter of an hour, most of it daylight.
void Game::Skies(double dt)
{
    Weather& w=weather;
    if(dt<=0.) return;
    const auto dice=[&] {
        w.seed^=w.seed<<13; w.seed^=w.seed>>17; w.seed^=w.seed<<5;
        return (w.seed>>8)*(1./16777216.);
    };
    // Hours per second: a long day, a short night and time to watch the sun go down.
    double pace=w.hour>=7. && w.hour<17.5?10.5/480.:w.hour>=17.5 && w.hour<20.5?3./105.:
                w.hour>=20.5 || w.hour<5.?8.5/160.:2./75.;
    if(w.warp>=0.) {
        double ahead=w.warp-w.hour;
        if(ahead<0.) ahead+=24.;
        pace=max(pace,min(3.2,ahead/dt));
        if(ahead<=pace*dt+1.e-9) { w.hour=w.warp; w.warp=-1.; pace=0.; }
    }
    w.hour+=pace*dt;
    if(w.hour>=24.) w.hour-=24.;
    const bool dark=w.Night()>.5;
    if(dark!=w.dark) {
        w.dark=dark;
        if(w.warp<0. && toast==Toast::None) Announce(Toast::Daytime,dark?int(Daypart::Night):int(Daypart::Morning));
    }

    w.hold-=dt;
    if(w.hold<=0.) {
        // After the rain the sun comes back. Otherwise mostly fine weather, with mist
        // around sunrise and a thunderstorm now and then. No mist over the snow: white on white, he saw nothing any more.
        const Climate before=w.now;
        const double pick=dice();
        if(w.winter) w.now=before==Climate::Snow?(pick<.62?Climate::Sunny:Climate::Cloudy):pick<.72?Climate::Snow:before==Climate::Sunny?Climate::Cloudy:Climate::Sunny;
        else if(before==Climate::Rain || before==Climate::Storm) w.now=pick<.7?Climate::Sunny:Climate::Cloudy;
        else if(before==Climate::Snow) w.now=Climate::Sunny;
        else if(before==Climate::Mist) w.now=Climate::Sunny;
        else if(w.hour>4.6 && w.hour<7.6 && pick<.45) w.now=Climate::Mist;
        else if(before==Climate::Sunny) w.now=pick<.5?Climate::Cloudy:pick<.86?Climate::Rain:Climate::Storm;
        else w.now=pick<.4?Climate::Sunny:pick<.78?Climate::Rain:Climate::Storm;
        const Outlook& next=Outlooks[int(w.now)];
        w.hold=next.least+(next.most-next.least)*dice();
        if((before==Climate::Rain || before==Climate::Storm) && w.now!=Climate::Rain && w.now!=Climate::Storm) { w.bowTime=55.; w.bowShown=false; }
        if((w.now==Climate::Rain || w.now==Climate::Storm || (w.now==Climate::Snow && w.white<.3)) && toast==Toast::None) Announce(Toast::Weather,int(w.now));
    }
    const Outlook& aim=Outlooks[int(w.now)];
    w.rush=max(0.,w.rush-dt);
    const double haste=w.rush>0.?4.:1.;
    w.cover=Approach(w.cover,w.rain>0.?max(aim.cover,.62):aim.cover,dt*.04*haste);
    // Rain waits for the clouds, and the clouds stay until it has stopped.
    w.rain=Approach(w.rain,w.cover>.55?aim.rain:0.,dt*.07*haste);
    // Snow as well. What falls stays: in half a minute the land is white, and it is gone again two minutes after the last flake.
    // In the weeks round Christmas it stays until rain washes it away. It never changes how a ride goes.
    w.snow=Approach(w.snow,w.cover>.45 && w.rain<.05?aim.snow:0.,dt*.09*haste);
    const double lay=w.white;
    if(w.snow>.05) w.white=min(1.,w.white+dt*w.snow*.032*haste);
    else if(w.rain>.05) w.white=max(0.,w.white-dt*w.rain*.06*haste);
    else if(!w.winter) w.white=max(0.,w.white-dt*(w.now==Climate::Snow?0.:w.Sun()>.15 && w.cover<.5?.011:.006)*(haste>1.?2.:1.));
    if(w.thaw>0.) { w.thaw-=dt; w.snow=Approach(w.snow,0.,dt*.8); w.white=max(0.,w.white-dt*.16); }
    w.mist=Approach(w.mist,aim.mist,dt*.035*haste);
    w.wind=Approach(w.wind,aim.wind,dt*.06*haste);
    w.wet=w.rain>.05?min(1.,w.wet+dt*w.rain*.14*haste):w.white<lay?min(.42,w.wet+dt*.02):max(0.,w.wet-dt*(w.snow>.3?.05:.0075));      // the puddles last two minutes after the rain

    // A rainbow after the rain, for as long as the sun is up to make one.
    w.bowTime=max(0.,w.bowTime-dt);
    const bool bright=w.bowTime>0. && w.rain<.3 && w.Sun()>.12 && w.cover<.8;
    w.bow=Approach(w.bow,bright?1.:0.,dt*(bright?.22:.12));
    if(w.bow>.45 && !w.bowShown) {
        w.bowShown=true;
        if(toast==Toast::None) Announce(Toast::Rainbow,0);
    }

    // Lightning strikes far from the player. The thunder follows at the speed of sound,
    // but never more than a few seconds later.
    w.flash=max(0.,w.flash-dt*2.2);
    if(w.thunder>=0.) {
        w.thunder-=dt;
        if(w.thunder<0.) ++w.booms;
    }
    if(w.now==Climate::Storm && w.rain>.6) {
        w.strike-=dt;
        if(w.strike<=0.) {
            const Pose& p=Player();
            const double angle=dice()*Tau, away=320.+dice()*780.;
            w.boltX=p.x+std::cos(angle)*away;
            w.boltY=p.y+std::sin(angle)*away;
            w.flash=1.;
            ++w.bolts;
            w.thunder=clamp(away/340.,.5,2.8);
            w.strike=4.5+dice()*7.;
        }
    } else w.strike=min(w.strike,3.);
}

void Game::MatchDay(double dt)
{
    celebration=max(0.,celebration-dt);
    matchNotice=max(0.,matchNotice-dt);
    const auto& p=Player();
    if(active==Aircraft && match==Match::Flying && !airborne && touchedDown &&
       p.x>=at::VX(300.) && p.x<at::VX(697.) && abs(p.y-JumpY)<91.) {
        match=Match::Arrived;
        matchNotice=4.5;
    }
    if(active==Striker && match==Match::Driving && !airborne && abs(p.x-PitchX)<18. && abs(p.y)<22.) {
        match=Match::Goal;
        celebration=5.8;
        matchNotice=4.8;
        sound=Cue::Horn;
    }
}

// Short, optional time trials. Turning off the course simply ends the attempt.
void Game::Activities(double dt)
{
    const Pose& p=Player();
    if (towing) {
        const double goalX=p.x-16.*std::cos(p.yaw),goalY=p.y-16.*std::sin(p.yaw);
        const double factor=min(1.,dt/max(hitch,.094));
        tender.x+=(goalX-tender.x)*factor;
        tender.y+=(goalY-tender.y)*factor;
        tender.yaw=std::atan2(p.y-tender.y,p.x-tender.x);
        if (Terrain(tender.x,tender.y)>-.08 || Obstructed(tender.x,tender.y,.3,.8)) {
            towing=false; tender=Mooring;
        } else if (hitch==0. && Distance(p,Home(Launch))<6.4) {
            towing=false; delivered=16.; sound=Cue::Horn;
            fleet[Launch].speed=0.; pause=1.1;
        }
        return;
    }
    if (run==Free) {
        for(const auto& course:Courses) {
            if (!(Driving() || Sailing()) || Sailing()!=(course.id!=CrossingRun)) continue;
            const double along=(p.x-course.x)*course.dx+(p.y-course.y)*course.dy;
            const double side=(p.x-course.x)*course.dy-(p.y-course.y)*course.dx;
            const double speed=p.speed*(std::cos(p.yaw)*course.dx+std::sin(p.yaw)*course.dy);
            if (along>=0. && along<max(.06,speed*dt) && abs(side)<course.width && speed>1.) {
                run=course.id; elapsed=show=0.;
            }
        }
        return;
    }
    elapsed+=dt;
    if(run==Jump) {
        if(splash>0.) { run=Free; return; }
        if(airborne && p.vz<=0.) return;
        if(airborne && (elapsed<.5 || p.z>Surface(p.x,p.y)+.07)) return;
        score=Distance(takeoff,p);
        if(score<5.) { run=Free; return; }
    } else {
        const auto& course=Courses[run-CrossingRun];
        const double along=(p.x-course.x)*course.dx+(p.y-course.y)*course.dy;
        const double side=(p.x-course.x)*course.dy-(p.y-course.y)*course.dx;
        if (along< -4. || abs(side)>course.width*1.24 || elapsed>100.) {run=Free; return;}
        if (along<course.length) return;
        score=elapsed;
    }
    personalBest=records[run]==0. || (run==Jump ? score>records[run] : score<records[run]);
    if (personalBest) records[run]=score;
    result=run;
    show=3.2;
    run=Free;
}

#include "IslandRooms.inl"
}
#undef hypot
