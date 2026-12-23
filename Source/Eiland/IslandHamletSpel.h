#pragma once
// What stands on the squares of the hamlets and answers whoever touches it: drums and toadstools to jump on, floats, ice pipes, jars and flowers that sound when he comes
// past, gongs and horns that answer each other, a seesaw, frogs that spit water, a fire that burns in colours. No engine types (IslandHamletShow.cpp draws and sounds it).
// The rules: it answers at once; the third time a little different; what he played comes back by itself a moment later; and two together get more than twice as much.
#include <cstdint>
#include <span>
#include <vector>

namespace island { struct Block; }
namespace island::hamlet
{
enum class Toy : uint8_t { Drum, Mushroom, Jelly, Gong, Horn, Shell, Buoy, Ice, Key, Tulip, Wheel, Seesaw, Pump, Swing, Fire, Jar, Honk, Count };
// One of them. note: half tones above the lowest of its kind; group: those that belong together.
struct Play { Toy kind; double x,y,z,yaw,size; int note,group; };
std::span<const Play> Plays();
double TopOf(const Play& p);                                    // where he stands on it, metres above its foot
void Solid(std::vector<Block>& out);                            // what of them stops him or carries him
double WideOf(const Play& p);                                   // half as wide as what he can touch
// Whoever can touch something: he himself is number 0, his friends follow.
struct Hand { double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.; bool press=false,foot=true; int who=0; };
// How a toy stands now, for the drawing.
struct State { double squash=0.,rate=0.,swing=0.,sway=0.,turn=0.,spin=0.,open=0.,glow=0.,flow=0.,tilt=0.,lean=0.; double last=-99.; int by=-1,times=0; uint32_t on=0; int colour=0; };
enum class Says : uint8_t { Tone, Boom, Horn, Together, Launch, Drop, Spray, Flame, Echo };
// Something to hear and see. strong 0..1.5; own: he did it himself; alone: it does it by itself (the echo).
struct Event { Says what; int toy; int note; double strong; bool own,alone; };
class Playground
{
public:
    Playground();
    // One step. `launch`: how fast he himself goes up now (0: he stays), and `aside`, `along` which way he is thrown.
    void Step(double dt,std::span<const Hand> hands,std::vector<Event>& out,double& launch,double& throwX,double& throwY);
    void Heard(int toy,int who);                                // a friend pressed the key at this toy
    int Within(double x,double y,double z) const;               // the toy he can use with the key here, or -1
    const State& Of(int toy) const { return states[size_t(toy)]; }
    std::vector<int> told;                                      // toys where he pressed the key: to be told to the others, then emptied
    double now=0.;
private:
    struct Kept { double at; int toy; };                        // what he played last
    struct Group { std::vector<Kept> tune; std::vector<Kept> echo; double begin=0.; double rest=-99.; int rounds=0; double hit=-99.; int who=-1; int toy=-1; double joined=-99.; int first=0,count=0; };
    struct Late { double at; int toy; int what; };              // something that comes in a moment: the answer of a horn, the melon on the seesaw
    void Hit(int toy,int who,double strong,double dx,double dy,std::vector<Event>& out,bool alone=false);
    std::vector<State> states; std::vector<Group> groups; std::vector<Late> later; std::vector<std::pair<int,int>> heard;
    std::vector<std::vector<int>> cells; double cellX=0.,cellY=0.;
};
}
