// Hours of swimming, diving, sailing and standing on the shore in the real sea of Westhaven, with the sharks of
// IslandSharks.h round him. He turns at random, looks round, stops, races off, and now and then swims straight at a shark.
//   (nothing)        a short fixed run for Tests/run.sh: fails on the promises of the class
//   SHARK_HOURS=40   that many hours; SHARK_SEED=12 one episode again; SHARK_TRACE=1 prints it four times a second; SHARK_FROM=1000 other episodes
#undef NDEBUG
#include "IslandInside.h"
#include "IslandGrounding.h"
#include "IslandTraffic.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandHangar.inl"
#include "IslandSpook.inl"
#include "IslandBroer.inl"
#include "IslandBoor.inl"
#include "IslandSharks.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace island;

namespace
{
constexpr double Pi=3.14159265358979;
struct Dice
{
    uint64_t s;
    explicit Dice(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); }
    uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; }
    double R() { return double(Next()>>11)/9007199254740992.; }
    double R(double a,double b) { return a+(b-a)*R(); }
};
std::unique_ptr<Game> Build()
{
    auto g=std::make_unique<Game>();
    g->Furnish(HouseInside); g->Furnish(ShipInside); g->Furnish(SpaceInside); g->Furnish(CastleInside); g->Furnish(VuurInside); g->Furnish(PiraatInside); g->Furnish(LoodsInside); g->Furnish(BoorInside); g->Furnish(HangarInside); g->Furnish(SpookInside); g->Furnish(BroerInside);
    std::ifstream in("Tests/World.txt"); std::string line;
    while(std::getline(in,line)) { std::istringstream s(line); char sort=0; s>>sort; if(sort=='W') { Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g->walls.push_back(b); } }
    g->Settle();
    return g;
}

enum How { Swim, Dive, Sail, Sub, Shore, Hows };
const char* HowName[Hows]={"zwemmen","duiken","varen","onderzeeer","van de kant"};
struct Sum
{
    double time[Hows]={},shark[Hows]={},whale[Hows]={},deepTime[Hows]={},wait=0.,longest=0.,nearest=99.,hard=99.,pressed=0.,hunt=0.,fastest=0.,over=0.,jerk=0.,spin=0.,stuck=0.,swimming=0.,shocks=0.,jolts=0.;
    int dives=0,seen=0,visits[Hows]={},giants[Hows]={},rolls=0,watched=0,arrivals=0,behind=0;
    int close=0,ground=0,jump=0,quick=0,popped=0,turned=0,ship=0,land=0;
    void Add(const Sum& o)
    {
        for(int i=0;i<Hows;i++) { time[i]+=o.time[i]; shark[i]+=o.shark[i]; whale[i]+=o.whale[i]; deepTime[i]+=o.deepTime[i]; visits[i]+=o.visits[i]; giants[i]+=o.giants[i]; }
        wait+=o.wait; longest=std::max(longest,o.longest); nearest=std::min(nearest,o.nearest); hard=std::min(hard,o.hard); pressed+=o.pressed; hunt+=o.hunt; fastest=std::max(fastest,o.fastest); over=std::max(over,o.over); jerk=std::max(jerk,o.jerk); spin=std::max(spin,o.spin); stuck+=o.stuck; swimming+=o.swimming; shocks+=o.shocks; jolts+=o.jolts;
        dives+=o.dives; seen+=o.seen; rolls+=o.rolls; watched+=o.watched; arrivals+=o.arrivals; behind+=o.behind; close+=o.close; ground+=o.ground; jump+=o.jump; quick+=o.quick; popped+=o.popped; turned+=o.turned; ship+=o.ship; land+=o.land;
    }
};
std::mutex say; std::map<std::string,int> said;
void Tell(const char* what,uint64_t seed,double t,int i,const Sharks::Fish& f,const Sharks::Guest& h,double v)
{
    std::lock_guard<std::mutex> l(say);
    if(said[what]++>=(std::getenv("SHARK_SEED")?40:4)) return;
    std::printf("  %s seed %d t %.2f fish %d doing %d at %.1f %.1f %.2f yaw %.2f speed %.2f | him %.1f %.1f %.2f yaw %.2f speed %.2f under %d | %.3f\n",what,int(seed),t,i,int(f.doing),f.x,f.y,f.z,f.yaw,f.Speed(),h.x,h.y,h.z,h.yaw,h.speed,h.under,v);
}

Sum Play(const Game& g,uint64_t seed,double seconds)
{
    Sum sum; Dice d(seed); Sharks sharks{uint32_t(seed*7919+13)};
    const bool trace=std::getenv("SHARK_TRACE")!=nullptr;
    const double rate=seed%3==0?30.:seed%3==1?144.:60.;
    double clockAt=d.R(0.,4000.);
    // The sea as the game sees it: the bottom, everything solid, the boats that lie there and those that pass.
    const auto Deep=[&](double x,double y) { return -Surface(x,y); };
    const auto Water=[&](double x,double y)->double {
        const double deep=std::min(Deep(x,y),std::min(Deep(x+.9,y),std::min(Deep(x-.6,y+.8),Deep(x-.6,y-.8))));
        if(deep<1.) return 0.;
        return g.Obstructed(x,y,.13,1.2,.9)?0.:deep;
    };
    Sharks::Guest him; How how=Swim; double left=0.,wish=0.,speedTo=0.,turnFor=0.,lookOff=0.,lookTo=0.,zTo=0.,chase=0.; int prey=0;
    him.angle=d.R()<.4?1.:.78;
    double sinceDive=-1.,inView=0.; bool diveGood=false,diveSeen=false;
    double hunted=-1.; // until then he hunts a shark, or has just stopped
    double carried=0.; // the highest speed he had in the last seconds
    bool tight[Sharks::Count]={}; double seenFor[Sharks::Count]={},unseen[Sharks::Count]; for(double& u:unseen) u=99.;
    const auto Place=[&](How h) {
        how=h;
        for(int n=0;n<4000;n++) {
            double x=d.R(-1700.,1700.),y=d.R(-1700.,1700.); const double deep=Deep(x,y);
            if(h==Shore) {
                if(deep>-.2 || deep<-3.) continue;
                bool sea=false; double at=0.; for(int k=0;k<8;k++) { const double a=k*Pi/4.; if(Deep(x+std::cos(a)*30.,y+std::sin(a)*30.)>3.5) { sea=true; at=a; } }
                if(!sea) continue;
                him.yaw=him.look=at;
            } else {
                if(deep<(h==Swim?2.:4.) || deep>45. || g.Obstructed(x,y,.13,3.,1.)) continue;
                bool open=true; for(int k=0;k<6;k++) open=open && Deep(x+std::cos(k*Pi/3.)*12.,y+std::sin(k*Pi/3.)*12.)>1.6;
                if(!open) continue;
                him.yaw=him.look=d.R(-Pi,Pi);
            }
            him.x=x; him.y=y; break;
        }
        him.wet=h!=Shore; him.under=h==Dive || h==Sub; him.half=h==Sail?d.R(2.2,5.):h==Sub?2.6:.55; him.wide=h==Sail?him.half*.34:h==Sub?1.1:.3;
        him.speed=0.; speedTo=0.; wish=him.yaw; lookOff=lookTo=0.; turnFor=0.; him.z=h==Shore?1.5:0.; zTo=him.under?-1.8:0.; left=d.R(60.,150.); chase=0.;
    };
    Place(How(seed%5==4?Shore:int(d.R(0.,3.99)))); if(him.under) him.z=-1.8;
    double t=0.;
    while(t<seconds) {
        const double dt=(d.R()<.002?d.R(.05,.2):1./rate*d.R(.85,1.15)); t+=dt; clockAt+=dt; left-=dt;
        sharks.sailing=0;
        for(int j=0;j<SeaCount && sharks.sailing<Sharks::Room;j++) { const auto b=SeaTraffic(j,clockAt); if(std::abs(b.pose.x-him.x)>90. || std::abs(b.pose.y-him.y)>90.) continue; const double lengthOf=(b.model==Vessel::Ferry?24.:b.model==Vessel::Yacht?14.:b.model==Vessel::Sailing?9.:7.2)*b.size; sharks.ships[sharks.sailing++]={b.pose.x,b.pose.y,b.pose.yaw,b.pose.speed,lengthOf*.5,lengthOf*.155}; }
        // What he does.
        bool jumped=false;
        if(left<0.) {
            const double p=d.R();
            if(how==Swim && p<.75) { how=Dive; him.under=true; zTo=-1.8; left=d.R(25.,110.); }
            else if(how==Dive && p<.6) { how=Swim; him.under=false; zTo=0.; left=d.R(20.,90.); }
            else { Place(How(int(d.R(0.,4.7)))); if(him.under) him.z=-1.8; jumped=true; }
        }
        const double deep=Deep(him.x,him.y);
        turnFor-=dt; chase-=dt;
        if(turnFor<0.) {
            turnFor=d.R(.6,7.); const double top=how==Swim?(d.R()<.2?5.8:3.3):how==Dive?(d.R()<.15?5.8:3.):how==Sub?6.:how==Sail?(d.R()<.4?6.:13.):2.5;
            speedTo=d.R()<.28?0.:top*d.R(.6,1.); wish=d.R()<.35?wish:him.yaw+d.R(-1.,1.)*(d.R()<.15?Pi:1.); lookTo=d.R()<.3?d.R(-2.2,2.2):0.; if(d.R()<.1) { chase=d.R(3.,8.); prey=int(d.R(0.,3.99)); }
            if(him.under) zTo=-d.R(1.4,std::max(1.6,std::min(deep-.9,14.)));
        }
        if(chase>0. && how!=Shore && sharks.all[prey].Here()) { hunted=t+4.; const auto& f=sharks.all[prey]; wish=std::atan2(f.y-him.y,f.x-him.x); speedTo=how==Swim || how==Dive?5.8:how==Sub?6.:9.; if(him.under) zTo=f.z; }
        if(how!=Shore) {
            // He does not swim up the beach: he turns to where it is deeper.
            const double ahead=3.+him.speed*(how==Sail?2.:1.),need=how==Swim?1.5:how==Dive?2.2:3.;
            if(Deep(him.x+std::cos(him.yaw)*ahead,him.y+std::sin(him.yaw)*ahead)<need) { double bestD=-1.; for(int k=0;k<8;k++) { const double a=him.yaw+k*Pi/4.,q=Deep(him.x+std::cos(a)*ahead,him.y+std::sin(a)*ahead); if(q>bestD) { bestD=q; wish=a; } } speedTo=std::min(speedTo,2.); chase=0.; }
        } else speedTo=0.;
        const double turnRate=how==Sail?std::min(.9,.25+him.speed*.12):how==Sub?.9:2.6,off=Sharks::Wrap(wish-him.yaw);
        him.yaw=Sharks::Wrap(him.yaw+std::max(-turnRate*dt,std::min(turnRate*dt,off)));
        const double gain=(how==Sail || how==Sub?3.5:7.)*dt; him.speed+=std::max(-gain,std::min(gain,speedTo-him.speed));
        const double nx=him.x+std::cos(him.yaw)*him.speed*dt,ny=him.y+std::sin(him.yaw)*him.speed*dt;
        if(how==Shore || Deep(nx,ny)>1.) { him.x=nx; him.y=ny; } else him.speed=0.;
        him.z+=std::max(-1.8*dt,std::min(1.8*dt,(him.under?std::max(zTo,-Deep(him.x,him.y)+.7):zTo)-him.z));
        lookOff+=std::max(-2.5*dt,std::min(2.5*dt,lookTo-lookOff));
        him.look=Sharks::Wrap(him.yaw+lookOff); const double back=how==Sail?11.:how==Sub?8.:4.5; him.eyeX=him.x-std::cos(him.look)*back; him.eyeY=him.y-std::sin(him.look)*back;
        carried=jumped?him.speed:std::max(him.speed,carried+(him.speed-carried)*(1.-std::exp(-dt/1.1)));

        Sharks::Fish was[Sharks::Count]; for(int i=0;i<Sharks::Count;i++) was[i]=sharks.all[i];
        sharks.Step(dt,him,Water);

        // ---- What came of it
        if(jumped) { for(double& s:seenFor) s=0.; for(double& u:unseen) u=99.; }
        sum.hunt+=t<hunted?dt:0.; sum.time[how]+=dt; if(deep>=8.) sum.deepTime[how]+=dt;
        bool any=false;
        for(int i=0;i<Sharks::Count;i++) {
            const Sharks::Fish& f=sharks.all[i];
            const double eye=std::hypot(f.x-him.eyeX,f.y-him.eyeY);
            const bool shows=f.Here() && Sharks::Pictured(him,f.x,f.y,-.05) && (him.under?eye<32.:eye<80. && f.z>(i==Sharks::Giant?-3.2:-1.));
            if(shows) { if(seenFor[i]<=0. && (unseen[i]>8.)) { i==Sharks::Giant?++sum.giants[how]:++sum.visits[how]; } seenFor[i]+=dt; unseen[i]=0.; (i==Sharks::Giant?sum.whale:sum.shark)[how]+=i==Sharks::Giant || !any?dt:0.; any=any || i!=Sharks::Giant; }
            else { seenFor[i]=0.; unseen[i]+=dt; }
            if(f.tumble>=0. && was[i].tumble<0.) { ++sum.rolls; }
            if(f.tumble<0. && was[i].tumble>=0. && f.Here() && shows) ++sum.watched;
            if(trace && std::floor(t*4.)!=std::floor((t-dt)*4.) && f.Here()) std::printf("%7.2f %-8s look %.2f in %.1f fish %d doing %d far %5.1f gap %5.2f z %5.2f v %4.2f turn %5.2f aim %5.2f held %.2f show %d roll %.1f | speed %.1f deep %.1f | water %.1f %.1f %.1f floor %.1f\n",t,HowName[how],Sharks::Wrap(std::atan2(f.y-him.eyeY,f.x-him.eyeX)-him.look),inView,i,int(f.doing),std::hypot(f.x-him.x,f.y-him.y),sharks.Gap(i,him),f.z,f.Speed(),f.turn,Sharks::Wrap(f.aim-f.yaw),f.held,shows,f.tumble,him.speed,deep,Water(f.x+std::cos(f.yaw)*Sharks::Long(i),f.y+std::sin(f.yaw)*Sharks::Long(i)),Water(f.x,f.y),Water(f.x-std::cos(f.yaw)*Sharks::Long(i),f.y-std::sin(f.yaw)*Sharks::Long(i)),f.floor);
            // It came or it went: not where he could see it.
            for(int k=0;k<2 && !jumped;k++) {        // k 0: it went, 1: it came
                const bool other=f.visit!=was[i].visit; if(k?!(f.Here() && (other || !was[i].Here())):!(was[i].Here() && (other || !f.Here()))) continue;
                const Sharks::Fish& q=k?f:was[i]; const double far=std::hypot(q.x-him.eyeX,q.y-him.eyeY);
                const bool plain=Sharks::Pictured(him,q.x,q.y) && (him.under?far<55.:far<120. && (q.z>-2. || far<17.));
                if(plain) { ++sum.popped; Tell(k?"pops up":"pops off",seed,t,i,q,him,far); }
                sum.arrivals+=k;
            }
            if(!f.Here()) continue;
            sum.swimming+=dt; if(f.held>.5) sum.stuck+=dt;
            // Distance: nine points of the one against nine of the other.
            const double hw=him.wide+Sharks::Thick(i); double flat=99.;
            for(int a=-4;a<=4;a++) for(int b=-4;b<=4;b++) { const double p=a*.25*Sharks::Long(i),q=b*.25*std::max(0.,him.half-him.wide); flat=std::min(flat,std::hypot(f.x+std::cos(f.yaw)*p-him.x-std::cos(him.yaw)*q,f.y+std::sin(f.yaw)*p-him.y-std::sin(him.yaw)*q)); }
            const double gap=std::hypot(std::max(0.,flat-hw),std::max(0.,std::abs(f.z-him.z)-Sharks::Tall(i)));
            if(him.wet) { double& least=t<hunted?sum.hard:sum.nearest; least=std::min(least,gap); if(gap<2.) { if(t<hunted) sum.pressed+=dt; else { sum.close+=!was[i].Here() || !tight[i]; tight[i]=true; } Tell(t>=hunted?"too close":gap<.8?"hunted, very near":"pressed",seed,t,i,f,him,gap); } else if(gap>3.) tight[i]=false; }
            // The bottom, the land, the piers and the ships.
            for(int a=-1;a<=1;a++) { const double x=f.x+std::cos(f.yaw)*a*Sharks::Long(i)*.95,y=f.y+std::sin(f.yaw)*a*Sharks::Long(i)*.95,q=Deep(x,y); if(q<.8) { ++sum.land; Tell("on land",seed,t,i,f,him,q); } else if(f.z-(i==Sharks::Giant?.75:.3)<-q) { ++sum.ground; Tell("in the bottom",seed,t,i,f,him,q); } }
            if(g.Obstructed(f.x,f.y,.13,.35,.9)) { ++sum.ship; Tell("in something",seed,t,i,f,him,0.); }
            for(int j=0;j<sharks.sailing;j++) if(sharks.Clear(i,sharks.ships[j],0.,0.,0.)<.1 && f.z>(i==Sharks::Giant?-3.4:-2.)) { ++sum.ship; Tell("in a ship",seed,t,i,f,him,sharks.ships[j].speed); }
            if(!was[i].Here() || jumped || f.visit!=was[i].visit) continue;
            const double cap=std::max(3.5,std::min(9.,1.2*carried)),step=std::hypot(f.x-was[i].x,f.y-was[i].y),spin=std::abs(Sharks::Wrap(f.yaw-was[i].yaw));
            sum.fastest=std::max(sum.fastest,step/dt); sum.over=std::max(sum.over,step/dt-cap);
            if(step>cap*dt*1.03+.003) { ++sum.quick; Tell("too fast",seed,t,i,f,him,step/dt); }
            if(step>9.5*dt+.01 || std::abs(f.z-was[i].z)>2.6*dt+.01) { ++sum.jump; Tell("jumps",seed,t,i,f,him,step); }
            sum.spin=std::max(sum.spin,spin/dt); if(spin>1.9*dt+.005) { ++sum.turned; Tell("whips round",seed,t,i,f,him,spin/dt); }
            const double hard=std::hypot(f.goX-was[i].goX,f.goY-was[i].goY)/std::max(dt,1./60.); sum.jerk=std::max(sum.jerk,hard); if(hard>20.) { (t<hunted?sum.jolts:sum.shocks)+=dt; if(hard>35. && t>hunted) Tell("starts",seed,t,i,f,him,hard); }
        }
        // The first twenty seconds under water, with four metres or more round him.
        const bool under=him.under && him.wet;
        if(under && (sinceDive<0. || jumped)) { sinceDive=0.; inView=0.; diveGood=true; diveSeen=false; }
        if(!under) sinceDive=-1.;
        if(sinceDive>=0. && sinceDive<20.) {
            sinceDive+=dt; if(Deep(him.x,him.y)<4.) diveGood=false;
            bool view=false; for(int i=0;i<Sharks::Giant;i++) { const auto& f=sharks.all[i]; view=view || (f.Here() && std::hypot(f.x-him.eyeX,f.y-him.eyeY)<26. && Sharks::Pictured(him,f.x,f.y,-.05)); }
            if(view) inView+=dt;
            if(inView>.7 && !diveSeen) { diveSeen=true; if(diveGood) { sum.wait+=sinceDive; } }
            if(sinceDive>=20. && diveGood) { ++sum.dives; if(diveSeen) ++sum.seen; else Tell("not seen",seed,t,0,sharks.all[0],him,sharks.all[0].rest); }
        }
    }
    return sum;
}
}

int main()
{
    const auto g=Build();
    const char* one=std::getenv("SHARK_SEED"); const char* much=std::getenv("SHARK_HOURS"); const char* from=std::getenv("SHARK_FROM");
    const int first=from?std::atoi(from):0;
    const double each=300.,hours=much?std::atof(much):6.;
    if(one) { const Sum s=Play(*g,uint64_t(std::atoll(one)),each); std::printf("seed %s: dives %d seen %d nearest %.2f close %d ground %d land %d popped %d\n",one,s.dives,s.seen,s.nearest,s.close,s.ground,s.land,s.popped); return 0; }
    const int n=int(hours*3600./each+.5); std::atomic<int> next{0}; Sum part[3]; std::mutex m; std::vector<std::thread> crew;
    for(int k=0;k<4;k++) crew.emplace_back([&] { for(int i;(i=next++)<n;) { const Sum s=Play(*g,uint64_t(first+i),each); std::lock_guard<std::mutex> l(m); part[i%3].Add(s); } });
    for(auto& c:crew) c.join();
    Sum all; for(const Sum& s:part) all.Add(s);
    std::printf("%.1f hours with the sharks\n",hours);
    for(int i=0;i<Hows;i++) std::printf("  %-12s %5.0f min: a shark in the picture %4.1f %% of the time, a visit every %4.1f min; the whale shark %4.1f %%, every %5.1f min of deep water\n",HowName[i],all.time[i]/60.,100.*all.shark[i]/std::max(1.,all.time[i]),all.time[i]/60./std::max(1,all.visits[i]),100.*all.whale[i]/std::max(1.,all.time[i]),all.deepTime[i]/60./std::max(1,all.giants[i]));
    std::printf("  dives in 4 m or more: %d, seen within 20 s: %.1f %% (30/s %.1f, 60/s %.1f, 144/s %.1f), after %.1f s on average\n",all.dives,100.*all.seen/std::max(1,all.dives),100.*part[0].seen/std::max(1,part[0].dives),100.*part[2].seen/std::max(1,part[2].dives),100.*part[1].seen/std::max(1,part[1].dives),all.wait/std::max(1,all.seen));
    std::printf("  rolls %d (%.0f %% in the picture at the end), arrivals %d, standing still for want of room %.2f %%\n",all.rolls,100.*all.watched/std::max(1,all.rolls),all.arrivals,100.*all.stuck/std::max(1.,all.swimming));
    std::printf("  nearest %.2f m, fastest %.2f m/s (%.2f above calm), turning %.2f rad/s, hardest change of speed %.1f m/s2 (over 20: %.3f %% of the time)\n",all.nearest,all.fastest,std::max(0.,all.over),all.spin,all.jerk,100.*all.shocks/std::max(1.,all.swimming));
    std::printf("  hunted by him for %.0f min: nearest %.2f m, nearer than 2 m for %.1f s in all, sudden moves for %.1f s\n",all.hunt/60.,all.hard,all.pressed,all.jolts);
    std::printf("  too close %d times, in the bottom %d, on land %d, in something %d, jumps %d, too fast %d, whips round %d, comes or goes in sight %d\n",all.close,all.ground,all.land,all.ship,all.jump,all.quick,all.turned,all.popped);
    // A meeting nearer than two metres that he did not ask for (a boat that gives full gas right behind one): four in 96 hours before the islands were laid out anew, eight after. One in this short run is chance, two are not.
    bool good=all.pressed<.002*all.hunt+1. && all.close<=std::max(1.,hours/6.) && all.ground+all.land+all.ship+all.jump+all.quick+all.turned+all.popped==0;
    good=good && all.seen>=.95*all.dives; for(const Sum& s:part) good=good && s.seen>=.88*s.dives;   // few dives in each, so a little room
    std::printf(good?"SHARKS PASS\n":"SHARKS FAIL\n");
    return good?0:1;
}
