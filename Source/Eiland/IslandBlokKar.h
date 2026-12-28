#pragma once
// The mine cart on the island of blocks. It runs over every row of rails: those in the mine, and those that he lays himself, with bends, hills and loops round. It stands at the gate of the
// mine; stands he somewhere else beside rails, then it comes there. Forward goes faster, back brakes and goes back; at the end of the rails it stops softly and rolls back by itself. No
// engine: Tests/BlokKar.cpp.
#include "IslandBlokIn.h"

namespace island::blok
{
struct Wereld;
struct Baan1                                                   // one row of rails as a smooth line
{
    struct P { double x,y,z; }; std::vector<P> p; std::vector<double> s; bool rond=false; int stukken=0;      // s: metres since the beginning
    double Lang() const { return s.empty()?0.:s.back(); }
    P At(double m) const; void Richting(double m,double& yaw,double& helt) const; double Dichtst(double x,double y,double z,double* ver=nullptr) const;
};
bool Volg(const Grond& g,const Cel& van,Baan1& uit);           // the whole row that this rail belongs to; false: fewer than five

struct Kar
{
    static constexpr double Zit=.34;                           // so high above the rails he sits
    bool is=false,zit=false,bij=false; double x=0.,y=0.,z=0.,yaw=0.,helt=0.,v=0.;      // there; he sits in it; he can step in. Metres from the corner, z above the sea
    double maat=0.,tijd=0.,rolt=0.,schok=0.; int gereden=0;    // for the drawing: it comes with a plop, its clock, metres that its wheels turned, a bump at the end of the rails
    void Stap(Wereld& w,double gas,double px,double py,double pz,double pyaw,bool hij,double dt);
    void In(Wereld& w); void Uit(Wereld& w,double& ux,double& uy,double& uz);
    const Baan1& Baan() const { return baan; } double Waar() const { return m; }
private:
    Baan1 baan; double m=0.,zoek=0.,om=0.,keer=0.,wacht=0.; unsigned heel=0; size_t gezien=0; double thuis=0.,nog[3]{};
    bool Haal(const Wereld& w,double px,double py,double pz,double ver);
    void Zet();
};
}
