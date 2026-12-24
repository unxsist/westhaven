// Surfaces of different things that lie in one plane, over the whole world. Reads a dump of the game (-IslandDump: World.txt, World.bin, Mesh.bin).
//   wereld <folder of the dump> [least square metres of a triangle, .4] [millimetres between them at most, 3]      -> per pair of models and their skins (the same skin twice does no harm): in how many places, how many square metres, where the worst one is
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
struct V { double x=0,y=0,z=0; V operator+(V o) const { return {x+o.x,y+o.y,z+o.z}; } V operator-(V o) const { return {x-o.x,y-o.y,z-o.z}; } V operator*(double k) const { return {x*k,y*k,z*k}; } };
double dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; } V cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
struct P2 { double x,y; }; double cr(P2 a,P2 b) { return a.x*b.y-a.y*b.x; }
struct Mesh { std::vector<std::array<float,3>> p; std::vector<uint32_t> t; };
struct Tri { V p[3]; int who,what; };      // the thing (instance) and the model
double shared(const P2* A,const P2* B)
{
    std::vector<P2> s{A[0],A[1],A[2]},n; const double turn=cr({B[1].x-B[0].x,B[1].y-B[0].y},{B[2].x-B[0].x,B[2].y-B[0].y})>0?1:-1;
    for(int e=0;e<3 && s.size()>2;e++) { P2 f=B[e],a{(B[(e+1)%3].x-f.x)*turn,(B[(e+1)%3].y-f.y)*turn}; n.clear();
        for(size_t i=0;i<s.size();i++) { P2 x=s[i],y=s[(i+1)%s.size()]; double sx=cr(a,{x.x-f.x,x.y-f.y}),sy=cr(a,{y.x-f.x,y.y-f.y}); if(sx>=0) n.push_back(x); if((sx>=0)!=(sy>=0)) { double k=sx/(sx-sy); n.push_back({x.x+(y.x-x.x)*k,x.y+(y.y-x.y)*k}); } } s.swap(n); }
    double w=0; for(size_t i=1;i+1<s.size();i++) w+=cr({s[i].x-s[0].x,s[i].y-s[0].y},{s[i+1].x-s[0].x,s[i+1].y-s[0].y}); return std::fabs(w)*.5;
}
int main(int c,char** v)
{
    const std::string d=std::string(v[1])+"/"; const double least=c>2?atof(v[2]):.4, most=c>3?atof(v[3])*.001:.003;
    std::map<std::string,Mesh> shapes;
    { std::ifstream f(d+"Mesh.bin",std::ios::binary); char name[160]; int32_t n,m; while(f.read(name,160) && f.read((char*)&n,4) && f.read((char*)&m,4)) { Mesh& s=shapes[name]; s.p.resize(size_t(n)); s.t.resize(size_t(m)); f.read((char*)s.p.data(),n*12LL); f.read((char*)s.t.data(),m*4LL); } }
    std::vector<std::string> names; std::map<std::string,int> index; const auto id=[&](const std::string& s) { auto i=index.find(s); if(i!=index.end()) return i->second; names.push_back(s); return index[s]=int(names.size())-1; };
    std::vector<Tri> all; int who=0; const double twice=least*2;
    const auto add=[&](V a,V b,V e,int w,int k) { V n=cross(b-a,e-a); double l=std::sqrt(dot(n,n)); if(l<twice || n.z>.7*l || std::hypot(a.x,a.y)<20) return; Tri t; t.p[0]=a; t.p[1]=b; t.p[2]=e; t.who=w; t.what=k; all.push_back(t); };      // n points inwards here: nz>0 looks down; what waits in the middle of the world is not to be seen
    struct M { const Mesh* s; int what; bool seen; std::vector<uint32_t> big; }; std::unordered_map<unsigned,M> parts;
    { std::ifstream f(d+"World.txt"); std::string l; long inst=0;
      while(std::getline(f,l)) {
        if(l[0]=='m') { char mesh[300],skin[300]; unsigned i; int vis,sh; if(sscanf(l.c_str(),"m %u %299s %299s %d %d",&i,mesh,skin,&vis,&sh)<5) continue; auto s=shapes.find(mesh); std::string sk=skin; const bool glass=sk.find("lass")!=std::string::npos || sk.find("Shadow")!=std::string::npos; parts[i]={s==shapes.end()?nullptr:&s->second,id(std::string(mesh).substr(std::string(mesh).rfind('/')+1)+"|"+sk.substr(sk.rfind('/')+1)),vis && !glass,{}}; }
        else if((l[0]=='i' || l[0]=='s' || l[0]=='c') && l[1]==' ') { unsigned i; int k; double p[3],q[4],s[3]; if(sscanf(l.c_str()+2,"%u %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",&i,&k,p,p+1,p+2,q,q+1,q+2,q+3,s,s+1,s+2)<12) continue; auto m=parts.find(i); if(m==parts.end() || !m->second.s || !m->second.seen) continue; inst++; who++;
            const Mesh& g=*m->second.s; const double most=std::max({std::fabs(s[0]),std::fabs(s[1]),std::fabs(s[2])}); if(most<1e-3) continue; const bool flip=s[0]*s[1]*s[2]<0;
            const auto at=[&](uint32_t u) { V a{g.p[u][0]*s[0],g.p[u][1]*s[1],g.p[u][2]*s[2]}; V z{q[0],q[1],q[2]}; V t=cross(z,a)*2; return a+t*q[3]+cross(z,t)+V{p[0],p[1],p[2]}; };
            for(size_t t=0;t+2<g.t.size();t+=3) { const auto&A=g.p[g.t[t]],&B=g.p[g.t[t+1]],&C=g.p[g.t[t+2]]; double ux=B[0]-A[0],uy=B[1]-A[1],uz=B[2]-A[2],wx=C[0]-A[0],wy=C[1]-A[1],wz=C[2]-A[2],nx=uy*wz-uz*wy,ny=uz*wx-ux*wz,nz=ux*wy-uy*wx; if((nx*nx+ny*ny+nz*nz)*most*most*most*most<twice*twice) continue;
                V a=at(g.t[t]),b=at(g.t[t+1]),e=at(g.t[t+2]); if(flip) std::swap(b,e); add(a,b,e,who,m->second.what); } }
      } printf("%ld things\n",inst); }
    { std::ifstream f(d+"World.bin",std::ios::binary); char name[32]; int32_t n,m; while(f.read(name,32) && f.read((char*)&n,4) && f.read((char*)&m,4)) { std::vector<std::array<float,3>> p; p.resize(size_t(n)); std::vector<int32_t> t; t.resize(size_t(m)); f.read((char*)p.data(),n*12LL); f.read((char*)t.data(),m*4LL); std::string s="ground:"+std::string(name); if(s.find("ater")!=std::string::npos || s.find("Sea")!=std::string::npos) continue; who++; const int w=id(s); const auto at=[&](int i) { return V{p[size_t(i)][0],p[size_t(i)][1],p[size_t(i)][2]}; }; for(size_t i=0;i+2<t.size();i+=3) add(at(t[i]),at(t[i+1]),at(t[i+2]),who,w); } }
    printf("%zu triangles\n",all.size());
    // Cells: which way it looks, how far that plane is, and a square of six metres in it.
    struct E { uint64_t key; uint32_t t; }; std::vector<E> cells; cells.reserve(all.size()*3);
    std::vector<std::array<P2,3>> flat(all.size()); std::vector<double> dist(all.size()); std::vector<uint8_t> odd(all.size());
    const auto mix=[](uint64_t h,int64_t x) { h^=uint64_t(x)+0x9e3779b97f4a7c15ULL+(h<<6)+(h>>2); return h*0xff51afd7ed558ccdULL; };
    for(uint32_t i=0;i<all.size();i++) { const Tri& t=all[i]; V n=cross(t.p[1]-t.p[0],t.p[2]-t.p[0]); n=n*(1/std::sqrt(dot(n,n)));
        const int a=int(std::lround(n.x*200)),b=int(std::lround(n.y*200)),e=int(std::lround(n.z*200)); V m{a/200.,b/200.,e/200.}; m=m*(1/std::sqrt(dot(m,m)));      // one direction for the whole cell, measured from the middle of the triangle
        const V u=std::fabs(m.z)<.9?V{m.y,-m.x,0}*(1/std::hypot(m.x,m.y)):V{0,m.z,-m.y}*(1/std::hypot(m.y,m.z)), r=cross(m,u);
        P2 lo{1e9,1e9},hi{-1e9,-1e9}; for(int k=0;k<3;k++) { flat[i][size_t(k)]={dot(t.p[k],u),dot(t.p[k],r)}; lo.x=std::min(lo.x,flat[i][size_t(k)].x); lo.y=std::min(lo.y,flat[i][size_t(k)].y); hi.x=std::max(hi.x,flat[i][size_t(k)].x); hi.y=std::max(hi.y,flat[i][size_t(k)].y); }
        dist[i]=dot(t.p[0]+t.p[1]+t.p[2],m)/3; const uint64_t way=mix(mix(mix(7,a),b),e); const int64_t f=int64_t(std::floor(dist[i]/.01));
        const int x0=int(std::floor(lo.x/6)),x1=int(std::floor(hi.x/6)),y0=int(std::floor(lo.y/6)),y1=int(std::floor(hi.y/6)); if((x1-x0+1.)*(y1-y0+1.)>4000) continue;
        for(int x=x0;x<=x1;x++) for(int y=y0;y<=y1;y++) for(int z=0;z<2;z++) cells.push_back({mix(mix(mix(way,f+z),x),y),i}); }
    std::sort(cells.begin(),cells.end(),[](const E& a,const E& b) { return a.key!=b.key?a.key<b.key:a.t<b.t; });
    struct Sum { double area=0,worst=0; V at; double gap=0; int n=0; }; std::map<std::pair<int,int>,Sum> sums; std::vector<uint64_t> done;
    for(size_t i=0;i<cells.size();) { size_t j=i; while(j<cells.size() && cells[j].key==cells[i].key) j++; if(j-i<3000) for(size_t a=i;a<j;a++) for(size_t b=a+1;b<j;b++) { uint32_t s=cells[a].t,t=cells[b].t; if(s==t || all[s].who==all[t].who || std::fabs(dist[s]-dist[t])>most) continue;  const double w=shared(flat[s].data(),flat[t].data()); if(w<.08) continue;
            const uint64_t both=(uint64_t(std::min(s,t))<<32)|std::max(s,t); done.push_back(both); }
        i=j; }
    std::sort(done.begin(),done.end()); done.erase(std::unique(done.begin(),done.end()),done.end());
    for(uint64_t b:done) { const uint32_t s=uint32_t(b>>32),t=uint32_t(b); const double w=shared(flat[s].data(),flat[t].data()); Sum& q=sums[{std::min(all[s].what,all[t].what),std::max(all[s].what,all[t].what)}]; q.area+=w; q.n++; if(w>q.worst) { q.worst=w; q.at=(all[s].p[0]+all[s].p[1]+all[s].p[2])*(1/3.); q.gap=std::fabs(dist[s]-dist[t]); } }
    std::vector<std::pair<std::pair<int,int>,Sum>> row(sums.begin(),sums.end()); std::sort(row.begin(),row.end(),[](const auto& a,const auto& b) { return a.second.area>b.second.area; });
    double total=0; for(const auto& r:row) total+=r.second.area; printf("%zu pairs of models, %.0f m2 in one plane\n",row.size(),total);
    for(size_t i=0;i<row.size() && i<400;i++) printf("%9.1f m2 %6d x  %s + %s   worst %.1f m2, %.1f mm, at %.1f %.1f %.1f\n",row[i].second.area,row[i].second.n,names[size_t(row[i].first.first)].c_str(),names[size_t(row[i].first.second)].c_str(),row[i].second.worst,row[i].second.gap*1000,row[i].second.at.x,row[i].second.at.y,row[i].second.at.z);
}
