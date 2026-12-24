// The secrets (IslandGeheim.h) without the engine: that each of them lies somewhere on dry and level ground where he can come on foot, that a child who
// plays along finds every one of them, that the wisp really leads him to the next, that a friend finds it too, that they do nothing to whoever walks by,
// and what stays in the save. GEHEIM_DEEL=1 where they lie, 2 all of them played, 3 with two over a line that loses packets, 4 the wisp, the feast and the save.
#include "IslandSim.h"
#include "IslandGeheim.h"
#include "IslandRegieSpeler.h"
#include "IslandSamen.h"
#include "WonderWereld.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>
using namespace island;
static std::atomic<int> Bad=0; static std::mutex Mouth;
static void Check(bool good,const std::string& what) { if(!good) { std::scoped_lock l(Mouth); std::printf("FAILED: %s\n",what.c_str()); std::fflush(stdout); Bad++; } }
#define SAY(...) do { std::scoped_lock l(Mouth); std::printf(__VA_ARGS__); std::fflush(stdout); } while(0)
constexpr double Turn=6.28318530717958648; constexpr int All=66;
static std::shared_ptr<Geheim> Laid;       // where they lie, found out once
static std::string Name(int k) { const auto& q=Laid->spots[size_t(k)]; return std::string(k<All?Geheim::KindName(q.kind):"feest")+" ("+Geheim::ChainName(q.chain)+", "+std::to_string(k)+")"; }

static void Lies()
{
    auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); const auto t0=std::chrono::steady_clock::now(); double most=0.; std::map<std::string,int> kinds;
    Laid=std::make_shared<Geheim>(); Check(int(Laid->spots.size())==All+Geheim::Chains(),"as many places as there should be");
    for(size_t k=0;k<Laid->spots.size();k++) { const auto a=std::chrono::steady_clock::now(); Laid->Place(*g,int(k)); most=std::max(most,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()); } Laid->placed=Laid->spots.size();
    SAY("laid out in %.0f ms, the slowest %.0f ms\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1000.,most*1000.);
    // Once more: exactly the same.
    { Geheim o; auto h=std::make_unique<Game>(); wonderwereld::Lay(*h); for(size_t k=0;k<o.spots.size();k++) o.Place(*h,int(k)); bool same=true; for(size_t k=0;k<o.spots.size();k++) { const auto &a=o.spots[k],&b=Laid->spots[k]; same&=a.here==b.here && a.x==b.x && a.y==b.y && a.yaw==b.yaw && a.way.size()==b.way.size(); } Check(same,"the same places on every machine"); }
}
static void Listed()
{
    auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); double least=1.e9;
    for(int k=0;k<int(Laid->spots.size());k++) {
        const auto& q=Laid->spots[size_t(k)]; if(!q.here) { Check(false,"no place for "+Name(k)); continue; }
        double away=0.,z=0.,along=0.; int which=0; const bool road=RoadNear(q.x,q.y,60.,away,z,which,along);
        SAY("%2d %-9s %-11s %7.0f %7.0f z %5.1f yaw %4.0f, road at %3.0f m, %2zu more\n",k,k<All?Geheim::KindName(q.kind):"feest",Geheim::ChainName(q.chain),q.x,q.y,q.z,q.yaw*360./Turn,road?away:999.,q.way.size());
        Check(q.z>.6 && std::abs(g->Floor(q.x,q.y,q.z+1.)-q.z)<.4,"on the ground: "+Name(k)); Check(!Reserved(q.x,q.y),"not in the garden or on a quay: "+Name(k));
        for(int j=0;j<k;j++) if(Laid->spots[size_t(j)].here) { const double d=std::hypot(q.x-Laid->spots[size_t(j)].x,q.y-Laid->spots[size_t(j)].y); least=std::min(least,d); Check(d>21.,"not on top of each other: "+Name(k)+" and "+Name(j)); }
    }
    SAY("the nearest two lie %.0f m apart\n",least);
}
static std::unique_ptr<Game> Fresh(int k,double back,double reach=90.)
{
    auto g=std::make_unique<Game>(); wonderwereld::Lay(*g,Laid->spots[size_t(k)].x,Laid->spots[size_t(k)].y,reach); g->weather.Set(Climate::Sunny,k>=All?22.:11.); g->regie.leads=true; g->regie.rest=1.e9; g->regie.geheim=std::make_shared<Geheim>(*Laid); g->SetActiveForTest(Foot);
    const auto& q=Laid->spots[size_t(k)]; for(int n=0;n<24;n++) { const double a=q.yaw+(n%2?-1.:1.)*.26*((n+1)/2),x=q.x+back*std::cos(a),y=q.y+back*std::sin(a),z=Surface(x,y); if(z<.6 || g->Obstructed(x,y,z+.1,.5) || !regie::Walks(*g,x,y,q.x+4.*std::cos(a),q.y+4.*std::sin(a))) continue; g->Teleport(x,y,a+Turn/2.); return g; }
    g->Teleport(q.x+7.*std::cos(q.yaw),q.y+7.*std::sin(q.yaw),q.yaw+Turn/2.); return g;
}
static bool Sane(const Game& g,int k)
{
    for(const auto& p:g.regie.scene.props) if(!std::isfinite(p.x+p.y+p.z+p.yaw+p.pitch+p.roll+p.size+p.squash+p.wide+p.glow) || p.size>60. || p.squash<-.6 || p.squash>3. || p.size<-.5) { Check(false,std::string("a thing out of its mind: ")+regie::ModelName(p.what)+" at "+Name(k)); return false; }
    return true;
}
static std::vector<double> Took(size_t(All),0.);
static void Play(int from,int step)
{
    for(int k=from;k<All;k+=step) {
        if(!Laid->spots[size_t(k)].here) continue;
        auto g=Fresh(k,13.); RegieKid kid; kid.dice=uint32_t(k)*77u+5u; Control c; Regie& r=g->regie; const double dt=1./60.; double t=0.; size_t props=0,moments=0; bool shown=false; std::string trail; int phase=-9; const Pose start=g->Player();
        for(;t<240. && !r.geheim->Found(k);t+=dt) { kid.Play(*g,c,dt); g->Step(c,dt); props=std::max(props,r.scene.props.size()); moments+=r.moments.size(); r.moments.clear(); if(!Sane(*g,k)) break; if(r.nook.On() && int(r.nook.seed)==k+1) { shown|=r.nook.phase==regie::secret::Shown; if(r.nook.phase!=phase) { phase=r.nook.phase; trail+=" "+std::to_string(phase)+"@"+std::to_string(int(t)); } } }
        const Pose at=g->Player(); Check(r.geheim->Found(k),"he finds "+Name(k)); Took[size_t(k)]=t;
        SAY("%2d %-9s %-11s found in %3.0f s, pressed %2d, at most %3zu things, %3zu sounds, from %4.1f m to %4.1f m;%s\n",k,Geheim::KindName(Laid->spots[size_t(k)].kind),Geheim::ChainName(Laid->spots[size_t(k)].chain),t,kid.pressed,props,moments,std::hypot(start.x-Laid->spots[size_t(k)].x,start.y-Laid->spots[size_t(k)].y),std::hypot(at.x-Laid->spots[size_t(k)].x,at.y-Laid->spots[size_t(k)].y),trail.c_str());
        Check(r.geheim->page==Laid->spots[size_t(k)].chain && r.geheim->drawing==k,"and it is drawn in the book: "+Name(k)); Check(r.geheim->wisp.On(),"and a wisp comes up: "+Name(k));
        // It goes on by itself, the book shuts, and he can do it once more.
        kid.sulks=true; for(double e=0.;e<26.;e+=dt) { kid.Play(*g,c,dt); g->Step({},dt); r.moments.clear(); if(!Sane(*g,k)) break; } Check(r.geheim->page<0,"the book shuts by itself: "+Name(k)); if(r.peeping) { Control walk; walk.go=1.; walk.viewYaw=g->Player().yaw; for(int n=0;n<40;n++) g->Step(walk,dt); r.moments.clear(); } Check(!r.peeping,"whoever walks on no longer looks in: "+Name(k));
        Check(!r.nook.On() || r.nook.phase==regie::secret::After || int(r.nook.seed)!=k+1,"it comes to rest: "+Name(k)); const Pose& e=g->Player(); Check(g->active==Foot && std::isfinite(e.x+e.y+e.z) && e.z>=Terrain(e.x,e.y)-1.7,"he stands on his feet: "+Name(k));
        // Whoever only walks past without doing anything goes on undisturbed, on one side of it at least: in a town a house may stand on the other.
        bool past=false; for(int side=0;side<2 && !past;side++) { auto h=Fresh(k,16.); const Pose& w=h->Player(); const double x0=w.x,y0=w.y; Control walk; walk.go=1.; walk.viewYaw=std::atan2(Laid->spots[size_t(k)].y-w.y,Laid->spots[size_t(k)].x-w.x)+(side?-.42:.42); for(double e1=0.;e1<9.;e1+=dt) { h->Step(walk,dt); h->regie.moments.clear(); } past=std::hypot(w.x-x0,w.y-y0)>10. || h->Swimming(); } Check(past,"he can walk past "+Name(k)); (void)shown;
    }
}
// ---------------------------------------------------------------- with two
static void Two(int from,int step)
{
    using namespace island::samen; struct Late { double at; Where from,to; std::vector<uint8_t> what; }; constexpr Where House{0xc0a80105u,samen::Port};
    for(int kind=from;kind<Geheim::Kinds;kind+=step) {
        int k=-1; for(int n=0;n<All;n++) if(int(Laid->spots[size_t(n)].kind)==kind && Laid->spots[size_t(n)].here) k=n;
        if(k<0) { Check(false,"none of this kind"); continue; }
        std::vector<Late> line; std::mt19937 dice(uint32_t(k)*13u+3u); double now=10.; const auto part=[&] { return std::uniform_real_distribution<double>(0.,1.)(dice); }; Hub hub(42u);
        const auto post=[&](const Where& f,const Where& t,const uint8_t* q,int n) { if(part()<.05) return; line.push_back({now+.012+.03*part(),f,t,std::vector<uint8_t>(q,q+n)}); }; hub.send=[&](const Where& t,const uint8_t* q,int n) { post(House,t,q,n); };
        struct Side { std::unique_ptr<Link> link; Where at; std::unique_ptr<Game> g; Control c; RegieKid kid; }; std::vector<Side> s(2);
        for(int i=0;i<2;i++) { Side& q=s[size_t(i)]; q.link=std::make_unique<Link>(uint32_t(1000+i*77)); q.at=Where{0xc0a80114u+uint32_t(i),uint16_t(50000+i)}; q.link->stamp=77; const Where me=q.at; q.link->send=[&,me](const Where& t,const uint8_t* b,int n) { post(me,t.ip==AllOfThem?House:t,b,n); }; q.link->Join(Sky()); q.g=Fresh(k,i?15.:13.); q.kid.dice=uint32_t(91+i*7); }
        const auto tell=[](const Game& g) { Company::Friend f; const Pose& p=g.Player(); f.here=true; f.rides=g.active!=Foot; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; f.vx=p.speed*std::cos(p.yaw); f.vy=p.speed*std::sin(p.yaw); f.held=0.; f.solid=0.; return f; };
        double next=0.; int twice=0,differ=0; double t=0.; double both=-1.;
        for(const double until=now+200.;now<until;) {
            now+=.004; for(size_t i=0;i<line.size();) if(line[i].at<=now) { const Late l=std::move(line[i]); line[i]=std::move(line.back()); line.pop_back(); if(l.to==House) hub.Hear(l.from,l.what.data(),int(l.what.size()),now); else for(auto& q:s) if(q.at==l.to) q.link->Hear(l.from,l.what.data(),int(l.what.size()),now); } else i++;
            hub.Tick(now); for(auto& q:s) { State st; const bool due=q.link->Due(now); q.link->Tick(now,due?&st:nullptr); } if(now<next) continue;
            next=now+1./60.-.002; t+=1./60.;
            for(int i=0;i<2;i++) { Side& q=s[size_t(i)]; Game& g=*q.g; Carry(g.words,*q.link,now); q.link->news.clear(); g.company.all.fill(Company::Friend()); const Side& o=s[size_t(1-i)]; if(q.link->In() && o.link->In()) g.company.all[size_t(o.link->slot)]=tell(*o.g); if(t>3.) q.kid.Play(g,q.c,1./60.,i); else q.c=Control(); g.Step(q.c,1./60.); g.regie.moments.clear(); Sane(g,k); }
            const Regie &a=s[0].g->regie,&b=s[1].g->regie; if(t>4. && a.nook.On() && b.nook.On() && a.nook.seed==b.nook.seed) twice++;
            if(t>4.) for(int i=0;i<2;i++) { const Regie &m=i?b:a,&o=i?a:b; if(!m.nook.On()) continue; const auto* q=o.ActOf(m.self+regie::Most); if(q && q->seed==m.nook.seed && std::abs(q->phase-m.nook.phase)>0) differ++; }
            if(a.geheim->Found(k) && b.geheim->Found(k)) { if(both<0.) both=t; if(t>both+4.) break; }
        }
        const Regie &a=s[0].g->regie,&b=s[1].g->regie; SAY("two: %-9s %s and %s after %3.0f s, pressed %d and %d, awake twice for %.1f s, another moment for %.1f s\n",Geheim::KindName(Geheim::Kind(kind)),a.geheim->Found(k)?"found":"NOT",b.geheim->Found(k)?"found":"NOT",both,s[0].kid.pressed,s[1].kid.pressed,twice/60.,differ/60.);
        Check(a.geheim->Found(k) && b.geheim->Found(k),"both find "+Name(k)); Check(twice<60,"it is awake once, not twice: "+Name(k)); Check(differ<150,"the same moment on both screens: "+Name(k));
    }
}
// ---------------------------------------------------------------- the wisp, the feast, the save
static void Leads(int from,int step)
{
    for(int c=from;c<Geheim::Chains()*2;c+=step) {
        // From the first of a chain to the next, and from the fourth on.
        const int k=(c%Geheim::Chains())*Geheim::Chain+(c<Geheim::Chains()?0:3); if(!Laid->spots[size_t(k)].here) continue;
        auto g=Fresh(k,6.,900.); Regie& r=g->regie; const double dt=1./60.; for(int n=0;n<30;n++) g->Step({},dt);
        r.geheim->Find(*g,r,k); const int to=r.geheim->wisp.to; Check(to>=0,"it knows a next one"); if(to<0) continue;
        // He goes straight at the light, as a child does; when something is in the way he goes round it.
        const auto& q=r.geheim->spots[size_t(to)]; const double whole=std::hypot(q.x-g->Player().x,q.y-g->Player().y); double t=0.,stuck=0.,side=0.,far=0.,least=1.e9,looks=0.,slow=0.,held=0.; int held1=0; Pose was=g->Player(); bool there=false;
        for(;t<420. && !there && r.geheim->wisp.On();t+=dt) {
            const Pose& p=g->Player(); const auto& w=r.geheim->wisp; const double e=std::hypot(w.x-p.x,w.y-p.y); far=std::max(far,e); Control k1; if(e>3.) k1.go=1.; k1.boost=true; if(e<=3. || std::hypot(p.x-was.x,p.y-was.y)>1.) { was=p; stuck=0.; } else stuck+=dt; if(stuck>1.) { held1++; side=side>0.?-1.3:1.3; stuck=-2.; } if(stuck>=0. && side!=0. && int(t*60.)%240==0) side=0.; k1.viewYaw=std::atan2(w.y-p.y,w.x-p.x)+side; if(stuck<0. && int(t*3.)%3==0) k1.jump=true; held+=stuck<0.?dt:0.;
            if(w.seek) { const auto a=std::chrono::steady_clock::now(); looks+=dt; g->Step(k1,dt); slow=std::max(slow,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()); } else g->Step(k1,dt);
            r.moments.clear(); const double d=std::hypot(q.x-g->Player().x,q.y-g->Player().y); least=std::min(least,d); there=d<20.;
        }
        const auto& w=r.geheim->wisp; SAY("wisp in %-11s %d: %3.0f m, %s after %3.0f s, the light at most %2.0f m before him, he came to %2.0f m; looked %d times, %.1f s, a step then at most %.2f ms; against something %d times\n",Geheim::ChainName(c%Geheim::Chains()),c/Geheim::Chains(),whole,there?"there":"NOT there",t,far,least,w.asked,looks,slow*1000.,held1); Check(there,std::string("the wisp leads him to the next one: ")+Geheim::ChainName(c%Geheim::Chains())+" from "+std::to_string(k)+" to "+std::to_string(to)); Check(far<60.,"it does not run away from him"); if(!there) SAY("   he stands at %.0f %.0f %.1f, the light at %.0f %.0f %.1f, on a way of %zu at %.1f, open %d\n",g->Player().x,g->Player().y,g->Player().z,w.x,w.y,w.z,w.way.size(),w.along,w.open);
    }
    // How much looking costs, by itself.
    if(from==0) { const int k=2*Geheim::Chain; auto g=Fresh(k,6.,900.); Regie& r=g->regie; for(int n=0;n<30;n++) g->Step({},1./60.); r.geheim->Find(*g,r,k); double all=0.,most=0.; int n=0; for(int i=0;i<1200;i++) { r.clock+=1./60.; r.scene.Clear(); const bool on=bool(r.geheim->wisp.seek); const auto a=std::chrono::steady_clock::now(); r.geheim->Step(*g,r,1./60.); const double e=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count(); if(on) { all+=e; most=std::max(most,e); n++; } } SAY("looking for a way through the new city: %d steps, %.0f us on average, %.0f us at most\n",n,n?all/n*1.e6:0.,most*1.e6); }
}
static void Stays()
{
    { Geheim a; a.found={0x8000000000000001ull,0x3ull}; a.feasts=5u; Geheim b; b.Load(a.Save()); Check(a.found==b.found && a.feasts==b.feasts,"what he found comes back"); Check(b.Finds()==4,"four of them");
      Regie r; r.geheim=std::make_shared<Geheim>(a); r.day=20261223; r.sky={1,2}; Regie q; q.Load(r.Save()); Check(q.geheim && q.geheim->found==a.found && q.sky==r.sky,"within what the director saves"); Regie o; o.Load("1;20261223;0;0;1:2,;3,"); Check(!o.geheim && o.day==20261223 && o.sky.size()==1,"and a save from before there were any");
      std::mt19937 dice(3); for(int n=0;n<4000;n++) { std::string s=r.Save(); for(int k=0;k<1+int(dice()%5);k++) s[dice()%s.size()]=char(32+dice()%90); if(dice()%3==0) s.resize(dice()%s.size()); Regie w; w.Load(s); if(w.geheim) Check(w.geheim->Finds()<=All && w.geheim->feasts<(1u<<Geheim::Chains()),"a damaged save does no harm"); } }
    // A chain that is whole, and an evening.
    for(int c=0;c<Geheim::Chains();c+=5) {
        const int k=All+c; if(!Laid->spots[size_t(k)].here) continue;
        auto g=Fresh(k,16.); Regie& r=g->regie; for(int n=0;n<Geheim::Chain;n++) r.geheim->found[size_t((c*Geheim::Chain+n)/64)]|=uint64_t(1)<<((c*Geheim::Chain+n)%64);
        size_t props=0; double t=0.; const double dt=1./60.; bool party=false; for(;t<70.;t+=dt) { g->Step({},dt); r.moments.clear(); props=std::max(props,r.scene.props.size()); party|=r.nook.On() && int(r.nook.seed)>regie::secret::Feast; Sane(*g,k); } Check(party,std::string("a feast where all is found: ")+Geheim::ChainName(c)); Check(r.geheim->feasts>>c&1u,"and it stays known"); SAY("feast in %s: %zu things\n",Geheim::ChainName(c),props);
    }
    // From one telephone box to the next one that he knows: he walks up, presses, and stands before the other one, on his feet and free to go.
    { std::vector<int> all; for(int k=0;k<All;k++) if(Laid->spots[size_t(k)].here && Laid->spots[size_t(k)].kind==Geheim::Kind::Phone) all.push_back(k); int rang=0;
      for(size_t n=0;n<all.size();n++) {
        const int k=all[n],to=all[(n+1)%all.size()]; const auto &q=Laid->spots[size_t(k)],&o=Laid->spots[size_t(to)]; auto g=Fresh(k,5.); wonderwereld::Lay(*g,o.x,o.y,60.); Regie& r=g->regie; for(int j:all) r.geheim->found[size_t(j/64)]|=uint64_t(1)<<(j%64);
        for(double t=0.;t<20. && !r.geheim->trips;t+=1./60.) { const Pose& p=g->Player(); Control c; const double d=std::hypot(q.x-p.x,q.y-p.y); c.viewYaw=std::atan2(q.y-p.y,q.x-p.x); if(d>1.5) c.go=.7; c.use=r.can.word==regie::Word::Phone && std::fmod(t,1.)<.017; g->Step(c,1./60.); r.moments.clear(); }
        const Pose at=g->Player(); const double d=std::hypot(at.x-o.x,at.y-o.y); Check(r.geheim->trips==1 && d<3.,"by telephone from "+Name(k)+" to "+Name(to)); if(r.geheim->trips!=1) continue;
        rang++; for(int j=0;j<30;j++) g->Step({},1./60.); const Pose w=g->Player(); Check(!g->Obstructed(w.x,w.y,w.z+.1,.3) && std::abs(w.z-Surface(w.x,w.y))<.5,"he stands free before it: "+Name(to)); Control c; c.go=1.; c.viewYaw=o.yaw; for(int j=0;j<90;j++) g->Step(c,1./60.); Check(std::hypot(g->Player().x-w.x,g->Player().y-w.y)>1.5,"and walks on from there: "+Name(to));
      } SAY("telephone: %d of %d boxes take him to the next one\n",rang,int(all.size())); }
    // How much a step costs beside a secret, and far from all of them.
    { auto g=Fresh(0,10.); for(int n=0;n<120;n++) g->Step({},1./60.); const auto time=[&](Geheim* q) { double best=1.e9; for(int m=0;m<5;m++) { const auto a=std::chrono::steady_clock::now(); for(int n=0;n<200;n++) { g->regie.scene.Clear(); if(q) { q->Step(*g,g->regie,0.); q->Draw(*g,g->regie,g->regie.scene); } } best=std::min(best,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()/200.); } return best*1.e6; }; const double near=time(g->regie.geheim.get()); g->Teleport(-5000.,-4000.,0.); const double far=time(g->regie.geheim.get()); SAY("a step costs %.1f us near one and %.1f us far away\n",near,far); Check(near<250. && far<60.,"it costs next to nothing"); }
}
int main(int argc,char** argv)
{
    const char* e=argc>1?argv[1]:std::getenv("GEHEIM_DEEL"); const int only=e?std::atoi(e):0; const auto t0=std::chrono::steady_clock::now(); Lies();
    const auto many=[](int n,auto f) { std::vector<std::thread> t; for(int k=0;k<n;k++) t.emplace_back([=] { f(k,n); }); for(auto& q:t) q.join(); };
    if(!only || only==1) Listed();
    if(!only || only==2) { many(3,[](int k,int n) { Play(k,n); }); double all=0.; for(double t:Took) all+=t; SAY("on average %.0f s from seeing one to finding it\n",all/All); }
    if(!only || only==3) many(3,[](int k,int n) { Two(k,n); });
    if(!only || only==4) { many(3,[](int k,int n) { Leads(k,n); }); Stays(); }
    std::printf("Geheim: %s, %.0f s\n",Bad?"FAILED":"ok",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); return Bad?1:0;
}
