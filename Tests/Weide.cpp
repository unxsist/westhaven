// The meadow for two (IslandSpelWeide.h) without an engine: two whole games over a line that is late and loses packets. Do both see the same
// pins fall, does nobody jump about, do they change places, does it end, and may anybody walk away at any moment?
// With words only those parts: kegel0..2 wip0..2 plons0..2 trek0..2 zwaai0..2 koe0..2 baan alone away tin vader poort robots0..2
#include "SpelYard.h"
#include "IslandSpelRobot.h"
#include "IslandSpelLampen.h"
#include "IslandSpelSport.h"
#include <cstdlib>
#include <map>
static Weide& M(Yard& w,int i) { return w.G(i).spel.Play().weide; }
static void Goes(Yard& w,int i,Weide::Toy t,int side) { const auto f=Weide::Spot(t,side); w.Stand(i,f.x,f.y,f.yaw); w.Run(.05); w.Press(i); }
static bool On(Yard& w,int i,Weide::Toy t) { return M(w,i).me.on==t && w.G(i).spel.busy; }
static double Far(const Perched& a,const Perched& b) { return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); }
static int Bits(unsigned m) { int n=0; for(;m;m&=m-1u) n++; return n; }
using Stuk=Weide::Toy; using Lane=Weide::Lane;

// Where each of the two is on his own screen, and where the other one sees him at that moment on the same clock.
struct Watch
{
    struct At { double t; Perched p; int turn,phase; double since; }; mutable char tells[160]={}; std::vector<At> own[2],seen[2]; double last[2]={-1.,-1.}; Stuk toy;
    void Look(Yard& w) { for(int i=0;i<2;i++) { Weide& m=M(w,i); if(m.now==last[i] || m.me.on!=toy) continue; last[i]=m.now; const auto& l=m.lanes[0]; own[i].push_back({m.now,m.Seat(toy,m.Place(m.me)),m.turns[toy],int(l.phase),m.now-l.since}); const auto& k=m.mates[size_t(w.Slot(1-i))]; if(k.on==toy) seen[1-i].push_back({m.now,m.Seat(toy,m.Place(k)),m.turns[toy],int(l.phase),m.now-l.since}); } }
    // On average and at most, how far he is seen from where he is; and the largest jump in his own picture, above what his speed explains.
    void Tell(double& mean,double& worst,double& jump,double& when) const
    {
        double sum=0.; long n=0; worst=jump=when=0.;
        for(int i=0;i<2;i++) { size_t j=0; for(const At& s:own[i]) { while(j+1<seen[i].size() && seen[i][j+1].t<s.t) j++; if(j+1>=seen[i].size()) break; const At &a=seen[i][j],&b=seen[i][j+1]; if(b.t-a.t>.06 || a.t>s.t || a.turn!=s.turn || b.turn!=s.turn) continue; const double k=(s.t-a.t)/std::max(1e-6,b.t-a.t); const Perched q{a.p.x+(b.p.x-a.p.x)*k,a.p.y+(b.p.y-a.p.y)*k,a.p.z+(b.p.z-a.p.z)*k,0,0,0,0,0,0}; const double d=Far(q,s.p); sum+=d; n++; if(d>worst) { worst=d; when=s.t; } }
            for(const auto* row:{&own[i],&seen[i]}) for(size_t k=3;k<row->size();k++) { const At &a=(*row)[k-2],&b=(*row)[k-1],&c=(*row)[k]; if(c.t-a.t>.06 || c.turn!=a.turn) continue; const double pace=Far(a.p,b.p)/std::max(.004,b.t-a.t),d=Far(b.p,c.p)-pace*(c.t-b.t); if(d>jump) { jump=d; std::snprintf(tells,sizeof(tells),"%s screen, child %d at %.2f s: phase %d to %d, %.2f s in it, z %.2f to %.2f",row==&own[i]?"his own":"the other",i,c.t,b.phase,c.phase,c.since,b.p.z,c.p.z); } } }
        mean=n?sum/double(n):0.;
    }
};

static void Kegel(int n,uint32_t other=0)
{
    Where1="kegel"; Yard w(2,Lines[n],uint32_t(40+n)+other); w.Run(4.); Goes(w,0,Weide::Reus,1); w.Run(.4); Goes(w,1,Weide::Reus,1); w.Run(.5);      // the second one presses at the same spot: he gets the ball
    Check(On(w,0,Weide::Reus) && On(w,1,Weide::Reus),"both on the giant lane"); Check(M(w,0).Place(M(w,0).me)!=M(w,1).Place(M(w,1).me),"each on a place of his own");
    std::mt19937 dice{uint32_t(n+5)+other}; double aim[2]={},hold[2]={},lean[2]={};
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { Weide& m=k.g->spel.Play().weide; Lane& l=m.lanes[0]; k.c=Control(); if(m.Place(m.me)) { if(l.phase==Lane::Ready) { if(hold[i]<=0.) { hold[i]=now+1.+.001*(dice()%900); aim[i]=(int(dice()%200)-100)*.0007; } m.aimX=aim[i]; k.c.up=now<hold[i]?1.:0.; } else hold[i]=0.; } else { if(dice()%40==0) lean[i]=int(dice()%3)-1.; k.c.steer=l.phase==Lane::Rolls?std::clamp(-l.sim.ball.at.y*.5+lean[i]*.4,-1.,1.):0.; } };
    std::map<int,unsigned> fell[2]; std::map<int,double> shown[2],stood[2]; Watch eyes; eyes.toy=Weide::Reus; int phase[2]={-1,-1};
    w.each=[&] { eyes.Look(w); for(int i=0;i<2;i++) { Lane& l=M(w,i).lanes[0]; if(int(l.phase)!=phase[i]) { phase[i]=l.phase; if(l.phase==Lane::Shows) { fell[i][l.turn]=l.down; shown[i][l.turn]=w.now; } if(l.phase==Lane::Ready) stood[i][l.turn]=w.now; } } };
    w.Run(150.); w.each={}; int same=0,all=0,down=0; double late=0.; for(const auto& [turn,mask]:fell[0]) if(fell[1].count(turn)) { all++; same+=fell[1][turn]==mask; down+=Bits(mask); late=std::max(late,std::abs(shown[0][turn]-shown[1][turn])); }
    double mean=0.,worst=0.,jump=0.,when=0.; eyes.Tell(mean,worst,jump,when);
    std::printf("kegel %d (%3.0f ms): %d balls in 150 s, %d with the same pins on both screens, %.1f pins each, %d clean; seen %.2f m off on average, %.2f at most (%.1f s); at most %.2f m more than it goes in a picture; the end %.2f s apart; changed places %d times\n",n,Lines[n].delay*1000.,all,same,down/double(std::max(1,all)),M(w,0).lanes[0].strikes,mean,worst,when,jump,late,M(w,0).turns[Weide::Reus]); if(jump>.5) std::printf("  that was on %s\n",eyes.tells);
    Check(all>=7,"a ball every twenty seconds",all); Check(same==all,"the same pins fall on both screens",same,all); Check(M(w,0).turns[Weide::Reus]>=6,"they change places"); Check(mean<.8,"he is where he is seen",mean); Check(jump<.7,"nobody jumps",jump); Check(late<.35,"it ends at the same moment",late);
}

static void Wip(int n)
{
    Where1="wip"; Yard w(2,Lines[n],uint32_t(60+n)); w.Run(4.); Goes(w,0,Weide::Wip,0); w.Run(1.); Goes(w,1,Weide::Wip,1); w.Run(.3); Check(On(w,0,Weide::Wip) && On(w,1,Weide::Wip),"both on the board");
    std::mt19937 dice{uint32_t(n+9)}; double when[2]={}; int hop[2]={-1,-1};
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double) { Weide& m=k.g->spel.Play().weide; auto& b=m.board; k.c=Control(); if(b.going && b.flyer==m.Place(m.me)) { if(hop[i]!=b.n) { hop[i]=b.n; when[i]=.05+.0005*double(dice()%500); if(dice()%7==0) when[i]=-9.; } if(m.now>b.t0+Weide::Airtime(b.v)-when[i]) { k.c.jump=true; when[i]=-9.; } if(m.now<b.t0+.4 && dice()%30==0) k.c.steer=dice()%2?1.:-1.; } };
    Watch eyes; eyes.toy=Weide::Wip; double top=0.; w.each=[&] { eyes.Look(w); for(int i=0;i<2;i++) top=std::max(top,M(w,i).Seat(Weide::Wip,M(w,i).board.flyer).z-Weide::Ground); };
    w.Run(60.); w.each={}; double mean=0.,worst=0.,jump=0.,at=0.; eyes.Tell(mean,worst,jump,at); const int n0=M(w,0).board.n,n1=M(w,1).board.n;
    std::printf("wip %d (%3.0f ms): %d and %d jumps in a minute, at most %.1f m high; seen %.3f m off on average, %.2f at most; at most %.3f m more than it goes in a picture; stamps %d, perfect %d, to the top %d\n",n,Lines[n].delay*1000.,n0,n1,top,mean,worst,jump,M(w,0).board.good,M(w,0).board.perfect,M(w,0).board.top);
    Check(n0>18 && std::abs(n0-n1)<=1,"they throw each other up",n0,n1); Check(top>6.,"higher and higher",top); Check(mean<.12,"both see the same",mean); Check(worst<1.3,"always",worst,at); Check(jump<.35,"nobody jumps in the picture",jump);
}

// Father and child: when father lands the boy goes far higher than the other way round, and both screens agree about it.
static void Vader()
{
    Where1="vader"; Yard w(2,Lines[1],71u); w.Run(4.); w.G(0).twosome.grown=true; w.G(1).twosome.bigs[size_t(w.Slot(0))]=true; Goes(w,0,Weide::Wip,0); w.Run(1.); Goes(w,1,Weide::Wip,1); w.Run(.3);
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&](Yard::Kid& k,double) { Weide& m=k.g->spel.Play().weide; auto& b=m.board; k.c=Control(); if(b.going && b.flyer==m.Place(m.me) && std::abs(m.now-(b.t0+Weide::Airtime(b.v)-.06))<.01) k.c.jump=true; };
    w.Run(20.); double high[2]={},apart=0.; int many[2]={},last=-1; w.each=[&] { const auto &a=M(w,0).board,&b=M(w,1).board; if(a.n==last || a.n!=b.n || a.guess || b.guess || M(w,0).now<a.t0+.4) return; last=a.n; const int boy=a.flyer==M(w,1).Place(M(w,1).me); high[boy]+=a.v*a.v/(2.*Weide::WipG); many[boy]++; apart=std::max(apart,std::abs(a.v-b.v)); };
    w.Run(60.); w.each={}; const double man=high[0]/std::max(1,many[0]),boy=high[1]/std::max(1,many[1]);
    std::printf("vader: the boy goes %.1f m up (%d times), father %.1f m (%d times); the two screens differ %.3f m/s at most\n",boy,many[1],man,many[0],apart);
    Check(many[0]>4 && many[1]>4,"in turns",many[0],many[1]); Check(boy>man*1.35 && boy>7.,"the boy goes far higher",boy,man); Check(man>2.5,"and father gets off the ground",man); Check(apart<.01,"both see the same",apart);
}

static void Plons(int n)
{
    Where1="plons"; Yard w(2,Lines[n],uint32_t(80+n)); w.Run(4.); Goes(w,0,Weide::Plons,1); w.Run(.6); Goes(w,1,Weide::Plons,1); w.Run(.5); Check(On(w,0,Weide::Plons) && On(w,1,Weide::Plons),"both at the tub"); Check(M(w,1).Place(M(w,1).me)==0,"the second one sits on the plank");
    std::mt19937 dice{uint32_t(n+3)}; double next[2]={5.,5.};
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { Weide& m=k.g->spel.Play().weide; k.c=Control(); if(m.Place(m.me)==1) { double y=0.,z=0.; m.Disc(m.now+.6,y,z); const double off=(int(dice()%200)-100)*.008; m.aimX=std::atan2(y+off-.5,Weide::PlonsFar+2.6)-std::atan2(-.05,Weide::PlonsFar+2.6); m.aimY=std::atan2(z-2.2,Weide::PlonsFar+2.6)-std::atan2(-.45,Weide::PlonsFar+2.6); if(now>next[i]) { next[i]=now+.8; k.c.jump=true; } } else { m.aimX=.05; m.aimY=0.; k.c.up=std::fmod(now,6.)<1.5?1.:0.; } };
    std::vector<double> splash[2]; double had[2]={M(w,0).tub.fell,M(w,1).tub.fell}; Watch eyes; eyes.toy=Weide::Plons; double wet=0.;
    w.each=[&] { eyes.Look(w); for(int i=0;i<2;i++) { auto& m=M(w,i); if(m.tub.fell>had[i]+.5 && m.Fell()<3.) splash[i].push_back(w.now); had[i]=m.tub.fell; wet=std::max(wet,m.tub.wet); } };
    w.Run(90.); w.each={}; double late=0.; const size_t c=std::min(splash[0].size(),splash[1].size()); for(size_t i=0;i<c;i++) late=std::max(late,std::abs(splash[0][i]-splash[1][i])); double mean=0.,worst=0.,jump=0.,at=0.; eyes.Tell(mean,worst,jump,at);
    std::printf("plons %d (%3.0f ms): %d and %d times into the water in 90 s, at most %.3f s apart; changed places %d times; as wet as %.1f; seen %.3f m off on average\n",n,Lines[n].delay*1000.,int(splash[0].size()),int(splash[1].size()),late,M(w,0).turns[Weide::Plons],wet,mean);
    if(splash[0].size()!=splash[1].size() || late>.12) for(int i=0;i<2;i++) { std::printf("  screen %d:",i); for(double t:splash[i]) std::printf(" %.2f",t); std::printf("\n"); }
    Check(splash[0].size()>8,"he goes in often",double(splash[0].size())); Check(splash[0].size()==splash[1].size(),"on both screens",double(splash[0].size()),double(splash[1].size())); Check(late<.12,"at the same moment",late); Check(M(w,0).turns[Weide::Plons]>=2 && M(w,0).turns[Weide::Plons]==M(w,1).turns[Weide::Plons],"in turns"); Check(wet>.5,"and the thrower gets wet",wet);
}

static void Trek(int n)
{
    for(int how=0;how<3;how++) {
        Where1="trek"; Yard w(2,Lines[n],uint32_t(100+n*3+how)); w.Run(4.); Goes(w,0,Weide::Trek,0); w.Run(.6); Goes(w,1,Weide::Trek,1); w.Run(.5); Check(On(w,0,Weide::Trek) && On(w,1,Weide::Trek),"both at the rope");
        // As fast as each other; father pulls much harder; one does nothing at all.
        const double pace[2]={how==0?4.:how==1?7.5:5.,how==0?4.:how==1?3.:0.}; double next[2]={}; for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { k.c=Control(); if(pace[i]>0. && now>next[i]) { next[i]=now+1./pace[i]; k.c.jump=true; } };
        std::vector<int> ends[2]; std::vector<double> took; int phase[2]={-1,-1}; double from=0.; Watch eyes; eyes.toy=Weide::Trek; int help=0; double low[2]={9.,9.};
        w.each=[&] { eyes.Look(w); for(int i=0;i<2;i++) { auto& r=M(w,i).rope; help=std::max(help,r.help[0]+r.help[1]); if(int(r.phase)!=phase[i]) { phase[i]=r.phase; if(!i && r.phase==Weide::Rope::Pulls) from=w.now; if(r.phase==Weide::Rope::Mud) { ends[i].push_back(r.ends); if(!i) took.push_back(w.now-from); } } if(r.phase==Weide::Rope::Mud) low[i]=std::min(low[i],w.G(i).Player().z-Weide::Ground); } };
        w.Run(100.); w.each={}; double longest=0.; for(double t:took) longest=std::max(longest,t); double mean=0.,worst=0.,jump=0.,at=0.; eyes.Tell(mean,worst,jump,at);
        std::printf("trek %d (%3.0f ms) %s: %d times into the mud in 100 s, %.0f s at most; first in:",n,Lines[n].delay*1000.,how==0?"evenly matched":how==1?"father pulls hard":"one does nothing",int(ends[0].size()),longest); for(int e:ends[0]) std::printf(" %d",e); std::printf("; %d helpers at most; seen %.3f m off on average, %.2f at most\n",help,mean,worst);
        Check(ends[0].size()>=2,"it ends, and begins again",double(ends[0].size())); Check(ends[0].size()==ends[1].size() && ends[0]==ends[1],"the same on both screens"); Check(longest<30.,"soon",longest); Check(low[0]<-.15 && low[1]<-.15,"and both of them end in the mud",low[0],low[1]); Check(mean<.15,"both see the same",mean);
    }
}

static void Baan()
{
    Where1="baan"; Yard w(2,Lines[1],7u); w.Run(4.); Goes(w,0,Weide::Baan,0); w.Run(.6); Goes(w,1,Weide::Baan,1); w.Run(.5); Check(On(w,0,Weide::Baan) && On(w,1,Weide::Baan),"both on a lane"); double hold[2]={};
    std::mt19937 dice{4}; for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { Weide& m=k.g->spel.Play().weide; Lane& l=m.lanes[size_t(1+m.Place(m.me))]; k.c=Control(); if(l.phase==Lane::Ready) { if(hold[i]<=0.) { hold[i]=now+.6+.001*(dice()%900); m.aimX=(int(dice()%200)-100)*.0005; } k.c.up=now<hold[i]?1.:0.; } else { hold[i]=0.; k.c.steer=std::sin(now*2.); } };
    std::map<int,unsigned> fell[2][2]; w.each=[&] { for(int i=0;i<2;i++) for(int l=0;l<2;l++) { Lane& a=M(w,i).lanes[size_t(1+l)]; if(a.phase==Lane::Shows) fell[i][l][a.turn]=a.down; } }; w.Run(120.); w.each={};
    int all=0,same=0,down=0; for(int l=0;l<2;l++) for(const auto& [turn,mask]:fell[0][l]) { all++; same+=fell[1][l].count(turn) && fell[1][l][turn]==mask; down+=Bits(mask); }
    std::printf("baan: %d balls on two lanes in 120 s, %d the same on both screens, %.1f pins each, %d clean\n",all,same,down/double(std::max(1,all)),M(w,0).lanes[1].strikes+M(w,0).lanes[2].strikes); Check(all>18,"it goes quickly",all); Check(same>=all-1,"the same pins",same,all);
}

// Without anybody else: a child of the town plays along, and everything works.
static void Alone()
{
    for(int t=1;t<Weide::Toys;t++) for(int side=0;side<2;side++) {
        Where1="alone"; Game g; g.SetActiveForTest(Foot); Control c; const auto f=Weide::Spot(Stuk(t),side); Pose p; p.x=f.x; p.y=f.y; p.z=Weide::Ground; p.yaw=f.yaw; g.fleet[Foot]=p; g.airborne=false; Weide& m=g.spel.Play().weide; for(int i=0;i<60*31;i++) g.Step(c,1./60.);      /* it has stood empty for a while */ c.use=true; g.Step(c,1./60.); Check(m.me.on==t,"he gets on",t,side); c.use=false;
        std::mt19937 dice{uint32_t(t*2+side)}; double town=0.,jump=0.; int wins=0; Pose was=g.Player(); int turn=m.turns[t]; double most=0.;
        for(double s=0.;s<90.;s+=1./60.) { c=Control(); c.up=std::fmod(s,3.)<1.4?1.:0.; c.jump=dice()%9==0; c.steer=std::sin(s); m.aimX=t==Weide::Plons?.115:0.; m.aimY=t==Weide::Plons?.035:0.; g.Step(c,1./60.); if(m.Who(Stuk(t),1-m.Place(m.me))==Weide::Town) town+=1./60.; const Pose& q=g.Player(); if(m.turns[t]==turn) jump=std::max(jump,std::hypot(q.x-was.x,q.y-was.y)); turn=m.turns[t]; was=q; most=std::max(most,q.z-3.); Check(m.me.on==t && std::isfinite(q.x+q.y+q.z),"he stays on it",t); }
        wins=m.wins+(t==Weide::Baan?m.lanes[size_t(1+m.Place(m.me))].throws/4:0); c=Control(); c.use=true; g.Step(c,1./60.); Check(m.me.on==Weide::None && !g.spel.busy && !g.Hauled(),"and gets off",t); c.use=false; for(int i=0;i<60;i++) g.Step(c,1./60.); const Pose& q=g.Player(); Check(std::hypot(q.x-f.x,q.y-f.y)<60. && std::abs(q.z-3.)<.4,"on the grass",q.z,t);
        std::printf("alone, toy %d place %d: %d moments to cheer about in 90 s, a child of the town %.0f s, up to %.1f m high, at most %.2f m in a picture, %d changes\n",t,side,wins,town,most,jump,m.turns[t]); Check(t==Weide::Baan || town>70.,"somebody plays along",t,town); Check(wins>0,"it is fun alone",t,side); Check(jump<.6,"nothing jumps",jump,t);
    }
}

// One of them goes home, opens a menu or walks away at any moment: the other one plays on.
static int Plezier(const Weide& m) { return m.wins+m.lanes[0].throws+m.tub.n+m.board.n; }
static void Away()
{
    for(int t=1;t<Weide::Baan;t++) for(int how=0;how<3;how++) for(int who=0;who<2;who++) {
        Where1="away"; Yard w(2,Lines[1],uint32_t(500+t*9+how*3+who)); w.Run(4.); Goes(w,0,Stuk(t),0); w.Run(.6); Goes(w,1,Stuk(t),1); w.Run(.5); Check(On(w,0,Stuk(t)) && On(w,1,Stuk(t)),"both on it",t);
        for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&](Yard::Kid& k,double now) { k.c=Control(); k.c.up=std::fmod(now,3.)<1.3?1.:0.; k.c.jump=int(now*60.)%11==0; }; w.Run(7.+who*3.7); const int stays=1-who; int had=0;
        if(how==0) { w.kids[size_t(who)]->does={}; w.kids[size_t(who)]->c=Control(); w.Press(who); Check(M(w,who).me.on==Weide::None,"he is off",t); } else if(how==1) w.kids[size_t(who)]->link->Leave(); else w.kids[size_t(who)]->menu=true;
        had=Plezier(M(w,stays)); const auto before=w.G(stays).Player(); (void)before; w.Run(45.); Check(On(w,stays,Stuk(t)),"the other one still plays",t,how); if(how<2) { Check(M(w,stays).Who(Stuk(t),1-M(w,stays).Place(M(w,stays).me))==Weide::Town,"with a child of the town",t,how); Check(Plezier(M(w,stays))>had,"and has fun",t,how); }
        const Pose& q=w.G(stays).Player(); Check(std::isfinite(q.x+q.y+q.z),"somewhere"); w.kids[size_t(stays)]->does={}; w.kids[size_t(stays)]->c=Control(); w.Press(stays); Check(!w.G(stays).spel.busy,"he may stop as well",t,how);
    }
    std::printf("away: done\n");
}

// Two robots on the whole meadow, on and off, pressing whatever they like.
// The swing: pushed at the right moment it goes over the top, he lets go and lands in something soft, and they change places. Is it the same swing on both screens?
static void Schommel(int n)
{
    Where1="zwaai"; Yard w(2,Lines[n],uint32_t(700+n)); w.Run(4.); std::mt19937 dice{uint32_t(n+5)}; double plan[2]={1e9,1e9},rides[2]={0.,0.}; for(int i=0;i<2;i++) { const auto f=Weide::Spot(Weide::Zwaai,i); w.Stand(i,f.x,f.y,f.yaw); }
    double off=0.,worst=0.,top=0.,jump=0.,when=0.; long seen=0; double over=-1.,began=0.; int zones[3]={}; int was[2]={-1,-1}; double last[2][2][3]={}; bool had=false; double jumped=0.,near2=99.,near2at=0.; int who=0; char tells[320]={};
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) {
        Weide& m=k.g->spel.Play().weide; k.c=Control(); if(m.me.on==Weide::None) { k.c.use=now>15.+i; return; }
        if(m.Place(m.me)==1) { rides[i]=0.; const double r=m.Ripe(); if(plan[i]>1e8 && r==0.) plan[i]=now+.001*double(dice()%180); if(now>plan[i]) { k.c.jump=true; plan[i]=1e9; } if(r!=0.) plan[i]=1e9; }
        else { if(m.swing.loops>m.swing.sat && rides[i]==0.) rides[i]=now+.5+.001*double(dice()%2500); if(rides[i]>0. && now>rides[i] && !m.swing.away) { k.c.jump=true; rides[i]=now+3.; } if(m.swing.away) rides[i]=0.; } };
    w.each=[&] { const Weide &a=M(w,0),&b=M(w,1); if(began<=0. && a.me.on==Weide::Zwaai && b.me.on==Weide::Zwaai) began=w.now; if(began<=0.) return; if(over<0. && a.swing.loops) over=w.now-began;
        double d=a.swing.Angle()-b.swing.Angle(); while(d>3.14159) d-=6.28319; while(d<-3.14159) d+=6.28319; if(!a.swing.away && !b.swing.away) { off+=std::abs(d); seen++; if(std::abs(d)>worst) { worst=std::abs(d); when=w.now; } }
        if(a.swing.away && was[0]!=a.swing.leaps) { was[0]=a.swing.leaps; zones[a.Leaps().zone]++; }
        // While the one flies and walks back, the other runs along and back as well: never through each other.
        for(int i=0;i<2;i++) { const Weide& m=M(w,i); const double s=m.now-m.swing.t; if(!m.swing.away || s<.3 || s>m.Ends()) continue; const auto p=m.Seat(Weide::Zwaai,0),q=m.Seat(Weide::Zwaai,1); const double d2=std::sqrt((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y)+(p.z-q.z)*(p.z-q.z)); if(d2<near2) { near2=d2; near2at=s; } }
        for(int i=0;i<2;i++) for(int kid=0;kid<2;kid++) { const auto p=M(w,i).Seat(Weide::Zwaai,kid^(M(w,i).turns[Weide::Zwaai]&1)); auto* at=last[i][kid]; const double go=std::sqrt((p.x-at[0])*(p.x-at[0])+(p.y-at[1])*(p.y-at[1])+(p.z-at[2])*(p.z-at[2])); if(had && go>jump) { jump=go; jumped=w.now; who=i*2+kid;  const auto& q=M(w,i).swing; std::snprintf(tells,sizeof(tells),"screen %d, kid %d, away %d, %.2f s since, ends %.2f, kind %d, angle %.2f, pushed %.2f ago, swept %.2f ago; from %.2f %.2f %.2f to %.2f %.2f %.2f",i,kid^(M(w,i).turns[Weide::Zwaai]&1),int(q.away),M(w,i).now-q.t,M(w,i).Ends(),q.kind,q.Angle(),M(w,i).now-q.pushed,M(w,i).now-q.swept,at[0],at[1],at[2],p.x,p.y,p.z); } at[0]=p.x; at[1]=p.y; at[2]=p.z; top=std::max(top,p.z); } had=true; };
    w.Run(150.); w.each={}; const Weide &a=M(w,0),&b=M(w,1);
    std::printf("zwaai %d (%3.0f ms): over the top after %.0f s; %d and %d pushes, %d and %d times round, %d and %d leaps (small hay %d, heap %d, cushion %d), %d and %d changes; %.3f rad apart on average, %.2f at most (%.1f s); at most %.2f m in a picture (%.1f s, %d); up to %.1f m\n",n,Lines[n].delay*1000.,over,a.swing.pushes,b.swing.pushes,a.swing.loops,b.swing.loops,a.swing.leaps,b.swing.leaps,zones[0],zones[1],zones[2],a.turns[Weide::Zwaai],b.turns[Weide::Zwaai],off/double(std::max(1l,seen)),worst,when,jump,jumped,who,top);
    Check(over>4. && over<40.,"over the top within half a minute",over); Check(a.swing.leaps>=3 && a.swing.leaps==b.swing.leaps,"the same leaps",a.swing.leaps,b.swing.leaps); Check(a.turns[Weide::Zwaai]==b.turns[Weide::Zwaai],"the same places",a.turns[Weide::Zwaai],b.turns[Weide::Zwaai]); Check(off/double(std::max(1l,seen))<.06,"the same swing",off/double(std::max(1l,seen))); if(jump>.6) std::printf("  %s\n",tells); Check(jump<.6,"nobody jumps",jump); Check(top<Weide::Ground+15.,"not into the clouds",top); std::printf("  nearest to each other during a leap: %.2f m, %.1f s after letting go\n",near2,near2at); Check(near2>.7,"they do not walk through each other",near2,near2at);
}

// Two in one cow: each taps his own half. One of them taps lazily for a while, so that it gets long and thin and he has to be pulled along.
static void Koe(int n)
{
    Where1="koe"; Yard w(2,Lines[n],uint32_t(800+n)); w.Run(4.); std::mt19937 dice{uint32_t(n+9)}; double next[2]={}; for(int i=0;i<2;i++) { const auto f=Weide::Spot(Weide::Koe,i); w.Stand(i,f.x,f.y,f.yaw); }
    double off=0.,worst=0.,when=0.,jump=0.,jumped=0.,began=-1.,longest=0.,thin=0.,fat=9.,sheep=0.,falls[2]={}; long seen=0; int phase[2]={-1,-1},runs=0,who=0; double last[2][2][2]={}; bool had=false; int lastTurn[2]={};
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { Weide& m=k.g->spel.Play().weide; k.c=Control(); if(m.me.on==Weide::None) { k.c.use=now>15.+i; return; }
        const bool lazy=i && std::fmod(now,23.)<4.; if(now>next[i]) { next[i]=now+(lazy?.9:.20+.0006*double(dice()%200)); k.c.jump=true; } k.c.up=std::fmod(now,7.)<.2?1.:0.; };
    w.each=[&] { const Weide &a=M(w,0),&b=M(w,1); const auto &p=a.cow,&q=b.cow;
        for(int i=0;i<2;i++) { const auto& r=M(w,i).cow; if(int(r.phase)!=phase[i]) { if(r.phase==Weide::Cow::Runs && !i) { began=w.now; runs++; } if(r.phase==Weide::Cow::Falls) { falls[i]=w.now; if(!i && began>0.) longest=std::max(longest,w.now-began); } phase[i]=r.phase; } }
        if(p.phase==Weide::Cow::Runs && q.phase==Weide::Cow::Runs) { for(int h=0;h<2;h++) { const double d=std::abs(p.x[h]-q.x[h]); off+=d; seen++; if(d>worst) { worst=d; when=w.now; } } const double g=p.x[0]-p.x[1]; thin=std::max(thin,g); fat=std::min(fat,g); sheep=std::max(sheep,std::abs(p.sheep-q.sheep)); }
        for(int i=0;i<2;i++) for(int h=0;h<2;h++) { double x=0.,y=0.,z=0.,way=0.; M(w,i).CowAt(h,x,y,z,way); auto* at=last[i][h]; const bool turned=M(w,i).turns[Weide::Koe]!=lastTurn[i]; const double go=std::hypot(x-at[0],y-at[1]); if(had && !turned && go>jump) { jump=go; jumped=w.now; who=i*2+h; } at[0]=x; at[1]=y; if(h) lastTurn[i]=M(w,i).turns[Weide::Koe]; } had=true; };
    w.Run(150.); w.each={}; const Weide &a=M(w,0),&b=M(w,1);
    if(std::getenv("KIJK")) std::printf("  taps %d %d, he sees %d %d; tapped %.2f, stepped %.2f, now %.2f\n",a.me.taps,b.me.taps,b.mates[size_t(w.Slot(0))].taps,a.mates[size_t(w.Slot(1))].taps,a.cow.tapped,a.cow.stepped,a.now);
    std::printf("koe %d (%3.0f ms): %d runs of %.0f s at most, %d and %d changes; %d and %d steps together, %d times thin, %d times fat (%.2f to %.2f m); sheep flat %d and %d times; halves %.3f m apart on average, %.2f at most (%.1f s), sheep %.2f; falls %.2f s apart; at most %.2f m in a picture (%.1f s, %d)\n",n,Lines[n].delay*1000.,runs,longest,a.turns[Weide::Koe],b.turns[Weide::Koe],a.cow.inStep,b.cow.inStep,a.cow.stretches,a.cow.bumps,fat,thin,a.cow.tumbles,b.cow.tumbles,off/double(std::max(1l,seen)),worst,when,sheep,std::abs(falls[0]-falls[1]),jump,jumped,who);
    Check(runs>=4,"a run every half minute",runs); Check(longest<40.,"it ends by itself",longest); Check(a.turns[Weide::Koe]==b.turns[Weide::Koe] && a.turns[Weide::Koe]>=3,"they change places together",a.turns[Weide::Koe],b.turns[Weide::Koe]); Check(off/double(std::max(1l,seen))<.35,"the same cow",off/double(std::max(1l,seen))); Check(thin<Weide::CowLong+Weide::CowMost+.6,"not torn in two",thin); Check(jump<.6,"nobody jumps",jump); Check(sheep<1.5,"the same sheep",sheep); Check(a.cow.inStep>3,"now and then in step",a.cow.inStep);
}

static void Robots(int n)
{
    Where1="robots"; Yard w(2,Lines[n],uint32_t(900+n)); w.Run(4.); std::mt19937 dice{uint32_t(n+21)}; struct Mind { double next=0.; Stuk want=Weide::Reus; double hold=0.,press=1e9; } mind[2]; int gets=0,both=0; std::array<int,Weide::Toys> each{}; double clash=0.,longest=0.;
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) {
        Mind& a=mind[i]; Weide& m=k.g->spel.Play().weide; k.c=Control();
        if(m.me.on==Weide::None) { if(a.next>now+100.) a.next=now+1.; if(now>a.next) { const Stuk his=M(w,1-i).me.on; a.want=his!=Weide::None && dice()%4?his:Stuk(1+dice()%(Weide::Toys-1)); const auto f=Weide::Spot(a.want,int(dice()%2)); w.Stand(i,f.x,f.y,f.yaw); a.next=now+1.5; a.press=now+.1; } if(now>a.press) { k.c.use=true; a.press=1e9; } return; }
        if(a.next<now+100.) { a.next=now+1000.+20.+dice()%50; gets++; each[size_t(m.me.on)]++; } if(now+1000.>a.next && dice()%200==0) { k.c.use=true; a.next=now+1.; }
        if(dice()%50==0) a.hold=now+.001*(dice()%2000); k.c.up=now<a.hold?1.:0.; k.c.jump=dice()%12==0; k.c.steer=std::sin(now*1.7+i); if(dice()%30==0) { m.aimX=(int(dice()%400)-200)*.001; m.aimY=(int(dice()%200)-100)*.001; } if(dice()%4000==0) k.c.reset=true; if(dice()%6000==0) k.g->Teleport(-650.,60.,0.);
    };
    w.each=[&] { for(int i=0;i<2;i++) { const Pose& p=w.G(i).Player(); if(!(std::isfinite(p.x+p.y+p.z) && p.z>1.5 && p.z<22.)) Check(false,"he is somewhere",p.z,M(w,i).me.on); } Weide &a=M(w,0),&b=M(w,1); const bool same=a.me.on==b.me.on && a.me.on!=Weide::None; if(same) both++; if(same && a.Place(a.me)==b.Place(b.me)) clash+=.004; else clash=0.; longest=std::max(longest,clash); };
    w.Run(400.); w.each={}; std::printf("robots %d: %d times on a toy, %.0f s together; at most %.2f s two on one place; each toy",n,gets,both*.004,longest); for(int i=1;i<Weide::Toys;i++) std::printf(" %d",each[size_t(i)]); std::printf("; %d and %d moments to cheer about\n",M(w,0).wins,M(w,1).wins);
    Check(gets>12,"they play a lot",gets); Check(both*.004>60.,"and together",both*.004); Check(longest<1.,"never two on one place",longest);
}

// The child of tin that sits beside him in the films (IslandSpelRobot.h): two of those get on by themselves and really play.
static void Tin()
{
    SpelLampen balls[2];      // and with all seven toys done there is a party (IslandSpelLampen.h)
    for(int t=1;t<Weide::Toys;t++) {
        Where1="tin"; Yard w(2,Lines[1],uint32_t(300+t)); w.Run(12.); SpelRobot robots[2]; const double start=w.now; double both=0.; int laughs=0;
        for(int i=0;i<2;i++) { robots[i].wants=t; robots[i].side=i; robots[i].from=.6+2.4*i; robots[i].luck=uint32_t(11+97*i); w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { k.c=Control(); robots[i].Step(*k.g,k.c,now-start,1./60.); }; }
        w.each=[&] { if(both<=0. && On(w,0,Stuk(t)) && On(w,1,Stuk(t))) both=w.now-start; }; for(int i=0;i<2;i++) w.G(i).spel.Play().gate=balls[i]; w.Run(40.); w.each={}; for(int i=0;i<2;i++) balls[i]=w.G(i).spel.Play().gate; for(int i=0;i<2;i++) Check(t<Weide::Koe?balls[i].lit==t && !balls[i].feasts:balls[i].lit>=t && balls[i].feasts==1,"a ball for the gate from every toy, and the party at the seventh",t,balls[i].lit);
        const Weide& m=M(w,0); laughs=m.wins+m.lanes[0].throws+m.lanes[1].throws+m.lanes[2].throws+m.tub.n+m.board.n+m.swing.pushes+m.cow.tumbles+m.rope.heaves+m.rope.n*2;
        std::printf("tin, toy %d: both on it after %.1f s; %d things happened in 40 s\n",t,both,laughs); Check(both>0. && both<6.,"both get on",t,both); Check(laughs>1,"and they play",t,laughs); if(t==Weide::Baan) Check(m.lanes[1].throws>1 && m.lanes[2].throws>1,"each on his own lane",m.lanes[1].throws,m.lanes[2].throws);
    }
    // Whoever stays on the cow has the first ball of the next round when the party is over: never more than that one.
    const Weide nobody; for(int i=0;i<2;i++) { SpelLampen& b=balls[i]; for(int k=0;k<4000;k++) b.Step(nobody,.004); Check(b.feasts==1 && !b.Feasts() && b.lit<=8 && b.on==(b.lit==8?1<<Weide::Koe:0),"one party, and it begins again",b.lit,b.on); }
}

// One gate for both: what the one gets hangs with the other as well, though they play something else; the party is at the same moment, once, also for whoever comes later.
static void Poort()
{
    for(int n=0;n<3;n++) {
        Where1="poort"; Yard w(3,Lines[n],uint32_t(1200+n)); const auto gate=[&](int i) -> SpelLampen& { return w.G(i).spel.Play().gate; }; w.Run(4.);
        for(int i=0;i<2;i++) M(w,i).board.n=40; Goes(w,0,Weide::Wip,0); w.Run(4.); Check(!gate(0).on,"no ball for the jumps of somebody else",gate(0).on); w.Press(0);
        gate(0).Gets(1<<Weide::Reus|1<<Weide::Koe); gate(1).Gets(1<<Weide::Trek|1<<Weide::Koe); w.Run(2.); const int both=1<<Weide::Reus|1<<Weide::Koe|1<<Weide::Trek; for(int i=0;i<3;i++) Check(gate(i).on==both,"the same balls hang with everybody",gate(i).on,both);
        gate(2).Gets(1<<Weide::Baan|1<<Weide::Zwaai|1<<Weide::Plons); w.Run(2.); double began[3]={-1.,-1.,-1.}; w.each=[&] { for(int i=0;i<3;i++) if(began[i]<0. && gate(i).feasts) began[i]=w.now; };
        gate(1).Gets(1<<Weide::Wip); w.Run(4.); double late=0.; for(int i=0;i<3;i++) { Check(gate(i).feasts==1,"the party is for everybody",i,gate(i).feasts); late=std::max(late,std::abs(began[i]-began[1])); }
        w.Run(40.); w.each={}; for(int i=0;i<3;i++) Check(gate(i).feasts==1 && !gate(i).on && !gate(i).Feasts(),"once, and then the gate is empty",gate(i).feasts,gate(i).on);
        gate(0).Gets(1<<Weide::Koe); w.Run(2.); for(int i=0;i<3;i++) Check(gate(i).on==1<<Weide::Koe && gate(i).feasts==1,"and it begins again",i,gate(i).on);
        std::printf("poort %d (%3.0f ms): the party began %.2f s apart at most\n",n,Lines[n].delay*1000.,late); Check(late<.8,"at the same moment",late);
    }
}

int main(int count,char** words)
{
    const auto on=[&](const std::string& name) { if(count<2) return true; for(int i=1;i<count;i++) if(name==words[i]) return true; return false; };
    for(int n=0;n<3;n++) { const std::string k=std::to_string(n); if(on("kegel"+k)) Kegel(n); if(on("wip"+k)) Wip(n); if(on("plons"+k)) Plons(n); if(on("koe"+k)) Koe(n); if(on("trek"+k)) Trek(n); if(on("zwaai"+k)) Schommel(n); if(on("robots"+k)) Robots(n); }
    if(on("worpen")) for(uint32_t other=100;other<=600;other+=100) Kegel(2,other);       // a ball that comes to rest against a lying pin is rare: more throws over the slow line
    if(on("baan")) Baan(); if(on("alone")) Alone(); if(on("away")) Away(); if(on("tin")) Tin(); if(on("vader")) Vader(); if(on("poort")) Poort();
    if(Bad) { std::printf("%d FAILED\n",Bad); return 1; }
    std::printf("PASS weide\n"); return 0;
}
