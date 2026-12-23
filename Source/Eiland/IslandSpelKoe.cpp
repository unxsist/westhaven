// Two of them in one cow. See IslandSpelWeide.h. Everybody runs with his own half: every tap is a step. In between is a cow of rubber: is
// the front too fast then it gets long and thin and pulls the back along, comes the back too soon then it bumps and gives the front a push.
// So together they always come in, and in step it goes much faster. Beside them runs a sheep with two children of the town in it.
// Each reckons his own half, at once on his own screen; the lowest number there says when it begins and ends, and where the sheep is.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Pi=3.14159265358979323846;
double Soft(double a,double b,double t) { const double k=std::clamp((t-a)/(b-a),0.,1.); return k*k*(3.-2.*k); }
}
double Weide::Hurdle(int i) { return 7.+7.5*i; }
double Weide::Lasts(Cow::Phase p) { return p==Cow::Counts?2.2:p==Cow::Falls?5.2:p==Cow::Back?3.2:1.e9; }

// Over the bales and through the puddle: how high this half is above the grass.
double Weide::Hops(double x)
{
    double z=0.; for(int i=0;i<Hurdles;i++) { const double d=(x-Hurdle(i))/.95; if(std::abs(d)<1.) z=std::max(z,.62*(1.-d*d)); } return z;
}

void Weide::Koeit(Control& c,double dt)
{
    auto& r=cow; double s=now-r.since; const bool boss=Mine(Koe); const int mine=me.on==Koe?Place(me):-1;
    if(mine>=0) {
        me.c=std::max(0.,me.c-dt*5.); if(c.jump) { me.taps++; me.c=1.; if(r.phase==Cow::Runs) { r.drive[mine]=std::min(1.45,r.drive[mine]+.30); if(std::abs(now-r.stepped)<.17) { r.inStep++; r.together=now; } } }
        me.holds=c.up>.5; if(me.holds && !r.held && now-r.called[mine]>.7) { me.b=std::fmod(me.b+1.,16.); r.called[mine]=now; r.calls[mine]++; } r.held=me.holds;      // the front moos, and the back ... well
    }
    // How the other one taps: his steps come over the line with his place.
    for(int p=0;p<2;p++) {
        const Kid* k=p==mine?nullptr:Of(Who(Koe,p)); if(!k) { r.heard[p]=-1; continue; }
        const int n=(k->taps-r.seen[p])&255; r.seen[p]=k->taps&255;
        if(n>0 && n<9) { r.stepped=now; if(mine>=0 && now-r.tapped<.17) { r.inStep++; r.together=now; } }
        const int call=int(std::lround(k->b)); if(call!=r.heard[p]) { if(r.heard[p]>=0) { r.called[p]=now; r.calls[p]++; } r.heard[p]=call; }
    }
    if(mine>=0 && c.jump) r.tapped=now;

    // ---- Both halves. His own is his; the one of a child of the town belongs to whoever decides; that of a friend goes on as it went.
    for(int p=0;p<2;p++) {
        const int who=Who(Koe,p); const bool here=p==mine || (who==Town && boss); r.drive[p]*=std::exp(-dt*1.55);
        if(r.phase==Cow::Waits || r.phase==Cow::Counts) { const double at=p?-CowLong:0.; r.x[p]+=std::clamp((at-r.x[p])*std::min(1.,dt*6.),-9.*dt,9.*dt); r.v[p]=0.; if(r.phase==Cow::Waits) r.drive[p]=0.; continue; }
        if(r.phase!=Cow::Runs) continue;
        if(who==Town && boss) { const double his=r.drive[1-p]; r.drive[p]+=(std::clamp(his+.10*std::sin(now*2.1+p)+(p?-.02:.06),.45,1.35)-r.drive[p])*std::min(1.,dt*4.); }       // he keeps up with him, more or less
        const double stretch=r.x[0]-r.x[1]-CowLong; double wants=.25+4.3*std::min(1.2,r.drive[p])+(now-r.together<.5?1.1:0.);
        for(int i=0;i<Hurdles;i++) if(r.x[p]>Hurdle(i)-1.2 && r.x[p]<Hurdle(i)) wants=std::max(.9,wants*.72);                  // a climb
        if(r.x[p]>PuddleX-1.3 && r.x[p]<PuddleX+1.3) wants*=.70;
        if(here) {
            const double rubber=stretch>0.?3.2*stretch+2.*std::max(0.,stretch-1.):24.*stretch; r.v[p]+=((wants-r.v[p])*4.2+(p?rubber:-rubber))*dt; r.v[p]=std::clamp(r.v[p],-1.,7.);
        }
        r.x[p]+=r.v[p]*dt;
        if(here) { if(p) r.x[1]=std::clamp(r.x[1],r.x[0]-CowLong-CowMost,r.x[0]-CowLeast); else r.x[0]=std::clamp(r.x[0],r.x[1]+CowLeast,r.x[1]+CowLong+CowMost); r.x[p]=std::min(r.x[p],CowRun+1.); }
    }
    // Long and thin, or short and fat: only when it changes there is a sound.
    const double gap=r.x[0]-r.x[1]-CowLong; const int state=gap>.70?1:gap<-.18?-1:std::abs(gap)<.12?0:r.state;
    if(state!=r.state) { if(r.phase==Cow::Runs) { if(state>0) r.stretches++; else if(state<0) r.bumps++; } r.state=state; }

    // ---- The sheep beside them: always near, and now and then it lies flat. On every screen a little its own; where it really is, says who decides.
    const double mid=.5*(r.x[0]+r.x[1]);
    if(r.phase==Cow::Runs) {
        // It keeps close to them, and at the very end it looks round: nobody comes in before the cow.
        const double lead=r.sheep-mid,last=r.sheep>CowRun-5. && lead>-.4?.45:1.; const double wants=s<.25?0.:std::clamp((2.9+.5*std::sin(now*.9)-(lead-.6)*1.1)*last,.5,5.4)*(now<r.flat?0.:1.);
        if(boss && now>r.flat+3.4 && lead>.9 && s>4. && r.sheep<CowRun-4.) { r.flat=now+1.3; r.tumbles++; urgent[Koe]=true; }
        r.sheepV+=(wants-r.sheepV)*std::min(1.,dt*4.); r.sheep=std::min(CowRun-.6,r.sheep+r.sheepV*dt); r.fellSheep=r.sheep;
    } else if(r.phase==Cow::Falls) r.sheep=r.fellSheep+(CowRun+1.7-r.fellSheep)*Soft(.2,1.6,s);
    else if(r.phase==Cow::Back) r.sheep=CowRun+1.7+(-.5-CowRun-1.7)*Soft(.10,Lasts(Cow::Back)-.05,s);
    else r.sheep+=std::clamp((-.5-r.sheep)*std::min(1.,dt*6.),-9.*dt,9.*dt);

    // ---- When it begins, and when it is over.
    const auto next=[&](Cow::Phase p) { r.phase=p; r.since=now; r.n++; urgent[Koe]=true; if(p==Cow::Runs) { r.sheepV=0.; r.flat=-9.; } };
    if(boss) switch(r.phase) {
    case Cow::Waits: if(!Both(Koe)) r.since=now; else if(s>1.1) next(Cow::Counts); break;
    case Cow::Counts: if(!Both(Koe)) next(Cow::Waits); else if(s>Lasts(Cow::Counts)) next(Cow::Runs); break;
    case Cow::Runs: if(!Both(Koe)) next(Cow::Waits); else if((r.x[0]>=CowRun && r.x[1]>=CowRun-CowLong-CowMost) || s>60.) next(Cow::Falls); break;
    default: break;
    }
    s=now-r.since;
    // Falling apart, and running home: that goes by the clock, for both at the same moment. And then the back is the front.
    if(r.phase==Cow::Falls) Tumbles();
    if(r.phase==Cow::Falls && s>=Lasts(Cow::Falls)) { r.phase=Cow::Back; r.since+=Lasts(Cow::Falls); r.n++; }
    else if(r.phase==Cow::Back && s>=Lasts(Cow::Back)) { r.phase=Cow::Waits; r.since+=Lasts(Cow::Back); r.n++; r.x[0]=0.; r.x[1]=-CowLong; r.v[0]=r.v[1]=r.drive[0]=r.drive[1]=0.; turns[Koe]++; swaps++; if(me.on==Koe) { me.a=me.b=me.c=0.; aimX=aimY=0.; } r.heard[0]=r.heard[1]=-1; }
    if(Boss(Koe)==Nobody && (r.phase==Cow::Runs || r.phase==Cow::Counts)) { r.phase=Cow::Waits; r.since=now; }
}

// They are in the hay: from here it goes by the clock.
void Weide::Tumbles()
{
    auto& r=cow; if(r.cheered==r.n) return; r.cheered=r.n; r.fellX[0]=std::max(CowRun-1.,r.x[0]); r.fellX[1]=std::clamp(r.x[1],r.fellX[0]-CowLong-CowMost,r.fellX[0]-CowLeast); wins++; if(me.on==Koe) me.joy=2.5;
}

// Where a half is: along the track, aside, above the grass; and which way he looks.
void Weide::CowAt(int p,double& x,double& y,double& z,double& way) const
{
    const auto& r=cow; const double s=now-r.since; y=way=0.; z=r.lift[p]; x=r.x[p]+r.slip[p];
    if(r.phase==Cow::Runs) z+=Hops(x);
    else if(r.phase==Cow::Falls) {
        // Over the line it stops all at once: the front dives into the hay, the back over it, and there they sit.
        const double t0=p?.16:0.,t1=t0+.62,k=Soft(t0,t1,s),to=CowRun+(p?3.1:2.0); x=r.slip[p]+r.fellX[p]+(to-r.fellX[p])*k; y=(p?.55:-.45)*k; z+=(p?1.5:.8)*4.*k*(1.-k)*.6+.30*k;
    } else if(r.phase==Cow::Back) { const double k=Soft(.15,Lasts(Cow::Back)-.15,s),from=CowRun+(p?3.1:2.0),to=p?0.:-CowLong; x=r.slip[p]+from+(to-from)*k; y=(p?.55:-.45)*(1.-k)+(p?1.9:1.2)*std::sin(Pi*k); z+=.30*(1.-Soft(0.,.12,k)); way=Pi*Soft(0.,.06,k)*(1.-Soft(.94,1.,k)); }
}

void Weide::TellsCow(Bag& b) const
{
    const auto& r=cow; const int p=Place(me); b.Two(uint32_t(r.n)).Byte(uint32_t(r.phase)|uint32_t(p)<<3|uint32_t(Mine(Koe))<<4).Four(uint32_t(int64_t(std::llround(r.since*1000.)))).Fix(r.x[p],.001,2).Fix(r.v[p],.001,2);
    if(Mine(Koe)) { b.Fix(r.sheep,.001,2).Fix(std::clamp(r.flat-now,-9.,9.),.001,2); const int o=1-p; b.Byte(uint32_t(Who(Koe,o)==Town)); if(Who(Koe,o)==Town) b.Fix(r.x[o],.001,2).Fix(r.v[o],.001,2); }
}
void Weide::HearsCow(Unbag& b,int who,double at)
{
    const int n=int(b.Two()); const uint32_t f=b.Byte(); const int32_t d=int32_t(b.Four()-uint32_t(int64_t(std::llround(now*1000.)))); const double since=now+std::clamp(d*.001,-900.,900.); double x[2]={},v[2]={}; bool has[2]={}; const int p=int(f>>3&1u);
    x[p]=b.Fix(.001,2); v[p]=b.Fix(.001,2); has[p]=true; const bool leads=f>>4&1u; double sheep=0.,flat=-9.; if(leads) { sheep=b.Fix(.001,2); flat=b.Fix(.001,2); if(b.Byte()) { x[1-p]=b.Fix(.001,2); v[1-p]=b.Fix(.001,2); has[1-p]=true; } }
    if(!b.End() || (f&7u)>Cow::Back) return;
    auto& r=cow; const auto phase=Cow::Phase(f&7u); const int ahead=int(int16_t(uint16_t(n-r.n))); const double late=std::clamp(now-at,0.,.3);
    if(leads && Boss(Koe)==who && (ahead>0 || (ahead==0 && phase!=r.phase))) {
        // It began a moment ago over there: from where they are seen here they go evenly to where they should be by now.
        double was[2][2]; for(int q=0;q<2;q++) { double y=0.,way=0.; CowAt(q,was[q][0],y,was[q][1],way); }
        r.n=n; r.phase=phase; r.since=since; if(phase==Cow::Runs) { r.sheepV=0.; r.flat=-9.; } if(phase==Cow::Falls) Tumbles();
        for(int q=0;q<2;q++) { double px=0.,y=0.,pz=0.,way=0.; r.slip[q]=r.lift[q]=0.; CowAt(q,px,y,pz,way); if(std::abs(was[q][0]-px)<4.) { r.slip[q]=was[q][0]-px; r.lift[q]=was[q][1]-pz; } }
    }
    if(r.phase!=phase) return;
    if(phase==Cow::Runs) for(int q=0;q<2;q++) if(has[q] && !(me.on==Koe && Place(me)==q)) {
        // He goes there evenly: at most a fifth faster or slower than he runs.
        const double there=std::clamp(x[q]+v[q]*late,-3.,CowRun+1.),off=there-r.x[q]; r.v[q]=v[q]; if(std::abs(off)>2.5) { r.slip[q]=std::clamp(r.x[q]+r.slip[q]-there,-4.,4.); r.x[q]=there; } else { r.x[q]+=off; r.slip[q]=std::clamp(r.slip[q]-off,-4.,4.); }
    }
    if(leads) { if(phase==Cow::Runs) r.fellSheep=r.sheep+=std::clamp(sheep+r.sheepV*late-r.sheep,-.25,.25); if(flat>0. && now>r.flat+.5) r.tumbles++; if(flat>-8.9) r.flat=now+flat-late; }
}
}
