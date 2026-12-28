// The wall builder's answer is kept from one start to the next (IslandSolidKeep.cpp), for it costs ten seconds. What is read back has to be what would
// have been worked out, to the last bit and in the same order; another world has to be another one; and a file that is damaged changes nothing.
// The world is Tests/World.txt: its own walls, and of the measured ones every so many put down again as a thing that is drawn there.
//   Muren [world] [every how many]
#undef NDEBUG
#define main ChildMain
#include "Child.cpp"
#undef main
#include "IslandSolid.h"
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstring>
#include <thread>

namespace
{
double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
bool Bits(double a,double b) { return !std::memcmp(&a,&b,8); }
bool Same(const Block& a,const Block& b)
{
    return Bits(a.x,b.x) && Bits(a.y,b.y) && Bits(a.halfX,b.halfX) && Bits(a.halfY,b.halfY) && Bits(a.top,b.top) && Bits(a.low,b.low) && Bits(a.turn.angle,b.turn.angle)
        && Bits(a.turn.c,b.turn.c) && Bits(a.turn.s,b.turn.s) && a.deck==b.deck && a.firm==b.firm && a.stays==b.stays && a.goes==b.goes;
}
bool Same(const std::vector<Block>& a,const std::vector<Block>& b) { return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),[](const Block& p,const Block& q) { return Same(p,q); }); }
std::vector<int> Flat(const Squares& map) { std::vector<int> to; map.Each([&](size_t s,const std::vector<int>& in) { to.push_back(-int(s)-1); to.insert(to.end(),in.begin(),in.end()); }); return to; }
const Firm::Many Three=[](int n,const std::function<void(int)>& one) { std::atomic<int> next{0}; std::vector<std::thread> crew; for(int i=0;i<3;i++) crew.emplace_back([&] { for(int k;(k=next++)<n;) one(k); }); for(auto& c:crew) c.join(); };
}
int main(int argc,char** argv)
{
    const int every=argc>2?std::atoi(argv[2]):9; double began=Now();
    auto g=std::make_unique<Game>();
    for(const Inside* at:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside,&HangarInside,&SpookInside,&BroerInside}) g->Furnish(*at);
    Load(*g,argc>1?argv[1]:"Tests/World.txt"); g->Settle();
    std::vector<Block> own,drawn; for(const Block& b:g->walls) (b.firm || !drawn.empty()?drawn:own).push_back(b);
    assert(own.size()>10000 && drawn.size()>10000);
    static const std::vector<Cut> box={{0.f,0.f,.5f,.5f,-.5f,.5f,0.f}},two={{-.25f,0.f,.25f,.5f,-.5f,.5f,0.f},{.25f,0.f,.25f,.5f,-.5f,.2f,0.f}};
    const auto put=[&](Firm& f) {
        for(size_t i=0;i<drawn.size();i+=size_t(every)) {
            const Block& b=drawn[i]; const double low=std::max(b.low,b.top-6.); Firm::Drawn d; d.cuts=i%5?&box:&two; d.x=b.x; d.y=b.y; d.z=(b.top+low)*.5; d.size[0]=2.*b.halfX; d.size[1]=2.*b.halfY; d.size[2]=b.top-low;
            d.ax[0][0]=d.ax[1][1]=b.turn.c; d.ax[0][1]=b.turn.s; d.ax[1][0]=-b.turn.s; d.wild=i%3==0; d.stays=b.stays; d.goes=b.goes; f.Add(d);
        }
        int loose=0; for(const Frail& s:g->crash.frails) if(s.wall>=0 && s.wall<int(own.size()) && s.kind!=Brittle::Tree && s.kind!=Brittle::Oak && ++loose%4==0) { Firm::Drawn d; d.cuts=&box; d.x=s.x; d.y=s.y; d.z=s.z+s.high*.5; d.size[0]=2.*s.halfX+.3; d.size[1]=2.*s.halfY+.3; d.size[2]=std::max(1.,s.high); f.Weak(s.wall,d); }
        f.keep=[](const Block& b) { return std::abs(b.x-1200.)<4. || std::abs(b.y+300.)<4.; };          // two roads right through everything
    };
    std::printf("%zu walls of their own, %zu measured, %.1f s\n",own.size(),drawn.size(),Now()-began);
    Firm::Key first{}; std::vector<unsigned char> old;
    const auto bases=g->base;
    for(const char* what:{"a fresh start","his rides somewhere else","the trees of Christmas away"}) {
        g->base=bases; std::vector<Block> had=own;
        if(what[0]=='h') for(size_t v=1;v<40;v++) { g->base[v].x+=11.+double(v); g->base[v].y-=6.; }
        if(what[0]=='t') for(size_t i=500;i<had.size();i+=977) had[i].top=-90.;
        const auto begin=[&] { g->walls=had; g->crash.Lie(Squares{},0); g->crash.Walls(g->walls); };
        double took[4]; begin(); Firm worked(*g); put(worked);
        double t=Now(); const Firm::Key key=worked.Print(5,Three); took[0]=Now()-t;
        const Firm::Key alone=worked.Print(5),other=worked.Print(6,Three); assert(alone.a==key.a && alone.b==key.b && other.a!=key.a && other.b!=key.b);
        t=Now(); worked.Settle(Three); took[1]=Now()-t; assert(worked.count[Firm::Added]>1000 && worked.grown>0);
        t=Now(); std::vector<unsigned char> file; worked.Remember(key,file); took[2]=Now()-t;
        const std::vector<Block> gave=g->walls; const std::vector<int> lay=Flat(g->crash.Walls(g->walls));
        begin(); Firm back(*g); put(back); const Firm::Key again=back.Print(5,Three); assert(again.a==key.a && again.b==key.b);          // the builder leaves nothing behind that it goes by itself
        // A file of another world, one that is cut off, one with a bit turned over anywhere: refused, and not a thing has changed.
        const auto untouched=[&] { return Same(g->walls,had) && std::all_of(back.pieces.begin(),back.pieces.end(),[](const Firm::Piece& p) { return p.walls==0 && p.why==Firm::Flat; }); };
        if(!old.empty()) { assert(key.a!=first.a && key.b!=first.b); assert(!back.Recall(key,old.data(),old.size())); } else { first=key; old=file; }
        for(const size_t n:{size_t(0),size_t(1),size_t(79),size_t(199),size_t(1000),file.size()/2,file.size()-1}) assert(!back.Recall(key,file.data(),n));
        assert(!back.Recall(key,nullptr,0) && !back.Recall({key.a^1,key.b},file.data(),file.size()) && !back.Recall({key.a,key.b^1},file.data(),file.size()));
        for(size_t k=0;k<40;k++) { const size_t at=k<20?k*8+k%8:file.size()/40*k+k; file[at]^=static_cast<unsigned char>(1u<<(k%8)); assert(!back.Recall(key,file.data(),file.size())); file[at]^=static_cast<unsigned char>(1u<<(k%8)); }
        file.push_back(0); assert(!back.Recall(key,file.data(),file.size())); file.pop_back(); assert(untouched());
        t=Now(); const bool got=back.Recall(key,file.data(),file.size()); took[3]=Now()-t; assert(got);
        assert(Same(g->walls,gave)); assert(Flat(g->crash.Walls(g->walls))==lay);
        for(size_t i=0;i<back.pieces.size();i++) { const Firm::Piece &p=back.pieces[i],&q=worked.pieces[i]; assert(p.why==q.why && p.walls==q.walls && (!q.walls || p.wall==q.wall)); }
        assert(!std::memcmp(back.count,worked.count,sizeof back.count) && back.grown==worked.grown && back.halves==worked.halves && back.flush==worked.flush && back.second==worked.second && back.unbarred==worked.unbarred);
        std::printf("%s: %zu walls of %zu pieces the same to the bit; mark %.0f ms, worked out in %.0f ms, kept in %.0f ms (%.1f MB), read back in %.0f ms\n",what,gave.size(),back.pieces.size(),took[0]*1000.,took[1]*1000.,took[2]*1000.,double(file.size())/1.e6,took[3]*1000.);
        std::fflush(stdout);
    }
    std::printf("PASS  muren: what was found out once is right the next time (%.1f s)\n",Now()-began); return 0;
}
