#include "IslandCityFloor.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <future>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>

namespace island::wijk
{
namespace
{
constexpr double Pi=3.141592653589793,Lane=8.6;          // the ring of asphalt of a roundabout
struct Spot { double x,y; };
Spot operator+(Spot a,Spot b) { return {a.x+b.x,a.y+b.y}; }
Spot operator-(Spot a,Spot b) { return {a.x-b.x,a.y-b.y}; }
Spot operator*(Spot a,double k) { return {a.x*k,a.y*k}; }
double Long(Spot a) { return std::hypot(a.x,a.y); }
Spot Unit(Spot a) { const double l=std::max(1.e-9,Long(a)); return {a.x/l,a.y/l}; }
double Cross(Spot a,Spot b) { return a.x*b.y-a.y*b.x; }

// The top of the pavement. Where a road from the country crosses it without a crossing of its own, it lies nearly level with the asphalt.
double Walk_(double x,double y)
{
    double top=WalkTop;
    for(const Approach& a:Approaches) if(!a.mouth) {
        const double dx=x-a.x,dy=y-a.y,u=dx*std::cos(a.yaw)+dy*std::sin(a.yaw),v=std::abs(dy*std::cos(a.yaw)-dx*std::sin(a.yaw));
        if(u<-3. || u>70.) continue;
        const double t=std::clamp((v-a.half-1.5)/3.,0.,1.);
        top=std::min(top,RoadTop+.012+(WalkTop-RoadTop-.012)*t*t*(3.-2.*t));
    }
    return top;
}

struct Mouth { Spot left,right,in; double yaw,walk,trim; int street; bool out; };      // where a street comes in: its kerbs as seen from the middle
using Path=std::vector<Spot>;

Path Along(const Path& p,int n)
{
    std::vector<double> run(p.size(),0.);
    for(size_t k=1;k<p.size();k++) run[k]=run[k-1]+Long(p[k]-p[k-1]);
    Path out;
    size_t k=1;
    for(int i=0;i<=n;i++) {
        const double at=run.back()*i/n;
        while(k+1<p.size() && run[k]<at) ++k;
        const double t=std::clamp((at-run[k-1])/std::max(1.e-9,run[k]-run[k-1]),0.,1.);
        out.push_back(p[k-1]+(p[k]-p[k-1])*t);
    }
    return out;
}
Path Curve(Spot a,Spot m,Spot b,int n)
{
    Path out;
    for(int i=0;i<=n;i++) { const double t=double(i)/n; out.push_back(a*((1.-t)*(1.-t))+m*(2.*t*(1.-t))+b*(t*t)); }
    return out;
}

struct Corners { std::vector<Path> kerb,front; };        // for every gap between two streets: along the kerb, and along the houses

struct Works {
    const Plan& plan;
    std::vector<std::vector<Mouth>> mouths;
    std::vector<Crossroad> roads;
    std::vector<Corners> corners;
    std::vector<Stretch> stretches;

    explicit Works(const Plan& p):plan(p)
    {
        mouths.resize(p.nodes.size()); roads.resize(p.nodes.size()); corners.resize(p.nodes.size());
        for(size_t n=0;n<p.nodes.size();n++) Junction(n);
        for(size_t k=0;k<p.streets.size();k++) {
            const Street& s=p.streets[k];
            if(s.way==Way::Walk) continue;
            struct Cut { double from,to; };
            std::map<int,Cut> cuts;
            for(const Arm& a:p.arms) if(a.street==int(k) && !mouths[size_t(a.node)].empty()) {
                Cut& c=cuts.try_emplace(a.node,Cut{a.s,a.s}).first->second;
                if(a.dir<0) c.from=a.s-a.trim; else c.to=a.s+a.trim;
            }
            std::vector<Cut> row;
            for(const auto& c:cuts) row.push_back(c.second);
            std::sort(row.begin(),row.end(),[](const Cut& a,const Cut& b) { return a.from<b.from; });
            double at=0.;
            bool first=false;
            for(const Cut& c:row) {
                if(c.from-at>.5) stretches.push_back({int(k),at,c.from,first,true});
                at=c.to; first=true;
            }
            if(s.Length()-at>.5) stretches.push_back({int(k),at,s.Length(),first,false});
        }
    }
    // How wide a pavement can be here before it meets the pavement of another street: each keeps its own half.
    double Room(int street,Spot kerb,Spot out,double walk) const
    {
        const auto other=[&](double w) {
            const Spot q=kerb+out*w;
            double e=1.e9;
            for(const Arm& a:plan.arms) {
                if(a.street==street) continue;
                const Node& n=plan.nodes[size_t(a.node)];
                if(std::abs(n.x-q.x)>75. || std::abs(n.y-q.y)>75.) continue;
                const Street& s=plan.streets[size_t(a.street)];
                for(double t=0.;t<70.;t+=4.) {
                    const double at=a.s+a.dir*t;
                    if(at<0. || at>s.Length()) break;
                    const Waypoint u=s.At(at),v=s.At(std::clamp(at+a.dir*4.,0.,s.Length()));
                    const Spot d{v.x-u.x,v.y-u.y};
                    const double f=std::clamp(((q.x-u.x)*d.x+(q.y-u.y)*d.y)/std::max(1.e-9,d.x*d.x+d.y*d.y),0.,1.);
                    e=std::min(e,std::hypot(u.x+d.x*f-q.x,u.y+d.y*f-q.y)-s.half);
                }
            }
            return e;
        };
        if(other(walk)>=walk) return walk;
        double lo=0.,hi=walk;
        for(int k=0;k<7;k++) { const double m=(lo+hi)*.5; (other(m)>=m?lo:hi)=m; }
        return std::max(.35,lo);
    }
    void Junction(size_t n)
    {
        const Node& node=plan.nodes[n];
        const Spot mid{node.x,node.y};
        std::vector<Mouth>& in=mouths[n];
        int crossing=0,last=-1;
        bool more=false;
        for(const Arm& a:plan.arms) if(a.node==int(n)) {
            const Street& s=plan.streets[size_t(a.street)];
            const double at=std::clamp(a.s+a.dir*a.trim,0.,s.Length());
            const Waypoint q=s.At(at);
            const double yaw=s.Yaw(at)+(a.dir<0?Pi:0.);        // away from the middle
            const Spot side{-std::sin(yaw),std::cos(yaw)};
            const Spot p{q.x,q.y};
            in.push_back({p-side*s.half,p+side*s.half,{-std::cos(yaw),-std::sin(yaw)},std::atan2(q.y-node.y,q.x-node.x),s.walk,a.trim,a.street,false});
            crossing++; more|=last>=0 && last!=a.street; last=a.street;
        }
        for(const Approach& d:Approaches) if(d.mouth && std::hypot(d.x-node.x,d.y-node.y)<1.) {
            const Spot way{std::cos(d.yaw),std::sin(d.yaw)},side{-way.y,way.x},p=mid+way*13.;
            in.push_back({p-side*d.half,p+side*d.half,way*-1.,d.yaw,3.4,13.,-1,true});
            crossing++; more=true;
        }
        if(crossing<2 || (!more && node.ring<=0.)) { in.clear(); return; }       // a street that just goes on
        std::sort(in.begin(),in.end(),[](const Mouth& a,const Mouth& b) { return a.yaw<b.yaw; });
        Crossroad& road=roads[n];
        road.node=int(n); road.x=node.x; road.y=node.y;
        for(size_t k=0;k<in.size();k++) {
            const Mouth &a=in[k],&b=in[(k+1)%in.size()];
            // Round with the angle: from the right kerb of the one to the left kerb of the next.
            const Spot p=a.right,q=b.left;
            const Spot pa=p-Spot{-a.in.y,a.in.x}*a.walk,qa=q+Spot{-b.in.y,b.in.x}*b.walk;     // where the houses stand
            Path kerb,front;
            const double open=std::remainder(b.yaw-a.yaw,2.*Pi)+(std::remainder(b.yaw-a.yaw,2.*Pi)<=0.?2.*Pi:0.);
            if(node.ring>0.) {
                const double R=node.ring+Lane;
                const auto hit=[&](Spot from,Spot way,double r) {      // where a line meets the circle
                    const Spot d=from-mid; const double h=d.x*way.x+d.y*way.y,c=d.x*d.x+d.y*d.y-r*r;
                    const double t=-h-std::sqrt(std::max(0.,h*h-c));
                    return from+way*std::max(0.,t);
                };
                const auto angle=[&](Spot s) { return std::atan2(s.y-node.y,s.x-node.x); };
                const auto arc=[&](Path& out,double r,double from,double to) {
                    double span=std::remainder(to-from,2.*Pi); if(span<-.6) span+=2.*Pi;
                    const int m=std::max(2,int(std::abs(span)*r/2.));
                    for(int i=0;i<=m;i++) out.push_back(mid+Spot{std::cos(from+span*i/m),std::sin(from+span*i/m)}*r);
                };
                const Spot ca=hit(p,a.in,R),cb=hit(q,b.in,R);
                const double turn=std::min(5.,std::max(.5,std::remainder(angle(cb)-angle(ca),2.*Pi)*R*.45))/R;
                const Spot ea=mid+Spot{std::cos(angle(ca)+turn),std::sin(angle(ca)+turn)}*R,eb=mid+Spot{std::cos(angle(cb)-turn),std::sin(angle(cb)-turn)}*R;
                kerb=Curve(p,ca,ea,6); arc(kerb,R,angle(ea),angle(eb));
                const Path back=Curve(eb,cb,q,6); kerb.insert(kerb.end(),back.begin(),back.end());
                const Spot fa=hit(pa,a.in,R+3.4),fb=hit(qa,b.in,R+3.4);
                front.push_back(pa); arc(front,R+3.4,angle(fa),angle(fb)); front.push_back(qa);
                kerb=Along(kerb,24); front=Along(front,24);
            } else {
                const double det=Cross(a.in,b.in);
                const auto meet=[&](Spot u,Spot v,Spot& at) {
                    if(std::abs(det)<.12) return false;
                    const double t=Cross(v-u,b.in)/det,r=Cross(v-u,a.in)/det;
                    at=u+a.in*t;
                    return t>.2 && r>.2 && t<60. && r<60.;
                };
                Spot m=p;
                const bool sharp=open<2.75 && meet(p,q,m);
                if(sharp) kerb=Curve(p,m,q,12);
                else {
                    const double k3=Long(q-p)*.36;
                    const Spot u=p+a.in*k3,v=q+b.in*k3;
                    for(int i=0;i<=12;i++) { const double t=i/12.,w=1.-t; kerb.push_back(p*(w*w*w)+u*(3.*w*w*t)+v*(3.*w*t*t)+q*(t*t*t)); }
                }
                Spot o;
                if(sharp) {
                    const double wa=a.out?a.walk:Room(a.street,p,Spot{a.in.y,-a.in.x},a.walk),wb=b.out?b.walk:Room(b.street,q,Spot{-b.in.y,b.in.x},b.walk);
                    const Spot na=p+Spot{a.in.y,-a.in.x}*wa,nb=q+Spot{-b.in.y,b.in.x}*wb;
                    if(meet(pa,qa,o)) { const Path x=Along({pa,o},6),y=Along({o,qa},6); front=x; front.insert(front.end(),y.begin()+1,y.end()); }
                    else front=Along({na,(na+nb)*.5,nb},12);
                } else {
                    for(int i=0;i<=12;i++) {
                        const Spot t=Unit(kerb[size_t(std::min(12,i+1))]-kerb[size_t(std::max(0,i-1))]);
                        front.push_back(kerb[size_t(i)]+Spot{-t.y,t.x}*(-1.)*(a.walk+(b.walk-a.walk)*i/12.));
                    }
                    front.front()=pa; front.back()=qa;
                }
            }
            corners[n].kerb.push_back(kerb); corners[n].front.push_back(front);
            for(const Spot& s:kerb) { road.edge.push_back({s.x,s.y,0.}); road.reach=std::max(road.reach,std::hypot(s.x-node.x,s.y-node.y)); }
        }
    }
};
// One of something for every town, made when somebody first asks for it.
template<class T> const T& Each(int town)
{
    static std::vector<std::unique_ptr<T>> all(static_cast<size_t>(Towns()));
    static std::vector<std::once_flag> once(static_cast<size_t>(Towns()));
    const size_t k=size_t(std::clamp(town,0,Towns()-1));
    std::call_once(once[k],[k] { all[k]=std::make_unique<T>(Of(int(k))); });
    return *all[k];
}
const Works& Works_(int town) { return Each<Works>(town); }

// The paving before a house that stands a little back from its pavement: how deep it is, every two metres along its front.
struct Court { int street=-1; double s=0.,half=0.; std::vector<double> deep; };
Court CourtOf(const Plan& plan,const Lot& l)
{
    Court c;
    if(l.garden || l.kind==Build::Gate) return c;
    const Near at=Nearest(plan,l.x,l.y,30.,true,false);
    if(at.street<0) return c;
    const Street& s=plan.streets[size_t(at.street)];
    const double most=l.kind==Build::Mark?15.:7.;
    // Beside stairs the ground stays green.
    if(s.way==Way::Walk) for(double d=-6.;d<=6.;d+=1.5) { const double a=std::clamp(at.s+d,0.,s.Length()),b=std::clamp(a+1.5,0.,s.Length()); if(std::abs(s.At(b).z-s.At(a).z)>.1*std::max(.1,b-a)) return c; }
    const Spot out{std::cos(l.yaw),std::sin(l.yaw)},side{-out.y,out.x};
    const double half=l.front*.5+(l.kind==Build::Mark?0.:.4);
    const int many=std::max(3,int(std::ceil(half))+1);
    std::vector<double> deep;
    double longest=0.;
    for(int k=0;k<many;k++) {
        const Spot a=Spot{l.x,l.y}+side*(-half+2.*half*k/(many-1));
        double d=0.;
        while(d<most && Clear(plan,a.x+out.x*d,a.y+out.y*d,20.,true,false)>-.04) d+=.1;
        if(d>=most) return c;
        longest=std::max(longest,d); deep.push_back(d);
    }
    if(longest<.3) return c;
    c.street=at.street; c.s=at.s; c.half=half; c.deep=std::move(deep);
    return c;
}
// The same, to be asked for a place: only the forecourts near it.
struct Yards {
    struct One { double x,y,yaw,half; std::vector<double> deep; bool walk; };
    std::vector<One> all;
    std::map<std::pair<int,int>,std::vector<int>> cells;
    explicit Yards(const Plan& plan)
    {
        for(const Lot& l:Lots(plan.town)) {
            const Court c=CourtOf(plan,l);
            if(c.deep.empty()) continue;
            const double r=std::hypot(c.half,*std::max_element(c.deep.begin(),c.deep.end()));
            const int id=int(all.size());
            all.push_back({l.x,l.y,l.yaw,c.half,c.deep,plan.streets[size_t(c.street)].way==Way::Walk});
            for(int i=int(std::floor((l.x-r)/16.));i<=int(std::floor((l.x+r)/16.));i++) for(int j=int(std::floor((l.y-r)/16.));j<=int(std::floor((l.y+r)/16.));j++) cells[{i,j}].push_back(id);
        }
    }
    double Top(double x,double y) const
    {
        const auto at=cells.find({int(std::floor(x/16.)),int(std::floor(y/16.))});
        if(at!=cells.end()) for(int id:at->second) {
            const One& o=all[size_t(id)];
            const double dx=x-o.x,dy=y-o.y,u=dx*std::cos(o.yaw)+dy*std::sin(o.yaw),v=-dx*std::sin(o.yaw)+dy*std::cos(o.yaw);
            if(u<-.31 || std::abs(v)>o.half) continue;
            const double f=(v+o.half)/(2.*o.half)*double(o.deep.size()-1); const size_t k=std::min(size_t(f),o.deep.size()-2);
            if(u<=o.deep[k]+(o.deep[k+1]-o.deep[k])*(f-double(k))) return o.walk?PathTop-.004:WalkTop-.006;
        }
        return 0.;
    }
};
double Yard(double x,double y)
{
    return Each<Yards>(TownAt(x,y)).Top(x,y);
}

struct Painter {
    const Plan& plan;
    std::map<std::array<int,4>,Sheet> sheets;
    std::vector<Step> treads;
    static constexpr double Tile=240.,Repeat=48.;      // the engine keeps metres along a street in half precision: they start again
    Sheet& On(Skin skin,int kind,double x,double y)
    {
        const int i=int(std::floor((x-plan.x0)/Tile)),j=int(std::floor((y-plan.y0)/Tile));
        Sheet& s=sheets[{int(skin),kind,i,j}];
        s.skin=skin; s.kind=kind; s.x=plan.x0+(i+.5)*Tile; s.y=plan.y0+(j+.5)*Tile;
        return s;
    }
    static Corner At(double x,double y,double up,double u,double v,double s,double t)
    {
        const double d=.8,dx=(Level(x+d,y)-Level(x-d,y))/(2.*d),dy=(Level(x,y+d)-Level(x,y-d))/(2.*d),l=std::sqrt(1.+dx*dx+dy*dy);
        Corner c{};
        c.x=float(x); c.y=float(y); c.z=float(Ground+Level(x,y)+up); c.nx=float(-dx/l); c.ny=float(-dy/l); c.nz=float(1./l);
        c.u=float(u); c.v=float(v); c.s=float(s); c.t=float(t);
        return c;
    }
    static void Tri(Sheet& s,int a,int b,int c)
    {
        const Corner &p=s.corners[size_t(a)],&q=s.corners[size_t(b)],&r=s.corners[size_t(c)];
        const double ux=q.x-p.x,uy=q.y-p.y,uz=q.z-p.z,vx=r.x-p.x,vy=r.y-p.y,vz=r.z-p.z;
        const double nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
        if(nx*nx+ny*ny+nz*nz<1.e-10) return;
        if(nx*p.nx+ny*p.ny+nz*p.nz>0.) std::swap(b,c);        // the engine looks at the other side
        s.faces.push_back(a); s.faces.push_back(b); s.faces.push_back(c);
    }
    static void Quad(Sheet& s,int a,int b,int c,int d) { Tri(s,a,b,c); Tri(s,a,c,d); }      // round the edge
    // Rows of equally many corners, one after the other: the cloth between them.
    static void Weave(Sheet& s,int first,int second,int many) { for(int k=0;k+1<many;k++) Quad(s,first+k,second+k,second+k+1,first+k+1); }
    static int Push(Sheet& s,Corner c) { s.corners.push_back(c); return int(s.corners.size())-1; }

    // The kerb, the top of the pavement and the skirt behind it, from kerb to front.
    int Edge(Sheet& s,Spot kerb,Spot front,double v,double b,double half)
    {
        const double wide=Long(front-kerb);
        const Spot out=Unit(front-kerb);
        const int first=int(s.corners.size());
        Corner c=At(kerb.x,kerb.y,-.12,0.,v,b,half); c.nx=float(-out.x); c.ny=float(-out.y); c.nz=0.f; Push(s,c);
        c=At(kerb.x+out.x*.012,kerb.y+out.y*.012,Walk_(kerb.x,kerb.y)-.02,.0,v,b,half); c.nx=float(-out.x); c.ny=float(-out.y); c.nz=0.f; Push(s,c);
        c=At(kerb.x+out.x*.035,kerb.y+out.y*.035,Walk_(kerb.x,kerb.y),.03,v,b,half); Push(s,c);
        for(double f:{.5,1.}) Push(s,At(kerb.x+out.x*wide*f,kerb.y+out.y*wide*f,Walk_(kerb.x,kerb.y),wide*f,v,b,half));
        c=At(front.x,front.y,Walk_(kerb.x,kerb.y),wide,v,b,half); c.nx=float(out.x); c.ny=float(out.y); c.nz=0.f; Push(s,c);
        c=At(front.x+out.x*.02,front.y+out.y*.02,-1.1,wide,v,b,half); c.nx=float(out.x); c.ny=float(out.y); c.nz=0.f; Push(s,c);
        return first;
    }
    static void Edges(Sheet& s,int a,int b) { for(int k:{0,1,2,3,5}) Quad(s,a+k,b+k,b+k+1,a+k+1); }

    void Streets(const Works& works)
    {
        for(const Stretch& part:works.stretches) {
            const Street& s=plan.streets[size_t(part.street)];
            const double span=part.to-part.from;
            const int n=std::max(2,2*int(std::ceil(span/6.)));          // even: there is a row exactly half way
            const double brick=s.way==Way::Street?1.:0.;
            int road=-1,left=-1,right=-1;
            double since=0.;
            Sheet *on=nullptr,*side=nullptr;
            for(int k=0;k<=n;k++) for(int turn=0;turn<(k==n/2?2:1);turn++) {
                const bool late=k>n/2 || turn;
                const double at=part.from+span*k/n,b=late?part.to-at:at-part.from,yaw=s.Yaw(at);
                const bool zebra=late?part.last:part.first;
                const Waypoint q=s.At(at);
                const Spot p{q.x,q.y},across{-std::sin(yaw),std::cos(yaw)};
                // A new sheet begins where the tile ends: the last row is laid twice.
                const auto lay=[&](Sheet& r,Sheet& w,double base) {
                    const double g=at-base,far=zebra?std::min(b,40.):40.;
                    const int first=int(r.corners.size());
                    for(double f:{-1.,-.5,0.,.5,1.}) {
                        Corner c=At(p.x+across.x*s.half*f,p.y+across.y*s.half*f,RoadTop,s.half*f,g,far,s.half);
                        c.g=late?1.f:0.f; c.b=zebra?1.f:0.f; c.a=float(brick);
                        r.corners.push_back(c);
                    }
                    const auto edge=[&](double sign) {
                        const Spot kerb=p+across*(s.half*sign),out=across*sign;
                        return Edge(w,kerb,kerb+out*works.Room(part.street,kerb,out,s.walk),g,far,s.half);
                    };
                    const int many=int(w.corners.size()),l=edge(-1.),t=edge(1.);
                    // On a deck in the air it is the street that says how high it lies.
                    for(const Flyover& f:plan.overs) if(f.street==part.street && at>f.from-5. && at<f.to+5.) {
                        const auto raise=[&](Corner& c) { c.z+=float(q.z-Level(c.x,c.y)); };
                        for(size_t c=size_t(first);c<r.corners.size();c++) { raise(r.corners[c]); r.corners[c].nx=r.corners[c].ny=0.f; r.corners[c].nz=1.f; }
                        for(size_t c=size_t(many);c<w.corners.size();c++) raise(w.corners[c]);
                    }
                    return std::array<int,3>{first,l,t};
                };
                Sheet &r=On(Skin::Road,0,p.x,p.y),&w=On(Skin::Side,Quarter(p.x,p.y),p.x,p.y);
                const double base=Repeat*std::floor(at/Repeat);
                if(on && (on!=&r || side!=&w || base!=since) && !turn) {
                    const auto id=lay(*on,*side,since);
                    Weave(*on,road,id[0],5); Edges(*side,left,id[1]); Edges(*side,right,id[2]);
                    on=nullptr;
                }
                since=base;
                const auto id=lay(r,w,base);
                if(on && !turn) { Weave(r,road,id[0],5); Edges(w,left,id[1]); Edges(w,right,id[2]); }
                on=&r; side=&w; road=id[0]; left=id[1]; right=id[2];
            }
        }
    }
    void Crossings(const Works& works)
    {
        for(size_t n=0;n<plan.nodes.size();n++) {
            const Crossroad& road=works.roads[n];
            if(road.edge.empty()) continue;
            const Node& node=plan.nodes[n];
            double brick=1.;
            for(const Mouth& m:works.mouths[n]) if(m.street<0 || plan.streets[size_t(m.street)].way!=Way::Street) brick=0.;
            Sheet& r=On(Skin::Road,0,node.x,node.y);
            const auto corner=[&](double x,double y,double u) { Corner c=At(x,y,RoadTop,u,0.,0.,0.); c.r=1.f; c.a=float(brick); return c; };
            const int m=int(road.edge.size());
            // From the edge inwards: rings of corners, the last one the middle or the island.
            int before=-1;
            for(int ring=0;ring<4;ring++) {
                const int first=int(r.corners.size());
                for(int k=0;k<=m;k++) {
                    const Waypoint& e=road.edge[size_t(k%m)];
                    double x=e.x,y=e.y;
                    const double far=std::hypot(x-node.x,y-node.y),end=node.ring>0.?node.ring:0.,to=end+(far-end)*(1.-ring/3.);
                    x=node.x+(x-node.x)/far*to; y=node.y+(y-node.y)/far*to;
                    r.corners.push_back(corner(x,y,far-to));
                }
                if(before>=0) Weave(r,before,first,m+1);
                before=first;
            }
            if(node.ring>0.) {
                // The island: a kerb, a ring of stones, and grass that rises to the middle.
                Sheet &w=On(Skin::Side,Quarter(node.x,node.y),node.x,node.y),&g=On(Skin::Grass,0,node.x,node.y);
                constexpr int Around=48;
                int last=-1,green=-1;
                for(int k=0;k<=Around;k++) {
                    const double a=k*2.*Pi/Around; const Spot o{std::cos(a),std::sin(a)},mid{node.x,node.y};
                    const int id=Edge(w,mid+o*node.ring,mid+o*(node.ring-1.3),a*node.ring,40.,3.);
                    if(last>=0) Edges(w,last,id);
                    last=id;
                    const int first=int(g.corners.size());
                    for(double f:{1.,.75,.5,.25,0.}) { const double d=(node.ring-1.25)*f; Corner c=At(node.x+o.x*d,node.y+o.y*d,WalkTop-.03+Mound(node.ring,d),d,0.,0.,0.); c.nx+=float(o.x*.16*f); c.ny+=float(o.y*.16*f); g.corners.push_back(c); }
                    if(green>=0) Weave(g,green,first,5);
                    green=first;
                }
            }
            const Corners& c=works.corners[n];
            for(size_t k=0;k<c.kerb.size();k++) {
                Sheet& w=On(Skin::Side,Quarter(node.x,node.y),node.x,node.y);
                int last=-1;
                double run=0.;
                for(size_t i=0;i<c.kerb[k].size();i++) {
                    if(i) run+=Long(c.kerb[k][i]-c.kerb[k][i-1]);
                    const int id=Edge(w,c.kerb[k][i],c.front[k][i],run,0.,5.6);
                    if(last>=0) Edges(w,last,id);
                    last=id;
                }
            }
        }
    }
    static double Mound(double ring,double d) { const double t=1.-d/ring; return .9*t*t*(3.-2.*t); }

    // Quays and walks. Where they come to a street or a square they dive under it.
    void Paths()
    {
        for(const Street& s:plan.streets) {
            if(s.way!=Way::Walk) continue;
            const int kind=PathKind(s);
            // Steps where it is steep.
            double at=0.,stand=0.;
            const auto steep=[&](double x) { return std::abs(s.At(std::min(s.Length(),x+1.5)).z-s.At(std::max(0.,x-1.5)).z)/3.>.115; };
            Sheet* on=nullptr;
            int last=-1;
            double base=0.,since=0.;
            const auto row=[&](Sheet& r,double run,double level,bool stairs) {
                const Waypoint q=s.At(run); const double yaw=s.Yaw(run);
                const int first=int(r.corners.size());
                for(double f:{-1.,-.5,0.,.5,1.}) {
                    const double x=q.x-std::sin(yaw)*s.half*f,y=q.y+std::cos(yaw)*s.half*f;
                    Corner c=At(x,y,PathTop+(kind%3)*.006-Dive(x,y,true),s.half*f+s.half,run-base,0.,s.half);
                    if(stairs) { c.z=float(Ground+level); c.nx=c.ny=0.f; c.nz=1.f; }
                    r.corners.push_back(c);
                }
                for(double f:{-1.,1.}) for(double down:{0.,.9}) {
                    const double x=q.x-std::sin(yaw)*(s.half+down*.02)*f,y=q.y+std::cos(yaw)*(s.half+down*.02)*f;
                    Corner c=At(x,y,PathTop+(kind%3)*.006-Dive(x,y,true)-down,0.,run-base,0.,s.half);
                    if(stairs) c.z=float(Ground+level-down*1.2);
                    c.nx=float(-std::sin(yaw)*f); c.ny=float(std::cos(yaw)*f); c.nz=0.f;
                    r.corners.push_back(c);
                }
                return first;
            };
            const auto join=[&](Sheet& r,int a,int b) { Weave(r,a,b,5); Quad(r,a+5,b+5,b+6,a+6); Quad(r,a+7,b+7,b+8,a+8); };
            while(at<s.Length()-.01) {
                const Waypoint q=s.At(at);
                Sheet& r=On(Skin::Path,kind,q.x,q.y);
                base=Repeat*std::floor(at/Repeat);
                if(steep(at)) {
                    // One step: as long as it has to be to rise fifteen centimetres.
                    const double here=s.At(at).z,slope=(s.At(std::min(s.Length(),at+.6)).z-s.At(std::max(0.,at-.6)).z)/1.2;
                    const double tread=std::min(std::clamp(.15/std::max(.05,std::abs(slope)),.34,1.4),s.Length()-at);
                    stand=.5*(here+s.At(at+tread).z)+PathTop;
                    const int a=row(r,at,stand,true),b=row(r,at+tread,stand,true);
                    const Waypoint h=s.At(at+tread*.5);
                    treads.push_back({int(&s-plan.streets.data()),h.x,h.y,stand,s.Yaw(at+tread*.5),tread,s.half});
                    join(r,a,b);
                    // Its face, on both ends, as deep as a step and more.
                    for(double e:{0.,1.}) {
                        const Waypoint u=s.At(at+tread*e); const double yaw=s.Yaw(at+tread*e),sign=e>0.?1.:-1.;
                        Sheet& f=On(Skin::Stone,1,q.x,q.y);
                        const int first=int(f.corners.size());
                        for(double w:{-1.,1.}) for(double down:{0.,.34}) {
                            Corner c=At(u.x-std::sin(yaw)*s.half*w,u.y+std::cos(yaw)*s.half*w,0.,w*s.half,down,0.,0.);
                            c.z=float(Ground+stand-down); c.nx=float(std::cos(yaw)*sign); c.ny=float(std::sin(yaw)*sign); c.nz=0.f;
                            f.corners.push_back(c);
                        }
                        Quad(f,first,first+1,first+3,first+2);
                    }
                    at+=tread; on=nullptr;
                    continue;
                }
                const double next=std::min(s.Length(),at+1.5);
                if(on!=&r || base!=since) last=row(r,at,0.,false);
                since=base;
                const int id=row(r,next,0.,false);
                join(r,last,id);
                last=id; on=&r; at=next;
            }
        }
        // The walls of the water. The side of a canal that has no quay gets a border of clinkers with a stone edge.
        for(const Canal& c:plan.canals) {
            const size_t n=c.line.size()-1;
            double turn=0.;
            for(size_t i=0;i<n;i++) turn+=c.line[i].x*c.line[i+1].y-c.line[i+1].x*c.line[i].y;
            const double inner=turn>0.?1.:-1.;
            for(double sign:{-1.,1.}) {
                if(!c.closed && sign<0.) continue;      // round a harbour in one go
                int last=-1,wall=-1;
                Sheet *on=nullptr,*stone=nullptr;
                double run=0.,base=0.,since=0.;
                const double whole=Circuit(c,c.half);
                const int pieces=int(whole/1.5);
                for(int k=0;k<=pieces;k++) {
                    run=whole*k/pieces;
                    Spot o,edge;
                    if(c.closed) {
                        const Waypoint q=AtOf(c,run),e0=AtOf(c,std::fmod(run-1.5+whole,whole)),e1=AtOf(c,std::fmod(run+1.5,whole));
                        const Spot t=Unit({e1.x-e0.x,e1.y-e0.y});
                        o={-t.y*sign,t.x*sign}; edge=Spot{q.x,q.y}+o*c.half;
                    } else { Waypoint away; const Waypoint q=wijk::Round(c,c.half,k==pieces?0.:run,&away); edge={q.x,q.y}; o={away.x,away.y}; }
                    const int across=(!c.closed && !c.sea) || (c.closed && sign==inner)?3:5;      // corners across: a wide one follows the land that he walks on
                    // A harbour has no quay of its own: there the paving goes on up to the street, or as far as the land was dug away for the wall.
                    double wide=!c.closed || sign==inner?1.:4.9;
                    if(!c.closed && c.sea) {
                        wide=6.2;
                        for(double d=1.;d<11.;d+=.25) if(Clear(plan,edge.x+o.x*d,edge.y+o.y*d,3.,false)<-.3) { wide=d+.15; break; }
                    }
                    const auto lay=[&](Sheet& r) {
                        const int first=int(r.corners.size());
                        for(int k_=0;k_<across;k_++) { const double d=k_<2?.5*k_:.5+(wide-.5)*(k_-1)/(across-2),x=edge.x+o.x*d,y=edge.y+o.y*d; r.corners.push_back(At(x,y,PathTop+(d<.6?.02:0.)-Dive(x,y,false),d,run-since,0.,wide)); }
                        return first;
                    };
                    const auto face=[&](Sheet& r) {
                        const int first=int(r.corners.size());
                        const double x=edge.x,y=edge.y,top=Ground+Level(x,y)+PathTop+.02-Dive(x,y,false);
                        for(double f:{0.,.5,1.}) { Corner v=At(x-o.x*.03*f,y-o.y*.03*f,0.,run,0.,0.,0.); v.z=float(top+(CanalFloor-.4-top)*f); v.v=float(-v.z); v.nx=float(-o.x); v.ny=float(-o.y); v.nz=0.f; r.corners.push_back(v); }
                        return first;
                    };
                    Sheet &r=On(Skin::Path,1,edge.x,edge.y),&w=On(Skin::Stone,0,edge.x,edge.y);
                    base=Repeat*std::floor(run/Repeat);
                    if(Level(edge.x+o.x*1.5,edge.y+o.y*1.5)+Ground<.35) { on=nullptr; continue; }       // open water behind it: no wall
                    if(on && (on!=&r || base!=since)) { Weave(*on,last,lay(*on),across); Weave(*stone,wall,face(*stone),3); on=nullptr; }
                    since=base;
                    const int id=lay(r),im=face(w);
                    if(on) { Weave(r,last,id,across); Weave(w,wall,im,3); }
                    last=id; wall=im; on=&r; stone=&w;
                }
            }
        }
    }
    static Waypoint AtOf(const Canal& c,double s)
    {
        const size_t k=std::clamp<size_t>(size_t(std::upper_bound(c.run.begin(),c.run.end(),s)-c.run.begin()),1,c.line.size()-1);
        const double t=(s-c.run[k-1])/std::max(1.e-9,c.run[k]-c.run[k-1]);
        const Waypoint &a=c.line[k-1],&b=c.line[k];
        return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,0.};
    }
    // Between the pavement and a house that stands a little back: paved in the pattern of that pavement, up to the door.
    void Courts()
    {
        for(const Lot& l:Lots(plan.town)) {
            const Court c=CourtOf(plan,l);
            if(c.deep.empty()) continue;
            const Street& s=plan.streets[size_t(c.street)];
            const bool walk=s.way==Way::Walk;
            const double base=Repeat*std::floor(c.s/Repeat),top=walk?PathTop-.004:WalkTop-.006;
            Sheet& r=walk?On(Skin::Path,PathKind(s),l.x,l.y):On(Skin::Side,Quarter(l.x,l.y),l.x,l.y);
            const Spot out{std::cos(l.yaw),std::sin(l.yaw)},side{-out.y,out.x};
            int before=-1;
            const int many=int(c.deep.size()),rows=4;
            for(int k=0;k<many;k++) {
                const Spot a=Spot{l.x,l.y}+side*(-c.half+2.*c.half*k/(many-1))-out*.3;
                const int first=int(r.corners.size());
                for(int i=0;i<rows;i++) {
                    const Spot q=a+out*((c.deep[size_t(k)]+.3)*i/(rows-1));
                    const Near n=Nearest(plan,q.x,q.y,40.,walk,false);
                    const double v=n.street==c.street?n.s-base:c.s-base;
                    r.corners.push_back(At(q.x,q.y,top,walk?n.side+s.half:std::abs(n.side)-s.half,v,40.,s.half));
                }
                if(before>=0) Weave(r,before,first,rows);
                before=first;
                // Its sides go down into the ground.
                if(k==0 || k==many-1) {
                    int last=-1;
                    for(int i=0;i<rows;i++) {
                        Corner u=r.corners[size_t(first+i)];
                        const double sign=k?1.:-1.;
                        u.nx=float(side.x*sign); u.ny=float(side.y*sign); u.nz=0.f;
                        const int id=Push(r,u); u.z-=.9f; Push(r,u);
                        if(last>=0) Quad(r,last,id,id+1,last+1);
                        last=id;
                    }
                }
            }
        }
    }
    static int PathKind(const Street& s)
    {
        return s.steps?2:!std::strcmp(s.name,"Havenkade")?3:0;
    }
    // The pattern of a square: the old towns have clinkers in arcs and rings, the new city its waves.
    static int SquareKind(const Plan& plan,int n) { return (plan.kind==Kind::New?2:0)+n%2; }
    // How far something that ends at a street or a square goes down there, to lie under it.
    double Dive(double x,double y,bool squares) const
    {
        if(Clear(plan,x,y,2.,false)<-.25) return .32;
        // A quay that only touches a square stays as high as it is.
        const auto deep=[&](const std::vector<Waypoint>& edge) {
            for(size_t i=0;i<edge.size();i++) {
                const Waypoint &a=edge[i],&b=edge[(i+1)%edge.size()]; const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.);
                if(std::hypot(a.x+dx*t-x,a.y+dy*t-y)<1.) return false;
            }
            return true;
        };
        if(squares) for(const Patch& p:plan.patches) if(Paved(p.kind) && Inside(p.edge,x,y) && deep(p.edge)) return .32;
        return 0.;
    }
    // A closed line with dents in it, as triangles: one ear after the other.
    static std::vector<Path> Ears(const std::vector<Waypoint>& edge,double sign)
    {
        std::vector<Path> out;
        Path left; for(const Waypoint& e:edge) left.push_back({e.x,e.y});
        while(left.size()>2) {
            const size_t m=left.size();
            size_t ear=m;
            for(size_t i=0;i<m && ear==m;i++) {
                const Spot a=left[(i+m-1)%m],b=left[i],c=left[(i+1)%m];
                if(sign*Cross(b-a,c-b)<=1.e-9) continue;
                bool free=true;
                for(size_t k=0;k<m && free;k++) {
                    if(k==i || k==(i+1)%m || k==(i+m-1)%m) continue;
                    const Spot q=left[k];
                    free=!(sign*Cross(b-a,q-a)>=0. && sign*Cross(c-b,q-b)>=0. && sign*Cross(a-c,q-c)>=0.);
                }
                if(free) ear=i;
            }
            if(ear==m) break;
            out.push_back({left[(ear+m-1)%m],left[ear],left[(ear+1)%m]});
            left.erase(left.begin()+long(ear));
        }
        return out;
    }
    void Squares()
    {
        for(size_t n=0;n<plan.patches.size();n++) {
            const Patch& p=plan.patches[n];
            if(!Paved(p.kind)) continue;
            double x0=1.e9,x1=-1.e9,y0=1.e9,y1=-1.e9,turn=0.;
            const size_t m=p.edge.size();
            for(size_t i=0;i<m;i++) { const Waypoint &a=p.edge[i],&b=p.edge[(i+1)%m]; x0=std::min(x0,a.x); x1=std::max(x1,a.x); y0=std::min(y0,a.y); y1=std::max(y1,a.y); turn+=a.x*b.y-b.x*a.y; }
            const double sign=turn>0.?1.:-1.,mx=(x0+x1)*.5,my=(y0+y1)*.5;
            const std::vector<Path> parts=Ears(p.edge,sign);
            for(double y=y0;y<y1;y+=4.) for(double x=x0;x<x1;x+=4.) for(const Path& part:parts) {
                Path cell{{x,y},{x+4.,y},{x+4.,y+4.},{x,y+4.}};
                for(size_t i=0;i<3 && !cell.empty();i++) {
                    const Spot &a=part[i],&b=part[(i+1)%3];
                    const auto in=[&](Spot s) { return sign*((b.x-a.x)*(s.y-a.y)-(b.y-a.y)*(s.x-a.x)); };
                    Path next;
                    for(size_t k=0;k<cell.size();k++) {
                        const Spot u=cell[k],v=cell[(k+1)%cell.size()]; const double du=in(u),dv=in(v);
                        if(du>=0.) next.push_back(u);
                        if((du>0. && dv<0.) || (du<0. && dv>0.)) next.push_back(u+(v-u)*(du/(du-dv)));
                    }
                    cell=next;
                }
                if(cell.size()<3) continue;
                Sheet& r=On(Skin::Square,SquareKind(plan,int(n)),mx,my);
                const int first=int(r.corners.size());
                for(const Spot& s:cell) r.corners.push_back(At(s.x,s.y,SquareTop-(Clear(plan,s.x,s.y,2.,false)<-.25?.32:0.),s.x-mx,s.y-my,0.,0.));
                for(size_t k=1;k+1<cell.size();k++) Tri(r,first,first+int(k),first+int(k)+1);
            }
            // Its edge, down into the ground.
            Sheet& f=On(Skin::Stone,1,mx,my);
            for(size_t i=0;i<m;i++) {
                const Waypoint &a=p.edge[i],&b=p.edge[(i+1)%m];
                const Spot t=Unit({b.x-a.x,b.y-a.y}),o{t.y*sign,-t.x*sign};
                const int steps=std::max(1,int(std::hypot(b.x-a.x,b.y-a.y)/4.));
                for(int k=0;k<=steps;k++) {
                    const double x=a.x+(b.x-a.x)*k/steps,y=a.y+(b.y-a.y)*k/steps;
                    for(double down:{0.,.8}) { Corner c=At(x,y,SquareTop-down,double(k)*4.,down,0.,0.); c.nx=float(o.x); c.ny=float(o.y); c.nz=0.f; Push(f,c); }
                    const int q=int(f.corners.size());
                    if(k) Quad(f,q-4,q-3,q-1,q-2);
                }
            }
        }
    }
};
}

const std::vector<Crossroad>& Crossroads(int town) { return Works_(town).roads; }
const std::vector<Stretch>& Stretches(int town) { return Works_(town).stretches; }

double Far(const Plan& p,double x,double y) { return std::hypot(x-p.x,y-p.y)/std::max(1.,p.reach); }
int Quarter(double x,double y)
{
    const Plan& p=Of(TownAt(x,y));
    const double far=Far(p,x,y),h=Level(x,y);
    double water=1.e9;
    for(const Canal& c:p.canals) for(size_t i=0;i<c.line.size();i+=3) water=std::min(water,std::hypot(c.line[i].x-x,c.line[i].y-y)-c.half);
    if(p.kind==Kind::New) return water<70.?1:far<.45?0:far<.8?4:h>6.5?2:3;       // the canal, the heart, round it, the hill, the edge
    if(water<90. || h<9.) return 1;                                               // the harbour
    return far<.35?0:h>62.?2:far<.8?3:4;                                          // the market, the ridge, the slope, the edge
}

// Past the gate of a town its street is over, square across: from there on the road of the country lies there. Without this a round cap of the
// street, as wide as half of it, counted as asphalt that nobody drew.
bool Beyond(double x,double y,double from)
{
    for(const Approach& a:Approaches) if(!a.mouth) {
        const double dx=x-a.x,dy=y-a.y; if(std::abs(dx)>30. || std::abs(dy)>30.) continue;
        const double u=dx*std::cos(a.yaw)+dy*std::sin(a.yaw),v=std::abs(dy*std::cos(a.yaw)-dx*std::sin(a.yaw));
        if(u>from && u<a.half+6. && v<a.half+8.) return true;
    }
    return false;
}
bool Driven(double x,double y)
{
    if(!Planned(x,y)) return false;
    const int town=TownAt(x,y);
    const Plan& p=Of(town);
    for(const Crossroad& c:Crossroads(town)) {
        if(c.edge.empty() || std::abs(c.x-x)>c.reach || std::abs(c.y-y)>c.reach) continue;
        const Node& n=p.nodes[size_t(c.node)];
        if(n.ring>0. && std::hypot(n.x-x,n.y-y)<n.ring) return false;
        if(Inside(c.edge,x,y)) return true;
    }
    if(Beyond(x,y,-.5)) return false;                 // half a metre over the edge, so that there is no crack between the two
    const Near n=Nearest(p,x,y,12.,false,false);
    return n.street>=0 && n.away<p.streets[size_t(n.street)].half;
}
double Crust(double x,double y)
{
    if(!Planned(x,y)) return 0.;
    if(Driven(x,y)) return RoadTop;
    const Plan& p=Of(TownAt(x,y));
    const bool past=Beyond(x,y,-.5);
    if(!past && Clear(p,x,y,1.,false,false)<0.) return Walk_(x,y);
    for(const Patch& f:p.patches) if(Paved(f.kind) && Inside(f.edge,x,y)) return SquareTop;
    if(!past && Clear(p,x,y,1.,true,false)<0.) return PathTop;
    const double shore=Canalside(p,x,y,6.);
    return shore>0. && shore<4.9?PathTop:Yard(x,y);
}

static std::vector<Step> flights[64];
const std::vector<Step>& StairSteps(int town) { return flights[size_t(std::clamp(town,0,63))]; }
static std::vector<Sheet> Make(int town)
{
    std::vector<Sheet> out;
    Painter paint{Of(town),{},{}};
    paint.Streets(Works_(town)); paint.Crossings(Works_(town)); paint.Paths(); paint.Squares(); paint.Courts();
    for(auto& s:paint.sheets) if(!s.second.faces.empty()) out.push_back(std::move(s.second));
    flights[size_t(town)]=std::move(paint.treads);
    return out;
}
static std::future<std::vector<Sheet>> early[64];
void Warm()
{
    for(int town=0;town<Towns();town++) early[town]=std::async(std::launch::async,[town] { Openings(town); return Make(town); });
}
std::vector<Sheet> Floor(int town)
{
    auto& ready=early[town];
    return ready.valid()?ready.get():Make(town);
}
}
