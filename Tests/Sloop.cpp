// The Boemterrein: the press gives back what it eats, the flat comes down and stands up again without a piece missing and without anybody inside a wall,
// the blast throws nobody far, the paint lands where he aims, and two games that hear of each other see the same. Cases: hap flat samen verf wild.
#undef NDEBUG
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace island;
namespace {
int poor=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++poor; } }
constexpr double Dt=1./60.,X=BoomX,Y=BoomY;
using S=Sloop;
std::unique_ptr<Game> Yard()
{
    auto g=std::make_unique<Game>();
    const auto Wall=[&](double x,double y,double w,double d,double top) { g->walls.push_back({X+x,Y+y,w*.5,d*.5,top}); };
    Wall(S::FlatX,S::FlatY,S::Bays*S::Bay,S::FlatDeep,Ground+16.8); Wall(S::PipeX,S::PipeY,2.7,2.7,Ground+S::PipeHigh); Wall(S::PipeX-S::PipeHigh*.5-1.,S::PipeY,S::PipeHigh,2.6,Ground-60.);
    for(double q:{-1.,1.}) Wall(S::HapX+q*(S::HapHalf+S::HapWall*.5),S::HapY,S::HapWall,S::HapDeep*2.,Ground+8.);
    Wall(S::WallX,(S::WallFrom+S::WallTo)*.5,.6,S::WallTo-S::WallFrom,Ground+S::WallHigh);
    g->walls.push_back({X+S::GunX,Y+48.,4.,12.,Ground+S::GunZ,-1.e9,true});
    g->Settle(); Must(g->werf.sloop.flatWall>=0 && g->werf.sloop.pipeWall>=0 && g->werf.sloop.lieWall>=0,"its walls were not found"); return g;
}
void Put(Game& g,Vehicle v,double x,double y,double yaw,double speed=0.,double z=Ground) { g.SetActiveForTest(v); Pose& p=g.fleet[size_t(v)]; p={}; p.x=X+x; p.y=Y+y; p.z=z; p.yaw=yaw; p.speed=speed; g.airborne=false; }
bool Clear_(const Game& g) { const Pose& p=g.Player(); return !g.Obstructed(p.x,p.y,p.z+.3,g.Radius(g.active)*.5,1.); }
struct Dice { unsigned s; double R(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double(s>>8)/16777216.; } };
}
int main(int argc,char** argv)
{
    const auto Want=[&](const char* what) { return argc<2 || !std::strcmp(argv[1],what); };
    if(Want("hap")) {
        // Through the mouth with one car after the other, at every speed.
        for(double v:{4.,9.,15.,24.}) {
            auto g=Yard(); Put(*g,Rally,S::HapX,S::HapY-26.,1.5708,v); auto& s=g->werf.sloop; double low=9.,most=0.,held=0.,stop=0.; bool out=false; double was=g->Player().y;
            for(int i=0;i<60*24;i++) {
                Control c; c.viewYaw=1.5708; c.go=std::abs(g->Player().speed)<v?1.:0.; g->Step(c,Dt); const Pose& p=g->Player(); low=std::min(low,s.Squash()); most=std::max(most,std::abs(p.y-was)/Dt); was=p.y;
                if(s.hap.t<S::Chewed && s.hap.kind==0) { held+=Dt; stop=std::max(stop,std::abs(p.x-X-S::HapX)); } if(p.y>Y+S::HapY+12.) out=true; if(out && s.flatRide<0) break;
            }
            std::printf("at %4.0f m/s: bites %d (kind %d), held for %.1f s, as flat as %.2f, fastest %.0f m/s, out of it %d, flat at the end %.1f\n",v,s.hap.count,s.hap.kind,held,low,most,int(out),s.Squash());
            Must(s.hap.count==1,"it did not bite once"); Must(out,"he did not come out"); Must(v>17.?low>.99:low<.35,"flat or not"); Must(s.Squash()==1. && s.flatRide<0,"he stays flat"); Must(held<2.,"kept too long"); Must(Clear_(*g),"stuck");
        }
        // On foot: it sneezes him out, once, and he lands on his feet.
        auto g=Yard(); Put(*g,Foot,S::HapX,S::HapY,0.); double far_=0.,high=0.; for(int i=0;i<60*6;i++) { g->Step({},Dt); const Pose& p=g->Player(); far_=std::max(far_,Y+S::HapY-p.y); high=std::max(high,p.z-Ground); }
        std::printf("sneezed %.1f m away and %.1f m high, bites %d\n",far_,high,g->werf.sloop.hap.count); Must(g->werf.sloop.hap.count==1 && far_>5. && far_<22. && high<4. && !g->airborne,"the sneeze");
        // The handle, with nothing in it and with a car in it.
        Put(*g,Foot,S::HapX+S::LeverX,S::HapY+S::LeverY,0.); for(int i=0;i<120;i++) g->Step({},Dt); Control e; e.use=true; Must(g->werf.Near(*g)==Werf::Offer::Lever,"no handle"); g->Step(e,Dt); for(int i=0;i<30;i++) g->Step({},Dt); Must(g->werf.sloop.hap.count==2 && g->werf.sloop.hap.kind==2,"the handle does nothing");
    }
    if(Want("flat")) {
        auto g=Yard(); auto& s=g->werf.sloop; Put(*g,Foot,S::KnobX-1.3,S::KnobY,0.); for(int i=0;i<30;i++) g->Step({},Dt); Must(g->werf.Near(*g)==Werf::Offer::Flat,"no plunger");
        const double all=s.High(); Must(all>16.,"no flat"); Control e; e.use=true; g->Step(e,Dt); Must(s.falls[0].t<1.,"the plunger does nothing"); int bad=0; double leap=0.,under=9.,wide=0.; std::array<S::Spot,S::Pieces> last{}; for(int k=0;k<S::Pieces;k++) last[size_t(k)]=s.Piece(k);
        std::array<S::Spot,S::Things> old{}; std::array<bool,S::Things> seen{}; double hop=0.;
        for(int i=0;i<int(24./Dt);i++) {
            g->Step({},Dt);
            for(int k=0;k<S::Pieces;k++) { const auto p=s.Piece(k); auto& q=last[size_t(k)]; const double d=std::sqrt((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y)+(p.z-q.z)*(p.z-q.z)); leap=std::max(leap,d/Dt); if(!std::isfinite(d)) ++bad; if(S::Side(k)<4) under=std::min(under,p.z-Ground); wide=std::max(wide,std::abs(p.y-Y-S::FlatY)); q=p; }
            for(int k=0;k<S::Things;k++) { S::Spot a; const bool up=s.Thing(k,a); if(up && seen[size_t(k)]) { const auto& q=old[size_t(k)]; hop=std::max(hop,std::sqrt((a.x-q.x)*(a.x-q.x)+(a.y-q.y)*(a.y-q.y)+(a.z-q.z)*(a.z-q.z))/Dt); } if(up) Must(std::isfinite(a.x+a.y+a.z) && a.z>Ground-.1,"a thing under the ground"); seen[size_t(k)]=up; old[size_t(k)]=a; }
        }
        std::printf("the flat: pieces %.0f m/s at most, %.2f m above the ground at least, %.1f m from the middle at most; things %.0f m/s; roof %.1f after it\n",leap,under,wide,hop,s.High());
        Must(!bad && leap<32. && under>0. && wide<16. && hop<40.,"the flat falls apart"); Must(s.High()==all && s.falls[0].t>=S::Whole,"it does not stand again");
        double leap2=0.; Put(*g,Foot,S::KnobX+1.3,S::KnobY,0.); g->Step({},Dt); Must(g->werf.Near(*g)==Werf::Offer::Pipe,"no blue plunger"); g->Step(e,Dt); std::array<S::Spot,S::Rings> r{}; for(int k=0;k<S::Rings;k++) r[size_t(k)]=s.Ring(k); double low=9.,west=0.;
        for(int i=0;i<int(24./Dt);i++) { g->Step({},Dt); for(int k=0;k<S::Rings;k++) { const auto p=s.Ring(k); auto& q=r[size_t(k)]; leap2=std::max(leap2,std::sqrt((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y)+(p.z-q.z)*(p.z-q.z))/Dt); low=std::min(low,p.z-Ground); west=std::max(west,X+S::PipeX-p.x); q=p; } }
        std::printf("the chimney: %.0f m/s at most, %.2f above the ground at least, reaches %.1f m\n",leap2,low,west); Must(leap2<48. && low>.7 && west>20. && west<29.,"the chimney"); Must(g->walls[size_t(s.pipeWall)].top>Ground+25. && g->walls[size_t(s.lieWall)].top<Ground,"its walls");
        // People and cars everywhere round it when it goes: nobody ends inside something, nobody is thrown far.
        Dice d{5}; double most=0.; int stuck=0;
        for(int n=0;n<60;n++) {
            const bool foot=n%2==0; auto h=Yard(); auto& t=h->werf.sloop; Put(*h,foot?Foot:Rally,d.R(-46.,52.),d.R(80.,110.),d.R(-3.,3.)); if(!Clear_(*h)) continue; const Pose a=h->Player(); t.Push(*h,0); t.Push(*h,1);
            Must(t.falls[0].both && t.falls[1].both,"two at once are not one"); double off=0.; for(int i=0;i<int(24./Dt);i++) { h->Step({},Dt); const Pose& p=h->Player(); off=std::max(off,std::hypot(p.x-a.x,p.y-a.y)); }
            most=std::max(most,off); if(!Clear_(*h)) { ++stuck; std::printf("  stuck from %.1f %.1f, now %.1f %.1f %.1f\n",a.x-X,a.y-Y,h->Player().x-X,h->Player().y-Y,h->Player().z); }
        }
        std::printf("sixty bystanders: thrown %.1f m at most, %d stuck\n",most,stuck); Must(!stuck && most<30.,"a bystander");
        // On the roof while it goes, and on the empty place when it comes back.
        auto h=Yard(); Put(*h,Foot,S::FlatX+3.,S::FlatY,0.,0.,Ground+16.8); h->werf.sloop.Push(*h,0); double worst=0.,z=h->Player().z; for(int i=0;i<int(14./Dt);i++) { h->Step({},Dt); z=h->Player().z; } Must(z<Ground+1.,"he hangs in the air"); Put(*h,Foot,S::FlatX+3.,S::FlatY,0.); for(int i=0;i<int(10./Dt);i++) { const double before=h->Player().z; h->Step({},Dt); worst=std::max(worst,h->Player().z-before); }
        std::printf("the walls came back under him: he stands %.1f m high now, %.2f m in the fastest frame\n",h->Player().z-Ground,worst); Must(h->Player().z>Ground+16. && worst<.4,"the roof does not lift him");
    }
    if(Want("samen")) {
        // Two games: one pushes red, the other pushes blue; both see both, at the same moment.
        auto a=Yard(),b=Yard(); Put(*a,Foot,S::KnobX-1.3,S::KnobY,0.); Put(*b,Foot,S::KnobX+1.3,S::KnobY,0.); Control e; e.use=true;
        const auto Swap=[&] { for(const auto& n:a->werf.told) b->werf.Hear(n); for(const auto& n:b->werf.told) a->werf.Hear(n); a->werf.told.clear(); b->werf.told.clear(); };
        for(int i=0;i<60*24;i++) { a->Step(i==30?e:Control{},Dt); b->Step(i==90?e:Control{},Dt); Swap(); if(i==60*8) { Must(a->werf.sloop.falls[0].both && b->werf.sloop.falls[0].both && a->werf.sloop.falls[1].both && b->werf.sloop.falls[1].both,"not together"); double off=0.; for(int k=0;k<S::Pieces;k++) { const auto p=a->werf.sloop.Piece(k),q=b->werf.sloop.Piece(k); off=std::max(off,std::hypot(p.x-q.x,p.y-q.y)); } std::printf("the pieces lie %.2f m apart in the two games\n",off); Must(off<.05,"two different heaps"); } }
        // One sits in his car in the mouth, the other pulls the handle; and paint.
        Put(*a,Rally,S::HapX,S::HapY+2.2,1.57); a->werf.sloop.hap.t=99.; Put(*b,Foot,S::HapX+S::LeverX,S::HapY+S::LeverY,0.); for(int i=0;i<60*4;i++) { a->Step({},Dt); b->Step(i==20?e:Control{},Dt); Swap(); } std::printf("bites: %d and %d, his car is %.2f high\n",a->werf.sloop.hap.count,b->werf.sloop.hap.count,a->werf.sloop.Squash()); Must(a->werf.sloop.Squash()<.5,"his friend cannot squeeze him");
        for(const auto& n:{Werf::Note{30,-9,NAN,1.,1.,1.},Werf::Note{31,77,1.,1.,1.,1.},Werf::Note{32,1,9e9,1.,1.,1.},Werf::Note{32,1,0.,0.,1e18,1.},Werf::Note{39,1,0.,0.,0.,1.}}) b->werf.Hear(n);
        b->Step({},Dt);
    }
    if(Want("verf")) {
        auto g=Yard(); auto& s=g->werf.sloop; Put(*g,Foot,S::GunX-1.75,S::GunY[0],0.,0.,Ground+S::GunZ); for(int i=0;i<30;i++) g->Step({},Dt); Must(g->werf.Near(*g)==Werf::Offer::Cannon,"no cannon"); Control e; e.use=true; g->Step(e,Dt); Must(g->werf.on==Werf::Cannon,"he does not get on");
        int wall=0,flat=0,floor=0; Control c; c.go=1.; for(int i=0;i<60*20;i++) { const double u=i/1200.; c.viewYaw=u<.5?.5*std::sin(i*.05):std::atan2(S::FlatY-5.-S::GunY[0],S::FlatX-S::GunX)+.15*std::sin(i*.05); c.viewPitch=u<.5?.12*std::sin(i*.031):.05; g->Step(c,Dt); }
        for(const auto& p:s.splats) if(p.age<1e8) { if(p.on==1) ++flat; else if(p.nz>.5) ++floor; else if(std::abs(p.x-X-S::WallX)<.5) ++wall; Must(std::abs(p.nx)+std::abs(p.ny)+std::abs(p.nz)>.99,"a splash without a wall"); }
        std::printf("%d shots: %d on the white wall, %d on the flat, %d on the ground\n",s.shot,wall,flat,floor); Must(wall>15 && flat>15,"he misses");
        s.Push(*g,0); for(int i=0;i<60*5;i++) g->Step({},Dt); flat=0; for(const auto& p:s.splats) flat+=p.age<1e8 && p.on==1; Must(!flat,"the paint of the flat hangs in the air"); g->Step(e,Dt); Must(g->werf.on==Werf::None && !g->airborne && g->Player().z<Ground+2.,"he does not get off");
    }
    if(Want("wild")) {
        // A child for an hour, on foot and in cars, that presses everything.
        for(unsigned seed=1;seed<=4;seed++) {
            auto g=Yard(); Dice d{seed*131u}; Control c; double next=0.,shut=0.,most=0.; Put(*g,Foot,0.,40.,1.57);
            for(int i=0;i<int(900./Dt);i++) {
                if(i%(60*60)==0 && i) { if(g->werf.Busy()) g->werf.Drop(*g); Put(*g,i%(60*120)?Rally:Foot,d.R(-48.,40.),d.R(-60.,74.),d.R(-3.,3.)); if(!Clear_(*g)) Put(*g,Foot,0.,40.,1.57); }
                if((next-=Dt)<=0.) { next=d.R(.2,2.5); c=Control{}; c.go=d.R(0.,1.)>.2; c.steer=d.R(-1.,1.); const Pose& p=g->Player(); static const double spots[5][2]={{S::HapX,S::HapY},{S::KnobX,S::KnobY},{S::GunX,48.},{S::HapX+8.,S::HapY},{S::FlatX,S::FlatY}}; const auto* q=spots[int(d.R(0.,4.99))]; c.viewYaw=std::atan2(Y+q[1]-p.y,X+q[0]-p.x)+d.R(-.3,.3); }
                c.use=d.R(0.,1.)>.985 && (g->active==Foot); c.jump=d.R(0.,1.)>.99; g->Step(c,Dt); if(g->werf.told.size()>50) g->werf.told.clear();
                const Pose& p=g->Player(); if(!std::isfinite(p.x+p.y+p.z+p.speed)) { Must(false,"not a number"); break; } shut=Clear_(*g)?0.:shut+Dt; most=std::max(most,shut);
            }
            std::printf("seed %u: %d bites, %d + %d falls, %d shots, never more than %.1f s inside something\n",seed,g->werf.sloop.hap.count,g->werf.sloop.falls[0].count,g->werf.sloop.falls[1].count,g->werf.sloop.shot,most); Must(most<4.,"stuck in something");
        }
    }
    std::printf(poor?"%d THINGS WRONG\n":"ALL GOOD\n",poor); return poor?1:0;
}
