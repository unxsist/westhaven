// The people who live in the towns, picture by picture: how far each of them is with his day (made in IslandBurgersPlan.cpp), who waits at
// a zebra, who goes aside for whom, and who runs for the rain. No engine.
#include "IslandBurgers.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Pi=3.14159265358979323846;
double Round(double a) { a=std::fmod(a+Burgers::Day*.5,Burgers::Day); return (a<0.?a+Burgers::Day:a)-Burgers::Day*.5; }       // the short way round the day
double Soft(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
double Dice(uint32_t luck,uint32_t which) { uint32_t x=luck*2654435761u+which*40503u; x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x*(1./4294967296.); }
constexpr double Start=.7;                   // seconds to get going, and to stand still again
}

void Burgers::Take(std::shared_ptr<Plan> made)
{
    plan=std::move(made); leaves.clear(); walked.clear(); close.clear();
    if(plan) for(Group& g:plan->groups) { g.at=0.; g.leg=0; g.near=false; }
}

// Does he like to be outside? By day, when it is dry or he has an umbrella; a few stay up for ever.
bool Burgers::Wants(const Group& g,const See& see) const
{
    if(see.rain>.32 && !g.shelter) return false;
    const bool young=g.kin==Kin::Kids || g.kin==Kin::Child,owl=!young && Dice(g.luck,1)<.20;
    if(owl) return true;
    const double up=6.1+2.6*Dice(g.luck,2),down=young?18.6+1.6*Dice(g.luck,3):18.8+5.*Dice(g.luck,3);
    return see.hour>up && see.hour<down;
}

int Burgers::LegAt(const Group& g,double at) const
{
    int a=0,b=g.many-1;
    while(a<b) { const int m=(a+b+1)/2; if(plan->legs[size_t(g.legs+m)].from<=at) a=m; else b=m-1; }
    return a;
}

// How many metres of his way he has done: he gets going, walks on, and comes to a stop.
double Burgers::Along(const Leg& l,double at) const
{
    const double t=std::clamp(at-l.from,0.,l.to-l.from),d=std::max(.01,l.to-l.from),up=std::min(Start,d*.45),v=l.length/(d-up);
    return t<up?.5*v/up*t*t:t>d-up?l.length-.5*v/up*(d-t)*(d-t):v*(t-up*.5);
}

double Burgers::On(const Leg& l,double s,double& x,double& y,double& z,double& yaw,double& left,double& right) const
{
    // Looked up once; the other places are only a few steps from there.
    int here=l.first; for(int b=l.last;b-here>1;) { const int m=(here+b)/2; if(plan->tracks[size_t(m)].run<=s) here=m; else b=m; }
    const auto raw=[&](double at,double (&q)[5]) {
        at=std::clamp(at,0.,l.length);
        int a=here; while(a>l.first && plan->tracks[size_t(a)].run>at) a--;
        while(a<l.last-1 && plan->tracks[size_t(a+1)].run<=at) a++;
        const int b=std::min(a+1,l.last);
        const Track &p=plan->tracks[size_t(a)],&n=plan->tracks[size_t(b)];
        const double t=n.run>p.run?std::clamp((at-p.run)/double(n.run-p.run),0.,1.):0.;
        q[0]=p.x+(n.x-p.x)*t; q[1]=p.y+(n.y-p.y)*t; q[2]=p.z+(n.z-p.z)*t; q[3]=p.left+(n.left-p.left)*t; q[4]=p.right+(n.right-p.right)*t;
    };
    // Round the corners instead of on the spot.
    const double most=std::min({.9,s,l.length-s}),d=std::max(0.,most); double q[3][5];
    raw(s-d,q[0]); raw(s,q[1]); raw(s+d,q[2]);
    x=.25*q[0][0]+.5*q[1][0]+.25*q[2][0]; y=.25*q[0][1]+.5*q[1][1]+.25*q[2][1]; z=.25*q[0][2]+.5*q[1][2]+.25*q[2][2]; left=q[1][3]; right=q[1][4];
    double a[5],b[5]; raw(s-.8,a); raw(s+.8,b);
    const double on=std::hypot(b[0]-a[0],b[1]-a[1]),room=std::max(.05,std::min(s+.8,l.length)-std::max(0.,s-.8));
    if(on>.02) yaw=std::atan2(b[1]-a[1],b[0]-a[0]);
    return std::clamp(1.6*on/room-.4,0.,1.);              // 1 on a straight way, 0 where he turns right round: there nobody walks beside it
}

// Everybody of a group where he is at this moment of their day.
void Burgers::Place(Group& g,double dt,const See& see)
{
    const Leg& l=plan->legs[size_t(g.legs+g.leg)];
    for(int m=0;m<g.count;m++) {
        One& o=plan->all[size_t(g.first+m)]; const Seat& sit=l.seat[m];
        const double wasX=o.px,wasY=o.py; const bool was=o.seen;
        if(l.does!=Does::Walk) {
            o.does=l.does; o.runs=false; o.side=o.drift=0.; o.file=0.; o.brake=1.; o.on=sit.yaw; o.stairs=false; o.seen=l.does!=Does::In;
            const double k=dt>0. && was?1.-std::exp(-dt*7.):1.;
            o.x+=(sit.x-o.x)*k; o.y+=(sit.y-o.y)*k; o.z+=(sit.z-o.z)*k; o.yaw=sit.yaw; o.pace=0.; o.px=o.x; o.py=o.y;
            continue;
        }
        const Seat& from=plan->legs[size_t(g.legs+std::max(0,g.leg-1))].seat[m];
        const Does before=plan->legs[size_t(g.legs+std::max(0,g.leg-1))].does,after=plan->legs[size_t(g.legs+std::min(g.many-1,g.leg+1))].does;
        const double s=Along(l,g.at);
        // Beside each other, and one behind the other through a door.
        const double doors=std::min(before==Does::In?Soft((s-1.6)/2.6):1.,after==Does::In?Soft((l.length-s-1.6)/2.6):1.);
        double x,y,z,yaw=o.yaw,left,right;
        // And where there is no room for them beside each other, on time for it; not on the last steps to their chairs.
        const double close_=see.rain>.2 && g.shelter?.56:.74;                    // two under one umbrella
        if(g.count>1) {
            double tight=0.;
            if(s>1.5 && l.length-s>4.5) for(double on:{0.,2.}) { double at=o.yaw; On(l,s+on,x,y,z,at,left,right); tight=std::max(tight,std::clamp(((g.count-1)*close_-left-right-.1)/.35,0.,1.)); }
            o.file=dt>0. && was?o.file+std::clamp(tight-o.file,-.5*dt,.5*dt):tight;
        }
        const double file=std::max(1.-doors,o.file)*.95*m,own=std::clamp(s-file,0.,l.length);
        const double straight=On(l,own,x,y,z,yaw,left,right);
        const double c=std::cos(yaw),n=std::sin(yaw);
        // He keeps to the right, and goes aside for whoever comes.
        const double beside_=1.-o.file; double lane=g.count>1?(m-(g.count-1)*.5)*close_*beside_+.12+.22*o.file:.34;
        if(g.kin==Kin::Child && m==1) lane=(.12+close_-.14)*beside_+.34*o.file;
        double want=lane,low=-left-.05,high=right+.05; bool shut=false; o.brake=1.;
        if(dt>0. && std::abs(x-see.X())<75. && std::abs(y-see.Y())<75.) {
            // Everybody close by who can come in his way: how far ahead, how far beside the middle of his own way by the time he is there, and how much that matters by now.
            struct Body { double a,b,wide,now; }; Body round[14]; int many=0; double thin=0.; const bool single=left+right<.7 || o.file>.5;      // only room for one at a time
            const double mine=was?std::clamp(o.pace,.4,2.8):1.2,nominal=std::max(.3,l.length/std::max(.1,l.to-l.from));
            const auto meet=[&](double qx,double qy,double qz,double wide,const One* p) {
                if(std::abs(qz-z)>1.6 || many>=12) return;
                const double dx=qx-x,dy=qy-y,a=dx*c+dy*n,b=dy*c-dx*n;
                if(a<-1.3 || a>3.2 || std::abs(b)>2.8) return;
                const bool goes=p && p->does==Does::Walk && p->pace>.2,over=std::abs(b-o.side)<wide*.55; const double with=goes?std::cos(p->on-yaw):0.;
                if(with>.5 && a<1.7 && (single?std::abs(b-o.side)<1.3:over && a>-.45 && a<1.1)) {
                    // The same way: whoever is behind stays behind, as fast as the one ahead; where only one fits, all of a group go first. By the first of each group, or two couples wait for each other.
                    const One &first=plan->all[size_t(plan->groups[size_t(p->group)].first)],&own1=plan->all[size_t(g.first)]; const double lead=(first.x-own1.x)*(std::cos(first.on)+std::cos(own1.on))+(first.y-own1.y)*(std::sin(first.on)+std::sin(own1.on));      // for both the same, in a bend too
                    if(lead>.05 || (lead>-.05 && p->group<o.group)) o.brake=std::min(o.brake,std::max(.25,first.pace*(a<.7?.4:.95)/nominal));
                }
                if(a<-.45) return;
                double there=b;
                if(goes && std::abs(with)<.75) there+=std::clamp(std::min(p->pace,3.)*std::sin(p->on-yaw)*std::clamp(a/std::max(.3,mine-p->pace*with),0.,1.5),-1.,1.);
                round[many++]={a,there,wide,Soft((3.2-a)/1.7)*std::min(1.,1.+a/.45)};
                if(with<=.5) thin=std::max(thin,Soft((2.8-a)/1.2));
                if(!goes) shut|=over && a>-.1 && a<.75;
                else if(with<=.5) shut|=over && a>.45 && a<1.3 && p->group<o.group;              // one of the two lets the other go first
            };
            for(auto q=std::lower_bound(close.begin(),close.end(),x-3.3,[](const Near& a,double b) { return a.x<b; });q!=close.end() && q->x<x+3.3;++q) if(q->group!=o.group && std::abs(q->y-y)<3.3) meet(q->x,q->y,q->z,see.rain>.2?.96:.66,&plan->all[size_t(q->one)]);
            if(see.foot) meet(see.him.x,see.him.y,see.him.z,.85,nullptr);
            // Past each other in a narrow place he makes himself thin.
            if(left<.3) low-=.2*thin;
            if(right<.3) high+=.2*thin;
            if(many) {
                for(int k=0;k<g.count && many<14;k++) if(k!=m) { const One& mate=plan->all[size_t(g.first+k)]; const double dx=mate.x-x,dy=mate.y-y,a=std::abs(dx*c+dy*n); if(a<.8) round[many++]={a,dy*c-dx*n,.52,1.-a/.8}; }
                const auto costs=[&](double to) { double sum=.35*std::abs(to-lane)+.25*std::abs(to-o.side); for(int k=0;k<many;k++) if(const double in=1.-std::abs(round[k].b-to)/round[k].wide;in>0.) sum+=4.*round[k].now*in*in; return sum; };
                want=std::clamp(lane,low,high); double least=costs(want); const int steps=1+int((high-low)/.1);
                for(int k=0;k<=steps;k++) { const double to=low+(high-low)*k/steps,sum=costs(to); if(sum<least-1e-6) { least=sum; want=to; } }
            }
        }
        want=std::clamp(want,low,high)*doors;
        if(dt>0. && was) { o.drift+=std::clamp(std::clamp((want-o.side)*4.,-1.15,1.15)-o.drift,-5.*dt,5.*dt); o.side+=o.drift*dt; } else { o.side=want; o.drift=0.; }
        o.stuck=shut?o.stuck+dt:std::max(0.,o.stuck-dt*2.);
        // The last steps are to his own place, by where he sits down from; the way itself stays the way, only its end moves over to him.
        double beside=straight;
        const auto to=[&](const Seat& q,double far,const Track& end) {
            if(far>2.8) return;
            const double k=Soft((2.8-far)/2.2),e=Soft((.6-far)/.6);
            x+=(q.ax-end.x)*k+(q.x-q.ax)*e; y+=(q.ay-end.y)*k+(q.y-q.ay)*e; z+=(q.z-z)*(e>0.?e:0.); beside*=1.-k;
        };
        if(after!=Does::In) to(sit,l.length-s,plan->tracks[size_t(l.last)]);
        if(before!=Does::In && g.leg>0) to(from,s,plan->tracks[size_t(l.first)]);
        x-=n*o.side*beside; y+=c*o.side*beside;
        // On the outside of a corner he does not fly: he catches up.
        if(dt>0. && was) { const double far=std::hypot(x-wasX,y-wasY),most=std::max(2.9,1.7*std::max(1.,g.rate)*l.length/std::max(.1,l.to-l.from))*dt; if(far>most && far<2.5) { x=wasX+(x-wasX)*most/far; y=wasY+(y-wasY)*most/far; } }
        o.x=o.px=x; o.y=o.py=y; o.z=z; o.does=Does::Walk; o.seen=(before!=Does::In || own>.45) && (after!=Does::In || own<l.length-.45);
        o.pace=dt>0. && was?std::hypot(x-wasX,y-wasY)/dt:l.length/std::max(.1,l.to-l.from);
        // He looks where he goes; who only shuffles aside goes on looking ahead.
        o.on=yaw; o.yaw=dt>0. && was && o.pace>.35 && o.pace<6.?yaw+std::clamp(std::remainder(std::atan2(y-wasY,x-wasX)-yaw,2.*Pi),-.8,.8):yaw;
        o.runs=o.pace>1.95; o.stairs=false;
        if(g.rate<.12 && g.wait>0.) o.does=Does::Wait;
    }
}

// Does nobody see it when they are somewhere else all at once: behind his back, and not close to him.
bool Burgers::Hidden(const Group& g,const See& see) const
{
    const double c=std::cos(see.look),n=std::sin(see.look);
    for(int m=0;m<g.count;m++) if(const One& o=plan->all[size_t(g.first+m)];o.seen) {
        const double dx=o.x-see.X(),dy=o.y-see.Y(),far=std::hypot(dx,dy);
        if(far<14. || (far<Reach+40. && dx*c+dy*n>.3*far)) return false;
    }
    return true;
}

void Burgers::Step(double dt,const See& see)
{
    if(!plan || plan->groups.empty()) return;
    const double was=global; global=std::fmod(see.now,Day); if(global<0.) global+=Day;
    // The clock was put right (a friend came in: from now on both see the same people): who is not close by goes on where he is by that clock.
    const bool put=beat>0 && std::abs(Round(global-was-dt))>3.;
    beat++;
    close.clear(); walked.clear();
    for(Leaf& f:leaves) f.wanted=false;
    for(size_t i=0;i<plan->groups.size();i++) if(const Group& g=plan->groups[i];g.near) for(int m=0;m<g.count;m++) if(const One& o=plan->all[size_t(g.first+m)];o.seen && o.does!=Does::Sit && o.does!=Does::Chat) close.push_back({float(o.x),float(o.y),float(o.z),o.group,g.first+m});
    std::sort(close.begin(),close.end(),[](const Near& a,const Near& b) { return a.x<b.x; });
    const auto phase=[&](const Group& g) { double at=std::fmod(global-g.shift,Day); return at<0.?at+Day:at; };
    for(size_t i=0;i<plan->groups.size();i++) {
        Group& g=plan->groups[i]; One* mine=&plan->all[size_t(g.first)];
        const auto away=[&] { return std::max(std::abs(mine->x-see.X()),std::abs(mine->y-see.Y())); };
        const double due=phase(g);
        if(put && g.near && away()>45.) g.near=false;
        if(!g.near || dt<=0.) {
            g.owed=0.; g.door=-1;
            // Far away: he is on time, or at home when he does not want to be out.
            if(dt>0. && !put && (beat+int(i))%24) continue;
            g.leg=LegAt(g,due); g.at=due; g.rate=1.; g.wait=g.stayed=0.; g.crossing=-1;
            if(!Wants(g,see)) while(plan->legs[size_t(g.legs+g.leg)].does!=Does::In) { g.leg=g.leg>0?g.leg-1:g.many-1; g.at=plan->legs[size_t(g.legs+g.leg)].to-.01; }
            for(int m=0;m<g.count;m++) mine[m].seen=false;
            Place(g,0.,see);
            g.near=away()<Reach;
            continue;
        }
        if((beat+int(i))%24==0 && away()>Reach+25.) { g.near=false; continue; }
        const Leg* l=&plan->legs[size_t(g.legs+g.leg)];
        // The door opens for whoever comes through it.
        const auto open=[&](int spot) { g.door=spot; for(Leaf& f:leaves) if(f.spot==spot) { f.wanted=true; return; } leaves.push_back({spot,0.,true}); };
        if((beat+int(i))%2 && !l->runs && away()>75.) {
            for(int m=0;m<g.count;m++) if(One& o=mine[m];o.seen && !o.held && o.does==Does::Walk && o.pace<3.2) { o.x+=std::cos(o.yaw)*o.pace*dt; o.y+=std::sin(o.yaw)*o.pace*dt; }      // straight on
            g.owed+=dt; if(g.crossing>=0) walked.push_back(g.crossing); if(g.door>=0) open(g.door); continue; }
        const double step=dt+g.owed; g.owed=0.; g.door=-1;
        bool held=false; double stuck=0.,brake=1.; for(int m=0;m<g.count;m++) { held|=mine[m].held; stuck=std::max(stuck,mine[m].stuck); brake=std::min(brake,mine[m].brake); }
        const double late=Round(due-g.at); const bool out=Wants(g,see),wet=see.rain>.32 && (!g.shelter || (l->spot>=0 && plan->spots[size_t(l->spot)].sort==Sort::Bench && (l->does==Does::Sit || l->does==Does::Chat)));
        // Far from where the day that everybody shares has him (a friend came in): behind his back he goes there.
        if(std::abs(late)>20. && !held && step>0. && (beat+int(i))%12==0 && Hidden(g,see)) {
            const Group before=g; One own[3]; for(int m=0;m<std::min(3,g.count);m++) own[m]=mine[m];
            g.leg=LegAt(g,due); g.at=due; g.rate=1.; g.wait=g.stayed=0.; g.crossing=-1;
            if(!out) while(plan->legs[size_t(g.legs+g.leg)].does!=Does::In) { g.leg=g.leg>0?g.leg-1:g.many-1; g.at=plan->legs[size_t(g.legs+g.leg)].to-.01; }
            for(int m=0;m<g.count;m++) mine[m].seen=false;
            Place(g,0.,see); if(Hidden(g,see)) continue;
            g=before; for(int m=0;m<std::min(3,g.count);m++) mine[m]=own[m];
        }
        if(l->does==Does::In) {
            // Behind his door nobody sees him: he goes out again when his day says so.
            const int now=LegAt(g,due); const Leg& at=plan->legs[size_t(g.legs+now)];
            const int back=now>0?now-1:g.many-1;
            if(at.does==Does::In) { g.leg=now; g.at=due; }
            else if(out && plan->legs[size_t(g.legs+back)].does==Does::In && due-at.from<1.5) { g.leg=now; g.at=due; g.rate=0.; }
            else g.at=std::min(g.at,l->to-.01);
            g.stayed=0.; g.wait=0.; g.crossing=-1;
            Place(g,step,see); continue;
        }
        if(l->does!=Does::Walk) {
            g.stayed+=step; g.rate=0.;
            if(!held) {
                if(wet && g.stayed>.4+1.6*mine->luck) g.at=l->to;
                else if(late>0.) g.at=std::max(g.at+step,std::min(g.at+late,g.stayed>4.?l->to:g.at+step));
                else if(late>-90. && l->to-g.at<2.) {}                                  // too early: a little longer
                else g.at+=step;
            }
        } else {
            double to=late>4.?1.13:late<-4.?.93:1.;
            if(wet) to=std::max(1.,2.5*(l->to-l->from)/std::max(1.,l->length)*(.92+.2*mine->luck));
            if(held) to=0.; else if(stuck>.15 && stuck<1.3) to=.12;
            // At the kerb he looks, and once he goes the cars wait for him.
            const double s=Along(*l,g.at); bool on=false,waits=false;
            for(int k=0;k<l->overs;k++) {
                const Over& v=plan->crossings[size_t(l->over+k)];
                if(s<v.from-1.1 || s>v.to+.4) continue;
                if(g.crossing!=v.zebra && s<v.from+.3) {
                    const Zebra& zb=plan->zebras[size_t(v.zebra)]; bool safe=true;
                    for(int c=0;c<see.many && safe;c++) {
                        const Pose& p=see.cars[c]; const double dx=zb.x-p.x,dy=zb.y-p.y,far=std::hypot(dx,dy),speed=std::abs(p.speed);
                        if(far>60. || std::abs(p.z-zb.z)>5.) continue;
                        // Somebody who stands still ON the stripes is in the way: wait until he has gone (but not for ever).
                        if(speed<.7) { const double along=std::abs(dx*std::cos(zb.yaw)+dy*std::sin(zb.yaw)),across=std::abs(dy*std::cos(zb.yaw)-dx*std::sin(zb.yaw)); if(along<3.6 && across<zb.half+1. && g.wait<9.) safe=false; continue; }
                        const double cs=std::cos(p.yaw),sn=std::sin(p.yaw),ahead=dx*cs+dy*sn,beside=std::abs(dy*cs-dx*sn);
                        safe=far>11. && !(ahead>0. && ahead<7.+speed*.6+speed*speed/6. && beside<zb.half+3.);
                    }
                    if(safe && g.wait>.35) { g.crossing=v.zebra; g.wait=0.; } else { g.wait+=step; if(s>v.from-.35) { waits=true; to=0.; } else to=std::min(to,.75); }
                }
                on|=g.crossing==v.zebra;
            }
            if(on) { walked.push_back(g.crossing); if(!held) to=std::max(to,1.12); } else if(g.crossing>=0) g.crossing=-1;
            if(!waits && !on && s>0.) { bool any=false; for(int k=0;k<l->overs;k++) { const Over& v=plan->crossings[size_t(l->over+k)]; any|=s>v.from-1.2 && s<v.from+.3; } if(!any) g.wait=0.; }
            if(brake<1.) to=std::min(to,brake);
            g.rate+=std::clamp(to-g.rate,-(waits || held?5.:2.6)*step,1.7*step);
            g.at+=g.rate*step; g.stayed=0.;
            const Leg& before=plan->legs[size_t(g.legs+std::max(0,g.leg-1))];
            if(before.does==Does::In && s<2.5+.95*(g.count-1)) open(before.spot);
            if(l->length-s<2.9 && plan->legs[size_t(g.legs+std::min(g.many-1,g.leg+1))].does==Does::In) open(l->spot);
        }
        if(g.at>=l->to) {
            const double more=std::min(g.at-l->to,.1);
            if(++g.leg>=g.many) { g.leg=0; g.at=0.; } else g.at=plan->legs[size_t(g.legs+g.leg)].from+more;
            g.stayed=0.; g.wait=0.; if(plan->legs[size_t(g.legs+g.leg)].does==Does::Walk) g.rate=1.;      // Along() lets him begin gently
        }
        Place(g,step,see);
    }
    std::sort(walked.begin(),walked.end()); walked.erase(std::unique(walked.begin(),walked.end()),walked.end());
    for(Leaf& f:leaves) f.open=std::clamp(f.open+(f.wanted?2.4:-1.5)*dt,0.,1.);
    leaves.erase(std::remove_if(leaves.begin(),leaves.end(),[](const Leaf& f) { return !f.wanted && f.open<=0.; }),leaves.end());
}
}
