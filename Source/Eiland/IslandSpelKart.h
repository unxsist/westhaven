#pragma once
// What there is on the kart track besides karts: balloons to drive through, with something in them. A banana (whoever drives over the peel
// turns twice round like a top, laughing, and goes on), a rocket under the seat, a bag of water that finds the one in front, and three
// balloons that carry him over everybody. Bath ducks as big as a kart walk across the road.
// The race itself is Contest (IslandRace.h); with friends everybody decides about himself, and says so. Whoever is behind finds rockets,
// whoever is in front finds bananas: so they stay together. Nobody stands still, and nobody turns twice within five seconds.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
class Game; class Contest; struct Control; struct Spel;

struct Karts
{
    enum Item : uint8_t { None, Banaan, Raket, Waterbom, Zweef, Items };
    static constexpr int Friends=8, Rivals=7, Self=15, Riders=16;          // who: 0 to 7 a friend by his number, 8 to 14 a child of the town (racer 0 to 6), 15 himself
    static constexpr int Rows=8, Across=3, Pads=5, Ducks=5, SkinsEach=3;
    static constexpr double Spin=1.1, Free=5., Rush=1.9, PadRush=.9, Lift=3.4, High=2.7, Wet=2.2, Back=3.5;

    bool on=false; double now=0.;
    struct Rider { Item holds=None; double got=-99.,spun=-99.,rushed=-99.,rush=0.,lifted=-99.,wet=-99.,quacked=-99.,uses=0.; int hits=0; };
    std::array<Rider,Riders> riders{}; Rider& me=riders[Self];
    struct Skin { int owner=0; uint8_t id=0; double x=0.,y=0.,at=0.; }; std::vector<Skin> skins;
    struct Bom { int owner=0; uint8_t id=0; double t0=0.,flies=1.; int target=-1; double x0=0.,y0=0.,x1=0.,y1=0.; bool burst=false; }; std::vector<Bom> boms;
    std::array<std::array<double,Across>,Rows> popped{};

    // Where everything is, in the world; the ducks walk by the clock.
    static void Row(int row,int across,double& x,double& y,double& yaw);
    static void Pad(int pad,double& x,double& y,double& yaw);
    void Duck(int duck,double& x,double& y,double& yaw,double& hop) const;
    bool There(int row,int across) const { return now-popped[size_t(row)][size_t(across)]>Back; }
    Item Holds(int row,int across,int place,int all) const;                // what is in it, for whoever has that place in the race
    double Whirl(int who) const;                                           // radians that he is turned round, and metres that he hangs above the road
    double Hangs(int who) const;
    // What the picture does then. From behind the lens comes after him, softly, and a little further back, so that the balloons are in it as well; from his own
    // seat (`seat` 1) his eyes go up with the kart itself. Metres up and metres back, on top of where the lens would be.
    void Lens(double seat,double& up,double& back) const;
    double Rushes(int who) const { const Rider& r=riders[size_t(who)]; return now<r.rushed+r.rush && now>=r.rushed?1.:0.; }
    bool Whirls(int who) const { return now-riders[size_t(who)].spun<Spin; }

    void Step(Game& g,Contest& race,Control& c,double dt);                 // before Game::Step: he may take the keys for a moment
    void Hears(Game& g,const Spel& s);
    void Tells(Game& g,Spel& s);
    void Clear() { *this=Karts(); }
    Karts()=default; Karts(const Karts& o) { *this=o; }
    Karts& operator=(const Karts& o) { on=o.on; now=o.now; riders=o.riders; skins=o.skins; boms=o.boms; popped=o.popped; took=o.took; last=o.last; next=o.next; clockWas=o.clockWas; luck=o.luck; pops=o.pops; quacks=o.quacks; used=o.used; urgent=o.urgent; rise=o.rise; rose=o.rose; return *this; }

    int pops=0,quacks=0,used=0; Item last=None; bool urgent=false;          // for the ears
private:
    struct Took { int owner=0; uint8_t id=0; double at=-99.; }; std::array<Took,4> took{};
    uint8_t next=1; double clockWas=-1.; uint32_t luck=5u;
    double Part() { luck=luck*1664525u+1013904223u; return double(luck>>8)/16777216.; }
    void Uses(int who,const Contest& race,double x,double y,double yaw,double speed);
    void Takes(int row,int across) { popped[size_t(row)][size_t(across)]=now; }
    void Shift(double by);
    double rise=0.,rose=0.; void Follows(double goal,double dt);          // the lens on its way up, 0 to 1, and how fast
};
}
