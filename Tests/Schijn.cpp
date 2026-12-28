// The great lamps: he takes one, it points where he looks, every push gives another picture, it goes on burning when he walks away, two pictures find each other,
// whoever stands in the light glitters, two games see the same; and every lamp stands on free, level ground, off the roads, where he can walk round it.
#include "IslandAtlas.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using S=Schijn; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
Control E() { Control c; c.use=true; return c; }
Control Look(double yaw,double pitch) { Control c; c.viewYaw=yaw; c.viewPitch=pitch; return c; }
Control Push(Control c,bool on=true) { c.go=on?1.:0.; return c; }
void Sit_(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
std::unique_ptr<Game> At(int i,double away=1.9,double yaw=0.,bool deck=true)
{
    auto g=std::make_unique<Game>(); if(deck) g->walls.push_back({RigX,RigY,33.,24.,RigDeck,RigDeck-1.,true}); S::Stand(*g); const auto& f=S::Feet[i]; g->SetActiveForTest(Foot); g->fleet[size_t(Foot)]={f.x+away*std::cos(yaw),f.y+away*std::sin(yaw),f.z+S::Step_,0.}; g->airborne=false; g->Step({},Dt); return g;
}
// Where to look so that the picture stands above this place.
Control Above(int i,double x,double y) { const auto& f=S::Feet[i]; return Look(std::atan2(y-f.y,x-f.x),std::atan2(S::Cloud-f.z-S::Axle,std::hypot(x-f.x,y-f.y))-.05); }
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    if(Want("nemen")) for(int i=0;i<S::Lamps;i++) {
        auto g=At(i,1.9,i*1.1); auto& w=g->werf; auto& q=w.schijn; const Pose& he=g->Player(); Must(w.Near(*g)==Werf::Offer::Shine,"he cannot take the lamp"); g->Step(E(),Dt); Must(w.on==Werf::Beam && q.mine==i,"he does not stand behind it");
        Sit_(*g,1.,Look(1.1,.8)); const auto& l=q.lamps[size_t(i)]; Must(std::abs(std::remainder(l.yaw-1.1,6.2832))<.02 && std::abs(l.pitch-.85)<.03,"it does not point where he looks"); Must(q.Paints(i) && l.shown>.9,"no picture"); Must(std::hypot(he.x-q.Stands(i).x,he.y-q.Stands(i).y)<.1,"he is not on the saddle");
        const auto s=q.Sky(i); Must(std::abs(s.z-S::Cloud)<3.,"the picture is not on the clouds");
        // Eight pushes: eight pictures, and then the first again; held down it goes on by itself, not too fast.
        const int first=l.picture; int seen=1<<first; for(int k=0;k<8;k++) { g->Step(Push(Look(1.1,.8)),Dt); g->Step(Look(1.1,.8),Dt); seen|=1<<l.picture; Sit_(*g,.2,Look(1.1,.8)); } Must(seen==255 && l.picture==first,"not eight pictures"); const int was=q.changes; Sit_(*g,3.,Push(Look(1.1,.8))); Must(q.changes-was>=4 && q.changes-was<=7,"held down it does not leaf through them");
        Control back=Look(1.1,.8); const int now=l.picture; back.brake=1.; g->Step(back,Dt); Must(l.picture==(now+7)%8,"backwards does not go back"); Sit_(*g,.3,Look(1.1,.8));
        g->Step(E(),Dt); Must(w.on==Werf::None && q.mine<0,"he cannot leave"); Sit_(*g,.5); if(g->Obstructed(he.x,he.y,he.z,.3) || std::abs(he.z-S::Feet[i].z-S::Step_)>.5) { std::printf("lamp %d: he is at %.2f %.2f %.2f\n",i,he.x-S::Feet[i].x,he.y-S::Feet[i].y,he.z-S::Feet[i].z); Must(false,"he stands badly afterwards"); }
        Sit_(*g,20.); Must(l.lit>.9 && q.Paints(i),"it goes out when he walks away"); Sit_(*g,S::Burns+5.); Must(l.lit<.05,"it burns for ever");
    }
    if(Want("dans")) {
        // Alone: he leaves a whale over the marina, and goes to the airfield to give it a star.
        auto g=At(4); auto& q=g->werf.schijn; const double mx=(S::Feet[4].x+S::Feet[3].x)*.5,my=(S::Feet[4].y+S::Feet[3].y)*.5; g->Step(E(),Dt); Sit_(*g,1.5,Above(4,mx,my)); g->Step(E(),Dt); Sit_(*g,.4); const auto one=q.Sky(4);
        const auto& f=S::Feet[3]; Pose& p=g->fleet[size_t(Foot)]; p.x=f.x+1.9; p.y=f.y; p.z=f.z+S::Step_; g->airborne=false; g->Step({},Dt); g->Step(E(),Dt); Must(q.mine==3,"not at the second lamp"); Sit_(*g,1.,Look(-2.,.6)); Must(q.meets==0,"they dance already"); Sit_(*g,2.5,Above(3,mx,my)); const auto two=q.Sky(3);
        std::printf("marina and airfield: %.0f m between the pictures, %d dances\n",std::hypot(one.x-two.x,one.y-two.y),q.meets); Must(q.meets==1 && q.together>1.,"the two pictures do not find each other"); Sit_(*g,1.,Look(-2.,.6)); Must(q.one<0,"they do not let go"); Sit_(*g,2.5,Above(3,mx,my)); Must(q.meets==2,"no second dance");
        // Which pairs can reach each other.
        for(int i=0;i<S::Lamps;i++) for(int j=i+1;j<S::Lamps;j++) if(std::hypot(S::Feet[i].x-S::Feet[j].x,S::Feet[i].y-S::Feet[j].y)<1490.) std::printf("lamps %d and %d can dance\n",i,j);
    }
    if(Want("licht")) {
        // He walks through a beam that he left burning low over the ground.
        auto g=At(0); auto& q=g->werf.schijn; const auto& f=S::Feet[0]; g->Step(E(),Dt); Sit_(*g,1.,Look(-2.2,-.1)); Must(q.caught==0,"he stands in his own light"); g->Step(E(),Dt); Sit_(*g,.5); Pose& p=g->fleet[size_t(Foot)]; const auto d=q.Way(0); p.x=f.x+d.x*14.; p.y=f.y+d.y*14.; p.z=f.z; g->airborne=false; Sit_(*g,1.); std::printf("in the light: %d, %.1f s\n",q.caught,q.bathes[S::Friends]); Must(q.caught==1 && q.bathes[S::Friends]>.5,"he does not glitter");
        p.x=f.x-d.x*20.; p.y=f.y-d.y*20.; Sit_(*g,.3); Must(q.bathes[S::Friends]<0.,"he still glitters outside it");
    }
    if(Want("samen")) {
        // Two games: they see the same beam and the same picture, cannot both take one lamp, and who comes later finds it burning.
        std::unique_ptr<Game> g[2]; for(int k=0;k<2;k++) { g[k]=At(k); g[k]->werf.outside=true; g[k]->words.on=true; g[k]->words.me=uint8_t(k); g[k]->words.who=3; }
        double clock=100.; struct Mail { double at; Werf::Note n; }; std::vector<Mail> post[2]; double off=0.;
        const auto Both=[&](double s,const Control& c0,const Control& c1,bool measure=false) { for(int i=0;i<std::max(1,int(s/Dt));i++) { clock+=Dt; for(int k=0;k<2;k++) { Game& me=*g[k]; me.werf.clock=clock; me.werf.others.clear(); const Pose& o=g[1-k]->Player(); me.werf.others.push_back({o.x,o.y,o.z});
            for(size_t m=0;m<post[k].size();) if(post[k][m].at<=clock) { me.werf.Hear(post[k][m].n); post[k].erase(post[k].begin()+long(m)); } else ++m;
            me.Step(k?c1:c0,Dt); for(const auto& note:me.werf.told) post[1-k].push_back({clock+.08,note}); me.werf.told.clear(); }
            if(measure) for(int l=0;l<2;l++) { const auto p=g[0]->werf.schijn.Sky(l),q=g[1]->werf.schijn.Sky(l); off=std::max(off,std::hypot(p.x-q.x,p.y-q.y)); } } };
        Both(.2,{},{}); Both(Dt,E(),{}); Both(1.,Look(-.4,.7),{}); auto &q0=g[0]->werf.schijn,&q1=g[1]->werf.schijn; Must(q0.mine==0 && q1.lamps[0].lit>.9 && q1.Paints(0),"the friend does not see it burn"); Both(.1,Push(Look(-.4,.7)),{}); Both(.6,Look(-.4,.7),{}); Must(q1.lamps[0].picture==q0.lamps[0].picture && q0.lamps[0].picture==1,"another picture over there");
        // He cannot take the same one; his own lamp he can.
        { Pose& p=g[1]->fleet[size_t(Foot)]; const Pose was=p; p.x=S::Feet[0].x+1.9; p.y=S::Feet[0].y; Both(.1,Look(-.4,.7),{}); Must(q1.Near(*g[1])!=0,"he can take a lamp with somebody behind it"); p=was; }
        Both(Dt,Look(-.4,.7),E()); Must(q1.mine==1,"he cannot take the other one"); const double mx=S::Feet[0].x+150.,my=S::Feet[0].y; Both(2.5,Above(0,mx,my),Above(1,mx,my)); Must(q0.meets==1 && q1.meets==1,"they do not both see the dance");
        // A slow sweep: how far apart the two see it.
        for(int k=0;k<180;k++) { const double u=k/120.; Both(Dt,Look(-.2-.5*u,.8),Look(-.9+.5*u,.7),k>50); }
        std::printf("sweeping: at most %.0f m apart on the clouds\n",off); Must(off<30.,"their beams are elsewhere");
        Both(Dt,E(),{}); Both(1.,{},{}); Must(q1.lamps[0].lit>.9 && !q1.lamps[0].guest,"it goes out over there, or stays taken"); { Pose& p=g[0]->fleet[size_t(Foot)]; p.x=S::Feet[0].x+30.; } Both(30.,{},{}); Must(std::abs(q1.lamps[0].left-q0.lamps[0].left)<1.,"it does not burn equally long");
        // Somebody new.
        g[1]=At(1,40.); g[1]->werf.outside=true; g[1]->words.on=true; g[1]->words.me=1; g[1]->words.who=3; g[0]->words.who=1; Both(.5,{},{}); g[0]->words.who=3; Both(3.,{},{}); Must(g[1]->werf.schijn.lamps[0].lit>.9 && g[1]->werf.schijn.lamps[0].picture==g[0]->werf.schijn.lamps[0].picture,"who comes later finds it dark");
    }
    if(Want("plek")) {
        auto g=std::make_unique<Game>(); std::ifstream in("Tests/World.txt"); std::string line; int walls=0;
        while(std::getline(in,line)) if(line.size()>2 && line[0]=='W') { std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) b.firm=firm!=0; if(b.low<-98.) b.low=-1e9; b.deck=deck!=0;
            // The world of the last dump has the lamps in it: its own foot and post (the two blocks right on its middle) are no stranger there.
            bool own=false; for(int i=0;i<S::Lamps;i++) own|=std::hypot(b.x-S::Feet[i].x,b.y-S::Feet[i].y)<.05 && b.halfX<2.; if(own) continue;
            g->walls.push_back(b); ++walls; }
        const Atlas map; std::printf("%d walls\n",walls);
        for(int i=0;i<S::Lamps;i++) {
            const auto& f=S::Feet[i]; double low=1e9,high=-1e9; int shut=0; const bool rig=f.z>20.;
            for(int k=0;k<24;k++) for(double r:{0.,1.2,2.4,3.4}) { const double x=f.x+r*std::cos(k*.2618),y=f.y+r*std::sin(k*.2618),z=g->Floor(x,y,f.z+.3); low=std::min(low,z); high=std::max(high,z); shut+=g->Obstructed(x,y,f.z+.05,.3); }
            Pose road; const bool way=!rig && map.OnRoad(f.x,f.y,9.,road); double near=1e9; const char* what="-"; const auto Is=[&](double x,double y,double z,const char* w) { if(std::abs(z-f.z)<8. && std::hypot(x-f.x,y-f.y)<near) { near=std::hypot(x-f.x,y-f.y); what=w; } };
            for(int t=0;t<TripCount;t++) Is(Trip(t).start.x,Trip(t).start.y,Trip(t).start.z,"trip");
            for(const auto& s:g->spots) Is(s.x,s.y,s.z,s.id);
            for(size_t v=1;v<g->fleet.size();v++) Is(g->fleet[v].x,g->fleet[v].y,g->fleet[v].z,"ride");
            std::printf("lamp %d (%.1f,%.1f,%.1f): ground %.2f to %.2f, land %.2f, %d places shut%s, nearest %s at %.1f m\n",i,f.x,f.y,f.z,low,high,Terrain(f.x,f.y),shut,way?", ON A ROAD":"",what,near);
            Must(std::abs(low-f.z)<.12 && std::abs(high-f.z)<.12,"not level"); Must(shut==0,"something stands there"); Must(!way,"on a road"); Must(near>5.,"too close to something he uses");
        }
    }
    if(wrong) std::printf("%d THINGS WRONG\n",wrong); else std::printf("ALL GOOD\n"); return wrong?1:0;
}
