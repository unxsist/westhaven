#pragma once

// The animals he rides on and lives with. He walks up to one and presses E: it goes down for him and turns its head, he strokes
// it, and up he goes. A triceratops and a long-neck walk through the city with him, a quick one runs, one flies, and in the sea
// there are a dolphin, a whale, a manta and a turtle. Whoever knows him comes to live on the meadow beside his house. And there
// is an egg, that hatches in his hands.
// Nothing gets hurt or broken: lamps bend and spring back, whoever falls lands on its feet, and E always lets him off.
// No engine types. How they move is in IslandDinoBody.h; the pictures and the sounds are in IslandDierenShow.cpp.
#include "IslandDinoBody.h"
#include <array>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Frail;

struct Dieren
{
    // Append only: the numbers are in his save.
    enum class Soort : uint8_t { Triceratops, Langnek, Renner, Vlieger, Kleintje, Dolfijn, Walvis, Manta, Schildpad, Paard, Olifant, IJsbeer, Lama, Draak, Leeuw, Zebra, Rendier, Krokodil, Giraf, Bruin, Reus, Mustang, Count };
    static constexpr int Count=int(Soort::Count);
    static constexpr int Drie=0,Lang=1,Ren=2,Vlieg=3,Klein=4,Dolfijn=5,Walvis=6,Manta=7,Schildpad=8,Paard=9,Olifant=10,Beer=11,Lama=12,Draak=13;
    // From here on they live in the wild (IslandDierenWild.h) and are only in this list while he rides one of them.
    static constexpr int Vast=14,Leeuw=14,Zebra=15,Rendier=16,Krokodil=17,Giraf=18,Bruin=19,Reus=20,Mustang=21;
    static bool Slurf(int i) { return i==Olifant || i==Reus; }      // Reus: the elephant of the herd
    enum class Waar : uint8_t { Land, Lucht, Zee };
    // How it is made: extents in metres at size 1, speeds in metres a second.
    struct Aard {
        const char* name; Waar waar; dino::Breed body; double scale; bool er;      // er: it is there (its model exists)
        double walk,run,fast,push,brake,turn,jump;                                  // turn: radians a second when it goes slowly
        double front,rear,half,tall,step,hang;                                      // step: what it steps over; hang: how deep it floats
        dino::V3 seat,seat2; const char* bone; const char* bone2;                   // where he sits, in the space of the model, and who sits behind him
        double low;                                                                 // of the body above the ground, for the picture (flyers)
        double wildX,wildY,range;                                                   // where it lives until it knows him: the old island
        double weiX,weiY;                                                           // and where it stands on the meadow by his house, from the middle of that
    };
    static const Aard& Van(int i);

    enum class Doet : uint8_t { Staat, Loopt, Eet, Slaapt, Kijkt, Volgt, Komt, Draagt, Speelt, Ei, Hand, Breekt, Mee };
    enum class Zeg : uint8_t { Stem, Zacht, Aai, Op, Af, Stap, Plons, Bonk, Boing, Glij, Vleugel, Spuit, Sprong, Land, Tik, Breek, Hap, Dans, Douche, Vuur, Buik, Koud, Trom, Fontein, Count };
    struct Event { Zeg what=Zeg::Stap; double x=0.,y=0.,z=0.,size=1.; int who=-1; };
    struct Dier {
        Soort soort=Soort::Triceratops; double scale=1.;
        double hx=0.,hy=0.,range=20.;                    // where it lives now
        double x=0.,y=0.,z=0.,yaw=0.,speed=0.,spin=0.,vz=0.,pitch=0.,bank=0.;
        bool air=false,swims=false;
        double deep=0.;                                  // the sea animals: how far it dived, below where it swims
        double gz=0.,gv=0.;                              // the way it would fly over the top of a hill
        Doet what=Doet::Staat;
        double clock=0.,wait=0.,luck=0.,call=0.,met=0.,stuck=0.,push=0.,leap=0.,since=99.;
        double leapX=0.,leapY=0.;                        // while it leaps onto something; when the little one hops, leapX: how high it lands, leapY: how much higher than usual
        double gx=0.,gy=0.,pace=0.; bool going=false;
        double stroke=0.,joy=0.,trip=0.,shake=0.;        // seconds left of: he strokes it, it is glad, it lies on its nose, it shakes itself dry
        int voices=0,jumps=0;                            // every third is another one
        double wijk=0.,terug=0.; int kijk=0;             // it bends off by itself: to which side; seconds it steps back; when it looks again
        dino::V3 van; int nr=-1;                         // riding along in his car or boat: where it jumped from (as the car sees it), and which one it sits on
        dino::V3 punt; bool vast=false;                  // the end of her trunk while he hangs on it, without its little shivers
        double mik=0.,straal=0.;                         // where the water out of her trunk goes: beside straight ahead, and how far (0: just forwards)
        double steigert=0.,buik=0.,douche=0.,vuur=0.;    // seconds left up on its hind legs; seconds on its belly; of water out of its trunk; of its breath
        double fontein=0.;                               // the whale blows him up on her fountain: how long already
        int gril=0,grillen=0; double eigen=0.,rustig=9.; // the llama has a mind of its own: what it does now, how long, and how long it still listens
        double flap=0.,air0=0.,lag=0.,roll=0.;           // air0: seconds in the air; roll: a corkscrew
        dino::V3 top{0.,-7.9,11.6},topV;                             // the long-neck: where she holds her head
        double swim=0.;                                  // the phase of its tail: the picture of a sea animal
        double kauwt=0.,zat=0.; int hapjes=0;            // seconds left of chewing, and of having had enough; how often he gave it something
        double opzij=0.;                                 // the long-neck: so long she is busy with, or has had enough of, looking for a place without a car under her; the little one: so long it has been held up
        double achter=0.; int benen=0,poging=0;          // metres it still steps back before it walks round; how many pieces round him are left; how often it looked for a way
        double omweg=0.;                                 // it walks round something that lies between him and it: seconds left; below nought: seconds until it looks again
        dino::Body body; dino::Feel feel; dino::Place at;
    };
    std::array<Dier,Count> all;
    std::array<dino::V3,Count> streek{};             // where the wild ones among his own live on this land (z: found already)
    static bool Er(int i) { return Van(i).er; }

    // ---- Riding.
    enum class Stap : uint8_t { Niets, Aai, Sprong, Rijst, Rijdt, Glijdt, Eraf, Mee };
    Stap stap=Stap::Niets;
    int mount=-1; double since=0.,slide=0.,slideV=0.;    // since: seconds in this part of it
    int last=-1;                                         // whom he rode last: that one comes when he whistles
    double cheer=0.;                                     // his arms go up
    bool Busy() const { return stap!=Stap::Niets; }
    bool Rides() const { return stap==Stap::Rijst || stap==Stap::Rijdt || stap==Stap::Mee; }
    int Wat() const;                                     // what he sits on: a number of Soort, -1 when on nothing
    const Dier& Onder() const { return Me(); }
    bool Strokes() const { return stap==Stap::Aai || petting>0.; }
    static constexpr int Walvissen=3;                                   // the pod out at sea: mother, sister and calf (Wild::school)
    static constexpr int Wilde=100;                      // whom he strokes (pats): from here on one that lives in the wild
    dino::V3 Geaaid(double* high=nullptr) const;         // where that one stands, and how high its back is
    dino::V3 Kop() const;                                // the top of its head, for his hand
    double Langszij() const;                             // and how far its side is from him
    struct Seat { double x=0.,y=0.,z=0.,fx=1.,fy=0.,fz=0.,ux=0.,uy=0.,uz=1.; };
    Seat Sits() const;                                   // under his hips, which way he looks and which way is up
    Seat Sits(int i,bool second) const;                  // on that one, in front or behind
    static Seat Op(int soort,const dino::Body* body,double x,double y,double z,double yaw,double pitch,double lean,double k,bool second);   // the same for any of them
    static double Hoogte(double t);                      // how high her fountain has him, by the second
    static void Opgetild(Seat& s,const Dier& b,bool second=false);   // and where he sits then, or the one behind him
    double Pace() const;
    // Stars, rings and the arrows on the road work from the back of an animal too (Game::Collect): how far it reaches, how far something is above or below the two of them, and a push.
    double Rijk() const; double Boven(double z) const; bool Vaart(double yaw,bool pijl); double vaart=0.; int vaarten=0;
    double Neus() const { return mount<0?0.:Van(mount).front*all[size_t(mount)].scale; }      // how far its nose is ahead of its middle
    // What drives and who walks in the city see something as big as this.
    struct Schim { double x=0.,y=0.,z=0.,yaw=0.,speed=0.,length=.6,width=.6; bool flies=false; };
    bool Schaduw(Schim& s) const;
    bool OpLand() const;                                 // on the back of something that walks: his dog trots along beside it
    bool Hoedt(double& x,double& y,double& z) const;     // and where beside it
    enum class Offer : uint8_t { Nothing, Mount, Stroke, Pick, Rub, Off, Achter, Appel, Gooi };
    Offer Near(const Game& g,int* who=nullptr) const;    // what E would do, standing where he stands
    bool Use(Game& g);                                   // the E key: true when it was for an animal
    void Step(Game& g,const Control& c,double dt);
    void Show(Game& g,double dt);                        // once for every picture
    void Drop(Game& g);                                  // off at once, beside it
    void Off() { stap=Stap::Niets; mount=-1; petting=0.; }   // he is somewhere else already
    void Whistle(Game& g);                               // whom he rode last comes to him; three times in a row: everybody who knows him
    void Haal(Game& g,int who);                          // that one comes, from out of his sight when it is far away
    bool Vang(Game& g,int who);                          // he falls through the air: it dives under him and catches him
    bool Vangt() const;
    void Horn(const Game& g,double x,double y);          // they hear something and look up
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;

    bool awake=false;
    double petting=0.; int pats=-1;
    unsigned kent=0;                                     // who knows him: one bit each. Nothing ever goes off again
    bool Kent(int i) const { return i>=Vast || (kent>>i&1u)!=0u; }
    // ---- The egg and who comes out of it. It grows a little whenever they do something together; from `Groot` on it carries him.
    double warm=0.,crack=0.,groei=0.,rust=0.; bool uit=false; double handen=0.;
    static constexpr double Groot=.55;
    static double Maat(double grown) { return .72+2.05*grown; }
    bool Held() const { return !uit && all[size_t(Klein)].what==Doet::Hand; }
    void Groeit(double much);
    // Small as it is it rides along wherever he goes: on the roof, on the deck, on the back seat. Too big for that it runs beside him, and in the end it carries him.
    static constexpr double Past=.44;
    struct Zit { double along=0.,side=0.,up=0.,yaw=0.; };
    static bool Zitplaats(const Game& g,int nr,Zit& q);   // nr 0: the little one; 1 and 2: whoever else climbs on. False: nothing to sit on
    static dino::V3 Opzit(const Pose& p,double along,double side,double up);
    std::string Pack() const;
    void Unpack(const std::string& s);

    // ---- What he has in his hand (IslandDierenVoer.cpp): an apple out of the crate beside the stable, or what he got at the fair. Whoever smells it
    // comes, and whoever got a bite knows him from then on. Nobody is ever hungry: they just like it. E throws it, and one of them catches it.
    struct Worp { bool er=false,ligt=false; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,t=0.,lang=1.; int naar=-1; dino::V3 van; } worp;
    double appel=0.;                                     // how much of the apple in his hand is left, 0: none
    int gepakt=0,gegooid=0,gegeten=0;                    // count on: for the sounds and the pictures
    int laatst=-1;                                       // who had the last bite
    int hapt=-1; double hapT=0.,hoogte=1.05;             // who is about to take a bite (from Wilde on: a wild one), how long already; how high he holds his hand
    double geurt=0.; dino::V3 geur;                      // is there something that smells good, and where
    bool Lekkers(const Game& g) const;                   // something to eat in his hand
    dino::V3 Hand() const;                               // where he holds it
    bool Reikt() const { return hapt>=0 && !worp.er && him.speed<.8; }      // he holds it out to somebody
    struct Krat { double x,y,z,yaw; }; static const std::vector<Krat>& Kratten(); bool Kist(double& x,double& y,double& z,double* yaw=nullptr) const;      // where the crate stands
    int Beet(Game& g,int wie);                           // that one takes a bite: how many it had by now
    bool Gooi(Game& g);

    // ---- What bends for them and springs back: lamps, signs, fences, young trees.
    struct Knik { int id=-1; double tilt=0.,rate=0.,dir=0.; bool held=true; };
    std::vector<Knik> knikken; int geknikt=0;            // counts on: the last one is at the back
    std::array<int,16> nieuw{};                          // the numbers of the last sixteen, for the picture

    std::array<Event,32> ring; int events=0;
    void Tell(Zeg what,double x,double y,double z,double size=1.,int who=-1) { ring[size_t(events&31)]={what,x,y,z,size,who}; ++events; }
    // Where the meadow beside his house is, how big, and is this on it?
    static constexpr double WeiX=-712.,WeiY=674.,WeiStraal=35.;
    static bool Wei(double x,double y,double more=0.);
    static void WeiPlek(double& x,double& y);            // from the old island to where it lies now
    static constexpr double NestX=-697.,NestY=650.;      // of the egg

    // ---- Everything else that lives here (foxes, deer, otters, birds, whoever walks along), and the animals of whoever plays with him:
    // IslandDierenWild.h. A box of which only its own file knows the inside; it copies along with the game.
    struct Wild;
    class Doos { Wild* in=nullptr; public: Doos(); Doos(const Doos& o); Doos& operator=(const Doos& o); ~Doos(); Wild& operator*() const { return *in; } Wild* operator->() const { return in; } };
    Doos wild;
    // The animals of whoever plays along (IslandDierenShow.cpp fills these in for every picture). He can climb on behind one of them.
    struct Vriend { int who=-1,soort=0; unsigned vlag=0; double x=0.,y=0.,z=0.,yaw=0.,speed=0.,pitch=0.,size=1.; };
    std::vector<Vriend> vrienden;
    int mee=-1;                                          // he sits behind that friend
    const Vriend* Van(int who,bool klein) const { for(const Vriend& v:vrienden) if(v.who==who && (v.soort>=32)==klein) return &v; return nullptr; }
    double Nacht() const { return nightly; }
    struct Zicht { double x=0.,y=0.,z=0.,yaw=0.,speed=0.,quiet=0.; bool foot=false,swims=false,flies=false; };
    // The one he rides pushes balls, crates and pins as a car does: its middle, half its length, width and height, and how fast it goes.
    struct Duw { double x=0.,y=0.,z=0.,yaw=0.,halfL=.3,halfW=.2,half=.3,vx=0.,vy=0.; };
    bool Duwt(Duw& q) const;
    void Opweg(const Game& g,std::vector<Pose>& to) const;   // the animals that stand or walk on the road, for the cars: they wait and go round
    bool Gezien(const Dier& b) const;                    // does he look that way? What nobody sees may be moved a little
    const Zicht& Hem() const { return him; }             // he, as the animals see him
    // The line from the lens to him. Whatever flies keeps two metres away from it, so that he can always see himself. Kijkt: here is the lens, for every
    // picture; Lijn: how far something is from the line; Ruimt: moves something that flies out of it, without a jerk. No lens: no line.
    static constexpr double Vrijuit=2.;
    void Kijkt(double x,double y,double z);
    double Lijn(double x,double y,double z) const;
    void Ruimt(double& x,double& y,double& z,double r=Vrijuit) const;
    double Tijd() const { return clock; }

    // It knows the way (IslandDierenPad.cpp): he does nothing for a while, and it walks on by itself to something worth seeing. A key, and he rides again.
    struct Pad { bool gaat=false,mag=true,kiest=false,er=false,echt=false; double stil=0.,lang=0.,rust=0.,x=0.,y=0.,r=3.; int nr=0,getoond=0,bij=-1; double verst=0.,vast=0.; std::array<dino::V3,10> was{}; std::vector<dino::V3> keus; bool klem=false; } pad;      // klem: something held it, so now the open side first
    double Vrij(const Game& g,const Dier& b,double way,double most) const;

    // ---- For the tests.
    int rides=0,leaps=0,splashes=0,bonks=0,geblust=0; double slid=0.;
    void Settle(const Game& g);
    void PutForTest(int i,double x,double y,double yaw,const Game& g);

private:
    Zicht him;
    double Lijn(double x,double y,double z,dino::V3& op,dino::V3& langs,double& deel) const;
    struct Blob { double x,y,r,low,high; int who; };
    std::vector<Blob> blobs;
    struct Kar { double x,y,z,cs,sn,halfL,halfW,high; };
    std::vector<Kar> karren; double karClock=0.;
    bool OpKar(const Dier& b,double x,double y,double yaw) const;
    bool Omweg(Game& g,Dier& b,double d,double dt);
    bool Hopt(Game& g,Dier& b,double d);                 // the little one, over whatever stands between them
    std::vector<dino::V3> trail; int trailAt=0;
    double clock=0.,nightly=0.,fromX=0.,fromY=0.,fromZ=0.,toX=0.,toY=0.,toZ=0.,fromYaw=0.,took=1.; int beatAt=0;
    mutable int zelf=-1;                                 // who asks: it does not stand in its own way
    unsigned dice=20261223u;
    double Rand() { dice=dice*1664525u+1013904223u; return double(dice>>8)*(1./16777216.); }
    double Hoog(const Game& g,const Dier& b,double x,double y,double z) const;               // the ground under it
    double Water(const Game& g,double x,double y,double z) const;
    double Gap(const Dier& b,double x,double y) const;
    bool Vol(const Game& g,const Dier& b,double x,double y,double yaw,double z) const;       // something stands there
    bool Schuif(Game& g,Dier& b,double yaw,double dt,double* lost);                          // one step on, along whatever is in the way
    double Wijkt(const Game& g,const Dier& b) const;                                         // where it bends off to by itself: -1..1
    void Zak(Game& g,Dier& b,double dt);                                                     // up, down, falling and floating
    void Stem(Game& g,Dier& b);
    void Draaf(Game& g,const Control& c,Dier& b,double dt);
    void Zweef(Game& g,const Control& c,Dier& b,double dt);
    void Zwemt(Game& g,const Control& c,Dier& b,double dt);
    void Nek(Game& g,const Control& c,Dier& b,double dt);
    bool Dwaalt(Game& g,Control& c,Dier& b,double dt);
    bool Gril(Game& g,Control& c,Dier& b,double dt);     // the llama does what it likes for a moment
    bool Glijdt(Game& g,const Control& c,Dier& b,double dt);   // the bear on its belly
    void Klim(Game& g,const Control& c,double dt);       // getting on and off
    void Leeft(Game& g,Dier& b,int i,double dt);
    void Zee(Game& g,Dier& b,int i,double dt);
    void Kleine(Game& g,Dier& b,double dt);
    static void Opgezeten(const Pose& p,Dier& b,const Zit& q);
    void Voert(Game& g,double dt);                       // the apple in the air, and who may have it now
    bool Ruikt(Game& g,Dier& b,int i,double dt);         // this one smells it; true: that is what it does now
    bool Meerijden(Game& g,Dier& b,double dt);          // the little one on his car; true: this step is done
    bool Loop(Game& g,Dier& b,double x,double y,double pace,double near,double dt);
    void Halt(Game& g,Dier& b,double dt);
    void Sproeit(Game& g,Dier& b,double dt);
    void Spuit(Dier& b,double dt);
    void Buigt(Game& g,double dt);                       // the lamps
    void Draag(Game& g);
    void Thuis(const Game& g,Dier& b,int i,bool far);
    bool Afstap(const Game& g,const Dier& b,double& x,double& y,double& z) const;
    void Framed(Game& g) const;
    Dier& Me() { return const_cast<Dier&>(static_cast<const Dieren*>(this)->Me()); }
    const Dier& Me() const;
    void Achterop(Game& g,const Control& c,double dt);   // behind a friend
};
}
