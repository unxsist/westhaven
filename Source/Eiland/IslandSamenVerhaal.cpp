// The story for two, and one call for both. See IslandSamenVerhaal.h.
#include "IslandSamenVerhaal.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace samen
{
Share ShareOf(Do what)
{
    switch(what) {
    case Do::Rings: case Do::Gather: return Share::Halves;
    case Do::Smash: return Share::Sum;
    case Do::Race: return Share::Race;
    case Do::Rescue: return Share::Alarm;
    case Do::Follow: return Share::Along;
    default: return Share::Either;
    }
}
bool Beside(Do what)
{
    switch(what) {
    case Do::Race: case Do::Dive: case Do::Swim: case Do::Rocket: case Do::Orbit: case Do::Party: case Do::Wait: case Do::Drive: return false;
    default: return true;
    }
}
int Finished(const Saga& s) { int n=0; for(int k:s.again) n+=k; return n; }

Duet::Word Duet::Of(const Saga& s)
{
    Word w; w.quest=s.quest; if(w.quest<0) return w;
    w.goal=s.goal; w.told=s.Listened();
    for(size_t i=0;i<s.got.size() && i<32;i++) if(s.got[i]) w.got|=1u<<i;
    if(const Goal* now=s.Now(); now && ShareOf(now->what)==Share::Sum) w.count=s.count;
    return w;
}
void Duet::Say1(const Saga& s,Means what)
{
    const Word w=what==Over || what==Stops?last:Of(s);
    if(w.quest<0) return;
    Event e; e.say=Say::Tale; e.k=uint8_t(w.quest+1); e.m=uint8_t(std::clamp(w.goal,0,250)); e.n=w.got; e.a=std::min(w.count,30000); e.b=0.; e.c=double(int(what)+(w.told?8:0));
    if(out.size()<64) out.push_back(e);
}

void Duet::Join(Saga& s,Game& g)
{
    if(offer<0) return;
    if(crew && s.quest>=0 && s.quest!=offer) Leave(s,g);
    s.Share(offer,begins,g); crew=uint8_t(1u<<from); offer=from=-1; ahead=s.goal; waits=0.; rest=-1.; theirs.fill(0);
    last=Of(s); finished=Finished(s); known=true;
    Say1(s,Joins);
}
void Duet::Leave(Saga& s,Game& g)
{
    if(s.quest>=0) Say1(s,Stops);
    crew=bond=0; s.others=0; s.Stop(); s.Unshare(g); last=Of(s); rest=-1.;
}

// The mission he was in is over, or he went off to do something else.
void Duet::Ends(Saga& s,Game& g)
{
    (void)g;
    const int total=Finished(s); const bool done=total>finished;
    Say1(s,done?Over:Stops);                       // about the one of before
    if(crew) { with+=done; bond=done?crew:uint8_t(0); }
    crew=0; s.others=0; theirs.fill(0); ahead=0; finished=total;
    rest=s.shared?done?7.:.2:-1.;                  // first the fireworks, then his own story goes on
}

void Duet::Step(Saga& s,Game& g,double dt,bool talking,bool racing,uint8_t here)
{
    if(!known) { last=Of(s); finished=Finished(s); known=true; if(last.quest>=0) again=0.; }
    crew&=here; bond&=here; if(!crew) s.others=0;
    if(from>=0 && !(here>>from&1u)) No();
    if(offer>=0) {
        age+=dt;
        // On the sofa, or right after a mission together, the next one is for both without a question.
        const bool idle=s.quest<0 && !racing && !g.Hauled() && !g.space.Busy();
        if(idle && age>.6 && (couch || bond>>from&1u)) Join(s,g);
        else if(age>30.) No();
    }
    // Somebody got on with it, so he did too. A race he rides to its end, and whoever is speaking may say so.
    if(s.quest>=0 && s.quest==last.quest && crew && ahead>s.goal) {
        const Goal* now=s.Now(); waits+=dt;
        const bool ready=now->what==Do::Race?!racing:now->what==Do::Talk?!talking || waits>5.:true;
        if(ready) { s.Along(ahead,g); waits=0.; }
    } else waits=0.;
    Word now=Of(s);
    if(now.quest!=last.quest) {
        if(last.quest>=0) Ends(s,g);
        last=now; ahead=now.goal;
        if(now.quest>=0) { rest=-1.; if(here) Say1(s,Asks); }
    } else if(!(now==last) && now.quest>=0) {
        last=now; ahead=std::max(ahead,now.goal);
        if(here) Say1(s,Tells);
    }
    // Whoever comes in while he is busy with it is asked too, and whoever has not answered hears it once more after a while.
    again-=dt;
    if(last.quest>=0 && (here&~crew) && again<=0.) { again=12.; Say1(s,Asks); }
    if(rest>=0. && s.quest<0) { rest-=dt; if(rest<0. && offer<0) s.Unshare(g); else if(rest<0.) rest=1.; }
    s.others=0; if(crew) for(int i=0;i<Most;i++) if(crew>>i&1u) s.others+=theirs[size_t(i)];
}

void Duet::Hears(const Event& e,Saga& s,Game& g)
{
    if(e.say!=Say::Tale || e.from>=Most || !std::isfinite(e.a+e.c)) return;
    const int who=e.from,quest=int(e.k)-1,means=int(e.c)&7,goal=e.m; const bool told=int(e.c)&8;
    if(quest<0 || quest>=int(Quests().size()) || means>int(Stops)) return;
    const auto& q=Quests()[size_t(quest)];
    const bool same=s.quest==quest; const uint8_t bit=uint8_t(1u<<who);
    if(goal>=int(q.goals.size())) return;
    if(means==int(Stops) || means==int(Over)) {
        if(offer==quest && from==who) No();
        if(crew&bit && same) {
            if(means==int(Over)) ahead=int(q.goals.size());
            else { crew&=uint8_t(~bit); theirs[size_t(who)]=0; }
        }
        return;
    }
    if(!same) {
        crew&=uint8_t(~bit); theirs[size_t(who)]=0;
        if(means==int(Asks) || (offer==quest && from==who)) { if(offer!=quest || from!=who) age=0.; offer=quest; from=who; begins=goal; }
        return;
    }
    // The same mission. Whoever says so belongs to it, and he hears where they are.
    if(!(crew&bit)) {
        crew|=bit; s.shared=true; if(offer==quest) No();
        last=Of(s); Say1(s,Tells);
    }
    ahead=std::max(ahead,goal);
    if(goal!=s.goal) { theirs[size_t(who)]=0; return; }
    theirs[size_t(who)]=std::clamp(int(e.a),0,1000);
    if(told) s.Listen();
    if(e.n) s.Take(e.n,g);
}

int Duet::Spot(const Saga& s,double x,double y,double hisX,double hisY) const
{
    const Goal* now=s.Now();
    if(!crew || !now || ShareOf(now->what)!=Share::Halves) return -1;
    if(now->what==Do::Rings) {
        // In a row: whoever is nearest takes the next one, the other the one after that.
        int next[2]={-1,-1},n=0; for(size_t i=0;i<s.got.size() && n<2;i++) if(!s.got[i]) next[n++]=int(i);
        if(n<2) return next[0];
        const Waypoint p=s.Place(size_t(next[0]));
        return std::hypot(p.x-hisX,p.y-hisY)+4.<std::hypot(p.x-x,p.y-y)?next[1]:next[0];
    }
    // Lying about: his own nearest, but not the one his friend is about to have.
    int best=-1,his=-1; double least=1.e18,near=1.e18;
    for(size_t i=0;i<s.got.size();i++) if(!s.got[i]) { const Waypoint p=s.Place(i); const double d=std::hypot(p.x-hisX,p.y-hisY); if(d<near) { near=d; his=int(i); } }
    for(int round=0;round<2 && best<0;round++) for(size_t i=0;i<s.got.size();i++) if(!s.got[i]) {
        const Waypoint p=s.Place(i); const double d=std::hypot(p.x-x,p.y-y);
        if(!round && int(i)==his && near+4.<d) continue;
        if(d<least) { least=d; best=int(i); }
    }
    return best;
}

// ---------------------------------------------------------------- one call for both
void Alarm::Step(Game& g,double dt,uint8_t with)
{
    quiet+=dt; next-=dt;
    Call& c=g.call;
    if(c.theirs && c.stage>0) {
        if(from<0 || (c.stage<4 && (quiet>6. || !(with>>from&1u)))) { g.EndCall(); from=-1; return; }
        // He helps: what he took off the fire goes to whoever has the call, and that comes back as what is left of it.
        const bool fire=g.callFire>=0 && g.callFire<int(g.fires.size()) && StoryAt(c.story).task==Task::Douse;
        if(fire && c.stage<3) { const double now=std::max(0.,g.fires[size_t(g.callFire)].heat); if(g.hose==g.callFire && seen>now) work+=seen-now; seen=now; }
        if(fire && c.stage<3 && work>.004 && next<=0.) {
            next=.15; Event e; e.say=Say::Alarm; e.k=uint8_t(c.stage|int(c.service)<<3|64); e.m=uint8_t(c.story); e.a=work; work=0.; e.to=uint8_t(from);
            if(out.size()<16) out.push_back(e);
        }
        return;
    }
    if(from>=0) from=-1;
    if(!with || c.story<0) { stage=0; return; }
    if(c.stage==0) { stage=0; return; }
    if(c.stage==stage && next>0.) return;
    if(c.stage==4 && stage==4) return;
    next=c.stage==1?.5:.25; stage=c.stage;
    const Pose& p=c.Target();
    Event e; e.say=Say::Alarm; e.k=uint8_t(c.stage|int(c.service)<<3); e.m=uint8_t(c.story); e.n=uint32_t((c.place+1)&255)|uint32_t((c.home+1)&255)<<8|uint32_t(c.medals&15)<<16;
    e.x=p.x; e.y=p.y; e.z=p.z; e.yaw=p.yaw;
    e.a=StoryAt(c.story).task==Task::Douse && g.callFire>=0 && g.callFire<int(g.fires.size())?std::clamp(g.fires[size_t(g.callFire)].heat,0.,1.):c.busy;
    if(out.size()<16) out.push_back(e);
}

void Alarm::Hears(const Event& e,Game& g,uint8_t with)
{
    if(e.say!=Say::Alarm || e.from>=Most || !(with>>e.from&1u)) return;
    const int state=e.k&7,service=e.k>>3&7,story=e.m; Call& c=g.call;
    if(state<1 || state>4 || story>=StoryCount() || service!=int(StoryAt(story).service) || !std::isfinite(e.a)) return;
    if(e.k&64) {
        // A friend sprays along.
        if(!c.theirs && c.stage>0 && c.stage<3 && c.story==story && g.callFire>=0 && g.callFire<int(g.fires.size()) && StoryAt(story).task==Task::Douse) {
            double& heat=g.fires[size_t(g.callFire)].heat; heat-=std::clamp(e.a,0.,.5);
        }
        return;
    }
    // He has a call of his own, and that one is as good; only when both get one at the same moment they take the one of the lower number.
    if(!c.theirs && c.stage>0 && !(c.stage==1 && c.clock<3. && int(e.from)<me)) return;
    if(c.theirs && from>=0 && from!=int(e.from)) return;
    if(state==4 && !(c.theirs && from==int(e.from))) return;            // what was over before he came is no news
    Call his; his.service=Service(service); his.story=story; his.stage=state;
    his.place=int(e.n&255u)-1; his.home=int(e.n>>8&255u)-1; his.medals=std::min(3,int(e.n>>16&15u));
    if(his.place<0 || his.place>=VenueCount() || his.home>=VenueCount()) return;
    his.scene=his.goal=his.guest={e.x,e.y,e.z,e.yaw}; his.busy=std::clamp(e.a,0.,1.); his.aboard=state==3; his.need=1.;
    from=e.from; quiet=0.;
    if(!c.theirs) work=0.;
    g.Theirs(his,std::clamp(e.a,0.,1.)); if(g.callFire>=0 && g.callFire<int(g.fires.size())) seen=std::max(0.,g.fires[size_t(g.callFire)].heat);
}
}
}
