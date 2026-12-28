#pragma once
// Everything a story is made of (IslandRegie.h): which there are, the models, the people, the sounds and the words on the button, how a script looks, and its
// tools. Only for the files of the stories, their show and their tests.
#include "IslandRegie.h"

namespace island
{
namespace regie
{
// The stories. The number is saved and goes over the line: a new one at the end, before Count.
enum class Story : uint8_t { None, Ship, Duck, Market, Whale, Star, Parade, Secret, Thing,
    // IslandRegieMeer.cpp and IslandRegieNogMeer.cpp.
    Gnome, Bunch, Giant, Moon, Egg, Mice, Train, Fireflies, Cannon, Cloud, Ducklings, Choir, Penguins, Snails, Glutton, Soap, Post, SkyFish, Slide, Sheep, Geese, Cake,
    // IslandRegieHeld.cpp: somebody needs a hand.
    Kitten, Tram, Bridge, Elephant, Kite, Tail, Tower, Count };
constexpr int Stories=int(Story::Count);       // Secret and Thing: never begun by the director, but by whoever comes near one (IslandGeheim.h, IslandWeet.h)

// What there is to see. The model is /Game/Wonder/SM_<name> (ModelName).
enum class Model : uint8_t {
    None, Saucer, Fin, Lamp, Gear, Pilot, Moon, Beam, Smoke,
    Duck, Duckling, Rope, Grip, Jet,
    Stall, Lantern, Pole, Drum, Kettle, Popcorn, Carousel, Horse, Crate, Rocket, Windup, Pancake,
    Whale, Calf, Fluke, Ring,
    Star, Bloom, Spark, Line,
    Arch, Curtain, Float, Balloon, Flag, Trumpet, SideDrum, Carpet,
    // The secrets (IslandGeheim.cpp).
    Boulder, RockDoor, Gnome, Cap, Hedgehog, Frog, Mouse, Owl, OwlHead, Fuzzy, Crab, Genie, OilLamp, Stone, StoneSings, Phone, Receiver, Lion, LionGlad, Plinth, Step, Shrub, Stump, MouseRoom,
    LeverPost, LeverArm, GiantHand, Periscope, JackBox, JackHead, Well, Bucket, HollowTree, Eyes, ShellCross, Pit, Chest, Lid, Crown, Toadstool, Wisp,
    // What the island remembers him with (IslandWeetSpel.cpp).
    Wall, Ladder, Roller, Paint, Splat, Sheet, DollCoat, DollLegs, DollHead, DollCap, Key, Tree, Sprout, Mound, Spade, Can, TreeHouse, Lectern, TopFlag, TopCloth, Pad, Pool, Shell, Scope,
    // The later stories.
    Sleeper, Lids, Blanket, Palm, Zed, Egg, EggTop, Dragon, Wing, Loco, Wagon, Rail, Cannon, CannonCart, Pillows, CloudSad, CloudGlad, Leaf, Bow, Flowers, Feather,
    Penguin, Suitcase, BusStop, Floe, Igloo, Snail, Blower, BlowerArm, Bubble, Letterbox, Letter, Heart, Fish, GoldPot, Coin, Sheep, Fence, Goose, GooseWing, Cake, Candle, Flame, GooseSits,
    // His work as a hero.
    Beacon, Basket, Kitten, Tram, Plank, Net, Elephant, Kite, Drawing, StarLamp,
    Count };
const char* ModelName(Model m);

enum class Role : uint8_t { Child, Grown, Drummer, Clown, Self, Dog, Count };
enum class Act_ : uint8_t { Stand, Walk, Wave, Cheer, Clap, Dance, Point, Hop, Talk, Count };
enum class Hear : uint8_t { Whistle, Bang, Thud, Pop, Tone, Click, Launch, Quack, Peep, Splash, Boom, Popcorn, Fizz, Song, Blow, Giggle, Chime, Twinkle, Fanfare, Cheer, Toot, Drumroll, Confetti, Whoosh, Heave, Magic, Goodbye, Ring, Creak, Rub, Hoot, Croak, Babble, Dig, Rumble, Knock, Call, Snore, Brush, Leaves, Photo, Squeak, Honk, Munch, Growl, Burp, Bubbles, Baa, Puff, Note, Meow, Count };
enum class Loop : uint8_t { Hum, Band, Musicbox, Murmur, Shimmer, Bubble, Count };
enum class Word : uint8_t { None, Take, Give, Push, Pull, Board, Off, Join, Throw, Knock, Launch, Wind, Up, Heave, Stroke, Rub, Answer, Phone, Turn, Look, Call, Dig, Sing, Hello, Paint, Plant, Water, Shake, Climb, Slide, Read, Flag, Tickle, Pop, Toot, Five, Wake, Cheer, Pump, Blow, Count };

struct Goal { double x=0.,y=0.,close=1.3; };      // where there is something to do for him now, and how near he has to be
struct Script
{
    Story what; const char* name;
    double weight;                 // how gladly it comes
    bool pair;                     // even nicer with two
    double patience;               // seconds that it waits when nobody comes
    bool (*fits)(const Game& g,Regie& r,Act& a);
    void (*run)(Game& g,Regie& r,Act& a,double dt);          // only where it belongs: what happens next
    Can (*offer)(const Game& g,const Regie& r,const Act& a);
    void (*does)(Game& g,Regie& r,Act& a,Can c);             // he pressed the button
    void (*draw)(const Game& g,Regie& r,Act& a,Scene& s);
    int seats;
    bool (*seat)(const Game& g,const Act& a,int k,double clock,Seat& q);          // false: nobody rides now
    bool (*goal)(const Game& g,const Regie& r,const Act& a,int who,Goal& to);
};
const Script* ScriptOf(Story s); const Script* MoreOf(Story s); const Script* EvenMoreOf(Story s); const Script* HeroOf(Story s);          // the first six and what is not begun by the director; the rest of them

// The pictures he made in the sky with a star that he threw up: they stay there. Points from -1 to 1 (right, up) and which belong together.
struct SkyPicture { const char* name; struct P { double x,y; }; std::vector<P> stars; struct L { int a,b; }; std::vector<L> lines; };
const SkyPicture& SkyOf(int k);
void Heaven(int k,double x,double y,double z,double yaw,double t,double bright,Scene& s,double far=620.,double wide=120.,double high=.52);

// His star on the clouds: somebody needs him there (IslandRegieHeld.cpp).
void Beacon(const Game& g,Scene& s,double x,double y,double z,double now,double bright);
bool Heroic(Story s);

// ---- Tools for a script.
// What somebody wears, as a colour that only the screen knows: 0 his skin, 1 his hair, 2 his coat, 3 his trousers, 4 his cap.
constexpr uint32_t Wears(int part,int who) { return 0x01000000u|uint32_t(part&7)<<8|uint32_t(who&255); }
constexpr double Pi=3.14159265358979323846;
inline double Clamp01(double t) { return t<0.?0.:t>1.?1.:t; }
inline double Soft(double t) { t=Clamp01(t); return t*t*(3.-2.*t); }
double Spring(double t);                                    // 0 to 1 with a jump past it, as in a cartoon
double Bounce(double t);                                    // falls from 1 to 0 and bounces twice
double Angle(double a);                                     // between -pi and pi
bool Dry(double x,double y,double* z=nullptr);
bool Sees(const Game& g,double x,double y,double z);         // nothing big between him and that point
bool OnWay(const Game& g,double x,double y,double radius);   // a road or a street
bool Flat(const Game& g,double x,double y,double radius,double bend,double& z);          // free and dry and level ground
bool Roomy(const Game& g,double x,double y,double radius);    // nobody stands there
struct Range { double near,far; };
Range Reach(const Game& g,const Regie& r);                   // how far away something should begin: the faster he goes, the further
// Tries places at the edge of his picture until `good` likes one.
template<class F> bool Seek(const Game& g,Regie& r,double near,double far,int tries,F&& good);
bool Walks(const Game& g,double x0,double y0,double x1,double y1);        // can he walk there straight on?
bool Comes(const Game& g,double x0,double y0,double x1,double y1,double close,V* by=nullptr);      // so near to it, straight on or round one corner; `by`: where to first
V Hands(const Game& g,int who,double bob=0.);                // where somebody holds what he carries: over his head, or on the roof of his car
bool Aboard(Regie& r,Act& a,const Game& g,double x,double y,double wait,bool& left);        // while people get on: true when it may go; `left`: nobody wants to
struct Cove { double cx=0.,cy=0.,round=0.,sx=0.,sy=0.,out=0.; };      // a round of open water, and the beach before it: `out` is the way from the beach to the water
bool Bay(const Game& g,Regie& r,double round,double deep,Cove& c);

// The secrets, one script for all kinds (IslandGeheimSpel.cpp). Its phases: what each kind makes of it, then Shown (the joke; now he has found it) and After (how it stays).
namespace secret
{
constexpr int Trip=2,Shown=13,After=14,Feast=1000;                   // seed: the number of the secret plus one, or Feast plus the chain
void Run(Game& g,Regie& r,Act& a,double dt); Can Offer(const Game& g,const Regie& r,const Act& a); void Does(Game& g,Regie& r,Act& a,Can c);
bool Wants(const Game& g,const Regie& r,const Act& a,int who,Goal& to);
void Show(const Game& g,Regie& r,int k,Act* a,bool found,Scene& s);              // secret k as it is now: awake (a) or not
int Dials(const Regie& r,int k);                                                // telephone box k: which one he comes out of (-1: none)
void Party(const Game& g,Regie& r,int chain,Act* a,Scene& s);                    // the feast of a chain that is whole
Prop& Gnome(Scene& s,double x,double y,double z,double yaw,double size,uint32_t coat,uint32_t cap,double up=0.,double nod=0.);
}
}

enum class Regie::Gift : uint8_t { Saucer, Duckpond, Lampion, Shell, Stars, Giant, Gnome, Bunch, Slipper, Moon, Dragon, Mice, Train, Fireflies, Cannon, Cloud, Ducklings, Choir, Penguins, Snail, Glutton, Bubbles, Post, Fish, Rainbow, Sheep, Geese, Cake, Hero, Count };

// ---- Templates.
namespace regie
{
template<class F> bool Seek(const Game& g,Regie& r,double near,double far,int tries,F&& good)
{
    const Body me=Who(g,Me(g)); const double eye=r.look<1.e8?r.look:me.yaw;
    for(int k=0;k<tries;k++) {
        // First where the edge of the picture is, on either side; then a little nearer to the middle.
        const double side=r.Luck()<.5?-1.:1.,off=.30-.16*double(k)/tries+.15*r.Luck(), far1=near+(far-near)*r.Luck(), a=eye+side*off;
        const double x=me.x+far1*std::cos(a),y=me.y+far1*std::sin(a);
        if(good(x,y,a)) return true;
    }
    return false;
}
}
}
