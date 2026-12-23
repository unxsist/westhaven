#pragma once
// The mixer. Everything he hears is added up here, 48 000 times a second, on the thread of the sound card and not on
// that of the game: a picture that comes late no longer tears a hole in the sound. No engine types: Tests/Klank.cpp
// plays it without a renderer, records it and measures it.
//
// The game only sends orders (a loop louder, a bang on the left, the revs of the engine) through a queue without locks.
// Every change is smoothed here, so an order may come at any moment without a click.
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace klank
{
constexpr int Rate=48000, Block=64;                   // a block is 1.3 ms: orders are looked at in between
constexpr int Voices=56, Slots=1536, Motors=3, Lines=8;

// A recording, one channel, 16 bit. The memory belongs to whoever loaded it and stays where it is.
struct Wave { const int16_t* data=nullptr; int frames=0; float rate=24000.f; };

// A file as Tools/klank writes it: plain wav, 16 bit, one or two channels, any rate, and for an engine a list of its layers.
struct Tune { std::vector<int16_t> data; int channels=1; float rate=24000.f; std::vector<struct Layer> layers; };
bool Read(const uint8_t* bytes,size_t size,Tune& into);

// The voice of an engine: the same engine recorded (or built) at several speeds, pulling and coasting. Every layer is a
// whole number of cycles long and begins at the same moment of the cycle, so two layers can be mixed without beating.
struct Layer { float rpm=1000.f, cycles=1.f; int start=0, frames=0; bool pull=true; };
struct Engine { Wave wave; std::vector<Layer> pull, coast; };          // both sorted by rpm

enum class Bus : uint8_t { Near, World, Screen };     // his own things; the world round him (walls and water muffle it); the buttons
enum class Do : uint8_t { Shot, Loop, Motor, Pops, Place, Speak, Quiet, Music, Organ, Volume, Clear };

struct Order
{
    Do what=Do::Clear;
    Bus bus=Bus::Near;
    uint8_t more=0;                                   // a loop: 1 wanders through its recording, so that it never repeats
    uint16_t slot=0;                                  // which loop, motor or deck
    int id=-1;                                        // which recording or engine
    const int16_t* data=nullptr; int frames=0;        // speech and music bring their own
    std::array<float,12> v{};
};

// How the place he is in answers. Everything glides from one place to the next in half a second.
struct Room
{
    float wet=0.f, seconds=.5f, dull=5000.f;          // the tail: how much, how long, and above which tone it dies sooner
    float slap=0.f, slapTime=.05f;                    // walls close by: a few hard answers, and how far off they are
    float echo=0.f, echoTime=.9f;                     // one far answer: a mountain, a stand
    float nearCut=20000.f, worldCut=20000.f;          // what comes through: a roof, glass, water
    float nearGain=1.f, worldGain=1.f;
};

// What an engine does now.
struct Rev
{
    int engine=-1;
    float gain=0.f, rpm=800.f, load=0.f, pan=0.f, cut=20000.f, send=.25f;
    float turbo=0.f, turboHz=6000.f;                  // the whistle of a compressor
    float whine=0.f, whineHz=400.f;                   // gears, an electric motor, a turbine
    float breath=0.f;                                 // air through the intake, beating with the cylinders
};

class Mixer
{
public:
    Mixer();
    // Before the sound starts, and never again after.
    int AddWave(const Wave& wave) { waves.push_back(wave); return int(waves.size())-1; }
    int AddEngine(Engine engine);
    void SetPops(std::vector<int> ids) { pops=std::move(ids); }        // the crackle of an exhaust
    size_t WaveCount() const { return waves.size(); }
    const Wave& WaveAt(int id) const { return waves[size_t(id)]; }
    const std::vector<Engine>& Engines() const { return engines; }

    // From the game. False when the queue is full (nobody is listening): then the order is dropped.
    bool Send(const Order& order);
    bool Shot(int wave,float gain,float rate,float pan,Bus bus,float cut=20000.f,float send=.12f,float delay=0.f,float thump=0.f);
    bool Loop(int slot,int wave,float gain,float rate,float pan,Bus bus,float cut=20000.f,float send=.1f,bool wander=false);
    bool Motor(int which,const Rev& rev);
    bool Pops(int which,float perSecond,float seconds,float gain);
    bool Place(const Room& room);
    // Two games beside each other on one pair of speakers: -1 the left one, 1 the right one, 0 alone. The right one gives up the whole world round him,
    // and only what belongs to himself is left, a little softer; both lean to their own side.
    void Half(int which);
    bool Volume(float ofMusic,float ofGame);          // the game itself is silent in a menu, and goes on where it was

    // From the thread of the sound: `count` moments, left and right by turns, between -1 and 1.
    // `stems`, when given, gets three tracks: her voice alone, the rest left, the rest right.
    void Render(float* out,int count,float* stems=nullptr);

    // What the game may know about it.
    std::atomic<uint32_t> spoken{0};                  // the number of the last line that has ended
    std::atomic<int> deckAt[2];                       // where each piece of music is, in its own frames
    std::atomic<float> cost{0.f};                     // part of the time that mixing takes: .01 is one hundredth of a core
    std::atomic<int> busyVoices{0};
    // No more reading of anybody's memory after this.
    void Close();

private:
    struct Voice { int wave=-1; double at=0.; float step=1.f, gain=0.f, left=0.f, right=0.f, cut=1.f, send=0.f, low[2]={0.f,0.f}, thump=0.f, far=0.f; int wait=0, lag[2]={0,0}, age=0; Bus bus=Bus::Near; };
    struct Head { double at=0.; };
    struct Hold { int wave=-1; Head heads[2]; float turn=1.f; int live=0, stay=0; float gain=0.f, aim=0.f, rate=1.f, rateAim=1.f, pan=0.f, panAim=0.f, cut=1.f, cutAim=1.f, send=0.f, low[2]={0.f,0.f}; bool wander=false; Bus bus=Bus::Near; };
    struct Running { Rev now, aim; double cycle=0.; double whistle=0., mesh=0.; float low[2]={0.f,0.f}, air=0.f, airLow=0.f, wander=0.f, wanderAim=0.f; float popRate=0.f, popLeft=0.f, popFade=0.f, popGain=0.f; int engine=-1; float fade=0.f; };
    struct Deck { const int16_t* data=nullptr; int frames=0, channels=2; float step=.5f; double at=0.; float level=0.f, aim=0.f; };

    void Take(const Order& order);
    void OneBlock(float* out,int count,float* stems);
    void Shots(int count); void Loops(int count); void Engines(int count); void Answer(int count);
    float Luck() { seed=seed*1664525u+1013904223u; return float(seed>>8)*(1.f/16777216.f); }
    float Hiss() { seed=seed*1664525u+1013904223u; return float(int32_t(seed))*(1.f/2147483648.f); }
    float* Of(Bus bus,int side) { return buses[size_t(bus)*2+size_t(side)].data(); }

    std::vector<Wave> waves;
    std::vector<Engine> engines;
    std::vector<int> pops;
    std::array<Voice,Voices> shots;
    std::array<Hold,Slots> holds;
    std::vector<int> active;                          // which of the loops are heard
    std::array<Running,Motors> motors;
    Deck decks[2], organ;
    // Speech.
    const int16_t* line=nullptr; int lineFrames=0; double lineAt=0.; float lineStep=.5f, lineGain=0.f; bool lineCut=false; uint32_t lineTag=0;
    float duck=0.f, music=.28f, musicAim=.28f, lean=0.f, leanAim=0.f, own=1.f, ownAim=1.f, theirs=1.f, theirsAim=1.f, hear=1.f, hearAim=1.f, rest=0.f, roomGain=1.f, thump=0.f;

    std::array<std::array<float,Block>,6> buses;
    std::array<float,Block> send, wetL, wetR;
    // The room.
    Room here, there;
    std::array<std::vector<float>,Lines> tank; std::array<int,Lines> tankAt{}; std::array<float,Lines> tankLow{};
    std::vector<float> early; int earlyAt=0;
    std::array<std::vector<float>,2> pass; int passAt[2]={0,0};
    float cuts[2][2][2]={};                           // the two filters in a row of the near and the world bus, left and right
    float dc[2]={0.f,0.f}, dcIn[2]={0.f,0.f};
    // The last guard: it looks two milliseconds ahead and turns down before a peak, without a crack.
    std::array<std::array<float,128>,2> ahead{}; int aheadAt=0; float guard=1.f, guardAim=1.f; int guardHold=0;

    int half=0; float lastMusic=.28f, lastGame=1.f;    // as the game set them
    // The queue: one writer, one reader.
    static constexpr uint32_t Room4=4096;
    std::unique_ptr<Order[]> queue;
    std::atomic<uint32_t> wrote{0}, read{0};
    std::atomic<bool> open{true}, inside{false};
    uint32_t seed=20261222u;
};
}
