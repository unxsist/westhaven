// The fair for two: who sits where, how long a ride waits, and how it stays one and the same ride on every screen.
// The rules of the rides are in IslandPark.cpp and run in every game by themselves. One of them decides (the lowest number that is at the
// fair) and says ten times a second how far everything is; the others look what they had themselves at that moment and creep towards it.
// So a ride never waits for the line, never jumps, and both scream at the same moment.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace fairtwo
{
constexpr double Whole=6.283185307179586;
double Turned(double a) { return std::remainder(a,Whole); }
// Of every number that runs: in what steps it is told, how it goes round, how fast it may be set right, and from where on it just jumps.
enum class Sort : uint8_t { Plain, Turn, Track, Stream, Clock };
struct Dial { double step; int size; Sort sort; double most,jump; };
constexpr Dial Table[]={
    {.0002,2,Sort::Turn,.30,1.2},{.0002,2,Sort::Plain,.6,9.},                                                        // 0 the carousel: how far, how fast
    {.0002,2,Sort::Turn,.30,1.2},{.0002,2,Sort::Plain,.6,9.},{.0002,2,Sort::Plain,.3,9.},{.0002,2,Sort::Plain,.4,9.},    // 2 the swings: and how far they hang out, and how high
    {.0002,2,Sort::Turn,.8,1.2},{.0002,2,Sort::Plain,.4,9.},{.0002,2,Sort::Plain,.6,9.},                              // 6 the ship: where in its swing, how wide, and what it gains
    {.0002,2,Sort::Turn,.12,.6},{.0002,2,Sort::Plain,.4,9.},                                                          // 9 the big wheel
    {.005,2,Sort::Plain,4.,9.},{.005,2,Sort::Plain,20.,99.},{.01,2,Sort::Clock,2.,3.},                                // 11 the tower: how high, how fast, how long
    {.01,3,Sort::Track,7.,45.},{.005,2,Sort::Plain,14.,99.},{.01,2,Sort::Clock,2.,3.},{.005,2,Sort::Plain,2.,9.},     // 14 a train: where, how fast, how long, its bars
    {.01,3,Sort::Track,7.,45.},{.005,2,Sort::Plain,14.,99.},{.01,2,Sort::Clock,2.,3.},{.005,2,Sort::Plain,2.,9.},     // 18 the other one
    {.005,3,Sort::Stream,3.,14.},{.005,2,Sort::Plain,9.,99.},{.01,2,Sort::Clock,2.,3.},                               // 22 three logs
    {.005,3,Sort::Stream,3.,14.},{.005,2,Sort::Plain,9.,99.},{.01,2,Sort::Clock,2.,3.},
    {.005,3,Sort::Stream,3.,14.},{.005,2,Sort::Plain,9.,99.},{.01,2,Sort::Clock,2.,3.},
    {.01,2,Sort::Clock,2.,3.}                                                                                         // 31 the round of the bumper cars
};
static_assert(sizeof(Table)/sizeof(Table[0])==32);
double Between(Sort s,double a)
{
    switch(s) { case Sort::Turn: return Turned(a); case Sort::Track: return std::remainder(a,DragonLength()); case Sort::Stream: return std::remainder(a,FlumeLength()); default: return a; }
}
}
using namespace fairtwo;

// ---------------------------------------------------------------- who sits where
int Park::Riders(Ride ride,int which) const
{
    int n=on==ride && ride!=None && (which<0 || train==which);
    for(const Mate& m:mates) n+=m.on==ride && ride!=None && (which<0 || m.train==which);
    return n;
}
bool Park::With(Ride ride,int which) const { for(const Mate& m:mates) if(m.on==ride && (which<0 || m.train==which)) return true; return false; }
int Park::MatePlace(int who) const
{
    const Mate& m=mates[size_t(who)];
    return m.on==Draak && m.train!=train?m.seat+100:m.on==Logs?((m.train-train+Flume::Logs)%Flume::Logs)*Flume::Seats+m.seat:m.seat;
}
bool Park::Mated(Ride ride,int which) const { for(int i=0;i<Mates;i++) if(mates[size_t(i)].on==ride && MatePlace(i)==which) return true; return false; }
int Park::Owner(int car) const { if(on==Bumpers && seat==car) return Mates; for(int i=0;i<Mates;i++) if(mates[size_t(i)].on==Bumpers && mates[size_t(i)].seat==car) return i; return -1; }

int Park::First(Ride ride,int which) const
{
    for(int i=0;i<=Mates;i++) {
        // His own number counts as well; without friends he has none, and then he comes last, and is the only one.
        if((i==self || (i==Mates && self<0)) && on==ride && (which<0 || train==which)) return seat;
        if(i<Mates && i!=self && mates[size_t(i)].on==ride && (which<0 || mates[size_t(i)].train==which)) return mates[size_t(i)].seat;
    }
    return -1;
}

int Park::Beside(Ride ride,int seat_,bool people) const
{
    const auto ring=[](int a,int b,int n) { const int d=((a-b)%n+n)%n; return d*2>n?(n-d)*2+1:d*2; };       // one further on is nearer than one back
    int count=0; switch(ride) { case Draak: count=Dragon::Cars*2; break; case Horses: count=HorsesAll; break; case Swings: count=SwingSeats; break; case Tower: count=TowerSeats; break;
        case Ship: count=ShipRows*2; break; case Bumpers: count=BumperCount; break; case Wheel: count=Cabins*2; break; case Logs: count=Flume::Seats-1; break; default: return 0; }
    int best=-1; double least=1.e9; const Perched from=Place(ride,seat_);
    for(int i=0;i<count;i++) {
        if(i==seat_ || Mated(ride,i) || (people && Crowd(ride,i)) || (on==ride && i==seat)) continue;
        double cost=0.;
        switch(ride) {
        case Draak: case Ship: cost=std::abs(i/2-seat_/2)*4.+(i/2==seat_/2?0.:i%2!=seat_%2); break;
        case Horses: case Bumpers: { const Perched s=Place(ride,i); cost=std::hypot(s.x-from.x,s.y-from.y); break; }
        case Swings: cost=ring(i,seat_,SwingSeats); break;
        case Tower: cost=ring(i,seat_,TowerSeats); break;
        case Wheel: cost=ring(i/2,seat_/2,Cabins)*4.+(i%2); break;
        default: cost=std::abs(i-seat_)*2.+(i>seat_); break;
        }
        if(cost<least) { least=cost; best=i; }
    }
    return best<0?seat_:best;
}

int Park::Buddy() const
{
    if(on==None || on==Bumpers) return -1;
    int best=-1; double least=9.; const Perched me=Place(on,seat);
    for(int i=0;i<Mates;i++) if(mates[size_t(i)].on==on && (!Trains(on) || mates[size_t(i)].train==train)) {
        const Perched s=Place(on,MatePlace(i)); const double d=std::sqrt((s.x-me.x)*(s.x-me.x)+(s.y-me.y)*(s.y-me.y)+(s.z-me.z)*(s.z-me.z));
        if(d<least) { least=d; best=i; }
    }
    return best;
}

int Park::Platform() const
{
    const int open=dragon.Standing(); if(open>=0) return open;
    // The bars of his friend are only just coming down: they go up again for him.
    for(int i=0;i<2;i++) if(dragon.trains[i].phase==CoasterTrain::Closing && dragon.trains[i].clock<1.7 && With(Draak,i)) return i;
    return -1;
}

double Park::Youngest(Ride ride,int which) const
{
    double least=on==ride && (which<0 || train==which)?clock:1.e9;
    for(const Mate& m:mates) if(m.on==ride && (which<0 || m.train==which)) least=std::min(least,m.since);
    return least;
}

// ---------------------------------------------------------------- waiting for each other
bool Park::Calls(Ride ride) const
{
    if(Riders(ride)) return false;
    if(called==ride) return true;
    for(const Mate& m:mates) if(m.at==ride && m.on==None) return true;
    return false;
}
bool Park::Everybody(Ride ride) const
{
    bool any=on==ride; if(on==ride && !leaving) return false;
    for(const Mate& m:mates) if(m.on==ride) { any=true; if(!m.leaving) return false; }
    return any;
}
bool Park::Still(Ride ride) const
{
    if(!Riders(ride)) return false;
    const Berth& b=berths[Dock(ride,0)];
    if(!b.away || Youngest(ride)<1.2 || b.runs>Lasts) return true;
    if(asks==ride) return true;
    for(const Mate& m:mates) if(m.asks==ride && m.on==None) return true;
    return false;
}
bool Park::Rests(Ride ride) const
{
    switch(ride) {
    case Swings: return rate[Swings]<.05 && hoist<.05;
    case Tower: return lift==Down && high<.05;
    case Ship: return sway<.13;
    case Wheel: { const int f=First(Wheel); return f<0 || std::abs(Turned(f/2*Whole/Cabins-angle[Wheel]+Whole/4.))<.02; }
    default: return true;
    }
}
double Park::Waits() const { if(on==None || !coming) return 0.; const Berth& b=berths[Dock(on,train)]; return b.away?0.:std::max(0.,Patience-b.waited); }

// Is there somebody on his way to it: close by, or a little further and running this way? His father, his friend, or he himself.
bool Park::Comes(const Game& g,Ride ride) const
{
    const Pose gate=ride==Horses?Pose{HorseX,HorseY,Ground}:ride==Draak?Pose{(DeckX0+DeckX1)*.5,DeckY1-1.6,Dragon::DeckZ}:Gate(ride); const double wide=ride==Horses?9.:ride==Draak?11.:ride==Bumpers?4.:0.;
    const auto near=[&](double x,double y,double vx,double vy) {
        const double dx=gate.x-x,dy=gate.y-y,d=std::hypot(dx,dy),off=std::max(0.,d-wide);
        return off<11. || (off<32. && (dx*vx+dy*vy)/std::max(1.,d)>1.2);
    };
    if(on==None && g.active==Foot && !g.airborne) { const Pose& p=g.fleet[Foot]; if(near(p.x,p.y,p.speed*std::cos(p.yaw),p.speed*std::sin(p.yaw))) return true; }
    for(int i=0;i<Mates;i++) { const auto& f=g.company.all[size_t(i)]; if(f.here && !f.rides && !f.guest && !f.aloft && !f.still && mates[size_t(i)].on==None && near(f.x,f.y,f.vx,f.vy)) return true; }
    return false;
}

// Is there a friend on the island at all? Then he gets half a second in which it can be seen that he comes.
bool Park::Company() const { for(const Mate& m:mates) if(m.here) return true; return false; }

void Park::Docks(const Game& g,double dt)
{
    coming=false;
    for(int r=1;r<int(Rides);r++) for(int k=0;k<(r==Draak?2:r==Logs?Flume::Logs:1);k++) {
        const Ride ride=Ride(r); const bool line=Trains(ride); const int which=line?k:-1; Berth& b=berths[Dock(ride,k)];
        const bool stands=!line || (ride==Draak?dragon.trains[k].phase==CoasterTrain::Open:stream.logs[k].open);
        if(!Riders(ride,which)) { b=Berth(); continue; }
        if(!stands) { b=Berth(); b.away=true; continue; }
        if(line && !b.wants) { b.waited=0.; b.away=false; continue; }      // it came home: they stay, get out, or go once more
        const bool friends=self>=0, comes=friends && ride!=Bumpers && b.waited<Patience && Comes(g,ride);
        if(!b.away) {
            b.waited+=dt; b.runs=0.;
            if(on==ride && (!line || train==k)) coming=comes;
            if(!comes && (line?b.waited>(Company()?.5:0.) && (!With(ride,which) || Youngest(ride,which)>.5):b.waited>1.6 && Youngest(ride)>1.2)) b.away=true;
        } else if(!line && ride!=Bumpers && friends && Riders(ride)>1) {
            // For two it has an end: it comes to rest, everybody claps, and it begins again by itself.
            b.runs+=dt; if(b.runs>Lasts && Rests(ride)) { if(b.stood<=0.) ++finals; b.stood+=dt; if(b.stood>5.) b=Berth(); }
        }
    }
    // They chose the same place in the same moment: the higher number moves over.
    if(on!=None && self>=0) for(int i=0;i<self;i++) if(mates[size_t(i)].on==on && (!Trains(on) || mates[size_t(i)].train==train) && mates[size_t(i)].seat==seat && clock<3.) { seat=Beside(on,seat); break; }
    // Arms up, both at once.
    for(Mate& m:mates) { m.since+=dt; m.cheer=std::max(0.,m.cheer-dt); }
    const int pal=Buddy(); const bool now=pal>=0 && cheer>0. && mates[size_t(pal)].cheer>0.;
    if(now && !bothUp) ++togethers;
    bothUp=now;
}

// Out in the middle of it, while his friend stays. High up he sails down under his parachute; low down he just steps off.
void Park::Leap(Game& g)
{
    const Perched s=Seat(); const Ride from=on;
    if(s.z-Ground<6.) { Drop(g); return; }
    Pose p; p.x=s.x; p.y=s.y; p.z=s.z; p.yaw=std::atan2(s.fy,s.fx);
    double ox=s.fx,oy=s.fy;                                                    // away from it
    if(from==Wheel) { ox=0.; oy=-1.; } else if(from==Ship) { ox=1.; oy=0.; } else if(from==Swings) { ox=(s.x-SwingX)/8.; oy=(s.y-SwingY)/8.; }
    const double n=std::max(.01,std::hypot(ox,oy)); ox/=n; oy/=n;
    p.x+=ox*4.; p.y+=oy*4.; p.yaw=std::atan2(oy,ox); p.speed=5.; p.vz=3.2;
    Off(); ++offs; ++leaps;
    g.fleet[Foot]=p; g.airborne=true; g.skydive=false; g.chute=true; g.sound=Cue::Chute;
}

// ---------------------------------------------------------------- one ride on every screen
Park::Moment Park::Now(double at) const
{
    Moment m; m.at=at; auto& v=m.v; auto& d=m.d;
    v[0]=angle[Horses]; v[1]=rate[Horses]; v[2]=angle[Swings]; v[3]=rate[Swings]; v[4]=fling; v[5]=hoist; v[6]=phase; v[7]=sway; v[8]=pump; v[9]=angle[Wheel]; v[10]=rate[Wheel]; v[11]=high; v[12]=sink; v[13]=stage;
    for(size_t i=0;i<2;i++) { const CoasterTrain& t=dragon.trains[i]; v[14+4*i]=t.s; v[15+4*i]=t.v; v[16+4*i]=t.clock; v[17+4*i]=t.bars; d[1+i]=uint8_t(t.phase); }
    for(size_t i=0;i<size_t(Flume::Logs);i++) { const FlumeLog& l=stream.logs[i]; v[22+3*i]=l.s; v[23+3*i]=l.v; v[24+3*i]=l.clock; d[3]=uint8_t(d[3]|(l.open?1u<<i:0u)); }
    v[31]=rink; d[0]=uint8_t(lift);
    for(size_t i=0;i<berths.size();i++) if(berths[i].away) d[4+i/8]=uint8_t(d[4+i/8]|1u<<(i%8));
    return m;
}
void Park::Set(const Moment& m,bool all)
{
    const auto& v=m.v; const auto& d=m.d;
    const auto round=[](double a) { return std::fmod(a,Whole); };
    angle[Horses]=round(v[0]); rate[Horses]=std::max(0.,v[1]); angle[Swings]=round(v[2]); rate[Swings]=std::max(0.,v[3]); fling=v[4]; hoist=std::clamp(v[5],0.,1.); phase=round(v[6]); sway=std::max(0.,v[7]); pump=v[8];
    angle[Wheel]=round(v[9]); rate[Wheel]=v[10]; high=std::max(0.,v[11]); sink=v[12]; stage=std::max(0.,v[13]); angle[Ship]=sway*std::sin(phase);
    for(size_t i=0;i<2;i++) { CoasterTrain& t=dragon.trains[i]; const double whole=DragonLength(); t.s=v[14+4*i]; if(t.s>=whole) t.s-=whole; if(t.s<0. && t.phase!=CoasterTrain::Coming) t.s+=whole; t.v=std::max(0.,v[15+4*i]); t.clock=std::max(0.,v[16+4*i]); t.bars=std::clamp(v[17+4*i],0.,1.); }
    for(size_t i=0;i<size_t(Flume::Logs);i++) { FlumeLog& l=stream.logs[i]; l.s=v[22+3*i]; if(l.s>=FlumeLength()) l.s-=FlumeLength(); if(l.s<0.) l.s+=FlumeLength(); l.v=std::max(0.,v[23+3*i]); l.clock=std::max(0.,v[24+3*i]); }
    rink=std::max(0.,v[31]);
    if(!all) return;
    lift=Lift(std::min<int>(d[0],Bob)); for(size_t i=0;i<2;i++) dragon.trains[i].phase=CoasterTrain::Phase(std::min<int>(d[1+i],CoasterTrain::Coming)); for(size_t i=0;i<size_t(Flume::Logs);i++) stream.logs[i].open=d[3]>>i&1u;
}

void Park::Follow(Game& g,double dt)
{
    const Words& w=g.words; if(!w.on) return;
    // His own even clock for this: the shared one goes on once a picture, and a picture has a few steps.
    local+=dt; const double off=w.clock-local; if(std::abs(off)>.3) { local=w.clock; past.clear(); } else local+=std::clamp(off,-dt*.25,dt*.25);
    if(leads || !follows) { past.clear(); gap.fill(0.); given.fill(0.); return; }
    if(local-lastSaid>1.6) { follows=false; return; }
    Moment now=Now(local); bool knows=false;
    // What the other one said of a moment ago, against what it was here at that moment and what has been set right since.
    if(!told.empty() || said.at>0.) {
        // Older than what he remembers himself: the next one will do.
        if(!past.empty() && said.at>0. && said.at>=past.front().m.at) {
            size_t i=past.size(); while(i-->1 && past[i-1].m.at>said.at) {}
            const Then &a=past[i>0?i-1:0],&b=past[std::min(i,past.size()-1)]; const double k=b.m.at>a.m.at?std::clamp((said.at-a.m.at)/(b.m.at-a.m.at),0.,1.):0.;
            // What a ride is doing: twice another answer, and what the one who decides says is so.
            // Back from a menu (learns) he takes over everything at once: soon he decides again, and what he does not know by then the one who stayed would have to jump to.
            const auto differs=[&](size_t n) { const bool is=now.d[n]!=said.d[n] && b.m.d[n]!=said.d[n]; apart[n]=is?apart[n]+1:0; return is && apart[n]>=(learns?1:2); };
            // What is taken over as it was said counts as given, or the next answer would set it right a second time.
            bool set=false; const double age=std::max(0.,local-said.at); std::array<bool,size_t(Runs)> taken{}; const auto take=[&](size_t n,double v) { given[n]+=v-now.v[n]; now.v[n]=v; taken[n]=true; set=true; };
            if(differs(0)) { now.d[0]=said.d[0]; take(13,said.v[13]+age); take(12,said.v[12]); }
            for(size_t t=0;t<2;t++) if(differs(1+t)) { now.d[1+t]=said.d[1+t]; take(16+4*t,said.v[16+4*t]+age); take(15+4*t,said.v[15+4*t]); take(17+4*t,said.v[17+4*t]); }
            if(differs(3)) { now.d[3]=said.d[3]; for(size_t l=0;l<size_t(Flume::Logs);l++) { take(24+3*l,said.v[24+3*l]+age); take(23+3*l,said.v[23+3*l]); } set=true; }
            if(set) Set(now,true);
            for(size_t n=0;n<berths.size();n++) if(berths[n].waited>.3 || berths[n].away) { const bool is=said.d[4+n/8]>>(n%8)&1u; if(is && !berths[n].away) { berths[n].away=true; berths[n].runs=0.; } }
            for(size_t n=0;n<size_t(Runs);n++) {
                const Dial& row=Table[n]; double e;
                if(row.sort==Sort::Clock) e=said.v[n]+age-now.v[n];
                else { const double then=a.m.v[n]+Between(row.sort,b.m.v[n]-a.m.v[n])*k; e=Between(row.sort,said.v[n]-then)-(given[n]-(a.given[n]+(b.given[n]-a.given[n])*k)); }
                // A clock that stands still over there (somebody waits) stands still here as well.
                if(row.sort==Sort::Clock && std::abs(e)>1.2 && n!=31 && !learns) e=0.;
                gap[n]=taken[n]?0.:e;
            }
            knows=true;
        }
        said.at=0.; told.clear();
    }
    bool any=false;
    for(size_t n=0;n<size_t(Runs);n++) if(gap[n]!=0.) {
        const Dial& row=Table[n]; const double give=learns || std::abs(gap[n])>row.jump?gap[n]:std::clamp(gap[n]*(1.-std::exp(-dt*7.)),-row.most*dt,row.most*dt);
        gap[n]-=give; if(std::abs(gap[n])<1.e-7) gap[n]=0.;
        now.v[n]+=give; given[n]+=give; any=true;
    }
    if(any) Set(now,false);
    // Only now, with an answer that he could use, does he know how everything stands.
    if(knows && learns && learning>.5) learns=false;
    now=Now(local); past.push_back({now,given}); while(past.size()>160) past.pop_front();
}

// ---------------------------------------------------------------- what is said
void Park::Alone()
{
    mates.fill(Mate()); self=-1; leads=true; follows=learns=false; learning=0.; heardAt=-9.; asks=None; coming=false; knocks.clear(); past.clear(); gap.fill(0.); given.fill(0.); hadOn.fill(0); said=Moment(); told.clear(); lastSaid=-9.; local=0.; rink=0.;
}

void Park::Hears(Game& g)
{
    const Words& w=g.words; self=w.me;
    // Back from a menu, or only just here: whoever was at the fair all the time knows how far everything is.
    // Whoever sat in a ride on his own island (heardAt below zero) goes on as he goes: nothing under him may jump.
    if(w.clock-heardAt>.5) { learns=on==None || heardAt>0.; learning=0.; } else if(learns && (learning+=w.clock-heardAt)>2.5) learns=false;
    heardAt=w.clock;
    for(int i=0;i<Mates;i++) {
        Mate& m=mates[size_t(i)]; const Spel::Heard* h=w.There(i)?g.spel.Last(i,Spel::Zit,w.clock,1.4):nullptr;
        if(!h) { m=Mate(); hadOn[size_t(i)]=0; continue; }
        Unbag u(h->bytes); const uint32_t a=u.Byte(),b=u.Byte(),flags=u.Byte(),place=u.Byte(); const double when=u.Fix(.01,4),up=u.Byte()*.01;
        if(!u.End() || (a&15u)>=uint32_t(Rides) || (a>>4)>=uint32_t(Rides) || (b&15u)>=uint32_t(Rides)) continue;
        Mate now; now.here=true; now.on=Ride(a&15u); now.at=Ride(a>>4); now.asks=Ride(b&15u); now.train=int(b>>4); now.leaving=flags&1u; now.more=flags&2u; now.learns=flags&4u; now.still=flags&8u; now.seat=int(place);
        const int most=now.on==Horses?HorsesAll:now.on==Bumpers?BumperCount:now.on==Logs?Flume::Seats:now.on==Swings?SwingSeats:now.on==Wheel?Cabins*2:12;
        if(now.on!=None && (now.seat>=most || now.train>=(now.on==Draak?2:Flume::Logs))) continue;
        now.since=std::clamp(w.clock-when,0.,4000.); now.cheer=std::max(0.,std::min(2.,up)-(w.clock-h->at));
        // He has just sat down, or wants to go once more: then the train and the log go.
        const int key=now.on==None?0:int(now.on)*256+now.train*32+now.seat+1; Berth& dock=berths[Dock(now.on,now.train)];
        if(now.on!=None && (key!=hadOn[size_t(i)] || (now.more && !m.more))) { dock.wants=true; if(key!=hadOn[size_t(i)] && !Trains(now.on) && dock.runs>Lasts) dock.runs=0.; }
        hadOn[size_t(i)]=key; m=now;
    }
    // Who decides: the lowest number that is there with all his attention and knows how it stands. Nobody like that: the lowest.
    int first=-1; for(int pass=0;pass<2 && first<0;pass++) for(int i=0;i<Mates && first<0;i++) if(i==w.me?(pass || !learns):mates[size_t(i)].here && (pass || (!mates[size_t(i)].learns && !mates[size_t(i)].still))) first=i;
    leads=first==w.me || first<0;
    // Nobody heard yet is not the same as nobody there: for a moment and a half he keeps listening.
    if(leads && learns) for(const Mate& m:mates) if(m.here && m.learns) learns=false;
    if(!leads) if(const auto* h=g.spel.Last(first,Spel::Rit,w.clock,1.4); h && h->bytes!=told && h->at!=lastSaid) {
        Unbag u(h->bytes); Moment m; m.at=u.Fix(.001,5); for(size_t n=0;n<size_t(Runs);n++) m.v[n]=u.Fix(Table[n].step,Table[n].size); for(auto& x:m.d) x=uint8_t(u.Byte());
        if(u.End() && std::abs(m.at-w.clock)<3.) { said=m; told=h->bytes; lastSaid=h->at; if(!follows) { follows=true; past.clear(); given.fill(0.); gap.fill(0.); } }
    }
    // The cars on the floor: his own each of them says himself, the rest the one who decides.
    for(int i=0;i<Mates;i++) if(const auto* h=w.There(i)?g.spel.Last(i,Spel::Bots,w.clock,1.):nullptr) {
        Unbag u(h->bytes); const int n=int(u.Byte());
        for(int k=0;k<n && u.ok;k++) {
            const int car=int(u.Byte()); Follows f; f.x=RinkX+u.Fix(.001,2); f.y=RinkY+u.Fix(.001,2); f.yaw=u.Fix(.0002,2); f.vx=u.Fix(.001,2); f.vy=u.Fix(.001,2); f.spin=u.Fix(.001,2); f.wheel=u.Fix(.01,1);
            if(!u.ok || car>=BumperCount || std::abs(f.x-RinkX)>RinkL || std::abs(f.y-RinkY)>RinkW) break;
            const int own=Owner(car); if(own!=i && !(own<0 && i==first)) continue;
            Follows& o=far[size_t(car)]; f.age=std::max(0.,w.clock-h->at); f.loose=o.loose; f.struck=o.struck; f.felt=o.felt; if(f.age<o.age+.001 || o.age>1.) o=f;
        }
    }
    for(Words::Word said1;g.words.Take(Topic::Spel,said1);) {
        Unbag u(said1.bytes); const uint32_t sort=u.Byte();
        if(sort==1u) { Knock k; const uint32_t to=u.Byte(); k.car=int(u.Byte()); k.vx=u.Fix(.001,2); k.vy=u.Fix(.001,2); k.spin=u.Fix(.001,2); k.hard=u.Fix(.01,2); k.x=RinkX+u.Fix(.001,2); k.y=RinkY+u.Fix(.001,2); k.who=said1.who; if(u.End() && k.car<BumperCount && (to==uint32_t(w.me) || (to==255u && leads))) Knocked(k); }
    }
}

void Park::Knocked(const Knock& k)
{
    const int own=Owner(k.car); const bool his=own==Mates; if(!his && !(own<0 && leads)) return;
    // Did he feel this one here already? Then he does not fly off a second time; but was it only soft here and a bump over there, then it is a bump for both.
    int from=-1; for(int i=0;i<BumperCount;i++) if(Owner(i)==k.who) from=i;
    if(his && from>=0 && k.hard>.8 && far[size_t(from)].felt>.6) { far[size_t(from)].felt=0.; ++bops; bopped=k.who; bopHard=std::clamp(k.hard,0.,8.); bopX=k.x; bopY=k.y; }
    if(from>=0 && his && far[size_t(from)].struck<.35) return;
    if(!his && far[size_t(k.car)].struck<.35) return;
    Bumper& b=cars[size_t(k.car)]; const double n=std::hypot(k.vx,k.vy),most=n>8.?8./n:1.;
    b.vx+=k.vx*most; b.vy+=k.vy*most; b.spin=std::clamp(b.spin+std::clamp(k.spin,-3.4,3.4),-3.4,3.4); b.spark=std::max(b.spark,.35+.12*std::clamp(k.hard,0.,8.));
    if(from>=0) far[size_t(from)].struck=0.;
    if(his) { ++bangs; bangX=k.x; bangY=k.y; bangHard=std::clamp(k.hard,0.,8.); bangHis=true; }
    else { b.laugh=1.4; far[size_t(k.car)].struck=0.; }
}

void Park::Tells(Game& g)
{
    Words& w=g.words; Spel& s=g.spel; const Pose& p=g.Player();
    const bool here=on!=None || std::hypot(p.x-HorseX,p.y-at::KY(140.))<900.; if(!here) { knocks.clear(); heardAt=-9.; return; }
    // Where he sits, and what he wants.
    Bag b; const Ride at=on==None?called:None; b.Byte(uint32_t(on)|uint32_t(at)<<4).Byte(uint32_t(asks)|uint32_t(train)<<4).Byte((leaving?1u:0u)|(more?2u:0u)|(learns?4u:0u)).Byte(uint32_t(seat));
    const std::string key=b.bytes; b.Fix(w.clock-clock,.01,4).Byte(uint32_t(std::clamp(cheer,0.,2.)*100.));
    static_assert(Rides<=16); const bool other=key!=spoke || (cheer>1.75 && !up1); spoke=key; up1=cheer>1.75;
    if(s.Due(Spel::Zit,w.clock,.1) || other) s.Say(Spel::Zit,b);
    bool anybody=false,play=on==Bumpers; for(const Mate& m:mates) { anybody|=m.here; play|=m.on==Bumpers; }
    if(leads && anybody && s.Due(Spel::Rit,w.clock,.1)) {
        const Moment m=Now(local); Bag r; r.Fix(m.at,.001,5); for(size_t n=0;n<size_t(Runs);n++) r.Fix(Table[n].sort==Sort::Turn?Turned(m.v[n]):m.v[n],Table[n].step,Table[n].size); for(uint8_t x:m.d) r.Byte(x);
        s.Say(Spel::Rit,r);
    }
    if(play && anybody && (leads || on==Bumpers) && s.Due(Spel::Bots,w.clock,1./30.)) {
        Bag r; int n=0; for(int i=0;i<BumperCount;i++) { const int own=Owner(i); n+=own==Mates || (own<0 && leads); } r.Byte(uint32_t(n));
        for(int i=0;i<BumperCount;i++) { const int own=Owner(i); if(own!=Mates && !(own<0 && leads)) continue; const Bumper& c=cars[size_t(i)]; r.Byte(uint32_t(i)).Fix(c.x-RinkX,.001,2).Fix(c.y-RinkY,.001,2).Fix(c.yaw,.0002,2).Fix(c.vx,.001,2).Fix(c.vy,.001,2).Fix(c.spin,.001,2).Fix(c.wheel,.01,1); }
        s.Say(Spel::Bots,r);
    }
    for(const Knock& k:knocks) { Bag r; r.Byte(1).Byte(k.who>=0 && k.who<Mates?uint32_t(k.who):255u).Byte(uint32_t(k.car)).Fix(k.vx,.001,2).Fix(k.vy,.001,2).Fix(k.spin,.001,2).Fix(k.hard,.01,2).Fix(k.x-RinkX,.001,2).Fix(k.y-RinkY,.001,2); w.Tell(Topic::Spel,r.bytes); }
    knocks.clear();
}

void Park::Paused(Game& g)
{
    if(on==None || !g.spel.Due(Spel::Zit,g.words.clock,.1)) return;
    Bag b; b.Byte(uint32_t(on)).Byte(uint32_t(train)<<4).Byte(8u).Byte(uint32_t(seat)).Fix(g.words.clock-clock,.01,4).Byte(0); g.spel.Say(Spel::Zit,b);
}
}
