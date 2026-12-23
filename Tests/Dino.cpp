// Dino-eiland: the dinosaurs live, see him and never touch him; everything he can do with them begins, works and ends.
// DINO_MINUTES=60 lets a robot child roam the island for an hour (4 minutes without it).
#include "IslandSim.h"
#include "IslandDino.h"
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
int poor=0;
void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Frame=1./60.;
using dino::Breed;
using Do=Dinos::Do;
const char* DoName(Do d) { static const char* n[]={"Stand","Walk","Eat","Sleep","Look","Roar","Hic","Sit","Catch","Chew","Cheer","Carry","Bow","Lift","Top","Slide","Race","Fly","Perch","Egg","Crack","Follow","Home"}; return n[int(d)]; }

struct Watch {
    std::string who2; double nearest=99.,slid=0.,sunk=0.,jump=0.,wet=0.,deep=0.; int steps=0; double busiest=0.;
    std::array<double,Dinos::Count> x{},y{},z{}; bool has=false; std::array<std::array<dino::V3,4>,Dinos::Count> foot{}; std::array<std::array<bool,4>,Dinos::Count> down{};
    void See(const Game& g)
    {
        const Dinos& d=g.dinos; if(!d.awake) { has=false; return; }
        const Pose& me=g.Player();
        for(int i=0;i<Dinos::Count;i++) {
            const auto& b=d.all[size_t(i)]; const double bx=b.body.Where().x,by=b.body.Where().y; const std::string who=dino::Skeleton(b.breed).name;
            Must(std::isfinite(b.x+b.y+b.z+b.yaw+b.speed),who+" is somewhere"); 
            if(b.what==Do::Egg || bx==0.) { x[size_t(i)]=0.; continue; }
            for(const auto& q:b.body.bones) for(const auto& row:q.r.m) for(double e:row) if(!std::isfinite(e)) { Must(false,who+" has bones"); return; }
            if(b.breed==Breed::Ptero) { double h=-9.; dino::Isle(b.x,b.y,h); if(b.what!=Do::Perch) deep=std::min(deep,b.z-std::max(0.,h)-1.);  }
            else {
                double h=-9.; dino::Isle(b.x,b.y,h); if(i!=d.mount) wet=std::min(wet,h);
                const double move=has && x[size_t(i)]!=0.?std::hypot(bx-x[size_t(i)],by-y[size_t(i)]):0.;
                if(move>.45 && std::hypot(b.x-me.x,b.y-me.y)<60.) jump=std::max(jump,move);
                if(b.breed!=Breed::Baby && i!=d.mount && g.active==Foot && !d.Busy() && !g.airborne) {
                    // His own body against the legs and the belly.
                    const double gap=Gap(b,me.x,me.y); const bool small=b.breed==Breed::Klein; if(b.breed!=Breed::Lang && b.speed>.2 && gap-.3+(small?.2:0.)<nearest) { nearest=gap-.3+(small?.2:0.); who2=who+" "+std::to_string(int(b.what))+" v "+std::to_string(b.speed)+" he "+std::to_string(me.speed); }       // the small ones may brush past him
                }
                for(int f=0;f<b.body.feet;f++) { if(has && move<.4 && foot[size_t(i)][size_t(f)].x!=0. && b.body.planted[f] && down[size_t(i)][size_t(f)] && !(i==d.mount)) slid=std::max(slid,std::hypot(b.body.foot[f].x-foot[size_t(i)][size_t(f)].x,b.body.foot[f].y-foot[size_t(i)][size_t(f)].y)); foot[size_t(i)][size_t(f)]=b.body.foot[f]; down[size_t(i)][size_t(f)]=b.body.planted[f]; }
            }
            x[size_t(i)]=bx; y[size_t(i)]=by; z[size_t(i)]=b.z;
        }
        has=true; ++steps;
    }
    static double Gap(const Dinos::Beast& b,double px,double py)
    {
        static constexpr double K[7][3]={{2.4,-3.2,1.},{2.9,-2.9,.95},{2.9,-3.,.8},{3.4,-6.5,1.8},{.35,-.6,.16},{0,0,0},{.3,-.25,.1}};
        const double* k=K[size_t(b.breed)]; const double c=std::cos(b.yaw),s=std::sin(b.yaw),dx=px-b.x,dy=py-b.y,a=std::clamp(dx*c+dy*s,k[1]*b.scale,k[0]*b.scale);
        // A triceratops and a stegosaurus are as wide as that over the ribs only: the head and the tail are narrower, as what is solid of them is.
        const bool thin=(b.breed==Breed::Tric || b.breed==Breed::Stego) && (a>1.35*b.scale || a<-1.25*b.scale);
        return std::hypot(dx-a*c,dy-a*s)-(thin?.42:k[2])*b.scale;
    }
};
bool loud=false;
void Run(Game& g,Watch& w,const Control& c,double seconds,const char* say=nullptr)
{
    Control k=c; double next=0.;
    for(double t=0.;t<seconds;t+=Frame) {
        const auto t0=std::chrono::steady_clock::now(); g.Step(k,Frame); (void)t0; w.See(g); k.use=k.jump=k.horn=k.whistle=false;
        if(loud && say && t>=next) { next+=.5; const auto& L=g.dinos.all[size_t(Dinos::Lang)]; const auto& R=g.dinos.all[size_t(Dinos::Rex)]; const auto m=L.body.Mouth(); const Pose& p=g.Player(); std::printf("%s %.1f he %.1f %.1f %.1f v%.1f | lang %s m %.1f %.1f %.1f | rex %s %.1f %.1f | on %d offer %d\n",say,t,p.x-dino::X,p.y-dino::Y,p.z,p.speed,DoName(L.what),m.x-dino::X,m.y-dino::Y,m.z,DoName(R.what),R.x-dino::X,R.y-dino::Y,int(g.dinos.on),int(g.dinos.Near(g))); }
    }
}
void At(Game& g,double x,double y,double yaw=0.) { Pose p; p.x=dino::X+x; p.y=dino::Y+y; p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+.5); p.yaw=yaw; g.fleet[Foot]=p; g.SetActiveForTest(Foot); }
// He walks to a place, like a child does: straight at it.
bool Go(Game& g,Watch& w,double x,double y,double near,double most,bool run=false)
{
    for(double t=0.;t<most;t+=Frame) {
        const Pose& p=g.Player(); const double dx=dino::X+x-p.x,dy=dino::Y+y-p.y; if(std::hypot(dx,dy)<near) return true;
        Control c; c.go=run?1.:.8; c.boost=run; c.viewYaw=std::atan2(dy,dx); g.Step(c,Frame); w.See(g);
    }
    return false;
}

void Neck(const Game& world)
{
    Game g=world; Watch w; At(g,-14.,-130.,1.5); Run(g,w,{},3.);
    const auto& b=g.dinos.all[size_t(Dinos::Lang)];
    Must(Go(g,w,b.x-dino::X+3.*std::cos(b.yaw)+3.,b.y-dino::Y+3.*std::sin(b.yaw)-9.,8.,20.),"he walks to the long-neck");
    Run(g,w,{},6.,"bow"); Must(b.what==Do::Bow,"she puts her head down for him");
    const auto m=b.body.Mouth(); Must(m.z<g.Player().z+2.2,"her head is low enough: "+std::to_string(m.z-g.Player().z));
    Go(g,w,m.x-dino::X,m.y-dino::Y,2.6,6.); Run(g,w,{},1.);
    Must(g.dinos.Near(g)==Dinos::Offer::Climb,"E would lift him");
    Control c; c.use=true; Run(g,w,c,5.5,"lift"); Must(g.dinos.on==Dinos::Neck && b.what==Do::Top,"he sits on her head");
    const double high=g.Player().z; Must(high>11.,"high over the trees: "+std::to_string(high));
    c={}; c.steer=1.; Run(g,w,c,1.5); Must(g.dinos.turned>1.,"he can look round"); c={}; Run(g,w,c,2.);
    c.go=1.; double last=high,most=0.; int up=0; 
    for(double t=0.;t<20. && g.dinos.Busy();t+=Frame) { g.Step(c,Frame); w.See(g); if(g.dinos.Busy()) { up+=g.Player().z>last+.05; last=g.Player().z; most=std::max(most,g.dinos.Pace()); } }
    Must(!g.dinos.Busy() && g.dinos.slides==1,"he slides off the tail"); Must(up<3,"and goes down all the way: "+std::to_string(up)); 
    c={}; Run(g,w,c,2.); Must(!g.airborne && g.Player().z<6. && !g.Obstructed(g.Player().x,g.Player().y,g.Player().z+.05,.25),"he stands on his own feet");
    std::printf("the long-neck: head %.1f m up, down her back at %.1f m/s; nearest %.2f\n",high,most,w.nearest);
}
// The picture from up on her head: out of the leaves, and without a jolt.
void Eye(const Game& world)
{
    double nearest=99.,jolt=0.; int leafy=0,all=0;
    for(int i=0;i<5;i++) for(double a:{.4,2.5,4.6}) {
        const dino::Leaves& t=dino::Trees()[size_t(i)]; Game g=world; At(g,-14.,-130.,1.5); g.Step({},Frame);
        auto& b=g.dinos.all[size_t(Dinos::Lang)]; b.x=t.x+10.*std::cos(a); b.y=t.y+10.*std::sin(a); b.yaw=a+Pi+.5; b.z=Terrain(b.x,b.y); b.what=Do::Stand; b.body.Forget(); g.fleet[Foot].x=b.x+7.*std::cos(b.yaw+.6); g.fleet[Foot].y=b.y+7.*std::sin(b.yaw+.6); g.fleet[Foot].z=Terrain(g.Player().x,g.Player().y);
        Control c; for(double w=0.;w<8. && g.dinos.Near(g)!=Dinos::Offer::Climb;w+=Frame) { const auto m=b.body.Mouth(); c.go=std::hypot(m.x-g.Player().x,m.y-g.Player().y)>2.5?.5:0.; c.viewYaw=std::atan2(m.y-g.Player().y,m.x-g.Player().x); g.Step(c,Frame); }
        c={}; c.use=true; g.Step(c,Frame); c={}; if(!g.dinos.Busy()) continue; ++all;
        DinoView v; bool fresh=true; double lx=0.,ly=0.,lz=0.,ux=0.,uy=0.,uz=0.; int n=0;
        for(double w=0.;w<13. && g.dinos.Busy();w+=Frame) { c.use=w>8. && w<8.+Frame*1.5; g.Step(c,Frame); if(!g.dinos.Busy()) break; v.Step(g,g.dinos,0.,0.,Frame,fresh); fresh=false;
            const double sx=v.x-lx,sy=v.y-ly,sz=v.z-lz; if(n>2) jolt=std::max(jolt,std::hypot(sx-ux,sy-uy,sz-uz)); ux=sx; uy=sy; uz=sz; lx=v.x; ly=v.y; lz=v.z; ++n;
            for(const auto& o:dino::Trees()) { const double r=std::hypot(v.x-o.x,v.y-o.y),up=v.z-Terrain(o.x,o.y); if(up>.35*o.high && up<o.high+1.) { nearest=std::min(nearest,r); leafy+=r<3.4; } } }
    }
    std::printf("the picture on her head: %d rides, nearest to a crown %.2f, %d frames in the leaves, jolt %.3f m\n",all,nearest,leafy,jolt);
    Must(all>=8,"he gets up there: "+std::to_string(all)); Must(leafy<40,"the picture is out of the leaves: "+std::to_string(leafy)); Must(jolt<.06,"the picture does not jolt: "+std::to_string(jolt));
}
// What he does with one of them is in the picture, whichever way he was looking: the head of it and himself, and the view comes round calmly.
void Look(const Game& world)
{
    struct Case { const char* name; int who; Do does; bool use; double far; };
    int all=0,bad=0; double most=0.,kick=0.;
    for(const Case& k:{Case{"stroke the T-rex",Dinos::Rex,Do::Sit,true,3.6},Case{"stroke a stegosaurus",Dinos::Stego,Do::Look,true,2.2},Case{"stroke a small one",Dinos::Klein,Do::Look,true,1.1},Case{"the roar",Dinos::Rex,Do::Roar,false,15.},Case{"the melon",Dinos::Rex,Do::Catch,false,9.}}) {
        int out=0; std::string where;
        for(double side:{0.,1.6,3.1}) for(double a=0.;a<6.2;a+=.7854) {
            Game g=world; At(g,-20.,-130.,0.); g.Step({},Frame); auto& b=g.dinos.all[size_t(k.who)]; const double bx=dino::X-14.,by=dino::Y-118.;
            b.x=bx; b.y=by; b.z=Terrain(bx,by); b.yaw=.4; b.what=k.does; b.clock=0.; b.speed=0.; b.wait=9.; b.body.Forget();
            const double from=b.yaw+side,reach=k.far+(side==0.?(k.who==Dinos::Rex?2.:k.who==Dinos::Stego?2.2:0.):0.); Pose& p=g.fleet[Foot]; p.x=bx+reach*std::cos(from); p.y=by+reach*std::sin(from); p.z=Terrain(p.x,p.y); p.yaw=a; p.speed=0.;
            sight::Chase eye; sight::Scene s; s.cut=true; s.aspect=1.7778; eye.yaw=a; sight::Lens l; Control c;
            for(int i=0;i<12;i++) { g.Step(c,Frame); s.snap=i==0; l=eye.Follow(g,s,Frame); s.cut=false; }
            if(k.use) { for(int i=0;i<90 && g.dinos.Near(g)!=Dinos::Offer::Stroke;i++) { c={}; c.go=.4; c.viewYaw=std::atan2(b.y-p.y,b.x-p.x); g.Step(c,Frame); l=eye.Follow(g,s,Frame); } c={}; if(g.dinos.Near(g)!=Dinos::Offer::Stroke) continue; c.use=true; g.Step(c,Frame); c={}; l=eye.Follow(g,s,Frame); g.Step(c,Frame); Must(g.dinos.petting>0.,"he strokes it, also when he was still walking"); }
            ++all; double was=l.yaw,rate=0.;
            const auto shows=[&](double x,double y,double z,double w,double h) { const double dx=x-l.eye.x,dy=y-l.eye.y,dz=z-l.eye.z,cy=std::cos(l.yaw),sy=std::sin(l.yaw),cp=std::cos(l.pitch),sp=std::sin(l.pitch); const double deep=(dx*cy+dy*sy)*cp+dz*sp,right=-dx*sy+dy*cy,up=dz*cp-(dx*cy+dy*sy)*sp,wide=std::tan(l.fov*.5*Pi/180.); return deep>.5 && std::abs(right)<w*wide*deep && std::abs(up)<h*wide/1.7778*deep; };
            for(double t=0.;t<1.9;t+=Frame) { g.Step({},Frame); l=eye.Follow(g,s,Frame); const double now=std::remainder(l.yaw-was,2.*Pi)/Frame; if(t>.05) { most=std::max(most,std::abs(now)); kick=std::max(kick,std::abs(now-rate)/Frame); } rate=now; was=l.yaw; }
            const auto m=b.body.Mouth(); const Pose& q=g.Player(); const bool good=shows(m.x,m.y,m.z,.94,.96) && shows(q.x,q.y,q.z+.9,.9,.9);
            if(loud) { const double hy=std::hypot(m.x-l.eye.x,m.y-l.eye.y); std::printf("  %s %.0f/%.0f head: %.2f rad aside of %.2f, up %.2f from pitch %.2f; %.1f m off, he %.1f\n",k.name,side*57.3,a*57.3,std::remainder(std::atan2(m.y-l.eye.y,m.x-l.eye.x)-l.yaw,2.*Pi),l.fov*Pi/360.,std::atan2(m.z-l.eye.z,hy)-l.pitch,l.pitch,hy,std::hypot(q.x-l.eye.x,q.y-l.eye.y)); }
            if(!good) { ++out; char t[60]; std::snprintf(t,60," %.0f/%.0f",side*57.3,a*57.3); where+=t; }
        }
        bad+=out; std::printf("%s: %d times not in the picture%s\n",k.name,out,where.c_str());
    }
    std::printf("the picture with them: %d cases, turns %.2f rad/s at most, kick %.1f\n",all,most,kick);
    Must(all>80,"he comes beside them: "+std::to_string(all)); Must(bad<=all/20,"they are in the picture: "+std::to_string(bad)+" times not"); Must(most<2.4,"the view comes round calmly: "+std::to_string(most));
}
void King(const Game& world)
{
    Game g=world; Watch w; At(g,238.,-40.,1.6); int roars=0,hics=0,told=0; double roared=-1.,quiet=0.; (void)quiet;
    const auto count=[&] { for(;told<g.dinos.events;told++) { const auto& e=g.dinos.ring[size_t(told&31)]; roars+=e.what==Dinos::Say::Roar; hics+=e.what==Dinos::Say::Hic; if(e.what==Dinos::Say::Roar) roared=0.; } };
    Run(g,w,{},1.); told=g.dinos.events;
    for(double t=0.;t<14.;t+=Frame) { const Pose& p=g.Player(); Control c; const double dx=dino::Melons.X()-p.x,dy=dino::Melons.Y()-2.-p.y; if(std::hypot(dx,dy)>1.5) { c.go=1.; c.viewYaw=std::atan2(dy,dx); } g.Step(c,Frame); w.See(g); count(); if(loud && int(t*60)%30==0) Run(g,w,{},Frame,"king"); }
    Must(roars==1,"the T-rex roars once: "+std::to_string(roars)); Must(hics==3,"and has the hiccups: "+std::to_string(hics));
    for(double t=0.;t<16. && g.dinos.Near(g)!=Dinos::Offer::Melon;t+=Frame) { g.Step({},Frame); w.See(g); }
    for(int n=0;n<3;n++) {
        Must(g.dinos.Near(g)==Dinos::Offer::Melon,"he can throw a melon"); Control c; c.use=true; g.Step(c,Frame);
        double miss=9.; for(double t=0.;t<1.6;t+=Frame) { g.Step({},Frame); w.See(g); if(g.dinos.melon.flies) { const auto m=g.dinos.all[0].body.Mouth(); miss=std::min(miss,std::hypot(m.x-g.dinos.melon.x,m.y-g.dinos.melon.y,m.z-g.dinos.melon.z)); } }
        Must(miss<.9,"it goes into the mouth: "+std::to_string(miss)); Must(g.dinos.fed==n+1,"and is eaten");
        for(double t=0.;t<14. && g.dinos.Near(g)!=Dinos::Offer::Melon;t+=Frame) { g.Step({},Frame); w.See(g); }
    }
    std::printf("the T-rex: %d roar, %d hiccups, %d melons; nearest %.2f\n",roars,hics,g.dinos.fed,w.nearest);
}
void Ride(const Game& world)
{
    Game g=world; Watch w; const auto& b=g.dinos.all[size_t(Dinos::Tric)]; At(g,124.,-100.,1.5); Run(g,w,{},2.);
    for(int n=0;n<8 && g.dinos.Near(g)!=Dinos::Offer::Mount;n++) Go(g,w,b.x-dino::X,b.y-dino::Y,1.2,3.);
    Must(g.dinos.Near(g)==Dinos::Offer::Mount,"he can get on the triceratops");
    Control c; c.use=true; Run(g,w,c,1.,"ride"); Must(g.dinos.on==Dinos::Horns,"he sits on it"); const auto& m=g.dinos.all[size_t(std::max(0,g.dinos.mount))];
    c={}; c.go=1.; Run(g,w,c,3.); Must(m.speed>7.,"it runs: "+std::to_string(m.speed)); c.boost=true; Run(g,w,c,2.); Must(m.speed>9.,"and faster: "+std::to_string(m.speed)); c.boost=false; c.jump=true; Run(g,w,c,.2); Must(m.tired>.3,"it jumps"); c.jump=false; Run(g,w,c,1.5);
    // Round and round and against everything for two minutes: it never sinks, leaves the land or sticks fast.
    unsigned dice=5; double low=9.,off=0.,still=0.,worst=0.; const auto rnd=[&] { dice=dice*1664525u+1013904223u; return (dice>>8)/16777216.; }; double steer=0.,go=1.; double lx=m.x,ly=m.y;
    for(int i=0;i<60*120;i++) { if(i%70==0) { steer=rnd()<.4?0.:rnd()*2.-1.; go=rnd()<.9?1.:0.; } c={}; c.steer=steer; c.go=go; c.brake=still>1.2?1.:0.; if(still>1.2) c.go=0.; c.boost=rnd()<.3; g.Step(c,Frame); w.See(g); low=std::min(low,m.z); still=std::hypot(m.x-lx,m.y-ly)<.3*Frame?still+Frame:0.; worst=std::max(worst,still); lx=m.x; ly=m.y; off=std::max(off,std::hypot(g.fleet[Foot].x-m.x,g.fleet[Foot].y-m.y)); }
    Must(low>-.7,"it does not swim: "+std::to_string(low)); Must(worst<4.,"it does not stick fast: "+std::to_string(worst)); Must(off<2.,"he stays on it: "+std::to_string(off));
    // Off, wherever it is.
    int bad=0; for(int n=0;n<40;n++) { Game h=g; Control k; k.go=1.; k.steer=n%3-1.; Watch v; Run(h,v,k,.3*n+.1); k={}; k.use=true; Run(h,v,k,1.); if(h.dinos.Busy() || h.Player().z<-.3 || h.Obstructed(h.Player().x,h.Player().y,h.Player().z+.05,.22)) ++bad; }
    Must(bad==0,"he gets off everywhere: "+std::to_string(bad)+" times not");
    std::printf("the triceratops: longest still %.1f s, lowest ground %.2f m\n",worst,low);
}
void Eggs(const Game& world)
{
    Game g=world; Watch w; At(g,-130.,52.,2.); Run(g,w,{},1.); Go(g,w,dino::Nest.x+1.6,dino::Nest.y-.4,.5,12.);
    double t=0.; for(;t<30. && g.dinos.hatched==0;t+=Frame) { g.Step({},Frame); w.See(g); } Must(g.dinos.hatched==1 || g.dinos.hatched==2 || g.dinos.hatched==4,"an egg hatches when he waits"); std::printf("the first egg: %.1f s\n",t);
    for(t=0.;t<40. && g.dinos.hatched!=7;t+=Frame) { g.Step({},Frame); w.See(g); } Must(g.dinos.hatched==7,"and so do the others");
    // They follow him to the beach and back.
    double far=0.; const double way[][2]={{-150.,40.},{-170.,20.},{-200.,0.},{-222.,-4.},{-200.,60.},{-170.,60.}}; for(const auto& p:way) { Go(g,w,p[0],p[1],1.5,20.); for(int i=0;i<3;i++) { const auto& b=g.dinos.all[size_t(Dinos::Baby+i)]; far=std::max(far,std::hypot(b.x-g.Player().x,b.y-g.Player().y)); } }
    Must(far<9.,"the little ones keep up: "+std::to_string(far)); Run(g,w,{},4.); far=0.; for(int i=0;i<3;i++) { const auto& b=g.dinos.all[size_t(Dinos::Baby+i)]; far=std::max(far,std::hypot(b.x-g.Player().x,b.y-g.Player().y)); Must(b.what==Do::Follow,"it follows"); } Must(far<4.,"they stand round him: "+std::to_string(far));
    Dinos k; k.Unpack(g.dinos.Pack()); Must(k.hatched==7 && k.fed==g.dinos.fed,"they are kept"); for(const char* bad:{"","x","-3,-9","999999999999,9999999999999",",,","7","3;4"}) { Dinos q; q.Unpack(bad); Must(q.hatched>=0 && q.hatched<8 && q.fed>=0,"a damaged line"); }
}
void Troop(const Game& world)
{
    Game g=world; Watch w; At(g,20.,-170.,1.57); Run(g,w,{},1.); g.Summon(1); const int car=int(g.active); (void)car; Control c; if(g.active==Foot) { Must(false,"no car for him"); return; }
    const auto& t=dino::Track(); size_t at=0; double beside=0.,seen=0.; double near=99.; int races=0;
    for(double s=0.;s<150.;s+=Frame) {
        const Pose& p=g.Player(); while(std::hypot(t[at].x-p.x,t[at].y-p.y)<11.) at=(at+1)%(t.size()-1);
        const double e=std::remainder(std::atan2(t[at].y-p.y,t[at].x-p.x)-p.yaw,6.283185307); c={}; c.steer=std::clamp(e*2.,-1.,1.); c.go=p.speed<(std::abs(e)>.3?7.:12.)?.8:0.; c.brake=p.speed>14.?.5:0.; c.viewYaw=p.yaw;
        g.Step(c,Frame); w.See(g); int n=0; for(int i=0;i<Dinos::Kleins;i++) { const auto& b=g.dinos.all[size_t(Dinos::Klein+i)]; const double d=std::hypot(b.x-p.x,b.y-p.y); n+=b.what==Do::Race && d<16.; const double co=std::cos(p.yaw),si=std::sin(p.yaw),lx=(b.x-p.x)*co+(b.y-p.y)*si,ly=-(b.x-p.x)*si+(b.y-p.y)*co; if(std::abs(b.z-p.z)<1.5) near=std::min(near,std::max(std::abs(lx)-g.Ride().length*.5,std::abs(ly)-g.Ride().width*.5)); } if(n>=3) beside+=Frame; seen+=Frame; races=g.dinos.races;
        if(loud && int(s*60)%120==0) std::printf("car %.0f %.0f v %.1f troop %d near %.2f\n",p.x-dino::X,p.y-dino::Y,p.speed,n,near);
    }
    Must(races>0 && beside>12.,"the small ones run along: "+std::to_string(beside)); Must(near>.05,"and are never under his wheels: "+std::to_string(near));
    std::printf("the troop: beside him %.0f of %.0f s, nearest to the car %.2f m\n",beside,seen,near);
}
// All the way round in the jeep that waits at the gate, on the middle of the track and beside it, both ways: he never comes to a standstill.
void Round(const Game& world)
{
    const auto& t=dino::Track(); const size_t n=t.size()-1; double longest=0.,slowest=0.;
    for(int back=0;back<2;back++) for(double lane:{-1.6,0.,1.6}) {
        Game g=world; Watch w; At(g,20.,-170.,1.57); Run(g,w,{},.5); g.Summon(FindModel("Dinojeep")); if(g.active==Foot) { Must(false,"no jeep for him"); return; }
        const auto spot=[&](size_t i,double& x,double& y) { const Waypoint& a=t[i%n]; const Waypoint& b=t[(i+1)%n]; const double l=std::max(.01,std::hypot(b.x-a.x,b.y-a.y)); x=a.x-(b.y-a.y)/l*lane; y=a.y+(b.x-a.x)/l*lane; };
        Pose& p=g.fleet[g.active]; double x=0.,y=0.; spot(0,x,y); double x1=0.,y1=0.; spot(back?n-2:2,x1,y1); p.x=x; p.y=y; p.z=g.Floor(x,y,5.); p.yaw=std::atan2(y1-y,x1-x); size_t at=1,passed=0; double still=0.,s=0.;
        for(;s<260. && passed<n;s+=Frame) {
            spot(back?n-at%n:at,x,y); while(std::hypot(x-g.Player().x,y-g.Player().y)<10. && passed<n) { ++at; ++passed; spot(back?n-at%n:at,x,y); }
            const Pose& q=g.Player(); const double e=std::remainder(std::atan2(y-q.y,x-q.x)-q.yaw,6.283185307); Control c; c.steer=std::clamp(e*2.,-1.,1.); c.go=q.speed<(std::abs(e)>.3?7.:12.)?.8:0.; c.brake=q.speed>14.?.5:0.; c.viewYaw=q.yaw; g.Step(c,Frame);
            still=s>3. && std::abs(q.speed)<1.?still+Frame:0.; longest=std::max(longest,still); if(loud && int(s*60)%240==0) std::printf("%.0f s at %.1f %.1f v %.1f z %.2f to %.1f %.1f passed %zu\n",s,q.x-dino::X,q.y-dino::Y,q.speed,q.z,x-dino::X,y-dino::Y,passed); if(still>8.) { std::printf("stands at %.1f %.1f, lane %.1f\n",q.x-dino::X,q.y-dino::Y,lane); break; }
        }
        Must(passed>=n,"round the whole island: "+std::to_string(passed)+" of "+std::to_string(n)); slowest=std::max(slowest,s);
    }
    Must(longest<1.5,"nothing stands in the way of the jeep: "+std::to_string(longest)); std::printf("round trip: %.0f s at most, longest standstill %.1f s\n",slowest,longest);
}
// However he comes: by boat to the jetty, swimming to the beach, with the helicopter onto its place, with the plane over the strip.
void Arrive(const Game& world)
{
    const auto model=[](Kind k,const char* id) { if(const int m=FindModel(id);m>=0) return m; for(int m=0;m<ModelCount();m++) if(ModelAt(m).kind==k) return m; return 0; };
    const auto lift=[&](Game& g,int m,double x,double y,double z,double yaw) { At(g,20.,-250.,1.57); g.Summon(m); Pose& p=g.fleet[g.active]; p.x=dino::X+x; p.y=dino::Y+y; p.z=z; p.yaw=yaw; p.speed=0.; };
    for(double side:{-7.,7.}) for(double y:{-330.,-318.,-300.}) {        // beside the jetty: out of the boat, onto the planks or the sand, and on foot to the gate
        Game g=world; lift(g,model(Kind::Boat,"Boat"),20.+side,y,.13,1.57); if(g.active==Foot || g.KindOf(g.active)!=Kind::Boat) { Must(false,"no boat for him"); return; }
        Control c; for(double t=0.;t<1.;t+=Frame) g.Step(c,Frame);
        c.use=true; g.Step(c,Frame);
        for(double t=0.;t<2.;t+=Frame) g.Step({},Frame);
        Must(g.active==Foot && !g.Swimming() && g.Player().z>.3,"from the boat onto the jetty: "+std::to_string(side)+" "+std::to_string(y)+" z "+std::to_string(g.Player().z));
        for(double t=0.;t<60. && g.Player().y<dino::Gate.Y()-6.;t+=Frame) { c={}; c.go=1.; c.viewYaw=std::atan2(dino::Gate.Y()-g.Player().y,dino::Gate.X()-g.Player().x); g.Step(c,Frame); }
        Must(g.Player().y>dino::Gate.Y()-7.,"from the jetty to the gate: "+std::to_string(g.Player().y-dino::Y));
    }
    {   // with full speed at the jetty and at the beach: it stops, and he can get out
        for(double x:{20.,60.,-40.}) {
            Game g=world; lift(g,model(Kind::Boat,"Boat"),x,-420.,.13,1.57); for(double t=0.;t<16.;t+=Frame) { Control c; c.go=1.; c.viewYaw=1.57; g.Step(c,Frame); }
            bool out=false; for(double t=0.;t<6. && !out;t+=Frame) { Control c; c.use=int(t/Frame)%30==0; g.Step(c,Frame); out=g.active==Foot; }
            double t=0.; for(;t<90. && (g.Swimming() || Terrain(g.Player().x,g.Player().y)<1.);t+=Frame) { Control c; c.go=1.; c.viewYaw=1.57; g.Step(c,Frame); }
            Must(out && t<89.,"out of the boat and ashore at "+std::to_string(x)+": z "+std::to_string(g.Player().z));
        }
    }
    double swum=0.; for(double x:{-160.,-60.,60.,150.}) { Game g=world; At(g,x,-330.,1.57); g.fleet[Foot].z=0.; double t=0.; for(;t<150. && !(Terrain(g.Player().x,g.Player().y)>1. && !g.Swimming());t+=Frame) { Control c; c.go=1.; c.viewYaw=1.57; g.Step(c,Frame); } swum=std::max(swum,t); Must(t<149.,"swims ashore at "+std::to_string(x)); }
    {   // the helicopter comes down on its place and he gets out
        Game g=world; int heli=0; for(int m=0;m<ModelCount();m++) if(ModelAt(m).kind==Kind::Heli) { heli=m; break; } lift(g,heli,dino::Pad.x,dino::Pad.y,40.,0.); g.airborne=true; double t=0.; for(;t<40. && g.airborne;t+=Frame) { Control c; c.up=-1.; g.Step(c,Frame); }
        Must(!g.airborne,"the helicopter lands"); Must(std::hypot(g.Player().x-dino::Pad.X(),g.Player().y-dino::Pad.Y())<6.,"on its place"); Control c; c.use=true; g.Step(c,Frame); for(t=0.;t<1.;t+=Frame) g.Step({},Frame); Must(g.active==Foot,"and he gets out");
    }
    {   // the plane takes off from the grass before the strip ends
        Game g=world; int plane=0; for(int m=0;m<ModelCount();m++) if(ModelAt(m).kind==Kind::Plane) { plane=m; break; } lift(g,plane,dino::StripWest.x+10.,dino::StripWest.y,Terrain(dino::StripWest.X()+10.,dino::StripWest.Y()),0.); g.fleet[g.active].z=g.Floor(g.fleet[g.active].x,g.fleet[g.active].y,5.); double t=0.; for(;t<30. && !g.airborne;t+=Frame) { Control c; c.go=1.; c.up=1.; g.Step(c,Frame); }
        Must(g.airborne,"the plane takes off"); Must(g.Player().x<dino::StripEast.X()+10.,"before the end of the strip: "+std::to_string(g.Player().x-dino::X)); std::printf("arrive: %.0f s swimming at most, the plane is off after %.0f m\n",swum,g.Player().x-dino::StripWest.X());
    }
}
void Sky(const Game& world)
{
    Game g=world; Watch w; At(g,-200.,-204.,0.); Run(g,w,{},.5); int plane=-1; for(int m=0;m<ModelCount();m++) if(ModelAt(m).kind==Kind::Plane) { plane=m; break; }
    g.Summon(plane); Pose& p=g.fleet[g.active]; p.x=dino::X-150.; p.y=dino::Y+20.; p.z=95.; p.yaw=.5; p.speed=38.; g.airborne=true; double with=0.,near=99.; int most=0;
    for(double t=0.;t<40.;t+=Frame) { Control c; c.go=.6; c.steer=.33; c.up=p.z<90.?.25:p.z>100.?-.2:0.; g.Step(c,Frame); w.See(g); int n=0; for(int i=0;i<Dinos::Pteros;i++) { const auto& b=g.dinos.all[size_t(Dinos::Ptero+i)]; const double d=std::hypot(b.x-p.x,b.y-p.y,b.z-p.z); n+=d<32.; near=std::min(near,d); } most=std::max(most,n); if(n>=2) with+=Frame; if(loud && int(t*60)%120==0) std::printf("plane %.0f %.0f %.0f v %.1f with %d\n",p.x-dino::X,p.y-dino::Y,p.z,p.speed,n); if(!g.airborne) break; }
    Must(with>10.,"the pterosaurs fly along: "+std::to_string(with)); Must(near>3.,"at a wing's length: "+std::to_string(near)); std::printf("the pterosaurs: %d beside him, %.0f s, nearest %.1f m\n",most,with,near);
}
// He comes from the jetty: the doors open by themselves, and the pterosaurs come to look at him.
void Welcome(const Game& world)
{
    Game g=world; Watch w; At(g,20.,-268.,1.57); g.fleet[Foot].z=g.Floor(g.Player().x,g.Player().y,5.); double open=-1.,seen=-1.,low=99.; int over=0;
    for(double t=0.;t<45.;t+=Frame) { Control c; c.go=g.Player().y<dino::Gate.Y()+18.?1.:0.; c.viewYaw=1.57; g.Step(c,Frame); w.See(g); if(open<0. && g.dinos.gate>=1.) open=t;
        int n=0; for(int i=0;i<Dinos::Pteros;i++) { const auto& b=g.dinos.all[size_t(Dinos::Ptero+i)]; const double d=std::hypot(b.x-dino::Gate.X(),b.y-dino::Gate.Y()); n+=d<42.; if(d<42.) low=std::min(low,b.z-Terrain(b.x,b.y)); } if(n>=3 && seen<0.) seen=t; over=std::max(over,n); }
    Must(open>0. && open<20.,"the gate opens: "+std::to_string(open)); Must(over>=4,"they circle over it: "+std::to_string(over)); Must(low>9.,"clear of the gate: "+std::to_string(low)); Must(g.Player().y>dino::Gate.Y()+8.,"he is inside");
    std::printf("welcome: open after %.1f s, %d over the gate after %.1f s, lowest %.1f m\n",open,over,seen,low);
}
// Up the pier, down it, and out from under it whichever way he goes.
void Pier(const Game& world)
{
    for(int back=0;back<2;back++) { Game g=world; At(g,20.,back?-240.:-330.,back?-1.57:1.57); g.fleet[Foot].z=g.Floor(g.Player().x,g.Player().y,5.); for(double t=0.;t<40.;t+=Frame) { Control c; c.go=1.; c.viewYaw=back?-1.57:1.57; g.Step(c,Frame); } const double y=g.Player().y-dino::Y; Must(back?y<-335.:y>-200.,"over the pier: "+std::to_string(y)); }
    for(double a=0.;a<6.28;a+=.785) { Game g=world; At(g,20.,-260.,a); double far=0.; for(double t=0.;t<12.;t+=Frame) { Control c; c.go=1.; c.viewYaw=a; g.Step(c,Frame); far=std::max(far,std::hypot(g.Player().x-dino::X-20.,g.Player().y-dino::Y+260.)); if(loud && int(t*60)%30==0) std::printf("pier %.2f %4.1f s: %.2f %.2f %.2f v %.2f swim %d\n",a,t,g.Player().x-dino::X,g.Player().y-dino::Y,g.Player().z,g.Player().speed,int(g.swim)); } Must(far>20.,"out from under the pier: "+std::to_string(far)); }
}
// Over the stepping stones with dry feet, walking and running, also when he does not start quite in the middle; and never held beside them whichever way he goes.
void Steps(const Game& world)
{
    using dino::StepStone; using dino::StepCount; const dino::At one=StepStone(0),last=StepStone(StepCount-1); const double way=std::atan2(last.y-one.y,last.x-one.x),ex=std::cos(way),ey=std::sin(way),far=std::hypot(last.x-one.x,last.y-one.y);
    double low=9.; for(int back=0;back<2;back++) for(int fast=0;fast<2;fast++) for(double off:{-.6,0.,.6}) {
        Game g=world; const double yaw=back?way+3.14159265:way,d0=back?far+4.:-4.; At(g,one.x+ex*d0-ey*off,one.y+ey*d0+ex*off,yaw); double t=0.,d=d0;
        for(;t<14. && (back?d>-3.:d<far+3.);t+=Frame) { Control c; c.go=1.; c.boost=fast; c.viewYaw=yaw; g.Step(c,Frame); d=(g.Player().x-one.X())*ex+(g.Player().y-one.Y())*ey; if(d>.2 && d<far-.2) low=std::min(low,g.Player().z); }
        Must(t<13.9,"over the stepping stones: "+std::to_string(d));
    }
    Must(low>.1,"with dry feet: "+std::to_string(low));
    double slow=0.; for(int side=-1;side<2;side+=2) for(int i=0;i<StepCount;i++) for(double a=0.;a<6.28;a+=.785) {
        Game g=world; const dino::At s=StepStone(i); At(g,s.x-ey*side*2.1,s.y+ex*side*2.1,a); double t=0.; const Pose from=g.Player(); for(;t<30. && Terrain(g.Player().x,g.Player().y)<.2 && std::hypot(g.Player().x-from.x,g.Player().y-from.y)<6.;t+=Frame) { Control c; c.go=1.; c.viewYaw=a; g.Step(c,Frame); } if(t>8.) std::printf("held beside stone %d side %d way %.2f: now %.2f %.2f %.2f swim %d\n",i,side,a,g.Player().x-dino::X,g.Player().y-dino::Y,g.Player().z,int(g.Swimming())); slow=std::max(slow,t);
    }
    Must(slow<29.,"away from beside the stones: "+std::to_string(slow)); std::printf("steps: lowest foot %.2f m, away from beside them in %.1f s at most\n",low,slow);
}
void Night(const Game& world)
{
    Game g=world; Watch w; At(g,20.,-250.,1.57); g.weather.Set(Climate::Sunny,23.); Run(g,w,{},75.); int asleep=0,all=0; for(int i=0;i<Dinos::Baby;i++) { const auto& b=g.dinos.all[size_t(i)]; ++all; asleep+=b.what==Do::Sleep || b.what==Do::Perch; } Must(asleep>=all-2,"at night they sleep: "+std::to_string(asleep)+" of "+std::to_string(all)); std::printf("night: %d of %d sleep:",asleep,all); for(int i=0;i<Dinos::Baby;i++) std::printf(" %s",DoName(g.dinos.all[size_t(i)].what)); std::puts("");
}
// He roams about and presses whatever there is to press.
void Roams(const Game& world,double minutes)
{
    Game g=world; Watch w; At(g,20.,-180.,1.57); g.pet.on=g.pet.met=true; g.pet.Place(g,g.Player().x+1.,g.Player().y,g.Player().z,0.); unsigned dice=11; const auto rnd=[&] { dice=dice*1664525u+1013904223u; return (dice>>8)/16777216.; };
    double yaw=1.5,go=1.,stuck=0.,worst=0.,lx=0.,ly=0.; bool boost=false; std::map<int,int> did; int hidden=0; (void)hidden;
    double lastNear=99.; for(double t=0.;t<minutes*60.;t+=Frame) {
        if(w.nearest<lastNear-.05 && w.nearest<.1 && loud) { std::printf("near %.2f at %.1f:",w.nearest,t); for(const auto& b:g.dinos.all) if(Watch::Gap(b,g.Player().x,g.Player().y)<.6) std::printf(" %s %s v %.1f",dino::Skeleton(b.breed).name,DoName(b.what),b.speed); std::puts(""); } lastNear=w.nearest;
        const Pose& p=g.Player(); const bool second=int(t/Frame)%60==0; Control c;
        if(int(t/Frame)%150==0) { const dino::At aims[]={dino::Valley,dino::Horns,dino::RexField,dino::Melons,dino::Nest,dino::Plates,dino::Troop,dino::Pool,dino::Swamp,dino::Gate}; const auto& a=aims[size_t(rnd()*9.99)]; yaw=std::atan2(a.Y()-p.y,a.X()-p.x)+(rnd()-.5); if(rnd()<.6) { double near=70.; for(const auto& b:g.dinos.all) if(const double d=std::hypot(b.x-p.x,b.y-p.y);d<near && b.breed!=Breed::Ptero) { near=d; yaw=std::atan2(b.y-p.y,b.x-p.x)+.4*(rnd()-.5); } } go=rnd()<.75?1.:0.; boost=rnd()<.5; if(rnd()<.10 && !g.dinos.Busy()) At(g,a.x+6.,a.y-6.,yaw); }
        c.go=go; c.viewYaw=yaw; c.boost=boost; c.steer=g.dinos.Busy()?std::sin(t*.7):0.; if(second) { const int o=int(g.dinos.Near(g)); if(o && rnd()<.45) { ++did[o]; c.use=true; } if(rnd()<.05) c.whistle=true; if(rnd()<.1) c.jump=true; }
        g.Step(c,Frame); w.See(g);
        const double moved=std::hypot(g.Player().x-lx,g.Player().y-ly); lx=g.Player().x; ly=g.Player().y; if(!g.dinos.Busy() && go>.5 && moved<.004) { stuck+=Frame; if(stuck>.8) yaw+=1.1*Frame*4.; } else stuck=0.; worst=std::max(worst,stuck);
        Must(g.Player().z>-6.,"he is on the island");
    }
    Must(worst<6.,"he can always walk away: "+std::to_string(worst)); Must(w.nearest>-.34,"nobody walks into him: "+std::to_string(w.nearest)+" "+w.who2); Must(w.jump<.8,"nobody jumps before his eyes: "+std::to_string(w.jump)); Must(w.wet>-.6,"nobody walks into the sea: "+std::to_string(w.wet)); Must(w.deep>-2.,"no pterosaur in the rock: "+std::to_string(w.deep)); Must(w.slid<.02,"no planted foot slides: "+std::to_string(w.slid));
    std::printf("%.0f minutes on the island:",minutes); for(const auto& [k,n]:did) std::printf(" offer %d %dx",k,n); std::printf("; nearest %.2f, longest stuck %.1f s, wettest %.2f, slid %.3f, jump %.2f\n",w.nearest,worst,w.wet,w.slid,w.jump);
}
void Cost(const Game& world)
{
    Game g=world; At(g,60.,-60.,0.); for(int i=0;i<120;i++) g.Step({},Frame);
    const auto time=[&](int n) { const auto a=std::chrono::steady_clock::now(); for(int i=0;i<n;i++) g.Step({},Frame); return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count()/n; };
    const double with=time(600); Game h=world; Pose p; p.x=-300.; p.y=-30.; p.z=h.Floor(p.x,p.y,5.); h.fleet[Foot]=p; h.SetActiveForTest(Foot); for(int i=0;i<60;i++) h.Step({},Frame); Must(!h.dinos.awake,"on the big island they cost nothing");
    double own=0.; { const auto a=std::chrono::steady_clock::now(); for(int i=0;i<600;i++) { for(int k=0;k<2;k++) g.dinos.Step(g,{},Frame*.5); g.dinos.Show(g,Frame); } own=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count()/600.; }
    Must(own<1.2,"they think quickly: "+std::to_string(own)); std::printf("cost: %.3f ms a picture on the island, the dinosaurs %.3f of it\n",with,own);
}
}
int main(int n,char** v)
{
    loud=std::getenv("LOUD"); const std::string only=n>1?v[1]:""; const std::unique_ptr<Game> world=Build();
    const auto run=[&](const char* name,void (*f)(const Game&)) { if(only.empty() || only==name) f(*world); };
    run("neck",Neck); run("pier",Pier); run("steps",Steps); run("eye",Eye); run("look",Look); run("king",King); run("ride",Ride); run("eggs",Eggs); run("troop",Troop); run("round",Round); run("arrive",Arrive); run("sky",Sky); run("welcome",Welcome); run("night",Night); run("cost",Cost);
    if(only.empty() || only=="roams") { const char* m=std::getenv("DINO_MINUTES"); Roams(*world,m?std::atof(m):4.); }
    if(poor) { std::printf("DINO: %d WRONG\n",poor); return 1; }
    std::puts("DINO PASS"); return 0;
}
