#pragma once
// What lies about in the world and gives way: cones, crates, barrels, pins, bales, beach balls. If his father drives through a row of cones, they
// fly on the other half of the screen as well. Whoever is nearest to a thing has it: his game moves it, in the other games it goes the same way
// (what the football does in Company::Balls, for everything else). What he built himself has a way of its own (SamenPieces).
// No engine. Without friends nothing of this does anything.
#include "IslandBody.h"
#include "IslandSamenWoord.h"
#include <deque>
#include <string>
#include <vector>

namespace island
{
class Game;

struct Rommel
{
    void Step(Game& g,double dt);
    int tells=0,moves=0;                           // for the tests: how many things in the last message, and how many go along with a friend's now
private:
    struct Post { int who=-1; double at=0.; std::string bytes; };
    struct Goes { int id=-1,who=-1; double at=0.; body::Vec x,v; body::Quat q; bool rests=false; };
    std::deque<Post> post; std::vector<Goes> goes; std::vector<double> mine;
    double next=0.,seen[Words::Friends]{}; size_t round=0;
    void Tell(Game& g);
    void Hear(Game& g,double dt);
};
}
