// A whole race on every course, driven by a simple follower of the line.
#undef NDEBUG
#include "IslandRace.h"
#include "IslandCityPlan.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace island;

static int Ride(Arena where,double effort,double skill,int rounds,int model=-1)
{
    Game g;
    Contest r;
    assert(r.Begin(g,where,rounds,skill,model));
    assert(r.Holding() && g.active==Garage && r.racers.size()==Contest::Rivals);
    const Loop& line=r.Line();
    const Pose grid=g.Player();
    double worst=0.,near=1.e9; int bumps=0,passes=0;
    for(int i=0;i<30*900 && r.stage!=Contest::Finished;i++) {
        assert(r.Active());
        Control c;
        const Pose& p=g.Player();
        const Loop::Point ahead=line.At(r.along+14.+std::abs(p.speed)*.5);
        const double want=std::atan2(ahead.y-p.y,ahead.x-p.x);
        c.steer=std::clamp(Wrap(want-p.yaw)*2.6,-1.,1.);
        double fast=999.;
        for(double d=5.;d<150.;d+=8.) { const double b=std::abs(line.At(r.along+d).bend); if(b>.001) fast=std::min(fast,std::sqrt(15./b+24.*d)); }
        c.go=p.speed<fast?effort:0.; c.brake=p.speed>fast+5.?1.:0.;
        if(line.kind==Kind::Plane) { c.go=effort; c.brake=0.; }
        const bool waiting=r.Holding();
        r.Before(g,c,1./30.);
        g.Step(c,1./30.);
        r.Step(g,1./30.);
        if(waiting && line.kind!=Kind::Plane) assert(Distance(g.Player(),grid)<.6);
        if(r.events&Contest::Bump) bumps++;
        if(r.events&Contest::Passed) passes++;
        r.events=0;
        if(r.stage==Contest::Running) worst=std::max(worst,std::abs(r.aside));
        for(size_t a=0;a<r.racers.size();a++) {
            assert(std::isfinite(r.racers[a].p.x));
            if(line.kind==Kind::Boat) assert(Terrain(r.racers[a].p.x,r.racers[a].p.y)<-1.);
            if(r.clock>6.) for(size_t b=a+1;b<r.racers.size();b++) near=std::min(near,Distance(r.racers[a].p,r.racers[b].p));
        }
    }
    assert(r.stage==Contest::Finished && r.result>=1 && r.finished==1);
    std::printf("  %-18s %.0f m, %d laps: place %d of %d in %.0f s, best lap %.0f s, %d bumps, %d overtakings, widest %.1f m, closest pair %.1f m\n",
        line.name,line.length,rounds,r.result,r.starters,r.finishTime,r.bestLap,bumps,passes,worst,near);
    return r.result;
}

int main()
{
    for(int a=0;a<int(Arena::Count);a++) {
        const Loop& line=ArenaLoop(Arena(a));
        double tight=0.,high=0.;
        for(const auto& p:line.points) {
            tight=std::max(tight,std::abs(p.bend));
            if(line.kind==Kind::Plane) high=std::max(high,Surface(p.x,p.y)+25.-p.z);
            if(line.kind==Kind::Boat) for(double s:{-1.,1.}) {
                const double x=p.x-s*line.half*std::sin(p.yaw),y=p.y+s*line.half*std::cos(p.yaw);
                if(!(Terrain(x,y)<-1.2)) std::printf("  shallow at %.0f %.0f: %.1f\n",x,y,Terrain(x,y));
                assert(Terrain(x,y)<-1.2);
            }
        }
        std::printf("  %-18s tightest bend %.0f m\n",line.name,1./tight);
        assert(high<=0.);
    }
    const int fast=Ride(Arena::Grand,1.,.2,2);
    const int slow=Ride(Arena::Grand,.6,.2,1);
    const int sport=Ride(Arena::Grand,1.,.6,1,FindModel("Aventador"));
    const int kart=Ride(Arena::Oval,1.,.3,3);
    const int boat=Ride(Arena::Bay,1.,.3,1);
    const int sky=Ride(Arena::Sky,1.,.3,1);
    // Through the streets: nobody of the field leaves the asphalt, and the course goes up and down.
    for(Arena city:{Arena::Old,Arena::New}) {
        const Loop& line=ArenaLoop(city);
        const wijk::Plan& plan=wijk::Of(city==Arena::Old?wijk::OldTown:wijk::NewTown);
        double low=1.e9,high=-1.e9,narrow=1.e9; Loop::Point where{};
        for(const Loop::Point& p:line.points) {
            low=std::min(low,p.z); high=std::max(high,p.z);
            for(double e:{-1.,1.}) { const double c=-wijk::Clear(plan,p.x-e*(p.room+1.)*std::sin(p.yaw),p.y+e*(p.room+1.)*std::cos(p.yaw)); if(c<narrow) { narrow=c; where=p; } }
        }
        double sharp=0.; for(const Loop::Point& p:line.points) sharp=std::max(sharp,std::abs(p.bend));
        assert(sharp<.085);
        std::printf("  %-18s from %.1f to %.1f m high, the wheels at least %.1f m from the houses' side of the pavement (%.0f, %.0f)\n",line.name,low-Ground,high-Ground,narrow,where.x,where.y);
        std::fflush(stdout);
        assert(narrow>2. && high-low>(city==Arena::Old?20.:2.));
    }
    const int old=Ride(Arena::Old,1.,.3,1),modern=Ride(Arena::New,1.,.3,1),easy=Ride(Arena::Old,.6,.2,1);
    assert(old<=5 && modern<=5 && easy>=1);
    assert(fast<=3 && kart<=4 && boat<=4 && sky<=5 && slow>=1 && sport<=5);
    std::printf("RACE PASS\n");
    return 0;
}
