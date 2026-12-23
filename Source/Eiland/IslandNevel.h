#pragma once
// Where the mist of the morning lies: in the bottoms of the valleys, between the giant trees, over the wet land. The places follow from the land
// itself, so whoever changes a valley need not think of it. No engine types; IslandVerte.cpp draws it.
#include <vector>

namespace island
{
struct Weather;
namespace nevel
{
struct Bank { double x=0.,y=0.,z=0.,reach=300.,thick=1.; };     // the middle and the floor of the valley, how far it spreads, how thick it is at most (0..1)
constexpr int Most=22;
const std::vector<Bank>& Banks();                              // the deepest and wettest valleys, the giant forest always first
double Morning(double hour);                                   // how much of it there is by the clock, 0..1: it comes at five, is at its best at sunrise and is gone by ten
double Much(const Weather& now);                               // by the clock and by the weather: after rain a wood steams, wind blows it away
}
}
