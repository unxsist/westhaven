// The hidden director and his stories (IslandRegie.h), without the engine: every story from its beginning to its end with a child who plays along,
// with one who walks away, and with two over a line that loses packets; what stays in the save; and a robot who wanders about for hours, to
// measure how long there is between two, how many different ones he gets, how often one begins where he can see it, and that none of them ever harms.
//   VERRASSING_UREN=6 how long every robot goes on      VERRASSING_ZAAD=1 their dice
#include "IslandSim.h"
#include "WonderWereld.h"
#include "IslandRegieSpeler.h"
#include "IslandSamen.h"
#include "IslandShape.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <string>
using namespace island;
using Tale=regie::Story;

static std::atomic<int> Bad=0;
static void Check(bool good,const std::string& what) { if(!good) { std::printf("FAILED: %s\n",what.c_str()); std::fflush(stdout); Bad++; } }
#define SAY(...) do { std::printf(__VA_ARGS__); std::fflush(stdout); } while(0)
constexpr double Pi=3.14159265358979;
static const char* Name(Tale s) { const auto* q=regie::ScriptOf(s); return q?q->name:"-"; }

struct Dice { uint64_t s; explicit Dice(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); } uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; } double R() { return double(Next()>>11)/9007199254740992.; } double R(double a,double b) { return a+(b-a)*R(); } bool Chance(double p) { return R()<p; } };

static bool Late1(Tale s) { return s==Tale::Star || s==Tale::Market || s==Tale::Moon || s==Tale::Fireflies || s==Tale::Sheep; }
static bool Told(int k) { const auto* q=regie::ScriptOf(Tale(k)); return q && q->fits; }          // the director may begin it
// For the geese: he flies round and round, for as long as they like.
static void Round(Game& g,double x,double y,double t) { const double w=22./70.,b=w*t; Pose& p=g.fleet[size_t(g.active)]; p.x=x+70.*std::cos(b); p.y=y+70.*std::sin(b); p.z=std::max(0.,Terrain(p.x,p.y))+70.; p.yaw=b+Pi*.5; p.speed=22.; p.vz=0.; p.pitch=p.bank=0.; g.airborne=true; }
// Somewhere on the island where this story can begin: he is put down here and there until it fits.
static bool Set(Game& g,Tale s,Dice& d,int tries=400)
{
    g.weather.Set(Climate::Sunny,Late1(s)?21.:11.); const bool sea=s==Tale::Duck || s==Tale::Whale || s==Tale::Tail;
    for(int n=0;n<tries;n++) {
        double x=d.R(-1340.,900.),y=d.R(-90.,1180.); if(n%3==1) { x=d.R(-3000.,4200.); y=d.R(-2400.,3500.); }
        const double z=Terrain(x,y); if(z<.8 || z>60.) continue;
        if(sea) { bool near=false; for(int k=0;k<12;k++) near|=Terrain(x+70.*std::cos(k*.5236),y+70.*std::sin(k*.5236))<-1.; if(!near) continue; }
        if(s==Tale::Geese) { g.SetActiveForTest(Aircraft); Round(g,x,y,0.); for(int i=0;i<180;i++) { g.Step({},1./60.); Round(g,x,y,i/60.); g.regie.moments.clear(); } g.regie.look=g.Player().yaw; if(g.regie.Begin(g,s)) return true; continue; }
        if(g.Obstructed(x,y,z+.1,.6)) continue;
        g.SetActiveForTest(Foot); g.Teleport(x,y,d.R(-Pi,Pi)); if(g.active!=Foot || g.Swimming()) continue;
        for(int k=0;k<6;k++) { g.regie.look=g.fleet[Foot].yaw=k*Pi/3.; if(g.regie.Begin(g,s)) return true; }
    }
    return false;
}
// ---------------------------------------------------------------- every story by itself
static void Rules()
{
    // What is saved comes back, and nonsense does no harm.
    { Regie r; r.day=20261223; r.tonight=0x1000000000006ull; r.gifts=5u; r.seen[1]=3; r.seen[6]=250; r.sky={0,3,7}; Regie q; q.Load(r.Save()); Check(q.day==r.day && q.tonight==r.tonight && q.gifts==r.gifts && q.seen==r.seen && q.sky==r.sky,"what stays is saved and comes back");
      std::mt19937 dice(4); for(int n=0;n<4000;n++) { std::string s=r.Save(); for(int k=0;k<1+int(dice()%6);k++) s[dice()%s.size()]=char(32+dice()%90); if(dice()%3==0) s.resize(dice()%s.size()); Regie w; w.Load(s); Check(w.sky.size()<=24 && w.gifts<(1u<<int(Regie::Gift::Count)),"a damaged save does no harm"); } }
    for(int k=1;k<regie::Stories;k++) Check(regie::ScriptOf(Tale(k))!=nullptr,"every story has a script");
    for(int k=0;k<int(regie::Model::Count);k++) Check(k==0 || std::strlen(regie::ModelName(regie::Model(k)))>1,"every model has a name");
    for(int k=0;k<8;k++) { const auto& p=regie::SkyOf(k); for(const auto& l:p.lines) Check(l.a>=0 && l.b>=0 && size_t(l.a)<p.stars.size() && size_t(l.b)<p.stars.size(),"the lines of a picture in the sky join its stars"); }
    // Nothing by itself while nobody asks the director to lead.
    { auto g=std::make_unique<Game>(); g->regie.rest=0.; for(int n=0;n<60*30;n++) g->Step({},1./30.); Check(g->regie.happened==0 && !g->regie.mine.On(),"without leave he lets nothing begin"); }
}
struct Result { double span=0.; int pressed=0; double rode=0.; int phases=0; bool gift=false; size_t props=0,actors=0,glims=0; std::string trail; };
static Result Tell(Game& g,Dice& d,int mood,double most=700.)
{
    // mood 0: he plays along; 1: he stands still and looks; 2: he goes home at once; 3: he drives through it with a car
    Result out; RegieKid kid; kid.sulks=mood!=0; Control c; const double dt=1./60.; int phase=-1; const Tale s=g.regie.mine.what; const double begun=g.regie.clock; const uint64_t before=g.regie.gifts; Pose& me=g.fleet[Foot]; double fall=0.; const double hx=me.x,hy=me.y; (void)hx; (void)hy; const double cx=g.regie.mine.x,cy=g.regie.mine.y;
    for(double t=0.;t<most && g.regie.mine.On();t+=dt) {
        kid.Play(g,c,dt);
        if(mood==2 && s!=Tale::Geese) { c=Control(); c.go=1.; c.boost=true; c.viewYaw=std::atan2(me.y-g.regie.mine.y,me.x-g.regie.mine.x); if(t>20. && std::hypot(me.x-g.regie.mine.x,me.y-g.regie.mine.y)<310.) g.Teleport(me.x>0.?me.x-900.:me.x+900.,me.y,me.yaw); }
        if(s==Tale::Geese && (mood==0 || t<20.)) Round(g,cx,cy,3.+t);
        const Pose was=g.fleet[Foot]; const bool rode=g.regie.Busy(); g.Step(c,dt); c=Control(); const regie::Act& a=g.regie.mine;
        if(a.On() && a.phase!=phase) { phase=a.phase; out.phases++; out.trail+=" "+std::to_string(phase)+"@"+std::to_string(int(g.regie.clock-begun)); }
        out.props=std::max(out.props,g.regie.scene.props.size()); out.actors=std::max(out.actors,g.regie.scene.actors.size()); out.glims=std::max(out.glims,g.regie.scene.glims.size());
        for(const auto& p:g.regie.scene.props) if(!std::isfinite(p.x+p.y+p.z+p.yaw+p.pitch+p.roll+p.size+p.squash+p.wide+p.glow) || p.squash<-.5 || p.size>400.) { Check(false,std::string("a prop out of its mind in ")+Name(s)+": "+regie::ModelName(p.what)); return out; }
        if(rode && g.regie.Busy()) { const double v=std::hypot(me.x-was.x,me.y-was.y,me.z-was.z)/dt; fall=std::max(fall,v); }
        g.regie.moments.clear();
    }
    Check(fall<75.,std::string("no jumps while it carries him: ")+Name(s)+" "+std::to_string(fall));
    out.span=g.regie.clock-begun; out.pressed=kid.pressed; out.rode=kid.rode; out.gift=g.regie.gifts!=before; return out;
}
static const int One=std::getenv("VERRASSING_EEN")?std::atoi(std::getenv("VERRASSING_EEN")):0;          // only this story
static std::mutex Mouth;
static void Plays(int only)
{
    Dice d(uint64_t(only)*77u+5u); int count=0;
    for(int k=1;k<regie::Stories;k++) for(int mood=0;mood<3;mood++) {
        if((only>=0 && (k-1)%3!=only) || !Told(k) || (One && k!=One)) continue;
        for(int round=0;round<(mood==0?2:1);round++) {
            auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,Tale(k),d)) { Check(false,std::string("no place for ")+Name(Tale(k))); continue; }
            const regie::Act a=g->regie.mine; const Pose p=g->Player(); const double off=std::remainder(std::atan2(a.y-p.y,a.x-p.x)-g->regie.look,2.*Pi),far=std::hypot(a.x-p.x,a.y-p.y);
            const Result r=Tell(*g,d,mood); count++;
            SAY("%-9s mood %d at %6.0f %6.0f, %3.0f m, %+4.0f deg: %3.0f s, pressed %2d, rode %2.0f s, %s, at most %zu things %zu people %zu lamps;%s\n",Name(Tale(k)),mood,a.x,a.y,far,off*180./Pi,r.span,r.pressed,r.rode,r.gift?"brought something home":"-",r.props,r.actors,r.glims,r.trail.c_str());
            Check(!g->regie.mine.On(),std::string("it ends: ")+Name(Tale(k)));
            if(mood==0) { Check(r.gift,std::string("and it brings something home: ")+Name(Tale(k))); Check(r.span>28. && r.span<520.,std::string("in one to five minutes or a little more: ")+Name(Tale(k))); if(regie::ScriptOf(Tale(k))->seats && Tale(k)!=Tale::Market) Check(r.rode>12.,std::string("he rode: ")+Name(Tale(k))); }
            else Check(r.span<420.,std::string("nobody is kept waiting: ")+Name(Tale(k)));
            const Pose& q=g->Player(); Check(std::isfinite(q.x+q.y+q.z) && (g->active==Foot || Tale(k)==Tale::Geese) && !g->regie.Busy(),std::string("he stands on his feet again: ")+Name(Tale(k)));
            for(int n=0;n<60*12;n++) g->Step({},1./60.);
            const Pose& e=g->Player(); Check(e.z>=Terrain(e.x,e.y)-1.7 || Tale(k)==Tale::Geese,std::string("on the ground: ")+Name(Tale(k)));
        }
    }
    SAY("played: %d stories\n",count);
}

// Every story at many places in the real world, for whoever wants to know (Verrassing veel): can he always do it?
static void Often(int only,int rounds)
{
    for(int k=1;k<regie::Stories;k++) {
        if(k%6!=only || !Told(k) || (One && k!=One)) continue; Dice d(uint64_t(k)*991u+17u); int good=0,none=0; double longest=0.; std::string bad;
        for(int round=0;round<rounds;round++) {
            auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,Tale(k),d)) { none++; continue; }
            const regie::Act a=g->regie.mine; const Pose p=g->Player(); const Result r=Tell(*g,d,0); longest=std::max(longest,r.span); if(r.gift) good++; else bad+=" "+std::to_string(int(p.x))+","+std::to_string(int(p.y))+">"+std::to_string(int(a.x))+","+std::to_string(int(a.y))+" (ended at "+std::to_string(int(g->Player().x))+","+std::to_string(int(g->Player().y))+", pressed "+std::to_string(r.pressed)+";"+r.trail+")"; }
        std::scoped_lock l(Mouth); SAY("often: %-13s %2d of %2d good, %d without a place, at most %3.0f s;%s\n",Name(Tale(k)),good,rounds-none,none,longest,bad.c_str()); Check(good>=(rounds-none)*.85,std::string("nearly always he can do it: ")+Name(Tale(k)));
    }
}

// ---------------------------------------------------------------- the fish in the sky swim round him, never before his lens; and they do not come along to somewhere else
static void Fishes()
{
    const auto count=[](const Game& g) { int n=0; for(const auto& p:g.regie.scene.props) n+=p.what==regie::Model::Fish; return n; };
    double least=1.e9,big=0.,leap=0.; long looked=0,shown=0; Dice d(77u);
    for(int way=0;way<5;way++) {
        // Walking about while he looks round, standing still, in a car, with his own eyes, and with the lens pushed right behind him by a wall.
        auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,Tale::SkyFish,d)) { Check(false,"a place for the fish"); continue; }
        if(way==2) g->SetActiveForTest(Rally); std::vector<regie::V> was; Control c; double turn=g->regie.look;
        for(int n=0;n<60*34 && g->regie.mine.On();n++) {
            c=Control(); if(way!=1) turn+=(way==0?.9:.35)/60.; c.viewYaw=g->regie.look=turn; if(way==0 || way==3) c.go=std::sin(n*.01)>-.3?1.:0.; if(way==2) { c.go=n%400<220?.6:0.; c.steer=.5*std::sin(n*.02); }
            if(way>=3) { const Pose& p=g->Player(); const double back=way==3?0.:1.6; g->regie.sees=true; g->regie.lens={p.x-back*std::cos(turn),p.y-back*std::sin(turn),p.z+1.3}; }
            const regie::V eye=g->regie.Lens(*g); const Pose me0=g->Real(); (void)me0; g->Step(c,1./60.); g->regie.moments.clear(); const Pose me=g->Real(); const regie::V e=g->regie.sees?eye:g->regie.Lens(*g); if(!g->regie.mine.On()) break;
            const double hx=me.x-e.x,hy=me.y-e.y,hz=me.z+.9-e.z,l2=std::max(1.e-6,hx*hx+hy*hy+hz*hz); std::vector<regie::V> now;
            for(const auto& p:g->regie.scene.props) if(p.what==regie::Model::Fish && p.size>.02) {
                const double u=std::clamp(((p.x-e.x)*hx+(p.y-e.y)*hy+(p.z-e.z)*hz)/l2,0.,1.),far=std::hypot(p.x-e.x-u*hx,p.y-e.y-u*hy,p.z-e.z-u*hz); least=std::min(least,far); looked++;
                big=std::max(big,p.size*.72/std::hypot(p.x-e.x,p.y-e.y,p.z-e.z)*std::max(3.5,std::sqrt(l2))/1.35); shown+=std::cos(std::atan2(p.y-e.y,p.x-e.x)-turn)>.8 && far<14.; now.push_back({p.x,p.y,p.z});
            }
            if(way==1 && n>400 && was.size()==now.size()) for(size_t k=0;k<now.size();k++) leap=std::max(leap,std::hypot(now[k].x-was[k].x,now[k].y-was[k].y,now[k].z-was[k].z)); was=now;
        }
    }
    SAY("fish: %ld looked at, never nearer than %.2f m to the line from the lens to him, at most %.0f%% of his size on the screen, %.0f%% of them in the picture, at most %.2f m in one step while he stands still\n",looked,least,big*100.,100.*double(shown)/double(std::max(1l,looked)),leap);
    Check(looked>20000,"there are fish to look at"); Check(least>4.,"no fish within four metres of the line from the lens to him"); Check(big<1.,"none bigger than he is"); Check(double(shown)>.08*double(looked),"and he still sees them");
    // He jumps away over the map: gone at once, there and here. And when something else begins they swim on.
    for(int way=0;way<2;way++) {
        auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,Tale::SkyFish,d)) { Check(false,"a place for the fish"); continue; }
        for(int n=0;n<60*12;n++) g->Step({},1./60.); Check(count(*g)>20,"they swim round him"); int n=0;
        if(way==0) { const Pose p=g->Player(); g->Teleport(p.x>0.?p.x-700.:p.x+700.,p.y,p.yaw); for(;n<60*20 && (g->regie.mine.On() || count(*g));n++) g->Step({},1./60.); Check(n<=2,"he is somewhere else: no fish there any more"); }
        else { for(;n<60*30 && (g->regie.mine.On() || count(*g));n++) { g->toybox.open=true; g->Step({},1./60.); } Check(n<60*11,"something else begins: they swim on"); }
        SAY("fish: %s: gone after %.1f s\n",way?"something else begins":"he jumped away",n/60.);
    }
    // And every other story too: whoever jumps away has not a piece of it with him.
    for(int k=1;k<regie::Stories;k++) {
        if(!Told(k) || Tale(k)==Tale::Geese) continue; auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,Tale(k),d)) continue; for(int n=0;n<200;n++) g->Step({},1./60.);
        const Pose p=g->Player(); g->Teleport(p.x>0.?p.x-900.:p.x+900.,p.y,p.yaw); for(int n=0;n<3;n++) g->Step({},1./60.); Check(!g->regie.mine.On(),std::string("it does not come along: ")+Name(Tale(k)));
    }
}

// Vader Jakob: thirty-two notes, four voices, each of them once. Slow pictures and fast ones, and while somebody claps along.
static void Canon()
{
    Dice d(41u);
    for(const double hz:{20.,30.,60.,144.}) for(int claps=0;claps<2;claps++) {
        auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,Tale::Choir,d)) { Check(false,"a place for the choir"); continue; }
        for(int k=0;k<4;k++) g->regie.Deed(*g,g->regie.mine,k); int notes=0,sings=0; g->regie.moments.clear();
        for(int n=0;n<int(40.*hz) && g->regie.mine.On();n++) {
            if(claps && n%int(hz*.7)==0) g->regie.Tap(*g,g->regie.mine); g->Step({},1./hz); if(g->regie.mine.phase==1) sings++;
            for(const auto& m:g->regie.moments) notes+=m.what==regie::Hear::Note; g->regie.moments.clear();
        }
        SAY("choir: %3.0f pictures a second%s: %d notes in %.1f s\n",hz,claps?", with claps":"",notes,sings/hz); Check(sings>20.*hz,"the choir sings"); Check(notes==128,"every note of the canon once: "+std::to_string(notes));
    }
}

// ---------------------------------------------------------------- two of them, over a line that is late and loses
static void Two(int only)
{
    using namespace island::samen;
    struct Late { double at; Where from,to; std::vector<uint8_t> what; };
    constexpr Where House{0xc0a80105u,samen::Port};
    for(int k=1;k<regie::Stories;k++) {
        if((only>=0 && (k-1)%3!=only) || !Told(k) || (One && k!=One) || Tale(k)==Tale::Geese) continue;
        std::vector<Late> line; std::mt19937 dice(uint32_t(k)*13u+3u); double now=10.; const auto part=[&] { return std::uniform_real_distribution<double>(0.,1.)(dice); };
        Hub hub(42u); const auto post=[&](const Where& f,const Where& t,const uint8_t* q,int n) { if(part()<.05) return; line.push_back({now+.012+.03*part(),f,t,std::vector<uint8_t>(q,q+n)}); };
        hub.send=[&](const Where& t,const uint8_t* q,int n) { post(House,t,q,n); };
        struct Side { std::unique_ptr<Link> link; Where at; std::unique_ptr<Game> g; Control c; RegieKid kid; }; std::vector<Side> s(2);
        Dice d(uint64_t(k)*31u+9u);
        for(int i=0;i<2;i++) { s[size_t(i)].link=std::make_unique<Link>(uint32_t(1000+i*77)); s[size_t(i)].at=Where{0xc0a80114u+uint32_t(i),uint16_t(50000+i)}; s[size_t(i)].link->stamp=77; const Where me=s[size_t(i)].at; s[size_t(i)].link->send=[&,me](const Where& t,const uint8_t* q,int n) { post(me,t.ip==AllOfThem?House:t,q,n); }; s[size_t(i)].link->Join(Sky()); s[size_t(i)].g=std::make_unique<Game>(); }
        const auto tell=[](const Game& g) { Company::Friend f; const Pose& p=g.Player(); f.here=true; f.rides=g.active!=Foot; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; f.vx=p.speed*std::cos(p.yaw); f.vy=p.speed*std::sin(p.yaw); f.held=0.; f.solid=0.; return f; };
        double next=0.; bool leave=false; int bad=0; double worst=0.; int seats=0; double both=0.;
        const auto run=[&](double seconds,bool play) {
            for(const double until=now+seconds;now<until;) {
                now+=.004;
                for(size_t i=0;i<line.size();) if(line[i].at<=now) { const Late l=std::move(line[i]); line[i]=std::move(line.back()); line.pop_back(); if(l.to==House) hub.Hear(l.from,l.what.data(),int(l.what.size()),now); else for(auto& q:s) if(q.at==l.to) q.link->Hear(l.from,l.what.data(),int(l.what.size()),now); } else i++;
                hub.Tick(now); for(auto& q:s) { State st; const bool due=q.link->Due(now); q.link->Tick(now,due?&st:nullptr); }
                if(now<next) continue;
                next=now+1./60.-.002;
                for(int i=0;i<2;i++) {
                    Side& q=s[size_t(i)]; Game& g=*q.g; Carry(g.words,*q.link,now); q.link->news.clear(); g.company.all.fill(Company::Friend()); const Side& o=s[size_t(1-i)]; if(q.link->In() && o.link->In()) g.company.all[size_t(o.link->slot)]=tell(*o.g);
                    if(play) q.kid.Play(g,q.c,1./60.,i); else q.c=Control();
                    g.Step(q.c,1./60.); g.regie.moments.clear();
                }
                const Regie &a=s[0].g->regie,&b=s[1].g->regie; if(a.Busy() && b.Busy()) { both+=1./60.; if(!leave && a.part.seat==b.part.seat && a.aboard>1. && b.aboard>1.) seats++; }
                for(int i=0;i<2;i++) { const Regie &m=s[size_t(i)].g->regie,&o=s[size_t(1-i)].g->regie; if(!m.mine.On()) continue; const auto* t=o.ActOf(m.self); if(!t || t->id!=m.mine.id || t->phase!=m.mine.phase) continue;
                    for(int n=0;n<regie::Numbers;n++) if(std::abs(t->v[size_t(n)]-m.mine.v[size_t(n)])<6.) worst=std::max(worst,std::abs(t->v[size_t(n)]-m.mine.v[size_t(n)])); if(t->what!=m.mine.what || std::abs(t->x-m.mine.x)>30.) bad++; }
            }
        };
        run(3.,false); Check(s[0].link->In() && s[1].link->In(),"they play together");
        const int lead=k%2; Game &g=*s[size_t(lead)].g,&h=*s[size_t(1-lead)].g; g.regie.dice=uint32_t(d.Next())|1u;
        if(!Set(g,Tale(k),d)) { Check(false,std::string("no place for two for ")+Name(Tale(k))); continue; }
        h.weather=g.weather; { const Pose p=g.Player(); h.Teleport(p.x+2.,p.y+1.,p.yaw); }
        run(1.2,false); { const auto* t=h.regie.ActOf(g.regie.self); Check(t && t->what==Tale(k),std::string("both see it begin: ")+Name(Tale(k))); }
        const double begun=now; for(int n=0;n<260 && (g.regie.mine.On() || h.regie.mine.On());n++) {
            run(2.,true);
            // Halfway one of them goes home: the other one goes on with it.
            if(k==int(Tale::Market) && !leave && now-begun>40.) { leave=true; s[size_t(lead)].link->Leave(); run(4.,true); Check(h.regie.mine.On() && h.regie.mine.what==Tale(k),"whoever stays goes on with it"); }
        }
        const bool mine1=g.regie.gifts!=0u,his=h.regie.gifts!=0u;
        SAY("two: %-9s %3.0f s, pressed %d and %d, together on board %.0f s, numbers differ at most %.2f, brought home by %s\n",Name(Tale(k)),now-begun,s[0].kid.pressed,s[1].kid.pressed,both,worst,mine1 && his?"both":mine1?"the first":his?"the second":"nobody");
        Check(!g.regie.mine.On() && !h.regie.mine.On(),std::string("it ends for both: ")+Name(Tale(k))); Check(bad==0,"the same on both screens"); Check(his,std::string("the friend brings something home too: ")+Name(Tale(k))); if(!leave) Check(mine1,std::string("and so does he: ")+Name(Tale(k)));
        Check(seats==0,std::string("never on the same seat: ")+Name(Tale(k)));
        if(regie::ScriptOf(Tale(k))->seats && Tale(k)!=Tale::Market) Check(both>8.,std::string("they ride together: ")+Name(Tale(k)));
    }
}

// ---------------------------------------------------------------- hours on end
struct Sum { std::mutex door; int begun=0,sight=0,joined=0,ignored=0; std::vector<double> gaps; std::map<std::string,int> names; double hours=0.; } All;
static void Total()
{
    std::sort(All.gaps.begin(),All.gaps.end()); const auto at=[&](double q) { return All.gaps.empty()?0.:All.gaps[size_t(q*double(All.gaps.size()-1))]/60.; };
    SAY("together %.1f hours: %d began, %.1f an hour; between two %.1f / %.1f / %.1f min; %d different; in sight %d of %d; joined %d, passed by %d without harm\n",All.hours,All.begun,All.begun/All.hours,at(0.),at(.5),at(1.),int(All.names.size()),All.sight,All.begun,All.joined,All.ignored);
    Check(All.begun<20 || All.sight>=All.begun*.94,"nearly all of them begin where he can see them");
    for(const auto& [n,k]:All.names) SAY("  %s %d",n.c_str(),k);
    SAY("\n");
}
static void Hours(double hours,uint64_t seed)
{
    Dice d(seed); auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); Control c; const double dt=1./30.; g->regie.leads=true; g->regie.dice=uint32_t(d.Next())|1u; g->regie.today=20261223;
    double hold=0.,ride=d.R(60.,200.),use=5.,quiet=0.,last=-1.,plays=0.; int begun=0,sight=0,joined=0,ignored=0,twice=0; std::map<std::string,int> names; std::vector<double> gaps; std::vector<int> evening; RegieKid kid; bool likes=false; double busyAt=0.; int within=0; std::string log; bool was=false; int kerst=0; double stuck=0.;
    const auto put=[&] { for(int n=0;n<200;n++) { const double x=d.Chance(.55)?d.R(-1340.,900.):d.R(-3000.,4200.),y=x>-1340. && x<900.?d.R(-90.,1180.):d.R(-2400.,3500.); if(Terrain(x,y)>.8 && Terrain(x,y)<140.) { g->Teleport(x,y,d.R(-Pi,Pi)); return; } } };
    put();
    for(double t=0.;t<hours*3600.;t+=dt) {
        // Every two hours a new evening.
        g->regie.today=20261223+int(t/7200.); if(int(t/7200.)!=int((t-dt)/7200.)) evening.clear();
        const Pose& p=g->Player(); c.use=c.jump=c.horn=false; hold-=dt; ride-=dt; use-=dt;
        const bool on=g->regie.mine.On();
        if(on && likes) { Control k; kid.Play(*g,k,dt); if(g->active!=Foot && !g->Hauled()) { c=Control(); c.brake=1.; if(std::abs(p.speed)<.5) { const Pose at=p; g->Teleport(at.x,at.y,at.yaw); if(g->active!=Foot) { g->SetActiveForTest(Foot); g->Teleport(at.x+3.,at.y+3.,at.yaw); } } } else c=k; }
        else {
            if(hold<=0.) { hold=d.R(1.,5.); c=Control(); c.go=d.Chance(.8)?1.:0.; c.steer=g->active==Foot?0.:d.Chance(.5)?0.:d.R(-.7,.7); c.viewYaw=g->active==Foot?std::remainder(c.viewYaw+p.yaw+d.R(-1.,1.),2.*Pi):p.yaw; c.viewYaw=p.yaw+d.R(-1.,1.); c.up=g->Aloft()?(p.z<60.?1.:d.R(-.4,.4)):0.; c.boost=d.Chance(.4); }
            if(ride<=0.) { ride=d.R(90.,320.); if(d.Chance(.45)) { g->SetActiveForTest(Foot); put(); } else { const int m=1+int(d.R()*double(ModelCount()-1)); g->Summon(m); } }
            if(use<=0.) { use=d.R(8.,40.); c.use=true; }
            stuck=std::abs(p.speed)<.3 && c.go>0.?stuck+dt:0.; if(stuck>12.) { stuck=0.; put(); }
        }
        g->regie.look=g->active==Foot?c.viewYaw:p.yaw; g->kerst.look=g->regie.look;
        const int had=g->regie.happened; const auto now0=g->kerst.now.what; g->Step(c,dt); g->regie.moments.clear(); quiet+=dt;
        if(g->regie.happened>had) {
            begun++; if(last>=0.) gaps.push_back(t-last); last=t;
            const bool big=g->kerst.now.what!=now0 && g->kerst.now.what!=Yule::Wonder::None; const regie::Act& a=g->regie.mine; const std::string n=big?"kerst "+std::to_string(int(g->kerst.now.what)):Name(a.what); names[n]++;
            if(big) { kerst++; sight++; } else {
                const Pose q=g->Player(); const double off=std::abs(std::remainder(std::atan2(a.y-q.y,a.x-q.x)-g->regie.look,2.*Pi)),far=std::hypot(a.x-q.x,a.y-q.y); const bool seen=a.what==Tale::Geese || (off<.62 && regie::Sees(*g,a.x,a.y,a.z+3.)); sight+=seen; within+=far<220.;
                if(std::find(evening.begin(),evening.end(),int(a.what))!=evening.end()) twice++; evening.push_back(int(a.what));
                likes=d.Chance(.6); if(likes) joined++; else ignored++;
                // It never begins on a road or on top of somebody.
                Check(far>8. || a.what==Tale::Geese || a.what==Tale::Parade || a.what==Tale::Duck || a.what==Tale::Whale || a.what==Tale::Tail,"not on top of him: "+n);
                char b[160]; std::snprintf(b,sizeof b,"  %5.1f min %-9s %4.0f m %+4.0f deg %s%s\n",t/60.,n.c_str(),far,off*180./Pi,seen?"":"NOT SEEN ",likes?"plays":"goes on"); log+=b;
            }
        }
        if(was && !on) { plays=0.; } was=on; if(on) { plays+=dt; busyAt+=dt; Check(plays<960.,"no story goes on for ever"); if(plays>=960.) break; }
        const Pose& e=g->Player(); if(!std::isfinite(e.x+e.y+e.z) || std::abs(e.x)>9000.) { Check(false,"he is still in the world"); break; }
    }
    std::sort(gaps.begin(),gaps.end()); const auto at=[&](double q) { return gaps.empty()?0.:gaps[size_t(q*double(gaps.size()-1))]/60.; };
    SAY("%s",log.c_str());
    SAY("robot %d, %.1f h: %d began (%d of the big ones of kerst), between two %.1f / %.1f / %.1f min (least, middle, most), %d different, in sight %d of %d, joined %d, passed by %d, twice in an evening %d, %.0f%% of the time something is going on\n",int(seed),hours,begun,kerst,at(0.),at(.5),at(1.),int(names.size()),sight,begun,joined,ignored,twice,100.*busyAt/(hours*3600.));
    for(const auto& [n,k]:names) SAY("  %s %d",n.c_str(),k);
    SAY("\n");
    Check(twice==0,"never twice the same in an evening"); Check(begun==0 || sight>=std::min(begun*.9,begun-1.),"it begins where he can see it"); if(!gaps.empty()) Check(at(0.)>3.5,"with quiet play in between");
    { std::lock_guard<std::mutex> in(All.door); All.begun+=begun; All.sight+=sight; All.joined+=joined; All.ignored+=ignored; All.hours+=hours; All.gaps.insert(All.gaps.end(),gaps.begin(),gaps.end()); for(const auto& [n,k]:names) All.names[n]+=k; }
    if(hours>=1.) Check(double(begun)>=hours*3.,"often enough");
}

// The parts are programs of their own, so that they run side by side: Verrassing (rules and stories), VerrassingSamen (two over the line), VerrassingUren (the robot).
#ifndef DEEL
#define DEEL 1
#endif
int main(int words,char** word)      // vis: only the fish
{
    const char* h=std::getenv("VERRASSING_UREN"); const char* z=std::getenv("VERRASSING_ZAAD"); (void)h; (void)z; (void)words; (void)word;
    const auto side=[](const std::function<void(int)>& f,int n) { std::vector<std::thread> all; for(int k=0;k<n;k++) all.emplace_back(f,k); for(auto& t:all) t.join(); };
    if(DEEL==1 && words>1 && !std::strcmp(word[1],"veel")) { const int n=words>2?std::atoi(word[2]):12; side([n](int k) { Often(k,n); },6); return Bad?1:0; }
    if(DEEL==1) { const bool only=words>1 && !std::strcmp(word[1],"vis"); Rules(); side([only](int k) { if(k==3) { Fishes(); Canon(); } else if(!only) Plays(k); },4); }
    if(DEEL==2) side([](int k) { Two(k); },3);
    // Six children, an hour each, every one at another place with other dice: together six hours. (VERRASSING_UREN: longer.)
    if(DEEL==3) { const double u=h?std::atof(h):1.; const uint64_t first=z?std::strtoull(z,nullptr,10):1u; side([&](int k) { Hours(u,first+uint64_t(k)); },6); Total(); }
    if(Bad) { std::printf("%d failed\n",int(Bad)); return 1; }
    std::printf("PASS  the hidden director, part %d\n",DEEL); return 0;
}
