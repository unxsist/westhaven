// How the hero stands and goes: see IslandTred.h. No engine types.
#include "IslandTred.h"
#include <algorithm>

namespace island
{
namespace tred
{
namespace
{
constexpr double Pi=3.14159265358979, Round=2.*Pi, Deg=Pi/180.;
V operator+(V a,V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
V operator-(V a,V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
V operator*(V a,double k) { return {a.x*k,a.y*k,a.z*k}; }
double Dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V Cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double Long(V a) { return std::sqrt(Dot(a,a)); }
V Unit(V a,V or_={0.,0.,-1.}) { const double l=Long(a); return l>1.e-9?a*(1./l):or_; }
Q operator*(const Q& a,const Q& b)
{
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
Q Back(const Q& q) { return {-q.x,-q.y,-q.z,q.w}; }
Q Clean(Q q) { const double l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w); if(l<1.e-12) return {}; const double k=1./l; return {q.x*k,q.y*k,q.z*k,q.w*k}; }
V Turned(const Q& q,V v) { const V u{q.x,q.y,q.z}, t=Cross(u,v)*2.; return v+t*q.w+Cross(u,t); }
Q About(V axis,double a) { const double s=std::sin(a*.5); return {axis.x*s,axis.y*s,axis.z*s,std::cos(a*.5)}; }
Q Exp(V r) { const double a=Long(r); return a<1.e-9?Q{r.x*.5,r.y*.5,r.z*.5,1.}:About(r*(1./a),a); }
V Log(Q q)
{
    if(q.w<0.) q={-q.x,-q.y,-q.z,-q.w};
    const V u{q.x,q.y,q.z}; const double s=Long(u);
    return s<1.e-9?u*2.:u*(2.*std::atan2(s,q.w)/s);
}
// The turn that has these three as its axes.
Q Axes(V x,V y,V z)
{
    const double t=x.x+y.y+z.z; Q q;
    if(t>0.) { const double s=std::sqrt(t+1.)*2.; q={(y.z-z.y)/s,(z.x-x.z)/s,(x.y-y.x)/s,s*.25}; }
    else if(x.x>y.y && x.x>z.z) { const double s=std::sqrt(1.+x.x-y.y-z.z)*2.; q={s*.25,(y.x+x.y)/s,(z.x+x.z)/s,(y.z-z.y)/s}; }
    else if(y.y>z.z) { const double s=std::sqrt(1.+y.y-x.x-z.z)*2.; q={(y.x+x.y)/s,s*.25,(z.y+y.z)/s,(z.x-x.z)/s}; }
    else { const double s=std::sqrt(1.+z.z-x.x-y.y)*2.; q={(z.x+x.z)/s,(z.y+y.z)/s,s*.25,(x.y-y.x)/s}; }
    return Clean(q);
}
// A limb that points along `down`, with its front as near as can be to `front`.
Q Limbed(V down,V front)
{
    const V z=Unit(down*-1.,{0.,0.,1.}); V y=front-z*Dot(front,z);
    y=Long(y)>1.e-6?Unit(y):Unit(Cross(z,{1.,0.,0.}));
    return Axes(Cross(y,z),y,z);
}
double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Slack(double rate,double dt) { return 1.-std::exp(-rate*dt); }
double Part(double a) { return a-std::floor(a); }
double Wrap(double a) { a=std::fmod(a+Pi,Round); return (a<0.?a+Round:a)-Pi; }
double Between(double v,double a,double b) { return Soft((v-a)/(b-a)); }
// How high a foot is on its way, from 0 to 1 and back to 0: it leaves the ground and comes down on it without a knock.
double Arch(double s,double up,double down) { s=std::clamp(s,0.,1.); const double top=up/(up+down); return std::pow(s/top,up)*std::pow((1.-s)/(1.-top),down); }
double Mix(double a,double b,double k) { return a+(b-a)*k; }
// What is left of a difference and its speed, a moment later: a spring that never swings past.
void Die(V& at,V& speed,double rate,double dt)
{
    const double e=std::exp(-rate*dt); const V d=speed+at*rate;
    at=(at+d*dt)*e; speed=(speed-d*(rate*dt))*e;
}
void Die(double& at,double& speed,double rate,double dt)
{
    const double e=std::exp(-rate*dt),d=speed+at*rate;
    at=(at+d*dt)*e; speed=(speed-d*rate*dt)*e;
}

constexpr V X{1.,0.,0.}, Y{0.,1.,0.}, Z{0.,0.,1.};
// His shoe: how far the heel is behind the ankle, the ball and the tip before it (Tools/hero/rig.py, `foot`).
constexpr double Heel=.040, Ball=.074;

// The ankle above its flat place when the foot is tipped: over the ball with the heel up, over the heel with the toes up.
V Tipped(double tip,double high)
{
    const V pivot=tip>0.?V{0.,Ball,.012}:V{0.,-Heel,.004}, ankle{0.,0.,high};
    return pivot+Turned(About(X,-tip),ankle-pivot);
}

// A curve of so many points at a moment from 0 to 1.
template<int N> double At(const float (&c)[N],double k) { k=std::clamp(k,0.,1.)*(N-1); const int i=std::min(int(k),N-2); return c[i]+(c[i+1]-c[i])*(k-i); }
}

double Stride(double speed)
{
    const auto ease=[](double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); };
    return .85+.35*ease((speed-.6)/1.4)+.75*ease((speed-1.6)/3.)+.9*ease((speed-3.8)/3.8);
}

// ---------------------------------------------------------------- from one movement into another
void Flow::Step(Q* turn,V* shift,int turns,int shifts,const Q* soon,double ahead,bool cut,double rate,const float* lazy,double dt)
{
    turns=std::min(turns,Most); shifts=std::min(shifts,8);
    if(fresh) {
        fresh=false;
        for(int i=0;i<turns;i++) { was[i]=turn[i]; left[i]=pace[i]=drawn[i]={}; }
        for(int i=0;i<shifts;i++) { put[i]=shift[i]; far[i]=farPace[i]=ran[i]={}; }
        return;
    }
    if(dt<=1.e-6) {
        for(int i=0;i<turns;i++) turn[i]=was[i];
        for(int i=0;i<shifts;i++) shift[i]=put[i];
        return;
    }
    for(int i=0;i<turns;i++) {
        if(cut) {
            // The difference between what was drawn and what is wanted, and how fast that difference changes.
            left[i]=Log(was[i]*Back(turn[i]));
            const V own=soon && ahead>0.?Log(soon[i]*Back(turn[i]))*(1./ahead):V{};
            pace[i]=drawn[i]-own;
            const double most=9., now=Long(pace[i]); if(now>most) pace[i]=pace[i]*(most/now);
        }
        if(Dot(left[i],left[i])+Dot(pace[i],pace[i])*.01>1.e-9) {
            Die(left[i],pace[i],rate*(lazy?lazy[i]:1.),dt);
            turn[i]=Clean(Exp(left[i])*turn[i]);
        }
        drawn[i]=Log(turn[i]*Back(was[i]))*(1./dt);
        was[i]=turn[i];
    }
    for(int i=0;i<shifts;i++) {
        if(cut) { far[i]=put[i]-shift[i]; farPace[i]=ran[i]; const double now=Long(farPace[i]); if(now>1.) farPace[i]=farPace[i]*(1./now); }
        Die(far[i],farPace[i],rate,dt);
        shift[i]=shift[i]+far[i];
        ran[i]=(shift[i]-put[i])*(1./dt);
        put[i]=shift[i];
    }
}

// ---------------------------------------------------------------- where he is drawn
// Stairs come step by step in the simulation; he floats up them. On a slope he does not lag: the spring knows how fast it goes up.
double Walker::Height(double z,double climb,bool ground,double dt)
{
    if(freshZ || std::abs(z-lastZ)>.75 || dt<=0.) { if(freshZ || std::abs(z-lastZ)>.75) { zs=z; zv=zg=climb; } freshZ=false; lastZ=z; return zs; }
    const double pace=(z-lastZ)/dt, was=zs-lastZ; lastZ=z;
    if(!ground) {                                       // in the air he is where he is; what was left goes quickly
        zs=z+was*std::exp(-14.*dt); flew=true;
        return zs;
    }
    if(flew) { flew=false; zv=zg=0.; }                  // the knock of coming down is for his knees (Step)
    zg+=(std::clamp(pace,-3.5,3.5)-zg)*Slack(7.,dt);
    double off=zs+zg*dt-z, v=zv-zg;
    Die(off,v,19.,dt);
    zs=z+std::clamp(off,-.34,.34); zv=v+zg;
    return zs;
}

// The simulation turns him about as fast as a key goes down. His body needs a moment to follow, and swings into it and out of it.
double Walker::Heading(double yaw,double dt,double rate)
{
    if(freshYaw) { freshYaw=false; yawOff=yawV=0.; lastYaw=yaw; return yaw; }
    if(dt<=0.) return Wrap(yaw+yawOff);
    const double by=Wrap(yaw-lastYaw); lastYaw=yaw;
    if(std::abs(by)>1.2) { yawOff=yawV=0.; return yaw; }
    yawOff-=by;                                         // yawV: how fast he is drawn to turn
    Die(yawOff,yawV,rate,dt);
    yawOff=std::clamp(yawOff,-1.2,1.2);
    return Wrap(yaw+yawOff);
}

// ---------------------------------------------------------------- the legs
void Walker::Step(const On& on,const Body& body,Q* G,V* P)
{
    const double dt=std::clamp(on.dt,0.,.1);
    const auto world=[&](V p) { return on.at+Turned(on.turn,p); };
    const auto inside=[&](V p) { return Turned(Back(on.turn),p-on.at); };
    const V ahead3=Turned(on.turn,Y); const double heading=std::atan2(ahead3.y,ahead3.x), cy=std::cos(heading), sy=std::sin(heading);
    const double tall=body.rest[body.leg[0].ankle].z;                      // the ankle above the sole
    // The ground under a foot. Over an edge, or against something high, he keeps it level with himself.
    const double deepest=on.goes?.62:.30;
    const auto floor=[&](double x,double y) { const double h=on.floor?on.floor(x,y,on.at.z):on.at.z; return h<on.at.z-deepest || h>on.at.z+.62?on.at.z:h; };

    if(!fresh && std::hypot(on.at.x-lastX,on.at.y-lastY)>2.5) fresh=true;                   // he turned up somewhere else
    // ---- How he really goes, and the beat of his steps.
    if(fresh) { ax=ay=steps=0.; vx=on.speed*cy; vy=on.speed*sy; beat=0.; bounce=bounceV=drop=0.; lastClimb=0.; ready=0.; quiet=0.; stands=on.goes?0.:1.; }
    else if(dt>0.) {
        const double k=Slack(30.,dt),wx=vx,wy=vy,soon=Slack(16.,dt);
        vx+=((on.at.x-lastX)/dt-vx)*k; vy+=((on.at.y-lastY)/dt-vy)*k;
        ax+=(std::clamp((vx-wx)/dt,-16.,16.)-ax)*soon; ay+=(std::clamp((vy-wy)/dt,-16.,16.)-ay)*soon;
    }
    const double v=std::hypot(vx,vy);
    const bool ground0=on.ground && !on.water && !on.goes && std::abs(on.speed)<.12;
    double run=Part(on.phase-lastPhase); if(run>.5 || fresh || !owned) run=0.;                 // out of the air his stride goes on where it comes down (IslandSim.cpp)
    // He stands, and yet he goes: something carries him, and his feet along with him.
    if(!fresh && !on.goes && ground0 && dt>0. && std::hypot(on.at.x-lastX,on.at.y-lastY)>.25*dt) for(Foot& F:foot) { F.x+=on.at.x-lastX; F.y+=on.at.y-lastY; }
    lastPhase=on.phase; lastX=on.at.x; lastY=on.at.y;
    const double wanted=std::max(v,on.speed*.6)/Stride(v);
    beat=fresh?wanted:Mix(beat,wanted,Slack(24.,dt));
    static const Tread none{.6f,.2f,-.2f,.05f,.1f,{0.f,1.f},{},{},{},{},{}};
    const Tread& gait=on.tread?*on.tread:none; const double duty=std::clamp(double(gait.front-gait.back)/Stride(v),.16,.62), roll0=gait.roll[0], roll1=gait.roll[16];
    steps+=((on.goes && on.tread?Between(v,.3,1.2):0.)-steps)*(fresh?1.:Slack(14.,dt));       // how much of him goes by the recorded steps
    const bool ground=on.ground && !on.water;
    const bool ours=on.own && ground;

    // ---- Through his knees: he lands, he pushes off.
    if(dt>0. && !fresh) {
        if(ground && !grounded) { knock=std::clamp(-lastClimb,0.,9.); bounceV-=knock*Mix(.52,.20,Between(v,1.,4.)); }
        if(!ground && grounded && on.climb>2.) bounceV-=2.2;
        if(!ground) lastClimb=on.climb;
        const double stiff=ground?15.:22., soft=1.55;                       // a little less than no swing at all: he comes up lively
        for(int k=0;k<2;k++) { bounceV+=(-bounce*stiff*stiff-bounceV*soft*stiff)*dt*.5; bounce+=bounceV*dt*.5; }
        bounce=std::clamp(bounce,-.20,.05);
    }
    if(ground && !grounded) quiet=0.;
    stands+=((on.goes || !ground?0.:1.)-stands)*(fresh?1.:Slack(on.goes || !ground?25.:3.5,dt));
    quiet+=dt;

    // ---- The flat place of each foot in the movement as it was made, in the space of the mesh.
    struct Made { V ankle; Q turn; V axis; double tip,yaw; } made[2];
    for(int e=0;e<2;e++) {
        const Limb& L=body.leg[e];
        made[e]={P[L.ankle],G[L.ankle],Turned(G[L.knee],X),0.,0.};
        const V toe=Turned(G[L.ankle],Y);
        made[e].tip=-std::asin(std::clamp(toe.z,-1.,1.)); made[e].yaw=std::atan2(-toe.x,toe.y);
    }

    // ---- Who has the feet: we, or the movement.
    const bool mine=ours;
    V drawn[2]; Q drawnTurn[2];
    const bool swap=!fresh && mine!=owned;
    if(fresh || (mine && !owned)) for(int e=0;e<2;e++) {
        // From wherever they are now they go to the ground.
        Foot& F=foot[e];
        const V from=fresh?made[e].ankle:F.ankle;
        const Q turn=fresh?made[e].turn:F.turn;
        const V toe=Turned(turn,Y);
        const V w=world(from);
        F.x=w.x; F.y=w.y; F.yaw=Wrap(heading+std::atan2(-toe.x,toe.y)); F.z=floor(F.x,F.y); F.tip=0.; F.down=true; F.since=0.; F.timed=false; F.lands=0.;
        // On his toes: his heel comes down, and the ball of his foot stays where it is.
        if(const double tip=-std::asin(std::clamp(toe.z,-1.,1.));tip>.05 && w.z-F.z<tall+.09) {
            const double by=Tipped(tip,tall).y; F.x-=std::cos(F.yaw)*by; F.y-=std::sin(F.yaw)*by; F.tip=F.lands=std::min(tip,1.2);
        }
        if(!fresh && on.goes) {
            // He lands running: the leg that should be in the air goes on.
            const double u=Part(on.phase+(e?.5:0.));
            if(u>=duty) { F.down=false; F.u0=duty; F.s=std::min(.85,(u-duty)/(1.-duty)); F.fx=F.x; F.fy=F.y; F.fz=F.fz0=F.z; F.fyaw=F.yaw; F.ftip=0.; }
        }
        // Out of the water: his legs were straight behind him. One comes forward, and the other a step later; not both in a flash.
        F.soak=0.; if(swam && !fresh && on.goes) { const double u=Part(on.phase+(e?.5:0.)); F.down=false; F.s=0.; F.u0=.80; F.fx=F.x; F.fy=F.y; F.fz=F.fz0=F.z; F.fyaw=F.yaw; F.ftip=0.; F.soak=.36+(u<.5?.5/std::max(beat,1.2):0.); }
    }
    swam=on.water;
    const auto lift=[&](Foot& F,double u,bool timed,double took) {
        F.down=false; F.s=0.; F.u0=u; F.timed=timed; F.took=took; F.fx=F.x; F.fy=F.y; F.fz=F.fz0=F.z; F.fyaw=F.yaw; F.ftip=F.tip; F.since=0.; F.up=0.;
    };

    // ---- The hips as low as the landing makes them.
    const double low=bounce;
    const auto hip=[&](int e,double lower) { V h=P[body.leg[e].hip]; h.z+=low-lower; return h; };
    const double thigh=Long(body.rest[body.leg[0].knee]-body.rest[body.leg[0].hip]), shin=Long(body.rest[body.leg[0].ankle]-body.rest[body.leg[0].knee]), leg=(thigh+shin)*.9985;

    // ---- Feet of our own.
    if(mine) {
        // Standing: which foot has most reason to move.
        int worst=-1; double most=0.;
        // Stopping: where his feet are when he stands, not where the last of his steps has them.
        const auto home=[&](int e) { const V a=on.plain?on.home[e]:made[e].ankle; return world({a.x,a.y,0.}); };
        const V homes[2]={home(0),home(1)};
        const double toes[2]={Wrap(heading+(on.plain?on.toes[0]:made[0].yaw)),Wrap(heading+(on.plain?on.toes[1]:made[1].yaw))};
        if(!on.goes) for(int e=0;e<2;e++) if(foot[e].down) {
            const double far=std::hypot(foot[e].x-homes[e].x,foot[e].y-homes[e].y),turn=std::abs(Wrap(foot[e].yaw-toes[e]));
            const double need=std::max(far/.085,turn/.42);
            if(need>1. && need>most) { most=need; worst=e; }
        }
        for(int e=0;e<2;e++) {
            Foot& F=foot[e]; const Foot& Other=foot[1-e];
            const double u=Part(on.phase+(e?.5:0.)), side=e?-1.:1.;
            F.since+=dt; F.slid=0.;
            double tip=F.tip;
            if(on.goes && F.down && F.timed) F.timed=false;
            if(u<duty || u>=.85 || !on.goes) F.odd=false;                       // it came down out of time: this step it only stands
            if(F.down) {
                if(on.goes) {
                    // Time to lift it; or it is too far behind to stay.
                    const V reach=world({made[e].ankle.x,0.,0.});
                    const double behind=(reach.x-F.x)*cy+(reach.y-F.y)*sy;
                    if((u>=duty && u<.80 && !F.odd) || (behind>.50 && Other.down) || behind>.62 || (drop>.10 && behind>.30) || (F.over && u<.85)) lift(F,std::min(u,.80),false,.25);
                } else if(e==worst && Other.down && (quiet>.10 || most>2.)) lift(F,0.,true,std::clamp(.20+.05*most,.22,.34));
            } else if(on.goes && F.timed) { F.timed=false; F.u0=std::max(0.,std::min(.8,u-F.s*.4)); }
            if(!F.down) {
                double rest;                                            // the time until it comes down
                const double before=F.s;
                if(on.goes) {
                    const double span=std::max(.12,1.-F.u0);
                    F.s+=F.soak>0.?dt/F.soak:std::max(run/span,dt/Mix(.26,.55,Between(v,.6,3.)));
                    rest=F.soak>0.?(1.-F.s)*F.soak:(1.-F.s)*span/std::max(beat,.7);
                } else { F.s+=dt/F.took; rest=(1.-F.s)*F.took; if(!F.timed) { F.timed=true; F.took=.24; } }
                if(F.s>1.-(F.s-before)*.5) F.s=1.;                       // nearer to this picture than to the next one: it is down
                rest=std::clamp(rest,0.,.5);
                // Where he will be by then, and his foot before him.
                double tx,ty,tyaw;
                if(on.goes) {
                    // He may be setting off or stopping: then he is further by then, or less far.
                    const double front=std::min(double(gait.front),v*.30+.05), aside=std::max(.042,double(gait.side))*side, more=rest*rest*.5;
                    double far=(vx*cy+vy*sy)*rest+(ax*cy+ay*sy)*more+front; const double over=(vx*sy-vy*cy)*rest+(ax*sy-ay*cy)*more;
                    // Coming to a stop: no further than where he will stand, or he would have to step back.
                    if(const double slows=-(ax*cy+ay*sy);slows>4.) far=Mix(far,std::min(far,v*v/(2.*slows)+.07),Between(slows,4.,8.));
                    tx=on.at.x+cy*far+sy*(over+aside); ty=on.at.y+sy*far-cy*(over+aside); tyaw=Wrap(heading-side*gait.yaw);
                } else { const double slow=std::min(rest,.12); tx=homes[e].x+vx*slow; ty=homes[e].y+vy*slow; tyaw=toes[e]; }
                const double s=std::min(F.s,1.);
                // Of the way that is left it takes the part that belongs to this moment: so the goal may move, and nothing jumps.
                const double brisk=on.goes?Between(v,.3,1.2):0.;
                const auto part=[&](double now,double then) { const double a=Soft(then), b=Soft(now); return a>=1.?1.:std::clamp((b-a)/(1.-a),0.,1.); };
                const auto way=[&](double q) { return Mix(Soft(q*1.07),At(gait.go,q),brisk); };
                const double k0=way(before), k=k0>=1.?1.:std::clamp((way(s)-k0)/(1.-k0),0.,1.);
                // The whole of his shoe on one step: a little further or a little less far than he meant to. Settled well before it is there.
                const double tc=std::cos(tyaw), ts=std::sin(tyaw);
                const auto under=[&](double x,double y,double& uneven) { const double a=floor(x+tc*Ball,y+ts*Ball), b=floor(x-tc*Heel,y-ts*Heel); uneven=std::abs(a-b); return std::max(a,b); };
                double uneven=0.; under(tx,ty,uneven);
                if(before<.62 && uneven<=.085) F.nudge=0.;
                else if(before<.62) {
                    double best=uneven; F.nudge=0.;
                    for(const double by:{.05,-.05,.10,-.10,.15,-.15}) { double now=0.; under(tx+tc*by,ty+ts*by,now); if(now<best-.02) { best=now; F.nudge=by; if(now<.03) break; } }
                }
                tx+=tc*F.nudge; ty+=ts*F.nudge;
                const double high=under(tx,ty,uneven); double tz=uneven>.085?high:floor(tx,ty);
                // Over an edge he runs on level and falls: only where it goes down bit by bit, a stair or a slope, does his foot go down with it.
                if(on.goes && tz<on.at.z-.28 && floor((on.at.x+tx)*.5,(on.at.y+ty)*.5)>on.at.z-.08) tz=on.at.z;
                const double fromX=F.x, fromY=F.y;
                F.x+=(tx-F.x)*k; F.y+=(ty-F.y)*k; F.yaw=Wrap(F.yaw+Wrap(tyaw-F.yaw)*part(s*1.15,before*1.15));
                // Up a step early, down a step late.
                F.fz+=(tz-F.fz)*(tz>F.fz?part(s*1.4,before*1.4):part((s-.35)/.65,(before-.35)/.65));
                F.z=F.fz;
                const double far=std::hypot(tx-F.fx,ty-F.fy), small=std::min(.055,.022+far*.12);
                F.z+=Mix(small*Arch(s,1.35,1.4),std::max(At(gait.high,s),.028*std::min(1.,std::min(s,1.-s)/.14)),brisk)*(1.-.62*std::clamp(std::abs(tz-F.fz0)/.30,0.,1.));
                F.aside=brisk*side*At(gait.out,s); F.twist=-brisk*side*At(gait.turn,s);
                // Over whatever is in its way: the edge of the next step, the slope. It sees it two pictures beforehand.
                if(on.goes) {
                    const double fx=F.x+(F.x-fromX)*2., fy=F.y+(F.y-fromY)*2., c=std::cos(F.yaw), sn=std::sin(F.yaw);
                    const double way=std::max({floor(fx+c*(Ball+.05),fy+sn*(Ball+.05)),floor(fx,fy),floor(F.x+c*Ball,F.y+sn*Ball)});
                    const double least=std::max(0.,way+.035*std::min(1.,s/.1)-F.z);
                    F.up+=(least-F.up)*Slack(least>F.up?45.:9.,dt); F.z+=F.up*std::min(1.,(1.-s)/.18);
                } else F.up=0.;
                tip=Mix(F.ftip*(1.-Soft(s/.70))+14.*Deg*std::sin(Pi*s)*(1.-s),At(gait.tip,s)+(F.ftip-gait.tip[0])*(1.-Soft(s/.45)),brisk);
                if(F.s>=1.) { F.down=true; F.soak=0.; F.z=tz; F.since=0.; F.lands=tip; F.timed=false; F.odd=on.goes && u>=duty*.8 && u<.85; }
            }
            if(F.down) {
                const double was=F.tip;
                F.aside*=std::exp(-30.*dt); F.twist*=std::exp(-30.*dt);
                // From his heel over the whole of his foot onto his toes, as they did it.
                const double q=u<.85 && !F.odd?u/duty:0., rolls=steps*(q<=1.?At(gait.roll,q):roll1+(roll1-gait.roll[14])*std::min(q-1.,.12)*8.);
                tip=rolls+(F.lands-steps*roll0)*(1.-Soft(F.since/.075));
                // It may not wring his knee: then it turns on its ball.
                const double wrung=Wrap(F.yaw-toes[e]);
                if(std::abs(wrung)>.80) {
                    const double on2=F.tip<-.03?-Heel:Ball, bx=F.x+on2*std::cos(F.yaw), by=F.y+on2*std::sin(F.yaw);          // or on his heel, when he stands on that
                    F.yaw=Wrap(F.yaw-(wrung-(wrung>0.?.80:-.80)));
                    F.x=bx-on2*std::cos(F.yaw); F.y=by-on2*std::sin(F.yaw);
                }
                { const double c=std::cos(F.yaw), s=std::sin(F.yaw), a=floor(F.x+c*Ball,F.y+s*Ball), b=floor(F.x-c*Heel,F.y-s*Heel), low=std::abs(a-b)>.085?std::max(a,b):floor(F.x,F.y);
                    if(!(on.goes && low<F.z-.25 && low<on.at.z-.25)) F.z=low; }                // past the edge, and he himself is still on it: his foot does not drop down without him
                if(F.since>.075 && !on.goes) tip=Mix(was,tip,Slack(16.,dt));
            }
            F.tip=tip;
            // The ground it lies on: a slope, not the edge of a step. On its way down it turns to where it will lie.
            if(F.down || F.s>.5) {
                const double c=std::cos(F.yaw), s=std::sin(F.yaw), a=floor(F.x+c*Ball,F.y+s*Ball)-floor(F.x-c*Heel,F.y-s*Heel), b=floor(F.x+s*.035,F.y-c*.035)-floor(F.x-s*.035,F.y+c*.035);
                const double p=std::abs(a)<.075?std::atan2(a,Ball+Heel):0., r=std::abs(b)<.05?std::atan2(b,.07):0.;
                F.slopeP+=(p-F.slopeP)*Slack(F.down?40.:22.,dt); F.slopeR+=(r-F.slopeR)*Slack(F.down?40.:22.,dt);
            } else { F.slopeP*=std::exp(-9.*dt); F.slopeR*=std::exp(-9.*dt); }
        }
    }

    // ---- The ankles as they will be drawn.
    ready+=((!ground && !on.water && on.own && on.climb<0.?1.:0.)-ready)*Slack(10.,dt);
    double need=0.;
    for(int e=0;e<2;e++) {
        Foot& F=foot[e];
        const double side=e?-1.:1.;
        V A; Q T;
        if(mine) {
            const Q lies=About(Z,F.yaw+F.twist-Pi*.5)*About(X,F.slopeP)*About(Y,-F.slopeR);
            const auto ankle=[&](double tip) {
                const V d=Turned(lies,Tipped(tip,tall));
                return inside({F.x+d.x+sy*F.aside,F.y+d.y-cy*F.aside,F.z+d.z});
            };
            A=ankle(F.tip);
            const V H=hip(e,drop), H0=hip(e,0.);
            // Too far to reach: first his heel comes up, and then he goes down a little.
            const double before=(A.y-H.y);                                // the foot is ahead of his hip: then only going down helps
            if(F.down && before<.02 && Long(A-H)>leg && F.tip<70.*Deg) {
                double a=F.tip,b=70.*Deg;
                for(int k=0;k<12;k++) { const double m=(a+b)*.5; (Long(ankle(m)-H)>leg?a:b)=m; }
                F.over=on.goes && b>roll1+6.*Deg;               // off the ground with it: he cannot reach it any more
                F.tip=std::min(b,on.goes?roll1+6.*Deg:70.*Deg); A=ankle(F.tip);
            } else F.over=false;
            // His body goes down for a foot that stands, and beforehand for one that is about to.
            const double counts=F.down?1.:Soft((F.s-.5)/.5);
            if(counts>0.) {
                const double across=std::min(leg*.93,std::hypot(A.x-H0.x,A.y-H0.y)), tall2=H0.z-A.z;
                need=std::max(need,(tall2-std::sqrt(leg*leg-across*across))*counts);
            }
            if(!F.down) {
                // A heel goes to his seat at the most, never through it: under his hips the foot stays lower.
                const double across=std::hypot(A.x-H.x,A.y-H.y)/.21, most=H.z-(.235-std::min(.055,F.up*.4))*std::exp(-across*across), over=(A.z-most)/.035;
                if(over>-4.) A.z=most-.035*std::log1p(std::exp(-over));      // written so that it also holds for a foot that is still 25 metres above him: he was put down from high up
            }
            T=Back(on.turn)*lies*About(X,-F.tip);
        } else {
            A=made[e].ankle; T=made[e].turn;
            if(!on.water) {
                // About to come down: his legs reach for the ground. And no foot through the floor.
                const V w=world(A); const double here=floor(w.x,w.y), left=w.z-tall-here;
                const double soon=on.climb<-.5?std::max(0.,on.at.z-here)/-on.climb:9.;
                const double k=ready*(1.-Soft((soon-.03)/.17));
                if(k>0.) {
                    const V home{body.rest[body.leg[e].ankle].x+side*.02,on.goes?(e==(Part(on.phase)<.5?0:1)?.10:-.06):.015,0.};
                    V to=world(home); to.z=here+tall+.005; to=inside(to);
                    V H=P[body.leg[e].hip]; V d=to-H; const double l=Long(d); if(l>leg*.97) d=d*(leg*.97/l);
                    A=A*(1.-k)+(H+d)*k;
                    T=Clean(Exp(Log(About(X,-14.*Deg)*Back(T))*k)*T);
                }
                if(left<0. && k<1.) { V u=world(A); u.z=std::max(u.z,here+tall); A=inside(u); }
            }
        }
        drawn[e]=A; drawnTurn[e]=T;
    }
    // How far he has to go down for his feet; and up again at his ease.
    const double lower=std::clamp(need,0.,.26);
    if(mine) drop+=(lower-drop)*(fresh?1.:Slack(lower>drop?28.:9.,dt)); else drop*=std::exp(-10.*dt);
    if(on.water) { drop*=std::exp(-10.*dt); bounce=bounceV=0.; }

    // ---- All of him, and then the legs.
    sunk=drop-low;
    const V down=Turned(Back(on.turn),V{0.,0.,-sunk});
    for(int i=0;i<body.bones;i++) P[i]=P[i]+down;
    const V fore=Turned(G[body.pelvis],Y); const double face=std::atan2(-fore.x,fore.y);
    for(int e=0;e<2;e++) {
        Foot& F=foot[e]; const Limb& L=body.leg[e]; const double side=e?-1.:1.;
        V A=drawn[e]; Q T=drawnTurn[e];
        if(!mine && !ground) A=A+down;                               // in the air his legs come along
        if(swap) {                                                  // from the movement to the ground or back: also here nothing jumps
            F.off=F.ankle-A; F.offPace=F.ran; F.offTurn=Log(F.turn*Back(T)); F.offSpin={};
            if(const double n=Long(F.offPace), most=mine?2.:5.;n>most) F.offPace=F.offPace*(most/n);
        }
        if(fresh) F.off=F.offPace=F.offTurn=F.offSpin={};
        if(swap) F.swapped=0.; else F.swapped+=dt;
        const double quick=mine?(on.goes?34.:20.):ground || on.water?15.:6.+8.*Soft(F.swapped/.15);     // a leg that swings as he jumps swings on for a moment
        Die(F.off,F.offPace,quick,dt); Die(F.offTurn,F.offSpin,quick,dt);
        A=A+F.off; T=Clean(Exp(F.offTurn)*T);
        if(!on.water) { V w=world(A); const double here=floor(w.x,w.y)+tall; if(w.z<here-.001 && w.z>here-.30 && !mine) { w.z=here; A=inside(w); } }
        const V H=P[L.hip]; V d=A-H; double l=Long(d);
        // A leg that comes near its full length gets there ever more slowly: a knee that shoots straight is what one sees as a jerk.
        // Only when he just stands does it go nearly straight: with a step it is there again at once.
        const double free=leg*(mine?(F.down?.988+.0105*stands:.93):.985), slack=leg-free;
        if(l>free) { const double now=free+slack*(1.-std::exp(-(l-free)/slack)); d=d*(now/l); A=H+d; l=now; }
        const double least=std::abs(thigh-shin)+.03; if(l<least) { d=Unit(d)*least; A=H+d; l=least; }
        const V way=d*(1./l);
        const double along=(thigh*thigh-shin*shin+l*l)/(2.*l), out=std::sqrt(std::max(0.,thigh*thigh-along*along));
        // The knee points where his hips and his toes point; in a movement of its own where it was made to point.
        const V toe=Turned(T,Y); const double toes=std::atan2(-toe.x,toe.y);
        const double aim=face+Wrap(toes-face)*.5-side*6.*Deg;
        // It is a hinge: whichever way the leg goes, also with his foot as high as his hip, the knee bends about the same axis.
        V axis=mine?Unit(V{std::cos(aim),std::sin(aim),0.}*(1.-steps*.8)+made[e].axis*(steps*.8),X):made[e].axis;
        if(fresh) F.axisOff={}; else if(swap) F.axisOff=F.axis-axis;
        F.axisOff=F.axisOff*std::exp(-11.*dt); axis=Unit(axis+F.axisOff,X); F.axis=axis;
        V bow=Cross(axis,way); bow=Long(bow)>1.e-3?Unit(bow):Y;
        const V K=H+way*along+bow*out;
        const V d1=K-H, d2=A-K;
        const V r1=body.rest[L.knee]-body.rest[L.hip], r2=body.rest[L.ankle]-body.rest[L.knee];
        G[L.hip]=Limbed(d1,bow)*Back(Limbed(r1,Y)); G[L.knee]=Limbed(d2,bow)*Back(Limbed(r2,Y));
        G[L.ankle]=T; P[L.knee]=K; P[L.ankle]=A;
        P[L.toe]=A+Turned(T,body.rest[L.toe]-body.rest[L.ankle]);
        if(mine) G[L.toe]=T*About(X,std::max(0.,F.tip)*.92);
        if(dt>0. && !fresh) F.ran=(A-F.ankle)*(1./dt); else F.ran={};
        F.ankle=A; F.turn=T;
    }
    owned=mine; grounded=ground; fresh=false;
}
}
}
