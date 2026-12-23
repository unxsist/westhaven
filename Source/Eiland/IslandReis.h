#pragma once
// The voyage of the cruise ship: she casts off from the quay, backs out of the bay, sails a round trip past the volcano and
// comes home by herself. No engine types.
//
// Everything on board always counts in the places of the ship AT HER BERTH (the "berth" places: LinerX, LinerY): the decks, the
// stairs, the slides and he himself never move in the simulation. Only what is DRAWN moves: Out() gives where a berth
// place is in the world now, In() the other way round. So nothing on board can shake, slide away or be left behind.
#include <vector>

namespace island
{
struct SeaWay                         // the line she follows, a point every Step metres
{
    static constexpr double Step=10.;
    struct Spot { double x,y,yaw,left,right,bend; };        // yaw: where the bow points; left/right: how far aside she may go there; bend: 1/m
    std::vector<Spot> astern,ahead;
    static Spot On(const std::vector<Spot>&,double s);
    static double Long(const std::vector<Spot>& w) { return double(w.size()-1)*Step; }
};
const SeaWay& TheSeaWay();            // made the first time somebody asks

struct Voyage
{
    enum Stage : int { Moored, Casting, Astern, Ahead, Berthing };
    static constexpr double Casts=11.,Berths=7.;           // seconds: lines off and gangways in; and out again
    static constexpr double Half=26.,Length=366.;
    int stage=Moored, trips=0, horns=0;
    double clock=0.;                  // seconds in this stage
    double s=0.,speed=0.;             // metres along the course, metres a second
    double surge=0.,veer=0.;                   // metres a second squared
    double side=0.,drift=0.;          // metres to starboard of it, and how fast that changes
    double helm=0.,wish=.55;          // the wheel -1..1 as the rudder feels it; the telegraph 0..1
    double x=0.,y=0.,yaw=0.;          // where her middle is, and how far she has turned from how she lies at the quay
    double heel=0.,nod=0.,heave=0.;   // roll and pitch in radians, metres: from the swell and the turn
    double gang=1.;                   // the gangways: 1 out, 0 in
    double turning=0.;                // radians a second
    double sea=0.;                    // seconds of swell so far

    Voyage();
    bool Away() const { return stage==Astern || stage==Ahead; }              // off the quay: Out() and In() do something
    bool Loose() const { return stage!=Moored; }                             // nobody can walk ashore
    bool Cast();                      // leave (only from the quay); true when she does
    void Step(double dt,double wheel,double telegraph,double strong);         // wheel -1..1, telegraph -1..1 changes the wish
    double Left() const;              // metres still to go, 0 at the quay
    double Gone() const;              // 0..1 of the trip
    void Out(double& px,double& py,double& pz) const;                        // berth place -> world
    void In(double& px,double& py,double& pz) const;                         // world -> berth place
    void OutFlat(double& px,double& py) const;                               // without roll and pitch
    static bool Within(double px,double py,double pz);                       // is this berth place on board (hull, decks, balconies)
    static bool Round(double px,double py,double more);                      // berth place inside the line of her hull, `more` metres round it
    bool Hits(double px,double py,double more) const;                        // world place inside her hull, `more` metres round it

    // For two screens: whoever cast off tells, the other follows without a jerk.
    struct Word { int stage; double s,speed,side,helm,wish,clock; };
    Word Tell() const { return {stage,s,speed,side,helm,wish,clock}; }
    void Hear(const Word&,double age);
private:
    void Place();
    double late=0.,lateSide=0.;       // still to be caught up after the last word
};
}
