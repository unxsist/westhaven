#pragma once

// What his own house remembers and does: the photographs of where he has been, the train on its shelf, the oven, the keys before
// the front door, the book that opens the secret room, and the cinema. No engine types. Metres and seconds; places are measured
// from the middle of the house (HomeX, HomeY, HomeZ), as in Tools/house. IslandThuis.cpp draws it and gives it its sound.
#include <cstdint>
#include <string>

namespace island
{
class Game;
struct Waypoint;

struct Thuis
{
    // ---- The save: one word behind thuis=. Photographs, and how many cakes he baked.
    uint32_t been=0; int cakes=0;
    std::string Save() const;
    void Load(const std::string& words);                    // takes anything, also nonsense
    int Visit(const Game& g);                               // the photograph he earned just now, or -1

    // ---- The shelf round his room (Tools/house/kamer.py): once round, and where the train is.
    static constexpr double RailX0=2.05,RailX1=14.05,RailY0=7.86,RailY1=22.24,RailBend=1.1,RailZ=5.+3.72+.031;
    static double Around();
    static void Rail(double s,double& x,double& y,double& yaw);
    double train=0.,pace=0.,hurry=0.;
    bool geleid=false;                                      // a boy of eight centimetres rides along: then he says where it is (IslandKleinHuis.cpp)
    void Roll(double dt,bool awake);                        // it only runs while somebody can see it
    void Toot() { hurry=9.; }

    // ---- The oven. One press, and everything follows by itself: mixing, into the oven, rising, the bell, the cake on its stand.
    static constexpr double Mixed=2.6,Shut=3.5,Rings=7.4,Lands=8.7,Over=9.6;
    static constexpr int Recipes=5;
    double baking=-1.; int recipe=0;
    bool Bake();                                            // false while it is busy
    bool Bakes(double dt);                                  // true in the step in which a cake lands on its stand
    int Stand() const { return (cakes+Recipes-1)%Recipes; } // the stand of the newest one

    // ---- The book. From the landing the case only opens for who pulls it; from inside it always opens.
    double open=0.;
    void Pull() { open=9.; }
    bool Open() const { return open>0.; }
    void Door(Game& g,double dt);

    // ---- The keys on the way to the front door: which one is under this point, or -1.
    static constexpr int Keys=8; static constexpr double KeyX=-21.5,KeyWide=.74,KeyHalf=1.95;
    static int Key(double x,double y,double z);
    static double Note(int key);                            // how much faster the lowest note is played
};
}
