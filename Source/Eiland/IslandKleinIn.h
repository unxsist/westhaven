#pragma once

// The inside of tiny and gigantic (IslandKlein.h): his body on every size, the change, the lens, the bottles, and all there is to do.
#include "IslandSim.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;

namespace klein
{
constexpr double Muis=1./15.,Reuzig=12.;                  // eight centimetres, fifteen metres
constexpr double Hoog=1.25,Breed=.28,Stap=.5;            // in his own metres: how tall, half as wide, and the step he takes without climbing
struct P3 { double x=0.,y=0.,z=0.; };
// A bottle, a landmark, a toy: where it is, by name. In metres of the house (x east, y south, z up from its floor), or of the world.
struct Plek { const char* naam; double x,y,z; bool thuis; P3 Echt() const; };
struct Drank { Plek waar; Fles soort; double maat; };      // `maat`: how big the bottle itself is
const std::vector<Drank>& Dranken();
int Flessen(const Game& g); const Drank& Fles1(const Game& g,int i);      // all of them, and last the green one that came with him: the way back is never far

// The open space at one place on the map of his house: from which floor to which ceiling. `z` is his feet; `stap` how much higher it may be.
bool OpKaart(double x,double y);                          // is there a map here at all?
struct Ruimte1 { double floor=-1.e9,roof=1.e9; bool open=false; double rand=1.e9; };      // rand: the nearest edge above him that he could stand on
Ruimte1 Kijk(double x,double y,double z,double stap,double hoog);
bool Lucht(double x,double y,double z);                    // is this point in the open air? For the lens
double Tempo(double maat);                                 // how fast time goes for his body: a giant is slow, a mouse is quick

enum class Doet : uint8_t { Loopt, Klimt, Zweeft, Drijft, Rijdt, Glijdt, Zit };       // Rijdt: in his toy car. Glijdt: along a thread of wool, a yo-yo, spaghetti
// The change itself: three gulps, with a wobble in each. `knip`: from inside a house to outside.
struct Wissel { bool bezig=false,knip=false; double t=0.,duur=2.6,van=1.,naar=1.,boog=0.; P3 uit,in; double yaw=0.; int slok=0; };
// His body, in his own metres and seconds.
struct Lijf { double stijg=0.,stil=0.,v=0.,vz=0.,muur=0.,klim=0.,lucht=0.,stap=0.,last=0.,nx=0.,ny=0.,vlak=0.,dreun=0.,hield=0.; Doet doet=Doet::Loopt; bool grond=true; int stappen=0,klappen=0; };
// What a body of his size touches at a place: the way out, and what it stands on.
struct Voel { double floor=-1.e9,roof=1.e9,nx=0.,ny=0.,deep=0.,rand=1.e9; int dicht=0; };
Voel Feel(const Game& g,double x,double y,double z,double maat);
struct Vorm1 { double r,stap,hoog,maat; };                  // half as wide, the step it takes, how tall, in metres; and the size it goes with
Voel FeelAls(const Game& g,double x,double y,double z,const Vorm1& vorm);
double Water(const Game& g,double x,double y);             // how high the water stands there, or far below everything
// A place where he stands well on this size, as near as can be.
bool Staat(const Game& g,double x,double y,double z,double maat,double& floor);
P3 Zoek(const Game& g,const P3& om,double maat,bool buiten);
int Bij(const Game& g);                                    // the bottle he stands at, or -1

// ---- His racing car, thirty centimetres long, and the great course through his house (Tools/klein/baan.py lays it, IslandKleinRit.cpp drives).
enum Baansoort : uint8_t { Turbo=1, Open=2, Sprong=4, Lus=8, Piano=16, Meet=32 };      // a pad that pushes; no edges; nothing under the wheels; upside down; keys; start and finish
struct Baanpunt { P3 at,ahead,up; double half=.09,bocht=0.; uint8_t soort=0; };      // bocht: 1/m, above zero to the right
struct Baan1
{
    int n=0; double stap=.05; double Long() const { return stap*n; }        // it closes
    Baanpunt On(double s) const;
    double Near(const P3& p,double reach,double* aside=nullptr,double* above=nullptr) const;       // metres along it, or below zero
};
const Baan1& Huisbaan();
double Zijruimte(double s,double w);                      // how far the middle of a car may go to the side of w before that side is in something; 9 where the road itself is the end of it
struct Snoepje { double s,w; };                            // a lump of sugar on the course: one push in the back
const std::vector<Snoepje>& Snoepjes();

struct Auto1
{
    P3 at; double yaw=0.,pitch=0.,roll=0.,v=0.,vz=0.;       // the middle between its wheels, on the ground
    P3 ahead{1.,0.,0.},up{0.,0.,1.};
    bool los=true; double s=0.,w=0.,e=0.,hop=0.,hv=0.;      // los: anywhere on the floor. Else on the course: metres along it, beside its middle, askew
    double stuur=0.,wiel=0.,turbo=0.,klap=0.,lucht=0.; int botst=0,landt=0,zoet=0,kleur=0; bool grond=true;
};
struct Race1 { enum Stand : uint8_t { Vrij, Telt, Loopt1, Feest } stand=Vrij; double t=0.,tijd=0.,best=0.,laatste=0.; int ronde=0,plek=1; bool nieuw=false; std::array<double,4> ver{}; std::array<int,4> klaar{}; };
constexpr int Autos=4,Rondes=2;                            // his own is number 0; the others race with him, and stand about in the house when there is no race
constexpr double AutoLang=.30,AutoBreed=.15;

// A line that carries him from one end to the other: a thread of wool to slide down, a yo-yo that pulls him up, a slide of spaghetti.
struct Lijn1 { const char* naam; std::vector<P3> p; enum Soort : uint8_t { Wol, Jojo, Spaghetti } soort; double snel; double Long() const; P3 On(double s,P3* ahead=nullptr) const; };
const std::vector<Lijn1>& Lijnen();
const std::vector<P3>& Knopen();                           // the golden buttons that lie about in his house

struct Rit
{
    std::array<Auto1,size_t(Autos)> autos; Race1 race; int in=-1; bool vers=true;       // in: the car he sits in
    int lijn=-1; double ls=0.,lv=0.; int toets=-1,toetsen=0; double luid=1.; std::array<float,52> lampen{};      // the key of the piano that sounded last, and how loud
    uint64_t suiker=~0ull; double weer=0.; int snoep=0;      // which lumps lie there
    void Zet(const Game& g);                               // all where they belong
    int Bij(const P3& p) const;                            // the car he can get into, or -1
    int BijLijn(const P3& p) const;
    void Instap(Game& g,int nr); void Uitstap(Game& g);
    void Step(Game& g,const Control& c,double dt);          // seconds of the world: a toy goes as fast as a toy goes
    P3 Stoel() const;
    bool Bezig() const { return in>=0 || lijn>=0; }          // it carries him
    int ander=-1; double wachtte=0.;                       // the car in which a friend drives here with him: he moves it, I only show it. And how long I have waited for him at the start
    void Mee(const Game& g);
    void Opzij(Pose& p) const;                             // a car that stands there is something to walk round, or to climb on
    // In a race nobody is out: whoever drives off the table is carried back the way he came, to where he left the road, and the race goes on.
    struct Spoor1 { P3 at,ahead,up; }; std::vector<Spoor1> spoor; double weg=-1.,wegw=0.,wege=0.,wegt=0.,zweef=0.,duur=1.,vast=0.,sinds=99.; int eraf=0,gered=0;     // weg: where on the road he left it, or below zero; zweef: how long he has been on his way back; vast: the road holds him for a moment
private:
    void Los(const Game& g,Auto1& a,double gas,double stuur,bool boost,bool hopt,double dt);
    void Baanrit(Auto1& a,double gas,double stuur,bool boost,bool hopt,double dt);
    void Anderen(double dt);
    void Wedstrijd(const Game& g,double dt); void Aan(const Game& g); void Terug(Auto1& a,double dt); void Buiten(double dt);
};

// ---- Whatever else carries him (IslandKleinDier.cpp). `at` is the top of the seat; everybody who draws him or follows him with the lens looks here.
struct Zit1 { enum Op : uint8_t { Niets, Hond, Beest, Slak, Trein, Boot, Hand } op=Niets; int nr=-1; P3 at,ahead{1.,0.,0.},up{0.,0.,1.}; double v=0.,lang=.5,hoog=.2; bool staat=false; P3 doel; double naar=0.; };      // doel: something the lens looks at, `naar` 0 to 1 how much

// His own dog keeps its size: as high as a house. It lies down with its nose beside him, and carries him on it.
struct Hond1
{
    bool mijn=false,gaat=false; double ligt=0.,stil=0.,vast=0.,zoek=0.,snuf=0.,volgende=2.; int snuffels=0; Control toets;
    bool Step(Game& g,Pet& dog,double dt);                 // true: the dog is ours now
    P3 Neus(const Pet& dog) const;
    bool Dicht(const Game& g,const P3& p) const;           // near enough to its nose to climb on
};

struct Woning { Plek plek; enum Soort : uint8_t { Lieveheer, Neushoorn } soort; };
const std::vector<Woning>& Woningen();
struct Beest1
{
    int soort=0; P3 at,thuis; double yaw=0.,yaw0=0.,v=0.,vz=0.,val=0.,hoog=0.,vloer=0.,t=0.,poot=0.,vleugel=0.,helt=0.,keuze=0.,wil=0.,geblokt=0.; bool vliegt=false,gaat=false; int gevlogen=0;
};
struct Beesten
{
    std::vector<Beest1> all; bool vers=true;
    static Vorm1 Vorm(int soort);
    void Zet(const Game& g); int Bij(const P3& p) const; P3 Rug(int i) const;
    void Step(Game& g,int zijn,const Control& c,double dt);
private:
    void Loop(const Game& g,Beest1& b,double heading,double v,double dt,double draai);
};

// ---- His house on foot (IslandKleinHuis.cpp): the piano, the train on its shelf, half a walnut in the bath and one in the swimming pool, golden buttons.
struct Liedje { const char* naam; std::vector<int> toon,lang; };       // white keys up from do, and how long each sounds, in eighths
const std::vector<Liedje>& Liedjes();
struct Water1 { Plek plek; double straal; bool schuim; };              // where a boat lies; the tub is round and full of foam
const std::vector<Water1>& Wateren();
double Bad(double x,double y);                                         // how high the water of the bath stands here, or far below everything
struct Boot1 { P3 at,thuis; double yaw=0.,yaw0=0.,v=0.,vw=0.,dwars=0.,helt=0.,neus=0.,schuim=0.,klap=0.,t=0.; int botst=0; };
struct Huis1
{
    static constexpr int Do=30;                            // the key of do, counted from the highest
    // the piano: under his feet; which song, how far; what still sounds by itself
    int onder=-1,lied=0,noot=0,speelt=-1,tot=0,goed=0,gelopen=0,gespeeld=0; bool stond=false,heel=false; double wacht=0.,weg=0.,klonk=9.,feest=99.;
    double trein=-1.,pas=0.,gewacht=0.,floot=9.; int toet=0; // the train: metres along its rails (-1: nobody drew it yet), how fast it goes; its whistle
    std::array<Boot1,2> boten; bool vers=true; int bezet=0;      // bezet: in which a friend sits
    double klok=0.,gevonden=99.; int laatst=-1,raak=0;      // the button found last
    void Step(Game& g,const Control& c,Rit& r,const Zit1& zit,double dt); void Toe(const Game& g,double dt);
    static int Toets(const P3& p);                         // the white key he stands on, or -1
    int Schijnt() const;                                   // the key that asks for him, or -1
    bool BijTrein(const P3& p) const; P3 Dak() const;
    int BijBoot(const P3& p) const; P3 Bank(int nr) const;
    double Vlucht() const;
private:
    void Piano(Rit& r,const P3& p,bool grond,double dt); void Klink(Rit& r,int toets,double hard); void Spoor(const Game& g,const Control& c,const Zit1& zit,double dt); void Boten(const Game& g,int zijn,const Control& c,double dt);
};

// ---- The lawn before his house (IslandKleinTuin.cpp): toadstools, dandelions, dew, a snail.
struct Paddo1 { P3 at; double hoog,r; int soort; double Kap(double af) const; };      // Kap: how high the cap is, `af` metres from its middle
const std::vector<Paddo1>& Paddos(); const std::vector<P3>& Pluizen(); const std::vector<P3>& Dauw(); P3 Dorpje();      // Dorpje: the house of toadstools
// A mouse of his own size, with a red scarf. She lives in the house of toadstools, comes out when he knocks or stands before her door, and plays with him on the lawn.
struct Tuin1;
struct Piep1
{
    enum Doet1 : uint8_t { Binnen, Komt, Mee, Thuis } doet=Binnen;
    P3 at; double yaw=0.,v=0.,vz=0.,t=0.,poot=0.,staat=0.,zwaai=0.,wacht=0.,vast=0.,stil=0.,rust=0.,wijst=0.,gids=0.,draai=0.; bool lucht=false,bus=false,geweest=false; int piept=0,danst=0,springt=0,wees=0; P3 daar;
    void Roep(const P3& deur); bool Hier() const { return doet!=Binnen; }
    void Step(Game& g,const Lijf& l,Tuin1& t1,const Zit1& zit,double dt);
private:
    void Loop(Game& g,const P3& naar,double snel,double dt);
};
struct Tuin1
{
    Piep1 piep;
    std::array<float,40> dauw{}; std::array<float,12> pluis{}; std::array<float,24> veer{};      // seconds until a drop, a ball of fluff is there again; how much a cap still springs
    int laatst=-1,gebarsten=0,gevlogen=0,op=-1,gesprongen=0,gehoord=0,geklopt=0; double klok=0.,deur=9.,slak=.6,vaart=.2,kroop=0.,gewacht=0.;
    void Step(Game& g,const Control& c,Lijf& l,const Zit1& zit,double dt); bool Use(Game& g,Lijf& l,Zit1& zit);
    static bool Hier(const P3& p); int BijPluis(const P3& p) const; bool BijSlak(const P3& p) const; bool BijDeur(const P3& p) const; P3 Rups(double s,double& yaw) const; P3 Bank(double& yaw) const;
};

// ---- As big as a tower (IslandKleinReus.cpp). His feet take a rectangle of the ground: ahead and behind as far as a step reaches, and half as wide as he stands.
constexpr double VoetLang=6.4,VoetBreed=2.8;
constexpr double Past=6.;                                  // so many times smaller, and somebody fits in his hand: a boy with a giant, a mouse with his father
inline bool VaderPakt=false;                               // his father on his own size takes a mouse in his hand: shut until its test (Tests/Klein vader) is green on the joint tree
struct Reus
{
    // A car in his hand. `til`: 0 on the ground, 1 in his hand. It goes back into its lane by itself; `los`: put down, and waiting for a gap.
    int wagen=-1; double til=0.,los=0.; bool omlaag=false; P3 van; double vanYaw=0.,vanZ=0.; int getild=0,gezet=0;
    // The cruise ship at her berth is his bath toy. It is only drawn elsewhere: her own voyage knows nothing of it, and she drifts back.
    struct Schip { double x=0.,y=0.,yaw=0.,vx=0.,vy=0.,vw=0.,helt=0.,vh=0.,rust=9.; int bots=0; bool Weg() const { return x!=0. || y!=0. || yaw!=0. || helt!=0.; } } schip;
    bool zit=false; double zakt=0.; int zitten=0;           // sitting down, with his feet in a lake
    double klap=9.; int klappen=0;                         // his big hands, seconds ago
    std::vector<P3> stil;                                  // who sits or stands fast near him, told by whoever draws them: there he does not put his feet
    int schoppen=0;                                        // the ball of the stadium against his toe
    void Step(Game& g,const Control& c,double dt);
    bool Use(Game& g);
    int Bij(const Game& g) const;                          // the car he can take, or -1
    P3 Hand(const Game& g) const;                          // where his open hands are
    void Laat(Game& g);                                    // out of his hands at once, back on the road
    void Terug(double dt);                                 // the ship, on her way back to her berth
    double Romp(const Pose& p,double r,double& nx,double& ny) const;      // how deep he stands in her hull, and the way out
    void Duw(double px,double py,double nx,double ny,double v,double dt);
private:
    void Bal(Game& g);
    double wacht=0.;
};

// ---- With somebody else (IslandKleinSamen.cpp): how big he is there, and the hand of a giant.
struct Vriend { bool is=false,kan=false,vast=false; double maat=1.,yaw=0.,til=0.; P3 at,hand; int bij=-1;       // bij: in whose hand he sits; vast: he can hold somebody
    int wat=0,nr=0,stand=0; bool los=false,goud=false; double getal=0.; P3 ahead{1.,0.,0.},up{0.,0.,1.}; };      // what carries him as small as a mouse: 0 nothing, or one of these; which one; how far it is (his race, the round of the snail, the rails)
constexpr int OpAuto=1,OpLijn=2,OpIets=10;                // OpIets + Zit1::Op
struct Samen1
{
    std::array<Vriend,8> al; int houdt=-1;                 // whoever sits in MY hand
    int bij=-1; double til=0.,yaw=0.,kijkt=0.,gang=0.,gevraagd=0.; bool omlaag=false; P3 van,was; int gepakt=0;      // in whose hand I sit, and how far up I am
    void Step(Game& g,double dt); bool Use(Game& g); int Bij(const Game& g) const;                              // Bij: whoever he can take, or -1
    bool Draag(Game& g,Zit1& z,double dt); void Los(Game& g); bool Anders() const; P3 Handen(const Vriend& v) const;
    const Vriend* Op(int wat,int nr=-1) const;             // the friend whom this carries, or none
    bool Zetel(const Game& g,int i,P3& at) const;          // where friend i sits on the bus or the train as they stand here: the two of them on one bench
    bool Muizen(const Game& g) const;                      // is somebody else as small as a mouse near me in or round his house?
private:
    void Mee(Game& g,int wie); double toon=0.;
};

struct Wereld
{
    Wissel wissel; Lijf lijf; Rit rit; Zit1 zit; Hond1 hond; Beesten beesten; Huis1 huis; Tuin1 tuin; Reus reus; Samen1 samen;
    double klok=0.;                                        // his own seconds since he is another size
    double groei=1.;                                       // how tall he is for his size, told by whoever draws him (his father is taller): where his hand is, and his feet
    Drank mee{{"mee",0.,0.,0.,false},Fles::Gewoon,1.}; bool heeft=false; double staat=0.,zee=0.;      // the green bottle that is always near him, on his own size
    void Step(Game& g,const Control& c,double dt);
    bool Use(Game& g);
    void Begin(Game& g,double naar);
    void Toe(Game& g,double dt);                           // he is as big as always, and looks at a friend who is a mouse: the same things move for him
    bool Zitten(Game& g,const Control& c,double dt);       // carried by something: true while it lasts
private:
    void Af(Game& g,double x,double y,double z);           // off it, to a place beside it where he can stand
    void Loop(Game& g,const Control& c,double o);          // o: seconds of his own
    void Verander(Game& g,double dt);
    void Mee(Game& g,double dt);                           // the green bottle comes along
};

// The lens behind him, on any size: an arm in his own metres that never goes through a wall.
struct Kijker1
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=-.2,fov=75.,clip=.1,arm=0.,open=1.;
    double kijkz=0.,stil=9.; P3 kijk{1.,0.,0.},boven{0.,0.,1.}; int soort=0;      // which way it looks, what is up; and what it follows: his feet, the car on the floor, the car on the course, a line
    double palm=0.;                                        // how much he looks into his own hand
    void Step(const Game& g,double dx,double dy,double dt,bool fresh,double heading);
    void InHand(const Game& g,double dt);                  // from wherever the lens is to that near look, while he stands still with somebody in his hand. On his own size too
private:
    double klein1=1.,rust=0.,nieuw1=9.;                              // how big it is that sits there; how long he stands still
    double opzij=0.,omhoog=0.; P3 van{},naar{},op{0.,0.,1.};  // the hand on the mouse while he drives; the lens and what it looks at, seen from the car
    void Achter(const Game& g,double dx,double dy,double dt,bool fresh);
};
}
}
