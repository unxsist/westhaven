#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "IslandSnel.h"

namespace island
{
namespace plan
{
#include "IslandRailPlan.inl"
}
using std::abs;
using std::clamp;
using std::max;
using std::min;
namespace
{
constexpr double Pi=3.141592653589793;
double Turn(double a) { return std::remainder(a,2.*Pi); }
double Smooth(double p) { p=clamp(p,0.,1.); return p*p*(3.-2.*p); }

// The course: corners, heights, tunnels and bridges, and where stations and crossings lie. All of it is in one file, so that
// whoever lays the line anew only changes that.
#include "IslandRailCourse.inl"

struct Built
{
    std::vector<RailPoint> line;
    double length=0.;
    // Every square of the map knows which pieces of the line pass through it.
    static constexpr double Cell=40., Edge=7200.;
    static constexpr int Side=360;
    std::vector<int> first, pieces;
    std::vector<signed char> span;   // which tunnel or bridge, per step of the line, or -1: the land asks this for every point near it
    std::vector<double> limit;   // the speed every train keeps to there, braking ahead of curves in time
    static int Index(double v) { return clamp(int((v+Edge)/Cell),0,Side-1); }
};

const Built& Make()
{
    static const Built built=[] {
        Built b;
        // A Catmull-Rom curve through the corners, cut into pieces of about a metre...
        const int n=int(sizeof(Corners)/sizeof(Corners[0]));
        std::vector<Corner> fine;
        for(int k=0;k<n;k++) {
            const Corner &a=Corners[(k+n-1)%n],&p=Corners[k],&q=Corners[(k+1)%n],&d=Corners[(k+2)%n];
            const int count=max(2,int(std::hypot(q.x-p.x,q.y-p.y)));
            for(int i=0;i<count;i++) {
                const double t=double(i)/count;
                const auto mix=[&](double e,double u,double v,double w) {
                    return .5*(2.*u+(v-e)*t+(2.*e-5.*u+4.*v-w)*t*t+(3.*u-e-3.*v+w)*t*t*t);
                };
                fine.push_back({mix(a.x,p.x,q.x,d.x),mix(a.y,p.y,q.y,d.y)});
            }
        }
        std::vector<double> run{0.};
        for(size_t i=0;i<fine.size();i++) {
            const Corner &p=fine[i],&q=fine[(i+1)%fine.size()];
            run.push_back(run.back()+std::hypot(q.x-p.x,q.y-p.y));
        }
        // ...and again into equal steps along its length.
        const double total=run.back();
        const int count=int(std::lround(total/Rail::Step));
        b.length=count*Rail::Step;
        const double scale=total/b.length;
        size_t j=0;
        for(int i=0;i<count;i++) {
            const double at=i*Rail::Step*scale;
            while(j+1<run.size() && run[j+1]<at) ++j;
            const Corner &p=fine[j%fine.size()],&q=fine[(j+1)%fine.size()];
            const double t=(at-run[j])/max(1e-9,run[j+1]-run[j]);
            b.line.push_back({p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,0.,0.,0.});
        }
        // The height: straight between the knots, rounded off over thirty metres.
        const int knots=int(sizeof(Knots)/sizeof(Knots[0]));
        const auto plain=[&](double s) {
            s=std::fmod(s,b.length); if(s<0.) s+=b.length;
            int k=0;
            while(k+1<knots && Knots[k+1].s<=s) ++k;
            const Knot &p=Knots[k],&q=k+1<knots?Knots[k+1]:Knot{b.length+Knots[0].s,Knots[0].z};
            return p.z+(q.z-p.z)*(s-p.s)/max(1e-9,q.s-p.s);
        };
        for(int i=0;i<count;i++) {
            double sum=0.;
            for(int k=-7;k<=7;k++) sum+=plain((i+k)*Rail::Step);
            b.line[i].z=sum/15.;
        }
        for(int i=0;i<count;i++) {
            RailPoint &p=b.line[i];
            const RailPoint &a=b.line[(i+count-1)%count],&q=b.line[(i+1)%count];
            p.yaw=std::atan2(q.y-a.y,q.x-a.x);
            p.grade=(q.z-a.z)/(2.*Rail::Step);
        }
        // The squares.
        std::vector<std::vector<int>> cells(size_t(Built::Side)*Built::Side);
        for(int i=0;i<count;i++) {
            const RailPoint &p=b.line[i],&q=b.line[(i+1)%count];
            const int x0=Built::Index(min(p.x,q.x)),x1=Built::Index(max(p.x,q.x)),y0=Built::Index(min(p.y,q.y)),y1=Built::Index(max(p.y,q.y));
            for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) cells[size_t(y)*Built::Side+x].push_back(i);
        }
        b.first.push_back(0);
        for(const auto& c:cells) { b.pieces.insert(b.pieces.end(),c.begin(),c.end()); b.first.push_back(int(b.pieces.size())); }
        // Tunnels and bridges.
        b.span.assign(size_t(count),-1);
        for(int k=0;k<int(sizeof(Spans)/sizeof(Spans[0]));k++)
            for(int i=int(std::ceil(Spans[k].from/Rail::Step));i*Rail::Step<=Spans[k].to && i<count;i++) b.span[size_t(i)]=(signed char)(k);
        // How fast a train may go: the curve it is in, with time to brake for the next one.
        b.limit.resize(count);
        for(int i=0;i<count;i++) {
            const double bend=abs(Turn(b.line[(i+8)%count].yaw-b.line[(i+count-8)%count].yaw));
            b.limit[i]=bend<1e-6?99.:std::sqrt(1.1*32./bend);
        }
        for(int pass=0;pass<2;pass++)
            for(int i=2*count-1;i>=0;i--) {
                double& v=b.limit[i%count];
                v=min(v,std::sqrt(b.limit[(i+1)%count]*b.limit[(i+1)%count]+2.*.55*Rail::Step));
            }
        return b;
    }();
    return built;
}
}

const std::vector<RailPoint>& RailLine() { return Make().line; }
double RailLength() { return Make().length; }

RailPoint RailAt(double s)
{
    const Built& b=Make();
    s=std::fmod(s,b.length); if(s<0.) s+=b.length;
    const int n=int(b.line.size()),i=min(n-1,int(s/Rail::Step));
    const double t=s/Rail::Step-i;
    const RailPoint &p=b.line[i],&q=b.line[(i+1)%n];
    return {p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,p.z+(q.z-p.z)*t,p.yaw+Turn(q.yaw-p.yaw)*t,p.grade+(q.grade-p.grade)*t};
}

double RailAhead(double a,double b)
{
    const double L=RailLength();
    double d=std::fmod(b-a,L);
    return d<0.?d+L:d;
}

bool RailNear(double x,double y,double within,double& s,double& side,double& z)
{
    const Built& b=Make();
    if(abs(x)>Built::Edge-within || abs(y)>Built::Edge-within) return false;
    const int n=int(b.line.size());
    double best=within*within;
    bool found=false;
    const int x0=Built::Index(x-within),x1=Built::Index(x+within),y0=Built::Index(y-within),y1=Built::Index(y+within);
    for(int cy=y0;cy<=y1;cy++) for(int cx=x0;cx<=x1;cx++) {
        const size_t c=size_t(cy)*Built::Side+cx;
        int next=0;      // the pieces of a square follow each other along the line: from one that lies far off, the ones right behind it cannot be nearer than the best so far
        for(int k=b.first[c];k<b.first[c+1];k++) {
            const int i=b.pieces[k]; if(i<next) continue;
            const RailPoint &p=b.line[i],&q=b.line[(i+1)%n];
            const double dx=q.x-p.x,dy=q.y-p.y;
            const double t=clamp(((x-p.x)*dx+(y-p.y)*dy)/(dx*dx+dy*dy),0.,1.);
            const double ex=x-p.x-dx*t,ey=y-p.y-dy*t,d=ex*ex+ey*ey;
            if(d<best) {
                best=d; found=true;
                s=(i+t)*Rail::Step;
                side=(dx*ey-dy*ex)/Rail::Step;
                z=p.z+(q.z-p.z)*t;
            } else if(d>best+400.) next=i+int((std::sqrt(d)-std::sqrt(best))/(Rail::Step*1.05));
        }
    }
    return found;
}

double RailLimit(double s)
{
    const Built& b=Make();
    const int n=int(b.limit.size());
    int i=int(std::floor(s/Rail::Step))%n; if(i<0) i+=n;
    return b.limit[i];
}

// ---- What lies along the line

const std::vector<RailSpan>& RailSpans()
{
    static const std::vector<RailSpan> spans(std::begin(Spans),std::end(Spans));
    return spans;
}

const RailSpan* RailSpanAt(double s)
{
    s=std::fmod(s,RailLength()); if(s<0.) s+=RailLength();
    // The piece of line knows it at both ends; only at the very edge of a span the two differ.
    const Built& b=Make();
    const size_t n=b.span.size(),i=min(n-1,size_t(s/Rail::Step));
    for(const size_t at:{i,(i+1)%n}) if(const int k=b.span[at];k>=0) if(const RailSpan& r=RailSpans()[size_t(k)];s>=r.from && s<=r.to) return &r;
    return nullptr;
}

const std::vector<Station>& Stations()
{
    // Each lies where it lies on the island; how far along the line that is follows from the course.
    static const std::vector<Station> list=[] {
        std::vector<Station> out;
        for(const Halt& h:Halts) {
            double s=0.,side=0.,z=0.;
            RailNear(h.x,h.y,60.,s,side,z);
            out.push_back({h.id,h.name,h.spot,s,h.side,h.look,h.wire,h.yard});
        }
        return out;
    }();
    return list;
}

int HouseOf(int station)
{
    constexpr int own=int(sizeof(plan::Gebouwen)/sizeof(plan::Gebouwen[0]));
    if(station<own) return max(0,station);
    const int look=Stations()[size_t(station)].look;
    for(int k=0;k<own && look<4;k++) if(Stations()[size_t(k)].look==look) return k;
    return min(3,own-1);                       // the wooden one of the village
}

int StationAfter(double s)
{
    int best=0; double least=1e18;
    for(int k=0;k<StationCount;k++) if(const double d=RailAhead(s,Stations()[size_t(k)].at);d<least) { least=d; best=k; }
    return best;
}

const std::vector<RailStar>& RailStars()
{
    static const std::vector<RailStar> list=[] {
        std::vector<RailStar> out;
        for(int k:{3,5,11}) {
            const Station& st=Stations()[k];
            const RailPoint r=RailAt(st.at+12.);
            const double away=st.side*(Rail::Edge+3.2);
            out.push_back({r.x-std::sin(r.yaw)*away,r.y+std::cos(r.yaw)*away,r.z+Rail::Floor+1.});
        }
        return out;
    }();
    return list;
}

double StopMark(int station) { return Stations()[clamp(station,0,StationCount-1)].at+Rail::Halfway-5.; }

const std::vector<LevelCrossing>& Crossings()
{
    // Where the roads cross, measured against the roads of the map (Tests/Rail.cpp checks them).
    static const std::vector<LevelCrossing> list=[] {
        std::vector<LevelCrossing> out;
        for(const Cross& c:Crosses) if(c.half>0. && int(out.size())<CrossingCount) {
            double s=0.,side=0.,z=0.;
            RailNear(c.x,c.y,60.,s,side,z);
            out.push_back({s,c.yaw,c.half});
        }
        return out;
    }();
    return list;
}

namespace
{
constexpr double Mouth=18.;   // the stretch inside a tunnel that is dug open and covered again
constexpr double Roof=6.8;    // the inside height of a tunnel above the rails
constexpr double Hall=16.;    // half the length of the largest station building
constexpr double Depth=12.;   // and how far it reaches back
constexpr double Shoulder=3.4; // where the slope of the ballast reaches the ground
constexpr double Vault=8.35;   // the top of the masonry over the first 18 m, above the rails
constexpr double LidWide=13.;  // how far to the side the hill over a mouth can reach
constexpr double Bare=-1.e9;

// How far inside a span: from its nearer end.
double Depthof(const RailSpan& r,double s) { return min(s-r.from,r.to-s); }
// Along the line from a to b, the short way: negative when b lies behind a.
double Between(double a,double b)
{
    const double L=RailLength(),d=RailAhead(a,b);
    return d>L*.5?d-L:d;
}
}

namespace
{
// How much of the hill lies over a tunnel again, `in` metres behind its mouth.
double Closed(double in) { return Smooth(1.5*(in-Rail::Brow)/(Mouth-Rail::Brow)); }
double Laid(double x,double y,double h,double s,double side,double z)
{
    const double a=abs(side);
    if(const RailSpan* r=RailSpanAt(s)) {
        // Under a bridge the land stays as it is, apart from the abutments at both ends. Inside a
        // tunnel the hill stays whole, apart from the mouths.
        if(r->on==Footing::Bridge && Depthof(*r,s)>12.) return h;
        if(r->on==Footing::Tunnel && Depthof(*r,s)>Mouth) return h;
    }
    const double bed=z-Rail::Bed;
    // A cutting or a bank, steeper in a cutting. A siding needs a wider bed.
    double flat=3.4;
    for(const RailSiding& r:RailSidings()) if(side*r.side>0.) {
        const double in=min(Between(r.from,s)+8.,Between(s,r.to)+16.);
        flat+=(SidingAside+.4)*Smooth(in/16.);
    }
    const double diff=h-bed;
    const double wide=clamp(abs(diff)*(diff>0.?1.05:1.6),5.,75.);
    double out=bed+diff*Smooth((a-flat)/wide);
    // The bank at the end of a bridge does not run on into the river below it.
    if(out>h && a>flat+2.) if(const double water=shape::Stream(x,y);water<1.8) out=h+(out-h)*Smooth((water-1.05)/.7);
    // The square beside a station lies almost as high as the platform.
    for(const Station& st:Stations()) {
        const double along=abs(Between(st.at,s));
        if(along>Rail::Halfway+40. || side*st.side<=0.) continue;
        const double top=z+Rail::Floor-.45,far=Rail::Edge+Rail::Width+Rail::Yard;
        const double reach=max(8.,abs(h-top)*1.3);
        const double weight=Smooth((a-Rail::Edge-.4)/4.)*(1.-Smooth((a-far)/reach))*(1.-Smooth((along-Rail::Halfway-10.)/30.));
        out+=(top-out)*weight;
    }
    // On a level crossing the road and the rails lie at one height. Where the land is higher or lower
    // the road comes to them on a gentle ramp along its own direction, about one in eleven at most.
    for(const LevelCrossing& c:Crossings()) {
        const RailPoint at=RailAt(c.at);
        const double dx=x-at.x,dy=y-at.y;
        const double u=abs(dx*std::cos(c.yaw)+dy*std::sin(c.yaw)),v=abs(dy*std::cos(c.yaw)-dx*std::sin(c.yaw));
        const double ramp=clamp(abs(h-at.z)*16.,6.,84.);     // done before RailNear() stops looking, 95 m out
        if(u>ramp+6. || v>c.half+9.) continue;
        const double road=at.z+(h-at.z)*Smooth((u-5.)/ramp);
        out+=(road-out)*(1.-Smooth((v-c.half-1.)/8.));
    }
    return out;
}
}

double RailGround(double x,double y,double h)
{
    double s=0.,side=0.,z=0.;
    if(!RailNear(x,y,95.,s,side,z)) return h;
    double out=Laid(x,y,h,s,side,z);
    // The first metres of a tunnel are dug open, no wider than the masonry over it: beside that the hill stays (what goes over it: RailLid).
    // At the head of a bridge the bank ends in a slope, not in a step.
    if(const RailSpan* r=RailSpanAt(s)) {
        const double in=Depthof(*r,s);
        if(r->on==Footing::Tunnel && in>Rail::Brow && in<=Mouth) out+=(h-out)*Closed(in)*Smooth((abs(side)-6.2)/2.2);
        if(r->on==Footing::Bridge && in<=12.) out+=(h-out)*Smooth((in-3.)/9.);
    }
    return out;
}

// The hill over the first 18 m of a tunnel, that were dug open: from the crown of the portal over the masonry up to where the land is whole
// again, and on both sides down to the land. Nothing there: Bare.
double RailLid(double x,double y,bool whole)
{
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,LidWide,s,side,zr)) return Bare;
    const RailSpan* r=RailSpanAt(s);
    if(!r || r->on!=Footing::Tunnel) return Bare;
    const double in=Depthof(*r,s),a=abs(side);
    if(in<Rail::Brow || in>Mouth) return Bare;
    const double land=shape::Land(x,y),dug=Laid(x,y,land,s,side,zr),fill=(land-dug)*Closed(in);
    const double h=max(dug+fill-.12*max(0.,a-8.6),zr+Vault-2.2*max(0.,a-6.7));      // the masonry is never bare
    return whole || h>dug+fill*Smooth((a-6.2)/2.2)+.05?h:Bare;
}

// How far below the ground over a tunnel he still counts as on it. Low beside the vault that ground is as steep as a wall: there the upper wheels
// of a car that slides down along it must not find themselves on top of it at once.
static double Within(double up) { return up<Roof-.6?.45:.9; }

double RailFloor(double x,double y,double z,double floor)
{
    floor=shape::Below(x,y,z,floor);      // caves and road tunnels
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,LidWide,s,side,zr)) return floor;
    const double a=abs(side);
    const RailSpan* r=RailSpanAt(s);
    // Beside the vault the ground over it counts at every height: below the crown he used to sink through it, and walked on inside the hill.
    double lid=Bare;
    if(r && r->on==Footing::Tunnel && Depthof(*r,s)<=Mouth && (a>=Rail::Bore || z>=zr+Roof-.6)) if(lid=RailLid(x,y);lid>Bare && (a<Rail::Bore || z>lid-Within(z-zr))) return max(floor,lid);
    if(a>Rail::Edge+Rail::Width+1.) return floor;
    const auto Platforms=[&] {
        for(const Station& st:Stations()) {
            if(side*st.side<=0. || a<Rail::Edge || a>Rail::Edge+Rail::Width || abs(Between(st.at,s))>Rail::Halfway) continue;
            const double top=zr+Rail::Floor;
            if(z>top-.6) floor=max(floor,top);
        }
    };
    if(r && r->on==Footing::Tunnel && z>zr-3.) {
        if(a<Rail::Bore) {
            // The floor of the tunnel, or on top of the vault where the hill was dug open for its mouth.
            if(z<zr+Roof-.6) return zr-Rail::Ballast;
            return z<zr+Roof+9.?max(floor,zr+Roof):floor;
        }
        // Beside it: on the land, or inside the hill, and that is its wall.
        return z>=min(floor,zr+Roof)-.6 || z>=zr+Roof?floor:max(floor,max(lid,zr+Roof+1.));
    }
    if(r && r->on==Footing::Bridge) {
        if(a<Rail::Deck && z>zr-1.8) floor=max(floor,zr-Rail::Ballast);
        Platforms();                           // a station up in the air
        return floor;
    }
    // The bed has sloping shoulders, so he gets onto the rails and off them again anywhere.
    double off=a;
    for(const RailSiding& v:RailSidings()) if(side*v.side>0. && Between(v.from,s)>0. && Between(s,v.to)>0.) off=min(off,abs(a-SidingOut(v,s)));
    if(off<Shoulder && z>zr-1.6) floor=max(floor,zr-Rail::Ballast-max(0.,off-Rail::Track)*.5);
    Platforms();
    return floor;
}

bool RailSolid(double x,double y,double z,double radius)
{
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,Rail::Edge+Rail::Width+2.+Depth+radius,s,side,zr) || z>zr+16. || z<zr-3.) return false;
    const double a=abs(side);
    const RailSpan* r=RailSpanAt(s);
    if(r && r->on==Footing::Bridge && z<zr+1.2 && z>zr-1.5) {
        // The railing. At a station up in the air it runs round the platform instead.
        const double far=Rail::Edge+Rail::Width;
        bool here=false,end=false,joined=false;                          // joined: the deck begins here (IslandRailLucht.cpp)
        for(int k=0;k<StationCount;k++) if(const Station& st=Stations()[size_t(k)];side*st.side>0.) {
            const double along=abs(Between(st.at,s));
            here|=along<Rail::Halfway; end|=abs(along-Rail::Halfway)<radius+.2;
            if(double half=0.;along<Rail::Halfway && RailDeckReach(k,half)>=0) joined|=along<half-.1;
        }
        if(end && a+radius>Rail::Deck && a-radius<far) return true;
        const double rail=here?far:Rail::Deck;
        if(!joined && (here || Depthof(*r,s)>2.) && a+radius>rail-.1 && a-radius<rail+.4) return true;
    }
    // The walls of a tunnel. What drives there runs along them like along a house.
    if(r && r->on==Footing::Tunnel && z<zr+Roof-.6 && z>zr-1.5) {
        const double body=min(radius,radius<.5?.3:1.);
        if(a+body>Rail::Bore && a-body<Rail::Bore+.5) return true;
    }
    // Behind the face of a portal, beside the gallery, the hill is whole: nobody walks in under it.
    if(r && r->on==Footing::Tunnel && a>Rail::Bore+.4 && a<LidWide && Depthof(*r,s)<=Mouth) if(const double lid=RailLid(x,y);lid>Bare && z<lid-Within(z-zr)) return true;
    // The wagons on a siding, and the buffer stop behind them.
    for(const RailSiding& v:RailSidings()) if(side*v.side>0. && z<zr+3.6 && z>zr-1.5) {
        if(abs(a-SidingAside)<Rail::Body+radius && abs(Between(v.to+1.2,s))<1.6+radius) return true;
        for(int n=0;n<v.count;n++) if(abs(a-SidingAside)<1.5+radius && abs(Between(SidingWagon(v,n),s))<7.2+radius) return true;
    }
    for(int k=0;k<StationCount;k++) {
        const Station& st=Stations()[k];
        const double along=Between(st.at,s)*st.side,away=side*st.side-(Rail::Edge+Rail::Width+2.);      // in the axes of its model
        if(abs(along)>Rail::Halfway+4.) continue;
        for(const plan::Paal& p:plan::Gebouwen[HouseOf(k)].posts) if(std::hypot(along-p.x,away-p.y)<p.r+radius && z<zr+4.5 && z>zr-1.5) return true;
        if(side*st.side<=0.) continue;
        // From the track the platform is a wall. He jumps onto it, and nobody gets in below it.
        const double body=min(radius,1.);
        if(abs(Between(st.at,s))<Rail::Halfway+body && a+body>Rail::Edge+.02 && a-body<Rail::Edge+Rail::Width && z<=zr+Rail::Floor-.6 && z>zr-2.5) return true;
        const plan::Gebouw& b=plan::Gebouwen[HouseOf(k)];
        if(abs(along)<b.half+radius && away+radius>.1 && away-radius<b.depth && z<zr+12. && z>zr-2.) return true;
    }
    return false;
}

bool RailKeep(double x,double y)
{
    double s=0.,side=0.,z=0.;
    if(!RailNear(x,y,40.,s,side,z)) return false;
    if(abs(side)<13.) return true;
    for(const Station& st:Stations())
        if(side*st.side>0. && abs(Between(st.at,s))<Rail::Halfway+16.) return true;
    for(const LevelCrossing& c:Crossings()) if(abs(Between(c.at,s))<30.) return true;
    return false;
}

double UnderPlatform(double x,double y,double z)
{
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,Rail::Edge+Rail::Width,s,side,zr) || z>zr+Rail::Floor-.6 || z<zr-2.5) return 0.;
    for(const Station& st:Stations())
        if(side*st.side>0. && abs(Between(st.at,s))<Rail::Halfway) return max(0.,min(abs(side)-Rail::Edge,Rail::Edge+Rail::Width-abs(side)));
    return 0.;
}

double TunnelTop(double x,double y)
{
    double vault; if(shape::Vault(x,y,vault)) return vault;
    double s=0.,side=0.,zr=0.;
    return RailNear(x,y,Rail::Bore+1.,s,side,zr)?zr+Roof-.7:1.e9;
}

bool InTunnel(double x,double y,double z)
{
    double vault; if(shape::Roofed(x,y,z,vault)) return true;
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,Rail::Bore+1.,s,side,zr)) return false;
    const RailSpan* r=RailSpanAt(s);
    return r && r->on==Footing::Tunnel && z<zr+Roof && z>zr-3.;
}

int StationNear(double x,double y,double z,double reach)
{
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,Rail::Edge+Rail::Width+reach,s,side,zr)) return -1;
    if(abs(z-(zr+Rail::Floor))>1.6) return -1;
    for(int k=0;k<StationCount;k++) {
        const Station& st=Stations()[k];
        if(side*st.side>=Rail::Edge-.4 && abs(side)<=Rail::Edge+Rail::Width+reach && abs(Between(st.at,s))<=Rail::Halfway+reach) return k;
    }
    return -1;
}

// ---- The trains

Railway::Railway()
{
    owner.fill(-1);
    // Spread evenly round the islands; the first comes in where he lives soon after he wakes up.
    const Train::Look looks[TrainLooks]={Train::Express,Train::Steam,Train::Panorama,Train::Freight};
    int home=0; for(int k=0;k<StationCount;k++) if(!std::strcmp(Stations()[size_t(k)].id,"mijnhuis")) home=k;
    for(int i=0;i<TrainCount;i++) {
        Train& t=trains[size_t(i)];
        t.look=looks[i%TrainLooks];
        t.livery=i/TrainLooks%2;
        t.cars=t.look!=Train::Freight?3:t.livery?7:9;
        t.s=std::fmod(Stations()[size_t(home)].at-900.+RailLength()*(1.+double(i)/TrainCount),RailLength());
        // Not over a road or right before one: the barriers still have to come down there.
        for(bool clear=false;!clear;) {
            clear=true;
            for(const LevelCrossing& c:Crossings()) if(RailAhead(c.at,t.s)<t.Length()+30. || RailAhead(t.s,c.at)<240.) { t.s=std::fmod(c.at-250.+RailLength(),RailLength()); clear=false; }
        }
    }
}

Pose Railway::CarPose(int train,int car) const
{
    const Train& t=trains[size_t(clamp(train,0,TrainCount-1))];
    const double middle=t.Middle(car),half=(car==0?t.Engine():t.Car())*.5-2.5;
    const RailPoint a=RailAt(middle+half),b=RailAt(middle-half);
    Pose p;
    p.x=(a.x+b.x)*.5; p.y=(a.y+b.y)*.5; p.z=(a.z+b.z)*.5;
    p.yaw=std::atan2(a.y-b.y,a.x-b.x);
    p.pitch=std::atan2(a.z-b.z,std::hypot(a.x-b.x,a.y-b.y));
    p.speed=t.speed;
    return p;
}

Pose Railway::Seat() const
{
    if(aboard<0) return {};
    const Train& t=trains[aboard];
    const RailPoint r=RailAt(t.s-seat);
    Pose p;
    p.x=r.x; p.y=r.y; p.z=r.z+Rail::Floor; p.yaw=Turn(r.yaw+look); p.speed=t.speed;
    return p;
}

void Railway::Carry(Game& g) const
{
    Pose& p=g.fleet[Foot];
    const double was=p.yaw;
    p=Seat();
    if(cab || mate) p.yaw=was;
    p.speed=0.; p.vz=0.;
    g.airborne=g.chute=g.skydive=false;
}

int Railway::Boardable(const Game& g,bool& front) const
{
    front=false;
    if(g.active!=Foot || g.airborne || g.Swimming() || aboard>=0) return -1;
    const Pose& p=g.fleet[Foot];
    const int k=StationNear(p.x,p.y,p.z,1.5);
    if(k<0) return -1;
    double s=0.,side=0.,zr=0.;
    if(!RailNear(p.x,p.y,Rail::Edge+4.,s,side,zr) || abs(side)>Rail::Edge+3.2) return -1;
    for(int i=0;i<TrainCount;i++) {
        const Train& t=trains[i];
        if(t.stop!=k || (t.driven && Driver(i)<0)) continue;                           // where a friend drives there is room beside him
        const double behind=RailAhead(s,t.s);   // how far the front of the engine is ahead of him
        if(behind>t.Length()+1.5 && behind<RailLength()-4.) continue;
        front=behind<t.Engine()+2. || behind>RailLength()-4.;
        if(!front && !t.Passengers()) continue;
        return i;
    }
    return -1;
}

void Railway::Board(Game& g)
{
    bool front=false;
    const int i=Boardable(g,front);
    if(i<0) return;
    Train& t=trains[i];
    double s=0.,side=0.,zr=0.;
    RailNear(g.fleet[Foot].x,g.fleet[Foot].y,Rail::Edge+4.,s,side,zr);
    aboard=i; cab=front; mate=false; leaving=false; look=0.;
    if(cab && Driver(i)>=0) { cab=false; mate=true; seat=t.Cab(); events|=Cab|Boarded; next=t.stop; g.sound=Cue::Aboard; Carry(g); return; }
    seat=cab?t.Cab():clamp(RailAhead(s,t.s),t.Engine()+1.5,t.Length()-1.5);
    if(cab) { t.driven=true; t.dwell=0.; events|=Cab; }
    else t.dwell=max(t.dwell,5.);
    events|=Boarded;
    next=t.stop;
    g.sound=Cue::Aboard;
    Carry(g);
}

void Railway::Drop(Game& g)
{
    if(aboard<0) return;
    Train& t=trains[aboard];
    // Onto the nearest platform, whichever way it lies.
    int best=0; double nearest=1e18;
    const double here=t.s-seat;
    for(int k=0;k<StationCount;k++) {
        const double d=abs(Between(here,Stations()[k].at));
        if(d<nearest) { nearest=d; best=k; }
    }
    const Station& st=Stations()[best];
    const double along=st.at+clamp(Between(st.at,here),-Rail::Halfway+8.,Rail::Halfway-8.);
    const RailPoint r=RailAt(along);
    const double out=st.side*(Rail::Edge+2.2);
    Pose p;
    p.x=r.x-std::sin(r.yaw)*out; p.y=r.y+std::cos(r.yaw)*out; p.z=r.z+Rail::Floor;
    p.yaw=Turn(r.yaw+st.side*Pi*.5);
    g.fleet[Foot]=p;
    t.driven=false;
    aboard=-1; cab=mate=false; leaving=false;
    lastStop=best; wait=45.;
    events|=Left;
    g.sound=Cue::Switch;
}

void Railway::Off()
{
    if(aboard>=0) trains[aboard].driven=false;
    aboard=-1; cab=mate=false; leaving=false;
}

void Railway::Leave(Game& g)
{
    if(aboard<0) return;
    Train& t=trains[aboard];
    if(!cab && !mate && Driver(aboard)<0 && seat<t.Engine()+3.5 && t.stop>=0) {
        // At the very front of the first carriage: into the cab.
        cab=true; seat=t.Cab(); t.driven=true; t.dwell=0.; leaving=false;
        events|=Cab; g.sound=Cue::Switch;
        return;
    }
    const int k=t.stop>=0?t.stop:(t.speed<.3?StationNear(Seat().x,Seat().y,Seat().z,1.):-1);
    if(k>=0) {
        // Out through the nearest door, onto the platform.
        const Station& st=Stations()[k];
        const double along=st.at+clamp(Between(st.at,t.s-seat),-Rail::Halfway+2.,Rail::Halfway-2.);
        const RailPoint r=RailAt(along);
        const double out=st.side*(Rail::Edge+1.6);
        Pose p;
        p.x=r.x-std::sin(r.yaw)*out; p.y=r.y+std::cos(r.yaw)*out; p.z=r.z+Rail::Floor;
        p.yaw=Turn(r.yaw+st.side*Pi*.5);
        g.fleet[Foot]=p;
        if(cab) { t.driven=false; t.dwell=max(t.dwell,4.); }
        aboard=-1; cab=mate=false; leaving=false;
        lastStop=k; wait=45.;   // the train he just left does not wait for him again
        events|=Left; g.sound=Cue::Switch;
        return;
    }
    if(t.speed<.3 && Alight(g)) return;
    // On the move: the train brakes for him and halts at the first place where he can stand, or at a station when that comes sooner.
    if(!leaving) asking=0.;
    leaving=true;
    if(cab) t.driven=false;
    if(t.down==-1.) t.off=seat;
    if(g.words.on && (Theirs(aboard) || !g.words.Leads())) g.words.Tell(Topic::Spoor,Bag().Byte(uint32_t(Deed::Off)).Byte(uint32_t(aboard)).Byte(uint32_t(clamp(seat,0.,250.))).bytes);
    events|=Missed;
    g.notice=2.;
}

bool Railway::Beside(const Game& g,double s,bool wide,Pose& p) const
{
    const RailPoint r=RailAt(s); Pose inside; inside.x=r.x; inside.y=r.y; inside.z=r.z+Rail::Floor;
    if(wide) {
        // Not in the dark of a tunnel, not on a bridge, not on a road, and with land beside it that he can walk on.
        if(RailSpanAt(s)) return false;
        for(const LevelCrossing& c:Crossings()) if(min(RailAhead(s,c.at),RailAhead(c.at,s))<c.half+9.) return false;
    }
    for(double out:{Rail::Body+1.3,-(Rail::Body+1.3),Rail::Body+.9,-(Rail::Body+.9)}) {
        const double nx=-std::sin(r.yaw),ny=std::cos(r.yaw);
        p.x=r.x+nx*out; p.y=r.y+ny*out;
        p.z=g.Floor(p.x,p.y,r.z+1.);
        if(p.z<r.z-2.5 || p.z>r.z+1.5 || p.z<.3) continue;
        if(g.Hits(inside,p.x,p.y,p.z,.45,true)) continue;
        if(wide) {
            double was=p.z; bool fine=true;
            for(double on=3.;on<=12. && fine;on+=3.) {
                const double far=out+(out>0.?on:-on),z=Terrain(r.x+nx*far,r.y+ny*far);
                fine=z>.6 && abs(z-was)<1.9; was=z;
            }
            if(!fine) continue;
        }
        p.yaw=Turn(r.yaw+(out>0.?.5:-.5)*Pi);
        return true;
    }
    return false;
}

bool Railway::Alight(Game& g)
{
    Pose p;
    if(aboard<0 || !Beside(g,trains[aboard].s-seat,false,p)) return false;
    g.fleet[Foot]=p;
    if(cab) trains[aboard].driven=false;
    if(!Theirs(aboard)) trains[aboard].rest=max(trains[aboard].rest,4.);
    aboard=-1; cab=mate=false; leaving=false;
    events|=Left; g.sound=Cue::Switch;
    return true;
}

double Railway::Halt(const Game& g,const Train& t,double behind) const
{
    // A station counts when it still stops in time there; a place beside the track when it is really nearer.
    const double L=RailLength(),quick=t.speed*t.speed/3.6+4.,soft=t.speed*t.speed/1.6-3.;
    double station=L;
    for(int k=0;k<StationCount;k++) if(const double d=RailAhead(t.s,StopMark(k));d>=soft && d<L-30.) station=min(station,d);
    const double worth=max(120.,t.speed*12.);
    Pose p;
    for(double d=quick;d<station-worth;d+=6.) if(Beside(g,t.s+d-behind,true,p)) return std::fmod(t.s+d,L);
    return -2.;
}

double Railway::Limit(const Game& g,const Train& t,int index,double& obstacle) const
{
    double v=t.Top()+5.*t.Hot();
    for(double b=0.;b<=t.Length();b+=8.) v=min(v,RailLimit(t.s-b));
    // The train in front, and room enough behind it.
    double gap=1e18; int ahead=-1;
    for(int j=0;j<TrainCount;j++) if(j!=index) {
        const double d=RailAhead(t.s,trains[j].s);
        if(d>0. && d<gap) { gap=d; ahead=j; }
    }
    if(ahead>=0) {
        const Train& a=trains[ahead];
        const double room=RailAhead(t.s,a.s-a.Length())-Spacing;
        v=room>0.?min(v,std::sqrt(2.*.8*room)+a.speed*.9):min(v,a.speed*.5);
    }
    // Him, or his ride, on the track in front.
    obstacle=1e18;
    if(aboard!=index) {
        const Pose& p=g.Player();
        double s=0.,side=0.,zr=0.;
        const double half=g.active==Foot?.35:g.Ride().width*.5;
        if(RailNear(p.x,p.y,Rail::Body+half+.4,s,side,zr) && abs(p.z-zr)<4. &&
           (p.z<zr+Rail::Floor-.3 || abs(side)<Rail::Edge)) {
            const double d=RailAhead(t.s,s);
            if(d<420.) obstacle=d;
        }
    }
    // And his friends, wherever they walk or drive.
    if(g.words.on) for(size_t i=0;i<friends.size();i++) {
        const auto& f=g.company.all[i]; double s=0.,side=0.,zr=0.;
        if(!f.here || friends[i].train>=0) continue;
        if(RailNear(f.x,f.y,Rail::Body+f.width*.5+.4,s,side,zr) && abs(f.z-zr)<4. && (f.z<zr+Rail::Floor-.3 || abs(side)<Rail::Edge)) { const double d=RailAhead(t.s,s); if(d<420.) obstacle=min(obstacle,d); }
    }
    if(obstacle<1e17) v=min(v,std::sqrt(2.*2.2*max(0.,obstacle-16.)));
    return v;
}

void Railway::Guard(Game& g,Train& t,int index)
{
    if(aboard==index) return;
    Pose& p=g.fleet[g.active];
    double s=0.,side=0.,zr=0.;
    const bool foot=g.active==Foot;
    const double half=foot?.3:g.Ride().width*.5;
    if(!RailNear(p.x,p.y,Rail::Body+half+.2,s,side,zr) || abs(p.z-zr)>(foot?2.6:3.5) || p.z>zr+Rail::Floor+3.) return;
    if(abs(side)>Rail::Body+half+.1) return;
    const double into=RailAhead(s,t.s+1.5);
    if(into>t.Length()+3.) return;
    // People are never hit: he hops aside, and a car is pushed off, both towards the roomier side.
    const RailPoint r=RailAt(s);
    double way=side>=0.?1.:-1.;
    const double test=Rail::Body+half+1.;
    const auto ground=[&](double w) { const double x=r.x-std::sin(r.yaw)*w*test,y=r.y+std::cos(r.yaw)*w*test; return g.Floor(x,y,zr+2.); };
    if(abs(ground(way)-zr)>2.5 && abs(ground(-way)-zr)<=2.5) way=-way;
    const double out=way*(Rail::Body+half+.7);
    p.x=r.x-std::sin(r.yaw)*out; p.y=r.y+std::cos(r.yaw)*out;
    p.z=max(p.z,g.Floor(p.x,p.y,zr+2.));
    if(foot) { p.vz=4.2; p.speed=0.; g.airborne=true; events|=Hopped; g.sound=Cue::Lift; }
    else {
        p.vz=5.5; g.airborne=true;
        g.crash.kickX=-std::sin(r.yaw)*way*5.; g.crash.kickY=std::cos(r.yaw)*way*5.;
        events|=Tossed; g.sound=Cue::Thud;
    }
    ++t.horns;
}

void Railway::Hurry(Game& g,double dt)
{
    const Pose& p=g.Player();
    const int k=aboard<0 && g.active==Foot?StationNear(p.x,p.y,p.z,2.):-1;
    if(k<0) { wait=0.; lastStop=-1; return; }
    if(k!=lastStop) { wait=0.; lastStop=k; }
    wait+=dt;
    // A train that already stands here waits for him a little.
    for(Train& t:trains) if(t.stop==k && !t.driven && t.Passengers() && wait<45. && (wish<0 || &t==&trains[size_t(wish)])) t.dwell=max(t.dwell,2.5);
    if(wish>=0 || wait<3. || std::fmod(wait-3.,2.)>dt*1.5) return;
    // Soon after he steps onto the platform, and every two seconds after that until it works: the nearest
    // train with carriages is fetched closer while nobody sees it.
    const double mark=StopMark(k);
    int best=-1; double nearest=1e18;
    for(int i=0;i<TrainCount;i++) {
        const Train& t=trains[i];
        if(!t.Passengers() || t.driven || i==aboard) continue;
        const double d=t.stop==k?0.:RailAhead(t.s,mark);
        if(d<nearest) { nearest=d; best=i; }
    }
    // As if he had pulled the lever for it, only nobody touched it: Bring() does the rest.
    if(best>=0 && nearest>=700.) Ask(g,best,k);
}

void Railway::Gates(double dt)
{
    const auto& list=Crossings();
    for(int c=0;c<int(list.size());c++) {
        bool close=false;
        for(const Train& t:trains) {
            const double ahead=RailAhead(t.s,list[c].at),past=RailAhead(list[c].at,t.s);
            const bool going=t.stop<0 || t.dwell<9.;
            if((ahead<max(160.,t.speed*21.) && going) || past<t.Length()+list[c].half+4.) close=true;
        }
        shut[c]=close;
        barrier[c]=Approach(barrier[c],close?1.:0.,dt/(close?6.:4.5));
    }
}

void Railway::Drive(Game& g,Train& t,int index,const Control& c,double dt)
{
    double obstacle=0.;
    const double allowed=Limit(g,t,index,obstacle);
    const double before=t.speed;
    if(t.dwell>0.) { t.dwell-=dt; t.speed=0.; t.braking=true; return; }
    t.off=t.down=-1.; t.rest=0.;                                      // whoever drives halts where he likes
    const double gas=clamp(c.go,0.,1.),brake=clamp(c.brake,0.,1.);
    double speed=t.speed+dt*(gas*(t.look==Train::Express?.9:.65+.55*t.Hot())-brake*1.5-.04);
    speed=clamp(speed,0.,t.Top()+5.*t.Hot());
    // The train watches out for itself: never faster than the line, the train in front or him allow.
    if(speed>allowed) speed=Approach(t.speed,allowed,dt*(obstacle<1e17?3.5:1.6));
    t.speed=max(0.,speed);
    t.braking=brake>.05 || t.speed<before-dt*.3;
    if(t.speed>.05) t.stop=-1;
    if(before>.05 && t.speed<=.05) {
        // Came to rest: beside a platform?
        t.speed=0.;
        for(int k=0;k<StationCount;k++) {
            const Station& st=Stations()[k];
            const double nose=Between(st.at,t.s),tail=nose-t.Length();
            if(nose<-Rail::Halfway || nose>Rail::Halfway+8. || tail<-Rail::Halfway-6.) continue;
            t.stop=k; t.dwell=7.;
            ++rides; next=k;
            events|=Arrived;
            if(nose>Rail::Halfway-22. && nose<=Rail::Halfway+2. && cheerLock<=0.) { ++good; events|=NiceStop; cheerLock=20.; }
            break;
        }
    }
}

double Railway::Doors(int train) const
{
    const Train& t=trains[size_t(clamp(train,0,TrainCount-1))];
    if(!t.Passengers() || t.stop<0 || t.speed>.02) return 0.;
    // They stand open from a moment after the train stopped until just before it leaves.
    return clamp(min((t.stood-.5)/1.3,(t.dwell-.4)/1.3),0.,1.);
}

void Railway::Step(Game& g,const Control& c,double dt)
{
    rope=max(0.,rope-dt);
    for(Train& t:trains) { t.fire=max(.35,t.fire-dt/26.); t.stood=t.speed<.02 && t.stop>=0?t.stood+dt:0.; }
    cheerLock=max(0.,cheerLock-dt);
    // Anything that puts him somewhere else also takes him out of the train.
    if(aboard>=0 && g.active!=Foot) { trains[aboard].driven=false; aboard=-1; cab=mate=false; leaving=false; }
    Together(g,dt);
    Hurry(g,dt);
    Bring(g,dt);
    const double L=RailLength();
    for(int i=0;i<TrainCount;i++) {
        Train& t=trains[i];
        if(Follows(g,t,i,dt)) { Guard(g,t,i); continue; }
        if(t.driven && !(aboard==i && cab && !leaving)) t.driven=false;
        const double was=t.s;
        if(t.driven) Drive(g,t,i,c,dt);
        else {
            double obstacle=0.;
            double allowed=Limit(g,t,i,obstacle);
            if(t.stop>=0) {
                t.dwell-=dt;
                t.speed=0.;
                if(t.dwell<=0. && allowed>2.) {
                    t.stop=-1;
                    if(aboard==i) events|=Departing;
                }
            } else if(t.rest>0.) { t.rest-=dt; t.speed=0.; t.braking=true; }
            else {
                // Somebody wants to get out: it halts for him at the first good place.
                if(t.off>=0.) { t.down=Halt(g,t,t.off); t.off=-1.; }
                const double place=t.down>=0.?RailAhead(t.s,t.down):1e18;
                // The next station where this train stops.
                int k=-1; double d=1e18;
                for(int j=0;j<StationCount;j++) {
                    if(t.look==Train::Freight && !Works(j) && t.down!=-2.) continue;   // the goods train only stops where there is work, or for who wants to get out
                    const double ahead=RailAhead(t.s,StopMark(j));
                    if(ahead>.05 && ahead<L-30. && ahead<d) { d=ahead; k=j; }
                }
                if(k>=0) {
                    allowed=min(allowed,std::sqrt(2.*.8*max(0.,d-.2)));
                    if(aboard==i && d<600. && next!=k) { next=k; events|=Arriving; }
                    if(d<1.4 && t.speed<2.) {
                        t.s+=d; t.speed=0.; t.stop=k; t.down=-1.;
                        t.dwell=t.look==Train::Freight?24.:15.;
                        if(aboard==i) {
                            ++rides; events|=Arrived;
                            if(leaving) Leave(g);
                        }
                    }
                }
                if(place<RailLength()*.5) {
                    allowed=min(allowed,std::sqrt(2.*1.8*max(0.,place-.2)));
                    if(place<1.4 && t.speed<2.) { t.s+=place; t.speed=0.; t.down=-1.; t.rest=5.; if(aboard==i && leaving) Leave(g); }
                } else if(t.down>=0.) { t.down=-1.; if(aboard==i && leaving) t.off=seat; }
                if(t.stop<0 && t.rest<=0.) {
                    const double before=t.speed;
                    const double up=t.look==Train::Express?.7:.5;
                    t.speed=t.speed<allowed?min(allowed,t.speed+up*dt):Approach(t.speed,allowed,dt*(obstacle<1e17?3.5:t.down>=0.?2.2:1.2));
                    t.braking=t.speed<before-dt*.2;
                    if(obstacle<300. && t.held<=0.) ++t.horns;       // he stands on the track: one blast
                    t.held=obstacle<300.?t.held+dt:0.;
                }
            }
            // A horn before every level crossing.
            for(const LevelCrossing& lc:Crossings()) {
                const double a=RailAhead(t.s,lc.at);
                if(a<260. && a>=260.-t.speed*dt-1e-9 && t.speed>3.) { if(t.look==Train::Steam) ++t.whistles; else ++t.horns; }
            }
        }
        t.s=std::fmod(t.s+t.speed*dt,L);
        // Never into the one in front: two trains always keep some room between them.
        for(int j=0;j<TrainCount;j++) if(j!=i) {
            const Train& o=trains[j];
            const double room=RailAhead(t.s,o.s-o.Length());
            if(RailAhead(t.s,o.s)<RailAhead(t.s,o.s-o.Length())) continue;   // it is not in front of this one
            if(room<25. || room>L-o.Length()-40.) { t.s=std::fmod(was,L); t.speed=min(t.speed,o.speed); }
        }
        Guard(g,t,i);
    }
    if(aboard>=0 && leaving) {
        // It stands for something else (a train in front, somebody on the track): then here. And a friend who just drives on cannot keep him.
        asking+=dt; const Train& t=trains[size_t(aboard)]; Pose p;
        if(t.stop<0 && ((t.speed<.3 && asking>1.) || (Theirs(aboard) && asking>20. && Beside(g,t.s-seat,true,p)))) Alight(g);
    }
    // His parked rides on the track are pushed off before a train gets there.
    for(int v=1;v<VehicleCount;v++) {
        if(!g.present[v] || v==int(g.active)) continue;
        Pose& q=g.fleet[v];
        double s=0.,side=0.,zr=0.;
        if(!RailNear(q.x,q.y,Rail::Body+1.4,s,side,zr) || abs(q.z-zr)>2.5) continue;
        for(const Train& t:trains) {
            if(RailAhead(t.s,s)>90.) continue;
            const RailPoint r=RailAt(s);
            const double out=(side>=0.?1.:-1.)*(Rail::Body+5.);
            Pose aside=q;
            aside.x=r.x-std::sin(r.yaw)*out; aside.y=r.y+std::cos(r.yaw)*out;
            q=g.Place(g.KindOf(Vehicle(v)),aside,g.Ride(Vehicle(v)).length);
            events|=Tossed;
            break;
        }
    }
    Gates(dt);
    Gold(dt);
    hef.Step(g,dt);
    if(aboard>=0) {
        Train& t=trains[aboard];
        if(cab || mate) {
            // One key makes the voice of the engine: the horn, or whistle, steam and bell together. The other throws coal on the fire.
            const bool steam=t.look==Train::Steam;
            if(c.horn) { Hand(g,steam?Deed::Whistle:Deed::Horn); events|=Horn; }
            if(c.jump) Hand(g,steam?Deed::Coal:Deed::Bell);
        } else {
            // The rope along the ceiling: he pulls it and the engine answers.
            if(c.horn && rope<=0.) { rope=2.2; Hand(g,t.look==Train::Steam?Deed::Whistle:Deed::Horn); if(t.look!=Train::Steam) Hand(g,Deed::Bell); events|=Horn; }
            // He walks along the aisle, the way he pushes the stick.
            const double forward=clamp(c.go,0.,1.)-clamp(c.brake,0.,1.),steer=clamp(c.steer,-1.,1.);
            const double move=min(1.,std::hypot(forward,steer));
            if(move>.1) {
                const double dir=c.viewYaw+std::atan2(steer,forward),along=std::cos(Turn(dir-RailAt(t.s-seat).yaw))*move;
                seat=clamp(seat-along*2.8*dt,t.Engine()+1.2,t.Length()-1.2);
                if(abs(along)>.2) look=along>0.?0.:Pi;
            }
        }
        Carry(g);
    }
}

bool Railway::Solid(double x,double y,double z,double radius) const
{
    if(RailSolid(x,y,z,radius)) return true;
    double s=0.,side=0.,zr=0.;
    if(!RailNear(x,y,Rail::Body+radius,s,side,zr) || z>zr+4.5 || z<zr-1.5) return false;
    for(int i=0;i<TrainCount;i++) {
        if(i==aboard) continue;
        const Train& t=trains[i];
        if(RailAhead(s,t.s)<t.Length()+radius) return true;
    }
    return false;
}
}
#undef hypot
