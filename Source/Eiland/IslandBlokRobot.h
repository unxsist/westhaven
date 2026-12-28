#pragma once
// The body of the block robot, and of the block car that it folds out of: eighteen stiff pieces and where each of them is at any moment. The car is the robot
// lying on its belly: when he presses the button it gets up on its feet, the cabin with him in it slides up its back and becomes the head, the nose becomes its
// breastplate and the front wheels hang on its back. The same sums the other way round make it a car again. No engine, no game: Tests/BlokRit.cpp looks at it.
#include <cstdint>

namespace island::blok::robot
{
enum Deel : uint8_t { Bekken,Borst,Neus,Kop,ArmL,ArmR,OnderL,OnderR,DijL,DijR,ScheenL,ScheenR,VoetL,VoetR,WielVL,WielVR,WielAL,WielAR,Delen };
const char* Naam(int deel);                                   // as its model is called
int Zoek(const char* naam);                                   // -1: none of these

struct Plaats { double x=0.,y=0.,z=0.,q[4]={0.,0.,0.,1.}; };   // ahead, right, up, metres from the ground under its middle; the turn as x, y, z, w
Plaats Na(const Plaats& a,const Plaats& b);                   // first b, then a
Plaats Terug(const Plaats& a);
void Draai(const double (&q)[4],const double (&v)[3],double (&uit)[3]);

enum class Daad : uint8_t { Niets,Stomp,Pak,Gooi };
// Everything that says how it stands.
struct Stand
{
    double vouw=1.;                                           // 0 the car, 1 the robot
    double snel=0.,fase=0.;                                   // metres a second over the ground, + = ahead; and where it is in its stride, 0 to 1
    double los=0.,vz=0.,klap=0.;                              // 0 to 1: off the ground; how fast it goes up; how deep it is in its knees
    double leun=0.,bocht=0.;                                  // leans forward, and into a bend, radians
    double kijk=0.,knik=0.;                                   // its head: to the right, down
    Daad daad=Daad::Niets; double deed=0.,hoog=0.; int hand=1;      // what its fist does, how far that is (0 to 1), how high it strikes (radians), and which one: 1 right, -1 left
    double draagt=0.;                                         // 0 to 1: something in its hands, over its head
    double dans=0.,maat=0.;                                   // 0 to 1: it dances; and which beat of it
    double zwaai=0.,nee=0.;                                   // 0 to 1: it waves; it shakes its head
    double tijd=0.;                                           // seconds: it breathes
    double rol=0.;                                            // metres: how far its wheels turned
    double grond[2]={0.,0.};                                  // how much higher the ground is under its left and its right foot
};
constexpr double Heup=2.15,Knie=1.22,Enkel=.30,Wijd=.52;      // how high its joints are when it stands straight, and how far its legs are from the middle
constexpr double Wiel=.60,Lang=5.35,Auto=4.55;                // the radius of its wheels, how tall it is, and how long it is as a car
constexpr double Romp=1.15;                                   // so much room it needs round its middle
constexpr double Wijdst=1.5;                                   // and with its arms: in the great world nothing of it goes into a wall
void Recht(Plaats (&uit)[Delen]);                             // standing up straight, as its pieces are drawn
void Houding(const Stand& s,Plaats (&uit)[Delen]);
double Pas(double snel);                                      // strides a second at that pace (both feet once)
void Zit(const Plaats (&d)[Delen],double (&uit)[3]);          // the top of his seat, in its head
void Handen(const Plaats (&d)[Delen],double (&uit)[3]);       // the middle between its two fists: there it holds what it carries
}
