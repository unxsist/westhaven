#include "IslandSolid.h"
#include "IslandKoepel.h"
#include "IslandDinoLand.h"
#include "IslandRail.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <map>
#include <cstring>
#include <unordered_map>

namespace island
{
namespace
{
constexpr double Knee=.36,Head=1.5;                 // lower he steps over it or wades through it, higher he walks below it
// What stands out less than this from a wall stays as it is, like the pillars of a shop front: along a wall with ribs he would hook
// behind every one of them, and that is worse than a shoulder that touches the stone.
constexpr double Ribs=.1;
constexpr double Right=1.5707963267948966;
// Plain lists, so that no compiler has to build them with code: the boxes of all models one after the other, and how many each has.
struct Owned { const char* mesh; int count; };
const Cut CutRows[]={
#include "IslandCuts.inl"
};
const Cut PlugRows[]={
#include "IslandPlugs.inl"
    {}};
#define CUT_NAMES
const Owned CutNames[]={
#include "IslandCuts.inl"
};
const Owned PlugNames[]={
#include "IslandPlugs.inl"
    {"",0}};
#undef CUT_NAMES
using Shapes=std::unordered_map<std::string,std::vector<Cut>>;
template<size_t N> Shapes Sorted(const Cut* row,const Owned (&names)[N])
{
    Shapes all; all.reserve(N);
    for(const Owned& o:names) { auto& its=all[o.mesh]; its.insert(its.end(),row,row+o.count); row+=o.count; }
    return all;
}
const Shapes& Table() { static const Shapes all=[] { Shapes made=Sorted(CutRows,CutNames); for(auto& [mesh,cuts]:made) { OwnPlan(mesh,cuts); OwnTown(mesh,cuts); OwnRails(mesh,cuts); OwnBridge(mesh,cuts); } return made; }(); return all; }
double Brink(double half) { return half-std::min(.1,half*.3); }
struct Trunk { const char* mesh; float radius,x,y; };
const Trunk Trunks[]={
#include "IslandTrunks.inl"
    {"",0.f,0.f,0.f}};
}
const std::vector<Cut>& CutsOf(Round shape)
{
    static const std::vector<Cut> box={{0.f,0.f,.5f,.5f,-.5f,.5f,0.f}},
        round={{0.f,0.f,.465f,.27f,-.5f,.5f,0.f},{0.f,0.f,.27f,.465f,-.5f,.5f,0.f}},
        cone={{0.f,0.f,.32f,.32f,-.5f,.1f,0.f}},ball={{0.f,0.f,.42f,.25f,-.38f,.38f,0.f},{0.f,0.f,.25f,.42f,-.38f,.38f,0.f}};
    return shape==Round::Box?box:shape==Round::Cylinder?round:shape==Round::Cone?cone:ball;
}
// The same for something large: two boxes across each other leave a metre of a gasometer open. As many as it takes, each with its short
// sides on the edge; an oval one (the foot of a pier) in steps, for boxes that are turned would be crooked in it.
static const std::vector<Cut>& Finer(bool ball,double rx,double ry)
{
    static const auto all=[] {
        std::array<std::vector<Cut>,8> made; static constexpr int many[]={3,5,8,12};
        const auto put=[](std::vector<Cut>& to,int n,bool oval,double r,double low,double high) {
            const double a=1.5707963267948966/n; r*=2./(1.+std::cos(oval?a*.5:a));
            for(int i=0;i<n;i++) { const double at=oval?(i+.5)*a:a; to.push_back({0.f,0.f,float(r*std::cos(at)),float(r*std::sin(at)),float(low),float(high),oval?0.f:float(2.*a*i)}); }
        };
        for(int k=0;k<8;k++) {
            const bool oval=(k&3)==3; const int n=many[k&3]>8?5:many[k&3];
            if(k<4) put(made[size_t(k)],n,oval,.5,-.5,.5);
            else { put(made[size_t(k)],n,oval,.485,-.17,.17); put(made[size_t(k)],n,oval,.42,-.36,-.16); put(made[size_t(k)],n,oval,.42,.16,.36); }
        }
        return made;
    }();
    static const std::vector<Cut> great=[] { std::vector<Cut> to; for(int i=0;i<12;i++) to.push_back({0.f,0.f,float(.502*std::cos(Right/12.)),float(.502*std::sin(Right/12.)),-.5f,.5f,float(Right/6.*i)}); return to; }();
    const double r=std::max(rx,ry);
    if(std::abs(rx-ry)>.1*r) return all[size_t(ball?7:3)];
    if(!ball && r>12.) return great;
    return all[size_t((ball?4:0)+(r<1.5?0:r<3.5?1:2))];
}
const std::vector<Cut>* CutsOf(const std::string& mesh)
{
    const auto at=Table().find(mesh);
    return at==Table().end() || at->second.empty()?nullptr:&at->second;
}
const std::vector<Cut>* PlugsOf(const std::string& mesh,Firm::Drawn& drawn)
{
    static const Shapes all=[] { Shapes made=Sorted(PlugRows,PlugNames); for(auto& [name,cuts]:made) OwnHome(name,cuts);
        // The rock of the log flume stands in a deck with its back, and its foot comes out in front of it, down on the square: that part from the other table.
        if(const auto at=made.find("SM_ParkFlumeRock");at!=made.end()) if(const std::vector<Cut>* whole=CutsOf(at->first)) for(const Cut& c:*whole) if(c.x>8.f && c.high<2.f) at->second.push_back(c);
        return made; }();
    // One that lies on its side (the wreck) has a list of its own, upright and only turned as it lies.
    const bool leans=std::abs(drawn.ax[2][2])<.995;
    if(leans) {
        const double l=std::max(1e-6,std::hypot(drawn.ax[0][0],drawn.ax[0][1])),c=drawn.ax[0][0]/l,n=drawn.ax[0][1]/l; const double way[3][3]={{c,n,0.},{-n,c,0.},{0.,0.,1.}};
        for(int i=0;i<3;i++) for(int k=0;k<3;k++) drawn.ax[i][k]=way[i][k];
    }
    const auto at=all.find(leans?mesh+"~":mesh);
    return at==all.end()?nullptr:&at->second;
}
double TrunkOf(const std::string& mesh,double& x,double& y)
{
    static const std::unordered_map<std::string,const Trunk*> all=[] { std::unordered_map<std::string,const Trunk*> to; for(const Trunk& t:Trunks) to[t.mesh]=&t; return to; }();
    const auto at=all.find(mesh); if(at==all.end()) return 0.;
    x=at->second->x; y=at->second->y; return at->second->radius;
}
// A tree that nothing he drives brings down: as thick as a house, hollow, on roots like boards, or a trunk that lies. Those are walls as they are drawn; all others are posts.
bool GiantTree(const std::string& mesh)
{
    if(mesh.find("SM_tree_")!=0) return false;
    double x=0.,y=0.; return TrunkOf(mesh,x,y)<=0. && CutsOf(mesh);
}
bool Stays(const std::string& mesh,double halfX,double halfY,double halfZ)
{
    // A giant tree goes only when the lens comes into its crown, and that begins metres above his head: down here its trunk is a wall.
    if(GiantTree(mesh)) return true;
    // Not a wall, not a floor and nothing as big as a house goes away; a thin thing (a fence, a sign) may be longer.
    const auto has=[&](const char* s) { return mesh.find(s)!=std::string::npos; };
    const double thin=std::min(halfX,halfY),wide=std::max(halfX,halfY);
    return wide>(thin<.5 || has("rock_") || has("Rock_") || mesh.find("SM_stone_")==0 || has("_prop_") || has("haystack") || has("Haystack")?4.6:2.6) || halfZ>16.;
}
bool Yields(const std::string& path,const std::string& skin)
{
    const auto has=[](const std::string& a,const char* b) { return a.find(b)!=std::string::npos; };
    for(const char* s:{"/Folk/","/Cast/","/Mods/","/Life/","/Animals/"}) if(has(path,s)) return true;
    const std::string name=path.substr(path.rfind('/')+1);
    for(const char* s:{"foliage","blossom","bush","grass","Grass","flower","Flower","tulip","fern","reed","Reed","ivy","leaf","Leaf","leaves","tuft","corn","agave","tumble","heap","Frond","lily","moss","kelp","coral","Coral","weed","Weed","heather","clover","flag","Flag","cycad","paardestaart","SM_blad_","dino_step",
        "lava","Treasure","rope","Rope","Confetti","confetti","Cloud","Smoke","smoke","Steam","Spray","Splash","Foam","Shadow","Decal","Glow","Beam","Spark","Halo","_prop","FlumeWater"}) if(has(name,s)) return true;
    for(const char* s:{"SM_Pad","SM_Hoop","SM_Football","SM_BeachBall","SM_Duck","SM_Pin","SM_Tyre"}) if(name==s) return true;      // he goes over them, through them or kicks them
    if(has(name,"SM_StadToy")) return true;                 // crates, bales and barrels: those are the toy box's, he runs them over
    if(name=="SM_StadTrampoline") return true;              // has a deck of its own at the height he bounces from
    if(name=="SM_WerfAardePijp") return true;               // he jumps into it: measured, its hole has a lid
    if(name=="SM_TochtRotsvoet") return true;               // the ledges under the climbing trees: solid by a rule of their owner (tocht::Boom::Vast), and he climbs up their side
    for(const char* s:{"Zacht","Lava","Water","M_Pool","water","Foam","Glow","Light","Beam","Leaf","Cloth","Flag","Banner","Rope","Smoke","Halo","Shadow","Shade"}) if(has(skin,s)) return true;
    return false;
}

constexpr double Plot=16.;
int PlotOf(double x,double y) { return int(std::floor(x/Plot))*65536+int(std::floor(y/Plot)); }
Firm::Firm(Game& game):g(game)
{
    g.crash.Walls(g.walls);
    for(open::Place& p:open::Places(g)) {
        // Where it is by now: a plan says the height of the paving, or of his middle. Up on a chimney or inside a thing nobody has to stand.
        const double f=std::max(-.1,g.Floor(p.x,p.y,p.z+.6));
        if((std::abs(f-p.z)>1.4 && p.z>.2) || g.Obstructed(p.x,p.y,f+.08,p.r)) continue;
        p.z=f; plots[PlotOf(p.x,p.y)].push_back(int(free.size())); free.push_back(std::move(p));
    }
}

// Does one wall cover the whole of it already, or several together? The cheap question, for nearly everything the builder put down with a wall.
bool Firm::Already(const Block& b,double ribs,bool wild) const
{
    const auto& map=g.crash.Walls(g.walls);
    // Something tall counts twice: where it stands on the ground, and up on its top. Only a roof, or only a kerb, is not the whole of it.
    const double foot=std::max(b.low,-.1),low=std::max(foot,b.top-1.2); const bool tall=b.top-foot>2.4;
    // The four corners and the middle; of a face of rock every few metres.
    const int nx=wild?std::clamp(int(std::ceil(b.halfX/1.5)),1,40):1,ny=wild?std::clamp(int(std::ceil(b.halfY/1.5)),1,40):1,many=wild?(nx+1)*(ny+1):4;
    for(int k=0;k<=many;k++) {
        // A wall that is a hand narrower than what is drawn is not the whole of it.
        double x,y; b.Out(k==many?0.:(2.*(k%(nx+1))/nx-1.)*Brink(b.halfX),k==many?0.:(2.*(k/(nx+1))/ny-1.)*Brink(b.halfY),x,y);
        bool up=false,down=!tall;
        map.Near(x,y,0.,[&](int i) {
            const Block& w=g.walls[size_t(i)];
            if((up || w.top<b.top-.25 || w.low>low+.1) && (down || w.top<foot+1.2 || w.low>foot+1.)) return;
            if(!w.Touches(x,y,ribs)) return;
            up|=w.top>=b.top-.25 && w.low<=low+.1; down|=w.top>=foot+1.2 && w.low<=foot+1.;
        });
        if(!up || !down) return false;
    }
    return true;
}

// Is there a place in it where he can still stand?
bool Firm::Open(const Block& b) const
{
    const int nx=std::clamp(int(b.halfX/.6),1,8),ny=std::clamp(int(b.halfY/.6),1,8);
    for(int i=-nx;i<=nx;i++) for(int j=-ny;j<=ny;j++) {
        double x,y; b.Out(Brink(b.halfX)*i/nx,Brink(b.halfY)*j/ny,x,y);
        double f=g.Floor(x,y,b.top-Knee-.6);
        if(f<-.6) f=0.;
        f=std::max(f,b.low-1.4);
        if(!g.Obstructed(x,y,f+.02,Ribs)) return true;
    }
    return false;
}

void Firm::Add(const Drawn& t,int tag)
{
    if(!t.cuts || std::max(std::abs(t.size[0]),std::abs(t.size[1]))>900.) return;      // the sky is no wall
    ++things;
    wholes.push_back({int(pieces.size()),0,t.x,t.y,false}); double far=0.;
    const std::vector<Cut>* cuts=t.cuts;
    const bool upright=std::abs(t.ax[2][2])>.99,drum=cuts==&CutsOf(Round::Cylinder),ball=cuts==&CutsOf(Round::Ball);
    const double rx=std::abs(t.size[0])*.5,ry=std::abs(t.size[1])*.5;
    if((drum || ball) && upright && std::max(rx,ry)>.8 && std::min(rx,ry)>.3) cuts=&Finer(ball,rx,ry);
    // A floor or a foot of stone that lies in a slope: level itself, but on one side under the grass and on the other side a step above it.
    std::vector<Cut> tiles;
    if(upright && (drum || cuts==&CutsOf(Round::Box)) && std::min(rx,ry)>1.6 && std::max(rx,ry)<130. && std::abs(t.size[2])<1.6) {
        const double top=t.z+std::abs(t.size[2])*.5; double least=1e9,most=-1e9;
        for(int k=0;k<9;k++) { const double u=(k%3-1)*rx*(drum?.7:1.),v=(k/3-1)*ry*(drum?.7:1.),h=Terrain(t.x+u*t.ax[0][0]+v*t.ax[1][0],t.y+u*t.ax[0][1]+v*t.ax[1][1]); least=std::min(least,h); most=std::max(most,h); }
        if(least>-.5 && least<top-.3 && most>top-.3) {
            const int nx=int(std::ceil(rx/1.1)),ny=int(std::ceil(ry/1.1));
            if(drum) for(double r=std::max(rx,ry);r>.5;r-=1.8) { const double in=std::max(0.,r-1.8),mid=(r+in)*.5; const int n=std::max(3,int(std::ceil(3.14159265*r/1.1))); for(int k=0;k<n;k++) { const double a=2.*Right*2.*k/n; tiles.push_back({float(mid*std::cos(a)/(2.*std::max(rx,ry))),float(mid*std::sin(a)/(2.*std::max(rx,ry))),float((r-in)*.5/(2.*rx)),float(r*std::tan(Right*2./n)/(2.*ry)),-.5f,.5f,float(a)}); } }
            else for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) tiles.push_back({float((i+.5)/nx-.5),float((j+.5)/ny-.5),float(.5/nx),float(.5/ny),-.5f,.5f,0.f});
            cuts=&tiles;
        }
    }
    for(const Cut& c:*cuts) {
        // The box of this piece in the world: its middle, and the three directions with half their length.
        const double cs=std::cos(double(c.turn)),sn=std::sin(double(c.turn));
        const double own[3]={c.x,c.y,(c.low+c.high)*.5},half[3]={c.halfX,c.halfY,(c.high-c.low)*.5};
        const double way[3][3]={{cs,sn,0.},{-sn,cs,0.},{0.,0.,1.}};
        body::Vec mid{t.x,t.y,t.z},e[3];
        for(int k=0;k<3;k++) mid=mid+body::Vec{t.ax[k][0],t.ax[k][1],t.ax[k][2]}*(own[k]*t.size[k]);
        for(int i=0;i<3;i++) { for(int k=0;k<3;k++) e[i]=e[i]+body::Vec{t.ax[k][0],t.ax[k][1],t.ax[k][2]}*(way[i][k]*t.size[k]); e[i]=e[i]*half[i]; }
        // It lies along the longest of the three, seen from above. A beam that climbs comes in pieces.
        int along=0; double most=-1.;
        for(int i=0;i<3;i++) if(const double flat=std::hypot(e[i].x,e[i].y); flat>most) { most=flat; along=i; }
        if(most<1e-4) continue;
        far=std::max(far,std::hypot(mid.x-t.x,mid.y-t.y)+most);
        const double dx=e[along].x/most,dy=e[along].y/most;
        const int bits=std::clamp(int(std::ceil(std::abs(e[along].z)*2./.3)),1,24);
        double halfU=0.,halfV=0.,halfZ=0.;
        for(int i=0;i<3;i++) {
            const double share=i==along?1./bits:1.;
            halfU+=std::abs(e[i].x*dx+e[i].y*dy)*share; halfV+=std::abs(e[i].y*dx-e[i].x*dy)*share; halfZ+=std::abs(e[i].z)*share;
        }
        for(int k=0;k<bits;k++) {
            const body::Vec at=mid+e[along]*((2.*k+1.)/bits-1.);
            Block b{at.x,at.y,halfU,halfV,at.z+halfZ,at.z-halfZ};
            const double turn=std::atan2(dy,dx),quarter=std::floor(turn/Right+.5),rest=turn-quarter*Right;
            if(std::abs(rest)*std::max(halfU,halfV)<.012) { if(int(quarter)&1) std::swap(b.halfX,b.halfY); }
            else b.turn=turn;
            b.firm=true; b.stays=t.stays; b.goes=t.goes;
            pieces.push_back({b,tag,Flat,float(std::abs(e[along].z)*2./bits),t.wild});
        }
    }
    // Only of a bench or a bin is the land the same under all of it: a house on a slope hangs a metre above it on one side.
    wholes.back().count=int(pieces.size())-wholes.back().first; wholes.back().small=wholes.back().count>2 && far<1.1;
}

void Firm::Weak(int wall,const Drawn& t)
{
    if(!t.cuts || t.cuts->empty() || std::abs(t.ax[2][2])<.99) return;
    const double c=t.ax[0][0],s=t.ax[0][1],size=std::hypot(c,s);
    if(size<.9) return;
    int at=int(larges.size())-1;
    while(at>=0 && at>=int(larges.size())-12 && larges[size_t(at)].wall!=wall) --at;
    if(at<0 || larges[size_t(at)].wall!=wall) { Block b{t.x,t.y,-1.,-1.,0.}; b.turn=std::atan2(s,c); at=int(larges.size()); larges.push_back({wall,b}); }
    Block& b=larges[size_t(at)].b;
    // In the directions of its first part. A corner of every cut that reaches from his knees up.
    double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
    if(b.halfX>=0.) { x0=-b.halfX; x1=b.halfX; y0=-b.halfY; y1=b.halfY; }
    for(const Cut& cut:*t.cuts) {
        if((cut.high-cut.low)*t.size[2]<Knee) continue;
        const double cs=std::cos(double(cut.turn)),sn=std::sin(double(cut.turn));
        for(int k=0;k<4;k++) {
            const double u=(k&1?1.:-1.)*cut.halfX,v=(k&2?1.:-1.)*cut.halfY,lx=(cut.x+u*cs-v*sn)*t.size[0],ly=(cut.y+u*sn+v*cs)*t.size[1];
            double a,e; b.Own(t.x+lx*t.ax[0][0]+ly*t.ax[1][0],t.y+lx*t.ax[0][1]+ly*t.ax[1][1],a,e);
            x0=std::min(x0,a); x1=std::max(x1,a); y0=std::min(y0,e); y1=std::max(y1,e);
        }
    }
    if(x1<x0) return;
    double x,y; b.Out((x0+x1)*.5,(y0+y1)*.5,x,y);
    b.x=x; b.y=y; b.halfX=(x1-x0)*.5; b.halfY=(y1-y0)*.5;
}

// First everything by itself against the world as the builder left it: nothing changes meanwhile, so all cores may help. Then
// the ones that need a wall one after the other, because the first of two that lie in the same place is enough.
int Firm::Settle(const Many& many)
{
    const size_t first=before=g.walls.size();
    auto mark=std::chrono::steady_clock::now(); int part=0;
    const auto clock=[&] { const auto now=std::chrono::steady_clock::now(); took[part++]=std::chrono::duration<double>(now-mark).count(); mark=now; };
    for(const Large& l:larges) {
        Block& w=g.walls[size_t(l.wall)]; Block b=l.b;
        if(b.halfX<0. || b.halfX>6. || b.halfY>6.) continue;
        // Something that was wider already stays as it is: only a wall that he can reach through grows.
        double spare=1e9;
        { double u,v; w.Own(b.x,b.y,u,v); const double c=std::abs(b.turn.c*w.turn.c+b.turn.s*w.turn.s),s=std::abs(b.turn.s*w.turn.c-b.turn.c*w.turn.s); spare=std::min(w.halfX-std::abs(u)-(b.halfX*c+b.halfY*s),w.halfY-std::abs(v)-(b.halfX*s+b.halfY*c)); }
        if(spare>-.08) continue;
        b.top=w.top; b.low=w.low; b.deck=w.deck;
        // Where he fits through between this and the next one he still does, also when they are drawn nearer to each other.
        const Block old=w;
        const auto apart=[](const Block& p,const Block& q) {
            double at[4][2],least=1e9;
            for(int n=0;n<2;n++) { (n?q:p).Corners(at); for(const auto& c:at) least=std::min(least,(n?p:q).Away(c[0],c[1])); }
            return least;
        };
        const auto shuts=[&] {
            bool closed=false;
            g.crash.Walls(g.walls).Near(b.x,b.y,std::max(b.halfX,b.halfY)+1.,[&](int i) {
                const Block& o=g.walls[size_t(i)];
                if(i!=l.wall && !closed && o.top>b.top-1. && o.low<b.top-.3 && std::abs(o.x-b.x)<o.SpanX()+b.SpanX()+.8 && std::abs(o.y-b.y)<o.SpanY()+b.SpanY()+.8) closed=apart(b,o)<.75 && apart(old,o)>=.75;
            });
            return closed;
        };
        for(int k=0;k<16 && shuts();k++) { double& half=b.halfX>b.halfY?b.halfX:b.halfY; half-=std::min(.12,half*.2); }
        if(shuts()) continue;
        const double quarter=std::floor(b.turn.angle/Right+.5);
        if(std::abs(b.turn.angle-quarter*Right)*std::max(b.halfX,b.halfY)<.012) { if(int(quarter)&1) std::swap(b.halfX,b.halfY); b.turn=0.; }
        // `low` of a wall that stands on the ground is nowhere: what has to stay free is asked at the height where it stands.
        Block at=b; const double floor=std::max(Terrain(b.x,b.y),b.low); at.low=floor; at.top=std::min(b.top,floor+2.);
        if(Kept(at)) continue;
        w=b; g.crash.Rebuilt(l.wall,b); ++grown;
    }
    g.crash.Walls(g.walls); clock();
    constexpr int Hand=64;
    const int hands=int((wholes.size()+Hand-1)/Hand);
    const std::function<void(int)> one=[&](int k) {
        for(size_t i=size_t(k)*Hand;i<std::min(wholes.size(),size_t(k+1)*Hand);i++) {
            const Whole& w=wholes[i];
            const double land=w.small?Terrain(w.x,w.y):-99.;          // of a small thing: asked once for all its parts
            for(int p=w.first;p<w.first+w.count;p++) { Piece& q=pieces[size_t(p)]; q.why=q.wild?Wild(q.b):Judge(q.b,land,double(q.rise)); if(q.why==Hall || q.why==Rails || q.why==Taken || (q.wild && q.why==Road)) Rest(q.b,q.wild,q.rest); }
        }
    };
    if(many) many(hands,one); else for(int k=0;k<hands;k++) one(k);
    clock();
    const auto place=[&](Piece& p) {
        const int before=int(g.walls.size());
        if(p.why==Added) {
            const Block& b=p.b;
            const double sx=b.SpanX(),sy=b.SpanY();
            bool beside=false;
            g.crash.Walls(g.walls).Near(b.x,b.y,std::max(sx,sy),[&](int i) { const Block& w=g.walls[size_t(i)]; beside|=w.firm && w.top>b.low && w.low<b.top && std::abs(w.x-b.x)<w.SpanX()+sx && std::abs(w.y-b.y)<w.SpanY()+sy; });
            if(beside && (Already(b,p.wild?.45:Ribs,p.wild) || (!p.wild && !Open(b)))) p.why=Known;
            else g.walls.push_back(b);
        } else if(p.why==Road && !p.wild && std::max(p.b.halfX,p.b.halfY)>.6) {
            // Something long that only reaches the road with one end: the rest of it is solid.
            const bool wide=p.b.halfX>=p.b.halfY; const double half=wide?p.b.halfX:p.b.halfY; const int n=std::clamp(int(std::ceil(half)),2,60);
            int from=-1;
            for(int k=0;k<=n;k++) {
                const auto part=[&](int a,int e) { Block b=p.b; const double at=-half+half*(a+e)/n; (wide?b.halfX:b.halfY)=half*(e-a)/n; double x,y; p.b.Out(wide?at:0.,wide?0.:at,x,y); b.x=x; b.y=y; return b; };
                const bool clear=k<n && !keep(part(k,k+1));
                if(clear && from<0) from=k;
                if(!clear && from>=0) { g.walls.push_back(part(from,k)); from=-1; ++halves; }
            }
        }
        for(const Block& b:p.rest) if(!Already(b,p.wild?.45:Ribs,p.wild)) { g.walls.push_back(b); ++halves; }
        if((p.walls=int(g.walls.size())-before)>0) p.wall=before;
    };
    for(Piece& p:pieces) place(p);
    // What stands on something that only became solid just now had nothing below it a moment ago: the end of a landing strip on its
    // sill, a crate on a slab. Those are asked once more.
    g.crash.Walls(g.walls); clock();
    constexpr size_t Lot=8192;
    const std::function<void(int)> again=[&](int k) {
        for(size_t i=size_t(k)*Lot;i<std::min(pieces.size(),size_t(k+1)*Lot);i++) {
            Piece& p=pieces[i];
            if(p.why!=Reachless || p.wild || std::max(p.b.halfX,p.b.halfY)<.2) continue;
            const double wide=std::max(p.b.halfX,p.b.halfY)+.4; bool on=false;
            g.crash.Walls(g.walls).Near(p.b.x,p.b.y,std::min(wide,3.),[&](int n) { const Block& w=g.walls[size_t(n)]; on|=size_t(n)>=first && w.top>p.b.low-Head && w.top<p.b.top-Knee && w.halfX>.45 && w.halfY>.45 && w.Touches(p.b.x,p.b.y,wide); });
            if(on) p.why=Judge(p.b,-99.,double(p.rise))==Added?Second:Reachless;
        }
    };
    const int lots=int((pieces.size()+Lot-1)/Lot);
    if(many) many(lots,again); else for(int k=0;k<lots;k++) again(k);
    clock();
    for(Piece& p:pieces) {
        if(p.why==Second) { p.why=Added; place(p); second+=p.why==Added; }
        ++count[p.why];
    }
    g.crash.Walls(g.walls); clock();
    Unfill(first);
    Unbar(first);
    clock();
    Flush(first);
    clock();
    return count[Added]+halves;
}

// What is left of a wall that has to give way after all: the parts beside the places that stay free, and all of it below `floor`.
void Firm::Carve(int wall,double floor)
{
    const Block b=g.walls[size_t(wall)]; std::vector<Block> rest; Rest(b,false,rest);
    if(floor<b.top && floor-.12>b.low+.4) { rest.push_back(b); rest.back().top=floor-.12; }
    Block& w=g.walls[size_t(wall)];
    if(rest.empty()) { w.halfX=w.halfY=.01; w.top=-90.; w.low=-91.; return; }
    w=rest.front(); g.crash.Rebuilt(wall,w); g.walls.insert(g.walls.end(),rest.begin()+1,rest.end());
}

// Many small ones can fill a floor together: the coils of a pudding, the scales of a turtle. Something may stand on a floor, but not all over it.
void Firm::Unfill(size_t first)
{
    std::map<int,double> cut; const auto& map=g.crash.Walls(g.walls);
    for(size_t n=0;n<first;n++) {
        const Block& d=g.walls[n]; const double area=4.*d.halfX*d.halfY; if(!d.deck || d.firm || d.top<-.5 || std::min(d.halfX,d.halfY)<.3 || area>600.) continue;
        const double far=std::hypot(d.halfX,d.halfY); std::vector<int> on,his; double all=0.;
        map.Near(d.x,d.y,far,[&](int i) {
            const Block& w=g.walls[size_t(i)]; if(size_t(i)==n || w.low>=d.top+1.6 || w.top<=d.top+.02 || !w.Touches(d.x,d.y,far)) return;
            if(w.firm && size_t(i)>=first) { if(w.top>d.top+Knee-.02) { on.push_back(i); all+=4.*(w.halfX+.28)*(w.halfY+.28); } } else if(!w.deck || w.top>d.top+.55) his.push_back(i);
        });
        if(on.empty() || all<(area>150.?area*.4:std::min(area*.4,1.5))) continue;
        const int nx=std::clamp(int(std::ceil(d.halfX/.18)),1,60),ny=std::clamp(int(std::ceil(d.halfY/.18)),1,60); int was=0,left=0; std::vector<open::Place> shut; std::vector<int> by;
        for(int i=0;i<nx;i++) for(int j=0;j<ny;j++) {
            double x,y; d.Out(d.halfX*((2.*i+1.)/nx-1.),d.halfY*((2.*j+1.)/ny-1.),x,y);
            if(std::any_of(his.begin(),his.end(),[&](int k) { return g.walls[size_t(k)].Touches(x,y,.28); })) continue;
            ++was; bool hit=false; for(const int k:on) if(g.walls[size_t(k)].Touches(x,y,.28)) { hit=true; by.push_back(k); }
            if(!hit) { ++left; continue; }
            open::Place at{}; at.x=x; at.y=y; at.z=d.top; shut.push_back(at);
        }
        if(was-left<4 || left*5>=was*3) continue;
        for(const open::Place& at:shut) { plots[PlotOf(at.x,at.y)].push_back(int(free.size())); free.push_back(at); }
        for(const int k:by) { const auto known=cut.emplace(k,d.top); if(!known.second) known.first->second=std::min(known.first->second,d.top); }
    }
    for(const auto& [wall,floor]:cut) Carve(wall,floor);
    unbarred+=int(cut.size()); g.crash.Walls(g.walls);
}

// Two that each leave room can shut a stair together. Where that happens the lane with the fewest of them in it is made free.
void Firm::Unbar(size_t first)
{
    std::vector<int> cut;
    for(const Stair& e:g.stairs) {
        const double l=std::hypot(e.x1-e.x0,e.y1-e.y0); if(l<.3) continue; const double dx=(e.x1-e.x0)/l,dy=(e.y1-e.y0)/l;
        for(double t=.2;t<l;t+=.35) {
            const double z=e.z0+(e.z1-e.z0)*t/l; std::vector<int> least; open::Place at{}; bool was=false,left=false;
            for(double v=-e.half+.3;v<=e.half-.29 && !left;v+=.2) {
                const double x=e.x0+dx*t-dy*v,y=e.y0+dy*t+dx*v,f=g.Floor(x,y,z+.4); if(std::abs(f-z)>.5) continue;
                std::vector<int> mine; bool his=false;
                g.crash.Walls(g.walls).Near(x,y,.28,[&](int i) {
                    const Block& w=g.walls[size_t(i)]; if(w.low>=f+1.6 || !w.Touches(x,y,.28)) return;
                    if(!w.firm) his|=w.top>(w.deck?f+.57:f+.02); else if(w.top>f+Knee-.02 && size_t(i)>=first) mine.push_back(i);
                });
                if(his) continue;
                left=mine.empty(); if(!was || mine.size()<least.size()) { least=mine; at.x=x; at.y=y; at.z=f; }
                was=true;
            }
            if(!was || left) continue;
            plots[PlotOf(at.x,at.y)].push_back(int(free.size())); free.push_back(at); cut.insert(cut.end(),least.begin(),least.end());
        }
    }
    std::sort(cut.begin(),cut.end()); cut.erase(std::unique(cut.begin(),cut.end()),cut.end());
    for(const int i:cut) Carve(i,1.e9);
    unbarred+=int(cut.size()); g.crash.Walls(g.walls);
}

// A railing and its posts are one smooth wall. Whoever walks or drives along the rail would catch on every post that sticks out a
// hand's width, so the rail becomes as thick as the posts that carry it.
void Firm::Flush(size_t first)
{
    std::vector<std::pair<int,Block>> thick;
    for(size_t i=first;i<g.walls.size();i++) {
        const Block& w=g.walls[i];
        const bool wide=w.halfX>=w.halfY; const double half=wide?w.halfX:w.halfY,thin=wide?w.halfY:w.halfX;
        if(!w.firm || w.deck || thin>.14 || half<.35) continue;
        double most[2][2]={{thin,thin},{thin,thin}};             // to either side: the furthest two, for one post alone may be something else
        int seen[24],looked=0;
        g.crash.Walls(g.walls).Near(w.x,w.y,half+.4,[&](int k) {
            const Block& o=g.walls[size_t(k)];
            if(size_t(k)==i || !o.firm || o.deck || std::max(o.halfX,o.halfY)>.3 || o.top<w.top-.15 || o.low>w.low+.1) return;
            double u,v; w.Own(o.x,o.y,u,v);
            const double c=std::abs(o.turn.c*w.turn.c+o.turn.s*w.turn.s),t=std::abs(o.turn.s*w.turn.c-o.turn.c*w.turn.s),ox=o.halfX*c+o.halfY*t,oy=o.halfX*t+o.halfY*c;
            const double along=std::abs(wide?u:v),away=wide?v:u,ho=wide?ox:oy,vo=wide?oy:ox;
            if(along>half+ho+.05 || std::abs(away)>thin+vo) return;
            for(int n=0;n<looked;n++) if(seen[n]==k) return;     // one that lies in two squares comes by twice
            if(looked==24) return;
            seen[looked++]=k;
            for(int side:{0,1}) {
                const double out=(side?away:-away)+vo;
                if(out>thin+.26) continue;
                if(out>most[side][0]) { most[side][1]=most[side][0]; most[side][0]=out; } else most[side][1]=std::max(most[side][1],out);
            }
        });
        const double lo=-most[0][1],hi=most[1][1];
        if(hi-lo<2.*thin+.02) continue;
        Block b=w; (wide?b.halfY:b.halfX)=(hi-lo)*.5;
        const double mid=(hi+lo)*.5; w.Out(wide?0.:mid,wide?mid:0.,b.x,b.y);
        if(Kept(b)) continue;
        thick.push_back({int(i),b});
    }
    const auto cell=[](double v) { return std::floor(v/20.); };
    for(const auto& [i,b]:thick) {
        Block& w=g.walls[size_t(i)]; const Block old=w; w=b;
        const auto same=[&](double from,double to,double was0,double was1) { return cell(from)==cell(was0) && cell(to)==cell(was1); };
        if(!same(b.x-b.SpanX(),b.x+b.SpanX(),old.x-old.SpanX(),old.x+old.SpanX()) || !same(b.y-b.SpanY(),b.y+b.SpanY(),old.y-old.SpanY(),old.y+old.SpanY())) g.crash.Rebuilt(i,b);
    }
    flush=int(thick.size());
}

bool Firm::Stands(const Block& b) const
{
    // In it, not on it. A lamp along a path he walks round.
    const double sx=b.SpanX()+.9,sy=b.SpanY()+.9; const bool small=std::max(b.halfX,b.halfY)<open::Small;
    for(double x=std::floor((b.x-sx)/Plot)*Plot;x<=b.x+sx;x+=Plot) for(double y=std::floor((b.y-sy)/Plot)*Plot;y<=b.y+sy;y+=Plot) {
        const auto plot=plots.find(PlotOf(x+.5,y+.5)); if(plot==plots.end()) continue;
        for(const int i:plot->second) { const open::Place& p=free[size_t(i)]; if(!(p.way && small) && p.z+.08<b.top && p.z+1.68>b.low && b.Touches(p.x,p.y,p.r+.06)) return true; }
    }
    return false;
}
bool Firm::Parked(const Block& b) const
{
    for(int v=0;v<VehicleCount;v++) if(const Pose& p=v==Foot?g.Player():g.base[size_t(v)]; p.z<b.top-.12 && p.z+1.6>b.low && b.Touches(p.x,p.y,v==Foot?.4:1.3)) return true;
    // Small things right in front of a car that is parked: it has to get away.
    if(b.halfX<.8 && b.halfY<.8 && b.top<b.low+1.) for(int v=1;v<VehicleCount;v++) {
        const Pose& p=g.base[size_t(v)];
        if(g.KindOf(Vehicle(v))==Kind::Boat || p.z>b.top || p.z+1.6<b.low) continue;
        const double c=std::cos(p.yaw),n=std::sin(p.yaw),along=(b.x-p.x)*c+(b.y-p.y)*n,side=(b.y-p.y)*c-(b.x-p.x)*n;
        if(along>0. && along<g.Ride(Vehicle(v)).length*.5+7. && std::abs(side)<1.9) return true;
    }
    return false;
}

// A rock in the land. It lies in the side of a mountain up to its middle, and all that matters is where it comes out of the grass, and
// whether he can stand there: ten thousand of them hang in cliffs. The land is asked every five metres, and every metre and a half where
// it passes the height of this piece.
Firm::Why Firm::Wild(Block& b) const
{
    if(b.top<-.5 || (b.halfX<.05 && b.halfY<.05)) return Flat;
    const double from=b.low-Head,to=b.top-Knee,reachX=b.halfX+.34,reachY=b.halfY+.34;
    constexpr int Most=48;
    const int nx=std::clamp(int(std::ceil(reachX/2.5)),2,Most),ny=std::clamp(int(std::ceil(reachY/2.5)),2,Most);
    const auto land=[&](double u,double v,double& x,double& y) { b.Out(u,v,x,y); return std::max(-.1,Terrain(x,y)); };
    const auto meets=[&](double x,double y,double h) { return h>=from && h<=to && (h<12. || std::hypot(Terrain(x+.8,y)-h,Terrain(x,y+.8)-h)<.8*1.15); };
    double row[2][Most+1]; bool buried=true,met=false;
    for(int j=0;j<=ny && !met;j++) {
        double* now=row[j&1]; const double* last=row[(j&1)^1];
        const double v=reachY*(2.*j/ny-1.);
        for(int i=0;i<=nx && !met;i++) { double x,y; const double h=now[i]=land(reachX*(2.*i/nx-1.),v,x,y); buried&=h>to; met=meets(x,y,h); }
        for(int i=1;i<=nx && j>0 && !met;i++) {
            const double least=std::min({now[i],now[i-1],last[i],last[i-1]}),most=std::max({now[i],now[i-1],last[i],last[i-1]});
            if(most+1.5<from || least-1.5>to) continue;
            const double wide=2.*reachX/nx,deep=2.*reachY/ny; const int a=int(std::ceil(wide/1.5)),e=int(std::ceil(deep/1.5));
            for(int k=0;k<=a && !met;k++) for(int m=0;m<=e && !met;m++) {
                if((k==0 || k==a) && (m==0 || m==e)) continue;
                double x,y; const double h=land(reachX*(2.*(i-1)/nx-1.)+wide*k/a,v-deep*m/e,x,y); buried&=h>to; met=meets(x,y,h);
            }
        }
    }
    if(!met) return buried?Flat:Reachless;
    return Already(b,.45,true)?Known:End(b,true);
}

Firm::Why Firm::Judge(Block& b,double land,double rise) const
{
    double tall=b.top-b.low;
    if((b.halfX<.02 && b.halfY<.02) || (tall<.05 && std::min(b.halfX,b.halfY)<.03) || b.top<-.5) return Flat;
    // Nearly everything lies on the ground or stands far above it: the land is asked once.
    if(land<-50.) land=Terrain(b.x,b.y);
    bool deep=false;
    if(b.top<land+.2 && land>0.) {
        // In the ground in the middle. On a slope it may stand out of it on one side,
        double least=land;
        if(std::max(b.halfX,b.halfY)>.6) for(int k=0;k<4;k++) { double x,y; b.Out((k&1?.96:-.96)*b.halfX,(k&2?.96:-.96)*b.halfY,x,y); least=std::min(least,Terrain(x,y)); }
        // or it stands in a tunnel, beside a road that goes through the mountain.
        if(b.top<least+.2) { if(b.top>land-3.) return Flat; const double f=g.Floor(b.x,b.y,b.top-.1); if(f>b.top-.15 || f<b.top-4.) return Flat; deep=true; }
    }
    if(Already(b,Ribs)) return Known;
    // Is there any floor at the right height below it? Most of a city hangs too high, and that is a cheap question.
    const double from=b.low-Head,to=b.top-Knee,wide=std::max(b.halfX,b.halfY)+.4;
    bool some=deep;
    for(int k=0;k<5 && !some;k++) { const double f=std::max(-.1,Surface(b.x+(k==1?wide:k==2?-wide:0.),b.y+(k==3?wide:k==4?-wide:0.))); some=f>from-.6 && f<to+.6; }
    // Under a bridge: what counts there is the water and the land, not the road above it.
    if(!some && Surface(b.x,b.y)>land+1.) for(int k=0;k<5 && !some;k++) { const double f=std::max(-.1,Terrain(b.x+(k==1?wide:k==2?-wide:0.),b.y+(k==3?wide:k==4?-wide:0.))); some=f>from-.6 && f<to+.6; }
    if(!some) g.crash.Walls(g.walls).Near(b.x,b.y,wide,[&](int i) { const Block& w=g.walls[size_t(i)]; some|=w.top>from && w.top<to+.1 && (w.deck || (w.halfX>2.2 && w.halfY>2.2)) && w.Touches(b.x,b.y,wide); });
    if(!some) for(const Stair& e:g.stairs) if(std::max(e.z0,e.z1)>from && std::min(e.z0,e.z1)<to && std::min(e.x0,e.x1)-e.half-wide<b.x && std::max(e.x0,e.x1)+e.half+wide>b.x && std::min(e.y0,e.y1)-e.half-wide<b.y && std::max(e.y0,e.y1)+e.half+wide>b.y) { some=true; break; }
    if(!some) { double s=0.,side=0.,z=0.; some=RailNear(b.x,b.y,wide+8.,s,side,z) && z+1.2>from && z<to+.5; }
    if(!some) return Reachless;
    // Where he could stand beside it: is it as high there as his knees, and not above his head?
    bool meets=false;
    const double reachX=b.halfX+.34,reachY=b.halfY+.34;
    const int nx=std::clamp(int(b.halfX/.6),1,8),ny=std::clamp(int(b.halfY/.6),1,8);
    const auto stands=[&](double x,double y) {
        // In the water it is his boat, or his swimming head, that meets it.
        double f=g.Floor(x,y,b.top-Knee-.6);
        const bool wet=f<-.6;
        if(wet) f=0.;
        if(b.top<f+(wet?.2:Knee) || b.low>f+Head) return;
        meets=meets || !g.Obstructed(x,y,f+.02,.05);
    };
    for(int k=-nx;k<=nx && !meets;k++) for(double s:{-1.,1.}) { double x,y; b.Out(reachX*k/nx,s*reachY,x,y); stands(x,y); }
    for(int k=-ny;k<=ny && !meets;k++) for(double s:{-1.,1.}) { double x,y; b.Out(s*reachX,reachY*k/ny,x,y); stands(x,y); }
    if(!meets) {
        // The top of a building that is drawn thicker than it is solid: there he would stand in it up to his knees.
        if(b.halfX<.8 || b.halfY<.8 || tall<.25) return Reachless;
        for(int k=0;k<5;k++) {
            double x,y; b.Out(k==4?0.:(k&1?.7:-.7)*b.halfX,k==4?0.:(k&2?.7:-.7)*b.halfY,x,y);
            const double f=g.Floor(x,y,b.top-.6);
            if(f<b.low-.75 || f>b.top-.2 || f<Terrain(x,y)+2. || g.Obstructed(x,y,b.top+.02,.05)) return Reachless;
        }
        return End(b,false);
    }
    // A floor, a step or the filling below one: his feet go over it. (Something tall that only touches a roof is no floor.)
    // And a ramp with whatever fills it up from below: the nose of a car is there before its wheels are, and would drive against it.
    // A level foundation in a slope is neither: he walks onto it on the high side and stands against it on the low one.
    int under=0,upon=0,slopes=0,ground=0; bool middle=false; double lowest=1e9,highest=-1e9;
    for(int k=0;k<5;k++) {
        double x,y; b.Out(k==4?0.:(k&1?.8:-.8)*b.halfX,k==4?0.:(k&2?.8:-.8)*b.halfY,x,y);
        const double f=g.Floor(x,y,b.top-.3); const bool as=f>b.top-.3 && (f<b.top+.1 || f<Terrain(x,y)+.05);
        under+=f>b.top-.3 && !(deep && f>b.top+3.); upon+=as; middle=as;
        ground+=f<Terrain(x,y)+.05;
        if(f>b.top-.3-rise && f<b.top+.7) { ++slopes; lowest=std::min(lowest,f); highest=std::max(highest,f); }
    }
    const bool ramp=slopes>2 && highest-lowest>.06;
    const bool sill=ground==5 && rise<.1 && tall>.5 && std::min(b.halfX,b.halfY)>.8;
    if(!sill && ((tall<.7?under>0:middle && upon>2) || ramp)) {
        // What carries that floor goes down from there, and below it stands in his way: the pier of a bridge, the side of a flat with a roof.
        const double below=(ramp?lowest-(highest-lowest)*.3:b.top)-1.1;
        if(tall<2.6 || below<b.low+1.3) return Tread;
        b.top=below; tall=b.top-b.low;
        if(Already(b,Ribs)) return Known;
        meets=false;
        for(int k=-nx;k<=nx && !meets;k++) for(double s:{-1.,1.}) { double x,y; b.Out(reachX*k/nx,s*reachY,x,y); stands(x,y); }
        for(int k=-ny;k<=ny && !meets;k++) for(double s:{-1.,1.}) { double x,y; b.Out(s*reachX,reachY*k/ny,x,y); stands(x,y); }
        if(!meets) return Tread;
    }
    if(!Open(b)) return Known;                                          // solid already, by whatever else there is: all of it
    return End(b,false);
}

// It is solid to the eye and to nothing else. But what its owner laid out to walk on stays open: rather a hole than a shut door, he has to be able to go in.
Firm::Why Firm::End(Block& b,bool wild) const
{
    Block q=b; const Fill room=Room(q,wild);
    if(room==Under && std::max(b.halfX,b.halfY)<=1.3) b=q; else if(room!=None) return Hall;
    if(OnRails(b)) return Rails;
    if(Bars(b) || Stands(b) || Parked(b)) return Taken;
    return keep && keep(b) && (wild || !Backed(b))?Road:Added;
}

// The table knows a house as he meets it from the street: whatever is shut in at the height of his knees is solid, from there up to the roof, also when there is a
// hall behind the door or a terrace on top of it. The owner's own floors and walls know better. So a block as large as a room that would swallow a floor of his,
// with room above it, goes no higher than that floor, and where he has put his own walls round a place and left it open none of mine fills it.
Firm::Fill Firm::Room(Block& b,bool wild,bool part,double* share) const
{
    const double thin=std::min(b.halfX,b.halfY);
    if(thin<(part?.2:wild?.3:.5) || b.top-b.low<1.) return None;
    const double sx=b.SpanX(),sy=b.SpanY();
    // Laid by somebody: a deck, a stair, a floor of one of his own rules. Not the land, a road, or the top of something solid.
    const auto laid=[&](double x,double y,double f) {
        bool deck=false,roof=false;
        g.crash.Walls(g.walls).Near(x,y,0.,[&](int i) { const Block& w=g.walls[size_t(i)]; if(w.firm || std::abs(w.top-f)>.03 || !w.Touches(x,y,1.e-4)) return; (w.deck?deck:roof)=true; });
        return deck || !roof;
    };
    const int nx=std::clamp(int(std::ceil(b.halfX/.45)),1,14),ny=std::clamp(int(std::ceil(b.halfY/.45)),1,14); const double cell=4.*b.halfX*b.halfY/(nx*ny);
    std::vector<double> floors; int empty=0; double lowest=0.;
    for(int i=0;i<nx;i++) for(int j=0;j<ny;j++) {
        double x,y; b.Out(b.halfX*((2.*i+1.)/nx-1.),b.halfY*((2.*j+1.)/ny-1.),x,y); const double land=std::max(-.6,Surface(x,y)); double from=b.top-.45;
        for(int k=0;k<9;k++) {
            const double f=g.Floor(x,y,from-.6); if(f<-.6 || f<b.low-1.4) break;
            const bool clear=f<b.top-.45 && !g.Obstructed(x,y,f+.02,.28);
            if(clear && f>land+.04 && laid(x,y,f)) floors.push_back(f);
            if(f<=land+.04 || f<b.low+.5) { if(clear) { ++empty; lowest+=f; } break; }
            from=f-.9;
        }
    }
    const double enough=std::min(.8,.4*4.*b.halfX*b.halfY);
    if(!floors.empty()) {
        // The lowest one that is more than a ledge.
        std::sort(floors.begin(),floors.end()); size_t last=0;
        for(size_t i=0;i<floors.size();i++) {
            while(floors[i]-floors[last]>1.2) ++last;
            if(double(i-last+1)*cell<enough) continue;
            if(share) *share=double(floors.size()-last)/(nx*ny);
            const double at=floors[last]; if(at<b.low+1.1) { if(at>b.low+.25 || wild) return Over; break; }          // one that stands on that floor, and not round it: a stall, a kiosk
            b.top=at-.12; return Under;
        }
    }
    if(part || wild || !empty || thin<.9 || b.top-b.low<2.2 || double(empty)<.3*nx*ny) return None;
    // A room at the foot of it: how much of its edge has a wall of the owner?
    const double f=lowest/empty; const int ex=std::max(3,nx),ey=std::max(3,ny); int all=0,closed=0;
    const auto edge=[&](double u,double v) { double x,y; b.Out(u,v,x,y); ++all; closed+=g.Obstructed(x,y,f+.02,.5); };
    for(double side:{-1.,1.}) { for(int i=0;i<ex;i++) edge(b.halfX*((2.*i+1.)/ex-1.),side*b.halfY); for(int j=0;j<ey;j++) edge(side*b.halfX,b.halfY*((2.*j+1.)/ey-1.)); }
    return closed*5>=all*2?Hollow:None;
}

// The parts of it that shut nothing: a wall with a doorway in it stays a wall on both sides of the door. Halved until what is left is as wide as the door.
void Firm::Rest(const Block& b,bool wild,std::vector<Block>& out) const
{
    if(Parked(b) && std::max(b.halfX,b.halfY)<=3.) return;
    { Block q=b; if(Room(q,wild)==Hollow) return; }
    std::vector<Block> todo{b};
    while(!todo.empty()) {
        const Block p=todo.back(); todo.pop_back(); Block q=p; double share=0.; const Fill room=Room(q,wild,true,&share);
        if(room==None && !Kept(p)) { if(!wild || Wild(q)==Added) out.push_back(p); continue; }          // of a rock: only where it comes out of the grass
        const bool wide=p.halfX>=p.halfY; const double half=wide?p.halfX:p.halfY;
        if(room==Under && (share>.6 || half<=.7) && q.top>q.low+.4 && !Kept(q)) { out.push_back(q); continue; }
        if(half<=(wild?1.:.7) || (room==Over && share>.8)) continue;
        for(double side:{-.5,.5}) { Block e=p; (wide?e.halfX:e.halfY)=half*.5; p.Out(wide?side*half:0.,wide?0.:side*half,e.x,e.y); todo.push_back(e); }
    }
    if(out.size()>(wild?400:48)) out.clear();                                  // riddled: then it is no wall
}

bool Firm::Kept(const Block& b) const { return Stands(b) || Parked(b) || OnRails(b) || Bars(b) || (keep && keep(b)); }

// As far out as a carriage and a hand, from above the sleepers to its roof. What stands beside the track stays further away.
bool Firm::OnRails(const Block& b) const
{
    double s=0.,side=0.,z=0.; const double far=std::hypot(b.halfX,b.halfY);
    if(!RailNear(b.x,b.y,std::max(12.,far+Rail::Body+1.),s,side,z)) return false;
    if(std::abs(side)<2.4+std::min(b.halfX,b.halfY) && b.low<z+4.4 && b.top>z-.5) return true;
    if(std::abs(side)>far+Rail::Body+.2 || b.low>z+30. || b.top<z-30.) return false;
    for(double d=-far-2.;d<=far+2.;d+=.5) { const RailPoint p=RailAt(s+d); if(b.top>p.z+.5 && b.low<p.z+3.9 && b.Touches(p.x,p.y,Rail::Body+.12)) return true; }
    return false;
}

// At every step of a stair there is a place to go by, if there was one.
bool Firm::Bars(const Block& b) const
{
    const double sx=b.SpanX()+.35,sy=b.SpanY()+.35;
    for(const Stair& e:g.stairs) {
        if(std::min(e.x0,e.x1)-e.half>b.x+sx || std::max(e.x0,e.x1)+e.half<b.x-sx || std::min(e.y0,e.y1)-e.half>b.y+sy || std::max(e.y0,e.y1)+e.half<b.y-sy || std::max(e.z0,e.z1)+1.7<b.low || std::min(e.z0,e.z1)+Knee>b.top) continue;
        const double l=std::hypot(e.x1-e.x0,e.y1-e.y0); if(l<.3) continue; const double dx=(e.x1-e.x0)/l,dy=(e.y1-e.y0)/l;
        for(double t=.2;t<l;t+=.35) {
            const double z=e.z0+(e.z1-e.z0)*t/l; if(z+Knee>=b.top || z+1.6<=b.low) continue;
            const auto lanes=[&](const auto& each) { for(double v=-e.half+.3;v<=e.half-.29;v+=.2) each(e.x0+dx*t-dy*v,e.y0+dy*t+dx*v); };
            bool meets=false; lanes([&](double x,double y) { meets=meets || b.Touches(x,y,.28); }); if(!meets) continue;
            bool was=false,left=false; lanes([&](double x,double y) { if(left) return; const double f=g.Floor(x,y,z+.4); if(std::abs(f-z)>.5 || g.Obstructed(x,y,f+.02,.28)) return; was=true; left=!b.Touches(x,y,.28); });
            if(was && !left) return true;
        }
    }
    return false;
}

// A panel on the front of a building that stands along the strip already: whoever is there has met the building itself by then.
bool Firm::Backed(const Block& b) const
{
    const bool wide=b.halfX>=b.halfY; const double half=wide?b.halfX:b.halfY,thin=wide?b.halfY:b.halfX;
    if(thin>.25 || half<.5) return false;                           // a post is no panel
    for(double side:{-1.,1.}) {
        bool all=true;
        for(double at:{-.8,0.,.8}) {
            double x,y; const double u=half*at,v=side*(thin+.5); b.Out(wide?u:v,wide?v:u,x,y);
            bool in=false; g.crash.Walls(g.walls).Near(x,y,0.,[&](int i) { const Block& w=g.walls[size_t(i)]; in|=!w.firm && !w.deck && w.low<b.low+.5 && w.top>std::min(b.top,b.low+2.)-.1 && w.Touches(x,y,.05); });
            all=all && in;
        }
        if(all) return true;
    }
    return false;
}

Lanes::Lanes(const Atlas& atlas,const RoadNetwork& network):traffic(network),cells(size_t(Side)*Side)
{
    // What stands along the kerb may stand half a metre into the road.
    for(const Street& r:atlas.Roads()) for(size_t i=1;i<r.line.size()+size_t(r.closed);i++) {
        const Waypoint &a=r.line[i-1],&b=r.line[i%r.line.size()];
        Add({a.x,a.y,a.z,b.x,b.y,b.z,std::max(r.width*.5-.5,std::min(r.width*.5,1.25))});      // a path in the mountains is no wider than a ride: that stays free from edge to edge
    }
    for(int k=0;k<int(Arena::Sky);k++) {
        const Loop& loop=ArenaLoop(Arena(k)); const size_t n=loop.points.size();
        for(size_t i=0;i<n;i++) { const auto &a=loop.points[i],&b=loop.points[(i+1)%n]; Add({a.x,a.y,a.z,b.x,b.y,b.z,loop.half-.5}); }
    }
    { const auto& way=dino::Track(); for(size_t i=0;i<way.size();i++) { const Waypoint &p=way[i],&q=way[(i+1)%way.size()]; Add({p.x,p.y,p.z,q.x,q.y,q.z,2.4}); } }
    // A plane is wider than its strip.
    Add({-420.,0.,Ground,980.,0.,Ground,30.});
    Add({dino::X+dino::StripWest.x-20.,dino::Y+dino::StripWest.y,Ground,dino::X+dino::StripEast.x+20.,dino::Y+dino::StripEast.y,Ground,16.});
}
void Lanes::Add(const Leg& l)
{
    const int id=int(legs.size()); legs.push_back(l);
    const auto at=[](double v) { return std::clamp(int((v+Edge)/Cell),0,Side-1); };
    // Square by square along it: a long road at an angle is not in everything beside it.
    const double dx=l.x1-l.x0,dy=l.y1-l.y0; const int bits=std::max(1,int(std::hypot(dx,dy)/Cell)+1);
    for(int k=0;k<bits;k++) {
        const double ax=l.x0+dx*k/bits,ay=l.y0+dy*k/bits,bx=l.x0+dx*(k+1)/bits,by=l.y0+dy*(k+1)/bits;
        for(int j=at(std::min(ay,by)-l.half);j<=at(std::max(ay,by)+l.half);j++) for(int i=at(std::min(ax,bx)-l.half);i<=at(std::max(ax,bx)+l.half);i++) {
            auto& c=cells[size_t(j)*Side+size_t(i)]; if(c.empty() || c.back()!=id) c.push_back(id);
        }
    }
}
bool Lanes::Touches(const Block& b) const
{
    const auto at=[](double v) { return std::clamp(int((v+Edge)/Cell),0,Side-1); };
    const double sx=b.SpanX(),sy=b.SpanY();
    for(int j=at(b.y-sy);j<=at(b.y+sy);j++) for(int i=at(b.x-sx);i<=at(b.x+sx);i++) for(const int k:cells[size_t(j)*Side+size_t(i)]) {
        const Leg& l=legs[size_t(k)];
        const double dx=l.x1-l.x0,dy=l.y1-l.y0,sq=std::max(1e-9,dx*dx+dy*dy);
        // The place on the road nearest to it, looked for from both sides in turn.
        double px=b.x,py=b.y,s=0.;
        for(int n=0;n<16;n++) { const double was=s; s=std::clamp(((px-l.x0)*dx+(py-l.y0)*dy)/sq,0.,1.); b.Nearest(l.x0+dx*s,l.y0+dy*s,px,py); if(n>2 && std::abs(s-was)*sq<1.e-4) break; }
        const double z=l.z0+(l.z1-l.z0)*s;
        if(b.low>z+5. || b.top<z-2.2 || std::hypot(px-l.x0-dx*s,py-l.y0-dy*s)>=l.half) continue;
        // The line of a road runs straight from point to point, up to a metre above or below the road itself, and on a slope one side of it lies lower.
        double least=z,most=z; for(const double road:{Surface(l.x0+dx*s,l.y0+dy*s),Surface(px,py),Terrain(px,py)}) if(std::abs(road-z)<1.6) { least=std::min(least,road); most=std::max(most,road); }
        if(b.low<most+3.4 && b.top>least-.6) return true;
    }
    Pose p; p.x=b.x; p.y=b.y; p.z=b.low; p.yaw=b.turn.angle;
    return traffic.Touches(p,b.halfX,b.halfY);
}
}
