// The villages (IslandDorp.h): the lines, the cable car, the sledge run, the mine train and the things that answer. Everything he can begin works, ends, and
// puts him down where he can walk on; two children see the same.
#include "IslandSim.h"
#include "IslandDorp.h"
#include "IslandShape.h"
#include "IslandTraffic.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
using namespace island;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Dt=1./60.,Pi=3.14159265358979;
// The walls the game measures at the very end (Block::firm, IslandSolid.cpp) as they stand in Tests/World.txt, round the places of the villages: a robot
// that walks without them goes through doors that are shut in the game. DORP_BARE=1 leaves them out.
const std::vector<Block>& Measured()
{
    static const std::vector<Block> all=[] {
        std::vector<Block> w; if(std::getenv("DORP_BARE")) return w; FILE* f=std::fopen("Tests/World.txt","rb"); if(!f) { std::puts("no Tests/World.txt: without the measured walls"); return w; }
        char line[1024]; while(std::fgets(line,sizeof line,f)) if(line[0]=='W') {
            Block b{}; int deck=0,firm=0; double turn=0.; if(std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm)!=9 || !firm) continue;
            bool near=false; for(const dorp::Huis& h:dorp::Huizen()) if(std::abs(b.x-h.x)<70. && std::abs(b.y-h.y)<70.) { near=true; break; } if(!near) continue;
            b.turn=turn; b.deck=deck!=0; b.firm=true; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; w.push_back(b); }
        std::fclose(f); std::printf("%zu measured walls round the villages\n",w.size()); return w; }();
    return all;
}
std::unique_ptr<Game> World()
{
    auto g=std::make_unique<Game>(); g->wens.hulp=speler::Gewoon;        // as he plays: with the light hand
    dorp::Muren(g->walls); const auto& m=Measured(); g->walls.insert(g->walls.end(),m.begin(),m.end()); return g;
}
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=false; }
void Run(Game& g,double seconds,Control c={}) { for(double t=0.;t<seconds;t+=Dt) g.Step(c,Dt); }
void Press(Game& g) { Control c; c.use=true; g.Step(c,Dt); c.use=false; g.Step(c,Dt); }
// Stands he on something, free to go in at least one direction?
void Free(Game& g,const std::string& what)
{
    Run(g,2.5); const Pose p=g.Player(); const double f=g.Stand(p.x,p.y,p.z);
    Must(!g.dorp.Busy(),what+": on his own feet"); Must(!g.airborne && std::abs(p.z-f)<.2,what+": stands ("+std::to_string(p.z-f)+")");
    double best=0.; for(int k=0;k<8;k++) { auto q=World(); q->dorp.lift=g.dorp.lift; q->dorp.trein=g.dorp.trein; Put(*q,p.x,p.y,p.z,k*Pi/4.); Control c; c.go=1.; c.viewYaw=k*Pi/4.; Run(*q,1.6,c); best=std::max(best,std::hypot(q->Player().x-p.x,q->Player().y-p.y)); }
    Must(best>2.5,what+": can walk away ("+std::to_string(best)+" m)");
}

void Lines()
{
    for(int k=0;k<2;k++) {
        const dorp::Baan& b=k?dorp::Mijn():dorp::Slee(); double jerk=0.,least=1.e9,far=0.,turn=0.; dorp::Punt last=b.On(0.);
        for(double s=.5;s<b.Long()-.5;s+=.5) {
            const dorp::Punt p=b.On(s); far=std::max(far,std::abs(std::hypot(std::hypot(p.at.x-last.at.x,p.at.y-last.at.y),p.at.z-last.at.z)-.5));
            turn=std::max(turn,std::acos(std::min(1.,p.ahead.x*last.ahead.x+p.ahead.y*last.ahead.y+p.ahead.z*last.ahead.z)));
            for(double w:{-1.4,0.,1.4}) { const double x=p.at.x-std::sin(std::atan2(p.ahead.y,p.ahead.x))*w,y=p.at.y+std::cos(std::atan2(p.ahead.y,p.ahead.x))*w; least=std::min(least,p.at.z-Terrain(x,y)); }
            double aside=9.; const double back=b.Near(p.at.x,p.at.y,p.at.z,2.,2.,&aside); jerk=std::max(jerk,back<0.?99.:std::min(std::abs(back-s),b.Long()-std::abs(back-s))+std::abs(aside)); last=p;
        }
        std::printf("%s: %.0f m, turns at most %.2f degrees in half a metre, least %.2f m above the ground, finds itself within %.2f m\n",k?"mine train":"sledge run",b.Long(),turn*180./Pi,least,jerk);
        Must(turn<.10,"the line is smooth"); Must(least>(k?.05:.10),"the line stays above the ground"); Must(jerk<1.2,"a place on the line finds its own metre"); Must(far<.075,"no holes in the line");
    }
    double least=1.e9; for(double s=20.;s<dorp::RopeLong()-20.;s+=1.) for(int side:{-1,1}) { const dorp::V p=dorp::OnRope(s,side).at; least=std::min(least,p.z-dorp::Hang-Terrain(p.x,p.y)); }
    std::printf("rope: %.0f m, a cabin hangs at least %.1f m above the snow; %d bells, %d jumps, %d lumps, %d trestles\n",dorp::RopeLong(),least,int(dorp::Bellen().size()),int(dorp::Schansen().size()),int(dorp::Klompen().size()),int(dorp::Bokken().size()));
    Must(least>1.6,"the cabins stay off the ground"); 
    // Cabins and sledges never meet, and no trestle stands in the way of a cabin.
    double close=1.e9; for(double s=0.;s<dorp::RopeLong();s+=2.) for(int side:{-1,1}) { const dorp::V c=dorp::OnRope(s,side).at; for(double u=0.;u<dorp::Slee().Long();u+=2.) { const dorp::V q=dorp::Slee().At(u); if(std::hypot(q.x-c.x,q.y-c.y)<4.5) close=std::min(close,std::abs(q.z+1.4-(c.z-dorp::Hang+(q.z>c.z?dorp::Hang+1.:0.)))); } }
    std::printf("where rope and run cross: %.1f m between them\n",close); Must(close>2.5,"room between the cabins and the run");
}

void Cable()
{
    auto g=World(); Run(*g,.2);
    for(int up=0;up<2;up++) {
        const int kies=(g->dorp.InCabin(0,0.,0.,0.).at.z>g->dorp.InCabin(1,0.,0.,0.).at.z)==(up==1)?0:1;      // the one that stands here now
        const dorp::V c=g->dorp.InCabin(kies,0.,0.,0.).at; const auto u=g->dorp.InCabin(kies,0.,0.,0.).ahead; const double k=up?1.:-1.;
        Put(*g,c.x+u.x*k*2.9,c.y+u.y*k*2.9,c.z+.1); Run(*g,up?1.:.5);
        std::printf("station %d: floor of the cabin %.2f, under his feet %.2f\n",up,c.z,g->Player().z);
        Must(std::abs(g->Player().z-c.z)<.35,"the floor of the cabin lies level with the platform"); 
        Must(g->dorp.Near(*g)==Dorp::Offer::Cabin,"E gets him in"); Press(*g); Must(g->dorp.on==Dorp::Cabin,"he sits in the cabin");
        double t=0.,most=0.,sway=0.; Control n; while(t<200.) { g->Step(n,Dt); t+=Dt; most=std::max(most,g->dorp.lift.v); sway=std::max(sway,std::abs(g->dorp.lift.sway[0])); if(t>5. && g->dorp.lift.way==0) break; }
        const double end=g->Player().z; std::printf("  %.0f s, %.1f m/s at most, swings %.1f degrees, ends at %.1f\n",t,most,sway*180./Pi,end);
        Must(t<130. && t>50.,"the ride takes a minute or two"); Must(std::abs(end-(up?WinterHigh+3.2:SummitTop+1.6))<1.5,"it arrives at the other station"); Must(sway>.02 && sway<.22,"it swings a little");
        Run(*g,.4); Press(*g); Free(*g,up?"off in the valley":"off on the summit");
    }
    // Halfway he jumps, with his parachute.
    { auto h=World(); Run(*h,.2); const auto c=h->dorp.InCabin(0,0.,0.,0.); Put(*h,c.at.x-c.ahead.x*2.9,c.at.y-c.ahead.y*2.9,c.at.z+.1); Run(*h,.3); Press(*h); Run(*h,34.); Must(h->dorp.Near(*h)==Dorp::Offer::Jump,"E means jump up there"); Press(*h); Must(h->airborne,"he falls"); if(h->skydive) Press(*h); double t=0.; while(h->airborne && t<60.) { h->Step(Control(),Dt); t+=Dt; } std::printf("jumped: down after %.0f s\n",t); Must(t<59.,"and lands"); }
    // From the wrong side: he waits, and one comes.
    { auto h=World(); Run(*h,.2); h->dorp.lift.s=dorp::RopeLong()*.5; h->dorp.lift.way=1; const auto c=h->dorp.InCabin(1,0.,0.,0.); (void)c; double t=0.; const dorp::V p=dorp::OnRope(0.,1).at; Put(*h,p.x-6.,p.y+4.,WinterHigh+3.4); while(t<60. && h->dorp.lift.way) { h->Step(Control(),Dt); t+=Dt; } std::printf("a cabin halfway is there after %.0f s\n",t); Must(t<32.,"he does not wait long"); }
}

struct Down { double time=0.,top=0.; int bells=0,hops=0; bool there=false; double w=0.; };
Down Sledge(int how)
{
    auto g=World(); const dorp::V s=dorp::Slee().At(1.5); Put(*g,s.x-1.,s.y-1.,s.z+.6); Run(*g,.5); Must(g->dorp.Near(*g)==Dorp::Offer::Sledge,"a sledge is waiting"); Press(*g); Down d; bool up=false;
    while(d.time<240. && g->dorp.on==Dorp::Sledge) {
        Control c; const auto& q=g->dorp.slee; if(how) c.go=1.;
        if(how==2) { const auto& l=dorp::Bellen(); if(q.volgende<int(l.size())) c.steer=std::clamp((l[size_t(q.volgende)].w-q.w)*6.-q.dw*.5,-1.,1.); }
       
        if(how==3) c.steer=std::sin(d.time*2.1)>0.?1.:-1.;
        if(how==4) { c.steer=1.; c.jump=int(d.time*60.)%50==0; }
        g->Step(c,Dt); d.time+=Dt; d.top=std::max(d.top,q.v); d.w=std::max(d.w,std::abs(q.w)); if(q.hop>.05 && !up) ++d.hops; up=q.hop>.05; d.bells=std::max(d.bells,q.bellen); if(q.klaar>0.) d.there=true;
        const Pose& p=g->Player(); if(!std::isfinite(p.x+p.y+p.z)) { Must(false,"he is somewhere"); break; }
    }
    Must(d.there,"he comes all the way down"); Free(*g,"at the end of the run"); return d;
}

void Sledges()
{
    const char* names[]={"hands off","only W","an eager child","left and right all the time","against the wall and hopping"};
    for(int k=0;k<5;k++) { const Down d=Sledge(k); std::printf("sledge, %s: %.0f s, %.0f km/h, %d of %d bells, %d hops, %.0f degrees up the wall\n",names[k],d.time,d.top*3.6,d.bells,int(dorp::Bellen().size()),d.hops,d.w*180./Pi); Must(d.time<150.,"it does not take for ever"); if(k==2) Must(d.bells>=int(dorp::Bellen().size())*7/10,"the bells can be caught"); if(k==0) Must(d.bells>=5,"and some come by themselves"); }
    // Off halfway, on the snow and on the bridge.
    for(double want:{120.,300.,520.,800.,1000.,1400.}) { auto g=World(); const dorp::V s=dorp::Slee().At(1.5); Put(*g,s.x-1.,s.y-1.,s.z+.6); Run(*g,.5); Press(*g); double t=0.; Control c; c.go=1.; while(g->dorp.slee.s<want && t<200.) { g->Step(c,Dt); t+=Dt; } Press(*g); Must(g->dorp.on==Dorp::None,"E lets go"); double f=0.; while(g->airborne && f<90.) { g->Step(Control(),Dt); f+=Dt; } char b[80]; std::snprintf(b,80,"off at %.0f m (%.0f s in the air)",want,f); Must(f<89.,b); Free(*g,b); }
    // He walks up the whole run, and stays in it where it is a bridge.
    { auto g=World(); int bad=0; for(double s=6.;s<dorp::Slee().Long()-6.;s+=7.) { const auto p=dorp::Slee().On(s); const double yaw=std::atan2(p.ahead.y,p.ahead.x); for(double side:{-1.,1.}) { Put(*g,p.at.x,p.at.y,p.at.z+.1,yaw+side*Pi*.5); Run(*g,.2); const double z=g->Player().z; if(std::abs(z-p.at.z)>.25) { ++bad; std::printf("  %.0f m: not held (%.2f)\n",s,z-p.at.z); break; } if(p.at.z-Terrain(p.at.x,p.at.y)>4.) { Control c; c.go=1.; c.viewYaw=yaw+side*Pi*.5; Run(*g,1.2,c); double off=9.; const Pose& w=g->Player(); if(dorp::Slee().Near(w.x,w.y,w.z,4.,2.5,&off)<0. || std::abs(off)>1.9) { ++bad; std::printf("  %.0f m: off the side %.0f, %.2f from the middle, %.1f m under it, %.0f m high\n",s,side,off,p.at.z-w.z,p.at.z-Terrain(p.at.x,p.at.y)); } } } } std::printf("walks in the gutter: %d places where it does not hold him\n",bad); Must(bad==0,"the gutter holds him"); }
}

void Rolling()
{
    auto g=World(); Run(*g,.2); auto c=g->dorp.InCart(1,0.,0.,0.); Put(*g,c.at.x+c.ahead.y*1.9,c.at.y-c.ahead.x*1.9,c.at.z+.4); Run(*g,.4); 
    if(g->dorp.Near(*g)!=Dorp::Offer::Train) Put(*g,c.at.x-c.ahead.y*1.9,c.at.y+c.ahead.x*1.9,c.at.z+.4);
    Run(*g,.4);
    Must(g->dorp.Near(*g)==Dorp::Offer::Train,"E gets him into the mine train"); Press(*g); double t=0.,top=0.; int got=0; bool out=false;
    while(t<200.) { Control k; const double me=g->dorp.trein.s-(g->dorp.place/2)*Dorp::CartGap; for(const auto& l:dorp::Klompen()) if(l.s>me-1. && l.s<me+9.) { k.steer=l.w; break; } g->Step(k,Dt); t+=Dt; top=std::max(top,g->dorp.trein.v); got=std::max(got,g->dorp.rondje); out|=g->dorp.trein.out; if(out && !g->dorp.trein.out) break; }
    std::printf("mine train: %.0f s, %.0f km/h, %d of %d lumps, the heap is now %.2f high\n",t,top*3.6,got,int(dorp::Klompen().size()),g->dorp.berg); Must(t<150. && t>50.,"it comes round"); Must(got>=9,"he can grab gold"); Run(*g,.4); Press(*g); Free(*g,"off the mine train");
}

void Things()
{
    auto g=World(); Run(*g,.2); static const char* names[]={"church bell","door","piano","bar","anvil","shower","gold pan","pump","yodel","hatch","fire"}; int seen[11]{};
    for(size_t i=0;i<g->dorp.things.size();i++) {
        const auto t=g->dorp.things[i]; const int k=int(t.kind); if(k>10) continue; seen[k]++; if(t.kind==Dorp::Kind::Deur) continue;      // the later kinds have a part of their own
        bool reach=false; for(int j=0;j<12 && !reach;j++) for(double r:{.9,1.4,1.7}) { if(r>t.reach) continue; const double x=t.at.x+std::cos(j*Pi/6.)*r,y=t.at.y+std::sin(j*Pi/6.)*r,z=g->Stand(x,y,t.at.z+.5); if(std::abs(z-t.at.z)>1.6 || g->Obstructed(x,y,z+.05,.34,1.5)) continue; Put(*g,x,y,z+.05); Run(*g,.3); if(g->dorp.thing==int(i)) { reach=true; break; } }
        Must(reach,std::string(names[k])+" "+std::to_string(i)+" can be reached"); if(!reach) continue;
        const int was=g->dorp.events; Press(*g); Run(*g,3.); Must(g->dorp.events>was,std::string(names[k])+" answers");
    }
    for(int k=0;k<11;k++) std::printf("%s %d%s",names[k],seen[k],k<10?", ":"\n");
}

// Two games that hear each other a tenth of a second late.
// Both press E in the very same moment, standing in the same spot: they end up beside or opposite each other.
void Same()
{
    for(int how=0;how<2;how++) {
        std::unique_ptr<Game> g[2]={World(),World()}; Control c[2]; double now=50.;
        const auto Tick=[&] {
            now+=Dt; for(int i=0;i<2;i++) { Words& s=g[i]->words; s.on=true; s.me=i; s.who=uint8_t(1u<<(1-i)); s.clock=now; auto& f=g[i]->company.all[size_t(1-i)]; const Pose& p=g[1-i]->Player(); f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; }
            for(int i=0;i<2;i++) { g[i]->Step(c[i],Dt); c[i]=Control(); Words& s=g[i]->words; if(s.fresh>>int(Topic::Dorp)&1u) g[1-i]->words.Saw(Topic::Dorp,i,s.clock,s.shows[size_t(Topic::Dorp)]); s.fresh=0; for(const auto& w:s.out) if(w.topic==Topic::Dorp) g[1-i]->words.Heard(w.topic,i,w.bytes); s.out.clear(); }
        };
        const auto Wait=[&](double t) { for(double u=0.;u<t;u+=Dt) Tick(); };
        Wait(.3); const auto k=how?g[0]->dorp.InCart(1,0.,1.7,.1):g[0]->dorp.InCabin(0,0.,0.,0.); const double back=how?0.:2.6;
        for(int i=0;i<2;i++) Put(*g[i],k.at.x-k.ahead.x*back,k.at.y-k.ahead.y*back,k.at.z+.1);
        Wait(.4);
        for(int i=0;i<2;i++) if(how) Must(g[i]->dorp.Near(*g[i])==Dorp::Offer::Train,"the train is offered");
        c[0].use=c[1].use=true; Tick(); Wait(1.2); const auto want=how?Dorp::Train:Dorp::Cabin;
        const auto a=g[0]->dorp.Sits(),b=g[1]->dorp.Sits(); std::printf("%s in one moment: %.2f m apart\n",how?"train":"cabin",std::hypot(a.x-b.x,a.y-b.y));
        Must(g[0]->dorp.on==want && g[1]->dorp.on==want,"both sit"); Must(std::hypot(a.x-b.x,a.y-b.y)>.6,"not in each other");
    }
}
void Two()
{
    std::unique_ptr<Game> g[2]={World(),World()}; Control c[2]; double now=0.;
    const auto Tick=[&] {
        now+=Dt; for(int i=0;i<2;i++) { Words& s=g[i]->words; s.on=true; s.me=i; s.who=uint8_t(1u<<(1-i)); s.clock=now; auto& f=g[i]->company.all[size_t(1-i)]; const Pose& p=g[1-i]->Player(); f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; }
        for(int i=0;i<2;i++) { g[i]->Step(c[i],Dt); c[i]=Control(); Words& s=g[i]->words; if(s.fresh>>int(Topic::Dorp)&1u) g[1-i]->words.Saw(Topic::Dorp,i,s.clock,s.shows[size_t(Topic::Dorp)]); s.fresh=0; for(const auto& w:s.out) if(w.topic==Topic::Dorp) g[1-i]->words.Heard(w.topic,i,w.bytes); s.out.clear(); }
    };
    const auto Wait=[&](double t) { for(double u=0.;u<t;u+=Dt) Tick(); };
    // Together in the cabin: two benches, one ride.
    Wait(.3); const auto k=g[0]->dorp.InCabin(0,0.,0.,0.); for(int i=0;i<2;i++) Put(*g[i],k.at.x-k.ahead.x*(2.6+i*.6),k.at.y-k.ahead.y*(2.6+i*.6)+i*.7,k.at.z+.1); Wait(.4);
    c[0].use=true; Tick(); Wait(3.); Must(g[0]->dorp.lift.way==0,"it waits for a friend"); c[1].use=true; Tick(); Wait(1.); if(g[0]->dorp.on!=Dorp::Cabin || g[1]->dorp.on!=Dorp::Cabin) for(int i=0;i<2;i++) { const Pose& p=g[i]->Player(); const auto q=g[i]->dorp.InCabin(0,0.,0.,0.).at; std::printf("  child %d: on %d, offered %d, thing %d, (%.2f %.2f %.2f), cabin (%.2f %.2f %.2f) open %.2f way %d\n",i,int(g[i]->dorp.on),int(g[i]->dorp.Near(*g[i])),g[i]->dorp.thing,p.x,p.y,p.z,q.x,q.y,q.z,g[i]->dorp.lift.open,g[i]->dorp.lift.way); }
    Must(g[0]->dorp.on==Dorp::Cabin && g[1]->dorp.on==Dorp::Cabin,"both sit"); Must(g[0]->dorp.bench!=g[1]->dorp.bench,"opposite each other");
    double off=0.,t=0.; while(t<140.) { Tick(); t+=Dt; if(t>12.) off=std::max(off,std::abs(g[0]->dorp.lift.s-g[1]->dorp.lift.s)); if(t>15. && !g[0]->dorp.lift.way && !g[1]->dorp.lift.way) break; } std::printf("two in the cabin: %.0f s, at most %.2f m apart\n",t,off); Must(off<1.2,"the cabin is at the same place for both"); Must(std::abs(g[0]->Player().z-SummitTop)<4.,"both arrive");
    // Behind each other on one sledge.
    const dorp::V s=dorp::Slee().At(1.5); for(int i=0;i<2;i++) Put(*g[i],s.x-1.-i*.6,s.y-1.,s.z+.6); g[0]->dorp.Off(); g[1]->dorp.Off(); Wait(.4); c[0].use=true; Tick(); Wait(.4); Must(g[1]->dorp.Near(*g[1])==Dorp::Offer::Behind,"he may sit behind him"); c[1].use=true; Tick(); Wait(.2); Must(g[1]->dorp.on==Dorp::Behind,"behind his friend");
    double apart=0.; t=0.; while(t<160. && g[0]->dorp.on==Dorp::Sledge) { c[0].go=1.; Tick(); t+=Dt; if(g[1]->dorp.on==Dorp::Behind) apart=std::max(apart,std::hypot(g[0]->Player().x-g[1]->Player().x,g[0]->Player().y-g[1]->Player().y)); } std::printf("two on a sledge: %.0f s, seats at most %.1f m apart\n",t,apart); Must(apart<6. && t<150.,"they stay together"); Wait(3.); Must(!g[1]->dorp.Busy(),"and both get off");
}

// The farm: round on the mill, off it low and high, piglets that come and stay in their pen, hay that catches him, milk and eggs.
const dorp::Huis& House(const char* naam) { for(const auto& h:dorp::Huizen()) if(!std::strcmp(h.naam,naam)) return h; std::printf("no house %s\n",naam); std::exit(1); }
bool Near(Game& g,Dorp::Offer what) { return g.dorp.Near(g)==what; }
int Thing(Game& g,Dorp::Kind k) { for(size_t i=0;i<g.dorp.things.size();i++) if(g.dorp.things[i].kind==k) return int(i); return -1; }
void Mill()
{
    auto g=World(); Run(*g,.2); Must(g->dorp.molen.er,"there is a mill"); const dorp::V v=g->dorp.Voet();
    double low=1.e9,high=-1.e9; for(double t=0.;t<18.;t+=.05) { g->dorp.molen.klok=t; for(int k=0;k<4;k++) { const dorp::V s=g->dorp.Schommel(k,0.).at; low=std::min(low,s.z-Terrain(s.x,s.y)); high=std::max(high,s.z-Terrain(s.x,s.y)); } }
    std::printf("mill: the seats go from %.2f to %.1f m above the ground, once round in %.0f s\n",low,high,2.*Pi/Dorp::Toer); Must(low>.35 && low<1.,"low enough to sit down on");
    for(int way=0;way<3;way++) {
        Put(*g,v.x+.5,v.y+1.2,Terrain(v.x,v.y)); Run(*g,.4); Must(Near(*g,Dorp::Offer::Wiek),"E at the mill"); Press(*g); double t=0.; while(t<8. && g->dorp.on!=Dorp::Wiek) { Run(*g,Dt); t+=Dt; }
        Must(g->dorp.on==Dorp::Wiek,"a swing takes him along"); std::printf("  after %.1f s he sits",t);
        double leap=0.; Pose was=g->Player(); const double stay=way==0?18.6:way==1?9.:4.3; for(double u=0.;u<stay;u+=Dt) { Control c; c.steer=way==1?1.:0.; g->Step(c,Dt); const Pose& p=g->Player(); if(u>.1) leap=std::max(leap,std::hypot(std::hypot(p.x-was.x,p.y-was.y),p.z-was.z)); was=p; }
        std::printf(", at most %.3f m a frame, swings to %.2f, stars %d, %.1f m up\n",leap,g->dorp.molen.zw,g->dorp.stars,g->Player().z-Terrain(v.x,v.y)); Must(leap<.16,"smooth"); if(way==0) Must(g->dorp.stars&32,"once round counts");
        const double up=g->Player().z-Terrain(v.x,v.y); Control c; c.jump=way!=0; c.use=way==0; g->Step(c,Dt); Must(!g->dorp.Busy(),"E or the space bar lets go"); if(up>8.) Must(g->chute,"with a parachute");
        for(double u=0.;u<25. && g->airborne;u+=Dt) g->Step(Control(),Dt);
        std::printf("  down at %.1f m from the mill\n",std::hypot(g->Player().x-v.x,g->Player().y-v.y)); Free(*g,"off the mill "+std::to_string(way));
    }
}
void Pigs()
{
    auto g=World(); Run(*g,.2); const dorp::Huis& h=House("Varkenshok"); const auto Spread=[&](double& in) { double far=0.; in=1.e9; for(int i=0;i<Dorp::Biggen;i++) { const auto& b=g->dorp.biggen[size_t(i)]; const dorp::V a=g->dorp.BigAt(i); far=std::max(far,std::hypot(a.x-g->Player().x,a.y-g->Player().y)); in=std::min({in,b.u+6.4,6.4-b.u,b.w+8.9,-.2-b.w}); } return far; };
    // Outside at the fence they come to him, inside they crowd round him.
    double in=0.; dorp::V a=dorp::Buiten(h,-1.,1.6,0.); Put(*g,a.x,a.y,h.z+.05); const double before=Spread(in); Run(*g,7.); const double fence=Spread(in); Must(in>0.,"they stay in their pen"); Must(fence<4.2,"they come to the fence");
    a=dorp::Buiten(h,3.4,-3.6,0.); Put(*g,a.x,a.y,h.z+.05); Run(*g,6.); const double crowd=Spread(in); double close=1.e9,rush=0.; dorp::V last[5]; for(int i=0;i<5;i++) last[i]=g->dorp.BigAt(i);
    for(double t=0.;t<6.;t+=Dt) { Control c; c.go=std::sin(t*2.)>0.?1.:0.; c.jump=std::fmod(t,1.5)<Dt; g->Step(c,Dt); for(int i=0;i<5;i++) { const dorp::V p=g->dorp.BigAt(i); rush=std::max(rush,std::hypot(p.x-last[i].x,p.y-last[i].y)/Dt); last[i]=p; for(int j=0;j<i;j++) close=std::min(close,std::hypot(p.x-g->dorp.BigAt(j).x,p.y-g->dorp.BigAt(j).y)); } }
    const double after=Spread(in); std::printf("piglets: farthest %.1f m before, %.1f at the fence, %.1f round him, %.1f on the run; at most %.1f m/s, nearest to each other %.2f m\n",before,fence,crowd,after,rush,close);
    Must(crowd<3.,"they crowd round him"); Must(in>0.,"they stay in"); Must(rush<6.,"they do not jump"); Must(close>.3,"not in each other");
    a=dorp::Buiten(h,3.4,-3.6,0.); Put(*g,a.x,a.y,h.z+.05); Run(*g,5.); Must(Near(*g,Dorp::Offer::Thing),"E strokes one"); const int n=g->dorp.thing; if(n>=0) Must(g->dorp.things[size_t(n)].kind==Dorp::Kind::Big,"a piglet"); const int had=g->dorp.events; Press(*g); Must(g->dorp.events>had,"it grunts");
    // Out through the gate on his own feet.
    a=dorp::Buiten(h,3.71,-1.5,0.); Put(*g,a.x,a.y,h.z+.05,h.yaw); Control c; c.go=1.; c.viewYaw=h.yaw; Run(*g,1.6,c); const double out=(g->Player().x-h.x)*std::cos(h.yaw)+(g->Player().y-h.y)*std::sin(h.yaw); std::printf("  through the gate: %.1f m outside\n",out); Must(out>.6,"the gate lets him out");
}
void Hay()
{
    auto g=World(); Run(*g,.2); const dorp::Huis& h=House("Hooischuur"); Must(g->dorp.heeftHooi,"there is hay");
    // Up the stairs to the loft, on his own feet, and over the edge.
    dorp::V a=dorp::Buiten(h,-5.45,-1.6,0.); Put(*g,a.x,a.y,h.z+.05,h.yaw+Pi); Control c; c.go=1.; c.viewYaw=h.yaw+Pi; double t=0.; while(t<9. && g->Player().z<h.z+3.1) { g->Step(c,Dt); t+=Dt; }
    std::printf("hay: up the stairs in %.1f s, %.2f m high\n",t,g->Player().z-h.z); Must(g->Player().z>h.z+3.1,"the stairs take him to the loft");
    a=dorp::Buiten(h,.4,-9.3,3.3); Put(*g,a.x,a.y,h.z+3.35,h.yaw); double top=0.; int falls=0; const int had=g->dorp.events; t=0.; while(t<7.) { Control q; q.go=t<.9?1.:0.; q.viewYaw=h.yaw; g->Step(q,Dt); t+=Dt; if(t>1.2) top=std::max(top,g->Player().z-h.z); } for(int i=had;i<g->dorp.events;i++) if(g->dorp.ring[size_t(i&63)].what==Dorp::Say::Hooi) ++falls;
    std::printf("  over the edge: %d times into the hay, thrown up to %.1f m, ends %.2f m high\n",falls,top,g->Player().z-h.z); Must(falls>=1 && falls<6,"the hay catches him"); Must(!g->airborne,"and he comes to rest"); Free(*g,"in the hay");
}
void Chores()
{
    auto g=World(); Run(*g,.2);
    for(const Dorp::Kind k:{Dorp::Kind::Melk,Dorp::Kind::Ei}) {
        const int i=Thing(*g,k); Must(i>=0,"it is there"); if(i<0) continue; const auto& t=g->dorp.things[size_t(i)]; const double co=std::cos(t.yaw),si=std::sin(t.yaw); bool found=false;
        for(double r=.6;r<1.9 && !found;r+=.15) for(int n=0;n<12 && !found;n++) { const double w=n*Pi/6.; const double x=t.at.x+std::cos(w)*r,y=t.at.y+std::sin(w)*r,f=g->Stand(x,y,t.at.z+.3); if(std::abs(f-t.at.z)>1.1) continue; Put(*g,x,y,f); Run(*g,.4); if(std::hypot(g->Player().x-x,g->Player().y-y)<.25 && Near(*g,Dorp::Offer::Thing) && g->dorp.thing==i) found=true; }
        (void)co; (void)si; Must(found,"he can stand where E does it"); if(!found) continue; int full=0; const int had=g->dorp.events; for(int n=0;n<12;n++) { Press(*g); Run(*g,k==Dorp::Kind::Melk?.45:1.4); } for(int e=std::max(had,g->dorp.events-63);e<g->dorp.events;e++) if(g->dorp.ring[size_t(e&63)].what==Dorp::Say::Vol) ++full;
        std::printf("%s: full %d times in twelve\n",k==Dorp::Kind::Melk?"milk":"eggs",full); Must(full>=1,"it gets full"); Free(*g,"beside it");
    }
}
void Together()
{
    std::unique_ptr<Game> g[2]={World(),World()}; Control c[2]; double now=100.; g[1]->dorp.molen.klok=7.7;
    const auto Tick=[&] { now+=Dt; for(int i=0;i<2;i++) { Words& s=g[i]->words; s.on=true; s.me=i; s.who=uint8_t(1u<<(1-i)); s.clock=now; auto& f=g[i]->company.all[size_t(1-i)]; const Pose& p=g[1-i]->Player(); f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; } for(int i=0;i<2;i++) { g[i]->Step(c[i],Dt); c[i]=Control(); Words& s=g[i]->words; if(s.fresh>>int(Topic::Dorp)&1u) g[1-i]->words.Saw(Topic::Dorp,i,s.clock,s.shows[size_t(Topic::Dorp)]); s.fresh=0; for(const auto& w:s.out) if(w.topic==Topic::Dorp) g[1-i]->words.Heard(w.topic,i,w.bytes); s.out.clear(); } };
    for(int i=0;i<2;i++) Put(*g[i],FarmX+30.+i,FarmY+72.,Ground);
    for(double t=0.;t<12.;t+=Dt) Tick();
    const dorp::V a=g[0]->dorp.Voet(); for(int i=0;i<2;i++) Put(*g[i],a.x-.6+i*1.2,a.y+1.,Terrain(a.x,a.y)); for(double t=0.;t<.4;t+=Dt) Tick();
    c[0].use=c[1].use=true; Tick(); double t=0.; while(t<16. && !(t>1. && g[0]->dorp.on==Dorp::Wiek && g[1]->dorp.on==Dorp::Wiek)) { Tick(); t+=Dt; }
    const dorp::V p=g[0]->dorp.Pin(0),q=g[1]->dorp.Pin(0); std::printf("two on the mill after %.1f s, on sail %d and %d; the sails differ %.2f m\n",t,g[0]->dorp.molen.wiek,g[1]->dorp.molen.wiek,std::hypot(std::hypot(p.x-q.x,p.y-q.y),p.z-q.z));
    Must(g[0]->dorp.on==Dorp::Wiek && g[1]->dorp.on==Dorp::Wiek,"both sit"); Must(g[0]->dorp.molen.wiek!=g[1]->dorp.molen.wiek,"each on a swing of his own"); Must(std::hypot(std::hypot(p.x-q.x,p.y-q.y),p.z-q.z)<.4,"the same mill for both");
}

// The racing village: four wheels, the flag, the cup, chips, up the stairs and down the slide.
void Races()
{
    auto g=World(); dorp::Glijbanen(g->chutes); Run(*g,.2); int cars=0; const auto Count=[&](Dorp::Say s,int from) { int n=0; for(int e=std::max(from,g->dorp.events-63);e<g->dorp.events;e++) if(g->dorp.ring[size_t(e&63)].what==s) ++n; return n; };
    for(size_t i=0;i<g->dorp.things.size();i++) {
        const Dorp::Thing t=g->dorp.things[i]; if(t.kind!=Dorp::Kind::Wiel || t.eerst!=int(i)) continue;
        ++cars; const int had=g->dorp.events;
        // Round the car on his own feet: to each wheel, E, and on to the next.
        for(int k=0;k<4;k++) {
            const auto& w=g->dorp.things[i+size_t(k)]; const double side=k%2?1.:-1.; const dorp::V at{w.at.x+side*1.15*std::sin(w.yaw),w.at.y-side*1.15*std::cos(w.yaw),w.at.z};
            Put(*g,at.x,at.y,g->Stand(at.x,at.y,w.at.z)); Run(*g,.2); Must(Near(*g,Dorp::Offer::Thing) && g->dorp.thing==int(i)+k,"E changes wheel "+std::to_string(k)); Press(*g); if(k==0) { Run(*g,.1); Must(!Near(*g,Dorp::Offer::Thing) || g->dorp.thing!=int(i),"not twice"); }
        }
        Must(Count(Dorp::Say::Wiel,had)==4,"four wheels"); Run(*g,1.5); Must(Count(Dorp::Say::Klaar,had)==1,"done once"); Must(g->dorp.things[i].v>0.,"the engine runs"); Run(*g,8.); Must(g->dorp.things[i].count==0 && g->dorp.things[i].v<=0.,"the next car");
        Free(*g,"at the car");
    }
    std::printf("cars to change wheels of: %d, the quickest %.1f s\n",cars,g->dorp.snelst); Must(cars==4 && (g->dorp.stars&128),"two at each circuit");
    int flags=0,cups=0,chips=0;
    for(size_t i=0;i<g->dorp.things.size();i++) {
        const Dorp::Thing t=g->dorp.things[i]; const bool flag=t.kind==Dorp::Kind::Vlag,cup=t.kind==Dorp::Kind::Bokaal,chip=t.kind==Dorp::Kind::Friet; if(!flag && !cup && !chip) continue;
        Put(*g,t.at.x,t.at.y,g->Stand(t.at.x,t.at.y,t.at.z+.3)); Run(*g,.3); Must(std::abs(g->Player().z-t.at.z)<.35,"he stands there ("+std::to_string(g->Player().z-t.at.z)+")"); const int had=g->dorp.events; Must(Near(*g,Dorp::Offer::Thing) && g->dorp.thing==int(i),"E does it"); Press(*g); Run(*g,3.2);
        if(flag) { ++flags; Must(Count(Dorp::Say::Vlag,had)==1,"the flag waves"); } if(cup) { ++cups; Must(Count(Dorp::Say::Bokaal,had)==1,"the cup"); } if(chip) { ++chips; Must(Count(Dorp::Say::Hap,had)==3,"three bites"); }
        Free(*g,flag?"on the flag tower":cup?"at the cup":"at the chips");
    }
    std::printf("flags %d, cups %d, chip stalls %d\n",flags,cups,chips); Must(flags==2 && cups==1 && chips==2,"all of them");
    // Up the steps of the flag tower, up the stairs of every team home, over the terrace and down the slide.
    int homes=0,towers=0;
    for(const dorp::Huis& h:dorp::Huizen()) {
        const bool home=!std::strncmp(h.naam,"Teamhuis",8),tower=!std::strcmp(h.naam,"Vlagtoren"); if(!home && !tower) continue;
        dorp::V a=home?dorp::Buiten(h,6.4,1.4,0.):dorp::Buiten(h,0.,-5.2,0.); Put(*g,a.x,a.y,g->Stand(a.x,a.y,h.z+.1)); Control c; c.go=1.; c.viewYaw=home?h.yaw+Pi:h.yaw; double t=0.,high=0.; const double want=home?3.35:1.6;
        while(t<9. && high<want) { g->Step(c,Dt); t+=Dt; high=std::max(high,g->Player().z-h.z); }
        std::printf("%s: up in %.1f s, %.2f m\n",h.naam,t,high); Must(high>=want,std::string("up the stairs of ")+h.naam); if(tower) { ++towers; continue; }
        ++homes; a=dorp::Buiten(h,-4.6,-.36,0.); Put(*g,a.x,a.y,h.z+3.45); Run(*g,.2); Must(g->Player().z>h.z+3.2,"he stands on the terrace"); c=Control(); c.go=1.; const dorp::V left=dorp::Buiten(h,-1.,0.,0.),zero=dorp::Buiten(h,0.,0.,0.); c.viewYaw=std::atan2(left.y-zero.y,left.x-zero.x);
        t=0.; bool slid=false; while(t<9. && !(slid && g->riding<0)) { g->Step(slid?Control():c,Dt); t+=Dt; slid|=g->Sliding(); } const dorp::V end=dorp::Buiten(h,-8.5,6.7,0.); std::printf("   down the slide in %.1f s, %.1f m from its end, %.2f high\n",t,std::hypot(g->Player().x-end.x,g->Player().y-end.y),g->Player().z-h.z);
        Must(slid && g->riding<0,"the slide takes him down"); Must(std::hypot(g->Player().x-end.x,g->Player().y-end.y)<2.5,"to its end"); Free(*g,"below the slide");
    }
    Must(homes==6 && towers==2,"six homes, two towers");
}

void Cost()
{
    auto g=World(); Run(*g,1.); const auto Time=[&](double x,double y) { Put(*g,x,y,Terrain(x,y)+.1); Run(*g,.3); const auto a=std::chrono::steady_clock::now(); for(int i=0;i<4000;i++) g->dorp.Step(*g,Control(),Dt); const auto b=std::chrono::steady_clock::now(); return std::chrono::duration<double,std::micro>(b-a).count()/4000.; };
    const double far=Time(2000.,300.),near=Time(WinterX,WinterY+20.); const auto a=std::chrono::steady_clock::now(); double sum=0.; for(int i=0;i<100000;i++) sum+=g->dorp.Floor(WinterX+(i%400),WinterY-(i%300),300.,0.); const auto b=std::chrono::steady_clock::now();
    std::printf("a step costs %.1f microseconds far away, %.1f in the village; a floor %.2f (%.0f)\n",far,near,std::chrono::duration<double,std::micro>(b-a).count()/1.e5,sum*0.); Must(near<60.,"cheap enough");
}

// The summit: up to the platform by car, down the run-in and over the edge, the lift, the cafe, the slide, the flag and the dome.
void Top()
{
    const double Tx=SummitX-77.,Ty=SummitY+8.5,Plat=SummitTop+14.,Kafe=SummitTop+31.;
    auto g=World(); dorp::Bergbanen(g->chutes); Run(*g,.2);
    const auto Count=[&](const Game& q,Dorp::Say s,int from) { int n=0; for(int e=std::max(from,q.dorp.events-63);e<q.dorp.events;e++) if(q.dorp.ring[size_t(e&63)].what==s) ++n; return n; };
    // By car up the way beside the run-in.
    { auto h=World(); h->SetActiveForTest(Vehicle(Parked+48)); Pose& p=h->fleet[size_t(Parked+48)]; p.x=SummitX-6.; p.y=SummitY+18.5; p.z=SummitTop; p.yaw=Pi; p.speed=0.; h->airborne=false; Control c; c.go=1.; c.boost=true; double t=0.; while(t<14. && h->Player().x>SummitX-60.) { h->Step(c,Dt); t+=Dt; }
      Control stop; stop.go=-1.; double v=0.; while(v<4. && h->Player().speed>.3) { h->Step(stop,Dt); v+=Dt; }
      std::printf("up beside the run-in in %.1f s, stands at (%.1f,%.1f), %.2f above the summit\n",t,h->Player().x-SummitX,h->Player().y-SummitY,h->Player().z-SummitTop); Must(std::abs(h->Player().z-Plat)<.4 && h->Player().x>SummitX-70.5,"a car gets onto the platform and stops there"); }
    // The jump, as trip 19 begins it.
    for(int gas=0;gas<2;gas++) {
        auto h=World(); h->SetActiveForTest(Vehicle(Parked+48)); h->fleet[size_t(Parked+48)]=Game::Home(Vehicle(Parked+48)); h->airborne=false; Run(*h,1.5); const Pose at=h->Player();
        Must(std::abs(at.z-Plat)<.3 && std::hypot(at.x-Game::Home(Vehicle(Parked+48)).x,at.y-Game::Home(Vehicle(Parked+48)).y)<.6,"the car waits on the platform ("+std::to_string(at.z-Plat)+")"); const int had=h->dorp.events;
        Control c; c.go=1.; c.boost=gas==1; double t=0.,edge=0.,most=0.,high=0.; bool flew=false; while(t<60.) { h->Step(c,Dt); t+=Dt; const Pose& p=h->Player(); if(!flew && h->dorp.vlucht.vliegt) { flew=true; edge=p.speed; c.boost=false; } high=std::max(high,p.z-SummitTop); most=std::max(most,p.speed); if(flew && !h->dorp.vlucht.vliegt) break; }
        const Pose end=h->Player(); std::printf("%s: over the edge with %.1f m/s, %.1f m high, %.0f m far in %.1f s, %d lamps; run-in %d, tones %d, landed %d; ends %.0f m lower\n",gas?"with the turbo":"with gas",edge,high,h->dorp.vlucht.verst,t,h->dorp.vlucht.lampen,Count(*h,Dorp::Say::Aanloop,had),Count(*h,Dorp::Say::Honderd,had),Count(*h,Dorp::Say::Geland,had),SummitTop-end.z);
        Must(flew,"he flies"); Must(h->dorp.vlucht.verst>100.,"at least a hundred metres"); Must(Count(*h,Dorp::Say::Aanloop,had)==1,"the crowd sees him come once"); Must(Count(*h,Dorp::Say::Geland,had)==1,"he lands once"); Must(Count(*h,Dorp::Say::Honderd,had)==h->dorp.vlucht.lampen,"a tone for every lamp");
        Control n; Run(*h,3.,n); c=Control(); c.go=1.; const Pose a=h->Player(); Run(*h,4.,c); const double on=std::hypot(h->Player().x-a.x,h->Player().y-a.y); std::printf("   drives on: %.0f m in 4 s\n",on); Must(on>8.,"he can drive on after the landing");
    }
    // The lift: he walks in, stands upstairs, and walks round to the slide.
    Put(*g,SummitX-66.9+3.4,Ty,Plat); Control c; c.go=1.; c.viewYaw=Pi; double t=0.; bool slid=false; while(t<25. && !(slid && g->riding<0)) { g->Step(slid?Control():c,Dt); t+=Dt; slid|=g->riding>=0; }
    std::printf("lift: %.1f s, he stands %.2f above the floor of the cafe, %.1f m from the tower\n",t,g->Player().z-Kafe,std::hypot(g->Player().x-Tx,g->Player().y-Ty)); Must(slid && std::abs(g->Player().z-Kafe)<.3,"the lift brings him to the terrace"); Free(*g,"out of the lift");
    Put(*g,Tx+6.9*std::cos(.4),Ty+6.9*std::sin(.4),Kafe); for(int k=2;k<=6;k++) { const double a=k*Pi/12.; const double wx=Tx+6.9*std::cos(a),wy=Ty+6.9*std::sin(a); for(double w=0.;w<4. && std::hypot(wx-g->Player().x,wy-g->Player().y)>.5;w+=Dt) { Control q; q.go=1.; q.viewYaw=std::atan2(wy-g->Player().y,wx-g->Player().x); g->Step(q,Dt); if(g->Sliding()) break; } }
    std::printf("round the terrace: (%.1f,%.1f) from the tower, %.2f\n",g->Player().x-Tx,g->Player().y-Ty,g->Player().z-Kafe); Must(std::abs(g->Player().x-Tx)<1.2 && g->Player().y-Ty>5.8 && std::abs(g->Player().z-Kafe)<.4,"round the terrace to the slide");
    c=Control(); c.go=1.; c.viewYaw=Pi*.5; t=0.; slid=false; double low=1.e9; while(t<30. && !(slid && g->riding<0)) { g->Step(slid?Control():c,Dt); t+=Dt; slid|=g->Sliding(); low=std::min(low,g->Player().z-Plat); }
    std::printf("slide: %.1f s, ends (%.1f,%.1f) from the tower, %.2f above the platform\n",t,g->Player().x-Tx,g->Player().y-Ty,g->Player().z-Plat); Must(slid && std::abs(g->Player().z-Plat)<.5,"the slide ends on the platform"); Free(*g,"below the slide of the tower");
    // Into the cafe, and the flag and the dome.
    Put(*g,Tx+5.8,Ty,Kafe); c=Control(); c.go=1.; c.viewYaw=Pi; Run(*g,1.1,c); Must(g->Player().x-Tx<4.2,"into the glass room ("+std::to_string(g->Player().x-Tx)+")"); Free(*g,"in the cafe");
    int flags=0,domes=0;
    for(size_t i=0;i<g->dorp.things.size();i++) {
        const Dorp::Thing q=g->dorp.things[i]; const bool flag=q.kind==Dorp::Kind::Hijs,dome=q.kind==Dorp::Kind::Ster; if(!flag && !dome) continue;
        Put(*g,q.at.x,q.at.y,g->Stand(q.at.x,q.at.y,q.at.z+.3)); Run(*g,.3); const int had=g->dorp.events; Must(Near(*g,Dorp::Offer::Thing) && g->dorp.thing==int(i),flag?"E hoists":"E turns the dome");
        if(flag) { ++flags; int n=0; for(;n<20 && g->dorp.things[i].v<1.;n++) { Press(*g); Run(*g,.3); } Run(*g,4.); std::printf("flag: %d times E, it flies %d\n",n,Count(*g,Dorp::Say::Wappert,had)); Must(n<=8 && Count(*g,Dorp::Say::Wappert,had)==1 && (g->dorp.stars&512),"the flag flies"); Run(*g,15.); Press(*g); Run(*g,10.); Must(g->dorp.things[i].a<.05,"and comes down again"); }
        else { ++domes; Press(*g); Run(*g,7.); Must(Count(*g,Dorp::Say::Koepel,had)==1 && Count(*g,Dorp::Say::Ster,had)==1,"the dome turns and a star falls"); }
        Free(*g,flag?"at the flag":"at the dome");
    }
    Must(flags==1 && domes==1,"one flag, one dome");
    // Everybody in the stands stands on a step.
    double off=0.; int people=0; for(const dorp::Kijker& k:dorp::Kijkers()) { ++people; off=std::max(off,std::abs(g->Stand(k.at.x,k.at.y,k.at.z+.2)-k.at.z)); } std::printf("%d people in the stands, at most %.2f m off their step\n",people,off); Must(people>40 && off<.12,"nobody floats in the stands");
}
// The beach: along the boardwalk and through the gaps in its wall, up the tower and down both slides into the sea, out of the water again, the jump by car, the bucket, the drums.
void Sea()
{
    auto g=World(); dorp::Zeebanen(g->chutes); Run(*g,.2);
    const auto Count=[&](const Game& q,Dorp::Say s,int from) { int n=0; for(int e=std::max(from,q.dorp.events-63);e<q.dorp.events;e++) if(q.dorp.ring[size_t(e&63)].what==s) ++n; return n; };
    const auto Beside=[&](double s,double out,double* land=nullptr) { dorp::V2 d; const dorp::V2 q=dorp::Promenade(s,&d); if(land) *land=std::atan2(-d.x,d.y); return dorp::V2{BeachX+q.x+d.y*out,BeachY+q.y-d.x*out}; };
    const double Long=dorp::PromenadeLang(); Must(g->chutes.size()==2,"two slides"); Must(Long>300. && Long<340.,"the boardwalk is as long as the drawn one ("+std::to_string(Long)+")");
    // The whole boardwalk on foot, following its middle; and the line knows which side is the sea.
    { double s=2.,low=9.,high=-9.; const dorp::V2 a=Beside(s,0.); Put(*g,a.x,a.y,Ground+.1); double t=0.; while(t<120. && s<Long-3.) { const Pose& q=g->Player(); while(s<Long-1. && std::hypot(Beside(s,0.).x-q.x,Beside(s,0.).y-q.y)<3.) s+=.5; const dorp::V2 b=Beside(s,0.); Control c; c.go=1.; c.boost=true; c.viewYaw=std::atan2(b.y-q.y,b.x-q.x); g->Step(c,Dt); t+=Dt; low=std::min(low,q.z); high=std::max(high,q.z); }
      std::printf("boardwalk: %.0f m, he runs it in %.0f s, floor %.2f to %.2f\n",Long,t,low,high); Must(s>=Long-3.,"he gets to the end of it (stuck at "+std::to_string(s)+")"); Must(low>Ground-.3 && high<Ground+.5,"level all the way"); }
    for(double s=5.;s<Long;s+=20.) { const dorp::V2 a=Beside(s,8.),b=Beside(s,-8.); Must(dorp::Landzij(a.x-BeachX,a.y-BeachY)>6. && dorp::Landzij(b.x-BeachX,b.y-BeachY)<-6.,"land and sea at "+std::to_string(s)); Must(Strand(b.x,b.y)>.4 && Strand(a.x,a.y)<.01,"sand below, none above at "+std::to_string(s)); }
    // From the sand back up to the boardwalk, everywhere: over or round the seat wall.
    // What stands on the sand (a lounger, a parasol) has a wall as large as it is drawn: held by one, he takes two steps aside and goes on, as a child does.
    { int shut=0,round=0; for(double s=20.;s<Long-20.;s+=11.) { double land=0.; const dorp::V2 a=Beside(s,-13.,&land); if(std::abs(a.y-BeachY-dorp::PierY)<9.) continue; const double z=g->Stand(a.x,a.y,Terrain(a.x,a.y)+.4); if(g->Obstructed(a.x,a.y,z+.05,.34,1.5)) continue;
        bool up=false; for(double aside:{0.,1.,-1.}) { Put(*g,a.x,a.y,z); Control c; c.go=1.; if(aside!=0.) { c.viewYaw=land+aside*Pi*.5; for(double t=0.;t<.9;t+=Dt) g->Step(c,Dt); } c.viewYaw=land; for(double t=0.;t<7.;t+=Dt) g->Step(c,Dt); const Pose& q=g->Player(); if(dorp::Landzij(q.x-BeachX,q.y-BeachY)>=-4.4) { up=true; round+=aside!=0.; break; }
            const Block* by=nullptr; for(const Block& b:g->walls) if(b.top>q.z+.3 && b.low<q.z+1.4 && (!by || b.Away(q.x,q.y)<by->Away(q.x,q.y))) by=&b;
            std::printf("  held on the sand at %.0f, %.1f from the boardwalk%s",s,dorp::Landzij(q.x-BeachX,q.y-BeachY),aside==0.?"":", going round as well"); if(by) std::printf(" by a%s wall of %.1f x %.1f, %.1f high at (%.1f,%.1f)",by->firm?" measured":"",by->halfX*2.,by->halfY*2.,by->top-q.z,by->x,by->y); std::printf("\n"); }
        shut+=!up; }
      std::printf("from the sand onto the boardwalk: %d times round something\n",round); Must(shut==0,"from the sand onto the boardwalk ("+std::to_string(shut)+" times held)"); }
    // Up the tower from the pier; down each slide; into the water; and out of it again onto the pier.
    const dorp::Huis& toren=House("Duiktoren"); const auto Way=[&](double u,double w) { const dorp::V a=dorp::Buiten(toren,u,w,0.),o=dorp::Buiten(toren,0.,0.,0.); return std::atan2(a.y-o.y,a.x-o.x); };
    { const dorp::V a=dorp::Buiten(toren,0.,1.2,0.); Put(*g,a.x,a.y,toren.z+.02); Control c; c.go=1.; c.viewYaw=Way(0.,-1.); double t=0.; while(t<14. && g->Player().z<toren.z+6.5) { g->Step(c,Dt); t+=Dt; } std::printf("tower: up in %.1f s, %.2f m\n",t,g->Player().z-toren.z); Must(g->Player().z>toren.z+6.5,"up the stairs of the tower"); }
    for(int k=0;k<2;k++) {
        const dorp::V a=dorp::Buiten(toren,k?1.32:-1.32,-10.2,6.62); Put(*g,a.x,a.y,a.z); Run(*g,.6); Must(g->riding<0 && g->Player().z>toren.z+6.4,"he can stand on the tower"); Control c; c.go=1.; c.viewYaw=Way(0.,-1.);
        double t=0.; bool slid=false; while(t<20. && !g->Swimming()) { g->Step(slid?Control():c,Dt); t+=Dt; slid|=g->Sliding(); } const Pose in=g->Player();
        std::printf("slide %d: into the water after %.1f s, %.1f m from the pier\n",k+1,t,BeachX+dorp::KopWest-in.x); Must(slid,"the slide takes him"); Must(g->Swimming(),"he ends in the sea"); Must(in.x<BeachX+dorp::KopWest-2.,"clear of the pier");
        c.viewYaw=0.; t=0.; while(t<40. && (g->Swimming() || g->Player().z<Ground)) { g->Step(c,Dt); t+=Dt; } std::printf("   out of it again after %.1f s, at (%.1f,%.1f) %.2f\n",t,g->Player().x-BeachX,g->Player().y-BeachY,g->Player().z-Ground); Must(!g->Swimming() && g->Player().z>Ground-.1,"he climbs out onto the pier"); Free(*g,"back on the pier");
    }
    // The jump: the car waits at the root of the pier, full gas.
    { auto h=World(); const int lot=Parked+37; h->SetActiveForTest(Vehicle(lot)); h->fleet[size_t(lot)]=Game::Home(Vehicle(lot)); h->airborne=false; Run(*h,1.5); const Pose at=h->Player(); Must(std::abs(at.z-Ground)<.4,"the car stands at the pier ("+std::to_string(at.z-Ground)+")");
      Control c; c.go=1.; double t=0.,high=0.,edge=0.,v=0.; bool flew=false; while(t<25.) { h->Step(c,Dt); t+=Dt; const Pose& q=h->Player(); if(!flew && h->airborne && q.x<BeachX-40.) { flew=true; edge=q.x; v=q.speed; } high=std::max(high,q.z-Ground); if(flew && !h->airborne) break; }
      std::printf("the jump by car: %.1f m/s, %.1f m high, %.0f m far in %.1f s; ends at (%.0f,%.0f) %.1f\n",v,high,edge-h->Player().x,t,h->Player().x-BeachX,h->Player().y-BeachY,h->Player().z); Must(flew,"it leaves the jump"); Must(high>4.,"high enough to laugh about"); for(double u=0.;u<12.;u+=Dt) h->Step(Control(),Dt); const Pose q=h->Player(); std::printf("   twelve seconds later: (%.0f,%.0f) %.1f, ride %d\n",q.x-BeachX,q.y-BeachY,q.z,int(h->active)); }
    // The bucket: by the rope, by itself, and he under it.
    { const int e=Thing(*g,Dorp::Kind::Emmer); Must(e>=0 && g->dorp.heeftEmmer,"there is a bucket"); if(e>=0) {
        const dorp::V at=g->dorp.things[size_t(e)].at; Put(*g,at.x,at.y,g->Stand(at.x,at.y,at.z+.3)); Run(*g,.4); Must(Near(*g,Dorp::Offer::Thing) && g->dorp.thing==e,"E at the rope"); int had=g->dorp.events; Press(*g); Run(*g,3.8); Must(Count(*g,Dorp::Say::Kiep,had)==1 && Count(*g,Dorp::Say::Plets,had)==1,"over it goes"); Free(*g,"at the rope");
        const dorp::V u=g->dorp.emmer; Put(*g,u.x+.6,u.y+.4,g->Stand(u.x+.6,u.y+.4,Ground+.3)); Run(*g,.2); g->dorp.nat=0.; had=g->dorp.events; double t=0.; while(t<60. && g->dorp.nat<=0.) { g->Step(Control(),Dt); t+=Dt; } std::printf("bucket: by itself after %.0f s, bell %d; he is wet: %.1f s, stars %d\n",t,Count(*g,Dorp::Say::Klokje,had),g->dorp.nat,g->dorp.stars); Must(g->dorp.nat>0. && t>20.,"he gets wet"); Must(Count(*g,Dorp::Say::Klokje,had)==1,"the bell warns"); Must(g->dorp.stars&2048,"it counts"); Run(*g,3.); Must(std::abs(g->dorp.things[size_t(e)].a)<.05,"and hangs upright again"); Free(*g,"under the bucket"); } }
    { const int e=Thing(*g,Dorp::Kind::Trom); Must(e>=0,"there are drums"); if(e>=0) { const dorp::V at=g->dorp.things[size_t(e)].at; bool can=false; for(int j=0;j<12 && !can;j++) { const double x=at.x+1.5*std::cos(j*Pi/6.),y=at.y+1.5*std::sin(j*Pi/6.),z=g->Stand(x,y,at.z+.5); if(g->Obstructed(x,y,z+.05,.34,1.5)) continue; Put(*g,x,y,z+.05); Run(*g,.3); can=g->dorp.thing==e; } Must(can,"E at the drums"); const int had=g->dorp.events; for(int i=0;i<4;i++) { Press(*g); Run(*g,.3); } Must(Count(*g,Dorp::Say::Trom,had)==4,"four taps, four tones"); } }
}
// Zonnedorp: the little train that keeps its timetable, stops at the platform, takes him round and never runs him over; the handles of the parade, the clock, the sunflowers.
void Sun()
{
    auto g=World(); const auto Count=[&](const Game& q,Dorp::Say s,int from) { int n=0; for(int e=std::max(from,q.dorp.events-63);e<q.dorp.events;e++) if(q.dorp.ring[size_t(e&63)].what==s) ++n; return n; };
    // The timetable: no jumps, one stop a round, always the platform.
    { double worst=0.,round=0.; dorp::Stoomtijd was=dorp::Stoom(0.); dorp::V at=dorp::Rijtuig(3,0.).at; int stops=0; for(double t=Dt;t<400.;t+=Dt) { const dorp::Stoomtijd q=dorp::Stoom(t); const dorp::V p=dorp::Rijtuig(3,t).at; worst=std::max(worst,std::abs(std::hypot(p.x-at.x,p.y-at.y)-q.v*Dt)); if(q.om<was.om-1.e-9) worst=99.; if(q.staat && !was.staat) { ++stops; if(round==0.) round=t; } was=q; at=p; }
      std::printf("train: %.0f m round in %.0f s, %d stops, largest slip %.3f m a step\n",dorp::OvaalLang(),round,stops,worst); Must(worst<.03,"the train runs smoothly"); Must(stops>=3,"it stops every round"); }
    const dorp::Huis& station=House("Zonnestation"); const dorp::Punt stil=dorp::Rijtuig(3,1.); { const double co=std::cos(station.yaw),si=std::sin(station.yaw),dx=stil.at.x-station.x,dy=stil.at.y-station.y,naast=dx*si-dy*co,voor=dx*co+dy*si; std::printf("the summer carriage stands %.1f m beside the door, %.1f m before the wall\n",naast,voor); Must(std::abs(naast)<9. && voor>5. && voor<9.,"it stands at the platform"); }
    // From the street up the steps, onto the platform, into the carriage.
    { Put(*g,VillageX+3.,VillageY-84.,Ground+.1); Control c; c.go=1.; c.viewYaw=-Pi*.5; double t=0.; while(t<9. && g->Player().z<Ground+.7) { g->Step(c,Dt); t+=Dt; } std::printf("onto the platform after %.1f s, %.2f m\n",t,g->Player().z-Ground); Must(g->Player().z>Ground+.7,"up the steps to the platform"); }
    const auto Aboard=[&](Game& q) { q.dorp.stoomklok=2.; const dorp::V p=dorp::Buiten(station,4.,3.6,.80); Put(q,p.x,p.y,p.z+.02); Run(q,.5); Must(Near(q,Dorp::Offer::Zomer),"E beside the carriage"); Press(q); Must(q.dorp.on==Dorp::Zomer,"he sits in it"); };
    Aboard(*g); { const int had=g->dorp.events; Run(*g,1.); Control c; c.horn=true; g->Step(c,Dt); c.horn=false; Must(Count(*g,Dorp::Say::Stoomfluit,had)==1,"the horn pulls the whistle"); double t=0.; while(t<130. && !(t>30. && dorp::Stoom(g->dorp.stoomklok).staat)) { g->Step(c,Dt); t+=Dt; Must(g->dorp.on==Dorp::Zomer || t>129.,"he stays aboard"); if(g->dorp.on!=Dorp::Zomer) break; } std::printf("round with the train in %.0f s, stars %d\n",t,g->dorp.stars); Must(g->dorp.stars&8192,"a whole round counts"); Press(*g); Must(g->dorp.on==Dorp::None,"he gets off"); Run(*g,.5); Must(std::abs(g->Player().z-Ground-.80)<.1,"onto the platform ("+std::to_string(g->Player().z-Ground)+")"); Free(*g,"off at the station"); }
    for(double wait:{24.,45.,60.,88.}) { auto h=World(); Run(*h,.2); Aboard(*h); Run(*h,wait); if(h->dorp.on!=Dorp::Zomer) { Must(false,"aboard after "+std::to_string(wait)); continue; } Press(*h); const double r=std::hypot((h->Player().x-VillageX)/RailX,(h->Player().y-VillageY)/RailY); Must(r<.995,"to the side of the village"); Run(*h,2.); Free(*h,"off while it runs, at "+std::to_string(int(wait))); }
    // On the rails: it pushes him aside, it never runs through him. Every place once, on foot and by car.
    { int inside=0,hops=0; for(int k=0;k<40;k++) { auto h=World(); Run(*h,.15); const double s=dorp::OvaalLang()*k/40.; const dorp::V2 p=dorp::Ovaal(s); h->dorp.stoomklok=20.+k*.1; double start=1.e9; for(double t=20.;t<130.;t+=.1) { const dorp::V q=dorp::Rijtuig(0,t).at; if(std::hypot(q.x-p.x,q.y-p.y)<14. && dorp::Stoom(t).v>1.) { start=t; break; } } if(start>1.e8) continue; Put(*h,p.x,p.y,h->Stand(p.x,p.y,Ground+1.)); h->dorp.stoomklok=start-.5; const int had=h->dorp.events; for(double t=0.;t<7.;t+=Dt) { h->Step(Control(),Dt); const Pose& me=h->Player(); for(int i=0;i<4;i++) { const dorp::Punt q=dorp::Rijtuig(i,h->dorp.stoomklok); const double dx=me.x-q.at.x,dy=me.y-q.at.y; if(std::abs(dx*q.ahead.x+dy*q.ahead.y)<5. && std::abs(dy*q.ahead.x-dx*q.ahead.y)<1.1 && me.z<Ground+3.) { if(t>.3 && ++inside<20) std::printf("   inside: place %d (%.1f,%.1f) z %.2f, carriage %d, along %.2f aside %.2f, v %.2f, t %.2f\n",k,me.x-VillageX,me.y-VillageY,me.z-Ground,i,dx*q.ahead.x+dy*q.ahead.y,dy*q.ahead.x-dx*q.ahead.y,dorp::Stoom(h->dorp.stoomklok).v,t); } } } hops+=Count(*h,Dorp::Say::Zwiep,had)>0; Free(*h,"beside the rails at "+std::to_string(k)); }
      std::printf("on the rails: %d hops aside, %d steps inside a carriage\n",hops,inside); Must(inside==0,"never inside the train"); Must(hops>20,"it does push him"); }
    // The parade.
    { std::vector<int> draai; for(int i=0;i<int(g->dorp.things.size());i++) if(g->dorp.things[size_t(i)].kind==Dorp::Kind::Slinger) draai.push_back(i); Must(draai.size()==2,"two handles"); Must(g->dorp.things.size()<250,"the things fit in a byte ("+std::to_string(g->dorp.things.size())+")");
      for(int two=0;two<2;two++) { auto h=World(); Run(*h,.2); const dorp::V a=h->dorp.things[size_t(draai[0])].at; bool can=false; for(int j=0;j<12 && !can;j++) { const double x=a.x+1.2*std::cos(j*Pi/6.),y=a.y+1.2*std::sin(j*Pi/6.),z=h->Stand(x,y,a.z+.5); if(h->Obstructed(x,y,z+.05,.34,1.5)) continue; Put(*h,x,y,z+.05); Run(*h,.3); can=h->dorp.thing==draai[0]; } Must(can,"E at the handle"); const int had=h->dorp.events; int n=0; while(n<30 && h->dorp.stoet.feest<=0.) { Press(*h); if(two) h->dorp.Touch(*h,draai[1],false); Run(*h,.35); ++n; } std::printf("parade: %s after %d pulls\n",two?"two of them, feast":"alone, feast",n); Must(n<(two?6:14),"the feast comes"); Run(*h,2.); Must(Count(*h,Dorp::Say::Klokspel,had)>4,"it plays"); Run(*h,40.); Must(h->dorp.stoet.v<.05,"and comes to rest"); Free(*h,"at the handle"); } }
    // The clock strikes three at three.
    { auto h=World(); Put(*h,VillageX-20.,VillageY+4.,Ground+.1); h->weather.hour=14.97; Run(*h,.3); Must(h->weather.hour<15.,"not three yet"); const int had=h->dorp.events; Run(*h,8.); std::printf("at three it strikes %d times (%.2f h)\n",Count(*h,Dorp::Say::Slag,had),h->weather.hour); Must(Count(*h,Dorp::Say::Slag,had)==3,"three strokes at three"); }
    // The flowers.
    { const auto& all=dorp::Zonnebloemen(); double close=99.; for(size_t i=0;i<all.size();i++) for(size_t j=0;j<i;j++) close=std::min(close,std::hypot(all[i].at.x-all[j].at.x,all[i].at.y-all[j].at.y)); std::printf("%d sunflowers, closest %.2f m\n",int(all.size()),close); Must(all.size()>200 && all.size()<900,"a field of them"); Must(close>.9,"not in each other");
      const int e=Thing(*g,Dorp::Kind::Reus); Must(e>=0,"the giant"); const dorp::V a=g->dorp.things[size_t(e)].at; Put(*g,a.x+1.5,a.y,g->Stand(a.x+1.5,a.y,a.z+.6)); Run(*g,.3); Must(g->dorp.thing==e,"E at the giant"); Press(*g); Must(g->dorp.golf.t<.2 && g->dorp.golf.hoog>.9,"a wave through the field"); Free(*g,"at the giant");
      Put(*g,VillageX+40.,VillageY+48.,Ground+.1); Run(*g,2.); Control c; c.jump=true; g->Step(c,Dt); Run(*g,2.); Must(g->dorp.golf.t<1.9 && g->dorp.golf.hoog<.9,"a hop makes a small wave"); }
    { const int e=Thing(*g,Dorp::Kind::Perronbel); Must(e>=0,"the bell of the station"); const dorp::V a=g->dorp.things[size_t(e)].at; Put(*g,a.x,a.y,a.z+.02); Run(*g,.4); Must(g->dorp.thing==e,"E at the bell"); const int had=g->dorp.events; Press(*g); Run(*g,2.); Must(Count(*g,Dorp::Say::Perron,had)==1 && Count(*g,Dorp::Say::Stoomfluit,had)>=1,"and the train answers"); Free(*g,"at the bell"); }
}
// Treasure island: in between the teeth, up the stairs, down the tear, up in the barrel, down into the gold, along the rope to the ship; the tongue, the chest, the crosses.
void Skull()
{
    const auto New=[&] { auto g=World(); dorp::Schatbanen(g->chutes); Run(*g,.2); return g; };
    const auto Count=[&](const Game& q,Dorp::Say s,int from) { int n=0; for(int e=std::max(from,q.dorp.events-63);e<q.dorp.events;e++) if(q.dorp.ring[size_t(e&63)].what==s) ++n; return n; };
    const dorp::Huis& h=House("Schedel"); auto g=New(); Must(g->dorp.heeftSchedel,"there is a skull"); Must(g->dorp.things.size()<250,"the things fit in a byte ("+std::to_string(g->dorp.things.size())+")");
    const auto In=[&](const Pose& p) { const double dx=p.x-h.x,dy=p.y-h.y,co=std::cos(h.yaw),si=std::sin(h.yaw); return dorp::V{dx*si-dy*co,dx*co+dy*si,p.z-h.z}; };
    const auto Way_=[&](double x,double y) { const dorp::V a=dorp::Buiten(h,0.,0.,0.),b=dorp::Buiten(h,x,y,0.); return std::atan2(b.y-a.y,b.x-a.x); };
    const auto At=[&](Game& q,double x,double y,double z) { const dorp::V a=dorp::Buiten(h,x,y,z); Put(q,a.x,a.y,a.z+.03); };
    // Walks from here to there, in the axes of the skull.
    const auto Goes=[&](Game& q,double x,double y,double most) { double t=0.; Control c; c.go=1.; while(t<most) { const dorp::V p=In(q.Player()); if(std::hypot(p.x-x,p.y-y)<.45) break; c.viewYaw=Way_(x-p.x,y-p.y); q.Step(c,Dt); t+=Dt; } return t; };
    const auto Says=[&](const char* what,double t,const Game& q) { const dorp::V p=In(q.Player()); std::printf("%s: %.1f s, at (%.1f,%.1f) %.2f\n",what,t,p.x,p.y,p.z); };
    // From the jetty up the beach into the mouth.
    { Put(*g,TreasureX,TreasureY-136.,g->Stand(TreasureX,TreasureY-136.,Ground+1.)); const int had=g->dorp.events; double t=Goes(*g,0.,-3.,25.); Says("from the jetty between the teeth",t,*g); Must(In(g->Player()).y<-2.5,"he walks in"); Must(Count(*g,Dorp::Say::Lach,had)==1,"it laughs"); t=Goes(*g,-4.4,-9.4,6.); Says("round the gold",t,*g); Free(*g,"in the chamber"); }
    // Up the stairs.
    { At(*g,-5.8,-10.4,0.); double t=Goes(*g,-5.8,-20.4,8.); t+=Goes(*g,-4.8,-20.7,3.); t+=Goes(*g,5.6,-20.5,8.); t+=Goes(*g,5.7,-12.4,8.); Says("up the stairs",t,*g); Must(std::abs(In(g->Player()).z-10.2)<.12,"he stands on the gallery"); t=Goes(*g,5.4,-7.6,4.)+Goes(*g,4.5,-3.6,4.); Says("in the eye that looks out",t,*g); Must(std::abs(In(g->Player()).z-10.2)<.12,"boards in the eye"); Control c; c.go=1.; c.viewYaw=Way_(0.,1.); Run(*g,3.,c); Must(In(g->Player()).z>10.,"he does not fall out of it"); Free(*g,"in the eye");
      // Along the gallery past the barrel to the other eye, and down the tear.
      At(*g,4.6,-7.4,10.2); t=Goes(*g,-4.5,-7.3,6.); Must(g->riding<0,"the barrel lets him pass"); Says("along the gallery",t,*g); t=Goes(*g,-4.5,-1.7,5.); double u=0.; Control n; while(u<25. && !g->Sliding()) { g->Step(n,Dt); u+=Dt; } Must(g->Sliding(),"the tear takes him"); u=0.; while(u<25. && g->riding>=0) { g->Step(n,Dt); u+=Dt; } Run(*g,1.5); Says("down the tear",u,*g); Must(In(g->Player()).z<.6,"down on the beach"); Free(*g,"under the tear"); }
    // Up in the barrel, and through the hole into the gold.
    { At(*g,2.2,-8.1,10.2); Run(*g,.4); double t=Goes(*g,0.,-9.3,4.); double u=0.; while(u<20. && g->riding<0) { g->Step(Control(),Dt); u+=Dt; } Must(g->Lifting(),"the barrel takes him"); u=0.; while(u<20. && g->riding>=0) { g->Step(Control(),Dt); u+=Dt; } Says("up in the barrel",u,*g); Must(std::abs(In(g->Player()).z-25.1)<.15,"he stands on the crown"); Free(*g,"on the crown");
      At(*g,2.8,-12.6,25.1); Run(*g,.3); for(double w:{-1.,1.}) { At(*g,0.,-18.4,25.1); Control c; c.go=1.; c.viewYaw=Way_(w,-.2); Run(*g,3.,c); Must(In(g->Player()).z>25.,"the ropes hold him"); }
      At(*g,2.2,-13.4,25.1); Run(*g,.3); Must(g->riding<0,"beside the barrel he stays up"); const int had=g->dorp.events; Control c; c.go=1.; c.viewYaw=Way_(-2.2,-2.2); u=0.; while(u<3. && In(g->Player()).y>-14.9) { g->Step(c,Dt); u+=Dt; } double low=99.; int bounces=0; while(u<20.) { g->Step(Control(),Dt); u+=Dt; low=std::min(low,In(g->Player()).z); bounces=Count(*g,Dorp::Say::Munten,had); if(!g->airborne && bounces) break; } Says("down through the hole",u,*g); std::printf("   %d times up out of the gold, stars %d\n",bounces,g->dorp.stars); Must(bounces>=1,"into the gold with a splash"); Must(g->dorp.stars&(1<<23),"it counts"); Free(*g,"in the gold");
      // At a run from every side of the hole: always into the gold.
      { int in=0,all=0; for(const auto& f:{dorp::V2{0.,-19.},dorp::V2{3.2,-15.6},dorp::V2{-3.2,-15.6},dorp::V2{3.,-13.}}) for(bool leaps:{false,true}) { auto q=New(); At(*q,f.x,f.y,25.1); const int was=q->dorp.events; Control r; r.go=1.; r.boost=true; r.viewYaw=Way_(-f.x,-15.6-f.y); double v=0.; while(v<7.) { const dorp::V me=In(q->Player()); r.jump=leaps && std::hypot(me.x,me.y+15.6)<2.1; const bool near_=std::hypot(me.x,me.y+15.6)<1.2 || me.z<24.; q->Step(near_?Control():r,Dt); v+=Dt; } if(!leaps) { ++all; in+=Count(*q,Dorp::Say::Munten,was)>0; } { const dorp::V me=In(q->Player()); if(!Count(*q,Dorp::Say::Munten,was)) std::printf("   from (%.1f,%.1f) %d: ends at (%.1f,%.1f) %.2f\n",f.x,f.y,int(leaps),me.x,me.y,me.z); } Free(*q,"after the hole"); } std::printf("   at a run: %d of %d into the gold\n",in,all); Must(in==all,"at a run as well"); }
      t=Goes(*g,-3.6,-10.6,5.)+Goes(*g,0.,-6.,5.)+Goes(*g,0.,9.,8.); Says("out again by the mouth",t,*g); Must(In(g->Player()).y>8.,"he walks out over the tongue"); }
    // Along the rope to the ship.
    { At(*g,-2.2,-11.7,25.1); Run(*g,.4); const double t=Goes(*g,-3.6,-11.7,3.); double u=0.; while(u<3. && g->riding<0) { g->Step(Control(),Dt); u+=Dt; } Must(g->riding>=0 && !std::strcmp(g->chutes[size_t(g->riding)].id,"schatkabel"),"the rope takes him"); (void)t; u=0.; double least=99.; while(u<40. && g->riding>=0) { g->Step(Control(),Dt); u+=Dt; const Pose& p=g->Player(); if(u>1.) least=std::min(least,p.z-Terrain(p.x,p.y)); } std::printf("along the rope: %.1f s, never lower than %.1f m\n",u,least); Must(u>6. && u<16.,"a good ride"); Must(least>1.,"over the beach"); Run(*g,4.); std::printf("   ends at (%.1f,%.1f) %.2f\n",g->Player().x-TreasureX,g->Player().y-TreasureY,g->Player().z-Ground); Free(*g,"beside the ship"); }
    { auto q=New(); At(*q,-2.2,-11.7,25.1); Run(*q,.4); Goes(*q,-3.6,-11.7,3.); Run(*q,7.); Control c; c.jump=true; q->Step(c,Dt); Must(q->riding<0 && q->airborne,"he lets go when he likes"); Run(*q,5.); Free(*q,"let go halfway"); }
    // The tongue: a hop makes a high one, with two higher still.
    { At(*g,0.,2.,.6); Run(*g,1.); const double floor=g->Player().z; const int had=g->dorp.events; Control c; c.jump=true; g->Step(c,Dt); double high=0.; for(double t=0.;t<9.;t+=Dt) { g->Step(Control(),Dt); high=std::max(high,g->Player().z-floor); } std::printf("tongue: %.2f m thick, %d bounces, %.1f m high\n",floor-Ground,Count(*g,Dorp::Say::Tong,had),high); Must(floor>Ground+.3,"he stands on the tongue"); Must(Count(*g,Dorp::Say::Tong,had)>=2 && high>1.6,"it throws him up"); Must(high<8.,"not through the roof"); At(*g,0.,4.,.6); Free(*g,"on the tongue"); }
    { const int e=Thing(*g,Dorp::Kind::Kist); Must(e>=0,"a chest"); At(*g,0.,-18.9,.4); Run(*g,.6); Must(g->dorp.thing==e,"E at the chest"); Press(*g); Run(*g,1.); Must(g->dorp.things[size_t(e)].a>.9,"open it goes"); Run(*g,7.); Must(g->dorp.things[size_t(e)].a<.05,"and shut again"); }
    // Eight crosses, eight different things; the next time something else lies there.
    { auto q=New(); int n=0,first=-1; const int had=q->dorp.stars; for(size_t i=0;i<q->dorp.things.size();i++) if(q->dorp.things[i].kind==Dorp::Kind::Kruis) { const dorp::V a=q->dorp.things[i].at; Must(std::abs(Terrain(a.x,a.y)-Ground)<.06,"a cross lies flat"); Put(*q,a.x+1.2,a.y+.3,q->Stand(a.x+1.2,a.y+.3,Ground+.5)); Run(*q,.4); Must(q->dorp.thing==int(i),"E at a cross"); for(int k=0;k<5;k++) { Press(*q); Run(*q,.2); } Must(q->dorp.things[i].clock>0.,"up it comes"); if(first<0) first=int(i); ++n; }
      std::printf("%d crosses, stars %d\n",n,q->dorp.stars-had); Must(n==8 && (q->dorp.stars>>14&255)==255,"eight different things"); Must(q->dorp.stars>>22&1 && q->dorp.schatfeest>10.,"and a feast"); Run(*q,44.); Must(q->dorp.things[size_t(first)].clock<=0. && q->dorp.schatfeest<=0.,"the sand is smooth again"); const int was=int(q->dorp.things[size_t(first)].v); const dorp::V a=q->dorp.things[size_t(first)].at; Put(*q,a.x+1.2,a.y+.3,Ground+.1); Run(*q,.4); for(int k=0;k<5;k++) { Press(*q); Run(*q,.2); } Must(int(q->dorp.things[size_t(first)].v)!=was,"something else this time"); Free(*q,"beside the hole"); }
    // Wherever he stands inside he can go on.
    { auto q=World(); int n=0; uint32_t d=77u; const auto Any=[&](double a,double b) { d=d*1664525u+1013904223u; return a+(b-a)*double(d>>8)/16777216.; }; for(int k=0;k<400 && n<60;k++) { const double x=Any(-7.5,7.5),y=Any(-22.,4.),z=k%3?0.:10.2; const dorp::V a=dorp::Buiten(h,x,y,z); const double f=q->Stand(a.x,a.y,a.z+.5); if(std::abs(f-a.z)>1.9 || q->Obstructed(a.x,a.y,f+.05,.34,1.5)) continue; Put(*q,a.x,a.y,f+.03); ++n; Free(*q,"inside at ("+std::to_string(x)+","+std::to_string(y)+") "+std::to_string(f-Ground)); } std::printf("%d places inside tried\n",n); }
}
// The volcano: up in the cabin, out on the glass, jumping at the needle until the mountain answers, down over the ash; the geyser.
void Volcano()
{
    const auto New=[&] { auto g=World(); dorp::Vuurbanen(g->chutes); Run(*g,.2); return g; };
    const auto Count=[&](const Game& q,Dorp::Say s,int from) { int n=0; for(int e=std::max(from,q.dorp.events-63);e<q.dorp.events;e++) if(q.dorp.ring[size_t(e&63)].what==s) ++n; return n; };
    const dorp::Huis &top=House("Vuurtop"),&dal=House("Vuurdal"),&bron=House("Geiserbron");
    const auto In=[&](const dorp::Huis& h,const Pose& p) { const double dx=p.x-h.x,dy=p.y-h.y,co=std::cos(h.yaw),si=std::sin(h.yaw); return dorp::V{dx*si-dy*co,dx*co+dy*si,p.z-h.z}; };
    const auto At=[&](Game& q,const dorp::Huis& h,double x,double y,double z) { const dorp::V a=dorp::Buiten(h,x,y,z); Put(q,a.x,a.y,a.z+.03); };
    const auto Goes=[&](Game& q,const dorp::Huis& h,double x,double y,double most) { double t=0.; Control c; c.go=1.; const dorp::V a=dorp::Buiten(h,0.,0.,0.); while(t<most) { const dorp::V p=In(h,q.Player()); if(std::hypot(p.x-x,p.y-y)<.5) break; const dorp::V b=dorp::Buiten(h,x-p.x,y-p.y,0.); c.viewYaw=std::atan2(b.y-a.y,b.x-a.x); q.Step(c,Dt); t+=Dt; } return t; };
    const auto Says=[&](const char* what,double t,const dorp::Huis& h,const Game& q) { const dorp::V p=In(h,q.Player()); std::printf("%s: %.1f s, at (%.1f,%.1f) %.2f\n",what,t,p.x,p.y,p.z); };
    // From the end of the road up the steps, into the cabin, and out on the rim; on both sides.
    for(double kant:{-1.,1.}) {
        auto g=New(); const double rx=VolcanoX+150.,ry=VolcanoY-262.; Put(*g,rx,ry,Terrain(rx,ry)+.05); double t=Goes(*g,dal,kant*3.7,14.5,30.); Says("from the road to the steps",t,dal,*g); t=Goes(*g,dal,kant*3.7,2.,12.); Says("up the steps",t,dal,*g); Must(std::abs(In(dal,g->Player()).z)<.1,"he stands on the platform"); Must(g->riding<0,"and is not taken yet"); if(kant<0.) Free(*g,"on the platform below");
        t=Goes(*g,dal,kant*3.3,0.,5.); double u=0.; while(u<3. && g->riding<0) { g->Step(Control(),Dt); u+=Dt; } Must(g->Lifting(),"the cabin takes him"); u=0.; double least=99.; while(u<90. && g->riding>=0) { g->Step(Control(),Dt); u+=Dt; const Pose& p=g->Player(); least=std::min(least,p.z-Terrain(p.x,p.y)); }
        Says("up the mountain",u,top,*g); std::printf("  at least %.1f m above the rock\n",least); Must(u<60. && u>12.,"half a minute"); Must(std::abs(In(top,g->Player()).z)<.1,"he stands on the rim"); Run(*g,1.); Must(g->riding<0,"it does not take him down again by itself"); Free(*g,"on the rim");
        if(kant>0.) continue;
        t=Goes(*g,top,3.6,1.,8.)+Goes(*g,top,-8.,4.,8.)+Goes(*g,top,-34.,4.,14.); Says("out on the glass",t,top,*g); Must(In(top,g->Player()).x<-33. && std::abs(In(top,g->Player()).z)<.1,"the glass holds him"); for(int k=0;k<12;k++) { At(*g,top,-34.,4.,0.); Control c; c.go=1.; c.viewYaw=k*Pi/6.; Run(*g,2.5,c); const dorp::V p=In(top,g->Player()); if(p.x<-29.) { Must(std::abs(p.z)<.1 && std::hypot(p.x+34.,p.y-4.)<4.4,"the rail holds him"); if(std::abs(p.z)>=.1 || std::hypot(p.x+34.,p.y-4.)>=4.4) std::printf("  way %d: (%.1f,%.1f) %.2f\n",k,p.x,p.y,p.z); } }
        t=0.; At(*g,top,-33.,4.,0.); t=Goes(*g,top,-10.,4.,14.)+Goes(*g,top,-6.,-8.,8.); Goes(*g,top,-3.3,-10.,4.); u=0.; while(u<3. && g->riding<0) { g->Step(Control(),Dt); u+=Dt; } Must(g->Lifting(),"and down again if he likes"); u=0.; while(u<90. && g->riding>=0) { g->Step(Control(),Dt); u+=Dt; } Free(*g,"below again");
    }
    // The whole deck holds him, everywhere.
    { auto g=New(); int bad=0,n=0; for(double x=-12.4;x<17.2;x+=1.1) for(double y=-11.4;y<12.6;y+=1.1) { const dorp::V a=dorp::Buiten(top,x,y,.05); const double f=g->Stand(a.x,a.y,a.z); ++n; if(f<top.z-.05) { if(++bad<6) std::printf("  hole at (%.1f,%.1f): %.2f\n",x,y,f-top.z); } } std::printf("deck: %d of %d places without a floor\n",bad,n); Must(!bad,"no holes in the deck"); }
    // Jumping at the needle.
    { auto g=New(); At(*g,top,5.4,10.4,0.); Run(*g,.5); Must(g->dorp.beving>=0 && g->dorp.thing==g->dorp.beving,"E at the needle"); const int had=g->dorp.events; int jumps=0; double t=0.; while(t<30. && !g->dorp.uitbarstingen) { Control c; c.jump=!g->airborne && int(t*60.)%30==0; const bool was=g->airborne; g->Step(c,Dt); t+=Dt; if(!was && g->airborne) ++jumps; }
      std::printf("the needle: %d jumps, %.1f s, %d times it swung\n",jumps,t,Count(*g,Dorp::Say::Beving,had)); Must(g->dorp.uitbarstingen==1 && jumps<=9 && jumps>=4,"the mountain answers after a handful of jumps"); Must(g->dorp.stars>>25&1,"and that is a star bit"); Must(g->dorp.uitbarsting<1.,"now"); Run(*g,4.); const double v=g->dorp.things[size_t(g->dorp.beving)].v; Control c; c.jump=true; g->Step(c,Dt); Run(*g,2.); Must(g->dorp.things[size_t(g->dorp.beving)].v<=v+.01,"while it spits the needle rests"); Run(*g,8.); Must(g->dorp.Near(*g)==Dorp::Offer::Thing,"and then once more"); Free(*g,"at the needle"); }
    // Down over the ash: hands off, W, steering at the gongs, from side to side, hopping against the wall.
    static const char* const how[]={"hands off","only W","at the gongs","left and right","against the wall and hopping"};
    for(int k=0;k<5;k++) {
        auto g=New(); At(*g,top,15.6,5.3,0.); if(k==1) { At(*g,top,10.,5.3,0.); const double t=Goes(*g,top,18.4,7.2,6.); Says("through the gate",t,top,*g); } Run(*g,.4); Must(g->dorp.Near(*g)==Dorp::Offer::Sledge,"a board is waiting"); Press(*g); Must(g->dorp.on==Dorp::Sledge && g->dorp.slee.baan==1,"on the board, on the right run");
        double t=0.,most=0.,wall=0.,gee=0.,low=99.; int bells=0,hops=0; bool there=false,up=false; const dorp::Baan& b=dorp::Slee(1); const auto& l=dorp::Bellen(1);
        while(t<150. && g->dorp.on==Dorp::Sledge) { Control c; const auto& q=g->dorp.slee; if(k) c.go=1.; if(k==2 && q.volgende<int(l.size())) c.steer=std::clamp((l[size_t(q.volgende)].w-q.w)*6.-q.dw*.5,-1.,1.); if(k==3) c.steer=std::sin(t*2.1)>0.?1.:-1.; if(k==4) { c.steer=1.; c.jump=int(t*60.)%50==0; }
            g->Step(c,Dt); t+=Dt; most=std::max(most,q.v); wall=std::max(wall,std::abs(q.w)); gee=std::max(gee,q.v*q.v*std::abs(b.Bend(q.s))/9.81); if(q.hop>.05 && !up) ++hops; up=q.hop>.05; bells=std::max(bells,q.bellen); there|=q.klaar>0.; const Pose& p=g->Player(); low=std::min(low,p.z-Terrain(p.x,p.y)); if(!std::isfinite(p.x+p.y+p.z)) { Must(false,"he is somewhere"); break; } }
        std::printf("ash, %s: %.0f s, %.0f km/h, %d of %d gongs, %d hops, %.0f degrees up the wall, %.1f g sideways, least %.1f m above the ground\n",how[k],t,most*3.6,bells,int(l.size()),hops,wall*180./Pi,gee,low); Must(there,"he comes all the way down"); Must(t<100. && t>22.,"not over in a moment"); Must(gee<3.,"not flung out"); Must(low>-.2,"never through the ground"); if(k==2) Must(bells>=int(l.size())*6/10,"a song down the mountain"); Must(g->dorp.stars>>24&1,"noted"); Free(*g,"in the ash below");
    }
    // Off halfway: with an umbrella, or on his feet; he always gets down.
    for(double want:{40.,160.,260.,330.,480.}) { auto g=New(); At(*g,top,15.6,5.3,0.); Run(*g,.4); Press(*g); double t=0.; Control c; c.go=1.; while(g->dorp.slee.s<want && t<90.) { g->Step(c,Dt); t+=Dt; } Press(*g); Must(g->dorp.on==Dorp::None,"E lets go"); t=0.; while(t<60. && (g->airborne || t<1.)) { g->Step(Control(),Dt); t+=Dt; } const Pose& p=g->Player(); std::printf("off at %.0f m: %.0f s later on (%.0f,%.0f) %.1f, ground %.1f\n",want,t,p.x,p.y,p.z,Terrain(p.x,p.y)); Must(t<59.,"he comes down"); Free(*g,"off the ash run at "+std::to_string(int(want))); }
    // The winter run still is the winter run.
    { auto g=New(); const dorp::V s=dorp::Slee().At(1.5); Put(*g,s.x-1.,s.y-1.,s.z+.6); Run(*g,.5); Press(*g); Must(g->dorp.on==Dorp::Sledge && g->dorp.slee.baan==0,"snow is snow"); }
    // The geyser: water in the pipe, and up.
    { auto g=New(); At(*g,bron,0.,1.6,.1); Run(*g,.6); Must(g->dorp.geiser>=0 && g->dorp.thing==g->dorp.geiser,"E at the pipe"); const int had=g->dorp.events; Press(*g); double t=0.,high=-99.,when=0.; while(t<16.) { g->Step(Control(),Dt); t+=Dt; const double z=g->Player().z-bron.z; if(z>high) { high=z; when=t; } } std::printf("geyser: %.1f m high after %.1f s, back at %.2f\n",high,when,g->Player().z-bron.z);
      Must(high>9. && high<24.,"as high as a house"); Must(when>2.4,"first it bubbles"); Must(Count(*g,Dorp::Say::Water,had)==1 && Count(*g,Dorp::Say::Geiser,had)==1,"poured once, up once"); Must(!g->airborne && g->dorp.stars>>26&1,"and down again"); Free(*g,"beside the pipe"); }
}
// The filling station: in from the road, beside the pump, full by itself, and out on the other side; a push on the pump helps.
void Tank()
{
    const int car=Parked+48; int nth=0;
    for(const dorp::Huis& h:dorp::Huizen()) {
        if(std::strcmp(h.naam,"Tankplek")) continue;
        std::printf("filling station %d at (%.0f,%.0f)\n",++nth,h.x,h.y);
        const auto In=[&](const Pose& p) { const dorp::V o=dorp::Buiten(h,0.,0.,0.),u=dorp::Buiten(h,1.,0.,0.),v=dorp::Buiten(h,0.,1.,0.); return dorp::V{(p.x-o.x)*(u.x-o.x)+(p.y-o.y)*(u.y-o.y),(p.x-o.x)*(v.x-o.x)+(p.y-o.y)*(v.y-o.y),p.z-o.z}; };
        for(int lane=0;lane<2;lane++) {
            auto g=World(); g->SetActiveForTest(Vehicle(car)); Pose& p=g->fleet[size_t(car)]; const double dir=lane?-1.:1.; const dorp::V in=dorp::Buiten(h,-dir*15.,lane?6.9:2.1,.03),on=dorp::Buiten(h,-dir*14.,lane?6.9:2.1,.03); p=Pose(); p.x=in.x; p.y=in.y; p.z=in.z; p.yaw=std::atan2(on.y-in.y,on.x-in.x); g->airborne=false; Run(*g,.5);
            const int e=g->dorp.events; double t=0.,start=-1.,full=-1.; while(t<25. && full<0.) { Control c; const double left=5.2-In(g->Player()).x*dir; if(left>5.) c.go=g->Player().speed<5.?1.:0.; else c.brake=g->Player().speed>.4?1.:0.; if(left<-2.) break; g->Step(c,Dt); t+=Dt; for(int k=std::max(e,g->dorp.events-8);k<g->dorp.events;k++) { const auto what=g->dorp.ring[size_t(k&63)].what; if(what==Dorp::Say::Tank && start<0.) start=t; if(what==Dorp::Say::Getankt) full=t; } }
            const dorp::V at=In(g->Player()); std::printf("  lane %d: stands beside the pump after %.1f s at (%.1f,%.1f), full after %.1f s\n",lane,start,at.x,at.y,full); Must(start>0. && full>start+2. && full<start+5.,"a full tank by itself"); Must(g->dorp.stars>>27&1,"noted");
            const int had=g->dorp.events; Run(*g,6.); int again=0; for(int k=had;k<g->dorp.events;k++) again+=g->dorp.ring[size_t(k&63)].what==Dorp::Say::Getankt; Must(!again,"and only once while he stands there"); Control c; c.go=1.; Run(*g,4.,c); Must(In(g->Player()).x*dir>12.,"he drives out on the other side ("+std::to_string(In(g->Player()).x)+")");
        }
        if(nth==1) { auto g=World(); const dorp::V a=dorp::Buiten(h,-5.2,1.9,.05); Put(*g,a.x,a.y,a.z); Run(*g,.4); Must(g->dorp.thing>=0 && g->dorp.things[size_t(g->dorp.thing)].kind==Dorp::Kind::Tank,"E at the pump"); const int had=g->dorp.events; Press(*g); Run(*g,2.); Must(g->dorp.events>had,"it says glug"); Free(*g,"at the pump"); }
        // Flat under it and in front of it, no road or rail through it, no other house in it, and a drive to the road.
        double low=1.e9,high=-1.e9,drive=-1.e9; int through=0; for(double x=-20.;x<20.5;x+=1.) for(double y=-15.;y<16.5;y+=1.) { const dorp::V a=dorp::Buiten(h,x,y,0.); const double z=Terrain(a.x,a.y); low=std::min(low,z); (std::abs(y)<13.5?high:drive)=std::max(std::abs(y)<13.5?high:drive,z); through+=RailKeep(a.x,a.y); } std::printf("  ground %.2f .. %.2f, %d places on a railway\n",low,high,through); Must(high-h.z<.025 && low-h.z>-.3,"flat ground under the station"); Must(drive-h.z<.15,"no step up from the drive beside it"); Must(!through,"no railway through it");
        double road=1.e9; for(const CountryRoad& r:CountryRoads()) for(double s=0.;s<RoadLength(r);s+=2.) { const Waypoint w=RoadAt(r,s,nullptr); Pose q; q.x=w.x; q.y=w.y; q.z=w.z; const dorp::V o=In(q); if(std::hypot(std::max(0.,std::abs(o.x)-20.),std::max(0.,std::abs(o.y)-13.))<r.half) { if(!through) std::printf("  %s runs through it at (%.1f,%.1f)\n",r.id,o.x,o.y); ++through; } if(std::abs(o.x)<14. && o.y>0.) road=std::min(road,o.y-r.half); }
        std::printf("  the road begins %.1f m before it\n",road); Must(!through,"no road through it"); Must(road<17.5,"the drive reaches the road");
        for(const dorp::Huis& o:dorp::Huizen()) if(&o!=&h && std::hypot(o.x-h.x,o.y-h.y)<34.) { std::printf("  %s stands at %.0f m\n",o.naam,std::hypot(o.x-h.x,o.y-h.y)); Must(false,"no house in it"); }
    }
    Must(nth==4,"four stations");
}
// The signs with a face: they stand beside the road, wake up, laugh louder for whoever is fast, loudest for two, and bend instead of stopping him.
void Signs()
{
    const int car=Parked+48; auto g=World(); Run(*g,.1); int there=0,bad=0; for(const auto& b:g->dorp.borden) { there+=b.er; if(!b.er) std::printf("  gone: (%.0f,%.0f)\n",b.at.x,b.at.y); double near=1.e9; for(const auto& r:CountryRoads()) for(double s=0.;s<RoadLength(r);s+=3.) { const Waypoint w=RoadAt(r,s,nullptr); near=std::min(near,std::hypot(w.x-b.at.x,w.y-b.at.y)-r.half); } if(b.er && (near<1.1 || near>3.)) { ++bad; std::printf("  (%.0f,%.0f) stands %.1f m from the road\n",b.at.x,b.at.y,near); } for(const dorp::Huis& h:dorp::Huizen()) if(b.er && std::hypot(h.x-b.at.x,h.y-b.at.y)<24.) { ++bad; std::printf("  %s is too near\n",h.naam); } }
    std::printf("%d of %d signs stand\n",there,int(g->dorp.borden.size())); Must(there>=30 && there<=40,"enough signs"); Must(!bad,"beside the road");
    const auto Count=[&](const Game& q,Dorp::Say s,int from) { int n=0; for(int e=std::max(from,q.dorp.events-63);e<q.dorp.events;e++) n+=q.dorp.ring[size_t(e&63)].what==s; return n; };
    size_t which=0; for(size_t i=0;i<g->dorp.borden.size();i++) if(g->dorp.borden[i].er && std::abs(g->dorp.borden[i].at.z-Ground)<.3) { which=i; break; }
    // Slow, brisk and as fast as he can: 1, 2, 3. Beside the post, on the road.
    const double fast[]={6.,16.,27.}; for(int k=0;k<3;k++) {
        auto h=World(); h->SetActiveForTest(Vehicle(car)); Run(*h,.1); const Dorp::Bord b=h->dorp.borden[which]; const double go=b.yaw+Pi; Pose& p=h->fleet[size_t(car)]; const int had=h->dorp.events; int most=0;
        for(double t=-60./fast[k];t<30./fast[k];t+=Dt) { p=Pose(); p.x=b.at.x+std::sin(go)*3.6+std::cos(go)*fast[k]*t; p.y=b.at.y-std::cos(go)*3.6+std::sin(go)*fast[k]*t; p.z=b.at.z+.05; p.yaw=go; p.speed=fast[k]; h->airborne=false; h->Step(Control(),Dt); most=std::max(most,h->dorp.borden[which].hoe); }
        std::printf("by at %.0f m/s: face %d, laughed %d times\n",fast[k],most,Count(*h,Dorp::Say::Bordlach,had)); Must(most==k+1,"the face for that speed"); Must(Count(*h,Dorp::Say::Bordlach,had)==1,"it laughs once"); p.x+=300.; Run(*h,6.); Must(h->dorp.borden[which].hoe==0,"and falls asleep again");
    }
    // His friend came by just before him: together.
    { auto h=World(); h->SetActiveForTest(Vehicle(car)); Run(*h,.1); const Dorp::Bord b=h->dorp.borden[which]; const double go=b.yaw+Pi; Pose& p=h->fleet[size_t(car)]; const int had=h->dorp.events; auto& f=h->company.all[1];
      for(double t=-4.;t<3.;t+=Dt) { const auto At=[&](double u) { return dorp::V{b.at.x+std::sin(go)*3.6+std::cos(go)*14.*u,b.at.y-std::cos(go)*3.6+std::sin(go)*14.*u,b.at.z+.05}; }; const dorp::V q=At(t),r=At(t+1.5); p=Pose(); p.x=q.x; p.y=q.y; p.z=q.z; p.yaw=go; p.speed=14.; h->airborne=false; f.here=true; f.rides=true; f.x=r.x; f.y=r.y; f.z=r.z; f.vx=14.*std::cos(go); f.vy=14.*std::sin(go); h->Step(Control(),Dt); }
      std::printf("two in a row: laughed %d, together %d\n",Count(*h,Dorp::Say::Bordlach,had),Count(*h,Dorp::Say::Samenlach,had)); Must(Count(*h,Dorp::Say::Samenlach,had)==1,"together it is a party"); }
    // Right through the post: it bends, holds nobody, and stands up again.
    { auto h=World(); h->SetActiveForTest(Vehicle(car)); Run(*h,.1); const Dorp::Bord b=h->dorp.borden[which]; const double go=b.yaw+Pi; Pose& p=h->fleet[size_t(car)]; p=Pose(); p.x=b.at.x-std::cos(go)*25.; p.y=b.at.y-std::sin(go)*25.; p.z=b.at.z+.05; p.yaw=go; p.speed=12.; h->airborne=false; const int had=h->dorp.events; double most=0.,least=0.; Control c; c.go=1.; for(double t=0.;t<4.;t+=Dt) { h->Step(c,Dt); most=std::max(most,h->dorp.borden[which].buig); least=std::min(least,h->dorp.borden[which].buig); }
      const double past=(h->Player().x-b.at.x)*std::cos(go)+(h->Player().y-b.at.y)*std::sin(go); Run(*h,4.); std::printf("through the post: it bends %.2f and back %.2f, %d boing, he is %.0f m past it, rests at %.3f\n",most,least,Count(*h,Dorp::Say::Boing,had),past,h->dorp.borden[which].buig); Must(most>.5 && most<1.5,"it bends"); Must(past>8.,"it does not stop him"); Must(std::abs(h->dorp.borden[which].buig)<.03,"it stands up again"); }
    // On foot, running: it laughs too.
    { auto h=World(); Run(*h,.1); const Dorp::Bord b=h->dorp.borden[which]; const double go=b.yaw+Pi; Put(*h,b.at.x-std::cos(go)*22.+std::sin(go)*1.5,b.at.y-std::sin(go)*22.-std::cos(go)*1.5,b.at.z+.05); Control c; c.go=1.; c.boost=true; c.viewYaw=go; const int had=h->dorp.events; int most=0; for(double t=0.;t<7.;t+=Dt) { h->Step(c,Dt); most=std::max(most,h->dorp.borden[which].hoe); } std::printf("running: face %d, laughed %d\n",most,Count(*h,Dorp::Say::Bordlach,had)); Must(most>=2 && Count(*h,Dorp::Say::Bordlach,had)==1,"it laughs at whoever runs"); }
}
#include "DorpGrond.inl"
// Has anybody moved the land under a paving or a house since it was measured? And does no house stand on a country road?
void Land()
{
    std::map<std::string,std::array<double,3>> worst; std::map<std::string,int> off;
    for(const Tegel& t:Tegels) { const double d=Terrain(t.x,t.y)-t.land; if(std::abs(d)>.12) { ++off[t.plek]; auto& w=worst[t.plek]; if(std::abs(d)>std::abs(w[2])) w={t.x,t.y,d}; } }
    for(const auto& e:off) { const auto& w=worst[e.first]; Must(false,"the land lies as it did under the paving of "+e.first+": "+std::to_string(e.second)+" points moved, most at ("+std::to_string(int(w[0]))+","+std::to_string(int(w[1]))+") by "+std::to_string(w[2])+" m (Tools/dorp/grond.py)"); }
    int feet=0,road=0;
    for(const dorp::Huis& h:dorp::Huizen()) if(h.vorm && (h.gebied==dorp::Winter || h.gebied==dorp::Goud || h.gebied==dorp::Boer || h.gebied==dorp::Race || h.gebied==dorp::Kart || h.gebied==dorp::Zon)) {
        double low=0.,close=99.; dorp::V where{},near{}; const char* way="";
        for(int i=0;i<h.vorm->nDozen;i++) { const auto& d=h.vorm->dozen[i]; if(d.deck || d.low>.02) continue;
            for(double x:{double(d.x0),.5*(d.x0+d.x1),double(d.x1)}) for(double y:{double(d.y0),.5*(d.y0+d.y1),double(d.y1)}) { const dorp::V p=dorp::Buiten(h,x,y,0.); const double gap=h.z-Terrain(p.x,p.y); if(gap>low) { low=gap; where=p; }
                double away=0.,level=0.,along=0.; int w=0; if(RoadNear(p.x,p.y,20.,away,level,w,along) && std::abs(level-h.z)<3.5) { const auto& r=CountryRoads()[size_t(w)]; if(away-r.half<close) { close=away-r.half; near=p; way=r.id; } } } }
        ++feet; const double may=!std::strcmp(h.naam,"Berg2")?2.4:.35;      // that one has a foot of field stones
        if(low>may) Must(false,std::string(h.naam)+" stands on the ground: at ("+std::to_string(where.x)+","+std::to_string(where.y)+") it hangs "+std::to_string(low)+" m above it");
        if(close<.3) { ++road; Must(false,std::string(h.naam)+" stands beside the road, not on it: ("+std::to_string(near.x)+","+std::to_string(near.y)+") is "+std::to_string(close)+" m from the edge of "+way); }
    }
    // Nothing of ours stands where the traffic drives: not in a lane, not where it turns.
    auto net=std::make_unique<RoadNetwork>(); net->Build(); struct Stuk { Waypoint a,b; double half; }; std::vector<Stuk> asphalt;
    for(const auto& l:net->Lines()) for(size_t i=1;i<l.line.size();i++) asphalt.push_back({l.line[i-1],l.line[i],l.half-1.2});
    for(const auto& l:net->Turns()) for(size_t i=1;i<l.size();i++) asphalt.push_back({l[i-1],l[i],1.15});
    int inlane=0; for(const dorp::Huis& h:dorp::Huizen()) if(h.vorm) {
        std::vector<const Stuk*> by; for(const Stuk& t:asphalt) if(std::hypot(.5*(t.a.x+t.b.x)-h.x,.5*(t.a.y+t.b.y)-h.y)<60.+.5*std::hypot(t.b.x-t.a.x,t.b.y-t.a.y)) by.push_back(&t);
        bool said=false; for(int i=0;i<h.vorm->nDozen && !by.empty() && !said;i++) { const auto& d=h.vorm->dozen[i];
            for(int k=0;k<=20 && !said;k++) for(int j=0;j<=20 && !said;j++) { const dorp::V p=dorp::Buiten(h,d.x0+(d.x1-d.x0)*k*.05,d.y0+(d.y1-d.y0)*j*.05,0.);
                for(const Stuk* t:by) { const double dx=t->b.x-t->a.x,dy=t->b.y-t->a.y,u=std::clamp(((p.x-t->a.x)*dx+(p.y-t->a.y)*dy)/std::max(1e-6,dx*dx+dy*dy),0.,1.),x=t->a.x+dx*u,y=t->a.y+dy*u;
                    if(std::hypot(p.x-x,p.y-y)>t->half) continue;
                    double away=0.,level=0.,along=0.; int w=0; if(!RoadNear(p.x,p.y,12.,away,level,w,along)) level=Terrain(x,y);
                    if(h.z+d.top<level+.35 || h.z+d.low>level+2.2) continue;
                    said=true; ++inlane; Must(false,std::string(h.naam)+" stands where cars drive: ("+std::to_string(p.x)+","+std::to_string(p.y)+")"); break; } } } }
    // The water towers of the gold town: four feet on the ground, and not on a road.
    for(const dorp::Toren& w:dorp::Watertorens) for(double a:{-2.1,2.1}) for(double b:{-2.1,2.1}) {
        const double x=WestX+w.x+a,y=WestY+w.y+b; double away=0.,level=0.,along=0.; int r=0; const double free=RoadNear(x,y,20.,away,level,r,along)?away-CountryRoads()[size_t(r)].half:20.;
        Must(std::abs(Terrain(x,y)-WestHigh)<.25 && free>1.,"a foot of a water tower stands on the ground beside the road: ("+std::to_string(x)+","+std::to_string(y)+"), the land "+std::to_string(Terrain(x,y)-WestHigh)+" m off, "+std::to_string(free)+" m from the road"); }
    // His shoes: what the picture lifts him by (dorp::Voet) brings his soles on to the paving, and nothing lifts him beside it. Most of the points lie on an edge; 438 have a paving under all four corners of their metre.
    { const std::map<std::string,double> dik{{"winter",.035},{"top",.035},{"goud",.055},{"boer",.03},{"race",.06},{"zon",.035},{"kart",.06}}; int on=0,wrong=0; double most=0.; dorp::V where{};
        const auto grond=[](double x,double y) { const double land=Terrain(x,y),top=Surface(x,y); return top-land<1.?top:land; };
        for(const Tegel& t:Tegels) { const double z=grond(t.x,t.y),up=dorp::Voet(t.x,t.y,z),x=std::floor(t.x),y=std::floor(t.y); bool inside=true; for(int k=0;k<4;k++) inside&=dorp::Voet(x+k%2,y+k/2,grond(x+k%2,y+k/2))>0.; if(!inside) continue;
            ++on; const double off=std::abs(z+up-t.land-dik.at(t.plek)); wrong+=off>.06; if(off>most) { most=off; where={t.x,t.y,z}; } }
        Must(on>400 && wrong*50<=on,"his shoes stand on the paving: "+std::to_string(wrong)+" of "+std::to_string(on)+" points more than 6 cm off, most "+std::to_string(most)+" at ("+std::to_string(where.x)+","+std::to_string(where.y)+")");
        Must(dorp::Voet(2480.,-2078.,grond(2480.,-2078.))>.02 && dorp::Voet(2480.,-2078.,Surface(2480.,-2078.))==0.,"under the viaduct of the gold town he is lifted, on top of it he is not");
        Must(dorp::Voet(2350.,2262.,Ground)>.04 && dorp::Voet(2350.,2262.,Ground+.4)==0. && dorp::Voet(0.,0.,Surface(0.,0.))==0.,"on the square he is lifted, on a step above it and in the city he is not");
        const auto t0=std::chrono::steady_clock::now(); double sum=0.; for(int k=0;k<200000;k++) sum+=dorp::Voet(2330.+k%40,2240.+k/40%40,Ground); const double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t0).count()/200000.;
        std::printf("shoes: %d points on a paving, most %.3f m off, %.0f ns a question (%.0f)\n",on,most,ns,sum); Must(ns<2500.,"asking for his shoes is cheap"); }
    std::printf("land: %d points of pavings, %d houses, %d on a road, %d in a lane\n",int(std::size(Tegels)),feet,road,inlane);
}
// The measured walls in our rooms: on every floor of every house, where he could stand between our own walls and one of those stands. Only says it; the walking parts judge.
void Rooms()
{
    const auto In=[](const Block& b,double x,double y,double z) { return b.top>z+.45 && b.low<z+1.35 && b.Touches(x,y,.2); };
    std::vector<Block> own; dorp::Muren(own); int all=0,shut=0;
    for(const dorp::Huis& h:dorp::Huizen()) if(h.vorm) {
        std::vector<const Block*> mine,theirs; for(const Block& b:own) if(std::hypot(b.x-h.x,b.y-h.y)<45.+std::max(b.halfX,b.halfY)) mine.push_back(&b); for(const Block& b:Measured()) if(std::hypot(b.x-h.x,b.y-h.y)<45.+std::max(b.halfX,b.halfY)) theirs.push_back(&b);
        int n=0,hit=0; dorp::V first{}; for(int i=0;i<h.vorm->nDozen;i++) { const auto& d=h.vorm->dozen[i]; if(!d.deck || d.top<-.05) continue;
            for(double x=d.x0+.2;x<d.x1;x+=.4) for(double y=d.y0+.2;y<d.y1;y+=.4) { const dorp::V p=dorp::Buiten(h,x,y,d.top); bool wall=false; for(const Block* b:mine) if(In(*b,p.x,p.y,p.z)) { wall=true; break; } if(wall) continue;
                ++n; for(const Block* b:theirs) if(In(*b,p.x,p.y,p.z)) { if(!hit++) first={x,y,d.top}; break; } } }
        all+=n; shut+=hit; if(hit) std::printf("  %s: %d of %d places on its floors in a measured wall, the first at (%.1f,%.1f) %.1f\n",h.naam,hit,n,first.x,first.y,first.z); }
    std::printf("rooms: %d places on our floors, %d of them in a measured wall\n",all,shut);
}
// Whoever comes down exactly IN something that is solid (a rope of the sledge run, a cart, a cabin, the little train) walks out of it: eight ways, two seconds, a metre at least.
void Klem()
{
    struct Spot { std::string name; double x,y,z,r,step; }; std::vector<Spot> spots; auto g=World(); Run(*g,.2);
    for(int baan=0;baan<2;baan++) { const auto& b=dorp::Slee(baan); int n=0; for(double s=12.;s<b.Long()-6. && n<14;s+=4.) { const dorp::V p=b.At(s); if(p.z-Terrain(p.x,p.y)<dorp::Stut) continue; spots.push_back({baan?"the run of ash":"the sledge run",p.x,p.y,p.z+.05,2.2,.3}); ++n; s+=b.Long()/16.; } }
    for(int k=0;k<4;k++) { const dorp::V q=g->dorp.InCart(k,0.,0.,0.).at; spots.push_back({"a mine cart",q.x,q.y,q.z+.05,1.3,.3}); }
    for(int k=0;k<2;k++) { const dorp::V q=g->dorp.InCabin(k,0.,0.,0.).at; spots.push_back({"a cabin",q.x,q.y,q.z,1.8,.4}); }
    double stands=-1.; for(double t=0.;t<900. && stands<0.;t+=.5) if(dorp::Stoom(t).staat) stands=t+.5;
    if(stands>=0.) for(int k=0;k<dorp::Rijtuigen;k++) { const dorp::Punt q=dorp::Rijtuig(k,stands); spots.push_back({"the little train",q.at.x,q.at.y,Ground+.05,6.,.8}); }
    int in=0,held=0;
    for(const Spot& p:spots) { int here=0,bad=0;
        for(double a=-p.r;a<=p.r+.01;a+=p.step) for(double b=-p.r;b<=p.r+.01;b+=p.step) {
            if(std::hypot(a,b)>p.r) continue; auto w=World(); w->dorp.stoomklok=std::max(0.,stands); Put(*w,p.x+a,p.y+b,p.z); w->Step(Control{},Dt); Put(*w,p.x+a,p.y+b,p.z); if(!w->dorp.Solid(p.x+a,p.y+b,p.z,.35,1.6)) continue; ++here; double best=0.;
            for(int k=0;k<8 && best<1.;k++) { auto q=std::make_unique<Game>(*w); Control c; c.go=1.; c.viewYaw=k*Pi/4.+.2; Run(*q,2.,c); best=std::max(best,std::hypot(q->Player().x-p.x-a,q->Player().y-p.y-b)); }
            if(best<1. && ++bad<4) std::printf("  held in %s at (%.1f,%.1f) from its middle (%.1f,%.1f): %.2f m at most\n",p.name.c_str(),a,b,p.x,p.y,best); }
        if(bad) std::printf("%s (%.0f,%.0f): %d places inside something, %d hold him\n",p.name.c_str(),p.x,p.y,here,bad); in+=here; held+=bad; }
    std::printf("inside something solid: %d places at %d things, %d hold him\n",in,int(spots.size()),held); Must(in>150,"there were places to try"); Must(!held,"whoever is in something walks out of it");
}
// Every front door that opens (IslandDorpDeur.inl): he stands before it on his own feet, and he can come there from the street. The same places as in IslandGevelBel.cpp.
void Doors()
{
    int all=0,houses=0;
    for(const dorp::Huis& h:dorp::Huizen()) if(h.vorm && h.vorm->nBladen) {
        houses++;
        for(int i=0;i<h.vorm->nBladen;i++) {
            const dorp::Blad& b=h.vorm->bladen[i]; all++; const dorp::V at=dorp::Buiten(h,b.x,b.y,b.z); const double yaw=h.yaw+b.yaw,ux=std::cos(yaw),uy=std::sin(yaw);
            const std::string what=std::string("door ")+std::to_string(i)+" of "+h.naam+" at ("+std::to_string(int(at.x))+","+std::to_string(int(at.y))+","+std::to_string(int(at.z))+")";
            // From wherever he stands five to nine metres before it he walks to the door: one of these ways has to end where it rings.
            bool rings=false,stands=false; double near=99.; auto g=World();
            for(int k=0;k<15 && !rings;k++) {
                const double far=5.+2.*(k/5),turn=(k%5+1)/2*.45*(k%2?1.:-1.),dx=std::cos(yaw+turn),dy=std::sin(yaw+turn); const double x=at.x+dx*far,y=at.y+dy*far;
                Put(*g,x,y,g->Stand(x,y,at.z+1.2)); Run(*g,.3);
                for(double s=0.;s<7. && !rings;s+=Dt) { const Pose& q=g->Player(); const double tx=at.x+ux*.55-q.x,ty=at.y+uy*.55-q.y; Control c; c.go=std::hypot(tx,ty)>.15?.7:0.; c.viewYaw=std::atan2(ty,tx); g->Step(c,Dt);
                    const Pose& p=g->Player(); const double X=p.x-at.x,Y=p.y-at.y,out=X*ux+Y*uy,side=std::abs(X*uy-Y*ux); near=std::min(near,std::hypot(X,Y));
                    rings=out>-.6 && out<1.25 && side<b.wide*.5+.45 && std::abs(p.z-at.z)<1.3; if(rings) { Run(*g,.5); stands=!g->airborne && !g->Swimming(); } }
            }
            if(!rings || !stands) {        // what stands in his way
                for(int k=0;k<15;k+=2) { const double far=5.+2.*(k/5),turn=(k%5+1)/2*.45*(k%2?1.:-1.),x=at.x+std::cos(yaw+turn)*far,y=at.y+std::sin(yaw+turn)*far; Put(*g,x,y,g->Stand(x,y,at.z+1.2)); Run(*g,.3); const Pose was=g->Player();
                    for(double s=0.;s<7.;s+=Dt) { const Pose& q=g->Player(); Control c; c.go=.7; c.viewYaw=std::atan2(at.y+uy*.55-q.y,at.x+ux*.55-q.x); g->Step(c,Dt); }
                    const Pose& p=g->Player(); std::printf("    from (%.1f,%.1f) %.2f he comes to (%.1f,%.1f) %.2f%s:",was.x,was.y,was.z-at.z,p.x,p.y,p.z-at.z,g->Swimming()?" swimming":"");
                    for(const Block& w:g->walls) if(w.top>p.z+.3 && w.low<p.z+1.6 && w.Touches(p.x,p.y,.6)) std::printf(" wall (%.1f,%.1f) %.1fx%.1f %.2f to %.2f;",w.x,w.y,w.halfX*2.,w.halfY*2.,w.low-at.z,w.top-at.z); std::printf("\n"); }
            }
            Must(rings && stands,what+" can be rung by whoever walks up to it (nearest "+std::to_string(near)+" m)");
            Must(b.kind>=1 && b.kind<=3 && b.wide>.6 && b.high>1.5,what+" has a leaf that exists");
        }
    }
    std::printf("doors: %d front doors that open on %d houses\n",all,houses); Must(all>=40,"the villages have front doors to ring at");
}
}

int main(int n,char** a)
{
    const auto on=[&](const char* s) { if(n<2) return true; for(int i=1;i<n;i++) if(!std::strcmp(a[i],s)) return true; return false; };
    if(on("sun")) Sun();
    if(on("skull")) Skull();
    if(on("volcano")) Volcano();
    if(on("station")) Tank();
    if(on("signs")) Signs();
    if(on("lines")) Lines(); 
    if(on("cable")) Cable(); 
    if(on("sledge")) Sledges(); 
    if(on("train")) Rolling(); 
    if(on("things")) Things(); 
    if(on("two")) Two(); 
    if(on("same")) Same(); 
    if(on("mill")) Mill(); 
    if(on("pigs")) Pigs(); 
    if(on("hay")) Hay(); 
    if(on("chores")) Chores(); 
    if(on("together")) Together(); 
    if(on("races")) Races(); 
    if(on("top")) Top();
    if(on("sea")) Sea();
    if(on("land")) Land();
    if(on("rooms")) Rooms();
    if(on("doors")) Doors();
    if(on("klem")) Klem();
    if(on("cost")) Cost();
    std::printf(poor?"%d faults\n":"villages: ALL PASS\n",poor); return poor?1:0;
}
