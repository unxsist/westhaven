#pragma once
// De Draak, the rollercoaster of the fair: one closed line of steel over the beach and the bay, and two trains that run
// on nothing but gravity, a chain and brakes. The line comes from Tools/park/track.py (IslandCoasterLine.inl), so that
// what he rides, what he sees and what the tests measure are one and the same. Plain arithmetic, no engine.
#include <vector>

namespace island
{
class Game;

// A place on the line, where the hearts of the riders pass: a metre above the rails. Ahead and up are what they feel.
struct TrackPoint { double x,y,z, fx,fy,fz, ux,uy,uz; };
namespace Dragon
{
    constexpr double Heart=1.;           // of the riders above the rails
    constexpr double Spine=1.;           // the big tube below the rails
    constexpr double Half=1.25;          // the train and its rails, from the middle
    constexpr int Cars=6;                // the first one wears the head of the dragon, and he sits right behind it
    constexpr double Gap=2.75;           // from car to car
    constexpr double Chain=3.6;          // up the hill, m/s
    constexpr double Stop=14.6;          // where the middle of the train stands in the station, metres along the line
    constexpr double Hold=-31.;          // and where the other one waits: on the brakes, this far before the start of the line
    constexpr double DeckZ=3.98;         // the platform
    enum class On : unsigned char { Station, Curve, Lift, Crest, Drop, Splash, Climb, Over, Hill, Loop, Hop, Turn, Cork, Rise, Ledge, Cave, Brakes };
}
double DragonLength();
TrackPoint DragonAt(double s);           // any s, it wraps
Dragon::On DragonPart(double s);
double DragonFind(Dragon::On part);      // where that part begins
struct Beam { double ax,ay,az,bx,by,bz,r; };
std::vector<Beam> DragonPillars();

struct CoasterTrain
{
    enum Phase : unsigned char { Open, Closing, Out, Braked, Coming } phase=Open;
    double s=0., v=0., a=0.;             // the middle of the train, its speed and what it gains
    double clock=0.;                     // seconds in this phase
    double bars=0.;                      // 0 up, 1 down
    int rounds=0;
    double Car(int k) const { return s+((Dragon::Cars-1)*.5-k)*Dragon::Gap; }     // car 0 is the head
};

struct Coaster
{
    CoasterTrain trains[2];
    int chains=0, splashes=0, flashes=0, stops=0, leaves=0;      // counters: a new value is a new sound or picture
    int splashed=0, flashed=0;                                   // which train that was
    Coaster();
    // `his` is the train he sits in, or -1; `waits` keeps the train in the station for him; `blocked`: somebody stands on the track there.
    // `mates`: a bit for each train in which a friend sits.
    void Step(double dt,int his,bool waits,bool blocked,unsigned mates=0u);
    int Standing() const;                // the train in the station with its bars up, or -1
    bool Free(int train) const;          // the hill is clear for it
};
}
