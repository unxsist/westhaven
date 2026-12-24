#pragma once
// The inside of the magic pencil: how a scribble becomes a line. Only the pencil's own files and its test need this, so that a
// change here does not build the whole game again. See IslandPotlood.h.
#include "IslandPotlood.h"
#include "IslandSites.h"
#include <cmath>
#include <unordered_map>

namespace island
{
namespace pen
{
// ---- Ironing (IslandPotloodLijn.cpp).
// Where the line may go. It looks at the land, the roofs, the roads, the railway and the other lines.
class World
{
public:
    void Roads(const std::vector<Strip>& strips);
    bool Road(double x,double y,double within,double& z) const;            // is there asphalt with cars this near, and how high it lies
    double Off(double x,double y) const;                                   // how far its edge is; 18 metres or more: far
    // Of the place under a line of this sort that wants to be at height z: the lowest heart it may have, and the highest.
    struct Room { double low=-1.e9,high=1.e9,ground=0.,built=-1.e9; bool under=false,through=false; };
    Room Ask(const Game& g,const Spec& s,double x,double y,double z,bool grade,int side=0,int slab=0) const;       // grade: here it may lie on the road itself. side: over the road (1), under it (-1), or as z says; slab: the same for what hangs in the air
private:
    struct Leg { double ax,ay,az,bx,by,bz,half; };
    std::vector<Leg> legs;
    std::vector<std::vector<int>> cells;
};

// Turns what his hand drew into metres of line. It works in stretches: what lies far enough behind the point does not change
// any more, so a line of two kilometres costs no more at its end than at its beginning. The live drawing and the saved line go
// through the same stretches, whole at once or a few for each picture.
class Weaver
{
public:
    // Where the firm part ends, and how it goes on from there.
    struct State {
        double x=0.,y=0.,z=0.,yaw=0.,bend=0.,pitch=0.,arch=0.;
        double hx=0.,hy=0.,hz=0.;    // the place in his drawing that belongs to it
        double sx=0.,sy=0.;          // how far the line is ahead of his drawing, for the loopings
        double lx=0.,ly=0.;          // and because he drew steeper than a line can go
        bool set=false;
    };
    void Begin(Sort sort,int self);
    // Weaves the hand from `State` on behind the firm nodes of l. tip: he is still drawing.
    void Weave(const Game& g,const Pencil& all,Line& l,bool tip);
    void Harden(Line& l,double keep,std::vector<Raw>* gone=nullptr);       // all but the last `keep` metres is firm now
    bool Work(const Game& g,const Pencil& all,Line& l,bool closed);        // the next stretch of a whole drawing: true when it is done
    std::vector<Raw> hand;           // from the state on
    std::vector<Raw> rest;           // what still has to come, last first
    State from;
private:
    struct Knot { State at; int raw=0; bool fixed=false; };
    std::vector<Knot> knots;         // beside the nodes behind the firm ones
    int own=-1;
    Sort kind=Sort::Coaster;
    friend bool Close(const Game&,const Pencil&,Line&,int);
};
bool Close(const Game& g,const Pencil& all,Line& l,int self);              // from its end to its beginning
void Run(Line& l);                                                         // how fast it goes everywhere, and how far it leans over
struct Prop { int id=0,at=0; double free=0.; bool begun=false; };
bool Hold(const Game& g,const Pencil& all,Line& l,Prop& p,int most);       // what holds it up, so many metres at a time: true when it is done
// Where he gets in: planks beside the train, left and right each if there is room, and a ramp before them. Bits of a node, behind those of Tag.
enum Berth : uint16_t { PlanksLeft=1024, PlanksRight=2048, RampLeft=4096, RampRight=8192 };
constexpr double BerthIn=1.28,BerthOut=2.95,BerthSlope=.5;
inline bool Watery(Sort sort) { return sort==Sort::Slide || sort==Sort::River; }
inline bool Deck(Sort s) { return s==Sort::Road || s==Sort::Rainbow || s==Sort::River; }              // something to walk and drive on
inline double Bed(Sort s) { return s==Sort::River?Of(s).heart+.32:0.; }                                  // that lies so far under the line
constexpr double HillTop=26.; inline double HillWide(double high) { return 5.+2.6*high; }                 // how high at most, and how far it reaches to both sides
inline double BerthDown(Sort sort) { return Of(sort).heart+(sort==Sort::Slide?-.27:-.15); }       // its planks, so far under the hearts
void Moor(const Game& g,const Pencil& all,Line& l);
int Beside(const Line& l,int seat);                                         // the free place next to him, for his dog: -1 none
bool Covers(const Pencil& all,double x,double y);                          // something of his lies low over this spot: nothing grows there
int Rounds(std::vector<Raw>& hand,Sort sort,size_t since);                 // finds the round he just drew and makes a looping of it
void Thin(std::vector<Raw>& hand);                                         // only the points that matter, in whole decimetres
// Surprise me: he dreams up a handful of them, one for each picture, and lays the best.
struct Dream { int left=0,id=-1,again=0; uint32_t seed=0,k=0; Sort sort=Sort::Coaster; double x=0.,y=0.,yaw=0.,most=-1.e9; std::vector<Raw> best; };
void Wild(const Game& g,const Pencil& all,Dream& d);

// ---- Hills. The land he lifts up, in squares of 32 metres with a height every two (IslandPotloodLand.cpp).
constexpr double MoundWide=32.,MoundStep=2.; constexpr int MoundNet=17;
struct Mound {
    int i=0,j=0;                                             // which square
    std::vector<float> land,room;                            // the ground there, and how high it may be lifted at most: not on a road, beside a house or on a rail, and from there no steeper than one can drive
    std::vector<float> want,up;                              // how high it will be lifted, and how high it is by now
    int stamp=0;                                             // goes up when `up` changes, for whoever draws it
    bool moves=true,stale=true,fresh=true;                   // it is still rising or sinking; `want` has to be thought out again; and `room` too
};
inline int SquareOf(double v) { return int(std::floor(v/MoundWide)); }
inline int64_t MoundName(int i,int j) { return (int64_t(i)<<32)^int64_t(uint32_t(j)); }
struct Heaped { int id=0,stamp=0; size_t firm=0; std::vector<int64_t> at; };       // a hill that lies there, and in which squares
void Heap(Game& g,const Pencil& all,Desk& desk,double dt,int most);         // the hills, so many squares at a time
struct Job { int id=0; Line made; Weaver weaver; bool closed=false,quiet=false; };
// What a friend is drawing at this moment.
struct Draft { int who=0,id=0; uint32_t key=0; Weaver live; std::vector<Raw> laid; double x=0.,y=0.,z=0.; bool more=false; };       // more: it goes on where a finished one ended
std::string Written(const Line& l);                                        // one line as the save and the wire have it
bool Spelled(const std::string& text,int (&head)[3],std::vector<Raw>& hand);
struct Desk {
    std::vector<Draft> drafts;
    std::vector<std::pair<uint32_t,std::string>> halves;     // long lines come in pieces
    std::string dots;                                        // of his own hand, not told yet
    double quiet=0.,turn=0.; size_t next=0; uint32_t mark=0;
    World world;
    std::vector<Prop> props;                                 // lines that are getting their pillars
    Dream dream;
    std::vector<Job> jobs;                                   // lines being woven out of the whole drawing
    Weaver live;                                             // and the one under the pencil
    std::vector<Raw> laid;                                   // what of this drawing is firm already
    int mine=-1;                                             // its id
    int last=-1; double since=1.e9;                          // the line he finished last, and how long ago
    double depth=0.,drawn=0.,pausing=0.;
    bool cleared=false,hop=false,trailing=false,held=false;
    bool easy=false,ring=false;                              // one button (Hand::easy); and this stroke closes into a round
    int cut=0,sweep=0; double rubbing=0.;                    // so many points of his hand belong to it; and the number of this sweep of the gum
    bool caught=false;                                       // the point hangs on a loose end: let go here and they are one
    double lastX=0.,lastY=0.,lastZ=0.;
    int ids=0,looks=0;
    struct Rubbed { std::vector<Raw> hand; Sort sort=Sort::Coaster; uint8_t look=0; bool closed=false; int turn=0; bool both=false; int id=-1; double when=0.; };
    // One stroke of his hand that went on with something: what was there before it. The rubber takes back stroke by stroke.
    struct Stroke { int id; std::vector<Rubbed> were; }; std::vector<Stroke> strokes; std::vector<Rubbed> were;
    std::vector<Rubbed> rubbed; int rubs=0;                  // what was rubbed out, the last one behind; what went in one sweep has the same number and comes back together
    bool fresh=false;                                        // since the last time the rubber was used he made something new: that is what the rubber is for now
    std::vector<std::vector<uint32_t>> grid;                 // of nodes: line index and node
    std::vector<std::vector<uint32_t>> stakes;               // and of posts
    std::vector<int> filled;
    struct Duck { int line,wall; }; std::vector<Duck> ducks;    // trunks and posts that stand aside for a line: their walls are deep down for as long as it is there
    std::unordered_map<int64_t,Mound> mounds;                    // empty as long as he drew no hill
    struct Risen { int wall; double by,low; }; std::vector<Risen> risen;      // trunks and posts on a hill of his: their walls went up with the ground
    std::vector<Heaped> heaped; uint64_t laidOut=0;                // for which hills that was thought out, and beside which other lines
    std::vector<std::pair<int,int>> aside;                       // for which lines that was done (id and stamp)
    std::vector<int> carried; double count=0.;                   // the rides that stand on a line or a hill of his, and how long ago that was looked up
};
void Yield(Game& g,const std::vector<Line>& lines,Desk& desk);

// The picture while he rides: from just behind and above his head, along the line itself (IslandPotloodOog.cpp).
struct View {
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,fov=78.;
    double lookX=0.,lookY=0.,still=9.,zoom=1.;
    bool own=false;                                          // through his own eyes
    // dx, dy: what his hand did, in radians. fresh: the first picture on this ride.
    void Step(const Pencil& p,double dx,double dy,int wheel,double dt,bool fresh);
private:
    double calm=0.,side=1.,near=0.;
};

constexpr double Cell=16.,GridX=7168.,GridY=5632.;          // as far as he can fly (world::TurnX), and a little more
constexpr int CellsX=int(2.*GridX/Cell),CellsY=int(2.*GridY/Cell);
static_assert(GridX>world::TurnX && GridY>world::TurnY);
inline int CellOf(double x,double y) { const int i=int((x+GridX)/Cell),j=int((y+GridY)/Cell); return i<0 || j<0 || i>=CellsX || j>=CellsY?-1:j*CellsX+i; }
template<class See> void Pencil::Around(double x,double y,double far,See&& see) const
{
    const std::vector<std::vector<uint32_t>>& grid=Table().grid;
    if(grid.empty()) return;
    const int i0=int((x-far+GridX)/Cell),i1=int((x+far+GridX)/Cell),j0=int((y-far+GridY)/Cell),j1=int((y+far+GridY)/Cell);
    for(int j=j0<0?0:j0;j<=j1 && j<CellsY;j++) for(int i=i0<0?0:i0;i<=i1 && i<CellsX;i++)
        for(uint32_t k:grid[size_t(j*CellsX+i)]) {
            const Line& l=lines[k>>16]; const size_t n=k&0xffff;
            if(n<l.nodes.size()) see(l,n);
        }
}
}
}
