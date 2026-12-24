#pragma once
// The magic pencil: he draws a line in the air and it is there. A coaster, a road, a water slide, a mine cart, a rainbow, a
// zip line or a row of lamps. The hand gives raw points; IslandPotloodLijn.cpp irons them into something that can be ridden
// (first the plan, with bends that are never too sharp, then the height, never too steep and never in the ground), and works
// out how fast everything goes there. That speed is known for every metre beforehand: so nothing ever stops half way, and two
// computers that have the same line see the same ride. IslandPotlood.cpp holds the pencil and drives the trains.
// Metres and seconds, no engine types. Included by IslandSim.h.
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Perched;
namespace pen
{
// Saved by number: add at the end.
enum class Sort : uint8_t { Coaster, Road, Slide, Mine, Rainbow, Zip, Lamps, River, Hill, Count };
constexpr int Sorts=int(Sort::Count);

// What a sort of line can take, and what rides on it.
struct Spec {
    const char* id;
    double heart;                     // the line goes through the hearts of the riders, this far above rails, deck or water
    double half,above,below;          // the room it needs: to both sides, above the heart, and what it is built of below the rails
    double radius,hill,dale;          // the smallest bend, crest and valley
    double up,down;                   // how steep at most (rise over run)
    double bank;                      // how far it leans over in a bend, radians
    double least,most,start;          // metres a second: never slower, never faster, and as it leaves the station
    double grip;                      // sideways, m/s2: it brakes before a bend that asks for more
    double clear;                     // rails above the ground
    int cars; double gap;             // the train
    int seats;                        // in a car
    bool loops;
};
const Spec& Of(Sort sort);

// What a metre of line is. Bits.
enum Tag : uint16_t { Looping=1, Air=2, Tunnel=4, Wet=8, Skim=16, Lift=32, Stop=64, Bend=128, Over=256, Boosted=512 };
// Every metre of the finished line: the heart, the way ahead, what is up there, how fast, when, and what it is.
struct Node {
    double x=0.,y=0.,z=0.,fx=1.,fy=0.,fz=0.,ux=0.,uy=0.,uz=1.;
    double nx=0.,ny=0.,nz=1.;        // up without the leaning over in bends
    double bend=0.,arch=0.;          // how sharp, to the right and upwards, one over metres
    double v=0.,t=0.,lean=0.;
    uint16_t tag=0;
};
struct Post { double ax,ay,az,bx,by,bz,r; uint8_t kind; };       // from its foot to the line. kind: 0 a pillar, 1 balloons that hold it up (ax.. is where they hang)
struct Raw { double x=0.,y=0.,z=0.; uint8_t what=0; double r=0.; };        // what: 0 the hand, 1 a looping of radius r here, 2 it came here through the air

struct Train {
    enum Phase : uint8_t { Waits, Shuts, Goes, Ends, Gone } phase=Waits;
    double s=0.,v=0.,clock=0.,bars=0.;       // the front, its speed, seconds in this phase, and how far the bars are down
    int trips=0;
};

struct Line {
    int id=0;
    uint32_t key=0;                  // the same on every computer that plays along
    int owner=0;                     // 0 he himself: that is saved here. Else 1 + the number of whoever drew it
    int8_t taken[8]={-1,-1,-1,-1,-1,-1,-1,-1};      // who sits where in it: -1 nobody, 100 he himself, else the number of a friend
    Sort sort=Sort::Coaster;
    uint8_t look=0;                  // its colours
    bool closed=false;
    std::vector<Node> nodes;         // a metre apart
    std::vector<Post> posts;
    std::vector<Raw> hand;           // what he drew: that is what is saved, and what becomes another sort
    Train train;
    size_t firm=0;                   // so many nodes do not change any more; the rest still grows
    int stamp=0;                     // goes up when anything changes, for whoever draws it
    int loops=0,leaps=0;
    double born=0.;                  // seconds since it was finished
    bool open=true;                  // still under the pencil
    bool wave=false;                 // it comes out of nothing, metre by metre (a surprise): it was not drawn by hand
    double lasts=0.;                 // seconds from one end to the other
    enum class End : uint8_t { Halt, Splash, Fly } end=End::Halt;
    double Long() const { return nodes.empty()?0.:double(nodes.size()-(closed?0:1)); }
    int Cars() const;                // how long its train is
    int Station() const;             // the metre where the front of the train waits
    double x0=0.,y0=0.,x1=0.,y1=0.;  // the box it lies in
    uint32_t guests=0;               // people of the town that ride along: a bit for every seat
    double glee=0.;                  // how loud they are cheering, 0 to 1
    bool both=false;                 // the two of them made it: it is saved on both computers
};
Node At(const Line& l,double s);     // between two metres

struct Strip { std::vector<double> x,y,z; double half; };                  // a road with traffic
class Pencil;

// In a car, with a road (or a rainbow) in the pencil: it unrolls in front of his wheels, wherever he drives. Up into the sky with the key that means up
// everywhere, down with the one for down, and level with neither. It lies exactly under his ride, so he cannot fall off, whatever he does; and what he
// leaves behind is an ordinary road that stays.
struct Carpet {
    bool on=false;                   // it carries him
    double x=0.,y=0.,z=0.;           // under the middle of his ride
    double yaw=0.,grade=0.,bend=0.;  // the way it goes, how steep (rise over run) and how it turns
    double lift=0.;                  // what he asks: 1 up, -1 down
    double must=0.;                  // a house ahead: so steep to get over it
    double age=0.,off=9.;            // seconds that it carries him; and since it does not any more
    bool home=false;                 // the pencil is away: down to the ground by itself, and there it ends
    bool waits=false;                // the road is finished: it only holds him until that is there
};

// What his hands do. Filled by the renderer, once for each picture.
struct Hand {
    bool take=false;                 // the pencil out, or away
    bool draw=false;                 // held: it writes where he points
    bool trail=false;                // held: the line comes out behind himself
    bool go=false;                   // ride it!
    bool undo=false,wild=false;
    bool easy=false;                 // the way he has it in the game: one button draws and letting go is done (IslandPotloodMak.cpp). Without it: every freedom, for the tests
    bool rub=false;                  // held: what he points at goes
    int next=0,pick=-1;              // another sort
    double clear=0.;
    bool aimed=false;
    double eye[3]={0.,0.,0.},line[3]={1.,0.,0.};
};
enum class Did : uint8_t { Out, Away, Begin, Loop, Leap, Click, Done, Small, Change, Rub, Back, Wild, Board, Go, Leave, Splash, Fly, End, Cheer, Clear, Full, Ring, Same };
struct Event { Did what; double x,y,z; int line; };

constexpr int Most=48;               // lines
constexpr int MostNodes=16000;       // metres of them all together
constexpr int Longest=2600;          // and of one
constexpr int EasyStroke=420,EasyWhole=1100;          // with one button: so long in one go, and so long is a line he can still go on with
inline constexpr Sort Row[]={Sort::Coaster,Sort::Slide,Sort::Road,Sort::Zip,Sort::River,Sort::Rainbow};      // the pictures he picks from, big ones. A mine line, a row of lamps and a hill of his stay as they are
inline Sort Next(Sort now,int by) { constexpr int n=int(sizeof Row/sizeof *Row); int at=0; for(int i=0;i<n;i++) if(Row[i]==now) at=i; return Row[((at+by)%n+n)%n]; }

struct Desk; struct Job; class Weaver;
class Pencil
{
public:
    std::vector<Line> lines;
    std::vector<Event> events;       // of this picture
    bool open=false;                 // it is in his hand
    bool draws=false;                // and it touches the paper
    Sort sort=Sort::Coaster;
    double tipX=0.,tipY=0.,tipZ=0.;  // where the point is, and where it would begin
    bool tip=false;
    int aimed=-1;                    // the line he points at: an id. Another sort, the rubber and E are for that one
    double rises=0.;                 // how long this line is by now, 0 to 1: the sound goes up with it
    int edits=0;                     // goes up when the save has to be written again
    int changed=0;                   // something solid came or went
    Carpet carpet;
    // ---- The ride.
    int on=-1,seat=0;                // the line he is on (its id), or -1
    double clock=0.,cheer=0.;
    int rides=0,cheers=0;
    bool leaving=false;

    bool Busy() const { return on>=0; }
    void Step(Game& g,const Control& c,double dt);           // once for each picture
    void Beat(Game& g,const Control& c,double dt);           // and 120 times a second
    bool Use(Game& g);                                       // the button: get in, or out
    void Drop(Game& g);                                      // beside it, on his feet
    void Off() { on=-1; leaving=false; clock=cheer=0.; carpet=Carpet{}; }
    int Near(const Game& g) const;                           // a line he can get on from where he stands (its place in `lines`), or -1
    bool Asks() const;                                       // he can get out now
    bool Board(Game& g,int index);
    const Line* Riding() const { return on<0?nullptr:Find(on); }
    const Line* Find(int id) const { const int i=Index(id); return i<0?nullptr:&lines[size_t(i)]; }
    int Index(int id) const { for(size_t i=0;i<lines.size();i++) if(lines[i].id==id) return int(i); return -1; }
    Node Car(const Line& l,int car) const;                   // the middle of a car of its train
    Perched Place(const Line& l,int which) const;            // under the hips of whoever sits there
    double Pace() const;
    // ---- The world asks.
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;
    double Floor(double x,double y,double z,double under) const;                       // the deck of a road or a rainbow
    double Raise(double x,double y,bool soon=false) const;                             // how much higher the land is here by a hill he drew; soon: when it has finished rising
    bool Paves(const Game& g) const;                         // in a car with the pencil out: the keys for up and down are for the road
    // Metres of all lines near a place. `see(line,node)`.
    template<class See> void Around(double x,double y,double far,See&& see) const;
    // ---- What he does with it.
    int Add(Game& g,Sort what,int look,std::vector<Raw> hand,bool closed,bool whole);  // its id, or -1. whole: at once, and without a sound
    void Rub(Game& g,int index);
    void Back(Game& g);                                      // what was rubbed out last is there again
    void Change(Game& g,int index,Sort to);
    bool Surprise(Game& g,uint32_t seed);
    void Lift(Game& g);                                      // the pencil off the paper
    void Finish(Game& g);                                    // all that is still being worked on, at once
    // ---- The save.
    std::string Text() const;
    void Read(Game& g,const std::string& text);
    void Clear(Game& g);
    int Metres() const;
    // ---- For more than one (IslandPotloodSamen.cpp). `told` goes to all others, once and in order, and is emptied by whoever carries it.
    bool shares=false;               // somebody else is there
    double shared=0.;                // a clock that is the same everywhere, seconds
    std::vector<std::string> told;
    void Heard(Game& g,int who,const std::string& text);
    void Hello(int who);             // somebody new: he gets to know every line
    void Gone(Game& g,int who);
    Pencil();
    void Roads(const std::vector<Strip>& strips);            // where the cars drive: the line keeps clear of that
    Desk& Table() const { return *desk; }                    // IslandPotloodLijn.h
private:
    std::shared_ptr<Desk> desk;                              // all that nobody else needs to know
    void Grid();
    void Enter(int index,size_t from);
    bool Point(const Game& g,const Hand& h,double& x,double& y,double& z);
    void Begin(double x,double y,double z);
    void Reopen(Line& l,Weaver& live,std::vector<Raw>& laid,const Raw& to);
    void Dot(Game& g,double x,double y,double z);
    void Start(int id,const std::vector<Raw>& hand,Sort what,uint8_t look,bool closed,bool quiet);
    void Swap(Game& g,Job& job);
    bool Labour(Game& g,int stretches);
    void Imagine(Game& g);
    void Word(const std::string& text) { if(shares && told.size()<4000) told.push_back(text); }
    void WordLine(const Line& l);
    void WordTrains(double dt);
    void Sit(Line& l,int who,int place);
    void Leaves(Line& l);
    uint32_t Key();
    void Tell(Did what,double x,double y,double z,int line=-1) { if(events.size()<64) events.push_back({what,x,y,z,line}); }
    void Trains(Game& g,Line& l,double dt);
    void Unroll(Game& g,double dt);                          // IslandPotloodLand.cpp
    void Pave(Game& g,const Control& c,double dt);
    void Carry(Game& g);
    void Erase(Game& g,int index);
    // ---- For a small hand (IslandPotloodMak.cpp).
    void Taut(Game& g,double x,double y,double z);           // a lift: straight from where he began to where he points
    bool Enough();                                           // it bites its own tail, turns round and round, scratches or is long enough: done
    void Ample(Sort what,std::vector<Raw>& hand);           // a very small stroke grows to something that can be ridden
    bool Neat(const Game& g,std::vector<Raw>& hand);                       // what of such a scribble is worth keeping. True: a round
    void Over(Game& g,int id);                               // drawn over an older one of the same sort: that makes way
    void Gum(Game& g,double dt);
    void Undo(Game& g);
    bool Unstroke(Game& g,int id);                           // the last stroke went on with something: only that stroke goes
};
double When(const Line& l,double seconds);                   // how far the front of its train is, so long after it left
}
}
