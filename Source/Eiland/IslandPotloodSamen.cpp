// The magic pencil for more than one: what he draws, changes and rides is told to the others in short texts, and theirs is heard.
//   B key sort look x y z   he begins a line            C key what x y z   he goes on at the end of one            D key x,y,z x,y,z   and it goes on
//   L key piece pieces|..   a finished line, as in the save, in pieces of at most 800 letters
//   R key  rubbed out       S key sort  something else   I key seat  he sits in it    O key  and out    G key phase clock  its train is there now
// Every computer weaves the line itself out of the same drawing, so nothing else has to travel. See IslandPotlood.h.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"
#include <cstdio>
#include <cstdlib>

namespace island
{
namespace pen
{
void Pencil::WordLine(const Line& l)
{
    if(!shares) return;
    const std::string all=Written(l); const size_t piece=800,count=std::max<size_t>(1,(all.size()+piece-1)/piece);
    for(size_t k=0;k<count;k++) { char bit[48]; std::snprintf(bit,sizeof bit,"L %x %d %d|",unsigned(l.key),int(k),int(count)); Word(bit+all.substr(k*piece,piece)); }
}

void Pencil::Hello(int)
{
    shares=true;
    for(const Line& l:lines) {
        if(l.open || l.hand.size()<2) continue;
        WordLine(l);
        for(int k=0;k<8;k++) if(l.taken[k]==100) { char bit[32]; std::snprintf(bit,sizeof bit,"I %x %d",unsigned(l.key),k); Word(bit); }
    }
}
void Pencil::Gone(Game& g,int who)
{
    for(Line& l:lines) Sit(l,who,-1);
    // What he was still drawing goes with him; what was finished stays.
    for(size_t k=desk->drafts.size();k-->0;) if(desk->drafts[k].who==who) { const int i=Index(desk->drafts[k].id); const bool more=desk->drafts[k].more; desk->drafts.erase(desk->drafts.begin()+int(k)); if(i>=0 && !more) Erase(g,i); else if(i>=0) Start(lines[size_t(i)].id,lines[size_t(i)].hand,lines[size_t(i)].sort,lines[size_t(i)].look,false,true); }
}

// The dots of his hand a few times a second, and where the trains of his own lines are: the ones with somebody in them every second.
void Pencil::WordTrains(double dt)
{
    desk->quiet+=dt; desk->turn+=dt;
    if(desk->quiet>.12 && !desk->dots.empty()) {
        desk->quiet=0.;
        if(const Line* l=desk->mine<0?nullptr:Find(desk->mine)) { char bit[24]; std::snprintf(bit,sizeof bit,"D %x",unsigned(l->key)); Word(bit+desk->dots.substr(0,860)); }
        desk->dots.clear();
    }
    if(desk->turn<.25 || lines.empty()) return;
    desk->turn=0.;
    const auto say=[&](const Line& l) { char bit[64]; std::snprintf(bit,sizeof bit,"G %x %d %ld %ld",unsigned(l.key),int(l.train.phase),std::lround(l.train.clock*100.),std::lround(shared*100.)); Word(bit); };
    static_assert(Train::Gone==4);
    desk->next=(desk->next+1)%std::max<size_t>(lines.size(),4);
    for(size_t i=0;i<lines.size();i++) {
        const Line& l=lines[i]; if((l.both?(l.key>>12)!=desk->mark:l.owner!=0) || l.open || l.nodes.size()<9 || !Of(l.sort).cars) continue;
        bool full=false; for(int8_t who:l.taken) full=full || who>=0;
        if(i==desk->next || (full && desk->next%4==i%4)) say(l);
    }
}

void Pencil::Heard(Game& g,int who,const std::string& text)
{
    if(text.size()<3 || text.size()>1200 || text[1]!=' ' || who<0 || who>90) return;
    char* p=nullptr; const uint32_t key=uint32_t(std::strtoul(text.c_str()+2,&p,16));
    if(!key || !p) return;
    int index=-1; for(size_t i=0;i<lines.size();i++) if(lines[i].key==key) index=int(i);
    long v[6]={0,0,0,0,0,0}; int n=0;
    if(text[0]!='L' && text[0]!='D') for(char* q=nullptr;n<6 && *p;++n,p=q) { v[n]=std::strtol(p,&q,10); if(q==p) break; }
    const auto at=[&](long x,long y,long z,Raw& r) { r.x=double(x)*.1; r.y=double(y)*.1; r.z=double(z)*.1; return std::abs(r.x)<GridX && std::abs(r.y)<GridY && std::abs(r.z)<2000.; };
    switch(text[0]) {
    case 'B': {
        Raw r; if(index>=0 || n<5 || v[0]<0 || v[0]>=Sorts || !at(v[2],v[3],v[4],r) || int(lines.size())>=Most) return;
        Line l; l.id=++desk->ids; l.key=key; l.owner=who+1; l.sort=Sort(v[0]); l.look=uint8_t(std::abs(v[1])%6); lines.push_back(l);
        Draft d; d.who=who; d.id=l.id; d.key=key; d.x=r.x; d.y=r.y; d.z=r.z; d.live.Begin(l.sort,l.id); d.live.hand.push_back(r); desk->drafts.push_back(d);
        Tell(Did::Begin,r.x,r.y,r.z,l.id);
        break; }
    case 'C': {
        // He goes on at the end of a line that is finished: his own, or mine.
        Raw r; if(index<0 || n<4 || !at(v[1],v[2],v[3],r)) return;
        Line& l=lines[size_t(index)]; if(l.open || l.closed || l.nodes.size()<12 || l.hand.size()<2) return;
        r.what=uint8_t(v[0]==2?2:0);
        if(!l.owner || l.owner!=who+1) l.both=true;
        Draft d; d.who=who; d.id=l.id; d.key=key; d.x=r.x; d.y=r.y; d.z=r.z; d.more=true; Reopen(l,d.live,d.laid,r); desk->drafts.push_back(d); Grid();
        Tell(Did::Begin,r.x,r.y,r.z,l.id);
        break; }
    case 'D': {
        Draft* d=nullptr; for(Draft& each:desk->drafts) if(each.key==key) d=&each;
        if(!d || index<0) return;
        Line& l=lines[size_t(index)];
        for(int k=0;k<90 && *p;k++) {
            long c[3]={0,0,0}; bool good=true;
            for(int i=0;i<3 && good;i++) { char* q=nullptr; c[i]=std::strtol(p,&q,10); good=q!=p; p=q; if(i<2) { good=good && *p==','; if(good) ++p; } }
            Raw r; if(!good || !at(c[0],c[1],c[2],r)) break;
            const double far=std::sqrt((r.x-d->x)*(r.x-d->x)+(r.y-d->y)*(r.y-d->y)+(r.z-d->z)*(r.z-d->z)); if(far>500.) break;
            const int steps=std::max(1,int(far/6.)); for(int i=1;i<=steps;i++) { const double t=double(i)/steps; Raw m; m.x=d->x+(r.x-d->x)*t; m.y=d->y+(r.y-d->y)*t; m.z=d->z+(r.z-d->z)*t; d->live.hand.push_back(m); }
            d->x=r.x; d->y=r.y; d->z=r.z;
            if(steps<4 && Rounds(d->live.hand,l.sort,0)) { const Raw& m=d->live.hand.back(); Tell(Did::Loop,m.x,m.y,m.z+m.r,l.id); }
        }
        if(int(l.nodes.size())>Longest) return;
        d->live.Weave(g,*this,l,true);
        if(l.nodes.size()>l.firm+122) { const size_t was=l.firm; d->live.Harden(l,100.,&d->laid); if(l.firm>was) { const std::vector<Node> tail(l.nodes.begin()+int(l.firm),l.nodes.end()); l.nodes.resize(l.firm); Enter(index,was); l.nodes.insert(l.nodes.end(),tail.begin(),tail.end()); } }
        Run(l); ++l.stamp;
        break; }
    case 'L': {
        char* q=nullptr; const long piece=std::strtol(p,&q,10),pieces=std::strtol(q,&p,10);
        if(*p!='|' || piece<0 || pieces<1 || pieces>40 || piece>=pieces) return;
        size_t h=0; while(h<desk->halves.size() && desk->halves[h].first!=key) ++h;
        if(h==desk->halves.size()) { if(h>16) desk->halves.erase(desk->halves.begin()); desk->halves.push_back({key,""}); h=desk->halves.size()-1; }
        if(!piece) desk->halves[h].second.clear();
        desk->halves[h].second+=p+1;
        if(piece+1<pieces) return;
        int head[3]={0,0,0}; std::vector<Raw> hand; const std::string whole=desk->halves[h].second; const bool good=Spelled(whole,head,hand);
        desk->halves.erase(desk->halves.begin()+int(h));
        if(!good) return;
        for(size_t k=desk->drafts.size();k-->0;) if(desk->drafts[k].key==key) desk->drafts.erase(desk->drafts.begin()+int(k));
        if(index<0 && (head[2]&2)) for(Line& l:lines) if(l.both && Written(l)==whole) { l.key=std::min(l.key,key); return; }      // they made it together, and both had it at home
        if(index<0) {
            if(int(lines.size())>=Most) return;
            Line l; l.id=++desk->ids; l.key=key; l.owner=who+1; l.sort=Sort(head[0]); l.look=uint8_t(std::abs(head[1])%6); l.hand=hand; l.wave=true; lines.push_back(l); index=int(lines.size())-1;
        }
        lines[size_t(index)].both=(head[2]&2)!=0;
        Start(lines[size_t(index)].id,hand,Sort(head[0]),uint8_t(std::abs(head[1])%6),(head[2]&1)!=0,false);
        break; }
    case 'R': if(index>=0) { const Line& l=lines[size_t(index)]; if(!l.nodes.empty()) { const Node d=l.nodes[l.nodes.size()/2]; Tell(Did::Rub,d.x,d.y,d.z,l.id); } Erase(g,index); ++edits; } break;
    case 'S': if(index>=0 && n>0 && v[0]>=0 && v[0]<Sorts) { const bool was=shares; shares=false; Change(g,index,Sort(v[0])); shares=was; } break;
    case 'I': if(index>=0 && n>0 && v[0]>=0 && v[0]<8) {
            Line& l=lines[size_t(index)]; if(l.nodes.size()<9) return;
            // Both sat down in the same seat at the same moment: the one with the highest number moves over.
            if(on==l.id && seat==v[0]) for(int k=0;k<std::min(8,std::max(1,Of(l.sort).seats)*l.Cars());k++) if(k!=v[0] && l.taken[k]<0) { seat=k; Sit(l,100,k); break; }
            bool company=false; for(int8_t each:l.taken) company=company || each>=0;
            Sit(l,who,int(v[0]));
            if(!company || l.train.phase==Train::Waits || l.train.phase==Train::Gone) { l.train.phase=Train::Shuts; l.train.clock=0.; }
        } break;
    case 'O': if(index>=0) Sit(lines[size_t(index)],who,-1); break;
    case 'G': if(index>=0 && n>2 && v[0]>=0 && v[0]<=4) {
            Line& l=lines[size_t(index)]; const double late=shared-double(v[2])*.01;
            if(l.open || l.nodes.size()<9 || std::abs(late)>5.) return;
            const Train::Phase phase=Train::Phase(v[0]); const double clock_=double(v[1])*.01+late;
            // A little off: it is not moved in one jerk.
            if(l.train.phase==phase && std::abs(l.train.clock-clock_)<.4) l.train.clock+=(clock_-l.train.clock)*.25;
            else if(clock_>=0.) { l.train.phase=phase; l.train.clock=clock_; if(phase!=Train::Goes) l.train.s=l.Station(); }
        } break;
    default: break;
    }
}
}
}
