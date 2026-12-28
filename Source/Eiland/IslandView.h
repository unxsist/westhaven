#pragma once

// The camera behind him, whole: where it looks, how it comes round after him, how high it rises over the land,
// and what it looks through. Plain arithmetic in metres and radians against the same walls, floors and land he
// walks on (the models themselves have no collision). No engine types: the pilot only copies the result into the
// camera component, and Tests/Camera.cpp plays for hours with it through his house, the ship, the city and the hills.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace sight
{
struct Point { double x=0.,y=0.,z=0.; };
inline Point operator+(const Point& a,const Point& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Point operator-(const Point& a,const Point& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Point operator*(const Point& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
inline Point Mix(const Point& a,const Point& b,double k) { return a+(b-a)*k; }
inline double Mix(double a,double b,double k) { return a+(b-a)*k; }
inline double Long(const Point& a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }
inline Point Along(double yaw,double pitch) { return {std::cos(pitch)*std::cos(yaw),std::cos(pitch)*std::sin(yaw),std::sin(pitch)}; }
// How much of the way from a to b is free of walls and land: 1 = all of it. For whoever stands somewhere else than the camera (IslandAlbum.cpp).
double Open(const Game& g,const Point& a,const Point& b);

constexpr double Skin=.16;       // the lens stays this far off every wall
constexpr double Slim=.42;       // anything narrower (a post, a trunk) may pass in front of the lens
constexpr double Thick=1.2;      // the deck of a bridge, from the road down to its underside
constexpr double Vault=6.8;      // the inside height of a railway tunnel above the rails

// ---- Movement that looks the same at 30 and at 90 pictures a second

// The part of the way to a goal that is covered in dt.
inline double Part(double rate,double dt) { return 1.-std::exp(-std::max(0.,dt)*rate); }
inline double Soft(double a,double b,double v)
{
    const double t=std::clamp((v-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}
// A vibration of this pitch (rad/s) that the frame rate can still show. Faster than that it would
// only be noise, different on every machine, so it fades out.
inline double Shown(double omega,double dt) { return 1.-Soft(1.1,2.2,omega*dt); }

// ---- What stands in the way. Everything below returns the free part of the way from a to b, 0 to 1.

// The exact moment a ball touches a box, however thin the box and however long the way.
inline double Touch(const Block& b,const Point& a,const Point& d,double radius)
{
    double au,av;                                      // in the directions of the block itself
    b.Own(a.x,a.y,au,av);
    const double out=std::max({std::abs(au)-b.halfX,std::abs(av)-b.halfY,b.low-a.z,a.z-b.top});
    if(out<=0.) return 1.;                             // it starts inside: a hollow thing drawn as one block
    const double r=std::min(radius,out*.85);           // leaning against a wall is not a collision
    double in=0.,off=1.;
    const bool turned=b.turn.angle!=0.;
    const double p[3]={turned?au:a.x,turned?av:a.y,a.z},q[3]={d.x*b.turn.c+d.y*b.turn.s,d.y*b.turn.c-d.x*b.turn.s,d.z},mx=turned?0.:b.x,my=turned?0.:b.y;
    const double low[3]={mx-b.halfX-r,my-b.halfY-r,b.low-r},high[3]={mx+b.halfX+r,my+b.halfY+r,b.top+r};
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
    return p.z>b.low-r && p.z<b.top+r && b.Touches(p.x,p.y,r);
}
// Something that stands loose out of doors (a stall, a crate, a rock) and not a part of a building: whatever of that stands
// before him or would be cut open by the lens is not drawn at all (IslandVeil.cpp), so the lens does not have to look through it.
inline bool Loose(const Game& g,int i)
{
    const Block& b=g.walls[size_t(i)];
    return b.halfX<2.6 && b.halfY<2.6 && b.low<-50. && b.top-Surface(b.x,b.y)<9.;
}
// A small thing that got its wall at the very end: the lens passes over it, it goes out of the picture by itself. A part of something large does not.
inline bool Small(const Block& b) { return b.firm && !b.stays; }
// Walls, floors, ceilings and buildings. A post only counts when the lens itself would be inside it (`posts`).
inline double Walls(const Game& g,const Point& a,const Point& b,double radius,bool posts=false)
{
    const Point d=b-a;
    double free=1.;
    g.crash.Walls(g.walls).Near((a.x+b.x)*.5,(a.y+b.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+radius+.1,[&](int i) {
        const Block& w=g.walls[i];
        if(Small(w) || (Post(w) && !(posts && Within(w,b,.2)))) return;
        free=std::min(free,Touch(w,a,d,radius));
    });
    return std::min(free,g.blokken.Vrij(a.x,a.y,a.z,d.x,d.y,d.z,radius));          // and the blocks of his island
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
// Everything on wheels, wings or water that stands or drives near a place, his own ride not counted: as boxes.
struct Crate { double x=0.,y=0.,z=0.,cs=1.,sn=0.,halfL=2.3,halfW=.95,high=1.5; bool parked=false; };
template<class See> void Crates(const Game& g,double px,double py,double far,See&& see)
{
    const auto give=[&](const Pose& p,double halfL,double halfW,double high,bool parked) {
        if(std::abs(p.x-px)<far+halfL && std::abs(p.y-py)<far+halfL) see(Crate{p.x,p.y,p.z,std::cos(p.yaw),std::sin(p.yaw),halfL,halfW,high,parked});
    };
    for(int v=1;v<VehicleCount;v++) {
        if(v==g.active || !g.present[size_t(v)] || std::abs(g.fleet[size_t(v)].x-px)>far+40. || std::abs(g.fleet[size_t(v)].y-py)>far+40.) continue;
        const Model& m=g.Ride(Vehicle(v));
        const bool plane=m.kind==Kind::Plane,heli=m.kind==Kind::Heli;
        give(g.fleet[size_t(v)],heli?std::min(m.length*.5,3.4):m.length*.5,plane?std::clamp(m.length*.08,.8,3.4):heli?1.5:m.width*.5,
            plane?std::clamp(m.length*.2,2.4,8.):heli?2.8:m.length<3.?1.2:m.length<5.4 && m.wheel<.45?1.5:m.length<7.6?2.7:3.3,true);
    }
    if(g.crash.roads) for(const Driver& c:g.crash.roads->Cars())
        if(!c.loose) give(c.p,RoadNetwork::HalfLength(c.type),c.type==Body::Bus?1.25:1.,c.type==Body::Bus?3.1:c.type==Body::Van?2.3:1.45,false);
    for(const auto& e:g.crash.extras) if(e.on && !e.gone) give(e.p,e.halfL,e.halfW,1.45,false);
    if(g.schat.There(g)) { Pose at; at.x=g.schat.x; at.y=g.schat.y; at.z=g.schat.z; give(at,.95,.95,1.9,false); }      // the chest for two
}
inline double Touch(const Crate& c,const Point& a,const Point& d,double grow)
{
    const double ox=a.x-c.x,oy=a.y-c.y;
    const double from[3]={ox*c.cs+oy*c.sn,oy*c.cs-ox*c.sn,a.z-c.z-c.high*.5},go[3]={d.x*c.cs+d.y*c.sn,d.y*c.cs-d.x*c.sn,d.z};
    const double half[3]={c.halfL+grow,c.halfW+grow,c.high*.5+grow};
    double in=0.,out=1.;
    bool within=true;
    for(int i=0;i<3;i++) {
        within&=std::abs(from[i])<half[i];
        if(std::abs(go[i])<1e-9) { if(std::abs(from[i])>=half[i]) return 1.; continue; }
        const double u=(-half[i]-from[i])/go[i],v=(half[i]-from[i])/go[i];
        in=std::max(in,std::min(u,v)); out=std::min(out,std::max(u,v));
        if(in>=out) return 1.;
    }
    return within?1.:in;                               // whoever is inside of it is not stopped by it
}
// Inside a cave or the tunnel of a road: the same, with the floor that somebody at that height stands on. (Without this the lens took the top of the hill for the ground
// there, and sat in his roof from one mouth to the other.)
inline bool Grottoes=true;              // Game::wens.oud: the picture as it was in package 8, to compare
inline bool Grotto(const Point& p,double room,double& ground)
{
    constexpr double Rock=1.e6; if(!Grottoes) return false;
    const double f=shape::Below(p.x,p.y,p.z,Rock); if(f>=Rock) return false;
    if(room>0.) for(const double d:{-room,room}) if(shape::Below(p.x+d,p.y,p.z,Rock)>=Rock || shape::Below(p.x,p.y+d,p.z,Rock)>=Rock) return false;
    ground=f; return true;
}
// Inside a tunnel: how high the ground is there. `room` is what has to stay free of its walls.
inline bool Tube(const Point& p,double room,double& ground)
{
    if(Grotto(p,room,ground)) return true;
    double s=0.,side=0.,z=0.;
    if(!RailNear(p.x,p.y,Rail::Bore-room,s,side,z)) return false;
    const RailSpan* r=RailSpanAt(s);
    if(!r || r->on!=Footing::Tunnel || p.z<z-.6 || p.z>z+Vault-room) return false;
    ground=z-Rail::Ballast;
    return true;
}
// And how high the vault is there.
inline bool Ceiling(const Point& p,double& top)
{
    if(Grottoes && shape::Roofed(p.x,p.y,p.z,top)) return true;
    double s=0.,side=0.,z=0.;
    if(!RailNear(p.x,p.y,Rail::Bore,s,side,z)) return false;
    const RailSpan* r=RailSpanAt(s);
    if(!r || r->on!=Footing::Tunnel || p.z<z-.6 || p.z>z+Vault) return false;
    top=z+Vault; return true;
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
// The same with the pools that are dug into it.
inline double Soil(const Game& g,const Point& p,double water=0.)
{
    double f=Bottom(p,water);
    for(const Basin& b:g.basins) if(std::abs(p.x-b.x)<b.halfX && std::abs(p.y-b.y)<b.halfY && f>b.level-b.depth && f<b.level+.8) f=b.level-b.depth;
    return f+g.pencil.Raise(p.x,p.y);        // and the hill he drew there
}
// The land between him and the lens: the part of the way that stays above it. With `rise` it also says
// how much higher the lens should stand to look over it (`least`: to see over it at all), up to `most`,
// and the answer is a wish: where the land rises towards that limit (a cliff) the boom already shortens,
// long before it has to.
inline double Land(const Game& world,const Point& a,const Point& b,double water,double most,double* rise=nullptr,double* least=nullptr)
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
        return Soil(world,q,water)+room*t-q.z;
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

// ---- What he never has to think about

constexpr double Degree=.017453292519943;
// The lens is given as it is on an ordinary screen (16:9). A wider screen shows more at the sides, never less above and
// below (AspectRatio_MaintainYFOV): half the height of the picture, a metre away.
inline double High(double fov) { return std::tan(fov*.5*Degree)/1.7778; }
// Limits for a young child, for everything he did not ask for with the mouse. Tests/Camera.cpp guards them.
constexpr double TurnMost=118.*Degree;    // the view comes round no faster than this, a second
constexpr double TurnKick=520.*Degree;    // and gathers that speed no quicker
constexpr double NodMost=42.*Degree;      // up and down
constexpr double NodKick=230.*Degree;
constexpr double TiltMost=1.2*Degree;     // the horizon stays level
constexpr double LensMost=13.;            // degrees of lens a second
constexpr double SpiceMost=.022;          // metres: everything that shakes it together, never more
constexpr double Glance=.55;              // of the way that the lens swings aside in a room, this much the view turns along
constexpr double Heave=70.;               // m/s2: up and down the lens gathers speed no quicker than this
constexpr double Clear=.75;               // metres that the lens stays above a slope it swings round over
constexpr double Calm=.62;                // of half the width: what matters in a picture that stands still is within this
constexpr double Gap=.3;            // the picture starts this far past whatever it looks through: panels, frames and a television hang on a wall

// Turns something towards a goal: it gathers speed and slows down, and never goes faster than `most`.
struct Swivel {
    double rate=0.;
    double Step(double left,double k,double most,double kick,double dt);
};
// Points somewhere that may move, bend and jump: right on it as long as that goes calmly, and when it does not, it catches up as fast as it may.
struct Pointer {
    double at=0.,vel=0.,aim=0.;
    void Set(double v,double speed=0.) { at=aim=v; vel=speed; }
    void Step(double goal,double most,double kick,double dt);
};
// Follows a number that may jump: no lag behind something that moves evenly, and no jerk when it suddenly moves otherwise.
struct Track {
    double at=0.,vel=0.,seen=0.,lead=0.;
    void Set(double v,double speed=0.) { at=seen=v; vel=lead=speed; }
    void Step(double goal,double w,double dt);
    // The same for up and down, softer still: its speed never jumps either (`Heave`). `slack` is how far off it may be before
    // it pulls harder. `going` is how fast the goal will be moving in a moment, if somebody knows.
    void Ease(double goal,double w,double slack,double dt,double going=1.e9,double heave=Heave);
    // Along with somebody who swings and falls far: no slack and no pull that gets harder, so that his bow stays one bow in the picture.
    void Along(double goal,double w,double dt,double going,double glide=42.);          // glide (m/s2): when he stops at the top of a climb it glides on up a little instead of stopping dead with him
};

// A picture that stands still beside something (Framing::hold): from the side that shows all of `at` (the first one is his own
// ride) with the least turning away from `toward`, not through a wall and nothing that matters behind another.
void Watch(const Game& g,Framing& f,const Point* at,int count,double toward,double tilt,double least);
bool Shows(const Framing& f,const Point* at,int count);      // is all of that still well inside it
// Beside a looping the lens stands still, somewhat higher than he began, and looks up along with him part of the way, through a narrower
// lens: so it can stand near, and he is never a speck at the top. (Tests/Vlucht.cpp beeld: never smaller than a third, never faster.)
constexpr double LoopEyes=.52,LoopLens=73.,LoopQuick=5.,LoopMost=28.;      // the part, degrees of lens, how quick, degrees a second at most
constexpr double LoopAside=.4,LoopRise=.6,LoopOut=4.;                   // radians beside him, how high (1 is the middle of the round), and where in the round it goes back behind him
bool Follows(const Framing& f,const Point& eye,const Point& he,double size);      // is he, so large, well inside the picture then

// His hands in this frame: the mouse and the right stick in radians, the button that says "that way", and the wheel.
struct Hand { double x=0.,y=0.,stickX=0.,stickY=0.; bool hold=false; int wheel=0; };
// What only the pilot knows.
struct Scene {
    bool cut=false;          // a new picture: everything at once, and behind him
    bool snap=false;         // a new picture too, but he goes on looking the same way
    double jolt=0.;          // a bang nearby
    double aspect=1.7778;    // width of the screen against its height
};
struct Lens {
    Point eye;
    double yaw=0.,pitch=0.,roll=0.,fov=76.;
    double clip=.1;          // the picture begins this many metres in front of the lens: it looks through what is nearer
    bool cut=false;
};

// ---- What drives or is parked, before the lens

// The picture as it is made: where from, which way, and half of its width and height a metre away.
struct Pane { Point eye,way,right,up; double wide=1.,high=.5,clip=.1; };
Pane Picture(const Lens& lens,double aspect);
// Does the part `from` to `to` of the way `d` from `o` lie in a box round nought?
inline bool Crosses(const Point& o,const Point& d,const Point& half,double from,double to)
{
    const double p[3]={o.x,o.y,o.z},q[3]={d.x,d.y,d.z},h[3]={half.x,half.y,half.z};
    for(int i=0;i<3;i++) {
        if(std::abs(q[i])<1e-9) { if(std::abs(p[i])>h[i]) return false; continue; }
        const double u=(-h[i]-p[i])/q[i],v=(h[i]-p[i])/q[i];
        from=std::max(from,std::min(u,v)); to=std::min(to,std::max(u,v));
        if(from>=to) return false;
    }
    return true;
}
// A place (or a way) as the body itself sees it, from its middle.
inline Point Within(const Crate& c,const Point& p,bool place)
{
    const double x=place?p.x-c.x:p.x,y=place?p.y-c.y:p.y;
    return {x*c.cs+y*c.sn,y*c.cs-x*c.sn,place?p.z-c.z-c.high*.5:p.z};
}
inline Pane Within(const Crate& c,const Pane& s)
{
    Pane o=s; o.eye=Within(c,s.eye,true); o.way=Within(c,s.way,false); o.right=Within(c,s.right,false); o.up=Within(c,s.up,false);
    return o;
}
// Below, the picture and the places are as the body sees them; `half` is its size, without wings, rotors and masts.
// Would the lens be in it, or cut it open? The picture begins at `clip`: a hand's breadth more, so that it goes before that.
bool Cuts(const Pane& s,const Point& half,double slack);
// Are all of these places behind it?
bool Behind(const Point& eye,const Point* at,int count,const Point& half);
// What has to be seen of him on foot: from his knees to his crown.
constexpr int Spots=6;
void Whole(const Point& feet,const Point& right,Point (&at)[Spots]);
// Whether something that drives or is parked makes way for the picture. As a rule: no. Until 22 December 2026 whatever came
// between him and the lens went, and he saw every car he walked up to disappear. Now it only happens when the lens itself is
// in it, or when it hides all of him for longer than a moment (`parked`: it will not drive on by itself); and then it does not
// go, it turns to glass.
struct Hiding
{
    double wait=0.,covered=0.;
    bool Step(bool cut,bool behind,bool parked,double dt);
};

class Chase
{
public:
    // Which way he looks. Whoever sets `yaw` from outside (a jump on the map) gets that at once.
    double yaw=0.,pitch=-.18;
    double looks=0.;                     // seconds that a look of his own still counts
    double zoom=1.;
    double handX=0.,handY=0.;            // all that his hand ever turned it: for a picture that somebody else makes
    Control given;                       // what he presses in this step, after everything that came in between

    // Before the step: the mouse turns the view, and the keys mean what they meant when he pressed them.
    // On foot `c.viewYaw` goes to the game; in a ride with the button held it steers for him.
    void Look(const Game& g,Control& c,const Hand& hand,double dt);
    // After the step.
    Lens Follow(const Game& g,const Scene& scene,double dt);
    // Another camera made the picture until now (a bang, the finish): go on from there and flow back behind him.
    void Adopt(const Point& eye,double toward,double tilt,double angle);
    // Somebody wants him to look that way for a moment.
    void Wish(double toward,double seconds) { wish=toward; wishing=seconds; }
    bool Aiming() const { return aiming; }

    // For the tests and the log.
    double arm=1.,range=0.,lift=0.,crane=0.,clip=.1;

private:
    struct Boom { Point focus; double range=4.,side=0.,height=0.,halfL=.3,halfW=.3,top=.3,heading=0.,water=0.,beside=0.; bool straight=false,suit=false; };      // straight: no swinging aside round what stands behind him (IslandHeld.h, at speed)
    Point Swing(const Game& g,const Boom& b,bool snap,double dt);
    double kerb=0.,queued=0.;            // how much higher to look over a car that stopped behind him, and how long it is there
    double Through(const Game& g,const Point& eye,const Point& him,double tall,double body,double angle,double aspect,bool snap,double dt);

    // The keys
    double frame=0.,key=0.,pressed=0.,released=9.,flutter=0.,drive=0.;
    bool walking=false;
    int keys=0;
    double seen=1.e9;                    // the yaw this left behind: anything else came from outside
    // The mouse
    double nudgeX=0.,nudgeY=0.,quiet=9.;
    bool engaged=false,aiming=false;
    double wheeled=99.;
    // The turning
    Swivel turn,nod,bow,tip,lean,eyes;
    double vaulted=0.,vaultYaw=0.,vaultPitch=0.,vaultSees=0.,vaultNod=0.,lid=1.5,wings=4.;  // a long ride in a tunnel: 0 to 1, how steep the boom may stand there, and how far aside
    Pointer swung,glances; Swivel hood,flaps;      // where the boom and the view then point, and what moves those two limits
    double gaze=0.,seenPitch=0.;         // beside a looping: turned along with him
    double ease=1.,wish=0.,wishing=0.,tumbled=9.,railYaw=1.e9,hauls=0.,pitched=9.,turning=0.,wasYaw=0.;
    // Where he is, smoothed
    double airy=0.;                      // 0 to 1: beside a looping
    bool waspak=false; Track x,y,z,heap,over,tail;          // `heap` and `over`: how much higher for the land; `tail`: the height of the lens itself
    Point spot;
    Vehicle ride=Foot;
    bool fresh=true;
    double level=1.31,height=.23,side=0.,fov=76.,roof=0.,room=5.,seat=0.,shoulder=1.,armRate=0.,plunge=0.,wet=-1.e9,reverse=0.,dip=0.,bend=0.,climb=0.,roll=0.;
    Point carry; double carried=1.,carrying=.6;      // from the last picture to this one
    Point carrySpeed,last,was; bool adopted=false; Point adoptEye; double above=0.;             // above: how much further up the other one looked than this one may
    // What the thing he is busy with asks for
    double framedRange=0.,framedPitch=0.; Track asideX,asideY,asideZ;
    double held=0.; Track stillX,stillY,stillZ,stillFar;              // the picture that stands still: 0 behind him, 1 there
    double besides=0.,besideWay=1.,share=.55;                               // and how far the lens stands beside him
    double clipHold=0.,seeThrough=0.,fore=.1;
    std::vector<Crate> around;           // what stands and drives around him
    std::vector<const Block*> pillars;   // for this picture only
    int feeler=0; double feel[8]={5.,5.,5.,5.,5.,5.,5.,5.};
    double hillside=0.,bound=0.;         // how steep the land is under his feet (1 is 45 degrees); how far the view still has to come round
    double hid=0.; bool detour=false;     // how long a small thing (a statue, a stall) has stood before him; the lens goes round it
    double through=0.,steepness=0.,suited=0.,leapt=0.; bool crag=false;      // on a steep hillside: it goes through the edge behind him instead of over it
};
}
}
