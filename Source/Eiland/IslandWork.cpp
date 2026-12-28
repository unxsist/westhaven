// The work machines and their jobs: see IslandWork.h. No engine types.
#include "IslandInner.h"
#include "IslandView.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace island
{
namespace work
{
using body::Vec; using body::Quat;
constexpr double Pi=3.14159265358979;
constexpr double Corner[Work::Sites][2]={{at::zandbak.X(-656.),at::zandbak.Y(16.)},{at::VX(572.),at::VY(104.)}};          // multiples of four: the squares of the land
constexpr double StandX=12.5,StandY=14.,DigX=15.,DigY=20.4;                 // where the excavator does best to stand
constexpr double CraneX=-3.5,CraneY=14.;                                    // and the crane, with its nose to the north
constexpr double TowerX=-8.2,TowerY=5.6;                                    // beside the boom, so that he sees it grow
constexpr double Truckload=3.*rig::Bucket-.3;
constexpr double Steep=.31,SteepPit=.6;                                     // how much higher the next half metre may lie
struct Good { Vec half; double mass,x,y,yaw; };
constexpr Good Stuff[Work::Things]={
    {{1.5,1.22,1.25},2.2,-5.5,25.,0.}, {{1.5,1.22,1.25},2.2,-9.6,21.,0.}, {{.9,.9,.9},.9,-.9,23.,0.}, {{.9,.9,.9},.9,-.9,25.4,0.},
    {{1.8,1.02,.74},1.8,-10.,15.2,Pi*.5}, {{.93,.93,.95},.7,-9.6,9.6,0.}};
constexpr double Thick=.605,Broad=.57;                                      // a round bale: its radius, and half its length
constexpr Quat OnSide={-.7071067811865476,0.,0.,.7071067811865476};         // a lathe stands; a bale lies on its side
inline double Turned(double from,double to) { double d=to-from; while(d>Pi) d-=2.*Pi; while(d<-Pi) d+=2.*Pi; return d; }
inline double Soft(double u) { u=std::clamp(u,0.,1.); return u*u*u*(u*(u*6.-15.)+10.); }
inline Vec Out(const Pose& p,double ahead,double right,double up=0.)
{
    const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    return {p.x+c*ahead-s*right,p.y+s*ahead+c*right,p.z+up};
}
// The same point against the machine: how far, and in which direction.
inline void Seen(const Pose& p,double ring,double x,double y,double& r,double& yaw)
{
    const Vec o=Out(p,ring,0.);
    r=std::hypot(x-o.x,y-o.y); yaw=Turned(p.yaw,std::atan2(y-o.y,x-o.x));
}
enum Act : uint8_t { Plain=0, Scooping, Pouring, Legs, Hooking, Letting, Still, Gripping, Opening, Shaking, Closing, Placing, TailUp, TailRun, TailDown, Track=128 };
}
using namespace work;

Work::Machine Work::Of(const Model& m)
{
    if(!std::strcmp(m.id,"Graafmachine")) return Digger;
    if(!std::strcmp(m.id,"Vuilniswagen")) return Garbage;
    if(!std::strcmp(m.id,"Hijskraan")) return Crane;
    if(!std::strcmp(m.id,"Tractor")) return Farm;
    return None;
}
body::Vec Work::Half(Thing kind) { return Stuff[kind].half; }
double Work::Chance() { seed=1664525u*seed+1013904223u; return (seed>>8)*(1./16777216.); }
void Work::Say(Event::Type type,double x,double y,double z,double power) { if(events.size()<64) events.push_back({type,x,y,z,power}); }

// ---- Sand

bool Work::Pit::Hole(double wx,double wy,double edge) const { return std::abs(wx-x-PitX)<PitL+edge && std::abs(wy-y-PitY)<PitW+edge; }
double Work::Pit::At(double wx,double wy) const
{
    const double u=(wx-x)/Cell,v=(wy-y)/Cell;
    if(u<=0. || v<=0. || u>=Side-1 || v>=Side-1) return 0.;
    const int i=int(u),j=int(v); const double a=u-i,b=v-j;
    const float* q=&h[size_t(j*Side+i)];
    return (q[0]*(1.-a)+q[1]*a)*(1.-b)+(q[Side]*(1.-a)+q[Side+1]*a)*b;
}
double Work::Pit::Volume() const { double s=0.; for(float v:h) s+=v; return s*Cell*Cell; }
void Work::Pit::Wake(double wx,double wy,double wide)
{
    (void)wx;
    const int a=std::clamp(int((wy-wide-y)/Cell)-2,1,Side-2),b=std::clamp(int((wy+wide-y)/Cell)+3,1,Side-2);
    if(!moving) { lo=a; hi=b; } else { lo=std::min(lo,a); hi=std::max(hi,b); }
    moving=true; ++stamp;
}
double Work::Pit::Take(double wx,double wy,double much,double wide)
{
    double got=0.;
    const int i0=std::clamp(int((wx-wide-x)/Cell),1,Side-2),i1=std::clamp(int((wx+wide-x)/Cell)+1,1,Side-2);
    const int j0=std::clamp(int((wy-wide-y)/Cell),1,Side-2),j1=std::clamp(int((wy+wide-y)/Cell)+1,1,Side-2);
    for(int pass=0;pass<6 && got<much-1.e-9;pass++) {
        double room=0.;
        const auto each=[&](auto&& use) {
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                const double px=x+i*Cell,py=y+j*Cell,d=std::hypot(px-wx,py-wy)/wide;
                if(d>=1.) continue;
                float& q=h[size_t(j*Side+i)];
                const double bottom=Hole(px,py)?-PitDeep:0.,left=q-bottom;
                if(left<=1.e-6) continue;
                const double w=(1.-d*d)*(1.-d*d);
                use(q,w,left);
            }
        };
        each([&](float&,double w,double) { room+=w; });
        if(room<=0.) break;
        const double deep=(much-got)/(room*Cell*Cell);
        each([&](float& q,double w,double left) {
            const float was=q; q=float(q-std::min(left,deep*w)); got+=double(was-q)*Cell*Cell;
        });
    }
    if(got>0.) Wake(wx,wy,wide);
    return got;
}
void Work::Pit::Give(double wx,double wy,double much,double wide)
{
    if(much<=0.) return;
    wx=std::clamp(wx,x+wide+Cell,x+Field-wide-Cell); wy=std::clamp(wy,y+wide+Cell,y+Field-wide-Cell);
    double sum=0.;
    const int i0=std::max(1,int((wx-wide-x)/Cell)),i1=std::min(Side-2,int((wx+wide-x)/Cell)+1),j0=std::max(1,int((wy-wide-y)/Cell)),j1=std::min(Side-2,int((wy+wide-y)/Cell)+1);
    for(int k=0;k<2;k++) for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
        const double d=std::hypot(x+i*Cell-wx,y+j*Cell-wy)/wide;
        if(d>=1.) continue;
        const double w=(1.-d*d)*(1.-d*d);
        if(!k) sum+=w; else h[size_t(j*Side+i)]+=float(much*w/(sum*Cell*Cell));
    }
    Wake(wx,wy,wide);
}
// What lies too steep slides down, from each point to its neighbours. Nothing is lost on the way.
void Work::Pit::Slip()
{
    if(!moving) return;
    bool any=false;
    int first=Side,last=0;
    const int a=lo,b=hi;
    for(int j=a;j<=b;j++) for(int i=1;i<Side-1;i++) {
        float& q=h[size_t(j*Side+i)];
        const double px=x+i*Cell,py=y+j*Cell;
        const bool deep=Hole(px,py);
        for(int way=0;way<2;way++) {
            if(way?j+1>=Side-1:i+1>=Side-1) continue;
            float& o=h[size_t(way?(j+1)*Side+i:j*Side+i+1)];
            const double d=double(q)-o;
            const bool other=way?Hole(px,py+Cell):Hole(px+Cell,py);
            const double most=deep || other?SteepPit:Steep;
            if(std::abs(d)<=most) continue;
            const bool lower=d>0.;                            // from here to there
            const double bottom=(lower?deep:other)?-PitDeep:0.,left=std::max(0.,(lower?double(q):double(o))-bottom);
            const double flow=std::min(left,(std::abs(d)-most)*.3);
            if(flow<=1.e-4) continue;
            const float f=float(flow);
            if(lower) { q-=f; o+=f; } else { q+=f; o-=f; }
            any=true; first=std::min(first,j); last=std::max(last,j);
        }
    }
    if(!any) { moving=false; ++stamp; return; }
    lo=std::max(1,std::min(lo,first-1)); hi=std::min(Side-2,std::max(hi,last+2)); ++stamp;
}
// The ground that carries: never so steep on the way out of a hole that a ride cannot climb it.
double Work::Raised(double x,double y) const
{
    for(const Site& s:sites) {
        if(!s.pit.In(x,y)) continue;
        double h=s.pit.At(x,y);
        if(h<0.) {
            const double in=std::min(PitL+Cell-std::abs(x-s.pit.x-PitX),PitW+Cell-std::abs(y-s.pit.y-PitY));
            h=std::max(h,-.42*std::max(0.,in));
        }
        return h;
    }
    return 0.;
}
void Work::Fresh(Site& s)
{
    Pit& p=s.pit;
    p.h.assign(size_t(Side*Side),0.f);
    for(int j=1;j<Side-1;j++) for(int i=1;i<Side-1;i++) {
        const double px=i*Cell,py=j*Cell,d=std::hypot(px-HeapX,(py-HeapY)*1.04);
        double v=3.45*std::max(0.,1.-d/6.9);
        v=std::min(v,3.0+.2*std::sin(px*1.3)*std::cos(py*1.1));
        if(p.Hole(p.x+px,p.y+py)) v=-.36;
        p.h[size_t(j*Side+i)]=float(v);
    }
    s.store=0.; s.pool=0.; s.swim=false; s.lorry.sand=0.;
    p.Wake(p.x+HeapX,p.y+HeapY,8.);
}
double Work::Total(int site) const
{
    const Site& s=sites[size_t(site)];
    return s.pit.Volume()+s.store+s.lorry.sand+(site==task.site || Sites==1?arm.sand:0.);
}

// ---- The round of the lorry

static std::vector<Waypoint> Bent(const std::vector<std::array<double,3>>& at)
{
    // Corners, each with how far before it the bend begins. One without a bend is where the lorry waits.
    std::vector<Waypoint> out;
    const size_t n=at.size();
    for(size_t i=0;i<n;i++) {
        const auto &a=at[(i+n-1)%n],&b=at[i],&c=at[(i+1)%n];
        if(b[2]<=0.) { out.push_back({b[0],b[1],0.}); continue; }
        const double la=std::hypot(b[0]-a[0],b[1]-a[1]),lc=std::hypot(c[0]-b[0],c[1]-b[1]),k=std::min({b[2],la*(a[2]>0.?.5:1.),lc*(c[2]>0.?.5:1.)});
        const double px=b[0]-(b[0]-a[0])/la*k,py=b[1]-(b[1]-a[1])/la*k,qx=b[0]+(c[0]-b[0])/lc*k,qy=b[1]+(c[1]-b[1])/lc*k;
        for(int e=0;e<=10;e++) { const double u=e/10.,v=1.-u; out.push_back({v*v*px+2.*u*v*b[0]+u*u*qx,v*v*py+2.*u*v*b[1]+u*u*qy,0.}); }
    }
    return out;
}
const std::vector<Waypoint>& Work::Round(bool flat)
{
    // Both go along the street to the shed and come back behind the hole: the tipper between the crane and the
    // excavator, the flat one behind the crane, where he looks at it and where it is not behind the excavator.
    static const std::vector<Waypoint> tipper=Bent({{13.,7.,0.},{20.,7.,8.},{27.,-3.,8.},{33.,-3.,8.},{42.,7.,9.},{42.,24.,9.},{33.,33.6,9.},{14.,33.6,9.},{7.4,25.,8.},{7.4,7.,6.}});
    static const std::vector<Waypoint> other=Bent({{2.2,21.5,0.},{2.2,-3.,7.},{33.,-3.,8.},{42.,7.,9.},{42.,24.,9.},{33.,33.6,9.},{11.,33.6,9.},{2.2,32.,7.}});
    return flat?other:tipper;
}
static const std::vector<double>& RoundFar(bool flat)
{
    const auto measure=[](const std::vector<Waypoint>& l) {
        std::vector<double> f{0.};
        for(size_t i=0;i<l.size();i++) { const Waypoint &a=l[i],&b=l[(i+1)%l.size()]; f.push_back(f.back()+std::hypot(b.x-a.x,b.y-a.y)); }
        return f;
    };
    static const std::vector<double> tipper=measure(Work::Round(false)),other=measure(Work::Round(true));
    return flat?other:tipper;
}
double Work::RoundLength(bool flat) { return RoundFar(flat).back(); }
Waypoint Work::RoundAt(double s,bool flat,double* yaw)
{
    const auto& l=Round(flat); const auto& f=RoundFar(flat);
    s=std::fmod(s,f.back()); if(s<0.) s+=f.back();
    size_t i=size_t(std::upper_bound(f.begin(),f.end(),s)-f.begin());
    i=std::clamp<size_t>(i,1,l.size())-1;
    const Waypoint &a=l[i],&b=l[(i+1)%l.size()];
    const double u=(s-f[i])/std::max(1.e-9,f[i+1]-f[i]);
    if(yaw) *yaw=std::atan2(b.y-a.y,b.x-a.x);
    return {a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u,0.};
}
static Pose OnRound(double s,bool flat,double cx,double cy)
{
    // Both axles on the line, as a lorry that steers.
    const Waypoint a=Work::RoundAt(s+1.87,flat),b=Work::RoundAt(s-1.87,flat);
    Pose p; p.x=cx+(a.x+b.x)*.5; p.y=cy+(a.y+b.y)*.5; p.z=Ground; p.yaw=std::atan2(a.y-b.y,a.x-b.x);
    return p;
}
static double ShedStop(bool flat)
{
    const auto find=[](bool which) { double best=1.e9,at=0.; for(double u=0.;u<Work::RoundLength(which);u+=.25) { const Waypoint w=Work::RoundAt(u,which); const double d=std::hypot(w.x-Work::ShedX,w.y-Work::ShedY); if(d<best) { best=d; at=u; } } return at; };
    static const double tipper=find(false),other=find(true);
    return flat?other:tipper;
}

// ---- The bins

const std::vector<Work::Bin>& Work::Street()
{
    // Two rounds near each of the two yards: along the road past his house to the harbour, and along the ring of the airfield.
    static const std::vector<Bin> all=[] {
        struct Stands { const char* way; double along,side; int round; };
        constexpr Stands Where[]={
            {"havenwest",48.,-1.,0},{"havenwest",74.,1.,0},{"havenwest",146.,1.,0},{"tuinlaan",46.,-1.,0},{"kust",44.,1.,0},
            {"havenwest",60.,1.,1},{"havenwest",92.,-1.,1},{"havenwest",164.,1.,1},{"tuinlaan",70.,1.,1},{"kust",66.,-1.,1},
            {"vliegring",430.,1.,2},{"vliegring",480.,-1.,2},{"vliegring",620.,1.,2},{"vliegring",664.,1.,2},{"vliegring",700.,-1.,2},
            {"vliegring",404.,-1.,3},{"vliegring",455.,1.,3},{"vliegring",600.,-1.,3},{"vliegring",642.,-1.,3},{"vliegring",684.,1.,3}};
        std::vector<Bin> out;
        for(const Stands& w:Where) {
            const CountryRoad& way=RoadOf(w.way); double yaw=0.; const Waypoint p=RoadAt(way,w.along,&yaw); const double far=w.side*(way.half+1.9);      // a tyre's width off the edge
            out.push_back({p.x-far*std::sin(yaw),p.y+far*std::cos(yaw),std::remainder(yaw-w.side*Pi*.5,2.*Pi),w.round});
        }
        return out;
    }();
    return all;
}
Waypoint Work::Facing(const Bin& b) { return {std::cos(b.yaw),std::sin(b.yaw),0.}; }

// ---- The bones of the arms

Work::Angles Work::Bend(double r,double z)
{
    using namespace rig;
    double dx=r-FootX,dz=z-FootZ,d=std::hypot(dx,dz);
    const double most=Boom+Stick-.06,least=2.72;
    if(d<1.e-6) { dx=1.; d=1.; }
    const double k=std::clamp(d,least,most)/d; dx*=k; dz*=k; d*=k;
    const double a=std::atan2(dz,dx)+std::acos(std::clamp((Boom*Boom+d*d-Stick*Stick)/(2.*Boom*d),-1.,1.));
    return {a,std::atan2(dz-Boom*std::sin(a),dx-Boom*std::cos(a))};
}
Work::Mast Work::Raise(double r,double high)
{
    using namespace rig;
    const double dx=r-MastX,dz=high-MastZ,d=std::max(Section+Head+.5,std::hypot(dx,dz));
    const double lon=std::sqrt(d*d-Drop*Drop);
    return {std::atan2(dz,dx)+std::asin(Drop/d),std::clamp((lon-Section-Head)*.5,.25,Slide)};
}
body::Vec Work::Pin(const Pose& p) const
{
    if(arm.kind==Crane) { const Vec top=Tip(p); return {top.x+arm.ox,top.y+arm.oy,p.z+arm.z}; }
    const double a=p.yaw+arm.yaw;
    return {p.x+std::cos(a)*arm.r,p.y+std::sin(a)*arm.r,p.z+arm.z};
}
body::Vec Work::Tip(const Pose& p) const
{
    const Vec o=Out(p,rig::RingX,0.); const double a=p.yaw+arm.yaw;
    return {o.x+std::cos(a)*arm.r,o.y+std::sin(a)*arm.r,p.z+arm.high};
}
void Work::Rest(Machine kind,Arm& a)
{
    a.yaw=0.; a.curl=0.; a.held=-1;
    if(kind==Crane) { a.r=6.2; a.z=6.6; a.high=7.6; }
    else if(kind==Garbage) { a.r=1.75; a.z=rig::ArmLow; }
    else { a.r=4.7; a.z=2.5; a.curl=.1; }
}

// ---- Beginning

Work::Work()
{
    for(int i=0;i<Sites;i++) {
        Site& s=sites[size_t(i)];
        s.pit.x=Corner[i][0]; s.pit.y=Corner[i][1];
        Fresh(s);
        s.flat.flat=true;
        s.lorry.p=OnRound(0.,false,s.pit.x,s.pit.y); s.flat.p=OnRound(0.,true,s.pit.x,s.pit.y);
        for(int k=0;k<Things;k++) {
            Cargo c; c.kind=Thing(k); c.site=i;
            c.home.x=s.pit.x+Stuff[k].x; c.home.y=s.pit.y+Stuff[k].y; c.home.z=Ground+Stuff[k].half.z; c.home.yaw=Stuff[k].yaw;
            c.x={c.home.x,c.home.y,c.home.z}; c.q=body::Attitude(c.home.yaw,0.,0.);
            cargo.push_back(c);
        }
    }
    bins.resize(Street().size());
}
void Work::Restart(Game& g)
{
    // What lies there now goes, and comes back with the new yards.
    auto& all=g.bodies.bodies;
    for(int i=0;i<int(cargo.size());i++) if(const int k=cargo[size_t(i)].body;k>=0 && k<int(all.size()) && all[size_t(k)].tag==body::Tag::Scenery && all[size_t(k)].id==-100-i) g.bodies.Drop(k);
    for(int i=0;i<Rounds;i++) if(const int k=bales[size_t(i)].body;k>=0 && k<int(all.size()) && all[size_t(k)].tag==body::Tag::Scenery && all[size_t(k)].id==-200-i) g.bodies.Drop(k);
    const auto f=finished,b=best; const auto o=turn;
    *this=Work();
    finished=f; best=b; turn=o;
}
std::string Work::Pack() const
{
    std::string out;
    char s[32];
    for(int i=0;i<Jobs;i++) { std::snprintf(s,sizeof s,i?",%d.%d":"%d.%d",finished[size_t(i)],best[size_t(i)]); out+=s; }
    out+=';';
    for(int i=0;i<5;i++) { std::snprintf(s,sizeof s,i?",%d":"%d",turn[size_t(i)]); out+=s; }
    return out;
}
void Work::Unpack(const std::string& text)
{
    // Whatever stands there, it ends up as small whole numbers. Newer jobs stand at the end of the list.
    size_t k=0;
    const auto number=[&](int most) {
        int v=0; bool any=false;
        while(k<text.size() && text[k]>='0' && text[k]<='9') { v=std::min(most,v*10+(text[k]-'0')); ++k; any=true; }
        return any?v:0;
    };
    for(int i=0;i<Jobs && k<text.size() && text[k]!=';';i++) {
        const int n=number(9999); int m=0;
        if(k<text.size() && text[k]=='.') { ++k; m=number(3); }
        finished[size_t(i)]=n; best[size_t(i)]=m;
        while(k<text.size() && text[k]!=',' && text[k]!=';') ++k;
        if(k<text.size() && text[k]==',') ++k;
    }
    while(k<text.size() && text[k]!=';') ++k;
    if(k<text.size()) ++k;
    for(int i=0;i<5 && k<text.size();i++) {
        turn[size_t(i)]=number(9999);
        while(k<text.size() && text[k]!=',') ++k;
        if(k<text.size()) ++k;
    }
}

bool Work::Yard(double x,double y,double edge)
{
    for(const auto& c:Corner) {
        const double u=x-c[0],v=y-c[1];
        if((u>-13.-edge && u<50.+edge && v>-5.-edge && v<39.+edge) || std::hypot(u-DumpX,v-DumpY)<8.+edge) return true;
    }
    return false;
}
bool Work::Acre(double x,double y,double edge) { return x>FarmLeft-edge && x<FarmLeft+RowsX+edge && y>FarmTop-edge && y<FarmTop+RowsY+edge; }
void Work::Build(Game& g)
{
    for(const auto& c:Corner) {
        const auto wall=[&](double x,double y,double hx,double hy,double top) { g.walls.push_back({c[0]+x,c[1]+y,hx,hy,Ground+top}); };
        wall(ShedX-3.85,ShedY,.15,8.,5.); wall(ShedX+3.85,ShedY,.15,8.,5.);
        for(double x:{33.2,28.6}) wall(x,ShedY,.25,.9,3.4);
    }
}

// ---- Which job, and where he does it

int Work::NearSite(const Pose& p) const
{
    int best_=0; double far=1.e18;
    for(int i=0;i<Sites;i++) { const double d=std::hypot(p.x-Corner[i][0]-16.,p.y-Corner[i][1]-16.); if(d<far) { far=d; best_=i; } }
    return best_;
}
bool Work::Claims(const Game& g) const
{
    if(g.active==Foot) return false;
    const Machine kind=Of(g.Ride());
    if(kind!=Farm) return kind!=None;
    // A tractor is a tractor, except at the field.
    return Land(g.Player().x,g.Player().y);
}
bool Work::Land(double x,double y,double edge) { return x>at::boerderij.X(-1162.)-edge && x<at::boerderij.X(-905.)+edge && y>at::boerderij.Y(-566.)-edge && y<at::boerderij.Y(-366.)+edge; }
bool Work::Meadow(double x,double y,double edge) { return std::abs(x-MeadowX)<MeadowL-edge && std::abs(y-MeadowY)<MeadowW-edge; }
bool Work::AtYard(const Pose& p) const
{
    for(const auto& c:Corner) if(std::hypot(p.x-c[0]-DumpX,p.y-c[1]-DumpY)<10.) return true;
    return false;
}
void Work::Board(Game& g,Machine kind,int ride)
{
    if(arm.ride==ride && arm.kind==kind) return;
    // Another machine: what the last one held is put down, and its sand goes to the shed.
    if(arm.held>=0 && arm.kind==Crane) Release(g);
    const int site=task.site;
    if(arm.sand>0.) { sites[size_t(site)].store+=arm.sand; arm.sand=0.; }
    if(arm.kind==Garbage && arm.held>=0) bins[size_t(arm.held)].full=true;
    const int load=arm.kind==kind?arm.load:0;
    arm=Arm(); arm.kind=kind; arm.ride=ride; arm.load=load;
    Rest(kind,arm);
    plan.clear(); at=0; again=false; tipped=false;
    Choose(g,kind);
}
void Work::Choose(Game& g,Machine kind)
{
    const Pose& p=g.Player();
    const int before=task.serial;
    Task next;
    next.site=NearSite(p); next.serial=before+1;
    Site& s=sites[size_t(next.site)];
    int& mine=turn[size_t(kind)];
    switch(kind) {
    case Digger: {
        // Sand first, then the pool, and on.
        const bool pool=mine%2==1 && !s.swim && s.pool<=0.;
        next.job=pool?Pool:Sand; next.need=3;
        if(pool) {
            double left=0.;
            for(int j=0;j<Side;j++) for(int i=0;i<Side;i++) if(s.pit.Hole(s.pit.x+i*Cell,s.pit.y+j*Cell)) left+=s.pit.h[size_t(j*Side+i)]+PitDeep;
            next.need=std::clamp(int(std::ceil((left*Cell*Cell*.8)/rig::Bucket)),1,6);
        }
        break;
    }
    case Crane:
        next.job=mine%2==1?Tower:Load; next.part=(mine/2)%4;
        if(next.job==Load) next.need=next.part==1?2:1;
        else next.need=3;
        // What stands elsewhere, like the tower of last time, goes with a puff and comes back where it belongs.
        for(Cargo& c:cargo) if(c.site==next.site && c.state==Cargo::Loose && std::hypot(c.x.x-c.home.x,c.x.y-c.home.y)>2.5) {
            Say(Event::Puff,c.x.x,c.x.y,c.x.z,1.5);
            if(c.body>=0) g.bodies.Drop(c.body);
            c.body=-1; c.state=Cargo::Away; c.lost=1.6;
        }
        break;
    case Garbage: {
        next.job=Bins; next.need=5;
        next.round=next.site*2+mine%2;
        next.done=std::min(arm.load,5);
        for(size_t i=0;i<bins.size();i++) if(Street()[i].round==next.round) next.done+=0;
        if(arm.load==0) for(size_t i=0;i<bins.size();i++) if(Street()[i].round==next.round) bins[i].full=true;
        break;
    }
    case Farm:
        if(mine%2==1) {
            // What the cows have had, or what rolled away, stands ready again.
            next.job=Hay; next.need=Rounds;
            for(int i=0;i<Rounds;i++) {
                Bale& b=bales[size_t(i)];
                if(b.state==Bale::Aboard) continue;              // still on his cart from before
                if(b.state==Bale::Loose && !b.given && std::hypot(b.x.x-Home(i).x,b.x.y-Home(i).y)<5.) continue;
                if(b.state==Bale::Loose) Say(Event::Puff,b.x.x,b.x.y,b.x.z,1.5);
                if(b.body>=0) g.bodies.Drop(b.body);
                b=Bale();
            }
            break;
        }
        next.job=Plough; next.need=10;
        if(ready>=1.) { grow=1.; ready=0.; }
        next.done=grow>0.?0:std::min(9,turned*10/int(soil.size()*78/100));
        break;
    default: break;
    }
    task=next;
    Say(Event::Begin,p.x,p.y,p.z,double(next.job));
}
void Work::Finish(Game& g)
{
    if(task.cheer>0. || task.job==Free) return;
    const double par[]={0.,45.,75.,40.,90.,170.,110.,80.};
    task.medals=task.clock<par[task.job]*1.3?3:task.clock<par[task.job]*2.5?2:1;
    task.done=task.need;
    task.cheer=6.5;
    ++finished[size_t(task.job)]; best[size_t(task.job)]=std::max(best[size_t(task.job)],task.medals);
    ++turn[size_t(arm.kind)];
    const Pose& p=g.Player();
    party=6.5; partyX=p.x; partyY=p.y;
    Say(Event::Done,p.x,p.y,p.z,double(task.job));
    g.Announce(Toast::Work,task.medals);
}

// ---- His hands

void Work::Listen(Game& g,const Control& c,double seconds)
{
    events.clear(); ++beat;
    if(!Claims(g) || g.Splashing()) { tap=0.; down=false; hand=0.; pressed=0.; return; }
    // A tap on Space, or the horn button: the next step. Holding Space or Ctrl: by hand.
    if(c.jump) { down=true; tap=0.; }
    if(down) {
        tap+=seconds;
        if(!(c.up>.5)) { if(tap<.3+seconds) pressed=1.; down=false; }
    }
    if(c.horn) pressed=1.;
    wantsOff=!Busy() && (std::abs(c.go)>.15 || c.brake>.15);
    hand=std::abs(c.up)>.5 && (c.up<0. || tap>=.3)?(c.up>0.?1.:-1.):0.;
}
Control Work::Hands(const Game& g,const Control& c) const
{
    Control out=c;
    if(!Claims(g)) return out;
    out.jump=false; out.up=0.;
    if(arm.kind==None) return out;
    const double v=std::abs(g.Player().speed);
    if(Busy() || (arm.kind==Crane && arm.legs>.04)) { out.go=0.; out.steer=0.; out.brake=0.; out.boost=false; }
    else if(arm.kind==Crane && arm.held>=0) { out.go=std::min(out.go,v>2.6?0.:.45); out.boost=false; }
    else if(arm.kind==Farm && arm.plough>.5) { out.boost=false; if(v>7.5) out.go=std::min(out.go,.1); }
    else if(cart.on && g.active==arm.ride) { out.boost=false; if(v>10.5) out.go=std::min(out.go,.1); }
    return out;
}
void Work::Go(std::initializer_list<Key> keys) { plan.assign(keys.begin(),keys.end()); at=0; t=0.; }

void Work::Press(Game& g)
{
    if(task.cheer>0. && task.cheer>2.5) return;
    const Pose& p=g.Player();
    arm.shrug=0.;
    switch(arm.kind) {
    case Digger: if(arm.sand>.3) Dump(g); else Dig(g); break;
    case Crane: if(arm.held>=0) Lower(g); else Lift(g); break;
    case Garbage: Collect(g); break;
    case Farm:
        if(task.job!=Hay) { arm.lowered=!arm.lowered; arm.byHand=true; Say(Event::Motor,p.x,p.y,p.z,.6); }
        else if(task.cheer<=0. && Held()>=task.need && cart.on && Meadow(cart.x,cart.y,2.)) tipping=Beat;
        else Say(Event::Horn,p.x,p.y,p.z+2.);
        break;
    default: break;
    }
}

// ---- The excavator

bool Work::Heap(const Pose& p,body::Vec& out) const
{
    const Site& s=sites[size_t(task.site)];
    if(std::hypot(p.x-s.pit.x-16.,p.y-s.pit.y-16.)>40.) return false;
    double best_=-1.e9;
    // A good heap first; when that is out of reach a thin layer will do.
    for(double least:{.55,.2}) if(best_<-1.e8) for(int j=2;j<Side-2;j++) for(int i=2;i<Side-2;i++) {
        const double x=s.pit.x+i*Cell,y=s.pit.y+j*Cell,h=s.pit.h[size_t(j*Side+i)];
        const bool hole=s.pit.Hole(x,y);
        if(hole!=(task.job==Pool)) continue;
        if(hole?h<-PitDeep+.2:h<least) continue;
        double r,yaw; Seen(p,0.,x,y,r,yaw);
        if(r<4.4 || r>7.8) continue;
        const double turn_=std::abs(Turned(arm.yaw,yaw));
        const double score=hole?(h+PitDeep)*2.2-turn_*.06-std::abs(r-6.)*.05:std::min(h,2.)*.8-turn_*.35-std::abs(r-6.4)*.22;
        if(score>best_) { best_=score; out={x,y,Ground+h}; }
    }
    return best_>-1.e8;
}
bool Work::Spill(const Game& g,const Pose& p,body::Vec& out,bool& lorry) const
{
    (void)g;
    const Site& s=sites[size_t(task.site)];
    const Lorry& l=s.lorry;
    if(task.job!=Pool && !l.go && l.sand<Truckload) {
        const Vec bed=Out(l.p,rig::BedMid,0.,2.35);
        double r,yaw; Seen(p,0.,bed.x,bed.y,r,yaw);
        if(r>3.9 && r<8.15) { out=bed; lorry=true; return true; }
        // It waits for him: nothing is thrown away on the way there.
        if(r<60.) return false;
    }
    if(!s.pit.In(p.x,p.y,-6.)) return false;
    double best_=1.e9;
    lorry=false;
    for(int j=4;j<Side-4;j++) for(int i=20;i<Side-4;i++) {
        const double x=s.pit.x+i*Cell,y=s.pit.y+j*Cell;
        if(s.pit.Hole(x,y,1.7)) continue;
        double r,yaw; Seen(p,0.,x,y,r,yaw);
        if(r<5. || r>7.6) continue;
        const double score=std::hypot(x-s.pit.x-HeapX,y-s.pit.y-HeapY)+.4*std::abs(Turned(arm.yaw,yaw));
        if(score<best_) { best_=score; out={x,y,Ground+s.pit.h[size_t(j*Side+i)]}; }
    }
    return best_<1.e8;
}
void Work::Dig(Game& g)
{
    const Pose& p=g.Player();
    Vec to;
    if(!Heap(p,to)) { arm.shrug=.8; Say(Event::No,p.x,p.y,p.z+2.); return; }
    aim=to; poured=0.;
    const double z=to.z-p.z;
    Go({{0.,.4,std::max(z+2.9,std::min(arm.z,z+3.6)),1.25,.45,Track},{0.,.12,z+1.8,1.2,.3,Track},{0.,-.3,z+1.2,.85,.22,Track},
        {0.,-1.35,z+.95,.12,.6,Track|Scooping},{0.,-1.1,z+2.7,-.06,.5,Track},{0.,-.6,std::max(3.4,z+2.7),-.06,.15,Track}});
    Say(Event::Motor,p.x,p.y,p.z,1.);
}
void Work::Dump(Game& g)
{
    const Pose& p=g.Player();
    Vec to; bool lorry=false;
    if(!Spill(g,p,to,lorry)) { arm.shrug=.8; Say(Event::No,p.x,p.y,p.z+2.); return; }
    aim=to; target=lorry?1:0; poured=arm.sand;
    const double high=std::min(to.z-p.z+(lorry?2.05:2.5),4.9);
    Go({{0.,.1,std::max(high,arm.z),-.04,.4,Track},{0.,.1,high,0.,.15,Track},{0.,.5,high+.1,1.95,.75,Track|Pouring},{0.,.3,high+.2,1.5,.12,Track},{0.,.5,high+.1,1.95,.12,Track},{0.,-.2,high+.1,.3,.3,Track}});
    Say(Event::Motor,p.x,p.y,p.z,1.);
}

// ---- The crane

// Does he, or what he drives, leave this place free for something so large? Measured round his ride itself: with one wide circle round its middle a new box never came as long
// as the crane stood where the arrow had just sent him, and the tower waited for ever.
static bool Leaves(const Game& g,double x,double y,double wide)
{
    const Pose& p=g.Player();
    const double dx=x-p.x,dy=y-p.y;
    if(g.active==Foot) return std::hypot(dx,dy)>std::max(2.6,wide+.6);
    return std::abs(dx*std::cos(p.yaw)+dy*std::sin(p.yaw))>g.Ride().length*.5+wide || std::abs(dy*std::cos(p.yaw)-dx*std::sin(p.yaw))>g.Ride().width*.5+wide;
}
constexpr double TowerWide=2.1;                                              // round the tower, a hand's breadth more than its corners
static double Deck(const Work::Cargo& c) { return c.x.z+Work::Half(c.kind).z; }
int Work::Reachable(const Game&,const Pose&) const { return Asked(false); }
int Work::Asked(bool away) const
{
    // What the job asks for next. The tower that comes after the first load begins with the red one: so that does not drive off just before.
    static constexpr Thing loads[4][2]={{BoxBlue,BoxBlue},{CrateA,CrateB},{Pipes,Pipes},{BoxRed,BoxRed}};
    static constexpr Thing tower[3]={BoxRed,BoxBlue,Bell};
    const auto find=[&](Thing kind) { for(int i=0;i<int(cargo.size());i++) if(cargo[size_t(i)].site==task.site && cargo[size_t(i)].kind==kind) return i; return -1; };
    if(task.job==Load) {
        for(int k=0;k<task.need;k++) { const int i=find(loads[task.part][k]); if(i>=0 && (cargo[size_t(i)].state==Cargo::Loose || (away && cargo[size_t(i)].state==Cargo::Away))) return i; }
    } else if(task.job==Tower && task.done<3) {
        const int i=find(tower[task.done]);
        if(i>=0 && (away || cargo[size_t(i)].state==Cargo::Loose)) return i;
    }
    // Everything is up: the card keeps showing the last one.
    if(away && task.job==Load) return find(loads[task.part][task.need-1]);
    if(away && task.job==Tower) return find(Bell);
    return -1;
}
bool Work::Slot(const Pose& p,body::Vec& out,double& yaw,bool& lorry) const
{
    (void)p;
    const Site& s=sites[size_t(task.site)];
    lorry=false;
    if(arm.held<0) return false;
    const Cargo& c=cargo[size_t(arm.held)];
    if(task.job==Load) {
        const Lorry& l=s.flat;
        if(l.go) return false;
        const double at_=c.kind==CrateA || c.kind==CrateB?(l.Held()?-2.35:-.2):-1.25;
        out=Out(l.p,at_,0.,rig::FlatZ); yaw=l.p.yaw; lorry=true;
        return true;
    }
    if(task.job==Tower) {
        double z=Ground;
        for(int i=0;i<task.done;i++) z+=2.*Stuff[i].half.z;
        out={s.pit.x+TowerX,s.pit.y+TowerY,z}; yaw=0.;
        return true;
    }
    return false;
}
void Work::Lift(Game& g)
{
    const Pose& p=g.Player();
    const int c=Reachable(g,p);
    double r=0.,yaw=0.;
    if(c>=0) Seen(p,rig::RingX,cargo[size_t(c)].x.x,cargo[size_t(c)].x.y,r,yaw);
    if(c<0 || r<rig::Short || r>rig::Gets) { arm.shrug=.8; Say(Event::No,p.x,p.y,p.z+2.); return; }
    target=c; aim=cargo[size_t(c)].x;
    const double top=Deck(cargo[size_t(c)])-p.z,hook=top+rig::Sling+rig::Hook;
    Go({{arm.yaw,arm.r,std::max(arm.z,6.4),0.,.1,uint8_t(arm.legs<.99?Legs:Plain)},{0.,0.,std::max(hook+.6,6.4),0.,.6,Track},{0.,0.,hook+.25,0.,.5,Track|Still},{0.,0.,hook,0.,.25,Track|Hooking},{0.,0.,hook+1.2,0.,.7,Track}});
    Say(Event::Motor,p.x,p.y,p.z,.8);
}
void Work::Lower(Game& g)
{
    const Pose& p=g.Player();
    Vec to; double way=0.,r=0.,yaw=0.; bool lorry=false;
    const bool known=Slot(p,to,way,lorry);
    if(known) Seen(p,rig::RingX,to.x,to.y,r,yaw);
    if(!known || r<rig::Short || r>rig::Gets || (task.job==Tower && !Leaves(g,to.x,to.y,TowerWide))) { arm.shrug=.8; Say(Event::No,p.x,p.y,p.z+2.); return; }
    if(task.job==Tower) {
        // What was pushed onto that place goes back with a puff; the tower itself stays, of course.
        for(int i=0;i<int(cargo.size());i++) {
            Cargo& c=cargo[size_t(i)];
            if(i==arm.held || c.site!=task.site || c.state!=Cargo::Loose || std::hypot(c.x.x-to.x,c.x.y-to.y)>3.) continue;
            static constexpr Thing order[3]={BoxRed,BoxBlue,Bell};
            bool part=false; for(int k=0;k<task.done;k++) part|=c.kind==order[k];
            if(part) continue;
            Say(Event::Puff,c.x.x,c.x.y,c.x.z,1.5);
            if(c.body>=0) g.bodies.Drop(c.body);
            c.body=-1; c.state=Cargo::Away; c.lost=1.;
        }
        if(task.done==0) Sweep(g,to);
    }
    aim=to; arm.turn=way;
    const double hang=2.*Stuff[cargo[size_t(arm.held)].kind].half.z+rig::Sling+rig::Hook,base=to.z-p.z;
    const double over=std::max(base+hang+.7,hang+2.95);            // over everything that stands about
    Go({{arm.yaw,arm.r,std::max(arm.z,over),0.,.1,uint8_t(arm.legs<.99?Legs:Plain)},{0.,0.,over,0.,.8,Track},{0.,0.,base+hang+.35,0.,.5,Track|Still},{0.,0.,base+hang-.02,0.,.45,Track|Letting},{0.,0.,std::max(base+hang+1.3,6.4),0.,.5,Track}});
    target=lorry?1:0;
    Say(Event::Motor,p.x,p.y,p.z,.8);
}
void Work::Attach(Game& g,int which)
{
    Cargo& c=cargo[size_t(which)];
    if(c.state==Cargo::Aboard) for(auto& s:sites) for(int& k:s.flat.cargo) if(k==which) k=-1;
    c.state=Cargo::Hung; arm.held=which;
    double pitch,bank; body::Angles(c.q,arm.turn,pitch,bank);
    if(c.body>=0) { auto& b=g.bodies.bodies[size_t(c.body)]; g.bodies.Wake(c.body); g.bodies.Sleep(c.body); b.mover=true; }
    // To the nearest way round: a box has two fronts, and a crate four.
    Say(Event::Hook,c.x.x,c.x.y,c.x.z);
}
void Work::Release(Game& g)
{
    if(arm.held<0) return;
    Cargo& c=cargo[size_t(arm.held)];
    const int which=arm.held;
    arm.held=-1;
    const double v=std::hypot(tipVX+arm.ovx,tipVY+arm.ovy);
    c.state=Cargo::Loose;
    Site& s=sites[size_t(c.site)];
    Lorry& l=s.flat;
    if(!l.go && task.job==Load && task.site==c.site) {
        const Vec bed=Out(l.p,rig::BedMid,0.,rig::FlatZ);
        double ahead=(c.x.x-l.p.x)*std::cos(l.p.yaw)+(c.x.y-l.p.y)*std::sin(l.p.yaw),side=(c.x.y-l.p.y)*std::cos(l.p.yaw)-(c.x.x-l.p.x)*std::sin(l.p.yaw);
        if(std::abs(side)<.7 && ahead>-3.4 && ahead<.9 && c.x.z-Stuff[c.kind].half.z<bed.z+.8) {
            for(int& k:l.cargo) if(k<0) { k=which; break; }
            c.state=Cargo::Aboard; c.yaw=ahead; l.sink=1.;
            if(c.body>=0) { g.bodies.bodies[size_t(c.body)].mover=false; g.bodies.Drop(c.body); c.body=-1; }
            c.pop=1.;
            Say(Event::Clang,c.x.x,c.x.y,c.x.z,1.);
            return;
        }
    }
    if(c.body>=0) {
        auto& b=g.bodies.bodies[size_t(c.body)];
        b.mover=false; b.awake=false; b.Place(c.x,c.q);
        if(v<.4) { b.v={0.,0.,-.2}; b.w={}; } else { b.v={tipVX+arm.ovx,tipVY+arm.ovy,0.}; b.w={}; }
        const Vec going=b.v;
        g.bodies.Moved(c.body); g.bodies.Wake(c.body); b.v=going;
    }
    Say(Event::Drop,c.x.x,c.x.y,c.x.z,1.);
}
// The ropes, the hook, and what hangs on it.
void Work::Swing(Game& g)
{
    const Pose& p=g.Player();
    // The top of the crane goes up for what has to go over something high.
    const double span_=arm.r-rig::MastX,most_=rig::MastZ+std::sqrt(std::max(1.,14.3*14.3-span_*span_));       // all its pieces out
    const double want=std::clamp(arm.z+1.15,7.6,std::min(11.4,most_));
    arm.high=std::min(most_,arm.high+std::clamp(want-arm.high,-2.6*Beat,3.6*Beat));
    if(arm.z>arm.high-.7) arm.z=arm.high-.7;
    const Vec tip=Tip(p);
    if(!tipped) { tipX=tip.x; tipY=tip.y; tipVX=tipVY=0.; tipped=true; }
    const double vx=(tip.x-tipX)/Beat,vy=(tip.y-tipY)/Beat;
    double ax=(vx-tipVX)/Beat,ay=(vy-tipVY)/Beat;
    const double hard=std::hypot(ax,ay); if(hard>14.) { ax*=14./hard; ay*=14./hard; }
    if(std::hypot(vx,vy)>30.) { tipVX=tipVY=0.; arm.ox=arm.oy=arm.ovx=arm.ovy=0.; ax=ay=0.; } else { tipVX=vx; tipVY=vy; }
    tipX=tip.x; tipY=tip.y;
    const double hang=arm.held>=0?2.2:0.,rope=std::max(.5,arm.high-arm.z)+hang;
    // Somebody holds it by a line when it has to be put down.
    const uint8_t act=Busy()?uint8_t(plan[at].act&127):uint8_t(Plain);
    const double calm=act==Still || act==Letting || act==Hooking?3.4:Busy()?.9:.45;
    const double k=body::Gravity/rope;
    arm.ovx+=(-k*arm.ox-calm*arm.ovx-ax*.55)*Beat; arm.ovy+=(-k*arm.oy-calm*arm.ovy-ay*.55)*Beat;
    const double wasX=arm.ox,wasY=arm.oy;
    arm.ox+=arm.ovx*Beat; arm.oy+=arm.ovy*Beat;
    const double far=std::hypot(arm.ox,arm.oy),most=.42*rope;
    if(far>most) { const double f=most/far; arm.ox*=f; arm.oy*=f; arm.ovx*=.6; arm.ovy*=.6; }
    if(arm.held<0) return;
    Cargo& c=cargo[size_t(arm.held)];
    const Vec half=Stuff[c.kind].half;
    const bool placing=Busy() && (plan[at].act&Track) && at>=1 && act!=Hooking && (target>=0);
    (void)placing;
    Vec hook=Pin(p);
    if(g.Obstructed(hook.x,hook.y,std::max(p.z,p.z+arm.z-rig::Hook-rig::Sling-2.*half.z),.8)) {
        // Against something: it bounces off, it never goes in.
        arm.ox=wasX; arm.oy=wasY; arm.ovx*=-.35; arm.ovy*=-.35;
        hook=Pin(p);
    }
    // Round its own axis it turns after the crane, and to its place when it is put down.
    double yaw,pitch,bank; body::Angles(c.q,yaw,pitch,bank);
    const bool four=c.kind==CrateA || c.kind==CrateB;
    double off=Turned(yaw,arm.turn);
    const double step=four?Pi*.5:Pi;
    off-=std::round(off/step)*step;
    const bool guide=Busy() && at>=1 && plan.size()==5 && (plan[4].act&127)==Plain && (plan[3].act&127)==Letting;
    arm.spin+=((guide?off*9.:0.)-arm.spin*(guide?4.6:1.1))*Beat;
    yaw+=arm.spin*Beat;
    const Vec up=body::Unit({-arm.ox,-arm.oy,rope});
    const Vec side=body::Cross({0.,0.,1.},up);
    const double lean=std::asin(std::clamp(body::Size(side),0.,1.));
    Quat q=body::Attitude(yaw,0.,0.);
    if(lean>1.e-4) q=body::Turned(body::Unit(side),lean)*q;
    const double ease=1.-std::exp(-Beat*9.);
    Vec to=hook-up*(rig::Hook+rig::Sling+half.z);
    const double floor=g.Floor(to.x,to.y,to.z-half.z+.4)+half.z;
    if(act!=Letting && to.z<floor) to.z=floor;
    const Vec was=c.x;
    c.x=was+(to-was)*std::min(1.,std::max(ease,Beat*14.));
    if(body::Size(to-was)>4.) c.x=to;
    c.q=q;
    if(c.body>=0) {
        auto& b=g.bodies.bodies[size_t(c.body)];
        b.mover=true; b.v=(c.x-was)*(1./Beat);
        if(const double s=body::Size(b.v);s>12.) b.v=b.v*(12./s);
        b.w={0.,0.,arm.spin};
        b.Place(c.x,c.q);
        g.bodies.Moved(c.body);
        if(body::Size(b.v)>.2) g.bodies.WakeNear(c.x,body::Size(half));
    }
}

// ---- The garbage truck

int Work::NearBin(const Pose& p,double& side,double& out,double& aimed) const
{
    const auto& all=Street();
    const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    int found=-1; double best_=1.e9;
    for(size_t i=0;i<all.size();i++) {
        if(!bins[i].full || all[i].round!=task.round) continue;
        const double dx=all[i].x-p.x,dy=all[i].y-p.y,a=dx*c+dy*s-rig::ArmX,b=dy*c-dx*s,far=std::hypot(a,b);
        if(far>rig::ArmFar+.2 || std::abs(b)<1.7 || std::abs(a)>std::abs(b)*1.25) continue;
        if(far<best_) { best_=far; found=int(i); side=b<0.?-1.:1.; out=far; aimed=std::atan2(a,std::abs(b)); }
    }
    return found;
}
void Work::Collect(Game& g)
{
    const Pose& p=g.Player();
    if(arm.load>=task.need) {
        if(AtYard(p)) { Empty(g); return; }
        arm.shrug=.8; Say(Event::No,p.x,p.y,p.z+2.);
        return;
    }
    double side=1.,out=0.,aimed=0.;
    const int i=NearBin(p,side,out,aimed);
    if(i<0) { arm.shrug=.8; Say(Event::No,p.x,p.y,p.z+2.); return; }
    target=i; arm.side=side;
    const double low=rig::ArmLow,high=rig::ArmHigh;
    Go({{aimed,out,low,0.,.75,Plain},{aimed,out,low,0.,.22,Gripping},{0.,2.1,low+.12,0.,.6,Plain},{0.,2.1,high-.5,.15,.8,Opening},{0.,1.62,high+.25,2.3,.5,Plain},
        {0.,1.62,high+.25,2.3,.95,Shaking},{0.,2.1,high-.5,.1,.5,Plain},{0.,2.1,low+.12,0.,.7,Closing},{aimed,out,low,0.,.55,Plain},{aimed,out,low,0.,.2,Placing},{0.,1.75,low,0.,.5,Plain}});
    Say(Event::Motor,p.x,p.y,p.z,.7);
}
void Work::Empty(Game& g)
{
    const Pose& p=g.Player();
    poured=0.;
    Go({{0.,1.75,rig::ArmLow,0.,.9,TailUp},{0.,1.75,rig::ArmLow,0.,2.4,TailRun},{0.,1.75,rig::ArmLow,0.,.8,TailDown}});
    Say(Event::Motor,p.x,p.y,p.z,1.);
}
void Work::Throw(double x,double y,double z,double vx,double vy,double vz)
{
    Bag& b=bags[size_t(nextBag)];
    nextBag=(nextBag+1)%int(bags.size());
    b={x,y,z,vx,vy,vz,Chance()*6.28,9.,int(Chance()*2.999)};
}
void Work::Bags(Game& g)
{
    for(Bag& b:bags) {
        if(b.life<=0.) continue;
        b.life-=Beat;
        const double floor=g.Floor(b.x,b.y,b.z);
        if(b.z<=floor && b.vz<=0.) {
            b.z=floor;
            if(b.vz<-2.) { b.vz*=-.25; b.vx*=.5; b.vy*=.5; } else { b.vz=0.; b.vx*=.94; b.vy*=.94; }
        }
        if(b.z>floor || b.vz>0.) b.vz-=body::Gravity*Beat;
        b.x+=b.vx*Beat; b.y+=b.vy*Beat; b.z+=b.vz*Beat; b.turn+=std::hypot(b.vx,b.vy)*Beat*.8;
        if(b.life<=0.) { Say(Event::Puff,b.x,b.y,b.z+.3,.5); b.z=-99.; }
    }
}

// ---- What an arm does on its way from one place to the next

void Work::Run(Game& g)
{
    const Pose& p=g.Player();
    const Key& k=plan[at];
    const uint8_t act=k.act&127;
    Key to=k;
    if(k.act&Track) {
        double r,yaw; Seen(p,arm.kind==Crane?rig::RingX:0.,aim.x,aim.y,r,yaw);
        to.yaw=yaw; to.r=std::clamp(r+k.r,arm.kind==Crane?rig::Short-.4:rig::Least,arm.kind==Crane?rig::Far:rig::Most);
    }
    if(t<=0.) {
        from=Now();
        const bool crane=arm.kind==Crane,bin=arm.kind==Garbage;
        const double far=std::max({std::abs(Turned(from.yaw,to.yaw))/(crane?.95:1.9),std::abs(to.r-from.r)/(crane?4.2:bin?5.5:5.5),std::abs(to.z-from.z)/(crane?4.2:bin?4.2:4.4),std::abs(to.curl-from.curl)/(bin?4.4:3.4)});
        span=std::max(k.time,far*(crane?1.35:1.2));
        if(act==Opening || act==Closing) Say(Event::Lid,p.x,p.y,p.z+3.4);
        if(act==TailUp) Say(Event::Lid,p.x,p.y,p.z+3.,1.2);
        if(act==Shaking) Say(Event::Shake,p.x,p.y,p.z+3.4);
    }
    t+=Beat;
    const double u=t/span,f=Soft(u);
    arm.yaw=Turned(0.,from.yaw+Turned(from.yaw,to.yaw)*f);
    arm.r=from.r+(to.r-from.r)*f; arm.z=from.z+(to.z-from.z)*f; arm.curl=from.curl+(to.curl-from.curl)*f;
    Site& s=sites[size_t(task.site)];
    bool ended=u>=1.;
    switch(act) {
    case Scooping: {
        const Vec tooth=Pin(p);
        const double want=rig::Bucket*std::clamp(u*1.15,0.,1.)-arm.sand;
        if(want>.01) {
            const double got=s.pit.Take(tooth.x-std::cos(p.yaw+arm.yaw)*.5,tooth.y-std::sin(p.yaw+arm.yaw)*.5,want,1.55);
            arm.sand+=got;
            if(int(t*12.)!=int((t-Beat)*12.)) Say(Event::Dig,tooth.x,tooth.y,aim.z,1.);
        }
        break;
    }
    case Pouring: {
        const double left=poured*(1.-Soft((u-.38)/.62)),flow=std::min(arm.sand,arm.sand-left);
        if(flow>0.) {
            const Vec at_=Pin(p);
            arm.sand-=flow; if(arm.sand<1.e-6) { s.store+=arm.sand; arm.sand=0.; }
            const double x=at_.x+std::cos(p.yaw+arm.yaw)*.3,y=at_.y+std::sin(p.yaw+arm.yaw)*.3;
            if(target==1) { s.lorry.sand+=flow; s.lorry.sink=std::max(s.lorry.sink,.6); } else if(s.pit.In(x,y,1.)) s.pit.Give(x,y,flow,1.1); else s.store+=flow;
            if(int(t*30.)!=int((t-Beat)*30.)) Say(Event::Pour,x,y,at_.z-.9,flow/Beat);
        }
        if(ended) {
            if(arm.sand>0.) { s.store+=arm.sand; arm.sand=0.; }
            if(task.cheer<=0. && ((target==1)==(task.job==Sand))) task.done=std::min(task.need,task.done+1);
        }
        break;
    }
    case Legs:
        arm.legs=std::min(1.,arm.legs+Beat*1.5);
        if(arm.legs<1.) ended=false;
        break;
    case Still:
        if(ended && std::hypot(arm.ox,arm.oy)+.4*std::hypot(arm.ovx,arm.ovy)>.12 && t<span+3.) ended=false;
        break;
    case Hooking: if(ended) { Attach(g,target); } break;
    case Letting: if(ended) Release(g); break;
    case Gripping:
        arm.grip=f;
        if(ended) { arm.held=target; Say(Event::Grab,Street()[size_t(target)].x,Street()[size_t(target)].y,p.z+1.); }
        break;
    case Opening: arm.lid=f; break;
    case Shaking:
        arm.curl=to.curl+.16*std::sin(t*30.)*std::sin(std::min(1.,u)*Pi);
        if(arm.held>=0) bins[size_t(arm.held)].lid=1.;
        for(double when:{.12,.3,.48}) if(u>=when && u-Beat/span<when) {
            const Vec hop=Out(p,.1,arm.side*.55,rig::ArmHigh+.2);
            Throw(hop.x,hop.y,hop.z,-std::cos(p.yaw)*.3+std::sin(p.yaw)*arm.side*.9,-std::sin(p.yaw)*.3-std::cos(p.yaw)*arm.side*.9,-.5);
            bags[size_t((nextBag+int(bags.size())-1)%int(bags.size()))].life=.42;
        }
        if(ended) { bins[size_t(target)].full=false; ++arm.load; task.done=arm.load; }
        break;
    case Closing: arm.lid=1.-f; break;
    case Placing: arm.grip=1.-f; if(ended) { arm.held=-1; bins[size_t(target)].wobble=1.; } break;
    case TailUp: arm.tail=f; break;
    case TailRun: {
        const int many=14;
        const int now=int(u*many),was=int((u-Beat/span)*many);
        if(now!=was && now<=many) {
            const Vec back=Out(p,-3.7,(Chance()-.5)*1.5,1.7+.5*Chance());
            Throw(back.x,back.y,back.z,-std::cos(p.yaw)*(2.4+1.6*Chance())+(Chance()-.5),-std::sin(p.yaw)*(2.4+1.6*Chance())+(Chance()-.5),.8*Chance());
            Say(Event::Drop,back.x,back.y,back.z,.4);
        }
        if(ended) { arm.load=0; Finish(g); }
        break;
    }
    case TailDown: arm.tail=1.-f; break;
    default: break;
    }
    if(arm.kind==Garbage) {
        arm.aim=arm.yaw; arm.out=arm.r; arm.lift=arm.z; arm.tip=arm.curl;
        if(arm.held>=0) bins[size_t(arm.held)].lid+=((arm.tip>1.2?1.7:0.)-bins[size_t(arm.held)].lid)*std::min(1.,Beat*10.);
    }
    if(!ended) return;
    t=0.;
    if(++at>=plan.size()) { plan.clear(); at=0; rest=.12; }
}
// By hand: up, and down into whatever is there.
void Work::ByHand(Game& g)
{
    const Pose& p=g.Player();
    if(arm.kind==Digger) {
        const double a=p.yaw+arm.yaw,x=p.x+std::cos(a)*arm.r,y=p.y+std::sin(a)*arm.r,floor=Ground+sites[size_t(task.site)].pit.At(x,y)-p.z;
        const bool full=arm.sand>.3;
        if(hand>0.) { arm.z=std::min(5.6,arm.z+2.2*Beat); arm.r+=(6.2-arm.r)*Beat*.6; arm.curl+=(-.04-arm.curl)*Beat*3.; }
        else {
            const double low=full?floor+2.3:floor+1.75;
            arm.r+=(6.6-arm.r)*Beat*.8; arm.curl+=((full?0.:1.2)-arm.curl)*Beat*2.6;
            if(arm.z>low) arm.z=std::max(low,arm.z-2.2*Beat);
            else if(arm.z<low-.02) arm.z=std::min(low,arm.z+2.2*Beat);
            else { pressed=1.; hand=0.; }                         // at the bottom it does what a bucket does there
        }
    } else if(arm.kind==Crane) {
        if(arm.legs<1. && std::abs(p.speed)<.6) arm.legs=std::min(1.,arm.legs+Beat*1.5);
        if(hand>0.) arm.z=std::min(9.5,arm.z+2.6*Beat);
        else {
            const Vec h=Pin(p);
            double low=1.1;
            if(arm.held>=0) low=g.Floor(h.x,h.y,p.z+1.)-p.z+2.*Stuff[cargo[size_t(arm.held)].kind].half.z+rig::Sling+rig::Hook;
            int under=-1;
            if(arm.held<0) for(int i=0;i<int(cargo.size());i++) {
                const Cargo& c=cargo[size_t(i)];
                if(c.state==Cargo::Loose && std::hypot(c.x.x-h.x,c.x.y-h.y)<1.6) { const double z=Deck(c)-p.z+rig::Sling+rig::Hook; if(z>low) { low=z; under=i; } }
            }
            const bool high=arm.z>low+.01;
            if(high) arm.z=std::max(low,arm.z-2.2*Beat);
            else if(under>=0) { Attach(g,under); hand=0.; tap=0.; }
            else if(arm.held>=0 && std::hypot(arm.ovx,arm.ovy)<1.) { Release(g); hand=0.; }
        }
    } else if(arm.kind==Garbage) { if(hand<0.) pressed=1.; hand=0.; }
    else if(arm.kind==Farm && task.job!=Hay) { arm.lowered=hand<0.; arm.byHand=true; }
}

// ---- The plough

void Work::Sweep(Game& g)
{
    const Pose& p=g.Player();
    const bool inside=p.x>FarmLeft-1. && p.x<FarmLeft+RowsX+1. && p.y>FarmTop-1. && p.y<FarmTop+RowsY+1.;
    if(task.job!=Hay && (look-=Beat)<=0.) { look=.25; Furrow(p); }
    if(task.job==Hay) arm.lowered=arm.byHand=false;
    else if(!arm.byHand) arm.lowered=inside && p.speed>-.5;
    // Up or down by hand lasts a moment; then it knows again by itself what is best.
    byHand=arm.byHand?byHand+Beat*(std::abs(p.speed)>.5?1.:.2):0.;
    if(byHand>4.) arm.byHand=false;
    arm.plough+=std::clamp((arm.lowered?1.:0.)-arm.plough,-1.6*Beat,1.6*Beat);
    if(arm.plough<.8 || std::abs(p.speed)<.4) return;
    bool any=false;
    for(int i=0;i<=11;i++) for(double back:{-1.7,-2.4}) {
        const Vec w=Out(p,back,-2.6+i*.473);
        const int cx=int(std::floor(w.x-FarmLeft)),cy=int(std::floor(w.y-FarmTop));
        if(cx<0 || cy<0 || cx>=RowsX || cy>=RowsY) continue;
        uint8_t& q=soil[size_t(cy*RowsX+cx)];
        if(!q) { q=1; ++turned; any=true; }
    }
    if(any) ++soilStamp;
    if(int(g.time*8.)!=int((g.time-Beat)*8.)) { const Vec w=Out(p,-2.3,0.); if(inside) Say(Event::Dig,w.x,w.y,p.z,.5); }
    if(ready<=0.) task.done=std::min(task.need-1,turned*task.need/int(soil.size()*78/100));
}
// The next green piece of the field: near, and rather ahead of him than behind.
void Work::Furrow(const Pose& p)
{
    constexpr int Wide=4;
    const auto green=[&](int bx,int by) { int n=0; for(int j=0;j<Wide;j++) for(int i=0;i<Wide;i++) n+=!soil[size_t((by*Wide+j)*RowsX+bx*Wide+i)]; return n; };
    const auto middle=[&](int b) { return Waypoint{FarmLeft+(b%(RowsX/Wide)+.5)*Wide,FarmTop+(b/(RowsX/Wide)+.5)*Wide,Ground}; };
    if(patch>=0 && green(patch%(RowsX/Wide),patch/(RowsX/Wide))>=6) {
        const Waypoint w=middle(patch);
        if(std::hypot(w.x-p.x,w.y-p.y)>2.5) return;
    }
    patch=-1;
    double best_=1.e9;
    for(int b=0;b<RowsX/Wide*(RowsY/Wide);b++) {
        if(green(b%(RowsX/Wide),b/(RowsX/Wide))<7) continue;
        const Waypoint w=middle(b);
        const double d=std::hypot(w.x-p.x,w.y-p.y),off=std::abs(Turned(p.yaw,std::atan2(w.y-p.y,w.x-p.x)));
        const double score=d+off*9.+(d<5.?14.:0.);
        if(score<best_) { best_=score; patch=b; }
    }
    if(patch>=0) furrow=middle(patch);
}

// ---- The cart and the bales

Pose Work::Home(int bale)
{
    static constexpr double At[Rounds][3]={{1.,-8.5,.5},{14.,-16.,-.35},{28.,-9.,.2},{41.,-18.,.9},{54.,-10.,-.5},{69.,-20.,.3}};
    const auto& a=At[size_t(std::clamp(bale,0,Rounds-1))];
    return {FarmLeft+a[0],FarmTop+a[1],Ground+Thick,a[2]};
}
// Where a bale lies on the cart: three rows of two, the first against the board behind the tractor.
Vec Work::Slot3(int slot) const
{
    return Out({cart.x,cart.y,Ground,cart.yaw},1.72-1.26*(slot/2),slot%2?.585:-.585,1.+Thick+cart.dip);
}
// It follows the pin behind the tractor on its own wheels: the axle only goes where the cart points.
void Work::Tow(const Pose& pull,double hitch,bool anew)
{
    constexpr double Pole=3.6;
    const Vec pin=Out(pull,-hitch,0.);
    double far=std::hypot(pin.x-cart.x,pin.y-cart.y);
    if(anew || far>Pole+5. || far<.2) { cart.yaw=pull.yaw; far=Pole; cart.x=pin.x-Pole*std::cos(pull.yaw); cart.y=pin.y-Pole*std::sin(pull.yaw); cart.speed=0.; }
    const double way=pull.yaw+std::clamp(Turned(pull.yaw,std::atan2(pin.y-cart.y,pin.x-cart.x)),-1.12,1.12);
    const double x=pin.x-Pole*std::cos(way),y=pin.y-Pole*std::sin(way);
    const double along=(x-cart.x)*std::cos(way)+(y-cart.y)*std::sin(way);
    cart.speed=std::clamp(along/Beat,-12.,12.); cart.wheel+=along/.46;
    cart.x=x; cart.y=y; cart.yaw=way;
}
void Work::Haul(Game& g)
{
    auto& all=g.bodies.bodies;
    const int ride=arm.kind==Farm && arm.ride>0?arm.ride:0;
    const Pose& pull=g.fleet[size_t(ride)];
    const bool want=ride && task.job==Hay && !g.Splashing() && g.crash.lost!=ride && Land(pull.x,pull.y) && pull.y<-398. && pull.z<Ground+1.5;
    const bool mine=want && g.active==ride;
    if(want) {
        const double hitch=.5*ModelAt(g.model[size_t(ride)]).wheelbase+.95;
        Tow(pull,hitch,!cart.on);
        if(!cart.on) { cart.on=true; cart.pop=0.; Say(Event::Puff,cart.x,cart.y,Ground+1.2,3.); }
        cart.pop=std::min(1.,cart.pop+Beat*2.4);
        cart.fall+=(-260.*cart.dip-13.*cart.fall)*Beat; cart.dip+=cart.fall*Beat;
        // Fences give way, as they do for his wheels.
        if(std::abs(cart.speed)>2.) {
            Body2 me; me.x=cart.x; me.y=cart.y; me.z=Ground+.4; me.yaw=cart.yaw; me.halfL=2.6; me.halfW=1.15; me.high=1.3; me.mass=2.;
            me.vx=cart.speed*std::cos(cart.yaw); me.vy=cart.speed*std::sin(cart.yaw);
            g.crash.Mow(g,me,true);
        }
    } else if(cart.on) {
        Say(Event::Puff,cart.x,cart.y,Ground+1.2,3.);
        // Halfway the unloading: they are all on the cart again when it comes back.
        for(Bale& b:bales) if(b.state==Bale::Leaves || (tipping>0. && b.state==Bale::Loose && b.given)) {
            if(b.body>=0) g.bodies.Drop(b.body);
            b.body=-1; b.state=Bale::Aboard; b.given=false;
        }
        cart.on=false; tipping=0.;
    }
    const Pose& me=g.Player();
    int held=Held();
    for(int i=0;i<Rounds;i++) {
        Bale& b=bales[size_t(i)];
        b.pop=std::min(1.,b.pop+Beat*2.2);
        switch(b.state) {
        case Bale::Gone: {
            const Pose home=Home(i);
            b.pop=0.;
            if((b.t+=Beat)<1.2+.12*i || std::hypot(me.x-home.x,me.y-home.y)<(g.active==Foot?2.:3.+g.Ride().length*.5)) break;
            b.state=Bale::Loose; b.t=0.; b.given=false;
            b.x={home.x,home.y,home.z}; b.q=body::Attitude(home.yaw,0.,0.);
            if(g.time>3.) Say(Event::Puff,b.x.x,b.x.y,b.x.z,1.5);
            break;
        }
        case Bale::Loose: {
            if(b.body>=int(all.size()) || (b.body>=0 && (all[size_t(b.body)].tag!=body::Tag::Scenery || all[size_t(b.body)].id!=-200-i))) b.body=-1;
            if(b.body<0) {
                b.body=g.bodies.Add(body::Tag::Scenery,-200-i,body::LatheForm({{.53,-Broad},{Thick,-.44},{Thick,.44},{.53,Broad}}),.28,b.x,b.q*OnSide);
                auto& o=all[size_t(b.body)]; o.friction=.7; o.bounce=.16; o.roll=.035; o.sink=.6; o.drag=.004;
            }
            const body::Body& o=all[size_t(b.body)];
            b.x=o.x; b.q=o.q*body::Quat{-OnSide.x,0.,0.,OnSide.w};
            // Pushed into the sea or off the land: a new one comes.
            b.t=b.x.z<Ground-2. || o.afloat || !Land(b.x.x,b.x.y,12.)?b.t+Beat:0.;
            if(b.t>3.) { g.bodies.Drop(b.body); b=Bale(); break; }
            // The tractor or the cart comes by: up it goes.
            if(!mine || b.given || held>=Rounds || task.cheer>0. || cart.pop<1.) break;
            const Vec nose=Out(pull,1.7,0.);
            if(std::min(std::hypot(nose.x-b.x.x,nose.y-b.x.y),std::hypot(cart.x-b.x.x,cart.y-b.x.y))>3.1) break;
            g.bodies.Drop(b.body); b.body=-1;
            b.from=b.x; b.was=b.q; b.slot=held++; b.t=0.; b.state=Bale::Hops;
            Say(Event::Straw,b.x.x,b.x.y,b.x.z,1.);
            break;
        }
        case Bale::Hops: {
            if(!cart.on) { b.state=Bale::Aboard; break; }
            b.t=std::min(1.,b.t+Beat/.95);
            const Vec to=Slot3(b.slot);
            const double u=b.t*b.t*(3.-2.*b.t);
            b.x={b.from.x+(to.x-b.from.x)*u,b.from.y+(to.y-b.from.y)*u,b.from.z+(to.z-b.from.z)*b.t+4.*2.5*b.t*(1.-b.t)};
            double yaw,pitch,bank; body::Angles(b.was,yaw,pitch,bank);
            double off=Turned(yaw,cart.yaw); if(off>Pi*.5) off-=Pi; else if(off<-Pi*.5) off+=Pi;      // either side will do
            b.q=body::Attitude(yaw+off*u,0.,0.)*body::Turned({0.,1.,0.},2.*Pi*u);
            if(b.t>=1.) { b.state=Bale::Aboard; b.t=0.; cart.fall-=.85; Say(Event::Straw,b.x.x,b.x.y,b.x.z-.5,.7); }
            break;
        }
        case Bale::Aboard:
            b.x=Slot3(b.slot); b.q=body::Attitude(cart.yaw,0.,0.); b.v=0.;
            break;
        case Bale::Leaves: {
            // Over the planks to the back, and then it is on its own.
            b.v=std::min(3.,b.v+3.4*Beat); b.t+=b.v*Beat;
            const double along=1.72-1.26*(b.slot/2)-b.t,side=b.slot%2?.585:-.585;
            b.x=Out({cart.x,cart.y,Ground,cart.yaw},along,side,1.+Thick+cart.dip);
            b.q=body::Attitude(cart.yaw,0.,0.)*body::Turned({0.,1.,0.},-b.t/Thick);
            if(along>-3.) break;
            b.state=Bale::Loose; b.given=true; b.t=0.;
            b.body=g.bodies.Add(body::Tag::Scenery,-200-i,body::LatheForm({{.53,-Broad},{Thick,-.44},{Thick,.44},{.53,Broad}}),.28,b.x,b.q*OnSide);
            auto& o=all[size_t(b.body)]; o.friction=.7; o.bounce=.16; o.roll=.035; o.sink=.6; o.drag=.004;
            // Each a little its own way, or they would all lie in one heap.
            const double way=cart.yaw+(b.slot%2?-1.:1.)*(.1+.09*(b.slot/2)),fast=2.3+.75*(2-b.slot/2);
            o.v={-fast*std::cos(way),-fast*std::sin(way),0.};
            o.w={fast/Thick*std::sin(way),-fast/Thick*std::cos(way),0.};
            g.bodies.Wake(b.body);
            cart.fall+=.35;
            Say(Event::Straw,b.x.x,b.x.y,b.x.z,.8);
            break;
        }
        }
    }
    if(task.job==Hay && task.cheer<=0. && tipping<=0.) task.done=std::min(task.need,held);
    // The next one: near, and rather ahead of him than behind. He keeps the same one unless another is much better.
    if(pick>=0 && bales[size_t(pick)].state!=Bale::Loose) { pick=-1; look=0.; }
    if(task.job==Hay && ride && g.active==ride && (look-=Beat)<=0.) {
        look=.3;
        const auto price=[&](int i) {
            const Bale& b=bales[size_t(i)];
            const double far=std::hypot(b.x.x-me.x,b.x.y-me.y);
            return far+9.*std::abs(Turned(me.yaw,std::atan2(b.x.y-me.y,b.x.x-me.x)))+(far<6.?8.:0.);
        };
        double best_=pick>=0?price(pick)-9.:1.e9;
        for(int i=0;i<Rounds;i++) if(bales[size_t(i)].state==Bale::Loose && !bales[size_t(i)].given) if(const double is=price(i);is<best_) { best_=is; pick=i; }
    }
    if(tipping>0. && (mine || cart.on)) {
        // It begins when the cart stands still: the last one first.
        if(std::abs(pull.speed)<.4) tipping+=Beat;
        const int out=std::min(Rounds,int((tipping-.25)/.4)+1);
        for(Bale& b:bales) if(b.state==Bale::Aboard && Rounds-1-b.slot<out && tipping>.25) { b.state=Bale::Leaves; b.t=b.v=0.; }
        if(tipping>.4*Rounds+2.6) { tipping=0.; if(task.job==Hay) { Finish(g); party=8.; } }
    } else tipping=0.;
}
bool Work::Fodder(int nth,double x,double y,double& tx,double& ty,double& yaw) const
{
    // Two or three to a bale: the nearest one that still has room at this side.
    const int which=(nth%Rounds+Rounds)%Rounds;
    const Bale& b=bales[size_t(which)];
    if(!b.given || b.state!=Bale::Loose || std::hypot(b.x.x-x,b.x.y-y)>75.) return false;
    const double way=nth*2.4+which;
    tx=b.x.x+2.05*std::cos(way); ty=b.x.y+2.05*std::sin(way); yaw=std::atan2(b.x.y-ty,b.x.x-tx);
    return Meadow(tx,ty,1.5);
}

// ---- The lorry, and what it carries

void Work::Drive(Game& g,int site,bool flat)
{
    Site& s=sites[size_t(site)];
    Lorry& l=flat?s.flat:s.lorry;
    const Lorry& mate=flat?s.lorry:s.flat;
    const double shed=ShedStop(flat),length=RoundLength(flat);
    l.horn=std::max(0.,l.horn-Beat);
    l.sink+=(0.-l.sink)*Beat*3.5;
    if(!l.go) {
        const bool full=l.flat?task.job==Load && task.site==site && l.Held()>=task.need && arm.held<0 && !Busy():
            (l.sand>=Truckload || (task.job==Sand && task.site==site && task.done>=task.need && l.sand>0.)) && !(Busy() && arm.kind==Digger && target==1);
        if(full) {
            l.wait+=Beat;
            if(l.wait>.9) {
                l.go=true; l.wait=0.; l.stopped=false;
                Say(Event::Horn,l.p.x,l.p.y,l.p.z+2.);
                if(task.site==site && task.cheer<=0. && ((l.flat && task.job==Load) || (!l.flat && task.job==Sand))) Finish(g);
            }
        } else l.wait=0.;
        if(!l.go) { l.v=0.; return; }
    }
    // Somebody in the way: it waits, and after a while it finds its way round.
    const Pose& me=g.Player();
    double top=9.;
    bool blocked=false;
    for(double ahead:{3.6,5.2,7.}) {
        const Waypoint w=RoundAt(l.s+ahead,flat);
        blocked|=std::abs(me.z-l.p.z)<4. && std::hypot(me.x-s.pit.x-w.x,me.y-s.pit.y-w.y)<(g.active==Foot?1.9:1.5+g.Ride().length*.42);
    }
    if(blocked && l.horn<14.) { top=0.; if(l.v<.2) { l.wait+=Beat; if(l.wait>.6 && l.horn<=0.) { l.horn=3.; Say(Event::Horn,l.p.x,l.p.y,l.p.z+2.); } if(l.wait>9.) { l.horn=26.; l.wait=0.; } } }
    // The other lorry goes first when it is ahead; of two side by side it is the tipper.
    bool after=false;
    const auto Before=[](const Pose& a,const Pose& b) { return (b.x-a.x)*std::cos(a.yaw)+(b.y-a.y)*std::sin(a.yaw)>(1.5); };
    if(mate.go && Before(l.p,mate.p) && (flat || !Before(mate.p,l.p))) for(double ahead:{4.,6.,8.}) {
        const Waypoint w=RoundAt(l.s+ahead,flat);
        after|=std::hypot(mate.p.x-s.pit.x-w.x,mate.p.y-s.pit.y-w.y)<3.9;
    }
    if(after) top=std::min(top,l.horn>14.?3.:0.);
    const bool in=!l.stopped && l.s<=shed;
    const double left=in?shed-l.s:length-l.s;
    top=std::min(top,std::sqrt(2.*2.6*std::max(0.,left))+.12);
    double y0,y1; RoundAt(l.s+1.,flat,&y0); RoundAt(l.s+5.,flat,&y1);
    top=std::min(top,9./(1.+1.5*std::abs(Turned(y0,y1))));
    l.v+=std::clamp(top-l.v,-6.*Beat,2.6*Beat);
    if(in && left<.1) {
        l.v=0.; l.wait+=Beat;
        if(l.wait>.5 && l.sand>0.) { const double f=std::min(l.sand,6.*Beat); l.sand-=f; s.store+=f; if(l.sand<1.e-9) { s.store+=l.sand; l.sand=0.; } }
        if(l.wait>1.8 && l.sand<=0.) {
            for(int& k:l.cargo) if(k>=0) { cargo[size_t(k)].state=Cargo::Away; cargo[size_t(k)].lost=0.; k=-1; }
            l.stopped=true; l.wait=0.;
        }
    }
    l.s+=l.v*Beat; l.wheel+=l.v*Beat;
    if(l.stopped && l.s>=length-.02) { l.s=0.; l.go=false; l.v=0.; l.wait=0.; }
    l.p=OnRound(l.s,flat,s.pit.x,s.pit.y);
    l.p.speed=l.v;
}
// He stands on the very place and stays there: then the thing the job waits for comes beside it, where the hook gets at it and nothing else stands or drives.
static bool Elsewhere(Game& g,const Work& w,int which,Vec& to)
{
    const Work::Cargo& c=w.cargo[size_t(which)];
    const Work::Site& s=w.sites[size_t(c.site)];
    const double own=std::hypot(Stuff[c.kind].half.x,Stuff[c.kind].half.y),wide=own+.4;
    for(double far:{2.5,4.,5.5,7.,8.5,10.,12.,14.}) for(int k=0;k<16;k++) {
        const double x=c.home.x+far*std::cos(k*Pi*.125),y=c.home.y+far*std::sin(k*Pi*.125),lx=x-s.pit.x,ly=y-s.pit.y,off=std::hypot(lx-CraneX,ly-CraneY);
        if(off<6.4 || off>17. || !Work::Yard(x,y,-.5) || !Leaves(g,x,y,wide) || std::hypot(lx-TowerX,ly-TowerY)<wide+2.6) continue;
        bool free=true;
        for(const auto& o:w.cargo) if(&o!=&c && o.state!=Work::Cargo::Away && std::hypot(o.x.x-x,o.x.y-y)<wide+std::hypot(Stuff[o.kind].half.x,Stuff[o.kind].half.y)) free=false;
        for(bool flat:{false,true}) for(double u=0.;free && u<Work::RoundLength(flat);u+=1.) { const Waypoint r=Work::RoundAt(u,flat); if(std::hypot(r.x-lx,r.y-ly)<wide+1.7) free=false; }
        for(int v=1;free && v<VehicleCount;v++) if(v!=g.active && g.present[size_t(v)] && std::hypot(g.fleet[size_t(v)].x-x,g.fleet[size_t(v)].y-y)<wide+g.Ride(Vehicle(v)).length*.5) free=false;
        for(int j=-1;free && j<=1;j++) for(int i=-1;i<=1;i++) if(std::abs(g.Floor(x+i*wide,y+j*wide,Ground+1.)-Ground)>.06) free=false;
        if(!free) continue;
        g.crash.Walls(g.walls).Near(x,y,wide,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(b.top>Ground+.2 && b.low<Ground+3. && b.Touches(x,y,wide)) free=false;
        });
        if(free) { to={x,y,c.home.z}; return true; }
    }
    return false;
}
void Work::Goods(Game& g)
{
    auto& all=g.bodies.bodies;
    for(int i=0;i<int(cargo.size());i++) {
        Cargo& c=cargo[size_t(i)];
        const Good& f=Stuff[c.kind];
        Site& s=sites[size_t(c.site)];
        if(c.body>=0 && (c.body>=int(all.size()) || all[size_t(c.body)].tag!=body::Tag::Scenery || all[size_t(c.body)].id!=-100-i)) c.body=-1;
        if(c.state==Cargo::Away) {
            // A new one comes where the old one stood, as soon as nobody is in the way.
            c.lost+=Beat;
            Vec to{c.home.x,c.home.y,c.home.z};
            bool room=c.lost>2.5 && Leaves(g,to.x,to.y,std::hypot(f.half.x,f.half.y));
            if(!room && c.lost>4. && i==Asked(true) && task.cheer<=0. && int(c.lost*2.)!=int((c.lost-Beat)*2.)) room=Elsewhere(g,*this,i,to);
            if(room) {
                c.state=Cargo::Loose; c.lost=0.; c.pop=0.;
                c.x=to; c.q=body::Attitude(c.home.yaw,0.,0.);
                Say(Event::Puff,c.x.x,c.x.y,c.x.z,2.);
            } else continue;
        }
        c.pop=std::min(1.,c.pop+Beat*2.2);
        if(c.state==Cargo::Aboard) {
            const Vec at_=Out(s.flat.p,c.yaw,0.,rig::FlatZ+f.half.z-.05*s.flat.sink);
            c.x=at_;
            double yaw,pitch,bank; body::Angles(c.q,yaw,pitch,bank);
            const double step=c.kind==CrateA || c.kind==CrateB?Pi*.5:Pi;
            double off=Turned(yaw,s.flat.p.yaw); off-=std::round(off/step)*step;
            c.q=body::Attitude(yaw+off,0.,0.);
            continue;
        }
        if(c.state==Cargo::Hung) continue;
        if(c.body<0) {
            c.body=g.bodies.Add(body::Tag::Scenery,-100-i,body::BoxForm(f.half),f.mass,c.x,c.q);
            auto& b=all[size_t(c.body)]; b.friction=.6; b.bounce=.04; b.sink=.6; b.drag=.001;
        }
        const body::Body& b=all[size_t(c.body)];
        c.x=b.x; c.q=b.q;
        // Where no crane can reach it, or fallen over: after a while a new one stands ready.
        const double far=std::hypot(c.x.x-s.pit.x-CraneX,c.x.y-s.pit.y-CraneY);
        const bool bad=c.x.z<Ground-3. || far>34. || b.afloat || (!b.awake && b.R.c.z<.8);
        c.lost=bad?c.lost+Beat:0.;
        if(c.lost>(g.crash.Unseen(c.x.x,c.x.y,60.)?1.5:5.)) {
            Say(Event::Puff,c.x.x,c.x.y,c.x.z,2.);
            g.bodies.Drop(c.body); c.body=-1; c.state=Cargo::Away; c.lost=1.;
        }
    }
}
// He comes with a machine of his own, and the one of the yard stands just where the work is: that one goes behind the fence.
// When he is far away it comes home, as all rides that strayed.
void Work::Aside(Game& g)
{
    if(g.active==Foot || (task.job!=Sand && task.job!=Pool && task.job!=Load && task.job!=Tower)) return;
    const Pose& p=g.Player();
    const Site& s=sites[size_t(task.site)];
    const double sx=s.pit.x+(arm.kind==Digger?StandX:CraneX),sy=s.pit.y+(arm.kind==Digger?StandY:CraneY);
    if(std::hypot(p.x-sx,p.y-sy)>60.) return;
    for(int v=Parked;v<VehicleCount;v++) {
        if(v==g.active || !g.present[size_t(v)] || Of(g.Ride(Vehicle(v)))!=arm.kind || std::hypot(g.fleet[size_t(v)].x-sx,g.fleet[size_t(v)].y-sy)>16.) continue;
        Behind(g,s,v);
    }
}
// One of his rides goes to a free place behind the fence at the back.
void Work::Behind(Game& g,const Site& s,int v)
{
    // Hit and still under way: later.
    for(const body::Body& b:g.bodies.bodies) if(b.tag==body::Tag::Wreck && b.id==1000+v) return;
    for(double x=-6.;x<40.;x+=12.) {
        const Pose to=g.Place(Kind::Car,{s.pit.x+x,s.pit.y+46.5,Ground,0.},g.Ride(Vehicle(v)).length);
        bool room=std::hypot(to.x-s.pit.x-CraneX,to.y-s.pit.y-CraneY)>20. && std::hypot(to.x-s.pit.x-StandX,to.y-s.pit.y-StandY)>20.;
        for(int k=1;k<VehicleCount;k++) if(k!=v && g.present[size_t(k)] && std::hypot(g.fleet[size_t(k)].x-to.x,g.fleet[size_t(k)].y-to.y)<11.) room=false;
        if(!room) continue;
        const Pose was=g.fleet[size_t(v)];
        Say(Event::Puff,was.x,was.y,was.z+1.,2.5); Say(Event::Puff,to.x,to.y,to.z+1.,2.5);
        g.fleet[size_t(v)]=to;
        auto& away=g.crash.strayed;
        if(v!=Garage && std::find(away.begin(),away.end(),v)==away.end()) away.push_back(v);
        return;
    }
}
// Where the tower comes nothing may lie: a fallen fence, a ball, a car that he left there.
void Work::Sweep(Game& g,const Vec& to)
{
    bool swept=false;
    auto& all=g.bodies.bodies;
    for(int i=0;i<int(all.size());i++) {
        body::Body& b=all[size_t(i)];
        if(b.mover || b.inv<=0. || (b.tag==body::Tag::Scenery && b.id<=-100 && b.id>-200)) continue;
        if(b.tag!=body::Tag::Toy && b.tag!=body::Tag::Piece && b.tag!=body::Tag::Scenery && b.tag!=body::Tag::Wreck) continue;
        double dx=b.x.x-to.x,dy=b.x.y-to.y,d=std::hypot(dx,dy);
        const double far=2.2+b.reach;
        if(d>far || b.x.z>to.z+4.) continue;
        if(d<.2) { dx=-1.; dy=0.; d=1.; }
        b.x.x=to.x+dx/d*(far+.2); b.x.y=to.y+dy/d*(far+.2); b.x.z+=.12; b.v={}; b.w={};
        g.bodies.Moved(i); g.bodies.Wake(i); swept=true;
    }
    for(int v=1;v<VehicleCount;v++) {
        if(v==g.active || !g.present[size_t(v)] || g.KindOf(Vehicle(v))!=Kind::Car) continue;
        const Pose& q=g.fleet[size_t(v)];
        const double dx=to.x-q.x,dy=to.y-q.y,along=dx*std::cos(q.yaw)+dy*std::sin(q.yaw),side=dy*std::cos(q.yaw)-dx*std::sin(q.yaw);
        if(std::abs(along)<g.Ride(Vehicle(v)).length*.5+1.9 && std::abs(side)<g.Ride(Vehicle(v)).width*.5+1.9) Behind(g,sites[size_t(task.site)],v);
    }
    if(swept) Say(Event::Puff,to.x,to.y,Ground+.4,2.5);
}
// Once in a while: what is done is made ready for the next time, when he is gone.
void Work::Keep(Game& g)
{
    const Pose& p=g.Player();
    Aside(g);
    for(int i=0;i<Sites;i++) {
        Site& s=sites[size_t(i)];
        const double far=std::hypot(p.x-s.pit.x-16.,p.y-s.pit.y-16.);
        if(s.swim && far>110. && g.crash.Unseen(s.pit.x+16.,s.pit.y+16.,95.)) {
            const double own=task.site==i?arm.sand:0.;
            Fresh(s);
            if(own>0.) arm.sand=s.pit.Take(s.pit.x+HeapX,s.pit.y+HeapY,own,3.);
        }
    }
    for(size_t i=0;i<bins.size();i++) {
        const Bin& b=Street()[i];
        if(!bins[i].full && b.round!=task.round && g.crash.Unseen(b.x,b.y,90.)) bins[i].full=true;
    }
    if(ready>=1. && std::hypot(p.x-FarmLeft-20.,p.y-FarmTop-24.)>120. && g.crash.Unseen(FarmLeft+20.,FarmTop+24.,100.)) { soil.fill(0); turned=0; ready=grow=0.; ++soilStamp; }
}

// ---- One step

void Work::Step(Game& g,double dt)
{
    for(moved+=dt;moved>=Beat-1.e-9;moved-=Beat) Tick(g);
    for(int i=0;i<Sites*2;i++) {
        auto& e=g.crash.extras[size_t(4+i)];
        const Site& s=sites[size_t(i/2)];
        e.p=i%2?s.flat.p:s.lorry.p; e.halfL=3.6; e.halfW=1.3; e.mass=200.; e.on=true; e.gone=false;
    }
}
void Work::Tick(Game& g)
{
    const Machine kind=g.active==Foot?None:Of(g.Ride());
    Pose& p=g.fleet[g.active];
    rest=std::max(0.,rest-Beat); party=std::max(0.,party-Beat);
    if(kind!=None && !g.Splashing()) {
        Board(g,kind,g.active);
        if(task.job==Free) Choose(g,kind);
        if(task.cheer>0.) { if((task.cheer-=Beat)<=0.) { task.cheer=0.; Choose(g,kind); } }
        else task.clock+=Beat;
        arm.shrug=std::max(0.,arm.shrug-Beat);
        if(Busy()) {
            p.speed-=std::clamp(p.speed,-14.*Beat,14.*Beat);
            if(pressed>0.) again=true;
            pressed=0.;
            // It begins when he stands still.
            if(tipping<=0. && (std::abs(p.speed)<1.2 || t>0.)) Run(g);
        } else {
            if(again && rest<=0.) { again=false; pressed=1.; }
            if(hand!=0.) ByHand(g);
            if(pressed>0. && rest<=0.) { pressed=0.; Press(g); }
            // The legs go in when he wants to drive.
            if(arm.kind==Crane && wantsOff && !Busy()) arm.legs=std::max(0.,arm.legs-Beat*1.9);
        }
        if(kind==Crane) Swing(g);
        if(kind==Farm) Sweep(g);
        if(kind==Digger && std::abs(p.speed)>.8 && !Busy() && hand==0.) {
            // On the road the arm is carried close by.
            const double k=Beat*1.4; arm.r+=(5.1-arm.r)*k; arm.z+=((arm.sand>.3?3.2:2.6)-arm.z)*k; arm.yaw+=Turned(arm.yaw,0.)*k;
        }
    } else if(arm.kind!=None) {
        // He got out: what the arm was doing is finished first.
        if(arm.held>=0 && arm.kind==Garbage) { bins[size_t(arm.held)].full=task.round==Street()[size_t(arm.held)].round && target==arm.held && bins[size_t(arm.held)].full; bins[size_t(arm.held)].lid=0.; arm.held=-1; arm.grip=0.; }
        if(arm.held>=0 && arm.kind==Crane) Release(g);
        if(Busy()) {
            if(arm.sand>0. && target!=-2) { }
            plan.clear(); at=0; t=0.; again=false; arm.tail=arm.lid=arm.grip=0.;
            if(arm.kind==Garbage) { arm.r=arm.out=1.75; arm.z=arm.lift=rig::ArmLow; arm.curl=arm.tip=arm.yaw=arm.aim=0.; }
        }
        tipped=false;
        if(task.cheer>0. && (task.cheer-=Beat)<=0.) { task.cheer=0.; task.job=Free; arm.kind=None; arm.ride=-1; }
    }
    for(int i=0;i<Sites;i++) {
        Site& s=sites[size_t(i)];
        Drive(g,i,false); Drive(g,i,true);
        // A pool that is full is one to swim in, like the one behind his house.
        const double wx=s.pit.x+PitX,wy=s.pit.y+PitY;
        const auto mine=std::find_if(g.basins.begin(),g.basins.end(),[&](const Basin& b) { return b.x==wx && b.y==wy; });
        if(s.swim && mine==g.basins.end()) g.basins.push_back({wx,wy,PitL-.02,PitW-.02,Ground-.08,PitDeep+.08});
        else if(!s.swim && mine!=g.basins.end()) g.basins.erase(mine);
        // The belt brings the sand back to the heap.
        s.pouring=std::max(0.,s.pouring-Beat);
        if(s.store>0. && !(s.lorry.go && !s.lorry.stopped && s.lorry.sand>0.)) {
            const double f=std::min(s.store,1.5*Beat);
            s.store-=f; if(s.store<1.e-9) s.store=0.;
            s.pit.Give(s.pit.x+HeapX+.9,s.pit.y+HeapY,f,1.2);
            s.pouring=.3;
        }
        s.pit.Slip();
        // The pool: once enough is out the men make the rest neat, the basin goes in and it fills.
        if(task.job==Pool && task.site==i && task.done>=task.need && s.pool<=0. && !Busy()) { s.pool=1.e-3; Say(Event::Full,s.pit.x+PitX,s.pit.y+PitY,Ground); }
        if(s.pool>0. && s.pool<2.) {
            const double was=s.pool;
            s.pool=std::min(2.,s.pool+Beat/(s.pool<1.?1.6:6.));
            if(was<1.) {
                double out=0.;
                for(int j=0;j<Side;j++) for(int k=0;k<Side;k++) if(s.pit.Hole(s.pit.x+k*Cell,s.pit.y+j*Cell)) {
                    float& q=s.pit.h[size_t(j*Side+k)]; const float before=q;
                    q=float(q+(-PitDeep-.14-q)*std::min(1.,Beat*4.)); if(s.pool>=1.) q=float(-PitDeep-.14);
                    out+=double(before)-q;
                }
                s.store+=out*Cell*Cell; ++s.pit.stamp;
            } else if(int(s.pool*30.)!=int(was*30.)) Say(Event::Fill,s.pit.x+PitX-3.,s.pit.y+PitY,Ground-.2,1.);
            if(s.pool>=2.) { s.swim=true; if(task.job==Pool && task.site==i) Finish(g); party=8.; partyX=s.pit.x+PitX; partyY=s.pit.y+PitY; }
        }
    }
    Goods(g); Bags(g); Haul(g);
    // All that he can reach of the hole is out: that will do, the men do the rest.
    if(task.job==Pool && kind==Digger && task.done<task.need && !Busy() && arm.sand<=.3 && rest<=0. && sites[size_t(task.site)].pool<=0.) {
        const Site& s=sites[size_t(task.site)];
        if(Vec v;std::hypot(p.x-s.pit.x-DigX,p.y-s.pit.y-DigY)<1.3 && std::abs(p.speed)<.5 && !Heap(p,v)) task.done=task.need;
    }
    // The tower: how much of it stands.
    if(task.job==Tower && task.cheer<=0.) {
        const Site& s=sites[size_t(task.site)];
        double z=Ground; int up=0;
        static constexpr Thing order[3]={BoxRed,BoxBlue,Bell};
        for(Thing want:order) {
            bool there=false;
            for(const Cargo& c:cargo) if(c.site==task.site && c.kind==want && c.state==Cargo::Loose && c.body>=0) {
                const body::Body& b=g.bodies.bodies[size_t(c.body)];
                there=std::hypot(c.x.x-s.pit.x-TowerX,c.x.y-s.pit.y-TowerY)<.85 && std::abs(c.x.z-z-Half(want).z)<.25 && body::Size(b.v)<.5;
            }
            if(!there) break;
            ++up; z+=2.*Half(want).z;
        }
        if(up<task.done) settle+=Beat; else settle=0.;
        if(up>task.done || settle>1.) { task.done=up; settle=0.; }
        // It fell over while he had the next piece on the hook: that one goes home, and he begins again with what is missing.
        if(arm.held>=0 && !Busy() && up<3 && cargo[size_t(arm.held)].kind!=order[up] && settle<=0.) {
            Cargo& c=cargo[size_t(arm.held)];
            Say(Event::Puff,c.x.x,c.x.y,c.x.z,1.5);
            if(c.body>=0) { g.bodies.bodies[size_t(c.body)].mover=false; g.bodies.Drop(c.body); }
            c.body=-1; c.state=Cargo::Away; c.lost=1.; arm.held=-1;
        }
        if(up==3 && !Busy()) { Say(Event::Clang,s.pit.x+TowerX,s.pit.y+TowerY,z,3.); Finish(g); }
    }
    // A new field after the last one: it comes up in a few seconds.
    if(grow>0.) {
        const double was=grow; grow=std::max(0.,grow-Beat/2.6);
        for(size_t i=0;i<soil.size();i++) if(const double own=inner::Hash(int(i),11);soil[i] && own<=was && (own>grow || grow<=0.)) { soil[i]=0; --turned; }
        ++soilStamp;
    }
    // The last corners of the field go by themselves.
    else if(turned*100>=int(soil.size())*78 && ready<1.) {
        ready=std::min(1.,ready+Beat/2.2);
        for(size_t i=0;i<soil.size();i++) if(!soil[i] && inner::Hash(int(i),7)<ready) { soil[i]=1; ++turned; }
        ++soilStamp;
        if(ready>=1. && task.job==Plough) { Finish(g); partyX=FarmLeft+20.; partyY=FarmTop+24.; }
    }
    for(BinState& b:bins) b.wobble=std::max(0.,b.wobble-Beat*1.6);
    if((keep-=Beat)<=0.) { keep=.5; Keep(g); }
    if(kind!=None) Show(g);
}
// Where the camera looks while the arm works.
void Work::Show(Game& g)
{
    const Pose& p=g.Player();
    Framing& f=g.framing;
    const bool near=task.job!=Free && Yard(p.x,p.y,2.);         // in the yard all the time, so that the view does not go in and out with every stop
    // Further back, so that everything the arm does is in the picture, and the view itself stands still: an arm that goes
    // round and round would take the whole world with it. Only beside the garbage truck it looks along a little.
    if(arm.kind==Digger && (near || Busy())) { f.range=4.; f.pitch=.14; }
    else if(arm.kind==Crane && (near || Busy() || arm.legs>.3 || arm.held>=0)) { f.range=8.; f.pitch=.06; }
    if(arm.kind==Digger || arm.kind==Crane) {
        // From the moment that the arm begins until he drives on the picture stands still, from the side where all of it can be
        // seen: what he picks up, the way round, and where it has to go. Another picture only when the next one lies outside it.
        // A step aside to reach the next one is no driving off: the picture waits a moment before it lets go.
        const double went=std::hypot(p.x-stage.x,p.y-stage.y);
        const bool off=wantsOff || std::abs(p.speed)>1.6;
        stage.off=off?stage.off+Beat:0.;
        if(!stage.on) {
            if(!off && (Busy() || (arm.kind==Crane && arm.legs>.3))) {
                stage.on=true; stage.wait=0.;
                if(went>3.) stage.away=0.;             // a little further on the same picture may still do
                stage.x=p.x; stage.y=p.y;
            }
        } else if(stage.off>1.1 || went>3.) stage.on=false;
    } else { stage.on=false; stage.away=0.; }
    if(stage.on) {
        if((stage.wait-=Beat)<=0.) {
            stage.wait=.25;
            const Site& s=sites[size_t(task.site)];
            Vec take{},bring{}; bool any=false,leaves=false,lorry=false;
            double high=3.8;
            if(arm.kind==Digger) {
                any=arm.sand<=.3 && Heap(p,take);
                leaves=Spill(g,p,bring,lorry);
                if(any) take.z-=.6;
            } else {
                high=7.2;
                if(const int k=Asked(false);k>=0 && arm.held<0) { take=cargo[size_t(k)].x; any=true; }
                else if(const int next=Asked(true);next>=0 && arm.held<0 && cargo[size_t(next)].state==Cargo::Away) { const Pose& h=cargo[size_t(next)].home; take={h.x,h.y,h.z}; any=std::hypot(h.x-p.x,h.y-p.y)<16.; }
                if(task.job==Tower) { bring={s.pit.x+TowerX,s.pit.y+TowerY,Ground}; leaves=true; }
                else if(task.job==Load) { bring=Out(OnRound(0.,true,s.pit.x,s.pit.y),-1.25,0.); leaves=true; }
            }
            const Vec pin=Pin(p);
            if(!any && (Busy() || arm.sand>.3 || arm.held>=0)) { take={pin.x,pin.y,std::min(pin.z,p.z+2.)}; any=std::hypot(pin.x-p.x,pin.y-p.y)>3.5; }
            sight::Point all[6]; int count=0;
            all[count++]={p.x,p.y,p.z+.8};
            if(any) { all[count++]={take.x,take.y,take.z}; all[count++]={take.x,take.y,p.z+high}; }
            if(leaves) { all[count++]={bring.x,bring.y,bring.z}; all[count++]={bring.x,bring.y,std::max(p.z+high,arm.kind==Crane && task.job==Tower?p.z+10.6:0.)}; }
            if(any && leaves) {
                const double a=std::atan2(take.y-p.y,take.x-p.x),half=.5*Wrap(std::atan2(bring.y-p.y,bring.x-p.x)-a),far=arm.kind==Crane?8.5:6.5;
                all[count++]={p.x+far*std::cos(a+half),p.y+far*std::sin(a+half),p.z+high};
            }
            Framing view{}; view.x=stage.at[0]; view.y=stage.at[1]; view.z=stage.at[2]; view.yaw=stage.yaw; view.tilt=stage.tilt; view.away=stage.away;
            if(count>1 && (stage.away<=0. || !sight::Shows(view,all,count))) {
                sight::Watch(g,view,all,count,stage.away>0.?stage.yaw:g.crash.watched?g.crash.eye.yaw:p.yaw,arm.kind==Crane?-.26:-.34,arm.kind==Crane?24.:15.);
                stage.at[0]=view.x; stage.at[1]=view.y; stage.at[2]=view.z; stage.yaw=view.yaw; stage.tilt=view.tilt; stage.away=view.away;
            }
        }
        if(stage.away>0.) { f.hold=true; f.x=stage.at[0]; f.y=stage.at[1]; f.z=stage.at[2]; f.yaw=stage.yaw; f.tilt=stage.tilt; f.away=stage.away; }
    }
    if(arm.kind==Garbage && Busy()) { const Vec a=Out(p,rig::ArmX,arm.side*2.2,2.2); f.range=3.; f.pitch=.08; f.x=a.x; f.y=a.y; f.z=a.z; f.share=.5; }
    else if(arm.kind==Farm && cart.on && (tipping>0. || (task.cheer>0. && task.job==Hay))) { f.range=19.; f.pitch=.17; }      // the bales roll to the cows behind him
    else if(arm.kind==Farm && cart.on) { f.range=6.5; f.pitch=.21; }
    else if(arm.kind==Farm) { const bool deep=arm.plough>.5; f.range=deep?3.5:2.5; f.pitch=deep?.16:.1; }
}

// ---- The way for the arrows

bool Work::Can(const Game& g) const
{
    const Pose& p=g.Player();
    if(Busy() || task.cheer>0.) return false;
    Vec v; bool lorry=false; double a=0.,b=0.,c=0.;
    switch(arm.kind) {
    case Digger: return arm.sand>.3?Spill(g,p,v,lorry):Heap(p,v);
    case Crane: {
        double r,yaw;
        if(arm.held>=0) { if(!Slot(p,v,a,lorry) || (task.job==Tower && !Leaves(g,v.x,v.y,TowerWide))) return false; } else { const int k=Reachable(g,p); if(k<0) return false; v=cargo[size_t(k)].x; }
        Seen(p,rig::RingX,v.x,v.y,r,yaw);
        return r>=rig::Short && r<=rig::Gets;
    }
    case Garbage: return arm.load>=task.need?AtYard(p):NearBin(p,a,b,c)>=0;
    case Farm: return task.job==Hay && Held()>=task.need && cart.on && Meadow(cart.x,cart.y,2.);
    default: return false;
    }
}
bool Work::Goal(const Game& g,Waypoint& to,double& reach) const
{
    if(g.active==Foot || task.job==Free || task.cheer>0. || arm.kind!=Of(g.Ride()) || Busy()) return false;
    const Pose& p=g.Player();
    const Site& s=sites[size_t(task.site)];
    const auto place=[&](double x,double y,double near) { to={s.pit.x+x,s.pit.y+y,Ground}; reach=near; return std::hypot(p.x-to.x,p.y-to.y)>near; };
    double r,yaw;
    switch(arm.kind) {
    case Digger: {
        const bool pool=task.job==Pool;
        Vec v; bool lorry=false;
        if(arm.sand>.3?Spill(g,p,v,lorry):Heap(p,v)) {
            if(pool || arm.sand>.3) return false;
            const Vec bed=Out(OnRound(0.,false,s.pit.x,s.pit.y),rig::BedMid,0.);
            Seen(p,0.,bed.x,bed.y,r,yaw);
            if(r>4. && r<8.) return false;
        }
        if(pool) return place(DigX,DigY,1.3);
        // What can be reached from there may be gone: then a little nearer to the heap.
        Pose there=p; there.x=s.pit.x+StandX; there.y=s.pit.y+StandY;
        return place(StandX+(arm.sand<=.3 && !Heap(there,v)?3.2:0.),StandY,1.3);
    }
    case Crane: {
        Vec v; double way; bool lorry;
        if(arm.held>=0) {
            if(!Slot(p,v,way,lorry)) { const Pose home=OnRound(0.,true,s.pit.x,s.pit.y); v=Out(home,-1.25,0.); }
            // The crane itself stands where the tower comes: it would push off again what it puts down, over and over. First back to its own place.
            else if(task.job==Tower && !Leaves(g,v.x,v.y,TowerWide)) return place(CraneX,CraneY,1.4);
        }
        else { const int k=Reachable(g,p); if(k<0) return false; v=cargo[size_t(k)].x; }
        Seen(p,rig::RingX,v.x,v.y,r,yaw);
        if(r>=rig::Short && r<=rig::Gets-.1) return false;
        // Wherever he stops there, and whichever way he looks, the hook has to get at it: so a little nearer to what is far.
        const double ex=v.x-s.pit.x-CraneX,ey=v.y-s.pit.y-CraneY,off=std::hypot(ex,ey),on=std::max(0.,off-9.3)/std::max(1.,off);
        if(off<12.) return place(CraneX+ex*on,CraneY+ey*on,1.4);
        const double d=std::hypot(p.x-v.x,p.y-v.y);
        to={v.x+(p.x-v.x)/std::max(1.,d)*7.5,v.y+(p.y-v.y)/std::max(1.,d)*7.5,Ground}; reach=2.;
        return true;
    }
    case Garbage: {
        if(arm.load>=task.need) { place(DumpX,DumpY,6.); return !AtYard(p); }
        double a,b,c;
        if(NearBin(p,a,b,c)>=0) return false;
        const auto& all=Street();
        double far=1.e18;
        for(size_t i=0;i<all.size();i++) {
            if(!bins[i].full || all[i].round!=task.round) continue;
            const Waypoint street=Facing(all[i]);
            const double x=all[i].x+street.x*3.7,y=all[i].y+street.y*3.7,d=std::hypot(x-p.x,y-p.y);
            if(d<far) { far=d; to={x,y,Ground}; }
        }
        reach=2.;
        return far<1.e17;
    }
    case Farm: {
        if(!Land(p.x,p.y)) return false;
        if(task.job==Hay) {
            if(Held()<task.need) {
                if(pick<0) return false;
                to={bales[size_t(pick)].x.x,bales[size_t(pick)].x.y,Ground}; reach=2.;
                return true;
            }
            // Through the gate, and then to the middle of the meadow.
            const double gate=MeadowY-MeadowW;
            if(!Meadow(p.x,p.y) && !(std::abs(p.x-MeadowX)<9. && p.y<gate+2. && p.y>gate-11.)) { to={MeadowX,gate-7.,Ground}; reach=4.; return true; }
            to={MeadowX+3.,MeadowY-6.,Ground}; reach=9.;
            return !Meadow(cart.x,cart.y,2.) || std::hypot(p.x-to.x,p.y-to.y)>reach;
        }
        const bool inside=p.x>FarmLeft && p.x<FarmLeft+RowsX && p.y>FarmTop && p.y<FarmTop+RowsY;
        if(inside) { to=furrow; reach=0.; return patch>=0 && ready<=0.; }
        to={std::clamp(p.x,FarmLeft+4.,FarmLeft+RowsX-4.),std::clamp(p.y,FarmTop+4.,FarmTop+RowsY-4.),Ground}; reach=4.;
        return true;
    }
    default: return false;
    }
}
}
