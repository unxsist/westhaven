#pragma once
// Bouwbot: a small robot of blocks with a chest for a belly. He lives on the island of blocks, goes along with whoever walks there, brings a flower now and then, and builds what is
// chosen in his picture book, block by block, on the place that is pointed at; and he can take it away again, so that everything is as it was. No engine: Tests/BlokBot.cpp.
#include "IslandBlokPlan.h"
#include <string>

namespace island::blok
{
struct Handen; struct Wereld;

// One thing that he built, or is building: what, where, and every block that changed for it.
struct Bouwwerk
{
    uint8_t wat=0; Plaats waar; std::vector<Ruil> ruil;
    bool weg=false;                                            // it has to go again
    size_t n=0;                                                // so far he is with it: blocks that stand; when it goes, blocks that are still there
    bool klaar=false,begonnen=false; bool Af() const { return klaar && !weg; }
};

struct Bot
{
    enum class Doet : uint8_t { Wacht,Loopt,Plukt,Geeft,Vliegt,Bouwt,Juicht };
    static constexpr double Vlucht=.34;                        // so many seconds a block is on its way from his belly to its place
    static constexpr int Weghalen=Bouwsels;                    // in his book: after the eight buildings the broom

    bool is=false;                                             // he is there to be seen
    double x=0.,y=0.,z=0.,yaw=0.,snel=0.;                      // metres from the corner of the island, z above the sea
    double maat=0.;                                            // 0 to 1: he comes and goes with a plop
    double vlucht=0.;                                          // 0 to 1: how far his propeller has come out of his head
    double tijd=0.,pas=0.,juicht=0.,nee=0.,hoi=0.,kijk=0.,knik=0.,strekt=0.,klep=0.;      // for the drawing: his clock, his steps, joy, no, a wave, where his head turns, his arms before him, the lid of his chest
    uint8_t hand=0; double hx=0.,hy=0.,hz=0.; bool bloem=false;      // the block that he holds, or that flies out of his belly, and where it is; a flower he holds himself
    Doet doet=Doet::Wacht;
    bool boek=false;                                           // his book is open
    int kiest=-1;                                              // what was chosen in it: now the place is pointed at
    Plaats plek; bool kan=false; int aan=-1;                   // where it would come; and which building is pointed at with the broom
    std::vector<Bouwwerk> werk;                                // all of it, the oldest first
    unsigned stempel=0;                                        // another number when there is something new to keep
    unsigned gebouwd=0;                                        // so many he finished since the game began

    void Stap(Wereld& w,const Handen& h,bool hij,const std::vector<Bezet>& bezet,double dt);      // once a picture. hij: the player is on foot among the blocks
    bool Bezig() const { return Beurt()>=0; }
    double Deel() const;                                       // how far he is with what he is doing, 0 to 1
    bool bij=false;                                            // he stands close by, and the player looks at him
    void Snel() { pluk=0.; }                                   // the flower now: for the films
    std::string Bewaar() const; bool Lees(const std::string& b);
private:
    bool Bij(const Wereld& w,const Handen& h) const;
    int Beurt() const;                                         // the first one that is not ready
    void Wijst(Wereld& w,const Handen& h,const std::vector<Bezet>& bezet);
    void Werkt(Wereld& w,double dt);
    void Gaat(Wereld& w,double tx,double ty,double tz,bool hoog,double tempo,double dt);
    void Plop(Wereld& w,double nx,double ny,double nz);
    void Kap(size_t meest);
    double klok=0.,wacht=0.,pluk=75.,vast=0.,vz=0.,ruststap=0.,plop=0.,naar_[3]={},was_[3]={},vorig=0.,wachtte=0.; bool begroet=false,wasWeg=true,wasZet=true; int lopend=-1; std::vector<size_t> later; size_t gooi=0; double aanloop=0.;
    unsigned lot=77041u; double Lot(double lo,double hi) { lot=lot*1664525u+1013904223u; return lo+(hi-lo)*double(lot>>8&0xffffu)/65535.; }
};
}
