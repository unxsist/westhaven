// The kart track for two (IslandSpelKart.h) without an engine: two whole games with a race each, over a bad line. Do they stay together, is it
// the same peel on both screens, does nobody turn round twice in a row or come to a stop, and does it go just as well alone?
// With words only those parts: two0..2 alone peel lens; `before` is the lens as it was until 24 December 2026, `tells` every tenth of a second
#include "SpelYard.h"
#include "IslandRace.h"
#include "IslandSpelRobot.h"
#include "IslandSpelSport.h"
#include "IslandView.h"

static Karts& K(Yard& w,int i) { return w.G(i).spel.Play().kart; }

using Mind=SpelRobot;

static void Two(int n)
{
    Where1="two"; Yard w(2,Lines[n],uint32_t(400+n)); w.Run(4.); Contest race[2]; Mind mind[2]; mind[0].luck=uint32_t(n+3); mind[1].luck=uint32_t(n+8); mind[1].skill=.86;      // the boy drives a little slower than his father
    const double green=w.now+3.; int same=0,seen=0; double worst=0.,gap=0.,slow=99.,twice=99.,off=0.; double spun[2]={-99.,-99.}; int spins[2]={},pops[2]={},wets[2]={}; double wet[2]={-99.,-99.}; int lead=0,turns=0; double sum=0.; long steps=0;
    for(int i=0;i<2;i++) {
        std::vector<Contest::Rival> spots(2); spots[size_t(i)].guest=-1; spots[size_t(1-i)]={w.Slot(1-i),Contest::RideFor(Arena::Oval),-1};
        Check(race[i].Meet(w.G(i),Arena::Oval,3,spots,green-w.now),"on the grid"); auto& k=*w.kids[size_t(i)];
        k.does=[&,i](Yard::Kid& kid,double now) {
            Contest& r=race[i]; Game& g=*kid.g; kid.c=Control(); r.wait=green-now; g.kindness=r.Wind(i==0); const auto& past=w.kids[size_t(1-i)]->past; if(!past.empty()) { size_t j=past.size()-1; while(j>0 && past[j].first>now-w.is.delay-.05) j--; Pose p; const auto& f=past[j].second; p.x=f.x; p.y=f.y; p.z=f.z; p.yaw=f.yaw; p.speed=std::hypot(f.vx,f.vy); r.Follow(w.Slot(1-i),p,Contest::RideFor(Arena::Oval)); }
            if(r.stage==Contest::Running) mind[i].Drives(g,r,kid.c,now);
            r.Before(g,kid.c,kid.every); K(w,i).Step(g,r,kid.c,kid.every); };
        k.then=[&,i](Yard::Kid& kid,double) { race[i].Step(*kid.g,kid.every); race[i].events=0; };
    }
    double from=0.;
    w.each=[&] {
        if(race[0].stage!=Contest::Running || race[1].stage!=Contest::Running) return; if(from<=0.) from=w.now; const double g=race[0].along-race[1].along; gap=std::max(gap,std::abs(g)); sum+=std::abs(g); steps++; const int now=g>0.?1:-1; if(lead && now!=lead && std::abs(g)>1.) turns++; if(std::abs(g)>1.) lead=now;
        for(int i=0;i<2;i++) { const auto& m=K(w,i).me; if(m.spun>spun[i]+.01 && m.spun>0.) { if(spun[i]>0.) twice=std::min(twice,m.spun-spun[i]); spun[i]=m.spun; spins[i]++; } if(m.wet>wet[i]+.01 && m.wet>0.) { wet[i]=m.wet; wets[i]++; } pops[i]=K(w,i).pops; if(w.now>from+6.) slow=std::min(slow,w.G(i).Player().speed); }
        // Every peel that has lain there for a second lies there on the other screen as well, at the same spot.
        for(int i=0;i<2;i++) for(const auto& s:K(w,i).skins) if(s.owner==Karts::Self && K(w,i).now-s.at>1. && K(w,i).now-s.at<60.) { seen++; for(const auto& o:K(w,1-i).skins) if(o.owner==w.Slot(i) && o.id==s.id) { same++; off=std::max(off,std::hypot(o.x-s.x,o.y-s.y)); } }
        (void)worst; };
    w.Until(260.,[&] { return race[0].stage==Contest::Finished && race[1].stage==Contest::Finished; }); w.each={};
    std::printf("two %d (%3.0f ms): in after %.0f and %.0f s; %.0f m apart on average, %.0f at most, %d times past each other; %d and %d balloons, %d and %d times round like a top, %d and %d times wet; never slower than %.1f m/s; a peel on both screens %d of %d, %.2f m off\n",n,Lines[n].delay*1000.,race[0].finishTime,race[1].finishTime,sum/double(std::max(1l,steps)),gap,turns,pops[0],pops[1],spins[0],spins[1],wets[0],wets[1],slow,same,seen,off);
    Check(race[0].stage==Contest::Finished && race[1].stage==Contest::Finished,"both are in"); Check(race[0].finishTime<200. && race[1].finishTime<200.,"within three minutes",race[0].finishTime,race[1].finishTime); Check(gap<140.,"they stay together",gap); Check(turns>=2,"and pass each other",turns); Check(pops[0]>6 && pops[1]>6,"balloons enough",pops[0],pops[1]);
    Check(twice>=Karts::Free-.01,"never twice in a row",twice); Check(slow>3.,"nobody stands still",slow); Check(seen==0 || same>seen*.95,"the same peels",same,seen); Check(off<.05,"at the same spot",off);
}

static void Alone()
{
    Where1="alone"; Game g; Contest r; Mind m; Check(r.Begin(g,Arena::Oval,3,.4),"a race"); Karts& k=g.spel.Play().kart; double now=0.; int whirls=0,town=0,lifts=0,wets=0; std::array<double,Karts::Riders> had{}; had.fill(-99.); double spread=0.; double slow=99.;
    for(int i=0;i<60*300 && r.stage!=Contest::Finished;i++) { Control c; now+=1./60.; if(r.stage==Contest::Running) m.Drives(g,r,c,now); r.Before(g,c,1./60.); k.Step(g,r,c,1./60.); g.Step(c,1./60.); r.Step(g,1./60.); r.events=0;
        for(int who=Karts::Friends;who<Karts::Riders;who++) { const auto& q=k.riders[size_t(who)]; if(q.spun>had[size_t(who)]+.01 && q.spun>0.) { had[size_t(who)]=q.spun; (who==Karts::Self?whirls:town)++; } } lifts+=now-k.me.lifted<1./60.; wets+=now-k.me.wet<1./60.;
        if(r.clock>20.) { double near=1.e9; for(const Racer& q:r.racers) near=std::min(near,std::abs(q.along-r.along)); spread=std::max(spread,near); slow=std::min(slow,g.Player().speed); for(const Racer& q:r.racers) Check(std::isfinite(q.p.x+q.p.y) && q.p.speed>=0.,"they drive on",q.p.speed); } }
    std::printf("alone: in after %.0f s, place %d; %d balloons, %d times round, the others %d times; %d times wet; somebody within %.0f m all the time, never slower than %.1f m/s\n",r.finishTime,r.result,k.pops,whirls,town,wets,spread,slow); (void)lifts;
    Check(r.stage==Contest::Finished,"he comes in"); Check(town>=3,"the others slip as well",town); Check(spread<90.,"somebody near",spread); Check(slow>3.,"never still",slow);
}

// A peel right in front of him: round he goes, twice, and on; a second one does nothing for five seconds; and three balloons carry him over it.
static void Peel()
{
    Where1="peel"; Game g; Contest r; r.Begin(g,Arena::Oval,3,.4); r.racers.clear(); Karts& k=g.spel.Play().kart; const auto step=[&](double go) { Control c; if(r.stage==Contest::Running) { Mind m; m.Drives(g,r,c,0.); c.go=go; c.jump=false; } r.Before(g,c,1./60.); k.Step(g,r,c,1./60.); g.Step(c,1./60.); r.Step(g,1./60.); r.events=0; };
    for(int i=0;i<60*14;i++) step(1.); const auto lay=[&](double far) { const Pose& p=g.Player(); k.skins.push_back({9,1,p.x+far*std::cos(p.yaw),p.y+far*std::sin(p.yaw),k.now-2.}); };
    const double fast=g.Player().speed; lay(7.); double low=99.; for(int i=0;i<60*2;i++) { step(1.); low=std::min(low,g.Player().speed); } Check(k.me.hits==1,"he slips",k.me.hits); Check(low>5. && low<fast*.92,"slower, not still",low,fast); lay(9.); for(int i=0;i<60;i++) step(1.); Check(k.me.hits==1,"not twice in a row",k.me.hits);
    for(int i=0;i<60*6;i++) step(1.); k.me.lifted=k.now; for(int i=0;i<50;i++) step(1.); Check(k.Hangs(Karts::Self)>2.,"up he goes",k.Hangs(Karts::Self)); k.skins.clear(); lay(9.); for(int i=0;i<60;i++) step(1.); Check(k.me.hits==1,"over it",k.me.hits); std::printf("peel: %.1f m/s, down to %.1f\n",fast,low);
}

// Three balloons lift him off the road: he himself, his kart and his balloons stay in the picture, with the real camera behind him; from his own seat his eyes go
// up exactly as far as the kart; and the picture never jumps, not when he gets new balloons halfway down and not when the race is over while he hangs there.
static void Lifted(double old,bool tells)
{
    Where1="lens"; Game g; Contest r; Mind m; r.Begin(g,Arena::Oval,3,.4); Karts& k=g.spel.Play().kart; sight::Chase view; view.yaw=g.Player().yaw; constexpr double dt=1./60.; double now=0.; view.Follow(g,{},0.);
    struct Edge { double low=9.,high=-9.; void Sees(double v) { low=std::min(low,v); high=std::max(high,v); } } kart,head,top,road,side; double upWas=0.,rateWas=0.,fast=0.,kick=0.,seat=0.,far=0.,gone=0.; int flights=0,seen=0;
    const auto picture=[&](bool races,bool judged) {
        Control c; now+=dt; k.me.holds=Karts::None; if(races && r.stage==Contest::Running) m.Drives(g,r,c,now); sight::Hand hand; view.Look(g,c,hand,dt); if(races) r.Before(g,c,dt); k.Step(g,r,c,dt); g.Step(c,dt); if(races) r.Step(g,dt); r.events=0; view.given=c;
        const sight::Lens lens=view.Follow(g,{},dt); double up=0.,back=0.,own=0.,none=0.; k.Lens(0.,up,back); k.Lens(1.,own,none); if(k.on) seat=std::max(seat,std::abs(own-k.Hangs(Karts::Self))+none); up*=old; back*=old;
        const double rate=(up-upWas)/dt; fast=std::max(fast,std::abs(rate)); kick=std::max(kick,std::abs(rate-rateWas)/dt); upWas=up; rateWas=rate; if(!judged) return;
        const Pose& p=g.Player(); const double hangs=k.Hangs(Karts::Self),ex=lens.eye.x-back*std::cos(lens.yaw),ey=lens.eye.y-back*std::sin(lens.yaw),ez=lens.eye.z+up,tall=std::tan(lens.fov*.008726646)*.5625;
        const auto at=[&](double along,double high,bool lifts) { const double x=p.x+along*std::cos(p.yaw)-ex,y=p.y+along*std::sin(p.yaw)-ey,z=p.z+high+(lifts?hangs:0.)-ez,flat=x*std::cos(lens.yaw)+y*std::sin(lens.yaw),deep=flat*std::cos(lens.pitch)+z*std::sin(lens.pitch); side.Sees((-x*std::sin(lens.yaw)+y*std::cos(lens.yaw))/deep/tall); return (z*std::cos(lens.pitch)-flat*std::sin(lens.pitch))/deep/tall; };
        const double air=k.now-k.me.lifted,big=.72+1.03*std::clamp(air/.6,0.,1.); const double a=at(-1.,.1,true),b=at(-.2,1.15,true),t=at(-.55,.55+2.35*big,true),w=at(12.,0.,false); kart.Sees(a); head.Sees(b); if(air<Karts::Lift-.4) { if(air>1.1) top.Sees(t); gone+=t>1.?dt/6.:0.; } road.Sees(w); seen++; far=std::max(far,std::hypot(ex-p.x,ey-p.y));
        if(tells && seen%6==0) std::printf("  %.2f s: hangs %.2f, lens up %.2f back %.2f; kart %.2f head %.2f balloons %.2f road %.2f; %.0f degrees, %.1f down\n",air,hangs,up,back,a,b,t,w,lens.fov,-lens.pitch*57.3);
    };
    for(int i=0;i<60*14;i++) picture(true,false);
    for(int n=0;n<6;n++) { for(int i=0;i<60*4;i++) picture(true,false); if(r.stage!=Contest::Running) break; k.me.holds=Karts::None; k.me.lifted=k.now; flights++; for(int i=0;i<60*3+30;i++) picture(true,true); }
    std::printf("lens: %d flights, %d pictures; of the half height of the picture: kart %.2f to %.2f, his head %.2f to %.2f, the top of the balloons %.2f to %.2f (out of it on the way up for %.1f s), the road in front %.2f to %.2f; beside the middle %.2f to %.2f; %.1f m behind him at most; %.1f m/s, %.0f m/s2; from his seat %.4f m off\n",flights,seen,kart.low,kart.high,head.low,head.high,top.low,top.high,gone,road.low,road.high,side.low,side.high,far,fast,kick,seat);
    Check(flights==6,"six flights",flights); Check(kart.low>-.9,"his kart is in the picture",kart.low); Check(head.high<.62,"he himself is, below the board with the round",head.high); Check(top.high<1. && gone<1.,"his balloons are, as soon as he hangs there",top.high,gone); Check(road.low>-1. && road.high<.4,"and the road",road.low,road.high); Check(fast<9.,"softly",fast); Check(seat<1e-9,"his eyes go with the kart",seat);
    // Balloons again halfway down; and out of the race while he hangs there.
    fast=kick=0.; k.me.lifted=k.now; for(int i=0;i<60*3;i++) picture(true,false); k.me.lifted=k.now; for(int i=0;i<60*2;i++) picture(true,false); const double high=upWas; r.Quit(g); for(int i=0;i<60*3;i++) picture(false,false);
    std::printf("lens: again halfway down, and out of the race at %.2f m up: %.1f m/s, %.0f m/s2 at most, and back at %.3f m\n",high,fast,kick,upWas); Check(high>2.,"he hung there",high); Check(fast<11. && kick<130.,"no jump",fast,kick); Check(upWas==0.,"and it is over",upWas);
}

int main(int count,char** words)
{
    const auto on=[&](const std::string& name) { if(count<2) return true; for(int i=1;i<count;i++) if(name==words[i]) return true; return false; };
    for(int n=0;n<3;n++) if(on("two"+std::to_string(n))) Two(n);
    if(on("alone")) Alone();
    if(on("peel")) Peel();
    if(on("lens")) Lifted(1.,count>1 && on("tells"));
    if(count>1 && on("before")) Lifted(0.,on("tells"));
    if(Bad) std::printf("%d FAILED\n",Bad); else std::printf("PASS kart\n");
    return Bad?1:0;
}
