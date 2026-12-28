#pragma once
// What Bouwbot can build on the island of blocks: eight drawings of blocks, the picture of each for its book, and the place where one fits. No engine; Tests/BlokBot.cpp plays with it.
#include "IslandBlokIn.h"

namespace island::blok
{
enum class Bouwsel : uint8_t { Huis,Kasteel,Vuurtoren,Brug,Schip,Raket,Kip,Glijbaan,Count };      // the number stands in his file: append only
constexpr int Bouwsels=int(Bouwsel::Count);
constexpr uint8_t Laat=255;                                    // this cell stays as it is

// A drawing: `breed` to the right, `diep` away from him, `hoog` up. Layer 0 takes the place of the ground he walks on, so a door has no threshold.
struct Tekening
{
    int breed=0,diep=0,hoog=0; std::vector<uint8_t> cel;
    Tekening(int b,int d,int h): breed(b),diep(d),hoog(h),cel(size_t(b*d*h),Laat) {}
    bool In(int i,int j,int k) const { return unsigned(i)<unsigned(breed) && unsigned(j)<unsigned(diep) && unsigned(k)<unsigned(hoog); }
    uint8_t At(int i,int j,int k) const { return In(i,j,k)?cel[size_t((k*diep+j)*breed+i)]:Laat; }
    void Zet(int i,int j,int k,uint8_t s) { if(In(i,j,k)) cel[size_t((k*diep+j)*breed+i)]=s; }
    void Doos(int i0,int j0,int k0,int i1,int j1,int k1,uint8_t s) { for(int k=k0;k<=k1;k++) for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) Zet(i,j,k,s); }
    void Muren(int i0,int j0,int k0,int i1,int j1,int k1,uint8_t s) { for(int k=k0;k<=k1;k++) for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) if(i==i0 || i==i1 || j==j0 || j==j1) Zet(i,j,k,s); }
};
const Tekening& TekeningVan(int bouwsel);

// Where it comes: the cell of the middle of its front edge in layer 0, and in how many quarter turns it stands. `draai` 0: it goes away from him to the east.
struct Plaats { int i=0,j=0,k=0,draai=0; bool operator==(const Plaats&) const=default; };
Cel Van(const Tekening& t,const Plaats& p,int i,int j,int k);  // a cell of the drawing on the island
void Kader(const Tekening& t,const Plaats& p,Cel& van,Cel& tot);      // all of it, from and up to and including

struct Bezet { double x,y,r; };                                // something that stands there and may not be built in: a ride
// The nearest good place to (x,y), metres from the corner of the island: flat enough, nothing of his own under it, not at the gate, no chest and no ride in it. False: nowhere near.
bool Zoek(const Grond& g,int bouwsel,double x,double y,double z,int draai,const std::vector<Bezet>& bezet,Plaats& uit);
// Everything that has to happen there, in the order in which a robot does it: from the top down what is in the way, from the bottom up what carries it, and then the thing itself.
void Lijst(const Grond& g,int bouwsel,const Plaats& p,std::vector<Ruil>& uit);

constexpr int Prent=208;                                       // its picture in the book, so many points wide and high: 0xAARRGGBB, empty around it
void Teken(int bouwsel,std::vector<uint32_t>& uit);
void Teken(const Tekening& t,std::vector<uint32_t>& uit,double az,double op);      // from another side
}
