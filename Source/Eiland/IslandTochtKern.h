#pragma once
// What stands behind Tocht (IslandTocht.h). Plain arithmetic, no engine; the pictures are in IslandTochtShow.cpp, the models come from Tools/tocht.
// Who plays together sees the same: whoever touches a thing decides, her breath follows from the clock they share, and the train follows from
// the one who leads and is put right quietly.
#include "IslandSim.h"
#include "IslandTocht.h"
#include "IslandTochtHol.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace island::tocht
{
constexpr double Pi_=3.14159265358979323846,Val=9.81;
struct V { double x=0.,y=0.,z=0.; };
struct Punt { V at,ahead,up; };                            // a place on a line: where, which way ahead and which way up
using hol::Zacht; using hol::Rond;
inline double Meng(double a,double b,double t) { return a+(b-a)*t; }
inline double Naar(double a,double b,double most) { return a+std::clamp(b-a,-most,most); }
inline double Traag(double dt,double k) { return 1.-std::exp(-dt*k); }                                // the part of the way there in this step
inline V Plus(V a,V b,double k=1.) { return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k}; }
inline V Kruis(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double Punten(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V Een(V a) { const double l=std::max(1.e-9,std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z)); return {a.x/l,a.y/l,a.z/l}; }
inline double Weg(V a,V b) { return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); }

// Everything that sounds, sprays or shines for a moment: the picture and the sound take it from this ring.
enum class Zeg : uint8_t { Deur, DeurDicht, Stap, Vertrek, Rem, Aankomst, Ketting, Toon, Echo, Gordijn, Oog, Knipoog, Spin, Haa, Hatsjoe, Stoom, Krater, Zweef, Boing, Giechel, Plop, Aai, Blaas, Hop, Fluit, Juich, Klop, Neer,
    Slag, Hup, Bonk, Lach, Plons, Kolk, Otter, Bons, Pop, Barst, Vleugels, Ganzen, Gak, Wind, Scherm, Land, Vogel, Lont, Boem, Rol, Zwaai, Piep, Greep, Licht, Bel, Knap, Munt, Schat, Feest };
struct Gebeurt { Zeg what=Zeg::Stap; double x=0.,y=0.,z=0.,size=1.; int toon=0,who=-1; };

enum class Rit : uint8_t { Geen, Trein, Lift, Daal, Vlot, Bal, Vlieg, Vogel, Kogel, Touw, Schommel, Klim, Bel, Kwal, Count };      // Daal: down the chimney on the steam
enum class Aanbod : uint8_t { Niets, Instappen, Uitstappen, Aaien, Steen, Vlot, Bal, Pak, Scherm, Kanon, Touw, Schommel, Klimmen, Kwal, Kist, Springen };      // what E does here

struct Zit { V at,ahead,up; };
// What a ride asks of the camera: a point beside him, which way, how steep, from how far. The camera itself gets there calmly.
struct Blik { V punt; double koers=0.,helling=-.12,ver=5.,hoog=.6,fov=70.,volgt=4.,rust=1.6; bool binnen=false; double wijd=3.1; };

struct Kern;
#include "IslandTochtReis.h"
// ---------------------------------------------------------------- the volcano
struct Berg
{
    // The door: a head of stone in the rock; its mouth opens when somebody comes near.
    double deur=0.; bool deurWil=false;
    // The mine train: three carts on their own, two halts (0 behind the door, 1 in the hall before her nose).
    static constexpr int Karren=3,Plaatsen=6; static constexpr double KarLang=2.4;
    struct Trein { double s=0.,v=0.,rest=0.,roll=0.,roept=0.; bool rijdt=false; int halte=0,rondes=0; } trein;
    int plaats=0; double reik=0.; int geraakt=0; uint64_t gehad=0; double hobbel=0.;
    static double Lang(); static Punt Op(double s); Punt InKar(int kar,double x,double y,double z) const;      // x ahead, y to the right, z above the rails
    static double Halte(int h);
    double Wens(double s,bool vol) const;                    // how fast it wants to go there
    // Crystals beside the rails on the way up: the train plays a song on them. Leaning over to one makes it ring louder.
    struct Kristal { double s=0.; int kant=1,toon=0; V at; }; static const std::vector<Kristal>& Langs();
    std::vector<float> gloed;                                // how brightly each of them shines, 1 down to 0
    // The big ones by the lake, for his feet; after a while of silence the vault sings his tune back.
    static constexpr int Klokken=9; static V Klok(int i); std::array<float,size_t(Klokken)> klokGloed{}; std::array<double,size_t(Klokken)> klokDicht{};
    std::vector<int> wijsje; std::vector<double> maat; double stil=0.; int zingt=-1; double zingtOver=0.; static V Boven(int toon);
    std::array<float,size_t(Klokken)> bovenGloed{};
    void Tik(Kern& k,int i,bool mijn);
    // Grandmother Dragon: asleep. She breathes with the clock; now and then one eye opens, finds him, winks and falls shut.
    static constexpr double Ademt=7.4;
    double Adem() const; double Blaast() const;              // how full she is, 0 to 1; how hard she breathes out, 0 to 1
    double klok=0.,oog=0.,wakker=0.,knip=0.,lig=0.,spint=0.,tevreden=0.,kopOp=0.; V kijkt; int aaien=0,kant=1; static V Neus(); static V OogAt(int kant=1); static V Snuit();
    void Wakker(Kern& k,double hoelang,bool mijn);
    void Aai(Kern& k,bool mijn);
    // The round stone in the middle. When she sneezes, the steam blows it up through the chimney, with everybody on it.
    double nies=0.,steenZ=0.,steenV=0.,stoom=0.;             // nies: how long she has been at it, 0: not
    bool OpSteen(V p) const;
    void Nies(Kern& k,bool mijn);
    double liftZ=0.,liftV=0.,zweeft=0.,liftKoers=0.,liftX=0.,liftY=0.;
    // Little sparks: they live by the lake, hop about, follow him in a row, hop when he hops, and jump in with a plop.
    struct Vonk { double x=0.,y=0.,z=0.,yaw=0.,vz=0.,doelX=0.,doelY=0.,wacht=0.,blij=0.,bad=0.,schrik=0.; int volgt=-1; };
    static constexpr int Vonken=12; std::array<Vonk,size_t(Vonken)> vonk; bool gelegd=false; int achterHem=0;
    double botsX=0.,botsY=0.,botsZij=1.; int botsNee=0;      // hands off in the lava: where he bounced last, and how many bounces brought him nowhere
    bool hier=false,inZaal=false;                            // somebody is near the mountain; he himself is in the hall
    void Step(Kern& k,Game& g,const Control& c,double dt);
    void Spoor(Kern& k,Game& g,const Control& c,double dt); void Draak(Kern& k,double dt); void Lift(Kern& k,Game& g,double dt); void Daal(Kern& k,Game& g,double dt); void Vonkjes(Kern& k,Game& g,const Control& c,double dt); void Zang(Kern& k,double dt);
};

struct Kern
{
    std::array<Gebeurt,96> ring; int events=0;
    void Tell(Zeg what,V at,double size=1.,int toon=0,int who=-1) { ring[size_t(events%96)]={what,at.x,at.y,at.z,size,toon,who}; ++events; }

    Rit on=Rit::Geen; double since=0.; int ritten=0;        // `ritten` counts, so that the camera knows a new one
    double klok=0.; bool drukt=false,drukteNet=false,hield=false;      // drukt: he pressed the button of the jump in this very step
    struct Hij { V at; double yaw=0.; bool voet=false,lucht=false; } hij;
    std::vector<V> anderen;                                 // where his friends are
    template<class F> bool Iemand(F f) const { if(f(hij.at)) return true; for(const V& a:anderen) if(f(a)) return true; return false; }
    uint32_t dob=2027u; double Kies(double a,double b) { dob=dob*1664525u+1013904223u; return a+(b-a)*double(dob>>8)/16777216.; }

    Berg berg; Vlot vlot; Bal bal; Lucht lucht; Kanon kanon; Boom boom; Diep diep;
    // What his friends do in these things, as they tell it themselves.
    struct Ander { bool hier=false; Rit on=Rit::Geen; V at; double koers=0.,rol=0.,neus=0.,s=0.,w=0.,v=0.,z=0.,draai=0.,r=0.,stuur=0.; int plaats=0,baas=-1,deel=0; double oud=9.; }; std::array<Ander,size_t(Words::Friends)> ander{};
    double stuurAnder=0.; bool vol=false;      // what the others in his raft steer; all who were there sit
    // The beginnings, in the order in which they lie in sight of each other: over each hangs a big arrow.
    struct Begin { V at; double hoog; int na; }; static const std::vector<Begin>& Beginnen();      // na: the bit of `gedaan` that makes this the next one
    uint32_t gedaan=0;                                       // bits: 1 the mine train, 2 out of the crater, 4 a tune sung back, 8 stroked her, 16 down the chimney, 32 the raft, 64 the snowball, 128 to the volcano, 256 to the trees, 512 a cannon, 1024 a rope, 2048 the bird, 4096 climbed, 8192 the treasure hall, 16384 the jellyfish
    static constexpr uint32_t Rondje=2u|32u|64u|128u|256u|512u|1024u|2048u|8192u|16384u;      // every link of the chain; who has them all gets a feast (32768)
    double juich=0.,feest=0.;

    Aanbod Wat(const Game& g) const;
    Zit Zitten() const;
    Blik Kijkt(const Game& g) const;
    void Stap(Game& g,Rit r);
    void Los(Game& g,V at,double yaw,double speed,double vz);        // out of whatever carries him, into the air or onto the ground
    void Hoor(Game& g);
    void Toon(Game& g,double dt);
    enum Woord : int { WTik=1, WAai=2, WNies=3, WRijd=4, WSlag=5, WBots=6, WPop=7, WBoem=8, WKist=9 };
    double toont=0.,ziet=0.; bool toonde=false;
    struct Zin { Woord wat; int wie; }; std::vector<Zin> woorden;      // what the others must hear of him
    bool Leidt=true,praat=false,Uit=false,Vliegt=false,blaasHem=false; double stuurt=0.;
    void Zet(Rit r) { on=r; since=0.; }
};

// The picture while something here carries him.
struct TochtBeeld
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,fov=70.;
    void Step(const Game& g,const Kern& k,double dx,double dy,double dt,bool fresh);
private:
    double kijkX=0.,kijkY=0.,stil=9.,koers=0.,helling=0.,ver=5.,hoog=.6,korter=1.; int was=-1; V punt;
};
}
