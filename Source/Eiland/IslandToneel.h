#pragma once

// On stage: in the theatre of his cruise ship and on the open stage at her stern he is the star himself. Left and right make him dance along the boards,
// up is a leap and a turn, down is a bow, and the jump key is magic. Every key answers at once, and the golden stars round the frame light one by one while
// the hall gets warmer: with the last of them comes the grand finale. Nothing can go wrong and nobody has to wait. No engine types: Tests/Toneel.cpp.
#include <array>

namespace island
{
class Game; struct Control;

struct Toneel
{
    enum Act : unsigned char { None, Step1, Leap, Bow, Magic, Acts };
    static constexpr int Stars=22, Tricks=6;
    struct Stage { double y,z,half,foot,ground; };           // the line he dances on, the boards, how far to each side, and where he steps down
    static const Stage Places[2];                            // 0 the theatre, 1 the open stage at the stern

    int place=-1;                                            // on which stage he is, below zero: on none
    double at=0.;                                            // since when
    double x=0.,going=0.;                                    // along the boards (+ is east, right for whoever watches), and how fast
    Act act=None; double t=0.,time=1.; int kind=0;           // what he does, how far, how long it takes, and which of its sorts
    double hop=0.,spin=0.,lean=0.,idle=9.;                   // his feet above the boards, his turn, his bow; how long he has done nothing
    int steps=0,leaps=0,bows=0,tricks=0,landings=0;          // counts, for whoever makes sounds of them
    double warm=0.;                                          // how glad the hall is, 0..1
    double finale=-1.; int finales=0;                        // seconds into the grand finale, below zero: none
    double lastTold=9.; int together=0;                      // how often a friend did the same at the same time
    struct Heard { int who=-1; Act act=None; double ago=9.; }; Heard friends[4];

    bool Begin(Game& g,const char* nook);
    void Keys(Game& g,Control& c);
    bool Step(Game& g,const Control& c,double dt);           // true: he is on stage, nothing else moves him
    void Around(double dt);
    void Does(int who,Act what);                             // a friend on the same stage
    int Lit() const { return finale>=0.?Stars:int(warm*Stars+1.e-6); }
    bool On() const { return place>=0; }
    void Stop(Game& g);
private:
    bool use=false,jump=false,up=false,down=false;
    double wants=0.;                                         // a key pressed while he was still busy
    Act next=None; std::array<Act,3> before{};
    void Do(Act what,double way);
};
}
