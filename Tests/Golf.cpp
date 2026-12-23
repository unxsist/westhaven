// Mini golf on the roof and on the ship: a clumsy child gets every ball in, nothing leaves the grass, two screens agree.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandShip.inl"
#include "../Source/Eiland/IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;

int main()
{
    unsigned seed=9; const auto Dice=[&] { seed=seed*1103515245u+12345u; return ((seed>>16)&32767)/32767.; };
    for(int course=0;course<2;course++) for(int child=0;child<3;child++) {
        Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; const double foot=course?43.:HomeZ+9.8;
        for(const Spot3& s:g.spots) if(!std::strcmp(s.id,"minigolf") && std::fabs(s.z-foot)<1.) { me=Pose{}; me.x=s.x; me.y=s.y; me.z=s.z; me.yaw=s.yaw; }
        for(int i=0;i<20;i++) g.Step({},Dt);
        Control e; e.use=true; g.Step(e,Dt); CHECK(g.golf.state==Golf::Aim && g.golf.course==course);
        // child 0 aims well, 1 is clumsy, 2 only holds the space bar now and then and never touches the arrow.
        double off=0.,want=.5; int lies=0,t=0,most=0,was=0; double far=0.,outside=0.; Golf::Ball there; bool there_=false; double apart=0.;
        for(;t<60*600 && g.golf.rounds==0;t++) {
            Control c; const Golf& G=g.golf; const auto h=Golf::Of(course,G.hole);
            if(G.state==Golf::Aim) {
                if(lies==0) { off=(Dice()-.5)*(child==0?.12:.55); const double d=std::hypot(h.hx-G.ball.x,h.hy-G.ball.y); want=std::fmin(.95,std::fmax(.04,(std::sqrt(2.*1.45*(d+.35))-1.25)/4.5)); if(child) want=std::fmin(1.,std::fmax(0.,want+(Dice()-.5)*.5)); if(child==2) want=Dice()*.95; }
                ++lies;
                const double to=std::atan2(h.hy-G.ball.y,h.hx-G.ball.x)+off,d=std::remainder(to-G.aim,6.283185307);
                if(child<2 && !G.charging && std::fabs(d)>.04 && lies<240) c.steer=d>0.?1.:-1.;
                else if(lies>30) c.up=G.charging && G.power>=want?0.:1.;
            } else lies=0;
            g.Step(c,Dt);
            most=std::max(most,G.strokes);
            if(G.hole!=was) was=G.hole;
            if(!G.told) { Golf::Ball b=G.tell; g.golf.told=true; there=b; there_=true; }
            if(there_) { Golf::Roll(there,Dt); if(G.state==Golf::Rolls && there.hole==G.hole && there.sunk<0.) { apart=std::fmax(apart,std::hypot(there.x-G.ball.x,there.y-G.ball.y)); } }
            if(G.ball.on) { const auto q=Golf::Of(course,G.ball.hole); const double u=std::fabs(G.ball.x-q.cx)/q.a,v=std::fabs(G.ball.y-q.cy)/q.b; outside=std::fmax(outside,std::fmax(u,v)); }
            CHECK(std::isfinite(me.x+me.y+me.z+me.yaw)); far=std::fmax(far,std::hypot(me.x-Golf::BaseX(course)-G.ball.x,me.y-Golf::BaseY(course)-G.ball.y));
        }
        std::printf("%s, child %d: round in %.0f s, %d strokes for %d holes, %d at most for one, %d at once; two screens %.2f m apart\n",course?"ship":"roof",child,t*Dt,g.golf.total,Golf::Holes(course),most,g.golf.aces,apart);
        CHECK(g.golf.rounds==1 && g.golf.sinks==Golf::Holes(course) && t*Dt<(child==2?420.:240.)); if(outside>1.2) std::printf("  at most %.2f of the green\n",outside); CHECK(outside<1.3); CHECK(apart<.12);
        for(int i=0;i<120;i++) g.Step({},Dt);
        CHECK(g.golf.state==Golf::Off && std::fabs(me.z-foot)<.1 && !g.airborne);
        // E stops it at any moment.
        Control again; again.use=true; g.Step(again,Dt); if(g.golf.state==Golf::Off) { std::printf("  he stands at %.2f %.2f, nook %d\n",me.x-Golf::BaseX(course),me.y-Golf::BaseY(course),g.nook); CHECK(false); }
        for(int i=0;i<40;i++) g.Step({},Dt);
        g.Step(again,Dt); for(int i=0;i<90;i++) g.Step({},Dt);
        CHECK(g.golf.state==Golf::Off && std::fabs(me.z-foot)<.1);
    }
    std::puts(bad?"GOLF FAILED":"Golf ok");
    return bad?1:0;
}
