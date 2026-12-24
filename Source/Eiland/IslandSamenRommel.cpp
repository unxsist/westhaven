// What lies about, the same in every game: see IslandSamenRommel.h.
#include "IslandSim.h"
#include "IslandSamenRommel.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Often=1./15.,Reaches=85.;          // between two messages; and so far away he still looks after what he pushed
constexpr size_t OneThing=22;
// Not the football (it is told with where he is himself), nothing that hangs on a chain, and nothing out of a toy box.
bool Counts(const Prop& p) { return p.kind!=Toy::Football && !p.mine && !p.gone && !p.held && p.body>=0; }
// The same thing over there? What it is and where it belongs: a world with one crate more would otherwise throw another one.
uint32_t Sign(const Prop& p) { return (uint32_t(p.kind)*37u+uint32_t(int(std::floor(p.hx+.5)))*7u+uint32_t(int(std::floor(p.hy+.5)))*13u)&255u; }
}

void Rommel::Step(Game& g,double dt)
{
    if(!g.words.on) { if(!mine.empty()) *this=Rommel(); return; }
    if(mine.size()!=g.props.size()) mine.resize(g.props.size(),-9.);
    Hear(g,dt); Tell(g);
}

void Rommel::Tell(Game& g)
{
    Words& w=g.words; if(w.clock<next && next<w.clock+1.) return;
    next=w.clock+Often; tells=0; if(g.company.Busy()) return;       // who rides along pushes nothing: that is what his friend does
    const Pose& me=g.Player(); const double own=g.active==Foot?0.:g.Ride().length*.5;
    static thread_local std::vector<int> all; all.clear();
    for(size_t i=0;i<g.props.size() && i<32768u;i++) {
        const Prop& p=g.props[i]; if(!p.awake && w.clock-mine[i]>1.) continue;
        if(!Counts(p) || p.z<-150.) continue;
        const body::Body& b=g.bodies.bodies[size_t(p.body)];
        if(p.awake?!b.touched:false) continue;
        const double far=std::hypot(p.x-me.x,p.y-me.y,p.z-me.z)-own; if(far>Reaches || g.company.Near(p.x,p.y,p.z)<far) continue;
        // Something that a friend moves here is not his own, unless he touches it now.
        if(far>1.5 && w.clock-mine[i]>.5 && std::any_of(goes.begin(),goes.end(),[&](const Goes& o) { return o.id==int(i); })) continue;
        if(p.awake) mine[i]=w.clock;
        all.push_back(int(i));
    }
    if(all.empty()) return;
    Bag b; const size_t most=Words::Longest/OneThing;
    for(size_t k=0;k<all.size() && k<most;k++) {
        const int i=all[(all.size()>most?round++:k)%all.size()]; const Prop& p=g.props[size_t(i)]; const body::Body& o=g.bodies.bodies[size_t(p.body)];
        b.Two(uint32_t(i)|(p.awake?0u:0x8000u)).Byte(Sign(p)).Fix(o.x.x,.01,3).Fix(o.x.y,.01,3).Fix(o.x.z,.01,3).Fix(o.v.x,.02,2).Fix(o.v.y,.02,2).Fix(o.v.z,.02,2).Fix(o.q.x,.0079,1).Fix(o.q.y,.0079,1).Fix(o.q.z,.0079,1).Fix(o.q.w,.0079,1); ++tells;
    }
    w.Show(Topic::Rommel,b.bytes);
}

void Rommel::Hear(Game& g,double dt)
{
    const Words& w=g.words; const Pose& me=g.Player();
    for(int i=0;i<Words::Friends;i++) if(const auto* s=w.See(Topic::Rommel,i); s && s->at!=seen[i]) { seen[i]=s->at; if(post.size()>=100) post.pop_front(); post.push_back({i,s->at,s->bytes}); }
    for(size_t k=0;k<post.size();) {
        const double when=w.clock-w.Behind(post[k].who); if(post[k].at>when) { ++k; continue; }
        const Post p=std::move(post[k]); post.erase(post.begin()+long(k)); if(when-p.at>1.) continue;
        for(Unbag u(p.bytes);u.ok && u.at<p.bytes.size();) {
            Goes o; const uint32_t id=u.Two(),sign=u.Byte(); o.id=int(id&0x7fffu); o.rests=id>>15&1u; o.who=p.who; o.at=p.at;
            o.x.x=u.Fix(.01,3); o.x.y=u.Fix(.01,3); o.x.z=u.Fix(.01,3); o.v.x=u.Fix(.02,2); o.v.y=u.Fix(.02,2); o.v.z=u.Fix(.02,2); o.q.x=u.Fix(.0079,1); o.q.y=u.Fix(.0079,1); o.q.z=u.Fix(.0079,1); o.q.w=u.Fix(.0079,1);
            const double q=std::sqrt(o.q.x*o.q.x+o.q.y*o.q.y+o.q.z*o.q.z+o.q.w*o.q.w);
            if(!u.ok || q<.5 || size_t(o.id)>=g.props.size() || !Counts(g.props[size_t(o.id)]) || Sign(g.props[size_t(o.id)])!=sign) continue;
            o.q={o.q.x/q,o.q.y/q,o.q.z/q,o.q.w/q}; const Prop& t=g.props[size_t(o.id)];
            if(std::hypot(o.x.x-t.hx,o.x.y-t.hy)>900. || std::abs(o.x.z-t.hz)>400. || t.z<-150.) continue;
            if(w.clock-mine[size_t(o.id)]<.4) continue;       // it is with him
            const auto it=std::find_if(goes.begin(),goes.end(),[&](const Goes& e) { return e.id==o.id; });
            if(it!=goes.end()) *it=o; else if(goes.size()<240) goes.push_back(o);
        }
    }
    moves=0;
    for(size_t k=0;k<goes.size();) {
        const Goes& o=goes[k]; Prop& t=g.props[size_t(o.id)]; const double late=w.clock-w.Behind(o.who)-o.at;
        if(late>.6 || !Counts(t) || w.clock-mine[size_t(o.id)]<.2) { goes[k]=goes.back(); goes.pop_back(); continue; }
        body::Body& b=g.bodies.bodies[size_t(t.body)]; const double ahead=o.rests?0.:std::clamp(late,0.,.12);
        const body::Vec to=o.x+o.v*ahead-b.x; const double off=body::Size(to);
        body::Quat d=o.q*body::Quat{-b.q.x,-b.q.y,-b.q.z,b.q.w}; if(d.w<0.) d={-d.x,-d.y,-d.z,-d.w};
        const double half=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z),angle=2.*std::atan2(half,d.w);
        const bool there=off<.03 && angle<.05;
        if(o.rests && there) { if(!b.awake || late>.25) { goes[k]=goes.back(); goes.pop_back(); continue; } }
        if(!b.awake && !there) g.bodies.Wake(t.body);
        const double far=std::hypot(b.x.x-me.x,b.x.y-me.y);
        if(off>30. || (off>1.5 && far>120.)) { b.Place(o.x,o.q); b.v=o.v; b.w={}; g.bodies.Moved(t.body); }
        else if(b.awake) {
            // Drawn there within a tenth of a second, so that it flies and rolls, and never jumps.
            // Further away (a few messages got lost in a row) it hurries, no faster than something that was hit hard.
            const double pull=std::min(1.,dt*30.),haste=std::min(9.,25./std::max(off,.1)),turn=half>1e-6?std::min(14.,angle*9.)/half:0.;
            b.v+=(o.v+to*haste-b.v)*pull; b.w+=(body::Vec{d.x*turn,d.y*turn,d.z*turn}-b.w)*pull;
        }
        b.touched=true; t.rest=0.; ++moves; ++k;
    }
}
}
