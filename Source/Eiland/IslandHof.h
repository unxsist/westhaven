#pragma once
// The play gardens on the open lawns between the streets of both cities (models: Tools/gevel/speeltuin.py): a dragon to walk over, a whale to walk into, a maze, the
// table of a giant, a pirate ship. Where there is room for one, which one, and what stands in it to play with. No engine types: IslandHof.inl draws them,
// Tests/Hof.cpp walks through them.
#include <cstdint>
#include <span>
#include <vector>
#include "IslandHamlets.h"

namespace island::hamlet { struct Play; struct Hand; }
namespace island::hof
{
// (x, y): the middle of its edge on the side of the street, z: its lawn is .05 higher; yaw: towards the street; r: half as wide as it is; (mx, my): its heart.
struct Garden { const char* model; double x,y,z,yaw,r,mx,my; int town; };
std::span<const Garden> Gardens();
std::vector<Garden> Places();                               // every spot where there is room for one (Tests/Kabel.cpp chooses from them)
bool Reached(int town,double x,double y,double r,const double* yaw=nullptr);       // is there a way from the pavement to a garden so large, here? yaw: to one of its four openings, when it looks that way
struct Visitor { bool child; double x,y,z,yaw; const char* does; };
std::vector<Visitor> Visitors();                            // the parents and children who are always there
bool Taken(double x,double y,double more=0.);               // one of them lies here, or the path to it
// From the pavement to its steps: flat stones, and now and then a toadstool that glows in the dark.
struct Way { std::vector<hamlet::Tread> stones; std::vector<hamlet::Lamp> lamps; int garden=-1; };
const std::vector<Way>& Ways();
void Toys(std::vector<hamlet::Play>& out,int group);        // group: the first number that is free

// Every garden answers whoever comes down its slide: the whale spouts, the dragon blows a ring of smoke, the train whistles. At the top it greets him; every third
// time it does more; and when two slide close behind each other, all of them at once. Where nobody has slid for a while it does it a little by itself, so that he sees
// from the street that it lives. Every PC works it out itself from where everybody stands: nothing is sent (IslandHofShow.cpp draws it).
enum class Act : uint8_t { Smoke, Spout, Petals, Steam, Bell, Bubbles, Shower, Frogs, Rainbow, Whistle, Fanfare, Rain, Count };
struct Mouth { int garden; Act act; double x,y,z,dx,dy,dz; };
std::span<const Mouth> Mouths();
struct Slide { double tx,ty,tz,ex,ey,ez; };                 // its top and its end; tz of -1.e9: no slide
std::span<const Slide> Slides();                            // as many as there are gardens
enum class Why : uint8_t { Top, Down, Third, Both, Self };
struct Reply { int garden; Why why; double strong; bool own; int times; };       // own: he did it himself (or together with somebody)
class Wonders
{
public:
    Wonders();
    void Step(double dt,std::span<const hamlet::Hand> hands,std::vector<Reply>& out);
    double Blows(int garden) const { return each[size_t(garden)].blow; }         // 0: still, 1: as after one slide, 1.6: with the two of them
    int Times(int garden) const { return each[size_t(garden)].times; }
    double now=0.;
private:
    struct One { double blow=0.,left=0.,self=0.,greeted=-99.,down=-99.; int by=-1,times=0; double top[9]; };
    std::vector<One> each;
    void Blow(int garden,Why why,double strong,double lasts,bool own,std::vector<Reply>& out);
};
}
