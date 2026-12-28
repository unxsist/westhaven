// The three suits (IslandHeld.h) in the whole world of the game (Tests/World.txt) and with the real camera behind him.
//   (nothing)                     what counts for Tests/run.sh
//   pad [name...]                 the paths of the manoeuvres, one line for every picture, in tmp/pad/<name>.csv (Tools/held/teken.py draws them)
//   kind <hours> [from] [threads] [suit] [second]   a wild child for so many hours in every suit, with judges that ask the walls of the game themselves; from that second half a second is told picture by picture
//   verkeer <hours> [from] [threads] [suit]          the same child, with the traffic of the game round him
//   waar <x> <y> <z>              what stands there, and which ways are free
//   samen [part]                  two games with a bad line between them: what the brothers know of each other's suits (part 0 bytes, 1 to 3 a suit, 4 the net; run them beside each other)
//   keten <metres>                chains of threads through the cities, over the woods and along the beach
//   beeld <hours> [from]          what the camera does, beside the wings of the long adventure
#undef NDEBUG
#include "IslandHeldKern.h"
#include "IslandHeldSamen.h"
#include "IslandHeldHond.inl"
#include "IslandInside.h"
#include "IslandView.h"
#include "IslandHouse.inl"
#include "IslandTochtKern.h"
#include "IslandTraffic.h"
#include "WonderWereld.h"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <cstdarg>
#include <deque>
#include <functional>
#include <memory>
#include <thread>
using namespace island; using held::Pak; using held::Doet; using held::V; using held::Zeg;
namespace
{
constexpr double Pi=3.14159265358979,Dt=1./60.;
int fout=0;
void Moet(bool goed,const char* wat,...) { if(goed) return; ++fout; std::va_list a; va_start(a,wat); std::printf("FAIL "); std::vprintf(wat,a); std::printf("\n"); va_end(a); }
const char* Naam(Pak p) { static const char* n[]={"geen","spinner","nachtuil","ijzerpak"}; return n[int(p)]; }
const char* Naam(Doet d) { static const char* n[]={"loopt","vliegt","muur","plafond","zit","zwaai","zweeft","boog","hangt","knielt","zeilt"}; return n[int(d)]; }

struct Dobbel
{
    uint64_t s; explicit Dobbel(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); }
    uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; }
    double R() { return double(Next()>>11)/9007199254740992.; } double R(double a,double b) { return a+(b-a)*R(); } int N(int n) { return std::min(n-1,int(R()*n)); } bool Kans(double p) { return R()<p; }
};

const Game& Wereld()
{
    static const std::unique_ptr<Game> g=[] { auto w=std::make_unique<Game>(); w->Furnish(HouseInside); wonderwereld::Lay(*w); w->Settle(); w->crash.Walls(w->walls); return w; }(); return *g;
}
// A child with the camera behind him, as in the game.
bool traagpraat=false; std::vector<double>* tijden[2]={};      // for Meet: milliseconds of a step without and with a plan in it
struct Speler
{
    std::unique_ptr<Game> g; sight::Chase oog; sight::Lens lens; Control c; double t=0.; std::FILE* uit=nullptr; int gehoord=0; bool cut=true; double traag=0.,traagT=0.; int traagD=0,traagK=0;
    explicit Speler(const Game& w=Wereld()):g(std::make_unique<Game>(w)) {}
    ~Speler() { if(uit) std::fclose(uit); }
    void Zet(Pak pak,double x,double y,double yaw,double z=-1.e9)
    {
        g->SetActiveForTest(Foot); g->Teleport(x,y,yaw); Pose& p=g->fleet[size_t(Foot)]; if(z>-1.e8) { p.x=x; p.y=y; p.z=z; p.yaw=yaw; } g->swim=false; g->airborne=z>-1.e8 && g->Stand(p.x,p.y,p.z)<p.z-.1; g->heldpak.Trek(*g,pak); oog.yaw=yaw; oog.pitch=-.17; cut=true; gehoord=g->heldpak.operator->()?g->heldpak->events:0;
    }
    void Schrijf(const char* naam) { std::filesystem::create_directories("tmp/pad"); const std::string f=std::string("tmp/pad/")+naam+".csv"; uit=std::fopen(f.c_str(),"wb"); if(uit) std::fprintf(uit,"t,x,y,z,grond,vx,vy,vz,doet,hx,hy,hz,ox,oy,oz,oyaw,opitch,koers,zeg,knop,does,pak,beurt,sinds,op,langs,hoek,bank,helling,snel,klapt,boog,ruimte,lucht,wx,wy,kx,ky,kz,draad,strak,touw\n"); else std::printf("cannot write %s\n",f.c_str()); }
    held::Kern& K() { return *g->heldpak.operator->(); }
    V At() const { const Pose& p=g->Player(); return {p.x,p.y,p.z}; }
    // go, aside, the button, and how the mouse turns (radians a second).
    void Beeld1(double go,double steer,bool knop,double muis=0.,double muisOp=0.)
    {
        const double wasop=c.up; c=Control{}; c.go=std::max(0.,go); c.brake=std::max(0.,-go); c.steer=steer; c.by=handje::Number; c.up=knop?1.:0.; c.jump=knop && wasop<.5; Stap(muis,muisOp);
    }
    void Stap(double muis=0.,double muisOp=0.)
    {
        sight::Hand h; h.stickX=0.; oog.Look(*g,c,h,Dt); if(muis!=0. || muisOp!=0.) { oog.yaw=Wrap(oog.yaw+muis*Dt); oog.pitch=std::clamp(oog.pitch+muisOp*Dt,-1.2,.9); c.viewYaw=oog.yaw; }
        const int plan0=g->heldpak.operator->()?g->heldpak->plannen:0; const auto t0=std::chrono::steady_clock::now(); g->Step(c,Dt); const double ms=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1000.; if(tijden[0] && t>1.5) tijden[g->heldpak.operator->() && g->heldpak->plannen>plan0]->push_back(ms); if(ms>traag && t>.5) { traag=ms; traagT=t; const held::Kern* k=g->heldpak.operator->(); traagD=k?int(k->doet):0; traagK=k?k->gekeken:0; }
        if(ms>4. && traagpraat) { const held::Kern* k=g->heldpak.operator->(); std::printf("    %.2f s: %.1f ms, %s, plans %d looked %d\n",t,ms,k?Naam(k->doet):"-",k?k->plannen:0,k?k->gekeken:0); }
        sight::Scene s; s.cut=cut; s.aspect=3440./1440.; cut=false; oog.given=c; lens=oog.Follow(*g,s,Dt); t+=Dt; if(uit) Regel();
    }
    void Regel()
    {
        const Pose& p=g->Player(); const held::Kern* k=g->heldpak.operator->(); std::string zeg; if(k) for(;gehoord<k->events;gehoord++) zeg+=std::to_string(int(k->ring[size_t(gehoord%64)].what))+";";
        const held::Houding hd=k?k->Staat(*g):held::Houding{};
        const bool draad=k && ((k->doet==Doet::Zwaai && k->slinger.gooit) || k->trekt>0.),touw=k && k->doet==Doet::Boog && k->boog.touw; const V h=draad && k->doet==Doet::Zwaai?k->slinger.haak:draad || touw?k->haak:V{};
        std::fprintf(uit,"%.4f,%.3f,%.3f,%.4f,%.3f,%.2f,%.2f,%.2f,%d,%.2f,%.2f,%.2f,%.5f,%.5f,%.5f,%.6f,%.6f,%.3f,%s,%d,%d,%d,%d,%.3f,%.2f,%.2f,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f,%.2f,%.2f,%.3f,%.3f,%.2f,%.2f,%.2f,%d,%d,%d\n",t,p.x,p.y,p.z,held::Bodem(*g,p.x,p.y,p.z),k?k->v.x:0.,k?k->v.y:0.,k?k->v.z:0.,k?int(k->doet):0,h.x,h.y,h.z,lens.eye.x,lens.eye.y,lens.eye.z,lens.yaw,lens.pitch,p.yaw,zeg.c_str(),c.up>.5,hd.doet,hd.pak,hd.beurt,hd.sinds,hd.op,hd.langs,hd.hoek,hd.bank,hd.helling,hd.snel,hd.klapt,hd.boog,hd.ruimte,hd.lucht,hd.wand.x,hd.wand.y,hd.haak.x,hd.haak.y,hd.haak.z,hd.draad,hd.strak,hd.touw);
    }
};

// ---------------------------------------------------------------- the paths
// The nearest high wall that he can run into nearly straight: from that place, and which way.
bool NaarMuur(double x,double y,double hoog,double& yaw)
{
    const Game& g=Wereld(); const double z=held::Bodem(g,x,y,Surface(x,y)+.3)+.05; double beste=1.e9; for(int k=0;k<120;k++) { const double a=k*Pi/60.; const V w=held::Richting(a); V p{x,y,z},v=w; double ver=0.; held::Stoot s; for(;ver<45. && !s.wand;ver+=.4) { v=w; s=held::Ga(g,p,w*.4,v); } if(!s.wand || s.top-z<hoog || held::Punt(w,s.n)>-.93) continue; if(ver<beste) { beste=ver; yaw=a; } }
    return beste<1.e8;
}
struct Pad { const char* naam; std::function<void(Speler&)> doe; };
const std::vector<Pad>& Paden()
{
    static const std::vector<Pad> all={
        // One button, nothing else: through the big city, over the wood and along the beach.
        {"zwaai_stad",[](Speler& s) { s.Zet(Pak::Spinner,2275.,300.,0.); for(int i=0;i<60*45;i++) s.Beeld1(0.,0.,i>20); }},
        {"zwaai_oud",[](Speler& s) { s.Zet(Pak::Spinner,-1993.,1012.,1.2); for(int i=0;i<60*40;i++) s.Beeld1(1.,0.,i>20); }},
        {"zwaai_zee",[](Speler& s) { s.Zet(Pak::Spinner,-900.,-900.,.4); for(int i=0;i<60*40;i++) s.Beeld1(1.,0.,i>20); }},
        {"zwaai_bos",[](Speler& s) { s.Zet(Pak::Spinner,-900.,-320.,.1); for(int i=0;i<60*40;i++) s.Beeld1(1.,0.,i>20); }},
        {"zwaai_strand",[](Speler& s) { s.Zet(Pak::Spinner,300.,1500.,0.); for(int i=0;i<60*40;i++) s.Beeld1(1.,0.,i>20); }},
        // He keeps it down and lets it go in his own rhythm, and turns.
        {"zwaai_ritme",[](Speler& s) { s.Zet(Pak::Spinner,2275.,300.,1.57); for(int i=0;i<60*40;i++) s.Beeld1(1.,i>600 && i<1100?.7:0.,i>20 && i%110<80); }},
        // Only forward: into a wall, up it and over.
        {"muur",[](Speler& s) { double yaw=0.; if(!NaarMuur(2060.,470.,25.,yaw)) std::puts("no wall"); s.Zet(Pak::Spinner,2060.,470.,yaw); for(int i=0;i<60*40;i++) s.Beeld1(1.,0.,false); }},
        {"muur_oud",[](Speler& s) { double yaw=0.; if(!NaarMuur(-1993.,1012.,6.,yaw)) std::puts("no wall"); s.Zet(Pak::Spinner,-1993.,1012.,yaw); for(int i=0;i<60*30;i++) s.Beeld1(1.,0.,false); }},
        {"muur_knop",[](Speler& s) { double yaw=0.; NaarMuur(2060.,470.,25.,yaw); s.Zet(Pak::Spinner,2060.,470.,yaw); for(int i=0;i<60*30;i++) s.Beeld1(1.,0.,i>90); }},
        {"muur_film",[](Speler& s) { s.Zet(Pak::Spinner,2060.,470.,-2.985); for(int i=0;i<60*20;i++) s.Beeld1(1.,0.,i>306); }},
        {"film_steeg",[](Speler& s) { s.Zet(Pak::Spinner,-2033.,980.,-2.409); for(int i=0;i<60*12;i++) s.Beeld1(i>60?1.:0.,0.,false); }},
        {"film_plafond",[](Speler& s) { s.Zet(Pak::Spinner,-1726.,-428.,1.57); for(int i=0;i<60*8;i++) s.Beeld1(i>162?1.:0.,0.,i>60 && i<162); }},
        {"film_zee",[](Speler& s) { s.Zet(Pak::Spinner,-555.,-1011.,.4,2.); for(int i=0;i<60*18;i++) { if(i<60*6) { s.c=Control{}; if(s.g->swim) s.c.up=-1.; s.Stap(); } else s.Beeld1(0.,0.,true); } }},
        {"loop_stad",[](Speler& s) { s.Zet(Pak::Geen,2275.,300.,0.); for(int i=0;i<60*20;i++) s.Beeld1(1.,0.,false); }},
        {"muur_langs",[](Speler& s) { double yaw=0.; NaarMuur(2060.,470.,25.,yaw); s.Zet(Pak::Spinner,2060.,470.,yaw); for(int i=0;i<60*30;i++) s.Beeld1(1.,i>300 && i<700?1.:0.,false); }},
        {"uil",[](Speler& s) { s.Zet(Pak::Nachtuil,1880.,600.,0.,160.); for(int i=0;i<60*60;i++) s.Beeld1(0.,0.,i>20 && i<60); }},
        {"uil_knop",[](Speler& s) { s.Zet(Pak::Nachtuil,2275.,300.,0.); for(int i=0;i<60*60;i++) s.Beeld1(0.,0.,i>20); }},
        {"ijzer",[](Speler& s) { s.Zet(Pak::IJzerpak,2275.,300.,0.); for(int i=0;i<60*50;i++) s.Beeld1(i>1500 && i<1900?1.:0.,i>1700 && i<1900?1.:0.,(i>20 && i<700) || (i>2100 && i<2500),i>800 && i<1000?.6:0.); }},
        {"ijzer_stad",[](Speler& s) { s.Zet(Pak::IJzerpak,1650.,500.,0.); for(int i=0;i<60*40;i++) s.Beeld1(1.,0.,i>20 && i<30); }}};
    return all;
}
// What the questions to the world cost, in the big city: the plan of a swing asks hundreds of them.
int Meet()
{
    const Game& g=Wereld(); Dobbel d(5); std::vector<V> p; for(int i=0;i<4000;i++) { V q{d.R(1650.,2900.),d.R(-300.,900.),0.}; q.z=Surface(q.x,q.y)+d.R(3.,40.); p.push_back(q); }
    const auto klok=[&](const char* wat,const auto& f) { const auto t0=std::chrono::steady_clock::now(); int n=0; for(const V& q:p) n+=f(q); std::printf("  %-10s %7.2f microseconds (%d yes)\n",wat,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1.e6/double(p.size()),n); };
    held::Raak c; klok("first",[&](const V& q) { return held::Dicht(g,q,.95,2.8); });
    klok("Dicht",[&](const V& q) { return held::Dicht(g,q,.95,2.8); }); klok("Diepst",[&](const V& q) { c=held::Raak{}; return held::Diepst(g,q,q,.95,2.8,c); }); klok("Massa",[&](const V& q) { return held::Massa(g,q,.95,2.8,false); }); klok("Land",[&](const V& q) { return held::Land(g,q.x,q.y,q.z)>q.z; }); klok("Bodem",[&](const V& q) { return held::Bodem(g,q.x,q.y,q.z)>q.z; });
    klok("Besides",[&](const V& q) { return g.Besides(q.x,q.y,q.z,.95,2.8); }); klok("InTunnel",[&](const V& q) { return InTunnel(q.x,q.y,q.z); }); klok("Surface",[&](const V& q) { return Surface(q.x,q.y)>q.z; }); klok("Terrain",[&](const V& q) { return Terrain(q.x,q.y)>q.z; }); klok("Zicht",[&](const V& q) { return held::Zicht(g,q,q+V{12.,8.,16.}); });
    // And a whole step of the game, for each suit in the big city; "plan": the steps in which he looks where the next thread may go.
    for(Pak pak:{Pak::Geen,Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}) {
        std::vector<double> t[2]; tijden[0]=&t[0]; tijden[1]=&t[1]; for(int k=0;k<6;k++) { Speler s; s.Zet(pak,2275.,300.,k*Pi/3.); for(int i=0;i<60*30;i++) s.Beeld1(k<3?1.:0.,0.,i>20); } tijden[0]=tijden[1]=nullptr;
        for(int k=0;k<2;k++) if(auto& v=t[k];!v.empty()) { std::sort(v.begin(),v.end()); std::printf("  %-9s %-5s %5zu steps: middle %.2f ms, 99%% %.2f, most %.2f\n",Naam(pak),k?"plan":"",v.size(),v[v.size()/2],v[v.size()*99/100],v.back()); } }
    return 0;
}
// What is made at the first question to it, in milliseconds: a hitch in his first swing.
int Eerste()
{
    const auto g=std::make_unique<Game>(Wereld()); g->SetActiveForTest(Foot); g->Teleport(2275.,300.,0.); g->Step(Control{},Dt); const V q{2290.,310.,24.};
    const auto klok=[&](const char* wat,const auto& f) { const auto t0=std::chrono::steady_clock::now(); const bool j=f(); const double ms=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1000.; if(ms>.2) std::printf("  %-10s %7.2f ms the first time (%d)\n",wat,ms,j); };
    for(int i=0;i<60;i++) g->Step(Control{},Dt);
    klok("Land",[&] { return held::Land(*g,q.x,q.y,q.z)>0.; }); klok("InTunnel",[&] { return InTunnel(q.x,q.y,q.z); }); klok("rail",[&] { return g->rail.Solid(q.x,q.y,q.z,.9); }); klok("hef",[&] { return g->rail.hef.Solid(q.x,q.y,q.z,.9); }); klok("toybox",[&] { return g->toybox.Solid(q.x,q.y,q.z,.9,2.); }); klok("dinos",[&] { return g->dinos.Solid(q.x,q.y,q.z,.9,2.); }); klok("dieren",[&] { return g->dieren.Solid(q.x,q.y,q.z,.9,2.); }); klok("schat",[&] { return g->schat.Solid(*g,q.x,q.y,q.z,.9,2.); }); klok("stadion",[&] { return g->stadion.Solid(q.x,q.y,q.z,.9); }); klok("werf",[&] { return g->werf.Solid(q.x,q.y,q.z,.9,2.); }); klok("dorp",[&] { return g->dorp.Solid(q.x,q.y,q.z,.9,2.); }); klok("tocht",[&] { return g->tocht.Solid(q.x,q.y,q.z,.9,2.); }); klok("space",[&] { return g->space.Solid(q.x,q.y,q.z,.9,2.); }); klok("pencil",[&] { return g->pencil.Solid(q.x,q.y,q.z,.9,2.); }); klok("regie",[&] { return g->regie.Solid(q.x,q.y,q.z,.9,2.); });
    for(double e=0.;e<70.;e+=2.) { klok("Besides",[&] { return g->Besides(q.x+e,q.y-e,q.z,.95,2.8); }); klok("Dicht",[&] { return held::Dicht(*g,{q.x+e,q.y-e,q.z},.95,2.8); }); klok("Land+",[&] { return held::Land(*g,q.x+e,q.y-e,q.z)>0.; }); }
    V h; held::Haken hk; klok("Haken",[&] { hk.Zoek(*g,q,.3,10.); return hk.hoogst>0.; }); klok("Beste",[&] { return hk.Beste(*g,q,q+V{12.,-8.,20.},14.,16.,h); }); klok("Zicht",[&] { return held::Zicht(*g,q,q+V{20.,20.,20.}); }); return 0;
}
// What stands round a place, and where one can go from there.
void Waarin(const Game& g,const V& p);
int Waar(int argc,char** argv)
{
    const Game& g=Wereld(); if(argc<5) return 1; const V p{std::atof(argv[2]),std::atof(argv[3]),std::atof(argv[4])}; int n=0; std::printf("ground %.2f floor %.2f roof %.2f in something %d\n",held::Land(g,p.x,p.y,p.z),held::Bodem(g,p.x,p.y,p.z),g.Roof(p.x,p.y,p.z),held::Dicht(g,p));
    g.crash.Walls(g.walls).Near(p.x,p.y,4.,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.Away(p.x,p.y)>4. || ++n>24) return; std::printf("  wall %d away %.2f half %.2f %.2f turn %.2f from %.2f to %.2f\n",i,b.Away(p.x,p.y),b.halfX,b.halfY,b.turn.angle,b.low,b.top); });
    for(int k=0;k<16;k++) { const V r=held::Richting(k*Pi/8.); double e=0.; bool rand=false; for(;e<20.;e+=.3) { const V q=p+r*e; if(held::Dicht(g,q,held::Dik-.05,held::Lang-.1)) break; if(!held::Dicht(g,q+V{0.,0.,.4},held::Dik,held::Lang)) { rand=true; break; } } std::printf("  way %.2f: %.1f m%s\n",k*Pi/8.,e,rand?", an edge":""); }
    for(int k=0;k<7;k++) { const V q=p+V{k==1?.06:k==2?-.06:0.,k==3?.06:k==4?-.06:0.,k==5?.1:k==6?-.1:0.}; std::printf("  moved %d: mass %d %d %d dicht %d land %.2f\n",k,held::Massa(g,q,held::Dik,held::Lang),held::Massa(g,q,held::Dik-.1,held::Lang),held::Massa(g,q,held::Dik-.18,held::Lang),held::Dicht(g,q),held::Land(g,q.x,q.y,q.z)); Waarin(g,q); }
    // Seen from above: # too low to stand, digits how much room above his head (in steps of two metres), . open air.
    for(int j=14;j>=-14;j--) { std::printf("  "); for(int i=-24;i<=24;i++) { const V q{p.x+i*.5,p.y+j*.8,held::Bodem(g,p.x+i*.5,p.y+j*.8,p.z+.5)}; const double r=g.Roof(q.x,q.y,q.z+.3)-q.z; std::putchar(!i && !j?'@':held::Dicht(g,q+V{0.,0.,.05},.3,1.3)?'#':r>17.?'.':char('0'+int(r/2.))); } std::putchar(10); }
    return 0;
}
int Teken(int argc,char** argv)
{
    for(const Pad& p:Paden()) {
        bool ja=argc<3; for(int i=2;i<argc;i++) ja|=!std::strcmp(argv[i],p.naam); if(!ja) continue;
        traagpraat=true; Speler s; s.Schrijf(p.naam); const auto t0=std::chrono::steady_clock::now(); p.doe(s); const double ms=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1000.;
        const held::Kern leeg,&k=s.g->heldpak.operator->()?s.K():leeg; const V e=s.At(); std::printf("%-14s %5.0f s  swings %d (pulls %d, giant leaps %d, plans %d)  freed %d  ends at %.0f %.0f %.0f  %.2f ms a picture, slowest step %.1f ms at %.1f (%s, looked %d)\n",p.naam,s.t,k.zwaaien,k.rukken,k.reuzen,k.plannen,k.gered,e.x,e.y,e.z,ms/(s.t*60.),s.traag,s.traagT,Naam(Doet(s.traagD)),s.traagK);
    }
    return 0;
}

// ---------------------------------------------------------------- the wild child
struct Telling
{
    double stil=0.,langst=0.; V waar; double uren=0.,vast=0.,diep=0.,snelst=0.,hoogst=0.,sprong=0.,uit=0.; int fouten=0,bevrijd=0,klem=0,zwaaien=0,rukken=0,reuzen=0,muren=0,over=0,plafond=0,zit=0,haak=0,net=0,landt=0,water=0,binnen=0; double in[held::Doeten]={}; double traagst=0.,denkt=0.,wagen=0.,wagenlang=0.; long stappen=0,plannen=0,gekeken=0,meestgekeken=0;
    void Bij(const Telling& o) { stil+=o.stil; if(o.langst>langst) { langst=o.langst; waar=o.waar; } uren+=o.uren; vast=std::max(vast,o.vast); diep=std::max(diep,o.diep); snelst=std::max(snelst,o.snelst); hoogst=std::max(hoogst,o.hoogst); sprong=std::max(sprong,o.sprong); uit=std::max(uit,o.uit); fouten+=o.fouten; bevrijd+=o.bevrijd; klem+=o.klem; zwaaien+=o.zwaaien; rukken+=o.rukken; reuzen+=o.reuzen; muren+=o.muren; over+=o.over; plafond+=o.plafond; zit+=o.zit; haak+=o.haak; net+=o.net; landt+=o.landt; water+=o.water; binnen+=o.binnen; wagen+=o.wagen; wagenlang=std::max(wagenlang,o.wagenlang); for(int i=0;i<held::Doeten;i++) in[i]+=o.in[i]; traagst=std::max(traagst,o.traagst); denkt+=o.denkt; stappen+=o.stappen; plannen+=o.plannen; gekeken+=o.gekeken; meestgekeken=std::max(meestgekeken,o.meestgekeken); }
};
// A place to begin: beside something that stands, or anywhere on the land.
void Ergens(Speler& s,Dobbel& d,Pak pak)
{
    const Game& w=Wereld(); double x=0.,y=0.,z=-1.e9;
    for(int i=0;i<200;i++) {
        if(d.Kans(.7)) { const Block& b=w.walls[size_t(d.N(int(w.walls.size())))]; x=b.x+(b.halfX+d.R(.6,6.))*(d.Kans(.5)?1.:-1.); y=b.y+(b.halfY+d.R(.6,6.))*(d.Kans(.5)?1.:-1.); z=d.Kans(.3)?std::min(b.top,300.)+.1:std::max(0.,std::min(b.top,260.)-d.R(0.,3.)); }
        else { x=d.R(-3300.,3300.); y=d.R(-3300.,3300.); z=Surface(x,y)+(d.Kans(.3)?d.R(5.,160.):.1); }
        if(Outward(x,y)>4400.) continue;
        const double vloer=Surface(x,y); if(z<vloer) z=vloer+.05; if(z>vloer+2. && d.Kans(.4)) z=vloer+.05;
        if(!held::Dicht(w,{x,y,z},.36,1.65,true) && !w.Obstructed(x,y,z+.05,.34,1.6)) break;
    }
    s.Zet(pak,x,y,d.R(-Pi,Pi),z);
}
// What is it that he is in?
void Waarin(const Game& g,const V& p)
{
    int n=0; const auto zeg=[&](const Block& b,const char* wat,int i) { if(b.top<p.z+.1 || b.low>p.z+1.45 || !b.Touches(p.x,p.y,.2) || ++n>4) return; std::printf("      in %s %d: %.2f %.2f half %.2f %.2f top %.2f low %.2f turn %.3f firm %d stays %d goes %d\n",wat,i,b.x,b.y,b.halfX,b.halfY,b.top,b.low,b.turn.angle,b.firm,b.stays,b.goes); };
    g.crash.Walls(g.walls).Near(p.x,p.y,.3,[&](int i) { zeg(g.walls[size_t(i)],"wall",i); }); g.crash.Posts(p.x,p.y,.9,[&](int i,const Frail& f) { Block b{}; if(Crash::Upright(f,b)) zeg(b,"post",i); });
    std::printf("      besides %d (rail %d hef %d toys %d dieren %d werf %d dorp %d tocht %d pencil %d regie %d) terrain %.2f surface %.2f stand %.2f tunnel %d parked %d\n",g.Besides(p.x,p.y,p.z+.12,.2,1.3),g.rail.Solid(p.x,p.y,p.z+.12,.2),g.rail.hef.Solid(p.x,p.y,p.z+.12,.2),g.toybox.Solid(p.x,p.y,p.z+.12,.2,1.3),g.dieren.Solid(p.x,p.y,p.z+.12,.2,1.3),g.werf.Solid(p.x,p.y,p.z+.12,.2,1.3),g.dorp.Solid(p.x,p.y,p.z+.12,.2,1.3),g.tocht.Solid(p.x,p.y,p.z+.12,.2,1.3),g.pencil.Solid(p.x,p.y,p.z+.12,.2,1.3),g.regie.Solid(p.x,p.y,p.z+.12,.2,1.3),Terrain(p.x,p.y),Surface(p.x,p.y),g.Stand(p.x,p.y,p.z),InTunnel(p.x,p.y,p.z),0);
}
bool Verkeer=false;        // with cars on the roads
double SpoorVan=1.e9;      // from here half a second is told picture by picture
Telling Kind1(Pak pak,uint64_t zaad,double lang,bool praat)
{
    Speler s; Dobbel d(zaad); Telling u; double nieuw=0.,wissel=0.,go=0.,zij=0.,muis=0.,muisOp=0.; bool knop=false,wasmijn=false; std::vector<V> weg; double wil=0.; int soort=0; V was; bool vers=true; int gered=0; double begonnen=0.,binnen=0.,hing=0.; V hier; const char* p0=Naam(pak);
    std::unique_ptr<RoadNetwork> wegen; if(Verkeer) { wegen=std::make_unique<RoadNetwork>(); wegen->Build(); s.g->crash.roads=wegen.get(); } double ervoor=0.;
    std::vector<std::pair<std::string,int>> gezegd; const auto fout1=[&](const char* wat,double maat) { ++u.fouten; int* keer=nullptr; for(auto& q:gezegd) if(q.first==wat) keer=&q.second; if(!keer) { gezegd.push_back({wat,0}); keer=&gezegd.back().second; } if(++*keer<=2 || praat) { const V p=s.At(); const held::Kern& k=s.K(); std::printf("  %s zaad %llu t %.1f: %s %.2f at %.2f %.2f %.2f doet %s v %.1f %.1f %.1f\n",p0,(unsigned long long)zaad,s.t,wat,maat,p.x,p.y,p.z,Naam(k.doet),k.v.x,k.v.y,k.v.z); Waarin(*s.g,p); std::printf("      was %.2f %.2f %.2f, start of this place %.1f s ago\n",was.x,was.y,was.z,s.t-begonnen); } };
    while(s.t<lang) {
        if(s.t>=nieuw) { nieuw=s.t+d.R(25.,60.); Ergens(s,d,pak); vers=true; begonnen=s.t; weg.clear(); wil=0.; soort=d.N(6); wissel=0.; gered=s.K().gered; }
        if(s.t>=wissel) {
            // Six children: who does everything at once, who only holds the button, who only runs on, who hammers, who holds in a rhythm, and who looks about.
            wissel=s.t+(soort==0?d.R(.1,1.5):soort==3?d.R(.05,.25):soort==4?d.R(.4,1.6):d.R(.8,5.)); go=d.Kans(.75)?1.:d.Kans(.4)?-1.:0.; zij=d.Kans(.35)?(d.Kans(.5)?1.:-1.):0.; knop=soort==1?true:soort==2?false:soort==3?!knop:d.Kans(.6); if(soort==1) go=zij=0.; if(soort==2) go=1.; muis=d.Kans(soort==5?.8:.3)?d.R(-2.5,2.5):0.; muisOp=d.Kans(soort==5?.6:.15)?d.R(-.8,.8):0.; }
        const double wasop=s.c.up; s.c=Control{}; s.c.go=std::max(0.,go); s.c.brake=std::max(0.,-go); s.c.steer=zij; s.c.up=knop?1.:0.; s.c.jump=knop && wasop<.5; s.c.boost=d.Kans(.3); if(!knop && soort==0 && d.Kans(.1)) s.c.up=-1.; if(d.Kans(.004)) s.c.use=true; if(d.Kans(.004)) s.c.horn=true;
        if(wegen) wegen->Step(Dt,s.g->Player(),s.g->active==Foot,false);
        const auto t0=std::chrono::steady_clock::now(); s.Stap(muis,muisOp); (void)t0; ++u.stappen;
        // How long something on wheels stands between the lens and his chest.
        if(wegen) { const V h=s.At(); const sight::Point borst{h.x,h.y,h.z+.95}; double vrij=1.; sight::Crates(*s.g,h.x,h.y,10.,[&](const sight::Crate& c) { vrij=std::min(vrij,sight::Touch(c,borst,s.lens.eye-borst,0.)); }); if(vrij<1. && s.g->active==Foot) { u.wagen+=Dt; ervoor+=Dt; u.wagenlang=std::max(u.wagenlang,ervoor); } else ervoor=0.; }
        const V p=s.At(); const held::Kern& k=s.K(); const Game& g=*s.g; u.in[int(k.doet)]+=Dt;
        if(s.t>SpoorVan && s.t<SpoorVan+.5) { held::Raak c; held::Diepst(g,p,p,held::Dik,held::Lang,c); std::printf("    %.3f %s %.3f %.3f %.3f v %.2f %.2f %.2f deep %.3f way %.2f %.2f %.2f wall %d top %.2f low %.2f floor %.2f mass %d go %.0f %.0f knop %d solid %d%d%d besides %d%d%d\n",s.t,Naam(k.doet),p.x,p.y,p.z,k.v.x,k.v.y,k.v.z,c.diep,c.n.x,c.n.y,c.n.z,c.blok,c.top,c.low,held::Bodem(g,p.x,p.y,p.z),held::Massa(g,p,held::Dik,held::Lang),go,zij,knop,g.Obstructed(p.x,p.y,p.z+.12,.2,1.3),g.Obstructed(p.x,p.y,p.z+.02,.2,1.4),g.Obstructed(p.x,p.y,p.z+.3,.08,.8),g.Besides(p.x,p.y,p.z+.12,.2,1.3),g.Besides(p.x,p.y,p.z+.02,.2,1.4),g.Besides(p.x,p.y,p.z+.3,.08,.8)); if(g.Obstructed(p.x,p.y,p.z+.12,.2,1.3)) Waarin(g,p); }
        for(;s.gehoord<k.events;s.gehoord++) switch(k.ring[size_t(s.gehoord%64)].what) { case Zeg::Muur: ++u.muren; break; case Zeg::Over: ++u.over; break; case Zeg::Hang: ++u.plafond; break; case Zeg::Zit: ++u.zit; break; case Zeg::Haak: ++u.haak; break; case Zeg::Zeil: ++u.net; break; case Zeg::Plof: case Zeg::Knie: ++u.landt; break; default: break; }
        if(k.gered>gered) { u.bevrijd+=k.gered-gered; gered=k.gered; if(praat || u.bevrijd<=2) { fout1("freed",0.); --u.fouten; } }
        if(g.active!=Foot || g.Hauled()!=g.heldpak.Busy()) { nieuw=s.t; continue; }                    // he got into something: another place
        const bool mijn=g.heldpak.Busy(); u.hoogst=std::max(u.hoogst,p.z); u.meestgekeken=std::max<long>(u.meestgekeken,k.gekeken);
        if(!vers) {
            const double stap=held::Lengte(p-was); if(mijn) { u.snelst=std::max(u.snelst,stap/Dt); u.sprong=std::max(u.sprong,stap); if(stap>1.35) fout1("jump of metres",stap); }
            // Through something solid: asked of the game, not of the suit. A hand's breadth less than he is, so that touching is fine.
            if(mijn && wasmijn) {      // where the game itself let him sink a little into an edge, that is not the suit's
                const int n=std::max(1,int(stap/.2)); const bool kruipt=k.boog.kruipt && (k.doet==Doet::Boog || k.sinds<.05); bool in=false; for(int i=1;i<=n && !in;i++) { const V q=was+(p-was)*(double(i)/n); in=g.Obstructed(q.x,q.y,q.z+(kruipt?.3:.12),.2-kruipt*.12,kruipt?.8:1.3) && (kruipt || g.Obstructed(q.x,q.y,q.z+.02,.2,1.4)); } binnen=in?binnen+Dt:0.; if(in && binnen<(g.rail.Solid(p.x,p.y,p.z+.3,.2) || g.rail.Solid(p.x,p.y,p.z+.12,.2)?.6:.3) && g.Obstructed(was.x,was.y,was.z+.12,.2,1.3)) in=false;      // on his way out of it, or something that moves came to him: for a moment
                if(in) { u.binnen++; if((u.uit+=0.,true) && k.doet!=Doet::Boog) fout1("inside something",0.); else if(k.doet==Doet::Boog && ++u.klem<=3) fout1("arc through something",0.); }
                const double f=g.Floor(p.x,p.y,p.z+.1); if(p.z<f-.15 && f<Surface(p.x,p.y)-.01) fout1("under a floor",f-p.z); else if(p.z<Terrain(p.x,p.y)-.15 && !InTunnel(p.x,p.y,p.z) && held::Land(g,p.x,p.y,p.z)>p.z+.15) fout1("under the ground",Terrain(p.x,p.y)-p.z);
            }
        }
        if(Outward(p.x,p.y)>4870. || p.z>1000. || !std::isfinite(p.x+p.y+p.z)) fout1("outside the world",Outward(p.x,p.y));
        was=p; vers=false; wasmijn=mijn;
        // Off his feet, in the hands of the suit, and wanting on: how long does he get no half metre further?
        if(!mijn || !(std::hypot(go,zij)>.3 || knop) || k.doet==Doet::Zit || held::Lengte(p-hier)>.5) { hier=p; hing=0.; } else { hing+=Dt; if(hing>1.) u.stil+=Dt; if(hing>2. && hing-Dt<=2.) std::printf("  %s zaad %llu t %.1f: hangs still at %.1f %.1f %.1f doet %s v %.1f %.1f %.1f go %.0f %.0f knop %d looks %.2f %.2f\n",p0,(unsigned long long)zaad,s.t,p.x,p.y,p.z,Naam(k.doet),k.v.x,k.v.y,k.v.z,go,zij,knop,k.kijk,k.kijkOp); if(hing>u.langst) { u.langst=hing; u.waar=p; } }
        // Stuck: for two seconds he wants on, and does not get half a metre away. Then every way out is tried, and one must work.
        if(std::hypot(go,zij)>.3 || knop) wil+=Dt; else wil=0.;
        weg.push_back(p); if(weg.size()>120) weg.erase(weg.begin()); double ver=0.; for(const V& q:weg) ver=std::max(ver,held::Lengte(q-p));
        if(wil>2. && weg.size()>=120 && ver<.5) {
            double beste=0.; for(int i=0;i<16 && beste<1.5;i++) { Speler e(*s.g); e.oog=s.oog; e.g->heldpak=s.g->heldpak; e.cut=true; const double a=(i%8)*Pi/4.; for(int n=0;n<110;n++) e.Beeld1(std::cos(a),std::sin(a),i>=8 && n>3); beste=std::max(beste,held::Lengte(e.At()-p)); }
            u.vast=std::max(u.vast,beste<1.5?99.:2.); if(beste<1.5) { fout1("STUCK",beste); nieuw=s.t; } weg.clear(); wil=0.;
        }
    }
    const held::Kern& k=s.K(); u.zwaaien=k.zwaaien; u.rukken=k.rukken; u.reuzen=k.reuzen; u.plannen=k.plannen; u.uren=s.t/3600.; return u;
}
int Wild(int argc,char** argv)
{
    const double uren=argc>2?std::atof(argv[2]):.1; const uint64_t van=argc>3?uint64_t(std::atoll(argv[3])):1; const int draden=argc>4?std::atoi(argv[4]):2; if(argc>6) SpoorVan=std::atof(argv[6]); Wereld();
    const Pak welk[]={Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}; bool goed=true;
    for(Pak pak:welk) {
        if(argc>5 && std::strcmp(argv[5],Naam(pak))) continue;
        const double deel=600.; const int n=std::max(1,int(std::ceil(uren*3600./deel))); std::vector<Telling> alle(static_cast<size_t>(n)); std::vector<std::thread> t; std::atomic<int> aan{0}; const auto t0=std::chrono::steady_clock::now();
        for(int i=0;i<draden;i++) t.emplace_back([&] { for(int j;(j=aan++)<n;) alle[size_t(j)]=Kind1(pak,van+uint64_t(j),std::min(deel,uren*3600.),false); });
        for(auto& q:t) q.join();
        Telling u; for(const Telling& q:alle) u.Bij(q); double som=0.; for(double q:u.in) som+=q;
        std::printf("%-9s %.2f hours in %.0f s: %d faults, freed %d, in something %d pictures, stuck %.0f s, fastest %.0f m/s, highest %.0f m; swings %d (pulls %d, giant leaps %d, looked at %ld at most), walls %d over %d, ceilings %d, sat %d, hooks %d, nets %d, landed %d\n          ",Naam(pak),u.uren,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),u.fouten,u.bevrijd,u.binnen,u.vast,u.snelst,u.hoogst,u.zwaaien,u.rukken,u.reuzen,u.meestgekeken,u.muren,u.over,u.plafond,u.zit,u.haak,u.net,u.landt);
        std::printf(" hung still while wanting on: %.1f s in all after the first second, longest %.1f s at %.1f %.1f %.1f;",u.stil,u.langst,u.waar.x,u.waar.y,u.waar.z);
        for(int i=0;i<held::Doeten;i++) if(u.in[i]>0.) std::printf(" %s %.1f%%",Naam(Doet(i)),100.*u.in[i]/som);
        if(Verkeer) std::printf("\n           something on wheels before him: %.1f s in all, %.1f s at most",u.wagen,u.wagenlang);
        std::printf("\n"); goed&=u.fouten==0; Moet(u.fouten==0,"%s: %d faults of a wild child in %.2f hours",Naam(pak),u.fouten,u.uren);
    }
    return goed?0:1;
}

// ---------------------------------------------------------------- the picture, beside the wings of the long adventure
// Several scenes beside each other, printed in their own order.
struct Samen
{
    std::vector<std::function<std::string()>> werk;
    void Doe(int draden=4) { std::vector<std::string> uit(werk.size()); std::atomic<size_t> aan{0}; std::vector<std::thread> t; Wereld(); for(int i=0;i<draden;i++) t.emplace_back([&] { for(size_t k;(k=aan++)<werk.size();) uit[k]=werk[k](); }); for(auto& x:t) x.join(); for(const auto& u:uit) std::fputs(u.c_str(),stdout); }
};
struct Oordeel
{
    struct Erg { double v=0.,t=0.; V p; int doet=0; }; Erg erg[7][4]; std::vector<float> trek; double inmuur=0.; int wat=0; double klok=0.;
    void Noteer(int k,double v,const V& hier) { Erg* e=erg[k]; for(int i=0;i<4;i++) if(std::abs(e[i].t-klok)<2. && e[i].v>0.) { if(v>e[i].v) e[i]={v,klok,hier,wat}; return; } int m=0; for(int i=1;i<4;i++) if(e[i].v<e[m].v) m=i; if(v>e[m].v) e[m]={v,klok,hier,wat}; }
    std::vector<float> draai,ruk,knik,hobbel,lens,plek; double buiten=0.,rand=0.,nubuiten=0.,langbuiten=0.; double onder=0.,tijd=0.,weg=0.,muur=0.,ver=0.,langst=0.,nu=0.; std::string lijst; int sprong=0,klaar=0; double y=0.,p=0.,dy=0.,vz=0.,f=0.; V oog,hij;
    void Zie(const Game* g,const V& e,double yaw,double pitch,double fov,double clip,const V& wie,bool cut)
    {
        if(cut) klaar=0;
        if(klaar>0) {
            const double t=Rond1(yaw-y)/Dt,n=(pitch-p)/Dt,up=(e.z-oog.z)/Dt;
            if(klaar>2) { draai.push_back(float(std::abs(t)*180./Pi)); ruk.push_back(float(std::abs(t-dy)/Dt*180./Pi)); knik.push_back(float(std::abs(n)*180./Pi)); hobbel.push_back(float(std::abs(up-vz)/Dt)); lens.push_back(float(std::abs(fov-f)/Dt)); const V rel=(e-wie)-(oog-hij); if(held::Lengte(rel)>.22*std::max(4.,held::Lengte(e-wie))*Dt*30.) ++sprong; Noteer(0,std::abs(t)*180./Pi,wie); Noteer(1,std::abs(n)*180./Pi,wie); Noteer(2,std::abs(up-vz)/Dt,wie); }
            dy=t; vz=up;
        }
        tijd+=Dt; y=yaw; p=pitch; f=fov; oog=e; hij=wie; ++klaar;
        if(g) {
            // Where in the picture he is: his middle, 0 in the middle, -1 at the lower and 1 at the upper edge (the game keeps the height of the picture, whatever its width; 21:9 is his screen).
            const double hoog=std::tan(fov*Pi/360.)*9./16.,fx=std::cos(yaw),fy=std::sin(yaw),dx=wie.x-e.x,dy1=wie.y-e.y,dz=wie.z+.8-e.z,vlak=dx*fx+dy1*fy,diep=vlak*std::cos(pitch)+dz*std::sin(pitch),op=(dz*std::cos(pitch)-vlak*std::sin(pitch))/std::max(.1,diep)/hoog,zij=(dx*fy-dy1*fx)/std::max(.1,diep)/(hoog*21./9.);
            const bool uit=diep<.1 || std::abs(op)>1.02 || std::abs(zij)>1.02; plek.push_back(float(std::clamp(op,-9.,9.))); buiten+=uit?Dt:0.; rand+=std::abs(op)>.7?Dt:0.; nubuiten=uit?nubuiten+Dt:0.; langbuiten=std::max(langbuiten,nubuiten); if(uit) Noteer(5,nubuiten*10.,wie);
            // Is he behind something, or does the picture begin inside a wall?
            const sight::Point him{wie.x,wie.y,wie.z+.9},eye{e.x,e.y,e.z}; double vrij=1.; bool in=false; int wat1=-1,wat2=-1; const sight::Point d=eye-him,begin=eye+sight::Along(yaw,pitch)*(clip+.01);
            g->crash.Walls(g->walls).Near((e.x+wie.x)*.5,(e.y+wie.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+.1,[&](int i) { const Block& b=g->walls[size_t(i)]; if(sight::Post(b) || b.goes || sight::Loose(*g,i)) return; const double q=sight::Touch(b,him,d,.01); if(q<vrij) { vrij=q; wat1=i; } if(sight::Within(b,begin,-.02)) { in=true; wat2=i; } });
            onder+=Terrain(e.x,e.y)>e.z-.05 && Terrain(e.x,e.y)<wie.z+4. && Terrain(e.x,e.y)>0.?Dt:0.;
            const double af=held::Lengte(e-wie); const bool verstopt=vrij<.99 && vrij*af<af-std::max(.1,clip)-.05; weg+=verstopt?Dt:0.; muur+=in?Dt:0.; nu=verstopt?nu+Dt:0.; langst=std::max(langst,nu); ver=std::max(ver,af); inmuur=in?inmuur+Dt:0.; if(in) Noteer(3,inmuur*10.,wie); if(verstopt) Noteer(4,nu*10.,wie);
            const auto zeg=[&](const char* naam,int i) { if(lijst.size()>6000 || i<0) return; const Block& b=g->walls[size_t(i)]; char w[400]; std::snprintf(w,sizeof w,"      %s at %.1f s, %s: he %.1f %.1f %.1f, the lens %.1f %.1f %.1f, looks %.2f %.2f, the block %.1f %.1f (%.1f x %.1f, askew %.2f) from %.1f to %.1f%s%s%s\n",naam,klok,Naam(Doet(wat)),wie.x,wie.y,wie.z,e.x,e.y,e.z,yaw,pitch,b.x,b.y,b.halfX,b.halfY,std::atan2(b.turn.s,b.turn.c),b.low,b.top,b.firm?" firm":"",b.stays?" stays":"",b.deck?" deck":""); lijst+=w; };
            if(verstopt && nu>=.4 && nu-Dt<.4) zeg("HIDDEN",wat1);
            if(in && inmuur>=.25 && inmuur-Dt<.25) zeg("IN A WALL",wat2);      // in tenths of a second
        }
    }
    static double Rond1(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
    static double Deel(std::vector<float>& v,double q) { if(v.empty()) return 0.; const size_t k=std::min(v.size()-1,size_t(q*double(v.size()))); std::nth_element(v.begin(),v.begin()+long(k),v.end()); return v[k]; }
    std::string Druk(const char* wie)
    {
        std::string r; char w[700]; const auto zeg=[&](const char* v,auto... a) { std::snprintf(w,sizeof w,v,a...); r+=w; };
        zeg("  %-22s %5.0f s  turns %5.1f %5.1f %5.1f  gathers %5.0f %5.0f  nods %5.1f %5.1f  up-down %5.1f %5.1f %5.1f  lens %4.1f  jumps %d  hidden %.2f%% (%.1f s)  in a wall %.2f%%  under the ground %.2f%%  furthest %.1f  in the picture %.2f (%.2f to %.2f), near an edge %.1f%%, out of it %.2f%% (%.1f s), the thread pulls %.0f %.0f %.0f\n",wie,tijd,Deel(draai,.5),Deel(draai,.99),Deel(draai,1.),Deel(ruk,.99),Deel(ruk,1.),Deel(knik,.99),Deel(knik,1.),Deel(hobbel,.5),Deel(hobbel,.99),Deel(hobbel,1.),Deel(lens,1.),sprong,100.*weg/std::max(1.,tijd),langst,100.*muur/std::max(1.,tijd),100.*onder/std::max(1.,tijd),ver,Deel(plek,.5),Deel(plek,.01),Deel(plek,.99),100.*rand/std::max(1.,tijd),100.*buiten/std::max(1.,tijd),langbuiten,Deel(trek,.5),Deel(trek,.95),Deel(trek,1.));
        if(std::getenv("ERG") || true) for(int k=0;k<7;k++) { if(erg[k][0].v<=0.) continue; static const char* woord[]={"turns","nods","up-down","in a wall, tenths of a second","hidden, tenths of a second","out of the picture, tenths of a second","the thread pulls, m/s2"}; zeg("      %s:",woord[k]); for(const Erg& e:erg[k]) zeg("  %.0f %s at %.1f s (%.0f %.0f %.0f)",e.v,Naam(Doet(e.doet)),e.t,e.p.x,e.p.y,e.p.z); zeg("\n"); }
        r+=lijst;
        return r;
    }
};
int Beeld(int argc,char** argv)
{
    const double minuten=argc>2?std::atof(argv[2]):6.; const uint64_t van=argc>3?uint64_t(std::atoll(argv[3])):1; std::printf("  the picture, nobody at the mouse: middle, 99%% and most of degrees a second, degrees a second2, m/s2\n");
    // The wings: what a swing may not be rougher than.
    Samen samen; if(argc<=4) for(int doek=0;doek<2;doek++) samen.werk.push_back([=] {
        Oordeel o; Dobbel d(van); auto g=std::make_unique<Game>(Wereld());
        while(o.tijd<minuten*60.) {
            const double a=d.R(-Pi,Pi); g->SetActiveForTest(Foot); g->Teleport(2275.,300.,a); g->Step(Control{},Dt); tocht::Kern& k=*g->tocht; k.lucht.Op(k,*g,doek?tocht::Doek::Pak:tocht::Doek::Scherm,0,{2275.,300.,300.},a,20.,0.); tocht::TochtBeeld b; bool vers=true; Control c; double wissel=0.;
            for(double t=0.;t<40. && k.on==tocht::Rit::Vlieg;t+=Dt) { if(t>=wissel) { wissel=t+d.R(.6,4.); c.go=d.Kans(.5)?1.:0.; c.steer=d.Kans(.5)?(d.Kans(.5)?1.:-1.):0.; } g->Step(c,Dt); if(k.on!=tocht::Rit::Vlieg) break; b.Step(*g,k,0.,0.,Dt,vers); const tocht::Zit z=k.lucht.Zitten(); o.Zie(nullptr,{b.x,b.y,b.z},b.yaw,b.pitch,b.fov,.1,{z.at.x,z.at.y,z.at.z},vers); vers=false; }
            g->tocht.Off();
        }
        return o.Druk(doek?"wings: the suit":"wings: the glider");
    });
    struct Waar { const char* naam; double x,y; }; static constexpr Waar plekken[]={{"city",2275.,300.},{"old town",-2000.,1000.},{"wood",-900.,-320.},{"towers",1950.,450.}};
    for(Pak pak:{Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}) for(const Waar& w:plekken) {
        if(argc>4 && std::strcmp(argv[4],Naam(pak))) continue;
        if(argc>5 && !std::strstr(w.naam,argv[5])) continue;
        samen.werk.push_back([=,&w] { Oordeel o; Dobbel d(van); Speler s; if(argc>5) s.Schrijf("beeld");
        while(o.tijd<minuten*15.) {
            s.Zet(pak,w.x+d.R(-60.,60.),w.y+d.R(-60.,60.),d.R(-Pi,Pi)); double wissel=0.,go=1.,zij=0.,wasyaw=0.; bool knop=true,liep=false; const double t0=s.t;
            // (The bend that the walking camera was in as he took off is not the suit's: `liep`.)
            // Children who only play: forward, a bend now and then, the button in long and short pushes.
            while(s.t-t0<40.) { if(s.t>=wissel) { wissel=s.t+d.R(.5,3.5); go=d.Kans(.8)?1.:0.; zij=d.Kans(.35)?(d.Kans(.5)?1.:-1.):0.; knop=d.Kans(.75); } const bool cut=s.cut; s.Beeld1(go,zij,knop); if(s.g->active!=Foot) break; o.wat=int(s.K().doet); o.klok=s.t; if(s.K().doet==Doet::Zwaai && s.K().slinger.strak) { const auto& z=s.K().slinger; o.trek.push_back(float(z.gang*z.gang/z.lang)); o.Noteer(6,z.gang*z.gang/z.lang,s.At()); } const bool mijn=s.g->heldpak.Kijkt(*s.g).on; if(!mijn) { o.klaar=0; o.tijd+=Dt; liep=true; continue; } if(liep) { const double nu=Oordeel::Rond1(s.lens.yaw-wasyaw)/Dt; wasyaw=s.lens.yaw; if(std::abs(nu)>.6 && s.K().sinds<1.) { o.tijd+=Dt; continue; } liep=false; } o.Zie(s.g.get(),{s.lens.eye.x,s.lens.eye.y,s.lens.eye.z},s.lens.yaw,s.lens.pitch,s.lens.fov,s.lens.clip,s.At(),cut || s.lens.cut); }
        }
        return o.Druk((std::string(Naam(pak))+", "+w.naam).c_str()); });
    }
    samen.Doe();
    return 0;
}

// ---------------------------------------------------------------- a kilometre on threads, with one button and now and then a bend
struct Ketting { double meter=0.,tijd=0.,traagst=1.e9,grond=0.,laagst=1.e9,zeil=0.,draad=0.,laagdraad=0.; int zwaai=0,ruk=0,reus=0,muur=0,bots=0; std::vector<double> top; };
Ketting Keten(Speler& s,double x,double y,double yaw,double meter,const std::function<double(const V&,double)>& waarheen)
{
    Ketting k; s.Zet(Pak::Spinner,x,y,yaw); int vrij=0; V was=s.At(); std::vector<double> snel; double hoog=0.; const int z0=s.K().zwaaien,w0=s.K().rukken,r0=s.K().reuzen; const double t0=s.t; bool boven=false; double begin=-1.,stond=-99.;
    while(k.meter<meter && s.t-t0<180.) {
        double stuur=0.; if(waarheen) { const double d=Wrap(waarheen(s.At(),s.oog.yaw)-s.oog.yaw); stuur=std::abs(d)>.12?std::clamp(d*1.6,-1.,1.):0.; }
        s.Beeld1(1.,stuur,s.t-t0>.3); const V p=s.At(); k.meter+=std::hypot(p.x-was.x,p.y-was.y); snel.push_back(std::hypot(p.x-was.x,p.y-was.y)/Dt); const held::Kern& q=s.K();
        if(q.gered>vrij) { if(++vrij<=2) { std::printf("    freed at %.2f %.2f %.2f, %s, t %.1f\n",was.x,was.y,was.z,Naam(q.doet),s.t); Waarin(*s.g,was); } vrij=q.gered; }
        if(begin<0. && k.meter>60.) begin=s.t-t0;
        if(q.doet==Doet::Loopt) k.grond+=Dt;
        if(q.doet==Doet::Zeilt) k.zeil+=Dt;
        // While he sees his thread it goes up from his hand.
        if(q.doet==Doet::Zwaai && q.slinger.gooit) { k.draad+=Dt; k.laagdraad+=q.slinger.haak.z<p.z+1.6?Dt:0.; }
        if(q.doet==Doet::Vliegt) { if(q.v.z>0.) { boven=true; hoog=p.z; } else if(boven) { boven=false; k.top.push_back(hoog-q.slinger.laag); } }
        if(q.doet==Doet::Zwaai) k.laagst=std::min(k.laagst,p.z-held::Land(*s.g,p.x,p.y,p.z));
        if(s.g->blokken.loopt && k.meter>200.) { k.tijd=s.t-t0; k.meter=std::max(meter,k.meter); break; }      // on the island of blocks the suit waits: the end of the way
        was=p; k.muur+=q.doet==Doet::Muur && q.sinds<Dt*.6; if(snel.size()>300) { double m=0.; for(size_t i=snel.size()-180;i<snel.size();i++) m+=snel[i]; k.traagst=std::min(k.traagst,m/180.); if(m/180.<.4 && s.t>stond+20.) { stond=s.t; std::printf("    stands still at %.2f %.2f %.2f, %s for %.1f s, looks %.2f, air %d busy %d wall %.2f %.2f t %.1f\n",p.x,p.y,p.z,Naam(q.doet),q.sinds,s.oog.yaw,s.g->airborne,s.g->heldpak.Busy(),q.wand.x,q.wand.y,s.t); Waarin(*s.g,p); } }
    }
    k.tijd=s.t-t0; k.zwaai=s.K().zwaaien-z0; k.ruk=s.K().rukken-w0; k.reus=s.K().reuzen-r0; if(begin>0.) k.bots=int(begin*10.); return k;
}
int Ketens(double meter,const char* alleen)
{
    struct Tocht1 { const char* naam; double x,y; int soort; }; static constexpr Tocht1 T[]={{"the big city",2275.,300.,0},{"the towers",1900.,300.,0},{"the old town",-1900.,1150.,0},{"the wood",-1100.,-330.,0},{"the mountain wood",-1500.,-1700.,0},{"the beach",0.,0.,1},{"the open field",400.,900.,0}};
    // A beach to go along: a place where the land comes up out of the sea, anywhere on the map.
    double sx=0.,sy=0.; { Dobbel d(3); for(int i=0;i<200000;i++) { const double x=d.R(-3000.,3000.),y=d.R(-3000.,3000.),t=Terrain(x,y); if(t<.6 || t>1.6 || std::abs(Surface(x,y)-t)>.05) continue; const double gx=Terrain(x+8.,y)-Terrain(x-8.,y),gy=Terrain(x,y+8.)-Terrain(x,y-8.),h=std::hypot(gx,gy)/16.; if(h<.02 || h>.12) continue; bool lang=true; for(double a:{0.,Pi/2.,Pi,-Pi/2.}) lang&=Terrain(x+60.*std::cos(a),y+60.*std::sin(a))>-6.; if(lang) { sx=x; sy=y; break; } } }
    std::atomic<bool> alles{true}; Samen samen;
    for(const Tocht1& t:T) for(int richting=0;richting<4;richting++) {
        if(alleen && !std::strstr(t.naam,alleen)) continue;
        if(t.soort==1 && richting>1) continue;
        samen.werk.push_back([=,&t,&alles] { Speler s; if(alleen) s.Schrijf((std::string("keten_")+std::to_string(richting)).c_str()); const double yaw=richting*Pi/2.+.3; std::function<double(const V&,double)> weg; double x=t.x,y=t.y;
        if(t.soort==1) { x=sx; y=sy; const double kant=richting?-1.:1.; weg=[kant](const V& p,double) { const double r=14.,gx=Terrain(p.x+r,p.y)-Terrain(p.x-r,p.y),gy=Terrain(p.x,p.y+r)-Terrain(p.x,p.y-r),mis=std::clamp((1.2-Terrain(p.x,p.y))*.25,-1.,1.),op=std::atan2(gy,gx); return op+kant*(Pi/2.-mis*.9); }; }
        const Ketting k=Keten(s,x,y,yaw,meter,weg); double gem=0.,klein=1.e9,groot=0.; for(double h:k.top) { gem+=h/double(k.top.size()); klein=std::min(klein,h); groot=std::max(groot,h); }
        const bool goed=k.meter>=meter && k.tijd<meter/11.+12. && s.K().gered==0; if(!goed) alles=false; char w[700];
        std::snprintf(w,sizeof w,"  %-18s %d: %4.0f m in %5.1f s, off after %4.1f s, slowest three seconds %4.1f m/s, on the ground %4.1f s, %2d swings (thread too low %3.1f of %4.1f s), %2d pulls, %2d giant leaps, %4.1f s on the sail, %d walls, thrown to %4.1f m (%4.1f to %4.1f), lowest %4.1f m, freed %d%s\n",t.naam,richting,k.meter,k.tijd,k.bots*.1,k.traagst>1.e8?0.:k.traagst,k.grond,k.zwaai,k.laagdraad,k.draad,k.ruk,k.reus,k.zeil,k.muur,gem,k.top.empty()?0.:klein,groot,k.laagst,s.K().gered,goed?"":"  <--");
        Moet(goed,"%s %d: no kilometre",t.naam,richting); return std::string(w); });
    }
    samen.Doe(); return alles?0:1;
}

// ---------------------------------------------------------------- one by one, on a field with a few blocks of our own (Tests/run.sh; no World.txt)
struct Veld
{
    std::unique_ptr<Game> g=std::make_unique<Game>(); double x=0.,y=0.,z=0.;
    Veld() { Dobbel d(11); double beste=1.e9; for(int i=0;i<6000;i++) { const double u=d.R(-2600.,2600.),w=d.R(-2600.,2600.),t=Terrain(u,w); if(t<3. || std::abs(Surface(u,w)-t)>.01) continue; double scheef=0.; for(int k=0;k<24;k++) { const double e=k<8?20.:k<16?60.:130.; const double q=Terrain(u+e*std::cos(k*Pi/4.),w+e*std::sin(k*Pi/4.)); scheef=std::max(scheef,std::abs(q-t)*(e<100.?1.:.4)); } if(scheef>=beste) continue; bool vrij=true; for(const Block& b:g->walls) vrij&=std::abs(b.x-u)>160.+b.halfX || std::abs(b.y-w)>160.+b.halfY; for(const Frail& f:g->crash.frails) vrij&=std::hypot(f.x-u,f.y-w)>150.; double s1=0.,s2=0.,s3=0.; if(!vrij || RailNear(u,w,170.,s1,s2,s3)) continue; beste=scheef; x=u; y=w; } z=Terrain(x,y); std::printf("  field at %.0f %.0f, %.1f m high, flat to %.2f m\n",x,y,z,beste); }
    void Blok(double u,double w,double hu,double hw,double top,double low=-1.e9,double draai=0.) { Block b{}; b.x=x+u; b.y=y+w; b.halfX=hu; b.halfY=hw; b.top=z+top; b.low=low<-1.e8?low:z+low; b.turn=draai; g->walls.push_back(b); }
};
struct Proef { Speler s; double x,y,z; explicit Proef(const Veld& v):s(*v.g),x(v.x),y(v.y),z(v.z) {} void Zet(Pak p,double u,double w,double yaw,double op=-1.) { s.Zet(p,x+u,y+w,yaw,op<0.?-1.e9:z+op); } V Bij() const { const V p=s.At(); return {p.x-x,p.y-y,p.z-z}; } int Zei(Zeg w) { int n=0; const held::Kern& k=s.K(); for(int i=std::max(0,k.events-64);i<k.events;i++) n+=k.ring[size_t(i%64)].what==w; return n; } };
// Fallen into the sea: with the button down he is out of it again by himself, in every suit. praat: every so many pictures where he is.
void Zee(int praat)
{
    const auto g=std::make_unique<Game>(); double zx=0.,zy=0.; Dobbel d(5);
    for(int i=0;i<20000;i++) { zx=d.R(-2600.,2600.); zy=d.R(-2600.,2600.); bool diep=true; for(int k=0;k<16;k++) diep&=Terrain(zx+k*20.*std::cos(k*1.),zy+k*20.*std::sin(k*1.))<-6.; if(diep) break; }
    for(Pak pak:{Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}) {
        Speler s(*g); s.Zet(pak,zx,zy,0.,6.); bool nat=false; for(int i=0;i<60*4;i++) { s.c=Control{}; if(i<150) s.c.up=-1.; s.Stap(); nat|=s.g->swim; }
        double hoog=-9.,uit=-1.,weer=0.; for(int i=0;i<60*7;i++) { s.Beeld1(0.,0.,true); const V u=s.At(); hoog=std::max(hoog,u.z); if(uit<0. && u.z>1.5) uit=i*Dt; if(uit>=0.) weer+=s.g->swim?Dt:0.; if(praat && i%praat==0) std::printf("    %.2f %s swim %d air %d at %.1f,%.1f,%.2f v %.1f %.1f %.1f held %.2f water %.2f\n",i*Dt,Naam(s.K().doet),s.g->swim,s.g->airborne,u.x-zx,u.y-zy,u.z,s.K().v.x,s.K().v.y,s.K().v.z,s.K().houdt,s.K().klok-s.K().zwom); }
        const V q=s.At(); const double ver=std::hypot(q.x-zx,q.y-zy); std::printf("  sea, %s: swam %d, out after %.1f s, back in it for %.1f s, %.0f m high and %.0f m on\n",Naam(pak),nat,uit,weer,hoog,ver);
        Moet(nat && hoog>5. && s.g->heldpak.Busy() && ver>30. && weer<=0.,"%s out of the sea with one button",Naam(pak));
    }
}
// ---------------------------------------------------------------- the brothers
// Two games with a line between them that is late and loses one in five of what is only shown: what the one does the other knows, soon and right.
struct Lijn
{
    struct Post { double komt; int naar; bool toon; double at; std::string bytes; }; std::vector<Post> onderweg; double klok=100.,laat=.04,kwijt=0.; Dobbel d{77}; size_t bytes=0; int stuks=0;
    void Stap(Game** g,int n)
    {
        klok+=Dt;
        for(int i=0;i<n;i++) {
            Words& w=g[i]->words; w.on=true; w.me=i; w.clock=klok; w.Creeps(Dt); w.who=uint8_t(((1u<<n)-1u)&~(1u<<i));
            for(auto& o:w.out) for(int j=0;j<n;j++) if(j!=i && (o.who<0 || o.who==j)) onderweg.push_back({klok+laat,j|i<<4,false,klok,o.bytes}); w.out.clear();
            if(w.fresh>>int(Topic::Held)&1u) { const auto& b=w.shows[size_t(Topic::Held)]; bytes+=b.size(); ++stuks; for(int j=0;j<n;j++) if(j!=i && !d.Kans(kwijt)) onderweg.push_back({klok+laat+d.R(0.,.02),j|i<<4,true,klok,b}); } w.fresh=0; }
        for(size_t k=0;k<onderweg.size();) { auto& q=onderweg[k]; if(q.komt>klok || (q.naar&15)>=n) { ++k; continue; } Words& w=g[q.naar&15]->words; if(q.toon) w.Saw(Topic::Held,q.naar>>4,q.at,q.bytes); else w.Heard(Topic::Held,q.naar>>4,q.bytes); onderweg.erase(onderweg.begin()+long(k)); }
    }
};
void Broers(int deel=-1)      // 0 the bytes, 1 to 3 a suit, 4 the net: they do not need each other, so they can run beside each other
{
    // Into bytes and back, whatever he does; and rubbish from outside is never a suit that cannot be.
    if(deel<=0) { Dobbel d(5); size_t langst=0; for(int i=0;i<4000;i++) {
        held::Maat m,n; m.pak=1+d.N(3); m.set=d.N(6); m.bezig=d.Kans(.7); if(m.bezig) { m.doet=d.N(held::Doeten); m.beurt=d.N(256); m.draad=d.Kans(.4); m.touw=!m.draad && d.Kans(.2); m.strak=d.Kans(.5); m.knop=d.Kans(.5); m.getal=d.R(0.,.99); m.bank=d.R(-1.4,1.4); m.ruimte=d.R(0.,31.); if(m.draad || m.touw) m.haak={d.R(-9000.,9000.),d.R(-9000.,9000.),d.R(-90.,900.)}; }
        m.werpt=d.Kans(.1); if(m.werpt) m.net={d.R(-9000.,9000.),d.R(-9000.,9000.),d.R(-90.,900.)}; m.aan=d.Kans(.3)?d.R(0.,4.9):9.; const std::string s=held::Schrijf(m); langst=std::max(langst,m.werpt?0:s.size());
        Moet(held::Lees(s,n) && n.Zelfde(m) && n.knop==m.knop && std::abs(n.aan-m.aan)<.011 && (!m.bezig || (std::abs(n.getal-m.getal)<.011 && std::abs(n.bank-m.bank)<.007 && std::abs(n.ruimte-m.ruimte)<.13)) && held::Lengte(n.haak-m.haak)<.02 && held::Lengte(n.net-m.net)<.02,"a suit comes back as it was written (%d)",i);
        Moet(!held::Lees(s.substr(0,s.size()-1),n) && !held::Lees(s+"x",n),"a piece of a suit is no suit"); std::string vuil(size_t(d.N(28)),' ');
        for(char& c:vuil) c=char(d.N(256));
        held::Maat q; if(held::Lees(vuil,q)) Moet(q.pak>=0 && q.pak<=3 && q.set>=0 && q.set<6 && q.doet>=0 && q.doet<held::Doeten && std::isfinite(q.haak.x+q.haak.y+q.haak.z+q.net.x+q.net.y+q.net.z),"rubbish becomes no suit");
        held::Zeil z; if(held::LeesNet(vuil,z)) Moet(z.kleur>=0 && z.kleur<6 && held::Lengte(z.b-z.a)<20.1 && std::isfinite(z.a.x+z.b.x),"rubbish becomes no net"); }
      Moet(langst==16,"the longest is %zu bytes",langst); }
    // He plays wildly for a minute and a half in each suit; his brother, without one, knows it all the time.
    Veld v; v.Blok(60.,0.,10.,14.,30.); v.Blok(0.,60.,14.,8.,9.); v.Blok(-30.,-40.,.12,.12,6.); v.Blok(-30.,-34.,.12,.12,6.); v.Blok(-60.,20.,8.,20.,14.);
    for(const Pak pak:{Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}) {
        if(deel>=0 && deel!=int(pak)) continue;
        Proef p(v),b(v); p.Zet(Pak::Geen,-20.,0.,0.); b.Zet(Pak::Geen,-40.,-60.,0.); Game* g[2]={p.s.g.get(),b.s.g.get()}; Lijn l; l.kwijt=.2; held::Samen a,z; Dobbel d(uint64_t(pak)*31+3); double go=1.,st=0.; bool kn=false; int fouten=0,beeld=0,weg=0,wissels=0; double haak=0.; std::deque<held::Maat> was; bool ooit=false; int anders=0,ergst=0; uint32_t deed=0,zag=0; int neer=0;
        for(int i=0;i<60*90;i++) {
            if(i==60) p.s.g->heldpak.Trek(*g[0],pak); if(i%40==0) { go=d.Kans(.8)?1.:0.; st=d.R(-1.,1.); kn=d.Kans(.65); }
            // Owl and iron would only climb this way: so now and then they come down until they stand, and go up again a second later. The iron one with down and
            // nothing else, the owl by letting everything go: with down and forward held both keep skimming over the ground.
            if(pak!=Pak::Spinner && i%900==360) neer=60; if(neer>0 && !p.s.g->heldpak.Busy()) --neer;
            if(neer>0) { p.s.c=Control{}; p.s.c.by=handje::Number; p.s.c.up=pak==Pak::IJzerpak?-1.:0.; p.s.Stap(); } else p.s.Beeld1(go,st,kn);
            b.s.Beeld1(0.,0.,false); a.Step(*g[0],2,2,Dt); z.Step(*g[1],0,0,Dt); l.Stap(g,2);
            const held::Maat* m=z.Van(0); was.push_back(a.ik); if(was.size()>40) was.pop_front(); if(i<60*3) { ooit|=m!=nullptr; continue; } if(!m) { ++weg; continue; } ++beeld; if(a.ik.bezig) deed|=1u<<a.ik.doet; else deed|=1u<<31; if(m->bezig) zag|=1u<<m->doet; else zag|=1u<<31;
            // What he sees must have been true somewhere in the last third of a second; and the hook lies where it lay.
            bool waar=false; for(size_t k=was.size()>24?was.size()-24:0;k<was.size();k++) waar|=was[k].doet==m->doet && was[k].bezig==m->bezig && was[k].draad==m->draad && was[k].touw==m->touw; if(!waar) { ++fouten; ergst=std::max(ergst,++anders); } else anders=0; wissels+=was.size()>1 && !was.back().Zelfde(was[was.size()-2]);
            if(m->draad || m->touw) {
                double kort=1.e9; for(const auto& w:was) if(w.draad || w.touw) kort=std::min(kort,held::Lengte(w.haak-m->haak)); if(waar) haak=std::max(haak,kort);
            }
            Moet(m->pak==int(pak) && m->set==2,"his suit and its colours (%d %d)",m->pak,m->set);
        }
        const double per=double(l.bytes)/90.; std::printf("  brothers, %s: %d changes in 90 s, the other one a moment behind; wrong for longer than .4 s %d of %d pictures (at most %d on end), hook off by %.2f m, %.0f bytes a second in %.1f pieces\n",Naam(pak),wissels,fouten,beeld,ergst,haak,per,l.stuks/90.);
        std::printf("    he did:"); for(int k=0;k<held::Doeten;k++) if(deed>>k&1u) std::printf(" %s%s",Naam(Doet(k)),zag>>k&1u?"":" (NOT SEEN)"); std::printf("%s\n",deed>>31?", and on his feet":""); Moet(deed==zag,"everything he does is seen over there (%x, %x)",deed,zag);
        Moet(ooit && weg==0,"his suit is never gone while he wears it: %d pictures",weg); Moet(fouten<beeld/60 && ergst<20,"what he does is known: %d of %d pictures wrong, %d on end",fouten,beeld,ergst); Moet(haak<.03,"the hook lies %.2f m off",haak); Moet(per<260. && wissels>5,"%.0f bytes a second",per);
        // The line falls away for five seconds: he keeps his suit, and hangs still. Then it goes off, and his brother sees that at once.
        for(int i=0;i<300;i++) { p.s.Beeld1(0.,0.,false); a.Step(*g[0],2,2,Dt); g[0]->words.fresh=0; g[1]->words.clock+=Dt; z.Step(*g[1],0,0,Dt); } Moet(z.Van(0) && !z.Van(0)->bezig,"a bad line does not undress him"); l.klok=g[1]->words.clock;
        p.s.g->heldpak.Trek(*g[0],Pak::Geen); int uit=-1; for(int i=0;i<120 && uit<0;i++) { p.s.Beeld1(0.,0.,false); a.Step(*g[0],2,2,Dt); z.Step(*g[1],0,0,Dt); l.Stap(g,2); if(!z.Van(0)) uit=i; } Moet(uit>=0 && uit<60,"off is off: after %d pictures",uit);
        const size_t stil=l.bytes; for(int i=0;i<60*8;i++) { a.Step(*g[0],2,2,Dt); l.Stap(g,2); } const size_t na=l.bytes; for(int i=0;i<600;i++) { a.Step(*g[0],2,2,Dt); l.Stap(g,2); } Moet(l.bytes==na,"without a suit nothing goes over the line (%zu, %zu)",na-stil,l.bytes-na);
        Moet(!b.s.g->heldpak.Busy() && b.s.g->heldpak.pak==Pak::Geen,"his brother himself notices nothing of it");
    }
    // A net that he shoots is there for his brother too, who has no suit: he steps in it and flies up, and it throws him every time. Whoever comes in later finds it there.
    if(deel<0 || deel==4) { Proef p(v),b(v),c(v); p.Zet(Pak::Spinner,0.,0.,0.); b.Zet(Pak::Geen,0.,0.,0.); c.Zet(Pak::Geen,20.,20.,0.); Game* g[3]={p.s.g.get(),b.s.g.get(),c.s.g.get()}; Lijn l; held::Samen a,z,y; const auto samen=[&](int n) { p.s.Beeld1(0.,0.,false); b.s.Beeld1(0.,0.,false); a.Step(*g[0],1,4,Dt); z.Step(*g[1],0,0,Dt); if(n>2) { c.s.Beeld1(0.,0.,false); y.Step(*g[2],0,0,Dt); } l.Stap(g,n); };
      for(int i=0;i<30;i++) samen(2); p.s.c=Control{}; p.s.c.horn=true; p.s.oog.yaw=.4; p.s.oog.pitch=-.5; p.s.c.viewYaw=.4; p.s.c.viewPitch=-.5; p.s.Stap(); for(int i=0;i<90;i++) samen(2); const auto& n1=p.s.K().zeilen; const held::Kern* kb=b.s.g->heldpak.operator->();
      Moet(n1.size()==1 && kb && kb->zeilen.size()==1 && held::Lengte(kb->zeilen[0].a-n1[0].a)<.02 && kb->zeilen[0].rond==n1[0].rond && kb->zeilen[0].kleur==4 && kb->zeilen[0].van==0,"his net is on both islands (%zu and %zu)",n1.size(),kb?kb->zeilen.size():0);
      if(kb && kb->zeilen.size()==1) { const auto q=kb->zeilen[0]; Pose& f=b.s.g->fleet[size_t(Foot)]; f.x=q.a.x; f.y=q.a.y; f.z=held::Bodem(*b.s.g,q.a.x,q.a.y,q.a.z+.5); double hoog=0.; int hup=0; bool daalt=true; for(int i=0;i<60*8;i++) { samen(2); hoog=std::max(hoog,f.z-q.a.z); if(f.vz>5. && daalt) { ++hup; daalt=false; } if(f.vz<0.) daalt=true; }
        std::printf("  his brother's net: he steps in it without a suit, %d hops in eight seconds, %.1f m up, busy %d\n",hup,hoog,int(b.s.g->heldpak.Busy())); Moet(hup>=3 && hoog>1.8 && hoog<14. && !b.s.g->heldpak.Busy(),"without a suit his brother's net throws him up: %d hops, %.1f m",hup,hoog); }
      for(int i=0;i<60;i++) samen(3); const held::Kern* kc=c.s.g->heldpak.operator->(); Moet(kc && kc->zeilen.size()==1,"whoever comes in later finds the net there"); Moet(kb && kb->zeilen.size()==1,"and nobody gets it twice");
      for(int i=0;i<60*245;i++) samen(3); Moet(p.s.K().zeilen.empty() && kb && kb->zeilen.empty() && kc && kc->zeilen.empty(),"after four minutes it is gone everywhere"); }
}
void Proeven()
{
    Veld v; v.Blok(60.,0.,10.,14.,30.);                               // a tower of thirty metres
    v.Blok(49.4,0.,.6,14.,12.4,12.);                                    // with a ledge round it at twelve metres
    v.Blok(0.,60.,14.,8.,9.); v.Blok(0.,50.5,14.,1.5,4.2,3.9);            // a house with an awning of three metres
    v.Blok(-60.,0.,8.,20.,14.,-1.e9,.5);                                // one that stands askew
    v.Blok(-30.,-40.,.12,.12,6.); v.Blok(-30.,-34.,.12,.12,6.);        // two posts, six metres apart
    v.Blok(80.,80.,9.,6.,5.,1.6);                                        // a rock that hangs over the ground, with just his own height under it
    v.Blok(70.,-80.,3.,10.,9.); v.Blok(76.52,-80.,3.,10.,14.,-1.e9,-.02);      // two houses with a crack between them that is narrower than he is
    v.Blok(0.,-60.,30.,.2,2.4); v.Blok(-20.,-50.,.2,8.,2.4); v.Blok(20.,-50.,.2,8.,2.4);      // a yard with a wall round three sides
    { Proef p(v); p.Zet(Pak::Geen,30.,0.,0.); for(int i=0;i<600;i++) { p.s.Beeld1(1.,0.,i%90<20); Moet(!p.s.g->heldpak.Busy(),"without a suit nothing of it runs"); } }
    // Forward, and nothing else: up the tower, round the ledge, over the edge and on over the roof.
    { Proef p(v); p.Zet(Pak::Spinner,30.,1.,0.); double op=-1.,boven=-1.,stil=0.,langst=0.; V was=p.Bij(); for(int i=0;i<60*14 && boven<0.;i++) { p.s.Beeld1(1.,0.,false); const V q=p.Bij(); if(op<0. && q.z>.5) op=p.s.t; if(q.z>29.9 && q.x>51. && p.s.K().doet==Doet::Loopt) boven=p.s.t; if(held::Lengte(q-was)<.02) langst=std::max(langst,stil+=Dt); else stil=0.; was=q; }
        std::printf("  wall: from the ground to the roof of 30 m in %.1f s, never still for more than %.2f s, freed %d\n",boven-op,langst,p.s.K().gered); Moet(boven>0. && boven-op<5.5 && langst<.3 && p.s.K().gered==0,"up the wall and over the edge by only walking on"); }
    // With the button down he flies on over the edge: brushing it costs him nothing of his way up, whatever moment he comes there.
    { int bleef=0,over=0; for(int k=0;k<24;k++) { Proef p(v); p.Zet(Pak::Spinner,30.,1.,0.); double was=0.; for(int i=0;i<60*9;i++) { p.s.Beeld1(1.,0.,i>90+k); const V q=p.Bij(); const double op=p.s.K().v.z; if(q.z>29. && q.z<32. && was>6.) { over+=q.z>30. && op>6.; if(p.s.K().doet==Doet::Loopt) { ++bleef; break; } } was=op; if(q.z>32.) break; } }
        std::printf("  over the edge with the button down: 24 times, stopped dead on it %d times\n",bleef); Moet(over>20 && bleef==0,"over the edge in one go: %d stopped, %d pictures above it",bleef,over); }
    // The pull at a tree or the edge of a roof catches a fall in a bend: his speed up and down never jumps there.
    { int n=0; double ergst=0.; for(double yaw:{1.57,0.,-1.57,3.1}) { Speler s; s.Zet(Pak::Spinner,2275.,300.,yaw); int had=0; double was=0.; for(int i=0;i<60*40;i++) { s.Beeld1(1.,i>600 && i<1100?.7:0.,i>20 && i%110<80); const int nu=s.K().rukken; const double op=s.K().v.z; if(nu>had) { ++n; ergst=std::max(ergst,op-was); } had=nu; was=op; } }
        std::printf("  %d pulls out of the air: at most %.1f m/s up in one picture\n",n,ergst); Moet(ergst<3.5,"a pull that jerks: %.1f m/s in one picture",ergst); }
    // He stands on the road and a car stops behind him, right before the lens: soon it looks over that, without a jerk (a bumper at his back: then his head is enough). A car that only drives past does nothing.
    for(const Pak pak:{Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}) for(const double achter:{2.8,3.4,4.2}) {
        Proef p(v); p.Zet(pak,-20.,70.,0.); for(int i=0;i<120;i++) p.s.Beeld1(0.,0.,false); auto& e=p.s.g->crash.extras[0]; e.p=p.s.g->Player(); e.halfL=2.1; e.halfW=.95; double knik=0.,op=0.,was=p.s.lens.pitch,wasz=p.s.lens.eye.z,wasop=0.; const double stond=wasz;
        const auto vrij=[&] { const V h=p.s.At(); const sight::Point borst{h.x,h.y,h.z+(achter<3.?1.2:.75)}; double t=1.; sight::Crates(*p.s.g,h.x,h.y,20.,[&](const sight::Crate& c) { t=std::min(t,sight::Touch(c,borst,p.s.lens.eye-borst,0.)); }); return t>=1.; };
        const auto kijk=[&] { p.s.Beeld1(0.,0.,false); knik=std::max(knik,std::abs(p.s.lens.pitch-was)/Dt); was=p.s.lens.pitch; const double nu=(p.s.lens.eye.z-wasz)/Dt; op=std::max(op,std::abs(nu-wasop)/Dt); wasop=nu; wasz=p.s.lens.eye.z; };
        const double x0=e.p.x,y0=e.p.y; e.on=true; e.p.yaw=Pi/2.; e.p.x=x0-achter; for(int i=0;i<90;i++) { e.p.y=y0-12.+24.*i/90.; kijk(); } e.on=false; e.p.y=y0; e.p.yaw=0.; Moet(std::abs(p.s.lens.eye.z-stond)<.15,"a car that only passes lifts the lens %.2f m",p.s.lens.eye.z-stond);
        const bool eerst=[&] { e.on=true; return vrij(); }(); knik=op=0.; for(int i=0;i<150;i++) kijk(); const bool ziet=vrij(); if(pak==Pak::Spinner) std::printf("  a car %.1f m behind him: %s, after 2.5 s %s, lens %.2f m higher, nods %.1f degrees/s, jolt %.0f m/s2\n",achter,eerst?"free":"hidden",ziet?"free":"hidden",p.s.lens.eye.z-stond,knik*57.3,op);
        Moet(ziet && knik*57.3<16. && op<25.,"a car that stops %.1f m behind him: %s, nods %.1f, jolt %.0f",achter,ziet?"free":"hidden",knik*57.3,op);
    }
    // The same slantwise, and into the wall that stands askew.
    for(double w:{-.5,-.25,.25,.5}) { Proef p(v); const double a=Pi+w; p.Zet(Pak::Spinner,-52.-24.*std::cos(a),2.-24.*std::sin(a),a); double hoog=0.; for(int i=0;i<60*17;i++) { p.s.Beeld1(1.,0.,false); hoog=std::max(hoog,p.Bij().z); } Moet(hoog>13.9,"up a wall askew, coming at it from %.1f: %.1f m",w,hoog); }
    // Up under the awning: round it, or along it from below, and on up the house.
    { Proef p(v); p.Zet(Pak::Spinner,2.,40.,Pi/2.); double boven=-1.; for(int i=0;i<60*20 && boven<0.;i++) { p.s.Beeld1(1.,0.,false); if(p.Bij().z>8.9 && p.s.K().doet==Doet::Loopt) boven=p.s.t; } std::printf("  awning: on the roof above it after %.1f s, hung %d times\n",boven,p.Zei(Zeg::Hang)); Moet(boven>0.,"past an awning onto the roof"); }
    // Held down below a ceiling he hangs; let go of the button he still hangs; down is down.
    { Proef p(v); p.Zet(Pak::Spinner,2.,50.5,0.); for(int i=0;i<70;i++) p.s.Beeld1(0.,0.,true); const bool hangt=p.s.K().doet==Doet::Plafond; for(int i=0;i<120;i++) p.s.Beeld1(0.,0.,false); const bool nog=p.s.K().doet==Doet::Plafond; for(int i=0;i<40;i++) { Control c; c.up=-1.; p.s.c=c; p.s.Stap(); } Moet(hangt && nog && p.Bij().z<.3,"hangs %d, still %d, and then down: %.2f",hangt,nog,p.Bij().z); }
    // Onto a post like a bird.
    { Proef p(v); p.Zet(Pak::Spinner,-30.6,-40.4,0.,11.); for(int i=0;i<120;i++) p.s.Beeld1(0.,0.,false); const V q=p.Bij(); Moet(p.s.K().doet==Doet::Zit && std::abs(q.z-6.)<.1,"sits on a post: %s at %.2f",Naam(p.s.K().doet),q.z); for(int i=0;i<90;i++) p.s.Beeld1(1.,0.,false); Moet(p.Bij().z<1. && p.s.K().doet==Doet::Loopt,"and off it again"); }
    // A net between two posts, and into it.
    { Proef p(v); p.Zet(Pak::Spinner,-36.,-37.,0.); for(int i=0;i<30;i++) p.s.Beeld1(0.,0.,false); p.s.c=Control{}; p.s.c.horn=true; p.s.oog.yaw=std::atan2(-3.,6.); p.s.Stap(); for(int i=0;i<60;i++) p.s.Beeld1(0.,0.,false); const auto& z=p.s.K().zeilen; const bool tussen=!z.empty() && !z.back().rond; std::printf("  net: %zu, between posts %d, %.1f m wide\n",z.size(),tussen,z.empty()?0.:held::Lengte(z.back().b-z.back().a)); Moet(tussen,"a sheet between two posts");
        if(tussen) { const V m=(z.back().a+z.back().b)*.5; p.s.g->fleet[size_t(Foot)].x=m.x; p.s.g->fleet[size_t(Foot)].y=m.y; p.s.g->fleet[size_t(Foot)].z=m.z+7.; p.s.g->airborne=true; double hoog=0.; bool op=false; for(int i=0;i<150;i++) { p.s.Beeld1(0.,0.,false); op|=p.s.K().v.z>5.; if(op) hoog=std::max(hoog,p.s.At().z-m.z); } Moet(hoog>2.2 && hoog<12.,"bounces %.1f m high",hoog);
            // And a toy that falls in: up again, and in the end it lies beside it.
            Game& w=*p.s.g; const int wie=w.AddProp(Toy::Ball,m.x+.2,m.y+.1,0.,1.,-1,m.z+3.); for(int i=0;i<3 && w.props[size_t(wie)].body<0;i++) p.s.Beeld1(0.,0.,false);
            if(wie<0 || w.props[size_t(wie)].body<0) std::printf("  nothing here to drop into the net\n"); else {
                w.fleet[size_t(Foot)].x=m.x-12.; const int b=w.props[size_t(wie)].body; auto& L=w.bodies.bodies[size_t(b)]; L.Place({m.x+.2,m.y+.1,m.z+4.},{}); L.v=L.w={}; w.bodies.Moved(b); w.bodies.Wake(b); int hup=0; double top=0.; bool daalt=true;
                for(int i=0;i<900;i++) { p.s.Beeld1(0.,0.,false); const auto& N=w.bodies.bodies[size_t(b)]; if(N.v.z>2.5 && daalt) { ++hup; daalt=false; } if(N.v.z<0.) daalt=true; if(hup) top=std::max(top,N.x.z-m.z); }
                const auto& N=w.bodies.bodies[size_t(b)]; std::printf("  a toy falls into it: %d hops, %.1f m up, lies %.1f m from the middle, %.1f under it\n",hup,top,std::hypot(N.x.x-m.x,N.x.y-m.y),m.z-N.x.z); Moet(hup>0 && hup<12 && top>.6,"a toy bounces in the net (%d hops)",hup); Moet(held::Lengte({N.v.x,N.v.y,N.v.z})<.5,"and comes to rest"); } } }
    // The threads, with one button and nothing else, over an empty field.
    { Proef p(v); p.Zet(Pak::Spinner,-20.,20.,.8); double ver=0.,na10=0.; for(int i=0;i<60*20;i++) { p.s.Beeld1(0.,0.,i>10); ver=std::max(ver,std::hypot(p.Bij().x+20.,p.Bij().y-20.)); if(i==600) na10=ver; } std::printf("  threads: %.0f m after ten seconds and %.0f m after twenty, with one button\n",na10,ver); Moet(na10>90. && ver>260.,"one button is enough to swing"); }
    // The owl: long and calm, a dive gives speed, and speed gives height.
    { Proef p(v); p.Zet(Pak::Nachtuil,0.,0.,.8,100.); double t0=-1.,z0=0.; V van; for(int i=0;i<60*40;i++) { p.s.Beeld1(0.,0.,i<30); if(i==60*5) { t0=p.s.t; van=p.Bij(); z0=van.z; } } const V q=p.Bij(); const double ver=std::hypot(q.x-van.x,q.y-van.y),glij=ver/std::max(.1,z0-q.z); std::printf("  owl: %.0f m in %.0f s, %.1f m ahead for each metre down, %.1f m/s\n",ver,p.s.t-t0,glij,ver/(p.s.t-t0)); Moet(glij>13.5 && glij<22.,"glides calmly and far: %.1f",glij);
      double snelst=0.;
      Proef e(v); e.Zet(Pak::Nachtuil,0.,0.,.8,140.); for(int i=0;i<120;i++) e.s.Beeld1(0.,0.,i<30); const double van1=e.Bij().z; for(int i=0;i<150;i++) { e.s.c=Control{}; e.s.c.up=-1.; e.s.Stap(); snelst=std::max(snelst,e.s.K().snel); } double onder=e.Bij().z,top=onder; for(int i=0;i<60*5;i++) { e.s.Beeld1(0.,0.,false); const double nu=e.Bij().z; if(nu<onder) top=onder=nu; top=std::max(top,nu); } std::printf("  owl: a dive of %.0f m to %.0f m/s, and %.0f m up again\n",van1-onder,snelst,top-onder); Moet(snelst>33. && top-onder>12.,"dives and swoops"); }
    // Down on its feet: softly.
    { Proef p(v); p.Zet(Pak::Nachtuil,-20.,20.,.8,14.); double val=0.; bool neer1=false; for(int i=0;i<60*20 && !neer1;i++) { const double was=p.Bij().z; p.s.Beeld1(0.,0.,i<30); if(i>40 && p.s.K().doet==Doet::Loopt && !p.s.g->airborne) neer1=true; else if(i>40) val=(was-p.Bij().z)/Dt; } std::printf("  owl: touches the ground at %.1f m/s down\n",val); Moet(neer1 && val<2.6,"lands quietly"); }
    // The hook: up to the edge of the roof he looks at, and he stands on it.
    { Proef p(v); p.Zet(Pak::Nachtuil,30.,0.,0.); for(int i=0;i<20;i++) p.s.Beeld1(0.,0.,false); p.s.c=Control{}; p.s.c.horn=true; p.s.Stap(); for(int i=0;i<60*4;i++) p.s.Beeld1(0.,0.,false); const V q=p.Bij(); std::printf("  hook: %d, now at %.1f %.1f %.1f, %s\n",p.Zei(Zeg::Haak),q.x,q.y,q.z,Naam(p.s.K().doet)); Moet(p.Zei(Zeg::Haak)>0 && q.z>11. && p.s.K().doet==Doet::Loopt,"hooked up to an edge, and stands on it"); }
    // With the button down he shoots on over it, into his cape.
    { Proef p(v); p.Zet(Pak::Nachtuil,28.,0.,0.); double hoog=0.; bool cape=false; for(int i=0;i<60*8;i++) { p.s.Beeld1(0.,0.,i>5); hoog=std::max(hoog,p.Bij().z); cape|=p.s.K().doet==Doet::Zweeft && p.Bij().z>25.; } std::printf("  hook with the button down: %d, as high as %.0f m\n",p.Zei(Zeg::Haak),hoog); Moet(p.Zei(Zeg::Haak)>0 && hoog>31. && cape,"over the edge into his cape"); }
    // The iron suit: stands still in the air, is off fast, stops softly and never against the tower; and lands on one knee.
    { Proef p(v); p.Zet(Pak::IJzerpak,0.,0.,0.); for(int i=0;i<80;i++) p.s.Beeld1(0.,0.,i>5 && i<50); for(int i=0;i<90;i++) p.s.Beeld1(0.,0.,false); const V a=p.Bij(); for(int i=0;i<600;i++) p.s.Beeld1(0.,0.,false); const V b=p.Bij(); Moet(p.s.K().doet==Doet::Hangt && held::Lengte(b-a)<.3,"stands still in the air: %s, %.2f m",Naam(p.s.K().doet),held::Lengte(b-a));
      double snelst=0.; for(int i=0;i<60*4;i++) { p.s.Beeld1(0.,0.,true); snelst=std::max(snelst,held::Lengte(p.s.K().v)); } const V c=p.Bij(); int stop=0; for(;stop<300 && held::Lengte(p.s.K().v)>1.;stop++) p.s.Beeld1(0.,0.,false); std::printf("  iron: %.0f m/s, stands still again after %.1f s and %.0f m, passed the tower at %.0f m high\n",snelst,stop*Dt,held::Lengte(p.Bij()-c),c.z); Moet(snelst>40. && stop*Dt<1.8 && p.Zei(Zeg::Klap)==0,"fast, and softly still");
      p.s.c=Control{}; p.s.c.use=true; p.s.Stap(); bool knie=false; for(int i=0;i<60*12;i++) { p.s.Beeld1(0.,0.,false); knie|=p.s.K().doet==Doet::Knielt; } Moet(knie && p.s.K().doet==Doet::Loopt && !p.s.g->airborne,"lands on one knee where he is: %s",Naam(p.s.K().doet)); }
    // Out of a yard with walls every suit gets with forward and the button.
    for(Pak pak:{Pak::Spinner,Pak::Nachtuil,Pak::IJzerpak}) for(int k=0;k<4;k++) { Proef p(v); p.Zet(pak,0.,-55.,k*Pi/2.); for(int i=0;i<60*8;i++) p.s.Beeld1(1.,0.,i>10); const V q=p.Bij(); Moet(std::hypot(q.x,q.y+55.)>25.,"%s gets out of a yard, way %d: %.0f m",Naam(pak),k,std::hypot(q.x,q.y+55.)); }
    // Under the low rock: with the button and forward out from under it, and up it.
    for(int k=0;k<4;k++) { Proef p(v); p.Zet(Pak::Spinner,80.,80.,k*Pi/2.); for(int i=0;i<60*8;i++) p.s.Beeld1(1.,0.,i>10); const V q=p.Bij(); Moet(p.s.K().gered==0 && std::hypot(q.x-80.,q.y-80.)>25.,"out from under a low rock, way %d: %.0f m",k,std::hypot(q.x-80.,q.y-80.)); }
    // The little cape of his dog: on its back when it stands, up behind it when it runs, never through it.
    { paws::Dog d; paws::Stance a; paws::Mood m; held::HondKaap k; double diep=0.,rek=0.,rust=0.,vliegt=0.,terug=1.,steil=0.,wappert=0.,top=0.; int n=0; const auto lang=[](const paws::V3& p,const paws::V3& q) { return std::hypot(p.x-q.x,p.y-q.y,p.z-q.z); }; const auto& R=held::HondKaap::Rust;
      for(double t=0.;t<20.;t+=Dt) {
          const double hard=t<4.?0.:t<8.?1.3:t<13.?7.:t<16.?0.:9.; a.speed+=std::clamp(hard-a.speed,-9.*Dt,6.*Dt); a.yaw+=(t<8.?.4:t<13.?-1.:2.)*(hard>0.?Dt:0.); a.x+=std::cos(a.yaw)*a.speed*Dt; a.y+=std::sin(a.yaw)*a.speed*Dt; m.sit=t>14. && t<16.?1.:0.;
          d.Step(a,m,Dt,[](double,double,double) { return 0.; }); k.Step(d,a,Dt,t>.3); float uit[held::HondKaap::Getallen]; k.Export(d,a,uit); for(float q:uit) Moet(std::isfinite(q),"the cape of the dog is somewhere");
          paws::V3 r[5]; static constexpr paws::Bone Bij[5]={paws::Bone::Neck,paws::Bone::Chest,paws::Bone::Loin,paws::Bone::Hips,paws::Bone::Hips}; for(int j=0;j<5;j++) r[j]=d.World(Bij[j],R[j]);
          for(int j=1;j<5;j++) { diep=std::min(diep,k.p[j].z-std::min(r[j].z,r[j-1].z)); rek=std::max(rek,std::abs(lang(k.p[j],k.p[j-1])-lang(R[j],R[j-1]))); } { const auto l=k.p[4],b=k.p[0]; const paws::V3 w{r[4].x-r[0].x,r[4].y-r[0].y,r[4].z-r[0].z}; const double wl=lang(r[4],r[0]),naar=((l.x-b.x)*w.x+(l.y-b.y)*w.y+(l.z-b.z)*w.z)/wl; terug=std::min(terug,naar); steil=std::max(steil,std::acos(std::clamp(naar/std::max(1.e-6,lang(l,b)),-1.,1.))*57.3); wappert=std::max(wappert,std::abs((l.z-r[4].z)-top)/Dt); top=l.z-r[4].z; } if(t>2. && t<4.) rust=std::max(rust,k.p[4].z-r[4].z); if(t>10. && t<13.) { vliegt+=k.p[4].z-r[4].z; ++n; } }
      std::printf("  the dog: its cape lies within %.0f cm, flies %.0f cm up when it runs, through its back %.1f cm, stretch %.1f cm; at its steepest %.0f degrees, never nearer than %.0f cm behind the collar, flaps %.1f m/s\n",rust*100.,vliegt/n*100.,-diep*100.,rek*100.,steil,terug*100.,wappert); Moet(rust<.03 && vliegt/n>.05 && diep>-.02 && rek<.02 && steil<42. && terug>.22 && wappert<2.8,"the little cape of the dog"); }
    Zee(0);
    // Down in a crack: out of it, whatever he does.
    for(int k=0;k<4;k++) for(bool knop:{false,true}) { Proef p(v); p.Zet(Pak::Spinner,73.25,-80.+k,k*Pi/2.,7.); p.s.g->fleet[size_t(Foot)].vz=-3.; double ver=0.; for(int i=0;i<60*9;i++) { p.s.Beeld1(1.,0.,knop && i>10); const V q=p.Bij(); ver=std::max(ver,std::hypot(q.x-73.25,q.y+80.-k)); } Moet(ver>(knop?9.:3.) && p.s.K().gered==0,"out of a crack, way %d button %d: %.1f m, freed %d",k,knop,ver,p.s.K().gered); }
    Broers();
    // Off, and into something else in between.
    { Proef p(v); p.Zet(Pak::IJzerpak,0.,0.,0.,40.); for(int i=0;i<60;i++) p.s.Beeld1(0.,0.,false); Moet(p.s.g->heldpak.Busy(),"hangs"); Game copy(*p.s.g); p.s.g->heldpak.Trek(*p.s.g,Pak::Geen); for(int i=0;i<60*12;i++) p.s.Beeld1(0.,0.,false); Moet(!p.s.g->heldpak.Busy() && !p.s.g->airborne && p.Bij().z<.5,"off in the air: he comes down as always"); Moet(copy.heldpak.Busy() && copy.heldpak->at.z>v.z+20.,"a copy of the game has its own"); }
}
}

int main(int argc,char** argv)
{
    const std::string wat=argc>1?argv[1]:"";
    if(wat=="pad") return Teken(argc,argv);
    if(wat=="eerste") return Eerste();
    if(wat=="waar") return Waar(argc,argv);
    if(wat=="meet") return Meet();
    if(wat=="samen") { Broers(argc>2?std::atoi(argv[2]):-1); std::printf(fout?"FAILED %d\n":"held samen: fine\n",fout); return fout?1:0; }
    if(wat=="zee") { Zee(argc>2?std::atoi(argv[2]):6); return fout?1:0; }
    if(wat=="kind" || wat=="verkeer") { Verkeer=wat=="verkeer"; return Wild(argc,argv); }
    if(wat=="keten") return Ketens(argc>2?std::atof(argv[2]):1000.,argc>3?argv[3]:nullptr);
    if(wat=="beeld") return Beeld(argc,argv);
    Proeven();
    std::printf(fout?"FAILED %d\n":"held: fine\n",fout); return fout?1:0;
}
