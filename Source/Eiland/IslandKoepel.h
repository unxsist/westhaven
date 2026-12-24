#pragma once
// Koepeldorp (wijk): the white village in the wall of the Kettle, on its west rim. Nine terraces lie round a little harbour like the seats of a theatre, with
// stairs from one to the next, white houses with flat roofs he can drop down on, and on every terrace two houses with a round blue roof that throws him up:
// from dome to dome he goes down to the water, or up again, and every dome sounds its own note, do at the harbour and the high do on top. A cabin on a rope goes
// up along the north side, a slide goes down along the south side into the harbour. No engine types: the same on every computer. IslandKoepel.inl draws it,
// IslandKoepelShow.cpp lets it live, Tests/Koepel.cpp climbs it. plan/koepelplan.cpp writes these numbers for the models (Tools/stad/koepel.py).
// Metres; x east, y south, z above the sea; angles in radians. Places here go round the middle of the harbour: r metres from it, a: 0 is west, + is south.
#include "IslandSim.h"
#include <cstdint>
#include <span>
#include <vector>

namespace island::koepel
{
constexpr bool Open=true;                                                           // false: not there yet, the land lies as it was
constexpr double X=-2001.,Y=3275.;                                                  // the middle of the harbour
constexpr double Rise=6.,Deep=8.,First=22.,Quay=1.4,Wide=1.02;                      // terraces: so high, so deep; how far they go round to both sides
constexpr int Rows=9;                                                               // 0 is the quay, 8 lies on the rim
constexpr double Path=3.4;                                                          // before the houses
constexpr double Kap=2.35,KapOver=3.42;                                             // a dome: how far it reaches, and how high above the terrace it begins
constexpr double PleinHalf=.27,PleinBack=106.;                                      // the square on the rim
constexpr double Edge(int row) { return row?First+Deep*row:First-2.; }               // where the terrace begins, from the middle
constexpr double Level(int row) { return Quay+Rise*row; }
Waypoint At(double r,double a,double z=0.);
double Around(double a);                                                            // which way somebody looks who has his back to the wall at `a`
double Ground(double x,double y,double land);                                       // the land with the bowl cut into it (Terrain() asks this)

struct Flight { int row; double foot,top,rest; };                                   // from terrace `row` to the next: angles where it begins, ends, and where its landing ends
const std::vector<Flight>& Flights();
constexpr double FlightIn=5.9,FlightOut=8.;                                         // it lies against the wall of the next terrace: from the edge of its own
struct House { const char* model; int row; double a,r,x,y,yaw,z,wide,deep,high; int hue; };      // x,y: the middle of its front
const std::vector<House>& Houses();
struct Dome { int row,chain; double a,x,y,z; };                                     // chain 0 in the south, 1 in the north; z: where it begins
const std::vector<Dome>& Domes();
struct Gap { int row; double a0,a1; };                                              // no wall along the edge of the terrace here
const std::vector<Gap>& Gaps();
struct Thing { const char* model; double x,y,yaw,z; int sort; };                    // 0 flowers, 1 a bench, 2 a table with a parasol, 3 a stall
const std::vector<Thing>& Things();
struct Lamp { double x,y,z,yaw; };
const std::vector<Lamp>& Lamps();
struct Boat { const char* model; double x,y,yaw,half,wide; };
const std::vector<Boat>& Boats();
struct Mill { double x,y,z,yaw; }; const std::vector<Mill>& Mills();

constexpr double RopeA=-1.16;                                                       // the cabin goes up along this line
constexpr double RopeLowR=26.5,RopeHighR=89.;
constexpr double PoortR=88.6;                                                       // the gate with the five bells, where the square begins
struct Hook { double x,y,z; }; Hook Hang(int bell);                                   // where a bell hangs
const std::vector<Waypoint>& Slide();                                               // from the top terrace into the harbour
struct Plant { int kind; double x,y,z,yaw,size; };                                  // kind: a row of the table in IslandKoepel.inl
constexpr int Kinds=8; const std::vector<Plant>& Garden();                          // the slopes on both sides, below the slide and beside the rails
std::vector<Waypoint> Stands();                      // where the terraces run up against the rock: no measured wall may stand there (IslandSolid.cpp)
void Build(Game& game);
bool Taken(double x,double y,double within);

// The choir. Every dome that throws somebody up sounds its note. Whoever goes from the harbour to the rim or back without missing one makes all bells ring.
struct Someone { double x=0.,y=0.,z=0.; bool there=false; };
enum class Does : uint8_t { Note, Row, Together };
struct Event { Does what; int dome,who,count; };                                    // count: how many in a row by now
class Choir
{
public:
    void Step(double dt,std::span<const Someone> who,std::vector<Event>& out);
    double Pressed(int dome) const { return pressed[dome]; }                        // how far it is pressed in, about -1 to 1
    int Next(int who) const { return each[who].next; }                              // the dome that is waiting for him, -1: none
    double ringing=0.;                                                              // seconds the bells go on
    int rows=0;                                                                     // how often somebody did it
private:
    struct Each { double z=0.,vz=0.; bool known=false; int last=-1,way=0,count=0,next=-1; double since=0.; } each[9];
    double push[2*(Rows-1)]{},speed[2*(Rows-1)]{},pressed[2*(Rows-1)]{},hit[2*(Rows-1)]{}; int by[2*(Rows-1)]{}; double now=10.;
};
}
