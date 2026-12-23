#pragma once
// The dinosaurs, and the cows, sheep, horses, hens and ducks in the fields, for two: what the one sees roar, sit, run or carry his father
// is there on the other screen as well. Every beast has one game that thinks for it: whoever rides it, strokes it or plays with it, and
// else whoever is nearest. That game tells where it is and what it does; in the other games it goes the same way and does not think.
// A melon that he throws, an egg that they warm, the gate that opens: on both screens. A little one that hatched belongs to whoever sat there:
// if they sat there together, each of them has his own.
// No engine. Without friends nothing of this does anything.
#include "IslandDino.h"
#include "IslandHerd.h"
#include "IslandSamenWoord.h"
#include <array>
#include <deque>
#include <string>
#include <vector>

namespace island
{
class Game;

struct Beesten
{
    // Once a picture. After it nobody moves but by Dinos::Step and Herds::Step.
    // `stands`: his game waits behind a menu, so it thinks for nobody.
    void Step(Game& g,double dt,bool stands=false);
    // A friend who is carried by a dinosaur: which one, and what he does up there.
    struct Rider { Dinos::Ride on=Dinos::None; int mount=-1; double slide=0.; };
    std::array<Rider,Words::Friends> riders;
    bool SeatOf(const Dinos& d,int who,Dinos::Seat& at) const;
    int leads=0,follows=0,flocks=0;                    // for the tests: dinosaurs that he thinks for, and that go along with a friend's; the same of the flocks
private:
    double nextDino=0.,nextHerd=0.; int told=-1; bool threw=false,any=false; double leapt=0.,wasX=0.,wasY=0.;
    std::array<int,Words::Friends> cries{};
    void TellDinos(Game& g,bool stands);
    void HearDinos(Game& g,double dt);
    void Events(Game& g);
    void TellHerds(Game& g);
    void HearHerds(Game& g,double dt);
    static void Release(Dinos& d,int i);
    static double Grip(const Dinos& d,int i,const Pose& me);
};
}
