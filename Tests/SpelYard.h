#pragma once
// Two or more whole games over a line that is late and loses packets: the yard in which Tests/Spel.cpp and Tests/Weide.cpp let them play.
#include "IslandSim.h"
#include "IslandSamen.h"
#include "IslandSamenBoek.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <random>
#include <string>
using namespace island;
using namespace island::samen;
static int Bad=0; static const char* Where1="";
[[maybe_unused]] static void Check(bool good,const char* what,double a=0.,double b=0.) { if(!good && ++Bad<40) std::printf("FAILED (%s): %s  %.3f %.3f\n",Where1,what,a,b); }

struct Line { double delay,jitter,loss; };
static constexpr Line Lines[3]={{.0005,.001,0.},{.04,.01,.05},{.12,.02,.05}};

// The server, the line and some children, each with a game of his own and pictures at a pace of his own.
struct Yard
{
    struct Late { double at; samen::Where from,to; std::vector<uint8_t> what; };
    struct Kid { std::unique_ptr<Link> link; samen::Where at; std::unique_ptr<Game> g; Control c; double next=0.,every=1./60.; std::deque<std::pair<double,Company::Friend>> past; std::function<void(Kid&,double)> does,then; bool menu=false; };
    std::vector<Late> line; std::mt19937 dice; Line is; double now=10.; std::unique_ptr<Hub> hub=std::make_unique<Hub>(42u); std::vector<std::unique_ptr<Kid>> kids; std::function<void()> each;
    static constexpr samen::Where House{0xc0a80105u,Port};
    double Part() { return std::uniform_real_distribution<double>(0.,1.)(dice); }
    void Post(const samen::Where& a,const samen::Where& b,const uint8_t* d,int n) { if(Part()<is.loss) return; line.push_back({now+is.delay+is.jitter*Part(),a,b,std::vector<uint8_t>(d,d+n)}); }
    explicit Yard(int all,Line l,uint32_t seed=7u) : dice(seed), is(l)
    {
        hub->send=[this](const samen::Where& to,const uint8_t* d,int n) { Post(House,to,d,n); };
        for(int i=0;i<all;i++) {
            kids.push_back(std::make_unique<Kid>()); Kid& k=*kids.back(); k.link=std::make_unique<Link>(uint32_t(1000+i*77)+seed); k.at={0xc0a80114u+uint32_t(i),uint16_t(50000+i)}; const samen::Where me=k.at;
            k.link->stamp=77; k.link->send=[this,me](const samen::Where& to,const uint8_t* d,int n) { Post(me,to.ip==AllOfThem?House:to,d,n); };
            k.every=i%2?1./73.:1./60.; k.g=std::make_unique<Game>(); k.g->SetActiveForTest(Foot);
            k.g->walls.push_back(Block{(Park::DeckX0+Park::DeckX1)*.5,(Park::DeckY0+Park::DeckY1)*.5,(Park::DeckX1-Park::DeckX0)*.5,(Park::DeckY1-Park::DeckY0)*.5,Dragon::DeckZ,2.,true});
            Stand(i,-640.+4.*i,68.); k.link->Join(Sky());
        }
    }
    Game& G(int i) { return *kids[size_t(i)]->g; }
    Park& F(int i) { return G(i).fair; }
    int Slot(int i) const { return kids[size_t(i)]->link->slot; }
    void Stand(int i,double x,double y,double yaw=0.) { Pose p; p.x=x; p.y=y; p.z=Park::Ground; p.yaw=yaw; G(i).fleet[Foot]=p; G(i).airborne=false; }
    void Put(int i,Park::Ride r) { Pose p=F(i).Gate(r); p.speed=p.vz=0.; G(i).fleet[Foot]=p; G(i).airborne=false; }
    static Company::Friend Tell(const Game& g)
    {
        Company::Friend f; const Pose& p=g.Player(); f.here=!g.fair.Busy(); f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; f.vx=p.speed*std::cos(p.yaw); f.vy=p.speed*std::sin(p.yaw); f.vz=p.vz; f.aloft=g.airborne; return f;
    }
    void Picture(Kid& k)
    {
        Game& g=*k.g; Carry(g.words,*k.link,now); k.link->news.clear(); g.company.all.fill(Company::Friend());
        for(auto& o:kids) if(o.get()!=&k && k.link->In() && o->link->In() && !o->past.empty()) { size_t i=o->past.size()-1; while(i>0 && o->past[i].first>now-is.delay-.1) i--; g.company.all[size_t(o->link->slot)]=o->past[i].second; }
        if(k.menu) { g.spel.Pause(g); return; }
        if(k.does) k.does(k,now);
        g.Step(k.c,k.every); if(k.then) k.then(k,now); k.c.use=k.c.jump=k.c.reset=false; k.past.push_back({now,Tell(g)}); while(k.past.size()>60) k.past.pop_front();
    }
    void Run(double seconds)
    {
        for(const double until=now+seconds;now<until;) {
            now+=.004;
            for(size_t i=0;i<line.size();) if(line[i].at<=now) { const Late l=std::move(line[i]); line[i]=std::move(line.back()); line.pop_back(); if(l.to==House) hub->Hear(l.from,l.what.data(),int(l.what.size()),now); else for(auto& k:kids) if(k->at==l.to) k->link->Hear(l.from,l.what.data(),int(l.what.size()),now); } else i++;
            hub->Tick(now);
            for(auto& k:kids) { State s; const bool due=k->link->Due(now); if(due) { const Pose& p=k->g->Player(); s.x=p.x; s.y=p.y; s.z=p.z; } k->link->Tick(now,due?&s:nullptr); if(now>=k->next) { k->next=now+k->every-.002; Picture(*k); } }
            if(each) each();
        }
    }
    bool Until(double most,const std::function<bool()>& is1) { for(double t=0.;t<most;t+=.02) { if(is1()) return true; Run(.02); } return is1(); }
    void Press(int i) { kids[size_t(i)]->c.use=true; Run(.03); }
};
