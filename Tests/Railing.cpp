// The railings of the two great bridges (Railings in IslandSim.cpp): on foot and in every ride with wheels he stays on the road, from
// any angle and at any speed, and drives on along them with the throttle down. No part of the ride goes into them.
#include "IslandOutline.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace island;
static int bad=0;
static void need(bool ok,const char* what,int ride,double a,double b,double c) { if(!ok && ++bad<=30) std::printf("FAIL  %s: ride %d, %.2f %.2f %.2f\n",what,ride,a,b,c); }
int main()
{
    auto fresh=std::make_unique<Game>();
    Railings(fresh->walls,false); Railings(fresh->walls,true);
    // What the island works out at its very first step (roads, traffic, animals) it works out once, not again for each of the 4400 runs: .8 s each.
    { Control still; fresh->Step(still,1./60.); }
    // RAIL_PART=k/n: only that share of the rides, to run side by side.
    int part=0,parts=1; if(const char* p=std::getenv("RAIL_PART")) std::sscanf(p,"%d/%d",&part,&parts);
    int runs=0,slow=0; double worst=0.; int worstRide=0;
    for(int east=0;east<2;east++) {
        const double mid=east?-90.:242.,half=east?11.7:8.4,x0=east?EastBridgeStart:-680.,x1=east?EastBridgeEnd:-141.;
        for(int v=0;v<VehicleCount;v++) {
            if(v!=Foot && fresh->KindOf(Vehicle(v))!=Kind::Car) continue;
            if(v%parts!=part) continue;
            if(v!=Foot && !fresh->present[size_t(v)]) continue;
            for(double angle:{.12,.45,.9,1.4}) for(int side:{-1,1}) for(double speed:{3.,14.,40.}) {
                auto g=std::make_unique<Game>(*fresh);
                const double at=east?.30:.34;
                Pose p; p.x=x0+(x1-x0)*at; p.y=mid; p.z=g->Floor(p.x,p.y,40.); p.yaw=side*angle; p.speed=v==Foot?std::min(speed,5.):speed;
                g->active=Vehicle(v); g->fleet[size_t(v)]=p; g->airborne=false;
                Control go; go.go=1.;
                if(v==Foot) go.viewYaw=p.yaw;
                double off=0.,poke=0.; const double sx=p.x; bool left=false;
                for(int i=0;i<60*8 && !left;i++) {
                    g->Step(go,1./60.);
                    const Pose& q=g->Player();
                    if(q.x<x0+4. || q.x>x1-4. || g->active!=Vehicle(v)) break;
                    off=std::max(off,std::abs(q.y-mid));
                    // Hopping over a bump at speed it may come down on top of the rail.
                    if(v!=Foot && q.z<(east?Crossing(q.x):Bridge(q.x))+.6) poke=std::max(poke,Buried(*g,Vehicle(v),q));
                    // Over it is allowed: at 270 km/h down the slope a car hops four metres high.
                    const double deck=east?Crossing(q.x):Bridge(q.x);
                    if(std::abs(q.y-mid)>half-.36 && q.z>deck+1.5) break;
                    left=std::abs(q.y-mid)>half || q.z<deck-1.;
                }
                runs++;
                need(!left,"through the railing",v,angle*side,speed,off);
                if(v!=Foot && !left && std::abs(g->Player().x-sx)<20. && angle<.5) slow++;
                if(!left && poke>worst) { worst=poke; worstRide=v; }
            }
        }
    }
    std::printf("%d runs against the railings, %d of them hardly got on, no part of a ride goes deeper into them than %.3f m (ride %d)\n",runs,slow,worst,worstRide);
    need(worst<=.05,"into the railing",worstRide,worst,0.,0.);
    if(bad) { std::printf("%d failures\n",bad); return 1; }
    std::puts("PASS  railing: nobody goes through the sides of the bridges");
}
