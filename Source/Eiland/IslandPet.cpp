// His dog: what it thinks and where it goes. See IslandPet.h. No engine types.
#include "IslandTraffic.h"
#include "IslandPotloodLijn.h"
#include "IslandWagensPet.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace pets
{
constexpr double Turn=6.283185307179586;
constexpr double Wide=.24;                   // half its width, for walls
constexpr double Kerb=.46;                   // what it steps onto without a jump
constexpr double Swims=.50;                  // deeper than this it swims
constexpr double Most=11.;                   // as fast as it ever runs
constexpr double Rush=13.5;                   // and to catch up with him from far away
double Smooth(double p) { p=std::clamp(p,0.,1.); return p*p*(3.-2.*p); }
double Toward(double v,double to,double step) { return v<to?std::min(to,v+step):std::max(to,v-step); }

// Places in the rides: metres ahead of the middle, to the right and up, and how it is turned there. Measured from the models
// (the side windows and the decks). Whatever is not in here has a closed cabin: then it goes inside, and comes out with him.
using P=Pet::Perch;
const Pet::Place3 Places[]={
    {"Sport",P::Window,.11,.94,1.07,1.15},{"SportGT",P::Window,.07,.93,1.06,1.15},{"Buggy",P::Seat,-.22,.38,.62,.12},
    {"Rio",P::Window,-.04,.88,1.08,1.15},{"Taxi",P::Window,0.,.93,1.15,1.15},{"Suv",P::Window,.07,.92,1.48,1.15},{"PoliceSuv",P::Window,.14,1.03,1.43,1.15},
    {"Van",P::Window,1.17,.90,1.38,1.15},{"FireVan",P::Window,1.02,1.07,1.58,1.15},{"Bus",P::Window,2.50,1.31,1.40,1.15},
    {"Chopper",P::Window,.66,.94,1.43,1.15},{"Plane",P::Window,.25,.81,1.79,1.15},{"Balloon",P::Stand,-.15,.30,1.06,.8},
    {"Boat",P::Seat,-1.35,0.,.68,0.},{"Yacht",P::Seat,-4.5,.55,.91,2.5},{"Ferry",P::Seat,-9.,0.,4.97,0.},{"Sail",P::Seat,-5.25,.72,.82,2.5},
    {"AW139",P::Window,3.45,1.36,1.80,1.15},{"Ecureuil",P::Window,1.45,1.00,1.66,1.15},{"Cessna172",P::Window,.15,.84,1.72,1.15},
    {"Ambulance",P::Window,.85,1.18,1.72,1.15},{"Aventador",P::Window,.05,.96,1.06,1.15},{"Vliegauto",P::Window,.05,.96,1.06,1.15},{"Arrenslee",P::Seat,-3.25,.42,.95,0.},{"Brandweer",P::Window,2.85,1.36,2.35,1.15},
    {"Chiron",P::Window,0.,.98,1.11,1.15},{"GKlasse",P::Window,.10,1.06,1.62,1.15},{"Kever",P::Window,0.,.80,1.24,1.15},{"LaFerrari",P::Window,.05,.88,1.04,1.15},
    {"McLarenP1",P::Window,.05,.88,1.05,1.15},{"Mini",P::Window,0.,.88,1.24,1.15},{"MonsterTruck",P::Stand,-1.80,.10,1.95,.35},{"Politie",P::Window,-.10,.96,1.42,1.15},
    {"Porsche911",P::Window,-.10,.90,1.11,1.15},{"Rally",P::Window,-.10,.90,1.20,1.15},{"Raptor",P::Stand,-1.75,.10,.93,.35},{"Scania",P::Window,2.45,1.44,2.72,1.15},
    {"Schoolbus",P::Window,1.40,1.36,2.18,1.15},{"Kart",P::Seat,-.88,0.,.52,0.},{"Quad",P::Seat,-.58,0.,.84,0.},{"RedBullF1",P::Seat,-.05,.58,.62,.1},
    {"Waverunner",P::Seat,-.92,0.,.66,0.},{"Tractor",P::Seat,-1.22,.80,1.60,.7},{"SeaRay",P::Seat,-9.7,1.1,.43,2.5},{"Tecnomar",P::Seat,-4.6,0.,1.25,2.5},
    {"Vuilniswagen",P::Window,2.45,1.44,2.72,1.15},{"Hijskraan",P::Window,3.25,1.42,2.12,1.15},
    {"LadderTruck",P::Window,3.10,1.23,2.04,1.15},{"Borismaster",P::Window,.10,1.39,1.53,1.15},{"HotRod",P::Window,-.37,.93,1.14,1.15},{"Canadair",P::Window,6.07,1.40,3.49,1.15},
    {"Crossmotor",P::Seat,-.62,0.,.99,0.},{"IJscowagen",P::Window,-.72,.86,1.50,1.35},{"Watervliegtuig",P::Window,.15,.84,2.24,1.15},{"Duikboot",P::Seat,.26,.40,.03,0.},
    {"Dinojeep",P::Seat,-.18,.40,.81,0.},
    {"Graafmachine",P::Seat,-1.28,.08,2.56,0.},                                        // on the hood, and it turns along: Turned
};
// Where the head is when it sits: ahead of its middle and above what it sits on (IslandPaws).
constexpr double HeadOn=.37, HeadUp=.51;
// The place of its middle for a head at a window.
void Seated(const Pet::Place3& p,double& x,double& y,double& z,double& yaw)
{
    x=p.x; y=p.y; z=p.z; yaw=p.yaw;
    if(p.how!=Pet::Perch::Window) return;
    x-=HeadOn*std::cos(yaw); y-=HeadOn*std::sin(yaw); z-=HeadUp;
}
// The upper part of the excavator turns, and it sits on that.
void Turned(const Game& g,int ride,double& x,double& y,double& yaw)
{
    const Work::Arm& a=g.yards.arm;
    if(a.kind!=Work::Digger || a.ride!=ride) return;
    const double c=std::cos(a.yaw),s=std::sin(a.yaw),px=x;
    x=px*c-y*s; y=px*s+y*c; yaw+=a.yaw;
}
// From the space of a ride to the world and back. The ride may lean.
void Outward(const Pose& r,double ahead,double right,double up,double& x,double& y,double& z)
{
    const double cy=std::cos(r.yaw),sy=std::sin(r.yaw),cp=std::cos(r.pitch),sp=std::sin(r.pitch),cb=std::cos(r.bank),sb=std::sin(r.bank);
    const double u=up*cb-right*sb, w=right*cb+up*sb;               // right side down is a positive bank
    const double a=ahead*cp-u*sp, h=ahead*sp+u*cp;
    x=r.x+a*cy-w*sy; y=r.y+a*sy+w*cy; z=r.z+h;
}
void Inward(const Pose& r,double x,double y,double z,double& ahead,double& right,double& up)
{
    const double cy=std::cos(r.yaw),sy=std::sin(r.yaw),dx=x-r.x,dy=y-r.y;
    ahead=dx*cy+dy*sy; right=-dx*sy+dy*cy; up=z-r.z;
}
}
using namespace pets;
namespace pets { const double Cover[5][3]={{0.,0.,.75},{.45,0.,.5},{-.45,0.,.5},{0.,.45,.5},{0.,-.45,.1}}; }

const Pet::Place3* Pet::PlaceIn(const char* name)
{
    for(const Place3& p:Places) if(!std::strcmp(p.id,name)) return &p;
    return wagen::DogPlace(name);                              // the rides of round six say it themselves
}

std::string Pet::Pack() const { return std::to_string(breed)+","+std::to_string(collar)+","+(met?"1":"0"); }
void Pet::Unpack(const std::string& line)
{
    // A number that is cut off, missing or nonsense leaves what it already was.
    int value[3]={breed,collar,met?1:0};
    size_t from=0;
    for(int i=0;i<3 && from<=line.size();i++) {
        const size_t to=std::min(line.find(',',from),line.size());
        if(to>from && to-from<4 && std::all_of(line.begin()+long(from),line.begin()+long(to),[](char c) { return c>='0' && c<='9'; })) value[i]=std::stoi(line.substr(from,to-from));
        from=to+1;
    }
    if(value[0]>=0 && value[0]<Breeds) breed=value[0];
    if(value[1]>=0 && value[1]<Collars) collar=value[1];
    met=value[2]==1;
}

double Pet::Rand() { seed=seed*1664525u+1013904223u; return double(seed>>8&0xffffff)/16777216.; }
// The recording is of two barks, so they come in pairs.
void Pet::Speak(int times,double high) { barkLeft=std::max(barkLeft,(times+1)/2*2); bark=std::min(bark,0.); barkAt=high; }

Pose Pet::World(const Game& g) const
{
    Pose p; p.x=x; p.y=y; p.z=z; p.yaw=yaw; p.pitch=pitch; p.bank=bank; p.speed=speed; p.vz=vz;
    if(ride<0) return p;
    const Pose& r=g.fleet[size_t(ride)];
    Outward(r,x,y,z,p.x,p.y,p.z);
    p.yaw=Wrap(r.yaw+yaw); p.pitch=r.pitch; p.bank=r.bank;
    return p;
}

paws::Stance Pet::Shown() const
{
    paws::Stance s;
    s.x=x; s.y=y; s.z=z; s.yaw=yaw; s.pitch=pitch; s.bank=bank; s.speed=speed; s.vz=vz;
    s.flying=where==Where::Leaping || where==Where::Falling;
    s.rides=ride>=0 || where==Where::Beside;
    s.watching=looks; s.lookX=lookX; s.lookY=lookY; s.lookZ=lookZ;
    return s;
}

// ---------------------------------------------------------------- what the land looks like to a dog

double Pet::Level(const Game& g,double px,double py,double pz) const
{
    const double h=g.Stand(px,py,pz+Kerb);
    if(h<pz+2.) return h;
    const double land=Terrain(px,py);                              // under a bridge
    return land<pz+Kerb && h-land>3.?land:h;
}

double Pet::Sole(const Game& g,double px,double py,double pz) const { return Level(g,px,py,pz-Kerb); }

bool Pet::Deep(const Game& g,double px,double py,double pz,double* top) const
{
    const double floor=Level(g,px,py,pz);
    // The same edges as Game::Floor gives them.
    for(const Basin& b:g.basins) if(std::abs(px-b.x)<b.halfX && std::abs(py-b.y)<b.halfY && pz+Kerb>b.level-b.depth-.6 && pz<b.level+5. && floor<b.level+.1 && floor>b.level-b.depth-.3) {
        if(top) *top=b.level;
        return b.level-floor>Swims;
    }
    if(floor>-Swims) {
        // A box or a stone that floats does not carry it: it only counts what stands on the bottom.
        if(floor>1.5 || g.Floor(px,py,pz+Kerb)>-Swims || pz>g.Surf(px,py).z+.9) return false;
    }
    if(top) *top=g.Surf(px,py).z;
    return true;
}

bool Pet::Shut(const Game& g,double fromX,double fromY,double toX,double toY,double atZ) const
{
    Pose from; from.x=fromX; from.y=fromY; from.z=atZ;
    if(g.Hits(from,toX,toY,atZ,Wide,true,false)) return true;
    bool found=false;
    // Heavy loose things: it walks round them. Light ones it knocks over.
    g.bodies.Near(toX,toY,1.6,[&](int k) {
        const body::Body& b=g.bodies.bodies[size_t(k)];
        if(found || b.mover || b.mass<.03 || (b.tag!=body::Tag::Toy && b.tag!=body::Tag::Scenery && b.tag!=body::Tag::Wreck && b.tag!=body::Tag::Parked)) return;
        const double reach=std::min(b.reach,1.2)*.8+Wide, was=std::hypot(b.x.x-fromX,b.x.y-fromY), now=std::hypot(b.x.x-toX,b.x.y-toY);
        if(now<reach && now<was && b.x.z>atZ-.1 && b.x.z<atZ+1.4) found=true;
    });
    return found;
}

// Can it walk there in a straight line? Nothing to bump into, no drop, no high step and no water unless he is in it as well.
bool Pet::Free(const Game& g,double x0,double y0,double z0,double x1,double y1,double* end) const
{
    const int count=std::max(1,int(std::ceil(std::hypot(x1-x0,y1-y0)/.28)));
    double px=x0,py=y0,pz=z0;
    for(int i=1;i<=count;i++) {
        const double k=double(i)/count,nx=x0+(x1-x0)*k,ny=y0+(y1-y0)*k;
        double top=0.;
        double nz=Level(g,nx,ny,pz);
        if(Deep(g,nx,ny,pz,&top)) { if(!swims) return false; nz=top; }
        if(nz>pz+Kerb || nz<pz-.8 || Shut(g,px,py,nx,ny,nz)) return false;
        px=nx; py=ny; pz=nz;
    }
    if(end) *end=pz;
    return true;
}

// Somewhere to stand round a point, looking first in one direction and then to both sides of it.
bool Pet::Spot(const Game& g,double cx,double cy,double cz,double from,double to,double first,double& outX,double& outY,double& outZ,bool dry) const
{
    for(double d=from;d<=to+.01;d+=.6) for(int k=0;k<16;k++) {
        const double a=first+(k%2?-1.:1.)*((k+1)/2)*Turn/16.,px=cx+d*std::cos(a),py=cy+d*std::sin(a);
        const double h=Level(g,px,py,cz+.2);
        if(std::abs(h-cz)>1.1 || g.Obstructed(px,py,h+.05,Wide+.04,.8)) continue;
        if(dry && Deep(g,px,py,h)) continue;
        double s=0.,off=0.,rail=0.;
        if(RailNear(px,py,2.6,s,off,rail) && std::abs(rail-h)<3.) continue;
        outX=px; outY=py; outZ=h;
        return true;
    }
    return false;
}

// The camera cannot see a dog on this place: behind it, far away, or on the other side of a wall, a floor or a hill.
bool Pet::Hidden(const Game& g,double px,double py,double pz) const
{
    const Pose& eye=g.crash.eye;
    const double dx=px-eye.x,dy=py-eye.y,d=std::hypot(dx,dy);
    if(d>170.) return true;
    if(d>.8 && dx*std::cos(eye.yaw)+dy*std::sin(eye.yaw)<d*.40) return true;       // more than 66 degrees to the side
    // Its back, its nose, its tail and its feet: each of them must be covered.
    const double height=g.crash.watched?eye.z:eye.z+2.;
    for(const double* q:{Cover[0],Cover[1],Cover[2],Cover[3],Cover[4]}) {
        const double tx=px+q[0],ty=py+q[1],tz=pz+q[2],far=std::sqrt((tx-eye.x)*(tx-eye.x)+(ty-eye.y)*(ty-eye.y)+(tz-height)*(tz-height));
        bool covered=false;
        const int count=std::max(2,int(far/(far<60.?.3:.6)));
        int deepIn=0;
        for(int i=1;i<count && !covered;i++) {
            const double k=double(i)/count,sx=eye.x+(tx-eye.x)*k,sy=eye.y+(ty-eye.y)*k,sz=height+(tz-height)*k;
            const bool solid=g.Obstructed(sx,sy,sz,.0,.05) || (sz<Terrain(sx,sy)-.3 && !InTunnel(sx,sy,sz));
            deepIn=solid?deepIn+1:0;
            covered=deepIn>0;
        }
        if(!covered) return false;
    }
    return true;
}

// ---------------------------------------------------------------- the path he walked

void Pet::Lay(const Game& g)
{
    const Pose& he=g.fleet[Foot];
    const bool mounted=g.dinos.on==Dinos::Horns || g.dieren.OpLand();            // up on a dinosaur: the dog trots along beside it
    const bool walks=g.active==Foot && g.riding<0 && (!g.Hauled() || mounted) && !g.space.Busy() && !g.chute && !g.skydive && g.hoist<=0.;
    if(!walks || g.airborne) { flew=true; return; }
    const Crumb& last=crumbs[size_t((laid+Trail-1)%Trail)];
    double hx=he.x,hy=he.y,hz=he.z;
    if(g.dieren.Hoedt(hx,hy,hz)) { hz=g.Floor(hx,hy,hz+.6); if(g.Obstructed(hx,hy,hz+.05,Wide,.8)) { const auto& b=g.dieren.Onder(); hx=b.x; hy=b.y; hz=g.Floor(hx,hy,b.z+.6); } }
    const double gone=laid?std::hypot(hx-last.x,hy-last.y):9.,up=laid?hz-last.z:0.;
    const bool wetNow=g.Swimming() || (g.dieren.OpLand() && g.dieren.Onder().swims);
    if(laid && gone<.36 && std::abs(up)<.3) { if(gone<.1) flew=false; return; }
    Crumb& next=crumbs[size_t(laid%Trail)];
    next.x=hx; next.y=hy; next.z=wetNow?(g.dieren.Busy()?g.Water(hx,hy,hz):g.tide+g.crest):hz; next.wet=wetNow;
    if(mounted && !g.dieren.Busy()) { next.x-=3.1*std::sin(he.yaw); next.y+=3.1*std::cos(he.yaw); next.z=g.Floor(next.x,next.y,he.z-1.4); if(g.Obstructed(next.x,next.y,next.z+.05,Wide,.8)) { next.x=he.x; next.y=he.y; } }
    next.hop=flew && (std::abs(up)>Kerb || gone>1.1);
    flew=false;
    ++laid;
}

long Pet::Closest(const Game& g) const
{
    long found=-1; double least=4.2;
    for(long i=laid-1;i>=std::max(0L,laid-Trail+2);i--) {
        const Crumb& c=crumbs[size_t(i%Trail)];
        const double d=std::hypot(c.x-x,c.y-y)+1.6*std::abs(c.z-z);
        if(d<least-.05*double(laid-1-i>40) && (d<.5 || Free(g,x,y,z,c.x,c.y))) { least=d; found=i; if(d<.4) break; }
    }
    return found;
}

// ---------------------------------------------------------------- moving

void Pet::Leap(double toX,double toY,double toZ,double toYaw,double took,double high,Where then)
{
    arc={x,y,z,yaw,toX,toY,toZ,yaw+Wrap(toYaw-yaw),high,std::max(.15,took),0.,then};
    where=Where::Leaping; pitch=bank=0.;
    ++jumps; ++tally.leaps;
}

// In the air it cannot get out of the way: no jump across a road while something comes by there.
bool Pet::Crossed(const Game& g,double toX,double toY,double took) const
{
    if(!g.crash.roads) return false;
    for(const Driver& d:g.crash.roads->Cars()) {
        if(std::abs(d.p.speed)<.5 || std::abs(d.p.x-x)+std::abs(d.p.y-y)>60. || std::abs(d.p.z-z)>3.) continue;
        const double vx=d.p.speed*std::cos(d.p.yaw),vy=d.p.speed*std::sin(d.p.yaw),halfL=d.type==Body::Bus?5.6:2.9,halfW=d.type==Body::Bus?1.35:1.08;
        for(double t=0.;t<took+.45;t+=.1) {
            const double k=std::min(1.,t/took),px=x+(toX-x)*k-d.p.x-vx*t,py=y+(toY-y)*k-d.p.y-vy*t;
            if(std::abs(px*std::cos(d.p.yaw)+py*std::sin(d.p.yaw))<halfL+.5 && std::abs(-px*std::sin(d.p.yaw)+py*std::cos(d.p.yaw))<halfW+.45) return true;
        }
    }
    return false;
}

void Pet::Arrive(Game& g)
{
    where=arc.then; x=arc.x1; y=arc.y1; z=arc.z1; yaw=Wrap(arc.yaw1); pitch=bank=0.; vz=0.;
    at=-1; stuck=lost=0.; direct=false;
    if(where==Where::Walking && ride<0) if(const double land=Level(g,x,y,z);land>z+.1 && land<z+3.) z=land;     // against a cliff
    if(where==Where::Walking && g.Obstructed(x,y,z+.3,.02,.3)) if(const double up=Level(g,x,y,z+.5);up>z && up<z+1.) z=up;
    if(where==Where::Water) { ++splashes; speed=1.2; wet=1.; }
    else if(where==Where::Walking) speed=ride<0?std::min(speed,7.):0.;
    else speed=0.;
    if(where==Where::Away) inside=true;
}

// One step towards a place, as a dog goes: nose first, round the corners, not through anything. False when it cannot.
bool Pet::Walk(Game& g,double toX,double toY,double want,double dt,bool halts)
{
    const double dx=toX-x,dy=toY-y,d=std::hypot(dx,dy);
    double turn=d>.05?Wrap(std::atan2(dy,dx)-yaw):0.;
    if(heed>0.) want=0.;
    if(halts) want=std::min(want,std::sqrt(2.*7.*std::max(0.,d-.06)));
    if(d<.10 && halts) want=0.;
    const double rate=speed<1.?7.5:speed<4.?6.:4.6;
    if(want>.05 || speed>.4) yaw=Wrap(yaw+std::clamp(turn,-rate*dt,rate*dt));
    const double bend=std::max(0.,std::cos(turn));
    const double goal=want*(std::abs(turn)>1.3?.12:bend*bend);
    speed=Toward(speed,goal,(goal>speed?11.:19.)*dt);
    if(speed<.02) { speed=want<.05?0.:speed; if(want<.05) return true; }
    const double step=speed*dt;
    for(double off:{0.,.35,-.35,.8,-.8,1.3,-1.3}) {
        const double a=yaw+off; double nx=x+step*std::cos(a),ny=y+step*std::sin(a),nz=Level(g,nx,ny,z),top=0.;
        if(const double steep=std::abs(nz-z);steep>dt*13. && steep<.55) {             // a cliff: not faster than it could fall
            const double part=dt*13./steep,mx=x+(nx-x)*part,my=y+(ny-y)*part,mz=Level(g,mx,my,z);
            if(std::abs(mz-z)<steep) { nx=mx; ny=my; nz=mz; }
        }
        if(Deep(g,nx,ny,nz,&top)) {
            if(!swims) continue;
            const double ex=nx+1.3*std::cos(a),ey=ny+1.3*std::sin(a);
            if(z-top<7. && Deep(g,ex,ey,nz,&top) && !g.Obstructed(ex,ey,top,.2,.6)) { Leap(ex,ey,top,a,.42+.08*std::sqrt(std::max(0.,z-top)),.5,Where::Water); return true; }
            if(z-top>.5) continue;
        }
        if(nz>z+Kerb || Shut(g,x,y,nx,ny,nz)) continue;
        if(nz<z-.55) {                                             // off an edge: it jumps down
            if(nz<z-5.) continue;
            const double out=.9,ex=nx+out*std::cos(a),ey=ny+out*std::sin(a),ez=Level(g,ex,ey,nz+.2);
            if(std::abs(ez-nz)<.6 && !Shut(g,nx,ny,ex,ey,ez)) Leap(ex,ey,ez,a,.30+.10*std::sqrt(z-nz),.22,Where::Walking); else Leap(nx,ny,nz,a,.30+.10*std::sqrt(z-nz),.15,Where::Walking);
            return true;
        }
        x=nx; y=ny; z=nz;
        if(off!=0.) yaw=Wrap(yaw+std::clamp(off,-rate*dt,rate*dt));
        return true;
    }
    speed=std::max(0.,speed-30.*dt);
    return false;
}

void Pet::Quiet()
{
    if(doing==Doing::Dig || doing==Doing::Sniff || doing==Doing::Bow || doing==Doing::Watch || doing==Doing::Greet) doing=Doing::Nothing;
    still=0.;
}

// ---------------------------------------------------------------- with him on foot

void Pet::Follow(Game& g,const Control& c,double dt)
{
    const Pose& he=g.fleet[Foot];
    const double gone=std::hypot(he.x-x,he.y-y),pace=std::abs(he.speed);
    swims=g.Swimming();
    // The way he is going, without every little turn of it.
    if(pace>.6) heading=Wrap(heading+std::clamp(Wrap(he.yaw-heading),-dt*2.6,dt*2.6)); else heading=Wrap(heading+std::clamp(Wrap(he.yaw-heading),-dt*.8,dt*.8));
    walked=pace>.8?walked+dt:0.;
    still=pace<.35 && !g.airborne?still+dt:0.;
    if(pace>1.2 && gone>2.6) Quiet();

    // Where it wants to be: beside him and a little ahead, on the side where there is room. Standing still it stays where it is.
    double ahead=pace>.6?.75+.16*pace+.5*std::sin(clock*.43)+.35*std::sin(clock*.9):.75,out=pace>.6?1.15+.05*pace:1.15;
    double ch=std::cos(heading),sh=std::sin(heading);
    double tx=he.x+ahead*ch-side*out*sh,ty=he.y+ahead*sh+side*out*ch;
    bool waits=false;
    // He stands still: then it belongs where he can see it, beside him and a little further away from the lens, not between
    // the two of them and not behind the buttons in the corner.
    bool poor=false;
    if(still>.5 && g.crash.watched) {
        const Pose& eye=g.crash.eye;
        const double cv=std::cos(eye.yaw),sv=std::sin(eye.yaw),deep=(x-he.x)*cv+(y-he.y)*sv,far=(he.x-eye.x)*cv+(he.y-eye.y)*sv;
        if(far>1.5 && far<14.) {
            poor=deep<(posed?-.35:-.1) || (deep>.5 && std::abs((y-he.y)*cv-(x-he.x)*sv)<.3);       // or right behind him
            const double off=(y-he.y)*cv-(x-he.x)*sv;
            // No room there: after a while it is content with where it is.
            if(poor && (blocked+=dt)>3.5) poor=false;
            if(poor) {
                if(blocked<=dt) side=off>=0.?1.:-1.;
                ch=cv; sh=sv; ahead=.55; out=1.2;
                tx=he.x+ahead*ch-side*out*sh; ty=he.y+ahead*sh+side*out*ch;
            }
        }
    }
    if(still<=.5) blocked=0.;
    posed=still>.5 && !poor;
    if(pace<.6) {
        // Near enough, and not in front of his feet: it stays.
        const double rel=Wrap(std::atan2(y-he.y,x-he.x)-he.yaw);
        if(!poor && gone>.85 && gone<2.3 && std::abs(z-he.z)<.9 && !(std::abs(rel)<.35 && std::hypot(c.go,c.steer)>.3)) { waits=true; tx=x; ty=y; }
    }
    tick-=dt;
    const bool level=std::abs(he.z-z)<3.2;
    if(tick<=0.) {
        tick=.11;
        const double was=side;
        if(waits) direct=true;
        else {
            double end=0.;
            const auto good=[&](double px,double py) {
                // The place itself must be one that he could walk to as well, or it would stand behind a fence.
                return level && gone<(doing==Doing::Come?45.:16.) && Free(g,he.x,he.y,he.z,px,py,&end) && Free(g,x,y,z,px,py,&end) && std::abs(end-he.z)<1.4;
            };
            direct=good(tx,ty);
            // At a door or along a fence: the nearest other place that the lens can see.
            if(!direct && poor) {
                constexpr double Try[][2]={{.15,1.25},{.95,.85},{0.,.95},{-.05,1.6},{1.5,1.1}};
                for(const auto& q : Try) {
                    for(double s : {side,-side}) {
                        const double ux=he.x+q[0]*ch-s*q[1]*sh,uy=he.y+q[0]*sh+s*q[1]*ch;
                        if(direct || !good(ux,uy)) continue;
                        side=s; tx=ux; ty=uy; direct=true;
                    }
                }
            }
            if(!direct) {
                const double ux=he.x+ahead*ch+was*out*sh,uy=he.y+ahead*sh-was*out*ch;
                if(good(ux,uy)) { side=-was; tx=ux; ty=uy; direct=true; }
                else if(!poor && good(he.x-1.1*ch,he.y-1.1*sh)) { tx=he.x-1.1*ch; ty=he.y-1.1*sh; direct=true; best=1.; }
                else best=0.;
            } else best=0.;
        }
        if(direct) { goX=tx; goY=ty; at=-1; }
    } else if(direct && best<.5 && !waits) { goX=tx; goY=ty; }
    if(direct) {
        lost=0.;
        const double d=std::hypot(goX-x,goY-y);
        double want=waits?0.:pace*.92+2.2*d;
        if(pace<.6) want=std::min(want,gone>4.?6.:2.2);
        if(doing==Doing::Come) want=Most;
        want=std::min(want,Most);
        if(pace>.6 && d<.35) want=pace;
        // In step with him it does not brake for a place that moves along.
        const double leadX=pace>.6 && !best?goX+he.speed*.28*std::cos(he.yaw):goX,leadY=pace>.6 && !best?goY+he.speed*.28*std::sin(he.yaw):goY;
        if(waits) {
            speed=Toward(speed,0.,14.*dt);
            if(speed>.02) Walk(g,x+std::cos(yaw),y+std::sin(yaw),speed,dt);
        } else if(!Walk(g,leadX,leadY,want,dt)) stuck+=dt; else stuck=std::max(0.,stuck-dt*2.);
        if(stuck>.5) { direct=false; tick=.6; stuck=0.; }
        return;
    }
    // Round the corner, up the stairs, through the door: exactly where he went.
    if(at<0 || at<laid-Trail+2) at=Closest(g);
    if(at<0) {
        lost+=dt;
        // No trail, but there he is: straight at him, as long as that brings it closer.
        if(std::hypot(he.x-beeX,he.y-beeY)>4. || beeAge>6.) { beeX=he.x; beeY=he.y; beeNear=1.e9; beeIdle=0.; beeAge=0.; }
        if(beeIdle>=1.4) beeAge+=dt;
        // He flies through the air: it runs along underneath, as long as that is the same ground.
        if(gone>1.6 && gone<90. && beeIdle<1.4 && (!g.airborne || std::abs(Level(g,he.x,he.y,z+.6)-z)<3.)) {
            if(gone<beeNear-.25) { beeNear=gone; beeIdle=0.; lost=0.; } else beeIdle+=dt;
            if(const double k=1.6/std::max(1.6,gone);Crossed(g,x+(he.x-x)*k,y+(he.y-y)*k,.5)) { speed=Toward(speed,0.,19.*dt); return; }      // first the car, then the dog
            if(Walk(g,he.x,he.y,std::min(gone>16.?Rush:Most,1.5+1.2*gone),dt)) return;
            beeIdle+=dt;
            return;
        }
        speed=Toward(speed,0.,12.*dt);
        if(speed>.05) { Walk(g,x+std::cos(yaw),y+std::sin(yaw),speed,dt); return; }
        // No way on for four paws: one big jump, to him or to where he walked.
        if(lost>.5 && Jump(g)) lost=0.;
        return;
    }
    long next=std::min(at+1,laid-1);
    const auto crumb=[&](long i) -> const Crumb& { return crumbs[size_t(i%Trail)]; };
    // As far along it as it can see.
    legClock-=dt;
    if(legClock<=0.) {
        legClock=.09; aimX=-1.e9;
        long seen=at;
        for(long i=next;i<laid && i<at+7;i++) { double end=0.; if(!Free(g,x,y,z,crumb(i).x,crumb(i).y,&end) || std::abs(end-crumb(i).z)>.8) break; seen=i; }
        offX=double(seen);
    }
    const long reach=std::max(at,std::min(laid-1,long(offX)));
    if(at!=passed) { passed=at; held=0.; } else if(gone>2.6 && heed<=0.) held+=dt;
    if(reach<=at && crumb(next).hop && std::hypot(crumb(at).x-x,crumb(at).y-y)<.7) {
        // He jumped here, or pulled himself up. So does the dog.
        const Crumb& to=crumb(next);
        const double d=std::hypot(to.x-x,to.y-y);
        if(Crossed(g,to.x,to.y,std::clamp(.32+.055*d+.06*std::abs(to.z-z),.35,.95))) { speed=Toward(speed,0.,19.*dt); return; }
        Leap(to.x,to.y,to.z,std::atan2(to.y-y,to.x-x),std::clamp(.32+.055*d+.06*std::abs(to.z-z),.35,.95),std::max(.35,to.z-z+.45>.9?.5:.35),to.wet?Where::Water:Where::Walking);
        return;
    }
    const Crumb& to=crumb(std::max(reach,crumb(next).hop?at:std::max(reach,at)));
    const double d=std::hypot(to.x-x,to.y-y),left=double(laid-1-reach)*.36+d;
    if(d<.45 && reach>at) at=reach;
    else if(d<.3 && at<laid-1 && !crumb(next).hop) { at=next; legClock=0.; }
    double want=std::min(gone>16.?Rush:Most,pace*.9+1.7*std::max(0.,left-.9));
    if(left<1. && gone<1.6) want=0.;
    if(!Walk(g,to.x,to.y,std::max(want,want>0.?.7:0.),dt,reach>=laid-1) || (want>1. && speed<.2 && heed<=0.)) stuck+=dt; else stuck=std::max(0.,stuck-dt*2.);
    if(stuck>.8 || held>1.3) {
        held=0.;
        // It does not fit there: over it in one jump, if he went that way.
        stuck=0.;
        const Crumb& over=crumb(std::min(laid-1,std::max(reach,next)+2));
        if(std::hypot(over.x-x,over.y-y)<4. && std::abs(over.z-z)<2.6 && !over.wet && !Crossed(g,over.x,over.y,.5)) Leap(over.x,over.y,over.z,std::atan2(over.y-y,over.x-x),.5,.55,Where::Walking);
        else if(!Jump(g)) { at=-1; lost+=1.; }
    } else lost=gone>26.?lost+dt:0.;
}

bool Pet::Jump(Game& g)
{
    const Pose& he=g.fleet[Foot];
    double tx=0.,ty=0.,tz=0.,least=9.5; bool wetThere=false;
    double top=0.;
    if(g.Swimming() && std::hypot(he.x-x,he.y-y)<26. && Deep(g,he.x,he.y,he.z,&top) && z-top<32. && z>top-1.) {
        // After him into the deep, from the quay or the bridge.
        const double a=std::atan2(y-he.y,x-he.x),d=std::hypot(he.x-x,he.y-y);
        Leap(he.x+1.6*std::cos(a),he.y+1.6*std::sin(a),top,a+Turn*.5,std::clamp(.45+.03*d+.045*(z-top),.5,1.7),1.1,Where::Water);
        return true;
    }
    if(std::hypot(he.x-x,he.y-y)<8. && std::abs(he.z-z)<5. && !g.airborne && !g.Swimming() && Spot(g,he.x,he.y,he.z,1.,2.2,std::atan2(y-he.y,x-he.x),tx,ty,tz,true)) least=0.;
    else for(long i=laid-1;i>=std::max(0L,laid-Trail+2);i--) {
        const Crumb& c=crumbs[size_t(i%Trail)];
        const double d=std::hypot(c.x-x,c.y-y)+.8*std::abs(c.z-z);
        if(d>=least || d<.8 || std::abs(c.z-z)>6.) continue;
        least=d; tx=c.x; ty=c.y; tz=c.z; wetThere=c.wet;
    }
    if(least>9.) return false;
    const double d=std::hypot(tx-x,ty-y);
    if(Crossed(g,tx,ty,std::clamp(.38+.05*d+.05*std::abs(tz-z),.4,1.))) return false;
    Leap(tx,ty,tz,std::atan2(ty-y,tx-x),std::clamp(.38+.05*d+.05*std::abs(tz-z),.4,1.),std::clamp(.5+.08*d,.5,1.3),wetThere?Where::Water:Where::Walking);
    return true;
}

// In the water with him, or after him.
void Pet::Paddle(Game& g,double dt)
{
    const Pose& he=g.Player();
    double top=0.;
    if(!Deep(g,x,y,z,&top)) {
        // Firm ground under its paws again.
        const double floor=Level(g,x,y,z);
        if(floor>z+.8) {
            // Pushed against a quay: back into the water, where there is some.
            for(int i=0;i<24;i++) {
                const double a=Turn*i/8.,r=.25*(1+i/8),px=x+r*std::cos(a),py=y+r*std::sin(a);
                if(Deep(g,px,py,z,&top)) { x=px; y=py; z=top; return; }
            }
        }
        where=Where::Walking; z=floor; wait=1.1; at=-1; wet=1.;
        return;
    }
    const bool foot=g.active==Foot;
    swims=true;
    const double ch=std::cos(he.yaw),sh=std::sin(he.yaw);
    double tx=he.x,ty=he.y;
    if(foot && g.Swimming()) { tx=he.x+.7*ch-side*1.25*sh; ty=he.y+.7*sh+side*1.25*ch; }
    const double dx=tx-x,dy=ty-y,d=std::hypot(dx,dy),gone=std::hypot(he.x-x,he.y-y);
    const double want=d<.35?0.:std::min({6.4,.9+1.5*d,gone>6.?6.4:std::max(1.,std::abs(he.speed)+1.4*d)});
    if(d>.35) yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(dy,dx)-yaw),-dt*3.4,dt*3.4));
    else yaw=Wrap(yaw+std::clamp(Wrap(he.yaw-yaw),-dt*1.2,dt*1.2));
    speed=Toward(speed,want*std::max(.15,std::cos(Wrap(std::atan2(dy,dx)-yaw))),dt*5.);
    bool moved=false;
    for(double off:{0.,.5,-.5,1.1,-1.1}) {
        const double a=yaw+off,nx=x+speed*dt*std::cos(a),ny=y+speed*dt*std::sin(a);
        if(g.Obstructed(nx,ny,top-.2,Wide,.6) && !g.Obstructed(x,y,top-.2,Wide,.6)) continue;
        if(!Deep(g,nx,ny,z) && Level(g,nx,ny,z)>top+.5) continue;          // the wall of a quay
        x=nx; y=ny; moved=true; break;
    }
    double level=top;
    Deep(g,x,y,z,&level);
    z=Toward(z,level,dt*3.);
    if(!moved || speed<.15) stuck+=moved && d<.5?0.:dt; else stuck=0.;
    // He is out of the water and it is against the edge: out it jumps, to him.
    if(foot && !g.Swimming() && !g.airborne && gone<7.5 && (!moved || gone<3.6 || stuck>.3)) {
        double sx,sy,sz;
        if(Spot(g,he.x,he.y,he.z,.9,2.6,std::atan2(y-he.y,x-he.x),sx,sy,sz,true) && sz-z<4.6) {
            Leap(sx,sy,sz,std::atan2(sy-y,sx-x),std::clamp(.4+.05*std::hypot(sx-x,sy-y)+.07*std::abs(sz-z),.4,.9),.5,Where::Walking);
            wait=.9; wet=1.;
            return;
        }
    }
    lost=gone>22. || stuck>2.5 || std::abs(he.z-z)>(g.Swimming()?60.:8.)?lost+dt:0.;
    if(stuck>1.2 && foot && lost<1. && !g.Swimming() && Jump(g)) { wet=1.; stuck=0.; }
}

// ---------------------------------------------------------------- what it does with its time

void Pet::Idle(Game& g,double dt)
{
    const Pose& he=g.fleet[Foot];
    const double gone=std::hypot(he.x-x,he.y-y);
    const bool near=gone<3.4 && std::abs(he.z-z)<1.2;
    idle-=dt;
    switch(doing) {
    case Doing::Stroke: {
        stroking-=dt;
        if(strokedBy>=0) {
            // It sits down for a friend of his: he himself has his hands free.
            speed=Toward(speed,0.,14.*dt); yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(byY-y,byX-x)-yaw),-dt*3.,dt*3.)); Look(byX,byY,byZ+.75);
            mood.sit=1.; mood.stroke=std::min(1.,stroking*3.); mood.wag=1.; mood.happy=.6; hurry+=dt; if(hurry>.42) { hurry=0.; ++hearts; }
            if(stroking<=0.) { doing=Doing::Nothing; strokedBy=-1; idle=2.5; Speak(1,1.15); happy=2.; }
            return;
        }
        speed=Toward(speed,0.,14.*dt);
        const double to=std::atan2(he.y-y,he.x-x);
        yaw=Wrap(yaw+std::clamp(Wrap(to-yaw),-dt*3.,dt*3.));
        Look(he.x,he.y,he.z+.75);
        // He turns round to it, if it sits beside him.
        if(Pose& him=g.fleet[Foot];std::abs(him.speed)<.3) him.yaw=Wrap(him.yaw+std::clamp(Wrap(std::atan2(y-him.y,x-him.x)-him.yaw),-dt*5.,dt*5.));
        mood.sit=1.; mood.stroke=std::min(1.,stroking*3.); mood.wag=1.; mood.happy=.6;
        g.framing.range=-1.3; g.framing.pitch=.05; g.framing.x=(he.x+x)*.5; g.framing.y=(he.y+y)*.5; g.framing.z=he.z+.5; g.framing.share=.6;
        // Within reach of his hand.
        if(const double d=std::hypot(he.x-x,he.y-y);d>.90) { const double s=std::min(d-.90,dt*.8),nx=x+s*(he.x-x)/d,ny=y+s*(he.y-y)/d,nz=Level(g,nx,ny,z); if(std::abs(nz-z)<.25 && !Shut(g,x,y,nx,ny,nz)) { x=nx; y=ny; z=nz; } }
        hurry+=dt; if(hurry>.42) { hurry=0.; ++hearts; }
        if(stroking<=0.) { doing=Doing::Nothing; idle=2.5; Speak(1,1.15); happy=2.; }
        return;
    }
    case Doing::Greet:
        mood.happy=mood.wag=1.; mood.pant=.6; Look(he.x,he.y,he.z+1.2);
        if(idle<0.) doing=Doing::Nothing;
        break;
    case Doing::Dig:
        speed=Toward(speed,0.,14.*dt);
        mood.dig=1.; mood.wag=.8;
        hurry+=dt; if(hurry>.37) { hurry=0.; ++scrapes; }
        if(idle<0.) {
            nextDig=70.+70.*Rand(); happy=2.4;
            // The second time it is its ball: that it brings to him, and whoever runs into it has found the game.
            if(finds%2==0 && Unearth(g)) { Speak(1,1.3); break; }
            doing=Doing::Watch; seeX=0.; idle=2.6; Speak(1,1.2);
            ++coins; ++g.rings; g.sound=Cue::Ring;
        }
        break;
    case Doing::Sniff:
        mood.sniff=1.;
        if(!Walk(g,aimX,aimY,.75,dt) || std::hypot(aimX-x,aimY-y)<.2 || idle<0.) { doing=Doing::Nothing; idle=2.+3.*Rand(); }
        return;
    case Doing::Bow:
        speed=Toward(speed,0.,14.*dt);
        mood.bow=1.; mood.wag=1.; mood.happy=1.; Look(he.x,he.y,he.z+1.2);
        if(idle<0.) { doing=Doing::Nothing; idle=4.+4.*Rand(); }
        break;
    case Doing::Shake:
        speed=Toward(speed,0.,14.*dt);
        mood.shake=1.;
        if(idle<0.) { doing=Doing::Nothing; wet=0.; idle=2.; }
        break;
    case Doing::Watch:
        speed=Toward(speed,0.,14.*dt);
        mood.alert=1.; mood.wag=.5; if(seeX!=0.) { Look(seeX,seeY,seeZ); const double to=std::atan2(seeY-y,seeX-x); yaw=Wrap(yaw+std::clamp(Wrap(to-yaw),-dt*4.,dt*4.)); }
        if(idle<0.) doing=Doing::Nothing;
        break;
    default: break;
    }
    if(doing!=Doing::Nothing || !Follows()) return;
    // Out of the water and standing again: it shakes itself dry.
    if(wet>.5 && where==Where::Walking && wait<=0. && speed<1.6) { doing=Doing::Shake; idle=1.05; ++shakes; return; }
    if(still<.5 || !near || where!=Where::Walking) return;
    Look(he.x,he.y,he.z+1.15);
    const double to=std::atan2(he.y-y,he.x-x);
    // Standing still: it turns to him, sits down and looks at him. Later it lies down, and in the end it sleeps.
    if(speed<.1 && std::abs(Wrap(to-yaw))>.5) yaw=Wrap(yaw+std::clamp(Wrap(to-yaw),-dt*3.2,dt*3.2));
    mood.wag=std::max(mood.wag,still<4.?.7:.25);
    if(still>1.3) mood.sit=1.;
    bored+=dt;
    if(g.slaap.On()) { mood.lie=1.; if(g.slaap.at>4.) { mood.sleep=1.; mood.wag=0.; looks=false; return; } }      // he sleeps: so does the dog
    if(still>26.) mood.lie=1.;
    if(still>60.) { mood.sleep=1.; mood.wag=0.; looks=false; return; }
    if(idle<0. && still>2.6 && still<26.) {
        const double k=Rand();
        const Pose here=World(g);
        const double land=Terrain(here.x,here.y);
        const bool grass=std::abs(land-z)<.12 && !(g.paved && g.paved(x,y,z)) && land>.8 && Snowfield(x,y,z)<.5;
        if(grass && nextDig<=0.) { doing=Doing::Dig; idle=2.3; hurry=0.; ++finds; return; }
        if(k<.45) {
            double sx,sy,sz;
            if(Spot(g,he.x,he.y,he.z,1.5,2.9,he.yaw+(Rand()-.5)*3.2,sx,sy,sz,true) && Free(g,x,y,z,sx,sy)) { aimX=sx; aimY=sy; doing=Doing::Sniff; idle=3.5; return; }
        }
        if(k<.75) { doing=Doing::Bow; idle=1.5; if(Rand()<.5) Speak(1,1.2); return; }
        idle=4.+6.*Rand();
    }
}

// Its ball, out of the ground: the one that lies somewhere at home, where nobody looks now.
bool Pet::Unearth(Game& g)
{
    for(int i=0;i<int(g.props.size());i++) {
        Prop& p=g.props[size_t(i)];
        if(p.kind!=Toy::Ball || p.body<0 || p.held || g.mates.Holds(i) || ToyMiddle(p.kind)*p.size>.17) continue;
        if(std::hypot(p.x-x,p.y-y)<45. || std::hypot(p.hx-x,p.hy-y)<45. || !g.crash.Unseen(p.x,p.y,90.)) return false;
        const double r=ToyMiddle(p.kind)*p.size;
        body::Body& b=g.bodies.bodies[size_t(p.body)];
        p.x=x+.55*std::cos(yaw); p.y=y+.55*std::sin(yaw); p.z=z; p.vx=p.vy=p.vz=0.; p.moved=p.awake=true; p.rest=0.;
        b.v=b.w={}; b.ghost=.35; b.touched=true;
        b.Place(body::Vec{p.x,p.y,p.z+r},b.q);
        g.bodies.Moved(p.body); g.bodies.Wake(p.body);
        ball=carry=i; doing=Doing::Bring; again=0.; stuck=0.; ++unearthed;
        return true;
    }
    return false;
}

// A ball that he kicks: it fetches it and lays it down in front of him.
void Pet::Play(Game& g,double dt)
{
    const Pose& he=g.fleet[Foot];
    if(doing!=Doing::Fetch && doing!=Doing::Bring) {
        look-=dt;
        if(look>0. || !Follows() || doing==Doing::Stroke || doing==Doing::Show || g.Swimming()) return;
        look=.2;
        for(int i=0;i<int(g.props.size());i++) {
            const Prop& p=g.props[size_t(i)];
            if((p.kind!=Toy::Ball && p.kind!=Toy::Football) || !p.awake || p.body<0 || g.mates.Holds(i)) continue;
            const double r=ToyMiddle(p.kind)*p.size;
            if(r>.30 || std::hypot(p.vx,p.vy)<2.2) continue;
            const double fromHim=std::hypot(p.x-he.x,p.y-he.y);
            if(fromHim<2.2 || fromHim>22. || std::abs(p.z-z)>2.5 || !g.bodies.bodies[size_t(p.body)].touched) continue;
            ball=i; doing=Doing::Fetch; again=0.; Speak(1,1.25); still=0.;
            break;
        }
        return;
    }
    if(ball<0 || ball>=int(g.props.size())) { doing=Doing::Nothing; carry=-1; return; }
    Prop& p=g.props[size_t(ball)];
    body::Body& b=g.bodies.bodies[size_t(p.body)];
    const double r=ToyMiddle(p.kind)*p.size;
    again+=dt;
    if(doing==Doing::Fetch) {
        const double d=std::hypot(p.x-x,p.y-y);
        Look(p.x,p.y,p.z+r); mood.wag=1.; mood.alert=.5;
        const double lead=std::min(.5,d*.07);
        double want=d>1.?Most:std::max(1.6,std::hypot(p.vx,p.vy)+2.4*d);
        if(again>9. || d>34. || std::hypot(he.x-x,he.y-y)>38. || !Walk(g,p.x+p.vx*lead,p.y+p.vy*lead,want,dt)) { stuck+=again>9.?9.:dt; if(stuck>.7) { doing=Doing::Nothing; ball=-1; stuck=0.; } return; }
        stuck=0.;
        if(where!=Where::Walking) return;
        if(d<.50+r && std::abs(p.z-z)<.7) { doing=Doing::Bring; carry=ball; again=0.; Speak(0,1.); }
        return;
    }
    // Back to him with it, and down in front of his feet.
    const double dx=he.x-x,dy=he.y-y,d=std::hypot(dx,dy);
    // A little to the right of where he looks: straight in front of him he would see only his own back.
    const double to=std::abs(Wrap(viewYaw-he.yaw))<1.3?viewYaw+.62:he.yaw+.5,front=1.45,tx=he.x+front*std::cos(to),ty=he.y+front*std::sin(to);
    Look(he.x,he.y,he.z+1.1); mood.wag=1.; mood.happy=.5; mood.carry=r<.17?1.:0.;
    bool there=std::hypot(tx-x,ty-y)<.4 || (best==2. && d<1.75) || d<1.05;
    if(!there) {
        double wx=tx,wy=ty;
        tick-=dt; if(tick<0.) { tick=.12; best=Free(g,x,y,z,tx,ty)?1.:Free(g,x,y,z,he.x,he.y)?2.:0.; }
        if(best==2.) { wx=he.x; wy=he.y; }
        if(best<.5 || !Walk(g,wx,wy,std::min(8.5,1.+2.*std::max(0.,std::hypot(wx-x,wy-y)-.2)),dt)) stuck+=dt; else stuck=0.;
        if(stuck>1.2 || again>14.) there=true;
    } else { speed=Toward(speed,0.,15.*dt); yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(dy,dx)-yaw),-dt*5.,dt*5.)); }
    // The ball goes along: between its teeth, or rolling in front of its nose.
    const double c=std::cos(yaw),s=std::sin(yaw);
    body::Vec hold{x+.60*c,y+.60*s,z+.60};
    if(r<.17) { if(mouthAge<.2) hold={x+(mouthX+.02)*c-mouthY*s,y+(mouthX+.02)*s+mouthY*c,z+mouthZ}; }
    else hold={x+(.52+r)*c,y+(.52+r)*s,Level(g,x+(.52+r)*c,y+(.52+r)*s,z)+r};
    body::Quat q=b.q;
    if(r>=.17) q=body::Spun(b.q,body::Vec{-s,c,0.}*(speed*dt/r));
    b.Place(hold,q); b.v={speed*c,speed*s,0.}; b.w={}; b.ghost=.35; b.calm=0.; b.touched=true;
    g.bodies.Moved(p.body); g.bodies.Wake(p.body);
    p.x=hold.x; p.y=hold.y; p.z=hold.z-r; p.moved=true; p.rest=0.;
    if(there && (speed<.3 || stuck>1.)) {
        b.v={c*.9,s*.9,0.}; b.ghost=0.; b.touched=false;
        carry=-1; ball=-1; stuck=0.; doing=Doing::Bow; idle=1.6; ++brought; Speak(1,1.3); look=1.2; best=0.; tick=0.;
    }
}

// What a dog has an opinion about: cows, horses, and trains that go by.
bool Pet::Something(const Game& g,double fromX,double fromY,double within,double& px,double& py,double& pz) const
{
    if(const int i=g.herds.Close(fromX,fromY,within,1u<<int(Herds::Kind::Cow)|1u<<int(Herds::Kind::Horse));i>=0) { const auto& b=g.herds.all[size_t(i)]; px=b.x; py=b.y; pz=b.z+1.; return true; }
    for(const Train& t:g.rail.trains) if(t.speed>3.) {
        const RailPoint r=RailAt(t.s);
        if(std::hypot(r.x-fromX,r.y-fromY)<within*1.6) { px=r.x; py=r.y; pz=r.z+1.5; return true; }
    }
    return false;
}

void Pet::Notice(Game& g,double dt)
{
    nextBark-=dt; nextChase-=dt;
    if(nextBark>0. || where!=Where::Walking) return;
    nextBark=.5;
    const Pose& he=g.fleet[Foot];
    if(std::hypot(he.x-x,he.y-y)>7. || std::abs(he.speed)>3.) return;
    // Hens, ducks and sheep it would like to play with; it never catches one.
    if(nextChase<0.) if(const int i=g.herds.Close(x,y,14.,1u<<int(Herds::Kind::Hen)|1u<<int(Herds::Kind::Duck)|1u<<int(Herds::Kind::Sheep));i>=0) {
        const auto& b=g.herds.all[size_t(i)];
        if(std::abs(b.z-z)<1.2 && !Deep(g,b.x,b.y,z) && Free(g,x,y,z,b.x,b.y)) { doing=Doing::Chase; prey=i; birds=false; again=0.; nextChase=38.+25.*Rand(); Speak(1,1.25); return; }
    }
    // The gulls on the beach: it runs at them, they all go up, and it stands and looks after them.
    if(nextChase<0.) if(const int i=g.gulls.Close(x,y,z,16.);i>=0) {
        const auto& b=g.gulls.all[size_t(i)];
        if(Free(g,x,y,z,b.x,b.y)) { doing=Doing::Chase; prey=i; birds=true; again=0.; nextChase=38.+25.*Rand(); Speak(1,1.25); return; }
    }
    double bx,by,bz;
    if(Something(g,x,y,15.,bx,by,bz)) {
        doing=Doing::Watch; idle=1.9; nextBark=24.+14.*Rand(); seeX=bx; seeY=by; seeZ=bz; Speak(2,.95+.15*Rand());
    }
}

// After the hens: hard enough to make them run, never hard enough to get there.
void Pet::Chase(Game& g,double dt)
{
    again+=dt;
    if(birds) {
        const auto& b=g.gulls.all[size_t(prey)];
        const bool up=b.mode!=Gulls::Mode::Stand;
        mood.alert=1.; mood.wag=.8; mood.happy=.6; Look(b.x,b.y,b.z);
        if(up) { again=std::max(again,2.2); speed=Toward(speed,0.,dt*9.); if(again<2.4) Speak(2,1.2); }
        else if(!Walk(g,b.x,b.y,5.5,dt)) again+=dt*6.;
        if(again>4.4) { doing=Doing::Greet; idle=1.2; prey=-1; birds=false; happy=2.; }
        return;
    }
    if(prey<0 || prey>=int(g.herds.all.size()) || again>4.2) { doing=Doing::Greet; idle=1.2; prey=-1; Speak(1,1.3); happy=2.; return; }
    const auto& b=g.herds.all[size_t(prey)];
    const double d=std::hypot(b.x-x,b.y-y);
    mood.alert=1.; mood.wag=.8; mood.happy=.6; Look(b.x,b.y,b.z+.3);
    const double want=d>3.?std::min(6.5,1.5+1.1*(d-2.)):std::min(b.speed*.9,2.5);
    if(Deep(g,b.x,b.y,z) || !Walk(g,b.x,b.y,want,dt)) again+=dt*6.;
}

// A star that he has not found yet: it runs ahead, stands still, looks round, and goes on when he comes.
void Pet::Show(Game& g,double dt)
{
    const Pose& he=g.fleet[Foot];
    if(doing!=Doing::Show) {
        nextShow-=dt;
        if(nextShow>0. || !Follows() || where!=Where::Walking || doing!=Doing::Nothing || g.call.stage>0 || std::hypot(he.x-x,he.y-y)>4. || g.Swimming()) return;
        nextShow=8.; star=-1;
        double least=95.;
        for(int i=0;i<int(g.pickups.size());i++) {
            const Pickup& p=g.pickups[size_t(i)];
            if(p.kind!=Item::Star || p.taken || std::abs(p.z-he.z)>5.) continue;
            const double d=std::hypot(p.x-he.x,p.y-he.y);
            if(d>9. && d<least) { least=d; star=i; }
        }
        if(star<0) return;
        doing=Doing::Show; again=0.; wait=0.; goX=x; goY=y; offered=false; Speak(2,1.2); bored=least;
    }
    const Pickup& p=g.pickups[size_t(star)];
    const double his=std::hypot(he.x-x,he.y-y),left=std::hypot(p.x-x,p.y-y);
    again+=dt; mood.wag=.9; mood.alert=.7;
    if(p.taken) { doing=Doing::Greet; idle=2.2; nextShow=70.; Speak(2,1.35); star=-1; happy=2.5; return; }
    const double here=std::hypot(p.x-he.x,p.y-he.y);
    if(here<bored-4.) { bored=here; again=0.; }                    // he is coming along
    if(again>20. || his>19. || g.Swimming()) { doing=Doing::Nothing; nextShow=90.; star=-1; return; }
    if(std::hypot(goX-x,goY-y)>.4) {
        if(!Walk(g,goX,goY,std::min(6.5,1.5+2.*std::hypot(goX-x,goY-y)),dt)) { goX=x; goY=y; }
        return;
    }
    speed=Toward(speed,0.,14.*dt);
    // Looking round at him: are you coming?
    Look(he.x,he.y,he.z+1.1);
    if(left<2.2) { mood.sit=0.; mood.happy=1.; nextBark-=dt; if(nextBark<0.) { nextBark=3.; Speak(1,1.3); } return; }
    if(his>4.6) { nextBark-=dt; if(nextBark<0.) { nextBark=4.5; Speak(1,1.2); } return; }
    wait+=dt; if(wait<.35) return;
    wait=0.;
    const double to=std::atan2(p.y-y,p.x-x),leg=std::min(9.,left-.9);
    swims=false;
    for(double off:{0.,.35,-.35,.7,-.7,1.1,-1.1}) for(double part:{1.,.55}) {
        const double nx=x+leg*part*std::cos(to+off),ny=y+leg*part*std::sin(to+off);
        if(!Free(g,x,y,z,nx,ny)) continue;
        goX=nx; goY=ny; return;
    }
    doing=Doing::Nothing; nextShow=60.; star=-1;                   // no way for a dog: it does not matter
}

// Light things in its way fall over.
// It does not stand with its nose over the end of a jetty or a roof: a step back from the edge.
void Pet::Edge(const Game& g,double dt)
{
    edge-=dt;
    if(speed>1.6) { edgeX=edgeY=0.; return; }
    if(edge<0.) {
        edge=.15; edgeX=edgeY=0.;
        for(int k=0;k<8;k++) { const double a=k*Turn/8.,c=std::cos(a),s=std::sin(a); if(Level(g,x+.58*c,y+.58*s,z)<z-.7) { edgeX-=c; edgeY-=s; } }
    }
    const double d=std::hypot(edgeX,edgeY);
    if(d<.3) return;
    const double nx=x+edgeX/d*dt*.9,ny=y+edgeY/d*dt*.9,nz=Level(g,nx,ny,z);
    if(std::abs(nz-z)<.2 && !Shut(g,x,y,nx,ny,nz)) { x=nx; y=ny; z=nz; }
}

void Pet::Nudge(Game& g)
{
    if(speed<1.2 || ride>=0) return;
    g.bodies.Near(x,y,.6,[&](int k) {
        body::Body& b=g.bodies.bodies[size_t(k)];
        if(b.tag!=body::Tag::Toy || b.mover || b.mass>.03 || k==(carry>=0?g.props[size_t(carry)].body:-1)) return;
        if(ball>=0 && k==g.props[size_t(ball)].body) return;
        const double dx=b.x.x-x,dy=b.x.y-y,d=std::hypot(dx,dy);
        if(d>std::min(b.reach,.5)+Wide || b.x.z<z-.1 || b.x.z>z+1. || d<1.e-3) return;
        const double along=(b.v.x*dx+b.v.y*dy)/d,toIt=speed*std::max(0.,std::cos(std::atan2(dy,dx)-yaw));
        if(along>=toIt*.8) return;
        g.bodies.Wake(k);
        const double push=std::min(b.mass,.012)*(toIt-along);
        b.Push({x,y,std::max(z+.3,b.x.z)},{push*dx/d,push*dy/d,push*.15});
        b.touched=true;
    });
}

// Whatever drives comes past without touching it: it is out of the way in time.
void Pet::Dodge(Game& g)
{
    if(!Follows() || ride>=0) return;
    const auto jump=[&](double nx,double ny,double carX,double carY) {
        // Away from the side where the car comes, else to the other side.
        for(double part:{1.,1.5,-1.,-1.6}) {
            const double tx=x+nx*part,ty=y+ny*part,tz=Level(g,tx,ty,z);
            if(std::abs(tz-z)>1.2 || g.Obstructed(tx,ty,tz+.05,Wide,.8)) continue;
            if(Deep(g,tx,ty,tz) && where!=Where::Water) continue;
            Leap(tx,ty,tz,yaw+Wrap(std::atan2(ty-y,tx-x)-yaw)*.6,std::clamp(.24+.04*std::hypot(tx-x,ty-y),.26,.42),.45,where);
            ++tally.dodges; Quiet();
            (void)carX; (void)carY;
            return true;
        }
        return false;
    };
    const auto mind=[&](const Pose& p,double halfL,double halfW,double v) {
        if(std::abs(v)<.8 || std::abs(p.z-z)>2.4) return false;
        const double c=std::cos(p.yaw)*(v<0.?-1.:1.),s=std::sin(p.yaw)*(v<0.?-1.:1.),dx=x-p.x,dy=y-p.y;
        const double ahead=dx*c+dy*s,right=-dx*s+dy*c;
        if(ahead<-halfL*.2 || ahead>halfL+1.+std::abs(v)*1.15 || std::abs(right)>halfW+.62) return false;
        const double sign=right>=0.?1.:-1.,out=(halfW+1.35)-std::abs(right);
        return jump(-s*sign*out,c*sign*out,p.x,p.y);
    };
    if(g.crash.roads) for(const Driver& d:g.crash.roads->Cars()) {
        if(std::abs(d.p.x-x)+std::abs(d.p.y-y)>70.) continue;
        if(mind(d.p,d.type==Body::Bus?5.6:2.9,d.type==Body::Bus?1.35:1.08,d.p.speed)) return;
    }
    // Running after him it waits at the side of the road until the car is past.
    if(g.crash.roads && where==Where::Walking && (speed>2. || heed>0.)) {
        const double v=std::max(speed,5.),far=v*.75,toX=x+far*std::cos(yaw),toY=y+far*std::sin(yaw);
        for(const Driver& d:g.crash.roads->Cars()) {
            if(std::abs(d.p.speed)<.8 || std::abs(d.p.x-x)+std::abs(d.p.y-y)>45. || std::abs(d.p.z-z)>2.4) continue;
            const double c=std::cos(d.p.yaw),s=std::sin(d.p.yaw),halfL=d.type==Body::Bus?5.6:2.9,halfW=d.type==Body::Bus?1.35:1.08;
            if(std::abs(-(x-d.p.x)*s+(y-d.p.y)*c)<halfW+.7) continue;                  // in front of it already: on, or a jump aside
            bool meets=false;
            for(double t=.1;t<1.2 && !meets;t+=.1) {
                const double k=std::min(1.,t/.75),px=x+(toX-x)*k-d.p.x-d.p.speed*c*t,py=y+(toY-y)*k-d.p.y-d.p.speed*s*t;
                meets=std::abs(px*c+py*s)<halfL+.7 && std::abs(-px*s+py*c)<halfW+.45;
            }
            if(meets) { heed=.25; break; }
        }
    }
    for(const auto& e:g.crash.extras) if(e.on && !e.gone && mind(e.p,e.halfL,e.halfW,e.p.speed)) return;
    for(const Loose& l:g.crash.loose) {
        const double v=std::hypot(l.vx,l.vy);
        if(v<.8) continue;
        Pose p; p.x=l.x; p.y=l.y; p.z=l.z-l.halfH; p.yaw=std::atan2(l.vy,l.vx);
        if(mind(p,std::max(l.halfL,l.halfW),std::max(l.halfL,l.halfW),v)) return;
    }
    if(g.active!=Foot && g.Driving()) if(mind(g.Player(),g.Ride().length*.5,g.Ride().width*.5,g.Player().speed)) return;
    // A train: off the track.
    double s=0.,off=0.,top=0.;
    if(RailNear(x,y,2.5,s,off,top) && std::abs(top-z)<2.5) for(const Train& t:g.rail.trains) {
        if(t.speed<.3) continue;
        const double ahead=RailAhead(t.s,s);
        if(ahead>t.speed*2.4+12.) continue;
        const RailPoint r=RailAt(s);
        const double sign=off>=0.?1.:-1.,out=3.3-std::abs(off);
        if(jump(-std::sin(r.yaw)*sign*out,std::cos(r.yaw)*sign*out,r.x,r.y)) return;
    }
}

// ---------------------------------------------------------------- in and out of what he drives

void Pet::Board(Game& g,int into)
{
    const Pose& r=g.fleet[size_t(into)];
    const Place3* to=PlaceIn(g.Ride(Vehicle(into)).id);
    const Pose here=World(g);
    doing=Doing::Nothing; carry=-1; ball=-1; chute=false; inside=false; stroking=0.; barkLeft=0;
    const double gone=std::hypot(here.x-r.x,here.y-r.y)-g.Ride(Vehicle(into)).length*.5;
    const bool reach=where!=Where::Away && where!=Where::Home && gone<24. && std::abs(here.z-r.z)<7.;
    double ax,ay,az,ayaw;
    if(to) { Seated(*to,ax,ay,az,ayaw); Turned(g,into,ax,ay,ayaw); }
    else { ax=0.; ay=0.; az=std::min(1.,g.Ride(Vehicle(into)).length*.1); ayaw=0.; }
    double lx,ly,lz;
    Inward(r,here.x,here.y,here.z,lx,ly,lz);
    const double lyaw=Wrap(here.yaw-r.yaw);
    ride=into;
    if(!reach || !met) { x=ax; y=ay; z=az; yaw=ayaw; speed=vz=0.; where=to?Where::Riding:Where::Away; inside=!to; if(!met) { ride=-1; where=Where::Home; Settle(g); } return; }
    x=lx; y=ly; z=lz; yaw=lyaw;
    const double d=std::hypot(ax-lx,ay-ly);
    Leap(ax,ay,az,ayaw,std::clamp(.38+.030*d,.42,.95),std::clamp(.35+.05*d,.5,1.1),to?Where::Riding:Where::Away);
    Speak(1,1.2);
}

void Pet::Leave(Game& g)
{
    const Pose here=World(g),&he=g.fleet[Foot];
    const bool hidden=where==Where::Away;
    ride=-1; carry=-1; doing=Doing::Nothing; at=-1; lost=stuck=0.; barkLeft=0; pitch=bank=0.; chute=false; inside=false;
    if(g.skydive || g.chute) {
        // Out of the aircraft with him, and down on its own little parachute.
        where=Where::Falling; x=hidden?he.x-1.5*std::cos(he.yaw):here.x; y=hidden?he.y-1.5*std::sin(he.yaw):here.y; z=std::max(here.z,he.z-1.); if(hidden) z=he.z+.6;
        yaw=he.yaw; vz=he.vz; speed=he.speed; opened=0.; Speak(1,1.3);
        return;
    }
    x=here.x; y=here.y; z=here.z; yaw=here.yaw;
    if(hidden) { const double back=std::atan2(here.y-he.y,here.x-he.x); x=he.x+.8*std::cos(back); y=he.y+.8*std::sin(back); z=he.z+.3; }
    if(g.airborne && Deep(g,he.x,he.y,0.)) { swims=true; Leap(he.x+1.4*std::cos(he.yaw)-1.4*std::sin(he.yaw),he.y+1.4*std::sin(he.yaw)+1.4*std::cos(he.yaw),g.Surf(he.x,he.y).z,he.yaw,.75,.9,Where::Water); return; }
    double sx=he.x,sy=he.y,sz=he.z;
    const double first=std::atan2(y-he.y,x-he.x);
    // Beside him and on the side of the ride it comes from, but never right in front of him.
    bool good=false;
    for(double turn:{.9,-.9,1.7,-1.7,0.,3.14}) {
        if(!Spot(g,he.x,he.y,he.z,1.3,1.9,first+turn,sx,sy,sz,true)) break;
        Pose a=he;
        if(g.Hits(a,(sx+he.x)*.5,(sy+he.y)*.5,sz,.2,true,false)) continue;
        good=true; break;
    }
    if(!good && !Spot(g,he.x,he.y,he.z,.7,3.,first,sx,sy,sz,true)) { sx=he.x; sy=he.y; sz=he.z; }
    const double d=std::hypot(sx-x,sy-y);
    Leap(sx,sy,sz,std::atan2(sy-y,sx-x),std::clamp(.40+.03*d+.04*std::abs(sz-z),.42,.9),std::clamp(.3+.04*d,.4,.8),Where::Walking);
}

// The fair. In De Draak it sits beside him, ears in the wind; at every other ride it waits where it was, watches him go
// round and has something to say about it.
bool Pet::AtFair(Game& g,double dt)
{
    const Park& fair=g.fair;
    const pen::Line* line=g.pencil.Riding(); const int beside=line?pen::Beside(*line,g.pencil.seat):-1;      // on a line he drew himself, in the seat next to his
    if(!fair.Busy() && !line && g.dinos.on!=Dinos::Neck && !(g.dieren.Busy() && !g.dieren.OpLand())) {         // on the neck of the long-neck: it sits below and looks up
        if(thrills) { thrills=false; Leave(g); happy=6.; Speak(3,1.35); }
        else if(sitsBy) { happy=5.; Speak(1,1.25); }
        sitsBy=false;
        return false;
    }
    const Pose& he=g.fleet[Foot];
    if(!thrills && !sitsBy) {
        if(!met || ride>=0 || (where!=Where::Walking && where!=Where::Leaping)) return false;
        if((fair.on==Park::Draak || beside>=0) && std::hypot(he.x-x,he.y-y)<26.) { thrills=true; Speak(2,1.3); happy=4.; }
        else sitsBy=true;
        if(where==Where::Leaping) { const double land=Level(g,x,y,z); z=land; }
        where=Where::Walking; doing=Doing::Nothing; carry=-1; ball=-1; stroking=0.; at=-1; lost=stuck=0.; speed=vz=pitch=bank=0.; nextBark=3.;
    }
    speed=vz=0.; mood.sit=1.; nextBark-=dt;
    if(thrills) {
        const Perched s=line?g.pencil.Place(*line,beside<0?g.pencil.seat:beside):fair.Place(Park::Draak,fair.With(Park::Draak,fair.train)?7:fair.seat^1);
        const double v=line?g.pencil.Pace():fair.Pace();
        x=s.x; y=s.y; z=s.z; yaw=std::atan2(s.fy,s.fx); unseen=false;
        mood.head=Smooth((v-2.)/14.); mood.pant=.7; mood.wag=.6; mood.happy=1.; mood.alert=.5*mood.head;
        if(nextBark<0.) { nextBark=9.+9.*Rand(); if(v>8.) Speak(2,1.3); }
    } else {
        unseen=std::hypot(g.crash.eye.x-x,g.crash.eye.y-y)>120.;
        const double d=std::hypot(he.x-x,he.y-y);
        Look(he.x,he.y,he.z+1.);
        mood.wag=d<14.?1.:.45; mood.pant=.4; mood.happy=d<14.?1.:.3; mood.alert=.4;
        if(nextBark<0.) { nextBark=11.+12.*Rand(); if(d<18.) Speak(1,1.2); }
    }
    return true;
}

// It could not come along. As soon as nobody can see it, here or there, it is behind him again and comes running.
bool Pet::Return(Game& g,bool now)
{
    const Pose& he=g.Player();
    const Pose here=World(g);
    const bool gone=where==Where::Away;
    if(!now && !gone && !Hidden(g,here.x,here.y,here.z)) return false;
    double sx=0.,sy=0.,sz=0.; bool good=false;
    // On his own path, as near as the picture allows.
    if(!now) for(long i=laid-1;i>=std::max(0L,laid-Trail+2) && !good;i-=3) {
        const Crumb& c=crumbs[size_t(i%Trail)];
        const double d=std::hypot(c.x-he.x,c.y-he.y);
        if(d>34.) break;
        if(c.wet || d<2.5 || std::abs(c.z-he.z)>5.) continue;
        if(!Hidden(g,c.x,c.y,c.z) || g.Obstructed(c.x,c.y,c.z+.05,Wide,.8)) continue;
        sx=c.x; sy=c.y; sz=c.z; good=true;
    }
    const Pose& eye=g.crash.eye;
    if(!now) for(double d=2.;d<13. && !good;d+=1.5) for(double off:{0.,.5,-.5,.95,-.95}) {
        const double a=eye.yaw+Turn*.5+off,px=eye.x+d*std::cos(a),py=eye.y+d*std::sin(a),h=Level(g,px,py,he.z+.6);
        if(std::abs(h-he.z)>2. || g.Obstructed(px,py,h+.05,Wide+.05,.8) || Deep(g,px,py,h) || !Hidden(g,px,py,h)) continue;
        const bool was=swims; swims=false;
        const bool way=Free(g,px,py,h,he.x,he.y);
        swims=was;
        if(!way) continue;
        sx=px; sy=py; sz=h; good=true; break;
    }
    // The whole picture changes: simply next to him.
    if(now) { good=Spot(g,he.x,he.y,he.z,1.2,2.4,he.yaw+1.1,sx,sy,sz,true); if(!good) { sx=he.x; sy=he.y; sz=he.z; good=true; } }
    if(!good) return false;
    if(!now) { ++tally.back; if((!gone && !Hidden(g,here.x,here.y,here.z)) || !Hidden(g,sx,sy,sz)) ++tally.seen; }
    ride=-1; where=Where::Walking; x=sx; y=sy; z=sz; yaw=std::atan2(he.y-y,he.x-x); speed=now?0.:3.; pitch=bank=vz=0.; inside=false; chute=false;
    at=-1; lost=stuck=0.; direct=false; doing=Doing::Nothing; carry=-1; unseen=false;
    if(Deep(g,x,y,z)) where=Where::Water;
    return true;
}

// ---------------------------------------------------------------- what others call

void Pet::Place(Game& g,double atX,double atY,double atZ,double atYaw)
{
    (void)g;
    ride=-1; where=Where::Walking; x=atX; y=atY; z=atZ; yaw=atYaw; speed=vz=pitch=bank=0.; doing=Doing::Nothing; at=-1; lost=stuck=0.; carry=-1; chute=inside=false; opened=0.; laid=0; heading=atYaw;
}

void Pet::Join(Game& g)
{
    if(g.active==Foot) return;
    rideWas=int(g.active); where=Where::Away; ride=-1;
    Board(g,rideWas);
}

void Pet::Settle(Game& g)
{
    Place(g,HomeX+KennelX,HomeY+KennelY,0.,KennelYaw);
    z=g.Stand(x,y,HomeZ+1.2);
    where=Where::Home;
}

void Pet::Whistle(Game& g)
{
    if(!on) return;
    const Pose& he=g.Player();
    met=true;
    if(where==Where::Riding) { Speak(2,1.25); happy=2.5; return; }
    if(where==Where::Home) where=Where::Walking;
    if(!Follows()) return;
    if(doing==Doing::Bring || doing==Doing::Stroke) return;
    doing=Doing::Come; again=0.; still=0.; wait=0.;
    const double gone=std::hypot(he.x-x,he.y-y);
    if(gone>22.) Return(g,false);
    Speak(1,1.2);
}

bool Pet::Stroke(Game& g)
{
    if(!strokable || doing==Doing::Stroke) return doing==Doing::Stroke;
    (void)g;                                                      // he turns to it himself, in Idle
    doing=Doing::Stroke; stroking=2.8; hurry=.2; speed=0.; strokedBy=-1;

    return true;
}

void Pet::Loved(int who,double fx,double fy,double fz)
{
    if(!on || where!=Where::Walking || ride>=0 || doing==Doing::Stroke || std::hypot(fx-x,fy-y)>4. || std::abs(fz-z)>2.) return;
    doing=Doing::Stroke; stroking=2.8; hurry=.2; speed=0.; strokedBy=who; byX=fx; byY=fy; byZ=fz;
}

// ---------------------------------------------------------------- every step

void Pet::Step(Game& g,const Control& c,double dt)
{
    if(!on) return;
    clock+=dt; mouthAge+=dt; viewYaw=c.viewYaw;
    if(where!=Where::Falling) opened=Toward(opened,0.,dt*1.6);     // the little parachute folds up when it is down
    const Pose& he=g.Player();
    const bool foot=g.active==Foot;
    Lay(g);
    mood=paws::Mood{}; looks=false; strokable=false;
    for(double* t:{&nextDig,&happy,&dodge,&wait}) *t=std::max(0.,*t-dt);
    if(bark>-9.) bark-=dt;
    if(barkLeft>0 && bark<-.12/barkAt) { --barkLeft; bark=.24/barkAt; ++barks; }
    mood.bark=std::max(0.,bark);

    // He was somewhere else all at once: the map, a restart. Then so is the dog.
    const double jumped=std::hypot(he.x-hisX,he.y-hisY)+std::abs(he.z-hisZ);
    const bool swapped=int(g.active)!=rideWas;
    const bool carried=g.space.Busy() || (g.Hauled() && g.dinos.on!=Dinos::Horns && !g.dieren.Busy());
    if(jumped>26. && !swapped && foot && !carried && clock>.5) { laid=0; if(where!=Where::Home || met) { if(where!=Where::Falling || !g.skydive) Return(g,true); } }
    hisX=he.x; hisY=he.y; hisZ=he.z;
    if(g.klein.Hond(g,*this,dt)) { rideWas=int(g.active); return; }      // he is as small as a mouse: IslandKleinDier.cpp

    if(where==Where::Home) {
        // In front of its kennel. It hears him, gets up and runs to him.
        const double d=std::hypot(he.x-x,he.y-y);
        Look(he.x,he.y,he.z+1.1);
        mood.wag=d<26.?1.:.2; mood.sit=d<26.?1.:0.; mood.lie=d<26.?0.:1.; mood.sleep=d<40.?0.:1.;
        rideWas=int(g.active);
        since=foot && d<24. && std::abs(he.z-z)<6. && !carried?since+dt:0.;
        if(since>.9 || (foot && d<3.)) { met=true; where=Where::Walking; doing=Doing::Come; again=0.; Speak(2,1.2); happy=6.; heading=he.yaw; }
        else if(!foot && d<60.) met=met || d<14.;
        if(where==Where::Home) return;
    }

    if(swapped) {
        const int was=rideWas;
        rideWas=int(g.active);
        if(!foot) Board(g,int(g.active));
        else if(was!=0) { if(where==Where::Riding || where==Where::Leaping || where==Where::Away) Leave(g); }
    }
    if(AtSpace(g,dt)) return;
    if(AtFair(g,dt)) return;
    if(carried && where!=Where::Away) {
        // On the train and in the rocket it sits inside.
        if(ride<0) { ride=-1; where=Where::Away; inside=true; doing=Doing::Nothing; carry=-1; }
    }
    const double gone=std::hypot(he.x-x,he.y-y);
    unseen=ride<0 && std::hypot(g.crash.eye.x-x,g.crash.eye.y-y)>120.;

    switch(where) {
    case Where::Leaping: {
        arc.t+=dt;
        const double k=std::min(1.,arc.t/arc.took),oz=z;
        x=arc.x0+(arc.x1-arc.x0)*k; y=arc.y0+(arc.y1-arc.y0)*k;
        const double top=arc.high+std::max(0.,arc.z1-arc.z0)*.25;
        z=arc.z0+(arc.z1-arc.z0)*k+4.*top*k*(1.-k);
        if(ride<0 && arc.then==Where::Walking) if(const double land=Level(g,x,y,std::max(arc.z0,arc.z1));land>z && land<z+3.) z=land;
        yaw=Wrap(arc.yaw0+(arc.yaw1-arc.yaw0)*Smooth(std::min(1.,k*1.6)));
        vz=dt>0.?(z-oz)/dt:0.; speed=std::hypot(arc.x1-arc.x0,arc.y1-arc.y0)/arc.took;
        if(k>=1.) Arrive(g);
        mood.happy=happy>0.?1.:0.;
        break;
    }
    case Where::Riding: {
        // With its nose in the wind. It looks at what there is to see, and at him when they stand still.
        const Place3* to=foot?nullptr:PlaceIn(g.Ride().id);
        if(foot) { Leave(g); break; }
        if(!to) { where=Where::Away; inside=true; break; }
        Seated(*to,x,y,z,yaw); Turned(g,int(g.active),x,y,yaw);
        const double v=std::abs(he.speed);
        const bool window=to->how==Perch::Window;
        speed=to->how==Perch::Stand && to->z<.01?std::min(v,11.):0.; vz=0.;          // beside the skates, the skippy ball and the monowheel it runs along
        mood.sit=to->how==Perch::Stand?0.:1.; mood.sill=window?1.:0.;
        mood.head=Smooth((v-2.)/14.); mood.pant=v>2.?.8:.35; mood.wag=.35+.65*(v<2. || happy>0.); mood.happy=happy>0.?1.:.25; mood.alert=window?0.:.5*mood.head;
        glance-=dt;
        if(glance<0.) { glance=1.6+3.4*Rand(); aimX=window?.25+.5*Rand():-.7+1.4*Rand(); aimY=-.12+.3*Rand(); }
        // What it looks at: places in the space of the ride, ahead and to the side.
        const double a=(window?.15:yaw)+aimX;
        Look(x+9.*std::cos(a),y+9.*std::sin(a),z+.75+2.*aimY);
        if(v<1. && glance>1.4) Look(0.,0.,1.6);
        // Cows, trains and other boats: there is always something to say about them.
        nextBark-=dt;
        if(nextBark<0.) {
            nextBark=.5;
            double bx=0.,by=0.,bz=0.; const Pose here=World(g);
            if(v>1. && Something(g,here.x,here.y,32.,bx,by,bz)) { nextBark=24.+16.*Rand(); Speak(2,.95+.2*Rand()); glance=2.2; }
        }
        break;
    }
    case Where::Falling: {
        if(foot && (g.skydive || g.chute) && he.z>z-30.) {
            const double cy=std::cos(he.yaw),sy=std::sin(he.yaw),tx=he.x+1.5*cy-2.3*sy,ty=he.y+1.5*sy+2.3*cy,tz=he.z+(g.chute?.7:.3);
            const double ox=x,oy=y,oz=z,k=1.-std::exp(-dt*2.6);
            x+=he.speed*std::cos(he.yaw)*dt; y+=he.speed*std::sin(he.yaw)*dt; z+=he.vz*dt;
            x+=(tx-x)*k; y+=(ty-y)*k; z+=(tz-z)*k;
            yaw=Wrap(yaw+Wrap(he.yaw-yaw)*(1.-std::exp(-dt*3.)));
            speed=std::hypot(x-ox,y-oy)/std::max(1.e-6,dt); vz=(z-oz)/std::max(1.e-6,dt);
            chute=g.chute;
        } else {
            // He is down already, or on his way to somewhere else.
            chute=true;
            const double dx=he.x-x,dy=he.y-y,d=std::hypot(dx,dy),v=d>1.6?std::min(5.,d):0.;
            if(d>.1) { x+=dx/d*v*dt; y+=dy/d*v*dt; yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(dy,dx)-yaw),-dt*2.,dt*2.)); }
            vz=-4.2; z+=vz*dt; speed=v;
        }
        opened=Toward(opened,chute?1.:0.,dt*2.4);
        pitch=chute?.05*std::sin(clock*1.7):-.25; bank=chute?.06*std::sin(clock*1.3):0.;
        mood.tuck=chute?1.:0.; mood.happy=.5; mood.pant=.5; Look(he.x,he.y,he.z+1.);
        double top=0.; const double floor=Level(g,x,y,z);
        if(Deep(g,x,y,z,&top) && z<=top+.05) { where=Where::Water; z=top; ++splashes; wet=1.; chute=false; pitch=bank=0.; ++tally.falls; speed=1.; at=-1; break; }
        if(z<=floor+.03) { z=floor; where=Where::Walking; chute=false; pitch=bank=0.; ++tally.falls; speed=std::min(speed,3.); at=-1; wait=.3; happy=2.; Speak(1,1.2); }
        break;
    }
    case Where::Beside: {
        // The lift, the big wheel and the slide take it along.
        if(g.riding<0 || !foot) {
            where=Where::Walking; pitch=bank=0.; at=-1; lost=0.; direct=false; tick=0.;
            const double floor=Level(g,x,y,he.z);
            if(!g.Obstructed(x,y,floor+.05,Wide*.6,.8) && std::abs(floor-he.z)<1. && std::abs(floor-z)<.7) { z=floor; if(Deep(g,x,y,z)) where=Where::Water; break; }
            // It cannot stand there: a little jump to where it can.
            double sx,sy,sz;
            if(!foot) break;
            if(!Spot(g,he.x,he.y,he.z,.6,2.8,std::atan2(y-he.y,x-he.x),sx,sy,sz,false)) { sx=he.x; sy=he.y; sz=he.z; }
            Leap(sx,sy,sz,std::atan2(sy-y,sx-x),std::clamp(.3+.07*std::hypot(sx-x,sy-y)+.05*std::abs(sz-z),.3,.7),.35,Deep(g,sx,sy,sz)?Where::Water:Where::Walking);
            break;
        }
        const double k=1.-std::exp(-dt*7.);
        if(g.Lifting() || g.chutes[size_t(g.riding)].called) {
            lookX=he.x; offX+=(goX-offX)*k; offY+=(goY-offY)*k; offZ+=(0.-offZ)*k;
            x=he.x+offX; y=he.y+offY; z=he.z+offZ; speed=0.; vz=he.vz;
            mood.sit=1.; mood.wag=.4; Look(he.x,he.y,he.z+1.15);
            yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(he.y-y,he.x-x)-yaw),-dt*3.,dt*3.));
        } else {
            // Down the slide right behind him, on its bottom and with its ears in the wind.
            const Chute& way=g.chutes[size_t(g.riding)];
            const double want=std::max(0.,g.ridden-1.5);
            size_t i=1; while(i+1<way.line.size() && way.far[i]<want) ++i;
            const Waypoint &a=way.line[i-1],&b=way.line[i];
            const double leg=std::max(1.e-6,way.far[i]-way.far[i-1]),s=std::clamp((want-way.far[i-1])/leg,0.,1.);
            const double px=a.x+(b.x-a.x)*s,py=a.y+(b.y-a.y)*s,pz=a.z+(b.z-a.z)*s,flat=std::hypot(b.x-a.x,b.y-a.y);
            lined=std::min(1.,lined+dt*3.5);
            const double m=Smooth(lined);
            x=arc.x0+(px-arc.x0)*m; y=arc.y0+(py-arc.y0)*m; z=arc.z0+(pz-arc.z0)*m;
            if(flat>.05) yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(b.y-a.y,b.x-a.x)-yaw),-dt*6.,dt*6.));
            pitch=flat>.05?std::atan2(b.z-a.z,flat)*.85:0.; speed=0.; mood.lie=flat>.05?.75:0.; mood.sit=1.-mood.lie; mood.head=.8; mood.happy=1.; mood.pant=1.;
        }
        break;
    }
    case Where::Away:
        if(carried || !foot) break;
        // He is out again: there it is.
        if(inside) { ride=-1; x=he.x; y=he.y; z=he.z; Leave(g); }
        else Return(g,false);
        break;
    case Where::Home: case Where::Walking: case Where::Water: {
        if(!foot) { Board(g,int(g.active)); break; }
        if(g.riding>=0 && (!g.chutes[size_t(g.riding)].id || g.Swinging())) break;       // from a swing it waits below
        if(g.riding>=0) {
            if(gone<9. && std::abs(he.z-z)<3.) {
                where=Where::Beside; doing=Doing::Nothing; carry=-1; lined=0.; arc.x0=x; arc.y0=y; arc.z0=z;
                offX=x-he.x; offY=y-he.y; offZ=z-he.z;
                // A corner of the lift where nothing is in the way, at the bottom as well as at the top.
                const double first=std::atan2(offY,offX);
                goX=goY=0.;
                for(int i=0;i<8;i++) {
                    const double a=first+(i%2?-1.:1.)*((i+1)/2)*Turn/8.,px=.62*std::cos(a),py=.62*std::sin(a);
                    if(g.Obstructed(he.x+px,he.y+py,he.z+.1,.16,.8)) continue;
                    goX=px; goY=py; break;
                }
            }
            break;
        }
        if(g.skydive || g.chute) break;
        // In something solid after all (it jumped after him to a place that is only his size): out it hops, to the nearest free ground, and otherwise to him.
        if(where==Where::Walking && ride<0 && g.Obstructed(x,y,z+.3,.02,.3)) {
            if((walled+=dt)>.15) {
                walled=-1.5;
                const double to=std::atan2(he.y-y,he.x-x); double sx=0.,sy=0.,sz=0.;
                if(Spot(g,x,y,z,.3,3.3,to,sx,sy,sz,false) || Spot(g,he.x,he.y,he.z,.6,2.8,to+Turn*.5,sx,sy,sz,false)) {
                    Leap(sx,sy,sz,std::atan2(sy-y,sx-x),std::clamp(.3+.07*std::hypot(sx-x,sy-y)+.05*std::abs(sz-z),.3,.7),.35,Deep(g,sx,sy,sz)?Where::Water:Where::Walking);
                    break;
                }
            }
        } else walled=0.;
        if(where==Where::Water) { mood.swim=1.; Look(he.x,he.y,he.z+(g.Swimming()?1.:1.2)); Paddle(g,dt); }
        else {
            // Into the water with him.
            if(g.Swimming() && gone<9.) {
                const double a=std::atan2(he.y-y,he.x-x),px=x+1.7*std::cos(a),py=y+1.7*std::sin(a);
                double top=0.;
                if(Deep(g,px,py,z,&top) && !g.Obstructed(px,py,top,.3,.6) && z-top<7.) { Leap(px,py,top,a,.45+.07*std::sqrt(std::max(0.,z-top)),.55,Where::Water); break; }
            }
            if(Deep(g,x,y,z)) { where=Where::Water; wet=1.; ++splashes; break; }
            // He put something down on this very place: it hops out from under it.
            if(g.toybox.Solid(x,y,z+.3,.02,.3)) {
                double sx,sy,sz;
                if(Spot(g,x,y,z,.9,4.5,std::atan2(y-he.y,x-he.x)+Turn*.25,sx,sy,sz,true)) { ++tally.dodges; Quiet(); Leap(sx,sy,sz,std::atan2(sy-y,sx-x),.32+.06*std::hypot(sx-x,sy-y),.5,Where::Walking); break; }
            }
            // He walks on: whatever it was doing can wait.
            if((std::abs(he.speed)>1.2 && gone>3.) || gone>6.) { Quiet(); if(doing==Doing::Stroke || (doing==Doing::Chase && gone>16.)) doing=Doing::Nothing; }
            if(g.stadion.Hound(g,*this,dt) || g.pan.Hound(g,*this,dt)) {}
            else if(doing==Doing::Chase) Chase(g,dt);
            else if(doing==Doing::Fetch || doing==Doing::Bring) Play(g,dt);
            else if(doing==Doing::Show) Show(g,dt);
            else {
                if(doing==Doing::Nothing || doing==Doing::Come || doing==Doing::Greet) Follow(g,c,dt);
                if(where==Where::Walking) { Idle(g,dt); if(where==Where::Walking) { Play(g,dt); if(doing==Doing::Nothing) Show(g,dt); if(doing==Doing::Nothing) Notice(g,dt); } }
            }
            if(where!=Where::Walking) break;
            if(doing==Doing::Come) {
                again+=dt; mood.happy=1.; mood.wag=1.; Look(he.x,he.y,he.z+1.1);
                if(gone<2. && std::abs(he.z-z)<1.2) {
                    // There it is, with a jump of joy.
                    doing=Doing::Greet; idle=2.; Speak(1,1.3);
                    Leap(x+.25*std::cos(yaw),y+.25*std::sin(yaw),z,std::atan2(he.y-y,he.x-x),.46,.42,Where::Walking);
                    break;
                } else if(again>7.) doing=Doing::Nothing;
            }
            // It never stands where he wants to go: it makes room before he is there.
            const double near=std::hypot(he.x-x,he.y-y);
            if(near<.72 && std::abs(he.z-z)<1.1 && doing!=Doing::Stroke) {
                const double a=near>.02?std::atan2(y-he.y,x-he.x):he.yaw+1.57,s=(.72-near)*9.*dt;
                const double w=a+std::clamp(Wrap(a-he.yaw),-.6,.6)*.5,nx=x+std::min(s,3.*dt)*std::cos(w),ny=y+std::min(s,3.*dt)*std::sin(w),nz=Level(g,nx,ny,z);
                if(std::abs(nz-z)<Kerb && !Shut(g,x,y,nx,ny,nz) && !Deep(g,nx,ny,nz)) { x=nx; y=ny; z=nz; }
            }
            mood.pant=std::max(mood.pant,Smooth((speed-3.)/4.)*.9);
            mood.wag=std::max(mood.wag,happy>0.?1.:.35+.25*Smooth(1.-gone/4.));
            mood.happy=std::max(mood.happy,happy>0.?.8:0.);
            if(speed>1.2 && !looks && pets::Smooth(std::sin(clock*.7)*3.-1.9)>.5) Look(he.x,he.y,he.z+1.1);      // now and then a look back at him
            Nudge(g);
            Edge(g,dt);
        }
        heed-=dt; dodge-=dt; if(dodge<=0.) { dodge=.04; Dodge(g); }
        if(!Follows()) break;
        // Left behind for a while, high above or far below him: when he does not look, it is simply with him again.
        away=gone+2.*std::abs(he.z-z)>14. && !g.airborne && !g.Swimming()?away+dt:0.;
        if(lost>1.2 || gone>60.) Return(g,false);
        else if(away>3.5 && !Return(g,false)) away=3.2;
        // E would stroke it: it sits or stands calmly, right in front of him.
        const double rel=Wrap(std::atan2(y-he.y,x-he.x)-he.yaw);
        strokable=where==Where::Walking && doing!=Doing::Stroke && doing!=Doing::Show && doing!=Doing::Fetch && doing!=Doing::Bring && std::abs(he.speed)<.9 && !g.airborne && !g.Swimming() &&
            std::hypot(he.x-x,he.y-y)<1.75 && std::abs(rel)<(g.nook<0 && std::abs(he.speed)<.2?2.1:.62) && std::abs(he.z-z)<.6 && speed<1.;
        break;
    }
    }

    // ---- Numbers.
    const Pose now=World(g);
    const double apart=std::hypot(now.x-he.x,now.y-he.y);
    if(where!=Where::Away && apart>25.) { tally.away+=dt; alone+=dt; tally.longest=std::max(tally.longest,alone); } else alone=0.;
    if(where!=Where::Away) tally.apart=std::max(tally.apart,apart);
    if(Follows()) {
        const double rel=Wrap(std::atan2(y-he.y,x-he.x)-he.yaw);
        if(he.speed>1. && apart<.75 && std::abs(rel)<.7 && std::abs(he.z-z)<1.) tally.inWay+=dt;
        if(apart<.34 && std::abs(he.z-z)<1.) tally.through+=dt;
        if(where==Where::Walking) {
            if(g.Obstructed(x,y,z+.3,.02,.3)) tally.inWall+=dt;
            if(z<g.Floor(x,y,z+.2)-.12) tally.under+=dt;
            if(Deep(g,x,y,z)) tally.deep+=dt;
        }
    }
}
}
