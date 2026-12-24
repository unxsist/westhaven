#pragma once
// What the island remembers of him. A wall in every town on which a child paints what he did last (the photograph that was taken of it), a statue that is
// unveiled after a great deed, a stall that sells wind-up dolls of him that walk after him, a tree that he planted himself and that bears a fruit for every
// adventure, flags on the tops that he climbed, a gate with balloons at home when he won something, children who come up to him with a balloon; and at home
// in the garden something from every great deed, to look at and to touch.
//
// Nothing of it is announced or counted, and nothing goes away when he stays away. A thing that is awake is an Act of the story Thing with its number as
// seed, in the second lane of the director (IslandRegie.h), so it works for two as everything does. Plain arithmetic, no engine: Tests/Weet.cpp.
#include "IslandRegie.h"

namespace island
{
struct Weet
{
    enum class Kind : uint8_t { Wall, Statue, Stall, Gate, Tree, Book, Toy, Count };
    struct Thing { Kind kind{}; int nth=0; double x=0.,y=0.,z=0.,yaw=0.; bool tried=false,here=false; };
    static constexpr int Walls=7,Statues=4,Dolls=3,Tops=12;
    std::vector<Thing> things; size_t placed=0;
    static const char* KindName(Kind k);

    // ---- What stays.
    int deeds=0;                                                 // how many great deeds, the last one has this number
    std::array<int,size_t(Walls)> painted{};                     // which of them is on each wall (0: the picture that hung there before he came)
    unsigned statues=0u;                                         // the ones he unveiled
    double tree=-1.;                                             // minutes that it has grown; less than 0: not planted yet
    std::vector<regie::V> flags; bool changed=false;
    std::string Save() const; void Load(const std::string& words);

    Weet();
    bool Place(const Game& g,const Regie& r,int k);              // where it stands: follows from the land, the same on every machine
    bool Ready() const { return placed>=things.size(); }
    bool Shows(const Regie& r,const Thing& t) const;             // is it there already?
    void Did(const Regie& r,int what);                           // a great deed: the island will know by the time he comes by
    void Won(double clock) { party=clock+900.; }
    void Step(Game& g,Regie& r,double dt);
    void Draw(const Game& g,Regie& r,regie::Scene& s);
    double Size() const;                                         // how tall the tree is by now, 0 to 1
    int Near(const Regie& r,double x,double y,double within) const;

    // ---- Not saved: the party at home, the dolls behind him, the child with the balloon, the flag that is being planted.
    double party=-1.; int last=-1; double lastAt=-1.e9;
    struct Trail { int dolls=0; double until=0.,hop=0.,sat=0.; bool set=false; std::array<regie::V,size_t(Dolls)> at{}; std::array<double,size_t(Dolls)> yaw{},go{}; };
    std::array<Trail,size_t(regie::Most)> trail; int dolls=0; double wound=-1.;      // how many walk behind him, and until when
    void Wind(double clock) { dolls=std::min(dolls+1,Dolls); wound=clock+420.; }
    struct Fan { int due=0; double since=-1.,x=0.,y=0.,z=0.,yaw=0.; int stage=0; double wait=0.; } fan;
    int balloons=0; double gave=-1.e9;                           // on strings to his hand
    double planted=-1.e9; regie::V flag; bool top=false; double still=0.; std::array<int,size_t(regie::Most)> heard{};
    bool Plant(Game& g,Regie& r);                                // puts his flag on the top he stands on
private:
public:
    double nap=0.;
private:
    double alone=0.,look=0.; void Follow(const Game& g,Regie& r,double dt); void Fans(Game& g,Regie& r,double dt); bool Top(const Game& g) const;
};

namespace regie
{
struct Goal;
}
namespace regie::thing
{
constexpr int After=14;
void Run(Game& g,Regie& r,Act& a,double dt); Can Offer(const Game& g,const Regie& r,const Act& a); void Does(Game& g,Regie& r,Act& a,Can c);
bool Wants(const Game& g,const Regie& r,const Act& a,int who,Goal& to); bool Sits(const Game& g,const Act& a,int k,double clock,Seat& q);
void Show(const Game& g,Regie& r,int k,Act* a,Scene& s);
Prop& Doll(Scene& s,double x,double y,double z,double yaw,double size,int who,double key,double lean=0.);       // a wind-up doll of him, in the colours he wears
}
}
