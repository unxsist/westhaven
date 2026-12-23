#pragma once

// The second seat: what there is to do for whoever rides along. He presses the same buttons as the one at the wheel, and they work on the ride
// that he sits in: horn, siren, winch, presents, a hop. And he has something of his own: on a fire engine the water cannon, which he aims with the
// mouse; in everything else what he throws out of the window: snowballs when there is snow, water balloons when there is not.
//
// What he does is a state, not an event: it goes along in everything that is told of him (IslandSamen.h), so a packet that gets lost does nothing.
// Everybody works out the water for himself, from where the ride is and where he points: so the fires go out in both games.
// Nobody gets hurt by it: water makes people laugh, and a ball falls apart before it is there.
#include <array>
#include "IslandBody.h"

namespace island
{
struct Control;
struct Model;
class Game;
struct Helper
{
    using Point=body::Vec;
    static constexpr int Most=8;
    enum Bit : unsigned char { Horn=1, Hop=2, Work=4 };
    struct Ask { unsigned char bits=0; double yaw=0.,pitch=0.; };          // where he points: along the world, and up; radians
    enum class Toy : unsigned char { None, Jet, Ball };
    static Toy ToyOf(const Model& ride);
    static Point Nozzle(const Model& ride);                                // where the water leaves it, as the ride sees it
    // What he looks at, from these eyes: at most `reach` metres away. And which way that is, seen from another place.
    static Point Target(const Game& g,const Point& eye,double yaw,double pitch,double skip=1.5,double reach=52.);
    static void Toward(const Point& from,const Point& goal,double& yaw,double& pitch);
    // How steep something has to leave, this fast and falling so hard, to come down there. Too far: as far as it goes.
    static double Steep(double far,double up,double speed,double falls);

    // ---- He rides along: what he asks for. `yaw` and `pitch`: where he looks.
    Ask Press(const Control& c,double yaw,double pitch,double dt);
    // ---- He is at the wheel and somebody rides along.
    void Hear(int who,const Ask& ask);                                     // every picture, for everybody who sits with him
    int With() const { int n=0; for(double t:here) n+=t>0.; return n; }       // how many ride along with him
    bool Works() const { for(int i=0;i<Most;i++) if(here[size_t(i)]>0. && are[size_t(i)]&Work) return true; return false; }     // and one of them holds `Work` down
    void Mix(const Game& g,Control& c,double dt);                          // before Game::Step: their buttons are his
    int pressed=-1; double since=9.; Bit what=Horn;                        // whose hand it was just now, and what he pressed

    // ---- The water, of everybody who works a cannon. Told again every picture, and gone when that stops.
    static constexpr double Speed=27.,Falls=12.;                           // of the water, and how fast it bends down
    struct Jet {
        bool on=false,told=false;
        Point from,go,to;                                                  // the nozzle, how fast it leaves, and where it comes down
        double yaw=0.,pitch=0.,lift=0.,flight=1.,age=0.;                   // where he points, how steep the barrel stands for that; seconds that the water is on its way
        double vx=0.,vy=0.;                                                // of the ride
        double grown=0.;                                                   // how far it reaches already: it starts at the nozzle
        double laugh=0.; bool wets=false;                                  // it hits something that takes notice
    };
    std::array<Jet,Most+1> jets{};                                         // the last one is his own
    void Aim(int who,const Point& from,double yaw,double pitch,double vx,double vy);
    void Step(Game& g,double dt);
    double soaked=0.;                                                      // somebody's water falls on him: 1, and then it dries

    // ---- Out of the window. False: his arm is still busy.
    bool Throw(Game& g,const Point& from,const Point& goal,double vx,double vy,double vz);
    int thrown=0; double arm=0.;

    void Forget() { *this=Helper(); }
private:
    std::array<unsigned char,Most> were{},are{};
    std::array<double,Most> silent{},here{};
    double hold[2]{},low[2]{},hopped=0.,horned=0.;
    void Rain(Game& g,int who,Jet& j,double dt);
};
}
