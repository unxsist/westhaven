// His dog comes along to the stars: in the seat beside him in the rocket, floating after him through the station with its paws going as if it swims, behind him on
// the sledge, and over the moon in leaps; on the other seat of the little plane ZOEF when no friend sits there, and in the tube of the wind hall. A part of Pet (IslandPet.h), like AtFair; no engine types. It wears a helmet of glass (IslandPetShow.cpp).
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace { double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); } double Round(double a) { return std::remainder(a,6.283185307179586); } }

bool Pet::AtSpace(Game& g,double dt)
{
    const Spaceport& s=g.space; const Ruimte& r=g.ruimte; const Pose& he=g.fleet[Foot];
    const Zwaai& z5=g.werf.zwaai; const bool zoef=g.werf.on==Werf::Zoef && !z5.Other(1-z5.place) && (aloft==5 || std::hypot(x-he.x,y-he.y)<40.);
    const Windhal& w6=g.werf.wind; const bool blown=g.werf.on==Werf::Blown && (aloft==6 || (std::hypot(x-he.x,y-he.y)<12. && w6.shot<0.));
    const bool up=zoef || blown || s.aboard || s.trip==Spaceport::Floating || s.trip==Spaceport::Returning;
    if(!up) {
        if(!aloft) return false;
        // Out of the capsule on the cushion, or down with him on its own little parachute.
        const double beside=aloft==6?1.5708:0.; aloft=0; where=Where::Walking; x=he.x-1.2*std::cos(he.yaw+beside); y=he.y-1.2*std::sin(he.yaw+beside); z=he.z+.4;      // behind him in the wind hall stands the glass ride=-1; pitch=bank=0.; unseen=false;
        Leave(g); happy=8.; Speak(3,1.35); return false;
    }
    if(!aloft) {
        if(!on || !met || where==Where::Home) return false;
        doing=Doing::Nothing; carry=ball=ride=-1; at=-1; stroking=0.; lost=stuck=0.; speed=vz=pitch=bank=0.; chute=false; opened=0.; nextBark=4.; happy=5.; inside=false; swims=false; Speak(2,1.25);
    }
    where=Where::Walking; doing=Doing::Nothing; strokable=false; nextBark-=dt;
    const uint8_t was=aloft; aloft=zoef?5:blown?6:s.trip!=Spaceport::Floating?1:r.rides?4:r.walks?3:2;
    if(aloft!=was) { roam=0.; if(aloft==2 || aloft==3) if(was!=2 && was!=3) { x=he.x-1.4*std::cos(he.yaw+.7); y=he.y-1.4*std::sin(he.yaw+.7); z=aloft==3?Ruimte::Moon(x,y):he.z; driftX=s.vx; driftY=s.vy; vz=s.vz; yaw=he.yaw; } if(was) { Speak(1,1.3); happy=3.; } }
    unseen=false; mood.happy=happy>0.?1.:.3; mood.wag=1.; roam+=dt;
    if(aloft==5) {
        // In the little plane: ears in the wind, flat in its seat while the world turns over, and a bark for every trick that is over.
        const double k=z5.Flies()?z5.Tricky(z5.t):0.; x=he.x; y=he.y; z=he.z; yaw=he.yaw; speed=vz=0.; mood.sit=1.; mood.pant=.8; mood.head=.75*k; mood.alert=1.-k; mood.happy=1.;
        if(tricked && k<.2) { happy=4.; Speak(3,1.35); } tricked=k>.8 || (tricked && k>=.2);
        if(nextBark<0.) { nextBark=7.+6.*Rand(); Speak(1,1.3); }
        return true;
    }
    if(aloft==6) {
        // In the wind: in through the glass door with him, and then it swims round him with its ears flat back. When he turns over, it does so too, a moment later; and it goes out of the roof with him.
        using W=Windhal; const W::V& h=w6.at; const double a=roam*.55+.6*std::sin(roam*.37),gx=W::CX+1.95*std::cos(a),gy=W::CY+1.95*std::sin(a),low=W::Net+.35,gz=std::clamp(h.z-.35+.55*std::sin(roam*.9),low,W::Floor+W::High_-1.4);
        speed=0.; mood.swim=1.; mood.pant=1.; mood.head=.9; mood.happy=1.; mood.alert=0.; Look(h.x,h.y,h.z);
        if(roam<W::Hop && w6.shot<0.) {                                              // by its own clock: it may come running later
            const bool door=roam<W::Hop*.5; const double left=door?W::Hop*.5-roam:W::Hop-roam,k=dt/std::max(dt,left),tx=door?W::CX:gx,ty=door?W::CY+W::R+.5:gy,tz=door?low+.2:gz; const double ox=x,oy=y,oz=z; x+=(tx-x)*k; y+=(ty-y)*k; z+=(tz-z)*k;
            driftX=driftY=vz=0.; if(std::hypot(tx-ox,ty-oy)>.05) yaw=Round(yaw+std::clamp(Round(std::atan2(ty-oy,tx-ox)-yaw)*9.,-9.,9.)*dt); pitch=std::clamp((z-oz)*4.,-.5,.5); bank=0.; tumble=0.; return true;
        }
        if(w6.shot>=0.) { const double k=1.-std::exp(-6.*dt); x+=(h.x+.9*std::cos(a)-x)*k; y+=(h.y+.9*std::sin(a)-y)*k; vz=w6.v.z; z+=vz*dt; z=std::clamp(z,h.z-2.2,h.z+.6); pitch+=(.9-pitch)*k; bank=.5*std::sin(roam*9.); yaw=Round(yaw+5.*dt); if(tricked) { tricked=false; Speak(3,1.45); } return true; }
        tricked=true; const double dx=gx-x,dy=gy-y,dz=gz-z,k=std::min(1.,dt*2.4); driftX+=(dx*1.5-driftX)*k; driftY+=(dy*1.5-driftY)*k; vz+=(dz*2.4-vz)*k; x+=driftX*dt; y+=driftY*dt; z+=vz*dt;
        const double ax=x-h.x,ay=y-h.y,az=z+.35-h.z,gap=std::sqrt(ax*ax+ay*ay+az*az); if(gap<1.1 && gap>1e-6) { const double by=(1.1-gap)*std::min(1.,dt*12.); x+=ax/gap*by; y+=ay/gap*by; z+=az/gap*by; driftX+=ax/gap*3.*dt; driftY+=ay/gap*3.*dt; }
        if(const double r6=std::hypot(x-W::CX,y-W::CY),most=W::R-.9;r6>most) { x=W::CX+(x-W::CX)/r6*most; y=W::CY+(y-W::CY)/r6*most; } if(z<low) { z=low; vz=std::max(0.,vz); }
        yaw=Round(yaw+std::clamp(Round(std::atan2(h.y-y,h.x-x)+.5*std::sin(roam*.6)-yaw)*2.5,-2.4,2.4)*dt); tumble=std::max(0.,tumble-dt*1.6); if(w6.flip>.22 && w6.flip<.5 && tumble<=0.) { tumble=1.8; happy=4.; if(Rand()<.5) Speak(1,1.4); }
        pitch=.14*std::sin(roam*1.7)+std::clamp(vz*.10,-.4,.4); bank=.30*std::sin(roam*1.1)+(tumble>0.?6.283185307*Soft(1.-tumble/1.8):0.);
        if(nextBark<0.) { nextBark=5.+6.*Rand(); Speak(1,1.4); }
        return true;
    }
    if(aloft==1 || aloft==4) {
        // Beside him: ears back when the fire starts, and in the capsule it looks out of the window.
        const bool weight=s.stage==Spaceport::Rising || (aloft==4 && r.sledge.v>25.); x=he.x; y=he.y; z=he.z; yaw=he.yaw; speed=vz=0.;
        mood.sit=1.; mood.pant=.7; mood.head=aloft==4?Soft(r.sledge.v/50.):weight && s.height<900.?.8:0.; mood.alert=.5;
        if(nextBark<0.) { nextBark=9.+9.*Rand(); Speak(aloft==4?2:1,1.2); }
        return true;
    }
    if(aloft==2) {
        // Weightless: it paddles after him, a little too late and with a bend, and turns over now and then.
        constexpr double Sx=Spaceport::StationX,Sy=Spaceport::StationY,Sz=Spaceport::StationZ;
        const double a=he.yaw+2.5+.5*std::sin(roam*.31),gx=he.x+1.7*std::cos(a),gy=he.y+1.7*std::sin(a),gz=he.z+.25+.45*std::sin(roam*.7);
        const double dx=gx-x,dy=gy-y,dz=gz-z,d=std::sqrt(dx*dx+dy*dy+dz*dz),want=std::min(7.5,d*1.5),k=std::min(1.,dt*1.6);
        if(d>1e-6) { driftX+=(dx/d*want-driftX)*k; driftY+=(dy/d*want-driftY)*k; vz+=(dz/d*want-vz)*k; }
        x+=driftX*dt; y+=driftY*dt; z+=vz*dt;
        for(int i=0;i<3;i++) {
            const double qx=x-Sx,qy=y-Sy,qz=z+.35-Sz,h=Ruimte::Hull(qx,qy,qz); if(h>=.55) break;
            const double e=.04; double nx=Ruimte::Hull(qx+e,qy,qz)-Ruimte::Hull(qx-e,qy,qz),ny=Ruimte::Hull(qx,qy+e,qz)-Ruimte::Hull(qx,qy-e,qz),nz=Ruimte::Hull(qx,qy,qz+e)-Ruimte::Hull(qx,qy,qz-e);
            const double l=std::max(1e-9,std::sqrt(nx*nx+ny*ny+nz*nz)); nx/=l; ny/=l; nz/=l; x+=nx*(.55-h); y+=ny*(.55-h); z+=nz*(.55-h);
            const double into=-(driftX*nx+driftY*ny+vz*nz); if(into>0.) { driftX+=nx*into*1.2; driftY+=ny*into*1.2; vz+=nz*into*1.2; }
        }
        // He swims into it: it tumbles away and thinks that is a splendid game.
        const double ax=x-he.x,ay=y-he.y,az=z-he.z,gap=std::sqrt(ax*ax+ay*ay+az*az);
        if(gap<1.05 && gap>1e-6) { const double rel=(s.vx-driftX)*ax/gap+(s.vy-driftY)*ay/gap+(s.vz-vz)*az/gap; x+=ax/gap*(1.05-gap); y+=ay/gap*(1.05-gap); z+=az/gap*(1.05-gap); if(rel>1.2) { driftX+=ax/gap*rel*1.4; driftY+=ay/gap*rel*1.4; vz+=az/gap*rel*1.4; if(tumble<=0.) { tumble=1.8; happy=4.; ++hearts; Speak(2,1.35); } } }
        if(gap>40.) { x=gx; y=gy; z=gz; driftX=s.vx; driftY=s.vy; vz=s.vz; }            // round a corner that it cannot find: it is there again
        const double level=std::hypot(driftX,driftY),goal=level>.5?std::atan2(driftY,driftX):std::atan2(he.y-y,he.x-x);
        yaw=Round(yaw+std::clamp(Round(goal-yaw)*3.,-2.6,2.6)*dt); speed=0.; tumble=std::max(0.,tumble-dt); if(tumble<=0. && Rand()<dt*.05) tumble=1.8;
        pitch=std::clamp(std::atan2(vz,std::max(1.,level))*.7,-.8,.8); bank=.22*std::sin(roam*.9)+(tumble>0.?6.283185307*Soft(1.-tumble/1.8):0.);
        mood.swim=.85; mood.pant=.5; mood.alert=.3; Look(he.x,he.y,he.z+1.);
        if(nextBark<0.) { nextBark=10.+10.*Rand(); Speak(1,1.3); }
        return true;
    }
    // The moon: beside him in long leaps, and round him when he stands still.
    const double way=he.yaw+(he.speed>.6?2.2:roam*.9),reach=he.speed>.6?1.9:2.6,gx=he.x+reach*std::cos(way),gy=he.y+reach*std::sin(way),dx=gx-x,dy=gy-y,d=std::hypot(dx,dy); double ground=Ruimte::Moon(x,y);
    const bool down=z<=ground+.02; const double want=d>.5?std::min(13.,.8+d*1.6):0.;
    if(down) {
        const double goal=d>.5?std::atan2(dy,dx):yaw; yaw=Round(yaw+std::clamp(Round(goal-yaw)*7.,-5.,5.)*dt); speed+=(want-speed)*std::min(1.,dt*5.); driftX=speed*std::cos(yaw); driftY=speed*std::sin(yaw); z=ground; vz=0.;
        if((speed>2.6 && Rand()<dt*1.6) || (r.low>.8 && he.vz>0. && Rand()<dt*4.)) { vz=r.low>.8?3.5:2.+1.*Rand(); z+=.03; if(Rand()<.3) Speak(1,1.35); }
    } else {
        // In the air it still paddles his way, so that a long leap does not end far from him.
        const double k=std::min(1.,dt*1.6),v=d>1e-6?std::min(14.,d*1.6)/d:0.; driftX+=(dx*v-driftX)*k; driftY+=(dy*v-driftY)*k; if(std::hypot(driftX,driftY)>.5) yaw=Round(yaw+std::clamp(Round(std::atan2(driftY,driftX)-yaw)*4.,-3.,3.)*dt);
        speed=std::hypot(driftX,driftY); vz-=2.5*(1.+.7*std::max(0.,z-ground-3.))*dt; z+=vz*dt;                     // over the edge of a crater it comes down sooner
    }
    x+=driftX*dt; y+=driftY*dt;
    const auto Off=[&](double qx,double qy,double rr) { const double ex=x-qx,ey=y-qy,l=std::hypot(ex,ey); if(l<rr && l>1e-6) { x=qx+ex/l*rr; y=qy+ey/l*rr; } };
    Off(Ruimte::MoonX+Ruimte::EagleX,Ruimte::MoonY+Ruimte::EagleY,3.2); Off(r.sledge.x,r.sledge.y,1.4); Off(he.x,he.y,.7);
    ground=Ruimte::Moon(x,y); if(z<=ground || (down && vz<=0.)) { z=ground; vz=0.; }
    if(std::hypot(x-he.x,y-he.y)>45.) { x=gx; y=gy; z=Ruimte::Moon(x,y); }
    const double e=.4; pitch=down?std::atan2(Ruimte::Moon(x+e*std::cos(yaw),y+e*std::sin(yaw))-Ruimte::Moon(x-e*std::cos(yaw),y-e*std::sin(yaw)),2.*e):std::clamp(vz*.09,-.4,.4); bank=0.;
    mood.air=down?0.:1.; mood.pant=.6; mood.sit=down && speed<.2 && he.speed<.3?1.:0.; mood.bow=r.dance>0.?.8:0.; Look(he.x,he.y,he.z+1.);
    if(nextBark<0.) { nextBark=8.+9.*Rand(); Speak(1,1.3); }
    return true;
}
}
