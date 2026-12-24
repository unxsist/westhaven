// From a scribble to a line that can be ridden. See IslandPotlood.h.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"

namespace island
{
namespace pen
{
namespace
{
constexpr double Pull=9.81,Whole=6.283185307179586,Half=Whole*.5;
constexpr double Never=1.e9;
double Held(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Turned(double a) { while(a>Half) a-=Whole; while(a<-Half) a+=Whole; return a; }
double Soft(double t) { t=Held(t,0.,1.); return t*t*(3.-2.*t); }

// Softens a row of numbers; the ends stay where they are.
void Blur(std::vector<double>& row,int reach,int times)
{
    const int n=int(row.size());
    std::vector<double> sums(size_t(n)+1),was;
    for(int k=0;k<times;k++) {
        sums[0]=0.;
        for(int i=0;i<n;i++) sums[size_t(i)+1]=sums[size_t(i)]+row[size_t(i)];
        was=row;
        for(int i=0;i<n;i++) { const int w=std::min({reach,i,n-1-i}); row[size_t(i)]=w<1?was[size_t(i)]:(sums[size_t(i+w)+1]-sums[size_t(i-w)])/(2*w+1); }
    }
}

const Spec Specs[Sorts]={
    //  id       heart half above below radius hill dale  up   down bank  least most start grip clear cars gap seats loops
    {"baan",     1.0, 1.35,1.4, .9, 13.,  12., 15., 1.7, 2.6, 1.15, 6.5, 31., 9.,  5.,  1.0, 4, 2.75, 2, true},
    {"weg",      0.,  3.7, 3.8, .7, 16.,  26., 22., .38, .42, .14,  7.,  22., 9.,  5.,  .07, 1, 6.,   2, false},
    {"glijbaan", .62, 1.35,1.6, .75,9.,   13., 11., .30, 1.2, .95,  5.5, 18., 5.,  6.,  .85, 2, 3.4,  1, true},
    {"mijn",     1.05,1.2, 1.3, .6, 9.,   9.,  10., .75, 1.4, .42,  5.5, 21., 7.,  5.,  .5,  3, 2.5,  2, true},
    {"regenboog",0.,  3.2, 3.4, .5, 14.,  18., 18., .55, .6,  .10,  6.,  17., 7.,  5.,  .12, 1, 3.,   2, false},
    {"kabel",    0.,  .9,  1.7, 1.4,24.,  50., 34., .35, .95, .30,  6.,  19., 6.,  5.,  2.4, 3, 7.,   1, false},
    {"lampen",   0.,  .4,  .5,  .4, 4.,   6.,  6.,  1.3, 1.3, 0.,   6.,  12., 6.,  5.,  3.3, 0, 3.,   0, false},
    {"rivier",   .62, 3.5, 1.6, .85,12.,  14., 12., .34, 1.0, .10,  3.4, 13., 4.,  6.,  .34, 2, 3.6,  1, false},
    {"heuvel",   0.,  3.,  1.,  0., 9.,   10., 10., .7,  .7,  0.,   6.,  12., 6.,  5.,  5.5, 0, 3.,   0, false},
};

struct Dot { double x,y,z; int raw; bool air; double lx=0.,ly=0.; };                // the drawing, a metre apart
struct Mark { double u,r; };                                    // a looping there
struct Step { double x,y,yaw,bend,u,sx,sy; int loop=-1; };      // the plan. loop: between this one and the next
struct Ring { double r,ahead,aside; };                          // of a looping: how big, and how far beside and before its beginning it ends

// A looping. The bend grows and shrinks like half a wave, so it is a drop and not a circle, and nobody's neck snaps.
double RingLong(double r) { return std::round(Held(r,6.4,11.)*Half*Half); }
void RingShape(double length,int n,double first,std::vector<double>& a,std::vector<double>& b,std::vector<double>& p,std::vector<double>& q)
{
    a.assign(size_t(n)+1,0.); b=p=q=a;
    const double ease=8.,extra=first*ease*.5,top=(Whole-extra)*Half/(2.*length);
    double pitch=0.,along=0.,up=0.;
    constexpr int Fine=8;
    const double h=length/n/Fine;
    for(int i=0;i<=n*Fine;i++) {
        const double s=i*h,bend=top*std::sin(Half*s/length)+first*std::max(0.,1.-s/ease);
        if(i%Fine==0) { const size_t k=size_t(i/Fine); a[k]=along; b[k]=up; p[k]=pitch; q[k]=bend; }
        const double mid=top*std::sin(Half*(s+h*.5)/length)+first*std::max(0.,1.-(s+h*.5)/ease),at=pitch+mid*h*.5;
        along+=std::cos(at)*h; up+=std::sin(at)*h; pitch+=mid*h;
    }
}
double RingAhead(double length)
{
    std::vector<double> a,b,p,q; RingShape(length,int(length+.5),0.,a,b,p,q); return a.back();
}

// Drives over the drawing with a wheel that cannot turn further than the sort allows, nor faster than is comfortable:
// whatever he scribbled, what comes out can be ridden.
void Follow(const Spec& s,const Weaver::State& from,const std::vector<Dot>& hand,std::vector<Mark> marks,double lookout,std::vector<Step>& plan,std::vector<Ring>& rings)
{
    const int n=int(hand.size());
    plan.clear(); rings.clear();
    if(n<2) return;
    const auto on=[&](double u,double& x,double& y) {
        if(u>=n-1) {
            const Dot &a=hand[size_t(std::max(0,n-5))],&b=hand[size_t(n-1)];
            const double dx=b.x-a.x,dy=b.y-a.y,far=std::max(.01,std::hypot(dx,dy)),more=u-(n-1);
            x=b.x+dx/far*more; y=b.y+dy/far*more; return;
        }
        const int i=int(u); const double t=u-i; const Dot &a=hand[size_t(i)],&b=hand[size_t(i+1)];
        x=a.x+(b.x-a.x)*t; y=a.y+(b.y-a.y)*t;
    };
    const double most=1./s.radius,rate=most/std::max(5.,s.radius*.55);
    double x=from.x,y=from.y,yaw=from.yaw,bend=from.bend,sx=from.sx,sy=from.sy,u=0.;
    size_t next=0;
    plan.push_back({x,y,yaw,bend,0.,sx,sy,-1});
    for(int guard=0;guard<4*n+400;guard++) {
        const auto far=[&](double at) { double px,py; on(at,px,py); return (px+sx-x)*(px+sx-x)+(py+sy-y)*(py+sy-y); };
        double here=far(u);
        for(int k=0;k<8 && u+.5<=n-1;k++) { const double d=far(u+.5); if(d>here) break; here=d; u+=.5; }
        if(u>=n-1-.26) break;
        double want=0.;
        const bool ring=next<marks.size() && marks[next].u-u<12.;
        if(ring && marks[next].u-u<.8 && std::abs(bend)<rate*.6) {
            const double length=RingLong(marks[next].r),ahead=RingAhead(length);
            double lx,ly; on(marks[next].u+16.,lx,ly);
            const double side=(lx+sx-x)*-std::sin(yaw)+(ly+sy-y)*std::cos(yaw)<-1.5?-1.:1.,aside=side*(s.half*2.+.7);
            plan.back().loop=int(rings.size()); rings.push_back({length,ahead,aside});
            const double dx=std::cos(yaw)*ahead-std::sin(yaw)*aside,dy=std::sin(yaw)*ahead+std::cos(yaw)*aside;
            x+=dx; y+=dy; sx+=dx; sy+=dy; bend=0.;
            next++;
            plan.push_back({x,y,yaw,bend,u,sx,sy,-1});
            continue;
        }
        if(!ring) {
            double tx,ty; on(u+lookout,tx,ty); tx+=sx-x; ty+=sy-y;
            const double off=Turned(std::atan2(ty,tx)-yaw),long_=std::max(lookout*.5,std::hypot(tx,ty));
            want=std::abs(off)>1.5?(off>0.?most:-most):Held(2.*std::sin(off)/long_,-most,most);
        }
        const double was=bend;
        bend+=Held(want-bend,-rate,rate);
        const double mid=yaw+(was+bend)*.25; yaw+=(was+bend)*.5;
        x+=std::cos(mid); y+=std::sin(mid);
        u=std::min(u+.3,double(n-1));
        const double lead=std::hypot(sx,sy); if(lead>0.) { const double keep=std::max(0.,lead-.16)/lead; sx*=keep; sy*=keep; }
        plan.push_back({x,y,yaw,bend,u,sx,sy,-1});
    }
}

// The way up and down along the plan: never steeper than the sort takes, and round over every top and through every dip.
struct Climb { std::vector<Node> nodes; std::vector<double> at; };        // at: which place of the plan belongs to a node
void Rise(const Spec& s,const Weaver::State& from,const std::vector<Step>& plan,const std::vector<Ring>& rings,const std::vector<double>& aim,bool first,Climb& out)
{
    const int n=int(plan.size());
    out.nodes.clear(); out.at.clear();
    std::vector<double> run(size_t(n),0.);
    for(int i=1;i<n;i++) run[size_t(i)]=run[size_t(i-1)]+std::sqrt(1.+(aim[size_t(i)]-aim[size_t(i-1)])*(aim[size_t(i)]-aim[size_t(i-1)]));
    const double top=std::atan(s.up),deep=-std::atan(s.down),ahead=std::min(s.hill,s.dale)*.85+2.;
    const double rate=1./(std::min(s.hill,s.dale)*std::max(5.,std::min(s.hill,s.dale)*.5));
    double at=0.,z=from.z,pitch=from.pitch,arch=from.arch,gx=0.,gy=0.;
    int seek=0,rung=-1;
    const auto put=[&](double x,double y,double h,double yaw,double tilt,double bend,double curve,uint16_t tag) {
        Node d; const double cp=std::cos(tilt),sp=std::sin(tilt),cy=std::cos(yaw),sy=std::sin(yaw);
        d.x=x; d.y=y; d.z=h; d.fx=cp*cy; d.fy=cp*sy; d.fz=sp; d.nx=d.ux=-sp*cy; d.ny=d.uy=-sp*sy; d.nz=d.uz=cp;
        d.bend=bend*cp*std::abs(cp); d.arch=curve; d.tag=tag;
        out.nodes.push_back(d); out.at.push_back(at);
    };
    if(first) put(plan[0].x,plan[0].y,z,plan[0].yaw,pitch,plan[0].bend,arch,0);
    std::vector<double> a,b,p,q;
    for(int guard=0;guard<6*n+2000 && at<n-1.001;guard++) {
        // A looping begins at the last whole metre before its place; what is left over is taken along to the other side of it.
        int i=int(at); if(i<=rung) i=rung+1;
        const double onward=std::max(.12,std::cos(pitch));
        if(!(plan[size_t(i)].loop>=0) && i+1<n && plan[size_t(i+1)].loop>=0 && at+onward>i+1) i++;
        if(plan[size_t(i)].loop>=0 && at+onward>i) {
            const Ring& ring=rings[size_t(plan[size_t(i)].loop)];
            Step o=plan[size_t(i)];
            const double early=i-at; o.x-=std::cos(o.yaw)*early; o.y-=std::sin(o.yaw)*early;
            const int m=int(ring.r+.5);
            RingShape(ring.r,m,arch,a,b,p,q);
            const double cp=std::cos(pitch),sp=std::sin(pitch),cy=std::cos(o.yaw),sy=std::sin(o.yaw),bx=o.x+gx,by=o.y+gy;
            for(int k=1;k<=m;k++) {
                const double t=double(k)/m,side=ring.aside*(t*t*t*(10.+t*(-15.+6.*t)));
                const double fwd=a[size_t(k)]*cp-b[size_t(k)]*sp,up=a[size_t(k)]*sp+b[size_t(k)]*cp;
                put(bx+cy*fwd-sy*side,by+sy*fwd+cy*side,z+up,o.yaw,pitch+p[size_t(k)],0.,q[size_t(k)],Looping);
            }
            const Node& e=out.nodes.back();
            const Step& r=plan[size_t(i+1)];
            // The part along the way goes into the place on the plan, the part beside it fades.
            const double cy2=std::cos(r.yaw),sy2=std::sin(r.yaw),lag=Held((r.x-e.x)*cy2+(r.y-e.y)*sy2,i+2<n && plan[size_t(i+2)].loop<0?-.98:0.,.98);
            gx=e.x-r.x+cy2*lag; gy=e.y-r.y+sy2*lag; z=e.z; arch=0.; at=i+1.-lag; rung=i;
            out.at.back()=at;
            continue;
        }
        while(seek<n-1 && seek<at) seek++;
        const auto high=[&](const std::vector<double>& row,double u) { const int j=std::min(int(u),n-2); return row[size_t(j)]+(row[size_t(j+1)]-row[size_t(j)])*std::min(1.,u-j); };
        const double goal=high(run,at)+ahead;
        while(seek<n-1 && run[size_t(seek)]<goal) seek++;
        const double sx=std::max(.5,seek-at)+std::max(0.,goal-run[size_t(n-1)])*.6,off=std::atan2(aim[size_t(seek)]-z,sx)-pitch;
        double want=Held(2.*std::sin(Held(off,-1.5,1.5))/std::max(ahead*.6,std::hypot(sx,aim[size_t(seek)]-z)),-1./s.hill,1./s.dale);
        // Not over the edge of what it may climb: it flattens out before it gets there.
        const double up=top-pitch,down=pitch-deep;
        want=std::min(want,up<=0.?-rate:std::sqrt(2.*rate*.8*up)); want=std::max(want,down<=0.?rate:-std::sqrt(2.*rate*.8*down));
        const double was=arch;
        arch+=Held(want-arch,-rate,rate);
        const double mid=pitch+(was+arch)*.25; pitch+=(was+arch)*.5;
        const double cp=std::cos(mid);
        z+=std::sin(mid);
        at+=std::max(.12,cp);
        if(at>n-1.) break;                    // a line ends at a whole metre
        const int j=std::min(int(at),n-2); const double t=at-j;
        const Step &c=plan[size_t(j)],&d=plan[size_t(j+1)];
        const double lead=std::hypot(gx,gy); if(lead>0.) { const double keep=std::max(0.,lead-.04)/lead; gx*=keep; gy*=keep; }
        const double h00=(1.+2.*t)*(1.-t)*(1.-t),h10=t*(1.-t)*(1.-t),h01=t*t*(3.-2.*t),h11=t*t*(t-1.);
        const bool jump=c.loop>=0 && j<=rung,edge=c.loop>=0 && !jump;     // edge: a hair past the place where a looping will begin
        const double x=edge?c.x+std::cos(c.yaw)*t:jump?d.x-std::cos(d.yaw)*(1.-t):h00*c.x+h10*std::cos(c.yaw)+h01*d.x+h11*std::cos(d.yaw),y=edge?c.y+std::sin(c.yaw)*t:jump?d.y-std::sin(d.yaw)*(1.-t):h00*c.y+h10*std::sin(c.yaw)+h01*d.y+h11*std::sin(d.yaw);
        put(x+gx,y+gy,z,jump?d.yaw:edge?c.yaw:c.yaw+Turned(d.yaw-c.yaw)*t,pitch,jump||edge?0.:c.bend+(d.bend-c.bend)*t,arch,0);
    }
}

// From here to there with bends of one radius: the shortest of the six ways (Dubins). `rounds`: that many whole turns more.
bool Bridge6(double ax,double ay,double ah,double bx,double by,double bh,double r,double turns,std::vector<Dot>* out,double& length)
{
    const double dx=(bx-ax)/r,dy=(by-ay)/r,d=std::hypot(dx,dy),th=std::atan2(dy,dx);
    const auto pos=[](double a) { a=std::fmod(a,Whole); return a<0.?a+Whole:a; };
    const double al=pos(ah-th),be=pos(bh-th),sa=std::sin(al),sb=std::sin(be),ca=std::cos(al),cb=std::cos(be),cab=std::cos(al-be);
    // +1 is a bend to the right here (y lies to the right), -1 to the left, 0 straight on. Mirrored, the formulas are the same.
    double best=1.e18,parts[3]={0.,0.,0.}; int turn[3]={0,0,0};
    const auto take=[&](double t,double p,double q,int a,int m,int b) { const double all=t+p+q; if(all<best) { best=all; parts[0]=t; parts[1]=p; parts[2]=q; turn[0]=a; turn[1]=m; turn[2]=b; } };
    if(const double p2=2.+d*d-2.*cab+2.*d*(sa-sb);p2>=0.) { const double t=std::atan2(cb-ca,d+sa-sb); take(pos(-al+t),std::sqrt(p2),pos(be-t),1,0,1); }
    if(const double p2=2.+d*d-2.*cab+2.*d*(sb-sa);p2>=0.) { const double t=std::atan2(ca-cb,d-sa+sb); take(pos(al-t),std::sqrt(p2),pos(-be+t),-1,0,-1); }
    if(const double p2=-2.+d*d+2.*cab+2.*d*(sa+sb);p2>=0.) { const double p=std::sqrt(p2),t=std::atan2(-ca-cb,d+sa+sb)-std::atan2(-2.,p); take(pos(-al+t),p,pos(-pos(be)+t),1,0,-1); }
    if(const double p2=-2.+d*d+2.*cab-2.*d*(sa+sb);p2>=0.) { const double p=std::sqrt(p2),t=std::atan2(ca+cb,d-sa-sb)-std::atan2(2.,p); take(pos(al-t),p,pos(be-t),-1,0,1); }
    if(best>1.e17) return false;
    parts[0]+=Whole*turns;
    length=(parts[0]+parts[1]+parts[2])*r;
    if(!out) return true;
    out->clear();
    double x=ax,y=ay,h=ah,over=0.;
    const double step=.05;
    out->push_back({x,y,0.,0,false});
    for(int k=0;k<3;k++) {
        double left=parts[k]*r;
        while(left>1e-9) { const double go=std::min(step,left),m=h+turn[k]*go/r*.5; x+=std::cos(m)*go; y+=std::sin(m)*go; h+=turn[k]*go/r; left-=go; over+=go; if(over>=1.) { over-=1.; out->push_back({x,y,0.,0,false}); } }
    }
    return std::hypot(x-bx,y-by)<.6;
}
}

const Spec& Of(Sort sort) { return Specs[size_t(sort)<size_t(Sorts)?size_t(sort):0]; }

// Between two metres: a curve through both that leaves and arrives the right way.
Node At(const Line& l,double s)
{
    Node o; const int n=int(l.nodes.size());
    if(n<1) return o;
    if(n==1) return l.nodes[0];
    int i; double t;
    if(l.closed) { s=std::fmod(s,double(n)); if(s<0.) s+=n; i=int(s)%n; t=s-int(s); }
    else { s=Held(s,0.,n-1.); i=std::min(int(s),n-2); t=s-i; }
    const Node &a=l.nodes[size_t(i)],&b=l.nodes[size_t(i+1<n?i+1:0)];
    const double h00=(1.+2.*t)*(1.-t)*(1.-t),h10=t*(1.-t)*(1.-t),h01=t*t*(3.-2.*t),h11=t*t*(t-1.);
    o=t<.5?a:b;
    o.x=h00*a.x+h10*a.fx+h01*b.x+h11*b.fx; o.y=h00*a.y+h10*a.fy+h01*b.y+h11*b.fy; o.z=h00*a.z+h10*a.fz+h01*b.z+h11*b.fz;
    const auto mix=[&](double p,double q) { return p+(q-p)*t; };
    o.fx=mix(a.fx,b.fx); o.fy=mix(a.fy,b.fy); o.fz=mix(a.fz,b.fz);
    double f=std::max(1e-9,std::sqrt(o.fx*o.fx+o.fy*o.fy+o.fz*o.fz)); o.fx/=f; o.fy/=f; o.fz/=f;
    o.ux=mix(a.ux,b.ux); o.uy=mix(a.uy,b.uy); o.uz=mix(a.uz,b.uz);
    const double d=o.ux*o.fx+o.uy*o.fy+o.uz*o.fz; o.ux-=d*o.fx; o.uy-=d*o.fy; o.uz-=d*o.fz;
    f=std::max(1e-9,std::sqrt(o.ux*o.ux+o.uy*o.uy+o.uz*o.uz)); o.ux/=f; o.uy/=f; o.uz/=f;
    o.v=mix(a.v,b.v); o.bend=mix(a.bend,b.bend); o.arch=mix(a.arch,b.arch); o.lean=mix(a.lean,b.lean);
    return o;
}

// ---- The world.
namespace { constexpr double Tile=48.; constexpr int TilesX=int(2.*GridX/Tile)+1,TilesY=int(2.*GridY/Tile)+1; int TileOf(double v,double edge,int most) { const int i=int((v+edge)/Tile); return i<0?0:i>=most?most-1:i; } }
void World::Roads(const std::vector<Strip>& strips)
{
    legs.clear(); cells.assign(size_t(TilesX*TilesY),{});
    for(const Strip& r:strips) for(size_t i=1;i<r.x.size();i++) {
        const Leg l{r.x[i-1],r.y[i-1],r.z[i-1],r.x[i],r.y[i],r.z[i],r.half};
        const double wide=l.half+18.;
        for(int b=TileOf(std::min(l.ay,l.by)-wide,GridY,TilesY);b<=TileOf(std::max(l.ay,l.by)+wide,GridY,TilesY);b++)
            for(int a=TileOf(std::min(l.ax,l.bx)-wide,GridX,TilesX);a<=TileOf(std::max(l.ax,l.bx)+wide,GridX,TilesX);a++) cells[size_t(b*TilesX+a)].push_back(int(legs.size()));
        legs.push_back(l);
    }
}
bool World::Road(double x,double y,double within,double& z) const
{
    if(cells.empty() || std::abs(x)>GridX-8. || std::abs(y)>GridY-8.) return false;
    double best=1.e9;
    for(int i:cells[size_t(TileOf(y,GridY,TilesY)*TilesX+TileOf(x,GridX,TilesX))]) {
        const Leg& l=legs[size_t(i)];
        const double dx=l.bx-l.ax,dy=l.by-l.ay,t=Held(((x-l.ax)*dx+(y-l.ay)*dy)/std::max(1e-9,dx*dx+dy*dy),0.,1.),d=std::hypot(l.ax+dx*t-x,l.ay+dy*t-y)-l.half;
        if(d<within && d<best) { best=d; z=l.az+(l.bz-l.az)*t; }
    }
    return best<1.e8;
}
double World::Off(double x,double y) const
{
    if(cells.empty() || std::abs(x)>GridX-8. || std::abs(y)>GridY-8.) return 1.e3;
    double best=1.e3;
    for(int i:cells[size_t(TileOf(y,GridY,TilesY)*TilesX+TileOf(x,GridX,TilesX))]) {
        const Leg& l=legs[size_t(i)];
        const double dx=l.bx-l.ax,dy=l.by-l.ay,t=Held(((x-l.ax)*dx+(y-l.ay)*dy)/std::max(1e-9,dx*dx+dy*dy),0.,1.);
        best=std::min(best,std::hypot(l.ax+dx*t-x,l.ay+dy*t-y)-l.half);
    }
    return best;
}
World::Room World::Ask(const Game& g,const Spec& s,double x,double y,double z,bool grade,int way,int slab) const
{
    Room r;
    r.ground=Surface(x,y);
    // A hill goes everywhere: IslandPotloodLand.cpp knows where it has to stop.
    if(s.hill>0. && &s==&Of(Sort::Hill)) { r.low=std::max(0.,r.ground)+s.clear; return r; }
    r.ground+=g.pencil.Raise(x,y,true);
    const double foot=s.heart+s.below;               // from the line to the underside of what it is built of
    const bool sea=r.ground<-1.;
    if(z<r.ground-5.) r.under=true;
    // What is built counts also where a tunnel comes out of the ground; the ground itself does not there.
    // Over the water, or well below it, but not half in it.
    if(sea && z>-2.2) r.low=std::max(r.low,.35+foot);
    double high=0.,along=0.,side=0.;
    if(!grade && Road(x,y,s.half+.4,high)) { if(way?way>0:z>high-6.) r.low=std::max(r.low,high+5.+foot); else { r.high=std::min(r.high,high-1.6-s.above); r.under=true; } }
    if(RailNear(x,y,2.6+s.half,along,side,high)) {
        const RailSpan* span=RailSpanAt(along);
        const bool bore=span && span->on==Footing::Tunnel;
        if(bore?z<high+7. && z>high-6.:z>high-6.) r.low=std::max(r.low,high+6.6+foot);
    }
    r.built=r.low; if(!r.under) r.low=std::max(r.low,r.ground+s.clear+s.heart);
    for(int pass=0;pass<3;pass++) {
        const double at=std::max(z,r.low); bool higher=false;
        g.crash.Walls(g.walls).Near(x,y,s.half+.3,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(!b.Touches(x,y,s.half+.2)) return;
            if(b.halfX<.8 && b.halfY<.8) return;                             // a trunk, a post: that makes way
            if(b.top<=r.ground+.35 || b.top<=at-foot+.05 || b.low>=at+s.above) return;
            const double up=b.top+.3+foot-at,down=at-(b.low-s.above-.3);
            const bool below=b.low-s.above-.3>r.ground+s.clear+s.heart;
            if(r.under) { r.through=r.through || at<b.top; return; }
            if(up<=8. && !(below && (slab?slab<0:down<up))) { r.low=std::max(r.low,at+up); r.built=std::max(r.built,r.low); higher=true; }
            else if(below && (down<8. || slab<0)) r.high=std::min(r.high,at-down);
            else r.through=true;
        });
        if(!higher) break;
    }
    return r;
}

// ---- Weaving.
void Weaver::Begin(Sort sort,int self) { hand.clear(); rest.clear(); knots.clear(); from=State{}; own=self; kind=sort; }

namespace
{
// What lies in the way: the lowest and the highest the line may be, a metre at a time.
// Where this piece comes over or under something of his that lies there already, itself included. One lane is one stretch of that: it goes over the whole of it or under the whole of it, never up through the middle.
struct Lane { int line=-1,at=0,seen=0,first=0; double over=0.,under=0.; bool below=false; };      // line: -1 is this piece itself. over, under: the room it needs from heart to heart
struct Meet { int k,lane,a,b; double z0,z1; };                                                    // at place k of the plan. a, b: which places of the plan itself lie there; otherwise the lowest and highest heart of that line
struct Bounds { std::vector<double> low,high,bareLow,bareHigh,ground; std::vector<uint8_t> through; std::vector<Lane> lanes; std::vector<Meet> meets; };        // bare: without the lanes
void Look(const Game& g,const Pencil& all,const Spec& s,const std::vector<Step>& plan,const std::vector<double>& aim,bool startGrade,bool endGrade,double start,Bounds& o)
{
    const int n=int(plan.size());
    o.low.assign(size_t(n),-Never); o.high.assign(size_t(n),Never); o.through.assign(size_t(n),0);
    std::vector<uint8_t> under(size_t(n),0); std::vector<double> ground(size_t(n),0.),built=ground;
    // A road it goes over as a whole or under as a whole, not half and half.
    std::vector<int8_t> way(size_t(n),0); int8_t before=0; int last=0; double level=0.;
    for(int k=0;k<n;) {
        // Over it if that can still be done from where the line is now; if not, and it can get below it, under it: never up through the middle.
        double crown=0.,sum=0.,first=0.,short1=-Never; int m=k; bool low=true;
        while(m<n && all.Table().world.Road(plan[size_t(m)].x,plan[size_t(m)].y,s.half+.4,crown)) {
            if(m==k) first=crown;
            sum+=aim[size_t(m)]-crown; short1=std::max(short1,crown+5.+s.heart+s.below-start-s.up*.88*m); low=low && start-s.down*.8*m<crown-1.6-s.above; m++;
        }
        if(m==k) { k++; continue; }
        const bool wants=sum/(m-k)>-5.,high=short1<2.5 || start>first+.5;
        int8_t to=wants?(high || !low?1:-1):(low || !high?-1:1);
        // A hairpin of a mountain road: over the one half and under the other needs room between the two, otherwise it takes both the same way.
        if(before && before!=to && 5.+1.6+s.heart+s.below+s.above+(before>0?level-crown:crown-level)>.6*std::min(s.up,s.down)*std::max(0,k-last-6)) to=before;
        for(;k<m;k++) way[size_t(k)]=to;
        before=to; last=m; level=crown;
    }
    for(int k=0;k<n;k++) {
        const Step& p=plan[size_t(k)];
        const bool grade=(startGrade && k<14) || (endGrade && k>n-15);
        const World::Room r=all.Table().world.Ask(g,s,p.x,p.y,aim[size_t(k)],grade,way[size_t(k)]);
        o.low[size_t(k)]=r.low; o.high[size_t(k)]=r.high; o.through[size_t(k)]=r.through; under[size_t(k)]=r.under; ground[size_t(k)]=r.ground; built[size_t(k)]=r.built;
    }
    // What hangs in the air (a roof, a platform, a bridge of planks) it goes under as a whole or over as a whole as well: under it where it fits everywhere, otherwise over it.
    for(int k=0;k<n;k++) if(!way[size_t(k)] && o.high[size_t(k)]<Never) {
        const auto torn=[&](int a,int b) { double top=Never,floor=-Never; for(int j=a;j<=b;j++) if(!way[size_t(j)]) { top=std::min(top,o.high[size_t(j)]); if(built[size_t(j)]>-Never) floor=std::max(floor,built[size_t(j)]); } return floor>top; };
        const int a=std::max(0,k-12); int b=std::min(n-1,k+12);
        if(!torn(a,b)) continue;
        for(int slab=-1;slab<2;slab+=2) {
            for(int j=a;j<=b;j++) if(!way[size_t(j)]) {
                const Step& p=plan[size_t(j)]; const World::Room r=all.Table().world.Ask(g,s,p.x,p.y,aim[size_t(j)],(startGrade && j<14) || (endGrade && j>n-15),0,slab);
                o.low[size_t(j)]=r.low; o.high[size_t(j)]=r.high; o.through[size_t(j)]=r.through; under[size_t(j)]=r.under; built[size_t(j)]=r.built;
            }
            // And from under it, it must be able to climb out again as fast as the ground does.
            bool stuck=torn(a,b); const double climb=.55*std::min(s.up,s.down);
            for(int i=a;i<=b && !stuck;i++) if(!way[size_t(i)] && o.high[size_t(i)]<Never) for(int j=a;j<=b && !stuck;j++) stuck=!way[size_t(j)] && !under[size_t(j)] && o.low[size_t(j)]>o.high[size_t(i)]+climb*std::abs(i-j);
            if(!stuck) break;
        }
        k=b;
    }
    // Under a road, and only then up: the ground beside it does not lift it before it can be there, or it would come up through the road.
    const double ramp=.45*std::min(s.up,s.down);
    for(int k=0;k<n;k++) if(way[size_t(k)]<0) for(int turn=-1;turn<2;turn+=2) for(int d=1;d<60;d++) {
        const int j=k+turn*d; if(j<0 || j>=n || way[size_t(j)]) break;
        const double cap=o.high[size_t(k)]+ramp*d; if(cap>=ground[size_t(j)]+s.clear+s.heart) break;
        if(cap<o.low[size_t(j)]) o.low[size_t(j)]=std::max(built[size_t(j)],cap);
        under[size_t(j)]=1;
    }
    // Into the hill and out of it again: near a tunnel the ground does not lift it.
    for(int turn=0;turn<2;turn++) for(int i=1;i<n;i++) {
        const size_t k=size_t(turn?n-1-i:i),j=turn?k+1:k-1;
        if(under[j] && !under[k] && aim[k]<ground[k]+.4) { under[k]=1; o.low[k]=built[k]; }
    }
    o.ground=std::move(ground);
}
// All of his that lies on the way of this piece, stretch by stretch.
void Gather(const Pencil& all,const Spec& s,int own,int firm,const std::vector<Step>& plan,int skipFirst,int skipLast,Bounds& o)
{
    o.lanes.clear(); o.meets.clear();
    if(s.clear>5.) return;                               // a hill has no layers: what he scribbles on it is one hill
    struct Hit { int line,i; double z; const Spec* spec; };
    std::vector<Hit> hits; const int n=int(plan.size()); const double near=s.half*2.+.6;
    for(int k=0;k<n;k++) {
        const Step& p=plan[size_t(k)]; hits.clear();
        all.Around(p.x,p.y,s.half+4.4,[&](const Line& l,size_t i) {
            if(l.id==own && (std::abs(double(firm-1-int(i))+k)<30. || (skipFirst>=0 && int(i)<skipFirst+30 && k>n-1-skipLast-30))) return;
            if(l.sort==Sort::Hill) return;
            const Spec& t=Of(l.sort); const Node& q=l.nodes[i];
            if((q.x-p.x)*(q.x-p.x)+(q.y-p.y)*(q.y-p.y)<=(s.half+t.half+.5)*(s.half+t.half+.5)) hits.push_back({l.id,int(i),q.z,&t});
        });
        std::sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b) { return a.line!=b.line?a.line<b.line:a.i<b.i; });
        for(int j=0;j<k-24;j++) {
            const double dx=p.x-plan[size_t(j)].x,dy=p.y-plan[size_t(j)].y,d=dx*dx+dy*dy;
            if(d>near*near) { j+=std::max(0,int((std::sqrt(d)-near)*.98)-1); continue; }
            hits.push_back({-1,j,0.,&s});
        }
        for(size_t h=0;h<hits.size();) {
            size_t e=h+1; double z0=hits[h].z,z1=z0;
            while(e<hits.size() && hits[e].line==hits[h].line && hits[e].i-hits[e-1].i<=4) { z0=std::min(z0,hits[e].z); z1=std::max(z1,hits[e].z); e++; }
            const int line=hits[h].line,a=hits[h].i,b=hits[e-1].i,mid=(a+b)/2; int lane=-1,best=9;
            for(size_t q=0;q<o.lanes.size();q++) if(const Lane& w=o.lanes[q];w.line==line && w.seen>=k-3 && w.seen<k && std::abs(w.at-mid)<best) { best=std::abs(w.at-mid); lane=int(q); }
            if(lane<0) { Lane w; const Spec& t=*hits[h].spec; w.line=line; w.first=k; w.over=t.above+.4+s.heart+s.below; w.under=t.heart+t.below+.4+s.above; lane=int(o.lanes.size()); o.lanes.push_back(w); }
            o.lanes[size_t(lane)].at=mid; o.lanes[size_t(lane)].seen=k;
            o.meets.push_back({k,lane,line<0?a:-1,b,z0,z1});
            h=e;
        }
    }
}
// Over it or under it: by where the line comes when nothing of his lay there.
void Choose(const std::vector<double>& z,double start,Bounds& o)
{
    std::vector<double> sum(o.lanes.size(),0.); std::vector<int> many(o.lanes.size(),0);
    for(const Meet& m:o.meets) {
        const Lane& w=o.lanes[size_t(m.lane)]; const double there=m.a>=0?z[size_t((m.a+m.b)/2)]:(m.z0+m.z1)*.5;
        if(w.first<6) { if(!many[size_t(m.lane)]) { sum[size_t(m.lane)]=start-there; many[size_t(m.lane)]=1; } continue; }       // it is on its way there already
        sum[size_t(m.lane)]+=z[size_t(m.k)]-there; many[size_t(m.lane)]++;
    }
    for(size_t q=0;q<o.lanes.size();q++) o.lanes[q].below=many[q]>0 && sum[q]/many[q]<(o.lanes[q].line<0?-1.5:-.8);
}
// What that asks of every metre, with the line at the heights z. What does not fit under goes over after all.
void Apply(const Spec& s,const std::vector<double>& z,Bounds& o)
{
    std::vector<double> est;
    for(int guard=0;guard<9;guard++) {
        o.low=o.bareLow; o.high=o.bareHigh; est=z; bool again=false;
        for(const Meet& m:o.meets) {
            Lane& w=o.lanes[size_t(m.lane)]; const size_t k=size_t(m.k); double z0=m.z0,z1=m.z1;
            if(m.a>=0) { z0=Never; z1=-Never; for(int j=m.a;j<=m.b;j++) { z0=std::min(z0,est[size_t(j)]); z1=std::max(z1,est[size_t(j)]); } }
            if(w.below && z0-w.under<o.ground[k]+s.clear+s.heart) { w.below=false; again=true; }
            if(w.below) o.high[k]=std::min(o.high[k],z0-w.under);
            else { o.low[k]=std::max(o.low[k],z1+w.over); est[k]=std::max(est[k],o.low[k]); }
        }
        for(const Meet& m:o.meets) if(Lane& w=o.lanes[size_t(m.lane)];w.below && o.high[size_t(m.k)]<o.low[size_t(m.k)]) { w.below=false; again=true; }
        if(!again) break;
    }
}
// Where it can really be: as high as asked, and no steeper than it may.
std::vector<double> Real(const Spec& s,const std::vector<double>& wish,const std::vector<double>& low,double start)
{
    const size_t n=wish.size(); std::vector<double> real(n);
    for(size_t k=0;k<n;k++) real[k]=std::max(wish[k],std::min(low[k],Never));
    for(size_t k=n-1;k-->0;) real[k]=std::max(real[k],real[k+1]-s.up*.88);
    real[0]=start; for(size_t k=1;k<n;k++) real[k]=std::min(real[k],real[k-1]+s.up*.88);
    return real;
}
// What he drew low may have to come in high, because further on it goes over something: then it is judged once more, by where it will really be. Otherwise it would
// have to dive under the one and could not get over the other any more.
void Look2(const Game& g,const Pencil& all,const Spec& s,int own,int firm,const std::vector<Step>& plan,const std::vector<double>& wish,int skipFirst,int skipLast,bool startGrade,bool endGrade,double start,Bounds& o)
{
    Look(g,all,s,plan,wish,startGrade,endGrade,start,o);
    Gather(all,s,own,firm,plan,skipFirst,skipLast,o);
    const auto bare=[&] { o.bareLow=o.low; o.bareHigh=o.high; };
    bare(); const size_t n=plan.size(); if(n<2) return;
    std::vector<double> real=Real(s,wish,o.low,start); Choose(real,start,o); Apply(s,real,o); real=Real(s,wish,o.low,start);
    bool torn=false; for(size_t k=0;k<n;k++) torn=torn || (real[k]>o.bareHigh[k]+.4 && real[k]>wish[k]+.4);
    if(torn) { Look(g,all,s,plan,real,startGrade,endGrade,start,o); bare(); Apply(s,real,o); }
}
// The height that satisfies all of it.
void Settle(const Spec& s,const Weaver::State& from,const std::vector<Step>& plan,const std::vector<Ring>& rings,const std::vector<double>& wish,Bounds& bounds,bool first,Climb& out)
{
    const int n=int(plan.size());
    std::vector<double> aim,push(size_t(n),0.),real(size_t(n),0.);
    { const std::vector<double> easy=Real(s,wish,bounds.bareLow,from.z); Choose(easy,from.z,bounds); Apply(s,easy,bounds); }
    constexpr int Turns=9;
    for(int turn=0;turn<Turns;turn++) {
        aim=wish;
        for(int k=0;k<n;k++) { double& a=aim[size_t(k)]; if(a>bounds.high[size_t(k)]) a=bounds.high[size_t(k)]; if(a<bounds.low[size_t(k)]) a=bounds.low[size_t(k)]; }
        aim[0]=from.z;
        const double up=s.up*.88,down=s.down*.88;
        for(int k=1;k<n;k++) aim[size_t(k)]=std::max(aim[size_t(k)],aim[size_t(k-1)]-down);
        for(int k=n-2;k>=1;k--) aim[size_t(k)]=std::max(aim[size_t(k)],aim[size_t(k+1)]-up);
        for(int k=1;k<n;k++) aim[size_t(k)]=std::min(aim[size_t(k)],aim[size_t(k-1)]+up);         // from a low beginning it can only do so much
        for(int k=0;k<n;k++) aim[size_t(k)]+=push[size_t(k)];
        Blur(aim,2,1);
        Rise(s,from,plan,rings,aim,first,out);
        if(turn==Turns-1) break;
        // How high it really came, and where that is too low or too high.
        size_t j=0; double worst=0.; std::vector<double> miss(size_t(n),0.);
        if(out.nodes.empty()) break;
        for(int k=0;k<n;k++) {
            while(j+1<out.at.size() && out.at[j]<k) j++;
            const double b=out.at[j],a=j?out.at[j-1]:0.,za=j?out.nodes[j-1].z:from.z;
            real[size_t(k)]=b>a+1e-9?za+(out.nodes[j].z-za)*Held((k-a)/(b-a),0.,1.):out.nodes[j].z;
        }
        if(turn>1) for(const Meet& q:bounds.meets) if(Lane& w=bounds.lanes[size_t(q.lane)];w.below && real[size_t(q.k)]-bounds.high[size_t(q.k)]>.8) w.below=false;       // it cannot get down there in time
        if(!bounds.meets.empty()) Apply(s,real,bounds);
        for(int k=0;k<n;k++) {
            const double less=bounds.low[size_t(k)]-real[size_t(k)],more=bounds.high[size_t(k)]>bounds.low[size_t(k)]?real[size_t(k)]-bounds.high[size_t(k)]:0.;
            if(less>.03) { miss[size_t(k)]=less+.04; worst=std::max(worst,less); }
            else if(more>.03) { miss[size_t(k)]=-more-.04; worst=std::max(worst,more); }
        }
        if(worst<.04) break;
        // Spread out, or it only gets a pimple there.
        std::vector<double> wide(size_t(n),0.);
        constexpr int Reach=7;
        for(int k=0;k<n;k++) if(miss[size_t(k)]!=0.) for(int i=std::max(0,k-Reach);i<=std::min(n-1,k+Reach);i++) if(std::abs(miss[size_t(k)])>std::abs(wide[size_t(i)])) wide[size_t(i)]=miss[size_t(k)];
        Blur(wide,4,2);
        for(int k=0;k<n;k++) push[size_t(k)]+=wide[size_t(k)]*1.15;
    }
}
}

void Weaver::Weave(const Game& g,const Pencil& all,Line& l,bool tip)
{
    const Spec& s=Of(kind);
    l.nodes.resize(l.firm); knots.clear();
    if(hand.empty()) return;
    // His drawing, a metre apart.
    std::vector<Dot> dots; std::vector<Mark> marks;
    double px=from.hx,py=from.hy,pz=from.hz,lx=from.lx,ly=from.ly,ox=std::cos(from.yaw),oy=std::sin(from.yaw); size_t begin=0;
    if(!from.set) {
        px=hand[0].x; py=hand[0].y; pz=hand[0].z; begin=1;
        for(const Raw& r:hand) if(const double dx=r.x-px,dy=r.y-py,d=std::hypot(dx,dy);d>2.) { ox=dx/d; oy=dy/d; break; }
    }
    dots.push_back({px,py,pz,int(begin),begin<hand.size() && hand[begin].what==2,lx,ly});
    double over=0.;
    const double steepUp=std::max(1.25,s.up*.72),steepDown=std::max(1.25,s.down*.72);
    for(size_t i=begin;i<hand.size();i++) {
        const Raw& r=hand[i];
        double dx=r.x+lx-px,dy=r.y+ly-py; const double dz=r.z-pz;
        const double flat=std::hypot(dx,dy),need=std::abs(dz)/(dz>0.?steepUp:steepDown),wasX=lx,wasY=ly;
        if(flat>.6) { const double t=std::min(1.,flat/4.); ox+=(dx/flat-ox)*t; oy+=(dy/flat-oy)*t; const double d=std::max(.01,std::hypot(ox,oy)); ox/=d; oy/=d; }
        if(r.what==2) {}
        else if(need>flat) { lx+=ox*(need-flat); ly+=oy*(need-flat); }     // steeper than it can be: the line goes on further away
        else if(const double lead=std::hypot(lx,ly);lead>0.) { const double keep=std::max(0.,lead-.2*std::min(flat,flat-need))/lead; lx*=keep; ly*=keep; }
        dx+=lx-wasX; dy+=ly-wasY;
        const double far=std::hypot(dx,dy);
        double gone=1.-over;
        for(;gone<=far;gone+=1.) { const double t=gone/far; dots.push_back({px+dx*t,py+dy*t,pz+dz*t,int(i),r.what==2,wasX+(lx-wasX)*t,wasY+(ly-wasY)*t}); }
        over=far-(gone-1.);
        if(r.what==1) marks.push_back({double(dots.size()-1)+over,r.r});
        px+=dx; py+=dy; pz=r.z;
    }
    if(over>.3 || dots.size()<2) dots.push_back({px,py,pz,int(hand.size()),false,lx,ly});
    const int n=int(dots.size());
    if(n<4) return;
    {
        std::vector<double> x(size_t(n),0.),y=x,z=x;
        for(int i=0;i<n;i++) { x[size_t(i)]=dots[size_t(i)].x; y[size_t(i)]=dots[size_t(i)].y; z[size_t(i)]=dots[size_t(i)].z; }
        Blur(x,2,2); Blur(y,2,2); Blur(z,3,3);
        for(int i=0;i<n;i++) { dots[size_t(i)].x=x[size_t(i)]; dots[size_t(i)].y=y[size_t(i)]; dots[size_t(i)].z=z[size_t(i)]; }
    }
    const bool first=!from.set;
    if(first) {
        const Dot &a=dots[0],&b=dots[size_t(std::min(n-1,8))];
        from.x=from.hx=a.x; from.y=from.hy=a.y; from.hz=a.z; from.yaw=std::atan2(b.y-a.y,b.x-a.x);
    }
    std::vector<Step> plan; std::vector<Ring> rings;
    Follow(s,from,dots,marks,Held(s.radius*1.05,6.,17.),plan,rings);
    const int m=int(plan.size());
    if(m<3) { from.set=!first; return; }
    // The height he drew there.
    std::vector<double> wish(size_t(m),0.);
    for(int k=0;k<m;k++) { const double u=plan[size_t(k)].u; const int i=std::min(int(u),n-2); wish[size_t(k)]=dots[size_t(i)].z+(dots[size_t(i+1)].z-dots[size_t(i)].z)*std::min(1.,u-i); }
    const int gone=int(l.firm);
    if(!first) { const double lift=from.z-wish[0]; if(lift>0.) for(int k=0;k<m && k<24;k++) wish[size_t(k)]+=lift*(1.-Soft(k/24.)); }
    // Through the air: a hop over the gap.
    for(int k=0;k<m;) {
        if(!dots[size_t(std::min(n-1,int(plan[size_t(k)].u)+1))].air) { k++; continue; }
        int e=k; while(e<m && dots[size_t(std::min(n-1,int(plan[size_t(e)].u)+1))].air) e++;
        const double hop=Held((e-k)*.11,.5,4.5);
        for(int i=k;i<e;i++) { const double t=(i-k+.5)/(e-k); wish[size_t(i)]+=hop*4.*t*(1.-t); }
        k=e;
    }
    const bool deck=kind==Sort::Road || kind==Sort::Rainbow || kind==Sort::Lamps;
    Bounds bounds;
    // As it lies on the ground, before anything else: what crosses it is judged by where it really comes.
    Look2(g,all,s,own,gone,plan,wish,-1,0,deck && gone==0,deck && !tip,from.set?from.z:wish[0],bounds);
    // The end of a train ride lies level, and so does the place where a looping begins.
    const auto level=[&](int at,int before,int after) {
        const double z=std::max(wish[size_t(at)],std::min(bounds.low[size_t(at)],Never));
        for(int i=std::max(0,at-before-8);i<=std::min(m-1,at+after+8);i++) {
            const double t=i<at-before?1.-double(at-before-i)/9.:i>at+after?1.-double(i-at-after)/9.:1.;
            wish[size_t(i)]+=(z-wish[size_t(i)])*Soft(t);
        }
    };
    for(int k=0;k<m;k++) if(plan[size_t(k)].loop>=0) level(k,9,5);
    if(!tip && s.cars>1 && m>40) level(m-1,8,0);
    if(first && s.cars>1 && m>30) level(0,0,12);
    if(first) {
        from.z=std::max(wish[0],bounds.low[0]); from.pitch=from.arch=0.;
        // Another line of his close ahead: the station stands a little higher, or it could not get over that in time. A road begins on the ground.
        if(!deck) { double lift=0.; for(int k=1;k<std::min(m,30);k++) if(bounds.low[size_t(k)]>bounds.bareLow[size_t(k)]+.05) lift=std::max(lift,bounds.low[size_t(k)]-s.up*.6*std::max(0,k-7)-from.z); from.z+=std::min({lift,6.,std::max(0.,Surface(plan[0].x,plan[0].y)+9.-from.z)}); }        // never so high that he cannot step in from below
    }
    if(kind==Sort::Rainbow && first && !tip) {               // a bow, from the one end to the other
        const double a=from.z,b=std::max(wish[size_t(m-1)],bounds.low[size_t(m-1)]),high=Held(m*.17,2.,46.);
        for(int k=0;k<m;k++) { const double t=double(k)/(m-1); wish[size_t(k)]=std::max(wish[size_t(k)],a+(b-a)*t+high*4.*t*(1.-t)); }
    }
    Climb climb;
    Settle(s,from,plan,rings,wish,bounds,first,climb);
    // Written down, with what is needed to go on from any of these metres.
    for(size_t i=0;i<climb.nodes.size();i++) {
        Node d=climb.nodes[i];
        const double at=climb.at[i]; const int j=std::min(int(at),m-2); const double t=at-j; const Step &a=plan[size_t(j)],&b=plan[size_t(j+1)];
        const bool jump=a.loop>=0;
        const double u=jump?a.u:a.u+(b.u-a.u)*t; const int h=std::min(int(u),n-2); const double w=std::min(1.,u-h);
        const double ground=Surface(d.x,d.y)+all.Raise(d.x,d.y,true);
        if(d.z<ground-.2 || (bounds.through[size_t(j)] && !(d.tag&Looping))) d.tag|=Tunnel;
        if(ground<-1. && !(d.tag&Tunnel)) { if(d.z-s.heart<-.4) d.tag|=Wet; else if(d.z-s.heart<2.) d.tag|=Skim; }
        if(dots[size_t(std::min(n-1,h+1))].air && !(d.tag&Looping)) d.tag|=Air;
        l.nodes.push_back(d);
        Knot k;
        k.at.set=true; k.at.x=d.x; k.at.y=d.y; k.at.z=d.z; k.at.yaw=jump?a.yaw:a.yaw+Turned(b.yaw-a.yaw)*t; k.at.bend=jump?0.:a.bend+(b.bend-a.bend)*t;
        k.at.pitch=std::asin(Held(d.fz,-1.,1.)); k.at.arch=d.arch;
        const Dot &c=dots[size_t(h)],&e=dots[size_t(h+1)];
        k.at.hx=c.x+(e.x-c.x)*w; k.at.hy=c.y+(e.y-c.y)*w; k.at.hz=c.z+(e.z-c.z)*w; k.at.lx=c.lx+(e.lx-c.lx)*w; k.at.ly=c.ly+(e.ly-c.ly)*w;
        k.at.sx=jump?b.sx:a.sx+(b.sx-a.sx)*t; k.at.sy=jump?b.sy:a.sy+(b.sy-a.sy)*t;
        k.raw=e.raw;
        k.fixed=(d.tag&Looping)!=0;
        for(int q=std::max(0,j-1);q<=std::min(m-2,j+14);q++) if(plan[size_t(q)].loop>=0) k.fixed=true;
        knots.push_back(k);
    }
    if(first) from.set=false;
}

void Weaver::Harden(Line& l,double keep,std::vector<Raw>* gone)
{
    int c=int(knots.size())-1-int(keep);
    while(c>0 && knots[size_t(c)].fixed) c--;
    if(c<=0) return;
    from=knots[size_t(c)].at;
    const int raw=std::min(knots[size_t(c)].raw,int(hand.size()));
    // Air begins at the point after it, so nothing gets lost by leaving out what came before.
    if(gone) gone->insert(gone->end(),hand.begin(),hand.begin()+raw);
    hand.erase(hand.begin(),hand.begin()+raw);
    l.firm+=size_t(c)+1;
    knots.erase(knots.begin(),knots.begin()+c+1);
}

bool Weaver::Work(const Game& g,const Pencil& all,Line& l,bool closed)
{
    double far=0.;
    for(size_t i=1;i<hand.size();i++) far+=std::hypot(hand[i].x-hand[i-1].x,hand[i].y-hand[i-1].y);
    double want=160.;
    for(;;) {
        while(!rest.empty() && far<want) { if(!hand.empty()) far+=std::hypot(rest.back().x-hand.back().x,rest.back().y-hand.back().y); hand.push_back(rest.back()); rest.pop_back(); }
        const bool last=rest.empty();
        Weave(g,all,l,!last);
        if(last) {
            l.firm=l.nodes.size(); if(!closed) return true;
            const std::vector<Node> was=l.nodes; l.closed=Close(g,all,l,own); if(!l.closed) { l.nodes=was; l.firm=was.size(); }
            return true;
        }
        const size_t was=l.firm;
        Harden(l,90.);
        if(l.firm>was) return false;
        want+=60.;
    }
}

// The two ends of a line grow together.
bool Close(const Game& g,const Pencil& all,Line& l,int self)
{
    const Spec& s=Of(l.sort);
    const int n=int(l.nodes.size());
    if(n<50) return false;
    const double r=s.radius*1.28;
    double best=1.e18; int ca=0,cb=0;
    const auto free=[&](int from,int to) { for(int i=from;i<to;i++) if(l.nodes[size_t(i)].tag&(Looping|Air)) return false; return true; };
    const auto tall=[&](const Node& p,const Node& q,double length) { const double drop=q.z-p.z; return std::max(0.,std::abs(drop)-std::max(0.,length-10.)*.6*(drop>0.?s.up:s.down)); };
    for(int a=0;a<=60;a+=6) for(int b=0;b<=60;b+=6) {
        if(a+b>n/2 || !free(std::max(0,n-1-a-26),n) || !free(0,std::min(n,b+26))) continue;
        const Node &p=l.nodes[size_t(n-1-a)],&q=l.nodes[size_t(b)];
        double length=0.;
        if(!Bridge6(p.x,p.y,std::atan2(p.fy,p.fx),q.x,q.y,std::atan2(q.fy,q.fx),r,0.,nullptr,length)) continue;
        const double cost=length*1.25+a+b+(tall(p,q,length)>0.?Whole*r*1.25:0.)+std::abs(q.z-p.z)*(s.up<.6?2.:.7);
        if(cost<best) { best=cost; ca=a; cb=b; }
    }
    if(best>1.e17) return false;
    const Node p=l.nodes[size_t(n-1-ca)],q=l.nodes[size_t(cb)];
    // High above its beginning it winds down first.
    double length=0.,turns=0.;
    for(;turns<6.;turns+=1.) {
        if(!Bridge6(p.x,p.y,std::atan2(p.fy,p.fx),q.x,q.y,std::atan2(q.fy,q.fx),r,turns,nullptr,length)) return false;
        if(tall(p,q,length)<=0.) break;
    }
    std::vector<Dot> dots;
    if(!Bridge6(p.x,p.y,std::atan2(p.fy,p.fx),q.x,q.y,std::atan2(q.fy,q.fx),r,turns,&dots,length)) return false;
    const int reach=int(dots.size());
    for(int i=0;i<34 && cb+i<n-ca;i++) { const Node& d=l.nodes[size_t(cb+i)]; dots.push_back({d.x,d.y,d.z,0,false}); }
    // Bridge6 ends a little short of q; that first piece belongs to neither.
    Weaver::State from; from.set=true; from.x=p.x; from.y=p.y; from.z=p.z; from.yaw=std::atan2(p.fy,p.fx); from.pitch=std::asin(Held(p.fz,-1.,1.)); from.arch=p.arch;
    const double flat=std::max(.05,p.fx*p.fx+p.fy*p.fy); from.bend=p.bend/flat;
    std::vector<Step> plan; std::vector<Ring> rings;
    Follow(s,from,dots,{},Held(s.radius*.7,5.,10.),plan,rings);
    const int m=int(plan.size());
    if(m<8) return false;
    std::vector<double> wish(size_t(m),0.);
    const double sa=Held(p.fz/std::sqrt(flat),-.8,.8)*length*.6,sb=q.fz/std::sqrt(std::max(.05,q.fx*q.fx+q.fy*q.fy))*length*.6;
    for(int k=0;k<m;k++) {
        const double u=plan[size_t(k)].u;
        if(u>=reach) { const int i=std::min(int(u),int(dots.size())-2); wish[size_t(k)]=dots[size_t(i)].z+(dots[size_t(i+1)].z-dots[size_t(i)].z)*std::min(1.,u-i); continue; }
        const double t=u/reach; wish[size_t(k)]=(1.+2.*t)*(1.-t)*(1.-t)*p.z+t*(1.-t)*(1.-t)*sa+t*t*(3.-2.*t)*q.z+t*t*(t-1.)*sb;
    }
    int last=m-1; while(last>0 && plan[size_t(last)].u>reach) last--;
    l.nodes.resize(size_t(n-ca)); l.firm=l.nodes.size();
    Bounds bounds;
    Look2(g,all,s,self,int(l.firm),plan,wish,cb,m-1-last,false,false,from.z,bounds);
    Climb climb;
    Settle(s,from,plan,rings,wish,bounds,false,climb);
    // As far as the plane through q.
    int c=int(climb.nodes.size())-1;
    const auto past=[&](const Node& d) { return (d.x-q.x)*q.fx+(d.y-q.y)*q.fy+(d.z-q.z)*q.fz; };
    { int k=0; while(k<=c && climb.at[size_t(k)]<last-6.) k++; while(k<=c && past(climb.nodes[size_t(k)])<0.) k++; c=k-1; }
    if(c<4) return false;
    climb.nodes.resize(size_t(c)+1);
    std::vector<Node> way; way.push_back(p); way.insert(way.end(),climb.nodes.begin(),climb.nodes.end());
    const Node& e=way.back(); const double left=Held(-past(e),0.,2.);
    // What it misses is taken up over the last part; then the metres are made even again.
    const double wx=q.x-(e.x+q.fx*left),wy=q.y-(e.y+q.fy*left),wz=q.z-(e.z+q.fz*left);
    if(std::sqrt(wx*wx+wy*wy+wz*wz)>9.) return false;
    const int count=int(way.size()),spread=std::min(count-2,60);
    const double tx=q.fx-e.fx,ty=q.fy-e.fy,tz=q.fz-e.fz;                  // and it arrives the way q goes on
    if(tx*tx+ty*ty+tz*tz>1.2) return false;
    for(int i=count-1-spread;i<count;i++) {
        const double t=Held((i-(count-1-spread))/(spread+left),0.,1.),w=t*t*t*(10.+t*(-15.+6.*t)),b=t*t*t*(t-1.)*(4.-3.*t)*(spread+left);
        way[size_t(i)].x+=wx*w+tx*b; way[size_t(i)].y+=wy*w+ty*b; way[size_t(i)].z+=wz*w+tz*b;
    }
    if(left<.35) way.pop_back();                                          // no crumb before the seam
    way.push_back(q);
    const Node before=l.nodes[size_t(std::max(0,int(l.nodes.size())-2))],after=l.nodes[size_t(cb+1)];
    std::vector<double> run(way.size(),0.);
    for(size_t i=1;i<way.size();i++) run[i]=run[i-1]+std::sqrt((way[i].x-way[i-1].x)*(way[i].x-way[i-1].x)+(way[i].y-way[i-1].y)*(way[i].y-way[i-1].y)+(way[i].z-way[i-1].z)*(way[i].z-way[i-1].z));
    const int steps=std::max(4,int(run.back()+.5));
    std::vector<Node> even;
    size_t j=1;
    for(int i=1;i<steps;i++) {
        const double at=run.back()*i/steps; while(j+1<run.size() && run[j]<at) j++;
        const double t=(at-run[j-1])/std::max(1e-9,run[j]-run[j-1]);
        const Node &b=way[j-1],&d=way[j],&a=j>1?way[j-2]:before,&f=j+1<way.size()?way[j+1]:after;
        // The points do not lie evenly: the way through each of them is weighed by how far its neighbours are.
        const auto apart=[](const Node& one,const Node& two) { return std::max(1e-6,std::sqrt((one.x-two.x)*(one.x-two.x)+(one.y-two.y)*(one.y-two.y)+(one.z-two.z)*(one.z-two.z))); };
        const double h0=apart(a,b),h1=apart(b,d),h2=apart(d,f);
        const auto bow=[&](double v0,double v1,double v2,double v3) {
            const double in=((v1-v0)/h0*h1+(v2-v1)/h1*h0)/(h0+h1)*h1,out=((v2-v1)/h1*h2+(v3-v2)/h2*h1)/(h1+h2)*h1;
            return (1.+2.*t)*(1.-t)*(1.-t)*v1+t*(1.-t)*(1.-t)*in+t*t*(3.-2.*t)*v2+t*t*(t-1.)*out;
        };
        Node o=t<.5?b:d;
        o.x=bow(a.x,b.x,d.x,f.x); o.y=bow(a.y,b.y,d.y,f.y); o.z=bow(a.z,b.z,d.z,f.z);
        even.push_back(o);
    }
    // Which way it goes and how it bends there, from the points themselves.
    std::vector<Node> whole(l.nodes.begin()+cb,l.nodes.end());
    const size_t join=whole.size();
    whole.insert(whole.end(),even.begin(),even.end());
    const size_t total=whole.size();
    // The seams themselves are ironed on both sides at once: what is sharp goes, the bend as a whole stays.
    constexpr int Soft2=20;
    const auto iron=[&](size_t middle) {
        std::vector<double> x(size_t(2*Soft2+5)),y=x,z=x;
        const auto at=[&](int i) -> Node& { return whole[(middle+total+size_t(i+int(total)))%total]; };
        for(int turn=0;turn<140;turn++) {
            for(int i=-Soft2-2;i<=Soft2+2;i++) { const Node& o=at(i); const size_t k=size_t(i+Soft2+2); x[k]=o.x; y[k]=o.y; z[k]=o.z; }
            for(int i=-Soft2;i<=Soft2;i++) {
                const size_t k=size_t(i+Soft2+2); const double w=Soft(1.-std::abs(i)/(Soft2+1.))/16.; Node& o=at(i);
                const auto four=[&](const std::vector<double>& v) { return v[k-2]-4.*v[k-1]+6.*v[k]-4.*v[k+1]+v[k+2]; };
                o.x-=w*four(x); o.y-=w*four(y); o.z-=w*four(z);
            }
        }
    };
    // How sharp the sharpest metre round a seam is, one over metres.
    const auto sharp=[&](size_t middle) {
        double most=0.; const auto at=[&](int i) -> const Node& { return whole[(middle+total+size_t(i+int(total)))%total]; };
        for(int i=-Soft2;i<=Soft2;i++) { const Node &x=at(i-1),&y=at(i),&z=at(i+1); const double ax=y.x-x.x,ay=y.y-x.y,az=y.z-x.z,bx=z.x-y.x,by=z.y-y.y,bz=z.z-y.z; most=std::max(most,std::acos(Held((ax*bx+ay*by+az*bz)/std::max(1e-9,std::sqrt((ax*ax+ay*ay+az*az)*(bx*bx+by*by+bz*bz))),-1.,1.))); }
        return most;
    };
    // Ironed flat it is a little shorter there: the points stand evenly again.
    const auto spread2=[&](size_t middle) {
        constexpr int W=Soft2+6; const auto at=[&](int i) -> Node& { return whole[(middle+total+size_t(i+int(total)))%total]; };
        std::vector<double> x,y,z,far{0.}; for(int i=-W;i<=W;i++) { const Node& o=at(i); if(!x.empty()) far.push_back(far.back()+std::sqrt((o.x-x.back())*(o.x-x.back())+(o.y-y.back())*(o.y-y.back())+(o.z-z.back())*(o.z-z.back()))); x.push_back(o.x); y.push_back(o.y); z.push_back(o.z); }
        size_t k=1; const size_t top=x.size()-1;
        for(int i=-W+1;i<W;i++) {
            const double where=far.back()*(i+W)/(2.*W); while(k<top && far[k]<where) k++;
            const double t=(where-far[k-1])/std::max(1e-9,far[k]-far[k-1]);
            const auto bow=[&](const std::vector<double>& v) { const double v0=v[k>1?k-2:0],v1=v[k-1],v2=v[k],v3=v[std::min(top,k+1)]; return v1+.5*t*(v2-v0+t*(2.*v0-5.*v1+4.*v2-v3+t*(3.*(v1-v2)+v3-v0))); };
            Node& o=at(i); o.x=bow(x); o.y=bow(y); o.z=bow(z);
        }
    };
    const double limit=1.2/std::min({s.radius,s.hill,s.dale});
    if(total>size_t(4*Soft2+24)) for(size_t seam:{join,size_t(0)}) { iron(seam); int more=0; for(;more<5 && sharp(seam)>limit;more++) iron(seam); if(more) spread2(seam); }
    const size_t begin=join>size_t(Soft2+8)?join-size_t(Soft2+8):1,stop=total+size_t(Soft2+8);          // everything that was touched
    for(size_t i=begin;i<stop;i++) {
        const size_t k=i%total; Node& o=whole[k]; const Node &a=whole[(k+total-1)%total],&b=whole[(k+1)%total];
        double fx=b.x-a.x,fy=b.y-a.y,fz=b.z-a.z; const double f=std::max(1e-9,std::sqrt(fx*fx+fy*fy+fz*fz)); o.fx=fx/f; o.fy=fy/f; o.fz=fz/f;
        const double level=std::max(.05,std::hypot(o.fx,o.fy)); o.nx=-o.fx*o.fz/level; o.ny=-o.fy*o.fz/level; o.nz=level;
    }
    for(size_t i=begin+1;i+1<stop;i++) {
        const size_t k=i%total; Node& o=whole[k]; const Node &a=whole[(k+total-1)%total],&b=whole[(k+1)%total];
        const double cx=(b.fx-a.fx)*.5,cy=(b.fy-a.fy)*.5,cz=(b.fz-a.fz)*.5,rx=o.ny*o.fz-o.nz*o.fy,ry=o.nz*o.fx-o.nx*o.fz,rz=o.nx*o.fy-o.ny*o.fx;
        o.bend=cx*rx+cy*ry+cz*rz; o.arch=cx*o.nx+cy*o.ny+cz*o.nz;
        const double ground=Surface(o.x,o.y);
        o.tag=0; if(o.z<ground-.2) o.tag|=Tunnel; else if(ground<-1.) { if(o.z-s.heart<-.4) o.tag|=Wet; else if(o.z-s.heart<2.) o.tag|=Skim; }
    }
    // Round and round, he ends high above his beginning: if it can only come down through itself, it stays open and leaps off the end.
    int through=0;
    for(size_t i=join;i<total;i++) for(size_t k=0;k<join;k++) {
        if(i-k<30 || total-i+k<30) continue;
        const double d=std::hypot(whole[i].x-whole[k].x,whole[i].y-whole[k].y); if(d>2.*s.half) { k+=size_t(std::max(0.,(d-2.*s.half)*.98)); continue; }
        if(std::abs(whole[i].z-whole[k].z)<s.above+s.heart*.5+s.below) { through++; break; }
    }
    if(through>2 && s.clear<5.) return false;
    l.nodes=std::move(whole); l.firm=l.nodes.size(); l.closed=true;
    return true;
}

// ---- How fast, and how far over.
void Run(Line& l)
{
    const Spec& s=Of(l.sort);
    const int n=int(l.nodes.size());
    l.lasts=0.; l.loops=l.leaps=0;
    if(n<3) return;
    const int cars=l.Cars(),a=l.Station();
    const int count=l.closed?n:n-1-a,goal=l.closed?n:std::max(1,count-1);        // steps from the station to where it stops
    const auto node=[&](int k) -> Node& { return l.nodes[size_t((a+k)%n)]; };
    std::vector<double> cap(size_t(count)+1,s.most*s.most),need(size_t(count)+1,s.least*s.least),two(size_t(count)+1,0.);
    const double tilt=std::tan(std::min(1.2,s.bank))*Pull*.8;
    for(int k=0;k<=count;k++) {
        const Node& d=node(k); double& c=cap[size_t(k)]; double& w=need[size_t(k)];
        if(const double b=std::abs(d.bend);b>1e-4) c=std::min(c,(s.grip+tilt)/b);
        if(d.tag&Looping) { if(d.nz<.2 && d.arch>1e-3) w=std::max(w,Pull*(1.25*-d.nz+.25)/d.arch); if(d.arch>1e-3) c=std::min(c,Pull*(5.1-d.nz)/d.arch); }
        else if(d.arch>1e-4) c=std::min(c,(d.tag&Air?60.:29.)/d.arch);
        else if(d.arch<-1e-4) c=std::min(c,(Pull*d.nz+(d.tag&Air?9.:6.5))/-d.arch);
    }
    const bool fly=!l.closed && l.end!=Line::End::Halt;
    if(!fly) for(int k=goal;k<=count;k++) cap[size_t(k)]=0.;
    else cap[size_t(count)]=std::min(cap[size_t(count)],l.end==Line::End::Fly?17.*17.:13.*13.);
    for(int k=count-1;k>=0;k--) {
        cap[size_t(k)]=std::min(cap[size_t(k)],cap[size_t(k+1)]+2.*(k>goal-60?6.:8.));
        const Node &d=node(k),&e=node(k+1);
        const double help=(d.tag&Looping)?1.:8.;
        need[size_t(k)]=std::max(need[size_t(k)],std::min(need[size_t(k+1)]+2.*Pull*(e.z-d.z)-2.*help,s.most*s.most*1.1));
    }
    for(int k=0;k<count;k++) {
        const Node& d=node(k); const double v=two[size_t(k)];
        double w=v-2.*(Pull*d.fz+Pull*.010+.0007*v*(Watery(l.sort)?3.:1.));
        double least=need[size_t(k+1)];
        // From the platform with a swing; and up a hill it is pulled.
        if(k<40) least=std::max(least,std::min(s.start*s.start,2.*6.*(k+1)));
        least=std::min(least,v+2.*(s.least*s.least<v*.8?9.:7.));
        uint16_t& tag=l.nodes[size_t((a+k)%n)].tag; tag&=uint16_t(~(Lift|Boosted|Stop));
        if(w<least) { if(d.fz>.12) tag|=Lift; else if(least-w>5. && k>12) tag|=Boosted; w=least; }
        two[size_t(k+1)]=std::max(k+1>=goal && !fly?0.:.8,std::min(w,cap[size_t(k+1)]));
    }
    for(int i=0;i<=a+1 && i<n;i++) l.nodes[size_t(i)].tag|=Stop;
    double t=0.;
    for(int i=0;i<a && !l.closed;i++) { l.nodes[size_t(i)].v=0.; l.nodes[size_t(i)].t=0.; }
    for(int k=0;k<count+(l.closed?0:1);k++) {
        Node& d=node(k); d.v=std::sqrt(two[size_t(k)]); d.t=t;
        if(k<count) { const double e=std::sqrt(two[size_t(k+1)]); t+=k>=goal?0.:2./std::max(.5,d.v+e); }
    }
    l.lasts=t;
    // Over into the bend: what they feel comes from straight below, or nearly.
    std::vector<double> lean(size_t(n),0.);
    for(int i=0;i<n;i++) {
        const Node& d=l.nodes[size_t(i)];
        const double v=std::max(d.v,s.least);
        if(!(d.tag&(Looping|Stop))) lean[size_t(i)]=Held(std::atan(v*v*d.bend/Pull)*.86,-s.bank,s.bank);
    }
    if(l.closed) {       // round and round: also softened over the seam
        std::vector<double> wide; const int more=std::min(n,30);
        for(int i=-more;i<n+more;i++) wide.push_back(lean[size_t((i+n)%n)]);
        Blur(wide,4,4); for(int i=0;i<n;i++) lean[size_t(i)]=wide[size_t(i+more)];
    } else Blur(lean,4,4);
    bool ring=false,air=false; l.x0=l.y0=1.e9; l.x1=l.y1=-1.e9;
    for(int i=0;i<n;i++) {
        Node& d=l.nodes[size_t(i)]; const double c=std::cos(lean[size_t(i)]),w=std::sin(lean[size_t(i)]);
        d.lean=lean[size_t(i)];
        const double rx=d.ny*d.fz-d.nz*d.fy,ry=d.nz*d.fx-d.nx*d.fz,rz=d.nx*d.fy-d.ny*d.fx;
        d.ux=d.nx*c+rx*w; d.uy=d.ny*c+ry*w; d.uz=d.nz*c+rz*w;
        if(std::abs(d.lean)>.35) d.tag|=Bend; else d.tag&=uint16_t(~Bend);
        if((d.tag&Looping) && !ring) l.loops++;
        if((d.tag&Air) && !air) l.leaps++;
        ring=(d.tag&Looping)!=0; air=(d.tag&Air)!=0;
        l.x0=std::min(l.x0,d.x); l.x1=std::max(l.x1,d.x); l.y0=std::min(l.y0,d.y); l.y1=std::max(l.y1,d.y);
    }
    (void)cars;
}

int Line::Cars() const { const Spec& s=Of(sort); return std::max(s.cars?1:0,std::min(s.cars,int(nodes.size())/22+1)); }
int Line::Station() const
{
    const int n=int(nodes.size()); const Spec& s=Of(sort);
    return std::max(0,std::min(n/3,int(std::max(0,Cars()-1)*s.gap+1.6)));
}

// ---- Rounds. He makes a circle in the air or turns on his heel: that is a looping.
int Rounds(std::vector<Raw>& hand,Sort sort,size_t since)
{
    if(!Of(sort).loops || hand.size()<since+6) return 0;
    const size_t j=hand.size()-1; const Raw& q=hand[j];
    double arc=0.;
    for(size_t i=j;i-->since;) {
        const Raw &a=hand[i],&b=hand[i+1];
        if(b.what) break;
        arc+=std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));
        if(arc>150.) break;
        if(j-i<5 || arc<7.) continue;
        const double gap=std::sqrt((a.x-q.x)*(a.x-q.x)+(a.y-q.y)*(a.y-q.y)+(a.z-q.z)*(a.z-q.z));
        if(gap>arc*.085+.3) continue;
        // How much it encloses, and which way that faces.
        double nx=0.,ny=0.,nz=0.,low=q.z; size_t deep=j;
        for(size_t k=i;k<=j;k++) {
            const Raw &c=hand[k],&d=hand[k<j?k+1:i];
            nx+=(c.y-a.y)*(d.z-a.z)-(c.z-a.z)*(d.y-a.y); ny+=(c.z-a.z)*(d.x-a.x)-(c.x-a.x)*(d.z-a.z); nz+=(c.x-a.x)*(d.y-a.y)-(c.y-a.y)*(d.x-a.x);
            if(c.z<low) { low=c.z; deep=k; }
        }
        const double all=std::sqrt(nx*nx+ny*ny+nz*nz),round=all*.5*2.*Whole/(arc*arc),r=arc/Whole;
        if(round<.42) continue;
        const bool up=std::abs(nz)<all*.7;
        if(!up && r>8.) return 0;                       // a big round on the ground stays what it is
        if(up && r<1.6) return 0;
        Raw mark; mark.x=(a.x+q.x)*.5; mark.y=(a.y+q.y)*.5; mark.z=up?low:(a.z+q.z)*.5; mark.what=1; mark.r=up?r*.8:7.;
        if(up && deep!=i && deep!=j) { mark.x=mark.x*.5+hand[deep].x*.5; mark.y=mark.y*.5+hand[deep].y*.5; }
        hand.resize(i); hand.push_back(mark);
        return 1;
    }
    return 0;
}

void Thin(std::vector<Raw>& hand)
{
    const size_t n=hand.size();
    if(n<3) return;
    std::vector<uint8_t> keep(n,0); keep[0]=keep[n-1]=1;
    for(size_t i=0;i<n;i++) if(hand[i].what) { keep[i]=1; if(i) keep[i-1]=1; if(i+1<n) keep[i+1]=1; }
    std::vector<std::pair<size_t,size_t>> todo;
    for(size_t a=0,b=1;b<n;b++) if(keep[b]) { todo.push_back({a,b}); a=b; }
    while(!todo.empty()) {
        const auto [a,b]=todo.back(); todo.pop_back();
        if(b<=a+1) continue;
        const Raw &p=hand[a],&q=hand[b]; const double dx=q.x-p.x,dy=q.y-p.y,dz=q.z-p.z,d=dx*dx+dy*dy+dz*dz;
        double worst=0.; size_t at=a;
        for(size_t i=a+1;i<b;i++) {
            const Raw& c=hand[i]; const double t=d>1e-9?Held(((c.x-p.x)*dx+(c.y-p.y)*dy+(c.z-p.z)*dz)/d,0.,1.):0.;
            const double ex=c.x-p.x-dx*t,ey=c.y-p.y-dy*t,ez=c.z-p.z-dz*t,e=ex*ex+ey*ey+ez*ez;
            if(e>worst) { worst=e; at=i; }
        }
        if(worst>.45*.45 || (at!=a && d>70.*70.)) { keep[at]=1; todo.push_back({a,at}); todo.push_back({at,b}); }
    }
    std::vector<Raw> out;
    for(size_t i=0;i<n;i++) if(keep[i]) { Raw r=hand[i]; r.x=std::round(r.x*10.)/10.; r.y=std::round(r.y*10.)/10.; r.z=std::round(r.z*10.)/10.; r.r=std::round(r.r*10.)/10.; out.push_back(r); }
    hand.swap(out);
}
}
}
