#include "IslandSim.h"
#include "IslandKleinIn.h"
#include "IslandThuisRules.h"
#include <algorithm>
#include <cmath>

// His house for a boy of eight centimetres, on foot: the piano under his shoes, the train that stops for him on its shelf, half a walnut to sail in,
// and twelve golden buttons for whoever looks well. See IslandKleinIn.h.
namespace island
{
namespace klein
{
namespace
{
constexpr double Om=3.14159265358979323846;
// The keyboard, metres of the house: the white keys lie side by side along y, the highest at the largest y.
constexpr double ToetsX0=9.60,ToetsX1=9.87,ToetsY=-4.05,ToetsBreed=.025,ToetsZ=.714;
double Zacht2(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
}

const std::vector<Liedje>& Liedjes()
{
    // Steps from do, and how long each sounds in eighths. The key that shines is the next one.
    static const std::vector<Liedje> all={
        {"klokjes",{2,2,2, 2,2,2, 2,4,0,1,2, 3,3,3,3,3,2,2,2, 4,4,3,1,0},{2,2,4, 2,2,4, 2,2,3,1,6, 2,2,3,1,2,2,2,2, 2,2,2,2,6}},
        {"kortjakje",{0,0,4,4,5,5,4, 3,3,2,2,1,1,0},{2,2,2,2,2,2,4, 2,2,2,2,2,2,6}},
        {"vader-jacob",{0,1,2,0, 0,1,2,0, 2,3,4, 2,3,4, 4,5,4,3,2,0, 0,-3,0},{2,2,2,2, 2,2,2,2, 2,2,4, 2,2,4, 1,1,1,1,2,2, 2,2,6}}};
    return all;
}

int Huis1::Toets(const P3& p)
{
    const double x=p.x-HomeX,y=p.y-HomeY,z=p.z-HomeZ; if(x<ToetsX0 || x>ToetsX1 || z<ToetsZ-.03 || z>ToetsZ+.10) return -1;
    const int k=int(std::floor((ToetsY-y)/ToetsBreed)); return k>=0 && k<52?k:-1;
}

void Huis1::Klink(Rit& r,int toets,double hard)
{
    if(toets<0 || toets>=52) return;
    r.toets=toets; ++r.toetsen; r.luid=hard; r.lampen[size_t(toets)]=1.f; klonk=0.;
}

// Every key he steps on sounds. After a while one begins to shine: whoever runs to it, and then to the next, plays a song.
void Huis1::Piano(Rit& r,const P3& p,bool grond,double dt)
{
    const int k=Toets(p); klonk+=dt; const auto& all=Liedjes(); const Liedje& l=all[size_t(lied)%all.size()]; const int n=int(l.toon.size());
    const auto toon=[&](int i) { return Do-l.toon[size_t(i)]; };
    // What still has to sound by itself: the same note once more, or at the end the whole song.
    if(speelt>=0) {
        if((wacht-=dt)<=0.) {
            if(speelt>=tot) { speelt=-1; if(tot==n && heel) { heel=false; feest=0.; ++gespeeld; noot=0; ++lied; } }
            else { Klink(r,toon(speelt),.9); wacht=l.lang[size_t(speelt)]*(heel?.135:.17); ++speelt; }
        }
    }
    feest+=dt; if(k<0) { onder=-1; if((weg+=dt)>6. && !heel) { noot=0; speelt=-1; } return; }
    weg=0.;
    const bool nieuw=grond && (k!=onder || !stond); stond=grond; if(grond) onder=k;
    if(heel) return;                                       // it plays by itself now: he may dance on it
    if(nieuw) {
        ++gelopen;
        if(noot<n && gelopen>4 && k==toon(noot)) {
            // Right: it sounds, and the same one again as often as the song has it there.
            Klink(r,k,1.); int m=noot+1; while(m<n && l.toon[size_t(m)]==l.toon[size_t(noot)]) ++m;
            speelt=noot+1; tot=m; wacht=l.lang[size_t(noot)]*.17; noot=m; ++goed;
            if(noot>=n) { heel=true; speelt=0; tot=n; wacht=1.3; }
        } else Klink(r,k,noot>0?.30:.62);
    }
    if(noot<n && gelopen>4) { float& licht=r.lampen[size_t(toon(noot))]; licht=std::max(licht,float(.62+.38*std::sin(klok*7.))); }
}

int Huis1::Schijnt() const { const auto& all=Liedjes(); const Liedje& l=all[size_t(lied)%all.size()]; return gelopen>4 && !heel && onder>=0 && noot<int(l.toon.size())?Do-l.toon[size_t(noot)]:-1; }

// ---- The train on the shelf round his room. Whoever draws the house says where it is; here it is only told when to wait for him.
P3 Huis1::Dak() const
{
    double x,y,w; Thuis::Rail(trein-.175,x,y,w); return {HomeX+x,HomeY+y,HomeZ+Thuis::RailZ+.222};
}
bool Huis1::BijTrein(const P3& p) const
{
    if(trein<0. || p.z<HomeZ+8.55 || p.z>HomeZ+9.2) return false;
    for(double achter:{0.,.17,.475,.88,1.285}) { double x,y,w; Thuis::Rail(trein-achter,x,y,w); if(std::hypot(HomeX+x-p.x,HomeY+y-p.y)<.45) return true; }
    return false;
}
void Huis1::Spoor(const Game& g,const Control& c,const Zit1& zit,double dt)
{
    if(trein<0.) return;
    if(const Vriend* v=g.words.on?g.klein.in->samen.Op(OpIets+Zit1::Trein):nullptr; v && (zit.op!=Zit1::Trein || int(v-g.klein.in->samen.al.data())<g.words.me)) { double ga=v->getal-trein; if(ga<-1.) ga+=Thuis::Around(); pas+=(std::clamp(ga/std::max(1e-6,dt),0.,4.)-pas)*(1.-std::exp(-dt*6.)); trein=v->getal; return; }      // a friend rides it
    double wil=.8; floot+=dt; const Pose& p=g.fleet[Foot];
    if(zit.op==Zit1::Trein) { const double gas=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.); wil=gas<-.1?0.:gas>.1?(c.boost?3.0:2.0):.8; if(c.horn && floot>.9) { floot=0.; ++toet; } }
    else if(p.z>HomeZ+8.55 && p.z<HomeZ+9.2) {
        // Somebody stands beside the rails: it comes, slows down, and waits with its engine beside him.
        double ver=1e9; for(double s=-.3;s<3.;s+=.05) { double x,y,w; Thuis::Rail(trein+s,x,y,w); if(std::hypot(HomeX+x-p.x,HomeY+y-p.y)<.42) { ver=s; break; } }
        if(ver<1e8 && gewacht<14.) { wil=ver<.05?0.:std::clamp(ver*1.1,.12,.8); if(wil==0.) gewacht+=dt; } else if(ver>1e8) gewacht=0.;
    } else gewacht=0.;
    pas+=(wil-pas)*(1.-std::exp(-dt*(wil<pas?4.:1.6))); if(wil==0. && pas<.02) pas=0.; trein=std::fmod(trein+pas*dt,Thuis::Around());
}

// ---- Half a walnut with a leaf for a sail.
const std::vector<Water1>& Wateren()
{
    static const std::vector<Water1> all={{{"bad",-2.80,10.62,5.575,true},1.12,true},{{"zwembad",20.32,1.6,-.10,true},0.,false}};
    return all;
}
double Bad(double x,double y) { return std::hypot(x-HomeX+3.35,y-HomeY-10.95)<1.18?HomeZ+5.575:-1.e9; }

void Huis1::Boten(const Game& g,int zijn,const Control& c,double dt)
{
    if(vers) { vers=false; for(size_t i=0;i<boten.size();i++) { Boot1 b; b.thuis=b.at=Wateren()[i].plek.Echt(); b.yaw=b.yaw0=i?0.:-.6; boten[i]=b; } }
    for(size_t i=0;i<boten.size();i++) {
        Boot1& b=boten[i]; const Water1& w=Wateren()[i]; const Pose& p=g.fleet[Foot]; if(int(i)!=zijn && std::hypot(p.x-b.at.x,p.y-b.at.y)>16. && std::abs(b.v)<.01) continue;
        if(const Vriend* vr=g.words.on?g.klein.in->samen.Op(OpIets+Zit1::Boot,int(i)):nullptr; vr && int(i)!=zijn) { b.yaw=std::atan2(vr->ahead.y,vr->ahead.x); const P3 q{vr->at.x+.022*std::cos(b.yaw),vr->at.y+.022*std::sin(b.yaw),vr->at.z-.012}; const double ver=std::hypot(q.x-b.at.x,q.y-b.at.y); b.v=ver<.3?b.v+(ver/std::max(1e-6,dt)-b.v)*(1.-std::exp(-dt*6.)):0.; b.at=q; b.neus=std::asin(std::clamp(vr->ahead.z,-.9,.9)); b.helt=std::atan2(vr->up.x*std::sin(b.yaw)-vr->up.y*std::cos(b.yaw),std::max(.1,vr->up.z)); b.t+=dt; continue; }
        const bool vaart=int(i)==zijn; const double gas=vaart?std::clamp(c.go,0.,1.)-.5*std::clamp(c.brake,0.,1.):0.,stuur=vaart?std::clamp(c.steer,-1.,1.):0.; b.t+=dt;
        const double top=(c.boost && vaart?1.05:.66)*(w.schuim && b.schuim>.3?.62:1.); b.v=Approach(b.v,gas*top,dt*(std::abs(gas)>.05?.75:.30)); b.dwars*=std::exp(-dt*2.2);
        b.vw+=(stuur*(1.0+1.1*std::min(1.,std::abs(b.v)/.5))*(b.v<-.02?-1.:1.)-b.vw)*(1.-std::exp(-dt*3.2)); const double was=b.yaw; b.yaw=Wrap(b.yaw+b.vw*dt); b.dwars-=b.v*std::sin(Wrap(b.yaw-was))*.8;
        double x=b.at.x+(std::cos(b.yaw)*b.v-std::sin(b.yaw)*b.dwars)*dt,y=b.at.y+(std::sin(b.yaw)*b.v+std::cos(b.yaw)*b.dwars)*dt,nx=0.,ny=0.; const double vlak=w.plek.Echt().z;
        // The sides of the tub, the duck, the mountain of foam: it bumps softly. Low foam it goes over.
        Voel v; const Vorm1 vorm{.068,.095,.13,Muis}; for(int k=0;k<5;k++) { v=FeelAls(g,x,y,vlak-.015,vorm); if(v.deep<=1e-7) break; x+=v.nx*v.deep; y+=v.ny*v.deep; nx+=v.nx*v.deep; ny+=v.ny*v.deep; }
        if(w.schuim) { const double cx=HomeX-3.35,cy=HomeY+10.95,d=std::hypot(x-cx,y-cy); if(d>w.straal-.07) { const double k=(w.straal-.07)/d; nx-=(x-cx)*(1.-k); ny-=(y-cy)*(1.-k); x=cx+(x-cx)*k; y=cy+(y-cy)*k; } }
        else for(const Basin& q:g.basins) if(std::abs(b.thuis.x-q.x)<q.halfX+.5 && std::abs(b.thuis.y-q.y)<q.halfY+.5) { const double qx=std::clamp(x,q.x-q.halfX+.08,q.x+q.halfX-.08),qy=std::clamp(y,q.y-q.halfY+.08,q.y+q.halfY-.08); nx+=qx-x; ny+=qy-y; x=qx; y=qy; }
        if(v.deep>.03) { x=b.at.x; y=b.at.y; b.v*=-.3; }
        if(const double n=std::hypot(nx,ny);n>1e-7) { const double hard=-(std::cos(b.yaw)*nx+std::sin(b.yaw)*ny)/n*b.v; if(hard>.10) { if(b.klap<=0.) { ++b.botst; b.klap=.6; } b.v*=hard>.6*std::abs(b.v)?-.35:.8; } }
        b.klap=std::max(0.,b.klap-dt); b.at.x=x; b.at.y=y; const double op=std::max(0.,v.floor-vlak); b.schuim+=((op>.004?1.:0.)-b.schuim)*(1.-std::exp(-dt*6.));
        const double goal=vlak+std::min(op,.095)*.8+.0035*std::sin(b.t*2.1)+.002*std::sin(b.t*3.3); b.at.z=b.at.z<vlak-.2?goal:b.at.z+(goal-b.at.z)*(1.-std::exp(-dt*9.));
        b.helt+=(std::clamp(-b.vw*b.v*.35,-.30,.30)+.045*std::sin(b.t*1.7)-b.helt)*(1.-std::exp(-dt*4.)); b.neus+=(std::clamp(b.v*.10,-.05,.10)+.03*std::sin(b.t*2.3+1.)-b.neus)*(1.-std::exp(-dt*4.));
        // Left behind it drifts home.
        if(!vaart) { const double tx=b.thuis.x-b.at.x,ty=b.thuis.y-b.at.y,d=std::hypot(tx,ty); if(d>.05 && std::hypot(p.x-b.at.x,p.y-b.at.y)>1.5) { b.at.x+=tx/d*std::min(d,.12*dt); b.at.y+=ty/d*std::min(d,.12*dt); } }
    }
}
int Huis1::BijBoot(const P3& p) const
{
    if(vers) return -1;
    int best=-1; double near=.30; for(size_t i=0;i<boten.size();i++) { const Boot1& b=boten[i]; const double d=std::hypot(p.x-b.at.x,p.y-b.at.y); if(!(bezet>>i&1) && d<near && std::abs(p.z-b.at.z)<.32) { near=d; best=int(i); } } return best;
}
P3 Huis1::Bank(int nr) const { const Boot1& b=boten[size_t(nr)]; return {b.at.x-.022*std::cos(b.yaw),b.at.y-.022*std::sin(b.yaw),b.at.z+.012}; }

void Huis1::Toe(const Game& g,double dt) { klok+=dt; gevonden+=dt; Spoor(g,Control{},Zit1{},dt); Boten(g,-1,Control{},dt); }
void Huis1::Step(Game& g,const Control& c,Rit& r,const Zit1& zit,double dt)
{
    klok+=dt; gevonden+=dt; const Pose& p=g.fleet[Foot]; const P3 hier{p.x,p.y,p.z};
    bezet=0; if(g.words.on) for(int i=0;i<2;i++) if(g.klein.in->samen.Op(OpIets+Zit1::Boot,i)) bezet|=1<<i;
    Spoor(g,c,zit,dt); Boten(g,zit.op==Zit1::Boot?zit.nr:-1,c,dt);
    if(!r.Bezig() && zit.op==Zit1::Niets) Piano(r,hier,g.klein.in->lijf.grond,dt); else { onder=-1; if(speelt>=0 && !heel) speelt=-1; }
    // The golden buttons: whoever comes near one has it.
    const auto& all=Knopen(); for(size_t i=0;i<all.size();i++) { if(g.klein.knopen>>i&1u) continue; const P3& q=all[i]; if(std::hypot(p.x-q.x,p.y-q.y)<.095 && std::abs(p.z+.03-q.z)<.13) { g.klein.knopen|=1u<<i; laatst=int(i); gevonden=0.; ++raak; g.sound=Cue::Star; } }
}

// How far a button that he just found has flown up, turning: 0 to 1.
double Huis1::Vlucht() const { return Zacht2(gevonden/1.1); }
}
}
