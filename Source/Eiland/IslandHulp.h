#pragma once
// From his fingers to the wheel, and the light hand beside them (round eight). Engine free; Tests/Hulp.cpp has the sums.
//
// A key says all or nothing. Here a tap is a small correction and holding it is a bend: what a key asks for is measured in how hard the ride
// is pushed aside (metres a second squared), so a tap does the same at fifty as at a hundred and fifty, in a kart and in a bus. At walking
// pace and in a slide everything is there at once. A thumb on a stick says how much by itself: that only gets the edge taken off a flick.
//
// The light hand (Game::wens.hulp) is for everybody the same. On a road, when he does not steer, it lays the ride along that road again and
// holds it at the edge; on the water it keeps his bow off a quay or a shallow that he only grazes. It lets go as soon as he steers, it never
// brakes, and off the road, in the air, on his way to a ramp, a star or a heap of crates it does nothing at all.
// With Game::wens.oud none of this happens: then a ride feels as it did in package 8, to the last bit.
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Rim;
struct Pose;
class Atlas;
namespace handje
{
struct Way3;
enum By : uint8_t { Number=0, Keys=1, Thumb=2 };      // what gave Control::steer: a robot, a test or the mouse (as it is), keys, a stick

// One pair of hands. `most`: how hard this ride is pushed aside with the wheel all the way over, now. Returned: that part of it he gets, -1 to 1.
struct Fingers
{
    double push=0.;                              // what he has built up, m/s2, with its sign
    double held=0.;                              // how long he holds it
    double keen=1.;                              // above eighty a tap is a little more: the faster he goes, the less the same push turns him
    double last=0.;                              // what he had a moment ago: who comes back from a bend gets at once what it takes to come back
    double Step(double asked,By by,double most,double first,double build,bool sharp,double dt);
};

// Every road as a row of points three metres apart, with a map to find them.
class Ways
{
public:
    explicit Ways(const Atlas& atlas);
    // Where he is on the road that he goes along: which way it runs (as he drives), how it bends, how far he is to the right of its middle.
    struct Spot { int at=-1; double yaw=0.,bend=0.,aside=0.,half=0.,off=0.; };       // off: the angle between his course and the road
    bool Find(double x,double y,double z,double course,double ahead,int road,Spot& out) const;
    int RoadOf(int at) const { return points[size_t(at)].road; }
    size_t Size() const { return points.size(); }
private:
    struct Point { float x,y,z,yaw,bend,half; int road,next,prev; };
    void Add(const std::vector<Way3>& line,double half,bool closed);
    std::vector<Point> points;
    std::vector<int> first,after;                // a chain for every square
    static constexpr double Cell=24.,Edge=7200.;
    static constexpr int Side=600;
    int roads=0;
    static int Square(double x,double y);
};

// Nobody stays stuck. Whoever gives gas (or backs up) and gets nowhere is helped on: after a third of a second he slides past what holds him
// (a kerb, a post, the end of a railing, a tree), or his nose comes round to the nearest way that is free; and if that does not go either he is
// lifted over it, half a metre high. Never when he moves, never when he lets go of the gas. IslandHulpVrij.cpp.
struct Vrij
{
    void Step(Game& g,const Control& c,double dt);       // before Crash::Contour, which keeps every corner out of the walls meanwhile
    void Rest() { stage=Free; held=total=stall=0.; }
    void Out() { Rest(); rider=-1; rocks=here=0.; shut=vain=0; }       // he stands somewhere else now
    enum Stage : uint8_t { Free=0, Looks=1, Comes=2 };
    Stage stage=Free;
    double held=0.,total=0.;                     // how long he gets nowhere this way, and all together on this spot
    int shut=0;                                  // for Game::Net: 1 no way out from here was found, not over anything either; 2 he has pushed long enough
    int came=0,lifted=0;                         // how often it helped him round, and up: for the tests
private:
    struct Want { double back,side,turn,cost; };
    struct Place { double x=0.,y=0.,z=0.,yaw=0.; };
    void Ask(const Game& g,double steer,bool high);
    bool Fits(const Game& g,double x,double y,double yaw,double& z) const;
    bool Bumps(const Game& g,double x,double y,double z,double nx,double ny) const;
    bool Rolls(const Game& g,double x0,double y0,double z,double x1,double y1) const;
    bool Search(const Game& g,int most);         // looks at that many places; true when it is done
    void Lift(Game& g);
    std::vector<Want> wants; size_t next=0; bool found=false,over=false,second=false; double asked=0.,above=0.;      // which way he steered then; how high it is what he goes over
    struct Thing { std::vector<double> x,y; double low=0.,high=0.; };
    std::vector<Thing> things;                   // what is parked or stands in the street beside him
    Place at,goal;                               // where he stood when he looked, and where he goes
    double firstX=0.,firstY=0.,lastX=0.,lastY=0.,lastZ=0.,lastYaw=0.,paceX=0.,paceY=0.,pace=0.,touch=0.,stall=0.,idle=0.,rest=0.,nosed=0.,exitSide=0.,cost=0.,least=0.,veers=0.,still=0.,rocks=0.,run=0.,here=0.,hereX=0.,hereY=0.;
    int way=1,rider=-1,vain=0;                   // how often it helped him on this spot, while he is there still
};

// Setting a helicopter down (IslandHulpHeli.cpp). Whoever holds "down" without the gas comes to hang still above a flat free spot right by, and
// goes down on it, slower the lower he is. Gas, back or up, and he flies himself.
struct Daal
{
    bool Step(const Game& g,const Control& c,double dt,bool bumped);       // bumped: it has just touched something. True: it is being set down. Then these three are what it does
    double vx=0.,vy=0.,climb=0.;                                // over the ground and up, m/s
    double x=0.,y=0.,z=0.; bool on=false,spot=false;            // where it comes down, and whether there is such a place here
    static bool Taken(const Game& g,double x0,double y0,double z0);          // another ride stands there, under any part of this one
private:
    bool Free(const Game& g,double x0,double y0,double from,double& z0) const;
    double wait=0.,since=0.,hangs=0.,lowest=0.;              // hangs: how long something under it holds it up
    std::array<std::array<double,2>,6> bad{}; int vain=0;                        // there, so not again
};

// On foot (IslandHulpVoet.cpp). Whoever keeps the stick against something and gets nowhere for half a second is led round it, when there is a free way
// within a few steps: out of the notch between two rocks, past a planter, through the door beside him. And onto a step that is just too high to walk up
// he hops. Not through anything, not off an edge, not onto a table or a fence, and not up a rock. Another way with the stick, and he goes there.
struct Voet
{
    void Step(Game& g,Control& c,double dt);                              // c: where his feet go
    bool Hop(Game& g,const Pose& from,double dx,double dy);               // true: up he goes
    bool Leads() const { return leg>0; }
private:
    static constexpr int Half=13,Side=2*Half+1; static constexpr double Cell=.25;
    struct Node { float x,y,z,cost; short up; signed char a,b; };
    void Look(Game& g);
    double ax=0.,ay=0.,held=0.;                                          // where he last got on, and how long ago
    double sx=0.,sy=0.,wish=0.;                                          // the stick when it began, and the way he meant
    std::vector<Node> found; std::array<bool,Side*Side> seen{}; size_t next=0; int state=0;      // 0 nothing, 1 it is looking, 2 looked in vain here
    std::vector<std::array<double,2>> way; size_t leg=0; double walks=0.,near_=0.,since=0.;
    double rest=-9.,hx=0.,hy=0.,hz=0.; int tries=0;
};

// In the air (IslandHulpVlucht.cpp). A plane stays at the height where he let go of up and down, also a hand's breadth over the sea; the sea never
// gets it, and hills and houses lift it over in time and calmly. And whoever comes low towards a strip with the gas let go is brought down onto it:
// lined up, slower and lower, and the wheels touch by themselves. Gas or up, and he simply flies on; and while he steers, he steers.
struct Vlucht
{
    double Lift(const Game& g,const Control& c,double auto_,double dt);       // how fast it goes up, m/s, while nobody lands it. auto_: where it goes by itself as long as he chose no height, 0 to stay
    bool Land(const Game& g,const Control& c,double dt);                       // true: it is being brought down. Then these three are what it does
    double steer=0.,lift=0.,speed=0.;
    double Sea(const Game& g) const;                                           // how fast it has to go up at least, so close above the sea
    void Stays(const Game& g,double high);                                      // out of a looping: on at the height where he began it
    void Rest() { strip=-1; chose=false; rest=0.; look=0; need=0.; crest=-1.e9; rider=-1; held=0.; must=climbs=false; }
    double hold=0.; bool chose=false;            // the height he chose, and whether he did
    double margin=38.;                           // how far it keeps above land and houses
    double held=0.; bool looped=false,wants=false;  // how long he pulls it up at full speed, and that he has had his looping for that
    int strip=-1; bool back=false;               // the strip it comes down on (strook::Strips), and from which end
    double left=0.;                              // metres until the wheels touch
    double need=0.,crest=-1.e9;                  // how fast it has to go up to clear what lies ahead, and how high that is
    bool must=false,climbs=false;                // and that it is time to begin; and that it is at it
private:
    void Scan(const Game& g,double level,double over,double house,double reach=1.e9);
    bool Fits(const Game& g,int which,bool turned,bool on,double& cost);
    int look=0,scan=0,rider=-1; bool over=false; double rest=0.,wasZ=0.,out=0.;         // out: metres until the strip begins; over: right above it, nothing in the way
};

struct Hand
{
    std::shared_ptr<const Ways> ways;            // the roads: whoever has an Atlas gives them (Learn). Without them no road holds him
    void Learn(const Atlas& atlas) { ways=std::make_shared<Ways>(atlas); }
    void Ride(Game& g,Control& c,double dt);     // between his hands and what he drives or sails
    void Beast(const Game& g,Control& c,double dt);      // or the animal under him
    void Rest() { fingers={}; pull=trust=leaves=quiet=0.; along=false; road=-1; aims=false; }

    Fingers fingers;
    Vrij vrij;
    Vlucht vlucht;
    Daal daal;
    Voet voet;
    double pull=0.;                              // what the light hand does at this moment, m/s2 to the right
    double trust=0.;                             // 0 he steers, 1 his hands are off the wheel
    double quiet=0.;                             // and for how long already
    double leaves=0.;                            // how much he means to leave the road
    bool along=false;                            // he goes along a road
    bool aims=false;                             // something to jump from, to pick up or to crash into lies right ahead
    int road=-1;
private:
    double Road(Game& g,double v,double dt);
    double Water(Game& g,double v,double dt);
    int look=0; double veer=0.,need=0.;
};
}
}
