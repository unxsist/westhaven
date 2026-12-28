#pragma once
// The black box (round eight). Engine free: it looks at every picture of a play session and remembers where something went wrong, so that nobody has to guess
// afterwards. One small text file for every session of every player, Saved/Doos/<when>_speler<n>.txt, and the last forty stay. No names in it, nothing leaves the PC.
//
//   vast    he wanted to move and stood still: where, in what, how long, and how he got out (by himself, R, got out, map, gave up)
//   stil    he stayed at one place for more than fifteen seconds while the game went on: he looks, talks, or does not know what to do
//   weg     left the road with speed: the slips (back within ten seconds) by place, the rest only in seconds
//   terug   R; vanzelf: the game itself put him somewhere else; klem: lifted out of a spot where nothing moved any more
//   klap    a hard bang (more than 8 m/s gone at once); knal: his ride blew up
//   duw     the camera pressed close to him for more than a second; ruk: it swung round without his hand (degrees); schuif: it jumped (metres). hoe=na-...: within a second after that screen
//   traag   pictures slower than 25 ms: for every minute how many, and the ten worst with their place
//   kaart   the graphics card was full: how many MB too little at the worst, for how many seconds, and when it was first
//   scherm  which screen how long, and the press that shut it; druk: the pictures he pressed; leeg: presses beside every picture
//   dood    presses in the game that did nothing
//   landing how fast it came down, and the ones that nearly came down and went up again
//   rit     which ride how long and how far; vak: where he was, by squares of 100 metres
//
// Tools/doos.py makes one page of it. See() costs far less than a microsecond (Tests/Doos.cpp measures it); the text is made and written beside the game.
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace island::spelers { struct Disk; }
namespace island::doos
{
constexpr int Keep=40;                       // files
constexpr double Slow=.025, Hole=3.;         // seconds: a slow picture; longer than Hole is no picture but a PC that slept, or another window
constexpr double Short=3.;                   // a screen that is shut again within this: probably opened by accident

enum class Screen : uint8_t { Play, Pause, Places, Garage, Map, Dress, Together, Players, Film, Title, Toybox, Pencil, Wheel, Father, Count };
extern const char* const ScreenName[int(Screen::Count)];
enum class On : uint8_t { Foot, Wheels, Water, Air };

// One picture, as the pilot sees it (IslandDoosSpel.cpp).
struct Seen
{
    double real=0.;                          // seconds since the one before, by the clock on the wall
    Screen screen=Screen::Play;
    int ride=0; On on=On::Foot;              // the number of his ride (0: on foot)
    double x=0.,y=0.,z=0.,speed=0.,sinks=0.,high=0.;         // sinks: metres a second down; high: above what is below him
    double wants=0.;                         // how hard he asks to move, 0 to 1
    bool held=false;                         // something carries or keeps him: standing still is not being stuck
    bool aloft=false, reset=false, moved=false;              // moved: the game or the map set him down somewhere in this picture
    int blasts=0,nets=0;
    // the camera
    double ex=0.,ey=0.,ez=0.,yaw=0.,pitch=0.,hand=0.,arm=1.; // hand: how far he turned it himself in this picture; arm: how much of its way back it gets
    double over=0.;                          // MB that do not fit on the graphics card
    bool cut=false,own=false;                // a new picture on purpose; own: through his own eyes or from his own seat
};

// What happened at one place, once or more often.
struct Place { float x=0.f,y=0.f; int n=0; float sum=0.f,most=0.f,at=0.f; int ride=0; std::string how; };
class Places
{
public:
    Places(double near_,size_t many): near2(near_*near_),most(many) {}
    Place& Add(double x,double y,double size,double at,int ride,const std::string& how=std::string());
    int n=0; double sum=0.;                  // all of them, also those that are not in the list any more
    std::vector<Place> all;
private:
    double near2; size_t most;
};

// For the button robot (IslandHandTest.cpp, -HandDeel=beeld): pictures in which the camera went further than he can have asked for, counted since it was put at 0.
extern int Jumps;

struct Box
{
    // Who and when: never a name.
    int player=0; std::string side,begun,stamp;
    std::function<bool(double,double)> road; // is this a road? Asked four times a second, only on wheels

    void See(const Seen& now);
    // He pressed something. In a screen: a picture (or a key) that may shut it. In the game: `asks` 0 nothing, 1 it should open or shut a screen, 2 it should do something
    // here (`Did` says that it did); when nothing comes of it within half a second it was a press for nothing.
    void Press(const std::string& what,int asks=0);
    void Missed();                           // a click beside every picture
    void Did() { did=clock; }

    double Seconds() const { return clock; }
    double Played() const { return inPlay; }
    const Seen& Now() const { return was; }
    // The whole file. `ride`: what a ride is called; `place`: the name of the nearest place on the map.
    std::string Text(const std::function<std::string(int)>& ride,const std::function<std::string(double,double)>& place) const;

    // ---- What it remembers
    struct Shown { float at=0.f,took=0.f; Screen what=Screen::Play; std::string shut; };
    struct Total { int n=0,brief=0; double sum=0.; };
    struct Late { float at=0.f,ms=0.f,x=0.f,y=0.f,since=0.f; Screen screen=Screen::Play; int ride=0; };       // since: seconds after the last screen, jump or ride
    struct Ride { int id=0,times=0; double time=0.,way=0.; };
    struct Down { float at=0.f,x=0.f,y=0.f,sinks=0.f,speed=0.f; int ride=0; char how='z'; };          // z gentle, h hard, k with a bang, d nearly and up again
    struct Count_ { std::string what; Screen screen=Screen::Play; int n=0; };
    Places stuck{12.,24},slip{25.,16},back{30.,16},self{30.,10},net{12.,10},bang{15.,20},blast{30.,10},push{12.,14},jerk{12.,12},shift{12.,12},dead{12.,20},rest{12.,14};
    std::vector<Shown> shown; std::array<Total,size_t(Screen::Count)> total{}; std::array<int,size_t(Screen::Count)> missed{};
    std::vector<Late> late; std::vector<uint16_t> lateIn; int lates=0; long long pictures=0; double holes=0.,off=0.,onRoad=0.; double fullMost=0.,fullFor=0.,fullAt=0.;
    std::vector<Ride> rides; std::vector<Down> down; std::vector<Count_> pressed; std::unordered_map<int32_t,float> grid;

private:
    void Shut(Screen next);
    void Free(const char* how);
    void Eased();
    double clock=0.,inPlay=0.,asked=0.,mapped=0.,calm=0.,did=-9.;           // calm: seconds since a screen, a jump or another ride
    bool any=false; Seen was;
    Screen open=Screen::Play; double opened=0.; std::string last; double lastAt=-9.; long long lastPicture=-9;
    // stuck
    double sx=0.,sy=0.,sz=0.,still=0.,idle=0.; bool fast=false; double stuckAt=0.; int stuckRide=0;
    double restX=0.,restY=0.,restZ=0.,rests=0.; int restRide=0;
    // the road
    int road_=-1; double away=0.,leftAt=0.,leftX=0.,leftY=0.; bool left=false;
    double peak=0.,cool=0.,settled=0.,pressedFor=0.,pressX=0.,pressY=0.,jerkCool=0.;
    // coming down
    bool low=false; double lowX=0.,lowY=0.,lowZ=0.,sunk=0.,hopped=-9.; int lastBlast=0;
    struct Wait { std::string what; double at=0.; int asks=0,ride=0; Screen screen=Screen::Play; bool on=false; } wait;
};

// Puts it away. False: the disk does not take it (and then nothing is lost but this). Only throws away what it wrote itself, and never the file `name`.
bool Write(spelers::Disk& disk,const std::string& folder,const std::string& name,const std::string& text);
}
