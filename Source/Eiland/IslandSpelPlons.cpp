// The plank over the water: one sits on it and is very sure of himself, the other throws at the target beside it. See IslandSpelWeide.h.
// Where the target will be is known beforehand, so the throw is decided the moment the ball leaves his hand: the other screen hears it while
// the ball is still in the air, and the splash comes at the same moment for both.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
void Weide::Disc(double t,double& y,double& z) const
{
    // The more often he has fallen in, the harder it tries to get away.
    const int k=tub.dunks%PlonsRound; const double wide=k==0?0.:k==1?.55:.8,fast=k==2?2.1:1.5; y=DiscY+wide*(.5+.5*std::sin(t*fast)); z=DiscZ+(k==2?.35*std::sin(t*1.7+1.):0.);
}

void Weide::Plonst(Control& c,double dt)
{
    const int sitter=Who(Plons,0),thrower=Who(Plons,1); const bool boss=Mine(Plons); auto& b=tub;
    // The splash.
    if(b.hits && now>=b.t0+b.flies && b.fell<b.t0) { b.fell=b.t0+b.flies; b.dunks++; wins++; if(me.on==Plons) me.joy=2.2; }
    // Three times, and then the other one may sit there.
    if(b.dunks>=PlonsRound && Fell()>=FellLong) { b.dunks=0; b.misses=0; turns[Plons]++; swaps++; b.next=now+1.; if(me.on==Plons) { aimX=aimY=0.; me.a=me.b=0.; me.holds=false; } }
    if(me.on!=Plons && thrower==Nobody && sitter==Nobody) { if(Fell()>30. && b.dunks) b.dunks=0; return; }
    const bool dry=Fell()>2.7;
    if(thrower==Self || (thrower==Town && boss)) {
        const bool town=thrower==Town; const uint32_t dice=uint32_t(b.n)*2654435761u>>12; bool goes=false; double py=0.,pz=0.;
        if(!town) {
            // Where his hand points: from the picture through the middle to the plane of the target.
            const double yaw=std::atan2(.45-.5,PlonsFar+2.6)+aimX,pitch=std::atan2(1.75-2.2,PlonsFar+2.6)+aimY; py=.5+std::tan(std::clamp(yaw,-.6,.6))*(PlonsFar+2.6); pz=2.2+std::tan(std::clamp(pitch,-.4,.5))*(PlonsFar+2.6)/std::max(.3,std::cos(yaw));
            me.a=aimX; me.b=aimY; goes=c.jump && now>b.next && dry; if(c.jump) me.taps++;
        } else if(now>b.next && dry && Fell()>4.4) {
            goes=true; double y=0.,z=0.; Disc(now+.6,y,z); const bool good=dice%5u<2u || b.misses>3; const double off=good?0.:.75+.6*double(dice>>4&15u)/15.,a=double(dice>>8&15u)*.42; py=y+off*std::cos(a); pz=std::max(.7,z+off*std::sin(a));
        }
        if(goes) {
            b.n++; b.t0=now; b.flies=.6; double y=0.,z=0.; Disc(now+b.flies,y,z); const double miss=std::hypot(py-y,pz-z),reach=DiscR+.12+.10*std::min(b.misses,5);
            b.hits=miss<reach; if(b.hits) { py=y; pz=z; b.misses=0; } else b.misses++;
            b.py=py; b.pz=std::max(.12,pz); b.next=now+(town?2.3+1.3*double(dice&15u)/15.:.55); urgent[Plons]=true;
        }
    }
    // He up there is not helpless: he has a water pistol.
    if(sitter==Self) { const bool can=Fell()>FellLong || Fell()<0.; me.holds=can && c.up>.5; me.a=aimX; me.b=aimY; if(me.holds) b.squirts++; }
    const Kid* up=Of(sitter); const bool squirts=up?up->holds:sitter==Town && std::fmod(now,11.)<1.5 && Fell()>FellLong,aims=up?std::abs(up->a)<.13 && std::abs(up->b)<.2:std::fmod(now,22.)<11.;
    if(squirts && aims && thrower!=Nobody) { b.wet=std::min(1.,b.wet+dt*1.6); if(thrower==Town && boss) b.next=std::max(b.next,now+.9); } else b.wet=std::max(0.,b.wet-dt*.35);
}
}
