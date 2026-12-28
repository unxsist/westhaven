// The magic pencil: what his hand does, the trains on the lines, and what stays. See IslandPotlood.h.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"
#include <cstdio>
#include <cstdlib>
#include <random>

namespace island
{
namespace pen
{
namespace
{
constexpr double Weight=9.81;
double Kept(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Sea(double x,double y) { return std::max(0.,Surface(x,y)); }

// The front of the train after so many seconds, by the table in the nodes.
struct Timing {
    const Line& l; int n,a,count;
    explicit Timing(const Line& line) : l(line),n(int(line.nodes.size())),a(line.Station()),count(line.closed?n:n-1-a) {}
    const Node& at(int k) const { return l.nodes[size_t((a+k)%n)]; }
    double t(int k) const { return k>=count?l.lasts:at(k).t; }
    double v(int k) const { return k>=count && l.closed?0.:at(k).v; }
};
}

double When(const Line& l,double seconds)
{
    const int n=int(l.nodes.size());
    if(n<4) return 0.;
    const Timing w(l);
    if(seconds<=0.) return w.a;
    if(seconds>=l.lasts) return w.a+w.count-(l.closed?0.:(l.end==Line::End::Halt?1.:0.));
    int lo=0,hi=w.count;
    while(hi-lo>1) { const int m=(lo+hi)/2; if(w.t(m)<=seconds) lo=m; else hi=m; }
    // Within a metre it speeds up evenly.
    const double t0=w.t(lo),t1=w.t(hi),v0=w.v(lo),v1=w.v(hi),d=std::max(1e-6,t1-t0),q=(seconds-t0)/d;
    const double part=(v0*q+.5*(v1-v0)*q*q)/std::max(1e-6,.5*(v0+v1));
    return w.a+lo+Kept(part,0.,1.);
}

Node Pencil::Car(const Line& l,int car) const { return At(l,l.train.s-car*Of(l.sort).gap); }

Perched Pencil::Place(const Line& l,int which) const
{
    const Spec& s=Of(l.sort);
    const Node p=Car(l,which/std::max(1,s.seats));
    const double hand=s.seats>1?(which%s.seats?.42:-.42):0.,low=l.sort==Sort::Rainbow?.87:l.sort==Sort::Road?.68:l.sort==Sort::Zip?-.25:Watery(l.sort)?-.34:-.42;
    const double rx=p.uy*p.fz-p.uz*p.fy,ry=p.uz*p.fx-p.ux*p.fz,rz=p.ux*p.fy-p.uy*p.fx;
    const double back=l.sort==Sort::Rainbow?-.12:l.sort==Sort::Road?-.10:Watery(l.sort) || l.sort==Sort::Zip?-.06:-.25;      // his chair stands a little behind the middle of the car
    return {p.x+rx*hand+p.ux*low+p.fx*back,p.y+ry*hand+p.uy*low+p.fy*back,p.z+rz*hand+p.uz*low+p.fz*back,p.fx,p.fy,p.fz,p.ux,p.uy,p.uz};
}

int Beside(const Line& l,int seat)
{
    const int seats=std::max(1,Of(l.sort).seats),all=std::min(8,seats*l.Cars()),next=seats>1?seat^1:seat+1<all?seat+1:seat-1;
    return next<0 || next>=all || l.taken[next]>=0?-1:next;
}
bool Covers(const Pencil& all,double x,double y)
{
    // Nothing grows on earth that is still moving.
    if(const auto& mounds=all.Table().mounds;!mounds.empty()) if(const auto it=mounds.find(MoundName(SquareOf(x),SquareOf(y)));it!=mounds.end() && it->second.moves && all.Raise(x,y)>.05) return true;
    if(all.lines.empty()) return false;
    bool found=false; const double ground=Surface(x,y)+all.Raise(x,y,true);
    all.Around(x,y,5.,[&](const Line& l,size_t i) {
        if(found || l.open || l.sort==Sort::Hill) return;
        const Node& d=l.nodes[i]; const Spec& s=Of(l.sort); const double wide=(d.tag&(PlanksLeft|PlanksRight|RampLeft|RampRight))?BerthOut:s.half,low=d.z-s.heart-s.below-ground;
        found=low<.9 && d.z+s.above>ground && (d.x-x)*(d.x-x)+(d.y-y)*(d.y-y)<(wide+.7)*(wide+.7);
    });
    return found;
}

double Pencil::Pace() const { const Line* l=Riding(); return l?l->train.v:0.; }
int Pencil::Metres() const { size_t all=0; for(const Line& l:lines) all+=l.nodes.size(); return int(all); }

Pencil::Pencil() : desk(std::make_shared<Desk>()) {}
void Pencil::Roads(const std::vector<Strip>& strips)
{
    desk->world.Roads(strips);
    desk->grid.resize(size_t(CellsX*CellsY)); desk->stakes.resize(size_t(CellsX*CellsY));       // now, while the game is loading, and not under his first line
}

// ---- Where everything is.
void Pencil::Enter(int index,size_t from)
{
    if(desk->grid.empty()) { desk->grid.resize(size_t(CellsX*CellsY)); desk->stakes.resize(size_t(CellsX*CellsY)); }
    const Line& l=lines[size_t(index)];
    for(size_t i=from;i<l.nodes.size();i++) if(const int c=CellOf(l.nodes[i].x,l.nodes[i].y);c>=0) { if(desk->grid[size_t(c)].empty()) desk->filled.push_back(c); desk->grid[size_t(c)].push_back(uint32_t(index)<<16|uint32_t(i)); }
}
void Pencil::Grid()
{
    for(int c:desk->filled) { desk->grid[size_t(c)].clear(); desk->stakes[size_t(c)].clear(); }
    desk->filled.clear();
    for(size_t i=0;i<lines.size();i++) {
        const Line& l=lines[i];
        // Of the one under the pencil only what is firm.
        if(l.open) { const size_t all=l.nodes.size(); std::vector<Node>& nodes=lines[i].nodes; std::vector<Node> tail(nodes.begin()+int(std::min(all,l.firm)),nodes.end()); nodes.resize(std::min(all,l.firm)); Enter(int(i),0); nodes.insert(nodes.end(),tail.begin(),tail.end()); }
        else Enter(int(i),0);
        for(size_t k=0;k<l.posts.size();k++) if(!l.posts[k].kind) {
            const Post& p=l.posts[k];
            const int steps=1+int(std::hypot(p.bx-p.ax,p.by-p.ay)/Cell);
            int was=-1;
            for(int j=0;j<=steps;j++) if(const int c=CellOf(p.ax+(p.bx-p.ax)*j/steps,p.ay+(p.by-p.ay)*j/steps);c>=0 && c!=was) { was=c; if(desk->grid[size_t(c)].empty() && desk->stakes[size_t(c)].empty()) desk->filled.push_back(c); desk->stakes[size_t(c)].push_back(uint32_t(i)<<16|uint32_t(k)); }
        }
    }
    ++changed;
}

bool Pencil::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(lines.empty() || desk->stakes.empty()) return false;
    const double far=radius+.8;
    const int i0=int((x-far+GridX)/Cell),i1=int((x+far+GridX)/Cell),j0=int((y-far+GridY)/Cell),j1=int((y+far+GridY)/Cell);
    for(int j=std::max(0,j0);j<=j1 && j<CellsY;j++) for(int i=std::max(0,i0);i<=i1 && i<CellsX;i++)
        for(uint32_t k:desk->stakes[size_t(j*CellsX+i)]) {
            const Line& l=lines[k>>16]; const Post& p=l.posts[k&0xffff];
            // Whoever drives up over it has his nose above its top while his middle is still lower.
            if(z+tall<p.az || z>p.bz-(Deck(l.sort)?3.:0.)) continue;
            const double t=Kept((z+tall*.5-p.az)/std::max(.1,p.bz-p.az),0.,1.),px=p.ax+(p.bx-p.ax)*t,py=p.ay+(p.by-p.ay)*t,room=radius+p.r;
            const double d=(x-px)*(x-px)+(y-py)*(y-py);
            if(d>=room*room) continue;
            // Already against it: only further in is shut.
            if(from) { const double e=(from->x-px)*(from->x-px)+(from->y-py)*(from->y-py); if(e<room*room && d>=e) continue; }
            return true;
        }
    return false;
}

double Pencil::Floor(double x,double y,double z,double under) const
{
    double f=under;
    // A hill lifts whatever stands on the ground, however deep it would be in there: nobody is ever inside.
    if(!desk->mounds.empty()) if(const double up=Raise(x,y);up>0.) if(const double land=Surface(x,y);z>land-1.2) f=std::max(f,std::abs(under-land)<.7?under+up:land+up);
    if(carpet.on) {
        const double dx=x-carpet.x,dy=y-carpet.y,c=std::cos(carpet.yaw),d=std::sin(carpet.yaw),along=dx*c+dy*d,aside=dy*c-dx*d;
        if(std::abs(along)<13. && std::abs(aside)<5.) if(const double q=carpet.z+carpet.grade*along;q>f && q<=z+1.1) f=q;
    }
    if(lines.empty()) return f;
    Around(x,y,5.2,[&](const Line& l,size_t i) {
        const uint16_t berth=l.nodes[i].tag&(PlanksLeft|PlanksRight|RampLeft|RampRight);
        if(!Deck(l.sort) && !berth) return;
        const size_t n=l.nodes.size(); if((i+1>=n && !l.closed) || (l.open && i+1>=l.firm)) return;       // what is firm carries, also while he is still drawing the rest: his father drives right behind the pencil
        const Node &a=l.nodes[i],&b=l.nodes[i+1<n?i+1:0];
        const double dx=b.x-a.x,dy=b.y-a.y,d=std::max(1e-9,dx*dx+dy*dy),t=((x-a.x)*dx+(y-a.y)*dy)/d;
        if(t<-.02 || t>1.02) return;
        const double side=((x-a.x)*dy-(y-a.y)*dx)/-std::sqrt(d),half=Of(l.sort).half-.1;
        if(berth) {
            if(std::abs(side)<BerthIn || std::abs(side)>BerthOut || !(berth&(side>0.?PlanksRight|RampRight:PlanksLeft|RampLeft))) return;
            const bool ramp=(berth&(side>0.?RampRight:RampLeft))!=0; const double q=a.z+(b.z-a.z)*t-BerthDown(l.sort)-(ramp?(double(i)+t-l.Station()-3.)*BerthSlope:0.);
            if(q>f && q<=z+.6) f=q;
            return;
        }
        if(std::abs(side)>half) return;
        const double ga=a.fz/std::max(.2,std::hypot(a.fx,a.fy))*std::sqrt(d),gb=b.fz/std::max(.2,std::hypot(b.fx,b.fy))*std::sqrt(d);
        const double h=(1.+2.*t)*(1.-t)*(1.-t)*a.z+t*(1.-t)*(1.-t)*ga+t*t*(3.-2.*t)*b.z+t*t*(t-1.)*gb;
        const double q=h-side*std::tan(a.lean+(b.lean-a.lean)*t)-Bed(l.sort);
        if(q>f && q<=z+.6) f=q;
    });
    return f;
}

// ---- What holds it up.
bool Hold(const Game& g,const Pencil& all,Line& l,Prop& job,int most)
{
    if(!job.begun) l.posts.clear();
    const Spec& s=Of(l.sort);
    const int n=int(l.nodes.size());
    if(n<4 || l.sort==Sort::Rainbow || l.sort==Sort::Hill) return true;
    const double foot=s.heart+s.below*.6,gap=l.sort==Sort::Mine?5.:l.sort==Sort::Road?17.:l.sort==Sort::River?12.:l.sort==Sort::Lamps?9.:l.sort==Sort::Zip?1.e9:9.;
    // What it can stand on: the ground, or a roof that is big enough.
    const auto base=[&](double x,double y,double z) {
        double f=Surface(x,y)+all.Raise(x,y,true);
        g.crash.Walls(g.walls).Near(x,y,0.,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.top>f && b.top<z && b.halfX>1.5 && b.halfY>1.5 && b.Away(x,y)<-.3) f=b.top; });
        return f;
    };
    const auto stands=[&](double x,double y,double z,double bx,double by,double bz,int own) {
        double h=0.,along=0.,side=0.;
        if(all.Table().world.Road(x,y,1.1,h) && std::abs(h-z)<4.) return false;
        if(RailNear(x,y,4.4,along,side,h) && std::abs(h-z)<6.) return false;
        // Not through a wall, nor through another line.
        const double long_=std::max(.1,std::sqrt((bx-x)*(bx-x)+(by-y)*(by-y)+(bz-z)*(bz-z)));
        for(double d=.6;d<long_-.8;d+=1.5) {
            const double t=d/long_,px=x+(bx-x)*t,py=y+(by-y)*t,pz=z+(bz-z)*t; bool hit=false;
            if(d<12.) g.crash.Walls(g.walls).Near(px,py,.3,[&](int i) { const Block& b=g.walls[size_t(i)]; hit=hit || (pz<b.top && pz>b.low && b.Touches(px,py,.3)); });
            if(hit) return false;
            all.Around(px,py,4.,[&](const Line& o,size_t i) {
                const Spec& q=Of(o.sort); const Node& m=o.nodes[i];
                const bool self=o.id==l.id; if(self && (std::abs(int(i)-own)<9 || (l.closed && std::abs(int(i)-own)>n-9))) return;
                if(pz>m.z+q.above || pz<m.z-q.heart-q.below) return;
                if((m.x-px)*(m.x-px)+(m.y-py)*(m.y-py)<(q.half+.35)*(q.half+.35)) hit=true;
            });
            if(hit) return false;
        }
        return true;
    };
    const auto put=[&](int i,double reach) {
        const Node& d=l.nodes[size_t(i)];
        const double tx=d.x-d.ux*foot,ty=d.y-d.uy*foot,tz=d.z-d.uz*foot,flat=std::max(.05,std::hypot(d.fx,d.fy)),rx=-d.fy/flat,ry=d.fx/flat;
        for(double off:{0.,.35,-.35,.6,-.6,1.}) {
            const double w=off*reach,x=tx+rx*w,y=ty+ry*w,z=base(x,y,tz-.4),h=tz-z;
            if(h<.25) return true;                                         // it lies on the ground there
            if(std::abs(w)>h*1.3+.1 || z<-32. || h>58.) continue;
            if(!stands(x,y,z,tx,ty,tz,i)) continue;
            l.posts.push_back({x,y,z,tx,ty,tz,Kept(.17+h*.0065,.17,.42),0});
            return true;
        }
        return false;
    };
    if(l.sort==Sort::Zip) {
        // A mast at either end and one every fifty metres, between his cable and the one that comes back (IslandPotloodShow.cpp); beside the road if the cable ends over it.
        constexpr double Between=1.4,Up=2.35;
        const int spans=std::max(1,int(std::lround((n-1)/50.)));
        for(int k=0;k<=spans;k++) {
            const int i=int(std::lround(double(n-1)*k/spans)); const Node& d=l.nodes[size_t(i)]; const double flat=std::max(.05,std::hypot(d.fx,d.fy)),rx=-d.fy/flat,ry=d.fx/flat,tx=d.x+rx*Between,ty=d.y+ry*Between,tz=d.z+Up; bool put_=false;
            for(double w:{0.,1.6,-2.9,3.,-4.5,5.,-6.5,7.5}) {
                const double x=tx+rx*w,y=ty+ry*w,z=base(x,y,d.z-1.),h=tz-z;
                if(z<-32. || h>58. || !stands(x,y,z,tx,ty,tz,i)) continue;
                l.posts.push_back({x,y,z,tx,ty,tz,Kept(.17+h*.0065,.2,.42),0}); put_=true; break;
            }
            // In the middle it can do without; at an end balloons hold it.
            if(!put_ && (k==0 || k==spans)) l.posts.push_back({tx,ty,tz,tx,ty,tz,.2,1});
        }
        return true;
    }
    if(!job.begun) { job.begun=true; job.free=gap*.6; }
    double& free=job.free;
    const int stop=most<n-job.at?job.at+most:n;
    for(int i=job.at;i<stop;i++) {
        const Node& d=l.nodes[size_t(i)];
        if(d.tag&(Looping|Air|Tunnel) || d.nz<.3) { free=std::max(free,gap*.6); continue; }
        free+=1.;
        if(free<gap) continue;
        const double h=d.z-foot-base(d.x,d.y,d.z-foot-.4);
        if(h<.25) { free=gap-2.; continue; }
        if(put(i,14.)) { free=0.; continue; }
        // No foot anywhere here. A little further on; and if that does not help, balloons hold it up.
        if(free>gap*1.9 && !(d.tag&Wet)) { l.posts.push_back({d.x,d.y,d.z,d.x-d.ux*foot,d.y-d.uy*foot,d.z-d.uz*foot,.2,1}); free=0.; }
    }
    job.at=stop;
    if(stop<n) return false;
    // A looping has a leg on either side.
    for(int i=1;i+1<n;i++) {
        const Node &a=l.nodes[size_t(i-1)],&d=l.nodes[size_t(i)],&b=l.nodes[size_t(i+1)];
        if(!(d.tag&Looping) || std::abs(d.fz)<std::abs(a.fz) || std::abs(d.fz)<=std::abs(b.fz) || std::abs(d.fz)<.95) continue;
        const double ox=-d.nx,oy=-d.ny,tx=d.x+ox*foot,ty=d.y+oy*foot;
        for(double w:{1.6,3.2,5.,0.8}) {
            const double x=tx+ox*w,y=ty+oy*w,z=base(x,y,d.z-1.);
            if(d.z-z>60. || z<-32. || !stands(x,y,z,tx,ty,d.z,i)) continue;
            l.posts.push_back({x,y,z,tx,ty,d.z,.3,0});
            break;
        }
    }
    return true;
}

// The planks where he gets in. Not where a road, a rail, a wall or another line is in the way.
void Moor(const Game& g,const Pencil& all,Line& l)
{
    for(Node& d:l.nodes) d.tag&=uint16_t(~(PlanksLeft|PlanksRight|RampLeft|RampRight));
    const int n=int(l.nodes.size()),stop=l.Station(),last=stop+3;
    if((l.sort!=Sort::Coaster && l.sort!=Sort::Slide && l.sort!=Sort::Mine) || n<last+12) return;
    double high=0.;
    const auto free=[&](int i,int side,double down,bool ramp) {
        const Node& d=l.nodes[size_t(i)];
        if(d.tag&(Looping|Air|Tunnel|Wet) || std::abs(d.fz)>.3 || d.nz<.9) return false;
        const double flat=std::max(.05,std::hypot(d.fx,d.fy)),rx=-d.fy/flat,ry=d.fx/flat,z=d.z-down;
        for(double w:{BerthIn+.1,(BerthIn+BerthOut)*.5,BerthOut}) {
            const double x=d.x+rx*w*side,y=d.y+ry*w*side,ground=Surface(x,y)+all.Raise(x,y,true); double h=0.,along=0.,off=0.; bool hit=false;
            if(!ramp) high=std::max(high,z-ground);
            if(ground>z+(ramp?3.:.25)) return false;
            if(all.Table().world.Road(x,y,.8,h) && z-h>-2. && z-h<4.6) return false;
            if(RailNear(x,y,3.2,along,off,h) && z-h>-2. && z-h<5.5) return false;
            g.crash.Walls(g.walls).Near(x,y,.35,[&](int k) { const Block& b=g.walls[size_t(k)]; hit=hit || (z+1.9>b.low && z+.05<b.top && b.Touches(x,y,.35)); });
            if(hit) return false;
            all.Around(x,y,5.,[&](const Line& o,size_t k) {
                if(o.id==l.id && (std::abs(int(k)-i)<14 || (l.closed && std::abs(int(k)-i)>n-14))) return;
                const Spec& q=Of(o.sort); const Node& m=o.nodes[k];
                if(m.z-q.heart-q.below<z+2. && m.z+q.above>z && (m.x-x)*(m.x-x)+(m.y-y)*(m.y-y)<(q.half+.5)*(q.half+.5)) hit=true;
            });
            if(hit) return false;
        }
        return true;
    };
    const double down=BerthDown(l.sort);
    for(int side:{-1,1}) {
        high=0.; bool good=true;
        for(int i=0;i<=last && good;i++) good=free(i,side,down,false);
        if(!good) continue;
        for(int i=0;i<last;i++) l.nodes[size_t(i)].tag|=side>0?PlanksRight:PlanksLeft;
        // The ramp, if it is not too high for one.
        const int runs=int(std::ceil(high/BerthSlope))+1; if(high<.3 || high>2.6 || last+runs+2>=n) continue;
        for(int i=0;i<=runs && good;i++) good=free(last+i,side,down+i*BerthSlope,true);
        if(good) for(int i=0;i<runs;i++) l.nodes[size_t(last+i)].tag|=side>0?RampRight:RampLeft;
    }
}

// A magic road keeps his wheels on it: near its edge it turns him back along it, and he never drops off. At its ends, and where
// it lies on the ground, he drives off as he likes.
static void Edge(Game& g,const Pencil& all,double dt)
{
    if(g.active==Foot || g.Aloft() || g.Sailing() || all.lines.empty()) return;
    Pose& v=g.fleet[g.active]; const double wide=g.Ride().width*.5;
    double over=0.,rx=0.,ry=0.,fx=0.,fy=0.;
    all.Around(v.x,v.y,4.8,[&](const Line& l,size_t i) {
        const size_t n=l.nodes.size(); if(!Deck(l.sort) || (l.open && i+1>=l.firm) || n<12 || (!l.closed && (i<4 || i+5>n))) return;
        const Node &a=l.nodes[i],&b=l.nodes[i+1<n?i+1:0]; const double dx=b.x-a.x,dy=b.y-a.y,d=std::max(1e-9,dx*dx+dy*dy),t=((v.x-a.x)*dx+(v.y-a.y)*dy)/d;
        if(t<-.02 || t>1.02) return;
        const double long_=std::sqrt(d),side=(dx*(v.y-a.y)-dy*(v.x-a.x))/long_,room=std::max(.4,Of(l.sort).half-.45-wide),z=a.z+(b.z-a.z)*t-side*std::tan(a.lean);
        if(std::abs(side)<=room || std::abs(side)>Of(l.sort).half+1.2 || v.z<z-1.1 || v.z>z+(g.airborne?9.:1.1)) return;
        const double s=side>0.?1.:-1.,qx=-dy/long_*s,qy=dx/long_*s;
        if(z-Bed(l.sort)-Surface(v.x+qx*2.6,v.y+qy*2.6)-all.Raise(v.x+qx*2.6,v.y+qy*2.6)<.8) return;
        if(std::abs(side)-room>over) { over=std::abs(side)-room; rx=qx; ry=qy; fx=dx/long_; fy=dy/long_; }
    });
    if(over<=0.) return;
    const double back=std::max(std::min(over,dt*(1.5+std::abs(v.speed)*.75)),over-.25); v.x-=rx*back; v.y-=ry*back;
    const double sign=v.speed<0.?-1.:1.,out=(std::cos(v.yaw)*rx+std::sin(v.yaw)*ry)*sign;
    if(out>-.05) { const double along=std::cos(v.yaw)*fx+std::sin(v.yaw)*fy>=0.?1.:-1.,aim=std::atan2(fy*along-ry*.10*sign,fx*along-rx*.10*sign); v.yaw=Wrap(v.yaw+Wrap(aim-v.yaw)*(1.-std::exp(-dt*(2.+std::min(6.,std::abs(v.speed)*.6))))); }
}

// A ride he left on one of his roads is not left hanging in the sky when that road goes: it comes down like a feather. And what stands on ground that rises goes up with it.
static void Bears(Game& g,const Pencil& all,Desk& desk,double dt)
{
    if(all.lines.empty() && desk.mounds.empty() && desk.carried.empty()) return;
    const auto floats=[&](int v) { const Kind k=g.KindOf(Vehicle(v)); return k==Kind::Boat || k==Kind::Walk; };
    const auto held=[&](const Pose& p) {
        bool on=all.Raise(p.x,p.y,true)>.05 || all.Raise(p.x,p.y)>.05;
        if(!on) all.Around(p.x,p.y,5.,[&](const Line& l,size_t i) { const Node& q=l.nodes[i]; on=on || (Deck(l.sort) && std::abs(q.z-Bed(l.sort)-p.z)<2.2 && std::hypot(q.x-p.x,q.y-p.y)<Of(l.sort).half+1.5); });
        return on;
    };
    desk.count-=dt;
    if(desk.count<=0.) {
        desk.count=.25;
        for(int v=0;v<VehicleCount;v++) if(v!=Foot && g.present[size_t(v)] && !floats(v) && std::find(desk.carried.begin(),desk.carried.end(),v)==desk.carried.end() && held(g.fleet[size_t(v)])) desk.carried.push_back(v);
    }
    for(size_t k=desk.carried.size();k-->0;) {
        const int v=desk.carried[k]; Pose& p=g.fleet[size_t(v)];
        if(v==g.active) continue;
        bool gone=!g.present[size_t(v)] || floats(v);
        if(!gone) {
            const double floor=g.Floor(p.x,p.y,p.z+.5);
            if(p.z>floor+.03) {
                p.z=std::max(floor,p.z-dt*std::min(7.,1.5+(p.z-floor)*1.2)); const double ease=std::exp(-dt*2.); p.pitch*=ease; p.bank*=ease; p.speed=p.vz=0.;
                if(p.z<=floor+.03 && floor<.05) { p.z=0.; p=g.Place(g.KindOf(Vehicle(v)),p); p.pitch=p.bank=p.speed=p.vz=0.; }           // nothing but water there: it stands on the nearest shore
            } else if(p.z<floor) p.z=floor;
            gone=std::abs(p.z-floor)<.03 && !held(p);
        }
        if(gone) { desk.carried[k]=desk.carried.back(); desk.carried.pop_back(); }
    }
}

// ---- The point of the pencil.
bool Pencil::Point(const Game& g,const Hand& h,double& x,double& y,double& z)
{
    if(!h.aimed) return false;
    const Pose& me=g.Player();
    const double begin=std::max(0.,(h.eye[0]-me.x)*-h.line[0]+(h.eye[1]-me.y)*-h.line[1]+(h.eye[2]-me.z)*-h.line[2]-2.);
    const auto deep=[&](double at) {
        const double px=h.eye[0]+h.line[0]*at,py=h.eye[1]+h.line[1]*at,pz=h.eye[2]+h.line[2]*at;
        double f=Sea(px,py)+(sort==Sort::Hill?0.:Raise(px,py)); bool in=false;
        g.crash.Walls(g.walls).Near(px,py,0.,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(b.halfX<.8 && b.halfY<.8) return;                  // a trunk or a post: he draws past it
            in=in || (pz<b.top && pz>b.low && b.Touches(px,py));
        });
        return in || pz<f;
    };
    double a=begin+1.5,hit=-1.;
    for(int k=0;k<150 && a<430.;k++) {
        const double b=a+std::max(.5,(a-begin)*.028);
        if(deep(b)) { double lo=a,hi=b; for(int i=0;i<7;i++) { const double c=(lo+hi)*.5; if(deep(c)) hi=c; else lo=c; } hit=hi; break; }
        a=b;
    }
    const bool cable=h.easy && draws && sort==Sort::Zip;     // from here to there: also to the top of a mountain far away
    if(h.easy && hit>begin+(cable?300.:120.)) hit=-1.;
    if(cable) desk->depth=hit>0.?hit:desk->depth;
    else if(!draws || desk->depth<=0.) desk->depth=hit>0. && hit<170.?hit:begin+26.;
    else if(hit>0. && hit<desk->depth*1.32+2.) {
        if(hit>desk->depth*.74-2.) desk->depth=hit;
        else {
            // Something stands before it. In the picture the line goes on behind that: through the hill, and out of it again.
            const double px=h.eye[0]+h.line[0]*desk->depth,py=h.eye[1]+h.line[1]*desk->depth,pz=h.eye[2]+h.line[2]*desk->depth;
            if(pz<Surface(px,py)-45. || pz<-20. || desk->depth-hit>150.) desk->depth=hit;
        }
    }
    desk->depth=Kept(desk->depth,begin+2.,cable?310.:260.);
    x=h.eye[0]+h.line[0]*desk->depth; y=h.eye[1]+h.line[1]*desk->depth; z=h.eye[2]+h.line[2]*desk->depth;
    // Loose ends pull at the point: where he almost touches one in the picture, he touches it.
    desk->caught=false; double nearest=1.e9;
    if(Of(sort).cars && !(h.easy && sort==Sort::Zip)) for(const Line& l:lines) {
        const bool own=l.id==desk->mine;
        // Also what his friend is drawing at this moment: their two points find each other in the air.
        const bool his=l.open && l.owner;
        if(l.closed || l.nodes.size()<(his?4u:12u) || l.sort!=sort || (l.open && !own && !his) || (own && (!draws || desk->drawn<75. || sort==Sort::Zip))) continue;
        for(int end=0;end<(own?1:2);end++) {
            const Node& q=end?l.nodes.back():l.nodes.front(); const double dx=q.x-h.eye[0],dy=q.y-h.eye[1],dz=q.z-h.eye[2],far=dx*h.line[0]+dy*h.line[1]+dz*h.line[2];
            if(far<begin+1. || far>240. || (draws && (far>desk->depth*1.8+6. || far<desk->depth*.55-3.))) continue;
            const double off=std::sqrt(std::max(0.,dx*dx+dy*dy+dz*dz-far*far)),reach=std::min(6.,1.2+far*.035);
            if(off<reach && off/reach<nearest) { nearest=off/reach; x=q.x; y=q.y; z=q.z; desk->caught=true; }
        }
    }
    x=Kept(x,60.-world::TurnX,world::TurnX-60.); y=Kept(y,60.-world::TurnY,world::TurnY-60.);
    return true;
}

// ---- Drawing.
// A finished line under the pencil again: it goes on at its end.
void Pencil::Reopen(Line& l,Weaver& live,std::vector<Raw>& laid,const Raw& to)
{
    for(size_t k=desk->jobs.size();k-->0;) if(desk->jobs[k].id==l.id) desk->jobs.erase(desk->jobs.begin()+int(k));
    laid=l.hand; l.open=true; l.posts.clear();
    live.Begin(l.sort,l.id);
    l.firm=l.nodes.size()>40?l.nodes.size()-12:l.nodes.size();
    if(to.what!=2) {
        // He picks it up a little before its end: what lies beyond that goes, or it would turn back on itself.
        const Node e=l.nodes.back(); const auto past=[&](double x,double y) { return (x-to.x)*e.fx+(y-to.y)*e.fy; };
        while(laid.size()>2 && past(laid.back().x,laid.back().y)>-1.5 && std::hypot(laid.back().x-to.x,laid.back().y-to.y)<24.) laid.pop_back();
        while(l.firm>30 && l.firm+40>l.nodes.size() && past(l.nodes[l.firm-1].x,l.nodes[l.firm-1].y)>-6.) l.firm--;
    }
    const Node& d=l.nodes[l.firm-1]; const double flat=std::max(.05,d.fx*d.fx+d.fy*d.fy);
    Weaver::State& s=live.from; s.set=true; s.x=s.hx=d.x; s.y=s.hy=d.y; s.z=s.hz=d.z; s.yaw=std::atan2(d.fy,d.fx); s.bend=d.bend/flat; s.pitch=std::asin(Kept(d.fz,-1.,1.)); s.arch=d.arch;
    live.hand.push_back(to);
}
void Pencil::Begin(double x,double y,double z)
{
    if(int(lines.size())>=Most || Metres()>MostNodes) { Tell(Did::Full,x,y,z); desk->held=true; return; }
    draws=true; desk->drawn=0.; desk->hop=false; desk->laid.clear(); desk->were.clear();
    // Beside the loose end of a line he goes on with that; a bit further away the train will have to jump.
    int at=-1; double best=46.; desk->ring=false; desk->cut=0;
    if(!(desk->easy && sort==Sort::Zip)) for(size_t i=0;i<lines.size();i++) {
        const Line& l=lines[i];
        if(l.closed || l.open || l.nodes.size()<12 || (on==l.id && l.train.phase==Train::Goes)) continue;
        const Node& e=l.nodes.back(); const double d=std::sqrt((e.x-x)*(e.x-x)+(e.y-y)*(e.y-y)+(e.z-z)*(e.z-z)*.6);
        if(d<(desk->easy && !carpet.on?(l.nodes.size()<size_t(EasyWhole)?6.:0.):l.id==desk->last && desk->since<25. && Of(l.sort).loops?46.:carpet.on?14.:9.) && d<best && l.sort==sort) { best=d; at=int(i); }
    }
    if(at>=0) {
        Line& l=lines[size_t(at)];
        const Raw to{x,y,z,uint8_t(best>12.?2:0),0.};
        desk->were.push_back({l.hand,l.sort,l.look,l.closed,0,l.both || l.owner,l.id});
        if(l.owner) { l.both=true; l.owner=0; }                  // he goes on where his friend stopped: now it is of the two of them
        desk->mine=l.id; Reopen(l,desk->live,desk->laid,to); desk->hop=to.what==2;
        for(const Node& q:l.nodes) (void)q,desk->drawn+=1.;
        desk->cut=int(desk->laid.size());
        { char bit[96]; std::snprintf(bit,sizeof bit,"C %x %d %ld %ld %ld",unsigned(l.key),int(to.what),std::lround(x*10.),std::lround(y*10.),std::lround(z*10.)); Word(bit); }
        if(desk->hop) Tell(Did::Leap,x,y,z,l.id);
        Tell(Did::Begin,x,y,z,l.id);
        Grid();
    } else {
        Line l; l.id=++desk->ids; l.key=Key(); l.sort=sort; l.look=uint8_t(desk->looks++%6); desk->mine=l.id;
        lines.push_back(l);
        { char bit[96]; std::snprintf(bit,sizeof bit,"B %x %d %d %ld %ld %ld",unsigned(l.key),int(l.sort),int(l.look),std::lround(x*10.),std::lround(y*10.),std::lround(z*10.)); Word(bit); }
        desk->live.Begin(sort,l.id);
        desk->live.hand.push_back({x,y,z});
        Tell(Did::Begin,x,y,z,l.id);
    }
    desk->lastX=x; desk->lastY=y; desk->lastZ=z;
}

void Pencil::Dot(Game& g,double x,double y,double z)
{
    const int i=Index(desk->mine);
    if(i<0) { draws=false; return; }
    if(desk->easy && !desk->trailing && sort==Sort::Zip) { Taut(g,x,y,z); return; }
    const double d=std::sqrt((x-desk->lastX)*(x-desk->lastX)+(y-desk->lastY)*(y-desk->lastY)+(z-desk->lastZ)*(z-desk->lastZ)),least=desk->trailing?1.4:Kept(desk->depth*.022,.8,2.6);
    if(d<least) return;
    // A jump of the pointer (over the edge of a roof, say) is desk->drawn in steps.
    const int steps=std::max(1,int(d/6.));
    for(int k=1;k<=steps;k++) { const double t=double(k)/steps; desk->live.hand.push_back({desk->lastX+(x-desk->lastX)*t,desk->lastY+(y-desk->lastY)*t,desk->lastZ+(z-desk->lastZ)*t}); }
    if(shares && lines[size_t(i)].closed==false) { char bit[64]; std::snprintf(bit,sizeof bit," %ld,%ld,%ld",std::lround(x*10.),std::lround(y*10.),std::lround(z*10.)); desk->dots+=bit; }
    desk->drawn+=d; desk->lastX=x; desk->lastY=y; desk->lastZ=z;
    if(steps<4 && Rounds(desk->live.hand,lines[size_t(i)].sort,0)) { const Raw& r=desk->live.hand.back(); Tell(Did::Loop,r.x,r.y,r.z+r.r,desk->mine); }
    Line& l=lines[size_t(i)];
    desk->live.Weave(g,*this,l,true);
    if(l.nodes.size()>l.firm+122) { const size_t was=l.firm; desk->live.Harden(l,100.,&desk->laid); if(l.firm>was) { const std::vector<Node> tail(l.nodes.begin()+int(l.firm),l.nodes.end()); l.nodes.resize(l.firm); Enter(i,was); l.nodes.insert(l.nodes.end(),tail.begin(),tail.end()); } }
    Run(l); ++l.stamp;
    if(int(l.nodes.size())>Longest || Metres()>MostNodes || (desk->easy && !desk->trailing && Enough())) { Lift(g); desk->held=true; }
}

void Pencil::Lift(Game& g)
{
    if(!draws) return;
    draws=false; desk->trailing=false; desk->depth=0.;
    // Up there a road goes on a little beyond his front wheels.
    if(carpet.on && !carpet.waits) {
        const double z=carpet.z,flat=Kept(carpet.grade,-.2,.12);
        for(double d:{3.,6.,9.,12.}) desk->live.hand.push_back({carpet.x+d*std::cos(carpet.yaw),carpet.y+d*std::sin(carpet.yaw),z+(d<6.?carpet.grade*d:carpet.grade*3.+flat*(d-3.))});
        carpet.waits=true; carpet.home=false;
    }
    const int i=Index(desk->mine);
    desk->mine=-1;
    if(i<0) return;
    Line& l=lines[size_t(i)];
    std::vector<Raw> hand=desk->laid; hand.insert(hand.end(),desk->live.hand.begin(),desk->live.hand.end());
    desk->laid.clear();
    if(desk->easy && l.sort!=Sort::Zip && !carpet.on) desk->ring=Neat(g,hand);
    if(desk->easy && !desk->ring && !desk->cut && !carpet.on) Ample(l.sort,hand);
    double long_=0.;
    for(size_t k=1;k<hand.size();k++) long_+=std::sqrt((hand[k].x-hand[k-1].x)*(hand[k].x-hand[k-1].x)+(hand[k].y-hand[k-1].y)*(hand[k].y-hand[k-1].y)+(hand[k].z-hand[k-1].z)*(hand[k].z-hand[k-1].z));
    for(const Raw& r:hand) if(r.what==1) long_+=30.;
    desk->dots.clear();
    if(long_<9. || (l.nodes.size()<9 && !desk->easy)) { Tell(Did::Small,tipX,tipY,tipZ); char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(l.key)); Word(bit); lines.erase(lines.begin()+i); Grid(); return; }
    // It ends at the beginning (or the end) of another one of the same sort: from now on they are one.
    const int me=l.id;
    for(size_t k=0;k<lines.size();k++) {
        const Line& o=lines[k]; if(o.id==me || o.open || o.closed || o.sort!=l.sort || o.hand.size()<2 || o.nodes.size()<12 || on==o.id || !Of(o.sort).cars || o.nodes.size()+l.nodes.size()>size_t(Longest)) continue;
        const auto near=[](const Raw& a,const Node& b) { return std::hypot(a.x-b.x,a.y-b.y)<11. && std::abs(a.z-b.z)<14.; };
        const auto turned=[](std::vector<Raw> v) {
            std::reverse(v.begin(),v.end());
            for(size_t q=v.size();q-->0;) if(v[q].what==2) { v[q].what=0; if(q+1<v.size() && v[q+1].what==0) v[q+1].what=2; }
            return v;
        };
        // Whichever way he drew it: the old one keeps its direction.
        const bool head=near(hand.back(),o.nodes.front()),foot=!head && near(hand.front(),o.nodes.front()),tail=!head && !foot && near(hand.back(),o.nodes.back()),heel=!head && !foot && !tail && near(hand.front(),o.nodes.back());
        if(!head && !foot && !tail && !heel) continue;
        const Raw joint=foot || heel?hand.front():hand.back();
        std::vector<Raw> mineToo=head || heel?hand:turned(hand);
        if(tail || heel) { std::vector<Raw> both=o.hand; both.insert(both.end(),mineToo.begin()+1,mineToo.end()); hand=both; }
        else { mineToo.insert(mineToo.end(),o.hand.begin()+1,o.hand.end()); hand=mineToo; }
        Tell(Did::Click,joint.x,joint.y,joint.z,me);
        desk->were.push_back({o.hand,o.sort,o.look,o.closed,0,o.both || o.owner,o.id});
        if(o.owner || o.both) lines[size_t(i)].both=true;        // half his, half his friend's
        { char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(o.key)); Word(bit); }
        lines.erase(lines.begin()+int(k)); for(size_t q=desk->props.size();q-->0;) if(Index(desk->props[q].id)<0) desk->props.erase(desk->props.begin()+int(q));
        Grid(); long_+=60.; break;
    }
    const int now=Index(me); if(now<0) return;
    Line& mine=lines[size_t(now)];
    // The end near the beginning: they grow together.
    const Raw &a=hand.front(),&b=hand.back();
    const bool closed=Of(mine.sort).cars>0 && mine.sort!=Sort::Zip && long_>75. && std::hypot(a.x-b.x,a.y-b.y)<18. && std::abs(a.z-b.z)<40.;
    if(desk->easy && closed) Tell(Did::Ring,b.x,b.y,b.z,mine.id);
    desk->last=mine.id; desk->since=0.; desk->fresh=true;
    if(!desk->were.empty()) { desk->strokes.push_back({mine.id,std::move(desk->were)}); desk->were.clear(); if(desk->strokes.size()>40) desk->strokes.erase(desk->strokes.begin()); }
    Thin(hand);
    Start(mine.id,hand,mine.sort,mine.look,closed,false);
    if(!desk->jobs.empty()) { Line it=desk->jobs.back().made; it.key=mine.key; it.closed=closed; it.both=mine.both; WordLine(it); }
    if(desk->easy) Over(g,me);
}

void Pencil::Start(int id,const std::vector<Raw>& hand,Sort what,uint8_t look,bool closed,bool quiet)
{
    for(size_t k=desk->jobs.size();k-->0;) if(desk->jobs[k].id==id) desk->jobs.erase(desk->jobs.begin()+int(k));
    desk->jobs.push_back({});
    Job& j=desk->jobs.back(); j.id=id; j.closed=closed; j.quiet=quiet;
    j.made.id=id; j.made.sort=what; j.made.look=look; j.made.hand=hand;
    // In whole decimetres above the ground, exactly as the save will say it: so tomorrow it is the same line.
    for(Raw& r:j.made.hand) { const double over=r.z-Sea(r.x,r.y); r.x=double(std::lround(r.x*10.))*.1; r.y=double(std::lround(r.y*10.))*.1; r.z=double(std::lround(over*10.))*.1+Sea(r.x,r.y); r.r=double(std::lround(r.r*10.))*.1; }
    j.weaver.Begin(what,id);
    j.weaver.rest.assign(j.made.hand.rbegin(),j.made.hand.rend());
}

// The whole drawing is woven once more, from its beginning: so the line is the same tomorrow, and on the other computer.
bool Pencil::Labour(Game& g,int stretches)
{
    for(int left=stretches;!desk->jobs.empty() && left-->0;) {
        Job& j=desk->jobs.front();
        const int i=Index(j.id);
        if(i<0) { desk->jobs.erase(desk->jobs.begin()); continue; }
        // The old one steps aside while the new one desk->looks where it can go.
        std::swap(lines[size_t(i)].nodes,j.made.nodes); std::swap(lines[size_t(i)].firm,j.made.firm);
        const Sort was=lines[size_t(i)].sort; lines[size_t(i)].sort=j.made.sort;
        if(!j.weaver.from.set) Grid();
        const size_t before=lines[size_t(i)].firm;
        const bool done=j.weaver.Work(g,*this,lines[size_t(i)],j.closed);
        if(!done && lines[size_t(i)].firm>before) { Line& l=lines[size_t(i)]; l.nodes.resize(l.firm); Enter(i,before); }
        if(done) { j.made.closed=lines[size_t(i)].closed; }
        std::swap(lines[size_t(i)].nodes,j.made.nodes); std::swap(lines[size_t(i)].firm,j.made.firm);
        lines[size_t(i)].sort=was;
        if(done) { Job made=std::move(j); desk->jobs.erase(desk->jobs.begin()); Swap(g,made); }
    }
    // Its pillars come one after the other.
    for(int k=stretches>100?100000:1;k-->0 && !desk->props.empty();) {
        Prop& p=desk->props.front(); const int i=Index(p.id);
        if(i>=0 && lines[size_t(i)].open) { desk->props.erase(desk->props.begin()); continue; }
        const size_t had=i>=0?lines[size_t(i)].posts.size():0;
        const bool done=i<0 || Hold(g,*this,lines[size_t(i)],p,stretches>100?100000:70);
        if(done) desk->props.erase(desk->props.begin());
        if(done && i>=0) { Moor(g,*this,lines[size_t(i)]); Grid(); } else if(i>=0 && lines[size_t(i)].posts.size()!=had) ++changed;
    }
    return !desk->jobs.empty() || !desk->props.empty();
}

void Pencil::Swap(Game& g,Job& job)
{
    const int i=Index(job.id);
    if(i<0) return;
    Line& l=lines[size_t(i)];
    const bool other=!l.open && l.sort!=job.made.sort,same=l.nodes.size()>3 && !l.open;
    if(job.made.nodes.size()<9) { Erase(g,i); return; }
    if(Dream& d=desk->dream;d.id==l.id && d.again<3 && Of(job.made.sort).cars>1 && l.nodes.empty()) {
        // A surprise that came out so low over a street that a lorry would drive through its train: he never sees it, it thinks up another one.
        // The same when the place where a round closes came out as a bend that is too sharp.
        const Spec& t=Of(job.made.sort); bool low=false,rings=false; double h=0.,sharp=0.; const size_t many=job.made.nodes.size();
        for(size_t k=0;k<many;k++) {
            const Node& q=job.made.nodes[k]; low=low || (desk->world.Road(q.x,q.y,0.,h) && q.z>h-1.8 && q.z-t.heart-t.below-h<3.5);
            rings=rings || (q.tag&Looping); if(k+1==many && !job.made.closed) break;
            const Node& w=job.made.nodes[(k+1)%many]; sharp=std::max(sharp,std::acos(std::clamp(q.fx*w.fx+q.fy*w.fy+q.fz*w.fz,-1.,1.)));
        }
        low=low || (!rings && sharp>1.4/std::min({t.radius,t.hill,t.dale}));
        if(low) {
            const Dream was=d; char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(l.key)); Word(bit); Erase(g,i);
            d=Dream{}; d.left=18; d.again=was.again+1; d.seed=was.seed*31u+7u; d.sort=was.sort; d.x=was.x; d.y=was.y; d.yaw=was.yaw;
            return;
        }
    }
    const double part=l.Long()>1.?l.train.s/l.Long():0.;
    const bool aboard=on==l.id;
    l.nodes=std::move(job.made.nodes); l.firm=l.nodes.size(); l.sort=job.made.sort; l.look=job.made.look; l.hand=std::move(job.made.hand); l.closed=job.made.closed; l.open=false;
    const Spec& s=Of(l.sort);
    const Node& e=l.nodes.back(); const double under=Surface(e.x,e.y);
    l.end=l.closed || !s.cars?Line::End::Halt:under<-1.2 && e.z-s.heart<2.6?Line::End::Splash:s.cars && e.z-std::max(0.,under)>9. && !(e.tag&Tunnel) && l.sort!=Sort::Zip?Line::End::Fly:Line::End::Halt;
    Run(l);
    l.born=job.quiet?1.e3:0.; ++l.stamp;
    l.posts.clear(); Grid();
    for(size_t k=desk->props.size();k-->0;) if(desk->props[k].id==l.id) desk->props.erase(desk->props.begin()+int(k));
    desk->props.push_back({l.id});
    if(aboard && !s.cars) Drop(g);
    if(aboard && s.cars) { l.train.phase=Train::Goes; const Timing w(l); l.train.clock=w.t(int(Kept(part*l.Long()-w.a,0.,w.count-2.))); }
    else { l.train=Train{}; l.train.s=l.Station(); }
    if(!job.quiet) {
        const Node& a=l.nodes[size_t(l.Station())];
        if(other) Tell(Did::Change,a.x,a.y,a.z,l.id);
        else { if(l.closed) Tell(Did::Click,l.nodes[0].x,l.nodes[0].y,l.nodes[0].z,l.id); Tell(Did::Done,e.x,e.y,e.z,l.id); }
        ++edits;
    }
    (void)same;
}

uint32_t Pencil::Key()
{
    if(!desk->mark) { std::random_device dice; desk->mark=(dice()&0xfffff)|1; }
    return desk->mark<<12|(uint32_t(desk->ids)&0xfff);
}

int Pencil::Add(Game& g,Sort what,int look,std::vector<Raw> hand,bool closed,bool whole)
{
    if(hand.size()<2 || int(lines.size())>=Most || Metres()>MostNodes) return -1;
    Line l; l.id=++desk->ids; l.key=Key(); l.sort=what; l.look=uint8_t(look<0?desk->looks++%6:look); l.hand=hand; l.wave=!whole;
    lines.push_back(l);
    Start(l.id,hand,what,l.look,closed,whole);
    if(!whole) { Line it=desk->jobs.back().made; it.key=l.key; it.closed=closed; WordLine(it); }
    const int id=l.id;
    if(whole) while(Labour(g,1000)) {}
    return Index(id)<0?-1:id;
}
void Pencil::Finish(Game& g) { Heap(g,*this,*desk,30.,1<<20); do { while(desk->dream.left>0) Imagine(g); while(Labour(g,1000)) {} } while(desk->dream.left>0); Heap(g,*this,*desk,30.,1<<20); }

void Pencil::Erase(Game& g,int index)
{
    const int id=lines[size_t(index)].id;
    if(on==id) Drop(g);
    for(size_t k=desk->drafts.size();k-->0;) if(desk->drafts[k].id==id) desk->drafts.erase(desk->drafts.begin()+int(k));
    if(desk->mine==id) { desk->mine=-1; draws=false; }
    if(desk->last==id) desk->last=-1;
    for(size_t k=desk->jobs.size();k-->0;) if(desk->jobs[k].id==id) desk->jobs.erase(desk->jobs.begin()+int(k));
    lines.erase(lines.begin()+index);
    Grid();
}
void Pencil::Rub(Game& g,int index)
{
    if(index<0 || index>=int(lines.size())) return;
    const Line& l=lines[size_t(index)];
    if(!l.open && l.hand.size()>1) { desk->rubbed.push_back({l.hand,l.sort,l.look,l.closed,desk->sweep?desk->sweep:++desk->rubs}); desk->rubbed.back().when=g.time; if(desk->rubbed.size()>90) desk->rubbed.erase(desk->rubbed.begin()); }
    desk->fresh=false;
    const Node d=l.nodes.empty()?Node{}:l.nodes[l.nodes.size()/2];
    Tell(Did::Rub,d.x,d.y,d.z,l.id);
    { char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(l.key)); Word(bit); }
    Erase(g,index); ++edits;
}
void Pencil::Back(Game& g)
{
    if(desk->rubbed.empty()) return;
    bool told_=false; const int turn=desk->rubbed.back().turn;
    while(!desk->rubbed.empty() && desk->rubbed.back().turn==turn) {
        const Desk::Rubbed one=std::move(desk->rubbed.back()); desk->rubbed.pop_back();
        const int id=Add(g,one.sort,one.look,one.hand,one.closed,false); if(id<0) continue;
        desk->last=id; desk->since=0.; if(!told_) Tell(Did::Back,one.hand[0].x,one.hand[0].y,one.hand[0].z,id);
        told_=true;
    }
}
void Pencil::Change(Game& g,int index,Sort to)
{
    if(index<0 || index>=int(lines.size())) return;
    Line& l=lines[size_t(index)];
    if(l.open || l.hand.size()<2 || l.sort==to) return;
    { char bit[32]; std::snprintf(bit,sizeof bit,"S %x %d",unsigned(l.key),int(to)); Word(bit); }
    Start(l.id,l.hand,to,l.look,(l.closed || (std::hypot(l.hand.front().x-l.hand.back().x,l.hand.front().y-l.hand.back().y)<18. && l.nodes.size()>75)) && Of(to).cars>0 && to!=Sort::Zip,false);
    (void)g;
}
bool Pencil::Surprise(Game& g,uint32_t seed)
{
    const Pose& p=g.Player();
    if(int(lines.size())>=Most || Metres()>MostNodes) { Tell(Did::Full,p.x,p.y,p.z); return false; }
    Dream& d=desk->dream;
    if(d.left>0) return false;
    d=Dream{}; d.left=18; d.seed=seed; d.sort=sort; d.x=p.x; d.y=p.y; d.yaw=p.yaw;
    Tell(Did::Wild,p.x,p.y,p.z+1.5);
    return true;
}
// One of its ideas; after the last of them the best is laid.
void Pencil::Imagine(Game& g)
{
    Dream& d=desk->dream;
    if(d.left<=0) return;
    Wild(g,*this,d);
    if(--d.left>0 || d.best.size()<4) return;
    std::vector<Raw> hand; hand.swap(d.best);
    const bool closed=std::hypot(hand.front().x-hand.back().x,hand.front().y-hand.back().y)<18.;
    const int id=Add(g,d.sort,-1,hand,closed && Of(d.sort).cars>0,false);
    d.id=id;
    if(id>=0) { desk->last=id; desk->since=0.; desk->fresh=true; }
}
void Pencil::Clear(Game& g)
{
    if(on>=0) Drop(g);
    // All of it at once; and with one press of the rubber all of it is back.
    desk->rubbed.clear(); ++desk->rubs; desk->fresh=false;
    for(size_t k=lines.size();k-->0;) if(!lines[k].open && lines[k].hand.size()>1) desk->rubbed.push_back({lines[k].hand,lines[k].sort,lines[k].look,lines[k].closed,desk->rubs,false,-1,g.time});
    for(const Line& l:lines) { char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(l.key)); Word(bit); }
    desk->drafts.clear();
    draws=false; desk->mine=-1; desk->jobs.clear(); desk->props.clear(); desk->dream.left=0; lines.clear(); Grid(); ++edits;
    Tell(Did::Clear,g.Player().x,g.Player().y,g.Player().z);
}

// ---- Once for each picture.
// Trunks, posts and signs that stand in the middle of a line duck away politely, and come up again when it is gone. Their walls do that here, the picture in
// IslandPotloodShow.cpp. One line a picture.
void Yield(Game& g,const std::vector<Line>& lines,Desk& desk)
{
    constexpr double Deep=2.e5; const int walls=int(g.walls.size());
    // After a restart the island is new, and nothing in it stands aside any more.
    for(const auto& d:desk.ducks) if(d.wall>=walls || g.walls[size_t(d.wall)].top>-Deep*.5) { desk.ducks.clear(); desk.aside.clear(); break; }
    const auto free=[&](int id) { for(size_t k=desk.ducks.size();k-->0;) if(desk.ducks[k].line==id) { if(desk.ducks[k].wall<walls) g.walls[size_t(desk.ducks[k].wall)].top+=Deep; desk.ducks[k]=desk.ducks.back(); desk.ducks.pop_back(); } };
    for(size_t k=desk.aside.size();k-->0;) {
        bool stays=false; for(const Line& l:lines) stays=stays || (l.id==desk.aside[k].first && l.stamp==desk.aside[k].second && !l.open);
        if(!stays) { free(desk.aside[k].first); desk.aside.erase(desk.aside.begin()+int(k)); }
    }
    for(const Line& l:lines) {
        if(l.open || l.nodes.size()<9 || l.sort==Sort::Hill || std::any_of(desk.aside.begin(),desk.aside.end(),[&](const auto& a) { return a.first==l.id; })) continue;
        const Spec& s=Of(l.sort); desk.aside.push_back({l.id,l.stamp}); std::vector<int> found;
        for(size_t k=0;k<l.nodes.size();k+=2) {
            const Node& q=l.nodes[k]; if(q.tag&Tunnel) continue;
            g.crash.Walls(g.walls).Near(q.x,q.y,s.half+1.2,[&](int i) {
                const Block& b=g.walls[size_t(i)]; const double low=q.z-s.heart-s.below-.3;
                if(b.halfX>=.8 || b.halfY>=.8 || b.top<-Deep*.5 || b.top<low || b.low>q.z+s.above || b.top>low+60.) return;
                if(std::hypot(b.x-q.x,b.y-q.y)<s.half+.45+std::max(b.halfX,b.halfY)) found.push_back(i);
            });
        }
        std::sort(found.begin(),found.end()); found.erase(std::unique(found.begin(),found.end()),found.end());
        for(int i:found) { g.walls[size_t(i)].top-=Deep; desk.ducks.push_back({l.id,i}); }
        return;
    }
}

// The last stroke went on with something, or tied two together: only that stroke goes, what was there is there again.
bool Pencil::Unstroke(Game& g,int id)
{
    if(!desk->fresh || id!=desk->last || desk->strokes.empty() || desk->strokes.back().id!=id || Index(id)<0 || on==id) return false;
    const Desk::Stroke back=std::move(desk->strokes.back()); desk->strokes.pop_back();
    const Line& l=lines[size_t(Index(id))]; const Node& d=l.nodes[l.nodes.empty()?0:l.nodes.size()-1]; Tell(Did::Rub,d.x,d.y,d.z,id);
    { char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(l.key)); Word(bit); }
    Erase(g,Index(id)); ++edits;
    for(const Desk::Rubbed& one:back.were) {
        const int now=Add(g,one.sort,one.look,one.hand,one.closed,false); if(now<0) continue;
        if(const int i=Index(now);i>=0 && one.both) { lines[size_t(i)].both=true; if(!desk->jobs.empty()) { Line it=desk->jobs.back().made; it.key=lines[size_t(i)].key; it.closed=one.closed; it.both=true; WordLine(it); } }
        for(Desk::Stroke& each:desk->strokes) if(each.id==one.id) each.id=now;
        desk->last=now; desk->since=0.;
    }
    aimed=-1;
    return true;
}
void Pencil::Step(Game& g,const Control& c,double dt)
{
    events.clear();
    const Hand& h=c.pen;
    desk->since+=dt; desk->easy=h.easy;
    for(Line& l:lines) l.born+=dt;
    Imagine(g);
    Labour(g,2);
    Yield(g,lines,*desk);
    Heap(g,*this,*desk,dt,8);
    Bears(g,*this,*desk,dt);
    if(shares) WordTrains(dt);
    if(h.take) {
        if(open) { if(carpet.on && !carpet.waits) carpet.home=true; else Lift(g); open=false; Tell(Did::Away,tipX,tipY,tipZ); }       // up there the road first brings him down
        else if(!g.space.Busy()) { if(g.toybox.open) g.toybox.Shut(g); open=true; carpet.home=false; desk->held=false; if(g.Driving() && !g.Hauled() && sort!=Sort::Rainbow) sort=Sort::Road; Tell(Did::Out,g.Player().x,g.Player().y,g.Player().z+1.5); }
    }
    else if(open && g.toybox.open) { Lift(g); open=false; Tell(Did::Away,tipX,tipY,tipZ); }          // the one or the other in his hand
    tip=false; aimed=-1;
    if(open || carpet.on) Pave(g,c,dt);
    if(!open || carpet.on) return;
    double x=0.,y=0.,z=0.;
    const Pose& me=g.Player();
    // Behind himself: on foot while he holds the button, in a ride as long as he moves.
    const bool drives=g.active!=Foot && !Busy(),flies=drives && std::hypot(me.speed,me.vz)>2.2;
    double street=0.; bool paved=drives && Deck(sort) && desk->world.Road(me.x,me.y,0.,street) && std::abs(street-me.z)<2.;             // no road over a road
    // Nor over one of his own: he only drives there, and it stays as firm as it is.
    if(drives && Deck(sort) && !paved && !draws) Around(me.x,me.y,5.,[&](const Line& l,size_t i) { const Node& q=l.nodes[i]; paved=paved || (Deck(l.sort) && !l.open && std::abs(q.z-Bed(l.sort)-me.z)<1.6 && std::hypot(q.x-me.x,q.y-me.y)<Of(l.sort).half); });
    const bool trail=!h.draw && !Busy() && ((h.trail && !h.easy) || flies) && !paved;
    const bool pointed=Point(g,h,x,y,z);
    if(trail) {
        const double back=drives?g.Ride().length*.5+1.2:.9;
        x=me.x-back*std::cos(me.yaw); y=me.y-back*std::sin(me.yaw); z=me.z+(drives && g.Aloft() && g.airborne?.3:0.);
    }
    if(!h.draw && !trail) desk->held=false;
    if(trail || pointed) { tip=true; tipX=x; tipY=y; tipZ=z; }
    const bool want=(h.draw && !(h.easy && h.rub) && pointed) || trail;
    if(want && !desk->held) {
        if(!draws) { desk->trailing=trail; Begin(x,y,z); desk->pausing=0.; }
        else { if(desk->trailing!=trail) { Lift(g); } else Dot(g,x,y,z); desk->pausing=0.; }
    } else if(draws) {
        // In a ride he may stand still for a moment without the line being finished.
        desk->pausing+=dt;
        if(!desk->trailing || !drives || desk->pausing>1.6) Lift(g);
    }
    rises=draws?Kept(desk->drawn/260.,0.,1.):0.;
    if(!draws && tip) {
        double best=1.e9;
        const auto see=[&](const Line& l,size_t i) {
            if(l.open) return;
            const Node& d=l.nodes[i]; const double e=(d.x-x)*(d.x-x)+(d.y-y)*(d.y-y)+(d.z-z)*(d.z-z)*.5;
            if(e<best && e<30.+desk->depth*desk->depth*.004) { best=e; aimed=l.id; }
        };
        Around(x,y,6.+desk->depth*.06,see);
        // Also what he sees in the sky, along the line of his eye.
        if(h.aimed) for(const Line& l:lines) if(!l.open) for(size_t i=0;i<l.nodes.size();i+=3) {
            const Node& d=l.nodes[i]; const double ax=d.x-h.eye[0],ay=d.y-h.eye[1],az=d.z-h.eye[2],t=ax*h.line[0]+ay*h.line[1]+az*h.line[2];
            if(t<2. || t>220. || t>desk->depth+8.) continue;
            const double e=ax*ax+ay*ay+az*az-t*t; if(e<2.+t*t*.0009 && e<best) { best=e; aimed=l.id; }
        }
    }
    if(const int i=Index(desk->last);shares && i>=0 && !draws && desk->since<4. && desk->jobs.empty()) {
        // He and his friend drew towards each other and let go at the same moment: neither saw the other's line whole. The one with the lower number ties them.
        const Line& l=lines[size_t(i)]; bool meets=false;
        if(!l.open && !l.closed && !l.owner && l.hand.size()>1 && l.nodes.size()>11 && Of(l.sort).cars) for(const Line& o:lines) {
            if(!o.owner || o.open || o.closed || o.sort!=l.sort || o.born>4. || o.nodes.size()<12 || (o.key>>12)<=(l.key>>12)) continue;
            for(const Node* a:{&l.nodes.front(),&l.nodes.back()}) for(const Node* b:{&o.nodes.front(),&o.nodes.back()}) meets=meets || (std::hypot(a->x-b->x,a->y-b->y)<10. && std::abs(a->z-b->z)<13.);
        }
        if(meets) { desk->mine=l.id; desk->laid=l.hand; desk->were.clear(); desk->were.push_back({l.hand,l.sort,l.look,l.closed,0,l.both,l.id}); desk->live.hand.clear(); draws=true; Lift(g); }
    }
    if(desk->last>=0 && Index(desk->last)<0) desk->last=-1;                 // it was rubbed out, or his friend did that
    if(h.easy) {
        // Picking a picture only says what the next one will be; what lies there stays what it is.
        if((h.pick>=0 || h.next) && !draws) sort=h.pick>=0?Sort(std::min(h.pick,Sorts-1)):Next(sort,h.next);
        Gum(g,h.rub && !draws?dt:0.);
        if(h.undo && !draws) Undo(g);
        if(h.wild && !draws && Surprise(g,uint32_t(desk->ids*7919+int(g.time*60.)+1)) && h.aimed) desk->dream.yaw=std::atan2(h.line[1],h.line[0]);
        return;
    }
    if(aimed<0 && !draws && desk->last>=0 && desk->since<9.) aimed=desk->last;
    if(h.pick>=0 || h.next) {
        const int was=aimed>=0?int(Find(aimed)->sort):int(sort);
        const Sort to=Sort(h.pick>=0?std::min(h.pick,Sorts-1):(was+h.next%Sorts+Sorts)%Sorts);
        if(!draws) { sort=to; if(aimed>=0) Change(g,Index(aimed),to); }
    }
    if(h.undo && !draws && (Unstroke(g,aimed>=0?aimed:desk->last))) {}
    else if(h.undo && !draws) { if(aimed>=0) Rub(g,Index(aimed)); else if(desk->fresh && desk->last>=0) Rub(g,Index(desk->last)); else if(!desk->rubbed.empty()) Back(g); else if(desk->last>=0) Rub(g,Index(desk->last)); }
    if(h.wild && !draws && Surprise(g,uint32_t(desk->ids*7919+int(g.time*60.)+1)) && h.aimed) desk->dream.yaw=std::atan2(h.line[1],h.line[0]);       // where he looks, there it comes
    if(h.clear>1.4 && !draws) { if(!desk->cleared && !lines.empty()) Clear(g); desk->cleared=true; } else if(h.clear<=0.) desk->cleared=false;
}

// ---- Riding.
int Pencil::Near(const Game& g) const
{
    if(on>=0 || draws || lines.empty() || g.active!=Foot || g.airborne || g.rail.aboard>=0 || g.space.Busy() || g.riding>=0 || g.fair.Busy()) return -1;
    if(open && aimed>=0) { const int i=Index(aimed); if(i>=0 && !lines[size_t(i)].open && Of(lines[size_t(i)].sort).cars) return i; }
    // What he has just drawn, from wherever he stands beside it; but not once he went home on the wheel or over the map: there E is for the door before him.
    const auto here=[&g](const Line& l) { const Pose& he=g.fleet[Foot]; return std::any_of(l.nodes.begin(),l.nodes.end(),[&he](const Node& d) { return std::hypot(d.x-he.x,d.y-he.y)<250.; }); };
    if(desk->last>=0 && desk->since<14.) { const int i=Index(desk->last); if(i>=0 && !lines[size_t(i)].open && Of(lines[size_t(i)].sort).cars && here(lines[size_t(i)])) return i; }
    const Pose& p=g.fleet[Foot];
    int found=-1; double best=1.e9;
    // Somebody he plays with sits in it, or has just drawn it: from a little further away as well, he hops in beside him.
    for(size_t i=0;i<lines.size();i++) {
        const Line& l=lines[i]; if(l.open || l.nodes.size()<9 || !Of(l.sort).cars) continue;
        bool company=false,room=false; for(int k=0;k<std::min(8,std::max(1,Of(l.sort).seats)*l.Cars());k++) { company=company || (l.taken[k]>=0 && l.taken[k]!=100); room=room || l.taken[k]<0; }
        if(!room || !(company || (open && l.owner && l.born<14.))) continue;
        const Node d=Car(l,0); const double e=std::hypot(d.x-p.x,d.y-p.y); if(e<(open?90.:14.) && e<best) { best=e; found=int(i); }
    }
    if(found>=0) return found;
    // A car right beside him goes first, unless he stands at the station.
    const Vehicle car=open?Foot:g.Nearby();
    const bool beside=car!=Foot && std::hypot(g.fleet[car].x-p.x,g.fleet[car].y-p.y)<4.2;
    Around(p.x,p.y,7.,[&](const Line& l,size_t i) {
        if(l.open || !Of(l.sort).cars) return;
        const Node& d=l.nodes[i]; const double up=d.z-p.z; if(up<-2.5 || up>12.) return;
        const double e=std::hypot(d.x-p.x,d.y-p.y)+std::max(0.,up-2.)*.6-(d.tag&Stop?2.:0.);
        if(beside && !(d.tag&Stop)) return;
        if(e<6. && e<best) { best=e; found=Index(l.id); }
    });
    return found;
}

bool Pencil::Asks() const
{
    const Line* l=Riding();
    return l && (l->train.phase==Train::Waits || l->train.phase==Train::Shuts || l->train.phase==Train::Ends);
}

bool Pencil::Board(Game& g,int index)
{
    if(index<0 || index>=int(lines.size())) return false;
    Line& l=lines[size_t(index)];
    if(l.open || !Of(l.sort).cars) return false;
    // Somebody else is in it already: then he hops in beside him, wherever it is.
    bool company=false; int place=-1;
    const int seats=std::min(8,std::max(1,Of(l.sort).seats)*l.Cars());
    for(int i=0;i<seats;i++) { if(l.taken[i]>=0) company=true; else if(place<0) place=i; }
    if(place<0) return false;
    on=l.id; seat=place; clock=0.; cheer=0.; leaving=false; ++rides;
    Sit(l,100,place);
    if(!company || l.train.phase==Train::Waits || l.train.phase==Train::Gone) { l.train.phase=Train::Shuts; l.train.clock=0.; l.train.s=l.Station(); l.train.v=0.; }
    { char bit[32]; std::snprintf(bit,sizeof bit,"I %x %d",unsigned(l.key),place); Word(bit); }
    const Node d=Car(l,place/std::max(1,Of(l.sort).seats));
    Tell(Did::Board,d.x,d.y,d.z,l.id);
    g.sound=Cue::Switch;
    if(g.toast==Toast::Landed) g.toastTime=0.;                              // that was about his parachute; this is a new ride
    Carry(g);
    return true;
}

bool Pencil::Use(Game& g)
{
    if(on>=0) {
        if(clock<.5) return true;
        if(Asks()) Drop(g);
        else { cheer=1.8; ++cheers; Tell(Did::Cheer,g.fleet[Foot].x,g.fleet[Foot].y,g.fleet[Foot].z,on); }      // nobody gets out up there: arms up!
        return true;
    }
    return Board(g,Near(g));
}

void Pencil::Drop(Game& g)
{
    if(on<0) return;
    const Line* l=Riding();
    if(const int k=Index(on);k>=0) Leaves(lines[size_t(k)]);
    Pose p=g.fleet[Foot];
    on=-1; leaving=false; clock=cheer=0.;
    p.pitch=p.bank=p.speed=p.vz=0.;
    if(l) {
        const Perched s=Place(*l,seat);
        const double floor=std::max(0.,g.Floor(s.x,s.y,s.z));
        const double flat=std::max(.05,std::hypot(s.fx,s.fy)),rx=-s.fy/flat,ry=s.fx/flat;
        bool found=false;
        // Beside the train, where there is room to stand.
        for(double w:{2.4,-2.4,3.4,-3.4,4.6,-4.6}) {
            const double x=s.x+rx*w,y=s.y+ry*w,z=g.Floor(x,y,floor+1.2);
            if(z<.3 || std::abs(z-floor)>2.5 || g.Obstructed(x,y,z+.05,.4)) continue;
            p.x=x; p.y=y; p.z=z; found=true; break;
        }
        if(!found) { p.x=s.x; p.y=s.y; p.z=floor; p=g.Place(Kind::Walk,p); }
        p.yaw=std::atan2(s.fy,s.fx);
        Tell(Did::Leave,p.x,p.y,p.z,l->id);
        // High up he does not suddenly stand below: he comes down under his parachute.
        if(s.z-p.z>7. && found) { p.z=s.z-.5; p.speed=2.; g.fleet[Foot]=p; g.airborne=true; g.skydive=false; g.chute=true; g.swim=false; g.sound=Cue::Chute; return; }
    }
    g.fleet[Foot]=p;
    g.airborne=g.chute=g.skydive=g.swim=false;
    g.sound=Cue::Switch;
}

void Pencil::Carry(Game& g)
{
    const Line* l=Riding();
    if(!l) { on=-1; return; }
    const Perched s=Place(*l,seat);
    Pose& p=g.fleet[Foot];
    p.x=s.x; p.y=s.y; p.z=s.z-.25;
    p.yaw=s.uz<0.?std::atan2(-s.fy,-s.fx):std::atan2(s.fy,s.fx);
    p.pitch=p.bank=p.speed=p.vz=0.;
    g.airborne=g.chute=g.skydive=g.swim=false;
}

void Pencil::Trains(Game& g,Line& l,double dt)
{
    const Spec& s=Of(l.sort);
    if(!s.cars || l.open || l.nodes.size()<9) return;
    Train& t=l.train;
    const bool his=on==l.id;
    bool full=his; for(int8_t who:l.taken) full=full || who>=0;             // somebody sits in it
    t.clock+=dt;
    t.bars+=((t.phase==Train::Waits || t.phase==Train::Ends?0.:1.)-t.bars)*(1.-std::exp(-dt*6.));
    const double start=l.Station();
    // Townspeople get in one after the other as long as it stands there, always the same ones on the same line, and out again at the end.
    if(t.phase==Train::Waits || t.phase==Train::Shuts) {
        const int seats=std::min(8,std::max(1,s.seats)*l.Cars());
        for(int i=0;i<seats;i++) { const uint32_t dice=(l.key*2654435761u)^(uint32_t(i+1)*40503u*65537u); if((dice>>13)%10<7 && (t.phase==Train::Shuts || t.clock>1.2+.8*i)) l.guests|=1u<<i; }
    } else if(t.phase==Train::Gone || (t.phase==Train::Ends && t.clock>2.4)) l.guests=0;
    { double want=0.; if(t.phase==Train::Goes && t.v>4.) { const Node a=At(l,t.s+2.); want=a.fz<-.3 || (a.tag&(Looping|Air))?1.:std::abs(a.bend)*t.v*t.v>4.5?.75:0.; } else if(t.phase==Train::Ends) want=1.; l.glee+=(want-l.glee)*(1.-std::exp(-dt*4.)); }
    switch(t.phase) {
    case Train::Waits:
        t.s=start; t.v=0.;
        // Without him it goes too, with whoever wants to: the island plays along.
        if(full || t.clock>9.) { t.phase=Train::Shuts; t.clock=0.; }
        break;
    case Train::Shuts:
        t.s=start; t.v=0.;
        if(t.clock>1.) { t.phase=Train::Goes; t.clock=0.; ++t.trips; const Node& d=l.nodes[size_t(l.Station())]; Tell(Did::Go,d.x,d.y,d.z,l.id); }
        break;
    case Train::Goes: {
        t.s=When(l,t.clock);
        const Node d=At(l,t.s); t.v=d.v;
        if(t.clock<l.lasts) break;
        const Node& e=l.nodes[l.closed?size_t(l.Station()):l.nodes.size()-1];
        if(l.closed) { t.s=start; t.v=0.; }
        t.phase=Train::Ends; t.clock=0.;
        Tell(l.end==Line::End::Splash?Did::Splash:l.end==Line::End::Fly?Did::Fly:Did::End,e.x,e.y,e.z,l.id);
        if(!his) break;
        cheer=1.8;
        if(l.end==Line::End::Halt) break;
        // Off the end of it: into the water, or up and away and down under his parachute.
        const Perched o=Place(l,seat); Pose& p=g.fleet[Foot];
        Leaves(l); on=-1; leaving=false; clock=0.;
        p.x=o.x+o.fx*1.5; p.y=o.y+o.fy*1.5; p.z=std::max(o.z,.1)+(l.end==Line::End::Fly?.6:.2); p.yaw=std::atan2(o.fy,o.fx); p.pitch=p.bank=0.;
        g.swim=false; g.airborne=true;
        if(l.end==Line::End::Fly) { p.speed=std::min(t.v,17.); p.vz=7.5; g.skydive=true; g.chute=false; }
        else { p.speed=std::min(t.v*.6,7.); p.vz=2.6; g.chute=g.skydive=false; }
        break; }
    case Train::Ends:
        t.v=0.;
        if(l.end!=Line::End::Halt) { if(t.clock>1.2) { t.phase=Train::Gone; t.clock=0.; } break; }
        // At the end he may stay seated: then it goes once more, from the beginning.
        if(t.clock>4.) { if(l.closed) { t.phase=Train::Waits; t.clock=0.; } else { t.phase=Train::Gone; t.clock=0.; if(his) Drop(g); } }
        break;
    case Train::Gone:
        t.v=0.;
        if(t.clock>.8) { t.phase=Train::Waits; t.clock=0.; t.s=start; }
        break;
    }
}

void Pencil::Beat(Game& g,const Control& c,double dt)
{
    for(size_t i=0;i<lines.size();i++) Trains(g,lines[i],dt);
    if(open || carpet.on) Unroll(g,dt);
    Edge(g,*this,dt);
    if(on<0) return;
    clock+=dt; cheer=std::max(0.,cheer-dt);
    if(c.jump && cheer<=0.) { cheer=1.8; ++cheers; }
    Carry(g);
}

void Pencil::Sit(Line& l,int who,int place)
{
    for(int8_t& each:l.taken) if(each==who) each=-1;
    if(place>=0 && place<8) l.taken[place]=int8_t(who);
}
void Pencil::Leaves(Line& l)
{
    Sit(l,100,-1);
    char bit[24]; std::snprintf(bit,sizeof bit,"O %x",unsigned(l.key)); Word(bit);
}

// ---- What stays. The heights are above the ground, so that a line comes along when the land changes.
std::string Written(const Line& l)
{
    std::string out; char bit[96];
    std::snprintf(bit,sizeof bit,"%d,%d,%d",int(l.sort),int(l.look),(l.closed?1:0)|(l.both?2:0)); out+=bit;
    long px=0,py=0;
    for(const Raw& r:l.hand) {
        const long x=std::lround(r.x*10.),y=std::lround(r.y*10.),z=std::lround((r.z-Sea(double(x)*.1,double(y)*.1))*10.);
        std::snprintf(bit,sizeof bit,";%ld,%ld,%ld",x-px,y-py,z); out+=bit; px=x; py=y;
        if(r.what) { std::snprintf(bit,sizeof bit,",%d,%ld",int(r.what),std::lround(r.r*10.)); out+=bit; }
    }
    return out;
}
// False when it is damaged.
bool Spelled(const std::string& text,int (&head)[3],std::vector<Raw>& hand)
{
    hand.clear(); long x=0,y=0; bool first=true;
    for(size_t at=0;at<text.size();) {
        size_t end=text.find(';',at); if(end==std::string::npos) end=text.size();
        long v[5]={0,0,0,0,0}; int n=0; const std::string part=text.substr(at,end-at);
        for(const char* p=part.c_str();*p && n<5;) { char* q=nullptr; v[n]=std::strtol(p,&q,10); if(q==p || (*q && *q!=',')) return false; ++n; p=*q==','?q+1:q; }
        if(first) { if(n!=3) return false; for(int k=0;k<3;k++) head[k]=int(v[k]); first=false; }
        else {
            if(n<3 || std::abs(v[0])>100000 || std::abs(v[1])>100000 || std::abs(v[2])>20000) return false;
            x+=v[0]; y+=v[1];
            if(double(std::abs(x))>GridX*10. || double(std::abs(y))>GridY*10.) return false;
            Raw r; r.x=double(x)*.1; r.y=double(y)*.1; r.what=uint8_t(v[3]>=0 && v[3]<=2?v[3]:0); r.r=Kept(double(v[4])*.1,0.,30.); r.z=double(v[2])*.1+Sea(r.x,r.y); hand.push_back(r);
            if(hand.size()>4000) return false;
        }
        at=end+1;
    }
    return hand.size()>1 && head[0]>=0 && head[0]<Sorts;
}

std::string Pencil::Text() const
{
    std::string out;
    for(const Line& l:lines) if(l.hand.size()>1 && (!l.owner || l.both)) { if(!out.empty()) out+='|'; out+=Written(l); }
    return out;
}

void Pencil::Read(Game& g,const std::string& text)
{
    if(on>=0) Drop(g);
    lines.clear(); desk->mounds.clear(); desk->heaped.clear(); carpet=Carpet{}; desk->jobs.clear(); desk->props.clear(); desk->drafts.clear(); desk->dream.left=0; on=-1; desk->mine=-1; draws=false; desk->last=-1; Grid();
    for(size_t at=0;at<text.size() && int(lines.size())<Most;) {
        size_t stop=text.find('|',at); if(stop==std::string::npos) stop=text.size();
        int head[3]={0,0,0}; std::vector<Raw> hand;
        // A damaged line is left out, the others stay.
        if(Spelled(text.substr(at,stop-at),head,hand)) {
            const int id=Add(g,Sort(head[0]),std::abs(head[1])%6,hand,(head[2]&1)!=0,true);
            if(const int i=Index(id);i>=0) { lines[size_t(i)].both=(head[2]&2)!=0; if(head[0]==int(Sort::Hill)) Heap(g,*this,*desk,30.,1<<20); }       // the hill is there at once: what lies on it comes after it
        }
        at=stop+1;
    }
}
}
}
