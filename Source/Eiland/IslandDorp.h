#pragma once

// The villages and what one can do there: the cable car and the sledge run between the winter village and the summit, the mine train of the gold
// town, bells, swing doors, a piano, an anvil. Everything here is plain arithmetic, no engine. Who plays together sees the same: whoever touches a
// thing decides (`told`), the cable car and the train follow from one of the games and are put right quietly (`Show`).
// The pictures are in IslandDorpShow.cpp, the places in IslandDorpPlek.inl; lines and houses are made by Tools/dorp (IslandDorpLijn.inl, IslandDorpVorm.inl).
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Block;
struct Chute;

namespace dorp
{
struct V2 { double x=0.,y=0.; };
struct V { double x=0.,y=0.,z=0.; };
// A place on a line: where, which way ahead and which way up.
struct Punt { V at,ahead,up; };

// A line of points with a fixed step.
struct Baan
{
    const float (*p)[4]; int n; double stap; V2 begin; bool rond;
    double Long() const { return stap*double(n-1); }
    V At(double s) const;                               // smooth between the points
    double Lean(double s) const;
    double Bend(double s) const;                        // how sharply it turns, 1/m; above zero: to the right (y grows to the south)
    Punt On(double s) const;
    // The nearest place on it within `reach` metres in the plane, or below zero. `z`: only where the line is less than `tall` from it.
    double Near(double x,double y,double z,double reach,double tall,double* aside=nullptr) const;
};
constexpr int Sleebanen=2;                                // 0: over the snow from the summit; 1: over the ash of the volcano
const Baan& Slee(int baan=0);
const Baan& Vuurspoor();                                  // the floor of the cabin on the rack railway up the volcano
const Baan& Mijn();

// ---- What stands where: the same table for whoever builds, whoever walks and whoever looks.
struct Doos { float x0,x1,y0,y1,low,top; bool deck; };
struct Licht { float x,y,z,power,r,g,b,size; };
struct Plek { const char* naam; float x,y,z; };
struct Blad { float x,y,z,yaw,wide,high,r,g,b; int kind,leaves; };
struct Vorm { const char* naam; float front,diep; const Doos* dozen; int nDozen; const Licht* lampen; int nLampen; const Plek* plekken; int nPlekken; const Blad* bladen; int nBladen; };
struct Huis { const char* naam; double x,y,z,yaw; int gebied; const Vorm* vorm; };
enum Gebied : int { Winter, Goud, Overal, Boer, Race, Kart, Zee, Zon, Buit, Vulkaan };
const std::vector<Huis>& Huizen();
const Vorm* VormVan(const char* naam);
V Buiten(const Huis& h,double x,double y,double z);     // from the model into the world: x to the right of whoever looks at the front, y towards them
bool Vind(const Huis& h,const char* plek,V& at);

struct Toren { double x,y; };                            // the water towers of the gold town, from its middle; he walks under them, their feet stand 1.95 m to each side
constexpr Toren Watertorens[]={{-31.,33.},{126.,14.}};
struct Stuk { const char* naam; float x,y,z; };          // a model along a line, or a rock: made in world axes round this point
const std::vector<Stuk>& Stukken();
struct Kijker { V at; double yaw; bool vlag; };          // who stands on the stands along the great jump (yaw in degrees)
const std::vector<Kijker>& Kijkers();
struct Paal { float x,y,yaw; };                          // a lamp post in the winter village, from its middle; which way its arm reaches, degrees
const std::vector<Paal>& Lantaarns();
struct Pad { double x,y; float halfx,halfy,yaw; int gebied; };      // trodden ground: nothing grows there (yaw in degrees)
const std::vector<Pad>& Voetpaden();
double Voet(double x,double y,double z,bool zacht=false); // how much higher the drawn paving of a village lies than the land at z that carries him: for his shoes and his tyres (IslandRoadDeck.h); zacht: only where it is trodden snow, dust or clay
struct Hekje { double x0,y0,x1,y1; float half,low,top; };   // a seat wall or a rail along the sea, straight from one end to the other; heights above Ground
const std::vector<Hekje>& Hekken();
constexpr double PierY=115.,PierVan=98.,KopWest=-42.,KopOost=-10.,KopNoord=97.,KopZuid=133.,Plank=.06;      // the pier, metres from BeachX, BeachY (Tools/dorp/kust.py)
V2 Promenade(double s,V2* ahead=nullptr);                // the middle of the boardwalk, `s` metres from its western end; from BeachX, BeachY
double PromenadeLang();
double Landzij(double x,double y);                       // metres on the land side of the boardwalk and of the line it follows on both ends (from BeachX, BeachY); below zero: the beach
// ---- Zonnedorp. The little steam train goes round the village by the clock that everybody shares: it stands at the platform, pulls away, runs, brakes.
struct Stoomtijd { double kop=0.,v=0.; bool staat=false; double om=0.; };      // metres from the station to the middle of the engine, how fast, whether it stands, metres it has rolled in all
constexpr int Rijtuigen=4; constexpr double Rijtuig_[Rijtuigen]={0.,13.4,27.2,41.},ZomerHalf=5.35,Spoorhoog=.28;     // how far each hangs behind the engine; half as long as the summer carriage; the rails above Ground
Stoomtijd Stoom(double klok);
double OvaalLang();
V2 Ovaal(double s);                                      // the rails, s metres past the station
Punt Rijtuig(int i,double klok);                         // the middle of that carriage on the rail head; its two bogies ride on the line
struct Bloem { V at; float maat,yaw; };                  // a sunflower: how large, and which way it looks when nobody is there (radians)
const std::vector<Bloem>& Zonnebloemen();
constexpr double ReusX=47.,ReusY=47.;                    // the giant one in the middle of them, from VillageX, VillageY
// ---- Treasure island: the laughing skull (Tools/dorp/schedel.py, schat.py). A slide like a tear out of its eye, a barrel up to the crown, a rope from there to the ship.
void Schatbanen(std::vector<Chute>& chutes);
constexpr double SchedelY=-64.,KabelX=84.,KabelY=3.,KabelZ=2.5;      // its teeth, from TreasureY; where the rope ends, from TreasureX, TreasureY, Ground
V Kabel(double u);                                       // a place on the line his feet follow under the rope, u from 0 to 1
bool Schatvrij(double x,double y);                       // here no palm may grow: the skull, the way to its mouth, the rope to the ship, the crosses
const std::vector<V>& Fakkels();                         // where a flame burns: along the way from the jetty, beside the mouth, in the chamber
struct Zicht { double x0,y0,x1,y1; };
const std::vector<Zicht>& Bordzicht();                              // from the driving seat to every laughing sign: nothing grows there
constexpr double KampX=-24.,KampY=-101.;                 // the camp fire of the pirates
constexpr double GoudWijd=3.7,GoudHoog=1.75,TongHalf=1.95;       // the heap of gold in it; half as wide as the tongue
// ---- The volcano (Tools/dorp/vulkaan.py): the cabin that never leans, up to a deck on the rim; the spare one waits behind the stop in a shed.
void Vuurbanen(std::vector<Chute>& chutes);
constexpr double VuurStal=6.5;                           // metres behind the stop
V Vuurhalte(int einde);                                  // where a cabin stops: 0 below, 1 on the rim
void Zeebanen(std::vector<Chute>& chutes);               // the two slides from the tower on the head of the pier into the sea
void Glijbanen(std::vector<Chute>& chutes);              // the slides from the roof terraces of the racing teams
void Bergbanen(std::vector<Chute>& chutes);              // the lift and the slide of the tower on the summit
void Muren(std::vector<Block>& walls);                    // the walls and floors of all of them, and of the masts and the high trestles
// What stands under the sledge run: s along it, how high its floor is above the ground there. Lower than `Stut` it lies on a bank of snow.
constexpr double Stut=2.2,Helling=1.6;                   // and how gently that bank goes down: metres aside for one metre down
struct Bok { double s; V top; double ground,yaw; int baan=0; };       // a trestle under the run: where, the ground under it, across
const std::vector<Bok>& Bokken();

// ---- The rope of the cable car: `s` metres over the ground from the station in the valley, `side` -1 or 1.
constexpr int Masts=6;
struct Mast { double s; V foot; double rope; };         // the first and the last are the stations
const std::array<Mast,size_t(Masts)>& Rope();
double RopeLong();
Punt OnRope(double s,int side);
constexpr double Hang=4.19;                              // from the rope down to the floor of a cabin
constexpr double Apart=3.2;                              // each rope from the middle

// ---- The bells over the sledge run: each has its place across the gutter and its tone.
struct Bel { double s,w; int toon; };
const std::vector<Bel>& Bellen(int baan=0);
const std::vector<double>& Schansen(int baan=0);                   // where the run throws a sledge into the air
const std::vector<Bel>& Klompen();                       // lumps of gold beside the mine train: w is the side, -1 or 1
constexpr double Goot=1.70;                              // the gutter is part of a pipe this wide (radius)
constexpr double Rand=1.12;                              // and goes up this far, radians
}

struct Dorp
{
    enum class Say : uint8_t { Deur, Bel, Vertrek, Aankomst, Mast, Glij, Val, Tik, Finish, Juich, Ketting, Goud, Rem, Kerkklok, Klap, Piano, Glas, Hamer, Plons, Pan, Pomp, Stap, Parachute, Jodel, Sneeuw, Fluit, Knor, Melk, Vol, Ei, Hooi, Zwiep, Wiel, Klaar, Vlag, Bokaal, Hap, Hijs, Wappert, Koepel, Ster, Honderd, Geland, Aanloop, Klokje, Kiep, Plets, Trom, Slinger, Klokspel, Feest, Slag, Reus, Ritsel, Stoomfluit, Perron, Kist, Schep, Vondst, Lach, Munten, Tong, Schatfeest, Beving, Uitbarsting, Water, Geiser, Asrit, Tank, Getankt, Bordlach, Samenlach, Boing };
    struct Event { Say what=Say::Stap; double x=0.,y=0.,z=0.,size=1.; int who=-1; };
    std::array<Event,64> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int who=-1) { ring[size_t(events&63)]={what,x,y,z,size,who}; ++events; }

    enum Ride : uint8_t { None, Cabin, Sledge, Behind, Train, Wiek, Zomer };
    Ride on=None; double since=0.; int rides=0;          // `rides` counts, so that the camera knows a new one
    bool Busy() const { return on!=None; }
    struct Seat { double x,y,z,fx,fy,fz,ux,uy,uz; };
    Seat Sits() const;
    enum class Offer : uint8_t { Nothing, Cabin, Sledge, Behind, Train, Off, Jump, Thing, Wiek, Zomer };
    Offer Near(const Game& g) const;
    int thing=-1;                                        // which thing he stands at (Near); -1: none
    bool Use(Game& g);
    void Drop(Game& g);
    void Off() { on=None; }

    // ---- The cable car. Cabin 0 is in the valley at u=0 and on top at u=1, the other one the other way round.
    struct Lift
    {
        double s=0.,v=0.; int way=0; double rest=0.;     // metres from the valley of cabin 0; way 1 up, -1 down, 0 stands
        double sway[2]{},swing[2]{},open=1.,was=0.; int mast[2]{-1,-1}; int trips=0;
    } lift;
    int cabin=0,bench=0; double lookout=0.;
    double CabinAt(int k) const;                         // metres along the rope of that cabin
    dorp::Punt InCabin(int k,double x,double y,double z) const;       // a place in it, in the world (x across, y along towards the top, z above its floor)
    bool Called() const { return called>0.; }

    // ---- The sledge run.
    struct Slee
    {
        bool rijdt=false; double s=0.,v=0.,w=0.,dw=0.,hop=0.,dhop=0.; int bellen=0,volgende=0; double schraap=0.,klaar=0.,tijd=0.; uint32_t gehad=0; int baan=0;
    } slee;
    struct Ander { bool rijdt=false,achterop=false; double s=0.,v=0.,w=0.,hop=0.,age=9.; int bij=-1,baan=0; };
    std::array<Ander,8> anderen;                         // the sledges of his friends
    int bij=-1;                                          // behind whom he sits
    int runs=0,best=0;                                   // how often he came down, and most bells
    static dorp::Punt OnSledge(double s,double w,double hop,int baan=0);
    int last=-1;                                         // the last bell: which tone

    // ---- The mine train: three carts behind each other on their own.
    struct Trein
    {
        double s=0.,v=0.,rest=0.; bool out=false; int rounds=0; double roll=0.;
    } trein;
    static constexpr int Carts=3,Seats=6; static constexpr double CartGap=2.35;
    int place=0; double reik=0.; int goud=0,rondje=0; uint32_t geraapt=0; double berg=0.;     // `berg`: how high the heap of gold has grown, 0 to 1
    dorp::Punt InCart(int cart,double x,double y,double z) const;

    // ---- The farm. The mill has a swing at the end of every sail: it stays upright while the sails go round, four children fit on it. Where the sails are
    // follows from the clock they share, so that everybody sees the same without a word.
    struct Molen
    {
        bool er=false; dorp::V as; double yaw=0.,klok=0.;                      // the axle, where the front looks, the clock
        int wiek=-1; double wil=0.,zw=0.,dzw=0.,rond=0.;                      // on which sail he sits; he waits for the next one (seconds); how he swings; how far he went round
    } molen;
    static constexpr int Wieken=4; static constexpr double WiekLang=9.7,WiekUit=.62,Hangt=1.9,Toer=.36;
    double WiekHoek(int k) const;                        // of that sail, 0 is straight up
    dorp::V Pin(int k) const;                            // where its swing hangs
    dorp::Punt Schommel(int k,double zw) const;          // the seat of that swing
    dorp::V Voet() const;                                // where he stands to get on
    // Five piglets in their pen: they come running when somebody is near, crowd round him, and hop when he hops.
    struct Zwijn { double u=0.,w=0.,yaw=0.,v=0.,hop=0.,dhop=0.,tik=0.,doelU=0.,doelW=0.,wacht=0.,blij=0.; };
    static constexpr int Biggen=5; std::array<Zwijn,size_t(Biggen)> biggen; int stal=-1,eersteBig=-1;     // `stal`: the house of the pen in Huizen()
    dorp::V BigAt(int i,double* yaw=nullptr) const;
    // The heap of hay under the loft: he falls soft in it and it throws him up again.
    dorp::V hooi; bool heeftHooi=false; static constexpr double HooiWijd=2.45,HooiHoog=1.25;

    // ---- The great jump from the summit. While he flies, a lamp lights up over the arch for every hundred metres, each a tone higher; the people cheer.
    struct Vlucht { bool vliegt=false,aanloop=false; double ver=0.,verst=0.,grond=0.,brandt=0.,juich=0.; int honderd=0,lampen=0; } vlucht;
    static constexpr int Lampen=10;

    // ---- Things that answer: what it is, where, and how it moves now.
    enum class Kind : uint8_t { Kerkklok, Deur, Piano, Bar, Aambeeld, Douche, Goudpan, Pomp, Jodel, Loket, Vuur, Melk, Ei, Big, Wiel, Vlag, Bokaal, Friet, Hijs, Ster, Emmer, Trom, Slinger, Reus, Perronbel, Fluit, Kist, Kruis, Beving, Geiser, Tank };
    struct Thing { Kind kind; dorp::V at; double yaw=0.,reach=1.8; double a=0.,v=0.,clock=0.; int count=0,who=-1,eerst=-1,keer=0; };      // `eerst`: the first of four wheels that belong together
    static constexpr double Wissel=1.1,Rijdt=6.;         // so long one wheel takes; so long the car runs when all four are on
    double snelst=99.;                                   // the quickest four wheels so far, in seconds
    bool Kan(const Thing& t) const;                      // whether E does anything there now
    std::vector<Thing> things; void Lay();
    void Touch(Game& g,int i,bool mine);

    // ---- The beach. The great bucket fills by itself in half a minute, a little bell rings, and over it goes; the rope tips it at once, with whatever is in it.
    dorp::V emmer; bool heeftEmmer=false; static constexpr double Vult=28.,Kiept=3.6,Onder=4.4;      // the axle; how long it fills, how long it tips; how near is under it
    double nat=0.;                                       // so long he still drips

    // ---- Zonnedorp. He rides in the last carriage of the little train and pulls its whistle; two handles turn the parade round the clock tower, the faster the
    // quicker the tune, and with two it soon becomes a feast; the clock strikes the hours; the sunflowers look at whoever is nearest and a wave runs through them.
    double stoomklok=0.; int zetel=0; static constexpr int Banken=10;
    dorp::Punt InZomer(double x,double y,double z) const;       // x ahead, y to its right, z above the rail head
    dorp::V BankAt(int k) const;                         // the seat, in the carriage
    struct Stoet { bool er=false; dorp::V top; double a=0.,v=0.,noot=0.,feest=0.; int toon=0,uur=-1,slagen=0; double slag=0.; } stoet;
    struct Golf { double x=0.,y=0.,t=99.,hoog=1.; } golf;       // where a wave through the sunflowers began, how long ago, how high it goes
    int fluit=-1;                                        // which of the things is the whistle

    // ---- Treasure island. The skull laughs when somebody comes in or bounces on its tongue, and its eyes light up; whoever falls in the gold splashes it about.
    // Under eight crosses lies something, five spadefuls deep, with two twice as quick; what was dug up stands on the shelf in the chamber, and with all eight it is a feast.
    dorp::V schathoop,tong,kruin; bool heeftSchedel=false; double lach=99.,schatfeest=0.; int vondst=-1; double vondstTijd=99.; int diepst=0;
    static constexpr int Vondsten=8,Diep=5; static constexpr double Zweeft=5.;     // so many things, so many spadefuls; so long it hangs over its hole
    bool Heeft(int k) const { return stars>>(14+k)&1; }
    double Tonghoog(double u,double v) const;            // how high the tongue lies there: u across, v along it from its middle, outwards

    // ---- The volcano. The needle on the rim feels him jump: every landing makes it wilder, two shake twice as hard, and when it is in the red the mountain
    // answers with the greatest fountain of fire there is. Below, whoever pours water in the pipe gets it back as a geyser that takes him up.
    int beving=-1,geiser=-1; double uitbarsting=99.; int uitbarstingen=0; dorp::V pijp; static constexpr double Trilt=.17,Giet=2.6,Spuit=2.8,Pijpwijd=2.1;      // how much one landing gives; from the water to the geyser; how long it spouts; how near takes him along
    bool Spuiten() const { return geiser>=0 && things[size_t(geiser)].clock>.6 && things[size_t(geiser)].clock<=.6+Spuit; }

    // ---- The filling station: whoever stops beside a pump gets a full tank by himself; when somebody on foot pushes the pump as well it goes twice as fast.
    // Signs with a face beside the country roads: asleep until somebody comes, and the faster he goes by the harder they laugh. Their post is of rubber.
    struct Bord { dorp::V at; double yaw=0.; bool er=false; int hoe=0; double na=0.,toer=0.,buig=0.,vbuig=0.,kant=0.,laatst=99.; int wie=-1; std::array<float,9> stil{}; };
    std::vector<Bord> borden; static constexpr double Bordhoog=2.75;
    void Bordjes(Game& g,double dt);
    static constexpr double Vultank=3.6,Napret=1.5;          // so long it runs; so long the pump rests

    struct Note { int kind=0,which=0; double a=0.,b=0.; };
    enum Kind_ : int { Goes=1, Touched=2, Heap=3, Flies=4 };
    void Step(Game& g,const Control& c,double dt);
    double Floor(double x,double y,double z,double f) const;
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;     // from: where he stands now; whoever is in it already gets out, only further in is shut
    double cheer=0.; int stars=0;                        // bits: things he did for the first time (1 sledge run, 2 twenty bells, 4 mine train, 8 cable car, 16 church bell, 32 once round on the mill, 64 into the hay, 128 four wheels, 256 the flag, 512 hoisted on the summit, 1024 three hundred metres far, 2048 wet under the bucket, 4096 the feast of the parade, 8192 round with the little train, 14 to 21 what he dug up, 22 all eight, 23 from the crown into the gold, 24 down the run of ash, 25 the mountain answered, 26 up on the geyser, 27 a full tank)
    double clock=0.;

private:
    double called=0.; double shown=0.; bool ready=false; double sight=0.; bool wakeWinter=false,wakeGold=false,wakeFarm=false,wakeSea=false,wakeZon=false,wakeSchat=false,wakeVuur=false; double viel=0.,valt=0.,hoogst=0.,rondje_=0.; bool sprong=false,mondvol=false; int stuit=0; bool los=false; double plof=0.; uint32_t dob=77u;
    struct Him { double x=0.,y=0.,z=0.; bool foot=true; } him; std::vector<dorp::V> others;
    void Cable(Game& g,const Control& c,double dt);
    void Glide(Game& g,const Control& c,double dt);
    void Roll(Game& g,const Control& c,double dt);
    void Farm(Game& g,const Control& c,double dt);
    void Spring(Game& g,double dt);
    void Zonnig(Game& g,const Control& c,double dt);
    void Schateiland(Game& g,double dt);
    void Vuurberg(Game& g,double dt);
    void Tanken(Game& g);
    double Any(double a,double b) { dob=dob*1664525u+1013904223u; return a+(b-a)*double(dob>>8)/16777216.; }
    void Hear(Game& g);
    void Say_(Game& g,const Note& n);
    void Leave(int way);
    int StationNear(double x,double y,double z,double reach) const;   // 0 valley, 1 top, -1 neither
    dorp::V Platform(int station) const;
};

// The picture while something here carries him.
struct DorpView
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,fov=70.;
    void Step(const Game& g,const Dorp& d,double dx,double dy,double dt,bool fresh);
private:
    double lookX=0.,lookY=0.,still=9.,way=0.,tip=0.,back=5.,rise=2.; int mode=-1;
};
}
