#pragma once
// The warm half without the engine: where the great rocks of the red country stand and what of them is solid. What more moves by itself in the south comes here too.
// No engine types: the same rocks stand at the same spot on every computer, and a test can walk round them. Metres; angles in radians.
#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace island
{
struct Block;
namespace zuid
{
// The great rocks (towers, arches, mushrooms ...): found once by natuur-zuid/land/rotsen.cpp, written in IslandZuidRocks.inl. Their boxes: IslandZuidRots.inl.
struct Rock { int kind; double x,y,z,yaw,size; int skin=-1; };      // skin: as with the cliffs; -1 its own; Reefstone: a head of rock in the reef, with coral all over it (land/koppen.cpp, IslandZuidKoppen.inl)
constexpr int Reefstone=6;
const std::vector<Rock>& Rocks();
const char* RockName(int kind);                                 // the mesh: SM_stone_rots_<name>
int RockKind(const char* name);
double RockWide(int kind);                                      // half as wide as it is, at size 1
double RockHigh(int kind);
// Pieces of cliff against every steep step of the land, found by natuur-zuid/land/wanden.cpp (IslandZuidWanden.inl). The front looks along +x of its own; deep: how much its x is
// stretched, so that it leans as the land does. skin: 0 red canyon, 1 pale limestone with green, 2 black lava, 3 grey mountain, 4 grey with moss, 5 dark and icy.
struct Cliff { int kind; double x,y,z,yaw,size,deep; int skin; };
constexpr int Skins=7;
const std::vector<Cliff>& Cliffs();
void RockWalls(std::vector<Block>& out);                        // what stops him, a car and a plane
// Is there something of people here: a road, rails, a place, a city, within so many metres? Water does not count.
bool Taken(double x,double y,double within);
bool Garden(double x,double y);                                  // a place that keeps its old ground, but whose garden is mine: treasure island, the lagoon islands, the beach at the volcano; false where the story needs room

// ------------------------------------------------------------------ the wonders: one place each, found on the land by natuur-zuid/land/vinder.cpp (IslandZuidPlekken.inl)
enum class Find : uint8_t { Model, Pool, Geyser, Vent, Dune, Hole, Liana, Mud, Glow, Flock };
// what: Model puts `name` there (its boxes come from RockKinds when it is a rock, else a post of `a` metres); Pool: water with the skin `name`, `size` its radius, `a` how deep, `b` how far under the edge;
// Dune: `size` half as wide, `a` how high; Hole: into the deep, `size` its radius, `a` how deep; Geyser, Vent: `size` how strong; Liana hangs from height `a`, `b` long.
struct Wonder { Find what; const char* name; double x,y,z,yaw,size,a,b; };      // z: the ground (Pool: its edge); yaw in radians
const std::vector<Wonder>& Wonders();
extern bool Bare;                                               // the finder asks for the land without them
constexpr bool OwnWalls=true;                                   // my rocks bring their own boxes (RockWalls); false: whoever makes all that is drawn solid does it
// A garden under water, in squares of GardenCell metres: what grows in one of them, the same every time. Empty where there is no reef and no lagoon.
struct Coral { const char* model=""; double many=0.,small=.7,big=1.4,clump=0.,wide=30.; int kin=0; double low=-14.,high=-1.5,steep=1.,tilt=0.,sink=.04; float far=130.f; bool shadow=true; bool white=false; double spin=1.; double apart=0.; bool pool=false; };      // pool: lives in and round the pools of the rock shelves (shape::Shelved), many is then per square of 12 m
struct Sprout { uint8_t row; float x,y,z,yaw,size,nx,ny; };
constexpr double GardenCell=12.;
std::span<const Coral> Corals();
void Garden(int cx,int cy,std::vector<Sprout>& out);
bool PoolNear(double x,double y,double within);               // is there a shelf of rock with pools within so many metres
bool OwnReef(double x,double y);                               // here the gardens of the south stand, no others
double ReefTop(double x,double y);                             // the floor of the sea with the coral heads on it
double HeadOver(double x,double y,double half);                // the highest head within so many metres of a spot, or -1e9
bool HeadIn(double& x,double& y,double half);                   // the greatest head that stands in this square of twice so many metres: x and y become its middle
// What floats on the still pools. kind 0: a tray of the giant water lily: it carries him, so that he hops across from one to the next (RockWalls gives them a floor).
struct Lily { double x,y,z,yaw,size; int kind; };
const std::vector<Lily>& Lilies();
constexpr double Tray=1.32;                                     // how far one can stand from the middle of a tray, at size 1
// Cracks in the young lava with the fire in them: lines over the ground, the same every time.
// Green on the ledges and the crowns of the limestone: where a box of the rock lies open to the sky, something holds on. row: see LedgeModels.
inline constexpr const char* LedgeModels[]={"bush_woud_a","bush_woud_b","fern_reus_a","tree_woud_c","tree_waaier_a","bush_paraplu_b", "tree_grens_a","bush_jenever_a","bush_dwerg_a","tree_spruce_e"};      // the last four are the north's: for cliffs in the cold
const std::vector<Sprout>& Ledges();
// The wet road that is not there: over a warm road in the dry lands the air mirrors the sky, always a hundred metres ahead of him, gone when he gets there. z: just above the asphalt.
struct Sheen { struct Dot { float x,y,z,wide,much; }; std::vector<Dot> line; };
std::vector<Sheen> Sheens();
// After a good shower the desert blooms: what comes up in one square of BloomCell metres. row 0 gold, 1 purple, 2 pink.
constexpr double BloomCell=8.; constexpr int BloomRows=3;
void Bloom(int cx,int cy,std::vector<Sprout>& out);
// Where the sun finds a hole in the roof of the jungle: at most one beam in a square of ShaftCell metres. They stand in companies, with dusk between them. r: half as wide as the beam.
struct Shaft { double x=0.,y=0.,z=0.,r=1.; };
constexpr double ShaftCell=7.; bool Shafted(int cx,int cy,Shaft& out);
struct Crack { struct Dot { float x,y,wide,hot; }; std::vector<Dot> line; };
std::vector<Crack> Cracks();
bool Reaches(double x,double y,double within);                 // does anything of Relief come within so many metres of here?
double Basins(double x,double y,double h);                      // of these only the pools
double Margin(double x,double y,double h,double kept);          // in the margin of an old place (0 < kept < 1): the pools, and the dunes run out to nothing
double Relief(double x,double y,double h);                      // what my pools, dunes and the blue hole do to the land: called once by shape::Hollows
bool Mine(double x,double y);                                   // is this pool one of mine? Then I draw it
double Dunes(double x,double y);                                // how much sand of a dune lies here, metres
// Down the steep side of the great dunes on a sled: two lanes side by side, for him and for his father. A lane runs straight in the plan, from the crest to where the sand lies flat.
struct SandLane { struct Dot { double x,y,z; }; std::vector<Dot> line; std::vector<double> far; double yaw; bool great; };
const std::vector<SandLane>& SandLanes();
constexpr double LaneApart=3.7;                                 // from the middle of one lane to that of the other

// ------------------------------------------------------------------ what moves by itself, and answers him
// Whoever can push something: he, his father, the dog, whatever they drive. half: half as wide as it is; tall: how high.
struct Hand { double x,y,z,vx,vy,vz,half,tall; bool wheels; };
struct Sky { double time=0.,hour=12.,night=0.,wet=0.,snow=0.,wind=.22,wx=.42,wy=.91; };      // wx, wy: which way the wind blows, length 1

// Round things that roll, bounce and float. One drawn row for each sort.
enum class Round : uint8_t { Tumble, Nut, Pumice, Snowball, Cone, Pebble, Sorts };
struct Roller
{
    Round sort=Round::Nut; bool on=false, sleeps=false; int8_t home=-1;
    double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,r=.15,age=0.,gone=0.;       // gone: it shrinks away, 0..1
    double q[4]={0.,0.,0.,1.};                                              // how it lies: x y z w
};
// Something that happened this tick, for the ears, the dust and the dog.
struct Sign { enum What : uint8_t { Bounce, Splash, Kick, Birds, Rumble, Blow, Bubble, Catch } what; double x,y,z,much; int sort; };
// A whirl of dust that wanders over warm dry land by day.
struct Whirl { bool on=false; double x=0.,y=0.,z=0.,way=0.,r=2.,high=30.,age=0.,life=60.,much=0.; };
// A spring that blows. It waits for him: when he comes near it wakes, bubbles, and only then goes up.
struct Geyser { double x,y,z,size; enum State : uint8_t { Sleeps, Stirs, Blows, Rests } state=Sleeps; double t=0.,high=0.,wait=60.; bool sea=false; };      // sea: a hole in the rocks that the swell blows through, again and again
// Birds out of a crown: up, once round, and away or back. Where each one is follows from the time alone.
struct Covey { double x,y,z,t=-1.,turn=0.; int sort=0,n=0; uint32_t dice=1; bool back=false; };
struct Bird { double x,y,z,yaw,bank,beat; };      // beat: where its wings are, radians

class Warm
{
public:
    static constexpr int Rollers=96,Whirls=3,Coveys=8;
    std::array<Roller,Rollers> balls;
    std::array<Whirl,Whirls> whirls;
    std::array<Covey,Coveys> coveys;
    std::vector<Geyser> geysers;
    std::vector<Sign> signs;                                          // of the last Step
    // solid(x,y,z,r,nx,ny): is there a wall within r of here, and which way is out of it
    using Solid=std::function<bool(double,double,double,double,double&,double&)>;
    void Step(double dt,const Sky& sky,std::span<const Hand> hands,const Solid& solid={});
    int Roll(Round sort,double x,double y,double z,double vx=0.,double vy=0.,double vz=0.,double r=0.);      // puts one down; -1 when all are in use
    void Flush(double x,double y,double z,int sort,int many,bool back=false);
    // How hard the ground pushes him up on a geyser that blows, metres a second (0: nothing)
    double Lift(double x,double y,double z) const;
    static Bird At(const Covey& c,int i);
    void Reset() { *this=Warm{}; }
private:
    uint32_t seed=0x5eed1234u; double nextTumble=0.,nextWhirl=2.;
    double Luck();
    void Balls(double dt,const Sky& sky,std::span<const Hand> hands,const Solid& solid);
    void Dust(double dt,const Sky& sky,std::span<const Hand> hands);
    void Springs(double dt,std::span<const Hand> hands);
};
// Who lives on the warm beach. Crabs: each has a hole, dives into it when he comes too fast, and looks out again when all is quiet. At night a turtle climbs up from the sea, digs
// in the dry sand and goes back; in the morning her young walk to the water, and he may walk along.
struct Crab { bool on=false; int cx=0,cy=0; double hx=0.,hy=0.,x=0.,y=0.,z=0.,yaw=0.,up=0.,calm=0.,goX=0.,goY=0.,wait=0.,wave=0.; bool flees=false; uint32_t dice=1; };      // up: 0 in its hole, 1 out of it
struct Turtle { bool on=false; double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,size=1.,beat=0.,digs=0.,s=0.,side=0.,late=0.; int way=1; };      // s: metres along her path from the sea
// A small fish in a pool of the rock shelves: it hangs over the bottom, and shoots away to the other side when a foot comes in.
struct Goby { bool on=false; int cx=0,cy=0; double x=0.,y=0.,z=0.,yaw=0.,goX=0.,goY=0.,fast=0.,wait=0.,beat=0.; uint32_t dice=1; };
class Beach
{
public:
    static constexpr int Crabs=26,Young=14,Gobies=30; std::array<Goby,Gobies> gobies; int darted=0;
    std::array<Crab,Crabs> crabs; std::array<Turtle,Young+1> turtles;      // the last one is the mother
    struct Dot { double x,y,z; }; std::vector<Dot> path;                   // from the water up to the nest
    enum Tale : uint8_t { None, Up, Digs, Down, Hatch } tale=None; double t=0.,rest=8.;
    int popped=0, dug=0;                                                   // counters for the ears: a crab that shot into its hole, sand that flew
    void Step(double dt,const Sky& sky,const Hand& him,double lookX,double lookY);
    void Reset() { *this=Beach{}; }
private:
    double next=0.,after=.1; void Small(double dt,const Hand& him); bool Path(double x,double y); void Along(Turtle& t,double dt,bool swims);
    void Few(double dt,const Hand& him,const Sky& sky); void Slow(double dt,const Sky& sky,const Hand& him,double lookX,double lookY);
};
// How much the air trembles over the ground where he stands, 0 to 1: red desert, savanna and lava, a high sun, dry, no snow, and he near the ground. For the picture.
double Heat(double x,double y,double z,const Sky& sky);
// A cloud of butterflies that drifts past on the wind, now and then, on a warm dry day. Some turn a round about him; when he stands still one sits down on his head.
class Swarm
{
public:
    static constexpr int Many=44; struct Wing { double x=0.,y=0.,z=0.,yaw=0.,beat=0.; bool sits=false; };
    std::array<Wing,Many> all; double t=-1.,wait=40.; bool on=false;
    void Step(double dt,const Sky& sky,const Hand& him,bool land);           // land: is this a country where they live
private:
    double mx=0.,my=0.,wx=1.,wy=0.,still=0.,sat=0.; uint32_t dice=9u;
};
double Size(Round sort);                                               // its radius when nothing is said
}
}
