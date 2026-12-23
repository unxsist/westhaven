// The same traffic for two games: what the leader tells, and what the other one makes of it. See IslandSamenVerkeer.h.
#include "IslandSamenVerkeer.h"
#include "IslandSim.h"
#include "IslandCrash.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Often=1./15.;                     // between two messages of the leader
constexpr size_t OneCar=11,OneWreck=17,MostWrecks=12;
constexpr double Close=140.;                       // cars so near to somebody are in every message, the others take turns
constexpr double Dark=9000.;                       // who is not on the island for a while is put there

double Turns(double a) { return std::remainder(a,6.283185307179586); }
Pose Between(const Pose& a,const Pose& b,double k)
{
    Pose p=b; p.x=a.x+(b.x-a.x)*k; p.y=a.y+(b.y-a.y)*k; p.z=a.z+(b.z-a.z)*k;
    p.yaw=Turns(a.yaw+Turns(b.yaw-a.yaw)*k); p.pitch=a.pitch+Turns(b.pitch-a.pitch)*k; p.bank=Turns(a.bank+Turns(b.bank-a.bank)*k);
    return p;
}
// Would he see it if something changed there? What lies further away than this changes in time: at forty metres a second he needs three seconds from the edge of what is told to here.
constexpr double Sight=305.;
bool Sees(const Verkeer::Eye& e,const Pose& p)
{
    const double dx=p.x-e.x,dy=p.y-e.y,far=std::hypot(dx,dy);
    if(far<22.) return true;
    if(far>Sight) return false;
    return std::abs(Turns(std::atan2(dy,dx)-e.yaw))<e.half+6./far+.06;
}
}

bool Verkeer::Mine(const Game& g,int car) const
{
    for(const Loose& l:g.crash.loose) if(l.owner==Owner::Driver && l.id==car) return true;
    return false;
}

void Verkeer::Alone(RoadNetwork& r)
{
    r.others.clear(); r.afoot=true;
    if(leader>=0 || follows || !wrecks.empty() || !post.empty()) {
        for(const Wreck& w:wrecks) if(w.car<int(r.Cars().size()) && r.Cars()[size_t(w.car)].loose && !r.Return(w.car)) r.Respawn(w.car,was);
        const Pose here=was; const uint32_t s=stamp; const size_t n=stamped; *this=Verkeer(); was=here; stamp=s; stamped=n;
    }
}

// Everything that sails, flies and walks by the clock is in the same place on both screens as soon as the clocks agree. Nobody's clock ever goes back.
void Verkeer::Clock(Game& g,double dt)
{
    const Words& w=g.words; double best=0.;
    for(int i=0;i<Words::Friends;i++) if(w.There(i) && w.See(Topic::Verkeer,i)) best=std::max(best,ahead[i]-(g.time-w.clock));
    if(!(best>.001) || best>4.e5) return;
    if(best>.4) { if(!g.Hauled() && g.riding<0) g.time+=best; }
    else g.time+=std::min(best,dt*.1);
}

void Verkeer::Step(Game& g,RoadNetwork& r,const std::vector<Friend>& all,const Eye& eye,double dt,bool stands)
{
    const Words& w=g.words; const Pose& me=g.Player();
    if(!w.on) { Alone(r); was=me; return; }
    if(stamped!=r.Cars().size()) { stamped=r.Cars().size(); stamp=r.Stamp(); }
    leapt=std::hypot(me.x-was.x,me.y-was.y)>60.?1.6:std::max(0.,leapt-dt); was=me;
    // Behind a menu his streets stand still. Nobody goes along with that; and when he comes back everything may be somewhere else.
    if(stands) stood+=dt; else { if(stood>2.) leapt=std::max(leapt,.8); stood=0.; }
    r.lamps=w.clock-r.Clock(); r.afoot=g.company.host<0;
    r.others.clear();
    for(const Friend& f:all) if(f.road && f.host<0) r.others.push_back({f.p,f.halfL,f.halfW,f.foot});
    // Who leads here, and does somebody go along with him?
    const int then=leader; leader=-1; bool one=false;
    const auto far=[&](const Friend& f) { return std::abs(f.p.z-me.z)>160.?1e9:std::hypot(f.p.x-me.x,f.p.y-me.y); };
    if(g.company.host>=0) leader=g.company.host;
    else for(const Friend& f:all) if(f.host<0 && f.who<w.me && far(f)<(f.who==then?Parts:Joins) && (leader<0 || f.who<leader)) leader=f.who;
    if(leader<0 || g.company.host<0) for(const Friend& f:all) one|=f.host==w.me || (f.host<0 && f.who>w.me && far(f)<(follows?Parts:Joins)+20.);
    follows=one && !stands;
    if(leader!=then) { leading=0.; std::fill(known.begin(),known.end(),-9.); }
    if(leader>=0) leading+=dt;
    Clock(g,dt);
    Breaks(g);
    Hear(g,r,eye,dt);
    Tell(g,r,all);
}

// What fell or went off in the last step is told once; and what a friend tells falls here in the next one.
void Verkeer::Breaks(Game& g)
{
    Words& w=g.words; Crash& c=g.crash; const Pose& me=g.Player();
    if(broke<0) { broke=c.broken; blew=c.blasts; }
    if(c.broken!=broke || c.blasts!=blew) {
        Bag b; int n=0;
        for(const Happening& h:c.events) {
            const bool bang=h.type==Happening::Blast; if((!bang && h.type!=Happening::Break) || n>=40) continue;
            if(bang?w.clock-boom<1.5 && std::hypot(h.x-boomX,h.y-boomY)<4.:std::find(echo.begin(),echo.end(),h.id)!=echo.end()) continue;
            if(!bang && (h.id<0 || h.id>0xffffff)) continue;
            b.Byte(bang?1u:0u).Byte(uint32_t(h.id)).Two(uint32_t(h.id)>>8).Fix(h.x,.01,3).Fix(h.y,.01,3).Fix(h.z,.01,3).Fix(h.nx,.01,1).Fix(h.ny,.01,1).Fix(std::min(h.power,300.),.01,2); ++n;
        }
        if(n) w.Tell(Topic::Verkeer,b.bytes);
        broke=c.broken; blew=c.blasts; echo.clear();
    }
    for(Words::Word m;w.Take(Topic::Verkeer,m);) for(Unbag u(m.bytes);u.ok && u.at<m.bytes.size();) {
        Happening h; const uint32_t sort=u.Byte(),low=u.Byte(); h.id=int(low|u.Two()<<8); h.x=u.Fix(.01,3); h.y=u.Fix(.01,3); h.z=u.Fix(.01,3); h.nx=u.Fix(.01,1); h.ny=u.Fix(.01,1); h.power=u.Fix(.01,2);
        if(!u.ok || sort>1u || std::hypot(h.x-me.x,h.y-me.y)>450. || !(h.power>=0.) || c.later.size()>80) continue;
        if(sort==1u) { h.type=Happening::Blast; h.power=std::min(h.power,4.); boom=w.clock; boomX=h.x; boomY=h.y; }
        else { h.type=Happening::Break; h.power=std::min(h.power,38.); if(h.id>=int(c.frails.size()) || std::hypot(c.frails[size_t(h.id)].x-h.x,c.frails[size_t(h.id)].y-h.y)>.6) continue; echo.push_back(h.id); }
        c.later.push_back(h);
    }
}

void Verkeer::Tell(Game& g,RoadNetwork& r,const std::vector<Friend>& all)
{
    Words& w=g.words; const Pose& me=g.Player();
    // What he knocked over himself, as long as it is not in its lane again.
    std::vector<int> mine;
    for(const Loose& l:g.crash.loose) if(l.owner==Owner::Driver && mine.size()<MostWrecks) mine.push_back(l.id);
    const auto near=[&](const Pose& p) { if(std::abs(p.x-me.x)<Close && std::abs(p.y-me.y)<Close) return true; for(const Friend& f:all) if(std::abs(f.p.x-p.x)<Close && std::abs(f.p.y-p.y)<Close) return true; return false; };
    const auto& cars=r.Cars(); const int n=int(cars.size());
    for(int i:mine) if(std::find(pushed.begin(),pushed.end(),i)==pushed.end()) pushed.push_back(i);
    // One that drives again, all the way into its lane: only then do the others take it over.
    for(size_t k=0;k<pushed.size();) { const int i=pushed[k]; if(std::find(mine.begin(),mine.end(),i)!=mine.end()) { ++k; continue; } if(i<n && !cars[size_t(i)].loose && r.Steers(i) && !r.Guided(i) && mine.size()<MostWrecks) { mine.push_back(i); ++k; } else pushed.erase(pushed.begin()+long(k)); }
    if(leader<0) for(int i=0;i<n && mine.size()<MostWrecks;i++) if(!cars[size_t(i)].loose && r.Steers(i) && !r.Guided(i) && near(cars[size_t(i)].p) && std::find(mine.begin(),mine.end(),i)==mine.end()) mine.push_back(i);
    const bool busy=follows || !mine.empty();
    if(w.clock<next && next<w.clock+1.) return;
    next=w.clock+(busy?Often:.5);
    Bag b; b.Two(stamp&0xffffu).Fix(g.time-w.clock,.001,4).Byte(follows?1u:0u);
    if(follows) b.Fix(me.x,.01,3).Fix(me.y,.01,3);
    b.Byte(uint32_t(mine.size()));
    for(int i:mine) { const Pose& p=cars[size_t(i)].p; b.Two(uint32_t(i)).Fix(p.x,.01,3).Fix(p.y,.01,3).Fix(p.z,.01,3).Fix(Turns(p.yaw),.0002,2).Fix(Turns(p.pitch),.0002,2).Fix(Turns(p.bank),.0002,2); }
    if(follows) {
        const auto one=[&](int i) {
            RoadNetwork::Place at; if(!r.Tells(i,at)) return;
            b.Two(uint32_t(i)).Two(uint32_t(at.path)).Two(uint32_t(std::clamp(at.s,0.,1310.)/.02+.5)).Fix(at.speed,.01,2).Fix(at.e,.05,1).Fix(at.slope,.01,1).Byte(uint32_t(std::min(30,r.Nth(at.path,at.next)+1))|(at.honks?32u:0u)|(at.winks?64u:0u));
        };
        static thread_local std::vector<int> rest; rest.clear();
        const size_t room=Words::Longest-OneCar;
        for(int i=0;i<n;i++) {
            const Pose& p=cars[size_t(i)].p; const double dx=p.x-me.x,dy=p.y-me.y;
            if(cars[size_t(i)].loose || dx*dx+dy*dy>Told*Told) continue;
            if(near(p) && b.bytes.size()+25*OneCar<=room) one(i); else rest.push_back(i);
        }
        if(!rest.empty()) for(size_t k=0;k<rest.size() && b.bytes.size()<=room;k++) one(rest[round++%rest.size()]);
    }
    w.Show(Topic::Verkeer,b.bytes);
}

void Verkeer::Hear(Game& g,RoadNetwork& r,const Eye& eye,double dt)
{
    const Words& w=g.words;
    if(known.size()!=r.Cars().size()) known.assign(r.Cars().size(),-9.);
    for(int i=0;i<Words::Friends;i++) if(const auto* s=w.See(Topic::Verkeer,i); s && s->at!=seen[i]) {
        seen[i]=s->at; if(post.size()>=200) post.pop_front();
        post.push_back({i,s->at,s->bytes});
    }
    // What came is shown when its moment is there: as late as the friend himself is.
    for(size_t i=0;i<post.size();) {
        const double when=w.clock-w.Behind(post[i].who); if(post[i].at>when) { ++i; continue; }
        const Post p=std::move(post[i]); post.erase(post.begin()+long(i));
        if(when-p.at<2.) Read(g,r,eye,p,when-p.at);
    }
    Wrecks(r,w);
    // Who is here and not over there goes away, where he does not see it.
    if((sweep-=dt)<=0. && leader>=0 && leading>(leapt>0.?.6:1.5)) {
        sweep=leapt>0.?.1:.3; int most=leapt>0.?40:8; const auto& cars=r.Cars();
        for(int i=0;i<int(cars.size()) && most>0;i++) {
            const Pose& p=cars[size_t(i)].p;
            if(cars[size_t(i)].loose || r.Guided(i) || w.clock-known[size_t(i)]<1.3 || std::hypot(p.x-x,p.y-y)>Told-30.) continue;
            if(leapt<=0. && Sees(eye,p)) continue;
            r.Away(i,x,y,Told+15.); --most; ++strange;
        }
    }
    led=0; if(leader>=0) for(int i=0;i<int(r.Cars().size());i++) led+=r.Guided(i) && !r.Cars()[size_t(i)].loose;
}

void Verkeer::Read(Game& g,RoadNetwork& r,const Eye& eye,const Post& p,double late)
{
    Unbag u(p.bytes); const uint32_t same=u.Two(); const double before=u.Fix(.001,4); const uint32_t flags=u.Byte(); if(!u.ok) return;
    ahead[p.who]=before; ++heard;
    if(same!=(stamp&0xffffu)) return;             // another island: his cars are not these
    const bool leads=p.who==leader && (flags&1u);
    double cx=0.,cy=0.; if(flags&1u) { cx=u.Fix(.01,3); cy=u.Fix(.01,3); }
    if(leads) { x=cx; y=cy; }
    const int many=int(r.Cars().size()); const double now=g.words.clock;
    const int wrecked=int(u.Byte());
    for(int k=0;k<wrecked && u.ok;k++) {
        const int car=int(u.Two()); Pose at; at.x=u.Fix(.01,3); at.y=u.Fix(.01,3); at.z=u.Fix(.01,3); at.yaw=u.Fix(.0002,2); at.pitch=u.Fix(.0002,2); at.bank=u.Fix(.0002,2);
        if(!u.ok || car>=many || k>=int(MostWrecks) || Mine(g,car)) continue;
        if(std::hypot(at.x-was.x,at.y-was.y)>2.*Told || std::abs(at.z-was.z)>400.) continue;      // too far away to matter here, or nonsense
        known[size_t(car)]=now;
        auto it=std::find_if(wrecks.begin(),wrecks.end(),[&](const Wreck& one) { return one.car==car; });
        if(it==wrecks.end()) {
            const Driver& c=r.Cars()[size_t(car)];
            // One that lies somewhere else here, or that he would see come out of nowhere: not now.
            if(c.p.x>Dark-1000. || wrecks.size()>=24 || (std::hypot(c.p.x-at.x,c.p.y-at.y)>12. && leapt<=0. && Sees(eye,at))) continue;
            r.Frees(car); r.Leave(car); if(!c.loose) continue;
            Wreck one; one.car=car; one.by=p.who; one.from=one.now=std::hypot(c.p.x-at.x,c.p.y-at.y)>12.?at:c.p; one.to=at; one.at=p.at; wrecks.push_back(one);
            bangs.push_back(at); if(bangs.size()>8) bangs.erase(bangs.begin());
        } else if(it->by==p.who || now-it->at>.5) { if(p.at>it->at+.01) it->speed=std::hypot(at.x-it->to.x,at.y-it->to.y)/(p.at-it->at); it->by=p.who; it->from=it->now; it->to=at; it->at=p.at; }
    }
    while(leads && u.ok && u.at<p.bytes.size()) {
        RoadNetwork::Place at; const int car=int(u.Two()); at.path=int(u.Two()); at.s=u.Two()*.02; at.speed=u.Fix(.01,2); at.e=u.Fix(.05,1); at.slope=u.Fix(.01,1); const uint32_t more=u.Byte();
        if(!u.ok || car>=many) break;
        at.next=r.Turn(at.path,int(more&31u)-1); at.honks=more&32u; at.winks=more&64u;
        known[size_t(car)]=now;
        const Driver& c=r.Cars()[size_t(car)];
        if(c.loose) {
            // It drives again over there, and lies here because of a friend.
            if(auto it=std::find_if(wrecks.begin(),wrecks.end(),[&](const Wreck& one) { return one.car==car; });it!=wrecks.end() && p.at>it->at && r.Lands(car,at)) wrecks.erase(it);
            continue;
        }
        Pose there; const bool leaps=leapt>0. || (r.Stands(at,there) && !Sees(eye,there) && !Sees(eye,c.p));
        // Somebody else still stands there, one who belongs elsewhere himself. Unseen he goes, or two who want each other's place would wait for ever.
        if(!r.Heeds(car,at,late,leaps) && leaps && r.inWay>=0) if(const int other=r.inWay; other<many && (leapt>0. || !Sees(eye,r.Cars()[size_t(other)].p))) { r.Away(other,x,y,Told+15.); r.Heeds(car,at,late,leaps); }
    }
}

void Verkeer::Wrecks(RoadNetwork& r,const Words& w)
{
    for(size_t i=0;i<wrecks.size();) {
        Wreck& one=wrecks[i]; const double when=w.clock-w.Behind(one.by), k=std::clamp((when-one.at)/(Often*1.1),0.,1.);
        if(one.car>=int(r.Cars().size()) || !r.Cars()[size_t(one.car)].loose) { wrecks.erase(wrecks.begin()+long(i)); continue; }
        one.now=Between(one.from,one.to,k); one.now.speed=0.;
        r.Car(one.car).p=one.now;
        // Nothing more about it: he drives on from where he is, and if there is no room, later or somewhere else.
        if(when-one.at>.45 && w.clock>one.tried) {
            one.tried=w.clock+.4;
            const bool back=r.Slips(one.car,one.speed) || r.Return(one.car); if(!back && when-one.at>6.) r.Respawn(one.car,was);
            if(back || when-one.at>6.) { wrecks.erase(wrecks.begin()+long(i)); continue; }
        }
        ++i;
    }
}
}
