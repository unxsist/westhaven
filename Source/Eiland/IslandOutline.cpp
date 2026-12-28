#include "IslandOutline.h"
#include "IslandRail.h"
#include "IslandShape.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace island
{
namespace
{
struct Spot2 { double x,y; };
struct RawRim { double low,high; std::vector<Spot2> at; };
struct Raw { const char* id; std::vector<RawRim> rims; };
const std::vector<Raw>& Drawn()
{
    static const std::vector<Raw> all={
#if __has_include("Mine/IslandOutline.inl")
#include "Mine/IslandOutline.inl"
#else
#include "IslandOutline.inl"
#endif
#include "IslandWagensOutline.inl"
    };
    return all;
}
double Sq(double a) { return a*a; }
constexpr double Skin=.003;                     // so deep it may lie against a wall: then it stays there, and does not tap against it all the time

Outline Made(const Model& m)
{
    Outline o;
    const char* name=m.body?m.body:m.id;
    const Raw* raw=nullptr;
    for(const Raw& r:Drawn()) if(!std::strcmp(r.id,name)) raw=&r;
    std::vector<RawRim> rims;
    if(raw) rims=raw->rims;
    else {
        // Built from parts of its own: a box with its corners taken off.
        const double l=m.length*.5,w=m.width*.5,cut=std::min(.18*m.width,.4);
        rims.push_back({m.kind==Kind::Boat?-.4:.25,m.kind==Kind::Heli?2.6:2.,{{-l,-w+cut},{-l+cut,-w},{l-cut,-w},{l,-w+cut},{l,w-cut},{l-cut,w},{-l+cut,w},{-l,w-cut}}});
    }
    for(const RawRim& r:rims) if(o.count<3) {
        Rim& rim=o.rims[o.count++];
        rim.low=r.low; rim.high=r.high;
        rim.count=std::min(int(r.at.size()),Rim::Most);
        for(int i=0;i<rim.count;i++) { rim.x[i]=r.at[size_t(i)].x; rim.y[i]=r.at[size_t(i)].y; o.reach=std::max(o.reach,std::hypot(rim.x[i],rim.y[i])); }
        for(int i=0;i<rim.count;i++) {
            const int j=(i+1)%rim.count;
            const double ex=rim.x[j]-rim.x[i],ey=rim.y[j]-rim.y[i],size=std::max(1e-9,std::hypot(ex,ey));
            rim.nx[i]=ey/size; rim.ny[i]=-ex/size;
            rim.off[i]=rim.x[i]*rim.nx[i]+rim.y[i]*rim.ny[i];
        }
    }
    o.round=std::max(.4,(Sq(m.length)+Sq(m.width))/12.);
    return o;
}
// The ground plan of a ride where it stands.
struct Frame {
    double x,y,c,s;
    explicit Frame(const Pose& p):x(p.x),y(p.y),c(std::cos(p.yaw)),s(std::sin(p.yaw)) {}
    double X(double a,double b) const { return x+a*c-b*s; }
    double Y(double a,double b) const { return y+a*s+b*c; }
};
}

const Outline& OutlineOf(const Model& ride)
{
    static const std::vector<Outline> all=[] {
        std::vector<Outline> made;
        for(int i=0;i<ModelCount();i++) made.push_back(Made(ModelAt(i)));
        return made;
    }();
    return all[size_t(std::clamp(int(&ride-&ModelAt(0)),0,ModelCount()-1))];
}

namespace
{
// How much higher than its middle the ride is at that place: on a slope its nose is higher than its tail, and its one flank than the other.
double Tilt(const Pose& p,double dx,double dy,double reach)
{
    if(p.pitch==0. && p.bank==0.) return 0.;
    const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    return std::clamp(dx*c+dy*s,-reach,reach)*std::sin(p.pitch)-std::clamp(dy*c-dx*s,-reach,reach)*std::sin(p.bank)*std::cos(p.pitch);
}
// How high it is where it is nearest to that wall.
double Level(const Pose& p,double reach,const Block& b)
{
    double qx=0.,qy=0.;
    b.Nearest(p.x,p.y,qx,qy);
    return p.z+Tilt(p,qx-p.x,qy-p.y,reach);
}
double Underside(const Rim& rim,const Pose& p,double reach,const Block& b) { return Level(p,reach,b)+std::max(.3,rim.low); }
}

bool Meets(const Rim& rim,const Pose& p,double reach,const Block& b)
{
    const double z=Level(p,reach,b);
    // A kerb is for the wheels, and what he can drive onto is no wall. Something high does not count above the size of a man: the
    // gates and roofs he has always passed under stay open to him.
    return b.top>z+std::max(.3,rim.low) && b.low<z+(rim.low>1.?rim.high:std::min(1.6,rim.high)) && !(b.deck && b.top<=z+.55);
}

// By the side of either of them that lay between them before this step: so nothing comes out at the wrong side of a thin wall, and
// the joints in a long one are nothing to him.
bool Dented(const Rim& rim,const Pose& p,const Pose& was,const Block& b,Dent& d)
{
    const auto lie=[&](const Pose& at,double (&u)[Rim::Most],double (&v)[Rim::Most],double& ou,double& ov,double& c,double& s) {
        const double cy=std::cos(at.yaw),sy=std::sin(at.yaw);
        c=cy*b.turn.c+sy*b.turn.s; s=sy*b.turn.c-cy*b.turn.s;
        b.Own(at.x,at.y,ou,ov);
        for(int i=0;i<rim.count;i++) { u[i]=ou+rim.x[i]*c-rim.y[i]*s; v[i]=ov+rim.x[i]*s+rim.y[i]*c; }
    };
    const auto faces=[&](const double (&u)[Rim::Most],const double (&v)[Rim::Most],double (&gap)[4]) {
        double u0=1e9,u1=-1e9,v0=1e9,v1=-1e9;
        for(int i=0;i<rim.count;i++) { u0=std::min(u0,u[i]); u1=std::max(u1,u[i]); v0=std::min(v0,v[i]); v1=std::max(v1,v[i]); }
        gap[0]=u0-b.halfX; gap[1]=-u1-b.halfX; gap[2]=v0-b.halfY; gap[3]=-v1-b.halfY;
    };
    const auto side=[&](int i,double ou,double ov,double c,double s,double& nu,double& nv) {
        nu=rim.nx[i]*c-rim.ny[i]*s; nv=rim.nx[i]*s+rim.ny[i]*c;
        return -(b.halfX*std::abs(nu)+b.halfY*std::abs(nv))-(ou*nu+ov*nv+rim.off[i]);
    };
    double u[Rim::Most],v[Rim::Most],ou=0.,ov=0.,c=1.,s=0.,gap[4];
    lie(p,u,v,ou,ov,c,s);
    faces(u,v,gap);
    if(std::max({gap[0],gap[1],gap[2],gap[3]})>=0.) return false;
    double sides[Rim::Most],nu[Rim::Most],nv[Rim::Most];
    for(int i=0;i<rim.count;i++) if((sides[i]=side(i,ou,ov,c,s,nu[i],nv[i]))>=0.) return false;
    double pu[Rim::Most],pv[Rim::Most],wu=0.,wv=0.,wc=1.,ws=0.,then[4];
    lie(was,pu,pv,wu,wv,wc,ws);
    faces(pu,pv,then);
    int best=-1;
    double shallow=1e9,widest=-1e9,wasGap=0.;
    bool sure=false;
    const auto look=[&](int k,double now,double before) {
        const bool clear=before>-.05;
        if(clear?!sure || -now<shallow:!sure && before>widest) { best=k; shallow=-now; widest=before; wasGap=before; }
        sure|=clear;
    };
    for(int k=0;k<4;k++) look(k,gap[k],then[k]);
    for(int i=0;i<rim.count;i++) { double a=0.,e=0.; look(4+i,sides[i]+1e-6,side(i,wu,wv,wc,ws,a,e)); }
    double n=0.,m=0.,x=0.,y=0.;
    int many=0;
    if(best<4) {
        // A side of the wall: the corner of the ride that is deepest in it, or the two of a flank that lies along it.
        n=best==0?1.:best==1?-1.:0.; m=best==2?1.:best==3?-1.:0.;
        double low=1e9;
        for(int i=0;i<rim.count;i++) low=std::min(low,u[i]*n+v[i]*m);
        for(int i=0;i<rim.count;i++) if(u[i]*n+v[i]*m<low+.01) { x+=u[i]; y+=v[i]; ++many; }
    } else {
        // A side of the ride: the corner of the wall that is deepest in that.
        const int i=best-4;
        n=-nu[i]; m=-nv[i];
        double low=1e9;
        for(int pass=0;pass<2;pass++) for(int k=0;k<4;k++) {
            const double cu=k&1?b.halfX:-b.halfX,cv=k&2?b.halfY:-b.halfY,at=cu*nu[i]+cv*nv[i];
            if(!pass) low=std::min(low,at);
            else if(at<low+.01) { x+=cu; y+=cv; ++many; }
        }
        // A long wall beside him: only as far as he is beside it.
        if(many>1) { const double tu=-nv[i],tv=nu[i],along=std::clamp((ou-x/many)*tu+(ov-y/many)*tv,-std::hypot(b.halfX,b.halfY),std::hypot(b.halfX,b.halfY)); x+=many*along*tu; y+=many*along*tv; }
    }
    x/=many; y/=many;
    d.deep=shallow; d.was=-wasGap; d.mine=best>=4;
    d.nx=n*b.turn.c-m*b.turn.s; d.ny=n*b.turn.s+m*b.turn.c;
    b.Out(x,y,d.x,d.y);
    return true;
}

namespace
{
// The shortest way out of what lies along the railway, along it or across it.
bool Escape(const Game& g,double x,double y,double z,Dent& d)
{
    double at=0.,off=0.,h=0.;
    if(!RailNear(x,y,40.,at,off,h)) return false;
    const double line=RailAt(at).yaw;
    d.deep=1e9; d.x=x; d.y=y;
    for(int way=0;way<4;way++) {
        const double ux=std::cos(line+way*1.5707963267948966),uy=std::sin(line+way*1.5707963267948966);
        double far=-1.;
        for(double q:{.02,.06,.15,.35,.7,1.2}) if(!g.rail.Solid(x+ux*q,y+uy*q,z,.02)) { far=q; break; }
        if(far<0. || far>=d.deep) continue;
        double lo=0.,hi=far;
        for(int half=0;half<5;half++) { const double mid=(lo+hi)*.5; (g.rail.Solid(x+ux*mid,y+uy*mid,z,.02)?lo:hi)=mid; }
        if(hi<d.deep) { d.deep=hi; d.nx=ux; d.ny=uy; }
    }
    return d.deep<1e8;
}
// Is there anything at all there that he could touch: a bridge or a tunnel, a station, a train? Beside most of the line there is nothing,
// and then forty points of an outline need not each look for it.
bool Railside(const Game& g,double s,double side,double reach)
{
    const double a=std::abs(side)-reach;
    for(double along:{-reach,0.,reach}) if(const RailSpan* r=RailSpanAt(s+along); r && a<std::max(Rail::Bore,Rail::Deck)+1.) return true;
    for(const Station& st:Stations()) if(const double d=std::abs(std::remainder(st.at-s,RailLength())); d<Rail::Halfway+reach+25.) return true;
    if(a<Rail::Body+.5) for(int i=0;i<TrainCount;i++) if(i!=g.rail.aboard && RailAhead(s-reach-1.,g.rail.trains[i].s)<g.rail.trains[i].Length()+2.*reach+3.) return true;
    return false;
}
// What lies along the railway bends with it: a point of the outline in there, and the shortest way out of it again.
template<class See> void Tracks(const Game& g,const Outline& o,const Pose& p,const Pose& was,See&& see)
{
    double s=0.,side=0.,z=0.;
    if(!RailNear(p.x,p.y,o.reach+24.,s,side,z) || std::abs(p.z-z)>14. || !Railside(g,s,side,o.reach)) return;
    const Frame now(p),then(was);
    for(int r=0;r<o.count;r++) {
        const Rim& rim=o.rims[r];
        const double body=std::max(.3,rim.low);
        for(int i=0;i<rim.count;i++) {
            const int j=(i+1)%rim.count;
            const int bits=std::clamp(int(std::hypot(rim.x[j]-rim.x[i],rim.y[j]-rim.y[i])/1.2),1,12);
            for(int k=0;k<bits;k++) {
                const double t=double(k)/bits,a=rim.x[i]+(rim.x[j]-rim.x[i])*t,b=rim.y[i]+(rim.y[j]-rim.y[i])*t;
                const double x=now.X(a,b),y=now.Y(a,b),high=p.z+a*std::sin(p.pitch)+(rim.low>1.?body:0.);
                if(!g.rail.Solid(x,y,high,.02)) continue;
                const double bx=then.X(a,b),by=then.Y(a,b);
                const double high0=was.z+a*std::sin(was.pitch)+(rim.low>1.?body:0.);
                const bool before=g.rail.Solid(bx,by,high0,.02);
                Dent d;
                if(!Escape(g,x,y,high,d)) continue;
                // How deep it was before this step. And it cannot have gone in further than it moved: the rest was there already.
                Dent old;
                d.was=before?(Escape(g,bx,by,high0,old)?old.deep:d.deep):std::max(0.,d.deep-std::hypot(x-bx,y-by)-.02);
                if(!before && high0!=high && !g.rail.Solid(x,y,high0,.02)) d.fell=high0>high?1:-1;
                see(d);
            }
        }
    }
}
}

namespace
{
// A road tunnel through a hill. Its wall is the mountain itself, and that only stopped the middle of a ride: a lorry drove on with half of itself in the rock, where no
// camera sees it. So his sides meet it as well, from one mouth to the other.
struct Shaft { std::vector<Waypoint> line; std::vector<double> half; double high=0.,x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9; };
const std::vector<Shaft>& Shafts()
{
    static const std::vector<Shaft> all=[] {
        std::vector<Shaft> out;
        for(const shape::Hall& h:shape::Halls()) if(!h.cave) {
            Shaft s; s.line=h.line; s.half=h.half; for(double a:h.high) s.high=std::max(s.high,a);
            for(size_t i=0;i<s.line.size();i++) { const double e=s.half[i]+8.; s.x0=std::min(s.x0,s.line[i].x-e); s.x1=std::max(s.x1,s.line[i].x+e); s.y0=std::min(s.y0,s.line[i].y-e); s.y1=std::max(s.y1,s.line[i].y+e); }
            out.push_back(s);
        }
        return out;
    }();
    return all;
}
// Metres to the wall (below zero: that far into the rock), the way back to the middle, and how high the floor lies. In front of a mouth there is no wall.
double Room(const Shaft& s,double x,double y,double& nx,double& ny,double& floor)
{
    double best=-1.e9; bool out=false;
    for(size_t i=0;i+1<s.line.size();i++) {
        const Waypoint &p=s.line[i],&q=s.line[i+1]; const double dx=q.x-p.x,dy=q.y-p.y,u=((x-p.x)*dx+(y-p.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),t=std::clamp(u,0.,1.);
        const double ax=p.x+dx*t-x,ay=p.y+dy*t-y,a=std::hypot(ax,ay),room=s.half[i]+(s.half[i+1]-s.half[i])*t-a;
        if(room<=best) continue;
        best=room; out=(i==0 && u<0.) || (i+2==s.line.size() && u>1.); floor=p.z+(q.z-p.z)*t; nx=ax/std::max(1.e-6,a); ny=ay/std::max(1.e-6,a);
    }
    return out?1.e9:best;
}
// The tunnel he is in with his middle, if he is in one.
const Shaft* ShaftOf(const Pose& p)
{
    for(const Shaft& s:Shafts()) if(p.x>s.x0 && p.x<s.x1 && p.y>s.y0 && p.y<s.y1) { double nx,ny,floor=0.; const double in=Room(s,p.x,p.y,nx,ny,floor); if(in>-1. && in<1.e8 && p.z>floor-2. && p.z<floor+s.high) return &s; }
    return nullptr;
}
template<class See> void Sides(const Shaft& s,const Outline& o,const Pose& p,const Pose& was,See&& see)
{
    const Frame now(p),then(was);
    for(int r=0;r<o.count;r++) for(int i=0;i<o.rims[r].count;i++) {
        const Rim& rim=o.rims[r]; const int j=(i+1)%rim.count,bits=std::clamp(int(std::hypot(rim.x[j]-rim.x[i],rim.y[j]-rim.y[i])/1.5),1,10);
        for(int k=0;k<bits;k++) {
            const double t=double(k)/bits,a=rim.x[i]+(rim.x[j]-rim.x[i])*t,b=rim.y[i]+(rim.y[j]-rim.y[i])*t; Dent d; double floor=0.,mx,my;
            d.x=now.X(a,b); d.y=now.Y(a,b); d.deep=-Room(s,d.x,d.y,d.nx,d.ny,floor);
            if(d.deep<=0. || Terrain(d.x,d.y)<p.z+1.5) continue;                       // (beside the mouth the hill is still low)
            const double bx=then.X(a,b),by=then.Y(a,b); d.was=std::max(0.,-Room(s,bx,by,mx,my,floor)); if(d.was>0. && Terrain(bx,by)<was.z+1.5) d.was=0.;
            see(d);
        }
    }
}
// A quay, the side of a canal, a cliff: the land itself, standing up out of the water. A boat meets that with its whole side, like a wall,
// and not only when its middle is there. On a beach the bow may slide up, but never into land that is higher than a man above the water.
constexpr double Side=.7,Deck=1.9;                       // so far above the water steep land is in the way of the hull, and any land
bool Cliff(double x,double y,double z,Dent& d)
{
    const double here=Terrain(x,y);
    if(here<z+Side) return false;
    if(here>z+5. && InTunnel(x,y,z)) return false;                // a cave in the sea: there he sails in
    const auto uphill=[](double qx,double qy,double e,double& sx,double& sy) { sx=Terrain(qx+e,qy)-Terrain(qx-e,qy); sy=Terrain(qx,qy+e)-Terrain(qx,qy-e); return std::hypot(sx,sy); };
    for(const double level:{z+Side,z+Deck}) {
        if(here<level) break;
        // Straight down the slope, or from the flat top of a quay to whichever edge is nearest.
        double sx=0.,sy=0.,lo=0.,hi=0.;
        const double rise=uphill(x,y,.7,sx,sy);
        if(rise>=.5) {
            sx/=-rise; sy/=-rise;
            for(double q:{.05,.15,.35,.7,1.2,1.8}) if(Terrain(x+sx*q,y+sy*q)<level) { hi=q; break; } else lo=q;
        }
        if(hi<=0.) {
            lo=0.;
            for(double q:{.4,.8,1.3,2.,3.,4.5}) {
                double low=level;
                for(int k=0;k<12;k++) { const double ax=std::cos(k*.523598776),ay=std::sin(k*.523598776),h=Terrain(x+ax*q,y+ay*q); if(h<low) { low=h; sx=ax; sy=ay; hi=q; } }
                if(hi>0.) break;
                lo=q;
            }
            if(hi<=0.) continue;
        }
        for(int half=0;half<5;half++) { const double mid=(lo+hi)*.5; (Terrain(x+sx*mid,y+sy*mid)<level?hi:lo)=mid; }
        // What the edge itself looks like there: less steep than four in five is a beach. And which way it faces.
        double ex=0.,ey=0.;
        const double edge=uphill(x+sx*hi,y+sy*hi,.7,ex,ey);
        // A beach lets him slide up it, the gentler the further.
        d.land=edge>=1.1;
        if(edge<.05) continue;
        const double up=level<z+Deck?std::max(0.,(.85-edge)*4.):0.;
        ex/=-edge; ey/=-edge;
        d.x=x; d.y=y; d.nx=ex; d.ny=ey; d.deep=hi*std::max(.3,ex*sx+ey*sy)-up; d.shore=true;
        if(d.deep<=0.) continue;
        return true;
    }
    return false;
}
// Is there any land so near that he could touch it?
bool Ashore(const Pose& p,double reach)
{
    reach*=1.06;                                          // so that a straight quay between two of them does not slip through
    for(int k=0;k<12;k++) if(Terrain(p.x+reach*std::cos(k*.523598776),p.y+reach*std::sin(k*.523598776))>p.z+Side) return true;
    return false;
}
template<class See> void Banks(const Outline& o,const Pose& p,const Pose& was,See&& see)
{
    const Frame now(p),then(was); const Rim& rim=o.rims[0];
    for(int i=0;i<rim.count;i++) {
        const int j=(i+1)%rim.count,bits=std::clamp(int(std::hypot(rim.x[j]-rim.x[i],rim.y[j]-rim.y[i])/1.),1,16);
        for(int k=0;k<bits;k++) {
            const double t=double(k)/bits,a=rim.x[i]+(rim.x[j]-rim.x[i])*t,b=rim.y[i]+(rim.y[j]-rim.y[i])*t,x=now.X(a,b),y=now.Y(a,b);
            Dent d; if(!Cliff(x,y,p.z,d)) continue;
            const double bx=then.X(a,b),by=then.Y(a,b); Dent old;
            d.was=Terrain(bx,by)>was.z+Side?(Cliff(bx,by,was.z,old)?old.deep:d.deep):0.;
            see(d);
        }
    }
}
}

double Buried(const Game& g,Vehicle ride,const Pose& p,int* wall)
{
    const Outline& o=OutlineOf(g.Ride(ride));
    double deep=0.;
    g.crash.Walls(g.walls).Near(p.x,p.y,o.reach+.1,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        if(b.Away(p.x,p.y)>o.reach) return;
        for(int r=0;r<o.count;r++) {
            if(!Meets(o.rims[r],p,o.reach,b)) continue;
            // The least of all sides: `was` is this place itself, and then every side counts by how deep it is.
            Dent d;
            if(!Dented(o.rims[r],p,p,b,d)) continue;
            // Up and down counts as well: with a nose that is two metres past the edge of a rock and one centimetre below its top he is one centimetre in it.
            const double z=Level(p,o.reach,b),over=b.top-z-std::max(.3,o.rims[r].low),under=z+(o.rims[r].low>1.?o.rims[r].high:std::min(1.6,o.rims[r].high))-b.low;
            if(const double in=std::min({d.deep,over,under});in>deep) { deep=in; if(wall) *wall=i; }
        }
    });
    Tracks(g,o,p,p,[&](const Dent& d) { if(d.deep>deep) { deep=d.deep; if(wall) *wall=-1; } });
    if(g.KindOf(ride)==Kind::Boat && Ashore(p,o.reach)) Banks(o,p,p,[&](const Dent& d) { if(d.deep>deep) { deep=d.deep; if(wall) *wall=-1; } });
    if(const Shaft* s=g.wens.oud || g.KindOf(ride)==Kind::Boat?nullptr:ShaftOf(p)) Sides(*s,o,p,p,[&](const Dent& d) { if(d.deep>deep) { deep=d.deep; if(wall) *wall=-1; } });
    return deep;
}

bool Aside(const Game& g,Vehicle ride,const Pose& p,double far,double& ox,double& oy,double& gone)
{
    const bool boat=g.KindOf(ride)==Kind::Boat;
    const double floor=g.Floor(p.x,p.y,p.z+.3);
    const bool high=!boat && p.z>floor+.6,held=g.Obstructed(p.x,p.y,p.z+.5,.05,.3);
    for(const double d:{.08,.16,.3,.5,.8,1.1,1.5,2.,2.6,3.2,4.}) {
        if(d>far) break;
        double best=.04;
        bool found=false;
        for(int k=0;k<16;k++) {
            const double ux=std::cos(k*.39269908169872414),uy=std::sin(k*.39269908169872414);
            Pose q=p; q.x+=ux*d; q.y+=uy*d;
            if(boat) { if(Surface(q.x,q.y)>-.6) continue; }
            else if(const double there=g.Floor(q.x,q.y,p.z+.3);high?there>p.z:std::abs(there-floor)>.15+.8*d) continue;       // not off an edge, nor up onto something
            const double deep=Buried(g,ride,q);
            if(deep>=best) continue;
            bool shut=false;
            if(!held) for(double part=.1;part<d && !shut;part+=.15) shut=g.Obstructed(p.x+ux*part,p.y+uy*part,p.z+.5,.05,.3);
            if(shut) continue;
            best=deep; ox=ux; oy=uy; found=true;
        }
        if(found) { gone=d; return true; }
    }
    return false;
}

// Standing there, it would have the trunk of a tree inside it. (A lamp post or a sign gives way; a tree only does when he comes at it with a run.)
bool Rooted(const Game& g,Vehicle ride,const Pose& p)
{
    const Outline& o=OutlineOf(g.Ride(ride));
    bool found=false;
    g.crash.Posts(p.x,p.y,o.reach+.1,[&](int,const Frail& f) {
        Block b{}; Dent d;
        if(found || (f.kind!=Brittle::Tree && f.kind!=Brittle::Oak) || !Crash::Upright(f,b)) return;
        for(int r=0;r<o.count && !found;r++) found=Meets(o.rims[r],p,o.reach,b) && Dented(o.rims[r],p,p,b,d) && d.deep>.05;
    });
    return found;
}

// Does he run into something with a corner of his bumper, while the middle and the nose are still clear? Then a small circle at that
// very place is what Bounce works with, so it slides, turns him along the wall and sets him free just as it does for the nose.
bool Crash::Bumper(const Game& g,const Pose& prev)
{
    const Pose& p=g.fleet[g.active];
    const Outline& o=OutlineOf(g.Ride());
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),way=p.speed<0.?-1.:1.;
    const double vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY;
    double most=Skin+1e-5;
    bool found=false;
    Block hit{};
    const auto look=[&](const Block& b,int i) {
        Dent d;
        if(b.Away(p.x,p.y)>o.reach || !(g.wens.oud?oud::Meets(o.rims[0],p,o.reach,b):Meets(o.rims[0],p,o.reach,b)) || !Dented(o.rims[0],p,prev,b,d) || d.deep<=most || d.deep<=d.was+1e-6) return;
        const double ahead=(d.x-p.x)*cy+(d.y-p.y)*sy;
        if(ahead*way<.2*g.Ride().length || vx*d.nx+vy*d.ny>=0.) return;
        most=d.deep; found=true; hit=b;
        // The point of the bumper itself, and the circle behind it.
        blunt=.2;
        const double x=d.x+d.nx*(blunt-d.deep)-p.x,y=d.y+d.ny*(blunt-d.deep)-p.y;
        nose=x*cy+y*sy; flank=y*cy-x*sy;
        struck.wall=i; struck.nx=d.nx; struck.ny=d.ny; struck.deep=d.deep; struck.was=d.was;
        // Along the wall; or past its corner, which is straight across the way he goes.
        struck.tx=d.mine?-sy:-d.ny; struck.ty=d.mine?cy:d.nx;
    };
    Walls(g.walls).Near(p.x,p.y,o.reach,[&](int i) { look(g.walls[size_t(i)],i); });
    Posts(p.x,p.y,o.reach,[&](int,const Frail& f) { Block b{}; if(Upright(f,b)) look(b,-1); });
    if(!found) return false;
    if(flank==0.) flank=1e-9;                // that is how Bounce knows
    const Block& b=hit;
    const Rim& rim=o.rims[0];
    const double tx=struck.tx,ty=struck.ty,u=tx*b.turn.c+ty*b.turn.s,v=ty*b.turn.c-tx*b.turn.s,half=std::abs(u)*b.halfX+std::abs(v)*b.halfY,at=(b.x-p.x)*tx+(b.y-p.y)*ty;
    double low=1e9,high=-1e9;
    for(int k=0;k<rim.count;k++) { const double s=(rim.x[k]*cy-rim.y[k]*sy)*tx+(rim.x[k]*sy+rim.y[k]*cy)*ty; low=std::min(low,s); high=std::max(high,s); }
    struck.past[0]=high-(at-half); struck.past[1]=at+half-low;
    return found;
}

// Something sticks out a little further on, like the tower of the bridge beside the railing he follows, or the corner of a house. Where a
// hand on the wheel is enough to pass it he goes round it in time, instead of coming to a dead stop at full speed. Straight at it, or
// steering towards it, he hits it like before. A wall or a railing that he only grazes is not meant: sparks belong there.
void Crash::Shoulder(Game& g,const Control& c,double dt)
{
    Pose& p=g.fleet[g.active];
    double want=0.;
    if((g.Driving() || g.Sailing()) && !g.airborne && p.speed>12. && clearing==0.) {       // slower it only takes him where he did not want to go
        const Outline& o=OutlineOf(g.Ride());
        double half=0.,front=0.;
        for(int k=0;k<o.rims[0].count;k++) { half=std::max(half,std::abs(o.rims[0].y[k])); front=std::max(front,o.rims[0].x[k]); }
        const double far=std::clamp(.8*p.speed,6.,24.),end=front+far,cy=std::cos(p.yaw),sy=std::sin(p.yaw),rise=std::sin(p.pitch);
        // What lies in his way or beside it, as he sees it (ahead, and to his left): where it begins and ends, how far it reaches to either
        // side, and how far where it begins.
        struct Seen { double first,last,lo,hi,lo0,hi0; };
        Seen in[32]; int many=0;
        Walls(g.walls).Near(p.x+cy*end*.5,p.y+sy*end*.5,end*.5+half,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            const double dx=b.x-p.x,dy=b.y-p.y,f=dx*cy+dy*sy,s=dy*cy-dx*sy,co=b.turn.c*cy+b.turn.s*sy,si=b.turn.s*cy-b.turn.c*sy;
            const double deep=std::abs(co)*b.halfX+std::abs(si)*b.halfY,wide=std::abs(si)*b.halfX+std::abs(co)*b.halfY,z=p.z+std::clamp(f,0.,far)*rise;
            if(many==32 || f-deep>end || f+deep<0. || std::abs(s)-wide>half+3. || b.top<z+.6 || b.low>z+1.4) return;
            const double ex[4]={1.,1.,-1.,-1.},ey[4]={-1.,1.,1.,-1.};
            double at[4][2],cut[12][2]; int n=0;
            for(int k=0;k<4;k++) { const double u=ex[k]*b.halfX,w=ey[k]*b.halfY; at[k][0]=f+u*co-w*si; at[k][1]=s+u*si+w*co; }
            for(int k=0;k<4;k++) {
                const double *q=at[k],*e=at[(k+1)%4];
                if(q[0]>=0. && q[0]<=end) { cut[n][0]=q[0]; cut[n++][1]=q[1]; }
                for(double edge:{0.,end}) if((q[0]<edge)!=(e[0]<edge)) { cut[n][0]=edge; cut[n++][1]=q[1]+(e[1]-q[1])*(edge-q[0])/(e[0]-q[0]); }
            }
            if(!n) return;
            Seen v{1e9,-1e9,1e9,-1e9,1e9,-1e9};
            for(int k=0;k<n;k++) { v.first=std::min(v.first,cut[k][0]); v.last=std::max(v.last,cut[k][0]); v.lo=std::min(v.lo,cut[k][1]); v.hi=std::max(v.hi,cut[k][1]); }
            for(int k=0;k<n;k++) if(cut[k][0]<v.first+.6) { v.lo0=std::min(v.lo0,cut[k][1]); v.hi0=std::max(v.hi0,cut[k][1]); }
            in[many++]=v;
        });
        double left=0.,right=0.,at=far,free0=-1e9,free1=1e9;      // how far to go to either side, and where it begins
        bool shut=false;
        for(int k=0;k<many;k++) {
            const Seen& v=in[k];
            if(v.hi<=-half+.02) { free0=std::max(free0,v.hi); continue; }
            if(v.lo>=half-.02) { free1=std::min(free1,v.lo); continue; }
            const double toLeft=v.hi0+half+.12,toRight=half-v.lo0+.12; const bool mine=toLeft<toRight;         // mine: it comes from his right
            // It begins beside him already, or goes on from what stands in front of it: then it is a wall that he grazes.
            bool goes=v.first<front;
            for(int j=0;j<many && !goes;j++) goes=j!=k && in[j].first<v.first-.2 && in[j].last>v.first-.4 && (mine?in[j].hi>v.hi0-.25:in[j].lo<v.lo0+.25);
            if(goes) continue;
            if(std::min(toLeft,toRight)>std::min(1.15,half*1.1)) { shut=true; break; }
            if(mine) left=std::max(left,toLeft); else right=std::max(right,toRight);
            at=std::min(at,v.first-front);
        }
        // Only where there is room on the other side.
        if(!shut && (left>0.)!=(right>0.) && (left>0.?free1-half>left:-half-free0>right)) want=std::clamp((left-right)/std::max(at,2.)*5.,-.8,.8);
        if(want*c.steer<0. && std::abs(c.steer)>.25) want=0.;
    }
    sheer+=(want-sheer)*(1.-std::exp(-dt*12.));
    if(std::abs(sheer)<1e-4) sheer=0.;
    else p.yaw=Wrap(p.yaw+sheer*dt);
}

namespace
{
// He lies on top of things that hold him up between them. The nearest place beside them where he can come down, over nothing that is higher than
// where he lies (or no higher than `climb`): which way that is. Of two as near the lower one, and rather on the way he was going. Where he can stand, on
// top of one of them, is as good.
bool Downhill(const Game& g,const Outline& o,const Pose& p,double vx,double vy,double climb,double& ox,double& oy)
{
    constexpr double Far=8.;
    Block near[64]; int many=0;
    const auto add=[&](const Block& b) { if(many<64 && b.top>p.z-.6 && b.low<p.z+2.5+climb) near[many++]=b; };
    g.crash.Walls(g.walls).Near(p.x,p.y,o.reach+Far,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        if(b.Away(p.x,p.y)>o.reach+Far) return;
        for(int k=0;k<many;k++) if(near[k].x==b.x && near[k].y==b.y && near[k].top==b.top && near[k].halfX==b.halfX) return;
        add(b);
    });
    g.crash.Posts(p.x,p.y,o.reach+Far,[&](int,const Frail& f) { Block b{}; if(Crash::Upright(f,b)) add(b); });
    // What holds him there: how far below him he may go at that place, and whether something higher is in the way.
    const auto free=[&](double x,double y,double z) {
        Pose q=p; q.x=x; q.y=y; q.z=z; q.pitch=q.bank=0.;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) { Dent d; if(Meets(o.rims[r],q,o.reach,near[k]) && Dented(o.rims[r],q,q,near[k],d) && d.deep>.1) return false; }
        return true;
    };
    const double v=std::hypot(vx,vy); double best=1e9;
    for(int k=0;k<16;k++) {
        const double ux=std::cos(k*.39269908169872414),uy=std::sin(k*.39269908169872414),rather=v>.5?-.8*(ux*vx+uy*vy)/v:0.;
        for(double d=.75;d<=Far && d+rather<best;d+=.75) {
            const double x=p.x+ux*d,y=p.y+uy*d;
            if(!free(x,y,p.z+climb)) break;
            const double land=g.Floor(x,y,p.z+climb);
            if(land<p.z-.3) { if(!free(x,y,p.z-.5)) continue; }
            else {
                bool flat=land<p.z+climb+.05 && free(x,y,land);
                for(int side=0;side<4 && flat;side++) { const double a=p.yaw+.6+side*1.5707963267948966,far=std::min(1.3,o.reach*.6); flat=std::abs(g.Floor(x+far*std::cos(a),y+far*std::sin(a),land+.3)-land)<.5; }
                if(!flat) continue;
            }
            best=d+rather; ox=ux; oy=uy;
            break;
        }
    }
    return best<1e9;
}
}

#include "IslandOutlineOud.inl"

// After he moved: every corner, flank and wing that went into something comes out of it, within the same step. He is shoved aside and
// turned a little, whichever is less, and what drove him into it is gone from his speed. What was in there already (he got in where
// it stands half in a wall) comes out slowly, and only when he does something.
void Crash::Contour(Game& g,const Pose& was,const Control& c,double dt)
{
    if(g.wens.oud) { ContourOud(g,was,c,dt); return; }
    const Vehicle ride=g.active;
    if(ride==Foot || g.hoist>0. || lost==ride) return;
    Shoulder(g,c,dt);
    Pose& p=g.fleet[ride];
    const bool wants=std::max({c.go,c.brake,std::abs(c.steer)})>.1;
    const bool falls=g.airborne && !g.Sailing() && p.vz<=0. && p.z<was.z;
    if(!g.airborne) { perch=0.; slipX=slipY=0.; }
    const bool tips=std::abs(p.z-was.z)+std::abs(p.pitch-was.pitch)+std::abs(Wrap(p.bank-was.bank))>1e-4;       // standing still, but coming to lie as the ground does
    if(!falls && !tips && p.x==was.x && p.y==was.y && p.yaw==was.yaw && (!wants || std::abs(p.speed)>4.)) return;
    if(std::hypot(p.x-was.x,p.y-was.y)>6.) { inside=0.; through=false; return; }                       // he was put somewhere else
    const Outline& o=OutlineOf(g.Ride());
    // (There were 40 of these. Round a jumbo in a street of houses stand far more, and through the rest it simply went.)
    constexpr int Most=192;
    Block near[Most]; int which[Most],many=0;             // copies: walls, and what stands there without one (from -2 down)
    double along=0.,across=0.;
    for(int r=0;r<o.count;r++) for(int i=0;i<o.rims[r].count;i++) { along=std::max(along,std::abs(o.rims[r].x[i])); across=std::max(across,std::abs(o.rims[r].y[i])); }
    const double aheadX=std::cos(p.yaw),aheadY=std::sin(p.yaw);
    const auto beside=[&](const Block& b) {                                  // within his reach, but beside what he is made of: next to a coach there is nothing to look at ten metres away
        const double dx=b.x-p.x,dy=b.y-p.y,room=std::hypot(b.halfX,b.halfY)+1.5;
        return std::abs(dx*aheadX+dy*aheadY)>along+room || std::abs(dy*aheadX-dx*aheadY)>across+room;
    };
    Walls(g.walls).Near(p.x,p.y,o.reach+.3,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        if(many==Most || b.top<p.z-o.reach || b.low>p.z+o.reach+6. || b.Away(p.x,p.y)>o.reach+.2 || beside(b)) return;
        for(int k=0;k<many;k++) if(which[k]==i) return;
        which[many]=i; near[many++]=b;
    });
    Posts(p.x,p.y,o.reach+.3,[&](int id,const Frail& f) {
        Block b{};
        if(many==Most || !Upright(f,b) || b.Away(p.x,p.y)>o.reach+.2 || beside(b)) return;
        for(int k=0;k<many;k++) if(which[k]==-2-id) return;
        which[many]=-2-id; near[many++]=b;
    });
    // Between two of them he would lie there for ever, now shoved by the one and then by the other: he looks for the nearest place beside them, and goes that
    // way. And where there is none he does go through after a while, all the way and not a finger's breadth at a time.
    constexpr double Lying=2.2;
    bool rests=false;
    // What stands no higher above the ground than his axles is for his wheels, like a kerb: nothing to lie on. (A quad stayed lying on a garden wall of 35 cm, its wheels five centimetres above the ground.)
    const auto kerb=[&](const Block& b) {
        double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
        double floor=g.Floor(qx,qy,p.z+.3);
        if(std::abs(floor-b.top)<1e-6) floor=Surface(qx,qy);
        return b.top-floor<.42;
    };
    // He comes down on something too small to stand on: a hedge, a garden wall, a parked lorry's railing. He lies on top of it and slides
    // off, to the side where most of him is. It used to be that he sank straight into it.
    if(falls) {
        double rest=p.z,ox=0.,oy=0.;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            const Block& b=near[k];
            double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
            const double low=std::max(.3,o.rims[r].low)-.005,foot=low+Tilt(p,qx-p.x,qy-p.y,o.reach),then=low+Tilt(was,qx-p.x,qy-p.y,o.reach); Dent d;
            if(b.top-foot<=rest || was.z+then<b.top-.05 || !Meets(o.rims[r],p,o.reach,b) || !Dented(o.rims[r],p,p,b,d) || d.deep<.1 || kerb(b)) continue;
            rest=b.top-foot;
            ox=p.x-qx; oy=p.y-qy;
            if(std::hypot(ox,oy)<.05) { const bool wide=b.halfX>b.halfY; ox=wide?-b.turn.s:b.turn.c; oy=wide?b.turn.c:b.turn.s; if(ox*(p.x-b.x)+oy*(p.y-b.y)<0.) { ox=-ox; oy=-oy; } }
        }
        if(rest>p.z && perch<Lying) {
            rests=true;
            if(p.vz<-3. && g.bounceCooldown<=0.) { g.sound=Cue::Thud; g.bounceCooldown=.6; }
            p.z=rest; p.vz=0.; p.pitch*=1.-std::min(1.,5.*dt);
            if(slipX!=0. || slipY!=0.) { ox=slipX; oy=slipY; }
            const double far=std::hypot(ox,oy),drag=1.-std::min(1.,1.5*dt);
            const double vx=(p.speed*std::cos(p.yaw-g.motion.slip)+kickX)*drag,vy=(p.speed*std::sin(p.yaw-g.motion.slip)+kickY)*drag;
            const double more=std::min(12.*dt,std::max(0.,5.-(vx*ox+vy*oy)/far));
            Steer(g,vx+ox/far*more,vy+oy/far*more);
        }
    }
    // And the other way round: his wing rises against a lintel or the underside of a roof. There it stops, instead of going into it.
    if(g.airborne && !g.Sailing() && p.z>was.z) {
        constexpr double Air=.07; double most=p.z;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            const Block& b=near[k];
            if(b.low<was.z) continue;
            double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
            // (A low car as well at the height of a man, as `Hits` counts it: nearer to it everything round him would be shut, and he hung there below a gangway.)
            const double top=o.rims[r].low>1.?o.rims[r].high:1.6,head=top+Tilt(p,qx-p.x,qy-p.y,o.reach)+.005; Dent d;
            Pose tall=p; tall.z+=Air; if(o.rims[r].low<=1.) tall.z+=1.6-std::min(1.6,o.rims[r].high);        // and it meets it at that height too: a lower car went on up to its own roof, lay against the ceiling, and was let through it after two seconds
            if(b.low-head-Air>=most || was.z+top+Tilt(was,qx-p.x,qy-p.y,o.reach)>b.low+.05 || !Meets(o.rims[r],tall,o.reach,b) || !Dented(o.rims[r],p,p,b,d) || d.deep<.1) continue;
            most=std::min(most,p.z>b.low-head?std::max(was.z-.3,b.low-head):std::max(b.low-head-Air,was.z-.4*dt));        // and he keeps a hand's breadth of air: at half a centimetre his nose touched it again at every step, and he hung there with the gas down
        }
        if(most<p.z) most=std::min(p.z,std::max(most,std::min(was.z,g.Floor(p.x,p.y,was.z+.3))));      // not down through the land: on a mountain top, under a rock that hangs over
        if(most<p.z) { p.z=most; p.vz=std::min(0.,p.vz); p.pitch*=1.-std::min(1.,5.*dt); }
    }
    // On wheels too: uphill, under something that hangs low. Where his roof would come up into it he goes no further that way; back is free. It is
    // the place where he would touch it that counts: on a slope of thirty degrees his bonnet is there long before his middle.
    if(!g.airborne && !g.Sailing()) {
        bool under=false;
        for(int k=0;k<many && !under;k++) {
            const Block& b=near[k];
            double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
            const double now=p.z+Tilt(p,qx-p.x,qy-p.y,o.reach),then=was.z+Tilt(was,qx-p.x,qy-p.y,o.reach);
            if(now<=then+1e-4 || b.low<then+.5) continue;
            for(int r=0;r<o.count && !under;r++) {
                const double top=o.rims[r].low>1.?o.rims[r].high:std::min(1.6,o.rims[r].high); Dent d;
                under=then+top<=b.low+.05 && now+top>b.low+.05 && Meets(o.rims[r],p,o.reach,b) && Dented(o.rims[r],p,p,b,d) && d.deep>=.1;
            }
        }
        if(under) { p.x=was.x; p.y=was.y; p.z=was.z; p.yaw=was.yaw; p.pitch=was.pitch; p.bank=was.bank; p.speed*=-.15; }
    }
    double s=0.,side=0.,high=0.;
    const bool rails=RailNear(p.x,p.y,o.reach+24.,s,side,high) && std::abs(p.z-high)<14. && Railside(g,s,side,o.reach);
    // Anything else that he comes into from above or below: a nose that goes down over the edge of a roof, a wing that sinks onto a wall while he glides
    // along it. He was over it, so there he stays, as high and as level as he was, and he slides on or off. He is never shoved aside by metres for it.
    // On his wheels as well: over a stone that is no road, with his nose or his flank still above it while the ground under him falls away. Then the stone
    // carries that end of him until he is past it. Before this he sank into it where he was, and stood with his bonnet in a rock.
    bool lies=false;
    const auto news=[&](bool& over,bool& under) {
        over=under=false;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            Dent d;
            if(!Meets(o.rims[r],p,o.reach,near[k]) || Meets(o.rims[r],was,o.reach,near[k]) || !Dented(o.rims[r],p,was,near[k],d) || std::min(d.was,d.deep)<.1 || kerb(near[k])) continue;
            (Underside(o.rims[r],was,o.reach,near[k])>(near[k].top+std::max(near[k].low,near[k].top-6.))*.5?over:under)=true;
        }
        return over || under;
    };
    if(!g.airborne && !g.Sailing()) {
        bool over=false,under=false;
        if(tips && news(over,under)) {
            p.pitch=was.pitch; p.bank=was.bank;
            p.z=over&&under?was.z:over?std::max(p.z,was.z):std::min(p.z,was.z);
            if(news(over,under)) { p.x=was.x; p.y=was.y; p.z=was.z; p.yaw=was.yaw; p.speed*=-.15; }
        }
    }
    const Pose clear=p;
    if(g.airborne && !g.Sailing() && perch<Lying) {
        double ox=0.,oy=0.,most=0.,sunk=0.;
        bool over=false,under=false;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            Dent d;
            if(!Meets(o.rims[r],p,o.reach,near[k]) || Meets(o.rims[r],was,o.reach,near[k]) || !Dented(o.rims[r],p,was,near[k],d) || std::min(d.was,d.deep)<.1 || kerb(near[k])) continue;
            lies=true;
            // (What he can drive onto counts as a wall only half a metre below its top: so which half of it he was nearest to tells.)
            const double foot=Underside(o.rims[r],was,o.reach,near[k]);
            if(foot>(near[k].top+std::max(near[k].low,near[k].top-6.))*.5) { over=true; sunk=std::max(sunk,near[k].top-foot); } else under=true;
            if(d.deep>most) { most=d.deep; ox=d.nx; oy=d.ny; }
        }
        if(rails) Tracks(g,o,p,was,[&](const Dent& d) {
            if(!d.fell || d.deep<.1) return;
            lies=true; (d.fell>0?over:under)=true;
            if(d.deep>most) { most=d.deep; ox=d.nx; oy=d.ny; }
        });
        if(lies) {
            p.pitch=was.pitch; p.bank=was.bank;
            if(over) { p.z=std::max(p.z,was.z+(under?0.:std::min(sunk,2.*dt))); p.vz=std::max(0.,p.vz); }
            if(under) { p.z=std::min(p.z,was.z); p.vz=std::min(0.,p.vz); }
            if(slipX!=0. || slipY!=0.) { ox=slipX; oy=slipY; }
            const double vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY,more=std::min(8.*dt,std::max(0.,3.-(vx*ox+vy*oy)));
            Steer(g,vx+ox*more,vy+oy*more);
        }
    }
    // And a car whose wheels just reach what stands on both sides of it hangs there as well, with nothing under its middle: it cannot drive, and it does not
    // fall. That one rolls off to where there is room, and when that does not help it hops out.
    const bool hangs=!lies && !rests && g.airborne && g.KindOf(ride)==Kind::Car && std::abs(p.z-was.z)<dt && std::hypot(p.x-was.x,p.y-was.y)<dt;
    if(lies || rests || hangs) {
        const double lay=perch,vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY; perch+=dt;
        for(double when:{.35,.9,1.5}) if(lay<when && perch>=when && !Downhill(g,o,p,vx,vy,.35,slipX,slipY)) slipX=slipY=0.;
        if(hangs && (slipX!=0. || slipY!=0.)) { const double more=std::min(12.*dt,std::max(0.,3.-(vx*slipX+vy*slipY))); Steer(g,vx+slipX*more,vy+slipY*more); }
        if(hangs && lay<1.2 && perch>=1.2) {
            if(!Downhill(g,o,p,vx,vy,1.,slipX,slipY)) slipX=slipY=0.;
            p.vz=6.; Steer(g,slipX*3.5,slipY*3.5);
        }
        if(perch>=Lying) perch=hangs?.9:Lying+1.6;
    } else {
        perch=std::max(0.,perch-.5*dt);
        if(perch==0.) slipX=slipY=0.;
        // Up out of the gap, and only then to the side: what he leaned on took his speed.
        if(perch>.5 && g.airborne && g.KindOf(ride)==Kind::Car && (slipX!=0. || slipY!=0.)) {
            const double vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY,more=std::min(16.*dt,std::max(0.,3.5-(vx*slipX+vy*slipY)));
            Steer(g,vx+slipX*more,vy+slipY*more);
        }
    }
    // Full on against a wall with a flat nose he would stand there for ever: to turn, a corner of it has to go through the wall. So
    // whoever keeps pushing and steers comes round, and what goes in backs him off a little. The same after a second in which nothing
    // helped, whatever it is that holds him: a lorry at its work, a tower of blocks.
    const double way=c.go>=c.brake?1.:-1.,effort=std::max(c.go,c.brake);
    leaned=std::max(0.,leaned-dt);
    const double helps=std::max(leaned>.12?std::min(1.,leaned*2.5):0.,g.jam>1.?std::min(1.,2.*(g.jam-1.)):0.);
    if(helps>0. && effort>.4 && std::abs(c.steer)>.2 && !g.airborne && std::abs(p.speed)<(leaned>.12?3.5:1.5)) p.yaw=Wrap(p.yaw+way*c.steer*helps*.9*dt);
    const bool shore=g.Sailing() && Ashore(p,o.reach);                       // in a jump too: the side of a quay is higher than he is
    const auto afloat=[&] { aground-=std::copysign(std::min(std::abs(aground),dt*(std::abs(p.speed)>4.?2.:.1)),aground); };
    // In a notch his stern may lie against the other side, so that he does not come round at all: then he tries it the other way.
    const auto comes=[&] {
        const double now=std::abs(aground)+dt;
        const bool turns=Wrap(p.yaw-was.yaw)*clearing>.05*dt;
        if(now>3.) clearing=-clearing;
        aground=clearing*(now>3.?.5:turns?std::min(now,std::max(1.5,now-2.*dt)):now);
    };
    // On a gentle beach his keel stops him, before his sides touch anything. After a moment there he comes round just the same.
    const auto beach=[&] {
        if(!g.Sailing() || g.airborne) { aground=0.; return; }
        if(Terrain(p.x,p.y)<-1.) { afloat(); return; }                       // there is water under him: the bottom of a deep harbour may slope as well
        const double bx=Terrain(p.x+1.5,p.y)-Terrain(p.x-1.5,p.y),by=Terrain(p.x,p.y+1.5)-Terrain(p.x,p.y-1.5),slope=std::hypot(bx,by);
        const double fx=std::cos(p.yaw)*way,fy=std::sin(p.yaw)*way;
        if(effort<=.4 || std::abs(p.speed)>4. || slope<.03 || std::hypot(p.x-was.x,p.y-was.y)>1.5*dt || (fx*bx+fy*by)/slope<.05) { afloat(); return; }
        const double over=(fy*bx-fx*by)/slope;                               // which side of straight up the beach he already points to
        if(std::abs(aground)<.4) clearing=std::abs(over)>.35?std::copysign(1.,over):std::abs(c.steer)>.25?(c.steer*way>0.?1.:-1.):clearing==0.?1.:clearing;
        else clearing=aground<0.?-1.:1.;
        comes();
        if(std::abs(aground)>.6) { stuck=std::max(stuck,.4); twist+=(clearing*1.5-twist)*(1.-std::exp(-dt*6.)); }
    };
    const Shaft* const shaft=g.wens.oud || g.Sailing()?nullptr:ShaftOf(was);
    if(!many && !rails && !shore && !shaft) { inside=0.; through=false; beach(); return; }
    const double stiff=4.*o.round;                                       // rather aside than round: the wheel stays his
    // Really wedged, and he is trying: two seconds of gas without getting a metre further, while he steers, goes to and fro or sits between two things. A child
    // that cannot get away is worse than a bumper in a hedge, so for as long as it lasts the sides give, slowly and at most this much.
    // Whoever only leans against a wall with the gas down never gets this far, and once he moves everything comes out again by itself.
    if(g.jam<=0.) wriggle=0.;
    else if(std::abs(c.steer)>.2 || squeezed) wriggle+=dt*(squeezed?.5:1.);
    const bool trying=g.jam>(o.reach>6.?1.2:2.) && (wriggle>.4 || (g.jamWays[0]>.3 && g.jamWays[1]>.3));
    given=trying?std::min(std::clamp(.15*o.reach,.35,1.3),given+.7*dt):0.;
    yielded=std::max(given,yielded-.2*dt);
    // A bank does not give so soon: along that he comes round by himself.
    // And what he already stood half inside of, because he called his plane to a wood, holds nothing back at all: there is no way out of it. That holds for
    // where he was put, all at once. Where he worked himself in, wedged and trying, it goes on holding him: a jet that had crept half a metre into a
    // house front went three metres through it.
    const auto keep=[&](const Dent& d) { return through && d.was>std::max(.5,yielded+.1) && !d.shore?std::max(d.was,d.deep):std::max(std::min(d.shore && g.jam<5.?0.:given,d.deep),d.was>.03?std::max(Skin,d.was-(d.shore?std::min(6.,1.+12.*d.was):wants?std::min(2.5,.3+5.*d.was):0.)*dt):Skin); };
    Dent felt[8];
    int feels=0;
    const auto each=[&](auto&& see) {
        for(int k=0;k<many;k++) {
            const Block& b=near[k];
            for(int r=0;r<o.count;r++) {
                Dent d;
                if(Meets(o.rims[r],p,o.reach,b) && Dented(o.rims[r],p,was,b,d)) { d.post=which[k]<-1?-2-which[k]:-1; see(d); }
            }
        }
        if(rails) Tracks(g,o,p,was,see);
        if(shaft) Sides(*shaft,o,p,was,see);
        // (Where he comes down onto land in a jump he is over it, not against it.)
        if(shore) Banks(o,p,was,[&](const Dent& d) { if(!g.airborne || (d.was<.3 && Terrain(d.x,d.y)>was.z+Side)) see(d); });
    };
    {
        double sunk=0.; each([&](const Dent& d) { if(!d.shore) sunk=std::max(sunk,d.was); });
        if(sunk>inside+.3) through=true; else if(sunk<.3) through=false;
        inside=sunk;
    }
    const auto solve=[&] {
        for(int pass=0;pass<8;pass++) {
            bool any=false;
            each([&](const Dent& d) {
                const double much=d.deep-keep(d);
                if(much<=1e-5) return;
                any=true;
                const double arm=(d.x-p.x)*d.ny-(d.y-p.y)*d.nx,push=much/(1.+arm*arm/stiff);
                p.x+=d.nx*push; p.y+=d.ny*push;
                p.yaw=Wrap(p.yaw+arm/stiff*push);
                int k=0;
                while(k<feels && felt[k].nx*d.nx+felt[k].ny*d.ny<.98) ++k;
                if(k<8) { felt[k]=d; feels=std::max(feels,k+1); }
            });
            if(!any) return true;
        }
        double left=0.;
        each([&](const Dent& d) { left=std::max(left,d.deep-std::max({.03,d.was+1e-4,given+.01})); });        // (a centimetre more than it was, at every step, is half a metre in a second)
        return left<=0.;
    };
    // A boat that is coming round against a bank does not let its rudder take that back (`aground`, below).
    if(std::abs(aground)>=.4 && g.Sailing() && effort>.4 && std::abs(p.speed)<4. && Wrap(p.yaw-was.yaw)*aground<0.) p.yaw=was.yaw;
    const Pose want=p;
    const double radius=g.Radius(ride);
    const auto fits=[&] {
        if(p.x==want.x && p.y==want.y) return true;
        if(g.Hits(was,p.x,p.y,p.z,radius)) return false;
        if(g.Sailing()) return true;
        const double here=g.Floor(p.x,p.y,p.z),there=g.Floor(want.x,want.y,p.z);
        // In the air too: beside the bore of a tunnel lies the mountain, and he would land on top of that at once.
        return g.airborne?here<=std::max(p.z,there)+.5:std::abs(here-there)<.5;
    };
    bool good=solve();
    // Whoever keeps pushing against a pole or a sign, slowly, sees it give way. Not a tree: that takes a run.
    int post=-1;
    for(int k=0;k<feels;k++) if(felt[k].post>=0) { const Brittle kind=frails[size_t(felt[k].post)].kind; if(kind!=Brittle::Tree && kind!=Brittle::Oak && kind!=Brittle::Chimney) post=felt[k].post; }
    if(post>=0 && std::max(c.go,c.brake)>.4) {
        pressed=post==pushed?pressed+dt:0.; pushed=post;
        if(pressed>.4) { pressed=0.; pushed=-1; Topple(g,post,way*1.6*std::cos(p.yaw),way*1.6*std::sin(p.yaw),1.6); }
    } else pressed=std::max(0.,pressed-.5*dt);
    // Coming round on a slope his tail goes up on the one side and down on the other: not into what he was still clear of. Also when nothing pushes him aside,
    // for in plan he was below it (or over it) already.
    if(!feels) { if(bool over=false,under=false; !g.airborne && !g.Sailing() && p.yaw!=clear.yaw && news(over,under)) p=clear; beach(); return; }
    squeezed=false;
    for(int a=0;a<feels;a++) for(int b=0;b<a;b++) squeezed|=felt[a].nx*felt[b].nx+felt[a].ny*felt[b].ny<-.2;
    for(int k=0;k<feels;k++) if(effort>.4 && (felt[k].nx*std::cos(p.yaw)+felt[k].ny*std::sin(p.yaw))*way<-.6) { leaned=std::min(1.,leaned+2.*dt); break; }
    good=good && fits();
    // Between two things: only the turn, only the way on, or neither.
    if(!good) { p=want; p.x=was.x; p.y=was.y; good=solve() && fits(); }
    if(!good) { p=want; p.yaw=was.yaw; good=solve() && fits(); }
    // Something large that already stood in two things at once (he calls it, and there is no better place) cannot come out of both
    // together. It may go on as long as it does not get any deeper.
    if(!good) {
        double then=0.,now=0.;
        p=want;
        each([&](const Dent& d) { then=std::max(then,d.was); now=std::max(now,d.deep); });
        good=then>.12 && (now<then+1e-4 || now<given+.02) && fits();
    }
    if(!good) { p=want; p.x=was.x; p.y=was.y; p.yaw=was.yaw; }
    if(bool over=false,under=false; !g.airborne && !g.Sailing() && (p.yaw!=clear.yaw || p.x!=clear.x || p.y!=clear.y) && news(over,under)) { p=was; p.speed=0.; }
    // With the throttle down against a bank a boat comes round by itself until it lies along it, and so he sails on: to the nearest side, or
    // straight on against it to the side he steers to. In a canal that is narrower than his boat is long there is no other way out.
    if(shore && !g.airborne && effort>.4 && std::abs(p.speed)<4.) {
        const Dent* bank=nullptr;
        for(int k=0;k<feels;k++) if(felt[k].shore && (!bank || (felt[k].nx*std::cos(p.yaw)+felt[k].ny*std::sin(p.yaw))*way<(bank->nx*std::cos(p.yaw)+bank->ny*std::sin(p.yaw))*way)) bank=&felt[k];
        const double hx=std::cos(p.yaw)*way,hy=std::sin(p.yaw)*way,facing=bank?hx*bank->nx+hy*bank->ny:1.,cross=bank?hx*bank->ny-hy*bank->nx:0.;
        if(facing<-.05) {
            // Something as long as a ferry needs a while for that: once it is coming round it goes on to that side, whatever he does with the
            // rudder. The sign of `aground` is that side.
            if(std::abs(aground)<.4) {
                if(clearing==0. || std::abs(cross)>.35) clearing=cross<0.?-1.:1.;
                if(std::abs(cross)<.35 && std::abs(c.steer)>.25) clearing=c.steer*way>0.?1.:-1.;
            } else clearing=aground<0.?-1.:1.;
            const bool set=std::abs(aground)>=.4;
            comes();
            stuck=std::max(stuck,.4);
            twist+=(clearing*(set?1.5:1.1)-twist)*(1.-std::exp(-dt*6.));
        } else afloat();
    } else afloat();
    // What drove him into it stops there.
    double vx=p.speed*std::cos(want.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(want.yaw-g.motion.slip)+kickY;
    const double before=g.Driving()?g.motion.yawRate:0.;
    double spin=before+twist,into=0.;
    for(int pass=0;pass<2;pass++) for(int k=0;k<feels;k++) {
        const Dent& d=felt[k];
        const double rx=d.x-p.x,ry=d.y-p.y,arm=rx*d.ny-ry*d.nx,closing=-((vx-spin*ry)*d.nx+(vy+spin*rx)*d.ny);
        if(closing<=.01) continue;
        into=std::max(into,closing);
        const double j=closing/(1.+arm*arm/stiff);
        vx+=d.nx*j; vy+=d.ny*j; spin+=arm/stiff*j;
    }
    if(into<=0.) return;
    if(into>6. && std::any_of(felt,felt+feels,[](const Dent& d) { return d.land; })) {
        if(into>std::max(BoatLimit,1.05*g.Ride().drive.top)) { Boom(g); return; }          // as fast as that against a rock
        if(crunch<=0.) Hurt(g,into);
    }
    Steer(g,vx,vy);
    const double turned=spin-before-twist;
    if(g.Driving()) g.motion.yawRate+=turned; else twist=std::clamp(twist+turned,-2.4,2.4);
    if(into>1.5 && g.bounceCooldown<=0.) { g.sound=Cue::Thud; g.bounceCooldown=.6; }
    else g.bounceCooldown=std::max(g.bounceCooldown,.1);
    if(into>Tap && crunch<=0.) { crunch=.2; Say(Happening::Wall,felt[0].x,felt[0].y,p.z+.6,into,felt[0].nx,felt[0].ny,-1,true); }
}

// ---- He himself, on foot. His own rides where he left them, by their outline; the cars in the street and the lorries at their work,
// by their box with the corners off. Until 22 December 2026 he walked straight through every one of them.
namespace
{
// How deep a round body is in one part of it, and which way is out. Nothing when he is above or below it.
double In(const Rim& rim,const Pose& ride,double x,double y,double z,double radius,double& nx,double& ny)
{
    if(z>=ride.z+rim.high-.05 || z+1.35<=ride.z+rim.low) return 0.;
    const double c=std::cos(ride.yaw),s=std::sin(ride.yaw),u=(x-ride.x)*c+(y-ride.y)*s,v=(y-ride.y)*c-(x-ride.x)*s;
    double out=-1e9; int side=0;
    for(int i=0;i<rim.count;i++) if(const double d=u*rim.nx[i]+v*rim.ny[i]-rim.off[i];d>out) { out=d; side=i; if(out>=radius) return 0.; }
    double mx=rim.nx[side],my=rim.ny[side],deep=radius-out;
    if(out>0.) {
        // Past a corner the way out is away from that corner.
        double best=1e9;
        for(int i=0;i<rim.count;i++) {
            const int j=i+1<rim.count?i+1:0;
            const double ex=rim.x[j]-rim.x[i],ey=rim.y[j]-rim.y[i],t=std::clamp(((u-rim.x[i])*ex+(v-rim.y[i])*ey)/std::max(1e-9,ex*ex+ey*ey),0.,1.);
            const double qx=u-rim.x[i]-t*ex,qy=v-rim.y[i]-t*ey,d=std::hypot(qx,qy);
            if(d<best) { best=d; if(d>1e-6) { mx=qx/d; my=qy/d; } }
        }
        deep=radius-best;
    }
    nx=mx*c-my*s; ny=mx*s+my*c;
    return std::max(0.,deep);
}
Rim Boxed(double halfL,double halfW,double high)
{
    Rim r; r.low=.15; r.high=high; r.count=8;
    const double k=.3,x[8]={halfL,halfL,halfL-k,k-halfL,-halfL,-halfL,k-halfL,halfL-k},y[8]={k-halfW,halfW-k,halfW,halfW,halfW-k,k-halfW,-halfW,-halfW};
    for(int i=0;i<8;i++) { r.x[i]=x[i]; r.y[i]=y[i]; }
    for(int i=0;i<8;i++) { const int j=(i+1)%8; const double ex=x[j]-x[i],ey=y[j]-y[i],size=std::hypot(ex,ey); r.nx[i]=ey/size; r.ny[i]=-ex/size; r.off[i]=x[i]*r.nx[i]+y[i]*r.ny[i]; }
    return r;
}
}
void Crash::Around(const Game& g,double x,double y,double reach,const std::function<void(const Rim&,const Pose&)>& see) const
{
    for(int v=1;v<VehicleCount;v++) {
        const Pose& q=g.fleet[size_t(v)];
        if(!g.present[size_t(v)] || v==int(g.active) || v==lost || std::abs(q.x-x)>45. || std::abs(q.y-y)>45.) continue;
        bool rolls=false; for(const Loose& l:loose) rolls|=l.owner==Owner::Ride && l.id==v;
        const Outline& o=OutlineOf(g.Ride(Vehicle(v)));
        if(!rolls && g.Ride(Vehicle(v)).wagen) {                // and what hangs behind it
            wagen::Slab behind[wagen::MostWagons];
            for(int i=0,n=wagen::Behind(g,v,behind);i<n;i++) if(const wagen::Slab& w=behind[i];std::hypot(w.x-x,w.y-y)<w.halfL+w.halfW+reach) {
                Pose at; at.x=w.x; at.y=w.y; at.z=w.z; at.yaw=w.yaw; see(Boxed(w.halfL,w.halfW,w.high),at);
            }
        }
        if(rolls || std::hypot(q.x-x,q.y-y)>o.reach+reach) continue;
        for(int k=0;k<o.count;k++) see(o.rims[k],q);
    }
    if(roads) for(int i:close) {
        const Driver& car=roads->Cars()[size_t(i)];
        if(car.loose || std::abs(car.p.x-x)>9. || std::abs(car.p.y-y)>9.) continue;
        const Body2 b=ShapeOf(car); see(Boxed(b.halfL,b.halfW,b.high),car.p);
    }
    for(const Extra& e:extras) if(e.on && !e.gone && std::abs(e.p.x-x)<12. && std::abs(e.p.y-y)<12.) see(Boxed(e.halfL,e.halfW,e.mass>5.?3.:1.5),e.p);
}
bool Crash::Parked(const Game& g,const Pose& from,double x,double y,double z,double radius) const
{
    bool found=false;
    Around(g,x,y,radius,[&](const Rim& rim,const Pose& q) {
        double nx,ny; if(found) return;
        const double deep=In(rim,q,x,y,z,radius,nx,ny);
        // Once inside he may always move out.
        found=deep>1e-6 && deep>In(rim,q,from.x,from.y,z,radius,nx,ny)+1e-7;
    });
    return found;
}
int Crash::Parking(const Game& g,double x,double y,double z,double radius,double (&out)[3][3],int count) const
{
    Around(g,x,y,radius,[&](const Rim& rim,const Pose& q) {
        double nx=0.,ny=0.; const double deep=In(rim,q,x,y,z,radius,nx,ny);
        if(deep<=0. || (count==3 && out[2][2]>=deep)) return;
        int at=std::min(count,2);
        for(;at>0 && out[at-1][2]<deep;at--) for(int k=0;k<3;k++) out[at][k]=out[at-1][k];
        out[at][0]=nx; out[at][1]=ny; out[at][2]=deep;
        count=std::min(3,count+1);
    });
    return count;
}
double Crash::Under(const Game& g,double x,double y,double z) const
{
    double low=1e9;
    Around(g,x,y,.28,[&](const Rim& rim,const Pose& q) {
        double nx,ny; const double at=q.z+rim.low;
        if(at>z+1. && at<low && In(rim,q,x,y,at,.28,nx,ny)>0.) low=at;
    });
    return low;
}
// After his step: whoever got into one all the same (it came to him, he called it, he fell onto it) is put beside it, quickly but not
// at once; and from above he bounces off the roof.
void Crash::Afoot(Game& g,const Pose& was,const Control& c,double dt)
{
    if(g.active!=Foot || g.hoist>0. || g.riding>=0 || g.Hauled()) return;
    Pose& p=g.fleet[Foot];
    double best=.02,ox=0.,oy=0.;
    Around(g,p.x,p.y,.28,[&](const Rim& rim,const Pose& q) {
        double nx=0.,ny=0.; const double roof=q.z+rim.high;
        double deep=In(rim,q,p.x,p.y,p.z,.28,nx,ny);
        if(g.airborne && p.vz<=0. && was.z>=roof-.12 && p.z<roof+.02 && In(rim,q,p.x,p.y,roof-.3,.28,nx,ny)>.1) { p.z=roof+.02; p.vz=2.4; deep=In(rim,q,p.x,p.y,roof-.3,.28,nx,ny); }
        else if(deep<=0. && g.airborne && p.z<roof+.9) deep=In(rim,q,p.x,p.y,roof-.3,.28,nx,ny);      // on his way off it
        if(deep>best) { best=deep; ox=nx; oy=ny; }
    });
    // He swims against the hull of the boat he just left: the water carries him along it, to the nearer end, and he need not find out how.
    if(g.Swimming() && (c.go!=0. || c.steer!=0. || c.brake!=0.)) {
        const double way=c.viewYaw+std::atan2(c.steer,c.go-c.brake),hx=std::cos(way),hy=std::sin(way);
        double tx=0.,ty=0.,mx=0.,my=0.,near=0.;
        Around(g,p.x,p.y,.4,[&](const Rim& rim,const Pose& q) {
            double nx=0.,ny=0.;
            const double deep=In(rim,q,p.x,p.y,p.z,.42,nx,ny);
            if(deep<=near || nx*hx+ny*hy>-.02) return;
            near=deep;
            // Along it the way he goes already, and when that is neither: past the side of the boat on which he is.
            const double side=(p.x-q.x)*-hy+(p.y-q.y)*hx,s=hx*-ny+hy*nx+(side*(nx*hx+ny*hy)>0.?.6:-.6);
            tx=-ny*(s>0.?1.:-1.); ty=nx*(s>0.?1.:-1.); mx=nx; my=ny;
        });
        for(double off:{0.,.4,1.}) if(tx!=0. || ty!=0.) {          // round the bow a little further off
            const double x=p.x+(tx+mx*off)*1.5*dt,y=p.y+(ty+my*off)*1.5*dt;
            if(!g.Hits(p,x,y,p.z,.28,true)) { p.x=x; p.y=y; break; }
        }
    }
    if(best<=.02) return;
    const double push=std::min(best,3.2*dt); double x=p.x+ox*push,y=p.y+oy*push;
    // Off the wing, and not into the hull beside it: then along the hull.
    if(Parked(g,p,x,y,p.z,.28)) {
        double hold=0.,hx=0.,hy=0.;
        Around(g,x,y,.28,[&](const Rim& rim,const Pose& q) { double nx=0.,ny=0.; const double deep=In(rim,q,x,y,p.z,.28,nx,ny); if(deep>hold && nx*ox+ny*oy<.98) { hold=deep; hx=nx; hy=ny; } });
        x+=hx*hold; y+=hy*hold;
    }
    bool wall=false; Walls(g.walls).Near(x,y,.28,[&](int i) { const Block& b=g.walls[size_t(i)]; wall|=b.At(p.z) && !b.deck && b.top>p.z+.55 && b.Touches(x,y,.27) && !b.Leaves(p.x,p.y,x,y,.27); });
    if(!wall && std::abs(g.Stand(x,y,p.z)-g.Stand(p.x,p.y,p.z))<.6) { p.x=x; p.y=y; }
}
}
