// Letting go (Game::LetGo): whoever is suddenly somewhere else is no longer held by the stage, chair, table or toy where he played. And the other way round:
// nothing of the game itself that moves him fast (slide, zip line, lift, cannon, wind hall, sledge, the hand of a giant, her own voyage) may ever be taken for that.
// Every ride is done twice with the same keys: as it is, and with the check in Game::Step blinded. Both have to be the same to the last digit.
#include "IslandSim.h"
#include "IslandInside.h"
#include "IslandShip.inl"
#include "IslandHouse.inl"
#include "IslandDorp.h"
#if __has_include("IslandTochtKern.h")
#include "IslandTochtKern.h"
#define TOCHT 1
#endif
#if __has_include("IslandKleinIn.h")
#include "IslandKleinIn.h"
#define KLEIN 1
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>
using namespace island;
namespace
{
int bad=0; constexpr double Dt=1./60.,Pi=3.14159265358979;
void Must(bool good,const std::string& what) { if(!good) { ++bad; std::printf("  WRONG %s\n",what.c_str()); } }
using P=std::unique_ptr<Game>;
bool Held(const Game& g) { return g.Playing() || g.throne>0.; }
bool Cut(const Game& g) { return g.active==Foot && Held(g) && std::hypot(g.fleet[Foot].x-g.feetX,g.fleet[Foot].y-g.feetY)>9.; }
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p=Pose{}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=g.swim=false; g.hoist=0.; g.riding=-1; }
void Laat(Game& g,double s,const Control& c={}) { for(double t=0.;t<s;t+=Dt) g.Step(c,Dt); }
void Press(Game& g) { Control c; c.use=true; g.Step(c,Dt); g.Step({},Dt); }
P Home(bool ship) { auto g=std::make_unique<Game>(); g->Furnish(ship?ShipInside:HouseInside); g->SetActiveForTest(Foot); return g; }

// make: puts him ready. keys: what he presses at time t. rides: is it still busy with him? It must have been, once.
void Twice(const std::string& name,const std::function<P()>& make,const std::function<Control(Game&,double)>& keys,const std::function<bool(const Game&)>& rides,double most,bool stop=true)
{
    std::vector<Pose> path[2]; double fast=0.; int cuts=0; bool was=false; double took=0.;
    for(int blind=0;blind<2;blind++) {
        auto g=make(); double after=0.; bool on=false;
        for(double t=0.;t<most;t+=Dt) {
            const Pose old=g->fleet[size_t(Foot)]; if(blind) { g->feetX=old.x; g->feetY=old.y; }
            const Control c=keys(*g,t); if(!blind) cuts+=Cut(*g); g->Step(c,Dt); const Pose& p=g->fleet[size_t(Foot)]; path[blind].push_back(p);
            if(rides(*g)) { on=true; after=0.; if(!blind) { was=true; took=t; fast=std::max(fast,std::hypot(p.x-old.x,p.y-old.y)); } } else if(on && stop && (after+=Dt)>3.) break;
        }
    }
    size_t same=0; while(same<path[0].size() && same<path[1].size()) { const Pose &a=path[0][same],&b=path[1][same]; if(a.x!=b.x || a.y!=b.y || a.z!=b.z || a.yaw!=b.yaw) break; ++same; }
    const bool equal=same==path[0].size() && same==path[1].size();
    std::printf("%-34s busy until %5.1f s, at most %.2f m a step, let go %d times, %s\n",name.c_str(),took,fast,cuts,equal?"same path":("OTHER PATH after "+std::to_string(double(same)*Dt)+" s").c_str());
    Must(was,name+": he never got into it"); Must(!cuts,name+": broken off by LetGo"); Must(equal,name+": the check changes something");
}
Control Wild(double t,unsigned salt) { const auto D=[&](int k) { unsigned h=(unsigned(t/.7)*2654435761u)^(salt*40503u+unsigned(k)*7919u); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; return (h%1000)/999.; }; Control c; c.go=D(1)<.5?1.:0.; c.brake=c.go<.5 && D(2)<.4?1.:0.; c.steer=D(3)<.33?-1.:D(3)<.66?0.:1.; c.jump=D(4)<.3 && std::fmod(t,.7)<.05; return c; }

struct Where { std::string id; bool ship; Pose at; Spot3 spot; };
// Every place that holds him: how he sits or stands there.
std::vector<Where> Places()
{
    std::vector<Where> all;
    for(bool ship:{true,false}) {
        auto g=Home(ship); const auto spots=g->spots;
        for(const Spot3& n:spots) { if(!std::strcmp(n.id,"entree")) continue; Put(*g,n.x,n.y,n.z,n.yaw); Laat(*g,.33); const Pose& me=g->fleet[size_t(Foot)]; if(std::hypot(me.x-n.x,me.y-n.y)>1.2) continue; Press(*g); Laat(*g,1.6); if(Held(*g)) all.push_back({n.id,ship,me,n}); g->Teleport(ship?HomeX-40.:LinerX+42.,ship?HomeY-2.:LinerY-30.,0.); Laat(*g,.1); }
    }
    return all;
}
}
int main(int n,char** a)
{
    const auto on=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    std::setvbuf(stdout,nullptr,_IOLBF,0); int part=0,parts=1; for(int i=1;i<n;i++) std::sscanf(a[i],"%d/%d",&part,&parts);      // "vriend 0/4": the first quarter of the places
    const Control none;
    if(on("glijden")) for(const Inside* in:{&HouseInside,&ShipInside}) for(int k=0;k<in->glideCount;k++) {
        const Glide& G=in->glides[k]; const Waypoint s=G.line[0];
        Twice(G.id,[&] { auto g=Home(in==&ShipInside); Put(*g,in->x+s.x,in->y+s.y,in->z+s.z); return g; },[&](Game&,double) { return none; },[](const Game& g) { return g.riding>=0; },45.);
    }
    int nth=0;
    if(on("spelen")) for(const Where& w:Places()) for(unsigned salt=1;salt<3;salt++) if(nth++%parts==part)
        Twice((w.ship?"ship ":"house ")+w.id,[&] { auto g=Home(w.ship); Put(*g,w.spot.x,w.spot.y,w.spot.z,w.spot.yaw); Laat(*g,.33); Press(*g); return g; },[&](Game&,double t) { return Wild(t,salt); },Held,25.,false);
    if(on("varen")) {
        const auto sails=[] { auto g=Home(true); Put(*g,LinerX+20.5,LinerY-19.,9.,Pi); g->Step({},Dt); Press(*g); return g; };
        Twice("she sails, he at the wheel",[&] { auto g=sails(); Laat(*g,20.); Put(*g,LinerX,LinerY-134.7,37.5,-Pi*.5); g->Step({},Dt); Press(*g); return g; },[](Game&,double t) { Control c; c.go=1.; c.steer=std::sin(t*.05); return c; },[](const Game& g) { return g.helming; },240.);
        // All the way home at the wheel: she comes in, and he stands on the bridge that was his the whole time.
        auto g=sails(); Laat(*g,20.); Put(*g,LinerX,LinerY-134.7,37.5,-Pi*.5); g->Step({},Dt); Press(*g); int cuts=0; double t=0.; Must(g->helming,"at the wheel"); for(;t<1500. && g->voyage.Away();t+=Dt) { if(!g->helming && std::fmod(t,2.)<Dt) Press(*g); cuts+=Cut(*g); Control c; c.go=1.; g->Step(c,Dt); }
        const Pose& p=g->fleet[size_t(Foot)]; std::printf("home after %.0f s, let go %d times, he stands at %.1f %.1f %.1f of her\n",t,cuts,p.x-LinerX,p.y-LinerY,p.z); Must(!cuts && !g->voyage.Away() && std::hypot(p.x-LinerX,p.y-LinerY+134.7)<12.,"the end of the voyage");
    }
    if(on("windhal")) {
        using Q=Windhal; const double x=Q::CX,y=Q::CY+Q::R+1.6;
        Twice("wind hall, out of the roof",[&] { auto g=std::make_unique<Game>(); Q::Stand(*g); g->werf.wind.gone=false; Put(*g,x,y,Q::Floor,-Pi*.5); Laat(*g,.3); Press(*g); return g; },[](Game& g,double t) { Control c; c.jump=g.werf.on==Werf::Blown && g.werf.wind.Fires()<0. && int(t*60.)%54<4; return c; },[](const Game& g) { return g.werf.on==Werf::Blown || g.airborne; },200.);
    }
    if(on("slee")) for(int how=0;how<2;how++)
        Twice(how?"sledge, steering":"sledge, straight down",[&] { auto g=std::make_unique<Game>(); dorp::Muren(g->walls); const dorp::V s=dorp::Slee().At(1.5); Put(*g,s.x-1.,s.y-1.,s.z+.6); Laat(*g,.5); Press(*g); return g; },[&](Game&,double t) { Control c; c.go=1.; if(how) { c.steer=std::sin(t*2.1)>0.?1.:-1.; c.jump=int(t*60.)%50==0; } return c; },[](const Game& g) { return g.dorp.on==Dorp::Sledge; },240.);
#ifdef TOCHT
    if(on("kanon")) for(int i=0;i<(tocht::open::Zeekanon?tocht::Kanon::Stuks:1);i++)
        Twice("cannon "+std::to_string(i),[&] { auto g=std::make_unique<Game>(); const auto& k=tocht::Kanon::Van(i); double best=1.e9; Pose at; for(int q=0;q<16;q++) { const double x=k.at.x+std::cos(q*.3927)*2.5,y=k.at.y+std::sin(q*.3927)*2.5,z=g->Floor(x,y,k.at.z+.5); if(std::abs(z-k.at.z)<best && !g->Obstructed(x,y,z,.4)) { best=std::abs(z-k.at.z); at.x=x; at.y=y; at.z=z; } } Put(*g,at.x,at.y,at.z+.1); Laat(*g,.5); Press(*g); return g; },[&](Game&,double) { return none; },[](const Game& g) { return g.tocht.Busy() || g.airborne; },90.);
#endif
    if(on("vriend")) {
        // To a friend, as AIslandPilot::SamenGo does it: beside him, on his floor. The friend is on a stage, in a chair, in bed, on a blow-up animal; he himself is free, or plays somewhere else.
        const auto all=Places(); std::printf("%d places that hold a friend\n",int(all.size())); Must(all.size()>=13,"places");
        for(size_t k=0;k<all.size();k++) for(int from=0;from<2;from++) {
            if(int(k)%parts!=part) continue;
            const Where& w=all[k]; const Pose& H=w.at; auto g=Home(w.ship); const std::string name=(w.ship?"ship ":"house ")+w.id+(from?", from another game":", from the garden");
            if(from) { const Where* o=nullptr; for(size_t q=1;q<all.size() && !o;q++) if(const Where& v=all[(k+q)%all.size()]; v.ship==w.ship && std::hypot(v.at.x-H.x,v.at.y-H.y)>12.) o=&v; if(!o) continue; Put(*g,o->spot.x,o->spot.y,o->spot.z,o->spot.yaw); Laat(*g,.33); Press(*g); Laat(*g,1.6); Must(Held(*g),name+": plays at "+o->id); }
            else { Put(*g,HomeX-40.,HomeY-2.,HomeZ); Laat(*g,.3); }
            const double Off=2.2; g->Teleport(H.x-std::sin(H.yaw)*Off,H.y+std::cos(H.yaw)*Off,H.yaw); bool beside=false;
            for(double side:{1.,-1.}) { Pose& me=g->fleet[size_t(Foot)]; const double x=H.x-std::sin(H.yaw)*Off*side,y=H.y+std::cos(H.yaw)*Off*side,z=g->Floor(x,y,H.z+.8); if(std::abs(z-H.z)>1.5 || g->Obstructed(x,y,z,.4)) continue; me.x=x; me.y=y; me.z=z; me.yaw=H.yaw; beside=true; break; }
            Laat(*g,2.); const Pose p=g->fleet[size_t(Foot)]; const double far=std::hypot(p.x-H.x,p.y-H.y); Must(!Held(*g),name+": still held"); Must(far<8.,name+": pulled away");
            double best=0.; for(int q=0;q<8;q++) { g->fleet[size_t(Foot)]=p; g->airborne=false; Control c; c.go=1.; c.viewYaw=q*Pi/4.; g->fleet[size_t(Foot)].yaw=c.viewYaw; Laat(*g,1.2,c); best=std::max(best,std::hypot(g->fleet[size_t(Foot)].x-p.x,g->fleet[size_t(Foot)].y-p.y)); }
            if(!beside || best<1.5 || std::abs(p.z-H.z)>3.) std::printf("  note %-44s beside him %d, %.1f m away, %.1f m lower, can walk %.1f m\n",name.c_str(),int(beside),far,H.z-p.z,best);
            // And there he can begin at once: the check does not throw him out of what he starts after a jump.
            Put(*g,w.spot.x,w.spot.y,w.spot.z,w.spot.yaw); Laat(*g,.33); Press(*g); Laat(*g,1.6); Must(Held(*g),name+": joins in and stays in it");
        }
    }
#ifdef KLEIN
    if(on("reus")) {
        // The hand of a giant: his father, twelve times as tall, takes him off the blow-up animal in the pool, walks about with him and puts him down.
        struct Post { double at; int from; Words::Word w; bool show; Topic t; }; std::vector<Post> post; double clock=0.;
        auto A=Home(false),B=Home(false); Game* g[2]={A.get(),B.get()}; Control c[2]; int cuts[2]={0,0};
        const auto both=[&](double s) { for(double t=0.;t<s;t+=Dt) { clock+=Dt;
            for(int i=0;i<2;i++) { Words& w=g[i]->words; w.on=true; w.me=i; w.who=uint8_t(1u<<(1-i)); w.clock=clock; w.Creeps(Dt); while(!w.out.empty()) { post.push_back({clock,i,w.out.front(),false,Topic::None}); w.out.pop_front(); } for(size_t q=0;q<size_t(Topic::Count);q++) if(w.fresh>>q&1u) { Words::Word x; x.bytes=w.shows[q]; post.push_back({clock,i,x,true,Topic(q)}); } w.fresh=0; }
            for(size_t k=0;k<post.size();) { auto& l=post[k]; if(clock-l.at<.05) { ++k; continue; } Words& w=g[1-l.from]->words; if(l.show) w.Saw(l.t,l.from,l.at,l.w.bytes); else w.Heard(l.w.topic,l.from,l.w.bytes); post.erase(post.begin()+long(k)); }
            for(int i=0;i<2;i++) { cuts[i]+=Cut(*g[i]); g[i]->Step(c[i],Dt); c[i].use=c[i].jump=false; } } };
        const Spot3* duck=nullptr; for(const Spot3& s:B->spots) if(!std::strcmp(s.id,"zwemdier") && !duck) duck=&s;
        for(int plays=0;plays<2;plays++) {
            if(duck && plays) { Put(*B,duck->x,duck->y,duck->z,duck->yaw); both(.33); c[1].use=true; both(1.6); Must(Held(*B),"he sits on the blow-up animal"); } else { Put(*B,HomeX+36.,HomeY+16.,HomeZ-2.); both(.5); }
            const Pose q=B->fleet[size_t(Foot)]; if(!A->klein.on) { Put(*A,HomeX+34.,HomeY+10.,HomeZ-2.); both(1.); A->klein.Drink(*A,klein::Fles::Groot); both(5.); } A->fleet[size_t(Foot)].x=q.x-6.; A->fleet[size_t(Foot)].y=q.y+4.; A->fleet[size_t(Foot)].yaw=std::atan2(-4.,6.); both(1.);
            auto &KA=*A->klein.in,&KB=*B->klein.in; std::printf("giant: can take %d\n",KA.samen.Bij(*A)); c[0].use=true; both(3.); const bool taken=KB.samen.bij==0; const auto h=KA.reus.Hand(*A); const Pose& p=B->fleet[size_t(Foot)]; const double off=std::hypot(p.x-h.x,p.y-h.y,p.z-h.z);
            std::printf("giant: %s: taken %d, %.2f m from the palm, still plays %d, let go %d times\n",plays?"off his animal":"from the grass",int(taken),off,int(Held(*B)),cuts[1]); Must(taken && off<.3,plays?"the giant takes him off his animal":"the giant takes him");
            double most=0.; for(double t=0.;t<20.;t+=Dt) { c[0].go=1.; c[0].viewYaw=t*.2; both(Dt*.9); const Pose& r=A->fleet[size_t(Foot)]; if(KB.samen.bij!=0) break; most=std::max(most,std::hypot(p.x-r.x,p.y-r.y)); } std::printf("giant: walks 20 s, at most %.2f m from his middle, in the hand %d, let go %d times\n",most,int(KB.samen.bij==0),cuts[1]); Must(KB.samen.bij==0 && most<14. && !cuts[1],"he stays in the hand");      // 14 m: as in Klein, the wire is a little late
            c[0]={}; both(1.5); c[0].use=true; both(4.); const Pose d=p; std::printf("giant: put down, hauled %d, plays %d, %.2f m above the floor\n",int(B->Hauled()),int(Held(*B)),p.z-B->Floor(p.x,p.y,p.z+.3)); Must(!B->Hauled(),"put down"); c[1].go=1.; both(1.5); c[1]={}; std::printf("giant: walks off %.1f m\n",std::hypot(p.x-d.x,p.y-d.y)); Must(std::hypot(p.x-d.x,p.y-d.y)<12.,"not pulled back");
        }
    }
#endif
    std::printf(bad?"Los: %d WRONG\n":"Los ok\n",bad); return bad?1:0;
}
