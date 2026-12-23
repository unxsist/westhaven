#pragma once
// Something with two on foot: a high five, a hug, dancing, hand in hand, on his father's back, throwing a ball, a picture together.
// Who, what and since when: that is here, the same on both PCs. How it looks (where each stands and where the hands are) is made out of
// just that by leven's IslandDuo.h. Nobody is ever held: whoever walks on, jumps or presses the button is free at once.
#include <array>
#include <cstdint>
#include <vector>
#include "IslandSamen.h"

namespace island
{
class Game;
struct Control;

struct Twosome
{
    // The numbers of leven's EDuo.
    enum class Does : uint8_t { None, Five, Hug, Dance, Hands, Piggyback, Ball, Swing, Selfie, Count };
    enum Means : uint8_t { Begins, LetsGo, Throws };
    struct Place { double x=0.,y=0.,z=0.,yaw=0.; };

    Does what=Does::None; int with=-1;
    bool first=false;                  // he asked; with a piggyback: he carries, and hand in hand: he leads
    uint32_t began=0;                  // the clock of the server
    Place me,you;                      // where both stood when it began
    double off=-1.;                    // seconds since one of them let go: then it is over in a moment
    bool throwing=false; uint32_t thrown=0; int throws=0;      // the ball is on its way since then; whose turn it is: `holds`
    bool holds=false;
    int moment=0;                      // counts everything that happens (a clap, a beat, the click of the camera): sound and sparks belong there
    bool click=false;                  // the picture is taken now

    // Told by the game before every step: the clock of the server, which one he is, whether he is a grown-up and which friends are.
    uint32_t clock=0; int slot=0; bool grown=false; std::array<bool,samen::Most> bigs{};
    std::vector<samen::Event> out;

    bool Busy() const { return what!=Does::None; }
    double Since() const { return double(int32_t(clock-began))*.001; }
    // The moment of the movement itself. A high five takes a run-up: the arms go up slowly while the picture comes round, and then it claps.
    static constexpr double Claps=.86;
    static double Moves(Does which,double t) { return which!=Does::Five?t:t<Claps?t*.467/Claps:t-Claps+.467; }
    double Flown() const { return double(int32_t(clock-thrown))*.001; }
    // He is on somebody's back, or is taken along by the hand: then he goes where the other one goes.
    bool Along() const { return Busy() && off<0. && !first && (what==Does::Piggyback || what==Does::Hands); }
    // With whom he could do something now: the nearest one on foot who stands within a few steps. -1: nobody
    int Near(const Game& g) const;
    bool Ask(Does which,int who,Game& g);       // he comes closer first when he has to
    void Let(Game& g);                          // enough
    void Hears(const samen::Event& e,Game& g);
    void Step(Game& g,Control& c,double dt);
    static double Long(Does which);             // seconds, or 0: until one of them lets go
private:
    bool Free(const Game& g) const;
    void Begin(Game& g);
    void Send(Means m);
    void Ends(Game& g);
    void Shows(Game& g,double looks,double t);
    Does wants=Does::None; int whom=-1; double tries=0.,said=0.,pushed=0.;
    int beat=0,flank=1; bool staged=false;
};
}
