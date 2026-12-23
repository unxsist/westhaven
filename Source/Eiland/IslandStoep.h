#pragma once

// The painted sea on the quay before his ship. The whale blows whoever stands on his blowhole up into the air, higher every time, and his tail is the pump: a friend who
// stamps there makes the jet stronger. The arms of the octopus are eight notes, and from her head she plays back what was danced on her. Fishes spit water over the path
// just ahead of who runs there, and a little fish leaps from painting to painting before him, all the way to the gangway.
// Everything follows from where people stand, so nobody has to tell anybody anything. The ship's own metres. No engine types: Tests/Stoep.cpp. The painting is Tools/ship/zee.py.
#include "IslandStoepPlan.inl"
#include <array>
#include <vector>

namespace island
{
class Game;

struct Stoep
{
    static constexpr int Fishes=stoep_::FishMany,Bows=stoep_::BowMany,Arms=8,Many=6,Leaps=5; static constexpr double Ground=stoep_::Paved,Flight=.95;
    struct Walker { int who=-1; double x=0.,y=0.,z=0.,toX=0.,toY=0.,vx=0.,vy=0.; bool down=false; int pad=-1,arm=-1; bool hole=false,tail=false,head=false; double charge=0.; };
    std::array<Walker,Many> walkers;                       // he himself first (who 0), then friends and his dog
    void Friends(const std::vector<std::array<double,4>>& at);     // who, x, y, z of everybody else, every picture
    bool awake=false;                                      // somebody is near
    // ---- The whale.
    double pump=0.,blast=99.,up=0.,charge=0.,rest=0.; int blasts=0,pumps=0,row=0,by=-1; bool dirty=false;      // how full; since the last jet, how fast it went; how often; whose it was
    double Top() const;                                    // how high the water stands now, 0 = no jet
    // ---- The octopus.
    std::array<double,Arms> lit{}; int notes=0,arm=-1; bool soft=false; int echoes=0,echo=-1,tickles=0;       // the last note; soft: she plays it herself
    std::array<int,12> tune{}; std::array<double,12> beat{}; int length=0;
    // ---- The bows of water: from 0 to 1 along the way from the west side to the east side (or back), the tail and the head of the water.
    struct Bow { double from=0.,to=0.; bool on=false,west=true; }; std::array<Bow,Bows> bows; int spouts=0,falls=0,fell=0;
    // ---- The little fishes.
    std::array<double,Fishes> ring{}; struct Leap { int from=-1,to=-1; double age=0.; bool last=false; }; std::array<Leap,Leaps> leaps;
    int hops=0,landed=0,hopAt=-1,chain=0,parties=0; double since=99.;
    static int Arm(double x,double y);                     // which arm lies here, -1 = none
    static int Next(int pad,double vx,double vy);          // where the fish goes from here: along with him, or to the gangway
    void Around(Game& g,double dt);
private:
    void Play(int which,bool herself);
    void Blow(Game& g,int who,double hard);
    double quiet=0.,wait=0.,clock=0.;
};
}
