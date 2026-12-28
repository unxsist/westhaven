#include "IslandRacebaan.h"
#include <algorithm>

// The cars on the track and the lens behind his. See IslandRacebaan.h.
namespace island::racebaan
{
namespace
{
constexpr double Pi=3.14159265358979323846,Graad=Pi/180.;
double Zacht(double u) { u=std::clamp(u,0.,1.); return u*u*(3.-2.*u); }
double Naar(double v,double doel,double stap) { return v<doel?std::min(doel,v+stap):std::max(doel,v-stap); }
double Rond1(double a) { a=std::fmod(a+Pi,2.*Pi); return (a<0.?a+2.*Pi:a)-Pi; }
V3 Draai(const V3& v,const V3& om,double a) { const double c=std::cos(a),s=std::sin(a); return v*c+Kruis(om,v)*s+om*(Dot(om,v)*(1.-c)); }
constexpr double Gewoon=2.65,Duwer=3.6,Buik=.045;          // his speed with gas and nothing else; with a push; how high the middle of a car is
double Kant(const Racebaan& b,const Baanvak& v) { return b.stukken[size_t(v.stuk)].links?-1.:1.; }
}

// As long as his hand, whatever it is: a bus is only a little longer than a small car, and an aeroplane is small enough for its wings to go through a loop.
Speelgoed Verklein(double lang,double breed,double as,double top)
{
    Speelgoed s; s.lang=std::clamp(.30*std::pow(std::max(.5,lang)/4.5,.22),.23,.38); double k=s.lang/std::max(.5,lang); if(breed*k>.34) { k=.34/breed; s.lang=std::max(.16,lang*k); }
    s.breed=std::clamp(breed*k,.07,.17); s.as=std::clamp(as*k,.5*s.lang,.66*s.lang); s.vlug=std::clamp(std::pow(std::max(5.,top)/50.,.10),.94,1.08); return s;
}

// ---- Along the road ------------------------------------------------------------------------------------------------------------------------
// Which of the roads after this one: where he steered; else the one that leads round, and of two of those one this time and the other the next.
static int Kies(const Racebaan& b,const Auto& a,int baan)
{
    const std::vector<int>& na=b.banen[size_t(baan)].na; if(na.empty()) return -1;
    if(na.size()==1) return na[0];
    int recht=na[0],zij=na[1]; if(b.banen[size_t(recht)].lijn) std::swap(recht,zij);
    if(a.kies) return a.kies==int(Kant(b,b.banen[size_t(zij)]))?zij:recht;
    const bool r=b.banen[size_t(recht)].rond,z=b.banen[size_t(zij)].rond; if(r!=z) return r?recht:zij;
    return (a.ronde+a.kleur)&1?zij:recht;
}
Plek Rit::Verder(const Racebaan& b,Plek p,double ds,const Auto& a)
{
    p.s+=ds; int terug=0;
    for(int keer=0;keer<40;keer++) {
        const Baanvak& v=b.banen[size_t(p.baan)];
        if(p.s>v.lang) { const int q=Kies(b,a,p.baan); if(q<0) return p; p.s-=v.lang; p.baan=q; }
        else if(p.s<0.) { const int q=terug<std::min(a.eerder,int(a.was.size()))?a.was[size_t(terug)]:v.voor.empty()?-1:v.voor.front(); ++terug; if(q<0) return p; p.baan=q; p.s+=b.banen[size_t(q)].lang; }
        else return p;
    }
    return p;
}
// Over the joint to the next piece. False: here the road ends.
bool Rit::Door(const Racebaan& b,Auto& a)
{
    for(int keer=0;keer<40;keer++) {
        const Baanvak& v=b.banen[size_t(a.plek.baan)];
        if(a.plek.s>v.lang) {
            const int q=Kies(b,a,a.plek.baan); if(q<0) return false;
            for(size_t i=a.was.size()-1;i>0;i--) a.was[i]=a.was[i-1];
            a.was[0]=a.plek.baan; a.eerder=std::min(a.eerder+1,int(a.was.size())); a.plek.s-=v.lang; if(v.na.size()>1) a.kies=0; a.plek.baan=q; if(q==b.start) ++a.ronde;
            const uint16_t w=b.banen[size_t(q)].p.front().soort; if(w&Rond) ++a.lus;
        } else if(a.plek.s<0.) {
            const int q=a.eerder?a.was[0]:v.voor.empty()?-1:v.voor.front(); if(q<0) { a.plek.s=0.; return true; }
            if(a.plek.baan==b.start) --a.ronde;
            if(a.eerder) { for(size_t i=1;i<a.was.size();i++) a.was[i-1]=a.was[i]; --a.eerder; }
            a.plek.baan=q; a.plek.s+=b.banen[size_t(q)].lang;
        } else return true;
    }
    return true;
}

void Rit::Pas(const Racebaan& b,Auto& a,double)
{
    const Punt p=b.Op(a.plek); const V3 r=Kruis(p.op,p.voor); const double ce=std::cos(a.e),se=std::sin(a.e),terug=a.stand==Auto::Spant?.20*Zacht(a.span):0.;
    a.at=p.at+r*a.w+p.op*a.hop-p.voor*terug; a.voor=Een(p.voor*ce+r*se); const double helt=std::clamp(a.stuur*.05*a.v+p.bocht*a.v*.03,-.14,.14); a.op=Een(p.op-r*helt); a.op=Een(a.op-a.voor*Dot(a.op,a.voor));
}

void Rit::Zet(const Racebaan& b,int hoeveel)
{
    aantal=std::clamp(hoeveel,1,4); klok=0.; gezien=b.versie;
    for(int i=0;i<4;i++) {
        Auto& a=autos[size_t(i)]; const Speelgoed m=a.maat; const int kleur=a.kleur; a=Auto{}; a.maat=m; a.kleur=i?kleur:0; if(!i) a.kleur=kleur; if(b.start<0) continue;
        const Baanvak& v=b.banen[size_t(b.start)]; const bool twee=aantal>1; const double voor=std::min(v.lang-.12,v.p.front().soort&Lanceert?.95:.55); a.plek={b.start,std::max(.2,voor-(twee && i<2?.42:0.))}; a.w=twee?(i&1?.085:-.085):0.; Pas(b,a,0.);
    }
}

static bool Kalmpjes(const Racebaan& b,const Plek& p,const Auto& a)
{
    for(double d=-1.05;d<.65;d+=.12) { const Punt q=b.Op(Rit::Verder(b,p,d,a)); if(q.soort&(Vast|Vlucht|Heft|Rond|Draait) || std::abs(q.gang.z)>.14) return false; }
    return true;
}
bool Rit::Dichtbij(const Racebaan& b,const V3& p,Plek& uit)
{
    std::vector<std::pair<double,Plek>> al; for(size_t v=0;v<b.banen.size();v++) for(size_t i=0;i<b.banen[v].p.size();i+=8) al.push_back({Lang(b.banen[v].p[i].at-p),{int(v),double(i)*b.banen[v].stap}});
    std::sort(al.begin(),al.end(),[](const auto& x,const auto& y) { return x.first<y.first; }); const Auto a; for(const auto& [ver,q]:al) if(Kalmpjes(b,q,a)) { uit=q; return true; } return false;
}
void Rit::Zet(const Racebaan& b,int hoeveel,Plek waar)
{
    Zet(b,hoeveel); if(b.start<0 || waar.baan<0) return;
    for(int i=0;i<4;i++) { Auto& a=autos[size_t(i)]; a.plek=Verder(b,waar,i<2?0.:-.44,a); a.v=std::max(1.2,b.Op(a.plek).nodig); Pas(b,a,0.); }
}

// How far he has come, all rounds together.
double Rit::Ver(const Racebaan& b,const Auto& a) const { if(a.plek.baan<0) return 0.; const Baanvak& v=b.banen[size_t(a.plek.baan)]; return a.ronde*b.omloop+(a.plek.baan==b.start || v.tot>1.e8?a.plek.s:b.omloop-(v.tot-a.plek.s)); }
int Rit::Stand(const Racebaan& b,int nr) const { int n=1; for(int i=0;i<aantal;i++) if(i!=nr) n+=Ver(b,autos[size_t(i)])>Ver(b,autos[size_t(nr)]); return n; }

// Off it. Up a little, over and over; meanwhile the place where he goes on is already known: a little further, and never in the middle of a loop.
void Rit::Af(const Racebaan& b,Auto& a,const V3& vaart,bool einde)
{
    a.stand=Auto::Valt; a.t=0.; a.vaart=vaart; a.at=a.at+a.op*.02; const V3 r=Kruis(a.op,a.voor); const double kant=Dot(vaart,r)<0.?-1.:1.; a.om=Een(a.voor*kant+r*.55); a.tol=8.5+1.5*std::abs(Dot(vaart,r)); a.spoor.assign(1,a.at); a.rand=0.; a.hop=a.hv=0.; a.recht=false;
    if(einde) { ++a.einde; } else { ++a.viel; a.plek.s+=.45; for(int i=0;i<60;i++) { if(!Door(b,a)) { einde=true; break; } if(!(b.Op(a.plek).soort&Vast)) break; a.plek.s+=.15; } }
    if(einde) { a.plek={b.start,std::min(.55,.5*b.banen[size_t(b.start)].lang)}; a.eerder=0; }
    a.verweg=einde; a.terug=a.plek;
}

void Rit::Rijd(const Racebaan& b,const Kamer& k,Auto& a,const Hand& h,double dt)
{
    const Punt p=b.Op(a.plek); const bool vast=p.soort&Vast,vlucht=p.soort&Vlucht,heft=p.soort&Heft,gas=h.gas>.05,rem=h.rem>.05 && !gas;
    a.klap=std::max(0.,a.klap-dt); a.vast=std::max(0.,a.vast-dt); a.duw=std::max(0.,a.duw-dt); if(std::abs(h.stuur)>.35) a.kies=h.stuur<0.?-1:1;
    // ---- The launcher: gas pulls it back by itself and lets go; whoever pulls longer holds it, and lets go himself.
    if(p.soort&Lanceert && a.stand==Auto::Rijdt && std::abs(a.v)<.3 && a.plek.s>.18) { a.stand=Auto::Spant; a.span=0.; a.v=0.; }
    if(a.stand==Auto::Spant) {
        const bool was=a.span>.25; if(gas) a.span=std::min(1.,a.span+dt/.5); else if(rem) a.span=std::min(1.,a.span+dt/.8);
        if((gas && a.span>=1.) || (!gas && !rem && was)) { a.v=2.1+1.7*a.span; a.duw=.5+.5*a.span; a.stand=Auto::Rijdt; a.plek.s=std::max(0.,a.plek.s-.20*Zacht(a.span)); a.span=0.; ++a.schoot; }
        else { if(!gas && !rem) a.span=std::max(0.,a.span-dt*3.); a.stuur*=std::exp(-dt*8.); a.e*=std::exp(-dt*8.); Pas(b,a,dt); return; }
    }
    // ---- How fast. Down a slope it goes by itself, uphill the gas helps, and before a loop he always has what he needs.
    const double top=std::max(a.duw>0.?Duwer:0.,Gewoon*a.maat.vlug*(h.snel?1.2:1.)); const double c0=std::hypot(p.gang.x,p.gang.y);
    if(!vlucht && !heft) {
        if(p.soort&(Duwt|Lanceert) && a.v>=0. && a.hop<=0.) { if(a.duw<.3) ++a.geduwd; a.duw=std::max(a.duw,1.); a.v=std::max(a.v,std::min(Duwer-.2,a.v+dt*9.)); }
        double v=a.v; const double wil=top*h.gas;
        if(gas) v+=v<wil?std::min(wil-v,dt*(a.duw>0.?6.:3.4)):-std::min(v-wil,dt*(.12+.38*(v-wil)));
        else if(rem) v=v>.02?std::max(0.,v-5.*dt):Naar(v,-.8*h.rem,2.*dt);
        else v=Naar(v,0.,dt*(.30+.10*std::abs(v)));
        if(std::abs(p.gang.z)>.01) v-=Zwaar*p.gang.z*(p.gang.z>0. && v>0.?gas?.45:.9:1.)*dt;
        a.v=v;
    }
    if(a.v<p.nodig && (gas || vast)) a.v=std::min(p.nodig,std::max(a.v,0.)+13.*dt);
    if(const double lim=p.hoogst*(h.gas>1.25?1.3:h.snel || a.duw>0.?1.12:1.);a.v>lim) a.v=std::max(lim,a.v-(heft?14.:7.5)*dt);
    // Backwards he goes no further than the last thing that he came out of.
    if(a.v<0.) { const Plek q=Verder(b,a.plek,-(.5*a.maat.lang+.05),a); if(q.s<0. || b.Op(q).soort&Vast || b.Op(q).soort&Lanceert) { a.v=0.; } }
    // ---- Beside the middle.
    a.stuur+=(std::clamp(h.stuur,-1.,1.)-a.stuur)*(1.-std::exp(-dt*10.)); const double lijf=std::min(.085,.5*a.maat.breed),rand=std::max(.008,p.half-lijf-.018); const bool los=std::abs(h.stuur)<.1;
    if(heft || vlucht) { a.e*=std::exp(-dt*5.); a.w*=std::exp(-dt*(heft?4.:.6)); }
    else {
        a.e+=(a.stuur*3.-a.e*(los?6.5:3.2))*dt; a.e=std::clamp(a.e,-.72,.72); if(p.soort&(Rond|Draait)) { a.e*=std::exp(-dt*5.); a.w*=std::exp(-dt*1.2); }
        a.w+=(a.v*std::sin(a.e)-(p.soort&(Rond|Draait)?0.:p.bocht*a.v*a.v*.022))*dt; if(los) a.w*=std::exp(-dt*(a.vast>0.?3.:1.5));
    }
    const double naast=std::abs(a.w); const bool duwt=a.w*h.stuur>0. && std::abs(h.stuur)>.6 && a.v>1.1 && !vast && a.vast<=0.;
    if(a.hop<=0. && naast>rand) { if(std::abs(a.e)>.16 && a.e*a.w>0. && a.klap<=0.) { ++a.botst; a.klap=.3; } a.w=std::copysign(std::max(rand,naast-1.2*dt),a.w); if(a.e*a.w>0.) a.e*=-.22; a.v*=std::exp(-dt*.5); }
    // Only who presses against the edge and goes on pressing goes over it, or who hops over it.
    a.rand=duwt && naast>rand-.03?a.rand+dt:std::max(0.,a.rand-dt*.8);
    if((a.rand>.42 && duwt) || (a.hop>0. && naast>p.half)) { const V3 r=Kruis(a.op,a.voor); const double kant=a.w<0.?-1.:1.; Af(b,a,a.voor*(a.v*.72)+r*(kant*.95)+V3{0.,0.,1.15},false); return; }
    if(a.hop>0. && vast) a.w=std::clamp(a.w,-rand,rand);
    // ---- Further.
    const double ds=a.v*std::cos(a.e)*dt/std::max(.6,1.-p.bocht*a.w); a.plek.s+=ds; a.ver+=std::max(0.,ds); a.wiel+=a.v*dt/.034; a.stil=std::abs(a.v)<.05?a.stil+dt:0.;
    if(!Door(b,a)) { const Baanvak& v=b.banen[size_t(a.plek.baan)]; const Punt e=v.p.back(); a.plek.s=v.lang; Pas(b,a,dt); Af(b,a,e.gang*std::max(1.2,a.v)+V3{0.,0.,.75},true); return; }
    const Punt n=b.Op(a.plek); if(n.soort&Vlucht && !vlucht) ++a.sprong;
    if(vlucht && !(n.soort&Vlucht)) ++a.landt;
    if(vlucht || n.soort&Vlucht) a.v*=std::clamp(c0/std::max(.3,std::hypot(n.gang.x,n.gang.y)),.9,1.1);
    if(h.hop && a.hop<=0. && !vast) a.hv=.72;
    if(a.hv!=0. || a.hop>0.) { a.hv-=1.6*Zwaar*dt; a.hop+=a.hv*dt; if(n.soort&Vast) a.hop=std::min(a.hop,.02); a.hop=std::min(a.hop,.11); if(a.hop<=0.) { if(a.hv<-.4) ++a.landt; a.hop=a.hv=0.; } }
    Pas(b,a,dt);
    // Under the seat of a chair he bumps his head and is down again.
    if(a.hop>0. && !k.Vrij(a.at+a.op*.11)) { a.hv=std::min(a.hv,-.5); a.hop=std::max(0.,a.hop-2.5*dt); if(naast>.6*rand) a.w-=std::copysign(1.5*dt,a.w); Pas(b,a,0.); }
}

// In the air and over the floor: over and over, off the wall, and at last on his wheels.
void Rit::Val(const Racebaan& b,const Kamer& k,Auto& a,double dt)
{
    a.t+=dt; V3 c=a.at+a.op*Buik; a.vaart.z-=1.7*Zwaar*dt; const double onder=k.Vloer(c+V3{0.,0.,.02});
    // Between the legs of a chair he makes himself small.
    double dik=.07; const auto vrij=[&](const V3& q) { for(const V3& d:{V3{dik,0.,0.},V3{-dik,0.,0.},V3{0.,dik,0.},V3{0.,-dik,0.},V3{0.,0.,dik*.7}}) if(!k.Vrij(q+d)) return false; return k.Vrij(q) && k.Binnen(q); }; while(dik>.01 && !vrij(c)) dik-=.02;
    // He hopped up under a chair and over the edge at once: out from between its slats first.
    if(!k.Vrij(c)) for(double ver=.03;ver<.5;ver+=.03) { bool los=false; for(const V3& d:{V3{0.,0.,-1.},V3{1.,0.,0.},V3{-1.,0.,0.},V3{0.,1.,0.},V3{0.,-1.,0.},V3{0.,0.,1.}}) if(vrij(c+d*ver)) { c=c+d*std::min(ver,3.*dt+.01); if(d.z<0.) a.vaart.z=std::min(a.vaart.z,-.3); los=true; break; } if(los) break; }
    V3 n=c+a.vaart*dt; bool grond=false;
    if(n.z-.05<onder && a.vaart.z<0.) { n.z=std::max(n.z,std::min(onder+.05,c.z+9.*dt)); grond=true; if(a.vaart.z<-.5) { a.vaart.z*=-.40; a.vaart.x*=.78; a.vaart.y*=.78; a.tol*=.72; if(a.klap<=0.) { ++a.landt; a.klap=.12; } } else a.vaart.z=0.; }
    // On a road that lies lower: then he simply goes on there.
    Plek q; if(a.t>.2 && a.vaart.z<0. && b.Onder(n-V3{0.,0.,Buik},.07,q)) { const Punt p=b.Op(q); const bool plat=p.op.z>.8 && !(p.soort&Vast); if(plat && a.op.z<=.5) { if(n.z<p.at.z+.06) { n.z=p.at.z+.06; a.vaart.z=std::abs(a.vaart.z)*.35; a.t=std::max(a.t,.76); } } else if(Dot(p.voor,a.vaart)>-.3 && plat) { a.stand=Auto::Rijdt; a.plek=q; a.eerder=0; a.w=std::clamp(Dot(n-p.at,Kruis(p.op,p.voor)),-.2,.2); a.e=0.; a.v=std::max(1.4,Dot(a.vaart,p.voor)); a.vast=2.; a.hop=std::clamp(Dot(n-V3{0.,0.,Buik}-p.at,p.op),0.,.09); a.hv=0.; ++a.landt; Pas(b,a,dt); return; } }
    if(!vrij(n)) {
        // Off whatever stands there, along the side that is free.
        const V3 x{n.x,c.y,n.z},y{c.x,n.y,n.z},z{c.x,c.y,n.z}; if(vrij(x)) { n=x; a.vaart.y*=-.5; } else if(vrij(y)) { n=y; a.vaart.x*=-.5; } else if(vrij(z)) { n=z; a.vaart.x*=-.5; a.vaart.y*=-.5; } else { n=c; a.vaart=a.vaart*-.3; } if(a.klap<=0.) { ++a.botst; a.klap=.2; }
    }
    a.klap=std::max(0.,a.klap-dt); c=n;
    a.voor=Draai(a.voor,a.om,a.tol*dt); a.op=Draai(a.op,a.om,a.tol*dt);
    // The last turn is always one that ends on his wheels.
    if(grond || a.t>.75) { a.tol*=std::exp(-dt*(grond?7.:3.)); a.vaart.x*=std::exp(-dt*(grond?2.5:0.)); a.vaart.y*=std::exp(-dt*(grond?2.5:0.)); const V3 op{0.,0.,1.}; a.op=Een(a.op+(op-a.op)*(1.-std::exp(-dt*11.))+V3{.001,0.,0.}); a.voor=Een(a.voor-a.op*Dot(a.voor,a.op)); }
    a.at=c-a.op*Buik; if(const V3 recht=c-V3{0.,0.,Buik};a.spoor.size()<400 && Lang(recht-a.spoor.back())>.02) a.spoor.push_back(recht);      // as if on his wheels, for that is how he goes back
    if((a.t>.8 && a.op.z>.9 && grond) || a.t>1.25 || a.at.z<a.spoor.front().z-1.5) {
        a.stand=Auto::Keert; a.t=0.; a.van=a.at; const V3 doel=b.Op(a.plek).at; const double ver=Lang(doel-a.van); a.recht=ver<(a.verweg?1.4:4.); for(int i=1;i<16 && a.recht;i++) { const double u=i/16.; const V3 p=a.van+(doel-a.van)*Zacht(u)+V3{0.,0.,(.16+.10*ver)*4.*u*(1.-u)+.05}; a.recht=k.Vrij(p) && k.Vrij(p+V3{0.,0.,.09}); }
        a.duur=a.recht?std::clamp(.36+.14*ver,.42,.85):0.;      // without a free way straight back he goes back the way he came; and far from the start he is simply there
        if(!a.recht && !a.verweg && Lang(b.Op(a.plek).at-a.spoor.front())<2.5) a.duur=.75;
        a.vaart=a.voor; a.om=a.op;
        if(a.duur<=0.) { ++a.knip; Keer(b,k,a,0.); }
    }
}
void Rit::Keer(const Racebaan& b,const Kamer&,Auto& a,double dt)
{
    a.t+=dt; const Punt p=b.Op(a.plek); const double u=a.duur>0.?std::min(1.,a.t/a.duur):1.,z=Zacht(u); const V3 was=a.at;
    if(a.recht) { const double ver=Lang(p.at-a.van); a.at=a.van+(p.at-a.van)*z+V3{0.,0.,(.16+.10*ver)*4.*u*(1.-u)}; }
    else if(!a.spoor.empty()) { const double f=(1.-z)*double(a.spoor.size()-1); const size_t i=std::min(a.spoor.size()-1,size_t(f)),j=std::min(a.spoor.size()-1,i+1); const V3 terug=a.spoor[i]+(a.spoor[j]-a.spoor[i])*(f-double(i)); a.at=terug+(p.at-a.spoor.front())*Zacht((u-.6)/.4); a.at.z=std::min(a.at.z,std::max(terug.z,p.at.z)); }
    a.voor=Een(a.vaart*(1.-z)+p.voor*z+V3{0.,0.,1.e-4}); a.op=a.om*(1.-z)+p.op*z; a.op=Een(a.op-a.voor*Dot(a.op,a.voor)); (void)was;
    if(u<1.) return;
    a.stand=Auto::Rijdt; a.w=a.e=a.hop=a.hv=a.stuur=0.; a.v=p.soort&Lanceert?0.:2.; a.vast=2.6; a.t=0.; ++a.landt; Pas(b,a,dt);
}

// The other three. They stay near him: a little slower when they are ahead, a little faster behind him; they pass on the side where there is room, and one of them likes to show off.
Hand Rit::Ander(const Racebaan& b,int nr) const
{
    const Auto& a=autos[size_t(nr)]; const Auto& hij=autos[0]; Hand h; if(!hij.schoot && !hij.ver && klok<5.) return h;
    // Each of them has a moment to be in front and a moment to be behind. In front they are there to be chased; behind him they stay out of the picture, and
    // whoever comes past comes past quickly: a car that keeps driving right behind him hides everything he wants to see.
    static constexpr double tijd[]={1.,31.,23.,37.},fase[]={0.,.9,2.6,4.4}; const double voor=Ver(b,a)-Ver(b,hij),golf=std::sin(klok*6.2831853/tijd[nr]+fase[nr]);
    const double wens=golf>-.35?.55+.42*nr+.7*golf:-1.35-.4*nr; h.gas=std::clamp(1.+(wens-voor)*.42,.55,1.42); if(voor>4.) h.gas=.45; if(voor<-3. || (golf>-.35 && voor>-1.4 && voor<.2)) h.gas=1.5; else if(golf<=-.35 && voor>-1. && voor<.5) h.gas=.45;
    double wil=.05*std::sin(klok*.7+nr*2.1); for(int i=0;i<aantal;i++) if(i!=nr && autos[size_t(i)].stand<=Auto::Spant) { const Auto& o=autos[size_t(i)]; const V3 d=o.at-a.at; const double ver=Dot(d,a.voor),zij=Dot(d,Kruis(a.op,a.voor)); if(ver>(i?0.:-.8) && ver<.7 && std::abs(zij)<.17 && std::abs(Dot(d,a.op))<.12) wil=o.w>0.?-.11:.11; }
    h.stuur=std::clamp((std::clamp(wil,-.11,.11)-a.w)*9.-a.e*1.3,-.55,.55); if(nr==3 && std::fmod(klok,21.)>20.3) h.stuur=a.w<0.?-1.:1.;
    return h;
}

// Whoever has no driver any more goes on to where it is level, and stands still there.
Hand Rit::Uitrollen(const Racebaan& b,const Auto& a) const
{
    Hand h; const Punt p=b.Op(a.plek); if(p.soort&(Vast|Vlucht|Heft|Rond|Draait) || std::abs(p.gang.z)>.14) h.gas=.8; else h.rem=a.v>.06?1.:0.; h.stuur=std::clamp(((a.kleur&1?.09:-.09)-a.w)*6.-a.e*1.3,-.4,.4)*(a.v>.2?1.:0.); return h;
}

// They jostle, side against side and nose against tail, but nobody stands in the way: whoever is slower is pushed on or aside.
void Rit::Duwen(const Racebaan&,double dt)
{
    for(int i=0;i<aantal;i++) for(int j=i+1;j<aantal;j++) {
        Auto& a=autos[size_t(i)]; Auto& o=autos[size_t(j)]; if(a.stand!=Auto::Rijdt || o.stand!=Auto::Rijdt || a.hop>.04 || o.hop>.04) continue;
        const V3 d=o.at-a.at,r=Kruis(a.op,a.voor); const double ver=Dot(d,a.voor),zij=Dot(d,r),L=.5*(a.maat.lang+o.maat.lang),B=std::min(.17,.5*(a.maat.breed+o.maat.breed)+.01); if(std::abs(ver)>=L || std::abs(zij)>=B || std::abs(Dot(d,a.op))>.08) continue;
        const double kant=zij!=0.?(zij<0.?-1.:1.):(a.w>o.w?-1.:1.),duw=std::min(B-std::abs(zij),.9*dt),om=Dot(r,Kruis(o.op,o.voor))<0.?-1.:1.; a.w-=kant*duw*.5; o.w+=kant*om*duw*.5;
        Auto& achter=ver>0.?a:o; Auto& voor=ver>0.?o:a; if(std::abs(ver)>.7*L && Dot(a.voor,o.voor)>.5 && achter.v>voor.v) { const double hard=achter.v-voor.v; if(hard>.25 && achter.klap<=0.) { ++achter.botst; achter.klap=.4; } voor.v+=std::min(hard,8.*dt); achter.v-=std::min(hard,3.*dt); }
        else if(a.klap<=0. && std::abs(a.e-o.e)>.2) { ++a.botst; a.klap=.4; }
    }
}

void Rit::Stap(const Racebaan& b,const Kamer& k,const Hand& h,double dt)
{
    if(b.start<0) return;
    if(gezien!=b.versie) Zet(b,aantal);                    // he laid another piece: the ride begins anew
    klok+=dt;
    for(int i=0;i<aantal;i++) {
        Auto& a=autos[size_t(i)]; const Hand q=rust?Uitrollen(b,a):i?Ander(b,i):h; if(i && !(i==3 && std::fmod(klok,21.)>20.3)) a.vast=std::max(a.vast,.5);
        // In short steps: at a low frame rate he goes the same way as at a high one.
        const int n=std::max(1,int(std::ceil(dt/.0125))); for(int s=0;s<n;s++) { Hand u=q; if(s) u.hop=false; switch(a.stand) { case Auto::Valt: Val(b,k,a,dt/n); break; case Auto::Keert: Keer(b,k,a,dt/n); break; default: Rijd(b,k,a,u,dt/n); } }
    }
    if(aantal>1) { Duwen(b,dt); for(int i=0;i<aantal;i++) if(autos[size_t(i)].stand==Auto::Rijdt) Pas(b,autos[size_t(i)],0.); }
}

// ---- The lens -----------------------------------------------------------------------------------------------------------------------------
namespace
{
// So many metres on along the road for the lens, or back.
// A lift is not there for the lens: what lies before and behind it goes up along with him, so that it rises beside him instead of looking up a shaft.
V3 Kalm(const Racebaan& b,const Auto& a,double dk)
{
    const auto lift=[&](int q) { const Stuk& s=b.stukken[size_t(b.banen[size_t(q)].stuk)]; return s.soort==Soort::Lift?s.naar.at.z-s.van.at.z:0.; };
    int baan=a.plek.baan; double s=std::clamp(a.plek.s,0.,b.banen[size_t(baan)].lang); const Punt hier=b.Op({baan,s}); double k=hier.k+dk,mee=lift(baan)!=0.?hier.at.z-hier.kalm.z:0.; int terug=0; Plek p{baan,0.};
    const auto uit=[&](V3 q) { q.z+=mee; return q; };
    for(int keer=0;keer<40;keer++) {
        const Baanvak& v=b.banen[size_t(p.baan)]; const double lang=v.p.back().k;
        if(k>lang) { const int q=Kies(b,a,p.baan); if(q<0) return uit(v.p.back().kalm+v.p.back().voor*(k-lang)); k-=lang; mee-=lift(p.baan); p.baan=q; }
        else if(k<0.) { const int q=terug<std::min(a.eerder,int(a.was.size()))?a.was[size_t(terug)]:v.voor.empty()?-1:v.voor.front(); ++terug; if(q<0) return uit(v.p.front().kalm+v.p.front().voor*k); p.baan=q; mee+=lift(q); k+=b.banen[size_t(q)].p.back().k; }
        else { size_t lo=0,hi=v.p.size()-1; while(hi-lo>1) { const size_t m=(lo+hi)/2; (v.p[m].k<=k?lo:hi)=m; } const double d=v.p[hi].k-v.p[lo].k,u=d>1.e-9?(k-v.p[lo].k)/d:0.; return uit(v.p[lo].kalm*(1.-u)+v.p[hi].kalm*u); }
    }
    return hier.kalm;
}
V3 Zachtjes(const Racebaan& b,const Auto& a,double dk) { static constexpr double w[]={.06,.13,.19,.24,.19,.13,.06}; V3 p; for(int i=0;i<7;i++) { const V3 q=Kalm(b,a,dk+(i-3)*.11),h=Kalm(b,a,dk+(i-3)*.4); p=p+V3{q.x,q.y,h.z}*w[i]; } return p; }
}

// How far the lens can stand from him towards `oog`: 1 is all the way. Something thinner than a hand's breadth is `dun`.
double Kijker::Zicht(const Kamer& k,const V3& dak,const V3& oog,bool& dun)
{
    const V3 arm=oog-dak; const double lang=std::max(.05,Lang(arm)); double muur=-1.,eerst=-1.; dun=false;
    // Exactly where it begins: a lens that goes by steps of two centimetres shakes.
    const auto begin=[&](double q) { double a=std::max(0.,q-.02),b=q; for(int i=0;i<5;i++) { const double m=(a+b)*.5; (k.Vrij(dak+arm*(m/lang))?a:b)=m; } return a; };
    for(double q=.10;q<=lang+.05;q+=.02) { if(k.Vrij(dak+arm*(q/lang))) { muur=-1.; continue; } if(muur<0.) muur=begin(q); if(eerst<0.) eerst=muur; if(q-muur>.19 || q>lang-.04) return std::max(.10,muur-.09)/lang; }
    dun=eerst>=0.; return dun?std::max(.10,eerst-.09)/lang:1.;
}

// Where it wants to be: behind him along the calm road, and beside a loop where he is seen all the way round.
void Kijker::Wil(const Racebaan& b,const Auto& a,double zij,V3& naar,V3& doel,double& helt)
{
    const V3 op{0.,0.,1.}; const Punt p=b.Op(a.plek); const V3 achter=Zachtjes(b,a,-p.arm),voor=Zachtjes(b,a,.55),f=Een(V3{voor.x-achter.x,voor.y-achter.y,0.}),r=Rechts(std::atan2(f.y,f.x));
    naar=achter+r*(p.zij+zij*.55*(1.-p.toon))+op*p.hoog; const V3 gewoon=voor+r*(zij*.45)+op*.06,toon=a.at*.55+p.midden*.45; const double t=.92*p.toon; doel=gewoon*(1.-t)+toon*t;
    if(a.stand==Auto::Keert) doel=doel*.4+a.at*.6;
    if(!(p.soort&Vast)) helt=std::clamp(std::atan2(Dot(p.op,r),std::max(.2,p.op.z))*.34,-7.*Graad,7.*Graad);
}

void Kijker::Stap(const Racebaan& b,const Kamer& k,const Auto& a,double dt,bool vers)
{
    if(a.plek.baan<0) return;
    const V3 op{0.,0.,1.}; vers=vers || eerst || knip!=a.knip; eerst=false; knip=a.knip; const bool valt=a.stand==Auto::Valt && !vers; V3 naar,doel; double helt=0.;
    if(!valt) {
        zij+=(a.w-zij)*(vers?1.:1.-std::exp(-dt*4.)); Wil(b,a,zij,naar,doel,helt);
        // His own track stands in between, or a chair, and it stays there: look from another side, until he can be seen from behind again.
        const V3 hem=a.at+a.op*.07; const auto ziet=[&](const V3& van) { bool dun=false; return Zicht(k,hem,van,dun)>=1. && !b.Dicht(van,hem); };
        const auto om=[&](double d,double h) { const V3 v=naar-doel; const double c=std::cos(d),s=std::sin(d); return doel+V3{v.x*c-v.y*s,v.x*s+v.y*c,v.z+h}; };
        if(vers) omweg=hoger=blind=weer=0.;
        if(omweg!=0. || hoger!=0.) { weer=ziet(naar)?weer+dt:0.; if(weer>.4) omweg=hoger=weer=0.; }
        if(blind>.4) { blind=0.; double best=9.; const double nu=omweg,nuh=hoger; for(const double d:{0.,35.,-35.,70.,-70.,110.,-110.,150.,-150.}) for(const double h:{0.,.3,-.25}) { const double prijs=std::abs(d)*.01+std::abs(h)+(d*Graad==nu && h==nuh?.5:0.); if(prijs<best && ziet(om(d*Graad,h))) { best=prijs; omweg=d*Graad; hoger=h; } } }
        if(omweg!=0. || hoger!=0.) naar=om(omweg,hoger);
    } else {
        // He flies: the lens does not turn, it goes along. Only when something stands in its way now or in a moment, it looks for the side or the height where there is room.
        if(!viel) { valyaw=yaw; valhoog=.38; }
        doel=a.at+op*.05; const V3 straks=doel+a.vaart*.35; const bool ook=k.Vrij(straks);
        const auto ruim=[&](double y,double h) { double z=1.; bool dun=false; for(int i=0;i<(ook?2:1);i++) { const V3 van=i?straks:doel; const double q=Zicht(k,van+op*.03,van-Heen(y)*1.05+op*h,dun); if(!dun) z=std::min(z,q); if(b.Dicht(van-Heen(y)*1.05+op*h,van+op*.03)) z=std::min(z,.4); } return z; };      // his own track in between is in the way as well
        if(const double nu=ruim(valyaw,valhoog);nu<.85) {
            double best=nu+.12; const double van=valyaw; for(const double d:{0.,35.,-35.,70.,-70.,105.,-105.}) for(const double h:{.38,.10}) { const double r=ruim(van+d*Graad,h)-std::abs(d)*.0015-(h<.2?.08:0.); if(r>best) { best=r; valyaw=Rond1(van+d*Graad); valhoog=h; } }
        }
        naar=doel-Heen(valyaw)*1.05+op*valhoog;
    }
    viel=valt;
    // It turns calmly, and stands where it has him in front of it: in a sharp bend it swings wide instead of losing him.
    const V3 weg=doel-naar; const double plat=std::max(.85,std::hypot(weg.x,weg.y)),wy=std::hypot(weg.x,weg.y)>.05?std::atan2(weg.y,weg.x):yaw;
    if(vers) { yaw=wy; vyaw=vpitch=0.; ver=plat; mik=was=doel; rest=vrest={}; wens=naar.z; hoogte=naar.z; vhoog=0.; }
    const auto volg=[&](double fout,double& v,double hardst,double kracht) { const double d=std::abs(fout),wil=std::copysign(std::min({7.5*d,std::sqrt(1.5*kracht*d),hardst}),fout); v=Naar(v,wil,kracht*dt); return v*dt; };
    yaw=Rond1(yaw+volg(Rond1(wy-yaw),vyaw,122.*Graad,690.*Graad)); ver+=(plat+std::min(.7,mis*2.5)-ver)*(1.-std::exp(-dt*(mis>0.?9.:5.)));
    // Whatever leaps (he falls, he is back) it flows to.
    if(Lang(doel-was)>.05+6.*dt) { rest=rest+was-doel; } was=doel; vrest=vrest-(rest*49.+vrest*14.)*dt; rest=rest+vrest*dt; mik=doel+rest;
    double gang=(naar.z-wens)/std::max(1.e-4,dt); if(std::abs(naar.z-wens)>.05+5.*dt) gang=vhoog; wens=naar.z; vhoog+=std::clamp((naar.z-hoogte)*81.+(gang-vhoog)*18.,-10.5,10.5)*dt; hoogte+=vhoog*dt;
    if(vers) { dakz=a.at.z+.10; vdak=0.; } else { vdak+=std::clamp((a.at.z+.10-dakz)*196.-vdak*28.,-16.,16.)*dt; dakz=std::clamp(dakz+vdak*dt,a.at.z+.03,a.at.z+.30); }      // his roof, without the bumps
    V3 dak{a.at.x,a.at.y,dakz}; const auto lucht=[&](double z) { return k.Vrij({dak.x,dak.y,z}) && k.Vrij({dak.x,dak.y,z+.03}); };
    if(dak.z>a.at.z+.06 && !lucht(dak.z)) { double lo=a.at.z+.06,hi=dak.z; for(double z=hi;z>lo;z-=.02) if(lucht(z)) { lo=z; hi=std::min(hi,z+.02); break; } for(int i=0;i<6;i++) { const double m=(lo+hi)*.5; (lucht(m)?lo:hi)=m; } dak.z=dakz=lo; vdak=std::min(vdak,0.); }      // never above the seat of the chair that he lies under
    const V3 om{a.at.x+(mik.x-a.at.x)*open,a.at.y+(mik.y-a.at.y)*open,0.}; V3 echt=om-Heen(yaw)*ver; echt.z=hoogte;
    // Never in something: from his roof to where it wants to be, as far as the air goes. A post that slides past between them is no wall, unless it stays there.
    const V3 arm=echt-dak; const double lang=std::max(.05,Lang(arm)); bool dun=false; double vrij=Zicht(k,dak,echt,dun); if(vrij>=1.) { const V3 romp=a.at+op*.05; const double z=k.Vrij(romp)?Zicht(k,romp,echt,dun):1.; dun=z<1.; if(dun) vrij=z; }      // his roof in sight and he himself behind something is not enough either
    tussen=dun?tussen+dt:std::max(0.,tussen-dt*3.); if(dun && tussen<.22) vrij=1.;
    if(vers) { open=vrij; vopen=0.; } else { const double f=vrij-open,kr=(f<0.?30.:7.)/lang,wil=std::copysign(std::min({(f<0.?9.:3.)*std::abs(f),std::sqrt(1.6*kr*std::abs(f)),f<0.?6.:1.6}),f); vopen=Naar(vopen,wil,kr*dt); open=std::clamp(open+vopen*dt,.05,1.); }
    if(!dun && open>vrij+.08/lang && !k.Vrij(dak+arm*open)) { open=vrij+.08/lang; vopen=std::min(vopen,0.); }
    oog=dak+arm*open;
    // Pushed closer it stays as high as it was, and looks down on him over the obstacle.
    if(const double op1=echt.z-oog.z;op1>1.e-4) { bool d3=false; const bool vrij1=(tussen<.22 || Zicht(k,dak,{oog.x,oog.y,oog.z+op1},d3)>=1.) && k.Vrij({oog.x,oog.y,oog.z+op1}) && k.Vrij({oog.x,oog.y,oog.z+op1*.5}) && k.Vrij({oog.x,oog.y,oog.z+op1+.03}); if(vers) { omhoog=vrij1?1.:0.; vom=0.; } else { const double f=(vrij1?1.:0.)-omhoog,kr=vrij1?8.:30.; vom=Naar(vom,std::copysign(std::sqrt(1.6*kr*std::abs(f)),f),kr*dt); omhoog=std::clamp(omhoog+vom*dt,0.,1.); } oog.z+=op1*omhoog; }
    // And whatever happens: not in the wood. What it gave way it keeps for a while, or it would tremble against the underside of a table.
    const V3 laag=dak+arm*open,heen{-arm.x/lang,-arm.y/lang,0.}; if(vers) neer=dichter=0.;
    oog=V3{oog.x,oog.y,std::max(oog.z-neer,std::min(oog.z,laag.z))}+heen*dichter;
    if(!k.Vrij(oog)) {
        const auto grens=[](auto goed,double lo,double hi) { for(int i=0;i<6;i++) { const double m=(lo+hi)*.5; (goed(m)?lo:hi)=m; } return lo; }; double opzij=0.;
        // Past a post: a hand's breadth nearer to him, at the same height. Under a ceiling: lower. Else back along its own line until there is air.
        for(double q=.02;q<.17 && opzij<=0.;q+=.02) if(k.Vrij(oog+heen*q)) opzij=q;
        if(opzij>0.) { const double q=-grens([&](double m) { return k.Vrij(oog+heen*-m); },-opzij,-opzij+.02); oog=oog+heen*q; dichter+=q; }
        else if(const V3 onder{oog.x,oog.y,laag.z};oog.z>laag.z+.002 && k.Vrij(onder)) { const double m=grens([&](double q) { return k.Vrij(onder+(oog-onder)*q); },0.,1.)*(oog.z-laag.z); neer+=oog.z-laag.z-m; oog.z=laag.z+m; vom=std::min(vom,0.); }
        else { double hi=open,lo=.03; for(double o=open;o>lo;o-=.02/lang) { if(k.Vrij(dak+arm*o)) { lo=o; break; } hi=o; } open=grens([&](double m) { return k.Vrij(dak+arm*m); },lo,hi); vopen=std::min(vopen,0.); oog=dak+arm*open; neer=dichter=0.; }
    } else { if(k.Vrij(oog+op*.05)) neer*=std::exp(-dt*2.5); if(k.Vrij(oog+heen*-.05)) dichter*=std::exp(-dt*2.5); }
    // Whatever pushes it aside does so gently, for as long as there is air: without anything in the way nothing of this is there.
    { const V3 wil=oog-echt; if(vers) { af=wil; vaf={}; } else { constexpr double w=26.; const double e=std::exp(-w*dt); const V3 x=af-wil,h=(vaf+x*w)*dt; vaf=(vaf-h*w)*e; af=wil+(x+h)*e; }
      if(!k.Vrij(echt+af)) { const V3 van=oog,arm2=echt+af-oog; double lo=0.,hi=1.; for(int i=0;i<6;i++) { const double m=(lo+hi)*.5; (k.Vrij(van+arm2*m)?lo:hi)=m; } af=van+arm2*lo-echt; vaf=vaf*lo; } oog=echt+af; }
    const V3 z=mik-oog; const double hij=std::atan2(a.at.z+.05-oog.z,std::max(.1,std::hypot(a.at.x-oog.x,a.at.y-oog.y))),wp=std::clamp(std::atan2(z.z,std::max(.2,std::hypot(z.x,z.y))),hij-20.*Graad,hij+20.*Graad);      // where the road goes, but never so that he himself is out of the picture
    mis=std::max(0.,std::abs(wp-pitch)-5.*Graad); if(vers) { pitch=wp; rol=helt; fov=80.; mis=0.; } else { pitch=std::clamp(pitch+volg(wp-pitch,vpitch,48.*Graad,600.*Graad),-1.2,1.2); rol+=(helt-rol)*(1.-std::exp(-dt*3.)); fov+=std::clamp(80.+std::clamp((a.v-2.3)*5.,0.,7.)-fov,-10.*dt,10.*dt); }
    { const V3 hem=a.at+a.op*.07,v=hem-oog; bool dun1=false; blind=valt || (std::abs(Rond1(std::atan2(v.y,v.x)-yaw))<45.*Graad && Zicht(k,hem,oog,dun1)>=1. && !b.Dicht(oog,hem))?0.:blind+dt; }
    const double cp=std::cos(pitch); kijk={std::cos(yaw)*cp,std::sin(yaw)*cp,std::sin(pitch)}; const V3 r=Rechts(yaw),rec=Een(op-kijk*kijk.z); boven=Een(rec*std::cos(rol)+r*std::sin(rol));
}
}
