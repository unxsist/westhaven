#pragma once
// The giraffe by the stairs that measures how high they can reach (Tools/house/meet.py). Whoever jumps before it sees his little bird fly to where his hand came: his own is red, that of
// a friend blue. Two who jump at the same moment lift each other: only together, or with something to stand on, does anybody reach her nose. IslandMeetShow.cpp draws it.
#include <algorithm>
#include <cmath>
#include <vector>

namespace island
{
struct Meetlat
{
    static constexpr double X=-1.8, Y=3.585, Reach=1.28, Nose=3.44, High=3.9, Lift=.75;     // in the places of the house; how high his hand is when he stands
    struct Event { enum What { Higher, Again, Together, Kiss } what; int side; double height; };
    struct Child { int who; double x,y,z; };                          // z above the floor
    struct Side { double best=1.6, at=1.6, pace=0., low=0., top=0., peakAt=-9., peak=0., flap=0.; bool air=false, here=false; } sides[2];
    std::vector<Event> events; double time=0., kissed=-9.;
    static bool Before(double x,double y,double z) { return std::fabs(x-X)<1.15 && y>Y-1.9 && y<Y+.1 && z>-.3 && z<5.; }

    void Measure(int s,double top,double lift)
    {
        Side& me=sides[s]; const double h=std::min(High,Reach+top+lift);
        me.flap=1.; if(h>me.best+.01) { me.best=h; events.push_back({Event::Higher,s,h}); } else if(lift<=0.) events.push_back({Event::Again,s,h});
        if(h>=Nose && time-kissed>5.) { kissed=time; events.push_back({Event::Kiss,s,h}); }
    }
    void Step(const std::vector<Child>& near,double dt)
    {
        dt=std::clamp(dt,0.,.1); time+=dt;
        bool seen[2]={false,false};
        for(const Child& c:near) {
            const int s=c.who?1:0; if(seen[s] || !Before(c.x,c.y,c.z)) continue;
            seen[s]=true; Side& me=sides[s];
            if(!me.here) { me.here=true; me.low=c.z; me.air=false; }
            if(!me.air) { me.low=std::min(me.low,c.z); if(c.z>me.low+.25) { me.air=true; me.top=c.z; } }
            if(me.air) {
                me.top=std::max(me.top,c.z);
                if(c.z<me.top-.12) {                                  // over the top: that was it
                    me.air=false; me.low=c.z; me.peak=me.top; me.peakAt=time;
                    const Side& other=sides[1-s];
                    if(other.here && time-other.peakAt<.45) { events.push_back({Event::Together,s,0.}); Measure(s,me.top,Lift); Measure(1-s,other.peak,Lift); sides[1-s].peakAt=-9.; me.peakAt=-9.; }
                    else Measure(s,me.top,0.);
                }
            }
        }
        for(int s=0;s<2;s++) {
            Side& me=sides[s]; if(!seen[s]) me.here=me.air=false;
            me.flap=std::max(0.,me.flap-dt*.9);
            const int n=std::max(1,int(std::ceil(dt*60.))); for(int i=0;i<n;i++) { const double h=dt/n; me.pace+=(22.*(me.best-me.at)-8.*me.pace)*h; me.at=std::clamp(me.at+me.pace*h,.3,High+.1); }
        }
    }
};
}
