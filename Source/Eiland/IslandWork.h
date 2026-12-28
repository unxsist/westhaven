#pragma once

// The work machines: an excavator, a garbage truck, a mobile crane and the tractor with its plough. He drives them like
// every other ride, and one button does the work: the arm reaches for the nearest sensible thing and does the next step.
// Holding Space or Ctrl moves the arm by hand. The sand is real: what the bucket takes is gone from the heap and lies
// somewhere else afterwards, and nothing is ever made or lost. Whatever hangs on the crane swings, and when it is let go
// it is one of the loose things of IslandBody.h. The jobs cannot fail, nobody waits for him and he may always drive off.
// All of it goes in steps of 1/120 second, whatever the picture does. Metres, seconds, tonnes, radians; no engine types.
// Included by IslandSim.h.
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "IslandBody.h"

namespace island
{
class Game;
struct Model;

// What the parts measure (Tools/work/build.py makes them like this).
namespace rig
{
constexpr double Turn=1.05;                              // excavator: the height of its turning ring
constexpr double FootX=.55, FootZ=Turn+.62;              // the pin of the boom, from the middle of the ring
constexpr double Boom=5.3, Stick=2.8;
constexpr double Least=3.5, Most=8.3;                    // how near and how far from the ring the pin of the bucket works
constexpr double Bucket=3.;                              // cubic metres, heaped
constexpr double RingX=-.9, MastX=-1.05, MastZ=2.8;      // crane: its ring on the carrier, and the pin of its boom behind that
constexpr double Section=5., Slide=4.2, Head=.95, Drop=.42;
constexpr double Short=3.6, Far=12.2, Gets=11.9;                    // how near and how far the hook works
constexpr double Hook=.95, Sling=1.25;                   // the block under the ropes, and the bands under the hook
constexpr double ArmX=.79, ArmLow=.95, ArmHigh=3.62;     // garbage truck: the carriage on its rails
constexpr double ArmNear=1.9, ArmFar=5.6;                // from the middle of the truck to the middle of a bin
constexpr double BedHinge=-3.1, BedZ=1.15, BedMid=-1.05, FlatZ=1.2;
}

class Work
{
public:
    enum Machine : uint8_t { None, Digger, Garbage, Crane, Farm };
    enum Job : uint8_t { Free, Sand, Pool, Load, Tower, Bins, Plough, Hay, Jobs };
    static Machine Of(const Model& ride);

    // ---- Sand: the height of the ground against what it was, on a grid of half a metre.
    static constexpr int Side=65;
    static constexpr double Cell=.5, Field=32.;
    static constexpr double HeapX=24., HeapY=14., PitX=15., PitY=26.3, PitL=3.52, PitW=2.2, PitDeep=1.;
    struct Pit {
        double x=0.,y=0.;                          // its corner in the world
        std::vector<float> h;
        int stamp=0;                               // another number: it looks different
        bool moving=false;
        int lo=0,hi=0;                             // the rows that may still slide
        double At(double wx,double wy) const;      // 0 outside
        bool In(double wx,double wy,double edge=0.) const { return wx>x+edge && wy>y+edge && wx<x+Field-edge && wy<y+Field-edge; }
        bool Hole(double wx,double wy,double edge=0.) const;
        double Volume() const;
        double Take(double wx,double wy,double much,double wide);
        void Give(double wx,double wy,double much,double wide);
        void Slip();
        void Wake(double wx,double wy,double wide);
    };
    // What can hang on the hook.
    enum Thing : uint8_t { BoxRed, BoxBlue, CrateA, CrateB, Pipes, Bell, Things };
    struct Cargo {
        Thing kind=BoxRed;
        int site=0;
        enum State : uint8_t { Loose, Hung, Aboard, Away } state=Loose;
        Pose home;                                 // its middle
        body::Vec x; body::Quat q;
        int body=-1;
        double pop=1.;                             // 0 to 1: it has just come, with a puff
        double lost=0.;                            // seconds that it lies where no crane can reach it
        double yaw=0.;                             // on the lorry, against the lorry
    };
    static body::Vec Half(Thing kind);
    // A lorry goes its round: from where it is loaded, through the shed, where it is emptied, and back.
    struct Lorry {
        bool flat=false, go=false, stopped=false;
        double s=0.,v=0.,wait=0.,sand=0.,horn=0.,bounce=0.,sink=0.;
        double wheel=0.;                           // how far it rolled
        Pose p;
        std::array<int,4> cargo{-1,-1,-1,-1};
        int Held() const { int n=0; for(int c:cargo) n+=c>=0; return n; }
    };
    struct Site {
        Pit pit;
        Lorry lorry, flat;                         // the tipper beside the excavator, and the one for the crane
        double store=0.;                           // sand in the shed, on its way to the belt
        double pouring=0.;                         // the belt runs
        double pool=0.;                            // 0 a hole, up to 1 a basin, up to 2 full of water
        bool swim=false;                           // the pool is done
        double seen=0.;
    };
    static constexpr int Sites=2;
    std::array<Site,Sites> sites;
    std::vector<Cargo> cargo;
    // The way of each lorry, from the corner of the site. It begins where it waits.
    static const std::vector<Waypoint>& Round(bool flat);
    static double RoundLength(bool flat);
    static Waypoint RoundAt(double s,bool flat,double* yaw=nullptr);
    static constexpr double ShedX=42., ShedY=14.;

    // The bins along the streets, in two rounds of two.
    struct Bin { double x,y,yaw; int round; };      // yaw: towards the street
    static const std::vector<Bin>& Street();
    static Waypoint Facing(const Bin& b);          // which way the street lies from there
    static constexpr double DumpX=68., DumpY=11.;  // where the garbage truck is emptied
    struct BinState { bool full=true; double lid=0.; double wobble=0.; };
    std::vector<BinState> bins;
    struct Bag { double x=0.,y=0.,z=-99.,vx=0.,vy=0.,vz=0.,turn=0.,life=0.; int kind=0; };
    std::array<Bag,36> bags{};
    int nextBag=0;

    // The field behind the farm, by the metre.
    static constexpr int RowsX=40, RowsY=48;
    static constexpr double FarmLeft=at::boerderij.X(-1112.), FarmTop=at::boerderij.Y(-496.);
    std::array<uint8_t,RowsX*RowsY> soil{};
    int turned=0, soilStamp=0;
    double ready=0.;                               // 0 to 1: the last bit goes by itself, and then the birds come
    double grow=0.;                                // from 1 to 0: the corn is back, ear by ear

    // Round bales along that field, the cart behind the tractor, and the meadow where the cows wait for them.
    static constexpr int Rounds=6;
    static constexpr double MeadowX=at::boerderij.X(-992.),MeadowY=at::boerderij.Y(-460.),MeadowL=64.,MeadowW=44.;      // its middle and half its size
    struct Cart { bool on=false; double x=0.,y=0.,yaw=0.,speed=0.,wheel=0.,dip=0.,fall=0.,pop=0.; } cart;      // its axle
    struct Bale {
        enum State : uint8_t { Gone, Loose, Hops, Aboard, Leaves } state=Gone;
        body::Vec x; body::Quat q;                 // its middle; it lies on its side, the axis along its own y
        body::Vec from; body::Quat was;            // where its hop began
        int slot=0, body=-1;
        double t=0.,v=0.,pop=0.;
        bool given=false;                          // brought to the cows
    };
    std::array<Bale,Rounds> bales;
    static Pose Home(int bale);
    int Held() const { int n=0; for(const Bale& b:bales) n+=b.state==Bale::Hops || b.state==Bale::Aboard; return n; }
    static bool Land(double x,double y,double edge=0.);             // the field, the bales and the meadow
    static bool Meadow(double x,double y,double edge=0.);           // inside its fence
    bool Fodder(int nth,double x,double y,double& tx,double& ty,double& yaw) const;      // where this cow goes to eat, if there is something
    double tipping=0.;                             // the bales roll off the cart

    // ---- The machine he sits in, or sat in last.
    struct Arm {
        Machine kind=None;
        int ride=-1;                               // which of the fleet
        double yaw=0.,r=5.2,z=3.1,curl=0.;         // the pin of the bucket, or the hook: against the machine
        double sand=0.;
        int held=-1;                               // which cargo, or which bin
        // Crane: the ropes, the swing, and the legs that come out.
        double legs=0.,high=8.5,rope=4.,ox=0.,oy=0.,ovx=0.,ovy=0.,turn=0.,spin=0.;
        // Garbage truck: how far the arm is out, how far up its rails, how far tipped over, the fingers, and the lid.
        double side=1.,out=0.,lift=0.,tip=0.,grip=0.,aim=0.,lid=0.,tail=0.; int load=0;
        double plough=0.; bool lowered=false, byHand=false;
        double shrug=0.;                           // it shakes its head: nothing here
    };
    Arm arm;
    struct Angles { double boom=0.,stick=0.; };
    static Angles Bend(double r,double z);         // where boom and stick point, above the horizon
    struct Mast { double angle=0.,slide=0.; };
    static Mast Raise(double r,double high);       // of the crane: how steep, and how far each piece slides out
    static void Rest(Machine kind,Arm& a);         // as it stands when nobody works with it
    body::Vec Pin(const Pose& p) const;            // of the bucket, or the hook, in the world
    body::Vec Tip(const Pose& p) const;            // of the crane

    // ---- The job. None of them can go wrong.
    struct Task {
        Job job=Free;
        int site=0, done=0, need=0, round=0, part=0;
        double clock=0.,cheer=0.,rest=0.;
        int medals=0;
        int serial=0;                              // another number: another job
    };
    Task task;
    std::array<int,Jobs> finished{}, best{};       // how often, and the most medals; kept between sessions
    std::array<int,5> turn{};                      // whose turn it is, per machine
    double party=0., partyX=0., partyY=0.;         // people cheer there
    struct Event { enum Type : uint8_t { Dig, Pour, Clang, Hook, Drop, Grab, Shake, Lid, Horn, Full, Fill, Motor, Puff, Done, No, Begin, Straw } type; double x,y,z,power; };
    int beat=0;                                    // counts the steps of the game, so that nothing is heard twice
    std::vector<Event> events;                     // of the last step, for pictures and sounds

    Work();
    static void Build(Game& g);                                     // the walls of both yards
    void Listen(Game& g,const struct Control& c,double seconds);    // once a frame, before anything moves
    Control Hands(const Game& g,const Control& c) const;            // what the wheels get of it
    void Step(Game& g,double dt);
    void Restart(Game& g);
    bool Busy() const { return at<plan.size() || tipping>0.; }      // the arm is doing something
    bool Claims(const Game& g) const;                               // the buttons of this ride belong to the work
    static bool Yard(double x,double y,double edge=0.);             // inside a sand yard: no tree stands there
    static bool Acre(double x,double y,double edge=0.);            // inside the field behind the farm
    double Raised(double x,double y) const;                         // how much higher or lower the ground is
    // Where he should go for the next step, and how near. False when he can do it from here.
    bool Goal(const Game& g,Waypoint& to,double& reach) const;
    int Wanted() const { return Asked(true); }       // the load that the job asks for next, or -1
    bool Can(const Game& g) const;                                  // the button will do something useful now
    bool Full(const Game& g) const { (void)g; return arm.kind==Digger?arm.sand>.3:arm.kind==Crane?arm.held>=0:false; }
    std::string Pack() const;
    void Unpack(const std::string& text);
    double Total(int site) const;                                   // all sand of a site, wherever it is. Never changes
    static constexpr double Beat=1./120.;

private:
    struct Key { double yaw,r,z,curl,time; uint8_t act; };
    std::vector<Key> plan;
    size_t at=0;
    double t=0.,span=0.;
    Key from{};
    body::Vec aim;                                 // what the arm reaches for
    int target=-1;
    bool again=false;                              // he pressed while it was busy, or holds the button
    double rest=0., pressed=0., hand=0., tap=0., moved=0.;
    bool down=false;
    double tipX=0.,tipY=0.,tipVX=0.,tipVY=0.;
    bool tipped=false;
    double poured=0.,settle=0.,keep=0.;
    bool wantsOff=false;
    int patch=-1; double look=0.,byHand=0.; Waypoint furrow{};
    void Furrow(const Pose& p);
    void Tick(Game& g);
    void Board(Game& g,Machine kind,int ride);
    void Choose(Game& g,Machine kind);
    void Finish(Game& g);
    void Dig(Game& g);
    void Scoop(Game& g);
    void Dump(Game& g);
    void Run(Game& g);
    void ByHand(Game& g);
    void Lift(Game& g);
    void Lower(Game& g);
    void Swing(Game& g);
    void Attach(Game& g,int which);
    void Release(Game& g);
    void Collect(Game& g);
    void Empty(Game& g);
    void Sweep(Game& g);
    void Haul(Game& g);
    void Tow(const Pose& pull,double hitch,bool anew);
    body::Vec Slot3(int slot) const;
    int pick=-1;                                   // the bale he is led to
    void Drive(Game& g,int site,bool flat);
    void Goods(Game& g);
    void Bags(Game& g);
    void Keep(Game& g);
    void Aside(Game& g);
    void Behind(Game& g,const Site& s,int v);
    void Sweep(Game& g,const body::Vec& to);
    void Press(Game& g);
    void Show(Game& g);
    struct { bool on=false; double x=0.,y=0.,wait=0.,off=0.; double at[3]{},yaw=0.,tilt=0.,away=0.; } stage;      // the picture that stands still while he works
    void Say(Event::Type type,double x,double y,double z,double power=1.);
    bool Heap(const Pose& p,body::Vec& out) const;                  // the best place to dig from here
    bool Spill(const Game& g,const Pose& p,body::Vec& out,bool& lorry) const;     // and the best place to leave it
    int Reachable(const Game& g,const Pose& p) const;               // the cargo to lift next
    int Asked(bool away) const;                  // the same, also while the new one still has to come
    bool Slot(const Pose& p,body::Vec& out,double& yaw,bool& lorry) const;      // and where it goes
    int NearBin(const Pose& p,double& side,double& out,double& aimed) const;
    int NearSite(const Pose& p) const;
    bool AtYard(const Pose& p) const;
    void Throw(double x,double y,double z,double vx,double vy,double vz);
    Key Now() const { return {arm.yaw,arm.r,arm.z,arm.curl,0.,0}; }
    void Go(std::initializer_list<Key> keys);
    void Fresh(Site& s);
    uint32_t seed=88172645u;
    double Chance();
};
}
