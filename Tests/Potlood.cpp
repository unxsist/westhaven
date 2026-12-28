// The magic pencil. Whatever he scribbles can be ridden: never too steep, no bend too sharp, never in the ground, never through a
// road with cars; it never stops half way and always lets him out. What he drew stays, small, and is the same tomorrow.
//   Potlood            all checks
//   Potlood teken DIR  writes the test lines to DIR, for a picture
#include "IslandSim.h"
#include "IslandCityPlaces.h"
#include "IslandAtlas.h"
#include "IslandPotloodLijn.h"
#include <array>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace island;
using pen::Raw; using pen::Line; using pen::Node;

namespace
{
constexpr double Tau=6.283185307179586;
int bad=0;
void Say(bool yes,const char* what,const std::string& more="") { if(!yes) { ++bad; std::printf("FAIL  %s  %s\n",what,more.c_str()); } }
#ifdef _WIN32      // the cycles this thread has had; how long one of them lasts is measured once, against the times Windows keeps (in steps of 16 ms)
extern "C" __declspec(dllimport) void* __stdcall GetCurrentThread(); extern "C" __declspec(dllimport) int __stdcall QueryThreadCycleTime(void*,unsigned long long*); extern "C" __declspec(dllimport) int __stdcall GetThreadTimes(void*,unsigned long long*,unsigned long long*,unsigned long long*,unsigned long long*);
double Clock()
{
    static const double rate=[] { unsigned long long c=0,made=0,left=0,kernel=0,user=0; do { QueryThreadCycleTime(GetCurrentThread(),&c); GetThreadTimes(GetCurrentThread(),&made,&left,&kernel,&user); } while(kernel+user<3000000ull); return double(kernel+user)*1.e-4/double(c); }();
    unsigned long long c=0; QueryThreadCycleTime(GetCurrentThread(),&c); return double(c)*rate;
}
#else
double Clock() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t); return t.tv_sec*1.e3+t.tv_nsec*1.e-6; }     // of this test alone: the machine is shared
#endif
std::string F(const char* f,double a=0.,double b=0.,double c=0.,double d=0.) { char t[200]; std::snprintf(t,sizeof t,f,a,b,c,d); return t; }
// The mouth of a tunnel: there it comes up out of the ground.
bool Mouth(const pen::Line& l,int i) { const int n=int(l.nodes.size()); for(int k=-9;k<=9;k++) { const int j=l.closed?(i+k+n)%n:std::max(0,std::min(n-1,i+k)); if(l.nodes[size_t(j)].tag&pen::Tunnel) return true; } return false; }

void Load(Game& g)
{
    std::ifstream in("Tests/World.txt"); std::string line; int n=0;
    while(std::getline(in,line)) if(!line.empty() && line[0]=='W') { std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g.walls.push_back(b); ++n; }
    if(!n) std::printf("no Tests/World.txt: an empty island\n");
}
const std::vector<pen::Strip>& Roads()
{
    static const std::vector<pen::Strip> all=[] { std::vector<pen::Strip> o; const Atlas a; for(const Street& r:a.Roads()) { pen::Strip s; s.half=r.width*.5; for(const Waypoint& w:r.line) { s.x.push_back(w.x); s.y.push_back(w.y); s.z.push_back(w.z); } if(r.closed) { s.x.push_back(s.x[0]); s.y.push_back(s.y[0]); s.z.push_back(s.z[0]); } o.push_back(s); } return o; }();
    return all;
}
constexpr double Gx(double x) { return x+4980.; }      // the empty meadow inside the race circuit: flat, no road, no trees (the numbers are those of the old wide lane beside the stunt park)
double North=-1762.;                                    // the two together stand a bit further on
double Gy(double y) { return y+North; }
std::unique_ptr<Game> World(double x=Gx(-1000.),double y=Gy(62.),double yaw=0.,bool city=true)
{
    auto g=std::make_unique<Game>();
    if(city) Load(*g);
    g->pencil.Roads(Roads());
    g->SetActiveForTest(Foot);
    Pose& p=g->fleet[Foot]; p=Pose{}; p.x=x; p.y=y; p.z=std::max(0.,g->Floor(x,y,1000.)); p.yaw=yaw;
    g->Step({},1./60.);
    return g;
}
struct Dice { uint32_t s=77; double operator()(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double(s>>8)/double(1u<<24); } };

// What a finished line has to be. The worst numbers of everything go into `worst`.
struct Worst { double turn=0.,twist=0.,up=0.,down=0.,gap=0.,ground=0.,side=0.,heavy=0.,light=0.,slow=1.e9,fast=0.,jerk=0.,road=0.,self=0.; } all;
std::vector<std::pair<double,std::string>> knots;   // which lines run through themselves, and how much
void Judge(const Game& g,const Line& l,const std::string& name)
{
    const pen::Spec& s=pen::Of(l.sort); const int n=int(l.nodes.size());
    Worst w; std::string where,hole,sharp,cross;
    const int m=l.closed?n:n-1;
    double deep=0.,low=0.;
    for(int i=0;i<m;i++) {
        const Node &a=l.nodes[size_t(i)],&b=l.nodes[size_t((i+1)%n)];
        const double gap=std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));
        if(std::abs(gap-1.)>w.gap) { w.gap=std::abs(gap-1.); if(w.gap>.05) hole=F(" at %.0f of %.0f",i,n,0.); }
        const double turn=std::acos(std::min(1.,a.fx*b.fx+a.fy*b.fy+a.fz*b.fz)); if(turn>w.turn) { w.turn=turn; sharp=F(" at %.0f of %.0f",i,n); }
        const double twist=std::acos(std::min(1.,a.ux*b.ux+a.uy*b.uy+a.uz*b.uz)); w.twist=std::max(w.twist,twist);
        const double square=std::abs(a.fx*a.ux+a.fy*a.uy+a.fz*a.uz); Say(square<1e-6,"up stands square on the way ahead",name);
        if(!(a.tag&pen::Looping)) { const double p=a.fz/std::max(.01,std::hypot(a.fx,a.fy)); w.up=std::max(w.up,p); w.down=std::max(w.down,-p); }
        if(!(a.tag&(pen::Tunnel|pen::Air)) && !(a.tag&pen::Looping) && !Mouth(l,i)) { const double under=Surface(a.x,a.y)+s.heart-a.z; if(under>deep) { deep=under; where=F("%.0f m: %.1f,%.1f,%.1f",i,a.x,a.y,a.z); } }
        double h=0.; if(s.cars>1 && g.pencil.Table().world.Road(a.x,a.y,0.,h)) { const double space=a.z-s.heart-s.below-h; if(space<4.4 && a.z>h-1.8 && 4.4-space>low) { low=4.4-space; cross=F(" at %.1f,%.1f line %.1f road %.1f",a.x,a.y,a.z,h)+F(" metre %.0f of %.0f tag %.0f ground %.1f",i,n,a.tag,Surface(a.x,a.y)); } }
        // What he feels.
        const double v=a.v,cx=(b.fx-a.fx)*v*v,cy=(b.fy-a.fy)*v*v,cz=(b.fz-a.fz)*v*v+9.81;
        const double rx=a.uy*a.fz-a.uz*a.fy,ry=a.uz*a.fx-a.ux*a.fz,rz=a.ux*a.fy-a.uy*a.fx;
        const double up=(cx*a.ux+cy*a.uy+cz*a.uz)/9.81,side=(cx*rx+cy*ry+cz*rz)/9.81;
        w.heavy=std::max(w.heavy,up); w.light=std::min(w.light,up); w.side=std::max(w.side,std::abs(side));
        w.fast=std::max(w.fast,v);
        const int from=l.Station(); if(i>from+6 && i<n-22) w.slow=std::min(w.slow,v);
    }
    for(int i=0;i<n;i+=2) for(int j=i+20;j<n;j+=2) {
        if(l.closed && n-j+i<20) continue;
        const Node &a=l.nodes[size_t(i)],&b=l.nodes[size_t(j)]; const double d=std::hypot(a.x-b.x,a.y-b.y);
        if(d>2.*s.half) { j+=int((d-2.*s.half)*.98)&~1; continue; }
        if(std::abs(a.z-b.z)<2.6) w.self+=1.;
    }
    w.ground=deep; w.road=low;
    if(low>1. && std::getenv("PRAAT")) for(int i=0;i<m;i++) { const Node& q=l.nodes[size_t(i)]; double h=0.; bool near=false; for(int k=-18;k<=18 && !near;k++) { const Node& o=l.nodes[size_t(std::clamp(i+k,0,n-1))]; double u=0.; near=g.pencil.Table().world.Road(o.x,o.y,0.,u) && std::abs(o.z-u)<5.; } const bool on=g.pencil.Table().world.Road(q.x,q.y,s.half+.4,h);
        if(near && i%2==0) std::printf("    %4d  %8.1f %8.1f  line %6.2f ground %6.2f road %s tag %d\n",i,q.x,q.y,q.z,Surface(q.x,q.y),on?F("%.2f",h).c_str():"-",int(q.tag)); }
    if(std::getenv("PRAAT")) std::printf("  %-22s %4d m%s %d loops %d leaps %5.1f s  turn %.3f twist %.3f  up %.2f down %.2f  under %.2f  road %.2f  g %.1f..%.1f side %.1f  v %.1f..%.1f  self %.0f  posts %zu  %s\n",name.c_str(),n,l.closed?" round":"",l.loops,l.leaps,l.lasts,w.turn,w.twist,w.up,w.down,w.ground,w.road,w.heavy,w.light,w.side,w.slow,w.fast,w.self,l.posts.size(),deep>.3?where.c_str():"");
    Say(w.gap<.06,"a metre is a metre",name+F(" %.3f",w.gap)+hole);
    Say(w.turn<1.45/std::min({s.radius,s.hill,s.dale}) || l.loops>0,"no bend too sharp",name+F(" %.3f",w.turn)+sharp);
    Say(w.turn<(l.sort==pen::Sort::Lamps?.30:.24),"no kink",name+F(" %.3f",w.turn));
    Say(w.twist<.36,"no jerk sideways",name+F(" %.3f",w.twist));
    Say(w.up<s.up*1.12+.05 && w.down<s.down*1.12+.05,"never too steep",name+F(" %.2f %.2f",w.up,w.down));
    Say(w.ground<(l.sort==pen::Sort::Slide || l.sort==pen::Sort::River?.9:l.sort==pen::Sort::Mine?1.15:.5),"not in the ground",name+F(" %.2f ",w.ground)+where);
    Say(w.road<(l.sort==pen::Sort::Zip?2.6:1.),"the cars fit under it",name+F(" %.2f",w.road)+cross);
    const bool scribble=name.find("kris kras")!=std::string::npos || name.find("a wild hand")!=std::string::npos;      // criss-cross with no order in it: on most places (also on land that never changed) a few metres go through each other
    Say(s.cars<1 || w.self<(scribble?50.:9.),"it does not run through itself",name+F(" %.0f times",w.self));
    Say(w.slow>3.,"it never stops half way",name+F(" %.1f",w.slow));
    Say(w.heavy<5.6 && w.light>-1.6,"not too heavy, not too light",name+F(" %.1f %.1f",w.heavy,w.light));
    all.turn=std::max(all.turn,w.turn); all.twist=std::max(all.twist,w.twist); all.ground=std::max(all.ground,w.ground); all.road=std::max(all.road,w.road); all.heavy=std::max(all.heavy,w.heavy); all.light=std::min(all.light,w.light); all.side=std::max(all.side,w.side); all.slow=std::min(all.slow,w.slow); all.fast=std::max(all.fast,w.fast); all.self+=w.self; if(w.self>0.) knots.push_back({w.self,name+F(" of %.0f m",n)});
}

// ---- Things he might draw. Points round a place, as his hand would give them.
using Path=std::vector<Raw>;
struct Sketch { const char* name; double x,y; std::function<Path(double,double)> draw; };
Path Along(double n,const std::function<Raw(double)>& at) { Path o; for(double t=0.;t<=1.+1e-9;t+=1./n) o.push_back(at(std::min(1.,t))); return o; }
double Ground0(double x,double y) { return std::max(0.,Surface(x,y)); }
std::vector<Sketch> Sketches()
{
    return {
        {"recht",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(60,[=](double t) { return Raw{x+90*t,y,Ground0(x+90*t,y)}; }); }},
        {"bocht",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(90,[=](double t) { const double a=t*3.1; return Raw{x+40*std::sin(a),y+40*(1-std::cos(a)),3+6*std::sin(t*9)}; }); }},
        {"haakse hoek",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(90,[=](double t) { return t<.5?Raw{x+100*t,y,3}:Raw{x+50,y+100*(t-.5),3}; }); }},
        {"heen en weer",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(160,[=](double t) { const double s=t*4; const int k=int(s); const double u=s-k; return Raw{x+(k%2?50*(1-u):50*u),y+k*3.,3+k*2.}; }); }},
        {"berg",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(90,[=](double t) { return Raw{x+80*t,y,3+(t<.5?60*t:60*(1-t))}; }); }},
        {"paal omhoog",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(120,[=](double t) { return t<.2?Raw{x+100*t,y,4}:t<.6?Raw{x+20,y,4+100*(t-.2)}:Raw{x+20+100*(t-.6),y,44-90*(t-.6)}; }); }},
        {"rondje",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(160,[=](double t) { const double a=t*Tau*.97; return Raw{x+45*std::sin(a),y+45*(1-std::cos(a)),6+8*std::sin(a*2)}; }); }},
        {"klein rondje",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(200,[=](double t) { if(t<.3) return Raw{x+100*t,y,3}; if(t<.6) { const double a=(t-.3)/.3*Tau; return Raw{x+30+3*std::sin(a),y+3*(1-std::cos(a)),3}; } return Raw{x+30+100*(t-.6),y+.5,3}; }); }},
        {"looping in de lucht",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(220,[=](double t) { if(t<.3) return Raw{x+120*t,y,5}; if(t<.7) { const double a=(t-.3)/.4*Tau; return Raw{x+36+8*std::sin(a),y+2*t,5+8*(1-std::cos(a))}; } return Raw{x+36+120*(t-.7),y+2,5}; }); }},
        {"drie loopings",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(500,[=](double t) { const double a=t*3*Tau; return Raw{x+70*t+6*std::sin(a),y,9-6*std::cos(a)}; }); }},
        {"krul",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(400,[=](double t) { const double a=t*3*Tau; return Raw{x+24*std::sin(a),y+24*(1-std::cos(a)),3}; }); }},
        {"acht",Gx(-1000.),Gy(62.),[](double x,double y) { return Along(300,[=](double t) { const double a=t*Tau*.98; return Raw{x+50*std::sin(a),y+30*std::sin(2*a),5}; }); }},
        {"krabbel",Gx(-1000.),Gy(62.),[](double x,double y) { Dice d; Path o; double px=x,py=y,pz=5,h=0,v=0; for(int i=0;i<220;i++) { h+=d(-.7,.7); v=v*.8+d(-.6,.65); px+=1.3*std::cos(h); py+=1.3*std::sin(h); pz=std::max(3.,pz+v); o.push_back({px,py,pz}); } return o; }},
        {"over de weg",-1020,-105,[](double x,double y) { return Along(120,[=](double t) { return Raw{x+10*t,y-110*t,3}; }); }},
        {"over het spoor",-1150,300,[](double x,double y) { return Along(160,[=](double t) { return Raw{x+20*t,y+170*t,Ground0(x+20*t,y+170*t)}; }); }},
        {"zee in",-404,150,[](double x,double y) { return Along(160,[=](double t) { return Raw{x+60*t,y+160*t,3+14*std::sin(t*3.14)-10*t}; }); }},
        {"door de berg",SummitX-420,SummitY,[](double x,double y) { return Along(700,[=](double t) { const double px=x+840*t; return Raw{px,y,Ground0(x,y)+30}; }); }},
        {"top naar zee",SummitX,SummitY,[](double x,double y) { return Along(1500,[=](double t) { const double px=x-1500*t,py=y-900*t; return Raw{px,py,Ground0(px,py)+2}; }); }},
        {"winkelstraat",-2070,-95,[](double x,double y) { return Along(300,[=](double t) { return Raw{x+280*t,y+2*std::sin(t*20),4}; }); }},
        {"dwars door de stad",-2400,-300,[](double x,double y) { return Along(700,[=](double t) { return Raw{x+600*t,y+420*t,5}; }); }},
        {"om de vulkaan",VolcanoX,VolcanoY,[](double x,double y) { return Along(1500,[=](double t) { const double a=t*Tau*2.3,r=260-150*t; const double px=x+r*std::cos(a),py=y+r*std::sin(a); return Raw{px,py,Ground0(px,py)+3}; }); }},
        {"kris kras",Gx(-1000.),Gy(62.),[](double x,double y) { Dice d; d.s=9; Path o; double px=x,py=y; for(int k=0;k<14;k++) { const double tx=x+d(-60,60),ty=y+d(-50,50),tz=3+d(0,25); const double f=std::hypot(tx-px,ty-py); const double sz=o.empty()?3.:o.back().z; for(double q=0;q<f;q+=1.5) o.push_back({px+(tx-px)*q/f,py+(ty-py)*q/f,sz+(tz-sz)*q/f}); px=tx; py=ty; } return o; }},
    };
}
Path Folded(const Path& in,pen::Sort sort)       // what the pencil keeps of it
{
    Path o; for(const Raw& r:in) { o.push_back(r); pen::Rounds(o,sort,0); } pen::Thin(o); return o;
}

void Shapes(const char* dir)
{
    auto g=World();
    for(int k=0;k<pen::Sorts;k++) for(const Sketch& s:Sketches()) {
        const pen::Sort sort=pen::Sort(k);
        const Path hand=Folded(s.draw(s.x,s.y),sort);
        const Raw &a=hand.front(),&b=hand.back();
        const double before=Clock();
        const int id=g->pencil.Add(*g,sort,0,hand,pen::Of(sort).cars>0 && sort!=pen::Sort::Zip && std::hypot(a.x-b.x,a.y-b.y)<18. && hand.size()>8,true);
        const double cost=Clock()-before;
        const std::string name=std::string(pen::Of(sort).id)+" "+s.name;
        Say(id>=0,"everything he draws becomes a line",name);
        if(id<0) continue;
        const Line& l=*g->pencil.Find(id);
        if(std::getenv("PRAAT")) std::printf("%5.1f ms",cost);
        Judge(*g,l,name);
        if(dir) {
            std::ofstream out(std::string(dir)+"/"+pen::Of(sort).id+"-"+s.name+".csv");
            for(const Raw& r:s.draw(s.x,s.y)) out<<"H "<<r.x<<" "<<r.y<<" "<<r.z<<"\n";
            for(const Node& d:l.nodes) out<<"N "<<d.x<<" "<<d.y<<" "<<d.z<<" "<<d.v<<" "<<d.lean<<" "<<d.tag<<" "<<std::max(0.,Surface(d.x,d.y))<<"\n";
            for(const pen::Post& p:l.posts) out<<"P "<<p.ax<<" "<<p.ay<<" "<<p.az<<" "<<p.bx<<" "<<p.by<<" "<<p.bz<<" "<<int(p.kind)<<"\n";
        }
        g->pencil.Rub(*g,g->pencil.Index(id));
    }
}
}


// ---- Playing with it, as he does: with his hands, picture after picture.
namespace
{
struct Play {
    std::unique_ptr<Game> g; std::string name; double t=0.,worst=0.,when=0.,sum=0.; int pictures=0; std::vector<pen::Event> seen;
    explicit Play(const std::string& n,double x=Gx(-1000.),double y=Gy(62.),double yaw=0.):g(World(x,y,yaw)),name(n) {}
    void Step(Control c={},double dt=1./60.) {
        const double from=Clock(); g->Step(c,dt); const double cost=Clock()-from; if(cost>worst) { worst=cost; when=t; } if(cost>4. && std::getenv("PRAAT")) { std::printf("  %.1f ms at %.2f s:",cost,t); for(const auto& e:g->pencil.events) std::printf(" event %d",int(e.what)); std::printf(" draws %d lines %zu\n",int(g->pencil.draws),g->pencil.lines.size()); } sum+=cost; ++pictures; t+=dt;
        for(const pen::Event& e:g->pencil.events) seen.push_back(e);
    }
    int Count(pen::Did d) const { int n=0; for(const auto& e:seen) n+=e.what==d; return n; }
    void Wait(double s,Control c={}) { for(double u=0.;u<s;u+=1./60.) Step(c); }
    // The mouse: from a picture behind him, looking at a place.
    Control Aim(double x,double y,double z,bool draw) const {
        Control c; const Pose& p=g->fleet[Foot]; const double ex=p.x-6.*std::cos(p.yaw),ey=p.y-6.*std::sin(p.yaw),ez=p.z+3.;
        const double dx=x-ex,dy=y-ey,dz=z-ez,d=std::sqrt(dx*dx+dy*dy+dz*dz);
        c.pen.aimed=true; c.pen.eye[0]=ex; c.pen.eye[1]=ey; c.pen.eye[2]=ez; c.pen.line[0]=dx/d; c.pen.line[1]=dy/d; c.pen.line[2]=dz/d; c.pen.draw=draw; return c;
    }
    void Take() { Control c; c.pen.take=true; Step(c); Say(g->pencil.open,"the pencil comes out",name); }
    void Draw(const std::function<Raw(double)>& at,double seconds) {
        const Raw a=at(0.); Step(Aim(a.x,a.y,a.z,false));
        for(double u=0.;u<=seconds;u+=1./60.) { const Raw r=at(u/seconds); Step(Aim(r.x,r.y,r.z,true)); }
        const Raw b=at(1.); for(int i=0;i<30;i++) Step(Aim(b.x,b.y,b.z,false));
    }
    void Press() { Control c; c.use=true; Step(c); Step(); }
    // Rides to the end and says whether that went well.
    void Ride(double most=600.) {
        Press(); Say(g->pencil.Busy(),"one press and he sits in it",name);
        if(!g->pencil.Busy()) return;
        double x=g->fleet[Foot].x,y=g->fleet[Foot].y,z=g->fleet[Foot].z,far=0.,jump=0.,still=0.; const double from=t;
        while(g->pencil.Busy() && t-from<most) {
            Step(); const Pose& p=g->fleet[Foot]; const double d=std::sqrt((p.x-x)*(p.x-x)+(p.y-y)*(p.y-y)+(p.z-z)*(p.z-z));
            if(g->pencil.Busy()) { jump=std::max(jump,d); still=d<.004?still+1./60.:0.; } far+=d; x=p.x; y=p.y; z=p.z;
            Say(still<5.5,"it does not stand still for long",name);
            if(Count(pen::Did::End)>0 && g->pencil.Asks()) Press();
        }
        Say(!g->pencil.Busy(),"the ride comes to an end",name+F(" after %.0f s",t-from)); Say(jump<.75,"he is never put somewhere else on the way",name+F(" %.2f m in one picture",jump));
        Say(far>g->pencil.lines[0].Long()*.8,"he rode all of it",name+F(" %.0f",far));
        for(int i=0;i<90*60 && g->airborne;i++) Step();
        Wait(3.); const Pose& p=g->fleet[Foot];
        Say(!g->airborne || g->swim,"he stands with both feet on the ground afterwards",name+F(" %.1f %.1f %.1f",p.x,p.y,p.z));
        Say(g->Swimming() || !g->Obstructed(p.x,p.y,p.z+.05,.3),"and nowhere inside something",name+F(" %.2f %.2f %.2f",p.x,p.y,p.z)+F(" free at %.0f %.0f %.0f cm",g->Obstructed(p.x,p.y,p.z+.05,.28)?0.:28.,g->Obstructed(p.x,p.y,p.z+.05,.2)?0.:20.,g->Obstructed(p.x,p.y,p.z+.05,.05)?0.:5.));
        const double bx=p.x,by=p.y; double most2=0.; for(double way:{0.,1.57,3.14,4.71}) { g->fleet[Foot].yaw=way; Control c; c.go=1.; for(int i=0;i<90;i++) { Step(c); most2=std::max(most2,std::hypot(g->fleet[Foot].x-bx,g->fleet[Foot].y-by)); } }
        Say(most2>1.5,"he can walk away",name+F(" %.1f",most2));
    }
};
void Posts(const Play& p) {
    for(const Line& l:p.g->pencil.lines) for(const pen::Post& q:l.posts) if(q.kind==0) {
        double h=0.,along=0.,side=0.; const bool road=p.g->pencil.Table().world.Road(q.ax,q.ay,.2,h) && q.az<h+3.;
        Say(!road,"no pillar on the road",p.name+F(" %.1f %.1f %.1f",q.ax,q.ay,q.az)); Say(!(RailNear(q.ax,q.ay,1.9,along,side,h) && std::abs(q.az-h)<4.),"no pillar on the rails",p.name+F(" %.1f %.1f",q.ax,q.ay));
    }
}
void Hands()
{
    using pen::Did;
    { Play p("a line in the air"); p.Take();
      p.Draw([](double t) { return Raw{Gx(-985.)+75.*t,Gy(62.)+30.*std::sin(t*3.),5.+9.*std::sin(t*5.)}; },4.); p.Wait(1.);
      Say(p.g->pencil.lines.size()==1 && !p.g->pencil.lines[0].open,"the line is there",p.name); Say(p.Count(Did::Done)==1,"and it says so",p.name); Posts(p); if(!p.g->pencil.lines.empty()) p.Ride(); }
    { Play p("a looping with the mouse"); p.Take();
      p.Draw([](double t) { const double a=std::clamp((t-.3)/.4,0.,1.)*Tau; return Raw{Gx(-960.)+0.,Gy(62.)-40.+t*80.+9.*std::sin(a),4.+9.*(1.-std::cos(a))}; },5.); p.Wait(1.);
      Say(p.Count(Did::Loop)>0,"a round in the air is a looping",p.name); Say(!p.g->pencil.lines.empty() && p.g->pencil.lines[0].loops>0,"and the train goes through it",p.name); if(!p.g->pencil.lines.empty()) p.Ride(); }
    { Play p("behind his heels"); p.Take(); Control c; c.go=1.; c.pen.trail=true; for(int i=0;i<900;i++) { c.steer=std::sin(i*.01)*.5; p.Step(c); } p.Wait(2.);
      Say(p.g->pencil.lines.size()==1,"a line comes out behind him",p.name); if(!p.g->pencil.lines.empty()) { std::printf("  walked %.0f m\n",p.g->pencil.lines[0].Long()); p.Ride(); } }
    { Play p("behind his car"); for(int i=1;i<int(p.g->fleet.size());i++) if(p.g->KindOf(Vehicle(i))==Kind::Car) { p.g->SetActiveForTest(Vehicle(i)); Pose& q=p.g->fleet[size_t(i)]; q=Pose{}; q.x=-700.; q.y=-300.; q.z=std::max(0.,p.g->Floor(q.x,q.y,1000.)); break; }
      p.Take(); Control c; c.go=1.; for(int i=0;i<1200;i++) { c.steer=std::sin(i*.006)*.4; p.Step(c); } p.Wait(6.);
      Say(!p.g->pencil.lines.empty(),"a line comes out behind his car",p.name); for(const Line& l:p.g->pencil.lines) std::printf("  drove %.0f m of line, open %d\n",l.Long(),int(l.open)); }
    { Play p("the save"); p.Take(); Dice d;
      for(int k=0;k<pen::Sorts;k++) { std::vector<Raw> h; double x=Gx(-1000.)+40.*k,y=Gy(62.)+30.*k,a=k; for(int i=0;i<40;i++) { h.push_back({x,y,3.+d(0.,20.)}); a+=d(-.5,.5); x+=4.*std::cos(a); y+=4.*std::sin(a); } p.g->pencil.Add(*p.g,pen::Sort(k),k%6,Folded(h,pen::Sort(k)),false,true); }
      p.g->pencil.Surprise(*p.g,5); p.g->pencil.Finish(*p.g);
      const std::string text=p.g->pencil.Text(); auto other=World(); const double b=Clock(); other->pencil.Read(*other,text); const double cost=Clock()-b;
      Say(other->pencil.lines.size()==p.g->pencil.lines.size(),"every line comes back",p.name+F(" %.0f of %.0f",double(other->pencil.lines.size()),double(p.g->pencil.lines.size()))); Say(other->pencil.Text()==text,"the save says the same",p.name);
      double off=0.; for(size_t i=0;i<std::min(other->pencil.lines.size(),p.g->pencil.lines.size());i++) { const Line &a=p.g->pencil.lines[i],&c=other->pencil.lines[i]; if(a.nodes.size()!=c.nodes.size()) { off=99.; std::printf("  %zu: %zu and %zu\n",i,a.nodes.size(),c.nodes.size()); continue; } for(size_t k=0;k<a.nodes.size();k++) off=std::max(off,std::abs(a.nodes[k].x-c.nodes[k].x)+std::abs(a.nodes[k].z-c.nodes[k].z)); }
      Say(off<.02,"and every metre lies where it lay",p.name+F(" %.2f",off)); std::printf("  save %zu letters for %d m, read in %.0f ms\n",text.size(),p.g->pencil.Metres(),cost);
      for(int i=0;i<400;i++) { std::string s=text.substr(0,size_t(d(0.,double(text.size())))); for(int k=0;k<3 && !s.empty();k++) s[size_t(d(0.,double(s.size())))]=char(d(32.,126.)); if(s.size()<600) other->pencil.Read(*other,s); }
      for(const char* s:{"","|","||;;,","0,0,0","0,0,0;","9,9,9;1,1,1;2,2,2","0,0,0;999999999999,0,0;1,1,1","0,0,0;0,0,0;0,0,0","-1,0,0;1,1,1;1,1,1"}) other->pencil.Read(*other,s); }
    { Play p("everything wiped, and back"); p.Take(); for(int i=0;i<3;i++) { p.Draw([i](double t) { return Raw{Gx(-985.)+70.*t,Gy(40.)+22.*i,4.+i}; },1.5); p.Wait(.8); } p.g->pencil.Finish(*p.g); const std::string was=p.g->pencil.Text(); const size_t many=p.g->pencil.lines.size();
      Control c; c.pen.clear=2.; p.Step(c); p.Wait(.3); Say(many>1 && p.g->pencil.lines.empty(),"all gone",p.name+F(" %.0f",double(many))); Control z; z.pen.undo=true; p.Step(z); p.Wait(4.); Say(p.g->pencil.lines.size()==many,"and all of it back with one press",p.name+F(" %.0f",double(p.g->pencil.lines.size())));
      const std::string now=p.g->pencil.Text(); Say(now.size()==was.size(),"as it was",p.name); }
    { Play p("another sort, rubbed out, and back again"); p.Take(); p.Draw([](double t) { return Raw{Gx(-985.)+90.*t,Gy(62.)+20.*std::sin(t*3.),4.}; },3.); p.Wait(1.);
      for(int k=1;k<=pen::Sorts;k++) { Control c; c.pen.next=1; p.Step(c); p.Wait(.6); Say(p.g->pencil.lines.size()==1 && int(p.g->pencil.lines[0].sort)==k%pen::Sorts,"one press makes something else of it",p.name+F(" %.0f",k)); }
      p.Press(); Say(p.g->pencil.Busy(),"in",p.name); p.Wait(4.); { Control c; c.pen.next=2; p.g->pencil.Change(*p.g,0,pen::Sort::Slide); p.Wait(1.); Say(p.g->pencil.Busy() && p.g->pencil.lines[0].sort==pen::Sort::Slide,"also while somebody sits in it",p.name); }
      p.g->pencil.Rub(*p.g,0); p.Wait(3.); Say(!p.g->pencil.Busy() && p.g->pencil.lines.empty() && !p.g->Obstructed(p.g->Player().x,p.g->Player().y,p.g->Player().z+.05,.3),"rubbed out under him: he stands on the ground",p.name);
      Control c; c.pen.undo=true; p.Step(c); p.Wait(1.); Say(p.g->pencil.lines.size()==1,"and back again",p.name);
      c={}; c.pen.clear=2.; p.Step(c); p.Wait(.2); Say(p.g->pencil.lines.empty(),"everything gone",p.name); }
    for(int way=0;way<4;way++) { Play p(F("two lines become one, way %.0f",way)); p.Take();
      p.Draw([](double t) { return Raw{Gx(-985.)+75.*t,Gy(62.)+30.*std::sin(t*3.),5.+9.*std::sin(t*5.)}; },4.); p.Wait(1.5);
      Say(p.g->pencil.lines.size()==1,"the first one lies there",p.name); if(p.g->pencil.lines.empty()) continue;
      const double was=p.g->pencil.lines[0].Long(); const Node head=p.g->pencil.lines[0].nodes.front(),tail=p.g->pencil.lines[0].nodes.back();
      // Towards its beginning, away from its beginning, towards its end, away from its end: from 50 m off, his eye 23 m before the point.
      const Node& q=way<2?head:tail; const double sign=way<2?-1.:1.;
      const auto path=[&](double t) { return Raw{q.x+sign*(q.fx*50.-q.fy*18.)*t,q.y+sign*(q.fy*50.+q.fx*18.)*t,q.z+3.*t}; };
      const auto look=[&](double t,bool draw) { const Raw r=path(way%2?t:1.-t); const double dx=.62,dy=.65,dz=-.44; Control c; c.pen.aimed=true; c.pen.eye[0]=r.x-dx*23.; c.pen.eye[1]=r.y-dy*23.; c.pen.eye[2]=r.z-dz*23.; const double d=std::sqrt(dx*dx+dy*dy+dz*dz);
          c.pen.line[0]=dx/d; c.pen.line[1]=dy/d; c.pen.line[2]=dz/d; c.pen.draw=draw; Pose& me=p.g->fleet[Foot]; me.x=c.pen.eye[0]+3.; me.y=c.pen.eye[1]+3.; return c; };
      p.Step(look(0.,false)); for(double u=0.;u<=3.;u+=1./60.) p.Step(look(u/3.,true)); for(int i=0;i<30;i++) p.Step(look(1.,false));
      p.Wait(2.);
      Say(p.g->pencil.lines.size()==1,"together they are one",p.name+F(" %.0f lines",double(p.g->pencil.lines.size())));
      if(way<3) { // The rubber takes back that one stroke, and what was there first lies there again.
          Control z; z.pen.undo=true; p.Step(z); p.Wait(2.); const auto& now=p.g->pencil.lines; Say(now.size()==1 && std::abs(now[0].Long()-was)<1.5,"one stroke back",p.name+F(" %.0f lines, %.0f m, was %.0f",double(now.size()),now.empty()?0.:now[0].Long(),was));
          p.Step(z); p.Wait(1.); Say(p.g->pencil.lines.empty(),"and then that one",p.name); p.Step(z); p.Wait(2.); Say(p.g->pencil.lines.size()==1,"and back",p.name);
          p.Step(look(0.,false)); for(double u=0.;u<=3.;u+=1./60.) p.Step(look(u/3.,true)); for(int i=0;i<30;i++) p.Step(look(1.,false));
          p.Wait(2.); }
      if(!p.g->pencil.lines.empty()) { const Line& l=p.g->pencil.lines[0]; std::printf("  way %d: %.0f and then %.0f m\n",way,was,l.Long()); Say(l.Long()>was+38. && l.Long()<was+125.,"as long as both",p.name+F(" %.0f %.0f",was,l.Long())); Judge(*p.g,l,p.name); Posts(p);
          Pose& me=p.g->fleet[Foot]; const Node& w=l.nodes[size_t(l.Station())]; me.x=w.x-w.fy*2.2; me.y=w.y+w.fx*2.2; me.z=p.g->Floor(me.x,me.y,w.z+1.); p.Wait(.5); p.Ride(); } }
    { Play p("a tree stands in the way"); const double x=Gx(-930.),y=Gy(62.),top=Surface(x,y)+9.; const size_t tree=p.g->walls.size(); p.g->walls.push_back({x,y,.5,.5,top}); p.g->walls.push_back({x,y+16.,.5,.5,top});
      std::vector<Raw> h; for(int i=0;i<30;i++) h.push_back({Gx(-985.)+4.*i,Gy(62.),Surface(Gx(-985.)+4.*i,Gy(62.))+2.5}); p.Take(); const int id=p.g->pencil.Add(*p.g,pen::Sort::Road,0,h,false,false); p.Wait(3.);
      Say(id>=0 && p.g->walls[tree].top<-1000.,"it stands aside",p.name); Say(p.g->walls[tree+1].top==top,"the one beside it does not",p.name);
      p.g->pencil.Add(*p.g,pen::Sort::Coaster,0,{{Gx(-930.),Gy(20.),8.},{Gx(-930.),Gy(60.),9.},{Gx(-930.),Gy(110.),8.}},false,false); p.Wait(3.); p.g->pencil.Rub(*p.g,p.g->pencil.Index(id)); p.Wait(1.);
      std::printf("  two lines there, one gone: top %.0f\n",p.g->walls[tree].top); Control c; c.pen.clear=2.; p.Step(c); p.Wait(1.); Say(std::abs(p.g->walls[tree].top-top)<1e-6 && std::abs(p.g->walls[tree+1].top-top)<1e-6,"and is back when all is gone",p.name+F(" %.2f",p.g->walls[tree].top-top)); }
    { Play p("his father rides while he draws"); p.Take(); p.Draw([](double t) { return Raw{Gx(-985.)+120.*t,Gy(62.),4.+10.*std::sin(t*6.)}; },3.); p.Wait(1.); p.Press(); Say(p.g->pencil.Busy(),"in",p.name);
      std::vector<Raw> h; for(int i=0;i<60;i++) h.push_back({Gx(-990.)+3.*i,Gy(40.)+i*.8,5.+4.*std::sin(i*.2)}); p.g->pencil.Add(*p.g,pen::Sort::Coaster,1,h,false,false); double jump=0.; Pose o=p.g->fleet[Foot]; for(int i=0;i<300;i++) { p.Step(); const Pose& q=p.g->fleet[Foot]; jump=std::max(jump,std::hypot(q.x-o.x,q.y-o.y)); o=q; }
      Say(jump<.7,"the one he rides stays where it is",p.name); Say(p.g->pencil.lines.size()==2,"two lines",p.name); }
    { Play p("travelling away in the middle of it"); p.Take(); p.Draw([](double t) { return Raw{Gx(-985.)+120.*t,Gy(62.),4.+10.*std::sin(t*6.)}; },3.); p.Wait(1.); p.Press(); p.Wait(3.); p.g->Travel(3); p.Wait(1.); Say(!p.g->pencil.Busy(),"he is out of it",p.name); Say(p.g->pencil.lines.size()==1,"the line stays",p.name); p.g->Restart(); p.Wait(.5); Say(p.g->pencil.lines.size()==1,"also when he begins again",p.name); }
}
// Every car over a road and a rainbow of his own: it follows the line from its beginning to its end, and never falls through.
void OverIt()
{
    for(int k:{int(pen::Sort::Road),int(pen::Sort::Rainbow)}) for(int shape=0;shape<3;shape++) {
        Play p(std::string("driving over a ")+pen::Of(pen::Sort(k)).id+F(" %.0f",shape)); std::vector<Raw> h;
        for(int i=0;i<=60;i++) { const double u=i/60.; h.push_back({Gx(-990.)+(shape==2?170.:210.)*u,Gy(62.)+(shape?46.*std::sin(u*5.):0.),3.+(shape==2?34.:16.)*std::sin(u*3.1416)}); }
        const int id=p.g->pencil.Add(*p.g,pen::Sort(k),1,Folded(h,pen::Sort(k)),false,true); Say(id>=0,"the road is there",p.name); if(id<0) continue;
        int car=-1; for(int i=1;i<int(p.g->fleet.size()) && car<0;i++) if(p.g->KindOf(Vehicle(i))==Kind::Car) car=i;
        const Line& l=p.g->pencil.lines[0]; const Node& a=l.nodes[2];
        p.g->SetActiveForTest(Vehicle(car)); Pose& q=p.g->fleet[size_t(car)]; q=Pose{}; q.x=a.x; q.y=a.y; q.z=a.z; q.yaw=std::atan2(a.fy,a.fx);
        size_t at=2; double off=0.,low=0.,high=0.; int i=0;
        for(;i<60*60 && at+8<l.nodes.size();i++) {
            const Pose& w=p.g->fleet[size_t(car)];
            while(at+1<l.nodes.size() && std::hypot(l.nodes[at+1].x-w.x,l.nodes[at+1].y-w.y)<std::hypot(l.nodes[at].x-w.x,l.nodes[at].y-w.y)) ++at;
            const Node &n=l.nodes[at],&f=l.nodes[std::min(at+9,l.nodes.size()-1)];
            off=std::max(off,std::hypot(n.x-w.x,n.y-w.y)); low=std::max(low,n.z-w.z); high=std::max(high,w.z-n.z);
            Control c; c.go=w.speed<13.?1.:0.; c.steer=std::clamp(Wrap(std::atan2(f.y-w.y,f.x-w.x)-w.yaw)*2.2,-1.,1.); p.Step(c);
        }
        std::printf("  %s: %.0f of %.0f m in %.0f s, beside it %.1f, below %.2f, above %.2f\n",p.name.c_str(),double(at),l.Long(),i/60.,off,low,high);
        Say(at+8>=l.nodes.size(),"the car gets to the other end",p.name+F(" %.0f of %.0f",double(at),l.Long())); Say(low<1.,"and does not sink through",p.name+F(" %.2f",low));
        // He is small: he steers like mad, and still stays on it.
        { p.g->SetActiveForTest(Vehicle(car)); Pose& w=p.g->fleet[size_t(car)]; w=Pose{}; const Node& b=l.nodes[32]; w.x=b.x; w.y=b.y; w.z=b.z; w.yaw=std::atan2(b.fy,b.fx); size_t node=32; double wide=0.,fell=0.,gone=0.; int j=0;
          for(;j<60*50 && node+36<l.nodes.size();j++) {
            double best=1.e9; for(size_t m=0;m<l.nodes.size();m++) { const double e=std::hypot(l.nodes[m].x-w.x,l.nodes[m].y-w.y); if(e<best) { best=e; node=m; } }
            const Node& n=l.nodes[node]; wide=std::max(wide,best); fell=std::max(fell,n.z-w.z); if(node>6) gone+=std::abs(w.speed)/60.; if(std::getenv("SPOOR") && j%6==0) std::printf("    %.1f s node %zu beside %.1f above %.1f speed %.1f air %d yaw %.2f line %.2f steer\n",j/60.,node,best,w.z-n.z,w.speed,int(p.g->airborne),w.yaw,std::atan2(n.fy,n.fx));
            Control c; c.go=1.; c.steer=std::sin(j*.045+shape)>0.?1.:-1.; if(std::cos(w.yaw)*n.fx+std::sin(w.yaw)*n.fy<-.2) c.steer=(-std::sin(w.yaw)*n.fx+std::cos(w.yaw)*n.fy)>0.?-1.:1.; p.Step(c); }
          std::printf("  steering like mad: %.0f m in %.0f s, %.1f beside the middle, %.2f below it\n",gone,j/60.,wide,fell); Say(fell<1.2,"it keeps him on it",p.name+F(" %.1f",fell)); }
        // And he on his own feet, back again.
        p.g->SetActiveForTest(Foot); Pose& w=p.g->fleet[Foot]; const Node& e=l.nodes[l.nodes.size()/2]; w=Pose{}; w.x=e.x; w.y=e.y; w.z=e.z; w.yaw=std::atan2(e.fy,e.fx); Control c; c.go=1.; double least=1.e9; for(int j=0;j<120;j++) { p.Step(c); least=std::min(least,p.g->fleet[Foot].z-Surface(w.x,w.y)); }
        Say(least>4.,"he can walk over it",p.name+F(" %.1f",least));
    }
}
// The planks where he gets in: he walks up the ramp, gets in, and out on the planks again.
void Berths()
{
    for(int k:{int(pen::Sort::Coaster),int(pen::Sort::Slide),int(pen::Sort::Mine)}) {
        Play p(std::string("planks of a ")+pen::Of(pen::Sort(k)).id); std::vector<Raw> h; for(int i=0;i<=70;i++) { const double u=i/70.; h.push_back({Gx(-990.)+230.*u,Gy(62.)+20.*std::sin(u*5.),1.+(u>.35?14.*std::sin((u-.35)*4.8):0.)}); }
        const int id=p.g->pencil.Add(*p.g,pen::Sort(k),1,h,false,true); if(id<0) { Say(false,"it is there",p.name); continue; }
        const Line& l=p.g->pencil.lines[0]; const int last=l.Station()+3; int planks=0,ramp=0; for(const Node& d:l.nodes) { planks+=(d.tag&(pen::PlanksLeft|pen::PlanksRight))!=0; ramp+=(d.tag&(pen::RampLeft|pen::RampRight))!=0; }
        std::printf("  %s: %d m of planks, %d of ramp, station at %d, %.1f above the ground\n",p.name.c_str(),planks,ramp,l.Station(),l.nodes[4].z-pen::BerthDown(l.sort)-Surface(l.nodes[4].x,l.nodes[4].y));
        Say(planks>=last-1,"there are planks",p.name+F(" %.0f",planks)); if(!ramp) { continue; }
        const int side=(l.nodes[size_t(last)].tag&pen::RampRight)?1:-1; Pose& w=p.g->fleet[Foot]; const auto to=[&](int i) { const Node& d=l.nodes[size_t(i)]; return std::pair<double,double>{d.x-d.fy*2.1*side,d.y+d.fx*2.1*side}; };
        w=Pose{}; auto [x,y]=to(last+ramp+2); w.x=x; w.y=y; w.z=Surface(x,y); double up=0.;
        for(int i=last+ramp;i>3;i--) for(int j=0;j<40;j++) { const auto [tx,ty]=to(i); if(std::hypot(tx-w.x,ty-w.y)<.5) break; Control c; c.go=1.; c.viewYaw=std::atan2(ty-w.y,tx-w.x); p.Step(c); up=std::max(up,w.z-Surface(w.x,w.y)); }
        const double want=l.nodes[4].z-pen::BerthDown(l.sort); Say(std::abs(w.z-want)<.35,"he walks up the ramp onto the planks",p.name+F(" %.2f",w.z-want));
        Control use; use.use=true; p.Step(use); Say(p.g->pencil.Busy(),"and gets in",p.name); p.Wait(.7); p.Step(use); Say(!p.g->pencil.Busy() && std::abs(w.z-want)<.5,"and out again, onto the planks",p.name+F(" %.2f",w.z-want));
    }
}
// Two of them, each at his own computer, with a wire of 80 thousandths of a second between them.
// ---- The hill and the road that unrolls.
Vehicle Car(Play& p,double x,double y,double yaw)
{
    Vehicle v=Foot; for(int i=1;i<int(p.g->fleet.size()) && v==Foot;i++) if(p.g->KindOf(Vehicle(i))==Kind::Car) v=Vehicle(i);
    p.g->SetActiveForTest(v); Pose& q=p.g->fleet[size_t(v)]; q=Pose{}; q.x=x; q.y=y; q.yaw=yaw; q.z=std::max(0.,p.g->Floor(x,y,1000.)); return v;
}
void Land1()
{
    using pen::Sort; using pen::Did;
    { Play p("a hill"); p.Take(); Control k; k.pen.pick=int(Sort::Hill); p.Step(k); Say(p.g->pencil.sort==Sort::Hill,"it is a hill now",p.name);
      const double x0=Gx(-985.),y0=Gy(62.); const auto at=[=](double t) { return Raw{x0+30.+60.*t,y0+12.*std::sin(t*3.),0.}; };
      p.Wait(2.);      // what every game does once, a second after its start
      p.worst=p.sum=0.; p.pictures=0; const double b=Clock(); p.Draw(at,3.); const double cost=(Clock()-b)/180.,worst1=p.worst;
      Say(worst1<12.,"a hill grows without a hiccup",p.name+F(" %.1f ms at %.2f s",worst1,p.when));
      p.Wait(3.); const auto& pen1=p.g->pencil;
      double top=0.,steep=0.,sides=0.; for(double x=x0-40.;x<x0+160.;x+=1.) for(double y=y0-70.;y<y0+70.;y+=1.) {
          const double up=pen1.Raise(x,y); top=std::max(top,up); sides=std::max(sides,std::abs(up-pen1.Raise(x+1.,y))); steep=std::max(steep,std::hypot(up-pen1.Raise(x+1.,y),up-pen1.Raise(x,y+1.)));
          double h=0.; if(pen1.Table().world.Road(x,y,1.,h)) Say(up<.02,"no hill on the road",p.name+F(" %.1f %.1f %.2f",x,y,up));
          p.g->crash.Walls(p.g->walls).Near(x,y,.5,[&](int i) { const Block& w=p.g->walls[size_t(i)]; if((w.halfX>.8 || w.halfY>.8) && w.top>Surface(x,y)+3.2 && w.low<Surface(x,y)+3.) Say(up<.4,"no hill in a house",p.name+F(" %.1f %.1f %.2f",x,y,up)); }); }
      std::printf("  %-28s top %.1f  steepest %.2f  %.2f ms a picture, worst %.2f, %zu squares\n",p.name.c_str(),top,steep,cost,worst1,pen1.Table().mounds.size());
      Say(top>3.,"the land goes up",p.name+F(" %.1f",top)); Say(steep<1.05,"one can drive up everywhere",p.name+F(" %.2f",steep));
      // He walks over it, and stands on it.
      double high=0.,under=0.; Control c; c.go=1.; for(int i=0;i<60*22;i++) { const Pose& me=p.g->fleet[Foot]; p.g->fleet[Foot].yaw=std::atan2(y0-me.y,x0+34.-me.x); if(std::hypot(me.x-x0-34.,me.y-y0)<3.) break; p.Step(c); const double land=Surface(me.x,me.y)+pen1.Raise(me.x,me.y); high=std::max(high,me.z-Surface(me.x,me.y)); under=std::max(under,land-me.z); }
      Say(high>2.5,"he walks up it",p.name+F(" %.2f",high)); Say(under<.35,"and never in it",p.name+F(" %.2f",under));
      // Whoever stands there when it comes up goes up with it.
      const std::string text=pen1.Text(); auto other=World(); other->pencil.Read(*other,text); double miss=0.; for(double x=x0-40.;x<x0+160.;x+=3.) for(double y=y0-70.;y<y0+70.;y+=3.) miss=std::max(miss,std::abs(other->pencil.Raise(x,y)-pen1.Raise(x,y)));
      Say(miss<.05,"tomorrow it is the same hill",p.name+F(" %.2f",miss));
      const Pose there=p.g->fleet[Foot]; Control z; z.pen.undo=true; p.Step(z); p.Wait(6.); Say(p.g->pencil.lines.empty(),"rubbed out",p.name); Say(p.g->pencil.Table().mounds.empty(),"and the land is as it was",p.name+F(" %.0f squares",double(p.g->pencil.Table().mounds.size())));
      Say(std::abs(p.g->fleet[Foot].z-std::max(0.,p.g->Floor(p.g->fleet[Foot].x,p.g->fleet[Foot].y,p.g->fleet[Foot].z+.1)))<.1 && p.g->fleet[Foot].z<there.z,"he comes down with it",p.name+F(" %.2f",p.g->fleet[Foot].z)); }
    { Play p("a hill under his own feet"); p.g->fleet[Foot].x=Gx(-960.); p.g->fleet[Foot].y=Gy(62.); std::vector<Raw> h; for(int i=0;i<30;i++) h.push_back({Gx(-975.)+i,Gy(62.),Surface(Gx(-975.)+i,Gy(62.))}); p.g->pencil.Add(*p.g,Sort::Hill,0,h,false,false);
      double jump=0.,z=p.g->fleet[Foot].z; for(int i=0;i<240;i++) { p.Step(); jump=std::max(jump,std::abs(p.g->fleet[Foot].z-z)); z=p.g->fleet[Foot].z; } Say(z>Surface(Gx(-960.),Gy(62.))+3.,"it lifts him up",p.name+F(" %.2f",z)); Say(jump<.4,"softly",p.name+F(" %.2f",jump)); }
    { Play p("an island"); double sx=0.,sy=0.; for(double x=-1300.;x<900. && sx==0.;x+=20.) for(double y=100.;y<1500.;y+=20.) if(Surface(x,y)<-3. && Surface(x,y)>-14. && Surface(x+60.,y)<-3.) { sx=x; sy=y; break; }
      std::vector<Raw> h; for(int i=0;i<40;i++) h.push_back({sx+i,sy,0.}); p.g->pencil.Add(*p.g,Sort::Hill,0,h,false,false); p.Wait(5.); Say(Surface(sx+20.,sy)+p.g->pencil.Raise(sx+20.,sy)>2.5,"a hill in the sea is an island",p.name+F(" at %.0f %.0f: %.1f",sx,sy,Surface(sx+20.,sy)+p.g->pencil.Raise(sx+20.,sy))); }
    { Play p("a river"); std::vector<Raw> h; for(int i=0;i<60;i++) h.push_back({Gx(-985.)+2.*i,Gy(62.)+14.*std::sin(i*.1),Surface(Gx(-985.)+2.*i,Gy(62.)+14.*std::sin(i*.1))}); p.g->fleet[Foot].x=Gx(-989.); p.g->pencil.Add(*p.g,Sort::River,0,h,false,false); p.Wait(3.);
      Say(p.g->pencil.lines.size()==1 && p.g->pencil.lines[0].sort==Sort::River,"it is there",p.name); if(!p.g->pencil.lines.empty()) { Judge(*p.g,p.g->pencil.lines[0],p.name); double high=0.; for(const auto& q:p.g->pencil.lines[0].nodes) high=std::max(high,q.z-pen::Bed(Sort::River)-Surface(q.x,q.y)); std::printf("  its bed at most %.2f above the grass\n",high); p.Ride(); } }
}
// A robot that drives with the pencil out: whatever it does, it stays on its road, and at the end it stands on the ground.
void Unrolls()
{
    using pen::Sort; using pen::Did;
    struct Way { const char* name; double x,y,yaw; std::function<void(Control&,double)> hands; double lasts; bool climbs; };
    const Way ways[]={
        {"up into the sky and down",Gx(-1000.),Gy(62.),0.,[](Control& c,double t) { c.go=1.; c.steer=std::sin(t*.4)*.3; c.up=t<8.?1.:t<14.?0.:-1.; },26.,true},
        {"round and round up",Gx(-1000.),Gy(62.),0.,[](Control& c,double t) { c.go=.7; c.steer=.6; c.up=t<22.?1.:-1.; },50.,true},
        {"wild",Gx(-1000.),Gy(62.),0.,[](Control& c,double t) { c.go=1.; c.steer=std::sin(t*2.3)>0.?1.:-1.; c.up=std::sin(t*.9)>-.2?1.:-1.; c.boost=std::sin(t*.5)>0.; },40.,true},
        {"stops and goes, backwards too",Gx(-1000.),Gy(62.),0.,[](Control& c,double t) { const double u=std::fmod(t,8.); c.go=u<4.?1.:0.; c.brake=u>5.?1.:0.; c.up=1.; },30.,true},
        {"into the shopping street",wijk::Place("nieuw/race").x,wijk::Place("nieuw/race").y,wijk::Place("nieuw/race").yaw,[](Control& c,double t) { c.go=1.; c.steer=std::sin(t*.8)*.2; c.up=t<10.?1.:0.; },30.,true},
        {"over the sea",-404,150,1.57,[](Control& c,double t) { c.go=1.; c.up=t<5.?1.:-1.; },30.,true},
        {"puts it away up there",Gx(-1000.),Gy(62.),0.,[](Control& c,double t) { c.go=1.; c.up=t<9.?1.:0.; if(t>12. && t<12.01) c.pen.take=true; },40.,true},
    };
    for(const Way& w:ways) for(Sort kind:{Sort::Road,Sort::Rainbow}) {
        if(kind==Sort::Rainbow && &w!=&ways[0] && &w!=&ways[2]) continue;
        Play p(std::string(w.name)+(kind==Sort::Road?"":" (rainbow)")); const Vehicle v=Car(p,w.x,w.y,w.yaw); p.Wait(.5); p.Take(); Say(p.g->pencil.sort==Sort::Road,"in a car the pencil makes roads",p.name);
        p.g->pencil.sort=kind;
        double high=0.,below=0.,jerk=0.,cost=0.,worst=0.,air=0.,was=p.g->fleet[size_t(v)].z,fell=0.,speed=0.; int n=0;
        for(double t=0.;t<w.lasts;t+=1./60.) {
            Control c; w.hands(c,t); const double b=Clock(); p.Step(c); const double ms=Clock()-b; cost+=ms; worst=std::max(worst,ms); n++;
            const Pose& me=p.g->fleet[size_t(v)]; const auto& r=p.g->pencil.carpet; high=std::max(high,me.z-std::max(0.,Surface(me.x,me.y))); speed=std::max(speed,me.speed);
            if(r.on) below=std::max(below,r.z-me.z);
            if(p.g->airborne && me.z-p.g->Floor(me.x,me.y,me.z)>3.) air+=1./60.;
            fell=std::max(fell,-me.vz); jerk=std::max(jerk,std::abs(me.z-was)); was=me.z;
        }
        double road=0.; for(const Line& l:p.g->pencil.lines) road+=l.Long();
        std::printf("  %-38s high %5.1f  under its road %.2f  in the air %.1f s  %2.0f m/s  %4.0f m of road in %zu  %.2f ms (worst %.1f)%s\n",p.name.c_str(),high,below,air,speed,road,p.g->pencil.lines.size(),cost/n,worst,p.g->pencil.carpet.on?"  still on it":"");
        if(w.climbs) Say(high>8.,"the road goes up with him on it",p.name+F(" %.1f",high));
        Say(below<.8,"his wheels stay on it",p.name+F(" %.2f",below)); Say(air<1.6,"he does not fall off",p.name+F(" %.1f s",air));
        Say(road>60.,"and the road stays",p.name+F(" %.0f",road)); Say(p.g->active==v,"he still sits in it",p.name); Say(jerk<1.2,"no jumps",p.name+F(" %.2f",jerk));
        // The pencil away: it brings him to the ground.
        if(p.g->pencil.open) { Control away; away.pen.take=true; p.Step(away); }
        Control c; c.go=1.; double t=0.; for(;t<90. && p.g->pencil.carpet.on;t+=1./60.) p.Step(c); Say(!p.g->pencil.carpet.on,"it comes down by itself",p.name+F(" %.1f",p.g->fleet[size_t(v)].z));
        for(int i=0;i<60*16 && (i<120 || p.g->airborne || p.g->fleet[size_t(v)].speed>.5);i++) { Control stop; stop.brake=p.g->fleet[size_t(v)].speed>.5?1.:0.; p.Step(stop); }
        const Pose& me=p.g->fleet[size_t(v)]; Say((!p.g->airborne && std::abs(me.z-p.g->Floor(me.x,me.y,me.z+.3))<1.2) || (Surface(me.x,me.y)<-.2 && std::abs(me.z)<1.),"and stands on something",p.name+F(" %.1f %.1f %.1f",me.x,me.y,me.z)+F(" land %.1f floor %.1f air %.0f",Surface(me.x,me.y),p.g->Floor(me.x,me.y,me.z+.3),double(p.g->airborne)));
        for(const Line& l:p.g->pencil.lines) { Say(!l.open,"every road is finished",p.name); if(l.nodes.size()>8) { const auto& e=l.nodes; double gap=0.; for(size_t i=1;i<e.size();i++) gap=std::max(gap,std::hypot(e[i].x-e[i-1].x,e[i].y-e[i-1].y)); Say(gap<1.3,"and whole",p.name+F(" %.2f",gap)); } }
    }
    { Play p("he gets out up there"); const Vehicle v=Car(p,Gx(-1000.),Gy(62.),0.); p.Wait(.5); p.Take(); Control c; c.go=1.; c.up=1.; for(int i=0;i<60*8;i++) p.Step(c); Control stop; stop.brake=1.; for(int i=0;i<60*5 && p.g->fleet[size_t(v)].speed>.3;i++) { p.Step(stop); }
      const double z=p.g->fleet[size_t(v)].z; p.Press(); p.Wait(3.); const Pose& me=p.g->fleet[Foot]; Say(p.g->active==Foot,"he is out",p.name); std::printf("  out at %.1f, stands at %.1f; the car at %.1f\n",z,me.z,p.g->fleet[size_t(v)].z); Say(std::abs(me.z-z)<2.5,"he stands on the road beside it",p.name+F(" %.1f %.1f",me.z,z)); Say(std::abs(p.g->fleet[size_t(v)].z-z)<2.5,"and his car stays there too",p.name+F(" %.1f %.1f",p.g->fleet[size_t(v)].z,z)); 
      // All of it wiped away: his car does not stay behind in the sky, it comes down and stands there, level.
      if(p.g->active==Foot && v!=p.g->active) { p.g->pencil.Clear(*p.g); double jump=0.,at=p.g->fleet[size_t(v)].z; for(int i=0;i<60*20;i++) { p.Step(); jump=std::max(jump,std::abs(p.g->fleet[size_t(v)].z-at)); at=p.g->fleet[size_t(v)].z; } const Pose& car=p.g->fleet[size_t(v)];
        Say(car.z>-.1 && std::abs(car.z-p.g->Floor(car.x,car.y,car.z+.3))<.1 && std::abs(car.pitch)<.05,"his car comes down when the road is wiped away",p.name+F(" %.1f floor %.1f pitch %.2f",car.z,p.g->Floor(car.x,car.y,car.z+.3),car.pitch)); Say(jump<.15,"gently",p.name+F(" %.2f",jump)); } }
    { Play p("back and forth on his own road up there"); // he backs up, comes back, and goes on at its end: it stays one road, and it carries him all the time
      const Vehicle v=Car(p,Gx(-1000.),Gy(62.),0.); p.Wait(.5); p.Take(); Control up; up.go=1.; up.up=1.; for(int i=0;i<60*6;i++) p.Step(up); Control level; level.go=1.; for(int i=0;i<60*3;i++) p.Step(level);
      double air=0.,low=1.e9; const auto step=[&](const Control& c) { p.Step(c); const Pose& me=p.g->fleet[size_t(v)]; air+=p.g->airborne && me.z-p.g->Floor(me.x,me.y,me.z)>.6?1./60.:0.; low=std::min(low,me.z); };
      Control back; back.brake=1.; for(int i=0;i<60*14 && p.g->fleet[size_t(v)].speed>-1.;i++) step(back); for(int i=0;i<60*5;i++) step(back); const double high=p.g->fleet[size_t(v)].z; for(int i=0;i<60*8;i++) step(level);
      std::printf("  back and forth: %.1f s in the air, never below %.1f, was at %.1f, %zu roads\n",air,low,high,p.g->pencil.lines.size()); Say(air<.4,"it carries him",p.name+F(" %.1f s",air)); Say(low>8.,"he stays up there",p.name+F(" %.1f",low));
      { Control away; away.pen.take=true; p.Step(away); } for(int i=0;i<60*70 && p.g->pencil.carpet.on;i++) p.Step(level); p.Wait(1.); Say(p.g->pencil.lines.size()==1,"it stays one road",p.name+F(" %.0f",double(p.g->pencil.lines.size())));
      for(const Line& l:p.g->pencil.lines) for(size_t i=2;i<l.nodes.size();i++) { const Node &a=l.nodes[i-2],&b=l.nodes[i]; Say(a.fx*b.fx+a.fy*b.fy>.6,"and does not turn back on itself",p.name+F(" at %.0f",double(i))); } }
    { Play p("over a cliff with the pencil out"); // a road of his own that stops in the air: with the pencil in his hand it goes on
      std::vector<Raw> h; for(int i=0;i<60;i++) h.push_back({Gx(-985.)+2.*i,Gy(62.),Surface(Gx(-985.),Gy(62.))+.2*i}); p.g->pencil.Add(*p.g,Sort::Road,0,h,false,true); const Vehicle v=Car(p,Gx(-983.),Gy(62.),0.); p.Take(); Control c; c.go=1.; double air=0.,far=0.; for(int i=0;i<60*14;i++) { p.Step(c); const Pose& me=p.g->fleet[size_t(v)]; if(p.g->airborne && me.z-p.g->Floor(me.x,me.y,me.z)>2.) air+=1./60.; far=std::max(far,me.x); }
      Say(far>Gx(-985.)+160. && air<.8,"the road goes on over nothing",p.name+F(" to %.0f, %.1f s in the air, z %.1f",far,air,p.g->fleet[size_t(v)].z)); }
}
// The two of them make one thing.
void OneThing()
{
    struct Two {
        Play a{"one thing"},b{"one thing"}; std::vector<std::pair<double,std::string>> ab,ba; double clock=100.;
        void Both(const Control& c,const Control& d) {
            clock+=1./60.; a.g->pencil.shared=clock; b.g->pencil.shared=clock+.01; a.Step(c); b.Step(d);
            for(auto& w:a.g->pencil.told) { ab.push_back({clock+.08,w}); }
            for(auto& w:b.g->pencil.told) { ba.push_back({clock+.08,w}); }
            a.g->pencil.told.clear(); b.g->pencil.told.clear();
            while(!ab.empty() && ab.front().first<=clock) { b.g->pencil.Heard(*b.g,0,ab.front().second); ab.erase(ab.begin()); }
            while(!ba.empty() && ba.front().first<=clock) { a.g->pencil.Heard(*a.g,1,ba.front().second); ba.erase(ba.begin()); }
        }
        void Wait(double s) { for(double u=0.;u<s;u+=1./60.) Both({},{}); }
        double Off() const { if(a.g->pencil.lines.size()!=1 || b.g->pencil.lines.size()!=1) return 98.; double off=0.; const Line &l=a.g->pencil.lines[0],&m=b.g->pencil.lines[0]; if(l.nodes.size()!=m.nodes.size() || l.sort!=m.sort) return 99.; for(size_t i=0;i<l.nodes.size();i++) off=std::max(off,std::hypot(l.nodes[i].x-m.nodes[i].x,l.nodes[i].y-m.nodes[i].y,l.nodes[i].z-m.nodes[i].z)); return off; }
        void Start() { a.g->pencil.Hello(1); b.g->pencil.Hello(0); Control take; take.pen.take=true; Both(take,take); }
        // One line of points, by one of them.
        void Draw(bool first,const std::function<Raw(double)>& at,double s,double* seen=nullptr) { for(double u=0.;u<s;u+=1./60.) { const Raw q=at(u/s); Control c=(first?a:b).Aim(q.x,q.y,q.z,true); if(first) Both(c,{}); else Both({},c); if(seen && u>s*.8) { const auto& o=(first?b:a).g->pencil.lines; if(!o.empty()) *seen=std::max(*seen,o.back().Long()); } } }
    };
    // Over the grass: there his eye and the place he means are the same.
    const auto on=[](double x,double y) { return Raw{x,y,Surface(x,y)}; };
    const auto one=[=](double t) { return on(Gx(-985.)+60.*t,Gy(62.)+10.*std::sin(t*3.)); };
    const Raw end=one(1.);
    { Two t; t.Start(); t.Draw(true,one,3.); t.Wait(1.5); const double had=t.a.g->pencil.lines.empty()?0.:t.a.g->pencil.lines[0].Long(); double seen=0.;
      t.Draw(false,[=](double q) { return on(end.x+60.*q,end.y-30.*q); },3.,&seen); t.Wait(2.);
      Say(seen>had+20.,"he sees his friend go on with his line",F("%.0f after %.0f",seen,had)); Say(t.Off()<.02,"one line, the same for both",F("%.2f",t.Off()));
      Say(t.a.g->pencil.lines[0].both && t.b.g->pencil.lines[0].both,"and it is of the two of them"); std::printf("  goes on where the other stopped: %.0f m, then %.0f m\n",had,t.a.g->pencil.lines[0].Long()); Judge(*t.a.g,t.a.g->pencil.lines[0],"one thing");
      // Tomorrow: both had it at home, and there is still only one.
      Two u; const std::string sa=t.a.g->pencil.Text(),sb=t.b.g->pencil.Text(); Say(!sa.empty() && sa==sb,"both save it"); u.a.g->pencil.Read(*u.a.g,sa); u.b.g->pencil.Read(*u.b.g,sb); u.Start(); u.Wait(2.); Say(u.a.g->pencil.lines.size()==1 && u.b.g->pencil.lines.size()==1,"tomorrow there is still one",F("%.0f %.0f",double(u.a.g->pencil.lines.size()),double(u.b.g->pencil.lines.size())));
      Say(!u.a.g->pencil.lines.empty() && !u.b.g->pencil.lines.empty() && u.a.g->pencil.lines[0].key==u.b.g->pencil.lines[0].key,"with one name"); }
    { Two t; t.Start(); const auto here=[=](double q) { return on(Gx(-985.)+50.*q,Gy(62.)-20.*q); }; const auto there=[=](double q) { return on(Gx(-985.)+110.-58.*q,Gy(62.)+30.-48.*q); };
      // At the same moment, from both sides towards each other.
      for(double u=0.;u<3.;u+=1./60.) { const Raw p=here(u/3.),q=there(u/3.); t.Both(t.a.Aim(p.x,p.y,p.z,true),t.b.Aim(q.x,q.y,q.z,true)); }
      t.Both({},{}); t.Wait(2.5); std::printf("  towards each other: %zu and %zu lines\n",t.a.g->pencil.lines.size(),t.b.g->pencil.lines.size()); Say(t.Off()<.02,"from two sides it becomes one",F("%.2f",t.Off())); }
}
void Together()
{
    Play a("two of them"),b("two of them"); std::vector<std::pair<double,std::string>> ab,ba; size_t letters=0,words=0;
    a.g->pencil.Hello(1); b.g->pencil.Hello(0); double clock=100.;
    const auto both=[&](const Control& c,const Control& d) {
        clock+=1./60.; a.g->pencil.shared=clock; b.g->pencil.shared=clock+.01; a.Step(c); b.Step(d);
        for(auto& w:a.g->pencil.told) { ab.push_back({clock+.08,w}); letters+=w.size(); ++words; Say(w.size()<=900,"no word is too long",F("%.0f",double(w.size()))); }
        a.g->pencil.told.clear();
        for(auto& w:b.g->pencil.told) ba.push_back({clock+.08,w});
        b.g->pencil.told.clear();
        while(!ab.empty() && ab.front().first<=clock) { b.g->pencil.Heard(*b.g,0,ab.front().second); ab.erase(ab.begin()); }
        while(!ba.empty() && ba.front().first<=clock) { a.g->pencil.Heard(*a.g,1,ba.front().second); ba.erase(ba.begin()); }
    };
    const auto wait=[&](double s) { for(double u=0.;u<s;u+=1./60.) both({},{}); };
    Control take; take.pen.take=true; both(take,take);
    double grew=0.; const auto at=[](double t) { return Raw{Gx(-985.)+150.*t,Gy(62.)+30.*std::sin(t*3.),5.+12.*std::sin(t*5.)}; };
    for(int i=0;i<300;i++) { const Raw q=at(i/300.); both(a.Aim(q.x,q.y,q.z,true),{}); if(i==250 && !b.g->pencil.lines.empty()) grew=b.g->pencil.lines[0].Long(); }
    wait(1.5);
    Say(grew>50.,"the other sees it grow while he draws",F("%.0f m",grew)); std::printf("  drawing: %zu words of %.0f letters in 5 s\n",words,double(letters)/std::max<size_t>(1,words));
    Say(a.g->pencil.lines.size()==1 && b.g->pencil.lines.size()==1,"both have the line","together"); if(a.g->pencil.lines.empty() || b.g->pencil.lines.empty()) return;
    const auto same=[&](const char* when) { double off=0.; const Line &l=a.g->pencil.lines[0],&m=b.g->pencil.lines[0]; if(l.nodes.size()!=m.nodes.size() || l.sort!=m.sort) off=99.; else for(size_t i=0;i<l.nodes.size();i++) off=std::max(off,std::abs(l.nodes[i].x-m.nodes[i].x)+std::abs(l.nodes[i].z-m.nodes[i].z));
        Say(off<.02,"and it is the same line",std::string(when)+F(" %.2f",off)); };
    same("drawn"); Say(b.g->pencil.lines[0].owner==1 && a.g->pencil.lines[0].owner==0,"each knows whose it is","together");
    // In the same train, side by side.
    Control use; use.use=true; b.g->fleet[Foot].x=a.g->fleet[Foot].x; b.g->fleet[Foot].y=a.g->fleet[Foot].y; both(use,{}); wait(3.); both({},use); wait(.5);
    Say(a.g->pencil.Busy() && b.g->pencil.Busy(),"both sit in it","together"); Say(a.g->pencil.seat!=b.g->pencil.seat,"not on each other's lap","together"); double apart=0.,beside=9.; int rode=0;
    for(int i=0;i<60*60 && a.g->pencil.Busy() && b.g->pencil.Busy();i++) { both({},{}); if(!a.g->pencil.Busy() || !b.g->pencil.Busy()) break; apart=std::max(apart,std::abs(a.g->pencil.lines[0].train.s-b.g->pencil.lines[0].train.s)); const Pose &p=a.g->fleet[Foot],&q=b.g->fleet[Foot]; beside=std::min(beside,std::hypot(p.x-q.x,p.y-q.y)); ++rode; }
    std::printf("  together in it for %d s, trains %.2f m apart at most, %.2f m beside each other\n",rode/60,apart,beside); Say(apart<3.5,"both see the train in the same place",F("%.1f",apart)); wait(8.);
    { Control c; c.pen.next=2; a.g->pencil.Change(*a.g,0,pen::Sort::Slide); both({},{}); wait(1.); same("changed"); }
    { b.g->pencil.Surprise(*b.g,3); wait(2.); Say(a.g->pencil.lines.size()==2 && b.g->pencil.lines.size()==2,"a surprise of the one is there for the other","together"); }
    Say(a.g->pencil.Text()!=b.g->pencil.Text() && !a.g->pencil.Text().empty(),"each saves his own","together");
    b.g->pencil.Rub(*b.g,0); wait(1.); Say(a.g->pencil.lines.size()==1 && a.g->pencil.lines[0].owner==2,"rubbed out by the other","together");
    // Somebody who comes later gets everything.
    { auto late=World(); late->pencil.Hello(0); b.g->pencil.told.clear(); b.g->pencil.Hello(2); for(const auto& w:b.g->pencil.told) late->pencil.Heard(*late,1,w); late->pencil.Finish(*late); Say(late->pencil.lines.size()==b.g->pencil.lines.size(),"who comes later gets every line","together"); }
    // Noise on the wire.
    Dice d; std::vector<std::string> real; a.g->pencil.told.clear(); a.g->pencil.Hello(1); real=a.g->pencil.told; real.push_back("B 77 0 1 -9850 620 40"); real.push_back("D 77 -9850,620,40 -9800,600,50"); real.push_back("G 77 2 100 10000"); real.push_back("I 77 3"); real.push_back("S 77 4"); real.push_back("O 77");
    for(int i=0;i<6000;i++) { std::string s=real[size_t(d(0.,double(real.size())))]; if(s.size()>160) s.resize(160); for(int k=0;k<2;k++) s[size_t(d(0.,double(s.size())))]=char(d(32.,126.)); a.g->pencil.Heard(*a.g,1,s); if(i%50==0) a.Step(); if(a.g->pencil.lines.size()>20) a.g->pencil.Clear(*a.g); }
    a.g->pencil.Gone(*a.g,1); a.Step();
}
// Surprise me: everywhere on the island, and every one of them has to be good.
void Wilds(int third)
{
    struct Spot2 { const char* name; double x,y; }; const auto city=[](const char* n,const char* place) { const auto* s=wijk::Find(place); return s?Spot2{n,s->x,s->y}:Spot2{n,Gx(-1000.),Gy(62.)}; };
    const Spot2 spots[]={{"home",Gx(-1000.),Gy(62.)},city("town","nieuw/plein"),city("old town","oud/Markt"),city("harbour","nieuw/haven"),city("park","nieuw/Stadspark"),{"mountain",SummitX+260.,SummitY+420.},{"summit",SummitX,SummitY},{"beach",BeachX,BeachY},{"runway",at::VX(325.),at::VY(60.)},{"volcano",VolcanoX+260.,VolcanoY-120.},{"at sea",-1250.,2150.}};
    double slow=0.; int n=0,loops=0,leaps=0,all=0,good=0; double metres=0.;
    int where=0; for(const Spot2& s:spots) { if(where++%3!=third) continue; for(int k=0;k<pen::Sorts;k++) {
        Play p(std::string("surprise ")+s.name+" "+pen::Of(pen::Sort(k)).id,s.x,s.y,k*.9); p.g->pencil.sort=pen::Sort(k); p.g->pencil.open=true;
        Control c; c.pen.wild=true; p.Step(c); for(int i=0;i<16;i++) p.Step(); slow=std::max(slow,p.worst); p.g->pencil.Finish(*p.g);
        Say(p.g->pencil.lines.size()==1,"there is always something",p.name); if(p.g->pencil.lines.empty()) continue;
        const Line& l=p.g->pencil.lines[0]; Judge(*p.g,l,p.name); Posts(p); ++n;
        // He has to see it come: a good piece of it lies before him, and not at the other end of the world.
        { const double yaw=k*.9; int before=0; double least=1.e9; for(const Node& q:l.nodes) { const double dx=q.x-s.x,dy=q.y-s.y,off=std::hypot(dx,dy); least=std::min(least,off); double a=std::atan2(dy,dx)-yaw; a=std::remainder(a,6.283185307179586); before+=off>8. && off<260. && std::abs(a)<.62; }
          ++all; good+=before>=20; if(before<20) std::printf("  little to see: %-34s %3d m of it before him, nearest %.0f m\n",p.name.c_str(),before,least); }
        loops+=l.loops; leaps+=l.leaps; metres+=l.Long();
        if(k==0) { p.Wait(1.); p.Ride(); }
    } }
    Say(good>=all*85/100,"a surprise stands before his eyes",F("%.0f",good)+F(" of %.0f",all));
    std::printf("surprises: %d, %d in his view, %.0f m each, %d loopings, %d leaps, the press takes %.1f ms at most\n",n,good,metres/std::max(1,n),loops,leaps,slow);
}
// What it costs, with everything full.
void Cost()
{
    // What a program does once, whoever asks for it first (the map of the coast): not the pencil's, and in the game long done before he draws.
    { Play first("before anything is drawn"); first.Wait(5.); std::printf("the first five seconds: worst picture %.1f ms, at %.2f s\n",first.worst,first.when); }
    Play p("twenty of them and a long one"); p.g->pencil.open=true; Dice d;
    std::vector<Raw> h; for(int i=0;i<500;i++) { const double a=i*.012; h.push_back({-600.+380.*std::cos(a)+i*.4,-200.+300.*std::sin(a),12.+10.*std::sin(i*.07)}); } p.g->pencil.Add(*p.g,pen::Sort::Coaster,0,h,false,true);
    for(int k=0;k<20;k++) { h.clear(); double x=Gx(-1050.)+30.*(k%7),y=Gy(20.)+40.*(k/7),a=k; for(int i=0;i<30;i++) { h.push_back({x,y,3.+d(0.,12.)}); a+=d(-.4,.4); x+=3.*std::cos(a); y+=3.*std::sin(a); } p.g->pencil.Add(*p.g,pen::Sort(k%pen::Sorts),k%6,h,false,true); }
    const double from=p.t; p.worst=p.sum=0.; p.pictures=0; p.Wait(5.); const double full=p.sum/p.pictures;
    Play q("nothing drawn"); q.Wait(5.); const double none=q.sum/q.pictures;
    std::printf("cost: %d lines, %d m: %.3f ms a picture with, %.3f without, worst %.2f at %.2f s\n",int(p.g->pencil.lines.size()),p.g->pencil.Metres(),full,none,p.worst,p.when-from);
    Say(full-none<.15,"it costs next to nothing",p.name+F(" %.3f",full-none)); Say(p.worst<9.,"no hiccup with them lying there",p.name+F(" %.1f",p.worst));
    // And while he draws two kilometres.
    p.worst=p.sum=0.; p.pictures=0; const auto at=[](double t) { return Raw{Gx(-985.)+55.*std::cos(t*70.),Gy(62.)+50.*std::sin(t*61.),12.+9.*std::sin(t*47.)}; }; p.Draw(at,20.);
    std::printf("drawing over all that: %.2f ms a picture, worst %.2f\n",p.sum/p.pictures,p.worst); Say(p.sum/p.pictures<1.2,"drawing keeps the picture smooth",p.name+F(" %.2f",p.sum/p.pictures)); Say(p.worst<9.,"no hiccup",p.name+F(" %.1f",p.worst));
}
// ---- The way he has it in the game: one button, a small hand (IslandPotloodMak.cpp).
constexpr double Pi_=3.141592653589793; double Clamp(double v,double a,double b) { return v<a?a:v>b?b:v; }
bool freely=false;                                           // the same hands without the help of IslandPotloodMak.cpp, to compare: Potlood kind7 vrij
void Child(int which)
{
    using Sort=pen::Sort;
    struct Kid : Play {
        explicit Kid(const std::string& n,double x=Gx(-1000.),double y=Gy(62.),double yaw=0.):Play(n,x,y,yaw) { Take(); }
        Dice luck{4242}; double sx=0.,sy=0.;
        Control At(double x,double y,bool draw,bool rub=false) { Control c=Aim(x,y,Ground0(x,y),draw); c.pen.easy=!freely; c.pen.rub=rub; return c; }
        void Easy(double s) { for(double u=0.;u<s;u+=1./60.) { Control c; c.pen.easy=true; Step(c); } }
        void Pick(Sort s) { Control c; c.pen.easy=true; c.pen.pick=int(s); Step(c); Say(g->pencil.sort==s,"that is the picture he picked",name); }
        void Undo() { Control c; c.pen.easy=true; c.pen.undo=true; Step(c); Easy(.4); }
        // With a hand that trembles.
        void Scribble(const std::function<Raw(double)>& at,double seconds) {
            const auto shake=[&]() { sx+=(luck(-1.6,1.6)-sx)*.15; sy+=(luck(-1.6,1.6)-sy)*.15; };
            const Raw a=at(0.); Step(At(a.x,a.y,false));
            for(double u=0.;u<=seconds;u+=1./60.) { shake(); const Raw r=at(u/seconds); Step(At(r.x+sx,r.y+sy,true)); }
            const Raw b=at(1.); for(int i=0;i<4;i++) Step(At(b.x,b.y,false)); Easy(2.5);
        }
        const std::vector<Line>& Lines() const { return g->pencil.lines; }
        void Good() { g->pencil.Finish(*g); for(const Line& l:Lines()) Judge(*g,l,name+" "+pen::Of(l.sort).id+(l.closed?" round":" open")+F(" %.0f m",l.Long())+F(" of %.0f points",double(l.hand.size()))); }
    };
    const double X=Gx(-1000.),Y=Gy(62.);
    const auto rounds=[&](double r,double turns,double drift=0.) { return [=](double t) { const double a=t*turns*2.*Pi_; return Raw{X+34.+drift*t+r*std::sin(a),Y+r-r*std::cos(a),0.}; }; };
    if(which==0) {
    for(Sort s:{Sort::Coaster,Sort::River,Sort::Road,Sort::Slide,Sort::Rainbow}) for(double r:{12.,20.}) {
        Kid p("rounds and rounds "+std::string(pen::Of(s).id)+F(" %.0f",r)); p.Pick(s); p.Scribble(rounds(r,6.),14.);
        Say(p.Lines().size()==1,"six rounds are one line",p.name+F(" %.0f",double(p.Lines().size()))); if(p.Lines().empty()) continue;
        const Line& l=p.Lines()[0]; Say(l.closed && l.Long()>70. && l.Long()<190.,"and that is one neat round",p.name+F(" %.0f m",l.Long())+(l.closed?"":" open")); p.Good();
    }
    { Kid p("scratching"); p.Pick(Sort::River); p.Scribble([&](double t) { return Raw{X+20.+34.*std::abs(std::fmod(t*16.,2.)-1.),Y+8.*t,0.}; },12.);
      Say(p.Lines().size()==1 && p.Lines()[0].Long()<90.,"scratching to and fro is one short river",p.name+F(" %.0f",p.Lines().empty()?0.:p.Lines()[0].Long())); p.Good(); }
    for(Sort s:{Sort::River,Sort::Coaster}) { Kid p("no end to it "+std::string(pen::Of(s).id)); p.Pick(s); double most=0.; p.Scribble([&](double t) { return Raw{X+20.+70.*std::sin(t*9.)*(.4+.6*t),Y-60.+120.*std::fmod(t*2.3,1.),0.}; },30.);
      for(const Line& l:p.Lines()) most=std::max(most,l.Long()); Say(p.Lines().size()<=2 && most<520.,"half a minute with the button down is one line of some length",p.name+F(" %.0f lines",double(p.Lines().size()))+F(" %.0f m",most)); p.Good(); }
    { Kid p("the same spot ten times"); p.Pick(Sort::River); for(int k=0;k<10;k++) { const double e=p.luck(-3.,3.); p.Scribble([&](double t) { return Raw{X+16.+60.*t,Y+e+12.*std::sin(t*5.),0.}; },2.5); }
      Say(p.Lines().size()<=2,"ten rivers on one spot are one or two",p.name+F(" %.0f",double(p.Lines().size()))); p.Good();
      const size_t was=p.Lines().size(); p.Undo(); p.Undo(); p.Easy(1.); Say(p.Lines().size()==was || p.Lines().size()==was+1,"twice the button and it is as it was",p.name); }
    { Kid p("a crossing stays"); p.Pick(Sort::Coaster); p.Scribble([&](double t) { const double a=t*2.*Pi_; return Raw{X+60.-38.*std::cos(a),Y-22.*std::sin(2.*a),0.}; },8.);
      Say(p.Lines().size()==1 && p.Lines()[0].closed && p.Lines()[0].Long()>170.,"a figure of eight is a figure of eight",p.name+F(" %.0f",p.Lines().empty()?0.:p.Lines()[0].Long())); p.Good(); }
    }
    if(which==1) {
    // A lift is straight, whatever way the pointer went.
    { Kid p("a lift"); p.Pick(Sort::Zip); p.Scribble([&](double t) { return Raw{X+14.+100.*t,Y+30.*std::sin(t*9.)*(1.-t),0.}; },4.);
      Say(p.Lines().size()==1,"one lift",p.name); if(p.Lines().size()==1) {
        const Line& l=p.Lines()[0]; const Node &a=l.nodes.front(),&b=l.nodes.back(); double bow=0.; const double d=std::hypot(b.x-a.x,b.y-a.y);
        for(const Node& n:l.nodes) bow=std::max(bow,std::abs((n.x-a.x)*(b.y-a.y)-(n.y-a.y)*(b.x-a.x))/d);
        Say(bow<2.5,"the cable is straight",p.name+F(" %.1f",bow)); Say(std::hypot(b.x-X-114.,b.y-Y)<9.,"and ends where he pointed",p.name+F(" %.1f",std::hypot(b.x-X-114.,b.y-Y))); Say(std::hypot(a.x-X-14.,a.y-Y)<7.,"and begins where he began",p.name+F(" %.1f",std::hypot(a.x-X-14.,a.y-Y)));
      } p.Good();
      p.Scribble([&](double t) { return Raw{X+16.+100.*t,Y+4.,0.}; },2.); Say(p.Lines().size()==1,"the same lift again takes its place",p.name+F(" %.0f",double(p.Lines().size())));
      p.Scribble([&](double t) { return Raw{X+16.+90.*t,Y+44.,0.}; },2.); Say(p.Lines().size()==2,"another one beside it is another one",p.name+F(" %.0f",double(p.Lines().size()))); p.Good();
      p.Wait(2.); int seated=0; for(const Line& l:p.Lines()) seated+=l.Cars()>0; Say(seated==2,"with chairs",p.name); }
    // The mouse over the screen, as the game shows it with the pencil in his hand (UIslandPenShow::Above): sizes in parts of the picture.
    const auto screen=[&](Kid& p,double sx,double sy,bool draw) { Control c; c.pen.easy=!freely; const Pose& m=p.g->fleet[Foot]; const double tilt=-.31,half=std::tan(38.*Pi_/180.),r=(sx-.5)*2.*half,u=(.5-sy)*2.*half*9./16.,f=std::cos(tilt)-u*std::sin(tilt),v=std::sin(tilt)+u*std::cos(tilt),n=std::sqrt(f*f+r*r+v*v);
      c.pen.aimed=true; c.pen.draw=draw; c.pen.eye[0]=m.x-13.; c.pen.eye[1]=m.y; c.pen.eye[2]=m.z+8.2; c.pen.line[0]=f/n; c.pen.line[1]=r/n; c.pen.line[2]=v/n; p.Step(c); };
    const auto mouse=[&](Kid& p,double seconds,const std::function<std::array<double,2>(double)>& at) { for(double u=0.;u<seconds;u+=1./60.) { const auto q=at(u); screen(p,q[0],q[1],true); } const auto q=at(seconds); for(int i=0;i<4;i++) screen(p,q[0],q[1],false); p.Easy(2.5); };
    for(Sort s:{Sort::Coaster,Sort::River,Sort::Rainbow}) { Kid p("rounds on the screen "+std::string(pen::Of(s).id)); p.Pick(s); mouse(p,4.8,[](double T) { T+=1.; return std::array<double,2>{.5+.13*std::sin(T*3.1)+.012*std::sin(T*17.),.52+.10*std::cos(T*3.1)+.01*std::sin(T*23.)}; });
      if(!p.Lines().empty()) std::printf("  %s: %.0f m, %d loopings, %zu points%s\n",p.name.c_str(),p.Lines()[0].Long(),p.Lines()[0].loops,p.Lines()[0].hand.size(),p.Lines()[0].closed?" round":"");
      Say(p.Lines().size()==1 && (p.Lines()[0].closed || p.Lines()[0].loops) && p.Lines()[0].loops<4 && p.Lines()[0].Long()<260.,"one neat round, or loopings",p.name+F(" %.0f lines",double(p.Lines().size()))+F(" %.0f m",p.Lines().empty()?0.:p.Lines()[0].Long())); p.Good(); }
    for(Sort s:{Sort::Coaster,Sort::Zip,Sort::Road}) { Kid p("a stroke over the screen "+std::string(pen::Of(s).id)); p.Pick(s); mouse(p,1.6,[](double T) { return std::array<double,2>{.30+.36*T/1.6,.68-.20*T/1.6}; });
      Say(p.Lines().size()==1 && p.Lines()[0].Long()>16. && p.Lines()[0].Long()<120.,"a line of some size",p.name+F(" %.0f m",p.Lines().empty()?0.:p.Lines()[0].Long())); p.Good(); if(!p.Lines().empty()) std::printf("  %s %.0f m\n",p.name.c_str(),p.Lines()[0].Long()); }
    // A small stroke is something to ride on as well, and a tap is nothing.
    for(Sort s:{Sort::Coaster,Sort::River,Sort::Road,Sort::Zip}) { Kid p("a small stroke "+std::string(pen::Of(s).id)); p.Pick(s); p.Scribble([&](double t) { return Raw{X+14.+7.*t,Y+2.*t,0.}; },1.);
      Say(p.Lines().size()==1 && p.Lines()[0].Long()>24.,"it grows to a real one",p.name+F(" %.0f lines",double(p.Lines().size()))+F(" %.0f m",p.Lines().empty()?0.:p.Lines()[0].Long())); p.Good();
      const size_t had=p.Lines().size(); p.Scribble([&](double) { return Raw{X+20.,Y+40.,0.}; },.3); Say(p.Lines().size()==had,"a tap draws nothing",p.name); }
    // Picking, undoing and rubbing out.
    { Kid p("the buttons"); p.Pick(Sort::Coaster); const auto one=[&](double y) { p.Scribble([&,y](double t) { return Raw{X+18.+60.*t,Y+y,0.}; },2.); };
      one(0.); p.Pick(Sort::River); p.Step(p.At(X+40.,Y,false)); Say(p.Lines().size()==1 && p.Lines()[0].sort==Sort::Coaster,"another picture leaves the old line alone",p.name);
      one(26.); one(-26.); Say(p.Lines().size()==3,"three",p.name+F(" %.0f",double(p.Lines().size())));
      p.Undo(); Say(p.Lines().size()==2,"one press and the last is gone",p.name); p.Undo(); p.Easy(1.); Say(p.Lines().size()==3,"and one press and it is back",p.name+F(" %.0f",double(p.Lines().size())));
      for(int k=0;k<20;k++) p.Undo(); p.Easy(1.); Say(p.Lines().size()>=2,"hammering on it does not eat what he made",p.name+F(" %.0f",double(p.Lines().size())));
      const size_t had=p.Lines().size();
      for(double u=0.;u<2.5;u+=1./60.) p.Step(p.At(X+45.,Y-40.+80.*u/2.5,false,true)); Say(p.Lines().empty(),"one sweep of the gum over all of them",p.name+F(" %.0f",double(p.Lines().size())));
      p.Undo(); p.Easy(1.); Say(p.Lines().size()==had,"and one press brings them all back",p.name+F(" %.0f",double(p.Lines().size())));
      p.Step(p.At(X+45.,Y+90.,false,true)); p.Easy(.2); Say(p.Lines().size()==had,"the gum on empty grass does nothing",p.name);
      p.Pick(Sort::Rainbow); for(int k=0;k<pen::Sorts;k++) { Control c; c.pen.easy=true; c.pen.next=1; p.Step(c); bool in=false; for(Sort s:pen::Row) in=in || s==p.g->pencil.sort; Say(in,"only the pictures of the row",p.name); } p.Good(); }
    }
    // And everything at once, for minutes.
    if(which>1) for(uint32_t seed=uint32_t(which)*2u-3u;seed<uint32_t(which)*2u-1u;seed++) { Kid p("a wild hand "+std::to_string(seed),seed%2?X:-1250.,seed%2?Y:2150.); p.luck.s=seed*977u; double x=30.,y=0.,vx=0.,vy=0.,hold=0.; bool draw=false,rub=false; size_t most=0;
      for(double u=0.;u<90.;u+=1./60.) {
          if((hold-=1./60.)<0.) { hold=p.luck(.2,4.); const double what=p.luck(0.,1.); draw=what<.62; rub=what>.92; if(p.luck(0.,1.)<.3) { Control c; c.pen.easy=true; c.pen.pick=int(pen::Row[int(p.luck(0.,5.99))]); p.Step(c); } if(p.luck(0.,1.)<.15) p.Undo(); }
          vx+=(p.luck(-90.,90.)-vx)*.08; vy+=(p.luck(-90.,90.)-vy)*.08; x=Clamp(x+vx/60.*4.,8.,110.); y=Clamp(y+vy/60.*4.,-60.,60.);
          const Pose& me=p.g->fleet[Foot]; p.Step(p.At(me.x+x,me.y+y,draw,rub)); most=std::max(most,p.Lines().size()); }
      p.Easy(3.); double longest=0.; for(const Line& l:p.Lines()) longest=std::max(longest,l.Long()); Say(longest<1250.,"no line without an end",p.name+F(" %.0f",longest));
      std::printf("  %s: %d lines at most, %d at the end, longest %.0f m, slowest picture %.1f ms\n",p.name.c_str(),int(most),int(p.Lines().size()),longest,p.worst); p.Good(); }
}

}

int main(int argc,char** argv)
{
    const char* dir=argc>2 && !std::strcmp(argv[1],"teken")?argv[2]:nullptr;
    freely=argc>2 && !std::strcmp(argv[2],"vrij");
    const char* part=argc>1 && !dir?argv[1]:""; const auto all_=[&](const char* n) { return !*part || !std::strcmp(part,n); };
    if(dir || all_("vormen")) Shapes(dir);
    if(!dir && all_("handen")) Hands();
    if(!dir && all_("rijden")) { Berths(); OverIt(); }
    if(!dir && all_("heuvel")) Land1();
    if(!dir && all_("rollen")) Unrolls();
    if(!dir && all_("samen")) { North=-1622.; Together(); OneThing(); North=-1762.; }
    for(int k=0;k<(*part?14:5);k++) if(!dir && all_(("kind"+std::to_string(k)).c_str())) { North=k==1?-1722.:-1762.; Child(k); }      // 1: beside the first spot his lift goes under the race track (on the old land just so)
    North=-1762.;
    if(!dir && all_("wild")) Wilds(0);
    if(!dir && all_("wild2")) Wilds(1);
    if(!dir && all_("wild3")) Wilds(2);
    if(!dir && all_("kosten")) Cost();
    std::sort(knots.begin(),knots.end(),[](const auto& a,const auto& b) { return a.first>b.first; }); for(size_t i=0;i<knots.size() && i<14;i++) std::printf("  through itself %5.0f times: %s\n",knots[i].first,knots[i].second.c_str());
    std::printf("worst: turn %.3f twist %.3f  under the ground %.2f  over the road %.2f short  %.1f..%.1f g, sideways %.1f  %.1f..%.1f m/s  through itself %.0f\n",all.turn,all.twist,all.ground,all.road,all.heavy,all.light,all.side,all.slow,all.fast,all.self);
    if(bad) { std::printf("%d wrong\n",bad); return 1; }
    std::printf("the pencil is fine\n");
    return 0;
}
