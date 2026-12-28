#pragma once
// The hidden director. He sees where the children are, what they did in the last ten minutes and what they have never seen, and now and then he
// lets ONE thing begin within their sight: a little ship that fell out of the sky, a giant duck adrift. A story without words that starts by itself,
// waits for them, ends well and may be ignored. Nothing is counted, nothing runs out, and it is never the same one twice in an evening.
//
// A story is a script (regie::Script, IslandRegieEerst.cpp and further) and a few models. The script fills a list of things and people out of the
// state and the clock; IslandRegieShow.cpp draws any such list. Plain arithmetic, no engine: Tests/Verrassing.cpp plays all of them.
//
// For two: a story belongs to the game it began in (the owner). He decides what happens next and shows its state to the others (Topic::Wonder);
// what somebody does in it (a deed, a thing in his hands, a push, a seat) he shows himself, over and over, so nothing is ever lost on the way.
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Regie;
struct Geheim;          // the secrets and the little drawn book (IslandGeheim.h)
struct Morgen;          // "tot morgen", when he stops (IslandMorgen.h)
struct Weet;            // what the island remembers of him (IslandWeet.h)

namespace regie
{
constexpr int Most=8, Items=6, Deeds=24, Numbers=10;
struct V { double x=0.,y=0.,z=0.; };
// What these are is written in IslandRegieSpul.h, together with all that a script needs: the rest of the island does not have to know, and is not
// compiled again for every new story, model or sound.
enum class Story : uint8_t; enum class Model : uint8_t; enum class Role : uint8_t; enum class Act_ : uint8_t; enum class Hear : uint8_t; enum class Loop : uint8_t; enum class Word : uint8_t;

// A thing on the stage. `round` and `tall`: how thick it is for whoever walks against it (0: air). `glow` 0 to 1: how much light it gives.
struct Prop { Model what{}; double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,size=1.,squash=1.,glow=0.; uint32_t tint=0xffffffu; double round=0.,tall=0.; double wide=1.; };
// Somebody on the stage. Self: himself (or the friend in slot `nth`) as tall as a house.
struct Actor { Role who{}; int nth=0; double x=0.,y=0.,z=0.,yaw=0.; Act_ does{}; double size=1.; bool stone=false; };
struct Glim { double x=0.,y=0.,z=0.; float r=1.f,g=1.f,b=1.f,power=1.f,reach=12.f; };
// What sounds for a moment, with its puff; and what goes on sounding for as long as it is in the list.
struct Moment { Hear what{}; V at; double size=1.; int n=0; };
struct Hum { Loop what{}; V at; double gain=1.,rate=1.; };
// A picture of him on a wall, 4.4 by 3 metres: how far it is painted, and which of his deeds it shows (0: the picture that hung there before he came).
struct Mural { int wall=0; V at; double yaw=0.,done=1.; int deed=0,under=0; };

struct Scene
{
    std::vector<Prop> props; std::vector<Actor> actors; std::vector<Glim> glims; std::vector<Hum> hums; std::vector<Mural> murals; std::vector<V> calls;      // calls: what asks for a hero; his net and his rope find it by themselves
    void Clear() { props.clear(); actors.clear(); glims.clear(); hums.clear(); murals.clear(); calls.clear(); }
    Prop& Put(Model what,double x,double y,double z,double yaw=0.,double size=1.) { Prop p; p.what=what; p.x=x; p.y=y; p.z=z; p.yaw=yaw; p.size=size; props.push_back(p); return props.back(); }
    Actor& Who(Role who,int nth,double x,double y,double z,double yaw,Act_ does) { actors.push_back({who,nth,x,y,z,yaw,does,1.}); return actors.back(); }
    void Light(double x,double y,double z,uint32_t rgb,double power,double reach) { glims.push_back({x,y,z,float(rgb>>16&255u)/255.f,float(rgb>>8&255u)/255.f,float(rgb&255u)/255.f,float(power),float(reach)}); }
};

// The state of one story. The first part is the same on every screen, the second is only here.
struct Act
{
    Story what{}; int id=0,owner=-1;
    double x=0.,y=0.,z=0.,yaw=0.; uint32_t seed=1u;
    int phase=0; double since=0.,began=0.;                       // on the clock they share
    uint32_t done=0u; std::array<double,size_t(Deeds)> when{};   // what they did, one bit each, and since when
    int items=0; std::array<V,size_t(Items)> item{}; std::array<int,size_t(Items)> holder{-1,-1,-1,-1,-1,-1};      // things that can be carried
    int beats=0,beater=-1; double beaten=-99.;                   // pushes, pulls and knocks: how many, whose the last was and when
    std::array<double,size_t(Numbers)> v{};                      // free numbers of the script

    int struck=0;                                                // which thing the last one was for (a stall, a drum)
    std::array<uint32_t,16> said{}; double entered=-1.e9; int heard=0,rung=0; double boards=-1.; double lonely=0.; double missed=0.; bool close=false;
    bool On() const { return what!=Story{}; }
    bool Has(int k) const { return done>>k&1u; }
    int Count(int from,int to) const { int n=0; for(int k=from;k<to;k++) n+=int(done>>k&1u); return n; }
    double Luck(int k) const { uint32_t s=seed*2654435761u+uint32_t(k)*40503u; s^=s>>15; s*=2246822519u; s^=s>>13; s*=3266489917u; s^=s>>16; return double(s>>8)/16777216.; }      // the same dice on every screen
};

// What the button does for him here, with its picture on the button.
struct Can { Word word{}; int n=0; };
struct Seat { V at,ahead{1.,0.,0.},up{0.,0.,1.}; V look; double share=0.,back=7.,rise=2.6; };      // `look` and `share`: what is worth seeing from there; back and rise: how far the picture stays behind him

// Somebody who plays along: himself or a friend.
struct Body { bool here=false,rides=false,swims=false,flies=false; double x=0.,y=0.,z=0.,yaw=0.,speed=0.,high=1.3,length=.5; };
Body Who(const Game& g,int slot);
int Me(const Game& g);

}

// The picture while a story carries him: calmly behind him, with an eye for what there is to see.
struct RegieView
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,fov=72.;
    void Step(const Game& g,const Regie& r,double dx,double dy,double dt,bool fresh);
private:
    double lookX=0.,lookY=0.,still=9.,way=0.,tip=0.,back=7.,rise=2.6,share=0.; double px=0.,py=0.,pz=0.,wasZ=0.,climb=0.;
};

struct Regie
{
    using Story=regie::Story;
    // ---- Told by the game: whether he leads at all (tests that count something else want a quiet island), whether he is busy with something only
    // the screen knows of (a menu, a mission), where his camera looks, and which day it is.
    bool leads=false,busy=false; double look=1.e9; int today=0; regie::V lens; bool sees=false;          // sees: `lens` is where his camera is
    regie::V Lens(const Game& g) const;                          // that, or about there when nobody told
    double hereX=1.e9,hereY=0.; bool leapt=false;                // he is somewhere else all at once: over the map, or home

    double clock=0.,step=1./60.,rest=230.,free=0.,dice_=0.,asked=0.; int happened=0,ids=0,self=0; uint32_t dice=9u;      // asked: so many seconds he waits for work as a hero yet, since he lit his star himself
    // Two lanes: the story he leads, and the secret that is awake near him (IslandGeheim.cpp). An owner is a slot, or a slot + Most for the second lane.
    regie::Act mine,nook; std::array<regie::Act,size_t(regie::Most)> theirs,nooks;
    bool Own(const regie::Act& a) const { return a.owner>=0 && a.owner%regie::Most==self; }
    // What he does himself in somebody's story.
    struct Part { int owner=-1,id=0; uint32_t bits=0u; int hold=-1,taps=0,on=0,seat=-1; bool crown=false; int dolls=0,balloons=0,flags=0; regie::V flag; double gaze=1.e9; };          // taps: how often he pushed or pulled, `on`: what
    Part part; std::array<Part,size_t(regie::Most)> parts; std::array<int,size_t(regie::Most)> tapped{},tapped2{};

    regie::Scene scene; std::vector<regie::Moment> moments;
    regie::Can can; int canOf=-1;                                // what E does now, and in whose story

    // What they did in the last ten minutes: seconds that count for less as they are longer ago.
    struct Lately { double foot=0.,car=0.,boat=0.,air=0.,swim=0.,proud=0.,together=0.; int stars=0,goals=0; } lately;
    double pace=0.,met=0.;                                       // how fast he goes, evened out; seconds that he is with somebody
    bool Together() const { return met>3.; }

    // ---- What stays: how often he saw each, which came today, and what it brought home (Gift).
    enum class Gift : uint8_t;
    std::array<uint8_t,64> seen{}; uint64_t tonight=0u; int day=0; uint64_t gifts=0u; std::vector<uint8_t> sky; bool changed=false;
    bool Has(Gift k) const { return gifts>>int(k)&1u; }
    void Give(Gift k);                                           // brought home: the island remembers it (IslandWeet.h)
    std::string Save() const; void Load(const std::string& words);

    std::shared_ptr<Geheim> geheim; std::shared_ptr<Weet> weet; std::shared_ptr<Morgen> morgen;
    // ---- The step, and what the island asks of it.
    void Step(Game& g,Control& c,double dt);
    void Beat(Game& g,const Control& c,double dt);               // inside a step: who is carried goes along
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;
    bool Busy() const { return part.seat>=0 || peeping; }
    bool peeping=false; regie::V peepAt,peepTo; double peepFov=50.;      // he looks in at a little window: from where, and at what
    double aboard=0.,snapAt=-1.; int rides=0,snapped=-1,rode=-1; regie::Seat seat;
    void Drop(Game& g);
    void Off() { part.seat=-1; peeping=false; }
    void Restart();
    bool Calm(const Game& g) const;                              // he could use a surprise: he is in the middle of nothing

    // ---- For the scripts.
    double Luck() { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }
    void Say(regie::Hear what,double x,double y,double z,double size=1.,int n=0) { if(moments.size()<64) moments.push_back({what,{x,y,z},size,n}); }
    double T(const regie::Act& a) const { return clock-a.since; }
    void Goes(regie::Act& a,int phase) { a.phase=phase; a.since=clock; a.lonely=0.; }
    void Ends(regie::Act& a);                                    // over: away with it
    bool Cue(regie::Act& a,int key,double at);                   // once in this phase, when its clock passes `at`; whoever comes later does not hear it any more
    void Deed(const Game& g,regie::Act& a,int bit);              // he did it
    void Grab(const Game& g,regie::Act& a,int item);
    void LetGo() { part.hold=-1; }
    void Tap(const Game& g,regie::Act& a,int on=0);
    bool Fresh(regie::Act& a,int bit);                           // somebody did this just now: true once on every screen
    bool Beaten(regie::Act& a);                                  // and the same for a push
    struct Track { double x=0.,y=0.,z=0.,when=0.; }; std::vector<Track> track;          // where the light of the star went by; every screen its own
    bool Board(Game& g,regie::Act& a);
    int Holds(const Game& g,const regie::Act& a) const;          // which thing of this story he carries, or -1
    int Rider(const regie::Act& a,int k) const;                  // who sits on that place, or -1
    int Riders(const regie::Act& a) const;
    double Nearest(const Game& g,double x,double y,int* who=nullptr) const;       // the nearest player on land, water or in the air
    regie::Act* ActOf(int owner);
    const regie::Act* ActOf(int owner) const { return const_cast<Regie*>(this)->ActOf(owner); }
    bool Begin(Game& g,Story s);                                 // for the pictures and the tests: this one, now, if it fits here
    double Forced=-1.;                                           // for the pictures: so many seconds into it

private:
    double told=0.,think=0.; int phase_=-1; uint32_t done_=0u; std::vector<int> order; bool wasOn=false,hero=false;
    double hx=0.,hy=0.,hr=0.;                                    // a circle round everything solid
    void Clockwork(Game& g,double dt); void Watch(Game& g,double dt); void Listen(Game& g); void Tell(Game& g); void Direct(Game& g,double dt); void Owner(Game& g,double dt); void Gather(Game& g,regie::Act& a,std::array<int,size_t(regie::Most)>& last,double dt);
    void Start(Game& g,regie::Act&& a);
    friend struct Geheim; friend struct Weet;
};

}
