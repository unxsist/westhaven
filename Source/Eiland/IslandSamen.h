#pragma once

// Playing together over the home network. This file and IslandSamen.cpp are all that the small server (Tools/samen) and the
// game have in common: what a packet looks like, the server itself (Hub), the end of the line in each game (Link), and how
// somebody who is only told of thirty times a second still moves without a jerk (Track).
//
// Every PC runs its own island, as it always did. A game tells the server where its child is and what he does; the server
// passes that on and is the one clock. Without a server nothing of this does anything.
//
// Nothing here opens a socket or knows an engine: whoever uses it hands in the packets and a way to send them, so that the
// tests can lose, delay and spoil them. Every packet is untrusted: the reader never reads past its end, every number is
// checked and clamped, and what does not add up is dropped as a whole. No names, no accounts: a child is a number, a
// colour and what he wears.
#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>
#include "IslandSamenRonde.h"

namespace island
{
namespace samen
{
constexpr uint16_t Version=6;                      // of the packets: a server and a game with another number do not mix
const char* Mark();                                // the same number in words that lie in the game, the server and the starter alike: Tools/samen/Klaarzetten.ps1 looks whether they belong together
constexpr uint16_t Port=47716;                     // UDP
constexpr int Most=8;                              // children at the same time
constexpr int Room=1200;                           // the largest packet: fits everywhere without being cut up
constexpr int Everybody=255;
constexpr int MostThings=2, MostPieces=240, MostSeats=3;
constexpr double Beat=1./30.;                      // seconds from one state to the next
constexpr double Silent=5.;                        // the server gives up on a child after this
constexpr double Thin=2.5;                         // and a game on its server after this: it plays on, and keeps looking

// A colour for each of them: on the map, over his head and on the button.
constexpr uint32_t Colours[Most]={0xff5031,0x2f8cff,0x36d06b,0xffc21a,0xb05cf0,0x19c9d8,0xff7ac0,0xff9330};

// ---------------------------------------------------------------- bytes
struct Where { uint32_t ip=0; uint16_t port=0; bool operator==(const Where&) const=default; };      // ip as a number: 192.168.0.2 is 0xc0a80002
constexpr uint32_t AllOfThem=0xffffffffu;          // as an address: everybody on the home network
bool HomeNetwork(uint32_t ip);                     // a private address, or this machine itself

// Writes into a packet, and never past its end.
struct Pen
{
    uint8_t* at; int room; int used=0; bool ok=true;
    Pen(uint8_t* into,int size) : at(into),room(size) {}
    void Byte(uint32_t v) { if(used<room) at[used++]=uint8_t(v); else ok=false; }
    void Two(uint32_t v) { Byte(v); Byte(v>>8); }
    void Three(uint32_t v) { Two(v); Byte(v>>16); }
    void Four(uint32_t v) { Two(v); Two(v>>16); }
    void Fix(double v,double step,int bytes);      // a number in steps, held within what fits; nonsense becomes zero
};
// Every packet ends in a sum of itself: one that was spoilt on the way does not count as anything (a wrong number for the island in the
// first knock kept everybody else out, and a home network does spoil one now and then).
uint32_t Sum(const uint8_t* data,int size);
void Seal(Pen& pen);
bool Whole(const uint8_t* data,int& size);         // takes the sum off
// Reads one. Past the end everything is zero and `ok` is off, for good.
struct Reader
{
    const uint8_t* at; int size; int used=0; bool ok=true;
    Reader(const uint8_t* from,int count) : at(from),size(count) {}
    uint32_t Byte() { if(used<size) return at[used++]; ok=false; return 0; }
    uint32_t Two() { const uint32_t a=Byte(); return a|Byte()<<8; }
    uint32_t Three() { const uint32_t a=Two(); return a|Byte()<<16; }
    uint32_t Four() { const uint32_t a=Two(); return a|Two()<<16; }
    double Fix(double step,int bytes);
    int Left() const { return size-used; }
};

// ---------------------------------------------------------------- what is told
struct Turn { double x=0.,y=0.,z=0.,w=1.; };       // which way something is turned
Turn Unit(Turn q);
Turn Times(const Turn& a,const Turn& b);
Turn Between(const Turn& a,const Turn& b,double part);

// What he looks like. Numbers of the wardrobe, no name.
struct Face
{
    uint8_t head=0,outfit=0,hat=0,skin=1,hair=1,top=0,lower=0,shoes=0,hatTint=0,breed=0,collar=0;
    uint8_t tall=0;                                // how much bigger than a young child, in halves of a percent: his father
    bool operator==(const Face&) const=default;
};

enum class Mode : uint8_t { Foot, Ride, Guest, Count };       // Guest: he sits in the ride of a friend
enum Flag : uint16_t { Siren=1, Brake=2, Turbo=4, Aloft=8, Swims=16, Under=32, Builds=64, Races=128, Menu=256, Lamps=512, Wet=1024,
                       Astern=2048, Hangs=4096, Hides=8192, Work=16384, Dives=32768 };
// Something loose that he is playing with: a ball.
struct Thing { uint16_t id=0; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.; Turn q; };
struct Dog { bool on=false; uint8_t doing=0; double x=0.,y=0.,z=0.,yaw=0.,speed=0.; };      // beside him, in metres

// One moment of one child, as it is drawn on his own screen.
struct State
{
    uint32_t at=0;                                 // the clock of the server, in milliseconds
    Mode mode=Mode::Foot;
    uint8_t jump=0;                                // 0 to 15, another number after every leap over the map: nothing glides from the one to the other
    uint8_t form=0;                                // of a flying car: what it is now
    bool deck=false;                               // on foot aboard the cruise ship while she sails: his place is where he would be if she lay at the quay
    uint16_t flags=0;
    double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.;       // metres, metres a second
    Turn q;
    uint8_t model=0; uint32_t paint=0;             // of his ride
    double steer=0.,gas=0.,revs=0.;                // -1 to 1, 0 to 1, 0 to 1
    uint8_t sits=0;                                // can he be seen in it: 1, with 2 at the wheel, with 4 standing up; and where, in metres from the middle of his ride
    uint8_t wear=0;                                // of his ride: 0 whole, up to 31 when it is about to go off
    double sx=0.,sy=0.,sz=0.,back=0.;              // ahead, to the right, up, and how far he leans back, in radians
    uint8_t clip=0; double frame=0.;               // the movement of his figure
    uint8_t guise=0;                               // hide and seek: he looks like a box, a bush, a barrel ... (IslandSamenPret.h)
    uint8_t host=0,seat=0;                         // of a guest: whose ride, and which place in it
    double aim=0.,lift=0.;                         // and where he points, for what he works in it: along the world, and up; radians
    uint8_t does=0;                                // which buttons he holds there, for whoever drives (Helper::Bit in IslandMaat.h)
    double lookYaw=0.,lookPitch=0.;                // where his eyes go, against his body or his ride; radians, in steps of a hundredth
    Dog dog;
    int things=0; Thing thing[MostThings];
};
void Write(Pen& pen,const State& s);
bool Read(Reader& in,State& s);                    // false: this packet is no good

// The weather and the hour that all of them share.
struct Sky { double hour=9.5; uint8_t climate=0; bool winter=false; uint8_t turn=0; };      // turn: another number when somebody asked for something else
constexpr int Climates=6;
double Pace(double hour);                          // hours a second, as in Game::Skies

// Things that must arrive, once and in order.
enum class Say : uint8_t
{
    Face, Gone, Fire, Toot, Five, Fetch, Answer, Board, Seat, Alight, Race, In, Out, Done, Put, Take, Clear, Sky, Throw, Knock,
    Play, Yes, Point,                              // a game for all of them (IslandSamenRonde.h): he asks for one, joins or not, and what he did in it
    Duo,                                           // something with two: hugging, dancing, a piggyback, a ball (k: what, m: begins, goes along, stops)
    Touch,                                         // he touched something in a house or on the ship that sounds or moves (n: which)
    Tale,                                          // the story for two (IslandSamenVerhaal.h): k quest and one more, m goal, n what is done of it, a count, b along, c what he means by it
    Alarm,                                         // a call for help that both of them have (k: how far and what for, m: which story, n: where from and to, place: who waits there, a: how far along)
    Crew,                                          // from a guest to whoever drives, or back: a door, the whistle, the siren, "you drive now"
    Show,                                          // something everybody sees at the same moment (k: what, n: its luck)
    Swap,                                          // whoever drives gives the wheel to a guest: both change at the same moment (from the server: k who drives now, m the place that `from` gets)
    Deed,                                          // something they did together for the first time: a sticker for both (k: which)
    Word,                                          // bytes of somebody else's making (IslandSamenWoord.h): k topic, m 1 the first piece, 2 the last one; a piece is at most Piece1 long
    Count
};
struct Event
{
    Say say=Say::Count;
    uint8_t from=Everybody, to=Everybody;          // `from` is filled in by the server, whatever the packet claims
    uint8_t k=0,m=0;                               // small numbers: which horn, which seat, yes or no
    uint32_t n=0;                                  // a seed, a piece, milliseconds
    double x=0.,y=0.,z=0.,yaw=0.,a=0.,b=0.,c=0.;   // a place, a way and what else it needs
    Face face;
    std::string text;                              // of a Word
};
constexpr int Piece1=96, Longest=1000;             // bytes of a Word in one event, and of a whole one
constexpr int Topics=32;
void Write(Pen& pen,const Event& e);
bool Read(Reader& in,Event& e);
int Length(const Event& e);                        // of its packet

// A race together. The server gives the moment of the green light, and everybody's place on the grid.
struct Meet
{
    uint8_t id=0,arena=0,laps=0;                   // id 0: there is none
    uint32_t green=0;                              // the clock of the server
    uint8_t in=0,said=0;                           // one bit for each child: who joins, and who has answered
    std::array<uint8_t,Most> order{};              // the slots from the front of the grid
    int count=0;
};

// ---------------------------------------------------------------- a line on which everything arrives
// The oldest of what has not been confirmed goes along in every packet, until it is.
class Outbox
{
public:
    bool Put(const Event& e,size_t most);          // false: full, whoever reads this is not listening
    void Write(Pen& pen,double now,double wait,int room);        // the count, and as many as fit
    void Arrived(uint16_t next);                   // everything before this number is there
    void Reset() { waiting.clear(); first=0; }
    size_t Size() const { return waiting.size(); }
private:
    struct Letter { Event e; double sent=-9.; };
    std::deque<Letter> waiting;
    uint16_t first=0;                              // the number of the oldest
};
struct Inbox
{
    uint16_t next=0;
    // Calls `take` for each new event. False: the packet is no good.
    bool Read(Reader& in,const std::function<void(const Event&)>& take);
};

// ---------------------------------------------------------------- how a friend moves
class Track
{
public:
    void Clear();
    void Put(const State& s,double now);           // `now`: the clock of the server at this moment, in milliseconds
    // One picture further. False: nothing is known of him yet.
    bool Step(double now,double seconds,State& out);
    double Delay() const { return delay; }         // milliseconds that he is shown late
    double Age(double now) const { return kept.empty()?1.e9:now-kept.back().at; }        // since the last word of him
    bool Leapt() const { return leapt; }           // in the last step he came from somewhere else
    int Lost() const { return guessed; }           // pictures in which he had to be guessed
private:
    std::deque<State> kept;
    double play=-1.,delay=100.,need=0.;
    double off[3]={0.,0.,0.},pull[3]={0.,0.,0.}; Turn aside;     // between what was shown and what it should have been: fades away
    void Even();
    int jump=-1,guessed=0; bool leapt=false;
    std::deque<std::pair<double,double>> late;     // when, and how old it was
    State Look(double when) const;
};

// ---------------------------------------------------------------- the server
using Post=std::function<void(const Where&,const uint8_t*,int)>;
class Hub
{
public:
    Post send;
    std::function<void(const char*)> tell;         // a line for the log: numbers of children and what happened, never an address
    bool homeOnly=true;                            // answers nobody outside the home network
    explicit Hub(uint64_t secret);
    void Hear(const Where& from,const uint8_t* data,int size,double now);      // seconds, a clock that only goes on
    void Tick(double now);
    int Count() const;
    bool Present(int slot) const { return children[size_t(slot)].on; }
    const Sky& Heaven() const { return sky; }
    const Meet& Race() const { return meet; }
    const Round& Playing() const { return referee.round; }
    size_t Pieces(int slot) const { return children[size_t(slot)].pieces.size(); }
    uint32_t Clock(double now) const { return uint32_t((now-born)*1000.); }
private:
    struct Child
    {
        bool on=false;
        Where at; uint32_t token=0,nonce=0;
        double heard=0.,next=0.;
        uint32_t echo=0; double echoAt=0.; bool echoes=false;
        Face face; State state; bool known=false;
        uint8_t fresh=0;                           // whose news he has not had yet
        Outbox out; Inbox in;
        std::vector<Event> pieces;
        int host=-1,seat=0;
        double words=0.,packets=0.,filled=0.;      // what he may still send, so that one broken PC spoils nothing
        double sights=60.,looked=0.;
    };
    std::array<Child,Most> children;
    Sky sky; Meet meet; Referee referee; uint8_t home=0;      // home: who has come in, in the race that is on
    uint32_t stamp=0;                              // of the island that is played: the first one in decides
    uint64_t salt; double born=-1.,last=-1.,hold=165.;
    uint32_t dice=88172645u;
    struct Knock { uint32_t ip=0; double left=0.,at=0.; };
    std::array<Knock,32> doors;                    // who asked lately, against floods
    double Chance();
    int Here() const { int m=0; for(int i=0;i<Most;i++) if(children[size_t(i)].on) m|=1<<i; return m; }
    uint32_t Cookie(const Where& who,uint32_t nonce) const;
    bool Patient(uint32_t ip,double now);
    void Answer(const Where& to,uint32_t nonce);
    void Refuse(const Where& to,uint32_t nonce,int why);
    void Join(const Where& from,Reader& in,double now);
    void Took(int slot,Event e,double now);
    void Shows(int slot,Reader& in,double now);
    void Pass(const Event& e,int but);             // to everybody else, or to the one it is for
    void Leave(int slot,const char* why);
    void Free(int slot);                           // out of his seat, or everybody out of his ride
    void Send(int slot,double now);
    void Starts(double now);
};

// ---------------------------------------------------------------- the end of the line in the game
class Link
{
public:
    enum class Is : uint8_t { Alone, Asking, In };
    enum class Trouble : uint8_t { None, Full, OldGame, OldServer, OtherIsland };
    Post send;
    uint32_t stamp=0;                              // what this game has: rides, places, pieces
    Face face;                                     // what he looks like now
    explicit Link(uint32_t luck=1u);

    // ---- Is there a server? It answers with who is there.
    struct Found { bool here=false,fits=false; Where at; uint8_t mask=0; std::array<Face,Most> faces; Trouble trouble=Trouble::None; double heard=-99.; } found;
    double seek=0.;                                // seconds between two calls over the home network; 0: do not call
    Where fixed;                                   // an address that somebody wrote down: it is asked as well

    void Join(const Sky& his);                     // the one press
    void Leave();
    bool Wants() const { return wants; }           // he wants to be in: a lost server is looked for until he does not
    bool In() const { return is==Is::In; }
    void Hear(const Where& from,const uint8_t* data,int size,double now);
    void Tick(double now,const State* mine);       // sends what is due; `mine` without a time
    bool Tell(const Event& e);                     // to the others
    bool Due(double now) const { return In() && now>=next; }     // does it want his state now?

    Is is=Is::Alone;
    int slot=-1;                                   // which one he is
    struct Friend { bool here=false; Face face; Track track; double since=0.; };
    std::array<Friend,Most> friends;
    int Company() const { int n=0; for(const Friend& f:friends) n+=f.here; return n; }
    std::vector<Event> news;                       // what the others said; whoever reads it empties it
    // What moves, of somebody else's making: the newest counts and what is lost is lost. Whoever reads `sights` empties it.
    struct Sight { int from=0,topic=0; uint32_t at=0; std::string text; };
    std::vector<Sight> sights;
    void Show(int topic,std::string text) { if(In() && topic>0 && topic<Topics && text.size()<=size_t(Longest)) { shows[size_t(topic)]=std::move(text); fresh|=1u<<topic; } }
    Sky sky; Meet meet; Round round;
    int visits=0;                                  // goes up each time he comes in: then he tells everything about himself again
    double Clock(double now) const { return now*1000.+offset; }  // of the server, in milliseconds
    double Trip() const { return trip; }           // there and back, milliseconds
    double Quiet(double now) const { return now-heard; }
    int dropped=0;                                 // packets that were no good
private:
    bool wants=false,timed=false;
    Sky his;
    Where server;
    uint32_t nonce,token=0,cookie=0;
    double asked=-9.,heard=-99.,next=0.,offset=0.,trip=0.,best=1.e9,bestAt=-9.,ticked=0.,tried=0.;
    Outbox out; Inbox in;
    std::array<std::string,Topics> shows; uint32_t fresh=0;
    uint32_t dice;
    uint32_t Luck();
    void Drift(double now);                        // the line is gone
};
}
}
