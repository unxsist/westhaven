// The control tower of the airfield: up with the lift, round the gallery, the button, down one slide or the other; the gate of water over the runway for
// whoever drives, lands or flies through it; who flies close past the glass; and two games that see the same gate.
#include "IslandSim.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using T=Toren; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.fleet[size_t(Foot)]={x,y,z,yaw}; g.airborne=g.chute=g.skydive=false; g.Step({},Dt); }
std::unique_ptr<Game> There(double x,double y,double z) { auto g=std::make_unique<Game>(); T::Stand(*g); g->SetActiveForTest(Foot); Put(*g,x,y,z); return g; }
int Plane(const Game& g) { for(int i=1;i<int(g.fleet.size());i++) if(g.KindOf(Vehicle(i))==Kind::Plane) return i; return -1; }
int Car(const Game& g) { for(int i=1;i<int(g.fleet.size());i++) if(g.KindOf(Vehicle(i))==Kind::Car) return i; return -1; }
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    if(Want("boven")) {
        auto g=There(T::LiftX,T::LiftY+2.5,T::Below); Pose& h=g->fleet[size_t(Foot)]; Loop(*g,1.); Must(std::abs(h.z-T::Below)<.1,"he does not stand before the lift");
        Put(*g,T::LiftX,T::LiftY,T::Below+.02); double up=0.; for(;up<20. && g->riding<0;up+=Dt) g->Step({},Dt); for(;up<20. && g->riding>=0;up+=Dt) g->Step({},Dt); Loop(*g,1.); std::printf("the lift: %.1f s, he stands at %.2f %.2f %.2f\n",up,h.x-T::X,h.y-T::Y,h.z); Must(h.z>T::Deck-.1,"not up"); Must(up<8.,"a long lift");
        // From the lift to the gallery, and all the way round it: a floor everywhere, a railing outside, the glass inside.
        for(int turn=0;turn<72;turn++) { for(double r:{5.2,5.9,6.55}) { const double b=6.283185*turn/72.,x=T::X+r*std::cos(b),y=T::Y+r*std::sin(b); if(std::abs(g->Floor(x,y,T::Deck+.3)-T::Deck)>.05) { std::printf("  no floor at %.0f degrees, %.1f m out\n",b*57.3,r); ++wrong; } } }
        int out=0,falls=0; for(int k=0;k<48;k++) { const double b=6.283185*k/48.; Put(*g,T::X+5.7*std::cos(b),T::Y+5.7*std::sin(b),T::Deck,b); Control c; c.go=1.; c.viewYaw=b; for(int i=0;i<90;i++) g->Step(c,Dt); if(h.z<T::Deck-.5 || g->riding>=0) { ++out; falls+=g->riding<0; std::printf("  %.0f degrees: he ends at %.1f %.1f %.1f, rides %d\n",b*57.3,h.x-T::X,h.y-T::Y,h.z,g->riding); g->riding=-1; } }
        std::printf("walking out in 48 directions: %d lead down (lift and slide)\n",out); Must(falls==0,"a hole in the railing"); Must(out<=8,"the openings of the lift and the slides are too wide");
        int in=0; for(int k=0;k<24;k++) { const double b=6.283185*k/24.; Put(*g,T::X+5.9*std::cos(b),T::Y+5.9*std::sin(b),T::Deck,b+3.14159); Control c; c.go=1.; c.viewYaw=b+3.14159; for(int i=0;i<150;i++) g->Step(c,Dt); if(std::hypot(h.x-T::X,h.y-T::Y)<T::Room-.6) ++in; } std::printf("walking in: %d of 24 (the door is open to the south)\n",in); Must(in>=1 && in<=4,"the room is shut, or the glass is open");
        // The button.
        Put(*g,T::X,T::Y-1.9,T::Deck,-1.57); Loop(*g,.2); Must(g->nook>=0 && !std::strcmp(g->spots[size_t(g->nook)].id,T::Button),"no button"); Control e; e.use=true; g->Step(e,Dt); Must(g->werf.toren.On() && g->werf.toren.count==1,"no water"); Loop(*g,3.); Must(g->werf.toren.Force()>.99,"no force in it"); Loop(*g,T::Lasts); Must(!g->werf.toren.On(),"it never ends");
    }
    if(Want("glijden")) for(int lane=0;lane<2;lane++) {
        const auto p=T::Down(lane,0.),q=T::Down(lane,1.); auto g=There(p.x,p.y,T::Deck); Pose& h=g->fleet[size_t(Foot)]; double took=0.,most=0.; bool rode=false; Pose was=h;
        for(double t=0.;t<25.;t+=Dt) { g->Step({},Dt); if(g->riding>=0) { rode=true; took=t; } most=std::max(most,std::hypot(h.x-was.x,h.y-was.y,h.z-was.z)/Dt); was=h; if(rode && t>took+2.) break; }
        std::printf("lane %d: %.1f s, at most %.1f m/s, he ends %.1f m from its end, %.2f high\n",lane,took,most,std::hypot(h.x-q.x,h.y-q.y),h.z); Must(rode,"it does not take him"); Must(took>3. && took<12.,"too long or too short"); Must(std::hypot(h.x-q.x,h.y-q.y)<6. && std::abs(h.z-T::Below)<.6,"he does not end at the bottom");
        double steep=0.; for(int i=1;i<200;i++) { const auto u=T::Down(lane,(i-1)/199.),v=T::Down(lane,i/199.); steep=std::max(steep,std::abs(v.z-u.z)/std::max(1e-6,std::hypot(v.x-u.x,v.y-u.y))); } std::printf("  steepest %.2f\n",steep); Must(steep<1.6,"too steep");
    }
    if(Want("poort")) {
        // Through it with a car, then with a plane that lands; and one that comes in from far opens it itself.
        auto g=There(at::VX(250.),at::VY(0.),T::Below); auto& t=g->werf.toren; t.Open(*g,false); Loop(*g,3.); const int car=Car(*g); Must(car>0,"no car"); g->SetActiveForTest(Vehicle(car)); g->fleet[size_t(car)]={T::GateX-60.,T::LineY+2.,T::Below,0.}; Control c; c.go=1.; for(int i=0;i<60*12 && g->fleet[size_t(car)].x<T::GateX+20.;i++) g->Step(c,Dt); std::printf("the car: at %.0f, %d times through\n",g->fleet[size_t(car)].x,t.through); Must(t.through==1,"the car does not count"); Must(t.ring[size_t((t.events-1)&7)].what==T::Say::Through && t.ring[size_t((t.events-1)&7)].his,"nobody says it");
        auto h=There(at::VX(0.),at::VY(60.),T::Below); auto& o=h->werf.toren; const int plane=Plane(*h); Must(plane>0,"no plane"); h->SetActiveForTest(Vehicle(plane)); h->airborne=true; auto& p=h->fleet[size_t(plane)]; p={T::GateX+400.,T::LineY,T::Below+34.,3.14159265}; p.speed=42.; for(int i=0;i<60*12 && p.x>T::GateX-30.;i++) { p.z=std::max(T::Below+3.,T::Below+34.-(T::GateX+400.-p.x)*.075); p.y=T::LineY; p.yaw=3.14159265; p.speed=42.; h->airborne=true; Control d; d.go=.6; h->Step(d,Dt); }
        std::printf("who comes in to land: %d gate, force %.2f, %d times through\n",o.count,o.Force(),o.through); Must(o.count==1 && o.through==1,"no gate for him who lands");
        // Room for him: the engines stand clear of the runway.
        for(double y=-20.;y<=20.;y+=1.) Must(h->Floor(T::GateX,T::LineY+y,T::Below+.4)<T::Below+.1,"something on the runway");
        for(int s=0;s<2;s++) { double top=0.,last=99.; for(int i=0;i<=40;i++) { const auto d=T::Drop(s,i/40.,1.); top=std::max(top,d.z); last=std::abs(d.y-T::LineY); } Must(last<.5 && top>T::Below+17.,"the bows do not meet"); }
    }
    if(Want("langs")) {
        auto g=There(at::VX(0.),at::VY(60.),T::Below); auto& t=g->werf.toren; const int plane=Plane(*g); g->SetActiveForTest(Vehicle(plane)); auto& p=g->fleet[size_t(plane)]; int seen=0; double shake=0.;
        for(int round_=0;round_<3;round_++) { g->airborne=true; p={T::X-160.,T::Y-19.,T::Deck+3.,0.}; p.speed=40.; g->Step({},Dt); g->Step({},Dt); for(int i=0;i<60*8 && p.x<T::X+150.;i++) { p.z=T::Deck+3.; p.y=T::Y-19.; p.yaw=0.; p.speed=40.; g->airborne=true; Control c; c.go=.6; g->Step(c,Dt); shake=std::max(shake,t.Shakes()); } if(t.past>seen) seen=t.past; }
        std::printf("three times past the glass: %d counted, shakes %.2f\n",t.past,shake); Must(t.past==3 && shake>.8,"they do not see him"); g->SetActiveForTest(Foot); Put(*g,T::X+20.,T::Y-20.,T::Below); for(int i=0;i<600;i++) g->Step({},Dt); Must(t.past==3,"a walker makes the tower shake");
        // A friend does it, he stands up there.
        auto h=There(T::X,T::Y-5.6,T::Deck); auto& o=h->werf.toren; for(int i=0;i<60*8;i++) { h->werf.others={{T::X-160.+i*Dt*40.,T::Y-18.,T::Deck+2.}}; h->Step({},Dt); } Must(o.past==1,"he does not see his friend come past"); h->werf.others.clear(); Loop(*h,1.);
    }
    // He calls his rides from up there: they stand below and drive away.
    if(Want("roepen")) {
        auto g=std::make_unique<Game>(); T::Stand(*g); const auto spots=g->spots; int n=0;
        for(const Spot3& s:spots) { if(std::hypot(s.x-T::X,s.y-T::Y)>12.) continue; for(const char* id:{"Aventador","Schoolbus","Cessna172","Ecureuil"}) {
            g->SetActiveForTest(Foot); Put(*g,s.x,s.y,s.z,s.yaw); g->Summon(FindModel(id)); const Pose was=g->Player(); double far=0.; Control c; c.go=1.; for(int k=0;k<30*4 && far<9. && g->active==Garage;k++) { g->Step(c,1./30.); far=std::max(far,std::hypot(g->Player().x-was.x,g->Player().y-was.y)); }
            ++n; if(far<9. || was.z>T::Below+3.) { std::printf("FAIL %s from %s: stands at %.1f %.1f %.1f, gets %.1f m\n",id,s.id,was.x-T::X,was.y-T::Y,was.z,far); ++wrong; } } }
        std::printf("%d rides called from the tower\n",n); Must(n>=12,"no nooks");
    }
    if(Want("samen")) {
        auto one=There(T::X,T::Y-1.9,T::Deck),two=There(at::VX(200.),at::VY(0.),T::Below); one->werf.outside=two->werf.outside=true; one->werf.clock=two->werf.clock=100.; one->words.me=0; two->words.me=1; Control e; e.use=true; std::vector<Werf::Note> post;
        for(int i=0;i<60*4;i++) { one->werf.clock+=Dt; two->werf.clock+=Dt; one->Step(i==10?e:Control{},Dt); two->Step({},Dt); for(const auto& w:one->werf.told) if(w.kind==T::Opens) post.push_back(w); one->werf.told.clear(); two->werf.told.clear(); if(i==20) for(const auto& w:post) two->werf.Hear(w); }
        std::printf("two: %d and %d gates, force %.2f and %.2f, clocks %.2f apart, %d notes\n",one->werf.toren.count,two->werf.toren.count,one->werf.toren.Force(),two->werf.toren.Force(),std::abs(one->werf.toren.t-two->werf.toren.t),int(post.size())); Must(post.size()==1 && two->werf.toren.count==1 && std::abs(one->werf.toren.t-two->werf.toren.t)<.05,"the other does not see the same gate");
    }
    if(!wrong) std::puts("ALL GOOD"); else std::printf("%d THINGS WRONG\n",wrong); return wrong?1:0;
}
