// The block car and the block robot (IslandBlokRit.cpp): what a child does with them. Up and down over blocks as over kerbs and with a calm lens; full speed into a wall of blocks and nobody
// is thrown out; the road over the sea, up into the sky and gone again behind him; the one folds out into the other on land, on the water and in the air, and says no in a tunnel;
// the robot walks, jumps, digs, throws, dances. And a wild child for hours.      BlokRit [wild <hours> <seed>] [spoor]
#include "IslandSim.h"
#include "IslandBlokWereld.h"
#include "IslandAtlas.h"
#include "IslandView.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <memory>
#include <random>
#include <string>
using namespace island;
namespace
{
int slecht=0; bool spoor=false;
void Must(bool goed,const std::string& wat,const std::string& hoe="") { std::printf("  %s %s%s%s\n",goed?"ok   ":"FAIL ",wat.c_str(),hoe.empty()?"":": ",hoe.c_str()); std::fflush(stdout); slecht+=!goed; }
template<class... A> std::string S(const char* f,A... a) { char b[400]; std::snprintf(b,sizeof b,f,double(a)...); return b; }
constexpr double Dt=1./60.,Pi=3.14159265358979;
const char* const Auto=blok::Rit::Wagen; const char* const Robot=blok::Rit::Robot;
double Om(double a) { return std::remainder(a,2.*Pi); }
bool Boven(double x,double y) { return blok::Eiland::Boven(x,y,0.); }
Pose& In(Game& g,const char* wat,double x,double y,double z,double yaw)
{
    g.model[Garage]=FindModel(wat); g.present[Garage]=true; Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.SetActiveForTest(Garage); g.airborne=false; g.crash.condition[Garage]=1.; g.Step({},Dt); return p;
}
// His lens, and how rough it goes: the bend in the path of the eye, and how fast it turns.
struct Oog
{
    sight::Chase chase; bool eerst=true; sight::Lens was{},wasWas{}; double schok=0.,draait=0.,knik=0.,zak=1.e9,ver=0.; int n=0,diep=0;
    void Kijk(Game& g,const Control& c,double dt=Dt)
    {
        chase.given=c; sight::Scene s; s.cut=eerst; const sight::Lens l=chase.Follow(g,s,dt); const Pose& p=g.Player();
        if(n>1) {
            const double ax=l.eye.x-2.*was.eye.x+wasWas.eye.x,ay=l.eye.y-2.*was.eye.y+wasWas.eye.y,az=l.eye.z-2.*was.eye.z+wasWas.eye.z; schok=std::max(schok,std::sqrt(ax*ax+ay*ay+az*az)/dt/dt);
            draait=std::max(draait,std::abs(Om(l.yaw-was.yaw))/dt); knik=std::max(knik,std::abs(l.pitch-was.pitch)/dt);
        }
        zak=std::min(zak,l.eye.z-p.z); ver=std::max(ver,std::hypot(l.eye.x-p.x,l.eye.y-p.y)); eerst=false; wasWas=was; was=l; ++n; if(eerst) n=0;
        if(blok::Eiland::Boven(l.eye.x,l.eye.y,0.) && g.blokken.in && g.blokken.in->g.Vast(int(l.eye.x-blok::HoekX),int(l.eye.y-blok::HoekY),int(l.eye.z-blok::Onder))) ++diep;
    }
};
void Tik(Game& g,const Control& c,double tijd) { for(double t=0.;t<tijd;t+=Dt) g.Step(c,Dt); }
void Druk(Game& g,double daarna=2.6) { Control c; c.horn=true; g.Step(c,Dt); Tik(g,{},daarna); }
// An empty piece of his own island, flat, with his own blocks on it.
struct Plein { double x,y; int i,j; int hoog; };
Plein Leeg(Game& g)
{
    // A field far up in the air, so that nothing of the island is in the way: 60 by 24 blocks.
    blok::Wereld& w=g.blokken.Echt(); const int i0=100,j0=20,k=46; for(int j=0;j<24;j++) for(int i=0;i<70;i++) { w.g.Zet(i0+i,j0+j,k,blok::SteenGlad); for(int h=1;h<14;h++) w.g.Zet(i0+i,j0+j,k+h,blok::Lucht); }
    return {blok::HoekX+i0,blok::HoekY+j0,i0,j0,k};
}

void Klimmen()
{
    std::puts("over blocks:");
    for(const int trap:{1,2,3,4}) for(const double gang:{4.,11.,24.}) {
        auto g_=std::make_unique<Game>(); Game& g=*g_; const Plein v=Leeg(g); blok::Wereld& w=g.blokken.Echt(); const double z=blok::Onder+v.hoog+1.;
        // One: loose blocks of a metre here and there. Two: a stair of blocks, two wide each, up and down. Three: a rough field.
        std::mt19937 r(5); for(int j=0;j<24;j++) for(int i=12;i<56;i++) { int h=trap==1?((i/6)%2 && i%6<2?1:0):trap==2?std::max(0,std::min((i-12)/3,(56-i)/3)):trap==3?int(r()%2):std::max(0,std::min((i-14),(56-i))); h=std::min(h,7); for(int q=1;q<=h;q++) w.g.Zet(v.i+i,v.j+j,v.hoog+q,blok::Plank); }
        Pose& p=In(g,Auto,v.x+4.,v.y+12.,z,0.); Oog oog; Control c; c.go=1.; double top=0.,traag=99.,neus=0.,sprong=0.,was=p.z,kantel=0.,wasP=0.,stoot=0.,wasV=0.; bool uit=false; int lucht=0;
        for(double t=0.;t<(gang<8.?22.:9.) && p.x<v.x+62.;t+=Dt) {
            c.go=p.speed<gang?1.:.3; g.Step(c,Dt); oog.Kijk(g,c); if(t>1.5) traag=std::min(traag,p.speed); const double hoogte=g.motion.chassis.z,wijst=std::atan(g.motion.chassis.nose),op=(hoogte-was)/Dt; top=std::max(top,p.speed); neus=std::max(neus,std::abs(wijst)); if(t>.3) { sprong=std::max(sprong,std::abs(op)); stoot=std::max(stoot,std::abs(op-wasV)/Dt); kantel=std::max(kantel,std::abs(wijst-wasP)/Dt); } was=hoogte; wasP=wijst; wasV=op; uit|=g.active==Foot; lucht+=g.airborne;
            if(spoor) std::printf("%5.2f x %6.2f z %5.2f v %5.1f neus %5.2f lucht %d oog %6.2f\n",t,p.x-v.x,g.motion.chassis.z-z,p.speed,std::atan(g.motion.chassis.nose),int(g.airborne),oog.was.eye.z-z);
        }
        Must(!uit && p.x>v.x+58.,trap==1?"loose blocks of a metre":trap==2?"a stair of blocks up and down":trap==3?"a rough field of blocks":"a steep stair, a block every metre",S("%.0f m on, pace %.1f to %.1f, nose up to %.2f, up and down %.1f m/s, jolts %.0f m/s2, turns %.1f/s, %.0f pictures loose, %.0f helping blocks",p.x-v.x,traag,top,neus,sprong,stoot,kantel,lucht,g.blokken.rit.weg.gelegd));
        Must(oog.schok<95. && oog.knik<1.1 && !oog.diep,"   and his picture stays calm",S("jolt %.0f m/s2, tilts %.2f/s, turns %.2f/s, eye %.1f above him",oog.schok,oog.knik,oog.draait,oog.zak));
    }
}

void Botsen()
{
    std::puts("into a wall of blocks:");
    // Every ride there is, as fast as it goes, into a wall of blocks: nobody is thrown out on the island.
    int uit=0,stuk=0,hoeveel=0,door=0; std::string wie; auto leeg=std::make_unique<Game>(); const Plein v=Leeg(*leeg); { blok::Wereld& w=leeg->blokken.Echt(); for(int j=0;j<24;j++) for(int k=1;k<12;k++) for(int i=46;i<50;i++) w.g.Zet(v.i+i,v.j+j,v.hoog+k,blok::SteenGlad); } const std::vector<uint8_t> hoe=leeg->blokken.Echt().g.Alles();
    const auto vers=std::make_unique<Game>(); for(size_t n=0;n<size_t(ModelCount());n++) {
        const Model& m=ModelAt(int(n)); if(m.kind==Kind::Walk || m.kind==Kind::Boat || !std::strcmp(m.id,Robot)) continue;
        for(const double schuin:{0.,.5}) {
            auto g_=std::make_unique<Game>(*vers); Game& g=*g_; g.blokken.in.reset(); g.blokken.Echt().g.Alles()=hoe; const double z=blok::Onder+v.hoog+1.; g.model[Garage]=int(n); g.present[Garage]=true; Pose& p=g.fleet[Garage]; p={}; p.x=v.x+20.; p.y=v.y+(schuin>0.?6.:12.); p.z=z; p.yaw=schuin; g.SetActiveForTest(Garage);
            const bool vliegt=m.kind==Kind::Plane || m.kind==Kind::Heli; if(vliegt) { p.z+=5.; g.airborne=true; } p.speed=std::max(16.,m.drive.top*.95); ++hoeveel; bool weg=false; Control c; c.go=1.;
            for(double t=0.;t<5.;t+=Dt) { g.Step(c,Dt); if(g.active==Foot) { weg=true; break; } if(p.x>v.x+50.5 && p.z<z+8. && std::abs(p.y-v.y-12.)<11.) { ++door; wie+=std::string(" through:")+m.id; break; } }
            if(weg) { ++uit; if(uit<12) wie+=std::string(" out:")+m.id; } if(!weg && g.crash.condition[Garage]<.5) ++stuk;
        }
    }
    Must(!uit && !door,"every ride at full speed, straight and slanting, bounces back softly",S("%.0f runs, %.0f thrown out, %.0f went through, %.0f badly dented",hoeveel,uit,door,stuk)+wie);
    // The car of blocks nowhere: against the walls of the world.
    int weg=0,gedaan=0; double diepst=1.; std::mt19937 r(7); auto wereld=std::make_unique<Game>(); { std::ifstream in("Tests/World.txt"); std::string line; while(std::getline(in,line)) if(line.size()>2 && line[0]=='W') { std::istringstream l(line.substr(1)); Block b{}; int deck=0; l>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; b.deck=deck; wereld->walls.push_back(b); } } if(wereld->walls.empty()) { std::puts("  ?     no walls of the world here"); return; }
    for(int n=0;n<60;n++) {
        Game& g=*wereld; const Block& b=g.walls[r()%g.walls.size()]; if(b.top-b.low<2. || std::max(b.halfX,b.halfY)<2.) { --n; continue; }
        const double a=r()%628*.01,x=b.x+30.*std::cos(a),y=b.y+30.*std::sin(a); if(Surface(x,y)<.3 || std::abs(Surface(x,y)-b.low)>3. || g.Obstructed(x,y,Surface(x,y)+.3,2.,2.)) { --n; continue; }
        Pose& p=In(g,Auto,x,y,Surface(x,y),Om(a+Pi)); p.speed=44.; Control c; c.go=1.; c.boost=true; ++gedaan; for(double t=0.;t<4.;t+=Dt) { g.Step(c,Dt); diepst=std::min(diepst,g.active==Foot?0.:g.crash.condition[g.active]); if(g.active==Foot) { ++weg; break; } }
    }
    Must(!weg,"and the block car nowhere, against sixty walls of the world with the boost on",S("%.0f runs, %.0f thrown out, its shell never under %.2f",gedaan,weg,diepst));
}

// Down from the beach of the old island and over the sea; up; and gone again.
void Weg()
{
    std::puts("the road:");
    { // Over open sea, with the button held; he does not steer: straight on.
        auto g_=std::make_unique<Game>(); Game& g=*g_; double x=700.,y=1100.; while(Surface(x,y)>-6.) y+=10.; double x0=x; while(Surface(x0,y)<.8 && x0>-1500.) x0-=2.;
        Pose& p=In(g,Auto,x0-6.,y,Surface(x0-6.,y),0.); Control c; c.go=1.; double laag=9.,smal=99.; bool nat=false,uit=false; Oog oog; int stilstaan=0;
        for(double t=0.;t<16.;t+=Dt) {
            c.up=1.; g.Step(c,Dt); oog.Kijk(g,c); nat|=g.Splashing(); uit|=g.active==Foot; if(Surface(p.x,p.y)<-1.) { laag=std::min(laag,p.z); stilstaan+=std::abs(p.speed)<3.; double b=0.; for(int k=-1;k<=1;k+=2) { double w=0.; while(w<8. && g.blokken.rit.weg.Vlak(p.x+1.*std::cos(p.yaw)-k*w*std::sin(p.yaw),p.y+std::sin(p.yaw)+k*w*std::cos(p.yaw),p.z+.4)>-90.) w+=.25; b+=w; } smal=std::min(smal,b); }
            if(spoor && int(t*60)%6==0) std::printf("%5.2f x %7.1f y %7.1f z %5.2f v %5.1f zee %5.1f weg %5.2f n %d\n",t,p.x,p.y,p.z,p.speed,Surface(p.x,p.y),g.blokken.rit.lz,g.blokken.rit.weg.hoeveel);
        }
        Must(!nat && !uit && laag>.05 && p.x>x0+150.,"holding the button he drives out over the sea",S("%.0f m from the shore, never under %.2f m, road %.1f m wide at least, %.0f tiles, stood still %.0f",p.x-x0,laag,smal,g.blokken.rit.weg.hoeveel,stilstaan));
        Must(smal>=7.,"wide enough for a hand of six",S("%.1f m",smal)); Must(oog.schok<60. && oog.knik<.8,"   his picture stays calm",S("jolt %.0f, tilts %.2f/s",oog.schok,oog.knik));
        // Lets go: over the water the road comes by itself.
        Control d; d.go=.7; nat=false; const double x1=p.x; for(double t=0.;t<6.;t+=Dt) { g.Step(d,Dt); nat|=g.Splashing() || g.active==Foot; if(spoor && int(t*60)%6==0) std::printf("%5.2f los x %7.1f y %7.1f z %5.2f v %5.1f weg %5.2f legt %d lucht %d plons %d zee %.1f\n",t,p.x,p.y,p.z,p.speed,g.blokken.rit.lz,int(g.blokken.rit.legt),int(g.airborne),int(g.Splashing()),Surface(p.x,p.y)); } Must(!nat && p.x>x1+40. && p.z>.05,"and lets go of it: the road still comes, he never sinks",S("%.0f m on, z %.2f",p.x-x1,p.z));
        // He turns round on it and weaves like a child.
        std::mt19937 r(3); double st=0.; nat=false; for(double t=0.;t<40.;t+=Dt) { if(r()%30==0) st=(r()%3-1.)*(.5+r()%2*.5); d.steer=st; d.go=r()%400<390?1.:0.; d.up=r()%2; g.Step(d,Dt); nat|=g.Splashing() || g.active==Foot; } Must(!nat,"weaving over the sea for forty seconds he stays dry",S("z %.2f",p.z));
        // And he gets out there: it holds him, he can get in again. Far away it is gone.
        for(double t=0.;t<4.;t+=Dt) { Control s; s.brake=std::abs(p.speed)>.5 && p.speed>0.?1.:0.; g.Step(s,Dt); } Control e; e.use=true; g.Step(e,Dt); Tik(g,{},3.); const bool staat=g.active==Foot && !g.swim && g.fleet[Foot].z>.05; Must(staat,"he can get out on it and stands dry",S("active %.0f, z %.2f",g.active,g.Player().z)); Tik(g,{},22.); Must(!g.swim && g.Player().z>.05,"for as long as he stays there",S("%.0f tiles",g.blokken.rit.weg.hoeveel));
        g.fleet[Foot].x=-554.; g.fleet[Foot].y=19.; g.fleet[Foot].z=Surface(-554.,19.); g.fleet[Garage].x=-548.; g.fleet[Garage].y=19.; g.fleet[Garage].z=Surface(-548.,19.); Tik(g,{},24.); Must(g.blokken.rit.weg.Leeg(),"and once he is away it melts, all of it",S("%.0f tiles left after 24 s, %.0f laid, %.0f melted",g.blokken.rit.weg.hoeveel,g.blokken.rit.weg.gelegd,g.blokken.rit.weg.gesmolten)); }
    { // Up into the sky from a meadow, and level again.
        auto g_=std::make_unique<Game>(); Game& g=*g_; double x=-1290.,y=-610.; Pose& p=In(g,Auto,x,y,Surface(x,y),0.); Oog oog; Control c; c.go=1.; c.up=1.; const double z0=p.z; double hoogst=0.,steilst=0.; bool uit=false; int los=0;
        for(double t=0.;t<20.;t+=Dt) { c.blok.op=t>2. && t<13.?1.:0.; g.Step(c,Dt); oog.Kijk(g,c); hoogst=std::max(hoogst,p.z-Surface(p.x,p.y)); steilst=std::max(steilst,p.pitch); uit|=g.active==Foot; los+=g.airborne;
            if(spoor && int(t*60)%6==0) std::printf("%5.2f x %7.1f z %6.2f v %5.1f neus %5.2f weg %6.2f helling %5.2f land %5.1f\n",t,p.x,p.z,p.speed,p.pitch,g.blokken.rit.lz,g.blokken.rit.helling,Surface(p.x,p.y)); }
        Must(!uit && p.z>z0+45. && hoogst>45.,"looking up he climbs into the sky",S("%.0f m up in 20 s, slope %.2f, %.0f pictures loose",p.z-z0,steilst,los)); Must(oog.schok<60. && oog.knik<.8,"   his picture stays calm",S("jolt %.0f, tilts %.2f/s, eye %.1f over him",oog.schok,oog.knik,oog.zak));
        // Down again the same way, looking down; and then he lets go up there.
        const double z1=p.z; for(double t=0.;t<8.;t+=Dt) { c.blok.op=-1.; g.Step(c,Dt); uit|=g.active==Foot; } Must(!uit && p.z<z1-20.,"looking down he comes down",S("%.0f m lower",z1-p.z)); c.up=0.; c.blok.op=0.; double t=0.; for(;t<14.;t+=Dt) { g.Step(c,Dt); uit|=g.active==Foot; if(!g.airborne && t>.5 && p.z<Surface(p.x,p.y)+1.) break; }
        Must(!uit,"he lets go high up: a soft fall, and he sits in it still",S("down after %.1f s, z over the land %.1f",t,p.z-Surface(p.x,p.y))); }
    { // In a tunnel, looking up with the button held: the road does not go through the vault.
        int door=0,halls=0; double hoogst=0.; for(const shape::Hall& h:shape::Halls()) {
            if(h.cave || h.line.size()<2) continue;
            const size_t m=h.line.size()/2; const Waypoint &q=h.line[m],&r=h.line[m>0?m-1:1]; auto g_=std::make_unique<Game>(); Game& g=*g_; Pose& p=In(g,Auto,q.x,q.y,q.z+.02,std::atan2(q.y-r.y,q.x-r.x)); Control c; c.go=.7; c.up=1.; c.blok.op=1.; bool uit=false; ++halls;
            for(double t=0.;t<3.;t+=Dt) { g.Step(c,Dt); double dak=0.; if(shape::Roofed(p.x,p.y,p.z,dak)) { hoogst=std::max(hoogst,p.z-g.blokken.rit.Land(g,p.x,p.y,p.z)); uit|=p.z>dak-1.5; } else if(Surface(p.x,p.y)>p.z+4. && !InTunnel(p.x,p.y,p.z)) uit=true; }
            door+=uit;
        }
        Must(halls>0 && !door,"in a tunnel he stays under the vault, however much he looks up",S("%.0f of %.0f tunnels through it, %.1f m over the road at most",door,halls,hoogst)); }
    { // Over the water under every bridge: he is not mistaken for somebody under the ground, and stays dry.
        int nat=0,wegen=0; double vx=0.,vy=0.; for(double x=-3400.;x<3400. && wegen<60;x+=23.) for(double y=-3400.;y<3400. && wegen<60;y+=23.) {
            if(Surface(x,y)<4. || Terrain(x,y)>-1.2 || std::hypot(x-vx,y-vy)<120.) continue;
            vx=x; vy=y; ++wegen; auto g_=std::make_unique<Game>(); Game& g=*g_; In(g,Auto,x,y,.4,x*.37); Control c; c.go=.6; bool plons=false; for(double t=0.;t<3.;t+=Dt) { c.up=t>1.?1.:0.; g.Step(c,Dt); plons|=g.Splashing(); } if(plons) std::printf("      wet under the bridge at %.0f %.0f\n",x,y); nat+=plons;
        }
        Must(wegen>3 && !nat,"under the bridges he stays dry",S("%.0f places, %.0f wet",wegen,nat)); }
    { // Over the square, past the fountain and under the waterfalls: what falls past him is no deep water, and no road climbs up along it.
        int wegen=0; double op=0.; for(const auto& [x,y,yaw]:{std::array{1100.,1100.,0.},{1098.,1102.,0.},{1118.,1102.,Pi},{1108.,1090.,Pi*.5}}) { auto g_=std::make_unique<Game>(); Game& g=*g_; Pose& p=In(g,Auto,x,y,9.,yaw); Control c; c.go=.6; for(double t=0.;t<4.;t+=Dt) { g.Step(c,Dt); op=std::max(op,p.z-9.); } wegen+=g.blokken.rit.weg.gelegd>160; }
        Must(op<2.6 && !wegen,"past the fountain of the square no road climbs up the water",S("%.1f m up at most, %.0f of 4 times a road",op,wegen)); }
    { // What of his own road hangs between him and the lens counts there: against a line that is looked along a hand at a time.
        blok::Weg w; std::mt19937 r(7); for(int n=0;n<500;n++) w.Leg(int(r()%30)-15,int(r()%30)-15,double(r()%120)*.1,1,true); const auto u=[&](double a,double b) { return a+(b-a)*double(r()%100000)/1.e5; }; int fout=0,raak=0;
        for(int n=0;n<600;n++) {
            const double a[3]={u(-12.,12.),u(-12.,12.),u(-1.,12.)},d[3]={u(-12.,12.),u(-12.,12.),n%5?u(-8.,8.):0.}; const double vrij=w.Vrij(a[0],a[1],a[2],d[0],d[1],d[2]); double eerst=1.;
            for(int k=0;k<=1500 && eerst>=1.;k++) { const double t=k/1500.,x=a[0]+d[0]*t,y=a[1]+d[1]*t,z=a[2]+d[2]*t; for(const auto& q:w.steen) if(q.is && q.i==int(std::floor(x)) && q.j==int(std::floor(y)) && z<=q.z && z>=q.z-1.) { eerst=t; break; } }
            fout+=std::abs(vrij-eerst)>.004; raak+=eerst<1.;
        }
        Must(fout<7 && raak>60,"his own road never hangs before the lens unseen",S("%.0f of 600 lines wrong, %.0f hit",fout,raak)); }
    { // On the island it is real, and it stays.
        auto g_=std::make_unique<Game>(); Game& g=*g_; const Plein v=Leeg(g); blok::Wereld& w=g.blokken.Echt(); const double z=blok::Onder+v.hoog+1.; for(int j=0;j<24;j++) for(int i=24;i<44;i++) w.g.Zet(v.i+i,v.j+j,v.hoog,blok::Lucht);
        Pose& p=In(g,Auto,v.x+4.,v.y+12.,z,0.); Control c; c.go=.8; c.up=1.; double laag=99.; const size_t stappen=w.stappen.size(); for(double t=0.;t<8. && p.x<v.x+56.;t+=Dt) { g.Step(c,Dt); laag=std::min(laag,p.z-z); } int ligt=0; for(int i=24;i<44;i++) for(int j=0;j<24;j++) ligt+=w.g.Vast(v.i+i,v.j+j,v.hoog) || w.g.Vast(v.i+i,v.j+j,v.hoog-1) || w.g.Vast(v.i+i,v.j+j,v.hoog+1);
        Must(p.x>v.x+50. && laag>-1.2,"on the island: over a hole of twenty metres",S("%.0f m on, never lower than %.2f, %.0f blocks",p.x-v.x,laag,ligt)); Tik(g,{},25.); int nog=0; for(int i=24;i<44;i++) for(int j=0;j<24;j++) nog+=w.g.Vast(v.i+i,v.j+j,v.hoog) || w.g.Vast(v.i+i,v.j+j,v.hoog-1) || w.g.Vast(v.i+i,v.j+j,v.hoog+1); Must(nog==ligt && ligt>=80,"and there it stays",S("%.0f of %.0f",nog,ligt));
        Must(w.stappen.size()>stappen,"and undo takes it back"); }
}

void Vouwen()
{
    std::puts("folding:");
    struct Plek { const char* wat; double x,y,z,yaw; bool lucht; }; const auto& o=blok::Hier();
    const Plek plekken[]={{"on the square of the island",o.x+7.,o.y,o.z,.3,false},{"where the game begins",-540.,19.6,Surface(-540.,19.6),.26,false},{"on the beach",at::strand.X(-3754.),at::strand.Y(-60.),Surface(at::strand.X(-3754.),at::strand.Y(-60.)),.2,false},{"high in the air",-1290.,-610.,Surface(-1290.,-610.)+60.,1.,true},{"on the open sea",900.,1500.,.4,0.,false}};
    for(const Plek& q:plekken) {
        auto g_=std::make_unique<Game>(); Game& g=*g_; In(g,Auto,q.x,q.y,q.z,q.yaw); g.airborne=q.lucht; if(q.z<1. && Surface(q.x,q.y)<-1.) { Control c; c.go=.4; Tik(g,c,2.); } Oog oog; for(int n=0;n<40;n++) { g.Step({},Dt); oog.Kijk(g,{}); } oog.schok=oog.knik=0.; const Pose voor=g.Player();
        Control c; c.horn=true; g.Step(c,Dt); oog.Kijk(g,{}); double t=0.,ver=0.; Pose was=g.Player(); for(;t<4. && g.blokken.rit.Bezig();t+=Dt) { g.Step({},Dt); oog.Kijk(g,{}); if(spoor) std::printf("%5.2f vouwt x %7.2f z %6.2f vz %5.1f v %5.1f los %d robot %d oog %7.2f %6.2f schok %4.0f\n",t,g.Player().x,g.Player().z,g.Player().vz,g.Player().speed,int(g.airborne),int(g.blokken.rit.robot),oog.was.eye.x,oog.was.eye.z,oog.schok); ver=std::max(ver,std::hypot(g.Player().x-was.x,g.Player().y-was.y)); was=g.Player(); }
        Must(g.blokken.rit.robot && t<2.2,std::string(q.wat)+": the car becomes the robot",S("%.2f s, %.1f m aside",t,std::hypot(g.Player().x-voor.x,g.Player().y-voor.y))); if(!q.lucht) Must(oog.schok<90. && oog.knik<1.,"   and his picture stays calm",S("jolt %.0f, tilts %.2f/s",oog.schok,oog.knik));
        for(double s=0.;s<9.;s+=Dt) { g.Step({},Dt); if(s>1. && !g.airborne) break; } Must(!g.airborne && !g.Splashing() && g.blokken.rit.robot,"   it stands",S("z %.2f, land %.2f",g.Player().z,Surface(g.Player().x,g.Player().y)));
        Control d; d.horn=true; g.Step(d,Dt); for(t=0.;t<4. && g.blokken.rit.Bezig();t+=Dt) g.Step({},Dt); Tik(g,{},2.); Must(g.blokken.rit.wagen && t<2.2 && !g.airborne && !g.Splashing(),"   and a car again",S("%.2f s, z %.2f",t,g.Player().z));
    }
    // In a tunnel of a road: it shakes its head, and he drives on. In a hall that is high enough it may stand up, but never through the vault.
    int nee=0,ja=0,door=0; for(const shape::Hall& h:shape::Halls()) {
        if(h.cave) continue;
        const Waypoint& q=h.line[h.line.size()/2]; auto g_=std::make_unique<Game>(); Game& g=*g_; In(g,Auto,q.x,q.y,q.z+.02,0.); const int was=g.blokken.rit.geweigerd; Druk(g); nee+=g.blokken.rit.wagen && g.blokken.rit.geweigerd==was+1; ja+=g.blokken.rit.robot;
        double dak=0.; if(g.blokken.rit.robot && shape::Roofed(g.Player().x,g.Player().y,g.Player().z,dak) && dak<g.Player().z+blok::robot::Lang) ++door;
    }
    Must(nee>0 && !door,"in a tunnel it shakes its head and stays a car",S("%.0f tunnels said no, %.0f were high enough, %.0f through the vault",nee,ja,door));
}

void Lopen()
{
    std::puts("the robot:");
    auto g_=std::make_unique<Game>(); Game& g=*g_; g.loads.Stock(g); Pose& p=In(g,Robot,-1290.,-610.,Surface(-1290.,-610.),0.); Control c; c.go=1.; Oog oog; const double x0=p.x,y0=p.y; double z=p.z,schok=0.; for(double t=0.;t<4.;t+=Dt) { g.Step(c,Dt); oog.Kijk(g,c); if(t>.5) schok=std::max(schok,std::abs(p.z-z)/Dt); z=p.z; }
    Must(std::hypot(p.x-x0,p.y-y0)>28.,"it walks",S("%.0f m in 4 s, up and down %.1f m/s",std::hypot(p.x-x0,p.y-y0),schok)); Must(oog.schok<40.,"   his picture stays calm",S("jolt %.0f, tilts %.2f/s",oog.schok,oog.knik));
    { double top=0.; const double a=p.x,b=p.y,h=p.z; c.boost=true; Tik(g,c,1.5); c.jump=true; g.Step(c,Dt); c.jump=false; c.up=1.; const double xa=p.x,ya=p.y; double t=0.; for(;t<6. && (g.airborne || t<.3);t+=Dt) { g.Step(c,Dt); oog.Kijk(g,c); top=std::max(top,p.z-Surface(p.x,p.y)); } (void)a; (void)b; (void)h; Must(top>3.5 && std::hypot(p.x-xa,p.y-ya)>16.,"it jumps far",S("%.0f m far, %.1f m high, %.1f s",std::hypot(p.x-xa,p.y-ya),top,t)); }
    // Picks up, carries, throws. First what lies there, then a block out of its own belly.
    { Control h; Tik(g,h,1.5); wagen::Deed ligt; ligt.lays=int(Toy::Ball); ligt.from[0]=2.6; const int bal=g.loads.Lay(g,ligt,p,0.,1); Tik(g,h,1.);
        const double hier=bal>=0?std::hypot(g.props[size_t(bal)].x-p.x,g.props[size_t(bal)].y-p.y):-1.,ligt1=bal>=0?g.props[size_t(bal)].z-p.z:0.; h.blok.doe=true; Tik(g,h,.2); h.blok.doe=false; Tik(g,h,1.); const int in=g.blokken.rit.pakt; const double hoog=in>=0?g.props[size_t(in)].z-p.z:0.; Must(in>=0 && !g.blokken.rit.eigen && hoog>3. && hoog<6.,"it takes what lies before its feet and holds it up",S("it is %.1f m up, thing %.0f of %.0f, the ball lay %.1f m off and %.1f up, gone %.0f, kind %.0f",hoog,in,bal,hier,ligt1,bal>=0?int(g.props[size_t(bal)].gone)+2*int(g.props[size_t(bal)].body<0):-1,in>=0?double(int(g.props[size_t(in)].kind)):-1.)); const double x1=in>=0?g.props[size_t(in)].x:0.,y1=in>=0?g.props[size_t(in)].y:0.;
        Control l; l.go=.6; Tik(g,l,1.); const bool nog=g.blokken.rit.pakt==in; h.blok.doe=true; Tik(g,h,.2); h.blok.doe=false; Tik(g,h,1.6); (void)x1; (void)y1; const double ver=in>=0?std::hypot(g.props[size_t(in)].x-p.x,g.props[size_t(in)].y-p.y):0.; Must(nog && g.blokken.rit.pakt<0 && ver>12.,"walks with it and throws it",S("%.0f m",ver));
        Tik(g,{},.8); h.blok.doe=true; Tik(g,h,.2); h.blok.doe=false; Tik(g,h,1.); Must(g.blokken.rit.pakt>=0 && g.blokken.rit.eigen,"nothing there: it takes a block of its own"); h.blok.doe=true; Tik(g,h,.2); h.blok.doe=false; Tik(g,h,1.); Must(g.blokken.rit.pakt<0,"and throws that as well"); }
    { Control h; h.up=-1.; g.Step(h,Dt); Tik(g,{},3.); Must(g.blokken.rit.wilDans && g.blokken.rit.stand.dans>.9,"it dances"); c={}; c.go=1.; Tik(g,c,1.); Must(!g.blokken.rit.wilDans,"until he walks on"); }
    { Tik(g,{},14.); int wuif=0; for(const auto& k:g.blokken.rit.knal) wuif+=k.wat==blok::Knal::Zwaai; Must(wuif>0,"standing still it waves"); }
    // Straight at the pillar in the middle of the fountain, and at a lamp post: round it, without anybody steering.
    { double langst=0.,ver=99.; for(const double opzij:{-.4,-.1,0.,.1,.4}) for(int n=0;n<2;n++) { Pose& q=In(g,Robot,blok::HoekX+(n?63.:44.),blok::HoekY+(n?80.5:84.5)+opzij,9.,n?Pi:0.); Control w; w.go=1.; const double x1=q.x; double t=0.; for(;t<9. && std::abs(q.x-x1)<(n?16.:17.);t+=Dt) g.Step(w,Dt); langst=std::max(langst,t); ver=std::min(ver,std::abs(q.x-x1)); if(spoor) std::printf("    paal %d %+.1f: %.1f m in %.1f s, at %.1f %.1f %.1f\n",n,opzij,std::abs(q.x-x1),t,q.x-blok::HoekX,q.y-blok::HoekY,q.z); }
        Must(ver>15.9 && ver<20. && langst<6.,"straight at a pillar it steps round it",S("%.1f m on in %.1f s at the most",ver,langst)); }
    // Into the sea and out of it: blocks come up under its feet.
    { Pose& q=In(g,Robot,900.,1500.,.4,0.); Control w; w.go=1.; Tik(g,w,5.); Must(!g.Splashing() && g.active!=Foot && q.z>-.3 && q.x>930.,"over deep water it steps on blocks that come up",S("%.0f m on, z %.2f",q.x-900.,q.z)); }
    // On the island: it digs itself a way straight through a hill, and climbs.
    { const Plein v=Leeg(g); blok::Wereld& w=g.blokken.Echt(); const double h=blok::Onder+v.hoog+1.; for(int j=0;j<24;j++) for(int i=16;i<50;i++) for(int k=1;k<12;k++) w.g.Zet(v.i+i,v.j+j,v.hoog+k,blok::Aarde); Pose& q=In(g,Robot,v.x+12.,v.y+12.,h,0.); Control s; s.go=1.; s.blok.doe=true; double t=0.; for(;t<40. && q.x<v.x+52. && q.z>h-20.;t+=Dt) { g.Step(s,Dt); if(spoor && int(t*5.)!=int((t-Dt)*5.)) std::printf("%5.2f graaft x %6.2f y %6.2f z %6.2f v %5.1f yaw %5.2f los %d pakt %d daad %d %.2f knal %zu blokken %d%d%d%d%d%d prev %d\n",t,q.x-v.x,q.y-v.y,q.z-h,q.speed,q.yaw,int(g.airborne),g.blokken.rit.pakt,int(g.blokken.rit.stand.daad),g.blokken.rit.stand.deed,g.blokken.rit.knal.size(),int(w.g.Vast(v.i+16,v.j+12,v.hoog+1)),int(w.g.Vast(v.i+16,v.j+12,v.hoog+2)),int(w.g.Vast(v.i+16,v.j+12,v.hoog+3)),int(w.g.Vast(v.i+16,v.j+12,v.hoog+4)),int(w.g.Vast(v.i+16,v.j+12,v.hoog+5)),int(w.g.Vast(v.i+16,v.j+12,v.hoog+6)),int(g.Hits(q,q.x+.1,q.y,q.z+.95,blok::robot::Romp,true))); } Must(q.x>v.x+50.,"it digs straight through a hill of blocks",S("%.0f m in %.0f s, z %.2f",q.x-v.x-12.,t,q.z-h));
        const Plein u=Leeg(g); for(int j=0;j<24;j++) for(int i=16;i<50;i++) for(int k=1;k<=std::min(9,(i-13)/3);k++) w.g.Zet(u.i+i,u.j+j,u.hoog+k,blok::Plank); Pose& a=In(g,Robot,u.x+8.,u.y+12.,h,0.); s={}; s.go=1.; for(t=0.;t<12. && a.x<u.x+44.;t+=Dt) g.Step(s,Dt); Must(a.x>u.x+42. && a.z>h+8.,"it walks up a stair of blocks",S("%.1f m up in %.1f s",a.z-h,t)); }
}

// What stands by the square of the island: it is there, he gets in, and when he builds on its place it stands on what he built.
void Staan()
{
    std::puts("parked by the square:");
    auto g_=std::make_unique<Game>(); Game& g=*g_; blok::Wereld& w=g.blokken.Echt(); int paar[2]={-1,-1}; for(int k=Parked;k<VehicleCount;k++) for(int n=0;n<2;n++) if(blok::Rit::Is(g.Ride(Vehicle(k)),n?Robot:Auto) && Boven(g.fleet[size_t(k)].x,g.fleet[size_t(k)].y)) paar[n]=k;
    Must(paar[0]>=0 && paar[1]>=0,"one of each stands there"); if(paar[0]<0 || paar[1]<0) return;
    for(int n=0;n<2;n++) {
        Pose& p=g.fleet[size_t(paar[n])]; const double z=p.z; g.fleet[Foot].x=p.x-3.; g.fleet[Foot].y=p.y-3.; g.fleet[Foot].z=z; g.SetActiveForTest(Foot); g.fleet[Foot].x=p.x-3.; g.fleet[Foot].y=p.y-3.; g.fleet[Foot].z=z; Tik(g,{},.5); const double nu=p.z;
        const int i=int(p.x-blok::HoekX),j=int(p.y-blok::HoekY),k=int(z-blok::Onder+.01); for(int h=0;h<3;h++) for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) w.g.Zet(i+a,j+b,k+h,blok::Plank); Tik(g,{},3.); const double op=p.z;
        for(int h=0;h<3;h++) for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) w.g.Zet(i+a,j+b,k+h,blok::Lucht);
        Tik(g,{},3.); Must(std::abs(nu-z)<.05 && std::abs(op-z-3.)<.1 && std::abs(p.z-z)<.1,n?"the robot goes up and down with what he builds under it":"the car goes up and down with what he builds under it",S("%.2f, %.2f, %.2f",nu-z,op-z,p.z-z));
        Control c; c.use=true; g.fleet[Foot].x=p.x-2.4; g.fleet[Foot].y=p.y; g.fleet[Foot].z=z; g.Step(c,Dt); Tik(g,{},.5); Must(n?g.blokken.rit.robot:g.blokken.rit.wagen,"   and he gets in",S("active %.0f",g.active)); c={}; c.go=1.; Tik(g,c,1.5); Druk(g); Must(n?g.blokken.rit.wagen:g.blokken.rit.robot,"   and folds it"); c={}; c.use=true; g.Step(c,Dt); Tik(g,{},1.); Must(g.active==Foot,"   and gets out"); Tik(g,{},.5);
    }
}

// Through the gate in the garden and back again, both of them; and folding right in the middle of it is no passage.
void Poort()
{
    std::puts("through the gate:");
    for(const char* wat:{Auto,Robot}) for(int n=0;n<2;n++) {
        auto g_=std::make_unique<Game>(); Game& g=*g_; const blok::Doorgang &a=n?blok::Hier():blok::Tuin(),&b=n?blok::Tuin():blok::Hier(); Pose& p=In(g,wat,a.x+7.*std::cos(a.yaw),a.y+7.*std::sin(a.yaw),a.z,a.yaw+Pi); const int was=g.blokken.door; Control c; c.go=.5; double t=0.,top=0.;
        for(;t<6. && g.blokken.door==was;t+=Dt) { g.Step(c,Dt); if(wat==Robot && std::hypot(p.x-a.x,p.y-a.y)<.8) for(const auto& e:g.blokken.rit.deel) top=std::max(top,double(e.z)); }
        const double ver=std::hypot(p.x-b.x,p.y-b.y); Tik(g,c,1.5); Must(g.blokken.door==was+1 && ver<6. && g.active!=Foot && !g.Splashing(),std::string(wat)+(n?": home again":": to the island"),S("after %.1f s, %.1f m from the other gate, highest joint %.2f",t,ver,top));
    }
    auto g_=std::make_unique<Game>(); Game& g=*g_; const blok::Doorgang& a=blok::Tuin(); In(g,Auto,a.x+.4*std::cos(a.yaw),a.y+.4*std::sin(a.yaw),a.z,a.yaw+Pi); const int was=g.blokken.door; Druk(g); const bool vol=g.blokken.rit.robot; Druk(g); Must(g.blokken.door==was,"folding under the gate is no walk through it",S("became the robot %.0f",vol));
}

bool Overdekt(const Pose& p) { double dak=0.; return shape::Roofed(p.x,p.y,p.z,dak); }      // in a hall or a cave
// A child that never lets go of anything.
// In a pit of its own: after some three seconds of trying it climbs out, smoothly, and nowhere where it can walk away.
void Kuil()
{
    std::puts("out of a pit:"); auto g_=std::make_unique<Game>(); Game& g=*g_; auto& w=g.blokken.Echt();
    const int ci=60,cj=84;     // on the square
    for(const int straal:{1,2}) for(const int diep:{5,8}) for(const double yaw:{0.,2.}) {
        for(int k=0;k<20;k++) for(int j=-6;j<=6;j++) for(int i=-6;i<=6;i++) w.g.Zet(ci+i,cj+j,int(9-blok::Onder)-10+k,k>=10?blok::Lucht:std::max(std::abs(i),std::abs(j))<=straal && k>=10-diep?blok::Lucht:blok::Steen);
        Pose& p=In(g,Robot,blok::HoekX+ci+.5,blok::HoekY+cj+.5,9.-diep,yaw); Tik(g,{},.5); const double onder=p.z; Control c; c.go=1.; double uit=-1.,snelst=0.,ruk=0.,was=p.z,vwas=0.; Oog oog;
        for(double t=0.;t<9.;t+=Dt) { c.steer=.5*std::sin(t*1.7); g.Step(c,Dt); oog.Kijk(g,c); const double vz=(p.z-was)/Dt; was=p.z; snelst=std::max(snelst,vz); ruk=std::max(ruk,std::abs(vz-vwas)/Dt); vwas=vz; if(uit<0. && p.z>8.5 && !g.airborne) uit=t; }
        Must(onder<9.5-diep && uit>2.5 && uit<7.5 && snelst<14.,S("a pit %.0f wide and %.0f deep",2.*straal+1.,diep),S("out after %.1f s, up at %.1f m/s at most, lens %.2f",uit,snelst,oog.schok));
    }
    // Round and round on the open square it is not in a pit; and before a long high wall it turns away by itself.
    { Pose& p=In(g,Robot,blok::HoekX+44.,blok::HoekY+88.,9.,0.); Control c; c.go=.5; c.steer=1.; bool op=false; for(double t=0.;t<12.;t+=Dt) { g.Step(c,Dt); op|=g.blokken.rit.klimT>=0.; } Must(!op,"round and round on the square it stays on its feet",S("z %.1f",p.z)); }
}

// The car straight at the pillar of the fountain, and nobody steers: it does not go on bouncing.
void Fontein()
{
    std::puts("against the fountain:"); int bots=0; double langst=0.; const bool toon=spoor;
    for(const double opzij:{-.6,-.3,0.,.3,.6}) for(const int kant:{0,1}) {
        auto g_=std::make_unique<Game>(); Game& g=*g_; const double y=blok::HoekY+84.5+opzij; Pose& p=In(g,Auto,blok::HoekX+(kant?63.:44.),y,9.,kant?Pi:0.); Control c; c.go=1.; double x0=p.x; int om=0; bool terug=false; double t=0.,ver=0.;
        for(;t<12.;t+=Dt) { g.Step(c,Dt); const double v=(p.x-x0)*(kant?-1.:1.)/Dt; if(v<-.3 && !terug) { ++om; terug=true; } if(v>.3) terug=false; ver=std::max(ver,std::hypot(p.x-(blok::HoekX+(kant?63.:44.)),p.y-y)); if(toon && int(t*60.)%15==0) std::printf("%5.2f  x %.2f y %.2f z %.2f v %.2f yaw %.2f\n",t,p.x-blok::HoekX,p.y-blok::HoekY,p.z,p.speed,p.yaw); x0=p.x; if(ver>16.) break; }
        std::printf("    %+.1f from %s: back %d times, %.1f m on after %.1f s, now at %.1f %.1f, %.1f m/s\n",opzij,kant?"the east":"the west",om,ver,t,p.x-blok::HoekX,p.y-blok::HoekY,p.speed); bots=std::max(bots,om); langst=std::max(langst,t);
    }
    Must(bots<=2,"it does not go on bouncing against the pillar",S("%.0f times back at the most, %.1f s",bots,langst));
}

int Wild(double uren,unsigned zaad)
{
    std::mt19937 r(zaad); auto g_=std::make_unique<Game>(); Game& g=*g_; const auto R=[&](double a,double b) { return a+(b-a)*(r()%10000)*.0001; }; long uit=0,plons=0,vast=0,diep=0,vouw=0; double t=0.,stil=0.; Control c; double wissel=0.; Pose toen=g.Player(); double sinds=0.; Oog oog;
    const auto zet=[&] { const auto& o=blok::Hier(); double x,y,z; if(r()%2) { x=o.x+R(-20.,110.); y=o.y+R(-60.,80.); z=blok::Stahoogte(g.blokken.Echt().g,x-blok::HoekX,y-blok::HoekY,40.); if(z<0.) z=10.; } else { do { x=R(-3000.,3000.); y=R(-3000.,3000.); z=Surface(x,y); } while(z<.5 || g.Obstructed(x,y,z+.3,2.5,5.)); } In(g,r()%2?Auto:Robot,x,y,z,R(-3.,3.)); toen=g.Player(); sinds=0.; stil=0.; oog=Oog{}; };
    zet(); double beurt=0.; std::vector<std::string> lijn;
    for(;t<uren*3600.;t+=Dt) {
        if((beurt+=Dt)>90.) { beurt=0.; zet(); }
        if((wissel-=Dt)<0.) { wissel=R(.1,2.); const bool bl=c.blok.doe; c={}; c.go=r()%5?R(.3,1.):0.; c.brake=c.go<=0. && r()%2?1.:0.; c.steer=r()%2?R(-1.,1.):0.; c.boost=r()%4==0; c.up=r()%3==0?1.:r()%9==0?-1.:0.; c.blok.op=R(-1.,1.); c.blok.doe=r()%3==0 && !bl; c.jump=r()%6==0; c.horn=r()%7==0; }
        g.Step(c,Dt); { const auto& q=g.blokken.rit; const Pose& e=g.Player(); lijn.push_back(S("      %.0f x %.1f y %.1f z %.2f vz %.1f v %.1f yaw %.2f los %.0f legt %.0f knop %.0f weg %.2f vouwt %.2f go %.1f brake %.0f",q.robot,e.x,e.y,e.z,e.vz,e.speed,e.yaw,g.airborne,q.legt,q.knop,q.lz,q.vouwt,c.go,c.brake)); if(lijn.size()>30) lijn.erase(lijn.begin()); }
        c.jump=c.horn=false; vouw=g.blokken.rit.gevouwen; const Pose& p=g.Player(); if(!std::isfinite(p.x+p.y+p.z)) { std::printf("  FAIL  not a number at %.1f s\n",t); return 1; }
        if(g.active==Foot) { ++uit; std::printf("  out of it at %.1f s, %.1f %.1f %.1f\n",t,p.x,p.y,p.z); zet(); continue; }
        if(g.Splashing()) { ++plons; for(size_t n=0;n<lijn.size();n+=n+8<lijn.size()?4:1) std::puts(lijn[n].c_str()); std::printf("  a splash at %.1f s, %.1f %.1f %.1f\n",t,p.x,p.y,p.z); zet(); continue; }
        if(p.z<shape::Below(p.x,p.y,p.z,Surface(p.x,p.y))-2.5 && !InTunnel(p.x,p.y,p.z) && !Boven(p.x,p.y) && !Overdekt(p)) if(++diep%30==1) std::printf("  under the land at %.1f s: %s %.1f %.1f %.2f, land %.2f\n",t,g.blokken.rit.robot?"robot":"car",p.x,p.y,p.z,Surface(p.x,p.y));
        // Holds the gas and stays where it is.
        sinds+=Dt; if(std::hypot(p.x-toen.x,p.y-toen.y)>3.) { toen=p; sinds=0.; } if(c.go<.3) sinds=std::max(0.,sinds-Dt); if(sinds>20.) { ++vast; for(size_t n=0;n<lijn.size();n+=10) std::puts(lijn[n].c_str()); std::printf("  stuck for 20 s at %.1f s, %.0f s after it was put down: %s %.1f %.1f %.2f yaw %.2f\n",t,beurt,g.blokken.rit.robot?"robot":"car",p.x,p.y,p.z,p.yaw); zet(); }
    }
    std::printf("wild %.1f h, seed %u: thrown out %ld, splashes %ld, stuck %ld, under the land %ld, folded %ld, road %u laid %u melted\n",uren,zaad,uit,plons,vast,diep,vouw,g.blokken.rit.weg.gelegd,g.blokken.rit.weg.gesmolten); return uit+plons+vast+(diep>60)>0;
}
}
int main(int argc,char** argv)
{
    std::string wat=argc>1?argv[1]:""; spoor=argc>2 && !std::strcmp(argv[2],"spoor");
    if(wat=="wild") return Wild(argc>2?std::atof(argv[2]):1.,argc>3?unsigned(std::atoi(argv[3])):1u);
    if(wat.empty() || wat=="klim") Klimmen();
    if(wat.empty() || wat=="bots") Botsen();
    if(wat.empty() || wat=="weg") Weg();
    if(wat.empty() || wat=="vouw") Vouwen();
    if(wat.empty() || wat=="loop") Lopen();
    if(wat.empty() || wat=="staan") Staan();
    if(wat.empty() || wat=="poort") Poort();
    if(wat.empty() || wat=="kuil") Kuil();
    if(wat.empty() || wat=="fontein") Fontein();
    if(wat.empty()) slecht+=Wild(.25,1);
    std::puts(slecht?"WRONG":"good"); return slecht>0;
}
