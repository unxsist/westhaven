// See IslandBruggen.h. The measures of the parts are those of Tools/bruggen/*.py.
#include "IslandBruggen.h"
#include "IslandSolid.h"
#include "IslandRail.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace island::brug
{
namespace
{
constexpr double Graad=180./3.14159265358979323846;
double Meng(double a,double b,double t) { return a+(b-a)*t; }

// Building with the line of one crossing in the hand.
struct Bouw {
    Plan& p; const Lijn& l; bool tunnel=false;      // tunnel: what hangs inside burns by day too
    Stuk& Zet(const char* mesh,double s,double zij,double op,double draai=0.,double ver=0.) {
        const Waypoint w=l.Op(s,zij,op); p.stuk.push_back({mesh,w.x,w.y,w.z,l.Koers(s)+draai}); p.stuk.back().ver=float(ver); return p.stuk.back(); }
    // From one place to another: a part that is one metre long along x, made to fit.
    Stuk& Span(const char* mesh,const Waypoint& a,const Waypoint& b,double ver=0.,double maat=1.) {
        const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,vlak=std::hypot(dx,dy),lang=std::sqrt(vlak*vlak+dz*dz);
        p.stuk.push_back({mesh,(a.x+b.x)*.5,(a.y+b.y)*.5,(a.z+b.z)*.5,std::atan2(dy,dx)*Graad,std::atan2(dz,vlak)*Graad,0.,lang,maat,maat}); p.stuk.back().ver=float(ver); return p.stuk.back(); }
    // A row of parts of `stap` metres along the road, each on its own slope, from van to tot.
    void Rij(const char* mesh,double van,double tot,double stap,double zij=0.,double op=0.,double ver=0.,double draai=0.) {
        const int n=std::max(1,int(std::lround((tot-van)/stap)));
        for(int i=0;i<n;i++) {
            const double a=Meng(van,tot,double(i)/n),b=Meng(van,tot,double(i+1)/n); const Waypoint A=l.Op(a,zij,op),B=l.Op(b,zij,op);
            const double dx=B.x-A.x,dy=B.y-A.y,dz=B.z-A.z,vlak=std::hypot(dx,dy);
            Stuk q{mesh,(A.x+B.x)*.5,(A.y+B.y)*.5,(A.z+B.z)*.5,std::atan2(dy,dx)*Graad+draai,(draai>90.?-1.:1.)*std::atan2(dz,vlak)*Graad}; q.sx=std::sqrt(vlak*vlak+dz*dz)/stap*1.002; q.ver=float(ver); p.stuk.push_back(q);
        }
    }
    // The lining of a tunnel, wall H metres from the middle: in a bend or a dip two pieces open on the outside, so each reaches as far over its neighbours as that takes. All the same way round: the relief of both ends only fits on itself.
    void Ringen(const char* mesh,double van,double tot,double stap,double H) {
        const size_t eerst=p.stuk.size(); Rij(mesh,van,tot,stap); const size_t n=p.stuk.size();
        std::vector<double> over(n-eerst,0.); for(size_t i=eerst;i+1<n;i++) { const Stuk &a=p.stuk[i],&c=p.stuk[i+1]; const double open=(std::abs(std::remainder(c.yaw-a.yaw,360.))*(H+1.)+std::abs(c.pitch-a.pitch)*7.6)/Graad*.5; for(size_t k:{i,i+1}) over[k-eerst]=std::max(over[k-eerst],open); }
        for(size_t i=eerst;i<n;i++) { p.stuk[i].sx+=over[i-eerst]*2./stap; p.stuk[i].z+=(i-eerst)%2?.004:0.; }      // (a hair higher: where two lie over each other their paint does not flicker)
    }
    int Los_(const char* mesh,double s,double zij,double op,double draai=0.,double ver=0.) {
        const Waypoint w=l.Op(s,zij,op); Los q; q.mesh=mesh; q.x=w.x; q.y=w.y; q.z=w.z; q.yaw=l.Koers(s)+draai; q.ver=float(ver); q.Rust(); p.los.push_back(q); return int(p.los.size())-1; }
    // Something solid: its middle, half its length along the road and half its width across, from `laag` to `hoog` above the deck there.
    Block& Muur(double s,double zij,double halfS,double halfZ,double laag,double hoog,double draai=0.,bool vloer=false) {
        const Waypoint w=l.Op(s,zij); Block b{w.x,w.y,halfS,halfZ,w.z+hoog,w.z+laag,vloer}; b.turn=(l.Koers(s)+draai)/Graad; p.muur.push_back(b); return p.muur.back(); }
    // The body of a deck, for who comes from below: flat, so its top is that of the lowest place of the deck above it. Otherwise it sticks through a sloping road.
    void Plaat(double van,double tot,double halfZ,double laag,double hoog) {
        const double m=(van+tot)*.5,z=l.Op(m).z; double diep=z; for(int i=0;i<=8;i++) diep=std::min(diep,l.Op(Meng(van,tot,i/8.)).z); Muur(m,0.,(tot-van)*.5,halfZ,laag+diep-z,hoog+diep-z); }
    // Whoever drives or walks stays on the deck: a wall along the edge, in pieces that follow the slope.
    void Leuning(double van,double tot,double zij,double hoog=1.15,double dik=.12,double laag=-.6) {
        const int n=std::max(1,int(std::ceil((tot-van)/3.)));
        for(int i=0;i<n;i++) { const double a=Meng(van,tot,double(i)/n),b=Meng(van,tot,double(i+1)/n); const Waypoint A=l.Op(a,zij),B=l.Op(b,zij);
            Block q{(A.x+B.x)*.5,(A.y+B.y)*.5,std::hypot(B.x-A.x,B.y-A.y)*.5+.03,dik,(A.z+B.z)*.5+hoog,(A.z+B.z)*.5+laag}; q.turn=std::atan2(B.y-A.y,B.x-A.x); p.muur.push_back(q); }
    }
    void Lamp(double s,double zij,double op,float sterk,float straal,float r=1.f,float g=.74f,float b=.42f) { const Waypoint w=l.Op(s,zij,op); p.licht.push_back({w.x,w.y,w.z,r,g,b,sterk,straal,tunnel && s>4. && s<l.L-4.}); }
    void Schijn(double s,double zij,double op,float sterk,float straal,float r,float g,float b) { Lamp(s,zij,op,sterk,straal,r,g,b); p.licht.back().kaal=true; }      // only its light, no ball to be seen
    void Richt(const Waypoint& w) { Licht& q=p.licht.back(); q.dx=w.x-q.x; q.dy=w.y-q.y; q.dz=w.z-q.z; }      // the last lamp shines that way; else straight down
    void Richt(double s,double zij,double op) { Richt(l.Op(s,zij,op)); }
    // A wall lit from the other side of the road, one side after the other, every `stap` metres: from (zij, op) to the opposite wall, `naar` from the middle and `hoog` above the road.
    void Licht_(double van,double tot,double stap,double zij,double op,float sterk,float r,float g,float b,double naar,double hoog) {
        const int n=std::max(1,int(std::lround((tot-van)/stap))); for(int i=0;i<n;i++) { const double s=van+(tot-van)*(i+.5)/n,k=i%2?1.:-1.; Schijn(s,k*zij,op,sterk,26.f,r,g,b); Richt(s,-k*naar,hoog); } }
    void Doe(const char* id,double s,double zij,double op,double draai,double bereik) { const Waypoint w=l.Op(s,zij,op); p.doe.push_back({id,w.x,w.y,w.z,(l.Koers(s)+draai)/Graad,bereik}); }
    // Nothing of the railway within r metres, and no asphalt of another road under it as far as r-2 to both sides: trains and cars go under some of the bridges.
    bool Spoorvrij(double s,double zij,double r) const {
        const Waypoint m=l.Op(s,zij); double langs=0.,opzij=0.,hoog=0.; if(RailNear(m.x,m.y,r,langs,opzij,hoog)) return false;
        for(const CountryRoad& w:CountryRoads()) if(&w!=l.weg) for(size_t i=0;i+1<w.line.size();i++) { const Waypoint &a=w.line[i],&b=w.line[i+1]; if(std::abs(a.x-m.x)>40. || std::abs(a.y-m.y)>40. || a.z>m.z-1.2) continue;
            for(double u=-1.;u<=1.;u+=.25) { const Waypoint q=l.Op(s,zij+u*std::max(0.,r-2.)); const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((q.x-a.x)*dx+(q.y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.); if(std::hypot(q.x-a.x-dx*t,q.y-a.y-dy*t)<w.half+1.2) return false; } }
        return true; }
    void Vrij(double s,double zij,double halfS,double halfZ,double draai=0.) { const Waypoint w=l.Op(s,zij); p.vlak.push_back({w.x,w.y,halfS,halfZ,l.Koers(s)+draai}); }
};

#include "IslandBruggenPlan.inl"

// At a coast or on a slope the bank may run aslant under the road, or lie lower than it: there the land does not carry the road yet. How many
// metres past this end that goes on. It ends where the land is up on both sides, where another road joins, and it is 0 when the land is good.
double Kort(const Lijn& l,bool eind)
{
    if(l.span->look==2 || l.weg->rank==3) return 0.;
    const double half=l.weg->half,s0=eind?l.L:0.,uit=eind?1.:-1.; double nodig=0.;
    for(double d=.25;d<=34.;d+=.5) {
        const double s=s0+uit*d,langs=l.span->from+s; if(langs<0. || langs>l.weg->run.back()) break;
        bool ander=false; const Waypoint m=l.Op(s);
        for(const CountryRoad& w:CountryRoads()) if(&w!=l.weg) for(const Waypoint& q:w.line) ander|=std::abs(q.x-m.x)<half+w.half+1. && std::abs(q.y-m.y)<half+w.half+1.;
        for(const RoadSpan& n:RoadSpans()) ander|=&n!=l.span && n.way==l.span->way && langs>=n.from && langs<=n.to;
        double rs=0.,rz=0.,rh=0.; if(ander || (RailNear(m.x,m.y,9.5,rs,rz,rh) && std::abs(rh-m.z)<4.)) break;      // no railings across a level crossing
        bool laag=false; double min=9.,max=-9.; for(double z:{-half-.3,-half+.3,-half*.5,0.,half*.5,half-.3,half+.3}) { const Waypoint q=l.Op(s,z); const double h=Surface(q.x,q.y)-q.z; laag|=h<(std::abs(z)>half?-.45:-.14); if(std::abs(z)<half) { min=std::min(min,h); max=std::max(max,h); } }
        if(laag || max-min>.18 || max>.12+.05*d) nodig=d+.5; else if(d>nodig+3.) break;
    }
    return nodig;
}
// Where the land there lies higher than the line of the road, the deck rises over it: never steeper than one in twenty, and level with the bridge at its head.
void Bulten(Lijn& l)
{
    if(l.span->look==2) return;
    // A footbridge simply comes up to its bank with its last metres: whoever walks there feels no step.
    if(l.weg->rank==3) { for(int e=0;e<2;e++) { double op=0.; for(double d:{.3,.8,1.4}) for(double z:{-.6,0.,.6}) { const Waypoint q=l.Op(e?l.L+d:-d,z); op=std::max(op,Surface(q.x,q.y)-q.z); } if(op>.06) l.kop[e]=std::min(op,.7); } return; }
    for(int e=0;e<2;e++) { const double lang=e?l.na:l.voor,half=l.weg->half; double top=-9.,dal=9.; std::vector<double> dwars; for(int i=0;i<=16;i++) dwars.push_back((half-.3)*(i/8.-1.));      // close beside each other: a ridge under one wheel counts
       
        for(double d:{.05,.5,1.,1.5}) for(double z:dwars) { const Waypoint q=l.Op(e?l.L+d:-d,z); const double h=Surface(q.x,q.y)-q.z; top=std::max(top,h); dal=std::min(dal,h); }
        const double kop=std::clamp(lang>3.?top+.01:(top+dal)*.5,0.,.35); if(lang<=0.) { if(kop>.04) l.kop[e]=kop; continue; }
        const int n=int(std::ceil(lang))+1; std::vector<double> hoog(size_t(n),0.),uit=hoog;
        for(int i=1;i<n;i++) for(double u:{-.5,0.,.5}) { const double d=std::min(lang,i+u); for(double z:dwars) { const Waypoint q=l.Op(e?l.L+d:-d,z); hoog[size_t(i)]=std::max(hoog[size_t(i)],Surface(q.x,q.y)-q.z+.01); } }
        for(int i=0;i<n;i++) { for(int j=0;j<n;j++) uit[size_t(i)]=std::max(uit[size_t(i)],hoog[size_t(j)]-.05*std::abs(i-j)); uit[size_t(i)]=std::min(uit[size_t(i)],kop+.09*i); }
        for(int i=1;i+1<n;i++) hoog[size_t(i)]=std::max(hoog[size_t(i)]<uit[size_t(i)]-.001?0.:uit[size_t(i)],(uit[size_t(i-1)]+2.*uit[size_t(i)]+uit[size_t(i+1)])*.25);
        hoog[0]=uit[0]=std::max(0.,std::min(kop,uit[0])); const double hier=hoog[0];
        // Where it ends the land may slant a little under it: there the deck comes in half-way, so that neither side has a step worth feeling.
        double min=9.,max=-9.; for(double z:dwars) { const Waypoint q=l.Op(e?l.L+lang:-lang,z); const double h=Surface(q.x,q.y)-q.z; min=std::min(min,h); max=std::max(max,h); }
        const double eind=std::clamp((min+max)*.5,-.12,uit[size_t(n-1)]); for(int k=0;k<4 && n-1-k>0;k++) hoog[size_t(n-1-k)]+=(eind-uit[size_t(n-1)])*(1.-k*.25);
        if(*std::max_element(hoog.begin(),hoog.end())>.02 || eind<-.02) { l.bult[e]=hoog; l.kop[e]=hier; }
    }
}
// Where the brake van would touch even a thin deck, the deck rises over the rails. With a deck that lies high enough this does nothing.
void Ruggen(Lijn& l)
{
    if(l.span->look==2 || l.weg->rank==3) return;
    double van=1.e9,tot=-1.e9,op=0.; for(double r=0.;r<RailLength();r+=1.) { const RailPoint q=RailAt(r); double s=0.,zij=0.; if(!l.Waar(q.x,q.y,s,zij) || std::abs(zij)>l.rand+2. || s<Lijn::Glooi || s>l.L-Lijn::Glooi) continue; const double onder=l.Op(s).z-q.z; if(onder<4. || onder>5.6) continue; van=std::min(van,s); tot=std::max(tot,s); op=std::max(op,5.6-onder); }
    if(op>0. && tot-van<60.) { l.rug=(van+tot)*.5; l.rugHalf=(tot-van)*.5+2.; l.rugOp=op; }
}
// The deck of the crossing itself goes on there, with its railings, and wheels stand on it.
void Verder(Bouw& b,size_t eerste)
{
    const Lijn& l=b.l; const char* dek=nullptr; for(size_t i=eerste;i<b.p.stuk.size() && !dek;i++) if(std::strstr(b.p.stuk[i].mesh,"Dek") && !std::strstr(b.p.stuk[i].mesh,"DekStaal") && !std::strstr(b.p.stuk[i].mesh,"Dun")) dek=b.p.stuk[i].mesh;
    // The head that comes up a little to its bank: wheels follow it.
    for(int e=0;e<2;e++) if(l.kop[e]>0.) { const double lang=std::min(Lijn::Aan,l.L*.4); for(int i=0;i<4;i++) { const double u=lang*i/4,v=lang*(i+1)/4; const Waypoint A=l.Op(e?l.L-v:u),B=l.Op(e?l.L-u:v); b.p.trap.push_back({A.x,A.y,A.z,B.x,B.y,B.z,l.rand,.3}); } }
    if(l.rugOp>0.) { const double van=l.rug-l.RugVer(),lang=2.*l.RugVer(); const int n=int(std::ceil(lang/(l.bol?2.:4.))); for(int i=0;i<n;i++) { const Waypoint A=l.Op(van+lang*i/n),B=l.Op(van+lang*(i+1)/n); b.p.trap.push_back({A.x,A.y,A.z,B.x,B.y,B.z,l.rand,.3}); } }
    for(int e=0;e<2;e++) { const double lang=e?l.na:l.voor; if(lang<=0. || !dek) continue;
        const double van=e?l.L:-lang,tot=e?l.L+lang:0.; const int n=std::max(1,int(std::ceil(lang/4.)));
        b.Rij(dek,van,tot,l.span->look==1 || !std::strcmp(dek,"DekRace")?3.:6.);
        for(int i=0;i<n;i++) { const Waypoint A=l.Op(Meng(van,tot,double(i)/n)),B=l.Op(Meng(van,tot,double(i+1)/n)); b.p.trap.push_back({A.x,A.y,A.z,B.x,B.y,B.z,l.rand,.3}); }
        for(double z:{-1.,1.}) b.Leuning(van,tot,z*(l.rand-.2),1.2,.14);
        b.Vrij((van+tot)*.5,0.,lang*.5+3.,l.rand+2.); }
}

Plan Maak()
{
    Plan p; const auto& all=RoadSpans();
    for(const RoadSpan& n:all) { Lijn l; l.span=&n; l.weg=&CountryRoads()[size_t(n.way)]; l.L=n.to-n.from; l.rand=l.weg->half+(l.weg->rank==3?.1:.9); l.voor=Kort(l,false); l.na=Kort(l,true); Bulten(l); Ruggen(l); Welven(l); p.lijn.push_back(l); }
    p.klaar.assign(all.size(),false);
    for(size_t i=0;i<all.size();i++) for(const Soort& s:Soorten) if(!std::strcmp(s.naam,all[i].name)) { Bouw b{p,p.lijn[i]}; const size_t eerste=p.stuk.size(); s.maak(b); Verder(b,eerste); p.klaar[i]=true; }
    return p;
}
}

// Where its road ends the line goes straight on, in the direction the road had there.
static Waypoint Langs(const CountryRoad& weg,double s)
{
    const double L=weg.run.back(); if(weg.loop || (s>=0. && s<=L)) return RoadAt(weg,s);
    const double e=s<0.?0.:L,in=s<0.?1.:-1.; const Waypoint a=RoadAt(weg,e),b=RoadAt(weg,e+in*3.); const double n=std::max(.01,std::hypot(a.x-b.x,a.y-b.y)),d=std::abs(s-e)/n; return {a.x+(a.x-b.x)*d,a.y+(a.y-b.y)*d,a.z};
}
double Lijn::Rug(double s) const { if(bol) { const double u=std::abs(s-rug)/rugHalf; return u<1.?rugOp*.5*(1.+std::cos(u*3.14159265358979)):0.; } const double t=std::max(0.,std::abs(s-rug)-rugHalf)/Glooi; return rugOp>0. && t<1.?rugOp*(1.-t*t*(3.-2.*t)):0.; }
double Lijn::Bult(double s) const
{
    const int e=s>L; const auto& b=bult[e]; const double d=e?s-L:-s;
    if(d<=0.) { double uit=0.; for(int k=0;k<2;k++) if(kop[k]>0.) { const double t=(k?L-s:s)/std::min(Aan,L*.4); if(t<1.) uit=std::max(uit,kop[k]*(1.-t*t*(3.-2.*t))); } return uit+Rug(s); }
    if(b.empty()) return kop[e];
    const double f=std::min(d,double(b.size())-1.); const size_t i=std::min(b.size()-2,size_t(f)); return b[i]+(b[i+1]-b[i])*(f-double(i));
}
Waypoint Lijn::Op(double s,double zij,double op) const
{
    Waypoint w=Langs(*weg,span->from+s); w.z+=Bult(s);
    if(zij==0.) return {w.x,w.y,w.z+op};
    // The direction turns smoothly from one piece of the road to the next: parts beside the middle do not jump at a joint.
    const double k=Koers(s)/Graad; return {w.x-std::sin(k)*zij,w.y+std::cos(k)*zij,w.z+op};
}
double Lijn::Koers(double s) const
{
    const Waypoint a=Langs(*weg,span->from+s-3.),b=Langs(*weg,span->from+s+3.); return std::atan2(b.y-a.y,b.x-a.x)*Graad;
}
double Lijn::Helling(double s) const
{
    const Waypoint a=Langs(*weg,span->from+s-3.),b=Langs(*weg,span->from+s+3.); return std::atan2(b.z+Bult(s+3.)-a.z-Bult(s-3.),std::hypot(b.x-a.x,b.y-a.y))*Graad;
}
bool Lijn::Waar(double x,double y,double& s,double& zij) const
{
    double best=1.e18; const auto& w=weg->line; const int van=std::max(0,int(span->from/weg->run[1])-4),tot=std::min(int(w.size())-2,int(span->to/weg->run[1])+4);
    for(int k=van;k<=tot;k++) {
        const Waypoint &a=w[size_t(k)],&b=w[size_t(k+1)]; const double dx=b.x-a.x,dy=b.y-a.y,q=dx*dx+dy*dy,t=q>0.?std::clamp(((x-a.x)*dx+(y-a.y)*dy)/q,0.,1.):0.,ex=x-a.x-dx*t,ey=y-a.y-dy*t,d=ex*ex+ey*ey;
        if(d<best) { best=d; s=weg->run[size_t(k)]+(weg->run[size_t(k+1)]-weg->run[size_t(k)])*t-span->from; zij=(dx*ey-dy*ex>0.?1.:-1.)*std::sqrt(d); }
    }
    return best<1.e17;
}
const Lijn* Plan::Van(const char* naam) const { for(const Lijn& l:lijn) if(!std::strcmp(l.span->name,naam)) return &l; return nullptr; }

const Plan& Overgangen() { static const Plan plan=Maak(); return plan; }
bool Eigen(const char* naam) { const Plan& p=Overgangen(); for(size_t i=0;i<p.lijn.size();i++) if(!std::strcmp(p.lijn[i].span->name,naam)) return p.klaar[i]; return false; }
bool Aanloop(int weg,double langs) { for(const Lijn& l:Overgangen().lijn) if(l.span->way==weg && ((langs<l.span->from && langs>l.span->from-l.voor) || (langs>l.span->to && langs<l.span->to+l.na))) return true; return false; }
double Hoger(double x,double y)
{
    struct Kop { double x,y,r,van,tot; const Lijn* l; };
    static const std::vector<Kop> kop=[] { std::vector<Kop> uit; for(const Lijn& l:Overgangen().lijn) for(int e=0;e<2;e++) if(!l.bult[e].empty() || l.kop[e]>0.) { const double erin=std::min(Lijn::Aan,l.L*.4),van=e?l.L-erin:-l.voor,tot=e?l.L+l.na:erin; const Waypoint m=l.Op((van+tot)*.5); uit.push_back({m.x,m.y,(tot-van)*.5+l.rand+3.,van,tot,&l}); }
        for(const Lijn& l:Overgangen().lijn) if(l.rugOp>0.) { const double half=l.RugVer(); const Waypoint m=l.Op(l.rug); uit.push_back({m.x,m.y,half+l.rand+3.,l.rug-half,l.rug+half,&l}); }
        return uit; }();
    for(const Kop& k:kop) if(std::abs(x-k.x)<k.r && std::abs(y-k.y)<k.r) { double s=0.,zij=0.; if(k.l->Waar(x,y,s,zij) && std::abs(zij)<k.l->rand && s>=k.van && s<=k.tot) return k.l->Bult(s); }
    return 0.;
}
bool Steekt(const Waypoint& m,const Waypoint& a,const Waypoint& b,const Waypoint& c)
{
    // The free room of every road and of the rails, a slice every two metres, in squares of 64 m.
    struct Plak { float x,y,z,dx,dy,half,hoog; }; constexpr double Vak=64.; constexpr int N=256;
    static const std::vector<std::vector<Plak>> vak=[] { std::vector<std::vector<Plak>> uit(size_t(N*N)); const auto Leg=[&](const Waypoint& p,double k,double half,double hoog) { const int i=std::clamp(int(p.x/Vak)+N/2,0,N-1),j=std::clamp(int(p.y/Vak)+N/2,0,N-1); uit[size_t(j*N+i)].push_back({float(p.x),float(p.y),float(p.z),float(-std::sin(k)),float(std::cos(k)),float(half),float(hoog)}); };
        for(const CountryRoad& w:CountryRoads()) for(size_t i=0;i+1<w.line.size();i++) { const Waypoint &p=w.line[i],&q=w.line[i+1]; const double lang=std::hypot(q.x-p.x,q.y-p.y),k=std::atan2(q.y-p.y,q.x-p.x); const int n=std::max(1,int(std::ceil(lang/2.))); for(int e=0;e<n;e++) { const double t=double(e)/n; Leg({p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,p.z+(q.z-p.z)*t},k,w.half+(w.rank==3?.2:.8),w.rank==3?2.4:6.2); } }
        for(double r=0.;r<RailLength();r+=2.) { const RailPoint q=RailAt(r); const RailSpan* t=RailSpanAt(r); const bool buis=t && t->on==Footing::Tunnel; Leg({q.x,q.y,q.z},q.yaw,buis?4.8:2.3,buis?6.9:5.4); } /* in a tunnel: up to its walls */ return uit; }();
    const double la=std::max(1.e-6,std::hypot(a.x,a.y,a.z)),lb=std::max(1.e-6,std::hypot(b.x,b.y,b.z)),lc=std::max(1.e-6,std::hypot(c.x,c.y,c.z)),R=std::hypot(la,lb,lc)+10.;
    const auto In=[&](double v) { return std::clamp(int(std::floor(v/Vak))+N/2,0,N-1); };
    for(int j=In(m.y-R)-1;j<=In(m.y+R)+1;j++) for(int i=In(m.x-R)-1;i<=In(m.x+R)+1;i++) if(i>=0 && j>=0 && i<N && j<N) for(const Plak& p:vak[size_t(j*N+i)]) {
        if(std::abs(p.x-m.x)>R || std::abs(p.y-m.y)>R || std::abs(p.z-m.z)>R) continue;
        const int n=std::max(1,int(std::ceil(p.half/.8))); for(int e=-n;e<=n;e++) for(double h=.25;h<=p.hoog;h+=.85) { const double x=p.x+p.dx*p.half*e/n-m.x,y=p.y+p.dy*p.half*e/n-m.y,z=p.z+h-m.z; if(std::abs(x*a.x+y*a.y+z*a.z)<la*la && std::abs(x*b.x+y*b.y+z*b.z)<lb*lb && std::abs(x*c.x+y*c.y+z*c.z)<lc*lc) return true; }
    }
    return false;
}
bool Eigen(const RoadSpan& span) { const Plan& p=Overgangen(); for(size_t i=0;i<p.lijn.size();i++) if(p.lijn[i].span==&span) return p.klaar[i]; return false; }
void Zet(Game& game)
{
    const Plan& p=Overgangen();
    game.walls.insert(game.walls.end(),p.muur.begin(),p.muur.end()); game.stairs.insert(game.stairs.end(),p.trap.begin(),p.trap.end()); game.windings.insert(game.windings.end(),p.wentel.begin(),p.wentel.end());
    game.chutes.insert(game.chutes.end(),p.lift.begin(),p.lift.end()); game.spots.insert(game.spots.end(),p.doe.begin(),p.doe.end()); game.basins.insert(game.basins.end(),p.bekken.begin(),p.bekken.end());
}
}

// What he walks into, climbs or floats through has every wall and stair in the plan above, and Tests/Bruggen goes all of those ways. The measured walls (IslandCuts.inl) fill the opening
// in the railing and under the crane where he steps into the basket, the opening in the kerb and the stairs of the huts and of the great arch, the sand castle, and the river under the animals.
namespace island
{
void OwnBridge(const std::string& mesh,std::vector<Cut>& cuts)
{
    for(const char* own:{"SM_BruggenKraan","SM_BruggenSteiger","SM_BruggenVlot","SM_BruggenFjordDek","SM_BruggenWadDek","SM_BruggenWadHut","SM_BruggenBoogRib","SM_BruggenBoogTrap","SM_BruggenBoogBordes","SM_BruggenBoogKroon","SM_BruggenZandkasteel","SM_BruggenRiv"})
        if(mesh.rfind(own,0)==0) cuts.clear();
}
}
