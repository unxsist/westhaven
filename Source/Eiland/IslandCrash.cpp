#include "IslandTraffic.h"
#include "IslandOutline.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace
{
constexpr double Round=6.283185307179586;
constexpr double Off=5000.;          // a wall that gave way sinks this deep until it stands again
double Sq(double a) { return a*a; }
double Mild(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }

// How each kind of scenery gives way: the speed into it that it takes, its weight in
// tonnes, and the pieces that fly off.
struct Nature { double speed,mass; Scrap scrap; int tint,count; };
const Nature& Of(Brittle kind)
{
    static const Nature table[int(Brittle::Count)]={
        {5.,.16,Scrap::Glass,0xfff2c8,7},     // Lamp
        {5.,.2,Scrap::Glass,0x14e68a,8},      // Signal
        {4.,.08,Scrap::Bar,0x9aa3a8,3},       // Sign
        {10.,.6,Scrap::Stone,0xc9c6bc,5},     // Barrier
        {4.,.05,Scrap::Bar,0x82878b,5},       // Fence
        {5.,.08,Scrap::Panel,0x30353b,3},     // Bollard
        {7.,.45,Scrap::Leaf,0x4c8a36,14},     // Tree
        {4.,.2,Scrap::Plank,0xbe814a,12},     // Stall
        {3.,.03,Scrap::Bar,0xf4f4f0,4},       // Parasol
        {4.,.08,Scrap::Plank,0x976342,7},     // Bench
        {4.,.08,Scrap::Bar,0xf4f4f0,3},       // Flag
        {7.,.95,Scrap::Leaf,0x3f7a2e,18},     // Oak: the big trees
        {3.,.12,Scrap::Leaf,0xffd21f,20},     // Hay
        {3.,.05,Scrap::Glass,0xbfe3f2,20},    // Glass
        {5.,.7,Scrap::Panel,0x83898f,9},      // Scrapped: an old car in the demolition yard
        {6.,.9,Scrap::Stone,0x7a1a14,22}};    // Chimney
    return table[int(kind)];
}
double MassOf(Body type)
{
    return type==Body::Bus?10.:type==Body::Van?2.6:type==Body::Crossover?1.9:1.4;
}
}
Body2 ShapeOf(const Driver& c)
{
    Body2 b;
    b.x=c.p.x; b.y=c.p.y; b.z=c.p.z; b.yaw=c.p.yaw;
    b.halfL=RoadNetwork::HalfLength(c.type);
    b.halfW=c.type==Body::Bus?1.25:c.type==Body::Van?1.02:.94;
    b.high=c.type==Body::Bus?3.1:c.type==Body::Van?2.3:1.45;
    b.mass=MassOf(c.type);
    b.vx=c.p.speed*std::cos(c.p.yaw); b.vy=c.p.speed*std::sin(c.p.yaw);
    return b;
}
namespace
{
Body2 ShapeOf(const Loose& l)
{
    Body2 b;
    b.x=l.x; b.y=l.y; b.yaw=l.yaw; b.mass=l.mass;
    b.halfL=l.halfL; b.halfW=l.halfW; b.high=2.*l.halfH*(1.-.4*l.flat);
    b.z=l.z-l.halfH;
    b.vx=l.vx; b.vy=l.vy; b.spin=l.spin;
    return b;
}
double Length(const SailingRoute& ship)
{
    return ship.model==Vessel::Ferry?24.:ship.model==Vessel::Yacht?14.:ship.model==Vessel::Sailing?9.:7.2;
}
bool Holds(const Body2& b,double x,double y)
{
    const double c=std::cos(b.yaw),s=std::sin(b.yaw),dx=x-b.x,dy=y-b.y;
    return std::abs(dx*c+dy*s)<=b.halfL && std::abs(dy*c-dx*s)<=b.halfW;
}
}

void Squares::Add(int id,double x,double y,double halfX,double halfY)
{
    if(cells.empty()) cells.resize(size_t(Side)*Side);
    const int x0=Index(x-halfX),x1=Index(x+halfX),y0=Index(y-halfY),y1=Index(y+halfY);
    for(int j=y0;j<=y1;j++) for(int i=x0;i<=x1;i++) cells[size_t(j)*Side+i].push_back(id);
}

void Squares::Add(int id,const Block& b)
{
    if(cells.empty()) cells.resize(size_t(Side)*Side);
    const double sx=b.SpanX(),sy=b.SpanY(),reach=Cell*.5*(std::abs(b.turn.c)+std::abs(b.turn.s))+.01;
    const int x0=Index(b.x-sx),x1=Index(b.x+sx),y0=Index(b.y-sy),y1=Index(b.y+sy);
    for(int j=y0;j<=y1;j++) for(int i=x0;i<=x1;i++) {
        double u,v;
        b.Own((i+.5)*Cell-Edge,(j+.5)*Cell-Edge,u,v);
        const bool rim=i==0 || j==0 || i==Side-1 || j==Side-1;       // those hold everything beyond the map as well
        if(rim || (std::abs(u)<b.halfX+reach && std::abs(v)<b.halfY+reach)) cells[size_t(j)*Side+i].push_back(id);
    }
}

const Squares& Crash::Walls(const std::vector<Block>& walls) const
{
    if(counted>walls.size()) { blocks.Clear(); counted=0; }
    for(;counted<walls.size();++counted) {
        const Block& b=walls[counted];
        if(b.turn.angle!=0.) blocks.Add(int(counted),b);
        else blocks.Add(int(counted),b.x,b.y,b.halfX,b.halfY);
    }
    return blocks;
}

// Two boxes from above, by the axis on which they overlap least.
bool Touching(const Body2& a,const Body2& b,Contact& c)
{
    const double dx=b.x-a.x,dy=b.y-a.y,reach=a.halfL+a.halfW+b.halfL+b.halfW;
    if(dx*dx+dy*dy>reach*reach || a.z>b.z+b.high-.15 || b.z>a.z+a.high-.15) return false;
    const double ac=std::cos(a.yaw),as=std::sin(a.yaw),bc=std::cos(b.yaw),bs=std::sin(b.yaw);
    const double cross=std::abs(ac*bc+as*bs),skew=std::abs(ac*bs-as*bc);
    c.depth=1e9;
    const auto test=[&](double nx,double ny,double ra,double rb) {
        const double d=dx*nx+dy*ny,deep=ra+rb-std::abs(d);
        if(deep<c.depth) { c.depth=deep; c.nx=d<0.?-nx:nx; c.ny=d<0.?-ny:ny; }
        return deep>0.;
    };
    if(!test(ac,as,a.halfL,b.halfL*cross+b.halfW*skew) || !test(-as,ac,a.halfW,b.halfL*skew+b.halfW*cross) ||
       !test(bc,bs,a.halfL*cross+a.halfW*skew,b.halfL) || !test(-bs,bc,a.halfL*skew+a.halfW*cross,b.halfW)) return false;
    // They touch where the corners of one lie in the other.
    double x=0.,y=0.;
    int n=0;
    for(int k=0;k<8;k++) {
        const Body2& from=k<4?a:b;
        const double fc=k<4?ac:bc,fs=k<4?as:bs;
        const double l=(k&1?1.:-1.)*from.halfL,w=(k&2?1.:-1.)*from.halfW;
        const double px=from.x+l*fc-w*fs,py=from.y+l*fs+w*fc;
        if(Holds(k<4?b:a,px,py)) { x+=px; y+=py; ++n; }
    }
    if(n) { c.x=x/n; c.y=y/n; }
    else { c.x=(a.x+b.x)*.5; c.y=(a.y+b.y)*.5; }
    return true;
}

double Collide(Body2& a,Body2& b,const Contact& c,double bounce)
{
    const double ax=c.x-a.x,ay=c.y-a.y,bx=c.x-b.x,by=c.y-b.y;
    const double ia=a.mass*(Sq(a.halfL)+Sq(a.halfW))/3.,ib=b.mass*(Sq(b.halfL)+Sq(b.halfW))/3.;
    const auto closing=[&](double nx,double ny) {
        return (a.vx-a.spin*ay-b.vx+b.spin*by)*nx+(a.vy+a.spin*ax-b.vy-b.spin*bx)*ny;
    };
    const auto push=[&](double nx,double ny,double j) {
        a.vx-=j*nx/a.mass; a.vy-=j*ny/a.mass; a.spin-=j*(ax*ny-ay*nx)/ia;
        b.vx+=j*nx/b.mass; b.vy+=j*ny/b.mass; b.spin+=j*(bx*ny-by*nx)/ib;
    };
    const auto ease=[&](double nx,double ny) {
        return 1./a.mass+1./b.mass+Sq(ax*ny-ay*nx)/ia+Sq(bx*ny-by*nx)/ib;
    };
    const double v=closing(c.nx,c.ny);
    if(v<=0.) return 0.;
    const double j=(1.+bounce)*v/ease(c.nx,c.ny);
    push(c.nx,c.ny,j);
    // Bodywork scraping past bodywork.
    const double tx=-c.ny,ty=c.nx,slide=closing(tx,ty);
    push(tx,ty,std::clamp(slide/ease(tx,ty),-.28*j,.28*j));
    return v;
}

Pose Loose::Shown() const
{
    const double cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),cr=std::cos(bank),sr=std::sin(bank);
    Pose p;
    p.x=x+halfH*(cr*sp*cy+sr*sy);
    p.y=y-halfH*(cy*sr-cr*sp*sy);
    p.z=z-halfH*cr*cp;
    p.yaw=yaw; p.pitch=pitch; p.bank=bank;
    p.speed=std::hypot(vx,vy); p.vz=vz;
    return p;
}

double Crash::Chance()
{
    seed=1664525u*seed+1013904223u;
    return (seed>>8)*(1./16777216.);
}

double Crash::Mass(const Model& m)
{
    struct Known { const char* id; double mass; };
    static const Known known[]={{"MonsterTruck",6.},{"Scania",9.},{"Graafmachine",14.},{"Vuilniswagen",12.},{"Hijskraan",15.},{"Brandweer",12.},{"FireVan",6.},{"Bus",11.},{"Schoolbus",10.},
        {"Tractor",5.},{"LadderTruck",13.},{"Borismaster",12.},{"IJscowagen",2.8},{"Duikboot",5.},{"Crossmotor",.6},{"Ambulance",3.4},{"Raptor",2.7},{"GKlasse",2.6},{"Suv",2.1},{"Dinojeep",2.1},{"Van",2.6},{"Kart",.7},{"Quad",.7},{"RedBullF1",1.}};
    for(const Known& k:known) if(!std::strcmp(k.id,m.id)) return k.mass;
    if(m.wagen && m.wagen->mass>0.) return m.wagen->mass;
    switch(m.kind) {
    case Kind::Car: return std::clamp(.145*m.length*m.width,.7,6.);
    case Kind::Plane: return std::clamp(.03*m.length*m.length,1.2,50.);
    case Kind::Heli: return std::clamp(.22*m.length,.9,4.);
    case Kind::Boat: return std::clamp(.1*m.length*m.width,.5,30.);
    default: return .08;
    }
}

bool Crash::Climbs(const Model& m) { return m.kind==Kind::Car && m.wheel>.8; }

void Crash::Say(Happening::Type type,double x,double y,double z,double power,double nx,double ny,int id,bool mine)
{
    if(events.size()<96) events.push_back({type,x,y,z,nx,ny,power,id,mine});
}

bool Crash::Unseen(double x,double y,double far) const
{
    const double dx=x-eye.x,dy=y-eye.y,d=std::hypot(dx,dy);
    if(d>far) return true;
    return d>24. && (dx*std::cos(eye.yaw)+dy*std::sin(eye.yaw))<d*.1;
}

double Crash::Ground(const Game& g,double x,double y,double z) const { return g.Floor(x,y,z); }

// The player's ride, seen from above. An aircraft counts as its hull: the wings pass over cars.
Body2 Crash::Shape(const Game& g,int ride) const
{
    const Model& m=g.Ride(Vehicle(ride));
    const Pose& p=g.fleet[ride];
    Body2 b;
    b.x=p.x; b.y=p.y; b.z=p.z; b.yaw=p.yaw;
    b.halfL=std::max(.7,m.length*.5); b.halfW=std::max(.5,m.width*.5);
    b.high=1.5; b.mass=Mass(m);
    if(m.kind==Kind::Plane) { b.halfW=std::clamp(m.length*.08,.8,3.4); b.high=std::clamp(m.length*.2,2.4,8.); }
    if(m.kind==Kind::Heli) { b.halfL=std::min(b.halfL,3.4); b.halfW=std::min(b.halfW,1.5); b.high=2.8; }
    if(m.kind==Kind::Boat) { b.z-=.4; b.high=2.2; }
    if(m.kind==Kind::Car && m.width>2.3 && b.mass>2.5) b.high=2.6;
    b.vx=p.speed*std::cos(p.yaw); b.vy=p.speed*std::sin(p.yaw);
    return b;
}

// Give the player's ride this velocity. What does not point along its nose becomes a
// sideways slide that the tyres, the water or the air take out again.
void Crash::Steer(Game& g,double vx,double vy)
{
    Pose& p=g.fleet[g.active];
    const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    p.speed=vx*c+vy*s;
    const double side=std::clamp(vy*c-vx*s,-16.,16.);
    kickX=-s*side; kickY=c*side;
    g.motion.slip=0.;
}

// What a blow does to his car besides changing its speed: at the point of the hit it turns the car, and above the middle
// of gravity it makes the nose dive and the body roll.
void Crash::Knock(Game& g,double x,double y,double z,double dvx,double dvy,double spin)
{
    const Undercart& f=UndercartOf(g.Ride());
    Chassis& b=g.motion.chassis;
    const Pose& p=g.Player();
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),ahead=dvx*c+dvy*s,aside=dvy*c-dvx*s;
    const double high=std::clamp(z-p.z-f.Middle(),-.8,1.2);          // a bumper is low: the nose dips and the tail comes up
    // The bodywork folds up and takes most of it.
    b.nod=std::clamp(b.nod-.35*ahead*high/Sq(f.longWay),-1.5,1.5);
    b.rock=std::clamp(b.rock-.35*aside*high/Sq(f.sideWay),-2.2,2.2);
    const double hard=std::hypot(dvx,dvy);
    b.vz+=std::min(1.2,.03*hard);
    if(hard>6.) b.daze=std::max(b.daze,std::min(.4,.03*hard));       // the tyres have lost their hold for a moment, too
    if(spin==0.) return;
    g.motion.yawRate=std::clamp(g.motion.yawRate+spin,-3.4,3.4);
    if(std::abs(spin)>.3) b.daze=std::max(b.daze,std::min(.55,.15+.18*std::abs(spin)));
    (void)x; (void)y;
}

void Crash::Hurt(Game& g,double dv,bool blast)
{
    const int ride=g.active;
    if(ride==Foot || shield>0. || dv<Hard || lost>=0 || g.blokken.Zacht(g)) return;
    const double mass=Mass(g.Ride());
    const double tough=mass>4.?.5:mass>2.?.8:1.;
    const double loss=std::min(std::min(.7,(dv-Hard)/40.)*tough,blast?1.:std::max(0.,.7-recent));
    condition[ride]-=loss;
    recent+=loss;
    quietTime=0.;
    if(condition[ride]<=0.) {
        condition[ride]=0.;
        if(fuse<=0.) { fuse=Fuse; fused=ride; beep=0.; }
    }
}

void Crash::Scatter(double x,double y,double z,double vx,double vy,double power,int count,Scrap kind,int tint)
{
    for(int n=0;n<count;n++) {
        // Take a free piece, or the one that has lain there longest.
        int best=0;
        double least=1e9;
        for(int i=0;i<MostBits && least>0.;i++) if(bits[i].life<least) { least=bits[i].life; best=i; }
        Bit& b=bits[best];
        b={};
        b.kind=kind; b.tint=tint;
        const double a=Chance()*Round,out=power*(.15+.35*Chance());
        b.x=x+std::cos(a)*.5; b.y=y+std::sin(a)*.5; b.z=z+.2+Chance()*.6;
        b.vx=vx*(.35+.5*Chance())+std::cos(a)*out;
        b.vy=vy*(.35+.5*Chance())+std::sin(a)*out;
        b.vz=2.+power*(.12+.3*Chance());
        b.yaw=Chance()*Round; b.spin=(Chance()-.5)*18.;
        b.tip=(Chance()-.5)*22.; b.tumble=(Chance()-.5)*22.;
        const double s=.7+Chance()*.7;
        switch(kind) {
        case Scrap::Panel: b.size[0]=.66*s; b.size[1]=.42*s; b.size[2]=.13*s; break;      // bent: the sheet itself is thin (IslandBreak.inl)
        case Scrap::Stone: b.size[0]=.40*s; b.size[1]=.30*s; b.size[2]=.22*s; break;
        case Scrap::Bar: b.size[0]=1.2*s; b.size[1]=.13; b.size[2]=.13; break;
        case Scrap::Wheel: b.size[0]=b.size[1]=b.size[2]=1.; break;
        case Scrap::Glass: b.size[0]=.2*s; b.size[1]=.15*s; b.size[2]=.02; break;
        case Scrap::Plank: b.size[0]=1.1*s; b.size[1]=.2; b.size[2]=.06; break;
        default: b.size[0]=.3*s; b.size[1]=.22*s; b.size[2]=.02; break;
        }
        b.life=6.+Chance()*5.;
    }
}

// ---- Cars, parked rides and scripted drivers that were hit

int Crash::Throw(Game& g,Owner owner,int id,bool insist)
{
    for(int i=0;i<int(loose.size());i++) if(loose[i].owner==owner && loose[i].id==id) return i;
    if(int(loose.size())>=MostLoose) {
        if(!insist) return -1;
        // Make room: the one that has lain still longest goes, out of sight if possible.
        int best=0;
        double most=-1.;
        for(int i=0;i<int(loose.size());i++) {
            const double score=loose[i].rest+(Unseen(loose[i].x,loose[i].y)?100.:0.)+loose[i].age*.01;
            if(score>most) { most=score; best=i; }
        }
        Release(g,loose[best],true);
        loose.erase(loose.begin()+best);
    }
    Loose l;
    l.owner=owner; l.id=id;
    Pose p;
    if(owner==Owner::Driver) {
        const Driver& c=roads->Cars()[id];
        const Body2 b=ShapeOf(c);
        p=c.p;
        l.halfL=b.halfL; l.halfW=b.halfW; l.halfH=b.high*.48; l.mass=b.mass;
        l.vx=b.vx; l.vy=b.vy;
        roads->Leave(id);
    } else if(owner==Owner::Ride) {
        const Body2 b=Shape(g,id);
        p=g.fleet[id];
        l.halfL=b.halfL; l.halfW=b.halfW; l.halfH=std::min(1.2,b.high*.45); l.mass=b.mass;
        if(std::find(strayed.begin(),strayed.end(),id)==strayed.end()) strayed.push_back(id);
    } else {
        Extra& e=extras[id];
        p=e.p; e.gone=true;
        l.halfL=e.halfL; l.halfW=e.halfW; l.mass=e.mass;
        l.vx=p.speed*std::cos(p.yaw); l.vy=p.speed*std::sin(p.yaw);
    }
    l.x=p.x; l.y=p.y; l.z=p.z+l.halfH; l.yaw=p.yaw; l.pitch=p.pitch; l.bank=p.bank;
    loose.reserve(MostLoose);
    loose.push_back(l);
    return int(loose.size())-1;
}

// It is done being loose: traffic goes back to the road, a parked ride stays where it is.
void Crash::Release(Game& g,const Loose& l,bool puff)
{
    if(puff && !Unseen(l.x,l.y,260.)) Say(Happening::Poof,l.x,l.y,l.z,l.halfL);
    if(l.owner==Owner::Driver && roads) {
        roads->Respawn(l.id,eye);
        if(roads->Cars()[l.id].loose) waiting.push_back(l.id);
    }
    if(l.owner==Owner::Ride) {
        Pose& p=g.fleet[l.id];
        const bool boat=g.KindOf(Vehicle(l.id))==Kind::Boat;
        if(puff) p=g.base[l.id];
        else {
            p.x=l.x; p.y=l.y; p.yaw=l.yaw;
            p.z=boat?Afloat:Ground(g,l.x,l.y,l.z);
        }
        p.pitch=p.bank=p.speed=p.vz=0.;
    }
}

// The player's ride against one that is loose by now.
void Crash::Strike(Game& g,Body2& me,int index,const Contact& c)
{
    Loose& l=loose[index];
    Body2 other=ShapeOf(l);
    const double vx=me.vx,vy=me.vy,own=std::abs(me.vx*c.nx+me.vy*c.ny);
    const double before=me.spin;
    const double s=Collide(me,other,c,.26);
    if(s<=0.) return;
    const Pose& p=g.fleet[g.active];
    const double share=me.mass/(me.mass+other.mass);
    l.vx=other.vx; l.vy=other.vy;
    l.spin=std::clamp(other.spin,-7.,7.);
    l.rest=l.age=0.; l.right=-1.;
    l.grounded=false;
    const double along=c.nx*std::cos(l.yaw)+c.ny*std::sin(l.yaw),across=c.ny*std::cos(l.yaw)-c.nx*std::sin(l.yaw);
    const bool afloat=l.owner==Owner::Ride && g.KindOf(Vehicle(l.id))==Kind::Boat;
    if(s>12. && !afloat) {
        // Hard enough to leave the ground: a hit in the side rolls it, one at the end tips it.
        l.vz=std::max(l.vz,std::min(11.5,(1.8+(s-12.)*.42)*(.5+.8*share)));
        if(s>17.) {
            l.tumble=std::clamp(across*s*.26+(Chance()-.5)*s*.14,-9.5,9.5);
            l.tip=std::clamp(-along*s*.09,-4.2,4.2);
        }
    }
    l.smoke=std::max(l.smoke,s>15.?6.:0.);
    Steer(g,me.vx,me.vy);
    const double dv=std::hypot(me.vx-vx,me.vy-vy);
    if(g.Driving()) Knock(g,c.x,c.y,other.z+std::min(.9,.35*other.high),me.vx-vx,me.vy-vy,std::clamp(me.spin-before,-2.6,2.6));
    else twist=std::clamp(twist+(me.spin-before),-2.6,2.6);
    // Somebody driving into him counts for less than him driving into somebody.
    Hurt(g,dv*(own<6.?.5:1.));
    ++hits;
    if(crunch<=0. || s>10.) {
        crunch=.12;
        Say(Happening::Crunch,c.x,c.y,p.z+.7,s,c.nx,c.ny,int(l.owner),true);
        if(s>Hard) {
            const int tint=l.owner==Owner::Driver?-1-l.id:l.owner==Owner::Ride && l.id>=0 && l.id<VehicleCount?g.paint[size_t(l.id)]:0x9aa3a8;      // in its own paint: grey ones looked like paving
            Scatter(c.x,c.y,p.z+.6,(vx+other.vx)*.5,(vy+other.vy)*.5,s,int(std::min(4.,s*.16)),Scrap::Panel,tint);
            Scatter(c.x,c.y,p.z+.9,(vx+other.vx)*.5,(vy+other.vy)*.5,s*.7,int(std::min(10.,s*.3)),Scrap::Glass,0xbfe2ee);
            if(s>24.) Scatter(c.x,c.y,p.z+.5,other.vx,other.vy,s,1,Scrap::Wheel,0x15191e);
            if(s>16.) Scatter(c.x,c.y,p.z+.5,(vx+other.vx)*.5,(vy+other.vy)*.5,s,2,Scrap::Bar,0x30353b);
        }
    }
    if(s>21. && breath<=0.) { slow=.3; breath=3.5; }
}

void Crash::Players(Game& g,double dt)
{
    const int ride=g.active;
    if(ride==Foot || !g.present[ride]) return;
    const Pose& p=g.fleet[ride];
    const Model& model=g.Ride();
    Body2 me=Shape(g,ride);
    me.vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX;
    me.vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY;
    me.spin=g.Driving()?g.motion.yawRate+twist:twist;
    const bool over=Climbs(model),boat=model.kind==Kind::Boat,aloft=g.Aloft();
    // His own ride counts for more than it weighs: things fly, and he keeps going.
    me.mass*=1.6;
    bool leaning=false;
    const auto apart=[&](double nx,double ny,double depth) {
        // Ease out of an overlap instead of jumping, and never into a wall.
        const double d=std::min(depth,5.*dt);
        Pose& mine=g.fleet[ride];
        const Pose from=mine;
        if(!g.Hits(from,mine.x-nx*d,mine.y-ny*d,mine.z,g.Radius(g.active))) { mine.x-=nx*d; mine.y-=ny*d; }
        me.x=mine.x; me.y=mine.y;
    };
    // The loose one gives way out of an overlap. With a wall behind it he does, and this is false.
    const auto part=[&](Loose& l,const Contact& c) {
        Pose from;
        from.x=l.x; from.y=l.y;
        const double d=std::min(c.depth,5.*dt);
        if(g.Hits(from,l.x+c.nx*d,l.y+c.ny*d,l.z-l.halfH+.35,l.halfW)) { apart(c.nx,c.ny,c.depth); return false; }
        l.x+=c.nx*d; l.y+=c.ny*d;
        return true;
    };
    // Slowly against something that is loose already: he pushes it along. No bounce, no noise
    // of a crash at every step, and the two do not sink into each other.
    const auto lean=[&](int index,const Contact& c) {
        Loose& l=loose[index];
        if(l.right>=0.) { apart(c.nx,c.ny,c.depth); return; }
        Body2 other=ShapeOf(l);
        other.mass*=.4;             // or a kart would never get a car out of its way
        const double before=me.spin,s=Collide(me,other,c,0.);
        if(s>0.) {
            l.vx=other.vx; l.vy=other.vy; l.spin=std::clamp(other.spin,-1.6,1.6);
            Steer(g,me.vx,me.vy);
            if(g.Driving()) g.motion.yawRate+=std::clamp(me.spin-before,-.2,.2);
            else me.spin=twist=std::clamp(twist+std::clamp(me.spin-before,-.2,.2),-.8,.8);
            if(s>.8 && crunch<=0.) { crunch=.4; Say(Happening::Tap,c.x,c.y,p.z+.6,s,c.nx,c.ny,int(l.owner),true); }
        }
        l.rest=0.; l.age=.1;
        const bool gives=part(l,c);
        // Not quite in the middle: it slides off to that side, and the way is free again.
        const double off=(l.y-me.y)*c.nx-(l.x-me.x)*c.ny,aside=1.6*std::clamp(off,-1.,1.)*dt;
        Pose from;
        from.x=l.x; from.y=l.y;
        if(std::abs(off)>.25 && !g.Hits(from,l.x-c.ny*aside,l.y+c.nx*aside,l.z-l.halfH+.35,l.halfW)) { l.x-=c.ny*aside; l.y+=c.nx*aside; }
        // Jammed against a wall or another car: he swings clear of it, just as of a wall.
        if(s<=0. || std::abs(p.speed)>1.) return;
        stuck=std::min(1.,std::max(stuck,dt)+(gives?2.5:3.)*dt);     // Step takes two of these back
        if(stuck<.35) return;
        if(clearing==0.) {
            double best=-1e9;
            for(double way:{1.,-1.}) {
                double room=0.;
                while(room<8. && !g.Obstructed(p.x-c.ny*way*(room+1.),p.y+c.nx*way*(room+1.),p.z+.3,g.Radius(g.active)*.8)) room+=1.;
                const double score=room-way*off*2.;
                if(score>best) { best=score; clearing=way; }
            }
        }
        const double steer=g.motion.steering;
        if(std::abs(steer)>.25) clearing=(steer<0.)==(p.speed<0.)?1.:-1.;
        if(g.Driving()) { g.motion.yawRate+=(clearing*1.5-g.motion.yawRate)*(1.-std::exp(-dt*60.)); g.motion.chassis.swung=.15; }
        else twist+=(clearing*1.3-twist)*(1.-std::exp(-dt*30.));
    };
    // Returns false when the ride itself is gone.
    const auto meet=[&](const Body2& other,Owner owner,int id) {
        Contact c;
        if(!Touching(me,other,c)) return true;
        const double s=(me.vx-other.vx)*c.nx+(me.vy-other.vy)*c.ny;
        if(aloft && g.airborne && s>RamLimit && !g.blokken.Zacht(g)) { Boom(g); return false; }
        if(over && owner!=Owner::Extra && other.high<2.) {
            // Big wheels: up and over, and the springs underneath give way.
            const int i=Throw(g,owner,id,true);
            if(loose[i].flat<.5) {
                Say(Happening::Crunch,c.x,c.y,p.z+.7,std::max(9.,s*.6),c.nx,c.ny,int(owner),true);
                Scatter(c.x,c.y,p.z+.9,me.vx*.3,me.vy*.3,9.,8,Scrap::Glass,0xbfe2ee);
                ++hits;
            }
            loose[i].flat=1.;
            loose[i].vx=loose[i].vy=loose[i].spin=0.; loose[i].rest=0.;
            return true;
        }
        if(s<=0.) { apart(c.nx,c.ny,c.depth); return true; }
        leaning=true;
        if(s<Tap && press<.45) {
            // A light tap: the other rolls on a little, and lets him know.
            Body2 hit=other;
            Collide(me,hit,c,.1);
            Steer(g,me.vx,me.vy);
            if(owner==Owner::Driver) {
                const double along=hit.vx*std::cos(other.yaw)+hit.vy*std::sin(other.yaw)-
                                   other.vx*std::cos(other.yaw)-other.vy*std::sin(other.yaw);
                const double aside=hit.vy*std::cos(other.yaw)-hit.vx*std::sin(other.yaw);
                roads->Nudge(id,along,aside*.16);
            }
            if(crunch<=0. && s>.8) {
                crunch=.25;
                Say(Happening::Tap,c.x,c.y,p.z+.6,s,c.nx,c.ny,int(owner),true);
            }
            if(honk<=0. && owner==Owner::Driver && s>.6) { honk=1.6; Say(Happening::Honk,other.x,other.y,other.z+1.,1.,0.,0.,id); }
            apart(c.nx,c.ny,c.depth);
            return true;
        }
        const int hit=Throw(g,owner,id,true);
        if(s<Tap) { loose[hit].grounded=true; lean(hit,c); }
        else Strike(g,me,hit,c);
        return g.active==ride;
    };
    const double near=me.halfL+8.;
    if(roads && !boat) for(int i:close) {
        const Driver& car=roads->Cars()[i];
        if(car.loose || std::abs(car.p.x-p.x)>near || std::abs(car.p.y-p.y)>near) continue;
        if(!meet(ShapeOf(car),Owner::Driver,i)) return;
    }
    for(int i=0;i<int(extras.size());i++) {
        const Extra& e=extras[i];
        if(!e.on || e.gone || std::abs(e.p.x-p.x)>near || std::abs(e.p.y-p.y)>near) continue;
        Body2 b;
        b.x=e.p.x; b.y=e.p.y; b.z=e.p.z; b.yaw=e.p.yaw; b.halfL=e.halfL; b.halfW=e.halfW; b.mass=e.mass;
        b.vx=e.p.speed*std::cos(e.p.yaw); b.vy=e.p.speed*std::sin(e.p.yaw);
        if(e.mass>50.) {
            // A lorry at its work stands like a house: nobody throws it over.
            Contact c;
            if(!Touching(me,b,c)) continue;
            const double s=(me.vx-b.vx)*c.nx+(me.vy-b.vy)*c.ny;
            if(s>0.) {
                const double vx=me.vx,vy=me.vy;
                Collide(me,b,c,.25);
                Steer(g,me.vx,me.vy);
                twist=std::clamp(me.spin,-1.5,1.5);
                Hurt(g,std::hypot(me.vx-vx,me.vy-vy)*.5);
                if(s>.8) Say(s>Tap?Happening::Crunch:Happening::Tap,c.x,c.y,p.z+.9,s,c.nx,c.ny,int(Owner::Extra),true);
            }
            apart(c.nx,c.ny,c.depth);
            continue;
        }
        if(!meet(b,Owner::Extra,i)) return;
    }
    for(int v=1;v<VehicleCount;v++) {
        if(v==ride || !g.present[v] || std::abs(g.fleet[v].x-p.x)>near+18. || std::abs(g.fleet[v].y-p.y)>near+18.) continue;
        bool flying=false;
        for(const Loose& l:loose) flying|=l.owner==Owner::Ride && l.id==v;
        if(flying || (g.KindOf(Vehicle(v))==Kind::Boat)!=boat) continue;
        if(!meet(Shape(g,v),Owner::Ride,v)) return;
    }
    for(int i=0;i<int(loose.size());i++) {
        const Loose& l=loose[i];
        if(std::abs(l.x-p.x)>near || std::abs(l.y-p.y)>near) continue;
        if(l.age<.1) {
            // Just hit, and not hit again at once. But he does not drive into it either.
            Contact c;
            if(!over && l.right<0. && Touching(me,ShapeOf(l),c)) part(loose[i],c);
            continue;
        }
        if(l.flat>.5 && over) {
            Contact c;
            if(Touching(me,ShapeOf(l),c)) loose[i].flat=1.;
            continue;
        }
        Contact c;
        if(!Touching(me,ShapeOf(l),c)) continue;
        const double s=(me.vx-l.vx)*c.nx+(me.vy-l.vy)*c.ny;
        if(l.grounded && !over && s<Tap) lean(i,c);
        else if(s>.3) Strike(g,me,i,c);
        else apart(c.nx,c.ny,c.depth);
        if(g.active!=ride) return;
    }
    // Ships follow their own course whatever happens. Ramming one hard ends in a bang.
    for(const Body2& ship:ships) {
        Contact c;
        if(!Touching(me,ship,c)) continue;
        const double s=(me.vx-ship.vx)*c.nx+(me.vy-ship.vy)*c.ny;
        if(s>std::max(BoatLimit,1.05*model.drive.top)) { Boom(g); return; }
        if(s<=0.) { apart(c.nx,c.ny,c.depth); continue; }
        Body2 hull=ship;
        hull.mass=200.;
        const double vx=me.vx,vy=me.vy;
        Collide(me,hull,c,.4);
        Steer(g,me.vx,me.vy);
        twist=std::clamp(me.spin,-1.5,1.5);
        Hurt(g,std::hypot(me.vx-vx,me.vy-vy));
        Say(s>Tap?Happening::Crunch:Happening::Tap,c.x,c.y,.9,s,c.nx,c.ny,int(Owner::Extra),true);
        if(honk<=0.) { honk=2.5; Say(Happening::Honk,ship.x,ship.y,2.,2.); }
        apart(c.nx,c.ny,c.depth);
    }
    press=leaning?press+dt:std::max(0.,press-dt*2.);
}

// ---- Everything with weight. What hits what is in IslandBody.cpp; here is who they are, what he feels of it and what it sounds like.

// The shape of a vehicle that came loose: the bodywork, and the roof on top of it, so that it rolls over as a car does.
void Crash::Embody(Game& g,Loose& l,double dt)
{
    auto& all=g.bodies.bodies;
    const double now[12]={l.x,l.y,l.z,l.vx,l.vy,l.vz,l.yaw,l.pitch,l.bank,l.spin,l.tip,l.tumble};
    const bool hull=l.owner==Owner::Ride && g.KindOf(Vehicle(l.id))==Kind::Boat;
    const bool fresh=l.body<0;
    if(fresh) {
        const bool tall=l.halfH>1.1 || hull;
        // The weight of a car lies low, and a boat lies in the water up to there.
        const double low=hull?.6:.22*l.halfH;
        body::Form under=body::BoxForm({l.halfL,l.halfW,l.halfH},{0.,0.,hull?0.:low}),roof;
        if(!tall) {
            under=body::BoxForm({l.halfL,l.halfW,l.halfH*.58},{0.,0.,low-l.halfH*.42});
            roof=body::BoxForm({l.halfL*.5,l.halfW*.82,l.halfH*.42},{-l.halfL*.08,0.,low+l.halfH*.58});
        }
        l.body=g.bodies.Add(body::Tag::Wreck,int(l.owner)*1000+l.id,under,l.mass,{l.x,l.y,l.z},body::Attitude(l.yaw,l.pitch,l.bank));
        if(!tall) g.bodies.Join(l.body,roof,l.mass);
        body::Body& b=all[size_t(l.body)];
        b.friction=.5; b.bounce=.2; b.roll=.01; b.drag=.002;
        b.sink=hull?(.6-Afloat)/(2.*l.halfH):0.;
        b.touched=true;
        b.x=b.x-b.R.c*low;
        b.v={l.vx,l.vy,l.vz};
        b.w=b.R.a*-l.tumble-b.R.b*l.tip+body::Vec{0.,0.,l.spin};
        g.bodies.Moved(l.body);
        g.bodies.Wake(l.body);
        hulks.push_back(l.body);
        std::copy(now,now+12,l.seen);
        return;
    }
    body::Body& b=all[size_t(l.body)];
    l.leant=l.age==.1 && l.rest==0. && g.active!=Foot?std::min(1.,l.leant+5.*dt):std::max(0.,l.leant-dt);
    if(l.leant>.15) {
        // Leaned on: nobody holds the brake. With something behind it, it slides off to the side, as a thing does that is
        // not pushed exactly in the middle.
        b.friction=.05;
        const Pose& p=g.fleet[g.active];
        const double way=p.speed<0.?-1.:1.,tx=-std::sin(p.yaw)*way,ty=std::cos(p.yaw)*way;
        const double side=(l.x-p.x)*tx+(l.y-p.y)*ty<0.?-1.:1.,slides=(b.v.x*tx+b.v.y*ty)*side;
        if(slides<2.4 && std::hypot(b.v.x,b.v.y)<3.) { b.v.x+=tx*side*44.*dt; b.v.y+=ty*side*44.*dt; g.bodies.Wake(l.body); }
    }
    if(std::equal(now,now+12,l.seen)) return;
    const auto off=[&](int k) { return now[k]-l.seen[k]; };
    b.x+={off(0),off(1),off(2)};
    b.v+={off(3),off(4),off(5)};
    if(off(6)!=0. || off(7)!=0. || off(8)!=0.) { b.q=body::Attitude(l.yaw,l.pitch,l.bank); b.Refresh(); }
    b.w+=b.R.a*-off(11)-b.R.b*off(10)+body::Vec{0.,0.,off(9)};
    if(const double w=body::Size(b.w);w>11.) b.w=b.w*(11./w);
    b.touched=true;
    g.bodies.Moved(l.body);
    if(std::abs(off(3))+std::abs(off(4))+std::abs(off(5))+std::abs(off(9))+std::abs(off(10))+std::abs(off(11))>.05 || std::abs(off(0))+std::abs(off(1))>.02) g.bodies.Wake(l.body);
    std::copy(now,now+12,l.seen);
}

void Crash::Report(Game& g,Loose& l)
{
    const body::Body& b=g.bodies.bodies[size_t(l.body)];
    const bool hull=l.owner==Owner::Ride && g.KindOf(Vehicle(l.id))==Kind::Boat;
    const double ahead=b.awake?beat:0.,low=hull?.6:.22*l.halfH;
    const body::Quat q=ahead>0.?body::Spun(b.q,b.w*ahead):b.q;
    const body::Mat R=body::Frame(q);
    const body::Vec at=b.x+b.v*ahead+R.c*low;
    l.x=at.x; l.y=at.y; l.z=at.z;
    l.vx=b.v.x; l.vy=b.v.y; l.vz=b.v.z;
    body::Angles(q,l.yaw,l.pitch,l.bank);
    l.spin=b.w.z; l.tip=-body::Dot(b.w,R.b); l.tumble=-body::Dot(b.w,R.a);
    const double now[12]={l.x,l.y,l.z,l.vx,l.vy,l.vz,l.yaw,l.pitch,l.bank,l.spin,l.tip,l.tumble};
    std::copy(now,now+12,l.seen);
}

// What it does besides moving: coming to rest, and getting back on the wheels. True when it is done.
bool Crash::Settle(Game& g,Loose& l,double dt)
{
    // What it mows down becomes a loose body too, and then the whole row of bodies may move in memory: first that, then hold on to its own.
    const double pace=std::hypot(g.bodies.bodies[size_t(l.body)].v.x,g.bodies.bodies[size_t(l.body)].v.y);
    if(l.right<0. && pace>7.) {
        Body2 low=ShapeOf(l);
        const double lost2=Mow(g,low,false);
        if(lost2>0.) { const double keep=l.mass/(l.mass+lost2); body::Body& still=g.bodies.bodies[size_t(l.body)]; still.v.x*=keep; still.v.y*=keep; }
    }
    body::Body& b=g.bodies.bodies[size_t(l.body)];
    const bool hull=l.owner==Owner::Ride && g.KindOf(Vehicle(l.id))==Kind::Boat;
    l.age+=dt;
    l.smoke=std::max(0.,l.smoke-dt);
    l.grounded=b.grounded || (hull && b.afloat);
    const double lean=b.R.c.z;
    b.friction=std::min(.5,b.friction+dt*.5);
    if(l.right>=0.) {
        // A hop and a half turn, and it stands on its wheels again. Nobody lifts it: it jumps, and turns in the air.
        constexpr double turning=.56;
        if(l.right==0.) {
            b.v.x*=.2; b.v.y*=.2; b.v.z=4.9+.7*l.tries;
            g.bodies.Wake(l.body);
        }
        l.right+=dt;
        body::Vec axis=body::Cross(b.R.c,{0.,0.,1.});
        if(body::Size(axis)<.25 && lean<0.) axis=b.R.a;
        const double angle=std::acos(std::clamp(lean,-1.,1.));
        b.w=body::Unit(axis)*std::min(9.,angle/std::max(.07,turning-l.right));
        if(l.right<.3 || (!b.grounded && l.right<1.2)) return false;
        l.right=-1.; b.w={};
        if(lean>.8) { l.rest=1.6; l.flat=0.; l.tries=0; }
        else { l.rest=0.; if(++l.tries>3) return true; }
        return false;
    }
    if(hull) {
        // The shore is soft, and pushes it back onto the water.
        if(Terrain(b.x.x,b.x.y)>-.7) {
            const double sx=Terrain(b.x.x+2.,b.x.y)-Terrain(b.x.x-2.,b.x.y),sy=Terrain(b.x.x,b.x.y+2.)-Terrain(b.x.x,b.x.y-2.),rise=std::hypot(sx,sy);
            if(rise>.01 && b.v.x*sx+b.v.y*sy>-1.5*rise) { b.v.x-=sx/rise*14.*dt; b.v.y-=sy/rise*14.*dt; }
        }
        l.rest=pace<.6?l.rest+dt:0.;
        return l.rest>1. || l.age>30.;
    }
    if(b.afloat && g.basins.empty()==false && b.grounded) l.rest+=0.;       // a pool is shallow: it just stands in it
    else if(b.afloat && b.x.z<.5) {
        // Into the water: a splash, some bubbles, and it is fetched out of sight.
        if(!l.wet) { l.wet=true; l.rest=0.; Say(Happening::Splash,l.x,l.y,.1,std::max(6.,pace)); }
        l.rest+=dt;
        return l.rest>1.8;
    }
    const bool upright=lean>.8;
    // At first it rolls on. Then whoever sits in it finds the brake.
    b.wheels=l.age<.8 && b.friction>.4;
    if(!upright && b.grounded && scrape<=0. && pace>5.) { scrape=.03; Say(Happening::Scrape,l.x,l.y,l.z-l.halfH+.1,pace,-b.v.x/pace,-b.v.y/pace); }
    const bool calm=!b.awake || (b.grounded && pace<.5 && body::Size(b.w)<.35);
    l.rest=calm?l.rest+dt:0.;
    if(l.z<-30.) return true;
    const bool hidden=Unseen(l.x,l.y);
    if(l.owner==Owner::Ride) {
        if(l.rest<=1.2) return false;
        if(!upright) { l.right=0.; return false; }
        // It came to rest with its tail or its rotor in a hedge, which its body does not feel: it rolls out of that again, before he gets in.
        double ox=0.,oy=0.,gone=0.; const Pose at=l.Shown();
        if(l.age<40. && Buried(g,Vehicle(l.id),at)>.05 && Aside(g,Vehicle(l.id),at,4.,ox,oy,gone)) {
            const double off=std::min(6.,std::sqrt(10.*(gone+.15)));
            b.v.x=ox*off; b.v.y=oy*off; b.friction=0.; l.rest=0.;
            g.bodies.Wake(l.body);
            return false;
        }
        return true;
    }
    if(hidden && l.rest>1.5) return true;
    if(l.rest>2.4 && (!upright || l.flat>.05)) { l.right=0.; return false; }
    return l.rest>9. || l.age>45.;
}

// Whoever goes his own way, as a body among the loose things: he himself and his ride with their real weight, so that they feel
// what they push, and traffic, parked rides and trains, which go on whatever happens.
void Crash::Movers(Game& g)
{
    auto& world=g.bodies;
    for(Mover& m:movers) m.seen=false;
    const auto put=[&](body::Tag tag,int id,const body::Form& form,double mass,double middle,const Pose& at,double vx,double vy,double vz) {
        Mover* m=nullptr;
        for(Mover& o:movers) if(o.tag==tag && o.id==id) { m=&o; break; }
        if(!m) {
            movers.push_back({tag,id,world.Add(tag,id,form,mass,{at.x,at.y,at.z+middle}),at.yaw,0.,{},true});
            m=&movers.back();
            body::Body& b=world.bodies[size_t(m->body)];
            b.mover=true; b.friction=tag==body::Tag::Him?.35:.45; b.bounce=.15;
            if(mass>0.) b.invI={0.,0.,b.invI.z};         // it only turns about its upright axis: the rest is for its springs
        }
        body::Body& b=world.bodies[size_t(m->body)];
        m->turn=std::clamp(Wrap(at.yaw-m->yaw)/std::max(body::Beat,1.e-4),-6.,6.);
        m->yaw=at.yaw; m->seen=true; m->v={vx,vy,vz};
        b.v=m->v; b.w={0.,0.,m->turn};
        const body::Quat q=body::Attitude(at.yaw,at.pitch,at.bank);
        b.Place(body::Vec{at.x,at.y,at.z}+body::Frame(q).c*middle-b.v*beat,q);
    };
    const auto box=[&](body::Tag tag,int id,const Body2& s,const Pose& at,double below,double mass,double vx,double vy,double vz) {
        const double half=std::max(.2,(s.high-below)*.5);
        put(tag,id,body::BoxForm({s.halfL,s.halfW,half}),mass,s.z-at.z+below+half,at,vx,vy,vz);
    };
    const Pose& p=g.Player();
    if(g.active==Foot) {
        if(g.splashTimer<=0. && !g.Hauled() && world.Busy(p.x,p.y,2.5))
            put(body::Tag::Him,0,body::LatheForm({{.2,-.7},{.3,-.5},{.3,.4},{.15,.7}}),.1,1.,p,
                p.speed*std::cos(p.yaw)+kickX,p.speed*std::sin(p.yaw)+kickY,g.airborne?p.vz:0.);
    } else if(g.present[g.active] && lost!=g.active && !g.Hauled()) {
        const Body2 s=Shape(g,g.active);
        if(world.Busy(p.x,p.y,s.halfL+2.+std::abs(p.speed)*.03)) {
            const double way=p.yaw-g.motion.slip;
            box(body::Tag::Ride,g.active,s,p,Climbs(g.Ride())?.75:.2,s.mass,p.speed*std::cos(way)+kickX,p.speed*std::sin(way)+kickY,g.airborne || g.Aloft()?p.vz:0.);
        }
    }
    if(Dieren::Duw q; g.dieren.Duwt(q) && world.Busy(q.x,q.y,q.halfL+2.)) { Pose at; at.x=q.x; at.y=q.y; at.z=q.z; at.yaw=q.yaw; put(body::Tag::Parked,1200,body::BoxForm({q.halfL,q.halfW,q.half}),0.,q.half+.1,at,q.vx,q.vy,0.); }      // the animal he rides
    if(roads) for(int i:close) {
        const Driver& c=roads->Cars()[size_t(i)];
        if(c.loose || !world.Busy(c.p.x,c.p.y,4.5)) continue;
        const Body2 s=ShapeOf(c);
        box(body::Tag::Traffic,i,s,c.p,.2,0.,s.vx,s.vy,0.);
    }
    for(int v=1;v<VehicleCount;v++) {
        if(v==g.active || v==lost || !g.present[size_t(v)]) continue;
        const Pose& q=g.fleet[size_t(v)];
        if(std::abs(q.x-p.x)+std::abs(q.y-p.y)>260.) continue;
        bool flying=false;
        for(const Loose& l:loose) flying|=l.owner==Owner::Ride && l.id==v;
        if(flying) continue;
        const Body2 s=Shape(g,v);
        if(world.Busy(q.x,q.y,s.halfL+.5)) box(body::Tag::Parked,v,s,q,.2,0.,0.,0.,0.);
    }
    for(int i=0;i<int(extras.size());i++) {
        const Extra& e=extras[size_t(i)];
        if(!e.on || e.gone || !world.Busy(e.p.x,e.p.y,4.5)) continue;
        put(body::Tag::Parked,1000+i,body::BoxForm({e.halfL,e.halfW,.62}),0.,.82,e.p,e.p.speed*std::cos(e.p.yaw),e.p.speed*std::sin(e.p.yaw),e.p.vz);
    }
    // The cart behind the tractor.
    if(const auto& c=g.yards.cart; c.on && world.Busy(c.x,c.y,4.))
        put(body::Tag::Parked,1100,body::BoxForm({2.55,1.14,.2}),0.,.82,{c.x,c.y,g.fleet[size_t(std::max(1,g.yards.arm.ride))].z,c.yaw},c.speed*std::cos(c.yaw),c.speed*std::sin(c.yaw),0.);
    // The wagons behind a ride of round six: they push over what stands beside a bend.
    for(int v=Garage;v<VehicleCount;v++) {
        const Pose& q=g.fleet[size_t(v)]; wagen::Slab behind[wagen::MostWagons];
        if(!g.present[size_t(v)] || !g.Ride(Vehicle(v)).wagen || std::abs(q.x-p.x)+std::abs(q.y-p.y)>260.) continue;
        for(int i=0,n=wagen::Behind(g,v,behind);i<n;i++) {
            const wagen::Slab& w=behind[i];
            if(!world.Busy(w.x,w.y,w.halfL+1.)) continue;
            Pose at; at.x=w.x; at.y=w.y; at.z=w.z; at.yaw=w.yaw;
            const double pace=v==int(g.active)?p.speed*std::cos(p.yaw-w.yaw):0.;
            put(body::Tag::Parked,1200+v*wagen::MostWagons+i,body::BoxForm({w.halfL,w.halfW,(w.high-.25)*.5}),0.,(w.high+.25)*.5,at,pace*std::cos(w.yaw),pace*std::sin(w.yaw),0.);
        }
    }
    for(int t=0;t<int(g.rail.trains.size());t++) {
        const Train& train=g.rail.trains[size_t(t)];
        const RailPoint front=RailAt(train.s);
        if(std::abs(front.x-p.x)+std::abs(front.y-p.y)>260.+train.Length()) continue;
        for(int k=0;k<=train.cars;k++) {
            const Pose c=g.rail.CarPose(t,k);
            const double half=(k?train.Car():train.Engine())*.5;
            if(!world.Busy(c.x,c.y,half)) continue;
            put(body::Tag::Train,t*16+k,body::BoxForm({half,Rail::Body,1.75}),0.,.95,c,train.speed*std::cos(c.yaw),train.speed*std::sin(c.yaw),0.);
        }
    }
    for(size_t i=0;i<movers.size();) {
        if(movers[i].seen) { ++i; continue; }
        const body::Body was=world.bodies[size_t(movers[i].body)];
        world.Drop(movers[i].body);
        if(was.tag==body::Tag::Parked) world.WakeNear(was.x,was.reach);          // what leaned against it
        movers[i]=movers.back(); movers.pop_back();
    }
    if(g.active!=Foot || g.airborne || g.swim) return;
    // The weight of his feet, on whatever he stands on.
    int under=-1;
    const double top=world.Top(p.x,p.y,p.z,&under,.1);
    if(under<0 || std::abs(top-p.z)>.15) return;
    body::Body& b=world.bodies[size_t(under)];
    if(!b.awake && std::hypot(p.x-footX,p.y-footY)>.12) { world.Wake(under); footX=p.x; footY=p.y; }
    if(b.awake && b.inv>0.) { b.Push({p.x,p.y,top},{0.,0.,-.06*body::Gravity*body::Beat}); b.touched=true; }
}

// Can he walk away from here, some way or other, without going through anything that is loose?
bool Crash::Open(const Game& g) const
{
    const Pose& p=g.Player();
    const auto& world=g.bodies;
    for(int k=0;k<12;k++) {
        const double a=p.yaw+k*.5235987756,cx=std::cos(a),cy=std::sin(a);
        bool clear=true;
        for(double d=.5;d<3.2 && clear;d+=.45) {
            const double x=p.x+cx*d,y=p.y+cy*d;
            clear=!g.Hits(p,x,y,p.z,g.Radius(Foot)) && std::abs(g.Floor(x,y,p.z+.6)-p.z)<.8;
            if(clear) world.Near(x,y,2.,[&](int i) {
                const body::Body& b=world.bodies[size_t(i)];
                if(b.mover || b.ghost>0. || b.inv<=0. || b.x.z-b.reach>p.z+1.7 || b.x.z+b.reach<p.z+.4) return;
                const body::Vec at=b.R.Back({x-b.x.x,y-b.x.y,std::clamp(b.x.z,p.z+.4,p.z+1.7)-b.x.z});
                const body::Form& f=b.form[0];
                double gap=std::sqrt(body::Dot(at,at))-b.reach*.8;
                if(f.type==body::Form::Box) {
                    const double u=std::max(0.,std::abs(at.x-f.off.x)-f.half.x),v=std::max(0.,std::abs(at.y-f.off.y)-f.half.y),w=std::max(0.,std::abs(at.z-f.off.z)-f.half.z);
                    gap=std::sqrt(u*u+v*v+w*w);
                }
                clear&=gap>.28;
            });
        }
        if(clear) return true;
    }
    return false;
}

// And what they felt of it.
void Crash::Pushes(Game& g)
{
    auto& world=g.bodies;
    Pose& p=g.fleet[g.active];
    const double hx=std::cos(p.yaw),hy=std::sin(p.yaw);
    double lean=0.,blocked=-1.;
    const auto give=[&](double far,double seconds) {
        // It will not move and he cannot get past: then he goes through it. Never trapped by something that is loose.
        world.Near(p.x,p.y,far+2.,[&](int k) {
            body::Body& b=world.bodies[size_t(k)];
            if(b.mover || b.inv<=0. || b.mass>2.5 || std::hypot(b.x.x-p.x,b.x.y-p.y)>far+b.reach) return;
            if(g.active==Foot && b.tag==body::Tag::Toy && g.props[size_t(b.id)].kind==Toy::Plank) return;      // he can walk round a seesaw
            b.ghost=seconds;
        });
    };
    for(const Mover& m:movers) {
        if(m.tag!=body::Tag::Him && m.tag!=body::Tag::Ride) continue;
        const body::Body& b=world.bodies[size_t(m.body)];
        const body::Vec dv=b.v-m.v;
        const double flat=std::hypot(dv.x,dv.y),along=dv.x*hx+dv.y*hy;
        if(m.tag==body::Tag::Him) {
            lean=b.mass*flat/body::Beat;
            const double pace=std::hypot(b.v.x,b.v.y);
            if(pace<.8) blocked=-.2;                               // between two touches he is no further
            if(flat<1.e-5) break;
            const double nx=p.x+dv.x*body::Beat,ny=p.y+dv.y*body::Beat;
            if(!g.Hits(p,nx,ny,p.z,g.Radius(Foot))) { p.x=nx; p.y=ny; }
            if(along<0.) p.speed=std::max(0.,p.speed+along);
            if(lean>=.8) blocked=pace<.2?1.:pace<.8?.6:-1.;         // standing still, or hardly getting on
            break;
        }
        const double jx=dv.x*b.mass,jy=dv.y*b.mass,turn=b.invI.z>0.?(b.w.z-m.turn)/b.invI.z:0.;
        if(flat<1.e-6) break;
        // Along the nose it takes speed, sideways and round it goes to the springs and the tyres.
        const double was=p.speed;
        p.speed+=along;
        if(was*p.speed<0.) p.speed*=.3;
        const double sx=jx-hx*along*b.mass,sy=jy-hy*along*b.mass,size=sx*sx+sy*sy;
        if(size>1.e-8) {
            const double reach=std::clamp(turn/std::sqrt(size),-3.,3.)/std::sqrt(size);
            g.Jolt(p.x+sy*reach,p.y-sx*reach,p.z+.5,sx,sy,0.);
        }
        if(flat>.6) g.motion.springSpeed=std::max(g.motion.springSpeed,std::min(1.,flat*.12));
        blocked=std::hypot(m.v.x,m.v.y)<1.2 && flat>.03?1.:-1.;
        break;
    }
    g.shoving+=(lean-g.shoving)*(1.-std::exp(-body::Beat*6.));
    jam=blocked>0.?jam+blocked*body::Beat:std::max(0.,jam+2.*blocked*body::Beat);
    if(g.active==Foot && jam>.2) {
        // It does not budge: he puts his shoulder under it, harder and harder, and what stands high goes over.
        std::array<int,4> load{};
        size_t n=0;
        world.Near(p.x,p.y,2.,[&](int k) {
            const body::Body& b=world.bodies[size_t(k)];
            if(n==load.size() || b.mover || b.inv<=0. || b.tag!=body::Tag::Toy || b.ghost>0. || std::abs(b.x.z-p.z-1.5)>b.reach*.7) return;
            if(g.props[size_t(b.id)].kind==Toy::Plank) return;
            const double dx=b.x.x-p.x,dy=b.x.y-p.y,front=dx*hx+dy*hy,aside=std::abs(dx*hy-dy*hx);
            if(front>.2 && front<b.reach+.45 && aside<b.reach*.7+.2) load[n++]=k;
        });
        const double push=5.*std::min(1.,(jam-.2)/.4)*body::Beat/double(std::max<size_t>(n,1));
        for(size_t i=0;i<n;i++) {
            world.Wake(load[i]);
            body::Body& b=world.bodies[size_t(load[i])];
            b.Push({b.x.x,b.x.y,p.z+1.5},{hx*push,hy*push,0.});
            b.touched=true;
        }
        // And what stands on the ground before him slides: he is strong when he really wants to.
        if(jam>.35) world.Near(p.x,p.y,2.,[&](int k) {
            body::Body& b=world.bodies[size_t(k)];
            if(b.mover || b.inv<=0. || b.tag!=body::Tag::Toy || b.ghost>0. || b.mass>2.5 || b.x.z>p.z+1.2 || b.x.z+b.reach<p.z+.3) return;
            if(g.props[size_t(b.id)].kind==Toy::Plank) return;
            const double dx=b.x.x-p.x,dy=b.x.y-p.y,front=dx*hx+dy*hy,aside=std::abs(dx*hy-dy*hx);
            if(front<.2 || front>b.reach+.45 || aside>b.reach*.7+.2 || b.v.x*hx+b.v.y*hy>2.) return;
            world.Wake(k);
            b.Push(b.x,{hx*9.*body::Beat,hy*9.*body::Beat,0.});
            b.touched=true;
        });
        // Still there: a good heave, and all that stands before him hops out of his way, and another one. Only when there is
        // no way round it either, or it takes too long, he slips through it.
        if(jam>1. && (heaves<2 || (heaves<9 && Open(g)))) {
            world.Near(p.x,p.y,2.5,[&](int k) {
                body::Body& b=world.bodies[size_t(k)];
                if(b.mover || b.inv<=0. || b.tag!=body::Tag::Toy || b.ghost>0. || b.mass>2.5 || b.x.z>p.z+3.5 || b.x.z+b.reach<p.z+.3) return;
                if(g.props[size_t(b.id)].kind==Toy::Plank) return;
                const double dx=b.x.x-p.x,dy=b.x.y-p.y,front=dx*hx+dy*hy,aside=dy*hx-dx*hy;
                if(front<0. || front>b.reach+.6 || std::abs(aside)>b.reach*.8+.3) return;
                world.Wake(k);
                const double way=aside<0.?-1.:1.;
                b.v+=body::Vec{hx*2.2-hy*way*1.1,hy*2.2+hx*way*1.1,2.4};
                b.w+=body::Vec{-hy,hx,0.}*1.6;
                b.touched=true;
            });
            ++heaves; jam=.5;
        }
    }
    if(jam<=0.) heaves=0;
    if(jam>1.1) { heaves=0; jam=0.; give(g.active==Foot?1.:g.Ride().length*.5+1.,1.8); }
    if(g.active!=Foot || p.speed<1.4) return;
    // A ball goes the way he runs, with a bit of air under it.
    world.Near(p.x,p.y,2.,[&](int k) {
        body::Body& b=world.bodies[size_t(k)];
        if(b.tag!=body::Tag::Toy || b.form[0].type!=body::Form::Ball || b.mass>.5 || b.ghost>0.) return;
        const double dx=b.x.x-p.x,dy=b.x.y-p.y,d=std::hypot(dx,dy),r=b.form[0].half.x;
        if(d>r+.42 || d<.05 || (dx*hx+dy*hy)<d*.35 || b.x.z-r>p.z+1.2 || b.x.z+r<p.z) return;
        if(b.v.x*hx+b.v.y*hy>p.speed*1.12) return;
        const double v=1.2+1.5*p.speed;
        world.Wake(k);
        b.v={hx*v*.9+dx/d*v*.1,hy*v*.9+dy/d*v*.1,std::max(b.v.z,p.speed<3.?.4:.4*p.speed)};
        b.w=body::Vec{-hy,hx,0.}*(v/r*.4);
        b.touched=true; b.bumped=.3;
        Say(Happening::Knock,b.x.x,b.x.y,b.x.z,4.+p.speed,hx,hy,3,true);
    });
}

// The noise of it, and barrels that go off.
void Crash::Knocks(Game& g)
{
    clatter=std::min(3.,clatter+body::Beat*9.);
    auto& world=g.bodies;
    for(size_t n=0;n<world.Live().size();n++) {
        body::Body& b=world.bodies[size_t(world.Live()[n])];
        if(b.bump<1.3) continue;
        const body::Body* by=b.bumper>=0?&world.bodies[size_t(b.bumper)]:nullptr;
        if(b.tag==body::Tag::Toy) {
            const Prop& toy=g.props[size_t(b.id)];
            if(toy.kind==Toy::Fuel && by && ((by->tag==body::Tag::Ride && b.bump>6.) || (by->tag==body::Tag::Wreck && b.bump>5.))) { Light(g,b.id,0.); continue; }
        }
        if(b.bumped>0.) continue;
        const bool mine=by && (by->tag==body::Tag::Ride || by->tag==body::Tag::Him);
        if(b.tag==body::Tag::Wreck) {
            if(b.bump<3.5) continue;
            b.bumped=.22;
            const int tint=b.id<1000?-1-b.id:b.id>=1000 && b.id<1000+VehicleCount?g.paint[size_t(b.id-1000)]:0x9aa3a8;
            if(b.bump>6.5) {
                Say(Happening::Crunch,b.x.x,b.x.y,b.x.z,b.bump*.75);
                Scatter(b.x.x,b.x.y,b.x.z,b.v.x,b.v.y,b.bump*.5,b.bump>10.?2:1,Scrap::Panel,tint);
            } else Say(Happening::Thump,b.x.x,b.x.y,b.x.z,b.bump);
            continue;
        }
        const double soft=mine?1.:b.mass<.002?2.5:1.7;
        if(b.bump<soft || clatter<1. || Unseen(b.x.x,b.x.y,90.)) continue;
        clatter-=1.; b.bumped=.2+.1*Chance();
        if(b.tag==body::Tag::Scenery) Say(Happening::Thump,b.x.x,b.x.y,b.x.z,b.bump*.9);
        else if(b.tag==body::Tag::Piece) { if(b.bump>5.) Say(Happening::Scatter,b.x.x,b.x.y,b.x.z,b.bump,0.,0.,b.id/1000); }
        else if(b.tag==body::Tag::Toy) Say(Happening::Knock,b.x.x,b.x.y,b.x.z,b.bump,0.,0.,ToyVoice(g.props[size_t(b.id)].kind),mine);
    }
}

void Crash::Bodies(Game& g,double dt)
{
    g.Unpack();
    auto& world=g.bodies;
    // Into traffic or something parked: that comes loose as well, a moment before they touch.
    for(int i=0;i<int(loose.size());i++) {
        Loose& l=loose[size_t(i)];
        if(std::hypot(l.vx,l.vy)<1.2 || l.right>=0. || l.wet || (l.owner==Owner::Ride && g.KindOf(Vehicle(l.id))==Kind::Boat)) continue;
        Body2 a=ShapeOf(l);
        const double soon=.1+1.5*std::hypot(l.vx,l.vy)*std::max(dt,body::Beat);
        a.halfL+=soon; a.halfW+=soon;
        const auto shove=[&](Body2 b,Owner owner,int id) {
            Contact c;
            if(!Touching(a,b,c)) return;
            const double s=(a.vx-b.vx)*c.nx+(a.vy-b.vy)*c.ny;
            if(s<=Tap || (l.vx*(b.x-l.x)+l.vy*(b.y-l.y))<=0.) return;
            if(const int slot=Throw(g,owner,id,false);slot>=0) { Loose& o=loose[size_t(slot)]; o.rest=0.; o.right=-1.; Say(Happening::Crunch,c.x,c.y,l.z,s,c.nx,c.ny); }
        };
        if(roads) for(int k:close) {
            const Driver& car=roads->Cars()[size_t(k)];
            if(car.loose || std::abs(car.p.x-l.x)>12. || std::abs(car.p.y-l.y)>12.) continue;
            shove(ShapeOf(car),Owner::Driver,k);
        }
        for(int v=Rally;v<VehicleCount;v++) {
            if(v==g.active || !g.present[size_t(v)] || std::abs(g.fleet[size_t(v)].x-l.x)>24. || std::abs(g.fleet[size_t(v)].y-l.y)>24.) continue;
            if(l.owner==Owner::Ride && l.id==v) continue;
            bool flying=false;
            for(const Loose& o:loose) flying|=o.owner==Owner::Ride && o.id==v;
            if(flying || g.KindOf(Vehicle(v))==Kind::Boat) continue;
            shove(Shape(g,v),Owner::Ride,v);
        }
    }
    for(Loose& l:loose) Embody(g,l,dt);
    // Whatever is no longer loose leaves its body behind.
    for(size_t k=0;k<hulks.size();) {
        bool used=false;
        for(const Loose& l:loose) used|=l.body==hulks[k];
        if(used) { ++k; continue; }
        world.Drop(hulks[k]);
        hulks[k]=hulks.back(); hulks.pop_back();
    }
    // Steps of one size, however many pictures there are: a tower falls the same way on every screen.
    beat+=dt;
    for(int n=0;n<12 && beat>=body::Beat-1.e-9;n++) {
        Movers(g);
        world.Step(g);
        beat-=body::Beat;
        Pushes(g);
        Knocks(g);
    }
    beat=std::clamp(beat,0.,body::Beat);
    for(int i=0;i<int(loose.size());) {
        const bool done=Settle(g,loose[size_t(i)],dt);
        Loose& l=loose[size_t(i)];
        Report(g,l);
        if(l.owner==Owner::Driver && roads) roads->Car(l.id).p=l.Shown();
        if(l.owner==Owner::Ride) { const Pose shown=l.Shown(); g.fleet[size_t(l.id)]=shown; g.fleet[size_t(l.id)].speed=0.; }
        if(done) {
            const bool stays=l.owner==Owner::Ride && !l.wet && l.tries<=3 && l.z>-20.;
            Release(g,l,!stays);
            loose.erase(loose.begin()+i);
            continue;
        }
        // On its wheels and calm: the driver toots and goes on his way.
        if(l.owner==Owner::Driver && roads && l.right<0. && l.rest>2.2 && l.flat<=.05 && std::cos(l.bank)>.95) {
            l.quiet-=dt;
            if(l.quiet<=0.) {
                l.quiet=.5;
                const int id=l.id;
                if(roads->Return(id)) {
                    Say(Happening::Honk,l.x,l.y,l.z,.5,0.,0.,id);
                    loose.erase(loose.begin()+i);
                    continue;
                }
            }
        }
        ++i;
    }
}

// The roof of a car under the monster truck, as a smooth bump.
double Crash::Hump(const Game& g,const Pose& p,double floor,bool wheel) const
{
    if(loose.empty() || !Climbs(g.Ride())) return floor;
    for(const Loose& l:loose) {
        if(l.flat<.5) continue;
        const double dx=p.x-l.x,dy=p.y-l.y,c=std::cos(l.yaw),s=std::sin(l.yaw);
        const double along=std::abs(dx*c+dy*s),across=std::abs(dy*c-dx*s);
        // His middle, and with it the camera, goes over a gentle hill. A big wheel really climbs the wing and the roof.
        if(wheel) {
            const double high=1.05*Mild((l.halfL+1.1-along)/1.7)*Mild((l.halfW+.8-across)/1.3);
            floor=std::max(floor,std::min(l.z-l.halfH+high,p.z+.55));
            continue;
        }
        const double h=1.05*Mild((l.halfL+2.6-along)/2.6)*Mild((l.halfW+2.8-across)/2.6);
        // A car that ends up right under him lifts him up. As a step it would be a wall all round him.
        floor=std::max(floor,std::min(l.z-l.halfH+h,p.z+std::min(.4,.04+.012*std::abs(p.speed))));
    }
    return floor;
}

// ---- Walls, the ground and the shore

namespace {
// Where a circle came against a turned block: the way out (nx, ny), and along which of its sides that is (tx, ty, half that side's
// length and where on it). From the side where it was: `prev` is the middle of the ride, for its nose may be half way through already.
struct Contacted {
    double nx=0.,ny=0.,tx=0.,ty=0.,half=0.,at=0.;
    Contacted(const Block& b,double x,double y,double ox,double oy,double px,double py) {
        double u,v,ou,ov,pu,pv;
        b.Own(x,y,u,v); b.Own(ox,oy,ou,ov); b.Own(px,py,pu,pv);
        // The nearest place on the outline, as seen from outside of it. Inside there is no such place.
        const auto from=[&](double a,double c,double& n,double& m) {
            n=a-std::clamp(a,-b.halfX,b.halfX); m=c-std::clamp(c,-b.halfY,b.halfY);
            const double size=std::hypot(n,m);
            if(size<1e-9) return false;
            n/=size; m/=size;
            return true;
        };
        double n=0.,m=0.,k=0.,l=0.;
        const bool now=from(u,v,n,m),then=from(ou,ov,k,l) || from(pu,pv,k,l);
        if(then && (!now || n*k+m*l<=0.)) { n=k; m=l; }
        else if(!now) { n=b.halfX-std::abs(u)<b.halfY-std::abs(v)?(u<0.?-1.:1.):0.; m=n==0.?(v<0.?-1.:1.):0.; }
        const bool side=std::abs(n)>std::abs(m);
        nx=n*b.turn.c-m*b.turn.s; ny=n*b.turn.s+m*b.turn.c;
        tx=side?-b.turn.s:b.turn.c; ty=side?b.turn.c:b.turn.s;
        half=side?b.halfY:b.halfX; at=side?v:u;
    }
};
// How much further the wall goes on past the end of this piece, in a row that may bend: along (tx, ty), with (nx, ny) out of it.
double Onward(const Squares& squares,const std::vector<Block>& walls,int piece,double tx,double ty,double nx,double ny,double z)
{
    double gone=0.;
    int before=-1;
    for(int n=0;n<24 && gone<14.;n++) {
        const Block& a=walls[size_t(piece)];
        const auto half=[](const Block& b,double x,double y) { return std::abs(x*b.turn.c+y*b.turn.s)*b.halfX+std::abs(y*b.turn.c-x*b.turn.s)*b.halfY; };
        const double l=half(a,tx,ty)+.05,w=std::max(0.,half(a,nx,ny)-.04),x=a.x+tx*l+nx*w,y=a.y+ty*l+ny*w;
        int next=-1;
        double sx=0.,sy=0.,most=.88;
        squares.Near(x,y,.1,[&](int i) {
            const Block& b=walls[size_t(i)];
            if(i==piece || i==before || !b.At(z) || (b.deck && b.top<=z+.55) || !b.Touches(x,y,.1)) return;
            for(int k=0;k<2;k++) {                     // whichever of its sides runs on in the same direction
                double ux=k?-b.turn.s:b.turn.c,uy=k?b.turn.c:b.turn.s,same=ux*tx+uy*ty;
                if(same<0.) { ux=-ux; uy=-uy; same=-same; }
                if(same>most) { most=same; next=i; sx=ux; sy=uy; }
            }
        });
        if(next<0) break;
        const double turn=nx*ty-ny*tx;                 // out of it stays on the same hand
        tx=sx; ty=sy; nx=turn>0.?ty:-ty; ny=turn>0.?-tx:tx;
        gone+=2.*half(walls[size_t(next)],tx,ty);
        before=piece; piece=next;
    }
    return gone;
}
}

bool Crash::Met(const Game& g,const Pose& prev,double radius)
{
    const Pose& p=g.fleet[g.active];
    const Model& m=g.Ride();
    nose=flank=0.; blunt=radius;
    if(g.Hits(prev,p.x,p.y,p.z,radius)) return true;
    // The middle is clear, but the bumper, the bow or the propeller may not be.
    if(g.Aloft() && !g.airborne) return false;
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),py=std::cos(prev.yaw),ps=std::sin(prev.yaw);
    if(const double reach=std::min(m.length*.5,20.)-radius*.6;reach>=.5) {
        const double way=p.speed<0.?-reach:reach;
        Pose from=prev;
        from.x+=way*py; from.y+=way*ps;
        if(g.Hits(from,p.x+way*cy,p.y+way*sy,p.z,radius*.6)) { nose=way; blunt=radius*.6; return true; }
    }
    // Nor its corners: with those he runs into something first when he comes at an angle.
    return !g.Aloft() && Bumper(g,prev);
}

bool Crash::Ledge(Game& g,const Pose& prev,double radius,double gas,double steer,double dt)
{
    nose=flank=0.; blunt=radius; ledge=true;
    const bool met=Bounce(g,prev,radius,gas,steer,dt);
    ledge=false;
    return met;
}

bool Crash::Bounce(Game& g,const Pose& prev,double radius,double gas,double steer,double dt)
{
    Pose& p=g.fleet[g.active];
    const bool flying=g.Aloft() && g.airborne;
    const double r=blunt;
    const double x=p.x+nose*std::cos(p.yaw)-flank*std::sin(p.yaw),y=p.y+nose*std::sin(p.yaw)+flank*std::cos(p.yaw);
    const double ox=prev.x+nose*std::cos(prev.yaw)-flank*std::sin(prev.yaw),oy=prev.y+nose*std::sin(prev.yaw)+flank*std::cos(prev.yaw);
    // Which side of which block: the one he was still clear of. The middle of the ride tells
    // on which side of a thin wall he is, for its nose may already be half way through.
    double nx=0.,ny=0.,sunk=0.;
    // The sides he is against, those of one long wall together: which way is out, which way it runs (tx, ty), and how far
    // to go to get past the end of it, back and forth along it. The pieces of a bend count as one wall, by how deep he is in each.
    struct Side { double nx,ny,tx,ty,deep,past[2]; int last[2]; };
    Side sides[4];
    int many=0;
    bool turned=false;
    const auto against=[&](int i,double ax,double ay,double tx,double ty,double deep,double rear,double forth) {
        for(int k=0;k<many;k++) {
            Side& s=sides[k];
            const double same=s.tx*tx+s.ty*ty;
            if(std::abs(same)<.9 && !(k==3 && many==4)) continue;
            if(same<0.) std::swap(rear,forth);
            if(rear>s.past[0]) { s.past[0]=rear; s.last[0]=i; }
            if(forth>s.past[1]) { s.past[1]=forth; s.last[1]=i; }
            const double facing=s.nx*ax+s.ny*ay;
            if(facing<0.) { s.nx=ax; s.ny=ay; s.deep=deep; }
            else if(s.nx!=ax || s.ny!=ay) {
                const double mx=s.nx*s.deep+ax*deep,my=s.ny*s.deep+ay*deep,size=std::hypot(mx,my);
                if(size>1e-9) { s.nx=mx/size; s.ny=my/size; }
                s.deep+=deep;
            } else s.deep+=deep;
            return;
        }
        if(many<4) sides[many++]={ax,ay,tx,ty,std::max(1e-6,deep),{std::max(0.,rear),std::max(0.,forth)},{i,i}};
    };
    const bool bumper=flank!=0.;
    if(bumper) {
        // Bumper has looked at that already, with the real outline.
        sunk=std::max(0.,struck.was);
        against(struck.wall,struck.nx,struck.ny,struck.tx,struck.ty,struck.deep,struck.past[0],struck.past[1]);
    } else if(!ledge) Walls(g.walls).Near(x,y,r,[&](int i) {        // (a step in the land is what stops him then, also with a wall beside it)
        const Block& b=g.walls[i];
        if(!b.At(p.z) || (b.deck && b.top<=p.z+.55)) return;
        if(b.turn.angle!=0.) {
            if(!b.Touches(x,y,r-1.e-7) || b.Leaves(ox,oy,x,y,r)) return;
            const Contacted at(b,x,y,ox,oy,prev.x,prev.y);
            sunk=std::max(sunk,r-b.Away(ox,oy));
            turned=true;
            against(i,at.nx,at.ny,at.tx,at.ty,r-b.Away(x,y),at.at+at.half+r,at.half+r-at.at);
            return;
        }
        const double ax=b.halfX+r-std::abs(x-b.x),ay=b.halfY+r-std::abs(y-b.y);
        if(ax<=0. || ay<=0.) return;
        const double bx=b.halfX+r-std::abs(ox-b.x),by=b.halfY+r-std::abs(oy-b.y);
        if(b.Leaves(ox,oy,x,y,r)) return;
        const bool side=bx<=0. && by>0.?true:by<=0. && bx>0.?false:ax<ay;
        if(bx>0. && by>0.) sunk=std::max(sunk,side?bx:by);
        if(side) against(i,(std::abs(prev.x-b.x)>b.halfX?prev.x:ox)<b.x?-1.:1.,0.,0.,1.,ax,y-b.y+b.halfY+r,b.y+b.halfY+r-y);
        else against(i,0.,(std::abs(prev.y-b.y)>b.halfY?prev.y:oy)<b.y?-1.:1.,1.,0.,ay,x-b.x+b.halfX+r,b.x+b.halfX+r-x);
    });
    const bool single=many==1;
    // A row of pieces is one wall: its end is where the last of them ends.
    if(single) for(int k=0;k<2;k++) {
        Side& s=sides[0];
        if(s.past[k]<14. && s.last[k]>=0) s.past[k]+=Onward(Walls(g.walls),g.walls,s.last[k],k?s.tx:-s.tx,k?s.ty:-s.ty,s.nx,s.ny,p.z);
    }
    const double* const past=sides[0].past;            // only asked for when there is one
    const double wx=many?sides[0].tx:0.,wy=many?sides[0].ty:0.;
    if(single) { nx=sides[0].nx; ny=sides[0].ny; }
    else if(many) {
        for(int k=0;k<many;k++) { nx+=sides[k].nx; ny+=sides[k].ny; }
        const double size=std::hypot(nx,ny);
        if(many==2 && sides[0].nx*sides[1].nx+sides[0].ny*sides[1].ny==0.) { nx*=.7071; ny*=.7071; }
        else if(size>.1) { nx/=size; ny/=size; }
        else { nx=sides[0].nx; ny=sides[0].ny; }      // wedged between two walls that face each other
    }
    // A tunnel, a platform, a train or a step in the land lies askew: feel round for the side that is closed.
    const bool askew=nx==0. && ny==0. && !flying;
    const auto high=[&](double qx,double qy) { return g.rail.Solid(qx,qy,prev.z,r) || (nose==0. && !g.Sailing() && g.Floor(qx,qy,prev.z)>prev.z+.55); };
    if(askew) for(double far=.3;far<3. && nx==0. && ny==0.;far*=2.) {
        for(int k=0;k<24;k++) if(const double a=k*Round/24.;high(ox+far*std::cos(a),oy+far*std::sin(a))) { nx-=std::cos(a); ny-=std::sin(a); }
        const double size=std::hypot(nx,ny);
        if(size>.5) { nx/=size; ny/=size; } else nx=ny=0.;
    }
    if(nx==0. && ny==0.) { nx=-std::cos(p.yaw); ny=-std::sin(p.yaw); }
    const double vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY;
    if(flying) {
        if(-(vx*nx+vy*ny)>RamLimit && !g.blokken.Zacht(g)) { Boom(g); return true; }
        return false;
    }
    // Only the end of it is in his way, like a door post or the corner of a house: which way
    // is out, and how far. The side he steers to, or else the nearest.
    double outX=0.,outY=0.,gap=1e9;
    const double wide=g.Ride().width*.5;
    // (The other post, that is: the wall he leans on himself does not count, or a wide ride at an angle would never get past the end of anything.)
    const auto other=[&](double qx,double qy) {
        bool shut=false;
        Walls(g.walls).Near(qx,qy,wide,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            shut=shut || (i!=sides[0].last[0] && i!=sides[0].last[1] && b.top>p.z+.3 && b.At(p.z) && !(b.deck && b.top<=p.z+.55) && b.Touches(qx,qy,wide));
        });
        return shut;
    };
    if(single) for(int k=0;k<2;k++) {
        const double far=past[k],way=k?1.:-1.,sx=wx*way,sy=wy*way;
        if(far>1.35) continue;
        const double wish=std::abs(steer)>.25 && (sy*std::cos(p.yaw)-sx*std::sin(p.yaw))*steer>0.?1.5:0.;
        // Past the post of a door that is narrower than he is there is no way: he would only go from the one post to the other and back.
        const double lead=bumper?far+.05:far+.05+std::max(0.,wide-r),mx=bumper?prev.x+nose*std::cos(prev.yaw):ox-nx*.4,my=bumper?prev.y+nose*std::sin(prev.yaw):oy-ny*.4;
        if(!g.wens.oud && g.Driving() && wide>r && other(mx+sx*lead,my+sy*lead)) continue;
        if(far-wish>=gap || (bumper?g.Obstructed(prev.x+sx*(far+.05),prev.y+sy*(far+.05),p.z,radius*.98):g.Obstructed(ox+sx*(far+.05)-nx*.4,oy+sy*(far+.05)-ny*.4,p.z,r*.98))) continue;
        gap=far-wish; outX=sx; outY=sy;
    }
    const bool end=gap<1e8;
    if(end) gap=past[outX*wx+outY*wy>0.];
    // Along the wall he may go on, into it he may not.
    const double top=p.z;
    p.z=prev.z;
    const Pose want=p;
    p.x=prev.x; p.y=prev.y;
    const auto clear=[&](double qx,double qy) {
        if(g.Hits(prev,qx,qy,p.z,radius)) return false;
        if(askew && !g.Sailing() && !g.airborne && g.Floor(qx,qy,prev.z)>prev.z+.5) return false;
        if(nose==0.) return true;
        Pose from=prev;
        from.x=ox; from.y=oy;
        return !g.Hits(from,qx+nose*std::cos(p.yaw)-flank*std::sin(p.yaw),qy+nose*std::sin(p.yaw)+flank*std::cos(p.yaw),p.z,r);
    };
    const auto shift=[&](double sx,double sy) {
        if(!clear(p.x+sx,p.y+sy)) return false;
        p.x+=sx; p.y+=sy;
        return true;
    };
    const double step=(want.x-prev.x)*-ny+(want.y-prev.y)*nx;
    // Along a bend the wall comes towards him: then just a little away from it.
    if(!shift(-ny*step,nx*step) && (askew || turned || bumper)) for(double off:{.0005+.01*std::abs(step),.003+.06*std::abs(step),.01+.2*std::abs(step)})
        if((turned || bumper || off>=.01+.2*std::abs(step)) && shift(-ny*step+nx*off,nx*step+ny*off)) break;
    if(askew && high(ox,oy)) shift(nx*3.*dt,ny*3.*dt);
    // What turned into the wall with him comes out of it again, gently.
    if(sunk>0.) { const double d=std::min(.001+.25*sunk,3.*dt); shift(nx*d,ny*d); }
    const double clip=bumper?.45:.6*r;
    if(end && gap<clip) {
        // He clips no more than the edge: it turns him aside instead of stopping him dead.
        // The corner of his bumper goes past it at once when it catches no more than a hand's width.
        const double d=std::min(gap+.005,(bumper?std::max(3.,.5*std::hypot(vx,vy)):std::max(2.,.3*std::hypot(vx,vy)))*dt),t=bumper?Sq(Mild(gap/clip)):Mild(gap/clip);
        if(shift(outX*d,outY*d)) {
            nx=nx*t+outX*(1.-t); ny=ny*t+outY*(1.-t);
            const double size=std::hypot(nx,ny);
            nx/=size; ny/=size;
        }
    }
    // He stays on the ground beside the wall, uphill as well, and falls on when he jumped into it.
    if(g.airborne || g.Sailing()) p.z=top;
    else {
        const double floor=Hump(g,p,g.Floor(p.x,p.y,std::max(top,prev.z)))+(g.Driving()?g.heave:0.);
        if(floor<prev.z+.55 && floor>prev.z-.38) p.z=floor;
    }
    const double into=-(vx*nx+vy*ny);
    const double tx=-ny,ty=nx,along=vx*tx+vy*ty;
    // Turn along the wall when he only grazes it. Straight on, the tail swings out. It is a
    // speed of turning, not a jump, or the nose hops off the wall and back on all the time.
    const double heading=p.speed<0.?Wrap(p.yaw+Round*.5):p.yaw;
    const double wall=std::atan2(ty*(along<0.?-1.:1.),tx*(along<0.?-1.:1.));
    const double graze=into>0.?Mild(std::abs(along)/(into+3.)-.35):0.;
    double turn=Wrap(wall-heading);
    // Near the end of a wall he keeps leaning on it a little, and so finds his way round the corner.
    if(single && gas>.3 && past[along*(tx*wx+ty*wy)>0.]<14.) {
        const double lean=.55*std::max(0.,1.-std::abs(along)/16.);
        turn=turn>0.?std::max(0.,turn-lean):std::min(0.,turn+lean);
    }
    const double most=1.8+.06*std::abs(along);
    double swing=std::clamp(turn*graze*11.,-most,most);
    // With the throttle down against a wall, or backing into one, he slowly swings clear of it,
    // to the side he steers to or else the open one. Nobody stays stuck.
    const bool backing=p.speed<0.,pushing=(gas>.3 || backing) && into>0. && into<4. && std::abs(along)<2.5;
    // In a corner he touches one wall and then the other. He comes to rest there instead of rattling between them.
    if(into>0. && into<4.) {
        if(propped>0. && nx*leanX+ny*leanY<.6 && (gas>.3 || backing)) corner=.25;
        leanX=nx; leanY=ny; propped=.15;
    }
    const bool cornered=corner>0.;
    if(pushing) {
        stuck=std::max(stuck,dt)+(cornered?2.*dt:0.);       // Step counts on from here
        if(stuck>(end && !cornered?.75:.35)) {
            if(clearing==0.) {
                double best=-1.;
                for(double way:{1.,-1.}) {
                    double room=0.;
                    while(room<14. && !g.Obstructed(p.x+nx*.7+tx*way*(room+1.),p.y+ny*.7+ty*way*(room+1.),p.z+.3,radius*.8)) room+=1.;
                    const double bend=Wrap(std::atan2(ty*way,tx*way)-heading);
                    // The end of the wall that is nearest counts for something, too.
                    const double far=single?past[way*(tx*wx+ty*wy)>0.]:0.;
                    const double score=room-std::abs(bend)*2.-.25*std::min(far,14.)+(end && g.Driving() && way*(tx*outX+ty*outY)>0.?(gap<clip?30.:9.):0.)     // not one way and the nose the other
                        +(bumper && bend*flank*nose<0.?12.:0.);                    // with one corner against it: that corner goes away from it
                    if(score>best || clearing==0.) { best=score; clearing=bend<0.?-1.:1.; }
                }
            }
            if(std::abs(steer)>.25) clearing=(steer<0.)==backing?1.:-1.;
            swing=clearing*(cornered?2.2:g.Driving()?1.7:1.5);
            // A rudder turns him on the spot as well, and against this when he backs up: so it goes on
            // between one touch and the next.
            if(g.Driving()) g.motion.chassis.swung=.15;
            else { twist+=(swing-twist)*(1.-std::exp(-dt*30.)); swing=0.; }
        }
    }
    if(g.Driving()) g.motion.yawRate+=(swing-g.motion.yawRate)*(1.-std::exp(-dt*83.));
    else if(g.Sailing()) { if(swing!=0.) twist+=(swing-twist)*(1.-std::exp(-dt*9.)); }      // a hull comes round slowly
    else p.yaw=Wrap(p.yaw+swing*dt);
    if(into<=0.) {
        // Wedged: no gathering speed on the spot.
        const double keep=p.x==prev.x && p.y==prev.y?.8:1.;
        Steer(g,vx*keep,vy*keep);
        return true;
    }
    const double spring=g.Driving() && Mass(g.Ride())>4.?.14:.3;       // something heavy crumples, and hardly comes back
    const double rebound=into>5.?spring*into:into>1.5 && !cornered?.04*into:0.;
    double left=std::max(0.,std::abs(along)-.32*into)*(along<0.?-1.:1.);
    if(pushing && end) left=Approach(left,outX*tx+outY*ty>0.?1.8:-1.8,14.*dt);
    if(cornered) left=std::clamp(left,-.1,.1);
    const double cx=x-nx*r,cy=y-ny*r,about=(turn>0.?1.:-1.)*into*.035*(graze+.2);
    Steer(g,left*tx+rebound*nx,left*ty+rebound*ny);
    if(g.Driving()) { if(into>1.5) Knock(g,cx,cy,p.z+(ledge?.15:.35),left*tx+rebound*nx-vx,left*ty+rebound*ny-vy,into>8.?std::clamp(about,-2.4,2.4):0.); }
    else if(into>8.) twist=std::clamp(twist+about,-2.4,2.4);
    if(into>Tap && !ledge) {
        Hurt(g,into*1.15);
        ++hits;
        if(crunch<=0. || into>12.) {
            crunch=.2;
            Say(Happening::Wall,cx,cy,p.z+.6,into,nx,ny,-1,true);
            if(into>Hard) {
                Scatter(cx,cy,p.z+.6,nx*into*.4+left*tx,ny*into*.4+left*ty,into,int(std::min(3.,into*.13)),Scrap::Panel,g.Driving()?g.paint[size_t(g.active)]:0);
                Scatter(cx,cy,p.z+.8,nx*into*.4,ny*into*.4,into*.6,int(std::min(8.,into*.25)),Scrap::Glass,0xbfe2ee);
            }
        }
        if(into>21. && breath<=0.) { slow=.3; breath=3.5; }
    } else if(std::abs(along)>6. && scrape<=0.) {
        scrape=.025;
        Say(Happening::Scrape,cx,cy,p.z+.5,std::abs(along),left>0.?-tx:tx,left>0.?-ty:ty,-1,true);
    }
    if(into<=1.5) g.bounceCooldown=std::max(g.bounceCooldown,.1);   // resting against it is silent
    if(into>1.5 && g.bounceCooldown<=0.) { g.sound=Cue::Thud; g.bounceCooldown=.6; }
    return true;
}

// Coming down is measured across the surface he meets, so a mountainside counts as much
// as a dive. A landing with the brake or without throttle never gets near the limit.
bool Crash::Touchdown(Game& g,const Pose& prev,double)
{
    const Pose& p=g.fleet[g.active];
    const bool roof=Ground(g,p.x,p.y,std::max(p.z,prev.z))>Surface(p.x,p.y)+.5;
    const double sx=roof?0.:(Surface(p.x+2.5,p.y)-Surface(p.x-2.5,p.y))/5.;
    const double sy=roof?0.:(Surface(p.x,p.y+2.5)-Surface(p.x,p.y-2.5))/5.;
    const double steep=std::sqrt(1.+sx*sx+sy*sy);
    const double vx=p.speed*std::cos(p.yaw)+kickX,vy=p.speed*std::sin(p.yaw)+kickY;
    const double down=(sx*vx+sy*vy-p.vz)/steep;
    if(down<=DiveLimit || g.blokken.Zacht(g)) return false;
    Boom(g);
    return true;
}

bool Crash::Aground(Game& g,const Pose& prev)
{
    const Pose& p=g.fleet[g.active];
    double sx=Terrain(p.x+2.,p.y)-Terrain(p.x-2.,p.y),sy=Terrain(p.x,p.y+2.)-Terrain(p.x,p.y-2.);
    const double rise=std::hypot(sx,sy);
    if(rise<.01) return false;
    sx/=rise; sy/=rise;
    const double into=(p.speed*std::cos(p.yaw)+kickX)*sx+(p.speed*std::sin(p.yaw)+kickY)*sy;
    // A beach is soft: he slides up and bounces back. A steep shore is rock.
    const bool rock=rise/4.>.45 || Surface(p.x,p.y)>1.2;
    if(rock && into>std::max(BoatLimit,1.05*g.Ride().drive.top)) { Boom(g); return true; }
    if(into>6. && crunch<=0.) {
        crunch=.3;
        Say(rock?Happening::Wall:Happening::Thump,p.x+sx*2.,p.y+sy*2.,.4,into*(rock?1.:.5),-sx,-sy,-1,true);
        if(rock) Hurt(g,into);
    }
    (void)prev;
    return false;
}

// ---- Scenery that gives way

int Crash::AddFrail(Brittle kind,double x,double y,double z,double high,double wide,double halfX,double halfY,int wall)
{
    Frail f;
    f.kind=kind; f.x=x; f.y=y; f.z=z; f.high=high; f.wide=wide;
    f.halfX=std::max(halfX,wide); f.halfY=std::max(halfY,wide); f.wall=wall;
    frails.push_back(f);
    spots.Add(int(frails.size())-1,x,y,f.halfX,f.halfY);
    return int(frails.size())-1;
}

// Poles and trunks are as thick as they look, whatever hangs on them higher up; the rest by its own size.
bool Crash::Upright(const Frail& f,Block& b)
{
    if(f.down || f.wall>=0) return false;
    double hx=f.halfX,hy=f.halfY;
    double core=f.core;
    if(core<=0.) switch(f.kind) {
        case Brittle::Lamp: case Brittle::Signal: core=.11; break;
        case Brittle::Flag: core=.07; break;
        case Brittle::Parasol: core=.05; break;
        case Brittle::Tree: core=.2; break;
        case Brittle::Oak: core=.32; break;
        default: break;
    }
    if(core>0.) hx=hy=core*.9;             // a square as big as the round of it
    b={f.x+f.coreX,f.y+f.coreY,hx,hy,f.z+f.high,f.z-.3};
    return true;
}
bool Crash::Post(const Pose& from,double x,double y,double z,double radius) const
{
    bool found=false;
    spots.Near(x,y,radius+.8,[&](int id) {
        Block b{};
        const Frail& f=frails[size_t(id)];
        if(found || z>f.z+f.high || z+1.6<f.z || !Upright(f,b)) return;
        // Low enough to step onto: that is for Stand().
        if(b.top<=z+.05 || !b.Touches(x,y,radius) || b.Leaves(from.x,from.y,x,y,radius)) return;
        found=true;
    });
    return found;
}

void Crash::Reshape(int id,double x,double y,double z,double high,double halfX,double halfY)
{
    Frail& f=frails[id];
    f.x=x; f.y=y; f.z=z; f.high=high;
    f.halfX=std::max(halfX,f.wide); f.halfY=std::max(halfY,f.wide);
    spots.Add(id,x,y,f.halfX,f.halfY);   // an older square may still name it: harmless, it is checked by place
}

bool Crash::Topple(Game& g,int id,double vx,double vy,double power)
{
    Frail& f=frails[id];
    if(f.down) return false;
    const Nature& n=Of(f.kind);
    f.down=true; f.still=false; f.rest=0.;
    f.dir=std::atan2(vy,vx);
    f.dx=f.dy=f.dz=f.tilt=0.; f.q={};
    const double v=std::min(38.,std::hypot(vx,vy)),c=std::cos(f.dir),s=std::sin(f.dir),h=f.high*.5;
    const bool round=f.kind==Brittle::Lamp || f.kind==Brittle::Signal || f.kind==Brittle::Sign || f.kind==Brittle::Flag || f.kind==Brittle::Parasol ||
                     f.kind==Brittle::Bollard || f.kind==Brittle::Tree || f.kind==Brittle::Oak;
    const bool leafy=f.kind==Brittle::Tree || f.kind==Brittle::Oak;
    // It has its weight from here on: a pole with a heavy foot, a trunk with its crown, or a block.
    f.low=leafy?.1*f.high:f.high>2.4 && round?-.1*f.high:0.;
    const double mass=n.mass*(f.kind==Brittle::Chimney?8.:1.);
    body::Form form;
    if(round) {
        const double r=std::clamp(f.wide,.07,.3);
        form=leafy?body::LatheForm({{.24,-h-f.low},{.16,.4*h-f.low}}):body::LatheForm({{r,-h-f.low},{std::max(.06,r*.7),h-f.low}});
    } else form=body::BoxForm({std::max(.08,f.halfX),std::max(.08,f.halfY),h},{0.,0.,-f.low});
    f.body=g.bodies.Add(body::Tag::Scenery,id,form,mass,{f.x,f.y,f.z+h+f.low});
    if(leafy) g.bodies.Join(f.body,body::BallForm(std::min(1.5,.16*f.high),{0.,0.,.7*h-f.low}),mass);
    body::Body& b=g.bodies.bodies[size_t(f.body)];
    b.friction=.6; b.bounce=.12; b.roll=.03; b.drag=leafy?.012:.001; b.sink=leafy || f.kind==Brittle::Stall || f.kind==Brittle::Bench || f.kind==Brittle::Hay?.5:0.;
    b.touched=true; b.ghost=.7;
    if(f.high>2.4 && std::min(f.halfX,f.halfY)<.35*f.high) {
        // Tall things go over on their broken foot, as a beam on a hinge.
        body::Link l;
        l.body=f.body;
        // A block tips over one of its edges, a pole every way.
        const bool end=std::abs(c)>std::abs(s);
        const body::Vec way=round?body::Vec{c,s,0.}:end?body::Vec{c<0.?-1.:1.,0.,0.}:body::Vec{0.,s<0.?-1.:1.,0.};
        l.local=round?body::Vec{0.,0.,-h-f.low}:body::Vec{way.x*f.halfX,way.y*f.halfY,-h-f.low};
        l.at=b.At(l.local);
        l.life=6.;
        g.bodies.links.push_back(l);
        b.foot=.3-h-f.low;
        const double heavy=f.kind==Brittle::Oak || f.kind==Brittle::Chimney?.45:1.;
        b.w=body::Vec{-way.y,way.x,0.}*(heavy*std::min(3.6,1.+v*.085));
        b.v=body::Cross(b.w,b.x-l.at);
    } else {
        b.v={c*v*(.7+.4*Chance()),s*v*(.7+.4*Chance()),std::min(9.5,2.+v*(.14+.1*Chance()))};
        b.w=body::Vec{-s,c,0.}*std::min(11.,2.+v*.26)+body::Vec{0.,0.,(Chance()-.5)*v*.3};
    }
    g.bodies.Wake(f.body);
    if(f.wall>=0 && f.wall<int(g.walls.size()) && g.walls[f.wall].top>-Off*.5) g.walls[f.wall].top-=Off;
    fallen.push_back(id);
    ++broken;
    Say(Happening::Break,f.x,f.y,f.z+std::min(1.,f.high*.5),power,c,s,id);
    Scatter(f.x,f.y,f.z+std::min(f.high*.8,f.kind==Brittle::Lamp || f.kind==Brittle::Signal?4.5:1.2),vx*.6,vy*.6,
        std::min(26.,power+5.),n.count,n.scrap,n.tint);
    return true;
}

// How hard a thing is hit. A long barrier only counts what goes across it: who scrapes along it leaves it standing, also where one piece ends and
// the next begins (its end counts for whoever really stands before it). A pole is hit or it is not, and so is a crate, a wreck or a pile of
// tyres. (What is wide otherwise is a crown of leaves, and he only drives under that.)
static double Blow(const Frail& f,const Body2& me,double nx,double ny)
{
    const double wide=std::max(f.halfX,f.halfY),thin=std::min(f.halfX,f.halfY),into=std::abs(me.vx*nx+me.vy*ny);
    const bool block=f.kind==Brittle::Stall || f.kind==Brittle::Scrapped || f.kind==Brittle::Chimney || f.kind==Brittle::Hay || f.kind==Brittle::Bollard;
    if(wide<=1. || block) return std::hypot(me.vx,me.vy);
    const bool pane=f.kind==Brittle::Glass || f.kind==Brittle::Barrier || f.kind==Brittle::Fence;
    if(!pane || wide<=2.2*thin) return into;                                          // (askew its box says nothing about the way it runs)
    const bool east=f.halfX>f.halfY;
    const double c=std::abs(std::cos(me.yaw)),s=std::abs(std::sin(me.yaw)),mine=east?s*me.halfL+c*me.halfW:c*me.halfL+s*me.halfW;
    const double over=mine+thin-std::abs(east?me.y-f.y:me.x-f.x),across=std::abs(east?me.vy:me.vx);
    return over<.4?across:std::max(into,across);
}

// Everything breakable under a moving body. Returns the weight of what it went through.
double Crash::Mow(Game& g,const Body2& me,bool mine)
{
    if(frails.empty()) return 0.;
    double weight=0.;
    const double reach=me.halfL+me.halfW+.5;
    Squares const& map=spots;
    map.Near(me.x,me.y,reach,[&](int id) {
        const Frail& f=frails[id];
        if(f.down || std::abs(f.x-me.x)>reach+f.halfX || std::abs(f.y-me.y)>reach+f.halfY) return;
        Body2 post;
        post.x=f.x; post.y=f.y; post.z=f.z; post.high=f.high;
        post.halfL=f.halfX+.2; post.halfW=f.halfY+.2;
        Contact c;
        if(!Touching(me,post,c)) return;
        const Nature& n=Of(f.kind);
        const double v=std::hypot(me.vx,me.vy);
        // (Something wide counts from where it is really touched, not from beside it.)
        if((c.depth<.2 && std::min(f.halfX,f.halfY)>1.?std::abs(me.vx*c.nx+me.vy*c.ny):Blow(f,me,c.nx,c.ny))<n.speed) return;
        if(Topple(g,id,me.vx,me.vy,v)) weight+=n.mass;
    });
    if(weight>0. && mine && crunch<=0.) crunch=.05;
    return weight;
}

void Crash::Plough(Game& g,const Pose& prev)
{
    Pose& p=g.fleet[g.active];
    if(frails.empty() || std::abs(p.speed)<2.) return;
    Body2 me=Shape(g,g.active);
    // A little further on: what breaks does so before its wall can stop him, which is wider than the thing itself.
    me.halfL+=.3;
    me.vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX;
    me.vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY;
    double weight=Mow(g,me,true);
    // And whatever would stop him gives way by the same measure, with his real outline. Full speed into the middle of a row of crates used to be
    // a dead stop: one of them flew off, and the walls of its two neighbours, which he caught with the corners of his bumper, still stood.
    const Outline& o=OutlineOf(g.Ride());
    spots.Near(p.x,p.y,o.reach+.5,[&](int id) {
        const Frail& f=frails[size_t(id)];
        if(f.down || f.wall<0 || f.wall>=int(g.walls.size())) return;
        const Block& b=g.walls[size_t(f.wall)];
        Dent d;
        if(b.Away(p.x,p.y)>o.reach || !(g.wens.oud?oud::Meets(o.rims[0],p,o.reach,b):Meets(o.rims[0],p,o.reach,b)) || !Dented(o.rims[0],p,prev,b,d) || d.deep<.02 || Blow(f,me,d.nx,d.ny)<Of(f.kind).speed) return;
        if(Topple(g,id,me.vx,me.vy,std::hypot(me.vx,me.vy))) weight+=Of(f.kind).mass;
    });
    if(weight<=0.) return;
    if(crunch<=0.) crunch=.05;
    const double mass=me.mass*1.6;
    p.speed*=mass/(mass+weight);
    g.motion.springSpeed=std::max(g.motion.springSpeed,std::min(1.,weight*2.));
}

void Crash::Frails(Game& g,double dt)
{
    // A hinge holds until it lies down, or leans on something for a while.
    for(size_t k=0;k<g.bodies.links.size();) {
        body::Link& l=g.bodies.links[k];
        const body::Body& b=g.bodies.bodies[size_t(l.body)];
        if(b.tag==body::Tag::Scenery) l.life-=dt;
        if(b.tag!=body::Tag::Scenery || (l.life>0. && b.R.c.z>.36)) { ++k; continue; }
        g.bodies.bodies[size_t(l.body)].foot=-1.e9;
        l=g.bodies.links.back(); g.bodies.links.pop_back();
    }
    for(int k=0;k<int(fallen.size());) {
        const int id=fallen[size_t(k)];
        Frail& f=frails[size_t(id)];
        f.rest+=dt;
        if(f.rest>60. && Unseen(f.x,f.y,120.) && Unseen(f.x+f.dx,f.y+f.dy,120.)) {
            // Nobody is looking: it stands again.
            Stand(g,f);
            fallen[size_t(k)]=fallen.back(); fallen.pop_back();
            continue;
        }
        ++k;
        if(f.still || f.body<0) continue;
        const body::Body& b=g.bodies.bodies[size_t(f.body)];
        const double ahead=b.awake?beat:0.;
        f.q=ahead>0.?body::Spun(b.q,b.w*ahead):b.q;
        const body::Vec up=body::Frame(f.q).c,at=b.x+b.v*ahead-up*f.low;
        f.dx=at.x-f.x; f.dy=at.y-f.y; f.dz=at.z-f.z-f.high*.5;
        f.tilt=std::acos(std::clamp(up.z,-1.,1.));
        f.still=!b.awake;
    }
    // What lies still may be hit again.
    for(int id:fallen) if(Frail& f=frails[size_t(id)];f.still && f.body>=0 && g.bodies.bodies[size_t(f.body)].awake) f.still=false;
}

void Crash::Stand(Game& g,Frail& f)
{
    f.down=f.still=false;
    f.dx=f.dy=f.dz=f.tilt=f.rest=0.; f.q={};
    if(f.body>=0 && f.body<int(g.bodies.bodies.size()) && g.bodies.bodies[size_t(f.body)].tag==body::Tag::Scenery) g.bodies.Drop(f.body);
    f.body=-1;
    if(f.wall>=0 && f.wall<int(g.walls.size()) && g.walls[size_t(f.wall)].top< -Off*.5) g.walls[size_t(f.wall)].top+=Off;
}

// ---- Explosions

void Crash::Light(Game& g,int prop,double delay)
{
    if(prop<0 || prop>=int(g.props.size()) || g.props[prop].z< -100.) return;
    for(Wick& w:wicks) if(w.prop==prop) { w.left=std::min(w.left,delay); return; }
    wicks.push_back({prop,delay});
}

// Pushes everything loose away, knocks down what is near and sets off other barrels.
void Crash::Blast(Game& g,double x,double y,double z,double size,int except)
{
    ++blasts;
    const bool water=Surface(x,y)<.05 && z<2.5;
    Say(Happening::Blast,x,y,z,size,0.,0.,water?1:0);
    quake=1.; quakeX=x; quakeY=y;
    const double reach=14.*std::sqrt(size);
    const auto fall=[&](double px,double py,double pz) {
        return std::max(0.,1.-std::sqrt(Sq(px-x)+Sq(py-y)+Sq(pz-z))/reach);
    };
    const Pose me=g.Player();
    const double away=std::hypot(me.x-x,me.y-y);
    if(away<60. && size>.9) { slow=std::max(slow,.35); breath=3.; }
    // Burning bits first, so they are part of the same puff.
    if(!water) {
        Scatter(x,y,z+.5,0.,0.,26.*std::sqrt(size),int(10*size),Scrap::Panel,0x2a2d31);
        Scatter(x,y,z+.5,0.,0.,30.*std::sqrt(size),int(6*size),Scrap::Bar,0x1c1f22);
        for(Bit& b:bits) if(b.life>6. && b.hot==0. && Sq(b.x-x)+Sq(b.y-y)<4. && Chance()<.6) b.hot=1.1+Chance()*1.4;
    }
    const auto fling=[&](Loose& l,double f) {
        const double a=std::atan2(l.y-y,l.x-x),v=34.*f*std::sqrt(size)/std::sqrt(std::max(.8,l.mass*.7));
        l.vx+=std::cos(a)*v; l.vy+=std::sin(a)*v;
        l.vz=std::max(l.vz,std::min(13.,v*.62));
        l.tumble=std::clamp((Chance()-.5)*v*.9,-9.,9.); l.tip=(Chance()-.5)*v*.22; l.spin=(Chance()-.5)*v*.3;
        l.rest=l.age=0.; l.right=-1.; l.grounded=false;
        l.smoke=std::max(l.smoke,5.);
    };
    for(Loose& l:loose) { const double f=fall(l.x,l.y,l.z); if(f>0.) fling(l,f); }
    if(roads) for(int i=0;i<int(roads->Cars().size());i++) {
        const Driver& c=roads->Cars()[i];
        if(c.loose || std::abs(c.p.x-x)>reach || std::abs(c.p.y-y)>reach) continue;
        const double f=fall(c.p.x,c.p.y,c.p.z);
        if(f<.08) continue;
        if(const int k=Throw(g,Owner::Driver,i,false);k>=0) fling(loose[k],f);
    }
    for(int i=0;i<int(extras.size());i++) if(extras[i].on && !extras[i].gone) {
        const double f=fall(extras[i].p.x,extras[i].p.y,extras[i].p.z);
        if(f<.08) continue;
        if(const int k=Throw(g,Owner::Extra,i,false);k>=0) fling(loose[k],f);
    }
    for(int v=1;v<VehicleCount;v++) {
        if(v==g.active || v==except || !g.present[v]) continue;
        bool flying=false;
        for(const Loose& l:loose) flying|=l.owner==Owner::Ride && l.id==v;
        const double f=flying?0.:fall(g.fleet[v].x,g.fleet[v].y,g.fleet[v].z);
        if(f<.15) continue;
        if(const int k=Throw(g,Owner::Ride,v,false);k>=0) fling(loose[k],f*.8);
    }
    // Everything with weight gets a push that falls off with the distance. What is light flies, what is heavy shifts.
    std::vector<int> near;
    g.bodies.Near(x,y,reach+2.,[&](int k) {
        const body::Body& b=g.bodies.bodies[size_t(k)];
        if(!b.mover && b.inv>0. && (b.tag==body::Tag::Toy || b.tag==body::Tag::Piece || b.tag==body::Tag::Scenery)) near.push_back(k);
    });
    for(int k:near) {
        body::Body& b=g.bodies.bodies[size_t(k)];
        const double f=fall(b.x.x,b.x.y,b.x.z),d=std::hypot(b.x.x-x,b.x.y-y);
        if(f<=0. || b.x.z< -100.) continue;
        if(b.tag==body::Tag::Toy) {
            const Prop& toy=g.props[size_t(b.id)];
            if(toy.kind==Toy::Fuel && d<reach*.8) { Light(g,b.id,.1+d*.035+Chance()*.12); continue; }
        }
        // What stands in front of it catches a part, and no puff is even: a wall of crates does not go up as a wall.
        int shelter=0;
        const double ux=(b.x.x-x)/std::max(.1,d),uy=(b.x.y-y)/std::max(.1,d);
        for(int o:near) {
            const body::Body& c=g.bodies.bodies[size_t(o)];
            if(o==k || c.tag!=body::Tag::Toy || std::abs(c.x.z-b.x.z)>.6) continue;
            const double along=(c.x.x-x)*ux+(c.x.y-y)*uy,side=std::abs((c.x.x-x)*uy-(c.x.y-y)*ux);
            shelter+=along>.3 && along<d-.4 && side<.5;
        }
        const double a=std::atan2(b.x.y-y,b.x.x-x)+(Chance()-.5)*.5;
        const double v=std::min(30.,30.*f*std::sqrt(size)*std::min(1.15,std::sqrt(.06/std::max(.02,b.mass)))*(.55+.75*Chance())/(1.+.6*shelter));
        g.bodies.Wake(k);
        b.v.x+=std::cos(a)*v; b.v.y+=std::sin(a)*v; b.v.z=std::max(b.v.z,1.+v*(.25+.45*Chance()));
        b.w+=body::Vec{-std::sin(a),std::cos(a),0.}*(v*(.2+.35*Chance())/std::max(.4,b.reach))+body::Vec{Chance()-.5,Chance()-.5,Chance()-.5}*(v*.5);
        b.touched=true;
    }
    std::vector<int> hit;
    spots.Near(x,y,reach*.62,[&](int id) { if(!frails[id].down) hit.push_back(id); });
    for(int id:hit) {
        const double f=fall(frails[id].x,frails[id].y,frails[id].z);
        if(f<.38) continue;
        const double a=std::atan2(frails[id].y-y,frails[id].x-x);
        Topple(g,id,std::cos(a)*30.*f,std::sin(a)*30.*f,24.*f);
    }
    // And the player himself: a hop on foot, a good shove in a ride. Never worse than that.
    const double f=fall(me.x,me.y,me.z);
    if(f<=.05) return;
    const double a=std::atan2(me.y-y,me.x-x);
    Pose& p=g.fleet[g.active];
    if(g.active==Foot) {
        if(g.chute || g.skydive || ejected || g.splashTimer>0.) return;
        p.vz=std::max(p.vz,4.+5.*f); g.airborne=true;
        kickX=std::cos(a)*9.*f; kickY=std::sin(a)*9.*f;
        return;
    }
    const double v=20.*f*std::sqrt(size)/std::sqrt(std::max(.8,Mass(g.Ride())));
    const double vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY;
    Steer(g,vx+std::cos(a)*v,vy+std::sin(a)*v);
    twist=std::clamp(twist+(Chance()-.5)*v*.2,-2.4,2.4);
    if(g.Driving() && f>.3 && !g.airborne) { p.vz=std::min(7.5,2.+v*.4); g.airborne=true; }
    Hurt(g,v*1.1+6.,true);
}

// The player's ride goes up. He sails out of it on his parachute.
void Crash::Boom(Game& g)
{
    const int ride=g.active;
    if(ride==Foot) return;
    if(g.blokken.Zacht(g)) { fuse=0.; condition[ride]=1.; g.fleet[ride].speed*=-.3; return; }          // on the island of blocks, and in the car of blocks, nothing goes up: it bounces back
    const Pose at=g.fleet[ride];
    const Model& m=g.Ride(Vehicle(ride));
    const Kind kind=m.kind;
    const double size=std::clamp(.85+Mass(m)*.07,1.,1.7);
    // Where the new one comes back, and firm ground in case he lands in the sea.
    const Pose home=g.Place(kind,at,m.length,ride);
    const Pose shore=g.Place(Kind::Walk,at);
    g.present[ride]=false;
    lost=ride; spot=home; back=0.; boarding=-1; quest=Quest{};
    fuse=0.; fused=-1;
    condition[ride]=1.;
    Pose jumper=at;
    jumper.pitch=jumper.bank=0.;
    jumper.z=std::max(at.z,0.)+1.8;
    jumper.vz=25.;
    // Inside or below something he goes back the way he came first, until there is only sky above him.
    for(double far=1.5;far<60. && g.Obstructed(jumper.x,jumper.y,jumper.z,.6,70.);far+=1.5) {
        const double way=at.yaw+(at.speed<0.?Round*.5:0.);
        jumper.x=at.x-std::cos(way)*far; jumper.y=at.y-std::sin(way)*far;
    }
    if(g.Obstructed(jumper.x,jumper.y,jumper.z,.6,70.)) { jumper.x=at.x; jumper.y=at.y; }
    jumper.z=std::max(jumper.z,Surface(jumper.x,jumper.y)+(Surface(jumper.x,jumper.y)>at.z+6.?-1e9:1.));       // not in the hillside he flew into
    const double dx=home.x-at.x,dy=home.y-at.y,d=std::hypot(dx,dy);
    if(d>6.) jumper.yaw=std::atan2(dy,dx);
    else jumper.yaw=Wrap(at.yaw+(at.speed>4.?Round*.5:0.));   // back the way he came: ahead is whatever he hit
    jumper.speed=std::clamp(d/5.,4.,12.);
    // Not into the wall he just hit: the nearest heading with free air ahead and behind.
    const auto open=[&](double yaw) {
        for(double s=-9.;s<=24.;s+=3.)
            if(g.Obstructed(at.x+std::cos(yaw)*s,at.y+std::sin(yaw)*s,jumper.z+1.,.6)) return false;
        return true;
    };
    for(int k=0;k<13;k++) {
        const double yaw=Wrap(jumper.yaw+(k%2?1.:-1.)*((k+1)/2)*Round/12.);
        if(open(yaw)) { jumper.yaw=yaw; break; }
    }
    g.fleet[Foot]=jumper;
    g.SetActive(Foot);
    lost=ride;                    // SetActive tidies up after a ride that is left behind
    ejected=true;
    g.airborne=true;
    g.hold=jumper.z;
    g.safe=shore; g.safe.speed=0.;
    kickX=kickY=twist=0.;
    Blast(g,at.x,at.y,std::max(at.z,0.)+.6,size,ride);
    const int tint=g.paint[ride];
    Scatter(at.x,at.y,at.z+1.,0.,0.,30.,8,Scrap::Panel,tint);
    Scatter(at.x,at.y,at.z+1.,0.,0.,26.,kind==Kind::Car?3:1,Scrap::Wheel,0x15191e);
    slow=.4; breath=3.;
    Say(Happening::Eject,jumper.x,jumper.y,jumper.z,size,0.,0.,ride,true);
    g.Announce(Toast::Boom,0);
}

// The new ride pops up beside him.
void Crash::Arrive(Game& g,double dt)
{
    const int ride=lost;
    const Kind kind=g.KindOf(Vehicle(ride));
    const double length=g.Ride(Vehicle(ride)).length,wide=g.Ride(Vehicle(ride)).width;
    const Pose& me=g.fleet[Foot];
    // Nine places are looked at and the nearest one wins. One of them in a picture: all nine at once made the picture stand still, a third of a second at his house.
    Quest& q=quest;
    if(q.at<0 || q.ride!=ride || Distance(q.me,me)>4. || std::abs(q.me.z-me.z)>2.) { q=Quest{}; q.at=0; q.ride=ride; q.me=me; }
    else if((q.due+=dt)<1./60.-1e-6) return;
    q.due=0.;
    if(q.at==0) {
        // Beside him, not where it happened: under a parachute he may have come a long way.
        q.best=g.Place(kind,q.me,length,ride,&q.dead);                  // with its own outline: a boat between two quays, a helicopter with its tail clear of a hedge
        if(std::hypot(q.best.x-q.me.x,q.best.y-q.me.y)>std::hypot(spot.x-q.me.x,spot.y-q.me.y)) q.best=spot;
        ++q.at;
        return;
    }
    {
        // Ahead of him and to the side first, where he sees it appear.
        static const double order[]={.6,-.6,1.3,-1.3,0.,2.2,-2.2,3.14};
        const int k=q.at-1;
        const double a=q.me.yaw+order[k],d=std::max(length,wide)*.5+3.;   // a small plane is wider than it is long
        Pose want=q.me;
        want.x+=std::cos(a)*d; want.y+=std::sin(a)*d;
        want.yaw=Wrap(q.me.yaw+(k%2?1.2:-1.2));
        const Pose got=g.Place(kind,want,length,ride,&q.dead);
        const double away=std::hypot(got.x-q.me.x,got.y-q.me.y);
        if(away>=std::max(2.8,wide*.5+1.4)) {
            bool free=true;
            for(int v=1;v<VehicleCount;v++) if(v!=ride && g.present[v])
                free=free && std::hypot(g.fleet[v].x-got.x,g.fleet[v].y-got.y)>(length+g.Ride(Vehicle(v)).length)*.5;
            if(free && away<q.nearest-2.) { q.nearest=away; q.best=got; }
        }
        if(++q.at<=8) return;
    }
    Pose best=q.best; q=Quest{};
    best.speed=best.vz=best.pitch=best.bank=0.;
    if(kind!=Kind::Boat) best.z=Ground(g,best.x,best.y,best.z+.5);
    g.fleet[ride]=best;
    g.present[ride]=true;
    condition[ride]=1.;
    lost=-1; ejected=false;
    Say(Happening::Poof,best.x,best.y,best.z+1.,length*.5,0.,0.,ride,true);
    Say(Happening::Fresh,best.x,best.y,best.z+1.,length*.5,0.,0.,ride,true);
    if(g.toast!=Toast::Star && g.toast!=Toast::AllStars && g.toast!=Toast::Rescue) g.Announce(Toast::Fresh,0);
}

void Crash::Boarded(Game& g,int next)
{
    kickX=kickY=twist=press=0.;
    wear=next==Foot?0.:1.-condition[next];
    shield=.8;
    for(int i=0;i<int(loose.size());i++) if(loose[i].owner==Owner::Ride && loose[i].id==next) {
        Release(g,loose[i],false);
        loose.erase(loose.begin()+i);
        break;
    }
    if(next==Foot) return;
    ejected=false; boarding=-1; inside=0.; through=false;
    // He took something else meanwhile: the new one waits where it would have come.
    if(lost>=0 && next!=lost) { g.fleet[lost]=spot; g.present[lost]=true; }
    lost=-1;
    if(fused>=0 && fused!=next) { fuse=0.; condition[fused]=1.; fused=-1; }
}

void Crash::Renew(Game& g)
{
    if(lost>=0) {
        g.present[lost]=true;
        g.fleet[lost]=lost==Garage?spot:g.base[lost];
    }
    lost=fused=boarding=-1;
    fuse=back=wear=kickX=kickY=twist=0.;
    ejected=false;
    condition.fill(1.);
    shield=.8;
}

void Crash::Clear(Game& g)
{
    if(roads) {
        for(const Loose& l:loose) if(l.owner==Owner::Driver && l.id<int(roads->Cars().size())) roads->Respawn(l.id,eye);
        roads->hazards.clear(); roads->built.clear();
    }
    loose.clear(); waiting.clear(); strayed.clear(); wicks.clear(); events.clear();
    for(Bit& b:bits) b.life=0.;
    const auto drop=[&](int& at,body::Tag tag) {
        if(at>=0 && at<int(g.bodies.bodies.size()) && g.bodies.bodies[size_t(at)].tag==tag) g.bodies.Drop(at);
        at=-1;
    };
    for(Mover& m:movers) drop(m.body,m.tag);
    for(int& k:hulks) drop(k,body::Tag::Wreck);
    for(int& k:pieces) drop(k,body::Tag::Piece);
    movers.clear(); hulks.clear(); beat=jam=0.;
    for(int id:fallen) Stand(g,frails[size_t(id)]);
    fallen.clear();
    for(Extra& e:extras) e.gone=false;
    slow=breath=quake=0.;
}

double Crash::Pace(double real)
{
    breath=std::max(0.,breath-real);
    if(slow<=0.) return real;
    slow-=real;
    return real*(slow>.1?.3:.3+.7*(1.-std::max(0.,slow)/.1));
}

// Ships hold back or hurry a little for a boat that comes racing at them, as the cars do.
// The renderer draws them in the same place.
Pose Crash::GiveWay(const Game& g,Pose ship,double length) const
{
    if(g.klein.Wijk(g,ship.x,ship.y,g.fleet[Foot].z,length*.4,45.)) return ship;             // a giant wades through the bay (IslandKlein.h)
    if(!g.Sailing() || g.Submerged() || std::abs(g.Player().speed)<4.) return ship;
    const Pose& p=g.Player();
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),dx=ship.x-p.x,dy=ship.y-p.y;
    const double along=dx*c+dy*s,across=dy*c-dx*s;
    if(along>110. || along< -24.) return ship;
    const double turned=std::abs(std::sin(ship.yaw-p.yaw));
    const double clear=length*.5*turned+2.5+g.Ride().width*.5+length*.16;
    if(std::abs(across)>clear) return ship;
    const double away=(clear-std::abs(across))*std::clamp(across/1.2,-1.,1.)*Mild((110.-along)/65.)*Mild((along+24.)/16.);
    ship.x-=s*away; ship.y+=c*away;
    return ship;
}

// ---- Every frame and every step

void Crash::Begin(Game& g,double seconds)
{
    events.clear();
    for(const Happening& h:later) if(h.type==Happening::Blast) Blast(g,h.x,h.y,h.z,h.power);
        else if(h.type==Happening::Break) { if(h.id>=0 && h.id<int(frails.size()) && std::hypot(frails[size_t(h.id)].x-h.x,frails[size_t(h.id)].y-h.y)<.6) Topple(g,h.id,h.nx*h.power,h.ny*h.power,h.power); }
    later.clear();
    const Pose& p=g.Player();
    if(!watched) eye=p;
    close.clear(); ships.clear();
    if(roads) {
        const auto& cars=roads->Cars();
        for(int i=0;i<int(cars.size());i++)
            if(!cars[i].loose && std::abs(cars[i].p.x-p.x)<230. && std::abs(cars[i].p.y-p.y)<230.) close.push_back(i);
        roads->hazards.clear();
        for(const Loose& l:loose) if(std::hypot(l.vx,l.vy)<6.) {
            Pose at;
            at.x=l.x; at.y=l.y; at.z=l.z-l.halfH;
            roads->hazards.push_back(at);
        }
        // His own cars, where he left them, stand in the way too.
        for(int v=0;v<VehicleCount;v++) {
            if(!g.present[v] || v==int(g.active) || v==int(Foot) || g.KindOf(Vehicle(v))!=Kind::Car) continue;
            const Pose& q=g.fleet[v];
            if(std::abs(q.x-p.x)<230. && std::abs(q.y-p.y)<230. && q.z-Surface(q.x,q.y)<1.5) roads->hazards.push_back(q);
        }
        g.dieren.Opweg(g,roads->hazards);                       // animals on the road: an elephant, a duck with her little ones
        // So do the wagons behind a road train or a little train (round six).
        if(const wagen::Show& w=g.wagens; w.ride>=0 && w.ride<VehicleCount && g.KindOf(Vehicle(w.ride))==Kind::Car) for(int i=0;i<w.wagons;i++) {
            const wagen::Wagon& q=w.train[size_t(i)]; Pose at; at.x=q.x; at.y=q.y; at.z=q.z; at.yaw=q.yaw;
            if(std::abs(q.x-p.x)<230. && std::abs(q.y-p.y)<230.) roads->hazards.push_back(at);
        }
        // And what he built. Once it has been knocked over they push it aside like any other toy.
        roads->built.clear();
        const auto place=[&](const build::Piece& q,const double* b) { Pose at; at.x=b[0]; at.y=b[1]; at.yaw=b[2]; at.z=q.z; return at; };
        g.toybox.Block(p.x,p.y,200.,[&](const build::Piece& q,const double* b) { return roads->Touches(place(q,b),b[3],b[4]); },
            [&](const build::Piece& q,const double* b) {
                const bool slack=build::Loose(q.part);
                if(slack) for(int i:q.toys) if(g.props[size_t(i)].moved || g.props[size_t(i)].awake) return;
                roads->built.push_back({place(q,b),b[3],b[4],slack});
            });
        g.klein.Weg(g,*roads);
        for(size_t i=0;i<waiting.size();) {
            roads->Respawn(waiting[i],eye);
            if(roads->Cars()[waiting[i]].loose) ++i;
            else waiting.erase(waiting.begin()+long(i));
        }
    }
    if(g.Sailing() && !g.Submerged()) for(int j=0;j<SeaCount;j++) {
        const SailingRoute ship=SeaTraffic(j,g.time);
        if(std::abs(ship.pose.x-p.x)>60. || std::abs(ship.pose.y-p.y)>60.) continue;
        const double length=Length(ship);
        const Pose at=GiveWay(g,ship.pose,length*ship.size);
        Body2 b;
        b.x=at.x; b.y=at.y; b.z=-.4; b.yaw=at.yaw;
        b.halfL=length*.46*ship.size; b.halfW=length*(ship.model==Vessel::Runabout?.16:.15)*ship.size; b.high=3.;
        b.vx=ship.pose.speed*std::cos(b.yaw); b.vy=ship.pose.speed*std::sin(b.yaw);
        ships.push_back(b);
    }
    // Parked rides that were knocked about go home once nobody is near either place.
    for(size_t i=0;i<strayed.size();) {
        const int v=strayed[i];
        bool busy=v==g.active || v==lost;
        for(const Loose& l:loose) busy|=l.owner==Owner::Ride && l.id==v;
        const double here=std::hypot(g.fleet[v].x-p.x,g.fleet[v].y-p.y),there=std::hypot(g.base[v].x-p.x,g.base[v].y-p.y);
        if(v==g.active || v==Garage) strayed.erase(strayed.begin()+long(i));
        else if(!busy && here>300. && there>300.) { g.fleet[v]=g.base[v]; strayed.erase(strayed.begin()+long(i)); }
        else ++i;
    }
    const double worn=g.active==Foot?0.:1.-condition[g.active];
    wear+=(worn-wear)*(1.-std::exp(-seconds*(worn>wear?14.:1.6)));
    quake=std::max(0.,quake-seconds*.4);
}

void Crash::Step(Game& g,double dt)
{
    for(double* t:{&honk,&scrape,&crunch,&shield}) *t=std::max(0.,*t-dt);
    const bool frozen=g.splashTimer>0.;
    // For a car the tyres and the air take care of a sideways speed (IslandDrive.cpp); only what still turns it dies out here.
    if(g.Driving() && !frozen) {
        g.fleet[g.active].yaw=Wrap(g.fleet[g.active].yaw+twist*dt);
        twist=std::abs(twist)<.004?0.:twist*std::exp(-(g.airborne?1.:3.)*dt);
    } else if(kickX!=0. || kickY!=0. || twist!=0.) {
        const double rate=g.active==Foot?(g.airborne?.4:9.):g.Driving()?(g.airborne?.5:3.2):g.Sailing() || (g.Hovering() && g.airborne && g.Ride().drive.top>20.)?0.:1.2;      // a hull has its own grip on the water, a rotor on the air
        const double keep=std::exp(-rate*dt);
        kickX*=keep; kickY*=keep;
        if(g.active!=Foot && !frozen) g.fleet[g.active].yaw=Wrap(g.fleet[g.active].yaw+twist*dt);
        twist*=std::exp(-(g.airborne?1.:3.)*dt);
        if(std::hypot(kickX,kickY)<.02) kickX=kickY=0.;
        if(std::abs(twist)<.004) twist=0.;
    }
    propped=std::max(0.,propped-dt); corner=std::max(0.,corner-dt);
    if(stuck>0.) {
        // He may bob against the wall: as long as the last touch is recent he is still at it.
        const bool touching=g.bounceCooldown>0. && std::abs(g.Player().speed)<3.;
        stuck=std::min(1.,stuck+(touching?dt:-2.*dt));
        if(stuck<=0.) stuck=clearing=0.;
    }
    // Damage wears off when he drives nicely for a while.
    quietTime+=dt;
    recent=std::max(0.,recent-.35*dt);
    if(quietTime>7. && fuse<=0.) for(double& c:condition) c=std::min(1.,c+dt*.09);

    if(!frozen && lost!=g.active) Players(g,dt);
    Bodies(g,dt);

    // The beeping gets faster, then it goes.
    if(fuse>0.) {
        fuse-=dt; beep-=dt;
        const bool inside=g.active==fused;
        if(beep<=0.) {
            beep=.09+.2*fuse/Fuse;
            const Pose& at=g.fleet[fused];
            Say(Happening::Beep,at.x,at.y,at.z+1.,1.-fuse/Fuse,0.,0.,-1,inside);
        }
        if(fuse<=0.) {
            if(inside) Boom(g);
            else if(fused>=0) {
                // He got out in time: it goes without him, and a new one takes its place.
                const int ride=fused;
                const Pose at=g.fleet[ride];
                fused=-1; condition[ride]=1.;
                g.present[ride]=false;
                lost=ride; spot=at; back=0.; quest=Quest{};
                Blast(g,at.x,at.y,at.z+.6,std::clamp(.85+Mass(g.Ride(Vehicle(ride)))*.07,1.,1.7),ride);
                g.Announce(Toast::Boom,0);
            }
        }
    }
    for(size_t i=0;i<wicks.size();) {
        wicks[i].left-=dt;
        if(wicks[i].left>0.) { ++i; continue; }
        Prop& toy=g.props[wicks[i].prop];
        wicks.erase(wicks.begin()+long(i));
        const double x=toy.x,y=toy.y,z=toy.z,size=.8*toy.size;
        toy.z=-300.; toy.vx=toy.vy=toy.vz=0.; toy.awake=false; toy.moved=true; toy.rest=0.;
        if(toy.body>=0) {
            // What lay on top of it notices that it is gone.
            body::Body& b=g.bodies.bodies[size_t(toy.body)];
            g.bodies.Wake(toy.body); g.bodies.Sleep(toy.body);
            b.x.z=-300.;
            g.bodies.Moved(toy.body);
        }
        ++g.smashed;
        Blast(g,x,y,z+.5,size);
    }

    // On his way down: open the parachute, and have the new ride ready.
    if(lost>=0 && g.active==Foot) {
        Pose& me=g.fleet[Foot];
        const bool boat=g.KindOf(Vehicle(lost))==Kind::Boat;
        if(ejected && g.airborne && !g.chute && !g.skydive && me.vz<0.) {
            if(me.z-Ground(g,me.x,me.y,me.z)>110.) g.skydive=true;
            else { g.chute=true; g.sound=Cue::Chute; }
        }
        const double below=Surface(me.x,me.y);
        if(boat && ejected && g.chute && me.vz<0. && below<.1 && me.z<13.) {
            // A boat waits right under him, so he does not even get wet. Over the deck of a ship or a jetty he just lands on that.
            if(boarding<0 && Ground(g,me.x,me.y,me.z)<.5) {
                const Pose got=g.Place(Kind::Boat,me,g.Ride(Vehicle(lost)).length,lost);
                if(std::hypot(got.x-me.x,got.y-me.y)<45.) {
                    boarding=lost;
                    g.fleet[lost]=got;
                    g.present[lost]=true;
                    Say(Happening::Poof,got.x,got.y,1.,g.Ride(Vehicle(lost)).length*.5,0.,0.,lost,true);
                    Say(Happening::Fresh,got.x,got.y,1.,1.,0.,0.,lost,true);
                }
            }
            if(boarding>=0) {
                const Pose& deck=g.fleet[boarding];
                // The wind carries him there: no faster than he can see it, and round what stands in between instead of through it.
                const double dx=deck.x-me.x,dy=deck.y-me.y,far=std::hypot(dx,dy),step=std::min(far*(1.-std::exp(-2.4*dt)),18.*dt);
                bool nears=false;
                if(far>1e-6) for(double aside:{0.,.6,-.6,1.2,-1.2}) {
                    const double c=std::cos(aside),n=std::sin(aside),x=me.x+(dx*c-dy*n)/far*step,y=me.y+(dx*n+dy*c)/far*step;
                    if(!g.Hits(me,x,y,me.z,.28,true)) { me.x=x; me.y=y; nears=true; break; }
                }
                // Low over the water already and not there yet: he skims on. Every step brings him nearer, so this ends.
                if(me.z<1.5 && nears && far>4.) { me.z=1.5; me.vz=-.01; }
                if(me.z<1.5) {
                    const int ride=boarding;
                    g.SetActive(Vehicle(ride));
                    g.sound=Cue::Switch;
                    g.Announce(Toast::Fresh,0);
                    return;
                }
            }
        }
        if(!g.airborne && !frozen) {
            back+=dt;
            if(back>(ejected?.7:3.)) Arrive(g,dt);
        }
    }
    Debris(g,dt);
    Frails(g,dt);
}

void Crash::Debris(Game& g,double dt)
{
    auto& world=g.bodies;
    const auto drop=[&](int& at) {
        if(at>=0 && at<int(world.bodies.size()) && world.bodies[size_t(at)].tag==body::Tag::Piece) world.Drop(at);
        at=-1;
    };
    for(int i=0;i<MostBits;i++) {
        Bit& b=bits[size_t(i)];
        int& slot=pieces[size_t(i)];
        // Its place in the row may have gone to a new piece.
        if(slot>=0 && (b.life<=0. || b.body!=slot)) drop(slot);
        if(b.life<=0.) continue;
        b.life-=dt;
        b.hot=std::max(0.,b.hot-dt);
        if(b.kind!=Scrap::Glass && b.kind!=Scrap::Leaf) {
            if(slot<0) {
                // Sheets, bars, planks and wheels have weight.
                const bool wheel=b.kind==Scrap::Wheel,sheet=b.kind==Scrap::Panel,stone=b.kind==Scrap::Stone;
                const body::Form form=wheel?body::LatheForm({{.28,-.12},{.34,-.07},{.34,.07},{.28,.12}}):
                    body::BoxForm({b.size[0]*.5,b.size[1]*.5,std::max(.03,b.size[2]*.5)});
                body::Quat q=body::Attitude(b.yaw,wheel?0.:b.pitch,wheel?Round*.25:b.bank);
                slot=b.body=world.Add(body::Tag::Piece,int(b.kind)*1000+i,form,wheel?.02:stone?.03:sheet?.008:.006,{b.x,b.y,b.z+.1},q);
                body::Body& o=world.bodies[size_t(slot)];
                o.friction=wheel?.7:.45; o.bounce=wheel?.5:.25; o.roll=wheel?.004:0.; o.ghost=.45;
                o.drag=sheet?.02:.004; o.sail=sheet?.16:b.kind==Scrap::Plank?.05:0.; o.sink=b.kind==Scrap::Plank?.6:0.;
                o.v={b.vx,b.vy,b.vz}; o.w={b.tumble*.7,b.tip*.7,b.spin*.6};
                world.Wake(slot);
            }
            const body::Body& o=world.bodies[size_t(slot)];
            const double ahead=o.awake?beat:0.;
            const body::Vec at=o.x+o.v*ahead;
            b.x=at.x; b.y=at.y; b.z=at.z; b.vx=o.v.x; b.vy=o.v.y; b.vz=o.v.z;
            b.q=ahead>0.?body::Spun(o.q,o.w*ahead):o.q;
            if(b.kind==Scrap::Wheel) b.q=b.q*body::Turned({1.,0.,0.},Round*.25);
            b.still=!o.awake;
            if(o.lain>.9) b.life=std::min(b.life,.35);        // caught on the roof all the same: it goes
            if(o.afloat && o.sink<=0. && b.z<-1.) b.life=0.;
            continue;
        }
        if(b.still) continue;
        b.vz-=(b.kind==Scrap::Leaf?7.:16.)*dt;
        if(b.kind==Scrap::Leaf) { const double air=std::exp(-.9*dt); b.vx*=air; b.vy*=air; b.vz=std::max(b.vz,-5.); }
        b.x+=b.vx*dt; b.y+=b.vy*dt; b.z+=b.vz*dt;
        b.yaw+=b.spin*dt; b.pitch+=b.tip*dt; b.bank+=b.tumble*dt;
        b.q=body::Attitude(b.yaw,b.pitch,b.bank);
        if(b.z>30. && b.vz>0.) continue;
        const double ground=Surface(b.x,b.y);
        if(ground<0. && b.z<0.) { b.life=0.; continue; }
        if(b.z-.05>ground) continue;
        b.z=ground+.05;
        if(b.vz< -3.) {
            if(b.vz< -7. && events.size()<60) Say(Happening::Scatter,b.x,b.y,b.z,-b.vz,0.,0.,int(b.kind));
            b.vz*=-.34;
        } else b.vz=0.;
        const double grip=std::exp(-4.*dt);
        b.vx*=grip; b.vy*=grip; b.spin*=grip; b.tip*=std::exp(-6.*dt); b.tumble*=std::exp(-6.*dt);
        if(b.vz==0.) {
            // Lie flat in the end.
            const double half=Round*.5,k=1.-std::exp(-9.*dt);
            b.pitch+=(std::round(b.pitch/half)*half-b.pitch)*k;
            b.bank+=(std::round(b.bank/half)*half-b.bank)*k;
            if(std::hypot(b.vx,b.vy)<.15) b.still=true;
        }
    }
}

const std::vector<int>& Squares::At(double x,double y) const
{
    static const std::vector<int> none;
    return cells.empty()?none:cells[size_t(Index(y))*Side+Index(x)];
}
}
