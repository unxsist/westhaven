#pragma once
// The zip lines over both cities: giraffes of thirty metres (models: Tools/gevel/giraf.py) with a lift to the crown under the head, and from there two cables side by
// side over the roofs to the back of the next giraffe, so that two can race. From the needle a long pair goes right across the new city. Where they stand and which way
// they go is chosen by Tests/Kabel.cpp (`obj/kabel maak` writes IslandKabelPlan.inl: free of every roof), the rest is worked out here. No engine types:
// IslandKabel.inl hangs them up, IslandKabelShow.cpp moves the grips, rings the bells and lets the bears ride.
#include <cstdint>
#include <span>
#include <vector>
#include "IslandSim.h"

namespace island::hamlet { struct Hand; }
namespace island::kabel
{
constexpr double Half=8.6,Back=18.,Crown=28.,Apart=1.15,Hang=2.15;   // half its garden, its two decks above the lawn, from the middle to each cable, from his feet to the cable
constexpr const char* Id="stadskabel";                               // what such a line is called among the chutes
struct Post { int town; double x,y,z,yaw; bool mirror; int next; };  // the heart of its garden; it looks (and sends him) to yaw+pi; next: which line leaves here
std::span<const Post> Posts();
// Two paths for his feet, side by side; which: 0 red (left of who leaves), 1 blue. from -1: the needle. to -1: a landing on the ground.
// cable: the same places, for the grip; over the edge of a back he lets go and comes down behind the soft rolls, and the grip goes on. run: how far each of them is.
struct Line { int from,to; std::vector<Waypoint> path[2],cable[2]; std::vector<double> run; double length,speed,dx,dy; };
std::span<const Line> Lines();
struct Piece { double x,y,z,yaw,wide; };                             // a piece of railing on a back, of 1.42 m times `wide`; it looks to yaw
std::vector<Piece> Rails();
std::vector<Piece> Mats();                                           // two soft rolls on the edge where a cable comes in, 3 m long and .68 high
struct Arch { double x,y,z,yaw; int line; };                         // where a pair comes in: the bell, and cushions behind it; it looks to yaw, to who comes
std::vector<Arch> Arches();
bool Zips(const char* id);                                           // this chute is one of them
// Where he hangs: which line, which cable, how many metres on. line -1: nowhere.
struct Spot { int line=-1,side=0; double s=0.; };
Spot On(double x,double y,double z,const Spot& before={});
Waypoint At(int line,int side,double s,bool grip=false);

enum class What : uint8_t { Off, In, First, Second, Round };          // he goes; he is there; he won; just behind (both cheer); he has done every line of this city
struct News { What what; int line,side,nth; bool own; };              // nth: how many he has had in a row
class Flights
{
public:
    void Step(double dt,std::span<const hamlet::Hand> hands,std::vector<News>& out);
    std::span<const Spot> Now() const { return {now,size_t(many)}; }   // in the order of the hands
    // The bear that goes by himself: metres on, or below 0 when he is not there (somebody else hangs there, or he is on his way back).
    double Bear(int line) const;
    double clock=0.;
private:
    Spot now[9],was[9]; int many=0,row[9]={}; double left[9]={}; uint64_t done[9]={}; std::vector<double> last,taken; std::vector<int> whose;
};
}
