#include "IslandSim.h"
#include "IslandKleinIn.h"
#include "IslandThuisRules.h"
#include <algorithm>
#include <cmath>

// Tiny and gigantic with somebody else: each sees the other on his own size, and a giant takes his friend in the palm of his hand. The one who is carried
// decides everything about himself: he is asked, he says yes, he sits there. One number (the size) and one hand travel along. See IslandKleinIn.h.
namespace island
{
namespace klein
{
namespace
{
constexpr double Half4=3.14159265358979323846;
enum Zegt : uint32_t { Pakt=1, Zet=2 };                    // told once: I take you in my hand; I put you down
double Zacht4(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
P3 Meng(const P3& a,const P3& b,double k) { return {a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,a.z+(b.z-a.z)*k}; }
P3 Recht4(const P3& a) { const double l=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); return l>.2?P3{a.x/l,a.y/l,a.z/l}:P3{1.,0.,0.}; }
double Weg4(const P3& a,const P3& b) { return std::hypot(std::hypot(a.x-b.x,a.y-b.y),a.z-b.z); }
bool Lees(const std::string& bytes,Vriend& v)
{
    Unbag u(bytes); const uint32_t vlag=u.Byte(); v.maat=std::pow(2.,std::clamp(u.Fix(.001,2),-5.,4.5)); v.at.x=u.Fix(.002,3); v.at.y=u.Fix(.002,3); v.at.z=u.Fix(.002,3); v.yaw=u.Fix(.0005,2);
    v.kan=vlag&1; v.vast=vlag&2; v.til=u.Byte()/255.; const int bij=int(u.Byte()); v.bij=bij>0 && bij<=8?bij-1:-1; v.hand.x=v.at.x+u.Fix(.002,2); v.hand.y=v.at.y+u.Fix(.002,2); v.hand.z=v.at.z+u.Fix(.002,2);
    v.wat=int(u.Byte()); if(v.wat) { const uint32_t n=u.Byte(); v.nr=int(n&7); v.stand=int(n>>3&3); v.los=n&32; v.goud=n&64; v.getal=u.Fix(.002,3); for(P3* q:{&v.ahead,&v.up}) { q->x=u.Fix(.008,1); q->y=u.Fix(.008,1); q->z=u.Fix(.008,1); } } return u.ok;
}
}

// Where a giant holds what he carries, seen from his feet. `v`: whoever it is, as he is seen here.
P3 Samen1::Handen(const Vriend& v) const { return v.hand; }

const Vriend* Samen1::Op(int wat,int nr) const { for(const Vriend& v:al) if(v.is && v.wat==wat && (nr<0 || v.nr==nr)) return &v; return nullptr; }
bool Samen1::Muizen(const Game& g) const { const Pose& p=g.fleet[Foot]; if(!OpKaart(p.x,p.y)) return false; for(const Vriend& v:al) if(v.is && v.maat<.5 && OpKaart(v.at.x,v.at.y)) return true; return false; }
bool Samen1::Zetel(const Game& g,int i,P3& at) const
{
    const Vriend& v=al[size_t(i)]; const Wereld& w=*g.klein.in; const bool slak=v.wat==OpIets+Zit1::Slak; if(!slak && v.wat!=OpIets+Zit1::Trein) return false;
    double w1=0.,x,y; P3 q; if(slak) q=w.tuin.Bank(w1); else { q=w.huis.Dak(); Thuis::Rail(w.huis.trein-.175,x,y,w1); }
    if(Weg4(q,v.at)>1.5) return false;                      // nobody is near enough for it to have come along here
    const double naast=w.zit.op!=(slak?Zit1::Slak:Zit1::Trein)?0.:(g.words.me<i?1.:-1.)*(slak?.017:.022); at={q.x-naast*std::sin(w1),q.y+naast*std::cos(w1),q.z}; return true;
}
bool Samen1::Anders() const { for(const Vriend& v:al) if(v.is && std::abs(v.maat-1.)>.01) return true; return false; }

int Samen1::Bij(const Game& g) const
{
    // With nothing in his hands, and before his feet somebody who fits in one: a giant and his friend, or his father and a mouse.
    const Klein& k=g.klein; if(!g.words.on || houdt>=0 || g.active!=Foot || k.Muisje()) return -1;
    if(!VaderPakt && !k.on) return -1;
    if(k.on?k.in->wissel.bezig || k.in->reus.wagen>=0 || bij>=0:g.Hauled() || g.airborne || g.swim) return -1;
    const Pose& p=g.fleet[Foot]; const double maat=k.size; int best=-1; double near=maat>2.?VoetLang+7.:1.5; for(int i=0;i<8;i++) { const Vriend& v=al[size_t(i)]; if(!v.is || !v.kan || v.maat*Past>maat || v.bij>=0) continue; const double d=std::hypot(v.at.x-p.x,v.at.y-p.y); if(d<near && std::abs(v.at.z-p.z-(maat>2.?0.:.5))<(maat>2.?8.:1.)) { near=d; best=i; } } return best;
}

bool Samen1::Use(Game& g)
{
    if(houdt>=0) { g.words.Tell(Topic::Klein,Bag().Byte(Zet).bytes,houdt); g.sound=Cue::Switch; return true; }
    const int i=Bij(g); if(i<0) return false;
    g.words.Tell(Topic::Klein,Bag().Byte(Pakt).bytes,i); gevraagd=1.2; g.sound=Cue::Switch; return true;
}

// He lets himself be taken: on his own size too, then nothing about him changes except that something carries him.
void Samen1::Mee(Game& g,int wie)
{
    Klein& k=g.klein; if(bij>=0 || g.active!=Foot || !k.in || k.in->wissel.bezig || wie<0 || wie>=8 || !al[size_t(wie)].is || al[size_t(wie)].maat<Past*k.size) return;
    if(!k.on) { if(g.Hauled() || g.airborne) return; k.on=true; k.size=k.doel=1.; ++k.wissels; k.in->klok=0.; k.in->lijf=Lijf{}; k.in->rit.vers=k.in->beesten.vers=k.in->huis.vers=true; }
    if(k.in->rit.in>=0) { k.in->rit.Uitstap(g); }
    k.in->rit.lijn=-1;
    const Pose& p=g.fleet[Foot]; bij=wie; til=0.; omlaag=false; van={p.x,p.y,p.z}; yaw=p.yaw; kijkt=6.; ++gepakt; Zit1& z=k.in->zit; z=Zit1{}; z.op=Zit1::Hand; z.nr=wie; z.at=van; z.staat=true; g.airborne=g.swim=false;
}

// Off his hand. High up he floats down with his dandelion; near the ground he stands.
void Samen1::Los(Game& g)
{
    if(bij<0) return;
    bij=-1; omlaag=false; Klein& k=g.klein; Zit1& z=k.in->zit; z=Zit1{}; Pose& p=g.fleet[Foot]; Lijf& l=k.in->lijf; l=Lijf{}; p.speed=p.vz=0.; const Voel v=Feel(g,p.x,p.y,p.z,k.size);
    if(v.floor>-1e8 && p.z-v.floor<.5*k.size) { p.z=v.floor; if(k.doel==1.) k.Off(); return; }
    l.grond=false; l.vz=1.; l.doet=Doet::Zweeft;
}

// Sitting in his hand: his place follows the hand as it is seen here; first from the ground up to it.
bool Samen1::Draag(Game& g,Zit1& z,double dt)
{
    const Vriend& v=al[size_t(bij)]; const Klein& k1=g.klein; if(!v.is || !v.vast || v.maat<Past*.7*k1.size || g.active!=Foot) { Los(g); return false; }
    til=Approach(til,omlaag?0.:1.,dt/(omlaag?1.5:1.7)); kijkt=std::max(0.,kijkt-dt);
    if(omlaag && til<=0.) { Pose& p=g.fleet[Foot]; p.x=van.x; p.y=van.y; p.z=van.z; Los(g); return false; }
    const double k=Zacht4(til),op=Zacht4(til*1.5); const P3 h=Handen(v); z.at={van.x+(h.x-van.x)*k,van.y+(h.y-van.y)*k,van.z+(h.z-van.z)*op};
    // He looks up at the face of whoever holds him; when the giant goes for a walk he looks where they go.
    const double snel=dt>0. && was.x!=0.?std::hypot(v.at.x-was.x,v.at.y-was.y)/dt:0.; was=v.at; gang+=(std::min(30.,snel)-gang)*(1.-std::exp(-dt*1.5)); if(gang>2.) kijkt=std::min(kijkt,.6);
    const double doel=kijkt>0.?Wrap(v.yaw+Half4):v.yaw; yaw=Wrap(yaw+std::clamp(Wrap(doel-yaw),-dt*2.2,dt*2.2)); z.ahead={std::cos(yaw),std::sin(yaw),0.}; z.up={0.,0.,1.}; z.v=0.; z.lang=3.6*g.klein.size; z.hoog=1.5*g.klein.size; z.staat=true;
    z.naar+=((kijkt>0. && til>.35?1.:0.)-z.naar)*(1.-std::exp(-dt*2.)); z.doel={v.at.x+.06*v.maat*std::cos(v.yaw),v.at.y+.06*v.maat*std::sin(v.yaw),v.at.z+1.13*v.maat};
    Pose& p=g.fleet[Foot]; p.x=z.at.x; p.y=z.at.y; p.z=z.at.z; p.yaw=yaw; p.speed=p.vz=0.; Lijf& l=g.klein.in->lijf; l.doet=Doet::Zit; l.v=0.; l.grond=true; g.motion.gait=0.; return true;
}

void Samen1::Step(Game& g,double dt)
{
    const Klein& k=g.klein; Wereld& in=*k.in; const Pose& p=g.fleet[Foot]; gevraagd=std::max(0.,gevraagd-dt);
    for(Words::Word w;g.words.Take(Topic::Klein,w);) {
        Unbag u(w.bytes); const uint32_t wat=u.Byte(); if(!u.ok || w.who<0 || w.who>=8) continue;
        if(wat==Pakt) Mee(g,w.who);
        else if(wat==Zet && bij==w.who && !omlaag) {
            // Down before his feet, on a place where one can stand.
            const Vriend& v=al[size_t(bij)]; const bool groot=v.maat>2.; const double r=groot?VoetLang+2.:0.; P3 q{v.at.x+r*std::cos(v.yaw),v.at.y+r*std::sin(v.yaw),v.at.z+.5};
            // From the hand of his father: on the table, the bed, the window sill, on whatever is under that hand; and on the floor when there is nothing.
            if(!groot) { q={v.hand.x+.12*std::cos(v.yaw),v.hand.y+.12*std::sin(v.yaw),v.hand.z}; if(const Voel f=Feel(g,q.x,q.y,q.z-.02,k.size);f.floor>-1e8) q.z=f.floor; }
            q=Zoek(g,q,k.size,false); if(k.size>.5) q.z=g.Floor(q.x,q.y,q.z+1.); else { const Voel f=Feel(g,q.x,q.y,q.z+.5,k.size); if(f.floor>-1e8) q.z=f.floor; }
            omlaag=true; van=q; kijkt=0.;
        }
    }
    houdt=-1;
    for(int i=0;i<8;i++) {
        Vriend& v=al[size_t(i)]; const Words::Shown *a=nullptr,*b=nullptr; double u=0.; if(i==g.words.me || !g.words.Two(Topic::Klein,i,a,b,u)) { v.is=false; continue; }
        Vriend q,r; if(!Lees(a->bytes,q) || !Lees(b->bytes,r)) { v.is=false; continue; }
        if(Weg4(q.at,r.at)>40.) { u=1.; }
        v=r; v.is=true; v.at=Meng(q.at,r.at,u); v.hand=Meng(q.hand,r.hand,u); v.maat=q.maat+(r.maat-q.maat)*u; v.til=q.til+(r.til-q.til)*u; v.yaw=Wrap(q.yaw+Wrap(r.yaw-q.yaw)*u);
        if(r.wat && q.wat==r.wat && q.nr==r.nr) { v.ahead=Recht4(Meng(q.ahead,r.ahead,u)); v.up=Recht4(Meng(q.up,r.up,u)); if(std::abs(r.getal-q.getal)<1.5) v.getal=q.getal+(r.getal-q.getal)*u; } else if(r.wat) { v.ahead=Recht4(r.ahead); v.up=Recht4(r.up); }
        // Where he walks comes along another line, that runs a little ahead of this one or behind it: his hand goes with the figure that is drawn, or whoever sits in it floats beside it as he walks.
        if(const auto& f=g.company.all[size_t(i)]; f.here && !f.rides && !f.guest && v.maat>.5 && std::hypot(f.x-v.at.x,f.y-v.at.y)<(v.maat>2.?14.:3.)) {
            const double w=Wrap(f.yaw-v.yaw),c=std::cos(w),s=std::sin(w),hx=v.hand.x-v.at.x,hy=v.hand.y-v.at.y; v.at.x=f.x; v.at.y=f.y; v.yaw=f.yaw; v.hand.x=f.x+hx*c-hy*s; v.hand.y=f.y+hx*s+hy*c;
        }
        if(v.bij==g.words.me && v.bij>=0 && !k.Muisje()) { houdt=i; g.company.all[size_t(i)].solid=0.; }      // whoever sits in his hand does not push him aside
    }
    // The feet of a giant beside him: he slides aside, softly and in time.
    if(!k.Reus() && bij<0 && g.active==Foot && (k.on || !g.Hauled())) for(const Vriend& v:al) if(v.is && v.maat>3.) {
        const double c=std::cos(v.yaw),s=std::sin(v.yaw),dx=p.x-v.at.x,dy=p.y-v.at.y,m=v.maat/Reuzig,f=dx*c+dy*s,w=dy*c-dx*s,rl=VoetLang*m+.5,rb=VoetBreed*m+.5; if(std::abs(f)>rl || std::abs(w)>rb || std::abs(p.z-v.at.z)>2.) continue;
        const double weg=std::min((rb-std::abs(w)),dt*14.)*(w<0.?-1.:1.); Pose& q=g.fleet[Foot]; const double x=q.x-weg*s,y=q.y+weg*c; const Voel t=Feel(g,x,y,q.z,k.size); if(t.deep<.05) { q.x=x; q.y=y; }
    }
    // What the others see of him: always while he is another size, and also when somebody else is.
    if((toon-=dt)>0. || (!k.on && !Anders())) return;
    toon=k.on || houdt>=0?.04:.2; const P3 h=k.Muisje()?P3{p.x,p.y,p.z}:in.reus.Hand(g); const bool kan=g.active==Foot && bij<0 && (k.on?!in.wissel.bezig:!g.Hauled()),vast=g.active==Foot && !k.Muisje() && bij<0 && (k.on || (!g.Hauled() && !g.swim));
    // What carries him: his toy car, a thread, a beetle, the bus. The other one sees the very same thing under him.
    const Rit& r=in.rit; const Zit1& z=in.zit; const int wat=!k.Muisje() || g.active!=Foot?0:r.in>=0?int(OpAuto):r.lijn>=0?int(OpLijn):z.op!=Zit1::Niets && z.op!=Zit1::Hand?OpIets+z.op:0; Bag zak;
    if(wat) {
        const Auto1& a=r.autos[0]; const bool wagen=wat==OpAuto; const P3 ah=wagen?a.ahead:wat==OpLijn?P3{std::cos(p.yaw),std::sin(p.yaw),0.}:z.ahead,op=wagen?a.up:wat==OpLijn?P3{0.,0.,1.}:z.up;
        const uint32_t nr=uint32_t(wagen?a.kleur:wat==OpLijn?r.lijn:std::max(0,z.nr))&7u,vlag=wagen?(a.los?32u:0u)|(k.knopen+1u==1u<<Knopen().size()?64u:0u)|(uint32_t(r.race.stand)&3u)<<3:0u;
        zak.Byte(uint32_t(wat)).Byte(nr|vlag).Fix(wagen?r.race.ver[0]:wat==OpIets+Zit1::Slak?in.tuin.slak:wat==OpIets+Zit1::Trein?in.huis.trein:0.,.002,3); for(const P3& q:{ah,op}) zak.Fix(q.x,.008,1).Fix(q.y,.008,1).Fix(q.z,.008,1);
    } else zak.Byte(0);
    g.words.Show(Topic::Klein,Bag().Byte((kan?1u:0u)|(vast?2u:0u)).Fix(std::log2(std::max(.02,k.size)),.001,2).Fix(p.x,.002,3).Fix(p.y,.002,3).Fix(p.z,.002,3).Fix(Wrap(p.yaw),.0005,2).Byte(uint32_t(til*255.+.5)).Byte(uint32_t(bij+1)).Fix(h.x-p.x,.002,2).Fix(h.y-p.y,.002,2).Fix(h.z-p.z,.002,2).bytes+zak.bytes);
}
}

double Klein::Van(int friend1) const { if(!in || friend1<0 || friend1>=8) return 1.; const auto& v=in->samen.al[size_t(friend1)]; return v.is?v.maat:1.; }
}
