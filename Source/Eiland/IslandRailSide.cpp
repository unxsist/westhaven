// What stands beside the railway: sidings with wagons that wait, signals that change, and where the overhead wire hangs.
// All of it follows from the stations and the course (IslandRailCourse.inl), so a new line brings its own.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
double Way(double a,double b) { const double L=RailLength(),d=RailAhead(a,b); return d>L*.5?d-L:d; }
double Soft(double p) { p=std::clamp(p,0.,1.); return p*p*(3.-2.*p); }
// Free of bridges, tunnels, level crossings and platforms for so many metres both ways.
bool Plain(double s,double room,bool stations)
{
    for(double k=-room;k<=room;k+=4.) if(RailSpanAt(s+k)) return false;
    for(const LevelCrossing& c:Crossings()) if(std::abs(Way(c.at,s))<room+c.half+3.) return false;
    if(stations) for(const Station& st:Stations()) if(std::abs(Way(st.at,s))<Rail::Halfway+room) return false;
    return true;
}
}

const std::vector<RailSiding>& RailSidings()
{
    // Across the track from the platform, where the course says there is room for a yard.
    static const std::vector<RailSiding> list=[] {
        std::vector<RailSiding> out;
        int first=4;
        for(const Station& st:Stations()) if(st.yard && Plain(st.at,64.,false)) {
            out.push_back({st.at-52.,st.at+30.,-st.side,first,2});
            first=(first+4)%6;                       // containers, planks, coal and round again
        }
        return out;
    }();
    return list;
}

double SidingOut(const RailSiding& r,double s) { return SidingAside*Soft(Way(r.from,s)/SidingBend); }
double SidingWagon(const RailSiding& r,int n) { return r.to-1.4-7.5-n*15.; }

bool Wired(double s)
{
    // Between two stations that both have it, and a bit beyond; elsewhere the fast trains run on what they saved up.
    static const std::vector<std::array<double,2>> ends=[] {
        std::vector<std::array<double,2>> out;
        for(const Station& st:Stations()) if(st.wire) {
            const Station& next=Stations()[size_t(StationAfter(st.at+1.))];
            out.push_back({st.at-260.,(next.wire?next.at:st.at)+170.});
        }
        return out;
    }();
    for(const auto& e:ends) if(RailAhead(e[0],s)<RailAhead(e[0],e[1])) return true;
    return false;
}

const std::vector<RailSignal>& RailSignals()
{
    static const std::vector<RailSignal> list=[] {
        std::vector<RailSignal> out;
        // One at the end of every platform, on the other side of the track, and one about every seven hundred metres in between.
        for(int k=0;k<StationCount;k++) {
            const Station& st=Stations()[size_t(k)];
            const double at=st.at+Rail::Halfway+7.;
            out.push_back({at,-st.side,Wired(at),k});
            const double next=Stations()[size_t(StationNext(k))].at,room=RailAhead(at,next);
            const int more=int(room/720.);
            for(int i=1;i<=more;i++) {
                const double want=at+room*i/(more+1);
                for(int j=0;j<40;j++) {
                    const double s=want+(j%2?1.:-1.)*(j/2)*7.;
                    if(!Plain(s,9.,true)) continue;
                    out.push_back({std::fmod(s,RailLength()),1,Wired(s),-1});
                    break;
                }
            }
        }
        return out;
    }();
    return list;
}

int SignalShows(const Railway& r,int signal)
{
    const RailSignal& g=RailSignals()[size_t(signal)];
    int shows=2;
    for(const Train& t:r.trains) {
        // Behind a train it says stop, then careful, then go. A train never comes closer to the next than Spacing, so nobody passes a red one.
        const double past=RailAhead(g.at,t.s),rear=past-t.Length();
        if(past<t.Length()+Railway::Spacing*.75) return 0;
        if(rear<620.) shows=1;
        // The one at the end of a platform waits until the doors are about to shut.
        if(g.station>=0 && t.stop==g.station && !t.driven && t.dwell>3.2) return 0;
    }
    return shows;
}

// ---- The lever. Between the posts of the canopy, a little back from where people walk.
Pose Railway::LeverAt(int station)
{
    const Station& st=Stations()[size_t(std::clamp(station,0,StationCount-1))];
    const RailPoint r=RailAt(st.at-8.3);
    const double out=st.side*6.62;
    Pose p; p.x=r.x-std::sin(r.yaw)*out; p.y=r.y+std::cos(r.yaw)*out; p.z=r.z+Rail::Floor; p.yaw=r.yaw+(st.side>0?0.:3.141592653589793);
    return p;
}

int Railway::AtLever(const Game& g) const
{
    if(aboard>=0 || g.active!=Foot || g.airborne || g.Swimming()) return -1;
    const Pose& p=g.fleet[Foot];
    const int k=StationNear(p.x,p.y,p.z,2.);
    if(k<0) return -1;
    const Pose at=LeverAt(k);
    return std::hypot(p.x-at.x,p.y-at.y)<1.9?k:-1;
}

int Railway::Coming(int station) const
{
    if(wish>=0 && wishAt==station) return wish;
    const double mark=StopMark(station);
    int best=0; double least=1e18;
    for(int i=0;i<TrainCount;i++) {
        const double d=trains[size_t(i)].stop==station?0.:RailAhead(trains[size_t(i)].s,mark);
        if(d<least) { least=d; best=i; }
    }
    return best;
}

void Railway::Pull(Game& g)
{
    const int k=AtLever(g);
    if(k<0) return;
    // Every pull shows the next kind: steam, express, sun, goods and round again.
    static constexpr int after[TrainLooks]={2,0,3,1};
    const int kind=after[Coming(k)%TrainLooks];
    // Of that kind the one that is nearest, coming this way.
    int best=-1; double least=1e18;
    for(int i=kind;i<TrainCount;i+=TrainLooks) { const double d=trains[size_t(i)].driven?1e17:trains[size_t(i)].stop==k?0.:RailAhead(trains[size_t(i)].s,StopMark(k)); if(d<least) { least=d; best=i; } }
    Ask(g,best,k); ++pulls;
    events|=Pulled; g.sound=Cue::Switch;
}

// The train he asked for comes along the line as every train does; only far out of his sight it changes places with the one that
// would have come, and it is set down round the corner. Nobody ever sees one jump.
void Railway::Bring(Game& g,double dt)
{
    if(wish<0) return;
    // Whoever asked for it: he himself, or a friend whose trains are minded here.
    Pose p=g.Player(); bool away=aboard>=0;
    if(wishOf>=0) { const auto& f=g.company.all[size_t(wishOf)]; p.x=f.x; p.y=f.y; p.z=f.z; away=!f.here || friends[size_t(wishOf)].train>=0; }
    const RailPoint here=RailAt(Stations()[size_t(wishAt)].at);
    Train& asked=trains[size_t(wish)];
    const double mark=StopMark(wishAt);
    wishing+=dt;
    if(away || asked.driven || wishing>300. || std::hypot(p.x-here.x,p.y-here.y)>420.) { wish=-1; return; }
    if(asked.stop==wishAt) { wish=-1; wait=0.; return; }
    // The goods train rolls through: when its last wagon is past the platform it is over.
    const double past=RailAhead(mark,asked.s);
    if(!asked.Passengers() && wishing>5. && past>asked.Length()-30. && past<asked.Length()+400.) { wish=-1; return; }
    if(Theirs(wish)) return;                                                       // another game brings it
    // Whoever stands here now goes on.
    for(Train& t:trains) if(&t!=&asked && t.stop==wishAt && !t.driven && !Busy(int(&t-trains.data()))) t.dwell=std::min(t.dwell,3.);
    if(std::fmod(wishing,.5)>dt*1.01) return;
    const auto unseen=[&](double s,double room) { return Unseen(g,s,room); };
    const auto hidden=[&](const Train& t,double s) { for(double b=0.;b<=t.Length();b+=20.) if(!unseen(s-b,300.)) return false; return true; };
    const double far=RailAhead(asked.s,mark);
    // The first of the trains between it and the platform.
    int first=-1; double least=far;
    for(int j=0;j<TrainCount;j++) if(j!=wish) { const double d=RailAhead(trains[size_t(j)].s,mark); if(d<least) { least=d; first=j; } }
    if(first>=0) {
        // Out of his sight the two change places: the one he asked for goes on where the other was.
        Train& t=trains[size_t(first)];
        if(t.driven || Theirs(first) || t.stop==wishAt || !hidden(t,t.s) || !hidden(asked,asked.s)) return;          // it is here already: let it come through
        const auto room=[&](const Train& longer,const Train& shorter) {
            if(longer.Length()<=shorter.Length()) return true;
            const double tail=shorter.s-longer.Length();
            for(const Train& o:trains) if(&o!=&longer && &o!=&shorter && RailAhead(tail-Spacing,o.s)<longer.Length()+Spacing) return false;
            return hidden(longer,shorter.s);
        };
        if(!room(asked,t) || !room(t,asked)) return;
        std::swap(asked.s,t.s); std::swap(asked.speed,t.speed); std::swap(asked.stop,t.stop); std::swap(asked.dwell,t.dwell); std::swap(asked.stood,t.stood);
        for(Train* each:{&asked,&t}) each->speed=std::min(each->speed,each->Top());
        return;
    }
    if(far<700. || !hidden(asked,asked.s)) return;
    const double to=mark-460.;
    for(int j=0;j<TrainCount;j++) if(j!=wish) { const Train& o=trains[size_t(j)]; if(RailAhead(to,o.s-o.Length())>RailAhead(to,o.s) || RailAhead(to,o.s-o.Length())<Spacing+40.) return; }
    if(!unseen(to,240.)) return;
    asked.s=to<0.?to+RailLength():to; asked.stop=-1; asked.dwell=0.; asked.speed=std::min(std::max(asked.speed,14.),asked.Top());
    events|=Hurried;
}
}
