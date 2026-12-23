// Boats against the land itself: quays, the sides of canals, cliffs. Every boat goes at them with full throttle, straight on, at an angle,
// steering along or against it. No part of the hull may be in the bank for a tenth of a second (more than a hand's breadth), nor for one picture deeper than .8 m, and he always gets away from it again.
//   Banks [runs]        BANKS_ONE=n: that run step by step
#undef NDEBUG
#include "IslandCityPlan.h"
#include "IslandOutline.h"
#include "IslandSim.h"
#include "IslandSites.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace island;
namespace
{
constexpr double Tau0=6.283185307179586,Dt=1./60.;
struct Dice { uint64_t s; explicit Dice(uint64_t n):s(n*0x9E3779B97F4A7C15ull+99) { for(int i=0;i<4;i++) Next(); } uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; } double R(double a,double b) { return a+(b-a)*double(Next()>>11)/9007199254740992.; } int N(int n) { return int(R(0.,n)); } };
struct Case { int model=0; double x=0.,y=0.,yaw=0.; bool canal=false; };
struct Told { double deep=0.,worst=0.,out=0.,still=0.; bool ran=false; Case at; };
bool Steep(double x,double y) { return Terrain(x,y)>.9 && std::hypot(Terrain(x+.7,y)-Terrain(x-.7,y),Terrain(x,y+.7)-Terrain(x,y-.7))>1.1; }
// How deep the hull is in the land, measured here and not by the game: every half metre of its outline that lies over land that stands
// out of the water higher than its deck line, and the way back to the water in the best of 32 directions. On a beach the bow may slide up.
double Depth(const Outline& o,const Pose& p)
{
    const Rim& r=o.rims[0]; const double c=std::cos(p.yaw),s=std::sin(p.yaw); double deep=0.;
    for(int i=0;i<r.count;i++) { const int j=(i+1)%r.count,n=std::max(1,int(std::hypot(r.x[j]-r.x[i],r.y[j]-r.y[i])/.5));
        for(int k=0;k<n;k++) { const double t=double(k)/n,a=r.x[i]+(r.x[j]-r.x[i])*t,b=r.y[i]+(r.y[j]-r.y[i])*t,x=p.x+a*c-b*s,y=p.y+a*s+b*c;
            // Steep land from .8 above his waterline, and any land from two metres.
            for(const double level:{p.z+.8,p.z+2.}) { if(Terrain(x,y)<level) continue;
                double best=30.; for(int q=0;q<32;q++) { const double ax=std::cos(q*Tau0/32.),ay=std::sin(q*Tau0/32.); for(double far=.05;far<best;far+=.05) if(Terrain(x+ax*far,y+ay*far)<level) { best=far; if(level<p.z+1.5 && Terrain(x+ax*(far-.7),y+ay*(far-.7))-Terrain(x+ax*(far+.35),y+ay*(far+.35))<.9) best=0.; break; } }
                if(best<30.) deep=std::max(deep,best);
            }
        } }
    return deep;
}
// A place in the water with a steep bank not far away, and the bow towards it.
bool Find(Dice& d,const std::vector<int>& boats,Case& c)
{
    c.model=boats[size_t(d.N(int(boats.size())))]; const double size=ModelAt(c.model).length;
    c.canal=d.N(2)==0 && size<11.;
    for(int n=0;n<4000;n++) {
        if(c.canal) { const auto& all=wijk::Of(d.N(2)).canals; if(all.empty()) return false; const auto& k=all[size_t(d.N(int(all.size())))]; const Waypoint& w=k.line[size_t(d.N(int(k.line.size())))]; c.x=w.x; c.y=w.y; }
        else { c.x=d.R(-world::HalfX,world::HalfX); c.y=d.R(-world::HalfY,world::HalfY); }
        if(Terrain(c.x,c.y)>-1.6 || Terrain(c.x,c.y)<-14.) continue;
        const double a=d.R(0.,Tau0);
        for(double r=size*.5+1.;r<(c.canal?18.:40.);r+=.35) {
            const double x=c.x+r*std::cos(a),y=c.y+r*std::sin(a),h=Terrain(x,y);
            if(h<-.3) continue;
            if(!Steep(x+.3*std::cos(a),y+.3*std::sin(a))) break;
            c.yaw=a+d.R(-1.1,1.1); return true;
        }
    }
    return false;
}
Told Ram(const Game& world,int n,const std::vector<int>& boats,bool say)
{
    Told t; Dice d{uint64_t(n)+1}; if(!Find(d,boats,t.at)) return t;
    auto g=std::make_unique<Game>(world); g->Summon(t.at.model); const Vehicle v=g->active;
    if(g->KindOf(v)!=Kind::Boat) return t;
    Pose& p=g->fleet[v]; p.x=t.at.x; p.y=t.at.y; p.z=.13; p.yaw=t.at.yaw; p.speed=d.R(0.,1.)*ModelAt(t.at.model).drive.top; p.pitch=p.bank=0.;
    if(Depth(OutlineOf(g->Ride()),p)>.0 || Buried(*g,v,p)>.02) return t;       // no room for a boat like this here
    double last[6]={}; int at=0; const auto felt=[&](double deep) { t.worst=std::max(t.worst,deep); last[at++%6]=deep; t.deep=std::max(t.deep,*std::min_element(last,last+6)); };      // so long as he sees it, and the one picture in which he hits it
    t.ran=true; Control c; c.go=1.; c.steer=double(d.N(3)-1); c.boost=d.N(3)==0; double far=0.; Pose stood=p;
    for(double s=0.;s<5.;s+=Dt) {
        if(s>2.5 && s<2.5+Dt) c.steer=double(d.N(3)-1);
        g->Step(c,Dt); const Pose& q=g->Player(); if(g->active!=v || g->crash.lost==v) { t.out=99.; return t; }
        const double deep=Depth(OutlineOf(g->Ride()),q); if(g->hoist<=0.) felt(deep);
        if(say && (int(s*60.)%6==0 || deep>.1)) std::printf("%5.2f %9.2f %9.2f %5.2f yaw %5.2f v %5.1f steer %.0f deep %.3f land %.2f hoist %.1f\n",s,q.x,q.y,q.z,q.yaw,q.speed,c.steer,deep,Terrain(q.x,q.y),g->hoist);
    }
    // And away again: backwards, and when that does not help forwards with the wheel over.
    stood=g->Player();
    for(int k=0;k<4 && far<4.;k++) for(double s=0.;s<3. && far<4.;s+=Dt) {
        c=Control{}; (k%2?c.go:c.brake)=1.; c.steer=k<2?0.:k==2?1.:-1.; g->Step(c,Dt); if(g->active!=v) break;
        const Pose& q=g->Player(); far=std::max(far,std::hypot(q.x-stood.x,q.y-stood.y)); t.still+=Dt; if(g->hoist<=0.) felt(Depth(OutlineOf(g->Ride()),q));
        if(say && int(s*60.)%6==0) std::printf(" back %d %5.2f %9.2f %9.2f yaw %5.2f v %5.1f deep %.3f away %.1f\n",k,s,q.x,q.y,q.yaw,q.speed,Depth(OutlineOf(g->Ride()),q),far);
    }
    t.out=far; return t;
}
}
int main(int argc,char** argv)
{
    auto world=std::make_unique<Game>(); world->Settle();
    std::vector<int> boats; for(int m=0;m<ModelCount();m++) if(ModelAt(m).kind==Kind::Boat && ModelAt(m).length<40.) boats.push_back(m);
    if(const char* one=std::getenv("BANKS_ONE")) { const Told t=Ram(*world,std::atoi(one),boats,true); std::printf("%s ran %d deep %.3f away %.1f after %.1f s\n",ModelAt(t.at.model).id,t.ran,t.deep,t.out,t.still); return 0; }
    const int runs=argc>1?std::atoi(argv[1]):600; std::vector<Told> all(size_t(runs),Told{}); std::atomic<int> next{0}; std::vector<std::thread> crew;
    for(int j=0;j<2;j++) crew.emplace_back([&] { for(int n;(n=next++)<runs;) all[size_t(n)]=Ram(*world,n,boats,false); }); for(auto& c:crew) c.join();
    int ran=0,canal=0,in=0,held=0; double worst=0.,slow=0.;
    for(int n=0;n<runs;n++) { const Told& t=all[size_t(n)]; if(!t.ran) continue; ++ran; canal+=t.at.canal; worst=std::max(worst,t.worst); slow=std::max(slow,t.still);
        const bool deep=t.deep>.25 || t.worst>.8,stuck=t.out<4.; in+=deep; held+=stuck; if((deep || stuck) && in+held<25) std::printf("  run %d: %s %s at %.1f %.1f yaw %.2f: %.2f m in the bank, %.1f m away after %.1f s\n",n,ModelAt(t.at.model).id,t.at.canal?"in a canal":"at the coast",t.at.x,t.at.y,t.at.yaw,t.deep,t.out,t.still); }
    std::printf("%d boats against a bank (%d in canals): %d went into it, %.2f m at most; %d did not get away, the slowest took %.1f s\n",ran,canal,in,worst,held,slow);
    { Game& g=*world; g.Summon(boats[0]); Pose& p=g.fleet[g.active]; const auto a=std::chrono::steady_clock::now(); double sum=0.; for(int i=0;i<200000;i++) sum+=Terrain(p.x+i*.01,p.y); std::printf("the land asked: %.2f us each time (%.0f)\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()/.2,sum*0.); }
    const bool good=ran>runs/3 && in<=ran/100 && held<=ran/100;
    std::puts(good?"BANKS PASS":"BANKS WRONG"); return good?0:1;
}
