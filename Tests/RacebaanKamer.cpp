// His playroom in the real game (IslandSpeelkamer.h), with the walls and the furniture of his house: from beside the track he gets into his toy car with one button, and wherever he gets
// out of it he stands on his feet on a floor, clear of every wall, and can walk on. Whoever moves him elsewhere finds him whole. See Tests/Racebaan.cpp for the track itself.
#include "IslandKleinIn.h"
#include "IslandSpeelkamerIn.h"
#include "IslandHouse.inl"
#include "RacebaanLens.h"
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
int fout=0; std::map<std::string,int> gezegd;
void Must(bool goed,const std::string& wat,const std::string& meer="") { if(goed) return; ++fout; if(gezegd[wat]++<4) std::printf("FAIL %s  %s\n",wat.c_str(),meer.c_str()); }
constexpr double Dt=1./60.;
std::string F(double v) { char b[32]; std::snprintf(b,sizeof b,"%.2f",v); return b; }
std::string Waar(const Pose& p) { return F(p.x-HomeX)+" "+F(p.y-HomeY)+" "+F(p.z-HomeZ); }
const std::vector<Block>& Muren()
{
    static std::vector<Block> al; static bool deed=false; if(deed) return al; deed=true; std::FILE* f=std::fopen("Tests/World.txt","rb"); if(!f) { Must(false,"Tests/World.txt is missing"); return al; }
    static char regel[4096]; while(std::fgets(regel,sizeof regel,f)) if(regel[0]=='W') {
        Block b{}; int deck=0,firm=0; double turn=0.; const int n=std::sscanf(regel+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm); if(n<7 || std::hypot(b.x-HomeX,b.y-HomeY)>120.+std::hypot(b.halfX,b.halfY)) continue;
        b.turn=turn; b.deck=deck!=0; b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; al.push_back(b); }
    std::fclose(f); return al;
}
std::unique_ptr<Game> Nieuw() { auto g=std::make_unique<Game>(); g->Furnish(HouseInside); const auto& m=Muren(); g->walls.insert(g->walls.end(),m.begin(),m.end()); return g; }
void Zet(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=HomeX+x; p.y=HomeY+y; p.z=HomeZ+z; p.yaw=yaw; g.airborne=false; }
void Laat(Game& g,double s,Control c={}) { for(double t=0.;t<s;t+=Dt) { g.Step(c,Dt); c.use=c.jump=false; } }
void Druk(Game& g) { Control c; c.use=true; g.Step(c,Dt); }
// Does he stand well: on a floor, clear of the walls, and does one of four ways lead somewhere?
void Staat(const Game& g,const std::string& wie)
{
    const Pose& p=g.Player(); Must(!g.speelkamer.Busy() && !g.Hauled(),wie+": he is out"); if(g.klein.on) return;
    Must(!g.Obstructed(p.x,p.y,p.z+.05,.30),wie+": he stands in something",Waar(p)); const double vloer=g.Floor(p.x,p.y,p.z+.1); Must(std::abs(vloer-p.z)<.25,wie+": his feet are on a floor",Waar(p)+" floor "+F(vloer-HomeZ));
    double verst=0.; for(int k=0;k<8 && verst<1.2;k++) { auto h=std::make_unique<Game>(g); Control c; c.go=1.; c.viewYaw=k*.7854; const Pose van=h->Player(); for(int i=0;i<60;i++) h->Step(c,Dt); verst=std::max(verst,std::hypot(h->Player().x-van.x,h->Player().y-van.y)); }
    Must(verst>1.,wie+": he can walk on",Waar(p)+" "+F(verst));
}
}

int main(int argc,char** argv)
{
    using speelkamer::Kleine; using speelkamer::Grote; const int keren=argc>1?std::atoi(argv[1]):60;
    // ---- The ground in the garden is as flat as the map says.
    {
        racebaan::Racebaan b; racebaan::Klaar(b,1); double hoogst=0.,laagst=0.; for(const auto& v:b.banen) for(const auto& p:v.p) { const double t=Terrain(HomeX+p.at.x,HomeY+p.at.y)-HomeZ; hoogst=std::max(hoogst,t); laagst=std::min(laagst,t); }
        std::printf("the bare ground under the great track lies between %.3f and %.3f of his floor\n",laagst,hoogst); Must(hoogst<.02,"the ground does not come up through the track",F(hoogst));
    }
    auto g=Nieuw(); g->SetActiveForTest(Striker); Laat(*g,.1); Zet(*g,7.6,14.1,5.02); Laat(*g,.3);
    Must(g->speelkamer.kern && g->speelkamer.kern->Klaar(),"the tracks are there when he is home"); auto& s=g->speelkamer; if(!s.kern) return 1; auto& k=*s.kern;
    // ---- The small one: E beside it, gas, round and round, and out again.
    Must(k.Bij(*g)==Kleine,"beside the small round",std::to_string(k.Bij(*g))); Druk(*g); Must(s.Busy() && g->Hauled() && k.welke==Kleine,"one button and he sits in it"); Must(k.model[0]==g->model[Striker],"it is the ride that he sat in last");
    { Control c; c.go=1.; for(double t=0.;t<40.;t+=Dt) g->Step(c,Dt); const auto& a=k.Rit().autos[0]; std::printf("small: 40 s of gas, %d rounds, %.0f m, %d loops, shot %d times, fell %d\n",a.ronde,a.ver,a.lus,a.schoot,a.viel); Must(a.ronde>=5 && a.lus>=5 && a.viel==0,"round and round on the small one");
      Must(std::hypot(g->Player().x-HomeX-a.at.x,g->Player().y-HomeY-a.at.y)<1.e-6,"he is where his car is"); }
    Druk(*g); Staat(*g,"out of the small one"); { const auto was=k.Rit().autos[0].at; (void)was; Laat(*g,4.); for(const auto& a:k.Rit().autos) Must(std::abs(a.v)<.03,"a car without a driver stands still",F(a.v)); }
    { const auto hier=k.Rit().autos[0].at; Zet(*g,hier.x,hier.y+(hier.y>16.3?.75:-.75),5.02); Laat(*g,.1); if(k.Bij(*g)==Kleine) { Druk(*g); Must(Lang(k.Rit().autos[0].at-hier)<.6,"he goes on where he left it"); Druk(*g); } }
    // ---- The great one: from the doll's house, twice round the whole house.
    Zet(*g,speelkamer::Poppenhuis.x,speelkamer::Poppenhuis.y-1.05,5.02,1.57); Laat(*g,.3); Must(k.Bij(*g)==Grote,"beside the doll's house",std::to_string(k.Bij(*g))); Druk(*g); Must(s.Busy() && k.welke==Grote && s.Groot(),"the great one lies there");
    { Control c; c.go=1.; for(double t=0.;t<150.;t+=Dt) g->Step(c,Dt); const auto& a=k.Rit().autos[0]; std::printf("great: 150 s of gas, %d rounds, %.0f m, %d loops, %d jumps, fell %d\n",a.ronde,a.ver,a.lus,a.sprong,a.viel); Must(a.ronde>=1 && a.viel==0,"round the whole house"); }
    // ---- A wild child: out and in again wherever he is, and everything that moves him elsewhere.
    std::mt19937 dobbel(28); const auto D=[&](double a,double b) { return a+(b-a)*double(dobbel()%10000)/10000.; }; int uit=0,terug=0; double verst=0.; std::map<int,int> hoog;
    for(int n=0;n<keren;n++) {
        if(!s.Busy()) { Zet(*g,speelkamer::Poppenhuis.x,speelkamer::Poppenhuis.y-1.05,5.02,1.57); Laat(*g,.1); Druk(*g); Must(s.Busy(),"in again"); }
        const double lang=D(1.,24.); Control c; double om=0.; for(double t=0.;t<lang;t+=Dt) { if((om-=Dt)<0.) { om=D(.2,1.5); c.go=dobbel()%6?1.:0.; c.brake=dobbel()%9==0; c.steer=double(int(dobbel()%3)-1)*(dobbel()%3?.3:1.); c.boost=dobbel()%2; } c.jump=dobbel()%50==0; g->Step(c,Dt); }
        const auto a=k.Rit().autos[0]; const Pose was=g->Player(); const int hoe=n%7;
        if(hoe<5) Druk(*g); else if(hoe==5) { Control r; r.reset=true; g->Step(r,Dt); } else { g->Summon(FindModel("Kever")); Must(!s.Busy() && !g->Hauled(),"called his ride: out of the toy"); g->SetActiveForTest(Foot); Zet(*g,9.,18.6,5.02); Laat(*g,.3); continue; }
        const Pose& p=g->Player(); const double ver=std::hypot(p.x-was.x,p.y-was.y); ++uit; verst=std::max(verst,ver); terug+=ver>4.; ++hoog[int(std::floor((p.z-HomeZ)/4.5))]; Staat(*g,"out at "+F(a.at.x)+" "+F(a.at.y)+" "+F(a.at.z));
        Must(p.z-HomeZ<a.at.z+.7,"never higher than his car",Waar(p)+" car "+F(a.at.z));
        if(ver<4. && dobbel()%2) { Laat(*g,.2); const int bij=k.Bij(*g); Druk(*g); if(bij==Grote) Must(s.Busy() && Lang(k.Rit().autos[0].at-a.at)<12.,"in again near where he got out",F(Lang(k.Rit().autos[0].at-a.at))); }
    }
    std::printf("got out %d times: farthest %.1f m from his car, %d times back where he came from; per floor",uit,verst,terug); for(const auto& [h,m]:hoog) std::printf(" %d:%d",h,m); std::puts(""); Must(terug*5<=uit,"hardly ever back to where he came from",std::to_string(terug));
    // ---- Restart, a trip, the box of the great one, and a mouse beside it.
    if(!s.Busy()) { Zet(*g,speelkamer::Poppenhuis.x,speelkamer::Poppenhuis.y-1.05,5.02,1.57); Laat(*g,.1); Druk(*g); } g->Restart(); Must(!g->Hauled(),"a new game: out of it");
    Zet(*g,7.6,14.1,5.02); Laat(*g,.2); Druk(*g); Must(s.Busy(),"and in again after that"); g->Travel(3); Must(!g->Hauled(),"a trip: out of it");
    Zet(*g,2.6,18.6,5.02); Laat(*g,160.); Must(!s.Groot(),"after a while the great one lies in its box again");
    Zet(*g,7.6,14.62,5.02); Laat(*g,.1); g->klein.Drink(*g,klein::Fles::Klein); Laat(*g,4.); { Pose& p=g->fleet[Foot]; p.x=HomeX+7.6; p.y=HomeY+14.75; p.z=HomeZ+5.02; } Laat(*g,.3); Must(g->klein.Muisje(),"as small as a mouse"); Must(k.Bij(*g)==Kleine,"a mouse beside the small one",Waar(g->Player()));
    Druk(*g); Must(s.Busy(),"a mouse gets in as well"); { Control c; c.go=1.; for(double t=0.;t<6.;t+=Dt) g->Step(c,Dt); } Druk(*g); Must(!s.Busy() && g->klein.Muisje(),"and gets out as a mouse"); Laat(*g,1.); { const Pose& p=g->Player(); Must(std::abs(p.z-HomeZ-5.)<.5,"on the floor of his room",Waar(p)); } g->klein.Drop(*g); Staat(*g,"himself again");
    // ---- His doll's house is solid, and he never gets stuck in it.
    Zet(*g,speelkamer::Poppenhuis.x,speelkamer::Poppenhuis.y-1.6,5.02,1.5708); { Control c; c.go=1.; c.viewYaw=1.5708; for(int i=0;i<90;i++) g->Step(c,Dt); Must(g->Player().y-HomeY<speelkamer::Poppenhuis.y-speelkamer::PopY,"he does not walk through the doll's house",Waar(g->Player())); }
    Zet(*g,speelkamer::Poppenhuis.x+.1,speelkamer::Poppenhuis.y,5.02,0.); { Control c; c.go=1.; for(int i=0;i<90;i++) g->Step(c,Dt); Must(g->Player().x-HomeX>speelkamer::Poppenhuis.x+speelkamer::PopX+.2,"and walks out of it",Waar(g->Player())); }
    // ---- What it costs.
    { Zet(*g,7.6,14.1,5.02); Laat(*g,.2); Druk(*g); Control c; c.go=1.; const auto t0=std::chrono::steady_clock::now(); for(int i=0;i<2400;i++) s.Step(*g,c,Dt); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()/2400.; std::printf("a step with four cars: %.4f ms\n",ms); Must(ms<.2,"it is cheap",F(ms)); }
    std::puts(fout?"FAILED":"PASS"); return fout?1:0;
}
