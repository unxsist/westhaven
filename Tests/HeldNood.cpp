// Something to be a hero for (IslandRegieHeld.cpp), with a suit on: every one of the seven with every suit, by the button of his net or his hook; with the
// iron suit also by simply flying there; what the director gives to somebody in a suit; and his star lamp. Without a suit Verrassing.cpp plays them all.
//   HeldNood <n>   that many places for each (4)
#include "IslandSim.h"
#include "IslandHeldKern.h"
#include "IslandRegieSpul.h"
#include "WonderWereld.h"
#include <atomic>
#include <cstdio>
#include <memory>
#include <mutex>
#include <thread>
using namespace island; using held::Pak; using Tale=regie::Story;
static std::atomic<int> Bad=0; static std::mutex Mouth;
static void Check(bool good,const std::string& what) { if(good) return; std::scoped_lock l(Mouth); std::printf("FAILED: %s\n",what.c_str()); std::fflush(stdout); Bad++; }
constexpr double Pi=3.14159265358979,Dt=1./60.;
struct Dice { uint64_t s; explicit Dice(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); } uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; } double R(double a,double b) { return a+(b-a)*double(Next()>>11)/9007199254740992.; } };
static const char* Name(Pak p) { static const char* n[]={"own hands","Spinner","Nachtuil","IJzerpak"}; return n[int(p)]; }
static std::unique_ptr<Game> World() { auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); return g; }
static bool Set(Game& g,Tale s,Dice& d,double hour)
{
    g.weather.Set(Climate::Sunny,hour);
    for(int n=0;n<500;n++) {
        double x=d.R(-1340.,900.),y=d.R(-90.,1180.); if(n%3==1) { x=d.R(-3000.,4200.); y=d.R(-2400.,3500.); }
        const double z=Terrain(x,y); if(z<.8 || z>60.) continue;
        if(s==Tale::Tail) { bool near=false; for(int k=0;k<12;k++) near|=Terrain(x+70.*std::cos(k*.5236),y+70.*std::sin(k*.5236))<-1.; if(!near) continue; }
        if(g.Obstructed(x,y,z+.1,.6)) continue;
        g.SetActiveForTest(Foot); g.Teleport(x,y,d.R(-Pi,Pi)); if(g.active!=Foot || g.Swimming()) continue;
        for(int k=0;k<6;k++) { g.regie.look=g.fleet[Foot].yaw=k*Pi/3.; if(g.regie.Begin(g,s)) return true; }
    }
    return false;
}
struct Says { double solved=-1.,span=0.; int pressed=0; bool gift=false,ended=false,seen=false; double close=1.e9; };
// How he does it: with the button of his net or his hook when it is near enough; or he flies to it and touches it.
static Says Play(Game& g,Pak pak,bool flies)
{
    Says out; g.heldpak.Trek(g,pak); const uint64_t had=g.regie.gifts; double wait=2.5; const double begun=g.regie.clock; double sight=g.fleet[Foot].yaw;
    for(double t=0.;t<420. && g.regie.mine.On();t+=Dt) {
        Control c; const regie::Act& a=g.regie.mine; const Pose p=g.Real(); c.viewYaw=sight; wait-=Dt;
        if(a.phase==0 && !g.regie.scene.calls.empty()) {
            const regie::V q=g.regie.scene.calls[0]; const double far=std::hypot(q.x-p.x,q.y-p.y),up=q.z-p.z-.9; sight=c.viewYaw=std::atan2(q.y-p.y,q.x-p.x); out.close=std::min(out.close,std::hypot(far,up)); out.seen=true;
            if(flies) { c.go=far>1.?1.:0.; if(!g.heldpak.Busy()) { c.up=1.; c.jump=std::fmod(t,.6)<Dt; } else c.up=up>1.?1.:up<-1.?-1.:0.; }
            else { if(std::hypot(far,up)>34.) c.go=1.; else if(wait<=0.) { c.horn=true; wait=1.1; out.pressed++; } }
        }
        if(a.phase>0 && out.solved<0.) out.solved=g.regie.clock-begun;
        g.Step(c,Dt); g.regie.moments.clear();
        const Pose e=g.Real(); if(!std::isfinite(e.x+e.y+e.z)) { Check(false,"out of the world"); break; }
    }
    out.span=g.regie.clock-begun; out.gift=g.regie.gifts!=had; out.ended=!g.regie.mine.On(); return out;
}
int main(int words,char** word)
{
    const int places=words>1?std::max(1,std::atoi(word[1])):4; const int first=int(Tale::Kitten),last=int(Tale::Tower);
    struct Job { Tale s; Pak pak; bool flies; }; std::vector<Job> jobs; for(int s=first;s<=last;s++) { for(int p=1;p<=3;p++) jobs.push_back({Tale(s),Pak(p),false}); jobs.push_back({Tale(s),Pak::IJzerpak,true}); }
    std::atomic<size_t> next=0; std::vector<std::thread> all; for(int n=0;n<4;n++) all.emplace_back([&] { for(size_t k;(k=next++)<jobs.size();) {
        const Job j=jobs[k]; Dice d(uint64_t(k)*131u+9u); int good=0,done=0; double slow=0.,mean=0.; std::string bad;
        for(int n1=0;n1<places;n1++) { auto g=World(); g->regie.dice=uint32_t(d.Next())|1u; if(!Set(*g,j.s,d,n1%2?21.:11.)) { Check(false,std::string("no place for ")+regie::ScriptOf(j.s)->name); continue; }
            const regie::Act a=g->regie.mine; const Says r=Play(*g,j.pak,j.flies); done++; const bool ok=r.gift && r.ended && r.solved>=0. && r.solved<(j.flies?60.:75.); good+=ok; slow=std::max(slow,r.solved); mean+=r.solved; if(!ok) bad+=" "+std::to_string(int(a.x))+","+std::to_string(int(a.y))+" (solved "+std::to_string(int(r.solved))+" s, "+std::to_string(r.pressed)+" times, came to "+std::to_string(int(r.close))+" m"+(r.gift?"":", no thanks")+(r.ended?"":", does not end")+")"; }
        { std::scoped_lock l(Mouth); std::printf("  %-10s %-9s %-13s %d of %d, after %4.1f s, at most %4.1f s;%s\n",regie::ScriptOf(j.s)->name,Name(j.pak),j.flies?"flies there":"net or hook",good,done,done?mean/done:0.,slow,bad.c_str()); std::fflush(stdout); }
        Check(good==done,std::string(regie::ScriptOf(j.s)->name)+" with "+Name(j.pak)+(j.flies?", flying":""));
    } });
    for(auto& t:all) t.join();
    // In the air in a suit he is given work for a hero and nothing else, and soon.
    { Dice d(77u); int begun=0; double wait=0.,most=0.; for(int n=0;n<8;n++) {
        auto g=World(); g->regie.dice=uint32_t(d.Next())|1u; g->weather.Set(Climate::Sunny,11.); g->regie.leads=true; g->regie.rest=20.; g->SetActiveForTest(Foot); double x=0.,y=0.; do { x=d.R(-900.,600.); y=d.R(100.,900.); } while(Terrain(x,y)<2. || Terrain(x,y)>40. || g->Obstructed(x,y,Terrain(x,y)+.1,.6)); g->Teleport(x,y,d.R(-Pi,Pi)); g->heldpak.Trek(*g,Pak::IJzerpak);
        double yaw=d.R(-Pi,Pi),t=0.; for(;t<240. && !g->regie.mine.On();t+=Dt) { Control c; const Pose p=g->Real(); if(std::fmod(t,9.)<Dt) yaw=std::abs(p.x)+std::abs(p.y)>1500.?std::atan2(400.-p.y,-200.-p.x):yaw+d.R(-1.,1.); c.viewYaw=g->regie.look=yaw; c.go=std::fmod(t,14.)<8.?1.:0.; const double high=p.z-std::max(0.,Terrain(p.x,p.y)); if(!g->heldpak.Busy()) { c.up=1.; c.jump=std::fmod(t,.6)<Dt; } else c.up=high<30.?1.:high>45.?-1.:0.; g->Step(c,Dt); g->regie.moments.clear(); }
        const bool on=g->regie.mine.On(); begun+=on; wait+=t; most=std::max(most,t); if(on) Check(regie::Heroic(g->regie.mine.what),"in the air only work for a hero, not "+std::string(regie::ScriptOf(g->regie.mine.what)->name)); }
      std::printf("  in the air: %d of 8 were called, after %.0f s, at most %.0f s\n",begun,wait/8.,most); Check(begun>=7,"in the air he is called soon"); }
    // His star lamp: he is called at once, and may ask as often as he likes, also when he had them all today.
    { Dice d(5u); int good=0; double most=0.; for(int n=0;n<6;n++) {
        auto g=World(); g->regie.dice=uint32_t(d.Next())|1u; g->weather.Set(Climate::Sunny,20.5); if(!Set(*g,Tale::Tower,d,20.5)) continue; g->regie.Ends(g->regie.mine); g->regie.leads=true; g->regie.tonight=~0ull; g->regie.day=g->regie.today; g->regie.rest=300.; g->regie.asked=600.;
        double t=0.; for(;t<120. && !g->regie.mine.On();t+=Dt) { Control c; c.viewYaw=g->regie.look=g->regie.look+.3*Dt; g->Step(c,Dt); g->regie.moments.clear(); } const bool ok=g->regie.mine.On() && regie::Heroic(g->regie.mine.what); good+=ok; most=std::max(most,t); if(ok) { bool star=false; for(int i=0;i<240;i++) { g->Step({},Dt); for(const auto& p:g->regie.scene.props) star|=p.what==regie::Model::Beacon && p.glow>.3 && p.z>120.; } Check(star,"in the evening his star stands on the clouds"); Check(g->regie.asked<=0.,"asked once, called once"); } }
      std::printf("  his lamp: %d of 6 called, after at most %.0f s\n",good,most); Check(good>=6,"who lights his star is called"); }
    if(Bad) { std::printf("%d failed\n",int(Bad)); return 1; }
    std::printf("PASS  something to be a hero for\n"); return 0;
}
