// The whole story from the first hello to the fireworks, played by a helper that does what each goal asks.
#undef NDEBUG
#include "IslandStory.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
using namespace island;

static void Letters(const char* text)
{
    for(const char* c=text;c && *c;c++) if(*c<32 || *c>126) { std::printf("letter outside the lettering in: %s\n",text); assert(false); }
}

int main()
{
    Atlas atlas;
    std::set<std::string> ids;
    int lines=0,letters=0;
    for(const Quest& q:Quests()) {
        assert(ids.insert(q.id).second && !q.goals.empty() && q.xp>0);
        Letters(q.title); Letters(q.thanks);
        assert(std::strlen(q.title)<=26);
        lines++; letters+=int(std::strlen(q.thanks));
        for(const Goal& go:q.goals) {
            Letters(go.say); Letters(go.task);
            assert(std::strlen(go.task)<=30);
            if(*go.say) { lines++; letters+=int(std::strlen(go.say)); }
            if(go.ride) assert(FindModel(go.ride)>0);
            const bool wet=go.what==Do::Swim || go.what==Do::Dive || go.what==Do::Follow;
            if(wet && go.what!=Do::Follow) assert(Surface(go.x,go.y)<-2.5);
            if(go.what==Do::Talk) assert(Surface(go.x,go.y)>2.);
            for(size_t i=0;i<go.spots.size();i++) {
                const double h=Surface(go.spots[i].x,go.spots[i].y);
                if(go.what==Do::Follow || (go.what==Do::Rings && go.a)) assert(h<-2.2);
                else if(go.what==Do::Gather && go.a) assert(h<-2.5);
                else if(go.what==Do::Gather) assert(h>.8 || go.spots[i].z>5.);
                else if(go.what==Do::Rings) assert(go.spots[i].z>h+25.);
            }
        }
    }
    std::printf("  %zu quests, %d spoken lines, %d letters\n",Quests().size(),lines,letters);
    for(const Prize& p:Prizes()) Letters(p.name);

    Game g; Contest race; Saga s;
    Control none;
    int points=0,levels=0,pieces=0; double hours=0.;
    const auto tick=[&](double seconds) {
        for(int i=0;i<int(seconds*30.);i++) {
            Control c=none; race.Before(g,c,1./30.); g.Step(c,1./30.); race.Step(g,1./30.); s.Step(g,race,atlas,1./30.,false);
            hours+=1./30.;
            for(const auto& n:s.news) { if(n.type==Saga::News::LevelUp) levels++; if(n.type==Saga::News::Piece) pieces++; if(n.type==Saga::News::Earned) points+=n.value; }
            s.news.clear();
        }
    };
    const auto walk=[&](double x,double y,double z=-99.) { g.SetActiveForTest(Foot); g.fleet[Foot]={x,y,z>-90.?z:g.Floor(x,y,60.),0.}; g.airborne=false; };
    // He stops with the story in the middle of whatever it is, plays for a while, perhaps closes the game, and goes on later.
    std::set<std::pair<int,int>> rested; int again=0;
    const auto rest=[&] {
        const int q=s.quest,at=s.goal,stars=s.Stars(); const unsigned done=s.done;
        s.Rest(true,g); s.Rest(true,g);
        assert(s.resting && s.quest<0 && !s.Now() && !s.Asks());
        for(const auto& n:s.news) assert(n.type!=Saga::News::Say && n.type!=Saga::News::NewGoal && n.type!=Saga::News::Offer);
        const Pose was=g.Player();
        for(int i=1;i<int(Who::Flip);i++) {
            // Nobody asks him anything, not even whoever he was going to. Saying hello is allowed.
            const Friend& f=FriendOf(Who(i));
            assert(s.OfferOf(Who(i))<0);
            g.fleet[g.active].x=f.x+2.; g.fleet[g.active].y=f.y; g.fleet[g.active].z=Surface(f.x,f.y);
            for(int j=0;j<40;j++) {
                s.Step(g,race,atlas,1./30.,false);
                for(const auto& n:s.news) assert(n.type!=Saga::News::NewGoal && n.type!=Saga::News::Offer && n.type!=Saga::News::QuestDone && (n.type!=Saga::News::Say || n.key.rfind("hallo_",0)==0));
                s.news.clear();
            }
            Waypoint w; double r=0.; assert(!s.Target(g,w,r) && s.quest<0);
        }
        g.fleet[g.active]=was;
        // The save holds it, however often it goes round.
        Saga kept; kept.Unpack(s.Pack()); Saga twice; twice.Unpack(kept.Pack());
        assert(kept.resting && kept.quest<0 && twice.Pack()==s.Pack());
        for(Saga* each:{&s,&twice}) {
            each->Rest(false,g);
            assert(!each->resting && each->done==done && each->Stars()==stars);
            if(q<0) { assert(each->quest<0 && each->Next()>=0); continue; }
            const bool seat=at>0 && Quests()[size_t(q)].goals[size_t(at-1)].what==Do::Board;
            assert(each->quest==q && (each->goal==at || (seat && each->goal==at-1)));
            assert(each->goal==at || g.active==Foot);
        }
        // He left the ride that goes with it somewhere: then he is asked to get in again.
        if(at>0 && Quests()[size_t(q)].goals[size_t(at-1)].what==Do::Board) {
            const auto sat=g.active; const Pose he=g.fleet[Foot];
            Saga other; other.Unpack(kept.Pack()); g.SetActiveForTest(Foot);
            other.Rest(false,g); assert(other.quest==q && other.goal==at-1); again++;
            g.fleet[Foot]=he; g.SetActiveForTest(sat);
        }
        s.news.clear();
    };
    tick(.2);
    rest();                 // before it has even begun
    for(int guard=0;guard<800 && s.Next()>=0;guard++) {
        if(s.quest<0) {
            const int next=s.Next();
            assert(s.Open(next));
            s.Start(next,g);
        }
        const int q=s.quest,at=s.goal;
        if(rested.insert({q,at}).second) { rest(); if(s.quest!=q || s.goal!=at) continue; }
        const Goal go=*s.Now();
        Waypoint target; double reach=0.;
        const bool led=s.Target(g,target,reach);
        if(go.what==Do::Talk || go.what==Do::Reach) assert(led);
        switch(go.what) {
        case Do::Talk: walk(go.x-3.,go.y); tick(12.); break;
        case Do::Reach: walk(go.x,go.y); tick(1.); break;
        case Do::Board: {
            assert(led);
            const int m=go.ride?FindModel(go.ride):-1;
            for(int i=1;i<VehicleCount;i++) if(m>=0?g.model[i]==m:int(g.KindOf(Vehicle(i)))==go.a) { g.SetActiveForTest(Vehicle(i)); break; }
            tick(.3); break;
        }
        case Do::Race: tick(1.2); assert(race.Active()); race.finished++; race.result=1; race.stage=Contest::Finished; race.since=6.; tick(.3); break;
        case Do::Rings: case Do::Gather:
            for(size_t i=0;i<go.spots.size() && s.quest==q && s.goal==at;i++) {
                const Waypoint p=s.Place(i);
                g.fleet[g.active].x=p.x; g.fleet[g.active].y=p.y; g.fleet[g.active].z=p.z-(go.a?1.:0.);
                g.swim=g.active==Foot && Surface(p.x,p.y)<-1.;
                g.airborne=go.what==Do::Rings && !go.a;
                s.Step(g,race,atlas,1./30.,false);
            }
            break;
        case Do::Dive: { const Waypoint p=s.Place(0); walk(p.x,p.y,p.z+.3); g.swim=true; tick(.2); break; }
        case Do::Swim: walk(go.x,go.y,Game::Float); g.swim=true; tick(.2); break;
        case Do::OnWater: g.Summon(FindModel("Vliegauto")); g.fleet[g.active]={go.x,go.y,.12,0.}; g.SetActiveForTest(g.active); tick(.3); break;
        case Do::Smash: g.smashed+=go.a; tick(.2); break;
        case Do::Leap: g.show=3.; g.result=Jump; g.score=go.a+1.; s.Step(g,race,atlas,1./30.,false); g.show=0.; break;
        case Do::Climb: g.Summon(FindModel("Plane")); g.fleet[g.active].z=300.; g.airborne=true; tick(.1); break;
        case Do::Drop: walk(go.x,go.y); g.chute=true; s.Step(g,race,atlas,1./30.,false); g.chute=false; tick(.1); break;
        case Do::Rescue: g.rescues[go.a]++; tick(.2); g.EndCall(); break;
        case Do::Follow: g.Summon(FindModel("Boat")); for(int i=0;i<900 && s.quest==q && s.goal==at;i++) { g.fleet[g.active].x=s.leader.x-14.; g.fleet[g.active].y=s.leader.y; s.Step(g,race,atlas,1./10.,false); } break;
        case Do::Drive: g.rail.cab=true; g.rail.rides++; s.Step(g,race,atlas,1./30.,false); g.rail.cab=false; break;
        case Do::Orbit: g.space.trip=Spaceport::Floating; s.Step(g,race,atlas,1./30.,false); g.space.trip=Spaceport::Grounded; break;
        case Do::Rocket: walk(go.x,go.y); g.space.trips++; tick(.2); break;
        case Do::Party: tick(20.); break;
        case Do::Wait: tick(go.a+1.); break;
        }
        if(s.quest==q && s.goal==at) { std::printf("stuck in %s goal %d\n",Quests()[q].id,at); assert(false); }
        tick(.1);
    }
    for(int i=0;i<StoryQuests;i++) assert(s.Done(i));
    assert(s.Stars()==StarPieces && pieces==StarPieces && s.Next()<0);
    std::printf("  story done: %d points, level %d (%s), %d level-ups\n",s.xp,s.Level(),Saga::Rank(s.Level()),levels);
    assert(s.Level()>=7 && levels==s.Level()-1);
    // The jobs stay open, and everything survives saving.
    for(int i=StoryQuests;i<int(Quests().size());i++) assert(s.Open(i));
    s.look.head=3; s.look.outfit=5; s.look.hat=2;
    Saga t; t.Unpack(s.Pack());
    assert(t.done==s.done && t.xp==s.xp && t.seen==s.seen && t.look==s.look && t.again==s.again);
    // A save from before the button: it has no such words at the end, and the story goes on as it always did.
    {
        std::string old=s.Pack(); old=old.substr(0,old.rfind(' ')); old=old.substr(0,old.rfind(' '));
        Saga before; before.Unpack(old); assert(!before.resting && before.xp==s.xp && before.again==s.again && before.Pack()==s.Pack());
        for(const char* odd:{" 1"," 1 999"," 1 -5"," 7 2"," x y"}) { Saga u; u.Unpack(old+odd); u.Rest(false,g); assert(!u.resting && u.xp==s.xp); }
    }
    std::printf("  put aside and taken up again at %d goals, %d times with getting in first\n",int(rested.size()),again);
    Saga fresh; fresh.Unpack("rubbish"); assert(fresh.xp==0 && fresh.Next()==0);
    for(const Prize& p:Prizes()) assert(s.Owns(p) && (p.level==1)==fresh.Owns(p));
    std::printf("STORY PASS\n");
}
