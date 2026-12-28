#pragma once
// Round six: the rides that go like nothing else he has. Two wheels that lean over, runners on snow, a cushion of air, a sail, legs, a
// ball, a carpet. They drive, sail and fly through the same physics as all others (IslandDrive, IslandHull, IslandWing): what is different
// about them stands here, one row for each, and those three files look in that row. No engine types; Tests/Wagens.cpp drives them all.
#include "IslandWagensStride.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "IslandWave.h"

namespace island
{
struct Pose;
struct Model;
struct Control;
class Game;

namespace wagen
{
// How it goes. The physics asks for numbers and not for this; the picture of him and of its wheels does.
enum class Gait : uint8_t { Rolls, Leans, Board, Legs, Slides, Tracks, Cushion, Hops, Ball, Hull, Sails, Paddles, Foils, Wings, Glides, Hovers };

// What the button of the horn does with the ride itself. The show around it (foam, smoke, light) is in IslandWagensShow.cpp.
struct Deed
{
    double secs=1.6;          // how long it shows
    double up=0.;             // metres a second up, at once
    double push=0.;           // and forward
    double rush=0.;           // how much faster it may go meanwhile, as a part of its top speed
    double brakes=0.;         // a parachute behind it: metres a second squared
    double twirl=0.,over=0.,roll=0.;       // whole turns about the way up, over its nose, and over its right side
    double rears=0.;          // how far its nose comes up, radians: on its back wheel, or on its tail
    double lifts=0.;          // metres a second up, for as long as it lasts: what flies, only
    bool loop=false;          // a looping, in the air
    bool keeps=false;         // it stays like that until the next press, or until he drives on
    double tips=0.;           // over on the wheels of one side for as long as it lasts, radians, + = to the right
    double stretch=0.;        // what hangs behind it is pushed in and pulled out, metres: an accordion
    double draws=0.;          // a ray from its belly that lifts what lies loose under it: how wide the cone gets, metres for every metre down
    double blows=0.;          // its propeller at full power: how fast the air goes behind it, metres a second; what is light and loose flies along
    int calls=0;              // every press brings one more that follows it, up to this many
    // Something real comes off it, that he can push over, pile up or drive into: a kind of island::Toy (-1: nothing), how many each time, and how big.
    int lays=-1,many=1;
    double big=1.,after=.2,each=.2;            // seconds until the first, and between two
    double from[3]={0.,0.,0.},out[3]={0.,0.,0.},wide=0.;       // where it comes out and how fast, ahead, right, up; and how far to either side of that
};

struct Row
{
    const char* id=nullptr;
    Gait gait=Gait::Rolls;
    double mass=0.;                                   // tonnes; 0 = what its size says
    // ---- On land. Springs as in IslandDrive.cpp (spring 0: what its size says).
    double spring=0.,damp=.36,bump=.10,droop=.10,high=.25,nose=0.,peak=.12;
    double hold[4]={0.,0.,0.,0.};                     // grip on a road, on grass and sand, on snow, on ice; 0 = what any tyre has there
    double pace[3]={1.,1.,1.};                        // how much of its top speed it has on a road, on grass and sand, on snow
    double coast=2.8,air=1.;                          // how fast it slows down by itself, and what the air does to that
    double soft=1.;                                   // how much of the little bumps in grass and sand it feels
    double hops=0.;                                   // metres a second up, every time it touches the ground
    double leans=0.;                                  // how far it leans into a bend, radians
    bool loose=false;                                 // its nose turns freely, whatever it slides over
    // ---- On the water, for a boat and for whatever floats.
    bool floats=false;
    Keel keel{};                                      // draft 0: what its size says
    double sail=0.;                                   // how much the wind has to say, 0 to 1
    // ---- In the air. As wing::Frame and wing::Rotor; 0: what its size says.
    double bank=0.,rolls=0.,quick=0.,pull=0.,bumps=0.;
    double tilt=0.,swing=0.,still=0.,fin=0.;
    double lift=.37;                                  // of its top speed: when it leaves the ground
    // ----
    Deed deed{};
    int train=0;                                      // how many follow behind it from the start
    double duo=0.;                                    // how much faster it goes when a second one pedals (rows, pushes) along, as a part of its top speed
    double hose[2]={0.,0.};                           // a water cannon that somebody can aim: where it stands, ahead and up; 0: none
    double line=0.;                                   // it leans over about this line, metres to the right of its middle: the wheels of a motorbike with a side car
    double hitch=0.,span=0.,tail=0.;                  // the hook behind its middle; from that to the axle of who follows; and from there to the next hook
};
const Row* Of(const Model& m);                        // nullptr for all other rides
const Row* Find(const char* id);
int Count();
const Row& At(int i);

// What follows it: wagons, or ducklings.
struct Wagon { double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,vz=0.; };
constexpr int MostWagons=8;

// What his ride is doing at this moment, besides driving. One for the game; it starts again when he changes rides.
struct Show
{
    double act=-1.;                   // seconds since he pressed the button; below zero: nothing
    double open=0.;                   // of a trick that stays: how far, 0 to 1
    bool keeps=false;                 // and where it goes to
    int count=0;                      // how often he did it with this ride
    double lean=0.,tip=0.;            // over its wheels, + = to the right, and how fast that changes
    double boom=0.,swing=0.;          // the sail: how far out, radians, + = to the right
    double pull=1.,heel=0.;           // what the wind does: of its top speed, and how far it pushes it over
    double beat=0.,ground=0.;         // hops: how often, and how long it is down
    double height=0.;                 // of a looping above where it began
    double loop=-1.,loopZ=0.,loopV=0.;           // round, from 0 to a whole turn; the height and the speed he goes in with
    Framing beside;                              // from where he sees it
    double roll=0.;                   // metres it rolled, for what turns with that
    double aboard=0.;                 // seconds since he got in
    int mates=0;                      // how many ride along with him
    double together=0.;               // 0 to 1: they pedal along, and that is how far it has got
    int joined=0;                     // how often that began
    int ride=-1;                      // whose wagons these are
    int wagons=0;
    std::array<Wagon,MostWagons> train{};

    bool Busy() const { return act>=0.; }
    double Rush(const Model& m) const { const Row* w=Of(m); return w?(act>=0.?w->deed.rush:0.)+w->duo*together:0.; }
    double Span(const Row& w) const;                          // from the hook to the axle of who follows, at this moment
    double Part(const Row& w) const;                          // 0 to 1 through the trick
    void Board(Game& g);                                      // he got in
    void Press(Game& g);                                      // the button of the horn
    void Step(Game& g,const Control& c,double dt);            // before it moves
    void Follow(Game& g,double dt);                           // after it moved: the wagons, the lean
    void Draw(Game& g,const Row& w,double dt);                // the ray of the saucer
    void Blow(Game& g,const Row& w,double dt);                // and the wind behind the propeller; how many it has hold of: `blown`
    int blown=0;
    int drawn=0;                                              // how many things hang in it now
    int laid=0;                                               // how many came off it since he pressed
    bool Looping(Game& g,double dt);                          // IslandWing.cpp: true while the looping flies it
    bool Loop(Game& g);                                       // begins one, with any plane, if the round is free. It always ends level, as high as it began or higher
    // How the picture of it is turned on top of what the physics says, radians. lean: over its wheels; rear: about its back wheel;
    // the others about its own middle: + = to the right, nose up, and over to the right.
    struct Tilted { double lean=0.,rear=0.,yaw=0.,pitch=0.,roll=0.; };
    Tilted Turned(const Row& w) const;
};
// What comes out behind when he presses the boost, and where: fire from its own pipes and chimneys, foam, feathers. A ride without a row has no
// motor: a tail of stars follows that one. Metres in the frame of the ride; `way` is where it blows to.
enum class Blast : uint8_t { Fire, Foam, Down, Stars };
struct Jet { const char* ride; Blast sort; double at[3],way[3],size; };
const Jet* JetsOf(const char* id,int& count);          // its first row; they stand together
// How they stand behind a ride that nobody drove yet.
Wagon Straight(const Row& w,const Pose& p,int i);
// The wagons behind one of his rides as solid boxes, wherever they stand now (ducklings are too small for that). Returns how many.
struct Slab { double x=0.,y=0.,z=0.,yaw=0.,halfL=0.,halfW=0.,high=0.; };
int Behind(const Game& g,int ride,Slab (&out)[MostWagons]);

// What comes off his rides: ordinary toys, all made before he plays and used again and again. The one that is farthest from him goes first.
struct Loads
{
    std::vector<int> stock;                                   // which of Game::props
    int laid=0;                                               // how many he laid in all
    void Stock(Game& g);
    int Lay(Game& g,const Deed& d,const Pose& at,double speed,int n);       // the n-th of this time. Its number in Game::props, or -1
};
// What a tyre, a runner or a cushion does here, from what the ground gives to any tyre.
double Holds(const Row& w,double tyre,bool road,double snow,bool ice);
double Pace(const Row& w,bool road,double snow);

// ---- The pieces of its model and how each of them moves: IslandWagensParts.inl, written by Tools/wagens/build.py.
enum class Move : uint8_t { Fixed, Steer, Wheel, Spin, Drive, Sway, Act, Slide, Boom, Bob, Gas, Wind, Arm, Wagon, Clip, Grow, Fold, Bellows, Skate, Blok };          // Bellows: ring number `phase` of `rate` between the ride and what hangs behind it; amount: where that one begins, ahead of its axle
enum class Grasp : uint8_t { Wheel, Bars, Stick, Levers };
enum class Sits : uint8_t { Sits, Stands, Stand, Behind, Seat };
struct Piece
{
    const char* ride; const char* name; Move move;
    double at[3],axis[3];                             // metres from the ground between its wheels; ahead, right, up
    double amount,rate,phase;                         // radians, or metres for what shifts. Of a wheel: phase = which corner
    const char* on;                                   // the piece it hangs on, "" = the body
    bool coat,clear;                                  // wears the paint of the garage; is glass
};
struct Place { const char* ride; double x,y,z,back; bool wheel,stands; double yaw; };              // the top of his seat; back: degrees
struct Holdfast { const char* ride; Grasp kind; double x,y,z,half,tilt,ahead,out,up,elbows; };
struct Guest { const char* ride; double x,y,z,back; Sits how; double yaw; };
const Piece* PiecesOf(const char* id,int& count);     // nullptr and 0: its model is not made yet, and then it is not in the garage either
const Place* SeatFor(const char* id);
const char* Word(const char* id);                     // what the button of the horn does, in one Dutch word for the screen; "" when there is none
double Tall(const char* id);                          // metres, of its model; 0 when that is not made yet
// Where the camera behind him stands for a ride that would hide the way from him: metres behind its middle and above the ground, and how high it looks at it.
struct Lens { const char* ride; double back,up,look; double Down() const { return std::atan2(up-look,back); } double Far() const { return std::hypot(up-look,back); } };
const Lens* LensFor(const char* id);                  // nullptr: the camera makes it up from its size, as for all others
double Reach(const Model& m);                         // how long it is with everything that hangs behind it
const Holdfast* HoldFor(const char* id);
const Guest* GuestFor(const char* id,int k=0);
const Guest* DogFor(const char* id);
// What the picture of a ride knows of what it is doing. Of a ride of somebody else, or one that waits: only the first few.
struct Does
{
    double steer=0.;                                  // of the front wheels, radians, + = to the right
    double gas=0.,speed=0.,time=0.,roll=0.;           // 0 to 1; metres a second; seconds; metres it rolled
    double whirl=0.;                                  // 0 to 1: how far what turns by itself has got going
    double act=-1.;                                   // 0 to 1 through the trick, below zero = nothing
    double open=0.;                                   // of a trick that stays
    bool keeps=false;                                 // it is one of those
    double boom=0.,heel=0.;
    double fold=0.;                                  // 0 to 1: how far what stands on the ground is folded away in the air
    double beat=0.;                                   // 0 to 1 through a hop, for what squeezes
    double step=0.,push=0.;                           // of a roller skate: where in the stroke, and how wide (StrideOf)
};
// How far a piece is turned about its axis and shifted along it, and how big it is: what only comes with the trick (a parachute, an awning) grows out of nothing. spun: its own angle, kept by whoever asks, for what goes round and round.
struct Moved { double turn=0.,shift=0.,size=1.; };
Moved MovedBy(const Piece& p,const Does& d,double& spun,double dt);
}
}
