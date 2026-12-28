// The story for two (IslandSamenVerhaal.h): every mission and every job played by two games that only hear each other a tenth of a second
// late. Now the one does what a goal asks, now the other; both must get there, both get the star, and nobody's own story is lost by helping.
#include "IslandSamenVerhaal.h"
#include "IslandSim.h"
#include "IslandRace.h"
#include <cmath>
#include <cstdio>
#include <deque>
#include <memory>
using namespace island;
using samen::Event;

static int Bad=0;
static bool Check(bool good,const char* what,int n=-1) { if(!good) { if(n>=0) std::printf("FAILED: %s (%s)\n",what,Quests()[size_t(n)].id); else std::printf("FAILED: %s\n",what); Bad++; } return good; }

struct Side
{
    Game g; Contest race; Saga s; samen::Duet d; samen::Alarm a; Atlas atlas; Control c;
    int stars=0,done=0,grids=0; bool rides=false; int asked=0;
    std::deque<std::pair<double,Event>> post;
};
struct Two
{
    std::unique_ptr<Side> side[2]={std::make_unique<Side>(),std::make_unique<Side>()}; double t=0.,late=.1; bool there=true; uint8_t near=0;
    Two() { for(int i=0;i<2;i++) side[i]->a.me=i; }
    void Step(double dt=1./30.)
    {
        for(int i=0;i<2;i++) {
            Side& x=*side[i]; Side& y=*side[1-i]; const uint8_t other=uint8_t(there?1u<<(1-i):0u);
            Control c=x.c; x.race.Before(x.g,c,dt); x.g.Step(c,dt); x.race.Step(x.g,dt); x.s.Step(x.g,x.race,x.atlas,dt,false);
            while(!x.post.empty() && x.post.front().first<=t) { Event e=x.post.front().second; x.post.pop_front(); e.from=uint8_t(1-i); if(e.say==samen::Say::Alarm) x.a.Hears(e,x.g,uint8_t(x.d.crew|(near?other:0u))); else x.d.Hears(e,x.s,x.g); }
            x.d.Step(x.s,x.g,dt,false,x.race.Active(),other); x.a.Step(x.g,dt,uint8_t(x.d.crew|(near?other:0u)));
            for(auto* box:{&x.d.out,&x.a.out}) { if(there) for(const Event& e:*box) y.post.push_back({t+late,e}); box->clear(); }
            for(const auto& n:x.s.news) { if(n.type==Saga::News::Piece) x.stars++; if(n.type==Saga::News::QuestDone) x.done++; if(n.type==Saga::News::Grid) { x.grids++; for(auto& one:side) if(one->s.Now() && one->s.Now()->what==Do::Race) { one->g.SetActiveForTest(Garage); one->race.stage=Contest::Running; } } }
            x.s.news.clear();
        }
        t+=dt;
    }
    void Run(double seconds) { for(const double end=t+seconds;t<end;) Step(); }
};
static void Walk(Game& g,double x,double y,double z=-99.) { g.SetActiveForTest(Foot); g.fleet[Foot]={x,y,z>-90.?z:g.Floor(x,y,60.),0.}; g.airborne=false; g.swim=false; }

// One of them does what this goal asks. False: he cannot do it alone.
static void Does(Two& w,int i)
{
    Side& x=*w.side[i]; Game& g=x.g; Saga& s=x.s; const Goal go=*s.Now(); const int q=s.quest,at=s.goal;
    switch(go.what) {
    case Do::Talk: Walk(g,go.x-3.,go.y); w.Run(12.); break;
    case Do::Reach: Walk(g,go.x,go.y); w.Run(1.); break;
    case Do::Board: { const int m=go.ride?FindModel(go.ride):-1; for(int k=1;k<VehicleCount;k++) if(m>=0?g.model[k]==m:int(g.KindOf(Vehicle(k)))==go.a) { g.SetActiveForTest(Vehicle(k)); break; } w.Run(.5); break; }
    case Do::Race:
        w.Run(1.4); Check(x.race.Active(),"the two of them stand on the grid",q);
        for(int k=0;k<2;k++) { Side& y=*w.side[(i+k)&1]; if(!y.race.Active()) continue; y.race.finished++; y.race.result=k+1; y.race.stage=Contest::Finished; y.race.since=6.; w.Run(.5); if(!k) Check(w.side[1-i]->race.Active(),"whoever is still racing races on",q); }
        break;
    case Do::Rings: case Do::Gather:
        // Together: each takes whatever he is led to.
        for(int guard=0;guard<99 && s.quest==q && s.goal==at;guard++) {
            for(int k=0;k<2;k++) { Side& y=*w.side[k]; if(y.s.quest!=q || y.s.goal!=at) continue; const Pose &me=y.g.Player(),&he=w.side[1-k]->g.Player();
                const int n=y.d.On()?y.d.Spot(y.s,me.x,me.y,he.x,he.y):0; int first=n; if(first<0 || y.s.got[size_t(first)]) for(first=0;y.s.got[size_t(first)];first++) {}
                const Waypoint p=y.s.Place(size_t(first)); Pose& at2=y.g.fleet[y.g.active]; at2.x=p.x; at2.y=p.y; at2.z=p.z-(go.a?1.:0.); y.g.swim=y.g.active==Foot && Surface(p.x,p.y)<-1.; y.g.airborne=go.what==Do::Rings && !go.a; }
            w.Step(); w.Run(.2);
        }
        break;
    case Do::Dive: { const Waypoint p=s.Place(0); Walk(g,p.x,p.y,p.z+.3); g.swim=true; w.Run(.4); break; }
    case Do::Swim: Walk(g,go.x,go.y,Game::Float); g.swim=true; w.Run(.4); break;
    case Do::OnWater: g.Summon(FindModel("Vliegauto")); g.fleet[g.active]={go.x,go.y,.12,0.}; g.SetActiveForTest(g.active); w.Run(.5); break;
    case Do::Smash: { const int mine=go.a/2; g.smashed+=mine; w.Run(.4); if(w.side[1-i]->d.On()) { Check(s.quest==q && s.goal==at,"half of it is not enough",q); w.side[1-i]->g.smashed+=go.a-mine; } else g.smashed+=go.a-mine; w.Run(.4); break; }
    case Do::Leap: g.show=3.; g.result=Jump; g.score=go.a+1.; s.Step(g,x.race,x.atlas,1./30.,false); g.show=0.; w.Run(.3); break;
    case Do::Climb: g.Summon(FindModel("Plane")); g.fleet[g.active].z=300.; g.airborne=true; w.Run(.1); break;
    case Do::Drop: Walk(g,go.x,go.y); g.chute=true; s.Step(g,x.race,x.atlas,1./30.,false); g.chute=false; w.Run(.3); break;
    case Do::Rescue: g.rescues[go.a]++; w.Run(.4); g.EndCall(); break;
    case Do::Follow: g.Summon(FindModel("Boat")); for(int n=0;n<1200 && s.quest==q && s.goal==at;n++) { g.fleet[g.active].x=s.leader.x-14.; g.fleet[g.active].y=s.leader.y; w.Step(); } break;
    case Do::Drive: g.rail.cab=true; g.rail.rides++; s.Step(g,x.race,x.atlas,1./30.,false); g.rail.cab=false; w.Run(.2); break;
    case Do::Orbit: g.space.trip=Spaceport::Floating; s.Step(g,x.race,x.atlas,1./30.,false); g.space.trip=Spaceport::Grounded; w.Run(.2); break;
    case Do::Rocket: Walk(g,go.x,go.y); g.space.trips++; w.Run(.4); break;
    case Do::Party: w.Run(20.); break;
    case Do::Wait: w.Run(go.a+1.); break;
    }
    w.Run(.4);
}

static void Whole()
{
    // The whole story and every job, on one sofa: the child begins, his father goes along by himself.
    Two w; for(auto& x:w.side) x->d.couch=true;
    Side &a=*w.side[0],&b=*w.side[1]; b.s.Rest(true,b.g); w.Run(.5); int goals=0;
    for(int q=0;q<int(Quests().size());q++) {
        const int lead=q%3==2?1:0; Side& x=*w.side[lead];         // now and then his father begins one
        if(!Check(x.s.Open(q),"it may begin",q)) break;
        const int xp[2]={a.s.xp,b.s.xp},n0=a.done,n1=b.done; x.s.Start(q,x.g); w.Run(1.2);
        Check(w.side[1-lead]->s.quest==q && a.d.On() && b.d.On(),"the other goes along",q);
        for(int turn=0;turn<60 && (a.s.quest==q || b.s.quest==q);turn++) {
            const int who=(turn+q)&1; Side& y=*w.side[who]; if(y.s.quest!=q) { Side& z=*w.side[1-who]; if(z.s.quest==q) Does(w,1-who); continue; }
            const int at=y.s.goal; Does(w,who); goals++;
            if(!Check(y.s.quest!=q || y.s.goal>at,"he gets on with it",q)) { std::printf("  goal %d\n",at); return; }
            Check(std::abs(a.s.goal-b.s.goal)<=1 || a.s.quest!=b.s.quest,"and they stay together",q);
        }
        w.Run(1.); Check(a.done==n0+1 && b.done==n1+1,"it is done for both, once",q); Check(a.s.xp>=xp[0]+Quests()[size_t(q)].xp && b.s.xp>=xp[1]+Quests()[size_t(q)].xp,"and both have earned it",q);
        if(q<StoryQuests) Check(a.s.Done(q) && b.s.Done(q),"it stands in both saves",q);
        w.Run(8.); for(auto& y:w.side) { y->g.EndCall(); if(y->race.Active()) y->race.Quit(y->g); y->g.space=Spaceport(); }
        Check(!a.s.shared && !b.s.shared && a.s.quest<0 && b.s.quest<0,"and then everybody is free again",q);
    }
    Check(a.stars==StarPieces && b.stars==StarPieces,"both have the whole star");
    std::printf("whole story: %d goals of %d missions for two, pieces %d and %d, %d together\n",goals,int(Quests().size()),a.stars,b.stars,a.d.with);
}

static void Asked()
{
    // Two PCs: nobody is drawn into a story he did not ask for. Whoever helps keeps his own mission, also in the save.
    Two w; Side &a=*w.side[0],&b=*w.side[1]; for(int q=0;q<6;q++) a.s.done|=1u<<q;
    b.s.Start(0,b.g); w.Run(.3); Does(w,1); int mine=b.s.goal; Check(mine>0 && b.s.quest==0,"he is busy with his own");
    a.d.No(); a.s.Start(6,a.g); w.Run(3.); Check(b.s.quest==0 && b.d.offer==6 && b.d.from==0 && !a.d.On(),"he is asked, and nothing happens by itself");
    mine=b.s.goal; b.d.Join(b.s,b.g); w.Run(.5); Check(b.s.quest==6 && a.d.On() && b.d.On() && a.s.shared,"yes: they do it together");
    { Saga saved; saved.Unpack(b.s.Pack()); Check(saved.wish==0 && !saved.Done(6),"in his save stands his own mission"); }
    for(int n=0;n<40 && a.s.quest==6;n++) Does(w,n&1);
    Check(a.s.Done(6) && b.s.Done(6),"done for both, although he had not come to it yet"); for(auto& x:w.side) Walk(x->g,at::VX(560.),at::VY(-4.5)); for(int n=0;n<300 && b.s.quest<0;n++) w.Step();
    Check(b.s.quest==0 && b.s.goal==mine && !b.s.shared,"and his own goes on where it was");
    // The next one begins without a question, until somebody says no.
    w.Run(2.); const int next=b.s.quest; Check(a.s.quest==next && a.d.On() && b.d.On(),"the next one is for both at once");
    b.s.Rest(true,b.g); w.Run(.5); Check(!a.d.On() && a.s.quest==next && !b.d.On(),"he stops: the other goes on alone");
    w.Run(1.); const int at=a.s.goal; Does(w,0); Check(a.s.goal>at || a.s.quest!=next,"and gets on by himself"); Check(b.s.quest<0 && b.s.resting,"and whoever rests is left in peace");
    // A line that drops out in the middle.
    b.s.Rest(false,b.g); b.s.Stop(); w.Run(14.); if(b.d.offer>=0) b.d.Join(b.s,b.g);
    w.Run(.5); Check(b.d.On() && b.s.quest==a.s.quest,"he comes back into it"); w.there=false; w.side[0]->post.clear(); w.side[1]->post.clear(); w.Run(1.);
    Check(!a.d.On() && !b.d.On() && b.s.quest>=0,"without a line both play on"); w.there=true; w.Run(14.); Check(a.d.On() && b.d.On(),"and they find each other again");
    std::printf("asked: mission of his own back at goal %d of %d\n",b.s.goal,mine);
}

static void Fires()
{
    // One fire for two engines: it is out sooner, and it counts for both.
    double took[2]={};
    for(int help=0;help<2;help++) {
        Two w; w.near=1; Side &a=*w.side[0],&b=*w.side[1]; const int truck=FindModel("Firetruck")>0?FindModel("Firetruck"):-1; int m=truck;
        if(m<0) for(int i=0;i<ModelCount();i++) if(ModelAt(i).trick==Trick::Hose && ModelAt(i).kind==Kind::Car) { m=i; break; }
        for(auto& x:w.side) { x->g.Summon(m); x->g.SetActiveForTest(x->g.active); }
        for(int n=0;n<40 && !(a.g.call.stage==1 && StoryAt(a.g.call.story).task==Task::Douse);n++) { a.g.EndCall(); a.g.Dispatch(); }
        if(!Check(a.g.call.stage==1 && StoryAt(a.g.call.story).task==Task::Douse,"there is a fire")) return;
        w.Run(.5); Check(b.g.call.stage==1 && b.g.call.theirs && b.g.call.story==a.g.call.story && std::hypot(b.g.call.guest.x-a.g.call.guest.x,b.g.call.guest.y-a.g.call.guest.y)<.1,"he hears the same call");
        const int was[2]={a.g.rescues[int(Service::Fire)],b.g.rescues[int(Service::Fire)]}; const Pose f=a.g.call.scene;
        Pose& p=a.g.fleet[a.g.active]; p={f.x-16.,f.y,f.z,0.}; if(help) { Pose& q=b.g.fleet[b.g.active]; q={f.x+16.,f.y,f.z,3.14159}; }
        a.g.siren=true; if(help) b.g.siren=true; const double from=w.t; for(int n=0;n<30*60 && a.g.call.stage<4;n++) { a.g.fleet[a.g.active]={f.x-16.,f.y,f.z,0.}; if(help) b.g.fleet[b.g.active]={f.x+16.,f.y,f.z,3.14159}; w.Step(); }
        took[help]=w.t-from; Check(a.g.call.stage==4,"it is out"); w.Run(.5); Check(b.g.call.stage==4 && b.g.call.theirs,"for him as well");
        Check(a.g.rescues[int(Service::Fire)]==was[0]+1 && b.g.rescues[int(Service::Fire)]==was[1]+1,"and it counts for both, once"); a.g.siren=b.g.siren=false; w.Run(7.); Check(b.g.call.stage==0,"and over");
        // He drives off while there is a call: with the other it stops as well.
        a.g.Dispatch(); w.Run(.6); Check(b.g.call.theirs && b.g.call.stage>0,"the next one"); w.near=0; w.Run(.3); Check(b.g.call.stage==0,"far from each other everybody has his own");
    }
    Check(took[1]<took[0]*.75,"two put it out sooner than one"); std::printf("fire: alone %.1f s, with two %.1f s\n",took[0],took[1]);
}

static void Garbage()
{
    // Words that make no sense do nothing.
    Two w; Side& a=*w.side[0]; a.s.Start(0,a.g); w.Run(.3); const int at=a.s.goal; uint32_t dice=77; const auto luck=[&] { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; return dice; };
    int beyond=0;
    for(int n=0;n<20000;n++) {
        Event e; e.say=luck()%2?samen::Say::Tale:samen::Say::Alarm; e.from=uint8_t(luck()%9); e.k=uint8_t(luck()); e.m=uint8_t(luck()); e.n=luck(); e.a=double(int(luck()%2000)-1000); e.c=double(luck()%40); e.b=NAN; if(luck()%16==0) e.a=NAN;
        if(int(e.k)==a.s.quest+1 && e.say==samen::Say::Tale) continue;      // that would be a friend who does get on
        a.d.Hears(e,a.s,a.g); a.a.Hears(e,a.g,uint8_t(luck())); if(n%50==0) w.Step(); if(n%700==0) a.d.Join(a.s,a.g);
        if(a.s.quest>=0) beyond+=a.s.goal>=int(Quests()[size_t(a.s.quest)].goals.size());
    }
    (void)at; Check(!beyond,"never past the end of a mission"); w.Run(9.); std::printf("garbage: 20000 words, and he plays on\n");
}

int main(int count,char** words)
{
    const auto on=[&](const char* name) { if(count<2) return true; for(int i=1;i<count;i++) if(std::string(words[i])==name) return true; return false; };
    if(on("whole")) Whole();
    if(on("asked")) Asked();
    if(on("fires")) Fires();
    if(on("garbage")) Garbage();
    if(Bad) { std::printf("%d FAILED\n",Bad); return 1; }
    std::printf("STORY FOR TWO PASS\n");
}
