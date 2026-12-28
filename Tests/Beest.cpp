// Dinosaurs and herds for two (IslandSamenBeest.h): two whole games, a line between them that is late and loses things. Is the T-rex on the left
// the T-rex on the right, does the triceratops carry him there too, do they both get their little one, does nothing jump, and does
// everything go on by itself when the other one is gone.
#include "IslandSim.h"
#include "IslandSamenBeest.h"
#include "Meadows.h"
#include <cmath>
#include <cstdio>
#include <deque>
#include <memory>
#include <random>
#include <string>
#include <vector>
#define main ChildMain
#include "Child.cpp"
#undef main

namespace
{
int bad1=0;
void Must(bool good,const std::string& what) { if(!good) { ++bad1; std::printf("FAILED: %s\n",what.c_str()); } }
constexpr double Frame=1./60.;
using Do=Dinos::Do; using Say=Dinos::Say;
struct One { Game g; Beesten s; int me=0; Control c; bool tells=true,stands=false; int heard=0,roars=0,snaps=0; double jump=0.; std::array<dino::V3,Dinos::Count> was{}; std::array<bool,Dinos::Count> had{}; std::vector<dino::V3> cows; double cowJump=0.; std::deque<Pose> past;      // where he was: a friend is always seen a moment later
    explicit One(const Game& w,int n) : g(w),me(n) {} };
struct Letter { double due; int to; bool shown; Topic t; double at; std::string bytes; };
struct Two
{
    One a,b; double now=50.,delay=.03,jitter=.02,loss=.02; std::vector<Letter> line; std::mt19937 dice{7}; size_t most=0; double sent=0.;
    explicit Two(const Game& w) : a(w,0),b(w,1) { b.g.time+=77.; }
    double Part() { return std::uniform_real_distribution<double>(0.,1.)(dice); }
    void Step()
    {
        now+=Frame;
        for(size_t i=0;i<line.size();) if(line[i].due<=now) { Letter l=std::move(line[i]); line.erase(line.begin()+long(i)); Words& w=(l.to?b:a).g.words; if(l.shown) w.Saw(l.t,1-l.to,l.at,l.bytes); else w.Heard(l.t,1-l.to,l.bytes); } else ++i;
        for(One* s:{&a,&b}) {
            One& o=s==&a?b:a; Words& w=s->g.words; w.on=true; w.me=s->me; w.who=uint8_t(1u<<o.me); w.clock=now; w.Creeps(Frame);
            o.past.push_front(o.g.Player()); if(o.past.size()>40) { o.past.pop_back(); } const Pose p=o.past[std::min(o.past.size()-1,size_t(s->g.words.Behind(o.me)/Frame+.5))]; const Pose& p0=s->g.Player(); auto& f=s->g.company.all[size_t(o.me)]; { const auto old=f; f={}; f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; if(old.here && std::hypot(p.x-old.x,p.y-old.y,p.z-old.z)<2.) { f.vx=(p.x-old.x)/Frame; f.vy=(p.y-old.y)/Frame; f.vz=(p.z-old.z)/Frame; } const Pet& dog=o.g.pet; f.dog=dog.on && dog.where==Pet::Where::Walking && std::abs(dog.speed)<1.; f.dogX=dog.x; f.dogY=dog.y; f.dogZ=dog.z; }
            if(s->g.company.strokes) { s->g.company.strokes=false; o.g.pet.Loved(s->me,p0.x,p0.y,p0.z); }
            s->s.Step(s->g,Frame,s->stands); if(!s->stands) s->g.Step(s->c,Frame);
            s->c.use=s->c.jump=s->c.horn=false;
            for(Topic t:{Topic::Dino,Topic::Kudde}) if(w.fresh>>int(t)&1u) { const auto& m=w.shows[size_t(t)]; most=std::max(most,m.size()); sent+=double(m.size()); if(s->tells && Part()>=loss) line.push_back({now+delay+jitter*Part(),o.me,true,t,now,m}); }
            w.fresh=0;
            for(auto& m:w.out) { sent+=double(m.bytes.size()); if(s->tells) line.push_back({now+delay+.2*(Part()<loss),o.me,false,m.topic,now,m.bytes}); } w.out.clear();      // what is told arrives, now and then later
            Look(*s);
        }
    }
    void Run(double seconds) { for(double t=0.;t<seconds;t+=Frame) Step(); }
    void Look(One& s)
    {
        const Dinos& d=s.g.dinos; if(s.heard>d.events || d.events-s.heard>32) s.heard=d.events;
        for(;s.heard<d.events;++s.heard) { const auto& e=d.ring[size_t(s.heard&31)]; s.roars+=e.what==Say::Roar; s.snaps+=e.what==Say::Snap; }
        const Pose& me=s.g.Player();
        for(int i=0;i<Dinos::Count;i++) {
            const auto& x=d.all[size_t(i)]; const bool here=d.awake && x.what!=Do::Egg; const dino::V3 p{x.x,x.y,x.z};
            if(here && s.had[size_t(i)] && std::hypot(p.x-me.x,p.y-me.y)<140.) { const auto& q=s.was[size_t(i)]; s.jump=std::max(s.jump,std::hypot(p.x-q.x,p.y-q.y)-(std::abs(x.speed)+3.)*Frame); }
            s.was[size_t(i)]=p; s.had[size_t(i)]=here;
        }
        s.cows.resize(s.g.herds.all.size());
        for(size_t i=0;i<s.cows.size();i++) { const auto& x=s.g.herds.all[i]; auto& q=s.cows[i]; if(q.x!=0. && std::hypot(x.x-me.x,x.y-me.y)<120.) s.cowJump=std::max(s.cowJump,std::hypot(x.x-q.x,x.y-q.y)-(std::abs(x.speed)+2.)*Frame); q={x.x,x.y,x.z}; }
    }
    // How far apart the same dinosaur is in the two games, of those that are near one of them, more than it goes while the news is on its way
    // (a pterodactyl does thirty metres a second); the little ones apart.
    double Apart(double reach,int* what=nullptr)
    {
        double far=0.; int other=0; for(int i=0;i<Dinos::Baby;i++) { const auto &x=a.g.dinos.all[size_t(i)],&y=b.g.dinos.all[size_t(i)]; const Pose& p=a.g.Player(); if(std::hypot(x.x-p.x,x.y-p.y)>reach) continue; far=std::max(far,std::hypot(x.x-y.x,x.y-y.y)-std::max(std::abs(x.speed),std::abs(y.speed))*(delay+jitter+.22)); other+=x.what!=y.what; }
        if(what) { *what=other; } return far;
    }
};
void Put(Game& g,double x,double y,double yaw=0.) { Pose p; p.x=x; p.y=y; p.z=g.Floor(x,y,Terrain(x,y)+.5); p.yaw=yaw; g.fleet[Foot]=p; g.SetActiveForTest(Foot); }
double Off(const Dinos::Beast& b,const Pose& p) { return std::hypot(b.x-p.x,b.y-p.y); }

void Isle(const Game& world,double delay,double loss)
{
    Two t(world); t.delay=delay; t.jitter=delay*.5; t.loss=loss; Dinos &da=t.a.g.dinos,&db=t.b.g.dinos;
    Put(t.a.g,dino::X-14.,dino::Y-130.,1.5); Put(t.b.g,dino::X-10.,dino::Y-132.,1.5); t.Run(6.);
    int what=0; double far=t.Apart(300.,&what); Must(da.awake && db.awake,"they live in both games"); Must(far<2.5,"the same dinosaurs stand in the same place: "+std::to_string(far)); if(far>=2.5) for(int i=0;i<Dinos::Baby;i++) { const auto &x=da.all[size_t(i)],&y=db.all[size_t(i)]; if(std::hypot(x.x-y.x,x.y-y.y)>1.) std::printf("  %d: %.1f m apart, %.0f and %.0f from him, doing %d and %d, led by %d and %d\n",i,std::hypot(x.x-y.x,x.y-y.y),Off(x,t.a.g.Player()),Off(y,t.b.g.Player()),int(x.what),int(y.what),int(x.led),int(y.led)); }
    // ---- The T-rex: they come together, it roars once, for both.
    const auto& r=da.all[Dinos::Rex]; Put(t.a.g,r.x+24.,r.y+4.,3.14); Put(t.b.g,r.x+30.,r.y-3.,3.14); double worst=0.; int differs=0,n=0;
    for(int k=0;k<60*16;k++) { if(k==100) t.a.jump=t.b.jump=0.; /* he has just come here: until then everything may be put in its place at once */ t.Step(); worst=std::max(worst,t.Apart(90.,&what)); differs+=what; ++n; }
    std::printf("delay %.2f loss %.2f: roars %d and %d; apart at most %.2f m, another thing to do %.1f of 19 on average; jumps %.2f and %.2f\n",delay,loss,t.a.roars,t.b.roars,worst,double(differs)/n,t.a.jump,t.b.jump);
    Must(t.a.roars==1 && t.b.roars==1,"it roars once, on both screens: "+std::to_string(t.a.roars)+" "+std::to_string(t.b.roars)); Must(worst<3.5,"nobody is somewhere else over there: "+std::to_string(worst)); Must(double(differs)/n<1.5,"and they do the same");
    Must(t.a.jump<.12 && t.b.jump<.12,"nothing jumps: "+std::to_string(std::max(t.a.jump,t.b.jump)));
    // ---- The child throws a melon; his father sees it fly and hears it snap.
    for(One* s:{&t.a,&t.b}) Put(s->g,dino::Melons.X()+(s==&t.a?3.:1.2),dino::Melons.Y()+(s==&t.a?1.5:-2.8),3.14);
    bool flew=false; int thrown=0;
    for(int k=0;k<60*40 && !thrown;k++) { t.Step(); if(t.b.g.dinos.Near(t.b.g)==Dinos::Offer::Melon) { t.b.c.use=true; ++thrown; } }
    Must(thrown==1,"he can throw a melon"); const int fedA=da.fed,fedB=db.fed; t.a.snaps=t.b.snaps=0; int chews=0;
    for(int k=0;k<60*6;k++) { t.Step(); flew|=da.melon.flies && !da.melon.his; chews+=da.all[Dinos::Rex].what==Do::Chew; }
    Must(flew,"the melon flies on the other screen"); Must(chews>30,"and the T-rex eats it there too"); Must(t.a.snaps==1 && t.b.snaps==1,"one bite for both"); Must(da.fed==fedA && db.fed==fedB+1,"it was his melon");
    // ---- Each on a triceratops.
    { const auto& x=da.all[Dinos::Tric]; Put(t.a.g,x.x-std::sin(x.yaw)*1.9,x.y+std::cos(x.yaw)*1.9); Put(t.b.g,x.x+std::sin(x.yaw)*2.1,x.y-std::cos(x.yaw)*2.1); }
    t.Run(1.5); Must(t.a.g.dinos.Near(t.a.g)==Dinos::Offer::Mount,"he can get on"); t.a.c.use=true; t.Run(1.); Must(da.on==Dinos::Horns,"he sits on it"); const int mine=da.mount;
    Must(db.Near(t.b.g)!=Dinos::Offer::Mount || std::hypot(db.all[size_t(3-mine)].x-t.b.g.Player().x,db.all[size_t(3-mine)].y-t.b.g.Player().y)<6.,"nobody gets on where his father sits");
    { const auto& x=db.all[size_t(3-mine)]; Put(t.b.g,x.x-std::sin(x.yaw)*1.9,x.y+std::cos(x.yaw)*1.9); } t.Run(1.5); t.b.c.use=true; t.Run(1.); Must(db.on==Dinos::Horns && db.mount==3-mine,"and his child on the other one");
    double off=0.,shake=0.; int seen=0; Dinos::Seat last{}; bool had=false;
    t.a.c.go=1.; t.a.c.steer=.25; t.b.c.go=1.; t.b.c.steer=-.2; t.a.jump=t.b.jump=0.;
    for(int k=0;k<60*14;k++) {
        t.Step(); Dinos::Seat q; if(!t.b.s.SeatOf(db,0,q)) { had=false; continue; } ++seen;
        const Dinos::Seat own=da.Sits(); off=std::max(off,std::hypot(q.x-own.x,q.y-own.y)); if(had) shake=std::max(shake,std::abs(std::hypot(q.x-last.x,q.y-last.y,q.z-last.z)-std::abs(da.all[size_t(mine)].speed)*Frame)); last=q; had=true;
    }
    std::printf("  riding: seen %.1f of 14 s, at most %.2f m behind at %.1f m/s, unevenness %.3f m a picture\n",seen/60.,off,da.all[size_t(mine)].speed,shake);
    Must(seen>13*60,"he sees his father ride"); Must(off<4.5,"where he really is"); Must(shake<.16,"and smoothly");
    Must(da.all[size_t(3-mine)].taken,"and he sees his child ride");
    // ---- The other one is suddenly gone: his triceratops walks on by itself.
    t.a.tells=false; t.b.c={}; t.b.jump=0.; t.Run(3.); int led=0; for(const auto& x:db.all) led+=x.led>=0; Must(led==0,"they think for themselves again: "+std::to_string(led)); const double x0=db.all[size_t(mine)].x; t.Run(25.); Must(std::abs(db.all[size_t(mine)].x-x0)>.3,"and walk about"); Must(t.b.jump<.12,"without a jump: "+std::to_string(t.b.jump));
    t.a.tells=true; t.a.c={}; t.a.g.dinos.Drop(t.a.g); t.b.g.dinos.Drop(t.b.g); t.Run(4.);
    std::printf("  at most %zu bytes a message, %.1f kB a second for both\n",t.most,t.sent/1000./(t.now-50.));
    Must(t.most<=Words::Longest,"it fits");
}

// Two by the nest: one egg, and somebody for each of them.
void Nest(const Game& world)
{
    Two t(world); Dinos &da=t.a.g.dinos,&db=t.b.g.dinos; Put(t.a.g,dino::Nest.X()+1.6,dino::Nest.Y(),3.); Put(t.b.g,dino::Nest.X()-1.2,dino::Nest.Y()+1.3,-1.); double apart=0.;
    for(int k=0;k<60*14 && !(da.hatched && db.hatched);k++) { t.Step(); if(da.hatching>=0 && db.hatching>=0) apart=std::max(apart,std::abs(da.crack-db.crack)); }
    std::printf("nest: hatched %d and %d, %.2f s apart\n",da.hatched,db.hatched,apart); Must(da.hatched && da.hatched==db.hatched,"the same egg, for both"); Must(apart<.4,"at the same moment");
    t.Run(3.); int i=0; while(i<2 && !(da.hatched>>i&1)) ++i; Must(da.all[size_t(Dinos::Baby+i)].what==Do::Follow && db.all[size_t(Dinos::Baby+i)].what==Do::Follow,"and each has a little one behind him");
    // Only one of them: the other sees it walk along, and his own egg is still there when he comes for it.
    Two u(world); Dinos &ca=u.a.g.dinos,&cb=u.b.g.dinos; Put(u.a.g,dino::Nest.X()+1.6,dino::Nest.Y(),3.); Put(u.b.g,dino::Nest.X()+60.,dino::Nest.Y()+4.,3.); u.Run(12.); i=0; while(i<2 && !(ca.hatched>>i&1)) ++i;
    Must(ca.hatched && !cb.hatched,"his own egg"); Must(cb.all[size_t(Dinos::Baby+i)].what==Do::Follow && cb.all[size_t(Dinos::Baby+i)].led==0,"the other sees it walk behind him");
    Put(u.a.g,dino::Nest.X()+60.,dino::Nest.Y()-6.,3.); Put(u.b.g,dino::Nest.X()+1.6,dino::Nest.Y(),3.); u.Run(1.); Must(cb.all[size_t(Dinos::Baby+i)].what==Do::Egg,"and still finds an egg there"); u.Run(12.); Must(cb.hatched!=0,"that hatches for him as well");
}

void Meadow(const Game& world)
{
    for(int nth:{0,int(world.herds.flocks.size())/2}) {
        Two t(world); const auto& f=world.herds.flocks[size_t(nth)]; const auto& cow=world.herds.all[size_t(f.first+f.count/2)]; const double x=cow.x,y=cow.y; Put(t.a.g,x-24.,y); Put(t.b.g,x+26.,y); /* straight through one of them */ double worst=0.,early=0.; int runs=0;
        for(int k=0;k<60*40;k++) {
            // The father walks through them, and then his child.
            const double s=k/60.; Pose &p=t.a.g.fleet[Foot],&q=t.b.g.fleet[Foot]; if(s>4. && s<18.) { p.x+=2.2*Frame; } if(s>22.) { q.x-=2.2*Frame; } if(s>20. && s<22.) p.x-=40.*Frame; p.z=Surface(p.x,p.y); q.z=Surface(q.x,q.y);
            t.Step(); double far=0.; const auto& h=t.a.g.herds; for(int i=f.first;i<f.first+f.count;i++) { far=std::max(far,std::hypot(h.all[size_t(i)].x-t.b.g.herds.all[size_t(i)].x,h.all[size_t(i)].y-t.b.g.herds.all[size_t(i)].y)); runs+=h.all[size_t(i)].speed>1.; }
            (s<3.?early:worst)=std::max(s<3.?early:worst,far);
        }
        std::printf("flock %d, %d beasts: apart at most %.2f m (%.2f at the beginning), jumps %.2f and %.2f, led by %d in the one and %d in the other\n",nth,f.count,worst,early,t.a.cowJump,t.b.cowJump,int(t.a.g.herds.flocks[size_t(nth)].led),int(t.b.g.herds.flocks[size_t(nth)].led));
        Must(worst<3.,"the same beasts in the same field: "+std::to_string(worst)); Must(runs>30,"they step aside"); Must(t.a.cowJump<.1 && t.b.cowJump<.1,"nothing jumps");
        Must((t.a.g.herds.flocks[size_t(nth)].led>=0)!=(t.b.g.herds.flocks[size_t(nth)].led>=0),"one of them thinks for the flock");
    }
}
// A lift: whoever is in first waits for the other one, and up they go beside each other.
void Together(const Game& world)
{
    int tried=0;
    for(size_t n=0;n<world.chutes.size() && tried<4;n++) {
        const Chute& r=world.chutes[n]; if(!r.lift || r.called || std::abs(r.line.back().z-r.line.front().z)<3.) continue;
        ++tried; Two t(world); const Waypoint& w=r.line.front(); const auto stand=[&](Game& g,double off) { Pose p; p.x=w.x+off; p.y=w.y; p.z=w.z; p.yaw=Pi; g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.fleet[Foot]=p; };
        stand(t.a.g,0.); stand(t.b.g,2.2); double left=-1.,apart=0.,beside=9.; int both=0;
        for(int k=0;k<60*40;k++) {
            if(k<90) stand(t.b.g,2.2);
            if(k==90) stand(t.b.g,.3);
            t.Step(); const Pose &p=t.a.g.Player(),&q=t.b.g.Player(); if(left<0. && t.a.g.Lifting() && t.a.g.ridden>.05) left=k/60.;
            if(t.a.g.Lifting() && t.b.g.Lifting()) { ++both; if(both>60) { apart=std::max(apart,std::abs(p.z-q.z)); beside=std::min(beside,std::hypot(p.x-q.x,p.y-q.y)); } }
            if(both>60 && !t.a.g.Lifting() && !t.b.g.Lifting()) break;
        }
        std::printf("lift %s: he waits %.1f s, together for %.1f s, at most %.2f m apart in height, %.2f m beside each other; up at %.1f and %.1f of %.1f\n",r.id,left,both/60.,apart,beside,t.a.g.Player().z,t.b.g.Player().z,r.line.back().z);
        Must(left>1.4 && left<4.6,"the lift waits for a friend, and not for ever"); Must(both>90,"they ride together"); Must(apart<.35,"at one height: "+std::to_string(apart)); Must(beside>.5,"beside each other: "+std::to_string(beside));
        Must(std::abs(t.a.g.Player().z-r.line.back().z)<1. && std::abs(t.b.g.Player().z-r.line.back().z)<1.,"and both get out above");
    }
    Must(tried>0,"there is a lift");
}
// He strokes the dog of his father, with the button.
void Dogs(const Game& world)
{
    Two t(world); Put(t.a.g,at::VX(-300.),at::VY(-30.)); Put(t.b.g,at::VX(-296.),at::VY(-30.)); for(One* s:{&t.a,&t.b}) { Pet& d=s->g.pet; const Pose& p=s->g.Player(); d.on=d.met=true; d.where=Pet::Where::Walking; d.x=p.x-1.; d.y=p.y+1.; d.z=p.z; } t.Run(8.); const Pet& d=t.b.g.pet; const double side=std::atan2(d.y-t.b.g.Player().y,d.x-t.b.g.Player().x);
    { Pose p=t.a.g.fleet[Foot]; p.x=d.x+1.2*std::cos(side); p.y=d.y+1.2*std::sin(side); p.yaw=side+Pi; p.speed=0.; t.a.g.fleet[Foot]=p; } const double yaw=t.b.g.Player().yaw; t.Run(.2);
    Must(t.a.g.company.paw==1,"he can stroke the dog of his father"); if(t.a.g.company.paw!=1) { const Pose& p=t.a.g.Player(); const auto& f=t.a.g.company.all[1]; std::printf("  he %.1f %.1f %.1f, the dog %.1f %.1f %.1f (told %d), where %d doing %d speed %.1f; hand %d nook %d nearby %d, own dog %.1f %.1f\n",p.x,p.y,p.z,d.x,d.y,d.z,int(f.dog),int(d.where),int(d.doing),d.speed,t.a.g.company.hand,t.a.g.nook,int(t.a.g.Nearby()),t.a.g.pet.x,t.a.g.pet.y); } t.a.c.use=true; t.Run(.6); Must(t.a.g.company.pats>1.,"he strokes it"); Must(d.doing==Pet::Doing::Stroke && d.strokedBy==0,"and it sits down for him");
    Must(std::abs(std::remainder(t.b.g.Player().yaw-yaw,2.*Pi))<.05,"his father keeps his hands free"); t.Run(3.); Must(t.a.g.company.pats<=0. && t.a.g.company.hearts>3 && d.doing!=Pet::Doing::Stroke,"and then it is over"); std::printf("dogs: %d hearts\n",t.a.g.company.hearts);
    t.b.c.go=1.; t.Run(3.); Must(d.doing!=Pet::Doing::Stroke && std::hypot(d.x-t.b.g.Player().x,d.y-t.b.g.Player().y)<9.,"and it goes along with his father again");
}
void Nonsense(const Game& world)
{
    Two t(world); Put(t.a.g,dino::X-14.,dino::Y-130.,1.5); Put(t.b.g,dino::X-10.,dino::Y-132.,1.5); t.Run(2.); std::mt19937 d(3);
    for(int k=0;k<6000;k++) {
        for(Topic s:{Topic::Dino,Topic::Kudde}) { std::string m=t.b.g.words.shows[size_t(s)]; if(k%3==0) { m.resize(d()%900u); for(char& c:m) c=char(d()); } else for(unsigned n=d()%9u+1u;n-- && !m.empty();) m[d()%m.size()]=char(d()); if(k&1 && !m.empty()) m.resize(d()%m.size()); t.a.g.words.Saw(s,1,t.now,m); t.a.g.words.Heard(s,1,m.substr(0,80)); }
        t.a.s.Step(t.a.g,Frame); t.now+=Frame; t.a.g.words.clock=t.now; if(k%4==0) t.a.g.Step({},Frame);
    }
    for(const auto& b:t.a.g.dinos.all) Must(std::isfinite(b.x+b.y+b.z+b.yaw+b.speed) && std::abs(b.x-dino::X)<900. && std::abs(b.y-dino::Y)<900.,"nonsense throws nobody off the island");
    Must(!t.a.g.dinos.Busy() && std::isfinite(t.a.g.Player().x),"and leaves him alone");
    std::puts("nonsense: fine");
}
}

int main(int n,char** v)
{
    const std::string only=n>1?v[1]:""; const std::unique_ptr<Game> world=Build(); const auto run=[&](const char* name) { return only.empty() || only==name; };
    if(world->herds.all.empty()) { unsigned d=20261220u; meadows::Fill(*world,[&](double a,double b) { d=d*1664525u+1013904223u; return a+(b-a)*double(d>>8&0xffffffu)/16777216.; }); }
    if(run("isle")) Isle(*world,.02,.01);
    if(run("late")) Isle(*world,.12,.05);
    if(run("nest")) Nest(*world);
    if(run("meadow")) Meadow(*world);
    if(run("lift")) Together(*world);
    if(run("dogs")) Dogs(*world);
    if(run("nonsense")) Nonsense(*world);
    if(bad1) { std::printf("BEEST: %d WRONG\n",bad1); return 1; }
    std::puts("BEEST PASS"); return 0;
}
