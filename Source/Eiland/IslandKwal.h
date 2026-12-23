#pragma once

// The five jellyfish on the roof of the terminal (Tools/ship/dak.py): they throw him up like a trampoline (layout.py puts them among the softs of the ship), sink in under
// him and spring back, and each has a note of its own. Whoever comes past all five without staying on the roof between them makes them dance; two who land in the same beat
// make them sing together. Nothing here can go wrong or be lost. No engine types: Tests/Kwal.cpp.
#include <array>
#include <vector>

namespace island
{
class Game;

struct Kwal
{
    struct Bell { double x,y,top; };                                                    // the middle of its crown, metres of the ship
    static constexpr int Many=5,People=6; static constexpr double Round=1.80;
    static const std::array<Bell,Many>& Bells();                                        // from the plan of the ship
    static int Over(double x,double y);                                                 // above or on which one, -1 = none
    struct Jumper { int who=-1,last=-1; unsigned been=0; double x=0.,y=0.,z=0.,fell=0.,lost=9.,seen=0.; bool aloft=false; };
    std::array<Jumper,People> jumpers;                                                  // he himself first (who 0), then friends and his dog
    void Friends(const std::vector<std::array<double,4>>& at);                          // who, x, y, z of everybody else, every picture; metres of the ship
    struct Hit { int bell,half; double hard; int who; bool fresh; };                    // half tones above the lowest note; hard 0 to 1; fresh: one he had not had yet in this round
    std::vector<Hit> hits;                                                              // who landed in this step
    std::array<double,Many> deep{},rate{},lit{};                                        // how far each is pressed in (about -1 to 1), how fast that goes, and its light
    int dances=0,duets=0,by=-1; double dancing=0.;                                      // all five in one go; two in one beat; who did the last dance; seconds that they still dance
    double wave=-1.;                                                                    // a light that hops from one to the next, to show that they want to play
    void Around(Game& g,double dt);
private:
    int seen=-1,lastWho=-1; double since=9.,quiet=0.,clock=0.;
    void Land(Jumper& j,int bell,double hard);
};
}
