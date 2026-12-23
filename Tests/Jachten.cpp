// The marina: sails that go up and stay up, two at one rope, the feast when all twelve stand; the little boats that follow him anywhere and find their way
// home; the duck through the wash; and two games that see the same.
#include "IslandSim.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using J=Jachten; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
Control E() { Control c; c.use=true; return c; }
std::unique_ptr<Game> There(double x,double y,double z) { auto g=std::make_unique<Game>(); J::Stand(*g); g->SetActiveForTest(Foot); g->fleet[size_t(Foot)]={x,y,z,0.}; g->airborne=false; g->Step({},Dt); return g; }
void Put(Game& g,double x,double y,double z) { g.fleet[size_t(Foot)]={x,y,z,0.}; g.airborne=false; g.Step({},Dt); }
int Sailboat(const Game& g) { for(int i=1;i<int(g.fleet.size());i++) if(g.KindOf(Vehicle(i))==Kind::Boat && g.fleet[size_t(i)].z<3. && std::hypot(g.fleet[size_t(i)].x-J::X,g.fleet[size_t(i)].y-J::Y)<200.) return i; return -1; }
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    // The lift of the harbour office: he stands on something when he is up, walks onto the balcony, and down again.
    if(Want("lift")) {
        auto g=There(J::TowerX,J::LiftY+2.6,J::Quay); Pose& h=g->fleet[size_t(Foot)]; Put(*g,J::TowerX,J::LiftY,J::Quay); double t=0.; for(;t<15. && g->riding<0;t+=Dt) g->Step({},Dt); for(;t<15. && g->riding>=0;t+=Dt) g->Step({},Dt); Loop(*g,1.5);
        std::printf("the lift: %.1f s, he stands %.2f above the quay\n",t,h.z-J::Quay); Must(std::abs(h.z-J::Balcony)<.05,"he falls out of the lift"); h.yaw=-1.5708; Control c; c.go=1.; c.viewYaw=-1.5708; Loop(*g,1.2,c); std::printf("  and walks to %.1f %.1f, %.2f high\n",h.x-J::TowerX,h.y-J::TowerY,h.z-J::Balcony); Must(std::abs(h.z-J::Balcony)<.05 && h.y<J::TowerY+4.2,"he does not get onto the balcony");
    }
    if(Want("zeilen")) {
        auto g=There(J::Lies(0).x,J::Y,J::JettyZ); auto& j=g->werf.jachten; int hoisted=0;
        for(int i=0;i<J::Yachts;i++) {
            const auto b=J::Lies(i); Must(Terrain(b.x,b.y)<-2.5,"a yacht on the ground"); Put(*g,b.x,J::Y+b.side*1.4,J::JettyZ); int which=-1; Must(j.Near(*g,&which)==J::Offer::Hoist && which==i,"no rope to pull");
            g->Step(E(),Dt); Must(j.sails[size_t(i)].up,"it does not go up"); const double at=j.sails[size_t(i)].high; Must(at>0.,"not in the same moment"); hoisted+=j.sails[size_t(i)].up; Loop(*g,1.);
        }
        Loop(*g,3.); std::printf("%d sails up, %d stand, party %.1f s old, %d parties\n",hoisted,j.Up(),j.party,j.parties); Must(j.Up()==J::Yachts && j.Feast() && j.parties==1,"no feast"); Loop(*g,50.); Must(!j.Feast() && j.parties==1,"the feast never ends");
        const unsigned kept=j.Which(); Must(kept==0xfffu,"not all are kept"); auto h=There(0.,0.,3.); h->werf.jachten.Hang(kept); Must(h->werf.jachten.Up()==J::Yachts,"not back after loading"); Loop(*h,1.); std::printf("after loading: %d stand, %d parties\n",h->werf.jachten.Up(),h->werf.jachten.parties);
        g->Step(E(),Dt); Must(!j.sails[11].up,"it does not come down"); Loop(*g,3.); Must(j.sails[11].high==0.,"still up");
    }
    if(Want("eendjes")) {
        // He takes the yacht that lies there, past the little boats, a long way round, and leaves them behind.
        auto g=There(J::X,J::Y,J::JettyZ); auto& j=g->werf.jachten; Loop(*g,20.); double apart=0.; for(int k=1;k<J::Little;k++) apart=std::max(apart,std::hypot(j.little[size_t(k)].x-j.little[size_t(k-1)].x,j.little[size_t(k)].y-j.little[size_t(k-1)].y));
        std::printf("behind their teacher: %.1f m from the first, at most %.1f m between two\n",std::hypot(j.teacher.at.x-j.little[0].x,j.teacher.at.y-j.little[0].y),apart); Must(apart<9. && apart>2.,"no row");
        const int boat=Sailboat(*g); Must(boat>0,"no boat here"); g->SetActiveForTest(Vehicle(boat)); auto& p=g->fleet[size_t(boat)]; p.x=J::RoundX-20.; p.y=J::RoundY; p.speed=0.; Control c; double t=0.; for(;t<90. && j.leads<0;t+=Dt) { const double want=std::atan2(j.little[0].y-p.y,j.little[0].x-p.x); c.go=.5; c.steer=std::clamp(std::remainder(want-p.yaw,6.283185)*2.,-1.,1.); g->Step(c,Dt); }
        std::printf("they follow after %.0f s\n",t); Must(j.leads==0,"they do not follow");
        const double sx[]={1300.,1240.,1215.,1225.,1300.},sy[]={319.,300.,200.,100.,60.}; double dry=-99.,row=0.,fast=0.; int at=0; for(t=0.;t<240. && at<5;t+=Dt) {
            if(std::hypot(sx[at]-p.x,sy[at]-p.y)<14.) { ++at; continue; } const double want=std::atan2(sy[at]-p.y,sx[at]-p.x); c.go=std::abs(p.speed)>7.?0.:.6; c.steer=std::clamp(std::remainder(want-p.yaw,6.283185)*2.,-1.,1.); const auto was=j.little; g->Step(c,Dt);
            for(int k=0;k<J::Little;k++) { const auto &b=j.little[size_t(k)],&o=was[size_t(k)]; dry=std::max(dry,Terrain(b.x,b.y)); fast=std::max(fast,std::hypot(b.x-o.x,b.y-o.y)/Dt); if(k) row=std::max(row,std::hypot(b.x-j.little[size_t(k-1)].x,b.y-j.little[size_t(k-1)].y)); }
        }
        std::printf("along: %.0f s, %d of 5 places, the last one %.0f m behind him, at most %.1f m between two, fastest %.1f m/s, shallowest %.1f m\n",t,at,std::hypot(j.little[5].x-p.x,j.little[5].y-p.y),row,fast,dry); Must(at==5 && j.leads==0,"they stayed behind"); Must(row<16. && fast<14. && dry<-.5,"not a row on the water");
        // He goes away: they turn round and are home within a few minutes.
        p.x=900.; p.y=1900.; for(t=0.;t<20. && !j.homeward;t+=Dt) g->Step({},Dt); Must(j.homeward,"they wait for ever"); for(t=0.;t<400. && j.homeward;t+=Dt) g->Step({},Dt); Loop(*g,25.); const double home=std::hypot(j.little[0].x-j.teacher.at.x,j.little[0].y-j.teacher.at.y);
        std::printf("home after %.0f s, %.1f m behind their teacher\n",t,home); Must(!j.homeward && home<14.,"not home");
    }
    if(Want("eend")) {
        auto g=There(J::StepX,J::StepY,.62); auto& w=g->werf; auto& j=w.jachten; Must(w.Near(*g)==Werf::Offer::Duck,"no way in"); g->Step(E(),Dt); Must(w.on==Werf::Eend,"not in it"); double high=0.,step=0.,far_=0.,t=0.; auto was=j.Duck(); const int coat=j.Colour();
        for(;t<90. && w.on==Werf::Eend;t+=Dt) { g->Step({},Dt); const auto b=j.Duck(); high=std::max(high,b.at.z); step=std::max(step,std::hypot(b.at.x-was.at.x,b.at.y-was.at.y,b.at.z-was.at.z)); far_=std::max(far_,b.at.x); was=b; if(t>18. && t<18.+Dt) { j.Hear(J::Presses,1,0.,0.,0.); } }
        const auto& p=g->fleet[size_t(Foot)]; std::printf("through the wash in %.1f s, highest %.1f m, to x %.0f, largest step %.3f m; its coat %d then %d; he stands at %.1f %.1f %.2f\n",t,high,far_,step,coat,j.Colour(),p.x,p.y,p.z);
        Must(t>40. && t<70. && high<6.5 && step<.25,"the way through the wash"); Must(coat!=j.Colour(),"no new coat"); Loop(*g,2.); Must(!g->Swimming() && !g->airborne,"he does not stand");
        // Out at every moment: never stuck, never in something.
        int bad=0; for(double out=.8;out<55.;out+=2.3) { auto h=There(J::StepX,J::StepY,.62); h->Step(E(),Dt); Loop(*h,out); if(h->werf.on!=Werf::Eend) { ++bad; continue; } h->Step(E(),Dt); Loop(*h,4.); if(h->werf.on!=Werf::None || h->airborne || (!h->Swimming() && h->Obstructed(h->Player().x,h->Player().y,h->Player().z+.05,.3))) { ++bad; std::printf("  out after %.1f s: at %.1f %.1f %.2f\n",out,h->Player().x,h->Player().y,h->Player().z); } } Must(bad==0,"out of the duck");
    }
    if(Want("samen")) {
        auto x=There(J::Lies(3).x,J::Y+1.4,J::JettyZ),y=There(J::Lies(3).x,J::Y+1.4,J::JettyZ); x->words.me=0; y->words.me=1; x->werf.outside=y->werf.outside=true; double now=50.; std::vector<std::pair<int,Werf::Note>> post;
        const auto Both=[&](const Control& cx,const Control& cy) { now+=Dt; x->werf.clock=y->werf.clock=now; const auto &p=x->Player(),&q=y->Player(); x->werf.others={{q.x,q.y,q.z}}; y->werf.others={{p.x,p.y,p.z}}; for(auto& [to,o]:post) (to?y:x)->werf.Hear(o); post.clear(); x->Step(cx,Dt); y->Step(cy,Dt); for(const auto& o:x->werf.told) post.push_back({1,o}); for(const auto& o:y->werf.told) post.push_back({0,o}); x->werf.told.clear(); y->werf.told.clear(); };
        Both({},{}); Both(E(),{}); for(int i=0;i<90;i++) Both({},{}); Both({},E()); for(int i=0;i<200;i++) Both({},{}); auto &s=x->werf.jachten,&r=y->werf.jachten; std::printf("one rope: up %d %d, together %d %d, balloon %.1f %.1f\n",s.sails[3].up,r.sails[3].up,s.sails[3].two,r.sails[3].two,s.sails[3].balloon,r.sails[3].balloon);
        Must(s.sails[3].up && r.sails[3].up && s.sails[3].two && r.sails[3].two && s.sails[3].balloon==1. && r.sails[3].balloon==1.,"no balloon sail");
        Put(*x,J::StepX,J::StepY,.62); Put(*y,J::ButtonX,J::ButtonY,J::Quay); Both({},{}); Both(E(),{}); for(int i=0;i<60*17;i++) Both({},{}); Both({},E()); for(int i=0;i<30;i++) Both({},{}); std::printf("in the duck %d, clocks %.2f apart, squirts %d %d, foam %.2f\n",x->werf.on==Werf::Eend,std::abs(s.t-r.t),s.squirts,r.squirts,s.Foam());
        Must(x->werf.on==Werf::Eend && std::abs(s.t-r.t)<.1 && s.squirts==1 && r.squirts==1 && s.Foam()>.5 && s.Colour()==r.Colour(),"not one wash");
    }
    std::puts(wrong?"NOT GOOD":"Jachten: all good"); return wrong?1:0;
}
