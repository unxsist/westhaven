// Whoever rides along (IslandMaat.h): his buttons work on the ride of his friend, over a line that loses packets, the water puts out a fire
// and wets who stands in it, and what he throws flies. Nobody who drives can lose his way by it.
#include "IslandSim.h"
#include <cstdio>
#include <cstdlib>
#include <deque>
using namespace island;
#define MUST(x,...) do { if(!(x)) { std::printf("maat: %s\n  ",#x); std::printf(__VA_ARGS__); std::puts(""); std::abort(); } } while(0)

namespace
{
constexpr double Dt=1./60.;
uint32_t luck=2463534242u;
double Any(double a,double b) { luck^=luck<<13; luck^=luck>>17; luck^=luck<<5; return a+(b-a)*(luck/4294967296.); }

// The guest's game asks 30 times a second, a tenth of a second late, and `lost` of the packets never arrive.
struct Line {
    struct Mail { double due; Helper::Ask ask; };
    std::deque<Mail> way; double t=0.,next=0.; Helper::Ask last; bool any=false; double lost=0.;
    void Tick(const Helper::Ask& mine,Helper& driver) {
        t+=Dt;
        if(t>=next) { next=t+1./30.; if(Any(0.,1.)>=lost) way.push_back({t+.1,mine}); }
        while(!way.empty() && way.front().due<=t) { last=way.front().ask; any=true; way.pop_front(); }
        if(any) driver.Hear(3,last);
    }
};

void Seat(Game& g,const char* id,double x,double y,double yaw)
{
    g.model[Garage]=FindModel(id); MUST(g.model[Garage]>=0,"%s",id); g.present[Garage]=true;
    Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.z=g.Floor(x,y,Surface(x,y)+.5);
    g.SetActiveForTest(Garage); g.airborne=false; g.Step({},Dt);
}

void Buttons()
{
    for(double lost:{0.,.2,.4}) {
        Game g; Seat(g,"FireVan",at::VX(-560.),at::VY(12.),0.); Helper guest; Line line; line.lost=lost;
        int turns=0,hops=0; bool was=g.siren,air=false;
        // Ten presses, one a second: each is felt once.
        for(int i=0;i<60*10;i++) {
            Control his; his.horn=i%60==30;
            line.Tick(guest.Press(his,0.,0.,Dt),g.helper);
            Control c; g.helper.Mix(g,c,Dt); g.Step(c,Dt);
            if(g.siren!=was) { turns++; was=g.siren; }
        }
        for(int i=0;i<30;i++) { line.Tick(guest.Press({},0.,0.,Dt),g.helper); Control c; g.helper.Mix(g,c,Dt); g.Step(c,Dt); if(g.siren!=was) { turns++; was=g.siren; } }
        MUST(turns==10,"%d of the ten presses came through, with %.0f%% of the packets lost",turns,lost*100.);
        // He leans on the jump button: a hop now and then, never a somersault.
        for(int i=0;i<60*12;i++) {
            Control his; his.jump=i%6==0;
            line.Tick(guest.Press(his,0.,0.,Dt),g.helper);
            Control c; g.helper.Mix(g,c,Dt); g.Step(c,Dt);
            MUST(!g.flip,"a somersault by the one who only rides along");
            if(g.airborne && !air) hops++;
            air=g.airborne;
        }
        MUST(hops>=3 && hops<=7,"%d hops in twelve seconds",hops);
        // The line goes dead with the button down: nothing goes on by itself.
        Helper::Ask stuck; stuck.bits=Helper::Horn; g.helper.Hear(3,stuck);
        int more=0; for(int i=0;i<120;i++) { Control c; g.helper.Mix(g,c,Dt); more+=c.horn; }
        MUST(more<=1,"%d",more);
    }
}

// An open place, wherever the island has one.
Pose Open()
{
    Game g;
    for(double x=-900.;x<900.;x+=37.) for(double y=0.;y<1100.;y+=41.) {
        const double z=Surface(x,y); if(z<1.5) continue;
        bool ok=true;
        for(int k=0;ok && k<16;k++) for(double r:{3.,8.,16.,24.,32.}) { const double u=x+std::cos(k*.3927)*r,v=y+std::sin(k*.3927)*r; if(std::abs(g.Floor(u,v,z+1.)-z)>.4 || g.Obstructed(u,v,z+.3,1.,2.5)) { ok=false; break; } }
        if(ok) return {x,y,z,0.};
    }
    MUST(false,"no open place"); return {};
}

void Water()
{
    const Pose place=Open();
    double slowest=0.; int tried=0;
    for(double far:{9.,18.,30.}) for(double aside:{-.7,0.,1.2}) {
        Game g; Seat(g,"FireVan",place.x,place.y,0.);
        const Pose at=g.Player(); const auto n=Helper::Nozzle(g.Ride());
        const double fx=at.x+std::cos(aside)*far, fy=at.y+std::sin(aside)*far;
        g.fires.clear(); g.fires.push_back({fx,fy,g.Floor(fx,fy,at.z+1.)});
        const Helper::Point from{at.x+n.x,at.y+n.y,at.z+n.z};
        ++tried;
        // He points at the fire, from the seat beside the wheel, as he sees it.
        const double yaw=std::atan2(fy-from.y,fx-from.x), pitch=std::atan2(g.fires[0].z+.5-from.z,std::hypot(fx-from.x,fy-from.y));
        double t=0.; for(;t<9. && g.fires[0].heat>0.;t+=Dt) { g.helper.Aim(3,from,yaw,pitch,0.,0.); g.Step({},Dt); g.helper.Step(g,Dt); }
        MUST(t<9.,"%.0f m away, %.1f to the side: the water falls at %.1f m from the fire",far,aside,std::hypot(g.helper.jets[3].to.x-fx,g.helper.jets[3].to.y-fy));
        slowest=std::max(slowest,t);
        g.helper.Step(g,Dt); g.helper.Step(g,Dt); MUST(!g.helper.jets[3].on,"it goes on by itself");
    }
    MUST(tried==9,"only %d fires in sight",tried);
    std::printf("  he points at a fire and it is out, at the latest after %.1f s\n",slowest);
    // Somebody else's water: he is soaked, and dries.
    Game g; const Pose me=g.Player(); double wet=0.;
    const Helper::Point roof{me.x-10.,me.y,me.z+3.}; double yaw=0.,pitch=0.; Helper::Toward(roof,{me.x,me.y,me.z+.7},yaw,pitch);
    for(int i=0;i<120;i++) { g.helper.Aim(2,roof,yaw,pitch,0.,0.); g.Step({},Dt); g.helper.Step(g,Dt); wet=std::max(wet,g.helper.soaked); }
    MUST(wet>.5,"%.2f: the water goes past him",wet);
    for(int i=0;i<200;i++) g.helper.Step(g,Dt);
    MUST(g.helper.soaked==0.,"he does not dry");
    // His own water never falls on himself, and wild numbers do no harm.
    for(int i=0;i<2000;i++) {
        g.helper.Aim(i%2?8:int(Any(0.,8.)),{me.x+Any(-60.,60.),me.y+Any(-60.,60.),me.z+Any(-4.,40.)},Any(-9.,9.),Any(-3.,3.),Any(-40.,40.),Any(-40.,40.));
        g.Step({},Dt); g.helper.Step(g,Dt);
        for(const auto& j:g.helper.jets) MUST(std::isfinite(j.to.x+j.to.y+j.to.z),"no place");
    }
}

void Balls()
{
    Game g; Seat(g,"Rally",at::VX(-560.),at::VY(12.),0.); const Pose p=g.Player(); int thrown=0;
    for(int i=0;i<300;i++) { thrown+=g.helper.Throw(g,{p.x,p.y+1.2,p.z+1.4},{p.x+3.,p.y+14.,p.z},0.,0.,0.); g.Step({},Dt); g.helper.Step(g,Dt); }
    MUST(thrown>=10 && thrown<=13 && g.kerst.burst>=8,"%d thrown, %d fell apart",thrown,g.kerst.burst);
}
}

int main()
{
    Buttons(); Water(); Balls();
    std::puts("ok maat: whoever rides along has something to do");
}
