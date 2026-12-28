#pragma once
// The block car and the block robot. One press of the horn's button and the one folds out into the other (IslandBlokRobot.h), wherever he is; where there is no room it shakes
// its head. The car lays a road of blocks before its wheels for as long as he holds the button of the jump: over a gap, over the sea, and up into the sky when he looks up. On the island of blocks that road
// is made of real blocks and stays; everywhere else it melts away behind him. The robot walks, jumps far, digs with its fists on the island, and elsewhere picks up and throws what lies loose.
// No engine; Tests/BlokRit.cpp plays with it. What it looks and sounds like is in IslandBlokRitShow.cpp.
#include "IslandBlokRobot.h"
#include <cstdint>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Model;
namespace wagen { struct Lens; }

namespace blok
{
struct Eiland;
// One block of the road, a metre wide. They lie in the squares of the world, each at its own height.
struct WegSteen
{
    int i=0,j=0; double z=0.;                                  // the top of it
    double oud=0.,rust=0.,weg=-1.;                             // seconds since it came; since he was near; and since it began to melt (below zero: not yet)
    int straks=-1;                                             // the next one in the same drawer
    uint8_t soort=0; bool is=false,ligt=false,los=false,nieuw=false;      // which block it looks like; there is one here; he has been over it: its height stays; only to be seen (what helps his wheels up a step); its picture has to change
};
class Weg
{
public:
    static constexpr int Meest=9000; static constexpr double Blijft=20.,Smelt=.5;
    std::vector<WegSteen> steen;                                  // each has its own place in the row for as long as it is there
    int hoeveel=0; unsigned gelegd=0,gesmolten=0;
    bool Leeg() const { return hoeveel==0; }
    int Zoek(int i,int j,double z,double marge) const;         // the one at that place and about that height, or -1
    int Leg(int i,int j,double z,uint8_t soort,bool ligt);     // puts one down, or changes the one that is there
    void Help(int i,int j,double z,uint8_t soort);              // one that is only to be seen, under a wheel that a step does not carry yet
    void Neem(int n);                                          // and away with it
    mutable bool stil=false;                                   // for a moment it does not count: what lies under it is asked for
    double Vlak(double x,double y,double z) const;             // the highest one there at or under z+.6: flat, for whoever stands on it. Below -90: none
    double Glad(double x,double y,double z) const;             // the same for the wheels that it was laid for: a smooth slope
    bool Dicht(double x,double y,double z,double straal,double hoog) const;      // is there one in that room
    double Vrij(double x,double y,double z,double dx,double dy,double dz) const;       // how much of that way is free of them, 1 for all of it: his own road never hangs before his picture
private:
    static size_t La(int i,int j) { return (size_t(uint32_t(i)*73856093u)^size_t(uint32_t(j)*19349663u))&8191u; }
    std::vector<int> la_,vrij_;
};

enum class Knal : uint8_t { Leg,Vouw,Klaar,Nee,Stap,Spring,Neer,Zwaai,Stomp,Graaf,Pak,Gooi,Dans,Plons,Smelt };      // what is to be heard and seen
struct Gehoord { Knal wat; uint8_t soort; double x,y,z,hard; };

struct Rit
{
    static constexpr const char *Wagen="Blokkenwagen",*Robot="Blokkenrobot";
    static constexpr double Duur=1.9;                          // seconds to fold
    bool wagen=false,robot=false;                              // he sits in it now
    Weg weg;
    double wijd=1.5;                                           // how smooth its wheels make the blocks they go over, metres to either side: the faster, the wider
    robot::Stand stand;                                        // how the robot stands, or the car while it says no
    robot::Plaats deel[robot::Delen];                          // and where its pieces are because of that, once a picture
    // ---- Folding.
    double vouwt=-1.; int naar=1;                              // seconds since he pressed (below zero: it does not fold), and to what: 1 the robot, 0 the car
    double nee=-1.; int geweigerd=0,gevouwen=0;
    // ---- The road.
    bool legt=false,knop=false; double lx=0.,ly=0.,lz=0.,lyaw=0.,helling=0.,langs=0.,moet=-9.,mag=9.;      // it goes on; he holds the button; where it is now and how steep; metres since it began; so steep it has to be for what stands ahead, and so steep it may be at most for what hangs over it
    // ---- Walking.
    double v=0.,draai=0.,vz=0.,wacht=0.,stil=0.,opAdem=0.; bool los=false,spring=false,doe=false,wilDans=false,houdt=false,wasDans=false; int slagen=0; double staat=0.;
    double duw=0.;                                             // how long he walks against something that stays put
    double omweg=0.,omPad[2][2]{}; int omHoek=0;                // out of a narrow nook: how long still, where to, and which of the two places
    double kuil=0.,kuilX=0.,kuilY=0.,kuilZ=0.;                 // how long he has been trying to get away from this spot; and out of a pit: from where and to where, seconds since it began, and how long it takes
    double klimT=-1.,klimDuur=1.,klimVan[3]{},klimNaar[3]{};
    bool Eruit(const class Grond& g,double x,double y,double z,double yaw,double* uit) const;
    int pakt=-1; bool eigen=false; double sinds=9.;            // which of Game::props is in its hands
    double zwaait=0.;                                          // seconds that it still waves
    int weet=0; double erin=0.;                                // what he found out by himself: 1 folding, 2 the road, 4 its fists, 8 dancing; and seconds since it is what it is now
    std::vector<Gehoord> knal; size_t eerder=0;

    static bool Is(const Model& m,const char* wat);
    bool Mijn() const { return wagen || robot; }
    bool Bezig() const { return vouwt>=0.; }
    void Before(Game& g,Control& c,double dt);                 // once a picture: the buttons, and the road melts
    void Step(Game& g,double dt);                              // once a step, before he moves: the road grows
    bool Loop(Game& g,const Control& c,double dt);             // once a step: the robot walks. True: it was moved
    bool Vouw(Game& g);                                        // the button. False: there is no room, it shakes its head
    double Land(const Game& g,double x,double y,double z) const;       // the ground there without the road that he laid
    double Water(const Game& g,double x,double y,double z,double diep=-.45) const;      // how high the water stands there where the bottom is lower than diep, or -99
    void Meld(Knal w,uint8_t soort,double x,double y,double z,double hard=1.);
    const wagen::Lens* Oog(const char* id) const;              // from where he sees it: while it folds it goes over from the one to the other
    bool Zit(const Game& g,double (&uit)[4]) const;            // where he sits now, in its own frame. False: there where he always does
private:
    void Geparkeerd(Game& g,double dt) const;                  // what stands on the island goes up and down with the blocks that he puts under it or takes away
    void Leg(Game& g);
    void Weer(Game& g,const Pose& waar,int model);             // the one becomes the other
    bool PastRobot(const Game& g,Pose& p) const;
    bool PastWagen(const Game& g,Pose& p) const;
    void Vuist(Game& g,const Control& c,double dt);
    void Slag(Game& g);
    void Houd(Game& g);
    void Gooi(Game& g);
    double op_=0.; bool wasDoe_=false; double stap_=0.; Eiland* van_=nullptr; bool begon_=false; double puf_=0.;
    friend struct Eiland;
};
}
}
