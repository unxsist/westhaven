// The solver behind everything that is loose: see IslandBody.h. No engine types; Tests/Bodies.cpp measures it.
#include "IslandInner.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace body
{
namespace
{
constexpr double Bumper=.65;          // how round the front of a car is: the slope at its corners
constexpr double Slop=.002;          // contacts may sink this deep: so they do not come and go
constexpr double Small=1.6;          // larger than this is looked up in a list
constexpr double Shove=3.;           // an overlap is pushed apart no faster than this
constexpr double Still=.075;         // slower than this for half a second is rest

double Clamp(double v,double a,double b) { return v<a?a:v>b?b:v; }

// The farthest point of a shape in a direction.
Vec Support(const Form& f,const Mat& R,Vec x,Vec n)
{
    if(f.type==Form::Ball) return x+R*f.off+n*f.half.x;
    const Vec l=R.Back(n);
    if(f.type==Form::Box) return x+R*Vec{f.off.x+(l.x<0.?-f.half.x:f.half.x),f.off.y+(l.y<0.?-f.half.y:f.half.y),f.off.z+(l.z<0.?-f.half.z:f.half.z)};
    const double side=std::sqrt(l.x*l.x+l.y*l.y);
    int best=0;
    double most=-1.e9;
    for(int k=0;k<f.rings;k++) if(const double d=f.ring[k].r*side+f.ring[k].z*l.z;d>most) { most=d; best=k; }
    const double s=side>1.e-9?f.ring[best].r/side:0.;
    return x+R*Vec{l.x*s,l.y*s,f.ring[best].z};
}
// The side, the edge or the point that a shape turns to a direction. A polygon goes round; returns its corners.
int Face(const Form& f,const Mat& R,Vec x,Vec n,Vec* out)
{
    if(f.type==Form::Ball) { out[0]=Support(f,R,x,n); return 1; }
    const Vec l=R.Back(n);
    if(f.type==Form::Box) {
        const double ax=std::abs(l.x),ay=std::abs(l.y),az=std::abs(l.z);
        const Vec c=x+R*f.off;
        Vec top,u,v;
        if(ax>=ay && ax>=az) { top=R.a*(l.x<0.?-f.half.x:f.half.x); u=R.b*f.half.y; v=R.c*f.half.z; }
        else if(ay>=az) { top=R.b*(l.y<0.?-f.half.y:f.half.y); u=R.c*f.half.z; v=R.a*f.half.x; }
        else { top=R.c*(l.z<0.?-f.half.z:f.half.z); u=R.a*f.half.x; v=R.b*f.half.y; }
        out[0]=c+top+u+v; out[1]=c+top-u+v; out[2]=c+top-u-v; out[3]=c+top+u-v;
        return 4;
    }
    const double side=std::sqrt(l.x*l.x+l.y*l.y);
    const double ux=side>1.e-3?l.x/side:1.,uy=side>1.e-3?l.y/side:0.;
    if(std::abs(l.z)>.9) {
        const Ring& end=f.ring[l.z<0.?0:f.rings-1];
        if(end.r>.06) {
            // One corner lies exactly where it is lowest.
            static const double K=.70710678118654752;
            const double cx[]={1.,K,0.,-K,-1.,-K,0.,K},cy[]={0.,K,1.,K,0.,-K,-1.,-K};
            for(int k=0;k<8;k++) out[k]=x+R*Vec{end.r*(ux*cx[k]-uy*cy[k]),end.r*(uy*cx[k]+ux*cy[k]),end.z};
            return 8;
        }
        out[0]=Support(f,R,x,n);
        return 1;
    }
    // The part of the side that faces it best.
    int best=0;
    double most=-1.e9;
    for(int k=0;k+1<f.rings;k++) {
        const double dr=f.ring[k+1].r-f.ring[k].r,dz=f.ring[k+1].z-f.ring[k].z,s=std::sqrt(dr*dr+dz*dz);
        if(s<1.e-9) continue;
        if(const double fit=(side*dz-l.z*dr)/s;fit>most) { most=fit; best=k; }
    }
    for(int k=0;k<2;k++) out[k]=x+R*Vec{ux*f.ring[best+k].r,uy*f.ring[best+k].r,f.ring[best+k].z};
    return 2;
}

Vec Normal(const Vec* p,int n)
{
    Vec s;
    for(int k=1;k+1<n;k++) s+=Cross(p[k]-p[0],p[k+1]-p[0]);
    return Unit(s);
}

// Where two faces that look at each other meet. `n` points from the first to the second. Gives points and gaps.
int Patch(const Vec* fa,int na,const Vec* fb,int nb,Vec n,double margin,Vec* at,double* gap)
{
    const bool planeA=na>2,planeB=nb>2;
    if(!planeA && !planeB) {
        if(na<2 || nb<2) return 0;
        const Vec da=fa[1]-fa[0],db=fb[1]-fb[0];
        const double la=Size(da),lb=Size(db);
        if(la<1.e-6 || lb<1.e-6) return 0;
        const Vec ua=da*(1./la),ub=db*(1./lb);
        const double c=Dot(ua,ub);
        int count=0;
        if(std::abs(c)>.985) {
            // Side by side: the two ends of the stretch they share.
            double t0=Dot(fb[0]-fa[0],ua),t1=Dot(fb[1]-fa[0],ua);
            if(t0>t1) std::swap(t0,t1);
            t0=std::max(0.,t0); t1=std::min(la,t1);
            if(t1<t0) return 0;
            for(double t:{t0,t1}) {
                const Vec pa=fa[0]+ua*t,pb=fb[0]+ub*Clamp(Dot(pa-fb[0],ub),0.,lb);
                const double s=Dot(pb-pa,n);
                if(s<margin) { at[count]=(pa+pb)*.5; gap[count++]=s; }
                if(t1-t0<.02) break;
            }
            return count;
        }
        const Vec r=fa[0]-fb[0];
        const double a1=Dot(ua,r),b1=Dot(ub,r),den=1.-c*c;
        const double ta=Clamp((c*b1-a1)/den,0.,la),tb=Clamp(b1+c*ta,0.,lb);
        const Vec pa=fa[0]+ua*ta,pb=fb[0]+ub*tb;
        const double s=Dot(pb-pa,n);
        if(s>=margin) return 0;
        at[0]=(pa+pb)*.5; gap[0]=s;
        return 1;
    }
    const Vec NA=planeA?Normal(fa,na):Vec{},NB=planeB?Normal(fb,nb):Vec{};
    const double fitA=planeA?std::abs(Dot(NA,n)):0.,fitB=planeB?std::abs(Dot(NB,n)):0.;
    const bool first=fitA>=fitB;
    const Vec* ref=first?fa:fb;
    const Vec* inc=first?fb:fa;
    const int nr=first?na:nb,ni=first?nb:na;
    Vec N=first?NA:NB;
    const Vec m=first?n:n*-1.;
    if(Dot(N,m)<0.) N=N*-1.;
    const double lean=Dot(N,m);
    if(lean<.05) return 0;
    Vec mid;
    for(int k=0;k<nr;k++) mid+=ref[k];
    mid=mid*(1./nr);
    Vec poly[2][20];
    int cur=0,count=ni;
    for(int k=0;k<ni;k++) poly[0][k]=inc[k];
    for(int k=0;k<nr && count;k++) {
        const Vec e0=ref[k],e1=ref[(k+1)%nr];
        Vec side=Cross(e1-e0,N);
        if(Dot(side,e0-mid)<0.) side=side*-1.;
        side=Unit(side);
        const double edge=Dot(side,e0)+1.e-4;
        const Vec* from=poly[cur];
        Vec* to=poly[1-cur];
        int made=0;
        if(count==1) { if(Dot(side,from[0])<=edge) to[made++]=from[0]; }
        else for(int j=0;j<(count==2?1:count);j++) {
            const Vec p=from[j],q=from[(j+1)%count];
            const double dp=Dot(side,p)-edge,dq=Dot(side,q)-edge;
            if(dp<=0. && made<19) to[made++]=p;
            if((dp<0. && dq>0.) || (dp>0. && dq<0.)) if(made<19) to[made++]=p+(q-p)*(dp/(dp-dq));
            if(count==2 && dq<=0. && made<19) to[made++]=q;
        }
        cur=1-cur; count=made;
    }
    int out=0;
    for(int k=0;k<count && out<12;k++) {
        const Vec p=poly[cur][k];
        const double s=Dot(p-ref[0],N)/lean;
        if(s>=margin) continue;
        at[out]=p-m*(s*.5); gap[out++]=s;
    }
    return out;
}

// The direction in which two shapes overlap least, or lie farthest apart. False when that is more than the margin.
bool Axis(const Form& fa,const Mat& Ra,Vec xa,const Form& fb,const Mat& Rb,Vec xb,double margin,Vec& n,double& gap)
{
    const Vec ca=fa.type==Form::Lathe?xa+Ra.c*((fa.ring[0].z+fa.ring[fa.rings-1].z)*.5):xa+Ra*fa.off;
    const Vec cb=fb.type==Form::Lathe?xb+Rb.c*((fb.ring[0].z+fb.ring[fb.rings-1].z)*.5):xb+Rb*fb.off;
    const Vec d=cb-ca;
    if(fa.type==Form::Ball && fb.type==Form::Ball) {
        const double far=Size(d);
        n=far>1.e-9?d*(1./far):Vec{0.,0.,1.};
        gap=far-fa.half.x-fb.half.x;
        return gap<margin;
    }
    if(fa.type==Form::Ball || fb.type==Form::Ball) {
        // The nearest point of the other one to the middle of the ball.
        const bool first=fa.type==Form::Ball;
        const Form& o=first?fb:fa;
        const Mat& R=first?Rb:Ra;
        const double r=first?fa.half.x:fb.half.x;
        const Vec c=first?ca:cb,l=o.type==Form::Box?R.Back(c-(first?cb:ca)):R.Back(c-(first?xb:xa));
        Vec out;
        double far=0.;
        if(o.type==Form::Box) {
            const Vec q{Clamp(l.x,-o.half.x,o.half.x),Clamp(l.y,-o.half.y,o.half.y),Clamp(l.z,-o.half.z,o.half.z)};
            out=l-q; far=Size(out);
            if(far<1.e-9) {
                const double dx=o.half.x-std::abs(l.x),dy=o.half.y-std::abs(l.y),dz=o.half.z-std::abs(l.z);
                if(dx<=dy && dx<=dz) out={l.x<0.?-1.:1.,0.,0.}; else if(dy<=dz) out={0.,l.y<0.?-1.:1.,0.}; else out={0.,0.,l.z<0.?-1.:1.};
                far=-std::min(dx,std::min(dy,dz));
            } else out=out*(1./far);
        } else {
            // In the plane through the axis: the outline from the bottom, along the side, to the top.
            const double side=std::sqrt(l.x*l.x+l.y*l.y);
            const double ux=side>1.e-9?l.x/side:1.,uy=side>1.e-9?l.y/side:0.;
            double best=1.e18,br=0.,bz=0.,inside=-1.e18,ir=0.,iz=1.;
            const auto edge=[&](double r0,double z0,double r1,double z1) {
                const double er=r1-r0,ez=z1-z0,len=er*er+ez*ez;
                if(len<1.e-12) return;
                const double t=Clamp(((side-r0)*er+(l.z-z0)*ez)/len,0.,1.),pr=r0+er*t,pz=z0+ez*t;
                const double q=(side-pr)*(side-pr)+(l.z-pz)*(l.z-pz);
                if(q<best) { best=q; br=pr; bz=pz; }
                const double k=1./std::sqrt(len),deep=((side-r0)*ez-(l.z-z0)*er)*k;
                if(deep>inside) { inside=deep; ir=ez*k; iz=-er*k; }
            };
            edge(0.,o.ring[0].z,o.ring[0].r,o.ring[0].z);
            for(int k=0;k+1<o.rings;k++) edge(o.ring[k].r,o.ring[k].z,o.ring[k+1].r,o.ring[k+1].z);
            edge(o.ring[o.rings-1].r,o.ring[o.rings-1].z,0.,o.ring[o.rings-1].z);
            if(inside<=0.) { out={ux*ir,uy*ir,iz}; far=inside; }
            else {
                far=std::sqrt(best);
                out=far>1.e-9?Vec{ux*(side-br)/far,uy*(side-br)/far,(l.z-bz)/far}:Vec{ux*ir,uy*ir,iz};
            }
        }
        gap=far-r;
        if(gap>=margin) return false;
        const Vec w=R*out;          // from the shape to the ball
        n=first?w*-1.:w;
        return true;
    }
    gap=-1.e9;
    if(fa.type==Form::Box && fb.type==Form::Box) {
        const Vec A[3]={Ra.a,Ra.b,Ra.c},B[3]={Rb.a,Rb.b,Rb.c};
        const double ha[3]={fa.half.x,fa.half.y,fa.half.z},hb[3]={fb.half.x,fb.half.y,fb.half.z};
        double C[3][3],Q[3][3],ta[3],tb[3];
        for(int i=0;i<3;i++) { ta[i]=Dot(d,A[i]); tb[i]=Dot(d,B[i]); for(int j=0;j<3;j++) { C[i][j]=Dot(A[i],B[j]); Q[i][j]=std::abs(C[i][j]); } }
        for(int i=0;i<3;i++) {
            const double s=std::abs(ta[i])-ha[i]-hb[0]*Q[i][0]-hb[1]*Q[i][1]-hb[2]*Q[i][2];
            if(s>=margin) return false;
            if(s>gap) { gap=s; n=ta[i]<0.?A[i]*-1.:A[i]; }
        }
        for(int i=0;i<3;i++) {
            const double s=std::abs(tb[i])-hb[i]-ha[0]*Q[0][i]-ha[1]*Q[1][i]-ha[2]*Q[2][i];
            if(s>=margin) return false;
            if(s>gap+.0005) { gap=s; n=tb[i]<0.?B[i]*-1.:B[i]; }
        }
        for(int i=0;i<3;i++) for(int j=0;j<3;j++) {
            const double len=1.-C[i][j]*C[i][j];
            if(len<.003) continue;
            const double k=1./std::sqrt(len);
            const Vec e=Cross(A[i],B[j])*k;
            const double t=Dot(d,e),ra=(ha[(i+1)%3]*Q[(i+2)%3][j]+ha[(i+2)%3]*Q[(i+1)%3][j])*k,rb=(hb[(j+1)%3]*Q[i][(j+2)%3]+hb[(j+2)%3]*Q[i][(j+1)%3])*k;
            const double s=std::abs(t)-ra-rb;
            if(s>=margin) return false;
            if(s>gap+.002+.02*std::abs(gap)) { gap=s; n=t<0.?e*-1.:e; }
        }
        return true;
    }
    // Something round in it: try the likely directions, then feel downhill from the best.
    const auto apart=[&](Vec e) { return Dot(Support(fb,Rb,xb,e*-1.)-Support(fa,Ra,xa,e),e); };
    bool out=false;
    const auto offer=[&](Vec e) {
        const double len=Dot(e,e);
        if(out || len<1.e-6) return;
        e=e*(1./std::sqrt(len));
        if(Dot(e,d)<0.) e=e*-1.;
        const double s=apart(e);
        if(s>=margin) { out=true; return; }
        if(s>gap) { gap=s; n=e; }
    };
    const auto round=[&](const Form& f,const Mat& R,const Form& other,const Mat& S,Vec to) {
        // Straight out of the side, towards the other, as steep as the side itself.
        offer(R.c);
        Vec side=to-R.c*Dot(to,R.c);
        if(Dot(side,side)>1.e-8) {
            side=Unit(side);
            for(int k=0;k+1<f.rings;k++) {
                const double dr=f.ring[k+1].r-f.ring[k].r,dz=f.ring[k+1].z-f.ring[k].z;
                offer(side*dz-R.c*dr);
            }
        }
        if(other.type==Form::Box) { offer(S.a); offer(S.b); offer(Cross(R.c,S.a)); offer(Cross(R.c,S.b)); offer(Cross(R.c,S.c)); }
        offer(S.c);
    };
    if(fa.type==Form::Lathe) round(fa,Ra,fb,Rb,d);
    if(fb.type==Form::Lathe && !out) round(fb,Rb,fa,Ra,d*-1.);
    if(fa.type==Form::Lathe && fb.type==Form::Lathe) offer(Cross(Ra.c,Rb.c));
    offer(d);
    if(out) return false;
    double turn=.25;
    for(int k=0;k<7;k++) {
        const Vec w=Support(fb,Rb,xb,n*-1.)-Support(fa,Ra,xa,n);
        Vec g=w-n*Dot(w,n);
        const double len=Size(g);
        if(len<1.e-4) break;
        const Vec e=Unit(n+g*(turn/len));
        const double s=apart(e);
        if(s>=margin) return false;
        if(s>gap+1.e-6) { gap=s; n=e; } else turn*=.35;
        if(turn<.004) break;
    }
    return true;
}
}

// ---- Turning

Quat Turned(Vec axis,double angle)
{
    axis=Unit(axis);
    const double s=std::sin(angle*.5);
    return {axis.x*s,axis.y*s,axis.z*s,std::cos(angle*.5)};
}
Quat Spun(const Quat& q,Vec turn)
{
    const double a=Size(turn);
    if(a<1.e-12) return q;
    Quat r=Turned(turn,a)*q;
    const double k=1./std::sqrt(r.x*r.x+r.y*r.y+r.z*r.z+r.w*r.w);
    return {r.x*k,r.y*k,r.z*k,r.w*k};
}
Quat Attitude(double yaw,double pitch,double bank)
{
    return Turned({0.,0.,1.},yaw)*Turned({0.,1.,0.},-pitch)*Turned({1.,0.,0.},-bank);
}
void Angles(const Quat& q,double& yaw,double& pitch,double& bank)
{
    const Mat R=Frame(q);
    pitch=std::atan2(R.a.z,std::sqrt(R.a.x*R.a.x+R.a.y*R.a.y));
    if(std::abs(R.a.z)>.9999) { yaw=std::atan2(-R.b.x,R.b.y); bank=0.; return; }
    yaw=std::atan2(R.a.y,R.a.x);
    bank=std::atan2(-R.b.z,R.c.z);
}
Mat Frame(const Quat& q)
{
    return {{1.-2.*(q.y*q.y+q.z*q.z),2.*(q.x*q.y+q.z*q.w),2.*(q.x*q.z-q.y*q.w)},
            {2.*(q.x*q.y-q.z*q.w),1.-2.*(q.x*q.x+q.z*q.z),2.*(q.y*q.z+q.x*q.w)},
            {2.*(q.x*q.z+q.y*q.w),2.*(q.y*q.z-q.x*q.w),1.-2.*(q.x*q.x+q.y*q.y)}};
}

// ---- Shapes

Form BoxForm(Vec half,Vec off) { Form f; f.type=Form::Box; f.half=half; f.off=off; return f; }
Form BallForm(double r,Vec off) { Form f; f.type=Form::Ball; f.half={r,r,r}; f.off=off; return f; }
Form LatheForm(std::initializer_list<Ring> rings)
{
    Form f;
    f.type=Form::Lathe; f.off={};
    double most=0.;
    for(const Ring& r:rings) if(f.rings<4) { f.ring[f.rings++]=r; most=std::max(most,r.r); }
    f.half={most,most,(f.ring[f.rings-1].z-f.ring[0].z)*.5};
    return f;
}
double Form::Reach() const
{
    if(type==Ball) return Size(off)+half.x;
    double far=0.;
    if(type==Box) for(int k=0;k<8;k++) far=std::max(far,Size(off+Vec{k&1?half.x:-half.x,k&2?half.y:-half.y,k&4?half.z:-half.z}));
    else for(int k=0;k<rings;k++) far=std::max(far,std::sqrt(ring[k].r*ring[k].r+ring[k].z*ring[k].z));
    return far;
}
double Form::Volume() const
{
    if(type==Ball) return inner::Tau*2./3.*half.x*half.x*half.x;
    if(type==Box) return 8.*half.x*half.y*half.z;
    double v=0.;
    for(int k=0;k+1<rings;k++) v+=inner::Tau/6.*(ring[k+1].z-ring[k].z)*(ring[k].r*ring[k].r+ring[k].r*ring[k+1].r+ring[k+1].r*ring[k+1].r);
    return v;
}
void Form::Grow(double k)
{
    half=half*k; off=off*k;
    for(Ring& r:ring) { r.r*=k; r.z*=k; }
}

void Body::Mass(double m)
{
    mass=m; inv=m>0.?1./m:0.; inertia={}; reach=0.; volume=0.;
    for(int k=0;k<forms;k++) volume+=form[k].Volume();
    for(int k=0;k<forms;k++) {
        const Form& f=form[k];
        const double part=volume>0.?m*f.Volume()/volume:m;
        Vec own,mid=f.off;
        if(f.type==Form::Box) own={(f.half.y*f.half.y+f.half.z*f.half.z)/3.,(f.half.x*f.half.x+f.half.z*f.half.z)/3.,(f.half.x*f.half.x+f.half.y*f.half.y)/3.};
        else if(f.type==Form::Ball) own=Vec{1.,1.,1.}*(.55*f.half.x*f.half.x);      // a ball is hollow, more or less
        else {
            const double r=(f.half.x+f.ring[0].r+f.ring[f.rings-1].r)/3.,h=f.half.z*2.;
            own={r*r*.35+h*h/12.,r*r*.35+h*h/12.,r*r*.7};
            mid={0.,0.,(f.ring[0].z+f.ring[f.rings-1].z)*.5};
        }
        inertia+=Vec{own.x+mid.y*mid.y+mid.z*mid.z,own.y+mid.x*mid.x+mid.z*mid.z,own.z+mid.x*mid.x+mid.y*mid.y}*part;
        reach=std::max(reach,f.Reach());
    }
    invI=m>0.?Vec{1./inertia.x,1./inertia.y,1./inertia.z}:Vec{};
    Refresh();
}
void Body::Refresh()
{
    R=Frame(q);
    const auto sum=[&](double a0,double b0,double c0,double a1,double b1,double c1) { return invI.x*a0*a1+invI.y*b0*b1+invI.z*c0*c1; };
    I[0]=sum(R.a.x,R.b.x,R.c.x,R.a.x,R.b.x,R.c.x); I[1]=sum(R.a.y,R.b.y,R.c.y,R.a.y,R.b.y,R.c.y); I[2]=sum(R.a.z,R.b.z,R.c.z,R.a.z,R.b.z,R.c.z);
    I[3]=sum(R.a.x,R.b.x,R.c.x,R.a.y,R.b.y,R.c.y); I[4]=sum(R.a.x,R.b.x,R.c.x,R.a.z,R.b.z,R.c.z); I[5]=sum(R.a.y,R.b.y,R.c.y,R.a.z,R.b.z,R.c.z);
}
void Body::Place(Vec at,const Quat& turn) { x=at; q=turn; Refresh(); }
void Body::Push(Vec p,Vec j) { v+=j*inv; w+=Ease(Cross(p-x,j)); }

// ---- The world of them

void World::Clear()
{
    stones.clear(); fixtures=0;
    bodies.clear(); links.clear(); head.clear(); large.clear(); free.clear(); list.clear(); now.clear(); old.clear();
}

void World::Link1(int i)
{
    Body& b=bodies[size_t(i)];
    if(b.heavy) { large.push_back(i); b.cell=-2; return; }
    if(head.empty()) head.assign(Slots,-1);
    const int cx=Cell(b.x.x),cy=Cell(b.x.y),h=Hash(cx,cy);
    b.cell=Key(cx,cy); b.back=-1; b.next=head[size_t(h)];
    if(b.next>=0) bodies[size_t(b.next)].back=i;
    head[size_t(h)]=i;
}
int World::Fix(const Form& form,Vec at,const Quat& turn,double friction,double bounce)
{
    int i;
    if(free.empty()) { i=int(bodies.size()); bodies.emplace_back(); }
    else { i=free.back(); free.pop_back(); bodies[size_t(i)]=Body(); }
    Body& b=bodies[size_t(i)];
    b.tag=Tag::Fixture; b.form[0]=form; b.q=turn; b.x=at; b.mass=b.inv=0.; b.reach=form.Reach();
    b.friction=friction; b.bounce=bounce;
    b.Refresh();
    b.cell=-3;
    if(stones.empty()) stones.resize(Yards);
    const int x0=Wide(at.x-b.reach),x1=Wide(at.x+b.reach),y0=Wide(at.y-b.reach),y1=Wide(at.y+b.reach);
    for(int j=y0;j<=y1;j++) for(int k=x0;k<=x1;k++) stones[size_t(Hash(k,j)&(Yards-1))].push_back({i,k,j,x0,y0});
    ++fixtures;
    return i;
}
void World::Unlink(int i)
{
    Body& b=bodies[size_t(i)];
    if(b.cell==-1) return;
    if(b.cell==-3) {
        const int x0=Wide(b.x.x-b.reach),x1=Wide(b.x.x+b.reach),y0=Wide(b.x.y-b.reach),y1=Wide(b.x.y+b.reach);
        for(int j=y0;j<=y1;j++) for(int k=x0;k<=x1;k++) {
            auto& yard=stones[size_t(Hash(k,j)&(Yards-1))];
            yard.erase(std::remove_if(yard.begin(),yard.end(),[i](const Stone& s) { return s.body==i; }),yard.end());
        }
        b.cell=-1; --fixtures;
        return;
    }
    if(b.cell==-2) large.erase(std::remove(large.begin(),large.end(),i),large.end());
    else {
        if(b.back>=0) bodies[size_t(b.back)].next=b.next;
        else for(const int h:{Hash(b.cell&8191,(b.cell>>13)&8191)}) if(head[size_t(h)]==i) head[size_t(h)]=b.next;
        if(b.next>=0) bodies[size_t(b.next)].back=b.back;
    }
    b.cell=b.next=b.back=-1;
}

int World::Add(Tag tag,int id,const Form& form,double mass,Vec at,const Quat& turn)
{
    int i;
    if(free.empty()) { i=int(bodies.size()); bodies.emplace_back(); }
    else { i=free.back(); free.pop_back(); bodies[size_t(i)]=Body(); }
    Body& b=bodies[size_t(i)];
    b.tag=tag; b.id=id; b.form[0]=form; b.q=turn; b.x=at;
    b.Mass(mass);
    b.heavy=b.reach>Small || tag>=Tag::Him;
    Link1(i);
    return i;
}
void World::Join(int i,const Form& second,double mass)
{
    Body& b=bodies[size_t(i)];
    b.form[1]=second; b.forms=2;
    b.Mass(mass);
    Unlink(i); b.heavy=b.reach>Small || b.tag>=Tag::Him; Link1(i);
}
void World::Drop(int i)
{
    Body& b=bodies[size_t(i)];
    if(b.tag==Tag::None) return;
    Unlink(i);
    if(b.awake) list.erase(std::remove(list.begin(),list.end(),i),list.end());
    links.erase(std::remove_if(links.begin(),links.end(),[i](const Link& l) { return l.body==i; }),links.end());
    b=Body();
    free.push_back(i);
}
void World::Moved(int i)
{
    bodies[size_t(i)].soilX=1.e9;
    Settle(i);
}
void World::Settle(int i)
{
    Body& b=bodies[size_t(i)];
    if(b.cell==-2) return;
    if(b.cell!=-1 && b.cell==Key(Cell(b.x.x),Cell(b.x.y))) return;
    Unlink(i); Link1(i);
}

void World::Wake(int i)
{
    Body& first=bodies[size_t(i)];
    if(first.awake || first.mover || first.inv<=0. || first.tag==Tag::None) return;
    first.awake=true; first.calm=0.; list.push_back(i);
    stack.assign(1,i);
    while(!stack.empty()) {
        const int a=stack.back();
        stack.pop_back();
        const Body& b=bodies[size_t(a)];
        Near(b.x.x,b.x.y,b.reach+Small+.05,[&](int k) {
            Body& o=bodies[size_t(k)];
            if(o.awake || o.mover || o.inv<=0. || k==a) return;
            const double far=b.reach+o.reach+.05;
            const Vec d=o.x-b.x;
            if(Dot(d,d)>far*far) return;
            Vec n; double gap;
            for(int p=0;p<b.forms;p++) for(int q=0;q<o.forms;q++) if(!o.awake && Axis(b.form[p],b.R,b.x,o.form[q],o.R,o.x,.05,n,gap)) {
                o.awake=true; o.calm=0.; list.push_back(k); stack.push_back(k);
            }
        });
    }
}
void World::Sleep(int i)
{
    Body& b=bodies[size_t(i)];
    if(!b.awake) return;
    b.awake=false; b.v=b.w={};
    list.erase(std::remove(list.begin(),list.end(),i),list.end());
}
void World::WakeNear(Vec at,double far)
{
    std::vector<int> hit;
    Near(at.x,at.y,far+Small,[&](int k) { const Body& b=bodies[size_t(k)]; if(!b.awake && !b.mover && Size(b.x-at)<far+b.reach) hit.push_back(k); });
    for(int k:hit) Wake(k);
}
bool World::Busy(double x,double y,double far) const
{
    bool any=false;
    Near(x,y,far+Small,[&](int k) {
        const Body& b=bodies[size_t(k)];
        if(any || b.mover || b.inv<=0.) return;
        const double dx=b.x.x-x,dy=b.x.y-y,r=far+b.reach;
        any=dx*dx+dy*dy<r*r;
    });
    return any;
}

double World::Top(double x,double y,double z,int* which,double step) const
{
    double best=-1.e9;
    Near(x,y,Small,[&](int k) {
        const Body& b=bodies[size_t(k)];
        if(b.mover || b.ghost>0. || b.tag==Tag::Piece || b.tag==Tag::Fixture || b.x.z-b.reach>z+step) return;
        const double dx=x-b.x.x,dy=y-b.x.y;
        if(dx*dx+dy*dy>b.reach*b.reach || b.x.z+b.reach<z-2.5) return;
        for(int p=0;p<b.forms;p++) {
            const Form& f=b.form[p];
            double top=-1.e9;
            if(f.type==Form::Ball) {
                const Vec c=b.At(f.off);
                const double r2=f.half.x*f.half.x-(x-c.x)*(x-c.x)-(y-c.y)*(y-c.y);
                if(r2>.36*f.half.x*f.half.x) top=c.z+std::sqrt(r2);
            } else if(f.type==Form::Box) {
                // A plumb line through the box.
                const Vec o=b.Local({x,y,b.x.z})-f.off,d=b.R.Back({0.,0.,1.});
                double in=-1.e9,out=1.e9,flat=0.;
                for(int a=0;a<3;a++) {
                    const double po=a==0?o.x:a==1?o.y:o.z,pd=a==0?d.x:a==1?d.y:d.z,h=a==0?f.half.x:a==1?f.half.y:f.half.z;
                    if(std::abs(pd)<1.e-6) { if(std::abs(po)>h) out=-1.e9; continue; }
                    const double t0=(-h-po)/pd,t1=(h-po)/pd;
                    in=std::max(in,std::min(t0,t1));
                    if(std::max(t0,t1)<out) { out=std::max(t0,t1); flat=std::abs(pd); }
                }
                if(out>in && flat>.55) top=b.x.z+out;
            } else {
                const Vec c=b.R.c;
                if(std::abs(c.z)>.75) {
                    const Ring& end=f.ring[c.z>0.?f.rings-1:0];
                    const Vec m=b.x+c*end.z;
                    if(std::hypot(x-m.x,y-m.y)<std::max(end.r,.1)) top=m.z-((x-m.x)*c.x+(y-m.y)*c.y)/c.z;
                } else if(const double flat=std::hypot(c.x,c.y);flat>.5) {
                    // Lying: a ridge as high as it is thick there.
                    const double t=(dx*c.x+dy*c.y)/(flat*flat),aside=std::abs(dx*c.y-dy*c.x)/flat;
                    if(t>f.ring[0].z && t<f.ring[f.rings-1].z && aside<.75*f.half.x) top=b.x.z+c.z*t+std::sqrt(f.half.x*f.half.x-aside*aside);
                }
            }
            if(top>best && top<=z+step) { best=top; if(which) *which=k; }
        }
    });
    return best;
}

double World::Soil(const Game& g,double x,double y,double z)
{
    double s=Surface(x,y);
    if(s>z+2.2 && s>4.5) if(const double low=Terrain(x,y);s-low>3.) s=low;       // below a bridge
    double f=RailFloor(x,y,z,s)+g.yards.Raised(x,y)+g.stadion.Raised(x,y);
    for(const Basin& b:g.basins)
        if(std::abs(x-b.x)<b.halfX && std::abs(y-b.y)<b.halfY && f>b.level-b.depth && f<b.level+.8 && z>b.level-b.depth-.6) f=b.level-b.depth;
    if(!g.stairs.empty()) f=std::max(f,g.Steps(x,y,z,f));
    return f;
}

double World::Energy() const
{
    double e=0.;
    for(const Body& b:bodies) if(b.tag!=Tag::None && !b.mover && b.inv>0.) {
        const Vec w=b.R.Back(b.w);
        e+=b.mass*(Gravity*b.x.z+.5*Dot(b.v,b.v))+.5*(b.inertia.x*w.x*w.x+b.inertia.y*w.y*w.y+b.inertia.z*w.z*w.z);
    }
    return e;
}

// Gravity, the water it lies in, and the air.
void World::Weather(const Game& g,Body& b)
{
    b.pull={0.,0.,-Gravity}; b.wring={};
    b.ghost=std::max(0.,b.ghost-Beat); b.bumped=std::max(0.,b.bumped-Beat);
    if(b.tag==Tag::Piece) {
        // What comes down on a car slides off it, to the nearest side and to the back, and is not driven round.
        const Body* on=b.atop>=0 && b.atop<int(bodies.size())?&bodies[size_t(b.atop)]:nullptr;
        if(on && on->mover) {
            if(b.lain==0.) b.slip=b.friction;
            b.lain+=Beat; b.friction=.03;
            b.pull+=on->R.b*(on->R.Back(b.x-on->x).y<0.?-9.:9.)-on->R.a*4.;
        } else if(b.lain>0. && (b.lain-=Beat*.5)<=0.) { b.lain=0.; b.friction=b.slip; }
        b.atop=-1;
    }
    const double v=Size(b.v);
    b.afloat=false;
    if(b.x.z-b.reach<.9 || !g.basins.empty()) {
        const double level=g.Water(b.x.x,b.x.y,b.x.z);
        if(b.x.z-b.reach<level && Soil(g,b.x.x,b.x.y,b.x.z)<level-.05) {
            // Water that is pushed aside carries it: eight parts, each with its own depth, so that it rights itself.
            constexpr double e=.6;
            const double lx=(g.Water(b.x.x+e,b.x.y,b.x.z)-level)/e,ly=(g.Water(b.x.x,b.x.y+e,b.x.z)-level)/e;
            const Breeze air=g.Wind(b.x.z);
            for(int p=0;p<b.forms;p++) {
                const Form& f=b.form[p];
                const double share=b.volume>0.?f.Volume()/b.volume:1.;
                const Vec half=f.type==Form::Ball?Vec{f.half.x,f.half.x,f.half.x}*.8:f.type==Form::Lathe?Vec{f.half.x*.85,f.half.x*.85,f.half.z}:f.half;
                const Vec mid=f.type==Form::Lathe?Vec{0.,0.,(f.ring[0].z+f.ring[f.rings-1].z)*.5}:f.off;
                const double tall=.5*(std::abs(b.R.a.z)*half.x+std::abs(b.R.b.z)*half.y+std::abs(b.R.c.z)*half.z)+1.e-3;
                for(int k=0;k<8;k++) {
                    const Vec at=b.R*(mid+Vec{(k&1?.5:-.5)*half.x,(k&2?.5:-.5)*half.y,(k&4?.5:-.5)*half.z}),pos=b.x+at;
                    const double wet=Clamp((level+lx*at.x+ly*at.y-pos.z)/(2.*tall)+.5,0.,1.)*share*.125;
                    const Vec own=b.v+Cross(b.w,at);
                    Vec a;
                    if(wet>0.) {
                        const double lift=b.sink>0.?Gravity/b.sink:Gravity*.45;
                        a={-lx*lift*wet,-ly*lift*wet,lift*wet};
                        const double rub=(1.6+.5*Size(own))*wet/std::max(.18,b.sink>0.?b.sink:.6);
                        a-=Vec{own.x-.12*air.x,own.y-.12*air.y,own.z}*std::min(rub,60.*wet);
                    } else if(b.sink>0. && b.sink<.6) a={(air.x-own.x)*.02*share,(air.y-own.y)*.02*share,0.};
                    b.pull+=a; b.wring+=Cross(at,a)*b.mass;
                }
            }
            b.afloat=true;
        }
    }
    if(b.drag>0. && v>.5) {
        if(b.sail>0.) {
            // A loose panel: the air catches its flat side, so it swings and flutters down.
            const Vec n=b.R.c;
            const double face=Dot(b.v,n);
            b.pull-=n*(b.sail*face*std::abs(face))+b.v*(b.drag*v);
            b.wring+=Cross(b.R.a*(b.form[0].half.x*.3*(Dot(b.v,b.R.a)<0.?-1.:1.)),n)*(-b.mass*b.sail*face*std::abs(face)*.5);
        } else b.pull-=b.v*(b.drag*v);
    }
}

// ---- Finding what touches

// At most four points: the deepest, the farthest from it, and the two that give them the widest foot.
void World::Keep(Touch& t,const Vec* at,const double* gap,int count)
{
    int use[4]={0,0,0,0},kept=0;
    if(count<=4) { for(;kept<count;kept++) use[kept]=kept; }
    else {
        for(int k=1;k<count;k++) if(gap[k]<gap[use[0]]-1.e-4) use[0]=k;
        double far=-1.;
        for(int k=0;k<count;k++) { const Vec d=at[k]-at[use[0]]; if(Dot(d,d)>far) { far=Dot(d,d); use[1]=k; } }
        double most=0.,least=0.;
        use[2]=use[3]=-1;
        for(int k=0;k<count;k++) {
            const double area=Dot(Cross(at[use[1]]-at[use[0]],at[k]-at[use[0]]),t.n);
            if(area>most+1.e-7) { most=area; use[2]=k; }
            if(area<least-1.e-7) { least=area; use[3]=k; }
        }
        kept=2;
        if(use[2]>=0) kept=3; else std::swap(use[2],use[3]);
        if(kept==2 && use[2]>=0) kept=3; else if(kept==3 && use[3]>=0) kept=4;
    }
    t.count=kept;
    const Body& a=bodies[size_t(t.a)];
    for(int k=0;k<kept;k++) {
        Spot& s=t.spot[k];
        s=Spot();
        s.ra=at[use[k]]-a.x; s.rb=t.b>=0?at[use[k]]-bodies[size_t(t.b)].x:Vec{}; s.s0=gap[use[k]];
    }
}

bool World::Meet(int i,int k,uint64_t key,const Form& fa,const Mat& Ra,Vec xa,const Form& fb,const Mat& Rb,Vec xb,double margin,bool block)
{
    Touch t;
    double gap=0.;
    if(!Axis(fa,Ra,xa,fb,Rb,xb,margin,t.n,gap)) return false;
    if(block && t.n.z>-.9) {
        // Where two floors meet, or on a low sill: up and over, not against the edge.
        const double low=Support(fa,Ra,xa,{0.,0.,-1.}).z,top=xb.z+fb.half.z;
        if(top-low<.07) { t.n={0.,0.,-1.}; gap=low-top; }
    }
    Vec pa[8],pb[8],at[12];
    double gaps[12];
    const int na=Face(fa,Ra,xa,t.n,pa),nb=Face(fb,Rb,xb,t.n*-1.,pb);
    int count=na==1 || nb==1?0:Patch(pa,na,pb,nb,t.n,margin,at,gaps);
    if(!count) {
        if(block && t.n.z==-1. && gap>-.07) return false;
        const Vec sa=Support(fa,Ra,xa,t.n),sb=Support(fb,Rb,xb,t.n*-1.);
        at[0]=fa.type==Form::Ball?sa:fb.type==Form::Ball?sb:(sa+sb)*.5; gaps[0]=gap; count=1;
    }
    t.key=key; t.a=i; t.b=k;
    Keep(t,at,gaps,count);
    now.push_back(t);
    return true;
}

void World::Floors(const Game& g,int i)
{
    Body& b=bodies[size_t(i)];
    if(std::abs(b.x.x-b.soilX)+std::abs(b.x.y-b.soilY)>.12 || std::abs(b.x.z-b.soilZ)>.5) {
        const double e=std::max(.3,std::min(1.5,b.reach*.7)),z=b.x.z;
        b.soilX=b.x.x; b.soilY=b.x.y; b.soilZ=z;
        const double h=Soil(g,b.x.x,b.x.y,z),e0=Soil(g,b.x.x+e,b.x.y,z),w0=Soil(g,b.x.x-e,b.x.y,z),n0=Soil(g,b.x.x,b.x.y+e,z),s0=Soil(g,b.x.x,b.x.y-e,z);
        b.soil=h; b.slopeX=(e0-w0)/(2.*e); b.slopeY=(n0-s0)/(2.*e);
        b.soilHigh=std::max({h,e0,w0,n0,s0});
        b.rough=b.reach>1.3 || std::abs(e0+w0-2.*h)>.1 || std::abs(n0+s0-2.*h)>.1 || std::abs(b.slopeX)>1.3 || std::abs(b.slopeY)>1.3;
    }
    b.grounded=false;
    const double margin=.02+(Size(b.v)+Size(b.w)*b.reach)*Beat,low=b.x.z-b.reach;
    const double steep=std::abs(b.slopeX)+std::abs(b.slopeY);
    if(low>b.soilHigh+margin+(b.rough?1.+steep*b.reach:steep*b.reach+.05)) return;
    const Vec up=Unit({-b.slopeX,-b.slopeY,1.});
    for(int p=0;p<b.forms;p++) {
        const Form& f=b.form[p];
        Vec pt[20];
        int n=0;
        if(f.type==Form::Ball) pt[n++]=b.x+b.R*f.off-up*f.half.x;
        else if(f.type==Form::Box) for(int k=0;k<8;k++) pt[n++]=b.At(f.off+Vec{k&1?f.half.x:-f.half.x,k&2?f.half.y:-f.half.y,k&4?f.half.z:-f.half.z});
        else if(const double lean=Dot(b.R.c,up);std::abs(lean)>.8) n=Face(f,b.R,b.x,up*-1.,pt);
        else {
            const Vec out=Unit(b.R.c*lean-up);
            for(int k=0;k<f.rings;k++) pt[n++]=b.x+b.R.c*f.ring[k].z+out*f.ring[k].r;
            // A pole over a hump: feel along it as well.
            for(int k=0;k+1<f.rings;k++) if(const double len=f.ring[k+1].z-f.ring[k].z;len>1.6) {
                const int parts=std::min(6,int(len/1.2));
                for(int j=1;j<parts && n<20;j++) { const double u=double(j)/parts; pt[n++]=b.x+b.R.c*(f.ring[k].z+len*u)+out*(f.ring[k].r+(f.ring[k+1].r-f.ring[k].r)*u); }
            }
        }
        Vec at[20],side; double gap[20],wall[20]; Vec against[20];
        int count=0,stops=0;
        for(int k=0;k<n;k++) {
            double h;
            if(b.rough) {
                h=Soil(g,pt[k].x,pt[k].y,std::max(pt[k].z,b.x.z));
                if(h-pt[k].z>.5 && b.soil<b.x.z+.1 && h>b.soil+.5) {
                    // A cliff, the tall end of a ramp or the side of a quay: that is a wall.
                    const double q=.3,z=b.x.z;
                    const Vec away{Soil(g,pt[k].x-q,pt[k].y,z)-Soil(g,pt[k].x+q,pt[k].y,z),Soil(g,pt[k].x,pt[k].y-q,z)-Soil(g,pt[k].x,pt[k].y+q,z),0.};
                    Vec out=Dot(away,away)>.04?Unit(away):Unit(Vec{b.x.x-pt[k].x,b.x.y-pt[k].y,0.});
                    double deep=.05;
                    while(deep<1.2 && Soil(g,pt[k].x+out.x*deep,pt[k].y+out.y*deep,z)>pt[k].z+.3) deep+=.1;
                    at[19-stops]=pt[k]; wall[stops]=-deep; against[stops++]=out; side+=out;
                    if(stops>7) break;
                    continue;
                }
            } else h=b.soil+b.slopeX*(pt[k].x-b.soilX)+b.slopeY*(pt[k].y-b.soilY);
            const double s=(pt[k].z-h)*up.z;
            if(s<margin && count<12) { at[count]=pt[k]; gap[count++]=s; }
        }
        const uint64_t key=(uint64_t(i)<<36)|0xFFFFFFF00ull|uint64_t(p);
        if(count) {
            Touch t;
            t.key=key; t.a=i; t.n=up*-1.;
            Keep(t,at,gap,count);
            now.push_back(t);
            b.grounded=true;
        }
        if(stops) {
            Touch t;
            t.key=key|16u; t.a=i; t.n=Unit(side)*-1.;
            Vec where[8];
            for(int k=0;k<stops;k++) where[k]=at[19-k];
            Keep(t,where,wall,stops);
            now.push_back(t);
        }
    }
}

void World::Blocks(const Game& g,int i)
{
    const Body b=bodies[size_t(i)];
    const double margin=.02+(Size(b.v)+Size(b.w)*b.reach)*Beat,r=b.reach+margin;
    int seen[24],many=0;
    static const Mat level;
    g.crash.Walls(g.walls).Near(b.x.x,b.x.y,r,[&](int k) {
        const Block& w=g.walls[size_t(k)];
        if(w.top<b.x.z-r || w.low>b.x.z+r || !w.Touches(b.x.x,b.x.y,r)) return;
        for(int j=0;j<many;j++) if(seen[j]==k) return;
        if(many<24) seen[many++]=k;
        // A block without an underside goes on down into the ground.
        const double low=std::max(w.low,std::min(b.x.z,w.top)-b.reach-6.);
        const Form f=BoxForm({w.halfX,w.halfY,std::max(.01,(w.top-low)*.5)});
        Mat own;
        if(w.turn.angle!=0.) { own.a={w.turn.c,w.turn.s,0.}; own.b={-w.turn.s,w.turn.c,0.}; }
        for(int p=0;p<b.forms;p++)
            if(Meet(i,-1,(uint64_t(i)<<36)|((0x8000000ull|uint64_t(k))<<8)|uint64_t(p),b.form[p],b.R,b.x,f,own,{w.x,w.y,(w.top+low)*.5},margin,true) && now.back().n.z<-.6)
                bodies[size_t(i)].grounded=true;
    });
    // Poles and trees that stand.
    g.crash.Posts(b.x.x,b.x.y,r+.3,[&](int k,const Frail& q) {
        if(q.down || q.wall>=0 || q.z>b.x.z+r || q.z+q.high<b.x.z-r || std::abs(q.x-b.x.x)>q.halfX+r || std::abs(q.y-b.x.y)>q.halfY+r) return;
        for(int j=0;j<many;j++) if(seen[j]==-2-k) return;
        if(many<24) seen[many++]=-2-k;
        const bool pole=q.halfX<.6 && q.halfY<.6;
        const Form f=pole?LatheForm({{.14,-q.high*.5},{.1,q.high*.5}}):BoxForm({q.halfX,q.halfY,q.high*.5});
        for(int p=0;p<b.forms;p++)
            Meet(i,-1,(uint64_t(i)<<36)|((0x4000000ull|uint64_t(k))<<8)|uint64_t(p),b.form[p],b.R,b.x,f,level,{q.x,q.y,q.z+q.high*.5},margin,false);
    });
}

void World::Pair(int i,int k)
{
    const Body &a=bodies[size_t(i)],&b=bodies[size_t(k)];
    if(b.tag==Tag::None) return;
    if(b.mover) {
        if(b.tag==Tag::Ride && (a.tag==Tag::Wreck || a.ghost>0.)) return;
        if(b.tag==Tag::Him && (a.tag==Tag::Piece || a.tag==Tag::Wreck || a.ghost>0.)) return;
    } else if(a.tag==Tag::Piece && (b.tag==Tag::Piece || a.ghost>0.)) return;
    else if(b.tag==Tag::Piece && b.ghost>0.) return;
    const Vec d=b.x-a.x;
    const double margin=.02+(Size(b.v-a.v)+Size(a.w)*a.reach+Size(b.w)*b.reach)*Beat,far=a.reach+b.reach+margin;
    if(Dot(d,d)>far*far) return;
    const size_t from=now.size();
    for(int p=0;p<a.forms;p++) for(int q=0;q<b.forms;q++)
        Meet(i,k,(uint64_t(i)<<36)|(uint64_t(k)<<8)|uint64_t(p*2+q),a.form[p],a.R,a.x,b.form[q],b.R,b.x,margin,false);
    // He does not slip under what hangs lower than his head: it stops him, as a beam does.
    if(a.tag==Tag::Piece && b.mover && b.tag>=Tag::Ride) for(size_t j=from;j<now.size();j++) if(now[j].n.z<-.6) { bodies[size_t(i)].atop=k; break; }
    if(b.tag==Tag::Him) for(size_t j=from;j<now.size();j++)
        if(Vec& n=now[j].n;n.z<-.35 && n.x*n.x+n.y*n.y>.01) n=Unit({n.x,n.y,0.});
    if(b.tag>=Tag::Ride) for(size_t j=from;j<now.size();) {
        // What rolls below the body of a car goes out at the other side: its wheels are somebody else's business.
        if(now[j].n.z>.6) { now[j]=now.back(); now.pop_back(); continue; }
        // A bumper is round: what it meets beside the middle goes off to that side.
        Touch& t=now[j++];
        if(const double ahead=Dot(t.n,b.R.a);std::abs(ahead)>.7 && t.count) {
            Vec mid;
            for(int c=0;c<t.count;c++) mid+=t.spot[c].rb;
            t.n=Unit(t.n-b.R.b*(Bumper*Clamp(Dot(mid,b.R.b)/(t.count*std::max(.3,b.form[0].half.y)),-1.,1.)));
        }
    }
    if(now.size()==from || b.mover || b.awake || b.inv<=0.) return;
    bool close=false;
    for(size_t j=from;j<now.size();j++) for(int p=0;p<now[j].count;p++) close|=now[j].spot[p].s0<.01;
    if(close && Dot(a.v,a.v)+Dot(a.w,a.w)*a.reach*a.reach>.03) { const bool by=a.touched; Wake(k); bodies[size_t(k)].touched|=by; }
}

// ---- The solver

void World::Prepare()
{
    // What pushed in the last step pushes again: that keeps a stack standing.
    size_t size=64;
    while(size<old.size()*2+8) size*=2;
    table.assign(size,-1);
    const auto slot=[&](uint64_t key) { return size_t((key*0x9E3779B97F4A7C15ull)>>20)&(size-1); };
    for(size_t k=0;k<old.size();k++) { size_t s=slot(old[k].key); while(table[s]>=0) s=(s+1)&(size-1); table[s]=int(k); }
    touches=int(now.size()); deepest=0.;
    for(Touch& t:now) {
        const Body& a=bodies[size_t(t.a)];
        const Body* b=t.b>=0?&bodies[size_t(t.b)]:nullptr;
        t.t=Unit(std::abs(t.n.z)>.7?Cross(t.n,{0.,1.,0.}):Cross(t.n,{0.,0.,1.}));
        const double fb=b?b->friction:.75;
        t.grip=t.grip2=std::sqrt(a.friction*fb);
        t.bounce=b?std::max(a.bounce,b->bounce):a.bounce;
        if(b && b->mover) t.bounce=std::min(t.bounce,.35);
        t.roll=b?std::max(a.roll,b->roll):a.roll;
        if(a.wheels && a.R.c.z>.75 && t.n.z<-.7 && t.b<0) {
            // On its own wheels: it rolls on forwards, and grips sideways.
            t.t=Unit(a.R.a-t.n*Dot(a.R.a,t.n));
            t.grip=.14; t.grip2=.8; t.bounce=std::min(t.bounce,.12);
        }
        t.u=Cross(t.n,t.t);
        const Touch* was=nullptr;
        for(size_t s=slot(t.key);table[s]>=0;s=(s+1)&(size-1)) if(old[size_t(table[s])].key==t.key) { was=&old[size_t(table[s])]; break; }
        // A sheet of metal between his bumper and a wall does not hold up a car.
        const bool live=b && (b->awake || b->mover) && b->inv>0. && !(a.tag==Tag::Piece && b->mover);
        t.ib=live?b->inv:0.;
        const double ia=a.inv,ib=t.ib,soft=.05+(Size(a.w)*a.reach)*Beat*1.5;
        double loose=(a.I[0]+a.I[1]+a.I[2])/3.+(live?(b->I[0]+b->I[1]+b->I[2])/3.:0.);
        t.mr=loose>0.?1./loose:0.;
        t.spin=was?was->spin:Vec{};
        if(was && Dot(was->n,t.n)<.9) was=nullptr;
        for(int k=0;k<t.count;k++) {
            Spot& s=t.spot[k];
            const auto mass=[&](Vec e) {
                const Vec ca=Cross(s.ra,e),cb=live?Cross(s.rb,e):Vec{};
                const double sum=ia+ib+Dot(ca,a.Ease(ca))+(live?Dot(cb,b->Ease(cb)):0.);
                return sum>0.?1./sum:0.;
            };
            s.mn=mass(t.n); s.mt=mass(t.t); s.mu=mass(t.u);
            const Vec va=a.v+Cross(a.w,s.ra),vb=b && (b->awake || b->mover)?b->v+Cross(b->w,s.rb):Vec{};
            s.v0=Dot(vb-va,t.n);
            deepest=std::min(deepest,s.s0);
            if(was) for(int j=0;j<was->count;j++) {
                const Vec d=was->spot[j].ra-s.ra;
                if(Dot(d,d)<soft*soft) {
                    const Vec rub=was->t*was->spot[j].jt+was->u*was->spot[j].ju;
                    s.jn=was->spot[j].jn; s.jt=Dot(rub,t.t); s.ju=Dot(rub,t.u);
                    break;
                }
            }
        }
        if(!was) t.spin={};
    }
    for(Link& l:links) {
        const Body& b=bodies[size_t(l.body)];
        l.arm=b.R*l.local;
        const Vec p=b.x+l.arm;
        if(l.rope>0.) {
            const Vec d=p-l.at;
            const double far=Size(d);
            l.axis=far>1.e-9?d*(1./far):Vec{0.,0.,-1.}; l.gap=far-l.rope;
            const Vec c=Cross(l.arm,l.axis);
            l.mass=1./(b.inv+Dot(c,b.Ease(c)));
            continue;
        }
        l.drift=p-l.at;
        // The inverse of how easily this point gives way, three by three.
        Vec col[3];
        const Vec e[3]={{1.,0.,0.},{0.,1.,0.},{0.,0.,1.}};
        for(int k=0;k<3;k++) col[k]=e[k]*b.inv+Cross(b.Ease(Cross(l.arm,e[k])),l.arm);
        const double det=Dot(col[0],Cross(col[1],col[2]));
        const double s=std::abs(det)>1.e-18?1./det:0.;
        l.inv[0]=Cross(col[1],col[2])*s; l.inv[1]=Cross(col[2],col[0])*s; l.inv[2]=Cross(col[0],col[1])*s;
    }
}

void World::Solve(bool push,double h)
{
    // A contact is a stiff, well damped spring. That is what keeps ten crates on top of each other quiet.
    const double omega=inner::Tau*55.,a1=2.*4.+h*omega,a2=h*omega*a1,a3=1./(1.+a2);
    const double rate=push?omega/a1:0.,hard=push?a2*a3:1.,give=push?a3:0.;
    for(Link& l:links) {
        Body& b=bodies[size_t(l.body)];
        if(!b.awake) continue;
        const double o2=inner::Tau*60.,b1=2.*3.+h*o2,b2=h*o2*b1,b3=1./(1.+b2);
        const double r2=push?o2/b1:0.,h2=push?b2*b3:1.,g2=push?b3:0.;
        const Vec v=b.v+Cross(b.w,l.arm),moved=b.dp+Cross(b.dr,l.arm);
        if(l.rope>0.) {
            const double c=l.gap+Dot(moved,l.axis);
            double bias=0.;
            double hh=1.,gg=0.;
            if(c<0.) bias=c/h; else { bias=std::min(r2*c,6.); hh=h2; gg=g2; }
            const double j=std::min(0.,l.pull-l.mass*hh*(Dot(v,l.axis)+bias)-gg*l.pull),d=j-l.pull;
            l.pull=j;
            b.v+=l.axis*(d*b.inv); b.w+=b.Ease(Cross(l.arm,l.axis*d));
            continue;
        }
        const Vec want=(v+(l.drift+moved)*r2)*-1.;
        const Vec j=Vec{Dot(l.inv[0],want),Dot(l.inv[1],want),Dot(l.inv[2],want)}*h2-l.push*g2;
        l.push+=j;
        b.v+=j*b.inv; b.w+=b.Ease(Cross(l.arm,j));
    }
    for(Touch& t:now) {
        Body& a=bodies[size_t(t.a)];
        Body* b=t.b>=0?&bodies[size_t(t.b)]:nullptr;
        const bool live=b && (b->awake || b->mover),yields=t.ib>0.;
        const double ib=t.ib;
        Vec va=a.v,wa=a.w,vb=live?b->v:Vec{},wb=live?b->w:Vec{};
        const bool fixed=!yields;
        double total=0.;
        for(int k=0;k<t.count;k++) {
            Spot& s=t.spot[k];
            // Rubbing first, with what weighed on it a moment ago.
            const Vec rel=vb+Cross(wb,s.rb)-va-Cross(wa,s.ra);
            double jt=s.jt-s.mt*Dot(rel,t.t),ju=s.ju-s.mu*Dot(rel,t.u);
            const double most=t.grip*s.jn,most2=t.grip2*s.jn;
            if(t.grip==t.grip2) { const double size=std::sqrt(jt*jt+ju*ju); if(size>most) { const double f=size>0.?most/size:0.; jt*=f; ju*=f; } }
            else { jt=Clamp(jt,-most,most); ju=Clamp(ju,-most2,most2); }
            const Vec j=t.t*(jt-s.jt)+t.u*(ju-s.ju);
            s.jt=jt; s.ju=ju;
            va-=j*a.inv; wa-=a.Ease(Cross(s.ra,j));
            if(yields) { vb+=j*ib; wb+=b->Ease(Cross(s.rb,j)); }
        }
        for(int k=0;k<t.count;k++) {
            Spot& s=t.spot[k];
            const Vec rel=vb+Cross(wb,s.rb)-va-Cross(wa,s.ra);
            const Vec moved=(live?b->dp+Cross(b->dr,s.rb):Vec{})-a.dp-Cross(a.dr,s.ra);
            const double sep=s.s0+Dot(moved,t.n);
            double bias=0.,hh=1.,gg=0.;
            if(sep>0.) bias=sep/h;
            else if(push) { bias=std::max(rate*(fixed?1.4:1.)*std::min(0.,sep+Slop),-Shove); hh=hard; gg=give; }
            const double j=std::max(0.,s.jn-s.mn*hh*(Dot(rel,t.n)+bias)-gg*s.jn),d=j-s.jn;
            s.jn=j; s.top=std::max(s.top,j); total+=j;
            const Vec p=t.n*d;
            va-=p*a.inv; wa-=a.Ease(Cross(s.ra,p));
            if(yields) { vb+=p*ib; wb+=b->Ease(Cross(s.rb,p)); }
        }
        if(t.roll>0.) {
            // What is round stops rolling in the end.
            const Vec want=t.spin-(wb-wa)*t.mr;
            const double size=Size(want),most=t.roll*total;
            const Vec next=size>most?want*(size>0.?most/size:0.):want,d=next-t.spin;
            t.spin=next;
            wa-=a.Ease(d);
            if(yields) wb+=b->Ease(d);
        }
        a.v=va; a.w=wa;
        if(yields) { b->v=vb; b->w=wb; }
    }
}

// A bounce is what is left of the speed they met with.
void World::Rest()
{
    for(Touch& t:now) {
        Body& a=bodies[size_t(t.a)];
        Body* b=t.b>=0?&bodies[size_t(t.b)]:nullptr;
        const bool live=b && (b->awake || b->mover);
        for(int k=0;k<t.count;k++) {
            Spot& s=t.spot[k];
            if(s.top<=0.) continue;
            if(-s.v0>a.bump) { a.bump=-s.v0; a.bumper=t.b; }
            if(live && -s.v0>b->bump) { b->bump=-s.v0; b->bumper=t.a; }
            if(live && !b->mover && s.v0<-.35 && a.touched!=b->touched) a.touched=b->touched=true;     // and so it goes through the whole pile
            if(t.bounce<=0. || s.v0>-1.1) continue;
            const Vec rel=(live?b->v+Cross(b->w,s.rb):Vec{})-a.v-Cross(a.w,s.ra);
            const double j=std::max(0.,s.jn-s.mn*(Dot(rel,t.n)+t.bounce*s.v0)),d=j-s.jn;
            s.jn=j;
            const Vec p=t.n*d;
            a.v-=p*a.inv; a.w-=a.Ease(Cross(s.ra,p));
            if(t.ib>0.) { b->v+=p*t.ib; b->w+=b->Ease(Cross(s.rb,p)); }
        }
    }
}

void World::Step(const Game& g)
{
    ++steps;
    std::swap(now,old);
    now.clear();
    const int stamp=++marks;
    // Whatever drives along wakes what it runs into.
    for(size_t n=0;n<large.size();n++) {
        const int m=large[n];
        const Body b=bodies[size_t(m)];
        if(!b.mover || Dot(b.v,b.v)<.01) continue;
        stack.clear();
        std::vector<int> hit;
        Near(b.x.x,b.x.y,b.reach+Small+.5,[&](int k) {
            const Body& o=bodies[size_t(k)];
            if(o.awake || o.mover || o.inv<=0. || o.tag==Tag::None || (o.ghost>0. && b.tag<=Tag::Ride) || (b.tag==Tag::Him && o.tag==Tag::Wreck)) return;
            const double far=b.reach+o.reach+.1;
            const Vec d=o.x-b.x;
            if(Dot(d,d)>far*far) return;
            Vec e; double gap;
            for(int p=0;p<b.forms;p++) for(int q=0;q<o.forms;q++)
                if(Axis(b.form[p],b.R,b.x,o.form[q],o.R,o.x,.03+Size(b.v)*Beat,e,gap) && (b.tag<Tag::Ride || e.z>-.6)) { hit.push_back(k); return; }
        });
        const bool his=b.tag==Tag::Him || b.tag==Tag::Ride || (b.tag==Tag::Parked && b.id>=1200 && Dot(b.v,b.v)>.1);       // or one of the wagons he pulls, or the animal he rides, 1200 (IslandCrash.cpp)
        for(int k:hit) { Wake(k); bodies[size_t(k)].touched|=his; }
    }
    for(size_t n=0;n<list.size();n++) {
        const int i=list[n];
        Weather(g,bodies[size_t(i)]);
        bodies[size_t(i)].mark=stamp;
        bodies[size_t(i)].bump=0.; bodies[size_t(i)].bumper=-1;
        const size_t from=now.size();
        Floors(g,i);
        Blocks(g,i);
        if(const Body& o=bodies[size_t(i)];o.foot>-1.e8) for(size_t j=from;j<now.size();j++) {
            Touch& t=now[j];
            int kept=0;
            for(int k=0;k<t.count;k++) if(o.R.Back(t.spot[k].ra).z>o.foot) t.spot[kept++]=t.spot[k];
            t.count=kept;
        }
        const Vec at=bodies[size_t(i)].x;
        const double far=bodies[size_t(i)].reach+Small+Size(bodies[size_t(i)].v)*Beat+.1;
        // A body that wakes up here comes into the list, and has its turn later on.
        Near(at.x,at.y,far,[&](int k) { if(k!=i && (bodies[size_t(k)].mark!=stamp || bodies[size_t(k)].mover)) Pair(i,k); });
    }
    if(list.empty()) return;
    Prepare();
    for(int i:list) { Body& b=bodies[size_t(i)]; b.dp=b.dr={}; b.wring=b.Ease(b.wring); }
    for(int m:large) if(Body& b=bodies[size_t(m)];b.mover) { b.dp=b.dr={}; b.bump=0.; }
    constexpr double h=Beat/Halves;
    for(int part=0;part<Halves;part++) {
        for(int i:list) { Body& b=bodies[size_t(i)]; b.v+=b.pull*h; b.w+=b.wring*h; }
        for(Link& l:links) {
            Body& b=bodies[size_t(l.body)];
            if(!b.awake) continue;
            const Vec j=l.rope>0.?l.axis*l.pull:l.push;
            b.v+=j*b.inv; b.w+=b.Ease(Cross(l.arm,j));
        }
        for(Touch& t:now) {
            Body& a=bodies[size_t(t.a)];
            Body* b=t.b>=0?&bodies[size_t(t.b)]:nullptr;
            const bool live=t.ib>0.;
            for(int k=0;k<t.count;k++) {
                const Spot& s=t.spot[k];
                const Vec j=t.n*s.jn+t.t*s.jt+t.u*s.ju;
                a.v-=j*a.inv; a.w-=a.Ease(Cross(s.ra,j));
                if(live) { b->v+=j*b->inv; b->w+=b->Ease(Cross(s.rb,j)); }
            }
            if(t.roll>0.) { a.w-=a.Ease(t.spin); if(live) b->w+=b->Ease(t.spin); }
        }
        Solve(true,h);
        for(int i:list) { Body& b=bodies[size_t(i)]; b.dp+=b.v*h; b.dr+=b.w*h; }
        for(int m:large) if(Body& b=bodies[size_t(m)];b.mover) { b.dp+=b.v*h; b.dr+=b.w*h; }
        Solve(false,h);
    }
    Rest();
    // Where they are now, and who is at rest.
    if(root.size()<bodies.size()) root.resize(bodies.size());
    for(int i:list) {
        Body& b=bodies[size_t(i)];
        b.x+=b.dp; b.q=Spun(b.q,b.dr); b.Refresh();
        if(const double w=Size(b.w);w>32.) b.w=b.w*(32./w);
        if(const double v=Size(b.v);v>90.) b.v=b.v*(90./v);
        b.w=b.w*(1.-.06*Beat);
        const double pace=std::sqrt(Dot(b.v,b.v))+.5*Size(b.w)*b.reach;
        b.calm=pace<Still && !b.afloat?b.calm+Beat:0.;
        root[size_t(i)]=i;
        Settle(i);
        if(b.x.z<-60.) b.calm=9.;
    }
    for(int m:large) if(Body& b=bodies[size_t(m)];b.mover) { b.x+=b.dp; if(Dot(b.dr,b.dr)>0.) { b.q=Spun(b.q,b.dr); b.Refresh(); } }
    const auto find=[&](int i) { while(root[size_t(i)]!=i) i=root[size_t(i)]=root[size_t(root[size_t(i)])]; return i; };
    for(const Touch& t:now) if(t.b>=0 && bodies[size_t(t.b)].awake && t.count) {
        bool holds=false;
        for(int k=0;k<t.count;k++) holds|=t.spot[k].jn>0.;
        if(!holds) continue;
        const int a=find(t.a),b=find(t.b);
        if(a!=b) root[size_t(a)]=b;
    }
    for(int i:list) if(const int r=find(i);r!=i) bodies[size_t(r)].calm=std::min(bodies[size_t(r)].calm,bodies[size_t(i)].calm);
    for(int i:list) if(const int r=find(i);r!=i && bodies[size_t(r)].calm<.5) bodies[size_t(i)].mark=-1;
    size_t kept=0;
    for(int i:list) {
        Body& b=bodies[size_t(i)];
        const bool rests=b.calm>=.5 && b.mark!=-1;
        if(!rests) { list[kept++]=i; continue; }
        b.awake=false; b.v=b.w={}; b.touched=false;
    }
    list.resize(kept);
}
}
}
