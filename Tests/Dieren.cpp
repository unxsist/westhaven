// The animals he rides on: a robot child climbs on every one of them, rides through the real city, over the hills, through the
// sea and the air, bumps into everything and gets off everywhere. DIEREN_MINUTES=60 rides that long (6 minutes without it),
// DIEREN_WHO=1 only that one, DIEREN_SEED=7 only that ride, DIEREN_TRACE=1 says what happens.
#include "IslandSim.h"
#include "IslandDieren.h"
#include "IslandDierenView.h"
#include "IslandView.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#define main ChildMain
#include "Child.cpp"
#undef main

namespace
{
int poor=0; bool loud=false;
void Must(bool good,const std::string& what) { if(!good) { ++poor; if(poor<60) std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Frame=1./60.;
using Doet=Dieren::Doet;
struct Rand { unsigned s; double operator()() { s=s*1664525u+1013904223u; return double(s>>8)*(1./16777216.); } };

struct Toll { double seconds=0.,stuck=0.,longest=0.,gas=0.,far=0.,leap=0.,turn=0.,turnkick=0.,hop=0.,blind=0.,wall=0.; int bumps=0; std::string where; };

// Looks along with every picture: nothing jumps, nobody is in a wall, and the picture stays calm.
struct Oog {
    DierenView view; bool on=false; double x=0.,y=0.,z=0.,cx=0.,cy=0.,cz=0.,cyaw=0.,rate=0.; int skip=0; sight::Chase chase; sight::Lens lens;
    void See(const Game& g,Toll& t,const char* who,double at)
    {
        const Dieren& d=g.dieren; const bool now=d.Busy();
        if(!now) { on=false; return; }
        const Dieren::Seat s=d.Sits(); const bool fresh=!on;
        if(fresh) { view.x=s.x-4.5*std::cos(g.fleet[Foot].yaw); view.y=s.y-4.5*std::sin(g.fleet[Foot].yaw); view.z=s.z+1.; view.yaw=g.fleet[Foot].yaw; view.pitch=-.15; view.fov=76.; skip=2; }
        view.Step(g,d,0.,0.,Frame,fresh);
        Must(std::isfinite(s.x+s.y+s.z+s.fx+s.uz+view.x+view.y+view.z+view.yaw+view.pitch+view.fov),std::string(who)+" and its picture are somewhere");
        if(on && skip--<=0) {
            const double step=std::hypot(std::hypot(s.x-x,s.y-y),s.z-z); if(step>t.leap) { t.leap=step; if(loud && step>1.2) std::printf("  %s leaps %.2f m at %.1f s, %.0f %.0f %.1f stap %d\n",who,step,at,s.x,s.y,s.z,int(d.stap)); }
            const double turn=std::abs(Wrap(view.yaw-cyaw))/Frame; t.turn=std::max(t.turn,turn); t.turnkick=std::max(t.turnkick,std::abs(turn-rate)/Frame); rate=turn;
            const double hop=std::hypot(std::hypot(view.x-cx,view.y-cy),view.z-cz)-std::abs(d.Pace())*Frame*1.35; if(loud && hop>.3) std::printf("  lens hops %.2f m at %.2f s, from %.1f %.1f %.1f to %.1f %.1f %.1f, stap %d, he %.1f %.1f %.1f\n",hop,at,cx,cy,cz,view.x,view.y,view.z,int(d.stap),s.x,s.y,s.z); t.hop=std::max(t.hop,hop);
            // Is the lens in something, and does it see him?
            const sight::Point eye{view.x,view.y,view.z},him{s.x,s.y,s.z+.5}; bool inside=false; g.crash.Walls(g.walls).Near(eye.x,eye.y,.1,[&](int i) { inside|=sight::Within(g.walls[size_t(i)],eye,.02) && !sight::Post(g.walls[size_t(i)]); }); if(inside) t.wall+=Frame;
            if(sight::Walls(g,him,eye,.05)<.98 || (sight::Land(g,him,eye,-1.e9,0.)<.98)) t.blind+=Frame;
        }
        x=s.x; y=s.y; z=s.z; cx=view.x; cy=view.y; cz=view.z; cyaw=view.yaw; on=true;
    }
};
void Tick(Game& g,const Control& c) { g.Step(c,Frame); }

// He walks up to that animal, presses E and sits on it.
bool Mount(Game& g,int who,const char* name)
{
    Dieren& d=g.dieren; const auto& b=d.all[size_t(who)]; const auto& a=Dieren::Van(who); Pose& p=g.fleet[Foot];
    g.SetActiveForTest(Foot); const double side=a.half*b.scale+1.2; p.x=b.x-side*std::sin(b.yaw); p.y=b.y+side*std::cos(b.yaw); p.z=a.waar==Dieren::Waar::Zee?-1.:g.Floor(p.x,p.y,b.z+1.); p.speed=p.vz=0.; g.airborne=false; p.yaw=b.yaw-1.57; g.swim=a.waar==Dieren::Waar::Zee;
    for(int n=0;n<20;n++) Tick(g,{});
    for(int again=0;again<4 && !d.Busy();again++) { int near=-1; const auto o=d.Near(g,&near); if(o==Dieren::Offer::Nothing || near!=who) { for(int n=0;n<30;n++) Tick(g,{}); continue; } Control c; c.use=true; Tick(g,c); }
    if(!d.Busy()) { Must(false,std::string(name)+" lets him on"); std::printf("     he is at %.1f %.1f %.1f, it at %.1f %.1f %.1f doing %d, swims %d\n",p.x,p.y,p.z,b.x,b.y,b.z,int(b.what),int(g.swim)); return false; }
    double t=0.; while(d.Busy() && !d.Rides() && t<8.) { Tick(g,{}); t+=Frame; }
    Must(d.Rides(),std::string(name)+" stands up with him"); if(loud) std::printf("  %s: he sits after %.1f s\n",name,t);
    Must(t<(who==Dieren::Lang || who==Dieren::Olifant?5.6:3.2),std::string(name)+" takes too long");
    return d.Rides();
}
// And off again, wherever he is.
void Dismount(Game& g,const char* name)
{
    Dieren& d=g.dieren; double t=0.; while(d.Busy() && t<14.) { Control c; c.use=!(int(t*60.)%30); if((d.mount==Dieren::Vlieg || d.mount==Dieren::Draak) && t<9.) c.brake=1.; Tick(g,c); t+=Frame; }
    Must(!d.Busy(),std::string(name)+" lets him off"); if(d.Busy()) { d.Drop(g); return; }
    for(int n=0;n<40;n++) Tick(g,{});
    const Pose& p=g.fleet[Foot]; Must(std::isfinite(p.x+p.y+p.z),std::string(name)+": he is somewhere");
    if(!g.airborne && !g.Swimming()) { Must(!g.Obstructed(p.x,p.y,p.z+.6,.2),std::string(name)+" puts him down in a wall, at "+std::to_string(int(p.x))+" "+std::to_string(int(p.y))+" "+std::to_string(int(p.z))); }
}

Toll Ride(Game& g,int who,double seconds,unsigned seed,bool goalless=false)
{
    Dieren& d=g.dieren; Rand r{seed*7919u+13u}; Toll t; Oog oog; Control c; double hold=0.,still=0.,x0=0.,y0=0.; const char* name=Dieren::Van(who).name; const double startX=g.fleet[Foot].x,startY=g.fleet[Foot].y; (void)goalless;
    double mark=0.,mx=0.,my=0.; int bonks=d.bonks;
    for(double at=0.;at<seconds && d.Busy();at+=Frame) {
        if((hold-=Frame)<0.) {
            hold=.5+2.8*r(); c={}; const double k=r(); c.go=k<.82?1.:0.; c.brake=k>.93?1.:0.; c.steer=r()<.5?0.:r()<.5?-1.:1.; c.boost=r()<.4; c.up=r()<.16?(r()<.5?1.:-1.):0.;
            if(Dieren::Van(who).waar==Dieren::Waar::Lucht) { c.up=r()<.35?1.:r()<.25?-1.:0.; }
            // Every now and then he wants to go somewhere: away from the edge of the world.
        }
        Control now=c; now.jump=who!=Dieren::Lang && r()<Frame*.35; now.horn=r()<Frame*.15; now.whistle=r()<Frame*.03; Tick(g,now); oog.See(g,t,name,at);
        const auto& b=d.all[size_t(who)]; t.seconds+=Frame; if(!d.Rides()) continue;
        Must(b.z>-90. && b.z<2000. && std::abs(b.x)<5200. && std::abs(b.y)<5200.,std::string(name)+" stays on the map");
        if(now.go>.5) t.gas+=Frame;
        // Does it get on at all? Two seconds of pushing without a metre of way.
        if(now.go>.5) { if(still<=0.) { x0=b.x; y0=b.y; } still+=Frame; if(std::hypot(b.x-x0,b.y-y0)>1.2) { still=1.e-9; x0=b.x; y0=b.y; } if(still>2.) { t.stuck+=Frame; if(still>t.longest) { t.longest=still; t.where=std::to_string(int(b.x))+" "+std::to_string(int(b.y))+" "+std::to_string(int(b.z)); } } } else still=0.;
        if((mark+=Frame)>10.) { mark=0.; if(loud) std::printf("   %5.0f s %7.1f %7.1f %6.1f  %4.1f m/s %s%s\n",at,b.x,b.y,b.z,b.speed,b.air?"air ":"",b.swims?"swims":""); mx=b.x; my=b.y; }
    }
    (void)mx; (void)my; t.bumps=d.bonks-bonks; t.far=std::hypot(d.all[size_t(who)].x-startX,d.all[size_t(who)].y-startY);
    std::printf("%-12s seed %u: %3.0f s, %4.0f m away, gas %3.0f s, stuck %4.1f s (longest %.1f at %s), bumps %d, seat jumps %.2f m, view turns %.0f deg/s, hops %.2f m, blind %.1f s, in a wall %.1f s\n",name,seed,t.seconds,t.far,t.gas,t.stuck,t.longest,t.where.c_str(),t.bumps,t.leap,t.turn*57.3,t.hop,t.blind,t.wall);
    return t;
}
// Whatever was bent stands again a while after they are gone.
void Straight(Game& g,int posts,const char* name)
{
    for(int n=0;n<900 && !g.dieren.knikken.empty();n++) Tick(g,{});
    int bent=0; for(const auto& f:g.crash.frails) bent+=f.down && f.body<0; Must(bent==0,std::string(name)+" leaves "+std::to_string(bent)+" things bent"); (void)posts;
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);      // not _IOLBF with 0: Windows stops the program for that, without a word
    loud=std::getenv("DIEREN_TRACE")!=nullptr; const char* env=std::getenv("DIEREN_MINUTES"); const double minutes=env?std::atof(env):6.; const char* only=std::getenv("DIEREN_WHO"); const char* one=std::getenv("DIEREN_SEED");
    const char* stuk=std::getenv("DIEREN_PART"); const int deel=stuk?std::atoi(stuk):0;      // 1 the rides, 2 the egg and the whistle, 3 behind a friend and what it costs; 0 everything
    auto master=Build(); master->weather.hour=.45;
    // ---- What he keeps.
    {
        Dieren a,b; a.kent=5u|1u<<Dieren::Klein; a.last=2; a.uit=true; a.groei=.375; b.Unpack(a.Pack()); Must(b.kent==a.kent && b.last==2 && b.uit && std::abs(b.groei-.375)<1.e-9,"the save comes back"); b.Unpack(""); Must(b.kent==0 && !b.uit && b.last==-1,"an old save is a new start"); b.Unpack("99999999999999,77,9,99999"); Must(b.groei<=1. && b.last==-1,"a strange save does no harm");
    }
    int part=0; const auto begin=std::chrono::steady_clock::now();
    // ---- Everybody once: on, a ride, off.
    int many=0; for(int i=0;i<Dieren::Count;i++) many+=Dieren::Er(i); const double each=std::max(12.,minutes*60./many);
    std::map<int,Toll> all;
    for(int i=0;i<Dieren::Count;i++) {
        if(!Dieren::Er(i) || deel>1 || (only && std::atoi(only)!=i)) continue;
        const int rides=std::max(1,int(each/45.)); 
        for(int n=0;n<rides;n++) {
            const unsigned seed=one?unsigned(std::atoi(one)):unsigned(100*i+n+1);
            auto g=std::make_unique<Game>(*master); Dieren& d=g->dieren; if(i==Dieren::Klein) { d.uit=true; d.groei=.8; }
            Tick(*g,{}); if(i==Dieren::Klein) { d.all[size_t(i)].what=Doet::Volgt; }
            // The later rides begin somewhere else: in the city, in the hills, at the harbour.
            static constexpr double Start[6][2]={{0.,0.},{120.,-90.},{-250.,250.},{-1050.,-500.},{620.,300.},{-300.,820.}}; if(n>0 && Dieren::Van(i).waar!=Dieren::Waar::Zee) { const double* s=Start[size_t(n)%6]; if(s[0]!=0.) { double px=s[0],py=s[1]; for(int q=0;q<60;q++) { const double w=q*2.4,k=3.*std::sqrt(double(q)); px=s[0]+k*std::cos(w); py=s[1]+k*std::sin(w); if(Surface(px,py)>.6 && !g->Obstructed(px,py,Surface(px,py)+.5,3.,5.)) break; } d.PutForTest(i,px,py,seed*.7,*g); } }
            if(!Mount(*g,i,Dieren::Van(i).name)) continue;
            const Toll t=Ride(*g,i,rides>1?45.:each,seed); Toll& sum=all[i]; sum.seconds+=t.seconds; sum.gas+=t.gas; sum.stuck+=t.stuck; sum.leap=std::max(sum.leap,t.leap); sum.turn=std::max(sum.turn,t.turn); sum.wall+=t.wall; sum.blind+=t.blind; sum.hop=std::max(sum.hop,t.hop);
            Dismount(*g,Dieren::Van(i).name); Straight(*g,0,Dieren::Van(i).name); ++part; if(one) break;
        }
        const Toll& s=all[i]; Must(s.stuck<.10*s.gas+3.,std::string(Dieren::Van(i).name)+" is stuck too often"); Must(s.wall<.01*s.seconds+.2,std::string(Dieren::Van(i).name)+": the lens is in a wall"); Must(s.turn*57.3<130.,std::string(Dieren::Van(i).name)+": the view whips round");
        Must(s.leap<(i==Dieren::Lang?1.5:1.1),std::string(Dieren::Van(i).name)+": he jumps in his seat");
    }
    // ---- The egg.
    if(!only && (deel==0 || deel==2)) {
        auto g=std::make_unique<Game>(*master); Dieren& d=g->dieren; Tick(*g,{}); const auto& e=d.all[size_t(Dieren::Klein)]; Pose& p=g->fleet[Foot]; g->SetActiveForTest(Foot); p.x=e.x+1.2; p.y=e.y; p.z=g->Floor(p.x,p.y,e.z+1.); p.yaw=3.1; Must(e.what==Doet::Ei,"the egg lies there"); std::printf("the egg lies at %.1f %.1f %.1f\n",e.x,e.y,e.z);
        for(int n=0;n<60;n++) Tick(*g,{});
        Control c; c.use=true; Tick(*g,c); Must(d.Held(),"he picks it up"); double t=0.; while(!d.uit && t<30.) { Control w; w.go=int(t)%4<2?.4:0.; w.viewYaw=t*.3; w.use=std::fmod(t,2.)<Frame; Tick(*g,w); t+=Frame; } Must(d.uit,"it hatches"); std::printf("it hatched after %.1f s\n",t);
        double far=0.; int trips=0; double was=0.; for(double s=0.;s<60.;s+=Frame) { Control w; w.go=std::fmod(s,12.)<9.?1.:0.; w.viewYaw=.35*std::floor(s/12.)*3.; Tick(*g,w); far=std::max(far,s>6.?std::hypot(e.x-p.x,e.y-p.y):0.); trips+=e.trip>0. && was<=0.; was=e.trip; }
        std::printf("it walked along: at most %.1f m behind, fell %d times, grew to %.2f\n",far,trips,d.groei); Must(far<30.,"the little one keeps up"); 
        for(int n=0;n<40 && d.groei<Dieren::Groot;n++) { p.speed=0.; if(loud && n%5==0) { int who=-1; const int o=int(d.Near(*g,&who)); std::printf("  growing %d: he %.1f %.1f %.1f in %d, swims %d, up %d, riding %d; it %.1f %.1f %.1f does %d, asleep %.0f, trip %.1f, stroke %.1f; offer %d of %d; grown %.2f\n",n,p.x,p.y,p.z,int(g->active),int(g->Swimming()),int(g->airborne),g->riding,e.x,e.y,e.z,int(e.what),e.feel.sleep,e.trip,e.stroke,o,who,d.groei); } for(int k=0;k<600;k++) { Control w; int who=-1; if(k%90==0 && d.Near(*g,&who)==Dieren::Offer::Stroke) w.use=true; if(std::hypot(e.x-p.x,e.y-p.y)>3.) { w.go=1.; w.viewYaw=std::atan2(e.y-p.y,e.x-p.x); } Tick(*g,w); } }
        std::printf("after %.0f s it is %.2f grown, size %.2f\n",g->time,d.groei,e.scale); Must(d.groei>=Dieren::Groot,"it grows until he can ride it");
        // Whistling brings whom he rode last.
        for(int dak=0;dak<2;dak++) {       // once in the street, and once from the roof of a house: then it waits at the foot of it
        d.last=Dieren::Ren; d.kent|=1u<<Dieren::Ren; double X=60.,Y=-60.; for(int n=0;n<4000;n++) { const double a=n*2.39996,r=1.5*std::sqrt(double(n)),x=60.+r*std::cos(a),y=-60.+r*std::sin(a),land=Terrain(x,y),f=g->Floor(x,y,land+40.); if(dak?f<land+7.:f>land+.6 || g->Obstructed(x,y,f+.1,1.2,1.8)) continue; X=x; Y=y; break; }
        { auto& r=d.all[size_t(Dieren::Ren)]; r.x=X+700.; r.y=Y; r.what=Doet::Staat; } p.x=X; p.y=Y; p.z=g->Floor(p.x,p.y,Terrain(X,Y)+40.); p.speed=0.; for(int n=0;n<60;n++) Tick(*g,{}); Control w; w.whistle=true; Tick(*g,w); const auto& b=d.all[size_t(Dieren::Ren)]; double s=0.; if(loud) { int laag=0,hoog=0,vol=0; for(int k=0;k<120;k++) { const double q=k*.7,r=30.+22.*(k%7)/7.,X=p.x+r*std::cos(q),Y=p.y+r*std::sin(q),f=g->Floor(X,Y,p.z+1.); if(f<.4) ++laag; else if(std::abs(f-p.z)>9.) ++hoog; else if(g->Obstructed(X,Y,f+.3,.9,1.8)) ++vol; } std::printf("  he whistles at %.1f %.1f %.1f, land %.1f; round him of 120 places %d in the water, %d too high or low, %d taken; it does %d at %.1f %.1f\n",p.x,p.y,p.z,Terrain(p.x,p.y),laag,hoog,vol,int(b.what),b.x,b.y); } const double dicht=dak?60.:6.5; while(s<14. && std::hypot(b.x-p.x,b.y-p.y)>dicht) { Tick(*g,{}); s+=Frame; } std::printf("the runner came after %.1f s, it is %.1f m away\n",s,std::hypot(b.x-p.x,b.y-p.y)); Must(s<14.,dak?"it comes to the foot of the house when he whistles on the roof":"whom he rode last comes when he whistles"); }
    }
    // ---- Behind a friend: his animal walks along a line, he climbs on, holds on, and steps off.
    if(!only && (deel==0 || deel==3)) {
        auto g=std::make_unique<Game>(*master); Dieren& d=g->dieren; Tick(*g,{}); g->SetActiveForTest(Foot); Pose& p=g->fleet[Foot]; const double x0=p.x,y0=p.y; double x=x0+2.2,far=0.,hop=0.,lx=0.,ly=0.; bool sat=false;
        for(int n=0;n<900;n++) {
            const double v=n<200?0.:5.; x+=v*Frame; d.vrienden.assign(1,{3,Dieren::Drie,0u,x,y0,g->Floor(x,y0,p.z+2.),0.,v,0.,1.}); g->dieren.Show(*g,Frame);
            Control c; int who=-1; if(n==100) { Must(d.Near(*g,&who)==Dieren::Offer::Achter && who==3,"he may sit behind his friend"); c.use=true; } if(n==800) c.use=true; Tick(*g,c);
            if(n>110 && n<790) { sat=true; Must(d.Busy() && d.mee==3,"he stays on behind his friend"); far=std::max(far,std::hypot(p.x-x,p.y-y0)); if(n>112) hop=std::max(hop,std::hypot(p.x-lx,p.y-ly)); } lx=p.x; ly=p.y;
        }
        Must(sat && !d.Busy() && d.mee<0,"he gets off behind his friend"); std::printf("behind a friend: at most %.2f m from the middle, %.2f m a picture\n",far,hop); Must(far<3. && hop<.5,"he sits still behind his friend");
        d.vrienden.assign(1,{3,Dieren::Drie,0u,p.x+2.2,p.y,p.z,0.,0.,0.,1.}); for(int n=0;n<30;n++) { d.Show(*g,Frame); Tick(*g,{}); } Control c; c.use=true; Tick(*g,c); const bool on=d.Busy(); d.vrienden.clear(); for(int n=0;n<120;n++) { d.Show(*g,Frame); Tick(*g,{}); } Must(on && !d.Busy(),"his friend is gone: he stands on his feet again");
    }
    // ---- What it costs: the whole of it, with one of them under him.
    if(!only && (deel==0 || deel==3)) {
        auto g=std::make_unique<Game>(*master); Tick(*g,{}); if(Mount(*g,Dieren::Drie,"triceratops")) {
            using Clock=std::chrono::steady_clock; double sum=0.; int n=0; Control c; c.go=1.; for(int k=0;k<1200 && g->dieren.Busy();k++) { c.steer=k%400<100?1.:0.; const auto a=Clock::now(); for(int q=0;q<2;q++) g->dieren.Step(*g,c,Frame*.5); g->dieren.Show(*g,Frame); sum+=std::chrono::duration<double,std::milli>(Clock::now()-a).count(); ++n; g->time+=Frame; }
            std::printf("it costs %.3f ms a picture here\n",sum/std::max(1,n)); }
    }
    std::printf("%d rides in %.0f s, %d bad\n",part,std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count(),poor);
    if(poor) return 1;
    std::puts("ISLAND_DIEREN_PASS");
}
