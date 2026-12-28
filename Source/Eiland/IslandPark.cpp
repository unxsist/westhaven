#include "IslandSim.h"
#include "IslandPark.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace fairly
{
constexpr double Round=6.283185307179586, G=9.81;
double Ease(double from,double to,double most) { return from+std::clamp(to-from,-most,most); }
double Around(double a) { return std::remainder(a,Round); }
double Soft(double a,double b,double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3.-2.*t); }
}
using namespace fairly;

const char* Park::Name(Ride ride)
{
    static const char* const names[Rides]={"","De Draak","Draaimolen","Zweefmolen","Valtoren","Piratenschip","Botsauto's","Reuzenrad","Boomstam"};
    return names[ride];
}

Park::Park()
{
    for(int i=0;i<BumperCount;i++) {
        Bumper& b=cars[size_t(i)];
        b.x=RinkX-RinkL+3.+(i%4)*6.3; b.y=RinkY-RinkW+2.4+(i/4)*5.2; b.yaw=i*1.7;
        b.aimX=RinkX; b.aimY=RinkY;
    }
    rate[Horses]=.42; rate[Swings]=.8; fling=.52; rate[Wheel]=.14;
}

bool Park::Taken(Ride ride,int which) const
{
    if((ride==on && which==seat) || Mated(ride,which)) return true;
    if(Crowd(ride,which)) return true;
    // Nobody rides alone: as soon as it is clear that no friend comes, a child of the town hops in beside him.
    return ride==on && ride!=Bumpers && clock>.9 && !coming && !With(ride) && which==Beside(ride,seat);
}

bool Park::Crowd(Ride ride,int which) const
{
    switch(ride) {
    case Draak: return which>=2 && which!=7;             // the seat beside him is for a friend
    case Horses: return which%3==1 || which==11 || which==15;
    case Swings: return which%4!=0 && which!=7;
    case Tower: return which%3!=0 && which<10;            // the two beside him, where the picture comes from, stay free
    case Ship: return which>=4 && which!=5;           // he sits in the third row; the two behind him stay free, there the picture comes from
    case Bumpers: return true;
    case Wheel: { for(const Mate& m:mates) if(m.on==Wheel && m.seat/2==which/2) return false;        // in the cabin of friends there is nobody else
        return which%2 && which%24!=(seat^1) && which%8!=5; }          // one looks out over the bay, one over the island
    case Logs: { for(const Mate& m:mates) if(m.on==Logs && ((m.train-train+Flume::Logs)%Flume::Logs)==which/4) return false;
        return which%4>=1 && which%4<3 && !(which/4==0 && (on==Logs || called==Logs)); }              // nobody on the last bench, and his log is his own
    default: return false;
    }
}

Perched Park::Place(Ride ride,int which) const
{
    Perched o{0.,0.,Ground,1.,0.,0.,0.,0.,1.};
    switch(ride) {
    case Draak: {
        // Two beside each other in every car: even on the left, odd on the right. which>=100: in the other train.
        const int other=which/100,k=(which%100)/2;
        const TrackPoint p=DragonAt(dragon.trains[train^other].Car(k)-.25);
        const double hand=which%2?.42:-.42,low=-.42;
        const double rx=p.uy*p.fz-p.uz*p.fy,ry=p.uz*p.fx-p.ux*p.fz,rz=p.ux*p.fy-p.uy*p.fx;
        return {p.x+rx*hand+p.ux*low,p.y+ry*hand+p.uy*low,p.z+rz*hand+p.uz*low,p.fx,p.fy,p.fz,p.ux,p.uy,p.uz}; }
    case Horses: {
        const bool out=which<HorsesOut;
        const double a=angle[Horses]+(out?which*Round/HorsesOut:(which-HorsesOut+.5)*Round/(HorsesAll-HorsesOut)),r=out?HorseR:HorseIn;
        o.x=HorseX+r*std::cos(a); o.y=HorseY+r*std::sin(a);
        o.z=Ground+1.62+.24*std::sin(angle[Horses]*4.+which*2.1);
        o.fx=-std::sin(a); o.fy=std::cos(a);
        break; }
    case Swings: {
        const double a=angle[Swings]+which*Round/SwingSeats,r=SwingR+SwingL*std::sin(fling);
        o.x=SwingX+r*std::cos(a); o.y=SwingY+r*std::sin(a); o.z=Crown()-SwingL*std::cos(fling);
        o.fx=-std::sin(a); o.fy=std::cos(a);
        o.ux=-std::cos(a)*std::sin(fling); o.uy=-std::sin(a)*std::sin(fling); o.uz=std::cos(fling);
        break; }
    case Tower: {
        const double a=Round/8.+which*Round/TowerSeats;      // seat 0 looks out over De Draak and the bay
        o.x=TowerX+TowerR*std::cos(a); o.y=TowerY+TowerR*std::sin(a); o.z=Ground+1.05+high;
        o.fx=std::cos(a); o.fy=std::sin(a);
        break; }
    case Ship: {
        // Rows of two, from the stern (0) to the bow, all looking the way it sails: along y.
        const double t=angle[Ship],row=-3.9+(which/2)*1.45,up=std::abs(row)*.16;
        const double hang=ShipArm-.62-up;
        o.x=ShipX+(which%2?.55:-.55)*-1.;
        o.y=ShipY+row*std::cos(t)+hang*std::sin(t);
        o.z=Ground+ShipPivot+row*std::sin(t)-hang*std::cos(t);
        o.fx=0.; o.fy=std::cos(t); o.fz=std::sin(t);
        o.ux=0.; o.uy=-std::sin(t); o.uz=std::cos(t);
        break; }
    case Bumpers: {
        const Bumper& b=cars[size_t(std::clamp(which,0,BumperCount-1))];
        o.fx=std::cos(b.yaw); o.fy=std::sin(b.yaw);
        o.x=b.x-o.fx*.22; o.y=b.y-o.fy*.22; o.z=Ground+.2+.42;
        break; }
    case Wheel: {
        // Two seats across from each other in every cabin: even looks east, over De Draak and the bay, odd looks west.
        const double a=(which/2)*Round/Cabins-angle[Wheel],hand=which%2?1.:-1.;
        o.x=WheelX+WheelR*std::cos(a)+hand*.92; o.y=WheelY; o.z=Ground+WheelHub+WheelR*std::sin(a)-2.2;
        o.fx=-hand;
        break; }
    case Logs: {
        // One behind the other, astride a log. which/4 is the log, counted from his: 0 is the one he is in.
        const FlumeLog& l=stream.logs[(train+which/4)%Flume::Logs];
        const FlumeSpot q=FlumeLogAt(l.s);
        const double along=.98-(which%4)*.80,rise=.30+.02*std::sin(l.s*2.1+l.clock*1.7);
        return {q.x+q.fx*along+q.ux*rise,q.y+q.fy*along+q.uy*rise,q.z+q.fz*along+q.uz*rise,q.fx,q.fy,q.fz,q.ux,q.uy,q.uz}; }
    default: break;
    }
    return o;
}

Pose Park::Gate(Ride ride) const
{
    Pose p; p.z=Ground;
    switch(ride) {
    case Draak: { const double s=dragon.trains[train].phase==CoasterTrain::Open?std::clamp(Seat().x,DeckX0+3.,DeckX1-3.):at::KX(-611.);
        p.x=s; p.y=DeckY1-1.6; p.z=Dragon::DeckZ; p.yaw=-Round/4.; break; }
    case Horses: { const double a=on==Horses?std::atan2(Seat().y-HorseY,Seat().x-HorseX):-Round/4.;
        p.x=HorseX+9.3*std::cos(a); p.y=HorseY+9.3*std::sin(a); p.yaw=Around(a+Round/2.); break; }
    case Swings: p.x=SwingX+12.6; p.y=SwingY; p.yaw=Round/2.; break;
    case Tower: p.x=TowerX-8.2; p.y=TowerY; p.yaw=0.; break;
    case Ship: p.x=ShipX+7.6; p.y=ShipY; p.yaw=Round/2.; break;
    case Bumpers: p.x=RinkX-RinkL-3.; p.y=RinkY; p.yaw=0.; break;
    case Wheel: p.x=WheelX; p.y=WheelY-9.2; p.yaw=Round/4.; break;
    case Logs: p.x=Flume::GateX; p.y=Flume::GateY; p.z=Ground+Flume::Landing; p.yaw=0.; break;
    default: break;
    }
    return p;
}

Park::Ride Park::Near(const Game& g) const
{
    if(on!=None || g.active!=Foot || g.airborne || g.rail.aboard>=0 || g.space.Busy() || g.riding>=0) return None;
    const Pose& p=g.fleet[Foot];
    if(p.x<at::KX(-675.) || p.x>at::KX(-540.) || p.y<at::KY(60.) || p.y>at::KY(152.)) return None;
    if(p.x>DeckX0-.5 && p.x<DeckX1+.5 && p.y>DeckY0-.3 && p.y<DeckY1+.5 && p.z>Ground+.6) return Platform()>=0?Draak:None;
    if(std::hypot(p.x-HorseX,p.y-HorseY)<10.4) return Horses;
    const struct { Ride ride; double reach; } gates[]={{Swings,3.6},{Tower,3.6},{Ship,3.6},{Bumpers,3.8},{Wheel,3.6}};
    for(const auto& q:gates) { const Pose e=Gate(q.ride); if(std::hypot(p.x-e.x,p.y-e.y)<q.reach && std::abs(p.z-e.z)<1.5) return q.ride; }
    if(std::abs(p.x-Flume::GateX)<2.4 && std::abs(p.y-Flume::GateY)<3.6 && std::abs(p.z-Ground)<1.2) return stream.Standing()>=0?Logs:None;
    // On the floor among the bumper cars counts too.
    if(std::abs(p.x-RinkX)<RinkL+1. && std::abs(p.y-RinkY)<RinkW+1.) return Bumpers;
    return None;
}

bool Park::Asks() const
{
    if(on==None || leaving) return false;
    if(on==Logs) return stream.logs[train].open;
    return on!=Draak || dragon.trains[train].phase==CoasterTrain::Open;
}

bool Park::Use(Game& g)
{
    if(on!=None) {
        if(clock<.4) return true;
        if(on==Draak) {
            const CoasterTrain& t=dragon.trains[train];
            if(t.phase==CoasterTrain::Open || (t.phase==CoasterTrain::Closing && t.clock<1.8 && clock>3.)) Drop(g);
            else { cheer=1.8; ++cheers; }                // nobody gets out up there: arms up!
        } else if(on==Logs) {
            if(stream.logs[train].open && clock>3.) Drop(g); else { cheer=1.8; ++cheers; }
        } else if(on==Bumpers || on==Horses || leaving) Drop(g);
        else if(With(on)) Leap(g);                       // his friend stays in, and the ride goes on for him
        else { leaving=true; ++bells; }
        return true;
    }
    const Ride to=Near(g);
    if(to==None) return treats.Use(g);
    if(asks==to) { g.sound=Cue::Chime; return true; }          // he presses again because it takes so long: it is coming; whoever walks away does not want to any more
    if(With(to) && !Rests(to)) { asks=to; ++bells; ++calls; g.sound=Cue::Chime; return true; }        // it comes to rest for him, and then he is in
    Board(g,to);
    return true;
}

// In, beside his friend when there is one.
void Park::Board(Game& g,Ride to)
{
    const Pose& p=g.fleet[Foot];
    clock=0.; leaving=more=false; cheer=0.; seat=0; asks=None;
    if(to==Draak) {
        train=Platform();
        CoasterTrain& t=dragon.trains[train];
        t.phase=CoasterTrain::Open; t.clock=0.;
    } else if(to==Logs) { train=stream.Standing(); stream.logs[train].clock=0.; }
    const int by=First(to,Trains(to)?train:-1);
    if(to==Bumpers) {
        double best=1e9;
        for(int i=0;i<BumperCount;i++) if(!Mated(to,i)) { const double d=std::hypot(cars[size_t(i)].x-p.x,cars[size_t(i)].y-p.y); if(d<best) { best=d; seat=i; } }
    } else if(by>=0) seat=Beside(to,by);
    else if(to==Horses || to==Swings) {
        double best=1e9;
        for(int i=0;i<(to==Horses?HorsesOut:SwingSeats);i++) if(!Taken(to,i)) {
            const Perched s=Place(to,i);
            const double d=std::hypot(s.x-p.x,s.y-p.y);
            if(d<best) { best=d; seat=i; }
        }
    } else if(to==Ship) seat=5;
    else if(to==Logs) seat=1;
    else if(to==Wheel) {
        // The cabin that is down.
        double low=1e9;
        for(int i=0;i<Cabins;i++) { const double z=Place(to,i*2).z; if(z<low) { low=z; seat=i*2; } }
    } else if(to==Tower) { if(lift!=Down) { lift=Down; } stage=0.; }
    on=to; berths[Dock(to,train)].wants=true;
    ++boards; ++bells;
    g.sound=Cue::Aboard;
    Carry(g);
}

void Park::Drop(Game& g)
{
    if(on==None) return;
    Pose out=Gate(on);
    // Two who get out together stand beside each other, not in one place.
    if(self>=0) for(const Mate& m:mates) if(m.here) { const double side=self&1?.55:-.55; out.x-=std::sin(out.yaw)*side; out.y+=std::cos(out.yaw)*side; break; }
    g.fleet[Foot]=out;
    on=None; leaving=more=coming=false; clock=0.; cheer=0.;
    ++offs;
    g.sound=Cue::Switch;
}

void Park::Off() { on=asks=None; leaving=more=coming=false; clock=0.; cheer=0.; }

double Park::Pace() const
{
    switch(on) {
    case Draak: return dragon.trains[train].v;
    case Horses: return rate[Horses]*HorseR;
    case Swings: return rate[Swings]*(SwingR+SwingL*std::sin(fling));
    case Tower: return std::abs(sink);
    case Ship: return std::abs(sway*std::cos(phase))*1.05*ShipArm;
    case Bumpers: return std::hypot(cars[size_t(seat)].vx,cars[size_t(seat)].vy);
    case Wheel: return std::abs(rate[Wheel])*WheelR;
    case Logs: return stream.logs[train].v;
    default: return 0.;
    }
}

void Park::Carry(Game& g)
{
    const Perched s=Seat();
    Pose& p=g.fleet[Foot];
    p.x=s.x; p.y=s.y; p.z=s.z-.25;
    p.yaw=std::atan2(s.fy,s.fx);
    if(s.uz<0. && on==Draak) p.yaw=std::atan2(-s.fy,-s.fx);
    p.pitch=0.; p.bank=0.; p.speed=0.; p.vz=0.;
    g.airborne=false;
}

// ---- The bumper cars: a heavy round thing on a slippery steel floor, with one driven wheel in front.
void Park::Bump(double dt,const Control* his)
{
    const int mine=on==Bumpers?seat:-1;
    std::array<double,BumperCount> drive{};
    // Whose is which. With a friend on the floor it is a round of its own: it ends with a bell, and then once more.
    std::array<int,BumperCount> whose{}; std::array<int,BumperCount> crowd{}; int folk=0,friends=0;
    for(int i=0;i<BumperCount;i++) { whose[size_t(i)]=Owner(i); folk+=whose[size_t(i)]>=0; friends+=whose[size_t(i)]>=0 && whose[size_t(i)]<Mates; }
    if(folk>1) { const double was=rink; rink+=dt; if(was<RinkRound && rink>=RinkRound) { ++rounds; ++bells; } if(rink>RinkRound+RinkRest) rink=0.; } else rink=0.;
    for(int p=0;p<BumperCount;p++) if(whose[size_t(p)]>=0) for(int i=0;i<BumperCount;i++) crowd[size_t(p)]+=whose[size_t(i)]<0 && std::hypot(cars[size_t(i)].x-cars[size_t(p)].x,cars[size_t(i)].y-cars[size_t(p)].y)<4.2;
    // A car that somebody else decides about goes where it is over there, a moment further on; after a bump that was felt here it first flies off by itself.
    const auto others=[&](int i) { return whose[size_t(i)]>=0?i!=mine:!leads; };
    for(int i=0;i<BumperCount;i++) {
        Bumper& b=cars[size_t(i)];
        b.spark=std::max(0.,b.spark-dt); b.laugh=std::max(0.,b.laugh-dt);
        Follows& f=far[size_t(i)]; f.age+=dt; f.struck+=dt; f.felt+=dt; f.loose=std::max(0.,f.loose-dt);
        if(others(i)) {
            const auto stays=[&] { b.x=std::clamp(b.x,RinkX-RinkL+BumperR,RinkX+RinkL-BumperR); b.y=std::clamp(b.y,RinkY-RinkW+BumperR,RinkY+RinkW-BumperR); };        // whatever came over the line: on the floor
            if(f.age>1.5) { b.vx-=b.vx*std::min(1.,dt*3.); b.vy-=b.vy*std::min(1.,dt*3.); b.spin-=b.spin*std::min(1.,dt*3.); b.x+=b.vx*dt; b.y+=b.vy*dt; b.yaw=Around(b.yaw+b.spin*dt); stays(); continue; }
            const double t=std::min(f.age,.3),k=(1.-std::exp(-dt*13.))*(1.-Soft(0.,.25,f.loose)),bent=f.yaw+f.spin*t;
            b.vx+=(f.vx-b.vx)*k; b.vy+=(f.vy-b.vy)*k; b.spin+=(f.spin-b.spin)*k; b.wheel+=(f.wheel-b.wheel)*std::min(1.,dt*9.);
            b.x+=b.vx*dt; b.y+=b.vy*dt; b.yaw=Around(b.yaw+b.spin*dt);
            b.x+=(f.x+f.vx*t-b.x)*k; b.y+=(f.y+f.vy*t-b.y)*k; b.yaw=Around(b.yaw+Around(bent-b.yaw)*k); stays();
            continue;
        }
        double gas=0.,steer=0.,hunts=0.;
        if(i==mine) {
            if(his && !RinkRests()) { gas=std::clamp(his->go,0.,1.)-std::clamp(his->brake,0.,1.)*.8; steer=std::clamp(his->steer,-1.,1.);
                // His friend a little beside his nose: the car helps him to hit, and goes for it. Does he steer away himself, then it does nothing.
                if(gas>.3) for(int k=0;k<BumperCount;k++) if(const int who=whose[size_t(k)]; k!=i && who>=0 && who<Mates) {
                    const Bumper& he=cars[size_t(k)]; const double x=he.x+he.vx*.25-b.x,y=he.y+he.vy*.25-b.y,d=std::hypot(x,y),off=Around(std::atan2(y,x)-b.yaw),share=Soft(7.,3.5,d)*Soft(2.1,.8,std::abs(off));
                    if(share>hunts && steer*off>-.25) { hunts=share; steer=std::clamp(steer+off*1.1*share,-1.,1.); }
                }
            }
        } else {
            // They drive about, look where there is room, and every now and then somebody comes for him.
            b.think-=dt; b.back=std::max(0.,b.back-dt);
            if(b.think<=0.) {
                b.think=1.2+2.6*Rand();
                b.aimX=RinkX+(2.*Rand()-1.)*(RinkL-2.); b.aimY=RinkY+(2.*Rand()-1.)*(RinkW-2.);
                if(folk) {
                    int one=int(Rand()*folk),p=0; for(int k=0;k<BumperCount;k++) if(whose[size_t(k)]>=0 && one--==0) { p=k; break; }
                    const Bumper& he=cars[size_t(p)];
                    // Two who are after each other have the floor to themselves more often.
                    if(crowd[size_t(p)]<2 && Rand()<(friends?.24:.42)) { b.aimX=he.x; b.aimY=he.y; }
                    else if(std::hypot(b.aimX-he.x,b.aimY-he.y)<6.) { b.aimX=2.*RinkX-b.aimX; b.aimY=2.*RinkY-b.aimY; }      // enough of them round him: the other half
                }
                if(std::hypot(b.vx,b.vy)<.4) b.back=.9;
            }
            const double off=Around(std::atan2(b.aimY-b.y,b.aimX-b.x)-b.yaw);
            steer=std::clamp(off*1.4,-1.,1.); gas=std::abs(off)>1.7?.45:.8;
            if(b.back>0.) { gas=-.7; steer=-steer; }
            if(Calls(Bumpers) || RinkRests()) gas=0.;       // they wait until he sits
        }
        drive[size_t(i)]=gas;
        b.wheel+=(steer*.95-b.wheel)*std::min(1.,dt*9.);
        const double cs=std::cos(b.yaw),sn=std::sin(b.yaw);
        double ahead=b.vx*cs+b.vy*sn,side=-b.vx*sn+b.vy*cs;
        const double top=i==mine?4.1+.7*hunts:3.1;
        const double want=gas*top*(gas<0.?.7:1.);
        ahead+=std::clamp((want-ahead)*2.6,-6.,gas!=0.?4.6:2.2)*dt;
        side-=side*std::min(1.,3.4*dt);
        const double bend=b.wheel*std::clamp(ahead/1.15,-2.,2.)*(1.+.7*hunts);      // for his friend it turns shorter: they do not circle round each other
        b.spin+=(bend-b.spin)*std::min(1.,dt*6.);
        b.vx=ahead*cs-side*sn; b.vy=ahead*sn+side*cs;
        b.yaw=Around(b.yaw+b.spin*dt); b.x+=b.vx*dt; b.y+=b.vy*dt;
    }
    const auto hit=[&](Bumper& b,double hard,double px,double py,int who,int other) {
        if(hard<.55) return;
        b.spark=std::max(b.spark,.35+.12*hard);
        if(who!=mine) b.laugh=1.4;
        const bool he=mine>=0 && (who==mine || other==mine);   // other is -1 at the fence, and so is mine when he does not sit in one
        if(he || hard>1.4) { ++bangs; bangX=px; bangY=py; bangHard=hard; bangHis=he; }
    };
    for(int i=0;i<BumperCount;i++) for(int j=i+1;j<BumperCount;j++) {
        Bumper &a=cars[size_t(i)],&b=cars[size_t(j)];
        const bool ours=i==mine || j==mine;
        if(!ours && (others(i) && others(j))) continue;                     // that is between others
        const double dx=b.x-a.x,dy=b.y-a.y,d=std::hypot(dx,dy);
        if(d>=2.*BumperR || d<1e-6) continue;
        const double nx=dx/d,ny=dy/d,deep=2.*BumperR-d;
        a.x-=nx*deep*.5; a.y-=ny*deep*.5; b.x+=nx*deep*.5; b.y+=ny*deep*.5;
        // Whoever bumped him makes room again, forwards or backwards: he must never sit in a heap.
        if(ours && whose[size_t(i==mine?j:i)]<0) {
            Bumper& o=i==mine?b:a;
            const double from=i==mine?1.:-1.,faces=(std::cos(o.yaw)*nx+std::sin(o.yaw)*ny)*from;
            o.aimX=RinkX+std::clamp(o.x+nx*from*7.-RinkX,-RinkL+2.,RinkL-2.); o.aimY=RinkY+std::clamp(o.y+ny*from*7.-RinkY,-RinkW+2.,RinkW-2.);
            o.think=2.+Rand(); o.back=faces<.25?.9:0.;
        }
        double come=(a.vx-b.vx)*nx+(a.vy-b.vy)*ny;
        // Two friends who keep pushing nose to nose: after a moment the springs have had enough of it. Boing.
        const int pal=i==mine?j:i; const bool pals=ours && whose[size_t(pal)]>=0; if(pals && come>-.4 && come<1.6 && far[size_t(pal)].felt>.8) come=1.6;
        if(come<=0.) continue;
        // Thick rubber: they come apart nearly as fast as they met, and a hit beside the middle turns them.
        // Two friends: springs under the rubber. However slowly they push against each other, it throws them apart, so nobody sits stuck.
        const double push=pals && come>.25?std::max(come*.92,come*.46+1.05):come*.92;
        const Bumper wasA=a,wasB=b;
        a.vx-=nx*push; a.vy-=ny*push; b.vx+=nx*push; b.vy+=ny*push;
        const double slide=(-(a.vx-b.vx)*ny+(a.vy-b.vy)*nx);
        const double lever=std::sin(Around(std::atan2(ny,nx)-a.yaw)),leverB=std::sin(Around(std::atan2(-ny,-nx)-b.yaw));
        a.spin=std::clamp(a.spin-lever*come*.75-slide*.12,-3.4,3.4); b.spin=std::clamp(b.spin-leverB*come*.75-slide*.12,-3.4,3.4);
        hit(a,come,a.x+nx*BumperR,a.y+ny*BumperR,i,j); if(b.laugh<=0. && come>.55 && j!=mine) b.laugh=1.4;
        // Whoever feels it says so: to the friend whose car it was, or to the one who decides about the others.
        const auto passes=[&](int car,const Bumper& was,const Bumper& now) {
            if(!others(car)) return;
            Follows& f=far[size_t(car)]; const int who=whose[size_t(car)]; const bool bop=ours && who<Mates && who>=0 && come>.8 && f.felt>.6,fresh=f.struck>.3 || bop; f.struck=0.; if(come>.4) f.loose=.32;
            if(bop) { f.felt=0.; ++bops; bopped=who; bopHard=come; bopX=a.x+nx*BumperR; bopY=a.y+ny*BumperR; }
            if(ours && come>.4 && fresh && knocks.size()<12) knocks.push_back({who,car,now.vx-was.vx,now.vy-was.vy,now.spin-was.spin,come,a.x+nx*BumperR,a.y+ny*BumperR});
        };
        passes(i,wasA,a); passes(j,wasB,b);
    }
    for(int i=0;i<BumperCount;i++) if(!others(i)) {
        Bumper& b=cars[size_t(i)];
        const auto wall=[&](double& at,double& v,double mid,double half,double face,double along) {
            const double most=half-BumperR,off=at-mid,out=std::copysign(1.,off);
            if(std::abs(off)<=most) return;
            at=mid+out*most;
            const double come=v*out;
            // Whoever keeps his foot down against the boards is not stuck: the rubber turns him along them, the way he steers.
            if(drive[size_t(i)]>.1 && face*out>.1) {
                // In a corner two boards would hold each other in balance: there it turns to the middle of the floor.
                const bool corner=std::abs(b.x-RinkX)>RinkL-BumperR-.5 && std::abs(b.y-RinkY)>RinkW-BumperR-.5;
                const double turn=corner?Around(std::atan2(RinkY-b.y,RinkX-b.x)-b.yaw):along*out;
                const double way=std::abs(b.wheel)>.15?std::copysign(1.,b.wheel):turn>=0.?1.:-1.;
                b.spin=std::clamp(b.spin+way*(8.+8.*std::abs(b.wheel))*face*out*dt,-3.4,3.4);
            }
            if(come>0.) { v=-std::max(.72*come,std::min(come,.45)); b.spin=std::clamp(b.spin+(Rand()-.5)*come*.8,-3.4,3.4); hit(b,come,b.x,b.y,i,-1); }
        };
        const double cs=std::cos(b.yaw),sn=std::sin(b.yaw);
        wall(b.x,b.vx,RinkX,RinkL,cs,sn); wall(b.y,b.vy,RinkY,RinkW,sn,-cs);
    }
}

void Park::Step(Game& g,const Control& c,double dt)
{
    const Pose& he=g.fleet[Foot];
    const bool foot=g.active==Foot && on==None && g.rail.aboard<0 && !g.space.Busy();
    bool near=on!=None || std::hypot(g.Player().x-HorseX,g.Player().y-at::KY(140.))<900.;
    for(const Mate& m:mates) near|=m.here;
    called=foot?Near(g):None;
    clock+=dt; cheer=std::max(0.,cheer-dt);
    treats.Step(g,dt);
    if(asks!=None && called!=asks) asks=None;                    // he walked on
    else if(asks!=None && Rests(asks)) Board(g,asks);
    Docks(g,dt);
    if(on!=None) {
        ridden[on]+=dt;
        // At the station and at the landing the same key means: once more!
        const bool home=(on==Draak && dragon.trains[train].phase==CoasterTrain::Open) || (on==Logs && stream.logs[train].open);
        if(c.jump && home && clock>3.) { if(!berths[Dock(on,train)].wants) { more=berths[Dock(on,train)].wants=true; ++bells; } }
        else if(c.jump && cheer<=0.) { cheer=1.8; if(on==Bumpers) ++hoots; else ++cheers; }
        if(!home) more=false;
    }

    // ---- De Draak. Its train stays while he is at the station, and it never comes at somebody on the track.
    bool there=foot && he.x>DeckX0-14. && he.x<DeckX1+16. && he.y>at::KY(122.) && he.y<at::KY(152.);
    unsigned dragons=0u,logged=0u,keeps=0u; bool shore=foot && std::abs(he.x-Flume::GateX)<5. && std::abs(he.y-Flume::GateY)<8.;
    for(const Mate& m:mates) { there|=m.at==Draak; shore|=m.at==Logs; if(m.on==Draak) dragons|=1u<<(m.train&1); if(m.on==Logs) logged|=1u<<(m.train%Flume::Logs); }
    for(int i=0;i<2;i++) if(CoasterTrain& t=dragon.trains[i]; t.phase==CoasterTrain::Open && Riders(Draak,i) && berths[Dock(Draak,i)].wants && berths[Dock(Draak,i)].away) { t.phase=CoasterTrain::Closing; t.clock=0.; }
    const bool track=foot && he.y>DeckY1+.1 && he.y<at::KY(149.) && he.x>at::KX(-642.) && he.x<at::KX(-560.) && he.z<7.;
    dragon.Step(dt,on==Draak?train:-1,there,track,dragons);
    if(foot && he.y>at::KY(139.) && he.x<at::KX(-430.)) for(const CoasterTrain& t:dragon.trains) for(int k=0;k<Dragon::Cars;k++) {
        const TrackPoint p=DragonAt(t.Car(k));
        const double dx=he.x-p.x,dy=he.y-p.y;
        if(std::abs(dx)>4. || std::abs(dy)>4. || std::abs(he.z+.6-p.z)>2.2 || t.v<.3) continue;
        const double along=dx*p.fx+dy*p.fy,rx=-p.fy,ry=p.fx,n=std::max(.2,std::hypot(rx,ry)),side=(dx*rx+dy*ry)/n;
        if(std::abs(along)>2.2 || std::abs(side)>1.9) continue;
        // A hand on his shoulder: aside he goes.
        const double push=std::copysign(std::min(1.95-std::abs(side),dt*9.),side==0.?1.:side);
        g.fleet[Foot].x+=rx/n*push; g.fleet[Foot].y+=ry/n*push;
    }

    // ---- The log ride. He gets out where he got in: when his log is back it waits for him.
    if(near) {
        for(int i=0;i<Flume::Logs;i++) if(const Berth& b=berths[Dock(Logs,i)]; stream.logs[i].open && Riders(Logs,i) && !(b.wants && b.away)) { keeps|=1u<<i; stream.logs[i].clock=0.; }
        stream.Step(dt,on==Logs?train:-1,shore,logged,keeps);
    }

    // ---- The others only move while somebody can see them.
    if(near) {
        const bool horse=Calls(Horses) || Still(Horses);
        rate[Horses]=Ease(rate[Horses],horse?0.:Riders(Horses)?.52:.42,dt*(horse?.42:.16));
        angle[Horses]=std::fmod(angle[Horses]+rate[Horses]*dt,Round);

        const bool rest=Calls(Swings) || Still(Swings) || Everybody(Swings);
        rate[Swings]=Ease(rate[Swings],rest?0.:.8,dt*(rest?.3:.11));
        angle[Swings]=std::fmod(angle[Swings]+rate[Swings]*dt,Round);
        double out=fling;
        for(int i=0;i<4;i++) out=std::atan(rate[Swings]*rate[Swings]*(SwingR+SwingL*std::sin(out))/G);
        fling+=(out-fling)*std::min(1.,dt*1.5);
        hoist=Ease(hoist,Soft(.02,.3,rate[Swings]),dt*.24);
        if(on==Swings && leaving && Everybody(Swings) && rate[Swings]<.015 && hoist<.03) Drop(g);

        const bool calm=Calls(Ship) || Still(Ship) || Everybody(Ship);
        pump+=(((calm?.02:1.08)-sway)*(calm?1.1:.16)-pump)*std::min(1.,dt*3.); sway=std::max(0.,sway+pump*dt);
        phase=std::fmod(phase+dt*1.05,Round);
        angle[Ship]=sway*std::sin(phase);
        if(on==Ship && leaving && Everybody(Ship) && sway<.07) Drop(g);

        // The big wheel: a whole round and another one, slower where the view is best. It stops with a cabin at the steps when he
        // stands there, and brings his own cabin down the shortest way when he has seen enough.
        {
            double want=.14; bool fetch=false;
            if(const int first=First(Wheel); first>=0) {
                const double under=Around(first/2*Round/Cabins-angle[Wheel]+Round/4.);    // 0: his cabin is down
                const bool all=Everybody(Wheel); fetch=all || Still(Wheel);       // everybody wants out, a friend wants in, or he only just sat down: his cabin comes all the way down
                if(fetch) { want=std::copysign(std::min(.55,.012+std::sqrt(2.*.16*std::abs(under))),under); if(std::abs(under)<.004) { if(on==Wheel && leaving && all) Drop(g); want=0.; } }
                else want=.17-.115*Soft(2.5,3.05,std::abs(under));
            } else if(Calls(Wheel)) {
                const double step=Round/Cabins,to=std::fmod(angle[Wheel]+Round,step),left=to<1e-3 || to>step-1e-3?0.:step-to;   // to the next cabin (3 of 12 lies straight down)
                want=std::min(.14,left<=0.?0.:.006+std::sqrt(2.*.03*left));
            }
            rate[Wheel]=Ease(rate[Wheel],want,dt*(fetch?.24:.07));
            angle[Wheel]=std::fmod(angle[Wheel]+rate[Wheel]*dt,Round);
        }

        // The tower: slowly up, a moment to look, and down.
        stage+=dt;
        const bool done=Everybody(Tower), hold=Calls(Tower) || done || Still(Tower), full=Riders(Tower)>0;
        if(hold && lift!=Down && lift!=Fall) { lift=Down; stage=0.; }
        if(hold && !Calls(Tower)) stage=0.;
        switch(lift) {
        case Down:
            sink=Ease(sink,high>0.?-std::min(6.,.4+high*1.3):0.,dt*9.);
            high=std::max(0.,high+sink*dt);
            if(high>0.) stage=0.;
            else { sink=0.; if(on==Tower && leaving && done) { Drop(g); break; } if(!hold && stage>(full?.8:7.)) { lift=Up; stage=0.; } }
            break;
        case Up: {
            const double left=TowerHigh-high;
            sink=Ease(sink,std::min(5.2,.04+std::sqrt(2.*1.5*std::max(0.,left))),dt*(left>9.?1.8:4.)); high+=sink*dt;
            if(left<.02) { lift=Top; stage=0.; sink=0.; }
            break; }
        case Top: if(stage>2.6) { lift=Fall; stage=0.; ++falls; } break;
        case Fall:
            // Free fall, and then magnets that push harder the faster it goes.
            if(high>13.5) sink-=G*.96*dt; else sink=std::max(sink,-std::sqrt(.16+2.*23.6*std::max(0.,high-2.4)));
            high+=sink*dt;
            if(high<2.4) { lift=full && !out?Bob:Down; stage=0.; }
            break;
        case Bob: {
            // Once more, a little: up to the roofs and back.
            const double t=stage/7.,to=2.4+11.*std::pow(std::sin(std::min(1.,t)*Round/2.),2);
            sink=(to-high)/std::max(1e-4,dt); high=to;
            if(t>=1.) { lift=Down; stage=0.; sink=-.8; }
            break; }
        }
        Bump(dt,on==Bumpers && clock>.6?&c:nullptr);
    }
    Follow(g,dt);
    if(on!=None) Carry(g);
    // Up on its own feet a ride never runs him over: whoever walks among the bumper cars only gets a nudge.
    if(foot && std::abs(he.x-RinkX)<RinkL+.5 && std::abs(he.y-RinkY)<RinkW+.5) for(const Bumper& b:cars) {
        const double dx=he.x-b.x,dy=he.y-b.y,d=std::hypot(dx,dy);
        if(d<1.35 && d>1e-3) { g.fleet[Foot].x+=dx/d*std::min(1.35-d,dt*5.); g.fleet[Foot].y+=dy/d*std::min(1.35-d,dt*5.); }
    }
}

// ---- The picture.
void ParkView::Step(const Park& p,double dx,double dy,int wheel,double dt,bool fresh)
{
    if(p.on==Park::None) return;
    if(fresh) { lookX=lookY=0.; still=9.; zoom=1.; swing=0.; }
    if(dx!=0. || dy!=0.) still=0.; else still+=dt;
    lookX=std::clamp(lookX+dx,-2.7,2.7); lookY=std::clamp(lookY+dy,-.9,.8);
    // He let go of the mouse: after a while it looks ahead again, without any hurry.
    if(still>1.8) { const double k=1.-std::exp(-dt*1.6*Soft(1.8,3.2,still)); lookX-=lookX*k; lookY-=lookY*k; }
    if(wheel) zoom=std::clamp(zoom*std::pow(.88,double(wheel)),.75,2.2);
    const Perched s=p.Seat();
    struct V { double x,y,z; };
    const auto unit=[](V v) { const double n=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); return n<1e-9?V{1.,0.,0.}:V{v.x/n,v.y/n,v.z/n}; };
    const auto cross=[](V a,V b) { return V{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; };
    V eye{},way{},up{0.,0.,1.};
    fov=78.;
    // Does a friend sit beside him? Then the picture is of the two of them, wherever that is the nicest: it goes over into that by itself.
    const int pal=p.Buddy(); if(pal>=0) was=p.MatePlace(pal); else if(fresh) was=-1;
    const Perched mate=was>=0?p.Place(p.on,was):s;
    if(fresh) { both=pal>=0?1.:0.; front=0.; } else both+=std::clamp((pal>=0?1.:0.)-both,-dt*.8,dt*.8);
    // On which side of him that friend is.
    const double side=was<0?1.:(mate.x-s.x)*-s.fy+(mate.y-s.y)*s.fx>=0.?1.:-1.;
    const double cs=std::cos(std::atan2(s.fy,s.fx)),sn=std::sin(std::atan2(s.fy,s.fx));
    switch(p.on) {
    case Park::Draak: {
        // From just behind and above his head, along the line itself: so it climbs, dives and rolls as the train does,
        // but in an ordinary bend the horizon leans over less than the rails do.
        const CoasterTrain& t=p.dragon.trains[p.train];
        const double here=t.Car(0)-.25,back=2.5*zoom,rise=.98+.5*(zoom-1.);
        const TrackPoint q=DragonAt(here-back),a=DragonAt(here+4.),b=DragonAt(here+9.);
        eye={q.x+q.ux*rise,q.y+q.uy*rise,q.z+q.uz*rise};
        const V aim{(a.x+b.x)*.5+(a.ux+b.ux)*.12,(a.y+b.y)*.5+(a.uy+b.uy)*.12,(a.z+b.z)*.5+(a.uz+b.uz)*.12};
        way=unit({aim.x-eye.x,aim.y-eye.y,aim.z-eye.z});
        const TrackPoint m=DragonAt(here-.8);
        // All the way round in the loop and the corkscrew: how much follows from how far over it goes in the next metres.
        double over=0.;
        for(int i=-4;i<=4;i++) { const TrackPoint w=DragonAt(here+i*3.5); over+=Soft(.62,.2,w.uz)*(1.-std::abs(i)*.2)/5.; }
        const double share=.6+.4*Soft(0.,.35,over);
        const V flat=unit(cross(way,cross({0.,0.,1.},way)));
        // Up the chain there is only sky ahead: there it comes up beside him and looks past him, over the bay and the bridge.
        const double calm=Soft(67.,85.,here)*Soft(145.,128.,here),run=std::max(1e-6,std::hypot(m.fx,m.fy)),hx=m.fx/run,hy=m.fy/run;
        const V bay=unit({hx*.82-hy*.57,hy*.82+hx*.57,.13-.20*Soft(75.,130.,here)});
        eye={eye.x+(m.ux*.8+hy*1.)*calm,eye.y+(m.uy*.8-hx*1.)*calm,eye.z+m.uz*.8*calm};
        way=unit({way.x+(bay.x-way.x)*calm,way.y+(bay.y-way.y)*calm,way.z+(bay.z-way.z)*calm});
        if(both>0.) {
            // Up the chain there is all the time in the world to look at each other: slowly round to the front of the car, and back before the top.
            const double k=both*Soft(66.,84.,here)*Soft(132.,116.,here),bent=k*2.75;
            const V rt{-hy,hx,0.},mid{m.x+rt.x*(p.seat%2?-.42:.42),m.y+rt.y*(p.seat%2?-.42:.42),m.z+.25};
            if(k>0.) {
                const double d=(2.9-.95*Soft(.55,1.,k))*zoom,back2=std::cos(bent),out=std::sin(bent);
                const V e{mid.x-m.fx*back2*d-rt.x*out*d*.9,mid.y-m.fy*back2*d-rt.y*out*d*.9,mid.z-m.fz*back2*d+.95};
                const double in=Soft(0.,.35,k); const V to=unit({mid.x-e.x,mid.y-e.y,mid.z+.1-e.z});
                eye={eye.x+(e.x-eye.x)*in,eye.y+(e.y-eye.y)*in,eye.z+(e.z-eye.z)*in}; way=unit({way.x+(to.x-way.x)*in,way.y+(to.y-way.y)*in,way.z+(to.z-way.z)*in});
            }
        }
        up=unit({flat.x+(m.ux-flat.x)*share*(1.-calm),flat.y+(m.uy-flat.y)*share*(1.-calm),flat.z+(m.uz-flat.z)*share*(1.-calm)});
        fov=80.+9.*Soft(10.,27.,t.v);
        break; }
    case Park::Horses: {
        // Beside and behind his horse, from the edge of the floor.
        const double ox=(s.x-Park::HorseX)/Park::HorseR,oy=(s.y-Park::HorseY)/Park::HorseR;
        const double level=Park::Ground+1.62;
        eye={s.x-cs*3.3*zoom+ox*2.1*zoom,s.y-sn*3.3*zoom+oy*2.1*zoom,level+1.15};
        way=unit({s.x+cs*3.-ox*.9-eye.x,s.y+sn*3.-oy*.9-eye.y,level+.35-eye.z});
        fov=74.;
        break; }
    case Park::Swings: {
        eye={s.x-s.fx*3.6*zoom+s.ux*.9-0.,s.y-s.fy*3.6*zoom+s.uy*.9,s.z+1.2+s.uz*.5};
        const double ox=std::cos(std::atan2(s.y-Park::SwingY,s.x-Park::SwingX)),oy=std::sin(std::atan2(s.y-Park::SwingY,s.x-Park::SwingX));
        eye.x+=ox*.9; eye.y+=oy*.9;
        way=unit({s.fx*.96+ox*.1,s.fy*.96+oy*.1,-.14});
        fov=80.;
        if(both>0.) {
            // From outside the ring, flying along a little ahead of the two of them: their faces, slowly nearer and further round, with the whole fair behind.
            const V c{(s.x+mate.x)*.5,(s.y+mate.y)*.5,(s.z+mate.z)*.5+.15}; const double n=std::max(.1,std::hypot(c.x-Park::SwingX,c.y-Park::SwingY)),cx=(c.x-Park::SwingX)/n,cy=(c.y-Park::SwingY)/n;
            const double way2=s.fx*-cy+s.fy*cx>=0.?1.:-1.,a=.66-.38*std::cos(p.clock*.21),d=4.3*zoom,co=std::cos(a)*d,si=std::sin(a)*d*way2; const V e{c.x+cx*co-cy*si,c.y+cy*co+cx*si,c.z+1.05},to=unit({c.x-e.x,c.y-e.y,c.z+.25-e.z}); const double k=Soft(0.,1.,both);
            eye={eye.x+(e.x-eye.x)*k,eye.y+(e.y-eye.y)*k,eye.z+(e.z-eye.z)*k}; way=unit({way.x+(to.x-way.x)*k,way.y+(to.y-way.y)*k,way.z+(to.z-way.z)*k}); fov=80.-6.*k;
        }
        break; }
    case Park::Tower: {
        const double rx=-s.fy,ry=s.fx;
        // From beside him: his face against De Draak and the bay, and the ground that falls away under his feet.
        eye={s.x-s.fx*.1*zoom-rx*2.35*side*zoom,s.y-s.fy*.1*zoom-ry*2.35*side*zoom,s.z+1.6};        // over the bars of the empty seat
        way=unit({s.fx*.62+rx*side,s.fy*.62+ry*side,-.26-.2*Soft(4.,30.,p.high)});
        fov=80.;
        // With a friend beside him: as soon as it goes up the picture comes round to the front, and there they are, with their feet over nothing, and it stays there when they are down again and laugh; it slides past them a little, so the island goes by behind.
        if(both>0.) {
            const bool soon=(front>.5 && !p.leaving) || p.lift==Park::Top || p.lift==Park::Fall || p.lift==Park::Bob || (p.lift==Park::Up && p.high>1.2);
            front+=((soon?1.:0.)-front)*std::min(1.,dt*(soon?1.9:1.1)); const double k=both*Soft(0.,1.,front);
            const V c{(s.x+mate.x)*.5,(s.y+mate.y)*.5,(s.z+mate.z)*.5+.45}; const double a0=std::atan2(eye.y-c.y,eye.x-c.x),a1=std::atan2(s.fy+mate.fy,s.fx+mate.fx)-(.42+.20*std::cos(p.clock*.45))*side,far1=3.1*zoom,far0=std::hypot(eye.x-c.x,eye.y-c.y);
            const double a=a0+Around(a1-a0)*k,d=far0+(far1-far0)*k; const V e{c.x+d*std::cos(a),c.y+d*std::sin(a),eye.z+(c.z+.75-eye.z)*k}, to=unit({c.x-e.x,c.y-e.y,c.z-e.z});
            eye=e; way=unit({way.x+(to.x-way.x)*k,way.y+(to.y-way.y)*k,way.z+(to.z-way.z)*k}); fov=80.-8.*k;
        } else front=0.;
        break; }
    case Park::Logs: {
        // Behind the log and above it, over the stream. The log tips over the edge at once; the lens takes the hill in one long bow.
        const double at=p.stream.logs[p.train].s;
        double ez=0.,az=0.;
        for(int i=-3;i<=3;i++) { ez+=FlumeAt(at-3.6*zoom+i*1.3).z/7.; az+=FlumeAt(at+2.6+i*1.3).z/7.; }
        const FlumeSpot q=FlumeAt(at-3.6*zoom),a=FlumeAt(at+1.6),b=FlumeAt(at+3.4);
        // Through the corners it cuts a little inside.
        const FlumeSpot q2=FlumeAt(at-2.4*zoom),q3=FlumeAt(at-4.8*zoom);
        const double wantZ=std::max(ez,p.stream.logs[p.train].v>6.?q.z:-9.)+2.05,lookZ=az+.55;
        if(fresh) { glideZ=wantZ; aimZ=lookZ; glideV=aimV=0.; }
        glideV+=((wantZ-glideZ)*75.-glideV*17.)*dt; glideZ+=glideV*dt; aimV+=((lookZ-aimZ)*75.-aimV*17.)*dt; aimZ+=aimV*dt;
        eye={(q.x+q2.x+q3.x)/3.,(q.y+q2.y+q3.y)/3.,std::max(glideZ,q.z+1.1)};
        way=unit({(a.x+b.x)*.5-eye.x,(a.y+b.y)*.5-eye.y,aimZ-eye.z});
        fov=78.+5.*Soft(4.,11.,p.stream.logs[p.train].v);
        if(both>0.) {
            // Up the belt there is time to look at each other, and after the splash to laugh at who is wettest: round to the bow, and back before anything happens.
            const double k=both*std::max(Soft(FlumeMark(0)-5.,FlumeMark(0)+2.,at)*Soft(FlumeMark(1)-1.,FlumeMark(1)-8.,at),Soft(FlumeMark(3)+3.,FlumeMark(3)+7.,at)*Soft(FlumeMark(3)+16.,FlumeMark(3)+11.,at));
            if(k>0.) {
                const double bent=k*2.62,d=(3.5-.55*Soft(.55,1.,k))*zoom,n=std::max(1e-6,std::hypot(s.fx,s.fy)),hx=s.fx/n,hy=s.fy/n; const V c{(s.x+mate.x)*.5,(s.y+mate.y)*.5,(s.z+mate.z)*.5+.35};
                const V e{c.x-s.fx*std::cos(bent)*d+hy*std::sin(bent)*d*.9,c.y-s.fy*std::cos(bent)*d-hx*std::sin(bent)*d*.9,c.z-s.fz*std::cos(bent)*d+1.30},to=unit({c.x-e.x,c.y-e.y,c.z+.10-e.z}); const double in=Soft(0.,.35,k);
                eye={eye.x+(e.x-eye.x)*in,eye.y+(e.y-eye.y)*in,eye.z+(e.z-eye.z)*in}; way=unit({way.x+(to.x-way.x)*in,way.y+(to.y-way.y)*in,way.z+(to.z-way.z)*in}); fov-=6.*in;
            }
        }
        break; }
    case Park::Wheel: {
        // From behind him, out over the bay; the cabin hangs level.
        eye={s.x-.9-1.2*zoom,s.y-1.05,s.z+1.1};        // just under the hem of its roof, so the horizon stays free
        way=unit({.80,.60,-.10-.08*Soft(8.,30.,s.z)});          // past the spokes, over De Draak and the bay
        fov=80.;
        if(both>0.) {
            // Two sit across from each other: from the open side both faces, low down; and high up over their heads the whole island.
            const double k=Soft(0.,1.,both)*(1.-.75*Soft(26.,38.,s.z)); const V c{(s.x+mate.x)*.5,s.y,s.z+.35},e{c.x+.55,c.y-2.7*zoom,c.z+.75},to=unit({c.x-e.x,c.y-e.y,c.z-e.z});
            eye={eye.x+(e.x-eye.x)*k,eye.y+(e.y-eye.y)*k,eye.z+(e.z-eye.z)*k}; way=unit({way.x+(to.x-way.x)*k,way.y+(to.y-way.y)*k,way.z+(to.z-way.z)*k}); fov=80.-8.*k;
        }
        break; }
    case Park::Ship: {
        // It swings with him, only not quite so far.
        // With a friend beside him from the middle, so that both are in it.
        const double t=p.angle[Park::Ship]*.78,mid=.45+((s.x+mate.x)*.5-s.x-.45)*both;
        // A little round behind his own shoulder: so he looks his friend in the face, and past him over the bow.
        const double own=s.x>=mate.x?1.:-1.,b=.72*both,bc=std::cos(b),bs=std::sin(b)*own;
        eye={s.x+mid+bs*2.75*zoom,s.y-s.fy*2.75*zoom*bc+s.uy*1.42,s.z-s.fz*2.75*zoom*bc+s.uz*1.42};
        way=unit({-.06*(1.-both)-std::sin(b*.82)*own,std::cos(t-.27)*std::cos(b*.82),std::sin(t-.27)*std::cos(b*.82)});
        fov=80.;
        if(both>0.) {
            // From over the rail, a little ahead of their bench: both faces, and behind them the stern that goes up into the sky and down again.
            const double k=Soft(0.,1.,both); const V c{(s.x+mate.x)*.5,s.y,s.z},e{c.x+own*2.15*zoom,c.y+s.fy*2.05*zoom+s.uy*1.40,c.z+s.fz*2.05*zoom+s.uz*1.40},to=unit({c.x-e.x,c.y+s.uy*.50-e.y,c.z+s.uz*.50-e.z});
            eye={eye.x+(e.x-eye.x)*k,eye.y+(e.y-eye.y)*k,eye.z+(e.z-eye.z)*k}; way=unit({way.x+(to.x-way.x)*k,way.y+(to.y-way.y)*k,way.z+(to.z-way.z)*k}); fov=80.-4.*k;
        }
        break; }
    default: {
        // Behind his bumper car. It spins faster than a picture should: the lens takes its time.
        const Bumper& b=p.cars[size_t(p.seat)];
        if(fresh) { turned=b.yaw; swing=0.; midX=b.x; midY=b.y; goX=goY=0.; }
        const double left=Around(b.yaw-turned),goal=std::clamp(left*2.2,-1.15,1.15);
        swing+=(goal-swing)*std::min(1.,dt*6.); turned=Around(turned+swing*dt);
        // A bang throws his car about, not the picture.
        goX+=((b.x-midX)*30.-goX*11.)*dt; goY+=((b.y-midY)*30.-goY*11.)*dt; midX+=goX*dt; midY+=goY*dt;
        const double c2=std::cos(turned),s2=std::sin(turned);
        eye={midX-c2*4.4*zoom,midY-s2*4.4*zoom,Park::Ground+2.75};
        // A step out over the boards at most, and past a post of the roof it stays on the inside.
        const auto within=[](double at,double mid,double most) { const double off=std::abs(at-mid),soft=2.2; return off<most-soft?at:mid+std::copysign(most-soft*std::exp(-(off-most+soft)/soft),at-mid); };
        const double ax=std::abs(eye.x-Park::RinkX),ay=std::abs(eye.y-Park::RinkY),px=Park::RinkL+.62,py=Park::RinkW+.62;
        eye.x=within(eye.x,Park::RinkX,Park::RinkL+.1+1.2*Soft(.9,2.8,std::abs(ay-py)));
        eye.y=within(eye.y,Park::RinkY,Park::RinkW+.1+1.2*Soft(.9,2.8,std::min(std::abs(ax-px),std::abs(ax-4.4))));
        way=unit({midX+c2*1.9-eye.x,midY+s2*1.9-eye.y,Park::Ground+.95-eye.z});
        fov=76.;
        break; }
    }
    // His own look round goes on top, about what is up for him.
    V right=unit(cross(up,way)); up=cross(way,right);
    const auto turn=[&](V v,const V& k,double a) { const double c=std::cos(a),sa=std::sin(a),d=(v.x*k.x+v.y*k.y+v.z*k.z)*(1.-c); const V w=cross(k,v); return V{v.x*c+w.x*sa+k.x*d,v.y*c+w.y*sa+k.y*d,v.z*c+w.z*sa+k.z*d}; };
    way=turn(way,up,lookX); right=cross(up,way);
    way=turn(way,right,-lookY); up=cross(way,right);
    x=eye.x; y=eye.y; z=eye.z;
    yaw=std::atan2(way.y,way.x); pitch=std::asin(std::clamp(way.z,-1.,1.));
    // Roll as Unreal has it: how far `up` leans to the right.
    const V level{-std::sin(yaw),std::cos(yaw),0.},over=cross(way,level);
    roll=std::atan2(up.x*level.x+up.y*level.y+up.z*level.z,up.x*over.x+up.y*over.y+up.z*over.z);
}
}
