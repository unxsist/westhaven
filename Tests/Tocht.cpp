// The long adventure (IslandTocht.h): the volcano from inside. Everything he can begin works, ends, and sets him down softly where he can go on;
// nothing holds him, nothing hurts; two children see the same.
#include "IslandSim.h"
#include "IslandTochtKern.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <string>
using namespace island;
using namespace island::tocht;
using hol::Plat;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Dt=1./60.;
std::unique_ptr<Game> World() { return std::make_unique<Game>(); }
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=g.chute=g.skydive=false; }
void Run(Game& g,double seconds,Control c={}) { for(double t=0.;t<seconds;t+=Dt) g.Step(c,Dt); }
void Press(Game& g) { Control c; c.use=true; g.Step(c,Dt); c.use=false; g.Step(c,Dt); }
double Off(const Game& g,double x,double y) { const Pose& p=g.Player(); return std::hypot(p.x-x,p.y-y); }
// Walks towards a place as a child does: view that way, key forwards. Returns how long it took, or below zero.
double Walk(Game& g,double x,double y,double near,double most,bool jumps=false)
{
    double t=0.; while(t<most) { if(Off(g,x,y)<near) return t; const Pose& p=g.Player(); Control c; c.go=1.; c.viewYaw=std::atan2(y-p.y,x-p.x); c.boost=true; if(jumps && std::fmod(t,1.3)<Dt) c.jump=true; g.Step(c,Dt); t+=Dt; } return -1.;
}
void Free(const Game& from,const std::string& what)
{
    auto g=std::make_unique<Game>(from); Run(*g,4.); const Pose p=g->Player(); Must(!g->tocht.Busy(),what+": on his own feet"); Must(!g->airborne || g->chute || hol::InLava(p.x,p.y),what+": stands");
    double best=0.; for(int k=0;k<8;k++) { auto q=std::make_unique<Game>(*g); Control c; c.go=1.; c.viewYaw=k*Pi_/4.; Run(*q,1.6,c); best=std::max(best,Off(*q,p.x,p.y)); } Must(best>2.5,what+": can walk away ("+std::to_string(best)+" m)");
}
Plat Bij(double graden,double r) { return hol::Pool(r,graden*hol::Rad); }

void Shape()
{
    // The land lies whole over the hall and the tunnels, but for the door.
    double least=1.e9,lx=0.,ly=0.,fs=0.; for(double r=0.;r<=100.;r+=4.) for(int d=0;d<360;d+=6) { const Plat q=Bij(d,r); hol::Gat h; if(hol::Hal(q.x,q.y,h) && h.room>0.) { const double e=Terrain(q.x,q.y)-h.top; if(e<least) { least=e; lx=q.x; ly=q.y; } } }
    std::printf("hall: %.0f m of rock over it at least (%.0f,%.0f)\n",least,lx,ly); Must(least>20.,"rock over the hall");
    least=1.e9; double most=0.; for(const auto& h:shape::Halls()) if(!std::strcmp(h.name,"vuurberg") || !std::strcmp(h.name,"vuurklim")) { double run=0.; for(size_t i=1;i<h.line.size();i++) { run+=std::hypot(h.line[i].x-h.line[i-1].x,h.line[i].y-h.line[i-1].y); if(h.name[4]=='b' && run<18.) continue; const double e=Terrain(h.line[i].x,h.line[i].y)-h.line[i].z-h.high[i]; least=std::min(least,e); most=std::max(most,e); } }
    std::printf("tunnels: between %.1f and %.0f m of rock\n",least,most); Must(least>.5,"rock over the tunnels");
    // The rails: smooth, free of walls and floors, and her body is not in the way.
    const auto& r=hol::Rails(); double turn=0.,floor=1.e9,top=1.e9; Punt was=Berg::Op(0.); for(double s=.5;s<Berg::Lang();s+=.5) {
        const Punt p=Berg::Op(s); turn=std::max(turn,std::acos(std::clamp(Punten(p.ahead,was.ahead),-1.,1.))); was=p; const V o=Een(Kruis(p.up,p.ahead));
        for(double w:{-1.,0.,1.}) { const V q=Plus(p.at,o,w); const double f=shape::Below(q.x,q.y,q.z+.4,Terrain(q.x,q.y)); if(q.z-f<floor) { floor=q.z-f; fs=s; } double hoog=0.; if(shape::Vault(q.x,q.y,hoog)) top=std::min(top,hoog-q.z); else { top=-9.; std::printf("  no vault at %.0f m\n",s); } }
    }
    std::printf("rails: %.0f m, turn at most %.1f degrees in half a metre, %.2f m above the floor (at %.0f m), %.1f m under the vault\n",Berg::Lang(),turn/hol::Rad,floor,fs,top); Must(turn<.10,"smooth rails"); Must(floor>.02,"rails above the floor"); Must(top>2.4,"room for his head"); (void)r;
}

void OnFoot()
{
    // From the beach in at the door, through the tunnel to the hall, over the bridge and onto the stone: straight on, and he is there.
    auto g=World(); Put(*g,at::vulkaanstrand.X(2935.),at::vulkaanstrand.Y(2300.),0.); g->fleet[size_t(Foot)].z=g->Floor(g->Player().x,g->Player().y,20.); Run(*g,.5); double sum=0.;
    std::vector<Plat> route={hol::Voor(530.,1.),hol::Voor(504.,.5),hol::Voor(490.,3.6),hol::Voor(478.,3.2),hol::Voor(462.,-3.4)}; for(double r=440.;r>90.;r-=20.) { double w=0.; for(size_t i=1;i<hol::Gang.size();i++) if(r>=hol::Gang[i].r) { w=Meng(hol::Gang[i].w,hol::Gang[i-1].w,(r-hol::Gang[i].r)/(hol::Gang[i-1].r-hol::Gang[i].r)); break; } route.push_back(hol::Voor(r,w+1.6)); }
    for(double r:{76.,60.,50.,32.,14.,2.}) route.push_back(hol::Voor(r,r>70.?3.:0.));
    bool zag=false; for(const Plat& q:route) { const double t=Walk(*g,q.x,q.y,2.2,40.); if(t<0.) { const Pose& p=g->Player(); std::printf("  stuck at (%.1f,%.1f,%.1f), r %.1f, on the way to r %.1f\n",p.x,p.y,p.z,std::hypot(p.x-hol::Cx,p.y-hol::Cy),std::hypot(q.x-hol::Cx,q.y-hol::Cy)); Must(false,"he walks from the beach to the stone"); return; } sum+=t; if(std::hypot(q.x-hol::Cx,q.y-hol::Cy)>500.) zag=g->tocht->berg.deur>.5; }
    std::printf("on foot from the beach to the stone: %.0f s; the door was %s\n",sum,zag?"open before he came":"still shutting him out"); Must(zag,"the door opens in time"); Must(InTunnel(g->Player().x,g->Player().y,g->Player().z+1.),"inside is inside");
    Run(*g,.6); Must(g->tocht->Wat(*g)==Aanbod::Steen,"the stone offers itself"); std::printf("he stands on it at %.2f\n",g->Player().z);
}

void Ride()
{
    auto g=World(); const V q=g->tocht->berg.InKar(1,0.,0.,0.).at; const Plat naast=hol::Voor(487.,-1.6); Put(*g,naast.x,naast.y,hol::VoorZ+.1); Run(*g,.6);
    Must(std::abs(g->Player().z-q.z)<.7,"the cart stands level with him"); Must(g->tocht->Wat(*g)==Aanbod::Instappen,"E gets him in"); Press(*g); Must(g->tocht->on==Rit::Trein,"he sits in the train");
    double t=0.,most=0.,least=99.,snag=0.; Control n; Pose was=g->Player(); double bij=99.; int noten=0; double kijk=0.; TochtBeeld b; double draai=0.,ruk=0.; double ly=0.,lp=0.,ldy=0.; bool eerst=true; int seen=g->tocht->events; double vol=0.,zaal=0.;
    while(t<200.) {
        n.steer=std::sin(t*2.)>0.?1.:-1.; g->Step(n,Dt); t+=Dt; const Kern& k=*g->tocht; const Pose p=g->Player(); if(k.on!=Rit::Trein) break;
        for(;seen<k.events;seen++) { const auto& e=k.ring[size_t(seen%96)]; noten+=e.what==Zeg::Toon; }
        if(t>4.) { most=std::max(most,k.berg.trein.v); } if(k.berg.trein.s>60. && k.berg.trein.s<hol::Rails().hal-30.) least=std::min(least,k.berg.trein.v);
        snag=std::max(snag,std::hypot(std::hypot(p.x-was.x,p.y-was.y),p.z-was.z)/Dt); was=p; bij=std::min(bij,Weg({p.x,p.y,p.z},Berg::OogAt(k.berg.kant))); kijk=std::max(kijk,k.berg.oog); if(k.berg.trein.s>hol::Rails().zaal0 && zaal==0.) zaal=t;
        b.Step(*g,k,0.,0.,Dt,eerst); const double dy=Rond(b.yaw-ly)/Dt,dp=(b.pitch-lp)/Dt; if(!eerst) { draai=std::max(draai,std::hypot(dy,dp)); if(t>.2) ruk=std::max(ruk,std::abs(dy-ldy)/Dt); ldy=dy; } ly=b.yaw; lp=b.pitch; eerst=false;
        if(const double f=InTunnel(b.x,b.y,b.z)?shape::Below(b.x,b.y,b.z,Terrain(b.x,b.y)):Terrain(b.x,b.y);b.z<f+.1) vol+=Dt;
        if(!k.berg.trein.rijdt && t>10.) break;
    }
    const Kern& k=*g->tocht; std::printf("train: into the hall after %.0f s, before her nose after %.0f s; %.1f m/s at most, %.1f at least; %d notes, he touched %d; her eye %.0f m away, open %.1f; camera turns at most %.0f degrees a second, jerk %.0f; %.2f s in the rock\n",zaal,t,most,least,noten,k.berg.geraakt,bij,kijk,draai/hol::Rad,ruk/hol::Rad,vol);
    Must(k.berg.trein.halte==1 && t<130.,"it brings him to the hall"); Must(most<19.,"not too fast"); Must(least>3.5,"nor does it crawl"); Must(noten>60,"it plays its song"); Must(k.berg.geraakt>6,"he can touch the crystals"); Must(kijk>.9 && bij<14.,"she looks at him"); Must(draai<1.4,"the picture turns calmly"); Must(vol<.05,"the lens stays out of the rock"); Must(k.gedaan&1u,"that counts"); Must(snag<22.,"no leaps");
    Run(*g,.6); Control c; c.go=1.; g->Step(c,Dt); Must(!g->tocht.Busy(),"one key and he walks off"); Free(*g,"off the train in the hall");
    // Sitting on, it brings him back to the door.
    auto h=World(); Put(*h,naast.x,naast.y,hol::VoorZ+.1); Run(*h,.6); Press(*h); t=0.; while(t<260. && h->tocht->berg.trein.rondes==0) { h->Step(Control(),Dt); t+=Dt; } std::printf("the whole round: %.0f s\n",t); Must(t<200.,"and back to the door"); Run(*h,.3); Press(*h); Free(*h,"off the train at the door");
    // Out of it on the way: high in the hall he floats down, in the tunnel he stands beside it.
    for(double s:{120.,300.,470.,560.,700.,900.,1100.}) { auto e=World(); Put(*e,naast.x,naast.y,hol::VoorZ+.1); Run(*e,.6); Press(*e); e->tocht->berg.trein.s=s; e->tocht->berg.trein.rijdt=true; e->tocht->berg.trein.v=8.; if(s>hol::Rails().hal) e->tocht->berg.trein.halte=1; Run(*e,.7); Press(*e); double u=0.; while(u<40. && (e->airborne && !hol::InLava(e->Player().x,e->Player().y))) { e->Step(Control(),Dt); u+=Dt; } Free(*e,"out at "+std::to_string(int(s))+" m"); }
    // Empty it comes to whoever waits at the other halt.
    auto w=World(); const Punt hal=Berg::Op(hol::Rails().hal); Put(*w,hal.at.x+hal.ahead.y*3.,hal.at.y-hal.ahead.x*3.,hol::Vloer0+.3); t=0.; while(t<160. && !(w->tocht->berg.trein.halte==1 && !w->tocht->berg.trein.rijdt)) { w->Step(Control(),Dt); t+=Dt; } std::printf("called to the hall, it is there after %.0f s\n",t); Must(t<100.,"it comes when somebody waits");
}

void Stone()
{
    for(int how=0;how<3;how++) {
        auto g=World(); Put(*g,hol::Cx+how*1.2,hol::Cy-how*.8,hol::SchijfZ+.8,.4); Run(*g,.6); Press(*g); Must(g->tocht->berg.nies>0.,"she begins to sneeze"); double t=0.,high=0.,v=0.; Control n; TochtBeeld b; bool eerst=true; double draai=0.,ly=0.; double rots=0.,bad=0.;
        while(t<40.) { n.steer=how==1 && g->tocht->on==Rit::Lift?1.:0.; g->Step(n,Dt); t+=Dt; const Kern& k=*g->tocht; high=std::max(high,g->Player().z); if(k.on==Rit::Lift) { v=std::max(v,k.berg.liftV); b.Step(*g,k,0.,0.,Dt,eerst); if(!eerst) draai=std::max(draai,std::abs(Rond(b.yaw-ly))/Dt); ly=b.yaw; eerst=false; const double r=std::hypot(b.x-hol::Cx,b.y-hol::Cy); if(b.z<hol::KraterZ && b.z>hol::Vloer0+hol::Hoog0 && r>hol::PijpR-.3) bad+=Dt; if(b.z>hol::KraterZ+2. && b.z<Terrain(b.x,b.y)+.3) rots+=Dt; } if(t>4. && (k.on==Rit::Geen || k.on==Rit::Vlieg)) break; }
        std::printf("stone %d: %.1f s, %.0f m/s, up to %.0f m; picture turns %.0f degrees a second, %.2f s outside the chimney, %.2f s in the rock\n",how,t,v,high,draai/hol::Rad,bad,rots); Must(high>370. && high<480.,"high above the rim"); Must(t<17.,"without waiting long"); Must(g->tocht->on==Rit::Vlieg && g->tocht->lucht.doek==Doek::Pak,"then he has wings"); Must(bad<.05 && rots<.05,"the lens finds its way too"); Must(g->tocht->gedaan&2u,"that counts");
        Control c; c.go=1.; c.viewYaw=how*2.; t=0.; while(t<600. && (g->airborne || g->tocht.Busy())) { g->Step(c,Dt); t+=Dt; } Run(*g,1.); std::printf("  down after %.0f s at (%.0f,%.0f,%.0f)\n",t,g->Player().x,g->Player().y,g->Player().z); Must(t<560.,"and he lands");
        t=0.; while(g->tocht->berg.steenZ>0. && t<60.) { Put(*g,hol::Cx+30.,hol::Cy,hol::Lava0+.1); g->Step(Control(),Dt); t+=Dt; } std::printf("  the stone is back %.0f s later\n",t); Must(t<45.,"the stone comes back");
    }
}

void Crater()
{
    // Up in the crater: over the springy lava to the little cone, up its side, hop in: he floats down the whole chimney and stands on the stone.
    for(int k=0;k<4;k++) {
        auto g=World(); const Plat q=hol::Pool(40.,k*90.*hol::Rad); Put(*g,q.x,q.y,hol::KraterZ+3.); g->airborne=true; double t=0.; TochtBeeld b; bool eerst=true; double draai=0.,ly=0.,bad=0.,snel=0.,daal=0.;
        while(t<40. && g->tocht->on!=Rit::Daal) { const Pose& p=g->Player(); Control c; c.go=1.; c.viewYaw=std::atan2(hol::Cy-p.y,hol::Cx-p.x); g->Step(c,Dt); t+=Dt; }
        if(g->tocht->on!=Rit::Daal) { const Pose& p=g->Player(); std::printf("  crater %d: he stays at (%.1f,%.1f,%.1f)\n",k,p.x-hol::Cx,p.y-hol::Cy,p.z); Must(false,"he gets into the chimney"); continue; }
        while(daal<60. && g->tocht->on==Rit::Daal) { Control c; if(k==1) c.steer=1.; if(k==2 && daal<1.) c.use=true; g->Step(c,Dt); daal+=Dt; const Kern& n=*g->tocht; if(n.on!=Rit::Daal) break; snel=std::max(snel,-n.berg.liftV); b.Step(*g,n,0.,0.,Dt,eerst); if(!eerst) draai=std::max(draai,std::abs(Rond(b.yaw-ly))/Dt); ly=b.yaw; eerst=false; const double r=std::hypot(b.x-hol::Cx,b.y-hol::Cy); if(b.z<hol::KraterZ-2. && b.z>hol::Vloer0+hol::Hoog0 && r>hol::PijpR-.2) bad+=Dt; }
        const Pose& p=g->Player(); std::printf("crater %d: in the chimney after %.0f s, down in %.0f s, %.0f m/s at most, on the stone at %.1f m; picture turns %.0f degrees a second, %.2f s outside the chimney\n",k,t,daal,snel,p.z,draai/hol::Rad,bad);
        Must(daal<30.,"it does not take long"); Must(std::abs(p.z-hol::SchijfZ-.55)<.4 && std::hypot(p.x-hol::Cx,p.y-hol::Cy)<hol::SchijfR,"softly on the stone"); Must(bad<.05 && draai<1.4,"the picture is calm"); Must(g->tocht->gedaan&16u,"that counts"); Free(*g,"down the chimney");
    }
}

void Warm()
{
    // Lava throws him up, again and again, and he always gets out.
    int stuck=0; double worst=0.; for(int k=0;k<24;k++) { auto g=World(); const Plat q=Bij(k*15.,18.+(k%5)*6.); Put(*g,q.x,q.y,hol::Lava0+3.); g->airborne=true; double t=0.,high=0.; const Plat uit=Bij(k*15.,hol::Oever(k*15.*hol::Rad)+4.); while(t<60.) { const Pose& p=g->Player(); Control c; c.go=1.; c.viewYaw=std::atan2(uit.y-p.y,uit.x-p.x); g->Step(c,Dt); t+=Dt; high=std::max(high,p.z); if(!hol::InLava(p.x,p.y) && !g->airborne) break; } worst=std::max(worst,t); if(t>=59.) { ++stuck; const Pose& p=g->Player(); std::printf("  not out of the lava at %d degrees: (%.1f,%.1f,%.2f)\n",k*15,p.x-hol::Cx,p.y-hol::Cy,p.z); } }
    std::printf("lava: out within %.0f s from 24 places\n",worst); Must(!stuck,"he always gets out of the lava");
    // And without touching a key.
    worst=0.; for(int k=0;k<24;k++) { auto g=World(); const Plat q=Bij(k*15.,18.+(k%5)*6.); Put(*g,q.x,q.y,hol::Lava0+3.); g->airborne=true; double t=0.; while(t<60.) { g->Step({},Dt); t+=Dt; const Pose& p=g->Player(); if(!hol::InLava(p.x,p.y) && !g->airborne) break; } worst=std::max(worst,t); if(t>25.) { const Pose& p=g->Player(); std::printf("  hands off, still in the lava at (%.1f,%.1f,%.1f) from place %d\n",p.x,p.y,p.z,k); } }
    std::printf("lava, hands off: ashore within %.0f s from 24 places\n",worst); Must(worst<25.,"the lava brings him ashore by itself");
}

void Granny()
{
    auto g=World(); const V n=Berg::Neus(); const Plat q=Bij(253.3,61.); Put(*g,q.x,q.y,hol::Vloer0+.2,Pi_*.5); Run(*g,.8); std::printf("he stands %.1f m from her nose\n",std::hypot(g->Player().x-n.x,g->Player().y-n.y)); Must(g->tocht->Wat(*g)==Aanbod::Aaien,"E strokes her");
    for(int i=0;i<3;i++) { Press(*g); Run(*g,i<2?1.:.1); } Must(g->tocht->berg.aaien==3 && g->airborne,"the third time she blows him away"); Must(g->tocht->berg.oog>.5,"and she looks"); double t=0.; while(g->airborne && t<9.) { g->Step(Control(),Dt); t+=Dt; } std::printf("blown %.0f m in %.1f s\n",Off(*g,q.x,q.y),t); Must(Off(*g,q.x,q.y)>9.,"through the air"); Free(*g,"blown away");
    // Up her tail and along her back.
    const double h0=hol::DraakHoek(163.); const Plat a=hol::Pool(hol::DraakR,h0); Put(*g,a.x,a.y,hol::Vloer0+.3); Run(*g,.3); double top=0.; for(double u=158.;u>40.;u-=6.) { const Plat p=hol::Pool(hol::DraakR,hol::DraakHoek(u)); if(Walk(*g,p.x,p.y,1.8,12.)<0.) { std::printf("  stops at %.0f m from her nose, z %.1f\n",u,g->Player().z); break; } top=std::max(top,g->Player().z); } std::printf("over her back he gets %.1f m high\n",top-hol::Vloer0); Must(top>hol::Vloer0+8.5,"her tail is a way up");
    // The eye finds him, and falls shut again.
    Run(*g,14.); Must(g->tocht->berg.oog<.1,"she sleeps on");
}

void Tune()
{
    auto g=World(); int notes=0,echo=0,seen=g->tocht->events; const auto Tel=[&] { for(;seen<g->tocht->events;seen++) { const auto& e=g->tocht->ring[size_t(seen%96)]; notes+=e.what==Zeg::Toon; echo+=e.what==Zeg::Echo; } };
    const V a=Berg::Klok(0); Put(*g,a.x+4.,a.y+3.,hol::Vloer0+.3); Run(*g,.4); for(int i=0;i<Berg::Klokken;i++) { const V q=Berg::Klok(i); double t=0.; while(t<9. && Off(*g,q.x,q.y)>1.6) { const Pose& p=g->Player(); Control c; c.go=1.; c.viewYaw=std::atan2(q.y-p.y,q.x-p.x)+(t>1.5?1.1*std::sin(t*2.2):0.); g->Step(c,Dt); t+=Dt; Tel(); } }
    for(double t=0.;t<14.;t+=Dt) { Put(*g,a.x+9.,a.y+7.,hol::Vloer0+.3); g->Step(Control(),Dt); Tel(); }
    std::printf("crystals: %d notes, the vault sang %d back\n",notes,echo); Must(notes>=8,"they ring when he touches them"); Must(echo>=6,"the vault answers"); Must(g->tocht->gedaan&4u,"that counts");
}

void Sparks()
{
    auto g=World(); const Plat q=Bij(150.,60.); Put(*g,q.x,q.y,hol::Vloer0+.3); Run(*g,3.); double t=0.; int volgt=0,plons=0,giechel=0,seen=g->tocht->events; double verst=-1.e9;
    while(t<60.) { Control c; c.go=std::fmod(t,9.)<5.?.7:0.; const double h=(150.-t*1.2)*hol::Rad; const Plat d=hol::Pool(hol::Oever(h)+6.,h); const Pose& p=g->Player(); c.viewYaw=std::atan2(d.y-p.y,d.x-p.x); if(std::fmod(t,5.)<Dt) c.jump=true; g->Step(c,Dt); t+=Dt; volgt=std::max(volgt,g->tocht->berg.achterHem); for(;seen<g->tocht->events;seen++) { const auto& e=g->tocht->ring[size_t(seen%96)]; plons+=e.what==Zeg::Plop; giechel+=e.what==Zeg::Giechel; }
        for(const auto& v:g->tocht->berg.vonk) { const double r=std::hypot(v.x-hol::Cx,v.y-hol::Cy); verst=std::max(verst,r-hol::Wand(std::atan2(v.y-hol::Cy,v.x-hol::Cx))); Must(std::isfinite(v.x+v.y+v.z) && v.z>hol::Lava0-1.,"a spark stays above the lava"); } }
    std::printf("sparks: %d in a row behind him, %d plops, %d giggles, never nearer to the wall than %.1f m\n",volgt,plons,giechel,-verst); Must(volgt>=3,"they follow him"); Must(plons>0,"they bathe"); Must(verst<-1.,"and stay in the hall");
}

// Two games with a line between them: words arrive late but in order, what is shown may get lost.
struct Samen
{
    std::unique_ptr<Game> g[2]={World(),World()}; Control c[2]; double now=50.,laat=.04,kwijt=.05; struct Brief { double at; int naar; bool toont; std::string bytes; double klok; }; std::deque<Brief> post; uint32_t dob=5; 
    double Kans() { dob=dob*1664525u+1013904223u; return double(dob>>8)/16777216.; }
    void Tick()
    {
        now+=Dt; for(int i=0;i<2;i++) { Words& s=g[i]->words; s.on=true; s.me=i; s.who=uint8_t(1u<<(1-i)); s.clock=now; auto& f=g[i]->company.all[size_t(1-i)]; const Pose& p=g[1-i]->Player(); f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; }
        while(!post.empty() && post.front().at<=now) { Brief& b=post.front(); Words& s=g[b.naar]->words; if(b.toont) s.Saw(Topic::Tocht,1-b.naar,b.klok,b.bytes); else s.Heard(Topic::Tocht,1-b.naar,b.bytes); post.pop_front(); }
        for(int i=0;i<2;i++) { g[i]->Step(c[i],Dt); c[i]=Control(); Words& s=g[i]->words; if((s.fresh>>int(Topic::Tocht)&1u) && Kans()>kwijt) post.push_back({now+laat,1-i,true,s.shows[size_t(Topic::Tocht)],s.clock}); s.fresh=0; for(const auto& w:s.out) if(w.topic==Topic::Tocht) post.push_back({now+laat,1-i,false,w.bytes,0.}); s.out.clear(); }
    }
    void Wait(double t) { for(double u=0.;u<t;u+=Dt) Tick(); }
};
void Two()
{
    for(double laat:{0.,.04,.12}) {
        Samen s; s.laat=laat; s.kwijt=laat>0.?.05:0.; const Plat a=hol::Voor(487.,-1.8),b=hol::Voor(487.3,-3.6); Put(*s.g[0],a.x,a.y,hol::VoorZ+.1); Put(*s.g[1],b.x,b.y,hol::VoorZ+.1); s.Wait(1.);
        s.c[1].use=true; s.Tick(); s.Wait(2.5); Must(!s.g[1]->tocht->berg.trein.rijdt,"it waits for a friend"); s.c[0].use=true; s.Tick(); s.Wait(1.); Must(s.g[0]->tocht->on==Rit::Trein && s.g[1]->tocht->on==Rit::Trein,"both sit"); { const Pose &p=s.g[0]->Player(),&q=s.g[1]->Player(); Must(std::hypot(p.x-q.x,p.y-q.y)>.5,"beside or behind each other"); }
        double off=0.,t=0.; while(t<150.) { s.Tick(); t+=Dt; const auto &x=s.g[0]->tocht->berg.trein,&y=s.g[1]->tocht->berg.trein; if(x.rijdt && y.rijdt && t>14.) { double d=std::abs(x.s-y.s); d=std::min(d,Berg::Lang()-d); off=std::max(off,d); } if(t>30. && !x.rijdt && !y.rijdt) break; }
        std::printf("two in the train with %.0f ms: %.0f s, at most %.2f m apart; halts %d and %d\n",laat*1000.,t,off,s.g[0]->tocht->berg.trein.halte,s.g[1]->tocht->berg.trein.halte); Must(off<1.6,"the same train for both"); Must(s.g[0]->tocht->berg.trein.halte==1 && s.g[1]->tocht->berg.trein.halte==1,"both are there");
        // Both on the stone: one of them wakes the sneeze, both go up.
        for(int i=0;i<2;i++) { s.g[i]->tocht.Off(); Put(*s.g[i],hol::Cx-1.+2.*i,hol::Cy,hol::SchijfZ+.8); } s.Wait(1.); s.c[1].use=true; s.Tick(); double hoog[2]={0.,0.},gap=0.; for(t=0.;t<16.;t+=Dt) { s.Tick(); for(int i=0;i<2;i++) hoog[i]=std::max(hoog[i],s.g[i]->Player().z); if(s.g[0]->tocht->on==Rit::Lift && s.g[1]->tocht->on==Rit::Lift) gap=std::max(gap,std::abs(s.g[0]->Player().z-s.g[1]->Player().z)); }
        std::printf("  two on the stone: %.0f and %.0f m high, at most %.1f m apart\n",hoog[0],hoog[1],gap); Must(std::min(hoog[0],hoog[1])>370.,"both go up"); Must(gap<9.,"together");
        // A tune of one rings for the other, and her breath is the same.
        for(auto& q:s.g) q->tocht.Off();
        Put(*s.g[0],Berg::Klok(3).x+1.2,Berg::Klok(3).y,hol::Vloer0+.3); Put(*s.g[1],Berg::Klok(3).x+7.,Berg::Klok(3).y+4.,hol::Vloer0+.3); s.Wait(.6); Must(s.g[1]->tocht->berg.klokGloed[3]>.2f,"he hears what the other plays"); Must(std::abs(s.g[0]->tocht->berg.Adem()-s.g[1]->tocht->berg.Adem())<.01,"one breath");
    }
}

// A child that does whatever comes up: runs, jumps, presses E. Nowhere in the mountain may he end up stuck.
void Wild()
{
    int stuck=0; double farthest=0.; for(int seed=0;seed<8;seed++) {
        auto g=World(); const Plat q=Bij(130.+seed*41.,60.); Put(*g,q.x,q.y,hol::Vloer0+12.); g->airborne=true; g->tocht->dob=uint32_t(seed*77+5); uint32_t d=uint32_t(seed)*991u+3u; const auto K=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; };
        double yaw=0.,still=0.; Pose last=g->Player(); Control c; for(double t=0.;t<150.;t+=Dt) { if(K()<.012) yaw=K()*6.28; if(K()<.01) c.go=K()<.85?1.:0.; c.viewYaw=yaw; c.jump=K()<.012; c.use=K()<.006; c.steer=K()<.5?0.:K()*2.-1.; g->Step(c,Dt); const Pose& p=g->Player(); Must(std::isfinite(p.x+p.y+p.z),"numbers"); farthest=std::max(farthest,p.z); if(std::hypot(p.x-last.x,p.y-last.y)+std::abs(p.z-last.z)>1.) { last=p; still=0.; } else if(c.go>.5 && !g->Hauled()) still+=Dt; if(still>12.) { ++stuck; std::printf("  seed %d stands still at (%.1f,%.1f,%.1f), %.1f from the middle\n",seed,p.x-hol::Cx,p.y-hol::Cy,p.z,std::hypot(p.x-hol::Cx,p.y-hol::Cy)); break; }
            if(p.z<hol::Lava0-2. && std::hypot(p.x-hol::Cx,p.y-hol::Cy)<78.) { Must(false,"through the floor"); break; } }
    }
    std::printf("eight wild children, 150 s each: %d stuck, highest %.0f m\n",stuck,farthest); Must(!stuck,"nobody is stuck");
}

void Cost()
{
    auto g=World(); const auto Time=[&](double x,double y,double z) { Put(*g,x,y,z); Run(*g,.3); const auto a=std::chrono::steady_clock::now(); for(int i=0;i<4000;i++) g->tocht.Step(*g,Control(),1./120.); return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count()/4000.; };
    const double far=Time(2000.,300.,20.),near=Time(hol::Cx+58.,hol::Cy,hol::Vloer0+.2); const auto a=std::chrono::steady_clock::now(); double sum=0.; for(int i=0;i<200000;i++) sum+=g->tocht.Floor(-900.+(i%400),-400.+(i%300),30.,0.)+double(g->tocht.Solid(-900.+(i%400),-400.+(i%300),30.,.4,1.6)); const double els=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count()/2.e5;
    std::printf("a step costs %.2f microseconds far away, %.1f in the hall; floor and wall elsewhere %.3f (%.0f)\n",far,near,els,sum*0.); Must(far<8. && near<120. && els<.3,"cheap enough");
}
}
int main(int n,char** a)
{
    namespace Deur=island::tocht::open; if(n>1 && !std::strcmp(a[n-1],"open")) { Deur::Trein=Deur::Zeekanon=Deur::Schat=Deur::Rotstouw=true; n--; }      // `Tocht train open`: also through doors that are still shut in the game
    const auto dicht=[](bool op,const char* wat) { if(!op) std::printf("SHUT, not tested: %s\n",wat); return !op; };
    const auto on=[&](const char* s) { if(n<2) return true; for(int i=1;i<n;i++) if(!std::strcmp(a[i],s)) return true; return false; };
    if(on("shape")) Shape();
    if(on("foot")) OnFoot();
    if(on("train") && !dicht(Deur::Trein,"the mine train")) Ride();
    if(on("stone")) Stone();
    if(on("crater")) Crater();
    if(on("lava")) Warm();
    if(on("granny")) Granny();
    if(on("tune")) Tune();
    if(on("sparks")) Sparks();
    if(on("two") && !dicht(Deur::Trein,"the mine train for two")) Two();
    if(on("wild")) Wild();
    if(on("cost")) Cost();
    std::printf(poor?"%d faults\n":"adventure: ALL PASS\n",poor); return poor?1:0;
}
