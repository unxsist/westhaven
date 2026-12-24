#pragma once

#include "IslandSim.h"
#include <cstdint>
#include <memory>
#include <vector>

// The people who live in the towns, without the engine. Everybody has a front door, and a day of his own that comes round every twelve
// minutes: out of the house, along the shop windows, into a shop, to a chair on a terrace or a bench, a talk on the square, and home again.
// The day is a timetable that is made once, on a thread of its own, while the game goes on: where he is follows from the clock, so two games
// that share a clock see the same people. What happens on the way (he is greeted, somebody crosses his path, a car comes, rain) only holds
// him up or hurries him; at the next stop he is on time again. At night and in the rain they stay indoors behind the next door they come to.
namespace island
{
struct Burgers
{
    static constexpr double Day=720.;       // seconds, after that he does the same again
    enum class Sort : uint8_t { Home, Shop, Window, Chair, Bench, Stall, View, Square, Count };
    // Where somebody can be: put down while the world is built (Offer), or found by the planner. `yaw`: where whoever is there looks;
    // of a door: where the house looks. `id`: which front it is (1 to 16 a shop, 17 to 20 a home), or which chair at the table.
    struct Spot { Sort sort=Sort::Home; double x=0.,y=0.,z=0.,yaw=0.; int id=0; double wide=1.; int table=-1; };
    enum class Does : uint8_t { In, Walk, Stand, Look, Talk, Sit, Chat, Buy, Ring, Wait };
    enum class Kin : uint8_t { Alone, Couple, Child, Kids, Old, Jogger, Pram, Dog };
    struct Track { float x,y,z,run,left,right; };                          // a place on his way, and how far he can go aside there
    struct Zebra { double x=0.,y=0.,z=0.,yaw=0.,half=0.; };                     // yaw: along the street
    struct Over { int zebra=-1; float from=0.f,to=0.f; };                // his way goes over it between these metres
    struct Seat { float x=0.f,y=0.f,z=0.f,yaw=0.f,ax=0.f,ay=0.f; };      // his own place, and where he comes from on his way to it
    struct Leg {
        double from=0.,to=0.;                // seconds of his day
        Does does=Does::Walk;
        int spot=-1;                         // the place, or of a way the door where it ends
        int first=0,last=0; double length=0.;      // in `tracks`
        int over=0,overs=0;                  // in `crossings`
        bool runs=false;
        Seat seat[3];
    };
    struct Group {
        int town=0,first=0,count=1,legs=0,many=0; Kin kin=Kin::Alone; uint32_t luck=0; double pace=1.3,shift=0.; bool shelter=false;     // shift: when his day begins; shelter: has an umbrella
        // Now.
        int leg=0; double at=0.,rate=0.,wait=0.,stayed=0.; bool near=false; int crossing=-1,door=-1; double owed=0.;      // door: the one that is open for them; owed: time that has not been lived yet (far away they move every other picture)
    };
    struct One {
        int group=0,nth=0; uint8_t who=0;            // 0 a man, 1 a woman, 2 a child
        double luck=0.;
        // Now.
        double x=0.,y=0.,z=0.,yaw=0.,pace=0.,side=0.,stuck=0.,px=0.,py=0.,file=0.,brake=1.,drift=0.,on=0.; Does does=Does::In;      // px, py: where he was when his place was last worked out; file: 1 where two do not fit beside each other and walk one behind the other; brake: no faster than whoever walks slowly ahead; drift: how fast he goes aside; on: where his way goes, whatever he does on it
        bool seen=false,runs=false,stairs=false;
        bool held=false;                             // the game does something else with him: his day stands still
    };
    struct Leaf { int spot=-1; double open=0.; bool wanted=false; };      // a front door that is open now
    // What stands in the world, to make the days with: a copy, for the thread.
    struct World { std::vector<Block> walls; std::vector<Spot> spots; double share=1.; bool draw=false,stroll=true; };
    struct Plan {
        std::vector<Spot> spots; std::vector<Track> tracks; std::vector<Zebra> zebras; std::vector<Over> crossings;
        std::vector<Leg> legs; std::vector<Group> groups; std::vector<One> all;
        struct Line { float x0,y0,x1,y1; int part; bool zebra; }; std::vector<Line> web;        // all ways, for whoever wants to look at them (World::draw)
        int nodes=0,links=0,lost=0; double seconds=0.,took[4]={};                   // how the planning went
    };
    static std::shared_ptr<Plan> Make(const World& world);

    // What he and the world do at this moment.
    struct See {
        double now=0.;                       // the clock that everybody shares
        Pose him; bool foot=true; double hour=12.,rain=0.;
        const Pose* cars=nullptr; int many=0;                                 // the traffic round him
        bool apart=false; double eyeX=0.,eyeY=0.;      // one looks at the town from somewhere else (a photo, the title, a story): then they live there
        double look=0.;                      // which way he looks
        double X() const { return apart?eyeX:him.x; }
        double Y() const { return apart?eyeY:him.y; }
    };
    std::vector<Spot> offered;               // while the world is built
    std::shared_ptr<Plan> plan;
    std::vector<Leaf> leaves;
    std::vector<int> walked;                 // zebras with somebody on them: there the traffic waits
    void Take(std::shared_ptr<Plan> made);
    void Step(double dt,const See& see);
    bool Wants(const Group& g,const See& see) const;      // does he like to be outside now?
    double Reach=170.;                       // so far round him they are looked after picture by picture

private:
    double global=0.; int beat=0; struct Near { float x,y,z; int group,one; }; std::vector<Near> close;      // whoever stands or walks about, in the order of x
    void Place(Group& g,double dt,const See& see);
    bool Hidden(const Group& g,const See& see) const;
    int LegAt(const Group& g,double at) const;
    double Along(const Leg& l,double at) const;
    double On(const Leg& l,double s,double& x,double& y,double& z,double& yaw,double& left,double& right) const;
};
}
