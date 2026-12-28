// What looks solid is solid. The game writes its whole world down with -IslandTest -IslandDump (IslandDump.cpp): every mesh with its
// triangles, where it stands, and the walls the game goes by. This compares the two in columns of 25 cm, wherever he can come on foot,
// on wheels or on the water: is something drawn between his knees and his head, and does the game let him walk through it?
//   Solid <folder with World.txt and Mesh.bin> [lines]     the list, worst first; fails above the limits at the bottom
//   SOLID_PART=land  only rocks, trees and plants; anything else: only what was built. Side by side they take about a minute.
//   SOLID_AREA="x0 y0 x1 y1"  only there      SOLID_ONLY=name  only meshes with that in their name      SOLID_ALL=1  soft things as well      SOLID_SORT=s  only large single models
#include "IslandOutline.h"
#include "IslandSolid.h"
#include "IslandTraffic.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandHangar.inl"
#include "IslandSpook.inl"
#include "IslandBroer.inl"
#include "IslandBoor.inl"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace island;
namespace
{
struct V { double x=0.,y=0.,z=0.; };
V operator+(V a,V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
V operator-(V a,V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
V operator*(V a,double s) { return {a.x*s,a.y*s,a.z*s}; }
V Cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double Len(V a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }
struct Form { std::vector<V> at; std::vector<int> tri; std::vector<V> cloud; int uses=0; double most=0.; };
struct Mesh { std::string path,name,skin; V lo,hi; bool seen=true; int form=-1; bool soft=false; };
struct Thing { int mesh; char sort; V at,ax[3],scale; V lo,hi; };
std::vector<Form> forms; std::vector<Mesh> meshes; std::vector<Thing> things;
std::map<std::string,int> known;
bool drawn=false;                                          // Tests/Ghost.cpp: also what hangs on something else, a door or a parked ride
int planned=0;                                              // the first wall that comes out of Tests/World.txt

bool Has(const std::string& a,const char* b) { return a.find(b)!=std::string::npos; }
// Whatever gives way when he walks into it, or is not a thing at all.
bool Soft(const Mesh& m)
{
    for(const char* s:{"/Folk/","/Cast/","/Mods/","/Life/","/Animals/"}) if(Has(m.path,s)) return true;
    for(const char* s:{"foliage","blossom","bush","grass","Grass","flower","Flower","fern","reed","Reed","ivy","leaf","Leaf","Frond","lily","moss","kelp","coral","Coral","weed","Weed","heather","clover","flag","Flag","rope","Rope","Confetti","confetti",
        "Cloud","Smoke","smoke","Steam","Spray","Splash","Foam","Shadow","Decal","Glow","Beam","Spark","Halo","_prop"}) if(Has(m.name,s)) return true;
    for(const char* s:{"Water","water","Foam","Glow","Light","Beam","Leaf","Cloth","Flag","Banner","Rope","Smoke","Halo","Shadow","Shade"}) if(Has(m.skin,s)) return true;
    return Yields(m.path,m.skin);
}
// The shapes of the engine itself, in case Mesh.bin does not have them.
int Plain(const std::string& name,const V& lo,const V& hi)
{
    Form f;
    const V c=(lo+hi)*.5,h=(hi-lo)*.5;
    const auto quad=[&](int a,int b,int d,int e) { for(int i:{a,b,d,a,d,e}) f.tri.push_back(i); };
    if(name=="Cube") {
        for(int i=0;i<8;i++) f.at.push_back({c.x+(i&1?h.x:-h.x),c.y+(i&2?h.y:-h.y),c.z+(i&4?h.z:-h.z)});
        quad(0,1,3,2); quad(4,5,7,6); quad(0,1,5,4); quad(2,3,7,6); quad(0,2,6,4); quad(1,3,7,5);
    } else if(name=="Cylinder" || name=="Cone") {
        const int n=16; const double top=name=="Cone"?.02:1.;
        for(int k=0;k<2;k++) for(int i=0;i<n;i++) { const double a=i*6.283185307/n,r=k?top:1.; f.at.push_back({c.x+r*h.x*std::cos(a),c.y+r*h.y*std::sin(a),k?hi.z:lo.z}); }
        f.at.push_back({c.x,c.y,hi.z});
        for(int i=0;i<n;i++) { const int j=(i+1)%n; quad(i,j,n+j,n+i); f.tri.insert(f.tri.end(),{n+i,n+j,2*n}); }
    } else if(name=="Sphere") {
        const int n=14,m=8;
        for(int k=0;k<=m;k++) for(int i=0;i<n;i++) { const double a=i*6.283185307/n,b=k*3.14159265/m; f.at.push_back({c.x+h.x*std::sin(b)*std::cos(a),c.y+h.y*std::sin(b)*std::sin(a),c.z-h.z*std::cos(b)}); }
        for(int k=0;k<m;k++) for(int i=0;i<n;i++) { const int j=(i+1)%n; quad(k*n+i,k*n+j,(k+1)*n+j,(k+1)*n+i); }
    } else return -1;
    forms.push_back(std::move(f));
    return int(forms.size())-1;
}
bool Load(const std::string& dir,Game& g)
{
    if(FILE* f=std::fopen((dir+"/Mesh.bin").c_str(),"rb")) {
        char name[160]; int n=0,k=0;
        while(std::fread(name,160,1,f)==1 && std::fread(&n,4,1,f)==1 && std::fread(&k,4,1,f)==1) {
            std::vector<float> p(size_t(n)*3); Form form; form.tri.resize(size_t(k));
            if(std::fread(p.data(),12,size_t(n),f)!=size_t(n) || std::fread(form.tri.data(),4,size_t(k),f)!=size_t(k)) break;
            for(int i=0;i<n;i++) form.at.push_back({p[size_t(i)*3],p[size_t(i)*3+1],p[size_t(i)*3+2]});
            if(k) { known[name]=int(forms.size()); forms.push_back(std::move(form)); }
        }
        std::fclose(f);
    }
    FILE* f=std::fopen((dir+"/World.txt").c_str(),"rb"); if(!f) return false;
    static char line[4096]; std::unordered_map<unsigned,int> id; std::map<std::string,int> missing;
    double part[4]={-1e9,-1e9,1e9,1e9}; if(const char* q=std::getenv("SOLID_AREA")) if(std::sscanf(q,"%lf %lf %lf %lf",part,part+1,part+2,part+3)==4) { part[0]-=12.; part[1]-=12.; part[2]+=12.; part[3]+=12.; }
    g.walls.clear(); g.stairs.clear();
    while(std::fgets(line,sizeof line,f)) {
        if(line[0]=='m') {
            unsigned n; char a[600],b[600]; int s,c; Mesh m;
            if(std::sscanf(line,"m %u %599s %599s %d %d %lf %lf %lf %lf %lf %lf",&n,a,b,&s,&c,&m.lo.x,&m.lo.y,&m.lo.z,&m.hi.x,&m.hi.y,&m.hi.z)!=11) continue;
            m.path=a; m.name=m.path.substr(m.path.rfind('/')+1); m.skin=b; m.seen=s; m.soft=Soft(m);
            const auto have=known.find(m.path);
            m.form=have!=known.end()?have->second:Plain(m.name,m.lo,m.hi);
            if(have==known.end() && m.form>=0) known[m.path]=m.form;
            id[n]=int(meshes.size()); meshes.push_back(m);
        } else if(std::strchr(drawn?"isc":"is",line[0]) && line[1]==' ') {
            unsigned n; int k; double x,y,z,qx,qy,qz,qw,sx,sy,sz; char c;
            if(std::sscanf(line,"%c %u %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",&c,&n,&k,&x,&y,&z,&qx,&qy,&qz,&qw,&sx,&sy,&sz)!=13) continue;
            Thing t; t.mesh=id[n]; t.sort=c; t.at={x,y,z}; t.scale={sx,sy,sz};
            const Mesh& m=meshes[size_t(t.mesh)];
            if(!m.seen) continue;
            if(m.form<0) { if(!m.soft) missing[m.path]++; continue; }
            t.ax[0]={1-2*(qy*qy+qz*qz),2*(qx*qy+qz*qw),2*(qx*qz-qy*qw)}; t.ax[1]={2*(qx*qy-qz*qw),1-2*(qx*qx+qz*qz),2*(qy*qz+qx*qw)}; t.ax[2]={2*(qx*qz+qy*qw),2*(qy*qz-qx*qw),1-2*(qx*qx+qy*qy)};
            const V c0{(m.lo.x+m.hi.x)*.5*sx,(m.lo.y+m.hi.y)*.5*sy,(m.lo.z+m.hi.z)*.5*sz},h{std::abs((m.hi.x-m.lo.x)*.5*sx),std::abs((m.hi.y-m.lo.y)*.5*sy),std::abs((m.hi.z-m.lo.z)*.5*sz)};
            const V mid=t.at+t.ax[0]*c0.x+t.ax[1]*c0.y+t.ax[2]*c0.z;
            const auto e=[&](double a,double b,double d) { return std::abs(a)*h.x+std::abs(b)*h.y+std::abs(d)*h.z; };
            const V r{e(t.ax[0].x,t.ax[1].x,t.ax[2].x),e(t.ax[0].y,t.ax[1].y,t.ax[2].y),e(t.ax[0].z,t.ax[1].z,t.ax[2].z)};
            t.lo=mid-r; t.hi=mid+r;
            if(t.hi.x<part[0] || t.lo.x>part[2] || t.hi.y<part[1] || t.lo.y>part[3]) continue;
            things.push_back(t);
            Form& shape=forms[size_t(m.form)]; ++shape.uses; shape.most=std::max({shape.most,std::abs(sx),std::abs(sy),std::abs(sz)});
        } else if(line[0]=='w') {
            Block b{}; int deck=0,firm=0; double turn=0.;
            if(std::sscanf(line,"w %lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm)<7) continue;
            b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3;
            if(b.low<-99.) b.low=-1.e9;
            b.deck=deck; if(turn!=0.) b.turn=turn;
            g.walls.push_back(b);
        } else if(line[0]=='a') { Stair s{}; if(std::sscanf(line,"a %lf %lf %lf %lf %lf %lf %lf",&s.x0,&s.y0,&s.z0,&s.x1,&s.y1,&s.z1,&s.half)==7) g.stairs.push_back(s); }
    }
    std::fclose(f);
    // SOLID_WALLS=Tests/World.txt: the walls of a newer version than the pictures.
    if(const char* other=std::getenv("SOLID_WALLS")) if(FILE* w=std::fopen(other,"rb")) {
        g.walls.clear(); g.stairs.clear();
        for(const Inside* at:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside,&HangarInside,&SpookInside,&BroerInside}) g.Furnish(*at);
        const int first=planned=int(g.walls.size());
        while(std::fgets(line,sizeof line,w)) {
            Block b{}; Stair s{}; int deck=0,firm=0; double turn=0.;
            if(line[0]=='W' && std::sscanf(line,"W %lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm)>=7) { if(b.low<-98.) b.low=-1.e9; b.deck=deck; if(turn!=0.) b.turn=turn; b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; g.walls.push_back(b); }
            else if(line[0]=='F') { int kind=0,wall=-1; double x,y,z,high,wide,hx,hy; if(std::sscanf(line,"F %d %lf %lf %lf %lf %lf %lf %lf %d",&kind,&x,&y,&z,&high,&wide,&hx,&hy,&wall)==9) g.crash.AddFrail(Brittle(kind),x,y,z,high,wide,hx,hy,wall<0?-1:first+wall); }
            else if(line[0]=='S' && std::sscanf(line,"S %lf %lf %lf %lf %lf %lf %lf",&s.x0,&s.y0,&s.z0,&s.x1,&s.y1,&s.z1,&s.half)==7) g.stairs.push_back(s);
        }
        std::fclose(w);
    }
    if(!missing.empty()) {
        std::printf("%zu meshes without a shape, not looked at:",missing.size());
        int n=0; for(const auto& e:missing) if(n++<8) std::printf(" %s (%d)",e.first.substr(e.first.rfind('/')+1).c_str(),e.second);
        std::puts("");
    }
    return true;
}

// A rock of a hundred thousand triangles that lies in three thousand places: one point in every twelve centimetres of it will do.
void Thin(Form& f)
{
    const double cell=.12/std::max(.01,f.most);
    std::unordered_set<long long> seen;
    const auto put=[&](const V& p) { if(seen.insert((((long long)std::floor(p.x/cell)+500000)*1000000LL+((long long)std::floor(p.y/cell)+500000))*1000003LL+(long long)std::floor(p.z/cell)).second) f.cloud.push_back(p); };
    for(size_t q=0;q+2<f.tri.size();q+=3) {
        const V &a=f.at[size_t(f.tri[q])],&b=f.at[size_t(f.tri[q+1])],&c=f.at[size_t(f.tri[q+2])];
        const int bits=std::clamp(int(std::ceil(std::max({Len(b-a),Len(c-a),Len(c-b)})/cell)),1,2000);
        for(int u=0;u<=bits;u++) for(int v=0;v<=bits-u;v++) put(a+(b-a)*(double(u)/bits)+(c-a)*(double(v)/bits));
    }
}

// A shape as it is needed: what stands nowhere in this part of the land is thrown away, and of what became points the triangles too.
void Shape(Form& f)
{
    if(f.uses>10 && f.tri.size()>3000) Thin(f);
    if(!f.uses || !f.cloud.empty()) { std::vector<V>().swap(f.at); std::vector<int>().swap(f.tri); }
}

// Can he get to this place, or is it the inside of something closed? From there he walks on until he is far enough away, or until
// there is nothing left to walk on.
struct Reach {
    std::unordered_map<long long,char> said;
    static long long Key(double x,double y,double z) { return ((long long)std::floor(x*4.)+40000)*100000LL*1000LL+((long long)std::floor(y*4.)+40000)*1000LL+(long long)std::floor((z+60.)*1.); }
    bool Open(const Game& g,double x,double y,double floor)
    {
        double sx=0.,sy=0.; bool found=false;
        for(double r:{0.,.3,.5,.7}) { for(int k=0;k<(r>0.?12:1) && !found;k++) { const double a=k*.5236,qx=x+r*std::cos(a),qy=y+r*std::sin(a); const double f=g.Floor(qx,qy,floor); if(std::abs(f-floor)<.5 && !g.Obstructed(qx,qy,f+.02,.28)) { sx=qx; sy=qy; found=true; } } if(found) break; }
        if(!found) return false;
        sx=std::floor(sx*4.)/4.+.125; sy=std::floor(sy*4.)/4.+.125;
        struct Spot { double x,y,z; };
        std::vector<Spot> todo{{sx,sy,g.Floor(sx,sy,floor)}}; std::vector<long long> been{Key(sx,sy,todo[0].z)};
        std::unordered_set<long long> seen(been.begin(),been.end());
        if(const auto was=said.find(been[0]);was!=said.end()) return was->second;
        bool out=false;
        for(size_t i=0;i<todo.size() && !out && todo.size()<4000;i++) {
            const Spot s=todo[i];
            if(std::hypot(s.x-sx,s.y-sy)>14.) { out=true; break; }
            for(int k=0;k<4;k++) {
                const double qx=s.x+(k==0?.25:k==1?-.25:0.),qy=s.y+(k==2?.25:k==3?-.25:0.),f=g.Floor(qx,qy,s.z);
                if(f>s.z+.56 || f<s.z-3. || f<-1.) continue;
                const long long key=Key(qx,qy,f);
                if(!seen.insert(key).second) continue;
                if(const auto was=said.find(key);was!=said.end()) { if(was->second) out=true; else continue; }
                if(g.Obstructed(qx,qy,f+.02,.27)) continue;
                been.push_back(key); todo.push_back({qx,qy,f});
            }
        }
        if(said.size()>1500000) said.clear();              // what it remembers is only there to be quick; of the whole land it became gigabytes
        for(long long key:been) said[key]=out;
        return out;
    }
};
// What the builder does at the end (IslandSolid.cpp), on this dump. SOLID_PLAN=file writes the walls it gave as lines for Tests/World.txt.
std::vector<std::array<int,2>> Began;                      // the first piece of each thing that came to the builder, and which thing
std::function<void(Game&,Firm&)> Before;             // the same, with everything put down and nothing asked yet (Tests/Muren.cpp)
std::function<void(Game&,const Firm&,const std::vector<const std::string*>&,size_t)> After;      // for whoever wants to look at them with their names: the walls from this number on
void Harden(Game& g,const double* box)
{
    const auto start=std::chrono::steady_clock::now();
    const size_t had=g.walls.size();
    g.Settle();                                            // as in the game: the rides stand where they stand before these walls come
    RoadNetwork roads; roads.Build();
    Firm firm(g);
    const Atlas atlas; const Lanes lanes(atlas,roads);
    firm.keep=[&](const Block& b) { return lanes.Touches(b); };
    std::map<std::string,int> names; std::vector<const std::string*> name; std::vector<std::array<int,Firm::Whys+1>> by;
    for(const Thing& t:things) {
        const Mesh& m=meshes[size_t(t.mesh)];
        if(m.soft || Has(m.name,"SM_Build") || Has(m.name,"SM_Kerst") || (t.sort!='i' && (t.sort!='s' || std::getenv("SOLID_PLUG"))) || (std::getenv("SOLID_NOLAND") && Has(m.path,"/Land/")) || Yields(m.path,m.skin) || t.hi.x<box[0] || t.lo.x>box[2] || t.hi.y<box[1] || t.lo.y>box[3]) continue;
        const V mid=(t.lo+t.hi)*.5; bool weak=false; int wall=-1;
        g.crash.Posts(mid.x,mid.y,.3,[&](int,const Frail& f) { if(std::abs(mid.x-f.x)<f.halfX+.25 && std::abs(mid.y-f.y)<f.halfY+.25 && t.lo.z>f.z-.6 && t.hi.z<f.z+f.high+.3) { weak=true; if(f.kind!=Brittle::Tree && f.kind!=Brittle::Oak) wall=f.wall; } });
        if(weak && wall<0 && GiantTree(m.name)) weak=false;
        if(weak && wall<0) continue;
        Firm::Drawn d; d.x=t.at.x; d.y=t.at.y; d.z=t.at.z; d.size[0]=t.scale.x; d.size[1]=t.scale.y; d.size[2]=t.scale.z;
        for(int k=0;k<3;k++) { d.ax[k][0]=t.ax[k].x; d.ax[k][1]=t.ax[k].y; d.ax[k][2]=t.ax[k].z; }
        d.cuts=m.name=="Cube"?&CutsOf(Round::Box):m.name=="Cylinder"?&CutsOf(Round::Cylinder):m.name=="Cone"?&CutsOf(Round::Cone):m.name=="Sphere"?&CutsOf(Round::Ball):t.sort=='s'?PlugsOf(m.name,d):CutsOf(m.name);
        if(!d.cuts) continue;
        d.wild=m.name.find("SM_stone_")==0; if(t.sort=='i') { const double hx=std::abs((m.hi.x-m.lo.x)*.5*t.scale.x),hy=std::abs((m.hi.y-m.lo.y)*.5*t.scale.y); d.stays=Stays(m.name,hx,hy,std::abs((m.hi.z-m.lo.z)*.5*t.scale.z)); d.goes=!d.stays && Goes(hx,hy); }
        if(weak) { firm.Weak(wall,d); continue; }
        const auto put=names.emplace(m.name+"/"+m.skin,int(names.size())); if(put.second) { name.push_back(&put.first->first); by.push_back({}); }
        ++by[size_t(put.first->second)][Firm::Whys]; Began.push_back({int(firm.pieces.size()),int(&t-things.data())}); firm.Add(d,put.first->second);
    }
    if(Before) Before(g,firm);
    const auto laid=std::chrono::steady_clock::now();
    const int jobs=std::getenv("SOLID_JOBS")?std::atoi(std::getenv("SOLID_JOBS")):3;
    firm.Settle([&](int n,const std::function<void(int)>& one) { std::atomic<int> next{0}; std::vector<std::thread> crew; for(int i=0;i<jobs;i++) crew.emplace_back([&] { for(int k;(k=next++)<n;) one(k); }); for(std::thread& c:crew) c.join(); });
    for(const Firm::Piece& p:firm.pieces) ++by[size_t(p.tag)][p.why];
    static const char* Why[]={"added","flat","known","out of reach","floor or step","on a road","on the rails","somebody stands there","a room of its owner"};
    std::printf("firm: %d things of %zu pieces, put down in %.2f s, asked in %.1f s:",firm.things,firm.pieces.size(),std::chrono::duration<double>(laid-start).count(),std::chrono::duration<double>(std::chrono::steady_clock::now()-laid).count());
    for(int k=0;k<Firm::Whys;k++) std::printf(" %s %d,",Why[k],firm.count[k]);
    std::printf(" %d parts of one that shut something, %d taken off a stair, %d walls of loose things made larger, %d rails as thick as their posts\n",firm.halves,firm.unbarred,firm.grown,firm.flush);
    std::vector<std::pair<int,size_t>> v; for(size_t i=0;i<by.size();i++) if(by[i][Firm::Added]) v.push_back({by[i][Firm::Added],i});
    std::sort(v.rbegin(),v.rend()); for(size_t i=0;i<std::min<size_t>(v.size(),std::getenv("SOLID_GIVEN")?9999:25);i++) std::printf("   %5d walls  %s of %d\n",v[i].first,name[v[i].second]->c_str(),by[v[i].second][Firm::Whys]);
    for(size_t i=0;i<by.size();i++) for(const int k:{int(Firm::Road),int(Firm::Taken),int(Firm::Hall)}) if(by[i][size_t(k)]) std::printf("   %s, left out: %d %s\n",Why[k],by[i][size_t(k)],name[i]->c_str());
    // SOLID_WHY="x y": what was asked round there, and what came of it.
    if(const char* s=std::getenv("SOLID_WHY")) {
        double x=0.,y=0.,r=2.; const char* at=s; int used=0;
        while(std::sscanf(at,"%lf %lf%n",&x,&y,&used)==2) { at+=used; std::printf("--- %.1f %.1f\n",x,y);
            for(const Firm::Piece& p:firm.pieces) if(p.b.Away(x,y)<r) std::printf("   %-22s %s at %.2f %.2f half %.2f %.2f turn %.2f z %.2f..%.2f land %.2f floor %.2f\n",Why[p.why],name[size_t(p.tag)]->c_str(),p.b.x,p.b.y,p.b.halfX,p.b.halfY,p.b.turn.angle,p.b.low,p.b.top,Terrain(p.b.x,p.b.y),g.Floor(p.b.x,p.b.y,p.b.top-.3)); }
    }
    if(After) After(g,firm,name,had);
    if(const char* out=std::getenv("SOLID_PLAN")) if(FILE* w=std::fopen(out,"wb")) {
        for(size_t i=had;i<g.walls.size();i++) { const Block& b=g.walls[i]; std::fprintf(w,"W %.3f %.3f %.3f %.3f %.3f %.3f 0",b.x,b.y,b.halfX,b.halfY,b.top,std::max(b.low,-99.)); std::fprintf(w," %.5f %d\n",b.turn.angle,b.stays?2:b.goes?3:1); }
        // And the trees that only fall over, which the plan did not have.
        for(const Frail& f:g.crash.frails) if(f.core>0.) std::fprintf(w,"F %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f -1 %.3f %.3f %.3f\n",int(f.kind),f.x,f.y,f.z,f.high,f.wide,f.halfX,f.halfY,f.core,f.coreX,f.coreY);
        std::fclose(w);
    }
    // SOLID_WORLD=file: the whole of Tests/World.txt again, with these walls: for CHILD_WORLD, Tests/Reach.cpp and the rest.
    if(const char* out=std::getenv("SOLID_WORLD")) if(FILE* w=std::fopen(out,"wb")) {
        for(size_t i=size_t(planned);i<g.walls.size();i++) { const Block& b=g.walls[i]; std::fprintf(w,"W %.3f %.3f %.3f %.3f %.3f %.3f %d",b.x,b.y,b.halfX,b.halfY,b.top,std::max(b.low,-99.),int(b.deck)); if(b.firm || b.turn.angle!=0.) std::fprintf(w," %.5f",b.turn.angle); std::fputs(b.firm?b.stays?" 2\n":b.goes?" 3\n":" 1\n":"\n",w); }
        for(const Frail& f:g.crash.frails) { std::fprintf(w,"F %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d",int(f.kind),f.x,f.y,f.z,f.high,f.wide,f.halfX,f.halfY,f.wall<0?-1:f.wall-planned); if(f.core>0.) std::fprintf(w," %.3f %.3f %.3f",f.core,f.coreX,f.coreY); std::fputs("\n",w); }
        std::ifstream in(std::getenv("SOLID_WALLS")?std::getenv("SOLID_WALLS"):"Tests/World.txt"); std::string l;
        while(std::getline(in,l)) if(!l.empty() && l[0]!='W' && l[0]!='F') std::fprintf(w,"%s\n",l.c_str());
        std::fclose(w);
    }
    g.crash.Walls(g.walls);
}
struct Level { double floor; char said=0; };                // said: 1 solid, 2 closed off, 3 open
struct Gap { int thing; double x,y,z,floor; bool water; };
}

int main(int argc,char** argv)
{
    if(argc<2) { std::puts("SOLID no dump, nothing checked"); return 0; }
    auto game=std::make_unique<Game>(); Game& g=*game;
    if(!Load(argv[1],g)) { std::puts("SOLID no dump, nothing checked"); return 0; }
    const int lines=argc>2?std::atoi(argv[2]):60;
    double box[4]={-1e9,-1e9,1e9,1e9}; if(const char* a=std::getenv("SOLID_AREA")) std::sscanf(a,"%lf %lf %lf %lf",box,box+1,box+2,box+3);
    const char* only=std::getenv("SOLID_ONLY"); const char* part=std::getenv("SOLID_PART"); const bool every=std::getenv("SOLID_ALL")!=nullptr;
    // Tests/World.txt has no trees without a wall: they come out of the dump, as Breakable() makes them.
    if(std::getenv("SOLID_WALLS")) for(const Thing& th:things) {
        const Mesh& m=meshes[size_t(th.mesh)]; double x=0.,y=0.; double r=TrunkOf(m.name,x,y); if(th.sort!='i') continue;
        const bool giant=GiantTree(m.name); if(giant) { const Cut& in=CutsOf(m.name)->front(); x=in.x; y=in.y; r=.05/th.scale.x; }      // as Breakable() does
        if(r<=0.) continue;
        int post=-1; g.crash.Posts(th.at.x,th.at.y,.5,[&](int i,const Frail& f) { if((f.kind==Brittle::Tree || f.kind==Brittle::Oak) && std::hypot(f.x-th.at.x,f.y-th.at.y)<.4) post=i; });
        const V c=th.at+th.ax[0]*(x*th.scale.x)+th.ax[1]*(y*th.scale.y);
        if(post>=0) { g.crash.Core(post,r*th.scale.x,c.x-th.at.x,c.y-th.at.y); continue; }
        // One without a post stands on a cliff or in an avenue: that one is a wall (IslandSolids.inl).
        if(CutsOf(m.name)) continue;
        const int id=g.crash.AddFrail(th.hi.z-th.lo.z>12.?Brittle::Oak:Brittle::Tree,th.at.x,th.at.y,th.lo.z,th.hi.z-th.lo.z,.55);
        g.crash.Core(id,r*th.scale.x,c.x-th.at.x,c.y-th.at.y);
    }
    g.crash.Walls(g.walls);                                // built once, before the others look things up in it
    std::printf("%zu meshes, %zu shapes, %zu things, %zu walls, %zu stairs\n",meshes.size(),forms.size(),things.size(),g.walls.size(),g.stairs.size());
    const auto start=std::chrono::steady_clock::now();
    const auto gone=[&] { return std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count(); };
    if(std::getenv("SOLID_FIRM")) Harden(g,box);
    std::fflush(stdout);
    std::vector<Gap> gaps; std::mutex gate; std::atomic<size_t> next{0}; std::atomic<long> looked{0},closed{0};
    // Of a model that stands there hundreds of times a good handful, spread over the island: that tells as much. SOLID_MOST=0: all.
    std::vector<char> picked(things.size(),1);
    if(const int most=std::getenv("SOLID_MOST")?std::atoi(std::getenv("SOLID_MOST")):60; most>0) {
        std::map<std::string,std::vector<size_t>> same;
        for(size_t k=0;k<things.size();k++) { const Thing& t=things[k]; const Mesh& m=meshes[size_t(t.mesh)]; if(!m.soft && t.hi.x>=box[0] && t.lo.x<=box[2] && t.hi.y>=box[1] && t.lo.y<=box[3]) same[m.name+"/"+m.skin].push_back(k); }
        for(const auto& e:same) if(e.second.size()>size_t(most)) { for(size_t k:e.second) picked[k]=0; for(int i=0;i<most;i++) picked[e.second[size_t(i)*e.second.size()/size_t(most)]]=1; }
    }
    const auto work=[&] {
        Reach reach; std::vector<Gap> own; std::unordered_set<long long> seen; std::unordered_map<long long,std::vector<Level>> levels; long n=0,shut=0;
        for(size_t i;(i=next.fetch_add(16))<things.size();) for(size_t k=i;k<std::min(i+16,things.size());k++) {
            const Thing& t=things[k]; const Mesh& m=meshes[size_t(t.mesh)];
            if((m.soft && !every) || !picked[k]) continue;
            if(only && !Has(m.name,only) && !Has(m.skin,only)) continue;
            if(const char* sort=std::getenv("SOLID_SORT");sort && t.sort!=*sort) continue;
            if(t.hi.x<box[0] || t.lo.x>box[2] || t.hi.y<box[1] || t.lo.y>box[3] || t.hi.z<-1. || t.lo.z>400. || t.hi.x-t.lo.x>2500.) continue;
            const bool land=Has(m.path,"/Land/");
            if(part && land!=(std::strcmp(part,"land")==0)) continue;
            // Trees and rocks in columns of half a metre, and of a tree only what hangs within reach.
            const double grid=land?2.:4.,over=land && Has(m.name,"tree")?t.at.z+3.:1e9;
            const Form& f=forms[size_t(m.form)];
            seen.clear(); levels.clear();
            const auto see=[&](double x,double y,double z) {
                const long long key=(((long long)std::floor(x*grid)+40000)*100000LL+((long long)std::floor(y*grid)+40000))*10000LL+(long long)std::floor((z+60.)*4.);
                if(z>over || !seen.insert(key).second) return;
                ++n;
                // All the floors of this column from the top of the thing down, each asked for once.
                auto& level=levels[key/10000LL];
                if(level.empty()) level.push_back({g.Floor(x,y,t.hi.z)});
                size_t at=0;
                while(level[at].floor>z+.3) {
                    if(at+1==level.size()) { const double under=g.Floor(x,y,level[at].floor-.62); if(under>=level[at].floor-1e-6) break; level.push_back({under}); }
                    ++at;
                }
                double floor=level[at].floor;
                const bool water=floor<-.6 && z<1.8;
                if(water) floor=0.;
                const double high=z-floor;
                if(high<(water?.25:.4) || high>1.5) return;
                char& said=level[at].said;
                if(!said) said=g.Obstructed(x,y,floor+.02,.14) || g.crash.Post(Pose{x+50.,y,floor},x,y,floor+.02,.14)?1:!water && !reach.Open(g,x,y,floor)?2:3;
                shut+=said==2;
                if(said<3) return;
                // In the side of a mountain nobody stands (Firm::Wild).
                if(land && floor>12. && Has(m.name,"SM_stone_") && std::abs(floor-Terrain(x,y))<.2 && std::hypot(Terrain(x+.8,y)-floor,Terrain(x,y+.8)-floor)>.8*1.1) return;
                own.push_back({int(k),x,y,z,floor,water});
            };
            const auto place=[&](const V& p) { const V s{p.x*t.scale.x,p.y*t.scale.y,p.z*t.scale.z}; return t.at+t.ax[0]*s.x+t.ax[1]*s.y+t.ax[2]*s.z; };
            if(!f.cloud.empty()) { for(const V& p:f.cloud) { const V w=place(p); if(w.z>-.2) see(w.x,w.y,w.z); } continue; }
            for(size_t q=0;q+2<f.tri.size();q+=3) {
                const V a=place(f.at[size_t(f.tri[q])]),b=place(f.at[size_t(f.tri[q+1])]),c=place(f.at[size_t(f.tri[q+2])]);
                const double z0=std::min({a.z,b.z,c.z}),z1=std::max({a.z,b.z,c.z});
                if(z1<-.2) continue;
                const V cross=Cross(b-a,c-a); const double size=Len(cross); if(size<1e-9) continue;
                // Upright: cut level by level. Lying: point by point.
                if(std::abs(cross.z)/size<.8) {
                    const V e[3][2]={{a,b},{b,c},{c,a}};
                    for(double z=std::floor(z1/.2)*.2;z>=z0;z-=.2) {
                        // Far above whatever he can stand on there is nothing to bump into.
                        V p[3]; int many=0;
                        for(const auto& s:e) if((s[0].z<=z)!=(s[1].z<=z) && many<3) p[many++]=s[0]+(s[1]-s[0])*((z-s[0].z)/(s[1].z-s[0].z));
                        if(many<2) continue;
                        const double l=std::hypot(p[1].x-p[0].x,p[1].y-p[0].y); const int bits=std::max(1,int(l/.15));
                        for(int j=0;j<=bits;j++) { const V w=p[0]+(p[1]-p[0])*(double(j)/bits); see(w.x,w.y,z); }
                    }
                } else {
                    const double l=std::max(Len(b-a),Len(c-a)); const int bits=std::clamp(int(l/.2),1,400);
                    for(int u=0;u<=bits;u++) for(int v=0;v<=bits-u;v++) { const V w=a+(b-a)*(double(u)/bits)+(c-a)*(double(v)/bits); see(w.x,w.y,w.z); }
                }
            }
        }
        looked+=n; closed+=shut;
        const std::lock_guard<std::mutex> hold(gate); gaps.insert(gaps.end(),own.begin(),own.end());
    };
    std::vector<std::thread> crew; const int jobs=std::getenv("SOLID_JOBS")?std::atoi(std::getenv("SOLID_JOBS")):3;
    { std::atomic<size_t> k{0}; for(int i=0;i<jobs;i++) crew.emplace_back([&] { for(size_t n;(n=k++)<forms.size();) Shape(forms[n]); }); for(std::thread& c:crew) c.join(); crew.clear(); }
    const double thinned=gone();
    for(int i=0;i<jobs;i++) crew.emplace_back(work);
    for(std::thread& t:crew) t.join();
    std::printf("%.1f s to thin the shapes, %.1f s to look\n",thinned,gone()-thinned);
    // SOLID_OUT=file: every column, to sort them in another way.
    if(const char* out=std::getenv("SOLID_OUT")) if(FILE* w=std::fopen(out,"wb")) {
        for(const Gap& p:gaps) { const Thing& t=things[size_t(p.thing)]; const Mesh& m=meshes[size_t(t.mesh)]; const V d{p.x-t.at.x,p.y-t.at.y,p.z-t.at.z}; const auto own=[&](int k,double size) { return (d.x*t.ax[k].x+d.y*t.ax[k].y+d.z*t.ax[k].z)/size; };
            std::fprintf(w,"%s %s %c %d %.2f %.2f %.2f %.2f %d %.2f %.2f %.2f %.2f %.2f %.2f %.2f\n",m.path.c_str(),m.skin.c_str(),t.sort,p.thing,p.x,p.y,p.z,p.floor,p.water,t.hi.x-t.lo.x,t.hi.y-t.lo.y,t.hi.z-t.lo.z,own(0,t.scale.x),own(1,t.scale.y),own(2,t.scale.z),Terrain(p.x,p.y)); }
        std::fclose(w);
    }
    // SOLID_PLUG=Source/Eiland/IslandPlugs.inl: the large models that stand there once and never move (the ship, his house, the launch
    // centre, the fair) are too much for a few boxes: of those exactly the places that turned out open, as boxes in the metres of the model.
    if(const char* out=std::getenv("SOLID_PLUG")) if(FILE* w=std::fopen(out,"wb")) {
        std::fputs("// Made by Tests/Solid.cpp (SOLID_PLUG) out of the world itself: what is drawn there and was not solid. x, y, half x, half y, low, high, turn. First all the boxes, one line a model; then whose they are.\n#ifndef CUT_NAMES\n",w); std::string whose;
        std::map<int,std::map<std::array<int,3>,std::array<double,2>>> open; int boxes=0;
        for(const Gap& p:gaps) {
            const Thing& t=things[size_t(p.thing)]; const Mesh& m=meshes[size_t(t.mesh)];
            if(t.sort!='s') continue;
            bool his=false; for(const char* f:{"/Ship/","/House/","/Space/","/Park/","/Rail/","/Plek/","/Dino/","/Dorp/","/Werf/","/Stad/","/Tocht/","/Spel/","/Gevel/","/Bruggen/","/Brug/"}) his|=Has(m.path,f);
            if(!his) continue;
            bool moves=false; for(const char* s:{"Lift","Door","WheelRim","Carousel","Water","Horse","Cabin","Chair","Train","Curtain","Hatch","Flag","Gangway","Vlag","Banier","PlekDoelNet","PlekLDeur","PlekLRadar","PlekLProp","PlekXPlaneet","PlekPRoer","PlekPPapegaai","PlekKDraakKop","PlekKRook","PlekPDeksel","PlekLedRij","SchipZeil","PlekKKlep","PlekKWater","PlekPKist",
                // Tracks he slides, rides or drives through himself, ropes, land that is drawn as one piece, and what its maker wants open.
                "DorpSlee","DorpRails","DorpGrond","DorpKabel","DorpRenwagen","DorpZonnespoor","DorpVuur","DorpAs","DorpBok","DorpRailbok","DorpSchedel","DorpTong","DorpHooischuur","DorpRotsberg","DorpTeamhuis","DorpDuiktoren","DorpPier","DorpSterrenwacht","DorpSchans","DorpAanloop","DorpWieken","DorpEmmer","DorpZomerwagen","DorpKoepel","DorpKlapdeur","TochtHalPijp","TochtHalRing","TochtHalEiland","PoortBoven","PoortOnder",
                "Deur","Schuif","Borstel","Trekker","Kotter","Loopplank","Zitje","StadWip","SwingCrown","TorenSlang","Kraan","WerfSchip","BrugSchuif","RailPlatform","RailLuchtPerron","RailPortal","RailKoffer","RailHoedendoos","TochtSpoor","TochtGang","TochtKlim","TochtKei","TochtTak","SpelBall","SpelPin","SpelLane","SpelHay","SpelCow","SpelSheep","SpelHat","SpelDisc","BallPit","WerfLanceerCirkels","WerfAarde","WerfBak","WerfBoor","RailHalte3","RailHalte11","RailLuchtRand","RailLuchtTrap","BruggenVlot","BruggenWadJuk","BruggenDek"}) moves|=Has(m.name,s);
            // Bruggen and gevel, by what they asked: he floats, drives, climbs or slides through these, or they move.
            if(m.name.compare(0,10,"SM_Bruggen")==0) for(const char* w:{"Riv","Poort","Ring","Hal","Toren","Galerij","Klap","Schildpad","Delta","WadHut","WadPlein","Duikplank","KwalGroot","Steiger","Tribune","Zandkasteel","elescoop","Dolfijn","Krab","Zeester","Papegaai","Kop","ReusArm","Mijnkar","KarSpoor","Slagboom","Vlag"}) moves|=Has(m.name,w);
            if(m.name.compare(0,8,"SM_Gevel")==0) for(const char* w:{"HofTafel","HofWalvis","HofLaars","HofOctopus","HofOlifant","HofGiraf","HofDoolhof","Wad","Paal","Rorbu","Zuil","Boom","kooi","deur"}) moves|=Has(m.name,w);
            if(moves) continue;
            const auto put=open[p.thing].emplace(std::array<int,3>{int(std::floor(p.x*4.)),int(std::floor(p.y*4.)),int(std::lround(p.floor*4.))},std::array<double,2>{p.z,p.z}).first;
            put->second[0]=std::min(put->second[0],p.z); put->second[1]=std::max(put->second[1],p.z);
        }
        for(auto& e:open) {
            const Thing& t=things[size_t(e.first)]; const Mesh& m=meshes[size_t(t.mesh)]; auto& cells=e.second;
            const int before=boxes;
            while(!cells.empty()) {
                const auto first=*cells.begin(); const auto [i,j,f]=first.first; const double top=first.second[1]; double low=first.second[0],high=top;
                const auto same=[&](int a,int b) { const auto at=cells.find({a,b,f}); return at!=cells.end() && std::abs(at->second[1]-top)<.42; };
                int x1=i,y1=j;
                for(bool more=true;more && y1-j<200;) { more=same(i,y1+1); y1+=more; }
                for(bool more=true;more && x1-i<200;) { for(int b=j;b<=y1 && more;b++) more=same(x1+1,b); x1+=more; }
                for(int a=i;a<=x1;a++) for(int b=j;b<=y1;b++) { const auto at=cells.find({a,b,f}); low=std::min(low,at->second[0]); high=std::max(high,at->second[1]); cells.erase(at); }
                // A crumb by itself is the edge of something, not a thing.
                if((x1-i+1)*(y1-j+1)<2) continue;
                // SOLID_OPEN=file: walls that would shut a doorway or a stair (Tests/Reach.cpp, REACH_SHUT). They stay out.
                static const std::vector<std::array<double,6>> leave=[] { std::vector<std::array<double,6>> all; if(const char* name=std::getenv("SOLID_OPEN")) if(FILE* from=std::fopen(name,"rb")) { char line[200]; std::array<double,6> a; while(std::fgets(line,sizeof line,from)) if(std::sscanf(line,"%lf %lf %lf %lf %lf %lf",&a[0],&a[1],&a[2],&a[3],&a[4],&a[5])==6) all.push_back(a); std::fclose(from); } return all; }();
                { const double mx=(i+x1+1)*.125,my=(j+y1+1)*.125; bool shuts=false; for(const auto& a:leave) shuts|=std::abs(a[0]-mx)<.02 && std::abs(a[1]-my)<.02 && std::abs(a[4]-high)<.3; if(shuts) continue; }
                // What he can step onto is no wall.
                if(high<f*.25+.6) continue;
                const V at{(i+x1+1)*.125,(j+y1+1)*.125,0.},d=at-t.at; const double flat=std::max(1e-6,std::hypot(t.ax[0].x,t.ax[0].y)),c=t.ax[0].x/flat,s=t.ax[0].y/flat;
                std::fprintf(w,"{%.2ff,%.2ff,%.3ff,%.3ff,%.2ff,%.2ff,%.4ff},",(d.x*c+d.y*s)/t.scale.x,(d.y*c-d.x*s)/t.scale.y,((x1-i+1)*.125-.05)/t.scale.x,((y1-j+1)*.125-.05)/t.scale.y,(std::min(low-.2,f*.25+.1)-t.at.z)/t.scale.z,(high+.06-t.at.z)/t.scale.z,-std::atan2(s,c)); ++boxes;
            }
            if(boxes>before) { std::fputs("\n",w); whose+="{\""+m.name+(t.ax[2].z<.995?"~":"")+"\","+std::to_string(boxes-before)+"},\n"; }
        }
        std::fprintf(w,"#else\n%s#endif\n",whose.c_str());
        std::fclose(w); std::printf("%d boxes for %zu large models\n",boxes,open.size());
    }
    // One column counts once, however high it is and however many things are in it.
    struct Group { std::set<long long> columns; std::map<std::pair<int,int>,std::pair<int,Gap>> places; };
    std::map<std::string,Group> groups; std::set<long long> all,wet;
    for(const Gap& p:gaps) {
        const Mesh& m=meshes[size_t(things[size_t(p.thing)].mesh)];
        const long long key=((long long)std::floor(p.x*4.)+40000)*100000LL+((long long)std::floor(p.y*4.)+40000);
        Group& e=groups[std::string(p.water?"(water) ":"")+m.name+"/"+m.skin];
        (p.water?wet:all).insert(key);
        if(!e.columns.insert(key).second) continue;
        auto& at=e.places[{int(std::floor(p.x/40.)),int(std::floor(p.y/40.))}];
        if(!at.first++) at.second=p;
    }
    std::vector<std::pair<size_t,std::string>> order;
    for(const auto& e:groups) order.push_back({e.second.columns.size(),e.first});
    std::sort(order.rbegin(),order.rend());
    std::printf("%ld places looked at, %ld in closed rooms; drawn between knee and head but open: %zu columns on land, %zu on the water, %zu sorts\n",looked.load(),closed.load(),all.size(),wet.size(),order.size());
    int shown=0;
    for(const auto& o:order) {
        if(shown++>=lines) break;
        const Group& e=groups[o.second];
        std::vector<std::pair<int,Gap>> best; for(const auto& p:e.places) best.push_back(p.second);
        std::sort(best.begin(),best.end(),[](const auto& a,const auto& b) { return a.first>b.first; });
        std::printf("%6zu  %-44s %3zu places ",o.first,o.second.c_str(),best.size());
        for(size_t i=0;i<std::min<size_t>(3,best.size());i++) std::printf("  [%d] %.1f %.1f %.1f (floor %.1f)",best[i].first,best[i].second.x,best[i].second.y,best[i].second.z,best[i].second.floor);
        std::puts("");
    }
    // The guard. A place is a square of forty metres; what is soft, moves, or is so low that he steps over it does not count.
    // More open columns than this (a column is 25 x 25 cm) of one place is something he visibly goes through.
    constexpr int Made=48,Rock=160;                       // three square metres of what people built, ten of rocks with their slanting feet
    const auto passes=[](const std::string& name,const std::string& skin) {
        for(const char* s:{"SM_Kerst","SM_Treasure","SM_Coin","SM_corn","SM_tulips","Lift","Door","WheelRim","Carousel","SM_ShipBoats","SM_Bus","SM_StadBorstel","SM_Build","SM_StadWip","SM_StadSchommel","SM_ParkFlume","SM_ParkCave","SM_StadHoek/"}) if(Has(name+"/",s)) return true;
        return Yields("/"+name,skin);
    };
    // A roof is a place he only comes with a helicopter: an eighth of what the street counts. A stand, a battlement or an upper floor with a stair to it is no roof.
    const auto roof=[&](const Gap& p) {
        if(p.floor<Terrain(p.x,p.y)+4. || std::abs(Surface(p.x,p.y)-p.floor)<1.) return false;
        for(const Stair& e:g.stairs) if(std::abs(std::max(e.z0,e.z1)-p.floor)<3. && std::hypot((e.x0+e.x1)*.5-p.x,(e.y0+e.y1)*.5-p.y)<80.) return false;
        return true;
    };
    struct Spot { std::set<long long> made,rock,high; std::map<std::string,int> who; Gap at; };
    std::map<std::pair<int,int>,Spot> spots; std::map<std::pair<long long,int>,double> tops;
    const auto column=[](const Gap& p) { return ((long long)std::floor(p.x*4.)+40000)*100000LL+((long long)std::floor(p.y*4.)+40000); };
    for(const Gap& p:gaps) { double& z=tops[{column(p),p.thing}]; z=std::max(z,p.z-p.floor); }
    for(const Gap& p:gaps) {
        const Mesh& m=meshes[size_t(things[size_t(p.thing)].mesh)];
        if(p.water || passes(m.name,m.skin) || tops[{column(p),p.thing}]<.62) continue;
        Spot& e=spots[{int(std::floor(p.x/40.)),int(std::floor(p.y/40.))}]; const bool rock=Has(m.name,"stone") || Has(m.name,"rock");
        const bool high=!rock && roof(p);
        if((rock?e.rock:high?e.high:e.made).insert(column(p)).second && e.who[(high?"(roof) ":"")+m.name+"/"+m.skin]++==0 && !rock && (!high || e.made.empty())) e.at=p;
    }
    std::vector<std::pair<int,const Spot*>> bad; long made=0,rock=0,high=0;
    for(const auto& e:spots) { const int a=int(e.second.made.size()+e.second.high.size()/8),b=int(e.second.rock.size()); made+=long(e.second.made.size()); high+=long(e.second.high.size()); rock+=b; if(a>Made || b>Rock) bad.push_back({std::max(a>Made?a:0,b>Rock?b/3:0),&e.second}); if(e.second.made.empty() && e.second.high.empty()) for(const Gap& p:gaps) if(e.second.rock.count(column(p))) { const_cast<Spot&>(e.second).at=p; break; } }
    std::sort(bad.begin(),bad.end(),[](const auto& a,const auto& b) { return a.first>b.first; });
    std::printf("\nguard: %ld columns of what people made, %ld on roofs (an eighth each) and %ld of rock in %zu places; %zu places over the limit (%d and %d in 40 x 40 m)\n",made,high,rock,spots.size(),bad.size(),Made,Rock);
    for(const auto& b:bad) {
        std::printf("  WRONG near %.0f %.0f %.1f: %zu made, %zu on roofs, %zu rock:",b.second->at.x,b.second->at.y,b.second->at.floor,b.second->made.size(),b.second->high.size(),b.second->rock.size());
        std::vector<std::pair<int,std::string>> who; for(const auto& w:b.second->who) who.push_back({w.second,w.first}); std::sort(who.rbegin(),who.rend());
        for(size_t k=0;k<std::min<size_t>(3,who.size());k++) std::printf(" %s %d",who[k].second.c_str(),who[k].first);
        std::puts("");
    }
    std::puts(bad.empty()?"SOLID PASS":"SOLID: WRONG");
    return bad.empty()?0:1;
}
