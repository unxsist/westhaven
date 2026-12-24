// Regenboogbaai (IslandRegenboog.h), engine-free and with the game's own rules: he walks from the road over the boards to every door and to the harbour light,
// drives there and back, climbs out of the water by himself, and the whale waves when he rings. Exit code 1 when anything does not work.
#include "IslandSim.h"
#include "IslandRegenboog.h"
#include "WijkMuren.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace island;
static int bad=0; static constexpr double Pi_=3.14159265358979;
static void Check(bool ok,const char* what,double a=0.,double b=0.) { std::printf("%s  %s (%.2f, %.2f)\n",ok?"PASS":"FAIL",what,a,b); bad+=!ok; }
static Control To(const Game& g,double x,double y,double gas=1.) { Control c; c.go=gas; c.viewYaw=std::atan2(y-g.Player().y,x-g.Player().x); return c; }
static void Put(Game& g,double x,double y,double z,double yaw=0.) { Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.SetActiveForTest(); }
static double Walk(Game& g,double x,double y,double near=.8,double most=90.) {
    for(double t=0.;t<most;t+=1./60.) { if(std::hypot(g.Player().x-x,g.Player().y-y)<near) return t; g.Step(To(g,x,y),1./60.); }
    return -1.;
}
int main() {
    Game g; regenboog::Build(g); wijkmuren::Lay(g,-2260.,-1690.,-1920.,-1300.); const auto& W=regenboog::Works();
    std::printf("%zu jetties, %zu boards, %zu posts, %zu lanterns, %zu houses\n",W.jetties.size(),W.boards.size(),W.posts.size(),W.lamps.size(),W.houses.size());
    // ---- The place: no ground through the boards, no house in the water or in the rock higher than its sill.
    for(size_t j=0;j<W.jetties.size();j++) { double most=-99.; Waypoint at{}; const auto& l=W.jetties[j].line;
        for(size_t i=0;i<l.size();i++) { const Waypoint &q=l[i],&a=l[i?i-1:0],&b=l[std::min(i+1,l.size()-1)]; const double way=std::atan2(b.y-a.y,b.x-a.x);      // right across the boards, from edge to edge
            for(double c:{-1.,-.5,0.,.5,1.}) { const double h=Terrain(q.x-std::sin(way)*c*W.jetties[j].half,q.y+std::cos(way)*c*W.jetties[j].half)-q.z; if(h>most) { most=h; at=q; } } }
        Check(most<.03,"the ground nowhere comes through the boards of this jetty",double(j),most); if(most>.03) std::printf("  at %.1f %.1f %.2f\n",at.x,at.y,at.z); }
    { double most=-99.; for(double a=0.;a<6.28;a+=.1) for(double r=0.;r<regenboog::Round;r+=1.) most=std::max(most,Terrain(regenboog::PleinX+std::cos(a)*r,regenboog::PleinY+std::sin(a)*r)-regenboog::Deck); Check(most<.02,"nor through the round deck",most); }
    for(size_t k=0;k<W.houses.size();k++) { const auto& h=W.houses[k]; double most=-99.,least=99.; for(double v=0.;v>-h.deep;v-=.5) for(double u=-h.wide*.5;u<=h.wide*.5;u+=.5) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),t=Terrain(h.x+oy*u+ox*v,h.y-ox*u+oy*v)-h.z; most=std::max(most,t); least=std::min(least,t); }
        const bool piles=h.model[7]=='3' || h.model[7]=='4' || h.model[7]=='8'; const bool ok=most<(piles?-.1:1.6) && least>(piles?-9.:h.model[7]=='5'?-6.3:-4.5); Check(ok,"the ground round this house",double(k),most); if(!ok) std::printf("  %s at %.1f %.1f: ground from %.2f to %.2f\n",h.model,h.x,h.y,least,most); }
    { int hit=0; const auto& H=W.houses; const auto in=[](const steiger::House& h,double x,double y,double more) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),dx=x-h.x,dy=y-h.y,u=dx*oy-dy*ox,v=dx*ox+dy*oy; return std::abs(u)<h.wide*.5+more && v<-.05 && v>-h.deep-more; };
      for(size_t a=0;a<H.size();a++) {
        for(size_t b=0;b<H.size();b++) if(a!=b) { bool one=false; for(double v=0.;v>-H[b].deep && !one;v-=.5) for(double u=-H[b].wide*.5;u<=H[b].wide*.5;u+=.5) { const double ox=std::cos(H[b].yaw),oy=std::sin(H[b].yaw); if(in(H[a],H[b].x+oy*u+ox*v,H[b].y-ox*u+oy*v,.5)) { std::printf("  house %zu in %zu\n",b,a); hit++; one=true; break; } } }
        for(size_t j=0;j<W.jetties.size();j++) for(const Waypoint& q:W.jetties[j].line) if(in(H[a],q.x,q.y,W.jetties[j].half-.2)) { std::printf("  jetty %zu against house %zu at %.1f %.1f\n",j,a,q.x,q.y); hit++; break; }
        if(const double dx=H[a].x-regenboog::PleinX,dy=H[a].y-regenboog::PleinY;std::hypot(dx,dy)<regenboog::Round) { std::printf("  house %zu on the round deck\n",a); hit++; }
        for(const auto& b:regenboog::Boats()) if(in(H[a],b.x,b.y,b.half)) { std::printf("  boat at %.1f %.1f against house %zu\n",b.x,b.y,a); hit++; } }
      Check(!hit,"the houses and the boats stand free",hit); }
    for(const auto& b:regenboog::Boats()) { double least=99.; for(double u=-b.half;u<=b.half;u+=.5) least=std::min(least,-Terrain(b.x+std::cos(b.yaw)*u,b.y+std::sin(b.yaw)*u)); if(least<.35) Check(false,"this boat floats",b.x,least); }
    Check(Terrain(regenboog::StaartX,regenboog::StaartY)<-4.5,"water enough for a whale",Terrain(regenboog::StaartX,regenboog::StaartY));
    // ---- On foot from the road to every end and back to the round deck, and to every door.
    const Waypoint road=W.jetties[0].line.front(); Put(g,road.x+3.,road.y,Terrain(road.x+3.,road.y));
    for(size_t j:{size_t(0),size_t(1),size_t(2),size_t(3)}) {
        const auto& l=W.jetties[j].line; bool ok=true; double lowest=99.;
        if(j==1) ok=Walk(g,l.front().x,l.front().y,1.4,20.)>=0.; if(j==2) ok=Walk(g,regenboog::PleinX,regenboog::PleinY,1.6,60.)>=0. && Walk(g,l.front().x,l.front().y,1.2,20.)>=0.;
        if(j==3) { const auto& q=W.jetties[1].line; size_t near=0; for(size_t k=0;k<q.size();k++) if(std::hypot(q[k].x-l.front().x,q[k].y-l.front().y)<std::hypot(q[near].x-l.front().x,q[near].y-l.front().y)) near=k;
            ok=Walk(g,regenboog::PleinX,regenboog::PleinY-regenboog::Round-.6,1.2,30.)>=0. && Walk(g,q[near].x,q[near].y,1.,30.)>=0.; }
        for(size_t k=0;k<l.size() && ok;k+=6) { ok=Walk(g,l[k].x,l[k].y,.8,12.)>=0.; if(k>14) lowest=std::min(lowest,g.Player().z); }
        Check(ok && lowest>regenboog::Deck-.25,"he walks over this jetty to its end, and never lower than",double(j),lowest); if(!ok) std::printf("  he stands at %.1f %.1f %.1f\n",g.Player().x,g.Player().y,g.Player().z);
        if(j) { for(size_t k=l.size();k-- && ok;) if(k%6==0) ok=Walk(g,l[k].x,l[k].y,.8,12.)>=0.;
            if(j==1) { const auto& q=l; for(size_t k=0;k<q.size() && ok && std::hypot(q[k].x-regenboog::PleinX,q[k].y-(regenboog::PleinY-regenboog::Round-2.))>3.;k+=6) ok=Walk(g,q[k].x,q[k].y,.8,12.)>=0.; }
            if(j==2 || j==1) { ok=ok && Walk(g,regenboog::PleinX,regenboog::PleinY,1.8,40.)>=0.; Check(ok,"and back to the round deck",double(j),g.Player().z); } else Check(ok,"and back",double(j),g.Player().z); }
    }
    for(size_t h=0;h<W.houses.size();h++) { const auto& H=W.houses[h]; const double far=H.model[7]=='4' || H.model[7]=='8'?1.0:.7; const double x=H.x+std::cos(H.yaw)*far,y=H.y+std::sin(H.yaw)*far,z=g.Floor(x,y,H.z+.5);
        if(std::abs(z-H.z)>.25 || g.Obstructed(x,y,z+.05,.3)) Check(false,"there is room before the door of house",double(h),z-H.z); }
    // Into the boat house, and out of the water beside every house over the sea.
    // ---- The bell: he walks up to the rope, the whale comes. Ringing once more: a slap and a fountain.
    { regenboog::Whale w; std::vector<regenboog::Event> out; int seen[6]{}; const auto run=[&](double seconds,bool there) { for(double t=0.;t<seconds;t+=1./60.) { const regenboog::Someone me{there?regenboog::BelX:regenboog::BelX+5.,regenboog::BelY,regenboog::Deck}; out.clear(); w.Step(1./60.,std::span<const regenboog::Someone>(&me,1),out); for(const auto& e:out) seen[int(e.what)]++; } };
      run(3.,false); Check(!w.rings && w.up==0.,"she sleeps while nobody rings"); run(4.,true); Check(w.rings==1 && w.up>.9,"one ring: her tail is out",w.up); run(10.,false); Check(w.up==0. && seen[int(regenboog::Does::Gone)]==1 && !seen[int(regenboog::Does::Slap)],"she waves and is gone",w.up);
      run(4.,true); run(.5,false); run(.5,true); run(14.,false); Check(seen[int(regenboog::Does::Slap)]==1 && seen[int(regenboog::Does::Spout)]==1 && w.up==0. && w.back==0.,"rung twice: a slap and a fountain",seen[int(regenboog::Does::Slap)],seen[int(regenboog::Does::Spout)]); }
    { Put(g,regenboog::LichtX,regenboog::LichtY-3.,regenboog::Deck); const bool ok=Walk(g,regenboog::BelX-.35,regenboog::BelY,.6,10.)>=0.; Check(ok,"he can stand at the rope",g.Player().x-regenboog::BelX,g.Player().y-regenboog::BelY); }
    // ---- By car: over the boards to the light and back up to the road.
    for(int kind:{int(Garage)+0,int(Trail)}) { Game d; regenboog::Build(d); wijkmuren::Lay(d,-2260.,-1690.,-1920.,-1300.); Pose& p=d.fleet[size_t(kind)]; p={}; p.x=road.x+7.; p.y=road.y+.5; p.z=Terrain(p.x,p.y)+.4; p.yaw=Pi_; d.SetActiveForTest(Vehicle(kind)); bool ok=true; double worst=0.;
        const auto& a=W.jetties[0].line; const auto& b=W.jetties[1].line; std::vector<Waypoint> way(a.begin(),a.end()); way.insert(way.end(),b.begin(),b.end()); size_t k=4; double t=0.;
        for(;t<150. && k<way.size();t+=1./60.) { const Pose& q=d.Player(); while(k<way.size() && std::hypot(way[k].x-q.x,way[k].y-q.y)<5.) k++; if(k>=way.size()) break; const double want=std::atan2(way[k].y-q.y,way[k].x-q.x),off=Wrap(want-q.yaw); Control c; c.go=std::abs(q.speed)>8.?0.:.6; c.steer=std::clamp(off*2.2,-1.,1.); c.viewYaw=q.yaw; d.Step(c,1./60.); if(q.z<.6) { ok=false; break; } worst=std::max(worst,std::abs(off)); }
        Check(ok && k>=way.size(),"driving over the boards to the end of the quay",double(kind),t); if(k<way.size()) std::printf("  it stands at %.1f %.1f %.1f, place %zu of %zu\n",d.Player().x,d.Player().y,d.Player().z,k,way.size()); }
    // ---- Out of the water again by himself, from all over the cove.
    { int tries=0,out_=0; double longest=0.; for(double x=-2230.;x<=-1960.;x+=13.) for(double y=-1605.;y<=-1350.;y+=13.) { if(Terrain(x,y)>-.7 || regenboog::Taken(x,y,1.)) continue;
        // The nearest boards he can see: he does not swim into the side of a house or a boat.
        const auto sees=[&](double qx,double qy) { const double far=std::hypot(qx-x,qy-y); for(double t=0.;t<far;t+=.5) { const double u=x+(qx-x)*t/far,v=y+(qy-y)*t/far; for(const auto& h:W.houses) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),dx=u-h.x,dy=v-h.y,a=dx*oy-dy*ox,b=dx*ox+dy*oy; if(std::abs(a)<h.wide*.5+.5 && b<.5 && b>-h.deep-.5) return false; } for(const auto& b:regenboog::Boats()) if(std::hypot(u-b.x,v-b.y)<b.half*.8) return false; } return true; };
        double bx=0.,by=0.,near=1e9; for(const auto& j:W.jetties) for(const Waypoint& q:j.line) if(const double d=std::hypot(q.x-x,q.y-y);d<near && sees(q.x,q.y)) { near=d; bx=q.x; by=q.y; } if(near>60.) continue; ++tries; Put(g,x,y,-.6);
        double t=0.; for(;t<70.;t+=1./60.) { g.Step(To(g,bx,by),1./60.); if(!g.Swimming() && g.Player().z>.9) break; } if(t<70.) { out_++; longest=std::max(longest,t); } else std::printf("  not out from %.0f %.0f: he is at %.1f %.1f %.1f\n",x,y,g.Player().x,g.Player().y,g.Player().z); }
      Check(tries>40 && out_>=tries-2,"swimmers who climb out by themselves",out_,tries); std::printf("  the slowest after %.0f s\n",longest); }
    std::printf(bad?"REGENBOOG: %d WRONG\n":"REGENBOOG PASS\n",bad); return bad?1:0;
}
