// What the games for two say to each other. See IslandSpel.h.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
bool Spel::Two(const Words& w,int who,Deel d,const Heard*& a,const Heard*& b,double& part,double ago) const
{
    const auto& r=heard[size_t(who)][d]; if(r.empty() || w.clock-r.back().at>1.5) return false;
    const double when=w.clock-w.Behind(who,ago); a=b=&r.back(); part=0.;
    for(size_t i=r.size();i-->1;) if(r[i-1].at<=when) { if(r[i].at>when) { a=&r[i-1]; b=&r[i]; part=(when-a->at)/(b->at-a->at); } return true; }
    a=b=&r.front(); return true;
}

void Spel::Before(Game& g,Control& c,double dt)
{
    Words& w=g.words;
    Weide& weide=Play().weide;
    const auto plays=[&] { weide.Step(g,c,dt); Play().gate.Step(weide,dt); if(busy && c.use) { weide.Use(g); c.use=false; } };       // E lets go of a toy, before it means anything else
    // The line is gone: what he plays goes on, without them.
    if(!w.on || w.me<0) { if(sent>-8.) { for(auto& his:heard) for(auto& r:his) r.clear(); fresh.fill(false); next.fill(0.); read.fill(0.); sent=-9.; g.fair.Alone(); } plays(); return; }
    for(int who=0;who<Friends;who++) {
        auto& his=heard[size_t(who)];
        if(!w.There(who)) { for(auto& r:his) r.clear(); read[size_t(who)]=0.; continue; }
        const auto* s=w.See(Topic::Spel,who); if(!s || s->at==read[size_t(who)]) continue;
        read[size_t(who)]=s->at;
        // One message, a few parts: which one, how long, and then that many bytes.
        size_t at=0; const std::string& m=s->bytes;
        while(at+3<=m.size()) {
            const uint32_t d=uint8_t(m[at]); const size_t n=size_t(uint8_t(m[at+1]))|size_t(uint8_t(m[at+2]))<<8; at+=3;
            if(d==0u || d>=uint32_t(Delen) || at+n>m.size()) break;
            auto& r=his[d]; r.push_back({s->at,m.substr(at,n)}); while(r.size()>12) r.pop_front(); at+=n;
        }
    }
    g.fair.Hears(g); weide.Hears(g,*this); Play().kart.Hears(g,*this); Play().gate.Hears(w,*this); plays();
}

void Spel::After(Game& g,double)
{
    Words& w=g.words; if(!w.on || w.me<0) return;
    g.fair.Tells(g); Play().weide.Tells(g,*this); Play().kart.Tells(g,*this); Play().gate.Tells(*this,w.clock);
    Out(w);
}

void Spel::Pause(Game& g)
{
    Words& w=g.words; if(!w.on || w.me<0) return;
    g.fair.Paused(g); Play().weide.Tells(g,*this);
    Out(w);
}

bool Spel::Use(Game& g) { return Play().weide.Use(g); }
bool Spel::Wants(const Game& g) const { Weide::Toy t=Weide::None; int side=0; return busy || g.fair.Busy() || g.fair.Near(g)!=Park::None || g.fair.treats.Near(g)>=0 || Play().weide.Near(g,t,side); }
void Spel::Drop(Game& g) { Play().weide.Leave(g); }
void Spel::Off() { Play().weide.Off(); busy=false; }

void Spel::Out(Words& w)
{
    if(w.clock-sent<1./30. && w.clock>=sent) return;
    std::string all; for(size_t d=1;d<size_t(Delen);d++) if(fresh[d] && all.size()+parts[d].size()+3<=Words::Longest) { fresh[d]=false; const size_t n=parts[d].size(); all.push_back(char(uint8_t(d))); all.push_back(char(uint8_t(n&255u))); all.push_back(char(uint8_t(n>>8))); all+=parts[d]; }
    if(all.empty()) { if(sent<-8.) sent=w.clock; return; }
    sent=w.clock; w.Show(Topic::Spel,std::move(all));
}

// A copy of the game is another game: it has balls and pins of its own.
Spel::Shelf::Shelf() : all(std::make_shared<Games>()) {}
Spel::Shelf::Shelf(const Shelf& o) : all(std::make_shared<Games>(*o.all)) {}
Spel::Shelf& Spel::Shelf::operator=(const Shelf& o) { if(this!=&o) all=std::make_shared<Games>(*o.all); return *this; }
}
