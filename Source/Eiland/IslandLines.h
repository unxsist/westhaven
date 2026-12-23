#pragma once
// What hangs over the streets from house to house: the wash, pennants, cut paper, lampions, bulbs. Where a line can hang, and what it does when
// somebody lands on it or flies through it. No engine types (IslandLines.inl hangs them, IslandLineShow.cpp lets them live).
#include <cstdint>
#include <cmath>
#include <functional>
#include <vector>

namespace island::lines
{
// The front of a house: its middle at the foot, its floor, where it looks, half its width, and how high its wall goes up for sure.
struct Front { double x=0.,y=0.,z=0.,yaw=0.,half=0.,top=0.; bool old=true; };
enum Kind : int { Wash1, Wash2, Wash3, Pennants, Paper, Lampions, Bulbs, Kinds };
// A line: the middle between its hooks at the height of the hooks, which way the rope runs, how long it is.
struct Line { double x=0.,y=0.,z=0.,yaw=0.,span=8.; int kind=0; bool Wide() const { return span>11.5; } };   // Wide: the 16 m models (gevel/LijnLang...), else those of 8 m
inline double Rope(double u,double span) { return -(span>11.5?.78:.42)*(1.-u*u); }          // how much lower the rope hangs there; u: -1 to 1 from hook to hook
// All lines between these houses. `clear`: is the air over this point free (no rails, no bridge, no crossing)?
std::vector<Line> Hang(const std::vector<Front>& fronts,const std::function<bool(double x,double y,double z)>& clear);

struct Body { double x=0.,y=0.,z=0.,wx=0.,wy=0.,wz=0.,vz=0.,size=.4; bool foot=true; int who=0; };        // w: where it was a moment ago
enum class Does : uint8_t { Bounce, Brush, Fly };                // he lands on it and it throws him up; it waves; the wash flies away with him
struct Event { Does what; int line,who; double strong,x,y,z; };
struct State { double kick=0.,dip=0.,rate=0.,bare=-1.; int times=0; double last=-99.; };                    // dip: how far the rope is pushed down (metres); bare: until when it is empty
class Ropes
{
public:
    void Set(std::vector<Line> all) { lines=std::move(all); states.assign(lines.size(),State{}); }
    // One step. launch: how fast he himself goes up now, 0 when nothing throws him.
    void Step(double dt,const std::vector<Body>& bodies,std::vector<Event>& out,double& launch);
    bool Awake(int k) const { const State& s=states[size_t(k)]; return s.kick>.001 || std::abs(s.dip)>.001 || std::abs(s.rate)>.001; }
    std::vector<Line> lines; std::vector<State> states; double now=0.;
};
}
