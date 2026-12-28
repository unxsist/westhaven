// Playing together, without an engine and without a socket: the server and up to nine games in one program, over a line that is late,
// loses packets and spoils them. Joining, leaving, coming back, a server that is started again, another version, nonsense, races, seats,
// what they built, and above all: does a friend move as smoothly as he really does?
#include "IslandSim.h"
#include "IslandSamen.h"
#include "IslandSamenBoek.h"
#include "IslandRace.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <random>
#include <string>
using namespace island;
using namespace island::samen;

static int Bad=0;
static void Check(bool good,const char* what) { if(!good) { std::printf("FAILED: %s\n",what); Bad++; } }
#define SAY(...) std::printf(__VA_ARGS__)

// The home network: every packet arrives later, sometimes never, sometimes twice, sometimes spoilt.
struct Net
{
    struct Late { double at; Where from,to; std::vector<uint8_t> what; };
    std::vector<Late> line; std::mt19937 dice{7};
    double delay=.0005,jitter=.0,loss=0.,twice=0.,spoil=0.,again=0.; long bytes=0,packets=0;
    double Part() { return std::uniform_real_distribution<double>(0.,1.)(dice); }
    void Post(double now,const Where& from,const Where& to,const uint8_t* what,int size)
    {
        bytes+=size+28; packets++;
        for(int n=Part()<twice?2:1;n>0;n--) {
            if(Part()<loss) continue;
            std::vector<uint8_t> v(what,what+size);
            if(Part()<spoil) for(int k=1+int(Part()*4.);k>0;k--) { v[size_t(Part()*double(v.size()))]^=uint8_t(1u<<int(Part()*8.)); if(k==1 && Part()<again) { Pen seal(v.data(),int(v.size())-4); seal.used=seal.room; Seal(seal); } }
            line.push_back({now+delay+jitter*Part(),from,to,std::move(v)});
        }
    }
};
constexpr Where House{0xc0a80105u,Port};
struct World
{
    Net net; double now=10.; std::unique_ptr<Hub> hub=std::make_unique<Hub>(42u); bool up=true;
    struct Kid { std::unique_ptr<Link> link; Where at; std::function<void(double,State&)> does; bool on=true; double wrong=0.; };
    std::vector<Kid> kids;
    World() { Wire(); }
    void Wire() { hub->send=[this](const Where& to,const uint8_t* d,int n) { net.Post(now,House,to,d,n); }; }
    Kid& Add(uint32_t luck=0)
    {
        const size_t i=kids.size();
        kids.push_back({std::make_unique<Link>(luck?luck:uint32_t(1000+i*77)),Where{0xc0a80114u+uint32_t(i),uint16_t(50000+i)},{}});
        Kid& k=kids.back(); const Where me=k.at;
        k.link->stamp=77; k.link->face.outfit=uint8_t(i+1);
        k.link->send=[this,me](const Where& to,const uint8_t* d,int n) { if(to.ip==AllOfThem) { net.Post(now,me,House,d,n); return; } net.Post(now,me,to,d,n); };
        return k;
    }
    // Steps of four milliseconds, as the server takes them.
    void Run(double seconds,const std::function<void()>& each={})
    {
        for(const double until=now+seconds;now<until;) {
            now+=.004;
            for(size_t i=0;i<net.line.size();) if(net.line[i].at<=now) {
                const Net::Late l=std::move(net.line[i]); net.line[i]=std::move(net.line.back()); net.line.pop_back();
                if(l.to==House) { if(up) hub->Hear(l.from,l.what.data(),int(l.what.size()),now); }
                else for(Kid& k:kids) if(k.at==l.to && k.on) k.link->Hear(l.from,l.what.data(),int(l.what.size()),now);
            } else i++;
            if(up) hub->Tick(now);
            for(Kid& k:kids) if(k.on) {
                State s; const bool due=k.link->Due(now);
                if(due && k.does) k.does(now,s);
                k.link->Tick(now,due && k.does?&s:nullptr);
            }
            if(each) each();
        }
    }
};
static Turn About(double yaw,double pitch=0.,double roll=0.)
{
    const Turn z{0.,0.,std::sin(yaw*.5),std::cos(yaw*.5)},y{0.,std::sin(-pitch*.5),0.,std::cos(-pitch*.5)},x{std::sin(-roll*.5),0.,0.,std::cos(-roll*.5)};
    return Times(Times(z,y),x);
}
// A ride that a child could make: bends, gas and brakes, a hump. Position from the integral of speed, so that both belong together.
struct Trek { double x=0.,y=0.,z=3.,yaw=0.,v=0.,t=0.; double top=40.;
    void To(double until) { while(t<until) { const double h=std::min(.001,until-t); if(h<1.e-9) break;
        const double want=top*(.55+.45*std::sin(t*.37)); v+=std::clamp(want-v,-14.*h,9.*h); yaw+=h*.55*std::sin(t*.8)*std::min(1.,v/8.);
        x+=v*std::cos(yaw)*h; y+=v*std::sin(yaw)*h; z=3.+1.2*std::sin(x*.03); t+=h; } }
    void Tell(State& s) const { s.mode=Mode::Ride; s.model=5; s.paint=0x1e88ff; s.x=x; s.y=y; s.z=z; s.vx=v*std::cos(yaw); s.vy=v*std::sin(yaw); s.vz=1.2*.03*std::cos(x*.03)*s.vx; s.q=About(yaw); } };

static void Codec()
{
    std::mt19937 dice(3); std::uniform_real_distribution<double> u(-1.,1.);
    double far=0.,bent=0.; int most=0;
    for(int i=0;i<20000;i++) {
        State s; s.at=dice(); s.mode=Mode(dice()%3); s.deck=s.mode==Mode::Foot && dice()%4==0; s.jump=uint8_t(dice()%16); s.flags=uint16_t(dice()); s.x=u(dice)*8000.; s.y=u(dice)*8000.; s.z=u(dice)*4000.;
        s.vx=u(dice)*300.; s.vy=u(dice)*300.; s.vz=u(dice)*300.; s.q=Unit({u(dice),u(dice),u(dice),u(dice)}); s.model=uint8_t(dice()); s.paint=dice()&0xffffff;
        s.steer=u(dice); s.sits=uint8_t(dice()%8); s.wear=uint8_t(dice()%40); s.sx=u(dice)*8.; s.sy=u(dice)*3.; s.sz=u(dice)*4.; s.back=u(dice)*.6; s.gas=std::abs(u(dice)); s.revs=std::abs(u(dice)); s.clip=uint8_t(dice()%30); s.frame=std::abs(u(dice))*200.; s.host=uint8_t(dice()%8); s.seat=uint8_t(1+dice()%3);
        s.dog.on=dice()%2; s.dog.x=u(dice)*30.; s.things=int(dice()%3); for(int t=0;t<s.things;t++) { s.thing[t].id=uint16_t(dice()); s.thing[t].x=u(dice)*4000.; s.thing[t].q=s.q; }
        uint8_t box[256]; Pen pen(box,256); Write(pen,s); most=std::max(most,pen.used);
        Reader in(box,pen.used); State r; Check(Read(in,r) && !in.Left(),"a state can be read back");
        far=std::max({far,std::abs(r.x-s.x),std::abs(r.y-s.y),std::abs(r.z-s.z)});
        bent=std::max(bent,1.-std::abs(r.q.x*s.q.x+r.q.y*s.q.y+r.q.z*s.q.z+r.q.w*s.q.w));
        Check(r.mode==s.mode && r.deck==s.deck && r.jump==s.jump && r.flags==s.flags && r.clip==s.clip && r.things==s.things && std::abs(r.frame-s.frame)<.02,"and is the same");
        if(s.mode==Mode::Ride) Check(r.wear==std::min<int>(s.wear,31),"and his ride is as damaged as it was");
        if(s.mode==Mode::Ride) Check(r.sits==(s.sits&1?s.sits:0) && (!(s.sits&1) || (std::abs(r.sx-s.sx)<.011 && std::abs(r.sy-s.sy)<.011 && std::abs(r.sz-s.sz)<.011 && std::abs(r.back-s.back)<.03)),"and he sits where he sat");
        for(int cut=0;cut<pen.used;cut+=1+int(dice()%9)) { Reader half(box,cut); State h; Check(!Read(half,h),"half a state is no state"); }
    }
    Check(far<.0026,"places are exact to a few millimetres"); Check(bent<1.e-8,"and turns to a hundredth of a degree");
    const double nan=std::nan(""); State s; s.x=nan; s.vy=INFINITY; s.q={nan,0.,0.,0.}; s.frame=nan; s.gas=nan; s.gas=0.;
    s.mode=Mode::Ride; s.sits=1; s.sx=nan; s.back=INFINITY; uint8_t box[256]; Pen pen(box,256); Write(pen,s); Reader in(box,pen.used); State r; Check(Read(in,r) && std::isfinite(r.x+r.vy+r.q.w+r.frame+r.sx+r.back),"nonsense numbers do not travel");
    for(int k=0;k<int(Say::Count);k++) { Event e; e.say=Say(k); e.to=3; e.k=2; e.a=12.; if(e.say==Say::Word) e.text="drie"; Pen p(box,256); Write(p,e); Check(p.used==Length(e),"the length of an event is known"); Reader b(box,p.used); Event f; Check(Read(b,f) && f.say==e.say && !b.Left(),"an event can be read back"); }
    SAY("packets: a state takes at most %d bytes, off by %.1f mm\n",most,far*1000.);
}

static void Coming()
{
    World w;
    for(int i=0;i<8;i++) { auto& k=w.Add(); k.does=[i](double t,State& s) { s.x=i*3.+std::sin(t); s.vx=std::cos(t); }; }
    w.Run(1.); for(auto& k:w.kids) Check(!k.link->found.here && k.link->Company()==0,"nobody looks for a server by himself");
    w.kids[0].link->seek=1.; w.Run(1.5); Check(w.kids[0].link->found.here && w.kids[0].link->found.fits && !w.kids[0].link->found.mask,"the server is found, and nobody is there");
    Sky evening; evening.hour=19.; evening.climate=2; evening.winter=true;
    w.kids[0].link->Join(evening); w.Run(1.); Check(w.kids[0].link->In() && w.hub->Count()==1,"one press and he is in");
    Check(std::abs(w.kids[0].link->sky.hour-19.)<.2 && w.kids[0].link->sky.climate==2 && w.kids[0].link->sky.winter,"the first one brings his own evening along");
    w.kids[1].link->seek=1.; w.Run(1.5); Check(w.kids[1].link->found.mask==1 && w.kids[1].link->found.faces[0].outfit==1,"the button shows who is there");
    for(size_t i=1;i<8;i++) w.kids[i].link->Join(Sky());
    w.Run(1.5);
    for(auto& k:w.kids) { Check(k.link->In() && k.link->Company()==7,"eight children see each other"); Check(std::abs(k.link->sky.hour-w.hub->Heaven().hour)<.02,"at the same hour"); }
    for(int a=0;a<8;a++) for(int b=0;b<8;b++) if(a!=b) { const auto& f=w.kids[size_t(a)].link->friends[size_t(w.kids[size_t(b)].link->slot)]; Check(f.here && f.face.outfit==b+1 && f.track.Age(w.kids[size_t(a)].link->Clock(w.now))<150.,"everybody hears of everybody"); }
    // A ninth one is told that it is full.
    { auto& k=w.Add(); k.link->Join(Sky()); w.Run(1.5); Check(!k.link->In() && k.link->found.trouble==Link::Trouble::Full,"a ninth child hears that it is full"); w.kids[8].link->Leave(); }
    // One goes home, one pulls the cable, one comes back.
    const int old=w.kids[3].link->slot;
    w.kids[3].link->Leave(); w.Run(.5); Check(w.hub->Count()==7 && w.kids[0].link->Company()==6,"who leaves is gone at once"); Check(!w.kids[3].link->In() && !w.kids[3].link->Wants(),"and he plays on alone");
    w.kids[4].on=false; w.Run(3.); Check(w.hub->Count()==7,"a cable that is out for a moment is no goodbye"); w.Run(3.); Check(w.hub->Count()==6 && w.kids[0].link->Company()==5,"after a while he is gone");
    w.kids[4].on=true; w.Run(3.); Check(w.kids[4].link->In() && w.kids[0].link->Company()==6,"and comes back by himself");
    w.kids[3].link->Join(Sky()); w.Run(1.5); Check(w.kids[3].link->In() && w.kids[3].link->slot==old,"with the colour he had");
    // The server is started again.
    w.hub=std::make_unique<Hub>(99u); w.Wire(); w.Run(4.);
    for(size_t i=0;i<8;i++) Check(w.kids[i].link->In() && w.kids[i].link->Company()==7,"a server that starts again has everybody back by itself");
    w.up=false; w.Run(4.); for(size_t i=0;i<8;i++) Check(!w.kids[i].link->In() && w.kids[i].link->Company()==0 && w.kids[i].link->Wants(),"without a server everybody plays on alone");
    w.up=true; w.hub=std::make_unique<Hub>(5u); w.Wire(); w.Run(4.); for(size_t i=0;i<8;i++) Check(w.kids[i].link->In(),"until it is there again");
    SAY("coming and going: eight children, a ninth one, a cable, a server that stops\n");
}

static void Sum4(uint8_t* data,int size) { Pen pen(data,size-4); pen.used=size-4; Seal(pen); }
static void Others()
{
    // Another island, another version, an address outside the house.
    World w; auto& a=w.Add(); a.link->Join(Sky()); w.Run(1.); auto& b=w.Add(); b.link->stamp=78; b.link->Join(Sky()); w.Run(1.5);
    Check(w.kids[0].link->In() && !w.kids[1].link->In() && w.kids[1].link->found.trouble==Link::Trouble::OtherIsland,"another version of the game is told so, kindly");
    w.kids[0].link->Leave(); w.Run(1.5); Check(w.kids[1].link->In(),"and may come in when the island is empty");
    int answers=0; Hub hub(1u); hub.send=[&](const Where&,const uint8_t*,int) { answers++; };
    uint8_t ask[160]={0x57,0x48,9,0,1,1,2,3,4};
    Sum4(ask,160); hub.Hear({0x08080808u,1234},ask,160,1.); Check(!answers,"nobody outside the home network gets an answer");
    hub.Hear({0xc0a80107u,1234},ask,160,1.); Check(answers==1,"another version is told which one this is");
    { uint8_t few[60]={0x57,0x48,9,0,1,1,2,3,4}; Sum4(few,60); hub.Hear({0xc0a80107u,1234},few,60,1.); } Check(answers==1,"a short question gets no long answer");
    for(int i=0;i<1000;i++) hub.Hear({0xc0a80107u,1234},ask,160,1.+i*.0001);
    Check(answers<16,"and who keeps shouting is not heard");
    Link old(5u); uint8_t reply[40]={0x57,0x48,0,0,2}; uint32_t nonce=0; old.seek=1.; old.send=[&](const Where&,const uint8_t* d,int) { std::memcpy(&nonce,d+5,4); };
    old.Tick(1.,nullptr); std::memcpy(reply+5,&nonce,4); Sum4(reply,40); old.Hear(House,reply,40,1.1); Check(old.found.here && old.found.trouble==Link::Trouble::OldServer,"an older server is recognised");
    reply[2]=200; Sum4(reply,40); old.Hear(House,reply,40,1.2); Check(old.found.trouble==Link::Trouble::OldGame,"and an older game as well");
    for(uint32_t ip:{0x0a000001u,0xac100001u,0xac1fffffu,0xc0a80001u,0x7f000001u}) Check(HomeNetwork(ip),"private addresses");
    for(uint32_t ip:{0x08080808u,0xac200001u,0xc0a90001u,0x64400001u,0x0b000001u}) Check(!HomeNetwork(ip),"and the others");
}

// How he is shown, against how he really went. The second difference is what the eye calls a jerk.
static void Smooth(double delay,double jitter,double loss,double top,double allowed)
{
    World w; w.net.delay=delay; w.net.jitter=jitter; w.net.loss=loss;
    w.Add(); w.Add();
    auto car=std::make_shared<Trek>(); car->top=top; car->t=w.now;
    std::vector<std::array<double,5>> truth;                    // every millisecond: when, where, which way
    const auto real=[&](double t) { while(truth.empty() || truth.back()[0]<t) { const double n=truth.empty()?w.now:truth.back()[0]+.001; car->To(n); truth.push_back({n,car->x,car->y,car->z,car->yaw}); } };
    real(w.now+.001);
    w.kids[0].does=[&](double t,State& s) { real(t+.002); Trek then=*car; const auto& k=truth[size_t(std::clamp((t-truth[0][0])*1000.,0.,double(truth.size()-1)))]; then.x=k[1]; then.y=k[2]; then.z=k[3]; then.yaw=k[4]; then.Tell(s); };
    w.kids[1].does=[](double,State& s) { s.x=1.; };
    w.kids[0].link->Join(Sky()); w.kids[1].link->Join(Sky()); w.Run(4.);
    // Watched at an uneven sixty pictures a second.
    Link& eye=*w.kids[1].link; const int who=w.kids[0].link->slot;
    double next=w.now,last=0.; std::array<double,3> p1{},p2{}; int seen=0; double worst=0.,sum=0.,jerk=0.,jerks=0.,off=0.,wayoff=0.; double d1=0.; std::vector<double> all;
    std::mt19937 dice(5); std::uniform_real_distribution<double> u(-.0015,.0015);
    w.Run(40.,[&] {
        real(w.now+.002);
        if(w.now<next) return;
        const double dt=last>0.?w.now-last:1./60.; last=w.now; next+=1./60.+u(dice);
        State s; if(!eye.friends[size_t(who)].track.Step(eye.Clock(w.now),dt,s)) { Check(false,"he is there"); return; }
        // The nearest moment of the truth: how far is he from the road he really drove?
        const double behind=w.now-eye.friends[size_t(who)].track.Delay()*.001-delay*0.; double best=1.e9;
        for(double t=behind-.12;t<behind+.12;t+=.001) { const size_t i=size_t(std::clamp((t-truth[0][0])*1000.,0.,double(truth.size()-1))); best=std::min(best,std::hypot(truth[i][1]-s.x,truth[i][2]-s.y,truth[i][3]-s.z)); }
        off=std::max(off,best); wayoff+=best;
        const std::array<double,3> p{s.x,s.y,s.z};
        if(++seen>2) {
            const double v=std::hypot(p[0]-p1[0],p[1]-p1[1],p[2]-p1[2])/dt;
            const double change=std::hypot((p[0]-p1[0])/dt-(p1[0]-p2[0])/d1,(p[1]-p1[1])/dt-(p1[1]-p2[1])/d1); jerk=std::max(jerk,change); jerks+=change; all.push_back(change); worst=std::max(worst,v); sum+=v;
        }
        p2=p1; p1=p; d1=dt;
    });
    std::sort(all.begin(),all.end());
    const double p99=all[size_t(double(all.size())*.99)];
    SAY("delay %3.0f ms, jitter %2.0f, loss %2.0f%%, %2.0f m/s: shown %3.0f ms late; beside his road at most %.2f m, on average %.3f m; change of speed in one picture: mean %.2f, 99%% %.2f, worst %.2f m/s; top speed shown %.1f; guessed %d of %d\n",
        delay*1000.,jitter*1000.,loss*100.,top,eye.friends[size_t(who)].track.Delay(),off,wayoff/seen,jerks/seen,p99,jerk,worst,eye.friends[size_t(who)].track.Lost(),seen);
    Check(off<allowed,"he stays on the road that he drove"); Check(p99<1.6+top*.02,"and does not jerk"); Check(worst<top*1.25+1.,"and never shoots away");
}

static void News()
{
    World w; w.net.loss=.2; w.net.twice=.1; w.net.delay=.03; w.net.jitter=.03;
    for(int i=0;i<4;i++) { auto& k=w.Add(); k.does=[](double,State&) {}; k.link->Join(Sky()); }
    w.Run(4.); for(auto& k:w.kids) Check(k.link->In(),"also over a bad line everybody gets in");
    std::array<std::vector<uint32_t>,4> got; int told=0;
    const auto read=[&] { for(size_t i=0;i<4;i++) { for(const Event& e:w.kids[i].link->news) if(e.say==Say::Fire && e.from==w.kids[0].link->slot) got[i].push_back(e.n); w.kids[i].link->news.clear(); } };
    for(int i=0;i<300;i++) { Event e; e.say=Say::Fire; e.from=5; e.n=uint32_t(i); e.x=i; if(w.kids[0].link->Tell(e)) told++; w.Run(.05,read); }
    w.Run(6.,read);
    for(size_t i=1;i<4;i++) { bool right=got[i].size()==size_t(told); for(size_t k=0;k<got[i].size();k++) right&=got[i][k]==k; Check(right,"every rocket arrives once and in order"); }
    // Building: whoever comes later sees it too, and nobody can build without end.
    for(int i=0;i<300;i++) { Event e; e.say=Say::Put; e.n=uint32_t(i); e.k=3; e.x=i*2.; w.kids[1].link->Tell(e); w.Run(.01,read); }
    for(int i=0;i<10;i++) { Event e; e.say=Say::Take; e.n=uint32_t(i); w.kids[1].link->Tell(e); }
    w.Run(12.,read); Check(w.hub->Pieces(w.kids[1].link->slot)==size_t(MostPieces-10),"what is built stands on the server, up to its limit");
    auto& late=w.Add(); late.does=[](double,State&) {}; late.link->Join(Sky()); int puts=0; w.Run(8.,[&] { for(const Event& e:w.kids[4].link->news) puts+=e.say==Say::Put; w.kids[4].link->news.clear(); });
    Check(puts==MostPieces-10,"and whoever comes later gets all of it"); if(puts!=MostPieces-10) SAY("   he got %d\n",puts);
    SAY("news: %d rockets and %d pieces over a line that loses one packet in five\n",told,puts);
}

static void Together()
{
    World w; for(int i=0;i<5;i++) { auto& k=w.Add(); k.does=[](double,State&) {}; k.link->Join(Sky()); } w.Run(2.);
    const auto slot=[&](int i) { return uint8_t(w.kids[size_t(i)].link->slot); };
    std::array<std::array<int,Most>,5> seat{},host{}; for(auto& a:host) a.fill(-1);
    const auto read=[&] { for(size_t i=0;i<5;i++) { for(const Event& e:w.kids[i].link->news) { if(e.say==Say::Seat && e.k) { seat[i][e.from]=e.k; host[i][e.from]=e.m; } if(e.say==Say::Alight) { seat[i][e.from]=0; host[i][e.from]=-1; } if(e.say==Say::Swap) { for(int& h:host[i]) if(h==e.from) h=e.k; host[i][e.k]=-1; host[i][e.from]=e.k; seat[i][e.from]=e.m; seat[i][e.k]=0; } } w.kids[i].link->news.clear(); } };
    const auto tell=[&](int who,Say say,int to,int k) { Event e; e.say=say; e.to=uint8_t(to); e.k=uint8_t(k); w.kids[size_t(who)].link->Tell(e); w.Run(.3,read); };
    tell(1,Say::Board,slot(0),3); tell(2,Say::Board,slot(0),3); tell(3,Say::Board,slot(0),2);
    for(size_t i=0;i<5;i++) Check(seat[i][slot(1)]==1 && seat[i][slot(2)]==2 && seat[i][slot(3)]==0 && host[i][slot(1)]==slot(0),"passengers get a place each, and no more than there are");
    tell(0,Say::Board,slot(1),3); Check(seat[0][slot(0)]==0,"whoever has guests does not become one"); tell(4,Say::Board,slot(1),3); Check(seat[0][slot(4)]==0,"and a guest has no places");
    tell(0,Say::Swap,slot(1),0); Check(host[4][slot(0)]==slot(1) && host[4][slot(1)]==-1 && host[4][slot(2)]==slot(1),"the wheel goes to somebody who sits with him, and the others stay"); tell(1,Say::Swap,slot(0),0); Check(host[4][slot(1)]==slot(0) && host[4][slot(0)]==-1 && host[4][slot(2)]==slot(0),"and back"); tell(1,Say::Swap,slot(2),0); Check(host[4][slot(1)]==slot(0),"who does not drive gives nothing");
    tell(1,Say::Alight,Everybody,0); Check(host[4][slot(1)]==-1,"he gets out"); tell(3,Say::Board,slot(0),2); Check(seat[4][slot(3)]==1,"and another one gets his place");
    w.kids[0].link->Leave(); w.Run(.5,read); for(size_t i=1;i<5;i++) Check(host[i][slot(2)]==-1 && host[i][slot(3)]==-1,"when the driver goes home everybody stands on his feet again");
    w.kids[0].link->Join(Sky()); w.Run(1.5,read);
    // A race.
    tell(1,Say::Race,Everybody,0); const Meet& m=w.kids[3].link->meet; Check(m.id && m.count==1 && m.order[0]==slot(1),"everybody sees that a race is about to start");
    { Event e; e.say=Say::Race; e.k=2; e.m=3; w.kids[4].link->Tell(e); w.Run(.2,read); Check(m.arena==0 && m.count==1,"there is one race at a time"); }
    const uint32_t first=m.green; tell(2,Say::In,Everybody,m.id); tell(3,Say::In,Everybody,m.id); Check(m.count==3 && m.order[1]==slot(2) && m.order[2]==slot(3),"places on the grid in the order of coming");
    tell(0,Say::Out,Everybody,m.id); tell(4,Say::Out,Everybody,m.id); Check(m.green<first && double(m.green)-w.kids[3].link->Clock(w.now)>6500.,"when everybody has answered nobody waits longer, and there is time for all the lamps");
    for(auto& k:w.kids) { Check(k.link->meet.green==m.green,"the same green light for all"); Check(std::abs(k.link->Clock(w.now)-w.hub->Clock(w.now))<8.,"on the same clock"); }
    w.Run(10.,read); tell(4,Say::In,Everybody,m.id); Check(m.count==3,"nobody comes in when it has begun");
    w.kids[1].link->Leave(); w.kids[2].link->Leave(); w.kids[3].link->Leave(); w.Run(.5); Check(!w.hub->Race().id,"without racers there is no race");
    // One presses the button of the weather.
    { Event e; e.say=Say::Sky; e.k=5; e.a=21.5; e.m=1; const uint8_t turn=w.kids[4].link->sky.turn; w.kids[0].link->Tell(e); w.Run(.4); Check(w.kids[4].link->sky.climate==5 && w.kids[4].link->sky.turn!=turn && std::abs(w.kids[4].link->sky.hour-21.5)<.1 && w.kids[4].link->sky.winter,"and everybody has the same evening in the snow"); }
    // The hour of the server runs as in the game.
    Game g; g.weather.hour=6.; g.weather.hold=1.e9; double h=6.,most=0.; Control c; for(int i=0;i<900*30;i++) { g.Step(c,1./30.); h+=Pace(h)/30.; if(h>=24.) h-=24.; most=std::max(most,std::abs(std::remainder(h-g.weather.hour,24.))); }
    Check(most<.05,"the clock of the server runs as that of the game"); SAY("together: seats, a race, the weather; the clock differs %.3f hours after a whole day\n",most);
}

static void Again(std::vector<uint8_t>& v) { Pen seal(v.data(),int(v.size())-4); seal.used=seal.room; Seal(seal); }
static void Nonsense(int rounds,bool sealed)
{
    // Spoilt packets both ways, and packets of pure chance. Nothing may break, nobody may be thrown out by it, and nothing strange may come through.
    World w; w.net.spoil=.3; w.net.loss=.02; w.net.again=sealed?1.:0.;
    for(int i=0;i<6;i++) { auto& k=w.Add(); k.does=[i](double t,State& s) { s.mode=Mode(i%2); s.x=i*3.+std::sin(t); s.dog.on=i&1; s.things=i%3; }; k.link->Join(Sky()); }
    const char* luck=std::getenv("LUCK"); std::mt19937 dice(luck?unsigned(std::atoi(luck)):11u); int wild=0; if(luck) w.net.dice.seed(unsigned(std::atoi(luck))+100u);
    w.Run(4.);
    w.Run(rounds*.1,[&] {
        for(int n=0;n<3;n++) {
            std::vector<uint8_t> v(dice()%400u); for(uint8_t& b:v) b=uint8_t(dice());
            // Some of what is spoilt or made up is sealed as if it were whole: what is behind the seal has to stand it as well.
            if(v.size()>5 && dice()%4u) { v[0]=0x57; v[1]=0x48; v[2]=uint8_t(Version); v[3]=uint8_t(Version>>8); v[4]=uint8_t(1u+dice()%9u); }
            if(v.size()>13 && dice()%8u) Again(v);
            auto& k=w.kids[dice()%w.kids.size()];
            w.hub->Hear(k.at,v.data(),int(v.size()),w.now); k.link->Hear(House,v.data(),int(v.size()),w.now);
        }
        if(dice()%8u==0) { Event e; e.say=Say(dice()%unsigned(Say::Count)); e.k=uint8_t(dice()); e.m=uint8_t(dice()); e.n=dice(); e.to=uint8_t(dice()%9u==8u?255u:dice()%8u); e.a=double(dice()%2400u)*.01; w.kids[dice()%6u].link->Tell(e); }
        for(auto& k:w.kids) {
            k.link->news.clear();
            for(auto& f:k.link->friends) { State s; if(f.here && f.track.Step(k.link->Clock(w.now),.004,s) && !std::isfinite(s.x+s.y+s.z+s.q.w+s.vx)) wild++; }
        }
    });
    Check(!wild,"nothing that is not a number is ever shown");
    w.net.spoil=0.;
    if(sealed) {
        // With a seal that says that all is well, anything may have been believed. Whoever then goes out and in again plays on.
        for(auto& k:w.kids) k.link->Leave();
        w.Run(9.); for(auto& k:w.kids) k.link->Join(Sky());
    }
    w.Run(8.); int in=0; for(auto& k:w.kids) { in+=k.link->In(); if(!k.link->In()) SAY("child %d is out: state %d, wants %d, last heard %.1f s ago\n",int(&k-&w.kids[0]),int(k.link->is),int(k.link->Wants()),k.link->Quiet(w.now)); } Check(in==6 && w.hub->Count()==6,"after all that everybody is in and well");
    // One PC gone mad does not keep the others from playing.
    int before=0; for(auto& k:w.kids) before+=k.link->Company();
    for(int i=0;i<20000;i++) { uint8_t junk[64]; for(uint8_t& b:junk) b=uint8_t(dice()); junk[0]=0x57; junk[1]=0x48; junk[2]=uint8_t(Version); junk[3]=uint8_t(Version>>8); junk[4]=uint8_t(1+dice()%8u); { Pen seal(junk,60); seal.used=60; Seal(seal); } w.hub->Hear(w.kids[2].at,junk,64,w.now); }
    w.Run(1.); int after=0; for(auto& k:w.kids) after+=k.link->Company(); Check(before==after && after==30,"a flood does nothing to the others");
    SAY("nonsense: %d dropped by one game, and everybody plays on\n",w.kids[0].link->dropped);
}

// Without words: everything. With them: only those parts, so that they can run side by side (codec coming others smooth0 .. smooth5 news together nonsense load).
// Two of them, each with his own island: how they bump, make way, get in with each other and out again. The other is seen .1 s late.
struct Pair
{
    struct Side { Game g; Control c; std::vector<Company::Friend> past; } side[2];
    double t=0.; int late=12;
    static Company::Friend Tell(const Game& g)
    {
        Company::Friend f; const Pose& p=g.Player(); f.here=true; f.rides=g.active!=Foot; f.guest=g.company.Busy(); f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw;
        const double way=p.yaw-(f.rides?g.motion.slip:0.); f.vx=p.speed*std::cos(way)+g.crash.kickX; f.vy=p.speed*std::sin(way)+g.crash.kickY; f.vz=p.vz; f.aloft=g.airborne || g.Aloft(); f.swims=g.Swimming();
        if(f.rides) { f.model=g.model[g.active]; f.length=g.Ride().length; f.width=g.Ride().width; f.high=std::clamp(f.length*.34,1.2,4.); }
        return f;
    }
    void Step()
    {
        for(auto& s:side) s.past.push_back(Tell(s.g));
        for(int i=0;i<2;i++) {
            const auto& o=side[1-i]; Company::Friend f=o.past[size_t(std::max(0,int(o.past.size())-1-late))]; auto& mine=side[i].g.company.all[size_t(1-i)];
            f.solid=mine.solid; f.held=mine.held; f.free=mine.free; f.guests=o.past.back().guest?0:(side[i].g.company.Busy()?1:0); mine=f;
            side[i].g.Step(side[i].c,1./120.); side[i].c.use=side[i].c.jump=false;
        }
        t+=1./120.;
    }
    void Seat(int i,const char* id,double x,double y,double yaw,double speed) { Game& g=side[i].g; g.model[Garage]=FindModel(id); g.SetActiveForTest(Garage); g.Teleport(x,y,yaw); g.fleet[Garage].speed=speed; }
    double Apart() { const Pose &a=side[0].g.Player(),&b=side[1].g.Player(); return std::hypot(a.x-b.x,a.y-b.y); }
};
// A stretch of road that is straight for a while.
static double side_y() { return at::VY(-3.5); }                 // on the runway, wide and level
constexpr double Pi=3.14159265358979;
static void Friends()
{
    // Head on, on a road: a bump, nobody flies, and they are past each other soon after.
    {
        Pair p; const double y=side_y(); p.Seat(0,"Sport",at::VX(560.),y,0.,24.); p.Seat(1,"Schoolbus",at::VX(640.),y,Pi,16.);
        double least=99.,worst=0.,lift=0.,past=0.; Pose was[2]={p.side[0].g.Player(),p.side[1].g.Player()};
        for(int n=0;n<120*8;n++) {
            for(auto& s:p.side) s.c.go=.8;
            p.Step(); least=std::min(least,p.Apart());
            for(int i=0;i<2;i++) { const Pose& now=p.side[i].g.Player(); worst=std::max(worst,std::hypot(now.x-was[i].x,now.y-was[i].y)*120.); lift=std::max(lift,std::abs(now.z-was[i].z)*120.); was[i]=now; }
            if(!past && p.side[0].g.Player().x>p.side[1].g.Player().x+8.) past=p.t;
        }
        Check(p.side[0].g.company.knocks>0,"two cars that meet bump"); Check(worst<60.,"and nobody shoots away"); Check(past>0. && past<6.,"after a moment they are past each other");
        Check(p.side[0].g.crash.condition[Garage]>=.999 && p.side[1].g.crash.condition[Garage]>=.999,"nothing breaks");
        SAY("head on: fastest %.1f m/s, past each other after %.1f s, %d bumps\n",worst,past,p.side[0].g.company.knocks);
    }
    // On the great bridge a child cannot be pushed off, whatever the other does.
    {
        Pair p; const double x=.5*(EastBridgeStart+EastBridgeEnd); double lowest=1.e9;
        p.side[0].g.Teleport(x,0.,0.); p.Seat(1,"Schoolbus",x,-9.,Pi*.5,0.); p.side[1].g.fleet[Garage].z=p.side[0].g.Player().z;
        const double deck=p.side[0].g.Player().z;
        for(int n=0;n<120*12;n++) { const double a=p.t*.9; p.side[1].c.go=1.; p.side[1].c.steer=std::sin(a); p.Step(); lowest=std::min(lowest,p.side[0].g.fleet[Foot].z); }
        Check(deck<8. || lowest>deck-1.5,"nobody is pushed off a bridge"); SAY("on the bridge at %.1f m: lowest %.1f m, %d times aside\n",deck,lowest,p.side[0].g.company.leaps);
    }
    // Changing places at speed: the one who gives sits beside, the ride goes on without a jerk, and it goes back the same way.
    {
        Pair p; const double y=side_y(); p.Seat(0,"Sport",at::VX(560.),y,0.,20.); p.side[1].g.SetActiveForTest(Foot); p.side[1].g.company.all[0].here=true; p.side[1].g.company.Sit(p.side[1].g,0,1);
        for(int n=0;n<240;n++) { p.side[0].c.go=.6; p.Step(); }
        Check(p.side[1].g.company.Busy(),"he rides along");
        for(int turn=0;turn<4;turn++) {
            const int from=turn%2,to=1-from; auto &a=p.side[from].g,&b=p.side[to].g; const Pose at=a.Player(); const int what=a.model[a.active];
            a.company.Give(a,to,1); b.company.Take(b,what,0x123456u,at,false);
            Check(b.active==Garage && std::abs(b.Player().speed-at.speed)<.01 && std::hypot(b.Player().x-at.x,b.Player().y-at.y)<.01 && a.active==Foot && a.company.host==to,"the other one drives now, just as fast");
            double worst=0.; Pose was=b.Player(); for(int n=0;n<300;n++) { p.side[to].c=Control(); p.side[to].c.go=.6; p.side[from].c=Control(); p.Step(); const Pose& now=b.Player(); worst=std::max(worst,std::abs(std::hypot(now.x-was.x,now.y-was.y)*120.-now.speed)); was=now; }
            Check(worst<3. && a.company.Busy() && std::hypot(a.fleet[Foot].x-b.Player().x,a.fleet[Foot].y-b.Player().y)<6.,"and they stay together");
        }
        SAY("changed places four times at %.0f m/s\n",p.side[0].g.active==Garage?p.side[0].g.Player().speed:p.side[1].g.Player().speed);
    }
    // Standing in somebody's way for ever does not work: on foot in front of a car, and two on foot.
    {
        Pair p; const double y=side_y(); p.side[0].g.Teleport(at::VX(600.),y,0.); p.Seat(1,"Sport",at::VX(580.),y,0.,8.); double past=0.;
        for(int n=0;n<120*7;n++) { p.side[1].c.go=.5; p.Step(); if(!past && p.side[1].g.Player().x>p.side[0].g.Player().x+4.) past=p.t; }
        Check(past>0. && past<5.,"a child that stands in the road is passed"); Check(p.side[0].g.company.leaps>0,"and he jumps aside");
        Pair q; double x=at::VX(600.); do { x-=8.; q.side[0].g.Teleport(x,y,0.); } while(x>at::VX(480.) && q.side[0].g.Nearby()!=Foot); /* not beside a plane: there the button is for that */ q.side[1].g.Teleport(x+4.,y,Pi); double walked=0.; int hands=0;
        for(int n=0;n<120*5;n++) { q.side[1].c.go=1.; q.side[1].c.viewYaw=Pi; q.Step(); hands+=q.side[0].g.company.hand==1; if(!walked && q.side[1].g.Player().x<x-2.) walked=q.t; }
        Check(walked>0. && walked<4.5,"a walker walks past a friend who stands still"); Check(hands>20,"and close by they can clap hands");
    }
    // Along in a friend's car, while he drives, and out again: beside it, on the ground. Out of a helicopter there is a parachute.
    {
        Pair p; const double y=side_y(); p.side[0].g.Teleport(at::VX(601.),y+3.,0.); p.Seat(1,"Sport",at::VX(600.),y,0.,0.); Game& me=p.side[0].g; Company& c=me.company;
        for(int n=0;n<40;n++) p.Step();
        Check(c.lift==1,"there is room beside him"); p.side[0].c.use=true; p.Step(); Check(c.asks==1 && me.active==Foot,"one press asks for the seat"); c.asks=-1; c.Sit(me,1,1); Check(c.Busy(),"and he sits");
        for(int n=0;n<120*6;n++) { p.side[1].c.go=1.; p.Step(); } Check(c.Busy() && p.Apart()<8.,"he comes along"); Check(p.side[1].g.Player().x>at::VX(650.),"and off they go");
        for(int n=0;n<240;n++) { p.side[1].c.go=0.; p.side[1].c.brake=1.; p.Step(); }
        p.side[0].c.use=true; p.Step(); Check(!c.Busy() && c.leaves,"one press and he is out"); const Pose& at=me.Player();
        Check(p.Apart()>1.2 && p.Apart()<7. && std::abs(at.z-me.Floor(at.x,at.y,at.z+.4))<.6,"beside it, on the ground");
        c.leaves=false; p.Seat(1,"Heli",at::VX(600.),y,0.,0.); Pose& up=p.side[1].g.fleet[Garage]; up.z=160.; p.side[1].g.airborne=true; for(int n=0;n<30;n++) { up.z=160.; p.Step(); }
        c.Sit(me,1,1); for(int n=0;n<120;n++) { up.z=160.; p.Step(); } Check(me.Player().z>150.,"up in the air with him");
        p.side[0].c.use=true; p.Step(); Check(me.skydive && !me.chute,"out of it he falls"); double low=1.e9; for(int n=0;n<120*70 && me.airborne;n++) { if(n>120*4 && me.skydive) p.side[0].c.use=true; p.Step(); low=std::min(low,me.Player().z); }
        Check(!me.airborne,"and lands on his feet"); Check(low>-3.,"on the island");
    }
    // The ride goes off under the two of them: both go up, each comes down under his own parachute, and at sea he is back aboard by himself.
    for(int sea=0;sea<2;sea++) {
        Pair p; const double y=side_y(); Game away; Contest course; course.Begin(away,Arena::Bay,1,.5); const auto open=course.Line().At(300.); const double bx=open.x, by=open.y, bw=open.yaw;      // open water, on the course of the boat race
        if(sea) p.Seat(1,ModelAt(Contest::RideFor(Arena::Bay)).id,bx,by,bw,0.); else p.Seat(1,"Sport",at::VX(600.),y,0.,0.);
        Game &me=p.side[0].g,&he=p.side[1].g; Company& c=me.company; if(sea) me.Teleport(bx,by,bw); else me.Teleport(at::VX(601.),y+3.,0.);
        for(int n=0;n<40;n++) p.Step(); c.Sit(me,1,1); for(int n=0;n<120*5;n++) { p.side[1].c.go=1.; p.Step(); } Check(c.Busy(),"he rides along before the bang");
        p.side[1].c=Control(); const double from=he.Player().z; he.crash.Boom(he); double mine=-9.,his=-9.,apart=0.; bool chute=false,dive=false,asked=false; double down=0.;
        for(int n=0;n<120*30;n++) { p.Step(); mine=std::max(mine,me.Player().z-from); his=std::max(his,he.Player().z-from); chute|=me.chute; dive|=me.skydive; if(n<120*6) apart=std::max(apart,p.Apart()); asked|=c.asks==1; if(c.asks==1) c.asks=-1; if(!down && n>60 && !me.airborne) down=p.t; }
        Check(his>10. && mine>his*.6 && mine<his*1.5,"he goes up as well"); Check(chute || dive,"under a parachute of his own"); Check(down>0.,"and comes down"); Check(apart<25.,"near his friend"); Check(!c.Busy() && c.leaves,"out of the ride"); if(sea) Check(asked,"and into the boat that his friend got back");
        SAY("a bang under two %s: he %.1f m up, his friend %.1f m, %.1f m apart at most, asked to be back aboard %d\n",sea?"at sea":"on the road",mine,his,apart,int(asked));
    }
    // Without friends nothing of this does anything.
    { Game a,b; b.company.all[3].here=false; Control c; c.go=1.; for(int n=0;n<600;n++) { a.Step(c,1./120.); b.Step(c,1./120.); } Check(a.Player().x==b.Player().x && a.company.lift<0 && !a.company.Busy(),"alone it is the same game"); }
}

// What a friend built stands in his world, is not his to take away or to save, and goes with the friend.
static void Pieces()
{
    using namespace build;
    Game a,b,c; for(Game* g:{&a,&b,&c}) { g->toybox.Clear(*g); g->Teleport(0.,-600.,0.); }
    const double x0=a.Player().x+30.,y0=a.Player().y; const std::string before=b.toybox.Text(); const int had=int(b.toybox.pieces.size()),loose=b.toybox.loose,edits=b.toybox.edits;
    const auto Floor=[&](double x,double y) { return a.Floor(x,y,a.Player().z+3.); };
    for(int i=0;i<30;i++) a.toybox.Add(a,Part::Domino,x0+i*1.02,y0,Floor(x0+i*1.02,y0),0.,0.,i%5);
    a.toybox.Add(a,Part::Loop,x0+20.,y0+30.,Floor(x0+20.,y0+30.),0.); a.toybox.Add(a,Part::Wall,x0,y0-12.,Floor(x0,y0-12.),0.);
    const auto Over=[&](Game& g,int from) { int n=0; for(const Piece& p:a.toybox.pieces) if(!p.given) { Ghost w; w.part=p.part; w.look=p.look; w.x=p.x; w.y=p.y; w.z=p.z; w.yaw=p.yaw; w.rise=p.rise; n+=g.toybox.Share(g,from,p.tag,w); } return n; };
    const int all=Over(b,2); Check(all==32 && b.toybox.shared==32,"all of it stands in the other world"); Check(b.toybox.Text()==before && b.toybox.edits==edits,"and not in his save");
    Check(b.toybox.loose-loose==a.toybox.loose,"with every stone of it"); Over(b,2); Check(b.toybox.shared==32,"told twice is there once");
    // He builds himself, and takes back only his own.
    b.toybox.Add(b,Part::Crate,x0-10.,y0,Floor(x0-10.,y0),0.); const size_t mine=b.toybox.pieces.size(); b.toybox.Undo(b); b.toybox.Undo(b); b.toybox.Undo(b); Check(b.toybox.pieces.size()>=mine-3 && b.toybox.shared==32,"undo is only for what he built");
    b.toybox.Clear(b); Check(b.toybox.shared==32,"and so is clearing up");
    // Where something of his own stands, theirs waits.
    c.toybox.Add(c,Part::Wall,x0,y0-12.,Floor(x0,y0-12.),0.); Check(Over(c,1)==31,"two walls do not stand in one place"); { Pose& me=c.fleet[Foot]; me.x=x0+20.; me.y=y0+30.; } c.toybox.Unshare(c,1); Check(!c.toybox.shared,"away");
    // A stone goes, and then everything.
    const uint32_t one=a.toybox.pieces.back().tag; b.toybox.Unshare(b,2,one); Check(b.toybox.shared==31,"one piece less"); b.toybox.Unshare(b,3); Check(b.toybox.shared==31,"somebody else's stays"); b.toybox.Unshare(b,2);
    Check(!b.toybox.shared && b.toybox.loose<=loose,"and everything goes with its builder"); Check(int(b.toybox.pieces.size())<=had,"nothing is left behind");
    Control k; for(int i=0;i<240;i++) b.Step(k,1./120.); Check(std::isfinite(b.Player().x),"and he walks on");
    SAY("building: %d pieces there and back\n",all);
}

// Something with two on foot: what the one begins the other does too, at the same moment, and nobody is ever held.
// The line for everybody's own things: bytes that arrive once and in order, and what moves.
static unsigned Luck1() { const char* l=std::getenv("LUCK"); return l?unsigned(std::atoi(l)):0u; }
static void Talking()
{
    for(int round=0;round<4;round++) {
        World w; w.net.dice.seed(uint32_t(round)*97u+Luck1()); if(round) { w.net.loss=.05; w.net.jitter=.05; w.net.twice=.03; w.net.delay=round*.04; } if(round==3) w.net.spoil=.02;
        for(int i=0;i<3;i++) { auto& k=w.Add(); k.does=[i](double t,State& s) { s.x=i*3.+std::sin(t); }; k.link->Join(Sky()); }
        std::vector<Words> say(3); std::vector<std::vector<std::string>> told(3),got[3]; for(auto& g:got) g.resize(3);
        double worst=0.,step=0.; int shown=0,jumps=0; double last=-1.; bool talks=true; std::mt19937 dice{uint32_t(round)+5u};
        const auto is=[&](size_t i) { return w.kids[i].link->slot; };
        const auto each=[&] {
            for(size_t i=0;i<3;i++) {
                Words& s=say[i]; Carry(s,*w.kids[i].link,w.now); w.kids[i].link->news.clear();
                for(Words::Word x;s.Take(Topic::Potlood,x);) for(size_t j=0;j<3;j++) if(is(j)==x.who) got[i][j].push_back(x.bytes);
                if(talks && s.on && s.who==(7u&~(1u<<s.me)) && told[i].size()<120 && dice()%9==0) { std::string b(1+dice()%(dice()%5?90:1000),char('a'+i)); for(char& c:b) c=char(dice()); told[i].push_back(b); s.Tell(Topic::Potlood,b); }
                if(s.on && i==0) { Bag b; b.Fix(s.clock*7.,.001,4).Byte(9); s.Show(Topic::Dier,b.bytes); }
            }
            const Words::Shown *a,*b; double k;
            if(say[1].Two(Topic::Dier,is(0),a,b,k)) { Unbag x(a->bytes),y(b->bytes); const double xa=x.Fix(.001,4),yb=y.Fix(.001,4),at=xa+(yb-xa)*k; Check(x.Byte()==9u && x.End(),"what was put in comes out"); if(last>=0. && shown>240) { step=std::max(step,std::abs(at-last)); jumps+=std::abs(at-last)>.045; worst=std::max(worst,std::abs(at-(say[1].clock-say[1].Behind(is(0)))*7.)); } last=at; shown++; } else last=-1.;
        };
        w.Run(round?22.:9.,each); talks=false; w.Run(3.,each);
        SAY("round %d: moving things %.3f s behind, at most %.2f m beside their place, largest step %.3f m, %d of %d uneven\n",round,say[1].Behind(is(0)),worst,step,jumps,shown);
        for(size_t i=0;i<3;i++) for(size_t j=0;j<3;j++) if(i!=j) { if(got[j][i]!=told[i]) SAY("%zu -> %zu: %zu of %zu\n",i,j,got[j][i].size(),told[i].size()); Check(got[j][i]==told[i],"every word arrives once, whole and in order"); }
        Check(told[0].size()>100 && shown>1000,"they talk"); Check(worst<(round?.7:.1) && step<.045 && !jumps,"and what moves goes evenly");
        // To one of them only. And whoever goes is not there any more.
        say[0].Tell(Topic::Wijk,"voor jou",is(2)); w.Run(1.5,each); Words::Word x; Check(say[2].Take(Topic::Wijk,x) && x.bytes=="voor jou" && x.who==w.kids[0].link->slot && !say[1].Take(Topic::Wijk,x),"a word to one is for one");
        Check(int(say[0].Leads())+int(say[1].Leads())+int(say[2].Leads())==1,"one of them leads");
        const int first0=is(0); w.kids[0].link->Leave(); w.Run(round?9.:1.5,each); Check(!say[0].on && say[0].Leads() && say[0].me<0 && !say[1].There(first0) && !say[1].See(Topic::Dier,first0),"he went home");
        // Somebody comes in halfway a long story: he gets whole words or none.
        say[1].Tell(Topic::Potlood,std::string(1000,'x')); w.kids[0].link->Join(Sky()); for(int n=0;n<40;n++) { say[1].Tell(Topic::Wonder,std::string(1000,'y')); w.Run(.05,each); }
        w.Run(4.,each); int whole=0; for(;say[0].Take(Topic::Wonder,x);) { whole++; Check(x.bytes==std::string(1000,'y'),"no half words"); } Check(whole>10 && whole<=40,"and the rest of the story");
        if(round==3) SAY("words: %zu and %zu told with loss and spoilt packets, what moves is at most %.2f m beside its place and steps %.3f m\n",told[0].size(),told[1].size(),worst,step);
    }
    // Nonsense out of a bag.
    std::mt19937 dice{3}; for(int n=0;n<20000;n++) { std::string s(dice()%12,0); for(char& c:s) c=char(dice()); Unbag u(s); for(int k=0;k<5;k++) switch(dice()%4) { case 0: u.Byte(); break; case 1: Check(std::isfinite(u.Fix(.01,1+int(dice()%4))),"a number"); break; case 2: u.Text(); break; default: u.Four(); } Check(u.at<=s.size(),"never past the end"); }
    Bag b; b.Fix(std::nan(""),.01,2).Fix(1.e30,.01,3).Fix(-12.34,.01,2).Text("hoi"); Unbag u(b.bytes); Check(u.Fix(.01,2)==0. && u.Fix(.01,3)>83000. && std::abs(u.Fix(.01,2)+12.34)<1.e-9 && u.Text()=="hoi" && u.End(),"in and out of a bag");
}

// The chest for two: it comes down for everybody at the same spot and moment, nobody opens it alone, and what is in it is over by itself.
static void Chest()
{
    using P=Schat::Phase; using W=Schat::What; double apart=0.,late=0.,quick=0.; int opened=0;
    for(int round=0;round<4;round++) {
        World w; w.net.dice.seed(uint32_t(round)*31u+7u+Luck1()); if(round) { w.net.loss=.05; w.net.jitter=.05; w.net.twice=.03; w.net.delay=round*.04; }
        const int all=round==3?3:2; std::vector<std::unique_ptr<Game>> g; std::vector<Control> c(static_cast<size_t>(all)); std::vector<std::vector<std::pair<W,double>>> log(static_cast<size_t>(all));
        for(int i=0;i<all;i++) { auto& k=w.Add(); k.does=[](double,State&) {}; k.link->Join(Sky()); g.push_back(std::make_unique<Game>()); g.back()->Teleport(at::VX(560.)+i*4.,side_y()-1.,0.); }
        const auto slot=[&](int i) { return size_t(std::max(0,w.kids[size_t(i)].link->slot)); };
        double next=0.; const auto each=[&] {
            if(w.now<next) return;
            next=w.now+1./120.-.002;
            for(int i=0;i<all;i++) {
                Game& me=*g[size_t(i)]; Carry(me.words,*w.kids[size_t(i)].link,w.now); w.kids[size_t(i)].link->news.clear();
                me.company.all.fill(Company::Friend()); for(int j=0;j<all;j++) if(j!=i && w.kids[size_t(i)].link->In() && w.kids[size_t(j)].link->In()) { auto& f=me.company.all[slot(j)]; f=Pair::Tell(*g[size_t(j)]); f.held=f.solid=false; }
                me.Step(c[size_t(i)],1./120.); c[size_t(i)]=Control(); for(const auto& m:me.schat.moments) log[size_t(i)].push_back({m.what,me.words.clock}); me.schat.moments.clear();
            }
        };
        const auto to=[&](int i) { Game& me=*g[size_t(i)]; const Schat& s=me.schat; const double a=i*2.1; me.Teleport(s.x+1.7*std::cos(a),s.y+1.7*std::sin(a),a+Pi); };
        const auto when=[&](int i,W what) { for(size_t k=log[size_t(i)].size();k-->0;) if(log[size_t(i)][k].first==what) return log[size_t(i)][k].second; return -1.; };
        w.Run(4.,each); int lead=0; for(int i=0;i<all;i++) if(g[size_t(i)]->words.Leads()) lead=i; const int other=(lead+1)%all;
        for(int gift=1;gift<=(round?2:6);gift++) {
            for(auto& l:log) l.clear();
            g[size_t(lead)]->schat.asks=gift; w.Run(1.4,each);
            for(int i=0;i<all;i++) { const Schat &a=g[size_t(i)]->schat,&b=g[size_t(lead)]->schat; Check(a.phase==P::Falls && a.id==b.id && a.gift==b.gift && std::hypot(a.x-b.x,a.y-b.y)<.02 && std::abs(a.z-b.z)<.02,"it comes down for everybody, at the same spot"); }
            w.Run(8.,each); for(int i=0;i<all;i++) { Check(g[size_t(i)]->schat.phase==P::Stands,"and there it stands"); apart=std::max(apart,std::abs(when(i,W::Lands)-when(lead,W::Lands))); }
            { const Schat& s=g[size_t(lead)]->schat; Check(!g[size_t(lead)]->Obstructed(s.x,s.y,s.z,1.2,3.) && s.z>.5,"on free and dry ground"); }
            Check(!g[0]->schat.Near(*g[0]) || !g[1]->schat.Near(*g[1]),"not on top of them");
            // The one who does not decide opens his lock first: he sees it at once.
            const int one=gift%2?other:lead, two=gift%2?lead:other; to(one); w.Run(.1,each); Check(g[size_t(one)]->schat.Near(*g[size_t(one)]),"he can reach it");
            c[size_t(one)].use=true; w.Run(.02,each); Check(g[size_t(one)]->schat.mine && when(one,W::Lock)>0.,"his own lock springs open at once");
            for(int n=0;n<5;n++) { c[size_t(one)].use=true; w.Run(.5,each); } Check(g[size_t(one)]->active==Foot,"and pressing again does nothing strange");
            for(int i=0;i<all;i++) Check(g[size_t(i)]->schat.phase==P::Stands && when(i,W::Lock)>0.,"alone it stays shut, and everybody sees one lock open");
            w.Run(3.,each); Check(g[size_t(one)]->schat.phase==P::Stands,"also after a while"); to(two); w.Run(.1,each); const double press=g[size_t(two)]->words.clock; c[size_t(two)].use=true; w.Run(1.6,each);
            for(int i=0;i<all;i++) { Check(g[size_t(i)]->schat.phase==P::Opens,"two of them open it"); Check(when(i,W::Open)>0.,"and everybody sees that"); late=std::max(late,std::abs(when(i,W::Open)-when(lead,W::Open))); quick=std::max(quick,when(i,W::Open)-press); } opened++;
            w.Run(3.,each); const double lasts=Schat::Lasts(g[size_t(lead)]->schat.gift);
            for(int i=0;i<all;i++) Check(g[size_t(i)]->schat.phase==P::Gift && g[size_t(i)]->schat.gift==g[size_t(lead)]->schat.gift,"and gets what is in it");
            if(gift==1) {
                int big=0,small=0; for(int i=0;i<all;i++) { const double tall=g[0]->schat.Tall(*g[0],int(slot(i)),1.); for(int j=0;j<all;j++) Check(std::abs(g[size_t(j)]->schat.Tall(*g[size_t(j)],int(slot(i)),1.)-tall)<.05,"as tall on every screen"); big+=tall>1.9; small+=tall<.6; } Check(big>0 && small>0,"one is a giant and the other as small as his dog");
                const double was=g[0]->schat.Tall(*g[0],int(slot(0)),1.); w.Run(lasts*.5,each); const double now=g[0]->schat.Tall(*g[0],int(slot(0)),1.); Check((was>1.)!=(now>1.),"and then the other way round"); for(int i=0;i<all;i++) Check(when(i,W::Turn)>0.,"with a bang"); w.Run(lasts*.5+.5,each);
            } else if(g[0]->schat.gift==Schat::Gift::Spring) {
                double top=0.; const double z=g[0]->fleet[Foot].z; c[0].jump=true; for(int n=0;n<40;n++) { w.Run(.05,each); top=std::max(top,g[0]->fleet[Foot].z-z); } Check(top>5. && top<14.,"he jumps over a house"); w.Run(lasts,each);
            } else if(g[0]->schat.gift==Schat::Gift::Duck) { Check(g[0]->romp.guise==Guise::Duck,"he is a duck"); w.Run(lasts+.5,each); Check(g[0]->romp.guise==Guise::None,"and himself again"); }
            else w.Run(lasts+.5,each);
            for(int i=0;i<all;i++) { Check(g[size_t(i)]->schat.phase==P::None && std::count_if(log[size_t(i)].begin(),log[size_t(i)].end(),[](const auto& x) { return x.first==W::Over; })==1,"over, once"); Check(g[size_t(i)]->schat.Tall(*g[size_t(i)],int(slot(i)),1.)==1. && g[size_t(i)]->schat.Pace()==1.,"and everything is as it was"); }
        }
        // Whoever decides goes home when one lock is open: the others go on. He comes back and finds it as it is.
        if(all==3) {
            g[size_t(lead)]->schat.asks=1; w.Run(9.6,each); to(other); w.Run(.1,each); c[size_t(other)].use=true; w.Run(.1,each); w.kids[size_t(lead)].link->Leave(); w.Run(3.,each); const int third=3-lead-other;
            Check(g[size_t(third)]->schat.phase==P::Stands && g[size_t(lead)]->schat.phase==P::None,"the chest stays for those who stay"); to(third); w.Run(.1,each); c[size_t(third)].use=true; w.Run(4.6,each); Check(g[size_t(other)]->schat.phase==P::Gift && g[size_t(third)]->schat.phase==P::Gift,"they open it");
            w.kids[size_t(lead)].link->Join(Sky()); w.Run(5.,each); Check(g[size_t(lead)]->schat.phase==P::Gift && g[size_t(other)]->schat.phase==P::Gift && std::abs(g[size_t(lead)]->schat.since-g[size_t(other)]->schat.since)<.01,"and he who comes back joins in");
        } else {
            // Out of the picture book: the one who does not decide asks for a chest, and there it comes for both.
            g[size_t(other)]->schat.wish=true; w.Run(1.8,each); for(int i=0;i<all;i++) Check(g[size_t(i)]->schat.phase==P::Falls && !g[size_t(i)]->schat.wish,"he asks for a chest and it comes");
        }
        // Left alone: gone, and nothing stays behind.
        for(int i=1;i<all;i++) w.kids[size_t(i)].link->Leave();
        w.Run(3.,each); for(int i=0;i<all;i++) Check(g[size_t(i)]->schat.phase==P::None && g[size_t(i)]->schat.Tall(*g[size_t(i)],0,1.)==1.,"alone it is an island without a chest");
    }
    // By itself, now and then, and it goes away again when nobody wants it.
    { World w; Game g[2]; Control c; for(int i=0;i<2;i++) { w.Add().link->Join(Sky()); g[i].Teleport(at::VX(560.)+i*4.,side_y()-1.,0.); } w.Run(3.); int comes=0,poof=0; double first=0.;
      for(int n=0;n<30*60*20;n++) { w.now+=1./30.; if(w.now>3600.) break; for(int i=0;i<2;i++) { Words& s=g[i].words; s.on=true; s.me=i; s.who=uint8_t(1u<<(1-i)); s.clock=n/30.; auto& f=g[i].company.all[size_t(1-i)]; f=Pair::Tell(g[1-i]); f.held=f.solid=false; g[i].schat.busy=n<30*200; g[i].Step(c,1./30.); if(s.fresh>>int(Topic::Schat)&1u) g[1-i].words.Saw(Topic::Schat,i,s.clock,s.shows[size_t(Topic::Schat)]); s.fresh=0; for(const auto& m:g[i].schat.moments) if(!i) { if(m.what==W::Comes) { if(!comes++) first=s.clock; } poof+=m.what==W::Poof; } g[i].schat.moments.clear(); } }
      Check(first>200.+Schat::First-5. && first<200.+Schat::First+60.,"not while they are busy with something else"); Check(comes>=2 && comes<=3 && poof>=1,"now and then, and it goes away by itself"); SAY("chest: the first after %.0f s, %d in twenty minutes\n",first,comes); }
    Check(apart<.05 && late<.05,"on every screen at the same moment"); Check(quick<1.,"and quickly");
    SAY("chest: opened %d times; screens differ at most %.3f s, open at most %.2f s after the second lock\n",opened,late,quick);
}

static void Hands()
{
    using D=Twosome::Does; int done=0; double worst=0.;
    struct Post { double at; Event e; }; std::vector<Post> line[2];
    const auto play=[&](Pair& p,double seconds,const std::function<void(int)>& hands) {
        for(const double end=p.t+seconds;p.t<end;) {
            for(int i=0;i<2;i++) {
                Twosome& w=p.side[i].g.twosome; w.clock=uint32_t(p.t*1000.)+7000u; w.slot=i;
                for(size_t k=0;k<line[i].size();) if(line[i][k].at<=p.t) { Event e=line[i][k].e; line[i].erase(line[i].begin()+long(k)); e.from=uint8_t(1-i); e.m=uint8_t((e.m&15u)|uint32_t(e.to)<<4); w.Hears(e,p.side[i].g); } else k++;
                p.side[i].c=Control(); p.side[i].c.viewYaw=p.side[i].g.fleet[Foot].yaw; hands(i);
            }
            p.Step();
            for(int i=0;i<2;i++) { auto& w=p.side[i].g.twosome; for(const Event& e:w.out) line[1-i].push_back({p.t+.06,e}); w.out.clear(); }
        }
    };
    const auto none=[](int) {};
    const auto fresh=[&](Pair& p,double apart) { line[0].clear(); line[1].clear(); const double y=side_y()-1.; for(int i=0;i<2;i++) p.side[i].g.Teleport(at::VX(560.)+i*apart,y,i?Pi:0.); play(p,.4,none); };
    for(int k=1;k<int(D::Count);k++) if(D(k)!=D::Swing) for(int who=0;who<2;who++) {
        Pair p; fresh(p,k==int(D::Ball)?4.:3.6); Game &a=p.side[who].g,&b=p.side[1-who].g;
        Check(a.twosome.Near(a)==1-who,"his friend is near enough"); Check(a.twosome.Ask(D(k),1-who,a),"he asks"); play(p,2.4,none);
        const bool on=a.twosome.what==D(k) && b.twosome.what==D(k); const double lasts=Twosome::Long(D(k));
        if(lasts<=0.) Check(on && a.twosome.first!=b.twosome.first,"both of them do it, each his own part"); else { play(p,4.,none); Check(!a.twosome.Busy() && !b.twosome.Busy() && a.twosome.moment>0 && a.twosome.moment==b.twosome.moment,"it happens for both, and it is over by itself"); }
        if(D(k)==D::Piggyback || D(k)==D::Hands) {
            const Pose from=a.fleet[Foot]; play(p,4.,[&](int i) { if(i==who) { p.side[i].c.go=1.; } else if(D(k)==D::Hands) p.side[i].c.steer=.2; const Pose &x=a.fleet[Foot],&y=b.fleet[Foot]; if(p.t>3.4) worst=std::max(worst,std::hypot(x.x-y.x,x.y-y.y)); });
            Check(std::hypot(a.fleet[Foot].x-from.x,a.fleet[Foot].y-from.y)>9. && b.twosome.Along(),"he takes the other along"); Check(worst<1.6,"and keeps him");
            play(p,.02,[&](int i) { if(i==1-who) p.side[i].c.jump=true; }); play(p,.7,none);
            Check(!a.twosome.Busy() && !b.twosome.Busy(),"one jump and he is free"); const double x=b.fleet[Foot].x; play(p,1.5,[&](int i) { if(i==1-who) p.side[i].c.go=1.; }); Check(std::abs(b.fleet[Foot].x-x)>2.,"and walks on by himself");
        }
        if(D(k)==D::Ball) {
            play(p,9.,[&](int i) { Twosome& w=p.side[i].g.twosome; if(w.holds && !w.throwing && int(p.t*2.)%3==i) p.side[i].c.use=true; });
            Check(a.twosome.throws>=5 && std::abs(a.twosome.throws-b.twosome.throws)<=1,"the ball goes to and fro"); Check(a.twosome.holds!=b.twosome.holds || a.twosome.throwing,"one of them has it");
            play(p,14.,none); Check(a.twosome.throws>=7,"also when nobody presses anything"); play(p,8.,[&](int i) { if(i==who) p.side[i].c.go=p.side[i].c.boost=1.,p.side[i].c.viewYaw=Pi*.5; }); Check(!a.twosome.Busy() && !b.twosome.Busy(),"whoever walks off is done with it");
        }
        if(D(k)==D::Dance) { play(p,1.,[&](int i) { if(i==1-who) p.side[i].c.go=1.; }); play(p,.6,none); Check(!a.twosome.Busy() && !b.twosome.Busy(),"he walks out of the dance"); }
        done++;
    }
    { // His father carries, whoever asks; and both ask at the same moment.
        for(int who=0;who<2;who++) { Pair p; for(int i=0;i<2;i++) { p.side[i].g.twosome.grown=i==1; p.side[i].g.twosome.bigs[1]=true; } fresh(p,1.2); p.side[who].g.twosome.Ask(D::Piggyback,1-who,p.side[who].g); play(p,1.,none); Check(p.side[1].g.twosome.first && !p.side[0].g.twosome.first,"the biggest one carries"); }
        Pair p; fresh(p,1.2); for(int i=0;i<2;i++) p.side[i].g.twosome.Ask(i?D::Dance:D::Hug,1-i,p.side[i].g); play(p,.6,none); Check(p.side[0].g.twosome.what==D::Hug && p.side[1].g.twosome.what==D::Hug,"two wishes at once: one of them comes true for both"); play(p,4.,none); Check(!p.side[0].g.twosome.Busy() && !p.side[1].g.twosome.Busy(),"and then it is over");
        // Somebody who is busy with something else says no.
        fresh(p,1.2); p.side[1].g.airborne=true; p.side[1].g.fleet[Foot].z+=2.; p.side[0].g.twosome.Ask(D::Dance,1,p.side[0].g); play(p,1.2,none); play(p,1.,none); Check(p.side[0].g.twosome.Busy()==p.side[1].g.twosome.Busy(),"never one of them alone");
        // Garbage.
        uint32_t dice=5; for(int n=0;n<4000;n++) { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; Event e; e.say=Say::Duo; e.from=uint8_t(dice%9); e.k=uint8_t(dice>>4&15); e.m=uint8_t(dice>>8); e.n=dice; e.x=double(dice%900)-450.; e.y=e.x; e.a=n%7?1.:NAN; p.side[0].g.twosome.Hears(e,p.side[0].g); if(n%20==0) play(p,.01,none); }
        play(p,5.,[&](int i) { if(!i) p.side[i].c.jump=std::fmod(p.t,.5)<.01; }); Check(std::isfinite(p.side[0].g.fleet[Foot].x) && !p.side[0].g.twosome.Busy(),"nonsense does nothing that lasts"); }
    SAY("hands: %d times something with two, whoever goes along at most %.2f m away\n",done,worst);
}

// A race with a friend: the same green light, the same order on both islands, and nobody else on the track.
static void RaceDay(int only)
{
    for(const Arena where:{Arena::Oval,Arena::Grand,Arena::Bay,Arena::Sky,Arena::Old,Arena::New}) if(only<0 || int(where)==only) {
        Pair p; Contest race[2]; double wait=11.; double green[2]={-1.,-1.}; int bits[2]={}; double up[2]={-1.,-1.}; bool held=true;
        for(int i=0;i<2;i++) {
            p.side[i].g.Teleport(0.,-600.,0.);
            std::vector<Contest::Rival> spots(2); spots[size_t(i)]={-1,0,-1}; spots[size_t(1-i)]={1-i,Contest::RideFor(where),0xffffff};
            Check(race[i].Meet(p.side[i].g,where,1,spots,wait),"they stand on the grid");
        }
        Check(p.Apart()>3.5 && p.Apart()<40.,"each on his own place");
        for(int n=0;n<120*200 && race[0].Active() && race[1].Active() && !(race[0].stage==Contest::Finished && race[1].stage==Contest::Finished);n++) {
            for(int i=0;i<2;i++) {
                Game& g=p.side[i].g; Control& c=p.side[i].c; Contest& r=race[i]; c=Control();
                const Loop::Point at=r.Line().At(r.along+14.+g.Player().speed*.7); const double x=at.x,y=at.y,off=Wrap(std::atan2(y-g.Player().y,x-g.Player().x)-g.Player().yaw);
                double bend=0.; for(double d=5.;d<70.;d+=8.) bend=std::max(bend,std::abs(r.Line().At(r.along+d).bend));
                const double most=std::min(i?34.:29.,std::sqrt(9./std::max(.001,bend))); c.steer=std::clamp(off*2.4,-1.,1.); c.go=g.Player().speed<most?1.:0.; c.brake=g.Player().speed>most+4.?.6:0.;
                if(where==Arena::Sky) { c.go=i?1.:.8; c.brake=0.; c.up=std::clamp((at.z-g.Player().z)*.2,-1.,1.); }
                r.wait=wait; g.kindness=r.Wind(i==1); r.Before(g,c,1./120.); if(r.Podium()>=0.) up[i]=up[i]<0.?p.t:up[i];
            }
            p.Step(); wait-=1./120.;
            if(std::getenv("ZIE") && n%240==0) for(int i=0;i<2;i++) { const Game& g=p.side[i].g; const Contest& r=race[i]; const auto at=r.Line().At(r.along); std::printf("%.0f s %d: stage %d along %.0f aside %.0f z %.0f (%.0f) v %.0f lost %d wrong %d air %d active %d\n",p.t,i,int(r.stage),r.along,r.aside,g.Player().z,at.z,g.Player().speed,r.lost,r.wrong,g.airborne,g.active); }
            for(int i=0;i<2;i++) {
                Contest& r=race[i]; r.Follow(1-i,p.side[1-i].g.Player(),p.side[1-i].g.model[Garage]); r.Step(p.side[i].g,1./120.); bits[i]|=r.events; r.events=0;
                if(green[i]<0. && r.green) green[i]=p.t;
                if(r.stage==Contest::Finished) race[1-i].Arrives(i,r.finishTime);
            }
        }
        Check(green[0]>10.9 && green[0]<11.1 && green[1]==green[0],"the lamp turns green for both at the same moment");
        Check((bits[0]&Contest::Lamp) && race[0].racers.size()==1 && race[0].starters==2,"with only the two of them");
        Check(race[0].stage==Contest::Finished && race[1].stage==Contest::Finished,"both arrive"); Check(race[0].result+race[1].result==3,"one is first and the other second");
        SAY("race %d: %.1f and %.1f s, places %d and %d\n",int(where),race[0].finishTime,race[1].finishTime,race[0].result,race[1].result);
        // Then both of them on the stage, at the same moment, for as long as it lasts; and after that everybody is free again.
        for(int n=0;n<120*40 && (race[0].Active() || race[1].Active());n++) {
            for(int i=0;i<2;i++) { Control& c=p.side[i].c; c=Control(); c.go=1.; race[i].wait=wait; race[i].Before(p.side[i].g,c,1./120.); if(race[i].Podium()>=0.) up[i]=up[i]<0.?p.t:up[i]; if(race[i].Podium()>1.) held&=c.go==0.; }
            p.Step(); wait-=1./120.; for(int i=0;i<2;i++) race[i].Step(p.side[i].g,1./120.);
        }
        Check(up[0]>0. && std::abs(up[0]-up[1])<.02,"on the stage at the same moment"); Check(up[0]-green[0]-std::max(race[0].finishTime,race[1].finishTime)<1.6,"as soon as the last one is in"); Check(!race[0].Active() && !race[1].Active(),"and it ends by itself"); Check(held,"and nobody drives off while he gets his cup");
        // The same on a PC that hangs now and then: a step takes a tenth of a second at most, so his own count loses time. The stage is there for both all the same.
        if(where==Arena::Oval) {
            Pair q; Contest slow[2]; double left=11., t=0.; double stood[2]={}; std::vector<Contest::Rival> spots(2);
            for(int i=0;i<2;i++) { q.side[i].g.Teleport(0.,-600.,0.); spots[size_t(i)]={-1,0,-1}; spots[size_t(1-i)]={1-i,Contest::RideFor(where),0xffffff}; Check(slow[i].Meet(q.side[i].g,where,1,spots,left),"they stand on the grid again"); }
            for(int n=0;n<120*300 && (slow[0].Active() || slow[1].Active());n++) {
                // Every two seconds both hang for half a second: eleven seconds in one race, more than the stage lasts.
                const double hang=n%240==239?.5:0.; left-=1./120.+hang; t+=1./120.+hang;
                for(int i=0;i<2;i++) {
                    Contest& r=slow[i]; if(!r.Active()) continue; Game& g=q.side[i].g; const Pose& was=g.Player(); const double at=std::max(r.along,-20.)+(r.Holding()?0.:(i?26.:29.)/120.);
                    r.wait=left; Control c; r.Before(g,c,1./120.);
                    if(r.stage==Contest::Running) { const auto to=r.Line().At(at); Pose& me=g.fleet[g.active]; me=was; me.x=to.x; me.y=to.y; me.z=to.z; me.yaw=to.yaw; me.speed=i?26.:29.; }
                    r.Follow(1-i,q.side[1-i].g.Player(),q.side[1-i].g.model[Garage]); r.Step(g,1./120.); if(r.stage==Contest::Finished) slow[1-i].Arrives(i,r.finishTime);
                    if(r.Podium()>=0.) stood[i]+=1./120.+hang;
                }
            }
            Check(stood[0]>Contest::Shows-1. && stood[1]>Contest::Shows-1.,"also when the picture hangs now and then both get their cup"); SAY("a race that hangs: %.1f and %.1f s, on the stage for %.1f and %.1f s\n",slow[0].finishTime,slow[1].finishTime,stood[0],stood[1]);
        }
        race[0].Drop(1); Check(race[0].racers.empty() && race[0].starters==1,"who goes home is gone");
        Game alone; Contest plain; Check(plain.Begin(alone,where,2,.4) && !plain.Shared() && plain.racers.size()==size_t(Contest::Rivals),"and against the computer it is what it was");
    }
}

// The ball of the stadium: he kicks it, and it rolls on both islands and is a goal on both. And a row of dominoes that falls everywhere.
static void Playing()
{
    Pair p; int ball=-1; for(auto& side:p.side) side.g.AddProp(Toy::Football,PitchX,0.,0.,1.);
    const Game& a=p.side[0].g; for(int i=0;i<int(a.props.size()) && ball<0;i++) if(a.props[size_t(i)].kind==Toy::Football && !a.props[size_t(i)].mine) ball=i;
    Check(ball>=0,"there is a football"); if(ball<0) return;
    const Prop at=a.props[size_t(ball)]; p.side[0].g.Teleport(at.x-4.,at.y,0.); p.side[1].g.Teleport(at.x+3.,at.y+16.,-Pi*.5);
    std::vector<std::vector<Thing>> sent[2]; double worst=0.,went=0.,jump=0.; Pose was{}; int goals[2]={};
    for(int n=0;n<120*9;n++) {
        p.side[0].c.go=n<120*3?1.:0.; p.Step();
        for(int i=0;i<2;i++) { std::vector<Thing> t(2); t.resize(size_t(p.side[i].g.company.Balls(p.side[i].g,t.data(),2))); sent[i].push_back(t); }
        for(int i=0;i<2;i++) if(int(sent[1-i].size())>12) for(const Thing& t:sent[1-i][sent[1-i].size()-13]) p.side[i].g.company.Roll(p.side[i].g,1-i,t,1./120.);
        const Prop &x=p.side[0].g.props[size_t(ball)],&y=p.side[1].g.props[size_t(ball)];
        went=std::max(went,std::hypot(x.x-at.x,x.y-at.y)); if(n>30) { worst=std::max(worst,std::hypot(x.x-y.x,x.y-y.y)); jump=std::max(jump,std::hypot(y.x-was.x,y.y-was.y)*120.); } was.x=y.x; was.y=y.y;
        for(int i=0;i<2;i++) goals[i]=p.side[i].g.goals;
    }
    const Prop &x=p.side[0].g.props[size_t(ball)],&y=p.side[1].g.props[size_t(ball)];
    Check(went>4.,"he kicks it"); Check(worst<3.5,"it rolls in the other world as well"); Check(std::hypot(x.x-y.x,x.y-y.y)<.6,"and lies in the same place"); Check(jump<40.,"without jumping");
    SAY("ball: rolled %.1f m, at most %.2f m apart, at the end %.2f; goals %d and %d\n",went,worst,std::hypot(x.x-y.x,x.y-y.y),goals[0],goals[1]);
    // Dominoes.
    Game g,h; for(Game* q:{&g,&h}) { q->toybox.Clear(*q); q->Teleport(at::PX(-1000.),at::PY(62.),0.); }
    const double x0=g.Player().x+8.,y0=g.Player().y; for(int i=0;i<24;i++) g.toybox.Add(g,build::Part::Domino,x0+i*1.02,y0,g.Floor(x0+i*1.02,y0,g.Player().z+3.),0.,0.,0);
    for(const build::Piece& q:g.toybox.pieces) if(!q.given) { build::Ghost w; w.part=q.part; w.x=q.x; w.y=q.y; w.z=q.z; w.yaw=q.yaw; Check(h.toybox.Share(h,0,q.tag,w),"the row stands there"); }
    uint32_t first=0; for(const build::Piece& q:g.toybox.pieces) if(!q.given && !first) first=q.tag;
    Control none; for(int n=0;n<60;n++) { g.Step(none,1./120.); h.Step(none,1./120.); }
    h.toybox.Topple(h,0,first,0.,true); for(int n=0;n<120*9;n++) h.Step(none,1./120.);
    int down=0,all=0; for(const build::Piece& q:h.toybox.pieces) if(q.from==0) { all++; for(int i:q.toys) down+=h.props[size_t(i)].moved; }
    Check(all==24 && down>=22,"one push and the row falls over"); for(const build::Piece& q:std::vector<build::Piece>(h.toybox.pieces)) if(q.from==0) h.toybox.Topple(h,0,q.tag,0.,false);
    int still=0; for(const build::Piece& q:h.toybox.pieces) if(q.from==0) for(int i:q.toys) still+=h.props[size_t(i)].moved;
    Check(!still,"and is set up again"); SAY("dominoes: %d of %d fell\n",down,all);
}

// A game for all of them: the referee by himself, and over a bad line.
// Two robot children in a game for all: the referee between them, and each sees the other a tenth of a second late.
struct Fair2
{
    Pair p; Referee r; uint32_t born=4000000000u; std::vector<Round> past; int counts[16]{};
    uint32_t Clock() const { return born+uint32_t(p.t*1000.); }
    void Begin(Fun f,double x,double y,double z=0.) { r.Ask(0,int(f),0,x,y,z,Clock(),3); r.Says(1,r.round.id,true,Clock(),3); }
    void Step()
    {
        r.Tick(Clock(),3); past.push_back(r.round);
        const Round& late=past[size_t(std::max(0,int(past.size())-1-p.late))];
        for(int i=0;i<2;i++) { Romp& m=p.side[i].g.romp; m.round=late; m.slot=i; m.clock=double(Clock()); }
        p.Step();
        for(int i=0;i<2;i++) { Romp& m=p.side[i].g.romp; for(const auto& s:m.says) r.Point(i,r.round.id,s.what,s.who,Clock()); m.says.clear(); for(const auto& w:m.moments) counts[int(w.what)]++; m.moments.clear(); }
    }
    // Runs towards a place, or away from it; and goes round whatever stands in his way.
    void Run(int i,double x,double y,bool away=false,bool fast=true)
    {
        auto& s=p.side[i]; const Pose& me=s.g.Player(); double way=std::atan2(y-me.y,x-me.x)+(away?Pi:0.);
        for(double turn:{0.,.5,-.5,1.,-1.,1.6,-1.6,2.3}) { const double a=way+turn; if(!s.g.Obstructed(me.x+1.2*std::cos(a),me.y+1.2*std::sin(a),me.z+.1,.35) && s.g.Floor(me.x+2.*std::cos(a),me.y+2.*std::sin(a),me.z+.5)>-.2) { way=a; break; } }
        s.c.viewYaw=way; s.c.go=1.; s.c.steer=0.; s.c.boost=fast;
    }
    void Seconds(double n,const std::function<void()>& each) { for(int i=0;i<int(n*120.);i++) { each(); Step(); } }
};
constexpr double FieldX=at::VX(-330.),FieldY=at::VY(-60.);
static void Tagging()
{
    for(int run=0;run<3;run++) {
        // A child against his father, and two children: whoever is it catches the other one within half a minute, whatever he does.
        Fair2 f; f.p.side[0].g.Teleport(FieldX,FieldY,0.); f.p.side[1].g.Teleport(FieldX+(run==2?60.:3.),FieldY,0.);
        for(auto& s:f.p.side) s.g.romp.grown={false,run==1,false,false,false,false,false,false};
        f.Begin(Fun::Tag,FieldX,FieldY); double held=0.,longest=0.; int was=0; bool stood=true; Pose at{};
        for(int n=0;n<int(135*120) && f.r.round.id;n++) {
            const int it=f.r.round.lead; const Pose &a=f.p.side[it].g.Player(),&b=f.p.side[1-it].g.Player();
            f.Run(it,b.x,b.y); f.Run(1-it,a.x+4.*std::sin(f.p.t*.7),a.y+4.*std::cos(f.p.t*.5),true);
            if(f.p.side[it].g.romp.Frozen()) { if(at.x!=0. && std::hypot(a.x-at.x,a.y-at.y)>1.2) stood=false; } else at=a;
            if(it!=was) { was=it; held=0.; at=f.p.side[it].g.Player(); } else if(f.r.round.phase==Phase::Plays) { held+=1./120.; longest=std::max(longest,held); }
            f.Step();
        }
        const int all=f.r.round.points[0]+f.r.round.points[1], tags=f.counts[int(Romp::What::Tagged)]/2;
        Check(stood,"whoever is tagged stands still for a moment"); Check(longest<30.,"nobody is it for long"); Check(tags>=5,"and it goes to and fro"); Check(!f.r.round.id,"it is over by itself"); (void)all;
        Check(f.p.side[0].g.romp.pace==1. && !f.p.side[0].g.romp.Frozen(),"afterwards everything is as before");
        SAY("tag %d: %d times in 100 s, the longest %.0f s\n",run,tags,longest);
    }
    // In cars: a bump is a tag.
    { Fair2 f; f.p.Seat(0,"Sport",at::VX(560.),at::VY(-3.5),0.,0.); f.p.Seat(1,"Schoolbus",at::VX(590.),at::VY(-3.5),0.,0.); f.Begin(Fun::Tag,at::VX(560.),at::VY(-3.5));
      f.Seconds(40.,[&] { if(!f.counts[int(Romp::What::Tagged)]) f.p.side[0].c.go=.7; else f.p.side[0].c.go=0.; }); Check(f.counts[int(Romp::What::Tagged)]==2,"in cars it works as well"); }
}
// Snowballs: both hit, whoever is behind gets help, the forts are there on both islands and are gone afterwards.
static void Fighting()
{
    for(int run=0;run<4;run++) {
        Fair2 f; f.p.side[0].g.Teleport(FieldX,FieldY,0.); f.p.side[1].g.Teleport(FieldX+3.,FieldY,0.); if(run==1) for(auto& s:f.p.side) s.g.weather.white=1.;
        for(auto& s:f.p.side) s.g.romp.grown={false,run<3,false,false,false,false,false,false};
        const size_t had=f.p.side[0].g.toybox.pieces.size(); f.Begin(Fun::Fight,FieldX,FieldY); size_t forts=0; bool same=true; int three=0,a=0,b=0;
        for(int n=0;n<int(140*120) && f.r.round.id;n++) {
            for(int i=0;i<2;i++) {
                auto& me=f.p.side[i]; auto& he=f.p.side[1-i]; Game& g=me.g; const Pose& p=g.Player(); const auto stand=g.romp.Stand(i);
                me.c=Control(); me.c.viewYaw=std::atan2(he.g.Player().y-p.y,he.g.Player().x-p.x)+.25*std::sin(f.p.t*1.7+i*2.);
                // Out of cover and back, and the father of the first runs hardly throws at all: he is far behind then.
                const double side=std::sin(f.p.t*.6+i)*3.2, x=stand.x-std::sin(stand.yaw)*side, y=stand.y+std::cos(stand.yaw)*side;
                if(std::hypot(x-p.x,y-p.y)>.6 && f.r.round.phase!=Phase::Asks) { const double way=std::atan2(y-p.y,x-p.x); const double was=me.c.viewYaw; me.c.viewYaw=way; me.c.go=.8; if(n%(run==2 && i?400:66)==0) { me.c.viewYaw=was; me.c.use=true; } }
                else if(n%(run==2 && i?400:66)==0) me.c.use=true;
                if(g.romp.Behind()>=3) three++;
            }
            f.Step(); if(f.r.round.id) { a=f.r.round.points[0]; b=f.r.round.points[1]; }
            if(f.r.round.phase==Phase::Plays && n%240==0) { forts=std::max(forts,f.p.side[0].g.toybox.pieces.size()-had); for(int s=0;s<2;s++) { const auto &one=f.p.side[0].g.romp.forts[s],&two=f.p.side[1].g.romp.forts[s]; same&=std::hypot(one.x-two.x,one.y-two.y)<.01 && std::abs(Wrap(one.yaw-two.yaw))<1.e-6; } }
        }
        Check(a>=4 && b>=(run==2?1:4),"both of them hit"); Check(forts>=8,"there are two forts"); Check(same,"the same ones on both islands"); Check(!f.r.round.id,"it is over by itself");
        f.Seconds(1.,[]{}); Check(f.p.side[0].g.toybox.pieces.size()==had && f.p.side[1].g.toybox.pieces.size()==had,"and the forts are gone");
        SAY("fight %d: %d and %d hits, %zu bales, %d steps with three at a time\n",run,a,b,forts,three);
    }
}
static void Booking()
{
    // The book: once is once, it survives a save, an old one, a damaged one and one of a newer game.
    Gedaan b; Face f; f.head=7; f.tall=56; f.hatTint=3; Check(b.Did(Gedaan::Hug,f) && !b.Did(Gedaan::Hug,Face()) && b.Did(Gedaan::Race,Face()) && b.All()==2 && b.fresh,"a sticker for the first time only");
    Gedaan c; c.Unpack(b.Pack()+" later:1.2.3 nogiets"); Check(c.All()==2 && c.stickers[Gedaan::Hug].with==f && c.newest==Gedaan::Race && c.fresh && c.stickers[Gedaan::Hug].order==1,"it is the same after a save");
    Check(c.Pack()==b.Pack()+" later:1.2.3 nogiets","and what a newer game had put in it stays"); c.fresh=false; Gedaan d; d.Unpack(c.Pack()); Check(!d.fresh && d.All()==2,"looked at"); d.Unpack(""); Check(!d.All(),"an old save has none");
    std::mt19937 dice{9}; for(int n=0;n<4000;n++) { std::string s=c.Pack(); for(int k=0;k<4;k++) s[dice()%s.size()]=char(32+dice()%95); Gedaan e; e.Unpack(s); Gedaan g; g.Unpack(e.Pack()); const bool good=g.All()==e.All() && e.All()<=Gedaan::Many; Check(good,"damaged and still a book"); if(!good) break; }
    for(int i=0;i<Gedaan::Many;i++) for(int j=0;j<i;j++) Check(std::string(Gedaan::Of(i).id)!=Gedaan::Of(j).id,"every sticker has its own name");
    SAY("book: %d stickers, %zu letters in the save when it is full\n",int(Gedaan::Many),[]{ Gedaan full; for(int i=0;i<Gedaan::Many;i++) full.Did(i,Face()); return full.Pack().size(); }());
}
static void Hiding()
{
    for(int run=0;run<2;run++) {
        Fair2 f; f.p.side[0].g.Teleport(FieldX,FieldY,0.); f.p.side[1].g.Teleport(FieldX+2.,FieldY,0.); f.Begin(Fun::Hide,FieldX,FieldY);
        const double away[2][2]={{FieldX+31.,FieldY-22.},{FieldX-27.,FieldY-19.}}; double farthest=0.; bool dressed=false,peeks=false; int most=0;
        for(int n=0;n<int(420*120) && f.r.round.id;n++) {
            const int it=f.r.round.lead,he=1-it; auto& a=f.p.side[it]; auto& b=f.p.side[he]; const bool plays=f.r.round.phase==Phase::Plays;
            const double* to=run?nullptr:away[he];
            if(run) f.Run(he,FieldX+400.,FieldY+40.);                             // he runs off as far as he can
            else if(std::hypot(b.g.Player().x-to[0],b.g.Player().y-to[1])>1.5 && !plays) f.Run(he,to[0],to[1]); else { b.c.go=0.; b.c.boost=false; if(b.g.romp.Hiding() && b.g.romp.guise==Guise::None && n%60==0) b.c.use=true; }
            if(b.g.romp.guise!=Guise::None) dressed=true;
            if(b.g.romp.Hiding()) farthest=std::max(farthest,std::hypot(b.g.Player().x-FieldX,b.g.Player().y-FieldY));
            // He who seeks walks round in circles until the arrow is there.
            if(plays) { most=std::max(most,a.g.romp.hint[size_t(he)]); if(a.g.romp.aim.on) f.Run(it,a.g.romp.aim.x,a.g.romp.aim.y); else f.Run(it,FieldX+14.*std::cos(f.p.t*.2),FieldY+14.*std::sin(f.p.t*.2),false,false); } else a.c.go=0.;
            if(a.g.romp.Counts() && a.g.romp.Age()>.7 && a.g.Player().speed>1.) peeks=true;
            f.Step();
        }
        if(!run) { Check(dressed,"he hides as something"); Check(most>=3,"whoever is not found is given away bit by bit"); }
        Check(!peeks,"whoever counts stands still"); Check(f.counts[int(Romp::What::Found)]==4,"both are found"); Check(farthest<80.,"nobody hides on the other side of the island"); Check(!f.r.round.id,"it is over by itself");
        Check(f.p.side[0].g.romp.guise==Guise::None && f.p.side[1].g.romp.guise==Guise::None,"and nobody stays a bush");
        SAY("hide %d: %.0f m away at most, over after %.0f s\n",run,farthest,f.p.t);
    }
}
static void Dashing()
{
    // On foot against each other, one of them slower: he comes closer, and both arrive.
    Fair2 f; f.p.side[0].g.Teleport(FieldX,FieldY,0.); f.p.side[1].g.Teleport(FieldX,FieldY+3.,0.); f.Begin(Fun::Dash,FieldX+260.,FieldY+20.); double most=0.; bool early=false;
    for(int n=0;n<int(200*120) && f.r.round.id;n++) {
        for(int i=0;i<2;i++) { f.Run(i,FieldX+260.,FieldY+20.,false,i==0); if(i==1) f.p.side[i].c.go=.9; }
        if(f.r.round.phase==Phase::Plays) most=std::max(most,f.p.Apart()); else if(f.r.round.phase==Phase::Ready && f.p.side[0].g.Player().speed>1.5) early=true;
        f.Step();
    }
    Check(!early,"nobody starts before the lamps"); Check(f.counts[int(Romp::What::Arrives)]==4,"both arrive"); SAY("dash: at most %.0f m apart, over after %.0f s\n",most,f.p.t);
}

static void Rounds()
{
    using R=Referee;
    { // Tag: only whoever is it can tag, not at once back, and nobody stays it because somebody goes home.
        R r; uint32_t t=1000; const int all=7;
        Check(r.Ask(0,int(Fun::Tag),0,1.,2.,3.,t,all) && r.round.phase==Phase::Asks,"he asks"); Check(!r.Ask(1,int(Fun::Dash),0,0.,0.,0.,t,all),"one game at a time");
        r.Says(1,r.round.id,true,t,all); Check(r.round.phase==Phase::Asks,"the third has not answered yet"); r.Says(2,r.round.id,true,t,all);
        Check(r.round.phase==Phase::Ready && r.round.lead==0,"everybody in: off it goes"); t+=4600; r.Tick(t,all); Check(r.round.phase==Phase::Plays,"it plays");
        r.Point(1,r.round.id,1,2,t); Check(r.round.lead==0,"only whoever is it"); r.Point(0,r.round.id,1,1,t); Check(r.round.lead==1 && r.round.points[0]==1,"tagged");
        r.Point(1,r.round.id,1,0,t+500); Check(r.round.lead==1,"not at once back"); r.Point(1,r.round.id,1,0,t+2600); Check(r.round.lead==0,"but a moment later");
        r.Gone(0,t+3000); Check(r.round.phase==Phase::Plays && r.round.lead!=0 && r.round.Has(r.round.lead),"somebody else is it when he goes"); r.Gone(1,t+3100); Check(r.round.phase==Phase::Over,"alone it is over");
        r.Tick(t+13000,4); Check(!r.round.id,"and gone"); }
    { // Hide and seek: whoever asks hides first, and everybody seeks once.
        R r; uint32_t t=5; const int all=3; r.Ask(1,int(Fun::Hide),0,0.,0.,0.,t,all); r.Says(0,r.round.id,true,t,all); Check(r.round.lead==0 && r.round.phase==Phase::Ready,"the other one counts first");
        r.Point(0,r.round.id,1,1,t); Check(!r.round.done,"not while he counts"); t+=14100; r.Tick(t,all); r.Point(1,r.round.id,1,0,t); Check(!r.round.done,"he who hides finds nobody"); r.Point(0,r.round.id,1,1,t); r.Tick(t,all); Check(r.round.done==2 && r.round.lead==0,"found: they laugh about it first"); t+=3600; r.Tick(t,all);
        Check(r.round.lead==1 && r.round.phase==Phase::Ready && !r.round.done && r.round.turn==1,"found: the other way round"); t+=14100; r.Tick(t,all); t+=171000; r.Tick(t,all); Check(r.round.phase==Phase::Over,"nobody found: over by itself"); }
    { // Who is there first: the others get time to arrive.
        R r; uint32_t t=0xffffff00u; const int all=3; r.Ask(0,int(Fun::Dash),4,100.,0.,0.,t,all); r.Says(1,r.round.id,true,t,all); t+=6100; r.Tick(t,all); Check(r.round.phase==Phase::Plays,"the clock may go round");
        r.Point(1,r.round.id,1,0,t+1000); Check(r.round.points[1]==1 && int32_t(r.round.till-(t+1000))==40000,"first"); r.Point(0,r.round.id,1,0,t+9000); r.Tick(t+9000,all); Check(r.round.points[0]==2 && r.round.phase==Phase::Over,"second, and over"); }
    { R r; r.Ask(0,int(Fun::Ball),0,0.,0.,0.,9,1); r.Tick(9+16001,1); Check(!r.round.id,"nobody else: nothing"); r.Ask(0,int(Fun::Ball),0,0.,0.,0.,9,3); r.Says(1,r.round.id,false,9,3); Check(!r.round.id,"the other one does not want to"); }
    // Over a line with 120 ms and five percent lost: everybody has the same game, and nothing is counted twice.
    World w; w.net.delay=.12; w.net.jitter=.02; w.net.loss=.05; for(int i=0;i<3;i++) w.Add().link->Join(Sky()); w.Run(2.);
    const auto tell=[&](int who,Say say,int k,int m,uint32_t n=0) { Event e; e.say=say; e.k=uint8_t(k); e.m=uint8_t(m); e.n=n; e.x=10.; w.kids[size_t(who)].link->Tell(e); };
    const auto game=[&](int i)->const Round& { return w.kids[size_t(i)].link->round; };
    tell(0,Say::Play,int(Fun::Tag),0); w.Run(1.); Check(game(1).id && game(1).phase==Phase::Asks && game(2)==game(1) && std::abs(game(1).x-10.)<.01,"both others are asked");
    tell(1,Say::Yes,game(1).id,1); tell(2,Say::Yes,game(2).id,1); w.Run(6.); Check(game(0).phase==Phase::Plays && game(0).Count()==3 && game(2)==game(0),"all three play");
    const int slot1=w.kids[1].link->slot; tell(0,Say::Point,game(0).id,1,uint32_t(slot1)); w.Run(1.); Check(game(2).lead==slot1 && game(2).points[size_t(w.kids[0].link->slot)]==1,"the tag counts once, for everybody");
    w.kids[1].link->Leave(); w.Run(1.); Check(game(0).lead!=slot1 && game(0).Count()==2,"whoever is it goes home: the game goes on");
    SAY("rounds: ok\n");
}

int main(int count,char** words)
{
    const auto on=[&](const char* name) { if(count<2) return true; for(int i=1;i<count;i++) if(!std::strcmp(words[i],name)) return true; return false; };
    if(on("codec")) Codec();
    if(on("coming")) Coming();
    if(on("others")) Others();
    static constexpr double Lines[6][5]={{.0005,.001,0.,40.,.25},{.0005,.004,.05,40.,.45},{.04,.006,.05,40.,.45},{.12,.015,.05,40.,.45},{.0005,.002,.02,6.,.1},{.002,.004,.01,85.,.6}};
    for(int i=0;i<6;i++) if(const std::string name="smooth"+std::to_string(i); on(name.c_str())) Smooth(Lines[i][0],Lines[i][1],Lines[i][2],Lines[i][3],Lines[i][4]);
    if(on("news")) News();
    if(on("together")) Together();
    if(on("friends")) Friends();
    if(on("pieces")) Pieces();
    if(on("races")) RaceDay(-1); else for(int i=0;i<6;i++) if(on(("races"+std::to_string(i)).c_str())) RaceDay(i);
    if(on("playing")) Playing();
    if(on("rounds")) Rounds();
    if(on("tagging")) Tagging();
    if(on("hiding")) Hiding();
    if(on("fighting")) Fighting();
    if(on("book")) Booking();
    if(on("dashing")) Dashing();
    if(on("nonsense")) Nonsense(400,false);
    if(on("sealed")) Nonsense(400,true);
    if(on("hands")) Hands();
    if(on("words")) Talking();
    if(on("chest")) Chest();
    if(on("load")) {
        World w; for(int i=0;i<8;i++) { auto& k=w.Add(); k.does=[](double t,State& s) { s.mode=Mode::Ride; s.x=t; s.dog.on=true; s.things=1; }; k.link->Join(Sky()); }
        w.Run(3.); w.net.bytes=w.net.packets=0; w.Run(10.);
        SAY("eight children: %.0f kB a second in all, %.0f packets\n",double(w.net.bytes)/1.e4,double(w.net.packets)/10.); Check(w.net.bytes<1000*10*400,"that is little for a home network");
    }
    if(Bad) { std::printf("%d FAILED\n",Bad); return 1; }
    for(int i=1;i<count;i++) if(!std::strstr("codec coming others smooth0 smooth1 smooth2 smooth3 smooth4 smooth5 news together friends pieces races races0 races1 races2 races3 races4 races5 playing rounds tagging hiding fighting dashing hands words chest book nonsense sealed load",words[i])) { std::printf("no such part: %s\n",words[i]); return 1; }
    std::printf("PASS samen\n");
    return 0;
}
