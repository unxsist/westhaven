#pragma once
// The railway round the islands: one closed line that every train runs the same way, a dozen
// stations, level crossings with barriers, and four trains that keep their distance. He can ride
// along, walk through a carriage, or drive from the cab; the train limits itself, so it cannot run
// into another train or leave the rails, and it stops for anybody on the track.
// Plain arithmetic in metres and seconds. Included by IslandSim.h.

#include "IslandRailHef.h"
namespace island
{
class Game;
struct Control;

// The line itself: points every Rail::Step metres, from the start back to the start.
// z is the top of the rails.
struct RailPoint { double x,y,z,yaw,grade; };
namespace Rail
{
    constexpr double Step=2.;
    constexpr double Gauge=1.435;
    constexpr double Bed=.85;            // the ground under the ballast lies this far below the rails
    constexpr double Ballast=.2;         // where feet and wheels stand on the track: the sleepers
    constexpr double Track=2.1;          // half the width of the ballast on which he can walk
    constexpr double Body=1.6;           // half the width of a carriage
    constexpr double Floor=1.05;         // the floor of a carriage above the rails, and the platform
    constexpr double Edge=1.75;          // from the middle of the track to the edge of a platform
    constexpr double Width=6.5;          // a platform
    constexpr double Halfway=55.;        // half the length of a platform
    constexpr double Yard=22.;           // the square beside a platform that is levelled for the station
    constexpr double Bore=4.6;           // half the width inside a tunnel
    constexpr double Brow=1.0,Crown=9.55; // where the hill begins behind the face of a portal, and how high above the rails
    constexpr double Deck=3.3;           // half the width of a bridge between its railings
}
const std::vector<RailPoint>& RailLine();
double RailLength();
// A point anywhere on the line, s in metres from the start (any value, it wraps).
RailPoint RailAt(double s);
// The nearest bit of line within reach: how far along it lies, which side of it (positive to the
// right, looking the way the trains run) and the height of the rails there.
bool RailNear(double x,double y,double within,double& s,double& side,double& z);
// Forward distance along the line from a to b, 0 to RailLength().
double RailAhead(double a,double b);
// The speed every train keeps to there: the curves, braking in time for the next one.
double RailLimit(double s);

// What the line runs on.
enum class Footing : uint8_t { Land, Bridge, Tunnel };
struct RailSpan { double from,to; Footing on; const char* name; };
const std::vector<RailSpan>& RailSpans();
const RailSpan* RailSpanAt(double s);

// The stations, always in the same order in this list; StationAfter() knows the order along the line. `spot` is the place on the map whose picture
// stands on the name board; `side` is +1 when the platform lies right of the track. `look` picks the
// building: 0 brick hall, 1 glass and steel, 2 wooden halt, 3 the white villa by his house, 4 the boards of the gold town.
// `wire`: the overhead wire hangs from here to the next one that has it too; `yard`: a siding lies across the track.
struct Station { const char* id; const char* name; const char* spot; double at; int side; int look; bool wire,yard; };
const std::vector<Station>& Stations();
#include "IslandRailSize.inl"                                // StationCount: how many there are; it goes with the course (IslandRailCourse.inl)
int StationAfter(double s);                                 // the first one whose middle lies ahead of s
inline int StationNext(int station) { return StationAfter(Stations()[size_t(station)].at+1.); }
// Where a train stops: the front of the engine, a few metres before the end of the platform.
double StopMark(int station);
int StationNear(double x,double y,double z,double reach);   // the platform he stands on, or -1

// A station up in the air (its platform lies on a bridge) has a deck beside the platform for its building, on legs that keep clear of the streets, with
// stairs and a lift down to the street (IslandRailLucht.cpp). In the axes of its building: u along the platform, v away from the rails, both from the
// middle of the rails at the station; heights are those of the world.
struct RailDeck
{
    static constexpr double Berth=14.;                       // so much of the landing stage has no railing
    static constexpr double Run=5.1,Rest=1.8,Half=2.2;       // one flight of stairs, a landing, half their width: as in Tools/rail/lucht.py
    struct Panel { double u,v; };                           // its corner nearest to the rails; 5.5 by 4.9 m
    struct Side { double u0,v0,u1,v1; };                    // a railing; the deck lies to the right of it, going from the one to the other
    struct Leg { double u,v,foot,head; };
    struct Flight { double u,v,z,fall; };                   // its head, and how far it goes down
    struct Stage { double u0=0.,u1=0.,v=0.,half=0.,z=0.; };
    int station=-1,manner=0;
    bool hall=false;
    double x=0.,y=0.,yaw=0.,top=0.,half=0.,out=0.;          // the middle of the rails, the way u points, its floor, from u -half to half, v as far as out
    double du=0.,dv=0.,fu=0.,fv=0.;                         // the way the stairs go down, and the side of the lift where he gets out below
    std::vector<Panel> panels; std::vector<Side> edges; std::vector<Leg> legs; std::vector<Flight> flights;
    Waypoint foot{},lift{};                                 // u, v and the height of the foot of the stairs and of the lift
    Stage stage;                                            // a landing stage at sea level
    Waypoint At(double u,double v,double z=0.) const;
};
const RailDeck* RailDeckAt(int station);                    // null: this station stands on the ground
int RailDeckReach(int station,double& half);                // only how far it goes along the platform, and its manner; -1: none. Cheap
void RailDecks(Game& g);                                    // their floors, railings, stairs and lifts, for him
bool RailRoom(double x,double y);                           // nothing may be built here: the line, and the decks with their stairs
double RailCeiling(double x,double y,double room);            // how high something may stand here under the decks of the high stations; 1e9: nothing hangs over it

// Where a road crosses the line. `yaw` is the way the road runs; `half` half its width.
struct LevelCrossing { double at,yaw,half; };
const std::vector<LevelCrossing>& Crossings();
constexpr int CrossingCount=16;       // room for so many; Crossings() says how many there are
int HouseOf(int station);             // which model of a station building stands there (SM_Rail_Halte<number>): its own, or one that is like it when it has none yet

// Sidings: a track beside the line with points at its beginning, a buffer stop at its end and wagons that wait for work.
struct RailSiding { double from,to; int side; int first,count; };      // which wagons of the goods train stand there
const std::vector<RailSiding>& RailSidings();
constexpr double SidingAside=4.6, SidingBend=36.;                     // how far beside the line it lies, and how long it takes to get there
double SidingOut(const RailSiding& r,double s);                       // its middle, metres beside the line, there
double SidingWagon(const RailSiding& r,int n);                        // the middle of wagon n, along the line
// Signals: arms in the country, lamps along the wire. 0 stop, 1 careful, 2 go.
struct RailSignal { double at; int side; bool lamps; int station; };
const std::vector<RailSignal>& RailSignals();
class Railway;
int SignalShows(const Railway& r,int signal);
bool Wired(double s);                                                 // the overhead wire hangs here

// The ground made for the line: the bed, the cuttings and banks beside it, the station squares and
// the cuttings in front of every tunnel. Terrain() calls it with the height the land would have.
double RailGround(double x,double y,double natural);
// The ground under the line itself: ballast, platforms, the deck of a bridge, the floor of a tunnel.
double RailFloor(double x,double y,double z,double floor);
// Whatever of it stands in his way: station buildings and the railings of a bridge.
bool RailSolid(double x,double y,double z,double radius);
// Nothing should grow or be built here.
bool RailKeep(double x,double y);
// Inside a tunnel, under the hill: the camera and the sky behave differently there.
bool InTunnel(double x,double y,double z);
double UnderPlatform(double x,double y,double z);         // how far in below the edge of a platform, or 0
double RailLid(double x,double y,bool whole=false);     // the hill over the mouth of a tunnel (-1e9: none); whole: also where it runs on below the slopes of the cutting
double TunnelTop(double x,double y);                    // the underside of its vault, there

struct Train
{
    enum Look : uint8_t { Express, Steam, Freight, Panorama };
    Look look=Express;
    int cars=3;              // behind the engine
    int livery=0;            // 1: the second one of its kind, in other colours
    double s=0.;             // the front of the engine, along the line
    double speed=0.;
    int stop=-1;             // the station it stands at, or -1
    double dwell=0.;         // seconds it still stays there
    double stood=0.;         // seconds it has stood there
    double held=0.;          // seconds it has been waiting for something on the track
    int horns=0, whistles=0; // counters: a new value is a new blast
    int coals=0, bells=0;    // shovels of coal on the fire, and strokes of the bell
    double fire=.35;         // how bright the fire of the steam engine burns, 0 to 1: more coal, more smoke
    bool driven=false;       // he drives it
    bool braking=false;      // for the brake lights and the squeal
    double off=-1.;          // somebody that far behind the front of the engine wants to get out
    double down=-1.;         // and there, between two stations, it halts for him; -2: at the next station (the goods train too)
    double rest=0.;          // seconds it still stands there
    double Engine() const { return look==Steam?20.5:look==Freight?19.5:22.; }
    double Car() const { return look==Steam?15.5:look==Freight?14.:22.5; }
    double Length() const { return Engine()+cars*(Car()+1.); }
    double Top() const { return look==Express?33.:look==Panorama?23.:look==Steam?19.:16.; }
    double Hot() const { return look==Steam && driven && fire>.35?(fire-.35)/.65:0.; }      // 0 to 1: a good fire under the boiler pulls harder and goes faster
    bool Passengers() const { return look!=Freight; }
    // Where the driver sits, behind the front of the engine.
    double Cab() const { return look==Steam?11.6:look==Panorama?4.95:look==Freight?4.85:3.65; }
    // Where carriage k (0 is the engine) has its middle, along the line.
    double Middle(int k) const { return k==0?s-Engine()*.5:s-Engine()-1.-(k-1)*(Car()+1.)-Car()*.5; }
};

// So many trains run round, and the looks take turns: train 0 is the express, 1 the steam train, 2 the sun train, 3 the goods train, 4 an
// express again. Here it may be any multiple of four (Tests/Rail.cpp passes with eight); what moves on them is drawn for four (IslandRailShow.cpp).
constexpr int TrainCount=8, TrainLooks=4;

// Three stars on the platforms of Dorp, Zuidmeer and Bergmeer, a little back from the edge. They were
// added after every other star, so they come last in the save.
struct RailStar { double x,y,z; };
const std::vector<RailStar>& RailStars();

// The level crossings and the trains, and him in one of them.
class Railway
{
public:
    Railway();
    std::array<Train,TrainCount> trains;
    // Per crossing: 0 the barriers up, 1 down. Lamps flash and the bell rings while `shut`.
    std::array<double,CrossingCount> barrier{};
    std::array<bool,CrossingCount> shut{};
    int aboard=-1;           // the train he is in
    bool cab=false;          // and he drives it
    double seat=0.;          // how far behind the front of the engine he stands
    double look=0.;          // which way he looks inside, relative to the train
    bool leaving=false;      // he asked to get out: the train halts where he can, beside the track or at a station that is nearer
    int next=-1;             // the next station of the train he is in
    int good=0;              // stops he made well at a platform as the driver
    int rides=0;             // stations he arrived at as a passenger or driver
    // For the sounds and the guide: what happened, one bit each. Whoever reads them clears them.
    enum Event : uint16_t { Boarded=1, Left=2, Arriving=4, Arrived=8, Departing=16, NiceStop=32, Hopped=64,
                            Tossed=128, Horn=256, Cab=512, Hurried=1024, Missed=2048, Pulled=4096 };
    int events=0;
    Heftruck hef;            // the forklift truck of Containerhaven

    void Step(Game& g,const Control& c,double dt);
    // A stopped train beside the platform he stands on, or -1. `front`: he stands by the engine.
    int Boardable(const Game& g,bool& front) const;
    void Board(Game& g);
    double Doors(int train) const;   // 0 shut to 1 open: they open when it stands and shut before it leaves
    void Leave(Game& g);     // at a station: out onto the platform. Moving: the train brakes and lets him out at the first good place
    void Drop(Game& g);      // straight off the train onto the nearest platform: for the reset button
    void Off();              // he is somewhere else now: the map, a trip, another ride
    // Where a carriage stands: middle, yaw and pitch, and the height of its floor.
    Pose CarPose(int train,int car) const;
    // His place in the train he is in.
    Pose Seat() const;
    // Station buildings, bridge railings and the trains themselves, for walking and driving into.
    bool Solid(double x,double y,double z,double radius) const;
    static constexpr double Spacing=140.;   // the least room between two trains
    // The lever on every platform (IslandRailSide.cpp): he pulls it, and another train comes. Beside it a small model shows which.
    static Pose LeverAt(int station);
    int AtLever(const Game& g) const;       // the station whose lever is within his reach, or -1
    void Pull(Game& g);
    int Coming(int station) const;          // the train that comes there next, or that stands there
    int wish=-1, wishAt=-1;                 // the train he asked for, and where
    int pulls=0;                            // a new value: the lever goes over once more
    // ---- Gold (IslandRailGoud.cpp): at Goudstad it runs from a bin over the track into the fifth wagon of the goods train, at the harbour it is tipped out.
    static constexpr int GoldCar=5;
    static bool Works(int station);         // the goods train has something to do there and stops
    static double BinAt();                  // where the chute hangs, along the line
    static Pose WheelAt();                  // the red wheel on the platform that opens it
    bool AtWheel(const Game& g) const;
    void Crank(Game& g);
    int Under() const;                      // the goods train whose fifth wagon stands under the chute, or -1
    std::array<double,TrainCount> gold{};   // how full that wagon is, 0 to 1
    double pour=0.; int cranks=0;           // so many seconds it still runs; and a new value: somebody turned the wheel
    // ---- Two on one train (IslandRailSamen.cpp): one drives, the other stands beside him and stokes, whistles and rings. Alone nothing of it does anything.
    enum class Deed : uint8_t { Horn, Whistle, Bell, Coal, Ask, Gold, Off };
    struct Friend { int train=-1, car=0; bool cab=false, mate=false, stands=false; double seat=0., x=0.,y=0.,z=0.,yaw=0.; };      // where a friend is in a train: carriage, and his place in it (metres, radians)
    bool mate=false;                        // he stands beside the friend who drives
    std::array<Friend,8> friends{};         // by the number of the friend, as in Game::company.all
    Friend mine;                            // his own place in his carriage: the drawing fills it (IslandRailShow.cpp), the others put him there too
    int Driver(int train) const;            // the friend who drives this train, or -1
    bool Busy(int train) const;             // the goods train is being loaded or tipped out: it does not make way yet
    bool Theirs(int train) const { return owner[size_t(train)]>=0; }      // it goes where another game says
private:
    struct Seen { double at=0.,s=0.,speed=0.,dwell=0.,fire=.35,gold=0.; int stop=-1; bool driven=false,braking=false; };
    std::array<Seen,TrainCount> seen{};
    std::array<int8_t,TrainCount> owner{};  // whose it is: -1 mine, else the number of the friend (the constructor says -1)
    std::array<double,8> waits{};
    double telling=0., orphan=0., asking=0., heard=-9.; bool together=false; int wishOf=-1;
    void Together(Game& g,double dt);
    bool Follows(Game& g,Train& t,int index,double dt);
    void Hand(Game& g,Deed what);
    void Ask(Game& g,int train,int station);
    void Does(Deed what,int train);
    void TakeOver();
    bool Beside(const Game& g,double s,bool wide,Pose& p) const;      // ground beside the track where he can stand; wide: open land, where he can walk on
    bool Alight(Game& g);                   // down beside the track, now
    double Halt(const Game& g,const Train& t,double behind) const;    // where it can let out somebody who sits that far behind its front: Train::down
    void Gold(double dt);
    bool Unseen(const Game& g,double s,double room) const;
    void Bring(Game& g,double dt);
    double wishing=0.;                      // seconds since he asked
    void Drive(Game& g,Train& t,int index,const Control& c,double dt);
    double Limit(const Game& g,const Train& t,int index,double& obstacle) const;
    void Guard(Game& g,Train& t,int index);
    void Hurry(Game& g,double dt);
    void Gates(double dt);
    void Carry(Game& g) const;
    double wait=0.;          // seconds he has stood on a platform with no train
    int lastStop=-1;
    double cheerLock=0.;
    double rope=0.;          // the bell rope in the carriage rests a moment after he pulled it
};
}
