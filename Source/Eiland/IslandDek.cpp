#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace dek
{
constexpr double Tau=6.283185307179586;
double Clamp(double v,double a,double b) { return std::min(b,std::max(a,v)); }
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
// The section of the wave: Tools/ship/sport.py, surf().
constexpr double Section[][2]={{0.,.82},{1.2,.84},{3.6,.95},{6.,1.18},{8.,1.55},{9.6,2.1},{11.,2.75},{12.2,3.25},{13.,3.42},{13.8,3.35},{14.6,3.}};
constexpr int Points=int(sizeof(Section)/sizeof(Section[0]));
}
using namespace dek;

double Dek::Wave(double w)
{
    for(int i=1;i<Points;i++) if(w<=Section[i][0] || i==Points-1) {
        const double k=Clamp((w-Section[i-1][0])/(Section[i][0]-Section[i-1][0]),0.,1.);
        return Section[i-1][1]+(Section[i][1]-Section[i-1][1])*k+.05;
    }
    return .9;
}
double Dek::Steep(double w) { return (Wave(w+.8)-Wave(w-.8))/1.6; }
double Dek::Tall(int kind) { constexpr double high[]={.51,.56,.52,.75,.83,.98}; return high[kind<0 || kind>5?0:kind]; }

bool Dek::Begin(Game& g,const char* nook)
{
    const Pose& me=g.fleet[Foot];
    if(!std::strcmp(nook,"klimmuur")) {
        does=Climb; at=0.; across=Clamp(me.x-LinerX,-WallHalf,WallHalf); high=.25; off=std::max(0.,WallY-(me.y-LinerY)); offSpeed=-2.; sideSpeed=0.; lowering=false; bell=-1; rung=0; pushing=0.;
        return true;
    }
    if(!std::strcmp(nook,"surfen")) {
        does=Surf; at=0.; u=Clamp(me.x-LinerX-WaveX,-WaveHalf,WaveHalf); w=WaveLow; vu=0.; vw=6.; air=.5; vair=3.4; trick=0.; tricks=0; carve=0.; ++launches;
        return true;
    }
    if(!std::strcmp(nook,"schaken")) { Party(me.x-LinerX,me.y-LinerY); return true; }
    if(!std::strcmp(nook,"sportveld")) { Throw(me.x-LinerX,me.y-LinerY,me.z,me.yaw); return true; }
    return false;
}

void Dek::Keys(Game& g,Control& c)
{
    if(does==Nothing) return;
    if(g.active!=Foot || g.riding>=0 || g.swim) { does=Nothing; return; }
    use=use || c.use; jump=jump || c.jump;
    c.use=c.jump=c.boost=c.build=false;
}

void Dek::Stop(Game& g) { does=Nothing; use=jump=false; g.fleet[Foot].speed=g.fleet[Foot].vz=0.; g.fleet[Foot].pitch=g.fleet[Foot].bank=0.; g.motion.lean=0.; }

bool Dek::Step(Game& g,const Control& c,double dt)
{
    throwing=std::max(0.,throwing-dt);
    if(does==Nothing) return false;
    if(g.active!=Foot || g.riding>=0 || g.swim) { does=Nothing; return false; }
    at+=dt;
    if(does==Climb) Climbing(g,c,dt); else Surfing(g,c,dt);
    use=jump=false;
    return true;
}

void Dek::Climbing(Game& g,const Control& c,double dt)
{
    Pose& me=g.fleet[Foot];
    const double go=Clamp(c.go-c.brake+c.up,-1.,1.),side=-Clamp(c.steer,-1.,1.);        // he looks south: his right hand is west
    if(use && at>.4) lowering=true;
    // ---- Away from the wall on his rope, and back against it.
    if(jump && off<.12 && !lowering) { offSpeed=5.2; sideSpeed=side*4.2; ++kicks; }
    const bool hangs=off>.05 || offSpeed>.01;
    if(hangs) {
        offSpeed-=11.5*dt; off+=offSpeed*dt; across+=sideSpeed*dt;
        if(off<=0.) { off=0.; offSpeed=0.; sideSpeed=0.; }
    }
    double rises=0.;
    if(lowering) rises=-Clamp(high*3.,1.2,5.5);
    else if(!hangs || off<.4) rises=go>0.?go*1.95:go*3.4;
    // Hand over hand: a pull, and a moment to reach.
    if(rises>0.) rises*=.62+.76*std::fabs(std::sin(climbed*3.1));
    const double was=high;
    high=Clamp(high+rises*dt,0.,WallTop);
    if(!hangs) across+=side*1.55*dt;
    across=Clamp(across,-WallHalf,WallHalf);
    climbed+=std::fabs(high-was)+(hangs?0.:std::fabs(side)*1.1*dt);
    // ---- The bells.
    int near=-1;
    if(high>WallTop-.5) for(int k=0;k<4;k++) if(std::fabs(across-(Rope0+k*RopeStep))<.62) near=k;
    if(near>=0 && near!=bell) { ++rang; rung|=1<<near; }
    bell=near;
    // ---- On top he wants to go on: over the edge, onto the roof.
    pushing=high>=WallTop-.01 && go>.4 && !hangs?pushing+dt:0.;
    over=false;
    if(pushing>.55) {
        over=true; Stop(g);
        g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+Clamp(across,-6.2,6.2); g.hoistTo.y=LinerY+124.9; g.hoistTo.z=RoofZ; g.hoistTo.yaw=Tau*.25;
        g.hoist=g.hoistTime=.85; g.hoistArc=.75;
        return;
    }
    if(high<=.001 && at>.5 && (lowering || go<-.4)) { Stop(g); me.z=Deck; return; }
    const double k=1.-std::exp(-dt*16.);
    me.x+=(LinerX+across-me.x)*k; me.y=LinerY+WallY-off; me.z+=(Deck+high-me.z)*(1.-std::exp(-dt*22.));
    me.yaw=Turned(me.yaw+Turned(Tau*.25-me.yaw)*k);
    me.speed=me.vz=me.pitch=me.bank=0.; g.airborne=false; g.airTime=0.; g.motion.gait=0.; g.motion.squat=0.;
    g.motion.lean+=(Clamp((side+sideSpeed*.2)*.12,-.2,.2)-g.motion.lean)*(1.-std::exp(-dt*7.));
    g.framing.hold=true; g.framing.x=LinerX+across*.75; g.framing.y=LinerY+WallY; g.framing.z=Deck+high+1.35; g.framing.yaw=Tau*.25; g.framing.tilt=.10; g.framing.away=6.2;
}

void Dek::Surfing(Game& g,const Control& c,double dt)
{
    Pose& me=g.fleet[Foot];
    const double go=Clamp(c.go-c.brake+c.up,-1.,1.),side=-Clamp(c.steer,-1.,1.);
    if(use && at>.4) {
        // Off the wave, back where he stood.
        Stop(g);
        g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+WaveX; g.hoistTo.y=LinerY+40.6; g.hoistTo.z=Deck; g.hoistTo.yaw=Tau*.25; g.hoist=g.hoistTime=.8; g.hoistArc=1.1;
        ++splashes; splashed=4.;
        return;
    }
    const bool flies=air>0. || vair>0.;
    // The water carries him: up when he does nothing low down, back when he hangs high on the wave.
    vu+=(side*(flies?6.:13.)-vu*(flies?.5:1.9))*dt;
    vw+=(go*(flies?4.:9.5)-vw*(flies?.4:1.7)+(flies?0.:(6.4-w)*1.05))*dt;
    u+=vu*dt; w+=vw*dt;
    if(std::fabs(u)>WaveHalf) { u=u>0.?WaveHalf:-WaveHalf; vu*=-.55; if(!flies) { ++splashes; splashed=std::fabs(vu); } }
    if(w<WaveLow) { w=WaveLow; vw=std::fabs(vw)*.4; }
    const auto Fly=[&](double up) {
        vair=up; ++launches;
        trickTime=2.*up/11.; trick=1.e-6; trickKind=(launches-1)%3; if(trickKind==2 && up<5.) trickKind=0;
        trickWay=side>.2?1:side<-.2?-1:vu>=0.?1:-1;
    };
    if(!flies) {
        if(w>WaveHigh-.5 && vw>.6) { Fly(6.8); vw=-4.2; }                               // over the crest: high into the air and back onto the wave
        else if(jump) Fly(4.5+.4*std::max(0.,vw));
    }
    w=std::min(w,WaveHigh);
    if(air>0. || vair>0.) {
        const double before=vair;
        vair-=11.*dt; air+=(before+vair)*.5*dt;
        if(trick>0.) trick=std::min(1.,trick+dt/std::max(.2,trickTime));
        if(air<=0.) {
            air=0.; splashed=-vair; vair=0.; ++splashes;
            if(trick>.75) ++tricks;
            trick=0.;
        }
    }
    carve+=(Clamp(vu*.23,-1.05,1.05)-carve)*(1.-std::exp(-dt*7.));
    const double k=1.-std::exp(-dt*(at<.6?9.:30.));
    me.x+=(LinerX+WaveX+u-me.x)*k; me.y+=(LinerY+WaveY+w-me.y)*k; me.z+=(Deck+Wave(w)+.07+air-me.z)*(1.-std::exp(-dt*(at<.6?12.:40.)));
    // He looks at whoever stands watching, and into the bend.
    const double ahead=Turned(-Tau*.25+carve);
    me.yaw=Turned(me.yaw+Turned(ahead-me.yaw)*k);
    me.speed=me.vz=me.pitch=me.bank=0.; g.airborne=false; g.airTime=0.; g.motion.gait=0.; g.motion.squat=0.;
    g.motion.lean+=(Clamp(side*.34+vu*.035,-.45,.45)-g.motion.lean)*(1.-std::exp(-dt*7.));
    g.framing.hold=true; g.framing.x=LinerX+WaveX+u*.35; g.framing.y=LinerY+WaveY+5.6; g.framing.z=Deck+2.5; g.framing.yaw=Tau*.25; g.framing.tilt=-.12; g.framing.away=8.6;
}

// ---- Chessmen ------------------------------------------------------------------------------------------------------------------------------------------
void Dek::Set()
{
    constexpr int row[]={1,2,3,4,5,3,2,1};                      // rook, knight, bishop, queen, king
    int n=0;
    for(int side=0;side<2;side++) for(int i=0;i<8;i++) for(int pawn=0;pawn<2;pawn++) {
        Man& m=men[size_t(n++)]; m=Man{};
        const int j=side?(pawn?6:7):(pawn?1:0);
        m.kind=pawn?0:row[i]; m.black=side!=0;
        m.x=ChessX+(i-3.5)*Square; m.y=ChessY+(j-3.5)*Square;
        if(pawn && (i==3 || i==4)) m.y+=side?-.96:.96;          // the game has begun
        m.turn=side?-Tau*.25:Tau*.25;
    }
    set=true;
}

void Dek::Party(double x,double y)
{
    if(!set) Set();
    const int which=parties++%3;
    for(int i=0;i<32;i++) {
        Man& m=men[size_t(i)];
        const double far=std::hypot(m.x-x,m.y-y);
        if(which==0) { m.wait=.05+far*.16; m.hops=1; }                                    // a wave, away from him
        else if(which==1) { m.wait=.05+(m.black?.34:0.); m.hops=4; }                      // white and black by turns
        else { m.vt=std::max(m.vt,2.6); m.way=std::atan2(m.y-y,m.x-x); m.tilt=std::max(m.tilt,.02); m.wait=-1.; m.down=0.; m.hops=1; m.vt+=std::max(0.,2.2-far*.5); }    // and over they go
        m.still=false;
    }
    chessBusy=true;
}

void Dek::Men(Game& g,double dt)
{
    const Pose& me=g.fleet[Foot];
    const double mx=me.x-LinerX,my=me.y-LinerY;
    const bool near=std::hypot(mx-ChessX,my-ChessY)<16. && std::fabs(me.z-Deck)<8.;
    if(!set) { if(!near) return; Set(); }
    if(!near && !chessBusy && pushes.empty()) return;
    // Who walks there.
    const double px=(mx-wasX)/std::max(dt,1.e-4),py=(my-wasY)/std::max(dt,1.e-4); wasX=mx; wasY=my;
    const bool mine=g.active==Foot && g.riding<0 && std::hypot(px,py)<14. && me.z<Deck+.8 && me.z>Deck-.3;
    chessBusy=false;
    for(int i=0;i<32;i++) {
        Man& m=men[size_t(i)];
        const double x=m.x+m.dx,y=m.y+m.dy,tall=Tall(m.kind);
        const auto Meet=[&](double wx,double wy,double vx,double vy,double r) {
            const double dx=x-wx,dy=y-wy,far=std::hypot(dx,dy),pace=std::hypot(vx,vy);
            if(far>r+.16 || pace<.25 || m.up>.35) return;
            if(m.tilt<.35 && m.vt<1.5) { m.way=std::atan2(dy+vy*.12,dx+vx*.12); m.vt+=1.3+pace*.8; ++clacks; clacked=pace; }
            const double push=std::min(1.,pace*.22);
            m.vx+=(vx*push-m.vx)*.5; m.vy+=(vy*push-m.vy)*.5; m.still=false; m.hops=std::max(m.hops,1);
        };
        if(mine) Meet(mx,my,px,py,.30);
        for(const Push& p:pushes) if(std::fabs(p.z-Deck)<.9) Meet(p.x,p.y,p.vx,p.vy,p.r);
        if(m.still) continue;
        chessBusy=true;
        // ---- Tilting: it stands up again after a nudge, and falls over after a push.
        if(m.up<=0. && m.vup<=0.) {
            if(m.tilt>0. || m.vt>0.) {
                const double before=m.tilt;
                m.vt+=(m.tilt<.30?-34.*(m.tilt+.03)-2.2*m.vt:9.5/std::max(.4,tall)*std::sin(m.tilt)*.8)*dt;
                m.tilt+=m.vt*dt;
                if(m.tilt<=0.) { m.tilt=0.; m.vt=m.vt<-1.?-m.vt*.4:0.; }
                if(before<.8 && m.tilt>=.8) for(int j=0;j<32;j++) if(j!=i) {        // it takes its neighbour along
                    Man& o=men[size_t(j)];
                    const double dx=o.x+o.dx-x,dy=o.y+o.dy-y,far=std::hypot(dx,dy);
                    if(far<tall+.14 && far>.01 && (dx*std::cos(m.way)+dy*std::sin(m.way))/far>.55 && o.tilt<.3 && o.up<=0.) { o.way=m.way; o.vt=std::max(o.vt,2.5); o.tilt=std::max(o.tilt,.02); o.still=false; o.hops=std::max(o.hops,1); }
                }
                if(m.tilt>=1.48) { m.tilt=1.48; if(m.vt>1.2) { ++clacks; clacked=m.vt; } m.vt*=-.28; if(std::fabs(m.vt)<.5) m.vt=0.; if(m.down<=0.) m.down=1.7+.13*(i%7); }
                if(m.tilt<=0. && m.vt==0. && m.down<=0. && m.wait<0. && std::hypot(m.dx,m.dy)>.03) m.wait=.9;
            }
            if(m.down>0.) { m.down-=dt; if(m.down<=0.) m.wait=0.; }
            if(m.wait>=0.) { m.wait-=dt; if(m.wait<=0.) { m.wait=-1.; m.down=0.; m.vup=3.1+1.6*std::min(1.,m.tilt)+.4*(m.hops>1); m.vt=0.; ++jumps; } }
        }
        // ---- And jumping up: home, upright, once round.
        if(m.up>0. || m.vup>0.) {
            m.vup-=10.*dt; m.up+=m.vup*dt;
            const double k=1.-std::exp(-dt*6.);
            m.tilt-=m.tilt*k; m.dx-=m.dx*k; m.dy-=m.dy*k; m.vx=m.vy=0.;
            m.spin+=Tau*dt/.62;
            if(m.up<=0. && m.vup<0.) {
                m.up=m.vup=0.; m.spin=0.; m.tilt=0.; m.dx*=.2; m.dy*=.2; ++clacks; clacked=.8;
                if(--m.hops>0) m.wait=.30; else { m.hops=0; m.dx=m.dy=0.; }
            }
        } else {
            m.dx+=m.vx*dt; m.dy+=m.vy*dt; const double slow=std::exp(-dt*3.4); m.vx*=slow; m.vy*=slow;
            const double far=std::hypot(m.dx,m.dy); if(far>1.6) { m.dx*=1.6/far; m.dy*=1.6/far; }
        }
        m.still=m.tilt==0. && m.vt==0. && m.up<=0. && m.vup<=0. && m.wait<0. && m.down<=0. && std::hypot(m.dx,m.dy)<.03 && std::hypot(m.vx,m.vy)<.02;
        if(m.still) { m.vx=m.vy=0.; m.hops=0; }
        else if(m.tilt==0. && m.vt==0. && m.up<=0. && m.vup<=0. && m.wait<0. && m.down<=0. && std::hypot(m.vx,m.vy)<.05) m.wait=.8;       // pushed aside: it hops home
    }
}

// ---- The basket ---------------------------------------------------------------------------------------------------------------------------------------
void Dek::Throw(double x,double y,double z,double yaw)
{
    Shot& s=shots[size_t(thrown%3)];
    s=Shot{}; s.t=0.; s.kind=thrown%3; ++thrown;
    const double looks=std::cos(yaw);
    s.side=std::fabs(looks)>.35?(looks>0.?1:-1):(x>=0.?1:-1);
    s.x=x+.3*std::cos(yaw); s.y=y+.3*std::sin(yaw); s.z=z+1.45;
    s.time=Clamp(.75+std::hypot(HoopX*s.side-x,HoopY-y)*.055,.8,2.2);
    s.bx=s.x; s.by=s.y; s.bz=s.z;
    throwing=.55;
}

void Dek::Balls(double dt)
{
    for(Shot& s:shots) if(s.t>=0.) {
        s.t+=dt;
        const double gravity=9.8;
        if(!s.in) {
            // Kind 0 straight in, 1 once on the ring, 2 off the board.
            const double tx=s.side*(s.kind==2?11.26:HoopX+(s.kind==1?-.2:0.)),tz=HoopZ+(s.kind==2?.5:.12);
            const double k=std::min(1.,s.t/s.time);
            s.bx=s.x+(tx-s.x)*k; s.by=s.y+(HoopY-s.y)*k;
            const double rise=(tz-s.z)/s.time+gravity*.5*s.time,t=k*s.time;
            s.bz=s.z+rise*t-gravity*.5*t*t;
            if(k>=1.) { s.in=true; if(s.kind) ++rims; const double back=s.kind==2?.42:s.kind==1?.58:.12; s.vx=(s.side*HoopX-tx)/back; s.vy=0.; s.vz=s.kind==1?2.7:s.kind==2?-.9:-3.; }
            continue;
        }
        const double was=s.bz;
        s.vz-=gravity*dt; s.bx+=s.vx*dt; s.by+=s.vy*dt; s.bz+=s.vz*dt;
        if(was>=HoopZ && s.bz<HoopZ) { ++scored; s.bx=s.side*HoopX; s.vx=-s.side*.9; s.vy=(s.y-HoopY)*.12; s.vz=std::max(s.vz,-2.2); }
        if(s.bz<Deck+.13) { s.bz=Deck+.13; s.vz=s.vz<-1.?-s.vz*.68:0.; if(s.vz>.5) { ++clacks; clacked=.5; } }
        if(s.t>s.time+6.) s.t=-1.;
    }
}

void Dek::Around(Game& g,double dt)
{
    Men(g,dt);
    Balls(dt);
}
}
