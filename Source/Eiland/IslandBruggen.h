#pragma once
// De overgangen: every bridge, viaduct, ford and tunnel of the country roads (RoadSpans, IslandShape.h) as the place it is: what stands there,
// what stops him, what moves, what there is to do. Everything follows the line of its road: when the road moves, the bridge moves with it.
// No engine types. IslandBruggen.inl draws it, IslandBruggenShow.cpp keeps it moving. Metres; x east, y south, z up; angles in degrees, yaw clockwise.
#include "IslandSim.h"
#include "IslandShape.h"
#include <string>
#include <vector>

namespace island::brug
{
// One thing that is drawn: /Game/Bruggen/SM_Bruggen<mesh>. Rows of the same mesh become instances.
struct Stuk { const char* mesh; double x,y,z,yaw=0.,pitch=0.,roll=0.,sx=1.,sy=1.,sz=1.; float ver=0.f; };      // ver: metres after which it is left out (0: never)
struct Licht { double x,y,z; float r,g,b,sterk,straal; bool altijd=false,kaal=false; double dx=0.,dy=0.,dz=0.; };        // a real lamp; altijd: by day too (in a tunnel); kaal: only its light, no glowing ball (it hangs before a front to light it up); dx, dy, dz: where it shines (all 0: straight down)
struct Vlak { double x,y,halfX,halfY,yaw; bool zand=false; };                        // nothing grows here; zand: and the ground stays the sand it is
// One thing that moves. The step moves it, the engine only copies its place.
struct Los {
    const char* mesh; double x,y,z,yaw=0.,pitch=0.,roll=0.,maat=1.,lx=1.,lz=1.; float ver=0.f;      // lx, lz: a rope is made longer along one side only
    float gloed=0.f;                 // how brightly it shines by itself, 0..1 (custom data 0)
    bool weg=false;                  // not there now
    double px=0.,py=0.,pz=0.,pyaw=0.,ppitch=0.,proll=0.;       // its place at rest
    void Rust() { px=x; py=y; pz=z; pyaw=yaw; ppitch=pitch; proll=roll; }
};
// What happened in this step, for sounds and splashes.
enum class Gebeurt : uint8_t { Klap, Plons, Fontein, Bel, Hoorn, Piep, Ratel, Tel, Knip, Blaas, Snurk, Krak, Juich, Schuim, Tover, Kreun, Fluit, Koer, Rinkel, Zang, Vuur, Lucht, Toon, Brom, Parel, IJs, Uil, Zeehond, Hap, Boer, Kwaak };
struct Geval { Gebeurt wat; double x,y,z,kracht=1.; int toon=0; };

// The line of one crossing.
struct Lijn {
    const RoadSpan* span=nullptr; const CountryRoad* weg=nullptr;
    double L=0.,rand=6.4;                                                           // how long, and half the deck
    double voor=0.,na=0.;                                                           // so far before its start and past its end the land does not carry the road yet: there the deck goes on
    std::vector<double> bult[2];                                                    // and where the land there lies higher than the line: so much higher the deck goes, for every metre from its head
    double kop[2]{0.,0.};                                                           // so much its head itself comes up to meet the bank, over the last `Aan` metres
    static constexpr double Aan=14.;
    double rug=-1.,rugHalf=0.,rugOp=0.;                                             // where a train passes close under it the deck rises a little: around `rug`, flat over 2 x rugHalf, `rugOp` high, and over `Glooi` metres down again
    static constexpr double Glooi=40.;
    bool bol=false;                                                                 // the back of an animal in the river: one smooth arch, `rugHalf` to both sides of `rug`
    double RugVer() const { return bol?rugHalf:rugHalf+Glooi; }                     // so far from `rug` it is level again
    double Rug(double s) const;
    double Bult(double s) const;
    // s metres from its start, `zij` to the right of the middle, `op` above the deck.
    Waypoint Op(double s,double zij=0.,double op=0.) const;
    double Koers(double s) const;                                                   // degrees
    double Helling(double s) const;                                                 // degrees, nose up
    double Boven(double s) const { return Op(s).z; }
    bool Waar(double x,double y,double& s,double& zij) const;                       // and back: where on it is this place?
};

// Two baskets on one rope: when one goes down, the other comes up.
struct Manden { int los[2]{-1,-1},touw[2]{-1,-1},lift[2]{-1,-1}; double boven[2]{},onder=0.,x[2]{},y[2]{}; };

// Eyes that follow him. `plek`: where they sit, in metres along the axes of the road (or of the head they sit in, `ouder`).
struct Kijk { int oog[2]{-1,-1},lid[2]{-1,-1},ouder=-1; Waypoint plek[2]{}; double kijkt=0.,bereik=120.; };
struct Schildpad { int kop=-1,vin[4]{-1,-1,-1,-1}; double x=0.,y=0.,yaw=0.; };
struct Touwtje { Waypoint vast; Waypoint aan; };          // a rope from a place that stays to a place on something that moves

struct Wad { bool aan=false; int water=-1,klok=-1,touw[2]{-1,-1},boot[3]{-1,-1,-1},zeehond[6]{-1,-1,-1,-1,-1,-1},zeekop[6]{},vogel[21]{},vlucht[21]{}; Wad() { for(int& v:vogel) v=-1; } };

// The drawbridge: two leaves, a barrier on both sides, two levers, and the ship that wants to go through. Everything lies along the road from `s`.
struct Klapbrug {
    bool aan=false; int lijn=-1; double s=0.,open=7.5,boom=19.5; int klap[2]{-1,-1},slag[4]{-1,-1,-1,-1},licht[4]{-1,-1,-1,-1},arm[2]{-1,-1},schip=-1;
    int muurBoom[2]{-1,-1},muurKlap[2]{-1,-1},muurSchip=-1,schepen=0,muurRand=-1,randen=0;                                   // numbers of walls that come and go
    std::vector<Waypoint> geul; double langs=0.;                                                          // the way of the ship, a point every three metres, and how long; its middle lies under the bridge
};
struct Papegaai { int kop=-1,vleugel[2]{-1,-1}; double x=0.,y=0.; };
// The tunnels: the troll in his hall, the sea behind the glass, the painted bird that flies along with him.
struct Tunnels { int trolkop=-1,trolkijk=-1,walvis[3]{-1,-1,-1},school[4]{-1,-1,-1,-1},rog=-1,vogel[2]{-1,-1},havik[2]{-1,-1}; double hal=0.,zee=0.; Waypoint vuur{}; };
// The Deltaboog: two glass balls that roll up inside the arch, and the bell on top with its two ropes.
struct Boog { bool aan=false; Waypoint m{}; double koers=0.; int bol[2]{-1,-1},hoep[2]{-1,-1},lijn[2]{-1,-1},bel=-1,touw[2]{-1,-1}; };      // lijn: which lift of the plan is its way
// Heads that turn to him (ruk: with a jerk, as birds do; duikt: it ducks when he comes near), runners along a railing that race him, a road that sings,
// and the snowman who takes off his hat.
struct Loer { int kop; double wijd; bool ruk,duikt; };
struct Loper { int los=-1,lijn=-1; double zij=0.,op=0.,tempo=30.; bool springt=false,kar=false; };
struct Tonen { int lijn=-1; double stap=10.; };
struct Groeter { bool aan=false; int kop=-1,hoed=-1,arm=-1,zwaai=-1; double x=0.,y=0.; };
struct Race { bool aan=false; int lijn=-1,rood[5]{-1,-1,-1,-1,-1},groen[5]{-1,-1,-1,-1,-1},naald[2]{-1,-1}; double start=0.,meter=0.; std::vector<int> beer; };
struct Touw { bool aan=false; int lijn=-1,gat=0; std::vector<int> vak; };       // gat: the piece without its middle plank
// On the beaches: shells that sound when he comes over them (a row of a tune), turtles that crawl from their nest to the sea.
struct Kruip { int los=-1; double x0=0.,y0=0.,x1=0.,y1=0.; double hoog[17]{}; };
struct Poort { double x,y,yaw,half; };            // where the traffic stops (RoadNetwork::Gate)
// An animal in the river with the road over its back: the course of the five swimmers, metre by metre, from above its mouth to below its tail.
struct Rivier {
    struct Punt { double x,y,z,yaw,half; };       // yaw: the way the water goes, degrees
    int lijn=-1,soort=0,kijk=-1,arm=-1,greep=0,zwem[5]{-1,-1,-1,-1,-1}; std::vector<Punt> pad; double kop=0.,staart=0.,eind=0.;      // so many metres down the course lie the mouth, the way out and the flags
};
struct Weggat { int weg; double van,tot; };       // here the asphalt is left out: something of our own lies there

struct Plan {
    std::vector<Lijn> lijn;                       // one for each RoadSpan, in the same order
    std::vector<Stuk> stuk;
    std::vector<Los> los;
    std::vector<Licht> licht;
    std::vector<Vlak> vlak;
    std::vector<Block> muur;
    std::vector<Stair> trap;
    std::vector<Winding> wentel;
    std::vector<Chute> lift;
    std::vector<Spot3> doe;
    std::vector<bool> klaar;                      // for each RoadSpan: this one is drawn here and not by FIslandBuilder::Spanned
    Manden manden;
    std::vector<Kijk> kijk;
    int parel=-1,duim[2]{-1,-1},zwaai=-1,ballon=-1,dolfijn[4]{-1,-1,-1,-1},cijfer[5]{-1,-1,-1,-1,-1};
    std::vector<Touwtje> touwen; std::vector<int> touwlos;
    Schildpad schildpad;
    Klapbrug klapbrug; Papegaai papegaai; Tunnels tunnels; Boog boog; Tonen tonen; Groeter groeter; Race race; Touw touwbrug; std::vector<Loer> loer; std::vector<Loper> loper; std::vector<int> reuzen; std::vector<int> noot; std::vector<Kruip> kruip; std::vector<Poort> poort; std::vector<Weggat> gat;
    Wad wad; std::vector<Rivier> rivier; std::vector<Basin> bekken;           // the water of the flood, for who swims
    const Lijn* Van(const char* naam) const;
};
const Plan& Overgangen();
bool Eigen(const RoadSpan& span);                 // drawn here
bool Eigen(const char* naam);
bool Aanloop(int weg,double langs);               // just before or after a crossing: the road lies on our deck there and not on the land
double Hoger(double x,double y);                   // how much higher the road lies there than its own line: at a bridge head that follows its bank (0 elsewhere)
bool Steekt(const Waypoint& midden,const Waypoint& a,const Waypoint& b,const Waypoint& c);      // would a block (its middle and three half edges) stand in the room that traffic or a train needs, in a tunnel too? For who puts big rocks on the land
void Zet(Game& game);                             // the walls, stairs, lifts and spots

// Keeps everything moving. One for the game; every player keeps his own.
struct Leven {
    std::vector<Los> los;
    std::vector<Geval> geval;                     // of the last step
    double tijd=0.;
    struct Toestand {
        double mand=1.,mandGang=0.,mandZwaai=0.,mandSlinger=0.,mandRatel=0.,geit=0.;       // the Fjordbrug
        double klapTijd=9.,parel=0.,zwaai=0.,kop=0.,rust=0.,duik[4]{9.,9.,9.,9.},duikS[4]{},duikZij[4]{}; int beurt=0;       // the islets
        double parelWas=99.,klapWas=99.,zwaaiSnel=0.,zwaaiHoek=0.,duikGang[4]{},weer=0.,telS=-1.; int geteld=0;
        double tij=-1.,zeelui=0.,vlieg[3]{9.,9.,9.},klokHoek=0.,klokGang=0.,trek[2]{9.,9.},klokWas=0.; int slagen=0;      // the Wadweg
        int fase=0; double faseTijd=0.,hef[2]{},boom=0.,hendel[2]{99.,99.},vaart=0.,opGeul=0.,toeter=4.,kleppen=0.,praat=-1.,napraat=0.,weerom=0.,vang=0.; int kant=-1,keer=0;      // the Palmenbrug
        double wakker=0.,snurk=2.,vuur=0.,zang=5.,nieuws=0.,vogel[2]{0.,0.},slag=0.;      // the tunnels
        struct Ren { double s=-1.e9,v=0.,fase=0.,ratel=0.; int kant=1; }; std::vector<Ren> ren; std::vector<double> duik2; int toon=-1000; double groet=0.,brom=0.,zeeroep=4.;      // the viaducts
        double telt=-1.,groen=0.,wijst=0.,top=0.,juich=0.,schommel=0.,schommelGang=0.,kraakt=0.,wasS=-1.e9; int lampen=0;      // the race bridge and the rope bridge
        std::vector<double> nootTijd,kruipt; std::vector<bool> nootAan; double plons=0.;      // the beaches
        double bol[2]{0.,0.},bolGang[2]{},belHoek=0.,belGang=0.,belWas=0.,belTrek[2]{9.,9.},belFeest=0.;      // the Deltaboog
        struct Vloot { double klok=-1.,s[5]{},trek=9.,hap=0.,feest=0.,hij=-1.,opzij[5]{}; int eerst=-1,keer=0; }; std::vector<Vloot> vloot;      // the swimmers of the river: klok, seconds since the start (-1: they wait)
        std::vector<double> knipper;
    } stand;
    bool bezet=false;                             // the engine says: somebody else, or a car, is on the drawbridge
    bool Dicht() const { return stand.fase>0; }   // the traffic has to wait there
    void Begin();
    void Stap(Game& game,double dt);
    // ---- With friends on other islands (samenbrug::Bridges fills and empties these).
    struct Ander { int wie=0; double x=0.,y=0.,z=0.; };
    std::vector<Ander> anderen;                   // the friends who are on foot
    std::vector<int> verteld;                     // what he pulled since the last picture: the numbers of `Raak`
    enum Greep { KlapA,KlapB,BoogA,BoogB,WadA,WadB,ParelBel,RivierA,RivierE=RivierA+4,Grepen };
    void Raak(int welke) { if(welke>=0 && welke<Grepen) vandaar[welke]=true; }        // somebody else pulled it: just as if he did
private:
    void Fjord(Game& game,double dt);
    void Ogen(const Game& game,double dt);
    void Eilandjes(Game& game,double dt);
    void Wadden(Game& game,double dt);
    void Palmen(Game& game,double dt);
    void Onderdoor(Game& game,double dt);
    void Delta(Game& game,double dt);
    void Bergen(Game& game,double dt);
    void Racen(Game& game,double dt);
    void Stranden(Game& game,double dt);
    void Rivieren(Game& game,double dt);
    int muur0=-1;                                 // where the walls of the plan begin in the walls of the game
public:
    double Tij() const { return stand.tij; }                   // how high the flood stands on the Wadweg
private:
    int Lift(const Game& game,const char* id) const;
    int liftnr[2]{-2,-2},bolnr[2]{-2,-2};
    bool aan[Grepen]{},vandaar[Grepen]{};         // pulled in this step; pulled elsewhere since the last one
    Waypoint greep[Grepen]{};                     // where they are
};
}
