// The zip lines from giraffe to giraffe: free of every roof, tree and railway, not too steep, no line through another, room for every garden; the bells and who won.
// kabel maak: looks for the best round through both cities and writes Source/Eiland/IslandKabelPlan.inl. kabel lijst / film: pictures and films. g++ as in toets.mk.
#include "IslandHof.h"
#include "IslandSim.h"
#include "IslandRail.h"
#include "IslandCityFloor.h"
#include "IslandHamletSpel.h"
#include "IslandKabel.h"
#include <array>
#include <functional>
#include "IslandFlank.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#define TCHAR char
#define TEXT(x) x
#include "IslandGevelVorm.inl"
#include "IslandGevelBlind.inl"
#include "IslandGevelSwap.inl"
using namespace island;
namespace
{
constexpr double Pi=3.14159265358979323846,WalkTop=.15;
struct Slab { double x,y,c,s,u,v,low,top; };                     // a box: its middle, its direction, half its length and width
struct Town
{
    std::vector<Slab> all; std::map<std::pair<int,int>,std::vector<int>> grid;
    void Add(const Slab& b) { const double r=std::hypot(b.u,b.v); for(int x=int(std::floor((b.x-r)/8.));x<=int(std::floor((b.x+r)/8.));x++) for(int y=int(std::floor((b.y-r)/8.));y<=int(std::floor((b.y+r)/8.));y++) grid[{x,y}].push_back(int(all.size())); all.push_back(b); }
    bool Solid(double x,double y,double z) const {
        const auto it=grid.find({int(std::floor(x/8.)),int(std::floor(y/8.))}); if(it==grid.end()) return false;
        for(int k:it->second) { const Slab& b=all[size_t(k)]; const double dx=x-b.x,dy=y-b.y; if(z>b.low && z<b.top && std::abs(dx*b.c+dy*b.s)<b.u && std::abs(dy*b.c-dx*b.s)<b.v) return true; }
        return false; }
};
}

double Tall(const char* id) { static std::map<std::string,double> had; const auto it=had.find(id); if(it!=had.end()) return it->second; double z=-1.; const std::string f=std::string("Art/Gevel/stats/")+id+".json"; if(FILE* h=std::fopen(f.c_str(),"r")) { char b[4096]; const size_t n=std::fread(b,1,sizeof b-1,h); b[n]=0; std::fclose(h); if(const char* q=std::strstr(b,"\"box\"")) { double v[6]; q=std::strchr(q,'['); for(int k=0;q && k<6;k++) { v[k]=std::strtod(q+1,const_cast<char**>(&q)); } z=v[5]; } } return had[id]=z; }

// Everything that stands in a city, as boxes above 0.
void Build(int which,Town& T)
{
        const auto& lots=wijk::Lots(which);
        const auto housed=[&](double x,double y) { for(const auto& l:lots) { if(l.kind==wijk::Build::Gate || std::hypot(l.x-x,l.y-y)>60.) continue; const double c=std::cos(l.yaw),s=std::sin(l.yaw),dx=x-(l.x-c*l.depth*.5),dy=y-(l.y-s*l.depth*.5); if(std::abs(dx*c+dy*s)<l.depth*.5 && std::abs(dy*c-dx*s)<l.front*.5) return true; } return false; };
        // What stands on every lot, in the order of the game.
        std::vector<gevel::FTaken> taken; std::vector<const gevel::FShape*> stands; std::map<std::string,int> kinds;
        for(const auto& l:lots) {
            const gevel::FShape* shape=nullptr;
            if(l.kind!=wijk::Build::Gate && l.kind!=wijk::Build::Mark) { const double mx=l.x-std::cos(l.yaw)*l.depth*.5,my=l.y-std::sin(l.yaw)*l.depth*.5; 
                double yard=0.; for(bool room=true;room && yard<3.7;) {
                    for(double e:{-.45,0.,.45}) {
                        const double c=std::cos(l.yaw),s=std::sin(l.yaw),x=l.x-c*(l.depth+yard+.5)-s*e*l.front,y=l.y-s*(l.depth+yard+.5)+c*e*l.front;
                        room=room && !housed(x,y);
                        for(const auto& w:wijk::Of(which).streets) if(x>w.x0-9. && x<w.x1+9. && y>w.y0-9. && y<w.y1+9.) for(const auto& p:w.line) room=room && std::hypot(p.x-x,p.y-y)>w.half+w.walk;
                    }
                    if(room) yard+=.5; }
                shape=gevel::Pick(l.name,l.front,l.depth,mx,my,taken,yard); if(shape) taken.push_back({shape,mx,my}); }
            if(!shape && !std::strncmp(l.name,"gevel/",6)) for(const auto& s:gevel::Shapes) if(!std::strcmp(s.Id,l.name+6)) shape=&s;
            stands.push_back(shape); if(shape) kinds[shape->Id]++;
        }
        size_t nth=0;
        for(const auto& l:lots) {
            const gevel::FShape* shape=stands[nth++];
            const double ox=std::cos(l.yaw),oy=std::sin(l.yaw),sx=oy,sy=-ox,z=l.z+WalkTop;
            if(l.kind==wijk::Build::Row && !shape) {                                 // a house of the kit: wijk dresses its side walls himself (IslandCityWalls.cpp)
                const double tall=4.7+3.3*l.storeys; T.Add({l.x-ox*l.depth*.5,l.y-oy*l.depth*.5,ox,oy,l.depth*.5,l.front*.5,-99.,z+tall+1.5});
                continue;
            }
            if(!shape) { if(l.kind!=wijk::Build::Gate) T.Add({l.x-ox*l.depth*.5,l.y-oy*l.depth*.5,ox,oy,l.depth*.5,l.front*.5,-99.,z+(l.kind==wijk::Build::Tower?40.:9.)}); continue; }
            if(const double h=Tall(shape->Id); h>0.) T.Add({l.x-ox*shape->Deep*.5,l.y-oy*shape->Deep*.5,ox,oy,shape->Deep*.5+.6,shape->Front*.5+.3,-99.,z+h});
            if(!std::strcmp(shape->Id,"Naald")) if(false) std::printf("NAALD at (%.1f %.1f) z %.1f yaw %.3f\n",l.x,l.y,z,l.yaw);
            for(int k=0;k<shape->NumBoxes;k++) { const auto& b=shape->Boxes[k]; const double x=(b.X0+b.X1)*.5,y=(b.Y0+b.Y1)*.5; T.Add({l.x+sx*x+ox*y,l.y+sy*x+oy*y,ox,oy,(b.Y1-b.Y0)*.5,(b.X1-b.X0)*.5,b.Low>0.f || (b.bDeck && b.Low<0.f)?z+b.Low:-99.,z+b.Top}); }
        }

        for(const auto& p:RailLine()) T.Add({p.x,p.y,1.,0.,4.,4.,-99.,p.z+9.-Ground});
        for(auto& b:T.all) { b.top+=Ground; b.low+=Ground; }
}
double Top(const Town& T,double x,double y) { double z=Terrain(x,y)+5.5; const auto it=T.grid.find({int(std::floor(x/8.)),int(std::floor(y/8.))}); if(it!=T.grid.end()) for(int k:it->second) { const Slab& b=T.all[size_t(k)]; const double dx=x-b.x,dy=y-b.y; if(std::abs(dx*b.c+dy*b.s)<b.u+1. && std::abs(dy*b.c-dx*b.s)<b.v+1.) z=std::max(z,b.top); } return z; }
struct Node { double x,y,z; bool own; };                    // own: a place of its own among the houses, not one of the gardens
constexpr double Need=4.4,Bend=.84,Back=2.78,Apart=112.;     // so much air under his feet; so sharp a turn at least, for behind every giraffe goes its lift, and not right back; so far apart
struct Net
{
    std::vector<Node> at; std::vector<std::vector<double>> far;
    double Turn(size_t a,size_t b,size_t c) const { return std::abs(std::remainder(std::atan2(at[c].y-at[b].y,at[c].x-at[b].x)-std::atan2(at[b].y-at[a].y,at[b].x-at[a].x),2.*Pi)); }
    bool Turns(size_t a,size_t b,size_t c) const { const double w=Turn(a,b,c); return w>Bend && w<Back; }
    bool Cross(size_t a,size_t b,size_t c,size_t d) const { if(a==c||a==d||b==c||b==d) return false; const auto s=[&](size_t p,size_t q,size_t r) { return (at[q].x-at[p].x)*(at[r].y-at[p].y)-(at[q].y-at[p].y)*(at[r].x-at[p].x)>0.; }; return s(a,b,c)!=s(a,b,d) && s(c,d,a)!=s(c,d,b); }
};
// The least air under him on the way from a to b; skip: metres at both ends that do not count.
double Air(const Town& T,double ax,double ay,double az,double bx,double by,double bz,double skip0,double skip1,double enough=Need)
{
    const double len=std::hypot(bx-ax,by-ay),dx=(bx-ax)/len,dy=(by-ay)/len,sag=std::min(9.,.011*len); double least=1.e9;
    for(double s=skip0;s<len-skip1 && least>enough;s+=1.5) { const double t=s/len,z=az+(bz-az)*t-4.*sag*t*(1.-t); for(double e:{-2.6,-1.3,0.,1.3,2.6}) least=std::min(least,z-Top(T,ax+dx*s-dy*e,ay+dy*s+dx*e)); }
    return least;
}
void Tie(const Town& T,Net& n,double from,double to)
{
    const size_t N=n.at.size(); n.far.assign(N,std::vector<double>(N,0.));
    for(size_t i=0;i<N;i++) for(size_t j=0;j<N;j++) { const Node &a=n.at[i],&b=n.at[j]; const double len=std::hypot(a.x-b.x,a.y-b.y); if(i==j || len<from || len>to) continue; const double fall=(a.z+kabel::Crown-b.z-kabel::Back)/len; if(fall<.014 || fall>.17) continue;
        if(Air(T,a.x,a.y,a.z+kabel::Crown,b.x,b.y,b.z+kabel::Back,13.6,13.6)>Need) n.far[i][j]=len; }
}
double Lawn(double x,double y,double& slope) { double lo=1e9,hi=-1e9; for(int k=0;k<24;k++) for(double f:{0.,.5,.8,1.}) { const double z=Terrain(x+std::cos(k*Pi/12)*kabel::Half*1.02*f,y+std::sin(k*Pi/12)*kabel::Half*1.02*f)-Ground; lo=std::min(lo,z); hi=std::max(hi,z); } slope=hi-lo; return Ground+hi+.14; }
// The longest round of `size` through the net, no line through another; comes: at one of its places (and with the next one after it) this has to hold.
std::vector<size_t> Round(const Net& n,size_t size,double longest,const std::function<bool(size_t,size_t)>& comes={})
{
    std::vector<size_t> path,most; double best=0.; const size_t N=n.at.size();
    const std::function<void(double)> go=[&](double sum) { const size_t last=path.back(),first=path.front();
        if(path.size()==size) { const double d=n.far[last][first]; if(d<=0. || sum+d<=best || !n.Turns(path[size-2],last,first) || !n.Turns(last,first,path[1])) return; for(size_t k=1;k+2<size;k++) if(n.Cross(last,first,path[k],path[k+1])) return; bool any=!comes; for(size_t k=0;k<size && !any;k++) any=comes(path[k],path[(k+1)%size]); if(any) { best=sum+d; most=path; } return; }
        for(size_t j=0;j<N;j++) { const double d=n.far[last][j]; if(d<=0. || sum+d+longest*double(size-path.size())<=best || std::find(path.begin(),path.end(),j)!=path.end() || (path.size()>1 && !n.Turns(path[path.size()-2],last,j))) continue; bool close=false; for(size_t k:path) close=close || std::hypot(n.at[k].x-n.at[j].x,n.at[k].y-n.at[j].y)<Apart; if(close) continue;
            bool x=false; for(size_t k=0;k+2<path.size() && !x;k++) x=n.Cross(last,j,path[k],path[k+1]); if(x) continue; path.push_back(j); go(sum+d); path.pop_back(); } };
    for(size_t i=0;i<N;i++) { path={i}; go(0.); }
    return most;
}
struct Pole { int town; double x,y,yaw; int to; double inx,iny; };
std::vector<std::pair<double,double>> Shut;                // where nobody gets to one of its openings
bool Open(double x,double y) { for(const auto& [a,b]:Shut) if(std::hypot(a-x,b-y)<1.) return false; return true; }
int Make()
{
    std::vector<Pole> poles; std::vector<std::array<double,3>> lands; int needle=-1; double nx=0.,ny=0.,nz=0.;
    {   // ---- The new city: one round, and the long pair from the needle into it.
        Town T; Build(wijk::NewTown,T); Net n; for(const auto& g:hof::Places()) if(g.town==wijk::NewTown && Open(g.mx,g.my) && hof::Reached(g.town,g.mx,g.my,kabel::Half)) n.at.push_back({g.mx,g.my,g.z,false}); Tie(T,n,150.,385.); const size_t N=n.at.size(); int free_=0; for(auto& r:n.far) for(double d:r) free_+=d>0.; std::printf("new city: %zu gardens, %d free lines\n",N,free_);
        const wijk::Lot* l=nullptr; for(const auto& each:wijk::Lots(wijk::NewTown)) if(!std::strcmp(each.name,"gevel/Naald")) l=&each;
        std::vector<char> must(N,0); std::vector<double> way(N,0.); if(l) { nx=l->x-std::cos(l->yaw)*8.65; ny=l->y-std::sin(l->yaw)*8.65; nz=Ground+l->z+.15+143.65; for(size_t j=0;j<N;j++) { const auto& g=n.at[j]; const double len=std::hypot(g.x-nx,g.y-ny),off=std::abs(std::remainder(std::atan2(g.y-ny,g.x-nx)-l->yaw,2.*Pi)); if(len<450. || len>950. || off>.22) continue; const double a=Air(T,nx,ny,nz,g.x,g.y,g.z+kabel::Back,14.,13.6); if(a>Need) { must[j]=1; way[j]=len; std::printf("  the needle can go to (%.0f %.0f): %.0f m, air %.1f\n",g.x,g.y,len,a); } } }
        const auto lands_=[&](size_t k,size_t next) { if(!must[k]) return false; const Node &b=n.at[k],&c=n.at[next]; return std::abs(std::remainder(std::atan2(c.y-b.y,c.x-b.x)-std::atan2(b.y-ny,b.x-nx),2.*Pi))>Bend; };
        std::vector<size_t> best; for(size_t size:{7u,6u,5u,4u}) { best=Round(n,size,385.,lands_); if(!best.empty()) break; } if(best.empty()) { std::puts("no round in the new city"); return 1; }
        const int first=int(poles.size()); for(size_t k=0;k<best.size();k++) { const Node &a=n.at[best[k]],&b=n.at[best[(k+1)%best.size()]],&c=n.at[best[(k+best.size()-1)%best.size()]]; poles.push_back({0,a.x,a.y,std::atan2(a.y-b.y,a.x-b.x),first+int((k+1)%best.size()),c.x,c.y}); }
        double most=0.; for(size_t k=0;k<best.size();k++) if(must[best[k]]) { const Node& b=n.at[best[k]]; const Node& c=n.at[best[(k+1)%best.size()]]; const double turn=std::abs(std::remainder(std::atan2(c.y-b.y,c.x-b.x)-std::atan2(b.y-ny,b.x-nx),2.*Pi)); if(turn>Bend && way[best[k]]>most) { most=way[best[k]]; needle=first+int(k); } }
    }
    {   // ---- The old city: from the hill down to the harbour, and a small round there.
        Town T; Build(wijk::OldTown,T); Net n; const wijk::Plan& plan=wijk::Of(wijk::OldTown); for(const auto& g:hof::Places()) if(g.town==wijk::OldTown && Open(g.mx,g.my) && hof::Reached(g.town,g.mx,g.my,kabel::Half)) n.at.push_back({g.mx,g.my,g.z,false});
        for(const auto& o:wijk::Openings(wijk::OldTown)) { if(o.r<9.6 || o.park) continue; double slope; const double z=Lawn(o.x,o.y,slope); if(slope>3.6) continue; bool near=false; for(const Node& a:n.at) near=near || std::hypot(a.x-o.x,a.y-o.y)<(a.own?16.:40.); if(!near && wijk::Clear(plan,o.x,o.y,60.)<34. && Open(o.x,o.y) && hof::Reached(wijk::OldTown,o.x,o.y,kabel::Half)) n.at.push_back({o.x,o.y,z,true}); }
        Tie(T,n,110.,560.); const size_t N=n.at.size(); int free_=0; for(auto& r:n.far) for(double d:r) free_+=d>0.; std::printf("old city: %zu places, %d free lines\n",N,free_);
        // Chains from the hill: the higher it begins and the longer, the better; best of all when it ends in a round.
        std::vector<size_t> ring; for(size_t size:{4u,3u}) { ring=Round(n,size,560.); if(!ring.empty()) break; }
        std::printf("  round of %zu:",ring.size()); for(size_t k:ring) std::printf(" (%.0f %.0f z %.0f)",n.at[k].x,n.at[k].y,n.at[k].z); std::puts("");
        std::vector<size_t> path,chain; double best=0.; const auto in=[&](size_t k) { return std::find(ring.begin(),ring.end(),k)!=ring.end(); };
        const std::function<void(double)> go=[&](double sum) { const size_t last=path.back(); if(path.size()>1) { bool ends=false; if(in(last)) { const size_t p=size_t(std::find(ring.begin(),ring.end(),last)-ring.begin()); ends=n.Turns(path[path.size()-2],last,ring[(p+1)%ring.size()]); } const double score=sum+(n.at[path[0]].z)*6.+(ends?300.:0.); if(score>best && (ends || !in(last))) { best=score; chain=path; } if(in(last)) return; }
            if(path.size()>4) return;
            for(size_t j=0;j<N;j++) if(n.far[last][j]>0. && n.at[j].z<n.at[last].z-2. && std::find(path.begin(),path.end(),j)==path.end() && (path.size()<2 || n.Turns(path[path.size()-2],last,j))) { bool close=false; for(size_t k:path) close=close || std::hypot(n.at[k].x-n.at[j].x,n.at[k].y-n.at[j].y)<Apart; for(size_t k:ring) close=close || (k!=j && std::hypot(n.at[k].x-n.at[j].x,n.at[k].y-n.at[j].y)<Apart); if(close) continue; path.push_back(j); go(sum+n.far[last][j]); path.pop_back(); } };
        for(size_t i=0;i<N;i++) if(n.at[i].z>30. && !in(i)) { path={i}; go(0.); }
        std::printf("  chain:"); for(size_t k:chain) std::printf(" (%.0f %.0f z %.0f)",n.at[k].x,n.at[k].y,n.at[k].z); std::puts("");
        const int first=int(poles.size()); for(size_t k=0;k<ring.size();k++) { const Node &a=n.at[ring[k]],&b=n.at[ring[(k+1)%ring.size()]],&c=n.at[ring[(k+ring.size()-1)%ring.size()]]; poles.push_back({1,a.x,a.y,std::atan2(a.y-b.y,a.x-b.x),first+int((k+1)%ring.size()),c.x,c.y}); }
        for(size_t k=0;k<chain.size();k++) { const Node& a=n.at[chain[k]]; if(in(chain[k])) break; Pole p{1,a.x,a.y,0.,-1,0.,0.}; if(k) { p.inx=n.at[chain[k-1]].x; p.iny=n.at[chain[k-1]].y; }
            if(k+1<chain.size()) { const Node& b=n.at[chain[k+1]]; p.yaw=std::atan2(a.y-b.y,a.x-b.x); p.to=in(chain[k+1])?first+int(std::find(ring.begin(),ring.end(),chain[k+1])-ring.begin()):int(poles.size())+1; }
            else {      // the last one: down to open ground
                double most=0.,lx=0.,ly=0.; for(int d=0;d<72;d++) for(double len=85.;len<230.;len+=5.) { const double w=d*Pi/36,x=a.x+std::cos(w)*len,y=a.y+std::sin(w)*len,z=Terrain(x,y)-Ground; if(k && std::abs(std::remainder(w-std::atan2(a.y-p.iny,a.x-p.inx),2.*Pi))<Bend) continue; if(z<.5 || wijk::Clear(plan,x,y,60.)<6. || hof::Taken(x,y,6.)) continue; double lo=z,hi=z; for(int e=0;e<12;e++) for(double r:{3.,6.}) { const double q=Terrain(x+std::cos(e*Pi/6)*r,y+std::sin(e*Pi/6)*r)-Ground; lo=std::min(lo,q); hi=std::max(hi,q); if(Top(T,x+std::cos(e*Pi/6)*r,y+std::sin(e*Pi/6)*r)>Ground+q+5.6) hi=99.; } if(hi-lo>1.1) continue;
                    if(Air(T,a.x,a.y,a.z+kabel::Crown,x,y,Ground+z,13.6,46.,1.)>1. && len>most) { most=len; lx=x; ly=y; } }
                if(most>0.) { p.yaw=std::atan2(a.y-ly,a.x-lx); lands.push_back({double(poles.size()),lx,ly}); } else { std::puts("  no landing"); p.to=-9; } }
            poles.push_back(p); }
    }
    { const size_t was=Shut.size(); for(const Pole& p:poles) if(!hof::Reached(p.town,p.x,p.y,kabel::Half,&p.yaw)) { std::printf("nobody gets to (%.0f %.0f)\n",p.x,p.y); Shut.push_back({p.x,p.y}); } if(Shut.size()>was && was<40) return Make(); }
    FILE* f=std::fopen("Source/Eiland/IslandKabelPlan.inl","w"); if(!f) return 1;
    std::fprintf(f,"// Written by Tests/Kabel.cpp (obj/kabel maak). Do not edit.\nstruct Paal { int town; double x,y,yaw; bool mirror; int to; };        // to: the next one, -1: down to the landing\nconstexpr Paal Palen[]={\n");
    // Its slide begins beside the lift on its right; where the cable comes in from there, its mirror image stands.
    for(size_t i=0;i<poles.size();i++) { const Pole& p=poles[i]; std::vector<std::pair<double,double>> from; for(const Pole& q:poles) if(q.to==int(i)) from.push_back({q.x-p.x,q.y-p.y}); if(needle==int(i)) from.push_back({nx-p.x,ny-p.y});
        const double ox=std::cos(p.yaw),oy=std::sin(p.yaw); double room[2]={9.,9.}; for(const auto& [dx,dy]:from) { const double a=std::atan2(dx*ox+dy*oy,dx*oy-dy*ox); for(int m:{0,1}) room[m]=std::min(room[m],std::abs(std::remainder(a-(m?Pi-.908:.908),2.*Pi))); } const bool mirror=room[1]>room[0]+.05; std::fprintf(f,"    {%d,%.2f,%.2f,%.4f,%s,%d},\n",p.town,p.x,p.y,p.yaw,mirror?"true":"false",p.to); }
    std::fprintf(f,"};\nstruct Neer { int from; double x,y; };                                 // where a round ends on the ground\nconstexpr Neer Landings[]={"); for(auto& l:lands) std::fprintf(f,"{%d,%.2f,%.2f},",int(l[0]),l[1],l[2]); std::fprintf(f,"{-9,0.,0.}};\nconstexpr int Needle=%d;                                               // to which one the long pair goes\n",needle); std::fclose(f); std::printf("written: %zu giraffes, needle to %d, %zu landings\n",poles.size(),needle,lands.size()); return 0;
}
int main(int argc,char** argv)
{
    if(argc>1 && !std::strcmp(argv[1],"maak")) return Make();
    int bad=0; const auto need=[&](bool ok,const char* f,auto... a) { if(!ok) { std::printf("  FAIL "); std::printf(f,a...); std::puts(""); bad++; } };
    const auto posts=kabel::Posts(); const auto lines=kabel::Lines();
    if(argc>1 && (!std::strcmp(argv[1],"lijst") || !std::strcmp(argv[1],"film"))) {
        const bool film=argv[1][0]=='f'; const auto up=[&](double x,double y,double z) { return z-Terrain(x,y); };
        if(film) for(const auto& l:lines) { const auto& a=l.path[1].front(); std::printf("kabel-%02d,%d,0,,,,,,,,,atx=%.2f,aty=%.2f,atz=%.2f,yaw=%.3f,alone=1,act=0 go 1,from=0.3,n=%d,every=%d\n",int(&l-lines.data()),(&l-lines.data())%5==4?22:13,a.x-l.dx*2.3,a.y-l.dy*2.3,a.z,std::atan2(l.dy,l.dx),24,int(std::lround((l.length/l.speed+4.)*60./24.))); }
        else for(int which=0;which<2;which++) { Town T; Build(which,T); const wijk::Plan& plan=wijk::Of(which); for(size_t i=0;i<posts.size();i++) { const auto& p=posts[i]; if(p.town!=which) continue; for(double r:{26.,60.}) {
            // From the street, where no tree stands, with as much of the giraffe in sight as there is.
            double most=-1.,x=p.x+std::cos(p.yaw)*r,y=p.y+std::sin(p.yaw)*r; for(int k=0;k<48;k++) for(double d=r*.8;d<r*1.5;d+=3.) { const double a=k*Pi/24.,u=p.x+std::cos(a)*d,v=p.y+std::sin(a)*d,eye=Terrain(u,v)+2.2; if(wijk::Clear(plan,u,v,60.)>-2.) continue; double seen=0.;
                for(double high=1.;high<18.;high+=2.) { bool open=true; for(double t=1.;t<d-kabel::Half && open;t+=1.) open=!T.Solid(u+(p.x-u)*t/d,v+(p.y-v)*t/d,eye+(p.z+high-eye)*t/d); seen+=open; } seen+=.6*std::cos(a-p.yaw)-std::abs(d-r)*.02; if(seen>most) { most=seen; x=u; y=v; } } std::printf("k-giraf%zu%s,%d,0,%.1f,%.1f,2.2,%.1f,%.1f,%.1f,,3\n",i,r<30.?"":"-ver",i%4==3 && r<30.?22:14,x,y,p.x,p.y,up(p.x,p.y,p.z)+(r<30.?11.:9.)); } } }
        if(film) for(size_t i:{size_t(0),size_t(8)}) { const auto& p=posts[i]; const double ox=std::cos(p.yaw),oy=std::sin(p.yaw); std::printf("giraflift-%zu,13,0,,,,,,,,,atx=%.2f,aty=%.2f,atz=%.2f,yaw=%.3f,alone=1,act=0 go .6;3 go 0;14 go .6;17 go 0,from=0.3,n=20,every=60\n",i,p.x+ox*8.1,p.y+oy*8.1,p.z+.1,std::atan2(-oy,-ox)); }
        if(!film) for(size_t i=0;i<lines.size();i+=(i==12?3:4)) { const auto& l=lines[i]; const char* hour=i==8?"18":"14";
            const auto see=[&](const char* kind,const Waypoint& c,const Waypoint& t) { std::printf("k-lijn%zu-%s,%s,0,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,,3\n",i,kind,hour,c.x,c.y,up(c.x,c.y,c.z),t.x,t.y,up(t.x,t.y,t.z)); };
            const Waypoint a=l.path[0].front(),e=l.path[0].back(),m=kabel::At(int(i),0,l.length*.4),n=kabel::At(int(i),0,l.length*.4+30.);
            see("start",{a.x-l.dx*4.2-l.dy*.9,a.y-l.dy*4.2+l.dx*.9,a.z+2.1},{a.x+l.dx*40.,a.y+l.dy*40.,a.z-1.}); see("onderweg",{m.x-l.dx*7.-l.dy*3.,m.y-l.dy*7.+l.dx*3.,m.z+3.2},{n.x,n.y,n.z+.5}); see("aankomst",{e.x-l.dx*17.+l.dy*5.,e.y-l.dy*17.-l.dx*5.,e.z+4.},{e.x+l.dx*3.,e.y+l.dy*3.,e.z+2.}); }
        return 0;
    }
    for(int which=0;which<2;which++) {
        Town T; Build(which,T); const wijk::Plan& plan=wijk::Of(which);
        for(const auto& g:hof::Gardens()) if(g.town==which && std::strncmp(g.model,"gevel/HofGiraf",14)) if(const double h=Tall(g.model+6); h>0.) T.Add({g.mx,g.my,1.,0.,g.r*.9,g.r*.9,-99.,g.z+h});
        for(size_t i=0;i<posts.size();i++) { const auto& p=posts[i]; if(p.town!=which) continue; double slope; Lawn(p.x,p.y,slope); need(slope<3.7,"giraffe %zu stands on ground that falls %.1f m",i,slope); need(wijk::Clear(plan,p.x,p.y,60.)>kabel::Half,"giraffe %zu stands on a street",i);
            for(int k=0;k<24;k++) for(double r:{4.,kabel::Half}) { const double x=p.x+std::cos(k*Pi/12)*r,y=p.y+std::sin(k*Pi/12)*r; if(T.Solid(x,y,p.z+1.5)) { need(false,"giraffe %zu stands in a building at (%.1f %.1f)",i,x,y); for(const Slab& b:T.all) if(std::abs((x-b.x)*b.c+(y-b.y)*b.s)<b.u && std::abs((y-b.y)*b.c-(x-b.x)*b.s)<b.v) std::printf("    at (%.1f %.1f) %.1f x %.1f, %.1f to %.1f, he stands at %.1f\n",b.x,b.y,b.u*2,b.v*2,b.low,b.top,p.z); k=99; break; } }
            bool there=false; for(const auto& g:hof::Gardens()) there=there || (std::hypot(g.mx-p.x,g.my-p.y)<.01 && !std::strncmp(g.model,"gevel/HofGiraf",14)); need(there,"giraffe %zu has no garden",i); bool way=false; for(const auto& w:hof::Ways()) { const auto& g=hof::Gardens()[size_t(w.garden)]; way=way || std::hypot(g.mx-p.x,g.my-p.y)<.01; } need(way,"giraffe %zu has no path from the street",i); }
        for(size_t i=0;i<lines.size();i++) { const auto& l=lines[i]; const auto& end=posts[size_t(l.to>=0?l.to:l.from)]; if(end.town!=which) continue;
            double least=1.e9,steep=0.; for(int e:{0,1}) for(size_t k=1;k<l.path[e].size()-(l.to>=0?2:0);k++) { const auto &a=l.path[e][k-1],&b=l.path[e][k]; const double len=std::hypot(b.x-a.x,b.y-a.y); steep=std::max(steep,(a.z-b.z)/len); for(double t=0.;t<1.;t+=.2) { const double x=a.x+(b.x-a.x)*t,y=a.y+(b.y-a.y)*t,z=a.z+(b.z-a.z)*t,s=(double(k-1)+t)/double(l.path[e].size()-1)*l.length; if(s<12. || s>l.length-(l.to<0?50.:11.)) continue; for(double u:{-1.3,0.,1.3}) least=std::min(least,z-Top(T,x-l.dy*u,y+l.dx*u)); } }
            need(least>(l.to<0?1.:3.9),"line %zu: only %.1f m of air",i,least); need(steep<.36,"line %zu is too steep: %.2f",i,steep); double at=1.; if(l.to>=0) { const auto& p=posts[size_t(l.to)]; const double x=-l.dx*std::sin(p.yaw)+l.dy*std::cos(p.yaw),y=-l.dx*std::cos(p.yaw)-l.dy*std::sin(p.yaw); at=std::abs(std::remainder(std::atan2(y,x)-Pi*.5,2.*Pi)); need(at>.82,"line %zu comes in where the lift goes (%.2f)",i,at); const double q=std::abs(std::remainder(std::atan2(y,x)-(p.mirror?Pi-.908:.908),2.*Pi)); need(q>.40,"line %zu comes in where the slide begins (%.2f)",i,q); }
            std::printf("line %zu: %d -> %d, %.0f m, %.0f s, falls %.0f m, steepest %.2f, air %.1f\n",i,l.from,l.to,l.length,l.length/l.speed,l.path[0].front().z-l.path[0].back().z,steep,least); }
    }
    for(size_t i=0;i<lines.size();i++) for(size_t j=0;j<i;j++) for(int e:{0,1}) for(int f:{0,1}) { const auto &p=lines[i].path[e],&q=lines[j].path[f]; double least=1.e9; for(size_t a=1;a+1<p.size();a++) for(double t=0.;t<1.;t+=.125) { const Waypoint w=kabel::At(int(i),e,(double(a)+t)/double(p.size()-1)*lines[i].length); for(size_t b=1;b+1<q.size();b++) { const auto &u=q[b],&v=q[b+1]; const double dx=v.x-u.x,dy=v.y-u.y,s=std::clamp(((w.x-u.x)*dx+(w.y-u.y)*dy)/(dx*dx+dy*dy),0.,1.); least=std::min(least,std::max(std::hypot(w.x-u.x-dx*s,w.y-u.y-dy*s)/1.5,std::abs(w.z-u.z-(v.z-u.z)*s)/3.9)); } } need(least>1. || (lines[i].to==lines[j].to && least>.3),"line %zu goes through line %zu (%.2f)",i,j,least); }
    // Rails: closed but for the openings; nobody steps off where nothing begins.
    { const auto rails=kabel::Rails(); double wide=0.; for(const auto& r:rails) { wide=std::max(wide,r.wide); need(r.wide>.2 && r.wide<1.5,"a rail of %.2f",r.wide); } std::printf("%zu rails, the widest %.2f\n",rails.size(),wide); }
    // Two who race: they go together, one is faster; the bells say who won. And a child alone does the whole round.
    {
        kabel::Flights f; std::vector<kabel::News> news; int first=0,second=0,in=0,off=0,round=0; const auto& l=lines[0]; double a=0.,b=0.; const double dt=1./60;
        for(int k=0;k<60*90;k++) { hamlet::Hand h[2]; const auto put=[&](int n,double& s,double v,int side) { const bool rides=s<l.length; s+=v*dt; const Waypoint w=kabel::At(0,side,std::min(s,l.length)); h[n].x=w.x+(rides?0.:l.dx*1.6); h[n].y=w.y+(rides?0.:l.dy*1.6); h[n].z=w.z; h[n].vx=rides?l.dx*v:0.; h[n].vy=rides?l.dy*v:0.; h[n].who=n; }; put(0,a,14.2,1); put(1,b,13.1,0); news.clear(); f.Step(dt,h,news); for(const auto& e:news) { off+=e.what==kabel::What::Off; in+=e.what==kabel::What::In; if(e.what==kabel::What::First) { first++; need(e.own,"the wrong one won"); } if(e.what==kabel::What::Second) { second++; need(!e.own,"the wrong one came second"); } } }
        need(off==2 && in==2 && first==1 && second==1,"a race: %d off, %d in, %d first, %d second",off,in,first,second);
        kabel::Flights g; int bells=0; for(size_t i=0;i<lines.size();i++) { for(double s=0.;s<lines[i].length+30.;s+=.25) { hamlet::Hand h; const Waypoint w=kabel::At(int(i),0,s); const bool rides=s<lines[i].length; h.x=w.x+(rides?0.:lines[i].dx*2.); h.y=w.y+(rides?0.:lines[i].dy*2.); h.z=w.z; h.vx=rides?15.:0.; h.vy=0.; news.clear(); g.Step(.017,{&h,1},news); for(const auto& e:news) { bells+=e.what==kabel::What::In; round+=e.what==kabel::What::Round; } } }
        need(bells==int(lines.size()) && round==2,"alone: %d bells, %d rounds",bells,round);
        kabel::Flights c; int rides=0; std::vector<double> had(lines.size(),-1.); for(int k=0;k<60*240;k++) { news.clear(); c.Step(1./60,{},news); for(size_t i=0;i<lines.size();i++) { const double s=c.Bear(int(i)); if(s>=0. && had[i]<0.) rides++; need(s<lines[i].length+1.,"a bear beyond the end"); had[i]=s; } } std::printf("bears: %d rides in four minutes over %zu lines\n",rides,lines.size()); need(rides>int(lines.size())*2,"hardly any bear rides");
    }
    double all=0.; for(const auto& l:lines) all+=l.length; std::printf("%zu giraffes, %zu pairs of cables, %.0f m\n%s\n",posts.size(),lines.size(),all,bad?"NOT YET":"KABEL OK"); return bad?1:0;
}
