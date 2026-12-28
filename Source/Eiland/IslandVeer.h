#pragma once

// Two things that carry him on the new islands, both riders of the airfield (IslandWerf.h) like the little train there: they keep to the clock of the world, brake
// for whoever is in the way, wait a moment for somebody who comes running, and take along whoever stands on them. He steps on and off wherever he likes.
//   The boats: with a wheel on its mast from the harbour at home to the fair, with a ball from the east beach of the city to the island of sports. Models: Tools/rail/eiland3.py.
//   The little train of the ghost house of the fair (IslandSpook.inl has its walls): in at one door, past ghosts who are more frightened of him than he of them,
//   and out at the other. No engine types; IslandKleed.inl puts the jetties and the house down, IslandKleedShow.cpp draws what moves.
#include "IslandSites.h"
#include <vector>

namespace island
{
struct Werf;
class Game;
namespace werf { struct Rider; enum class What : unsigned char; }

namespace veer
{
inline constexpr double Nose=5.75,Tail=5.65,Half=2.06,Deck=.95,Off=3.80;                       // from its middle; its deck above the water; from the middle of a jetty to its way
// A jetty: the middle of its pontoon (16 x 3 m, along x or along y), the side the boat lies on (+1: where x or y grows), and how many metres of gangway lead to the shore on the other side.
struct Jetty { const char* line; double x,y; bool along; double side,gang; };
extern const Jetty Jetties[4];
inline constexpr int Boats[2]={4,3};
void Lay(Werf& w);
}
namespace spook
{
inline constexpr double X=at::KX(-484.),Y=at::KY(-20.),Z=3.;                                  // the middle of its front, that looks north; the ground under it
inline constexpr double Nose=1.12,Tail=.98,Half=.62,Gap=2.25,Deck=.30,Bend=2.4,Seat=.66;
inline constexpr int Trains=3,Cars=1;
inline constexpr double Line[9][2]={{0.,-2.},{10.2,-2.},{10.2,17.},{3.4,17.},{3.4,3.2},{-3.4,3.2},{-3.4,17.},{-10.2,17.},{-10.2,-2.}};      // the way of the train, seen from the middle of the front
void Lay(Werf& w);
}
namespace veer
{
struct Him { double x=0.,y=0.,speed=0.; bool foot=false,aboard=false; };
double Most(const Werf& w,werf::Rider& r,const Him& him,double dt);      // how fast this one may go: behind the one ahead, and a little patience at a stop
double Clear(const Game& g,const werf::Rider& r);                        // how far it may go before somebody else crosses its way
void Shove(Game& g,Werf& w,double dt);                                   // what he left lying in the way of a boat or of the train of the airport: it is pushed aside, softly
bool Mine(werf::What w);                                                 // is it one of these
}
}
