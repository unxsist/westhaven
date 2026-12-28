// The long journey (IslandTochtReis.h): snowball, raft, cannons, wings with geese, climbing trees, the sunken city, the jellyfish and the great bird. Everything he
// begins ends softly at the beginning of the next; the picture stays calm; two children see the same; a robot goes the whole ring without a map.
#include "IslandSim.h"
#include "IslandTochtKern.h"
#include "IslandTochtSpeler.h"
#include "IslandView.h"
#include "IslandZuidHart.h"
#include "IslandShape.h"
#include "WijkMuren.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <string>
using namespace island;
using namespace island::tocht;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Dt=1./60.;
bool Gemeten=false;      // with the walls the game measures at the end
bool Kaal=false;         // those walls exactly as a game of this very code wrote them down (tmp/World.txt): nothing may have to go out any more
void Muren(Game& g);
std::unique_ptr<Game> World() { auto g=std::make_unique<Game>(); if(Gemeten) Muren(*g); return g; }
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=g.chute=g.skydive=g.swim=false; }
void Run(Game& g,double seconds,Control c={}) { for(double t=0.;t<seconds;t+=Dt) g.Step(c,Dt); }
void Press(Game& g) { Control c; c.use=true; g.Step(c,Dt); c.use=false; g.Step(c,Dt); }
double Off(const Game& g,double x,double y) { const Pose& p=g.Player(); return std::hypot(p.x-x,p.y-y); }
void Free(const Game& from,const std::string& what,double wacht=4.)
{
    auto g=std::make_unique<Game>(from); Run(*g,wacht); const Pose p=g->Player(); Must(!g->tocht.Busy(),what+": on his own feet"); Must(!g->airborne || g->chute || g->skydive,what+": stands or floats");
    double best=0.; for(int k=0;k<8;k++) { auto q=std::make_unique<Game>(*g); Control c; c.go=1.; c.viewYaw=k*Pi_/4.; Run(*q,1.6,c); best=std::max(best,Off(*q,p.x,p.y)); } Must(best>2.,what+": can go on ("+std::to_string(best)+" m)");
}
// The walls the game itself measures round what is drawn, everywhere he walks on the ring (Tests/World.txt, the last dump).
struct Rij { char kind; float x,y,z,yaw,size,deep; int skin; };
const Rij Rijen[]={
#include "IslandZuidWanden.inl"
};
void Muren(Game& g)
{
    static const std::vector<Block> all=[] {
        std::vector<Block> v; for(const auto& q:{std::array<double,4>{-2250.,-4300.,-1050.,-2650.},{330.,1800.,1080.,2540.},{2560.,2690.,2690.,2880.},{1770.,2160.,1890.,2490.}}) { auto w=wijkmuren::Read(q[0],q[1],q[2],q[3],true,Kaal?"tmp/World.txt":"Tests/World.txt"); v.insert(v.end(),w.begin(),w.end()); }      // also the walls the builders of the land make themselves: this game does not have them
        if(Kaal) Must(v.size()>1000,"there is a dump of this very game to go by"); const auto gegeven=v;
        // The dump is older than the code: the walls of a cliff that does not stand there any more (it was in the way of the ball or the raft) go out with it.
        const size_t eerst=v.size(); int weg=0; for(const Rij& r:Rijen) { if(r.x<-2250.f || r.x>-1050.f || r.y<-4300.f || r.y>-2650.f) continue; bool staat=false; for(const auto& c:zuid::Cliffs()) staat|=std::abs(c.x-r.x)<.1 && std::abs(c.y-r.y)<.1 && std::abs(c.z-r.z)<.1; if(staat) continue; ++weg;
            std::printf("  the cliff at (%.1f,%.1f,%.1f) stands there no more\n",r.x,r.y,r.z); std::erase_if(v,[&](const Block& w) { return w.stays && std::abs(std::remainder(w.turn.angle-r.yaw,Pi_*.5))<.004 && std::hypot(w.x-r.x,w.y-r.y)<60. && w.top>r.z-8. && w.low<r.z+80.; }); }
        // The same for the fence of poles and ropes on the summit: the builder (IslandDorpPlek.inl) leaves out the pole on his way, and the ropes that hang on it. All the rest stays.
        { int hek=0; std::erase_if(v,[&](const Block& w) { if(std::hypot(w.x-SummitX,w.y-SummitY)>90.) return false; const bool paal=std::abs(w.halfX-.15)<.003 && std::abs(w.halfY-.15)<.003,touw=w.firm && w.halfY<.06 && std::abs(w.halfX-3.2)<.1; if(!paal && !touw) return false;
            const double ux=w.turn.c*w.halfX,uy=w.turn.s*w.halfX; if(paal?!NaarBal(w.x,w.y):!NaarBal(w.x-ux,w.y-uy) && !NaarBal(w.x+ux,w.y+uy)) return false;
            ++hek; std::printf("  fence open at (%.1f,%.1f) half %.2f\n",w.x,w.y,w.halfX); return true; }); std::printf("%d pieces of fence on the summit gone\n",hek); Must(Kaal?hek==0:hek>=2 && hek<=5,Kaal?"the fence in the game is open on his way":"only the pole on his way, and its ropes"); }
        std::printf("%zu measured walls along the ring, %zu of %d cliffs gone\n",v.size(),eerst-v.size(),weg); if(Kaal) Must(v.size()==eerst,"no wall is left of a cliff that is not there");
        { const auto oud=v; island::tocht::Boven(v); int n=0; for(size_t i=0;i<v.size();i++) n+=v[i].low!=oud[i].low; std::printf("%d walls of the mountain ran down through the hall or the tunnels\n",n); if(Kaal) Must(n==0,"no wall of the mountain hangs down into the hall in the game"); } return Kaal?gegeven:v; }();
    g.walls.insert(g.walls.end(),all.begin(),all.end());
}
// The picture of a ride: how fast it turns, how it jerks, and whether the lens gets into the ground.
// Is the lens inside something that is drawn and does not go out of the picture by itself?
bool InRots(const Game& g,const TochtBeeld& b) { bool in=false; g.crash.Walls(g.walls).Near(b.x,b.y,.1,[&](int i) { const Block& w=g.walls[size_t(i)]; in|=!sight::Small(w) && !sight::Post(w) && sight::Within(w,{b.x,b.y,b.z},0.); }); return in; }
struct Lens
{
    TochtBeeld b; bool eerst=true; double draai=0.,ruk=0.,vol=0.,rots=0.,sprong=0.,ly=0.,lp=0.,ld=0.,t=0.; V was;
    void Kijk(const Game& g) { b.Step(g,*g.tocht,0.,0.,Dt,eerst); const double d=std::hypot(Rond(b.yaw-ly),b.pitch-lp)/Dt; if(!eerst) { draai=std::max(draai,d); if(t>.4) ruk=std::max(ruk,std::abs(d-ld)/Dt); } ld=d; ly=b.yaw; lp=b.pitch; const V nu{b.x,b.y,b.z}; if(!eerst) sprong=std::max(sprong,Weg(nu,was)/Dt); was=nu; eerst=false; t+=Dt; const double f=InTunnel(b.x,b.y,b.z)?shape::Below(b.x,b.y,b.z,Terrain(b.x,b.y)):Terrain(b.x,b.y); if(b.z<f+.05) vol+=Dt; if(InRots(g,b)) { rots+=Dt; if(rots<.3) std::printf("  lens in a wall at (%.0f,%.0f,%.0f), ride %d\n",b.x,b.y,b.z,int(g.tocht->on)); } }
    void Zeg(const char* wat) const { std::printf("  picture %s: %.0f degrees a second at most, jerk %.0f, moves %.0f m/s, %.2f s in the ground, %.2f s in a wall\n",wat,draai/hol::Rad,ruk/hol::Rad,sprong,vol,rots); Must(rots<.7,std::string(wat)+": the lens stays out of the rock"); }
};
void Raft()
{
    const auto& R=Vlot::Rivier(); std::printf("river: %.0f m, sea from %.0f, %zu rocks, %zu whirlpools; jetty (%.1f,%.1f,%.1f)\n",R.loop.lang,R.zee,Vlot::Stenen().size(),Vlot::Kolken().size(),Vlot::Steiger().x,Vlot::Steiger().y,Vlot::Steiger().z);
    double bocht=0.,smal=99.; for(size_t i=8;i+8<R.loop.koers.size();i++) { bocht=std::max(bocht,std::abs(Rond(R.loop.koers[i+4]-R.loop.koers[i-4]))); smal=std::min(smal,Vlot::Ruimte(double(i))); } std::printf("  sharpest turn %.0f degrees in 8 m, room beside the raft %.1f m at least\n",bocht/hol::Rad,smal); Must(R.loop.lang>800.,"the wildest river"); Must(!Vlot::Kolken().empty(),"a whirlpool");
    for(int hoe=0;hoe<3;hoe++) {
        auto g=World(); const V j=Vlot::Steiger(); Put(*g,j.x,j.y,j.z+.1); Run(*g,.5); Must(!g->Swimming(),"he stands on the jetty"); Must(g->tocht->Wat(*g)==Aanbod::Vlot,"E gets him onto the raft"); Press(*g); Must(g->tocht->on==Rit::Vlot,"he sits on the raft"); double t=0.,most=0.,lucht=0.,langst=0.,zweef=0.; int plons=0,bonk=0,lach=0,kolk=0,seen=g->tocht->events; Lens l; Control c;
        while(t<260. && g->tocht->on==Rit::Vlot) { c={}; if(hoe==1) { c.steer=std::sin(t*.9)>0.?1.:-1.; c.go=1.; } if(hoe==2) c.steer=std::fmod(t,7.)<3.5?1.:-1.; g->Step(c,Dt); t+=Dt; const Kern& k=*g->tocht; if(k.on!=Rit::Vlot) break; most=std::max(most,k.vlot.v); if(k.vlot.lucht) { lucht+=Dt; zweef+=Dt; langst=std::max(langst,zweef); } else zweef=0.; l.Kijk(*g); for(;seen<k.events;seen++) { const auto& e=k.ring[size_t(seen%96)]; plons+=e.what==Zeg::Plons; bonk+=e.what==Zeg::Bonk; lach+=e.what==Zeg::Lach; kolk+=e.what==Zeg::Kolk; } }
        const Pose& p=g->Player(); std::printf("raft %d: %.0f s, %.1f m/s at most, flies %.1f s (longest %.1f), %d splashes, %d bumps, %d whirlpools, %d laughs; off at (%.0f,%.0f,%.1f)\n",hoe,t,most,lucht,langst,plons,bonk,kolk,lach,p.x,p.y,p.z); l.Zeg("raft");
        Must(t<200. && t>60.,"a ride of one to three minutes"); Must(most<14.5,"not too fast"); Must(langst>.4 && langst<4.5,"it flies off a fall"); Must(kolk>=1 && plons>8 && lach>1,"wild and funny"); Must(l.draai<1.9 && l.vol<.05,"the picture is calm"); Must(g->tocht->gedaan&32u,"that counts"); Free(*g,"off the raft"); Must(Off(*g,Kanon::Van(0).at.x,Kanon::Van(0).at.y)<40.,"the cannon stands where it ends");
    }
    for(double s:{60.,300.,600.}) { auto g=World(); const V j=Vlot::Steiger(); Put(*g,j.x,j.y,j.z+.1); Run(*g,.4); Press(*g); g->tocht->vlot.vertrek=0.; g->tocht->vlot.s=s; g->tocht->vlot.z=Vlot::Rivier().loop.Op(s).at.z+.2; Run(*g,1.); Press(*g); Must(!g->tocht.Busy(),"E gets him off"); Free(*g,"off halfway at "+std::to_string(int(s))); }
}
void Ball()
{
    const Baan& b=Bal::Pad(); double steil=0.,op=0.; for(double s=10.;s<b.lang;s+=5.) { const double d=(b.Op(s-5.).at.z-b.Op(s).at.z)/5.; steil=std::max(steil,d); op=std::max(op,-d); } std::printf("slope: %.0f m long, from %.0f to %.0f m, steepest %.2f, up again %.2f, %zu snowmen\n",b.lang,b.p.front().z,b.p.back().z,steil,op,Bal::Poppen().size());
    for(int hoe=0;hoe<4;hoe++) {
        auto g=World(); const V a=Bal::Start(); Put(*g,a.x+1.,a.y+1.,a.z+.2); Run(*g,.5); Must(g->tocht->Wat(*g)==Aanbod::Bal,"E gets him into the snowball"); Press(*g); double t=0.,most=0.,ver=0.; int bons=0,seen=g->tocht->events; Lens l; double r=0.;
        while(t<150. && g->tocht->on==Rit::Bal) { Control c; if(hoe==1) c.steer=1.; if(hoe==2) c.steer=-1.; if(hoe==3) c.steer=std::sin(t*1.7)>0.?1.:-1.; g->Step(c,Dt); t+=Dt; const Kern& k=*g->tocht; if(k.on!=Rit::Bal) break; most=std::max(most,std::sqrt(k.bal.vx*k.bal.vx+k.bal.vy*k.bal.vy)); r=k.bal.r; const Punt q=b.Op(k.bal.s); ver=std::max(ver,std::hypot(q.at.x-k.bal.x,q.at.y-k.bal.y)); l.Kijk(*g); for(;seen<k.events;seen++) bons+=k.ring[size_t(seen%96)].what==Zeg::Bons; }
        const Pose& p=g->Player(); std::printf("snowball %d: %.0f s, %.0f m/s at most, %.1f m thick, %d snowmen along, %d bounces, at most %.0f m off the way; out at (%.0f,%.0f,%.0f)\n",hoe,t,most,2.*r,g->tocht->bal.hoeden,bons,ver,p.x,p.y,p.z); l.Zeg("ball");
        Must(t<120. && t>30.,"half a minute to two minutes"); Must(r>2.2,"it grows"); Must(ver<30.,"it finds the way"); Must(l.draai<2. && l.vol<.05,"the picture is calm"); Must(Off(*g,Vlot::Steiger().x,Vlot::Steiger().y)<45.,"the raft lies where it ends"); Free(*g,"out of the snowball"); }
}
void Wings()
{
    for(int nr=0;nr<Lucht::Routes;nr++) { const Baan& r=Lucht::Route(nr); double laag=1.e9,ls=0.; for(double s=80.;s<r.lang-90.;s+=5.) { const Punt q=r.Op(s); const double e=q.at.z-std::max(0.,Terrain(q.at.x,q.at.y)); if(e<laag) { laag=e; ls=s; } } std::printf("route %d: %.0f m, from %.0f to %.0f m high, %.0f m above the land at least (at %.0f)\n",nr,r.lang,r.p.front().z,r.p.back().z,laag,ls); Must(laag>8.,"above everything"); }
    for(int d=0;d<2;d++) for(int hoe=0;hoe<3;hoe++) {
        // Hands off; following the geese; going his own way.
        auto g=World(); const V a=Lucht::Start(d); Put(*g,a.x,a.y,a.z+.1); Run(*g,.5); Must(g->tocht->Wat(*g)==(d?Aanbod::Scherm:Aanbod::Pak),"E gives him wings"); Press(*g); double t=0.,most=0.,hoogst=0.,gans=0.; Lens l; int n=0;
        while(t<900. && g->tocht->on==Rit::Vlieg) { Control c; const Kern& k=*g->tocht; if(hoe==1) { const auto& q=k.lucht.gans[0]; c.steer=std::clamp(Rond(std::atan2(q.y-k.lucht.y,q.x-k.lucht.x)-k.lucht.koers)*2.,-1.,1.); } if(hoe==2) { c.steer=std::sin(t*.13)>.3?1.:std::sin(t*.13)<-.3?-1.:0.; c.go=std::fmod(t,31.)<4.?1.:0.; } g->Step(c,Dt); t+=Dt; if(k.on!=Rit::Vlieg) break; most=std::max(most,k.lucht.v); hoogst=std::max(hoogst,k.lucht.z); gans+=std::hypot(k.lucht.gans[0].x-k.lucht.x,k.lucht.gans[0].y-k.lucht.y); n++; l.Kijk(*g); Must(std::isfinite(k.lucht.z),"numbers"); }
        const Pose& p=g->Player(); std::printf("%s %d: %.0f s, %.0f m/s at most, geese %.0f m ahead; down at (%.0f,%.0f,%.1f), %.0f m from the volcano door\n",d?"paraglider":"wing suit",hoe,t,most,gans/std::max(1,n),p.x,p.y,p.z,std::hypot(p.x-344.,p.y-1838.)); l.Zeg("air");
        Must(t<890.,"he comes down"); if(hoe<2) Must(std::hypot(p.x-344.,p.y-1838.)<90.,"the geese bring him to the door of the volcano"); Must(l.draai<1.9 && l.vol<.05,"the picture is calm"); if(hoe==2) Run(*g,2.); Free(*g,"after flying"); }
}
void Shot()
{
    for(int i=0;i<Kanon::Stuks;i++) {
        if(i && !tocht::open::Zeekanon) { std::printf("SHUT, not tested: the cannon in the last tree\n"); continue; }
        auto g=World(); const auto& k0=Kanon::Van(i); double best=1.e9; V plek; for(int a=0;a<16;a++) { const double x=k0.at.x+std::cos(a*.3927)*2.5,y=k0.at.y+std::sin(a*.3927)*2.5,z=g->Floor(x,y,k0.at.z+.5); if(std::abs(z-k0.at.z)<best && !g->Obstructed(x,y,z,.4)) { best=std::abs(z-k0.at.z); plek={x,y,z}; } } Must(best<1.,"there is room beside the cannon"); Put(*g,plek.x,plek.y,plek.z+.1); Run(*g,.5); Must(g->tocht->Wat(*g)==Aanbod::Kanon,"E gets him into the cannon"); Press(*g); double t=0.,hoog=0.,laag=1.e9; Lens l;
        while(t<40. && g->tocht->on==Rit::Kogel) { g->Step(Control(),Dt); t+=Dt; const Pose& p=g->Player(); hoog=std::max(hoog,p.z); if(g->tocht->on==Rit::Kogel && g->tocht->kanon.los && g->tocht->kanon.tijd>Kanon::Lont+.6 && g->tocht->kanon.tijd<Kanon::Lont+Kanon::Duur(i)-.6) laag=std::min(laag,p.z-std::max(0.,Terrain(p.x,p.y))); l.Kijk(*g); }
        const Pose q=g->Player(); double na=0.; while(na<60. && g->airborne) { g->Step(Control(),Dt); na+=Dt; } Run(*g,1.); const Pose& p=g->Player(); std::printf("cannon %d: %.1f s, up to %.0f m, %.0f m above the land at least, out at (%.0f,%.0f,%.0f); down %.1f s later at (%.0f,%.0f,%.1f), %.0f m from its goal%s\n",i,t,hoog,laag,q.x,q.y,q.z,na,p.x,p.y,p.z,std::hypot(p.x-k0.doel.x,p.y-k0.doel.y),g->Swimming()?", swimming":""); l.Zeg("cannon");
        Must(t<16.,"short"); Must(laag>3.,"over everything"); Must(std::hypot(p.x-k0.doel.x,p.y-k0.doel.y)<30.,"where it aims"); Must(k0.soort?g->Swimming():std::abs(p.z-SummitTop)<30.,k0.soort?"in the water":"on the summit"); Must(l.draai<1.9 && l.vol<.05,"the picture is calm"); Free(*g,"after the shot"); }
}
void Trees()
{
    for(int i=0;i<Boom::Huizen;i++) { const auto& h=Boom::Van(i); std::printf("tree %d: floor %.1f m, ground %.1f; trunk to climb %.1f m\n",i,h.at.z,Terrain(h.at.x,h.at.y),Boom::Klimt(i).hoog); auto g=World(); Put(*g,h.at.x-2.6,h.at.y,h.at.z+.1); Run(*g,1.); Must(std::abs(g->Player().z-h.at.z)<.1 && !g->airborne,"the floor carries him"); int door=0; for(int a=0;a<24;a++) { auto q=std::make_unique<Game>(*g); Control c; c.go=1.; c.viewYaw=a*.2618; Run(*q,4.,c); door+=q->Player().z<h.at.z-1.; } std::printf("  walks off the floor in %d of 24 directions\n",door); Must(door<14,"the rail keeps him on it"); if(i==0 || i==2) { const auto& q=Boom::Hut_[i/2]; auto w=std::make_unique<Game>(*g); const double c=std::cos(q.hoek),s_=std::sin(q.hoek); Put(*w,h.at.x+c*2.0-s_*.0,h.at.y+s_*2.0,h.at.z+.1); Control d; d.go=1.; d.viewYaw=q.hoek; Run(*w,2.5,d); const double u=(w->Player().x-h.at.x)*c+(w->Player().y-h.at.y)*s_-q.ver; std::printf("  hut: stands %.2f m from its middle\n",u); Must(std::abs(u)<q.diep && u>0.,"in at the door, and stopped by the wall behind"); } double hoogst=-1.e9; for(int a=0;a<24;a++) hoogst=std::max(hoogst,Terrain(h.at.x+std::cos(a*.2618)*h.r,h.at.y+std::sin(a*.2618)*h.r)-h.at.z); std::printf("  the slope comes to %.1f m below its edge\n",-hoogst); Must(hoogst<-.3,"the floor lies free of the slope"); }
    for(int i=0;i<Boom::Touwen;i++) {
        if(i==1 && !tocht::open::Rotstouw) { std::printf("SHUT, not tested: the rope from the second to the third tree\n"); continue; }
        double vrij=1.e9; for(double t=.06;t<.95;t+=.02) { const V q=Boom::OpTouw(i,t); vrij=std::min(vrij,q.z-2.4-Terrain(q.x,q.y)); } auto g=World(); const V a=Boom::Lijn(i).van; Put(*g,a.x-.4,a.y,a.z-3.2); Run(*g,.5); Must(g->tocht->Wat(*g)==Aanbod::Touw,"E gets him onto the rope"); Press(*g); double t=0.,most=0.; Lens l; while(t<60. && g->tocht->on==Rit::Touw) { Control c; c.steer=std::sin(t*2.); g->Step(c,Dt); t+=Dt; most=std::max(most,g->tocht->boom.v); if(g->tocht->on==Rit::Touw) l.Kijk(*g); }
        Run(*g,.5); const Pose& p=g->Player(); std::printf("rope %d: %.0f m, %.0f m above the slope at least, %.0f s, %.0f m/s; stands at %.1f\n",i,Boom::Lang(i),vrij,t,most,p.z); l.Zeg("rope"); Must(vrij>1.,"free of the ground"); Must(t<40.,"quick"); Must(std::abs(p.z-Boom::Van(i+1).at.z)<.2,"and he stands in the next tree"); Must(l.draai<1.9 && l.vol<.05,"calm"); }
    // He comes running and shoots through the gap in the rail: then he has the rope, and pressing as well does not make him fall.
    for(int i=0;i<Boom::Touwen;i++) for(int hoe=0;hoe<3;hoe++) {
        if(i==1 && !tocht::open::Rotstouw) continue;
        auto g=World(); const V a=Boom::Lijn(i).van,b=Boom::Lijn(i).naar; const double w=std::atan2(b.y-a.y,b.x-a.x),zij=(hoe-1)*.6; Put(*g,a.x-std::cos(w)*1.6-std::sin(w)*zij,a.y-std::sin(w)*1.6+std::cos(w)*zij,a.z-3.2); Run(*g,.3); Control c; c.go=1.; c.boost=true; c.viewYaw=w; c.jump=hoe==2; double t=0.,laag=0.; while(t<4. && g->tocht->on!=Rit::Touw) { g->Step(c,Dt); t+=Dt; laag=std::min(laag,g->Player().z-Boom::Van(i).at.z); }
        Must(g->tocht->on==Rit::Touw,"running off at the rope he takes it"); Run(*g,.3); Press(*g); Must(g->tocht->on==Rit::Touw,"and pressing as well does not let go"); double u=0.; while(u<40. && g->tocht->on==Rit::Touw) { g->Step(Control(),Dt); u+=Dt; } Run(*g,.5); std::printf("running to rope %d: has it after %.1f s, %.1f m down at most, stands at %.1f\n",i,t,laag,g->Player().z); Must(std::abs(g->Player().z-Boom::Van(i+1).at.z)<.2,"and he stands in the next tree after running"); }
    for(int i=0;i<Boom::Stammen;i++) { const auto& s=Boom::Klimt(i); auto g=World(); Put(*g,s.voet.x+std::cos(s.yaw)*2.1,s.voet.y+std::sin(s.yaw)*2.1,s.voet.z+.1); Run(*g,.4); Must(g->tocht->Wat(*g)==Aanbod::Klimmen,"E takes hold of the trunk"); Press(*g); double t=0.; while(t<40. && g->tocht->on==Rit::Klim) { Control c; c.go=1.; c.steer=.3; g->Step(c,Dt); t+=Dt; } Run(*g,.5); std::printf("trunk %d: up in %.0f s, stands at %.1f\n",i,t,g->Player().z); Must(std::abs(g->Player().z-Boom::Van(i).at.z)<.2 && !g->tocht.Busy(),"through the hatch onto the floor"); Free(*g,"up the trunk",.5); }
    for(int hoe=0;hoe<3;hoe++) { auto g=World(); const auto& s=Boom::Zwaai(hoe%2); Put(*g,s.haak.x-std::cos(s.yaw)*1.2,s.haak.y-std::sin(s.yaw)*1.2,s.haak.z-7.2); Run(*g,.4); Must(g->tocht->Wat(*g)==Aanbod::Schommel,"E sits him on the swing"); Press(*g); double most=0.,t=0.; Lens l; while(t<14.) { Control c; if(hoe==1) c.go=1.; if(hoe==2) c.jump=std::fmod(t,1.1)<.1; g->Step(c,Dt); t+=Dt; most=std::max(most,std::abs(g->tocht->boom.hoek)); l.Kijk(*g); } while(g->tocht->boom.hoek<.2 || g->tocht->boom.vhoek<.2) { g->Step(Control(),Dt); t+=Dt; if(t>30.) break; } Press(*g); const Pose a=g->Player(); double na=0.; while(na<60. && g->airborne) { g->Step(Control(),Dt); na+=Dt; } Run(*g,1.); std::printf("swing %d: %.0f degrees at most; off it he flies %.0f m far in %.0f s to %.0f m%s\n",hoe,most/hol::Rad,Off(*g,a.x,a.y),na,g->Player().z,g->Swimming()?", swimming":""); l.Zeg("swing"); Must(most<1.6,"never over the top"); if(hoe) Must(most>.75,"high"); Must(l.draai<1.2,"calm"); Free(*g,"off the swing"); }
}
void Rock()
{
    // Cliffs all over the world: does he get up, and does he always come loose?
    int kan=0,boven=0,vast=0,probeer=0,wanden=0; double hoogst=0.,sum=0.,langst=0.; uint32_t d=9u; const auto K=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; };
    auto g=World();
    for(int n=0;n<9000 && kan<60 && probeer<160;n++) {
        // From anywhere on land straight uphill until the ground becomes a wall.
        double x=-5200.+K()*10400.,y=-4200.+K()*8000.,z=Terrain(x,y); if(z<.6) continue; double dx=1.,dy=0.; bool wand=false;
        for(int i=0;i<60 && !wand;i++) { const double gx=Terrain(x+.8,y)-Terrain(x-.8,y),gy=Terrain(x,y+.8)-Terrain(x,y-.8),l=std::hypot(gx,gy); if(l<1.e-3) break; dx=gx/l; dy=gy/l; if(Terrain(x+dx*1.1,y+dy*1.1)-z>1.8 && Terrain(x+dx*2.4,y+dy*2.4)-z>3.3) wand=true; else { x+=dx; y+=dy; z=Terrain(x,y); } }
        if(!wand || z<.4 || z-Terrain(x-dx*.8,y-dy*.8)>1.2 || shape::Kept(x,y)>.2) continue; const double a=std::atan2(dy,dx); ++wanden;
        g->tocht.Off(); g->chute=g->swim=false; Put(*g,x-dx*.8,y-dy*.8,Terrain(x-dx*.8,y-dy*.8)+.1); Run(*g,.4); if(g->airborne || g->Swimming()) continue; ++probeer; Control c; c.go=1.; c.viewYaw=a; double t=0.; while(t<3. && g->tocht->on!=Rit::Klim) { g->Step(c,Dt); t+=Dt; } if(g->tocht->on!=Rit::Klim) continue; ++kan; const double begin=g->Player().z; t=0.; double top=begin,stil=0.; Lens l; while(stil<12. && t<400. && g->tocht->on==Rit::Klim) { g->Step(c,Dt); t+=Dt; stil+=Dt; if(g->Player().z>top+.5) { top=g->Player().z; stil=0.; } if(g->tocht->on==Rit::Klim) l.Kijk(*g); } langst=std::max(langst,t); Run(*g,.4); const double op=g->Player().z-begin; hoogst=std::max(hoogst,op); sum+=op; if(g->tocht->on==Rit::Klim) { ++vast; std::printf("  hangs still at (%.1f,%.1f,%.1f)\n",g->Player().x,g->Player().y,g->Player().z); continue; } boven+=op>1.2; Must(l.vol<.4,"the lens stays out of the cliff ("+std::to_string(l.vol)+" s at "+std::to_string(x)+","+std::to_string(y)+")"); if(kan%6==0) Free(*g,"up a cliff",1.5);
    }
    std::printf("cliffs: %d found, %d tried, %d taken hold of, %d got up, %d hang still, highest %.0f m, %.1f m on average, longest %.0f s\n",wanden,probeer,kan,boven,vast,hoogst,sum/std::max(1,kan),langst); Must(kan>=20,"he can climb"); Must(boven>=kan*8/10,"and gets up"); Must(!vast,"nobody hangs still");
}
double Zwem(Game& g,V doel,double near,double most) { double t=0.; while(t<most) { const Pose& p=g.Player(); if(Weg({p.x,p.y,p.z},doel)<near || g.tocht.Busy()) return t; Control c; c.go=1.; c.boost=true; c.viewYaw=std::atan2(doel.y-p.y,doel.x-p.x); c.up=std::clamp((doel.z-p.z)*.8,-1.,1.); if(std::abs(c.up)<.25) c.up=0.; g.Step(c,Dt); t+=Dt; } return -1.; }
void Deep()
{
    const Baan& L=Diep::Licht(); double laag=1.e9; for(double s=0.;s<L.lang;s+=1.) { const V q=L.Op(s).at; laag=std::min(laag,q.z-Terrain(q.x,q.y)); if(Diep::Vast(q.x,q.y,q.z,.9,1.)) { Must(false,"the way of the fish goes through a house at ("+std::to_string(q.x)+","+std::to_string(q.y)+","+std::to_string(q.z)+")"); break; } } std::printf("the way of the lantern fish: %.0f m, %.1f m above the sea floor at least; gate at (%.0f,%.0f,%.1f)\n",L.lang,laag,Diep::Poort().x,Diep::Poort().y,Diep::Poort().z); Must(laag>1.,"above the floor");
    auto g=World(); Put(*g,1836.,2464.,-.9); Run(*g,1.5); Must(g->Swimming(),"he swims"); double t=0.,verst=0.; while(t<160. && g->tocht->on==Rit::Geen) { const auto& v=g->tocht->diep; const Pose& p=g->Player(); verst=std::max(verst,t>6.?Weg(v.vis,{p.x,p.y,p.z}):0.); Control c; const V doel=v.vis; c.go=1.; c.boost=true; c.viewYaw=std::atan2(doel.y-p.y,doel.x-p.x); c.up=std::clamp((doel.z-p.z)*.8,-1.,1.); if(std::abs(c.up)<.25) c.up=0.; g->Step(c,Dt); t+=Dt; }
    std::printf("after the fish to the gate in %.0f s; it was never further than %.0f m\n",t,verst); Must(g->tocht->on==Rit::Bel,"the bubble takes him"); Must(verst<24.,"the fish waits for him"); if(g->tocht->on!=Rit::Bel) { const Pose& p=g->Player(); std::printf("  he is at (%.1f,%.1f,%.1f), the fish at (%.1f,%.1f,%.1f), %.0f m along\n",p.x,p.y,p.z,g->tocht->diep.vis.x,g->tocht->diep.vis.y,g->tocht->diep.vis.z,g->tocht->diep.vs); return; }
    t=0.; Lens l; while(t<30. && g->tocht->on==Rit::Bel) { g->Step(Control(),Dt); t+=Dt; if(g->tocht->on==Rit::Bel) l.Kijk(*g); } l.Zeg("bubble"); Run(*g,1.); const Pose q=g->Player(); std::printf("in the hall after %.0f s, at %.1f m, %s\n",t,q.z,g->Swimming()?"SWIMMING":"dry"); Must(!g->Swimming() && !g->airborne && std::abs(q.z-hol::SchatVloer)<1.,"dry on the floor of the hall"); Free(*g,"in the treasure hall",.5);
    // Round the hall, over the gold, to the throne and the jellyfish.
    double hoog=-99.; const V heen[]={{Diep::Bergen[0].x,Diep::Bergen[0].y,0.},{Diep::Bergen[1].x,Diep::Bergen[1].y,0.},Diep::Troon()}; for(const V& w:heen) { t=0.; while(t<20. && Off(*g,w.x,w.y)>1.8) { const Pose& p=g->Player(); Control c; c.go=1.; c.viewYaw=std::atan2(w.y-p.y,w.x-p.x); g->Step(c,Dt); t+=Dt; hoog=std::max(hoog,p.z); } Must(t<20.,"he walks through the hall"); }
    std::printf("up the gold to %.1f m\n",hoog-hol::SchatVloer); Must(hoog>hol::SchatVloer+2.,"he climbs the gold"); Run(*g,.3); Must(g->tocht->Wat(*g)==Aanbod::Kist,"the chest offers itself"); Press(*g); Must(g->tocht->diep.schat==1,"and opens"); const V k=Diep::Kwal(); t=0.; while(t<20. && Off(*g,k.x,k.y)>2.6) { const Pose& p=g->Player(); Control c; c.go=1.; c.viewYaw=std::atan2(k.y-p.y,k.x-p.x); g->Step(c,Dt); t+=Dt; } Run(*g,.4); Must(g->tocht->Wat(*g)==Aanbod::Kwal,"the jellyfish offers itself"); Press(*g);
    t=0.; Lens m; while(t<60. && g->tocht->on==Rit::Kwal) { g->Step(Control(),Dt); t+=Dt; if(g->tocht->on==Rit::Kwal) m.Kijk(*g); } std::printf("jellyfish: %.0f s to %.0f m high\n",t,g->Player().z); m.Zeg("jellyfish"); Must(g->tocht->on==Rit::Vogel,"the great bird is there"); Must(m.draai<1.6,"calm");
    t=0.; Lens n; double snel=0.,laagst=1.e9; while(t<300. && g->tocht->on==Rit::Vogel) { Control c; c.steer=std::sin(t*.3); c.go=std::sin(t*.17)>.5?1.:0.; g->Step(c,Dt); t+=Dt; const auto& v=g->tocht->lucht; if(g->tocht->on==Rit::Vogel) { snel=std::max(snel,v.v); n.Kijk(*g); if(t>8. && Lucht::Route(2).lang-v.gs>90.) laagst=std::min(laagst,v.z-std::max(0.,Terrain(v.x,v.y))); } } Run(*g,2.); std::printf("the great bird: %.0f s, %.0f m/s, %.0f m above the land at least; sets him down at (%.0f,%.0f,%.0f)\n",t,snel,laagst,g->Player().x,g->Player().y,g->Player().z); n.Zeg("bird"); Must(std::abs(g->Player().z-SummitTop)<12. && Off(*g,SummitX,SummitY)<60.,"on the summit"); Must(n.draai<1.6 && n.vol<.05,"calm"); Free(*g,"off the bird");
}
// Slipped into the river beside the jetty or carried down the first falls: the raft comes to him wherever he lies, and he goes on. With the walls the game measures, and
// with a child who steers with keys (the way IslandFilmTest.cpp does it), not with a robot that walks dead straight.
void Splash()
{
    const V j=Vlot::Steiger(); const auto& R=Vlot::Rivier(); int nat=0,mee=0;
    for(double s=6.;s<240.;s+=9.) { auto g=World(); wijkmuren::Lay(*g,j.x-300.,j.y-160.,j.x+60.,j.y+60.); const Punt q=R.loop.Op(s); Put(*g,q.at.x,q.at.y,q.at.z+.4); Run(*g,2.5); if(!g->Swimming()) continue; ++nat;
        const Pose was=g->Player(); Must(g->tocht->Wat(*g)==Aanbod::Vlot,"raft: who drifts in the river at "+std::to_string(int(s))+" m can get on (at "+std::to_string(was.x)+","+std::to_string(was.y)+","+std::to_string(was.z)+")"); Press(*g); if(g->tocht->on!=Rit::Vlot) { Must(false,"raft: it takes him up"); continue; }
        ++mee; Run(*g,.3); const Pose& p=g->Player(); Must(std::hypot(p.x-was.x,p.y-was.y)<16. || std::hypot(was.x-j.x,was.y-j.y)<16.,"raft: it comes to him, he does not jump to it ("+std::to_string(std::hypot(p.x-was.x,p.y-was.y))+" m)"); const double begin=g->tocht->vlot.s; Run(*g,20.); Must(g->tocht->on!=Rit::Vlot || g->tocht->vlot.s>begin+40.,"raft: and it goes on from there"); }
    std::printf("in the river: %d places where he swims, from %d the raft takes him along\n",nat,mee); Must(nat>8,"raft: he swims in the river");
    int goed=0; for(int hoe=0;hoe<12;hoe++) {
        auto g=World(); wijkmuren::Lay(*g,j.x-300.,j.y-160.,j.x+60.,j.y+60.); const double x=-1426.+(hoe%4)*2.-hoe/4*3.,y=-3380.-hoe%4+hoe/4*2.; Put(*g,x,y,Terrain(x,y)+.1); Run(*g,.6); Ganger k; k.deel=Ganger::DVlot; double view=g->Player().yaw+hoe*.5,way=0.,ged=-1.,t=0.;
        while(t<45. && g->tocht->on==Rit::Geen) { Control c; k.Play(*g,c,Dt); const Pose& q=g->Player(); if(c.go>0.) { const double aim=c.viewYaw,off=Rond(aim-view); if(ged<0. || (std::abs(Rond(aim-q.yaw))>.3 && t-ged>.35)) { ged=t; way=std::round(off/(Pi_*.25))*Pi_*.25; } const double pace=c.go; c.go=pace*std::max(0.,std::cos(way)); c.brake=pace*std::max(0.,-std::cos(way)); c.steer=pace*std::sin(way); c.viewYaw=view; }
            g->Step(c,Dt); t+=Dt; view+=Rond(q.yaw-view)*(1.-std::exp(-1.6*Dt)); }
        if(g->tocht->on==Rit::Vlot) ++goed; else { const Pose& q=g->Player(); std::printf("  try %d: not on the raft, at (%.1f,%.1f,%.1f), swimming %d\n",hoe,q.x,q.y,q.z,g->Swimming()); } }
    std::printf("with keys from the snowball to the raft: %d of 12\n",goed); Must(goed==12,"raft: a child with keys always gets on it");
}
// The ledges the trees stand on: he can stand there, gets back up by himself, walks off the edge and floats, and climbs up from below; and nobody stays inside the stone.
void Ledge()
{
    for(int i=0;i<Boom::Huizen;i++) {
        const auto& q=Boom::Rots_(i); const double top=q.voet.z+Boom::RichelZ,cx=std::cos(q.koers),cy=std::sin(q.koers); std::printf("ledge %d: top %.1f, looks out at %.2f, land under its edge %.1f m lower\n",i,top,q.koers,top-Terrain(q.voet.x+cx*q.r,q.voet.y+cy*q.r));
        auto g=World(); Put(*g,q.voet.x+cx*(q.r-1.5),q.voet.y+cy*(q.r-1.5),top+3.); g->airborne=true; g->chute=true; Run(*g,4.); { const Pose& p=g->Player(); Must(std::abs(p.z-top)<.2 && !g->airborne,"ledge: he lands on it and stands (at "+std::to_string(p.z-top)+")"); }
        // Up the hill on both sides of the trunk, only pushing: he must come higher than the ledge.
        double best=-99.; for(int kant=0;kant<6;kant++) { auto h=std::make_unique<Game>(*g); const double w=q.koers+Pi_+(kant-2.5)*.45; for(double t=0.;t<25.;t+=Dt) { const Pose& p=h->Player(); Control c; c.go=1.; const double dx=p.x-q.voet.x,dy=p.y-q.voet.y,hoek=std::atan2(dy,dx),weg=Rond(w-hoek); c.viewYaw=std::abs(weg)>.35 && h->tocht->on==Rit::Geen && std::hypot(dx,dy)<q.r+1.?hoek+(weg>0.?1.45:-1.45)-(std::hypot(dx,dy)>3.6?(weg>0.?-.5:.5):0.):w; h->Step(c,Dt); best=std::max(best,h->Player().z-top); } }
        std::printf("  up the hill from it: %.1f m higher\n",best); Must(best>2.5,"ledge: he can climb on from it");
        { auto h=std::make_unique<Game>(*g); Control c; c.go=1.; c.viewYaw=q.koers; double t=0.; for(;t<40.;t+=Dt) { h->Step(c,Dt); if(t>2. && !h->airborne && h->tocht->on==Rit::Geen) break; } const Pose& p=h->Player(); std::printf("  over the edge: %.0f m lower after %.0f s, swimming %d\n",top-p.z,t,h->Swimming()); Free(*h,"off the ledge"); }
        // From below: along the cliff under it.
        double hoogst=-99.; for(double ver:{5.5,7.,9.}) { auto h=World(); const double x=q.voet.x+cx*ver,y=q.voet.y+cy*ver; Put(*h,x,y,Boom::Steen(x,y)+.05); h->tocht->boom.rots=true; h->tocht->boom.rx=x; h->tocht->boom.ry=y; h->tocht->boom.rz=Boom::Steen(x,y); h->tocht->boom.nx=cx; h->tocht->boom.ny=cy; h->tocht->Stap(*h,Rit::Klim); Control c; c.go=1.; c.viewYaw=q.koers+Pi_; double erin=0.; for(double t=0.;t<30.;t+=Dt) { h->Step(c,Dt); const Pose& p=h->Player(); const double d=std::hypot(p.x-q.voet.x,p.y-q.voet.y); if(d<q.r-1.4 && p.z<top-.8 && p.z>Terrain(p.x,p.y)+.4) erin+=Dt; hoogst=std::max(hoogst,p.z-top); if(p.z>top-.3 && h->tocht->on==Rit::Geen) break; } Must(erin<.1,"ledge: he climbs over the stone, not through it ("+std::to_string(erin)+" s inside)"); }
        std::printf("  from below he comes to %.1f m from the top\n",hoogst); Must(hoogst>-.4,"ledge: he climbs up to it");
        // Put in the middle of the stone (an old save, a friend's place): out on top.
        { auto h=World(); Put(*h,q.voet.x+cx*2.6,q.voet.y+cy*2.6,Terrain(q.voet.x+cx*2.6,q.voet.y+cy*2.6)+.05); Run(*h,2.); Must(std::abs(h->Player().z-top)<.3,"ledge: who is put into the stone comes out on top ("+std::to_string(h->Player().z-top)+")"); }
    }
}
// The whole ring, without a map: at the end of each part the next beginning is near and in sight, and he walks there himself.
void Ring()
{
    auto g=World(); double all=0.; const V a=Bal::Start(); Put(*g,a.x,a.y,a.z+.1); Run(*g,.5); struct Deel { const char* naam; Rit rit; V eind; double ver; };
    const auto Doe=[&](const char* naam,double most) { double t=0.; for(double u=0.;u<3. && g->airborne;u+=Dt) g->Step(Control(),Dt); Run(*g,.4); if(!g->tocht.Busy()) Press(*g); for(double u=0.;u<4. && !g->tocht.Busy() && g->tocht->berg.nies>0.;u+=Dt) g->Step(Control(),Dt); if(!g->tocht.Busy()) { const Pose& p=g->Player(); std::printf("    he stands at (%.1f,%.1f,%.1f), in the air %d, swimming %d, offer %d\n",p.x,p.y,p.z,int(g->airborne),int(g->Swimming()),int(g->tocht->Wat(*g))); Must(false,std::string(naam)+": begins"); return false; } while(t<most && g->tocht.Busy()) { g->Step(Control(),Dt); t+=Dt; } while(t<most && g->airborne) { g->Step(Control(),Dt); t+=Dt; } Run(*g,.8); all+=t; std::printf("  %-10s %4.0f s, ends at (%.0f,%.0f,%.0f)\n",naam,t,g->Player().x,g->Player().y,g->Player().z); Must(t<most,std::string(naam)+": ends"); return true; };
    const auto Loop=[&](const char* naar,V q,double dicht,double most) { double t=0.; const Pose s=g->Player(); double zicht=0.; for(double u=.1;u<.95;u+=.05) if(Meng(s.z+1.5,q.z+3.,u)<Terrain(Meng(s.x,q.x,u),Meng(s.y,q.y,u))) zicht+=1.; while(t<most && Off(*g,q.x,q.y)>dicht) { const Pose& p=g->Player(); Control c; c.go=1.; c.boost=true; c.viewYaw=std::atan2(q.y-p.y,q.x-p.x)+(std::fmod(t,9.)>6.?(std::fmod(t,18.)>9.?.7:-.7):0.); c.jump=std::fmod(t,1.5)<Dt; g->Step(c,Dt); t+=Dt; } all+=t; std::printf("  walk to %-12s %.0f m, %.0f s%s\n",naar,std::hypot(q.x-s.x,q.y-s.y),t,zicht>2.?" (land in between)":""); if(t>=most) { const Pose& p=g->Player(); std::printf("    stands at (%.1f,%.1f,%.1f), it is at (%.1f,%.1f,%.1f)\n",p.x,p.y,p.z,q.x,q.y,q.z); } Must(t<most,std::string("walks to ")+naar); Must(std::hypot(q.x-s.x,q.y-s.y)<80.,std::string("near: ")+naar); Run(*g,1.1); return t<most; };
    if(!Doe("snowball",150.) || !Loop("the raft",Vlot::Steiger(),2.,60.)) return;
    if(!Doe("raft",250.) || !Loop("the cannon",Kanon::Van(0).at,3.,40.)) return;
    if(!Doe("cannon",60.) || !Loop("the wings",Lucht::Start(0),1.6,50.)) return;
    if(!Doe("wings",400.) || !Loop("the door",{hol::Voor(hol::PoortR+6.,0.).x,hol::Voor(hol::PoortR+6.,0.).y,5.},3.,50.)) return;
    if(!Loop("the train",Berg::Op(Berg::Halte(0)).at,2.4,40.)) return; Run(*g,.3); Must(g->tocht->Wat(*g)==Aanbod::Instappen,"under the arrow the train offers itself");
    if(!Loop("the hall",{hol::Voor(478.,-4.).x,hol::Voor(478.,-4.).y,5.},3.,30.)) return;
    Put(*g,hol::Cx,hol::Cy,hol::SchijfZ+.8); Run(*g,.5); Doe("sneeze",200.);      // through the hall: Tests/Tocht.cpp
    { const Pose& p=g->Player(); const V b=Boom::Van(0).at; std::printf("  from the crater to the trees: %.0f m off, at %.1f (the floor is at %.1f)\n",std::hypot(p.x-b.x,p.y-b.y),p.z,b.z); Must(std::hypot(p.x-b.x,p.y-b.y)<Boom::Van(0).r && std::abs(p.z-b.z)<.5,"the geese bring him onto the first tree"); }
    for(int i=0;i<Boom::Touwen;i++) { if(!Loop("the rope",{Boom::Lijn(i).van.x,Boom::Lijn(i).van.y,Boom::Lijn(i).van.z-3.3},1.4,30.) || !Doe("rope",60.)) return; }
    if(!Loop("the cannon",Kanon::Van(1).at,3.,30.) || !Doe("cannon",60.)) return;
    Must(g->Swimming(),"in the water over the city");
    const double z=Zwem(*g,Diep::Poort(),2.,120.); (void)z; double t=0.; while(t<150. && g->tocht->on!=Rit::Bel) { const Pose& p=g->Player(); const V d=g->tocht->diep.vis; Control c; c.go=1.; c.boost=true; c.viewYaw=std::atan2(d.y-p.y,d.x-p.x); c.up=std::clamp(d.z-p.z,-1.,1.); g->Step(c,Dt); t+=Dt; } all+=t; Must(g->tocht->on==Rit::Bel,"the bubble"); while(g->tocht.Busy() && t<200.) { g->Step(Control(),Dt); t+=Dt; } Run(*g,1.);
    if(!Loop("the jellyfish",Diep::Kwal(),2.6,30.) || !Doe("sky",400.)) return;
    Loop("the snowball",Bal::Start(),3.,60.);
    std::printf("the whole ring: %.1f minutes, done: %x\n",all/60.,g->tocht->gedaan); Must(Off(*g,Bal::Start().x,Bal::Start().y)<5.,"round"); Must((g->tocht->gedaan&32768u)!=0u,"and there is a feast");
}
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
    for(double laat:{.0,.04,.12}) {
        Samen s; s.laat=laat; s.kwijt=laat>0.?.05:0.; const V j=Vlot::Steiger(); Put(*s.g[0],j.x,j.y,j.z+.1); Put(*s.g[1],j.x+1.,j.y,j.z+.1); s.Wait(1.); s.c[1].use=true; s.Tick(); s.Wait(1.2); Must(s.g[1]->tocht->vlot.vertrek>0.,"the raft waits for a friend"); s.c[0].use=true; s.Tick(); s.Wait(.8);
        const auto &a=s.g[0]->tocht->vlot,&b=s.g[1]->tocht->vlot; Must(s.g[0]->tocht->on==Rit::Vlot && s.g[1]->tocht->on==Rit::Vlot && a.baas==b.baas && a.plaats!=b.plaats,"both in one raft, on two places"); double t=0.,ver=0.,zij=0.; int hup=0,seen=s.g[0]->tocht->events;
        while(t<240. && s.g[0]->tocht->on==Rit::Vlot && s.g[1]->tocht->on==Rit::Vlot) { s.c[0].steer=std::sin(t*1.1)>0.?1.:0.; s.c[1].steer=std::sin(t*1.1)>0.?0.:-1.; if(std::fmod(t,12.)<4.) s.c[0].go=s.c[1].go=1.; s.Tick(); t+=Dt; if(a.vertrek<=0. && b.vertrek<=0. && t>6. && b.s<Vlot::Rivier().loop.lang-30.) { ver=std::max(ver,std::abs(a.s-b.s)); zij=std::max(zij,std::abs(a.w-b.w)); } for(;seen<s.g[0]->tocht->events;seen++) hup+=s.g[0]->tocht->ring[size_t(seen%96)].what==Zeg::Hup; }
        std::printf("two in the raft with %.0f ms: %.0f s, at most %.1f m apart along the river and %.1f across, %d strokes together\n",laat*1000.,t,ver,zij,hup); Must(t<230.,"they arrive"); Must(ver<4.5 && zij<3.5,"the same raft for both"); Must(hup>3,"paddling together counts"); s.Wait(3.); Must(!s.g[0]->tocht.Busy() && !s.g[1]->tocht.Busy(),"both step off");
        // One of them gets off halfway: the other goes on.
        for(int i=0;i<2;i++) { s.g[i]->tocht.Off(); Put(*s.g[i],j.x+i,j.y,j.z+.1); } s.Wait(1.); s.c[0].use=true; s.Tick(); s.Wait(.5); s.c[1].use=true; s.Tick(); s.Wait(14.); s.c[0].use=true; s.Tick(); s.Wait(4.); Must(s.g[1]->tocht->on==Rit::Vlot && s.g[1]->tocht->vlot.v>.5,"the other one goes on"); s.g[1]->tocht.Off();
        // Both into the cannon.
        const auto& k=Kanon::Van(0); for(int i=0;i<2;i++) Put(*s.g[i],k.at.x+(i?2.4:-2.4),k.at.y,s.g[i]->Floor(k.at.x+(i?2.4:-2.4),k.at.y,k.at.z+1.)+.1); s.Wait(1.); s.c[0].use=true; s.Tick(); s.Wait(1.); s.c[1].use=true; s.Tick(); double gap=0.; bool samen=false; for(t=0.;t<24.;t+=Dt) { s.Tick(); if(s.g[0]->tocht->on==Rit::Kogel && s.g[1]->tocht->on==Rit::Kogel && s.g[0]->tocht->kanon.los && s.g[1]->tocht->kanon.los) { samen=true; const Pose &p=s.g[0]->Player(),&q=s.g[1]->Player(); gap=std::max(gap,Weg({p.x,p.y,p.z},{q.x,q.y,q.z})); } } std::printf("  two out of the cannon: at most %.0f m apart\n",gap); Must(samen,"they fly together"); }
}
// Hands off in the lava, from all over the lake, with the walls the game measures: he always comes ashore by himself. The same with a wall right in his way, which should not be there: then he goes round it.
void Lava()
{
    const bool was=Gemeten; for(int dwars=0;dwars<3;dwars++) {      // 2: as 1, but without going round (as it was up to TOCHT 5), only to see that this test sees it
        Gemeten=true; int many=0,vast=0; double worst=0.; for(int k=0;k<24;k++) for(const double r:{17.,24.,31.,38.,45.}) {
            const double h=k*15.*hol::Rad+.05; const auto q=hol::Pool(r,h); if(!hol::InLava(q.x,q.y)) continue; if(dwars && (k%3 || r>40.)) continue;
            auto g=World(); if(dwars) { const bool in=r-hol::Eiland(h)<hol::Oever(h)-r; const auto w=hol::Pool(r+(in?-2.5:2.5),h); Block b{}; b.x=w.x; b.y=w.y; b.halfX=.4; b.halfY=5.; b.turn=h; b.low=hol::Lava0-20.; b.top=hol::Lava0+60.; g->walls.push_back(b); } if(dwars>1) g->tocht->berg.botsZij=0.;
            Put(*g,q.x,q.y,hol::Lava0+3.); g->airborne=true; double t=0.; bool uit=false; while(t<60. && !uit) { g->Step({},Dt); t+=Dt; const Pose& p=g->Player(); uit=!hol::InLava(p.x,p.y) && !g->airborne; }
            ++many; worst=std::max(worst,t); if(!uit && ++vast && dwars<2) { const Pose& p=g->Player(); std::printf("  hands off, still in the lava at (%.1f,%.1f,%.1f), from %d degrees, %.0f m\n",p.x-hol::Cx,p.y-hol::Cy,p.z,k*15,r); } }
        std::printf("lava, hands off, measured walls%s: ashore within %.0f s from %d places, %d stay in it\n",!dwars?"":dwars<2?" and one right in his way":" and one right in his way, the old way",worst,many,vast); Must(many>(dwars?20:80),"there are places enough"); if(dwars>1) Must(vast>0,"this test sees who bounces against a wall for ever"); else Must(!vast && worst<30.,"the lava brings him ashore by himself"); }
    Gemeten=was;
}
void Wild()
{
    int stuck=0; const V b=Boom::Van(1).at,j=Vlot::Steiger(),w=Bal::Start(); const V van[]={{b.x+3.,b.y,b.z+.1},{Boom::Van(3).at.x+3.,Boom::Van(3).at.y,Boom::Van(3).at.z+.1},{j.x,j.y,j.z+.1},{w.x,w.y,w.z+.1},{hol::SchatX,hol::SchatZ_,hol::SchatVloer+.1},{1829.,2420.,-3.},{Kanon::Van(0).at.x+3.,Kanon::Van(0).at.y,5.},{Lucht::Start(0).x,Lucht::Start(0).y,Lucht::Start(0).z+.1}};
    for(int seed=0;seed<8;seed++) { auto g=World(); Put(*g,van[seed].x,van[seed].y,van[seed].z); uint32_t d=uint32_t(seed)*991u+7u; const auto K=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; }; double yaw=0.,still=0.; Pose last=g->Player(); Control c; for(double t=0.;t<150.;t+=Dt) { if(K()<.012) yaw=K()*6.28; if(K()<.01) c.go=K()<.85?1.:0.; c.viewYaw=yaw; c.jump=K()<.012; c.use=K()<.008; c.steer=K()<.5?0.:K()*2.-1.; c.up=K()<.5?0.:K()*2.-1.; g->Step(c,Dt); const Pose& p=g->Player(); Must(std::isfinite(p.x+p.y+p.z),"numbers"); if(std::hypot(p.x-last.x,p.y-last.y)+std::abs(p.z-last.z)>1.) { last=p; still=0.; } else if(c.go>.5) still+=Dt; if(still>15.) { ++stuck; std::printf("  seed %d stands still at (%.1f,%.1f,%.1f), ride %d\n",seed,p.x,p.y,p.z,int(g->tocht->on)); break; } } }
    std::printf("eight wild children, 150 s each: %d stuck\n",stuck); Must(!stuck,"nobody is stuck");
}
void Cost()
{
    auto g=World(); const auto Time=[&](double x,double y,double z) { Put(*g,x,y,z); Run(*g,.3); const auto a=std::chrono::steady_clock::now(); for(int i=0;i<4000;i++) g->tocht.Step(*g,Control(),1./120.); return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-a).count()/4000.; }; const double ver=Time(-300.,300.,20.),stad=Time(1829.,2400.,-3.); std::printf("a step costs %.2f microseconds far away, %.1f over the city\n",ver,stad); Must(ver<8. && stad<60.,"cheap enough");
}
// Where to look: the lists of photographs and films for the game (the build script tocht shots|film), with the places of the land as it is now. `Reis foto`, `Reis film`.
void Lijst(bool film)
{
    const auto Boven=[](V p) { return p.z-std::max(0.,Terrain(p.x,p.y)); };
    const auto Foto=[&](const char* naam,double uur,V oog,V doel,const char* meer="") { std::printf("%s,%.1f,0,%.1f,%.1f,%.2f,%.1f,%.1f,%.2f,,4,%s\n",naam,uur,oog.x,oog.y,Boven(oog),doel.x,doel.y,Boven(doel),meer); };
    const auto Film=[&](const char* naam,double uur,V p,double yaw,const char* act,const char* meer) { std::printf("%s,%.1f,0,,,,,,,,,atx=%.1f,aty=%.1f,atz=%.2f,yaw=%.3f,alone=1,act=%s,%s\n",naam,uur,p.x,p.y,p.z,yaw,act,meer); };
    const auto Bij=[](V p,double w,double ver,double op) { return V{p.x+std::cos(w)*ver,p.y+std::sin(w)*ver,p.z+op}; };
    const auto Hal=[](double r,double h,double op) { const auto q=hol::Pool(r,h*hol::Rad); return V{q.x,q.y,hol::Vloer0+op}; };
    const auto d=hol::Voor(hol::PoortR,0.); const V deur{d.x,d.y,5.}; const double dw=hol::Poort; const V j=Vlot::Steiger(),h0=Boom::Van(0).at,h1=Boom::Van(1).at,poort=Diep::Poort(); const auto& R=Vlot::Rivier().loop; const auto& P=Bal::Pad();
    if(!film) {
        // All other rivers have the same water: three looks at each, from the bank and down along the stream.
        int nr=0; for(const auto& rivier:shape::Rivers()) { nr++; int stuk=0; for(double f:{.3,.7,.985}) { size_t i=0; while(i+2<rivier.size() && rivier[i].run<rivier.back().run*f) i++; const auto &q=rivier[i],&v=rivier[std::min(rivier.size()-1,i+1)]; ++stuk; if(q.under) continue; const double l=std::max(.01,std::hypot(v.x-q.x,v.y-q.y)),dx=(v.x-q.x)/l,dy=(v.y-q.y)/l; const V oog{q.x-dx*14.-dy*(q.half*.5+1.),q.y-dy*14.+dx*(q.half*.5+1.),0.},doel{q.x+dx*22.,q.y+dy*22.,q.z}; Foto(("t7"+std::to_string(nr)+"-water"+std::to_string(stuk)).c_str(),12.,{oog.x,oog.y,std::max(std::max(q.z,Terrain(oog.x,oog.y))+3.2,Terrain(q.x,q.y)+3.)},doel); } }
        Foto("t01-poort",11.,Bij(deur,dw+.18,46.,4.),Bij(deur,dw,0.,9.)); Foto("t02-poort-ver",17.5,Bij(deur,dw-.35,190.,26.),Bij(deur,dw,0.,20.)); Foto("t03-poort-dicht",13.,Bij(deur,dw+.3,17.,1.6),Bij(deur,dw,0.,7.));
        { const auto a=hol::Voor(470.,0.),b=hol::Voor(430.,0.); Foto("t04-gang",12.,{a.x,a.y,6.4},{b.x,b.y,5.6}); }
        Foto("t05-hal",12.,Hal(76.,224.,9.),Hal(10.,40.,7.)); Foto("t06-draak",12.,Bij(Berg::Neus(),std::atan2(hol::Cy-Berg::Neus().y,hol::Cx-Berg::Neus().x)+.4,13.,3.),Berg::OogAt(1)); Foto("t07-hal-boven",12.,Hal(60.,150.,38.),Hal(20.,330.,2.)); Foto("t08-klokken",12.,Bij(Berg::Klok(4),std::atan2(hol::Cy-Berg::Klok(4).y,hol::Cx-Berg::Klok(4).x),9.,2.),Bij(Berg::Klok(4),0.,0.,1.4)); Foto("t09-pijp",12.,{hol::Cx+2.,hol::Cy+2.,hol::SchijfZ+2.},{hol::Cx,hol::Cy,hol::KraterZ});
        Foto("t10-krater",12.,{hol::Cx+58.,hol::Cy+30.,hol::KraterZ+24.},{hol::Cx,hol::Cy,hol::KraterZ+3.}); Foto("t11-krater-avond",19.5,{hol::Cx+50.,hol::Cy-40.,hol::KraterZ+14.},{hol::Cx,hol::Cy,hol::KraterZ+3.}); Foto("t12-berg",16.,{hol::Cx-700.,hol::Cy-620.,120.},{hol::Cx,hol::Cy,130.});
        { const V b=Bal::Start(); const Punt q=P.Op(90.); Foto("t20-bal",11.,Bij(b,std::atan2(q.ahead.y,q.ahead.x)+2.7,10.,3.4),Plus(q.at,{0.,0.,1.})); const Punt e=P.Op(P.lang*.5); Foto("t21-pad",14.,Plus(e.at,e.ahead,34.).z>0.?Plus(Plus(e.at,e.ahead,30.),{0.,0.,8.}):e.at,Plus(e.at,{0.,0.,2.})); }
        { const Punt q=R.Op(Vlot::Begin); const double w=std::atan2(j.y-q.at.y,j.x-q.at.x); Foto("t22-steiger",12.,Bij(j,w+.6,13.,4.2),q.at); Foto("t23-vlot",10.,Plus(Plus(q.at,q.ahead,8.),{0.,0.,1.9}),Plus(q.at,{0.,0.,.7})); for(int i=1;i<5;i++) { const Punt a=R.Op(R.lang*i*.2); char n[24]; std::snprintf(n,24,"t24-rivier%d",i); Foto(n,12.,Plus(Plus(a.at,a.ahead,-16.),{0.,0.,6.}),Plus(a.at,a.ahead,14.)); } }
        { const auto& k=Kanon::Van(0); Foto("t30-kanon",15.,Bij(k.at,k.yaw+.8,10.,3.2),Bij(k.at,0.,0.,1.4)); const V a=Lucht::Start(0),b=Lucht::Start(1); Foto("t31-top",12.,Bij(a,.9+2.7,9.,3.4),Plus(Plus(a,Plus(b,a,-1.),.5),{0.,0.,1.4})); Foto("t32-top-om",12.,Bij(a,.6,9.,2.6),Plus(Plus(a,Plus(b,a,-1.),.5),{0.,0.,1.4})); }
        Foto("t40-bomen",15.5,{h0.x-70.,h0.y+110.,h0.z+26.},{h0.x-25.,h0.y+30.,h0.z}); Foto("t41-hut",15.,Bij(h0,2.2,9.5,4.4),Bij(h0,.1,2.,1.4)); Foto("t42-vloer",12.,Bij(h0,-1.9,5.4,1.7),Bij(h0,.4,3.,1.2)); Foto("t43-touw",12.,Bij(Boom::Lijn(0).van,0.,0.,1.),Boom::Lijn(0).naar); Foto("t44-zwaai",17.,Bij(h1,3.05-.75,16.,2.),Bij(h1,3.05,6.,3.2)); { const auto& s=Boom::Klimt(0); Foto("t45-stam",12.,Bij(s.voet,s.yaw+.35,9.,2.),Bij(s.voet,s.yaw,1.4,5.)); } { const auto& k=Kanon::Van(1); Foto("t46-kanon",12.,Bij(k.at,k.yaw+2.2,7.,3.),Bij(k.at,k.yaw,2.,1.4)); }
        Foto("t50-stad",12.,{1829.,2452.,-22.},{1829.,2392.,-34.}); Foto("t51-stad-plein",12.,{1820.,2408.,-36.},{1833.,2393.,-38.}); Foto("t52-schip",12.,{1838.,2350.,-34.},{1853.,2325.,-38.}); Foto("t53-poort",12.,Bij(poort,Pi_*.5,20.,3.),poort); Foto("t54-stad-boven",12.,{1870.,2420.,-10.},{1829.,2350.,-40.});
        const V z{hol::SchatX,hol::SchatZ_,hol::SchatVloer}; Foto("t60-zaal",12.,{z.x,z.y+22.,z.z+3.},{z.x,z.y-8.,z.z+3.}); Foto("t61-goud",12.,{z.x+2.,z.y+4.,z.z+3.},{Diep::Bergen[0].x,Diep::Bergen[0].y,z.z+2.}); Foto("t62-troon",12.,{z.x+2.4,z.y-6.,z.z+2.4},{z.x,Diep::Troon().y,z.z+1.4}); Foto("t63-kwal",12.,{z.x,z.y+5.,z.z+2.4},Plus(Diep::Kwal(),{0.,0.,3.}));
    } else {
        const char* zien="from=.3,n=20,every=30";
        { const auto p=hol::Voor(487.,-1.6); Film("f01-trein",12.,{p.x,p.y,hol::VoorZ+.1},dw+Pi_,".5 use 1",zien); } Film("f02-trein-hal",12.,{hol::Cx,hol::Cy,hol::SchijfZ+.8},0.,".1 steer 0","tocht=1,ts=430,from=.3,n=24,every=36"); Film("f03-nies",12.,{hol::Cx+1.,hol::Cy,hol::SchijfZ+.8},.4,".5 use 1","from=.3,n=24,every=20"); Film("f04-nies-buiten",12.,{hol::Cx+1.,hol::Cy,hol::SchijfZ+.8},.4,".5 use 1","from=9,n=20,every=30");
        Film("f05-bal",11.,Bal::Start(),-1.,".5 use 1;2 steer .5;4 steer -.5;6 steer 0","from=.3,n=24,every=36"); Film("f06-bal-laat",11.,Bal::Start(),-1.,".1 steer 0","tocht=3,ts=260,from=.3,n=20,every=30");
        Film("f07-vlot",12.,{j.x,j.y,j.z+.1},std::atan2(R.Op(5.).at.y-j.y,R.Op(5.).at.x-j.x),".5 use 1;5 steer 1;7 steer -1;9 steer 0;11 steer 1;13 steer 0","from=.3,n=24,every=30"); for(int i=1;i<4;i++) { char n[24],m[80]; std::snprintf(n,24,"f08-vlot%d",i); std::snprintf(m,80,"tocht=2,ts=%.0f,from=.3,n=20,every=24",R.lang*i*.25); Film(n,12.,{j.x,j.y,j.z+.1},0.,".5 steer 1;2.5 steer -1;4.5 steer .4",m); }
        { const auto& k=Kanon::Van(0); Film("f09-kanon",12.,Bij(k.at,k.yaw+Pi_,2.6,.1),k.yaw,".5 use 1","from=.3,n=24,every=16"); const V a=Lucht::Start(0); Film("f10-vleugels",12.,Bij(a,0.,0.,.1),.9,".5 use 1;5 steer 1;6.5 steer -1;8 steer 0","from=.3,n=24,every=20"); const V b=Lucht::Start(1); Film("f11-scherm",12.,Bij(b,0.,0.,.1),.9,".5 use 1;5 steer 1;6.5 steer -1;8 steer 0","from=.3,n=20,every=24"); Film("f12-ganzen",16.,a,.9,".1 steer 0","tocht=6,ts=500,from=.5,n=16,every=30"); }
        { const auto& s=Boom::Klimt(0); Film("f13-klim",12.,Bij(s.voet,s.yaw,2.2,.1),s.yaw+Pi_,".5 use 1;1 go 1",zien); const V a=Boom::Lijn(0).van; Film("f14-touw",12.,{a.x,a.y,h0.z+.05},std::atan2(h1.y-h0.y,h1.x-h0.x),".5 use 1;2 steer 1;3 steer -1;4 steer 0","from=.3,n=16,every=24"); const auto& w=Boom::Zwaai(0); Film("f15-zwaai",17.,{w.haak.x-std::cos(w.yaw)*1.2,w.haak.y-std::sin(w.yaw)*1.2,h1.z+.05},w.yaw,".5 use 1;1.2 go 1;9 use 1","from=.5,n=24,every=24"); }
        Film("f16-vis",12.,{1829.,2446.,-14.},-Pi_*.5,".2 go 1","swim=13,from=.5,n=24,every=30"); Film("f17-bel",12.,poort,-Pi_*.5,".1 steer 0","tocht=9,ts=1,from=.3,n=16,every=30"); Film("f18-kwal",12.,Diep::Kwal(),0.,".1 steer 0","tocht=10,ts=2,from=.3,n=24,every=40"); Film("f19-vogel",16.,Diep::Kwal(),0.,"1 steer 1;4 steer -1;7 steer 0","tocht=8,ts=300,from=.3,n=20,every=30"); Film("f20-bots",12.,{hol::Cx+58.,hol::Cy,hol::KraterZ+2.},Pi_,".2 go 1;1.2 jump 1;1.4 jump 0;3 jump 1;3.2 jump 0","from=.3,n=20,every=24");
    }
}
// As IslandFilmTest.cpp and as he does it: the key that points there on the screen, and another one when that goes wrong. The picture follows behind him.
struct Toetsen
{
    double view=0.,way=0.,ged=-1.,t=0.,denkt=.35,scheef=.3; bool eerst=true;      // so long before he presses another key, and so far askew before he sees that he must
    void Druk(const Game& g,Control& c,double dt) { const Pose& q=g.Player(); if(eerst) { view=q.yaw; eerst=false; } t+=dt; if(c.go>0. && !g.tocht.Busy()) { const double aim=c.viewYaw; if(ged<0. || (std::abs(Rond(aim-q.yaw))>scheef && t-ged>denkt)) { ged=t; way=std::round(Rond(aim-view)/(Pi_*.25))*Pi_*.25; } const double pace=c.go; c.go=pace*std::max(0.,std::cos(way)); c.brake=pace*std::max(0.,-std::cos(way)); c.steer=pace*std::sin(way); c.viewYaw=view; } view+=Rond(q.yaw-view)*(1.-std::exp(-1.6*dt)); }
};
// Twelve children who steer with keys, each a little different, from the train over the bridge to the stone in the lava: how long, and how often into the lava?
// Whoever is set down in something of ours that is solid (he hopped onto a rope, a cart stopped against him, a friend's game was a little behind) walks out of it. And from outside it stays shut.
void Klem()
{
    struct Plek { const char* naam; double x,y,z,r,stap; }; std::vector<Plek> plek; const V j=Vlot::Steiger(); plek.push_back({"the jetty",j.x,j.y,j.z+.05,2.9,.3});
    for(int i=0;i<Boom::Huizen;i++) { const auto& h=Boom::Van(i); plek.push_back({"a tree house",h.at.x,h.at.y,h.at.z+.05,h.r+.4,.4}); const auto& q=Boom::Rots_(i); plek.push_back({"the foot of a tree",q.voet.x,q.voet.y,q.voet.z+Boom::RichelZ+.05,q.r+.4,.6}); }
    for(int i=0;i<Kanon::Stuks;i++) { const auto& q=Kanon::Van(i); plek.push_back({"a cannon",q.at.x,q.at.y,q.at.z+.05,2.2,.4}); }
    for(int i=0;i<Berg::Klokken;i+=2) { const V q=Berg::Klok(i); plek.push_back({"a bell",q.x,q.y,hol::Vloer(q.x,q.y)+.05,1.3,.3}); }
    { auto g=World(); for(int i=0;i<Berg::Karren;i++) { const Punt q=g->tocht->berg.InKar(i,0.,0.,0.); plek.push_back({"a mine cart",q.at.x,q.at.y,q.at.z+.05,1.6,.35}); } } for(size_t i=0;i<std::size(Diep::Stad);i+=5) { const auto& q=Diep::Stad[i]; plek.push_back({"the sunken city",q.x,q.y,Terrain(q.x,q.y)+1.,std::min(9.,std::max(q.hx,q.hy)+.4),.9}); }
    int in=0,vast=0; for(const Plek& p:plek) { int hier=0,mis=0; for(double a=-p.r;a<=p.r+.01;a+=p.stap) for(double b=-p.r;b<=p.r+.01;b+=p.stap) {
        if(std::hypot(a,b)>p.r) continue; const double z=std::strstr(p.naam,"foot")?std::max(p.z,Terrain(p.x+a,p.y+b)+.05):p.z; auto g=World(); if(!g->tocht.Solid(p.x+a,p.y+b,z,.35,1.6)) continue; Put(*g,p.x+a,p.y+b,z); ++hier; double best=0.; for(int k=0;k<8 && best<1.;k++) { auto q=std::make_unique<Game>(*g); Control c; c.go=1.; c.viewYaw=k*Pi_/4.+.2; Run(*q,2.,c); best=std::max(best,Off(*q,p.x+a,p.y+b)); }
        if(best<1.) { if(++mis<4) std::printf("  held in %s at (%.1f,%.1f) from its middle, height %.2f: %.2f m at most\n",p.naam,a,b,p.z,best); } }
        std::printf("%-20s (%.0f,%.0f): %d places inside something, %d hold him\n",p.naam,p.x,p.y,hier,mis); in+=hier; vast+=mis; }
    Must(in>150,"there were places to try"); Must(!vast,"whoever is in something walks out of it");
}
// The jetty of the raft: the rope between its posts holds him, the two open sides let him through, over it he hops, and whoever comes from outside or out of the water is never stuck against it.
void Steiger()
{
    const bool was=Gemeten; Gemeten=true; const V j=Vlot::Steiger(); const Punt q=Vlot::Rivier().loop.Op(Vlot::Begin); const double naar=std::atan2(q.at.y-j.y,q.at.x-j.x);
    const auto Hoek=[&](double x,double y) { return std::abs(Rond(std::atan2(y-j.y,x-j.x)-naar))*180./Pi_; }; const auto Ver=[&](const Game& g) { return Off(g,j.x,j.y); };
    int door=0,open=0,over=0,hang=0,op=0,vast=0,nat=0; const int N=24;
    for(int k=0;k<N;k++) {
        const double w=naar+(k+.5)*2.*Pi_/N; const double graad=Hoek(j.x+std::cos(w),j.y+std::sin(w)); const bool hek=graad>Vlot::HekVan+6. && graad<Vlot::HekTot-6.,vrij=graad<Vlot::HekVan-12. || graad>Vlot::HekTot+12.;
        // From the middle straight at it, for two seconds; and the same with a hop. (Round the end of the rope, over the open side, is not through it.)
        for(int hop=0;hop<2;hop++) { auto g=World(); Put(*g,j.x,j.y,j.z+.1,w); Run(*g,.4); Control c; c.go=1.; c.viewYaw=w; double t=0.,bij=graad; bool los=false; while(t<2. && !los) { c.jump=hop && Ver(*g)>1.2 && Ver(*g)<1.6; g->Step(c,Dt); t+=Dt; const Pose& nu=g->Player(); if(Ver(*g)<=Vlot::HekR) bij=Hoek(nu.x,nu.y); los=Ver(*g)>2.75; }
            if(hek && !hop && los && bij>Vlot::HekVan && bij<Vlot::HekTot) { ++door; std::printf("  through the rope at %.0f degrees\n",graad); } if(vrij && !hop && !los) { ++open; std::printf("  shut at %.0f degrees\n",graad); } if(hek && hop && !los) { ++over; std::printf("  no hop over it at %.0f degrees\n",graad); }
            if(hop) for(double w_=0.;w_<8. && (w_<.5 || (g->airborne && !g->chute));w_+=.1) Run(*g,.1);      // beside the jetty the river takes him along, over its first falls too
            Free(*g,"jetty, "+std::to_string(int(graad))+" degrees"+(hop?" with a hop":""),hop?0.:.5); }
        // From five metres outside, from the ground or out of the water, to the middle: he gets on, or can take the raft, and nothing holds him.
        { const double x=j.x+std::cos(w)*5.,y=j.y+std::sin(w)*5.; auto g=World(); Put(*g,x,y,std::max(Terrain(x,y),j.z-1.4)+.1,w+Pi_); Run(*g,.6); nat+=g->Swimming(); double t=0.; Control c; c.go=1.; while(t<8. && Ver(*g)>1.6) { const Pose& p=g->Player(); c.viewYaw=std::atan2(j.y-p.y,j.x-p.x); g->Step(c,Dt); t+=Dt; }
            if(Ver(*g)<1.7) ++op; else { ++hang; const Pose& p=g->Player(); const bool mee=g->tocht->Wat(*g)==Aanbod::Vlot; vast+=!mee; std::printf("  from outside at %.0f degrees: held at %.1f m, height %.2f against %.2f%s\n",graad,Ver(*g),p.z,j.z,mee?", the raft is offered":", NOTHING"); } Free(*g,"jetty from outside, "+std::to_string(int(graad))+" degrees",.2); }
        // Put down in the rope itself he comes off it.
        { auto g=World(); Put(*g,j.x+std::cos(w)*Vlot::HekR,j.y+std::sin(w)*Vlot::HekR,j.z+.05,w); Free(*g,"set down in the rope, "+std::to_string(int(graad))+" degrees",.3); }
    }
    std::printf("the jetty: %d ways through the rope, %d open sides shut, %d places without a hop over it; from outside %d of %d get on (%d out of the water), %d wait beside it with the raft offered, %d with nothing\n",door,open,over,op,N,nat,hang-vast,vast);
    Must(!door,"the rope of the jetty holds him"); Must(!open,"to the raft and to the land the jetty is open"); Must(!over,"he can hop over the rope"); Must(!vast,"nobody hangs outside with nothing to do"); Gemeten=was;
}
void Steen()
{
    const bool was=Gemeten; Gemeten=true; std::vector<double> duur; double worst=-1.; std::deque<std::string> langst;
    for(int k=0;k<12;k++) {
        auto g=World(); Put(*g,732.+(k%3)*.7,2191.+(k/3%2)*.8,15.2,k*.55); Run(*g,.4); Ganger kind; kind.deel=Ganger::DSteen; kind.rust=.2*k; Toetsen vingers; std::deque<std::string> weg; double t=0.,vorig=0.; int plons=0; bool nat=false; const double stap=k%2?1./30.:Dt;
        while(t<240. && g->tocht->on==Rit::Geen && g->tocht->berg.nies<=0.) { Control c; kind.Play(*g,c,stap); vingers.Druk(*g,c,stap); g->Step(c,stap); t+=stap; const Pose& p=g->Player(); const bool in=hol::InLava(p.x,p.y); plons+=in && !nat; nat=in; if(g->airborne && in) nat=true;
            if(t-vorig>=1.) { vorig=t; const double r=std::hypot(p.x-hol::Cx,p.y-hol::Cy),h=Rond(std::atan2(p.y-hol::Cy,p.x-hol::Cx)-hol::Poort); char q[180]; std::snprintf(q,sizeof q,"%4.0f s  %5.1f m from the middle, %6.1f m beside the bridge, height %5.1f, %4.1f m/s, go %.1f back %.1f side %.1f%s%s",t,r,h*r,p.z,p.speed,c.go,c.brake,c.steer,in?"  LAVA":"",kind.opBrug?"  bridge":""); weg.push_back(q); } }
        duur.push_back(t); std::printf("  child %2d: %3.0f s, %d times in the lava\n",k,t,plons); if(t>worst) { worst=t; langst=weg; } }
    if(worst>70.) { std::puts("  the slowest:"); int i=0; for(const std::string& r:langst) if(i++<140) std::printf("    %s\n",r.c_str()); }
    std::sort(duur.begin(),duur.end()); std::printf("from the train to the stone with keys: %.0f s in the middle, %.0f s at most\n",duur[6],duur.back()); Must(duur[6]<60. && duur.back()<150.,"the bridge over the lava is easy, with keys as well");
    // The edge of the bridge stops whoever walks against it, all along it and on both sides; with a jump he is over it.
    int af=0,over=0,many=0; double breed=0.; for(int k=0;k<16;k++) for(const double zij:{-1.,1.}) for(int hup=0;hup<2;hup++) {
        auto g=World(); const auto q=hol::Voor(17.+k*2.1,0.); Put(*g,q.x,q.y,hol::Vloer(q.x,q.y)+.1,hol::Poort+Pi_); Run(*g,.3); bool nat=false; for(double t=0.;t<2.5 && !nat;t+=Dt) { Control c; c.go=1.; c.boost=k%2; c.viewYaw=hol::Poort+zij*Pi_*.5; c.jump=hup && t>.25 && t<.3; g->Step(c,Dt); const Pose& p=g->Player(); nat=hol::InLava(p.x,p.y); if(!hup) breed=std::max(breed,std::abs((p.x-hol::Cx)*std::sin(hol::Poort)-(p.y-hol::Cy)*std::cos(hol::Poort))); }
        ++many; if(hup) over+=nat; else af+=nat; }
    std::printf("against the edge of the bridge: %d of %d walk off it, %.2f m from the middle at most; %d of %d are over it with a jump\n",af,many/2,breed,over,many/2); Must(af==0 && breed<2.3,"nobody walks off the bridge"); Must(over>many/4,"with a jump he may still go in"); Gemeten=was;
}
// The child of IslandTochtSpeler.h does it all by himself, in steps of the film (30 a second) and of the game: the same one that walks through the film.
void Gang(int van,int tot)
{
    for(int hoe=van;hoe<tot;hoe++) {      // 0 and 1: straight; 2 and 3: with the walls the game measures; 3: with keys as well; from 4 on: children with other fingers
        Toetsen vingers; if(hoe>3) { vingers.denkt=.35+.12*(hoe-3); vingers.scheef=.3+.05*((hoe-4)%3); } std::deque<std::string> spoor;      // where he was, twice a second, for when he gives up
        auto g=World(); const V a=Bal::Start(); Put(*g,a.x,a.y,a.z+.1); Run(*g,.5); if(hoe>1) Muren(*g); Ganger kind; if(hoe>3) kind.rust+=.37*hoe; const double stap=hoe%2?1./30.:Dt; double t=0.,begin=0.; int was=-1; std::printf("he goes round by himself, %.0f steps a second%s%s\n",1./stap,hoe>1?", with the measured walls":"",hoe>=3?", with keys":"");
        while(t<1800. && kind.deel<Ganger::DKlaar && kind.t<(hoe>=3?900.:420.)) { Control c; kind.Play(*g,c,stap); if(hoe>=3) vingers.Druk(*g,c,stap); g->Step(c,stap); t+=stap; if(int(t*2.)!=int((t-stap)*2.)) { const Pose& p=g->Player(); char r[160]; std::snprintf(r,sizeof r,"(%.1f,%.1f,%.1f) heading %.2f view %.2f go %.1f back %.1f side %.1f",p.x,p.y,p.z,p.yaw,vingers.view,c.go,c.brake,c.steer); spoor.push_back(r); if(spoor.size()>40u) spoor.pop_front(); } if(kind.deel!=was) { const Pose& p=g->Player(); if(was>=0) std::printf("  %-22s %4.0f s, now at (%.0f,%.0f,%.0f), %.0f s in all\n",Ganger::Naam(was),t-begin,p.x,p.y,p.z,t);
            static constexpr double gewoon[]={49.,194.,19.,160.,116.,100.,14.,14.,17.,15.,53.,6.,133.,7.}; if(was>=0 && was<14 && t-begin>gewoon[was]*1.4+30.) { std::printf("  %s: %.0f s, a child who steers exactly needs %.0f\n",Ganger::Naam(was),t-begin,gewoon[was]); Must(false,"no part of the ring is much harder with keys"); } was=kind.deel; begin=t; } }
        if(kind.deel<Ganger::DKlaar) for(const std::string& r:spoor) std::printf("    %s\n",r.c_str());
        const Pose& p=g->Player(); if(kind.deel<Ganger::DKlaar) std::printf("  gives up at: %s, at (%.1f,%.1f,%.1f), rides %d, offered %d\n",Ganger::Naam(kind.deel),p.x,p.y,p.z,int(g->tocht->on),int(g->tocht->Wat(*g)));
        std::printf("  the whole ring: %.1f minutes, fell out of a tree %d times, done: %x\n",t/60.,kind.gevallen,g->tocht->gedaan); Must(kind.deel==Ganger::DKlaar,"the child goes all the way round by himself"); Must(kind.gevallen==0,"and does not fall out of the trees"); Must((g->tocht->gedaan&32768u)!=0u,"and gets his feast");
    }
}
}
int main(int n,char** a)
{
    namespace Deur=island::tocht::open; if(n>1 && !std::strcmp(a[n-1],"open")) { Deur::Trein=Deur::Zeekanon=Deur::Schat=Deur::Rotstouw=true; n--; }      // `Reis deep open`: also through doors that are still shut in the game
    const auto dicht=[](bool op,const char* wat) { if(!op) std::printf("SHUT, not tested: %s\n",wat); return !op; };
    if(n>1 && (!std::strcmp(a[1],"foto") || !std::strcmp(a[1],"film"))) { Lijst(a[1][1]=='i'); return 0; }
    const auto on=[&](const char* s) { if(n<2) return true; for(int i=1;i<n;i++) if(!std::strcmp(a[i],s)) return true; return false; };
    if(n>1 && !std::strcmp(a[1],"kaal")) { Kaal=true; Lava(); Gang(2,4); std::printf(poor?"%d faults\n":"journey: ALL PASS\n",poor); return poor?1:0; }      // MEE=tmp/World.txt ../beest.sh tocht Reis kaal
    for(int i=1;i<n;i++) { static const char* const Delen[]={"ball","cost","deep","gang","klem","lava","ledge","lens","muren","raft","ring","rock","shot","splash","steen","steiger","toetsen","trees","two","wild","wings","vingers1","vingers2","vingers3","vingers4"}; bool ken=false; for(const char* d:Delen) ken|=!std::strcmp(a[i],d); if(!ken) { std::printf("FAIL no part is called %s\n",a[i]); return 1; } }      // a wrong word runs nothing, and nothing is always green
    if(on("raft")) Raft();
    if(on("splash") || on("raft")) Splash();
    if(on("ball")) Ball();
    if(on("wings")) Wings();
    // The same rides with the walls the game measures at the end: no rock in the way, and no lens in the rock. (24 Dec 2026: a lens that stops before those walls was tried two ways and thrown out; it jumped on the raft. The cliffs in the way had to go.)
    if(on("lens")) { Gemeten=true; Ball(); Raft(); Wings(); Shot(); Gemeten=false; }
    if(on("lava")) Lava();
    if(on("steen") || n<2) Steen();
    if(on("steiger") || n<2) Steiger();
    if(on("klem") || n<2) Klem();
    if(on("shot")) Shot();
    if(on("trees")) Trees();
    if(on("ledge") || on("trees")) Ledge();
    if(on("rock")) Rock();
    if(on("deep") && !dicht(Deur::Schat,"the gate of pearl, the treasure hall, the jellyfish and the great bird")) Deep();
    if(on("ring") && !dicht(Deur::Trein && Deur::Zeekanon && Deur::Schat && Deur::Rotstouw,"the whole ring")) Ring();
    if(on("gang") && !dicht(Deur::Trein && Deur::Zeekanon && Deur::Schat && Deur::Rotstouw,"the child who goes round by himself")) Gang(0,2);
    if(on("muren") || n<2) Gang(2,3);
    if(on("toetsen") || n<2) Gang(3,4);
    for(int i=4;i<8;i++) if(n>1 && on(("vingers"+std::to_string(i-3)).c_str())) Gang(i,i+1);      // vingers1 to vingers4: the whole ring, children with other fingers
    if(on("two")) Two();
    if(on("wild")) Wild();
    if(on("cost")) Cost();
    std::printf(poor?"%d faults\n":"journey: ALL PASS\n",poor); return poor?1:0;
}
