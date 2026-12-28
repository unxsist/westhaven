#pragma once

// The map on mouse height of his house and garden: which places are open for somebody of eight centimetres, baked from the triangles that are drawn
// (Tools/klein). Columns of 1/64 metre; in each the open spaces from below to above, in steps of 2 mm. A tile of one metre is unpacked when somebody
// comes near. No engine types: the tests walk on it as well.
#include <array>
#include <cstdint>
#include <vector>

namespace island::klein
{
constexpr int Side=64;                       // columns along one tile, which is a metre
constexpr double Unit=.002,Deep=-6.;         // a height is Deep+Unit*value, in metres of the house; 0 is the bare ground, whatever its height
constexpr uint16_t Sky=65535;
struct Gap { uint16_t floor,roof; };
struct Tile { std::array<uint16_t,size_t(Side*Side+1)> first{}; std::vector<Gap> gaps; };

// ---- An adaptive coder for bits (as in LZMA): the same model packs and unpacks.
struct Chance { uint16_t p=1024; };
struct Model { Chance left[3],up[3],many[4][8],same[2][2],size[2][24],bit[2][24][2],sign[2][2]; };
struct Writer {
    std::vector<uint8_t>& out; uint64_t low=0; uint32_t range=0xffffffffu; uint8_t cache=0; uint64_t held=1;
    void Shift() { if(uint32_t(low)<0xff000000u || (low>>32)) { uint8_t c=cache; do { out.push_back(uint8_t(c+uint8_t(low>>32))); c=0xff; } while(--held); cache=uint8_t(low>>24); } held++; low=uint64_t(uint32_t(low)<<8); }
    int Bit(Chance& c,int b) { const uint32_t cut=(range>>11)*c.p; if(!b) { range=cut; c.p=uint16_t(c.p+((2048-c.p)>>4)); } else { low+=cut; range-=cut; c.p=uint16_t(c.p-(c.p>>4)); } while(range<(1u<<24)) { range<<=8; Shift(); } return b; }
    void End() { for(int i=0;i<5;i++) Shift(); }
};
struct Reader {
    const uint8_t* in; uint32_t range=0xffffffffu,code=0;
    explicit Reader(const uint8_t* from):in(from) { for(int i=0;i<5;i++) code=code<<8|*in++; }
    int Bit(Chance& c,int=0) { const uint32_t cut=(range>>11)*c.p; int b; if(code<cut) { range=cut; c.p=uint16_t(c.p+((2048-c.p)>>4)); b=0; } else { code-=cut; range-=cut; c.p=uint16_t(c.p-(c.p>>4)); b=1; } while(range<(1u<<24)) { range<<=8; code=code<<8|*in++; } return b; }
};
// A whole number, small ones the cheapest: how many bits it has, then those bits.
template<class Coder> int Number(Coder& c,Model& m,int kind,int v)
{
    int n=0; if(v<0) v=0; while(v>>n) n++;             // (whoever unpacks has no number yet to give: then it is not looked at)
    int k=0; while(k<17 && c.Bit(m.size[kind][k],k<n)) k++;
    int r=k?1:0; for(int i=k-2;i>=0;i--) r=r<<1|c.Bit(m.bit[kind][k][i>=k-3?1:0],(v>>i)&1);
    return r;
}
template<class Coder> int Signed(Coder& c,Model& m,int kind,int v) { const int a=Number(c,m,kind,v<0?-v:v); return a && c.Bit(m.sign[kind][0],v<0)?-a:a; }
// One column after the other: the same as the one to the left, as the one above, or told in full against the left one.
template<class Coder> void Column(Coder& c,Model& m,Tile& t,int at,const Gap* now,int count,int& wasLeft,int& wasUp)
{
    const auto has=[&](int k) { return int(t.first[size_t(k+1)])-int(t.first[size_t(k)]); };
    const auto gap=[&](int k,int i)->Gap { return t.gaps[size_t(t.first[size_t(k)]+i)]; };
    const auto equal=[&](int k) { if(!now || has(k)!=count) return 0; for(int i=0;i<count;i++) { const Gap g=gap(k,i); if(g.floor!=now[i].floor || g.roof!=now[i].roof) return 0; } return 1; };
    const auto copy=[&](int k) { for(int i=0,n=has(k);i<n;i++) { const Gap g=gap(k,i); t.gaps.push_back(g); } };
    const int x=at%Side,y=at/Side;
    if(x) { const int b=c.Bit(m.left[wasLeft],equal(at-1)); wasLeft=b?wasLeft?2:1:0; if(b) { copy(at-1); return; } }
    if(y) { const int b=c.Bit(m.up[wasUp],equal(at-Side)); wasUp=b?wasUp?2:1:0; if(b) { copy(at-Side); return; } }
    const int from=x?at-1:y?at-Side:-1,old=from<0?0:has(from);
    int n=0; { const int o=old>3?3:old; while(n<7 && c.Bit(m.many[o][n],n<count)) n++; if(n==7) n+=Number(c,m,1,count-7); }
    int low=0;
    for(int i=0;i<n;i++) {
        const Gap was=i<old?gap(from,i):Gap{uint16_t(low),Sky}; Gap g=now?now[i]:Gap{};
        g.floor=uint16_t(was.floor+Signed(c,m,0,int(g.floor)-int(was.floor)));
        if(c.Bit(m.same[0][was.roof==Sky],g.roof==Sky)) g.roof=Sky; else { const int base=was.roof==Sky?g.floor:was.roof; g.roof=uint16_t(base+Signed(c,m,1,int(g.roof)-base)); }
        t.gaps.push_back(g); low=g.roof;
    }
}
inline void Pack(const Tile& t,std::vector<uint8_t>& out)
{
    Model m; Writer c{out}; Tile same; int l=0,u=0; same.first[0]=0;
    for(int at=0;at<Side*Side;at++) { Column(c,m,same,at,t.gaps.data()+t.first[size_t(at)],int(t.first[size_t(at+1)])-int(t.first[size_t(at)]),l,u); same.first[size_t(at+1)]=uint16_t(same.gaps.size()); }
    c.End();
}
inline void Unpack(const uint8_t* in,Tile& t)
{
    Model m; Reader c(in); int l=0,u=0; t.gaps.clear(); t.first[0]=0;
    for(int at=0;at<Side*Side;at++) { Column(c,m,t,at,nullptr,0,l,u); t.first[size_t(at+1)]=uint16_t(t.gaps.size()); }
}
// The map as it lies there, for whoever reads it beside the game with tiles of its own (IslandSpeelkamer.cpp): its corner in metres of the house, how many tiles, where each one begins.
struct RuweKaart1 { double x,y; int w,h; const uint32_t* waar; const uint8_t* bytes; };
RuweKaart1 RuweKaart();
}
