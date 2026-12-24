// What the wall builder found out, kept for the next start. IslandSolid.cpp asks two and a half million questions of the finished world, and
// that is ten seconds in which a child looks at a loading picture. The world is the same at every start of the same game (his save comes
// later, and what is only there at Christmas has its walls all year), so the answer is the same too.
//   Print     a mark of everything the builder goes by: which game this is, all pieces, walls, stairs, places and rides, and what the land
//             and the floors say at tens of thousands of places. One number different, and it is another mark.
//   Remember  the answer in bytes: all walls, in which squares of the map they lie, and which piece got which.
//   Recall    that again, only when it has this mark and not one byte of it has changed. Otherwise nothing happens at all, and Settle works it out.
// Without the engine; who reads and writes the file is IslandSolids.inl. Proof: Tests/Muren.cpp.
#include "IslandSolid.h"
#include <algorithm>
#include <cstring>

namespace island
{
namespace
{
using Word=std::uint64_t;
constexpr Word Form=0x5748'5641'5354'0001ull;            // the shape of the file; another shape, another number
// Two sums that each take everything in, in order.
struct Mark
{
    Word a=0x243f6a8885a308d3ull,b=0x13198a2e03707344ull;
    void Put(Word v) { a=(a^v)*0x9e3779b97f4a7c15ull; a^=a>>32; b=(b+v)*0xc2b2ae3d27d4eb4full; b=(b<<31)|(b>>33); }
    void Put(double v) { Word w; std::memcpy(&w,&v,8); Put(w); }
    void Put(const Block& w) { for(const double v:{w.x,w.y,w.halfX,w.halfY,w.top,w.low,w.turn.angle,w.turn.c,w.turn.s}) Put(v); Put(Flags(w)); }
    static Word Flags(const Block& w) { return Word(w.deck)|Word(w.firm)<<1|Word(w.stays)<<2|Word(w.goes)<<3; }
};
struct Pen
{
    std::vector<unsigned char>& to;
    void Raw(const void* from,size_t n) { const auto* p=static_cast<const unsigned char*>(from); to.insert(to.end(),p,p+n); }
    void Put(Word v) { Raw(&v,8); }
};
struct Eye
{
    const unsigned char* at; size_t left;
    bool Raw(void* to,size_t n) { if(n>left) return false; if(n) std::memcpy(to,at,n); at+=n; left-=n; return true; }
    Word Next() { Word v=0; if(!Raw(&v,8)) left=0; return v; }
};
Mark Sum(const unsigned char* at,size_t n)
{
    Mark m; m.Put(Word(n));
    for(;n>=8;at+=8,n-=8) { Word v; std::memcpy(&v,at,8); m.Put(v); }
    Word rest=0; if(n) std::memcpy(&rest,at,n);
    m.Put(rest); return m;
}
constexpr size_t Head=10;                                  // words at the start: shape, mark (2), sum (2), walls before, walls after, pieces, squares, pieces that got one
constexpr int Counters=Firm::Whys+6;
}

Firm::Key Firm::Print(std::uint64_t game,const Many& many) const
{
    Mark all; all.Put(Form); all.Put(Word(game));
    for(const Block& w:g.walls) all.Put(w);
    for(const Stair& s:g.stairs) for(const double v:{s.x0,s.y0,s.z0,s.x1,s.y1,s.z1,s.half,s.lap}) all.Put(v);
    for(const Basin& p:g.basins) { for(const double v:{p.x,p.y,p.halfX,p.halfY,p.level,p.depth}) all.Put(v); all.Put(Word(p.lake)); }
    for(const open::Place& p:free) { for(const double v:{p.x,p.y,p.z,p.r}) all.Put(v); all.Put(Word(p.way)); }
    for(const Whole& w:wholes) { all.Put(Word(w.first)<<32|Word(unsigned(w.count))); all.Put(w.x); all.Put(w.y); all.Put(Word(w.small)); }
    for(const Large& l:larges) { all.Put(Word(l.wall)); all.Put(l.b); }
    for(int v=0;v<VehicleCount;v++) {
        const Pose& p=v==Foot?g.Player():g.base[size_t(v)];
        for(const double d:{p.x,p.y,p.z,p.yaw}) all.Put(d);
        if(v!=Foot) { all.Put(Word(g.KindOf(Vehicle(v)))); all.Put(double(g.Ride(Vehicle(v)).length)); }
    }
    for(const size_t n:{g.walls.size(),g.stairs.size(),g.basins.size(),free.size(),wholes.size(),larges.size(),pieces.size()}) all.Put(Word(n));
    g.crash.Walls(g.walls).Each([&](size_t square,const std::vector<int>& ids) { all.Put(Word(square)); for(const int id:ids) all.Put(Word(id)); });
    // The pieces, in lots over all cores. And at every so many of them what the world says there: that is where the builder is going to ask it.
    constexpr size_t Lot=8192,Step=97;
    const int lots=int((pieces.size()+Lot-1)/Lot); std::vector<Mark> each(size_t(std::max(0,lots)));
    const std::function<void(int)> one=[&](int k) {
        Mark m;
        for(size_t i=size_t(k)*Lot;i<std::min(pieces.size(),size_t(k+1)*Lot);i++) {
            const Piece& p=pieces[i]; m.Put(p.b); m.Put(double(p.rise)); m.Put(Word(p.wild));
            if(i%Step) continue;
            m.Put(Terrain(p.b.x,p.b.y)); m.Put(Surface(p.b.x,p.b.y)); m.Put(g.Floor(p.b.x,p.b.y,p.b.top+.6)); m.Put(g.Floor(p.b.x,p.b.y,p.b.low));
            m.Put(Word(g.Obstructed(p.b.x,p.b.y,p.b.low,.3))|Word(OnRails(p.b))<<1|Word(keep && keep(p.b))<<2);
        }
        each[size_t(k)]=m;
    };
    if(many) many(lots,one); else for(int k=0;k<lots;k++) one(k);
    for(const Mark& m:each) { all.Put(m.a); all.Put(m.b); }
    return {all.a,all.b};
}

void Firm::Remember(const Key& key,std::vector<unsigned char>& out) const
{
    size_t given=0,squares=0,ids=0;
    for(const Piece& p:pieces) given+=p.walls>0;
    const Squares& map=g.crash.Walls(g.walls);
    map.Each([&](size_t,const std::vector<int>& in) { ++squares; ids+=in.size(); });
    out.clear(); out.reserve(Head*8+Counters*8+g.walls.size()*80+pieces.size()+given*12+squares*8+ids*4+64);
    Pen pen{out};
    for(const Word v:{Form,key.a,key.b,Word(0),Word(0),Word(before),Word(g.walls.size()),Word(pieces.size()),Word(squares),Word(given)}) pen.Put(v);
    for(const int n:count) pen.Put(Word(n));
    for(const int n:{grown,halves,flush,second,unbarred,things}) pen.Put(Word(n));
    for(const Block& w:g.walls) { const double v[9]={w.x,w.y,w.halfX,w.halfY,w.top,w.low,w.turn.angle,w.turn.c,w.turn.s}; pen.Raw(v,72); pen.Put(Mark::Flags(w)); }
    map.Each([&](size_t square,const std::vector<int>& in) { const std::int32_t h[2]={int(square),int(in.size())}; pen.Raw(h,8); pen.Raw(in.data(),in.size()*4); });
    for(size_t i=0;i<pieces.size();i++) if(const Piece& p=pieces[i]; p.walls>0) { const std::int32_t h[3]={int(i),p.wall,p.walls}; pen.Raw(h,12); }
    for(const Piece& p:pieces) out.push_back(static_cast<unsigned char>(p.why));
    const Mark sum=Sum(out.data()+Head*8,out.size()-Head*8);
    std::memcpy(out.data()+24,&sum.a,8); std::memcpy(out.data()+32,&sum.b,8);
}

bool Firm::Recall(const Key& key,const unsigned char* data,size_t size)
{
    if(!data || size<(Head+Counters)*8) return false;
    Eye eye{data,size}; Word head[Head]; for(Word& v:head) v=eye.Next();
    if(head[0]!=Form || head[1]!=key.a || head[2]!=key.b || head[5]!=Word(g.walls.size()) || head[7]!=Word(pieces.size())) return false;
    const Mark sum=Sum(data+Head*8,size-Head*8);
    if(head[3]!=sum.a || head[4]!=sum.b) return false;
    // Everything is read beside the world first. Only when the last byte is right it takes the place of what was there.
    int counts[Counters]; for(int& n:counts) n=int(eye.Next());
    const size_t walls=size_t(head[6]),squares=size_t(head[8]),given=size_t(head[9]);
    if(walls<g.walls.size() || walls>eye.left/80) return false;
    std::vector<Block> all(walls);
    for(Block& w:all) {
        double v[9]; Word flags=0; if(!eye.Raw(v,72) || !eye.Raw(&flags,8)) return false;
        w.x=v[0]; w.y=v[1]; w.halfX=v[2]; w.halfY=v[3]; w.top=v[4]; w.low=v[5]; w.turn.angle=v[6]; w.turn.c=v[7]; w.turn.s=v[8];
        w.deck=flags&1; w.firm=flags&2; w.stays=flags&4; w.goes=flags&8;
    }
    Squares map; std::vector<int> ids;
    for(size_t k=0;k<squares;k++) {
        std::int32_t h[2]; if(!eye.Raw(h,8) || h[1]<0 || size_t(h[1])>eye.left/4) return false;
        ids.resize(size_t(h[1])); if(!eye.Raw(ids.data(),ids.size()*4)) return false;
        for(const int id:ids) if(id<0 || size_t(id)>=walls) return false;
        if(!map.Put(h[0],ids)) return false;
    }
    if(given>eye.left/12 || eye.left!=given*12+pieces.size()) return false;
    const unsigned char* why=eye.at+given*12;
    for(size_t i=0;i<pieces.size();i++) if(why[i]>=Whys) return false;
    { Eye look=eye; for(size_t k=0;k<given;k++) { std::int32_t h[3]; if(!look.Raw(h,12) || h[0]<0 || size_t(h[0])>=pieces.size() || h[1]<0 || h[2]<1 || size_t(h[1])+size_t(h[2])>walls) return false; } }
    for(size_t i=0;i<pieces.size();i++) { pieces[i].why=Why(why[i]); pieces[i].wall=-1; pieces[i].walls=0; }
    for(size_t k=0;k<given;k++) { std::int32_t h[3]; eye.Raw(h,12); pieces[size_t(h[0])].wall=h[1]; pieces[size_t(h[0])].walls=h[2]; }
    std::copy(counts,counts+Whys,count); grown=counts[Whys]; halves=counts[Whys+1]; flush=counts[Whys+2]; second=counts[Whys+3]; unbarred=counts[Whys+4];
    g.walls.swap(all); g.crash.Lie(std::move(map),g.walls.size());
    return true;
}
}
