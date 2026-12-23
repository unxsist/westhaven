// Where somebody has to be able to stand or go by, asked of everybody's own plans: the people of the hamlets and gardens, platforms, jetties, paths, the
// middle of every quarter. The builder leaves these open when it makes walls of what is drawn (IslandSolid.cpp), and Tests/Open.cpp asks it of the
// finished world. Whoever makes a new place adds its own list here.
#pragma once
#include <string>
#include <vector>
namespace island
{
class Game;
namespace open
{
struct Place { std::string who; double x,y,z,r=.28; bool way=false; };       // way: somewhere along a path. Something small in the middle of that he walks round
constexpr double Small=.4;                                                   // half as long as that is small
std::vector<Place> Places(const Game& g);
}
}
