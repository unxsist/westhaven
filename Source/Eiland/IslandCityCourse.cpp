// The race through a town: over which crossings it goes stands in the plan; here is the line a driver takes through them.
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <mutex>

namespace island::wijk
{
namespace
{
struct Leg { int street; double from,to; int node; };      // a piece of a street, and the crossing it ends on
struct Mark { double x,y,room; };

// The streets that lead from one crossing of the race to the next. Pieces of the same street are one.
std::vector<Leg> Legs(const Plan& plan,const std::vector<int>& nodes)
{
    std::vector<Leg> out;
    for(size_t k=0;k<nodes.size();k++) {
        const int a=nodes[k],b=nodes[(k+1)%nodes.size()];
        Leg best{-1,0.,0.,b}; double least=1.e9;
        for(const Arm& u:plan.arms) if(u.node==a) for(const Arm& v:plan.arms) if(v.node==b && v.street==u.street && std::abs(u.s-v.s)<least && std::abs(u.s-v.s)>1.) {
            // Nothing of another crossing in between.
            least=std::abs(u.s-v.s); best={u.street,u.s,v.s,b};
        }
        if(best.street<0) continue;
        if(!out.empty() && out.back().street==best.street && std::abs(out.back().to-best.from)<1. && (out.back().to>out.back().from)==(best.to>best.from)) { out.back().to=best.to; out.back().node=b; }
        else out.push_back(best);
    }
    // The beginning may lie in the middle of a street.
    if(out.size()>2 && out.front().street==out.back().street && std::abs(out.back().to-out.front().from)<1. && (out.back().to>out.back().from)==(out.front().to>out.front().from)) { out.front().from=out.back().from; out.pop_back(); }
    return out;
}
Course Drawn(int town)
{
    const Plan& plan=Of(town);
    const std::vector<Leg> legs=Legs(plan,RaceNodes(town));
    if(legs.size()<2) return {};
    std::vector<Mark> all;
    std::vector<const Node*> rings;
    constexpr double Ring=8.6;            // the asphalt round an island
    std::vector<std::vector<Mark>> pieces;
    for(size_t k=0;k<legs.size();k++) {
        const Leg &leg=legs[k],&before=legs[(k+legs.size()-1)%legs.size()];
        const Street& s=plan.streets[size_t(leg.street)];
        const double way=leg.to>leg.from?1.:-1.;
        // Where a corner begins: the sharper the turn, the sooner, or nobody gets round without a stop.
        const auto cut=[&](const Leg& in,const Leg& on) {
            const Node& n=plan.nodes[size_t(in.node)];
            if(n.ring>0.) return n.ring+Ring+9.;
            const Waypoint a=plan.streets[size_t(in.street)].At(in.to-(in.to>in.from?18.:-18.)),b=plan.streets[size_t(on.street)].At(on.from+(on.to>on.from?18.:-18.));
            const double turn=.5*std::abs(std::remainder(std::atan2(b.y-n.y,b.x-n.x)-std::atan2(n.y-a.y,n.x-a.x),6.283185307179586)),c=std::cos(turn);
            return std::max(s.half<6.5?12.5:16.,std::min({26.,10.5*std::sin(turn)/std::max(.05,c*c),2.*(s.half-1.8)/std::max(.05,c*c)}));
        };
        double begin=leg.from+way*cut(before,leg),end=leg.to-way*cut(leg,legs[(k+1)%legs.size()]);
        if((end-begin)*way<3.) begin=end=.5*(begin+end);
        const double far=std::abs(end-begin);
        const int n=std::max(2,int(far/3.));
        std::vector<Mark> marks;
        for(int i=0;i<=n;i++) { const Waypoint q=s.At(begin+(end-begin)*i/n); marks.push_back({q.x,q.y,s.half-1.5}); }
        pieces.push_back(std::move(marks));
    }
    for(const int n:RaceNodes(town)) if(plan.nodes[size_t(n)].ring>0.) rings.push_back(&plan.nodes[size_t(n)]);
    for(size_t k=0;k<pieces.size();k++) {
        const auto &here=pieces[k],&next=pieces[(k+1)%pieces.size()];
        all.insert(all.end(),here.begin(),here.end());
        const Mark a=here.back(),b=next.front();
        const Node& corner=plan.nodes[size_t(legs[k].node)];
        const double room=std::min(a.room,b.room)-.7;
        for(int i=1;i<12;i++) { const double t=i/12.,w=1.-t; all.push_back({a.x*w*w+corner.x*2.*w*t+b.x*t*t,a.y*w*w+corner.y*2.*w*t+b.y*t*t,room}); }
    }
    const int n=int(all.size());
    const auto round=[&] {
        for(Mark& m:all) for(const Node* r:rings) {
            const double least=r->ring+Ring*.5,d=std::hypot(m.x-r->x,m.y-r->y);
            if(d>=least+5.) continue;
            m.room=std::min(m.room,Ring*.5-1.5);
            if(d<least) { m.x=r->x+(m.x-r->x)*least/std::max(.1,d); m.y=r->y+(m.y-r->y)*least/std::max(.1,d); }
        }
    };
    round();
    for(int pass=0;pass<6;pass++) {
        std::vector<Mark> soft=all;
        for(int i=0;i<n;i++) {
            const Mark &a=all[size_t((i+n-1)%n)],&b=all[size_t((i+1)%n)];
            Mark& m=soft[size_t(i)];
            m.x=.5*m.x+.25*(a.x+b.x); m.y=.5*m.y+.25*(a.y+b.y); m.room=std::min({m.room,a.room+.4,b.room+.4});
        }
        all=soft;
        if(pass<5) round();
    }
    // In a sharp corner the line comes near the inside: there they keep to it, so that no wheel gets far up the pavement.
    for(int i=0;i<n;i++) {
        Mark& m=all[size_t(i)]; const Mark &p=all[size_t((i+n-1)%n)],&q=all[size_t((i+1)%n)];
        const double d=std::max(1.e-6,std::hypot(q.x-p.x,q.y-p.y)),nx=-(q.y-p.y)/d,ny=(q.x-p.x)/d;
        for(;m.room>1.;m.room-=.2) if(std::max(Clear(plan,m.x+nx*(m.room+1.),m.y+ny*(m.room+1.)),Clear(plan,m.x-nx*(m.room+1.),m.y-ny*(m.room+1.)))<-2.6) break;
    }
    for(int pass=0;pass<4;pass++) for(int i=0;i<n;i++) all[size_t(i)].room=std::min({all[size_t(i)].room,all[size_t((i+1)%n)].room+.5,all[size_t((i+n-1)%n)].room+.5});
    Course out;
    // From the start on: a straight piece of a wide street.
    size_t first=0; double best=1.e9;
    for(size_t i=0;i<all.size();i++) {
        double turn=0.;
        for(int d=-14;d<18;d+=4) {
            const auto of=[&](int k) -> const Mark& { return all[size_t((int(i)+k+2*n)%n)]; };
            const Mark &p=of(d),&q=of(d+4),&r=of(d+8);
            turn+=std::abs(std::remainder(std::atan2(r.y-q.y,r.x-q.x)-std::atan2(q.y-p.y,q.x-p.x),6.283185307179586));
        }
        double close=0.;
        for(const Node& c:plan.nodes) close=std::max(close,45.-std::hypot(c.x-all[i].x,c.y-all[i].y));
        const double cost=turn*4.+close*.03-all[i].room*.12+std::hypot(all[i].x-plan.x,all[i].y-plan.y)*.0012;
        if(cost<best) { best=cost; first=i; }
    }
    std::rotate(all.begin(),all.begin()+long(first),all.end());
    for(const Mark& m:all) { double lift=Level(m.x,m.y); Deck(m.x,m.y,lift); out.line.push_back({m.x,m.y,lift}); out.room.push_back(m.room); }
    return out;
}
struct Race { std::once_flag once; Course course; RacePlace place; };
Race& Of_(int town)
{
    static std::vector<Race> all(static_cast<size_t>(Towns()));
    Race& r=all[size_t(std::clamp(town,0,Towns()-1))];
    std::call_once(r.once,[&] {
        r.course=Drawn(town);
        if(r.course.line.size()<3) return;
        const Waypoint a=r.course.line[0],b=r.course.line[2];
        r.place.line=a; r.place.yaw=std::atan2(b.y-a.y,b.x-a.x);
        // He stands beside it, on the pavement to the right, and steps up to the ring.
        const Plan& plan=Of(town);
        const Near n=Nearest(plan,a.x,a.y,30.,false,false);
        const double off=n.street<0?8.:plan.streets[size_t(n.street)].half+1.4,back=6.;
        const double x=a.x-std::cos(r.place.yaw)*back-std::sin(r.place.yaw)*off,y=a.y-std::sin(r.place.yaw)*back+std::cos(r.place.yaw)*off;
        r.place.ring={x,y,Level(x,y)};
    });
    return r;
}
}

Course RaceCourse(int town) { return Of_(town).course; }
const RacePlace& RaceStart(int town) { return Of_(town).place; }
}
