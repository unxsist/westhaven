// Playing together: the packets, the server and the end of the line in the game. See IslandSamen.h.
#include "IslandSamen.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace island
{
namespace samen
{
namespace
{
constexpr uint16_t Magic=0x4857;
enum class Post1 : uint8_t { Hello=1, Here=2, Knocks=3, Welcome=4, No=5, Play=6, World=7, Bye=8, Stranger=9, Live=10 };
constexpr int Head=5, HelloSize=160;               // a question is never shorter than its answer: nobody can use the server to shout at others
constexpr double Tau=6.283185307179586;
constexpr double Spot=1./200., Way=Tau/65536., Rush=1./64., Dial=.01;

void Begin(Pen& pen,Post1 kind) { pen.Two(Magic); pen.Two(Version); pen.Byte(uint32_t(kind)); }
int32_t After(uint32_t a,uint32_t b) { return int32_t(a-b); }             // of a clock that starts again from zero
uint64_t Stir(uint64_t v) { v+=0x9e3779b97f4a7c15ull; v=(v^(v>>30))*0xbf58476d1ce4e5b9ull; v=(v^(v>>27))*0x94d049bb133111ebull; return v^(v>>31); }

}
static_assert(Version==6,"the number stands in Mark as well"); const char* Mark() { return "westhaven-samen-packets-6"; }
uint32_t Sum(const uint8_t* data,int size) { uint32_t h=2166136261u; for(int i=0;i<size;i++) { h^=data[i]; h*=16777619u; } h^=h>>15; h*=0x2c1b3c6du; return h^h>>13; }
void Seal(Pen& pen) { if(!pen.ok) return; pen.room+=4; pen.Four(Sum(pen.at,pen.used)); }
bool Whole(const uint8_t* data,int& size) { if(size<9) return false; size-=4; const uint32_t s=Sum(data,size); for(int i=0;i<4;i++) if(data[size+i]!=uint8_t(s>>(8*i))) return false; return true; }
static void Write(Pen& pen,const Face& f) { for(uint8_t v:{f.head,f.outfit,f.hat,f.skin,f.hair,f.top,f.lower,f.shoes,f.hatTint,f.breed,f.collar,f.tall}) pen.Byte(v); }
static void Read(Reader& in,Face& f) { for(uint8_t* v:{&f.head,&f.outfit,&f.hat,&f.skin,&f.hair,&f.top,&f.lower,&f.shoes,&f.hatTint,&f.breed,&f.collar}) *v=uint8_t(std::min(in.Byte(),63u)); f.tall=uint8_t(std::min(in.Byte(),120u)); }

static void Write(Pen& pen,const Sky& s) { pen.Fix(s.hour,.001,3); pen.Byte(uint32_t(s.climate)|(s.winter?128u:0u)); pen.Byte(s.turn); }
static void Write(Pen& pen,const Round& r)
{
    pen.Byte(r.id); if(!r.id) return;
    pen.Byte(uint32_t(r.sort)|uint32_t(r.phase)<<5); for(uint8_t v:{r.lead,r.turn,r.in,r.said,r.done,r.what}) pen.Byte(v);
    pen.Four(r.from); pen.Four(r.till); for(double v:{r.x,r.y,r.z}) pen.Fix(v,Spot,3);
    for(uint8_t v:r.points) pen.Byte(v);
}
static bool Read(Reader& in,Round& r)
{
    r=Round(); r.id=uint8_t(in.Byte()); if(!r.id) return in.ok;
    const uint32_t both=in.Byte();
    if((both&31u)<1u || (both&31u)>=uint32_t(Fun::Count) || both>>5>=uint32_t(Phase::Count)) return false;
    r.sort=Fun(both&31u); r.phase=Phase(both>>5); for(uint8_t* v:{&r.lead,&r.turn,&r.in,&r.said,&r.done,&r.what}) *v=uint8_t(in.Byte());
    r.from=in.Four(); r.till=in.Four(); for(double* v:{&r.x,&r.y,&r.z}) *v=in.Fix(Spot,3);
    for(uint8_t& v:r.points) v=uint8_t(in.Byte());
    return in.ok && r.lead<Most;
}
static bool Read(Reader& in,Sky& s)
{
    s.hour=in.Fix(.001,3); const uint32_t c=in.Byte(); s.climate=uint8_t(c&127u); s.winter=c>=128u; s.turn=uint8_t(in.Byte());
    return in.ok && s.climate<Climates && s.hour>=0. && s.hour<=24.;
}

// A turn in six bytes: the largest of the four numbers follows from the others.
static void Write(Pen& pen,const Turn& given)
{
    const Turn q=Unit(given);
    const double v[4]={q.x,q.y,q.z,q.w};
    int big=0; for(int i=1;i<4;i++) if(std::abs(v[i])>std::abs(v[big])) big=i;
    const double sign=v[big]<0.?-1.:1.;
    uint64_t all=uint64_t(big);
    int shift=2;
    for(int i=0;i<4;i++) if(i!=big) { all|=uint64_t(std::lround((std::clamp(v[i]*sign,-.70711,.70711)/.70711*.5+.5)*32767.))<<shift; shift+=15; }
    for(int i=0;i<6;i++) pen.Byte(uint32_t(all>>(8*i))&255u);
}
static void Read(Reader& in,Turn& q)
{
    uint64_t all=0; for(int i=0;i<6;i++) all|=uint64_t(in.Byte())<<(8*i);
    const int big=int(all&3u);
    double v[4]={},sum=0.; int shift=2;
    for(int i=0;i<4;i++) if(i!=big) { v[i]=(double((all>>shift)&32767u)/32767.-.5)*2.*.70711; sum+=v[i]*v[i]; shift+=15; }
    v[big]=std::sqrt(std::max(0.,1.-sum));
    q=Unit({v[0],v[1],v[2],v[3]});
}

// What each kind of news carries.
namespace
{
enum Part : uint16_t { K=1, M=2, N=4, P=8, W=16, A=32, B=64, C=128, F=256, T=512 };
constexpr uint16_t Carries[int(Say::Count)]={
    F,0,K|N|P|W|A|B|C,K,P,0,K,K,K|M,0,K|M,K,K,K|N,K|M|N|P|W|A,N,0,K|M|A,P|A|B|C,K|M|N|W,
    K|M|P,K|M,K|M|N,K|M|N|P|W|A|B|C,K|M|N|P|W|A|B|C,K|M|N|A|B|C,K|M|N|P|W|A,K|M|N|A,K|M|N|P|W|A|B,K|M,K|N,K|M|T };
bool Private(Say s) { return s==Say::Fetch || s==Say::Answer || s==Say::Board || s==Say::Crew || s==Say::Swap; }      // needs somebody to go to
}

bool HomeNetwork(uint32_t ip)
{
    return ip>>24==10u || ip>>24==127u || ip>>20==0xac1u || ip>>16==0xc0a8u || ip>>16==0xa9feu;
}

void Pen::Fix(double v,double step,int bytes)
{
    const double most=double((1u<<(8*bytes-1))-1u);
    const double steps=std::isfinite(v)?std::clamp(std::round(v/step),-most,most):0.;
    const uint32_t u=uint32_t(int32_t(steps));
    for(int i=0;i<bytes;i++) Byte(u>>(8*i));
}
double Reader::Fix(double step,int bytes)
{
    uint32_t u=0; for(int i=0;i<bytes;i++) u|=Byte()<<(8*i);
    const int rest=32-8*bytes;
    return double(int32_t(u<<rest)>>rest)*step;
}

Turn Unit(Turn q)
{
    const double l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    if(!(l>1.e-9) || !std::isfinite(l)) return {};
    return {q.x/l,q.y/l,q.z/l,q.w/l};
}
Turn Times(const Turn& a,const Turn& b)
{
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y, a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x, a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w, a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
Turn Between(const Turn& a,const Turn& b,double part)
{
    double dot=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
    const double sign=dot<0.?-1.:1.; dot=std::min(1.,dot*sign);
    double u=1.-part,v=part;
    if(dot<.9995) { const double angle=std::acos(dot),s=std::sin(angle); u=std::sin(angle*(1.-part))/s; v=std::sin(angle*part)/s; }
    v*=sign;
    return Unit({a.x*u+b.x*v,a.y*u+b.y*v,a.z*u+b.z*v,a.w*u+b.w*v});
}
static Turn Back(const Turn& q) { return {-q.x,-q.y,-q.z,q.w}; }

void Write(Pen& pen,const State& s)
{
    pen.Four(s.at);
    pen.Byte((s.deck && s.mode==Mode::Foot?uint32_t(Mode::Count):uint32_t(s.mode))|uint32_t(s.jump&15u)<<2|(s.dog.on?64u:0u)|(s.things?128u:0u));
    pen.Two(s.flags);
    for(double v:{s.x,s.y,s.z}) pen.Fix(v,Spot,3);
    for(double v:{s.vx,s.vy,s.vz}) pen.Fix(v,Rush,2);
    Write(pen,s.q);
    pen.Byte(s.clip); pen.Two(uint32_t(std::clamp(std::isfinite(s.frame)?s.frame:0.,0.,1023.)*64.)); pen.Byte(s.guise);
    pen.Fix(std::clamp(s.lookYaw,-1.27,1.27),.01,1); pen.Fix(std::clamp(s.lookPitch,-1.27,1.27),.01,1);
    if(s.mode==Mode::Ride) {
        pen.Byte(s.model); pen.Three(s.paint); pen.Byte(s.form);
        pen.Fix(s.steer,1./120.,1); pen.Byte(uint32_t(std::lround(std::clamp(s.gas,0.,1.)*255.))); pen.Byte(uint32_t(std::lround(std::clamp(s.revs,0.,1.)*255.)));
        pen.Byte((s.sits&1u?s.sits&7u:0u)|uint32_t(std::min<int>(s.wear,31))<<3);
        if(s.sits&1u) { for(double v:{s.sx,s.sy,s.sz}) pen.Fix(v,.0025,2); pen.Fix(s.back,.01,1); }
        if(s.flags&Work) { pen.Fix(std::remainder(s.aim,Tau),Way,2); pen.Fix(s.lift,Way,2); }
    }
    if(s.mode==Mode::Guest) { pen.Byte(uint32_t(s.host&15u)|uint32_t(s.seat)<<4); pen.Fix(std::remainder(s.aim,Tau),Way,2); pen.Fix(s.lift,Way,2); pen.Byte(s.does); }
    if(s.dog.on) {
        pen.Byte(s.dog.doing); for(double v:{s.dog.x,s.dog.y,s.dog.z}) pen.Fix(v,.01,2);
        pen.Fix(s.dog.yaw,Way,2); pen.Fix(s.dog.speed,.1,1);
    }
    if(s.things) {
        const int n=std::clamp(s.things,0,MostThings);
        pen.Byte(uint32_t(n));
        for(int i=0;i<n;i++) {
            const Thing& t=s.thing[i];
            pen.Two(t.id); for(double v:{t.x,t.y,t.z}) pen.Fix(v,Spot,3);
            for(double v:{t.vx,t.vy,t.vz}) pen.Fix(v,Rush,2);
            Write(pen,t.q);
        }
    }
}

bool Read(Reader& in,State& s)
{
    s=State();
    s.at=in.Four();
    const uint32_t bits=in.Byte();
    s.deck=(bits&3u)==uint32_t(Mode::Count);           // three ways of being there, and the fourth number is on foot aboard the ship
    s.mode=s.deck?Mode::Foot:Mode(bits&3u); s.jump=uint8_t(bits>>2&15u); s.dog.on=bits&64u;
    s.flags=uint16_t(in.Two());
    for(double* v:{&s.x,&s.y,&s.z}) *v=in.Fix(Spot,3);
    for(double* v:{&s.vx,&s.vy,&s.vz}) *v=in.Fix(Rush,2);
    Read(in,s.q);
    s.clip=uint8_t(in.Byte()); s.frame=in.Two()/64.; s.guise=uint8_t(std::min(in.Byte(),31u));
    s.lookYaw=in.Fix(.01,1); s.lookPitch=in.Fix(.01,1);
    if(s.mode==Mode::Ride) {
        s.model=uint8_t(in.Byte()); s.paint=in.Three(); s.form=uint8_t(in.Byte());
        s.steer=std::clamp(in.Fix(1./120.,1),-1.,1.); s.gas=in.Byte()/255.; s.revs=in.Byte()/255.;
        const uint32_t how=in.Byte(); s.sits=uint8_t(how&7u); s.wear=uint8_t(how>>3);
        if(s.sits && !(s.sits&1u)) return false;
        if(s.sits) { for(double* v:{&s.sx,&s.sy,&s.sz}) *v=in.Fix(.0025,2); s.back=in.Fix(.01,1); }
        if(s.flags&Work) { s.aim=in.Fix(Way,2); s.lift=std::clamp(in.Fix(Way,2),-1.5,1.5); }
    }
    if(s.mode==Mode::Guest) {
        const uint32_t v=in.Byte(); s.host=uint8_t(v&15u); s.seat=uint8_t(v>>4);
        if(s.host>=Most || s.seat<1 || s.seat>MostSeats) return false;
        s.aim=in.Fix(Way,2); s.lift=std::clamp(in.Fix(Way,2),-1.5,1.5); s.does=uint8_t(in.Byte());
    }
    if(s.dog.on) {
        s.dog.doing=uint8_t(in.Byte()); for(double* v:{&s.dog.x,&s.dog.y,&s.dog.z}) *v=in.Fix(.01,2);
        s.dog.yaw=in.Fix(Way,2); s.dog.speed=in.Fix(.1,1);
    }
    if(bits&128u) {
        const int n=int(in.Byte());
        if(n<1 || n>MostThings) return false;
        s.things=n;
        for(int i=0;i<n;i++) {
            Thing& t=s.thing[i];
            t.id=uint16_t(in.Two()); for(double* v:{&t.x,&t.y,&t.z}) *v=in.Fix(Spot,3);
            for(double* v:{&t.vx,&t.vy,&t.vz}) *v=in.Fix(Rush,2);
            Read(in,t.q);
        }
    }
    return in.ok;
}

int Length(const Event& e)
{
    if(e.say>=Say::Count) return 0;
    const uint16_t c=Carries[int(e.say)];
    return 3+(c&K?1:0)+(c&M?1:0)+(c&N?4:0)+(c&P?9:0)+(c&W?2:0)+(c&A?3:0)+(c&B?3:0)+(c&C?3:0)+(c&F?12:0)+(c&T?1+int(e.text.size()):0);
}
void Write(Pen& pen,const Event& e)
{
    if(e.say>=Say::Count) { pen.ok=false; return; }
    const uint16_t c=Carries[int(e.say)];
    pen.Byte(uint32_t(e.say)); pen.Byte(e.from); pen.Byte(e.to);
    if(c&K) pen.Byte(e.k);
    if(c&M) pen.Byte(e.m);
    if(c&N) pen.Four(e.n);
    if(c&P) for(double v:{e.x,e.y,e.z}) pen.Fix(v,Spot,3);
    if(c&W) pen.Fix(e.yaw,Way,2);
    if(c&A) pen.Fix(e.a,Dial,3);
    if(c&B) pen.Fix(e.b,Dial,3);
    if(c&C) pen.Fix(e.c,Dial,3);
    if(c&F) Write(pen,e.face);
    if(c&T) { if(e.text.size()>size_t(Piece1)) { pen.ok=false; return; } pen.Byte(uint32_t(e.text.size())); for(char b:e.text) pen.Byte(uint8_t(b)); }
}
bool Read(Reader& in,Event& e)
{
    e=Event();
    const uint32_t say=in.Byte();
    if(say>=uint32_t(Say::Count)) return false;
    e.say=Say(say); e.from=uint8_t(in.Byte()); e.to=uint8_t(in.Byte());
    const uint16_t c=Carries[say];
    if(c&K) e.k=uint8_t(in.Byte());
    if(c&M) e.m=uint8_t(in.Byte());
    if(c&N) e.n=in.Four();
    if(c&P) for(double* v:{&e.x,&e.y,&e.z}) *v=in.Fix(Spot,3);
    if(c&W) e.yaw=in.Fix(Way,2);
    if(c&A) e.a=in.Fix(Dial,3);
    if(c&B) e.b=in.Fix(Dial,3);
    if(c&C) e.c=in.Fix(Dial,3);
    if(c&F) Read(in,e.face);
    if(c&T) {
        const int n=int(in.Byte()); if(n<1 || n>Piece1 || n>in.Left() || !e.k || e.k>=Topics) return false;
        e.text.resize(size_t(n)); for(char& b:e.text) b=char(uint8_t(in.Byte()));
    }
    if(e.to!=Everybody && e.to>=Most) return false;
    if(e.from!=Everybody && e.from>=Most) return false;
    if(e.say==Say::Sky && (e.k>=Climates || e.a<0. || e.a>24.)) return false;
    return in.ok;
}

// The same table as in Game::Skies: a long day, a short night and time to watch the sun go down.
double Pace(double hour)
{
    return hour>=7. && hour<17.5?10.5/480.:hour>=17.5 && hour<20.5?3./105.:hour>=20.5 || hour<5.?8.5/160.:2./75.;
}

// ---------------------------------------------------------------- the line
bool Outbox::Put(const Event& e,size_t most)
{
    if(waiting.size()>=most) return false;
    waiting.push_back({e,-9.});
    return true;
}
void Outbox::Write(Pen& pen,double now,double wait,int room)
{
    // Everything that goes along has numbers in a row, from the oldest that is due.
    size_t from=0; while(from<waiting.size() && now-waiting[from].sent<wait) from++;
    int size=0,count=0;
    if(!waiting.empty() && now-waiting[0].sent>=wait) from=0;        // the oldest is late: once more from there
    while(from+size_t(count)<waiting.size() && count<255) {
        const int more=Length(waiting[from+size_t(count)].e);
        if(size+more>room) break;
        size+=more; count++;
    }
    pen.Byte(uint32_t(count));
    if(!count) return;
    pen.Two(uint16_t(first+from));
    for(int i=0;i<count;i++) { Letter& l=waiting[from+size_t(i)]; samen::Write(pen,l.e); l.sent=now; }
}
void Outbox::Arrived(uint16_t next)
{
    const int n=int16_t(next-first);
    if(n<=0 || size_t(n)>waiting.size()) return;
    waiting.erase(waiting.begin(),waiting.begin()+n);
    first=next;
}
bool Inbox::Read(Reader& in,const std::function<void(const Event&)>& take)
{
    const int count=int(in.Byte());
    if(!count) return in.ok;
    uint16_t number=uint16_t(in.Two());
    for(int i=0;i<count;i++,number++) {
        Event e;
        if(!samen::Read(in,e)) return false;
        if(number!=next) continue;                 // had it already, or one before it is missing: it comes again
        next++; take(e);
    }
    return in.ok;
}

// ---------------------------------------------------------------- how a friend moves
void Track::Clear() { *this=Track(); }

void Track::Put(const State& s,double now)
{
    if(!kept.empty() && After(s.at,kept.back().at)<=0) {
        // A late one: it still helps, as long as its moment has not been shown.
        for(const State& k:kept) if(k.at==s.at) return;
        if(kept.size()<2 || After(s.at,kept.front().at)<0) return;
    }
    // How late does news of him come? The worst of the last seconds, and one beat more, is how far behind he is shown.
    const double old=now-double(s.at);
    late.push_back({now,old});
    while(late.size()>2 && now-late.front().first>2500.) late.pop_front();
    // One in twenty may miss it: that is what the guessing is for.
    static thread_local std::vector<double> sorted; sorted.clear(); for(const auto& l:late) sorted.push_back(l.second);
    std::sort(sorted.begin(),sorted.end());
    need=std::clamp(sorted[size_t(double(sorted.size()-1)*.95)]+Beat*1000.+12.,85.,420.);
    if(kept.empty()) delay=need;

    const bool shows=play>=0. && !kept.empty();
    State before; if(shows) before=Look(play);
    auto at=kept.end(); while(at!=kept.begin() && After(s.at,(at-1)->at)<0) --at;
    kept.insert(at,s);
    while(kept.size()>40) kept.pop_front();
    if(!shows) return;
    // What he now turns out to have done instead of what was guessed is made up for bit by bit.
    const State after=Look(play);
    if(before.jump!=after.jump) return;
    const double gap[3]={before.x-after.x,before.y-after.y,before.z-after.z},rush[3]={before.vx-after.vx,before.vy-after.vy,before.vz-after.vz};
    for(int i=0;i<3;i++) { off[i]+=gap[i]; pull[i]+=rush[i]; }
    aside=Unit(Times(Times(before.q,Back(after.q)),aside));
}

// Where he was at that moment: on a curve through what is known, or a little further along the way he went.
State Track::Look(double when) const
{
    size_t i=kept.size();
    while(i>0 && double(kept[i-1].at)>when) --i;
    if(i==0) return kept.front();
    const State& a=kept[i-1];
    if(i==kept.size()) {
        // Nothing newer. Straight on, turning as he did, and slower and slower.
        State s=a;
        const double t=std::max(0.,when-double(a.at))*.001, sure=.12, ease=.4, more=std::clamp(t-sure,0.,ease);
        const double on=std::min(t,sure)+more-more*more/(2.*ease);
        s.x+=a.vx*on; s.y+=a.vy*on; s.z+=a.vz*on;
        const double left=1.-more/ease;
        s.vx*=left; s.vy*=left; s.vz*=left;
        if(i>1 && kept[i-2].jump==a.jump && a.at!=kept[i-2].at) {
            const double span=double(After(a.at,kept[i-2].at))*.001;
            if(span<.2) { const Turn turned=Times(a.q,Back(kept[i-2].q)); s.q=Unit(Times(Between(Turn(),turned,std::min(on,.15)/span),a.q)); }
        }
        s.frame+=t*30.;
        return s;
    }
    const State& b=kept[i];
    if(a.jump!=b.jump || a.deck!=b.deck) return a;
    const double span=std::max(1.,double(After(b.at,a.at)))*.001,u=std::clamp((when-double(a.at))*.001/span,0.,1.),u2=u*u,u3=u2*u;
    State s=u<.5?a:b;
    const auto curve=[&](double p,double q,double v,double w,double& speed) {
        // The curve leaves and arrives with his speeds, but never swings out further than the way itself is long.
        const double way=q-p,most=1.6*std::abs(way)+.03;
        const double m0=std::clamp(v*span,-most,most),m1=std::clamp(w*span,-most,most);
        speed=v+(w-v)*u;
        return (2.*u3-3.*u2+1.)*p+(u3-2.*u2+u)*m0+(3.*u2-2.*u3)*q+(u3-u2)*m1;
    };
    s.x=curve(a.x,b.x,a.vx,b.vx,s.vx); s.y=curve(a.y,b.y,a.vy,b.vy,s.vy); s.z=curve(a.z,b.z,a.vz,b.vz,s.vz);
    s.q=Between(a.q,b.q,u);
    const auto mix=[&](double p,double q) { return p+(q-p)*u; };
    s.steer=mix(a.steer,b.steer); s.gas=mix(a.gas,b.gas); s.revs=mix(a.revs,b.revs);
    s.aim=a.aim+std::remainder(b.aim-a.aim,Tau)*u; s.lift=mix(a.lift,b.lift); s.lookYaw=mix(a.lookYaw,b.lookYaw); s.lookPitch=mix(a.lookPitch,b.lookPitch);
    if(a.clip==b.clip && b.frame>=a.frame && b.frame-a.frame<12.) s.frame=mix(a.frame,b.frame);
    if(a.dog.on && b.dog.on && (a.dog.doing&3)==(b.dog.doing&3)) {
        s.dog.x=mix(a.dog.x,b.dog.x); s.dog.y=mix(a.dog.y,b.dog.y); s.dog.z=mix(a.dog.z,b.dog.z); s.dog.speed=mix(a.dog.speed,b.dog.speed);
        s.dog.yaw=a.dog.yaw+std::remainder(b.dog.yaw-a.dog.yaw,Tau)*u;
    }
    for(int t=0;t<s.things;t++) for(int j=0;j<a.things;j++) for(int k=0;k<b.things;k++) if(a.thing[j].id==s.thing[t].id && b.thing[k].id==s.thing[t].id) {
        const Thing &p=a.thing[j],&q=b.thing[k]; Thing& r=s.thing[t];
        r.x=curve(p.x,q.x,p.vx,q.vx,r.vx); r.y=curve(p.y,q.y,p.vy,q.vy,r.vy); r.z=curve(p.z,q.z,p.vz,q.vz,r.vz); r.q=Between(p.q,q.q,u);
    }
    return s;
}

void Track::Even() { for(int i=0;i<3;i++) off[i]=pull[i]=0.; aside=Turn(); }

bool Track::Step(double now,double seconds,State& out)
{
    leapt=false;
    if(kept.empty()) return false;
    // His clock runs a little faster or slower until it is as far behind as it has to be. Never backwards.
    const double ms=std::clamp(seconds,0.,.25)*1000.;
    delay+=std::clamp(need-delay,-ms*.05,ms*.12);
    const double goal=now-delay;
    if(play<0. || std::abs(goal-play)>600.) { play=goal; Even(); }
    else play+=ms*(1.+std::clamp((goal-play-ms)*.004,-.12,.12));
    if(play>double(kept.back().at)) guessed++;
    out=Look(play);
    if(jump!=int(out.jump)) { leapt=true; jump=int(out.jump); Even(); }
    const double far=std::sqrt(off[0]*off[0]+off[1]*off[1]+off[2]*off[2]);
    if(far>25.) { Even(); leapt=true; }
    // A spring without overshoot, that begins with the speed he was shown with: no jerk at either end.
    constexpr double Stiff=8.; const double h=std::clamp(seconds,0.,.1), fade=std::exp(-Stiff*h);
    for(int i=0;i<3;i++) { const double v=pull[i]+Stiff*off[i]; const double to=(off[i]+v*h)*fade; pull[i]=(pull[i]-Stiff*v*h)*fade; off[i]=to; }
    aside=Between(Turn(),aside,std::exp(-seconds*7.));
    out.x+=off[0]; out.y+=off[1]; out.z+=off[2];
    out.q=Unit(Times(aside,out.q));
    while(kept.size()>3 && double(kept[1].at)<play-400.) kept.pop_front();
    return true;
}

// ---------------------------------------------------------------- the server
Hub::Hub(uint64_t secret) : salt(Stir(secret)) { dice^=uint32_t(salt); if(!dice) dice=1u; }

double Hub::Chance() { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; return (dice>>8)*(1./16777216.); }
int Hub::Count() const { int n=0; for(const Child& c:children) n+=c.on; return n; }
uint32_t Hub::Cookie(const Where& who,uint32_t nonce) const { return uint32_t(Stir(Stir(salt^(uint64_t(who.ip)<<16|who.port))^nonce)); }

// Whoever is not in yet may ask a few times a second.
bool Hub::Patient(uint32_t ip,double now)
{
    Knock* mine=&doors[0];
    for(Knock& k:doors) { if(k.ip==ip) { mine=&k; break; } if(k.at<mine->at) mine=&k; }
    if(mine->ip!=ip) *mine={ip,12.,now};
    mine->left=std::min(12.,mine->left+(now-mine->at)*8.); mine->at=now;
    if(mine->left<1.) return false;
    mine->left-=1.;
    return true;
}

void Hub::Hear(const Where& from,const uint8_t* data,int size,double now)
{
    if(born<0.) { born=last=now; }
    if(homeOnly && !HomeNetwork(from.ip)) return;
    if(size>Room || !Whole(data,size)) return;
    Reader in(data,size);
    if(in.Two()!=Magic) return;
    const uint32_t version=in.Two();
    const uint32_t kind=in.Byte();
    if(kind==uint32_t(Post1::Hello)) {
        // Whatever its version is: it is told which one this is.
        if(size<HelloSize-4 || !Patient(from.ip,now)) return;
        Answer(from,in.Four());
        return;
    }
    if(version!=Version) return;
    if(kind==uint32_t(Post1::Knocks)) { if(Patient(from.ip,now)) Join(from,in,now); return; }
    if(kind!=uint32_t(Post1::Play) && kind!=uint32_t(Post1::Bye) && kind!=uint32_t(Post1::Live)) return;
    const uint32_t token=in.Four();
    int slot=-1;
    for(int i=0;i<Most;i++) if(children[size_t(i)].on && children[size_t(i)].at==from && children[size_t(i)].token==token) slot=i;
    if(slot<0) {
        // He thinks he is in, but this server was started again: he may come in anew.
        if(!in.ok || kind!=uint32_t(Post1::Play) || !Patient(from.ip,now)) return;
        uint8_t box[16]; Pen pen(box,12); Begin(pen,Post1::Stranger); pen.Four(token);
        Seal(pen); if(send) send(from,box,pen.used);
        return;
    }
    Child& c=children[size_t(slot)];
    if(kind==uint32_t(Post1::Bye)) { Leave(slot,"went home"); return; }
    if(kind==uint32_t(Post1::Live)) { Shows(slot,in,now); return; }
    c.packets=std::min(240.,c.packets+(now-c.filled)*120.); c.words=std::min(400.,c.words+(now-c.filled)*80.); c.filled=now;
    if(c.packets<1.) return;
    c.packets-=1.;
    const uint32_t echo=in.Four();
    const uint16_t had=uint16_t(in.Two());
    const bool tells=in.Byte()&1u;
    State s;
    if(tells && !Read(in,s)) return;
    if(!in.ok) return;
    // The events are looked at as a whole first: a packet that is spoilt halfway does nothing.
    { Reader look=in; Inbox none; none.next=uint16_t(c.in.next+20000u); if(!none.Read(look,[](const Event&) {}) || look.Left()) return; }
    c.heard=now; c.echo=echo; c.echoAt=now; c.echoes=true;
    c.out.Arrived(had);
    if(tells) {
        const uint32_t clock=Clock(now);
        if(After(s.at,clock)>100 || After(s.at,clock)<-1500) s.at=clock;
        if(!c.known || After(s.at,c.state.at)>0) {
            if(s.mode==Mode::Guest && (c.host!=int(s.host) || c.seat!=int(s.seat))) s.mode=Mode::Foot;
            c.state=s; c.known=true;
            for(int i=0;i<Most;i++) if(i!=slot) children[size_t(i)].fresh|=uint8_t(1u<<slot);
        }
    }
    if(c.words>=1.) c.in.Read(in,[&](const Event& e) { c.words-=1.; if(c.on) Took(slot,e,now); });
}

// Something of somebody's making that moves. It goes straight on to the others: a moment later it is worth nothing any more.
void Hub::Shows(int slot,Reader& in,double now)
{
    Child& c=children[size_t(slot)];
    c.sights=std::min(180.,c.sights+(now-c.looked)*120.); c.looked=now;
    const uint32_t topic=in.Byte(),at=in.Four(); const int n=in.Left();
    if(!in.ok || !topic || topic>=uint32_t(Topics) || n>Longest || c.sights<1.) return;
    c.sights-=1.;
    const uint32_t clock=Clock(now); const uint32_t when=After(at,clock)>100 || After(at,clock)<-1500?clock:at;
    for(int i=0;i<Most;i++) if(const Child& o=children[size_t(i)]; o.on && i!=slot) {
        uint8_t box[Room]; Pen pen(box,Room-4); Begin(pen,Post1::Live); pen.Four(o.token); pen.Byte(uint32_t(slot)); pen.Byte(topic); pen.Four(when);
        for(int k=0;k<n;k++) pen.Byte(in.at[in.used+k]);
        Seal(pen); if(send && pen.ok) send(o.at,box,pen.used);
    }
}

void Hub::Answer(const Where& to,uint32_t nonce)
{
    uint8_t box[HelloSize]; Pen pen(box,HelloSize-4);
    Begin(pen,Post1::Here); pen.Four(nonce); pen.Four(Cookie(to,nonce)); pen.Four(Count()?stamp:0u);
    uint32_t mask=0; for(int i=0;i<Most;i++) if(children[size_t(i)].on) mask|=1u<<i;
    pen.Byte(mask);
    for(const Child& c:children) if(c.on) samen::Write(pen,c.face);
    Seal(pen); if(send && pen.ok) send(to,box,pen.used);
}
void Hub::Refuse(const Where& to,uint32_t nonce,int why)
{
    uint8_t box[16]; Pen pen(box,12); Begin(pen,Post1::No); pen.Four(nonce); pen.Byte(uint32_t(why));
    Seal(pen); if(send) send(to,box,pen.used);
}

void Hub::Join(const Where& from,Reader& in,double now)
{
    const uint32_t nonce=in.Four(),cookie=in.Four(),run=in.Four(),island=in.Four();
    Face face; samen::Read(in,face);
    Sky his; if(!samen::Read(in,his) || in.Left()) return;
    if(cookie!=Cookie(from,nonce)) return;
    if(!Count()) { stamp=island; born=now; meet=Meet(); referee=Referee(); sky=his; sky.turn=1; hold=165.; }          // an empty island: his day goes on
    if(island!=stamp) { Refuse(from,nonce,int(Link::Trouble::OtherIsland)); return; }
    int slot=-1; bool again=false;
    for(int i=0;i<Most;i++) if(children[size_t(i)].on && children[size_t(i)].token==(run|1u)) { slot=i; again=children[size_t(i)].nonce==nonce && children[size_t(i)].at==from; }
    if(slot<0) {
        // The same colour as last time, if nobody has it now.
        for(int i=0;i<Most && slot<0;i++) if(!children[size_t(i)].on && children[size_t(i)].token==(run|1u)) slot=i;
        for(int i=0;i<Most && slot<0;i++) if(!children[size_t(i)].on && !children[size_t(i)].token) slot=i;
        for(int i=0;i<Most && slot<0;i++) if(!children[size_t(i)].on) slot=i;
        if(slot<0) { Refuse(from,nonce,int(Link::Trouble::Full)); return; }
    } else if(!again) Leave(slot,"comes back");
    Child& c=children[size_t(slot)];
    if(!again) {
        c=Child();
        c.on=true; c.at=from; c.token=run|1u; c.nonce=nonce; c.face=face; c.filled=now; c.packets=60.; c.words=300.;
        Event e; e.say=Say::Face; e.from=uint8_t(slot); e.face=face; Pass(e,slot);
        // Who is there already, what they have built and where they sit.
        for(int i=0;i<Most;i++) if(i!=slot && children[size_t(i)].on) {
            const Child& o=children[size_t(i)];
            Event f; f.say=Say::Face; f.from=uint8_t(i); f.face=o.face; c.out.Put(f,4000);
            for(const Event& p:o.pieces) c.out.Put(p,4000);
            if(o.host>=0) { Event s; s.say=Say::Seat; s.from=uint8_t(i); s.m=uint8_t(o.host); s.k=uint8_t(o.seat); c.out.Put(s,4000); }
            if(o.known) c.fresh|=uint8_t(1u<<i);
        }
        if(tell) { char line[80]; std::snprintf(line,sizeof line,"child %d came in, %d now",slot+1,Count()); tell(line); }
    }
    c.heard=now;
    uint8_t box[32]; Pen pen(box,28);
    Begin(pen,Post1::Welcome); pen.Four(nonce); pen.Four(c.token); pen.Byte(uint32_t(slot)); pen.Four(Clock(now));
    Seal(pen); if(send) send(from,box,pen.used);
}

void Hub::Pass(const Event& e,int but)
{
    for(int i=0;i<Most;i++) {
        Child& c=children[size_t(i)];
        if(!c.on || i==but || (e.to!=Everybody && int(e.to)!=i)) continue;
        c.out.Put(e,4000);
    }
}

void Hub::Free(int slot)
{
    for(int i=0;i<Most;i++) {
        Child& c=children[size_t(i)];
        if(!c.on || c.host<0 || (i!=slot && c.host!=slot)) continue;
        c.host=-1; c.seat=0;
        Event e; e.say=Say::Alight; e.from=uint8_t(i); Pass(e,-1);
    }
}

void Hub::Leave(int slot,const char* why)
{
    Child& c=children[size_t(slot)];
    if(!c.on) return;
    Free(slot);
    const uint32_t token=c.token;
    c=Child(); c.token=token;                      // remembered for his colour
    for(Child& o:children) o.fresh&=uint8_t(~(1u<<slot));
    Event e; e.say=Say::Gone; e.from=uint8_t(slot); Pass(e,slot);
    if(meet.id) {
        // His place on the grid stays empty; without anybody there is no race.
        meet.in&=uint8_t(~(1u<<slot)); home&=uint8_t(~(1u<<slot));
        if(!meet.in) meet.id=0;
    }
    referee.Gone(slot,Clock(last));
    if(tell) { char line[80]; std::snprintf(line,sizeof line,"child %d %s, %d left",slot+1,why,Count()); tell(line); }
}

void Hub::Took(int slot,Event e,double now)
{
    Child& c=children[size_t(slot)];
    e.from=uint8_t(slot);
    if(Private(e.say) && (e.to>=Most || int(e.to)==slot || !children[size_t(e.to)].on)) return;
    switch(e.say) {
    case Say::Face: c.face=e.face; e.to=Everybody; Pass(e,slot); break;
    case Say::Fire: case Say::Toot: case Say::Five: case Say::Throw: case Say::Knock: case Say::Fetch: case Say::Answer:
    case Say::Touch: case Say::Tale: case Say::Alarm: case Say::Crew: case Say::Show: case Say::Deed: case Say::Word: Pass(e,slot); break;
    case Say::Duo:                                 // with one, but everybody sees it: with whom goes along in the upper half of m
        if(e.to>=Most || int(e.to)==slot || !children[size_t(e.to)].on) return;
        e.m=uint8_t((e.m&15u)|uint32_t(e.to)<<4); e.to=Everybody; Pass(e,slot); break;
    case Say::Play: referee.Ask(slot,e.k,e.m,e.x,e.y,e.z,Clock(now),Here()); break;
    case Say::Yes: referee.Says(slot,e.k,e.m!=0,Clock(now),Here()); break;
    case Say::Point: referee.Point(slot,e.k,e.m,int(std::min(e.n,255u)),Clock(now)); break;
    case Say::Board: {
        // The first free place beside him. Whoever sits with somebody else has no places of his own.
        const int host=int(e.to);
        bool taken[MostSeats+1]={};
        for(const Child& o:children) if(o.on && o.host==host) taken[o.seat]=true;
        int seat=0;
        if(children[size_t(host)].host<0 && c.host<0) for(int i=1;i<=std::min<int>(e.k,MostSeats) && !seat;i++) if(!taken[i]) seat=i;
        for(const Child& o:children) if(o.on && o.host==slot) seat=0;          // he has guests himself
        Event s; s.say=Say::Seat; s.from=uint8_t(slot); s.m=uint8_t(host); s.k=uint8_t(seat);
        if(seat) { c.host=host; c.seat=seat; } else s.to=uint8_t(slot);
        Pass(s,-1);
        break; }
    case Say::Alight: Free(slot); break;
    case Say::Swap: {
        // Whoever drives gives the wheel to somebody who sits with him, and gets his place. The others stay where they are.
        Child& g=children[size_t(e.to)];
        if(c.host>=0 || g.host!=slot) break;
        const int place=g.seat; g.host=-1; g.seat=0;
        for(Child& o:children) if(o.on && o.host==slot) o.host=e.to;
        c.host=e.to; c.seat=place; e.m=uint8_t(place); e.k=e.to; e.to=Everybody;
        Pass(e,-1);
        break; }
    case Say::Race: {
        if(meet.id && After(meet.green,Clock(now))>-600000 && (meet.in&~home&~(1u<<slot))) {
            // There is one already. When two ask for the same one at the same moment, the second one says yes.
            if(After(meet.green,Clock(now))>0 && meet.arena==std::min<int>(e.k,15) && !(meet.in>>slot&1u)) { e.say=Say::In; e.k=meet.id; Took(slot,e,now); }
            break;
        }
        const uint8_t id=uint8_t(meet.id%250u+1u);
        meet=Meet(); home=0; meet.id=id; meet.arena=uint8_t(std::min<int>(e.k,15)); meet.laps=uint8_t(std::clamp<int>(e.m,1,9));
        meet.in=meet.said=uint8_t(1u<<slot); meet.order[0]=uint8_t(slot); meet.count=1;
        meet.green=Clock(now)+22000u;
        break; }
    case Say::In: case Say::Out:
        if(e.k!=meet.id || !meet.id || After(meet.green,Clock(now))<0) { if(e.k==meet.id && e.say==Say::Out) { meet.in&=uint8_t(~(1u<<slot)); if(!meet.in) meet.id=0; } break; }
        meet.said|=uint8_t(1u<<slot);
        if(e.say==Say::In && !(meet.in>>slot&1u) && meet.count<Most) { meet.in|=uint8_t(1u<<slot); meet.order[size_t(meet.count++)]=uint8_t(slot); }
        if(e.say==Say::In) meet.green=std::max(meet.green,Clock(now)+7500u);      // the last one also sees all the lamps
        if(e.say==Say::Out) { meet.in&=uint8_t(~(1u<<slot)); if(!meet.in) meet.id=0; }
        Starts(now);
        break;
    case Say::Done: if(e.k==meet.id) { home|=uint8_t(1u<<slot); Pass(e,slot); } break;
    case Say::Put: {
        e.to=Everybody;
        bool there=false;
        for(Event& p:c.pieces) if(p.n==e.n) { p=e; there=true; }
        if(!there) { if(c.pieces.size()>=size_t(MostPieces)) return; c.pieces.push_back(e); }
        Pass(e,slot);
        break; }
    case Say::Take: {
        const size_t was=c.pieces.size();
        std::erase_if(c.pieces,[&](const Event& p) { return p.n==e.n; });
        e.to=Everybody; if(c.pieces.size()!=was) Pass(e,slot);
        break; }
    case Say::Clear: c.pieces.clear(); e.to=Everybody; Pass(e,slot); break;
    case Say::Sky: sky.hour=std::fmod(e.a,24.); sky.climate=e.k; sky.winter=e.m!=0; sky.turn++; hold=150.+120.*Chance(); break;
    default: break;                                // what only the server says
    }
}

// Everybody has answered: then nobody waits any longer than the lamps take.
void Hub::Starts(double now)
{
    if(!meet.id) return;
    uint8_t all=0; for(int i=0;i<Most;i++) if(children[size_t(i)].on) all|=uint8_t(1u<<i);
    if((meet.said&all)==all && After(meet.green,Clock(now)+8200u)>0) meet.green=Clock(now)+8200u;
}

void Hub::Send(int slot,double now)
{
    Child& c=children[size_t(slot)];
    uint8_t box[Room]; Pen pen(box,Room-4);
    Begin(pen,Post1::World); pen.Four(c.token); pen.Four(Clock(now)); pen.Four(c.echo);
    pen.Two(uint32_t(std::clamp((now-c.echoAt)*10000.,0.,65535.))); pen.Two(c.in.next);
    uint32_t mask=0; for(int i=0;i<Most;i++) if(children[size_t(i)].on) mask|=1u<<i;
    pen.Byte(mask);
    samen::Write(pen,sky);
    pen.Byte(meet.id);
    if(meet.id) {
        pen.Byte(meet.arena); pen.Byte(meet.laps); pen.Four(meet.green); pen.Byte(meet.in); pen.Byte(meet.said); pen.Byte(uint32_t(meet.count));
        for(int i=0;i<Most;i+=2) pen.Byte(uint32_t(meet.order[size_t(i)])|uint32_t(meet.order[size_t(i+1)])<<4);
    }
    samen::Write(pen,referee.round);
    const int where=pen.used; pen.Byte(0u);
    int count=0;
    for(int i=0;i<Most;i++) if(i!=slot && c.fresh>>i&1u && children[size_t(i)].on && children[size_t(i)].known) {
        const int was=pen.used;
        pen.Byte(uint32_t(i)); samen::Write(pen,children[size_t(i)].state);
        if(!pen.ok || pen.used>Room-64) { pen.used=was; pen.ok=true; break; }
        c.fresh&=uint8_t(~(1u<<i)); count++;
    }
    box[where]=uint8_t(count);
    c.out.Write(pen,now,.08,pen.room-pen.used-3);
    Seal(pen); if(send && pen.ok) send(c.at,box,pen.used);
}

void Hub::Tick(double now)
{
    if(born<0.) born=last=now;
    const double dt=std::clamp(now-last,0.,.5); last=now;
    if(!Count()) return;
    sky.hour+=Pace(sky.hour)*dt; if(sky.hour>=24.) sky.hour-=24.;
    hold-=dt;
    if(hold<=0.) {
        // The same odds as in Game::Skies.
        const double pick=Chance(); const int was=sky.climate; int next;
        enum { Sunny, Cloudy, Rain, Storm, Mist, Snow };
        if(sky.winter) next=was==Snow?(pick<.62?Sunny:Cloudy):pick<.72?Snow:was==Sunny?Cloudy:Sunny;
        else if(was==Rain || was==Storm) next=pick<.7?Sunny:Cloudy;
        else if(was==Snow || was==Mist) next=Sunny;
        else if(sky.hour>4.6 && sky.hour<7.6 && pick<.45) next=Mist;
        else if(was==Sunny) next=pick<.5?Cloudy:pick<.86?Rain:Storm;
        else next=pick<.4?Sunny:pick<.78?Rain:Storm;
        sky.climate=uint8_t(next);
        hold=next==Sunny?150.+110.*Chance():next==Mist?55.+35.*Chance():70.+70.*Chance();
    }
    for(int i=0;i<Most;i++) {
        Child& c=children[size_t(i)];
        if(!c.on) continue;
        if(now-c.heard>Silent) { Leave(i,"is out of reach"); continue; }
        if(now<c.next) continue;
        const bool talks=c.fresh || c.out.Size();
        if(!talks && now<c.next+.04) continue;
        c.next=now+1./60.-.002;
        Send(i,now);
    }
    if(meet.id && After(Clock(now),meet.green)>900000) meet.id=0;
    referee.Tick(Clock(now),Here());
}

// ---------------------------------------------------------------- the end of the line in the game
Link::Link(uint32_t luck) : dice(luck?luck:1u) { nonce=Luck(); cookie=0; token=Luck()|1u; }
uint32_t Link::Luck() { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; return dice*2654435769u; }

void Link::Join(const Sky& mine) { wants=true; his=mine; asked=tried=-9.; }

void Link::Leave()
{
    wants=false;
    if(is==Is::In) for(int i=0;i<3;i++) { uint8_t box[16]; Pen pen(box,12); Begin(pen,Post1::Bye); pen.Four(token); Seal(pen); if(send) send(server,box,pen.used); }
    is=Is::Alone; slot=-1; meet=Meet(); round=Round(); news.clear(); nonce=Luck(); found.here=false; asked=-9.; sights.clear(); fresh=0;
    for(Friend& f:friends) f=Friend();
}

void Link::Drift(double now)
{
    is=Is::Asking; slot=-1; nonce=Luck(); found.here=false; asked=-9.; tried=now; meet=Meet(); round=Round(); news.clear(); sights.clear(); fresh=0; timed=false;
    for(Friend& f:friends) f=Friend();
}

bool Link::Tell(const Event& e) { return In() && out.Put(e,900); }

void Link::Hear(const Where& from,const uint8_t* data,int size,double now)
{
    if(size>Room || !HomeNetwork(from.ip)) return;
    if(!Whole(data,size)) { dropped++; return; }
    Reader r(data,size);
    if(r.Two()!=Magic) return;
    const uint32_t version=r.Two(),kind=r.Byte();
    if(kind==uint32_t(Post1::Here)) {
        if(r.Four()!=nonce || !r.ok) return;
        if(is==Is::In) return;
        if(found.here && !(found.at==from) && found.fits && now-found.heard<4.) return;         // the first one that answers and fits
        Found f; f.here=true; f.at=from; f.heard=now;
        if(version!=Version) { f.trouble=version<Version?Trouble::OldServer:Trouble::OldGame; found=f; return; }
        const uint32_t pass=r.Four(),island=r.Four();
        f.mask=uint8_t(r.Byte());
        for(int i=0;i<Most;i++) if(f.mask>>i&1u) samen::Read(r,f.faces[size_t(i)]);
        if(!r.ok || r.Left()) { dropped++; return; }
        f.fits=!island || island==stamp;
        if(!f.fits) f.trouble=Trouble::OtherIsland;
        else if(f.mask==255u) f.trouble=Trouble::Full;
        cookie=pass; found=f;
        return;
    }
    if(version!=Version) return;
    if(kind==uint32_t(Post1::No)) {
        if(is==Is::In || !(from==found.at) || r.Four()!=nonce || !r.ok) return;
        const uint32_t why=r.Byte(); if(!r.ok || why<1u || why>uint32_t(Trouble::OtherIsland)) return;
        found.trouble=Trouble(why); found.fits=false;
        return;
    }
    if(kind==uint32_t(Post1::Welcome)) {
        if(is==Is::In || !wants || !(from==found.at) || r.Four()!=nonce) return;
        const uint32_t pass=r.Four(),place=r.Byte(),clock=r.Four();
        if(!r.ok || place>=uint32_t(Most)) { dropped++; return; }
        token=pass; slot=int(place); server=from; is=Is::In; heard=now; next=now; visits++;
        out.Reset(); in=Inbox(); news.clear(); meet=Meet(); round=Round(); sky=Sky(); sky.hour=-1.;
        for(Friend& f:friends) f=Friend();
        offset=double(clock)-now*1000.; timed=false; best=1.e9; trip=0.;
        return;
    }
    if(is!=Is::In || !(from==server)) return;
    if(kind==uint32_t(Post1::Stranger)) { if(r.Four()==token && r.ok && wants) Drift(now); return; }
    if(kind==uint32_t(Post1::Live)) {
        if(r.Four()!=token) return;
        Sight s; s.from=int(r.Byte()); s.topic=int(r.Byte()); s.at=r.Four(); const int n=r.Left();
        if(!r.ok || s.from>=Most || s.from==slot || s.topic<1 || s.topic>=Topics || n>Longest) { dropped++; return; }
        s.text.assign(reinterpret_cast<const char*>(r.at+r.used),size_t(n)); if(sights.size()<400u) sights.push_back(std::move(s));
        return;
    }
    if(kind!=uint32_t(Post1::World) || r.Four()!=token) return;
    const uint32_t clock=r.Four(),echo=r.Four(),held=r.Two(); const uint16_t had=uint16_t(r.Two());
    const uint32_t mask=r.Byte();
    Sky heaven; Meet race; Round game;
    if(!samen::Read(r,heaven)) { dropped++; return; }
    race.id=uint8_t(r.Byte());
    if(race.id) {
        race.arena=uint8_t(r.Byte()); race.laps=uint8_t(r.Byte()); race.green=r.Four(); race.in=uint8_t(r.Byte()); race.said=uint8_t(r.Byte()); race.count=int(r.Byte());
        for(int i=0;i<Most;i+=2) { const uint32_t two=r.Byte(); race.order[size_t(i)]=uint8_t(two&15u); race.order[size_t(i+1)]=uint8_t(two>>4); }
        if(race.count>Most) { dropped++; return; }
        for(int i=0;i<race.count;i++) if(race.order[size_t(i)]>=Most) { dropped++; return; }
    }
    if(!samen::Read(r,game)) { dropped++; return; }
    // First everything is read, and only when all of it is sound does any of it count.
    const int count=int(r.Byte());
    if(count>Most) { dropped++; return; }
    std::array<std::pair<int,State>,Most> told;
    for(int i=0;i<count;i++) {
        const uint32_t who=r.Byte();
        if(who>=uint32_t(Most) || !samen::Read(r,told[size_t(i)].second)) { dropped++; return; }
        told[size_t(i)].first=int(who);
    }
    { Reader look=r; Inbox none; none.next=uint16_t(in.next+20000u); if(!none.Read(look,[](const Event&) {}) || look.Left()) { dropped++; return; } }
    heard=now;
    out.Arrived(had);
    // His clock against that of the server: the quickest packets know it best.
    const double ms=now*1000.;
    if(echo) {
        const double way=double(After(uint32_t(int64_t(ms)),echo))-held*.1;
        if(way>=-1. && way<4000.) {
            const double trek=std::max(0.,way);
            best=std::min(best+std::max(0.,now-bestAt)*1.5,trek); bestAt=now; trip=trip>0.?trip+(trek-trip)*.1:trek;
            if(trek<=best+3.) {
                const double want=double(clock)+.5*trek-ms;
                if(!timed || std::abs(want-offset)>300.) { offset=want; timed=true; } else offset+=(want-offset)*.08;
            }
        }
    }
    sky=heaven; meet=race; round=game;
    in.Read(r,[&](const Event& e) {
        if(e.say==Say::Face && e.from<Most) { Friend& f=friends[e.from]; if(!f.here) { f=Friend(); f.here=true; f.since=now; } f.face=e.face; }
        if(e.say==Say::Gone && e.from<Most) friends[e.from]=Friend();
        if(news.size()<4000u) news.push_back(e);
    });
    for(int i=0;i<count;i++) {
        const int who=told[size_t(i)].first;
        if(who==slot || !friends[size_t(who)].here || !(mask>>who&1u)) continue;
        friends[size_t(who)].track.Put(told[size_t(i)].second,Clock(now));
    }
}

void Link::Tick(double now,const State* mine)
{
    if(is==Is::In) {
        if(now-heard>Thin) { Drift(now); return; }
        if(now<next) return;
        next=std::max(next+Beat,now-.02);
        uint8_t box[Room]; Pen pen(box,Room-4);
        // Zero says: no clock. So it is never sent as one.
        const uint32_t ms=std::max(1u,uint32_t(int64_t(now*1000.)));
        Begin(pen,Post1::Play); pen.Four(token); pen.Four(ms); pen.Two(in.next); pen.Byte(mine && timed?1u:0u);
        if(mine && timed) {
            // On a whole millisecond of the server, and there where he was at that very moment.
            State s=*mine; const double clock=std::max(0.,Clock(now)); s.at=uint32_t(clock);
            const double back=(double(s.at)-clock)*.001;
            s.x+=s.vx*back; s.y+=s.vy*back; s.z+=s.vz*back;
            samen::Write(pen,s);
        }
        out.Write(pen,now,.08,std::min(700,pen.room-pen.used-3));
        Seal(pen); if(send && pen.ok) send(server,box,pen.used);
        // And what moves besides, each in a packet of its own.
        if(fresh && timed) for(int t=1;t<Topics;t++) if(fresh>>t&1u) {
            Pen live(box,Room-4); Begin(live,Post1::Live); live.Four(token); live.Byte(uint32_t(t)); live.Four(uint32_t(std::max(0.,Clock(now))));
            for(char b:shows[size_t(t)]) live.Byte(uint8_t(b));
            Seal(live); if(send && live.ok) send(server,box,live.used);
        }
        fresh=0;
        return;
    }
    if(wants) is=Is::Asking;
    if(found.here && now-found.heard>8.) found.here=false;
    // The question over the whole home network. Whoever is in a hurry asks every half second.
    const double every=wants?.6:seek;
    if(every>0. && now-asked>=every && !(wants && found.here && found.fits)) {
        asked=now;
        uint8_t box[HelloSize]={}; Pen pen(box,HelloSize-4); Begin(pen,Post1::Hello); pen.Four(nonce);
        pen.used=HelloSize-4; Seal(pen);
        if(send) { send({AllOfThem,Port},box,HelloSize); if(fixed.ip) send(fixed,box,HelloSize); }
    }
    if(wants && found.here && found.fits && now-tried>=.25) {
        if(now-found.heard>3.) { found.here=false; return; }        // it answered once, and does not let him in: ask again who is there
        tried=now;
        uint8_t box[80]; Pen pen(box,80); Begin(pen,Post1::Knocks); pen.Four(nonce); pen.Four(cookie); pen.Four(token); pen.Four(stamp);
        samen::Write(pen,face); samen::Write(pen,his);
        Seal(pen); if(send && pen.ok) send(found.at,box,pen.used);
    }
}
}
}
