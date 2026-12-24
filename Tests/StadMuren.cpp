// The courts, the alleys and the streets of both cities with every wall of the real game (Tests/World.txt): do the walls that are measured at the very end shut a way
// that his plan leaves open? On foot over squares of a quarter of a metre; whatever is higher than his knee stops him. Exit code 1 when a way is shut.
#include "IslandCityPlan.h"
#include "IslandSim.h"
#include "WijkMuren.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <vector>
using namespace island;
static int bad=0;
static double Off(const Waypoint& q,const std::vector<Waypoint>& l) { double best=1.e9; for(size_t i=1;i<l.size();i++) { const double ax=l[i-1].x,ay=l[i-1].y,bx=l[i].x-ax,by=l[i].y-ay,t=std::clamp(((q.x-ax)*bx+(q.y-ay)*by)/std::max(1.e-9,bx*bx+by*by),0.,1.); best=std::min(best,std::hypot(q.x-ax-bx*t,q.y-ay-by*t)); } return best; }
struct Net
{
    std::vector<Block> w; std::vector<std::vector<int>> at; double x0,y0; int nx,ny;
    Net(std::vector<Block> v,double X0,double Y0,double X1,double Y1) : w(std::move(v)),x0(X0-20.),y0(Y0-20.),nx(int((X1-X0)/8.)+6),ny(int((Y1-Y0)/8.)+6) {
        at.resize(size_t(nx)*size_t(ny)); for(size_t k=0;k<w.size();k++) { const double r=std::hypot(w[k].halfX,w[k].halfY)+1.; for(int i=std::max(0,int((w[k].x-r-x0)/8.));i<=std::min(nx-1,int((w[k].x+r-x0)/8.));i++) for(int j=std::max(0,int((w[k].y-r-y0)/8.));j<=std::min(ny-1,int((w[k].y+r-y0)/8.));j++) at[size_t(j)*size_t(nx)+size_t(i)].push_back(int(k)); } }
    // Somebody so wide, from his knee to his crown. -1: nothing in the way; only the measured walls when `firm`.
    int Hit(double x,double y,double z,double r,bool firm,double from=.45,double to=1.35) const {
        const int i=int((x-x0)/8.),j=int((y-y0)/8.); if(i<0 || j<0 || i>=nx || j>=ny) return -1;
        for(int k:at[size_t(j)*size_t(nx)+size_t(i)]) { const Block& b=w[size_t(k)]; if(b.firm!=firm || b.top<z+from || b.low>z+to) continue; const double a=b.turn.angle,c=std::cos(a),s=std::sin(a),dx=x-b.x,dy=y-b.y; if(std::abs(dx*c+dy*s)<b.halfX+r && std::abs(dy*c-dx*s)<b.halfY+r) return k; }
        return -1; }
};
static void Say(const Net& n,int k) { if(k>=0) { const Block& b=n.w[size_t(k)]; std::printf("      wall at %.1f %.1f, half %.2f x %.2f, from %.2f to %.2f\n",b.x,b.y,b.halfX,b.halfY,b.low,b.top); } }
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for(int town:{wijk::NewTown,wijk::OldTown}) {
        const wijk::Plan& p=wijk::Of(town); double x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9; for(const auto& s:p.streets) for(const Waypoint& q:s.line) { x0=std::min(x0,q.x); y0=std::min(y0,q.y); x1=std::max(x1,q.x); y1=std::max(y1,q.y); }
        const Net net(wijkmuren::Read(x0-60.,y0-60.,x1+60.,y1+60.,true),x0-60.,y0-60.,x1+60.,y1+60.); size_t firm=0; for(const Block& b:net.w) firm+=b.firm; std::printf("== %s: %zu walls, %zu of them measured\n",town==wijk::NewTown?"new city":"old city",net.w.size(),firm);
        // ---- Every alley and every flight of stairs: at each metre somebody can pass somewhere between the houses.
        int ways=0,shut=0,cars=0,lanes=0;
        for(const auto& s:p.streets) { const bool feet=s.steps || s.lane || s.way==wijk::Way::Walk; if(feet) ways++; int here=0; bool said=false;
            for(double r=1.;r<s.Length()-1.;r+=.5) { const Waypoint q=s.At(r); const double yaw=s.Yaw(r),z=q.z+Ground,half=s.half+(feet?0.:-.2);
                if(feet) { bool open=false,was=false; int k=-1; for(double e=-half;e<=half && !open;e+=.25) { const double x=q.x-e*std::sin(yaw),y=q.y+e*std::cos(yaw); if(net.Hit(x,y,z,.28,false)>=0) continue; was=true; const int m=net.Hit(x,y,z,.28,true); if(m<0) open=true; else k=m; }
                    if(was && !open) { here++; if(!said) { said=true; std::printf("  SHUT %s %.1f of %.1f m at %.1f %.1f %.2f\n",s.name,r,s.Length(),q.x,q.y,z); Say(net,k); } } }
                else { lanes++;         // (not on the island of a roundabout: there stands a statue)
                    for(double e:{-half*.5,half*.5}) { const double x=q.x-e*std::sin(yaw),y=q.y+e*std::cos(yaw); bool island_=false; for(const auto& n:p.nodes) island_=island_ || (n.ring>0. && std::hypot(x-n.x,y-n.y)<n.ring+1.); const int k=island_?-1:net.Hit(x,y,z,.9,true,.3,2.6); if(k>=0) { cars++; if(!said) { said=true; std::printf("  IN THE LANE %s %.1f of %.1f m at %.1f %.1f %.2f\n",s.name,r,s.Length(),x,y,z); Say(net,k); } } } } }
            shut+=here>0; }
        std::printf("%s  alleys, stairs and paths: %d, of which shut by a measured wall %d\n",shut?"FAIL":"PASS",ways,shut); bad+=shut>0; std::printf("%s  places in a traffic lane with a measured wall: %d of %d\n",cars?"FAIL":"PASS",cars,lanes*2); bad+=cars>0;
        // ---- The courts: from the street through both ways, and to every spot that his plan leaves free.
        for(const auto& f:p.patches) if(f.kind==wijk::Field::Garden) {
            double a0=1.e9,b0=1.e9,a1=-1.e9,b1=-1.e9; for(const Waypoint& e:f.edge) { a0=std::min(a0,e.x); b0=std::min(b0,e.y); a1=std::max(a1,e.x); b1=std::max(b1,e.y); }
            std::vector<const wijk::Street*> mine; std::vector<Waypoint> doors; for(const auto& s:p.streets) if(s.steps) for(int end:{0,1}) { const Waypoint& in=end?s.line.back():s.line.front(); if(wijk::Inside(f.edge,in.x,in.y)) { mine.push_back(&s); doors.push_back(end?s.line.front():s.line.back()); for(const Waypoint& q:s.line) { a0=std::min(a0,q.x-3.); b0=std::min(b0,q.y-3.); a1=std::max(a1,q.x+3.); b1=std::max(b1,q.y+3.); } } }
            constexpr double S=.25; const int nx=int((a1-a0)/S)+2,ny=int((b1-b0)/S)+2; std::vector<uint8_t> free(size_t(nx)*size_t(ny),0);        // 1: free without the measured walls, 2: and with them
            const auto z=[](double x,double y) { return Surface(x,y); };
            for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) { const Waypoint q{a0+i*S,b0+j*S,0.}; bool in=wijk::Inside(f.edge,q.x,q.y); for(const auto* s:mine) in=in || Off(q,s->line)<s->half; if(!in) continue; const double h=z(q.x,q.y); if(net.Hit(q.x,q.y,h,.28,false)>=0) continue; free[size_t(j)*size_t(nx)+size_t(i)]=net.Hit(q.x,q.y,h,.28,true)>=0?1:2; }
            const auto fill=[&](const Waypoint& from,int least) { std::vector<uint8_t> seen(free.size(),0); std::deque<int> todo; for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) if(std::hypot(a0+i*S-from.x,b0+j*S-from.y)<2.5) { const int c=j*nx+i; if(free[size_t(c)]>=least) { seen[size_t(c)]=1; todo.push_back(c); } }
                while(!todo.empty()) { const int c=todo.front(); todo.pop_front(); const int i=c%nx,j=c/nx; for(int d=0;d<4;d++) { const int u=i+(d==0)-(d==1),v=j+(d==2)-(d==3); if(u<0 || v<0 || u>=nx || v>=ny) continue; const int e=v*nx+u; if(free[size_t(e)]<least || seen[size_t(e)] || std::abs(z(a0+u*S,b0+v*S)-z(a0+i*S,b0+j*S))>.45) continue; seen[size_t(e)]=1; todo.push_back(e); } }
                return seen; };
            if(doors.empty()) continue;
            const auto old=fill(doors[0],1),now=fill(doors[0],2); long was=0,filled=0,cut=0; std::vector<int> lost; for(size_t c=0;c<free.size();c++) { was+=old[c]; filled+=old[c] && free[c]==1; if(old[c] && free[c]==2 && !now[c]) { cut++; lost.push_back(int(c)); } }
            bool through=true; for(const Waypoint& d:doors) { bool there=false,before=false; for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) if(std::hypot(a0+i*S-d.x,b0+j*S-d.y)<2.5) { there=there || now[size_t(j*nx+i)]; before=before || old[size_t(j*nx+i)]; } if(!there) { through=false; std::printf("  %s: the way out at %.1f %.1f is not reached%s\n",f.name,d.x,d.y,before?"":", nor without the measured walls"); } }
            const bool good=through && cut<48; bad+=!good; std::printf("%s  %s at %.0f %.0f: %.0f m2 to walk on, %.0f m2 now solid, %.1f m2 free but cut off\n",good?"PASS":"FAIL",f.name,f.x,f.y,double(was)*S*S,double(filled)*S*S,double(cut)*S*S);
            // Where the pieces lie that he cannot come to any more.
            std::vector<uint8_t> done(free.size(),0); int many=0; for(int c:lost) { if(done[size_t(c)]) continue; std::deque<int> todo{c}; done[size_t(c)]=1; double sx=0.,sy=0.; int n=0; while(!todo.empty()) { const int e=todo.front(); todo.pop_front(); const int i=e%nx,j=e/nx; sx+=a0+i*S; sy+=b0+j*S; n++; for(int d=0;d<4;d++) { const int u=i+(d==0)-(d==1),v=j+(d==2)-(d==3); if(u<0 || v<0 || u>=nx || v>=ny) continue; const int g=v*nx+u; if(done[size_t(g)] || !old[size_t(g)] || free[size_t(g)]!=2 || now[size_t(g)]) continue; done[size_t(g)]=1; todo.push_back(g); } }
                if(n>=12 && many++<6) std::printf("      cut off: %.1f m2 round %.1f %.1f\n",n*S*S,sx/n,sy/n); }
        }
    }
    std::printf(bad?"STADMUREN: %d WRONG\n":"STADMUREN PASS\n",bad); return bad?1:0;
}
