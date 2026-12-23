// The voyage of the cruise ship: is there water under her all the way, is the trip smooth, does she always come home, and do two screens agree?
#include "../Source/Eiland/IslandInner.h"
#include "../Source/Eiland/IslandReis.h"
#include <cstdio>
#include <cmath>
#include <deque>
#include <random>
#include <cstdlib>
#include <vector>
using namespace island;
namespace island { namespace reis { extern double (*Bottom)(double,double); } }
#define Terrain reis::Bottom
// The new land, when its file lies there (REIS_LAND=land7/k1.f32): 1281 x 981 heights, 10 m apart, from (-6400,-4900). The basin of the ship is dredged in IslandSim.cpp.
static std::vector<float> Grid;
static double NewLand(double x,double y)
{
    const double u=std::min(1279.,std::max(0.,(x+6400.)/10.)),v=std::min(979.,std::max(0.,(y+4900.)/10.)); const int i=int(u),j=int(v); const double f=u-i,g=v-j;
    const auto at=[&](int a,int b) { return double(Grid[size_t(b)*1281+size_t(a)]); };
    double h=(at(i,j)*(1-f)+at(i+1,j)*f)*(1-g)+(at(i,j+1)*(1-f)+at(i+1,j+1)*f)*g;
    if(x>-380. && x<QuayEdge && std::abs(y-LinerY)<262.) h=std::min(h,-7.);
    return h;
}
static int bad=0;
static void Say(bool ok,const char* what) { if(!ok) { ++bad; std::printf("  WRONG: %s\n",what); } }

struct Seen { double most=0.,jerk=0.,spin=0.,aside=0.,deep=-99.,time=0.,way=0.,top=0.; int dry=0; char at[80]="",ta[80]=""; };
template<class Wheel> static Seen Sail(Wheel hand,unsigned seed)
{
    std::mt19937 dice(seed); Voyage v; Seen out;
    Say(v.Cast(),"she casts off"); Say(!v.Cast(),"only once");
    const double dt=1./60.;
    double px=v.x,py=v.y,pyaw=v.yaw,vx=0.,vy=0.,w=0.; int frames=0;
    while(v.stage!=Voyage::Moored && frames<60*60*30) {
        double wheel=0.,gas=0.; hand(v,dice,frames*dt,wheel,gas);
        v.Step(dt,wheel,gas,.3); ++frames;
        const double ux=(v.x-px)/dt,uy=(v.y-py)/dt; double turn=v.yaw-pyaw; while(turn>3.2) turn-=6.283185307; while(turn<-3.2) turn+=6.283185307; turn/=dt;
        out.most=std::max(out.most,std::hypot(ux,uy)); if(std::hypot(ux-vx,uy-vy)/dt>out.jerk && v.speed>.4) { out.jerk=std::hypot(ux-vx,uy-vy)/dt; std::snprintf(out.at,80,"part %d at %.1f, %.2f m/s",v.stage,v.s,v.speed); } out.spin=std::max(out.spin,std::abs(turn)); if(std::abs(turn-w)/dt>out.top && v.speed>.4) { out.top=std::abs(turn-w)/dt; std::snprintf(out.ta,80,"part %d at %.1f, %.2f m/s, side %.1f drift %.2f",v.stage,v.s,v.speed,v.side,v.drift); }
        out.aside=std::max(out.aside,std::abs(v.side)); out.way+=std::hypot(ux,uy)*dt;
        px=v.x; py=v.y; pyaw=v.yaw; vx=ux; vy=uy; w=turn;
        if(frames%30==0 && v.Away()) for(double b:{-183.,-90.,0.,90.,183.}) for(double a:{-22.,22.}) {
            double x=LinerX+a*(std::abs(b)>150.?.3:1.),y=LinerY+b,z=0.; v.OutFlat(x,y); const double g=Terrain(x,y); out.deep=std::max(out.deep,g); if(g>-1.) ++out.dry; (void)z;
        }
    }
    out.time=frames*dt;
    Say(v.stage==Voyage::Moored && v.trips==1,"she is back at the quay");
    Say(std::abs(v.x-LinerX)+std::abs(v.y-LinerY)+std::abs(v.yaw)<1e-9,"exactly where she lay");
    return out;
}
static void Print(const char* name,const Seen& s)
{
    std::printf("%-10s %5.1f min  %5.2f km  up to %4.1f m/s  change %.2f m/s2  turns up to %.2f deg/s (change %.2f)  aside %3.0f m  shallowest ground under her %.1f m, points without water %d\n             [%s] [%s]\n",
        name,s.time/60.,s.way/1000.,s.most,s.jerk,s.spin*57.3,s.top*57.3,s.aside,s.deep,s.dry,s.at,s.ta);
}
int main()
{
    if(const char* name=std::getenv("REIS_LAND")) if(FILE* file=std::fopen(name,"rb")) { Grid.resize(1281*981); if(std::fread(Grid.data(),4,Grid.size(),file)==Grid.size()) { reis::Bottom=NewLand; std::puts("on the new land"); } std::fclose(file); }
    const SeaWay& c=TheSeaWay();
    std::printf("astern %.0f m, ahead %.0f m\n",SeaWay::Long(c.astern),SeaWay::Long(c.ahead));
    for(const auto* w:{&c.astern,&c.ahead}) {
        double sharp=0.,at=0.,high=-99.,where=0.,gap=0.;
        for(size_t i=0;i<w->size();i++) {
            const auto& p=(*w)[i];
            if(std::abs(p.bend)>sharp) { sharp=std::abs(p.bend); at=double(i)*10.; }
            for(double b:{-183.,-90.,0.,90.,183.}) for(double a:{-24.,24.}) { const double x=p.x+a*std::cos(p.yaw)-b*std::sin(p.yaw),y=p.y+a*std::sin(p.yaw)+b*std::cos(p.yaw),g=Terrain(x,y); if(g>high) { high=g; where=double(i)*10.; } }
            if(i) gap=std::max(gap,std::abs(std::hypot(p.x-(*w)[i-1].x,p.y-(*w)[i-1].y)-10.));
        }
        std::printf("  sharpest bend %.0f m at %.0f m, highest ground under her %.1f m at %.0f m, points off by %.2f m\n",1./std::max(1e-9,sharp),at,high,where,gap);
    }
    std::printf("  room to steer:"); for(size_t i=0;i<c.ahead.size();i+=40) std::printf(" %.0f/%.0f",c.ahead[i].left,c.ahead[i].right); std::printf("\n");
    const Seen calm=Sail([](Voyage&,std::mt19937&,double,double&,double&){},1); Print("alone",calm);
    const Seen fast=Sail([](Voyage&,std::mt19937&,double,double& w,double& g){ g=1.; w=0.; },2); Print("full",fast);
    double held=0.; int go=0;
    const Seen wild=Sail([&](Voyage&,std::mt19937& d,double t,double& w,double& g){ if(t>held) { held=t+.3+double(d()%300)/100.; go=int(d()%9); } w=go%3-1; g=go/3-1; },3); Print("child",wild);
    const Seen left=Sail([](Voyage&,std::mt19937&,double,double& w,double& g){ w=-1.; g=.3; },4); Print("left",left);
    const Seen right=Sail([](Voyage&,std::mt19937&,double,double& w,double& g){ w=1.; g=.3; },5); Print("right",right);
    for(const Seen& s:{calm,fast,wild,left,right}) { Say(s.jerk<6.,"no jerk in her speed"); Say(s.top*57.3<12.,"no jerk in how she turns"); Say(s.spin*57.3<5.,"she turns as a big ship"); Say(s.dry==0,"water all the way"); }
    // In() undoes Out(), also when she rolls.
    {
        Voyage v; v.Cast(); double worst=0.; std::mt19937 d(9);
        for(int i=0;i<60*200;i++) { v.Step(1./60.,std::sin(i*.01),.1,1.); if(i%50) continue; double x=LinerX+double(d()%48)-24.,y=LinerY+double(d()%360)-180.,z=double(d()%60)-4.,a=x,b=y,e=z; v.Out(a,b,e); v.In(a,b,e); worst=std::max(worst,std::abs(a-x)+std::abs(b-y)+std::abs(e-z)); }
        std::printf("in after out: %.2e m\n",worst); Say(worst<1e-6,"In undoes Out");
        Say(v.Hits(v.x,v.y,0.) && !v.Hits(v.x+400.,v.y,0.),"her hull is where she is");
    }
    // Two screens: the second hears twice a second, .12 s late, with the picture rates 60 and 47.
    {
        Voyage a,b; std::mt19937 d(5); std::deque<std::pair<double,Voyage::Word>> post; a.Cast(); double tb=0.,told=0.,worst=0.,sum=0.,step=0.; int n=0; double lx=b.x,ly=b.y,lv=0.; double aim=0.,wheel=0.; int parts=0;
        for(double t=0.;t<900. && !(a.stage==Voyage::Moored && t>30. && b.stage==Voyage::Moored);t+=1./60.) {
            if(t>aim) { aim=t+1.+double(d()%200)/100.; wheel=int(d()%3)-1; }
            const int was=a.stage; a.Step(1./60.,wheel,.2,.3);
            if(t>told || was!=a.stage) { told=t+.5; post.push_back({t+.12,a.Tell()}); }
            while(!post.empty() && post.front().first<=t) { b.Hear(post.front().second,.12); post.pop_front(); }
            while(tb+1./47.<=t) { tb+=1./47.; b.Step(1./47.,a.helm,0.,.3); const double u=std::hypot(b.x-lx,b.y-ly)*47.; if(b.Away()) step=std::max(step,std::abs(u-lv)); lv=u; lx=b.x; ly=b.y; }
            if(a.stage!=b.stage) ++parts;
            else if(a.Away()) { const double g=std::hypot(a.x-b.x,a.y-b.y); worst=std::max(worst,g); sum+=g; ++n; }
        }
        std::printf("two screens: her place differs %.2f m on average, %.2f at most; another part of the trip %.2f s in all; largest step in speed on the second %.2f m/s\n",sum/std::max(1,n),worst,parts/60.,step);
        Say(worst<4. && step<4. && a.stage==Voyage::Moored && b.stage==Voyage::Moored && b.trips==1,"both sail the same trip");
    }
    std::printf(bad?"Reis: %d wrong\n":"Reis ok\n",bad);
    return bad?1:0;
}
