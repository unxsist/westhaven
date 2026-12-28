#pragma once
// The inside of the island of blocks: the blocks themselves, the light that floods through them, the faces that are drawn, what he changed and how that
// is kept. No engine types; Tests/Blok.cpp plays with all of it. The game sees only IslandBlok.h.
//
// A block is one metre. Cell (i,j,k): i to the east, j to the south, k up; its underside lies at Onder+k metres above the sea. The land under it does not
// change: the island stands on the sea bed. Everything he can dig lies above -3, so the sheet of the sea never cuts through a gallery.
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace island::blok
{
constexpr int Breed=192,Hoog=64,Stuk=16;                       // wide (both ways), high, and the pieces that are drawn as one
constexpr int StukB=Breed/Stuk,StukH=Hoog/Stuk,Stukken=StukB*StukB*StukH;
constexpr double Onder=-3.;                                    // where layer 0 begins
constexpr int Cellen=Breed*Breed*Hoog;
constexpr int Vloed=3;                                         // the layers under the sea: whatever is empty there is full of sea

enum class Vorm : uint8_t { Leeg, Vol, Loof, Ruit, Half, Paal, Plat, Kruis, Nat };      // empty, whole, leaves, glass, half a block high, a post, flat on the ground, a plant, wet
enum class Klank : uint8_t { Gras, Aarde, Steen, Zand, Sneeuw, Hout, Glas, Kristal, Blad, Zacht, Water, Count };
enum Tegel : uint8_t {
#define TEGEL(n) T_##n,
#include "IslandBlokTegels.inl"
#undef TEGEL
    Tegels
};
enum Soort : uint8_t {
#define SOORT(n,...) n,
#include "IslandBlokSoorten.inl"
#undef SOORT
    Soorten
};
struct Aard
{
    const char* id; Vorm vorm; uint16_t licht; uint8_t boven,zij,onder; Klank klank; uint32_t kruimel; bool kies;
    bool Vast() const { return vorm>=Vorm::Vol && vorm<=Vorm::Paal; }                       // stops him
    bool Dicht() const { return vorm==Vorm::Vol || vorm==Vorm::Loof; }                      // hides what is behind it
    bool Licht() const { return vorm!=Vorm::Vol; }                                          // the light goes through
    double Top() const { return vorm==Vorm::Half?.5:Vast()?1.:0.; }
};
const Aard& Van(uint8_t soort);

inline int Plek(int i,int j,int k) { return (k*Breed+j)*Breed+i; }
inline bool Binnen(int i,int j,int k) { return unsigned(i)<unsigned(Breed) && unsigned(j)<unsigned(Breed) && unsigned(k)<unsigned(Hoog); }
struct Cel { int i=0,j=0,k=0; bool operator==(const Cel&) const=default; };
struct Ruil { int plek; uint8_t oud,nieuw; };                 // one block that became another
inline Cel Uit(int plek) { return {plek%Breed,plek/Breed%Breed,plek/(Breed*Breed)}; }

// Names of places on the island, for the gate, the map, the tests and the pictures. Metres from the corner, z above the sea, and where he looks.
struct Oord { const char* id; double x,y,z,yaw; };
const std::vector<Oord>& Oorden();
const Oord& Waar(const char* id);

// ---- The blocks.
class Grond
{
public:
    Grond(): cel_(size_t(Cellen),0) {}
    uint8_t At(int i,int j,int k) const { return Binnen(i,j,k)?cel_[size_t(Plek(i,j,k))]:uint8_t(k<0 && Binnen(i,j,0) && Van(cel_[size_t(Plek(i,j,0))]).Vast()?Bodem:Lucht); }      // under the island it goes on, down to the sea bed
    uint8_t At(const Cel& c) const { return At(c.i,c.j,c.k); }
    void Zet(int i,int j,int k,uint8_t soort) { if(Binnen(i,j,k)) cel_[size_t(Plek(i,j,k))]=soort; }
    bool Vast(int i,int j,int k) const { return Van(At(i,j,k)).Vast(); }
    bool Nat(int i,int j,int k) const { const uint8_t s=At(i,j,k); return s==Water || (k<Vloed && !Van(s).Vast()); }      // the sea counts as well
    const std::vector<uint8_t>& Alles() const { return cel_; }
    std::vector<uint8_t>& Alles() { return cel_; }
    uint32_t Merk() const;                                     // a number that is another one as soon as one block is
private:
    std::vector<uint8_t> cel_;
};
constexpr uint32_t Zaad=20261227u;
void Bouw(Grond& g);                                           // the island as it comes: always the same (IslandBlokEiland.cpp)

// ---- Light: daylight and coloured light of lamps, crystals and lava. Four numbers of 0 to 15 a cell: day, red, green, blue.
class Schijnsel
{
public:
    Schijnsel(): licht_(size_t(Cellen),0) {}
    uint16_t At(int i,int j,int k) const { return k>=Hoog?uint16_t(0xf000):!Binnen(i,j,k)?uint16_t(k<0?0:0xf000):licht_[size_t(Plek(i,j,k))]; }
    void Alles(const Grond& g);
    // Blocks changed, all of them from `van` up to and including `tot`: everything within fifteen metres again. Says in `vuil` which pieces have to be drawn anew (a bit per piece).
    void Rond(const Grond& g,const Cel& van,const Cel& tot,std::vector<bool>& vuil);
private:
    void Vul(const Grond& g,int i0,int j0,int i1,int j1);      // whole columns from i0 up to and including i1
    std::vector<uint16_t> licht_;
    std::vector<int> rij_[16]; std::vector<uint16_t> oud_;
};

// ---- What is drawn. Every vertex: where (metres from the corner of the island), which way the face looks, the picture and the light on it.
struct Punt { float x,y,z,u,v; uint8_t kant,tegel,dag,rood,groen,blauw,gloed,wuif,nat=0; };        // kant: 0 up, 1 down, 2 east, 3 west, 4 south, 5 north, 6 a plant. gloed: shines by itself. wuif: moves in the wind
struct Laag { std::vector<Punt> punt; std::vector<int32_t> hoek; void Leeg() { punt.clear(); hoek.clear(); } };
struct Net { Laag vol,gaten,nat; };                            // solid; with holes (glass, plants); water
void Naai(const Grond& g,const Schijnsel& s,int si,int sj,int sk,Net& uit);      // one piece of 16 x 16 x 16
// The island from above for the map: Plaat x Plaat colours (0xAARRGGBB), four empty ones round it, north above as on the map. With everything he built on it.
constexpr int Plaat=Breed+8;
void Plattegrond(const Grond& g,std::vector<uint32_t>& uit);
void Rok(std::vector<Punt>& punt,std::vector<int32_t>& hoek,const Grond& g,double (*bed)(double,double),double x0,double y0);      // the sides under the island, down to the sea bed

// ---- Pointing.
struct Raak { bool is=false; Cel cel,voor; int kant=0; double ver=0.; };       // the block he points at, the empty place before it, the side that was hit
Raak Straal(const Grond& g,double x,double y,double z,double dx,double dy,double dz,double ver,bool planten=true);     // metres from the corner
bool Slank(const Grond& g,int i,int j,int k);                  // something solid that he looks past easily: no more than two blocks wide, both ways
bool Luifel(const Grond& g,int i,int j,int k);                 // a thin roof: an awning, a branch, the edge of a tree
double Vrij(const Grond& g,double x,double y,double z,double dx,double dy,double dz,double ver,double dik,int wat=0,double hoofd=1.e9);            // how far a ball of that thickness gets: for the camera. wat 0: everything counts; 1: no posts; 2: nor anything slim, a trunk or a pillar, or above the height `hoofd` an awning

// ---- What he changed, as it is kept: the places and their kinds, small. Reads back what it wrote, or says that it cannot.
std::string Pak(const std::vector<uint8_t>& basis,const std::vector<uint8_t>& nu,uint32_t merk);
bool Lees(const std::string& bytes,std::vector<uint8_t>& nu,int* hoeveel=nullptr,uint32_t* merk=nullptr);      // laid over what is in `nu`; false: nothing was touched

// ---- His feet. The body is a post of .28 to each side and 1.7 high. A step of one block he takes by himself, as if there were a slope before it: so his
// height never jumps, and the lens behind him stays calm on a stair. Two blocks high stops him; with a jump he pulls himself onto those as well.
struct Voeten
{
    double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.;                   // metres from the corner, z above the sea
    double grond=0.;                                           // the level he stands on (or last stood on)
    bool los=false,zwemt=false;                                // off the ground, in the water
    double water=-99.;                                         // the surface of the water he is in, or -99
    double glij=0.,glx=0.,gly=0.; int glcel=-1;                // 0 to 1: how much he slides on ice, and which way it goes down here
    double hup=0.;                                             // seconds left of a hop that something gave him: his own steering waits
    int stoot=0;                                               // what happened in this step: see Stoot
    double klap=0.;                                            // how fast he came down
    double klem=0.; int bevrijd=0;                             // how long he has been inside something, and how often he was lifted out
};
enum Stoot { Neer=1,Heet=2,Veer=4,Plons=8,Hoofd=16,Op=32,Los=64 };      // came down; hot: lava; a bouncy block; splash; bumped his head; climbed up; freed
struct Wil { double vx=0.,vy=0.; bool spring=false; double op=0.; double sprong=6.9; bool houdt=false; double nat=.45; };       // where he wants to go, a jump, up or down in the water; the jump key is held; how much slower he wades
constexpr double Lang=1.7,Dun=.28,Stap=1.05;
void Loop(const Grond& g,Voeten& v,const Wil& w,double dt);
bool Past(const Grond& g,double x,double y,double z,double hoog=Lang-.05,double half=Dun);     // is there room for him
double Stahoogte(const Grond& g,double x,double y,double z);   // the highest place at or under z+.6 that carries a foot, metres above the sea; -99: only sea
double Rijhoogte(const Grond& g,double x,double y,double z);   // the same for wheels: steps of one block become a slope
double Wielhoogte(const Grond& g,double x,double y,double z,double r);      // and for the fat wheels of the block car: over the tops of the blocks, as smooth as `r` metres to either side make it
bool Wieldicht(const Grond& g,double x,double y,double z,double r,double tall,double laag);      // and does it stand against something there
double Spiegel(const Grond& g,double x,double y,double z);    // the surface of the water that covers this point, or -99
double Stil(const Grond& g,double x,double y,double z,double water);      // how high the water stands above somebody at z: what falls past him with air beside it does not make him deep
bool Dicht(const Grond& g,double x,double y,double z,double straal,double hoog);               // something solid in that round room, from z up to z+hoog
bool Uitweg(const Grond& g,double x,double y,double z,double& ux,double& uy,double& uz);       // the nearest dry place where he can stand
int Dozen(const Grond& g,int i,int j,int k,double (&uit)[2][6]);                               // what of that cell is solid: x0 y0 z0 x1 y1 z1 from the corner of the island, z above the sea. A fence reaches out to its neighbours
}
