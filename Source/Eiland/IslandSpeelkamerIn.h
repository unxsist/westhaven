#pragma once

// The inside of his playroom (IslandSpeelkamer.h): only who draws it, tests it or lays a track in it reads this. Metres of the house: x east, y south, z above its floor.
#include "IslandRacebaan.h"
#include "IslandSim.h"
#include "IslandSpeelkamer.h"
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace island
{
namespace klein { struct Tile; struct Gap; }
namespace speelkamer
{
using racebaan::V3;
// His real house and garden for a track: the same map on mouse height that he walks on as a mouse (IslandKleinKaart.h), with tiles of its own, so that another thread can read it as well.
struct Huis : racebaan::Kamer
{
    Huis(); ~Huis() override;
    bool Vrij(const V3& p) const override; bool Zuil(const V3& p,double hoog) const override; double Vloer(const V3& p) const override; bool Binnen(const V3& p) const override;
private:
    const klein::Gap* Kolom(double x,double y,int& n) const;
    mutable std::vector<std::unique_ptr<klein::Tile>> tegels;
};

enum Welke : int { Kleine, Grote, Banen };                 // the round on the floor of his room, and the one through the whole house
constexpr racebaan::Eind RondjeHier{{6.7,15.1,5.1},0.};    // where the small one begins
constexpr V3 Poppenhuis{9.35,19.55,5.};                    // the doll's house: the middle of its foot. Whoever stands there asks for the great one
constexpr double PopX=.62,PopY=.46,PopHoog=1.16;           // half as wide, half as deep, how high

// The ride that he sat in last and three to race against, as long as his hand.
struct Kern
{
    struct Werk { std::array<racebaan::Racebaan,size_t(Banen)> b; std::shared_ptr<Huis> huis; std::atomic<bool> klaar{false}; };
    std::shared_ptr<const Werk> werk;                      // the tracks; `klaar` as soon as they can be read. They never change after that
    std::array<racebaan::Rit,size_t(Banen)> rit; std::array<bool,size_t(Banen)> gezet{}; std::array<int,4> model{};
    racebaan::Kijker oog; bool vers=true;                  // the lens, for whoever draws; vers: it begins anew
    int welke=Kleine,wissels=0;                            // which track; how often he got in or out: the pictures and the sounds listen to it
    double sinds=0.,uit=99.,op=0.;                         // how long he sits in it; how long he is out; the great track: 0 in its box, 1 all of it lies there
    bool legt=false;                                       // it has to lie there
    Pose kwam;                                             // where he stood when he got in

    bool Klaar() const { return werk && werk->klaar.load(std::memory_order_acquire); }
    const racebaan::Racebaan& Baan(int w) const { return werk->b[size_t(w)]; }
    const racebaan::Racebaan& Baan() const { return Baan(welke); }
    racebaan::Rit& Rit() { return rit[size_t(welke)]; } const racebaan::Rit& Rit() const { return rit[size_t(welke)]; }
    void Begin();                                          // makes the tracks, on another thread when there is one
    int Bij(const Game& g) const;                          // the track that he stands at, or -1
    void In(Game& g,int w); void Uit(Game& g);
    void Zit(Game& g) const;                               // he is where his car is
    bool Uitstap(const Game& g,Pose& p) const;             // a place to stand near his car
};
// Work that may take a while goes here: the game gives it to another thread, a test does it at once.
std::function<void(std::function<void()>)>& Achtergrond();
racebaan::Speelgoed Maat(int model);
double Schaal(int model);                                  // how much smaller than the real one it is drawn
V3 Lokaal(double x,double y,double z);                     // out of the world into the house
}
}
