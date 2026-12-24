#pragma once
// The village on piles in the bay south of Zonnedorp, behind the dunes (wijk): jetties that wind over the water, houses on legs beside them, a round deck, and a diving tower
// where three pelicans hold up how good it was. No engine types: the same on every computer. IslandLagune.inl draws it, IslandLaguneShow.cpp lets the jury
// live, Tests/Lagune.cpp walks to every door and dives. Metres; x east, y south, z above the sea; angles in radians.
#include "IslandSim.h"
#include <cstdint>
#include <span>
#include <vector>

namespace island::lagune
{
constexpr double Deck=1.45,PlazaX=VillageX+96.,PlazaY=VillageY+445.,Round=9.,Half=1.5;
constexpr double TowerX=PlazaX+6.,TowerY=PlazaY+50.6;                       // the diving tower: its stairs begin in the north, its boards look south and west
struct Jetty { std::vector<Waypoint> line; };                                       // a place every half metre; z: the boards
const std::vector<Jetty>& Jetties();
struct Board { double x,y,z,yaw,pitch; int look; };                                 // one board, right across
const std::vector<Board>& Boards();
struct Post { double x,y,z; };
const std::vector<Post>& Posts();
struct Lamp { double x,y,z,yaw; };                                                  // yaw: the way it hangs out
const std::vector<Lamp>& Lamps();
struct Rim { double x,y,z,yaw,length; };                                            // the boards that close the side of the deck down to the water: a swimmer comes up against them and climbs out
const std::vector<Rim>& Rims();
struct House { const char* model; double x,y,yaw,z; int hue; };                     // as in IslandHamlets.h: the middle of its front, and where it looks
const std::vector<House>& Houses();
void Build(Game& game);                                                             // floors, stairs, posts, and the three boards that throw him up
bool Taken(double x,double y,double within);                                        // nothing else grows or floats here

// Three pelicans on their poles. Whoever dives in front of them gets three cards: from six to ten, higher for a higher dive and for a somersault.
struct Swimmer { double x=0.,y=0.,z=0.; bool salto=false; int who=0; };             // who: 0 he himself, then his friends
struct Judge { double x,y,z,yaw; };
std::span<const Judge> Judges();
enum class Says : uint8_t { Splash, Card, Together, Dive, Back };                   // Dive: a pelican jumps in too; Back: it sits again
struct Event { Says what; int judge; int points; int who; };
class Jury
{
public:
    void Step(double dt,std::span<const Swimmer> who,std::vector<Event>& out);
    int Card(int judge) const { return card[judge]; }                               // what it holds up: 0 nothing
    double Up(int judge) const { return up[judge]; }                                // how far its card is up, 0 to 1
    double Dives(int judge) const { return dive[judge]; }                           // how far on its own jump it is, 0 to 1; 0: it sits
    double Hops(int judge) const { return hop[judge]; }                             // it hops for joy, seconds left
    int count=0;                                                                    // dives so far
private:
    struct Each { double top=0.,z=0.,since=-99.; bool known=false,air=false,turned=false; };
    Each each[9]; int card[3]{},next[3]{}; double up[3]{},wait[3]{},shown[3]{},dive[3]{},hop[3]{}; double now=0.,last=-99.; int lastWho=-1;
};
}
