#pragma once

// The toy box: he builds things himself. Loose things (dominoes, crates, balls, whole towers) become ordinary toys
// with a weight, so that everything in IslandBody works on them. What stands fast (ramps, track, the loop) is a small
// height field of its own that can lie in any direction: the wheels and his feet find it through Game::Floor, loose
// things through fixed bodies, and its sides push a ride or him out of the way, never into something else.
// Metres and seconds, no engine types. Included by IslandSim.h.
#include <cstdint>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
namespace build
{
// Saved by number: add at the end, never in between. `Row` gives the order of the pictures.
enum class Part : uint8_t { Domino, Ramp, High, Crate, Barrel, Tyre, Bale, Beach, Giant, Pins, Track, Bend, Loop, Boost,
                            Jump, Seesaw, Tower, Wall, Arch, Rockets, Count };
constexpr int Parts=int(Part::Count);
constexpr int Offered=16;                         // the pictures he can choose from; the others only exist in examples and old saves
extern const Part Row[Offered];
const char* Name(Part p);                          // for the mesh and the picture
bool Loose(Part p);

constexpr int Most=240;                            // pieces
constexpr int MostLoose=420;                       // and the loose things they are made of

// Sizes that the models are made to. The loop: he comes in on his right-hand lane and leaves on the same side.
constexpr double TrackLong=8.,TrackHalf=2.4,Edge=.25,EdgeHigh=.5,Deck=.1;
constexpr double BendR=12.,BendTurn=.78539816339744831;
constexpr double LoopR=8.,LoopLane=2.5,LoopLong=13.,LoopHalf=2.1;
constexpr double RampRun=6.,RampRise=1.6,RampHalf=1.75;
constexpr double HighRun=15.,HighRise=5.,HighHalf=3.2;
constexpr double JumpHalf=1.6,JumpHigh=.45;
constexpr double BoostHalfU=1.6,BoostHalfV=1.25;
constexpr double ArchHalf=3.5,ArchPost=.3;

struct Spot { double x=0.,y=0.,z=0.; };
// Where a big open toy box stands with something beside it, to show what he can do: at his front door, and behind the stands.
struct Stand { double x,y,z,yaw; };
extern const Stand Stands[2];
struct Piece {
    Part part=Part::Domino;
    uint8_t look=0;                                // its colour
    double x=0.,y=0.,z=0.,yaw=0.,rise=0.;          // rise: how much higher track ends than it starts
    std::vector<int> toys;                         // what it is made of, in Game::props
    std::vector<int> fixed;                        // and in Game::bodies
    std::vector<int> cells;
    double out=0.;                                 // 1: stepped aside for a race, a goal or an aeroplane
    bool aside=false;
    double lit=0.,ready=0.;                        // fireworks, a trampoline or an arch that was just used
    int8_t street=-1;                              // does it stand on a road? -1: nobody has looked yet
    double out1=0.;                                // how often in a row he bounced
    bool side=false;                               // of the arch he is on
    bool given=false;                              // an example that was always there: not saved, and not his to take away
    double born=0.;                                // seconds since it was put down
    int8_t from=-1;                                // a friend built this (playing together): then it is `given` here, and gone when he goes
    uint32_t tag=0;                                // its number, for telling them about it
    bool down=false;                               // it fell, and everybody knows
};
struct Ghost {
    Part part=Part::Domino;
    uint8_t look=0;
    double x=0.,y=0.,z=0.,yaw=0.,rise=0.;
    bool shown=false,fits=false,snapped=false;
};
// What happened in this step, for the sounds and the dust.
enum class Did : uint8_t { Open, Shut, Pick, Turn, Put, Click, Refused, Undo, Upright, Clear, Bounce, Boost, Rocket, Finish, Loop };
struct Event { Did what; double x,y,z; int piece; };

// In the loop he rides on rails. s: how far round, 0 to 1 in the direction he came from.
struct Round { int piece=-1; double way=1.,angle=0.,speed=0.,top=0.; bool helped=false,turned=false; double time=0.; };

// The buttons of the box. Filled by the renderer, once for each picture.
struct Making {
    bool place=false,hold=false;                   // put one down; and go on with that
    bool turn=false,undo=false,upright=false;
    double clear=0.;                               // seconds that he holds the button that clears all
    int next=0,pick=-1;                            // one picture on or back, or this one
    bool aimed=false;                              // he points with the mouse: from the eye along a line
    double eye[3]={0.,0.,0.},line[3]={0.,0.,0.};
};

// What the kick of a built ramp does with a ride: how steep it is there in the way it goes, and whether this is its end.
struct Kick { bool on=false,lip=false; double slope=0.; int piece=-1; };

class Builder
{
public:
    std::vector<Piece> pieces;
    std::vector<Event> events;
    Ghost ghost;
    Round round;
    bool open=false;
    int choice=0;                                  // in Row
    int changed=0;                                 // goes up whenever something solid comes, goes or steps aside
    int edits=0;                                   // goes up when the save has to be written again
    int loose=0;
    double clearing=0.;                            // 0 to 1: how far the hold-to-clear is
    bool aimed=false;
    int loops=0;                                   // how often he went round
    // Places that have to stay free while something is going on: a race line, a goal, a door.
    struct Need { double x,y,z,r; };
    std::vector<Need> needs;

    void Open(Game& g);
    void Shut(Game& g);
    Part Chosen() const { return Row[choice]; }
    void Step(Game& g,const Control& c,double dt);                        // once for each picture
    void Beat(Game& g,const Control& c,double dt);                        // and 120 times a second
    bool Put(Game& g);                                                    // where the example stands
    int Add(Game& g,Part part,double x,double y,double z,double yaw,double rise=0.,int look=0);
    void Undo(Game& g);
    void Upright(Game& g);
    void Clear(Game& g);
    void Aim(Game& g,const Making& m);                                    // finds the place of the example
    void Examples(Game& g);                                               // what stands beside the two boxes
    // ---- What friends built, on their own places in his world. False: not now, somebody stands there or something of his own does.
    bool Share(Game& g,int from,uint32_t tag,const Ghost& what);
    bool Unshare(Game& g,int from,uint32_t tag=0);                        // one of them, or all he built; the loop that he is just in stays until he is out of it, and is Nobody's
    void Topple(Game& g,int from,uint32_t tag,double yaw,bool down);      // it fell in the world of a friend, or was set up again: here as well
    static constexpr int MostShared=480, MostSharedLoose=420, Nobody=99;
    int shared=0;                                                         // how many of theirs stand here
    // ---- The world asks.
    bool Solids() const { return solid>0; }
    double Floor(double x,double y,double z,double under) const;          // the highest deck he can step onto, or `under`
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;
    bool Covers(double x,double y) const;                                 // no grass grows there
    std::vector<Spot> stirred;                                            // where that changed (x, y and how far), until somebody has seen it
    bool Within(double x,double y,double z,double& outX,double& outY) const; // somebody walks into it: and the shortest way out of it
    bool On(double x,double y) const;                                     // a deck or a ramp, at any height
    Kick Under(const Pose& prev,const Pose& p,double dx,double dy) const;
    bool Ride(Game& g,const Control& c,double dt);                        // round the loop: true while it has him
    void Show(Game& g);                                                   // and the picture stands still beside it meanwhile
    void Fend(Game& g,const Pose& prev,const Control& c,double dt);       // sides and edges
    // For the traffic: what stands on a road near him. `on` tells whether a place is on one, and is asked once for a piece.
    template<class On1,class Use> void Block(double x,double y,double far,On1&& on,Use&& use);
    // ---- The save, and a new session.
    std::string Text() const;
    void Read(Game& g,const std::string& text,bool former=false);         // former: from before 23 December 2026, when the land lay differently
    void Moved(Game& g);                                                  // after Restart: everything gets its weight again
    // For the renderer.
    static void LoopAt(double angle,double& u,double& v,double& z);       // the middle of its deck
    static double Reach(Part p);                                          // half its length
    // The loose things that one piece is made of, beside its middle. The same for the real thing and the see-through one.
    struct Bit { int kind; double u,v,h,turn,size; };
    static constexpr int MostBits=18;
    static int Bits(Part p,int look,Bit* out);
    static double Hinge() { return .62; }                                 // how high the plank of the seesaw turns
    void Stock(Game& g,int kind,int count);                               // spare toys, made before he needs them
    static void Boxes1(const Piece& q,double out[2][5],int& n);           // x, y, yaw and half sizes
private:
    struct Bar { double u,v,hu,hv,low,high,yaw; };
    std::vector<std::vector<int>> grid;
    std::vector<int> spare;                        // toys that were taken away
    int solid=0,sharedLoose=0;
    uint32_t tags=0;
    int Own() const { return int(pieces.size())-shared; }
    const Piece* Last() const { for(size_t i=pieces.size();i-->0;) if(pieces[i].from<0) return &pieces[i]; return nullptr; }      // the last one that is not of a friend
    bool off=false;                                // looking at the world without what he built
    double turned=0.;                              // the way he turned it
    Spot point,clicked,stood;                      // where he points, and where he did at the last click; and where he stood then
    bool pointed=false;
    bool still=false,laid=false;
    double refusedAt=-9.,now=0.,view=0.,held=0.,lean=0.,letgo=0.,rowing=0.;
    int shown=-1; double beside=1.,shownAt=-9.,rode=-9.,rodeWay=1.;      // the loop that is in the picture, and the side that it is seen from
    bool lone=false,bend=false,cleared=false;      // the first stone of a row; a bend to the other side
    int looks=0;
    void Arm(Game& g,Piece& p,int me);             // gives it its toys and bodies
    void Disarm(Game& g,Piece& p);
    void Enter(Piece& p,int me);
    void Leave(Piece& p,int me);
    void Remove(Game& g,int i);
    int Toy1(Game& g,int kind,double x,double y,double z,double yaw,double size,int group);
    template<class See> void Around(double x,double y,double far,See&& see) const;
    static bool Height(const Piece& p,double x,double y,double& z);
    static int Bars(const Piece& p,double z,Bar* out);
    double Ground(const Game& g,double x,double y,double z) const;
    void Bed(const Game& g,Ghost& a) const;        // how high it stands, and how it follows the land
    bool Snap(const Game& g,Ghost& a) const;
    bool Fits(const Game& g,const Ghost& a) const;
    bool Free(const Game& g,const Ghost& a) const; // not where he or a ride stands
    void Tell(Did what,double x,double y,double z,int piece=-1) { events.push_back({what,x,y,z,piece}); }
    void Aside(Game& g,double dt);
    void Work(Game& g,double dt);                  // boost, trampoline, arch, fireworks
    Spot From(const Game& g,const Making& m) const;
};

template<class On1,class Use> void Builder::Block(double x,double y,double far,On1&& on,Use&& use)
{
    int asked=0;
    for(Piece& q:pieces) {
        if(q.aside || q.part==Part::Boost || q.street==0 || std::abs(q.x-x)>far || std::abs(q.y-y)>far) continue;
        double box[2][5]; int n=0;
        Boxes1(q,box,n);
        if(q.street<0) {
            if(++asked>3) continue;
            bool any=false;
            for(int k=0;k<n;k++) any|=on(q,box[k]);
            q.street=any;
            if(!any) continue;
        }
        for(int k=0;k<n;k++) use(q,box[k]);
    }
}
}
}
