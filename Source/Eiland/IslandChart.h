#pragma once
// The painter of the map. It knows no place by name: it is given what stands in the world (every road, roof, tree and rail, as the
// builder put them down) and asks the land itself how high it is. So whatever changes in the world changes on the map by itself.
// It paints any piece of the island at any scale, seen from straight above, with the light from the top left. No engine types:
// the tests and a Linux PC paint with it as well as the game (IslandMap.cpp does it on the side, on other threads).
#include "IslandSim.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace island::chart
{
// The paper: how much of the world the map shows.
constexpr uint32_t Offshore=0x185ca2;    // the sea at the edge of the paper, and the table round it
constexpr double MiddleX=0.,MiddleY=0.,Wide=12812.8,High=9856.;

// What the painter asks of the land. The height is Terrain(). Whoever knows more about the country says so here (at the start, once):
// then the map has its colours. The numbers of the kinds are those of the land's own maps (<land>.biome and <land>.zee).
struct Lie { int first=0,second=0; double share=0.; };        // the two kinds that meet here, and how much there is of the second
struct Tarn { double x,y,reach,level; };                    // water with a level of its own, above the sea; it stands where the land lies lower
struct Nature
{
    double (*height)(double x,double y)=nullptr;              // metres
    Lie (*kind)(double x,double y)=nullptr;                   // what grows there: 1 meadow .. 15 tundra. Without it: green, with snow and desert where the game has them
    int (*bed)(double x,double y)=nullptr;                    // what lies on the bed of the sea: 16 reef, 17 lagoon, 18 kelp, 19 pack ice, 20 mud flat, 0 nothing; on the land 21: a crust of salt
    double (*snow)(double x,double y,double z)=nullptr;       // 0 to 1
    double (*stream)(double x,double y)=nullptr;              // below 1: in the water of a river
    const std::vector<Tarn>& (*lakes)()=nullptr;
};
extern Nature nature;

// One model seen from above: a small picture with a height for every point of it (IslandStamps.cpp makes them from the models).
struct Stamp
{
    float cell=.25f,x0=0.f,y0=0.f,low=0.f,high=1.f;     // metres a point; the corner, the lowest and the highest point in the model's own metres
    int w=0,h=0;
    std::vector<uint8_t> rgb,top;                       // top: 0 is nothing, 1..255 from low to high
};
enum class Form : uint8_t { Slab, Box, Gable, Drum, Crown, Cone, Palm, Bush, Stamp };
// Something that stands or lies in the world, in metres.
struct Piece
{
    float x=0.f,y=0.f,low=0.f,top=0.f,c=1.f,s=0.f,halfX=1.f,halfY=1.f;
    float scaleX=1.f,scaleY=1.f,scaleZ=1.f;             // of a stamp
    uint32_t tint=0xffffff;
    int stamp=-1;
    Form form=Form::Box;
    bool lived=false;                                   // it has windows that light up after dark
};
enum class Sort : uint8_t { Road, Track, Path, Snowrun, Ashrun, Rack, Rope };     // from Snowrun on: sledges, small trains and cable cars, always `plain`
struct Course { std::vector<Waypoint> line; double half=5.,outer=0.; int rank=1; bool closed=false; Sort sort=Sort::Road; bool plain=false; };     // plain: without stripes
struct Corner { double x=0.,y=0.; bool lamps=false; double island=0.; };        // where roads meet; the island of a roundabout
struct Facet { float x[3],y[3],z[3]; uint32_t tint=0; };                        // a triangle of a square, a path or a field
struct Glow { float x=0.f,y=0.f,reach=9.f; };                                   // a lamp

// Lets several threads work: calls the second argument for 0..n-1, in any order.
using Crew=std::function<void(int,const std::function<void(int)>&)>;
void Alone(int n,const std::function<void(int)>& job);

// Everything that is on the map.
class Plan
{
public:
    std::vector<Piece> pieces;
    std::vector<Course> courses;
    std::vector<Corner> corners;
    std::vector<Facet> facets;
    std::vector<Basin> pools;
    std::vector<Glow> lamps;
    std::vector<Stamp> stamps;
    bool railway=true;                                  // the railway as well
    std::vector<std::string> stampNames;                // beside the stamps: which model each of them is

    // A model of the world, by the name of its mesh and its material, with where it stands. Knows what is worth drawing, and as what.
    // lo and hi: its box in its own metres; c,s: its turn; tilt: how upright it stands (1: straight up).
    void Add(const char* mesh,const char* skin,const double lo[3],const double hi[3],double x,double y,double z,double c,double s,double tilt,const double scale[3]);
    void AddFacets(const char* skin,const float* xyz,int points,const int* corners,int count);
    // The roads the traffic drives on, and those that only the map of the ways knows.
    // `turns`: the lanes that cars take through a crossing; where those run beside the roads the corner is rounded off.
    // `paved` says whether there really is something to drive on at a place: a way may also lead over grass, and then it is no road.
    void AddRoads(const std::vector<Course>& network,const std::vector<Corner>& meetings,const std::vector<Course>& ways,const std::function<bool(double,double)>& paved={},const std::vector<std::vector<Waypoint>>& turns={});
    // Sorts it all by where it is and measures how far every bit of sea lies from the shore. Once, when everything is in.
    void Settle(const Crew& crew=Alone);

    // Paints w x h points of `cell` metres, the first one with its corner at x0,y0. Four bytes a point: blue, green, red and a number
    // that says what it is: below a half the sea (0 far out, a half at the shore), and above it how well snow stays there.
    // `shine`, one byte a point: what gives light in the dark, windows and lamps.
    void Paint(double x0,double y0,double cell,int w,int h,uint8_t* out,int pitch=0,uint8_t* shine=nullptr,int shinePitch=0) const;

    double Offing(double x,double y) const;             // metres to the shore, 0 on land
    int StampOf(const std::string& mesh) const;
    // The pictures of the models as the game keeps them in Content/Kaart/Stempels.bin. False when the file is of another kind.
    bool ReadStamps(const uint8_t* raw,size_t count);
    std::vector<uint8_t> WriteStamps() const;
    static bool Seen(const char* mesh);                       // does it show on the map at all
    static bool Wanted(const char* skin);               // would AddFacets draw anything of this material?
    static bool Stampable(const char* mesh);            // a model that is drawn with a picture of its own, when there is one
    // Is there a road here, as it is painted at a scale? For the tests.
    bool OnRoad(double x,double y,double slack=0.) const;
private:
    struct Leg { float ax,ay,az,bx,by,bz,half,outer,from,length; int course; uint8_t rank; Sort sort; bool plain=false; };
    struct Zebra { float x,y,c,s,half; };
    struct Cell { std::vector<int> pieces,legs,facets,pools,lamps,zebras; };
    static constexpr double Side=64.;
    int across=0,down=0;
    std::vector<Cell> cells;
    std::vector<Leg> legs;
    std::vector<Zebra> zebras;
    static constexpr double Sounding=8.;
    int soundW=0,soundH=0;
    std::vector<float> offing;
    template<class F> void Reach(double x0,double y0,double x1,double y1,F&& each) const;
    void Sow(std::vector<int> Cell::* list,int id,double x0,double y0,double x1,double y1);
    mutable std::vector<std::pair<std::string,int>> known;
};
}
