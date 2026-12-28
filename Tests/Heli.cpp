// Setting a helicopter down (IslandHulpHeli.cpp) as a child does it: gas towards a place, let go too early or too late, and "down" held until it stands. It comes down softly, level and once,
// near where he was going; with gas he simply flies on, and with nothing held it hangs still. Heli w: one line for each landing, and what went wrong step by step.
#include "Measure.h"
#include "IslandHulp.h"
#include "IslandOutline.h"
#include <array>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>
using namespace measure;
namespace
{
int bad=0;
void Say(bool good,const char* what,double a=0.,double b=0.) { if(!good) { ++bad; std::printf("FAIL  %s (%.2f, %.2f)\n",what,a,b); } }
Game World()
{
    Game g; g.wens.hulp=speler::Gewoon; g.weather.Set(Climate::Sunny,12.); g.weather.hold=1.e9; std::ifstream in("Tests/World.txt"); if(!in) std::puts("no Tests/World.txt"); const int first=int(g.walls.size()); std::string line;
    while(std::getline(in,line)) {
        std::istringstream s(line); char sort=0; s>>sort;
        if(sort=='W') { Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) { b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; } b.deck=deck!=0; g.walls.push_back(b); }
        else if(sort=='F') { int kind=0,wall=-1; double x,y,z,high,wide,hx,hy; s>>kind>>x>>y>>z>>high>>wide>>hx>>hy>>wall; g.crash.AddFrail(Brittle(kind),x,y,z,high,wide,hx,hy,wall<0?-1:first+wall); }
    }
    g.crash.Walls(g.walls); return g;
}
Game Aloft(const Game& world,const char* id,const Pose& at,double speed=0.)
{
    Game g=world; g.Summon(FindModel(id)); g.fleet[Garage]=at; g.SetActiveForTest(Garage); g.fleet[Garage]=at; g.fleet[Garage].speed=speed; g.airborne=true; g.hold=at.z; return g;
}
const char* const Ids[]={"Chopper","Ecureuil","AW139"};
double Part(std::vector<double> v,double share) { if(v.empty()) return 0.; std::sort(v.begin(),v.end()); return v[std::min(v.size()-1,size_t(v.size()*share))]; }

void Landings(const Game& world,bool tell)
{
    std::vector<const Block*> tops; for(const Block& b:world.walls) if(b.halfX>4.5 && b.halfY>4.5 && b.halfX<80. && b.top>4.) tops.push_back(&b);
    const char* const sorts[]={"ground","roof","deck"};
    for(int sort=0;sort<3;sort++) {
        std::mt19937 dice(77u+unsigned(sort)); const auto roll=[&](double a,double b) { return a+(b-a)*(dice()%100000)*1.e-5; }; std::vector<double> down,flat,lean,late,over; int bounce=0,never=0,n=0,crashed=0,sea=0;
        for(int k=0;k<40;k++) {
            double x=0.,y=0.,z=0.; bool found=false;                 // a place that is flat and free
            for(int i=0;i<4000 && !found;i++) {
                if(sort==0) { x=roll(-1500.,3000.); y=roll(-2500.,2500.); z=world.Floor(x,y,400.); if(z<1. || std::abs(z-Terrain(x,y))>.2) continue; }
                else { const Block& b=*tops[dice()%tops.size()]; x=b.x; y=b.y; z=world.Floor(x,y,b.top+.5); if(std::abs(z-b.top)>.3 || (Terrain(x,y)<-.5)!=(sort==2) || z>60.) continue; }
                found=!world.Obstructed(x,y,z+1.,4.5,40.); for(int a=0;a<8 && found;a++) if(std::abs(world.Floor(x+3.*std::cos(a*.785),y+3.*std::sin(a*.785),z+1.)-z)>.35) found=false;
                if(found) world.crash.Posts(x,y,9.,[&](int,const Frail&) { found=false; });
            }
            if(!found) continue;
            const double far=roll(50.,110.),way=roll(-3.14,3.14),high=roll(12.,30.),stop=roll(8.,50.),waits=roll(0.,.7),off=roll(-.06,.06); const Pose at{x-far*std::cos(way),y-far*std::sin(way),z+high,way+off}; const char* id=Ids[dice()%3];
            if(world.Obstructed(at.x,at.y,at.z,8.,8.) || Surface(at.x,at.y)>at.z-6.) continue;
            Game g=Aloft(world,id,at); Control c; c.go=1.; const auto left=[&] { return (x-g.Player().x)*std::cos(way)+(y-g.Player().y)*std::sin(way); };
            for(double t=0.;t<14. && left()>stop;t+=Dt) g.Step(c,Dt);
            c.go=0.; const Pose let=g.Player(); const double from=g.time; double held=0.,took=0.; int flips=0; std::string steps; bool up=true,first=true; Pose stood{};
            while(held<1.2 && g.time-from<30. && g.active==Garage) {
                c.up=g.time-from>waits && held<.4?-1.:0.; const Pose was=g.Player(); const double pace=std::hypot(was.speed,std::hypot(g.crash.kickX,g.crash.kickY)); g.Step(c,Dt);
                if(up!=g.airborne) { ++flips; up=g.airborne; if(!up && first) { first=false; took=g.time-from; stood=was; down.push_back(-was.vz); flat.push_back(pace); lean.push_back(57.3*std::max(std::abs(was.pitch),std::abs(was.bank))); } }
                held=g.airborne?0.:held+Dt;
                if(tell && int((g.time-from)/.5)!=int((g.time-from-Dt)/.5)) { const Pose& p=g.Player(); const handje::Daal& d=g.stuurhand.daal; char s[200]; std::snprintf(s,200,"         %.1f s: %.1f %.1f %.1f, along %.1f up %.1f, floor %.1f, %s to %.1f %.1f %.1f%s\n",g.time-from,p.x,p.y,p.z,p.speed,p.vz,g.Floor(p.x,p.y,p.z),d.on?d.spot?"goes":"no spot,":"off",d.x,d.y,d.z,g.airborne?"":" STANDS"); steps+=s; }
            }
            // He flew into something at speed before he could set it down; or he let go over the open sea: there it hangs dry, and that is all it has to do.
            if(first && g.active!=Garage && g.time-from<2.5) { ++crashed; continue; }
            if(first && g.active==Garage && g.Floor(g.Player().x,g.Player().y,g.Player().z)<.2) { ++sea; Say(g.Player().z>2.5 && g.Player().z<6.,"over the sea it hangs above the water",g.Player().z); continue; }
            ++n; if(first) ++never; else { late.push_back(took); over.push_back(std::hypot(stood.x-let.x,stood.y-let.y)); } bounce+=flips>1;
            if(tell) std::printf("   %-6s %-8s at %.0f %.0f %.1f: let go at %.0f m/s, stands %.1f m further after %.1f s, down %.1f, along %.1f, lean %.0f, flips %d%s\n",sorts[sort],id,x,y,z,let.speed,first?-1.:over.back(),took,first?-1.:down.back(),first?-1.:flat.back(),first?-1.:lean.back(),flips,first?(std::string(g.active==Garage?" STILL FLIES":" HE IS OUT OF IT")+" at "+std::to_string(int(g.Player().x))+" "+std::to_string(int(g.Player().y))+" "+std::to_string(int(g.Player().z))).c_str():"");
            if(tell && (first || flips>1 || took>9.)) std::printf("%s",steps.substr(0,2600).c_str());
        }
        std::printf("   %-6s %d landings: down %.1f m/s (one in ten %.1f), along %.1f (%.1f), lean %.1f deg (%.1f), after %.1f s (%.1f), %.0f m after he let go (%.0f); bounces %d, never %d; %d hang above the sea, %d flew into something\n",sorts[sort],n,Part(down,.5),Part(down,.9),Part(flat,.5),Part(flat,.9),Part(lean,.5),Part(lean,.9),Part(late,.5),Part(late,.9),Part(over,.5),Part(over,.9),bounce,never,sea,crashed);
        Say(n>=(sort==2?8:20),"there are places to land on",n); Say(Part(down,.9)<1.2,"it comes down softly",Part(down,.9)); Say(Part(flat,.9)<1.,"it stands still when it touches",Part(flat,.9)); Say(Part(lean,.9)<4.,"and level",Part(lean,.9)); Say(Part(late,.9)<12.,"a child does not wait for it",Part(late,.9)); Say(bounce*10<=n,"it touches once",bounce,n); Say(never*8<=n,"it does get down",never,n);
    }
}
void Hands(const Game& city)
{
    // A pad in the open: the one on the hospital is only there in the game itself.
    Game world=city; { bool found=false; for(double x=-1400.;x<2900. && !found;x+=35.) for(double y=-2400.;y<2400. && !found;y+=35.) { const double z=Terrain(x,y); if(z<1. || std::abs(world.Floor(x,y,400.)-z)>.05 || world.Obstructed(x,y,z+1.,14.,40.)) continue; bool flat=true; for(int a=0;a<12;a++) flat&=std::abs(world.Floor(x+12.*std::cos(a*.5236),y+12.*std::sin(a*.5236),400.)-z)<.25; if(flat) world.crash.Posts(x,y,18.,[&](int,const Frail&) { flat=false; }); if(flat) { world.heliport={x,y,z,0.}; found=true; } } Say(found,"there is an open field for a pad"); }
    for(const char* id:Ids) {
        const Pose pad=world.heliport;
        // Towards a pad: the middle of it.
        { Game g=Aloft(world,id,{pad.x+7.,pad.y-5.,pad.z+14.,.6}); Control c; c.up=-1.; double t=0.; for(;t<25. && g.airborne;t+=Dt) g.Step(c,Dt); const Pose& p=g.Player(); std::printf("   %-8s on the pad after %.1f s, %.1f m from its middle\n",id,t,std::hypot(p.x-pad.x,p.y-pad.y)); Say(!g.airborne && std::hypot(p.x-pad.x,p.y-pad.y)<1.5,"the middle of a pad draws",std::hypot(p.x-pad.x,p.y-pad.y),t); }
        // A pad where another one waits: beside it, and with no part of it in the other. (On the rig its tail stood right through the red one.)
        for(int k=0;k<8;k++) {
            Game g=Aloft(world,id,{pad.x+3.*std::cos(k*.785),pad.y+3.*std::sin(k*.785),pad.z+14.,k*.785}); const Vehicle waits=Vehicle(Parked); g.present[size_t(waits)]=true; g.fleet[size_t(waits)]={pad.x,pad.y,pad.z,.4};
            Control c; c.up=-1.; double t=0.; for(;t<25. && g.airborne;t+=Dt) g.Step(c,Dt);
            const Pose& p=g.Player(); const Pose& q=g.fleet[size_t(waits)]; double nearest=1.e9;
            const auto points=[&](const Pose& at,const Model& m) { std::vector<std::array<double,2>> out; const Outline& o=OutlineOf(m); for(int r=0;r<o.count;r++) for(int i=0;i<o.rims[r].count;i++) for(int j=0;j<o.rims[r].count;j++) for(double part:{0.,.25,.5,.75}) { const double u=o.rims[r].x[i]*(1.-part)+o.rims[r].x[j]*part,v=o.rims[r].y[i]*(1.-part)+o.rims[r].y[j]*part; out.push_back({at.x+u*std::cos(at.yaw)-v*std::sin(at.yaw),at.y+u*std::sin(at.yaw)+v*std::cos(at.yaw)}); } return out; };
            for(const auto& a:points(p,g.Ride())) for(const auto& b:points(q,g.Ride(waits))) nearest=std::min(nearest,std::hypot(a[0]-b[0],a[1]-b[1]));
            const double away=std::hypot(p.x-pad.x,p.y-pad.y); if(!k) std::printf("   %-8s beside the one that waits on the pad after %.1f s, %.1f m from it, %.1f m between them\n",id,t,away,nearest);
            Say(!g.airborne && std::hypot(q.x-pad.x,q.y-pad.y)<.1,"it stands, and the other one still stands where it was",t); Say(nearest>.4,"there is room between them",nearest); Say(away<24.,"and not far from the pad",away);
        }
        // With gas he flies on, also with "down" held for a moment.
        { Game g=Aloft(world,id,{pad.x,pad.y,pad.z+30.,.6},20.); Control c; c.go=1.; c.up=-1.; for(double t=0.;t<.6;t+=Dt) g.Step(c,Dt); c.up=0.; for(double t=0.;t<3.;t+=Dt) g.Step(c,Dt); Say(g.airborne && g.Player().speed>25.,"with gas he flies on",g.Player().speed); }
        // Nothing held: it hangs still where it is.
        { Game g=Aloft(world,id,{pad.x,pad.y,pad.z+6.,.6}); Control c; double low=99.,away=0.; for(double t=0.;t<8.;t+=Dt) { g.Step(c,Dt); low=std::min(low,g.Player().z-pad.z); away=std::max(away,std::hypot(g.Player().x-pad.x,g.Player().y-pad.y)); } Say(g.airborne && low>4.5 && away<3.,"with nothing held it hangs still",low,away); }
        // Without the light hand (Groot) he sets it down himself.
        { Game g=Aloft(world,id,{pad.x,pad.y,pad.z+8.,.6}); g.wens.hulp=speler::Groot; Control c; c.up=-1.; bool helped=false; for(double t=0.;t<1.5;t+=Dt) { g.Step(c,Dt); helped|=g.stuurhand.daal.on; } Say(!helped,"nobody sets it down for him without the light hand"); }
        // Up again out of the middle of a landing.
        { Game g=Aloft(world,id,{pad.x,pad.y,pad.z+8.,.6}); Control c; c.up=-1.; for(double t=0.;t<1.5;t+=Dt) g.Step(c,Dt); const double z=g.Player().z; c.up=1.; for(double t=0.;t<1.5;t+=Dt) g.Step(c,Dt); Say(g.airborne && g.Player().z>z+3.,"and up again when he wants",g.Player().z-z); }
    }
}
}
int main(int argc,char** argv) { const Game world=World(); Landings(world,argc>1); Hands(world); std::puts(bad?"HELI NOT GOOD":"HELI PASS"); return bad?1:0; }
