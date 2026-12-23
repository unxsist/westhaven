// He walks, runs and jumps on foot against everything that is parked, from sixteen sides, and slides along it. How deep does he get into
// what is drawn (the outline of the ride, seen from above), and does he pop up onto something he should bump into?
//   Bump           every sort of ride, judged        BUMP_EACH=1  a line for each
#undef NDEBUG
#include "IslandOutline.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
using namespace island;
namespace
{
constexpr double Body=.28,Round=6.283185307179586;
// How deep his body is in one part of the ride: Body minus the distance to it, more when his middle is inside.
double Into(const Rim& rim,const Pose& ride,const Pose& me)
{
    if(me.z>=ride.z+rim.high-.05 || me.z+1.3<=ride.z+rim.low) return 0.;
    const double dx=me.x-ride.x,dy=me.y-ride.y,c=std::cos(ride.yaw),s=std::sin(ride.yaw),x=dx*c+dy*s,y=dy*c-dx*s;
    double out=-1e9; for(int i=0;i<rim.count;i++) out=std::max(out,x*rim.nx[i]+y*rim.ny[i]-rim.off[i]);
    if(out<=0.) return Body-out;
    double best=1e9;
    for(int i=0;i<rim.count;i++) { const int j=(i+1)%rim.count; const double ex=rim.x[j]-rim.x[i],ey=rim.y[j]-rim.y[i],t=std::clamp(((x-rim.x[i])*ex+(y-rim.y[i])*ey)/std::max(1e-9,ex*ex+ey*ey),0.,1.); best=std::min(best,std::hypot(x-rim.x[i]-t*ex,y-rim.y[i]-t*ey)); }
    return std::max(0.,Body-best);
}
}
int main()
{
    auto fresh=std::make_unique<Game>();
    fresh->walls.clear(); fresh->props.clear(); fresh->stairs.clear();
    for(int v=1;v<VehicleCount;v++) fresh->present[size_t(v)]=false;
    const bool each=std::getenv("BUMP_EACH")!=nullptr;
    const char *trace=std::getenv("BUMP_RUN"),*only=std::getenv("BUMP_ONLY");
    std::set<int> known; double worst=0.,lift=0.; std::string who,lifted; int rides=0,bad=0;
    double X=0.,Y=0.; for(double y=-3000.;y<3000. && X==0.;y+=40.) for(double x=-3000.;x<3000.;x+=40.) { bool flat=true; for(double a=-40.;a<=40.;a+=10.) for(double b=-40.;b<=40.;b+=10.) flat&=std::abs(fresh->Floor(x+a,y+b,60.)-3.)<.02; if(flat) { X=x; Y=y; break; } }
    for(int v=Rally;v<VehicleCount;v++) {
        const Model& m=fresh->Ride(Vehicle(v));
        if(m.kind==Kind::Boat || !known.insert(fresh->model[size_t(v)]).second) continue;
        if(only && std::string(only)!=m.id) continue;
        const Outline& o=OutlineOf(m); double deep=0.,high=0.; int where=0;
        for(int run=0;run<48;run++) {
            auto g=std::make_unique<Game>(*fresh);
            Pose& r=g->fleet[size_t(v)]; r={}; r.x=X; r.y=Y; r.z=g->Floor(X,Y,60.); g->present[size_t(v)]=true;
            const double a=(run%16)*Round/16.+.1; Pose& p=g->fleet[Foot]; p={}; p.x=X+(o.reach+2.)*std::cos(a); p.y=Y+(o.reach+2.)*std::sin(a); p.z=r.z;
            g->SetActiveForTest();
            const double aim=a+Round*.5+(run>=16 && run<32?.35:0.);
            for(int i=0;i<60*6;i++) {
                Control c; c.go=1.; c.viewYaw=aim; c.boost=run>=32; c.jump=run>=32 && i%50==20; g->Step(c,1./60.);
                if(g->active!=Foot) break;
                const Pose& q=g->Player();
                for(int k=0;k<o.count;k++) { const double d=Into(o.rims[k],g->fleet[size_t(v)],q); if(d>deep) { deep=d; where=run; } if(trace && d>.05 && run==std::atoi(trace)) std::printf("%5.2f s rim %d %.3f m in; z %.2f (rim %.2f to %.2f) vz %.2f\n",i/60.,k,d,q.z-r.z,o.rims[k].low,o.rims[k].high,q.vz); }
                if(run<32) high=std::max(high,q.z-r.z);
            }
        }
        rides++; bad+=deep>.05;
        if(each) std::printf("%-16s deepest %.3f m (run %d), %.2f m up\n",m.id,deep,where,high);
        if(deep>worst) { worst=deep; who=m.id; }
        if(high>lift) { lift=high; lifted=m.id; }
    }
    std::printf("%d sorts of ride: his body at most %.3f m into one (%s), %d of them more than .05; walking he got %.2f m off the ground (%s)\n",rides,worst,who.c_str(),bad,lift,lifted.c_str());
    if(bad || lift>.05) { std::puts("BUMP: WRONG"); return 1; }
    std::puts("BUMP PASS"); return 0;
}
