#pragma once
// The same traffic for two. On one sofa they look at one street, and often they sit in one car: the red taxi, the bus that waits for them and
// the green light have to be the same on both halves. The cars are the same ones anyway, with the same numbers on the same roads; so one of
// the games leads, the other lets them drive along (IslandTrafficSamen.cpp), and tells which ones he has knocked over himself.
//   Who leads: for whoever rides along the game of the one who drives, and otherwise the lowest number of those who are near.
//   What changes places does so where he does not see it: behind him, far away, or while the picture has just jumped.
//   What one of them drives over (a lamp post, a fence, a bang) falls in both games.
//   Everything that follows from the clock alone (boats, planes, who walks where in town, the lamps) is the same because the clock is: whoever is behind goes along with who is ahead.
// No engine. Without friends nothing of this does anything.
#include "IslandSim.h"
#include "IslandSamenWoord.h"
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace island
{
class RoadNetwork;

struct Verkeer
{
    static constexpr double Told=430.;             // metres round whoever leads that he tells about
    static constexpr double Joins=260.,Parts=330.; // so near to each other they share their traffic, and until so far
    struct Friend { int who=-1; Pose p; double halfL=.3,halfW=.3; bool foot=true,road=true; int host=-1; };       // host: whose ride he sits in
    struct Eye { double x=0.,y=0.,z=0.,yaw=0.,half=.9; };        // the lens, where it looks and half of how wide it looks, in radians

    int leader=-1;                                 // the friend whose traffic it is here; -1: his own
    double leapt=0.;                               // seconds that everything may still change at once: he has just come here
    bool follows=false;                            // somebody lets his cars go along with these
    // For the tests and for the log.
    int heard=0,led=0,strange=0;
    double Known(int car) const { return size_t(car)<known.size()?known[size_t(car)]:-9.; }      // when the leader last told about it
    std::vector<Pose> bangs;                       // a friend has just run into a car here: for the ear, emptied by whoever plays it

    void Step(Game& g,RoadNetwork& r,const std::vector<Friend>& all,const Eye& eye,double dt,bool stands=false);      // stands: there is a menu before his game
    void Alone(RoadNetwork& r);
private:
    struct Post { int who=-1; double at=0.; std::string bytes; };
    std::deque<Post> post; double next=0.,leading=0.,x=0.,y=0.;       // x, y: round where the leader tells
    std::vector<double> known;                     // when the leader last told about this car
    struct Wreck { int car=-1,by=-1; double at=-9.,tried=0.,speed=0.; Pose from,to,now; }; std::vector<Wreck> wrecks;      // cars that a friend has knocked over
    std::vector<int> pushed;                       // cars that he knocked over himself, until they are in their lane again
    size_t round=0; Pose was{}; uint32_t stamp=0; size_t stamped=0; double sweep=0.,stood=0.;
    double seen[Words::Friends]{},ahead[Words::Friends]{};
    void Clock(Game& g,double dt);
    void Tell(Game& g,RoadNetwork& r,const std::vector<Friend>& all);
    void Hear(Game& g,RoadNetwork& r,const Eye& eye,double dt);
    void Read(Game& g,RoadNetwork& r,const Eye& eye,const Post& p,double late);
    void Wrecks(RoadNetwork& r,const Words& w);
    void Breaks(Game& g);
    int broke=-1,blew=-1; std::vector<int> echo;     // what fell here because it fell there is not told again
    double boom=-9.,boomX=0.,boomY=0.;
    bool Mine(const Game& g,int car) const;
};
}
