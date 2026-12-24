#pragma once
// What follows the volcano, and what goes before it: the snowball, the raft, the cannons, the wings with the geese, the climbing trees with their ropes
// and the swing over the edge, the sunken city with the lantern fish, the jellyfish and the great bird that closes the ring. No engine.
// Part of IslandTochtKern.h: whoever wants this includes that.

struct Baan      // a smooth line through a few points, a place every metre
{
    std::vector<V> p; std::vector<double> koers; double lang=0.;
    void Trek(const std::vector<V>& knopen,double glad=0.);          // through these points; glad: so many metres of rounding
    Punt Op(double s) const;
    double Dichtst(double x,double y,double van,double tot) const;   // the place on it nearest to (x,y), between two places
};

// ---------------------------------------------------------------- the raft down the wildest river
struct Vlot
{
    static constexpr double Half=1.35,Begin=5.; static constexpr int Zitplaatsen=4;
    struct Water { Baan loop; std::vector<float> half,vaart; double zee=0.; };              // zee: where the river ends; from there it drifts to the beach
    static const Water& Rivier();
    struct Steen { double s,w,r; }; static const std::vector<Steen>& Stenen(); static const std::vector<double>& Kolken();      // rocks to bump off softly, and where the water goes round
    static double Drijft(const V& me);                          // who swims in the first part of the river: how far along it he is (else -1); the raft comes to him there
    static V Steiger();                                         // where he gets on
    static constexpr double HekR=2.45,HekVan=35.,HekTot=145.;   // the rope round the jetty, on both sides, in degrees from the raft (Tools/tocht/water.py, steiger); open to the raft and to the land
    static bool Vast(double x,double y,double z,double radius); // that rope holds him; he can hop over it
    double s=Begin,w=0.,v=0.,vw=0.,z=0.,vz=0.,draai=0.,vd=0.,rol=0.,neus=0.; bool lucht=false; double inLucht=0.,kolk=0.,bots=0.,nat=0.;
    int plaats=0,baas=-1,kolkNr=-1; double vertrek=0.; double slag=0.,rust=0.,samen=0.,hop=0.; int kant=1; double anderSlag=-9.;
    double otter=0.; int otterDoet=0;                           // the otter in front: 0 looks, 1 points at the fall, 2 holds on, 3 claps
    Punt Op() const; Zit Zitten(int plek) const; static double Ruimte(double s);
    void Los(double bij);                                       // puts it back at the jetty
    void Step(Kern& k,Game& g,const Control& c,double dt);
};

// ---------------------------------------------------------------- the snowball
struct Bal
{
    static const Baan& Pad();                                   // the way down the north side of the mountain, to where the river springs
    struct Pop { double x,y,z; int hoed; }; static const std::vector<Pop>& Poppen();      // snowmen that go along
    double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,r=.7,s=0.,koers=0.,stil=0.,tijd=0.; bool lucht=false; V ax{1.,0.,0.},ay{0.,1.,0.},az{0.,0.,1.};      // how it has turned
    uint32_t mee=0; int hoeden=0; std::array<double,32> weg{};              // which snowmen it took along; when they stand there again
    static V Start();
    Zit Zitten() const;
    void Step(Kern& k,Game& g,const Control& c,double dt);
};

// ---------------------------------------------------------------- the air
enum class Doek : uint8_t { Pak, Scherm };
struct Lucht
{
    struct Bel { double x,y,r,top,kracht; }; static const std::vector<Bel>& Warmte();     // columns of warm air
    static constexpr int Routes=3; static const Baan& Route(int nr);                       // 0 from the summit to the volcano, 1 from the crater to the trees, 2 with the great bird back to the summit
    static constexpr int Ganzen=7;
    Doek doek=Doek::Pak; int route=0; double x=0.,y=0.,z=0.,v=0.,vz=0.,koers=0.,rol=0.,neus=0.,in=0.,warm=0.,wind=0.,zucht=0.,klonk=0.;      // klonk: this column has been heard
    struct Gans { double x=0.,y=0.,z=0.,koers=0.,rol=0.,slag=0.; }; std::array<Gans,size_t(Ganzen)> gans; double gs=0.; bool vliegen=false;      // gs: how far along the route the first one is
    static V Start(int doek);
    void Op(Kern& k,Game& g,Doek d,int nr,V at,double yaw,double vaart,double stijgt);
    Zit Zitten() const;
    void Step(Kern& k,Game& g,const Control& c,double dt); void Vogels(Kern& k,double dt);
};

// ---------------------------------------------------------------- cannons that shoot softly
struct Kanon
{
    struct Plek { V at; double yaw; V doel; double top; int soort; }; static constexpr int Stuks=2; static const Plek& Van(int i);      // soort 0: he comes down under a parachute, 1: into the water
    static constexpr double Lont=2.9;
    int welk=-1; double tijd=0.; bool los=false; std::array<double,size_t(Stuks)> knal{},vuurt{};      // knal: how long ago it went off; vuurt: a friend sits in it
    static double Duur(int i); static V Baan_(int i,double t); static double Helling(int i);
    Zit Zitten(int plek) const; int plaats=0;
    void Step(Kern& k,Game& g,const Control& c,double dt);
};

// ---------------------------------------------------------------- the climbing trees over the lagoon
struct Boom
{
    struct Huis { V at; double r; };                            // a floor in a tree: the middle of its planks, and how far they go
    static constexpr int Huizen=4; static const Huis& Van(int i);
    struct Touw { V van,naar; double zak; }; static constexpr int Touwen=3; static const Touw& Lijn(int i); static V OpTouw(int i,double t); static double Lang(int i);
    struct Stam { V voet; double r,hoog,yaw; }; static constexpr int Stammen=4; static const Stam& Klimt(int i);      // a trunk with handholds: where one starts, how high the edge
    struct Schommel { V haak; double lang,yaw; }; static constexpr int Zwaaien=2; static const Schommel& Zwaai(int i);
    // on a rope
    int touw=-1; double t=0.,v=0.,wieg=0.,vwieg=0.;
    // along a trunk, or up any rock
    int stam=-1; double hoog=0.,om=0.,greep=0.; bool rots=false; double rx=0.,ry=0.,rz=0.,nx=1.,ny=0.,duwt=0.,moe=0.,duikt=0.;      // duikt: how high he began
    // the swing
    int zwaai=-1; double hoek=0.,vhoek=0.,zwier=0.; std::array<double,size_t(Zwaaien)> vrij{},vvrij{};      // how the empty ones hang
    struct Open_ { double hoek,half; }; static const std::vector<Open_>& Open(int i);      // where the rail of a floor is open (Tools/tocht/boom.py draws the same)
    struct Hut { int huis; double hoek,ver,diep,wijd; }; static constexpr int Hutten=2; static constexpr Hut Hut_[]={{0,.10,4.05,1.50,1.65},{2,.55,3.55,1.20,1.45}};      // on which floor, which way from the trunk, how far, half as deep and half as wide
    // The ledge of rock each tree stands on: v.z is where the foot of the tree is set, the stone goes on over it to RichelZ; koers looks out over the edge. Steen: the land with those ledges on it.
    struct Richel { V voet; double r,koers; }; static constexpr double RichelZ=1.08; static const Richel& Rots_(int i); static double Steen(double x,double y); static bool AanRichel(double x,double y,double z);      // at its side: rock like any other, he may climb it
    static double Vloer(double x,double y,double z,double f); static bool Vast(double x,double y,double z,double radius);
    Zit Zitten(const Kern& k) const;
    void Pakt(Kern& k,Game& g,int nr,double begin,double vaart);      // takes hold of a rope
    bool Rent(Kern& k,Game& g);                                       // runs off the floor at the rope: he has it in his hands
    void Step(Kern& k,Game& g,const Control& c,double dt); void Rots(Kern& k,Game& g,const Control& c,double dt);
};

// ---------------------------------------------------------------- under water
struct Diep
{
    static const Baan& Licht();                                 // the way the lantern fish swims: from the splash through the city to the gate of pearl
    static const Baan& Bel(); static const Baan& Kwalbaan();     // into the dry cave; and from there up through the sea into the sky
    static V Poort(); static V Troon(); static V Kwal();
    double vs=0.,vx=0.,vy=0.,vz=0.,vk=0.,blij=0.; bool wacht=true; V vis;      // the fish
    double s=0.,v=0.,glijdt=0.; V vanaf; int schat=0; double kist=0.; bool hier=false,binnen=false;
    struct Hoop { double x,y,r,hoog; }; static constexpr Hoop Bergen[]={{hol::SchatX-8.,hol::SchatZ_+6.,6.4,3.4},{hol::SchatX-7.,hol::SchatZ_-7.,5.2,2.6},{hol::SchatX+8.,hol::SchatZ_-9.,5.6,3.}};      // gold
    struct Blok { double x,y,hx,hy,yaw,onder,top; int soort; }; static constexpr Blok Stad[]={      // what stands in the streets: soort is the model (Tools/tocht/stad.py)
#include "IslandTochtStad.inl"
    };
    static double Vloer(double x,double y,double z,double f); static bool Vast(double x,double y,double z,double radius,double tall);
    Zit Zitten(const Kern& k) const;
    void Step(Kern& k,Game& g,const Control& c,double dt);
};
