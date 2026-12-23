#pragma once

// The belt of the suitcases in the hall of the terminal (Tools/ship/koffer.py): he sits down between the suitcases and rides along, through the scanner that shows him as
// a skeleton, under the stamp, up round the mountain and through the tube over the quay to the door of the ship. The ride itself is the slide "koffers" of the plan; here
// is everything that moves with it. The belt is as fast as whoever rides it, so that nobody ever sits in a suitcase. No engine types: Tests/Koffer.cpp.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
class Game;
struct Waypoint;

struct Koffer
{
    static constexpr int Kinds=6,Many=18,People=6,Dog=99;
    static constexpr double Slow=1.1,Pops=2.1,Apart=4.4,Room=1.15;                      // the belt when nobody rides; where a suitcase pops up, and how far apart; free round whoever rides
    struct Spot { double x,y,z,yaw,pitch; };                                            // metres of the ship
    static double Long(); static Spot At(double s);                                     // the line of the ride, s metres along
    static double Along(double x,double y,double z);                                    // how far along somebody is, -1 = not on the belt
    static double Scan(); static double Gate();                                         // where the scanner and the stamp stand
    enum class Shows : int { Himself, Both, Duck, Dino, Teddy, Octopus, Dog_ };         // the pictures of the scanner (Tools/ship/rontgen.py)
    struct Bag { int kind=-1; double s=0.,age=0.,up=0.,rise=0.,turn=0.,wait=-1.,air=0.,going=0.; bool flips=false; };
    std::array<Bag,Many> bags;
    struct Rider { int who=-1; double s=-1.,was=-1.,pace=0.,seen=0.,told=0.; bool both=false; };
    std::array<Rider,People> riders;                                                    // he himself first (who 0), then friends and his dog
    void Friends(const std::vector<std::array<double,4>>& at);                          // who, x, y, z of everybody else, every picture; metres of the ship
    struct Event { enum What { Pop, Scanned, Stamped, Gone, Hop, Together } what; int who,kind; double s; };      // who -1: a suitcase
    std::vector<Event> events;                                                          // of this step
    double pace=0.;                                                                     // how fast the belt goes
    Shows picture=Shows::Teddy; double shown=9.;                                        // on both screens, and for how long already
    double stamp=9.,low=1.;                                                             // seconds since the stamp came down, and how far above the belt it stops
    double Head() const;                                                                // where the foot of the stamp is now, metres above the belt
    bool open=true;                                                                     // shut as long as the ship is away
    int duos=0;
    void Press(double from);                                                            // all suitcases jump, the nearest first
    void Order() { ordered=1; }                                                         // at the desk: another one, as soon as there is room
    void Around(Game& g,double dt);
private:
    std::vector<Shows> next; int turn=0,ordered=0; double fresh=0.,quiet=9.; bool filled=false;
    void Look(Shows what,bool now);
    void Put(double s);
    void Step(double dt);
};
}
