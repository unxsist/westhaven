// The other way round of Tests/Solid.cpp: does he bump into something that is not there? Round every wall the game goes by it looks, at
// each place where he can stand against it, whether anything is drawn there between his knees and his head.
//   Ghost <folder with World.txt, World.bin and Mesh.bin> [lines]     the list, longest first; fails above the limit at the bottom
//   SOLID_AREA="x0 y0 x1 y1"  only there      SOLID_WALLS=Tests/World.txt  the walls of a newer version than the pictures      GHOST_JOBS=3
#define main SolidMain
#include "Solid.cpp"
#undef main
#ifdef DUMP_Ghost
#define main CompareMain                              // lopend/dump.cpp gives it its settings as words
#endif
namespace
{
constexpr double Tile=160.,Fine=4.;                        // cells of 25 cm, half a metre high
struct Bare { int wall; double length,x,y,z; };
// What the game makes itself: the ground, the roads, the bridges.
struct Sheet { std::string skin; std::vector<float> at; std::vector<int> tri; };
std::vector<Sheet> Sheets(const std::string& name)
{
    std::vector<Sheet> all; FILE* f=std::fopen(name.c_str(),"rb"); if(!f) return all;
    char skin[33]{}; int n=0,k=0;
    while(std::fread(skin,32,1,f)==1 && std::fread(&n,4,1,f)==1 && std::fread(&k,4,1,f)==1) {
        Sheet s; s.skin=skin; s.at.resize(size_t(n)*3); s.tri.resize(size_t(k));
        if(std::fread(s.at.data(),12,size_t(n),f)!=size_t(n) || std::fread(s.tri.data(),4,size_t(k),f)!=size_t(k)) break;
        all.push_back(std::move(s));
    }
    std::fclose(f); return all;
}
}
int main(int argc,char** argv)
{
    drawn=true;
    if(argc<2) { std::puts("GHOST no dump, nothing checked"); return 0; }
    auto game=std::make_unique<Game>(); Game& g=*game;
    if(!Load(argv[1],g)) { std::puts("GHOST no dump, nothing checked"); return 0; }
    const int lines=argc>2?std::atoi(argv[2]):40;
    double box[4]={-world::HalfX,-world::HalfY,world::HalfX,world::HalfY}; if(const char* a=std::getenv("SOLID_AREA")) std::sscanf(a,"%lf %lf %lf %lf",box,box+1,box+2,box+3);
    const auto& map=g.crash.Walls(g.walls);
    const std::vector<Sheet> sheets=Sheets(std::string(argv[1])+"/World.bin");
    for(Form& f:forms) if(f.uses>10 && f.tri.size()>3000) Thin(f);
    // Which things reach into which square.
    const int nx=int(std::ceil((box[2]-box[0])/Tile)),ny=int(std::ceil((box[3]-box[1])/Tile));
    std::vector<std::vector<int>> in(size_t(nx*ny)); std::vector<std::vector<std::array<int,2>>> flat(size_t(nx*ny));
    const auto spread=[&](double x0,double y0,double x1,double y1,auto&& put) {
        for(int i=std::max(0,int(std::floor((x0-1.-box[0])/Tile)));i<=std::min(nx-1,int(std::floor((x1+1.-box[0])/Tile)));i++) for(int j=std::max(0,int(std::floor((y0-1.-box[1])/Tile)));j<=std::min(ny-1,int(std::floor((y1+1.-box[1])/Tile)));j++) put(size_t(i*ny+j));
    };
    for(size_t k=0;k<things.size();k++) { const Thing& t=things[k]; if(t.hi.x-t.lo.x<2500.) spread(t.lo.x,t.lo.y,t.hi.x,t.hi.y,[&](size_t s) { in[s].push_back(int(k)); }); }
    for(size_t a=0;a<sheets.size();a++) for(size_t q=0;q+2<sheets[a].tri.size();q+=3) {
        double lo[2]={1e9,1e9},hi[2]={-1e9,-1e9}; for(size_t c=0;c<3;c++) for(size_t d=0;d<2;d++) { const double v=sheets[a].at[size_t(sheets[a].tri[q+c])*3+d]; lo[d]=std::min(lo[d],v); hi[d]=std::max(hi[d],v); }
        if(hi[0]-lo[0]<200. && hi[1]-lo[1]<200.) spread(lo[0],lo[1],hi[0],hi[1],[&](size_t s) { flat[s].push_back({int(a),int(q)}); });
    }
    std::vector<Bare> found; std::mutex gate; std::atomic<int> next{0}; std::atomic<long> asked{0},bare{0};
    const auto work=[&] {
        std::vector<Bare> own; Reach reach; long n=0,none=0;
        for(int s;(s=next++)<nx*ny;) {
            const double x0=box[0]+(s/ny)*Tile,y0=box[1]+(s%ny)*Tile;
            std::vector<int> here; map.Near(x0+Tile*.5,y0+Tile*.5,Tile*.5,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.x>=x0 && b.x<x0+Tile && b.y>=y0 && b.y<y0+Tile) here.push_back(i); });
            std::sort(here.begin(),here.end()); here.erase(std::unique(here.begin(),here.end()),here.end());
            if(here.empty()) continue;
            std::unordered_set<long long> cells; cells.reserve(1<<18);
            const auto key=[&](double x,double y,double z) { return (((long long)std::floor((x-x0+80.)*Fine))*100000LL+(long long)std::floor((y-y0+80.)*Fine))*10000LL+(long long)std::floor((z+60.)*2.); };
            const auto mark=[&](const V& p) { if(p.x>x0-60. && p.x<x0+Tile+60. && p.y>y0-60. && p.y<y0+Tile+60.) cells.insert(key(p.x,p.y,p.z)); };
            const auto face=[&](const V& a,const V& b,const V& c) {
                if(std::max({a.x,b.x,c.x})<x0-60. || std::min({a.x,b.x,c.x})>x0+Tile+60. || std::max({a.y,b.y,c.y})<y0-60. || std::min({a.y,b.y,c.y})>y0+Tile+60.) return;
                const int bits=std::clamp(int(std::ceil(std::max({Len(b-a),Len(c-a),Len(c-b)})/.2)),1,2000);
                for(int u=0;u<=bits;u++) for(int v=0;v<=bits-u;v++) mark(a+(b-a)*(double(u)/bits)+(c-a)*(double(v)/bits));
            };
            for(int k:in[size_t(s)]) {
                const Thing& t=things[size_t(k)]; const Form& f=forms[size_t(meshes[size_t(t.mesh)].form)];
                const auto place=[&](const V& p) { const V e{p.x*t.scale.x,p.y*t.scale.y,p.z*t.scale.z}; return t.at+t.ax[0]*e.x+t.ax[1]*e.y+t.ax[2]*e.z; };
                if(!f.cloud.empty()) { for(const V& p:f.cloud) mark(place(p)); continue; }
                for(size_t q=0;q+2<f.tri.size();q+=3) face(place(f.at[size_t(f.tri[q])]),place(f.at[size_t(f.tri[q+1])]),place(f.at[size_t(f.tri[q+2])]));
            }
            for(const auto& e:flat[size_t(s)]) { const Sheet& a=sheets[size_t(e[0])]; const auto at=[&](int c) { const size_t v=size_t(a.tri[size_t(e[1]+c)])*3; return V{a.at[v],a.at[v+1],a.at[v+2]}; }; face(at(0),at(1),at(2)); }
            for(int i:here) {
                const Block& b=g.walls[size_t(i)]; if(b.deck) continue;
                double length=0.; V where;
                for(int side=0;side<4;side++) {
                    const double half=side<2?b.halfY:b.halfX,off=side<2?b.halfX:b.halfY,sign=side%2?-1.:1.; const int bits=std::clamp(int(std::ceil(2.*half/.5)),1,400);
                    for(int k=0;k<bits;k++) {
                        const double a=-half+(k+.5)*2.*half/bits; double px=0.,py=0.,qx=0.,qy=0.;
                        const double u=side<2?sign*off:a,v=side<2?a:sign*off,far=.32;
                        b.Out(u,v,px,py); b.Out(side<2?sign*(off+far):a,side<2?a:sign*(off+far),qx,qy);
                        double floor=g.Floor(qx,qy,b.top-.35); if(floor<-.6) floor=0.;
                        if(b.top<floor+.65 || b.low>floor+1.3 || g.Obstructed(qx,qy,floor+.02,.14)) continue;
                        ++n;
                        bool there=Terrain(px,py)>floor+.5;
                        for(double dx:{0.,-.25,.25,-.5,.5}) for(double dy:{0.,-.25,.25,-.5,.5}) for(double z:{.3,.8,1.3,1.7}) if(!there && cells.count(key(px+dx,py+dy,floor+z))) there=true;
                        if(there || !reach.Open(g,qx,qy,floor)) continue;
                        ++none; length+=2.*half/bits; where={qx,qy,floor};
                    }
                }
                if(length>.9) own.push_back({i,length,where.x,where.y,where.z});
            }
        }
        asked+=n; bare+=none; const std::lock_guard<std::mutex> hold(gate); found.insert(found.end(),own.begin(),own.end());
    };
    std::vector<std::thread> crew; for(int i=0;i<(std::getenv("GHOST_JOBS")?std::atoi(std::getenv("GHOST_JOBS")):3);i++) crew.emplace_back(work);
    for(std::thread& t:crew) t.join();
    std::sort(found.begin(),found.end(),[](const Bare& a,const Bare& b) { return a.length>b.length; });
    std::printf("%zu walls; %ld places against one looked at, at %ld of them nothing is drawn; %zu walls with a metre or more of that\n",g.walls.size(),asked.load(),bare.load(),found.size());
    double most=0.;
    for(size_t k=0;k<found.size();k++) {
        const Bare& e=found[k]; const Block& b=g.walls[size_t(e.wall)]; most=std::max(most,e.length);
        if(int(k)<lines) std::printf("  %5.1f m at %8.1f %8.1f %6.1f   wall %d%s %.2f %.2f half %.2f %.2f z %.2f..%.2f\n",e.length,e.x,e.y,e.z,e.wall,b.firm?" (added)":"",b.x,b.y,b.halfX,b.halfY,std::max(-99.,b.low),b.top);
    }
    constexpr double Most=3.;                              // three metres of wall that nobody can see is something he walks into
    std::puts(most<=Most?"GHOST PASS":"GHOST: WRONG");
    return most<=Most?0:1;
}
