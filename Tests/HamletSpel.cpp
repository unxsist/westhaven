// The toys on the squares of the hamlets (IslandHamletSpel.h), engine-free: does each answer at once, does what he played come back by itself, do two together get more, does the
// seesaw throw him, do the bounces grow, does every horn get its answer, and is nothing ever stuck, silent or wild? Exit code 1 when not.
#include "IslandHamletSpel.h"
#include "IslandSim.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <random>
using namespace island::hamlet;
namespace
{
int bad=0;
void say(bool wrong,const char* what,int toy) { if(!wrong) return; bad++; if(bad<40) std::printf("FAIL %s (toy %d, kind %d at %.1f %.1f)\n",what,toy,int(Plays()[size_t(toy)].kind),Plays()[size_t(toy)].x,Plays()[size_t(toy)].y); }
struct Child { Hand h; double floor=0.; };
// He falls, stands and is thrown as in the game: 16 m/s², one step of a sixtieth.
void Fall(Child& c,double dt,double launch,double ground) { if(launch>0.) { c.h.vz=launch; c.h.z+=.02; } else c.h.vz-=16.*dt; c.h.z+=c.h.vz*dt; if(c.h.z<=ground && c.h.vz<=0.) { c.h.z=ground; c.h.vz=0.; } }
}
int main()
{
    const auto all=Plays(); std::map<int,int> kinds; for(const Play& p:all) kinds[int(p.kind)]++;
    std::printf("%zu toys:",all.size()); for(const auto& [k,n]:kinds) std::printf(" %d:%d",k,n); std::printf("\n");
    constexpr double dt=1./60.; std::vector<Event> out; double up,tx,ty; double highest=0.,lowest=99.,ball=0.;
    for(int i=0;i<int(all.size());i++) {
        const Play& p=all[size_t(i)]; const double c=std::cos(p.yaw),n=std::sin(p.yaw);
        // The key: an answer in the same step.
        if(p.kind!=Toy::Swing) {
            Playground g; Child a; double sx=p.x+c*.6,sy=p.y+n*.6; if(p.kind==Toy::Horn) { sx=p.x-c*2.45*p.size; sy=p.y-n*2.45*p.size; } else if(p.kind==Toy::Shell) { sx=p.x-c*1.6; sy=p.y-n*1.6; } else if(p.kind==Toy::Gong) { sx=p.x+c*.9; sy=p.y+n*.9; } else if(p.kind==Toy::Seesaw) { sx=p.x+c*2.15; sy=p.y+n*2.15; }
            a.h={sx,sy,p.z+TopOf(p),0.,0.,0.,false,true,0}; for(int k=0;k<40;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); }
            out.clear(); a.h.press=true; g.Step(dt,{&a.h,1},out,up,tx,ty); a.h.press=false; say(out.empty(),"the key does nothing",i); say(g.told.size()!=1,"the key is not told to the others",i);
            if(!g.told.empty() && p.kind!=Toy::Jar && p.kind!=Toy::Key) say(all[size_t(g.told[0])].kind!=p.kind,"the key reaches another kind",i);
            // Gongs and horns are answered from the other side.
            if(p.kind==Toy::Gong || p.kind==Toy::Horn || p.kind==Toy::Shell) { bool back=false; int others=0; for(const Play& q:all) others+=q.group==p.group && q.kind==p.kind; for(int k=0;k<600;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); for(const Event& e:out) back|=e.alone && e.toy!=i; } say(others>1 && !back,"nobody answers",i); }
            if(p.kind==Toy::Seesaw) { double v=0.; for(int k=0;k<150;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); v=std::max(v,up); } say(v<9.,"the melon does not throw him",i); highest=std::max(highest,v*v/32.); lowest=std::min(lowest,v*v/32.);
                Playground w; Hand two[2]; two[0]={p.x+c*2.15,p.y+n*2.15,p.z,0,0,0,false,true,0}; two[1]={p.x-c*2.15,p.y-n*2.15,p.z+3.,0,0,-6.,false,true,3}; w.Step(dt,{two,1},out,up,tx,ty); two[1].z=p.z+.6; out.clear(); w.Step(dt,two,out,up,tx,ty); bool both=false; for(const Event& e:out) both|=e.what==Says::Together; say(up<9. || !both,"a friend who jumps on the other end does not throw him",i); }
        }
        // Jumping on it: every bounce higher, never above seven metres.
        if(p.kind==Toy::Drum || p.kind==Toy::Mushroom || p.kind==Toy::Jelly) {
            Playground g; Child a; const double top=p.z+TopOf(p); a.h={p.x,p.y,top+1.,0,0,0,false,true,0}; double peak=0.,first=0.,last=0.; int bounces=0; out.clear();
            for(int k=0;k<1200;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); if(up>0.) { if(bounces==1) first=peak; last=std::max(last,peak); peak=0.; bounces++; } Fall(a,dt,up,top); peak=std::max(peak,a.h.z-top); }
            say(bounces<6,"does not keep bouncing",i); say(last<first*1.3,"bounces do not grow",i); say(last>7.,"throws him too high",i); ball=std::max(ball,last);
            // Walking against a tall one.
            if(TopOf(p)>.55) { Playground w; Child b; b.h={p.x-(WideOf(p)+.45),p.y,p.z,2.2,0.,0.,false,true,0}; bool tossed=false; double best=0.; for(int k=0;k<60;k++) { out.clear(); w.Step(dt,{&b.h,1},out,up,tx,ty); if(up>0. && !tossed) { tossed=true; best=up*up/32.; } } say(!tossed || best<TopOf(p)+.2,"does not take him up",i); }
        }
    }
    // A tune: past every toy of a group that sounds by itself. It must come back with the same toys in the same order.
    std::map<int,std::vector<int>> tuned; for(int i=0;i<int(all.size());i++) { const Toy k=all[size_t(i)].kind; if(k==Toy::Drum || k==Toy::Mushroom || k==Toy::Jelly || k==Toy::Buoy || k==Toy::Ice || k==Toy::Tulip || k==Toy::Wheel || k==Toy::Jar || k==Toy::Key) tuned[all[size_t(i)].group].push_back(i); }
    int tunes=0;
    for(const auto& [group,toys]:tuned) { if(toys.size()<3) { std::printf("note: group %d has only %zu toys\n",group,toys.size()); continue; }
        Playground g; Child a; std::vector<int> mine,theirs; const size_t many=std::min<size_t>(6,toys.size());
        for(size_t t=0;t<many;t++) { const Play& p=all[size_t(toys[t])]; a.h={p.x,p.y,p.z+TopOf(p)+.02,2.4,.3,0.,true,true,0}; for(int k=0;k<30;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); a.h.press=false; for(const Event& e:out) if(e.what==Says::Tone && e.own) mine.push_back(e.toy); a.h.x+=200.; a.h.x-=200.; } a.h.z+=30.; for(int k=0;k<4;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); } }
        double wait=-1.; const double from=g.now; for(int k=0;k<900;k++) { out.clear(); g.Step(dt,{&a.h,1},out,up,tx,ty); for(const Event& e:out) if(e.what==Says::Echo) { if(wait<0.) wait=g.now-from; theirs.push_back(e.toy); } }
        if(mine.size()>8) mine.erase(mine.begin(),mine.end()-8);                      // it keeps the last eight
        tunes++; say(mine.size()<3,"no tune can be played",toys[0]); say(theirs!=mine,"the tune does not come back as he played it",toys[0]); say(wait>2.5,"the tune comes back too late",toys[0]);
        // Two of them, each on another toy at the same moment.
        Playground w; const Play& p=all[size_t(toys[0])]; const Play& q=all[size_t(toys[1])]; Hand two[2]; two[0]={p.x,p.y,p.z+TopOf(p),2.4,0,0,true,true,0}; two[1]={q.x,q.y,q.z+TopOf(q),2.4,.2,0,false,true,1}; out.clear(); w.Heard(toys[1],1); w.Step(dt,two,out,up,tx,ty); w.Step(dt,two,out,up,tx,ty); bool both=false; for(const Event& e:out) both|=e.what==Says::Together; say(!both,"two together get nothing more",toys[0]);
    }
    // An hour of four children who run about, jump and press as they like: nothing may run wild.
    std::mt19937 dice(7); std::uniform_real_distribution<double> r(0.,1.); size_t events=0,alone=0; double most=0.;
    for(int round=0;round<24;round++) {
        const Play& p=all[size_t(dice()%all.size())]; Playground g; Child c[4]; for(int k=0;k<4;k++) c[k].h={p.x+r(dice)*8.-4.,p.y+r(dice)*8.-4.,p.z,0,0,0,false,true,k};
        for(int k=0;k<9000;k++) { Hand hands[4]; for(int j=0;j<4;j++) { Child& a=c[j]; if(dice()%70==0) { const double w=r(dice)*6.28,s=r(dice)*6.; a.h.vx=std::cos(w)*s; a.h.vy=std::sin(w)*s; } a.h.x+=a.h.vx*dt; a.h.y+=a.h.vy*dt; if(std::hypot(a.h.x-p.x,a.h.y-p.y)>12.) { a.h.vx=(p.x-a.h.x)*.3; a.h.vy=(p.y-a.h.y)*.3; } a.h.press=dice()%50==0; if(a.h.press && j) { const int t=g.Within(a.h.x,a.h.y,a.h.z); if(t>=0) g.Heard(t,j); } hands[j]=a.h; }
            out.clear(); g.Step(dt,hands,out,up,tx,ty); g.told.clear(); for(const Event& e:out) { events++; alone+=e.alone; } most=std::max(most,up);
            double floor=p.z; for(const Play& q:all) if(q.group==p.group && std::hypot(q.x-c[0].h.x,q.y-c[0].h.y)<WideOf(q)) floor=std::max(floor,q.z+TopOf(q)); Fall(c[0],dt,up,floor); for(int j=1;j<4;j++) Fall(c[j],dt,dice()%200==0?6.:0.,p.z);
            for(int i=0;i<int(all.size());i++) if(all[size_t(i)].group==p.group) { const State& s=g.Of(i); if(!std::isfinite(s.squash+s.swing+s.spin+s.turn+s.glow+s.flow+s.tilt) || std::abs(s.spin)>80. || s.glow>1.5 || s.flow>1.7) { say(true,"runs wild",i); round=99; k=99999; break; } }
        } }
    std::printf("%d tunes come back; seesaw throws %.1f to %.1f m, the best bounce %.1f m; an hour of four children: %zu answers (%zu by themselves), most %.1f m/s\n%s\n",tunes,lowest,highest,ball,events,alone,most,bad?"BAD":"HAMLETSPEL OK");
    return bad?1:0;
}
