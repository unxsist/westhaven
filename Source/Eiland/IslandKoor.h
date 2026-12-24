#pragma once

// The choir in the shop windows of his ship. Behind every window on the promenade sleep five little figures with eyes: books, socks, rolls, lollies, slices of pizza,
// presents. They wake up when somebody stands before them and do as he does; one press of the button and they sing Vader Jacob. The next window falls in two bars later, so
// that whoever runs from window to window makes a canon through the whole street, and two children make it twice as fast. No engine types: Tests/Koor.cpp.
#include <array>
#include <vector>

namespace island
{
struct Koor
{
    enum Sort : int { Boek, Sok, Brood, Lolly, Pizza, Doos, Sorts };
    struct Window { int side; double y; Sort sort; };                                        // side -1: on the west side; y in metres of the ship, its middle
    static constexpr int Count=12, Heads=5, Song=32, Entry=8, Rounds=2;                      // beats of the song; the canon falls in every two bars
    static constexpr double Beat=.40, Step=.94, SillX=9.30, SillZ=9.5;                       // seconds a beat; metres between two of them; where they stand
    static const Window At[Count];
    struct Voice { bool on=false; double start=0.,till=0.; double pressed=9.; };             // in beats of the clock; seconds since he pressed
    struct Tone { int window,head,half; double length; };                                    // half tones from C, length in beats
    std::array<Voice,Count> voice;
    double clock=0.;
    int parties=0,together=0;                        // how often four of them came to sing at once; how many sing now
    std::vector<Tone> tones;                         // what begins in this step

    // One press: they fall in, or they are quiet again. True when they sing from now on.
    bool Press(int window);
    void Friend(int window,bool on,double sung);     // the same of a friend, who tells how many beats they have sung there
    void Around(double dt);
    bool Singing(int window) const { return window>=0 && window<Count && voice[size_t(window)].on; }
    double Sung(int window) const { return clock-voice[size_t(window)].start; }
    static int Nearest(double x,double y,double reach);        // the window somebody stands at (metres of the ship), or -1
    static double HeadY(int window,int head) { return At[window].y+(head-2)*Step; }
private:
    void Hold();
};
}
