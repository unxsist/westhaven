#pragma once
// What stands behind Held (IslandHeld.h). Plain arithmetic, no engine. IslandHeldVast.cpp: what is solid and how he slides along it; IslandHeld.cpp: putting
// on, the ground, free flight, the way his suit is seen; IslandHeldSpin.cpp, IslandHeldUil.cpp and IslandHeldIJzer.cpp: the three suits.
#include "IslandSim.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace island::held
{
constexpr double Pi_=3.14159265358979323846,Val=16.;      // Val: as hard as the island pulls on him everywhere (m/s2)
constexpr double Dik=.34,Lang=1.6;                        // the upright roll that he takes up, as Game::Obstructed measures him
struct V { double x=0.,y=0.,z=0.; };
inline V operator+(const V& a,const V& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V operator-(const V& a,const V& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V operator*(const V& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double Punt(const V& a,const V& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline double Lengte(const V& a) { return std::sqrt(Punt(a,a)); }
inline double Plat(const V& a) { return std::hypot(a.x,a.y); }
inline V Een(const V& a) { const double l=Lengte(a); return l>1.e-9?a*(1./l):V{0.,0.,1.}; }
inline V Richting(double yaw,double pitch=0.) { return {std::cos(yaw)*std::cos(pitch),std::sin(yaw)*std::cos(pitch),std::sin(pitch)}; }
inline double Zacht(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
inline double Traag(double dt,double k) { return 1.-std::exp(-dt*k); }                      // the part of the way there in this step
inline double Naar(double a,double b,double most) { return a+std::clamp(b-a,-most,most); }
inline double Rond(double a) { while(a>Pi_) a-=2.*Pi_; while(a<-Pi_) a+=2.*Pi_; return a; }
inline V Draai(const V& a,double hoek) { const double c=std::cos(hoek),s=std::sin(hoek); return {a.x*c-a.y*s,a.x*s+a.y*c,a.z}; }

// ---- What is solid (IslandHeldVast.cpp). All of it out of the game's own lists and functions, never a place typed in here.
struct Raak { V n; double diep=0.,top=-1.e9,low=1.e9; bool paal=false; int blok=-1; };         // what he touches: the way out of it and how deep he is in
bool Diepst(const Game& g,const V& van,const V& at,double r,double tall,Raak& uit);              // the deepest of the walls and posts there, for somebody who comes from `van`
bool Massa(const Game& g,const V& at,double r,double tall,bool fijn=true);                       // land, a deck, a vault, a train, a toy: solid without an outline
double Bodem(const Game& g,double x,double y,double z);                                         // what is under the feet of somebody at this height
double Land(const Game& g,double x,double y,double z);                                          // the same without walls and roofs: ground, water (0), bridges
bool Dicht(const Game& g,const V& at,double r=Dik,double tall=Lang,bool fijn=false);              // is that in something?
double Ruim(const Game& g,const V& at,const V& weg,double ver,double r,double tall=Lang);        // how many metres are free that way
bool Zicht(const Game& g,const V& a,const V& b,double tot=.96);                                 // may a thread run there?
struct Stoot { bool raak=false,wand=false,vloer=false,dak=false,vast=false,paal=false; V n; double top=-1.e9,low=1.e9; int blok=-1; };
Stoot Ga(const Game& g,V& at,const V& weg,V& v,double r=Dik,double tall=Lang);                   // moves him, out of whatever is in the way and along it
bool Vrijplek(const Game& g,V& at,double ver=6.);                                               // the nearest free place, should he be in something after all

// ---- What sounds or is seen for a moment: pictures and sounds take it from this ring.
enum class Zeg : uint8_t { Aan, Uit, Sprong, Draad, Los, Muur, Over, Plof, Zit, Hang, Net, Zeil, Veer, Vang, Cape, Dicht, Klap, Haak, Rand, Op, Stil, Snel, Knie, Stuk, Stap, Reus };
struct Gebeurt { Zeg what=Zeg::Aan; V at; double size=1.; int nr=0; };

enum class Doet : uint8_t { Loopt, Vliegt, Muur, Plafond, Zit, Zwaai, Zweeft, Boog, Hangt, Knielt, Zeilt };      // Zeilt: Spinner on the sail between his hands; Boog: along a small arc that is already known (round an edge, up a post, at the end of the rope)
constexpr int Doeten=11;

// A swing: he falls until the round through his way touches `laag`, there the thread comes tight without a jerk, and along that round he goes up on the other
// side. The middle of it, `om`, hangs straight above his way, so that the arc is long and stays in his line; the thread that is seen runs to `haak`, a real thing.
struct Slinger { V om,haak; double laag=0.,lang=26.,vaart=27.,koers=0.,hoek=0.,gang=0.,sinds=0.; double wacht=0.; bool strak=false,op=false,meteen=false,gooit=false; };      // wacht: so long he falls before he throws his thread, gooit: it is thrown (from then on it is seen); hoek: 0 at the lowest place; gang: metres a second along the round; op: none can be tight in time; meteen: he is that low already
constexpr double Los1=.80,Slinger0=9.,Slingerdraai=.6;                                           // let go at this angle, the shortest round, and how fast his way may turn
void Slinger1(Slinger& s,V& p,V& v,double wens,double dt);                                     // one step of it; the plan before he takes hold and he himself use the same
double Worp(const Slinger& s,const V& p,const V& v,bool zelf);                                  // with how much he goes up after it: always to a nice height
void Vrij1(V& p,V& v,double& worp,double wens,double draai,double dt);                          // and through the air to the next one

struct Haken { std::vector<int> muren; std::vector<V> punten; double hoogst=-1.e9; void Zoek(const Game& g,const V& at,double koers,double minst); bool Beste(const Game& g,const V& vast,const V& om,double laag,double minst,V& haak) const; };

struct Zeil { V a,b; double half=1.5,oud=0.,veer=9.; bool rond=false; int van=-1,kleur=-1; bool verteld=false; };                         // a bouncy sheet between two posts, or round on the ground (a is its middle then)

// How he looks from outside in this picture: what his bones and his thread are drawn from (IslandHeldPose.inl, IslandHeldShow.cpp).
struct Houding { int doet=0,pak=0,beurt=0; double sinds=0.,koers=0.,op=0.,langs=0.,hoek=0.,bank=0.,helling=0.,snel=0.,klapt=9.,boog=0.,ruimte=0.,lucht=0.,trekt=0.; V v,wand,haak; bool draad=false,strak=false,touw=false,knop=false,helpt=false; };      // haak: counted from his feet; ruimte: metres of air under him

struct Kern
{
    std::array<Gebeurt,64> ring; int events=0;
    void Tell(Zeg what,const V& waar,double size=1.,int nr=0) { ring[size_t(events%64)]={what,waar,size,nr}; ++events; }

    Pak pak=Pak::Geen; Doet doet=Doet::Loopt; double sinds=0.;                                  // sinds: seconds in this state
    double klok=0.,dobbert=0.,stijgt=0.,zwom=-9.,aan=9.,rust=0.,lucht=0.,na=0.;                                                     // aan: seconds since he put it on; rust: the ground has him for a moment; lucht: seconds without ground
    V at,v; double koers=0.;                                                                    // where he is, how fast, and which way he faces
    // His buttons in this picture. `knop` is held, `drukt` counts once.
    bool knop=false,drukt=false,werpt=false,laat=false; double houdt=0.,los=9.,wil=0.,wilHoek=0.,kijk=0.,kijkOp=0.,zij=0.,neer=0.; bool haast=false;
    // Against a wall.
    V wand; double op=0.,langs=0.,kwijt=0.,duwt=0.,paalt=0.,klom=0.; bool paal=false;
    V knel; double knelt=-99.;                                                                   // where he last came out from under something too low, and when
    double plafond=0.,vluchtT=0.,muurrust=0.,wiluit=0.; bool uitweg=false; V vluchtweg,anker; std::vector<V> route; V plek; double zoekrust=0.,plekt=0.;                                                                          // how high the thing is from which he hangs
    double worp=0.,groei=0.;                                                                    // of a throw: how fast he still has to go up; of a jump: seconds that it can still grow
    Slinger slinger; double kijkt=0.,wens=0.; int zwaaien=0,rukken=0,reuzen=0,plannen=0,gekeken=0; bool houvast=false;       // wens: the way he swings; gekeken: places looked at for the last plan
    struct Bocht { V a,b,c,d; double t=0.,duur=.5; Doet na=Doet::Loopt; V weg; bool touw=false,kruipt=false; } boog;      // na: what he does at its end; weg: with which speed
    // The cape.
    double snel=0.,helling=0.,bank=0.,klapt=9.,wijkt=0.,wijkOp=0.,wijkoud=0.,bocht_=0.,vrijuit=1.e3,stilt=0.;
    double haakrust=0.; V haak;                                                                  // where the hook of the rope holds
    // The iron suit.
    bool daalt=false; double snelt=0.;
    // The net.
    struct Net { bool vliegt=false; V at,v; double t=0.; bool mikt=false; } net; std::vector<Zeil> zeilen;
    // Something in a story that asks for a hero (Scene::calls, IslandRegieHeld.cpp): with the button of his net or his hook it goes there by itself. raakt:
    // where it took hold, raakte: seconds ago; hulp, hulpt: where his rope runs to for a moment. It pulls at that, never at him.
    V raakt,hulp; double raakte=9.,hulpt=0.; bool Vraagt(const Game& g,const V& van,double ver,double breed,V& uit) const; bool Helpt(const Game& g);
    int gered=0; double vast=0.;                                                               // how often he had to be put free, and how long nothing has moved

    void Zet(Doet d) { doet=d; sinds=0.; }
    bool Kan(const Game& g) const;                                                              // may the suit move him now at all?
    void Neem(const Game& g);                                                                   // from the game: where he is and how fast
    void Geef(Game& g,bool terug=false) const;                                                  // and back
    void Hoor(const Control& c,double dt);
    V Wil(double* hoeveel=nullptr) const { if(hoeveel) *hoeveel=wil; return Richting(wilHoek)*wil; }
    void Stap(Game& g,const Control& c,double dt);
    void Grond(Game& g,double dt);                                                              // he walks; is there a reason to take over?
    void Spring(Game& g); bool Eruit(Game& g,double tot=17.); bool Wring(Game& g,bool open=false); void Schuif(const V& naar,double minst,const V& weg); bool Zoekweg(Game& g);
    void Vlucht(Game& g,double dt);                                                             // free through the air
    void Muren(Game& g,double dt); void Plafonds(Game& g,double dt); void Zitten(Game& g,double dt); void Zwaaien(Game& g,double dt);
    void Zweven(Game& g,double dt); void Bogen(Game& g,double dt); void Hangen(Game& g,double dt); void Knielen(Game& g,double dt);
    bool Neer(Game& g,const Stoot& s);                                                          // his feet are on something, or in the water: from there he goes on as always
    void Vast(const V& n,bool post,double top);                                                 // his hands and feet are on that wall
    void Over(Game& g); bool Rondom(Game& g); void Pak1(Game& g,const Stoot& s,const V& met);                 // over the top of it; round a ledge; what he does with something he flies into
    bool Ruk(Game& g,double weg,const Haken& h); double rukrust=0.,trekt=0.; V trekV;            // one pull at a tree or the edge of a roof, where no swing fits; so long the thread pulls yet, and to which speed
    void Zeilen(Game& g,double dt); bool Reus(Game& g,const Stoot& s);                           // over open land: on a sail, and with a giant leap on
    bool Draad(Game& g);                                                                        // shoots a thread and swings
    bool Haak(Game& g,bool ver);                                                                // the hook of the owl; ver: also when he has to look a little aside for it
    bool Paaltop(const Game& g,const V& p,double ver,V& top) const;                             // the top of a post, a lamp or a tree near p
    bool Boogje(const Game& g,const V& naar,double hoog,double duur,Doet dan,const V& weg,const V& buiten);
    void Netten(Game& g,double dt); void Springt(Game& g,double dt); void Werp(Game& g); bool Veert(Game& g,const V& van,V& p,V& v1);
    static double Sluit(double aan,int i); static constexpr int Stukken=15;                      // how far piece i of the iron suit is on him, so many seconds after he took it: 1 is shut
    Lens Kijkt(const Game& g) const;
    Houding Staat(const Game& g) const;
    static double Licht(const Game& g,const V& p,double aan);                                    // how much of its warm lantern the owl needs there: 0 by day, 1 in the night and under the ground
};
}
