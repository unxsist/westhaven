#pragma once
// What looks solid is solid. The builder puts down thousands of rails, posts, tables, crates and statues, and for a good part of them
// nobody thought of a wall. When everything stands, each of them comes past here with its place, and whatever he could walk or drive
// into and is not solid yet gets a Block of its own, as large as it is drawn (IslandSolid.cpp).
#include "IslandSim.h"
#include "IslandAtlas.h"
#include "IslandOpen.h"
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace island
{
// A model as he meets it between his knees and the top of his head: upright boxes in its own metres and directions.
// IslandCuts.inl has them for every model; Tools/Cuts.cpp makes that out of the meshes themselves.
struct Cut { float x,y,halfX,halfY,low,high,turn; };
enum class Round : uint8_t { Box, Cylinder, Cone, Ball };
const std::vector<Cut>& CutsOf(Round shape);                          // a cube, cylinder, cone or ball of one metre
const std::vector<Cut>* CutsOf(const std::string& mesh);              // by the last part of its name; null: nothing to bump into, or not known
void OwnPlan(const std::string& mesh,std::vector<Cut>& cuts);         // of a building with a plan of its own (IslandGevelVrij.cpp): takes out what would close its doors, halls, stairs, lifts
void OwnTown(const std::string& mesh,std::vector<Cut>& cuts);         // the same for what I built in the towns and by the water (IslandKoepel.cpp): terraces, stairs, slides, dens
void OwnRails(const std::string& mesh,std::vector<Cut>& cuts);        // the rope along the landing stage of a station (IslandRailLucht.cpp)
void OwnBridge(const std::string& mesh,std::vector<Cut>& cuts);       // the same for the crossings (IslandBruggen.cpp): baskets, huts, stairs in the great arch, animals he floats through
void OwnHome(const std::string& mesh,std::vector<Cut>& cuts);         // the same for the rooms of his house (IslandThuisRules.cpp): the aisles of his cinema
double TrunkOf(const std::string& mesh,double& x,double& y);          // how thick the trunk of a tree is, and where it stands; 0 when it is not known
bool GiantTree(const std::string& mesh);                                  // a tree nothing brings down: a wall as it is drawn
// Is it so large that it is always drawn, also between him and the lens? Half sizes in metres. Whatever is smaller goes out of the picture as a
// whole there (IslandVeil.cpp, by this same rule). Then the lens has to stay in front of it, as in front of a wall.
bool Stays(const std::string& mesh,double halfX,double halfY,double halfZ);
inline bool Goes(double halfX,double halfY) { return (halfX<halfY?halfX:halfY)>.25; }          // of those: also when it only stands in between. A sign or a pole stays
bool Yields(const std::string& path,const std::string& skin);         // leaves, water, ropes, flags, people: he goes through those

struct Firm
{
    enum Why : uint8_t { Added, Flat, Known, Reachless, Tread, Road, Rails, Taken, Hall, Whys, Second };   // Hall: its owner has a room there; Second: to be put down in the second round
    struct Drawn { const std::vector<Cut>* cuts=nullptr; double x=0.,y=0.,z=0.; double ax[3][3]={{1,0,0},{0,1,0},{0,0,1}}; double size[3]={1,1,1}; bool wild=false; bool stays=false,goes=false; };      // stays, goes: see Stays; wild: a rock in the land, there are twenty thousand of them; only the land itself is asked
    using Many=std::function<void(int,const std::function<void(int)>&)>;    // does something so many times, in any order: over all cores
    explicit Firm(Game& game);
    void Add(const Drawn& thing,int tag=0);                            // everything that is drawn, one after the other
    // What he can knock over and has a wall of its own: that becomes as large as it is drawn. The parts of one thing one after the other.
    void Weak(int wall,const Drawn& part);
    int Settle(const Many& many={});                                   // and then once: gives the walls. How many
    // The same world gives the same walls: what Settle found, for the next start (IslandSolidKeep.cpp). Print before Settle, Remember after it, or Recall instead of it.
    struct Key { std::uint64_t a=0,b=0; };
    Key Print(std::uint64_t game,const Many& many={}) const;           // of everything Settle goes by. `game`: which build this is, for the rules themselves are in it
    void Remember(const Key& key,std::vector<unsigned char>& out) const;
    bool Recall(const Key& key,const unsigned char* data,size_t size);  // false: that was another world, or it is damaged, and nothing has changed
    double took[7]={};                                                 // seconds: larger stalls, judging, laying, once more, laying those, filled floors and stairs, rails
    std::function<bool(const Block&)> keep;                            // must stay free: a road, a landing strip, a race line
    struct Piece { Block b; int tag; Why why=Flat; float rise=0.f; bool wild=false; int wall=-1,walls=0; std::vector<Block> rest{}; };     // rise: how much a slanting one climbs from its one end to the other; wall: the first one it got in Game::walls, and how many; rest: what is left of one that shut something
    std::vector<Piece> pieces;                                         // what was asked, and why it got a wall or not
    int count[Whys]={}, things=0, grown=0, halves=0, flush=0, second=0, unbarred=0;
private:
    Why Judge(Block& b,double land,double rise) const;          // may make it lower: a pier up to the road it carries
    Why Wild(Block& b) const;
    Why End(Block& b,bool wild) const;                          // it is solid to the eye and to nobody else. Does it shut something that has to stay open?
    enum Fill : uint8_t { None, Under, Over, Hollow };
    Fill Room(Block& b,bool wild,bool part=false,double* share=nullptr) const;        // would it bury a floor of the owner (Under: lowered to below that floor; Over: nothing is left of it) or fill a room he left open (Hollow)?
    void Rest(const Block& b,bool wild,std::vector<Block>& out) const;     // of one that shuts something: the parts that do not
    bool Kept(const Block& b) const;                            // does anything have to stay free there: a road, a stair, the rails, somebody's place?
    bool Bars(const Block& b) const;                            // does it close a stair?
    bool OnRails(const Block& b) const;
    bool Parked(const Block& b) const;                          // a ride, or right in front of one?
    bool Already(const Block& b,double ribs,bool wild=false) const;
    bool Open(const Block& b) const;
    struct Whole { int first,count; double x,y; bool small; };
    std::vector<Whole> wholes;
    struct Large { int wall; Block b; };
    std::vector<Large> larges;
    bool Stands(const Block& b) const;                                 // does somebody have to be able to stand there?
    void Flush(size_t first);
    void Unbar(size_t first);
    void Unfill(size_t first);
    void Carve(int wall,double floor);
    bool Backed(const Block& b) const;                                 // a thin panel against the wall of a building?
    Game& g;
    size_t before=0;                                                   // how many walls there were
    std::vector<open::Place> free;                                     // places where somebody has to be able to stand or go by (IslandOpen.h)
    std::unordered_map<int,std::vector<int>> plots;                    // and which of them are in a square of 16 m
};

const std::vector<Cut>* PlugsOf(const std::string& mesh,Firm::Drawn& at);    // of the ship, his house and other models that stand there once: what their plan left open

// Where nothing may be put in his way or in anybody else's: the roads of the map, the lanes of the traffic, the race lines and the
// landing strips.
class Lanes
{
public:
    Lanes(const Atlas& atlas,const RoadNetwork& traffic);
    bool Touches(const Block& b) const;
private:
    struct Leg { double x0,y0,z0,x1,y1,z1,half; };
    void Add(const Leg& leg);
    static constexpr double Cell=40.,Edge=7000.; static constexpr int Side=350;
    const RoadNetwork& traffic;
    std::vector<Leg> legs; std::vector<std::vector<int>> cells;
};
}
