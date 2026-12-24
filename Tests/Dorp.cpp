// The villages (IslandDorp.h): the lines, the cable car, the sledge run, the mine train and the things that answer. Everything he can begin works, ends, and
// puts him down where he can walk on; two children see the same.
#include "IslandSim.h"
#include "IslandDorp.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
using namespace island;
namespace
{
int poor=0; void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Dt=1./60.,Pi=3.14159265358979;
std::unique_ptr<Game> World()
{
    auto g=std::make_unique<Game>(); dorp::Muren(g->walls); return g;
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
}
int main(int n,char** a)
{
    const auto on=[&](const char* s) { if(n<2) return true; for(int i=1;i<n;i++) if(!std::strcmp(a[i],s)) return true; return false; };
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
    if(on("cost")) Cost();
    std::printf(poor?"%d faults\n":"villages: ALL PASS\n",poor); return poor?1:0;
}
