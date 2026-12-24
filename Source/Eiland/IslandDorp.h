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
const Baan& Slee();
const Baan& Mijn();

// ---- What stands where: the same table for whoever builds, whoever walks and whoever looks.
struct Doos { float x0,x1,y0,y1,low,top; bool deck; };
struct Licht { float x,y,z,power,r,g,b,size; };
struct Plek { const char* naam; float x,y,z; };
struct Blad { float x,y,z,yaw,wide,high,r,g,b; int kind,leaves; };
struct Vorm { const char* naam; float front,diep; const Doos* dozen; int nDozen; const Licht* lampen; int nLampen; const Plek* plekken; int nPlekken; const Blad* bladen; int nBladen; };
struct Huis { const char* naam; double x,y,z,yaw; int gebied; const Vorm* vorm; };
enum Gebied : int { Winter, Goud, Overal, Boer, Race, Kart };
const std::vector<Huis>& Huizen();
const Vorm* VormVan(const char* naam);
V Buiten(const Huis& h,double x,double y,double z);     // from the model into the world: x to the right of whoever looks at the front, y towards them
bool Vind(const Huis& h,const char* plek,V& at);

struct Stuk { const char* naam; float x,y,z; };          // a model along a line, or a rock: made in world axes round this point
const std::vector<Stuk>& Stukken();
struct Kijker { V at; double yaw; bool vlag; };          // who stands on the stands along the great jump (yaw in degrees)
const std::vector<Kijker>& Kijkers();
struct Paal { float x,y,yaw; };                          // a lamp post in the winter village, from its middle; which way its arm reaches, degrees
const std::vector<Paal>& Lantaarns();
struct Pad { double x,y; float halfx,halfy,yaw; int gebied; };      // trodden ground: nothing grows there (yaw in degrees)
const std::vector<Pad>& Voetpaden();
void Glijbanen(std::vector<Chute>& chutes);              // the slides from the roof terraces of the racing teams
void Bergbanen(std::vector<Chute>& chutes);              // the lift and the slide of the tower on the summit
void Muren(std::vector<Block>& walls);                    // the walls and floors of all of them, and of the masts and the high trestles
// What stands under the sledge run: s along it, how high its floor is above the ground there. Lower than `Stut` it lies on a bank of snow.
constexpr double Stut=2.2,Helling=1.6;                   // and how gently that bank goes down: metres aside for one metre down
struct Bok { double s; V top; double ground,yaw; };       // a trestle under the run: where, the ground under it, across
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
const std::vector<Bel>& Bellen();
const std::vector<double>& Schansen();                   // where the run throws a sledge into the air
const std::vector<Bel>& Klompen();                       // lumps of gold beside the mine train: w is the side, -1 or 1
constexpr double Goot=1.70;                              // the gutter is part of a pipe this wide (radius)
constexpr double Rand=1.12;                              // and goes up this far, radians
}

struct Dorp
{
    enum class Say : uint8_t { Deur, Bel, Vertrek, Aankomst, Mast, Glij, Val, Tik, Finish, Juich, Ketting, Goud, Rem, Kerkklok, Klap, Piano, Glas, Hamer, Plons, Pan, Pomp, Stap, Parachute, Jodel, Sneeuw, Fluit, Knor, Melk, Vol, Ei, Hooi, Zwiep, Wiel, Klaar, Vlag, Bokaal, Hap, Hijs, Wappert, Koepel, Ster, Honderd, Geland, Aanloop };
    struct Event { Say what=Say::Stap; double x=0.,y=0.,z=0.,size=1.; int who=-1; };
    std::array<Event,64> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int who=-1) { ring[size_t(events&63)]={what,x,y,z,size,who}; ++events; }

    enum Ride : uint8_t { None, Cabin, Sledge, Behind, Train, Wiek };
    Ride on=None; double since=0.; int rides=0;          // `rides` counts, so that the camera knows a new one
    bool Busy() const { return on!=None; }
    struct Seat { double x,y,z,fx,fy,fz,ux,uy,uz; };
    Seat Sits() const;
    enum class Offer : uint8_t { Nothing, Cabin, Sledge, Behind, Train, Off, Jump, Thing, Wiek };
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
        bool rijdt=false; double s=0.,v=0.,w=0.,dw=0.,hop=0.,dhop=0.; int bellen=0,volgende=0; double schraap=0.,klaar=0.,tijd=0.; uint32_t gehad=0;
    } slee;
    struct Ander { bool rijdt=false,achterop=false; double s=0.,v=0.,w=0.,hop=0.,age=9.; int bij=-1; };
    std::array<Ander,8> anderen;                         // the sledges of his friends
    int bij=-1;                                          // behind whom he sits
    int runs=0,best=0;                                   // how often he came down, and most bells
    static dorp::Punt OnSledge(double s,double w,double hop);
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
    enum class Kind : uint8_t { Kerkklok, Deur, Piano, Bar, Aambeeld, Douche, Goudpan, Pomp, Jodel, Loket, Vuur, Melk, Ei, Big, Wiel, Vlag, Bokaal, Friet, Hijs, Ster };
    struct Thing { Kind kind; dorp::V at; double yaw=0.,reach=1.8; double a=0.,v=0.,clock=0.; int count=0,who=-1,eerst=-1; };      // `eerst`: the first of four wheels that belong together
    static constexpr double Wissel=1.1,Rijdt=6.;         // so long one wheel takes; so long the car runs when all four are on
    double snelst=99.;                                   // the quickest four wheels so far, in seconds
    bool Kan(const Thing& t) const;                      // whether E does anything there now
    std::vector<Thing> things; void Lay();
    void Touch(Game& g,int i,bool mine);

    struct Note { int kind=0,which=0; double a=0.,b=0.; };
    enum Kind_ : int { Goes=1, Touched=2, Heap=3, Flies=4 };
    void Step(Game& g,const Control& c,double dt);
    double Floor(double x,double y,double z,double f) const;
    bool Solid(double x,double y,double z,double radius,double tall) const;
    double cheer=0.; int stars=0;                        // bits: things he did for the first time (1 sledge run, 2 twenty bells, 4 mine train, 8 cable car, 16 church bell, 32 once round on the mill, 64 into the hay, 128 four wheels, 256 the flag, 512 hoisted on the summit, 1024 three hundred metres far)
    double clock=0.;

private:
    double called=0.; double shown=0.; bool ready=false; double sight=0.; bool wakeWinter=false,wakeGold=false,wakeFarm=false; double viel=0.; uint32_t dob=77u;
    struct Him { double x=0.,y=0.,z=0.; bool foot=true; } him; std::vector<dorp::V> others;
    void Cable(Game& g,const Control& c,double dt);
    void Glide(Game& g,const Control& c,double dt);
    void Roll(Game& g,const Control& c,double dt);
    void Farm(Game& g,const Control& c,double dt);
    void Spring(Game& g,double dt);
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
