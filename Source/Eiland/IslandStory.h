#pragma once
// The story of the Golden Star. Who lives where, what they ask of him, and what he earns.
// Nothing can be lost here: no clock runs out, a goal waits until he gets there, and he can
// always wander off and come back. Everything that used to be open stays open.
// Plain arithmetic, without the renderer. Texts are ASCII: the lettering of the game has no accents.
#include "IslandAtlas.h"
#include <array>
#include <cstdint>
#include <string>

namespace island
{
enum class Who : uint8_t { None, Kees, Noor, Pim, Fenna, Pluis, Rikkie, Sanne, Flip, Count };
struct Friend { const char* name; const char* job; double x,y,yaw; };   // where they live
const Friend& FriendOf(Who who);

// What a goal asks. `a` and `b` mean something different for each of them.
enum class Do : uint8_t
{
    Talk,      // come close and listen
    Reach,     // get there; a=1: and stand still on the ground
    Board,     // sit in a ride: kind a, or the model named by `ride`
    Race,      // arena a, b laps
    Rings,     // through every ring, in order; a=1: swimming
    Gather,    // pick up everything, in any order
    Dive,      // swim down to it
    Swim,      // into the water
    Smash,     // knock over a things
    Leap,      // a jump of at least a metres
    Climb,     // fly at least a metres above the ground
    Drop,      // land there with the parachute
    Rescue,    // finish a call for service a
    Follow,    // keep up with somebody along the line
    Rocket,    // fly along to space and back
    Party,     // fireworks
    Wait,      // a seconds of looking
    OnWater,   // on the water with a car
    Drive,     // drive a train into a station
    Orbit      // fly to the space station and float out of it
};
struct Goal
{
    Do what;
    Who who;                  // who says it
    const char* say;          // spoken when it starts, or when he is close for Talk
    const char* task;         // the few words on the card
    double x=0.,y=0.,r=9.;
    int a=0,b=0;
    const char* ride=nullptr;
    std::vector<Waypoint> spots={};
};
struct Quest
{
    const char* id;
    const char* title;
    int chapter;              // 0 to 5, or -1 for a job that can be done again and again
    Who giver;
    int xp;
    bool piece;               // a piece of the Golden Star
    uint32_t needs;           // the quests that come first, one bit each
    const char* thanks;       // spoken at the end
    std::vector<Goal> goals;
};
const std::vector<Quest>& Quests();
constexpr int StoryQuests=16;         // the story itself; whatever follows are jobs
constexpr int StarPieces=6;
const char* ChapterName(int chapter);

// What he can put on. The first few are always there, the rest comes with the levels or a quest.
struct Prize { enum Sort : uint8_t { Outfit, Hat, Paint } sort; int index; const char* name; int level; int quest; };
const std::vector<Prize>& Prizes();

// What he looks like. Indexes into the lists of the dressing room.
struct Look
{
    std::string name;
    int head=0, outfit=0, hat=0, skin=1, hair=1, top=0, lower=0, shoes=0, hatTint=0;
    int grown=0;                      // 1: as big as his father (saved on a line of its own, see AIslandPilot::ProgressText)
    bool operator==(const Look&) const=default;
};

class Saga
{
public:
    int quest=-1, goal=0;             // the one he is on, or -1
    uint32_t done=0;                  // finished quests of the story
    std::array<int,32> again{};       // how often each quest was finished
    int xp=0;
    int wish=-1;                      // the quest he picked on the map, to be led to its giver
    bool guiding=true;                // the arrows on the road
    uint64_t seen=0;                  // places he has discovered: Spot::mark 0 to 63
    std::array<uint64_t,2> far{};     // and 64 to 191, kept on a line of their own
    bool Found(int mark) const { return mark>=0 && mark<192 && ((mark<64?seen:far[size_t(mark/64-1)])>>(mark%64)&1u); }
    void Find(int mark) { if(mark>=0 && mark<192) (mark<64?seen:far[size_t(mark/64-1)])|=uint64_t(1)<<(mark%64); }
    std::array<uint64_t,3> Seen() const { return {seen,far[0],far[1]}; }
    Look look;
    std::vector<uint8_t> got;         // rings and things of this goal that are done
    double clock=0.;                  // seconds since this goal began
    double along=0.;                  // how far whoever he follows has swum
    Pose leader;                      // and where that is
    int count=0;                      // things smashed, calls answered
    double party=0.;                  // seconds of fireworks left
    bool started=false;               // he has been welcomed

    // What just happened. Whoever reads them clears the list.
    struct News { enum Type : uint8_t { Say, NewGoal, Got, QuestDone, LevelUp, Piece, Found, Miss, Offer, Earned, Grid } type; int value; Who who; std::string text, key; };
    std::vector<News> news;

    // `talking`: somebody is still speaking. Story waits for the end of a sentence.
    void Step(Game& g,Contest& race,const Atlas& atlas,double dt,bool talking);
    void Start(int index,Game& g);
    void Skip(Game& g,int to);                     // straight to a later goal, for the tests
    void Stop();                                   // put it aside, nothing is lost
    // He just wants to play: no goal, no arrows, nobody who asks him something, for as long as he likes. The story waits
    // exactly where it was, also in the save, and goes on from there.
    bool resting=false;
    void Rest(bool on,Game& g);
    bool Asks() const { return quest<0 && !resting; }       // may anybody come to him with a job
    void Finish(Game& g);                          // also used by the tests
    bool Open(int index) const;                    // may begin
    bool Done(int index) const { return index<StoryQuests && (done>>index&1u); }
    int Next() const;                              // what the story would do now, or -1
    int OfferOf(Who who) const;                    // what this friend has for him, or -1
    int Stars() const;                             // pieces he has found
    const Goal* Now() const { return quest>=0?&Quests()[quest].goals[goal]:nullptr; }
    // Where the arrows lead: the goal, or the one who has something for him.
    bool Target(const Game& g,Waypoint& at,double& reach) const;
    void Earn(int points);
    static int LevelAt(int points);
    static int PointsFor(int level);
    static const char* Rank(int level);
    int Level() const { return LevelAt(xp); }
    bool Owns(const Prize& p) const;
    bool Owns(Prize::Sort sort,int index) const;
    // With a friend (IslandSamenVerhaal.h). He goes along in the mission of somebody else, also one he has not come to yet; his own waits.
    bool shared=false;                 // this mission is done with somebody
    int others=0;                      // what the others did of a goal that counts
    void Share(int index,int to,Game& g);
    void Along(int to,Game& g);        // somebody got there: he goes on to that goal
    void Take(uint32_t what,Game& g);  // rings and things somebody else has
    void Listen();                     // his friend stands beside whoever is speaking: he hears it as well
    bool Listened() const { return quest>=0 && told==goal; }
    void Unshare(Game& g);             // his own mission goes on where it was
    bool Waits() const { return own>=0; }
    // The scene a goal needs: a chest on the bottom, rings, things to collect.
    Waypoint Place(size_t i) const;
    std::string Pack() const;                      // one line for the save file
    void Unpack(const std::string& line);
private:
    void Enter(Game& g);
    void Pass(Game& g);
    void Tell(Who who,const char* text,const std::string& key);
    void Meet(const Game& g,double dt);
    void Watch(const Game& g,const Contest& race);
    int own=-1, ownGoal=0;             // his own mission, while he helps with another one
    int kept=-1, keptGoal=0;           // where the story waits while he rests from it
    int told=-1;                       // the goal whose line was already spoken
    double hold=0., near=0., greeted=0.;
    int base=0, wasStars=0, wasRaces=0, wasJumps=0, wasRings=0, wasRescues=0;
    double wasShow=0., apart=0.;
    bool chute=false, offered=false, warm=false;
    Who last=Who::None;
};
}
