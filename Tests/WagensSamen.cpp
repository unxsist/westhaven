// What a friend is told of a ride of round six (IslandWagensSamen.h): it comes back as it went, and rubbish does nothing.
#include "IslandSim.h"
#include "IslandWagensSamen.h"
#include <cstdio>
#include <cstdlib>
using namespace island;
int main()
{
    int wrong=0; const auto must=[&](bool good,const char* what) { if(!good) { ++wrong; std::printf("FAIL %s\n",what); } };
    wagen::Show s; s.act=1.24; s.open=.5; s.count=300; s.lean=-.42; s.boom=1.1; s.heel=.3; s.wagons=wagen::MostWagons;
    Pose at; at.x=5210.4; at.y=-3377.2; at.z=61.5;
    for(int i=0;i<s.wagons;i++) s.train[size_t(i)]={at.x-6.*(i+1),at.y+.5*i,at.z-.2*i,3.1+.02*i,.1,0.};
    const std::string said=wagen::Pack(s,81,at); wagen::Show r;
    std::printf("%zu bytes with %d wagons, %zu without\n",said.size(),s.wagons,wagen::Pack(wagen::Show(),81,at).size());
    must(wagen::Read(said,81,at,r),"it is understood");
    must(std::abs(r.act-s.act)<.011 && std::abs(r.open-s.open)<.003 && std::abs(r.lean-s.lean)<.007 && std::abs(r.boom-s.boom)<.008 && std::abs(r.heel-s.heel)<.007 && r.wagons==s.wagons,"the same trick");
    for(int i=0;i<s.wagons;i++) { const auto &a=s.train[size_t(i)],&b=r.train[size_t(i)]; must(std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<.01 && std::abs(std::remainder(a.yaw-b.yaw,6.283185307179586))<.0002 && std::abs(a.pitch-b.pitch)<.007,"the same wagons"); }
    must(!wagen::Read(said,80,at,r),"of another ride: no");
    for(size_t n=0;n<said.size();n++) must(!wagen::Read(said.substr(0,n),81,at,r),"half of it: no");
    must(!wagen::Read(said+"x",81,at,r),"too much of it: no");
    std::srand(4); int taken=0;
    for(int i=0;i<200000;i++) {
        std::string b=said; for(int k=0;k<1+std::rand()%6;k++) b[size_t(std::rand())%b.size()]=char(std::rand());
        wagen::Show q; if(!wagen::Read(b,81,at,q)) continue;
        ++taken; bool fine=q.wagons>=0 && q.wagons<=wagen::MostWagons && std::isfinite(q.act) && q.open>=0. && q.open<=1.;
        for(int j=0;j<q.wagons;j++) fine=fine && std::hypot(q.train[size_t(j)].x-at.x,q.train[size_t(j)].y-at.y,q.train[size_t(j)].z-at.z)<600.;
        if(!fine) { must(false,"rubbish stays within bounds"); break; }
    }
    must(taken>1000,"rubbish was tried");
    wagen::Show a=s,b=s; a.train[0].yaw=3.13; b.train[0].yaw=-3.13; b.act=1.44; const wagen::Show m=wagen::Between(a,b,.5);
    must(std::abs(std::remainder(m.train[0].yaw-3.14159265,6.283185307179586))<.001 && std::abs(m.act-1.34)<.001,"halfway, the short way round");
    std::printf("%s\n",wrong?"WAGENS SAMEN WRONG":"WAGENS SAMEN OK"); return wrong?1:0;
}
