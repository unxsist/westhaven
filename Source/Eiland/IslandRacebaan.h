#pragma once

// The track for his toy cars, that he clicks together himself. A piece has ends; an end that lies near another end finds it, a piece that does not fit bends
// along until it does, and what cannot be driven cannot be laid. Out of the pieces comes one road, and everything on wheels goes along it with the speed it
// gets from height and from a push: round through a loop, over a jump, up in a lift. Whoever only holds the gas gets round; whoever falls off tumbles, lands
// on his wheels and is back before he has thought about it.
// Plain arithmetic, no engine and nothing of the game: metres and seconds, x east, y south, z up, a yaw that grows to the right, as everywhere else.
// The room is told by a Kamer: the real house with its furniture, or an empty floor in a test. The pieces and the road are in IslandRacebaan.cpp, the cars
// and the lens in IslandRacebaanRit.cpp, the tracks that lie ready in IslandRacebaanKlaar.cpp.
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace island::racebaan
{
struct V3 { double x=0.,y=0.,z=0.; };
inline V3 operator+(const V3& a,const V3& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V3 operator-(const V3& a,const V3& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V3 operator*(const V3& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double Dot(const V3& a,const V3& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V3 Kruis(const V3& a,const V3& b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }      // Kruis(up, ahead) is to the right
inline double Lang(const V3& a) { return std::sqrt(Dot(a,a)); }
inline V3 Een(const V3& a) { const double l=Lang(a); return l>1.e-12?a*(1./l):V3{1.,0.,0.}; }
inline V3 Heen(double yaw) { return {std::cos(yaw),std::sin(yaw),0.}; }
inline V3 Rechts(double yaw) { return {-std::sin(yaw),std::cos(yaw),0.}; }

constexpr double Zwaar=1.75;                               // how hard a toy car falls, m/s2: seen from as near as a mouse, that is as heavy as a real one
constexpr double Half=.20,RandHoog=.03,Dik=.02;            // half the road, how high its two round edges are, how thick it is
constexpr double Ruim=.25;                                 // what stays free above the road
constexpr double Naast=.50;                                // so far beside where he went in he comes out of a loop
constexpr double Korrel=.03;                               // from point to point along the road

// ---- The room it lies in.
struct Kamer
{
    virtual ~Kamer()=default;
    virtual bool Vrij(const V3& p) const { return p.z>0.; }                   // open air?
    virtual bool Zuil(const V3& p,double hoog) const { for(double z=0.;z<hoog;z+=.04) if(!Vrij({p.x,p.y,p.z+z})) return false; return Vrij({p.x,p.y,p.z+hoog}); }      // nothing from here to so far above it?
    virtual double Vloer(const V3& p) const { return p.z>=0.?0.:-1.e9; }     // the floor, the carpet, the table that is under this point
    virtual bool Binnen(const V3&) const { return true; }                     // is this still a place where he may build?
};

// ---- The pieces. Saved by number: add at the end, never in between.
enum class Soort : uint8_t { Recht, Bocht, Helling, Lus, Kurk, Duwer, Lanceer, Sprong, Kruis, Lift, Wissel, Invoeg, Brug, Buig, Count };
constexpr int Soorten=int(Soort::Count),Aangeboden=int(Soort::Buig);      // the last one only comes by itself: it bends between two ends that find each other
const char* Naam(Soort s);
int Maten(Soort s);                                        // in how many sizes
// What the road is at a place.
enum : uint16_t { Duwt=1, Lanceert=2, Vlucht=4, Rond=8, Draait=16, Heft=32, Kruist=64, Splitst=128, Vast=256 };      // Vast: nobody falls off here, and nobody stops

struct Eind { V3 at; double yaw=0.; };
struct Stuk { Soort soort=Soort::Recht; uint8_t maat=0; bool links=false; uint8_t kleur=0; Eind van,naar; };
struct Keus { Soort soort=Soort::Recht; int maat=1; bool links=false; int kleur=0; };

// One point of the road, with what a car and the lens have to know there.
struct Punt
{
    V3 at,voor{1.,0.,0.},op{0.,0.,1.},gang{1.,0.,0.};      // voor: where his nose points; gang: where he goes (in a lift that is up)
    double bocht=0.,half=Half;                             // 1/m, above zero to the right
    double nodig=0.,hoogst=9.;                             // the speed he needs here to get through what comes, and the most that this road allows
    V3 kalm; double k=0.;                                  // the same road for the lens: past a loop, not round it; and how far along that
    double arm=.72,zij=0.,hoog=.25,toon=0.; V3 midden;     // how far behind and beside the lens stays, how high; toon: 1 while there is something to look at, round `midden`
    double til=0.;                                         // how much the road was raised here for its bank
    uint16_t soort=0;
};
struct Baanvak { int stuk=0,lijn=0; double lang=0.,stap=Korrel; std::vector<Punt> p; std::vector<int> na,voor; bool rond=false; double tot=0.; };      // rond: from here he can go on for ever; tot: how far to the start
struct Plek { int baan=-1; double s=0.; };

enum class Mis : uint8_t { Niets, Krom, Steil, Dicht, Baan, Vol };             // why a piece does not go there
struct Voorstel { bool goed=false; Mis mis=Mis::Niets; Stuk stuk; int aan=-1; bool achteruit=false,sluit=false; double moeite=0.; bool tussen=false; Stuk eerst; int wijkt=-1; Stuk weg; };      // aan: the piece it clicks to; sluit: its far end clicks as well; tussen: a bend comes before it, `eerst`; wijkt: that piece makes room and becomes `weg`

class Racebaan
{
public:
    std::vector<Stuk> stukken;
    std::vector<Baanvak> banen;                            // the road, made out of the pieces by Reken
    int versie=0,start=-1; double omloop=0.;               // goes up with every change; the road where a ride begins; how long it is once round, or to its end

    // Where this piece would lie if he put it down now: `waar` is where he points, `yaw` which way he looks.
    Voorstel Proef(const Kamer& k,const Keus& wat,const V3& waar,double yaw) const;
    int Leg(const Kamer& k,const Voorstel& v);             // puts it there, and lets ends that lie near find each other. How many pieces came
    int Klik(const Kamer& k,const Keus& wat,const V3& waar,double yaw) { return Leg(k,Proef(k,wat,waar,yaw)); }
    bool Rondmaken(const Kamer& k,int zoeken=4000);       // one press: whatever is still open is made round
    bool Terug(const Kamer& k); bool Haal(const Kamer& k,int stuk); void Leeg();        // the last one back; this one away; all of it
    int Bij(const V3& p,double reik) const;                // the piece nearest to this place, or -1
    bool Dicht(const V3& van,const V3& naar) const;        // does the road itself stand between these two? (through the rungs of a loop and a lift one can look)
    bool Onder(const V3& p,double reik,Plek& uit) const;   // the road right under this place, for whoever falls on it
    std::string Tekst() const; bool Lees(const std::string& s);
    void Reken(const Kamer* k=nullptr);                    // the road out of the pieces. Leg, Terug, Haal and Lees do it themselves
    bool Past(const Kamer& k,const Stuk& s,Mis* waarom=nullptr,int niet=-1,double speling=-.02) const;      // speling: for what lies already, and leans along with its neighbours

    Punt Op(const Plek& p) const;
    double Lengte() const { double l=0.; for(const Baanvak& b:banen) l+=b.lang; return l; }
    bool Gesloten() const { return start>=0 && banen[size_t(start)].rond; }

    // For whoever draws it or lays a track by hand.
    static Stuk Maak(const Keus& wat,const Eind& van);     // where it ends when nothing pulls at it
    static std::vector<Eind> In(const Stuk& s); static std::vector<Eind> Uit(const Stuk& s);
    static bool Buigbaar(Soort s) { return s==Soort::Recht || s==Soort::Bocht || s==Soort::Helling || s==Soort::Buig; }
    static double Lusmaat(int maat); static double Lusver(int maat);           // its radius; and how much further he comes out of it than he went in
    bool Los(const Eind& e,bool uit) const;                // does nothing click to this end?
    Stuk& Bij(const Stuk& s) { stukken.push_back(s); lagen.push_back({}); return stukken.back(); }      // without asking: only for the tracks that lie ready, and then Reken
private:
    struct Laag { int n=1,wijkt=-1; Stuk was; }; std::vector<Laag> lagen;      // how many pieces came with each press, and which one made room for them
    struct Hok { int baan,punt; };
    std::vector<std::vector<Hok>> hokken;                  // the points of the road by place, to find what is near
    static size_t Hoknr(int x,int y,int z); template<class F> void Rondom(const V3& p,double reik,F&& f) const;
    bool Weg(const Kamer& k,const Eind& begin,const Eind& doel,int zoeken);
    Voorstel Aan(const Kamer& k,const Keus& w,const Eind& aan,bool achter,bool los) const; bool Verderop(const Kamer& k,const Eind& e,const Stuk& s,int niet=-1) const; bool Wijken(const Kamer& k,const Keus& w,int nr,Voorstel& v) const;
    void Zoeken(const Kamer& k,int& erbij);
    void Snelheden(); void Kijklijn(const Kamer* k);
};

// ---- A toy car: the ride as it is on his shelf. All of them about as long as his hand, or a bus would not go round in a loop.
struct Speelgoed { double lang=.30,breed=.14,as=.18,vlug=1.; };
Speelgoed Verklein(double lang,double breed,double as,double top);             // out of the sizes and the speed of the real one

struct Hand { double gas=0.,rem=0.,stuur=0.; bool snel=false,hop=false; };
struct Auto
{
    enum Stand : uint8_t { Rijdt, Spant, Valt, Keert } stand=Rijdt;            // Spant: on the launcher, pulled back
    Speelgoed maat; Plek plek; double w=0.,e=0.,hop=0.,hv=0.,v=0.;             // beside the middle, askew, above the road
    V3 at,voor{1.,0.,0.},op{0.,0.,1.};                                         // the middle between its wheels
    double stuur=0.,wiel=0.,duw=0.,klap=0.,span=0.,vast=0.,rand=0.,t=0.,stil=0.;      // duw: how long a push still lasts; rand: how long he has been pressing over the edge; vast: nobody falls so soon again
    int kleur=0,ronde=0,kies=0;                                                // kies: which way he steered last before a split, -1 left, 1 right, 0 as it comes
    int botst=0,landt=0,viel=0,sprong=0,lus=0,geduwd=0,schoot=0,einde=0,knip=0;       // counted, for the sounds and the pictures; knip: he is somewhere else at once, and the lens too
    std::array<int,24> was{}; int eerder=0;                                    // the roads he came along, for whoever looks back
    V3 vaart,om; double tol=0.; std::vector<V3> spoor; Plek terug; V3 van; double duur=0.; bool recht=false,verweg=false;      // falling: how fast and round what; the way he came; and where he goes on
    double ver=0.;                                                             // all he drove, in metres along the road
};

class Rit
{
public:
    std::array<Auto,4> autos; int aantal=1; double klok=0.; int gezien=-1;
    bool rust=false;                                       // nobody sits in it: all of them roll out to a place where they can stand
    void Zet(const Racebaan& b,int hoeveel=1);             // at the start, his own in front
    void Zet(const Racebaan& b,int hoeveel,Plek waar);     // the same at a place on the road, on their way already
    static bool Dichtbij(const Racebaan& b,const V3& p,Plek& uit);      // the place nearest to this point where a ride can begin: level, and clear of a loop or a jump
    void Stap(const Racebaan& b,const Kamer& k,const Hand& h,double dt);
    int Stand(const Racebaan& b,int nr=0) const;           // 1: in front
    static Plek Verder(const Racebaan& b,Plek p,double ds,const Auto& a);      // further along the road, or back the way he came
private:
    void Rijd(const Racebaan& b,const Kamer& k,Auto& a,const Hand& h,double dt); void Val(const Racebaan& b,const Kamer& k,Auto& a,double dt); void Keer(const Racebaan& b,const Kamer& k,Auto& a,double dt);
    void Af(const Racebaan& b,Auto& a,const V3& vaart,bool einde); void Pas(const Racebaan& b,Auto& a,double dt); Hand Ander(const Racebaan& b,int nr) const; Hand Uitrollen(const Racebaan& b,const Auto& a) const; void Duwen(const Racebaan& b,double dt); double Ver(const Racebaan& b,const Auto& a) const; bool Door(const Racebaan& b,Auto& a);
};

// The lens behind his car. The horizon stays level: past a loop it goes along beside it and lets him go round in the picture, and it only leans a little in a bend.
struct Kijker
{
    V3 oog,kijk{1.,0.,0.},boven{0.,0.,1.}; double yaw=0.,pitch=0.,rol=0.,fov=80.;
    void Stap(const Racebaan& b,const Kamer& k,const Auto& a,double dt,bool vers);
    static double Zicht(const Kamer& k,const V3& dak,const V3& oog,bool& dun);
    static void Wil(const Racebaan& b,const Auto& a,double zij,V3& naar,V3& doel,double& helt);      // where it wants to be behind a car that drives there, and where it looks
private:
    V3 mik,was,rest,vrest,af,vaf; double vyaw=0.,vpitch=0.,ver=1.,wens=0.,hoogte=0.,vhoog=0.,mis=0.,neer=0.,dichter=0.,valyaw=0.,valhoog=.38,omhoog=1.,vom=0.,dakz=0.,vdak=0.,open=1.,vopen=0.,tussen=0.,zij=0.,omweg=0.,hoger=0.,blind=0.,weer=0.; bool eerst=true,viel=false; int knip=0;
};

// ---- What lies ready: 0 a small round on the carpet, 1 the great one through his whole house, 2 only a launcher on an empty floor.
void Klaar(Racebaan& b,int welke,const Eind& waar={});
}
