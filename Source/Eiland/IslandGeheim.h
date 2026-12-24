#pragma once
// The secrets of the island: a little round door in a rock where somebody knocks back, a lamp to rub, stones that sing, a telephone box that rings, a
// lion that wants to look at his friend, footprints that go somewhere, a mouse hole with light, a lever nobody explains, a well that answers, an owl who
// only comes out when he stands still, a cross of shells in the sand, a pointed hat without anybody under it. What opens stays open. Most have to do
// with another one: whoever finds one is shown the way to the next by a will-o'-the-wisp, and where six belong together there is a feast at night.
// Nothing says how many there are or what is missing: there is a little book, and what he found is drawn in it.
//
// They stand on the stage of the director (IslandRegie.h) in a lane of their own: one that is awake is an Act of the story Secret with its number as seed,
// so it works for two as every story does. Where they lie follows from the land itself (a chain round a place, a rule for each kind), and is the same on
// every machine. Plain arithmetic, no engine: Tests/Geheim.cpp finds and plays every one of them.
#include "IslandRegie.h"
#include <memory>

namespace island
{
struct Geheim
{
    enum class Kind : uint8_t { Door, Lamp, Stones, Phone, Statue, Tracks, Mouse, Lever, Well, Owl, Digs, Hat, Count };
    static constexpr int Kinds=int(Kind::Count), Chain=6;
    struct Spot
    {
        Kind kind{}; int chain=0,nth=0,like=0;                   // like: which of its jokes it tells
        double x=0.,y=0.,z=0.,yaw=0.; bool tried=false,here=false;
        std::vector<regie::V> way;                               // what else lies there: the stones, the footprints, the friend, whose hat it is
    };
    std::vector<Spot> spots; size_t placed=0;
    static int Chains();
    static const char* ChainName(int chain);
    static const char* KindName(Kind k);

    // ---- What stays: which he found, and which feasts there were.
    std::array<uint64_t,2> found{}; uint32_t feasts=0u; bool changed=false;
    bool Found(int k) const { return k>=0 && k<128 && (found[size_t(k/64)]>>(k%64)&1u); }
    int Finds() const;
    bool Whole(int chain) const;                                 // all that lie there: then there is a feast at night
    std::string Save() const; void Load(const std::string& words);

    // ---- The little book: the page that is open (one for each chain), which drawing is being made, and since when.
    int page=-1,drawing=-1; double opened=0.; bool browsing=false; double shut=0.;
    int goes=-1,trips=0;                                         // the phone boxes know each other: to which one he is on his way, and how often he went (another place: the picture is made anew)
    void Browse(int from=-1); void Turn(int by); void Shut();
    double crowned=-1.;                                          // until when he wears the crown of the crab

    Geheim();
    bool Place(const Game& g,int k);                             // finds out where it lies; the same everywhere
    bool Ready() const { return placed>=spots.size(); }
    void Step(Game& g,Regie& r,double dt);                       // wakes one, remembers what he found, and lets the wisp lead
    void Draw(const Game& g,Regie& r,regie::Scene& s);           // all that lie near, whether they are awake or not
    int Near(double x,double y,double within) const;
    void Find(Game& g,Regie& r,int k);

    // It leads him along a way that he can walk: round the houses, up the stairs, over the bridges. That way is looked for a little every step (Seek), and the light
    // never goes on further than he can run to in a straight line, so at every corner it waits.
    struct Seek;
    struct Wisp
    {
        int to=-1; double x=0.,y=0.,z=0.,yaw=0.,since=0.,still=0.; bool On() const { return to>=0; }
        std::shared_ptr<Seek> seek; std::vector<regie::V> way; double along=0.,shut=0.; int asked=0,look=0; bool open=true,led=false;      // led: it has a way; asked: how often it looked for one
    } wisp;
private:
    void Lead(const Game& g,Regie& r,double dt);
public:
    double nap=0.;
private:
    double alone=0.; int fed=-1,fedChirp=0;
};
}
