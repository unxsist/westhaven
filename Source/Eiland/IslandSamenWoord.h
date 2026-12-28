#pragma once
// One line for everybody who makes something that two can do together. Whoever writes a thing (a pencil, a front door, a match) does not
// have to know how the PCs talk: he puts bytes in here, and they come out of here on the other islands. `Game.words`, no engine.
//
//   if(g.words.on) ...                              there is somebody else: only then it is worth telling anything (Tell and Show do nothing without)
//   g.words.Tell(Topic::Potlood,bytes);             arrives once and in order at everybody (or at one: `to`). At most 1000 bytes, on average at most 40 of them a second
//   for(Words::Word w; g.words.Take(Topic::Potlood,w);) Heard(w.who,w.bytes);       what they told; take it every picture, also when there is a menu before the game
//   g.words.Show(Topic::Dier,bytes);                the newest counts, what is lost is lost: what moves. At most 1000 bytes, goes out thirty times a second at most, and only when it was shown again
//   if(const auto* s=g.words.See(Topic::Dier,who)) ...    the last one of that friend: s->bytes, s->at (on the clock); nothing after two seconds of silence
//   if(g.words.Two(Topic::Dier,who,a,b,k)) ...      the two on either side of a moment ago (.1 s), and how far between them: what moves goes evenly like that
//   g.words.clock                                   seconds, the same on every island: what follows from the clock alone need not be told
//   g.words.me, g.words.who                         his own number (0 to 7), and one bit for every friend; the lowest number that is there decides: g.words.Leads()
//
// Everything that comes in is somebody else's: check every number (Unbag never reads past the end, and says so with `ok`).
#include <array>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

namespace island
{
enum class Topic : uint8_t { None, Potlood, Gevel, Thuis, Dier, Voetbal, Spoor, Knal, Werf, Wijk, Wonder, Tocht, Dorp, Klein, Natuur, Vorm, Wagens, Spel, Samen, Schat, Brug, Verkeer, Rommel, Dino, Kudde, Held, Count };       // a new one: at the end, before Count

struct Words
{
    static constexpr int Friends=8;
    static constexpr size_t Longest=1000;
    struct Word { Topic topic=Topic::None; int who=-1; std::string bytes; };
    struct Shown { double at=0.; std::string bytes; };

    bool on=false; int me=-1; uint8_t who=0; double clock=0.;
    bool Leads() const { return !on || me<0 || !(who&((1u<<me)-1u)); }
    bool There(int friend1) const { return friend1>=0 && friend1<Friends && (who>>friend1&1u); }

    void Tell(Topic t,std::string bytes,int to=-1) { if(on && t!=Topic::None && !bytes.empty() && bytes.size()<=Longest && out.size()<600) out.push_back({t,to,std::move(bytes)}); }
    bool Take(Topic t,Word& w) { for(size_t i=0;i<heard.size();i++) if(heard[i].topic==t) { w=std::move(heard[i]); heard.erase(heard.begin()+long(i)); return true; } return false; }
    void Show(Topic t,std::string bytes) { if(on && t!=Topic::None && t<Topic::Count && bytes.size()<=Longest) { shows[size_t(t)]=std::move(bytes); fresh|=1u<<int(t); } }
    const Shown* See(Topic t,int friend1) const { const auto* r=Row(t,friend1); return r && !r->empty() && clock-r->back().at<2.?&r->back():nullptr; }
    // How far behind a friend is shown: at least `ago`, and as much more as his news comes late here. It creeps, so nothing jumps.
    double Behind(int friend1,double ago=.1) const { const double b=friend1>=0 && friend1<Friends?behind[size_t(friend1)]:0.; return b>ago?b:ago; }
    bool Two(Topic t,int friend1,const Shown*& a,const Shown*& b,double& part,double ago=.1) const
    {
        const auto* r=Row(t,friend1); if(!r || r->empty() || clock-r->back().at>2.) return false;
        const double when=clock-Behind(friend1,ago); a=b=&r->back(); part=0.;
        for(size_t i=r->size();i-->1;) if((*r)[i-1].at<=when) { if((*r)[i].at>when) { a=&(*r)[i-1]; b=&(*r)[i]; part=(when-a->at)/(b->at-a->at); } return true; }
        a=b=&r->front(); return true;
    }

    // ---- For whoever carries it (IslandSamenPlay.cpp).
    std::deque<Word> out,heard; std::array<Word,size_t(Friends)> half; size_t gone=0; std::array<std::string,size_t(Topic::Count)> shows; uint32_t fresh=0;
    void Heard(Topic t,int from,std::string bytes) { if(heard.size()>=800) heard.pop_front(); heard.push_back({t,from,std::move(bytes)}); }
    void Saw(Topic t,int from,double at,std::string bytes)
    {
        if(t==Topic::None || t>=Topic::Count || from<0 || from>=Friends) return;
        auto& r=seen[size_t(t)*Friends+size_t(from)]; if(!r.empty() && at<=r.back().at) return;
        // Just before this one came, the newest thing known of him was as old as this.
        const double old=r.empty()?-1.:clock-r.back().at; double &l=late[size_t(from)],&b=behind[size_t(from)];
        if(old>=0. && at-r.back().at<.3 && old<.8) { if(old+.012>l) l=old+.012; if(old>b && b>0.) b=old; }      // he stood still for want of news: then he goes on from there, and does not leap
        r.push_back({at,std::move(bytes)}); while(r.size()>24) r.pop_front();
    }
    void Creeps(double dt) { for(size_t i=0;i<size_t(Friends);i++) { late[i]-=late[i]>.0?dt*.01:0.; const double d=late[i]-behind[i],m=dt*.06; behind[i]+=behind[i]<=0.?d:d>m?m:d<-m?-m:d; } }
    std::array<double,size_t(Friends)> late{},behind{};
    void Gone(int friend1) { if(friend1>=0 && friend1<Friends) late[size_t(friend1)]=behind[size_t(friend1)]=0.; for(size_t t=0;t<size_t(Topic::Count);t++) if(friend1>=0 && friend1<Friends) seen[t*Friends+size_t(friend1)].clear(); }
    void Alone() { *this=Words(); }
private:
    std::array<std::deque<Shown>,size_t(Topic::Count)*size_t(Friends)> seen;
    const std::deque<Shown>* Row(Topic t,int friend1) const { return t==Topic::None || t>=Topic::Count || friend1<0 || friend1>=Friends?nullptr:&seen[size_t(t)*Friends+size_t(friend1)]; }
};

namespace samen { class Link; }
void Carry(Words& w,samen::Link& l,double now);        // once a picture, before `l.news` is emptied

// Numbers into bytes and back, small and safe. The same on every PC.
struct Bag
{
    std::string bytes;
    Bag& Byte(uint32_t v) { bytes.push_back(char(uint8_t(v))); return *this; }
    Bag& Two(uint32_t v) { return Byte(v).Byte(v>>8); }
    Bag& Four(uint32_t v) { return Two(v).Two(v>>16); }
    // In steps: a place in centimetres (.01) fits within 327 metres with two bytes and within 83 kilometres with three.
    Bag& Fix(double v,double step,int size)
    {
        const double most=double((uint64_t(1)<<(8*size-1))-1u), n=v/step, r=n==n?(n<-most?-most:n>most?most:n):0.; const int64_t i=int64_t(r<0.?r-.5:r+.5);
        for(int k=0;k<size;k++) Byte(uint32_t(uint64_t(i)>>(8*k))&255u);
        return *this;
    }
    Bag& Text(const std::string& s) { const size_t n=s.size()<255?s.size():255; Byte(uint32_t(n)); bytes.append(s,0,n); return *this; }
};
struct Unbag
{
    const std::string& bytes; size_t at=0; bool ok=true;
    explicit Unbag(const std::string& from) : bytes(from) {}
    uint32_t Byte() { if(at<bytes.size()) return uint8_t(bytes[at++]); ok=false; return 0u; }
    uint32_t Two() { const uint32_t a=Byte(); return a|Byte()<<8; }
    uint32_t Four() { const uint32_t a=Two(); return a|Two()<<16; }
    double Fix(double step,int size) { uint64_t u=0; for(int k=0;k<size;k++) u|=uint64_t(Byte())<<(8*k); const int rest=64-8*size; return double(int64_t(u<<rest)>>rest)*step; }
    std::string Text() { const size_t n=Byte(); if(at+n>bytes.size()) { ok=false; return {}; } std::string s=bytes.substr(at,n); at+=n; return s; }
    bool End() const { return ok && at==bytes.size(); }
};
}
