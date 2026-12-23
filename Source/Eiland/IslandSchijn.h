#pragma once

// The great lamps that he aims himself. Where such a beam reaches the clouds stands a picture as big as a hill: a whale, a star, a heart. All the islands see it,
// so a friend at the other end of the world looks up and knows where he is. Another picture with every push; it goes on burning when he walks away, and when
// two pictures find each other they dance. Whoever is caught in a beam glitters. Part of Game.werf (IslandWerf.h). No engine types.
// Pictures: IslandSchijnShow.cpp; models: Tools/werf/schijn.py.
#include <array>
#include <cstdint>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Schijn
{
    struct V { double x=0.,y=0.,z=0.; };
    struct Foot_ { double x,y,z,yaw; };                                                  // on what it stands, and where it looks before anybody touched it
    static constexpr int Lamps=6,Pictures=8,Friends=8;
    static const Foot_ Feet[Lamps];                                                      // two at the rocket, one at the pier, the airfield, the marina and the oil rig
    static constexpr double Axle=1.62,Step_=.20,Behind=1.40,Cloud=235.,Low=-.10,High=1.28,Burns=300.,Reach=2.3,Close=64.,Wide=.030;      // Cloud: how high the clouds lie; Wide: how fast the beam grows, m per m
    enum Picture_ : int { Whale, Star, Heart, Rocket, Dog, Dino, Octo, Crown };
    struct Lamp { double yaw=0.,pitch=.75,toYaw=0.,toPitch=.75,left=0.,lit=0.,slide=9.,shown=0.,heard=9.,fastYaw=0.,fastPitch=0.,saidYaw=0.,saidPitch=0.; int picture=0; bool his=false,guest=false; };      // left: how long it burns yet; lit: how bright, 0 to 1; slide: since the last picture; shown: how far the picture is there; heard: since a friend said where it points, and how fast it goes over there
    std::array<Lamp,Lamps> lamps;
    int mine=-1; double since=9.;                                                        // the one he stands at
    double told=0.,keys=0.; int changes=0; bool gone=false;                              // gone: the models are not there, so nothing stands here

    V Way(int i) const;                                                                  // where the beam goes, length one
    V From(int i) const;                                                                 // the middle of the glass
    bool Paints(int i) const;                                                            // it reaches the clouds, and is on
    double Far(int i) const;                                                             // how long the beam is
    V Sky(int i) const;                                                                  // the middle of the picture
    V Stands(int i) const;
    int Near(const Game& g) const;                                                       // which lamp he can take, or -1
    bool Use(Game& g,Werf& w);
    void Leave(Game& g,Werf& w,Pose& p);
    static void Stand(Game& g);

    // Two pictures side by side: which two, and how long already.
    int one=-1,two=-1,meets=0; double together=0.;
    // In the light: his friends 0 to 7, he himself 8. Since when, or below zero.
    std::array<double,Friends+1> bathes; int caught=0;
    Schijn() { bathes.fill(-1.); }

    enum class Say : uint8_t { On, Slide, Meet, Catch };
    struct Event { Say what=Say::On; double x=0.,y=0.,z=0.; int which=0; bool his=false; };
    std::array<Event,16> ring; int events=0;
    void Tell(Say what,const V& at,int which=0,bool his=false) { ring[size_t(events&15)]={what,at.x,at.y,at.z,which,his}; ++events; }

    enum Kind_ : int { Aims=80, Lights=81 };                                             // Werf::Note::kind: ten times a second while he aims; and what must arrive: it goes on burning by itself
    void Hear(int kind,int which,double a,double b,double c);
    void Greets(const Game& g,Werf& w) const;                                            // for who comes in later
    void Step(Game& g,Werf& w,const Control& c,double dt);
private:
    void Say_(Werf& w,int i,int kind) const;
    double wait=0.; int held=0;                                                           // 1: on to the next picture, -1: back
};
}
