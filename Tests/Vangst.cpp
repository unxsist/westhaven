// The net at the end of the pier: every turn brings what it should, what comes up lies on the planks and leaves again, a swimmer is scooped up and set down
// on his feet, he can always get out, and two games that hear of each other see the same. Cases: reeks samen vriend wild.
#undef NDEBUG
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace island;
namespace {
int poor=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++poor; } }
constexpr double Dt=1./60.;
using N=Vangst; using C=N::Catch;
const char* Name(C c) { static const char* const All[]={"boot","fish","crab","chest","bike","octopus","duck","friend","nothing"}; return All[int(c)]; }
std::unique_ptr<Game> Yard()
{
    auto g=std::make_unique<Game>();
    for(double s:{-1.,1.}) g->walls.push_back({PierX+s*N::WinchX,N::WinchY,.42,.46,Ground+1.2});
    g->walls.push_back({PierX,N::MastY,.40,.40,Ground+9.}); g->Settle(); return g;
}
void Put(Game& g,double x,double y,double z=Ground) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=PierX+x; p.y=y; p.z=z; p.yaw=1.5708; g.airborne=false; }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
double Gap(const N::V& a,const N::V& b) { return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); }
struct Dice { unsigned s; double R(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double(s>>8)/16777216.; } };
}
int main(int argc,char** argv)
{
    const auto Want=[&](const char* what) { return argc<2 || !std::strcmp(argv[1],what); };
    if(Want("reeks")) {
        // Fifteen turns alone, he stands beside it.
        auto g=Yard(); auto& v=g->werf.vangst; Control e; e.use=true;
        for(int n=1;n<=15;n++) {
            Put(*g,-N::WinchX,N::WinchY-1.); Loop(*g,.4); Must(g->werf.Near(*g)==Werf::Offer::Winch,"no winch"); const int had=v.events; g->Step(e,Dt); Must(v.count==n && v.events>had,"the winch does nothing at once");
            N::V was=v.Ring(); double fast=0.,low=99.,armFast=0.,when=0.; int which=0; bool lay=false,on=true; N::V arms[N::Arms],went[N::Arms]; for(int i=0;i<N::Arms;i++) arms[i]=v.Arm(i,1.); const C kind=v.kind; double jump=0.; N::V at{};
            for(int i=0;i<int((kind==C::Octopus?15.6:9.)/Dt);i++) {
                g->Step({},Dt); const N::V r=v.Ring(); fast=std::max(fast,Gap(r,was)/Dt); was=r; low=std::min(low,r.z);
                if(v.Octo()) for(int k=0;k<N::Arms;k++) { const N::V a=v.Arm(k,1.); const N::V go{a.x-arms[k].x,a.y-arms[k].y,a.z-arms[k].z}; if(const double jerk=Gap(go,went[k])/Dt; v.t>N::Lift+.05 && jerk>armFast) { armFast=jerk; which=k; when=v.t-N::Lift; } went[k]=go; arms[k]=a; }
                if(v.now.kind!=C::Nothing && v.now.lies) { const N::V b{v.now.at.x,v.now.at.y,v.now.at.z}; if(lay) jump=std::max(jump,Gap(b,at)/Dt); at=b; if(!lay) on=std::abs(b.x-PierX)<N::Edge-.5 && b.y<N::EndY-2.; lay=true; }
                Must(std::isfinite(r.x+r.y+r.z),"not a number");
            }
            const Pose& p=g->Player(); std::printf("%2d %-8s net to %5.1f m, %4.1f m/s; arms change at most %4.1f m/s in a frame; lies %d, moves %4.1f m/s; he stands at %.1f %.1f %.1f\n",n,Name(kind),low,fast,armFast,int(lay),jump,p.x-PierX,p.y,p.z);
            Must(low<-2. ,"the net does not go down"); Must(fast<34.,"the net leaps"); if(kind==C::Octopus) std::printf("   most sudden: arm %d at %.2f s\n",which,when); Must(armFast<8.,"an arm leaps"); Must(kind==C::Octopus || (lay && on),"nothing on the planks"); Must(jump<13.,"what lies there leaps"); Must(!g->airborne && p.z>Ground-.3 && std::abs(p.x-PierX)<N::Edge,"he was pushed off");
        }
        // The crab goes home by itself, and so does the bicycle.
        for(int n:{3,6}) { Put(*g,-N::WinchX,N::WinchY-1.); Loop(*g,.4); v.count=n-1; g->Step(e,Dt); const C kind=v.kind; double s=0.; while(s<60. && (v.t<N::Over+.1 || v.now.kind!=C::Nothing)) { g->Step({},Dt); s+=Dt; } std::printf("the %s is gone after %.0f s\n",Name(kind),s); Must(s<45.,"it does not go home"); }
        // The duck: jump on it, and higher every time.
        Put(*g,-N::WinchX,N::WinchY-1.); Loop(*g,.4); v.count=6; g->Step(e,Dt); Loop(*g,9.); Must(v.now.kind==C::Duck,"no duck"); Pose& p=g->fleet[size_t(Foot)]; p.x=v.now.at.x; p.y=v.now.at.y; p.z=v.now.at.z+3.; g->airborne=true; int bounces=0; double high=0.; for(int i=0;i<60*8;i++) { p.x=v.now.at.x; p.y=v.now.at.y; const double was=p.vz; g->Step({},Dt); if(p.vz>5. && was<0.) ++bounces; high=std::max(high,p.z-Ground); } std::printf("bounced %d times, %.1f m high\n",bounces,high); Must(bounces>=3 && high<9.,"the duck does not bounce");
        // Pushed over the edge: splash, and it floats.
        Put(*g,0.,150.); Loop(*g,.5); v.now.vx=9.; Loop(*g,4.); Must(v.now.kind==C::Nothing && v.old.kind==C::Duck,"it does not float");
    }
    if(Want("samen")) {
        // Each on his own computer: one turns, the other joins; and once both at the same moment.
        auto a=Yard(),b=Yard(); Control e; e.use=true; const auto Mail=[&] { auto ta=std::move(a->werf.told),tb=std::move(b->werf.told); a->werf.told.clear(); b->werf.told.clear(); for(const auto& n:ta) b->werf.Hear(n); for(const auto& n:tb) a->werf.Hear(n); };
        for(int round=0;round<4;round++) {
            Put(*a,-N::WinchX,N::WinchY-1.); Put(*b,N::WinchX,N::WinchY-1.); Loop(*a,.5); Loop(*b,.5); const int late=round==0?0:round==1?20:round==2?60:300;
            a->Step(e,Dt); if(!late) { b->Step(e,Dt); } Mail(); for(int i=1;i<60*16;i++) { a->Step({},Dt); if(i==late) b->Step(e,Dt); else b->Step({},Dt); if(i%6==0) { Mail(); const auto& p=a->Player(); const auto& q=b->Player(); b->werf.others={{p.x,p.y,p.z}}; a->werf.others={{q.x,q.y,q.z}}; } if(i==200) std::printf("%d frames later: %s and %s, together %d %d, count %d %d, %.2f s apart\n",late,Name(a->werf.vangst.kind),Name(b->werf.vangst.kind),int(a->werf.vangst.both),int(b->werf.vangst.both),a->werf.vangst.count,b->werf.vangst.count,std::abs(a->werf.vangst.t-b->werf.vangst.t)); }
            Must(a->werf.vangst.count==b->werf.vangst.count,"they count differently"); if(late<80) Must(a->werf.vangst.kind==C::Octopus && b->werf.vangst.kind==C::Octopus,"two of them, and no octopus");
        }
    }
    if(Want("vriend")) {
        // A friend swims below the net: he comes up in it and lands on the planks; and one gets out half way.
        for(int out=0;out<2;out++) {
            auto a=Yard(),b=Yard(); Put(*a,-N::WinchX,N::WinchY-1.); Loop(*a,.4); Put(*b,.6,N::MastY+N::ArmLong,-1.2); Loop(*b,2.); Must(b->Swimming(),"he does not swim"); { Pose& p=b->fleet[size_t(Foot)]; p.x=PierX+.6; p.y=N::MastY+N::ArmLong; }
            Control e; e.use=true; a->werf.others={{b->Player().x,b->Player().y,b->Player().z}}; a->Step(e,Dt); for(const auto& n:a->werf.told) b->werf.Hear(n);
            double high=0.,fast=0.; Pose was=b->Player(); bool hung=false,off=false;
            for(int i=0;i<60*9;i++) { Control c; if(out && b->werf.on==Werf::Scooped && b->werf.since>.9 && !off) { c.use=true; off=true; } a->Step({},Dt); b->Step(c,Dt); const Pose& p=b->Player(); hung=hung || b->werf.on==Werf::Scooped; high=std::max(high,p.z); fast=std::max(fast,Distance(p,was)/Dt); was=p; }
            const Pose& p=b->Player(); std::printf("out half way %d: hung %d, %.1f m high, %.1f m/s, now at %.1f %.1f %.1f, swims %d; the other saw a %s\n",out,int(hung),high,fast,p.x-PierX,p.y,p.z,int(b->Swimming()),Name(a->werf.vangst.kind));
            Must(hung && a->werf.vangst.kind==C::Friend && b->werf.vangst.kind==C::Friend,"he was not scooped up"); Must(b->werf.on==Werf::None && !b->airborne,"he hangs there still"); if(!out) Must(std::abs(p.x-PierX)<N::Edge && p.z>Ground-.3 && p.y<N::EndY,"not on the planks"); Must(fast<40.,"he leaps");
        }
    }
    if(Want("wild")) {
        // Somebody who runs about, turns, drives against it and jumps in, for five minutes.
        auto g=Yard(); auto& v=g->werf.vangst; Dice d{77u}; Put(*g,0.,160.); int seen[9]{}; int last=0; Control c; double left=0.;
        for(int i=0;i<60*300;i++) {
            if((left-=Dt)<=0.) { left=d.R(.3,1.6); c={}; c.go=d.R(0.,1.)<.75?1.:0.; c.viewYaw=d.R(-3.14,3.14); const Pose& p=g->Player(); if(d.R(0.,1.)<.6) c.viewYaw=std::atan2(N::WinchY-1.-p.y,PierX+(d.R(0.,1.)<.5?1.:-1.)*N::WinchX-p.x); c.steer=0.; }
            c.jump=d.R(0.,1.)<.01; c.use=d.R(0.,1.)<.05; g->Step(c,Dt); if(v.count!=last) { last=v.count; ++seen[int(v.kind)]; }
            const Pose& p=g->Player(); Must(std::isfinite(p.x+p.y+p.z),"not a number"); if(std::hypot(p.x-PierX,p.y-165.)>40.) Put(*g,0.,160.); if(poor>5) break;
        }
        std::printf("turned %d times:",v.count); for(int k=0;k<9;k++) if(seen[k]) std::printf(" %s %d",Name(C(k)),seen[k]); std::printf("\n"); Must(v.count>8,"hardly turned");
    }
    std::printf("%s\n",poor?"POOR":"ALL GOOD"); return poor?1:0;
}
