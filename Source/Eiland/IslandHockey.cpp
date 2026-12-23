#include "IslandHockey.h"
#include <algorithm>
#include <cmath>

namespace island
{
static double Clamp(double x,double low,double high) { return std::max(low,std::min(high,x)); }

double Hockey::Roll() { dice=dice*1664525u+1013904223u; return (dice>>8)/16777216.; }

void Hockey::Say(What w,int who,double hard) { if(count<8) heard[count++]={w,who,hard}; }

void Hockey::Home()
{
    for(int s=0;s<2;s++) { Side& a=side[s]; a.u=a.tu=(s?1.:-1.)*.78; a.v=a.tv=0.; a.vu=a.vv=0.; }
}

void Hockey::Sit(int which)
{
    if(which<0 || which>1 || side[which].who==Who::Far) return;
    const bool alone=side[1-which].who!=Who::Far;
    mine=which; at=0.; side[which].who=Who::Here;
    side[0].goals=side[1].goals=0; winner=-1; party=0.; since=9.;
    if(alone) serve=which;
    Home(); Drop(); wait=1.1;
}

void Hockey::Leave()
{
    if(mine>=0) side[mine].who=Who::Robot;
    mine=-1; at=0.; party=0.; winner=-1;
    side[0].goals=side[1].goals=0;
}

void Hockey::Arrives(int which)
{
    if(which<0 || which>1 || which==mine) return;
    side[which].who=Who::Far; side[which].heard=0.;
    side[0].goals=side[1].goals=0; winner=-1; party=0.; since=9.;
    serve=0; Home(); Drop(); wait=1.6;                                      // both screens begin with the same puck
}

void Hockey::Goes(int which) { if(which>=0 && which<2 && side[which].who==Who::Far) { side[which].who=Who::Robot; side[0].goals=side[1].goals=0; } }

void Hockey::Moves(int which,double bu,double bv)
{
    if(which<0 || which>1 || side[which].who!=Who::Far || !std::isfinite(bu+bv)) return;
    side[which].tu=bu; side[which].tv=bv; side[which].heard=0.;
}

void Hockey::Struck(int which,double pu,double pv,double pvu,double pvv)
{
    if(which<0 || which>1 || side[which].who!=Who::Far || !std::isfinite(pu+pv+pvu+pvv)) return;
    side[which].heard=0.; wait=0.;
    pu=Clamp(pu,-HalfL,HalfL); pv=Clamp(pv,-HalfW+Puck,HalfW-Puck);
    offU+=u-pu; offV+=v-pv; u=pu; v=pv; vu=Clamp(pvu,-6.,6.); vv=Clamp(pvv,-6.,6.);
}

void Hockey::Scored(int which) { if(which>=0 && which<2 && side[1-which].who==Who::Far) Goal(which); }

void Hockey::Drop()
{
    u=(serve?1.:-1.)*.30; v=0.; vu=vv=0.; spin=0.; offU=offV=0.; wait=.8;
}

void Hockey::Goal(int which)
{
    side[which].goals++; since=0.; serve=1-which;
    if(side[1-which].who==Who::Robot) skill=std::min(.95,skill+.085);        // he scored: it tries a little harder
    if(side[which].who==Who::Robot) skill=std::max(0.,skill-.26);           // it scored: a good deal less
    if(side[which].goals>=Enough) { winner=which; party=4.5; games++; if(which==mine) won++; Say(What::Won,which,1.); }
    else Say(What::Goal,which,1.);
    Drop(); wait=1.5;
}

// A bat goes to where it is wanted, not faster than a hand can.
void Hockey::Slide(int which,double wantU,double wantV,double fast,double sharp,double dt)
{
    Side& a=side[which]; const double s=which?1.:-1.;
    wantU=Clamp(wantU*s,Bat+.01,HalfL-Bat)*s; wantV=Clamp(wantV,-HalfW+Bat,HalfW-Bat);
    double du=(wantU-a.u)*sharp,dv=(wantV-a.v)*sharp; const double l=std::hypot(du,dv);
    if(l>fast) { du*=fast/l; dv*=fast/l; }
    const double k=1.-std::exp(-dt*26.);
    a.vu+=(du-a.vu)*k; a.vv+=(dv-a.vv)*k; a.u+=a.vu*dt; a.v+=a.vv*dt;
    if(a.u*s<Bat+.01 || a.u*s>HalfL-Bat) { a.u=Clamp(a.u*s,Bat+.01,HalfL-Bat)*s; a.vu=0.; }
    if(std::abs(a.v)>HalfW-Bat) { a.v=Clamp(a.v,-HalfW+Bat,HalfW-Bat); a.vv=0.; }
}

// The robot. It looks a few times a second where the puck goes, and it is slower and less sure the less skill it has.
void Hockey::Robot(int which,double dt)
{
    const double tired=Tired(),fit=skill*(1.-tired);
    const Side& a=side[which]; const double s=which?1.:-1.,pu=u*s,pvu=vu*s;    // seen from its own end: + is towards itself
    think-=dt;
    if(think<=0.) { think=.62-.47*fit; aim=(Roll()-.5)*(.95-.87*fit); }
    double wantU=.80,wantV=v*(.2+.4*fit)+aim;
    if(wait>0. || winner>=0) wantV=0.;
    else if(pu>0.) {
        if(pvu>.5) { const double t=Clamp((.80-pu)/pvu,0.,.6); wantV=v+vv*t+aim; }                       // it comes: stand in its way
        else { wantU=pu+.10; wantV=v+aim*.6; if(pu+.02<a.u*s && std::abs(a.v-v)<.10) wantU=pu-.10; }     // it lies here: behind it, and hit
        if(pu>a.u*s-.02) { wantU=std::min(HalfL,pu+.16); wantV=v+(std::abs(a.v-v)<.13?(a.v>v?.2:-.2):0.); }  // it is past: round it
    }
    if(tired>0.) wantV+=(.30*(a.v<0.?-1.:1.)-wantV)*tired;                     // and it leans beside its goal instead of before it (see Move)
    Slide(which,wantU*s,wantV,.26+1.9*fit,4.+7.*fit,dt);
}

void Hockey::Move(double dt)
{
    if(wait>0. || winner>=0) return;
    const double slow=std::exp(-dt*.22); vu*=slow; vv*=slow; spin*=slow;
    u+=vu*dt; v+=vv*dt; turn+=spin*dt;
    if(std::abs(v)>HalfW-Puck) { v=std::copysign(HalfW-Puck,v); if(v*vv>0.) { Say(What::Wall,0,std::abs(vv)); spin+=vu*3.*(v>0.?1.:-1.); vv*=-.9; } }
    if(std::abs(u)>HalfL-Puck && std::abs(v)>Mouth-Puck*.6) { u=std::copysign(HalfL-Puck,u); if(u*vu>0.) { Say(What::Wall,0,std::abs(vu)); vu*=-.9; } }
    else if(std::abs(u)>HalfL+Puck) {
        const int behind=u>0.?1:0;                                          // whose goal it is
        if(side[behind].who==Who::Far) { u=std::copysign(HalfL+Puck,u); vu=vv=0.; }          // that is for him to say
        else { if(behind==mine) told=true; Goal(1-behind); }
        return;
    }
    if(loose>0.) loose-=dt;
    pinned=std::max(0.,pinned-dt*.5);
    for(int s=0;s<2 && loose<=0.;s++) {
        const Side& a=side[s]; double dx=u-a.u,dy=v-a.v; const double d=std::hypot(dx,dy);
        if(d>=Bat+Puck) continue;
        // Nobody pushes it into his own goal: going back, a hand lifts the bat over the puck.
        if(dx*(s?-1.:1.)<-.25*(Bat+Puck) && a.vu*(s?-1.:1.)<.25) { side[s].lift=1.; continue; }
        if(d<1.e-5) { dx=s?-1.:1.; dy=0.; } else { dx/=d; dy/=d; }
        u=a.u+dx*(Bat+Puck); v=a.v+dy*(Bat+Puck);
        const double into=(vu-a.vu)*dx+(vv-a.vv)*dy;
        if(into<0.) {
            vu-=1.85*into*dx; vv-=1.85*into*dy; spin+=((a.vu-vu)*dy-(a.vv-vv)*dx)*4.;
            // A rally without an end is no fun for a young child: after three quarters of a minute his shots bend to where the robot is not.
            const double kind=s==mine && side[1-s].who==Who::Robot?Tired():0.,way=s?-1.:1.;
            if(kind>0. && vu*way>.2) vv+=(((side[1-s].v>0.?-.11:.11)-v)*vu*way/std::max(.2,HalfL-u*way)-vv)*kind;
            if(-into>.12) { Say(What::Bat,s,-into); if(s==mine) told=true; }
        }
        // Held against the side it cannot go anywhere: it slips out from under the bat, back into the game.
        const bool edge=std::abs(v)>HalfW-Puck-1.e-9 || (std::abs(u)>HalfL-Puck-1.e-9 && std::abs(v)>Mouth-Puck*.6);
        if(std::abs(v)>HalfW-Puck) v=std::copysign(HalfW-Puck,v);
        if(std::abs(u)>HalfL-Puck && std::abs(v)>Mouth-Puck*.6) u=std::copysign(HalfL-Puck,u);
        if(edge && (pinned+=dt*1.5)>.22) { pinned=0.; loose=.30; vu=(s?-1.:1.)*1.5; vv=(v>0.?-1.:1.)*.7; Say(What::Bat,s,.8); if(s==mine) told=true; }
    }
    const bool his=mine>=0 && side[1-mine].who==Who::Robot && vu*(mine?1.:-1.)>0.;        // what the robot sends him comes slower
    const double l=std::hypot(vu,vv),most=his?1.45+1.1*skill:2.6;           // no faster than he can follow
    if(l>most) { vu*=most/l; vv*=most/l; }
}

void Hockey::Step(double along,double across,double dt)
{
    count=0; told=false;
    if(!Busy()) return;
    since+=dt; if(mine>=0) at+=dt;
    if(party>0.) { party-=dt; if(party<=0.) { party=0.; winner=-1; side[0].goals=side[1].goals=0; Drop(); wait=1.; Say(What::Serve,serve,0.); } }
    else if(wait>0.) { wait-=dt; if(wait<=0.) { wait=0.; Say(What::Serve,serve,0.); } }
    // It lies behind somebody on the other screen: he says whether that was a goal. When he says nothing, it was one.
    if(std::abs(u)>=HalfL+Puck-1.e-6 && wait<=0. && winner<0) { verdict+=dt; if(verdict>1.2) { verdict=0.; Goal(u>0.?0:1); } } else verdict=0.;
    for(int s=0;s<2;s++) {
        Side& a=side[s]; const double sign=s?-1.:1.;
        a.lift*=std::exp(-dt*9.);
        if(a.who==Who::Robot) Robot(s,dt);
        else if(a.who==Who::Far) { a.heard+=dt; Slide(s,a.tu,a.tv,3.4,14.,dt); if(a.heard>4.) Goes(s); }
        else {
            // His own hand. Away from him is towards the other end; to his right is +v for side 0.
            const double k=1.-std::exp(-dt*13.),fast=1.75;
            double wu=along*fast*sign,wv=across*fast*sign;
            // A little help: without a key across, the bat drifts to where the puck will pass.
            const double pu=u*-sign,pvu=vu*-sign;                           // + is towards himself
            if(std::abs(across)<.2 && wait<=0. && pu>-.5 && pvu>.15) { const double t=Clamp((std::abs(a.u)-pu)/pvu,0.,.8); wv=Clamp((v+vv*t-a.v)*5.,-.8,.8); }
            a.vu+=(wu-a.vu)*k; a.vv+=(wv-a.vv)*k; a.u+=a.vu*dt; a.v+=a.vv*dt;
            const double in=a.u*-sign;
            if(in<Bat+.01 || in>HalfL-Bat) { a.u=Clamp(in,Bat+.01,HalfL-Bat)*-sign; a.vu=0.; }
            if(std::abs(a.v)>HalfW-Bat) { a.v=Clamp(a.v,-HalfW+Bat,HalfW-Bat); a.vv=0.; }
        }
    }
    const int parts=std::max(1,int(std::ceil(dt*240.))); for(int i=0;i<parts;i++) Move(dt/parts);
    // The puck never dies: where nobody hits it, the air blows it to the end of a person.
    if(wait<=0. && winner<0 && std::hypot(vu,vv)<.22) { const double to=mine==1 || (mine<0 && side[1].who==Who::Far)?1.:-1.; vu+=(std::abs(u)<.16?to*.6:-(u>0.?1.:-1.)*.05)*dt; vv+=-v*.3*dt; }
    const double fade=std::exp(-dt*11.); offU*=fade; offV*=fade;
}
}
