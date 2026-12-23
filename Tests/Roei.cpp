// SPUTTER, the dragon boat: he gets in from the pier and out of the water, rows where he likes, leaps when two pull together, bumps softly and never gets stuck,
// plays the song on the bells, comes home by itself, and lets him out somewhere he can stand; two games see the same.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using R=Roei; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
Control E() { Control c; c.use=true; return c; }
Control Row(double go,double steer,bool pull=false) { Control c; c.go=std::max(0.,go); c.brake=std::max(0.,-go); c.steer=steer; c.jump=pull; return c; }
constexpr double Deck=Vangst::Deck;
std::unique_ptr<Game> There(double x,double y,double z)
{
    auto g=std::make_unique<Game>(); R::Stand(*g); g->walls.push_back({PierX,131.5,5.,46.5,Deck,Deck-.54,true}); g->walls.push_back({PierX-9.6,137.4,2.3,5.5,.74,-2.,true});
    for(double q=290.;q>=242.;q-=12.) g->walls.push_back({PierX+7.,q,1.2,1.2,12.,-8.});                          // some pillars to bump into
    g->SetActiveForTest(Foot); g->fleet[size_t(Foot)]={x,y,z,0.}; g->airborne=false; g->Step({},Dt); return g;
}
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    if(Want("instappen")) {
        auto g=There(PierX-4.2,R::HomeY-2.,Deck); auto& r=g->werf.roei; const Pose& he=g->Player();
        Must(g->werf.Near(*g)==Werf::Offer::Row,"he cannot get in from the pier"); g->Step(E(),Dt); Must(g->werf.on==Werf::Draak,"he does not sit"); Loop(*g,1.);
        Must(std::hypot(he.x-r.boat.at.x,he.y-r.boat.at.y)<4.,"he sits somewhere else"); g->Step(E(),Dt); Loop(*g,.5); Must(g->werf.on==Werf::None,"he cannot get out");
        std::printf("out at the pier: %.1f %.1f %.2f\n",he.x-PierX,he.y-R::HomeY,he.z); Must(he.z>Deck-.1 && std::abs(he.x-PierX)<5.,"he is not on the planks"); Must(!g->Obstructed(he.x,he.y,he.z,.3),"he stands in something");
        // Out of the water, from both sides and from behind.
        int in=0; for(int k=0;k<8;k++) { const double q=2.*3.14159*k/8.; Pose& p=g->fleet[size_t(Foot)]; p.x=R::HomeX+2.*std::cos(q); p.y=R::HomeY+7.2*std::sin(q); if(std::abs(p.x-PierX)<5.2) p.x=PierX-5.4; p.z=-.3; p.vz=0.; g->airborne=false; Loop(*g,.4); if(g->werf.Near(*g)==Werf::Offer::Row) ++in; }
        std::printf("from the water: %d of 8 places\n",in); Must(in>=6,"who swims beside it cannot climb in");
        // Along the pier nothing else is taken away: only near the boat.
        int near=0; for(double y=100.;y<177.;y+=1.) { Pose& p=g->fleet[size_t(Foot)]; p.x=PierX; p.y=y; p.z=Deck; g->airborne=false; g->Step({},Dt); near+=g->werf.Near(*g)==Werf::Offer::Row; } std::printf("offered over %d m of the middle of the pier\n",near); Must(near==0,"it asks in the middle of the pier");
    }
    if(Want("roeien")) {
        auto g=There(PierX-4.2,R::HomeY-2.,Deck); auto& r=g->werf.roei; g->Step(E(),Dt); Loop(*g,.7); double top=0.; for(int i=0;i<900;i++) { g->Step(Row(1.,0.),Dt); top=std::max(top,r.v); }
        std::printf("15 s straight on: %.1f m, %.1f m/s\n",r.boat.at.y-R::HomeY,top); Must(top>4.5 && top<8. && r.boat.at.y-R::HomeY>50.,"it hardly goes");
        // Pulls: three in a row, the last makes it hop.
        const int h=r.pulls; double most=0.; bool hop=false; for(int k=0;k<3;k++) { g->Step(Row(1.,0.,true),Dt); for(int i=0;i<40;i++) { g->Step(Row(1.,0.),Dt); most=std::max(most,r.v); hop|=r.Leaps()>.3; } } std::printf("three pulls: %d counted, %.1f m/s, hop %d\n",r.pulls-h,most,hop); Must(r.pulls==h+3 && most>8.5 && hop,"the third pull is not one");
        // Round in a circle: how wide.
        double x0=1e9,x1=-1e9; Loop(*g,4.,Row(1.,1.)); const double yaw=r.boat.yaw; double turned=0.,last=yaw; int steps=0; while(turned<6.28 && steps<4000) { g->Step(Row(1.,1.),Dt); turned+=std::abs(std::remainder(r.boat.yaw-last,6.283185307)); last=r.boat.yaw; x0=std::min(x0,r.boat.at.x); x1=std::max(x1,r.boat.at.x); ++steps; }
        std::printf("a full turn: %.1f s, %.1f m wide\n",steps*Dt,x1-x0); Must(steps*Dt<16. && x1-x0<26.,"it does not turn");
        Loop(*g,8.,Row(-1.,0.)); std::printf("backwards: %.1f m/s\n",r.v); Must(r.v<-1.,"not backwards");
    }
    if(Want("botsen")) {
        // A child that steers at random for ten minutes: never in a wall, never stuck.
        auto g=There(PierX-4.2,R::HomeY-2.,Deck); auto& r=g->werf.roei; g->Step(E(),Dt); unsigned dice=77u; const auto Rand=[&] { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }; double go=1.,st=0.,still=0.,worst=0.,far_=0.; auto was=r.boat.at; int bumps=0,seen=r.events;
        for(int i=0;i<60*600;i++) {
            if(i%50==0) { go=Rand()<.8?1.:-1.; st=Rand()*2.4-1.2; st=std::clamp(st,-1.,1.); if(Rand()<.3) st=std::clamp(std::remainder(std::atan2(R::HomeY+90.-r.boat.at.y,PierX-r.boat.at.x)-r.boat.yaw,6.2832)*2.,-1.,1.); } g->Step(Row(go,st,i%97==0),Dt);
            const double d=std::hypot(r.boat.at.x-was.x,r.boat.at.y-was.y); Must(d<.4,"it jumps"); if(wrong>5) break; still=d<.002?still+Dt:0.; worst=std::max(worst,still); was=r.boat.at; far_=std::max(far_,std::hypot(was.x-R::HomeX,was.y-R::HomeY)); for(;seen<r.events;seen++) bumps+=r.ring[size_t(seen&31)].what==R::Say::Bump;
            if(Terrain(was.x,was.y)>-.5) { Must(false,"on dry land"); break; }
        }
        std::printf("ten minutes: %d bumps, longest still %.1f s, at most %.0f m away\n",bumps,worst,far_); Must(worst<6.,"it hangs somewhere");
        g->Step(E(),Dt); Loop(*g,1.); const Pose& he=g->Player(); std::printf("out: %.1f %.1f %.2f, swims %d\n",he.x,he.y,he.z,g->Swimming()); Must(g->werf.on==Werf::None && !g->Obstructed(he.x,he.y,he.z+.05,.25),"he gets out in something");
    }
    if(Want("bellen")) {
        // Round the ring at an even pace, he only rows and does not steer: every bell once, in the order of the song, on the beat.
        auto g=There(PierX-4.2,R::HomeY-2.,Deck); auto& r=g->werf.roei; g->Step(E(),Dt); const double from=R::Angle(0)-.35; r.boat.at={R::RingX+(R::RingR+3.4)*std::cos(from),R::RingY+(R::RingR+3.4)*std::sin(from),R::Water}; r.boat.yaw=from+1.5708; Loop(*g,.2); int seen=r.events; std::vector<int> all; std::vector<double> when; double t=0.; double off=0.;
        for(;t<90. && all.size()<32;t+=Dt) { g->Step(Row(1.,0.),Dt); for(;seen<r.events;seen++) if(const auto& e=r.ring[size_t(seen&31)]; e.what==R::Say::Bell) { all.push_back(e.which); when.push_back(t); } }
        bool order=true; for(size_t i=0;i<all.size();i++) order&=all[i]==int(i); const double beat=when.size()==32?(when[31]-when[0])/R::Beat(31):0.; for(size_t i=0;i<when.size();i++) off=std::max(off,std::abs(when[i]-when[0]-R::Beat(int(i))*beat)); std::printf("%zu bells in %.0f s, in order %d, a beat is %.2f s, at most %.2f s off the beat, songs %d\n",all.size(),t,order,beat,off,r.rounds);
        Must(all.size()==32 && order,"the song is not whole"); Must(off<beat*.45,"it is not in time"); Loop(*g,.2); Must(r.rounds==1,"nobody hears that it is the whole song");
        for(int i=0;i<32;i++) { const auto b=R::Buoy(i); if(Terrain(b.x,b.y)>-1.5) { std::printf("bell %d in %.1f m\n",i,-Terrain(b.x,b.y)); Must(false,"a bell stands too shallow"); } }
        // Whoever swims through them rings them as well.
        auto g2=There(0.,0.,3.); Pose& p=g2->fleet[size_t(Foot)]; const auto b=R::Buoy(5); p.x=b.x+1.2; p.y=b.y+1.5; p.z=-.3; g2->airborne=false; g2->Step({},Dt); const int e0=g2->werf.roei.events; for(int i=0;i<60;i++) { p.x-=0.; p.x+=(b.x-p.x)*0.; const double A=std::atan2(p.y-R::RingY,p.x-R::RingX)-.05/3.; p.x=R::RingX+37.*std::cos(A); p.y=R::RingY+37.*std::sin(A); g2->Step({},Dt); } std::printf("swimming past: %d bells\n",g2->werf.roei.events-e0); Must(g2->werf.roei.events>e0,"a swimmer rings nothing");
    }
    if(Want("thuis")) {
        // He lets himself slide into the water somewhere: it dives and lies at its berth again; and where he is, he can swim.
        auto g=There(PierX-4.2,R::HomeY-2.,Deck); auto& r=g->werf.roei; g->Step(E(),Dt); Loop(*g,12.,Row(1.,-.12)); g->Step(E(),Dt); Loop(*g,.5); std::printf("out at sea: swims %d, boat %.0f m from home\n",g->Swimming(),std::hypot(r.boat.at.x-R::HomeX,r.boat.at.y-R::HomeY)); Must(g->Swimming(),"he does not swim"); Must(g->werf.Near(*g)==Werf::Offer::Row,"he cannot climb back in");
        Loop(*g,24.); std::printf("home by itself: %.1f m\n",std::hypot(r.boat.at.x-R::HomeX,r.boat.at.y-R::HomeY)); Must(std::hypot(r.boat.at.x-R::HomeX,r.boat.at.y-R::HomeY)<.5 && r.dive<0.,"it does not come home");
        // Reset and a call while he rows: he is out, nothing hangs.
        g=There(PierX-4.2,R::HomeY-2.,Deck); g->Step(E(),Dt); Loop(*g,3.,Row(1.,0.)); Control c; c.reset=true; g->Step(c,Dt); Loop(*g,1.); Must(g->werf.on==Werf::None,"reset leaves him in the boat");
    }
    if(Want("samen")) {
        // Two games, one boat: the second one sits beside him, both pull, both see the leap, both see the boat at the same place.
        std::unique_ptr<Game> g[2]; for(int k=0;k<2;k++) { g[k]=There(PierX-4.2,R::HomeY-2.+k*1.2,Deck); g[k]->werf.outside=true; g[k]->words.on=true; g[k]->words.me=uint8_t(k); g[k]->words.who=3; }
        double clock=100.; double apart=0.; int late=0; struct Mail { double at; Werf::Note n; }; std::vector<Mail> post[2];
        const auto Both=[&](double s,const Control& c0,const Control& c1) { for(int i=0;i<int(s/Dt);i++) { clock+=Dt; for(int k=0;k<2;k++) { Game& me=*g[k]; me.werf.clock=clock; me.werf.others.clear(); const Pose& o=g[1-k]->Player(); me.werf.others.push_back({o.x,o.y,o.z}); auto& in=post[k]; for(size_t q=0;q<in.size();) if(in[q].at<=clock) { me.werf.Hear(in[q].n); in.erase(in.begin()+long(q)); } else ++q; me.Step(k?c1:c0,Dt); for(const auto& w:me.werf.told) post[1-k].push_back({clock+.06,w}); me.werf.told.clear(); }
            const auto &A=g[0]->werf.roei.boat,&B=g[1]->werf.roei.boat; apart=std::max(apart,std::hypot(A.at.x-B.at.x,A.at.y-B.at.y)); } };
        Both(.2,{},{}); Both(Dt,E(),{}); Both(.5,{},{}); Both(Dt,{},E()); Both(.6,{},{}); auto &r0=g[0]->werf.roei,&r1=g[1]->werf.roei; std::printf("places %d and %d, mates %d %d\n",r0.place,r1.place,r0.Mates(),r1.Mates());
        Must(g[0]->werf.on==Werf::Draak && g[1]->werf.on==Werf::Draak && r0.place!=r1.place && r0.Mates() && r1.Mates(),"they do not sit together");
        apart=0.; Both(8.,Row(1.,0.),Row(1.,0.)); const double yaw=r0.boat.yaw; Both(2.,Row(1.,0.),Row(1.,1.)); std::printf("the other steers: %.2f rad; together %.1f m/s\n",r0.boat.yaw-yaw,r0.v); Must(std::abs(r0.boat.yaw-yaw)>.4,"whoever sits beside him steers nothing");
        for(int k=0;k<3;k++) { Both(Dt,Row(1.,0.,true),Row(1.,0.)); Both(.18,Row(1.,0.),Row(1.,0.)); Both(Dt,Row(1.,0.),Row(1.,0.,true)); Both(1.6,Row(1.,0.),Row(1.,0.)); if(r0.doubles!=k+1 || r1.doubles!=k+1) ++late; } std::printf("pulled together: %d and %d; at most %.2f m apart\n",r0.doubles,r1.doubles,apart); Must(r0.doubles==3 && r1.doubles==3 && !late,"they do not leap together"); Must(apart<2.4,"the boat is at two places");
        // The one who steers gets out: the other one goes on by himself.
        Both(Dt,E(),{}); Both(.6,{},{}); Must(g[0]->werf.on==Werf::None && g[1]->werf.on==Werf::Draak,"both got out"); const auto at=r1.boat.at; Both(6.,{},Row(1.,0.)); std::printf("alone further: %.1f m, %.2f m apart\n",std::hypot(r1.boat.at.x-at.x,r1.boat.at.y-at.y),std::hypot(r1.boat.at.x-r0.boat.at.x,r1.boat.at.y-r0.boat.at.y)); Must(std::hypot(r1.boat.at.x-at.x,r1.boat.at.y-at.y)>8.,"it lies still"); Must(std::hypot(r1.boat.at.x-r0.boat.at.x,r1.boat.at.y-r0.boat.at.y)<2.,"the boat is at two places");
        // Both sit down in the same moment.
        for(int k=0;k<2;k++) { g[k]=There(PierX-4.2,R::HomeY-2.+k*1.2,Deck); g[k]->werf.outside=true; g[k]->words.on=true; g[k]->words.me=uint8_t(k); g[k]->words.who=3; post[k].clear(); }
        Both(.2,{},{}); Both(Dt,E(),E()); Both(1.,{},{}); std::printf("in the same moment: places %d and %d\n",g[0]->werf.roei.place,g[1]->werf.roei.place); Must(g[0]->werf.roei.place!=g[1]->werf.roei.place,"they sit in each other's lap");
    }
    if(wrong) std::printf("%d THINGS WRONG\n",wrong); else std::printf("ALL GOOD\n"); return wrong?1:0;
}
