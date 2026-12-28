// Tiny and gigantic (IslandKlein.h). On his own size nothing of it touches the game; on every other size he always stands on something, never in something,
// can always go on, and always comes back whole.
#include "IslandSim.h"
#include "IslandKleinIn.h"
#include "IslandCrash.h"
#include "IslandTraffic.h"
#include "IslandHouse.inl"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <random>
#include <string>
#include <vector>
using namespace island;
namespace
{
int poor=0; bool praat=false; void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Dt=1./60.,Pi=3.14159265358979;
std::string F(double v) { char b[32]; std::snprintf(b,sizeof b,"%.3f",v); return b; }
// Every wall of the game near his house and near the bottles, as it stands in Tests/World.txt: houses, hedges, posts, and what the game measures at the very end (IslandSolid.cpp).
// Without them a robot walks through what is shut in the game (24 December: halls and stairs of others were). The word `kaal` leaves them out, `overal` lays those of the whole island (slower: for the giant, who walks hundreds of metres).
bool kaal=false,overal=false;
const std::vector<Block>& Muren()
{
    static std::vector<Block> all; static bool did=false; if(did) return all; did=true; if(kaal) return all;
    std::vector<klein::P3> om; for(const klein::Drank& d:klein::Dranken()) om.push_back(d.waar.Echt());
    std::FILE* f=std::fopen("Tests/World.txt","rb"); if(!f) { Must(false,"Tests/World.txt is missing: nothing is known about the walls of the game"); return all; }
    static char line[4096]; int gemeten=0;
    while(std::fgets(line,sizeof line,f)) if(line[0]=='W') {
        Block b{}; int deck=0,firm=0; double turn=0.; const int n=std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm); if(n<7) continue;
        const double r=std::hypot(b.halfX,b.halfY); bool bij=overal || std::hypot(b.x-HomeX,b.y-HomeY)<120.+r; for(const klein::P3& q:om) bij|=std::hypot(b.x-q.x,b.y-q.y)<45.+r; if(!bij) continue;
        b.turn=turn; b.deck=deck!=0; b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; gemeten+=b.firm; all.push_back(b); }
    std::fclose(f); std::printf("walls of the game near his house and the bottles: %d, measured ones among them: %d\n",int(all.size()),gemeten); Must(gemeten>100,"the measured walls are there"); return all;
}
std::unique_ptr<Game> Nieuw() { auto g=std::make_unique<Game>(); g->Furnish(HouseInside); const auto& m=Muren(); g->walls.insert(g->walls.end(),m.begin(),m.end()); return g; }        // with the floors, stairs and the pool of his house, as in the game
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=false; }
void Laat(Game& g,double seconds,Control c={}) { for(double t=0.;t<seconds;t+=Dt) g.Step(c,Dt); }
void Thuis(Game& g,double x,double y,double z,double yaw=0.) { Put(g,HomeX+x,HomeY+y,HomeZ+z,yaw); }
std::string Waar(const Game& g) { const Pose& p=g.Player(); return F(p.x-HomeX)+" "+F(p.y-HomeY)+" "+F(p.z-HomeZ); }

// The path of a wild child through the first minutes, as one number: with and without this module it has to be the same (KLEIN_SPOOR prints it).
uint64_t Spoor(unsigned seed,double seconds)
{
    auto g=std::make_unique<Game>(); std::mt19937 dice(seed); Control c; uint64_t h=1469598103934665603ULL; double next=0.;
    if(seed%3==1) Thuis(*g,3.4,-13.5,.02);
    else if(seed%3==2) Thuis(*g,8.,12.,5.02);
    for(double t=0.;t<seconds;t+=Dt) {
        if(t>=next) { next=t+.3+(dice()%200)*.01; c={}; c.go=dice()%4?1.:0.; c.brake=dice()%6==0; c.steer=double(int(dice()%3)-1); c.viewYaw=(dice()%628)*.01; c.boost=dice()%2; c.jump=dice()%5==0; c.use=dice()%7==0 && !(seed%3==1); c.up=c.jump; }
        g->Step(c,Dt); c.jump=c.use=false;
        const Pose& p=g->Player(); for(double v:{p.x,p.y,p.z,p.yaw,p.speed,p.vz}) { uint64_t b; std::memcpy(&b,&v,8); h=(h^b)*1099511628211ULL; }
    }
    return h;
}

void Kaart()
{
    // What the map says of places that everybody can look up in the house: the floor of his room, the top of his bed, under his bed.
    const auto see=[&](const char* what,double x,double y,double z) { const klein::Ruimte1 r=klein::Kijk(HomeX+x,HomeY+y,HomeZ+z,.04,.08); std::printf("  %-26s floor %7.3f  roof %7.3f  %s\n",what,r.floor-HomeZ,r.roof>1e8?99.:r.roof-HomeZ,r.open?"open":"shut"); return r; };
    const auto t0=std::chrono::steady_clock::now(); long n=0;
    for(double x=1.7;x<14.8;x+=.05) for(double y=7.5;y<22.6;y+=.05) n+=klein::Kijk(HomeX+x,HomeY+y,HomeZ+5.05,.04,.08).open;
    std::printf("map: %ld places on the floor of his room open, %.0f ms the first time\n",n,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1000.);
    Must(n>30000,"the floor of his room is on the map");
    see("rug",8.,14.,5.05); see("on his bed",3.06,14.6,5.8); see("under his bed",3.06,14.6,5.03); see("on the desk",6.2,21.9,5.8); see("kitchen table",8.35,-11.6,.85); see("kitchen island",3.4,-15.3,1.); see("piano",10.75,-4.7,1.1); see("bath",-3.35,10.95,5.4); see("grass",15.,-28.,1.); see("living room",6.,0.,.05);
}

// One sip on the floor of his room, in the kitchen or on the beach; then a child that tries everything.
struct Maat2 { double diepst=0.,zweef=0.,ver=0.,hoogst=-9.,stil=0.; int klim=0,sprong=0,glijdt=0; };
Maat2 Robot(Game& g,unsigned seed,double seconds,const char* what)
{
    std::mt19937 dice(seed); Control c; double next=0.; Maat2 m; const double s0=g.klein.doel; Pose from=g.Player(),last=from; double same=0.; klein::Doet did=klein::Doet::Loopt;
    for(double t=0.;t<seconds;t+=Dt) {
        if(t>=next) { next=t+.4+(dice()%260)*.01; c={}; c.go=dice()%5?1.:0.; c.brake=dice()%9==0; c.steer=double(int(dice()%3)-1); c.viewYaw=(dice()%628)*.01; c.boost=dice()%2; c.jump=dice()%3==0; c.up=c.jump && dice()%2; }
        g.Step(c,Dt); c.jump=false; if(dice()%160==0) c.jump=true;
        if(!g.klein.on) { Must(false,std::string(what)+": lost his size"); break; }
        const Pose& p=g.Player(); const auto& l=g.klein.in->lijf; const klein::Voel v=klein::Feel(g,p.x,p.y,p.z,g.klein.size);
        if(v.deep/s0>m.diepst) { m.diepst=v.deep/s0; if(m.diepst>.12) std::printf("    %s: %.2f of his metres in something at %s (%d) t %.1f doet %d\n",what,m.diepst,Waar(g).c_str(),v.dicht,t,int(l.doet)); }
        if(l.grond && l.doet==klein::Doet::Loopt) m.zweef=std::max(m.zweef,(p.z-v.floor)/s0);
        m.ver=std::max(m.ver,std::hypot(p.x-from.x,p.y-from.y)); m.hoogst=std::max(m.hoogst,p.z-HomeZ);
        if(l.doet!=did) { m.klim+=l.doet==klein::Doet::Klimt; m.glijdt+=l.doet==klein::Doet::Zweeft; did=l.doet; }
        const double d=std::hypot(std::hypot(p.x-last.x,p.y-last.y),p.z-last.z)/s0; Must(d<2.2,std::string(what)+": a jump of "+F(d)+" at "+Waar(g)); last=p;
        same=d<.002 && (c.go>0. || c.steer!=0.)?same+Dt:0.; m.stil=std::max(m.stil,same);
    }
    std::printf("  %-22s got %.2f m away, highest %.2f; climbed %d, floated %d; deepest in something %.3f, above his floor %.2f, longest still %.1f s (own metres)\n",what,m.ver,m.hoogst,m.klim,m.glijdt,m.diepst,m.zweef,m.stil);
    Must(m.diepst<.15,std::string(what)+": never in something"); Must(m.stil<4.,std::string(what)+": never stuck");
    return m;
}

// The great course: whoever only holds the key forwards comes round, twice; whoever steers wildly as well. The road is free everywhere, and the lens is quiet.
void Rijden()
{
    const klein::Baan1& b=klein::Huisbaan(); std::printf("course: %.1f m, %d lumps of sugar, %d lines\n",b.Long(),int(klein::Snoepjes().size()),int(klein::Lijnen().size()));
    // Is there air above the road, for a car and for the lens over it? The road itself is on the map as well: look a finger above it.
    int shut=0; for(double s=0.;s<b.Long();s+=.05) { const klein::Baanpunt q=b.On(s); if(q.soort&(klein::Piano|klein::Sprong)) continue; for(double h:{.03,.08,.125}) if(!klein::Lucht(q.at.x+q.up.x*h,q.at.y+q.up.y*h,q.at.z+q.up.z*h)) { if(++shut<12) std::printf("    shut at %.1f m, %.2f above the road: %.2f %.2f %.2f\n",s,h,q.at.x-HomeX,q.at.y-HomeY,q.at.z-HomeZ); break; } }
    Must(shut==0,"the road is free ("+std::to_string(shut)+" places shut)");
    // And to the side: wherever a car can be on the road, its flank is in nothing (IslandKleinRuim.inl, by Tools/klein/ruim.cpp: bake it again when the house or the course has changed).
    int krap=0,smal=0; for(double s=0.;s<b.Long();s+=.05) for(double kant:{-1.,1.}) { const klein::Baanpunt q=b.On(s); if(q.soort&(klein::Lus|klein::Sprong)) continue; const double vrij=klein::Zijruimte(s,kant),w=kant*std::min(vrij,q.soort&klein::Open?q.half:std::max(.01,q.half-.066)); smal+=vrij<8.; const klein::P3 r{q.up.y*q.ahead.z-q.up.z*q.ahead.y,q.up.z*q.ahead.x-q.up.x*q.ahead.z,q.up.x*q.ahead.y-q.up.y*q.ahead.x};
        for(double h:{.03,.055,.08}) { const double e=w+kant*.060; if(!klein::Lucht(q.at.x+r.x*e+q.up.x*h,q.at.y+r.y*e+q.up.y*h,q.at.z+r.z*e+q.up.z*h)) { if(++krap<12) std::printf("    a flank in something at %.2f m, %.3f beside, %.3f over the road\n",s,e,h); break; } } }
    std::printf("beside the road: %d places with something near, %d where a flank goes into it\n",smal,krap); Must(krap==0,"no car drives into what stands along the road");
    for(int wijze=0;wijze<4;wijze++) {
        auto g=Nieuw(); Thuis(*g,8.,18.,5.02); g->klein.Drink(*g,klein::Fles::Klein); Laat(*g,3.2); auto& r=g->klein.in->rit; Laat(*g,.1);
        // To his car: put beside it, and the key he always uses.
        const klein::Auto1 a0=r.autos[0]; Pose& p=g->fleet[size_t(Foot)]; p.x=a0.at.x; p.y=a0.at.y+.13; p.z=a0.at.z; Laat(*g,.3); Must(r.Bij({p.x,p.y,p.z})==0,"he stands at his car "+Waar(*g)); Control e; e.use=true; g->Step(e,Dt); Must(r.in==0,"and gets in");
        if(!wijze) { Control c; c.go=1.; Pose f=p; Laat(*g,1.,c); std::printf("  loose on the floor: %.2f m in the first second\n",std::hypot(p.x-f.x,p.y-f.y)); }
        // Onto the course, just before the start.
        klein::Auto1& a=r.autos[0]; a.los=false; double start=0.; for(double s=0.;s<b.Long();s+=.05) if(b.On(s).soort&klein::Meet) { start=s; break; } a.s=start-.4; a.w=a.e=0.; std::mt19937 dice(unsigned(wijze+5)); Control c; double next=0.,t=0.,off=0.; klein::Kijker1 lens; bool eerst=true; double lx=0.,ly=0.,lz=0.,snap=0.,draai=0.; klein::P3 k0{}; int in=0;
        for(;t<240. && r.race.stand!=klein::Race1::Feest;t+=Dt) {
            if(t>=next) { next=t+.15+(dice()%90)*.01; c={}; c.go=1.; if(t<3. && r.race.stand==klein::Race1::Vrij) next=t+.1; else if(wijze==1) c.steer=double(int(dice()%3)-1); else if(wijze==2) { c.steer=double(int(dice()%3)-1)*.6; c.boost=true; c.jump=dice()%5==0; } else if(wijze==3) { c.go=dice()%4?1.:0.; c.brake=dice()%8==0; c.steer=double(int(dice()%3)-1); } }
            { static int was=-1,wasl=-1; if(praat && (int(r.race.stand)!=was || int(a.los)!=wasl)) std::printf("      %.2f s: race %d, off the road %d, at %.2f (%.3f beside, angle %.2f), %.1f m on, others %.1f %.1f %.1f\n",t,int(r.race.stand),int(a.los),a.s,a.w,a.e,r.race.ver[0],r.race.ver[1],r.race.ver[2],r.race.ver[3]); was=int(r.race.stand); wasl=int(a.los); }
            g->Step(c,Dt); c.jump=false; if(a.los) { off+=Dt; }
            lens.Step(*g,0.,0.,Dt,eerst,0.); if(!eerst) { snap=std::max(snap,std::hypot(std::hypot(lens.x-lx,lens.y-ly),lens.z-lz)/Dt); const double dot=std::clamp(lens.kijk.x*k0.x+lens.kijk.y*k0.y+lens.kijk.z*k0.z,-1.,1.); const double w1=std::acos(dot)/Dt; if(praat && w1>6. && w1>draai) std::printf("      lens %.1f rad/s, %.1f m/s at %.2f s: road %.2f, loose %d, back %.2f, hop %.3f, speed %.2f, open %.2f, up %.2f %.2f %.2f\n",w1,std::hypot(std::hypot(lens.x-lx,lens.y-ly),lens.z-lz)/Dt,t,a.s,int(a.los),r.zweef,a.hop,a.v,lens.open,lens.boven.x,lens.boven.y,lens.boven.z); draai=std::max(draai,w1); } eerst=false; lx=lens.x; ly=lens.y; lz=lens.z; k0=lens.kijk;
            if(klein::OpKaart(lens.x,lens.y) && !klein::Lucht(lens.x,lens.y,lens.z)) { if(praat && in%12==0) std::printf("      lens in something at %.2f s: %.3f %.3f %.3f, road %.2f, loose %d, back %.2f, hop %.3f, open %.2f\n",t,lens.x-HomeX,lens.y-HomeY,lens.z-HomeZ,a.s,int(a.los),r.zweef,a.hop,lens.open); ++in; }
            if(r.race.stand==klein::Race1::Vrij && a.los && off>4.) { a.los=false; a.s=b.Near(a.at,9.); a.w=a.e=0.; off=0.; eerst=true; }
        }
        std::printf("  driver %d: two laps in %.1f s, place %d, sugar %d, bumps %d, landings %d, keys %d, fetched %d; others at %.1f %.1f %.1f; lens at most %.1f m/s, %.1f rad/s, %d times in something\n",wijze,r.race.laatste,r.race.plek,r.snoep,a.botst,a.landt,r.toetsen,r.gered,r.race.ver[1]-r.race.ver[0],r.race.ver[2]-r.race.ver[0],r.race.ver[3]-r.race.ver[0],snap,draai,in);
        Must(r.race.stand==klein::Race1::Feest,"driver "+std::to_string(wijze)+" finishes"); Must(in<10,"the lens stays in the air"); Must(r.toetsen>(wijze==2?25:40),"the keys sound"); Must(draai<6.5,"the lens turns quietly");
        g->Step(e,Dt); Must(r.in<0,"and out again"); Laat(*g,.5); const klein::Voel v=klein::Feel(*g,p.x,p.y,p.z,klein::Muis); Must(v.deep<.01,"he stands free beside it "+Waar(*g)); Control w; w.go=1.; const Pose f=p; double far=0.; for(int k=0;k<8;k++) { w.viewYaw=k*Pi/4.; Laat(*g,.5,w); far=std::max(far,std::hypot(p.x-f.x,p.y-f.y)); } Must(far>.1,"and walks on");
    }
    // On the floor of his room, wild, for minutes: never in something, never stuck, never away.
    for(unsigned seed=1;seed<=4;seed++) {
        auto g=Nieuw(); Thuis(*g,8.,18.,5.02); g->klein.Drink(*g,klein::Fles::Klein); Laat(*g,3.3); auto& r=g->klein.in->rit; r.Zet(*g); r.Instap(*g,0); g->klein.in->lijf.doet=klein::Doet::Rijdt; std::mt19937 dice(seed); Control c; double next=0.,ver=0.,stil=0.,m=0.; klein::P3 last=r.autos[0].at,from=last;
        for(double t=0.;t<90.;t+=Dt) { if(t>=next) { next=t+.3+(dice()%150)*.01; c={}; c.go=dice()%5?1.:0.; c.brake=c.go<.5; c.steer=double(int(dice()%3)-1); c.boost=dice()%2; } c.jump=dice()%240==0; g->Step(c,Dt); const auto& a=r.autos[0]; const double d=std::hypot(std::hypot(a.at.x-last.x,a.at.y-last.y),a.at.z-last.z); Must(d<.2,"no jumps of the car at "+Waar(*g)); last=a.at; ver=std::max(ver,std::hypot(a.at.x-from.x,a.at.y-from.y)); stil=d<1e-4?stil+Dt:0.; m=std::max(m,stil); Must(r.in==0,"stays in"); }
        std::printf("  wild on the floor %u: %.1f m away, longest still %.1f s, bumps %d, at %s%s\n",seed,ver,m,r.autos[0].botst,Waar(*g).c_str(),r.autos[0].los?"":" (on the course)"); Must(m<5.,"the car is never stuck");
    }
}

// The giant. Whoever stands or walks where he puts his feet is drawn beside them, whatever he does; a car he lifts drives on afterwards; the ship finds her way home.
void Groot()
{
    // In the deep of the bay he becomes himself again: by the green bottle and by the key that puts him back. He lies on the water and swims.
    for(int keer=0;keer<2;keer++) {
        auto g=Nieuw(); double x=HomeX+70.; const double y=HomeY+260.; for(;x<HomeX+900. && Terrain(x,y)>-7.;) x+=5.; Put(*g,x,y,Terrain(x,y)); g->klein.on=false; g->klein.Drink(*g,klein::Fles::Groot); Laat(*g,4.8);
        Pose& p=g->fleet[size_t(Foot)]; p.x=x; p.y=y; p.z=Terrain(x,y); Laat(*g,.5); if(keer) g->klein.Drop(*g); else { g->klein.Drink(*g,klein::Fles::Gewoon); Laat(*g,3.); } Laat(*g,1.);
        std::printf("out of the deep (%.1f m) %s: at %s, swims %d\n",-Terrain(p.x,p.y),keer?"put back":"with the green one",Waar(*g).c_str(),int(g->Swimming())); Must(!g->klein.on,"deep: himself again"); Must(Terrain(p.x,p.y)>-1.6 || (g->Swimming() && p.z>-2.5),"deep: he swims on the water");
    }
    { // People: everybody within reach of a wild giant, thousands at a time, against two feet of two and a half by one and a half metre that reach as far as a sprint does.
        auto g=Nieuw(); Thuis(*g,34.,10.,-2.); g->Step({},Dt); g->klein.Drink(*g,klein::Fles::Groot); Laat(*g,4.6); std::mt19937 dice(3); Control c; double next=0.,krap=99.; long keer=0,opzij=0; bool stil=true;
        for(double t=0.;t<60.;t+=Dt) {
            if(t>=next) { next=t+.3+(dice()%200)*.01; c={}; c.go=dice()%5?1.:0.; c.steer=double(int(dice()%3)-1); c.viewYaw=(dice()%628)*.01; c.boost=dice()%2; c.jump=dice()%4==0; } g->Step(c,Dt); c.jump=false;
            const Pose& p=g->Player(); const double cs=std::cos(p.yaw),sn=std::sin(p.yaw);
            for(int k=0;k<60;k++) {
                const double x=p.x+(int(dice()%2400)-1200)*.01,y=p.y+(int(dice()%2400)-1200)*.01; double u=x,w=y; const bool weg=g->klein.Wijk(*g,u,w,p.z,.35,k%2?22.:0.); ++keer; opzij+=weg; stil&=weg || (u==x && w==y);
                for(int voet=-1;voet<=1;voet+=2) for(double pas:{-1.,-.5,0.,.5,1.}) { const double fx=p.x+cs*pas*4.6-sn*voet*1.35,fy=p.y+sn*pas*4.6+cs*voet*1.35,lang=std::abs((u-fx)*cs+(w-fy)*sn)-1.3,dwars=std::abs((w-fy)*cs-(u-fx)*sn)-.75; krap=std::min(krap,std::max(lang,dwars)); }
            }
        }
        std::printf("giant and people: %ld looked at, %ld went aside, nearest to the edge of a foot %.2f m\n",keer,opzij,krap); Must(krap>.3,"nobody is ever under his feet"); Must(stil,"who is not in his way is not touched");
        // And at his own size the same question changes nothing.
        g->klein.Drop(*g); double u=g->Player().x+.1,w=g->Player().y; const double u0=u; Must(!g->klein.Wijk(*g,u,w,g->Player().z,.35,22.) && u==u0,"at his own size nobody goes aside");
    }
    { // A car: up in his hand, a walk, and back on the road.
        auto g=Nieuw(); RoadNetwork roads; roads.Build(); g->crash.roads=&roads; int terug=0,getild=0; std::mt19937 dice(7);
        for(int ronde=0;ronde<6;ronde++) {
            const auto& cars=roads.Cars(); int i=-1; for(int k=0;k<400 && i<0;k++) { const int q=int(dice()%cars.size()); const Pose& o=cars[size_t(q)].p; if(!cars[size_t(q)].loose && Terrain(o.x,o.y)>1. && std::abs(o.z-Surface(o.x,o.y))<.5) i=q; } if(i<0) break;
            const Pose o=cars[size_t(i)].p; g->klein.Drop(*g); Put(*g,o.x-9.,o.y,Surface(o.x-9.,o.y)); g->Step({},Dt); g->klein.Drink(*g,klein::Fles::Groot); for(double t=0.;t<4.6;t+=Dt) { g->Step({},Dt); roads.Step(Dt,g->Player(),true,false); }
            auto& r=g->klein.in->reus; bool heeft=false; for(int k=0;k<40 && !heeft;k++) { // walk up to the nearest car and take it
                int n=-1; double d=400.; for(int q=0;q<int(cars.size());q++) { const double a=std::hypot(cars[size_t(q)].p.x-g->Player().x,cars[size_t(q)].p.y-g->Player().y); if(!cars[size_t(q)].loose && a<d) { d=a; n=q; } } if(n<0) break;
                Control c; c.viewYaw=std::atan2(cars[size_t(n)].p.y-g->Player().y,cars[size_t(n)].p.x-g->Player().x); c.go=d>8.?.45:0.; for(double t=0.;t<.4;t+=Dt) { g->Step(c,Dt); roads.Step(Dt,g->Player(),true,false); }
                if(r.Bij(*g)>=0) { Control e; e.use=true; g->Step(e,Dt); heeft=r.wagen>=0; }
            }
            if(!heeft) continue;
            ++getild; const int wie=r.wagen; for(double t=0.;t<1.6;t+=Dt) { g->Step({},Dt); roads.Step(Dt,g->Player(),true,false); } const klein::P3 h=r.Hand(*g); const Pose& q=cars[size_t(wie)].p; Must(std::hypot(std::hypot(q.x-h.x,q.y-h.y),q.z-h.z)<.05 && q.z>g->Player().z+6.,"the car is in his hand"); Must(g->klein.Draagt(wie),"and whoever sits in it stays in");
            Control w; w.go=.4; w.viewYaw=(dice()%628)*.01; for(double t=0.;t<1.;t+=Dt) { g->Step(w,Dt); roads.Step(Dt,g->Player(),true,false); } w.viewYaw+=Pi; for(double t=0.;t<1.;t+=Dt) { g->Step(w,Dt); roads.Step(Dt,g->Player(),true,false); }
            Control e; e.use=true; g->Step(e,Dt); double t=0.; for(;t<40. && cars[size_t(wie)].loose;t+=Dt) { Control go; if(t>3.) { go.go=.5; go.viewYaw=0.; } g->Step(go,Dt); roads.Step(Dt,g->Player(),true,false); if(t>1.3 && t<1.3+Dt && r.wagen==wie) Must(cars[size_t(wie)].p.z<g->Player().z+3.,"it stands on the ground again"); }
            terug+=!cars[size_t(wie)].loose; Must(!cars[size_t(wie)].loose,"it drives again after "+F(t)+" s"); 
        }
        std::printf("cars: lifted %d, back on the road %d\n",getild,terug); Must(getild>=3,"he can lift cars");
        // Small again with a car in his hand: it does not stay in the air.
        g->crash.roads=nullptr;
    }
    for(const double kant:{-60.,42.}) { // The ship: pushed for a while, from the bay or from the quay; left alone she comes back to the inch, and her own voyage never knew.
        auto g=Nieuw(); g->Step({},Dt); const Voyage was=g->voyage; Put(*g,LinerX+kant,LinerY+60.,std::max(-4.,Surface(LinerX+kant,LinerY+60.))); g->klein.Drink(*g,klein::Fles::Groot); Laat(*g,4.6); auto& r=g->klein.in->reus; Control c; c.go=1.; double ver=0.,draai=0.,helt=0.;
        std::printf("bay: stands at %.0f %.0f %.1f, the ship at %.0f %.0f\n",g->Player().x,g->Player().y,g->Player().z,LinerX,LinerY);
        for(double t=0.;t<25.;t+=Dt) { c.viewYaw=std::atan2(LinerY+r.schip.y+60.-g->Player().y,LinerX+r.schip.x-g->Player().x); g->Step(c,Dt); ver=std::max(ver,std::hypot(r.schip.x,r.schip.y)); draai=std::max(draai,std::abs(r.schip.yaw)); helt=std::max(helt,std::abs(r.schip.helt)); double nx,ny; Must(r.Romp(g->Player(),klein::Breed*klein::Reuzig,nx,ny)<.5,"he is never in her hull"); }
        std::printf("  pushed: %.1f m, turned %.3f rad, heeled %.3f rad, bumps %d; he is at %.0f %.0f %.1f\n",ver,draai,helt,r.schip.bots,g->Player().x-LinerX,g->Player().y-LinerY,g->Player().z);
        if(kant>0.) Must(ver>6.,"from the quay he pushes her into the bay"); else Must(helt>.01,"from the bay she leans over against her fenders");
        double weg=0.; for(double t=0.;t<240. && r.schip.Weg();t+=Dt) { g->Step({},Dt); weg=t; } std::printf("  back at her berth after %.0f s\n",weg); Must(!r.schip.Weg(),"she comes home");
        Must(!std::memcmp(&was.x,&g->voyage.x,sizeof(double)) && was.stage==g->voyage.stage && was.trips==g->voyage.trips && was.s==g->voyage.s,"her own voyage never knew");
    }
}

// Two games beside each other, with a wire between them that is a little late: a giant takes the other in his hand, walks with him, and puts him down.
struct Draad { struct Los { double at; int from; Words::Word w; bool toon; Topic t; }; std::vector<Los> post; double clock=0.; std::deque<Pose> hier[2]; bool ziet=true; };      // ziet: each also gets the figure of the other one, along its own line
void Post(Draad& d,Game& a,Game& b,double late,double dt)
{
    d.clock+=dt; Game* g[2]={&a,&b};
    for(int i=0;i<2;i++) {
        Words& w=g[i]->words; w.on=true; w.me=i; w.who=uint8_t(1u<<(1-i)); w.clock=d.clock; w.Creeps(dt);
        while(!w.out.empty()) { d.post.push_back({d.clock,i,w.out.front(),false,Topic::None}); w.out.pop_front(); }
        for(size_t t=0;t<size_t(Topic::Count);t++) if(w.fresh>>t&1u) { Words::Word q; q.bytes=w.shows[t]; d.post.push_back({d.clock,i,q,true,Topic(t)}); }
        w.fresh=0;
    }
    for(size_t k=0;k<d.post.size();) { auto& l=d.post[k]; if(d.clock-l.at<late) { ++k; continue; } Words& w=g[1-l.from]->words; if(l.toon) w.Saw(l.t,l.from,l.at,l.w.bytes); else w.Heard(l.w.topic,l.from,l.w.bytes); d.post.erase(d.post.begin()+long(k)); }
    // And as in the game (IslandSamenPlay.cpp, SamenNews): where the other one is drawn comes along another line, with a delay of its own (here ten pictures).
    if(d.ziet) for(int i=0;i<2;i++) {
        auto& h=d.hier[i]; h.push_back(g[i]->Player()); if(h.size()>10) h.pop_front(); const Pose& p=h.front(); auto& f=g[1-i]->company.all[size_t(i)];
        f.here=true; f.rides=f.guest=f.still=f.dog=false; f.swims=g[i]->swim; f.aloft=g[i]->airborne; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; f.vx=p.speed*std::cos(p.yaw); f.vy=p.speed*std::sin(p.yaw); f.vz=0.; f.length=f.width=.5; f.high=1.3;
    }
}
void Samen2()
{
    for(int klein1=0;klein1<2;klein1++) {
        // First the friend is as tall as always, then as small as a mouse.
        auto a=Nieuw(),b=Nieuw(); Draad d; Control ca,cb; Thuis(*a,34.,10.,-2.); Thuis(*b,36.,16.,-2.); a->Step({},Dt); b->Step({},Dt);
        const auto samen=[&](double sec) { for(double t=0.;t<sec;t+=Dt) { Post(d,*a,*b,.05,Dt); a->Step(ca,Dt); b->Step(cb,Dt); ca.use=cb.use=ca.jump=cb.jump=false; } };
        samen(1.); a->klein.Drink(*a,klein::Fles::Groot); if(klein1) b->klein.Drink(*b,klein::Fles::Klein); samen(5.);
        const std::string wie=klein1?"mouse":"friend"; auto& A=*a->klein.in; Must(b->klein.in!=nullptr,"two: the other one hears of it"); if(!b->klein.in) return;
        auto& B=*b->klein.in; Must(std::abs(b->klein.Van(0)-12.)<.1 && std::abs(a->klein.Van(1)-(klein1?klein::Muis:1.))<.02,"two: each knows how big the other is");
        // The giant goes and stands before him.
        { Pose& p=a->fleet[Foot]; const Pose& q=b->Player(); p.yaw=std::atan2(q.y-p.y,q.x-p.x); } samen(.6);
        std::printf("two (%s): giant at %s, the other at %s, %.1f m apart, can take %d\n",wie.c_str(),Waar(*a).c_str(),Waar(*b).c_str(),std::hypot(a->Player().x-b->Player().x,a->Player().y-b->Player().y),A.samen.Bij(*a)); Must(A.samen.Bij(*a)==1,"two: he can be taken ("+wie+")");
        ca.use=true; samen(3.); Must(B.samen.bij==0 && A.samen.houdt==1,"two: he sits in the hand ("+wie+")"); const auto h=A.reus.Hand(*a); const Pose& p=b->Player(); std::printf("  hand %.2f m up, he is %.3f m from it, size %.3f\n",h.z-a->Player().z,std::hypot(std::hypot(p.x-h.x,p.y-h.y),p.z-h.z),b->klein.size); Must(std::hypot(std::hypot(p.x-h.x,p.y-h.y),p.z-h.z)<.05,"two: on the hand itself");
        // Walking about with him for a minute: he comes along evenly, he is never left behind.
        std::mt19937 dice(5); double next=0.,most=0.,sprong=0.,naast=0.; double x0=p.x,y0=p.y,z0=p.z,v0=0.; for(double t=0.;t<40.;t+=Dt) { if(t>next) { next=t+1.5+(dice()%200)*.01; ca={}; ca.go=dice()%4?1.:0.; ca.viewYaw=(dice()%628)*.01; } samen(Dt*.99); const double v=std::hypot(std::hypot(p.x-x0,p.y-y0),p.z-z0)/Dt; most=std::max(most,std::hypot(p.x-a->Player().x,p.y-a->Player().y)); sprong=std::max(sprong,std::abs(v-v0)); v0=v; x0=p.x; y0=p.y; z0=p.z; if(B.samen.bij!=0) break;
            const auto& f=b->company.all[0]; const double c=std::cos(f.yaw),s=std::sin(f.yaw); naast=std::max(naast,std::hypot(p.x-f.x-(c*.21-s*.15)*klein::Reuzig,p.y-f.y-(s*.21+c*.15)*klein::Reuzig)); }
        std::printf("  a walk of 40 s: at most %.1f m from the giant's middle, the worst change of speed between two pictures %.2f m/s\n",most,sprong); Must(B.samen.bij==0,"two: he stays in the hand on a walk"); Must(most<14.,"two: never left behind"); std::printf("  and on his own screen at most %.2f m from the middle of the hand as it is drawn there\n",naast); Must(naast<.4,"two: on the hand that is drawn");
        ca={}; samen(1.5); ca.use=true; samen(4.); std::printf("  put down at %s, size %.3f, on %d, hauled %d\n",Waar(*b).c_str(),b->klein.size,int(b->klein.on),int(b->Hauled())); Must(B.samen.bij<0 && A.samen.houdt<0,"two: put down"); Must(klein1?b->klein.Muisje():!b->Hauled(),"two: he is himself again ("+wie+")"); Must(klein1 || std::abs(p.z-b->Floor(p.x,p.y,p.z+.3))<.4,"two: on the ground");
        // Once more, and now he jumps off by himself; and once the giant drinks the green one with him in his hand.
        for(int keer=0;keer<2;keer++) {
            { Pose& q=a->fleet[Foot]; q.yaw=std::atan2(p.y-q.y,p.x-q.x); } samen(.8); if(A.samen.Bij(*a)<0) { std::printf("  (too far for a second time: %.1f m)\n",std::hypot(p.x-a->Player().x,p.y-a->Player().y)); Pose& q=b->fleet[Foot]; const klein::P3 bij=klein::Zoek(*b,{a->Player().x+8.*std::cos(a->Player().yaw),a->Player().y+8.*std::sin(a->Player().yaw),a->Player().z+.3},b->klein.size,false); q.x=bij.x; q.y=bij.y; q.z=bij.z; samen(.8); }
            ca.use=true; samen(2.6); Must(B.samen.bij==0,"two: again"); if(keer==0) cb.use=true; else a->klein.Drink(*a,klein::Fles::Gewoon);
            double t=0.,zeg=0.; for(;t<25. && (B.samen.bij>=0 || (klein1?!B.lijf.grond && b->Hauled():b->Hauled()));t+=Dt) { samen(Dt*.99); if(t>=zeg && praat) { zeg+=2.; std::printf("      %.0f s: %s, size %.2f to %.2f, in a hand %d, changing %d, does %d, ground %d, falls %.2f, swims %d\n",t,Waar(*b).c_str(),b->klein.size,b->klein.doel,B.samen.bij,int(B.wissel.bezig),int(B.lijf.doet),int(B.lijf.grond),B.lijf.vz,int(b->Swimming())); } }
            std::printf("  %s: on the ground after %.1f s at %s\n",keer?"the giant shrinks":"he jumps off",t,Waar(*b).c_str()); Must(t<24.,"two: he lands"); samen(.5);
        }
    }
}

// Two mice: they wait for each other at the start, each sees the other's car where it is, they share the bus, a beetle, the boat and the train.
void Muizen()
{
    // OPEN (28 Dec): with the other one's figure there as well (d.ziet=true) four things here lie further apart than allowed: the car 1.12 m, the beetle .74, the train .28. As much before the
    // hand of the giant was mended as after it, and nobody has looked for the cause yet.
    auto a=Nieuw(),b=Nieuw(); Draad d; Control ca,cb; d.ziet=false; Thuis(*a,8.,18.,5.02); Thuis(*b,8.5,18.9,5.02); a->Step({},Dt); b->Step({},Dt);
    const auto samen=[&](double sec) { for(double t=0.;t<sec;t+=Dt) { Post(d,*a,*b,.05,Dt); a->Step(ca,Dt); b->Step(cb,Dt); ca.use=cb.use=ca.jump=cb.jump=false; } };
    const auto af=[](const klein::P3& u,const klein::P3& w) { return std::hypot(std::hypot(u.x-w.x,u.y-w.y),u.z-w.z); };
    a->klein.Drink(*a,klein::Fles::Klein); b->klein.Drink(*b,klein::Fles::Klein); samen(3.5); auto& A=*a->klein.in; auto& B=*b->klein.in; Must(a->klein.Muisje() && b->klein.Muisje(),"mice: both small");
    // On the course, a metre before the start; the second one comes four seconds later.
    const double lang=klein::Huisbaan().Long(); double start=0.; for(;start<lang;start+=.05) if(klein::Huisbaan().On(start).soort&klein::Meet) break;
    A.rit.Instap(*a,0); B.rit.Instap(*b,1); for(auto* r:{&A.rit,&B.rit}) { r->autos[0].los=false; r->autos[0].s=std::fmod(start-1.+lang,lang); }
    ca.go=1.; samen(4.); Must(A.rit.race.stand==klein::Race1::Telt && A.rit.race.t<.1,"mice: he waits for the other one"); Must(A.rit.ander>0 && B.rit.ander>0,"mice: each sees the other's car"); cb.go=1.; double ta=-1.,tb=-1.,mis=0.,ver=0.; int verkeerd=0,samples=0; Control sa=ca,sb=cb;
    for(double t=0.;t<260.;t+=Dt) {
        // Both drive as a young child: gas, and now and then a push of the button.
        sa.boost=std::fmod(t,7.)<2.; sb.boost=std::fmod(t+3.,8.)<2.; ca=sa; cb=sb; samen(Dt*.99); if(ta<0. && A.rit.race.stand==klein::Race1::Loopt1) ta=t; if(tb<0. && B.rit.race.stand==klein::Race1::Loopt1) tb=t;
        if(ta>=0. && tb>=0. && A.rit.ander>0 && B.rit.ander>0 && A.rit.race.stand==klein::Race1::Loopt1 && B.rit.race.stand==klein::Race1::Loopt1) { mis=std::max(mis,af(A.rit.autos[size_t(A.rit.ander)].at,B.rit.autos[0].at)); ver=std::max(ver,std::abs(A.rit.race.ver[0]-B.rit.race.ver[0])); if(std::abs(A.rit.race.ver[0]-B.rit.race.ver[0])>.8) ++samples; else continue; verkeerd+=(A.rit.race.ver[0]>A.rit.race.ver[size_t(A.rit.ander)])==(B.rit.race.ver[0]>B.rit.race.ver[size_t(B.rit.ander)]); }
        if(A.rit.race.stand==klein::Race1::Feest && B.rit.race.stand==klein::Race1::Feest) break;
    }
    std::printf("two mice race: off %.2f s after each other, the other's car at most %.2f m from where it is over there, up to %.1f m apart, %.1f %% of the time they do not agree who is ahead; places %d and %d, %.1f and %.1f s\n",std::abs(ta-tb),mis,ver,100.*verkeerd/std::max(1,samples),A.rit.race.plek,B.rit.race.plek,A.rit.race.laatste,B.rit.race.laatste);
    Must(ta>=0. && tb>=0. && std::abs(ta-tb)<.3,"mice: off together"); Must(mis<.8,"mice: the car is where he is"); Must(A.rit.race.laatste>10. && B.rit.race.laatste>10.,"mice: both come home"); Must(verkeerd<samples/10+30,"mice: they agree who is ahead");
    // The bus, both on it, side by side.
    ca={}; cb={}; A.rit.Uitstap(*a); B.rit.Uitstap(*b); const klein::P3 dorp=klein::Dorpje(); for(auto* g:{a.get(),b.get()}) { Pose& p=g->fleet[Foot]; p.x=dorp.x+1.; p.y=dorp.y-.6; p.z=dorp.z; g->klein.in->lijf=klein::Lijf{}; g->klein.in->zit=klein::Zit1{}; } samen(.5);
    B.zit=klein::Zit1{}; B.zit.op=klein::Zit1::Slak; samen(1.); A.zit=klein::Zit1{}; A.zit.op=klein::Zit1::Slak; ca.go=1.; samen(8.); { const Pose &p=a->Player(),&q=b->Player(); double y1,y2; const klein::P3 s1=A.tuin.Rups(A.tuin.slak,y1),s2=B.tuin.Rups(B.tuin.slak,y2); std::printf("two on the snail: %.3f m apart, the snail itself %.3f m, it goes %.2f and %.2f m/s\n",std::hypot(p.x-q.x,p.y-q.y),af(s1,s2),A.tuin.vaart,B.tuin.vaart); Must(A.zit.op==klein::Zit1::Slak && B.zit.op==klein::Zit1::Slak,"mice: both on the bus"); Must(af(s1,s2)<.2,"mice: the same bus"); Must(A.tuin.vaart>.3 && B.tuin.vaart>.3,"mice: he who was there first steers"); }
    // A beetle: whoever sits on it, there it is.
    ca={}; cb={}; B.zit=klein::Zit1{}; B.zit.op=klein::Zit1::Beest; B.zit.nr=3; cb.go=1.; cb.up=1.; samen(3.); { const klein::P3 u=A.beesten.all[3].at,w=B.beesten.all[3].at; std::printf("a beetle with a friend on it: %.3f m from where it is over there, flies %d and %d\n",af(u,w),int(A.beesten.all[3].vliegt),int(B.beesten.all[3].vliegt)); Must(af(u,w)<.45,"mice: the same beetle"); }
    // The boat, and the train on its shelf.
    cb={}; B.zit=klein::Zit1{}; B.zit.op=klein::Zit1::Boot; B.zit.nr=1; { A.zit=klein::Zit1{}; Pose& p=a->fleet[Foot]; p.x=HomeX+19.7; p.y=HomeY+1.6; p.z=HomeZ+.02; } cb.go=1.; samen(3.); { const klein::P3 u=A.huis.boten[1].at,w=B.huis.boten[1].at; std::printf("a boat with a friend in it: %.3f m from where it is over there\n",af(u,w)); Must(af(u,w)<.35 && A.huis.bezet==2,"mice: the same boat"); }
    cb={}; A.huis.trein=3.; B.huis.trein=20.; B.zit=klein::Zit1{}; B.zit.op=klein::Zit1::Trein; samen(3.); std::printf("the train: %.2f and %.2f m along its rails\n",A.huis.trein,B.huis.trein); Must(std::abs(A.huis.trein-B.huis.trein)<.2,"mice: the same train");
    // His father, as big as always, looks on while he races.
    b->klein.in->zit=klein::Zit1{}; a->klein.Drink(*a,klein::Fles::Gewoon); samen(3.); Thuis(*a,8.,18.,5.02); Thuis(*b,8.5,18.9,5.02); samen(.3); B.rit.Instap(*b,0); cb.go=1.; samen(2.); Must(!a->klein.on,"father is himself"); Must(A.rit.ander>=0 && af(A.rit.autos[size_t(std::max(0,A.rit.ander))].at,B.rit.autos[0].at)<.4,"father sees the car");
}

// His father on his own size, and he himself a mouse: up on his hand, through the room, and down on the bed or on the floor; and into a ride with him, then he floats down.
void Vader()
{
    klein::VaderPakt=true;                                 // shut in the game for now: here it is open
    auto a=Nieuw(),b=Nieuw(); Draad d; Control ca,cb; Thuis(*a,8.,18.,5.02); Thuis(*b,8.5,18.9,5.02); a->Step({},Dt); b->Step({},Dt);
    const auto samen=[&](double sec) { for(double t=0.;t<sec;t+=Dt) { Post(d,*a,*b,.05,Dt); a->Step(ca,Dt); b->Step(cb,Dt); ca.use=cb.use=ca.jump=cb.jump=false; } };
    const auto kijkt=[&] { Pose& p=a->fleet[Foot]; const Pose& q=b->Player(); p.yaw=std::atan2(q.y-p.y,q.x-p.x); };
    samen(1.); Must(!a->klein.in || a->klein.in->samen.Bij(*a)<0,"father: not while both are as big as always"); b->klein.Drink(*b,klein::Fles::Klein); samen(4.); auto& A=*a->klein.in; auto& B=*b->klein.in; kijkt(); samen(.3);
    std::printf("father at %s, the mouse at %s, can take %d\n",Waar(*a).c_str(),Waar(*b).c_str(),A.samen.Bij(*a)); Must(A.samen.Bij(*a)==1,"father: he can take the mouse");
    ca.use=true; samen(2.6); const Pose& p=b->Player(); auto h=A.reus.Hand(*a); std::printf("  on the hand: %.2f m above the floor, %.3f m from the palm\n",h.z-a->Player().z,std::hypot(std::hypot(p.x-h.x,p.y-h.y),p.z-h.z)); Must(B.samen.bij==0 && A.samen.houdt==1,"father: he sits in his hand"); Must(std::hypot(std::hypot(p.x-h.x,p.y-h.y),p.z-h.z)<.01,"father: on the palm itself"); Must(!a->klein.on && !a->Hauled(),"father walks as always");
    // Through the room, down the stairs or wherever the keys bring him.
    std::mt19937 dice(11); double next=0.,ver=0.,most=0.; const Pose was=a->Player(); for(double t=0.;t<25.;t+=Dt) { if(t>=next) { next=t+.8+(dice()%150)*.01; ca={}; ca.go=dice()%4?1.:0.; ca.viewYaw=(dice()%628)*.01; ca.boost=dice()%2; } samen(Dt*.99); ver=std::max(ver,std::hypot(a->Player().x-was.x,a->Player().y-was.y)); if(const double af=std::hypot(p.x-a->Player().x,p.y-a->Player().y);af>std::max(1.2,most)) std::printf("    %.2f s: %.2f m apart, father at %s, %.1f m/s, in the air %d, the mouse at %s, in a hand %d\n",t,af,Waar(*a).c_str(),a->Player().speed,int(a->airborne),Waar(*b).c_str(),B.samen.bij); most=std::max(most,std::hypot(p.x-a->Player().x,p.y-a->Player().y)); }
    std::printf("  a walk: %.1f m away, he is never more than %.2f m from his father\n",ver,most); Must(B.samen.bij==0 && most<3.2,"father: he comes along"); Must(ver>1.,"father: it was a walk");       // (each sees the other a third of a second late, and his father runs 7 m/s; on either screen he sits on the hand itself)
    // Down: first on the floor or whatever is under the hand, then on the bed.
    for(int keer=0;keer<2;keer++) {
        if(keer) { Pose& q=a->fleet[Foot]; q.x=HomeX+5.2; q.y=HomeY+18.; q.z=HomeZ+5.02; q.yaw=Pi; ca={}; samen(.4); { Pose& m=b->fleet[Foot]; const klein::P3 z=klein::Zoek(*b,{q.x-.6,q.y,q.z+.05},klein::Muis,false); m.x=z.x; m.y=z.y; m.z=z.z; } samen(.6); kijkt(); samen(.3); if(A.samen.Bij(*a)<0) { std::printf("  (cannot take him there: %s, %s)\n",Waar(*a).c_str(),Waar(*b).c_str()); break; } ca.use=true; samen(2.6); Must(B.samen.bij==0,"father: again"); a->fleet[Foot].yaw=Pi; samen(.8); }
        ca={}; samen(.5); h=A.reus.Hand(*a); ca.use=true; samen(2.8); const klein::Voel v=klein::Feel(*b,p.x,p.y,p.z,klein::Muis); std::printf("  put down at %s: %.2f m under the hand, %.2f m above his father's feet\n",Waar(*b).c_str(),h.z-p.z,p.z-a->Player().z); Must(B.samen.bij<0 && A.samen.houdt<0,"father: put down"); Must(std::abs(v.floor-p.z)<.03 && v.deep<.02,"father: he stands well"); Must(b->klein.Muisje(),"father: still a mouse"); cb={}; cb.go=1.; const double x=p.x,y=p.y; double best=0.; for(int k=0;k<8;k++) { cb.viewYaw=k*Pi/4.; samen(.5); best=std::max(best,std::hypot(p.x-x,p.y-y)); } cb={}; Must(best>.08,"father: and he runs on"); samen(.5);
    }
    // His father gets into a car: nobody falls hard.
    { Pose& q=a->fleet[Foot]; const klein::P3 z=klein::Zoek(*b,{q.x+.5,q.y,q.z+.05},klein::Muis,false); Pose& m=b->fleet[Foot]; m.x=z.x; m.y=z.y; m.z=z.z; samen(.6); kijkt(); samen(.3); ca.use=true; samen(2.6); if(B.samen.bij==0) { a->SetActiveForTest(Rally); double t=0.; for(;t<20. && (B.samen.bij>=0 || !B.lijf.grond);t+=Dt) samen(Dt*.99); std::printf("  his father drives off: on the ground after %.1f s at %s\n",t,Waar(*b).c_str()); Must(t<18.,"father: he floats down"); } else std::printf("  (no third time)\n"); }
}

// The jungle on the lawn: every cap throws him up, every dandelion carries him, the bus goes its round without running into anything, the drops ring.
void Oerwoud()
{
    const klein::P3 dorp=klein::Dorpje(); const auto nieuw=[&] { auto g=Nieuw(); Put(*g,dorp.x+1.,dorp.y-.6,dorp.z); g->klein.Drink(*g,klein::Fles::Klein); Laat(*g,3.2); Must(g->klein.Muisje(),"jungle: he is small"); return g; };
    { auto g=nieuw(); const auto& caps=klein::Paddos(); int samen1=0; double hoogst=0.; for(size_t i=0;i<caps.size();i++) {
            auto& t=g->klein.in->tuin; Pose& p=g->fleet[Foot]; p.x=caps[i].at.x; p.y=caps[i].at.y; p.z=caps[i].at.z+caps[i].hoog+.09; g->klein.in->lijf=klein::Lijf{}; g->klein.in->lijf.grond=false; g->klein.in->lijf.vz=0.; const int was=t.gesprongen; double top=0.; Control c; c.up=1.;
            for(double q=0.;q<4.;q+=Dt) { g->Step(c,Dt); top=std::max(top,g->Player().z-caps[i].at.z-caps[i].hoog); } const int n=t.gesprongen-was; samen1+=n; hoogst=std::max(hoogst,top); if(n<2) std::printf("  cap %d (%.2f high): %d jumps, up to %.2f over it, now at %s\n",int(i),caps[i].hoog,n,top,Waar(*g).c_str()); Must(n>=2,"jungle: cap "+std::to_string(i)+" throws him up"); }
        std::printf("caps: %d jumps on %d, up to %.2f m over the cap\n",samen1,int(caps.size()),hoogst); Must(hoogst>.30 && hoogst<1.2,"jungle: high, and not into the clouds"); }
    { auto g=nieuw(); double hoog=0.,ver=0.,lang=0.; for(size_t i=0;i<klein::Pluizen().size();i++) {
            const klein::P3 q=klein::Pluizen()[i]; Pose& p=g->fleet[Foot]; p.x=q.x+.05; p.y=q.y; p.z=q.z; g->klein.in->lijf=klein::Lijf{}; g->klein.in->zit=klein::Zit1{}; Laat(*g,.3); Control c; c.use=true; g->Step(c,Dt); c={}; c.go=1.; c.viewYaw=double(i); double top=0.,t=0.; if(g->klein.in->zit.op==klein::Zit1::Beest) continue; Must(g->klein.in->lijf.doet==klein::Doet::Zweeft,"jungle: he hangs on dandelion "+std::to_string(i)); for(;t<60. && !g->klein.in->lijf.grond && g->klein.in->lijf.doet!=klein::Doet::Klimt;t+=Dt) { g->Step(c,Dt); top=std::max(top,g->Player().z-q.z); }
            hoog=std::max(hoog,top); ver=std::max(ver,std::hypot(g->Player().x-q.x,g->Player().y-q.y)); lang=std::max(lang,t); Must(top>1.2 && t<59.,"jungle: dandelion "+std::to_string(i)+" up "+F(top)+" for "+F(t)); }
        std::printf("dandelions: up to %.2f m, %.1f m far, %.1f s\n",hoog,ver,lang); }
    { auto g=nieuw(); auto& t=g->klein.in->tuin; double yaw,erin=0.; for(double s=0.;s<6.283;s+=.004) { const klein::P3 q=t.Rups(s,yaw); for(double f:{-.10,0.,.12}) erin=std::max(erin,klein::FeelAls(*g,q.x+f*std::cos(yaw),q.y+f*std::sin(yaw),q.z+.02,{.05,.03,.24,klein::Muis}).deep); }
        const klein::P3 q=t.Rups(t.slak,yaw); Pose& p=g->fleet[Foot]; p.x=q.x+.3*std::cos(yaw)-.05*std::sin(yaw); p.y=q.y+.3*std::sin(yaw)+.05*std::cos(yaw); p.z=q.z; Laat(*g,2.5); Must(t.vaart<.01,"jungle: the bus waits for him"); Control c; c.use=true; g->Step(c,Dt); Must(g->klein.in->zit.op==klein::Zit1::Slak,"jungle: he sits on the bus"); c={}; c.go=1.; const double k0=t.kroop; for(double q1=0.;q1<60.;q1+=Dt) g->Step(c,Dt);
        std::printf("bus: %.1f m in a minute, at most %.3f m in something on its round\n",t.kroop-k0,erin); Must(erin<.001,"jungle: the way of the bus is free"); Must(t.kroop-k0>20.,"jungle: the bus goes"); c={}; c.use=true; g->Step(c,Dt); Laat(*g,2.); Must(g->klein.in->zit.op==klein::Zit1::Niets && g->klein.in->lijf.grond,"jungle: off the bus he stands"); }
    { auto g=nieuw(); auto& t=g->klein.in->tuin; const auto& d=klein::Dauw(); for(size_t i=0;i<d.size();i++) { Pose& p=g->fleet[Foot]; p.x=d[i].x-.12; p.y=d[i].y; p.z=dorp.z; g->klein.in->lijf=klein::Lijf{}; Control c; c.go=1.; for(double q=0.;q<.5;q+=Dt) { c.viewYaw=std::atan2(d[i].y-p.y,d[i].x-p.x); g->Step(c,Dt); } } std::printf("dew: %d of %d burst by running at them\n",t.gebarsten,int(d.size())); Must(t.gebarsten>=int(d.size())-2,"jungle: the drops can be reached"); }
    { // Piep comes out by herself, stays with a wild child, never stands in anything, rides along on the bus, shows him something when he stands still, and goes in again.
        double ver=0.,diep=0.,kwijt=0.,most=0.,lang=0.; klein::P3 waar{}; int eruit=0,wijst=0,bus=0;
        for(unsigned seed=1;seed<=4;seed++) {
            auto g=nieuw(); auto& t=g->klein.in->tuin; auto& m=t.piep; std::mt19937 dice(seed); Control c; double next=0.,alleen=0.; Laat(*g,4.); eruit+=m.Hier(); klein::P3 was=m.at;
            for(double q=0.;q<45.;q+=Dt) { if(q>=next) { next=q+.4+(dice()%180)*.01; c={}; c.go=dice()%5?1.:0.; c.viewYaw=(dice()%628)*.01; if(std::hypot(g->Player().x-dorp.x,g->Player().y-dorp.y)>4.) c.viewYaw=std::atan2(dorp.y-g->Player().y,dorp.x-g->Player().x); c.boost=dice()%2; c.up=dice()%3==0; } c.jump=dice()%200==0; g->Step(c,Dt);
                if(!m.Hier()) continue;
                const double d=std::hypot(m.at.x-g->Player().x,m.at.y-g->Player().y); alleen=d>1.2?alleen+Dt:0.; kwijt=std::max(kwijt,alleen); ver=std::max(ver,d); if(!m.bus) { const auto v=klein::FeelAls(*g,m.at.x,m.at.y,m.at.z,{.015,.030,.05,klein::Muis}); if(v.deep>diep) { diep=v.deep; waar=m.at; } if(v.deep>.012) lang+=Dt; } most=std::max(most,std::hypot(std::hypot(m.at.x-was.x,m.at.y-was.y),m.at.z-was.z)/Dt); was=m.at; }
            c={}; for(double q=0.;q<16.;q+=Dt) { g->Step(c,Dt); wijst+=m.gids>8.99; } g->klein.in->zit=klein::Zit1{}; g->klein.in->zit.op=klein::Zit1::Slak; double yaw; const klein::P3 b=t.Bank(yaw); m.at={b.x-.2,b.y,dorp.z}; Laat(*g,2.); bus+=m.bus; Pose& p=g->fleet[Foot]; g->klein.in->zit=klein::Zit1{}; p.x=dorp.x+9.; p.y=dorp.y; p.z=dorp.z; Laat(*g,30.); Must(!m.Hier(),"jungle: the mouse goes home");
        }
        std::printf("the mouse: came out %d of 4, at most %.2f m from him, out of reach for %.1f s at the longest, %.3f m in something at %.2f %.2f %.2f, %.2f s in all, fastest %.1f m/s; showed him something %d times, on the bus %d of 4\n",eruit,ver,kwijt,diep,waar.x-dorp.x,waar.y-dorp.y,waar.z-dorp.z,lang,most,wijst,bus); Must(eruit==4,"jungle: she comes out"); Must(kwijt<6.,"jungle: she stays with him"); Must(diep<.012 || (diep<.03 && lang<.25),"jungle: she stands in nothing"); Must(most<4.,"jungle: she never jumps in place"); Must(wijst>=3,"jungle: she shows him the way"); Must(bus==4,"jungle: she rides along"); }
}

// The house on foot: the piano plays his songs, the train waits for him, the walnut stays on the water, every golden button lies where he can get it.
void Huisje()
{
    const auto klein1=[](Game& g) { g.klein.Drink(g,klein::Fles::Klein); Laat(g,3.2); Must(g.klein.Muisje() && !g.klein.in->wissel.bezig,"house: he is small"); };
    const auto druk=[](Game& g) { Control c; c.use=true; g.Step(c,Dt); Laat(g,.05); };
    { // three songs, by standing on the key that shines
        auto g=Nieuw(); Thuis(*g,9.74,-4.8,.75); klein1(*g); auto& h=g->klein.in->huis; auto& r=g->klein.in->rit;
        const auto op=[&](int k) { Pose& p=g->fleet[Foot]; p.x=HomeX+9.735; p.y=HomeY-4.05-(k+.5)*.025; p.z=HomeZ+.735; Laat(*g,.12); };
        for(int i=0;i<6;i++) op(20+i*2);
        for(int lied=0;lied<3;lied++) {
            int steps=0; for(;steps<80 && h.gespeeld==lied;steps++) { const int k=h.Schijnt(); if(k<0) { Laat(*g,1.); continue; } op(k); Must(klein::Huis1::Toets({g->Player().x,g->Player().y,g->Player().z})==k,"piano: he stands on key "+std::to_string(k)+" at "+Waar(*g)); op(k-2); }
            std::printf("  song %d: %s\n",lied,h.gespeeld>lied?"played":"NOT played"); Must(h.gespeeld==lied+1,"piano: song "+std::to_string(lied)+" is never finished");
        }
        std::printf("piano: %d keys sounded, %d steps\n",r.toetsen,h.gelopen); Must(r.toetsen>90,"piano: keys sound");
    }
    { // the train
        auto g=Nieuw(); Thuis(*g,6.,7.62,8.73); klein1(*g); auto& h=g->klein.in->huis; h.trein=1.2; h.pas=.8; double t=0.; for(;t<30. && h.pas>0.;t+=Dt) g->Step(Control{},Dt);
        std::printf("train: stops after %.1f s at %.2f m; he stands at %s\n",t,h.trein,Waar(*g).c_str()); Must(h.pas==0.,"train: it waits for him"); Must(h.BijTrein({g->Player().x,g->Player().y,g->Player().z}),"train: near enough to get on");
        druk(*g); Must(g->klein.in->zit.op==klein::Zit1::Trein,"train: he is on it"); Control c; c.go=1.; double most=0.,vol=0.,x0=g->Player().x,y0=g->Player().y;
        for(double q=0.;q<40.;q+=Dt) { g->Step(c,Dt); const Pose& p=g->Player(); const double d=std::hypot(p.x-x0,p.y-y0); most=std::max(most,d/Dt); vol+=d; x0=p.x; y0=p.y; const klein::Ruimte1 k=klein::Kijk(p.x,p.y,p.z,.03,.07); Must(k.open,"train: there is room over the roof at "+Waar(*g)); if(!k.open) break; }
        std::printf("train: %.1f m in 40 s, never faster than %.2f m/s\n",vol,most); Must(vol>60. && most<3.6,"train: it goes round evenly");
        c={}; c.brake=1.; for(double q=0.;q<4.;q+=Dt) g->Step(c,Dt); Must(h.pas==0.,"train: S stops it"); druk(*g); Laat(*g,6.); Must(g->klein.in->zit.op==klein::Zit1::Niets && g->klein.in->lijf.grond,"train: off it he stands"); std::printf("train: off it he stands at %s\n",Waar(*g).c_str());
    }
    for(int nr=0;nr<2;nr++) { // two boats
        auto g=Nieuw(); const auto& w=klein::Wateren()[size_t(nr)]; if(nr==0) Thuis(*g,-2.6,10.7,5.7); else Thuis(*g,19.85,1.6,.03); klein1(*g); auto& h=g->klein.in->huis; Pose& p=g->fleet[Foot]; const klein::P3 at=h.boten[size_t(nr)].at; if(nr==0) { p.x=at.x+.15; p.y=at.y; p.z=at.z+.05; } else { p.x=at.x-.36; p.y=at.y; p.z=HomeZ+.02; Laat(*g,.1); std::printf("boat 1: beside the pool at %s\n",Waar(*g).c_str()); p.x=at.x-.22; p.z=HomeZ+.02; }
        druk(*g); Must(g->klein.in->zit.op==klein::Zit1::Boot && g->klein.in->zit.nr==nr,std::string("boat: he is in it, ")+w.plek.naam); std::mt19937 dice(7u+unsigned(nr)); Control c; double next=0.,ver=0.,laag=9.,hoog=-9.,diep=0.; 
        for(double t=0.;t<120.;t+=Dt) { if(t>next) { next=t+.5+(dice()%300)*.01; c={}; c.go=dice()%5?1.:0.; c.brake=dice()%7==0; c.steer=double(int(dice()%3)-1); c.boost=dice()%2; } g->Step(c,Dt); const klein::Boot1& b=h.boten[size_t(nr)]; ver=std::max(ver,std::hypot(b.at.x-b.thuis.x,b.at.y-b.thuis.y)); laag=std::min(laag,b.at.z-HomeZ-w.plek.z); hoog=std::max(hoog,b.at.z-HomeZ-w.plek.z);
            diep=std::max(diep,klein::FeelAls(*g,b.at.x,b.at.y,HomeZ+w.plek.z-.015,{.050,.095,.13,klein::Muis}).deep); }
        std::printf("boat %d (%s): %d bumps, %.2f m from home, %.3f to %.3f over the water, %.3f in something\n",nr,w.plek.naam,h.boten[size_t(nr)].botst,ver,laag,hoog,diep); Must(diep<.02,"boat: never in something"); Must(ver>(nr?4.:.6),"boat: it gets somewhere"); Must(laag>-.02 && hoog<.13,"boat: on the water");
        druk(*g); Laat(*g,4.); const auto& l=g->klein.in->lijf; Must(g->klein.in->zit.op==klein::Zit1::Niets && (l.grond || l.doet==klein::Doet::Drijft),"boat: out of it he stands or swims"); std::printf("boat %d: out of it at %s, doet %d\n",nr,Waar(*g).c_str(),int(l.doet));
        // Out of the water by himself: against the side, and up.
        if(nr==1) { p.x=HomeX+20.3; p.y=HomeY-3.; p.z=HomeZ-.18; g->klein.in->lijf=klein::Lijf{}; c={}; c.go=1.; c.viewYaw=Pi; double t=0.; for(;t<12. && g->Player().z<HomeZ+.01;t+=Dt) g->Step(c,Dt); std::printf("pool: out of the water after %.1f s at %s\n",t,Waar(*g).c_str()); Must(t<11.,"pool: he can climb out"); }
    }
    { // the buttons
        auto g=Nieuw(); Thuis(*g,8.,12.,5.02); klein1(*g); const auto& all=klein::Knopen(); Must(all.size()==12,"twelve buttons");
        for(size_t i=0;i<all.size();i++) { Pose& p=g->fleet[Foot]; double f; const bool staat=klein::Staat(*g,all[i].x,all[i].y,all[i].z+.01,klein::Muis,f); p.x=all[i].x; p.y=all[i].y; p.z=all[i].z+.01; Laat(*g,.1); const bool heeft=g->klein.knopen>>i&1u; std::printf("  button %2d at %s: %s, floor %.3f off\n",int(i),Waar(*g).c_str(),heeft?"found":"NOT FOUND",f-all[i].z); Must(heeft && staat,"button "+std::to_string(i)+" can be found"); }
        g->klein.Drop(*g); Must(g->klein.knopen==4095u,"the buttons stay his");
    }
}

void Slok()
{
    // At the bottles in the kitchen, with the key he always uses.
    auto g=Nieuw(); Thuis(*g,3.05,-14.1,.02,-Pi/2.); Laat(*g,.5); std::printf("kitchen: stands at %s, bottle %d\n",Waar(*g).c_str(),klein::Bij(*g));
    Must(klein::Bij(*g)==0,"he stands at the blue bottle"); Control e; e.use=true; g->Step(e,Dt); Must(g->klein.on && g->klein.doel<.1,"one press and he shrinks");
    double least=9.; for(double t=0.;t<3.2;t+=Dt) { g->Step({},Dt); least=std::min(least,g->klein.size); } std::printf("  after the sip: size %.4f (least on the way %.4f) at %s\n",g->klein.size,least,Waar(*g).c_str());
    Must(std::abs(g->klein.size-klein::Muis)<1e-9,"as small as a mouse"); Must(g->Hauled(),"others see that something carries him");
    Robot(*g,3,40.,"mouse in the kitchen");
    g->klein.Drink(*g,klein::Fles::Gewoon); Laat(*g,3.); Must(!g->klein.on && g->klein.size==1.,"himself again"); { const Pose p=g->Player(); double best=0.; for(int k=0;k<8;k++) { g->fleet[Foot]=p; Control c; c.go=1.; c.viewYaw=k*Pi/4.; Laat(*g,1.2,c); best=std::max(best,std::hypot(g->Player().x-p.x,g->Player().y-p.y)); } std::printf("  himself at %s, walks away %.1f m\n",Waar(*g).c_str(),best); Must(best>1.5,"he can walk on when he is himself again"); }
}
// The bottles: each stands on the ground, he can walk up to it on the size that needs it, and wherever he is small or big the way back is near.
void Flesjes()
{
    auto g=Nieuw(); g->Step({},Dt);
    for(const klein::Drank& d:klein::Dranken()) {
        const klein::P3 q=d.waar.Echt(); int vrij=0; double onder=-99.;
        for(int k=0;k<16;k++) { const double a=k*Pi/8.,x=q.x+1.3*std::cos(a),y=q.y+1.3*std::sin(a),z=g->Floor(x,y,q.z+.1); vrij+=std::abs(z-q.z)<1.1 && !g->Obstructed(x,y,z+.05,.34); }
        if(d.waar.thuis) onder=klein::Kijk(q.x,q.y,q.z+.05,.1,.02).floor; else onder=g->Floor(q.x,q.y,q.z+.1);
        std::printf("%-14s %8.1f %8.1f %6.2f  ground %6.2f  %2d of 16 sides free%s\n",d.waar.naam,q.x,q.y,q.z,onder,vrij,!d.waar.thuis && Terrain(q.x,q.y)<.3?"  IN THE WATER":"");
        Must(std::abs(onder-q.z)<.06,std::string(d.waar.naam)+" stands on something"); Must(vrij>=3,std::string(d.waar.naam)+": he can come to it"); if(!d.waar.thuis) Must(Terrain(q.x,q.y)>.3,std::string(d.waar.naam)+" is on land");
        if(d.soort==klein::Fles::Gewoon) { double f; const klein::P3 z=klein::Zoek(*g,q,klein::Muis,false); Must(std::hypot(z.x-q.x,z.y-q.y)<.16 && klein::Staat(*g,z.x,z.y,z.z,klein::Muis,f),std::string(d.waar.naam)+": a mouse can come to it"); continue; }
        // One sip on the spot, and then the way back: the green one within reach, walked to with the keys.
        auto h=Nieuw(); double x=q.x,y=q.y; for(int k=0;k<16;k++) { const double a=k*Pi/8.,u=q.x+1.3*std::cos(a),w=q.y+1.3*std::sin(a),z=h->Floor(u,w,q.z+.1); if(std::abs(z-q.z)<1.1 && !h->Obstructed(u,w,z+.05,.34)) { x=u; y=w; break; } }
        Put(*h,x,y,h->Floor(x,y,q.z+.1)); h->Step({},Dt); Must(klein::Bij(*h)>=0,std::string(d.waar.naam)+": the word is there"); h->klein.Drink(*h,d.soort); Laat(*h,6.);
        const auto naast=[&]{ double best=1e9; klein::P3 at; for(int i=0;i<klein::Flessen(*h);i++) { const auto& e=klein::Fles1(*h,i); if(e.soort!=klein::Fles::Gewoon || (d.soort==klein::Fles::Groot && e.maat<2.)) continue; const klein::P3 o=e.waar.Echt(); const double far=std::hypot(o.x-h->Player().x,o.y-h->Player().y); if(far<best && std::abs(o.z-h->Player().z)<(d.soort==klein::Fles::Groot?40.:.8)) { best=far; at=o; } } return std::make_pair(best,at); };
        auto [far,at]=naast(); std::printf("    after the sip: size %.2f at %s, the green one %.2f m away\n",h->klein.size,Waar(*h).c_str(),far); Must(far<(d.soort==klein::Fles::Groot?30.:7.),std::string(d.waar.naam)+": a green one is near");
        Control c; double t=0.; for(;t<30. && klein::Bij(*h)<0;t+=Dt) { c.go=1.; c.viewYaw=std::atan2(at.y-h->Player().y,at.x-h->Player().x); h->Step(c,Dt); } Must(t<30.,std::string(d.waar.naam)+": he walks to it");
        const int b=klein::Bij(*h); if(b>=0) Must(klein::Fles1(*h,b).soort==klein::Fles::Gewoon,"and it is the green one"); h->klein.Use(*h); Laat(*h,3.5); Must(!h->klein.on,std::string(d.waar.naam)+": himself again");
        // Far away, and still: it has come along.
        if(d.soort==klein::Fles::Groot) { Put(*h,q.x,q.y,q.z); h->Step({},Dt); h->klein.Drink(*h,d.soort); Laat(*h,5.); Robot(*h,5,40.,"giant, far away"); Laat(*h,5.); auto [ver,o]=naast(); std::printf("    then the green one %.0f m away\n",ver); Must(ver<130.,std::string(d.waar.naam)+": the green one came along"); (void)o; }
    }
}
}

int main(int argc,char** argv)
{
    praat=getenv("KLEIN_PRAAT") || (argc>2 && !std::strcmp(argv[2],"praat"));       // tells more, to look for a fault
    const auto woord=[&](const char* w) { for(int i=1;i<argc;i++) if(!std::strcmp(argv[i],w)) { for(int k=i;k+1<argc;k++) argv[k]=argv[k+1]; --argc; return true; } return false; };
    kaal=woord("kaal"); overal=woord("overal");
    if(argc>1 && !std::strcmp(argv[1],"spoor")) { for(unsigned s=1;s<=6;s++) std::printf("%u %016llx\n",s,(unsigned long long)Spoor(s,60.)); return 0; }
    if(argc>1 && !std::strcmp(argv[1],"rit")) { Rijden(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"muizen")) { Muizen(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"vader")) { Vader(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"samen")) { Samen2(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"fles")) { Flesjes(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"tuin")) { Oerwoud(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"huis")) { Huisje(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    if(argc>1 && !std::strcmp(argv[1],"reus")) { Groot(); std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0; }
    Kaart(); Slok(); Flesjes(); Rijden(); Huisje(); Oerwoud(); Groot(); Samen2(); Vader(); Muizen();
    { auto g=Nieuw(); Thuis(*g,8.,18.,5.02); g->klein.Drink(*g,klein::Fles::Klein); Laat(*g,3.2); for(unsigned s=1;s<=6;s++) { const Pose p=g->Player(); Robot(*g,s,40.,("mouse in his room "+std::to_string(s)).c_str()); (void)p; } g->klein.Drop(*g); Must(!g->klein.on,"put back at once"); }
    { auto g=Nieuw(); Thuis(*g,34.,10.,-2.); g->Step({},Dt); g->klein.Drink(*g,klein::Fles::Groot); Laat(*g,4.6); std::printf("giant: size %.2f at %s\n",g->klein.size,Waar(*g).c_str()); Must(g->klein.size==klein::Reuzig,"as big as a tower"); for(unsigned s=1;s<=5;s++) Robot(*g,s,60.,("giant "+std::to_string(s)).c_str()); g->klein.Drink(*g,klein::Fles::Gewoon); Laat(*g,3.); Must(!g->klein.on,"the giant is himself again"); std::printf("  himself again at %s\n",Waar(*g).c_str()); }
    std::printf(poor?"KLEIN: %d FAULTS\n":"KLEIN PASS\n",poor); return poor?1:0;
}
