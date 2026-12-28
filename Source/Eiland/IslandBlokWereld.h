#pragma once
// His own island of blocks while he plays on it: what stands where now, his body, what he points at, the row in his hands, and what just happened. Only who
// draws it, tests it or moves it reads this; the game itself knows IslandBlok.h.
#include "IslandBlok.h"
#include "IslandBlokIn.h"
#include "IslandBlokBot.h"
#include "IslandBlokKar.h"
#include "IslandBlokVolk.h"

namespace island::blok
{
const Grond& Basis();                                          // the island as it came. Made once
const std::vector<int>& Kisten();                              // where its chests stand

// A gate: he goes in at one and comes out of the other. x, y and z in the world, in the middle of its threshold; `yaw` is the way he looks when he comes out of it.
struct Doorgang { double x,y,z,yaw,half,hoog; };
const Doorgang& Tuin();                                        // in his garden
const Doorgang& Hier();                                        // on the island

enum class Wat : uint8_t { Weg,Zet,Terug,Kist,Kan,Heet,Veer,Plons,Poort,Hulp,Rol,BotZet,BotWeg,BotKlaar,BotBloem,BotHoi,BotNee,BotJa,Boek,BotGooi,BotHaal,Dier,Aai,Hoi,Ja,Wijs,Tril,Boem,KarKomt,KarIn,KarUit,KarRolt,KarStoot,KarBel };      // Kan: that cannot be done here. Bot: what Bouwbot does (IslandBlokBot.h). Dier: an animal says something (soort: which); Aai: it is stroked; Hoi, Ja: somebody of the village waves or nods; Wijs: he points to chest `soort`; Tril, Boem: the block that goes boom
struct Gebeurd { Wat wat; uint8_t soort; double x,y,z; };      // metres from the corner

constexpr int Vakken=9;
struct Wereld
{
    Grond g; Voeten v; bool vers=true;                         // vers: his body has to be put where he is first
    std::array<uint8_t,Vakken> rij{Gras,Plank,Steen,Glas,WolRood,WolGeel,WolBlauw,Lamp,KristalRoze}; int vak=0; bool muur=false;
    uint32_t open=0;                                           // the chests he opened, a bit each

    // What he points at, and where a block would come. Found anew every picture.
    Raak raak; bool wijst=false,recht=false,kan=false; Cel plek; bool toren=false,langs=false,brug=false;       // recht: exactly in the middle of the picture; toren: under his own feet, up he goes; langs: over an edge before his feet; brug: that is what this stroke is doing
    double wacht=0.; bool wasWeg=false,wasZet=false,wasTerug=false,bezig=false; int slag=0; double terugt=0.;
    Cel laatst{-9,-9,-9}; int laatstKant=0;

    std::vector<std::vector<Ruil>> stappen;                    // to undo: everything he did with one press belongs together
    // For whoever draws: every change in a row, and what happened. Both only grow; `eerder` counts what was cut off at the front. `heel`: another island altogether.
    std::vector<Ruil> log; size_t eerder=0; unsigned heel=1;
    std::vector<Gebeurd> gebeurd; size_t gebeurdEerder=0;
    unsigned stempel=0;
    double sinds=99.;                                          // seconds since he dug or built
    double hulp=99.;                                           // and since R helped him
    bool spring=false;                                         // the jump was asked for in this picture
    Bot bot;                                                   // and who helps him
    Volk volk;                                                 // who lives there
    Kar kar;                                                   // the mine cart
    std::vector<Boem> boem; double knalt=0.;                   // blocks that tremble; and a chain goes on
    void Steek(int plek1,double duur=1.7);
    void Knal(int plek1);
    std::string BewaarLeven() const; bool LeesLeven(const std::string& b);      // Bouwbot's buildings and the wool of the sheep, in a store of their own
    std::string Bewaar() const; bool Lees(const std::string& bytes);
    static std::string Bewaar(const Grond& g,const std::array<uint8_t,Vakken>& rij,int vak,uint32_t open);      // from any thread

    void Zet(int plek1,uint8_t soort,std::vector<Ruil>* bij);
    void Meld(Wat w,uint8_t soort,double x,double y,double z);
    void Richt(const Handen& h);
    void Handel(const Handen& h,double dt);
    void Leeft(double dt);                                     // what goes on by itself: trembling blocks
    bool Weg(const Cel& c,bool nieuw);
    bool Bouw1(const Cel& c,bool omhoog);
    bool Terug();
    int KistBij(double x,double y,double z,double ver) const;     // the nearest chest that is still shut: its number, or -1
    void Open(int kist);
    int Knop() const;                                          // what the button would do here: 1 a chest, 2 the book of Bouwbot, 3 an animal or somebody of the village, 4 the mine cart, 0 nothing
    uint8_t Hand() const { return rij[size_t(vak)]; }
};
constexpr double Bereik=6.;                                    // so far his arms reach
}
