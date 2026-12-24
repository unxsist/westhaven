// The wind hall: he can walk in and round it, floats as high as the wind blows and never out of the tube, gets out at every moment; the fourth pull and one more
// blow him out of the roof and he comes down on his feet; and two games see the same wind and leave through the roof together.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using Q=Windhal; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
void Loop(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
Control E() { Control c; c.use=true; return c; }
Control Up() { Control c; c.jump=true; return c; }
std::unique_ptr<Game> There(double x,double y,double yaw=-1.5708) { auto g=std::make_unique<Game>(); Q::Stand(*g); g->werf.wind.gone=false; g->SetActiveForTest(Foot); g->fleet[size_t(Foot)]={x,y,Q::Floor,yaw}; g->airborne=false; g->Step({},Dt); return g; }
constexpr double InX=Q::CX,InY=Q::CY+Q::R+1.6;
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    if(Want("lopen")) {
        // From the apron through the door, and all the way round the tube.
        auto g=There(Q::X+3.,Q::Y+Q::Half+9.); int shut=0; for(double y=Q::Y+Q::Half+8.;y>Q::CY+7.;y-=.5) for(double x:{-6.,-2.,2.,6.}) shut+=g->Obstructed(Q::X+x,y,g->Floor(Q::X+x,y,Q::Floor+.3)+.05,.35);
        for(int k=0;k<72;k++) { const double r=Q::R+1.75,x=Q::CX+r*std::cos(k*.0873),y=Q::CY+r*std::sin(k*.0873); shut+=g->Obstructed(x,y,Q::Floor+.05,.35); } std::printf("%d places shut\n",shut); Must(shut==0,"he cannot walk there");
        double low=1e9,high=-1e9; for(double x=-17.;x<=17.;x+=1.) { const double z=g->Floor(Q::X+x,Q::Y+15.,Q::Floor+.4); low=std::min(low,z); high=std::max(high,z); } Must(high-low<.05,"the floor");
        for(double off:{-5.,-3.,0.,3.,5.}) {
            // He walks straight on from the apron, not aimed at all: somewhere on his way the button is there. And whoever pays no attention walks on round it.
            auto h=There(Q::X+off,Q::Y+Q::Half+9.); const auto& me=h->fleet[size_t(Foot)]; Control c; c.go=1.; c.viewYaw=-1.5708; double seen=-1.,x=0.,y=0.; for(double t=0.;t<9.;t+=Dt) { h->Step(c,Dt); if(seen<0. && h->werf.Near(*h)==Werf::Offer::Float) { seen=t; x=me.x; y=me.y; } }
            std::printf("walks in %.0f m beside the middle: ",off); if(seen>=0.) std::printf("the button after %.1f s at %.1f %.1f; ",seen,x-Q::CX,y-Q::CY); else std::printf("no button; "); std::printf("in the end at %.1f %.1f %.2f\n",me.x-Q::CX,me.y-Q::CY,me.z); Must(seen>0. && y>Q::CY+1.5 && std::abs(me.z-Q::Floor)<.7,"he walks in and may not float"); }
    }
    if(Want("zweven")) {
        auto g=There(InX,InY); auto& q=g->werf.wind; Must(g->werf.Near(*g)==Werf::Offer::Float,"no way in"); g->Step(E(),Dt); Must(g->werf.on==Werf::Blown && q.in,"not in it"); double step=0.; Q::V was=q.at; const auto See=[&](const Control& c,double s) { for(int i=0;i<int(s/Dt);i++) { g->Step(c,Dt); step=std::max(step,std::hypot(q.at.x-was.x,q.at.y-was.y,q.at.z-was.z)); was=q.at; } };
        See({},4.); double before=0.;
        for(int k=1;k<=4;k++) { q.power=k; See({},4.); double mean=0.,far_=0.; for(int i=0;i<240;i++) { See({},Dt*1.01); mean+=q.at.z/240.; far_=std::max(far_,std::hypot(q.at.x-Q::CX,q.at.y-Q::CY)); } std::printf("wind %d: %.1f m above the net, %.1f m from the middle\n",k,mean-Q::Net,far_); Must(std::abs(mean-Q::Net-Q::Rises(k))<.5 && mean>before+1.,"the height"); before=mean; }
        Control c; double out=0.,right=0.; c.steer=1.; for(int i=0;i<90;i++) { See(c,Dt*1.01); right=std::max(right,q.at.x-Q::CX); } for(int i=0;i<1200;i++) { c.steer=i%140<70?1.:-1.; c.go=i%90<45?1.:0.; c.brake=1.-c.go; See(c,Dt*1.01); out=std::max(out,std::hypot(q.at.x-Q::CX,q.at.y-Q::CY)); Must(q.at.z>Q::Net && q.at.z<Q::Floor+Q::High_,"out of the tube"); if(wrong) break; }
        std::printf("steers %.1f m to the right in 1.5 s; at most %.1f m from the middle, fastest %.2f m a frame\n",right,out,step); Must(right>1.5 && out<Q::R-.9 && step<.25,"it does not steer"); g->Step(E(),Dt); Loop(*g,1.); const auto& p=g->Player(); Must(g->werf.on==Werf::None && !g->airborne && std::abs(p.z-Q::Floor)<.3 && !g->Obstructed(p.x,p.y,p.z+.05,.3),"he does not get out");
    }
    if(Want("deur")) {
        // From wherever the button is there he goes in through the door, not through the glass beside it.
        for(double x=-5.5;x<=5.5;x+=1.1) { auto g=There(Q::CX+x,Q::CY+std::sqrt(std::max(0.,6.2*6.2-x*x))); Must(g->werf.Near(*g)==Werf::Offer::Float,"no button here"); g->Step(E(),Dt); const auto& q=g->werf.wind; double at=9.,step=0.; Q::V was=q.at; for(double t=0.;t<1.2;t+=Dt) { g->Step({},Dt); step=std::max(step,std::hypot(q.at.x-was.x,q.at.y-was.y,q.at.z-was.z)); if(std::hypot(was.x-Q::CX,was.y-Q::CY)>Q::R && std::hypot(q.at.x-Q::CX,q.at.y-Q::CY)<=Q::R) at=q.at.x-Q::CX; was=q.at; }
            std::printf("from %.1f m beside it: in at %.2f m from the middle of the door, fastest %.2f m a frame\n",x,at,step); Must(std::abs(at)<1.1 && step<.35,"through the glass"); }
    }
    if(Want("salto")) {
        // Alone: his somersaults make the wind harder, and in the end he goes out of the roof; and down again on his feet, on the ground or on a roof, never in something.
        auto g=There(InX,InY); auto& q=g->werf.wind; g->Step(E(),Dt); Loop(*g,1.2); double t=0.,top=0.; for(;t<120. && g->werf.on==Werf::Blown;t+=Dt) { const bool now=q.Fires()<0. && int(t*60.)%54<4; g->Step(now?Up():Control{},Dt); } std::printf("%d somersaults, blown out after %.1f s, power %d\n",q.flips,t,q.power); Must(g->werf.on==Werf::None && q.flips>=12 && q.flips<=16,"he is not blown out"); Must(g->airborne && g->Player().z>Q::Floor+20.,"not in the sky");
        double s=0.; for(;s<120. && g->airborne;s+=Dt) { g->Step({},Dt); top=std::max(top,g->Player().z); } Loop(*g,1.); const auto& p=g->Player(); std::printf("%.0f m high, down after %.0f s at %.0f %.0f %.1f\n",top-3.,s,p.x,p.y,p.z); Must(top>45. && s<60. && !g->airborne && !g->Obstructed(p.x,p.y,p.z+.05,.3),"the landing"); Must(q.power==2,"the wind does not lie down again");
    }
    if(Want("hond")) {
        // His dog: in with him, never through the glass, out with him at the door, and down with him when the roof has opened.
        for(int way=0;way<2;way++) {
            auto g=There(InX+.6,InY+1.5); const Pet& d=g->pet; g->pet.on=true; g->pet.Whistle(*g); Loop(*g,2.); g->fleet[size_t(Foot)].x=InX; g->fleet[size_t(Foot)].y=InY; g->Step({},Dt); g->Step(E(),Dt); auto& q=g->werf.wind; Must(g->werf.on==Werf::Blown,"he is not in it"); g->Step({},Dt); Must(d.aloft==6,"the dog stays outside");
            double out=0.,near=1e9,step=0.,ox=d.x,oy=d.y,oz=d.z; bool along=true; for(double t=0.;t<(way?60.:12.) && g->werf.on==Werf::Blown;t+=Dt) { g->Step(way && q.Fires()<0. && int(t*60.)%54<4?Up():Control{},Dt); if(g->werf.on!=Werf::Blown) break; along&=d.aloft==6; step=std::max(step,std::sqrt((d.x-ox)*(d.x-ox)+(d.y-oy)*(d.y-oy)+(d.z-oz)*(d.z-oz))); ox=d.x; oy=d.y; oz=d.z; if(q.t>1.2) { out=std::max(out,std::hypot(d.x-Q::CX,d.y-Q::CY)); near=std::min(near,std::hypot(std::hypot(d.x-q.at.x,d.y-q.at.y),d.z+.35-q.at.z)); } }
            Must(along,"the dog falls out"); if(!way) g->Step(E(),Dt); for(double t=0.;t<90. && g->airborne;t+=Dt) g->Step({},Dt); Loop(*g,8.); const auto& p=g->Player(); const double far_=std::hypot(d.x-p.x,d.y-p.y),high=d.z-g->Floor(d.x,d.y,d.z+.3);
            std::printf("%s: at most %.1f m from the middle, %.2f m from him, fastest %.2f m a frame; afterwards %.1f m from him, %.2f above the ground\n",way?"through the roof":"out at the door",out,near,step,far_,high); Must(out<Q::R-.8 && near>.5 && step<.75,"the dog in the wind"); Must(!d.aloft && far_<12. && std::abs(high)<.3 && !g->Obstructed(d.x,d.y,d.z+.05,.15),"the dog is lost");
        }
    }
    if(Want("klap")) {
        // Beside a friend the button does what stands there, at every thing made for two; and where nothing stands it is a high five.
        const auto Beside=[&](double x,double y,const char* what,Werf::Offer want) { auto g=There(x,y); const int was=g->werf.wind.power; auto& f=g->company.all[1]; int claps=-1; for(int i=0;i<3;i++) { f.here=true; f.rides=f.guest=f.still=f.swims=false; f.x=g->Player().x+.9; f.y=g->Player().y+.6; f.z=g->Player().z; g->Step(i==2?E():Control{},Dt); if(g->company.claps>=0) claps=g->company.claps; }
            std::printf("beside a friend %s: %s\n",what,claps>=0?"a high five":g->werf.on==Werf::Blown?"in the wind":g->werf.wind.power>was?"the wheel turns":"something else"); if(want==Werf::Offer::Nothing) Must(claps==1,"no high five where nothing stands"); else Must(claps<0 && (want==Werf::Offer::Float?g->werf.on==Werf::Blown:g->werf.wind.power==was+1),"the high five takes his button"); };
        Beside(Q::WheelX+1.1,Q::WheelY+.6,"at the wheel",Werf::Offer::Wheel); Beside(InX,InY,"at the glass door",Werf::Offer::Float); Beside(Q::X-2.,Q::Y+Q::Half+9.,"on the apron",Werf::Offer::Nothing);
    }
    if(Want("weg")) {
        // Out at every moment, also while the siren sounds; and a call that takes him away.
        int bad=0; for(double out=.1;out<9.;out+=.43) { auto g=There(InX,InY); auto& q=g->werf.wind; q.power=4; g->Step(E(),Dt); Loop(*g,std::min(out,4.)); if(out>4.) { q.fired=g->werf.clock; Loop(*g,out-4.); } if(g->werf.on==Werf::Blown) for(int i=0;i<60 && g->werf.on==Werf::Blown;i++) { g->Step(E(),Dt); g->Step({},Dt); } Loop(*g,1.); for(double s=0.;s<90. && g->airborne;s+=Dt) g->Step({},Dt); Loop(*g,1.); const auto& p=g->Player(); if(g->werf.on || g->airborne || q.in || g->Obstructed(p.x,p.y,p.z+.05,.3)) { ++bad; std::printf("  out after %.1f s: on %d, %s, at %.1f %.1f %.1f\n",out,int(g->werf.on),g->airborne?"in the air":"down",p.x,p.y,p.z); } } Must(!bad,"somewhere he cannot get out");
        auto g=There(InX,InY); g->Step(E(),Dt); Loop(*g,3.); g->werf.Drop(*g); Loop(*g,1.); Must(!g->werf.wind.in && g->werf.on==Werf::None,"he stays in it");
    }
    if(Want("samen")) {
        // One floats, one turns the wheel; then both float, find each other and go out of the roof side by side. Notes take a tenth of a second.
        std::unique_ptr<Game> two[2]={There(InX,InY),There(Q::WheelX+1.1,Q::WheelY+.6)}; for(int i=0;i<2;i++) { two[i]->words.me=i; two[i]->words.on=true; two[i]->words.who=3; two[i]->werf.outside=true; } double now=50.; int step=0; std::vector<std::pair<int,std::pair<int,Werf::Note>>> post;
        const auto Both=[&](const Control& x,const Control& y) { now+=Dt; ++step; for(int i=0;i<2;i++) { const auto& o=two[1-i]->Player(); two[i]->werf.clock=now; two[i]->werf.others={{o.x,o.y,o.z}}; } for(auto& m:post) if(m.first==step) two[1-m.second.first]->werf.Hear(m.second.second);
            for(int i=0;i<2;i++) { two[i]->Step(i?y:x,Dt); for(const auto& m:two[i]->werf.told) post.push_back({step+6,{i,m}}); two[i]->werf.told.clear(); } };
        const auto Long=[&](double s) { for(int i=0;i<int(s/Dt);i++) Both({},{}); }; auto &q=two[0]->werf.wind,&r=two[1]->werf.wind; Both(E(),{}); Long(3.); Must(two[1]->werf.Near(*two[1])==Werf::Offer::Wheel,"not at the wheel"); for(int k=0;k<2;k++) { Both({},E()); Long(1.); } std::printf("wind %d and %d\n",q.power,r.power); Must(q.power==3 && r.power==3,"they do not feel the same wind"); Long(3.); Must(q.at.z>Q::Net+5.5,"he does not rise");
        Both(Control{},Control{}); { auto& p=two[1]->fleet[size_t(Foot)]; p.x=InX; p.y=InY; } Both({},{}); Both({},E()); Long(6.); std::printf("%.1f m apart, together %.1f s\n",std::hypot(q.at.x-r.at.x,q.at.y-r.at.y,q.at.z-r.at.z),q.together); Must(q.together>1. && r.together>1.,"they do not find each other");
        for(int k=0;k<240 && !(q.Fires()>=0.);k++) Both(k%54<4?Up():Control{},k%54<4?Up():Control{}); for(int k=0;k<1200 && q.Fires()<0.;k++) Both(k%54<4?Up():Control{},k%54<4?Up():Control{}); double off[2]={-1.,-1.}; for(double s=0.;s<8. && (off[0]<0. || off[1]<0.);s+=Dt) { Both({},{}); for(int i=0;i<2;i++) if(off[i]<0. && two[i]->werf.on==Werf::None) off[i]=s; }
        const auto &p0=two[0]->Player(),&p1=two[1]->Player(); std::printf("through the roof after %.2f and %.2f s, %.1f m apart\n",off[0],off[1],std::hypot(p0.x-p1.x,p0.y-p1.y,p0.z-p1.z)); Must(off[0]>0. && off[1]>0. && std::abs(off[0]-off[1])<.2 && std::hypot(p0.x-p1.x,p0.y-p1.y,p0.z-p1.z)<9.,"not together"); Long(4.); Must(q.power==r.power && q.stamp==r.stamp,"afterwards it blows differently");
    }
    if(wrong) std::printf("%d WRONG\n",wrong); else std::printf("ALL GOOD\n");
    return wrong?1:0;
}
