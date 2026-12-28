#include "IslandSpeelkamerIn.h"
#include "IslandKleinIn.h"
#include "IslandKleinKaart.h"
#include <algorithm>
#include <cmath>

// His playroom, without the engine. See IslandSpeelkamer.h.
namespace island
{
namespace speelkamer
{
namespace
{
double Laag(const klein::Gap& g) { return g.floor==0?0.:klein::Deep+klein::Unit*g.floor; }
double Dak(const klein::Gap& g) { return g.roof==klein::Sky?1.e9:klein::Deep+klein::Unit*g.roof; }
constexpr double Bodem=-.02;                               // in the garden there is a pool: a track goes over the water, not into it
}
std::function<void(std::function<void()>)>& Achtergrond() { static std::function<void(std::function<void()>)> f; return f; }
V3 Lokaal(double x,double y,double z) { return {x-HomeX,y-HomeY,z-HomeZ}; }
racebaan::Speelgoed Maat(int model) { const Model& m=ModelAt(model); return racebaan::Verklein(m.length,m.width,m.wheelbase>0.?m.wheelbase:.6*m.length,m.drive.top); }
double Schaal(int model) { return Maat(model).lang/std::max(.5,ModelAt(model).length); }

// ---- The house as a room for a track ----------------------------------------------------------------------------------------------------
Huis::Huis() { const auto r=klein::RuweKaart(); tegels.resize(size_t(r.w*r.h)); }
Huis::~Huis()=default;
const klein::Gap* Huis::Kolom(double x,double y,int& n) const
{
    static const auto r=klein::RuweKaart(); constexpr int S=klein::Side; n=0; const int i=int(std::floor((x-r.x)*S)),j=int(std::floor((y-r.y)*S)); if(i<0 || j<0 || i>=r.w*S || j>=r.h*S) return nullptr;
    const size_t k=size_t(j/S*r.w+i/S); if(r.waar[k]==0xffffffffu) return nullptr;
    if(!tegels[k]) { tegels[k]=std::make_unique<klein::Tile>(); klein::Unpack(r.bytes+r.waar[k],*tegels[k]); }
    const klein::Tile& t=*tegels[k]; const size_t at=size_t(j%S*S+i%S); n=int(t.first[at+1])-int(t.first[at]); return t.gaps.data()+t.first[at];
}
bool Huis::Vrij(const V3& p) const { if(p.z<Bodem) return false; int n; const klein::Gap* g=Kolom(p.x,p.y,n); if(!g) return p.z>0.; for(int i=0;i<n;i++) if(Laag(g[i])<=p.z && Dak(g[i])>=p.z) return true; return false; }
bool Huis::Zuil(const V3& p,double hoog) const { if(p.z<Bodem) return false; int n; const klein::Gap* g=Kolom(p.x,p.y,n); if(!g) return p.z>0.; for(int i=0;i<n;i++) if(Laag(g[i])<=p.z && Dak(g[i])>=p.z+hoog) return true; return false; }
double Huis::Vloer(const V3& p) const { int n; const klein::Gap* g=Kolom(p.x,p.y,n); if(!g) return 0.; double z=-1.e9; for(int i=0;i<n;i++) if(Laag(g[i])<=p.z) z=std::max(z,Laag(g[i])); return std::max(Bodem,z); }
bool Huis::Binnen(const V3& p) const { return p.x>-33. && p.x<45. && p.y>-33. && p.y<45. && p.z>-1. && p.z<20.; }

// ---- The tracks ---------------------------------------------------------------------------------------------------------------------------
void Kern::Begin()
{
    if(werk) return;
    auto w=std::make_shared<Werk>(); werk=w;
    const auto maak=[w] {
        w->huis=std::make_shared<Huis>(); racebaan::Klaar(w->b[Kleine],0,RondjeHier); racebaan::Klaar(w->b[Grote],1);
        for(auto& b:w->b) b.Reken(w->huis.get());
        w->klaar.store(true,std::memory_order_release);
    };
    if(Achtergrond()) Achtergrond()(maak); else maak();
}

// At which track he stands: beside the round on his floor, at the doll's house, or anywhere beside the great one while it lies there. As small as a mouse he has to stand against it.
int Kern::Bij(const Game& g) const
{
    if(!Klaar() || g.active!=Foot || g.airborne || g.swim || g.hoist>0. || g.riding>=0 || g.throne>0. || g.Playing() || g.toybox.open) return -1;
    const bool muis=g.klein.on; if(muis && (g.klein.size>.5 || !g.klein.in || g.klein.in->wissel.bezig || g.klein.in->lijf.doet!=klein::Doet::Loopt)) return -1;
    if(muis?false:g.Hauled() && !g.heldpak.Busy()) return -1;
    const Pose& p=g.fleet[Foot]; const V3 q=Lokaal(p.x,p.y,p.z); if(std::abs(q.x)>40. || std::abs(q.y)>40.) return -1;
    if(!muis && std::abs(q.z-Poppenhuis.z)<.7 && std::abs(q.x-Poppenhuis.x)<PopX+1.05 && std::abs(q.y-Poppenhuis.y)<PopY+1.05) return Grote;
    int best=-1; double dicht=muis?.42:.85;
    for(int w=0;w<Banen;w++) {
        if(w==Grote && op<.98) continue;
        for(const racebaan::Baanvak& v:Baan(w).banen) for(size_t i=0;i<v.p.size();i+=5) {
            const racebaan::Punt& n=v.p[i]; const double hoog=n.at.z-q.z; if(hoog<-.35 || hoog>(muis?.35:1.7)) continue;
            const double d=std::hypot(n.at.x-q.x,n.at.y-q.y)-n.half; if(d<dicht) { dicht=d; best=w; }
        }
        // In the middle of the small one he stands beside it on every side.
        if(w==Kleine && !muis && best<0 && std::abs(q.z-5.)<.6 && q.x>5.6 && q.x<10.2 && q.y>15. && q.y<17.6) best=Kleine;
    }
    return best;
}

void Kern::In(Game& g,int w)
{
    if(g.heldpak.Busy()) g.heldpak.Drop(g);
    kwam=g.fleet[Foot]; const bool zelfde=w==welke; welke=w; racebaan::Rit& r=Rit(); const racebaan::Racebaan& b=Baan();
    // His own ride, and three to race against that do not look like it.
    if(!gezet[size_t(w)] || model[0]!=g.speelkamer.eigen || !zelfde) {
        const auto wie=[](const char* id,int anders) { const int m=FindModel(id); return m>0 && m<ModelCount()?m:anders; };
        const int gewoon=wie("SportGT",wie("Sport",1)); if(g.speelkamer.eigen<=0) g.speelkamer.eigen=gewoon;
        model[0]=g.speelkamer.eigen; int n=1; for(const char* id:{"MonsterTruck","PoliceSuv","Kever","FireVan","Tractor","Bus"}) { const int m=wie(id,-1); if(m<0 || m==model[0] || n>3) continue; model[size_t(n++)]=m; }
        for(;n<4;n++) model[size_t(n)]=gewoon;
        for(int i=0;i<4;i++) { r.autos[size_t(i)].maat=Maat(model[size_t(i)]); r.autos[size_t(i)].kleur=i; }
        r.rust=false; if(!gezet[size_t(w)] || b.start<0) r.Zet(b,4);
        gezet[size_t(w)]=true;
    }
    // Where he left it, when he stands there; else where he stands now, and at the doll's house from the very beginning.
    const Pose& p=g.fleet[Foot]; const V3 q=Lokaal(p.x,p.y,p.z); const bool pop=w==Grote && std::abs(q.x-Poppenhuis.x)<PopX+1.05 && std::abs(q.y-Poppenhuis.y)<PopY+1.05 && std::abs(q.z-Poppenhuis.z)<.7;
    if(pop) r.Zet(b,4); else if(racebaan::Plek s;Lang(r.autos[0].at-q)>3.2 && r.Dichtbij(b,q,s)) r.Zet(b,4,s);
    r.rust=false; if(w==Grote) legt=true;
    g.speelkamer.rijdt=true; sinds=0.; ++wissels; vers=true; g.airborne=false; g.sound=Cue::Star; Zit(g);
}

void Kern::Zit(Game& g) const
{
    const racebaan::Auto& a=Rit().autos[0]; Pose& p=g.fleet[Foot]; p.x=HomeX+a.at.x; p.y=HomeY+a.at.y; p.z=HomeZ+a.at.z; p.pitch=p.bank=0.; if(std::hypot(a.voor.x,a.voor.y)>.25) p.yaw=std::atan2(a.voor.y,a.voor.x); p.speed=std::abs(a.v); p.vz=0.;
}

// Somewhere near his car where he can stand and where nothing stands in between: not on the road, and looking at it.
bool Kern::Uitstap(const Game& g,Pose& p) const
{
    const V3 a=Rit().autos[0].at; const Huis& h=*werk->huis; const double groot=g.klein.on?g.klein.size:1.; const bool muis=groot<.5; double best=1.e9; bool er=false;
    for(int ring=0;ring<14;ring++) {
        const double ver=muis?.30+.05*ring:.55+.18*ring; if(er && ver>best+.4) break;
        for(int k=0;k<20;k++) {
            const double hoek=6.283185307179586*(k+.5*(ring&1))/20.,x=a.x+ver*std::cos(hoek),y=a.y+ver*std::sin(hoek); double vloer=0.; bool goed=false;
            // The floor that is under him there, also when the road goes high along a wall.
            for(double z=a.z;z>a.z-(muis?.5:4.2) && !goed;z-=muis?.1:.6) goed=klein::Staat(g,HomeX+x,HomeY+y,HomeZ+z+(muis?.02:.1),groot,vloer);
            if(!goed) continue;
            const double z=vloer-HomeZ; double prijs=ver+.35*std::abs(a.z-z); if(std::abs(a.z-z)>4.5) continue;
            for(const racebaan::Baanvak& v:Baan().banen) for(size_t i=0;i<v.p.size();i+=4) { const V3& q=v.p[i].at; if(q.z>z-.1 && q.z<z+1.2*groot && std::hypot(q.x-x,q.y-y)<v.p[i].half+.22*groot) { prijs+=1.1; i=v.p.size(); } }
            if(prijs>=best) continue;
            const V3 blik{x,y,z+1.1*groot},hem=a+V3{0.,0.,.12}; bool ziet=true; const double lang=Lang(blik-hem); for(double s=.05;s<lang && ziet;s+=.05) ziet=h.Vrij(hem+(blik-hem)*(s/lang));
            if(!ziet) continue;
            best=prijs; er=true; p.x=HomeX+x; p.y=HomeY+y; p.z=vloer; p.yaw=std::atan2(a.y-y,a.x-x);
        }
    }
    return er;
}

void Kern::Uit(Game& g)
{
    Pose& p=g.fleet[Foot]; Pose naar=kwam; if(!Uitstap(g,naar)) naar=kwam;
    p=naar; p.speed=p.vz=p.pitch=p.bank=0.; g.airborne=false; g.swim=false; if(!g.klein.on) g.safe=p; else if(g.klein.in) { g.klein.in->lijf=klein::Lijf{}; }
    g.speelkamer.rijdt=false; Rit().rust=true; uit=0.; ++wissels; g.sound=Cue::Star;
}
}

// ---- What the game calls ------------------------------------------------------------------------------------------------------------------
using speelkamer::Kern;
Speelkamer::Speelkamer()=default; Speelkamer::~Speelkamer()=default; Speelkamer::Speelkamer(Speelkamer&& s) noexcept=default; Speelkamer& Speelkamer::operator=(Speelkamer&& s) noexcept=default;
Speelkamer::Speelkamer(const Speelkamer& s):rijdt(s.rijdt),eigen(s.eigen),kern(s.kern?std::make_unique<Kern>(*s.kern):nullptr) {}
Speelkamer& Speelkamer::operator=(const Speelkamer& s) { if(this!=&s) { rijdt=s.rijdt; eigen=s.eigen; kern=s.kern?std::make_unique<Kern>(*s.kern):nullptr; } return *this; }
bool Speelkamer::Groot() const { return kern && (kern->op>0. || kern->legt); }

void Speelkamer::Step(Game& g,const Control& c,double dt)
{
    if(g.active!=Foot) eigen=g.model[size_t(g.active)];
    const Pose& p=g.Player(); const double ver=std::hypot(p.x-HomeX,p.y-HomeY);
    if(!kern) { if(ver>70.) return; kern=std::make_unique<Kern>(); kern->Begin(); }
    Kern& k=*kern; if(!k.Klaar()) return;
    if(rijdt && g.active!=Foot) Off();
    if(rijdt) {
        racebaan::Hand h; h.gas=std::clamp(c.go,0.,1.); h.rem=std::clamp(c.brake,0.,1.); h.stuur=std::clamp(c.steer,-1.,1.); h.snel=c.boost; h.hop=c.jump; k.sinds+=dt;
        // The great one is still on its way: the launcher waits until there is a road.
        if(k.welke==speelkamer::Grote && k.op<.35) h=racebaan::Hand{};
        k.Rit().Stap(k.Baan(),*k.werk->huis,h,dt); k.Zit(g);
    } else {
        k.uit+=dt; if(k.uit<9. && k.gezet[size_t(k.welke)]) k.Rit().Stap(k.Baan(),*k.werk->huis,racebaan::Hand{},dt);
        // Its box again: after a while without him, when he leaves the house, or when the course for a mouse needs the room.
        if(k.legt && (k.uit>150. || ver>60. || (g.klein.on && g.klein.doel<.5))) { k.legt=false; k.gezet[speelkamer::Grote]=false; }
    }
    k.op=k.legt?std::min(1.,k.op+dt/2.2):std::max(0.,k.op-dt/1.4);
}

bool Speelkamer::Use(Game& g)
{
    if(!kern) return false;
    if(rijdt) { kern->Uit(g); return true; }
    const int w=kern->Bij(g); if(w<0) return false;
    kern->In(g,w); return true;
}
void Speelkamer::Drop(Game& g) { if(rijdt && kern) kern->Uit(g); rijdt=false; }
void Speelkamer::Off() { if(rijdt && kern) { kern->Rit().rust=true; kern->uit=0.; ++kern->wissels; } rijdt=false; }

bool Speelkamer::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    using namespace speelkamer; constexpr double Mx=HomeX+Poppenhuis.x,My=HomeY+Poppenhuis.y,Mz=HomeZ+Poppenhuis.z;
    const double dx=std::abs(x-Mx),dy=std::abs(y-My); if(dx>3. || dy>3. || z>Mz+PopHoog || z+tall<Mz) return false;
    const auto ver=[](double ax,double ay) { const double u=ax-PopX,v=ay-PopY; return std::max(u,v)<0.?std::max(u,v):std::hypot(std::max(0.,u),std::max(0.,v)); };      // below zero: how deep inside
    const double nu=ver(dx,dy); if(nu>=radius) return false;
    if(from) { const double was=ver(std::abs(from->x-Mx),std::abs(from->y-My)); if(was<radius && nu>=was-1.e-9) return false; }
    return true;
}
}
