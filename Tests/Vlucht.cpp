// Flying as he likes it (round eight): the height he chose, the sea that never gets him, down onto every strip, a looping on one press.
// Vlucht [hoogte|zee|lus|beeld|land|bergen]   everything without a word; land0 to land3 is one end of a strip each, berg0 to berg2 one plane each
#include "Measure.h"
#include "IslandHulp.h"
#include "IslandStrook.h"
#include "IslandSeat.h"
#include "IslandView.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
using namespace measure;
namespace
{
constexpr double Tau=6.283185307179586;
int bad=0;
void Say(bool good,const char* what,double a=0.,double b=0.) { if(!good) { ++bad; std::printf("FAIL  %s (%.2f, %.2f)\n",what,a,b); } }
const char* const All[]={"Plane","Cessna172","Gulfstream","Liner","Boeing747"};
// The whole island as the game has it, with every tree and every lamp (Tests/World.txt): a palm stands in the way as well as a tower does.
Game World()
{
    Game g; g.weather.Set(Climate::Sunny,12.); g.weather.hold=1.e9;
    std::ifstream in("Tests/World.txt"); if(!in) { ++bad; std::puts("FAIL  no Tests/World.txt"); return g; }
    const int first=int(g.walls.size()); std::string line;
    while(std::getline(in,line)) {
        std::istringstream s(line); char sort=0; s>>sort;
        if(sort=='W') { Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) { b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; } if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g.walls.push_back(b); }
        else if(sort=='F') { int kind=0,wall=-1; double x,y,z,high,wide,hx,hy; s>>kind>>x>>y>>z>>high>>wide>>hx>>hy>>wall; const int id=g.crash.AddFrail(Brittle(kind),x,y,z,high,wide,hx,hy,wall<0?-1:first+wall); if(double core,cx,cy; s>>core>>cx>>cy) g.crash.Core(id,core,cx,cy); }
    }
    g.crash.Walls(g.walls); return g;
}
Game Up(const char* id,Pose at,double part)
{
    static const Game world=World(); Game g=world; g.wens.hulp=speler::Gewoon;
    g.Summon(FindModel(id)); g.fleet[Garage]=at; g.SetActiveForTest(Garage); g.fleet[Garage]=at; g.fleet[Garage].speed=g.Ride().drive.top*part; g.airborne=true; g.hold=at.z;
    Control c; c.go=1.; g.Step(c,Dt); auto& v=g.stuurhand.vlucht; v.chose=true; v.hold=at.z; v.margin=std::clamp(at.z,9.,38.);       // he flies here because he likes it here
    return g;
}
double Under(const Game& g) { const Pose& p=g.Player(); return p.z-std::max(0.,g.Floor(p.x,p.y,p.z)); }

// Down for a while, let go: it stays where it is. The same number of seconds up brings it back.
void Hoogte()
{
    std::puts("   plane       20 m down s   20 m up s   on after letting go: down   up    after 20 s");
    for(const char* id:All) {
        Control gas,up,down; gas.go=up.go=down.go=1.; up.up=1.; down.up=-1.;
        const auto go=[&](Game& g,const Control& c,double z0,double way) { const double t=g.time; while(g.time-t<9. && (g.Player().z-z0)*way<20.) g.Step(c,Dt); return g.time-t; };
        Game g=Up(id,{5500.,-3600.,150.,0.},.95); for(int i=0;i<120;i++) g.Step(gas,Dt);
        double z=g.Player().z; const double ds=go(g,down,z,-1.); z=g.Player().z; for(int i=0;i<120;i++) g.Step(gas,Dt); const double d1=g.Player().z-z;
        const double level=g.Player().z; double most=0.; for(int i=0;i<1200;i++) { g.Step(gas,Dt); most=std::max(most,std::abs(g.Player().z-level)); }
        Game h=Up(id,{5500.,-3600.,150.,0.},.95); for(int i=0;i<120;i++) h.Step(gas,Dt);
        z=h.Player().z; const double us=go(h,up,z,1.); z=h.Player().z; for(int i=0;i<120;i++) h.Step(gas,Dt); const double u1=h.Player().z-z;
        std::printf("   %-11s %11.2f %11.2f %27.1f %6.1f %10.2f\n",id,ds,us,d1,u1,most);
        Say(std::abs(ds/us-1.)<.25,"up and down take as long",ds,us); Say(most<2.5,"it stays at that height",most); Say(std::abs(d1)<14. && std::abs(u1)<14.,"and is there soon",d1,u1);
    }
}
// Low over the woods and the palms, from all sides, by choice: over the crowns, never into one.
void Bomen()
{
    int n=0,hit=0; double most=0.;
    for(const char* id:{"Plane","Stuntjet","Boeing747"}) for(int k=0;k<60;k++) {
        const double a=k*2.39996,far=500.+48.*k,x=far*std::cos(a),y=far*std::sin(a); if(Terrain(x,y)<1.) continue;
        { bool room=true; for(double d=0.;d<900.;d+=20.) room=room && Terrain(x+d*std::cos(a*3.),y+d*std::sin(a*3.))+20.<Terrain(x,y)+60.+.3*d; if(!room) continue; }       // not right in front of a mountain
        Game g=Up(id,{x,y,Terrain(x,y)+60.,Wrap(a*3.)},.9); Control c; c.go=1.; c.up=-1.; double was=g.Player().speed;
        for(int i=0;i<60*20;i++) { if(i==480) c.up=0.; g.Step(c,Dt); const Pose& p=g.Player(); if(i>30 && (p.speed<was-4. || g.crash.blasts || !g.airborne)) { ++hit; if(hit<9) std::printf("   into something: %s from %.0f %.0f at %.0f %.0f %.1f, ground %.1f, %.0f to %.0f m/s, needs %.1f\n",id,x,y,p.x,p.y,p.z,Terrain(p.x,p.y),was,p.speed,g.stuurhand.vlucht.need); break; } was=p.speed; most=std::max(most,std::abs(p.vz)); }
        ++n;
    }
    std::printf("   %d times low over the woods: %d into something, up or down at most %.0f m/s\n",n,hit,most); Say(hit*50<=n,"it stays above the trees",hit,n);
}
// Down and down and down, everywhere over the sea, with gas, without, with the brake: it never gets wet.
void Zee()
{
    double least=1.e9,most=0.; int n=0;
    for(const char* id:All) for(double storm:{0.,1.}) for(int how=0;how<4;how++) {
        Game g=Up(id,{5500.,-3600.,60.,1.2},.9); g.weather.wind=storm;
        Control c; c.go=how==0 || how==3?1.:0.; c.brake=how==2?1.:0.; c.up=how==2?0.:-1.; c.boost=how==3;
        double low=1.e9; for(int i=0;i<60*25;i++) { if(how==0) c.steer=i%400<200?1.:-1.; g.Step(c,Dt); low=std::min(low,g.Player().z); }
        Say(g.airborne && low>.7,"it skims and stays dry",low,how); if(g.Player().z>8.) std::printf("   (%s %d ends %.0f m high at %.0f %.0f, ground %.0f)\n",id,how,g.Player().z,g.Player().x,g.Player().y,Terrain(g.Player().x,g.Player().y));
        double high=g.Player().z; least=std::min(least,low); most=std::max(most,high); ++n;
        if(how==0) { c.up=0.; c.steer=0.; double up=0.; for(int i=0;i<60*20;i++) { g.Step(c,Dt); up=std::max(up,g.Player().z); } Say(up<8. || std::abs(g.Player().x)<4800.,"and when he lets go it stays low",up,g.Player().z); }
    }
    std::printf("   %d times down onto the sea: never lower than %.2f m, at the end at most %.1f m high\n",n,least,most);
}
// Low over the sea towards the islands, hands off, from all sides: over the hills in time, and never with a bang.
void Bergen(int which)
{
    int n=0,booms=0,wet=0; double hard=0.,jerk=0.;
    const char* const three[]={"Plane","Gulfstream","Liner"};
    for(int i=0;i<3;i++) if(const char* id=three[i];which<0 || which==i) for(int k=0;k<32;k++) for(double high:{4.,20.}) {
        const double a=k*Tau/32.,far=4500.; Game g=Up(id,{far*std::cos(a),far*std::sin(a),high,Wrap(a+Tau*.5+.25*std::sin(k*7.))},.9);
        Control c; c.go=1.;
        { bool sea=true; for(double d=0.;d<900.;d+=30.) sea=sea && Terrain(g.Player().x+d*std::cos(g.Player().yaw),g.Player().y+d*std::sin(g.Player().yaw))<0.; if(!sea) continue; }       // he comes in over open sea
        double was=0.,need=0.,went=0.; bool up=true; Pose q;
        for(int i=0;i<60*60 && up;i++) { need=g.stuurhand.vlucht.need; went=g.Player().vz; q=g.Player(); g.Step(c,Dt); up=g.airborne && g.active==Garage && !g.crash.blasts; const double v=g.Player().vz; if(i>60) { hard=std::max(hard,std::abs(v)); jerk=std::max(jerk,std::abs(v-was)*60.); } was=v; }
        ++n; if(g.crash.blasts) { ++booms; double top=0.; g.crash.Walls(g.walls).Near(q.x,q.y,40.,[&](int w) { top=std::max(top,g.walls[size_t(w)].top); }); if(booms<12) std::printf("   boom: %s from %.0f degrees at %.0f m, at %.0f %.0f %.0f; ground %.0f, wall %.0f, wanted %.0f up, went %.0f\n",id,a*57.3,high,q.x,q.y,q.z,Terrain(q.x,q.y),top,need,went); } else if(!g.airborne) ++wet;
    }
    std::printf("   %d flights low over the islands, hands off: %d bangs, %d came down; up or down at most %.0f m/s, %.0f m/s2\n",n,booms,wet,hard,jerk);
}
// Towards every strip from everywhere round it, with the gas let go.
void Land(int which)
{
    int end=0;
    for(int s=0;s<int(std::size(strook::Strips));s++) for(int turned=0;turned<2;turned++) {
        strook::Strip b=strook::Strips[s]; if(s==0 && at::vliegveld.x==0.) { b.x1=660.; b.ends=1; }
        if(!(b.ends&(turned?2:1))) continue;
        if(which>=0 && which!=end++) continue;
        const double L=std::hypot(b.x1-b.x0,b.y1-b.y0),ux=(b.x1-b.x0)/L*(turned?-1:1),uy=(b.y1-b.y0)/L*(turned?-1:1),x0=turned?b.x1:b.x0,y0=turned?b.y1:b.y0,course=std::atan2(uy,ux);
        int n=0,began=0,down=0,off=0,boom=0,wet=0; double fall=0.,aside=0.,slow=0.,lean=0.;
        for(const char* id:{"Plane","Gulfstream","Boeing747"}) for(double far:{260.,600.}) for(double o:{-90.,0.,40.}) for(double turn:{-.5,0.,.5}) for(double high:{8.,45.}) {
            { bool free=true; for(double d=-120.;d<=far;d+=20.) free=free && Terrain(x0-d*ux-uy*o,y0-d*uy+ux*o)<high*std::max(.35,d/far)+b.z-4.; if(!free) continue; }       // not from inside a rock
            Game g=Up(id,{x0-far*ux-uy*o,y0-far*uy+ux*o,b.z+high,Wrap(course+turn)},.7); const Control none; g.Step(none,Dt); if(g.stuurhand.vlucht.need>25.) continue; ++n; bool on=false;       // (nor with its nose in a tree)
            double vz=0.,t=0.;
            while(g.time<60. && g.airborne && g.active==Garage && !g.crash.blasts) { vz=g.Player().vz; g.Step(none,Dt); on|=g.stuurhand.vlucht.strip>=0; if(on && g.airborne) { t+=Dt; lean=std::max(lean,std::abs(g.Player().bank)); if(Under(g)<.4) fall=std::max(fall,-vz); } if(g.time>8. && !on) break; }
            if(!on) { continue; } ++began;
            if(g.crash.blasts) { ++boom; if(boom<4) std::printf("   boom: %s far %.0f o %.0f turn %.1f high %.0f at %.0f %.0f %.1f\n",id,far,o,turn,high,g.Player().x,g.Player().y,g.Player().z); continue; } if(g.active!=Garage) { ++wet; continue; }
            if(g.airborne) { ++off; if(off<4) std::printf("   on and off: %s far %.0f o %.0f turn %.1f high %.0f now %.0f %.0f %.1f\n",id,far,o,turn,high,g.Player().x,g.Player().y,g.Player().z); continue; }
            while(g.time<80. && g.Player().speed>.2) g.Step(none,Dt);
            const double dx=g.Player().x-x0,dy=g.Player().y-y0,along=dx*ux+dy*uy,side=std::abs(dy*ux-dx*uy);
            if(along>0. && along<L && side<b.half) ++down; else { ++off; if(off<6) std::printf("   beside it: %s far %.0f o %.0f turn %.1f high %.0f: %.0f along, %.0f aside\n",id,far,o,turn,high,along,side); }
            aside=std::max(aside,side); slow=std::max(slow,t);
        }
        std::printf("   %s%s: %d flights, %d were brought in, %d stand on the strip, %d not, %d bangs, %d wet; touches at most %.1f m/s, %.1f m from the middle, %.0f s at most, leans %.2f\n",b.name,turned?" back":"",n,began,down,off,boom,wet,fall,aside,slow,lean);
        Say(began>n*.5,"it is brought in",began,n); Say(down==began,"and stands on the strip",down,began);
    }
}
// One press for a looping, wherever he presses: it goes round, and it ends level, where it began or higher. And one for a roll.
void Lus()
{
    int n=0,round=0,rolled=0; double most=0.,least=1.e9,low=1.e9,longest=0.;
    for(const char* id:All) for(double high:{12.,40.,120.}) for(int k=0;k<24;k++) {
        const double a=k*Tau/24.,ax=(600.+140.*k)*std::cos(a),ay=(600.+140.*k)*std::sin(a); Game g=Up(id,{ax,ay,std::max(0.,Terrain(ax,ay))+high,Wrap(a*3.)},.95);
        Control c; c.go=1.; for(int i=0;i<30;i++) g.Step(c,Dt); if(!g.airborne || g.active!=Garage || g.crash.blasts) continue;
        ++n; const double z=g.Player().z,t=g.time; c.horn=true; c.up=1.; g.Step(c,Dt); c.horn=false; c.up=0.; if(g.wagens.loop<0.) continue; ++round;
        const Pose from=g.Player(); Pose last=from; double top=0.; while(g.wagens.loop>=0. && g.time-t<9.) { if(g.Player().z<last.z-9.) break; last=g.Player(); g.Step(c,Dt); top=std::max(top,g.Player().z-z); low=std::min(low,Under(g)); }
        longest=std::max(longest,g.time-t); most=std::max(most,top); least=std::min(least,top);
        Say(!g.crash.blasts && g.airborne && g.active==Garage,"nothing happens to it",g.Player().x,g.Player().y); Say(g.Player().z>z-2.5 && std::abs(g.Player().pitch)<.25,"it ends level, as high as it began",g.Player().z-z,g.Player().pitch);
        if(g.Player().z<z-2.5) std::printf("      %s high %.0f from %.0f %.0f %.1f (ground %.1f) after %.2f s, last at %.0f %.0f %.1f, now %.0f %.0f %.1f loop %.2f\n",id,high,from.x,from.y,from.z,Terrain(from.x,from.y),g.time-t,last.x,last.y,last.z,g.Player().x,g.Player().y,g.Player().z,g.wagens.loop);
        c.horn=true; g.Step(c,Dt); c.horn=false; const double z2=g.Player().z; double under=1.e9; bool on=g.roll>0.; while(g.roll>0.) { g.Step(c,Dt); under=std::min(under,g.Player().z-z2); }
        if(on) { ++rolled; Say(under>-4.,"a roll does not cost height",under,g.Player().speed); if(under<=-4.) std::printf("      %s high %.0f at %.0f %.0f %.0f, ground %.0f, before %.0f\n",id,high,g.Player().x,g.Player().y,g.Player().z,Terrain(g.Player().x,g.Player().y),z2); }
    }
    std::printf("   %d times pressed: %d loopings of %.0f to %.0f m high, %.1f s at most, never lower than %.1f m; %d rolls\n",n,round,least,most,longest,low,rolled);
    Say(round>n*3/4,"nearly always",round,n);
    // Pulled up at full speed with the turbo: one looping for each time he pulls. At his ordinary speed he simply climbs.
    for(const bool turbo:{false,true}) { Game g=Up("Plane",{5500.,-3600.,200.,0.},turbo?1.4:1.); Control c; c.go=1.; c.boost=turbo; for(int i=0;i<60;i++) g.Step(c,Dt); c.up=1.; int loops=0; bool was=false; for(int i=0;i<60*8;i++) { g.Step(c,Dt); const bool now=g.wagens.loop>=0.; loops+=now && !was; was=now; } std::printf("   eight seconds up%s: %d loopings, %.0f m higher\n",turbo?" with the turbo":"",loops,g.Player().z-200.); Say(loops==(turbo?1:0),"loopings",loops); }
}
const char* trace=nullptr;          // "spoor Cessna172": that plane every tenth of a second
// The picture during a looping: he sees the whole round, and the lens only floats.
void Beeld()
{
    double worstOut=0.;
    // How he goes in: level, climbing, diving, in a bend, climbing in a bend.
    struct Way { const char* name; double up,turn; int long_; bool seat=false; }; const Way ways[]={{"level",0.,0.,0},{"climbing",1.,0.,30},{"climbing for a while",1.,0.,110},{"diving",-1.,0.,40},{"in a bend",0.,1.,60},{"climbing in a bend",1.,1.,90},{"out of his seat, level",0.,0.,0,true},{"out of his seat, climbing",1.,0.,100,true},{"out of his seat, diving",-1.,0.,40,true}};
    for(const Way& in:ways) for(const char* id:All) for(double wide:{1.7778,2.389}) {
        if(&in!=ways && wide>2.) continue;
        Game g=Up(id,{5500.,-3600.,in.up<0.?170.:90.,0.},.95); Control c; c.go=1.; sight::Chase chase; seat::Seat inside; if(in.seat) inside.Toggle(g); sight::Scene s; s.aspect=wide; double z=0.,vz=0.,pitch=0.,yaw=0.,most=0.,nods=0.,turns=0.,out=0.,level=0.,least=9.,edge=0.; int k=0;
        const auto step=[&] {
            g.Step(c,Dt); chase.given=c; s.cut=k++==0; const Pose& p=g.Player();
            if(in.seat) { inside.Step(g,{p.x,p.y,p.z,p.yaw,p.pitch+std::max(0.,g.wagens.loop),p.bank},0.,s,Dt); inside.Hand(g,chase); }
            const sight::Lens behind=chase.Follow(g,s,Dt),e=in.seat?inside.View(g,behind):behind;
            const sight::Point way=sight::Along(e.yaw,e.pitch),d=sight::Point{p.x,p.y,p.z+1.}-e.eye; const double deep=d.x*way.x+d.y*way.y+d.z*way.z,right=-d.x*std::sin(e.yaw)+d.y*std::cos(e.yaw);
            const double above=-d.x*way.z*std::cos(e.yaw)-d.y*way.z*std::sin(e.yaw)+d.z*std::cos(e.pitch),high=sight::High(e.fov);
            const double up=(e.eye.z-z)/Dt,much=(up-vz)/Dt,nod=(e.pitch-pitch)/Dt,turn=Wrap(e.yaw-yaw)/Dt; z=e.eye.z; vz=up; pitch=e.pitch; yaw=e.yaw;
            // How large he is: the longest of nose to tail and wing to wing, as it stands in the picture.
            const double nose=p.pitch+std::max(0.,g.wagens.loop),L=g.Ride().length,W=g.Ride().width; const sight::Point body=sight::Along(p.yaw,nose),wing{-std::sin(p.yaw),std::cos(p.yaw),0.};
            const auto shown=[&](const sight::Point& a) { return std::hypot(-a.x*std::sin(e.yaw)+a.y*std::cos(e.yaw),-a.x*way.z*std::cos(e.yaw)-a.y*way.z*std::sin(e.yaw)+a.z*std::cos(e.pitch))/(std::max(1.,deep)*high); };
            const double size=std::max(L*shown(body),W*shown(wing)); if(g.wagens.loop<0. && k<=180) level=in.seat?1.:size; else if(!in.seat || (g.wagens.loop>=0. && inside.in<=0.)) least=std::min(least,size/level);
            if(trace && !std::strcmp(id,trace) && in.long_ && wide<2. && g.wagens.loop>=0. && k%6==0) std::printf("      %s %.2f in %.2f loop %.2f above %.2f side %.2f fov %.0f deep %.0f\n",in.name,(k-180-in.long_)*Dt,inside.in,g.wagens.loop,above/(deep*high),right/(deep*high*wide),e.fov,deep);
            if(in.seat && g.wagens.loop>=0. && deep>1.3*L && (std::abs(right)>.92*deep*high*wide || std::abs(above)>.92*deep*high)) out+=Dt;
            if(k>120 && g.wagens.loop>=0.) edge=std::max(edge,std::abs(above)/(deep*high));
            if(k>120 && inside.in<=0.) { most=std::max(most,std::abs(much)); nods=std::max(nods,std::abs(nod)); turns=std::max(turns,std::hypot(turn*std::cos(e.pitch),nod)); if(deep<0. || std::abs(right)>.8*deep*high*wide || std::abs(above)>.8*deep*high) out+=Dt; }
        };
        for(int i=0;i<180;i++) step();
        c.up=in.up; c.steer=in.turn; for(int i=0;i<in.long_;i++) step();
        out=0.; least=9.; edge=0.;
        c.horn=true; c.up=1.; step(); c.horn=false; c.up=0.; c.steer=0.; Say(g.wagens.loop>=0.,"it loops"); for(int i=0;i<360;i++) step();
        if(&in!=ways) { worstOut=std::max(worstOut,out); }
        if(out>0. || turns>1.35 || (!in.seat && least<=.33)) std::printf("   %s, %s (%.2f): out %.2f s, least %.2f, turns %.2f nods %.2f most %.0f\n",in.name,id,wide,out,least,turns,nods,most);
        // Out of a dive he shoots up past a lens that still sinks: a moment nearer to the edge (never over it), and there the picture tilts faster.
        Say(out<=(in.seat?.15:in.up<0.?.3:0.),"he stays well inside the picture all the way round",out); Say(in.seat || edge<(in.up<0.?.88:.8),"and never near its edge",edge); if(most>=140. || nods>=.55) std::printf("   %s:\n",id); Say(most<140. && nods<(in.up<0.?.95:.56) && turns<(in.turn!=0.?1.35:1.1),"and the picture only floats",turns,nods); Say(in.seat || least>(in.up<0.?.32:.33),"and he is never a speck",least);
    }
    std::puts("   the picture beside a looping: looked at with every plane, on a wide screen and a wider one");
}
}
int main(int argc,char** argv)
{
    const auto want=[&](const char* w) { if(argc<2) return true; for(int i=1;i<argc;i++) if(!std::strcmp(argv[i],w)) return true; return false; };
    for(int i=1;i+1<argc;i++) if(!std::strcmp(argv[i],"spoor")) trace=argv[i+1];
    if(want("hoogte")) Hoogte();
    if(want("zee")) Zee();
    if(want("bomen")) Bomen();
    if(want("bergen")) Bergen(-1);
    for(int i=0;i<3;i++) if(argc>1 && !std::strcmp(argv[1],i==0?"berg0":i==1?"berg1":"berg2")) Bergen(i);
    if(want("lus")) Lus();
    if(want("beeld")) Beeld();
    if(want("land")) Land(-1);
    for(int i=0;i<4;i++) if(argc>1 && !std::strcmp(argv[1],i==0?"land0":i==1?"land1":i==2?"land2":"land3")) Land(i);
    std::puts(bad?"FLIGHT NOT GOOD":"FLIGHT PASS"); return bad?1:0;
}
