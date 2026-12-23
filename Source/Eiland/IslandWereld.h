#pragma once
// The little world behind the long window of the terminal (Tools/ship/wereld.py): the train that runs round through the mountains, and a model ship that sails along with whoever walks past
// the glass: his own is the Icoon van de Zee, that of a friend a pirate ship. Two ships beside each other greet. IslandWereldShow.cpp draws it.
#include "IslandWereldSpoor.inl"
#include <algorithm>
#include <cmath>
#include <vector>

namespace island
{
struct Wereld
{
    static constexpr int Cars=5; static constexpr double Gap=.47, Pi=3.14159265358979;     // the engine and four carriages; metres from one to the next
    struct Event { enum What { Toot, Whistle, Fire, Greet, InHill, OutHill } what; int side; double x,y,z; };
    struct Child { int who; double x,y; };                                                 // in the places of the ship
    struct Ship { double y,v=0.,yaw,roll=0.,want,toot=0.; bool with=false; } ships[2]={{WereldFrom+16.,0.,Pi*.5,0.,WereldFrom+16.},{WereldFrom+34.,0.,-Pi*.5,0.,WereldFrom+34.}};
    struct Spot { double x,y,yaw; bool hill; };
    std::vector<Event> events; double time=0.,way=8.,pace=1.15,hurry=0.,fire=0.,beside=0.,greeted=-99.; bool hill[2]={false,false};

    // Where something on the rails is after s metres.
    static Spot On(double s)
    {
        const double step=WereldLong/WereldPoints; s=std::fmod(s,WereldLong); if(s<0.) s+=WereldLong;
        const double f=s/step; const int i=std::min(WereldPoints-1,int(f)),j=(i+1)%WereldPoints,h=(i+WereldPoints-1)%WereldPoints,k=(j+1)%WereldPoints; const double t=f-i;
        const auto way2=[](int a,int b) { return std::atan2(double(WereldWay[b][1]-WereldWay[a][1]),double(WereldWay[b][0]-WereldWay[a][0])); };
        const double a=way2(h,j),b=way2(i,k);
        return {WereldWay[i][0]+(WereldWay[j][0]-WereldWay[i][0])*t,WereldWay[i][1]+(WereldWay[j][1]-WereldWay[i][1])*t,a+std::remainder(b-a,2.*Pi)*t,WereldWay[i][2]>.5f};
    }
    double Train(int k) const { return way+(k?WereldLong*.5:0.); }
    // Somebody knocks on the glass there: his ship toots, the trains whistle, and near the volcano she blows.
    void Press(int side,double y)
    {
        Ship& s=ships[side]; s.toot=1.; events.push_back({Event::Toot,side,WereldLane[side],s.y,WereldSea+.3});
        if(hurry<=0.) { int near=0; double far=1.e9; for(int k=0;k<2;k++) if(const double d=std::fabs(On(Train(k)).y-y); d<far) { far=d; near=k; } const Spot q=On(Train(near)); events.push_back({Event::Whistle,near,q.x,q.y,WereldRail}); }
        hurry=4.;
        if(std::fabs(y-WereldFire[1])<6. && fire<=0.) { fire=3.2; events.push_back({Event::Fire,side,WereldFire[0],WereldFire[1],WereldFire[2]}); }
    }
    void Step(const std::vector<Child>& near,double dt)
    {
        dt=std::clamp(dt,0.,.1); time+=dt; hurry=std::max(0.,hurry-dt); fire=std::max(0.,fire-dt);
        pace+=((hurry>0.?2.3:1.15)-pace)*(1.-std::exp(-1.6*dt)); way=std::fmod(way+pace*dt,WereldLong);
        for(int k=0;k<2;k++) { const Spot q=On(Train(k)); if(q.hill!=hill[k]) { hill[k]=q.hill; events.push_back({q.hill?Event::InHill:Event::OutHill,k,q.x,q.y,WereldRail}); } }
        bool seen[2]={false,false};
        for(const Child& c:near) { const int s=c.who?1:0; if(!seen[s] && c.x>38. && c.x<51.5 && c.y>WereldFrom-3. && c.y<WereldTo+3.) { seen[s]=true; ships[s].want=std::clamp(c.y,WereldFrom+1.,WereldTo-1.); } }
        for(int s=0;s<2;s++) {
            Ship& me=ships[s]; const Ship& other=ships[1-s]; me.with=seen[s]; me.toot=std::max(0.,me.toot-dt*1.2);
            if(!me.with) {                                          // nobody there: a slow trip up and down
                const double end=std::sin(me.yaw)>0.?WereldTo-1.:WereldFrom+1.; me.want=std::fabs(end-me.y)<.4?(end>45.?WereldFrom+1.:WereldTo-1.):end;
            }
            const double far=me.want-me.y, most=me.with?4.6:.32, aim=std::clamp(far*2.4,-most,most);
            me.v+=std::clamp(aim-me.v,-3.4*dt,3.4*dt); me.y+=me.v*dt;
            if(me.y<WereldFrom+.9 || me.y>WereldTo-.9) { me.y=std::clamp(me.y,WereldFrom+.9,WereldTo-.9); me.v=0.; }
            // She turns round when it is worth it and there is room; a little way back she goes astern.
            const double ahead=std::sin(me.yaw)>0.?1.:-1.; static constexpr double Room=1.15;
            const bool turned=std::fabs(std::fabs(me.yaw)-Pi*.5)>.04, worth=far*ahead<-1.6 && std::fabs(me.y-other.y)>Room;
            if(turned || worth) {
                const double goal=turned?(turnTo[s]>0?Pi*.5:-Pi*.5):-ahead*Pi*.5; if(!turned) turnTo[s]=-ahead;
                // the bow goes through the open water: his by the south-west, the other the other way round, never through the glass and the piers together
                double d=std::remainder(goal-me.yaw,2.*Pi); const double rate=2.9*dt; me.yaw+=std::clamp(d,-rate,rate); me.yaw=std::remainder(me.yaw,2.*Pi);
                if(std::fabs(std::remainder(goal-me.yaw,2.*Pi))<.02) me.yaw=goal;
            }
            me.roll+=(std::clamp(-me.v*.02,-.08,.08)-me.roll)*(1.-std::exp(-3.*dt));
        }
        // Side by side: they greet.
        if(seen[0] && seen[1] && std::fabs(ships[0].y-ships[1].y)<.8 && std::fabs(ships[0].v)<1.2 && std::fabs(ships[1].v)<1.2) beside+=dt; else beside=0.;
        if(beside>.8 && time-greeted>25.) { greeted=time; ships[0].toot=ships[1].toot=1.; events.push_back({Event::Greet,0,WereldLane[0]+.2,.5*(ships[0].y+ships[1].y),WereldSea+.5}); }
    }
private:
    double turnTo[2]={1.,-1.};
};
}
