#include "IslandCityPlan.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <map>
#include <thread>
#include "IslandSnel.h"

namespace island
{
double WildLand(double x,double y);       // the land as the rivers left it (IslandShape.cpp)
namespace wijk
{
namespace
{
constexpr double Pi=3.141592653589793;
constexpr double Cell=20.;      // the drawers in which the pieces of streets are kept
constexpr double Mesh=4.;       // the net on which the height of the land is kept
double Eased(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
double Turned(double a) { return std::remainder(a,2.*Pi); }
double Gap(const Waypoint& a,const Waypoint& b) { return std::hypot(b.x-a.x,b.y-a.y); }

// What the program has grown: tables of numbers.
struct Line { const char* name; int way,first,many,knot,knots; };       // way: 0 boulevard, 1 avenue, 2 street, 3 a road without traffic, 4 stairs, 5 an alley
struct Area { const char* name; int park; float z,x,y; int first,many; };
struct Stream { float half; int first,many; bool sea; };
struct Named { const char* name; int node; };
template<class T> struct Row { const T* at; size_t many; const T& operator[](size_t k) const { return at[k]; } const T* begin() const { return at; } const T* end() const { return at+many; } };
template<class T,size_t N> constexpr Row<T> Of_(const T (&a)[N]) { return {a,N}; }
struct Grown { const char* name; Kind kind; double x,y,reach; Row<float[4]> nodes; Row<Line> lines; Row<float[3]> points; Row<short[2]> knots; Row<Area> areas; Row<float[2]> edges; Row<Stream> streams; Row<float[2]> banks; Row<short> race; Row<Named> named; };
#include "IslandCityGrown.inl"
#include "IslandCityBeds.inl"

struct Drawers {
    double x0=0.,y0=0.;
    int nx=0,ny=0;
    std::vector<std::vector<std::pair<int,int>>> in;      // which line, and which piece of it
    void Open(double ax,double bx,double ay,double by) { x0=ax; y0=ay; nx=int((bx-ax)/Cell)+1; ny=int((by-ay)/Cell)+1; in.assign(size_t(nx)*size_t(ny),{}); }
    void Put(double x,double y,int line,int piece) {
        const int i=std::clamp(int((x-x0)/Cell),0,nx-1),j=std::clamp(int((y-y0)/Cell),0,ny-1);
        in[size_t(j)*size_t(nx)+size_t(i)].push_back({line,piece});
    }
    template<class Do> void Round(double x,double y,double reach,Do&& what) const {
        const int i0=std::max(0,int(std::floor((x-reach-x0)/Cell))),i1=std::min(nx-1,int(std::floor((x+reach-x0)/Cell)));
        const int j0=std::max(0,int(std::floor((y-reach-y0)/Cell))),j1=std::min(ny-1,int(std::floor((y+reach-y0)/Cell)));
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) for(const auto& k:in[size_t(j)*size_t(nx)+size_t(i)]) what(k.first,k.second);
    }
};

struct City {
    Plan plan;
    Drawers streets,canals;
    std::vector<int> race;
    double widest=CanalHalf;
    int nx=0,ny=0;
    std::vector<float> high,own;            // the land without its canals, above Ground; and how much of it is ours, 0..1
    std::vector<uint8_t> wet,near,lawn;     // is there a canal close by; is this a place in the city; how much the open ground is kept as a lawn (255: right beside the houses)
    struct Knot { double s; int node; };
    std::vector<std::vector<Knot>> knots;

    static std::vector<double> Running(const std::vector<Waypoint>& line)
    {
        std::vector<double> run(line.size(),0.);
        for(size_t k=1;k<line.size();k++) run[k]=run[k-1]+Gap(line[k-1],line[k]);
        return run;
    }
    static void Box(Street& s)
    {
        s.run=Running(s.line);
        s.x0=s.y0=1.e9; s.x1=s.y1=-1.e9;
        for(const Waypoint& q:s.line) { s.x0=std::min(s.x0,q.x); s.x1=std::max(s.x1,q.x); s.y0=std::min(s.y0,q.y); s.y1=std::max(s.y1,q.y); }
    }
    void Take(const Grown& g)
    {
        plan.name=g.name; plan.kind=g.kind; plan.x=g.x; plan.y=g.y; plan.reach=g.reach;
        plan.x0=plan.y0=1.e9; plan.x1=plan.y1=-1.e9;
        for(const auto& n:g.nodes) plan.nodes.push_back({n[0],n[1],n[2]-Ground,n[3],false,""});
        for(const Named& n:g.named) { plan.nodes[size_t(n.node)].name=n.name; plan.called.push_back({n.name,n.node}); }
        for(const Line& l:g.lines) {
            Street s;
            s.name=l.name; s.steps=l.way==4; s.lane=l.way==5; s.calm=l.way==3 || s.lane;
            s.way=l.way==0?Way::Boulevard:l.way==1?Way::Avenue:s.steps?Way::Walk:Way::Street;
            s.half=l.way==0?11.7:l.way==1?8.:l.way==2?5.6:l.way==3?3.8:s.lane?3.3:2.4;
            s.walk=l.way==0?5.2:l.way==1?4.2:l.way==2?3.4:l.way==3?.8:s.lane?1.15:0.;
            for(int k=0;k<l.many;k++) { const auto& p=g.points[size_t(l.first+k)]; s.line.push_back({p[0],p[1],double(p[2])-Ground}); }
            Box(s);
            plan.x0=std::min(plan.x0,s.x0); plan.x1=std::max(plan.x1,s.x1); plan.y0=std::min(plan.y0,s.y0); plan.y1=std::max(plan.y1,s.y1);
            std::vector<Knot> mine;
            for(int k=0;k<l.knots;k++) { const auto& q=g.knots[size_t(l.knot+k)]; mine.push_back({s.run[size_t(q[0])],q[1]}); }
            knots.push_back(std::move(mine)); plan.streets.push_back(std::move(s));
        }
        for(const Area& a:g.areas) {
            Patch p;
            p.name=a.name; p.kind=a.park==1?Field::Park:a.park==2?Field::Garden:Field::Square; p.x=a.x; p.y=a.y; p.z=a.z-Ground;
            for(int k=0;k<a.many;k++) p.edge.push_back({g.edges[size_t(a.first+k)][0],g.edges[size_t(a.first+k)][1],0.});
            plan.patches.push_back(std::move(p));
        }
        for(const Stream& r:g.streams) if(r.many>1) {
            Canal c;
            c.half=r.half; c.sea=r.sea; widest=std::max(widest,c.half);
            for(int k=0;k<r.many;k++) c.line.push_back({g.banks[size_t(r.first+k)][0],g.banks[size_t(r.first+k)][1],0.});
            c.run=Running(c.line);
            plan.canals.push_back(std::move(c));
        }
        for(short n:g.race) if(n>=0) race.push_back(n);
        plan.x0=Mesh*std::floor((plan.x0-90.)/Mesh); plan.y0=Mesh*std::floor((plan.y0-90.)/Mesh); plan.x1=Mesh*std::ceil((plan.x1+90.)/Mesh); plan.y1=Mesh*std::ceil((plan.y1+90.)/Mesh);
    }
    // The land as it lies here by itself, above Ground. Towards a canal it leans into a valley.
    double Natural(double x,double y,double* raw=nullptr) const      // raw: without that valley
    {
        double h=WildLand(x,y)-Ground; if(raw) *raw=h;
        if(h<.4) return h;
        double away=1.e9;
        for(const Canal& c:plan.canals) if(!c.sea) for(size_t i=0;i+1<c.line.size();i++) {
            const Waypoint &a=c.line[i],&b=c.line[i+1];
            const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.);
            away=std::min(away,std::hypot(a.x+dx*t-x,a.y+dy*t-y)-c.half);
        }
        if(away>260.) return h;
        const double floor=.4+.03*std::max(0.,away-24.);
        return h>floor?floor+(h-floor)*Eased((away-60.)/200.):h;
    }
    // A quay to walk on along both sides of a canal, as far as there is land.
    void Quay()
    {
        const size_t many=plan.canals.size();
        for(size_t k=0;k<many;k++) for(double side:{-1.,1.}) {
            const Canal& c=plan.canals[k];
            if(c.sea) continue;
            std::vector<Waypoint> row;
            const auto lay=[&] {
                if(row.size()>10) {
                    Street s;
                    s.name="Havenkade"; s.way=Way::Walk; s.half=4.4; s.walk=0.; s.line=row;
                    Box(s); plan.streets.push_back(std::move(s)); knots.push_back({});
                }
                row.clear();
            };
            const double off=c.half+5.;
            for(double at=0.;at<=c.run.back();at+=4.) {
                const size_t i=std::clamp<size_t>(size_t(std::upper_bound(c.run.begin(),c.run.end(),at)-c.run.begin()),1,c.line.size()-1);
                const Waypoint &a=c.line[i-1],&b=c.line[i];
                const double t=(at-c.run[i-1])/std::max(1.e-9,c.run[i]-c.run[i-1]);
                const Waypoint &p=c.line[i>1?i-2:0],&q=c.line[std::min(c.line.size()-1,i+1)];
                const double m=std::max(1.e-9,Gap(p,q)),ox=-(q.y-p.y)/m*side,oy=(q.x-p.x)/m*side;
                const Waypoint w{a.x+(b.x-a.x)*t+ox*off,a.y+(b.y-a.y)*t+oy*off,0.};
                if(WildLand(w.x+ox*6.,w.y+oy*6.)>1.7) row.push_back(w); else lay();
            }
            lay();
        }
    }
    bool Aloft(int street,double s,double more=0.) const { for(const Flyover& f:plan.overs) if(f.street==street && s>f.from-more && s<f.to+more) return true; return false; }
    // How far every street is cut off where it arrives at a crossing.
    void Joints()
    {
        for(size_t n=0;n<plan.nodes.size();n++) {
            const size_t first=plan.arms.size();
            for(size_t k=0;k<plan.streets.size();k++) for(const Knot& at:knots[k]) {
                if(at.node!=int(n) || plan.streets[k].way==Way::Walk) continue;
                const Street& s=plan.streets[k];
                for(int dir:{-1,1}) {
                    if(dir<0?at.s<1.:at.s>s.Length()-1.) continue;
                    const Waypoint q=s.At(at.s+dir*18.);
                    plan.arms.push_back({int(k),int(n),at.s,dir,std::atan2(q.y-plan.nodes[n].y,q.x-plan.nodes[n].x),0.});
                }
            }
            const Node& node=plan.nodes[n];
            for(size_t a=first;a<plan.arms.size();a++) {
                Arm& me=plan.arms[a];
                const double mine=plan.streets[size_t(me.street)].half;
                me.trim=node.ring>0.?node.ring+8.6+6.:6.;
                if(node.ring<=0.) for(size_t b=first;b<plan.arms.size();b++) {
                    if(b==a) continue;
                    const double angle=std::abs(Turned(plan.arms[b].yaw-me.yaw)),other=plan.streets[size_t(plan.arms[b].street)].half;
                    if(angle>2.75) continue;
                    me.trim=std::max(me.trim,(other+mine*std::cos(angle))/std::max(.25,std::sin(angle))+5.);
                }
                me.trim=std::min(me.trim,40.);
            }
        }
    }
    void Bridges()
    {
        for(size_t k=0;k<plan.streets.size();k++) for(size_t c=0;c<plan.canals.size();c++) {
            const Street& s=plan.streets[k];
            if(s.way==Way::Walk) continue;
            const auto& w=plan.canals[c].line;
            for(size_t i=0;i+1<s.line.size();i++) for(size_t j=0;j+1<w.size();j++) {
                const Waypoint &p=s.line[i],&q=s.line[i+1],&u=w[j],&v=w[j+1];
                if(std::max(p.x,q.x)<std::min(u.x,v.x) || std::min(p.x,q.x)>std::max(u.x,v.x) || std::max(p.y,q.y)<std::min(u.y,v.y) || std::min(p.y,q.y)>std::max(u.y,v.y)) continue;
                const double ax=q.x-p.x,ay=q.y-p.y,bx=v.x-u.x,by=v.y-u.y,det=ax*by-ay*bx;
                if(std::abs(det)<1.e-9) continue;
                const double t=((u.x-p.x)*by-(u.y-p.y)*bx)/det,r=((u.x-p.x)*ay-(u.y-p.y)*ax)/det;
                if(t<0. || t>=1. || r<0. || r>=1.) continue;
                const double yaw=std::atan2(ay,ax),skew=std::abs(std::sin(std::atan2(by,bx)-yaw));
                const double wide=s.half+std::max(s.walk,1.);
                plan.bridges.push_back({int(k),int(c),s.run[i]+t*Gap(p,q),p.x+ax*t,p.y+ay*t,yaw,wide,(plan.canals[c].half+wide*std::sqrt(std::max(0.,1.-skew*skew)))/std::max(.5,skew)+1.});
            }
        }
    }
    void Sort()
    {
        streets.Open(plan.x0,plan.x1,plan.y0,plan.y1);
        canals.Open(plan.x0,plan.x1,plan.y0,plan.y1);
        for(size_t k=0;k<plan.streets.size();k++) for(size_t i=0;i+1<plan.streets[k].line.size();i++) {
            const Waypoint &a=plan.streets[k].line[i],&b=plan.streets[k].line[i+1];
            streets.Put((a.x+b.x)*.5,(a.y+b.y)*.5,int(k),int(i));
        }
        for(size_t k=0;k<plan.canals.size();k++) for(size_t i=0;i+1<plan.canals[k].line.size();i++) {
            const Waypoint &a=plan.canals[k].line[i],&b=plan.canals[k].line[i+1];
            canals.Put((a.x+b.x)*.5,(a.y+b.y)*.5,int(k),int(i));
        }
    }
    // The land follows its streets: level across a street and its pavements, then a yard, and from there a slope until it meets the land that was
    // there before. So nothing of a city shows from afar but its houses, and between two streets the hill stays a hill.
    void Land()
    {
        struct Mark { double x,y,z,r; };
        std::vector<Mark> marks;
        for(size_t k=0;k<plan.streets.size();k++) if(const Street& s=plan.streets[k];s.way!=Way::Walk) for(size_t i=0;i<s.line.size();i++) if(!Aloft(int(k),s.run[i],-10.)) marks.push_back({s.line[i].x,s.line[i].y,s.line[i].z,s.half+s.walk+1.});
        for(const Node& n:plan.nodes) if(n.ring>0.) for(double a=0.;a<6.2;a+=.4) marks.push_back({n.x+std::cos(a)*(n.ring+4.),n.y+std::sin(a)*(n.ring+4.),n.z,9.5});
        Drawers near_;
        near_.Open(plan.x0,plan.x1,plan.y0,plan.y1);
        for(size_t k=0;k<marks.size();k++) near_.Put(marks[k].x,marks[k].y,int(k),0);
        nx=int((plan.x1-plan.x0)/Mesh)+1; ny=int((plan.y1-plan.y0)/Mesh)+1;
        const size_t all_=size_t(nx)*size_t(ny);
        high.assign(all_,0.f); own.assign(all_,0.f); wet.assign(all_,0); near.assign(all_,0); lawn.assign(all_,0);
        std::vector<float> away(all_,60.f);
        // Every row by itself: the cores share them.
        const auto rows=[&](int first,int step) { for(int j=first;j<ny;j+=step) for(int i=0;i<nx;i++) {
            double raw=0.; const double x=plan.x0+i*Mesh,y=plan.y0+j*Mesh,wild=Natural(x,y,&raw);
            const size_t at=size_t(j)*size_t(nx)+size_t(i);
            double e=Clear(x,y,60.,false),shore=Shore(x,y,40.),field=0.,fields=0.,court=1.e9,floor=0.;
            const double street0=e;
            for(const Patch& p:plan.patches) if(Paved(p.kind) && std::hypot(x-p.x,y-p.y)<130.) {
                double d=1.e9;
                if(wijk::Inside(p.edge,x,y)) d=0.;
                else for(size_t k=0,m=p.edge.size()-1;k<p.edge.size();m=k++) {
                    const double dx=p.edge[k].x-p.edge[m].x,dy=p.edge[k].y-p.edge[m].y,t=std::clamp(((x-p.edge[m].x)*dx+(y-p.edge[m].y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.);
                    d=std::min(d,std::hypot(p.edge[m].x+dx*t-x,p.edge[m].y+dy*t-y));
                }
                if(p.kind==Field::Garden && d<court) { court=d; floor=p.z; }
                e=std::min(e,d);
                // A square lies level, but where a street runs along it, it is the street that says how high.
                const double w=Eased((street0-1.)/11.)/((d*d*.05+1.)*(d*d*.05+1.));
                field+=w*p.z; fields+=w;
            }
            away[at]=float(e);
            double h=wild;
            if(e<59.) {
                double sum=0.,all=0.;
                near_.Round(x,y,80.,[&](int k,int) {
                    const Mark& m=marks[size_t(k)];
                    const double q=std::hypot(m.x-x,m.y-y),d=std::max(0.,q-m.r);
                    if(d>62.) return;
                    const double fade=1.-d/64.,w=fade*fade/((d*d*.05+1.)*(d*d*.05+1.)*(1.+.08*std::min(q,m.r)*std::min(q,m.r)));
                    sum+=w*m.z; all+=w;
                });
                const double mine=fields>0.?1./((std::max(0.,street0)*std::max(0.,street0)*.05+1.)*(std::max(0.,street0)*std::max(0.,street0)*.05+1.)):1.;
                const double street=all+fields>0.?((all>0.?sum/all*mine:0.)+field)/((all>0.?mine:0.)+fields):wild;
                // How far the land may rise above the street here, and fall below it.
                const double yard=e<2.?0.:.12*std::min(11.,e-2.),bank=std::max(0.,e-13.)*.85;
                h=street+std::clamp(wild-street,-yard-bank,yard+bank);
                // Beside a mountain the land takes over again before the town lets go of it.
                h+=(wild-h)*Eased((e-30.)/28.);
            }
            // Further off than the houses the valley of a canal ends: the open country knows nothing of it.
            if(e>32. && std::abs(raw-wild)>.03) h+=(raw-wild)*Eased((std::min(e,Clear(x,y,60.,true)+24.)-32.)/26.);
            // Stairs lie on the slope from the one street to the other, whichever way they wind.
            double flight=1.e9;
            for(const Street& s:plan.streets) {
                if(!s.steps || x<s.x0-12. || x>s.x1+12. || y<s.y0-12. || y>s.y1+12.) continue;
                double off=1.e9,run=0.;
                for(size_t k=0;k+1<s.line.size();k++) {
                    const Waypoint &a=s.line[k],&b=s.line[k+1];
                    const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.),d=std::hypot(a.x+dx*t-x,a.y+dy*t-y);
                    if(d<off) { off=d; run=s.run[k]+t*(s.run[k+1]-s.run[k]); }
                }
                flight=std::min(flight,off);
                if(off<11. && e>=1.5) { h+=(s.At(run).z-h)*Eased((11.-off)/5.); away[at]=std::min(away[at],float(off)); }
            }
            // A court behind the houses is level up to its hedge, whatever the streets and the stairs round it do.
            if(court<9.) h+=(floor-h)*(1.-Eased((court-4.)/5.))*Eased((street0-.5)/2.5);
            high[at]=float(h);
            own[at]=std::abs(h-raw)>.03 || e<16. || shore<30.?1.f:0.f;      // the valley of a canal is ours as well: else the wild hill stood like a wall behind the houses
            near[at]=e<38. || shore<18. || flight<12.;
            lawn[at]=uint8_t(255.*(1.-Eased((std::min(e,flight)-14.)/22.)));
            wet[at]=shore<Mesh*2.-.01;
        } };
        const int hands=std::clamp(int(std::thread::hardware_concurrency()),1,8);
        std::vector<std::thread> crew;
        for(int k=1;k<hands;k++) crew.emplace_back(rows,k,hands);
        rows(0,hands);
        for(std::thread& t:crew) t.join();
        // The banks between the streets are brushed a little.
        std::vector<float> next=high;
        for(int pass=0;pass<4;pass++) {
            for(int j=1;j+1<ny;j++) for(int i=1;i+1<nx;i++) {
                const size_t at=size_t(j)*size_t(nx)+size_t(i),up=size_t(nx);
                next[at]=away[at]<6.f || own[at]<.5f?high[at]:.2f*(high[at]+high[at-1]+high[at+1]+high[at-up]+high[at+up]);
            }
            high.swap(next);
        }
        // One cell more, so that it goes over where both are the same.
        std::vector<float> wide=own;
        for(int j=1;j+1<ny;j++) for(int i=1;i+1<nx;i++) { const size_t at=size_t(j)*size_t(nx)+size_t(i); for(int v=-1;v<=1;v++) for(int u=-1;u<=1;u++) wide[at]=std::max(wide[at],own[size_t(int(at)+v*nx+u)]); }
        own.swap(wide);
        // Outside a gate the country road says how high the ground is: there the town lets go of it. (The old middle of the map has roads of its own.)
        for(const Approach& g:Approaches) if((g.x<-1435. || g.x>1615.) && g.x>plan.x0 && g.x<plan.x1 && g.y>plan.y0 && g.y<plan.y1)
            for(int j=std::max(0,int((g.y-80.-plan.y0)/Mesh));j<=std::min(ny-1,int((g.y+80.-plan.y0)/Mesh));j++) for(int i=std::max(0,int((g.x-80.-plan.x0)/Mesh));i<=std::min(nx-1,int((g.x+80.-plan.x0)/Mesh));i++) {
                const double dx=plan.x0+i*Mesh-g.x,dy=plan.y0+j*Mesh-g.y,u=dx*std::cos(g.yaw)+dy*std::sin(g.yaw),v=std::abs(dy*std::cos(g.yaw)-dx*std::sin(g.yaw));
                if(u>8.) own[size_t(j)*size_t(nx)+size_t(i)]*=float(1.-Eased((u-8.)/16.)*(1.-Eased((v-g.half-3.)/12.)));
            }
        Beds();
        for(int i=0;i<nx;i++) for(int j:{0,1,ny-2,ny-1}) own[size_t(j)*size_t(nx)+size_t(i)]=0.f;
        for(int j=0;j<ny;j++) for(int i:{0,1,nx-2,nx-1}) own[size_t(j)*size_t(nx)+size_t(i)]=0.f;
    }
    // And the first forty metres of that road get a bed at exactly its own height, so that nobody bumps or floats where the town ends.
    void Beds()
    {
        struct Bed { double off=1e9,z=0.,run=0.,half=0.; }; std::map<size_t,Bed> bed; double run=0.;
        for(size_t k=0;k<std::size(GateBeds);k++) {
            const float *b=GateBeds[k],*a=k && GateBeds[k-1][0]==b[0]?GateBeds[k-1]:b; run=a==b?0.:run+std::hypot(b[1]-a[1],b[2]-a[2]);
            const double broad=b[4]+9.; if(b[1]<plan.x0 || b[1]>plan.x1 || b[2]<plan.y0 || b[2]>plan.y1) continue;
            for(int j=std::max(0,int((b[2]-broad-plan.y0)/Mesh));j<=std::min(ny-1,int((b[2]+broad-plan.y0)/Mesh)+1);j++) for(int i=std::max(0,int((b[1]-broad-plan.x0)/Mesh));i<=std::min(nx-1,int((b[1]+broad-plan.x0)/Mesh)+1);i++)
                if(const double d=std::hypot(plan.x0+i*Mesh-b[1],plan.y0+j*Mesh-b[2]);d<broad) { Bed& c=bed[size_t(j)*size_t(nx)+size_t(i)]; if(d<c.off) c={d,b[3],run,b[4]}; }
        }
        for(const auto& [k,c]:bed) {
            const double part=(1.-Eased((c.off-c.half-2.)/7.))*Eased((c.run-1.)/7.)*(1.-Eased((c.run-32.)/12.)),mine=own[k]+(1.-own[k])*part;
            if(part<=0. || mine<=0.) continue;
            high[k]=float(((1.-part)*own[k]*high[k]+part*c.z)/mine); own[k]=float(mine);
        }
    }
    template<class Do> void Pieces(double x,double y,double within,bool feet,bool air,Do&& what) const
    {
        streets.Round(x,y,within,[&](int k,int i) {
            const Street& s=plan.streets[size_t(k)];
            if(!feet && s.way==Way::Walk) return;
            if(!air && Aloft(k,s.run[size_t(i)])) return;
            const Waypoint &a=s.line[size_t(i)],&b=s.line[size_t(i)+1];
            const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.);
            what(k,s.run[size_t(i)]+t*(s.run[size_t(i)+1]-s.run[size_t(i)]),std::hypot(a.x+dx*t-x,a.y+dy*t-y),dx*(y-a.y)-dy*(x-a.x)>0.);
        });
    }
    Near Nearest(double x,double y,double within,bool feet,bool air=true) const
    {
        Near best;
        best.away=within;
        Pieces(x,y,within+2.,feet,air,[&](int k,double s,double d,bool right) { if(d<best.away) best={k,s,right?d:-d,d}; });
        return best;
    }
    double Clear(double x,double y,double within,bool feet,bool air=true) const
    {
        double best=within;
        Pieces(x,y,within+19.,feet,air,[&](int k,double,double d,bool) { best=std::min(best,d-plan.streets[size_t(k)].half-plan.streets[size_t(k)].walk); });
        for(const Node& n:plan.nodes) if(n.ring>0.) best=std::min(best,std::hypot(x-n.x,y-n.y)-n.ring-8.6-3.4);
        return best;
    }
    // Every street lies on the land that was made for it, also where that was brushed a little.
    void Settle() { for(size_t k=0;k<plan.streets.size();k++) { Street& s=plan.streets[k]; for(size_t i=0;i<s.line.size();i++) if(!Aloft(int(k),s.run[i])) s.line[i].z=Level(s.line[i].x,s.line[i].y); } }
    // Metres to the wall of the nearest canal, below zero in its water.
    double Shore(double x,double y,double within) const
    {
        double best=within;
        canals.Round(x,y,within+widest+2.,[&](int k,int i) {
            const Waypoint &a=plan.canals[size_t(k)].line[size_t(i)],&b=plan.canals[size_t(k)].line[size_t(i)+1];
            const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.);
            best=std::min(best,std::hypot(a.x+dx*t-x,a.y+dy*t-y)-plan.canals[size_t(k)].half);
        });
        return best;
    }
    // A smooth sheet over the net: the land without its canals, and how much of it is ours.
    bool Sheet(double x,double y,double& h,double& mine) const
    {
        const double u=(x-plan.x0)/Mesh,v=(y-plan.y0)/Mesh;
        if(!(u>=1.5) || !(v>=1.5) || u>nx-2.5 || v>ny-2.5) return false;
        const int i=int(std::floor(u+.5)),j=int(std::floor(v+.5));
        const double fx=u-i,fy=v-j;       // -.5 .. .5
        const double wx[3]={.5*(.5-fx)*(.5-fx),.75-fx*fx,.5*(.5+fx)*(.5+fx)},wy[3]={.5*(.5-fy)*(.5-fy),.75-fy*fy,.5*(.5+fy)*(.5+fy)};
        h=mine=0.;
        for(int b=0;b<3;b++) {
            const size_t row=size_t(j+b-1)*size_t(nx)+size_t(i-1);
            h+=wy[b]*(wx[0]*double(high[row])+wx[1]*double(high[row+1])+wx[2]*double(high[row+2]));
            mine+=wy[b]*(wx[0]*double(own[row])+wx[1]*double(own[row+1])+wx[2]*double(own[row+2]));
        }
        return mine>0.;
    }
    int At(double x,double y) const
    {
        const int i=int((x-plan.x0)/Mesh+.5),j=int((y-plan.y0)/Mesh+.5);
        return x>plan.x0 && y>plan.y0 && i<nx && j<ny?j*nx+i:-1;
    }
    bool Wet(double x,double y) const { const int k=At(x,y); return k>=0 && wet[size_t(k)]; }
    bool Here(double x,double y) const { const int k=At(x,y); return k>=0 && near[size_t(k)]; }
    double Level(double x,double y) const { return Earth(x,y,WildLand(x,y),false)-Ground; }
    double Earth(double x,double y,double land,bool water) const      // above the sea; water: with the canals dug
    {
        double h,mine;
        if(!Sheet(x,y,h,mine)) return land;
        h=mine>.999?h+Ground:(h+Ground)*mine+land*(1.-mine);
        if(!water || !Wet(x,y)) return h;
        const double d=Shore(x,y,0.);
        return d>=0. || h<=CanalFloor?h:h+(CanalFloor-h)*std::min(1.,-d/.45);
    }
    // Lamps at every side street kept half the boulevard standing still. They burn now where the avenues come in, as far apart as a car
    // drives in half a turn of the lamps: then whoever starts with the green has it all the way, in both directions.
    static constexpr double Stride=174.;
    std::vector<double> beat;           // seconds that the lamps of a node run late
    void Waves()
    {
        beat.assign(plan.nodes.size(),0.);
        for(size_t k=0;k<plan.streets.size();k++) if(plan.streets[k].way==Way::Boulevard) {
            struct Stop { double at=0.; int node=-1; bool big=false; double cost=0.; int before=-1; }; std::vector<Stop> all;
            for(const Arm& a:plan.arms) if(a.street==int(k) && plan.nodes[size_t(a.node)].lamps) {
                bool known=false; for(const Stop& q:all) known|=q.node==a.node;
                if(known) continue;
                Stop q; q.at=a.s; q.node=a.node; for(const Arm& b:plan.arms) q.big|=b.node==a.node && plan.streets[size_t(b.street)].way==Way::Avenue;
                all.push_back(q);
            }
            std::sort(all.begin(),all.end(),[](const Stop& a,const Stop& b) { return a.at<b.at; });
            // The cheapest row of lamps: every step a whole number of strides, as nearly as can be, and few avenues without lamps.
            const auto missed=[&](size_t from,size_t to) { double sum=0.; for(size_t m=from;m<to;m++) sum+=all[m].big?1.:0.; return sum; };
            const auto strides=[&](size_t a,size_t b) { return std::max(1,int(std::lround((all[b].at-all[a].at)/Stride))); };
            double least=1e9; int last=-1;
            for(size_t i=0;i<all.size();i++) {
                all[i].cost=missed(0,i)+(all[i].big?0.:.3);
                for(size_t j=0;j<i;j++) {
                    const double gap=all[i].at-all[j].at,off=(gap-Stride*strides(j,i))/40.; if(gap<120.) continue;
                    if(const double cost=all[j].cost+off*off+missed(j+1,i)+(all[i].big?0.:.3);cost<all[i].cost) { all[i].cost=cost; all[i].before=int(j); }
                }
                if(const double cost=all[i].cost+missed(i+1,all.size());cost<least) { least=cost; last=int(i); }
            }
            for(const Stop& q:all) plan.nodes[size_t(q.node)].lamps=false;
            int turn=0; for(int i=last;i>=0;) {
                const Stop& q=all[size_t(i)]; plan.nodes[size_t(q.node)].lamps=true; beat[size_t(q.node)]=turn%2?12.:0.;
                if(q.before>=0) turn+=strides(size_t(q.before),size_t(i));
                i=q.before;
            }
        }
    }
    void Finish(const Grown& g)
    {
        Take(g); Quay(); Bridges(); Joints();
        for(const Arm& a:plan.arms) if(plan.streets[size_t(a.street)].way==Way::Boulevard) {
            int others=0;
            for(const Arm& b:plan.arms) others+=b.node==a.node && plan.streets[size_t(b.street)].way!=Way::Boulevard;
            plan.nodes[size_t(a.node)].lamps=others>0 && plan.nodes[size_t(a.node)].ring<=0.;
        }
        Waves();
        // Who has green at the same time: the boulevard, or else the two arms that lie most in one line.
        for(size_t n=0;n<plan.nodes.size();n++) {
            std::vector<Arm*> in; for(Arm& a:plan.arms) if(a.node==int(n)) in.push_back(&a);
            bool wide=false; for(Arm* a:in) if(plan.streets[size_t(a->street)].way==Way::Boulevard) a->through=wide=true;
            if(wide || in.size()<2) continue;
            Arm *p=nullptr,*q=nullptr; double best=9.;
            for(size_t i=0;i<in.size();i++) for(size_t k=0;k<i;k++) if(const double off=std::abs(std::remainder(in[i]->yaw-in[k]->yaw-Pi,2.*Pi));off<best) { best=off; p=in[i]; q=in[k]; }
            if(p) p->through=q->through=true;
        }
        Sort(); Land(); Settle();
    }
};
// All towns are made at the first question, each on a core of its own.
const std::vector<City>& All()
{
    static const std::vector<City> all=[] {
        std::vector<City> out(std::size(Towns_));
        std::vector<std::thread> crew;
        for(size_t k=0;k<out.size();k++) crew.emplace_back([&out,k] { out[k].plan.town=int(k); out[k].Finish(Towns_[k]); });
        for(std::thread& t:crew) t.join();
        return out;
    }();
    return all;
}
const City& Of(const Plan& plan) { return All()[size_t(plan.town)]; }
// The town whose ground this is, or none.
const City* Ours(double x,double y)
{
    for(const City& c:All()) if(x>c.plan.x0 && x<c.plan.x1 && y>c.plan.y0 && y<c.plan.y1 && c.Here(x,y)) return &c;
    return nullptr;
}
}

int Towns() { return int(std::size(Towns_)); }
const Plan& Of(int town) { return All()[size_t(std::clamp(town,0,Towns()-1))].plan; }
int TownAt(double x,double y)
{
    if(const City* c=Ours(x,y)) return c->plan.town;
    int best=0; double least=1.e18;
    for(const City& c:All()) { const Plan& p=c.plan; const double dx=std::max({0.,p.x0-x,x-p.x1}),dy=std::max({0.,p.y0-y,y-p.y1}),d=std::hypot(dx,dy)*1000.+std::hypot(x-p.x,y-p.y); if(d<least) { least=d; best=p.town; } }
    return best;
}

Waypoint Street::At(double s) const
{
    if(line.empty()) return {};
    const auto next=std::upper_bound(run.begin(),run.end(),s);
    const size_t k=std::clamp<size_t>(size_t(next-run.begin()),1,line.size()-1);
    const double t=std::clamp((s-run[k-1])/std::max(1.e-9,run[k]-run[k-1]),0.,1.);
    const Waypoint &a=line[k-1],&b=line[k];
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}
double Street::Yaw(double s) const
{
    const Waypoint a=At(std::max(0.,s-1.5)),b=At(std::min(Length(),s+1.5));
    return std::atan2(b.y-a.y,b.x-a.x);
}

bool Planned(double x,double y) { return Ours(x,y)!=nullptr; }
double Lawn(double x,double y)
{
    for(const City& c:All()) {
        const double u=(x-c.plan.x0)/Mesh,v=(y-c.plan.y0)/Mesh; if(!(u>=1.) || !(v>=1.) || u>c.nx-2. || v>c.ny-2.) continue;
        const int i=int(u),j=int(v); const double a=u-i,b=v-j; const auto at=[&](int m,int n) { return double(c.lawn[size_t(j+n)*size_t(c.nx)+size_t(i+m)]); };
        if(const double l=(at(0,0)*(1.-a)+at(1,0)*a)*(1.-b)+(at(0,1)*(1.-a)+at(1,1)*a)*b;l>0.) return l/255.;
    }
    return 0.;
}
double Built(double x,double y)
{
    double most=0.;
    for(const City& c:All()) {
        const Plan& p=c.plan;
        if(x<p.x0-60. || x>p.x1+60. || y<p.y0-60. || y>p.y1+60.) continue;
        most=std::max(most,c.Here(x,y)?1.:1.-Eased((c.Clear(x,y,170.,false)-38.)/130.));
    }
    return most;
}
const std::vector<int>& RaceNodes(int town) { return All()[size_t(std::clamp(town,0,Towns()-1))].race; }

Near Nearest(const Plan& plan,double x,double y,double within,bool feet,bool air) { return Of(plan).Nearest(x,y,within,feet,air); }
double Clear(const Plan& plan,double x,double y,double within,bool feet,bool air) { return Of(plan).Clear(x,y,within,feet,air); }
double Canalside(const Plan& plan,double x,double y,double within)
{
    return Of(plan).Shore(x,y,within);
}
double Level(double x,double y)
{
    double land=WildLand(x,y);
    for(const City& c:All()) if(x>c.plan.x0 && x<c.plan.x1 && y>c.plan.y0 && y<c.plan.y1) land=c.Earth(x,y,land,false);
    return land-Ground;
}
bool Deck(double x,double y,double& lift)
{
    const City* here=Ours(x,y);
    if(!here || !here->Wet(x,y)) return false;
    const City& city=*here;
    const Plan& plan=city.plan;
    for(const Bridge& b:plan.bridges) {
        const double dx=x-b.x,dy=y-b.y;
        if(dx*dx+dy*dy>(b.reach+18.)*(b.reach+18.)) continue;
        // Along the bridge itself: near its ends the quay may be the nearer street.
        const Street& over=plan.streets[size_t(b.street)];
        const double along=dx*std::cos(b.yaw)+dy*std::sin(b.yaw);
        if(std::abs(along)>b.reach+6.) continue;
        const Waypoint q=over.At(b.s+along); const double yaw=over.Yaw(b.s+along);
        if(std::abs((y-q.y)*std::cos(yaw)-(x-q.x)*std::sin(yaw))<=b.half+.05) { lift=city.Level(x,y); return true; }
    }
    return false;
}
bool Over(double x,double y,double& lift)
{
    const City* here=Ours(x,y);
    if(!here) return false;
    const Plan& plan=here->plan;
    for(const Flyover& f:plan.overs) {
        const double dx=x-f.x,dy=y-f.y,far=f.to-f.from;
        if(dx*dx+dy*dy>far*far*.5) continue;
        const Street& s=plan.streets[size_t(f.street)];
        const double yaw0=s.Yaw(f.s),along=dx*std::cos(yaw0)+dy*std::sin(yaw0);
        if(std::abs(along)>(f.to-f.from)*.5) continue;
        const Waypoint q=s.At(f.s+along); const double yaw=s.Yaw(f.s+along);
        if(std::abs((y-q.y)*std::cos(yaw)-(x-q.x)*std::sin(yaw))<=s.half+s.walk) { lift=f.z; return true; }
    }
    return false;
}
static Waypoint On(const Canal& c,double s)
{
    const size_t k=std::clamp<size_t>(size_t(std::upper_bound(c.run.begin(),c.run.end(),s)-c.run.begin()),1,c.line.size()-1);
    const double t=std::clamp((s-c.run[k-1])/std::max(1.e-9,c.run[k]-c.run[k-1]),0.,1.);
    const Waypoint &a=c.line[k-1],&b=c.line[k];
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,0.};
}
double Circuit(const Canal& c,double off) { return c.closed?c.run.back():2.*c.run.back()+2.*Pi*off; }
Waypoint Round(const Canal& c,double off,double s,Waypoint* out)
{
    const double L=c.run.back(),cap=Pi*off,whole=Circuit(c,off);
    s=std::fmod(std::fmod(s,whole)+whole,whole);
    const auto yaw=[&](double at) {
        const Waypoint a=On(c,c.closed?std::fmod(at-1.5+L,L):std::max(0.,at-1.5)),b=On(c,c.closed?std::fmod(at+1.5,L):std::min(L,at+1.5));
        return std::atan2(b.y-a.y,b.x-a.x);
    };
    double at=s,turn;
    if(c.closed || s<L) turn=yaw(at)+Pi*.5;
    else if(s<L+cap) { at=L; turn=yaw(L)+Pi*.5-(s-L)/off; }
    else if(s<2.*L+cap) { at=2.*L+cap-s; turn=yaw(at)-Pi*.5; }
    else { at=0.; turn=yaw(0.)-Pi*.5-(s-2.*L-cap)/off; }
    const Waypoint q=On(c,at),o{std::cos(turn),std::sin(turn),0.};
    if(out) *out=o;
    return {q.x+o.x*off,q.y+o.y*off,0.};
}
double Beat(double x,double y)
{
    const City* here=Ours(x,y);
    if(here) for(size_t n=0;n<here->plan.nodes.size();n++) if(const Node& q=here->plan.nodes[n];q.lamps && std::abs(q.x-x)<3. && std::abs(q.y-y)<3.) return here->beat[n];
    return -1.;
}
bool Lamps(double x,double y) { return Beat(x,y)>=0.; }
bool Through(double x,double y,double yaw)
{
    const City* here=Ours(x,y);
    int at=-1; double near=12.;
    if(here) for(size_t n=0;n<here->plan.nodes.size();n++) if(const double d=std::hypot(here->plan.nodes[n].x-x,here->plan.nodes[n].y-y);d<near) { near=d; at=int(n); }
    if(at<0) return std::abs(std::cos(yaw))>.7;
    double best=9.; bool out=false;
    for(const Arm& a:here->plan.arms) if(a.node==at) if(const double off=std::abs(std::remainder(a.yaw+Pi-yaw,2.*Pi));off<best) { best=off; out=a.through; }
    return out;
}
bool Inside(const std::vector<Waypoint>& edge,double x,double y)
{
    bool in=false;
    for(size_t i=0,j=edge.size()-1;i<edge.size();j=i++)
        if((edge[i].y>y)!=(edge[j].y>y) && x<(edge[j].x-edge[i].x)*(y-edge[i].y)/(edge[j].y-edge[i].y)+edge[i].x) in=!in;
    return in;
}
}

double CityGround(double x,double y,double land)
{
    for(const wijk::City& c:wijk::All()) if(x>c.plan.x0 && x<c.plan.x1 && y>c.plan.y0 && y<c.plan.y1) land=c.Earth(x,y,land,true);
    return land;
}
double CityLift(double x,double y) { return CityGround(x,y,WildLand(x,y))-Ground; }
bool InCityZone(double x,double y) { return wijk::Planned(x,y); }
}
#undef hypot
