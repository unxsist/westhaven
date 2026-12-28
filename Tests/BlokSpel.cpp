// The island of blocks inside the whole game (IslandBlokSpel.cpp, IslandBlokWereld.cpp): he walks, digs a gallery that he fits in, climbs a tower that he builds under
// himself, walks a bridge out over the water, goes through the gates on foot and in a car, falls off the island in the sky, gets help with R, and gets everything back that he
// built. And a wild child that does all of it at once for hours.      BlokSpel [wild <hours> <seed>]
#include "IslandSim.h"
#include "IslandBlokWereld.h"
#include "IslandBlokBewaar.h"
#include "IslandAtlas.h"
#include "IslandView.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
using namespace island;
namespace
{
int slecht=0; void Must(bool goed,const std::string& wat,const std::string& hoe="") { std::printf("  %s %s%s%s\n",goed?"ok   ":"FAIL ",wat.c_str(),hoe.empty()?"":": ",hoe.c_str()); slecht+=!goed; }
template<class... A> std::string S(const char* f,A... a) { char b[400]; std::snprintf(b,sizeof b,f,double(a)...); return b; }
constexpr double Dt=1./60.,Pi=3.14159265358979;
double X(double x) { return blok::HoekX+x; } double Y(double y) { return blok::HoekY+y; }
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=g.chute=g.skydive=g.swim=false; g.blokken.Off(); }
void Op(Game& g,const char* oord,double dx=0.,double dy=0.) { const blok::Oord& o=blok::Waar(oord); const auto& w=g.blokken.Echt(); Put(g,X(o.x+dx),Y(o.y+dy),blok::Stahoogte(w.g,o.x+dx,o.y+dy,o.z+.4),o.yaw); }
// As the lens stands behind him: 4.4 metres back along the way he looks, the middle of the picture a little above his head.
Control Kijk(const Game& g,double yaw,double pitch) { Control c; c.viewYaw=yaw; const Pose& p=g.fleet[size_t(Foot)]; auto& h=c.blok; h.richt=true; h.lijn[0]=std::cos(yaw)*std::cos(pitch); h.lijn[1]=std::sin(yaw)*std::cos(pitch); h.lijn[2]=std::sin(pitch); h.oog[0]=p.x-h.lijn[0]*4.4; h.oog[1]=p.y-h.lijn[1]*4.4; h.oog[2]=p.z+1.75-h.lijn[2]*4.4; return c; }
struct Toen { double op=0.,tijd=0.; };
const Pose& Hij(const Game& g) { return g.fleet[size_t(Foot)]; }

void Spelen()
{
    auto g_=std::make_unique<Game>(); Game& g=*g_; blok::Wereld& w=g.blokken.Echt();
    // Walking off, and the game knows that it is ours.
    { const auto& d=blok::Hier(); Put(g,d.x+3.*std::cos(d.yaw),d.y+3.*std::sin(d.yaw),d.z,d.yaw); } const double x00=Hij(g).x,y00=Hij(g).y; Control c=Kijk(g,Hij(g).yaw,-.2); c.go=1.; double pas=0.; for(double t=0.;t<2.;t+=Dt) { c=Kijk(g,Hij(g).yaw,-.2); c.go=1.; g.Step(c,Dt); pas=std::max(pas,g.motion.gait); }
    Must(g.blokken.loopt,"on the island the blocks move him",S("%.1f m on in 2 s, z %.2f, pace %.1f",std::hypot(Hij(g).x-x00,Hij(g).y-y00),Hij(g).z,pas));
    Must(std::hypot(Hij(g).x-x00,Hij(g).y-y00)>6. && pas>4.,"he walks as fast as anywhere");

    // A tap takes one block, holding on a gallery that he walks into.
    { Op(g,"mijn",0.,0.); const double yaw=0.; const auto& o=blok::Waar("mijn"); int i0=0; for(int i=int(o.x)-14;i<int(o.x)+24;i++) if(w.g.Vast(i,int(o.y)-9,int(o.z)+3) && w.g.Vast(i,int(o.y)-9,int(o.z)+4) && w.g.Vast(i+6,int(o.y)-9,int(o.z)+4)) { i0=i; break; }
        const double y=int(o.y)-9+.5,x=i0-.6; double z=blok::Stahoogte(w.g,x,y,o.z+1.); Put(g,X(x),Y(y),z,yaw); Control k=Kijk(g,yaw,-.1); k.blok.weg=true; const size_t voor=w.stappen.size(); g.Step(Kijk(g,yaw,-.1),Dt); g.Step(k,Dt); int weg=0; for(size_t n=voor;n<w.stappen.size();n++) weg+=int(w.stappen[n].size()); Must(weg==1,"one tap is one block",S("%.0f",weg));
        g.Step(Kijk(g,yaw,-.1),Dt); const double x0=Hij(g).x; for(double t=0.;t<9.;t+=Dt) { k=Kijk(g,yaw,-.1); k.blok.weg=true; k.go=1.; g.Step(k,Dt); } int nu=0; for(size_t n=voor;n<w.stappen.size();n++) nu+=int(w.stappen[n].size());
        Must(Hij(g).x-x0>6. && std::abs(Hij(g).z-z)<1.6,"holding on he digs a gallery and walks into it",S("%.1f m in 9 s, %.0f blocks, z %.1f to %.1f",Hij(g).x-x0,nu,z,Hij(g).z));
        const auto af=w.g.Alles(); (void)af; k=Kijk(g,yaw,0.); for(int n=0;n<4;n++) { k.blok.terug=true; g.Step(k,Dt); k.blok.terug=false; g.Step(k,Dt); } int anders=0; for(int q=0;q<blok::Cellen;q++) anders+=w.g.Alles()[size_t(q)]!=blok::Basis().Alles()[size_t(q)]; Must(!anders,"undone, the mountain is whole again",S("%.0f blocks differ",anders));
        for(double t=0.;t<1.5;t+=Dt) g.Step(Kijk(g,yaw,0.),Dt);
        Must(blok::Past(w.g,Hij(g).x-X(0),Hij(g).y-Y(0),Hij(g).z+.02),"and he is not left inside it"); }

    // Straight down with the other button: a tower under his feet. And off it again.
    { Op(g,"weide"); const double z=Hij(g).z; g.Step(Kijk(g,0.,-1.4),Dt); double sprong=0.,vorig=z; for(double t=0.;t<4.;t+=Dt) { Control k=Kijk(g,0.,-1.4); k.blok.zet=true; g.Step(k,Dt); sprong=std::max(sprong,std::abs(Hij(g).z-vorig)); vorig=Hij(g).z; } Must(Hij(g).z-z>9. && !g.airborne,"a tower grows under his feet",S("%.1f m in 4 s, %.2f m a picture at most",Hij(g).z-z,sprong));
        Control k; const double top=Hij(g).z; for(double t=0.;t<4.;t+=Dt) { k=Kijk(g,Pi,-.2); k.go=1.; g.Step(k,Dt); } Must(Hij(g).z<top-3.,"and he gets down from it",S("z %.1f, was %.1f",Hij(g).z,z)); }

    // Out over the water: the floor goes on before his feet.
    { Op(g,"steiger",2.5); const double yaw=Pi*.5; for(double t=0.;t<4.;t+=Dt) { Control k=Kijk(g,yaw,-.12); k.go=.8; g.Step(k,Dt); if(g.swim) break; } const bool nat=g.swim; Op(g,"steiger",2.5); g.Step(Kijk(g,yaw,-.12),Dt); double x0=Hij(g).y; bool natter=false; for(double t=0.;t<14.;t+=Dt) { Control k=Kijk(g,yaw,-.12); k.blok.zet=true; k.go=.45; g.Step(k,Dt); if(!natter && g.swim) std::printf("      falls in at %.2f %.2f %.2f\n",Hij(g).x-X(0),Hij(g).y-Y(0),Hij(g).z); natter|=g.swim; } Must(nat && !natter && Hij(g).y-x0>9.,"he walks a bridge out over the sea",S("%.1f m, fell in without: %.0f, with: %.0f",Hij(g).y-x0,nat,natter)); }

    // Off the island in the sky: a parachute, and he lands among the blocks and walks on.
    { Op(g,"lucht"); double t=0.; bool chute=false; for(;t<60.;t+=Dt) { Control k=Kijk(g,Pi*.5,-.2); k.go=1.; g.Step(k,Dt); chute|=g.chute; if(chute && !g.airborne && t>3.) break; } for(double u=0.;u<2.;u+=Dt) { Control k=Kijk(g,0.,-.2); k.go=1.; g.Step(k,Dt); } Must(chute && (g.blokken.loopt || g.swim),"off the island in the sky he floats down",S("%.0f s, lands at %.0f, %.0f on %.1f",t,Hij(g).x-X(0),Hij(g).y-Y(0),Hij(g).z)); }

    // The lake: swimming, diving, and out of it again; and from the jetty round to the beach through the open sea.
    { const auto& o=blok::Waar("meer"); Put(g,X(o.x),Y(o.y),o.z+3.); g.airborne=true; for(double t=0.;t<20. && !g.swim;t+=Dt) { Control k=Kijk(g,o.yaw,-.2); k.go=1.; g.Step(k,Dt); } const bool in=g.swim; const double op=g.tide; for(double t=0.;t<3.;t+=Dt) { Control k=Kijk(g,o.yaw,-.2); k.up=-1.; g.Step(k,Dt); } const double diep=op-Hij(g).z; for(double t=0.;t<30. && g.swim;t+=Dt) { Control k=Kijk(g,o.yaw+Pi,-.2); k.go=1.; g.Step(k,Dt); } Must(in && op>2. && diep>2. && !g.swim,"he swims in the lake, dives and climbs out",S("water at %.1f, %.1f m under it",op,diep)); }
    // Down the slide of ice without touching anything: the lens comes along behind him, slower than the bends.
    { Put(g,X(134.5),Y(56.5),45.); sight::Chase oog; oog.yaw=0.; int n=0,gezicht=0,weg=0; double af=0.,snelst=0.,kort=0.,langst=0.; for(double t=0.;t<45. && !(w.v.zwemt && t>5.);t+=Dt) { Control c; c.go=t<1.6?.8:0.; const double was=oog.yaw; oog.Look(g,c,sight::Hand{},Dt); g.Step(c,Dt); oog.given=c; sight::Scene s; s.cut=t<.1; const sight::Lens l=oog.Follow(g,s,Dt);
        if(t>.3) snelst=std::max(snelst,std::abs(std::remainder(oog.yaw-was,2.*Pi))/Dt); if(g.blokken.Glijdt()) { const double q=std::abs(std::remainder(std::atan2(w.v.vy,w.v.vx)-oog.yaw,2.*Pi)); ++n; af+=q; gezicht+=q>1.57;
          // Is he to be seen? Something between the lens and his chest, or the lens so close that he fades away.
          const double dx=Hij(g).x-l.eye.x,dy=Hij(g).y-l.eye.y,dz=Hij(g).z+1.1-l.eye.z,ver=std::sqrt(dx*dx+dy*dy+dz*dz); const bool dicht=ver<1.2 || g.blokken.Vrij(l.eye.x,l.eye.y,l.eye.z,dx,dy,dz,.05)<.93; kort=dicht?kort+Dt:0.; langst=std::max(langst,kort); weg+=dicht; if(dicht && kort>.2) std::printf("      hidden at %.2f s: he %.1f %.1f %.1f goes %.2f looks %.2f pitch %.2f, lens %.1f off, %.1f up, free %.2f\n",t,Hij(g).x-X(0),Hij(g).y-Y(0),Hij(g).z,std::atan2(w.v.vy,w.v.vx),oog.yaw,l.pitch,ver,l.eye.z-Hij(g).z,g.blokken.Vrij(l.eye.x,l.eye.y,l.eye.z,dx,dy,dz,.05)); } }
      Must(n>600 && gezicht<n/50 && af/std::max(1,n)<.6 && snelst<2.,"down the slide the lens looks where he goes",S("%.0f s, off by %.2f rad on average, turns %.2f rad/s at most",n*Dt,af/std::max(1,n),snelst));  Must(langst<.45 && weg<n/20,"and he stays in the picture but for the moment that he drops off a ledge",S("%.2f s out of it at most, %.0f of %.0f pictures",langst,weg,n)); }
    { const auto& o=blok::Waar("steiger"); Put(g,X(-9.),Y(o.y+6.),-1.); g.swim=true; g.Step(Control{},Dt); const bool open=!g.blokken.loopt && g.swim; double hap=0.,vorig=Hij(g).z; double t=0.; for(;t<60. && (g.swim || !g.blokken.loopt);t+=Dt) { Control k=Kijk(g,0.,-.1); k.go=1.; g.Step(k,Dt); hap=std::max(hap,std::abs(Hij(g).z-vorig)); vorig=Hij(g).z; } Must(open && g.blokken.loopt && !g.swim,"out of the open sea he swims ashore",S("%.0f s, on %.1f, %.2f m a picture at most",t,Hij(g).z,hap)); }

    // Into a car that stands among the blocks: from then on the picture and the row belong to the car. Out of it: to the blocks again.
    { const auto& o=blok::Waar("poort"); Pose& r=g.fleet[size_t(Rally)]; r={}; r.x=X(o.x+8.); r.y=Y(o.y); r.z=9.; g.present[size_t(Rally)]=true; Op(g,"poort",8.,-2.4); for(double t=0.;t<.5;t+=Dt) g.Step(Kijk(g,0.,-.1),Dt); const bool eerst=g.blokken.loopt; Control k=Kijk(g,1.57,-.1); k.use=true; g.Step(k,Dt); for(double t=0.;t<.4;t+=Dt) g.Step(Control{},Dt); const bool in=g.active!=Foot,weg=!g.blokken.loopt; k=Control{}; k.use=true; g.Step(k,Dt); for(double t=0.;t<1.;t+=Dt) g.Step(Kijk(g,0.,-.1),Dt);
      Must(eerst && in && weg && g.active==Foot && g.blokken.loopt,"into a car and out of it among the blocks",S("on foot %.0f, in %.0f, let go %.0f, on foot again %.0f",eerst,in,weg,g.blokken.loopt)); }
    // Off the end of the jetty with full gas: a splash, and it stands on the jetty again with its nose to the land, not before the gate.
    { const auto& o=blok::Waar("steiger"); Pose& r=g.fleet[size_t(Rally)]; r={}; r.x=X(o.x+34.); r.y=Y(o.y); r.z=9.; r.yaw=Pi; g.SetActiveForTest(Rally); bool plons=false; double t=0.; for(;t<14.;t+=Dt) { Control k; k.go=plons?0.:1.; k.viewYaw=Pi; g.Step(k,Dt); const bool nat=r.z<.2; if(plons && !nat) break; plons|=nat; } for(double u=0.;u<.5;u+=Dt) g.Step(Control{},Dt);
      Must(plons && g.active==Rally && r.x<X(o.x+19.) && r.x>X(o.x-2.) && r.z>.3 && std::cos(r.yaw)>.8,"off the jetty: a splash, and back on it",S("after %.0f s at %.1f, %.1f, z %.1f, yaw %.2f",t,r.x-blok::HoekX,r.y-blok::HoekY,r.z,r.yaw)); }

    // Driving about in the village: a wall between the car and the lens is cut out of the picture, and the lens comes closer for it.
    { std::mt19937 lot(5); const auto trek=[&](double lo,double hi) { return lo+(hi-lo)*double(lot()%10001)/1.e4; }; const auto& o=blok::Waar("poort"); Pose& r=g.fleet[size_t(Rally)]; const auto zet=[&] { r={}; r.x=X(o.x+8.); r.y=Y(o.y); r.z=9.; r.yaw=trek(-3.,3.); g.SetActiveForTest(Rally); }; zet();
      sight::Chase oog; oog.yaw=r.yaw; int n=0,weg=0; double duur=0.,go=1.,stuur=0.,rem=0.; for(double t=0.;t<240.;t+=Dt) {
        if((duur-=Dt)<0.) { duur=trek(.4,2.5); const double k=trek(0.,1.); go=k<.72?trek(.3,1.):0.; rem=k>.82?trek(.4,1.):0.; stuur=trek(0.,1.)<.45?0.:trek(-1.,1.); }
        Control k; k.go=go; k.brake=rem; k.steer=stuur; k.viewYaw=oog.yaw; const Pose was=r; oog.Look(g,k,sight::Hand{},Dt); g.Step(k,Dt); oog.given=k; bool knip=t<.1 || std::hypot(r.x-was.x,r.y-was.y)>3.; if(!blok::Eiland::Boven(r.x,r.y) || g.active!=Rally) { zet(); knip=true; }
        sight::Scene s; s.cut=knip; const sight::Lens l=oog.Follow(g,s,Dt); const double dx=l.eye.x-r.x,dy=l.eye.y-r.y,dz=l.eye.z-r.z-1.,ver=std::sqrt(dx*dx+dy*dy+dz*dz),vrij=blok::Vrij(w.g,r.x-X(0),r.y-Y(0),r.z+1.,dx,dy,dz,ver,.05,2); ++n; weg+=vrij<ver-.1 && l.clip<ver-vrij-.25; }
      Must(weg<n/50,"driving through the village he sees his car",S("%.2f%% of the time a wall is before it",100.*weg/n)); }

    // R in a deep hole: outside again. Twice: at the gate.
    { Op(g,"weide"); g.Step(Kijk(g,0.,-1.4),Dt); for(double t=0.;t<3.;t+=Dt) { Control k=Kijk(g,0.,-1.4); k.blok.weg=true; g.Step(k,Dt); } const double diep=Hij(g).z; Control k=Kijk(g,0.,0.); k.reset=true; w.hulp=99.; g.Step(k,Dt); const double op=Hij(g).z; g.Step(Kijk(g,0.,0.),Dt); g.Step(k,Dt); const auto& d=blok::Hier(); Must(op>diep+3.,"R brings him out of the deepest hole",S("from %.1f to %.1f",diep,op)); Must(std::hypot(Hij(g).x-d.x,Hij(g).y-d.y)<4.,"and once more to the gate"); }

    // The gates.
    { const auto& d=blok::Tuin(); double minst=9.; for(int kant:{-1,1}) { const double o=(d.half+.5)*kant; Put(g,d.x+3.*std::cos(d.yaw)-o*std::sin(d.yaw),d.y+3.*std::sin(d.yaw)+o*std::cos(d.yaw),d.z,d.yaw+Pi); const int was=g.blokken.door; for(double t=0.;t<2.;t+=Dt) { Control k; k.viewYaw=d.yaw+Pi; k.go=1.; g.Step(k,Dt); minst=std::min(minst,(Hij(g).x-d.x)*std::cos(d.yaw)+(Hij(g).y-d.y)*std::sin(d.yaw)); } Must(g.blokken.door==was,"not through a post"); } Must(minst>.5 && minst<1.2,"the posts of the gate in his garden stop him",S("%.2f m from the middle",minst)); }
    { const auto &a=blok::Tuin(),&b=blok::Hier(); const auto loop=[&](const blok::Doorgang& d) { const int was=g.blokken.door; Put(g,d.x+3.*std::cos(d.yaw),d.y+3.*std::sin(d.yaw),d.z,d.yaw+Pi); for(double t=0.;t<4. && g.blokken.door==was;t+=Dt) { Control k=Kijk(g,d.yaw+Pi,-.1); k.go=1.; g.Step(k,Dt); } return g.blokken.door-was; };
        const int heen=loop(a); const double ver=std::hypot(Hij(g).x-b.x,Hij(g).y-b.y); const int terug=loop(b); const double thuis=std::hypot(Hij(g).x-a.x,Hij(g).y-a.y); Must(heen==1 && terug==1 && ver<3. && thuis<3.,"through the gate and back",S("%.1f m before the one, %.1f m before the other",ver,thuis));
        const Vehicle auto1=Rally; Pose& r=g.fleet[size_t(auto1)]; r={}; r.x=a.x+9.*std::cos(a.yaw); r.y=a.y+9.*std::sin(a.yaw); r.z=a.z; r.yaw=a.yaw+Pi; g.SetActiveForTest(auto1); const int was=g.blokken.door; for(double t=0.;t<6. && g.blokken.door==was;t+=Dt) { Control k; k.go=.4; k.viewYaw=a.yaw+Pi; g.Step(k,Dt); } Must(g.blokken.door==was+1 && std::hypot(r.x-b.x,r.y-b.y)<8.,"a car drives through as well",S("%.1f m on, %.1f m/s, z %.2f",std::hypot(r.x-b.x,r.y-b.y),r.speed,r.z)); }

    // A car on the strip by the sea: it rolls, a wall stops it, and it goes back.
    { const auto& o=blok::Waar("baan"); const Vehicle a=Rally; Pose& r=g.fleet[size_t(a)]; r={}; r.x=X(o.x); r.y=Y(o.y); r.z=o.z; r.yaw=o.yaw; g.SetActiveForTest(a); double hap=0.,vorig=r.z; for(double t=0.;t<4.;t+=Dt) { Control k; k.go=.6; k.viewYaw=r.yaw; g.Step(k,Dt); hap=std::max(hap,std::abs(r.z-vorig)); vorig=r.z; } Must(std::hypot(r.x-X(o.x),r.y-Y(o.y))>15. && hap<.12,"a car rolls over the strip",S("%.0f m, %.2f m up or down a picture",std::hypot(r.x-X(o.x),r.y-Y(o.y)),hap)); 
        const auto& m=blok::Waar("weide"); r={}; r.x=X(m.x); r.y=Y(m.y); r.z=blok::Stahoogte(w.g,m.x,m.y,m.z+1.); r.yaw=0.; g.SetActiveForTest(a); for(double t=0.;t<12.;t+=Dt) { Control k; k.go=.5; k.viewYaw=r.yaw; g.Step(k,Dt); } int in=blok::Dicht(w.g,r.x-X(0),r.y-Y(0),r.z+1.2,.6,.4); Must(!in && r.z>.5,"over the meadow it ends against something, never in it",S("at %.0f, %.0f on %.1f",r.x-X(0),r.y-Y(0),r.z)); }

    // A chest: E opens it, once, and what was in it lies in his hand.
    { int d=-1,welke=0; for(int m=0;m<int(blok::Kisten().size()) && d<0;m++) for(int q=0;q<4;q++) { const blok::Cel k0=blok::Uit(blok::Kisten()[size_t(m)]); const int i=k0.i+(q==0)-(q==1),j=k0.j+(q==2)-(q==3); if(!w.g.Vast(i,j,k0.k) && !w.g.Vast(i,j,k0.k+1) && w.g.Vast(i,j,k0.k-1)) { d=q; welke=m; Put(g,X(i+.5),Y(j+.5),blok::Onder+k0.k); break; } } w.open=0; g.Step(Control{},Dt); Control k; k.use=true; g.Step(k,Dt); const uint32_t een=w.open; g.Step(Control{},Dt); g.Step(k,Dt); Must(d>=0 && een && !(een&(een-1)) && (w.open&een) && w.vak==8,"a chest opens with E, once",S("chest %.0f from side %.0f, opened %.0f then %.0f, at place %.0f, on the island %.0f, ",welke,d,een,w.open,w.vak,g.blokken.loopt)+S("he is %.1f %.1f %.1f",Hij(g).x-X(0),Hij(g).y-Y(0),Hij(g).z)); }

    // Kept and read back.
    { std::mt19937 r(4); for(int n=0;n<900;n++) w.Zet(int(r()%unsigned(blok::Cellen)),uint8_t(1+r()%(blok::Soorten-1)),nullptr); w.rij[3]=blok::Goud; const std::string s=g.blokken.Bewaar(); Game h; const bool goed=h.blokken.Lees(s); Must(goed && h.blokken.in->g.Alles()==w.g.Alles() && h.blokken.in->rij==w.rij && h.blokken.in->open==w.open,"what he built comes back",S("%.0f bytes",double(s.size()))); int door=0; for(int n=0;n<300;n++) { std::string k=s; if(n%2) k.resize(r()%k.size()); else k[r()%k.size()]^=char(1+r()%255); door+=h.blokken.Lees(k); } Must(!door && h.blokken.in->g.Alles()==w.g.Alles(),"a broken file changes nothing"); }

    // With the wall of all the blocks open he stands still, and what he takes from it is in his hand.
    { Op(g,"poort"); for(int n=0;n<5;n++) g.Step(Kijk(g,0.,0.),Dt); Control k=Kijk(g,0.,0.); k.blok.muur=true; g.Step(k,Dt); const Pose p=Hij(g); for(int n=0;n<60;n++) { k=Kijk(g,0.,0.); k.go=1.; k.blok.weg=true; g.Step(k,Dt); } const bool stil=std::hypot(Hij(g).x-p.x,Hij(g).y-p.y)<.6; k=Kijk(g,0.,0.); k.blok.vak=2; g.Step(k,Dt); k.blok.vak=-1; k.blok.kies=blok::Lamp; k.blok.muur=true; g.Step(k,Dt); Must(stil && !w.muur && w.Hand()==blok::Lamp && w.vak==2,"the wall with all the blocks"); }
}

// Over the map, on foot and in whatever he sits: he comes out on the island or beside it, never inside a block, and what he sat in is still under him.
void Kaart()
{
    const Atlas atlas; const Spot* plek=nullptr; for(const Spot& s:Atlas::Spots()) if(s.mark==189) plek=&s;
    Must(plek!=nullptr,"it is on the map"); if(!plek) return;
    std::vector<size_t> met{size_t(Foot)}; { auto g=std::make_unique<Game>(); for(size_t i=0;i<g->fleet.size();i++) if(i!=size_t(Foot)) met.push_back(i); }
    int binnen=0,weg=0,kwijt=0,ver=0; std::string wie;
    for(size_t i:met) {
        auto g=std::make_unique<Game>(); g->SetActiveForTest(Vehicle(i)); atlas.Bring(*g,plek->x,plek->y,plek->yaw<8.?plek->yaw:0.,plek->floor); Control c; bool vast=false,mis=false;
        for(int k=0;k<180;k++) { g->Step(c,Dt); const Pose& p=g->Player(); mis|=!(std::isfinite(p.x) && std::isfinite(p.z)); vast=blok::Eiland::Boven(p.x,p.y) && g->blokken.Solid(p.x,p.y,p.z+.1,.3,1.2); }
        const Pose& p=g->Player(); const bool land=g->active==Foot || g->Driving(),op=blok::Eiland::Boven(p.x,p.y,4.) && p.z>.5; const double af=std::hypot(p.x-plek->x,p.y-plek->y);
        binnen+=vast||mis; weg+=land && !op; kwijt+=g->active!=Vehicle(i); ver+=af>420.; if(vast||mis||(land&&!op)||g->active!=Vehicle(i)||af>420.) wie+=S(" %.0f(%.0f m, z %.1f)",double(i),af,p.z)+(vast?" inside":"")+(g->active!=Vehicle(i)?" lost":"");
    }
    Must(!binnen && !weg,"over the map with every ride there is: on the island, never in a block",S("%.0f rides, in a block %.0f, beside it %.0f, left behind %.0f, far %.0f",met.size(),binnen,weg,kwijt,ver)+wie);
}

// His own file: the power goes at every single step of writing, and what he finds the next time is always his island, the old or the new one. And whatever is broken costs him nothing else.
struct Uit {};
struct Schijf : spelers::Disk
{
    std::map<std::string,std::string> f; int stap=0,knip=-1,half=0; bool dicht=false;
    void Nu(const std::function<void()>& deels) { if(stap++==knip) { deels(); throw Uit(); } }
    bool Read(const std::string& p,std::string& o) override { o.clear(); const auto i=f.find(p); if(i==f.end()) return false; o=i->second; return true; }
    bool Write(const std::string& p,const std::string& b) override { if(dicht) return false; Nu([&] { if(half==1) f[p]=b.substr(0,b.size()/2); if(half==2) f[p]=std::string(b.size(),'\0'); }); f[p]=b; return true; }
    bool Move(const std::string& a,const std::string& b) override { if(dicht || !f.count(a)) return false; Nu([&] { if(half) { f[b]=f[a]; f.erase(a); } }); f[b]=f[a]; f.erase(a); return true; }
    bool Make(const std::string&) override { return !dicht; }
    bool Drop(const std::string& p) override { if(dicht) return false; Nu([] {}); f.erase(p); return true; }
    bool There(const std::string& p) override { return f.count(p)>0; }
    int64_t When(const std::string&) override { return 0; }
    std::vector<spelers::Disk::Entry> List(const std::string& m) override { std::vector<spelers::Disk::Entry> uit; for(const auto& [p,b]:f) if(p.size()>m.size() && p.compare(0,m.size(),m)==0 && p[m.size()]=='/' && p.find('/',m.size()+1)==std::string::npos) uit.push_back({p.substr(m.size()+1),false}); return uit; }
    std::shared_ptr<void> Claim(const std::string&) override { return std::make_shared<int>(0); }
};
void Bestand()
{
    auto een=std::make_unique<blok::Wereld>(); een->g=blok::Basis(); const auto bouw=[&](int n) { for(int k=0;k<n;k++) een->g.Zet(60+k%9,90+k/9%9,12+k/81,uint8_t(1+n%7)); return een->Bewaar(); };
    const std::string oud=bouw(20),nieuw=bouw(300); auto terug=std::make_unique<blok::Wereld>(); std::string las,woord; const auto goed=[&](const std::string& b) { if(!terug->Lees(b)) return false; las=b; return true; };
    int kwijt=0,keer=0; for(int half=0;half<3;half++) for(int knip=0;knip<12;knip++) {
        Schijf d; for(int n=0;n<5;n++) d.f["wie/Blokken/2026122"+std::to_string(n)+"-1200.blok"]=oud; blok::Kluis k; k.map="wie"; k.Schrijf(d,"20261226-1000",oud); d.stap=0; d.knip=knip; d.half=half; blok::Kluis m; m.map="wie";
        try { m.Schrijf(d,"20261227-1000",nieuw); } catch(const Uit&) {} d.knip=-1; las.clear(); blok::Kluis l; l.map="wie"; kwijt+=!l.Lees(d,"20261228-1000",goed,woord) || (las!=oud && las!=nieuw); ++keer;
        // And he goes on building after it.
        kwijt+=!l.Schrijf(d,"20261228-1000",nieuw) || !l.Lees(d,"20261228-1001",goed,woord) || las!=nieuw; size_t kopieen=0; for(const auto& [p,b]:d.f) kopieen+=p.find("/Blokken/2")!=std::string::npos; kwijt+=kopieen>6; }
    Must(!kwijt,"the power goes at every step: his island is always there",S("%.0f times",keer));
    { Schijf d; blok::Kluis k; k.map="wie"; k.Schrijf(d,"20261226-1000",oud); { blok::Kluis m; m.map="wie"; m.Schrijf(d,"20261227-1000",nieuw); } d.f["wie/Blokken.blok"]="nonsense"; las.clear(); blok::Kluis l; l.map="wie"; const bool op=l.Lees(d,"20261228-1000",goed,woord); Must(op && las==oud && d.There("wie/Blokken/kapot-20261228-1000.blok"),"one that does not read is put aside and the newest copy comes back",woord); }
    { Schijf d; d.f["wie/Blokken.blok"]="nonsense"; blok::Kluis l; l.map="wie"; Must(!l.Lees(d,"20261228-1000",goed,woord) && l.Schrijf(d,"20261228-1000",oud) && d.f["wie/Blokken.blok"]==oud,"nothing that reads: he begins with the island as it came, and it is kept again"); }
    { Schijf d; blok::Kluis k; k.map="wie"; k.Schrijf(d,"20261226-1000",oud); d.dicht=true; Must(!k.Schrijf(d,"20261226-1000",nieuw) && d.f["wie/Blokken.blok"]==oud,"a disk that refuses: the old one stays"); }
}

void Wild(double uren,unsigned zaad)
{
    auto g_=std::make_unique<Game>(); Game& g=*g_; blok::Wereld& w=g.blokken.Echt(); std::mt19937 r(zaad); const auto u=[&] { return double(r())/double(r.max()); };
    Op(g,"poort"); double yaw=0.,pitch=-.2,klok=0.,vast=0.,ergst=0.,buiten=0.,hap=0.,vorig=Hij(g).z,vx=Hij(g).x,vy=Hij(g).y; bool weg=false,zet=false,spring=false; double go=1.,steer=0.,up=0.; int hulp=0; Control c;
    const auto t0=std::chrono::steady_clock::now(); long n=0; bool heel=true; int deur=0;
    for(double t=0.;t<uren*3600.;t+=Dt,++n) {
        if((klok-=Dt)<0.) { klok=.2+2.*u()*u(); if(u()<.6) yaw+=(u()-.5)*4.; pitch=u()<.3?-1.3:u()<.5?-.1+.7*(u()-.5):-.3; const double d=u(); weg=d<.4; zet=d>.6 && d<.85; go=u()<.85?1.:-1.; if(u()<.1) go=0.; steer=u()<.3?u()*2.-1.:0.; spring=u()<.3; up=u()<.2?-1.:0.; if(u()<.02) g.blokken.in->vak=int(u()*8.99),g.blokken.in->rij[size_t(g.blokken.in->vak)]=uint8_t(1+int(u()*(int(blok::Soorten)-1.01))); }
        c=Kijk(g,yaw,pitch); c.go=go>0.?go:0.; c.brake=go<0.?-go:0.; c.steer=steer; c.blok.weg=weg; c.blok.zet=zet; c.jump=spring && u()<.05; c.up=spring?1.:up; c.boost=true; c.blok.terug=u()<.0004; c.use=u()<.002; c.blok.rol=u()<.01?1:0;
        const bool was=g.blokken.loopt; const int was2=g.blokken.door; const auto& v=w.v; const int vrij=v.bevrijd; const size_t bezig=w.gebeurdEerder+w.gebeurd.size(); g.Step(c,Dt); const Pose& p=Hij(g);
        if(!(std::isfinite(p.x) && std::isfinite(p.z) && std::isfinite(p.speed))) { heel=false; break; }
        if(g.blokken.door!=was2 || g.active!=Foot) { ++deur; Op(g,"weide"); vorig=Hij(g).z; continue; }
        if(was && g.blokken.loopt && !g.airborne && !g.swim && v.bevrijd==vrij && std::abs(p.z-vorig)>hap) { hap=std::abs(p.z-vorig); if(hap>.35) std::printf("      height %.2f to %.2f at %.1f %.1f, %zu things, stoot %d, look %.1f\n",vorig,p.z,p.x-X(0),p.y-Y(0),w.gebeurdEerder+w.gebeurd.size()-bezig,v.stoot,pitch); }
        vorig=p.z;
        if(!blok::Eiland::Boven(p.x,p.y,-1.) || !g.blokken.loopt) { buiten+=Dt; if(buiten>25.) { Op(g,u()<.5?"weide":"hal"); buiten=0.; vorig=Hij(g).z; } } else buiten=0.;
        // Nowhere to go for half a minute, although he digs and jumps? Then R, and that has to help.
        if(std::hypot(p.x-vx,p.y-vy)>1.5 || g.swim) { vx=p.x; vy=p.y; vast=0.; } else vast+=Dt; ergst=std::max(ergst,vast); if(vast>45.) { ++hulp; Control k; k.reset=true; g.Step(k,Dt); vast=0.; vorig=Hij(g).z; }
    }
    const double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); size_t bezig=0; for(const auto& s:w.stappen) bezig+=s.size();
    std::printf("  wild child %u: %.1f h in %.0f s (%.1f us a picture), last %zu blocks to undo, R %d times, longest on one place %.0f s, gates %d\n",zaad,uren,sec,sec*1.e6/double(n),bezig,hulp,ergst,deur);
    Must(heel,"every number stays a number"); Must(hap<.35,"his height never jumps",S("%.2f m a picture at most",hap)); Must(hulp<=int(uren*3.+1.),"he keeps on going",S("R %.0f times",hulp));
}
}
// The gate in his garden: walking and driving through it is a passage, getting out of a ride inside it is not.
int Poortje()
{
    int bad=0; const double Gx=HomeX-52.6;
        for(const char* id:{"Schoolbus","Aventador"}) for(double yaw:{0.,.3,1.5708,3.1416}) for(double dx=-3.;dx<=3.;dx+=.5) {      // sits in it for a while, then out
            auto g_=std::make_unique<Game>(); Game& g=*g_; Pose at; at.x=Gx+dx; at.y=HomeY; at.z=g.Floor(at.x,at.y,9.); at.yaw=yaw;
            const int m=FindModel(id); g.model[Garage]=m; g.present[Garage]=true; g.fleet[Garage]=at; g.form[Garage]=Kind::Walk; g.SetActiveForTest(Garage);
            Control c; for(int k=0;k<20;k++) g.Step(c,1./60.);
            c.use=true; g.Step(c,1./60.); c.use=false; for(int k=0;k<60;k++) g.Step(c,1./60.);
            const Pose p=g.Player(); const bool away=std::hypot(p.x-at.x,p.y-at.y)>60.; if(away) { bad++; std::printf("  BAD %s yaw %.1f dx %.1f: taken away to %.1f %.1f\n",id,yaw,dx,p.x,p.y); }
        }
        for(double fps:{60.,30.,20.,12.}) for(double way:{-1.,1.}) for(bool ride:{false,true}) {      // on foot and in a car, right through
            auto g_=std::make_unique<Game>(); Game& g=*g_; Pose at; at.x=Gx-way*7.; at.y=HomeY; at.z=g.Floor(at.x,at.y,9.); at.yaw=way>0.?0.:3.14159265;
            if(ride) { g.model[Garage]=FindModel("Aventador"); g.present[Garage]=true; g.fleet[Garage]=at; g.form[Garage]=Kind::Walk; g.SetActiveForTest(Garage); } else { g.SetActiveForTest(Foot); g.fleet[Foot]=at; }
            const int d0=int(g.blokken.door); Control c; c.go=1.; c.viewYaw=at.yaw; bool came=false; for(int k=0;k<int(6*fps) && !came;k++) { g.Step(c,1./fps); came=int(g.blokken.door)>d0; }
            if(!came) { bad++; const Pose p=g.Player(); std::printf("  BAD %s at %.0f pictures a second, way %.0f: no passage, stands at %.1f %.1f\n",ride?"car":"walk",fps,way,p.x-Gx,p.y-HomeY); }
        }
    std::printf(bad?"  FAIL  the gate in the garden: %d wrong\n":"  ok    the gate in the garden: out of a ride inside it is no passage, through it is one, at every pace\n",bad); return bad;
}
int main(int n,char** a)
{
    if(n>1 && !std::strcmp(a[1],"wild")) { Wild(n>2?std::atof(a[2]):1.,n>3?unsigned(std::atoi(a[3])):1u); std::puts(slecht?"FAILED":"all good"); return slecht?1:0; }
    if(n>1 && !std::strcmp(a[1],"kaart")) { Kaart(); std::puts(slecht?"FAILED":"PASS"); return slecht?1:0; }
    Kaart(); Bestand(); Spelen(); slecht+=Poortje()>0; for(unsigned z:{1u,2u}) Wild(.3,z);
    std::puts(slecht?"FAILED":"PASS"); return slecht?1:0;
}
