// The same traffic in two games (IslandSamenVerkeer.h): two whole road networks, each with a past of its own, and between them a line that is late and
// loses things. Looked at as the two on the sofa do: is the car on the left the car on the right, does nothing ever jump while he looks at it, does
// nobody drive through anybody, and does everything go on by itself when the line goes silent.
#include "IslandSim.h"
#include "IslandCrash.h"
#include "IslandSamenRommel.h"
#include "IslandSamenVerkeer.h"
#include "IslandTraffic.h"
#include "IslandCityPlan.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <future>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>
using namespace island;
static constexpr double Whole=6.283185307179586;

static std::atomic<int> Bad{0};
static void Check(bool good,const char* what,double a=0.,double b=0.) { if(!good) { std::printf("FAILED: %s (%g, %g)\n",what,a,b); Bad++; } }

struct Side
{
    std::unique_ptr<Game> g=std::make_unique<Game>(); RoadNetwork r; Verkeer v; int me=0; Pose at,was; bool foot=true; double look=0.; int host=-1;
    std::vector<Pose> before; std::vector<char> lay; int jumps=0; double farthest=0.; std::set<std::pair<int,int>> over; int hits=0; bool tells=true;
    // As much of the world as he sees, for the judge: a little less than what the rules count as seen.
    bool Sees(const Pose& p) const { const double dx=p.x-at.x,dy=p.y-at.y,d=std::hypot(dx,dy); return d<300. && (d<18. || std::abs(std::remainder(std::atan2(dy,dx)-look,Whole))<.8); }
};
struct Letter { double due; int from; double at; std::string bytes; };
struct Two
{
    Side a,b; double now=100.,delay=.03,jitter=.02,loss=.02,dt=1./60.; std::vector<Letter> line; std::mt19937 dice{5}; double cost=0.; long steps=0; bool judge=false;
    double Part() { return std::uniform_real_distribution<double>(0.,1.)(dice); }
    Two(double past)
    {
        a.me=0; b.me=1;
        for(Side* s:{&a,&b}) { s->r.Build(); s->g->crash.roads=&s->r; }
        // Each has been somewhere else until now.
        for(int k=0;k<int(past*10.);k++) { a.r.Step(.1,{300.,-900.,14.},false,false); }
        for(int k=0;k<int(past*13.);k++) { b.r.Step(.1,{-2600.,1500.,14.},true,false); }
        a.g->time=past; b.g->time=past*1.7;
    }
    void Step()
    {
        now+=dt; ++steps;
        for(size_t i=0;i<line.size();) if(line[i].due<=now) { Side& to=line[i].from==a.me?b:a; to.g->words.Saw(Topic::Verkeer,line[i].from,line[i].at,line[i].bytes); line.erase(line.begin()+long(i)); } else ++i;
        for(Side* s:{&a,&b}) {
            Side& o=s==&a?b:a; Words& w=s->g->words; w.on=true; w.me=s->me; w.who=uint8_t(1u<<o.me); w.clock=now; w.Creeps(dt);
            s->g->time+=dt; s->g->active=s->foot?Foot:Rally; s->g->fleet[s->g->active]=s->at; s->g->company.host=s->host;
            Verkeer::Friend f; f.who=o.me; f.p=o.was; f.host=o.host; f.foot=o.foot; if(!o.foot) { f.halfL=2.4; f.halfW=1.; }
            const auto t0=std::chrono::steady_clock::now();
            s->v.Step(*s->g,s->r,{f},{s->at.x,s->at.y,s->at.z,s->look,.87},dt);
            cost+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
            s->r.Step(dt,s->at,s->foot,false);
            if(w.fresh>>int(Topic::Verkeer)&1u) { if(s->tells && Part()>=loss) line.push_back({now+delay+jitter*Part(),s->me,now,w.shows[size_t(Topic::Verkeer)]}); w.fresh=0; }
        }
        for(Side* s:{&a,&b}) { Judge(*s); s->was=s->at; }
    }
    // Whatever he looks at goes no further in one picture than its speed, and does not drive into another car.
    void Judge(Side& s)
    {
        const auto& cars=s.r.Cars(); const bool first=s.before.size()!=cars.size() || std::hypot(s.at.x-s.was.x,s.at.y-s.was.y)>30.;
        std::vector<int> near;
        for(int i=0;i<int(cars.size());i++) {
            const Pose& p=cars[size_t(i)].p;
            if(!first && judge && !cars[size_t(i)].loose && !s.lay[size_t(i)] && s.v.leapt<=0.) { const Pose& q=s.before[size_t(i)]; const double d=std::hypot(p.x-q.x,p.y-q.y)-std::max(std::abs(p.speed),std::abs(q.speed))*dt*1.15; if((s.Sees(p) || s.Sees(q)) && d>.22) { ++s.jumps; s.farthest=std::max(s.farthest,d); if(s.jumps<6) std::printf("  jump: game %d car %d, %.1f m at %.0f %.0f, he stands %.0f %.0f, guided %d\n",s.me,i,d,p.x,p.y,s.at.x,s.at.y,int(s.r.Guided(i))); } }
            if(!cars[size_t(i)].loose && std::hypot(p.x-s.at.x,p.y-s.at.y)<150.) near.push_back(i);
        }
        if(judge && steps%6==0) {
            std::set<std::pair<int,int>> pairs;
            for(size_t i=0;i<near.size();i++) for(size_t k=i+1;k<near.size();k++) {
                const Driver &c=cars[size_t(near[i])],&d=cars[size_t(near[k])]; if(std::abs(c.p.z-d.p.z)>1.8 || std::hypot(c.p.x-d.p.x,c.p.y-d.p.y)>12.) continue;
                const double ca=std::cos(c.p.yaw),sa=std::sin(c.p.yaw),cb=std::cos(d.p.yaw),sb=std::sin(d.p.yaw),dx=d.p.x-c.p.x,dy=d.p.y-c.p.y,al=RoadNetwork::HalfLength(c.type)-.12,aw=RoadNetwork::HalfWidth(c.type)-.12,bl=RoadNetwork::HalfLength(d.type)-.12,bw=RoadNetwork::HalfWidth(d.type)-.12,u=std::abs(ca*cb+sa*sb),v=std::abs(ca*sb-sa*cb);
                if(std::abs(dx*ca+dy*sa)<al+bl*u+bw*v && std::abs(dy*ca-dx*sa)<aw+bl*v+bw*u && std::abs(dx*cb+dy*sb)<bl+al*u+aw*v && std::abs(dy*cb-dx*sb)<bw+al*v+aw*u) pairs.insert({near[i],near[k]});
            }
            for(const auto& p:pairs) if(!s.over.count(p)) { ++s.hits; if(s.hits<9) { const auto say=[&](int i) { RoadNetwork::Place at; const bool in=s.r.Tells(i,at); const auto w=s.r.Where(i); std::printf("    car %d %s%s path %d at %.0f, crossing %d, %.1f m/s, told %.1f s ago;",i,s.r.Guided(i)?"led":"alone",in?"":" (steers)",at.path,at.s,w.junction,cars[size_t(i)].p.speed,now-s.v.Known(i)); }; std::printf("  into each other: game %d, second %.1f, %.0f m away\n",s.me,double(steps)*dt,std::hypot(cars[size_t(p.first)].p.x-s.at.x,cars[size_t(p.first)].p.y-s.at.y)); say(p.first); say(p.second); std::printf("\n"); } }
            s.over=std::move(pairs);
        }
        s.before.resize(cars.size()); s.lay.resize(cars.size()); for(size_t i=0;i<cars.size();i++) { s.before[i]=cars[i].p; s.lay[i]=cars[i].loose; }
    }
    // Of all cars that one of them has within so many metres: how many are in the same place in the other game.
    double Same(double reach,double slack,int* many=nullptr)
    {
        int all=0,same=0; const auto &x=a.r.Cars(),&y=b.r.Cars(); const double late=std::max(a.g->words.Behind(b.me),b.g->words.Behind(a.me));      // a friend and all of his is shown a moment later
        for(size_t i=0;i<x.size();i++) { const auto in=[&](const Pose& p) { return std::hypot(p.x-b.at.x,p.y-b.at.y)<reach; }; if(!in(x[i].p) && !in(y[i].p)) continue; ++all; same+=std::hypot(x[i].p.x-y[i].p.x,x[i].p.y-y[i].p.y)<slack+late*std::max(std::abs(x[i].p.speed),std::abs(y[i].p.speed)); }
        if(many) { *many=all; } return all?double(same)/all:1.;
    }
};
// Which ones are not, and why.
static void Why(Two& t,Side& led,Side& leads,double reach,double slack)
{
    const auto &x=leads.r.Cars(),&y=led.r.Cars(); const double late=led.g->words.Behind(leads.me); std::printf("  not the same (shown %.2f s later):\n",late); int n=0;
    for(size_t i=0;i<x.size() && n<14;i++) {
        const auto in=[&](const Pose& p) { return std::hypot(p.x-led.at.x,p.y-led.at.y)<reach; }; const double d=std::hypot(x[i].p.x-y[i].p.x,x[i].p.y-y[i].p.y); if((!in(x[i].p) && !in(y[i].p)) || d<slack+late*std::max(std::abs(x[i].p.speed),std::abs(y[i].p.speed))) continue;
        RoadNetwork::Place p,q; const bool pi=leads.r.Tells(int(i),p),qi=led.r.Tells(int(i),q); ++n;
        std::printf("    car %zu: %.1f m apart; there %s path %d at %.0f %.1f m/s, %.0f m from him; here %s%s path %d at %.0f %.1f m/s, %.0f m from him%s; told %.1f s ago\n",i,d,x[i].loose?"loose":pi?"":"steers",p.path,p.s,x[i].p.speed,std::hypot(x[i].p.x-led.at.x,x[i].p.y-led.at.y),y[i].loose?"loose":qi?"":"steers",led.r.Guided(int(i))?" led":" alone",q.path,q.s,y[i].p.speed,std::hypot(y[i].p.x-led.at.x,y[i].p.y-led.at.y),led.Sees(y[i].p)?" (seen)":"",t.now-led.v.Known(int(i)));
    }
}
static double Yaw(const Pose& p,double x,double y) { return std::atan2(y-p.y,x-p.x); }

// A street of the new town to walk and to drive along.
struct Street { const wijk::Street* s; double run; };
static const wijk::Street& Long(int town) { const auto& p=wijk::Of(town); const wijk::Street* best=nullptr; for(const auto& s:p.streets) if(!s.calm && !s.steps) if(!best || s.Length()>best->Length()) best=&s; return *best; }
static Pose On(const wijk::Street& s,double run,double right,double speed=0.) { const Waypoint q=s.At(run); const double yaw=s.Yaw(run); Pose p{q.x-right*std::sin(yaw),q.y+right*std::cos(yaw),Ground+q.z,yaw,0.,0.,speed,0.}; p.z=Ground+q.z; return p; }

int main()
{
    // Every chapter has its own two islands and shares nothing with the others: side by side.
    const wijk::Street& road=Long(wijk::NewTown); std::vector<std::future<void>> chapters; const double side=road.half+road.walk*.5;      // on the pavement: whoever stands on the road keeps a whole street waiting
    const auto chapter=[&](auto what) { chapters.push_back(std::async(std::launch::async,what)); };
    // ---- The two of them walk beside each other, and look at the same crossing.
    for(int bad=0;bad<2;bad++) chapter([&road,side,bad] {
        Two t(60.); if(bad) { t.delay=.12; t.jitter=.05; t.loss=.05; }
        t.a.at=On(road,road.Length()*.5,side); t.b.at=On(road,road.Length()*.5+4.,side); t.a.look=t.b.look=t.a.at.yaw; t.judge=true;
        double at5=0.,at20=0.,worst=1.; int many=0; bool told=false;
        for(int k=0;k<60*90;k++) {
            const double run=road.Length()*.5+std::min(80.,k/60.*1.2); t.a.at=On(road,run,side,1.2); t.b.at=On(road,run+4.,side,1.2);
            // They look about: up the street, across, and back.
            t.a.look=t.a.at.yaw+.6*std::sin(k*.004); t.b.look=t.b.at.yaw+1.6*std::sin(k*.006);
            t.Step(); const double s=t.Same(120.,1.5,&many);
            if(k==300) at5=s;
            if(k==1200) at20=s;
            if(k>2400 && s<worst) { worst=s; if(s<.8 && !told) { told=true; Why(t,t.b,t.a,120.,1.5); } }
        }
        std::printf("walk %d: the same after 5 s %.0f%%, 20 s %.0f%%, from 40 s on at least %.0f%% (%d cars); jumps %d and %d, up to %.1f m; into each other %d and %d; clocks %.3f s apart\n",bad,100.*at5,100.*at20,100.*worst,many,t.a.jumps,t.b.jumps,std::max(t.a.farthest,t.b.farthest),t.a.hits,t.b.hits,std::abs(t.a.g->time-t.b.g->time));
        Check(worst>.85,"walking beside each other they see the same cars",worst,many); Check(t.b.jumps==0 && t.a.jumps==0,"nothing jumps where he looks",t.a.jumps,t.b.jumps);
        Check(t.b.hits<=t.a.hits+3,"no more cars in each other than in the game that leads",t.b.hits,t.a.hits); Check(std::abs(t.a.g->time-t.b.g->time)<.01,"one clock",t.a.g->time-t.b.g->time);
        Check(std::abs(std::remainder(t.a.r.Clock()+t.a.r.lamps-t.b.r.Clock()-t.b.r.lamps,24.))<1e-6,"the lamps show the same");
        std::printf("  %.3f ms a picture for both, %zu bytes a message\n",1000.*t.cost/double(t.steps),t.a.g->words.shows[size_t(Topic::Verkeer)].size());
    });
    // ---- In one car. The one who drives has the higher number, so the other way round from walking.
    chapter([&road] {
        Two t(80.); t.a.foot=t.b.foot=false; t.a.host=1; t.judge=true; double worst=1.,sum=0.; int many=0,n=0; bool told=false;
        const double long1=road.Length()-60.;
        for(int k=0;k<60*100;k++) {
            // To and fro along the street, at fourteen metres a second; at both ends he turns round.
            const double far=std::fmod(k/60.*14.,2.*long1); const bool back=far>long1; const double run=30.+(back?2.*long1-far:far);
            Pose p=On(road,run,back?-3.:3.,14.); if(back) p.yaw=std::remainder(p.yaw+Whole*.5,Whole);
            t.b.at=t.a.at=p; t.a.look=t.b.look=p.yaw;
            t.Step(); if(k>900) { const double s=t.Same(140.,2.,&many); if(s<worst) { worst=s; if(s<.75 && !told) { told=true; Why(t,t.a,t.b,140.,2.); } } sum+=s; ++n; }
        }
        std::printf("one car: the same %.0f%%, at least %.0f%%; jumps %d and %d, up to %.1f m; into each other %d and %d\n",100.*sum/n,100.*worst,t.a.jumps,t.b.jumps,std::max(t.a.farthest,t.b.farthest),t.a.hits,t.b.hits);
        Check(t.a.v.leader==1 && t.b.v.leader<0 && t.b.v.follows,"who drives leads",t.a.v.leader,t.b.v.leader); Check(sum/n>.9,"in one car they see the same cars",sum/n,worst);
        Check(t.a.jumps==0 && t.b.jumps==0,"nothing jumps in front of the car",t.a.jumps,t.b.jumps); Check(t.a.hits<=t.b.hits+4,"no more cars in each other",t.a.hits,t.b.hits);
    });
    // ---- He goes to his friend with one press; and there he runs into a car.
    chapter([&road,side] {
        Two t(50.); t.a.at=On(road,road.Length()*.4,side); t.a.look=t.a.at.yaw; t.b.at={-2600.,1500.,20.}; t.judge=true;
        for(int k=0;k<300;k++) t.Step();
        Check(t.b.v.leader<0,"far away everybody has his own"); t.b.at=On(road,road.Length()*.4+5.,side); t.b.look=t.b.at.yaw;
        double after=0.; for(int k=0;k<60*12;k++) { t.Step(); if(k==150) after=t.Same(150.,1.5); }
        const double later=t.Same(150.,1.5); std::printf("arrives: the same after 2.5 s %.0f%%, after 12 s %.0f%%; jumps %d\n",100.*after,100.*later,t.b.jumps);
        if(later<.9) { Why(t,t.b,t.a,150.,1.5); }
        Check(after>.85 && later>.9,"whoever arrives sees his friend's cars",after,later); Check(t.b.jumps==0,"and after that nothing jumps",t.b.jumps);
        // The nearest car that drives by itself gets a push from him: it slides nine metres and turns.
        for(Side* s:{&t.b,&t.a}) { std::set<int> tried; bool drove=false; for(int turn=0;turn<4 && !drove;turn++) {
            Side& o=s==&t.a?t.b:t.a; int prey=-1; double best=1e9; const auto& cars=s->r.Cars();
            for(int i=0;i<int(cars.size());i++) if(const double d=std::hypot(cars[size_t(i)].p.x-s->at.x,cars[size_t(i)].p.y-s->at.y);!cars[size_t(i)].loose && !tried.count(i) && d<best && std::hypot(o.r.Cars()[size_t(i)].p.x-cars[size_t(i)].p.x,o.r.Cars()[size_t(i)].p.y-cars[size_t(i)].p.y)<1.) { best=d; prey=i; }
            Check(prey>=0,"there is a car near him"); if(prey<0) { continue; } tried.insert(prey);
            s->r.Leave(prey); Loose l; l.owner=Owner::Driver; l.id=prey; s->g->crash.loose.push_back(l); double apart=0.; bool lay=false;
            for(int k=0;k<150;k++) { Pose& p=s->r.Car(prey).p; const double v=std::max(0.,9.-k*.09); p.x+=std::cos(p.yaw+1.)*v*t.dt; p.y+=std::sin(p.yaw+1.)*v*t.dt; p.bank=.3*std::sin(std::min(3.1,k*.05)); t.Step(); if(k>30) { lay|=o.r.Cars()[size_t(prey)].loose; apart=std::max(apart,std::hypot(p.x-o.r.Cars()[size_t(prey)].p.x,p.y-o.r.Cars()[size_t(prey)].p.y)); } }
            const Pose end=s->r.Cars()[size_t(prey)].p; const double still=std::hypot(end.x-o.r.Cars()[size_t(prey)].p.x,end.y-o.r.Cars()[size_t(prey)].p.y);
            bool back=false; for(int k=0;k<60*40 && !back;k++) { if(k%30==0) { back=s->r.Return(prey); if(back) s->g->crash.loose.clear(); } t.Step(); }
            const auto crowd=[&](Side& q) { const auto& all=q.r.Cars(); for(int i=0;i<int(all.size());i++) if(const Pose &p=all[size_t(i)].p,&w=all[size_t(prey)].p;i==prey || std::hypot(p.x-w.x,p.y-w.y)<16.) { const auto at=q.r.Where(i); std::printf("    game %d, round %d: car %d %s, %.1f m along and %.1f aside, turned %.1f, %.1f m/s, still %.0f s\n",q.me,prey,i,all[size_t(i)].loose?"loose":q.r.Guided(i)?"led":"alone",(p.x-w.x)*std::cos(w.yaw)+(p.y-w.y)*std::sin(w.yaw),(p.y-w.y)*std::cos(w.yaw)-(p.x-w.x)*std::sin(w.yaw),std::remainder(p.yaw-w.yaw,Whole),p.speed,at.still); } };
            // A whole queue stands beside it: then it has to wait, as when he plays alone. Another one.
            if(!back) { std::printf("  car %d finds no gap for 40 s\n",prey); if(turn>2) crowd(*s); s->g->crash.loose.clear(); s->r.Respawn(prey,s->at); for(int k=0;k<60*8;k++) t.Step(); Check(!o.r.Cars()[size_t(prey)].loose,"nothing stays lying about there"); o.v.bangs.clear(); continue; }
            drove=true;
            for(int k=0;k<60*6;k++) t.Step();
            const Pose &p=s->r.Cars()[size_t(prey)].p,&q=o.r.Cars()[size_t(prey)].p; const double late=std::max(0.,std::hypot(p.x-q.x,p.y-q.y)-2.5), rest=std::max(0.,std::hypot(p.x-q.x,p.y-q.y)-std::max(std::abs(p.speed),std::abs(q.speed))*(std::max(o.g->words.Behind(s->me),s->g->words.Behind(o.me))+.1)); if(o.r.Cars()[size_t(prey)].loose || late>0.) { std::printf("  after it: %.1f m/s here, %.1f there\n",p.speed,q.speed); crowd(o); }
            std::printf("knocked by %d: car %d lies there too %d, %.2f m apart at most, %.2f at rest; drives on %d, then %.2f m apart; heard %zu bangs\n",s->me,prey,int(lay),apart,still,int(back && !o.r.Cars()[size_t(prey)].loose),rest,o.v.bangs.size());
            Check(lay && still<.25 && apart<3.5,"a car that he knocks over lies in both games",apart,still); Check(!o.r.Cars()[size_t(prey)].loose && rest<2.5,"and it drives on in both",rest); o.v.bangs.clear(); }
            Check(drove,"one of four finds its way back into its lane");
        }
        Check(t.a.jumps==0 && t.b.jumps==0,"nothing jumps while cars are knocked over",t.a.jumps,t.b.jumps);
    });
    // ---- The line goes silent: everything goes on by itself, and nothing stays standing. And nonsense does nothing.
    chapter([&road,side] {
        Two t(40.); t.a.at=On(road,road.Length()*.5,side); t.b.at=On(road,road.Length()*.5+4.,side); t.a.look=t.b.look=t.a.at.yaw; t.judge=true;
        for(int k=0;k<60*30;k++) t.Step();
        const int hits=t.b.hits; t.a.tells=t.b.tells=false; for(int k=0;k<60*120;k++) t.Step();
        const auto stuck=[&](const Side& s) { int n=0; for(int i=0;i<int(s.r.Cars().size());i++) n+=!s.r.Cars()[size_t(i)].loose && std::hypot(s.r.Cars()[size_t(i)].p.x-s.at.x,s.r.Cars()[size_t(i)].p.y-s.at.y)<250. && s.r.Where(i).still>45.; return n; };
        const int l1=stuck(t.a),l2=stuck(t.b); std::printf("silence: two minutes later %d and %d stand still for long, %d new ones in each other, jumps %d\n",l1,l2,t.b.hits-hits,t.b.jumps);
        Check(l2<=l1+3,"nobody stays standing when the line goes silent",l2,l1); Check(t.b.hits-hits<=4,"nor drives into anybody",t.b.hits-hits); Check(t.b.jumps==0,"nor jumps",t.b.jumps);
        t.a.tells=true; int spoilt=0;
        for(int k=0;k<60*40;k++) {
            t.Step(); if(!t.a.g->words.shows[size_t(Topic::Verkeer)].empty() && k%3==0) { std::string s=t.a.g->words.shows[size_t(Topic::Verkeer)]; const int kind=k/3%3; if(kind==0) for(int n=0;n<6;n++) s[size_t(t.Part()*double(s.size()))]=char(int(t.Part()*256.)); else if(kind==1) s.resize(size_t(t.Part()*double(s.size()))); else for(char& c:s) c=char(int(t.Part()*256.)); t.b.g->words.Saw(Topic::Verkeer,0,t.now-.001,s); ++spoilt; }
        }
        int lost=0; for(const Driver& c:t.b.r.Cars()) lost+=!(std::abs(c.p.x)<20000. && std::abs(c.p.y)<20000. && std::abs(c.p.speed)<70.);
        std::printf("nonsense: %d spoilt messages, %d cars nowhere, clock %.0f\n",spoilt,lost,t.b.g->time); Check(lost==0,"nonsense throws no car off the island",lost);
        t.b.v.Alone(t.b.r); t.b.g->words.Alone(); for(int k=0;k<600;k++) t.b.r.Step(1./60.,t.b.at,true,false);
    });
    // ---- What falls there falls here, once, and a bang goes off in both.
    chapter([&road,side] {
        Two t(5.); t.a.at=On(road,road.Length()*.5,side); t.b.at=On(road,road.Length()*.5+4.,side);
        for(Side* s:{&t.a,&t.b}) for(int k=0;k<12;k++) s->g->crash.AddFrail(Brittle::Lamp,t.a.at.x+6.+k*3.,t.a.at.y+20.,t.a.at.z,5.,.15);
        const auto step=[&](int n) { for(int k=0;k<n;k++) { for(Side* s:{&t.a,&t.b}) s->g->crash.Begin(*s->g,t.dt);
            t.now+=t.dt; for(size_t i=0;i<t.line.size();i++) if(t.line[i].due<=t.now) { Side& to=t.line[i].from==0?t.b:t.a; to.g->words.Heard(Topic::Verkeer,t.line[i].from,t.line[i].bytes); t.line.erase(t.line.begin()+long(i)); --i; }
            for(Side* s:{&t.a,&t.b}) { Words& w=s->g->words; w.on=true; w.me=s->me; w.who=uint8_t(1u<<(1-s->me)); w.clock=t.now; s->g->active=Foot; s->g->fleet[Foot]=s->at; if(n>1 && k==5 && s==&t.a) s->g->crash.Blast(*s->g,t.a.at.x+20.,t.a.at.y+20.,t.a.at.z+.5,1.); s->v.Step(*s->g,s->r,{},{},t.dt); for(auto& o:w.out) t.line.push_back({t.now+.06,s->me,t.now,o.bytes}); w.out.clear(); } } };
        for(Side* s:{&t.a,&t.b}) s->r.Build();
        step(120); int fell=0,both=0; for(int k=0;k<12;k++) { fell+=t.a.g->crash.frails[size_t(k)].down; both+=t.a.g->crash.frails[size_t(k)].down && t.b.g->crash.frails[size_t(k)].down; }
        std::printf("breaks: %d lamps fell there, %d of those here as well; bangs %d and %d, broken %d and %d\n",fell,both,t.a.g->crash.blasts,t.b.g->crash.blasts,t.a.g->crash.broken,t.b.g->crash.broken);
        Check(fell>1 && both==fell,"what falls there falls here",fell,both); Check(t.a.g->crash.blasts==1 && t.b.g->crash.blasts==1,"one bang in each game",t.a.g->crash.blasts,t.b.g->crash.blasts); Check(t.b.g->crash.broken<=fell+1,"nothing falls twice",t.b.g->crash.broken,fell);
    });
    // ---- He drives through a row of cones and into a tower of crates: on the other half of the screen they fly the same way, and lie in the same place.
    for(int bad=0;bad<2;bad++) chapter([&road,bad] {
        std::unique_ptr<Game> g[2]={std::make_unique<Game>(),std::make_unique<Game>()}; Rommel r[2]; std::vector<Letter> line; std::mt19937 dice{3}; double now=50.; std::vector<int> all;
        const double from=road.Length()*.35; const Pose go=On(road,from-40.,3.); const auto Ahead=[&](double far,double left) { Pose q=go; q.x+=far*std::cos(go.yaw)-left*std::sin(go.yaw); q.y+=far*std::sin(go.yaw)+left*std::cos(go.yaw); return q; }; /* in his line, for a street bends */ for(int i=0;i<2;i++) for(int k=0;k<18;k++) { const Pose at=k<10?Ahead(40.+k*3.,.4*(k%3-1)):Ahead(78.,k%2?.6:-.6); const int id=g[i]->AddProp(k<10?Toy::Cone:Toy::Box,at.x,at.y,at.yaw,1.,-1,g[i]->Floor(at.x,at.y,at.z+.6)+(k<10?0.:(k-10)/2*1.)); if(!i) all.push_back(id); }
        g[0]->model[Garage]=FindModel("Sport"); g[0]->present[Garage]=true; g[0]->SetActiveForTest(Garage); { const Pose p=go,q=Ahead(50.,-9.); g[0]->Teleport(p.x,p.y,p.yaw); g[0]->fleet[Garage].speed=16.; g[1]->Teleport(q.x,q.y,q.yaw+1.5); }
        double worst=0.,late=0.,jump=0.; std::vector<Pose> was(all.size()); std::vector<Pose> past; int flew=0,same=0; const double delay=bad?.12:.03,loss=bad?.05:.0;
        for(int n=0;n<60*14;n++) {
            now+=1./60.; Control c; c.go=n<150?.6:0.; c.brake=n<150?0.:1.; past.push_back(g[0]->Player());
            for(size_t i=0;i<line.size();) if(line[i].due<=now) { g[1-line[i].from]->words.Saw(Topic::Rommel,line[i].from,line[i].at,line[i].bytes); line.erase(line.begin()+long(i)); } else ++i;
            for(int i=0;i<2;i++) {
                Words& w=g[i]->words; w.on=true; w.me=i; w.who=uint8_t(1u<<(1-i)); w.clock=now; w.Creeps(1./60.);
                auto& f=g[i]->company.all[size_t(1-i)]; const Pose o=i?past[size_t(std::max(0,int(past.size())-7-int(delay*60.)))]:g[1]->Player(); f.here=true; f.rides=i==1; f.x=o.x; f.y=o.y; f.z=o.z; f.yaw=o.yaw; f.vx=i?o.speed:0.; f.length=i?4.5:.5; f.width=i?2.:.5; f.solid=0.;
                r[i].Step(*g[i],1./60.); g[i]->Step(i?Control():c,1./60.);
                if(w.fresh>>int(Topic::Rommel)&1u) { if(std::uniform_real_distribution<double>(0.,1.)(dice)>=loss) line.push_back({now+delay,i,now,w.shows[size_t(Topic::Rommel)]}); w.fresh=0; }
            }
            double off=0.; for(size_t k=0;k<all.size();k++) { const Prop &p=g[0]->props[size_t(all[k])],&q=g[1]->props[size_t(all[k])]; const double d=std::hypot(p.x-q.x,p.y-q.y,p.z-q.z); off=std::max(off,d); if(n) jump=std::max(jump,std::hypot(q.x-was[k].x,q.y-was[k].y,q.z-was[k].z)*60.); was[k].x=q.x; was[k].y=q.y; was[k].z=q.z; }
            worst=std::max(worst,off); if(n==60*9) late=off;
        }
        for(int id:all) { const Prop &p=g[0]->props[size_t(id)],&q=g[1]->props[size_t(id)]; const bool f=std::hypot(p.x-p.hx,p.y-p.hy)>.3; flew+=f; same+=f && std::hypot(p.x-q.x,p.y-q.y,p.z-q.z)<.35; }
        std::printf("cones %d: %d of %zu flew, %d of those lie in the same place; at most %.2f m apart on the way, %.2f after six seconds, fastest %.0f m/s\n",bad,flew,all.size(),same,worst,late,jump);
        Check(flew>=6 && same>=flew-1,"what he drives over flies in both games",flew,same); Check(jump<75.,"without jumping",jump);
    });
    for(auto& c:chapters) c.get();
    std::printf(Bad?"%d THINGS WRONG\n":"ONE TRAFFIC FOR TWO PASS\n",Bad.load());
    return Bad?1:0;
}
