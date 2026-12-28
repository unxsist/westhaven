#pragma once
// Who lives on the island of blocks besides Bouwbot: sheep, pigs, cows, hens, bees, cats, and the people of the village. They stand on what is there now, also when he changed it, walk
// about round their own place, look at him, come along when he has something tasty in his hand, and are glad to be stroked. A sheep that he strokes with a block in his hand gets wool of
// that. The people wave and nod, and point out where a chest is still shut; a cat walks there with him. No engine: Tests/BlokVolk.cpp.
#include "IslandBlokIn.h"
#include <string>

namespace island::blok
{
struct Wereld;
enum class Dier : uint8_t { Schaap,Varken,Koe,Kip,Bij,Kat,Mens,Aantal };

struct Wezen
{
    Dier dier=Dier::Schaap; uint8_t kleur=0;                   // a sheep: its wool; a person: which of them; else which of its colours
    double hx=0.,hy=0.,hz=0.,ruim=6.;                          // where it lives, and how far it goes from there
    bool is=false; double maat=0.;                             // it is there; and it comes with a plop
    double x=0.,y=0.,z=0.,yaw=0.,snel=0.,vz=0.;                // metres from the corner, z above the sea
    double tijd=0.,pas=0.,kijk=0.,knik=0.,eet=0.,zit=0.,blij=0.,hoi=0.,ja=0.,wijst=0.,wyaw=0.;      // for the drawing: its clock, its steps, where its head turns, down to the grass, sitting, joy, a wave, a nod, an arm that points and where to
    double dx=0.,dy=0.,rust=0.,vast=0.,zag=99.,stem=0.,zoekt=0.; bool gaat=false,volgt=false;
    int leidt=-1,mis=0; size_t pad=0; double wacht=0.,pas0=0.;      // a cat: to which chest it walks with him, and how far it is
};

struct Volk
{
    std::vector<Wezen> wie;
    int bij=-1; double kost=1.e9,kijkt=0.;                     // the one that he can stroke or speak to now; how far off that is, and where he looks
    std::vector<Cel> wijs; unsigned wees=0;                    // the way to the chest that somebody pointed at, and how often somebody did
    unsigned stempel=0;
    void Stap(Wereld& w,double px,double py,double pz,double pyaw,bool hij,double dt);      // once a picture; where the player is, and whether he walks there on his own feet
    bool Aai(Wereld& w);                                       // the button beside the one of `bij`
    std::string Bewaar() const; bool Lees(const std::string& b);      // the wool of his sheep
    std::vector<Cel> spoor;                                    // the way of the cat, a cell a metre
private:
    void Maak();
    bool Neer(const Wereld& w,Wezen& q,double x,double y,double z);
    void Loop(const Wereld& w,Wezen& q,double tx,double ty,double tempo,double dt);
    void Leidt(Wereld& w,Wezen& q,double px,double py,double dt);
    unsigned lot=90017u; double Lot(double lo,double hi) { lot=lot*1664525u+1013904223u; return lo+(hi-lo)*double(lot>>8&0xffffu)/65535.; }
};
bool Route(const Grond& g,const Cel& van,const Cel& naar,std::vector<Cel>& uit);      // a way over the blocks for somebody who steps up one and down three. van and naar: the empty cell his feet are in
double Lengte(Dier d); double Straal(Dier d);

// ---- The block that goes boom: a hit, and it trembles, swells, and is gone in a cloud of paper snow with everything loose round it. R brings it all back.
struct Boem { int plek=0; double tijd=0.,duur=1.7; };
}
