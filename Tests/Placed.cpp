// The whole placed world, checked without a picture. The game writes it down with -IslandTest -IslandDump
// (Source/Eiland/IslandDump.cpp): Placed <folder with World.txt, World.bin and Cover.bin> [which check] [lines]
#include "IslandSim.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
using namespace island;
namespace
{
struct V { double x=0,y=0,z=0; };
V operator+(V a,V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
V operator-(V a,V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
V operator*(V a,double s) { return {a.x*s,a.y*s,a.z*s}; }
double Dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V Cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double Len(V a) { return std::sqrt(Dot(a,a)); }
struct Mesh { std::string name,full,skin; bool seen=true,shadow=true; V lo,hi; };
struct Blunt { int mesh; double x,y,z,was,drawn; };   // a size that the engine rounds off by more than 8 mm
std::vector<Blunt> blunt;
struct Thing { int mesh; char sort; int nth; V at; V ax[3]; V scale; V mid,half; V lo,hi; };   // an oriented box: middle, three axes, half sizes; and its upright bounds
std::vector<Mesh> meshes; std::vector<Thing> things;
struct Wall { double x,y,hx,hy,top,low; bool deck; double turn=0.,c=1.,s=0.; double Wide() const { return std::abs(c)*hx+std::abs(s)*hy; } double Deep() const { return std::abs(s)*hx+std::abs(c)*hy; } };
std::vector<Wall> walls;
struct Tri { V a,b,c; };
struct Ground {
    double cell=12.; std::unordered_map<long long,std::vector<int>> grid; std::vector<Tri> tris;
    static long long Key(int i,int j) { return (long long)i*1000003LL+j; }
    void Add(const Tri& t) {
        const int n=int(tris.size()); tris.push_back(t);
        const double x0=std::min({t.a.x,t.b.x,t.c.x}),x1=std::max({t.a.x,t.b.x,t.c.x}),y0=std::min({t.a.y,t.b.y,t.c.y}),y1=std::max({t.a.y,t.b.y,t.c.y});
        if(x1-x0>400.) return;
        for(int i=int(std::floor(x0/cell));i<=int(std::floor(x1/cell));i++) for(int j=int(std::floor(y0/cell));j<=int(std::floor(y1/cell));j++) grid[Key(i,j)].push_back(n);
    }
    double At(double x,double y) const {
        double best=-1.e6; const auto f=grid.find(Key(int(std::floor(x/cell)),int(std::floor(y/cell)))); if(f==grid.end()) return best;
        for(int n:f->second) { const Tri& t=tris[n];
            const double d=(t.b.y-t.c.y)*(t.a.x-t.c.x)+(t.c.x-t.b.x)*(t.a.y-t.c.y); if(std::abs(d)<1.e-9) continue;
            const double u=((t.b.y-t.c.y)*(x-t.c.x)+(t.c.x-t.b.x)*(y-t.c.y))/d, v=((t.c.y-t.a.y)*(x-t.c.x)+(t.a.x-t.c.x)*(y-t.c.y))/d;
            if(u<-1.e-6 || v<-1.e-6 || u+v>1.+1.e-6) continue;
            best=std::max(best,u*t.a.z+v*t.b.z+(1.-u-v)*t.c.z); }
        return best;
    }
} meadow, asphalt;
std::vector<unsigned char> cover; constexpr int CW=4500, CH=3700;
int Covered(double x,double y) { const int i=int(x/2.+CW/2),j=int(y/2.+CH/2); return i<0||j<0||i>=CW||j>=CH||cover.empty()?0:cover[size_t(j)*CW+i]; }
bool Has(const std::string& a,const char* b) { return a.find(b)!=std::string::npos; }
bool Load(const std::string& dir)
{
    FILE* f=fopen((dir+"/World.txt").c_str(),"rb"); if(!f) return false;
    static char line[4096]; std::unordered_map<unsigned,int> id;
    while(fgets(line,sizeof line,f)) {
        if(line[0]=='m') { unsigned n; char a[600],b[600]; int s,c; Mesh m;
            if(sscanf(line,"m %u %599s %599s %d %d %lf %lf %lf %lf %lf %lf",&n,a,b,&s,&c,&m.lo.x,&m.lo.y,&m.lo.z,&m.hi.x,&m.hi.y,&m.hi.z)!=11) continue;
            m.full=a; m.name=m.full.substr(m.full.rfind('/')+1); m.skin=b; m.seen=s; m.shadow=c; id[n]=int(meshes.size()); meshes.push_back(m);
        } else if(strchr("isc",line[0]) && line[1]==' ') { unsigned n; int k; double x,y,z,qx,qy,qz,qw,sx,sy,sz; char c;
            if(sscanf(line,"%c %u %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",&c,&n,&k,&x,&y,&z,&qx,&qy,&qz,&qw,&sx,&sy,&sz)!=13) continue;
            // The engine keeps the sizes of an instance with one exponent, 15 bits for the longest: look at what is drawn.
            if(c=='i') { const double step=std::ldexp(1.,int(std::floor(std::log2(std::max({std::abs(sx),std::abs(sy),std::abs(sz),1.e-6}))))+1)/32768., was=sz;
                for(double* s:{&sx,&sy,&sz}) *s=std::round(*s/step)*step;
                if(std::abs(sz-was)*(meshes[id[n]].hi.z-meshes[id[n]].lo.z)>.008) blunt.push_back({id[n],x,y,z,was,sz}); }
            Thing t; t.mesh=id[n]; t.sort=c; t.nth=k; t.at={x,y,z}; t.scale={sx,sy,sz};
            t.ax[0]={1-2*(qy*qy+qz*qz),2*(qx*qy+qz*qw),2*(qx*qz-qy*qw)}; t.ax[1]={2*(qx*qy-qz*qw),1-2*(qx*qx+qz*qz),2*(qy*qz+qx*qw)}; t.ax[2]={2*(qx*qz+qy*qw),2*(qy*qz-qx*qw),1-2*(qx*qx+qy*qy)};
            const Mesh& m=meshes[t.mesh]; const V c0{(m.lo.x+m.hi.x)*.5*sx,(m.lo.y+m.hi.y)*.5*sy,(m.lo.z+m.hi.z)*.5*sz};
            t.half={std::abs((m.hi.x-m.lo.x)*.5*sx),std::abs((m.hi.y-m.lo.y)*.5*sy),std::abs((m.hi.z-m.lo.z)*.5*sz)};
            t.mid=t.at+t.ax[0]*c0.x+t.ax[1]*c0.y+t.ax[2]*c0.z;
            const V e{std::abs(t.ax[0].x)*t.half.x+std::abs(t.ax[1].x)*t.half.y+std::abs(t.ax[2].x)*t.half.z,std::abs(t.ax[0].y)*t.half.x+std::abs(t.ax[1].y)*t.half.y+std::abs(t.ax[2].y)*t.half.z,std::abs(t.ax[0].z)*t.half.x+std::abs(t.ax[1].z)*t.half.y+std::abs(t.ax[2].z)*t.half.z};
            t.lo=t.mid-e; t.hi=t.mid+e; things.push_back(t);
        } else if(line[0]=='w') { Wall w; int d; if(sscanf(line,"w %lf %lf %lf %lf %lf %lf %d %lf",&w.x,&w.y,&w.hx,&w.hy,&w.top,&w.low,&d,&w.turn)>=7) { w.deck=d; w.c=std::cos(w.turn); w.s=std::sin(w.turn); walls.push_back(w); } }
    }
    fclose(f);
    if((f=fopen((dir+"/World.bin").c_str(),"rb"))) {
        char name[32]; int n,k;
        while(fread(name,32,1,f)==1 && fread(&n,4,1,f)==1 && fread(&k,4,1,f)==1) {
            std::vector<float> p(size_t(n)*3); std::vector<int> q(k); if(fread(p.data(),12,n,f)!=size_t(n) || fread(q.data(),4,k,f)!=size_t(k)) break;
            Ground* g=strstr(name,"Meadow")?&meadow:strstr(name,"Avenue")||strstr(name,"Tarmac")||strstr(name,"Track")?&asphalt:nullptr;
            static std::map<std::string,int> seen; if(!seen[name]++) printf("section %s\n",name);
            if(g) for(int i=0;i+2<k;i+=3) { const auto P=[&](int j) { return V{p[size_t(q[i+j])*3],p[size_t(q[i+j])*3+1],p[size_t(q[i+j])*3+2]}; }; g->Add({P(0),P(1),P(2)}); }
        }
        fclose(f);
    }
    if((f=fopen((dir+"/Cover.bin").c_str(),"rb"))) { cover.resize(size_t(CW)*CH); if(fread(cover.data(),1,cover.size(),f)!=cover.size()) cover.clear(); fclose(f); }
    return true;
}
bool Plant(const Mesh& m) { return Has(m.full,"/nature/") || Has(m.name,"Coconut") || Has(m.name,"Frond"); }
bool Rocky(const Mesh& m) { return Has(m.name,"rock") || Has(m.name,"Rock") || Has(m.name,"Boulder"); }
bool Cube(const Mesh& m) { return m.name=="Cube"; }
bool RoadSkin(const Mesh& m) { return m.skin=="M_Avenue" || m.skin=="M_Tarmac"; }
bool FloorSkin(const Mesh& m) { return RoadSkin(m) || m.skin=="M_Paving" || m.skin=="M_Cobble" || m.skin=="M_Path" || m.skin=="M_Slab" || m.skin=="M_Soil" || m.skin=="M_Gravel"; }
bool Building(const Mesh& m) { return (Has(m.full,"/building/") || Has(m.full,"/airport/")) && !Has(m.name,"_boom") && !Has(m.name,"trolley"); }
bool Within(const Thing& t,V p,double more=0.) { const V d=p-t.mid; return std::abs(Dot(d,t.ax[0]))<=t.half.x+more && std::abs(Dot(d,t.ax[1]))<=t.half.y+more && std::abs(Dot(d,t.ax[2]))<=t.half.z+more; }
bool Hit(const Thing& a,const Thing& b,double more)   // do two turned boxes touch?
{
    for(const V* p:{&a.lo}) (void)p;
    if(a.lo.x>b.hi.x+more || b.lo.x>a.hi.x+more || a.lo.y>b.hi.y+more || b.lo.y>a.hi.y+more || a.lo.z>b.hi.z+more || b.lo.z>a.hi.z+more) return false;
    const V d=b.mid-a.mid; const double ha[3]={a.half.x,a.half.y,a.half.z},hb[3]={b.half.x,b.half.y,b.half.z};
    const auto Apart=[&](V n) { const double l=Len(n); if(l<1.e-6) return false; n=n*(1./l); double r=more; for(int i=0;i<3;i++) r+=std::abs(Dot(n,a.ax[i]))*ha[i]+std::abs(Dot(n,b.ax[i]))*hb[i]; return std::abs(Dot(d,n))>r; };
    for(int i=0;i<3;i++) if(Apart(a.ax[i]) || Apart(b.ax[i])) return false;
    for(int i=0;i<3;i++) for(int j=0;j<3;j++) if(Apart(Cross(a.ax[i],b.ax[j]))) return false;
    return true;
}
struct Grid {
    double cell; std::unordered_map<long long,std::vector<int>> g;
    explicit Grid(double c) : cell(c) {}
    void Add(int n,const V& lo,const V& hi) { for(int i=int(std::floor(lo.x/cell));i<=int(std::floor(hi.x/cell));i++) for(int j=int(std::floor(lo.y/cell));j<=int(std::floor(hi.y/cell));j++) g[Ground::Key(i,j)].push_back(n); }
    const std::vector<int>& At(double x,double y) const { static const std::vector<int> none; const auto f=g.find(Ground::Key(int(std::floor(x/cell)),int(std::floor(y/cell)))); return f==g.end()?none:f->second; }
};
int most=40;
struct Tally { std::map<std::string,std::pair<int,std::vector<std::string>>> all; int n=0;
    void Add(const std::string& key,const char* f,...) __attribute__((format(printf,3,4))) { char b[500]; va_list a; va_start(a,f); vsnprintf(b,sizeof b,f,a); va_end(a); auto& e=all[key]; e.first++; n++; if(int(e.second.size())<most) e.second.push_back(b); }
    void Print(const char* title) const { printf("=== %s: %d\n",title,n); std::vector<std::pair<int,std::string>> o; for(const auto& e:all) o.push_back({-e.second.first,e.first}); std::sort(o.begin(),o.end());
        for(const auto& e:o) { printf("%5d %s\n",-e.first,e.second.c_str()); for(const auto& s:all.at(e.second).second) printf("        %s\n",s.c_str()); } } };
std::string Name(const Thing& t) { const Mesh& m=meshes[t.mesh]; return m.name+"/"+m.skin; }
}

int main(int argc,char** argv)
{
    if(argc<2 || !Load(argv[1])) { printf("PLACED no dump, nothing checked\n"); return 0; }
    const std::string what=argc>2?argv[2]:"all"; if(argc>3) most=atoi(argv[3]);
    printf("%zu kinds, %zu things, %zu walls, %zu ground\n",meshes.size(),things.size(),walls.size(),meadow.tris.size());
    const auto Do=[&](const char* s) { return what=="all" || what==s; };
    // Moving things (parts of rides, trains, people) are somebody else's. Only what stands still counts.
    std::vector<char> still(things.size(),1);
    for(size_t i=0;i<things.size();i++) { const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(t.sort=='c' || !m.seen || t.hi.z<-48. || t.hi.z>2000. || t.half.x<1.e-3) still[i]=0;
        if(Has(m.full,"/Folk/") || Has(m.full,"/Cast/") || Has(m.full,"/Mods/")) still[i]=0; }
    if(what=="kinds") { std::map<std::string,int> k; for(const Thing& t:things) k[meshes[t.mesh].full]++; for(auto& e:k) printf("%6d %s\n",e.second,e.first.c_str()); }
    Grid grid(8.); for(size_t i=0;i<things.size();i++) if(still[i] && !Plant(meshes[things[i].mesh])) { if(things[i].hi.x-things[i].lo.x>3000.) continue; grid.Add(int(i),things[i].lo,things[i].hi); }

    if(Do("float")) {   // ---- What touches the ground, and what touches that, and so on. The rest hangs in the air.
        std::vector<char> held(things.size()); std::vector<int> queue;
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const double w=std::min(30.,t.hi.x-t.lo.x),d=std::min(30.,t.hi.y-t.lo.y); bool on=false;
            for(double a:{0.,.5,1.}) for(double b:{0.,.5,1.}) { const double x=t.mid.x+(a-.5)*w,y=t.mid.y+(b-.5)*d; const double g=std::max(meadow.At(x,y),asphalt.At(x,y)); if(t.lo.z<g+.12 || t.lo.z<.1) on=true; }
            if(on) { held[i]=1; if(!Plant(meshes[t.mesh])) queue.push_back(int(i)); } }
        while(!queue.empty()) { const int i=queue.back(); queue.pop_back(); const Thing& t=things[i]; std::set<int> near;
            for(int a=int(std::floor((t.lo.x-.1)/8.));a<=int(std::floor((t.hi.x+.1)/8.));a++) for(int b=int(std::floor((t.lo.y-.1)/8.));b<=int(std::floor((t.hi.y+.1)/8.));b++) { const auto f=grid.g.find(Ground::Key(a,b)); if(f!=grid.g.end()) for(int n:f->second) if(!held[n]) near.insert(n); }
            for(int n:near) if(Hit(t,things[n],.06)) { held[n]=1; queue.push_back(n); } }
        Tally list; for(size_t i=0;i<things.size();i++) if(still[i] && !held[i]) { const Thing& t=things[i]; list.Add(Name(t),"%.1f %.1f %.2f  ground %.2f  under %.2f",t.mid.x,t.mid.y,t.mid.z,meadow.At(t.mid.x,t.mid.y),t.lo.z); }
        list.Print("touches nothing");
    }
    if(Do("base")) {    // ---- The foot of everything that is put down by its foot: more than 15 cm above or below what is drawn there.
        Tally list;
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(!(Has(m.full,"/Generated/") || Has(m.full,"/Scenery/") || Has(m.full,"/Rail/") || Has(m.full,"/Space/")) || std::abs(m.lo.z)>.6 || Rocky(m)) continue;
            const double foot=t.at.z; double floor=std::max(meadow.At(t.at.x,t.at.y),asphalt.At(t.at.x,t.at.y)); std::string on="ground";
            for(int n:grid.At(t.at.x,t.at.y)) { const Thing& b=things[n]; if(size_t(n)==i || b.ax[2].z<.7 || !(Cube(meshes[b.mesh]) || meshes[b.mesh].name=="Cylinder")) continue;
                const double top=b.mid.z+b.half.z*b.ax[2].z-(b.ax[2].x*(t.at.x-b.mid.x)+b.ax[2].y*(t.at.y-b.mid.y))/b.ax[2].z; if(!Within(b,{t.at.x,t.at.y,top-.001},.02)) continue;
                if(top>floor && top<foot+.6) { floor=top; on=Name(b); } }
            const bool plant=Plant(m); const double gap=foot-floor; const double low=plant?-.75:-.15;
            if(gap>.15 || gap<low) list.Add((plant?std::string(Has(m.name,"tree")?"tree":"bush or grass"):m.name)+(gap>0?" above ":" below ")+(on=="ground"?"ground":"floor"),"%.1f %.1f foot %.2f floor %.2f gap %.2f on %s",t.at.x,t.at.y,foot,floor,gap,on.c_str()); }
        list.Print("foot not on the ground");
    }
    if(Do("plants")) {  // ---- Plants in a road, on a floor, on the rails or in a building.
        Tally list;
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(!Plant(m) || Has(m.name,"_foliage") || Has(m.name,"_blossom")) continue;
            const double top=t.hi.z; 
            const double a=asphalt.At(t.at.x,t.at.y); if(a>-100. && a>t.at.z-.5 && a<top) { list.Add("drive "+std::string(Has(m.name,"tree")?"tree":"bush or grass"),"%.1f %.1f %.2f",t.at.x,t.at.y,t.at.z); continue; }
            for(int n:grid.At(t.at.x,t.at.y)) { const Thing& b=things[n]; const Mesh& w=meshes[b.mesh]; if(b.half.x*b.half.y<.6 || !(FloorSkin(w) || Cube(w) || Building(w) || Has(w.name,"Rail"))) continue;
                if(b.lo.z>top-.1 || b.hi.z<t.at.z) continue;
                if(!Within(b,{t.at.x,t.at.y,std::min(std::max(t.at.z+.1,b.lo.z+.001),b.hi.z-.001)},-.05)) continue;
                if(b.hi.z<t.at.z+.1 && t.at.z>b.hi.z-.12) continue;
                list.Add(std::string(Has(m.name,"tree") || Has(m.name,"Coconut")?"tree":Rocky(m)?"rock":"bush or grass")+" in "+Name(b),"%.1f %.1f %.2f (thing %.2f to %.2f)",t.at.x,t.at.y,t.at.z,b.lo.z,b.hi.z); break; } }
        list.Print("plants where none can grow");
    }
    if(Do("lawn")) {    // ---- The grass that travels with him keeps off everything marked. Are all floors marked?
        Tally list; if(cover.empty()) printf("no cover\n"); else
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(!(Cube(m) || m.name=="Cylinder") || t.ax[2].z<.9 || t.half.x*t.half.y<.25) continue;
            int bare=0,all=0; V at; for(double x=-t.half.x+.5*std::min(1.,t.half.x);x<t.half.x;x+=1.) for(double y=-t.half.y+.5*std::min(1.,t.half.y);y<t.half.y;y+=1.) { const V p=t.mid+t.ax[0]*x+t.ax[1]*y+t.ax[2]*t.half.z; const double g=Terrain(p.x,p.y); if(p.z<g+.0 || p.z>g+1.2 || g<2. || p.z-2.*t.half.z>g+.6) continue; all++; if(!(Covered(p.x,p.y)&2)) { bare++; at=p; } }
            if(bare>1) list.Add(Name(t),"%.1f %.1f %.2f: %d of %d m2",at.x,at.y,at.z,bare,all); }
        list.Print("floors through which grass grows");
    }
    if(Do("plane")) {   // ---- Two faces in one plane, looking the same way, in different colours, and not hidden: they flicker.
        struct Face { int thing; V n,u,v,c; double hu,hv,off; bool round; };
        std::vector<Face> faces; std::unordered_map<long long,std::vector<int>> cells;
        for(size_t i=0;i<things.size();i++) { const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(!m.seen || t.hi.z<-48. || t.hi.z>2000. || t.hi.x-t.lo.x>3000.) continue; const bool cyl=m.name=="Cylinder"; if(!Cube(m) && !cyl) continue; const double h[3]={t.half.x,t.half.y,t.half.z};
            for(int k=0;k<3;k++) for(int s=-1;s<=1;s+=2) { if(cyl && k<2) continue; Face f; f.thing=int(i); f.n=t.ax[k]*double(s); f.u=t.ax[(k+1)%3]; f.v=t.ax[(k+2)%3]; f.hu=h[(k+1)%3]; f.hv=h[(k+2)%3]; if(f.hu*f.hv<.0012) continue; f.c=t.mid+f.n*h[k]; f.off=Dot(f.n,f.c); f.round=cyl; if(f.n.z<-.7 && f.c.z<meadow.At(f.c.x,f.c.y)+1.) continue; faces.push_back(f); } }
        Tally list; const double cell=6.;
        const auto Ext=[&](const Face& f) { return V{std::abs(f.u.x)*f.hu+std::abs(f.v.x)*f.hv,std::abs(f.u.y)*f.hu+std::abs(f.v.y)*f.hv,0.}; };
        for(size_t i=0;i<faces.size();i++) { const V e=Ext(faces[i]); for(int a=int(std::floor((faces[i].c.x-e.x)/cell));a<=int(std::floor((faces[i].c.x+e.x)/cell));a++) for(int b=int(std::floor((faces[i].c.y-e.y)/cell));b<=int(std::floor((faces[i].c.y+e.y)/cell));b++) cells[Ground::Key(a,b)].push_back(int(i)); }
        std::set<std::pair<int,int>> done;
        for(auto& cellOf:cells) { auto& c=cellOf.second; for(size_t i=0;i<c.size();i++) for(size_t j=i+1;j<c.size();j++) { const Face &p=faces[c[i]],&q=faces[c[j]]; if(p.thing==q.thing) continue;
            if(Dot(p.n,q.n)<.99999) continue;
            if(std::abs(Dot(p.n,q.c-p.c))>.0003) continue;
            const Mesh &a=meshes[things[p.thing].mesh],&b=meshes[things[q.thing].mesh]; if(a.skin==b.skin) continue;
            if(!done.insert({std::min(c[i],c[j]),std::max(c[i],c[j])}).second) continue;
            // The part both of them cover, by a raster over the smaller one.
            const Face &s=p.hu*p.hv<q.hu*q.hv?p:q,&l=&s==&p?q:p; const int N=12; int hit=0; V at; 
            for(int x=0;x<N;x++) for(int y=0;y<N;y++) { const double su=((x+.5)/N*2-1)*s.hu,sv=((y+.5)/N*2-1)*s.hv; if(s.round && su*su/(s.hu*s.hu)+sv*sv/(s.hv*s.hv)>1.) continue; const V w=s.c+s.u*su+s.v*sv,d=w-l.c; const double lu=Dot(d,l.u),lv=Dot(d,l.v); if(std::abs(lu)>l.hu || std::abs(lv)>l.hv) continue; if(l.round && lu*lu/(l.hu*l.hu)+lv*lv/(l.hv*l.hv)>1.) continue;
                const V o=w+s.n*.012; if(s.n.z>.5 && meadow.At(o.x,o.y)>o.z) continue; bool hid=false; for(int n:grid.At(o.x,o.y)) if(n!=p.thing && n!=q.thing && (Cube(meshes[things[n].mesh])) && Within(things[n],o)) { hid=true; break; } if(hid) continue; hit++; at=w; }
            const double area=4.*s.hu*s.hv*hit/(N*N); if(area<.004) continue;
            list.Add(Name(things[p.thing])+" | "+Name(things[q.thing]),"%.2f %.2f %.2f  normal %.2f %.2f %.2f  %.3f m2 apart %.4f",at.x,at.y,at.z,p.n.x,p.n.y,p.n.z,area,Dot(p.n,q.c-p.c)); } }
        list.Print("two colours in one plane");
    }
    if(Do("road")) {    // ---- Grass that sticks up through a road or a floor, and roads that hang in the air beside it.
        Tally over,hang; double worst=0.; long points=0,bad=0;
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(!Cube(m) || t.sort!='i' || t.ax[2].z<.8 || std::min(t.half.x,t.half.y)<.7) continue;
            const V top=t.mid+t.ax[2]*t.half.z; const double land=Terrain(top.x,top.y); if(top.z<land-.4 || top.z>land+1.) continue;
            const bool way=FloorSkin(m) && (RoadSkin(m) || m.skin=="M_Soil" || m.skin=="M_Cobble"); double up=0.,down=0.; V at; V low; int n=0,hit=0;
            for(double x=-t.half.x+.05;x<=t.half.x-.04;x+=std::min(1.3,2*t.half.x-.1)) { const V c=top+t.ax[0]*x; if(meadow.At(c.x,c.y)>c.z+1.5) continue;
                for(double y=-t.half.y+.05;y<=t.half.y-.04;y+=std::min(1.3,2*t.half.y-.1)) { const V p=c+t.ax[1]*y; const double g=meadow.At(p.x,p.y)-p.z; n++; hit+=g>0.; if(g>up) { up=g; at=p; }
                    if(way && meadow.At(p.x,p.y)>.2 && -g-2*t.half.z>down) { down=-g-2*t.half.z; low=p; } } }
            points+=n; bad+=hit; worst=std::max(worst,up);
            if(up>0.) over.Add(m.skin,"%.1f %.1f %.2f  %.2f m up, %d of %d points",at.x,at.y,at.z,up,hit,n);
            if(down>.1) { bool held=false; for(int k:grid.At(low.x,low.y)) { const Thing& b=things[k]; if(size_t(k)!=i && Cube(meshes[b.mesh]) && b.hi.z>low.z-2*t.half.z-.2 && b.lo.z<low.z-2*t.half.z-down+.1) held=true; } if(!held) hang.Add(m.skin,"%.1f %.1f %.2f  %.2f m of air",low.x,low.y,low.z,down); } }
        over.Print("grass through a floor or road"); printf("      %ld of %ld points, worst %.2f m\n",bad,points,worst); hang.Print("roads that hang beside the land");
    }
    // ---- Walls and what is drawn.
    Grid solid(8.); for(size_t i=0;i<walls.size();i++) solid.Add(int(i),{walls[i].x-walls[i].Wide(),walls[i].y-walls[i].Deep(),0},{walls[i].x+walls[i].Wide(),walls[i].y+walls[i].Deep(),0});
    if(Do("walls")) {
        Tally list; Grid plants(8.); for(size_t i=0;i<things.size();i++) if(things[i].sort!='c' && Plant(meshes[things[i].mesh])) plants.Add(int(i),things[i].lo,things[i].hi);
        for(const Wall& w:walls) { if(w.deck) continue; const double g=std::max(0.,Terrain(w.x,w.y)); const double lo=std::max(w.low,g),hi=std::min(w.top,lo+2.2); if(hi<lo+.25) continue; Thing b; b.mid={w.x,w.y,(lo+hi)*.5}; b.half={w.hx,w.hy,(hi-lo)*.5}; b.ax[0]={w.c,w.s,0}; b.ax[1]={-w.s,w.c,0}; b.ax[2]={0,0,1}; { const V e{w.Wide(),w.Deep(),b.half.z}; b.lo=b.mid-e; b.hi=b.mid+e; } bool seen=false;
            for(const Grid* gr:{&grid,&plants}) for(int i=int(std::floor(b.lo.x/8.));i<=int(std::floor(b.hi.x/8.)) && !seen;i++) for(int j=int(std::floor(b.lo.y/8.));j<=int(std::floor(b.hi.y/8.)) && !seen;j++) { const auto f=gr->g.find(Ground::Key(i,j)); if(f==gr->g.end()) continue; for(int n:f->second) if(things[n].hi.z>lo+.2 && Hit(b,things[n],.05)) { seen=true; break; } }
            if(!seen) { char key[80]; snprintf(key,sizeof key,"%.1f x %.1f",2*w.hx,2*w.hy); list.Add(key,"%.1f %.1f top %.1f low %.1f ground %.1f",w.x,w.y,w.top,w.low,g); } }
        list.Print("invisible walls");
    }
    if(Do("open")) {
        Tally list;
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(Plant(m) && !Rocky(m)) continue; if(t.hi.z-t.lo.z<1. || t.half.x<.25 || t.half.y<.25) continue;
            const double g=std::max(0.,Surface(t.mid.x,t.mid.y)); if(t.lo.z>g+.9 || t.hi.z<g+.9) continue; bool hit=false;
            for(int a=int(std::floor(t.lo.x/8.));a<=int(std::floor(t.hi.x/8.)) && !hit;a++) for(int b=int(std::floor(t.lo.y/8.));b<=int(std::floor(t.hi.y/8.)) && !hit;b++) { const auto f=solid.g.find(Ground::Key(a,b)); if(f==solid.g.end()) continue; for(int n:f->second) { const Wall& w=walls[n]; if(w.deck || w.top<g+.6) continue; if(w.x+w.Wide()>t.lo.x && w.x-w.Wide()<t.hi.x && w.y+w.Deep()>t.lo.y && w.y-w.Deep()<t.hi.y) { hit=true; break; } } }
            if(!hit) list.Add(Name(t),"%.1f %.1f %.2f to %.2f ground %.2f size %.1f %.1f",t.mid.x,t.mid.y,t.lo.z,t.hi.z,g,2*t.half.x,2*t.half.y); }
        list.Print("solid to look at, open to walk through");
    }
    if(Do("lane")) {    // ---- Posts, lamps and buildings inside a road, the racetrack or the rails.
        Tally list;
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if((Plant(m) && !Has(m.name,"_wood") && !Rocky(m))) continue; const double g=Surface(t.mid.x,t.mid.y); if(t.hi.z<g+.35 || t.lo.z>g+1.5 || t.hi.z<.5) continue;
            const bool tree=Plant(m); const V c=tree?t.at:t.mid;
            const double hx=tree?.25:t.half.x,hy=tree?.25:t.half.y; if(t.ax[2].z<.8 && !tree) continue; std::string bad; double deep=0.;
            for(double a:{-1.,-.5,0.,.5,1.}) for(double b:{-1.,-.5,0.,.5,1.}) { const V p=c+t.ax[0]*(a*hx)+t.ax[1]*(b*hy);
                for(int n:grid.At(p.x,p.y)) { const Thing& r=things[n]; if(size_t(n)==i || !Cube(meshes[r.mesh]) || !RoadSkin(meshes[r.mesh]) || std::min(r.half.x,r.half.y)<2.5) continue; const double in=std::min(r.half.x-std::abs(Dot(p-r.mid,r.ax[0])),r.half.y-std::abs(Dot(p-r.mid,r.ax[1]))); if(in>.35 && std::abs(r.mid.z-g)<1.2 && in>deep) { deep=in; bad="road"; } }
                if(asphalt.At(p.x,p.y)>-100. && asphalt.At(p.x,p.y)>g-1.) { deep=std::max(deep,.5); bad="drive"; }
                if(TrackDistance(p.x,p.y)<TrackWidth*.5-.3) { deep=std::max(deep,TrackWidth*.5-TrackDistance(p.x,p.y)); bad="racetrack"; } }
            if(deep>.35) list.Add(bad+" "+Name(t),"%.1f %.1f %.2f to %.2f  %.1f m in",c.x,c.y,t.lo.z,t.hi.z,deep); }
        list.Print("in the way on a road");
    }
    if(Do("rail")) {
        Tally list; const double L=RailLength(); Grid line(8.); std::vector<RailPoint> pts; for(double s=0;s<L;s+=2.) { const RailPoint p=RailAt(s); line.Add(int(pts.size()),{p.x-4,p.y-4,0},{p.x+4,p.y+4,0}); pts.push_back(p); }
        for(size_t i=0;i<things.size();i++) { if(!still[i]) continue; const Thing& t=things[i]; const Mesh& m=meshes[t.mesh]; if(Has(m.full,"/Rail/")) continue; const bool leaf=Has(m.name,"_foliage") || Has(m.name,"_blossom"); if(t.hi.x-t.lo.x>2000.) continue; double best=9.; RailPoint at{};
            for(int a=int(std::floor(t.lo.x/8.));a<=int(std::floor(t.hi.x/8.));a++) for(int b=int(std::floor(t.lo.y/8.));b<=int(std::floor(t.hi.y/8.));b++) { const auto f=line.g.find(Ground::Key(a,b)); if(f==line.g.end()) continue; for(int n:f->second) { const RailPoint& p=pts[n]; Thing car; car.ax[0]={std::cos(p.yaw),std::sin(p.yaw),0}; car.ax[1]={-std::sin(p.yaw),std::cos(p.yaw),0}; car.ax[2]={0,0,1}; car.mid={p.x,p.y,p.z+2.1}; car.half={1.,1.45,1.9}; car.lo=car.mid-V{2,2,1.9}; car.hi=car.mid+V{2,2,1.9};
                Thing o=t; if(leaf) { o.half.x*=.6; o.half.y*=.6; o.half.z*=.8; } if(Hit(car,o,0.)) { best=0.; at=p; } } }
            if(best<1.) list.Add(Name(t),"%.1f %.1f %.2f to %.2f  rail at %.1f %.1f %.1f",t.mid.x,t.mid.y,t.lo.z,t.hi.z,at.x,at.y,at.z); }
        list.Print("in the way of the train");
    }
    if(Do("cut")) {     // ---- Buildings that stand in each other.
        Tally list; std::set<std::pair<int,int>> done; std::vector<int> big; for(size_t i=0;i<things.size();i++) if(still[i] && (Building(meshes[things[i].mesh]) || Has(meshes[things[i].mesh].name,"Hall"))) big.push_back(int(i)); Grid g(40.); for(int n:big) g.Add(n,things[n].lo,things[n].hi);
        for(const auto& c:g.g) for(size_t i=0;i<c.second.size();i++) for(size_t j=i+1;j<c.second.size();j++) { const int a=std::min(c.second[i],c.second[j]),b=std::max(c.second[i],c.second[j]); if(!done.insert({a,b}).second || !Hit(things[a],things[b],-.4)) continue; const Thing &p=things[a],&q=things[b]; if(std::abs(p.at.x-q.at.x)+std::abs(p.at.y-q.at.y)<.01) continue;
            list.Add(meshes[p.mesh].name+" x "+meshes[q.mesh].name,"%.1f %.1f (%.0fx%.0f) and %.1f %.1f (%.0fx%.0f)",p.mid.x,p.mid.y,2*p.half.x,2*p.half.y,q.mid.x,q.mid.y,2*q.half.x,2*q.half.y); }
        list.Print("buildings in each other");
    }
    if(Do("blunt")) {   // ---- Long things whose thickness the engine cannot keep: they lie higher or lower than they were put.
        Tally list; for(const Blunt& b:blunt) list.Add(meshes[b.mesh].name+"/"+meshes[b.mesh].skin,"%.1f %.1f %.2f  thickness %.4f is drawn as %.4f",b.x,b.y,b.z,b.was,b.drawn);
        list.Print("sizes the engine cannot keep");
    }
    return 0;
}
