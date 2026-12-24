// The people who live in the towns (IslandBurgers): do they stay out of walls, water and traffic, does nobody jump or vanish before his
// eyes, and is there life wherever he comes? With everything solid of the real game round them (Tests/World.txt), without the engine.
//   Burgers [seconds]        BURGERS_WORLD=file another plan      BURGERS_MAP=file.csv writes every way, to draw it
#include "IslandBurgers.h"
#include "IslandCityFloor.h"
#include "IslandCityPlaces.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>

#ifdef _WIN32
extern "C" __declspec(dllimport) void* __stdcall GetCurrentThread(); extern "C" __declspec(dllimport) int __stdcall QueryThreadCycleTime(void*,unsigned long long*); extern "C" __declspec(dllimport) int __stdcall GetThreadTimes(void*,unsigned long long*,unsigned long long*,unsigned long long*,unsigned long long*);
#endif
// Seconds of the processor this thread has had. (std::clock is the clock on the wall with Windows: on a busy PC everything was too slow.)
static double Own()
{
#ifdef _WIN32
    // The cycles are exact but do not say how long one is; the times say that, in steps of 16 ms: so one is measured with the other, over all there has been.
    unsigned long long c=0,made=0,left=0,kernel=0,user=0; QueryThreadCycleTime(GetCurrentThread(),&c); GetThreadTimes(GetCurrentThread(),&made,&left,&kernel,&user);
    static double rate=0.; if(rate==0. && kernel+user>10000000ull) rate=double(kernel+user)*1e-7/double(c); return rate>0.?double(c)*rate:double(kernel+user)*1e-7;
#else
    return double(std::clock())/CLOCKS_PER_SEC;
#endif
}

using namespace island;
constexpr double Pi=3.14159265358979323846;
using B=Burgers;
static int bad=0;
static void need(bool ok,const char* what,double a=0.,double b=0.,double c=0.) { if(!ok && ++bad<60) std::printf("FAIL people: %s  (%.2f, %.2f, %.2f)\n",what,a,b,c); }

// How deep in the road: along the kerb round a parked car is allowed.
static double Deep(double x,double y) { const wijk::Plan& m=wijk::Of(wijk::TownAt(x,y)); const wijk::Near n=wijk::Nearest(m,x,y,12.,false,false); if(n.street<0) return 9.; const double d=m.streets[size_t(n.street)].half-n.away; return d>0.?d:9.; }
static B::World Everything()
{
    B::World w; const char* file=std::getenv("BURGERS_WORLD"); std::ifstream in(file?file:"Tests/World.txt"); std::string line;
    double near=1e9; int table=0; (void)near;
    while(std::getline(in,line)) {
        std::istringstream s(line); char sort=0; s>>sort;
        if(sort=='W') { Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; w.walls.push_back(b); }
        else if(sort=='F') {
            int kind=0; double x,y,z; s>>kind>>x>>y>>z;
            if(!wijk::Planned(x,y)) continue;
            if(Brittle(kind)==Brittle::Parasol) for(int t:{-1,1}) { for(int k=0;k<4;k++) { static const double at[]={.2,Pi*.5+.3,Pi-.1,Pi*1.5+.2}; const double a=at[k]; w.spots.push_back({B::Sort::Chair,x+t*1.6+.74*std::cos(a),y+.74*std::sin(a),z,a+Pi,k,1.,table}); } table++; }
            else if(Brittle(kind)==Brittle::Bench) w.spots.push_back({B::Sort::Bench,x,y,z,0.,0,1.,-1});
            else if(Brittle(kind)==Brittle::Stall) w.spots.push_back({B::Sort::Stall,x+1.55,y,z,Pi,0,1.,-1});
        }
    }
    // The fronts, as the builder puts them down.
    for(int town=0;town<wijk::Towns();town++) { int n=0; for(const wijk::Lot& l:wijk::Lots(town)) if(l.kind==wijk::Build::Row) {
        const double z=Ground+l.z+wijk::WalkTop+.15; n++;
        w.spots.push_back({l.home?B::Sort::Home:B::Sort::Shop,l.x,l.y,z,l.yaw,l.home?17+n%4:1+n%16,l.front/7.8,-1});
        if(!l.home) w.spots.push_back({B::Sort::Window,l.x+std::cos(l.yaw)*1.05-std::sin(l.yaw)*2.,l.y+std::sin(l.yaw)*1.05+std::cos(l.yaw)*2.,z,l.yaw+Pi,0,1.,-1});
    } }
    // Every other house has a front door as well (in the game they come from the buildings themselves).
    for(int town=0;town<wijk::Towns();town++) for(const wijk::Lot& l:wijk::Lots(town)) if(l.kind==wijk::Build::Free || l.kind==wijk::Build::Tower) w.spots.push_back({B::Sort::Home,l.x,l.y,Ground+l.z+wijk::WalkTop,l.yaw,0,1.,-1});
    return w;
}

int main(int argc,char** argv)
{
    const double seconds=argc>1?std::atof(argv[1]):60.;
    B::World world=Everything(); world.draw=std::getenv("BURGERS_WEB")!=nullptr; world.stroll=!std::getenv("BURGERS_STIL");
    if(world.walls.empty()) { std::printf("no Tests/World.txt\n"); return 1; }
    B people; people.Take(B::Make(world)); B::Plan& p=*people.plan;
    std::printf("%zu walls, %zu places: %d joints, %d links, %d places out of reach; %zu groups, %zu people, %zu metres of track points in %.1f s\n",world.walls.size(),p.spots.size(),p.nodes,p.links,p.lost,p.groups.size(),p.all.size(),p.tracks.size(),p.seconds);
    if(world.draw) { std::ofstream m(std::getenv("BURGERS_WEB")); for(const auto& l:p.web) m<<l.x0<<' '<<l.y0<<' '<<l.x1<<' '<<l.y1<<' '<<l.part<<' '<<l.zebra<<'\n'; for(const auto& z:p.spots) m<<"S "<<z.x<<' '<<z.y<<' '<<int(z.sort)<<' '<<z.yaw<<'\n'; if(argc>2) return 0; }
    std::printf("  pavements %.2f, ties %.2f, places %.2f, days %.2f s\n",p.took[0],p.took[1],p.took[2],p.took[3]);
    std::map<int,int> per,out; double walks=0.,stays=0.,in=0.; std::map<int,int> does;
    for(const B::Group& g:p.groups) { per[g.town]+=g.count; for(int k=0;k<g.many;k++) { const B::Leg& l=p.legs[size_t(g.legs+k)]; (l.does==B::Does::Walk?walks:l.does==B::Does::In?in:stays)+=l.to-l.from; does[int(l.does)]++; } }
    for(auto& t:per) std::printf("  %s %d",wijk::Of(t.first).name,t.second);
    std::printf("\n  of their day %.0f%% on the way, %.0f%% somewhere outside, %.0f%% indoors; places:",100.*walks/(walks+stays+in),100.*stays/(walks+stays+in),100.*in/(walks+stays+in));
    for(auto& d:does) std::printf(" %d:%d",d.first,d.second);
    std::printf("\n");
    if(const char* file=std::getenv("BURGERS_MAP")) { std::ofstream m(file); int n=0; for(const B::Group& g:p.groups) for(int k=0;k<g.many;k++) { const B::Leg& l=p.legs[size_t(g.legs+k)]; if(l.does!=B::Does::Walk) continue; n++; for(int i=l.first;i<=l.last;i++) { const auto& t=p.tracks[size_t(i)]; m<<n<<','<<t.x<<','<<t.y<<','<<t.z<<'\n'; } } }

    // ---- How busy is every street? People within 60 metres of every piece of road, over the hours of an afternoon.
    {
        std::map<std::pair<int,int>,double> cells; std::vector<std::array<double,2>> roads;
        for(int t=0;t<wijk::Towns();t++) { double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(const auto& s:p.spots) if(wijk::TownAt(s.x,s.y)==t) { x0=std::min(x0,s.x); x1=std::max(x1,s.x); y0=std::min(y0,s.y); y1=std::max(y1,s.y); }
            for(double x=x0;x<x1;x+=40.) for(double y=y0;y<y1;y+=40.) for(double u=0.;u<40.;u+=5.) { bool hit=false; for(double v=0.;v<40.;v+=5.) if(wijk::Planned(x+u,y+v) && wijk::Driven(x+u,y+v)) { roads.push_back({x+u,y+v}); hit=true; break; } if(hit) break; } }
        std::vector<double> many(roads.size(),0.); const int Hours=12;
        for(int h=0;h<Hours;h++) { B::See see; see.hour=15.; see.now=100.+h*B::Day/Hours; see.him.x=roads.empty()?0.:roads[0][0]; see.him.y=roads.empty()?0.:roads[0][1]; people.Step(0.,see);
            for(size_t r=0;r<roads.size();r++) for(const B::One& o:p.all) if(o.does!=B::Does::In && std::hypot(o.x-roads[r][0],o.y-roads[r][1])<60.) many[r]+=1./Hours; }
        std::vector<double> sorted=many; std::sort(sorted.begin(),sorted.end()); const auto at=[&](double q) { return sorted.empty()?0.:sorted[size_t(q*double(sorted.size()-1))]; };
        int thin=0; for(double m:many) thin+=m<6.; std::printf("streets: %zu pieces of 40 m; people within 60 m: 5%% %.1f, a quarter %.1f, half %.1f, three quarters %.1f, 95%% %.1f, most %.1f; %d with fewer than 6\n",roads.size(),at(.05),at(.25),at(.5),at(.75),at(.95),at(1.),thin);
        const struct { const char* name; double x,y; } views[]={{"havenkade",2132,520},{"kaapweg",2037,766},{"westkade",1892,398},{"parkweg",2209,163},{"waterplein",2190,455},{"havenplein",2420,640}};
        for(const auto& v:views) { double n=0.; for(int h=0;h<Hours;h++) { B::See see; see.hour=15.; see.now=100.+h*B::Day/Hours; people.Step(0.,see); for(const B::One& o:p.all) if(o.does!=B::Does::In && std::hypot(o.x-v.x,o.y-v.y)<60.) n+=1./Hours; } std::printf("  %s %.1f",v.name,n); } std::printf("\n");
        // The terraces: of every table with a parasol, how many have somebody at them in the afternoon?
        std::set<int> tables,taken; long chairs=0,sat=0; for(const auto& q:p.spots) if(q.sort==B::Sort::Chair) { chairs++; tables.insert(q.table); }
        for(int h=0;h<Hours;h++) { B::See see; see.hour=15.; see.now=100.+h*B::Day/Hours; people.Step(0.,see); for(const B::One& o:p.all) if(o.does==B::Does::Sit || o.does==B::Does::Chat) { double least=.9; int which=-1; for(const auto& q:p.spots) if(q.sort==B::Sort::Chair && std::abs(q.x-o.x)<.9) { const double d=std::hypot(q.x-o.x,q.y-o.y); if(d<least) { least=d; which=q.table; } } if(which>=0) { sat++; taken.insert(which*100+h); } } }
        std::printf("terraces: %zu tables with %ld chairs; %.0f people sit there, at %.0f tables\n",tables.size(),chairs,double(sat)/Hours,double(taken.size())/Hours);
        if(const char* file=std::getenv("BURGERS_DRUK")) { std::ofstream m(file); for(size_t r=0;r<roads.size();r++) m<<roads[r][0]<<' '<<roads[r][1]<<' '<<many[r]<<'\n'; }
        need(at(.05)>4. && at(.25)>7.,"streets without people",at(.05),at(.25));
        // And what he really sees of them: from the middle of the street, as high as the lens behind his car, along it both ways, up to 70 metres, and no house between.
        {
            constexpr double Box=25.; const auto key=[](double x,double y) { return (long(std::floor(x/Box))<<20)^(long(std::floor(y/Box))&0xfffff); };
            std::unordered_map<long,std::vector<const Block*>> solid; for(const Block& b:world.walls) if(b.top>Ground+1.5 && wijk::Planned(b.x,b.y)) { const double r=std::hypot(b.halfX,b.halfY); for(double x=std::floor((b.x-r)/Box)*Box;x<=b.x+r;x+=Box) for(double y=std::floor((b.y-r)/Box)*Box;y<=b.y+r;y+=Box) solid[key(x+1.,y+1.)].push_back(&b); }
            const auto clear=[&](double x0,double y0,double z0,double x1,double y1,double z1) {
                const double far=std::hypot(x1-x0,y1-y0); const int n=int(far/.7)+1;
                for(int k=1;k<n;k++) { const double u=double(k)/n,x=x0+(x1-x0)*u,y=y0+(y1-y0)*u,z=z0+(z1-z0)*u; const auto f=solid.find(key(x,y)); if(f==solid.end()) continue;
                    for(const Block* b:f->second) if(z<b->top && z>b->low) { const double dx=x-b->x,dy=y-b->y,q=dx*b->turn.c+dy*b->turn.s,w=dy*b->turn.c-dx*b->turn.s; if(std::abs(q)<b->halfX && std::abs(w)<b->halfY) return false; } }
                return true;
            };
            struct Look { int town,street; double x,y,z,yaw,n=0.,close=0.; }; std::vector<Look> looks;
            for(int t=0;t<wijk::Towns();t++) { const auto& m=wijk::Of(t); if(m.kind!=wijk::Kind::New && m.kind!=wijk::Kind::Old) continue; for(size_t k=0;k<m.streets.size();k++) { const auto& r=m.streets[k]; if(r.way==wijk::Way::Walk || r.calm) continue; for(double q=20.;q<r.Length()-10.;q+=40.) { const auto w=r.At(q); for(double turn:{0.,Pi}) looks.push_back({t,int(k),w.x,w.y,Ground+w.z,r.Yaw(q)+turn}); } } }
            constexpr int Moments=8; double most=0.; double wx=0.,wy=0.; int kinds[7]={};
            for(int h=0;h<Moments;h++) { B::See see; see.hour=h%2?12.:15.; see.now=70.+h*B::Day/Moments; people.Step(0.,see);
                std::unordered_map<long,std::vector<const B::One*>> who; for(const B::One& o:p.all) if(o.does!=B::Does::In) who[key(o.x,o.y)].push_back(&o);
                for(Look& l:looks) { const double c=std::cos(l.yaw),n=std::sin(l.yaw),ex=l.x-c*6.,ey=l.y-n*6.;
                    for(double x=l.x-75.;x<=l.x+75.;x+=Box) for(double y=l.y-75.;y<=l.y+75.;y+=Box) if(const auto f=who.find(key(x,y));f!=who.end()) for(const B::One* o:f->second) { const double dx=o->x-l.x,dy=o->y-l.y,a=dx*c+dy*n,b=std::abs(dy*c-dx*n); if(a>5. && a<70. && b<a*1.15 && clear(ex,ey,l.z+3.,o->x,o->y,o->z+1.2)) { l.n+=1./Moments; l.close+=a<40.?1./Moments:0.; } } }
                if(h<4) for(size_t r=0;r<roads.size();r+=3) { double n=0.; for(const B::One& o:p.all) n+=o.does!=B::Does::In && std::max(std::abs(o.x-roads[r][0]),std::abs(o.y-roads[r][1]))<170.; if(n>most) { most=n; wx=roads[r][0]; wy=roads[r][1]; std::fill(kinds,kinds+7,0); for(const B::One& o:p.all) if(o.does!=B::Does::In && std::max(std::abs(o.x-wx),std::abs(o.y-wy))<170.) { const auto kin=p.groups[size_t(o.group)].kin; kinds[kin==B::Kin::Old?3:kin==B::Kin::Jogger?4:kin==B::Kin::Pram?5:int(o.who)]++; kinds[6]+=kin==B::Kin::Dog && o.nth==0; } } } }
            const char* ways[]={"boulevards","avenues","streets"}; for(int w=0;w<3;w++) { std::vector<double> n; int none=0; double close=0.; for(const Look& l:looks) if(int(wijk::Of(l.town).streets[size_t(l.street)].way)==w) { n.push_back(l.n); close+=l.close; none+=l.n<1.5; } if(n.empty()) continue; std::sort(n.begin(),n.end()); const auto q=[&](double u) { return n[size_t(u*double(n.size()-1))]; }; std::printf("seen from the car, %s: %zu looks; 5%% %.1f, a quarter %.1f, half %.1f, three quarters %.1f, 95%% %.1f people; %d looks with fewer than 1.5; within 40 m %.1f\n",ways[w],n.size(),q(.05),q(.25),q(.5),q(.75),q(.95),none,close/double(n.size())); }
            std::printf("figures needed at one moment: at most %.0f (at %.0f, %.0f): men %d, women %d, children %d, old %d, joggers %d, prams %d, dogs %d\n",most,wx,wy,kinds[0],kinds[1],kinds[2],kinds[3],kinds[4],kinds[5],kinds[6]);
            if(const char* file=std::getenv("BURGERS_ZICHT")) { std::ofstream m(file); for(const Look& l:looks) m<<l.x<<' '<<l.y<<' '<<l.yaw<<' '<<l.n<<' '<<int(wijk::Of(l.town).streets[size_t(l.street)].way)<<' '<<l.street<<'\n'; for(const B::One& o:p.all) if(o.does!=B::Does::In) m<<"P "<<o.x<<' '<<o.y<<' '<<int(o.does)<<'\n'; }
        }
        if(std::getenv("BURGERS_KORT")) return 0;
    }

    // ---- Every way: not through a wall, not over the asphalt except where the zebras are, no jump in height.
    Game* g=new Game; g->walls=world.walls;
    struct Wall { long n=0; double x=0.,y=0.,z=0.; }; std::map<std::pair<int,int>,Wall> inside;
    long steps=0,walled=0,driven=0; double jump=0.; double wx=0.,wy=0.;
    for(const B::Group& one:p.groups) for(int k=0;k<one.many;k+=1) {
        const B::Leg& l=p.legs[size_t(one.legs+k)]; if(l.does!=B::Does::Walk) continue;
        for(int i=l.first;i<l.last;i++) {
            const auto &a=p.tracks[size_t(i)],&b=p.tracks[size_t(i+1)]; const double far=b.run-a.run;
            if(std::abs(b.z-a.z)>.62+far*.75) { if(std::abs(b.z-a.z)>jump) { jump=std::abs(b.z-a.z); wx=a.x; wy=a.y; } }
            if(i<l.first+4 || i>l.last-4) continue;                // the door, the chair
            for(double s=0.;s<far;s+=.5) {
                const double x=a.x+(b.x-a.x)*s/far,y=a.y+(b.y-a.y)*s/far,z=a.z+(b.z-a.z)*s/far; steps++;
                if(g->Obstructed(x,y,z+.45,.18,1.)) { walled++; const std::pair<int,int> key{int(std::floor(x/4.)),int(std::floor(y/4.))}; auto& w=inside[key]; if(!w.n++) { w.x=x; w.y=y; w.z=z; } }
                if(wijk::Driven(x,y) && Deep(x,y)>1.8) { bool zebra=false; for(int v=0;v<l.overs;v++) { const auto& o=p.crossings[size_t(l.over+v)]; zebra|=a.run+s>o.from-.4 && a.run+s<o.to+.4; } if(!zebra) { driven++; if(driven<6) std::printf("  asphalt at %.1f %.1f\n",x,y); } }
            }
        }
    }
    { std::vector<Wall> most; for(const auto& w:inside) most.push_back(w.second); std::sort(most.begin(),most.end(),[](const Wall& u,const Wall& v) { return u.n>v.n; }); std::printf("in a wall at %zu places:",most.size()); for(size_t i=0;i<most.size() && i<24;i++) std::printf("  %ld at (%.1f, %.1f, %.1f)",most[i].n,most[i].x,most[i].y,most[i].z); std::printf("\n"); }
    std::printf("ways: %ld places looked at, %.3f%% in a wall, %.3f%% on the asphalt, highest step %.2f m (%.1f, %.1f)\n",steps,100.*walled/std::max(1l,steps),100.*driven/std::max(1l,steps),jump,wx,wy);
    need(walled<steps/500,"through a wall",double(walled)); need(driven<steps/500,"on the asphalt",double(driven)); need(jump<1.2,"a step too high",jump,wx,wy);

    // ---- And a few minutes of life round him, in several places.
    struct Where { const char* name; double x,y,z,hour,rain; bool walks; double least; };      // least: so many within 60 metres, on an average; the little square on the hill is a quiet one
    const auto at=[](const char* n) { const auto* s=wijk::Find(n); return s?*s:wijk::Steden[0]; };
    const auto m1=at("oud/Markt"),m2=at("nieuw/Kaapplein"),m3=at("oud/Burchtplein"),m4=at("piano/nieuw");
    const Where places[]={{"market of the old town",m1.x,m1.y,m1.z,11.,0.,true,25.},{"the cape of the new city",m2.x,m2.y,m2.z,15.,0.,true,14.},{"a street of the new city",m4.x,m4.y,m4.z,16.,0.,true,28.},{"old town, evening",m1.x,m1.y,m1.z,20.6,0.,false,7.},{"old town, rain",m1.x,m1.y,m1.z,12.,.8,false,16.},{"on the hill",m3.x,m3.y,m3.z,10.,0.,true,8.}};
    for(const Where& w:places) {
        if(std::getenv("BURGERS_VRIEND")) break;
        B::See see; see.hour=w.hour; see.him.x=w.x; see.him.y=w.y; see.him.z=w.z; see.now=100.;
        for(auto& one:p.groups) one.near=false;
        people.Step(0.,see); for(int k=0;k<30;k++) { see.now+=1./30.; people.Step(1./30.,see); }
        struct Old { double x,y,z; bool seen; B::Does does; }; std::vector<Old> old(p.all.size()); for(size_t i=0;i<p.all.size();i++) old[i]={p.all[i].x,p.all[i].y,p.all[i].z,p.all[i].seen,p.all[i].does};
        double close=0.,wide=0.,worst=0.,cost=0.,most=0.; long frames=0,leaps=0,gone=0,touch=0,doors=0,zebras=0; std::map<int,double> doing;
        struct Pair { const B::One *a,*b; double x,y; B::Does da,db; }; std::map<std::pair<int,int>,std::vector<Pair>> pairs;
        for(double t=0.;t<seconds;t+=1./30.,frames++) {
            see.now+=1./30.; if(w.walks) { see.him.x=w.x+18.*std::cos(t*.07); see.him.y=w.y+18.*std::sin(t*.07); }
            const double a=Own(); people.Step(1./30.,see); const double ms=(Own()-a)*1e3;      // its own time on the processor, not that of whatever else runs
            cost+=ms; most=std::max(most,ms);
            doors+=long(people.leaves.size()); zebras+=long(people.walked.size());
            std::vector<const B::One*> here;
            for(size_t i=0;i<p.all.size();i++) {
                const B::One& o=p.all[i]; const double d=std::hypot(o.x-see.him.x,o.y-see.him.y);
                if(o.seen && d<60.) { close++; doing[int(o.does)]++; here.push_back(&o); } if(o.seen && d<150.) wide++;
                if(o.seen && old[i].seen && d<150.) { const double v=std::hypot(o.x-old[i].x,o.y-old[i].y)*30.; if(v>5.2) { leaps++; if(leaps<4) { const B::Group& q=p.groups[size_t(o.group)]; const B::Leg& l=p.legs[size_t(q.legs+q.leg)]; std::printf("  leap %.1f m/s kin %d nth %d/%d does %d was %d leg %d at %.2f of %.2f..%.2f length %.1f side %.2f rate %.2f from %.2f %.2f to %.2f %.2f held %d\n",v,int(q.kin),o.nth,q.count,int(o.does),int(old[i].does),q.leg,q.at,l.from,l.to,l.length,o.side,q.rate,old[i].x,old[i].y,o.x,o.y,int(o.held)); } if(v>worst) { worst=v; wx=o.x; wy=o.y; } } if(std::abs(o.z-old[i].z)*30.>4.) leaps++; }
                if(o.seen!=old[i].seen && d<120.) { double door=1e9; for(const auto& f:people.leaves) door=std::min(door,std::hypot(p.spots[size_t(f.spot)].x-o.x,p.spots[size_t(f.spot)].y-o.y)); if(door>1.6) { gone++; if(gone<4) std::printf("  gone at %.1f %.1f, door %.1f, does %d\n",o.x,o.y,door,int(o.does)); } }
                old[i]={o.x,o.y,o.z,o.seen,o.does};
            }
            for(size_t a1=0;a1<here.size();a1++) for(size_t b1=a1+1;b1<here.size();b1++) if(here[a1]->group!=here[b1]->group) { if(std::hypot(here[a1]->x-here[b1]->x,here[a1]->y-here[b1]->y)<.38 && std::abs(here[a1]->z-here[b1]->z)<1.) { touch++; pairs[{here[a1]->group,here[b1]->group}].push_back({here[a1],here[b1],here[a1]->x,here[a1]->y,here[a1]->does,here[b1]->does}); } }
        }
        std::printf("%-26s %5.1f people within 60 m, %5.1f within 150 m; %.1f doors open, %.1f zebras; leaps %ld (worst %.1f m/s at %.1f %.1f), vanished %ld, in each other %.2f people; %.3f ms, at most %.2f; does",w.name,close/frames,wide/frames,double(doors)/frames,double(zebras)/frames,leaps,worst,wx,wy,gone,2.*double(touch)/frames,cost/frames,most);
        for(auto& d:doing) std::printf(" %d:%.1f",d.first,d.second/frames);
        std::printf("\n");
        // Who they are: the five couples that stand in each other longest.
        { std::vector<const std::pair<const std::pair<int,int>,std::vector<Pair>>*> long1; for(const auto& q:pairs) long1.push_back(&q); std::sort(long1.begin(),long1.end(),[](auto* a,auto* b) { return a->second.size()>b->second.size(); });
          for(size_t k=0;k<long1.size() && k<5;k++) { const auto& q=long1[k]->second; const Pair& m=q[q.size()/2]; std::printf("    %.1f s at %.1f %.1f: does %d and %d, kin %d and %d, groups of %d and %d\n",double(q.size())/30.,m.x,m.y,int(m.da),int(m.db),int(p.groups[size_t(m.a->group)].kin),int(p.groups[size_t(m.b->group)].kin),p.groups[size_t(m.a->group)].count,p.groups[size_t(m.b->group)].count); } }
        need(leaps<=frames/300,"leaps",double(leaps),wx,wy); need(gone==0,"vanished before his eyes",double(gone)); need(2.*double(touch)/frames<.6,"walk through each other",2.*double(touch)/frames);
        need(cost/frames<.35,"too slow",cost/frames);
        need(close/frames>w.least,"an empty street",close/frames);
    }
    // One plan can be lucky. A few walls less, and all the days come out differently: nobody walks in somebody else then either.
    for(unsigned turn=1;turn<=3;turn++) {
        B::World less=world; less.draw=false; unsigned dice=turn*7919u+3u; less.walls.erase(std::remove_if(less.walls.begin(),less.walls.end(),[&](const Block&) { dice=dice*1664525u+1013904223u; return (dice>>8)%2000u==0u; }),less.walls.end());
        B others; others.Take(B::Make(less)); B::Plan& q=*others.plan;
        for(const Where& w:places) if(w.walks) {
            B::See see; see.hour=w.hour; see.him.x=w.x; see.him.y=w.y; see.him.z=w.z; see.now=100.+turn*217.; others.Step(0.,see); for(int k=0;k<30;k++) { see.now+=1./30.; others.Step(1./30.,see); }
            long frames=0,touch=0,longest=0; double px=0.,py=0.; int pa=0,pb=0; std::map<std::pair<int,int>,long> pairs;
            for(double t=0.;t<seconds;t+=1./30.,frames++) {
                see.now+=1./30.; see.him.x=w.x+18.*std::cos(t*.07); see.him.y=w.y+18.*std::sin(t*.07); others.Step(1./30.,see);
                std::vector<const B::One*> here; for(const B::One& o:q.all) if(o.seen && std::hypot(o.x-see.him.x,o.y-see.him.y)<60.) here.push_back(&o);
                for(size_t a=0;a<here.size();a++) for(size_t b=a+1;b<here.size();b++) if(here[a]->group!=here[b]->group && std::hypot(here[a]->x-here[b]->x,here[a]->y-here[b]->y)<.38 && std::abs(here[a]->z-here[b]->z)<1.) { touch++; const long n=++pairs[{here[a]->group,here[b]->group}]; if(n>longest) { longest=n; px=here[a]->x; py=here[a]->y; pa=int(here[a]->does); pb=int(here[b]->does); } }
            }
            std::printf("  other days %u, %s: in each other %.2f people, longest %.1f s at %.1f %.1f, does %d and %d\n",turn,w.name,2.*double(touch)/frames,double(longest)/30.,px,py,pa,pb);
            need(2.*double(touch)/frames<.6,"walk through each other on other days",2.*double(touch)/frames,w.x,w.y); need(longest<120,"two in each other for seconds",double(longest)/30.,w.x,w.y);
        }
        for(auto& one:q.groups) one.near=false;
    }
    // ---- A friend comes in and the clock is put right: nobody close by jumps, and after four minutes both games have the same people round them.
    {
        B other; other.Take(B::Make(world)); B::See one,two; one.hour=two.hour=11.; one.him.x=two.him.x=m1.x; one.him.y=two.him.y=m1.y; one.him.z=two.him.z=m1.z; one.now=100.; two.now=437.;
        people.Step(0.,one); other.Step(0.,two); for(int k=0;k<300;k++) { one.now+=1./30.; two.now+=1./30.; people.Step(1./30.,one); other.Step(1./30.,two); }
        const auto& a1=people.plan->all; const auto& b1=other.plan->all; std::vector<B::One> was=a1; one.now=two.now; people.Step(1./30.,one); two.now+=1./30.; other.Step(1./30.,two);
        int leapt=0; for(size_t i=0;i<a1.size();i++) if(was[i].seen && std::hypot(was[i].x-m1.x,was[i].y-m1.y)<40. && (was[i].x-m1.x>.3*std::hypot(was[i].x-m1.x,was[i].y-m1.y) || std::hypot(was[i].x-m1.x,was[i].y-m1.y)<14.) && (!a1[i].seen || std::hypot(a1[i].x-was[i].x,a1[i].y-was[i].y)>.3)) leapt++;
        for(int k=0;k<7200;k++) { one.now=two.now+=1./30.; one.look=k*.013; two.look=2.-k*.009; people.Step(1./30.,one); other.Step(1./30.,two); }
        int both=0,apart=0; for(size_t i=0;i<a1.size() && i<b1.size();i++) if((a1[i].seen && std::hypot(a1[i].x-m1.x,a1[i].y-m1.y)<60.) || (b1[i].seen && std::hypot(b1[i].x-m1.x,b1[i].y-m1.y)<60.)) { if(a1[i].seen==b1[i].seen && std::hypot(a1[i].x-b1[i].x,a1[i].y-b1[i].y)<4.) both++; else apart++; }
        std::printf("a friend comes in: %d jump, four minutes later %d the same for both and %d not\n",leapt,both,apart);
        need(leapt==0,"the clock makes them jump",leapt); need(apart<=both/4,"two games do not have the same people",apart,both);
    }
    std::printf(bad?"PEOPLE: %d faults\n":"PEOPLE OK\n",bad);
    return bad?1:0;
}
