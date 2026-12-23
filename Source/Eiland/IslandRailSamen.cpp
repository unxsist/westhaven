#include "IslandSim.h"
#include <algorithm>
#include <cmath>

// Two on one train: one drives, the other stands beside him, stokes the fire, whistles and rings the bell; or they sit side by side at a window.
// Whoever drives a train decides where it is, and the trains that nobody drives belong to the lowest number that is there (words.Leads()). He shows
// them fifteen times a second; everybody else lets them run after his. What a hand does (whistle, bell, coal) is told, and happens on every island.
// Alone nothing of this does anything.
namespace island
{
namespace railsamen                                 // names of its own: the game puts several files into one parcel for the compiler
{
constexpr uint32_t Speech=1;                  // the first byte of what is shown: another version is not read
constexpr double Often=1./15.;
double Gap(double a,double b) { const double L=RailLength(),d=RailAhead(a,b); return d>L*.5?d-L:d; }
}
using std::abs; using std::clamp; using std::max; using std::min;

// He wants that train to come here: whoever minds the trains hears it.
void Railway::Ask(Game& g,int train,int station)
{
    wish=train; wishAt=station; wishing=0.; wishOf=-1;
    if(g.words.on && !g.words.Leads()) g.words.Tell(Topic::Spoor,Bag().Byte(uint32_t(Deed::Ask)).Byte(uint32_t(train)).Byte(uint32_t(station)).bytes);
}

int Railway::Driver(int train) const
{
    for(size_t i=0;i<friends.size();i++) if(friends[i].train==train && friends[i].cab) return int(i);
    return -1;
}

void Railway::Does(Deed what,int train)
{
    Train& t=trains[size_t(clamp(train,0,TrainCount-1))];
    switch(what) {
    case Deed::Horn: ++t.horns; break;
    case Deed::Whistle: ++t.whistles; ++t.bells; break;
    case Deed::Bell: ++t.bells; break;
    case Deed::Gold: ++cranks; pour=Under()>=0?max(pour,2.8):max(pour,.3); break;
    case Deed::Coal: ++t.coals; t.fire=min(1.,t.fire+.4); break;
    default: break;
    }
}

// Something he does with his own hands: at once here, and a moment later on the other islands.
void Railway::Hand(Game& g,Deed what)
{
    if(aboard<0) return;
    Does(what,aboard);
    if(g.words.on) g.words.Tell(Topic::Spoor,Bag().Byte(uint32_t(what)).Byte(uint32_t(aboard)).Byte(0).bytes);
}

bool Railway::Follows(Game& g,Train& t,int index,double dt)
{
    if(owner[size_t(index)]<0) return false;
    const Seen& s=seen[size_t(index)];
    const double age=clamp(g.words.clock-s.at,0.,.6), to=s.s+s.speed*age, off=railsamen::Gap(t.s,to);
    const int was=t.stop;
    t.driven=s.driven; t.braking=s.braking; t.dwell=max(0.,s.dwell-age); t.stop=s.speed>.02?-1:s.stop;
    t.fire=max(t.fire-dt*.2,s.fire); gold[size_t(index)]=s.gold;
    if(abs(off)>30.) { t.s=to<0.?to+RailLength():std::fmod(to,RailLength()); t.speed=s.speed; }
    else {
        t.speed+=(s.speed-t.speed)*min(1.,dt*6.);
        if(s.speed<=.02 && abs(off)<.4 && t.speed<.3) t.speed=0.;
        t.s=std::fmod(t.s+t.speed*dt+off*min(1.,dt*3.)+RailLength(),RailLength());
    }
    if(s.driven && g.words.clock-heard>1.5) t.off=-1.;                 // somebody still drives it: he decides
    if(aboard!=index) return true;
    if(was<0 && t.stop>=0) { ++rides; next=t.stop; events|=Arrived; if(leaving) Leave(g); }
    else if(was>=0 && t.stop<0) events|=Departing;
    else if(t.stop<0) for(int k=0;k<StationCount;k++) { const double d=RailAhead(t.s,StopMark(k)); if(d<600. && d>2. && k!=next && t.Passengers()) { next=k; events|=Arriving; } }
    return true;
}

void Railway::Together(Game& g,double dt)
{
    Words& w=g.words;
    if(!w.on || w.me<0) {
        if(together) { owner.fill(-1); friends.fill(Friend()); together=false; if(mate) TakeOver(); wishOf=-1; }
        return;
    }
    together=true;
    for(Words::Word m;w.Take(Topic::Spoor,m);) {
        Unbag u(m.bytes); const uint32_t what=u.Byte(),t=u.Byte(),more=u.Byte();
        if(!u.End() || t>=uint32_t(TrainCount) || what>uint32_t(Deed::Off)) continue;
        if(Deed(what)==Deed::Off) {
            // He wants to get out: the train halts for him, and a driver hears the bell.
            Train& halts=trains[size_t(t)]; Does(Deed::Bell,int(t));
            if(halts.stop<0 && halts.down==-1.) { halts.off=more; heard=w.clock; }
        } else if(Deed(what)!=Deed::Ask) Does(Deed(what),int(t));
        else if(w.Leads() && more<uint32_t(StationCount) && wish<0 && aboard!=int(t)) { wish=int(t); wishAt=int(more); wishing=0.; wishOf=m.who; }
    }
    // What the others show: where they are on the train, and the trains that are theirs.
    owner.fill(-1);
    for(int i=0;i<int(friends.size());i++) {
        Friend& f=friends[size_t(i)]; f=Friend();
        const Words::Shown* s=w.There(i)?w.See(Topic::Spoor,i):nullptr;
        if(!s) continue;
        Unbag u(s->bytes);
        if(u.Byte()!=railsamen::Speech) continue;
        const uint32_t on=u.Byte(),flags=u.Byte();
        Friend is;
        if(on) {
            is.train=int(on)-1; is.cab=(flags&1u)!=0; is.mate=(flags&2u)!=0; is.stands=(flags&4u)!=0; is.car=int(u.Byte());
            is.seat=u.Fix(.01,3); is.x=u.Fix(.01,2); is.y=u.Fix(.01,2); is.z=u.Fix(.01,2); is.yaw=u.Fix(.001,2);
        }
        std::array<Seen,TrainCount> has; uint32_t which=0;
        const uint32_t n=u.Byte();
        for(uint32_t k=0;k<n && k<uint32_t(TrainCount) && u.ok;k++) {
            const uint32_t b=u.Byte(); Seen e;
            e.driven=(b&64u)!=0; e.braking=(b&128u)!=0; e.at=s->at;
            e.s=u.Fix(.01,3); e.speed=u.Fix(.01,2); e.stop=int(u.Byte())-1; e.dwell=u.Fix(.05,2); e.fire=u.Byte()/200.; e.gold=u.Byte()/200.;
            const uint32_t t=b&63u;
            if(t<uint32_t(TrainCount) && u.ok && e.s>=0. && e.s<=RailLength() && e.speed>=0. && e.speed<60. && e.stop<StationCount) { has[t]=e; which|=1u<<t; }
        }
        if(!u.End() || is.train>=TrainCount || is.car<0 || is.car>12) continue;
        f=is;
        for(int t=0;t<TrainCount;t++) if(which>>t&1u) {
            // Two who both think it is theirs: a driver goes before one who only minds it, and then the lowest number.
            const bool own=aboard==t && cab && !leaving, had=owner[size_t(t)]>=0;
            if(has[size_t(t)].driven?(own && w.me<i) || (had && seen[size_t(t)].driven):own || had || i>w.me) continue;
            owner[size_t(t)]=int8_t(i); seen[size_t(t)]=has[size_t(t)];
        }
    }
    // They both sprang into the cab: the one with the higher number stokes.
    if(aboard>=0 && cab && owner[size_t(aboard)]>=0 && seen[size_t(aboard)].driven && !leaving) { cab=false; mate=true; }
    // The driver got out, or went home: whoever stood beside him drives on.
    orphan=mate && Driver(aboard)<0?orphan+dt:0.;
    if(orphan>.8) TakeOver();
    // A friend who stands on the platform: a train of mine waits a little for him too.
    for(int i=0;i<int(friends.size());i++) {
        const auto& f=g.company.all[size_t(i)];
        const int k=f.here && !f.rides && friends[size_t(i)].train<0?StationNear(f.x,f.y,f.z,2.):-1;
        double& stands=waits[size_t(i)]; stands=k<0?0.:stands+dt;
        if(k>=0 && stands<45.) for(int t=0;t<TrainCount;t++) if(owner[size_t(t)]<0 && trains[size_t(t)].stop==k && !trains[size_t(t)].driven && trains[size_t(t)].Passengers()) trains[size_t(t)].dwell=max(trains[size_t(t)].dwell,2.5);
    }
    // And what I show.
    telling-=dt;
    if(telling>0.) return;
    telling=max(0.,telling+railsamen::Often);
    Bag b; b.Byte(railsamen::Speech).Byte(uint32_t(aboard+1)).Byte((cab?1u:0u)|(mate?2u:0u)|(mine.stands?4u:0u));
    if(aboard>=0) b.Byte(uint32_t(clamp(mine.car,0,12))).Fix(seat,.01,3).Fix(mine.x,.01,2).Fix(mine.y,.01,2).Fix(mine.z,.01,2).Fix(mine.yaw,.001,2);
    std::array<bool,TrainCount> own{}; uint32_t n=0;
    for(int t=0;t<TrainCount;t++) { own[size_t(t)]=(aboard==t && cab && !leaving) || (w.Leads() && owner[size_t(t)]<0); n+=own[size_t(t)]; }
    b.Byte(n);
    for(int t=0;t<TrainCount;t++) if(own[size_t(t)]) {
        const Train& e=trains[size_t(t)];
        b.Byte(uint32_t(t)|(aboard==t && cab && !leaving?64u:0u)|(e.braking?128u:0u)).Fix(e.s,.01,3).Fix(e.speed,.01,2).Byte(uint32_t(e.stop+1)).Fix(max(0.,e.dwell),.05,2).Byte(uint32_t(clamp(e.fire,0.,1.)*200.)).Byte(uint32_t(clamp(gold[size_t(t)],0.,1.)*200.+.5));
    }
    w.Show(Topic::Spoor,b.bytes);
}

void Railway::TakeOver()
{
    mate=false; orphan=0.;
    if(aboard<0) return;
    Train& t=trains[size_t(aboard)];
    cab=true; t.driven=true; if(t.stop>=0) t.dwell=min(t.dwell,2.);
    events|=Cab;
}

// Nobody ever sees a train jump: not he, and not a friend either.
bool Railway::Unseen(const Game& g,double s,double room) const
{
    const RailPoint r=RailAt(s); const Pose& p=g.Player();
    if(std::hypot(r.x-p.x,r.y-p.y)<=room) return false;
    if(g.words.on) for(const auto& f:g.company.all) if(f.here && std::hypot(r.x-f.x,r.y-f.y)<=room) return false;
    return true;
}
}
