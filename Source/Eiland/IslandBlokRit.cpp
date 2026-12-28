// The block car and the block robot: see IslandBlokRit.h.
#include "IslandBlokRit.h"
#include "IslandBlokWereld.h"
#include "IslandSim.h"
#include "IslandRail.h"
#include "IslandShape.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::blok
{
namespace
{
constexpr double Pi=3.14159265358979,Geen1=-99.,Breedte=4.2,BreedteEiland=2.8,Steil=.36;      // half as wide as the road is, elsewhere and on the island; and how steep it climbs at most
constexpr double Zwaar=19.,Stapt=1.05;                         // how the robot falls; and it steps up what is so much higher than its feet, plus the .6 of Game::Floor
// The land there for whoever is at that height: under a bridge the ground below it, not the deck over his head.
double Onderweg(double x,double y,double z) { const double s=Surface(x,y); return s>z+.3?shape::Below(x,y,z,s):s; }
double Klem(double v,double a,double b) { return std::clamp(v,a,b); }
double Om(double a) { return std::remainder(a,2.*Pi); }
int Vl(double v) { return int(std::floor(v)); }
double Toe(double v,double doel,double meest) { return v<doel?std::min(doel,v+meest):std::max(doel,v-meest); }
// Which block the road shows at so many metres aside of its middle and so far on: a light road with a yellow line, and red and white along the edge.
uint8_t Verf(double opzij,double langs,double breed)
{
    if(std::abs(opzij)>breed-1.) return Vl(langs/2.)%2?WolRood:WolWit;
    return std::abs(opzij)<.75 && Vl(langs/3.)%2?WolGeel:SteenGlad;
}
}

// ---------------------------------------------------------------- the blocks of the road
int Weg::Zoek(int i,int j,double z,double marge) const
{
    if(!hoeveel) return -1;
    int beste=-1; double d=marge; for(int n=la_[La(i,j)];n>=0;n=steen[size_t(n)].straks) { const WegSteen& s=steen[size_t(n)]; if(s.i==i && s.j==j && !s.los && s.weg<0. && std::abs(s.z-z)<=d) { d=std::abs(s.z-z); beste=n; } }
    return beste;
}
int Weg::Leg(int i,int j,double z,uint8_t soort,bool ligt)
{
    if(la_.empty()) { la_.assign(8192,-1); steen.resize(size_t(Meest)); vrij_.resize(size_t(Meest)); for(int n=0;n<Meest;n++) vrij_[size_t(n)]=Meest-1-n; }
    if(const int n=Zoek(i,j,z,.95); n>=0) {
        WegSteen& s=steen[size_t(n)]; s.rust=0.;
        if(std::abs(s.z-z)>.002 || (ligt && !s.ligt)) { if(std::abs(s.z-z)>.002) { s.z=z; s.nieuw=true; } s.ligt|=ligt; }
        return n;
    }
    if(vrij_.empty()) { int oudst=0; for(int n=1;n<Meest;n++) if(steen[size_t(n)].rust>steen[size_t(oudst)].rust) oudst=n; Neem(oudst); }      // never a hole before his wheels: the one that he left behind longest goes
    const int n=vrij_.back(); vrij_.pop_back(); WegSteen& s=steen[size_t(n)]; s=WegSteen{}; s.i=i; s.j=j; s.z=z; s.soort=soort; s.ligt=ligt; s.is=s.nieuw=true;
    int& la=la_[La(i,j)]; s.straks=la; la=n; ++hoeveel; ++gelegd; return n;
}
void Weg::Help(int i,int j,double z,uint8_t soort)
{
    if(!la_.empty()) for(int n=la_[La(i,j)];n>=0;n=steen[size_t(n)].straks) { WegSteen& s=steen[size_t(n)]; if(s.i==i && s.j==j && s.los && s.weg<0. && std::abs(s.z-z)<1.) { s.rust=0.; if(z>s.z+.02) { s.z=z; s.nieuw=true; } return; } }
    if(const int n=Leg(i,j,z+400.,soort,true);n>=0) { WegSteen& s=steen[size_t(n)]; s.z=z; s.los=true; }      // far from all others for a moment, so that it does not take the place of one that carries him
}
void Weg::Neem(int n)
{
    WegSteen& s=steen[size_t(n)]; if(!s.is) return;
    int* wijst=&la_[La(s.i,s.j)]; while(*wijst>=0 && *wijst!=n) wijst=&steen[size_t(*wijst)].straks; if(*wijst==n) *wijst=s.straks;
    s.is=false; s.nieuw=true; vrij_.push_back(n); --hoeveel; ++gesmolten;
}
double Weg::Vlak(double x,double y,double z) const
{
    if(!hoeveel || stil) return Geen1;
    const int i=Vl(x),j=Vl(y); double f=Geen1; for(int n=la_[La(i,j)];n>=0;n=steen[size_t(n)].straks) { const WegSteen& s=steen[size_t(n)]; if(s.i==i && s.j==j && !s.los && s.weg<0. && s.z<=z+.6) f=std::max(f,s.z); } return f;
}
double Weg::Glad(double x,double y,double z) const
{
    if(!hoeveel || stil) return Geen1;
    const int i=Vl(x-.5),j=Vl(y-.5); const double a=x-.5-i,b=y-.5-j; double som=0.,deel=0.,hoog=Geen1,elk[4]; const double w[4]={(1.-a)*(1.-b),a*(1.-b),(1.-a)*b,a*b};
    for(int n=0;n<4;n++) { elk[n]=Vlak(i+(n&1)+.5,j+(n>>1)+.5,z+.35); hoog=std::max(hoog,elk[n]); }
    for(int n=0;n<4;n++) if(elk[n]>hoog-1.2 && elk[n]>-90.) { som+=w[n]*elk[n]; deel+=w[n]; }
    return deel>.02 && som/deel<=z+.6?som/deel:Vlak(x,y,z);
}
bool Weg::Dicht(double x,double y,double z,double r,double hoog) const
{
    if(!hoeveel) return false;
    for(int j=Vl(y-r);j<=Vl(y+r);j++) for(int i=Vl(x-r);i<=Vl(x+r);i++) for(int n=la_[La(i,j)];n>=0;n=steen[size_t(n)].straks) {
        const WegSteen& s=steen[size_t(n)]; if(s.i!=i || s.j!=j || s.los || s.weg>=0. || s.z<=z+.55 || s.z-1.>=z+hoog) continue;
        const double dx=std::max({double(i)-x,0.,x-i-1.}),dy=std::max({double(j)-y,0.,y-j-1.}); if(dx*dx+dy*dy<r*r) return true;
    }
    return false;
}
double Weg::Vrij(double x,double y,double z,double dx,double dy,double dz) const
{
    if(!hoeveel) return 1.;
    // From square to square along the way; in each of them the blocks there against the height at which the way comes in and goes out.
    int i=Vl(x),j=Vl(y); const int ni=dx<0.?-1:1,nj=dy<0.?-1:1; const double ax=std::abs(dx)<1.e-9?1.e9:std::abs(1./dx),ay=std::abs(dy)<1.e-9?1.e9:std::abs(1./dy);
    double tx=(dx<0.?x-i:i+1.-x)*ax,ty=(dy<0.?y-j:j+1.-y)*ay,t=0.;
    for(int stap=0;stap<200 && t<1.;stap++) {
        const double uit=std::min({tx,ty,1.}),za=z+dz*t,zb=z+dz*uit; double eerst=2.;
        for(int n=la_[La(i,j)];n>=0;n=steen[size_t(n)].straks) {
            const WegSteen& s=steen[size_t(n)]; if(s.i!=i || s.j!=j || s.los || s.weg>=0. || std::max(za,zb)<s.z-1. || std::min(za,zb)>s.z) continue;
            const double in=za>s.z?(s.z-z)/dz:za<s.z-1.?(s.z-1.-z)/dz:t; eerst=std::min(eerst,std::clamp(in,t,uit));
        }
        if(eerst<=1.) return eerst;
        t=uit; if(tx<ty) { i+=ni; tx+=ax; } else { j+=nj; ty+=ay; }
    }
    return 1.;
}

// ---------------------------------------------------------------- who he is in
bool Rit::Is(const Model& m,const char* wat) { return !std::strcmp(m.id,wat); }
void Rit::Meld(Knal w,uint8_t soort,double x,double y,double z,double hard) { knal.push_back({w,soort,x,y,z,hard}); if(knal.size()>200) { knal.erase(knal.begin(),knal.begin()+100); eerder+=100; } }

double Rit::Land(const Game& g,double x,double y,double z) const { weg.stil=true; const double f=g.Floor(x,y,z); weg.stil=false; return f; }
double Rit::Water(const Game& g,double x,double y,double z,double diep) const
{
    if(Eiland::Boven(x,y,0.)) {
        const Grond& w=van_ && van_->in?van_->in->g:Basis(); const double a=x-HoekX,b=y-HoekY; double f=Stahoogte(w,a,b,z); if(f<-50.) f=Onder;
        const double s=Stil(w,a,b,f,Spiegel(w,a,b,f+.15)); return s>f+(f>.5?1.3:.7)?s:Geen1;      // a fountain or a fall beside him is no deep water: it is as high as what it falls into, and what is one block deep his wheels go through
    }
    if(const Basin* p=g.Pool(x,y,z+.05)) return p->depth>.7?p->level:Geen1;
    if(z>6. || z<-1.5 || Onderweg(x,y,z)>diep || InTunnel(x,y,z)) return Geen1;
    return Land(g,x,y,z)<diep?0.:Geen1;
}

void Rit::Geparkeerd(Game& g,double dt) const
{
    if(!van_ || !van_->in) return;
    const Grond& w=van_->in->g; for(int k=Garage;k<VehicleCount;k++) {
        Pose& p=g.fleet[size_t(k)]; if(k==int(g.active) || !g.present[size_t(k)] || g.KindOf(Vehicle(k))==Kind::Boat || !Eiland::Boven(p.x,p.y,-1.) || p.z<Onder+.5 || p.z>Dak) continue;
        const bool lang=Is(g.Ride(Vehicle(k)),Robot); const double a=p.x-HoekX,b=p.y-HoekY; if(Dicht(w,a,b,p.z+.1,lang?.8:1.,lang?4.6:1.5)) { p.z+=std::min(dt*5.,1.); continue; }
        if(const double f=Stahoogte(w,a,b,p.z-.5);f>p.z) p.z=f; else if(f>-90. && f<p.z-.02 && Stahoogte(w,a+.9,b,p.z-.5)<p.z-.02 && Stahoogte(w,a-.9,b,p.z-.5)<p.z-.02 && Stahoogte(w,a,b+.9,p.z-.5)<p.z-.02 && Stahoogte(w,a,b-.9,p.z-.5)<p.z-.02) p.z=std::max(f,p.z-dt*7.);
    }
}

// ---------------------------------------------------------------- once a picture
void Rit::Before(Game& g,Control& c,double dt)
{
    van_=&g.blokken; const Model& m=g.Ride(); const bool in=g.active!=Foot,wasRobot=robot; wagen=in && Is(m,Wagen); robot=in && Is(m,Robot);
    if(robot && !wasRobot) { v=draai=vz=0.; los=g.airborne; vz=g.fleet[size_t(g.active)].vz; if(!Bezig()) { stand=robot::Stand{}; begon_=true; } }
    if(wagen) vouwt=-1.;                                       // folding is something of the robot; he got a new car in the middle of it
    if(!robot && pakt>=0) { if(size_t(pakt)<g.props.size() && g.props[size_t(pakt)].body>=0) g.bodies.bodies[size_t(g.props[size_t(pakt)].body)].ghost=.3; pakt=-1; }
    Geparkeerd(g,dt);
    if(!Mijn()) { legt=knop=false; vouwt=nee=-1.; erin=0.; spring=doe=wilDans=houdt=false; }

    // ---- What he laid melts away twenty seconds after he has been there. Not while he is near, nor under the car that he left standing on it.
    if(!weg.Leeg()) {
        const Pose& p=g.Player(); const Pose* staat1=nullptr; if(!Mijn()) for(int k=Garage;k<VehicleCount;k++) if(g.present[size_t(k)] && (Is(g.Ride(Vehicle(k)),Wagen) || Is(g.Ride(Vehicle(k)),Robot)) && weg.Vlak(g.fleet[size_t(k)].x,g.fleet[size_t(k)].y,g.fleet[size_t(k)].z)>g.fleet[size_t(k)].z-.8) staat1=&g.fleet[size_t(k)];
        puf_+=dt; const bool kijk=puf_>.12; if(kijk) puf_=0.; const double blijft=Weg::Blijft*Klem((Weg::Meest-weg.hoeveel)/1500.,.4,1.);      // so many that they run out: then they go a little sooner
        for(int n=0;n<Weg::Meest;n++) {
            WegSteen& s=weg.steen[size_t(n)]; if(!s.is) continue; s.oud+=dt; s.rust+=dt;
            if(s.weg>=0.) { s.weg+=dt; if(s.weg>Weg::Smelt) weg.Neem(n); continue; }
            const double dx=s.i+.5-p.x,dy=s.j+.5-p.y; const bool bij=dx*dx+dy*dy<196. && std::abs(s.z-p.z)<9.; if(bij && !s.los) s.rust=0.;
            if(staat1 && !s.los && std::hypot(s.i+.5-staat1->x,s.j+.5-staat1->y)<6.) s.rust=std::min(s.rust,Weg::Blijft-2.);
            if(s.rust>(s.los?.35:blijft)) { s.weg=0.; if(n%7==0) Meld(Knal::Smelt,s.soort,s.i+.5,s.j+.5,s.z); }
        }
        // A car of the street comes along: what hangs or stands in its way is gone before it is there. Not where he is himself: for him it waits, as always.
        if(kijk && g.crash.roads) for(const int k:g.crash.Nearby()) {
            const Driver& d=g.crash.roads->Cars()[size_t(k)]; if(std::hypot(d.p.x-p.x,d.p.y-p.y)<9.) continue;
            for(double a=-2.;a<=11.;a+=1.) for(double b=-1.5;b<=1.5;b+=1.) {
                const double x=d.p.x+a*std::cos(d.p.yaw)-b*std::sin(d.p.yaw),y=d.p.y+a*std::sin(d.p.yaw)+b*std::cos(d.p.yaw); if(const int n=weg.Zoek(Vl(x),Vl(y),d.p.z+2.6,2.3); n>=0) weg.steen[size_t(n)].weg=0.;
            }
        }
    }
    if(!Mijn()) return;
    if(g.splashTimer>0. || g.hoist>0. || g.Hauled()) { legt=knop=spring=doe=false; return; }
    if(nee>=0. && (nee+=dt)>1.15) nee=-1.;
    if(c.horn) { c.horn=false; if(!Bezig()) Vouw(g); }
    op_=Klem(c.blok.op,-1.,1.); erin+=dt;
    if(wagen) { knop=!g.pencil.Paves(g) && (c.up>.5 || c.jump); if(!g.pencil.Paves(g)) { c.jump=false; c.up=std::min(c.up,0.); } if(knop && legt) weet|=2; }
    else {
        spring|=c.jump && !Bezig(); c.jump=false; houdt=c.up>.5; const bool dansen=c.up<-.5; if(dansen && !wasDans && !Bezig()) { wilDans=!wilDans; if(wilDans) { weet|=8; stand.maat=0.; Meld(Knal::Dans,0,g.Player().x,g.Player().y,g.Player().z); } } wasDans=dansen; c.up=0.;
        doe=c.blok.doe && !Bezig(); if(doe) weet|=4;
        const Pose& p=g.Player(); opAdem+=dt; stand.tijd+=dt;
        // He stands still and somebody comes near: it waves.
        if(std::abs(v)>.3 || los || wilDans || pakt>=0 || Bezig()) stil=0.; else stil+=dt;
        if(stil>2.5 && zwaait<=0. && sinds>1.) { if(std::fmod(stil,9.)<dt*1.5+1.e-9) { zwaait=2.2; Meld(Knal::Zwaai,0,p.x,p.y,p.z); } }
    }
    // The car says no with its cabin; how the robot stands comes out of Loop.
    if(wagen) { stand=robot::Stand{}; stand.vouw=0.; stand.tijd=opAdem+=dt; stand.nee=nee>=0.?std::sin(Pi*Klem(nee/1.1,0.,1.)):0.; }
    // Where his wheels go up beside a block, a block of its own comes up under them.
    if(wagen && !legt && !g.airborne && Eiland::Boven(g.Player().x,g.Player().y,0.)) {
        const Pose& p=g.Player(); const Grond& w=van_->in?van_->in->g:Basis(); for(const double u:{1.22,-1.20}) for(const double b:{-1.2,1.2}) {
            const double x=p.x+u*std::cos(p.yaw)-b*std::sin(p.yaw),y=p.y+u*std::sin(p.yaw)+b*std::cos(p.yaw),op=g.Floor(x,y,p.z+.4),land=Stahoogte(w,x-HoekX,y-HoekY,op-.1); if(op>land+.2 && op<land+1.6) weg.Help(Vl(x),Vl(y),op-.03,(Vl(x)+Vl(y))%2?WolGeel:SteenGlad);
        }
    }
    robot::Houding(stand,deel);
    if(robot) Houd(g);
}

const wagen::Lens* Rit::Oog(const char* id) const
{
    if(!Bezig()) return wagen::LensFor(id);
    const wagen::Lens *a=wagen::LensFor(Wagen),*b=wagen::LensFor(Robot); const double t=Klem(vouwt/Duur,0.,1.),u=t*t*t*(10.+t*(6.*t-15.)),k=naar?u:1.-u; static thread_local wagen::Lens tussen; tussen={id,a->back+(b->back-a->back)*k,a->up+(b->up-a->up)*k,a->look+(b->look-a->look)*k}; return &tussen;
}
bool Rit::Zit(const Game& g,double (&uit)[4]) const
{
    if(!(robot || (wagen && nee>=0.)) || g.active==Foot) return false;
    double p[3]; robot::Zit(deel,p); for(int n=0;n<3;n++) uit[n]=p[n]; uit[3]=0.; return true;
}

// ---------------------------------------------------------------- folding
bool Rit::PastRobot(const Game& g,Pose& p) const
{
    // Here, or a step aside: in a narrow street it gets up in the middle of it. First where its arms have room as well.
    const Pose ver=[&] { Pose q=p; q.x+=900.; return q; }();
    for(const double romp:{robot::Wijdst,robot::Romp}) for(int r=0;r<=4;r++) for(int k=0;k<(r?12:1);k++) {
        const double a=p.yaw+2.*Pi*k/12.,x=p.x+.5*r*std::cos(a),y=p.y+.5*r*std::sin(a),vloer=los || g.airborne?p.z:std::max(g.Floor(x,y,p.z+.4),p.z-.8),z=std::max(vloer,p.z-.6);
        if(vloer>p.z+1.1 || g.Obstructed(x,y,z+(Eiland::Boven(x,y,2.)?0.:.75),romp,robot::Lang-(Eiland::Boven(x,y,2.)?0.:.75)) || g.Roof(x,y,z)<z+robot::Lang+.05 || InTunnel(x,y,z)) continue;
        if(g.crash.Post(ver,x,y,z,.95) || weg.Dicht(x,y,z+.3,romp,robot::Lang-.3)) continue;
        p.x=x; p.y=y; return true;
    }
    return false;
}
bool Rit::PastWagen(const Game& g,Pose& p) const
{
    const Pose ver=[&] { Pose q=p; q.x+=900.; return q; }(); const bool lucht=los;
    for(int r=0;r<=4;r++) for(int k=0;k<(r?10:1);k++) for(int d=0;d<12;d++) {
        const double yaw=Om(p.yaw+((d+1)/2)*(d%2?1.:-1.)*Pi/12.),a=p.yaw+2.*Pi*k/10.,x=p.x+.6*r*std::cos(a),y=p.y+.6*r*std::sin(a); bool goed=true;
        for(const double u:{-1.25,0.,1.25}) {
            const double qx=x+u*std::cos(yaw),qy=y+u*std::sin(yaw),f=lucht?p.z:g.Floor(qx,qy,p.z+.5);
            goed=goed && std::abs(f-p.z)<1.15 && !g.Obstructed(qx,qy,std::max(f,p.z)+.12,1.4,2.4) && !g.crash.Post(ver,qx,qy,p.z,1.3); if(!goed) break;
        }
        if(goed) { p.x=x; p.y=y; p.yaw=yaw; return true; }
    }
    return false;
}
bool Rit::Vouw(Game& g)
{
    const Pose p=g.Player(); Pose naar1=p; const bool wordtRobot=wagen;
    if(wordtRobot?!PastRobot(g,naar1):!PastWagen(g,naar1)) { if(nee<0.) { nee=0.; ++geweigerd; Meld(Knal::Nee,0,p.x,p.y,p.z+2.); } return false; }
    ++gevouwen; weet|=1; erin=0.; nee=-1.; legt=knop=wilDans=false; doe=spring=false; vouwt=0.; naar=wordtRobot?1:0; Meld(Knal::Vouw,uint8_t(naar),p.x,p.y,p.z+1.5);
    if(pakt>=0) { sinds=0.; Gooi(g); }
    if(wordtRobot) { Weer(g,naar1,FindModel(Robot)); wagen=false; robot=true; stand=robot::Stand{}; stand.vouw=0.; stand.rol=0.; }
    else { Pose& q=g.fleet[size_t(g.active)]; q.x=naar1.x; q.y=naar1.y; q.yaw=naar1.yaw; }
    robot::Houding(stand,deel); return true;
}
// The one becomes the other in the place of the ride that is always with him. What was parked somewhere stands there again, for the next one who comes along.
void Rit::Weer(Game& g,const Pose& waar,int model)
{
    const int was=int(g.active); const int verf=g.paint[size_t(was)]; const Pose p=g.Player(); const bool lucht=g.airborne; const double snel=p.speed;
    if(was!=Garage) g.fleet[size_t(was)]=g.base[size_t(was)];
    g.model[size_t(Garage)]=model; g.paint[size_t(Garage)]=verf; g.present[size_t(Garage)]=true; g.crash.condition[size_t(Garage)]=1.;
    Pose q=waar; q.z=p.z; q.pitch=q.bank=0.; q.speed=0.; q.vz=lucht?p.vz:0.; g.fleet[size_t(Garage)]=q; g.SetActive(Garage); g.airborne=los=lucht; vz=q.vz; v=lucht?snel*.7:Klem(snel,-9.,30.); draai=0.; g.fleet[size_t(Garage)].vz=vz; g.fleet[size_t(Garage)].speed=v;
}

// ---------------------------------------------------------------- the road
void Rit::Step(Game& g,double dt)
{
    van_=&g.blokken; wijd+=(Klem(1.5+.13*std::abs(g.fleet[size_t(g.active)].speed),1.5,4.)-wijd)*(1.-std::exp(-dt*4.)); if(!wagen || Bezig() || g.splashTimer>0. || g.hoist>0.) { legt=false; return; }
    Pose& p=g.fleet[size_t(g.active)]; const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),snel=std::abs(p.speed);
    // Over the water it lays its road by itself, a hand above it: it never sinks.
    const double voor=(p.speed<-.5?-1.:1.)*(3.4+.12*snel); double peil=Geen1; for(const double u:{voor,0.}) peil=std::max(peil,Water(g,p.x+u*cy,p.y+u*sy,p.z,.24));      // for wheels the wet edge of the beach is water already
    const bool nat=peil>-90. && p.z<peil+3.5; if(!knop && !nat) { legt=false; return; }
    if(!legt) {
        legt=true; langs=0.; lx=p.x; ly=p.y; lyaw=p.yaw; lz=g.airborne?p.z-.06:std::min(p.z,g.Floor(p.x,p.y,p.z+.3)); if(nat) lz=std::max(lz,peil+.35);
        helling=g.airborne?0.:Klem(std::tan(Klem(p.pitch,-.5,.5)),-.3,Steil); begon_=true; if(van_->in && Eiland::Boven(p.x,p.y,20.)) van_->in->stappen.emplace_back();
        Meld(Knal::Leg,SteenGlad,p.x,p.y,p.z);
    }
    const double dx=p.x-lx,dy=p.y-ly,ver=std::hypot(dx,dy); if(ver>12.) { legt=false; return; }
    const double heen=p.speed<-.3?Om(p.yaw+Pi):p.yaw,gaat=dx*std::cos(lyaw)+dy*std::sin(lyaw); lyaw=Om(lyaw+Om(heen-lyaw)*(1.-std::exp(-dt*9.)));
    // What he asks: up when he looks up, down when he looks down. What stands ahead goes before that. Over water never lower than a hand above it.
    double wil=knop?(op_>0.?op_*Steil:op_*.30):0.; wil=std::max(wil,std::min(moet,Steil*1.15)); if(lz>330.) wil=std::min(wil,0.); if(mag<wil) { wil=std::max(mag,-.35); if(mag<helling) helling=Toe(helling,wil,dt*2.); }
    const double weg1=std::max(ver,1.e-6),bocht=weg1*std::min(1./9.,wil<helling?10./std::max(9.,snel*snel):3.2/std::max(3.,snel)); helling=Toe(helling,wil,std::min(bocht,.05));       // over a top no sharper than he can follow with his wheels on it
    lz+=helling*(gaat<0.?-gaat:gaat); langs+=ver; lx=p.x; ly=p.y;
    const double onder=Land(g,p.x,p.y,std::max(p.z,lz)+.3); if(onder>lz && onder<lz+1.3) { lz+=std::min(onder-lz,ver*.9+dt*2.); helling=std::max(helling,0.); }
    if(nat && lz<peil+.35) { lz=std::min(peil+.35,lz+dt*4.+ver*.4); helling=std::max(helling,0.); }
    // The road ends before a cliff that is too steep to go over: that is a wall, he bounces back softly.
    if(snel>.5) { const double kant=p.speed<0.?-1.:1.,qx=p.x+kant*(2.3+snel*dt)*cy,qy=p.y+kant*(2.3+snel*dt)*sy; if(weg.Vlak(p.x,p.y,p.z+.3)>-90. && Land(g,qx,qy,p.z+.6)>p.z+1.9 && Land(g,p.x,p.y,p.z+.6)<p.z+1.) { p.speed*=-.3; Meld(Knal::Neer,0,qx,qy,p.z+.6,Klem(snel/30.,.2,.8)); } }
    // His wheels came off it: the road comes along under them.
    if(g.airborne && p.z>lz+.15) lz=std::min(p.z-.02,lz+(p.z-lz)*std::min(1.,dt*(knop && op_<-.1?1.:8.)));
    if(g.airborne && p.z<lz-.3) lz=p.z-.05;
    Leg(g);
}

void Rit::Leg(Game& g)
{
    Pose& p=g.fleet[size_t(g.active)]; const double cy=std::cos(lyaw),sy=std::sin(lyaw),snel=std::abs(p.speed),tot=Klem(5.+.42*snel,5.,17.);
    // Is there something ahead that it has to go over? Once in a while is enough.
    if((stap_-=1.)<=0.) {
        stap_=6.; moet=-9.; mag=9.;
        // And under a vault, a bridge or a roof it does not climb through it.
        for(const double d:{0.,3.+.25*snel,6.+.5*snel}) { const double x=lx+d*cy,y=ly+d*sy; double dak=g.Roof(x,y,lz),hal=0.; if(shape::Roofed(x,y,lz,hal)) dak=std::min(dak,hal); if(dak<1.e6) mag=std::min(mag,(dak-4.-lz)/std::max(3.,d)); }
        for(double d=5.;d<14.+1.6*snel;d+=2.) {
            const double x=lx+d*cy,y=ly+d*sy,z=lz+helling*d; const auto over=[&](double top) { if(top>z-.1) moet=std::max(moet,(top+.5-lz)/std::max(3.,d-3.)); };
            if(Eiland::Boven(x,y,0.)) {
                const Grond& w=van_->in?van_->in->g:Basis(); for(const double b:{-1.4,0.,1.4}) { const int i=Vl(x-b*sy-HoekX),j=Vl(y+b*cy-HoekY); int k=Vl(z+.4-Onder); if(!w.Vast(i,j,k) && !w.Vast(i,j,k+1)) continue; while(k<Hoog && (w.Vast(i,j,k) || w.Vast(i,j,k+1))) ++k; if(Onder+k<z+14.) over(Onder+k); }
            } else {
                if(const double land=Onderweg(x,y,z);land>z+.2 && !InTunnel(x,y,z)) over(land);
                g.crash.Walls(g.walls).Near(x,y,2.2,[&](int n) { const Block& b=g.walls[size_t(n)]; if((b.halfX>.8 || b.halfY>.8) && b.low<z+2.6 && b.top>z+.5 && b.top<z+30. && b.Touches(x,y,2.)) over(b.top); });
            }
        }
    }
    const int i0=Vl(std::min(lx,lx+tot*cy)-Breedte-1.),i1=Vl(std::max(lx,lx+tot*cy)+Breedte+1.),j0=Vl(std::min(ly,ly+tot*sy)-Breedte-1.),j1=Vl(std::max(ly,ly+tot*sy)+Breedte+1.); int kloten=0;
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
        const double dx=i+.5-lx,dy=j+.5-ly,a=dx*cy+dy*sy,b=dy*cy-dx*sy; if(a<-2.2 || a>tot) continue;
        const bool hier=Eiland::Boven(i+.5,j+.5,0.),thuis=hier && knop; const double breed=thuis?BreedteEiland:Breedte; if(std::abs(b)>breed) continue;      // on the island he builds it himself; what comes by itself over the water melts there as well
        const double z=lz+helling*a; const uint8_t soort=Verf(b,langs+a,breed);
        if(!thuis) {
            const bool ligt=a<1.7; const int er=weg.Zoek(i,j,z,.95); if(er>=0 && weg.steen[size_t(er)].ligt && weg.steen[size_t(er)].z>z-.2 && weg.steen[size_t(er)].z<z+.4) { weg.steen[size_t(er)].rust=0.; continue; }
            // Under the land nothing is laid; on it lies a thin row, that nobody trips over.
            const double land=hier?std::max(-9.,Stahoogte(van_->in?van_->in->g:Basis(),i+.5-HoekX,j+.5-HoekY,z+.5)):Onderweg(i+.5,j+.5,z); if(land>z+.35) continue;
            if(weg.Leg(i,j,std::max(z,land+.07),soort,ligt)<0) continue;
            if(er<0 && ++kloten%9==1) Meld(Knal::Leg,soort,i+.5,j+.5,z);
        } else if(a<4.5 && knop) {
            // On the island they are real, and they stay: only where there is nothing yet, and with room for him above it.
            Wereld& w=van_->Echt(); const int ci=i-int(HoekX),cj=j-int(HoekY),k=int(std::lround(z-Onder))-1; if(k<0 || k>=Hoog-4 || !Binnen(ci,cj,k)) continue;
            const auto leeg=[&](int h) { const uint8_t s=w.g.At(ci,cj,h); return !Van(s).Vast(); }; if(!leeg(k) || !leeg(k+1) || !leeg(k+2) || w.g.Vast(ci,cj,k-1)) continue;
            if(w.stappen.empty()) w.stappen.emplace_back();
            w.Zet(Plek(ci,cj,k),soort,&w.stappen.back()); w.sinds=0.; if(++kloten%7==1) Meld(Knal::Leg,soort,i+.5,j+.5,z);
        }
    }
}

// Is it in a pit, and if so: where does it get out best? A pit is a place from which it cannot walk or jump six metres away in any direction.
bool Rit::Eruit(const Grond& g,double x,double y,double z,double yaw,double* uit) const
{
    const int M=9,B=2*M+1,ci=Vl(x),cj=Vl(y); const auto ruim=[&](int i,int j,double h) { return Past(g,i+.5,j+.5,h,robot::Lang-.3,robot::Romp-.2); };
    std::vector<double> op(size_t(B*B),-99.); std::vector<int> rij; op[size_t(M*B+M)]=z; rij.push_back(M*B+M);
    for(size_t n=0;n<rij.size();n++) {
        const int a=rij[n]%B-M,b=rij[n]/B-M; if(a*a+b*b>=36) return false;                       // it walks out of here by itself
        for(int d=0;d<4;d++) { const int a2=a+(d==0)-(d==1),b2=b+(d==2)-(d==3); if(std::abs(a2)>M || std::abs(b2)>M || op[size_t((b2+M)*B+a2+M)]>-90.) continue; const double van=op[size_t(rij[n])],h=Stahoogte(g,ci+a2+.5,cj+b2+.5,van+3.1); if(h<-90. || !ruim(ci+a2,cj+b2,h)) continue; op[size_t((b2+M)*B+a2+M)]=h; rij.push_back((b2+M)*B+a2+M); }
    }
    // The nearest edge in the direction he looks, not too high, with a free shaft above it to get there.
    double best=1.e9; double boven=0.; while(boven<22. && Past(g,x,y,z+boven,robot::Lang-.3,robot::Romp-.35)) boven+=1.;
    for(int b=-6;b<=6;b++) for(int a=-6;a<=6;a++) {
        const double px=ci+a+.5,py=cj+b+.5,ver=std::hypot(px-x,py-y); if(ver<1.2 || ver>6.5) continue; const double hoek=std::abs(Om(std::atan2(py-y,px-x)-yaw));
        for(double h=z+boven-1.;h>z+2.;) { h=Stahoogte(g,px,py,h-.6); if(h<z+2.) break; const double kost=(h-z)*1.2+ver+hoek*1.6; if(kost<best && h+1.<z+boven && ruim(ci+a,cj+b,h)) { bool vrij=true; for(double t=.2;t<1. && vrij;t+=.2) vrij=Past(g,x+(px-x)*t,y+(py-y)*t,h+.8,robot::Lang-1.1,robot::Romp-.35); if(vrij) { best=kost; uit[0]=HoekX+px; uit[1]=HoekY+py; uit[2]=h; } } h-=1.; }
    }
    return best<1.e8;
}

// ---------------------------------------------------------------- the robot on its feet
bool Rit::Loop(Game& g,const Control& c,double dt)
{
    if(!robot) return false;
    Pose& p=g.fleet[size_t(g.active)]; const Pose prev=p; auto& s=stand; sinds+=dt;
    // ---- Folding: it stands still, or falls on.
    if(Bezig()) {
        vouwt+=dt; const double t=Klem(vouwt/Duur,0.,1.); s.vouw=naar?t:1.-t; s.dans=std::max(0.,s.dans-dt*6.); s.zwaai=std::max(0.,s.zwaai-dt*6.); s.daad=robot::Daad::Niets; s.draagt=std::max(0.,s.draagt-dt*6.);
        if(t>=1.) {
            vouwt=-1.; Meld(Knal::Klaar,uint8_t(naar),p.x,p.y,p.z+1.5);
            if(!naar) { const Pose q=p; Weer(g,q,FindModel(Wagen)); robot=false; wagen=true; g.airborne=los; g.fleet[size_t(g.active)].vz=vz; stand=robot::Stand{}; stand.vouw=0.; robot::Houding(stand,deel); return true; }
        }
    }
    const double wilGa=Bezig()?0.:Klem(c.go,0.,1.)-Klem(c.brake,0.,1.),stuur=Bezig()?0.:Klem(c.steer,-1.,1.); if(std::abs(wilGa)>.2 || std::abs(stuur)>.4) { if(wilDans && s.maat>1.) wilDans=false; zwaait=0.; }
    const double top=(c.boost?15.:9.)*(pakt>=0?.8:1.),doel=wilGa>=0.?wilGa*top:wilGa*5.5; if(Bezig() && !los) v*=std::exp(-dt*2.6);      // folding at full speed it slides on over its feet and comes to rest
    v=Toe(v,doel,dt*(los?5.:std::abs(doel)<std::abs(v)?24.:15.));
    draai+=(stuur*(2.5-.055*std::abs(v))-draai)*(1.-std::exp(-dt*(los?5.:11.))); p.yaw=Om(p.yaw+draai*dt);

    // ---- The ground: how high it lies round its feet. It steps up a block and a half, on the island two blocks.
    const bool thuis=Eiland::Boven(p.x,p.y,-.5); const auto vloer=[&](double x,double y,double z) {
        const double q=z+(thuis?.95:Stapt); double f=g.Floor(x,y,q); if(const double w=Water(g,x,y,z,Bezig() && !naar?.24:-.45);w>-90. && w>Land(g,x,y,q)+(Bezig() && !naar?.2:1.1)) f=std::max(f,w+.36); return f;      // where the water is deep there is a block under its foot; and a car wants to stand dry
    };
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw);
    // ---- Walls: it goes as far as it can, and else slides along them.
    const auto dicht=[&](double x,double y) {
        const double z=p.z,over=thuis?.95:.12,romp=thuis?robot::Romp:robot::Wijdst; if(g.Hits(prev,x,y,z+over,romp,true)) return true;                       // from its shins up
        if(g.Obstructed(x,y,z+2.,romp,robot::Lang-2.1) && !g.Obstructed(prev.x,prev.y,z+2.,romp,robot::Lang-2.1)) return true;
        if(!thuis) for(const double h:{2.,3.5,5.}) if(g.Hits(prev,x,y,z+h,romp,true)) return true;                       // is it against something with its shoulders already, then it goes no deeper
        if(g.crash.Post(prev,x,y,z+.7,.85) || g.crash.Parked(g,prev,x,y,z+.2,.95)) return true;
        const double f=vloer(x,y,z); return f>z+(thuis?2.15:1.7) || (Onderweg(x,y,z)>z+2.2 && !InTunnel(x,y,z) && f<z+.5 && Onderweg(prev.x,prev.y,z)<=z+2.2);
    };
    const double weg1=v*dt; bool vast=false; const bool graaft=thuis && doe && pakt<0 && wilGa>0.;
    if(omweg>0. && (los || Bezig() || wilGa<.2 || std::abs(stuur)>.3)) omweg=0.;
    if(omweg>0.) {
        // Out of a nook that is too narrow for it: a step back, aside past what stands there, and on.
        omweg-=dt; const double* punt=omPad[omHoek],dx=punt[0]-prev.x,dy=punt[1]-prev.y,ver=std::hypot(dx,dy),stap=std::min(ver,4.*dt),x=ver>1.e-6?prev.x+dx/ver*stap:prev.x,y=ver>1.e-6?prev.y+dy/ver*stap:prev.y;
        if(dicht(x,y)) omweg=0.; else { p.x=x; p.y=y; if(ver-stap<.02 && ++omHoek>1) { omweg=0.; duw=0.; } }
        v=2.5;
    } else if(std::abs(weg1)>1.e-6) {
        const double heen=weg1<0.?p.yaw+Pi:p.yaw,lang=std::abs(weg1); vast=true;
        for(const double a:{0.,.26,-.26,.55,-.55,.87,-.87,1.2,-1.2,1.45,-1.45}) {
            if(graaft && std::abs(a)>.3) break;                          // its fists make the way: it does not slide along what it is digging in
            const double deel1=std::cos(a)*lang,x=prev.x+deel1*std::cos(heen+a),y=prev.y+deel1*std::sin(heen+a); if(dicht(x,y)) continue;
            p.x=x; p.y=y; vast=std::abs(a)>1.3; if(std::abs(a)>.1 && std::abs(v)>4.) v*=1.-std::min(1.,dt*3.*(1.-std::cos(a))); break;
        }
        // A post or a pillar right before it: it steps round it, by the side that is nearest. (Straight at it nearly nothing is left of its way along it, and there it stood walking on the spot.)
        if(vast && !graaft && v>.2) for(int k=1;k<=14;k++) {
            const double opzij=(k%2?.45:-.45)*((k+1)/2),fx=std::cos(p.yaw),fy=std::sin(p.yaw),pas=Klem(opzij,-4.5*dt,4.5*dt); const auto naast=[&](double o,double voor) { return dicht(prev.x-fy*o+fx*voor,prev.y+fx*o+fy*voor); };
            if(naast(opzij,0.) || naast(opzij,.7) || naast(opzij,1.4) || naast(pas,0.)) continue;
            p.x=prev.x-fy*pas; p.y=prev.y+fx*pas; vast=false; v=std::min(v,std::max(2.5,v*std::exp(-dt*6.))); break;
        }
        if(vast && !graaft && duw>.3 && !dicht(prev.x-.9*std::cos(p.yaw),prev.y-.9*std::sin(p.yaw))) for(int k=1;k<=16;k++) {
            const double opzij=(k%2?.45:-.45)*((k+1)/2),fx=std::cos(p.yaw),fy=std::sin(p.yaw); bool vrij=true; for(const double voor:{-.9,-.2,.5,1.2,1.9}) if(dicht(prev.x-fy*opzij+fx*voor,prev.y+fx*opzij+fy*voor)) { vrij=false; break; }
            if(!vrij) continue;
            omPad[0][0]=prev.x-.9*fx; omPad[0][1]=prev.y-.9*fy; omPad[1][0]=omPad[0][0]-fy*opzij; omPad[1][1]=omPad[0][1]+fx*opzij; omHoek=0; omweg=2.; break;
        }
        if(vast) v*=std::exp(-dt*9.);
    }
    // Against something for a while: a small step back and aside, so that it never stands there running on the spot.
    duw=vast && std::abs(wilGa)>.4?duw+dt:std::max(0.,duw-dt*3.);
    // It climbs by itself: a wall of blocks, a quay or a rock that it can jump onto, it jumps onto.
    if(vast && wilGa>.4 && !doe && !los && duw>(thuis?.9:1.)) if(const double op=g.Floor(p.x+1.7*cy,p.y+1.7*sy,p.z+3.);op>p.z+1. && op<p.z+3.7) { spring=houdt=true; duw=0.; }

    // In a pit of its own it does not stay. Three seconds of trying and still on the same spot, with walls all round that are too high to jump: up along the wall it goes, and over the edge.
    if(thuis && klimT<0.) {
        if(los || graaft || Bezig() || std::hypot(p.x-kuilX,p.y-kuilY)>3. || std::abs(p.z-kuilZ)>2.2) { if(!los) { kuilX=p.x; kuilY=p.y; kuilZ=p.z; } if(graaft || !los) kuil=0.; }
        else if(std::abs(wilGa)>.4) kuil+=dt; else kuil=std::max(0.,kuil-dt*.3);
        if(kuil>3.) { kuil=0.; if(van_->in && Eruit(van_->in->g,p.x-HoekX,p.y-HoekY,p.z,p.yaw,klimNaar)) { klimVan[0]=prev.x; klimVan[1]=prev.y; klimVan[2]=p.z; klimT=0.; klimDuur=.7+(klimNaar[2]-p.z)/7.; omweg=duw=0.; Meld(Knal::Spring,0,p.x,p.y,p.z); } }
    } else if(!thuis) kuil=0.;
    if(klimT>=0.) {
        klimT+=dt; const double t=std::min(1.,klimT/klimDuur),op=Klem(t/.78,0.,1.),over=Klem((t-.62)/.38,0.,1.),eo=op*op*(3.-2.*op),ev=over*over*(3.-2.*over),bol=.75*std::sin(Pi*Klem((t-.45)/.55,0.,1.)),was=p.z;
        p.x=klimVan[0]+(klimNaar[0]-klimVan[0])*ev; p.y=klimVan[1]+(klimNaar[1]-klimVan[1])*ev; p.z=klimVan[2]+(klimNaar[2]-klimVan[2])*eo+bol; vz=(p.z-was)/std::max(1.e-6,dt); v=std::hypot(p.x-prev.x,p.y-prev.y)/std::max(1.e-6,dt); los=true; spring=false;
        if(t>=1.) { klimT=-1.; p.z=klimNaar[2]; vz=-1.; v=2.; kuilX=p.x; kuilY=p.y; kuilZ=p.z; }
    }

    // ---- Up and down.
    double f=vloer(p.x,p.y,p.z); for(const double u:{-.45,.45}) { const double h=vloer(p.x+u*cy,p.y+u*sy,p.z); if(h>f && h<p.z+1.7) f=std::max(f,h-.25); }
    const bool nat=Water(g,p.x,p.y,p.z)>-90.;
    if(klimT>=0.) {}
    else if(!los) {
        if(spring) { spring=false; los=true; vz=13.; v+=std::copysign(std::min(4.,std::abs(v)*.5),v); f=-1.e9; Meld(Knal::Spring,0,p.x,p.y,p.z); }
        else if(p.z-f>1.15) { los=true; vz=0.; }
        else {
            const double op=f-p.z; p.z+=Klem(op*(1.-std::exp(-dt*13.)),-dt*9.,dt*7.5); if(op>.45) v*=std::exp(-dt*3.*op);
            // Up a steep hillside it keeps its feet on the grass, however fast it walks.
            if(!thuis) if(const double land=Terrain(p.x,p.y);land<=f+.05 && land>p.z+.3) p.z+=std::min(land-.3-p.z,dt*24.);
        }
    } else spring=false;
    if(los && klimT<0.) {
        vz-=Zwaar*(vz>0. && !houdt?1.35:1.)*dt; vz=std::max(vz,-34.); p.z+=vz*dt;
        if(vz>0.) if(const double dak=g.Roof(p.x,p.y,prev.z)-robot::Lang;p.z>dak && dak>-1.e6) { p.z=std::max(prev.z,dak); vz=0.; }
        const double onder=vloer(p.x,p.y,std::max(p.z,prev.z)-.5);
        if(vz<=0. && p.z<=onder) {
            const double hard=-vz; p.z=onder; los=false; vz=0.; s.klap=std::max(s.klap,0.); staat=std::min(9.,2.5+hard*.32); Meld(nat?Knal::Plons:Knal::Neer,0,p.x,p.y,p.z,Klem(hard/16.,.2,1.)); if(hard>9.) g.motion.landing=.39;
        }
    }
    // Fallen down along a roof or onto a chimney it may have a shoulder in the wall: it slides out of it, by the shortest way.
    if(!thuis) {
        const double om=los?robot::Wijdst*.92:1.3,voet=los && vz<0.?.2:.6; const auto in=[&](double x,double y) { return g.Obstructed(x,y,p.z+voet,om,robot::Lang-1.); };
        if(in(p.x,p.y)) { double ver=99.,a=0.; for(double d=.25;d<3. && ver>9.;d+=.35) for(int k=0;k<12;k++) if(!in(p.x+d*std::cos(k*Pi/6.),p.y+d*std::sin(k*Pi/6.))) { ver=d; a=k*Pi/6.; break; } if(ver<9.) { const double stap=std::min(ver,dt*(los?14.:5.)); p.x+=stap*std::cos(a); p.y+=stap*std::sin(a); if(los) v*=std::exp(-dt*4.); } }
    }
    g.airborne=los; p.speed=v; p.vz=los?vz:0.; p.pitch=p.bank=0.; g.motion.steering=stuur; g.motion.throttle=std::abs(wilGa);

    // ---- Its body follows.
    const double echt=std::hypot(p.x-prev.x,p.y-prev.y)/std::max(1.e-6,dt)*(v<0.?-1.:1.); s.snel+=(echt-s.snel)*(1.-std::exp(-dt*14.));
    const double fase=s.fase; if(!los) s.fase+=robot::Pas(s.snel)*dt; if(!los && std::abs(s.snel)>.6 && Vl(fase*2.)!=Vl(s.fase*2.)) { Meld(nat?Knal::Plons:Knal::Stap,0,p.x+(Vl(s.fase*2.)%2?-1.:1.)*robot::Wijd*-sy,p.y+(Vl(s.fase*2.)%2?-1.:1.)*robot::Wijd*cy,p.z,Klem(std::abs(s.snel)/12.,.3,1.)); }
    if(s.fase>1024.) s.fase-=1024.;
    s.los=Toe(s.los,los?1.:0.,dt*(los?7.:9.)); s.vz=vz;
    // Its knees are a spring.
    double bukt=0.; for(const Doorgang* d:{&Tuin(),&Hier()}) { const double dx=p.x-d->x,dy=p.y-d->y; if(dx*dx+dy*dy<16. && std::abs(p.z-d->z)<1.5) bukt=.85*Klem((3.4-std::abs(dx*std::cos(d->yaw)+dy*std::sin(d->yaw)))/1.4,0.,1.)*(std::abs(dy*std::cos(d->yaw)-dx*std::sin(d->yaw))<d->half+.6?1.:0.); }      // it ducks under the gate
    staat+=(-190.*(s.klap-bukt)-17.*staat)*dt; s.klap=Klem(s.klap+staat*dt,-.12,1.);
    s.bocht+=(Klem(draai*s.snel*.012,-.16,.16)-s.bocht)*(1.-std::exp(-dt*7.)); s.leun+=(Klem((v-s.snel)*.05,-.12,.14)-s.leun)*(1.-std::exp(-dt*8.)); s.kijk+=(Klem(draai*.28,-.6,.6)-s.kijk)*(1.-std::exp(-dt*6.)); s.knik+=(Klem(-op_*.4,-.35,.35)-s.knik)*(1.-std::exp(-dt*5.));
    s.dans=Toe(s.dans,wilDans && !los?1.:0.,dt*4.); if(s.dans>0.) s.maat+=dt*2.05; if(wilDans) p.yaw=Om(p.yaw+(std::fmod(s.maat,16.)>14.?dt*2.05*Pi:0.));      // and round at the end of every figure
    if(zwaait>0.) zwaait-=dt;
    s.zwaai=Toe(s.zwaai,zwaait>.35?1.:0.,dt*4.); s.nee=nee>=0.?std::sin(Pi*Klem(nee/1.1,0.,1.)):0.;
    for(int n=0;n<2;n++) { const double k=n?1.:-1.,x=p.x-k*robot::Wijd*sy,y=p.y+k*robot::Wijd*cy,h=los?0.:Klem(vloer(x,y,p.z)-p.z,-.7,1.2); s.grond[n]+=(h-s.grond[n])*(1.-std::exp(-dt*16.)); }
    Vuist(g,c,dt);
    // What the springs of the car were doing is not for legs; and whoever plays along hears how it stands.
    auto& m=g.motion; m.squat=m.lean=m.compression=m.springSpeed=0.; m.chassis.live=false; for(double& h:m.hub) h=0.;
    g.wagens.open=s.vouw; g.wagens.boom=.25*(s.dans>.5?1:s.zwaai>.5?2:los?3:s.draagt>.5?4:0);

    g.motion.path+=std::hypot(p.x-prev.x,p.y-prev.y); g.airTime=los?g.airTime+dt:0.; if(!los && !nat && weg.Vlak(p.x,p.y,p.z)<-90. && std::hypot(g.safe.x-p.x,g.safe.y-p.y)>6. && p.z>.3) { g.safe=p; g.safe.speed=0.; }
    // A step over deep water: the block that comes up under its foot.
    if(nat && !los) for(int n=0;n<2;n++) { const double k=n?1.:-1.,x=p.x-k*robot::Wijd*sy+.2*cy,y=p.y+k*robot::Wijd*cy+.2*sy; for(int a=-1;a<=1;a++) for(int b=-1;b<=1;b++) if(std::abs(a)+std::abs(b)<2) { const int i=Vl(x+a*.8),j=Vl(y+b*.8); if(!Eiland::Boven(i+.5,j+.5,0.) || Water(g,i+.5,j+.5,p.z)>-90.) { const int q=weg.Leg(i,j,p.z-.02,n?WolBlauw:WolHemel,true); if(q>=0) weg.steen[size_t(q)].rust=std::max(0.,Weg::Blijft-2.2); } } }
    return true;
}

// ---------------------------------------------------------------- its fists
void Rit::Vuist(Game& g,const Control& c,double dt)
{
    auto& s=stand; const bool begin=doe && !wasDoe_; wasDoe_=doe; (void)c;
    s.draagt=Toe(s.draagt,pakt>=0 && s.daad!=robot::Daad::Gooi?1.:0.,dt*5.);
    if(s.daad!=robot::Daad::Niets) {
        const double was=s.deed; s.deed+=dt/(s.daad==robot::Daad::Stomp?.46:s.daad==robot::Daad::Pak?.5:.55);
        if(s.daad==robot::Daad::Stomp && was<.40 && s.deed>=.40) Slag(g);
        if(s.daad==robot::Daad::Gooi && was<.42 && s.deed>=.42) Gooi(g);
        if(s.deed>=1.) { s.daad=robot::Daad::Niets; s.deed=0.; }
        else return;
    }
    if(!doe || Bezig()) return;
    const Pose& p=g.Player(); const double cy=std::cos(p.yaw),sy=std::sin(p.yaw);
    if(pakt>=0) { if(begin) { s.daad=robot::Daad::Gooi; s.deed=0.; wilDans=false; zwaait=0.; } return; }
    // Something that lies loose before its feet? Then it takes that.
    if(begin) {
        int beste=-1; double d=4.6; for(size_t n=0;n<g.props.size();n++) {
            const Prop& t=g.props[n]; if(t.gone || t.held || t.kind==Toy::Wrecker || t.kind==Toy::Fuel || t.kind==Toy::Plank || t.body<0) continue; const double dx=t.x-p.x,dy=t.y-p.y,a=dx*cy+dy*sy,b=dy*cy-dx*sy; if(a<-.9 || std::abs(b)>2.8 || t.z>p.z+2.6 || t.z<p.z-1.4) continue;
            if(const double e=std::hypot(dx,dy);e<d) { d=e; beste=int(n); }
        }
        const bool graaft=Eiland::Boven(p.x+2.*cy,p.y+2.*sy,0.);
        if(beste>=0 || !graaft) {
            wilDans=false; zwaait=0.; eigen=beste<0;
            if(eigen) {
                // Nothing there: then it takes a block out of its own belly.
                wagen::Deed af; af.lays=int(Toy::BrickYellow); af.many=1; af.big=2.2; af.from[0]=1.; af.from[2]=2.6; beste=g.loads.Lay(g,af,p,v,++slagen);
            }
            if(beste>=0) { pakt=beste; s.daad=robot::Daad::Pak; s.deed=eigen?.45:0.; sinds=0.; const Prop& t=g.props[size_t(beste)]; Meld(Knal::Pak,uint8_t(eigen),t.x,t.y,t.z+.5); }
            return;
        }
    }
    if(!Eiland::Boven(p.x+2.*cy,p.y+2.*sy,0.)) return;
    // Digging: left and right by turns, once low and once high, so that it can walk on into the hole. Looking up or down it digs that way.
    wilDans=false; zwaait=0.; ++slagen; s.hand=slagen%2?1:-1; s.daad=robot::Daad::Stomp; s.deed=0.; s.hoog=op_<-.35?.75:op_>.35?-.75:slagen%2?.36:-.12;
}
// The blow lands: a round bite out of the blocks.
void Rit::Slag(Game& g)
{
    const Pose& p=g.Player(); const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),ver=op_<-.35?1.2:2.1,hoog=op_<-.35?-.4:op_>.35?4.8:slagen%2?1.35:3.75,r=1.95; const double x=p.x+ver*cy,y=p.y+ver*sy,z=p.z+hoog;
    Meld(Knal::Stomp,0,x,y,z); if(!van_ || !Eiland::Boven(x,y,1.)) return;
    Wereld& w=van_->Echt(); w.stappen.emplace_back(); if(w.stappen.size()>400) w.stappen.erase(w.stappen.begin(),w.stappen.begin()+100);
    const double a=x-HoekX,b=y-HoekY,h=z-Onder; int n=0; uint8_t eerste=0;
    // Straight ahead the floor stays: it walks into its hole, not into a pit.
    const int laagst=op_<-.35?0:Vl(p.z-Onder+.2);
    const bool recht=std::abs(op_)<=.35; const int voet=Vl(p.z-Onder+.2),k0=recht?voet+(slagen%2?0:3):std::max(laagst,Vl(h-r)),k1=recht?k0+2:Vl(h+r);
    for(int k=k0;k<=k1;k++) for(int j=Vl(b-3.);j<=Vl(b+3.);j++) for(int i=Vl(a-3.);i<=Vl(a+3.);i++) {
        // Straight ahead: a gate as high and as wide as itself, low and high by turns. Else a round bite.
        const double vlak=(i+.5-a)*(i+.5-a)+(j+.5-b)*(j+.5-b),voor=(i+.5-a)*cy+(j+.5-b)*sy+ver,naast=std::abs((j+.5-b)*cy-(i+.5-a)*sy); if(!Binnen(i,j,k)) continue;
        if(recht?vlak>(k==voet+5?3.1:4.) && !(voor>-.2 && voor<ver+.3 && naast<robot::Romp+.72):vlak+(k+.5-h)*(k+.5-h)>r*r) continue;
        const uint8_t s=w.g.At(i,j,k); if(s==Lucht || s==blok::Water || s==Bodem || s==Kist) continue;
        if(!eerste) eerste=s;
        n+=w.Weg({i,j,k},false);
    }
    if(n) { w.sinds=0.; Meld(Knal::Graaf,eerste,x,y,z,Klem(n/14.,.3,1.)); } else if(w.stappen.back().empty()) w.stappen.pop_back();
}
void Rit::Houd(Game& g)
{
    if(pakt<0 || size_t(pakt)>=g.props.size()) { pakt=-1; return; }
    Prop& t=g.props[size_t(pakt)]; if(t.gone || t.body<0) { pakt=-1; return; }
    const Pose& p=g.Player(); double h[3]; robot::Handen(deel,h); const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),mee=stand.daad==robot::Daad::Pak?Klem((stand.deed-.35)/.5,0.,1.):1.;
    body::Body& b=g.bodies.bodies[size_t(t.body)]; const double half=ToyMiddle(t.kind)*t.size; const double q[3]={p.x+h[0]*cy-h[1]*sy,p.y+h[0]*sy+h[1]*cy,p.z+h[2]+half*.35};
    const double k=mee>=1.?1.:.35*mee; b.x={b.x.x+(q[0]-b.x.x)*k,b.x.y+(q[1]-b.x.y)*k,b.x.z+(q[2]-b.x.z)*k}; b.v={v*cy,v*sy,vz}; b.w={0.,0.,0.}; b.q=body::Attitude(p.yaw,0.,0.); b.ghost=.5; g.bodies.Wake(t.body); t.awake=t.moved=true; t.x=b.x.x; t.y=b.x.y; t.z=b.x.z-half; t.q=b.q;
}
void Rit::Gooi(Game& g)
{
    if(pakt<0 || size_t(pakt)>=g.props.size()) { pakt=-1; return; }
    Prop& t=g.props[size_t(pakt)]; pakt=-1; if(t.body<0) return;
    const Pose& p=g.Player(); const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),hard=17.+std::max(0.,v)*.8,op=6.5+5.*std::max(0.,op_);
    body::Body& b=g.bodies.bodies[size_t(t.body)]; b.v={hard*cy,hard*sy,op}; b.w={-sy*4.,cy*4.,.6}; b.ghost=.4; g.bodies.Wake(t.body); t.awake=t.moved=true; Meld(Knal::Gooi,0,b.x.x,b.x.y,b.x.z);
}
}
