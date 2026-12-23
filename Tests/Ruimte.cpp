// The space station with its rooms, everything that floats there, the sledge and the moon: nobody gets stuck or lost, nothing goes through a wall, and
// every way leads home. Cases, each by itself: hal zwemmen dingen slee maan muizen vrienden hond.
#undef NDEBUG
#include "IslandSim.h"
#include "IslandRuimte.inl"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace island;
namespace {
int poor=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++poor; } }
constexpr double Dt=1./30.,Sx=Spaceport::StationX,Sy=Spaceport::StationY,Sz=Spaceport::StationZ;
struct Dice { unsigned s; double R(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double(s>>8)/16777216.; } };
std::unique_ptr<Game> Up()
{
    auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot);
    g->space.trip=Spaceport::Floating; g->space.suit=true; g->space.stage=Spaceport::Waiting; g->space.clock=60.;
    g->fleet[Foot]={Sx,Sy,Sz-5.4,0.}; g->ruimte.Arrive(*g); return g;
}
double Hull(const Pose& p) { return Ruimte::Hull(p.x-Sx,p.y-Sy,p.z+.6-Sz); }
// Swims to a place in the station, looking straight at it.
bool Go(Game& g,double x,double y,double z,double reach,double seconds)
{
    for(int i=0;i<int(seconds/Dt);i++) {
        const Pose& p=g.fleet[Foot]; const double dx=Sx+x-p.x,dy=Sy+y-p.y,dz=Sz+z-p.z-.6,flat=std::hypot(dx,dy),d=std::hypot(flat,dz);
        if(d<reach) return true;
        Control c; c.viewYaw=std::atan2(dy,dx); c.viewPitch=std::atan2(dz,flat); c.go=std::min(1.,d*.7); g.Step(c,Dt); Must(Hull(g.fleet[Foot])>.35,"he is in a wall on his way");
        if(poor) return false;
    }
    return false;
}
}
int main(int argc,char** argv)
{
    const auto Want=[&](const char* what) { return argc<2 || !std::strcmp(argv[1],what); };
    if(Want("hal")) {
        // The rooms are open, the walls are closed, and the doors lead outside: along every tube there is room for him.
        for(const auto& b:ruimte_::Balls) Must(Ruimte::Hull(b[0],b[1],b[2])>1.5,"a room is full");
        for(const auto& t:ruimte_::Tubes) for(int i=0;i<=40;i++) { const double u=i/40.; Must(Ruimte::Hull(t[0]+(t[3]-t[0])*u,t[1]+(t[4]-t[1])*u,t[2]+(t[5]-t[2])*u)>.9,"a tube is shut"); }
        for(const auto& t:ruimte_::Doors) for(int i=0;i<=60;i++) { const double u=-.1+1.35*i/60.; const double h=Ruimte::Hull(t[0]+(t[3]-t[0])*u,t[1]+(t[4]-t[1])*u,t[2]+(t[5]-t[2])*u); if(h<.9) std::printf("  door at %.1f %.1f %.1f, part %.2f: %.2f\n",t[0],t[1],t[2],u,h); Must(h>.9,"a door is shut"); }
        // From the middle outwards in every direction: a wall, unless there is a door.
        Dice d{7}; int open=0; for(int k=0;k<4000;k++) { const double a=d.R(0.,6.283),s=d.R(-1.,1.),c=std::sqrt(1.-s*s); bool wall=false; for(double r=0.;r<70.;r+=.05) if(Ruimte::Hull(r*c*std::cos(a),r*c*std::sin(a),r*s)<0.) { wall=true; break; } open+=!wall; }
        std::printf("from the hall one sees the open sky in %d of 4000 directions\n",open); Must(open>5 && open<160,"the hall leaks");
        for(const auto& s:SpaceStars) { const double h=Ruimte::Hull(s[0],s[1],s[2]); std::printf("star at %.0f %.0f %.0f: %.1f m free, %s\n",s[0],s[1],s[2],h,Ruimte::Rooms(s[0],s[1],s[2])<0.?"inside":"outside"); Must(h>1.3,"a star is in a wall"); }
        for(const auto& h:ruimte_::Homes) Must(Ruimte::Hull(h.x,h.y,h.z)>h.r*.98,"something floats in a wall");
        for(const auto& p:ruimte_::Probe) Must(std::abs(Ruimte::Moon(Ruimte::MoonX+p[0],Ruimte::MoonY+p[1])-Ruimte::MoonZ-p[2])<2e-3,"the moon of the model is another moon");
        for(int i=0;i<Ruimte::HoleCount;i++) Must(std::hypot(Ruimte::Holes[i][0]-ruimte_::Holes[i][0],Ruimte::Holes[i][1]-ruimte_::Holes[i][1])<1e-9,"the holes of the mice are elsewhere");
    }
    if(Want("zwemmen")) {
        // A child that swims about as it likes, for an hour: never in a wall, never lost; and to every room and out of every door on purpose.
        for(unsigned seed=1;seed<=4;seed++) {
            auto g=Up(); Dice d{seed*977u}; Control c; double next=0.,low=9.,far_=0.; int in=0,all=0,puffed=0;
            for(int i=0;i<int(900./Dt);i++) {
                if((next-=Dt)<=0.) { next=d.R(.3,3.); c=Control{}; c.go=d.R(0.,1.)>.2?1.:0.; c.brake=d.R(0.,1.)>.85?1.:0.; c.steer=std::round(d.R(-1.,1.)); c.boost=d.R(0.,1.)>.5; c.viewYaw=d.R(-3.14,3.14); c.viewPitch=d.R(-1.2,1.2); c.up=std::round(d.R(-.8,.8)); }
                c.use=g->ruimte.Near(*g)==Ruimte::Offer::Zoef && d.R(0.,1.)>.985; puffed+=c.use;                 // and every now and then a puff of his jets
                g->Step(c,Dt); const Pose& p=g->fleet[Foot]; const double h=Hull(p); low=std::min(low,h); far_=std::max(far_,std::hypot(std::hypot(p.x-Sx,p.y-Sy),p.z-Sz)); ++all; in+=Ruimte::Rooms(p.x-Sx,p.y-Sy,p.z+.6-Sz)<0.;
                Must(std::isfinite(p.x+p.y+p.z) && h>.35,"he is in a wall"); if(poor) break;
            }
            std::printf("seed %u: closest to a wall %.2f m, farthest %.0f m, %d%% of the time inside\n",seed,low,far_,in*100/std::max(1,all)); Must(far_<290. && puffed>200 && g->space.trip==Spaceport::Floating,"he got lost");
        }
        auto g=Up(); Must(Go(*g,0.,0.,0.,1.5,20.),"the hall"); Must(Go(*g,-20.,0.,0.,1.5,20.) && Go(*g,-29.,0.,-2.,1.5,20.),"the great window"); Must(Go(*g,0.,0.,0.,1.5,30.) && Go(*g,20.,0.,0.,1.5,20.) && Go(*g,29.,0.,3.,1.5,20.),"the garden");
        Must(Go(*g,20.,0.,0.,1.5,20.) && Go(*g,0.,0.,0.,1.5,30.) && Go(*g,0.,18.,0.,1.5,20.) && Go(*g,0.,26.,0.,1.5,20.),"the play room"); Must(Go(*g,0.,40.,0.,1.5,20.),"out of the play room"); Must(Go(*g,0.,30.,0.,1.5,20.) && Go(*g,0.,0.,0.,1.5,30.) && Go(*g,0.,0.,11.8,1.2,20.),"out at the top");
        Must(Go(*g,0.,0.,5.,1.5,20.) && Go(*g,0.,0.,0.,1.5,20.) && Go(*g,0.,-22.,0.,1.5,30.) && Go(*g,0.,-35.,0.,1.2,20.),"out in the north");
        std::puts("every room and every door: been there");
    }
    if(Want("dingen")) {
        // He pushes things about: they fly off and bounce, none goes through a wall, and they come back.
        auto g=Up(); Dice d{41}; Control c; double next=0.,worst=9.,fast=0.; int pushed=0,burst=0,seen=0,aim=-1; Must(Go(*g,0.,0.,0.,1.5,20.) && Go(*g,20.,0.,0.,1.5,30.),"to the garden"); seen=g->ruimte.events;
        for(int i=0;i<int(900./Dt);i++) {
            if((next-=Dt)<=0.) { next=d.R(.4,2.); const Pose& p=g->fleet[Foot];
                // Something that he can see from where he is; when there is nothing, back to the hall or into a room.
                const auto Clear=[&](double x,double y,double z) { for(int k=1;k<40;k++) { const double u=k/40.; if(Ruimte::Hull(p.x-Sx+(x-p.x)*u,p.y-Sy+(y-p.y)*u,p.z+.6-Sz+(z-p.z-.6)*u)<.5) return false; } return true; };
                Ruimte::Thing t; bool found=false; for(int k=0;k<60 && !found;k++) { aim=int(d.R(0.,double(g->ruimte.things.size())-.01)); t=g->ruimte.things[size_t(aim)]; found=t.there && Clear(t.x,t.y,t.z); }
                for(int k=0;k<60 && (!found || d.R(0.,1.)>.6);k++) { const auto& b=ruimte_::Balls[size_t(d.R(0.,4.99))]; if(Clear(Sx+b[0],Sy+b[1],Sz+b[2])) { t.x=Sx+b[0]; t.y=Sy+b[1]; t.z=Sz+b[2]; next=6.; aim=-1; break; } }
                c=Control{}; c.go=1.; c.boost=d.R(0.,1.)>.6; c.viewYaw=std::atan2(t.y-p.y,t.x-p.x); c.viewPitch=std::atan2(t.z-p.z-.6,std::hypot(t.x-p.x,t.y-p.y)); }
            if(aim>=0) { const auto& t=g->ruimte.things[size_t(aim)]; const Pose& p=g->fleet[Foot]; if(t.there) { c.viewYaw=std::atan2(t.y-p.y,t.x-p.x); c.viewPitch=std::atan2(t.z-p.z-.6,std::hypot(t.x-p.x,t.y-p.y)); } }      // a child keeps looking at what it goes for
            g->Step(c,Dt);
            for(;seen<g->ruimte.events;seen++) { const auto& e=g->ruimte.ring[size_t(seen%24)]; pushed+=e.what==Ruimte::Say::Push; burst+=e.what==Ruimte::Say::Burst; }
            for(const auto& t:g->ruimte.things) if(t.there) { const double h=Ruimte::Hull(t.x-Sx,t.y-Sy,t.z-Sz)-t.r; worst=std::min(worst,h); fast=std::max(fast,std::sqrt(t.vx*t.vx+t.vy*t.vy+t.vz*t.vz)); Must(std::isfinite(h) && std::hypot(std::hypot(t.x-Sx,t.y-Sy),t.z-Sz)<260.,"something is lost"); }
            Must(Hull(g->fleet[Foot])>.35,"he is in a wall"); if(poor) break;
        }
        std::printf("pushed %d times, %d water balls burst, deepest in a wall %.2f m, fastest %.1f m/s, %zu notes\n",pushed,burst,worst,fast,g->ruimte.told.size()); Must(pushed>60 && burst>2,"nothing moves"); Must(worst>-.45,"something goes through a wall"); Must(fast<20.,"something is too fast");
    }
    if(Want("slee") || Want("maan")) {
        auto g=Up(); Must(Go(*g,0.,-22.,0.,1.5,30.) && Go(*g,0.,-37.,0.,1.6,20.),"to the sledge");
        Must(g->ruimte.Near(*g)==Ruimte::Offer::Sledge,"no sledge there"); Control e; e.use=true; g->Step(e,Dt); Must(g->ruimte.rides && g->space.trip==Spaceport::Floating,"not on the sledge");
        // To the moon: he looks at it and goes. Down by itself, off, and there he stands.
        double t=0.,low=1e9,fast=0.; for(;t<120. && !(g->fleet[Foot].z<Ruimte::Moon(g->fleet[Foot].x,g->fleet[Foot].y)+1.4 && std::hypot(g->fleet[Foot].x-Ruimte::MoonX,g->fleet[Foot].y-Ruimte::MoonY)<60.);t+=Dt) {
            const Pose& p=g->fleet[Foot]; const double dx=Ruimte::MoonX-10.-p.x,dy=Ruimte::MoonY-10.-p.y,flat=std::hypot(dx,dy),dz=(flat>200.?Ruimte::MoonZ+60.:Ruimte::Moon(p.x,p.y))-p.z; Control c; c.viewYaw=std::atan2(dy,dx); c.viewPitch=std::atan2(dz,std::max(6.,flat)); c.go=1.; c.boost=flat>300.; g->Step(c,Dt); low=std::min(low,Ruimte::Hull(p.x-Sx,p.y-Sy,p.z-Sz)); fast=std::max(fast,g->ruimte.sledge.v);
        }
        std::printf("to the moon in %.0f s, fastest %.0f m/s, nearest to the station %.1f m\n",t,fast,low); Must(t<110.,"the sledge does not get to the moon"); Must(low>.8,"through the station");
        g->Step(e,Dt); Must(g->ruimte.walks && !g->ruimte.rides,"not off the sledge"); for(int i=0;i<150;i++) g->Step({},Dt); Must(g->ruimte.low<.01,"he does not come down");
        Control j; j.jump=true; g->Step(j,Dt); double high=0.,air=0.; for(int i=0;i<400 && (i<3 || g->ruimte.low>0.);i++) { g->Step({},Dt); high=std::max(high,g->ruimte.low); air+=Dt; } std::printf("a jump: %.1f m high, %.1f s\n",high,air); Must(high>4.5 && high<9. && air>3. && air<6.5,"the jump");
        // All over it, a quarter of an hour: always on the ground or above it, never past the edge.
        for(unsigned seed=1;seed<=3;seed++) { Dice d{seed*31u}; Control c; double next=0.,far_=0.,under=0.,step=0.; for(int i=0;i<int(900./Dt);i++) { if((next-=Dt)<=0.) { next=d.R(.5,6.); c=Control{}; c.go=d.R(0.,1.)>.15; c.steer=std::round(d.R(-1.,1.)); c.boost=d.R(0.,1.)>.4; c.viewYaw=d.R(-3.14,3.14); } c.jump=d.R(0.,1.)>.985; const Pose was=g->fleet[Foot]; g->Step(c,Dt); const Pose& p=g->fleet[Foot]; far_=std::max(far_,std::hypot(p.x-Ruimte::MoonX,p.y-Ruimte::MoonY)); under=std::min(under,p.z-Ruimte::Moon(p.x,p.y)); step=std::max(step,std::hypot(p.x-was.x,p.y-was.y)); }
            std::printf("on the moon, seed %u: farthest %.0f m, under the ground %.3f m, largest step %.2f m\n",seed,far_,under,step); Must(far_<Ruimte::MoonEdge+45. && under>-.02 && step<.5,"walking on the moon"); }
        // Back: to the sledge, on, to the station, off, and home.
        const auto Walk=[&](double x,double y,double reach) { for(int i=0;i<int(200./Dt);i++) { const Pose& p=g->fleet[Foot]; const double d=std::hypot(x-p.x,y-p.y); if(d<reach) return true; Control c; c.go=1.; c.boost=true; c.viewYaw=std::atan2(y-p.y,x-p.x)+(i%400>330?.9:0.); g->Step(c,Dt); } return false; };
        Must(Walk(Ruimte::MoonX+Ruimte::FlagX,Ruimte::MoonY+Ruimte::FlagY,2.),"to the flag"); g->Step({},Dt); g->Step(e,Dt); Must(g->ruimte.flag,"no flag");
        Must(Walk(g->ruimte.sledge.x,g->ruimte.sledge.y,2.4),"back to the sledge"); for(int i=0;i<90;i++) g->Step({},Dt); g->Step(e,Dt); Must(g->ruimte.rides,"not on the sledge again");
        for(t=0.;t<150. && std::hypot(std::hypot(g->fleet[Foot].x-Sx,g->fleet[Foot].y-Sy+60.),g->fleet[Foot].z-Sz)>25.;t+=Dt) { const Pose& p=g->fleet[Foot]; const double dx=Sx-p.x,dy=Sy-60.-p.y,dz=Sz-p.z; Control c; c.viewYaw=std::atan2(dy,dx); c.viewPitch=t<4.?1.:std::atan2(dz,std::hypot(dx,dy)); c.go=1.; c.boost=true; g->Step(c,Dt); }
        std::printf("back at the station in %.0f s\n",t); Must(t<140.,"not back at the station"); for(int i=0;i<120;i++) { Control c; c.brake=1.; c.viewYaw=g->ruimte.sledge.yaw; g->Step(c,Dt); }
        g->Step(e,Dt); Must(!g->ruimte.rides && !g->ruimte.walks,"not off at the station"); g->fleet[Foot].x+=12.; g->Step({},Dt); g->Step(e,Dt); Must(g->space.trip==Spaceport::Floating && std::hypot(std::hypot(g->space.vx,g->space.vy),g->space.vz)>4.,"no puff outside"); g->fleet[Foot]={Sx,Sy,Sz-16.6,0.}; g->space.vx=g->space.vy=g->space.vz=0.; for(int i=0;i<150;i++) g->Step({},Dt); Must(g->ruimte.Near(*g)==Ruimte::Offer::Home,"the capsule does not take him home"); g->Step(e,Dt); Must(g->space.trip==Spaceport::Returning,"the way home does not begin");
        for(int i=0;i<int(60./Dt) && g->space.trip!=Spaceport::Grounded;i++) g->Step({},Dt);
        Must(g->space.trip==Spaceport::Grounded && !g->space.suit && g->fleet[Foot].z<20.,"not home");
    }
    if(Want("muizen")) {
        auto g=Up(); auto& r=g->ruimte; r.walks=true; g->fleet[Foot]={Ruimte::MoonX-30.,Ruimte::MoonY+38.,Ruimte::Moon(Ruimte::MoonX-30.,Ruimte::MoonY+38.),0.}; int out=0; for(int i=0;i<150;i++) g->Step({},Dt);
        for(const auto& m:r.mice) out+=m.out>.9;
        std::printf("mice that look out when he comes: %d of %d\n",out,Ruimte::MouseCount); Must(r.dance>0. || out>=3,"no mice");
        // He runs after them, and they dive and squeak; then he stands still and they come.
        r.dance=0.; for(int i=0;i<int(60./Dt);i++) { const auto& m=r.mice[size_t(i/90%Ruimte::MouseCount)]; const Pose& p=g->fleet[Foot]; Control c; c.go=1.; c.viewYaw=std::atan2(m.y-p.y,m.x-p.x); g->Step(c,Dt); }
        std::printf("a minute of hide and seek: %d squeaks\n",r.squeaks); Must(r.squeaks>=5,"nobody squeaks"); for(int i=0;i<int(10./Dt);i++) g->Step({},Dt); int round=0; for(const auto& m:r.mice) { const Pose& p=g->fleet[Foot]; round+=std::hypot(m.x-p.x,m.y-p.y)<3.2; }
        std::printf("he stands still: %d mice round him\n",round); Must(round==Ruimte::MouseCount,"they do not come"); Must(r.Near(*g)==Ruimte::Offer::Bite || r.Near(*g)==Ruimte::Offer::Nothing,"what is there to do");
    }
    if(Want("vrienden")) {
        // Two games: what the one pushes flies in the other as well.
        auto a=Up(),b=Up(); Must(Go(*a,0.,0.,0.,1.5,20.),"the hall"); for(int k=0;k<40;k++) a->Step({},Dt); double worst=0.; int sent=0;
        for(int i=0;i<int(60./Dt);i++) { const auto& t=a->ruimte.things[size_t(i/200%2)]; const Pose& p=a->fleet[Foot]; Control c; c.go=1.; c.viewYaw=std::atan2(t.y-p.y,t.x-p.x); c.viewPitch=std::atan2(t.z-p.z-.6,std::hypot(t.x-p.x,t.y-p.y)); a->Step(c,Dt); b->Step({},Dt); for(const auto& n:a->ruimte.told) { b->ruimte.Hear(n); ++sent; } a->ruimte.told.clear(); }
        for(int k=0;k<2;k++) { const auto &p=a->ruimte.things[size_t(k)],&q=b->ruimte.things[size_t(k)]; worst=std::max(worst,std::hypot(p.x-q.x,p.y-q.y)); } std::printf("%d notes in a minute; the balls are %.1f m apart in the two games\n",sent,worst); Must(sent>0 && sent<600 && worst<9.,"they do not see the same");
        Ruimte::Note mad{Ruimte::Speed,3,NAN,1e30,0.,0.}; b->ruimte.Hear(mad); mad={Ruimte::Place,99999,1.,1.,1.,1.}; b->ruimte.Hear(mad); mad={Ruimte::Lamps,-7,0.,0.,0.,0.}; b->ruimte.Hear(mad); Must(b->ruimte.colour==0,"wild numbers");
    }
    if(Want("hond")) {
        // His dog: with him in the station wherever he swims, never in a wall and never lost; on the moon beside him; and home with him.
        auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot); g->pet.on=true; g->pet.Whistle(*g); for(int i=0;i<60;i++) g->Step({},Dt);
        g->space.trip=Spaceport::Floating; g->space.suit=true; g->space.stage=Spaceport::Waiting; g->space.clock=60.; g->fleet[Foot]={Sx,Sy,Sz-5.4,0.}; g->ruimte.Arrive(*g); g->Step({},Dt);
        const Pet& d=g->pet; Must(d.aloft==2,"it stayed at home");
        Dice o{77}; Control c; double next=0.,low=9.,mean=0.,far_=0.; int all=0;
        for(int i=0;i<int(900./Dt);i++) {
            if((next-=Dt)<=0.) { next=o.R(.4,3.); c=Control{}; c.go=o.R(0.,1.)>.25; c.boost=o.R(0.,1.)>.6; c.viewYaw=o.R(-3.14,3.14); c.viewPitch=o.R(-1.,1.); }
            g->Step(c,Dt); const Pose& p=g->fleet[Foot]; const double h=Ruimte::Hull(d.x-Sx,d.y-Sy,d.z+.35-Sz),q=std::hypot(std::hypot(d.x-p.x,d.y-p.y),d.z-p.z); low=std::min(low,h); mean+=q; far_=std::max(far_,q); ++all; Must(std::isfinite(q) && h>.2,"the dog is in a wall"); if(poor) break;
        }
        std::printf("the dog in the station: %.1f m from him on average, %.1f at most, closest to a wall %.2f m, %d barks\n",mean/std::max(1,all),far_,low,d.barks); Must(mean/std::max(1,all)<5. && far_<45.,"it does not stay with him");
        g->ruimte.walks=true; g->fleet[Foot]={Ruimte::MoonX,Ruimte::MoonY,Ruimte::Moon(Ruimte::MoonX,Ruimte::MoonY),0.}; g->space.vx=g->space.vy=g->space.vz=0.; double under=0.,leap=0.; mean=far_=0.; all=0; next=0.;
        for(int i=0;i<int(600./Dt);i++) {
            if((next-=Dt)<=0.) { next=o.R(.6,5.); c=Control{}; c.go=o.R(0.,1.)>.25; c.boost=o.R(0.,1.)>.5; c.viewYaw=o.R(-3.14,3.14); } c.jump=o.R(0.,1.)>.985;
            g->Step(c,Dt); const Pose& p=g->fleet[Foot]; const double q=std::hypot(d.x-p.x,d.y-p.y),up=d.z-Ruimte::Moon(d.x,d.y); under=std::min(under,up); leap=std::max(leap,up); mean+=q; far_=std::max(far_,q); ++all;
        }
        std::printf("on the moon: %.1f m from him on average, %.1f at most, %.3f under the ground, leaps of %.1f m\n",mean/all,far_,under,leap); Must(d.aloft==3 && mean/all<7. && far_<46. && under>-.05 && leap>1. && leap<9.,"the dog on the moon");
        g->ruimte.walks=false; g->space.Return(*g); for(int i=0;i<int(70./Dt) && g->space.trip!=Spaceport::Grounded;i++) { g->Step({},Dt); if(g->space.trip==Spaceport::Returning) Must(d.aloft==1,"not in the capsule"); }
        for(int i=0;i<90;i++) g->Step({},Dt);
        const Pose& p=g->fleet[Foot];
        std::printf("home: the dog is %.1f m from him\n",std::hypot(d.x-p.x,d.y-p.y)); Must(!d.aloft && std::hypot(d.x-p.x,d.y-p.y)<6. && std::abs(d.z-p.z)<3.,"it did not come home");
    }
    std::printf(poor?"%d THINGS WRONG\n":"ALL GOOD\n",poor); return poor?1:0;
}
