// The island of blocks in the game: his feet on it (the rules are in IslandBlokLoop.cpp), the ground and the walls it gives to whatever he rides, the two gates, and
// the way out when he presses R. IslandBlok.h says what the rest of the game may ask.
#include "IslandSim.h"
#include "IslandTred.h"
#include "IslandBlokWereld.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr double Pi2=6.283185307179586;
double Klem(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Om(double a) { return a-Pi2*std::floor(a/Pi2+.5); }
int Vl(double v) { return int(std::floor(v)); }

// Is there anything of the island this near? In the open sea beside it he swims as everywhere.
bool Vlakbij(const Grond& g,double x,double y,double z,int r)
{
    if(z>1.5) return true;
    for(int k=std::max(0,Vl(z-Onder)-2);k<=Vl(z-Onder)+3;k++) for(int j=Vl(y)-r;j<=Vl(y)+r;j++) for(int i=Vl(x)-r;i<=Vl(x)+r;i++) if(g.At(i,j,k)) return true;
    return false;
}

// The nearest place under the open sky where he can stand, or where a ride has room: a flat bit of ground, dry, and no top of a tree.
bool Buiten(const Grond& g,double x,double y,double z,int half,double& ux,double& uy,double& uz)
{
    const int ci=Vl(x),cj=Vl(y); double beste=1.e9;
    const auto top=[&](int i,int j) { for(int k=Hoog-1;k>=0;k--) if(const uint8_t s=g.At(i,j,k)) { const Aard& a=Van(s); if(a.vorm==Vorm::Kruis || a.vorm==Vorm::Plat) continue; return a.vorm==Vorm::Nat || a.vorm==Vorm::Loof || a.vorm==Vorm::Paal || k<Vloed-1?-99.:Onder+k+a.Top(); } return -99.; };
    for(int r=0;r<Breed && r<=beste;r++) for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i+=(std::abs(j)==r || r==0)?1:2*r) {
        const double h=top(ci+i,cj+j); if(h<-50.) continue;
        const double d=std::hypot(double(i),double(j))+.35*std::abs(h-z); if(d>=beste) continue;
        bool vlak=true; for(int b=-half;b<=half && vlak;b++) for(int a=-half;a<=half && vlak;a++) vlak=std::abs(top(ci+i+a,cj+j+b)-h)<.55;
        if(vlak) { beste=d; ux=ci+i+.5; uy=cj+j+.5; uz=h; }
    }
    return beste<1.e8;
}
double Langs(const Doorgang& d,const Pose& p) { return (p.x-d.x)*std::cos(d.yaw)+(p.y-d.y)*std::sin(d.yaw); }
double Opzij(const Doorgang& d,const Pose& p) { return (p.y-d.y)*std::cos(d.yaw)-(p.x-d.x)*std::sin(d.yaw); }
}

const Doorgang& Tuin() { static const Doorgang d{HomeX-52.6,HomeY,HomeZ,0.,2.5,5.}; return d; }             // on the little lawn across the fountain, straight before his front door (Tools/house/plein.py, LAWNS)
const Doorgang& Hier() { static const Doorgang d{HoekX+38.5,HoekY+84.5,9.,0.,3.,6.5}; return d; }            // in the arch of lamps (IslandBlokEiland.cpp)

Wereld& Eiland::Echt() { if(!in) { in=std::make_shared<Wereld>(); in->g=Basis(); } return *in; }
unsigned Eiland::Stempel() const { return in?in->stempel:0; }
std::string Eiland::Bewaar() const { return in?in->Bewaar():std::string(); }
bool Eiland::Lees(const std::string& bytes) { return Echt().Lees(bytes); }

void Eiland::Before(Game& g,Control& c,double dt)
{
    rit.Before(g,c,dt);
    const Pose& p=g.Player();
    if(!Boven(p.x,p.y,600.)) { loopt=false; if(in) in->muur=false; return; }
    Wereld& w=Echt(); w.spring=false;
    // Bouwbot goes on with what he does, whether somebody looks or not; his book and the place he points at take the hands of the player.
    if(c.blok.boek && w.muur) { w.muur=false; c.blok.muur=false; }           // from the wall straight to his book
    const bool hij=loopt && g.active==Foot; std::vector<Bezet> bezet; if(w.bot.kiest>=0) for(size_t n=0;n<g.fleet.size();n++) if(n!=size_t(Foot) && g.present[n] && Boven(g.fleet[n].x,g.fleet[n].y)) bezet.push_back({g.fleet[n].x-HoekX,g.fleet[n].y-HoekY,ModelAt(g.model[n]).length*.5+.6});
    w.bot.Stap(w,c.blok,hij,bezet,dt); w.volk.Stap(w,p.x-HoekX,p.y-HoekY,p.z,p.yaw,hij,dt); w.Leeft(dt);
    w.kar.Stap(w,w.kar.zit?Klem(c.go,0.,1.)-Klem(c.brake,0.,1.):0.,p.x-HoekX,p.y-HoekY,p.z,p.yaw,hij,dt); if(w.kar.zit && (g.active!=Foot || !loopt)) w.kar.zit=false;
    if(w.kar.zit) { w.wijst=w.kan=w.bezig=w.muur=false; w.wasWeg=w.wasZet=true; w.sinds+=dt; c.blok.boek=false; if(c.horn) { c.horn=false; w.Meld(Wat::KarBel,Spoor,w.kar.x,w.kar.y,w.kar.z+.6); } if(c.jump) { c.jump=false; Uitkar(g); } return; }
    if(hij && (w.bot.boek || w.bot.kiest>=0)) {
        w.wijst=w.kan=w.bezig=false; w.wasWeg=w.wasZet=true; w.sinds+=dt; if(w.bot.boek) { c.go=c.brake=c.steer=c.up=0.; c.jump=c.use=false; } else { w.spring=c.jump; c.use=false; } return; }
    if(!loopt || g.active!=Foot) { w.muur=false; w.wijst=w.kan=w.bezig=false; w.wasWeg=c.blok.weg; w.wasZet=c.blok.zet; return; }
    w.spring=c.jump && !w.muur; w.Richt(c.blok); w.Handel(c.blok,dt);
    if(w.muur) { c.go=c.brake=c.steer=c.up=0.; c.use=false; }                 // his hands are at the wall with all the blocks
}

bool Eiland::Walk(Game& g,const Control& c,double dt)
{
    if(g.active!=Foot) { loopt=false; return rit.Loop(g,c,dt); }
    Pose& p=g.fleet[Foot]; const Pose prev=p; const bool was=loopt; loopt=false;
    if(!Boven(p.x,p.y,-.7) || p.z<-4.6 || p.z>Dak+4.) return false;
    Wereld& w=Echt(); Voeten& v=w.v; const double x=p.x-HoekX,y=p.y-HoekY;
    const auto nat=[&] { return w.g.Nat(Vl(x),Vl(y),Vl(p.z+.6-Onder)); };
    if(g.chute || g.skydive) { if(p.z>Stahoogte(w.g,x,y,p.z)+.3 && !nat()) return false; g.chute=g.skydive=false; p.vz=std::max(p.vz,-6.); }       // on his parachute until his feet are nearly there
    if(!Vlakbij(w.g,x,y,p.z,was?5:3)) return false;
    if(!was || w.vers) {
        v=Voeten{}; v.vx=p.speed*std::cos(p.yaw); v.vy=p.speed*std::sin(p.yaw); v.vz=p.vz; v.zwemt=g.swim; v.los=g.airborne && !g.swim; v.grond=Stahoogte(w.g,x,y,p.z);
        if(v.grond<-50. || p.z-v.grond>.6) { v.los=!v.zwemt; v.grond=p.z; } w.vers=false;
    }
    if(std::abs(p.z-v.z)>.4 && was) v.los=!v.zwemt;                           // somebody lifted him
    v.x=x; v.y=y; v.z=p.z;
    loopt=liep=true;
    if(w.kar.zit) {
        // In the mine cart: where that goes, he goes.
        const Kar& k=w.kar; v=Voeten{}; v.x=k.x; v.y=k.y; v.z=v.grond=k.z+Kar::Zit; v.vx=k.v*std::cos(k.yaw); v.vy=k.v*std::sin(k.yaw); p.x=HoekX+v.x; p.y=HoekY+v.y; p.z=v.z; p.yaw=k.v<-.3?k.yaw:k.yaw; p.speed=k.v; p.vz=p.bank=0.; p.pitch=k.helt; g.swim=g.airborne=false; g.tide=g.wade=0.; g.airTime=0.; return true;
    }

    // His legs want what they want everywhere; where they get is up to the blocks.
    Wil wil; wil.spring=w.spring; w.spring=false; wil.houdt=c.up>.2; wil.sprong=6.9*g.schat.Jump(); wil.nat=0.;
    p.vz=v.vz; g.swim=v.zwemt; g.airborne=v.los;
    if(v.zwemt) { g.tide=v.water>-50.?Stil(w.g,v.x,v.y,v.z,v.water):0.; g.crest*=1.-std::min(1.,dt*4.); g.Swim(c,dt); wil.op=c.up*(c.boost?1.35:1.); }
    else { g.wade=v.water>-50. && !v.los?Klem((v.water-v.z)/Game::Chest,0.,1.):0.; g.Stroll(c,dt); p.pitch=p.bank=0.; }
    wil.vx=p.speed*std::cos(p.yaw); wil.vy=p.speed*std::sin(p.yaw);
    Loop(w.g,v,wil,dt);

    p.x=HoekX+v.x; p.y=HoekY+v.y; p.z=v.z; p.vz=v.los || v.zwemt?v.vz:0.;
    if(v.zwemt!=g.swim && !v.zwemt) p.pitch=0.;
    g.swim=v.zwemt; g.airborne=v.los; g.tide=v.water>-50. && (v.zwemt || v.water>v.z)?Stil(w.g,v.x,v.y,v.z,v.water):0.;
    const double snel=std::hypot(v.vx,v.vy);
    if((v.glij>.5 || v.hup>0.) && snel>.5) { p.speed=snel; p.yaw=Om(p.yaw+Klem(Om(std::atan2(v.vy,v.vx)-p.yaw),-dt*3.,dt*3.)); }      // carried along he looks where he goes
    if(v.stoot&Neer) { if(v.klap>2.) g.motion.landing=.28; if(p.speed>1.) g.motion.stride=std::floor(g.motion.stride*2.+1.)*.5; }
    if(v.stoot&Plons) { if(v.klap>6.5) { g.spray=p; g.spray.z=v.water>-50.?v.water:p.z; g.splash=.95; g.sound=Cue::Splash; } w.Meld(Wat::Plons,Water,v.x,v.y,v.z); }
    if(v.stoot&Heet) { g.sound=Cue::Lift; w.Meld(Wat::Heet,Lava,v.x,v.y,v.z); }
    if(v.stoot&Veer) w.Meld(Wat::Veer,Stuiter,v.x,v.y,v.z);
    // His legs, as Game::Move counts them.
    const double gegaan=std::min(std::hypot(p.x-prev.x,p.y-prev.y),dt*14.),pas=gegaan/std::max(1.e-5,dt); auto& m=g.motion;
    m.path+=gegaan; if(!v.zwemt) { const double loop=v.glij>.5?0.:std::min(pas,8.); m.gait+=(loop-m.gait)*(1.-std::exp(-dt*18.)); m.beside+=((!v.los && pas>1. && v.glij<.3?Klem(Om(std::atan2(p.y-prev.y,p.x-prev.x)-p.yaw),-1.3,1.3):0.)-m.beside)*(1.-std::exp(-dt*9.)); if(!v.los && v.glij<.5) m.stride+=std::min(gegaan,dt*8.)/tred::Stride(loop); }
    g.airTime=v.los?g.airTime+dt:0.; if(!v.los && !v.zwemt && v.glij<.1) { g.safe=p; g.safe.speed=0.; }
    // A long fall: his parachute opens, as everywhere.
    if(v.los && v.hup<=0. && v.vz<-13. && v.z-std::max(0.,Stahoogte(w.g,v.x,v.y,v.z))>11.) { g.chute=true; g.sound=Cue::Chute; loopt=false; }
    return true;
}

// Through a gate he comes out of the other one, as fast as he went in. A ride as well, when it fits between the posts.
void Eiland::Step(Game& g,double dt)
{
    rit.Step(g,dt);
    rust=g.active==Foot || !Boven(g.Player().x,g.Player().y,24.)?0.:std::clamp(rust+(std::abs(g.Player().speed)<.4?dt:std::abs(g.Player().speed)>2.?-dt:0.),0.,.7);
    // In a ride, or in the hands of somebody else (a parachute, a rope): then his feet are not among the blocks, and the picture and the row are not either.
    if(g.active!=Foot || g.chute || g.skydive || g.Hauled()) loopt=false;
    else if(liep || g.toybox.open || g.pencil.open) stil=0; else if(++stil>3) loopt=false;
    liep=false;
    // Wheels in deep water: a splash, and it stands on the last dry place again. As everywhere, only there the water has edges of blocks.
    if(g.Driving() && !rit.Mijn() && !g.Floater() && g.splashTimer<=0. && Boven(g.Player().x,g.Player().y,24.)) {      // also just beyond the end of the jetty
        const Pose p=g.Player(); const Grond& w=in?in->g:Basis(); const double s=Spiegel(w,p.x-HoekX,p.y-HoekY,p.z+.6);
        const auto terug=[&] { Pose& q=g.safe; q=p; q.x=droog[0][0]; q.y=droog[0][1]; q.z=droog[0][2]; q.yaw=droog[0][3]; q.speed=q.vz=q.pitch=q.bank=0.; };
        if(s<p.z+.1) { if(!g.airborne && p.z>.3) { const bool begin=!droge; if(begin || std::hypot(p.x-droog[1][0],p.y-droog[1][1])>5.) { const double nu[4]={p.x,p.y,p.z,p.speed<0.?p.yaw:Om(p.yaw+Pi2*.5)};      // with its back to the water
                for(int n=0;n<4;n++) { droog[0][n]=begin?nu[n]:droog[1][n]; droog[1][n]=nu[n]; } droge=1; } } }
        else if(s>p.z+1. && droge) { g.Wet(); g.spray.z=s; terug(); return; }
        if(droge && p.z<.3) terug();
    } else if(!g.Driving()) droge=0;
    if((g.active!=Foot && !g.Driving()) || g.Hauled() || g.hoist>0. || g.chute || g.skydive) { bij=-1; return; }
    Pose& p=g.fleet[g.active]; const Doorgang* d[2]={&Tuin(),&Hier()}; int nu=-1;
    for(int n=0;n<2;n++) if(std::abs(p.x-d[n]->x)<14. && std::abs(p.y-d[n]->y)<14. && p.z>d[n]->z-1.2 && p.z<d[n]->z+d[n]->hoog) nu=n;
    if(nu<0) { bij=-1; return; }
    // Who stands there counts as well: getting out inside the gate puts him on its other side, and that is no walk through it (Tests/Escape.cpp, the bus in the garden).
    const auto deze=[&](int n) { return n+2*(int(g.active)+1); }; const Doorgang &van=*d[nu],&naar=*d[1-nu]; const double l=Langs(van,p),o=Opzij(van,p); const bool door1=bij==deze(nu) && (l>0.)!=(langs>0.) && std::abs(l-langs)<(g.active==Foot?.3+14.*dt:3.) && std::abs(o)<van.half; bij=deze(nu); langs=l;
    if(!door1) return;
    if(naar.x==Hier().x) Echt();
    const double heen=l<0.?van.yaw+Pi2*.5:van.yaw,draai=Om(naar.yaw-heen),uit=g.active==Foot?1.1:g.Ride().length*.5+1.; const double opzij=l<0.?-o:o,snel=g.active!=Foot && naar.x==Tuin().x?Klem(p.speed,-7.,9.):p.speed,yaw=Om(p.yaw+draai);      // at home the fountain is near: a ride comes out calmly
    p.x=naar.x+uit*std::cos(naar.yaw)-Klem(opzij,-1.,1.)*std::sin(naar.yaw); p.y=naar.y+uit*std::sin(naar.yaw)+Klem(opzij,-1.,1.)*std::cos(naar.yaw); p.z=naar.z; p.yaw=yaw; p.vz=p.pitch=p.bank=0.;
    g.SetActive(g.active); p.speed=snel; g.airborne=g.swim=false; loopt=false; bij=deze(1-nu); langs=uit; ++door; draaide=draai; if(in) in->vers=true; g.safe=p; g.sound=Cue::Star;
    if(in) in->Meld(Wat::Poort,Lucht,p.x-HoekX,p.y-HoekY,p.z);
}

bool Eiland::Zacht(const Game& g) const { return g.active!=Foot && (rit.Mijn() || (Boven(g.Player().x,g.Player().y,10.) && g.Player().z<Dak+12.)); }
bool Eiland::Droog(double x,double y,double z) const { return Boven(x,y,0.) && z>Onder-.5 && Spiegel(in?in->g:Basis(),x-HoekX,y-HoekY,z+.3)<z+.75; }
bool Eiland::Blokmens(bool was,double x,double y,double z) const
{
    if(!Boven(x,y,was?6.:0.)) return false;
    const double h=Stahoogte(in?in->g:Basis(),x-HoekX,y-HoekY,z);
    return was?z-std::max(0.,h)<34.:h>-50. && z-h<2.2;
}
bool Eiland::Glijdt() const { return loopt && in && in->kar.zit?std::abs(in->kar.v)>1.:loopt && in && in->v.glij>.5 && std::hypot(in->v.vx,in->v.vy)>1.5; }
void Eiland::Uitkar(Game& g) { double x=0.,y=0.,z=0.; in->kar.Uit(*in,x,y,z); Pose& p=g.fleet[Foot]; p.x=HoekX+x; p.y=HoekY+y; p.z=z; p.vz=p.speed=p.pitch=p.bank=0.; in->vers=true; }
bool Eiland::InKar() const { return loopt && in && in->kar.zit; }
bool Eiland::Use(Game& g)
{
    if(!loopt || !in || g.active!=Foot || (in->v.los && !in->kar.zit)) return false;
    const int knop=in->Knop(); if(!knop) return false; if(knop==3) return in->volk.Aai(*in);
    if(knop==4) { if(!in->kar.zit) in->kar.In(*in); else Uitkar(g); return true; }
    if(knop==2) { in->bot.boek=true; in->Meld(Wat::Boek,1,in->v.x,in->v.y,in->v.z+1.); return true; }
    const int n=in->KistBij(in->v.x,in->v.y,in->v.z,2.4);
    in->Open(n); g.sound=Cue::Star; return true;
}

bool Eiland::Land(const Pose& p,Pose& uit,bool wielen) const
{
    if(!Boven(p.x,p.y,8.)) return false;
    const Grond& g=in?in->g:Basis(); double x=0.,y=0.,z=0.;
    // Does his ride stand well already, then it stays there: as everywhere.
    if(wielen && Boven(p.x,p.y,-2.) && Buiten(g,p.x-HoekX,p.y-HoekY,p.z,1,x,y,z) && Vl(x)==Vl(p.x-HoekX) && Vl(y)==Vl(p.y-HoekY) && std::abs(z-p.z)<.3 && !Solid(p.x,p.y,z,1.3,1.6)) { uit=p; uit.z=z; uit.speed=uit.vz=uit.pitch=uit.bank=0.; return true; }
    if(!Buiten(g,Klem(p.x-HoekX,1.,Zijde-1.),Klem(p.y-HoekY,1.,Zijde-1.),p.z<-4.?12.:p.z,wielen?3:0,x,y,z)) return false;
    uit=p; uit.x=HoekX+x; uit.y=HoekY+y; uit.z=z; uit.speed=uit.vz=uit.pitch=uit.bank=0.; return true;
}

bool Eiland::Kom(const Pose& p,Pose& uit,Kind kind,double lang) const
{
    if(kind!=Kind::Boat && kind!=Kind::Plane) return Land(p,uit,kind!=Kind::Walk);
    if(!Boven(p.x,p.y,8.)) return false;
    const Oord& baan=Waar("baan"); uit=p; uit.speed=uit.vz=uit.pitch=uit.bank=uit.yaw=0.;
    if(kind==Kind::Boat) { uit.x=HoekX-6.-lang*.5; uit.y=HoekY+91.; uit.z=0.; } else { uit.x=HoekX+baan.x+lang*.5; uit.y=HoekY+baan.y; uit.z=baan.z; }
    return true;
}

bool Eiland::Help(Game& g)
{
    const Pose p=g.Player(); if(!Boven(p.x,p.y) || (g.active!=Foot && !g.Driving()) || (g.active==Foot && !loopt)) return false;
    Wereld& w=Echt(); Pose naar;
    if((w.hulp<5. && std::hypot(p.x-hulpAt[0],p.y-hulpAt[1])<9.) || !Land(p,naar,g.active!=Foot)) { const Doorgang& d=Hier(); naar=p; naar.x=d.x+3.*std::cos(d.yaw); naar.y=d.y+3.*std::sin(d.yaw); naar.z=d.z; naar.yaw=d.yaw; }
    naar.speed=naar.vz=naar.pitch=naar.bank=0.; g.crash.Renew(g); g.fleet[g.active]=naar; g.SetActive(g.active); g.airborne=g.swim=false; w.vers=true; w.hulp=0.; hulpAt[0]=naar.x; hulpAt[1]=naar.y; w.Meld(Wat::Hulp,Lucht,naar.x-HoekX,naar.y-HoekY,naar.z); g.safe=naar; g.sound=Cue::Reset; return true;
}

// The gate in his garden: two posts of one block and an arch on top (drawn by FBlokWever::Begin), as solid as they look. How far a place is from the stone of it.
namespace { double Paal(double x,double y,double radius) { const Doorgang& d=Tuin(); Pose p; p.x=x; p.y=y; const double l=std::max(0.,std::abs(Langs(d,p))-.5),o=std::max(0.,std::abs(std::abs(Opzij(d,p))-d.half-.5)-.5); return std::hypot(l,o)-radius; } }

double Eiland::Floor(double x,double y,double z,double f) const
{
    if(const Doorgang& d=Tuin(); std::abs(x-d.x)<5. && std::abs(y-d.y)<5. && z>d.z+d.hoog) { Pose p; p.x=x; p.y=y; if(std::abs(Langs(d,p))<.55 && std::abs(Opzij(d,p))<d.half+1.05) return std::max(f,d.z+d.hoog+(std::abs(Opzij(d,p))<1.5?2.:1.)); }
    if(!rit.weg.Leeg()) f=std::max(f,rit.wagen?rit.weg.Glad(x,y,z):rit.weg.Vlak(x,y,z));
    if(!Boven(x,y)) return f;
    const Grond& w=in?in->g:Basis(); return std::max(f,rit.wagen?Wielhoogte(w,x-HoekX,y-HoekY,z,rit.wijd):Rijhoogte(w,x-HoekX,y-HoekY,z));
}

bool Eiland::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(const Doorgang& d=Tuin(); std::abs(x-d.x)<12. && std::abs(y-d.y)<12.) return z<d.z+d.hoog+.8 && z+tall>d.z && Paal(x,y,radius)<0. && (!from || Paal(x,y,radius)<Paal(from->x,from->y,radius)-1.e-6);
    // The road that he laid: not for its own car, that rolls over it.
    if(!rit.weg.Leeg() && !rit.wagen && rit.weg.Dicht(x,y,z,radius,tall) && (!from || !rit.weg.Dicht(from->x,from->y,z,radius,tall))) return true;
    if(!Boven(x,y,radius) || z>Dak) return false;
    // One block high is no wall: he steps up, and a ride rolls up it as up a slope. On the water it is: a boat lies against the beach.
    const Grond& g=in?in->g:Basis(); const double laag=tall<1.?0.:radius<.5?.62:z<.6?std::max(.25-z,.2):rit.wagen?1.7:1.4,x0=x-HoekX,y0=y-HoekY;
    const bool wielen=rit.wagen && tall>=1. && radius>=.5 && z>=.6;            // the block car: whatever its wheels can reach a block at a time is no wall
    const auto dicht=[&](double a,double b,double r) { return wielen?Wieldicht(g,a,b,z,r,tall,laag):Dicht(g,a,b,z+laag,r,std::max(.05,tall-laag)); };
    if(!dicht(x0,y0,radius)) return false;
    if(!from) return true;
    // Once in it he may always move out, and only further in is shut.
    for(double deel:{1.,.75,.5,.25}) if(dicht(x0,y0,radius*deel) && !dicht(from->x-HoekX,from->y-HoekY,radius*deel)) return true;
    return false;
}

// Driving by, a trunk or a lantern before the lens is gone before he sees it. Standing still it stays there, right before his car: then it counts, and the water of a fountain too.
double Eiland::Vrij(double x,double y,double z,double dx,double dy,double dz,double dik) const
{
    const double ver=std::sqrt(dx*dx+dy*dy+dz*dz); if(ver<1.e-6 || !Boven(x,y,ver)) return 1.;
    return blok::Vrij(in?in->g:Basis(),x-HoekX,y-HoekY,z,dx,dy,dz,ver,dik,rust>=.6?9:2)/ver;
}
}
