#include "IslandRacebaan.h"

// The tracks that lie ready. All of them are made of the same pieces that he has himself: he may take them apart. See IslandRacebaan.h.
namespace island::racebaan
{
namespace
{
constexpr double Graad=3.14159265358979323846/180.;
struct Legger
{
    Racebaan& b; Eind e; int kleur=0;
    // The next piece, as it comes out of the box; or to a place, as bent as it has to be. N -90, E 0, S 90, W 180.
    Stuk& Zet(Soort s,int maat=0,bool links=false) { Stuk q=Racebaan::Maak({s,maat,links,kleur},e); e=q.naar; return b.Bij(q); }
    void Naar(double x,double y,double z,double richting,Soort s=Soort::Buig) { Stuk q; q.soort=s; q.kleur=uint8_t(kleur); q.van=e; q.naar={{x,y,z},richting*Graad}; e=q.naar; b.Bij(q); }
    void Tot(Soort s,double ver,double hoog=0.) { Stuk q=Racebaan::Maak({s,0,false,kleur},e); q.naar.at=e.at+Heen(e.yaw)*ver+V3{0.,0.,hoog}; e=q.naar; b.Bij(q); }
};

// The small round, beside where he stands: a launcher, a loop, a bend, up over a little hill, a push, a jump, and round again. About four metres by two and a half.
void Kleintje(Racebaan& b,const Eind& w)
{
    Legger l{b,w}; const V3 f=Heen(w.yaw),r=Rechts(w.yaw); const auto plek=[&](double x,double y,double z,double hoek) { l.Naar(w.at.x+f.x*x+r.x*y,w.at.y+f.y*x+r.y*y,w.at.z+z,w.yaw/Graad+hoek); };
    l.kleur=0; l.Zet(Soort::Lanceer); l.kleur=1; l.Zet(Soort::Lus,1); l.kleur=2; plek(3.75,1.55,0.,90.); plek(2.7,2.6,0.,180.);
    l.kleur=3; l.Zet(Soort::Duwer); l.kleur=1; l.Tot(Soort::Sprong,2.6); l.kleur=2; plek(-1.45,1.3,0.,270.); plek(-.4,0.,0.,360.); plek(0.,0.,0.,360.);
}

// The great one: from the attic down two flights of stairs, over the bath, through the hall, up again and off the balcony, over the worktop of the kitchen, out into the garden and up along the house. In metres of his house.
void Groot(Racebaan& b)
{
    Legger l{b,{{2.95,5.2,9.86},-90.*Graad}};
    // the attic: launcher, round, and down
    l.Zet(Soort::Lanceer); l.kleur=1; l.Naar(2.95,.6,9.86,-90.); l.Naar(2.95,-1.6,9.86,-90.); l.Naar(3.7,-2.4,9.86,0.); l.Naar(4.45,-1.6,9.86,90.); l.kleur=2; l.Naar(4.35,5.4,6.6,96.); l.Naar(4.1,6.2,6.42,116.);
    // his own room, and over the bath
    l.kleur=3; l.Naar(3.4,7.9,6.15,90.); l.Naar(3.4,8.95,5.8,90.); l.Naar(2.2,10.2,5.55,180.); l.Zet(Soort::Duwer); l.Naar(-.15,10.2,5.75,180.); l.kleur=0; l.Tot(Soort::Sprong,4.2,.42);
    l.kleur=3; l.Naar(-5.28,11.5,6.04,90.); l.Naar(-4.2,12.6,6.04,0.); l.Naar(-1.5,12.35,5.75,0.); l.Naar(.35,10.6,5.26,-90.); l.Naar(.35,7.4,5.2,-90.); l.Naar(-.8,6.1,5.45,180.); l.Naar(-2.1,6.1,5.45,180.);
    // the great stairs, and the hall
    l.kleur=2; l.Naar(-10.75,6.1,.55,180.); l.kleur=1; l.Naar(-11.75,5.1,.5,-90.); l.Naar(-11.75,.75,.45,-90.); l.Naar(-10.65,-.35,.45,0.); l.Zet(Soort::Duwer); l.Naar(-8.45,-.35,.45,0.);
    l.kleur=0; l.Zet(Soort::Lus,2); l.kleur=1; l.Naar(l.e.at.x+.5,l.e.at.y,.45,0.); l.kleur=0; l.Zet(Soort::Lus,1); l.kleur=1; l.Naar(-3.95,l.e.at.y,.45,0.);
    // up, over the railing, past the armchairs to the balcony, and off it
    l.kleur=3; l.Tot(Soort::Lift,.95,5.8); l.kleur=2; l.Naar(-1.2,.95,6.1,0.); l.Naar(1.2,.95,5.4,0.); l.Naar(4.45,.95,5.35,0.); l.Naar(5.7,-.3,5.35,-90.); l.Naar(5.7,-4.25,5.35,-90.); l.Naar(6.95,-5.5,5.35,0.); l.Naar(10.6,-5.5,6.3,0.); l.kleur=3; l.Zet(Soort::Duwer); l.kleur=0; l.Tot(Soort::Sprong,4.9,-.8);
    l.kleur=2; l.Naar(17.5,-7.,4.7,-90.); l.Naar(17.5,-11.6,1.2,-90.); l.Naar(16.,-13.1,.4,180.); l.Naar(12.1,-13.1,.4,180.);
    // the kitchen: over the worktop, and round beside the cooking island
    l.kleur=1; l.Naar(10.6,-14.6,.5,-90.); l.Naar(10.6,-18.3,1.25,-90.); l.Naar(9.1,-19.8,1.25,180.); l.Naar(1.2,-19.8,1.25,180.); l.Naar(-.1,-18.5,1.1,90.); l.Naar(-.1,-16.4,.35,90.); l.kleur=0; l.Zet(Soort::Lus,1,true); l.kleur=1; l.Naar(l.e.at.x,-13.6,.35,90.);
    l.Naar(3.2,-8.6,.6,90.); l.Naar(3.2,-5.9,.5,90.); l.Naar(4.45,-4.65,.45,0.); l.kleur=3; l.Zet(Soort::Duwer);
    // the living room, and out to the terrace
    l.kleur=0; l.Tot(Soort::Kurk,3.); l.kleur=2; l.Naar(8.75,-3.6,.5,90.); l.Naar(8.85,-1.3,.7,90.); l.Naar(10.2,.1,.5,0.); l.Naar(14.3,.1,.12,0.); l.kleur=3; l.Zet(Soort::Duwer); l.kleur=0; l.Zet(Soort::Lus,2); l.kleur=1; l.Naar(18.1,1.9,.12,90.); l.Naar(18.1,4.5,.12,90.);
    // up along the house, over the roof and home
    l.kleur=3; l.Tot(Soort::Lift,.95,11.05); l.kleur=2; l.Naar(18.1,7.05,11.17,90.); l.Naar(16.85,8.3,11.17,180.); l.Naar(9.,8.3,10.5,180.); l.Naar(3.,8.3,10.05,180.); l.Naar(1.7,7.05,10.,-90.); l.Naar(2.95,5.2,9.86,-90.);
}
}

void Klaar(Racebaan& b,int welke,const Eind& waar)
{
    b.Leeg(); switch(welke) { case 0: Kleintje(b,waar); break; case 1: Groot(b); break; default: b.Bij(Racebaan::Maak({Soort::Lanceer,0,false,0},waar)); break; }
    b.Reken();
}
}
