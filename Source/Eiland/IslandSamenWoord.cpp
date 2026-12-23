// What everybody's own things say to each other, onto the line and off it. See IslandSamenWoord.h.
#include "IslandSamenWoord.h"
#include "IslandSamen.h"

namespace island
{
void Carry(Words& w,samen::Link& l,double now)
{
    if(!l.In()) { if(w.me>=0) w.Alone(); l.sights.clear(); return; }
    const double then=w.clock; w.me=l.slot; w.clock=l.Clock(now)*.001; if(w.clock>then && w.clock<then+.5) w.Creeps(w.clock-then);
    uint8_t who=0; for(int i=0;i<samen::Most;i++) if(l.friends[size_t(i)].here) who|=uint8_t(1u<<i);
    for(int i=0;i<Words::Friends;i++) if((w.who>>i&1u) && !(who>>i&1u)) { w.Gone(i); w.half[size_t(i)]={}; }
    w.who=who; w.on=who!=0;
    // In: a long one comes in pieces, one after another. Whoever comes in halfway one has only its tail, and that is nothing.
    for(const samen::Event& e:l.news) {
        if(e.say==samen::Say::Gone && e.from<samen::Most) { w.half[e.from]={}; w.Gone(int(e.from)); }
        if(e.say!=samen::Say::Word || e.from>=samen::Most || int(e.from)==l.slot || e.k>=int(Topic::Count)) continue;
        auto& h=w.half[e.from];
        if(e.m&1u) h={Topic(e.k),int(e.from),{}};
        if(h.topic!=Topic(e.k) || h.bytes.size()+e.text.size()>Words::Longest) { h={}; continue; }
        h.bytes+=e.text;
        if(e.m&2u) { w.Heard(h.topic,h.who,std::move(h.bytes)); h={}; }
    }
    for(auto& s:l.sights) w.Saw(Topic(s.topic<int(Topic::Count)?s.topic:0),s.from,double(s.at)*.001,std::move(s.text));
    l.sights.clear();
    // Out, as much as the line takes now; the rest waits.
    while(!w.out.empty()) {
        const auto& o=w.out.front(); const size_t left=o.bytes.size()-w.gone, n=left<size_t(samen::Piece1)?left:size_t(samen::Piece1);
        samen::Event e; e.say=samen::Say::Word; e.k=uint8_t(o.topic); e.m=uint8_t((w.gone?0u:1u)|(n==left?2u:0u)); e.to=uint8_t(o.who>=0 && o.who<samen::Most?o.who:samen::Everybody); e.text=o.bytes.substr(w.gone,n);
        if(o.who<0 || w.There(o.who)) if(!l.Tell(e)) break;
        w.gone+=n; if(n==left) { w.out.pop_front(); w.gone=0; }
    }
    if(w.fresh) for(int t=1;t<int(Topic::Count);t++) if(w.fresh>>t&1u) l.Show(t,std::move(w.shows[size_t(t)]));
    w.fresh=0;
}
}
