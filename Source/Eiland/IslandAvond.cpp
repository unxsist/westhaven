#include "IslandAvond.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace avond
{
namespace
{
constexpr double Pi=3.14159265358979323846;
double Wrap(double a) { return std::remainder(a,2.*Pi); }
double Ease(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Toward(double v,double to,double by) { return v<to?std::min(to,v+by):std::max(to,v-by); }
constexpr double WreckL=2.2,WreckW=.95,WreckH=1.22,WreckFlat=.46;      // half as long, half as wide; how high before and after
// The tour of a truck: over the big jump, over the row of wrecks, over the waves; and round the outside back to its place.
struct Stop { double x,y,pace; };
constexpr Stop Leap[]={{46.,27.5,9.},{0.,28.,14.},{-43.,27.,11.},{-48.,14.,6.},{-50.,5.,4.},{-41.,0.,4.6},{-26.,0.,26.},{8.,0.,26.},{30.,0.,13.},{42.,0.,8.}};
constexpr Stop Crushes[]={{46.,-27.5,9.},{0.,-28.,14.},{-43.,-28.,10.},{-49.5,-22.5,4.5},{-40.,-19.,5.},{-27.,-19.,8.5},{29.,-19.,8.5},{40.,-19.,8.}};
constexpr Stop Waves[]={{46.,27.5,9.},{0.,28.5,14.},{-43.,28.,10.},{-49.5,22.5,4.5},{-40.,19.,5.},{29.,19.,11.5},{40.,19.,8.}};
struct Path { const Stop* at; int count; };
constexpr Path Tours[]={{Leap,10},{Crushes,8},{Waves,7}};
}

// ---- What stands on the pitch. Tools/stadion/avond.py builds the same shapes: Tests/Avond.cpp compares the two.
// Past the lip it drops away at once, or a ride that has just left it stands on it again.
static double Past(double k) { k=std::clamp(1.-k,0.,1.); return k*k; }

double Arena::Shape(Kind what,double x,double y)
{
    if(what==Kind::Monster) {
        double h=0.;
        const double ay=std::abs(y),ax=std::abs(x);
        // Two ramps with the wrecks between them: 12 m up, and down again on the far side.
        if(ay<7.4 && ax>6.9 && ax<22.) {
            const double u=(22.-ax)/12.,up=u<=0.?0.:u<.3?u*u/.51:u<1.?(u-.15)/.85:Past((u-1.)*12./3.);
            h=2.2*up*(1.-Ease((ay-4.2)/3.2));
        }
        // Waves.
        if(std::abs(y-19.)<6. && ax<28.) h=std::max(h,.52*(.5-.5*std::cos(2.*Pi*(x+28.)/7.))*(1.-Ease((std::abs(y-19.)-3.)/3.)));
        // Four hills for whoever wants to jump anywhere.
        const double r=std::hypot(ax-36.5,ay-10.6);
        if(r<5.) h=std::max(h,1.5*(.5+.5*std::cos(Pi*r/5.)));
        return h;
    }
    if(what==Kind::Concert) {
        if(x<StageX0-.3 || x>StageX1+.3) return 0.;
        const double side=std::clamp((StageY+StageRamp-std::abs(y))/StageRamp,0.,1.),front=std::clamp((x-StageX0+.3)/.3,0.,1.),rear=std::clamp((StageX1+.3-x)/.3,0.,1.);
        return StageH*side*front*rear;
    }
    return 0.;
}

double Arena::Heap(double x,double y) const
{
    double h=0.;
    for(int i=0;i<wreckCount;i++) {
        const Wreck& w=wrecks[size_t(i)]; const double dx=x-w.x,dy=y-w.y; if(dx*dx+dy*dy>12.) continue;
        const double c=std::cos(w.yaw),s=std::sin(w.yaw),a=std::abs(dx*c+dy*s),b=std::abs(-dx*s+dy*c);
        const double soft=.7+.6*w.flat,in=std::min(1.,std::min((WreckL+.45+.5*w.flat-a)/soft,(WreckW+.45+.5*w.flat-b)/soft)); if(in<=0.) continue;
        // The nose and the tail are lower than the roof, until it is flat all over.
        const double roof=WreckFlat+(WreckH-WreckFlat)*(1.-w.flat)*(1.-.42*Ease((a-.9)/.7));
        h=std::max(h,roof*Ease(in)*rise);
    }
    return h;
}

bool Arena::Solid(double x,double y,double z,double radius,double fromX,double fromY) const
{
    if(rise<.5) return false;
    if(kind==Kind::Concert && z<StageH*.55 && x>StageX0-radius && x<StageX1+radius && std::abs(y)<StageY-1.5) {
        const auto deep=[&](double px) { return std::min(px-(StageX0-radius),StageX1+radius-px); };
        const bool was=fromX>StageX0-radius && fromX<StageX1+radius && std::abs(fromY)<StageY-1.5;
        return !was || deep(x)>deep(fromX)+1e-9;
    }
    if(kind==Kind::CarBall) {
        // They slip away in front of him, but not through the boards: there they stand firm.
        for(int i=0;i<rigCount;i++) {
            const Rig& r=rigs[size_t(i)]; if(z>r.z+1.6 || (std::abs(r.x)<EndX-2.1 && std::abs(r.y)<SideY-2.2)) continue;
            for(double a:{-.7,.7}) { const double px=r.x+a*std::cos(r.yaw),py=r.y+a*std::sin(r.yaw),R=.72+radius,now=std::hypot(x-px,y-py); if(now<R && now<std::hypot(fromX-px,fromY-py)-1e-9) return true; }
        }
        return false;
    }
    if(kind!=Kind::Monster && kind!=Kind::Pull) return false;
    for(int i=0;i<rigCount;i++) {
        const Rig& r=rigs[size_t(i)]; if(z>r.z+3. || r.gone) continue;
        for(double a:{-1.5,0.,1.5}) {
            const double px=r.x+a*std::cos(r.yaw),py=r.y+a*std::sin(r.yaw),R=1.15+radius,now=std::hypot(x-px,y-py);
            if(now<R && now<std::hypot(fromX-px,fromY-py)-1e-9) return true;
        }
    }
    if(kind==Kind::Pull && sled.by<0) {
        const double a=std::abs(x-sled.x),b=std::abs(y-sled.y),A=2.6+radius,B=1.2+radius;
        if(a<A && b<B && !(std::abs(fromX-sled.x)<A && std::abs(fromY-sled.y)<B)) return true;
    }
    return false;
}

void Arena::Start(Kind what,uint32_t luck)
{
    const auto people=him; const int won=cups; const bool told=guest;
    *this=Arena();
    him=people; cups=won; guest=told; kind=what; dice=luck*2654435761u+7u;
    const auto put=[&](double x,double y,double yaw,int look,int team) { Rig& r=rigs[size_t(rigCount++)]; r=Rig(); r.x=r.homeX=x; r.y=r.homeY=y; r.yaw=r.homeYaw=yaw; r.look=look; r.team=team; r.rest=1.+1.5*rigCount; };
    const auto heap=[&](double x,double y,double yaw) { Wreck& w=wrecks[size_t(wreckCount)]; w=Wreck(); w.x=x; w.y=y; w.yaw=yaw; w.look=wreckCount%4; ++wreckCount; };
    if(what==Kind::Monster) {
        put(49.,20.,Pi,0,0); put(49.,13.5,Pi,1,0); put(49.,-20.,Pi,2,0);
        for(int i=0;i<5;i++) heap(-5.+2.5*i,(i%2?.35:-.35),Pi*.5+(i%2?.09:-.07));
        for(int i=0;i<7;i++) heap(-21.+7.*i,-19.+(i%2?.3:-.3),i%3?.06:Pi*.5);
        next=5.;
    } else if(what==Kind::CarBall) {
        // Two with him, three against: with himself that is even.
        put(-20.,9.,0.,0,0); put(-20.,-9.,0.,1,0); put(20.,0.,Pi,2,1); put(24.,11.,Pi,0,1); put(24.,-11.,Pi,1,1);
        Kickoff(false);
    } else if(what==Kind::Pull) {
        put(-40.,14.,0.,0,0); put(-40.,-14.,0.,1,0); next=8.;
    }
}

// ---- Wheels.
void Arena::Roll(Rig& r,double pace,double steer,double dt)
{
    r.steer+=(std::clamp(steer,-.6,.6)-r.steer)*(1.-std::exp(-dt*9.));
    if(!r.air) {
        r.speed=Toward(r.speed,pace,(std::abs(pace)>std::abs(r.speed)?kind==Kind::Monster?12.5:7.5:11.)*dt);
        r.yaw=Wrap(r.yaw+r.speed*std::tan(r.steer)/3.6*dt);
        r.rearV+=((pace>r.speed+4.?.10:0.)-r.rear)*60.*dt-r.rearV*7.*dt;
    }
    const double c=std::cos(r.yaw),s=std::sin(r.yaw);
    r.x+=(r.speed*c+r.vx)*dt; r.y+=(r.speed*s+r.vy)*dt; r.way+=r.speed*dt;
    const double calm=std::exp(-dt*3.2); r.vx*=calm; r.vy*=calm;
    // The ground under the four wheels.
    const auto at=[&](double a,double b) { return Raised(r.x+a*c-b*s,r.y+a*s+b*c); };
    const double fl=at(1.75,1.2),fr=at(1.75,-1.2),bl=at(-1.75,1.2),br=at(-1.75,-1.2);
    const double ground=.25*(fl+fr+bl+br),nose=std::atan2(.5*(fl+fr-bl-br),3.5),side=std::atan2(.5*(fl+bl-fr-br),2.4);
    if(r.air) {
        r.vz-=9.81*dt; r.z+=r.vz*dt; r.fly+=dt;
        r.pitch=Toward(r.pitch,std::clamp(r.vz*.035,-.25,.35),.7*dt); r.roll*=std::exp(-dt*2.);
        if(r.z<=ground) {
            const double hard=std::clamp(-r.vz-1.,0.,12.);
            r.z=ground; r.air=false; r.squatV-=hard*.62; if(hard>1.5) Say(Says::Land,int(&r-rigs.data()),r.x,r.y,r.z,hard); r.vz=0.; r.fly=0.;
        }
    } else {
        const double up=(ground-r.z)/std::max(dt,1e-4);
        // Where the ground drops away faster than it can fall it flies.
        if(r.z+(r.vz-9.81*dt)*dt>ground+.06 && r.vz>.8) { r.air=true; r.fly=0.; r.z+=r.vz*dt; }
        else {
            const double soft=1.-std::exp(-dt*14.),was=r.z; r.z+=(ground-r.z)*(1.-std::exp(-dt*26.)); r.vz+=(std::clamp(up,-9.,9.)*.0+(r.z-was)/std::max(dt,1e-4)-r.vz)*(1.-std::exp(-dt*22.));
            r.squatV-=std::clamp((nose-r.pitch)*r.speed*.04,-.05,.05); r.pitch+=(nose-r.pitch)*soft; r.roll+=(side-r.roll)*soft;
        }
    }
    r.rear+=r.rearV*dt; if(r.rear<0.) { r.rear=0.; r.rearV=std::max(0.,r.rearV); }
    r.squatV+=(-r.squat*150.-r.squatV*9.)*dt; r.squat=std::clamp(r.squat+r.squatV*dt,-.42,.28);
    r.leanV+=(-r.lean*90.-r.leanV*6.+(r.air?0.:r.speed*r.speed*std::tan(r.steer)/3.6*.55))*dt; r.lean=std::clamp(r.lean+r.leanV*dt,-.32,.32);
    const double ex=EndX+(kind==Kind::CarBall?-1.6:.5),ey=SideY-1.7; r.x=std::clamp(r.x,-ex,ex); r.y=std::clamp(r.y,-ey,ey);
    r.honk=std::max(0.,r.honk-dt);
}

bool Arena::Go(Rig& r,double x,double y,double pace,double near,double dt)
{
    const double dx=x-r.x,dy=y-r.y,far=std::hypot(dx,dy),turn=Wrap(std::atan2(dy,dx)-r.yaw);
    if(far<near) return true;
    // Too sharp to reach it in one go: slower, and round it goes.
    // Not harder than its tyres hold.
    const double most=std::atan(3.6*std::min(.19,8.5/std::max(1.,r.speed*r.speed))),slow=std::abs(turn)>1.2?.42:std::abs(turn)>.6?.66:1.;
    Roll(r,pace*slow,std::clamp(turn*1.3,-most,most),dt);
    return false;
}

void Arena::Bounce(Rig& r,double x,double y,double hard)
{
    const double dx=r.x-x,dy=r.y-y,far=std::max(.1,std::hypot(dx,dy));
    r.vx+=dx/far*hard; r.vy+=dy/far*hard; r.squatV+=.9; const double s=-dx/far*std::sin(r.yaw)+dy/far*std::cos(r.yaw); r.leanV+=1.6*(s>0.?1.:-1.);
    r.speed*=.5;
}

bool Arena::Clear(const Rig& r,double ahead) const
{
    const double c=std::cos(r.yaw),s=std::sin(r.yaw);
    for(const Him& h:him) {
        if(!h.here) continue;
        const double dx=h.x-r.x,dy=h.y-r.y,a=dx*c+dy*s,b=-dx*s+dy*c;
        if(a>-1. && a<ahead+h.nose && std::abs(b)<2.6+h.half+(h.foot?.8:0.)+.12*std::max(0.,a)) return false;
        // And whoever comes from the side.
        const double t=.9,ox=dx+std::cos(h.yaw)*h.speed*t-c*r.speed*t,oy=dy+std::sin(h.yaw)*h.speed*t-s*r.speed*t;
        if(h.speed>2. && std::hypot(ox,oy)<3.4+h.half && a>-2.) return false;
    }
    return true;
}

void Arena::Apart(double dt)
{
    const bool light=kind==Kind::CarBall;
    for(int i=0;i<rigCount;i++) for(int j=i+1;j<rigCount;j++) {
        Rig &r=rigs[size_t(i)],&q=rigs[size_t(j)]; const double dx=r.x-q.x,dy=r.y-q.y,far=std::max(.05,std::hypot(dx,dy)),room=light?2.5:3.2;
        if(far>=room) continue;
        const double in=(room-far)*.5; r.x+=dx/far*in; r.y+=dy/far*in; q.x-=dx/far*in; q.y-=dy/far*in;
        if(light && std::abs(r.speed)+std::abs(q.speed)>5. && r.honk<=0.) { Bounce(r,q.x,q.y,2.6); Bounce(q,r.x,r.y,2.6); r.honk=q.honk=.8; Say(Says::Bump,i,(r.x+q.x)*.5,(r.y+q.y)*.5,1.,2.5); }
    }
    for(int i=0;i<rigCount;i++) {
        Rig& r=rigs[size_t(i)];
        for(Him& h:him) {
            if(!h.here || h.z>r.z+2.6) continue;
            // The nearest point of his ride, with room round it.
            const double c=std::cos(h.yaw),s=std::sin(h.yaw),dx=r.x-h.x,dy=r.y-h.y,a=dx*c+dy*s,b=-dx*s+dy*c;
            const double px=std::clamp(a,-h.nose,h.nose),py=std::clamp(b,-h.half,h.half),ex=a-px,ey=b-py,far=std::hypot(ex,ey),room=light?1.25:h.foot?1.95:1.75;
            if(far>=room) continue;
            const double nx=far>.01?(ex*c-ey*s)/far:-s,ny=far>.01?(ex*s+ey*c)/far:c,in=room-far;
            r.x+=nx*in; r.y+=ny*in;
            // Against the boards it slips out sideways.
            const double ex2=EndX-1.6,ey2=SideY-1.7; if(std::abs(r.y)>ey2) { r.x+=(dx>=0.?1.:-1.)*(std::abs(r.y)-ey2+.02); r.y=std::clamp(r.y,-ey2,ey2); } if(light && std::abs(r.x)>ex2) { r.y+=(dy>=0.?1.:-1.)*(std::abs(r.x)-ex2+.02); r.x=std::clamp(r.x,-ex2,ex2); }
            const double hard=std::max(0.,(h.speed*c-r.speed*std::cos(r.yaw)-r.vx)*nx+(h.speed*s-r.speed*std::sin(r.yaw)-r.vy)*ny);
            if(hard>1.2 && h.touch<=0.) { Bounce(r,h.x,h.y,std::min(9.,1.5+hard*(light?.9:.5))); Say(Says::Bump,i,r.x-nx,r.y-ny,1.,hard); h.touch=.35; }
            else r.speed*=std::exp(-dt*6.);
        }
    }
}

void Arena::Win() { ++cups; feast=9.; stars=0; heat=1.; Say(Says::Cup,-1,0.,0.,0.,1.); }

// ---- Monster trucks.
void Arena::Crush(double x,double y,double z,double yaw,double half,double nose,int who)
{
    const double c=std::cos(yaw),s=std::sin(yaw);
    for(int i=0;i<wreckCount;i++) {
        Wreck& w=wrecks[size_t(i)]; const double dx=w.x-x,dy=w.y-y,a=dx*c+dy*s,b=-dx*s+dy*c;
        // Whoever comes fast bumps over something that gives way at once.
        if(std::abs(a)>nose+(who>=MostRigs?1.9:.4) || std::abs(b)>half+.7 || z>WreckH+.7) continue;
        w.since=0.;
        if(w.flat<.97) {
            if(w.flat<.05 || w.hop<=0.) { if(w.flat<.6) { Say(Says::Crunch,who,w.x,w.y,1.,1.-w.flat); w.hopV=1.2; heat=std::min(1.,heat+.12); } }
            w.flat=std::min(1.,w.flat+.34);
        }
    }
}

void Arena::Tour(int i,double dt)
{
    Rig& r=rigs[size_t(i)];
    if(r.step<0) { Roll(r,0.,0.,dt); r.squatV+=.05*std::sin(clock*41.+i*2.)*(waits?1.:.4); return; }      // it stands and shakes: the engine runs
    const Path& p=Tours[i%3];
    const bool lane=r.step>0 && r.step<p.count-1 && p.at[std::max(0,r.step)].x>-42. && r.step>2;
    if(!r.air && !Clear(r,5.+std::abs(r.speed)*(lane?1.5:1.1))) {
        // He is on its way: it waits for him, and blows its horn when that takes long.
        Roll(r,0.,r.steer,dt); r.stuck+=dt; if(r.stuck>3. && r.honk<=0.) { r.honk=6.; Say(Says::Horn,i,r.x,r.y,2.,.6); }
        if(r.stuck>14.) { r.step=std::max(r.step,p.count); r.stuck=0.; }      // then home another way
        return;
    }
    r.stuck=std::max(0.,r.stuck-dt);
    if(r.step<p.count) {
        const Stop& to=p.at[r.step];
        // On a lane it looks along the lane, so that it is straight before the ramp.
        const bool along=lane; const double ax=along?r.x+std::max(4.5,.42*r.speed+3.):to.x;
        if(along && r.x>to.x-1. && !r.air) { ++r.step; if(to.x<-39.) Say(Says::Go,i,r.x,r.y,1.); }
        else if(r.air) Roll(r,r.speed,0.,dt); else if(Go(r,ax,to.y,to.pace,to.pace>15.?3.:2.6,dt)) { ++r.step; if(r.step==p.count) { r.spin=2.6+2.*Chance(); Say(Says::Horn,i,r.x,r.y,2.,1.); } }
    } else if(r.spin>0.) {
        // A round on the spot for the people, with the nose up at the end.
        r.spin-=dt; Roll(r,3.2,.6,dt); r.yaw=Wrap(r.yaw+3.4*dt); r.roll+=(.10-r.roll)*dt*4.; if(r.spin<=0.) { r.rearV+=1.9; r.squatV-=1.; }
    } else if(std::hypot(r.homeX-6.-r.x,r.homeY-r.y)>1.6 && r.step==p.count) { if(Go(r,r.homeX-7.,r.homeY,6.,1.7,dt)) ++r.step; }
    else {
        // Backwards into its place.
        r.step=p.count+1; const double turn=Wrap(r.homeYaw-r.yaw);
        if(std::abs(turn)>.06) { r.yaw=Wrap(r.yaw+std::clamp(turn,-1.4*dt,1.4*dt)); Roll(r,0.,0.,dt); r.way+=1.5*dt; }
        else { Roll(r,-3.,0.,dt); r.y+=(r.homeY-r.y)*dt*2.; if(r.x>=r.homeX-.1) { r.step=-1; r.rest=0.; } }
    }
    Crush(r.x,r.y,r.z,r.yaw,1.3,2.2,i);
}

void Arena::Monsters(double dt)
{
    bool busy=false; for(int i=0;i<rigCount;i++) busy|=rigs[size_t(i)].step>=0;
    waits=!busy;
    if(!busy) {
        next-=dt;
        // Not onto the lane that he is on now.
        if(next<=0.) for(int k=0;k<rigCount;k++) {
            const int i=(whose+k)%rigCount; const double lane=i==0?0.:i==1?-19.:19.; bool his=false;
            for(const Him& h:him) his|=h.here && std::abs(h.x)<50. && std::abs(h.y-lane)<6.5;
            if(his) continue;
            whose=i+1; rigs[size_t(i)].step=0; next=4.; Say(Says::Go,i,rigs[size_t(i)].x,rigs[size_t(i)].y,1.); break;
        }
    }
    for(int i=0;i<rigCount;i++) Tour(i,dt);
    for(size_t k=0;k<him.size();k++) {
        Him& h=him[k]; if(!h.here) { h.up=0.; continue; }
        if(!h.foot) Crush(h.x,h.y,h.z,h.yaw,h.half,h.nose,MostRigs+int(k));
        // His jumps.
        if(h.air && !h.foot) { if(h.up<=0.) { h.fromX=h.x; h.fromY=h.y; h.high=0.; } h.up+=dt; h.high=std::max(h.high,h.z); }
        else if(h.up>0.) {
            const double far=std::hypot(h.x-h.fromX,h.y-h.fromY);
            if(h.up>.45 && far>5.) {
                last=far; best=std::max(best,far); ++stars; heat=std::min(1.,heat+.35+.02*far); Say(Says::Big,MostRigs+int(k),h.x,h.y,h.z,far);
                if(stars>=5 && feast<=0.) Win();
            }
            h.up=0.;
        }
    }
    for(int i=0;i<wreckCount;i++) {
        Wreck& w=wrecks[size_t(i)]; w.since+=dt; w.hopV-=9.81*dt; w.hop+=w.hopV*dt; if(w.hop<=0.) { w.hop=0.; w.hopV=w.hopV<-.8?-.3*w.hopV:0.; }
        // After a while there is a fresh one, when nobody is near.
        if(w.flat>.5 && w.since>38.+3.*i) { bool near=false; for(const Him& h:him) near|=h.here && std::hypot(h.x-w.x,h.y-w.y)<14.; for(int k=0;k<rigCount;k++) near|=std::hypot(rigs[size_t(k)].x-w.x,rigs[size_t(k)].y-w.y)<14.; if(!near) { w.flat=0.; w.hop=.8; w.since=0.; } }
    }
}

// ---- Football with cars.
void Arena::Kickoff(bool jump)
{
    ball=Bal(); ball.z=jump?16.:BallR; back=0.; ball.vx=5.*Chance()-2.5-(score[0]>score[1]?1.6:0.); ball.vy=8.*Chance()-4.;
}

void Arena::Hit(double x,double y,double z,double yaw,double half,double nose,double tall,double vx,double vy,int team,int who,double help)
{
    const double c=std::cos(yaw),s=std::sin(yaw),dx=ball.x-x,dy=ball.y-y,a=dx*c+dy*s,b=-dx*s+dy*c,h=ball.z-z;
    const double ea=a-std::clamp(a,-nose,nose),eb=b-std::clamp(b,-half,half),eh=h-std::clamp(h,0.,tall),far=std::sqrt(ea*ea+eb*eb+eh*eh);
    if(far>=BallR || far<1e-6) return;
    const double nx=(ea*c-eb*s)/far,ny=(ea*s+eb*c)/far,nz=eh/far,in=BallR-far;
    ball.x+=nx*in; ball.y+=ny*in; ball.z=std::max(BallR,ball.z+nz*in);
    const double closing=(vx-ball.vx)*nx+(vy-ball.vy)*ny-ball.vz*nz;
    if(closing<=0.) return;
    const double push=closing*1.55; ball.vx+=nx*push; ball.vy+=ny*push; ball.vz=std::min(std::max(ball.vz,7.5),ball.vz+nz*push*.6+std::min(5.,closing*.26));
    // A little help: it goes somewhat more to where he would like it.
    if(help>0.) {
        const double v=std::hypot(ball.vx,ball.vy),dir=team?-1.:1.,way=std::atan2(ball.vy,ball.vx),to=std::atan2(-ball.y*.9,dir*(EndX+1.)-ball.x),off=Wrap(to-way);
        if(v>3. && std::abs(off)<1.9) { const double w=way+std::clamp(off,-help,help); ball.vx=v*std::cos(w); ball.vy=v*std::sin(w); }
    }
    const double v=std::hypot(ball.vx,ball.vy),most=26.; if(v>most) { ball.vx*=most/v; ball.vy*=most/v; }
    ball.squash=std::min(1.,ball.squash+closing*.05);
    if(closing>1.) Say(Says::Boing,who,ball.x,ball.y,ball.z,closing);
}

void Arena::Balls(double dt)
{
    if(back>0.) {
        back-=dt;
        if(back<=0.) { Kickoff(true); for(int i=0;i<rigCount;i++) rigs[size_t(i)].rest=.4*i; }
    }
    // Who goes for the ball: the nearest of each side; the others keep somewhere useful.
    int first[2]={-1,-1}; double nearest[2]={1e9,1e9};
    for(int i=0;i<rigCount;i++) { const Rig& r=rigs[size_t(i)]; const double d=std::hypot(r.x-ball.x,r.y-ball.y); if(d<nearest[r.team]) { nearest[r.team]=d; first[r.team]=i; } }
    double his=1e9; int team=0; for(const Him& h:him) if(h.here) { const double d=std::hypot(h.x-ball.x,h.y-ball.y); if(d<his) his=d; }
    for(int i=0;i<rigCount;i++) {
        Rig& r=rigs[size_t(i)]; team=r.team; const double dir=team?-1.:1.,goal=dir*EndX;
        double tx=r.homeX,ty=r.homeY,pace=9.; r.rest-=dt;
        if(feast>0.) { tx=std::cos(clock*.8+i*1.26)*17.; ty=std::sin(clock*.8+i*1.26)*13.; pace=11.; }             // all together round the middle
        else if(back>0. || r.rest>0.) { if(std::hypot(r.x-tx,r.y-ty)<4.) pace=0.; }
        else if(first[team]==i) {
            // Behind the ball, seen from the goal, and then through it.
            const double gx=goal-ball.x,gy=-ball.y*.8,g=std::max(1.,std::hypot(gx,gy)),ux=gx/g,uy=gy/g,bx=ball.x+ball.vx*.35,by=ball.y+ball.vy*.35;
            const double a=(r.x-bx)*ux+(r.y-by)*uy,b=-(r.x-bx)*uy+(r.y-by)*ux;
            if(a<-.8 && std::abs(b)<1.6+.35*-a) { const double wild=std::sin(clock*.7+i*2.1); tx=bx+ux*3.-uy*wild; ty=by+uy*3.+ux*wild; pace=12.5; }
            else { const double side=b>0.?1.:-1.; tx=bx-ux*7.-uy*side*(a>-1.?5.:0.); ty=by-uy*7.+ux*side*(a>-1.?5.:0.); pace=11.; }
            // The others never push hard when he is there or when they are ahead; mates leave it to him when he is near.
            if(team==1) pace*=score[1]>=score[0]?.72:score[0]>=2?1.2:1.05;
            if(his<9. && std::hypot(r.x-ball.x,r.y-ball.y)>3.) { if(team==0) { tx=ball.x-dir*13.; ty=ball.y+(r.y>ball.y?7.:-7.); } else pace*=.85; }
        } else {
            const double slot=(i%3-1)*11.; tx=std::clamp(ball.x-dir*(14.+3.*(i%3)),-40.,40.); ty=std::clamp(ball.y*.45+slot,-27.,27.); pace=std::hypot(r.x-tx,r.y-ty)<5.?3.:10.;
        }
        // Round him, not through him.
        for(const Him& h:him) if(h.here) {
            const double dx=h.x-r.x,dy=h.y-r.y,d=std::hypot(dx,dy),a=std::abs(Wrap(std::atan2(dy,dx)-r.yaw)); if(d<(h.foot?6.5:7.) && a<1.) { const double side=Wrap(std::atan2(ty-r.y,tx-r.x)-std::atan2(dy,dx))>0.?1.:-1.; tx=h.x-dy/std::max(1.,d)*side*5.5; ty=h.y+dx/std::max(1.,d)*side*5.5; pace=std::min(pace,h.foot?4.5:7.); if(h.foot && d<3.4) pace=0.; }
        }
        // Into a corner with the nose: backwards out of it.
        if(std::abs(r.speed)<.6 && pace>4.) r.stuck+=dt; else if(r.stuck<1.) r.stuck=std::max(0.,r.stuck-dt);
        if(r.stuck>1.) { Roll(r,-5.,r.yaw>0.?.5:-.5,dt); r.stuck+=dt; if(r.stuck>2.1) r.stuck=0.; }
        else if(pace<=0. || Go(r,tx,ty,pace,.8,dt)) Roll(r,0.,0.,dt);
        if(back<=0.) Hit(r.x,r.y,r.z,r.yaw,.95,1.5,1.5,r.speed*std::cos(r.yaw)+r.vx,r.speed*std::sin(r.yaw)+r.vy,r.team,i,r.team?.12:.45);
    }
    if(back>0.) { ball.squash*=std::exp(-dt*5.); }
    for(size_t k=0;k<him.size() && back<=0.;k++) {
        Him& h=him[k]; if(!h.here) continue;
        if(h.foot && h.press) {
            const double dx=ball.x-h.x,dy=ball.y-h.y;
            if(std::hypot(dx,dy)<BallR+1.5 && ball.z<h.z+3.) { const double way=std::atan2(dy,dx)+std::clamp(Wrap(h.aim-std::atan2(dy,dx)),-.7,.7),to=std::atan2(-ball.y*.9,EndX+1.-ball.x),off=Wrap(to-way),w=std::abs(off)<1.6?way+std::clamp(off,-.6,.6):way; ball.vx=15.*std::cos(w); ball.vy=15.*std::sin(w); ball.vz=5.5; ball.squash=.8; Say(Says::Boing,MostRigs+int(k),ball.x,ball.y,ball.z,12.); }
        }
        h.press=false;
        Hit(h.x,h.y,h.z,h.yaw,h.half,h.nose,h.foot?1.3:1.7,h.speed*std::cos(h.yaw),h.speed*std::sin(h.yaw),0,MostRigs+int(k),.75);
    }
    // The ball itself: light and slow, so that there is time to get under it.
    const bool was=ball.z<BallR+.02 && std::abs(ball.vz)<.4;
    ball.vz-=8.2*dt; const double drag=std::exp(-dt*(was?.42:.16)); ball.vx*=drag; ball.vy*=drag;
    ball.x+=ball.vx*dt; ball.y+=ball.vy*dt; ball.z+=ball.vz*dt;
    if(ball.z<BallR) { ball.z=BallR; if(ball.vz<-1.5) { Say(Says::Boing,-1,ball.x,ball.y,0.,-ball.vz*.6); ball.squash=std::min(1.,ball.squash-ball.vz*.05); } ball.vz=ball.vz<-.9?-.66*ball.vz:0.; }
    if(std::abs(ball.y)>SideY-BallR) { const double side=ball.y>0.?1.:-1.; ball.y=side*(SideY-BallR); if(ball.vy*side>0.) { if(ball.vy*side>2.) Say(Says::Boing,-1,ball.x,ball.y,ball.z,std::abs(ball.vy)*.5); ball.vy*=-.8; } }
    const bool mouth=std::abs(ball.y)<4.-.35 && ball.z<3.3;
    if(std::abs(ball.x)>EndX-BallR && !(mouth || (std::abs(ball.x)>EndX+.2))) { const double side=ball.x>0.?1.:-1.; ball.x=side*(EndX-BallR); if(ball.vx*side>0.) { if(ball.vx*side>2.) Say(Says::Boing,-1,ball.x,ball.y,ball.z,std::abs(ball.vx)*.5); ball.vx*=-.75; } }
    if(std::abs(ball.x)>EndX+1.6) { ball.x=(ball.x>0.?1.:-1.)*(EndX+1.6); ball.vx=0.; ball.vy*=std::exp(-dt*6.); }
    // It does not lie in a corner for ever.
    idle=back<=0. && std::hypot(ball.vx,ball.vy)<1.6?idle+dt:0.;
    if(idle>(std::hypot(ball.x,ball.y)>24.?2.5:9.)) { const double far=std::max(1.,std::hypot(ball.x,ball.y)); ball.vx=-ball.x/far*8.; ball.vy=-ball.y/far*8.; ball.vz=6.5; idle=0.; Say(Says::Boing,-1,ball.x,ball.y,ball.z,5.); }
    // Rolling round its own middle.
    { const double wx=-ball.vy/BallR,wy=ball.vx/BallR,w=std::hypot(wx,wy),half=w*dt*.5; if(w>1e-4) { const double S=std::sin(half)/w,x=wx*S,y=wy*S,c=std::cos(half),q0=ball.qw,q1=ball.qx,q2=ball.qy,q3=ball.qz; ball.qw=c*q0-x*q1-y*q2; ball.qx=c*q1+x*q0+y*q3; ball.qy=c*q2+y*q0-x*q3; ball.qz=c*q3+x*q2-y*q1; const double n=1./std::sqrt(ball.qw*ball.qw+ball.qx*ball.qx+ball.qy*ball.qy+ball.qz*ball.qz); ball.qw*=n; ball.qx*=n; ball.qy*=n; ball.qz*=n; } }
    ball.squash*=std::exp(-dt*5.);
    heat+=((std::abs(ball.x)>30.?.55:.2)-heat)*(1.-std::exp(-dt*.8));
    if(back<=0. && std::abs(ball.x)>EndX+.3) {
        const int side=ball.x>0.?0:1; ++score[side]; heat=1.; back=4.2; Say(side?Says::Theirs:Says::Goal,-1,ball.x,ball.y,ball.z,1.);
        if(score[0]>=5) { score[0]=score[1]=0; Win(); back=9.; } else if(score[1]>=4) score[1]=4;                      // the others stop counting there
        stars=score[0];
    }
}

// ---- Tractor pulling.
double Arena::Hold(int who,double speed) const
{
    if(kind!=Kind::Pull || sled.by!=who) return 1e9;
    (void)speed;
    const double u=std::clamp(sled.gone/sled.limit,0.,1.); return std::max(0.,10.5*(1.-u*u*u*u)*(1.-.35*u));
}

void Arena::Pulls(double dt)
{
    // Whose sled is it?
    if(sled.by<0) {
        // Back to the start by itself, with a beep.
        if(std::abs(sled.x-SledX)>.05 || std::abs(sled.y)>.05) {
            sled.home+=dt;
            if(sled.home>5.) { sled.x+=std::clamp(SledX-sled.x,-7.*dt,7.*dt); sled.y+=std::clamp(-sled.y,-1.5*dt,1.5*dt); sled.yaw+=std::clamp(-sled.yaw,-.5*dt,.5*dt); if(std::fmod(sled.home,1.)<dt) Say(Says::Beep,-1,sled.x,sled.y,1.); }
        } else { sled.home=0.; sled.yaw=0.; }
        sled.box+=std::clamp(-sled.box,-.25*dt,.25*dt);
        if(sled.home==0. && sled.box<.02) for(size_t k=0;k<him.size();k++) {
            const Him& h=him[k]; const double ahead=h.x-h.nose-(sled.x+3.);
            if(h.here && !h.foot && ahead>-.3 && ahead<5.5 && std::abs(h.y)<2.6 && std::abs(Wrap(h.yaw))<.6 && std::abs(h.speed)<8.) {
                sled.by=MostRigs+int(k); sled.gone=0.; sled.chain=0.; sled.slow=0.; sled.was=h.x; sled.limit=pulls==0?64.:pulls==1?77.:95.; sled.limit+=3.*Chance(); Say(Says::Hook,sled.by,sled.x+3.,sled.y,.8); break;
            }
        }
    } else {
        const bool his=sled.by>=MostRigs; double x,y,yaw,nose,speed; bool there=true;
        if(his) { const Him& h=him[size_t(sled.by-MostRigs)]; x=h.x; y=h.y; yaw=h.yaw; nose=h.nose; speed=h.speed; there=h.here && !h.foot && !h.air; } else { const Rig& r=rigs[size_t(sled.by)]; x=r.x; y=r.y; yaw=r.yaw; nose=2.; speed=r.speed; }
        // Behind him on its chain, like a trailer.
        const double bx=x-std::cos(yaw)*nose,by=y-std::sin(yaw)*nose,dx=bx-sled.x,dy=by-sled.y,far=std::hypot(dx,dy);
        // The chain that was thrown over is wound in to its own length.
        if(sled.gone<=0. && sled.chain<=0.) sled.chain=std::max(4.2,far);
        sled.chain=std::max(4.2,sled.chain-1.5*dt); const double chain=sled.chain;
        if(far>chain) { sled.yaw+=Wrap(std::atan2(dy,dx)-sled.yaw)*(1.-std::exp(-dt*3.)); const double in=far-chain; sled.x+=dx/far*in; sled.y+=dy/far*in; }
        sled.gone=std::max(sled.gone,sled.x-SledX); sled.box=std::clamp(sled.gone/FullPull,0.,1.); heat+=((.25+.7*sled.box)-heat)*(1.-std::exp(-dt*1.5));
        if(speed>.5) Say(Says::Strain,sled.by,x,y,1.8,sled.box);
        if(std::abs(speed)<.35 && sled.gone>6.) sled.slow+=dt; else sled.slow=0.;
        const bool full=sled.gone>=FullPull;
        if(full || sled.slow>.7 || !there || far>14.) {
            last=sled.gone; if(his) best=std::max(best,last);
            if(sled.gone>6.) {
                Say(full?Says::Full:Says::Off,sled.by,x,y,1.,sled.gone); heat=1.;
                if(his) { ++pulls; ++stars; if(full && feast<=0.) Win(); }
            }
            if(!his) rigs[size_t(sled.by)].step=2;
            sled.by=-1; sled.home=.001; next=his?14.:9.;
        }
    }
    // The two that pull themselves, in turn, as long as nobody of flesh and blood wants to.
    bool his=sled.by>=MostRigs; for(const Him& h:him) his|=h.here && !h.foot && std::abs(h.y)<7. && h.x<46.;
    bool busy=false; for(int i=0;i<rigCount;i++) busy|=rigs[size_t(i)].step>=0;
    if(!busy && !his && sled.by<0 && sled.home==0. && (next-=dt)<=0.) { Rig& r=rigs[size_t(whose++%rigCount)]; r.step=0; Say(Says::Go,int(&r-rigs.data()),r.x,r.y,1.); }
    for(int i=0;i<rigCount;i++) {
        Rig& r=rigs[size_t(i)]; const double side=r.homeY>0.?1.:-1.;
        if(r.step<0) { Roll(r,0.,0.,dt); r.squatV+=.03*std::sin(clock*37.+i); continue; }
        if(!Clear(r,5.+r.speed)) { Roll(r,0.,r.steer,dt); r.stuck+=dt; if(r.stuck>8. && sled.by!=i) { r.step=2; } if(r.stuck>3. && r.honk<=0.) { r.honk=6.; Say(Says::Horn,i,r.x,r.y,2.,.5); } if(sled.by==i && r.stuck>8.) { sled.by=-1; sled.home=.001; r.step=2; } continue; }
        r.stuck=0.;
        if(r.step==0) { if(Go(r,-37.+(r.homeX+40.),side*6.,5.,1.8,dt)) r.step=1; }
        else if(r.step==1) {
            if(sled.by==i) { const double most=Hold(i,r.speed); r.speed=std::min(r.speed,most); Go(r,r.x+12.,0.,9.5,.5,dt); r.rearV+=(.5*sled.box)*dt*22.; r.speed=std::min(r.speed,most); }
            else if(std::abs(Wrap(r.yaw))<.10 && std::abs(r.y)<.8 && r.x>-28.4) r.step=6;
            else if(std::abs(Wrap(r.yaw))<.10 && std::abs(r.y)<.8 && r.x>-31.5) { sled.by=i; sled.gone=0.; sled.chain=0.; sled.slow=0.; sled.limit=62.+14.*Chance(); Say(Says::Hook,i,sled.x+3.,sled.y,.8); }
            else Go(r,r.x+4.5,0.,2.8,.5,dt);
        }
        else if(r.step==6) { Roll(r,-3.,0.,dt); r.yaw-=std::clamp(Wrap(r.yaw),-.2*dt,.2*dt); if(r.x<-28.5) r.step=1; }                    // backwards to the sled
        else if(r.step==2) { if(Go(r,std::min(44.,r.x+(r.y*side<15.?6.:0.)),side*22.,8.,4.,dt)) r.step=3; if(std::abs(r.y)>17.) r.step=3; }
        else if(r.step==3) { if(Go(r,-42.,side*24.,10.,4.,dt)) r.step=4; }
        else if(r.step==4 && Go(r,r.homeX,r.homeY,5.,1.4,dt)) r.step=5;
        if(r.step==5) { const double off=Wrap(r.homeYaw-r.yaw); r.yaw=Wrap(r.yaw+std::clamp(off,-1.2*dt,1.2*dt)); Roll(r,0.,0.,dt); if(std::abs(off)<.03) { r.step=-1; next=7.; } }
    }
}

// ---- The concert.
double Arena::Drum(int who,int which)
{
    const double slot=60./Bpm/4.,since=std::fmod(clock,slot); int at=int(clock/slot);
    double wait=0.;
    if(since>.045) { ++at; wait=slot-since; }             // just too late for this one: on the next, at most a tenth of a second
    if(at==lastSlot && !blows.empty()) return -1.;
    lastSlot=at; blows.push_back({clock+wait,which}); hits=std::min(1.,hits+.16); drummer=who; return wait;
}
bool Arena::Strike(int& which)
{
    for(size_t i=0;i<blows.size();i++) if(blows[i].at<=clock+1e-9) { which=blows[i].which; blows.erase(blows.begin()+long(i)); return true; }
    return false;
}
void Arena::Music(double dt)
{
    hits*=std::exp(-dt*.42); heat+=((.35+.65*hits)-heat)*(1.-std::exp(-dt*1.2));
    // Every so often, while he drums, there is a big moment; and after a good while a golden cup.
    if(hits>.5) { back+=dt; if(back>11.) { back=0.; ++stars; Say(Says::Full,-1,StageX0,0.,3.,1.); if(stars>=4 && feast<=0.) Win(); } }
}

void Arena::Step(double dt)
{
    if(kind==Kind::None || dt<=0.) return;
    dt=std::min(dt,.05); clock+=dt; rise=std::min(1.,rise+dt/1.6); feast=std::max(0.,feast-dt);
    for(Him& h:him) h.touch=std::max(0.,h.touch-dt);
    if(guest) {
        // Another PC decides: here they roll on as they were going, and his own ride moves the ball at once.
        for(int i=0;i<rigCount;i++) { Rig& r=rigs[size_t(i)]; r.way+=r.speed*dt; }
        return;
    }
    if(kind!=Kind::CarBall) heat*=std::exp(-dt*.12);
    switch(kind) {
    case Kind::Monster: Monsters(dt); break;
    case Kind::CarBall: Balls(dt); break;
    case Kind::Pull: Pulls(dt); break;
    case Kind::Concert: Music(dt); break;
    default: break;
    }
    Apart(dt);
}

// ---- To the other PC.
namespace
{
struct Out { uint8_t* at; int room,size=0; void B(int v) { if(size<room) at[size]=uint8_t(v); ++size; } void W(double v,double unit) { const int n=std::clamp(int(std::lround(v/unit)),-32768,32767); B(n&255); B(n>>8&255); } };
struct In { const uint8_t* at; int size,read=0; int B() { return read<size?at[read++]:(++read,0); } double W(double unit) { const int a=B(),b=B(); return double(int16_t(uint16_t(a|b<<8)))*unit; } };
}
int Arena::Pack(uint8_t* into,int room) const
{
    Out o{into,room}; o.B(int(kind)); o.W(rise,1e-3); o.W(std::fmod(clock,300.),.01); o.B(score[0]); o.B(score[1]); o.B(stars); o.B(cups&255); o.W(feast,.01); o.W(heat,1e-3); o.W(last,.01);
    o.B(rigCount);
    for(int i=0;i<rigCount;i++) { const Rig& r=rigs[size_t(i)]; o.W(r.x,.005); o.W(r.y,.005); o.W(r.z,.005); o.W(r.yaw,1e-4); o.W(r.speed,.01); o.B(int(std::lround((std::clamp(r.pitch+r.rear,-1.2,1.2)+1.2)*100.))); o.B(int(std::lround((std::clamp(r.roll+r.lean,-1.2,1.2)+1.2)*100.))); o.B(int(std::lround((std::clamp(r.squat,-.5,.5)+.5)*200.))); }
    int flat=0; for(int i=0;i<wreckCount;i++) flat|=(wrecks[size_t(i)].flat>.5)<<i; o.B(flat&255); o.B(flat>>8);
    if(kind==Kind::CarBall) { o.W(ball.x,.005); o.W(ball.y,.005); o.W(ball.z,.005); o.W(ball.vx,.01); o.W(ball.vy,.01); o.W(ball.vz,.01); }
    if(kind==Kind::Pull) { o.W(sled.x,.005); o.W(sled.y,.005); o.W(sled.yaw,1e-4); o.W(sled.box,1e-3); o.B(sled.by+1); o.W(sled.gone,.01); o.W(sled.limit,.01); }
    return o.size<=room?o.size:0;
}
bool Arena::Unpack(const uint8_t* from,int size)
{
    if(size<17) return false;
    const Kind what=Kind(from[0]); if(what>=Kind::Count) return false;
    if(what!=kind) { const bool was=guest; Start(what,5u); guest=was; }
    In i{from+1,size-1}; rise=std::clamp(i.W(1e-3),0.,1.); const double t=i.W(.01); if(std::abs(std::remainder(clock-t,300.))>.12) clock=t;
    score[0]=i.B(); score[1]=i.B(); stars=i.B(); const int won=i.B(); if(won!=(cups&255)) { cups=won; Say(Says::Cup,-1,0.,0.,0.,1.); } feast=i.W(.01); heat=std::clamp(i.W(1e-3),0.,1.); last=i.W(.01);
    const int many=i.B(); if(many!=rigCount) return false;
    for(int k=0;k<rigCount;k++) { Rig& r=rigs[size_t(k)]; r.x=i.W(.005); r.y=i.W(.005); r.z=i.W(.005); r.yaw=i.W(1e-4); r.speed=i.W(.01); r.pitch=i.B()*.01-1.2; r.roll=i.B()*.01-1.2; r.squat=i.B()*.005-.5; r.rear=r.lean=0.; }
    int flat=i.B(); flat|=i.B()<<8; for(int k=0;k<wreckCount;k++) { Wreck& w=wrecks[size_t(k)]; const bool now=flat>>k&1; if(now && w.flat<.5) Say(Says::Crunch,-1,w.x,w.y,1.,1.); w.flat=now; }
    if(kind==Kind::CarBall) { ball.x=i.W(.005); ball.y=i.W(.005); ball.z=i.W(.005); ball.vx=i.W(.01); ball.vy=i.W(.01); ball.vz=i.W(.01); }
    if(kind==Kind::Pull) { sled.x=i.W(.005); sled.y=i.W(.005); sled.yaw=i.W(1e-4); sled.box=i.W(1e-3); sled.by=i.B()-1; sled.gone=i.W(.01); sled.limit=i.W(.01); }
    return i.read<=i.size;
}
}
}
