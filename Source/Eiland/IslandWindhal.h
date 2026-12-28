#pragma once

// The wind hall: the eastern hangar of the old airfield stands open, and in it blows a wind so strong that he lies on it. In a tube of glass he floats on his belly,
// goes up and down and round, somersaults, and dances with whoever floats beside him. Outside stands a great wheel: whoever turns it makes the wind harder, a ring
// of light higher every time; and after the fourth a siren sounds, the roof opens and everybody in the tube is blown out into the sky, over the airfield, and comes
// down on a parachute. Alone it works as well: with every third somersault the man at the wheel makes it harder for him. How hard it blows and when the roof goes
// open are told once and go by one clock, so friends see the same. Part of Game.werf (IslandWerf.h). No engine types. Pictures: IslandWindhalShow.cpp; models: Tools/werf/windhal.py.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Windhal
{
    struct V { double x=0.,y=0.,z=0.; };
    // ---- The hangar, its door to the south (+y), and in the back of it the tube.
    static constexpr double X=at::VX(-176.),Y=at::VY(-54.),Half=18.4,Top=20.,Floor=3.06,CX=X,CY=Y-4.,R=4.4,Net=Floor+.62,High_=13.4,WheelX=CX+7.4,WheelY=CY+6.2,DoorHalf=9.2,DoorHigh=11.6,Lid=4.9;
    static constexpr int Hardest=4;
    static void Stand(Game& g);

    // ---- The wind: how hard, and since when the siren sounds.
    int power=1,stamp=0,whose=0; double turned=99.,fired=-1e6,now=0.; bool gone=true;                     // gone: the models are not there, so nothing stands here (IslandWindhal.inl says when they are)
    static constexpr double Siren=2.6,After=2.2;
    double Fires() const { const double f=now-fired; return f>=0. && f<Siren+After?f:-1.; }              // seconds since it began to sound, or -1
    double Open() const;                                                               // how far the roof is open, 0 to 1
    static double Rises(int power) { constexpr double h[]={0.,2.1,4.3,6.7,9.2}; return h[power<0?0:power>Hardest?Hardest:power]; }      // how high it carries him over the net

    // ---- He floats.
    static constexpr double Hop=.9;
    bool in=false; double t=0.,shot=-1.; V at,v,start; double yaw=0.,spin=0.,flip=9.,still=9.; int flips=0,trips=0; bool held=false;
    bool Floats() const { return in && t>=Hop; }
    double Turned() const;                                                             // his somersault, 0 to 1
    int with=-1,meets=0; double together=0.;                                           // who dances with him

    enum class Say : uint8_t { Wheel, Siren, Beep, Shot, In, Flip, Bump, Meet, Out };
    struct Event { Say what=Say::Wheel; double x=0.,y=0.,z=0.; int which=0; bool his=false; };
    std::array<Event,16> ring; int events=0;
    void Tell(Say what_,const V& p,int which=0,bool his=false) { ring[size_t(events&15)]={what_,p.x,p.y,p.z,which,his}; ++events; }

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, Wheel, In };
    Offer Near(const Game& g) const;
    bool Use(Game& g,Werf& w);                                                         // true: he is in the wind
    void Tumble(Game& g,Werf& w);
    void Leave(Pose& p) const;                                                         // beside the door of the tube
    enum Kind_ : int { Blows=100, Shoots=101 };                                        // Werf::Note::kind; Blows: this hard now, for the so manieth time; Shoots: the siren, at this moment of the clock
    void Hear(int kind,int which,double a,double b,double clock);
    void Greets(const Game& g,Werf& w);
    void Step(Game& g,Werf& w,const Control& c,double dt);
private:
    void Harder(Game& g,Werf& w,bool his);
    double said=-1.; bool ended=true;
};
}
