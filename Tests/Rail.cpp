// The railway: the line against the land and the roads, the tunnels and bridges, the trains that keep
// their distance and stop everywhere, the barriers, riding along, driving from the cab, and nobody hurt.
#undef NDEBUG
#include "IslandAtlas.h"
#include "IslandRailBrug.h"
#include "IslandTraffic.h"
#include "IslandCityPlan.h"
#include "IslandCityFloor.h"
#include "IslandZuidHart.h"
#include "IslandSolid.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace island {
#include "IslandZuidRots.inl"
}

using namespace island;

namespace {
namespace raw { struct Owned { const char* mesh; int count; };
#undef CUT_NAMES
const Cut Rows[]={
#include "IslandCuts.inl"
};
#define CUT_NAMES
const Owned Names[]={
#include "IslandCuts.inl"
};
#undef CUT_NAMES
}
constexpr double Pi=3.141592653589793;
Control none;
int Named(const char* id) { for(int k=0;k<StationCount;k++) if(std::string(Stations()[size_t(k)].id)==id) return k; assert(false); return 0; }
void Go(Game& g,Control c,double seconds)
{
    for(int i=0;i<int(seconds*30.);i++) { g.Step(c,1./30.); c.use=c.jump=c.reset=c.horn=false; }
}
void Press(Game& g) { Control c; c.use=true; g.Step(c,1./30.); }
// A point beside the line: `out` metres to the right, looking the way the trains run.
Pose Beside(double s,double out)
{
    const RailPoint r=RailAt(s);
    Pose p; p.x=r.x-std::sin(r.yaw)*out; p.y=r.y+std::cos(r.yaw)*out; p.z=r.z; p.yaw=r.yaw;
    return p;
}
// The walls that the real game measures at the very end (Block::firm, IslandSolid.cpp), as they stand in Tests/World.txt, along the railway. A robot
// that walks without them goes through doors that are shut in the game. -DRAIL_BARE leaves them out.
bool bare=false;
const std::vector<Block>& Measured()
{
    static const auto all=[] {
        std::vector<Block> w;
#ifndef RAIL_BARE
        // Tests/World.txt is as old as the last dump: what the table gave then for my landing stage and gives no more (OwnRails) goes out here.
        const char* mine="SM_RailLuchtSteiger2"; const std::vector<Cut>* now=CutsOf(mine); std::vector<Cut> gone; size_t first=0; int out=0;
        for(const auto& n:raw::Names) { if(!std::strcmp(n.mesh,mine)) for(int i=0;i<n.count;i++) { const Cut& q=raw::Rows[first+size_t(i)]; if(!now || std::none_of(now->begin(),now->end(),[&](const Cut& o) { return o.x==q.x && o.y==q.y && o.halfX==q.halfX && o.halfY==q.halfY; })) gone.push_back(q); } first+=size_t(n.count); }
        const RailPoint pier=RailAt(Stations()[size_t(Named("westerstad"))].at);
        FILE* f=std::fopen("Tests/World.txt","rb"); static char line[4096]; int seen=0;
        while(f && std::fgets(line,sizeof line,f)) if(line[0]=='W') {
            Block b{}; int deck=0,firm=0; double turn=0.;
            if(std::sscanf(line+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm)<9 || !firm) continue;
            ++seen; double s=0.,side=0.,z=0.; if(!RailNear(b.x,b.y,75.,s,side,z)) continue;
            const auto as=[&](const Cut& q) { return (std::abs(b.halfX-q.halfX)<.03 && std::abs(b.halfY-q.halfY)<.03) || (std::abs(b.halfX-q.halfY)<.03 && std::abs(b.halfY-q.halfX)<.03); };
            if(std::hypot(b.x-pier.x,b.y-pier.y)<75. && std::any_of(gone.begin(),gone.end(),as)) { ++out; continue; }
            b.turn=turn; b.deck=deck!=0; b.firm=true; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9;
            w.push_back(b);
        }
        if(f) std::fclose(f);
        std::printf("  %d measured walls in the game, %zu of them along the railway; %d of the rope at Westerstad left out\n",seen,w.size(),out);
#endif
        return w;
    }();
    return all;
}
void Lay(Game& g)
{
    if(bare || Measured().empty() || (!g.walls.empty() && g.walls.back().firm)) return;
    g.walls.insert(g.walls.end(),Measured().begin(),Measured().end());
}
void Put(Game& g,Pose p)
{
    Lay(g);
    p.z=g.Floor(p.x,p.y,p.z+2.);
    g.fleet[Foot]=p;
    g.SetActiveForTest(Foot);
}
// Wait on the platform until a train stands there with a door open.
void Await(Game& g,bool& front)
{
    for(int i=0;i<240 && g.rail.Boardable(g,front)<0;i++) Go(g,none,.5);
    if(g.rail.Boardable(g,front)<0) {
        const Pose& p=g.Player();
        std::printf("  no train: him (%.0f,%.0f,%.1f) station %d\n",p.x,p.y,p.z,StationNear(p.x,p.y,p.z,2.));
        for(const Train& t:g.rail.trains) std::printf("    train s %.0f v %.1f stop %d dwell %.1f\n",t.s,t.speed,t.stop,t.dwell);
    }
    const int i=g.rail.Boardable(g,front);
    assert(i>=0);
    if(front) {
        // Along the platform to a carriage door.
        const Train& t=g.rail.trains[i];
        const Station& st=Stations()[t.stop];
        Put(g,Beside(t.s-t.Engine()-t.Car()*.5,st.side*(Rail::Edge+2.)));
        assert(g.rail.Boardable(g,front)==i && !front);
    }
}
// Somewhere he is out of the way of everything: on land, far from the line.
Pose Lonely()
{
    static const Pose at=[] {
        Pose best; double most=0.;
        for(double x=-3000.;x<=3000.;x+=100.) for(double y=-2600.;y<=1500.;y+=100.) {
            if(Terrain(x,y)<4.) continue;
            double least=1e9; for(double s=0.;s<RailLength();s+=80.) { const RailPoint r=RailAt(s); least=std::min(least,std::hypot(r.x-x,r.y-y)); }
            if(least>most) { most=least; best={x,y,Terrain(x,y),0.}; }
        }
        assert(most>400.);
        return best;
    }();
    return at;
}
void Away(Game& g) { Put(g,Lonely()); }
double Gap(const Game& g)
{
    double least=1e9;
    for(int i=0;i<TrainCount;i++) for(int j=0;j<TrainCount;j++) if(i!=j) {
        const Train &a=g.rail.trains[i],&b=g.rail.trains[j];
        if(RailAhead(a.s,b.s)<RailAhead(a.s,b.s-b.Length())) continue;   // b is not in front of a
        least=std::min(least,RailAhead(a.s,b.s-b.Length()));
    }
    return least;
}

void Line()
{
    const auto& line=RailLine();
    const double L=RailLength();
    assert(L>12000. && L<34000. && line.size()==size_t(std::lround(L/Rail::Step)));
    double steep=0.,tight=1e9; int afloat=0,shallow=0; const bool loose=std::getenv("RAIL_LOOSE");      // loose: the land or the roads are not ready yet, so say what is wrong and go on
    for(size_t i=0;i<line.size();i++) {
        steep=std::max(steep,std::abs(line[i].grade));
        const RailPoint &a=line[(i+line.size()-10)%line.size()],&b=line[(i+10)%line.size()];
        const double bend=std::abs(std::remainder(b.yaw-a.yaw,2.*Pi));
        if(bend>1e-6) tight=std::min(tight,40./bend);
        // Never under water, and never in the air without a bridge.
        const RailPoint& p=line[i];
        const RailSpan* r=RailSpanAt(i*Rail::Step);
        if((!r || r->on!=Footing::Bridge) && !(Terrain(p.x,p.y)>p.z-1.5)) { if(size_t(afloat)+1!=i) std::printf("  floating at %zu (%.0f,%.0f) z %.2f ground %.2f, %s\n",i*2,p.x,p.y,p.z,Terrain(p.x,p.y),r?r->name:"on the ground"); afloat=int(i); }
    }
    std::printf("  %.0f m, steepest %.2f%%, tightest curve %.0f m\n",L,steep*100.,tight);
    assert(steep<=.04 && tight>140. && (!afloat || loose));
    // Bridges stand high enough for the boats, and every tunnel has a hill on top.
    for(const RailSpan& r:RailSpans()) {
        double low=1e9,high=-1e9;
        for(double s=r.from+20.;s<r.to-20.;s+=4.) {
            const RailPoint p=RailAt(s);
            low=std::min(low,p.z-Terrain(p.x,p.y)); high=std::max(high,p.z);
            if(r.on==Footing::Tunnel && !(Terrain(p.x,p.y)>p.z+7.)) { std::printf("  %s: only %.1f m of hill at %.0f (%.0f,%.0f)\n",r.name,Terrain(p.x,p.y)-p.z,s,p.x,p.y); ++shallow; }
        }
        std::printf("  %-13s %5.0f m  %s\n",r.name,r.to-r.from,r.on==Footing::Tunnel?"tunnel":"bridge");
        assert(r.to>r.from && r.from>=0. && r.to<=L);
    }
    assert(!shallow || loose);
    // The bay bridge crosses the boat course high and clear; the quay road passes underneath it.
    double s=0.,side=0.,z=0.;
    assert(RailNear(PierX,272.,12.,s,side,z) && z>10. && RailSpanAt(s)->on==Footing::Bridge);
    assert(RailNear(-142.,285.,8.,s,side,z) && z-Surface(-142.,285.)>5.);
    // The order along the line goes once round past all of them.
    std::array<bool,StationCount> been{}; int at=0; for(int k=0;k<StationCount;k++) { assert(!been[size_t(at)]); been[size_t(at)]=true; at=StationNext(at); }
    assert(at==0);
    std::puts("PASS  line, gradients, curves, tunnels and bridges");
}

void Roads()
{
    const bool loose=std::getenv("RAIL_LOOSE");
    Atlas atlas;
    // Every road the line crosses on the level has a crossing, and every crossing lies on a road.
    const auto& line=RailLine();
    std::vector<double> found;
    for(const Street& st:atlas.Roads()) {
        const size_t n=st.line.size();
        for(size_t k=0;k+(st.closed?0:1)<n;k++) {
            const Waypoint &a=st.line[k],&b=st.line[(k+1)%n];
            for(size_t i=0;i<line.size();i++) {
                const RailPoint &p=line[i],&q=line[(i+1)%line.size()];
                const double rx=q.x-p.x,ry=q.y-p.y,ux=b.x-a.x,uy=b.y-a.y,d=rx*uy-ry*ux;
                if(std::abs(d)<1e-9) continue;
                const double t=((a.x-p.x)*uy-(a.y-p.y)*ux)/d,v=((a.x-p.x)*ry-(a.y-p.y)*rx)/d;
                if(t<0. || t>=1. || v<0. || v>=1.) continue;
                const double at=(i+t)*Rail::Step;
                const RailSpan* r=RailSpanAt(at);
                const double road=a.z+(b.z-a.z)*v,rails=RailAt(at).z;
                if(loose) std::printf("  road over or under or across: at %.0f, {%.2f,%.2f,%.3f,%.1f}, road %.1f rails %.1f, %s\n",at,p.x+rx*t,p.y+ry*t,std::atan2(uy,ux),st.width*.5,road,rails,!r?"on the ground":r->name);
                if(r && r->on!=Footing::Land) { assert(loose || std::abs(rails-road)>4.5); continue; }
                if(road>rails+6.) continue;       // the road goes over it
                bool known=false;
                for(const LevelCrossing& c:Crossings()) known|=std::abs(RailAhead(c.at,at+RailLength()*.5)-RailLength()*.5)<6.;
                if(!known) std::printf("  road without a crossing at %.0f (%.0f,%.0f)\n",at,p.x,p.y);
                assert(known || loose);
                found.push_back(at);
            }
        }
    }
    for(const LevelCrossing& c:Crossings()) {
        const RailPoint p=RailAt(c.at);
        Pose road;
        assert(atlas.OnRoad(p.x,p.y,c.half+1.,road));
        // The road keeps its height on the crossing, and so do the rails.
        if(std::abs(Surface(p.x,p.y)-p.z)>=.06) std::printf("  crossing %.0f: road %.2f rails %.2f\n",c.at,Surface(p.x,p.y),p.z);
        assert(std::abs(Surface(p.x,p.y)-p.z)<.06);
    }
    // Nothing is planted or built on the line or beside the stations.
    for(const Station& st:Stations()) { const Pose p=Beside(st.at,st.side*(Rail::Edge+Rail::Width*.5)); assert(Reserved(p.x,p.y)); }
    std::printf("PASS  %zu road crossings, all with barriers\n",found.size());
}

void Bed()
{
    Game g;
    int wrong=0;
    for(double s=0.;s<RailLength();s+=7.) {
        const RailPoint p=RailAt(s);
        const RailSpan* r=RailSpanAt(s);
        const double floor=g.Floor(p.x,p.y,p.z+.5);
        // He stands on the sleepers, on the deck of a bridge or on the floor of a tunnel.
        if(!(std::abs(floor-(p.z-Rail::Ballast))<.08 || (!r && floor>p.z-Rail::Ballast && floor<p.z+.1))) { std::printf("  floor at %.0f: %.2f rails %.2f\n",s,floor,p.z); ++wrong; }
        if(r && r->on==Footing::Tunnel && s>r->from+20. && s<r->to-20.) {
            // Above it lies the hill, as it was.
            assert(g.Floor(p.x,p.y,p.z+60.)>p.z+7. || std::getenv("RAIL_LOOSE"));
            assert(InTunnel(p.x,p.y,p.z+1.) && !InTunnel(p.x,p.y,p.z+40.));
        }
    }
    assert(!wrong);
    // Every platform lies level with the floor of the carriages, and the square beside it a step lower.
    for(int k=0;k<StationCount;k++) {
        const Station& st=Stations()[k];
        const RailPoint r=RailAt(st.at);
        const RailSpan* aloft=RailSpanAt(st.at);
        for(double along:{-50.,0.,50.}) {
            const RailPoint q=RailAt(st.at+along);
            assert(std::abs(q.z-r.z)<.15);
            const Pose on=Beside(st.at+along,st.side*(Rail::Edge+3.));
            if(std::abs(g.Floor(on.x,on.y,q.z+2.)-(q.z+Rail::Floor))>=.01) std::printf("  platform of %s: %.2f, floor %.2f\n",st.name,q.z+Rail::Floor,g.Floor(on.x,on.y,q.z+2.));
            assert(std::abs(g.Floor(on.x,on.y,q.z+2.)-(q.z+Rail::Floor))<.01);
            assert(StationNear(on.x,on.y,q.z+Rail::Floor,1.)==k);
            const Pose yard=Beside(st.at+along,st.side*(Rail::Edge+Rail::Width+6.));
            const double step=q.z+Rail::Floor-Surface(yard.x,yard.y);
            if(!aloft && !(step>.2 && step<.55)) std::printf("  square of %s at %.0f,%.0f (line %.0f): step of %.2f\n",st.name,yard.x,yard.y,st.at+along,step);
            assert(aloft || (step>.2 && step<.55));
        }
        for(double e:{-1.,1.}) if(const RailSpan* other=RailSpanAt(st.at+e*Rail::Halfway);!other!=!aloft) std::printf("  the platform of %s (%.0f) lies half on %s (%.0f to %.0f)\n",st.name,st.at,other?other->name:aloft->name,other?other->from:aloft->from,other?other->to:aloft->to);
        assert(!RailSpanAt(st.at-Rail::Halfway)==!aloft && !RailSpanAt(st.at+Rail::Halfway)==!aloft);       // all of it on the ground, or all of it on one bridge
        for(const LevelCrossing& c:Crossings()) assert(std::abs(RailAhead(c.at,st.at+RailLength()*.5)-RailLength()*.5)>Rail::Halfway+c.half);
    }
    std::puts("PASS  track bed, bridge decks, tunnels under whole hills, level platforms");
}

// Over the mouth of every tunnel the hill is whole again: from above he stands on it, it covers the masonry, and beside the portal nobody walks in under it.
void Lids()
{
    Game g; int mouths=0,wrong=0;
    for(const RailSpan& v:RailSpans()) if(v.on==Footing::Tunnel && v.to-v.from>44.) for(double hand:{1.,-1.}) {
        ++mouths; double low=1e9,gap=0.; int holes=0;
        double before[13]={};
        for(int j=0;j<=16;j++) for(int i=0;i<13;i++) {
            const RailPoint p=RailAt(hand>0.?v.from+1.2+j:v.to-1.2-j); const double off=i-6.;
            const double x=p.x-std::sin(p.yaw)*off,y=p.y+std::cos(p.yaw)*off,lid=RailLid(x,y);
            if(lid<-1e8) { ++holes; continue; }
            low=std::min(low,lid-p.z);
            const double floor=g.Floor(x,y,lid+1.);
            if(std::abs(floor-lid)>.02) { std::printf("  over %s (%.0f): lid %.2f, he stands at %.2f\n",v.name,hand>0.?v.from:v.to,lid,floor); ++wrong; }
            if(std::abs(off)<4. && std::abs(g.Floor(x,y,p.z)-(p.z-Rail::Ballast))>.08) { std::printf("  in %s the floor is not the track bed\n",v.name); ++wrong; }
            if(j) gap=std::max(gap,std::abs(lid-before[i]));
            before[i]=lid;
        }
        // Where the sheet ends and the land takes over.
        double seam=0.; const RailPoint a=RailAt(hand>0.?v.from+17.7:v.to-17.7),b=RailAt(hand>0.?v.from+18.6:v.to-18.6);
        for(double off:{-6.,-3.,0.,3.,6.}) {
            const double l=RailLid(a.x-std::sin(a.yaw)*off,a.y+std::cos(a.yaw)*off),t=Terrain(b.x-std::sin(b.yaw)*off,b.y+std::cos(b.yaw)*off);
            if(l>-1e8) seam=std::max(seam,std::abs(l-t));
        }
        std::printf("  %-14s %6.0f  lowest %.1f over the rails, steepest metre %.1f, seam %.1f, %d open\n",v.name,hand>0.?v.from:v.to,low,gap,seam,holes);
        if(low<8. || seam>4. || holes>40) ++wrong;
    }
    assert(mouths>10 && !wrong);
    std::puts("PASS  the hill is whole over every mouth");
}

void Tunnel()
{
    // From the cutting in front of the longest tunnel, along the track right through it.
    Game g;
    // The longest one.
    const RailSpan* longest=nullptr;
    for(const RailSpan& v:RailSpans()) if(v.on==Footing::Tunnel && (!longest || v.to-v.from>longest->to-longest->from)) longest=&v;
    const RailSpan& r=*longest;
    Put(g,Beside(r.from-60.,0.));
    for(int i=0;i<TrainCount;i++) g.rail.trains[size_t(i)].s=std::fmod(r.to+3000.+i*400.,RailLength());
    Control c; c.go=1.; c.boost=true;
    double highest=-1e9;
    for(int i=0;i<30*240;i++) {
        c.viewYaw=RailAt(r.from-60.+i/30.*9.).yaw;
        double s=0.,side=0.,z=0.;
        RailNear(g.Player().x,g.Player().y,40.,s,side,z);
        c.viewYaw=RailAt(s+6.).yaw-std::clamp(side,-1.,1.)*.4;
        g.Step(c,1./30.);
        highest=std::max(highest,g.Player().z-z);
        if(s>r.to+30. && s<r.to+200.) break;
    }
    double s=0.,side=0.,z=0.;
    assert(RailNear(g.Player().x,g.Player().y,40.,s,side,z) && s>r.to+20. && std::abs(side)<Rail::Bore);
    assert(highest<2.);
    std::printf("PASS  walked through the %s\n",r.name);
}

// No rock of the land stands in a tunnel: neither the pieces of cliff nor the great rocks, that lie there without asking what is below them.
void Bores()
{
    int wrong=0,near=0;
    const auto look=[&](const char* what,int kind,double x0,double y0,double z0,double yaw,double size,double deep) {
        double s=0.,a=0.,z=0.; if(!RailNear(x0,y0,95.,s,a,z)) return;
        const auto& k=zuid::RockKinds[kind]; const double c=std::cos(yaw),t=std::sin(yaw); int inside=0,stands=0; ++near;
        for(int i=0;i<k.n;i++) { const auto& b=k.box[i];
            for(double u=-b.hx;u<=b.hx+.01;u+=std::max(.2,double(b.hx)/6.)) for(double v=-b.hy;v<=b.hy+.01;v+=std::max(.2,double(b.hy)/12.)) for(double h=std::max(double(b.low),-20.);h<=b.top;h+=.8) {
                const double lx=(b.x+u)*size*deep,ly=(b.y+v)*size,px=x0+lx*c-ly*t,py=y0+lx*t+ly*c,pz=z0+h*size; if(!RailNear(px,py,9.,s,a,z) || pz<z || pz>z+6.6) continue;
                const RailSpan* r=RailSpanAt(s); inside+=r && r->on==Footing::Tunnel && std::abs(a)<Rail::Bore;
                if(pz>z+1. && pz<z+5.) for(const Station& st:Stations()) stands+=std::abs(s-st.at)<Rail::Halfway && a*st.side>1.7 && a*st.side<Rail::Edge+Rail::Width+.3; } }
        if(stands) { ++wrong; std::printf("%s of kind %s at (%.1f,%.1f) stands on a platform, around %.0f along the line\n",what,k.name,x0,y0,s); }
        if(inside) { ++wrong; std::printf("%s of kind %s at (%.0f,%.0f) stands in the tunnel, around %.0f along the line\n",what,k.name,x0,y0,s); }
    };
    for(const auto& r:zuid::Cliffs()) look("a cliff",r.kind,r.x,r.y,r.z,r.yaw,r.size,r.deep);
    for(const auto& r:zuid::Rocks()) look("a rock",r.kind,r.x,r.y,r.z,r.yaw,r.size,1.);
    std::printf("%d rocks near the line, %d in a tunnel or on a platform\n",near,wrong);
    assert(!wrong);
    std::puts("PASS  no rock stands in a tunnel or on a platform");
}

void Trains()
{
    Game g;
    Away(g);
    const double L=RailLength();
    std::array<int,StationCount> stops{};
    std::array<int,TrainCount> last; last.fill(-1);
    double least=1e9,over=0.;
    int downs=0;
    for(int i=0;i<30*60*40;i++) {
        g.Step(none,1./30.);
        for(int k=0;k<TrainCount;k++) {
            const Train& t=g.rail.trains[size_t(k)];
            if(t.stop>=0 && t.stop!=last[k] && t.Passengers()) ++stops[t.stop];
            last[k]=t.stop;
            over=std::max(over,t.speed-std::min(t.Top(),RailLimit(t.s)));
            assert(t.s>=0. && t.s<L);
            // A train is never on a crossing with the barriers up.
            for(int c=0;c<int(Crossings().size());c++) {
                const double past=RailAhead(Crossings()[c].at,t.s);
                if(past<t.Length() && t.speed>.5) { assert(g.rail.barrier[c]>.99); ++downs; }
            }
        }
        least=std::min(least,Gap(g));
    }
    // And the barriers open again when no train is near.
    for(int c=0;c<int(Crossings().size());c++) if(!g.rail.shut[c]) assert(g.rail.barrier[c]<1.);
    std::printf("  40 minutes: closest %.0f m, fastest over the limit %.2f m/s, stops", least,over);
    for(int k:stops) std::printf(" %d",k);
    std::puts("");
    assert(least>Railway::Spacing*.65 && over<.3 && (downs>0 || Crossings().empty()));
    for(int k:stops) assert(k>=2);
    std::puts("PASS  the trains: distance kept, limits kept, every station served, barriers down");
}

void Traffic()
{
    // The traffic of the island stops in front of the barriers, and goes on when they open.
    RoadNetwork roads;
    for(const LevelCrossing& c:Crossings()) {
        const RailPoint r=RailAt(c.at);
        roads.gates.push_back({r.x,r.y,r.yaw,c.half,false});
    }
    roads.Build();
    std::printf("  %d lanes and turns cross the rails\n",roads.GateLanes());
    if(Crossings().empty()) { std::puts("PASS  no road crosses it on the level"); return; }
    assert(roads.GateLanes()>=int(Crossings().size()));
    const auto on=[&](const Driver& d,int& which) {
        for(int k=0;k<int(Crossings().size());k++) {
            const RoadNetwork::Gate& g=roads.gates[k];
            const double dx=d.p.x-g.x,dy=d.p.y-g.y,c=std::cos(g.yaw),n=std::sin(g.yaw);
            const double t=d.p.yaw-g.yaw,reach=RoadNetwork::HalfLength(d.type)*std::abs(std::sin(t))+RoadNetwork::HalfWidth(d.type)*std::abs(std::cos(t));
            if(std::abs(dy*c-dx*n)<2.4+reach && std::abs(dx*c+dy*n)<g.half+6.) { which=k; return true; }
        }
        return false;
    };
    int crossed=0,ran=0,waiting=0;
    std::vector<int> was(roads.Cars().size(),-1);
    for(int round=0;round<3;round++) {
        for(auto& g:roads.gates) g.shut=true;
        for(int i=0;i<30*90;i++) {
            roads.Step(1./30.,{9000.,9000.},false,false);
            if(i<30*8) continue;   // who was on the crossing when the bells began has left it
            for(const Driver& d:roads.Cars()) { int k=-1; if(on(d,k)) { ++ran; std::printf("  car on crossing %d\n",k); } }
        }
        for(const Driver& d:roads.Cars()) for(const auto& g:roads.gates)
            if(std::hypot(d.p.x-g.x,d.p.y-g.y)<40. && d.p.speed<.3) { ++waiting; break; }
        for(auto& g:roads.gates) g.shut=false;
        for(int i=0;i<30*60;i++) {
            roads.Step(1./30.,{9000.,9000.},false,false);
            for(size_t j=0;j<roads.Cars().size();j++) { int k=-1; if(on(roads.Cars()[j],k) && was[j]!=k) { ++crossed; was[j]=k; } else if(k<0) was[j]=-1; }
        }
    }
    std::printf("  shut: %d cars on the rails, %d waiting; open: %d crossings\n",ran,waiting,crossed);
    assert(ran==0 && waiting>0 && crossed>0);
    std::puts("PASS  cars wait at closed barriers and cross when they open");
}

void Ride()
{
    Game g;
    // He walks onto the platform of his own halt. A train comes soon.
    const int home=Named("mijnhuis"),second=StationNext(home),third=StationNext(second);
    const Station& st=Stations()[home];
    assert(std::string(st.name)=="Mijn huis");
    Put(g,Beside(st.at,st.side*(Rail::Edge+3.)));
    int seconds=0;
    bool front=false;
    while(g.rail.Boardable(g,front)<0 && seconds<120) { Go(g,none,1.); ++seconds; }
    Await(g,front);
    std::printf("  a train after %d s\n",seconds);
    assert(seconds<75);
    // In through the door beside him.
    Press(g);
    assert(g.rail.aboard>=0 && !g.rail.cab);
    const int train=g.rail.aboard;
    // He walks to the back of the carriage and back again.
    const double sat=g.rail.seat;
    Control walk; walk.go=1.; walk.viewYaw=RailAt(g.rail.trains[train].s).yaw+Pi;
    Go(g,walk,2.);
    assert(g.rail.seat>sat+2.);
    // It leaves, and stops at the next station: Oude stad. He gets out there.
    int t=0;
    while(!(g.rail.events&Railway::Arrived) && t<30*200) { g.rail.events&=~Railway::Arrived; g.Step(none,1./30.); ++t; if(g.rail.events&Railway::Arrived) break; }
    assert(g.rail.aboard==train && g.rail.trains[train].stop==second);
    Press(g);
    assert(g.rail.aboard<0 && g.active==Foot && StationNear(g.Player().x,g.Player().y,g.Player().z,1.)==second);
    Go(g,none,2.);
    assert(!g.airborne && StationNear(g.Player().x,g.Player().y,g.Player().z,1.)==second);
    // Back in, and out while it runs: it halts for him beside the track, or at the next one, and never carries him past that.
    Await(g,front);
    Press(g);
    assert(g.rail.aboard>=0);
    for(int i=0;i<120 && g.rail.trains[g.rail.aboard].speed<5.;i++) Go(g,none,.5);
    Press(g);
    assert(g.rail.leaving && g.rail.aboard>=0);
    const double before=RailAhead(g.rail.trains[g.rail.aboard].s,StopMark(third)); double gone=0.;
    for(int i=0;i<30*240 && g.rail.aboard>=0;i++) { g.Step(none,1./30.); gone+=1./30.; }
    double at=0.,off=0.,rails=0.; const bool near=RailNear(g.Player().x,g.Player().y,Rail::Edge+4.,at,off,rails);
    std::printf("  asked to get out on the move: out after %.0f s, %s\n",gone,StationNear(g.Player().x,g.Player().y,g.Player().z,1.)==third?"at the next station":"beside the track");
    assert(g.rail.aboard<0 && near && RailAhead(at,StopMark(third))<before+Rail::Halfway*2. && gone<100.);
    Put(g,Beside(Stations()[size_t(third)].at,Stations()[size_t(third)].side*(Rail::Edge+3.)));
    // The reset button takes him out at once, onto a platform; the map takes him anywhere.
    Await(g,front);
    Press(g);
    for(int i=0;i<120 && g.rail.trains[g.rail.aboard].speed<10.;i++) Go(g,none,.5);
    Control reset; reset.reset=true; g.Step(reset,1./30.);
    assert(g.rail.aboard<0 && g.active==Foot && StationNear(g.Player().x,g.Player().y,g.Player().z,2.)>=0);
    Await(g,front);
    Press(g);
    assert(g.rail.aboard>=0);
    const Pose far=Lonely();
    g.Teleport(far.x,far.y,0.);
    Go(g,none,1.);
    assert(g.rail.aboard<0 && std::hypot(g.Player().x-far.x,g.Player().y-far.y)<60.);
    std::puts("PASS  riding: board, walk, get off, ask to get off, reset, map");
}

void Cab()
{
    Game g;
    const int k=Named("containerhaven");
    const Station& st=Stations()[k];
    // An express stands at the platform; the others are far away.
    for(int i=0;i<TrainCount;i++) g.rail.trains[size_t(i)].s=std::fmod(st.at+3000.+i*(RailLength()-4500.)/TrainCount,RailLength());
    Train& t=g.rail.trains[0];
    t.s=StopMark(k); t.stop=k; t.dwell=20.;
    Put(g,Beside(t.s-6.,st.side*(Rail::Edge+1.5)));
    bool front=false;
    assert(g.rail.Boardable(g,front)==0 && front);
    Press(g);
    assert(g.rail.aboard==0 && g.rail.cab && t.driven);
    // Full speed ahead: the train keeps to the curves by itself.
    Control gas; gas.go=1.;
    double over=0.;
    for(int i=0;i<30*40;i++) { g.Step(gas,1./30.); over=std::max(over,t.speed-RailLimit(t.s)); }
    assert(t.speed>15. && over<.3);
    // A train stands in the way: he cannot run into it.
    for(int i=2;i<TrainCount;i++) { Train& q=g.rail.trains[size_t(i)]; q.s=std::fmod(t.s+2500.+i*(RailLength()-5000.)/TrainCount,RailLength()); q.stop=-1; }
    Train& other=g.rail.trains[1];
    other.s=std::fmod(t.s+700.,RailLength()); other.speed=0.; other.stop=-1; other.dwell=0.;
    const double was=other.s;
    for(int i=0;i<30*90;i++) { g.Step(gas,1./30.); other.s=was; other.speed=0.; }
    const double room=RailAhead(t.s,other.s-other.Length());
    std::printf("  stopped %.0f m behind the train in front\n",room);
    assert(room>25. && t.speed<.5);
    for(int i=1;i<TrainCount;i++) { Train& q=g.rail.trains[size_t(i)]; q.s=std::fmod(t.s+6000.+(i-1)*(RailLength()-8000.)/TrainCount,RailLength()); q.stop=-1; }
    // On to the next station: brake so that the train stands along the platform.
    int nextStop=-1;
    for(int k2=0;k2<StationCount;k2++)
        if(RailAhead(t.s,StopMark(k2))>300. && (nextStop<0 || RailAhead(t.s,StopMark(k2))<RailAhead(t.s,StopMark(nextStop)))) nextStop=k2;
    const double mark=StopMark(nextStop);
    g.rail.events=0;
    for(int i=0;i<30*400;i++) {
        const double d=RailAhead(t.s,mark);
        Control c;
        const double want=std::sqrt(2.*.9*std::max(0.,d-3.));
        if(t.speed>want+.5) c.brake=1.; else if(t.speed<want-.5 && d>4.) c.go=.8;
        if(d<4. || d>RailLength()-20.) { c.go=0.; c.brake=1.; }
        g.Step(c,1./30.);
        if(t.stop==nextStop) break;
    }
    std::printf("  stopped at %s, %.1f m from the mark\n",Stations()[nextStop].name,RailAhead(t.s,mark));
    assert(t.stop==nextStop && (g.rail.events&Railway::NiceStop) && g.rail.good==1);
    // Out onto the platform; the train goes on by itself.
    Press(g);
    assert(g.rail.aboard<0 && !t.driven && StationNear(g.Player().x,g.Player().y,g.Player().z,1.)==nextStop);
    Go(g,none,40.);
    assert(t.stop<0 || t.stop!=nextStop);
    std::puts("PASS  driving: the cab, the limits, the train in front, a good stop");
}

void Safety()
{
    // He stands on the track far ahead: the train stops in front of him.
    Game g;
    // Half a kilometre of plain line: no station, crossing, bridge or tunnel.
    double him=0.;
    for(double s=600.;s<RailLength() && him<=0.;s+=10.) {
        bool free=true;
        for(double k=-560.;k<=60. && free;k+=4.) {
            free=!RailSpanAt(s+k);
            for(int j=0;j<StationCount;j++) free&=RailAhead(s+k,StopMark(j))>130. && RailAhead(StopMark(j),s+k)>30.;
            for(const LevelCrossing& c:Crossings()) free&=RailAhead(s+k,c.at)>30. && RailAhead(c.at,s+k)>30.;
        }
        if(free) him=s;
    }
    assert(him>0.);
    for(int i=1;i<TrainCount;i++) g.rail.trains[size_t(i)].s=std::fmod(him-550.+(RailLength()-1500.)/TrainCount*i+700.,RailLength());
    Train& t=g.rail.trains[0];
    t.s=him-550.; t.stop=-1; t.speed=25.;
    Put(g,Beside(him,0.));
    for(int i=0;i<30*60;i++) g.Step(none,1./30.);
    double s=0.,side=0.,z=0.;
    RailNear(g.Player().x,g.Player().y,5.,s,side,z);
    const double room=RailAhead(t.s,s);
    std::printf("  stopped %.0f m before him\n",room);
    assert(t.speed<.1 && room>5. && room<40. && t.horns>0 && !(g.rail.events&Railway::Hopped));
    // He walks off; it goes on.
    Put(g,Beside(him,6.));
    Go(g,none,20.);
    assert(t.speed>3.);
    // He jumps down right in front of a fast train: he hops aside and is never under it.
    g.rail.events=0;
    t.speed=28.;
    Put(g,Beside(t.s+6.,.3));
    for(int i=0;i<30*4;i++) {
        g.Step(none,1./30.);
        RailNear(g.Player().x,g.Player().y,8.,s,side,z);
        const bool under=std::abs(side)<Rail::Body && RailAhead(s,t.s)<t.Length() && g.Player().z<z+3.;
        assert(!under);
    }
    assert(g.rail.events&Railway::Hopped);
    // His car left on a crossing is pushed off before the train gets there, and the train goes on.
    if(Crossings().empty()) { std::puts("PASS  safety: stops for him, he hops aside"); return; }
    Game h;
    const LevelCrossing& c=Crossings()[Crossings().size()/2];
    for(int i=1;i<TrainCount;i++) h.rail.trains[size_t(i)].s=std::fmod(c.at-900.+(RailLength()-2500.)/TrainCount*i+1500.,RailLength());
    Train& u=h.rail.trains[0];
    u.s=c.at-900.; u.speed=20.; u.stop=-1;
    const RailPoint at=RailAt(c.at);
    h.fleet[Rally]={at.x,at.y,at.z,c.yaw};
    Away(h);
    // Until the train is past; a stop at a station on the way takes its time.
    for(int i=0;i<30*150 && !(i>30*20 && RailAhead(c.at,u.s)>1. && RailAhead(c.at,u.s)<RailLength()*.5);i++) h.Step(none,1./30.);
    RailNear(h.fleet[Rally].x,h.fleet[Rally].y,30.,s,side,z);
    std::printf("  his car %.1f m beside the track, the train %.0f m past the crossing\n",side,RailAhead(c.at,u.s));
    assert(std::abs(side)>Rail::Body+1. && RailAhead(c.at,u.s)<RailLength()*.5);
    // He drives onto the track in front of it: the car is pushed off, he is fine.
    h.rail.events=0;
    u.s=c.at-60.; u.speed=24.; u.stop=-1;
    h.fleet[Rally]={at.x,at.y,at.z,c.yaw};
    h.SetActiveForTest(Rally);
    for(int i=0;i<30*5;i++) {
        h.Step(none,1./30.);
        RailNear(h.Player().x,h.Player().y,8.,s,side,z);
        assert(!(std::abs(side)<Rail::Body && RailAhead(s,u.s)<u.Length() && h.Player().z<z+3.));
    }
    assert((h.rail.events&Railway::Tossed) || u.speed<.5);
    assert(h.active==Rally);
    std::puts("PASS  safety: stops for him, he hops aside, cars are pushed off the track");
}
}

// Sidings lie on their own flat bed, with room between the trains and the wagons that wait; signals follow the trains.
void Side()
{
    Game g;
    assert(RailSidings().size()>=1);           // where the land lies level enough; the goods train needs at least one
    for(const RailSiding& v:RailSidings()) {
        for(double s=v.from+4.;s<v.to;s+=3.) {
            const double out=SidingOut(v,s);
            const Pose p=Beside(s,v.side*out);
            assert(std::abs(g.Floor(p.x,p.y,p.z+.5)-(p.z-Rail::Ballast))<.05);
            for(double w:{-2.6,2.6}) { const Pose q=Beside(s,v.side*(out+w)); assert(q.z-Rail::Bed-Terrain(q.x,q.y)<.25 && Terrain(q.x,q.y)<q.z-.3); }
        }
        for(int n=0;n<v.count;n++) {
            const Pose p=Beside(SidingWagon(v,n),v.side*SidingAside);
            assert(SidingOut(v,SidingWagon(v,n)-7.)>SidingAside-.05 && RailSolid(p.x,p.y,p.z+1.,.3));
        }
        const Pose clear=Beside(SidingWagon(v,0),v.side*(Rail::Body+.1));
        assert(!RailSolid(clear.x,clear.y,clear.z+1.,.3));
    }
    // Beside a train that stands there, and between the posts of every platform, he can walk from one end to the other.
    for(int k=0;k<StationCount;k++) {
        const Station& st=Stations()[k];
        for(double along=-50.;along<=50.;along+=.5) for(double out:{Rail::Edge+.7,Rail::Edge+4.4}) {
            const Pose p=Beside(st.at+along,st.side*out);
            if(RailSolid(p.x,p.y,p.z+Rail::Floor,.35)) std::printf("  %s: something stands at %.1f, %.1f out\n",st.name,along,out);
            assert(!RailSolid(p.x,p.y,p.z+Rail::Floor,.35));
        }
    }
    // Forty minutes: every signal changes, and no train passes one that says stop.
    Away(g);
    const int n=int(RailSignals().size());
    std::vector<int> seen(size_t(n),0);
    int passed=0,wrong=0;
    std::array<double,TrainCount> was;
    for(int i=0;i<TrainCount;i++) was[size_t(i)]=g.rail.trains[size_t(i)].s;
    double open=0.;
    for(int i=0;i<30*60*40;i++) {
        std::vector<int> shows;
        for(int k=0;k<n;k++) { shows.push_back(SignalShows(g.rail,k)); seen[size_t(k)]|=1<<shows.back(); }
        g.Step(none,1./30.);
        for(int t=0;t<TrainCount;t++) {
            const double now=g.rail.trains[t].s,moved=RailAhead(was[t],now);
            for(int k=0;k<n;k++) if(moved<40. && moved>0. && RailAhead(was[t],RailSignals()[k].at)<=moved) { ++passed; wrong+=shows[size_t(k)]==0; }
            was[t]=now;
            open=std::max(open,g.rail.Doors(t));
            if(g.rail.trains[t].speed>.05) assert(g.rail.Doors(t)<=0.);
        }
    }
    int still=0;
    for(int v:seen) still+=(v&5)!=5;
    std::printf("  %d signals, passed %d times, %d times at red, %d never changed; doors open to %.2f\n",n,passed,wrong,still,open);
    assert(passed>100 && !wrong && !still && open>.99);
    std::puts("PASS  sidings, platforms free to walk, signals and doors");
}

// The lever: whichever train he asks for comes to where he stands, and nobody sees one jump.
void Lever()
{
    double longest=0.,total=0.; int asked=0,seen=0;
    for(int k=0;k<StationCount;k++) for(int want=0;want<TrainLooks;want++) {
        Game g;
        Go(g,none,20.+37.*((k*4+want)%9));
        const Pose at=Railway::LeverAt(k); const Station& st=Stations()[size_t(k)];
        Pose p=at; p.x-=.9*std::cos(at.yaw); p.y-=.9*std::sin(at.yaw);
        Put(g,p);
        Go(g,none,.5);
        assert(!RailSolid(g.Player().x,g.Player().y,g.Player().z+.5,.3));
        assert(g.rail.AtLever(g)==k);
        for(int i=0;i<4 && (g.rail.wish<0 || g.rail.wish%TrainLooks!=want);i++) { const int was=g.rail.pulls; g.rail.Pull(g); assert(g.rail.pulls==was+1 && g.rail.Coming(k)==g.rail.wish); }
        assert(g.rail.wish%TrainLooks==want);
        const int asks=g.rail.wish;
        double t=0.; bool here=false;
        std::array<double,TrainCount> was; for(int i=0;i<TrainCount;i++) was[size_t(i)]=g.rail.trains[size_t(i)].s;
        for(;t<200. && !here;t+=1./30.) {
            g.Step(none,1./30.);
            for(int i=0;i<TrainCount;i++) {
                const Train& r=g.rail.trains[size_t(i)];
                if(RailAhead(was[size_t(i)],r.s)>2.) for(double s:{was[size_t(i)],r.s}) for(double b=0.;b<=r.Length();b+=10.) { const RailPoint q=RailAt(s-b); if(std::hypot(q.x-p.x,q.y-p.y)<235.) { ++seen; break; } }
                was[size_t(i)]=r.s;
            }
            if(int(t*30.)%15==0) assert(Gap(g)>20.);
            const Train& r=g.rail.trains[size_t(asks)];
            here=want==3?RailAhead(r.s,StopMark(k))<40. || r.stop==k:r.stop==k;
        }
        if(!here) { std::printf("  %s, train %d: not there after %.0f s\n",st.name,want,t); for(const Train& r:g.rail.trains) std::printf("    s %.0f, %.0f before the mark, speed %.1f stop %d dwell %.1f\n",r.s,RailAhead(r.s,StopMark(k)),r.speed,r.stop,r.dwell); }
        assert(here);
        longest=std::max(longest,t); total+=t; ++asked;
    }
    std::printf("  %d times asked: the train came in %.0f s, at most %.0f s; seen jumping %d\n",asked,total/asked,longest,seen);
    assert(!seen);
    std::puts("PASS  the lever brings the train he wants");
}

// The stars on the platforms lie where he can walk, and he picks them up.
void Stars()
{
    Game g;
    const int before=g.stars;
    for(const RailStar& st:RailStars()) g.AddPickup(Item::Star,st.x,st.y,st.z);
    for(const RailStar& st:RailStars()) {
        Pose p; p.x=st.x-3.; p.y=st.y; p.z=st.z;
        Put(g,p);
        assert(std::abs(g.Player().z-(st.z-1.))<.1);
        Control c; c.go=1.; c.viewYaw=0.;
        for(int k=0;k<60 && g.stars==before+int(&st-&RailStars()[0]);k++) g.Step(c,1./30.);
    }
    std::printf("  %d of %d platform stars\n",g.stars-before,int(RailStars().size()));
    assert(g.stars==before+int(RailStars().size()));
    std::puts("PASS  stars on the platforms");
}

// The stations up in the air: from the street up the stairs onto the platform and down again, up and down with the lift, nowhere over the edge,
// and no leg and no foot of a stair on the asphalt.
void Decks()
{
    int count=0,wrong=0;
    for(int k=0;k<StationCount;k++) {
        const Station& st=Stations()[size_t(k)];
        const RailSpan* aloft=RailSpanAt(st.at);
        const RailDeck* d=RailDeckAt(k);
        if(!aloft || aloft->on!=Footing::Bridge) { assert(!d); continue; }
        if(!d) { std::printf("  %s hangs in the air without a deck\n",st.name); ++wrong; continue; }
        ++count;
        Game g; RailDecks(g); Away(g); Go(g,none,.2);
        std::printf("  %s: floor %.2f, foot %.2f (%zu flights of %.2f m, steps of %.0f cm), lift from %.2f, %zu legs\n",st.name,d->top,d->foot.z,d->flights.size(),d->flights.empty()?0.:d->flights[0].fall,d->flights.empty()?0.:d->flights[0].fall/17.*100.,d->lift.z,d->legs.size());
        if(d->flights.empty() || d->flights[0].fall>3.4) { std::printf("    no stairs\n"); ++wrong; continue; }
        const auto town=[&](const Waypoint& p) { return wijk::Planned(p.x,p.y); };
        for(const auto& l:d->legs) { const Waypoint p=d->At(l.u,l.v); if(town(p) && wijk::Driven(p.x,p.y)) { std::printf("    a leg on the street at u %.1f v %.1f\n",l.u,l.v); ++wrong; } }
        for(double a:{.5,2.5}) for(double b:{-2.,0.,2.}) {
            const Waypoint p=d->At(d->foot.x+d->du*a-d->dv*b,d->foot.y+d->dv*a+d->du*b);
            if(town(p) && (wijk::Driven(p.x,p.y) || wijk::Housed(p.x,p.y))) { std::printf("    the foot of the stairs is %s at u %.1f v %.1f\n",wijk::Driven(p.x,p.y)?"on the street":"in a house",d->foot.x+d->du*a-d->dv*b,d->foot.y+d->dv*a+d->du*b); wrong+=wijk::Driven(p.x,p.y); break; }
        }
        // Up: he walks straight on from the street until he stands on the platform.
        const double up=std::atan2(d->At(-d->du,-d->dv).y-d->y,d->At(-d->du,-d->dv).x-d->x);
        const Waypoint start=d->At(d->foot.x+d->du*3.2,d->foot.y+d->dv*3.2);
        Pose p; p.x=start.x; p.y=start.y; p.z=d->foot.z; p.yaw=up; Put(g,p);
        std::printf("    he starts at %.2f (foot %.2f)\n",g.Player().z,d->foot.z);
        if(std::abs(g.Player().z-d->foot.z)>1.2) ++wrong;
        Control walk; walk.go=1.; walk.viewYaw=up;
        double most=0.; int secs=0; double z0=g.Player().z;
        while(secs<900 && g.Player().z<d->top-.02) { Go(g,walk,1./30.); most=std::max(most,g.Player().z-z0); z0=g.Player().z; ++secs; }
        std::printf("    up the stairs in %.1f s, largest step %.2f m, at %.2f\n",secs/30.,most,g.Player().z);
        if(g.Player().z<d->top-.02) { const Pose& q=g.Player(); std::printf("    STUCK at (%.1f,%.1f,%.2f)\n",q.x,q.y,q.z); ++wrong; continue; }
        // Over the deck to the platform, past the building.
        const double lane=d->half-3.;
        for(const Waypoint& to:{d->At(lane,d->out-7.),d->At(lane,9.6),d->At(lane-1.,Rail::Edge+2.5)}) {
            for(int i=0;i<900 && std::hypot(to.x-g.Player().x,to.y-g.Player().y)>.5;i++) { walk.viewYaw=std::atan2(to.y-g.Player().y,to.x-g.Player().x); Go(g,walk,1./30.); }
        }
        if(StationNear(g.Player().x,g.Player().y,g.Player().z,.3)!=k) { const Pose& q=g.Player(); std::printf("    he does not reach the platform: (%.1f,%.1f,%.2f)\n",q.x,q.y,q.z); ++wrong; }
        // Nowhere over the edge: against every railing for three seconds, straight and slanting, walking and running with a jump.
        for(const auto& e:d->edges) for(double t:{.02,.3,.5,.7,.98}) for(double slant:{-.7,0.,.7}) {
            const double u=e.u0+(e.u1-e.u0)*t,v=e.v0+(e.v1-e.v0)*t,len=std::hypot(e.u1-e.u0,e.v1-e.v0),nu=-(e.v1-e.v0)/len,nv=(e.u1-e.u0)/len;
            const Waypoint in=d->At(u-nu*1.2,v-nv*1.2),out=d->At(u+nu*3.,v+nv*3.); if(v-nv*1.2<7.6) continue;
            Pose q; q.x=in.x; q.y=in.y; q.z=d->top; q.yaw=std::atan2(out.y-in.y,out.x-in.x)+slant; Put(g,q);
            if(g.riding>=0 || std::abs(g.Player().z-d->top)>.6) continue;
            Control run; run.go=1.; run.viewYaw=q.yaw; run.boost=slant!=0.; Go(g,run,2.);
            if(g.riding<0 && g.Player().z<d->top-1. && std::abs(g.Player().z-d->top)>1.) {
                double pu=0.,pv=0.; const double c=std::cos(d->yaw),s=std::sin(d->yaw),dx=g.Player().x-d->x,dy=g.Player().y-d->y; pu=dx*c+dy*s; pv=dy*c-dx*s;
                const bool steps=(pu-d->flights[0].u)*d->du+(pv-d->flights[0].v)*d->dv>-.2 && std::abs((pu-d->flights[0].u)*d->dv-(pv-d->flights[0].v)*d->du)<RailDeck::Half;
                if(!steps) { std::printf("    over the edge at u %.1f v %.1f, to %.2f (u %.1f v %.1f)\n",u,v,g.Player().z,pu,pv); ++wrong; }
            }
        }
        // The lift, up and down.
        for(bool down:{false,true}) {
            const Waypoint l=d->At(d->lift.x,d->lift.y),out=down?d->At(d->lift.x-d->fu*3.4,d->lift.y-d->fv*3.4):d->At(d->lift.x+d->fu*3.4,d->lift.y+d->fv*3.4);
            Game h; RailDecks(h); Away(h); Go(h,none,.1);
            Pose q; q.x=out.x; q.y=out.y; q.z=down?d->top:d->lift.z; q.yaw=walk.viewYaw=std::atan2(l.y-out.y,l.x-out.x); Put(h,q);
            int n=0; for(;n<300 && h.riding<0;n++) Go(h,walk,1./30.);
            int m=0; for(;m<600 && h.riding>=0;m++) Go(h,none,1./30.);
            const double want=down?d->lift.z:d->top;
            std::printf("    the lift %s: %.1f s to walk in, %.1f s on the way, at %.2f\n",down?"down":"up",n/30.,m/30.,h.Player().z);
            if(std::abs(h.Player().z-want)>.3) ++wrong;
            Go(h,walk,1.5); if(std::abs(h.Player().z-want)>1.) { std::printf("    and out of the lift he falls to %.2f\n",h.Player().z); ++wrong; }
        }
    }
    assert(count>0 && !wrong);
    std::printf("PASS  %d stations up in the air: stairs, lift and railings\n",count);
}

// With the measured walls of the real game in place: can he still go everywhere at the stations, from the middle of the platform on? The same walk
// twice, with and without them; what he only reaches without them is cut off. And along the whole line, over the level crossings and to the levers.
void Walls()
{
    if(Measured().empty()) { std::puts("PASS  (no measured walls here)"); return; }
    constexpr double Step=.4,Body=.3,Wide=64.,Out=48.; constexpr int NU=int(2.*Wide/Step)+1,NV=int(Out/Step)+1;
    struct Spot { double u,v,x,y,z; };
    int wrong=0;
    const auto culprit=[](double x,double y,double z,double reach) { const Block* b=nullptr; for(const Block& w:Measured()) if(w.At(z,1.6) && w.Touches(x,y,reach) && (!b || w.halfX*w.halfY>b->halfX*b->halfY)) b=&w; return b; };
    const auto groups=[](std::vector<Spot> all) {                         // what lies together, largest first
        std::vector<std::vector<Spot>> out;
        while(!all.empty()) { std::vector<Spot> one{all.back()}; all.pop_back(); for(size_t i=0;i<one.size();i++) for(size_t k=0;k<all.size();) if(std::abs(all[k].u-one[i].u)<.9 && std::abs(all[k].v-one[i].v)<.9 && std::abs(all[k].z-one[i].z)<1.5) { one.push_back(all[k]); all[k]=all.back(); all.pop_back(); } else ++k; out.push_back(std::move(one)); }
        std::sort(out.begin(),out.end(),[](const auto& a,const auto& b) { return a.size()>b.size(); }); return out;
    };
    for(int k=0;k<StationCount;k++) {
        const Station& st=Stations()[size_t(k)]; const RailPoint c=RailAt(st.at); const double ux=std::cos(c.yaw)*st.side,uy=std::sin(c.yaw)*st.side;
        const auto flood=[&](Game& g) {
            std::vector<std::vector<double>> seen(size_t(NU)*NV); std::vector<Spot> all; std::vector<std::pair<int,int>> at;
            const auto place=[&](int i,int j,double from) {
                const double u=i*Step-Wide,v=j*Step,x=c.x+ux*u-uy*v,y=c.y+uy*u+ux*v; double s=0.,side=0.,z=0.;
                if(!RailNear(x,y,70.,s,side,z) || side*st.side<Rail::Edge+.35) return;
                const double f=g.Floor(x,y,from+.6); if(std::abs(f-from)>.55) return;
                auto& been=seen[size_t(j)*NU+i]; for(double q:been) if(std::abs(q-f)<1.2) return;
                if(g.Obstructed(x,y,f+.25,Body)) return;
                been.push_back(f); all.push_back({u,v,x,y,f}); at.push_back({i,j});
            };
            const int i0=int(Wide/Step),j0=int((Rail::Edge+1.2)/Step)+1; const double z0=c.z+Rail::Floor;
            for(int i=i0-20;i<=i0+20 && all.empty();i++) place(i,j0,z0);
            for(size_t n=0;n<all.size();n++) { const auto [i,j]=at[n]; const double z=all[n].z; for(const auto& d:{std::pair{1,0},std::pair{-1,0},std::pair{0,1},std::pair{0,-1}}) if(i+d.first>=0 && i+d.first<NU && j+d.second>=0 && j+d.second<NV) place(i+d.first,j+d.second,z); }
            return all;
        };
        Game a,b; bare=true; RailDecks(a); Away(a); bare=false; RailDecks(b); Away(b);
        const auto free=flood(a),now=flood(b);
        std::vector<std::vector<double>> got(size_t(NU)*NV); const auto key=[&](const Spot& p) { return size_t(std::lround(p.v/Step))*NU+size_t(std::lround((p.u+Wide)/Step)); };
        for(const Spot& p:now) got[key(p)].push_back(p.z);
        std::vector<Spot> solid,cut; for(const Spot& p:free) { bool in=false; for(double z:got[key(p)]) in|=std::abs(z-p.z)<1.2; if(!in) (b.Obstructed(p.x,p.y,p.z+.25,Body)?solid:cut).push_back(p); }
        std::printf("  %s: %.0f m2 to walk on, %.0f m2 now solid, %.1f m2 cut off\n",st.name,free.size()*Step*Step,solid.size()*Step*Step,cut.size()*Step*Step);
        for(const auto& g:groups(cut)) {
            if(g.size()*Step*Step<2.) break;
            const Spot& p=g[g.size()/2]; std::printf("    CUT OFF %.1f m2 round u %.1f v %.1f (%.1f,%.1f,%.1f)\n",g.size()*Step*Step,p.u,p.v,p.x,p.y,p.z); wrong+=g.size()*Step*Step>6.;
        }
        // On the platform itself: along the train he always has a metre and a half, but for a thin post.
        std::vector<Spot> way; for(const Spot& p:solid) { double s=0.,side=0.,z=0.; if(RailNear(p.x,p.y,9.,s,side,z) && side*st.side<Rail::Edge+1.5 && std::abs(p.z-z-Rail::Floor)<.4 && std::abs(RailAhead(st.at,s)<RailLength()*.5?RailAhead(st.at,s):RailAhead(s,st.at))<Rail::Halfway-1.2) way.push_back(p); }
        for(const auto& g:groups(way)) { const Spot& p=g[g.size()/2]; const Block* w=culprit(p.x,p.y,p.z+.25,Body); if(w && std::max(w->halfX,w->halfY)<.25) continue; std::printf("    IN THE WAY beside the train, u %.1f v %.1f (%.1f,%.1f)",p.u,p.v,p.x,p.y); if(w) std::printf(": wall at %.2f %.2f, half %.2f x %.2f, from %.2f to %.2f",w->x,w->y,w->halfX,w->halfY,w->low-p.z,w->top-p.z); std::puts(""); ++wrong; }
        // The largest things that are solid now, to look at.
        int shown=0; for(const auto& g:groups(solid)) { if(g.size()*Step*Step<4. || shown++>7) break; double u0=1e9,u1=-1e9,v0=1e9,v1=-1e9; for(const Spot& p:g) { u0=std::min(u0,p.u); u1=std::max(u1,p.u); v0=std::min(v0,p.v); v1=std::max(v1,p.v); } const Spot& p=g[g.size()/2]; const Block* w=culprit(p.x,p.y,p.z+.25,Body); std::printf("    solid %.1f m2: u %.1f..%.1f v %.1f..%.1f z %+.1f",g.size()*Step*Step,u0,u1,v0,v1,p.z-c.z-Rail::Floor); if(w) std::printf(", among them %.2f x %.2f, from %.2f to %.2f",w->halfX,w->halfY,w->low-p.z,w->top-p.z); std::puts(""); }
        const Pose l=Railway::LeverAt(k); const double lx=l.x-.9*std::cos(l.yaw),ly=l.y-.9*std::sin(l.yaw); bool near=false; for(const Spot& p:now) near|=std::hypot(p.x-lx,p.y-ly)<.6;
        if(!near) { std::printf("    the lever is out of reach (%.1f,%.1f)\n",lx,ly); ++wrong; }
    }
    // Along the line on foot, also through the tunnels and over the bridges; and over the level crossings, as wide as the road.
    Game a,b; bare=true; Away(a); bare=false; Away(b); int feet=0,shut=0; double last=-1e9;
    for(double s=0.;s<RailLength();s+=.5) for(double off:{-1.1,0.,1.1}) {
        const Pose p=Beside(s,off); const double f=a.Floor(p.x,p.y,p.z+.8); if(a.Obstructed(p.x,p.y,f+.25,Body)) continue;
        ++feet; if(!b.Obstructed(p.x,p.y,f+.25,Body)) continue;
        ++shut; if(s-last>3.) { const Block* w=culprit(p.x,p.y,f+.25,Body); std::printf("    ON THE RAILS at %.1f, %.1f beside (%.1f,%.1f)",s,off,p.x,p.y); if(w) std::printf(": wall half %.2f x %.2f, from %.2f to %.2f",w->halfX,w->halfY,w->low-f,w->top-f); std::puts(""); } last=s;
    }
    int road=0,held=0;
    for(const LevelCrossing& c:Crossings()) { const RailPoint r=RailAt(c.at); const double dx=std::cos(c.yaw),dy=std::sin(c.yaw); double said=-1e9;
        for(double l=-22.;l<=22.;l+=.5) for(double w=-c.half+1.2;w<=c.half-1.19;w+=.5) {
            const double x=r.x+dx*l-dy*w,y=r.y+dy*l+dx*w,f=a.Floor(x,y,r.z+1.5); if(a.Obstructed(x,y,f+.25,.9)) continue; ++road; if(!b.Obstructed(x,y,f+.25,.9)) continue;
            ++held; if(std::abs(l-said)>3.) { const Block* q=culprit(x,y,f+.25,.9); std::printf("    ON A CROSSING at %.0f, %.1f along the road, %.1f aside (%.1f,%.1f)",c.at,l,w,x,y); if(q) std::printf(": wall half %.2f x %.2f, from %.2f to %.2f",q->halfX,q->halfY,q->low-f,q->top-f); std::puts(""); said=l; } } }
    std::printf("  along the line: %d of %d places shut; on %zu crossings %d of %d\n",shut,feet,Crossings().size(),held,road);
    std::printf("  %d faults\n",wrong+(shut>0)+(held>0));
    assert(!wrong && !shut && !held);
    std::puts("PASS  with the measured walls: platforms, squares, levers, rails and crossings");
}

// The bridges with a look of their own: a deck without a gap from end to end, legs that stand on no road, nothing over the bows.
void Bridges()
{
    const Atlas atlas; const char* looks[]={"stone","white","high","timber","yellow","red"};
    int bows=0,legs=0; bool good=true;
    for(const RailBridge& b:RailBridges(atlas.Roads())) {
        const RailSpan& r=RailSpans()[size_t(b.span)];
        if(b.look==RailBridge::Stone) { std::printf("  %-18s %5.0f  stone\n",r.name,r.from); continue; }
        double hole=0.,prev=r.from,reach=0.,where=0.,last=r.from,high=0.; int held=0,own=0;
        for(const auto& p:b.pieces) { hole=std::max(hole,std::abs(p.from-prev)); prev=p.to; own+=p.look>=RailBridge::Yellow; }
        hole=std::max(hole,std::abs(prev-r.to));
        for(const auto& l:b.legs) {
            const RailPoint p=RailAt(l.s);
            // A bow carries itself over its 96 m; everything else wants a leg within reach as long as it hangs in the air.
            const bool carried=std::any_of(b.truss.begin(),b.truss.end(),[&](const RailBridge::Piece& p2) { return p2.from<l.s-1. && p2.to>last+1.; }) && l.s-last<62.;
            for(const auto& p2:b.pieces) if(p2.look>=RailBridge::Yellow && p2.to>last && p2.to<l.s-1.) last=p2.to;      // a bow that comes down on the deck before a platform carries it up to there
            if(l.s-last>reach && !carried && l.look<RailBridge::Yellow && RailAt((l.s+last)*.5).z-Terrain(RailAt((l.s+last)*.5).x,RailAt((l.s+last)*.5).y)>6.) { reach=l.s-last; where=l.s; }
            last=l.s; high=std::max(high,p.z+l.top-l.foot); legs++;
            if(l.bad>.5) { held++; std::printf("    a leg on a road (%.1f) at %.0f: %.0f,%.0f\n",l.bad,l.s,p.x,p.y); }
        }
        for(const auto& p:b.pieces) if(p.look>=RailBridge::Yellow) for(const Station& st:Stations()) if(p.to>st.at-Rail::Halfway && p.from<st.at+Rail::Halfway) { held++; std::printf("    a bow over the platform of %s\n",st.name); break; }
        const bool fine=hole<.01 && held==0 && reach<(b.look==RailBridge::Tall?29.:b.look==RailBridge::Timber?20.:58.);
        std::printf("  %-18s %5.0f..%5.0f  %-6s %3d pieces, %3d legs, highest %3.0f m, longest reach %2.0f m at %.0f, %d bows%s\n",r.name,r.from,r.to,looks[b.look],int(b.pieces.size()),int(b.legs.size()),high,reach,where,own/12,fine?"":"   WRONG");
        good=good && fine; bows+=own/12;
    }
    std::printf("bridges: %d legs, %d bows\n",legs,bows);
    assert(good && bows>=5);
}

// Two of them, each with his own game, and a wire between them that is late and loses things, as a real one is.
struct Couple
{
    struct Side { Game g; Control c; } side[2];
    struct Parcel { double due=0.,at=0.; int to=0; bool shown=false; Topic topic=Topic::None; std::string bytes; };
    std::vector<Parcel> wire; double now=0.,late=.05; int lost=0,count=0; bool cut=false;
    void Step(double dt)
    {
        now+=dt;
        for(int i=0;i<2;i++) {
            Words& w=side[i].g.words; w.on=!cut; w.me=i; w.who=cut?uint8_t(0):uint8_t(1u<<(1-i)); w.clock=now; w.Creeps(dt);
            const Game& o=side[1-i].g; const Pose& p=o.Player(); auto& f=side[i].g.company.all[size_t(1-i)]; f.here=!cut; f.rides=o.active!=Foot; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw;
        }
        for(size_t k=0;k<wire.size();) { Parcel& a=wire[k]; if(a.due>now) { k++; continue; } Words& w=side[a.to].g.words; if(a.shown) w.Saw(a.topic,1-a.to,a.at,a.bytes); else w.Heard(a.topic,1-a.to,a.bytes); wire.erase(wire.begin()+long(k)); }
        for(int i=0;i<2;i++) {
            side[i].g.Step(side[i].c,dt); side[i].c.use=side[i].c.jump=side[i].c.horn=side[i].c.reset=false;
            Words& w=side[i].g.words;
            for(const auto& m:w.out) wire.push_back({now+late*(1.+(count++%5)*.3),now,1-i,false,m.topic,m.bytes});
            w.out.clear();
            for(int t=1;t<int(Topic::Count);t++) if(w.fresh>>t&1u) { if(count++%20==7) { lost++; continue; } wire.push_back({now+late*(1.+(count%7)*.2),now,1-i,true,Topic(t),w.shows[size_t(t)]}); }
            w.fresh=0;
        }
    }
    double Apart(int train) const { const double d=RailAhead(side[0].g.rail.trains[size_t(train)].s,side[1].g.rail.trains[size_t(train)].s); return std::min(d,RailLength()-d); }
};
// The forklift truck: it works all day, its ground is free, and it never touches him.
void Hef()
{
    Game g; Heftruck& h=g.rail.hef; const Pose a=Heftruck::Stack(0),b=Heftruck::Stack(1); const double c=std::cos(a.yaw),d=std::sin(a.yaw);
    std::printf("  its ground: from (%.1f,%.1f) to (%.1f,%.1f), %.2f and %.2f high\n",a.x,a.y,b.x,b.y,a.z,b.z); assert(std::abs(a.z-b.z)<.1);
    for(double u=-1.4;u<=Heftruck::Apart+1.4;u+=.7) for(double v:{-1.5,0.,1.5}) {
        const double x=a.x+u*c-v*d,y=a.y+u*d+v*c; assert(std::abs(Terrain(x,y)-a.z)<.12 && !RailSolid(x,y,a.z+.1,.5));
        double at=0.,side=0.,z=0.; assert(!RailNear(x,y,Rail::Edge+Rail::Width+1.,at,side,z));
        g.crash.Walls(g.walls).Near(x,y,.4,[&](int i) { if(g.walls[size_t(i)].Touches(x,y,.4) && g.walls[size_t(i)].At(a.z+.2,1.6)) { std::printf("  a wall in its way at %.1f,%.1f\n",u,v); assert(false); } });
    }
    // An hour of work with nobody near: every crate goes over and comes back.
    Pose far=a; far.x-=30.*d; far.y+=30.*c; Put(g,far); int thuds=0,most=0; double jump=0.; Pose was=h.At(); std::array<bool,2> full{};
    for(int i=0;i<60*60*20;i++) {
        h.Step(g,1./20.); const Pose p=h.At(); jump=std::max(jump,std::hypot(p.x-was.x,p.y-was.y)*20.); was=p; most=std::max(most,h.hoots);
        std::array<int,Heftruck::Crates> seen{}; for(const auto& s:h.pile) for(int8_t k:s) if(k>=0) seen[size_t(k)]++; if(h.holds>=0) seen[size_t(h.holds)]++;
        for(int k:seen) assert(k==1); full[0]=full[0] || h.Count(0)==3; full[1]=full[1] || h.Count(1)==3;
    }
    thuds=h.thuds; std::printf("  an hour: %d crates carried, at most %.1f m/s, hooted %d times\n",thuds,jump,most); assert(thuds>60 && full[0] && full[1] && jump<2.5 && !most);
    // He stands in its way, wherever that is, and walks round it: it stops, hoots, and goes on when he is gone.
    double least=1e9; int waits=0; h=Heftruck();
    for(int k=0;k<40;k++) {
        for(int i=0;i<int(11.7*30.);i++) h.Step(g,1./30.);
        const Pose at=h.At(); const int hoots=h.hoots; const double u=Heftruck::Clear+1.+std::fmod(k*3.7,Heftruck::Apart-2.*Heftruck::Clear-2.);
        Pose p=a; p.x+=u*c; p.y+=u*d; if(std::hypot(p.x-at.x,p.y-at.y)<4.4) continue;
        Put(g,p); for(int i=0;i<30*14;i++) { h.Step(g,1./30.); const Pose q=h.At(); least=std::min(least,std::hypot(q.x-p.x,q.y-p.y)); assert(!h.Solid(p.x,p.y,p.z+.1,.3)); }
        waits+=h.hoots>hoots; Put(g,far);
    }
    std::printf("  he stood in its way: %d times it waited and hooted, never nearer than %.1f m\n",waits,least); assert(waits>8 && least>2.);
    const int before=h.thuds; for(int i=0;i<30*120;i++) h.Step(g,1./30.); assert(h.thuds>before);
    // He walks against it and does not come through it, nor through the crates; and he can always walk away.
    h=Heftruck(); for(double side:{-1.,1.}) { Pose p=a; p.x-=side*4.*d; p.y+=side*4.*c; Put(g,p); Control w; w.go=1.; w.viewYaw=a.yaw-side*Pi*.5; Go(g,w,3.); const double off=std::hypot(g.Player().x-a.x,g.Player().y-a.y);
        std::printf("  walked against the crates: %.2f m from the middle\n",off); assert(off>.75 && off<3.9); w.viewYaw+=Pi; Go(g,w,2.); assert(std::hypot(g.Player().x-a.x,g.Player().y-a.y)>off+3.); }
    std::puts("PASS  the forklift truck");
}

// He wants to get out, wherever the train is and whoever drives it: soon, and on ground he can walk away from.
void Out()
{
    const double L=RailLength(); double worst=0.,sum=0.; int n=0,late=0,stations=0,stuck=0; 
    std::vector<double> all;
    for(int look=0;look<TrainLooks;look++) for(int in=0;in<2;in++) {
        if(look==Train::Freight && !in) continue;                                              // nobody sits in a goods wagon
        double most=0.,whole=0.; int count=0; double where=0.;
        for(double s=300.+look*170.+in*90.;s<L;s+=940.) {
            Game g; Train& t=g.rail.trains[size_t(look)];
            for(int i=0;i<TrainCount;i++) if(i!=look) { Train& q=g.rail.trains[size_t(i)]; q.s=std::fmod(s+6000.+i*(L-9000.)/TrainCount,L); q.stop=-1; q.speed=5.; }
            t.s=s; t.stop=-1; t.speed=std::min(t.Top(),RailLimit(s)); g.active=Foot; g.rail.aboard=look; g.rail.cab=in; t.driven=in; g.rail.seat=in?t.Cab():t.Engine()+14.;
            Control gas; gas.go=in?1.:0.; for(int i=0;i<30;i++) g.Step(gas,1./30.);
            if(g.rail.aboard<0 || t.stop>=0) continue;
            gas.use=true; g.Step(gas,1./30.); gas.use=false;
            double took=0.; while(g.rail.aboard>=0 && took<400.) { gas.brake=in; gas.go=0.; g.Step(gas,1./30.); took+=1./30.; }
            count++; n++; whole+=took; sum+=took; all.push_back(took); if(took>most) { most=took; where=s; } late+=took>=400.;
            const Pose p=g.Player(); const int k=StationNear(p.x,p.y,p.z,1.); stations+=k>=0;
            // And there he can walk: twelve metres away from the rails, or along a platform.
            double at=0.,off=0.,rails=0.; assert(RailNear(p.x,p.y,Rail::Edge+4.,at,off,rails));
            if(k<0) {
                Control walk; walk.go=1.; walk.viewYaw=RailAt(at).yaw+(off>0.?Pi:-Pi)*.5; double far=0.;
                for(int i=0;i<30*9;i++) { g.Step(walk,1./30.); far=std::max(far,std::hypot(g.Player().x-p.x,g.Player().y-p.y)); }
                if(far<8.) { stuck++; std::printf("  let out at c%.0f (%.0f,%.0f) and only %.1f m away after nine seconds\n",at,p.x,p.y,far); }
            }
        }
        static const char* names[]={"express","steam","goods","sun train"};
        std::printf("  %-9s %s: %.0f s on average, at most %.0f s (asked at c%.0f)\n",names[look],in?"cab     ":"carriage",whole/std::max(1,count),most,where); worst=std::max(worst,most);
    }
    std::sort(all.begin(),all.end());
    std::printf("  %d times: %.0f s on average, half of them within %.0f s, nine in ten within %.0f s, at most %.0f s; %d at a station, %d stuck\n",n,sum/n,all[all.size()/2],all[all.size()*9/10],worst,stations,stuck);
    assert(!late && !stuck && worst<130. && all[all.size()/2]<25.);
    // The two of them: he sits in a train that the other minds, and beside a friend who does not stop.
    for(int first=0;first<2;first++) for(int by=0;by<2;by++) {
        Couple c; Game &a=c.side[first].g,&b=c.side[1-first].g; const int k=Named("mijnhuis"),t=1; const Station& st=Stations()[size_t(k)];
        const auto run=[&](double seconds) { for(int i=0;i<int(seconds*60.);i++) c.Step(1./60.); };
        for(auto& s:c.side) for(int i=0;i<TrainCount;i++) { Train& q=s.g.rail.trains[size_t(i)]; q.s=std::fmod(st.at+2500.+i*(L-5000.)/TrainCount,L); q.stop=-1; q.speed=10.; if(i==t) { q.s=StopMark(k); q.stop=k; q.dwell=60.; q.speed=0.; } }
        Put(a,Beside(StopMark(k)-6.,st.side*(Rail::Edge+1.5))); Put(b,Beside(StopMark(k)-(by?8.:32.),st.side*(Rail::Edge+1.8)));
        run(3.); c.side[first].c.use=true; run(.6); assert(a.rail.cab && a.rail.aboard==t);
        c.side[1-first].c.use=true; run(.6); assert(b.rail.aboard==t && !b.rail.cab && b.rail.mate==(by==1));
        for(int i=0;i<60*30;i++) { c.side[first].c.go=1.; c.Step(1./60.); }
        c.side[1-first].c.use=true; double took=0.; while(b.rail.aboard>=0 && took<200.) { c.side[first].c.go=1.; c.Step(1./60.); took+=1./60.; }
        std::printf("  %s of a friend who drives on (%s minds the trains): out after %.0f s, the friend at %.0f m/s\n",by?"beside him in the cab":"in the carriage",first?"he":"the friend",took,a.rail.trains[t].speed);
        assert(took<60. && a.rail.aboard==t && a.rail.cab && a.rail.trains[t].speed>5.);
        // And the driver himself: his game minds the trains, or the other does.
        c.side[first].c.go=0.; c.side[first].c.use=true; took=0.; while(a.rail.aboard>=0 && took<200.) { c.Step(1./60.); took+=1./60.; }
        run(1.5); std::printf("  and the driver himself after %.0f s; the train %.1f m apart\n",took,c.Apart(t)); assert(took<60. && c.Apart(t)<4.);
        run(30.); assert(a.rail.trains[t].speed>3. && b.rail.trains[t].speed>3.);           // and it goes on by itself
    }
    std::puts("PASS  out of a moving train");
}

void Two()
{
    for(int first=0;first<2;first++) {                                       // who drives: the one who minds the trains, or the other
        Couple c; Game &a=c.side[first].g,&b=c.side[1-first].g; Railway &ra=a.rail,&rb=b.rail;
        const int k=Named("mijnhuis"), t=1; const Station& st=Stations()[size_t(k)];
        for(auto& s:c.side) for(int i=0;i<TrainCount;i++) { Train& q=s.g.rail.trains[size_t(i)]; q.s=std::fmod(st.at+2500.+i*(RailLength()-5000.)/TrainCount+(&s==&c.side[1]?35.:0.),RailLength()); q.stop=-1; q.speed=10.; }
        for(auto& s:c.side) { Train& q=s.g.rail.trains[t]; q.s=StopMark(k); q.stop=k; q.dwell=60.; q.speed=0.; }
        Put(a,Beside(StopMark(k)-6.,st.side*(Rail::Edge+1.5))); Put(b,Beside(StopMark(k)-8.,st.side*(Rail::Edge+1.8)));
        const auto run=[&](double seconds) { for(int i=0;i<int(seconds*60.);i++) c.Step(1./60.); };
        run(3.);
        double apart=0.; for(int i=0;i<TrainCount;i++) apart=std::max(apart,c.Apart(i));
        std::printf("  all trains within %.2f m of each other on both islands\n",apart); assert(apart<2.);
        c.side[first].c.use=true; run(.6); assert(ra.aboard==t && ra.cab && !ra.mate);
        bool front=false; assert(rb.Boardable(b,front)==t && front);
        c.side[1-first].c.use=true; run(.6); assert(rb.aboard==t && rb.mate && !rb.cab && ra.cab && rb.Driver(t)==first && ra.friends[size_t(1-first)].mate);
        // He drives, his friend throws coal: the fire burns, the train goes faster than it can alone, and both are at the same place without a jerk.
        double fast=0.,far=0.,jerk=0.,last=rb.trains[t].speed; const int coals=ra.trains[t].coals;
        for(int i=0;i<60*120;i++) {
            c.side[first].c.go=1.; if(i%240==120) c.side[1-first].c.jump=true;
            c.Step(1./60.); fast=std::max(fast,ra.trains[t].speed); if(i>300) far=std::max(far,c.Apart(t));
            jerk=std::max(jerk,std::abs(rb.trains[t].speed-last)*60.); last=rb.trains[t].speed;
        }
        std::printf("  he drives, his friend stokes: %.1f m/s, fire %.2f, at most %.2f m apart, hardest pull %.1f m/s2, %d shovels\n",fast,ra.trains[t].fire,far,jerk,ra.trains[t].coals-coals);
        assert(fast>19.5 && ra.trains[t].fire>.6 && far<4. && jerk<7. && ra.trains[t].coals-coals==30 && rb.trains[t].coals-coals==30);
        // Whatever the one does the other hears.
        const int blows=ra.trains[t].whistles,heard=rb.trains[t].whistles; c.side[1-first].c.horn=true; run(.5); c.side[first].c.horn=true; run(.5);
        assert(ra.trains[t].whistles>=blows+2 && rb.trains[t].whistles>=heard+2);
        // He stops at the next station: it stands there for both. He gets out, and his friend drives on.
        int next=-1; for(int j=0;j<StationCount;j++) { const double d=RailAhead(ra.trains[t].s,StopMark(j)); if(d>300. && (next<0 || d<RailAhead(ra.trains[t].s,StopMark(next)))) next=j; }
        const auto stop=[&](int who,Railway& r) {
            const double mark=StopMark(next);
            for(int i=0;i<60*400 && r.trains[t].stop!=next;i++) {
                const double d=RailAhead(r.trains[t].s,mark),want=std::sqrt(2.*.9*std::max(0.,d-3.)); Control& q=c.side[who].c; q.go=q.brake=0.;
                if(r.trains[t].speed>want+.5) q.brake=1.; else if(r.trains[t].speed<want-.5 && d>4.) q.go=.8;
                if(d<4. || d>RailLength()-20.) { q.go=0.; q.brake=1.; }
                c.Step(1./60.);
            }
            c.side[who].c.go=c.side[who].c.brake=0.; run(.7); assert(ra.trains[t].stop==next && rb.trains[t].stop==next && c.Apart(t)<.2);
        };
        stop(first,ra);
        c.side[first].c.use=true; run(.3); assert(ra.aboard<0 && !ra.cab); run(1.5);
        assert(rb.cab && !rb.mate && rb.aboard==t && ra.Driver(t)==1-first);
        std::printf("  the driver got out at %s, his friend drives on\n",Stations()[size_t(next)].name);
        // He gets in again, beside the new driver, and out at the next one; and one of them goes home in the middle of it.
        const Station& at=Stations()[size_t(next)]; Put(a,Beside(StopMark(next)-6.,at.side*(Rail::Edge+1.5))); run(.3);
        c.side[first].c.use=true; run(.6); assert(ra.mate && ra.aboard==t);
        for(int i=0;i<60*40;i++) { c.side[1-first].c.go=1.; c.Step(1./60.); }
        assert(c.Apart(t)<4. && ra.trains[t].speed>8.);
        c.cut=true; run(3.); assert(ra.cab && !ra.mate && rb.cab); run(20.); c.cut=false; run(4.);
        // Both held the same train after that: one drives, the other stands beside him.
        assert(int(ra.cab)+int(rb.cab)==1 && int(ra.mate)+int(rb.mate)==1 && c.Apart(t)<4.);
        for(auto& s:c.side) { s.g.rail.Off(); s.c=Control(); }
        // The lever: he pulls it, and the train comes on both islands, though his friend minds the trains.
        const int m=Named("oosterstad"); const Station& big=Stations()[size_t(m)];
        for(auto& s:c.side) { const Pose l=Railway::LeverAt(m); Pose p=l; p.x+=.8*std::cos(l.yaw); p.y+=.8*std::sin(l.yaw); Put(s.g,p); (void)big; }
        run(2.); Game& puller=c.side[1].g; assert(puller.rail.AtLever(puller)==m); c.side[1].c.use=true; run(.2);
        const int asked=puller.rail.Coming(m); double came=-1.; for(int i=0;i<60*170 && came<0.;i++) { c.Step(1./60.); if(c.side[0].g.rail.trains[size_t(asked)].stop==m && puller.rail.trains[size_t(asked)].stop==m) came=i/60.; }
        std::printf("  the one without the trains pulled the lever: train %d stands there on both islands after %.0f s; %d parcels lost\n",asked,came,c.lost); assert(came>=0. || !puller.rail.trains[size_t(asked)].Passengers());
    }
    std::puts("PASS  two on one train");
}

// The gold: the goods train fills up at Goudstad, by the hand of the miner or by his, and empties at the harbour.
void Gold()
{
    Game g; Away(g); const int k=Named("goudstad"),h=Named("containerhaven"); const double at=Railway::BinAt(); const RailPoint r=RailAt(at); const Station& st=Stations()[size_t(k)];
    for(double out:{3.7,8.4}) for(double u:{-2.5,2.5}) { const Pose p=Beside(at+u,-st.side*out); const double low=r.z-Terrain(p.x,p.y); std::printf("  a leg of the bin at (%.0f,%.0f): the ground lies %.1f m below the rails\n",p.x,p.y,low); assert(low>-.2 && low<3.6 && !RailSolid(p.x,p.y,r.z,.2)); }
    const Pose w=Railway::WheelAt(); assert(std::abs(g.Floor(w.x,w.y,w.z+1.)-w.z)<.3 && !RailSolid(w.x,w.y,w.z,.3));
    for(int hand=0;hand<2;hand++) for(int which=3;which<TrainCount;which+=TrainLooks) {
        for(int i=0;i<TrainCount;i++) { Train& q=g.rail.trains[size_t(i)]; q.s=std::fmod(st.at+3000.+i*(RailLength()-6000.)/TrainCount,RailLength()); q.stop=-1; q.speed=8.; q.dwell=0.; }
        Train& t=g.rail.trains[size_t(which)]; t.s=st.at-250.; t.speed=8.; g.rail.gold[size_t(which)]=0.; g.rail.pour=0.;
        if(hand) { Pose p=w; p.x+=.9*std::cos(w.yaw+Pi*.5*st.side); p.y+=.9*std::sin(w.yaw+Pi*.5*st.side); Put(g,p); assert(g.rail.AtWheel(g)); } else Away(g);
        for(int i=0;i<30*120 && t.stop!=k;i++) Go(g,none,1./30.);
        assert(t.stop==k && g.rail.Under()==which); Go(g,none,1.); assert(g.rail.gold[size_t(which)]<=0.);
        if(hand) { const int was=g.rail.cranks; Press(g); assert(g.rail.cranks==was+1 && g.rail.pour>2.); Go(g,none,3.); assert(g.rail.gold[size_t(which)]>.4); Press(g); Go(g,none,3.); }
        for(int i=0;i<30*60 && t.stop==k;i++) Go(g,none,1./30.);
        std::printf("  train %d leaves Goudstad %.0f%% full, %s\n",which,g.rail.gold[size_t(which)]*100.,hand?"filled by him":"filled by the miner"); assert(t.stop<0 && g.rail.gold[size_t(which)]>.85);
        Away(g); t.s=Stations()[size_t(h)].at-200.; t.speed=8.; for(int i=0;i<TrainCount;i++) if(i!=which) { Train& q=g.rail.trains[size_t(i)]; q.s=std::fmod(t.s+3000.+i*(RailLength()-6000.)/TrainCount,RailLength()); q.stop=-1; }
        for(int i=0;i<30*160 && !(t.stop<0 && RailAhead(Stations()[size_t(h)].at,t.s)<600. && RailAhead(Stations()[size_t(h)].at,t.s)>60.);i++) Go(g,none,1./30.);
        assert(g.rail.gold[size_t(which)]<.02);
    }
    // Without a wagon under it only a few lumps fall.
    for(int i=0;i<TrainCount;i++) { Train& q=g.rail.trains[size_t(i)]; q.s=std::fmod(st.at+3000.+i*(RailLength()-6000.)/TrainCount,RailLength()); q.stop=-1; }
    Pose p=w; p.x+=.9*std::cos(w.yaw+Pi*.5*st.side); p.y+=.9*std::sin(w.yaw+Pi*.5*st.side); Put(g,p); Press(g); assert(g.rail.pour<.4 && g.rail.cranks>0);
    std::puts("PASS  the gold of Goudstad");
}

// The plan of the towns knows the track by a table of points (IslandCityRails.inl). They have to lie on the track that is really there.
static void InTown()
{
    static constexpr double Points[][3]={
    #include "IslandCityRails.inl"
    };
    std::vector<RailPoint> line; for(double s=0.;s<RailLength();s+=1.) line.push_back(RailAt(s));
    double most=0.; int off=0;
    for(const auto& p:Points) {
        double best=1.e9; RailPoint at{}; for(const RailPoint& q:line) if(const double d=std::hypot(q.x-p[0],q.y-p[1])+std::abs(q.z-p[2]);d<best) { best=d; at=q; }
        if(best<1.4) { most=std::max(most,best); continue; }
        off++; for(int t=0;t<wijk::Towns();t++) for(const auto& l:wijk::Lots(t)) assert(std::hypot(l.x-at.x,l.y-at.y)>30.);      // on its way into town it may run elsewhere, where no house stands
    }
    std::printf("  the track in the towns lies at most %.2f m from where their plan has it, and %d points further on before the first houses\n",most,off); assert(off<40);
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    if(std::getenv("RAIL_LEVER")) { Lever(); return 0; }
#ifdef RAIL_PART
    const char* only=RAIL_PART;                                       // one of them by itself
#else
    const char* only=std::getenv("RAIL_ONLY");
#endif
    if(only) { const std::string w=only; w=="line"?Line():w=="two"?Two():w=="gold"?Gold():w=="out"?Out():w=="hef"?Hef():w=="roads"?Roads():w=="bed"?Bed():w=="tunnel"?(Tunnel(),Bores()):w=="trains"?Trains():w=="traffic"?Traffic():w=="ride"?Ride():w=="cab"?Cab():w=="safety"?Safety():w=="side"?Side():w=="stars"?Stars():w=="decks"?Decks():w=="lids"?Lids():w=="muren"?Walls():w=="bridges"?Bridges():Lever(); return 0; }
    Line();
    InTown();
    Roads();
    Bed();
    Bores();
    Lids();
    Tunnel();
    Trains();
    Traffic();
    Ride();
    Cab();
    Safety();
    Side();
    Decks();
    Walls();
    Bridges();
    Two();
    Gold();
    Out();
    Hef();
    Lever();
    Stars();
    std::puts("RAIL PASS");
}
