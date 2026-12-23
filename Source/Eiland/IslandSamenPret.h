#pragma once

// A game for all of them together, from his own side: what he may do now, where the arrow points, whether he has tagged, found or
// arrived. The server is the referee (IslandSamenRonde.h) and says who is it and when it ends; this is what it means for this child.
// Kind on purpose: whoever is it runs a little faster the longer it takes, whoever is behind gets the wind in his back, somebody who
// hides well is given away bit by bit, a child is helped sooner than his father, and nobody loses anything. No engine in here.
#include <array>
#include <vector>
#include "IslandSamenRonde.h"

namespace island
{
class Game;
struct Control;

// Hide and seek: what he can look like.
enum class Guise : uint8_t { None, Crate, Bush, Barrel, Hay, Snowman, Present, Duck, Cone, Count };

struct Romp
{
    // ---- Put in before every step by whoever has the line.
    samen::Round round;                            // what the server says
    int slot=-1;                                   // which one he is
    double clock=0.;                               // of the server, in milliseconds
    std::array<bool,8> grown{};                    // who of them is a father

    // ---- What it means for him.
    bool In() const { return round.Has(slot); }
    bool Is(samen::Fun f) const { return In() && round.sort==f; }
    bool It() const { return In() && round.lead==slot && (round.sort==samen::Fun::Tag || round.sort==samen::Fun::Hide); }      // he chases, or he seeks
    bool Plays() const { return In() && round.phase==samen::Phase::Plays; }
    bool Counts() const { return Is(samen::Fun::Hide) && It() && round.phase==samen::Phase::Ready; }                           // his hands are before his eyes
    bool Hiding() const { return Is(samen::Fun::Hide) && !It() && (round.phase==samen::Phase::Ready || (Plays() && !(round.done>>slot&1))); }
    bool Out() const { return Is(samen::Fun::Hide) && Plays() && !It() && (round.done>>slot&1); }                              // found: he helps seeking
    bool Frozen() const { return frozen; }
    double Left() const;                           // seconds until this part ends
    double Age() const;                            // and since it began

    Guise guise=Guise::None;                       // what he looks like
    double pace=1.;                                // how much faster or slower he runs: read by Game::Stroll
    struct Aim { bool on=false; int who=-1; double x=0.,y=0.,z=0.,far=0.; } aim;      // what the arrow points at
    // Hide and seek: how much of each of them is given away. 1: it giggles. 2: prints that lead there. 3: the arrow. 4: a beam of light.
    std::array<int,8> hint{};
    int tagged=-1;                                 // who is about to be tagged: in reach

    // ---- What there is to say to the server, and what happened, for the ears and the eyes. Emptied by whoever reads them.
    struct Say { int what,who; };
    std::vector<Say> says;
    enum class What : uint8_t { Begins, Count, Go, Tagged, Found, Turn, Arrives, Hurry, Dresses, Over, Off, Hit };
    struct Moment { What what; int who=-1,by=-1; };
    std::vector<Moment> moments;

    void Step(Game& g,Control& c,double seconds);  // before the rules of the game: it may take the buttons
    bool Busy() const { return In() && round.phase!=samen::Phase::Asks; }
    // A fight: two forts of straw opposite each other, the same on every island because the land decides, and everybody's place behind his own.
    struct Fort { double x=0.,y=0.,z=0.,yaw=0.; } forts[2];
    Fort Stand(int who) const;
    int Side(int who) const { int n=0; for(int i=0;i<who;i++) n+=round.in>>i&1; return n&1; }
    int Behind() const;                            // how many hits the best of them is ahead of him
    bool Built() const { return built; }
    static constexpr int Umpire=98;                // whose the forts are, for the toy box
    static bool Fits(const Game& g,Guise what);    // a snowman only in the snow, hay in the field

private:
    samen::Round old;
    bool frozen=false;
    double tagAt=-1.e9,said=-1.e9,lost=0.;
    int counted=-1;
    void Changed(Game& g);
    void Tag(Game& g,double seconds);
    void Hide(Game& g,Control& c,double seconds);
    void Dash(Game& g,double seconds);
    void Fight(Game& g,Control& c,double seconds);
    void Build(Game& g);
    bool built=false; int struck=0;
};
}
