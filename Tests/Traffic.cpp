// The traffic by itself, and how it takes the player. Nothing here looks inside the network:
// these are the things somebody in the passenger seat would notice.
#include "IslandCityFloor.h"
#include "IslandTraffic.h"
#include "IslandShape.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <future>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace island;

static std::atomic<int> bad{0};       // it goes on after a fault: so one run shows them all
static void need(bool ok,const char* what,double a=0.,double b=0.) {
    if(ok || ++bad>30) return;
    std::printf("FAIL traffic: %s  (%g, %g)\n",what,a,b);
}

// Two boxes on the road, with the size of the bodies that are drawn.
struct Box { double x,y,z,yaw,length,width; };
static Box Of(const Driver& d) {
    return {d.p.x,d.p.y,d.p.z,d.p.yaw,RoadNetwork::HalfLength(d.type),RoadNetwork::HalfWidth(d.type)};
}
static bool Over(const Box& a,const Box& b,double slack=.04) {
    if(std::abs(a.z-b.z)>1.8) return false;
    const double dx=b.x-a.x,dy=b.y-a.y,al=a.length-slack,aw=a.width-slack,bl=b.length-slack,bw=b.width-slack;
    const double ac=std::cos(a.yaw),as=std::sin(a.yaw),bc=std::cos(b.yaw),bs=std::sin(b.yaw);
    const double along=std::abs(ac*bc+as*bs),across=std::abs(ac*bs-as*bc);
    return std::abs(dx*ac+dy*as)<al+bl*along+bw*across && std::abs(dy*ac-dx*as)<aw+bl*across+bw*along &&
           std::abs(dx*bc+dy*bs)<bl+al*along+aw*across && std::abs(dy*bc-dx*bs)<bw+al*across+aw*along;
}

// Counts every pair of cars that starts to overlap within a piece of the map.
struct Overlaps {
    std::set<std::pair<int,int>> now,was;
    int count=0;
    void Look(const RoadNetwork& roads,double x0,double x1,double y0,double y1) {
        std::unordered_map<long,std::vector<int>> cell;
        now.clear();
        const auto& cars=roads.Cars();
        for(int i=0;i<int(cars.size());i++) {
            const Pose& p=cars[i].p;
            if(p.x<x0 || p.x>x1 || p.y<y0 || p.y>y1) continue;
            const long cx=long((p.x+9000.)/12.),cy=long((p.y+9000.)/12.);
            for(long a=cx-1;a<=cx+1;a++) for(long b=cy-1;b<=cy+1;b++) {
                const auto f=cell.find(a*100000+b);
                if(f!=cell.end()) for(int j:f->second) if(Over(Of(cars[i]),Of(cars[j]))) now.insert({std::min(i,j),std::max(i,j)});
            }
            cell[cx*100000+cy].push_back(i);
        }
        for(const auto& pair:now) if(!was.count(pair)) { ++count; const Pose &a=cars[size_t(pair.first)].p,&b=cars[size_t(pair.second)].p; if(count<12) std::printf("  %d in %d at %.0f %.0f %.1f and %.0f %.0f %.1f, %.1f and %.1f m/s, turned %.2f\n",pair.first,pair.second,a.x,a.y,a.z,b.x,b.y,b.z,a.speed,b.speed,b.yaw-a.yaw); }
        std::swap(now,was);
    }
};

constexpr double Avenue=-90.;             // the boulevard over the long bridge to the new city: four lanes, 700 metres
constexpr wijk::Stek Corner=wijk::Place("nieuw/zuido"),Heart=wijk::Place("nieuw/noord1");

// A place on a street of the old town: `share` of its length (or the crossing nearest to it), `right` metres right of the middle, in its direction.
static Pose On(const char* street,double share,double right,double turned=0.,bool crossing=false) {
    const wijk::Plan& plan=wijk::Of(wijk::OldTown);
    int n=-1;                         // the longest piece with that name
    for(size_t k=0;k<plan.streets.size();k++) if(!std::strcmp(plan.streets[k].name,street) && (n<0 || plan.streets[k].Length()>plan.streets[size_t(n)].Length())) n=int(k);
    if(n>=0) {
        const wijk::Street& s=plan.streets[size_t(n)];
        double run=s.Length()*share;
        if(crossing) { double best=1e9,to=run; for(const wijk::Arm& a:plan.arms) if(a.street==n && std::abs(a.s-run)<best) { best=std::abs(a.s-run); to=a.s; } run=to; }
        const Waypoint q=s.At(run); const double yaw=s.Yaw(run);
        return {q.x-right*std::sin(yaw),q.y+right*std::cos(yaw),Ground+q.z,Wrap(yaw+turned)};
    }
    need(false,street);
    return {};
}
// In a town, and not on the road that arrives at one of its gates.
static bool Downtown(const Pose& p) {
    if(!wijk::Planned(p.x,p.y)) return false;
    for(const wijk::Approach& g:wijk::Approaches) if(std::hypot(g.x-p.x,g.y-p.y)<60.) return false;
    double away=0.,z=0.,along=0.; int which=0; if(RoadNear(p.x,p.y,9.,away,z,which,along) && away<CountryRoads()[size_t(which)].half) return false;      // a country road runs on for a while inside the edge of the plan
    return true;
}
// Whoever stands on the bending streets of the cities: with his whole body on the asphalt?
static bool Paved(const Driver& c,bool turns) {
    const double l=RoadNetwork::HalfLength(c.type)-.15,w=RoadNetwork::HalfWidth(c.type)-.1,cy=std::cos(c.p.yaw),sy=std::sin(c.p.yaw);
    for(double a:{-1.,0.,1.}) for(double b:{-1.,1.}) {
        const double x=c.p.x+a*l*cy-b*w*sy,y=c.p.y+a*l*sy+b*w*cy;
        // In a turn a corner of the body may hang a hand and a half over the kerb: the wheels do not.
        double lift=0.;
        bool on=wijk::Driven(x,y) || (wijk::Over(x,y,lift) && c.p.z>Ground+lift-1.);
        for(int k=0;k<8 && turns && !on;k++) on=wijk::Driven(x+.35*std::cos(k*.785),y+.35*std::sin(k*.785));
        if(!on) return false;
    }
    return true;
}

// The road under it: on a street that flies over another one, the deck.
// (Under a road in the air it is the road he drives on that counts, not the deck over his head.)
static double Floor(const Pose& p) { double lift=0.; if(wijk::Over(p.x,p.y,lift) && p.z>Ground+lift-1.5) return Ground+lift; const double top=Surface(p.x,p.y); if(std::abs(top-p.z)<.3) return top; static const Game empty; return empty.Floor(p.x,p.y,p.z+1.); }

// Three minutes of ordinary traffic around somebody who stands and watches.
static void ordinary(const char* name,double x0,double x1,double y0,double y1,Pose eye,size_t least,int crossed=100) {
    RoadNetwork roads;
    roads.Build();
    const auto& cars=roads.Cars();
    constexpr double dt=1./30.;
    constexpr int Steps=30*180;
    Overlaps overlaps;
    struct Memory { Pose p; double rate=0.,still=0.,blink=0.; int junction=-1; bool seen=false; };
    std::vector<Memory> memory(cars.size());
    double hardest=0.,sharpest=0.,longest=0.,slip=0.,off=0.,closest=1e9;
    int turns=0,silent=0,red=0,entered=0,jerks=0; Pose loose{};
    long inside=0;
    for(int k=0;k<Steps;k++) {
        roads.Step(dt,eye,true,false);
        overlaps.Look(roads,x0,x1,y0,y1);
        if(k%30==0) closest=std::min(closest,roads.MinimumGap());
        for(int i=0;i<int(cars.size());i++) {
            const Driver& c=cars[i];
            Memory& m=memory[size_t(i)];
            const auto route=roads.Where(i);
            // Beyond this range they may move a few times a second, which nobody can see.
            const bool here=c.p.x>x0 && c.p.x<x1 && c.p.y>y0 && c.p.y<y1 && std::hypot(c.p.x-eye.x,c.p.y-eye.y)<800.;
            if(here) {
                ++inside;
                longest=std::max(longest,m.still);
                if(m.seen) {
                    const double rate=Wrap(c.p.yaw-m.p.yaw)/dt;
                    if(const double hard=std::abs(c.p.speed-m.p.speed)/dt;hard>hardest) { hardest=hard; if(hard>7. && jerks++<6) std::printf("  %s: car %d from %.2f to %.2f m/s at %.1f %.1f after %.1f s, junction %d (was %d)\n",name,i,m.p.speed,c.p.speed,c.p.x,c.p.y,k*dt,route.junction,m.junction); }
                    if(m.rate<1e8) sharpest=std::max(sharpest,std::abs(rate-m.rate));
                    slip=std::max(slip,std::hypot(c.p.x-m.p.x,c.p.y-m.p.y)/dt-std::abs(c.p.speed));
                    m.rate=rate;
                } else m.rate=1e9;
                if(const double up=std::abs(c.p.z-Crossing(c.p.x))>.01 || std::abs(c.p.y-Avenue)>12.?std::abs(c.p.z-Floor(c.p)):0.;up>off) { off=up; loose=c.p; }
                if(k%6==0 && Downtown(c.p)) need(Paved(c,route.turn),"on the bent asphalt",c.p.x,c.p.y);
                if(route.junction>=0 && m.junction<0 && m.seen) {
                    ++entered;
                    if(route.turn) { ++turns; silent+=m.blink*route.turn<=0. || c.indicate*route.turn<=0.; }
                    if(route.lamps) {
                        // Its nose went over the line a moment ago. Red by then, and red before that?
                        double nx=330.,ny=Avenue,best=60.;
                        if(wijk::Planned(c.p.x,c.p.y)) for(const wijk::Node& n:wijk::Of(wijk::TownAt(c.p.x,c.p.y)).nodes) if(const double d=std::hypot(n.x-c.p.x,n.y-c.p.y);n.lamps && d<best) { best=d; nx=n.x; ny=n.y; }
                        const double ago=std::min(2.5,(RoadNetwork::HalfLength(c.type)+.4)/std::max(.8,c.p.speed));
                        red+=TrafficLight(nx,ny,route.eastWest,roads.Clock()-ago)==Signal::Stop && TrafficLight(nx,ny,route.eastWest,roads.Clock()-ago-.4)==Signal::Stop;
                    }
                }
            }
            m.still=std::abs(c.p.speed)<.2?m.still+dt:0.;
            m.p=c.p; m.seen=here; m.junction=route.junction;
            if(k%10==0) m.blink=c.indicate;
        }
    }
    need(overlaps.count==0,"no car ever drives through another",overlaps.count);
    need(longest<90.,"nobody stands still for ever",longest);
    need(hardest<7.,"nobody brakes or pulls up like a robot",hardest);
    need(sharpest<1.,"the wheel is turned, not yanked",sharpest);
    need(slip<2.,"cars roll, they do not slide",slip);
    if(off>=.45) std::printf("  a car %.2f off the ground at %.1f, %.1f, height %.2f, over %.2f\n",off,loose.x,loose.y,loose.z,Floor(loose));
    need(off<.45,"cars stand on the ground",off);
    need(closest>-.01,"cars in a lane keep apart",closest);
    need(entered>=crossed && silent*50<=turns,"whoever turns says so in time",silent,turns);
    need(red*200<=entered,"nobody drives through a red light",red,entered);
    need(size_t(inside/Steps)>=least,"there is something to see",double(inside)/Steps,double(least));
    std::printf("PASS  traffic: %s, %ld cars: 0 overlaps, %.0f s the longest wait, %.1f m/s2 the hardest braking, %d of %d turns announced\n",
        name,inside/Steps,longest,hardest,turns-silent,turns);
}

// Exactly: does a house of the cities stand on this spot? (wijk::Housed goes by a net of three metres and says yes beside a house as well.)
static bool inHouse(double x,double y) {
    for(int town=0;town<wijk::Towns();town++) for(const wijk::Lot& l:wijk::Lots(town)) {
        const double dx=x-l.x,dy=y-l.y,c=std::cos(l.yaw),s=std::sin(l.yaw),u=dx*c+dy*s,v=dy*c-dx*s;
        if(u<0. && u>-l.depth && std::abs(v)<l.front*.5) return true;
    }
    return false;
}
// Ten minutes over the whole island: everybody goes somewhere, and every road has its traffic.
static void everywhere() {
    RoadNetwork roads;
    roads.Build();
    const size_t count=roads.Cars().size();
    std::vector<std::set<int>> visited(count);
    std::vector<std::set<int>> users(size_t(roads.Roads()));
    Overlaps overlaps;
    double still=0.;
    int homes=0;
    // The cities neither run empty nor fill up, and outside them no row grows that never gets shorter.
    const auto spread=[&](int* town) {
        std::map<std::pair<int,int>,int> field; int most=0;
        town[0]=town[1]=0;
        for(const Driver& c:roads.Cars()) {
            if(c.loose) continue;
            if(wijk::Planned(c.p.x,c.p.y)) ++town[wijk::TownAt(c.p.x,c.p.y)==wijk::OldTown];
            else most=std::max(most,++field[{int(std::floor(c.p.x/300.)),int(std::floor(c.p.y/300.))}]);
        }
        return most;
    };
    int first[2],last[2];
    spread(first);
    for(int k=0;k<20*600;k++) {
        roads.Step(.05,{0.,-1800.,400.},false,false);
        if(k%20) continue;
        overlaps.Look(roads,-1e4,1e4,-1e4,1e4);
        for(int i=0;i<int(count);i++) {
            const auto route=roads.Where(i);
            still=std::max(still,route.still);
            // Nor does a house of the cities stand on a road, from wherever that road comes.
            if(const Pose& q=roads.Cars()[size_t(i)].p;!roads.Cars()[size_t(i)].loose && wijk::Planned(q.x,q.y))
                for(double e:{-2.4,0.,2.4}) if(const double x=q.x-std::sin(q.yaw)*e,y=q.y+std::cos(q.yaw)*e;wijk::Housed(x,y) && inHouse(x,y)) { ++homes; if(homes<5) std::printf("  a house on the road at %.0f, %.0f\n",x,y); }
            if(route.road<0) continue;
            visited[size_t(i)].insert(route.road);
            users[size_t(route.road)].insert(i);
        }
    }
    double mean=0.;
    size_t quiet=count,empty=0;
    for(const auto& v:visited) mean+=double(v.size())/double(count);
    for(const auto& u:users) { quiet=std::min(quiet,u.size()); empty+=u.empty(); }
    need(overlaps.count==0,"nowhere on the island",overlaps.count);
    need(homes==0,"a house on the road",homes);
    need(still<90.,"nor does anybody stand still for ever",still);
    need(empty==0 && quiet>=5,"every road gets traffic",double(quiet),double(empty));
    const int most=spread(last);
    std::printf("  after ten minutes the new city goes from %d to %d cars, the old town from %d to %d, and in the country at most %d drive in a square of 300 m\n",first[0],last[0],first[1],last[1],most);
    for(int t=0;t<2;t++) need(last[t]>.8*first[t] && last[t]<1.25*first[t],"a city keeps its traffic",first[t],last[t]);
    need(most<40,"no jam that keeps growing in the country",most);
    need(mean>4.,"cars come to many different roads",mean);
    need(roads.MinimumGap()>-.01,"cars keep apart out of sight too",roads.MinimumGap());
    std::printf("PASS  traffic: %zu cars on %d roads for ten minutes, each on %.1f of them, at least %zu on every road\n",count,roads.Roads(),mean,quiet);
}

// He stops somewhere stupid. Nobody touches him, and after a while they find a way round.
static void standing(const char* name,Pose him,bool foot,int least,double road=9.) {
    RoadNetwork roads;
    roads.Build();
    him.z=std::abs(him.y-Avenue)<12. && him.x>880.?Crossing(him.x):Surface(him.x,him.y);
    // Whoever is in that spot at the very start has nowhere to go.
    for(int k=0;k<30*14;k++) roads.Step(1./30.,him,foot,false);
    const auto& cars=roads.Cars();
    const Box box{him.x,him.y,him.z,him.yaw,foot?.4:2.35,foot?.4:1.};
    std::vector<char> inside(cars.size(),0);
    std::vector<double> before(cars.size()),still(cars.size(),0.);
    Overlaps overlaps;
    // Which way the street goes there; below zero: a crossing, where whoever comes from one side and leaves by another has passed him.
    const bool any=road<0.; struct Visit { double from=0.,close=1e9; bool in=false; }; std::vector<Visit> visits(cars.size());
    if(road>8.) road=std::abs(std::sin(him.yaw))>.95?1.5708:0.;
    const double rc=std::cos(road),rs=std::sin(road);
    int hits=0,passed=0,moods=0;
    double longest=0.;
    for(int k=0;k<30*180;k++) {
        roads.Step(1./30.,him,foot,false);
        overlaps.Look(roads,him.x-120.,him.x+120.,him.y-120.,him.y+120.);
        for(size_t i=0;i<cars.size();i++) {
            const Driver& d=cars[i];
            const double dx=d.p.x-him.x,dy=d.p.y-him.y,along=dx*rc+dy*rs,side=dy*rc-dx*rs;
            const double far=std::hypot(dx,dy);
            if(any) { Visit& v=visits[i]; const double a=std::atan2(dy,dx); if(far<40. && !v.in) v={a,far,true}; else if(v.in) { v.close=std::min(v.close,far); if(far>42.) { passed+=k>30*120 && v.close<16. && std::abs(Wrap(a-v.from))>.8; v.in=false; } } }
            if(far>60.) { still[i]=0.; before[i]=along; inside[i]=0; continue; }
            const bool hit=Over(Of(d),box,.02);
            hits+=hit && !inside[i];
            inside[i]=hit;
            still[i]=std::abs(d.p.speed)<.2?still[i]+1./30.:0.;
            longest=std::max(longest,still[i]);
            moods+=d.mood==Mood::GoesRound || d.mood==Mood::Waits;
            // The last minute counts: by then a jam would have formed.
            passed+=!any && k>30*120 && before[i]*along<0. && std::abs(side)<9.;
            before[i]=along;
        }
    }
    need(hits==0,name,hits);
    need(overlaps.count==0,"and nobody drives through another to get past him",overlaps.count);
    need(longest<90.,"nor waits for ever",longest);
    need(passed>=least,"traffic keeps moving past him",passed,least);
    need(moods>0,"somebody noticed him");
    std::printf("PASS  traffic: %s: no hits, %.0f s the longest wait, %d cars past in the last minute\n",name,longest,passed);
}

// How often is somebody in his way while he drives up and down the boulevard?
static double InTheWay(double speed,bool horn,int& overlaps,double& near,double from=880.) {
    RoadNetwork roads;
    roads.Build();
    Pose him{from,Avenue+3.2,3.,0.};
    him.speed=speed;
    Overlaps count;
    long blocked=0,seen=0;
    double sum=0.;
    for(int k=0;k<30*120;k++) {
        him.x+=speed/30.;
        if(him.x>1560.) him.x=880.;
        him.z=Crossing(him.x);
        roads.Step(1./30.,him,false,horn);
        count.Look(roads,him.x-120.,him.x+200.,-200.,20.);
        for(const Driver& d:roads.Cars()) {
            const double ahead=d.p.x-him.x,side=d.p.y-him.y;
            if(ahead<6. || ahead>45. || std::abs(side)>9. || std::cos(d.p.yaw)<.7) continue;
            ++seen; sum+=d.p.speed;
            blocked+=std::abs(side)<1.05+RoadNetwork::HalfWidth(d.type);
        }
    }
    overlaps=count.count;
    near=sum/double(std::max(1L,seen));
    return double(blocked)/double(std::max(1L,seen));
}
static void horns() {
    int a=0,b=0,c=0;
    double normal=0.,slow=0.,fast=0.;
    // From twelve places: who happens to drive in front of him differs so much that one ride says little.
    double quiet=0.,siren=0.; int overlap[2]={0,0};
    for(int k=0;k<12;k++) { const double from=880.+k*55.; quiet+=InTheWay(17.,false,a,normal,from)/12.; siren+=InTheWay(17.,true,b,slow,from)/12.; overlap[0]+=a; overlap[1]+=b; }
    a=overlap[0]; b=overlap[1];
    const double racing=InTheWay(38.,false,c,fast);
    need(siren<.4*quiet,"they move over for a siren",siren,quiet);
    need(slow<.75*normal,"and slow down",slow,normal);
    need(racing<.6*quiet,"and make room for somebody who comes racing",racing,quiet);
    // Rides of two minutes: with a siren the game before this one had .8 of these a ride, this one .25 (60 rides on two maps that differ in one road: 13 and 17).
    // Two in three rides was the limit, and one map in fifteen went over it by chance: now the same measure over four times as many rides.
    need(a==0 && b<=8 && c<=2,"without driving through each other",b,c);
    std::printf("PASS  traffic: in his way %.0f%% of the cars ahead, %.0f%% with a siren, %.0f%% when he races\n",quiet*100.,siren*100.,racing*100.);
}

// Cars that were hit leave their lane, and drive back into it without jumping.
static void back() {
    RoadNetwork roads;
    roads.Build();
    const Pose eye{1200.,-130.,3.};
    const auto& cars=roads.Cars();
    for(int k=0;k<300;k++) roads.Step(1./30.,eye,true,false);
    std::vector<int> loose;
    for(int i=0;i<int(cars.size()) && loose.size()<12;i++)
        if(std::abs(std::abs(cars[i].p.y-Avenue)-7.5)<1.5 && std::abs(cars[i].p.x-eye.x)<320. && i%2==0) loose.push_back(i);
    need(loose.size()>3,"enough cars to push",double(loose.size()));
    for(int i:loose) {
        roads.Leave(i);
        Driver& d=roads.Car(i);
        d.p.speed=0.; d.p.yaw+=.5; d.p.bank=.22; d.p.pitch=-.12;
        d.p.y+=d.p.y>Avenue?3.5:-3.5;
    }
    Overlaps overlaps;
    size_t returned=0;
    double jump=0.,snap=0.;
    std::vector<Pose> last(cars.size());
    for(int k=0;k<30*90;k++) {
        for(size_t i=0;i<cars.size();i++) last[i]=cars[i].p;
        if(k>60 && k%15==0) for(int i:loose) if(cars[i].loose) returned+=roads.Return(i);
        roads.Step(1./30.,eye,true,false);
        // Far away they move a few times a second, so only those in sight count.
        // And on the boulevard, where they were pushed: the foot of the pass has a kink of its own (.295 in the game before), and so has the foot of the bridge.
        for(int i:loose) if(!cars[i].loose && std::abs(cars[i].p.x-eye.x)<280. && std::abs(cars[i].p.y-Avenue)<40.) {
            jump=std::max(jump,std::hypot(cars[i].p.x-last[size_t(i)].x,cars[i].p.y-last[size_t(i)].y)*30.);
            snap=std::max(snap,std::max(std::abs(cars[i].p.bank-last[size_t(i)].bank),std::abs(cars[i].p.pitch-last[size_t(i)].pitch))*30.);
        }
        if(k>60) overlaps.Look(roads,eye.x-350.,eye.x+350.,-110.,-70.);
    }
    need(returned==loose.size(),"everybody gets back into his lane",double(returned),double(loose.size()));
    need(jump<26.,"and drives there",jump);
    for(int i:loose) need(cars[i].p.bank==0.,"on four wheels again",cars[i].p.bank);
    need(snap<.3,"and comes upright without a jolt",snap);
    need(overlaps.count<=2,"with care",overlaps.count);
    const int far=loose[0];
    roads.Leave(far);
    roads.Respawn(far,eye);
    need(!cars[far].loose && std::hypot(cars[far].p.x-eye.x,cars[far].p.y-eye.y)>400.,"or comes back out of sight",cars[far].p.x,cars[far].p.y);
    std::printf("PASS  traffic: %zu cars pushed off the boulevard, all back in their lane\n",returned);
}

// The frame rate makes no difference, and neither does a hiccup.
static void frames() {
    for(double dt:{1./144.,1./20.,.4}) {
        RoadNetwork roads;
        roads.Build();
        Overlaps overlaps;
        const Pose eye{Heart.x,Heart.y,Heart.z};
        for(double t=0.,look=0.;t<60.;t+=dt) {
            roads.Step(dt,eye,true,false);
            if(t<look) continue;
            look+=.2;
            overlaps.Look(roads,1550.,2870.,-660.,480.);
        }
        need(overlaps.count==0 && roads.MinimumGap()>-.01,"the same at any frame rate",dt,overlaps.count);
    }
    std::printf("PASS  traffic: the same at 144 frames a second, at 20 and with hiccups\n");
}

// A new road is one line through its middle: it joins the network by itself.
static void joined() {
    RoadNetwork plain,roads;
    plain.Build();
    RoadPlan plan;
    for(int k=0;k<=40;k++) plan.line.push_back({-1200.-500.*k/40.,Avenue-720.-60.*std::sin(k*.15),Ground});
    plan.line.insert(plan.line.begin(),{-1200.,Avenue,Ground});
    plan.gap=60.;
    roads.AddRoad(plan);
    roads.Build();
    need(roads.Roads()==plain.Roads()+1,"one road more",roads.Roads(),plain.Roads());
    need(roads.Junctions()>plain.Junctions(),"with a junction where it begins",roads.Junctions(),plain.Junctions());
    std::set<int> came,left;
    std::vector<char> on(roads.Cars().size(),0);
    for(int i=0;i<int(on.size());i++) on[size_t(i)]=roads.Where(i).road==0;
    for(int k=0;k<20*240;k++) {
        roads.Step(.05,{-1100.,-300.,3.},true,false);
        for(int i=0;i<int(on.size());i++) {
            const bool now=roads.Where(i).road==0;
            if(now && !on[size_t(i)]) came.insert(i);
            if(!now && on[size_t(i)]) left.insert(i);
            on[size_t(i)]=now;
        }
    }
    need(came.size()>5 && left.size()>5,"cars turn into it and come out again",double(came.size()),double(left.size()));
    std::printf("PASS  traffic: a new road joins in, %zu cars turned into it\n",came.size());
}

// The roads over the hills are drawn level across, at the height of their middle. Nobody drives inside
// the asphalt on the low side of a slope, or above both the road and the ground.
static void asphalt() {
    RoadNetwork roads;
    roads.Build();
    struct Hill { const char* name; double x0,x1,wide; std::function<Waypoint(double)> at; };
    const Hill hills[]={{"the pass",860.,RoadLength(RoadOf("pas"))-860.,3.6,[](double s) { return RoadAt(RoadOf("pas"),s); }},
                        {"the hill road",40.,RoadLength(RoadOf("heuvel"))-40.,2.9,[](double s) { return RoadAt(RoadOf("heuvel"),s); }}};
    for(const Hill& hill:hills) {
        std::vector<Waypoint> line;
        for(double x=hill.x0;x<=hill.x1;x+=1.) line.push_back(hill.at(x));
        double low=1e9,high=-1e9; Pose at{};
        int seen=0;
        RoadNetwork still=roads;
        for(int k=0;k<120;k++) {
            for(int j=0;j<30;j++) still.Step(.1,{0.,-1800.,400.},false,false);
            for(int i=0;i<int(still.Cars().size());i++) {
                const Driver& c=still.Cars()[size_t(i)];
                double away=0.,road=0.;
                if(still.Where(i).junction>=0 || !Beside(line,false,c.p.x,c.p.y,hill.wide,away,road) || away<1.5 || std::abs(c.p.z-road)>4.) continue;
                // Where another road comes in, a car may already be on the asphalt of that one.
                double near=0.,z=0.,along=0.; int which=0; if(RoadNear(c.p.x,c.p.y,away,near,z,which,along) && near<away-.05) continue;
                ++seen;
                low=std::min(low,c.p.z-road);
                if(const double over=c.p.z-std::max(road,Surface(c.p.x,c.p.y));over>high) { high=over; at=c.p; }
            }
        }
        need(seen>200,"cars on the hills",seen);
        need(low>-.02,hill.name,low);
        need(high<.28,hill.name,high); if(high>=.28)       // .23 to .26, on the piece of six metres up in ten that was there before the new land; which cars come by is chance
            std::printf("  at %.1f %.1f, height %.2f, ground %.2f\n",at.x,at.y,at.z,Surface(at.x,at.y));
        std::printf("PASS  traffic: on %s the wheels are %.2f to %.2f m above the ground the asphalt lies on\n",hill.name,low,high);
    }
}

// Which cars get a model, and which one. He turns round on the spot, and he drives through a city.
static void models() {
    for(const bool drives:{false,true}) {
        RoadNetwork roads;
        roads.Build();
        TrafficView view;
        const auto& cars=roads.Cars();
        Pose eye{drives?1610.:2210.,drives?-86.8:-40.,3.,0.};
        eye.speed=drives?20.:0.;
        std::vector<int> slot(cars.size(),-1),now(cars.size());
        int changed=0,shown=0;
        double nearest=1e9;
        for(int k=0;k<375;k++) {
            for(int j=0;j<5;j++) roads.Step(.032,eye,!drives,false);
            if(drives) eye.x+=.16*eye.speed; else eye.yaw=Wrap(eye.yaw+.16);
            view.Focus(cars,eye);
            std::fill(now.begin(),now.end(),-1);
            for(size_t i=0;i<view.Slots().size();i++) {
                const VehicleSlot& s=view.Slots()[i];
                if(s.driver<0) continue;
                need(now[size_t(s.driver)]<0,"a car has one model",s.driver);
                need(cars[size_t(s.driver)].type==s.type,"of the right kind",s.driver);
                now[size_t(s.driver)]=int(i); ++shown;
            }
            for(size_t i=0;i<cars.size();i++) {
                if(now[i]<0) nearest=std::min(nearest,Distance(cars[i].p,eye));
                need(k==0 || now[i]<0 || slot[i]<0 || now[i]==slot[i],"and keeps it",double(i));
                changed+=k>0 && now[i]>=0 && slot[i]<0;
            }
            slot=now;
        }
        need(nearest>(drives?165.:240.),"nobody close by is left out",nearest);
        need(shown/375>240,"every model is used in a full city",shown/375.);
        need(changed<(drives?650:330),"and few cars come and go",changed);
        std::printf("PASS  traffic: %s a city in a minute, %d cars get a model, none is missing within %.0f m\n",drives?"driving through":"turning round in",changed,nearest);
    }
}

// He jumps over the map to a place where somebody drives, with his own car beside him: nobody stands in it, and nobody runs into it.
static void arriving() {
    RoadNetwork roads;
    roads.Build();
    Pose far{-2070.,-40.,3.,0.};
    for(int k=0;k<1200;k++) roads.Step(1./60.,far,true,false);
    int jumps=0,taken=0;
    for(size_t i=0;i<roads.Cars().size();i+=29) {
        const Driver& d=roads.Cars()[i];
        if(d.loose || d.p.x>8000. || Distance(d.p,far)<200.) continue;
        // His car just where this one drives, or a few metres before it.
        Pose own=d.p; const double ahead=jumps%3*4.; own.x+=std::cos(own.yaw)*ahead+.5*std::sin(own.yaw); own.y+=std::sin(own.yaw)*ahead-.5*std::cos(own.yaw); own.speed=0.;
        Pose him=own; him.x-=std::sin(own.yaw)*2.6; him.y+=std::cos(own.yaw)*2.6;
        for(int k=0;k<90;k++) {
            roads.hazards.assign(1,own); roads.Step(1./60.,him,true,false);
            if(k<3) continue;
            for(const Driver& c:roads.Cars()) if(!c.loose && Over(Of(c),{own.x,own.y,own.z,own.yaw,2.2,.95})) { ++taken; std::printf("  %zu at %.1f, %.1f after %d\n",i,c.p.x,c.p.y,k); break; }
        }
        far=him; ++jumps;
        roads.hazards.clear();
        for(int k=0;k<240;k++) roads.Step(1./60.,far,true,false);
    }
    need(jumps>20,"he jumps often enough",jumps);
    need(taken==0,"nobody stands in his car when he arrives",taken);
    std::printf("PASS  traffic: %d jumps into the middle of it, nobody in his car\n",jumps);
}

// The streets of a city are closed for a race: nobody drives there, who wants to go in waits at the gate, and nobody forgets to come back.
static void closed(int town) {
    const wijk::Plan& plan=wijk::Of(town);
    RoadNetwork roads;
    roads.Build();
    const auto within=[&](const Driver& c) { return !c.loose && Downtown(c.p) && wijk::TownAt(c.p.x,c.p.y)==town && wijk::Nearest(plan,c.p.x,c.p.y,9.,false,false).away<9.; };      // between the gates
    const auto count=[&] { int n=0; for(const Driver& c:roads.Cars()) n+=within(c); return n; };
    const Waypoint start=wijk::RaceStart(town).line;
    Pose him{start.x,start.y,Ground+start.z,0.,0.,0.,30.};
    for(int k=0;k<600;k++) roads.Step(1./60.,him,false,false);
    const int before=count();
    roads.Close(town);
    roads.Step(1./60.,him,false,false);
    const int at=count();
    int most=0,hits=0;
    for(int k=0;k<60*150;k++) {
        him.x=start.x+40.*std::cos(k*.004); him.y=start.y+40.*std::sin(k*.004);
        roads.Step(1./60.,him,false,false);
        if(k>60*20) most=std::max(most,count());
        if(k%30==0) for(size_t i=0;i<roads.Cars().size();i++) { const Driver& c=roads.Cars()[i]; if(c.loose || Distance(c.p,him)>1500.) continue;
            for(size_t j=i+1;j<roads.Cars().size();j++) if(const Driver& d=roads.Cars()[j]; !d.loose && std::abs(d.p.x-c.p.x)<14. && std::abs(d.p.y-c.p.y)<14.) hits+=Over(Of(c),Of(d)); }
    }
    roads.Close(-1);
    double nearest=1.e9; std::vector<char> back(roads.Cars().size(),0);
    for(size_t i=0;i<back.size();i++) back[i]=!roads.Cars()[i].loose;
    int again=0;
    for(int k=0;k<60*60;k++) {
        roads.Step(1./60.,him,false,false);
        for(size_t i=0;i<back.size();i++) if(!back[i] && !roads.Cars()[i].loose) { back[i]=1; again++; nearest=std::min(nearest,Distance(roads.Cars()[i].p,him)); }
    }
    int lost=0; for(const Driver& c:roads.Cars()) lost+=c.loose;
    std::printf("  %s closed: %d cars before, %d a step later, at most %d in it, %d overlaps outside; afterwards %d came back, the nearest %.0f m from him, %d not yet, %d in the city\n",plan.name,before,at,most,hits,again,nearest,lost,count());
    need(before>200 && at==0 && most<=2,"a closed city is empty",at,most);
    need(hits==0,"and at its gates nobody drives into another",hits);
    need(nearest>200. && lost<8,"afterwards they come back out of his sight",nearest,lost);
    std::printf("PASS  traffic: %s empty for a race and full again\n",plan.name);
}

int main() {
    closed(wijk::OldTown); closed(wijk::NewTown);
    arriving();
    // As many to a kilometre of street as in the game before this one, or nearly: 28.
    for(int town:{wijk::OldTown,wijk::NewTown}) { const wijk::Plan& p=wijk::Of(town); const Waypoint eye=wijk::RaceStart(town).line; ordinary(p.name,p.x0,p.x1,p.y0,p.y1,{eye.x,eye.y,Ground+eye.z},town==wijk::OldTown?200:400); }
    ordinary("the boulevard over the bridge",880.,1570.,-104.,-76.,{1200.,-130.,3.},12,0);
    ordinary("the valley road",-1285.,865.,-175.,-60.,{-200.,-100.,8.},14,12);
    ordinary("the ring round the airfield",-320.,1380.,-1310.,-930.,{522.,-1200.,3.},10,4);
    everywhere();
    standing("he parks on the boulevard",{1200.,-86.8,3.,0.},false,7);
    standing("he parks across two lanes",{1200.,-84.6,3.,1.2},false,7);
    standing("he parks just before the city",{1545.,-86.8,3.,0.},false,7);
    { double yaw=0.; const CountryRoad& dal=RoadOf("dal"); const Waypoint p=RoadAt(dal,.42*RoadLength(dal),&yaw); standing("he parks in a bend of the valley road",{p.x-2.9*std::sin(yaw),p.y+2.9*std::cos(yaw),p.z,yaw},false,2,yaw); }
    standing("he stands on the boulevard",{1200.,-86.8,3.,0.},true,7);
    {
        const Pose lane=On("Hoogstraat",.5,2.8),heart=On("Hoogstraat",.5,0.,.8,true);
        standing("he parks in a street",lane,false,2,lane.yaw);
        standing("he stands in a street",lane,true,2,lane.yaw);
        standing("he parks in the middle of a crossing",heart,false,2,heart.yaw-.8);
    }
    {
        const Pose bend=On("Zigzag",.5,2.8),ring=On("Kustweg",.45,2.9);
        standing("he parks in a bend of the winding street",bend,false,2,bend.yaw);
        standing("he parks on the coast road",ring,false,3,ring.yaw);
    }

    standing("he parks on a T junction",{Corner.x,Corner.y,Corner.z,2.15},false,2,-1.);
    standing("he parks where the road to the airfield begins",{620.,-108.,3.,.5},false,2,-1.);
    standing("he stands in the middle of a crossing",{Heart.x,Heart.y,Heart.z,0.},true,2,-1.);
    horns();
    back();
    asphalt();
    models();
    frames();
    joined();
    RoadNetwork roads;
    roads.Build();
    const auto start=std::chrono::steady_clock::now();
    for(int k=0;k<600;k++) roads.Step(1./60.,{Heart.x,Heart.y,Heart.z},false,false);
    const double cost=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/600.;
    std::printf("PASS  traffic: %zu cars, %.0f microseconds a step\n",roads.Cars().size(),cost);
    return bad?1:0;
}
