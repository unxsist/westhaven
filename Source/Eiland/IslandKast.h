#pragma once

// The two game boxes in the arcade of his ship. One world on both screens, 32 by 24 dots: things fall out of the sky and his ride catches them. Eight, and it takes off
// to the next world: stars and a rocket, fish and a boat, ice creams and a fire engine, eggs and a dinosaur, and round again a little faster. Nothing can be lost: what
// he misses bounces. With a friend on the other box they stand in one sky and fill it together. With nobody there it plays by itself, to be looked at.
// Everything that falls follows from the number of the world and its clock, so that two games on two computers show the same. No engine types: Tests/Kast.cpp.
#include <array>
#include <cstdint>

namespace island
{
class Game; struct Control;

struct Kast
{
    static constexpr int Wide=32,High=24,Boxes=2,Goal=8,Worlds=4,Falls=64;
    static constexpr double Ground=9.,ScreenY=-12.722,ScreenZ=Ground+1.32,StandY=-13.42,Aside=.60;       // metres of the ship; he looks south
    static double BoxX(int box) { return box?-10.55:-12.05; }
    struct Crew { bool here=false; double x=16.,v=0.,beam=9.,glad=9.,heard=9.,want=16.; };               // one a box: where his ride is, in dots; since his beam; since he caught something
    std::array<Crew,Boxes> crew;
    int mine=-1; double at=0.;                       // the box he stands at himself
    int world=0,caught=0; double tau=0.,launch=-1.,quiet=99.;                                           // the clock of this world; seconds of taking off; since anybody played
    std::array<unsigned char,Falls> done{};          // what fell: 1 caught, 2 bounced (by its number, round and round)
    int bonks=0,catches=0,launches=0,hens=0,beams=0; int lastBy=0; double lastX=0.,lastZ=0.;             // for the sounds and the others
    std::array<std::uint8_t,Wide*High> dots{};       // the picture: numbers of Paint
    static const std::uint8_t Paint[16][3];

    bool On() const { return mine>=0; }
    bool Played() const { return crew[0].here || crew[1].here; }
    bool Begin(Game& g,const char* nook,double x);
    void Keys(Game& g,Control& c);
    bool Step(Game& g,const Control& c,double dt);
    void Around(double dt);
    void Stop(Game& g);
    void Follow(int box,double x,double clock,int its,int count);                                       // a friend tells how it is with him
    void Beam(int box);                                                                                  // his ride reaches up
    void Draw();
    // What falls: number k of this world.
    double Pace() const { const int w=world<8?world:8; return 4.6+.45*w; }
    double Gap() const { const int w=world<8?world:8; return 1.05-.05*w; }
    int Column(int k) const; bool Hen(int k) const { return k%9==7; }
    double Drop(int k) const { return (tau-1.1-k*Gap())*Pace(); }                                        // dots under the top
private:
    int missed=0; bool use=false,jump=false;
    void Drive(Crew& he,double side,double dt);
    void Fall(double dt);
    void Next();
};
}
