#pragma once
// Regenboogbaai (wijk): the fishing hamlet at the head of the cove below the mountain road. From the road along the water a wide boardwalk goes down and follows
// the cliff over the sea; round the corner lie the coloured wooden houses. At the end of the pier stands the harbour light with its bell: who rings it is waved
// at by the whale that lives in the cove. No engine types: the same on every computer. IslandRegenboog.inl draws it, IslandRegenboogShow.cpp lets it live,
// Tests/Regenboog.cpp walks and drives there. Metres; x east, y south, z above the sea; angles in radians.
#include "IslandSteiger.h"
#include <cstdint>
#include <span>
#include <vector>

namespace island::regenboog
{
constexpr double Deck=1.45,Broad=2.3;
constexpr double PleinX=-2097.,PleinY=-1586.,Round=9.;                              // the round deck where the nets hang and the fish is sold
constexpr double LichtX=-2079.,LichtY=-1515.;                                       // the harbour light; it looks back at the village
constexpr double BelX=LichtX-1.73,BelY=LichtY-.30;                                  // the rope of the bell
constexpr double StaartX=-2057.,StaartY=-1494.;                                     // where the tail comes up
const steiger::Works& Works();                                                      // jetty 0: along the cliff, 1: the quay, 2: the pier, 3: up the slope, 4: round the light
struct Boat { const char* model; double x,y,yaw,half,wide; };                       // it lies in the water beside the boards and rocks
const std::vector<Boat>& Boats();
struct Thing { const char* model; double x,y,yaw; int sort; };                      // on the boards: 0 nets and fish, 1 a stall, 2 flowers, 3 lobster pots
const std::vector<Thing>& Things();
void Build(Game& game);
bool Taken(double x,double y,double within);

// The bell and the whale. One ring: she lifts her tail out of the water and waves three times. Ring while she waves (or two together): she slaps it on the
// water, and blows a fountain when she has gone under.
struct Someone { double x=0.,y=0.,z=0.; };
enum class Does : uint8_t { Ring, Rise, Wave, Slap, Spout, Gone };
struct Event { Does what; int who; };
class Whale
{
public:
    void Step(double dt,std::span<const Someone> who,std::vector<Event>& out);
    double up=0.,sway=0.,lean=0.;                                                   // how far her tail is out, 0 to 1; to the side; how far she lays it over (1 flat on the water)
    double back=0.;                                                                 // how far her back is up, 0 to 1
    double swing=0.;                                                                // of the bell, radians
    int waves=0,rings=0;
private:
    enum class State : uint8_t { Deep, Up, Waving, Down, Blow } state=State::Deep;
    double t=0.,wait=-1.,push=0.; bool again=false; bool near_[9]{};
};
}
