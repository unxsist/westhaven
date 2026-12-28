#pragma once

// The control tower of the airfield. A lift goes up to a room of glass with a gallery round it, a double slide full of air goes down again. With the great button
// two fire engines make a gate of water over the runway: whoever drives or flies through it gets a feast. And whoever flies close past the glass makes the tower
// shake: they duck, papers fly out, and the third time the tower answers with everything it has. Part of Game.werf (IslandWerf.h). No engine types.
// Pictures: IslandTorenShow.cpp; models: Tools/werf/toren.py, with the same numbers.
#include <array>
#include <vector>

namespace island
{
class Game;

struct Toren
{
    struct V { double x=0.,y=0.,z=0.; };
    static constexpr double X=at::VX(313.),Y=at::VY(57.),Below=3.,Deck=23.5,Ring=7.,Room=4.6,LiftX=X+3.4,LiftY=Y+7.95;                  // its middle, the floor up there, the gallery, the glass, the lift
    static constexpr double GateX=at::VX(318.),LineY=at::VY(0.),GateY=25.5,Nozzle=Below+4.3,High=Below+18.5,Lasts=32.;                               // the gate of water: between the two engines, from the mouth of the hose to its top
    static void Stand(Game& g);
    static V Down(int lane,double u);                                                   // the slide: lane 0 or 1, from 0 to 1
    static constexpr double Lane=.86;

    static constexpr const char *Button="torenboog",*Radio="torenradio",*Glass="torenkijker";      // its nooks
    double t=1e6; int count=0;                                                          // since the gate went on
    bool On() const { return t<Lasts; }
    double Force() const { const double a=t/2.4,b=(Lasts-t)/3.,k=a<b?a:b,u=k<0.?0.:k>1.?1.:k; return u*u*(3.-2.*u); }      // 0 to 1
    static V Drop(int side,double u,double force);                                      // along the arch of one engine: 0 at the hose, 1 where it meets the other one
    void Open(Game& g,bool tell);
    int calls=0; void Call(Game& g);                                                    // into the microphone: every friend hears it, wherever he is, and the airfield answers
    double ducks=9.; int past=0,through=0;                                              // since somebody shot past the glass, how often that was, how often somebody came through the gate
    double Shakes() const { return ducks<2.2?(1.-ducks/2.2)*(1.-ducks/2.2):0.; }

    enum class Say : uint8_t { Gate, Through, Past, Call };
    struct Event { Say what=Say::Gate; double x=0.,y=0.,z=0.; int which=0; bool his=false; };
    std::array<Event,8> ring; int events=0;
    void Tell(Say what,double x,double y,double z,int which=0,bool his=false) { ring[size_t(events&7)]={what,x,y,z,which,his}; ++events; }

    enum Kind_ : int { Opens=6 };                                                       // Werf::Note::kind
    void Hear(int kind,int which,double a,double clock);
    void Step(Game& g,double dt);
private:
    struct Track { V at; bool known=false; double quiet=0.; }; std::array<Track,9> tracks;      // his own ride and his friends: where they were
    double rests=0.;                                                                     // before the men in the tower do it again by themselves
};
}
