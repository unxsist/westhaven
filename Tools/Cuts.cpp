// Cuts <folder with World.txt and Mesh.bin> <IslandCuts.inl> <IslandTrunks.inl> [part of a name]: every model as a few upright boxes, as he meets it between
// his knees and the top of his head. Writes Source/Eiland/IslandCuts.inl. Metres of the mesh itself, its own directions.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <unordered_map>
struct V { double x=0,y=0,z=0; };
struct Mesh { std::vector<V> at; std::vector<int> tri; };
struct Cut { double x,y,hx,hy,low,high,turn; };
struct Use { int n=0; std::vector<double> xy,z; };
static bool Has(const std::string& a,const char* b) { return a.find(b)!=std::string::npos; }
struct Cell { int x,y; float low,high; };
struct Rect { double x=0,y=0,hx=0,hy=0,turn=0,area=1e18; };
static Rect Fit(const std::vector<Cell>& c,double s)
{
    Rect best;
    for(int k=0;k<18;k++) {
        const double a=k*3.14159265358979/36.,ca=std::cos(a),sa=std::sin(a);
        double u0=1e18,u1=-1e18,v0=1e18,v1=-1e18;
        for(const Cell& e:c) { const double x=(e.x+.5)*s,y=(e.y+.5)*s,u=x*ca+y*sa,v=y*ca-x*sa; u0=std::min(u0,u); u1=std::max(u1,u); v0=std::min(v0,v); v1=std::max(v1,v); }
        const double hx=(u1-u0+s)*.5,hy=(v1-v0+s)*.5,area=4*hx*hy*(k?1.02:1.);
        if(area<best.area) { const double u=(u0+u1)*.5,v=(v0+v1)*.5; best={u*ca-v*sa,u*sa+v*ca,hx,hy,a,area}; }
    }
    return best;
}
// The emptiest place in it: how far from anything that is drawn. More than a foot and somebody could stand there.
static double Hollow(const std::vector<Cell>& c,const Rect& r,double s)
{
    const int W=std::max(1,int(std::ceil(2*r.hx/s)))+2,H=std::max(1,int(std::ceil(2*r.hy/s)))+2; const double ca=std::cos(r.turn),sa=std::sin(r.turn);
    std::vector<float> d(size_t(W)*H,1e6f);
    for(const Cell& e:c) { const double x=(e.x+.5)*s-r.x,y=(e.y+.5)*s-r.y; const int i=int(std::floor((x*ca+y*sa+r.hx)/s))+1,j=int(std::floor((y*ca-x*sa+r.hy)/s))+1; if(i>=0 && j>=0 && i<W && j<H) d[size_t(j)*W+i]=0.f; }
    const auto low=[&](int i,int j,int a,int b,float w) { if(a>=0 && b>=0 && a<W && b<H) d[size_t(j)*W+i]=std::min(d[size_t(j)*W+i],d[size_t(b)*W+a]+w); };
    for(int j=0;j<H;j++) for(int i=0;i<W;i++) { low(i,j,i-1,j,1.f); low(i,j,i,j-1,1.f); low(i,j,i-1,j-1,1.4f); low(i,j,i+1,j-1,1.4f); }
    float most=0.f;
    for(int j=H-1;j>=0;j--) for(int i=W-1;i>=0;i--) { low(i,j,i+1,j,1.f); low(i,j,i,j+1,1.f); low(i,j,i+1,j+1,1.4f); low(i,j,i-1,j+1,1.4f); if(i>0 && j>0 && i<W-1 && j<H-1) most=std::max(most,d[size_t(j)*W+i]); }
    return most*s;
}
using Bit=std::vector<Cell>;
static bool Good(const Bit& c,const Rect& r,double s,double want)
{
    if(std::max(r.hx,r.hy)<.14) return true;
    const double fill=c.size()*s*s/(4*r.hx*r.hy),empty=Hollow(c,r,s);
    return empty<want && (fill>.55 || empty<want*.5);
}
static void Split(const Bit& c,double s,int depth,double want,std::vector<Bit>& out)
{
    if(c.empty()) return;
    const Rect r=Fit(c,s);
    if(Good(c,r,s,want)) { out.push_back(c); return; }
    if(depth<=0) { if(Hollow(c,r,s)<want*2.) out.push_back(c); return; }        // else nothing but a loose scatter
    // The cut that leaves the least empty floor.
    double least=1e18; int way=0; double where=0.;
    for(int axis=0;axis<2;axis++) {
        const double a=r.turn+axis*1.5707963,ca=std::cos(a),sa=std::sin(a),h=axis?r.hy:r.hx,mid=r.x*ca+r.y*sa;
        if(h<s*1.5) continue;
        for(int k=1;k<12;k++) {
            const double at=mid-h+2*h*k/12.;
            Bit p,q; for(const Cell& e:c) ((e.x+.5)*s*ca+(e.y+.5)*s*sa<at?p:q).push_back(e);
            if(p.empty() || q.empty()) continue;
            const double sum=Fit(p,s).area+Fit(q,s).area;
            if(sum<least) { least=sum; way=axis; where=at; }
        }
    }
    if(least>1e17) { out.push_back(c); return; }
    const double a=r.turn+way*1.5707963,ca=std::cos(a),sa=std::sin(a);
    Bit p,q; for(const Cell& e:c) ((e.x+.5)*s*ca+(e.y+.5)*s*sa<where?p:q).push_back(e);
    Split(p,s,depth-1,want,out); Split(q,s,depth-1,want,out);
}
static void Height(const Bit& c,float& low,float& high) { low=1e9f; high=-1e9f; for(const Cell& e:c) { low=std::min(low,e.low); high=std::max(high,e.high); } }
// A rock has no straight sides: the box as far out as half of it reaches, not up to its furthest corner, or he would bump into air.
// Not where the next piece of the same rock begins: there it goes on, and two sides taken back left a slit in the cliff that a kart fell into.
using Whole=std::unordered_map<long long,int>;
static long long Key(int x,int y) { return (static_cast<long long>(x)<<32)^static_cast<long long>(static_cast<unsigned>(y)); }
static void Trim(const Bit& c,Rect& r,double s,double want,const Whole& whole,int mine)
{
    const double ca=std::cos(r.turn),sa=std::sin(r.turn);
    bool goes[4]={};
    for(int side=0;side<4;side++) {
        const bool wide=side<2; const double h=wide?r.hx:r.hy,other=wide?r.hy:r.hx,sign=side%2?-1.:1.; int on=0,all=0;
        for(double at=-other+s*.5;at<other;at+=s) {
            ++all;
            for(int k=0;k<4;k++) {
                const double a=sign*(h+(k-.5)*s),u=wide?a:at,v=wide?at:a,x=r.x+u*ca-v*sa,y=r.y+u*sa+v*ca; const auto it=whole.find(Key(int(std::floor(x/s)),int(std::floor(y/s))));
                if(it!=whole.end() && it->second!=mine) { ++on; break; }
            }
        }
        goes[side]=on*2>=all;
    }
    for(int side=0;side<4;side++) for(double off=0.;off<want && !goes[side];off+=s) {
        const bool wide=side<2; double &h=wide?r.hx:r.hy; const double other=wide?r.hy:r.hx,sign=side%2?-1.:1.; int n=0;
        if(h<.35) break;
        for(const Cell& e:c) { const double x=(e.x+.5)*s-r.x,y=(e.y+.5)*s-r.y,u=x*ca+y*sa,v=y*ca-x*sa; n+=sign*(wide?u:v)>h-s && sign*(wide?u:v)<=h && std::abs(wide?v:u)<=other; }
        if(n*s>=other) break;                                   // half of its length
        h-=s*.5; const double back=-sign*s*.5; r.x+=wide?back*ca:-back*sa; r.y+=wide?back*sa:back*ca;
    }
}
// Two that are one after all, the closest first; then each as a box, or what is round as two across each other.
static void Join(std::vector<Bit>& all,double s,double foot,double base,double want,std::vector<Cut>& out)
{
    for(bool again=all.size()<90;again;) {
        again=false; double least=1e18; size_t a=0,b=0;
        std::vector<Rect> own; std::vector<std::array<float,2>> h; for(const Bit& c:all) { own.push_back(Fit(c,s)); std::array<float,2> e; Height(c,e[0],e[1]); h.push_back(e); }
        for(size_t i=0;i<all.size();i++) for(size_t j=i+1;j<all.size();j++) {
            if(std::hypot(own[i].x-own[j].x,own[i].y-own[j].y)>std::hypot(own[i].hx,own[i].hy)+std::hypot(own[j].hx,own[j].hy)+.1) continue;
            if(std::abs(std::min(h[i][1],float(foot+1.7))-std::min(h[j][1],float(foot+1.7)))>.3f || std::abs(std::max(h[i][0],float(foot+.4))-std::max(h[j][0],float(foot+.4)))>.35f) continue;
            Bit both=all[i]; both.insert(both.end(),all[j].begin(),all[j].end());
            const Rect r=Fit(both,s); const double more=r.area-own[i].area-own[j].area;
            if(more<least && Good(both,r,s,want)) { least=more; a=i; b=j; }
        }
        if(least<1e17) { all[a].insert(all[a].end(),all[b].begin(),all[b].end()); all[b].swap(all.back()); all.pop_back(); again=true; }
    }
    Whole whole; if(want>.45) for(size_t i=0;i<all.size();i++) for(const Cell& e:all[i]) whole[Key(e.x,e.y)]=int(i);
    for(size_t i=0;i<all.size();i++) {
        const Bit& c=all[i];
        Rect r=Fit(c,s); float low,high; Height(c,low,high);
        if(high<-1e8f) { low=float(foot); high=float(foot+1.7); }          // nothing but what is shut in: as high as he is
        if(want>.45) Trim(c,r,s,want,whole,int(i));
        const double b=low<foot+.36?std::min(foot-.05,base):low,fill=c.size()*s*s/(4*r.hx*r.hy),thin=std::min(r.hx,r.hy),wide=std::max(r.hx,r.hy);
        if(fill<.86 && fill>.7 && wide<thin*1.12 && thin>.3) { out.push_back({r.x,r.y,r.hx*.93,r.hy*.56,b,high,r.turn}); out.push_back({r.x,r.y,r.hx*.56,r.hy*.93,b,high,r.turn}); }
        else out.push_back({r.x,r.y,r.hx,r.hy,b,high,r.turn});
    }
}
// Whatever he goes through: see Yields() in IslandSolid.cpp.
static bool Soft(const std::string& path)
{
    for(const char* s:{"/Folk/","/Cast/","/Mods/","/Life/","/Animals/"}) if(Has(path,s)) return true;
    const std::string n=path.substr(path.rfind('/')+1);
    for(const char* s:{"foliage","blossom","bush","grass","Grass","flower","Flower","tulip","fern","reed","Reed","ivy","leaf","Leaf","leaves","tuft","corn","agave","tumble","heap","Frond","lily","moss","kelp","coral","Coral","weed","Weed","heather","clover",
        "flag","Flag","rope","Rope","Confetti","confetti","Cloud","Smoke","smoke","Steam","Spray","Splash","Foam","Shadow","Decal","Glow","Beam","Spark","Halo","_prop","FlumeWater"}) if(Has(n,s)) return true;
    return false;
}
// Trees that are walls as drawn, as a rock is, and never go down for a car: the giants, the hollow ones, those with roots like boards, and trunks that lie.
static bool Giant(const std::string& n) { for(const char* s:{"tree_reus_a_","tree_reus_b_","tree_reus_c_","tree_baobab_","tree_wurg_","tree_kapok_","tree_eik_oud_","tree_moeras_a_","tree_spruce_f_","tree_woud_dood_","tree_cottonwood_dood_","tree_sakura_val_"}) if(Has(n,s)) return true; return false; }
// Trees with walls and floors of their own, made by whoever planted them (hollow giants, the gate, the temple, the tree house boat, the palm he walks along).
static bool Own(const std::string& n) { for(const char* s:{"tree_reus_hol_","tree_reus_poort_","tree_tempel_","tree_boot_","tree_kokos_e_","tree_liaan_","tree_nesten_","tree_blauweregen_"}) if(Has(n,s)) return true; return false; }
// The trunk of a tree: at half a metre, at 0.8 and at 1.1 the shape that is shut in all round at its foot; as a circle of the same size, the thinnest of the three.
// A clump of stems (wine palm, magnolia, screw pine) is one trunk as wide as the clump.
static bool Trunk(const Mesh& m,const std::string& name,double sx,double sz,double& radius,double& x,double& y)
{
    const bool clump=Has(name,"tree_palm_woud_") || Has(name,"tree_berk_groep_") || Has(name,"tree_wijn_") || Has(name,"tree_magnolia_a_") || Has(name,"tree_pandan_"),cage=Has(name,"tree_mangrove_");
    double best=1e9;
    for(double h:{.5,.8,1.1}) {
        std::vector<std::array<V,2>> cut; std::vector<V> p;
        for(size_t q=0;q+2<m.tri.size();q+=3) {
            V e[2]; int n=0;
            for(size_t k=0;k<3 && n<2;k++) {
                const V &a=m.at[size_t(m.tri[q+k])],&b=m.at[size_t(m.tri[q+(k+1)%3])];
                if((a.z*sz<h)==(b.z*sz<h)) continue;
                const double t=(h/sz-a.z)/(b.z-a.z); e[n++]={(a.x+(b.x-a.x)*t)*sx,(a.y+(b.y-a.y)*t)*sx,0};
            }
            if(n==2) { cut.push_back({e[0],e[1]}); p.push_back(e[0]); p.push_back(e[1]); }
        }
        double r=0.,cx=0.,cy=0.;
        if(clump || cage) {
            // From the middle of what lies near the foot outwards, until there is a gap.
            std::vector<double> d; const double gap=cage?.45:.12;
            for(int pass=0;pass<4 && !cage;pass++) { double ax=0.,ay=0.; int n=0; for(const V& e:p) if(std::hypot(e.x-cx,e.y-cy)<(pass?.7:1.1)) { ax+=e.x; ay+=e.y; ++n; } if(!n) break; cx=ax/n; cy=ay/n; }
            for(const V& e:p) d.push_back(std::hypot(e.x-cx,e.y-cy));
            if(d.size()<6) continue;
            std::sort(d.begin(),d.end()); size_t k=0; while(k+1<d.size() && d[k+1]-d[k]<gap) ++k;
            r=d[size_t(double(k)*(cage?.5:.8))]; if(cage) r=std::min(r,.8*sx);
        } else {
            // Drawn on squares of two centimetres; what cannot be reached from outside belongs to the trunk.
            constexpr double S=.02,Half=2.4; constexpr int N=int(2*Half/S);
            std::vector<uint8_t> at(size_t(N)*N,0);
            for(const auto& c:cut) { const int bits=int(std::hypot(c[1].x-c[0].x,c[1].y-c[0].y)/(S*.4))+1; for(int k=0;k<=bits;k++) { const double t=double(k)/bits; const int i=int((c[0].x+(c[1].x-c[0].x)*t+Half)/S),j=int((c[0].y+(c[1].y-c[0].y)*t+Half)/S); if(i>0 && j>0 && i<N-1 && j<N-1) at[size_t(j)*N+i]=1; } }
            std::vector<int> todo{0}; at[0]=2;
            while(!todo.empty()) { const int k=todo.back(); todo.pop_back(); const int i=k%N,j=k/N; for(const auto& o:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) { const int a=i+o[0],b=j+o[1]; if(a<0 || b<0 || a>=N || b>=N) continue; uint8_t& q=at[size_t(b)*N+a]; if(!q) { q=2; todo.push_back(b*N+a); } } }
            // Leaves and thin twigs hang on it by a thread: only what is five squares thick stays.
            std::vector<uint8_t> thick(at.size(),0); for(int j=2;j<N-2;j++) for(int i=2;i<N-2;i++) { bool all=true; for(int b=-2;b<=2 && all;b++) for(int a=-2;a<=2 && all;a++) all=at[size_t(j+b)*N+i+a]!=2; thick[size_t(j)*N+i]=all; }
            double most=0.;
            for(int k=0;k<N*N;k++) if(thick[size_t(k)]==1) {
                double ax=0.,ay=0.,near=1e9; long n=0; std::vector<int> go{k}; thick[size_t(k)]=3;
                while(!go.empty()) { const int q=go.back(); go.pop_back(); const int i=q%N,j=q/N; const double X=(i+.5)*S-Half,Y=(j+.5)*S-Half; ax+=X; ay+=Y; ++n; near=std::min(near,std::hypot(X,Y)); for(const auto& o:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) { const int v=(j+o[1])*N+i+o[0]; if(thick[size_t(v)]==1) { thick[size_t(v)]=3; go.push_back(v); } } }
                const double wide=std::sqrt(double(n)*S*S/3.14159265)+.04,worth=wide/(.25+near); if(worth>most) { most=worth; r=wide; cx=ax/double(n); cy=ay/double(n); }
            }
            if(r<=0.) continue;      // thinner than ten centimetres there
        }
        if(r<best) { best=r; x=cx/sx; y=cy/sx; radius=r/sx; }
    }
    return best<2.4;
}
// One layer of it: what is drawn between `from` and `to`. `fill`: what is shut in all round is inside it. `up`: what goes on above it belongs to it.
static std::vector<Cut> Layer(const Mesh& m,double sx,double sz,double want,double foot,double from,double to,bool fill,bool up,double base)
{
    // In metres of the world at its usual size; back at the end.
    double z0=1e9,z1=-1e9,x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
    for(const V& p:m.at) { z0=std::min(z0,p.z*sz); z1=std::max(z1,p.z*sz); x0=std::min(x0,p.x*sx); x1=std::max(x1,p.x*sx); y0=std::min(y0,p.y*sx); y1=std::max(y1,p.y*sx); }
    std::vector<Cut> out;
    const double size=std::max(x1-x0,y1-y0),s=size<8.?.05:size<25.?.1:size<80.?.2:.5;
    const int W=int((x1-x0)/s)+5,H=int((y1-y0)/s)+5,ox=int(std::floor(x0/s))-2,oy=int(std::floor(y0/s))-2;
    if(double(W)*H>4e7) return out;
    std::vector<float> low(size_t(W)*H,1e9f),high(size_t(W)*H,-1e9f),top(size_t(W)*H,-1e9f);
    const auto mark=[&](double x,double y,double z) {
        const int i=int(std::floor(x/s))-ox,j=int(std::floor(y/s))-oy; if(i<0 || j<0 || i>=W || j>=H) return;
        const size_t k=size_t(j)*W+i; top[k]=std::max(top[k],float(z));
        if(z>=from && z<=to) { low[k]=std::min(low[k],float(z)); high[k]=std::max(high[k],float(z)); }
    };
    for(size_t q=0;q+2<m.tri.size();q+=3) {
        V v[3]; for(int k=0;k<3;k++) { v[k]=m.at[size_t(m.tri[q+k])]; v[k].x*=sx; v[k].y*=sx; v[k].z*=sz; }
        const double lo=std::min({v[0].z,v[1].z,v[2].z}); if(lo>to+3.) continue;
        // Cut off what lies outside the band, so that a tall wall is sampled finely where it counts.
        std::vector<V> poly(v,v+3);
        for(int side=0;side<2;side++) {
            std::vector<V> next; const double at=side?to:from;
            for(size_t i=0;i<poly.size();i++) {
                const V& a=poly[i]; const V& b=poly[(i+1)%poly.size()]; const bool ia=side?a.z<=at:a.z>=at,ib=side?b.z<=at:b.z>=at;
                if(ia) next.push_back(a);
                if(ia!=ib) { const double t=(at-a.z)/(b.z-a.z); next.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,at}); }
            }
            poly.swap(next);
        }
        for(int k=0;k<3;k++) mark(v[k].x,v[k].y,v[k].z);
        for(size_t i=1;i+1<poly.size();i++) {
            const V &a=poly[0],&b=poly[i],&c=poly[i+1];
            const double l=std::max({std::hypot(b.x-a.x,b.y-a.y),std::hypot(c.x-a.x,c.y-a.y),std::hypot(c.x-b.x,c.y-b.y),std::abs(b.z-a.z)*.5,std::abs(c.z-a.z)*.5});
            const int bits=std::clamp(int(std::ceil(l/(s*.6))),1,3000);
            for(int u=0;u<=bits;u++) for(int w=0;w<=bits-u;w++) { const double p=double(u)/bits,r=double(w)/bits; mark(a.x+(b.x-a.x)*p+(c.x-a.x)*r,a.y+(b.y-a.y)*p+(c.y-a.y)*r,a.z+(b.z-a.z)*p+(c.z-a.z)*r); }
        }
    }
    // What is shut in all round is inside it.
    std::vector<uint8_t> state(size_t(W)*H,0); std::vector<int> todo{0}; state[0]=1;
    if(!fill) { todo.clear(); for(size_t k=0;k<state.size();k++) state[k]=high[k]<-1e8f; }
    while(!todo.empty()) { const int k=todo.back(); todo.pop_back(); const int i=k%W,j=k/W; const int nb[4][2]={{i+1,j},{i-1,j},{i,j+1},{i,j-1}};
        for(const auto& n:nb) { if(n[0]<0 || n[1]<0 || n[0]>=W || n[1]>=H) continue; const size_t q=size_t(n[1])*W+n[0]; if(state[q] || high[q]>-1e8f) continue; state[q]=1; todo.push_back(int(q)); } }
    std::vector<int> part(size_t(W)*H,-1); int parts=0;
    for(int k=0;k<W*H;k++) if(part[k]<0 && state[k]!=1) {
        std::vector<Cell> cells; std::vector<int> go{k}; part[k]=parts; float some=1e9f; double most=0.;
        while(!go.empty()) {
            const int q=go.back(); go.pop_back(); const int i=q%W,j=q/W;
            if(high[q]>-1e8f) { some=std::min(some,low[q]); cells.push_back({i+ox,j+oy,low[q],up && high[q]>to-.08?std::max(top[q],high[q]):high[q]}); most=std::max(most,double(cells.back().high)); }
            else cells.push_back({i+ox,j+oy,1e9f,-1e9f});
            for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++) { const int a=i+di,b=j+dj; if(a<0 || b<0 || a>=W || b>=H) continue; const int n=b*W+a; if(part[n]<0 && state[n]!=1) { part[n]=parts; go.push_back(n); } }
        }
        ++parts;
        if(cells.size()*s*s<.0016) continue;
        std::vector<Bit> bits; Split(cells,s,want>.45?2:size>25.?9:size>8.?7:5,std::max(want,s*2.1),bits); Join(bits,s,foot,base,std::max(want,s*2.1),out);
    }
    // One box in another adds nothing.
    for(size_t i=0;i<out.size();) {
        bool in=false;
        for(size_t j=0;j<out.size() && !in;j++) if(i!=j) {
            const Cut &a=out[i],&b=out[j]; if(a.hx*a.hy>b.hx*b.hy) continue;
            bool all=a.high<=b.high+.05; const double ca=std::cos(a.turn),sa=std::sin(a.turn),cb=std::cos(b.turn),sb=std::sin(b.turn);
            for(int k=0;k<4 && all;k++) { const double u=(k&1?a.hx:-a.hx),v=(k&2?a.hy:-a.hy),x=a.x+u*ca-v*sa-b.x,y=a.y+u*sa+v*ca-b.y; all=std::abs(x*cb+y*sb)<=b.hx+.03 && std::abs(y*cb-x*sb)<=b.hy+.03; }
            in=all;
        }
        if(in) { out[i]=out.back(); out.pop_back(); } else ++i;
    }
    return out;
}
// Where he can stand on top of it: large level places, with how high they lie.
static std::vector<double> Tops(const Mesh& m,double sx,double sz,double from)
{
    std::map<int,double> area; double all=0.;
    for(size_t q=0;q+2<m.tri.size();q+=3) {
        V v[3]; for(int k=0;k<3;k++) { v[k]=m.at[size_t(m.tri[q+k])]; v[k].x*=sx; v[k].y*=sx; v[k].z*=sz; }
        const double ax=v[1].x-v[0].x,ay=v[1].y-v[0].y,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,by=v[2].y-v[0].y,bz=v[2].z-v[0].z,nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx,l=std::sqrt(nx*nx+ny*ny+nz*nz);
        const double z=(v[0].z+v[1].z+v[2].z)/3.; if(l<1e-9 || std::abs(nz)/l<.97 || z<from) continue;
        area[int(std::floor(z*4.))]+=l*.5; all+=l*.5;
    }
    std::vector<std::pair<double,double>> most; for(const auto& e:area) if(e.second>12. && e.second>all*.06) most.push_back({e.second,e.first*.25+.125});
    std::sort(most.rbegin(),most.rend()); std::vector<double> out;
    for(const auto& e:most) { bool near=false; for(double z:out) near|=std::abs(z-e.second)<1.; if(!near && out.size()<3) out.push_back(e.second); }
    return out;
}
// The paving that belongs to a house and sticks out of the slope it stands on: in pieces, because each lies differently above the land.
static void Paving(const Mesh& m,double sx,double sz,double z0,double foot,const std::vector<Cut>& walls,std::vector<Cut>& out)
{
    double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; const double s=.2;
    for(const V& p:m.at) { x0=std::min(x0,p.x*sx); x1=std::max(x1,p.x*sx); y0=std::min(y0,p.y*sx); y1=std::max(y1,p.y*sx); }
    const int W=int((x1-x0)/s)+2,H=int((y1-y0)/s)+2; std::vector<float> top(size_t(W)*H,-1e9f);
    for(size_t q=0;q+2<m.tri.size();q+=3) {
        V v[3]; for(int k=0;k<3;k++) { v[k]=m.at[size_t(m.tri[q+k])]; v[k].x*=sx; v[k].y*=sx; v[k].z*=sz; }
        const double hi=std::max({v[0].z,v[1].z,v[2].z}),lo=std::min({v[0].z,v[1].z,v[2].z}),area=std::abs((v[1].x-v[0].x)*(v[2].y-v[0].y)-(v[2].x-v[0].x)*(v[1].y-v[0].y));
        if(hi>foot+.28 || lo<foot-.2 || hi-lo>.1 || area<1e-4) continue;
        const int bits=std::clamp(int(std::max(std::hypot(v[1].x-v[0].x,v[1].y-v[0].y),std::hypot(v[2].x-v[0].x,v[2].y-v[0].y))/(s*.6))+1,1,2000);
        for(int u=0;u<=bits;u++) for(int w=0;w<=bits-u;w++) { const double a=double(u)/bits,b=double(w)/bits; float& t=top[size_t((v[0].y+(v[1].y-v[0].y)*a+(v[2].y-v[0].y)*b-y0)/s)*W+size_t((v[0].x+(v[1].x-v[0].x)*a+(v[2].x-v[0].x)*b-x0)/s)]; t=std::max(t,float(hi)); }
    }
    const double tile=std::max(2.,std::max(x1-x0,y1-y0)/12.); const int each=int(tile/s);
    for(int j=0;j<H;j+=each) for(int i=0;i<W;i+=each) {
        int a0=1<<30,a1=-1,b0=1<<30,b1=-1,n=0; float high=-1e9f;
        for(int b=j;b<std::min(H,j+each);b++) for(int a=i;a<std::min(W,i+each);a++) if(top[size_t(b)*W+a]>-1e8f) { a0=std::min(a0,a); a1=std::max(a1,a); b0=std::min(b0,b); b1=std::max(b1,b); high=std::max(high,top[size_t(b)*W+a]); ++n; }
        if(n<4 || n<(a1-a0+1)*(b1-b0+1)*.55) continue;
        const Cut c{x0+(a0+a1+1)*.5*s,y0+(b0+b1+1)*.5*s,(a1-a0+1)*.5*s-.02,(b1-b0+1)*.5*s-.02,z0,high,0.};
        bool under=false; for(const Cut& w:walls) { bool all=true; const double cs=std::cos(w.turn),sn=std::sin(w.turn); for(int k=0;k<4 && all;k++) { const double x=c.x+(k&1?c.hx:-c.hx)-w.x,y=c.y+(k&2?c.hy:-c.hy)-w.y; all=std::abs(x*cs+y*sn)<=w.hx+.05 && std::abs(y*cs-x*sn)<=w.hy+.05; } under|=all; }
        if(!under) out.push_back(c);
    }
}
// A standing giant: the round of its trunk as a few boxes turned about each other, and the roots like boards (kapok) or the bulges that stick out of it, each as a box of its own.
static std::vector<Cut> Standing(const Mesh& m,double sx,double sz)
{
    constexpr double S=.04,Half=7.6; constexpr int N=int(2*Half/S),Gap=3;
    const auto filled=[&](double h) {
        std::vector<uint8_t> line(size_t(N)*N,0),shut(size_t(N)*N,0);
        for(size_t q=0;q+2<m.tri.size();q+=3) {
            V e[2]; int n=0;
            for(size_t k=0;k<3 && n<2;k++) { const V &a=m.at[size_t(m.tri[q+k])],&b=m.at[size_t(m.tri[q+(k+1)%3])]; if((a.z*sz<h)==(b.z*sz<h)) continue; const double t=(h/sz-a.z)/(b.z-a.z); e[n++]={(a.x+(b.x-a.x)*t)*sx,(a.y+(b.y-a.y)*t)*sx,0}; }
            if(n<2) continue;
            const int bits=int(std::hypot(e[1].x-e[0].x,e[1].y-e[0].y)/(S*.5))+1;
            for(int k=0;k<=bits;k++) { const double t=double(k)/bits; const int i=int((e[0].x+(e[1].x-e[0].x)*t+Half)/S),j=int((e[0].y+(e[1].y-e[0].y)*t+Half)/S); if(i>=0 && j>=0 && i<N && j<N) line[size_t(j)*N+i]=1; }
        }
        // Where nobody fits through (a quarter of a metre between two roots) it is shut.
        const auto spread=[&](const std::vector<uint8_t>& from,uint8_t what) { std::vector<uint8_t> to(from.size(),0); for(int j=0;j<N;j++) for(int i=0;i<N;i++) if(from[size_t(j)*N+i]==what) for(int b=-Gap;b<=Gap;b++) for(int a=-Gap;a<=Gap;a++) if(a*a+b*b<=Gap*Gap+1 && i+a>=0 && j+b>=0 && i+a<N && j+b<N) to[size_t(j+b)*N+i+a]=1; return to; };
        std::vector<uint8_t> wide=spread(line,1); std::vector<int> todo{0}; wide[0]=2;
        while(!todo.empty()) { const int k=todo.back(); todo.pop_back(); const int i=k%N,j=k/N; for(const auto& o:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) { const int a=i+o[0],b=j+o[1]; if(a<0 || b<0 || a>=N || b>=N) continue; uint8_t& q=wide[size_t(b)*N+a]; if(!q) { q=2; todo.push_back(b*N+a); } } }
        const std::vector<uint8_t> out=spread(wide,2); for(size_t k=0;k<out.size();k++) shut[k]=!out[k] || line[k]; return shut; };
    const std::vector<uint8_t> low=filled(.5),mid=filled(.8),up=filled(1.1); std::vector<uint8_t> in(low.size()); for(size_t k=0;k<in.size();k++) in[k]=low[k]+mid[k]+up[k]>=2;
    // The largest circle that fits in it, and then as wide as five sixths of it is wood.
    std::vector<float> far(in.size(),0.f);
    for(int j=1;j<N-1;j++) for(int i=1;i<N-1;i++) if(in[size_t(j)*N+i]) far[size_t(j)*N+i]=std::min({far[size_t(j)*N+i-1]+1.f,far[size_t(j-1)*N+i]+1.f,far[size_t(j-1)*N+i-1]+1.4f,far[size_t(j-1)*N+i+1]+1.4f});
    size_t best=0; for(int j=N-2;j>0;j--) for(int i=N-2;i>0;i--) { const size_t k=size_t(j)*N+i; if(!in[k]) continue; far[k]=std::min({far[k],far[k+1]+1.f,far[k+N]+1.f,far[k+N+1]+1.4f,far[k+N-1]+1.4f}); if(far[k]>far[best]) best=k; }
    std::vector<Cut> out; if(far[best]*S<.2) return out;
    const double cx=(double(best%N)+.5)*S-Half,cy=(double(best/N)+.5)*S-Half; double r=far[best]*S;
    const auto wood=[&](double rr) { long all=0,yes=0; for(int j=0;j<N;j++) for(int i=0;i<N;i++) { const double X=(i+.5)*S-Half-cx,Y=(j+.5)*S-Half-cy; if(X*X+Y*Y<rr*rr) { ++all; yes+=in[size_t(j)*N+i]; } } return double(yes)/double(std::max(1L,all)); };
    while(r<7. && wood(r+.05)>.86) r+=.05;
    double tall=0.; for(const V& p:m.at) tall=std::max(tall,p.z*sz);
    const int n=r>2.2?5:r>1.?4:3; const double a=1.5707963267948966/n,R=r*2./(1.+std::cos(a));
    for(int i=0;i<n;i++) out.push_back({cx,cy,R*std::cos(a),R*std::sin(a),-1.2,std::max(4.,tall*.4),2.*a*i});
    // What sticks out further than a hand.
    std::vector<uint8_t> rest(in.size(),0); for(int j=0;j<N;j++) for(int i=0;i<N;i++) { const double X=(i+.5)*S-Half-cx,Y=(j+.5)*S-Half-cy; rest[size_t(j)*N+i]=in[size_t(j)*N+i] && X*X+Y*Y>(r+.02)*(r+.02); }
    std::vector<std::vector<uint8_t>> above; for(double h:{1.7,2.4,3.2,4.2}) above.push_back(filled(h));
    std::vector<Cut> fins;
    const auto box=[&](const auto& self,const std::vector<int>& cells,int deep)->void {
        double mx=0.,my=0.; for(int k:cells) { mx+=k%N; my+=k/N; } mx/=double(cells.size()); my/=double(cells.size());
        double xx=0.,yy=0.,xy=0.; for(int k:cells) { const double X=k%N-mx,Y=k/N-my; xx+=X*X; yy+=Y*Y; xy+=X*Y; }
        const double t=.5*std::atan2(2.*xy,xx-yy),c=std::cos(t),d=std::sin(t); double u0=1e9,u1=-1e9,v0=1e9,v1=-1e9;
        for(int k:cells) { const double X=k%N-mx,Y=k/N-my,u=X*c+Y*d,v=Y*c-X*d; u0=std::min(u0,u); u1=std::max(u1,u); v0=std::min(v0,v); v1=std::max(v1,v); }
        const double L=(u1-u0+1.)*S,B=(v1-v0+1.)*S; if(L<.3 || double(cells.size())*S*S<.02) return;
        if(double(cells.size())*S*S<.62*L*B && deep<2 && L>.6) { std::vector<int> one,two; for(int k:cells) ((k%N-mx)*c+(k/N-my)*d<(u0+u1)*.5?one:two).push_back(k); if(!one.empty()) self(self,one,deep+1); if(!two.empty()) self(self,two,deep+1); return; }
        double high=1.5; const double hs[4]={1.7,2.4,3.2,4.2}; for(int q=0;q<4;q++) { long yes=0; for(int k:cells) yes+=above[size_t(q)][size_t(k)]; if(double(yes)<.45*double(cells.size())) break; high=hs[q]+.3; }
        const double U=(u0+u1)*.5,W=(v0+v1)*.5; fins.push_back({(mx+U*c-W*d+.5)*S-Half,(my+U*d+W*c+.5)*S-Half,L*.5,std::max(.06,B*.5),-1.2,high,t});
    };
    for(int k=0;k<N*N;k++) if(rest[size_t(k)]==1) { std::vector<int> cells,go{k}; rest[size_t(k)]=2; while(!go.empty()) { const int q=go.back(); go.pop_back(); cells.push_back(q); const int i=q%N,j=q/N; for(int b=-1;b<=1;b++) for(int c=-1;c<=1;c++) if(i+c>=0 && j+b>=0 && i+c<N && j+b<N && rest[size_t(j+b)*N+i+c]==1) { rest[size_t(j+b)*N+i+c]=2; go.push_back((j+b)*N+i+c); } } box(box,cells,0); }
    std::sort(fins.begin(),fins.end(),[](const Cut& p,const Cut& q) { return p.hx*p.hy>q.hx*q.hy; }); if(fins.size()>14) fins.resize(14);
    out.insert(out.end(),fins.begin(),fins.end());
    for(Cut& c:out) { c.x/=sx; c.y/=sx; c.hx/=sx; c.hy/=sx; c.low/=sz; c.high/=sz; }
    return out;
}
static std::vector<Cut> Make(const Mesh& m,double sx,double sz,double want,const std::string& path)
{
    double z0=1e9,z1=-1e9,size=0.,x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
    for(const V& p:m.at) { z0=std::min(z0,p.z*sz); z1=std::max(z1,p.z*sz); x0=std::min(x0,p.x*sx); x1=std::max(x1,p.x*sx); y0=std::min(y0,p.y*sx); y1=std::max(y1,p.y*sx); }
    size=std::max(x1-x0,y1-y0);
    const double foot=z0<-.02 && z1>.5?0.:z0;
    std::vector<Cut> out;
    if(z1<foot+.35) return out;
    const bool rock=Has(path,"SM_stone_"),scene=Has(path,"/Generated/Assets/") && !rock && !Has(path,"tree") && !Has(path,"Tree");
    // Of a rock he meets any part: it lies in the slope of a mountain up to its middle, or on its side. So all of it, layer by layer, each as wide as it is halfway up.
    if(rock && z1>foot+2.4) {
        const int n=std::max(1,int(std::ceil((z1-foot-.6)/2.7))); const double step=(z1-foot)/n;
        for(int k=0;k<n;k++) {
            const double a=foot+k*step,mid=a+step*.5;
            for(Cut c:Layer(m,sx,sz,std::max(.5,size*.075),mid-.4,mid-.4,mid+.4,true,false,mid-.5)) { c.low=k?a-.1:std::min(foot,z0)-.05; c.high=k+1<n?a+step:z1-step*.12; out.push_back(c); }
        }
    } else out=Layer(m,sx,sz,rock && size>3.?std::max(.5,size*.075):want,foot,foot+.3,foot+1.75,true,true,z0);
    const size_t base=out.size();
    if(scene && size>4. && size<90. && z0<foot-.08) Paving(m,sx,sz,std::min(z0,foot-.6),foot,out,out);
    // And what stands on its roof, where he lands with a helicopter: the edge, the stairs, the chimneys.
    if(!rock && size>5. && z1>foot+4.) for(double top:Tops(m,sx,sz,foot+2.8)) { const auto more=Layer(m,sx,sz,want*1.5,top,top+.3,top+1.6,false,false,top-.1); if(more.size()<40) out.insert(out.end(),more.begin(),more.end()); }
    // Rooms that nobody can get into lie inside the walls of the house.
    for(size_t i=base;i<out.size();) {
        bool in=false; const Cut& a=out[i]; const double ca=std::cos(a.turn),sa=std::sin(a.turn);
        for(size_t j=0;j<base && !in;j++) { const Cut& b=out[j]; if(a.high>b.high+.3) continue; bool all=true; const double cb=std::cos(b.turn),sb=std::sin(b.turn); for(int k=0;k<4 && all;k++) { const double u=(k&1?a.hx:-a.hx),v=(k&2?a.hy:-a.hy),x=a.x+u*ca-v*sa-b.x,y=a.y+u*sa+v*ca-b.y; all=std::abs(x*cb+y*sb)<=b.hx+.05 && std::abs(y*cb-x*sb)<=b.hy+.05; } in=all; }
        if(in) out.erase(out.begin()+long(i)); else ++i;
    }
    // Too much for one model: what he meets on the ground goes first.
    if(base<=130 && out.size()>200) out.resize(std::max<size_t>(base,200));
    for(Cut& c:out) { c.x/=sx; c.y/=sx; c.hx/=sx; c.hy/=sx; c.low/=sz; c.high/=sz; }
    return out;
}
int main(int argc,char** argv)
{
    if(argc<4) return 1;
    const std::string dir=argv[1]; const char* only=argc>4?argv[4]:nullptr;
    std::map<std::string,Mesh> all; std::map<std::string,Use> use;
    if(FILE* f=std::fopen((dir+"/Mesh.bin").c_str(),"rb")) {
        char name[160]; int n=0,k=0;
        while(std::fread(name,160,1,f)==1 && std::fread(&n,4,1,f)==1 && std::fread(&k,4,1,f)==1) {
            std::vector<float> p(size_t(n)*3); Mesh m; m.tri.resize(size_t(k));
            if(std::fread(p.data(),12,size_t(n),f)!=size_t(n) || std::fread(m.tri.data(),4,size_t(k),f)!=size_t(k)) break;
            if(only && !Has(name,only)) continue;
            for(int i=0;i<n;i++) m.at.push_back({p[size_t(i)*3],p[size_t(i)*3+1],p[size_t(i)*3+2]});
            if(k) all[name]=std::move(m);
        }
        std::fclose(f);
    }
    if(FILE* f=std::fopen((dir+"/World.txt").c_str(),"rb")) {
        static char line[4096]; std::unordered_map<unsigned,std::string> id;
        while(std::fgets(line,sizeof line,f)) {
            if(line[0]=='m') { unsigned n; char a[600]; if(std::sscanf(line,"m %u %599s",&n,a)==2) id[n]=a; }
            else if((line[0]=='i' || line[0]=='s') && line[1]==' ') { char c; unsigned n; int k; double v[10]; if(std::sscanf(line,"%c %u %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",&c,&n,&k,v,v+1,v+2,v+3,v+4,v+5,v+6,v+7,v+8,v+9)==13) { Use& u=use[id[n]]; ++u.n; u.xy.push_back(std::abs(v[7])); u.z.push_back(std::abs(v[9])); } }
        }
        std::fclose(f);
    }
    std::vector<std::string> names;
    for(const auto& e:all) {
        const std::string n=e.first.substr(e.first.rfind('/')+1);
        if(!use.count(e.first) || Has(e.first,"/Engine/") || n=="Cube" || n=="Cylinder" || n=="Cone" || n=="Sphere" || n=="Plane" || Soft(e.first)) continue;
        names.push_back(e.first);
    }
    std::vector<std::vector<Cut>> made(names.size()); std::vector<double> scale(names.size(),1.); struct Stem { double r=0,x=0,y=0; }; std::vector<Stem> stem(names.size()); std::atomic<size_t> next{0};
    std::vector<std::thread> crew;
    for(int t=0;t<2;t++) crew.emplace_back([&] { for(size_t i;(i=next++)<names.size();) { Use& u=use[names[i]]; const auto mid=[](std::vector<double>& v) { std::nth_element(v.begin(),v.begin()+long(v.size()/2),v.end()); return std::max(.01,v[v.size()/2]); }; scale[i]=mid(u.xy); const double tall=mid(u.z); const bool tree=Has(names[i],"SM_tree_");
        if(tree && Giant(names[i])) {
            const bool lies=Has(names[i],"_dood_") || Has(names[i],"_val_"),hollow=Has(names[i],"baobab_hol") || Has(names[i],"tree_wurg_");      // a ring of roots: what is drawn open stays open
            if(!lies && !hollow) made[i]=Standing(all[names[i]],scale[i],tall);
            else { made[i]=Make(all[names[i]],scale[i],tall,.4,names[i]); if(lies) for(Cut& c:made[i]) c.high=std::min(c.high,2.2/tall); }
        }
        else if(tree && Own(names[i])) {}
        else if(tree || Has(names[i],"Coconut")) {
            Trunk(all[names[i]],names[i],scale[i],tall,stem[i].r,stem[i].x,stem[i].y); const Stem& t=stem[i];
            // One that is not planted to go down for a car (on a cliff, in an avenue) is a wall as thick as its trunk.
            if(tree && t.r*scale[i]>=.12) { double high=0.; for(const V& p:all[names[i]].at) high=std::max(high,p.z); const double q=t.r*.886; made[i].push_back({t.x,t.y,q,q,-.4,high*.45,0.}); if(t.r*scale[i]>.35) made[i].push_back({t.x,t.y,q,q,-.4,high*.45,.7853982}); }
        }
        else made[i]=Make(all[names[i]],scale[i],tall,Has(names[i],"/Land/")?.4:.28,names[i]); } });
    for(auto& t:crew) t.join();
    FILE* o=std::fopen(argv[2],"wb"); long cuts=0; int kept=0;
    std::fprintf(o,"// Made by Tools/Cuts.cpp out of the meshes themselves: do not edit. Middle, half sizes, from, to, turn. First all the boxes, one line a model; then whose they are.\n#ifndef CUT_NAMES\n"); std::string whose;
    for(size_t i=0;i<names.size();i++) {
        cuts+=long(made[i].size()); if(made[i].empty() || made[i].size()>200) { if(made[i].size()>200) std::printf("too many: %s %zu\n",names[i].c_str(),made[i].size()); continue; }
        for(const Cut& c:made[i]) if(!(std::abs(c.low)<999. && std::abs(c.high)<999. && c.hx>0. && c.hx<999. && c.hy>0. && c.hy<999.)) { std::printf("a box without end: %s\n",names[i].c_str()); return 4; }
        ++kept;
        whose+="{\""+names[i].substr(names[i].rfind('/')+1)+"\","+std::to_string(made[i].size())+"},\n";
        for(const Cut& c:made[i]) std::fprintf(o,"{%.3ff,%.3ff,%.3ff,%.3ff,%.2ff,%.2ff,%.4ff},",c.x,c.y,c.hx,c.hy,c.low,c.high,c.turn);
        std::fprintf(o,"\n");
    }
    std::fprintf(o,"#else\n%s#endif\n",whose.c_str());
    std::fclose(o);
    if(FILE* s=std::fopen(argv[3],"wb")) { std::fprintf(s,"// Made by Tools/Cuts.cpp: how thick each trunk is where he bumps into it, and where that is from its foot.\n"); for(size_t i=0;i<names.size();i++) if(stem[i].r>0.) std::fprintf(s,"{\"%s\",%.3ff,%.3ff,%.3ff},\n",names[i].substr(names[i].rfind('/')+1).c_str(),stem[i].r,stem[i].x,stem[i].y);
        // Fir trees caked in snow have no trunk of their own that shows: the lump itself stops him, as wide as the biome says.
        for(const auto& e:{std::pair<const char*,double>{"a",.86},{"b",.8},{"c",1.}}) std::fprintf(s,"{\"SM_tree_spook_%s_foliage\",%.3ff,0.000f,0.000f},\n",e.first,e.second); std::fclose(s); }
    std::printf("%zu meshes, %d with something to bump into, %ld boxes\n",names.size(),kept,cuts);
}
