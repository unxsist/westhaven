// Did a new wall close something off? Walks through two worlds, square by square, on foot and as wide as a car: what he could reach
// in the first one and stand on in the second, but cannot get to any more, is printed, the largest first.
//   Reach <old World.txt> <new World.txt> [lines]        REACH_MAP="x y" draws one square: o reached, x lost, + newly closed, # closed before; REACH_AREA="x0 y0 x1 y1", REACH_JOBS=3, REACH_CAR=1 only a car, REACH_FOOT=1 only on foot, REACH_HIGH=1 roofs as well, REACH_SHUT=file the new walls that shut it
// He steps up half a metre and falls as deep as it is. Jumping is not counted, so what this finds may still be reached that way.
// Without files it does nothing: it is a tool for whoever adds walls, not a part of Tests/run.sh.
#undef NDEBUG
#define main ChildMain
#include "Child.cpp"
#undef main
#include <array>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <unordered_map>

namespace
{
constexpr double Tile=64.,Rand=20.;
struct Lost { double area,x,y,z; bool car; };
std::unique_ptr<Game> World(const char* file)
{
    auto g=std::make_unique<Game>();
    g->Furnish(HouseInside); g->Furnish(ShipInside); g->Furnish(SpaceInside); g->Furnish(CastleInside); g->Furnish(VuurInside); g->Furnish(PiraatInside); g->Furnish(LoodsInside); g->Furnish(BoorInside); g->Furnish(HangarInside); g->Furnish(SpookInside); g->Furnish(BroerInside);
    Load(*g,file); g->Settle(); g->crash.Walls(g->walls);
    return g;
}
struct Field {
    int n; double x0,y0,cell,radius;
    struct Place { double z; bool open,here; };
    std::vector<std::vector<Place>> at;
    Field(const Game& g,double x,double y,double wide,double step,double r):n(int(wide/step)),x0(x),y0(y),cell(step),radius(r),at(size_t(n)*size_t(n))
    {
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
            const double px=x0+(i+.5)*cell,py=y0+(j+.5)*cell; double from=230.;
            for(int k=0;k<9;k++) {
                double f=g.Floor(px,py,from); const bool wet=f<-.6;
                if(!at[size_t(j*n+i)].empty() && f>=at[size_t(j*n+i)].back().z-.3) break;
                const double z=wet?-.1:f;
                at[size_t(j*n+i)].push_back({z,!g.Obstructed(px,py,z+.02,radius,radius>1.?1.5:1.6) && !g.crash.Post(Pose{px+50.,py,z},px,py,z+.02,radius),false});
                if(wet || at[size_t(j*n+i)].size()>7) break;
                from=f-1.2;
            }
        }
        // From the edge inwards. A car needs a gentler way.
        const double up=radius>1.?.5:.56;
        std::vector<std::array<int,2>> todo;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) if(i==0 || j==0 || i==n-1 || j==n-1) for(size_t k=0;k<at[size_t(j*n+i)].size();k++) if(Place& p=at[size_t(j*n+i)][k];p.open) { p.here=true; todo.push_back({j*n+i,int(k)}); }
        for(size_t t=0;t<todo.size();t++) {
            const int c=todo[t][0],i=c%n,j=c/n; const double z=at[size_t(c)][size_t(todo[t][1])].z;
            for(int d=0;d<4;d++) {
                const int a=i+(d==0)-(d==1),b=j+(d==2)-(d==3); if(a<0 || b<0 || a>=n || b>=n) continue;
                auto& there=at[size_t(b*n+a)];
                // The highest floor he can step onto from here.
                for(size_t k=0;k<there.size();k++) if(there[k].z<=z+(z<0.?1.1:up)) { if(there[k].open && !there[k].here) { there[k].here=true; todo.push_back({b*n+a,int(k)}); } break; }
            }
        }
    }
};
}
int main(int argc,char** argv)
{
    // REACH_AREA="..." and the like may also be given as words before the files.
    for(;argc>1 && !std::strncmp(argv[1],"REACH_",6) && std::strchr(argv[1],'=');argc--,argv++) {
        const std::string word=argv[1]; const size_t at=word.find('=');
#ifdef _WIN32
        _putenv_s(word.substr(0,at).c_str(),word.c_str()+at+1);
#else
        setenv(word.substr(0,at).c_str(),word.c_str()+at+1,1);
#endif
    }
    if(argc<3) { std::puts("REACH no worlds given, nothing compared"); return 0; }
    const auto was=World(argv[1]),now=World(argv[2]); const int lines=argc>3?std::atoi(argv[3]):40;
    double box[4]={-world::HalfX,-world::HalfY,world::HalfX,world::HalfY}; if(const char* a=std::getenv("REACH_AREA")) std::sscanf(a,"%lf %lf %lf %lf",box,box+1,box+2,box+3);
    if(const char* at=std::getenv("REACH_MAP")) {
        double x=0.,y=0.,z=1e9; std::sscanf(at,"%lf %lf %lf",&x,&y,&z);
        const double x0=std::floor(x/Tile)*Tile-Rand,y0=std::floor(y/Tile)*Tile-Rand; const Field a(*was,x0,y0,Tile+2.*Rand,.4,.28),b(*now,x0,y0,Tile+2.*Rand,.4,.28);
        for(int j=0;j<a.n;j++) { std::string row; for(int i=0;i<a.n;i++) {
            char c=' '; for(const auto& p:a.at[size_t(j*a.n+i)]) { if(z<1e8 && std::abs(p.z-z)>.4) continue; if(!p.open) { c='#'; break; } if(!p.here) { c='.'; break; }
                c='-'; for(const auto& q:b.at[size_t(j*a.n+i)]) if(std::abs(q.z-p.z)<.2) c=q.here?'o':q.open?'x':'+'; break; }
            row+=c; } std::printf("%7.1f %s\n",y0+(j+.5)*.4,row.c_str()); }
        std::printf("x from %.1f, a letter is 0.4 m\n",x0); return 0;
    }
    // Only where something is different.
    std::set<std::array<int,2>> tiles;
    const auto mark=[&](double x,double y,double sx,double sy) { for(int j=int(std::floor((y-sy-2.)/Tile));j<=int(std::floor((y+sy+2.)/Tile));j++) for(int i=int(std::floor((x-sx-2.)/Tile));i<=int(std::floor((x+sx+2.)/Tile));i++) if(i*Tile<box[2] && (i+1)*Tile>box[0] && j*Tile<box[3] && (j+1)*Tile>box[1]) tiles.insert({i,j}); };
    for(size_t i=0;i<now->walls.size();i++) { const Block& b=now->walls[i]; if(i<was->walls.size() && was->walls[i].x==b.x && was->walls[i].y==b.y && was->walls[i].halfX==b.halfX && was->walls[i].halfY==b.halfY && was->walls[i].top==b.top) continue; if(b.halfX<150. && b.halfY<150.) mark(b.x,b.y,b.SpanX(),b.SpanY()); }
    for(size_t i=0;i<now->crash.frails.size();i++) { const Frail& f=now->crash.frails[i]; if(i<was->crash.frails.size() && was->crash.frails[i].core==f.core && was->crash.frails[i].x==f.x) continue; mark(f.x,f.y,.5,.5); }
    const std::vector<std::array<int,2>> todo(tiles.begin(),tiles.end());
    std::printf("%zu walls and %zu walls, %zu squares of %.0f m differ\n",was->walls.size(),now->walls.size(),todo.size(),Tile); std::fflush(stdout);
    std::set<std::array<double,5>> old; for(const Block& b:was->walls) old.insert({b.x,b.y,b.halfX,b.halfY,b.top});
    std::vector<Lost> lost; std::mutex gate; std::atomic<size_t> next{0}; std::array<double,2> had{},gone{};
    const auto work=[&] {
        for(size_t q;(q=next++)<todo.size();) for(int car=0;car<2;car++) {
            if(std::getenv(car?"REACH_FOOT":"REACH_CAR")) continue;
            const double x=todo[q][0]*Tile-Rand,y=todo[q][1]*Tile-Rand,step=car?1.:.4,wide=Tile+2.*Rand;
            const Field a(*was,x,y,wide,step,car?1.1:.28),b(*now,x,y,wide,step,car?1.1:.28);
            const int n=a.n; std::vector<char> miss(size_t(n)*size_t(n)); std::vector<double> level(size_t(n)*size_t(n),-99.); double all=0.,out=0.; std::vector<Lost> own;
            const auto inner=[&](int i,int j) { const double px=(i+.5)*step,py=(j+.5)*step; return px>Rand && px<Rand+Tile && py>Rand && py<Rand+Tile; };
            for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
                const size_t c=size_t(j*n+i);
                for(const auto& p:a.at[c]) if(p.here && p.z>-.05) {
                    all+=inner(i,j)*step*step; bool still=false,stands=false;
                    for(const auto& r:b.at[c]) if(std::abs(r.z-p.z)<.7) { stands|=r.open; still|=r.here; }
                    if(stands && !still) { miss[c]=1; level[c]=std::max(level[c],p.z); }
                }
            }
            std::vector<int> heap;
            for(int c=0;c<n*n;c++) if(miss[size_t(c)]==1) {
                heap.assign(1,c); miss[size_t(c)]=2; bool in=false; double z=-99.;
                for(size_t t=0;t<heap.size();t++) { const int i=heap[t]%n,j=heap[t]/n; in|=inner(i,j); z=std::max(z,level[size_t(heap[t])]);
                    for(int d=0;d<4;d++) { const int e=i+(d==0)-(d==1),f=j+(d==2)-(d==3); if(e<0 || f<0 || e>=n || f>=n || miss[size_t(f*n+e)]!=1 || std::abs(level[size_t(f*n+e)]-level[size_t(heap[t])])>.8) continue; miss[size_t(f*n+e)]=2; heap.push_back(f*n+e); } }
                const double area=double(heap.size())*step*step;
                if(!in || area<(car?20.:.6)) continue;
                // A ledge over a shop front or a roof: nobody walks there, it only lies on the edge of this square.
                const int at=heap[heap.size()/2]; if(z>std::max(0.,Terrain(x+(at%n+.5)*step,y+(at/n+.5)*step))+3.5 && !std::getenv("REACH_HIGH")) continue;
                if(const char* file=std::getenv("REACH_SHUT");file && area>8.) {
                    // The new walls between what is lost and where he still comes: the ones close to both.
                    std::set<int> shut;
                    for(double far=(car?1.1:.28)+.45;shut.empty() && far<4.;far*=1.6) {
                        std::set<int> nearLost,nearHere;
                        const auto gather=[&](std::set<int>& to,int cell,double z0) { const double px=x+(cell%n+.5)*step,py=y+(cell/n+.5)*step;
                            now->crash.Walls(now->walls).Near(px,py,far,[&](int w) { const Block& q=now->walls[size_t(w)]; if(!old.contains({q.x,q.y,q.halfX,q.halfY,q.top}) && q.top>z0+.3 && q.low<z0+2.1 && q.Away(px,py)<far) to.insert(w); }); };
                        for(int cell:heap) for(const auto& p:a.at[size_t(cell)]) if(p.here && std::abs(p.z-level[size_t(cell)])<.7) { bool gone=true; for(const auto& r:b.at[size_t(cell)]) gone&=!(r.here && std::abs(r.z-p.z)<.7); if(gone) gather(nearLost,cell,p.z); }
                        for(int w:nearLost) { const Block& q=now->walls[size_t(w)]; const int i0=int((q.x-q.SpanX()-far-x)/step),i1=int((q.x+q.SpanX()+far-x)/step),j0=int((q.y-q.SpanY()-far-y)/step),j1=int((q.y+q.SpanY()+far-y)/step); bool near=false;
                            for(int j=std::max(0,j0);j<=std::min(n-1,j1) && !near;j++) for(int i=std::max(0,i0);i<=std::min(n-1,i1) && !near;i++) for(const auto& r:b.at[size_t(j*n+i)]) if(r.here && q.top>r.z+.3 && q.low<r.z+2.1 && q.Away(x+(i+.5)*step,y+(j+.5)*step)<far) near=true;
                            if(near) shut.insert(w); }
                    }
                    const std::lock_guard<std::mutex> hold(gate);
                    if(FILE* f=std::fopen(file,"ab")) { std::fprintf(f,"# %.0f m2 at %.1f %.1f %.1f\n",area,x+(heap[heap.size()/2]%n+.5)*step,y+(heap[heap.size()/2]/n+.5)*step,z); for(int w:shut) { const Block& b=now->walls[size_t(w)]; std::fprintf(f,"%.3f %.3f %.3f %.3f %.3f %.3f %.4f\n",b.x,b.y,b.halfX,b.halfY,b.top,b.low,b.turn.angle); } std::fclose(f); }
                }
                out+=area; const int mid=heap[heap.size()/2]; own.push_back({area,x+(mid%n+.5)*step,y+(mid/n+.5)*step,z,car!=0});
            }
            const std::lock_guard<std::mutex> hold(gate); had[size_t(car)]+=all; gone[size_t(car)]+=out; lost.insert(lost.end(),own.begin(),own.end());
        }
    };
    std::vector<std::thread> crew; for(int i=0;i<(std::getenv("REACH_JOBS")?std::atoi(std::getenv("REACH_JOBS")):3);i++) crew.emplace_back(work);
    for(auto& c:crew) c.join();
    std::sort(lost.begin(),lost.end(),[](const Lost& a,const Lost& b) { return a.area*(a.car?.1:1.)>b.area*(b.car?.1:1.); });
    std::printf("on foot %.0f m2 looked at, %.0f m2 cut off; as wide as a car %.0f m2, %.0f m2 cut off; %zu places\n",had[0],gone[0],had[1],gone[1],lost.size());
    for(size_t i=0;i<std::min(lost.size(),size_t(lines));i++) std::printf("  %-7s %7.1f m2 at %.1f %.1f %.1f\n",lost[i].car?"car":"on foot",lost[i].area,lost[i].x,lost[i].y,lost[i].z);
}
