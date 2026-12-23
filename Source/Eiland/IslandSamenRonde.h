#pragma once

// A game for all of them together: tag, hide and seek, who is there first, football. The server is the referee (Referee): it knows who
// joins, whose turn it is and when it ends, and it hands the whole of it (Round) to everybody all the time, so that both screens change
// at the same moment and nobody can miss the start. What somebody sees and does in it is IslandSamenPret.h.
// Nobody loses: when the time is up it is over for all of them, with a cheer. No engine in here.
#include <array>
#include <cstdint>

namespace island
{
namespace samen
{
enum class Fun : uint8_t { None, Tag, Hide, Dash, Ball, Fight, Count };      // Fight: snowballs, or balloons full of water
// Asks: a picture on the screens of the others. Ready: he who seeks counts, the lamps go one by one. Plays. Over: cheering.
enum class Phase : uint8_t { Asks, Ready, Plays, Over, Count };

struct Round
{
    uint8_t id=0;                                  // 0: there is none
    Fun sort=Fun::None;
    Phase phase=Phase::Asks;
    uint8_t lead=0;                                // who is it, who seeks, or who asked; in a fight who was hit last
    uint8_t turn=0;                                // hide and seek: how many have been the seeker already; in a fight: goes up with every hit
    uint8_t in=0,said=0,done=0;                    // one bit for each child: who joins, who has answered, who is found or has arrived
    uint8_t what=0;                                // what else he chose: which place, which ball
    uint32_t from=0,till=0;                        // the clock of the server: when this phase began, and when it ends
    double x=0.,y=0.,z=0.;                         // where it is
    std::array<uint8_t,8> points{};                // tag: how often he tagged; hide: how many he found; dash: 1 for the first, 2 for the second; ball: goals; fight: how often he hit
    bool Has(int slot) const { return id && slot>=0 && slot<8 && (in>>slot&1u); }
    int Count() const { int n=0; for(int i=0;i<8;i++) n+=in>>i&1u; return n; }
    bool operator==(const Round&) const=default;
};

class Referee
{
public:
    Round round;
    // `present`: one bit for each child that is there. All of these come from a packet: any number may be nonsense.
    bool Ask(int slot,int sort,int what,double x,double y,double z,uint32_t now,int present);
    void Says(int slot,int id,bool yes,uint32_t now,int present);
    void Point(int slot,int id,int what,int who,uint32_t now);
    void Gone(int slot,uint32_t now);
    void Tick(uint32_t now,int present);
    static double Lasts(Fun sort,Phase phase);     // seconds
private:
    uint32_t calm=0;                               // tag: until then nobody can be tagged again
    std::array<uint32_t,8> shot{};                 // fight: when he hit last
    uint8_t last=0;                                // the number of the last one
    void Enter(Phase phase,uint32_t now);
    int Next(int after) const;                     // whose turn it is after him
};
constexpr uint32_t Breath=2500u;                   // milliseconds that whoever was just tagged stands still, and the others run
}
}
