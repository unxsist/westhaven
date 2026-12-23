// What lives in the wild (IslandDierenWild.cpp): every family is put down where it belongs, he stands still, walks, runs, jumps,
// honks and strokes, and they do what they should. Then a walk over the whole island: whom does he meet, and when?
// WILD_WHO=0..3 only that family, WILD_TRACE=1 says what happens, WILD_PLACES=n that many places.
#include "IslandSim.h"
#include "IslandDierenWild.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

using namespace island;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; if(poor<60) std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Frame=1./60.;
using Wild=Dieren::Wild;
struct Rand { unsigned s; double operator()() { s=s*1664525u+1013904223u; return double(s>>8)*(1./16777216.); } };
bool luid=false;
struct Seen { double hop=0.,spin=0.,wall=0.,under=0.,time=0.; };
struct Oog { double x[Wild::Meest]={},y[Wild::Meest]={},z[Wild::Meest]={},yaw[Wild::Meest]={}; bool on[Wild::Meest]={}; };
double Wrap(double a) { while(a>3.14159) a-=6.28319; while(a<-3.14159) a+=6.28319; return a; }
void Tick(Game& g,const Control& c,Seen& s,Oog& o)
{
    g.Step(c,Frame); g.dieren.Show(g,Frame);
    for(int i=0;i<Wild::Meest;i++) {
        const auto& w=g.dieren.wild->alle[size_t(i)]; if(!w.is) { o.on[i]=false; continue; }
        Must(std::isfinite(w.x+w.y+w.z+w.yaw+w.speed+w.roll+w.deep),"a wild one is somewhere"); s.time+=Frame;
        if(o.on[i] && luid) { const double v3=std::hypot(std::hypot(w.x-o.x[i],w.y-o.y[i]),w.z-o.z[i])/Frame; if(v3>14.) std::printf("    %d leaps %.1f m/s: z %.2f to %.2f, swims %d air %d, land %.2f floor %.2f water %.2f\n",i,v3,o.z[i],w.z,w.swims,w.air,Terrain(w.x,w.y),g.Floor(w.x,w.y,w.z+.7),g.Water(w.x,w.y,w.z+.5)); }
        if(o.on[i]) { s.hop=std::max(s.hop,std::hypot(std::hypot(w.x-o.x[i],w.y-o.y[i]),w.z-o.z[i])/Frame); s.spin=std::max(s.spin,std::abs(Wrap(w.yaw-o.yaw[i]))/Frame); }
        if(g.Obstructed(w.x,w.y,w.z+.1,.05,.5)) s.wall+=Frame;
        if(!w.air && w.z<Terrain(w.x,w.y)-.6) s.under+=Frame;
        float bone[dino::MostBones*12]; w.body.Export(bone); float sum=0.f; for(float f:bone) sum+=f; Must(std::isfinite(sum),"the bones of a wild one are numbers");
        o.x[i]=w.x; o.y[i]=w.y; o.z[i]=w.z; o.yaw[i]=w.yaw; o.on[i]=true;
    }
}
void Put(Game& g,double x,double y) { g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p.x=x; p.y=y; p.z=g.Floor(x,y,Terrain(x,y)+1.); p.speed=p.vz=0.; g.airborne=false; g.swim=false; }
double Near(const Game& g,int v,int from=0) { double best=1.e9; const Pose& p=g.fleet[Foot]; for(int i=Wild::Eerste[v]+from;i<Wild::Eerste[v+1];i++) { const auto& w=g.dieren.wild->alle[size_t(i)]; if(w.is) best=std::min(best,std::hypot(w.x-p.x,w.y-p.y)); } return best; }
}
int main()
{
    const char* e=std::getenv("WILD_WHO"); const int only=e?std::atoi(e):-1; const bool loud=std::getenv("WILD_TRACE")!=nullptr; luid=loud; const char* q=std::getenv("WILD_PLACES"); const int places=q?std::atoi(q):6;
    static const double Hour[4]={16.,7.2,13.,12.};
    for(int v=0;v<4;v++) {
        if(only>=0 && v!=only) continue;
        Rand dice{unsigned(91+v)}; Seen s; int done=0,came=0,stroked=0,fled=0,jumped=0,tries=0; double first=0.; auto gp=std::make_unique<Game>(); Game& g=*gp; g.Restart(); g.weather.hour=Hour[v]; g.dieren.kent=0; { Oog o; Tick(g,{},s,o); }
        while(done<places && tries++<60000) {
            const double x=-3500.+7000.*dice(),y=-3500.+7000.*dice(); if(!g.dieren.wild->Past(g,v,x,y)) continue;
            // Somewhere 24 m further on dry land he can stand.
            bool found=false; double hx=0.,hy=0.; for(int n=0;n<16 && !found;n++) { const double a=n*.3927; hx=x+(v==2?9.:24.)*std::cos(a); hy=y+(v==2?9.:24.)*std::sin(a); found=Terrain(hx,hy)>.5 && (v!=2 || Terrain(hx,hy)<1.4) && !g.Obstructed(hx,hy,Terrain(hx,hy)+.1,.5,1.6) && std::abs(Surface(hx,hy)-Terrain(hx,hy))<.3; } if(!found) continue;
            for(int k=0;k<Wild::Volken;k++) g.dieren.wild->Weg(k);
            g.dieren.kent=0; Put(g,hx,hy); if(!g.dieren.wild->Zet(g,g.dieren,v,x,y)) continue;
            ++done; Oog o; Control c; g.weather.hour=Hour[v]; const int from=v==0?1:0;
            double t=0.; const double ring=v==2?6.:3.4; for(;t<60. && Near(g,v,from)>ring;t+=Frame) Tick(g,c,s,o);
            const bool here=Near(g,v,from)<=ring; came+=here; first+=here?t:0.; if(loud) std::printf("  %s at %.0f %.0f: %s after %.0f s\n",Wild::Naam(v),x,y,here?"with him":"stayed away",t); if(loud && !here && v==2) for(int i=Wild::Eerste[2];i<Wild::Eerste[3];i++) { const auto& w=g.dieren.wild->alle[size_t(i)]; std::printf("    %.1f %.1f %.1f swims %d deep %.1f doet %d, troep %.1f %.1f trust %.2f schrik %.1f, he %.1f %.1f %.1f\n",w.x,w.y,w.z,w.swims,g.Water(w.x,w.y,Terrain(w.x,w.y)+.5)-Terrain(w.x,w.y),int(w.doet),g.dieren.wild->troepen[2].x,g.dieren.wild->troepen[2].y,g.dieren.wild->troepen[2].vertrouwen,g.dieren.wild->troepen[2].schrik,hx,hy,g.fleet[Foot].z); }
            for(int n=0;n<240;n++) Tick(g,c,s,o);
            if(here && v!=2) {
                bool got=false; for(int n=0;n<900 && !got;n++) { int who=-1; if(g.dieren.Near(g,&who)==Dieren::Offer::Stroke && who>=Dieren::Wilde) { Control u; u.use=true; Tick(g,u,s,o); got=g.dieren.petting>0. && g.dieren.pats==who; } else { const auto& w=g.dieren.wild->alle[size_t(Wild::Eerste[v]+from+(v==1?3:0))]; Pose& p=g.fleet[Foot]; const double d=std::hypot(w.x-p.x,w.y-p.y); Control u; if(d>1.1 && d<8. && n%3==0) { p.yaw=std::atan2(w.y-p.y,w.x-p.x); p.x+=.02*std::cos(p.yaw); p.y+=.02*std::sin(p.yaw); } Tick(g,u,s,o); } }
                if(loud && !got) { std::printf("    not stroked: trust %.2f fright %.1f, petting %.1f, busy %d;",g.dieren.wild->troepen[size_t(v)].vertrouwen,g.dieren.wild->troepen[size_t(v)].schrik,g.dieren.petting,g.dieren.Busy()); for(int i=Wild::Eerste[v];i<Wild::Eerste[v+1];i++) { const auto& w=g.dieren.wild->alle[size_t(i)]; const Pose& p=g.fleet[Foot]; std::printf(" %d: %.1f m, %.1f up, does %d;",i-Wild::Eerste[v],std::hypot(w.x-p.x,w.y-p.y),w.z-p.z,int(w.doet)); } std::printf("\n"); }
                stroked+=got && Wild::Kent(g.dieren,v); for(int n=0;n<200;n++) Tick(g,c,s,o);
            }
            if(v==3 && here) { Control u; u.jump=true; Tick(g,u,s,o); if(loud) { const Pose& p=g.fleet[Foot]; std::printf("    he jumps %d, petting %.1f:",g.airborne,g.dieren.petting); for(int k=0;k<9;k++) { const auto& w=g.dieren.wild->alle[size_t(Wild::Eerste[3]+k)]; std::printf(" %.0fm%s%s%s hop %.2f",std::hypot(w.x-p.x,w.y-p.y),w.swims?" swims":"",w.buik?" belly":"",w.air?" air":"",w.hop); } std::printf("\n"); } int up=0,close=0; for(int k=0;k<9;k++) { const auto& w=g.dieren.wild->alle[size_t(Wild::Eerste[3]+k)]; const Pose& p=g.fleet[Foot]; close+=!w.swims && std::hypot(w.x-p.x,w.y-p.y)<22.; } bool was[9]={}; for(int n=0;n<150;n++) { Tick(g,c,s,o); for(int k=0;k<9;k++) if(g.dieren.wild->alle[size_t(Wild::Eerste[3]+k)].air) was[k]=true; } for(bool w:was) up+=w; jumped+=up>0 && up>=close-1; if(loud) std::printf("    %d of nine jump along\n",up); }
            // And he storms at them, honking and all.
            if(v<2) { g.dieren.wild->troepen[size_t(v)].vertrouwen=0.; Pose& p=g.fleet[Foot]; const double away=Near(g,v); (void)away; for(int n=0;n<420;n++) { const auto& t2=g.dieren.wild->troepen[size_t(v)]; p.yaw=std::atan2(t2.wy-p.y,t2.wx-p.x); p.speed=6.; Control u; u.go=1.; u.boost=true; Tick(g,u,s,o); } fled+=Near(g,v)>12. || !g.dieren.wild->troepen[size_t(v)].is; if(loud) std::printf("    he runs at them: %.0f m away\n",Near(g,v)); }
        }
        std::printf("%-9s %d places: %d come to him (after %.0f s), %d let him stroke them, %d get away, %d jump along; fastest %.1f m/s, turns %.1f rad/s, in a wall %.2f%%, under ground %.2f%%\n",Wild::Naam(v),done,came,came?first/came:0.,stroked,fled,jumped,s.hop,s.spin,100.*s.wall/std::max(1.,s.time),100.*s.under/std::max(1.,s.time));
        if(done) { Must(came*10>=done*7,std::string(Wild::Naam(v))+" come to who stands still"); if(v!=2) Must(stroked*2>=came,std::string(Wild::Naam(v))+" let him stroke them"); if(v<2) Must(fled*10>=done*7,std::string(Wild::Naam(v))+" get away from who storms at them"); if(v==3) Must(jumped*2>=came,"penguins jump along"); Must(s.hop<21.,std::string(Wild::Naam(v))+" do not leap from place to place"); Must(s.wall<.01*s.time,std::string(Wild::Naam(v))+" keep out of the walls"); Must(s.under<.005*s.time,std::string(Wild::Naam(v))+" stay above ground"); }
    }
    if(only<0 || only==9) {
        // Whom does he meet? He walks about in the green, on the white and along the water, at five moments of the day.
        const double Hours[5]={6.8,10.,14.,18.5,22.}; auto g0=std::make_unique<Game>(); g0->Restart(); int met[5][Wild::Volken]={},walks=0; for(int v=4;v<Wild::Volken;v++) { int n=0; double x,y; for(int i=-16;i<16;i++) for(int j=-16;j<16;j++) n+=g0->dieren.wild->Woont(*g0,v,i,j,x,y); std::printf("%s: %d homes; ",Wild::Naam(v),n); } std::printf("\n"); Rand dice{5}; double cost=0.; long steps=0; auto gp=std::make_unique<Game>(); Game& g=*gp; g.Restart(); g.dieren.kent=0;
        for(int k=0,tries=0;k<places*4 && tries<9000;tries++) {
            const double x=-3500.+7000.*dice(),y=-3500.+7000.*dice(),z=Terrain(x,y); if(z<.6 || g.Obstructed(x,y,z+.1,.5,1.6) || Reserved(x,y)) continue; ++k;
            for(int h=0;h<5;h++) { for(int v=0;v<Wild::Volken;v++) g.dieren.wild->Weg(v); for(auto& t:g.dieren.wild->troepen) t.rust=0.; Put(g,x,y); g.weather.hour=Hours[h]; g.fleet[Foot].yaw=dice()*6.28; bool is[Wild::Volken]={};
                const auto t0=std::chrono::steady_clock::now(); for(int n=0;n<2400;n++) { Control c; c.go=.5; c.steer=.2*std::sin(n*.004); g.Step(c,1./30.); ++steps; for(int v=0;v<Wild::Volken;v++) is[v]|=g.dieren.wild->troepen[size_t(v)].is && Near(g,v)<60.; } cost+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
                for(int v=0;v<Wild::Volken;v++) met[h][v]+=is[v]; }
            ++walks;
        }
        std::printf("%d walks of 80 s, seen within 60 m, of a hundred:\n   hour ",walks); for(int v=0;v<Wild::Volken;v++) std::printf("%10s",Wild::Naam(v)); std::printf("\n"); for(int h=0;h<5;h++) { std::printf("  %5.1f ",Hours[h]); for(int v=0;v<Wild::Volken;v++) std::printf("%9.0f%%",100.*met[h][v]/std::max(1,walks)); std::printf("\n"); }
        std::printf("the whole game: %.3f ms a step\n",cost*1000./double(std::max(1L,steps)));
    }
    std::printf(poor?"ISLAND_WILD_FAIL %d\n":"ISLAND_WILD_PASS\n",poor); return poor?1:0;
}
