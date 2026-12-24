// What the island remembers him with (IslandWeet.h), without the engine: that everything finds a place where he can come, that the wall is painted, the sheet
// comes off the statue, a doll walks after him, his tree grows and carries fruit and at last a hut with a slide, that what a great deed brings home does
// something, that a friend sees the same over a bad line, and what stays in the save. WEET_DEEL=1 the places, 2 everything played, 3 with two, 4 the rest.
#include "IslandSim.h"
#include "IslandWeet.h"
#include "IslandGeheim.h"
#include "IslandRegieSpeler.h"
#include "WonderWereld.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
#include <string>
using namespace island;
static int Bad=0; static void Check(bool good,const std::string& what) { if(!good) { std::printf("FAILED: %s\n",what.c_str()); std::fflush(stdout); Bad++; } }
#define SAY(...) do { std::printf(__VA_ARGS__); std::fflush(stdout); } while(0)
constexpr double Turn=6.28318530717958648;
static std::shared_ptr<Geheim> Laid; static std::shared_ptr<Weet> Set; using Sort=Weet::Kind;
static std::string Name(int k) { const auto& q=Set->things[size_t(k)]; return std::string(Weet::KindName(q.kind))+" "+std::to_string(q.nth); }
static void Places(bool say)
{
    auto g=std::make_unique<Game>(); wonderwereld::Lay(*g); Laid=std::make_shared<Geheim>(); for(size_t k=0;k<Laid->spots.size();k++) Laid->Place(*g,int(k)); Laid->placed=Laid->spots.size();
    g->regie.geheim=Laid; Set=std::make_shared<Weet>(); double most=0.; for(size_t k=0;k<Set->things.size();k++) { const auto a=std::chrono::steady_clock::now(); Set->Place(*g,g->regie,int(k)); most=std::max(most,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()); } Set->placed=Set->things.size();
    if(!say) return;
    SAY("the slowest place took %.0f ms\n",most*1000.);
    for(int k=0;k<int(Set->things.size());k++) { const auto& q=Set->things[size_t(k)]; if(!q.here) { Check(false,"no place for "+Name(k)); continue; } double away=0.,z=0.,along=0.; int which=0; const bool road=RoadNear(q.x,q.y,60.,away,z,which,along); SAY("%2d %-9s %7.0f %7.0f z %5.1f yaw %4.0f, road at %3.0f m, home at %4.0f m\n",k,Name(k).c_str(),q.x,q.y,q.z,q.yaw*360./Turn,road?away:999.,std::hypot(q.x-HomeX,q.y-HomeY));
        Check(!g->Obstructed(q.x,q.y,q.z+.1,.5),"free: "+Name(k)); for(int j=0;j<k;j++) if(Set->things[size_t(j)].here) Check(std::hypot(q.x-Set->things[size_t(j)].x,q.y-Set->things[size_t(j)].y)>2.2,"not in each other: "+Name(k)+" and "+Name(j)); }
    { Weet o; auto h=std::make_unique<Game>(); wonderwereld::Lay(*h); h->regie.geheim=Laid; bool same=true; for(size_t k=0;k<o.things.size();k++) { o.Place(*h,h->regie,int(k)); same&=o.things[k].x==Set->things[k].x && o.things[k].y==Set->things[k].y; } Check(same,"the same on every machine"); }
}
// Before one of them, on his feet, on an island where he already did a few things.
static std::unique_ptr<Game> Before(int k,int deeds,double back=9.)
{
    auto g=std::make_unique<Game>(); wonderwereld::Lay(*g,Set->things[size_t(k)].x,Set->things[size_t(k)].y,90.); g->weather.Set(Climate::Sunny,11.); g->regie.leads=true; g->regie.rest=1.e9; g->regie.geheim=std::make_shared<Geheim>(*Laid); g->regie.weet=std::make_shared<Weet>(*Set); g->SetActiveForTest(Foot); g->regie.gifts=(uint64_t(1)<<int(Regie::Gift::Count))-1u; g->regie.weet->deeds=deeds; g->regie.weet->party=1.e9;
    const auto& q=Set->things[size_t(k)]; for(int n=0;n<24;n++) { const double a=q.yaw+(n%2?-1.:1.)*.26*((n+1)/2),x=q.x+back*std::cos(a),y=q.y+back*std::sin(a),z=Surface(x,y); if(z<.6 || g->Obstructed(x,y,z+.1,.5)) continue; g->Teleport(x,y,a+Turn/2.); return g; }
    g->Teleport(q.x+4.*std::cos(q.yaw),q.y+4.*std::sin(q.yaw),q.yaw+Turn/2.); return g;
}
static bool Sane(const Game& g,const std::string& who)
{
    for(const auto& p:g.regie.scene.props) if(!std::isfinite(p.x+p.y+p.z+p.yaw+p.pitch+p.roll+p.size+p.squash+p.wide+p.glow) || p.size>60. || p.size<-.5 || int(p.what)<=0 || p.what>=regie::Model::Count) { Check(false,who+": a thing out of its mind: "+regie::ModelName(p.what)); return false; }
    for(const auto& a:g.regie.scene.actors) if(!std::isfinite(a.x+a.y+a.z+a.yaw+a.size)) { Check(false,who+": somebody out of his mind"); return false; }
    return true;
}
struct Seen { int pressed=0,rides=0,phases=0; double high=0.,rode=0.; size_t props=0,actors=0,moments=0; bool doll=false; };
static Seen Visit(Game& g,int k,double seconds,const std::string& who)
{
    RegieKid kid; kid.dice=uint32_t(k)*31u+7u; Control c; Regie& r=g.regie; const double dt=1./60.; Seen s; int phase=-9; for(double t=0.;t<seconds;t+=dt) {
        kid.Play(g,c,dt); g.Step(c,dt); s.moments+=r.moments.size(); r.moments.clear(); s.props=std::max(s.props,r.scene.props.size()); s.actors=std::max(s.actors,r.scene.actors.size()); if(!Sane(g,who)) break;
        if(r.nook.On() && r.nook.phase!=phase) { phase=r.nook.phase; s.phases++; } if(r.part.seat>=0) { s.rode+=dt; s.high=std::max(s.high,g.Player().z-Surface(g.Player().x,g.Player().y)); } s.doll|=r.weet->dolls>0;
        const Pose& p=g.Player(); if(!std::isfinite(p.x+p.y+p.z) || p.z<Terrain(p.x,p.y)-2.) { Check(false,who+": he falls through the ground"); break; } }
    s.pressed=kid.pressed; s.rides=r.rides; return s;
}
static void Played()
{
    for(int k=0;k<int(Set->things.size());k++) {
        const auto q=Set->things[size_t(k)]; if(!q.here) continue;
        auto g=Before(k,20); Regie& r=g->regie; Weet& w=*r.weet; if(q.kind==Sort::Book) r.geheim->found[0]=5u;
        if(q.kind==Sort::Tree) {
            Seen s=Visit(*g,k,60.,Name(k)); Check(w.tree>=0.,"he plants his tree"); SAY("%-9s planted after pressing %d times, %zu things, %zu sounds, %.2f of its size\n",Name(k).c_str(),s.pressed,s.props,s.moments,w.Size());
            w.tree=400.; Check(w.Size()>.95,"in time it is grown"); auto h=Before(k,20); h->regie.weet->tree=400.; s=Visit(*h,k,45.,Name(k)+" grown"); SAY("%-9s grown: pressed %d times, sat in it %d times, %.0f s, at most %.1f m high, %zu things\n",Name(k).c_str(),s.pressed,s.rides,s.rode,s.high,s.props); Check(s.rides>0 && s.high>3.5,"he climbs into the hut"); Check(h->regie.part.seat<0 || s.rides>1,"and slides down"); continue;
        }
        const Seen s=Visit(*g,k,q.kind==Sort::Wall?100.:q.kind==Sort::Statue?30.:q.kind==Sort::Toy && q.nth==0?46.:q.kind==Sort::Stall?40.:16.,Name(k)); SAY("%-9s pressed %2d times, %d phases, %3zu things, %2zu people, %3zu sounds%s\n",Name(k).c_str(),s.pressed,s.phases,s.props,s.actors,s.moments,s.rides?", rode":"");
        Check(s.phases>0,"awake: "+Name(k)); if(q.kind!=Sort::Gate && q.kind!=Sort::Book) Check(s.pressed>0,"there is something to do: "+Name(k)); Check(s.props<340,"not too many things: "+Name(k));
        if(q.kind==Sort::Wall) { Check(w.painted[size_t(q.nth)]==w.deeds,"his picture is on it: "+Name(k)); }
        if(q.kind==Sort::Statue) { Check(w.statues>>q.nth&1u,"unveiled: "+Name(k)); }
        if(q.kind==Sort::Stall) { Check(s.doll,"a doll walks after him"); }
        if(q.kind==Sort::Toy && q.nth==0) Check(s.rides>0 && s.high>15.,"round the house in the little ship");
    }
}
static void Two()
{
    // What one shows, the other sees: the messages by hand, now and then one is lost.
    for(int k:{0,int(Regie::Gift::Count)+3+0,int(Regie::Gift::Count)+3+Weet::Walls}) {
        const auto& q=Set->things[size_t(k)]; if(!q.here) continue;
        std::unique_ptr<Game> g[2]={Before(k,20,8.),Before(k,20,10.)}; RegieKid kid[2]; std::mt19937 dice(uint32_t(k)+5u); double clock=5.; int differ=0,twice=0; const double dt=1./60.;
        for(int i=0;i<2;i++) { kid[i].dice=uint32_t(i)*99u+3u; Words& w=g[i]->words; w.on=true; w.me=i; } kid[1].sulks=true;
        for(int n=0;n<60*40;n++) { clock+=dt;
            for(int i=0;i<2;i++) { Game& a=*g[i]; Words& w=a.words; w.clock=clock; w.who=3u; a.company.all.fill(Company::Friend()); const Pose& p=g[1-i]->Player(); auto& f=a.company.all[size_t(1-i)]; f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; Control c; kid[i].Play(a,c,dt); a.Step(c,dt); a.regie.moments.clear(); Sane(a,"two "+Name(k)); }
            for(int i=0;i<2;i++) { Words& w=g[i]->words; for(size_t t=0;t<w.shows.size();t++) if((w.fresh>>t&1u) && dice()%20) g[1-i]->words.Saw(Topic(t),i,clock,w.shows[t]); w.fresh=0; }
            const Regie &a=g[0]->regie,&b=g[1]->regie; twice+=n>60 && a.nook.On() && b.nook.On() && a.nook.seed==b.nook.seed && a.nook.what==b.nook.what; if(a.nook.On()) if(const auto* o=b.ActOf(regie::Most);o && o->phase!=a.nook.phase) differ++;
        }
        const Regie &a=g[0]->regie,&b=g[1]->regie; SAY("two: %-9s awake at %d, seen by the other %d, %d steps twice, %d steps another moment\n",Name(k).c_str(),a.nook.On(),b.ActOf(regie::Most)!=nullptr,twice,differ); Check(twice<90,"awake once: "+Name(k)); Check(differ<200,"the same moment: "+Name(k));
        if(q.kind==Sort::Statue) Check((a.weet->statues>>q.nth&1u) && (b.weet->statues>>q.nth&1u),"for both");
        if(q.kind==Sort::Wall) Check(b.weet->painted[size_t(q.nth)]==20,"and on both walls");
    }
}
static void Rest()
{
    { Weet a; a.deeds=17; a.painted={1,2,3,0,17,16,4}; a.statues=5u; a.tree=33.5; a.flags={{10.,-2000.,120.5},{760.,2250.,210.}}; Weet b; b.Load(a.Save()); Check(b.deeds==17 && b.painted==a.painted && b.statues==5u && std::abs(b.tree-33.5)<.06 && b.flags.size()==2 && b.flags[1].x==760.,"what stays comes back");
      Regie r; r.weet=std::make_shared<Weet>(a); r.day=5; Regie q; q.Load(r.Save()); Check(q.weet && q.weet->deeds==17 && !q.geheim,"also without secrets"); std::mt19937 dice(3); for(int n=0;n<6000;n++) { std::string s=a.Save(); for(int k=0;k<1+int(dice()%4);k++) s[dice()%s.size()]=char(33+dice()%90); if(dice()%3==0) s.resize(dice()%s.size()); Weet w; w.Load(s); bool good=w.deeds>=0 && w.flags.size()<=size_t(Weet::Tops); for(int p:w.painted) good&=p>=0 && p<=w.deeds; Check(good,"a damaged save does no harm"); } }
    // On a top: his flag, once; and dolls and balloons that go along on foot, in a car and through a jump over the map.
    { auto g=Before(0,3); double bx=0.,by=0.,top=0.; for(double x=-1500.;x<4000.;x+=25.) for(double y=-2500.;y<3500.;y+=25.) if(const double z=Terrain(x,y);z>top) { top=z; bx=x; by=y; } for(int n=0;n<400;n++) { double x=bx,y=by; for(int i=0;i<8;i++) { const double a=i*Turn/8.,e=n<200?3.:.5; if(Terrain(bx+e*std::cos(a),by+e*std::sin(a))>Terrain(x,y)) { x=bx+e*std::cos(a); y=by+e*std::sin(a); } } bx=x; by=y; }
      g->Teleport(bx,by,0.); for(int n=0;n<150;n++) g->Step({},1./60.); const bool may=g->regie.can.word==regie::Word::Flag; SAY("the highest top: %.0f %.0f, %.0f m; may plant a flag: %d\n",bx,by,Terrain(bx,by),may); if(may) { Control c; c.use=true; g->Step(c,1./60.); for(int n=0;n<120;n++) g->Step({},1./60.); Check(g->regie.weet->flags.size()==1,"his flag stands there"); Check(g->regie.can.word!=regie::Word::Flag,"and one is enough"); } }
    { auto g=Before(0,3); Weet& w=*g->regie.weet; for(int n=0;n<3;n++) w.Wind(g->regie.clock); w.balloons=3; w.gave=g->regie.clock; Control c; c.go=1.; double far=0.; for(int n=0;n<60*20;n++) { c.viewYaw=n*.004; g->Step(c,1./60.); g->regie.moments.clear(); const Pose& p=g->Player(); if(n>120) for(const auto& a:w.trail[0].at) far=std::max(far,std::hypot(a.x-p.x,a.y-p.y)); if(!Sane(*g,"dolls")) break; } SAY("three dolls behind him, at most %.1f m away\n",far); Check(w.trail[0].dolls==3 && far<16.,"they keep up with him"); g->Teleport(2250.,350.,0.); for(int n=0;n<60;n++) g->Step({},1./60.); Check(std::hypot(w.trail[0].at[0].x-g->Player().x,w.trail[0].at[0].y-g->Player().y)<8.,"also over the map"); }
    // The child that comes running.
    { auto g=Before(0,3); g->regie.rest=1.e9; Weet& w=*g->regie.weet; w.fan.due=2; double t=0.; for(;t<90. && !w.balloons;t+=1./60.) { g->Step({},1./60.); g->regie.moments.clear(); } SAY("a child with a balloon after %.0f s: %d\n",t,w.balloons); Check(w.balloons>0,"it reaches him"); }
    { auto g=Before(0,20); for(int n=0;n<240;n++) g->Step({},1./60.); double best=1.e9; for(int m=0;m<5;m++) { const auto a=std::chrono::steady_clock::now(); for(int n=0;n<200;n++) { g->regie.scene.Clear(); g->regie.weet->Step(*g,g->regie,1./60.); g->regie.weet->Draw(*g,g->regie,g->regie.scene); } best=std::min(best,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()/200.); } SAY("in the full garden: %zu things, %zu people, %.3f ms a step\n",g->regie.scene.props.size(),g->regie.scene.actors.size(),best*1000.); }
}
int main(int argc,char** argv)
{
    const char* e=argc>1?argv[1]:std::getenv("WEET_DEEL"); const int only=e?std::atoi(e):0; const auto t0=std::chrono::steady_clock::now(); Places(!only || only==1);
    if(!only || only==2) Played();
    if(!only || only==3) Two();
    if(!only || only==4) Rest();
    std::printf("Weet: %s, %.0f s\n",Bad?"FAILED":"ok",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); return Bad?1:0;
}
