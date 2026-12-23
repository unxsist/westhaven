#pragma once
// The camera as it was until 20 December 2026, only to compare the new one with (CAMERA_OLD=1 ./Camera).

// Where the camera behind him can stand: how far the boom reaches before a wall, how high it must
// rise over the land, and how it comes back without a jerk. Plain arithmetic in metres and radians
// against the same walls, floors and land he walks on (the models themselves have no collision).
// No engine types: Tests/Camera.cpp runs it through his house, the ship and the hills.
#include "IslandView.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace before
{
struct Point { double x=0.,y=0.,z=0.; };
inline Point operator+(const Point& a,const Point& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Point operator-(const Point& a,const Point& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Point operator*(const Point& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
inline Point Mix(const Point& a,const Point& b,double k) { return a+(b-a)*k; }
inline double Long(const Point& a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }
inline Point Along(double yaw,double pitch) { return {std::cos(pitch)*std::cos(yaw),std::cos(pitch)*std::sin(yaw),std::sin(pitch)}; }

constexpr double Skin=.16;       // the lens stays this far off every wall
constexpr double Slim=.42;       // anything narrower (a post, a trunk) may pass in front of the lens
constexpr double Thick=1.2;      // the deck of a bridge, from the road down to its underside
constexpr double Haste=4.5;      // the boom never shortens faster than this many times its length a second
constexpr double Vault=6.8;      // the inside height of a railway tunnel above the rails

// ---- Movement that looks the same at 30 and at 90 pictures a second

// The part of the way to a goal that is covered in dt.
inline double Part(double rate,double dt) { return 1.-std::exp(-std::max(0.,dt)*rate); }
inline double Soft(double a,double b,double v)
{
    const double t=std::clamp((v-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}
// Turns the view towards a heading: a share of what is left, never faster than `most` (rad/s).
inline double Turned(double view,double goal,double rate,double most,double dt)
{
    return Wrap(view+std::clamp(Wrap(goal-view)*Part(rate,dt),-most*dt,most*dt));
}
// A vibration of this pitch (rad/s) that the frame rate can still show. Faster than that it would
// only be noise, different on every machine, so it fades out.
inline double Shown(double omega,double dt) { return 1.-Soft(1.1,2.2,omega*dt); }
// A kerb, a step or a deck lifts him in one frame. The camera takes the jump over in `slack` and lets
// go of it gently; `usual` (m/s) is what a slope or a fall can do by itself.
inline void Settle(double& last,double& slack,double z,double usual,double dt)
{
    const double moved=z-last, extra=moved-std::clamp(moved,-usual*dt,usual*dt);
    last=z;
    if(std::abs(extra)>2.5) { slack=0.; return; }      // he was put somewhere else
    slack=std::clamp((slack-extra)*(1.-Part(9.,dt)),-.9,.9);
}
// From one place to another round a centre, so that the camera never flies through what it looks at.
inline Point Arc(const Point& centre,const Point& from,const Point& to,double k)
{
    const Point a=from-centre,b=to-centre;
    const double ra=std::hypot(a.x,a.y),rb=std::hypot(b.x,b.y);
    if(ra<.3 || rb<.3) return Mix(from,to,k);
    const double start=std::atan2(a.y,a.x),turn=Wrap(std::atan2(b.y,b.x)-start);
    const double angle=start+turn*k,r=ra+(rb-ra)*k;
    return {centre.x+std::cos(angle)*r,centre.y+std::sin(angle)*r,from.z+(to.z-from.z)*k};
}
// How long such a move takes: longer when it has to swing round or stand much further back.
inline double ArcTime(const Point& centre,const Point& from,const Point& to)
{
    const Point a=from-centre,b=to-centre;
    const double turn=std::abs(Wrap(std::atan2(b.y,b.x)-std::atan2(a.y,a.x)));
    return .44+.11*turn+.22*std::min(1.,std::abs(Long(b)-Long(a))/18.);
}

// ---- What stands in the way. Everything below returns the free part of the way from a to b, 0 to 1.

// The exact moment a ball touches a box, however thin the box and however long the way.
inline double Touch(const Block& b,const Point& a,const Point& d,double radius)
{
    const double out=std::max({std::abs(a.x-b.x)-b.halfX,std::abs(a.y-b.y)-b.halfY,b.low-a.z,a.z-b.top});
    if(out<=0.) return 1.;                             // it starts inside: a hollow thing drawn as one block
    const double r=std::min(radius,out*.85);           // leaning against a wall is not a collision
    double in=0.,off=1.;
    const double p[3]={a.x,a.y,a.z},q[3]={d.x,d.y,d.z};
    const double low[3]={b.x-b.halfX-r,b.y-b.halfY-r,b.low-r},high[3]={b.x+b.halfX+r,b.y+b.halfY+r,b.top+r};
    for(int i=0;i<3;i++) {
        if(std::abs(q[i])<1e-9) { if(p[i]<=low[i] || p[i]>=high[i]) return 1.; continue; }
        const double u=(low[i]-p[i])/q[i],v=(high[i]-p[i])/q[i];
        in=std::max(in,std::min(u,v)); off=std::min(off,std::max(u,v));
        if(in>=off) return 1.;
    }
    return in;
}
inline bool Post(const Block& b) { return b.halfX<Slim && b.halfY<Slim; }
inline bool Within(const Block& b,const Point& p,double r)
{
    return std::abs(p.x-b.x)<b.halfX+r && std::abs(p.y-b.y)<b.halfY+r && p.z>b.low-r && p.z<b.top+r;
}
// Walls, floors, ceilings and buildings. A post only counts when the lens itself would be inside it (`posts`).
inline double Walls(const Game& g,const Point& a,const Point& b,double radius,bool posts=false)
{
    const Point d=b-a;
    double free=1.;
    g.crash.Walls(g.walls).Near((a.x+b.x)*.5,(a.y+b.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+radius+.1,[&](int i) {
        const Block& w=g.walls[i];
        if(Post(w) && !(posts && Within(w,b,.2))) return;
        free=std::min(free,Touch(w,a,d,radius));
    });
    return free;
}
// Trains, stations and the railings of the railway bridges.
inline double Trains(const Game& g,const Point& a,const Point& b,double radius)
{
    const double length=Long(b-a);
    double s=0.,side=0.,z=0.;
    if(length<.01 || !RailNear(a.x,a.y,length+26.,s,side,z) || g.rail.Solid(a.x,a.y,a.z,radius)) return 1.;
    const int n=std::clamp(int(std::ceil(length/.6)),2,48);
    const auto solid=[&](double t) { const Point q=Mix(a,b,t); return g.rail.Solid(q.x,q.y,q.z,radius); };
    for(int k=1;k<=n;k++) if(solid(double(k)/n)) {
        double in=double(k-1)/n,out=double(k)/n;
        for(int i=0;i<7;i++) { const double m=(in+out)*.5; (solid(m)?out:in)=m; }
        return in;
    }
    return 1.;
}
// Inside a railway tunnel: how high the ground is there. `room` is what has to stay free of its walls.
inline bool Tube(const Point& p,double room,double& ground)
{
    double s=0.,side=0.,z=0.;
    if(!RailNear(p.x,p.y,Rail::Bore-room,s,side,z)) return false;
    const RailSpan* r=RailSpanAt(s);
    if(!r || r->on!=Footing::Tunnel || p.z<z-.6 || p.z>z+Vault-room) return false;
    ground=z-Rail::Ballast;
    return true;
}
// The ground that counts at a height: the road of a bridge for whoever is on it, the land or the water
// for whoever is below it, the track inside a tunnel and not the top of the hill.
inline double Bottom(const Point& p,double water=0.)
{
    double g=0.;
    if(Tube(p,0.,g)) return g;
    g=Surface(p.x,p.y);
    double s=0.,side=0.,z=0.;
    if(p.z>g && RailNear(p.x,p.y,Rail::Deck,s,side,z))
        if(const RailSpan* r=RailSpanAt(s); r && r->on==Footing::Bridge && p.z>z-Thick) g=std::max(g,z-Rail::Ballast);
    if(p.z<g-Thick) if(const double land=Terrain(p.x,p.y); g-land>Thick+.3) g=land;
    return std::max(g,water);
}
// The land between him and the lens: the part of the way that stays above it. With `rise` it also says
// how much higher the lens should stand to look over it (`least`: to see over it at all), up to `most`,
// and the answer is a wish: where the land rises towards that limit (a cliff) the boom already shortens,
// long before it has to.
inline double Land(const Point& a,const Point& b,double water,double most,double* rise=nullptr,double* least=nullptr)
{
    const double length=Long(b-a);
    const int n=std::clamp(int(std::ceil(length/1.1)),4,22);
    double g=0.;
    const bool bored=Tube(a,0.,g);
    // How far the land sticks out above the way there. Nearly nothing is asked close to him.
    const auto over=[&](double t,double room) {
        const Point q=Mix(a,b,t);
        double floor=0.;
        if(Tube(q,.35,floor)) return floor+room*t-q.z;
        if(Tube(q,0.,floor)) return 1.e6;              // in the wall of the tunnel
        return Bottom(q,water)+room*t-q.z;
    };
    if(rise) {
        double wish=1.;
        *rise=*least=0.;
        if(!bored) for(int k=1;k<=n;k++) {
            const double t=double(k)/n,out=over(t,.55),need=out/std::max(.12,t);
            *rise=std::max(*rise,std::min(need,most));
            *least=std::max(*least,std::min((out-.4*t)/std::max(.12,t),most));
            wish=std::min(wish,1.+(t-1.)*Soft(.55*most,1.1*most,need));
        }
        return wish;
    }
    for(int k=1;k<=n;k++) if(over(double(k)/n,.12)>0.) {
        double in=double(k-1)/n,out=double(k)/n;
        for(int i=0;i<7;i++) { const double m=(in+out)*.5; (over(m,.12)>0.?out:in)=m; }
        return in;
    }
    return 1.;
}

// ---- The boom itself

// What it remembers from one picture to the next. The pilot keeps the numbers.
struct Boom {
    double &arm;        // how much of its length is out, 0 to 1
    double &lift;       // metres higher, to look over the land
    double &crane;      // radians steeper, to look over him when a wall leaves no room behind
    double &shoulder;   // how much of the sideways step there is room for, 0 to 1
    double &hold;       // seconds it stays in after an obstacle, so that a row of pillars does not pump
};
struct Shot {
    Point focus;                                     // what it looks at
    double yaw=0.,pitch=0.,range=4.,side=0.,height=0.;
    double halfL=.3,halfW=.3,top=.3,heading=0.;      // what he sits in, round the focus: never inside it
    double room=.5;                                  // it starts to give way this far from a wall
    double water=0.;                                 // the lowest it may come, -1e9 when he dives
    bool snap=false;                                 // a new picture: no easing
    bool cage=false;                                 // in a lift with him: the floors go by, and nothing pushes it
    double blend=1.; Point from;                     // on its way from another camera
};
struct Frame { Point eye; double pitch=0.; };

// From a point in or beside the body: how far back until the lens is clear of it.
inline double Clearance(const Shot& s,const Point& pivot,const Point& back,double room)
{
    const Point p=pivot-s.focus;
    const double c=std::cos(s.heading),n=std::sin(s.heading);
    const double at[3]={p.x*c+p.y*n,p.y*c-p.x*n,p.z},go[3]={back.x*c+back.y*n,back.y*c-back.x*n,back.z};
    const double half[3]={s.halfL+room,s.halfW+room,s.top+room};
    double out=1.e9;
    for(int i=0;i<3;i++) {
        if(i<2?std::abs(at[i])>=half[i]:at[i]>=half[i]) return 0.;
        if(std::abs(go[i])<1e-6 || (i==2 && go[i]<0.)) continue;
        out=std::min(out,((go[i]>0.?half[i]:-half[i])-at[i])/go[i]);
    }
    return out;
}

inline Frame Swing(const Game& g,const Shot& s,Boom b,double dt)
{
    const auto ease=[&](double& value,double goal,double rate) { value+=(goal-value)*(s.snap?1.:Part(rate,dt)); };
    if(s.snap) b.lift=b.crane=0.;
    // A step aside first, as far as there is room. From there the boom runs straight back, so that a
    // short boom looks over his shoulder and not out of his head.
    const Point right{-std::sin(s.yaw),std::cos(s.yaw),0.};
    if(s.cage) {
        if(s.snap) b.arm=b.shoulder=1.;
        b.crane+=std::clamp(-b.crane,-1.5*dt,1.5*dt);
        ease(b.lift,0.,6.); ease(b.arm,1.,9.); ease(b.shoulder,1.,8.);
        const Point stand=s.focus+Point{0.,0.,s.height}+right*(s.side*b.shoulder);
        return {Mix(stand,stand+Along(s.yaw,s.pitch-b.crane)*-s.range+Point{0.,0.,b.lift},b.arm),s.pitch-b.crane};
    }
    const Point high=s.focus+Point{0.,0.,s.height*Walls(g,s.focus,s.focus+Point{0.,0.,s.height},Skin)};
    const Point aside=right*s.side;
    ease(b.shoulder,Walls(g,high,high+aside,.26),8.);
    b.shoulder=std::min(b.shoulder,Walls(g,high,high+aside,Skin));
    const Point pivot=high+aside*b.shoulder;
    const auto back=[&](double crane) { return Along(s.yaw,s.pitch-crane)*-1.; };
    const double most=.45*s.range+.6;
    const auto reach=[&](const Point& to,double radius) {
        return std::min({Walls(g,pivot,to,radius),Trains(g,pivot,to,std::min(radius,.3)),Land(pivot,to,s.water,most)});
    };

    // No room behind him: look down over him instead of into him.
    const double margin=b.crane>.02?1.15:1.,apart=std::min(.6,.2+.15*s.halfL);      // a car needs more air than a boy
    const auto spare=[&](double crane) {
        const Point way=back(crane);
        Point to=pivot+way*s.range;
        to.z+=b.lift;
        const double body=Clearance(s,pivot,way,apart)*margin+.1;
        // A camera just beyond the rear bumper is technically clear but
        // a tall rig fills the whole screen. Leave room to see its outline.
        const double frame=s.halfL>1.?std::min(.68*s.range,s.halfL*1.65+s.halfW):0.;
        return reach(to,Skin)*s.range-std::max(body,frame);
    };
    double goal=0.;
    if(spare(0.)<0.) {
        const double limit=std::max(0.,s.pitch+1.3);
        double best=-1.e9,step=.16;
        bool found=false;
        for(double c=step;c<limit+step && !found;c+=step) {
            const double at=std::min(c,limit),left=spare(at);
            if(left>=0.) {
                double in=at-step,out=at;
                for(int i=0;i<5;i++) { const double m=(in+out)*.5; (spare(m)>=0.?out:in)=m; }
                goal=out; found=true;
            } else if(left>best) { best=left; goal=at; }
        }
    }
    // Never faster than the eye can follow: a floor or a post that comes between for a moment is no reason to swing up.
    if(s.snap) b.crane=goal;
    else b.crane+=std::clamp((goal-b.crane)*Part(goal>b.crane?9.:2.6,dt),-1.5*dt,3.*dt);

    Point eye=pivot+back(b.crane)*s.range;
    double rise=0.,least=0.;
    const double land=Land(pivot,eye,s.water,most,&rise,&least);
    ease(b.lift,rise,rise>b.lift?14.:3.);
    b.lift=std::max(b.lift,least);
    eye.z+=b.lift;
    if(s.blend<1.) eye=Arc(s.focus,s.from,eye,s.blend);

    // It gives way before the wall is there, and comes back later and slower than it went.
    const double hard=reach(eye,Skin);
    double soft=std::min({hard,land,Walls(g,pivot,eye,s.room,true)});
    // Feelers to both sides: the corner of a wall that comes nearer shortens it little by little, so
    // that nothing is left to jump over when the corner is there.
    for(double turn:{-.48,-.36,-.24,-.12,.12,.24,.36,.48}) {
        const Point d=eye-pivot;
        const double c=std::cos(turn),n=std::sin(turn);
        const double free=Walls(g,pivot,pivot+Point{d.x*c-d.y*n,d.x*n+d.y*c,d.z},Skin);
        soft=std::min(soft,1.+(1.-free)*(std::abs(turn)/.6-1.)*Soft(.12,.4,free));
    }
    for(int i=1;i<VehicleCount;i++) {
        // A parked car or bus: in front of it, not in it.
        if(i==g.active || !g.present[i] || g.KindOf(Vehicle(i))!=Kind::Car) continue;
        const Pose& p=g.fleet[i];
        const Model& m=g.Ride(Vehicle(i));
        if(std::abs(p.x-eye.x)>m.length || std::abs(p.y-eye.y)>m.length) continue;
        const double c=std::cos(p.yaw),n=std::sin(p.yaw);
        const auto local=[&](const Point& q) { return Point{(q.x-p.x)*c+(q.y-p.y)*n,(q.y-p.y)*c-(q.x-p.x)*n,q.z-p.z}; };
        const Block body{0.,0.,m.length*.5,m.width*.5,m.length<5.6?1.6:m.length<7.5?2.4:3.4,-.5};
        const Point a=local(pivot),e=local(eye);
        if(Within(body,e,.2)) soft=std::min(soft,Touch(body,a,e-a,.2));
    }
    // A side feeler must not pull the lens through the vehicle. Only
    // impose this limit if the direct path to the lens is actually clear.
    if(s.halfL>1. && s.blend>=1.) soft=std::max(soft,std::min(hard,.68));
    if(s.snap) { b.arm=soft; b.hold=0.; }
    else if(soft<b.arm) { b.arm-=std::min((b.arm-soft)*Part(13.,dt),Haste*dt); b.hold=.16; }
    else if((b.hold-=dt)<=0.) { b.hold=0.; b.arm+=std::min((soft-b.arm)*Part(3.4,dt),1.2*dt); }
    if(b.arm>hard) {
        // Something came between. The lens is pulled through quickly, but it never stands in a wall.
        const Point at=Mix(pivot,eye,b.arm);
        bool inside=s.snap || g.rail.Solid(at.x,at.y,at.z,.05) || at.z<Bottom(at,s.water)+.1;
        g.crash.Walls(g.walls).Near(at.x,at.y,.2,[&](int i) { inside|=!Post(g.walls[i]) && Within(g.walls[i],at,.06); });
        if(inside) b.arm=hard; else b.arm-=std::min((b.arm-hard)*Part(16.,dt),Haste*dt);
    }
    return {Mix(pivot,eye,b.arm),s.pitch-b.crane-std::atan2(std::max(0.,b.lift-.6),s.range)*.8};
}

// ReadInput and ChaseCamera as they were, without the engine.
struct Chase
{
    double yaw=0.,pitch=-.18,CameraWait=0.,Zoom=1.,ease=1.;
    double ChaseRange=0.,ChaseHeight=0.,ChaseSide=0.,ChaseFov=0.,ChaseRoll=0.,SpringArm=1.,ChaseLift=0.,ChaseCrane=0.,ChaseShoulder=1.,ChaseHold=0.,ChaseZ=0.,ChaseSlack=0.,ChaseDeck=0.,ChaseLevel=1.31,ChaseSeat=0.,ChaseBody=0.;
    double SwitchTime=0.,SwitchSpan=0.,Plunge=0.;
    bool air=false; Point spot,last,SwitchFrom,SwitchRest; double wasYaw=0.,wasPitch=0.; Vehicle LastRide=Foot; Control given;
    static double Lerp(double a,double b,double k) { return a+(b-a)*k; }
    void Look(const Game& g,Control& C,double mx,double my,bool hold,double Dt)
    {
        const bool Walking=g.active==Foot;
        const bool Stirred=std::abs(mx)+std::abs(my)>.013;
        if(Stirred) CameraWait=Walking?6.:1.35;
        CameraWait=std::max(0.,CameraWait-Dt);
        yaw=Wrap(yaw+mx); pitch=std::clamp(pitch+my,-1.05,.34);
        if(!Walking && hold) {
            const Pose& Me=g.Player();
            CameraWait=std::max(CameraWait,.4);
            const double Off=Wrap(yaw-Me.yaw);
            if(C.steer!=0.) yaw=Wrap(yaw-Off*(1.-std::exp(-Dt*6.)));
            else if(std::abs(Off)>.015) C.steer=std::clamp(Off*2.6,-1.,1.)*(Me.speed<-.2?-1.:1.);
            const Kind Craft=g.KindOf(g.active);
            if((Craft==Kind::Plane || Craft==Kind::Heli) && C.up==0.) {
                const double Up=pitch+(Craft==Kind::Heli?.33:.29);
                if(std::abs(Up)>.11) C.up=std::clamp((Up-(Up>0.?.11:-.11))/.28,-.75,1.);
            }
        }
        C.viewYaw=yaw;
    }
    sight::Lens Follow(const Game& g,double Dt)
    {
        const Pose& P=g.Player(); const auto& M=g.motion; const Kind Family=g.KindOf(g.active); const Model& Type=g.Ride();
        const bool Walking=Family==Kind::Walk,Hover=Family==Kind::Heli,Flying=Family==Kind::Plane || Hover,Boat=Family==Kind::Boat,Car=Family==Kind::Car;
        const bool Falling=Walking && (g.chute || g.skydive),Swims=g.Swimming(),Cage=g.Lifting() && !g.chutes[g.riding].called;
        const double Depth=g.Under(); const bool Tall=Car && Type.wheel>.45;
        const double Bulk=Walking?1.:std::clamp(std::max(Type.length/(Flying?7.6:Boat?7.2:4.9),Type.width/(Flying?12.5:2.4)),.82,5.2);
        const double Speed=std::abs(P.speed),Fast=Soft(0.,67.,Speed),Rush=std::max(g.boost,g.padBoost>0.?1.:0.);
        const Point here{P.x,P.y,P.z};
        const bool Away=Long(last-here)>3.*ChaseRange+40.,Switch=g.active!=LastRide;
        const bool Leapt=!Switch && Long(spot-here)>6.+2.5*(Speed+std::abs(P.vz))*Dt;
        spot=here;
        const bool Cut=Dt==0. || g.sound==Cue::Reset || ChaseRange==0. || (Switch && Away) || Leapt;
        if(Cut || Switch) {
            if(Cut) SwitchTime=0.; else { SwitchFrom=last; wasYaw=seenYaw; wasPitch=seenPitch; SwitchTime=.44; }
            SwitchSpan=0.; SpringArm=ChaseShoulder=1.; ChaseLift=ChaseCrane=0.;
            LastRide=g.active;
            if(Cut || !Walking) yaw=P.yaw;
            pitch=Flying?-.245:Walking?-.146:Boat?-.155:-.131; CameraWait=0.; ease=1.;
        }
        const auto Filter=[&](double& v,double to,double rate) { v+=(to-v)*((Cut || Switch)?1.:Part(rate,Dt)); };
        ease=CameraWait>0.?0.:std::min(1.,ease+Dt/.8);
        if(CameraWait<=0.) {
            const double Follow=Soft(0.,1.,ease);
            if(!Walking || g.Sliding())
                yaw=Turned(yaw,P.yaw-M.slip*.71*(Car?Soft(2.,9.,Speed):1.),(Car?6.6:5.7)*Follow,Car || Walking?2.4+1.6*std::abs(M.yawRate):std::min(2.4,std::max(36./std::max(1.,ChaseRange),1.3*Type.drive.agility+.1)),Dt);
            const double Grade=g.airborne?std::clamp(P.pitch,-.39,.26):P.pitch;
            double Crest=0.;
            if(Car && !g.airborne && P.pitch<.06) {
                double Last=P.z;
                for(double Run=7.5;Run<31.;Run+=7.5) {
                    const double Next=g.Floor(P.x+Run*std::cos(P.yaw),P.y+Run*std::sin(P.yaw),Last+.6);
                    if(Last-Next>2.2) { Crest=0.; break; }
                    Crest=std::max(Crest,(P.z-Next)/Run+P.pitch); Last=Next;
                }
                Crest*=1.-Soft(0.,.06,P.pitch);
            }
            const double Want=Flying?(g.airborne?(Hover?-.33:-.29):-.235):Cage?-.34:g.Sliding()?(P.pitch<-1.3?-.5:std::clamp(P.pitch*.75-.2,-1.,.1)):Swims?(Depth>.35?std::clamp(P.pitch*.7,-.6,.5)-.1:-.2):
                Walking?(g.skydive?-.78:g.chute?-.46:-.146):Boat?-.157:-.131+.026*Fast+Grade*(g.airborne?.36:.29)-(Car && !g.airborne?std::min(.15,.7*std::max(0.,Crest-Grade-.03)+1.1*Crest):0.);
            const double Nod=(Want-pitch)*Part((Walking?3.:5.8)*Follow,Dt),Most=Walking?1.e9:std::max(.1,6./std::max(1.,ChaseRange))*Dt;
            pitch=Cut || Switch?Want:pitch+std::clamp(Nod,-Most,Most);
        }
        const double Surge=std::clamp(M.acceleration/22.,-1.,1.),Sprint=Soft(1.5,7.4,Speed),Float=Car?Soft(.04,.44,g.airTime):0.;
        const bool Roofed=Walking && !Falling && g.Obstructed(P.x,P.y,P.z+2.3,.05,4.2),Slides=g.Sliding() && !g.chutes[g.riding].called;
        const double Range=Swims?4.7+.35*Speed:Slides?5.2:Cage?1.12:Roofed?3.05+.3*Sprint:Walking?(g.skydive?8.6:g.chute?12.5:4.08+.43*Sprint):Bulk*(Flying?(Hover?14.2:16.8)+g.boost:Boat?9.38:(Tall?7.34:6.57)-.42*Fast+.38*Surge+.73*Float);
        const double Height=Swims?Lerp(46.,12.,Soft(.2,1.,Depth)):Cage?46.:Walking?23.:Bulk*(Flying?112.:Boat?93.:50.+(Tall?41.:0.)-18.*Fast+27.*Float);
        const double Fov=Swims?76.+Speed*1.1:Slides?88.:Cage?88.:Roofed?82.+5.*Sprint:Walking?(Falling?84.:75.+8.*Sprint):Flying?81.+7.*Fast+Rush*8.:Boat?76.+Speed*.32+Rush*8.:73.+22.*Fast+Rush*11.+Surge*2.;
        const double Boomed=ChaseRange;
        Filter(ChaseRange,Range*Zoom,Cage?7.:Walking?4.:7.);
        if(!Cut && !Switch && !Walking && CameraWait<=0.) ChaseRange=std::clamp(ChaseRange,Boomed-9.*Bulk*Dt,Boomed+9.*Bulk*Dt);
        Filter(ChaseHeight,Height,6.); ChaseFov+=(Fov-ChaseFov)*(Cut?1.:Part(4.6,Dt));
        Filter(ChaseSide,Cage?24.:Walking?(47.-Sprint*12.)*(Roofed?.6:1.):Car?std::clamp(-M.yawRate*31.,-46.,46.):0.,5.);
        Filter(ChaseRoll,Car?std::clamp(-M.lean*26.,-1.6,1.6):Flying && g.roll==0.?P.bank*7.:0.,5.4);
        if(Car && !Cut && !Switch && air!=g.airborne) { const double Leap=g.airborne?-ChaseBody:M.compression; ChaseZ+=Leap; ChaseSlack-=Leap; }
        air=g.airborne; ChaseBody=Car?M.compression:0.;
        if(Cut || Switch || g.riding>=0) { ChaseZ=P.z; ChaseSlack=0.; }
        else Settle(ChaseZ,ChaseSlack,P.z,Flying?.5+std::abs(P.vz)+.8*Speed:g.airborne?1.5+std::abs(P.vz)+Speed:Walking?1.2+.9*Speed:1.5+.8*Speed,Dt);
        Filter(ChaseLevel,(Swims?108.:Walking?(g.chute?330.:131.):Bulk*(Flying?239.:Boat?96.:87.))*.01,4.);
        ChaseDeck=Boat && !Cut && !Switch?ChaseDeck+(P.z-ChaseDeck)*Part(1.3,Dt):P.z;
        ChaseDeck=std::clamp(ChaseDeck,P.z-1.6,P.z+1.6);
        // The renderer draws a car where its wheels stand.
        const Point Focus{P.x,P.y,P.z+ChaseLevel+ChaseSlack+.75*(ChaseDeck-P.z)};
        Shot Want;
        Want.focus=Focus; Want.yaw=yaw; Want.pitch=pitch; Want.range=ChaseRange; Want.side=ChaseSide*.01; Want.height=ChaseHeight*.01; Want.heading=Walking?yaw:P.yaw;
        if(!Walking) {
            const double High=Flying?Bulk*3.:Boat?Bulk*1.9:std::max(Tall?2.3:0.,Type.length<5.6?1.6:Type.length<7.5?2.4:3.4);
            Want.halfL=Type.length*.5; Want.halfW=Flying?std::min(Type.width*.5,1.+.12*Type.length):Type.width*.5; Want.top=std::max(.2,High-ChaseLevel);
        }
        Want.room=Roofed?.32:Walking?.5:.5+.25*Bulk; Want.cage=Cage; Want.water=Swims?-1.e9:0.; Want.snap=Cut;
        double Blend=1.;
        if(SwitchTime>0.) {
            if(SwitchSpan<=0.) { SwitchRest=Focus; SwitchSpan=SwitchTime=ArcTime(Want.focus,SwitchFrom,Want.focus-Along(yaw,pitch)*ChaseRange); }
            SwitchTime=std::max(0.,SwitchTime-Dt); Blend=Soft(0.,1.,1.-SwitchTime/SwitchSpan); if(SwitchTime<=0.) SwitchSpan=0.;
            Want.blend=Blend; Want.from=SwitchFrom+Focus-SwitchRest;
        }
        const Frame Found=Swing(g,Want,{SpringArm,ChaseLift,ChaseCrane,ChaseShoulder,ChaseHold},Dt);
        Point Eye=Found.eye; double LookPitch=Found.pitch,LookYaw=yaw;
        if(!Walking && SpringArm<.9 && Blend>=1.) {
            const double Aim=std::atan2(P.z+ChaseLevel*.78-Eye.z,std::hypot(P.x-Eye.x,P.y-Eye.y));
            LookPitch=Lerp(LookPitch,Aim,1.-Soft(.3,.9,SpringArm));
        }
        if(Blend<1.) { LookPitch=wasPitch+(LookPitch-wasPitch)*Blend; LookYaw=Wrap(wasYaw+Wrap(yaw-wasYaw)*Blend); }
        Filter(ChaseSeat,Car?std::clamp(M.compression,-.1,.3):0.,11.);
        const double Kick=Car?ChaseSeat*62.:Walking?4.*std::sin(3.14159*M.landing/.28):0.;
        Eye.z+=(-Kick+(Blend<1.?30.*std::sin(Blend*3.14159):0.))*.01;
        const double Floor=Bottom(Eye,-1.e9);
        double Dry=std::max(Eye.z,std::max(Eye.z<5. && Floor<0.?g.Water(Eye.x,Eye.y):0.,Floor)+(Swims?.38:.25));
        if(Swims && g.tide>.5) Dry=std::max(Dry,g.tide+.3);
        const bool Deeper=Swims && Depth>(Plunge>.5?.22:.5) && Floor<-1.2 && g.tide<.5;
        Plunge=Cut?double(Deeper):Approach(Plunge,Deeper?1.:0.,Dt*5.);
        Eye.z=Plunge>0.?Lerp(Dry,std::max(std::min(Eye.z,-.34),std::min(Floor+.38,-.34)),Soft(0.,1.,Plunge)):Dry;
        last=Eye; seenYaw=LookYaw; seenPitch=LookPitch;
        sight::Lens out; out.eye={Eye.x,Eye.y,Eye.z}; out.yaw=LookYaw; out.pitch=LookPitch; out.roll=ChaseRoll*sight::Degree; out.fov=ChaseFov; out.clip=.1; out.cut=Cut;
        return out;
    }
    double seenYaw=0.,seenPitch=0.;
};
}
}
