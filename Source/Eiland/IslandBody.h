#pragma once

// Things with weight: boxes, balls and everything that can be turned on a lathe (barrels, cones, pins, tyres, poles).
// A body has a mass, a moment of inertia, a place, a rotation and two velocities. Contacts are found once every 1/120
// second, also for what would only touch before that time is over, so that nothing goes through anything. A sequential
// impulse solver with two half steps ("soft step") then gives the pushes: no body weighs on another without a number here.
// What comes to rest falls asleep together with all it touches, and costs nothing until something moves it.
// Metres, seconds and tonnes. No engine types. Included by IslandSim.h.
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace island
{
class Game;
namespace body
{
constexpr double Gravity=15.;        // the same as for his rides: the game is a little quicker than the world
constexpr double Beat=1./120.;       // one step
constexpr int Halves=2;              // and the parts it is solved in

struct Vec { double x=0.,y=0.,z=0.; };
inline Vec operator+(Vec a,Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec operator-(Vec a,Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec operator*(Vec a,double s) { return {a.x*s,a.y*s,a.z*s}; }
inline Vec& operator+=(Vec& a,Vec b) { a.x+=b.x; a.y+=b.y; a.z+=b.z; return a; }
inline Vec& operator-=(Vec& a,Vec b) { a.x-=b.x; a.y-=b.y; a.z-=b.z; return a; }
inline double Dot(Vec a,Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec Cross(Vec a,Vec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double Size(Vec a) { return std::sqrt(Dot(a,a)); }
inline Vec Unit(Vec a) { const double s=Size(a); return s>1.e-12?a*(1./s):Vec{0.,0.,1.}; }
struct Quat { double x=0.,y=0.,z=0.,w=1.; };
inline Quat operator*(const Quat& a,const Quat& b)
{
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
Quat Turned(Vec axis,double angle);
Quat Spun(const Quat& q,Vec turn);                 // q after a small turn about a world axis, its length the angle
// From and to the angles of a Pose: nose up and right side down are positive.
Quat Attitude(double yaw,double pitch,double bank);
void Angles(const Quat& q,double& yaw,double& pitch,double& bank);
struct Mat {                                       // its columns are the axes of the body in the world
    Vec a{1.,0.,0.},b{0.,1.,0.},c{0.,0.,1.};
    Vec operator*(Vec v) const { return a*v.x+b*v.y+c*v.z; }
    Vec Back(Vec v) const { return {Dot(a,v),Dot(b,v),Dot(c,v)}; }
};
Mat Frame(const Quat& q);

struct Ring { double r,z; };
// One convex shape around the centre of mass: `off` moves a box or a ball, the rings of a lathe carry their own height.
struct Form {
    enum Type : uint8_t { Box, Ball, Lathe } type=Box;
    uint8_t rings=0;
    Vec half{.5,.5,.5},off;        // half sizes of a box; half.x is the radius of a ball
    Ring ring[4]{};                // from below, and it must be convex
    double Reach() const;
    double Volume() const;
    void Grow(double k);
};
Form BoxForm(Vec half,Vec off={});
Form BallForm(double r,Vec off={});
Form LatheForm(std::initializer_list<Ring> rings);

enum class Tag : uint8_t { None, Toy, Wreck, Piece, Scenery, Fixture, Him, Ride, Traffic, Parked, Train };

struct Body {
    Tag tag=Tag::None;
    uint8_t forms=1;
    bool awake=false, mover=false;   // a mover goes its own way: he, his ride, traffic. With a mass it feels the push back
    bool touched=false;              // moved by him, or by something he moved
    bool heavy=false;                // large: looked up in a list instead of by square
    bool afloat=false, grounded=false, wheels=false;
    int id=-1;
    Form form[2];
    double reach=.5,mass=.02,inv=50.,volume=1.;
    Vec inertia,invI;                // about its own axes
    Vec x,v,w;                       // the centre of mass
    Quat q;
    Mat R;
    double I[6]{};                   // the inverse inertia in the world: xx yy zz xy xz yz
    double friction=.5,bounce=.3,roll=0.;
    double sink=0.;                  // how much of it lies under water when it floats, 0: it goes to the bottom
    double drag=0.;                  // of the air: how much of its speed it loses, 1/m
    double sail=0.;                  // a flat thing that flutters
    double foot=-1.e9;               // hinged to the ground: below this height of its own nothing holds it up but the hinge
    double calm=0.,ghost=0.;         // seconds of rest; seconds that he walks through it
    int atop=-1; double lain=0.,slip=.45;     // a piece of debris: the car it lies on, for how long, and its own friction
    double bump=0.,bumped=0.;        // the hardest knock of this step, and the time until it may sound again
    int bumper=-1;                   // what gave it
    double pressed=0.;               // push that a mover feels, tonne metres a second this step
    // The land under it: a plane through five soundings, taken again once it has moved. `rough` is an edge or a cliff.
    double soilX=1.e9,soilY=1.e9,soilZ=0.,soil=0.,soilHigh=0.,slopeX=0.,slopeY=0.;
    bool rough=false;
    // Inside the solver.
    Vec dp,dr,pull,wring;
    int cell=-1,next=-1,back=-1,mark=0;             // cell -2: in `large`, -3: built, and never moves
    Vec Local(Vec p) const { return R.Back(p-x); }
    Vec At(Vec l) const { return x+R*l; }
    Vec Speed(Vec p) const { return v+Cross(w,p-x); }
    void Mass(double m);             // mass and inertia from the shapes
    void Place(Vec at,const Quat& turn);
    void Push(Vec p,Vec j);          // an impulse at a point
    Vec Ease(Vec l) const { return {I[0]*l.x+I[3]*l.y+I[4]*l.z,I[3]*l.x+I[1]*l.y+I[5]*l.z,I[4]*l.x+I[5]*l.y+I[2]*l.z}; }
    void Refresh();
};

// Holds a point of a body to a point of the world: the foot of a lamp post, the axle of a seesaw, the hook of a chain.
struct Link {
    int body=-1;
    Vec local,at;
    double rope=0.;                  // above zero: a chain of this length, else a pin
    double life=1.e9;
    Vec push;                        // the impulse it gave
    double pull=0.;
    Vec arm,axis; double gap=0.,mass=0.; Vec inv[3]; Vec drift;
};

class World
{
public:
    std::vector<Body> bodies;
    std::vector<Link> links;
    int Add(Tag tag,int id,const Form& form,double mass,Vec at,const Quat& turn={});
    void Join(int i,const Form& second,double mass);       // a second shape on the same body
    int Fix(const Form& form,Vec at,const Quat& turn,double friction,double bounce);     // something that stands, whatever pushes
    void Drop(int i);
    void Moved(int i);                                     // it was put somewhere by hand: find its square again
    void Wake(int i);                                      // and everything it leans on or carries
    void Sleep(int i);
    void WakeNear(Vec at,double far);
    void Step(const Game& g);                              // one Beat
    void Clear();
    // The highest thing under (x,y) that is not above z, and which body that is.
    double Top(double x,double y,double z,int* which=nullptr,double step=.35) const;
    bool Busy(double x,double y,double far) const;         // is there anything light within reach?
    template<class See> void Near(double x,double y,double far,See&& see) const {
        if(!head.empty()) {
            const int x0=Cell(x-far),x1=Cell(x+far),y0=Cell(y-far),y1=Cell(y+far);
            for(int j=y0;j<=y1;j++) for(int i=x0;i<=x1;i++) for(int k=head[Hash(i,j)];k>=0;) { const int n=bodies[size_t(k)].next; if(bodies[size_t(k)].cell==Key(i,j)) see(k); k=n; }
        }
        for(int k:large) see(k);
        if(fixtures>0) {
            const int x0=Wide(x-far),x1=Wide(x+far),y0=Wide(y-far),y1=Wide(y+far);
            for(int j=y0;j<=y1;j++) for(int i=x0;i<=x1;i++) for(const Stone& s:stones[size_t(Hash(i,j)&(Yards-1))])
                // It lies in more than one square: only the first of them counts.
                if(s.i==i && s.j==j && i==(x0>s.i0?x0:s.i0) && j==(y0>s.j0?y0:s.j0)) see(s.body);
        }
    }
    static double Soil(const Game& g,double x,double y,double z);       // land, ramps, stairs, pools and the railway, without the blocks
    // Numbers for the tests.
    double Energy() const;
    int Awake() const { return int(list.size()); }
    const std::vector<int>& Live() const { return list; }
    int touches=0;
    double deepest=0.;
    uint32_t steps=0;
private:
    struct Spot { Vec ra,rb,mine; double s0=0.,jn=0.,jt=0.,ju=0.,mn=0.,mt=0.,mu=0.,v0=0.,top=0.; };
    struct Touch {
        uint64_t key=0;
        int a=-1,b=-1,count=0;
        Vec n,t,u,spin;
        double grip=.5,grip2=.5,bounce=0.,roll=0.,mr=0.,ib=0.;      // ib: how easily the second one gives way
        Spot spot[4];
    };
    struct Stone { int body,i,j,i0,j0; };                  // a built thing in one of the squares it covers
    static constexpr int Yards=512;
    std::vector<std::vector<Stone>> stones;
    int fixtures=0;
    static int Wide(double v) { return int(std::floor(v/8.))+4096; }
    std::vector<int> head,large,free,list,root;
    std::vector<Touch> now,old;
    std::vector<int> table;
    std::vector<int> stack;
    int marks=0;
    static constexpr double Square=4.;
    static constexpr int Slots=4096;
    static int Cell(double v) { return int(std::floor(v/Square))+4096; }
    static int Key(int i,int j) { return (i&8191)|((j&8191)<<13); }
    static int Hash(int i,int j) { return int((uint32_t(i)*73856093u^uint32_t(j)*19349663u)&(Slots-1)); }
    void Settle(int i);
    void Link1(int i);
    void Unlink(int i);
    void Weather(const Game& g,Body& b);
    void Floors(const Game& g,int i);
    void Blocks(const Game& g,int i);
    void Pair(int i,int k);
    bool Meet(int i,int k,uint64_t key,const Form& fa,const Mat& Ra,Vec xa,const Form& fb,const Mat& Rb,Vec xb,double margin,bool block);
    void Keep(Touch& t,const Vec* at,const double* gap,int count);
    void Prepare();
    void Solve(bool push,double h);
    void Rest();
};
}
}
