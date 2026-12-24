// The lifeboat of the oil rig: its whole way is smooth and touches neither the deck nor the slide's end, he gets in and always gets out onto his feet or into the
// water, a friend sits beside him in the same boat, and the flame answers one and two; with the keys he comes up the steps to it. Cases: baan mee springen samen vlam trap.
#undef NDEBUG
#include "IslandSim.h"
#include "Vingers.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace island;
namespace {
int poor=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++poor; } }
constexpr double Dt=1./60.;
using R=Redding;
std::unique_ptr<Game> Yard()
{
    auto g=std::make_unique<Game>();
    g->walls.push_back({RigX,RigY,33.,24.,RigDeck,RigDeck-2.,true}); R::Stand(*g); g->Settle(); return g;
}
void Hatch(Game& g) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p={}; p.x=RigX+R::HatchX-.2; p.y=RigY+R::LieY; p.z=RigDeck+R::Platform; g.airborne=false; }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
}
int main(int argc,char** argv)
{
    const auto Want=[&](const char* what) { return argc<2 || !std::strcmp(argv[1],what); };
    if(Want("baan")) {
        R r; double fast=0.,push=0.,turn=0.,when=0.,whenT=0.; R::V was{},wasV{}; double yaw=0.,pitch=0.; bool first=true,second=true; double low=0.;
        std::printf("slides %.2f falls %.2f under %.2f leaps %.2f rocks %.2f turns %.2f sails %.2f hangs %.2f up %.2f home %.2f\n",r.Slides,r.Falls,r.Under,r.Leaps,r.Rocks,r.Turns,r.Sails,r.Hangs,r.Up,r.Home);
        for(r.count=0;r.count<2;r.count++) for(double t=0.;t<r.Home+3.;t+=.005) {
            const auto b=r.Where(t); if(t==0.) first=second=true;
            const R::V v{(b.at.x-was.x)/.005,(b.at.y-was.y)/.005,(b.at.z-was.z)/.005}; low=std::min(low,b.at.z-RigDeck);
            Must(std::isfinite(b.at.x+b.at.y+b.at.z+b.yaw+b.pitch+b.roll),"not a number");
            if(!first) {
                fast=std::max(fast,std::hypot(v.x,v.y,v.z)); const double y=std::abs(std::remainder(b.yaw-yaw,2.*3.14159265))/.005,q=std::abs(b.pitch-pitch)/.005; if(std::max(y,q)>turn) { turn=std::max(y,q); whenT=t; }
                if(!second) { const double a=std::hypot(v.x-wasV.x,v.y-wasV.y,v.z-wasV.z); if(a>push && std::abs(t-r.Waits)>.6) { push=a; when=t; } }
                second=false; wasV=v;
            }
            first=false; was=b.at; yaw=b.yaw; pitch=b.pitch;
            // Its skin never goes through the deck, its edge beam or the end of the slide, and it never lies on its own rails.
            for(double x=-4.;x<=4.2;x+=.6) for(double z:{-1.0,.0,1.2}) {
                const double w=std::abs(x)>3.4?.5:1.; const auto q=r.Point(b,x,0.,z*w); const double dx=q.x-RigX,dz=q.z-RigDeck,dy=std::abs(q.y-RigY-R::LieY);
                if(dx<33.3 && dz<.05 && dz>-27.) { std::printf("t %.2f in the deck at %.1f %.1f\n",t,dx,dz); Must(false,"through the deck"); x=9.; break; }
                const double along=dx-R::LieX,rail=R::LieZ-along*std::tan(R::Slope)-1.30/std::cos(R::Slope);
                if(along>-3.6 && along<8.6 && dy<1.6 && dz<rail && dz>rail-1.) { std::printf("t %.2f in the slide at %.1f %.1f (%.2f)\n",t,along,dz,rail-dz); Must(false,"through the slide"); x=9.; break; }
            }
            const double hook=R::Beam-r.Rope(t); if(r.Hooked(t)) Must(std::abs(hook-(b.at.z-RigDeck)-3.)<.02 && std::abs(r.Trolley(t)+RigX-b.at.x)<.02,"the hook lets go");
        }
        std::printf("fastest %.1f m/s, hardest knock %.2f m/s at %.2f, turns %.1f rad/s at %.2f, lowest %.1f\n",fast,push,when,turn,whenT,low);
        Must(fast<27.,"too fast"); Must(push<.35,"a knock"); Must(turn<7.,"it whips round"); Must(low>-36.,"too deep");
        // The rope and the trolley do not leap either.
        for(double t=0.,a=r.Rope(0.),c=r.Trolley(0.);t<r.Home+3.;t+=.01) { const double x=r.Rope(t),y=r.Trolley(t); if(std::abs(x-a)>.16 || std::abs(y-c)>.12) { std::printf("t %.2f rope %.2f trolley %.2f\n",t,x-a,y-c); Must(false,"the hook leaps"); } a=x; c=y; }
    }
    if(Want("mee")) {
        auto g=Yard(); Control e; e.use=true; Hatch(*g); Loop(*g,.5);
        std::printf("he stands at %.1f %.1f %.1f, near %d\n",g->Player().x-RigX,g->Player().y-RigY,g->Player().z-RigDeck,int(g->werf.Near(*g)));
        for(int round=0;round<3;round++) {
            Must(g->werf.Near(*g)==Werf::Offer::Boat,"no boat"); g->Step(e,Dt); Must(g->werf.on==Werf::Plons,"he does not sit in it"); double top=0.;
            for(int i=0;i<60*60 && g->werf.on==Werf::Plons;i++) { g->Step({},Dt); const auto q=g->werf.redding.Sits(0,g->werf.redding.t); const Pose& p=g->Player(); if(g->werf.on==Werf::Plons) top=std::max(top,std::hypot(p.x-q.x,p.y-q.y,p.z+.46-q.z)); }
            std::printf("round %d: back at %.1f %.1f %.1f after %.1f s, off his chair at most %.2f\n",round,g->Player().x-RigX,g->Player().y-RigY,g->Player().z-RigDeck,g->werf.redding.t,top);
            Must(g->werf.on==Werf::None && !g->airborne,"not out of it"); Must(top<.6,"he is not in his chair"); Loop(*g,1.); Must(std::abs(g->Player().z-RigDeck-R::Platform)<.1,"not on the landing");
        }
    }
    if(Want("springen")) {
        // Whenever he may, he can: before it goes, on the sea, on the rope. And he ends in the water or on his feet.
        for(double at=.7;at<46.;at+=1.9) {
            auto g=Yard(); Control e; e.use=true; Hatch(*g); Loop(*g,.5); g->Step(e,Dt); Loop(*g,at); if(g->werf.on!=Werf::Plons) break;
            const bool may=g->werf.Near(*g)==Werf::Offer::Off; g->Step(e,Dt); if(!may) { Must(g->werf.on==Werf::Plons,"out while it dives"); continue; }
            Must(g->werf.on==Werf::None,"he may not leave"); Loop(*g,7.); const Pose& p=g->Player(); const bool swims=g->Swimming();
            std::printf("out at %4.1f s: %.1f %.1f %.1f %s\n",at,p.x-RigX,p.y-RigY,p.z-RigDeck,swims?"swims":g->airborne?"IN THE AIR":"stands"); Must(!g->airborne,"he hangs in the air");
        }
    }
    if(Want("samen")) {
        auto a=Yard(),b=Yard(); Control e; e.use=true; a->words.me=0; b->words.me=1; const auto Mail=[&] { auto ta=std::move(a->werf.told),tb=std::move(b->werf.told); a->werf.told.clear(); b->werf.told.clear(); for(const auto& n:ta) b->werf.Hear(n); for(const auto& n:tb) a->werf.Hear(n); };
        for(double late:{0.,1.,3.,6.}) {
            Hatch(*a); Hatch(*b); Loop(*a,.5); Loop(*b,.5); a->Step(e,Dt); if(late<=0.) b->Step(e,Dt); else b->Step({},Dt); bool both=false; double off=0.;
            for(int i=1;i<60*48;i++) { if(i%6==0) Mail(); a->Step({},Dt); if(i==int(late*60.)) b->Step(e,Dt); else b->Step({},Dt); if(a->werf.on==Werf::Plons && b->werf.on==Werf::Plons) { both=true; off=std::max(off,std::abs(a->werf.redding.t-b->werf.redding.t)); } }
            std::printf("the other after %.0f s: together %d, chairs %d and %d, clocks %.2f apart\n",late,int(both),a->werf.redding.place,b->werf.redding.place,off);
            Must(both==(late<4.),"together or not"); Must(off<.2,"two boats"); if(late>0. && late<4.) Must(a->werf.redding.place!=b->werf.redding.place,"on one chair"); Loop(*a,3.); Loop(*b,3.); Mail();
        }
    }
    if(Want("vlam")) {
        auto g=Yard(); Control e; e.use=true; auto& r=g->werf.redding; const auto Stand=[&](int k) { g->SetActiveForTest(Foot); Pose& p=g->fleet[size_t(Foot)]; p={}; p.x=RigX+R::ValveX[k]+1.; p.y=RigY+R::ValveY[k]; p.z=RigDeck; g->airborne=false; Loop(*g,.2); };
        Stand(0); Must(g->werf.Near(*g)==Werf::Offer::Valve,"no valve"); g->Step(e,Dt); Must(r.colour==1,"no colour"); double top=0.; for(int i=0;i<300;i++) { g->Step({},Dt); top=std::max(top,r.Flame()); } std::printf("one valve: %.1f times as high\n",top); Must(top>2. && top<3.,"one");
        Stand(0); g->Step(e,Dt); Loop(*g,.5); g->werf.Hear({R::Burns,1,2.,0.,0.,0.}); top=0.; for(int i=0;i<500;i++) { g->Step({},Dt); top=std::max(top,r.Flame()); } std::printf("two valves: %.1f times as high\n",top); Must(top>4.5,"two"); Must(std::abs(r.Flame()-1.)<.05,"it stays high");
    }
    // Twelve children on keys from all over the deck, up the steps to the hatch. On 24 December two of six came there: a rail stood across the middle of the steps and nothing held them at the sides.
    if(Want("hek")) {
        // The rail round the deck holds whoever runs against it, on every side and in the corners; and over it he can jump.
        int held=0,over=0; constexpr int Ways=24;
        for(int k=0;k<Ways;k++) for(int jumps=0;jumps<2;jumps++) {
            auto g=Yard(); g->SetActiveForTest(Foot); Pose& p=g->fleet[size_t(Foot)]; p={}; p.x=RigX-4.; p.y=RigY+4.; p.z=RigDeck; g->airborne=false; const double a=2.*3.14159265*(k+.3)/Ways,step=k%2?Dt:1./30.; Control c; c.go=1.; c.viewYaw=a; bool sea=false;
            for(double t=0.;t<14.;t+=step) { c.jump=jumps && !g->airborne && !g->Swimming() && std::fmod(t,.7)<step; c.boost=k%3==0; g->Step(c,step); sea|=g->Player().z<RigDeck-3.; }
            if(!jumps) held+=!sea; else over+=sea; if(!jumps && sea) std::printf("  through the rail towards %.0f degrees: %.1f %.1f\n",a*57.3,g->Player().x-RigX,g->Player().y-RigY);
        }
        std::printf("the rail round the deck: holds %d of %d, jumped over %d of %d\n",held,Ways,over,Ways); Must(held>=Ways-1,"the rail lets him through"); Must(over>Ways/2,"he cannot jump over it");      // one of them runs through the gate and down the slide
    }
    if(Want("zwemmer")) {
        // Whoever jumps off the rig gets back up: it comes down for him, waits at its rope, and takes him along. Children on keys, from all round it, two by two as well.
        const auto Sea=[&](double a,double far) { auto g=Yard(); for(double sx:{-1.,1.}) for(double sy:{-1.,1.}) g->walls.push_back({RigX+sx*26.,RigY+sy*18.,4.6,4.6,RigDeck-2.}); g->Settle(); g->SetActiveForTest(Foot); Pose& p=g->fleet[size_t(Foot)]; p={}; p.x=RigX+far*std::cos(a); p.y=RigY+far*.8*std::sin(a); p.z=-.9; p.yaw=a*2.; g->swim=true; g->airborne=false; return g; };
        int up=0,kids=0; double most=0.;
        for(int k=0;k<24;k++) {
            auto g=Sea(k*.7,k%3==0?12.:k%3==1?46.:72.); Vingers keys; double t=0.; const double step=k%2?Dt:1./30.; bool ok=false; const auto& r=g->werf.redding;
            for(;t<150. && !ok;t+=step) { const auto b=r.Now(); const bool sails=r.Away() && r.t>r.Leaps && r.t<r.Hangs; const double x=sails?b.at.x:RigX+R::LieX+13.6,y=sails?b.at.y:RigY+R::LieY; const Pose& me=g->Player(); Control c; const bool sits=g->werf.on==Werf::Plons;
                c.go=sits || std::hypot(x-me.x,y-me.y)<1.5?0.:1.; c.viewYaw=std::atan2(y-me.y,x-me.x); keys.Press(*g,c,step); c.use=!sits && g->werf.Near(*g)==Werf::Offer::Boat; g->Step(c,step); ok=!sits && !g->Swimming() && !g->airborne && me.z>RigDeck-.1; }
            ++kids; up+=ok; most=std::max(most,t); if(!ok) std::printf("  child %d is still at %.1f %.1f %.1f, the boat at %.1f s\n",k,g->Player().x-RigX,g->Player().y-RigY,g->Player().z,r.t);
        }
        std::printf("out of the sea onto the rig: %d of %d, %.0f s at most\n",up,kids,most); Must(up==kids,"a swimmer does not get back onto the rig"); Must(most<120.,"it takes too long");
        // Whoever only wants to swim: it goes up again without him, and does not come every minute.
        { auto g=Sea(1.,30.); const auto& r=g->werf.redding; int trips=0,was=0; double gone=0.; for(int i=0;i<int(420./Dt);i++) { g->Step({},Dt); trips+=r.count!=was; was=r.count; gone+=r.Away(); } std::printf("one who stays in the water for seven minutes: it came %d times, away %.0f s\n",trips,gone*Dt); Must(trips>=2 && trips<=4,"it comes too often, or only once"); }
        // Two of them in the water: the first who sits waits for the second, and both lie at the same time.
        { auto a=Sea(.3,40.),b=Sea(2.8,40.); double late=0.,off=0.; int both=0; a->words.me=0; b->words.me=1; Vingers ka,kb; bool sat=false;
          for(double t=0.;t<150.;t+=Dt) { int n=0; for(Game* g:{a.get(),b.get()}) { const auto& r=g->werf.redding; const auto q=r.Now(); const Pose& me=g->Player(); Control c; const bool sits=g->werf.on==Werf::Plons,sails=r.Away() && r.t>r.Leaps; const double x=sails?q.at.x:RigX+R::LieX+13.6,y=sails?q.at.y:RigY+R::LieY; c.go=sits || g->Swimming()==false || std::hypot(x-me.x,y-me.y)<1.5?0.:1.; c.viewYaw=std::atan2(y-me.y,x-me.x); (n?kb:ka).Press(*g,c,Dt); c.use=!sits && g->werf.Near(*g)==Werf::Offer::Boat && g->Swimming(); g->Step(c,Dt); ++n; }
              for(auto& m:a->werf.told) b->werf.Hear(m);
              for(auto& m:b->werf.told) a->werf.Hear(m);
              a->werf.told.clear(); b->werf.told.clear(); const auto &ra=a->werf.redding,&rb=b->werf.redding; if(ra.Away() && rb.Away()) off=std::max(off,std::hypot(ra.Now().at.x-rb.Now().at.x,ra.Now().at.y-rb.Now().at.y,ra.Now().at.z-rb.Now().at.z)); if(a->werf.on==Werf::Plons && b->werf.on==Werf::Plons) { if(!sat) late=t; sat=true; Must(ra.place!=rb.place,"two on one chair"); } both=a->Player().z>RigDeck-.1 && b->Player().z>RigDeck-.1 && a->werf.on==Werf::None && b->werf.on==Werf::None; if(both) break; }
          std::printf("two in the water: together in it after %.0f s, both up: %d, the two boats at most %.2f m apart\n",late,both,off); Must(both && sat,"the two do not come up together"); Must(off<2.5,"two boats"); }
    }
    if(Want("trap")) {
        const double x=RigX+R::HatchX-.03,top=RigY+R::LieY+1.75,foot=top+33.*.262; int there=0,falls=0; double most=0.;
        for(int k=0;k<12;k++) {
            auto g=Yard(); g->SetActiveForTest(Foot); Pose& me=g->fleet[size_t(Foot)]; me={}; const double a=.2+k*.24; me.x=x+std::cos(a)*(3.+k%4)*(k%2?1.:-1.); me.y=foot+std::sin(a)*(3.+k%3)+.8; me.z=RigDeck+.05; me.yaw=k*.9; g->airborne=false; Loop(*g,.2);
            Vingers keys; const double dt=k%3?Dt:1./30.; int goal=0; double t=0.,high=me.z; bool up=false; const double way[3][2]={{x,foot+.9},{x,top-.3},{RigX+R::HatchX,RigY+R::LieY}};
            for(;t<40. && !up;t+=dt) { while(goal<2 && std::hypot(me.x-way[goal][0],me.y-way[goal][1])<(goal?.8:1.)) ++goal; Control c; c.go=1.; const double far=std::hypot(way[goal][0]-me.x,way[goal][1]-me.y),near=goal==1?std::min(1.,1.6/std::max(far,.01)):1.; const double tx=goal==1?x:me.x+(way[goal][0]-me.x)*near,ty=me.y+(way[goal][1]-me.y)*near; c.viewYaw=std::atan2(ty-me.y,tx-me.x); keys.Press(*g,c,dt); g->Step(c,dt);
                high=std::max(high,me.z); if(high-me.z>1.) { ++falls; high=me.z; goal=0; } up=g->werf.redding.Near(*g)==R::Offer::In; }
            there+=up; most=std::max(most,t); if(!up) std::printf("  child %d ends at %.1f %.1f %.1f from the foot of the steps\n",k,me.x-x,me.y-foot,me.z-RigDeck);
        }
        std::printf("up the steps with keys: %d of 12 there, %d falls, %.0f s at most\n",there,falls,most); Must(there==12 && falls==0 && most<20.,"the steps to the lifeboat are too hard with keys");
    }
    std::puts(poor?"REDDING FAILED":"Redding: all good"); return poor?1:0;
}
