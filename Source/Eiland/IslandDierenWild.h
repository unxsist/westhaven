#pragma once

// What lives here by itself (IslandDieren.h): a fox with her cubs, deer at the edge of the wood, otters in the water, penguins that
// do what he does. They are where their country, the hour and the weather suit them, never at a fixed spot: somewhere near him, just
// out of sight, a family begins its day. Whoever stands still gets a visitor; whoever runs sees them go. Nobody is ever caught or
// lost. Also the animals of whoever plays along. No engine types; IslandDierenWildShow.cpp draws them.
#include "IslandDieren.h"
#include "IslandDierenZwerm.h"

namespace island
{
struct Dieren::Wild
{
    // ---- The animals the friends ride on and their little ones: worked out here from where the other game says they are.
    struct Ander { int who=-1; bool klein=false,vrij=true; double seen=0.; Dier dier; bool volgt=false; double ver=0.; std::vector<dino::V3> spoor; };      // volgt: it walks in the parade of that friend, `ver` metres behind him in the track he made
    std::vector<Ander> anderen;
    const Ander* Van(int who,bool klein) const { for(const Ander& a:anderen) if(a.who==who && a.klein==klein && !a.volgt) return &a; return nullptr; }

    // ---- The families. Append only: the numbers are in his save (who knows him), from bit 16 on.
    enum class Volk : uint8_t { Vos, Hert, Otter, Pinguin, Zebra, Giraf, Leeuw, Stokstaart, Konijn, Krokodil, Aap, Olifant, Eend, Bruin, Rendier, Flamingo, Wildpaard, Zeehond, Count };
    static constexpr int Volken=int(Volk::Count), Meest=94, Oude=12;                                  // Oude: so many of them have their bit in `kent`, the others in kent2
    static constexpr int Eerste[Volken+1]={0,4,10,13,22,28,31,36,43,49,51,56,59,66,69,74,82,88,94};      // which of `alle` belong to which family
    unsigned kent2=0u;                                                     // whom he knows of the families from Oude on
    enum class Doet : uint8_t { Rust, Eet, Loopt, Speelt, Kijkt, Weg, Bij, Zwemt, Drijft, Glijdt, Doen };
    struct Wezen {
        int volk=0,rol=0; bool is=false; dino::Breed breed=dino::Breed::Vos; double scale=1.;
        double x=0.,y=0.,z=0.,yaw=0.,speed=0.,spin=0.,vz=0.,roll=0.,deep=0.;
        bool air=false,swims=false,buik=false;
        double gx=0.,gy=0.,pace=0.,near=.4,wijk=0.; bool gaat=false; // where it wants to be, how fast, and round what
        Doet doet=Doet::Rust; double clock=0.,wait=1.,luck=0.,stroke=0.,joy=0.,call=0.,val=0.,hop=-1.; int maat=-1,voices=0; bool tikker=false;
        double helX=0.,helY=0.,lag=0.; int beurt=0;
        bool jong=false,mee=false,vliegt=false,weg=false; double duik=0.,pitch=0.,bank=0.,flap=0.; int gat=0;      // mee: it rides on the roof of his car; duik: down its hole; vliegt: on its wings
        bool inBeek=false;                                           // it is in a stream or a tarn on the land (looked at when it thinks)
        double kwijt=0.; bool waadt=false;                           // how long it has been far behind the one of its family that he rides; and then it follows through water too
        double kauwt=0.,zat=0.; int hapjes=0;                        // it chews; it has had enough for now; how many bites it had (IslandDierenVoer.cpp)
        dino::Body body; dino::Feel feel; dino::Place at;
    };
    std::array<Wezen,Meest> alle;
    struct Troep { bool is=false; double x=0.,y=0.,clock=0.,schrik=0.,hoort=0.,vertrouwen=0.,rust=0.,weg=0.,wx=0.,wy=0.; int beeld=0; double hx=0.,hy=0.,nx=0.,ny=0.,ren=0.,kant=1.,roept=0.; bool nat=false; };      // h: its home; n: water close to it (nat: there is); ren: they run along with him, on which side
    std::array<Troep,Volken> troepen;

    // ---- Birds that sit somewhere: the owl of the night, on a lamp or a sign near him and at last on his shoulder; and two storks, on
    // their nest on the pole beside his meadow. Append only.
    enum class Vlucht : uint8_t { Zit, Vliegt, Schouder, Nest, Wei, Kring, Samen, Hand };
    struct Vogel {
        bool is=false; int soort=0; Vlucht doet=Vlucht::Zit; double x=0.,y=0.,z=0.,yaw=0.,speed=0.,vz=0.,bank=0.,pitch=0.;
        double tx=0.,ty=0.,tz=0.,tyaw=0.; bool heen=false; Vlucht straks=Vlucht::Zit;       // where it flies to, and what it does there; heen: and then it is gone
        double clock=0.,wait=3.,luck=0.,call=0.,flap=0.,lag=0.; int voices=0,beurt=0;
        double lookX=0.,lookY=0.,lookZ=0.; dino::Body body; dino::Feel feel; dino::Place at;
        double kijkt=0.,wijkt=0.,recht=0.; bool muur=false;                                          // on the wing it looks before it: when again, how far it bends off round a trunk, and that there is a wall
    };
    static constexpr int VogelStem=200;                                    // Tell(Stem): Wilde + this + 0 is the owl, 1 the storks, 2 the toucans, 3 the wings of whoever takes off
    static constexpr int Uil=0,Ooievaar=1,Toekan=3,Vogels=6,UilBit=28;    // UilBit: the owl knows him (in his save, beyond the families)
    std::array<Vogel,Vogels> vogels;
    // The toucans of the jungle, three of them. The bite one of them took out of his hand: in its bill, thrown up, and gone (maat 0: not there).
    struct Hapje { int wie=-1; double t=0.,x=0.,y=0.,z=0.,maat=0.; } hapje;
    dino::V3 lens; double lensOud=9.;                  // where the camera stands, and how long ago that was (Dieren::Kijkt)
    bool opSchouder=false;                             // owls and toucans on his shoulder: off, they hid him from himself
    bool oerwoud=false; double oerKijkt=0.,schouderRust=20.; int toekWie=0,schouderWie=0;      // is he in their country; whose turn it is; and when one may sit on his shoulder again
    // He falls and whistles: how he falls, and from where it comes to him.
    bool vangt=false; double valX=0.,valY=0.,valZ=0.,vanX=0.,vanY=0.,vanZ=0.;
    // He rides one of them: which one. It stays one of its family, and they come along.
    int leen=-1; double zweef=0.;                       // zweef: the reindeer of the snow gallops through the air, and how many kicks it gave
    static int Rijdbaar(int volk);                     // the number it has among his own animals, or -1
    bool Leent(Dieren& d,int i);
    void Terug(Game& g,Dieren& d);
    bool Mee(Game& g,Wezen& w,double dt);
    bool Hond(const Game& g,Dieren& d,Wezen& w,const Troep& t);      // his dog and the little ones play together
    int blaf=-1; double blafRust=0.;
    int fluit=0; double fluitT=-99.,komT=0.; unsigned komen=0u;      // how many times he whistled in a row; and who is still to come, one after the other
    // The parade (IslandDierenStoet.cpp): who walks behind him, in which order, and the track he made.
    std::array<int,12> stoet{}; int lang=0,sporen=0; std::array<dino::V3,170> spoor; double trom=0.;
    int Rij(int i) const;                              // its place in the line, -1 when it is not in it
    void Roept(Dieren& d);
    void Stoet(Dieren& d,double dt);
    bool Loopt(Game& g,Dieren& d,Dier& b,int i,double dt);
    // For whoever plays along: the whole line as one number below a million, nought when there is none; and their parade, seen from here.
    unsigned Stoetcode() const;
    static int Stoetlijst(unsigned code,int* wie);     // back again: how many, and who
    void Volgers(Game& g,const Vriend& v,double dt);
    bool wad=false; double wadKijkt=0.;                // he is at the mud flats
    Zwerm zwerm;                                       // the starlings of the evening
    // The ball of the seals: on the nose of one of them (bij), on its way to another (naar; -2: to him), or it lies somewhere.
    struct Bal { bool is=false,ligt=false; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,t=0.,lang=1.,draai=0.; int bij=-1,naar=-1,keer=0,kopbal=0; } bal;
    static constexpr double BalStraal=.17;
    double toeter=0.;                                  // somebody honked just now
    static constexpr double PaalX=-746.,PaalY=655.,PaalHoog=6.6;          // the pole with the nest: the old island (Plek)
    double paalX=0.,paalY=0.,paalZ=-1.;                                    // and where it stands now; below nought: not yet known
    static constexpr double StalX=-722.,StalY=703.;                        // the open stable at the far side of the meadow; its open side looks over the grass (north)
    double stalX=0.,stalY=0.,stalZ=0.; bool gebouwd=false;                 // the walls are in the game
    // The pond at the edge of it: a rim of stones he can step over, water to his knees (Tools/dieren/spullen.py). The ducks and the flamingos that know him live there.
    static constexpr double VijverX=-689.,VijverY=699.,VijverHalfX=4.6,VijverHalfY=3.4,VijverRond=1.7,VijverDiep=.40;
    double vijverX=0.,vijverY=0.,vijverZ=0.;
    bool Vijver(double x,double y,double more=0.) const { return gebouwd && std::abs(x-vijverX)<VijverHalfX+more && std::abs(y-vijverY)<VijverHalfY+more; }
    static constexpr int Scholen=Walvissen;
    struct Pod { bool is=false,mee=false,gehoord=false; double x=0.,y=0.,way=0.,wil=0.,kijkt=1.,draait=0.,sprong=20.,roept=-1.,lag=0.,zingt=9.,ronde=0.,kant=1.,sinds=0.; int zoekt=0,nr=0,sprongen=0,pluimen=0,antwoorden=0; } zwemt;
    std::array<Dier,Scholen> school;
    std::vector<char> kratGoed;                                            // which of the crates along the roads stand free (Dieren::Kratten)
    double kistX=0.,kistY=0.,kistZ=-1.;                                    // the crate with apples beside the stable
    bool Ruikt(Game& g,Dieren& d,Wezen& w,Troep& t,double dt);
    int nestNr=0; double nestX=0.,nestY=0.,nestZ=-1.,nestKijkt=0.;            // where the storks live now: 0 on the pole beside his meadow, 1 on the church of the old town; nestZ: what they stand on
    static bool Kerk(double& x,double& y,double& z);                       // the ridge of that church, where its nest lies; false when there is none
    void Nest(double dt,double x,double y);
    double klept=0.;                                                       // seconds left of the storks clapping with their bills
    void Paal(const Game& g);
    void Bouw(Game& g);                                                    // once: the pole and the stable are solid, and he can stand on the roof

    void Step(Game& g,Dieren& d,double dt);
    void Show(Game& g,Dieren& d,double dt);
    bool Past(const Game& g,int volk,double x,double y) const { return Land(g,volk,x,y) && Uur(g,volk,x,y); }     // would they live here, at this hour and in this weather?
    bool Land(const Game& g,int volk,double x,double y) const;             // is this their country?
    bool Uur(const Game& g,int volk,double x,double y) const;              // and are they about now?
    // Every family has its homes, in the same places every day and on every PC: one, or none, in each square of the land. They are at
    // home before he comes near, out of his sight, and they are there again when he comes back.
    struct Huis { int i=0,j=0; bool goed=false; double x=0.,y=0.; };
    std::array<std::vector<Huis>,Volken> huizen;
    bool Woont(const Game& g,int volk,int i,int j,double& x,double& y) const;
    bool ThuisVan(const Game& g,int volk,int nth,double away,double& x,double& y,double& hisX,double& hisY) const;          // the nth home of that family, the nearest to his house first, and a free spot so far from it to look at them (for the films)
    bool Zet(Game& g,Dieren& d,int volk,double x,double y);                // here they are
    void Weg(int volk);
    int Dichtbij(const Dieren& d,double x,double y,double z,double within) const;          // the nearest one he could stroke, -1; the one that would carry him goes before a foal at his sleeve
    int Aait(Dieren& d,int i,double hisX,double hisY);                     // he strokes that one
    void Hoort(double x,double y);                                         // somebody honks or whistles there
    static bool Kent(const Dieren& d,int volk) { return volk<Oude?(d.kent>>(16+volk)&1u)!=0u:(d.wild->kent2>>(volk-Oude)&1u)!=0u; }
    void Opweg(const Game& g,std::vector<Pose>& to) const;                 // whoever stands or walks on the road: the cars wait for them
    bool Tak(const Game& g,double x,double y,double from,double to,double& px,double& py,double& pz);   // a lamp or a sign to sit on
    static const char* Naam(int volk);
    int aait=-1;                                                           // whom he strokes
private:
    double klok=0.,regie=1.,lawaai=0.,net=2.,wasX=0.,wasY=0.; int zoek=0; bool sprong=false,sprongNu=false; double horde=0.;
    unsigned dice=77123u;
    double Rand() { dice=dice*1664525u+1013904223u; return double(dice>>8)*(1./16777216.); }
    void Regie(Game& g,Dieren& d);
    void Denk(Game& g,Dieren& d,Wezen& w,double dt);
    void Vossen(Game& g,Dieren& d,Wezen& w,Troep& t,double dt);
    void Herten(Game& g,Dieren& d,Wezen& w,Troep& t,double dt);
    void Otters(Game& g,Dieren& d,Wezen& w,Troep& t,double dt);
    void Pinguins(Game& g,Dieren& d,Wezen& w,Troep& t,double dt);
    // IslandDierenKudde.cpp: the families of the new land.
    void Kudden(Game& g,Dieren& d,Wezen& w,Troep& t,double dt);
    void Giraffen(Dieren& d,Wezen& w,Troep& t);
    void Leeuwen(Dieren& d,Wezen& w,Troep& t,double dt);
    void Stokstaarten(Dieren& d,Wezen& w,Troep& t,double dt);
    void Konijnen(Dieren& d,Wezen& w,Troep& t);
    void Krokodillen(Game& g,Dieren& d,Wezen& w,Troep& t);
    void Apen(Game& g,Dieren& d,Wezen& w,Troep& t);
    void Olifanten(Dieren& d,Wezen& w,Troep& t,double dt);
    void Eenden(Game& g,Dieren& d,Wezen& w,Troep& t);
    void Bruinen(Dieren& d,Wezen& w,Troep& t);
    void Flamingos(Game& g,Dieren& d,Wezen& w,Troep& t);
    void Zeehonden(Game& g,Dieren& d,Wezen& w,Troep& t);
    void Balspel(Game& g,Dieren& d,double dt);
    void Gooit(Game& g,Dieren& d,int naar);
    bool Rent(Dieren& d,Wezen& w,Troep& t);                                // they gallop along beside whoever is fast
    void Graast(Wezen& w,double dh,const Zicht& h);
    bool Tik(Wezen& w,Troep& t,int from,double pace);                      // tag, among the little ones from `from` on
    void Wiekt(Game& g,Wezen& w,Troep& t,double dt);                       // on its wings to the other shallow
    void Lift(Game& g,Dieren& d,Wezen& w,double dt);                       // on the roof of his car
    void Zoek(Game& g,Troep& t,double from,double to,double least,double most);      // water close to their home, between so deep and so deep
    void Ga(Game& g,Wezen& w,double dt);
    void Vliegen(Game& g,Dieren& d,double dt);                             // all the birds
    void Uilen(Game& g,Dieren& d,Vogel& u,double dt);
    void Ooievaars(Game& g,Dieren& d,Vogel& o,int nth,double dt);
    // The whales off the coast (IslandDierenSchool.cpp).
    void School(Game& g,Dieren& d,double dt);
    void Toekans(Game& g,Dieren& d,Vogel& o,int nth,double dt);           // IslandDierenToekan.cpp
    bool Zweeft(Game& g,Vogel& u,double pace,double dt);                   // on its wings to where it wants to be: true when it is there
    double streek=0.; int uilrust=0;
    void Roep(Dieren& d,Wezen& w);                                         // it lets itself be heard
    void Naar(Wezen& w,double x,double y,double pace,double near=.4) const { w.gx=x; w.gy=y; w.pace=pace; w.near=near; w.gaat=true; }
};
}
