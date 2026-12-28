// What drives, taxies, lifts and flies on the working places: see IslandWerf.h. Engine-free, tested by Tests/Werf.cpp.
#include "IslandSim.h"
#include "IslandHal.inl"
#include <algorithm>
#include <cmath>

namespace island
{
namespace werf
{
constexpr double PI_=3.14159265358979323846;
double Turned(double a) { while(a>PI_) a-=2.*PI_; while(a<-PI_) a+=2.*PI_; return a; }
double Glad(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
static double Toward(double from,double to,double step) { return from<to?std::min(to,from+step):std::max(to,from-step); }

static void Measure(Way& w)
{
    w.far.assign(w.p.size(),0.);
    for(size_t i=1;i<w.p.size();i++) w.far[i]=w.far[i-1]+std::sqrt(std::pow(w.p[i].x-w.p[i-1].x,2.)+std::pow(w.p[i].y-w.p[i-1].y,2.)+std::pow(w.p[i].z-w.p[i-1].z,2.));
}

static void Lay(Way& w,const std::vector<V>& c,const std::vector<double>& round,bool closed)
{
    w.loop=closed; w.p.clear();
    const int n=int(c.size());
    for(int i=0;i<n;i++) {
        const V &b=c[size_t(i)],&a=c[size_t((i+n-1)%n)],&d=c[size_t((i+1)%n)];
        if(!closed && (i==0 || i==n-1)) { w.p.push_back(b); continue; }
        const double la=std::hypot(b.x-a.x,b.y-a.y),ld=std::hypot(d.x-b.x,d.y-b.y);
        const double ux=(b.x-a.x)/la,uy=(b.y-a.y)/la,vx=(d.x-b.x)/ld,vy=(d.y-b.y)/ld;
        const double turn=std::abs(Turned(std::atan2(vy,vx)-std::atan2(uy,ux)));
        if(turn<.02) { w.p.push_back(b); continue; }
        // An arc that touches both lines.
        const double r=round[size_t(i)],cut=std::min({r*std::tan(turn*.5),la*.5,ld*.5}),real=cut/std::tan(turn*.5);
        const double side=ux*vy-uy*vx>0.?1.:-1.,sx=b.x-ux*cut,sy=b.y-uy*cut,mx=sx-uy*side*real,my=sy+ux*side*real,from=std::atan2(sy-my,sx-mx);
        const int k=std::max(4,int(turn*real/std::max(.8,real*.09)));
        for(int j=0;j<=k;j++) { const double t=double(j)/k,q=from+side*turn*t; w.p.push_back({mx+real*std::cos(q),my+real*std::sin(q),b.z+(t<.5?(a.z-b.z)*(cut/la)*(1.-2.*t):(d.z-b.z)*(cut/ld)*(2.*t-1.))}); }
    }
    if(closed) w.p.push_back(w.p.front());
    Measure(w);
}
void Way::Set(const std::vector<V>& corners,double round,bool closed) { Lay(*this,corners,std::vector<double>(corners.size(),round),closed); }
void Way::Trace(const std::vector<V>& points) { p=points; loop=true; p.push_back(p.front()); Measure(*this); }

At Way::On(double s) const
{
    At a; if(p.size()<2) return a;
    const double whole=far.back();
    if(loop) s-=whole*std::floor(s/whole); else s=std::clamp(s,0.,whole);
    size_t i=size_t(std::upper_bound(far.begin(),far.end(),s)-far.begin()); i=std::clamp<size_t>(i,1,p.size()-1);
    const double long_=std::max(1e-9,far[i]-far[i-1]),t=(s-far[i-1])/long_;
    const V &q=p[i-1],&r=p[i];
    a.x=q.x+(r.x-q.x)*t; a.y=q.y+(r.y-q.y)*t; a.z=q.z+(r.z-q.z)*t; a.yaw=std::atan2(r.y-q.y,r.x-q.x); a.pitch=std::asin(std::clamp((r.z-q.z)/long_,-1.,1.));
    return a;
}

double Table::S(double t) const
{
    if(s.empty()) return 0.;
    t-=round*std::floor(t/round);
    const double q=t/step; const size_t i=std::min(size_t(q),s.size()-1),j=std::min(i+1,s.size()-1);
    return s[i]+(s[j]-s[i])*(q-std::floor(q));
}
double Table::Pace(double t) const { return (S(std::min(t+.05,round-1e-6))-S(std::max(0.,t-.05)))/.1; }

// How fast it goes where: never faster than `top` allows at any place, with gentle starts and stops, and a rest at every halt.
static std::vector<double> Drive(double whole,const std::vector<Halt>& halts,double up,double down,double step,const std::vector<double>& limit,double grid)
{
    const size_t n=limit.size(); std::vector<double> v=limit;
    std::vector<double> rest(n,0.);
    for(const Halt& h:halts) { const size_t i=std::min(n-1,size_t(h.s/grid+.5)); v[i]=0.; rest[i]+=h.rest; }
    for(size_t i=1;i<n;i++) v[i]=std::min(v[i],std::sqrt(v[i-1]*v[i-1]+2.*up*grid));
    for(size_t i=n-1;i-->0;) v[i]=std::min(v[i],std::sqrt(v[i+1]*v[i+1]+2.*down*grid));
    std::vector<double> out{0.}; double t=0.,next=step;
    for(size_t i=0;i+1<n;i++) {
        const double here=double(i)*grid;
        for(t+=rest[i];next<=t;next+=step) out.push_back(here);
        const double took=2.*grid/std::max(.25,v[i]+v[i+1]);
        for(const double begun=t;next<=begun+took;next+=step) out.push_back(std::min(whole,here+grid*(next-begun)/took));
        t+=took;
    }
    for(t+=rest[n-1];next<=t;next+=step) out.push_back(whole);
    return out;
}

using Pendel_=island::Pendel;
const Shape& Of(What w)
{
    static const Shape all[]={{1.5,1.7,.78,2.1,0.},{4.2,4.2,1.2,2.9,0.},{4.7,10.4,1.28,3.5,0.},{4.6,4.6,2.5,11.,0.},{2.3,1.3,.70,2.2,0.},{Pendel_::Nose,Pendel_::Tail,Pendel_::Half,2.4,0.},{island::veer::Nose,island::veer::Tail,island::veer::Half,3.4,0.},{island::spook::Nose,island::spook::Tail,island::spook::Half,1.3,0.}};
    return all[size_t(w)];
}
// A wagon of the baggage train: he can stand on its floor.
constexpr double CartFront=1.55,CartHalf=.80,CartDeck=.575,CartGap=3.75;

At Rider::Pose(int wagon) const
{
    // The front and the back of it lie on the way; what is between them cuts the corner a little, as real wheels do.
    const Shape& k=Of(what);
    const double mid=s-(wagon?(what==What::Pendel || what==What::Spook?gap:3.45)+(wagon-1)*gap:0.),fore=wagon?1.2:k.front*.62,aft=wagon?1.2:k.back*.62;
    const At a=way.On(mid+fore),b=way.On(mid-aft);
    At q; const double t=aft/(fore+aft);
    q.x=b.x+(a.x-b.x)*t; q.y=b.y+(a.y-b.y)*t; q.z=b.z+(a.z-b.z)*t; q.yaw=std::atan2(a.y-b.y,a.x-b.x);
    return q;
}

void Plan(Rider& r,double round,double up,double down)
{
    const double whole=r.way.Long(); const double grid=.25; const size_t n=size_t(whole/grid)+1;
    std::vector<double> limit(n,r.top);
    for(size_t i=0;i<n;i++) {                                   // slower in the bends
        const double s=double(i)*grid,bend=std::abs(Turned(r.way.On(s+1.6).yaw-r.way.On(s-1.6).yaw))/3.2;
        if(bend>.01) limit[i]=std::min(r.top,std::sqrt(1.5/bend));
    }
    limit[0]=0.;                                                // every round begins and ends with a rest
    r.when.step=.1; r.when.s=Drive(whole,r.halts,up,down,.1,limit,grid);
    const double took=double(r.when.s.size())*.1; r.when.round=std::max(round,took+.1);
    r.when.s.resize(size_t(r.when.round*10.)+1,whole);
}
}

using namespace werf;

// ------------------------------------------------------------------ laying out
void Werf::Settle(const Game& g)
{
    sloop.Settle(g);
    if(ready) return;
    ready=true;
    const double z=3.012,run=3.07,lane=3.035;
    // The plane. Back from its stand onto the taxiway, nose to the east; to the end of the runway, off to the west, round over the sea and the old town,
    // in from the west, and back to where it stood.
    jet.push.Set({{StandX,StandY,z},{StandX,at::VY(-27.),z},{StandX-26.,at::VY(-27.),z}},13.,false);
    const double back=StandX-22.;
    const std::vector<V> c={{back,at::VY(-27.),lane},{TurnX,at::VY(-27.),lane},{TurnX,at::VY(0.),run},{at::VX(-760.),at::VY(0.),run},{at::VX(-760.),at::VY(900.),run},{at::VX(-1900.),at::VY(900.),run},{at::VX(-1900.),at::VY(0.),run},{TurnX,at::VY(0.),run},{TurnX,at::VY(-27.),lane},{StandX,at::VY(-27.),lane},{StandX,StandY-12.,z}};
    Lay(jet.way,c,{0.,12.,12.,330.,330.,330.,330.,12.,12.,12.,0.},false);
    // Where it leaves the ground and where it comes down, along the way.
    double up=0.,down=0.; const double whole=jet.way.Long();
    bool west=false;
    for(double s=0.;s<whole;s+=1.) { const At a=jet.way.On(s); if(std::abs(a.y-LineY)<.5) { if(!west && a.x<at::VX(395.)) { up=s; west=true; } if(west && std::cos(a.yaw)>.5 && a.x>at::VX(326.) && down==0.) down=s; } }
    jet.lift=up; jet.touch=down; jet.stop=whole-12.;
    // How high it flies: well over the land that is there, no steeper than is pleasant.
    const double grid=10.; const size_t n=size_t(whole/grid)+2; std::vector<double> high(n,0.);
    for(size_t i=0;i<n;i++) {
        const double s=double(i)*grid; if(s<up || s>down) continue;
        const At a=jet.way.On(s); double most=0.;
        for(double q:{-140.,-60.,0.,60.,140.}) for(double w:{-60.,0.,60.}) most=std::max(most,Terrain(a.x-q*std::sin(a.yaw)+w*std::cos(a.yaw),a.y+q*std::cos(a.yaw)+w*std::sin(a.yaw)));
        high[i]=std::max(135.,most+75.);
    }
    for(size_t i=1;i<n;i++) high[i]=std::max(high[i],high[i-1]-.10*grid);
    for(size_t i=n-1;i-->0;) high[i]=std::max(high[i],high[i+1]-.15*grid);
    for(size_t i=0;i<n;i++) { const double s=double(i)*grid; high[i]=s<up || s>down?0.:std::min({high[i],(s-up)*.165,(down-s)*.085}); }
    for(int k=0;k<8;k++) { std::vector<double> soft=high; for(size_t i=2;i+2<n;i++) soft[i]=(high[i-2]+high[i-1]+high[i]+high[i+1]+high[i+2])/5.; high=soft; }
    std::vector<V> fine; double s0=0.;
    for(double s=0.;s<whole;s+=(s>up-60. && s<down+60.?4.:1.)) { At a=jet.way.On(s); const double q=s/grid; const size_t i=size_t(q); const double h=high[i]+(high[i+1]-high[i])*(q-std::floor(q)); fine.push_back({a.x,a.y,a.z+std::max(0.,h)}); s0=s; }
    (void)s0; fine.push_back({jet.way.p.back().x,jet.way.p.back().y,z});
    jet.way.p=fine; Measure(jet.way);
    jet.touch+=jet.way.Long()-whole; jet.stop=jet.way.Long()-13.; while(jet.way.On(jet.stop).y>StandY) jet.stop+=.01;      // climbing and coming down made it longer
    // How fast.
    const double g2=1.; const size_t m=size_t(jet.stop/g2)+1; std::vector<double> limit(m,8.);
    for(size_t i=0;i<m;i++) {
        const double s=double(i)*g2; const At a=jet.way.On(s);
        const double bend=std::abs(Turned(jet.way.On(s+3.).yaw-jet.way.On(s-3.).yaw))/6.;
        const bool strip=std::abs(a.y-LineY)<.6 && a.x<TurnX-14.;
        if(s>up-1. && s<down+1.) limit[i]=s>down-260.?47.+(down-s)*.09:74.; else if(strip) limit[i]=s<up?74.:std::max(7.,47.-(s-down)*.162); else limit[i]=bend>.01?4.6:8.;
    }
    limit[0]=0.; limit[m-1]=0.;
    jet.when.step=.1; jet.when.s=Drive(jet.stop,{{0.,11.}},5.6,3.2,.1,limit,g2);        // the tug has to get out of the way first
    const double fly=double(jet.when.s.size())*.1; jet.when.round=fly+1.;
    jet.standFor=std::max(70.,JetRound-fly-jet.pushFor-2.); jet.pushLong=std::abs(jet.push.Long()-4.);
    // Somebody on the runway: over it, and round once more.
    jet.join=jet.touch-1400.; while(jet.way.On(jet.join).x<at::VX(-1000.)) jet.join+=.25;
    { const At in=jet.way.On(jet.join); Lay(jet.loop,{{at::VX(560.),at::VY(0.),20.},{at::VX(1010.),at::VY(0.),95.},{at::VX(1010.),at::VY(760.),135.},{at::VX(-1500.),at::VY(760.),135.},{at::VX(-1500.),at::VY(0.),135.},{in.x,in.y,in.z}},{0.,300.,300.,300.,300.,0.},false); }

    // The baggage train: from the belt of the hall to the hold and back.
    Rider train; train.what=What::Train; train.wagons=3; train.gap=CartGap; train.top=4.6; train.colour=0;
    train.way.Set({{at::VX(466.),at::VY(-45.4),z},{at::VX(474.),at::VY(-41.4),lane},{at::VX(510.6),at::VY(-41.4),lane},{at::VX(510.6),at::VY(-71.),z},{at::VX(518.),at::VY(-75.),z},{at::VX(526.),at::VY(-68.),z},{at::VX(526.),at::VY(-38.2),lane},{at::VX(458.),at::VY(-38.2),lane},{at::VX(453.),at::VY(-42.),z},{at::VX(456.),at::VY(-45.4),z}},4.2,true);
    const auto Near_=[](const Way& w,double x,double y) { double best=1e9,at=0.; for(double s=0.;s<w.Long();s+=.25) { const At a=w.On(s); const double d=std::hypot(a.x-x,a.y-y); if(d<best) { best=d; at=s; } } return at; };
    train.halts={{Near_(train.way,at::VX(510.6),at::VY(-60.3))+3.45+CartGap,15.},{Near_(train.way,at::VX(463.5),at::VY(-45.4)),11.}};
    Plan(train,100.); riders.push_back(train);
    // The fuel lorry: between the second stand and its tank.
    Rider tank; tank.what=What::Tank; tank.top=6.; tank.colour=1;
    tank.way.Set({{at::VX(535.),at::VY(-49.5),z},{at::VX(588.),at::VY(-49.5),z},{at::VX(596.),at::VY(-57.),z},{at::VX(590.),at::VY(-70.),z},{at::VX(545.),at::VY(-71.),z},{at::VX(535.),at::VY(-64.),z}},7.,true);
    tank.halts={{Near_(tank.way,at::VX(562.),at::VY(-70.6)),24.},{Near_(tank.way,at::VX(560.),at::VY(-49.5)),6.}};
    Plan(tank,75.); tank.phase=20.; riders.push_back(tank);

    // The port. The quay runs north to south, the water lies to the west.
    const double E=PortEdge,Y=PortY,kade=3.09;
    lifters[0].y=Y-58.; lifters[0].phase=0.; lifters[1].y=Y-6.; lifters[1].phase=32.;
    for(int i=0;i<4;i++) {
        Rider lorry; lorry.what=What::Truck; lorry.top=8.; lorry.colour=i;
        lorry.way.Set({{E+10.4,Y-150.,kade},{E+10.4,Y+108.,kade},{E+22.,Y+120.,kade},{E+34.,Y+108.,kade},{E+34.,Y-150.,kade},{E+22.,Y-162.,kade}},11.,true);
        lorry.halts={{Near_(lorry.way,E+10.4,lifters[size_t(i%2)].y+LorryBed),17.},{Near_(lorry.way,E+34.,Y+HallY-LorryBed),14.}};
        Plan(lorry,128.); lorry.phase=0.;
        // It stands under its crane when the box comes down (between 36 and 50 of the round of that crane).
        double there=0.; const double want=lorry.halts[0].s; while(there<lorry.when.round && lorry.when.S(there)<want-.05) there+=.1;
        lorry.phase=there-33.+(i%2?32.:0.)+(i/2)*HoistRound; riders.push_back(lorry);
    }
    for(int i=0;i<2;i++) {
        Rider high_; high_.what=What::Straddle; high_.top=5.5; high_.colour=i;
        const double y0=i?Y+20.:Y-128.,y1=i?Y+92.:Y-40.;
        high_.way.Set({{E+44.,y0,kade},{E+44.,y1,kade},{E+54.,y1+8.,kade},{E+64.,y1,kade},{E+64.,y0,kade},{E+54.,y0-8.,kade}},8.,true);
        high_.halts={{Near_(high_.way,E+44.,(y0+y1)*.5),9.},{Near_(high_.way,E+64.,(y0+y1)*.5+8.),9.}};
        Plan(high_,64.); high_.phase=i*17.; riders.push_back(high_);
    }
    for(int i=0;i<2;i++) {
        Rider fork; fork.what=What::Fork; fork.top=3.6; fork.colour=i;
        const double x=E+116.,y=Y-70.+i*150.;
        fork.way.Set({{x,y-12.,kade},{x+9.,y-12.,kade},{x+9.,y+12.,kade},{x,y+12.,kade}},3.,true);
        fork.halts={{Near_(fork.way,x+9.,y),6.},{Near_(fork.way,x,y),5.}};
        Plan(fork,40.); fork.phase=i*13.; riders.push_back(fork);
    }
    pendel.Lay(*this); veer::Lay(*this); spook::Lay(*this);
    for(Rider& r:riders) r.s=r.when.S(clock+r.phase);
    // The boxes of his own crane: on the quay behind it.
    for(int i=0;i<7;i++) boxes.push_back({E+25.5,Y+40.+(i%3)*13.6-6.,kade+(i>=6?2.6:i>=3 && i<5?2.6:0.),PI_*.5,i,false,0.});
    boxes[5]={E+ShipX,Y+46.,ShipDeck,PI_*.5,5,false,0.};
    jet.at=jet.push.On(0.); jet.at.yaw=-PI_*.5;              // on its stand from the first moment, not at the origin of the map
}

// ------------------------------------------------------------------ who is in the way
void Werf::Look(const Game& g)
{
    const Pose& p=g.fleet[size_t(g.active)];
    him={p.x,p.y,p.z,p.speed,p.yaw,g.active==Foot?.32:g.Ride().length*.5,g.active==Foot,g.airborne && g.active!=Foot};
    const auto Close=[&](double x,double y,double r) { return std::hypot(p.x-x,p.y-y)<r; };
    awakeField=Close(at::VX(480.),at::VY(-20.),420.); awakePort=Close(PortEdge+60.,PortY,380.);
    blobs.clear();
    if(on==None && (!him.flies || him.z<9.)) blobs.push_back({him.x,him.y,him.size,him.z});       // in the plane he is not in its way
    for(const V& o:others) blobs.push_back({o.x,o.y,.6,o.z});
    for(size_t i=0;i<g.fleet.size();i++) {
        if(int(i)==g.active || i==size_t(Foot)) continue;
        const Pose& q=g.fleet[i];
        if((awakeField && ((std::abs(q.x-at::VX(480.))<170. && std::abs(q.y-at::VY(-20.))<90.) || (std::abs(q.x-Pendel::X(945.))<165. && std::abs(q.y-Pendel::Y(-1077.))<160.))) || (awakePort && std::abs(q.x-PortEdge-60.)<110. && std::abs(q.y-PortY)<240.)) blobs.push_back({q.x,q.y,g.Ride(Vehicle(i)).length*.42,q.z});
    }
    // The boats between the islands and the train of the ghosts: awake when he is near one; what he left lying in the water is in their way too.
    awakeRide=false; for(const Rider& r:riders) if(veer::Mine(r.what)) { const At q=r.Pose(); if(!Close(q.x,q.y,260.)) continue; awakeRide=true; if(r.what==What::Veer) for(size_t i=0;i<g.fleet.size();i++) if(int(i)!=g.active && i!=size_t(Foot)) { const Pose& f=g.fleet[i]; if(f.z<.7 && std::abs(f.x-q.x)<60. && std::abs(f.y-q.y)<60.) blobs.push_back({f.x,f.y,g.Ride(Vehicle(i)).length*.42,f.z}); } }
    for(Rider& r:riders) if(r.what==What::Veer) { const At q=r.Pose(); r.room=Close(q.x,q.y,320.)?veer::Clear(g,r):1.e9; }
    for(const Box& b:boxes) if(!b.held && b.z<7.) for(double k:{-4.4,0.,4.4}) blobs.push_back({b.x+k*std::cos(b.yaw),b.y+k*std::sin(b.yaw),1.4,b.z});
}

// Is something within `reach` metres before its front? `gap`: how far it is.
bool Werf::Taken(const At& a,double front,double half,double reach,double& gap,bool boards) const
{
    const double c=std::cos(a.yaw),s=std::sin(a.yaw); bool any=false;
    for(const Blob& b:blobs) {
        if(b.z>a.z+3.2 || b.z<a.z-2.) continue;
        const double dx=b.x-a.x,dy=b.y-a.y,along=dx*c+dy*s-front,off=std::abs(dy*c-dx*s);
        if(boards && b.z>a.z+.2 && along<.1 && off<half+.1) continue;      // he is aboard
        if(off>half+b.r+.35 || along<-front*.6 || along-b.r>reach) continue;
        any=true; gap=std::min(gap,std::max(0.,along-b.r));
    }
    return any;
}

void Werf::Run(Game&,Rider& r,int i,double dt)
{
    const Shape& k=Of(r.what); const double whole=r.way.Long(),t=clock+r.phase;
    // Where it ought to be. When it was held up it makes up for that, a little faster than usual.
    double off=r.when.S(t)-r.s; off-=whole*std::floor((off+6.)/whole);        // held up for long it is far behind, never far ahead: then it would wait
    const double u=t-r.when.round*std::floor(t/r.when.round); double want=std::clamp(r.when.Pace(u)+off*.7,0.,r.top*(off>3.?r.what==What::Pendel || veer::Mine(r.what)?1.2:1.5:1.12));
    const At a=r.Pose();
    double gap=1e9;
    const double see=2.6+r.v*r.v/6.+r.v*.5;
    const bool boards=veer::Mine(r.what); if(r.what==What::Veer) { sea.clear(); for(const Blob& b:blobs) if(b.z<.7) sea.push_back(b); blobs.swap(sea); }      // who stands on a jetty is not in the way of a boat
    bool taken=Taken(a,k.front,k.half,see,gap,boards);
    // And along the way itself: in a bend somebody may stand where the nose does not point yet.
    for(double d=0.;d<see;d+=.7) { const At q=r.way.On(r.s+k.front+d); for(const Blob& b:blobs) if(b.z<q.z+3.2 && b.z>q.z-2. && std::hypot(b.x-q.x,b.y-q.y)<k.half+b.r+.3 && !(boards && b.z>a.z+.2 && (b.x-a.x)*std::cos(a.yaw)+(b.y-a.y)*std::sin(a.yaw)<k.front+.1)) { taken=true; gap=std::min(gap,std::max(0.,d-b.r*.5)); } }
    if(r.what==What::Veer) blobs.swap(sea);
    if(r.what==What::Train || r.what==What::Tank) {              // the tug on its way back goes first
        const At q=Tug(); if(jet.leg==Jet::Push || jet.leg==Jet::Out) for(double d=0.;d<see+3.;d+=1.) { const At w=r.way.On(r.s+k.front+d); if(std::hypot(q.x-w.x,q.y-w.y)<4.6) want=std::min(want,d<2.?0.:std::sqrt(2.*2.4*(d-1.5))); }
    }
    if(r.what==What::Pendel) want=std::min(want,pendel.Most(*this,r,{him.x,him.y,him.speed,him.foot && !him.flies && on==None,cut==i},dt));
    if(boards) want=std::min(want,veer::Most(*this,r,{him.x,him.y,him.speed,him.foot && !him.flies && on==None,cut==i},dt));
    if(taken) {
        want=std::min(want,gap<1.3?0.:std::sqrt(2.*2.4*(gap-1.2)));
        if(off>1.2 && r.v<.3) { r.blocked+=dt; r.look=std::min(1.,r.look+dt*2.); }
        if(r.blocked>1.6 && r.toot<=0.) { Tell(r.blocked<3.?Say::Wave:Say::Toot,a.x+k.front*std::cos(a.yaw),a.y+k.front*std::sin(a.yaw),a.z+1.4,k.tall>2.5?1.3:.8,i); r.toot=3.5+Rand()*4.; }
        if(r.v>2.5 && gap<see*.45 && r.toot<=0.) { Tell(Say::Brake,a.x,a.y,a.z+.4,1.,i); r.toot=1.5; }
    } else { r.blocked=std::max(0.,r.blocked-dt*2.); r.look=std::max(0.,r.look-dt); }
    r.toot-=dt;
    // A carrier does not drive off before its box hangs or stands.
    if(r.what==What::Straddle && r.hold>.02 && r.hold<.98) for(const Halt& h:r.halts) if(std::abs(r.s-h.s)<.12) want=0.;
    // Two that drive the same way keep off each other.
    if(r.what!=What::Pendel && !boards) for(size_t j=0;j<riders.size();j++) if(int(j)!=i) {
        const Rider& o=riders[j]; const At q=o.Pose(); if(std::hypot(q.x-a.x,q.y-a.y)>34.) continue;
        const Shape& l=Of(o.what); const double c=std::cos(a.yaw),s=std::sin(a.yaw);
        for(double part:{-l.back,0.,l.front}) {
            const double x=q.x+part*std::cos(q.yaw)-a.x,y=q.y+part*std::sin(q.yaw)-a.y,along=x*c+y*s-k.front,apart=std::abs(y*c-x*s);
            if(along>-1. && along<8. && apart<k.half+l.half+.2 && !(int(j)>i && along<1. && r.v<.2)) want=std::min(want,along<1.5?0.:std::sqrt(2.*1.8*(along-1.4)));
        }
    }
    const double before=r.v; r.v=Toward(r.v,want,(want<r.v?6.5:1.7)*dt); r.s+=r.v*dt; if(r.s>=whole) { r.s-=whole; ++r.lap; }
    if(before<.05 && r.v>=.05 && off<1.) r.blocked=0.;
    // Far behind for a long time and nobody near: it stands where it ought to be again.
    if(off>30. && std::hypot(him.x-a.x,him.y-a.y)>260.) { r.s=r.when.S(t); r.v=0.; }
}

// ------------------------------------------------------------------ the plane
At Werf::InJet(double x,double y,double z) const
{
    const At& a=jet.at; const double cy=std::cos(a.yaw),sy=std::sin(a.yaw),cp=std::cos(a.pitch),sp=std::sin(a.pitch),cr=std::cos(a.roll),sr=std::sin(a.roll);
    // y points to the right hand, so a roll to the right lowers it.
    const double yy=y*cr+z*sr,zz=z*cr-y*sr;
    const double x2=x*cp-zz*sp,z2=zz*cp+x*sp;
    At q; q.x=a.x+x2*cy-yy*sy; q.y=a.y+x2*sy+yy*cy; q.z=a.z+z2; q.yaw=a.yaw; q.pitch=a.pitch; q.roll=a.roll;
    return q;
}
// The tug that pushes it back: it waits before the nose, hooks on, and backs away in a bow when the plane stands on the taxiway.
At Werf::Tug() const
{
    const Jet& j=jet; const double bar=13.8; At a; a.z=3.02; a.yaw=PI_*.5; a.x=StandX; a.y=StandY-bar-3.;
    if(j.leg==Jet::Stand) { a.y+=3.*Glad((j.t-j.standFor+9.)/6.); return a; }
    if(j.leg==Jet::Push) { a.x=j.at.x+bar*std::cos(j.at.yaw); a.y=j.at.y+bar*std::sin(j.at.yaw); a.yaw=Turned(j.at.yaw+PI_); return a; }
    const double u=(j.t-j.standFor-j.pushFor-1.)/14.; if(u>=1. || u<-1.) return a;
    const At from=j.push.On(j.pushLong); const V p[4]={{from.x+bar,from.y,0.},{from.x+bar+13.,from.y,0.},{StandX+3.,StandY+10.,0.},{a.x,a.y,0.}};
    const double k=Glad(u),n=1.-k; const auto Mix=[&](double q0,double q1,double q2,double q3) { return n*n*n*q0+3.*n*n*k*q1+3.*n*k*k*q2+k*k*k*q3; };
    a.x=Mix(p[0].x,p[1].x,p[2].x,p[3].x); a.y=Mix(p[0].y,p[1].y,p[2].y,p[3].y);
    const auto Slope=[&](double q0,double q1,double q2,double q3) { return n*n*(q1-q0)+2.*n*k*(q2-q1)+k*k*(q3-q2); };
    a.yaw=std::atan2(-Slope(p[0].y,p[1].y,p[2].y,p[3].y),-Slope(p[0].x,p[1].x,p[2].x,p[3].x)); return a;
}
// The belt that brings the cases up: against the hull while the plane is loaded, two metres back when it goes.
double Werf::Loads() const { return jet.leg==Jet::Stand?Glad((jet.t-7.)/3.)*(1.-Glad((jet.t-jet.standFor+15.)/3.)):0.; }
At Werf::Loader() const { At a; a.x=StandX+8.45-2.4*Loads(); a.y=StandY-3.; a.z=3.012; a.yaw=PI_; return a; }

// When, along its table, it is at `s`.
double Werf::Until(double s) const
{
    const auto& w=jet.when; double lo=0.,hi=w.round-1.05; for(int k=0;k<40;k++) { const double m=(lo+hi)*.5; (w.S(m)<s?lo:hi)=m; } return hi;
}
double Werf::Left() const { return jet.leg==Jet::Stand?std::max(0.,jet.standFor-jet.t):0.; }

void Werf::Fly(Game&,const Control& c,double dt)
{
    Jet& j=jet; const double all=j.standFor+j.pushFor+j.when.round;
    const double ideal=[&] { const double q=clock+j.shift-j.lag; return q-all*std::floor(q/all); }();
    j.t=ideal;
    const Jet::Leg was_=j.leg; At a; double pace=0.;
    j.again=false;
    if(ideal<j.standFor) { j.leg=Jet::Stand; a=j.push.On(0.); a.yaw=-PI_*.5; j.s=0.; }
    else if(ideal<j.standFor+j.pushFor) {
        // Backwards, pushed by the tug: soft away and soft to a stop.
        j.leg=Jet::Push; const double t=(ideal-j.standFor-2.)/(j.pushFor-4.),s=j.pushLong*Glad(t);
        const At m=j.push.On(s),n=j.push.On(std::max(0.,s-9.)); a=m;
        a.yaw=s<9.?Turned(-PI_*.5+Turned(std::atan2(n.y-m.y,n.x-m.x)+PI_*.5)*Glad(s/9.)):std::atan2(n.y-m.y,n.x-m.x); pace=-j.pushLong*Glad(std::clamp(t,0.,1.))*.1; j.s=s;
    } else {
        const double t=ideal-j.standFor-j.pushFor,s=j.when.S(std::min(t,j.when.round-1.05)); j.s=s; pace=j.when.Pace(std::min(t,j.when.round-1.05));
        j.leg=s<j.lift-1.?(s<140.?Jet::Out:Jet::Up):s<j.touch?(s<j.lift+300.?Jet::Up:s>j.touch-700.?Jet::Down:Jet::Round):Jet::In;
        a=j.way.On(s); const At n=j.way.On(s+10.),m=j.way.On(s-3.);
        const bool ground=s<j.lift || s>j.touch;
        if(ground) a.yaw=s<10.?0.:s>j.stop-9.?Turned(std::atan2(n.y-a.y,n.x-a.x)):std::atan2(n.y-a.y,n.x-a.x);
        else a.yaw=std::atan2(n.y-m.y,n.x-m.x);
        const double turn=Turned(j.way.On(s+45.).yaw-j.way.On(s-45.).yaw)/90.;
        const double soft=Glad((a.z-9.)/40.);
        a.roll=ground?0.:std::clamp(pace*pace*turn/9.81,-.62,.62)*soft;
        const double climb=std::atan2(j.way.On(s+30.).z-j.way.On(s-30.).z,60.);
        a.pitch=ground?(s<j.lift && s>j.lift-60.?.13*Glad((s-j.lift+60.)/60.):s>j.touch && s<j.touch+45.?.07*Glad(1.-(s-j.touch)/45.):0.):climb*soft+.13*(1.-soft)+.035*soft;
        if(!ground && s>j.touch-420.) a.pitch=climb*(1.-Glad((s-j.touch+160.)/160.))+.035+.035*Glad((s-j.touch+160.)/160.);
    }
    // Somebody before its wheels: it waits. On the runway when it comes down: it stays up, and comes round again.
    const bool ground=j.leg==Jet::Stand || j.leg==Jet::Push || j.s<j.lift-40. || j.s>j.touch+20.;
    bool wait=false;
    if(j.loopS>=0.) {
        const double fast=j.when.Pace(Until(j.join)); j.loopV=Toward(j.loopV,j.loop.Long()-j.loopS<900.?fast:66.,5.*dt); j.loopS+=j.loopV*dt; j.lag+=dt; const At q=j.loop.On(j.loopS),n=j.loop.On(j.loopS+30.),m=j.loop.On(j.loopS-30.);
        a=q; a.yaw=std::atan2(n.y-m.y,n.x-m.x); a.pitch=std::atan2(n.z-m.z,60.)+.03; a.roll=std::clamp(Turned(n.yaw-m.yaw)/60.*j.loopV*j.loopV/9.81,-.6,.6); pace=j.loopV; j.leg=Jet::Round;
        // What it lags is set so that the plane is exactly where the loop comes out.
        if(const double past=j.loopS-j.loop.Long(); past>=0.) {
            const double now=clock+j.shift,goal=j.standFor+j.pushFor+Until(j.join+past); j.lag=now-goal-all*std::floor((now-goal)/all); j.loopS=-1.; a=j.way.On(j.join+past); a.yaw=0.;
        }
    } else if(j.leg==Jet::Down && j.s>j.touch-190. && j.over<=0.) {
        for(const Blob& b:blobs) if(b.x>at::VX(306.) && b.x<TurnX+12. && std::abs(b.y-LineY)<14.+b.r && b.z<12.) j.over=1.;
    }
    if(j.over>0.) {
        // Along the runway, high enough for anybody, until it is past the end.
        const double x=a.x; const double t=Glad((x-160.)/110.); a.z=std::max(a.z,18.5+4.*t); a.pitch=.05+.06*t; a.roll=0.; j.leg=Jet::Round; j.over+=dt;
        a.x=j.at.x+std::max(48.,j.v)*dt; a.y=LineY; a.yaw=0.;
        if(a.x<j.way.On(j.touch-190.).x) a.x=j.at.x;
        j.lag+=dt; a.z=std::max(j.at.z-9.*dt,std::max(j.at.z+std::clamp(20.-j.at.z,0.,1.)*9.*dt,18.));
        if(a.x>=at::VX(560.)) { j.over=0.; j.loopS=a.x-at::VX(560.); j.loopV=std::max(48.,j.v); }
        pace=std::max(48.,j.v);
    }
    if(ground && j.over<=0. && j.loopS<0. && j.leg!=Jet::Stand) {
        double gap=1e9; const double v=std::abs(j.v);
        if(j.leg==Jet::Push) { At back=a; back.yaw=Turned(a.yaw+PI_); wait=Taken(back,12.6,2.2,3.,gap); }
        else wait=Taken(a,11.8,j.s<j.lift && j.s>150.?3.:2.4,4.+v*v/16.,gap) && !(j.leg==Jet::Up && v>26.);
        const Shape cart{};(void)cart;
        for(const Rider& r:riders) for(int k=0;k<=r.wagons;k++) { const At q=r.Pose(k); if(std::hypot(q.x-a.x,q.y-a.y)>26.) continue; const double back=j.leg==Jet::Push?-1.:1.,x=(q.x-a.x)*std::cos(a.yaw)+(q.y-a.y)*std::sin(a.yaw),off=std::abs(-(q.x-a.x)*std::sin(a.yaw)+(q.y-a.y)*std::cos(a.yaw)); if(x*back>2. && x*back<17. && off<3.6) wait=true; }
    }
    // The bridge and the door: open while it stands, shut before it leaves.
    const bool open=j.leg==Jet::Stand && j.t>5. && j.t<j.standFor-9.;
    const bool within=[&] { const double x=him.y-StandY,y=him.x-StandX; return j.leg==Jet::Stand && him.foot && on==None && std::abs(y)<1.9 && x<9.5 && x>-9.5 && him.z>4.6 && him.z<7.5; }();
    if(j.leg==Jet::Stand && j.t>j.standFor-10. && within) wait=true;       // he walks about in it: it waits until he sits or is out
    if(wait) { j.lag+=dt; }
    else if(j.lag>0. && j.leg==Jet::Stand && j.t>8. && j.t<j.standFor-14. && !within) j.lag=std::max(0.,j.lag-dt*2.);      // it makes up for lost time at the gate
    const double bridge=j.bridge,door=j.door;
    j.bridge=Toward(j.bridge,open?1.:0.,dt/3.4); j.door=Toward(j.door,open && j.bridge>.96?1.:j.bridge<.99 || !open?0.:j.door,dt/1.6);
    if(open && bridge<=0. && j.bridge>0.) Tell(Say::Bridge,StandX-6.,at::VY(-64.),6.,1.);
    if(!open && bridge>=1. && j.bridge<1.) Tell(Say::Beep,StandX-6.,at::VY(-64.),6.,1.);
    if((door<=0.)!=(j.door<=0.) || (door>=1.)!=(j.door>=1.)) Tell(Say::Door,StandX-1.7,at::VY(-64.),6.4,1.);
    const double real=std::hypot(a.x-j.at.x,a.y-j.at.y)/std::max(1e-6,dt); j.v=wait?Toward(std::abs(j.v),0.,8.*dt):j.at.z==0. || real>200.?std::abs(pace):real;
    j.wheels=Toward(j.wheels,a.z<48.?1.:0.,dt/3.);
    const double wanted=j.leg==Jet::Stand?(j.t>j.standFor-6. || j.t<4.?.35:0.):j.leg==Jet::Up?1.:j.leg==Jet::Push?.35:.55;
    j.fan=Toward(j.fan,wanted,dt*.22); if(was_==Jet::In && j.leg==Jet::Stand) Tell(Say::Ding,StandX,StandY,6.);
    if(j.leg==Jet::In && was_==Jet::Down) Tell(Say::Touch,a.x,a.y,a.z,1.);
    if(was_==Jet::Push && j.leg==Jet::Out) Tell(Say::Engine,a.x,a.y,a.z+3.,1.);
    // In front, with the wheel in his hands: it leans and drifts as he asks, and comes back by itself before it goes down.
    double wide=0.,leaning=0.,nose=0.;
    if(on==Cockpit && a.z>70. && j.s<j.touch-900. && j.loopS<0.) { wide=std::clamp(c.steer,-1.,1.); nose=std::clamp(c.go-c.brake,-1.,1.); leaning=wide*.62; if(c.jump && j.rolls<=0.) { j.rolls=1.; Tell(Say::Cheer,a.x,a.y,a.z+3.); } }
    const double home=j.s>j.touch-1500. || a.z<75. || on!=Cockpit?1.:0.;
    j.sway+=((wide*26.-j.sway*.35*(home>0.?4.:.5)))*dt; j.sway=std::clamp(j.sway,-90.,90.); if(j.s<j.lift || j.s>j.touch-260.) j.sway=Toward(j.sway,0.,dt*30.);
    j.steer+=(leaning-j.steer)*(1.-std::exp(-dt*2.2)); j.tilt+=(nose*.16-j.tilt)*(1.-std::exp(-dt*1.6)); j.gone+=(j.tilt*70.-j.gone*.30)*dt;
    if(j.rolls>0.) j.rolls=std::max(0.,j.rolls-dt/3.2);
    if(j.leg!=Jet::Stand && j.leg!=Jet::Push && !ground) { a.x-=std::sin(a.yaw)*j.sway; a.y+=std::cos(a.yaw)*j.sway; a.z+=std::max(-30.,j.gone); a.roll+=j.steer+(j.rolls>0.?2.*PI_*Glad(1.-j.rolls):0.); a.pitch+=j.tilt; }
    if(wait && j.leg!=Jet::Stand) return;                                    // it stands still where it is
    const double jump=std::hypot(a.x-j.at.x,a.y-j.at.y); const double k=jump>60.?1.:1.-std::exp(-dt*3.5);
    a.roll=j.rolls>0. || jump>60.?a.roll:j.at.roll+Turned(a.roll-j.at.roll)*k; a.pitch=j.at.pitch+(a.pitch-j.at.pitch)*k; a.roll=Turned(a.roll);
    j.at=a;
}

// ------------------------------------------------------------------ the port
void Werf::Port(Game& g,const Control& c,double dt)
{
    for(size_t i=0;i<lifters.size();i++) {
        Lifter& l=lifters[i]; const double all=clock+l.phase,t=all-HoistRound*std::floor(all/HoistRound); const int round=int(std::floor(all/HoistRound));
        const auto Key=[&](double a,double b) { return Glad((t-a)/(b-a)); };
        // Out over the ship, down, take, up, in over the lorry, down, let go, up.
        const double deck=HoldFloor+2.6;                                         // the top of the box that waits in the hold
        l.out=-10.4+(33.-10.+10.4)*(Key(50.,60.)-Key(20.,31.))-(33.-10.+10.4)*0.;
        if(t<20.) l.out=13.+0.; else if(t<50.) l.out=13.-23.4*Key(20.,31.); else l.out=-10.4+23.4*Key(50.,60.);
        l.high=t<9.?24.-(24.-deck)*Key(1.,9.):t<20.?deck+(24.-deck)*Key(11.,19.):t<43.?24.-(24.-7.0)*Key(32.,42.):7.0+17.*Key(44.5,52.);
        const bool held=t>=10. && t<43.5; if(held!=l.holds) { l.holds=held; if(awakePort) Tell(held?Say::Grab:Say::Set,PortEdge-l.out,l.y,l.high,1.,int(i)); }
        l.colour=((round*5+int(i)*3)%8+8)%8; l.round=round;
        // The lorry below it goes away with the box and comes back without.
        for(size_t k=0;k<riders.size();k++) { Rider& r=riders[k]; if(r.what!=What::Truck || size_t(r.colour%2)!=i) continue; const At q=r.Pose(); const bool below=std::abs(q.y-l.y-LorryBed)<2.5 && std::abs(q.x-PortEdge-10.4)<2.; if(below && t>43.5 && t<46.) { r.load=true; r.cargo=l.colour; } if(r.load && std::abs(r.s-r.halts[1].s)<2. && r.v<.2 && (r.blocked+=0.,r.when.Pace(clock+r.phase)<.05)) { const double u=clock+r.phase,v=u-r.when.round*std::floor(u/r.when.round); double there=0.; (void)v; (void)there; r.load=r.load && r.look<2.; } if(r.s>r.halts[1].s+.5 || r.s<r.halts[0].s-4.) r.load=false; }
    }
    for(Rider& r:riders) {
        if(r.what==What::Straddle) {                                             // down onto the box, up with it; and the other way round
            const double h=r.hold; r.hold=0.; At q; const bool has=Carries(r,q); r.hold=awakePort?std::clamp(h+(has?dt:-dt)/3.4,0.,1.):has?1.:0.;
            if(awakePort && (h==0.)!=(r.hold==0.)) Tell(h==0.?Say::Grab:Say::Set,r.Pose().x,r.Pose().y,3.2,.6);
        } else if(r.what==What::Truck) {                                         // in the hall the box goes up through the hatch into the loft
            const bool there=r.load && std::abs(r.s-r.halts[1].s)<.6 && r.v<.3; const double h=r.hold; r.hold=there?std::min(1.,r.hold+dt/6.5):r.load?r.hold:0.;
            if(there && h==0.) Tell(Say::Grab,r.Pose().x,r.Pose().y,4.,.7);
            if(r.hold>=1.) { r.load=false; r.hold=0.; }
        }
    }
    // The great scanner: what is in it now, and for whom the screen lights up.
    int now=0; int which=0; const double hx=PortEdge+34.,hy=PortY+HallY;
    for(const Rider& r:riders) if(r.what==What::Truck && r.load && r.hold<.5) { const At q=r.Pose(); if(std::abs(q.x-hx)<3. && q.y<hy+17.+LorryBed && q.y>hy-13.) { now=1; which=r.cargo%4; } }
    if(!now && std::abs(him.x-hx)<3.2 && std::abs(him.y-hy)<12.8 && him.z<8.) { now=him.foot?2:3; which=0; }
    if(now && now*8+which!=inside) Tell(Say::Scan,hx,hy+13.5,12.,2.); 
    inside=now?now*8+which:-1; glance+=((now?1.:0.)-glance)*(1.-std::exp(-dt*7.));
    Work(g,c,dt);
    // What fell into the water floats; what hangs in the air comes down.
    for(size_t i=0;i<boxes.size();i++) {
        Box& b=boxes[i]; if(b.held) continue;
        const bool aboard=std::abs(b.x-PortEdge-ShipX)<10. && b.y>PortY+3. && b.y<PortY+74.;
        double floor=aboard?ShipDeck:b.x<PortEdge-.6?-1.55:3.09;
        const bool afloat=floor<0.;
        for(size_t k=0;k<boxes.size();k++) if(k!=i && !boxes[k].held && boxes[k].z<b.z-1. && std::hypot(boxes[k].x-b.x,(boxes[k].y-b.y)*.21)<2.3) floor=std::max(floor,boxes[k].z+2.6);
        if(b.z>floor+.01) { b.vz-=9.81*dt; b.z+=b.vz*dt; if(b.z<=floor) { Tell(afloat && b.vz<-1.?Say::Splash:Say::Clank,b.x,b.y,b.z,std::min(1.5,-b.vz*.3),int(i)); b.z=floor; b.vz=afloat?-b.vz*.3:0.; if(std::abs(b.vz)<.4) b.vz=0.; } }
        else if(!afloat || floor>0.) { b.z=floor; b.vz=0.; }
        else b.z=floor+.10*std::sin(clock*1.1+double(i));
    }
}

// Which round it is on, and with that where its box is. One box, two places: from A to B in one round, a round empty, from B to A, and again.
bool Werf::Carries(const Rider& r,At& box) const
{
    const double a=r.halts[0].s-.08,b=r.halts[1].s-.08; const int k=((r.lap%3)+3)%3;
    const bool has=k==0?r.s>=a && r.s<b:k==1?r.s>=b:r.s<a;
    if(has || r.hold>0.) { box=r.Pose(); box.z+=2.9*Glad(r.hold); return true; }
    const At q=r.way.On(r.halts[(k==0 && r.s<a) || k==2?0:1].s); box=q; return false;
}
int Werf::HoldColour(int i) const
{
    const double all=clock+lifters[size_t(i)].phase,round=std::floor(all/HoistRound); const int n=int(round)+(all-HoistRound*round<10.?0:1);
    return ((n*5+i*3)%8+8)%8;
}
double Werf::Rises(int i) const
{
    const Lifter& l=lifters[size_t(i)]; const double all=clock+l.phase,t=all-HoistRound*std::floor(all/HoistRound);
    return t<10.?HoldFloor:t<46.?-999.:HoldFloor-2.7*(1.-Glad((t-46.)/9.));
}
// Seen from the edge of the quay: over the ship, on the quay between the rails, behind them; not on the edge and not on its own feet.
double Werf::Beside(double x) const
{
    static const double good[][2]={{-99.,-25.8},{ShipX-8.6,ShipX+8.6},{5.5,15.3},{19.6,34.}};
    double best=x,far_=1e9; for(const auto& q:good) { const double to=std::clamp(x,q[0],q[1]); if(std::abs(to-x)<far_) { far_=std::abs(to-x); best=to; } }
    return best;
}

// The crane in his own hands. The keys move it as he looks from the cabin: away over the water, back over the quay, and along the rails. The space bar does the rest:
// down until it touches something, take it, up; and again: down, let go, up.
void Werf::Work(Game&,const Control& c,double dt)
{
    Hoister& h=hoist; const double top=24.,E=PortEdge,y0=PortY+46.;
    const bool his=on==Crane; h.idle=his?0.:h.idle+dt;
    const double go=his?std::clamp(c.go-c.brake,-1.,1.):0.,aside=his?std::clamp(c.steer,-1.,1.):0.;
    h.told+=dt;
    if(h.mine && !his) {                                                         // somebody else works it: softly after where it is there, so that whoever stands on the box rides as smooth as a lift
        const double k=1.-std::exp(-8.*dt),on_=h.told<.35?1.:0.; h.toA+=h.fastA*on_*dt; h.toO+=h.fastO*on_*dt; h.toH+=h.fastH*on_*dt;
        h.along+=(h.toA-h.along)*k; h.out+=(h.toO-h.out)*k; h.high+=(h.toH-h.high)*k; h.va=h.fastA*on_; h.vo=h.fastO*on_; h.vh=h.fastH*on_;
    }
    if(!h.mine || his) {
        h.vo+=(go*7.-h.vo)*(1.-std::exp(-dt*(std::abs(go)>.05?1.7:2.6))); h.va+=(-aside*5.-h.va)*(1.-std::exp(-dt*(std::abs(aside)>.05?1.5:2.6)));
        h.out=std::clamp(h.out+h.vo*dt,-34.,37.);
        // Its feet do not push anybody aside.
        const double next=std::clamp(h.along+h.va*dt,-24.,24.); bool stop=false;
        if(std::abs(h.va)>.02) for(const Blob& o:blobs) for(double rail:{3.4,17.4}) for(double foot:{-8.,8.}) {
            const double off=o.y-(y0+next+foot); if(std::abs(o.x-E-rail)<.8+o.r && std::abs(off)<2.9+o.r && off*h.va>0. && o.z<6.) stop=true;
        }
        if(stop) { if(std::abs(h.va)>1.) Tell(Say::Beep,E+10.4,y0+h.along,4.); h.va=0.; } else h.along=next;
        if(h.out==-34. || h.out==37.) h.vo=0.;
        if(std::abs(h.along)>=24.) h.va=0.;
        // It swings a little under its cables: that is half the fun.
        const double hang=std::max(4.,top+4.-h.high),w=9.81/hang;
        h.sx+=(-w*h.swayX-.55*h.sx+(go*7.-h.vo)*.22)*dt; h.sy+=(-w*h.swayY-.55*h.sy-(-aside*5.-h.va)*.22)*dt;
        h.swayX=std::clamp(h.swayX+h.sx*dt,-2.2,2.2); h.swayY=std::clamp(h.swayY+h.sy*dt,-2.2,2.2);
        const double x=E-h.out+h.swayX,y=y0+h.along+h.swayY;
        if(his && c.jump && h.work==0) h.work=h.holds>=0?3:1;
        const double grip=2.6;                                               // the top of a box above its floor
        if(h.work==1) {
            // Down to the highest box below, or to the ground.
            int best=-1; double most=std::abs(x-E-ShipX)<10.?ShipDeck:x<E?-1.:3.09; for(size_t i=0;i<boxes.size();i++) if(std::hypot(boxes[i].x-x,(boxes[i].y-y)*.30)<1.7 && boxes[i].z+grip>most) { most=boxes[i].z+grip; best=int(i); }
            h.vh=Toward(h.vh,-std::clamp((h.high-most)*1.8+.5,.6,8.5),dt*9.); h.high+=h.vh*dt;
            if(h.high<=most+.03) { h.high=most+.03; h.vh=0.; h.work=2; if(best>=0) { h.holds=best; boxes[size_t(best)].held=true; Tell(Say::Grab,x,y,most,1.,best); } else Tell(most<0.?Say::Splash:Say::Clank,x,y,most,.6); }
        } else if(h.work==2) {
            h.vh=Toward(h.vh,std::clamp((top-h.high)*1.4+.3,.3,7.),dt*5.); h.high=std::min(top,h.high+h.vh*dt); if(h.high>=top) { h.vh=0.; h.work=0; }
        } else if(h.work==3 && h.holds>=0) {
            // Not on the edge, not on its own feet: it slides to the nearest place where a box can stand.
            const double at=E-h.out,to=E+Beside(at-E); if(std::abs(to-at)>.03) h.out-=std::clamp((to-at)*2.5,-3.,3.)*dt;
            const bool free=std::abs(to-at)<.25;
            const Box& b=boxes[size_t(h.holds)]; const double under=std::abs(at-E-ShipX)<10.?ShipDeck:at<E-.6?-1.2:3.09; double most=free?under:std::max(under,h.high-2.6);
            for(size_t i=0;i<boxes.size();i++) if(int(i)!=h.holds && std::hypot(boxes[i].x-b.x,(boxes[i].y-b.y)*.21)<2.35) most=std::max(most,boxes[i].z+grip);
            // Never on somebody's head: it waits a hand above him until he is away. On top of the box he is welcome.
            for(const Blob& o:blobs) if(std::abs(o.x-b.x)<1.4+o.r && std::abs(o.y-b.y)<6.2+o.r && o.z<b.z-.3) most=std::max(most,o.z+2.1);
            for(const Rider& r:riders) if(r.what==What::Truck) { const At q=r.Pose(); if(std::abs(q.x-b.x)<1.6 && std::abs(q.y-b.y)<11.) most=std::max(most,7.); }
            h.vh=Toward(h.vh,-std::clamp((h.high-grip-most)*1.6+.35,.35,7.),dt*8.); h.high=std::max(most+grip,h.high+h.vh*dt);
            double rest=under; for(size_t i=0;i<boxes.size();i++) if(int(i)!=h.holds && std::hypot(boxes[i].x-b.x,(boxes[i].y-b.y)*.21)<2.35) rest=std::max(rest,boxes[i].z+grip);
            if(h.high-grip<=rest+.03) { boxes[size_t(h.holds)].held=false; boxes[size_t(h.holds)].z=h.high-grip; boxes[size_t(h.holds)].vz=0.; Tell(under<0. && rest<0.?Say::Splash:Say::Set,b.x,b.y,rest,1.,h.holds); h.holds=-1; h.vh=0.; h.work=2; h.wait=.25; }
        } else h.work=0;
    }
    // Somebody stands on the box it holds: up he goes, and the giraffe hums about it.
    { bool now=false; if(h.holds>=0) { const Box& b=boxes[size_t(h.holds)]; const auto On=[&](double px,double py,double pz) { return std::abs(px-b.x)<1.6 && std::abs(py-b.y)<6.5 && std::abs(pz-b.z-2.6)<.8; }; for(const V& o:others) now|=On(o.x,o.y,o.z); if(!his && him.foot) now|=On(him.x,him.y,him.z); }
      if(now && !h.guest && h.high>9.) { h.guest=true; Tell(Say::Cheer,E-h.out,y0+h.along,h.high); } else if(!now) h.guest=false; }
    // What it holds hangs under it.
    if(h.holds<0) h.had=-1;
    if(h.holds>=0) {
        // It does not jump to the middle under the cables but swings there, with whoever stands on it.
        Box& b=boxes[size_t(h.holds)]; const double hx=E-h.out+h.swayX,hy=y0+h.along+h.swayY,hz=h.high-2.6; if(h.had!=h.holds) { h.had=h.holds; const bool hangs=std::hypot(b.x-hx,b.y-hy)<2.; h.offX=hangs?b.x-hx:0.; h.offY=hangs?b.y-hy:0.; h.offZ=hangs?std::clamp(b.z-hz,-.5,.5):0.; }
        const double soft=std::exp(-3.*dt); h.offX*=soft; h.offY*=soft; h.offZ*=soft; b.held=true; b.x=hx+h.offX; b.y=hy+h.offY; b.z=hz+h.offZ; b.yaw+=Turned(PI_*.5-b.yaw)*(1.-std::exp(-dt*2.)); b.vz=0.; }
    if(his) { h.wait-=dt; if(h.wait<=0.) { h.wait=.1; told.push_back({Hoist,h.holds,h.along,h.out,h.high,double(h.work)}); } }
}

void Werf::Hear(const Note& n)
{
    if((n.kind>=20 && n.kind<30) || (n.kind>=50 && n.kind<60)) { if(heard.size()<200) heard.push_back(n); return; }
    if(n.kind>=30 && n.kind<40) { sloop.Hear(nullptr,n.kind,n.which,n.a,n.b,n.c,n.d); return; }
    if(n.kind>=40 && n.kind<50) { vangst.Hear(n.kind,n.which,n.a); return; }
    if(n.kind>=60 && n.kind<70) { redding.Hear(n.kind,n.which,n.a); return; }
    if((n.kind>=Zwaai::Rolls_ && n.kind<=Zwaai::Sitting) || n.kind==Zwaai::Builds) { zwaai.Hear(n.kind,n.which,n.a,n.b,n.c,n.d,clock); return; }
    if(n.kind==Toren::Opens) { toren.Hear(n.kind,n.which,n.a,clock); return; }
    if(n.kind>=Roei::Sails && n.kind<=Roei::Pulls) { roei.Hear(n.kind,n.which,n.a,n.b,n.c,n.d,clock); return; }
    if(n.kind==Windhal::Blows || n.kind==Windhal::Shoots) { wind.Hear(n.kind,n.which,n.a,n.b,clock); return; }
    if(n.kind==Aarde::Drills || n.kind==Aarde::Pops) { aarde.Hear(n.kind,n.which,n.a,n.b); return; }
    if(n.kind==Schijn::Aims || n.kind==Schijn::Lights) { schijn.Hear(n.kind,n.which,n.a,n.b,n.c); return; }
    if(n.kind>=70 && n.kind<80) { jachten.Hear(n.kind,n.which,n.a,n.b,n.c); return; }
    if(n.kind==JetAway && std::isfinite(n.a)) { const double all=jet.standFor+jet.pushFor+jet.when.round; jet.shift=n.a-all*std::floor(n.a/all); jet.lag=0.; }
    if(n.kind==Hoist && on!=Crane && n.which>=-1 && n.which<int(boxes.size()) && std::isfinite(n.a+n.b+n.c)) {
        if(hoist.holds>=0 && hoist.holds!=n.which) { boxes[size_t(hoist.holds)].held=false; hoist.holds=-1; }
        const double a=std::clamp(n.a,-24.,24.),o=std::clamp(n.b,-34.,37.),h=std::clamp(n.c,-1.,24.),gone=std::clamp(hoist.told,.05,.4); const bool goesOn=hoist.mine && hoist.told<.6;
        const auto Fast=[&](double& fast,double now,double was_) { fast=goesOn?fast+(std::clamp((now-was_)/gone,-9.,9.)-fast)*.6:0.; };
        Fast(hoist.fastA,a,hoist.saidA); Fast(hoist.fastO,o,hoist.saidO); Fast(hoist.fastH,h,hoist.saidH); hoist.saidA=a; hoist.saidO=o; hoist.saidH=h; hoist.toA=a; hoist.toO=o; hoist.toH=h; hoist.told=0.;
        if(!goesOn || std::abs(hoist.along-a)+std::abs(hoist.out-o)+std::abs(hoist.high-h)>9.) { hoist.along=a; hoist.out=o; hoist.high=h; }
        hoist.holds=n.which; hoist.mine=true; hoist.wait=2.;
    }
}

// ------------------------------------------------------------------ what stops him and what carries him
template<class F> void Werf::Each(double x,double y,double reach,F f) const
{
    if(!ready) return;
    const auto Near_=[&](double qx,double qy,double r) { return std::abs(x-qx)<r+reach && std::abs(y-qy)<r+reach; };
    for(size_t i=0;i<riders.size();i++) {
        const Rider& r=riders[i]; const At a=r.Pose(); const Shape& k=Of(r.what);
        if(!Near_(a.x,a.y,24.)) continue;
        if(r.what==What::Straddle) {                                            // two walls of legs on wheels: he drives below it
            const double c=std::cos(a.yaw),s=std::sin(a.yaw);
            for(double k2:{-1.,1.}) { At q=a; q.x-=s*k2*2.2; q.y+=c*k2*2.2; f(Slab{q,k.front,k.back,.45,-.3,1.5,false},int(i),0); }
            f(Slab{a,k.front,k.back,2.6,7.6,11.,false},int(i),0);
            At box; if(!Carries(r,box)) f(Slab{box,6.1,6.1,1.22,0.,2.59,true},204,0);
        } else if(r.what==What::Truck) {
            f(Slab{a,k.front,-2.3,k.half,-.3,3.2,false},int(i),0); f(Slab{a,1.95,k.back,k.half,.7,r.load && r.hold<.05?3.97:1.36,true},int(i),0);
        } else if(r.what==What::Pendel) {                                        // the nose, and a floor with benches across; a wing for a roof over the first bench only
            f(Slab{a,k.front,.05,.92,-.3,1.14,false},int(i),0); f(Slab{a,-.05,2.0,k.half-.04,.14,Pendel::Deck,true},int(i),0); f(Slab{a,.12,2.05,1.08,2.28,2.42,true},int(i),0);
            for(int w=0;w<=r.wagons;w++) {
                const At q=r.Pose(w); if(w) f(Slab{q,2.0,2.0,k.half-.04,.14,Pendel::Deck,true},int(i),w);
                for(double seat:{-1.25,-.05,1.15}) { if(!w && seat>-1.) continue; At b=q; const double at_=w?seat:-1.05; b.x+=at_*std::cos(q.yaw); b.y+=at_*std::sin(q.yaw); f(Slab{b,.22,.22,.62,Pendel::Deck,Pendel::Deck+.40,true},int(i),w); f(Slab{b,-.18,.36,.62,Pendel::Deck,Pendel::Deck+.94,false},int(i),w); }
                if(w==r.wagons) { At b=q; b.x-=2.05*std::cos(q.yaw); b.y-=2.05*std::sin(q.yaw); f(Slab{b,.50,.55,.80,.14,1.70,false},int(i),w); }
            }
            continue;
        } else if(r.what==What::Veer) {                                          // a deck with a rail that is open amidships, benches, the captain at his wheel, two arches with flags over the back (no roof: it came before his lens)
            const auto Bit=[&](double x0,double x1,double y0,double y1,double low,double high,bool deck) { At q=a; const double mx=(x0+x1)*.5,my=(y0+y1)*.5; q.x+=mx*std::cos(a.yaw)-my*std::sin(a.yaw); q.y+=mx*std::sin(a.yaw)+my*std::cos(a.yaw); f(Slab{q,(x1-x0)*.5,(x1-x0)*.5,(y1-y0)*.5,low,high,deck},int(i),0); };
            Bit(-5.6,3.6,-2.02,2.02,-.7,veer::Deck,true); Bit(3.6,4.7,-1.6,1.6,-.7,veer::Deck,true); Bit(4.7,5.6,-.95,.95,-.7,veer::Deck,true);
            Bit(-1.1,1.1,-2.46,2.46,.80,veer::Deck,true);                        // the sill of its two doors, over the gap to the jetty
            for(double e:{-1.,1.}) { const auto Rail=[&](double x0,double x1,double y,double q) { Bit(x0,x1,e>0.?y-q:-y-q,e>0.?y+q:-y+q,veer::Deck,1.80,false); }; Rail(-5.2,-1.15,1.93,.07); Rail(1.15,3.3,1.90,.10); Rail(3.3,4.4,1.62,.20); Rail(4.4,5.3,1.10,.26); }
            Bit(-5.6,-5.2,-1.6,1.6,veer::Deck,1.8,false); Bit(5.1,5.35,-.9,.9,veer::Deck,1.8,false);
            for(double b:{2.9,3.95,-2.35}) { const double h=b<0.?1.6:b>3.5?.95:1.35; Bit(b-.20,b+.20,-h,h,veer::Deck,1.37,true); Bit(b-.27,b-.20,-h,h,veer::Deck,1.78,false); }
            Bit(-3.78,-3.32,-.42,.42,veer::Deck,1.85,false); Bit(-4.75,-4.15,-.30,.30,veer::Deck,2.1,false);
            continue;
        } else if(r.what==What::Spook) {                                         // a car to step into: its sides are low, its back is not
            for(int w=0;w<=r.wagons;w++) { const At q=r.Pose(w); f(Slab{q,.92,.92,k.half-.02,.05,spook::Deck,true},int(i),w); At b=q; b.x-=.39*std::cos(q.yaw); b.y-=.39*std::sin(q.yaw); f(Slab{b,.23,.23,.54,spook::Deck,spook::Seat,true},int(i),w); f(Slab{b,-.23,.57,.58,spook::Deck,1.28,false},int(i),w); }
            continue;
        } else f(Slab{a,k.front,k.back,k.half,-.3,r.what==What::Train?1.12:k.tall,false},int(i),0);
        for(int w=1;w<=r.wagons;w++) {
            const At q=r.Pose(w); f(Slab{q,CartFront,CartFront,CartHalf,.16,CartDeck,true},int(i),w);
            f(Slab{q,CartFront+.05,CartFront+.05,CartHalf+.03,1.86,2.02,true},int(i),w);
            if(w<r.wagons) f(Slab{q,1.2,1.3,.70,.5,w==2?1.7:1.15,false},int(i),w);      // the cases on it
        }
    }
    // The arms of its crossings while they are down.
    for(size_t c=0;c<pendel.cross.size();c++) if(const auto& q=pendel.cross[c]; q.shut>.7 && Near_(q.x,q.y,26.)) for(int e=0;e<Pendel::Arms;e++) { const auto b=pendel.Arm(int(c),e); At m; m.x=b.x+2.9*std::cos(b.yaw); m.y=b.y+2.9*std::sin(b.yaw); m.z=b.z; m.yaw=b.yaw; f(Slab{m,2.8,2.8,.05,-.12,.12,false},207,0); }
    if(Near_(StandX,StandY-10.,46.)) { f(Slab{Tug(),2.6,2.6,1.25,-.3,1.6,false},202,0); f(Slab{Loader(),2.5,2.9,1.0,-.3,1.5,false},203,0); }
    for(size_t i=0;i<boxes.size();i++) if(Near_(boxes[i].x,boxes[i].y,8.)) { const Box& b=boxes[i]; f(Slab{At{b.x,b.y,b.z,b.yaw,0.,0.},6.1,6.1,1.22,0.,2.59,true},100+int(i),0); }
    // The feet of the great cranes, the beams between them, the lift beside one foot; and the box that waits in the hold.
    for(int k=0;k<3;k++) {
        const double cy=k==2?PortY+46.+hoist.along:lifters[size_t(k)].y,cx=PortEdge+10.; if(!Near_(cx,cy,13.)) continue;
        for(double rail:{-6.6,7.4}) {
            for(double foot:{-8.,8.}) { f(Slab{At{cx+rail,cy+foot,3.09,PI_*.5,0.,0.},.72,.72,.62,1.4,30.,false},205,0); f(Slab{At{cx+rail,cy+foot,3.09,PI_*.5,0.,0.},2.5,2.5,.34,-.3,1.5,true},205,0); }
            f(Slab{At{cx+rail,cy,3.09,PI_*.5,0.,0.},8.9,8.9,.56,1.6,2.75,true},205,0);
        }
        f(Slab{At{cx+8.95,cy+8.,3.09,0.,0.,0.},.85,.85,.85,-.3,29.,false},205,0);
        if(k<2) { const double z0=Rises(k); if(z0>-900.) f(Slab{At{PortEdge+ShipX,cy,z0,PI_*.5,0.,0.},6.1,6.1,1.22,0.,2.59,true},206,0); }
    }
    const At& a=jet.at;
    if(Near_(a.x,a.y,16.) && a.z<12.) {
        const bool walk=jet.leg==Jet::Stand;
        if(!walk) f(Slab{a,12.2,12.6,1.6,1.5,4.9,false},200,0);
        else {
            const auto Side=[&](double x0,double x1,double y0,double y1,double low,double high,bool deck) { At q=a; const double mx=(x0+x1)*.5,my=(y0+y1)*.5; q.x+=mx*std::cos(a.yaw)-my*std::sin(a.yaw); q.y+=mx*std::sin(a.yaw)+my*std::cos(a.yaw); f(Slab{q,(x1-x0)*.5,(x1-x0)*.5,(y1-y0)*.5,low,high,deck},200,0); };
            Side(-5.6,9.,-1.6,1.6,1.6,CabinFloor,true); Side(-5.6,9.,1.28,1.68,1.6,4.9,false); Side(-5.6,6.15,-1.68,-1.28,1.6,4.9,false); Side(7.1,9.,-1.68,-1.28,1.6,4.9,false);
            if(jet.door<.9) Side(6.1,7.15,-1.68,-1.45,1.6,4.9,false);
            Side(-12.6,-5.6,-1.3,1.3,1.9,5.,false); Side(8.4,12.2,-1.5,1.5,1.6,4.6,false); Side(-5.6,9.,-1.5,1.5,4.62,4.95,true);
            Side(-5.2,4.7,-1.30,-.68,CabinFloor,CabinFloor+.52,false); Side(-5.2,4.7,.28,1.30,CabinFloor,CabinFloor+.52,false);
            Side(7.5,7.6,-1.4,-.36,CabinFloor,4.6,false); Side(7.5,7.6,.36,1.4,CabinFloor,4.6,false);
        }
        const double c=std::cos(a.yaw),s=std::sin(a.yaw);
        const auto Bit=[&](double lx,double ly,double front,double half,double low,double high) { At q=a; q.x+=lx*c-ly*s; q.y+=lx*s+ly*c; f(Slab{q,front,front,half,low,high,false},200,0); };
        for(double k:{-1.,1.}) { Bit(-1.6,1.95*k,.6,.55,-.2,1.3); Bit(-2.9,3.6*k,2.0,2.1,1.95,2.55); Bit(-4.0,8.3*k,1.4,2.7,2.35,2.9); Bit(-6.6,2.62*k,1.6,.85,2.9,4.6); }
        Bit(8.7,0.,.45,.35,-.2,1.6);
    }
    // The part of the bridge that runs out to the plane, and what drives beside the plane while it stands there.
    if(Near_(StandX-10.,at::VY(-64.),14.)) {
        const double x0=HalInside.x+hal_::EastWall+.16+6.9-3.*(1.-jet.bridge);
        const auto Tube=[&](double u,double v,double q0,double q1,double low,double high,bool deck) { f(Slab{At{x0+(u+v)*.5,at::VY(-64.)+(q0+q1)*.5,3.,0.,0.,0.},(v-u)*.5,(v-u)*.5,(q1-q0)*.5,low,high,deck},201,0); };
        Tube(1.7,13.2,-1.15,1.15,2.18,2.42,true); Tube(13.2,16.,-1.6,1.8,2.18,2.42,true); Tube(1.7,13.2,-1.2,-1.02,2.2,4.8,false); Tube(1.7,13.2,1.02,1.2,2.2,4.8,false);
        Tube(13.2,15.4,-1.66,-1.5,2.2,4.8,false); Tube(13.2,15.4,1.7,1.86,2.2,4.8,false); Tube(1.7,16.,-1.6,1.8,4.7,4.95,true);
        for(double k:{-1.,1.}) Tube(10.4,11.2,1.55*k-.3,1.55*k+.3,-.2,2.2,false);
        if(jet.door<.5 && jet.bridge<.98) Tube(15.9,16.05,-1.5,1.7,2.4,3.5,false);            // a gate at the end while no plane is there
    }
}

static bool Within(const At& a,double x,double y,double front,double back,double half,double more,double* deep=nullptr)
{
    const double c=std::cos(a.yaw),s=std::sin(a.yaw),dx=x-a.x,dy=y-a.y,along=dx*c+dy*s,off=std::abs(dy*c-dx*s);
    const double in=std::min({front+more-along,along+back+more,half+more-off}); if(deep) *deep=in;
    return in>0.;
}

bool Werf::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(redding.Solid(x,y,z,radius,tall) && !(from && redding.Solid(from->x,from->y,from->z,radius,tall))) return true;
    if(roei.Solid(x,y,z,radius,tall) && !(from && roei.Solid(from->x,from->y,from->z,radius,tall))) return true;
    if(zwaai.Solid(x,y,z,radius,tall) && !(from && zwaai.Solid(from->x,from->y,from->z,radius,tall))) return true;
    if(jachten.Solid(x,y,z,radius,tall) && !(from && jachten.Solid(from->x,from->y,from->z,radius,tall))) return true;
    bool found=false;
    Each(x,y,radius,[&](const Slab& b,int,int) {
        if(found) return;
        const double low=b.a.z+b.low,high=b.a.z+b.high;
        if(z+tall<low || z>=high-.02 || (high<=z+.6 && (b.deck || b.high<.7))) return;
        double deep=0.,was_=0.; if(!Within(b.a,x,y,b.front,b.back,b.half,radius,&deep)) return;
        if(from && Within(b.a,from->x,from->y,b.front,b.back,b.half,radius,&was_) && deep<=was_+1e-9) return;       // out of it is always free
        found=true;
    });
    return found;
}

double Werf::Floor(double x,double y,double z,double f) const
{
    Each(x,y,0.,[&](const Slab& b,int,int) { const double top=b.a.z+b.high; if(b.deck && top>f && top<=z+.6 && Within(b.a,x,y,b.front,b.back,b.half,0.)) f=top; });
    // Below the edge of the container quay the ground already goes down to the harbour: the concrete carries him, right up to the edge.
    if(x>PortEdge-.75 && x<PortEdge+5. && std::abs(y-PortY)<215. && f<3.09 && z>2.49) f=3.09;
    return f;
}

// Whoever stands on something that moves goes along with it.
void Werf::Carry(Game& g)
{
    const At before=was; const int what=cut,wagon=cutWagon; cut=-1;
    if(g.airborne && g.active==Foot) return;
    if(g.active!=Foot && std::abs(g.fleet[size_t(g.active)].z-g.Floor(g.fleet[size_t(g.active)].x,g.fleet[size_t(g.active)].y,g.fleet[size_t(g.active)].z))>.4) return;
    Pose& p=g.fleet[size_t(g.active)];
    if(what>=0) {
        At now; bool good=false;
        if(what<int(riders.size())) { now=riders[size_t(what)].Pose(wagon); good=true; }
        else if(what>=100 && what<100+int(boxes.size())) { const Box& b=boxes[size_t(what-100)]; now={b.x,b.y,b.z,b.yaw,0.,0.}; good=true; }
        const double far_=std::hypot(now.x-before.x,now.y-before.y);
        if(good && far_<1.5 && std::abs(now.z-before.z)<1.) {
            const double turn=Turned(now.yaw-before.yaw),c=std::cos(turn),s=std::sin(turn),dx=p.x-before.x,dy=p.y-before.y;
            const double nx=now.x+dx*c-dy*s,ny=now.y+dx*s+dy*c;
            if(far_>1e-7 || std::abs(turn)>1e-9 || std::abs(now.z-before.z)>1e-9) { p.x=nx; p.y=ny; p.z+=now.z-before.z; p.yaw+=turn; ++carried; }
        }
    }
    double best=-1e9;
    Each(p.x,p.y,0.,[&](const Slab& b,int i,int w) {
        if(i>=200 || !b.deck) return;
        const double top=b.a.z+b.high;
        if(std::abs(p.z-top)<.12 && top>best && Within(b.a,p.x,p.y,b.front,b.back,b.half,.1)) { best=top; cut=i; cutWagon=w; was=i<int(riders.size())?riders[size_t(i)].Pose(w):b.a; }      // the pose of the whole, not of the piece of it he stands on
    });
}

// ------------------------------------------------------------------ what he does
Werf::Seat Werf::Sits() const
{
    At a; double turn=0.;
    if(on==Cannon && sloop.gun>=0) { const auto s=sloop.Stands(sloop.gun); return {s.x,s.y,s.z+.46,std::cos(s.yaw),std::sin(s.yaw),0.,0.,0.,1.}; }
    if(on==Beam && schijn.mine>=0) { const auto s=schijn.Stands(schijn.mine); const double q=schijn.lamps[size_t(schijn.mine)].yaw; return {s.x,s.y,s.z+.46,std::cos(q),std::sin(q),0.,0.,0.,1.}; }
    if(on==Blown) return {wind.at.x,wind.at.y,wind.at.z,std::cos(wind.yaw),std::sin(wind.yaw),0.,0.,0.,1.};
    if(on==Earth) { const auto f=aarde.Body(); return {f.at.x,f.at.y,f.at.z,f.ahead.x,f.ahead.y,f.ahead.z,f.up.x,f.up.y,f.up.z}; }      // his face to where he falls, his head to the heart
    if(on==Scooped) { const auto s=vangst.Hangs(); return {s.x,s.y,s.z+.46,0.,-1.,0.,0.,0.,1.}; }
    if(on==Plons) { const auto b=redding.Now(); const auto s=redding.Sits(redding.place,redding.t),o=redding.Point(b,0.,0.,0.),f=redding.Point(b,1.,0.,0.),u=redding.Point(b,0.,0.,1.); return {s.x,s.y,s.z,f.x-o.x,f.y-o.y,f.z-o.z,u.x-o.x,u.y-o.y,u.z-o.z}; }
    if(on==Zoef) { const auto& b=zwaai.plane; const auto s=zwaai.Sits(zwaai.place),o=zwaai.Point(b,0.,0.,0.),f=zwaai.Point(b,1.,0.,0.),u=zwaai.Point(b,0.,0.,1.); return {s.x,s.y,s.z,f.x-o.x,f.y-o.y,f.z-o.z,u.x-o.x,u.y-o.y,u.z-o.z}; }
    if(on==Draak) { const auto b=roei.Now(); const auto s=Roei::Sits(b,roei.place),o=Roei::Point(b,0.,0.,0.),f=Roei::Point(b,1.,0.,0.),u=Roei::Point(b,0.,0.,1.); return {s.x,s.y,s.z,f.x-o.x,f.y-o.y,f.z-o.z,u.x-o.x,u.y-o.y,u.z-o.z}; }
    if(on==Eend) { const auto b=jachten.Duck(); const auto s=jachten.Sits(jachten.place,jachten.t),o=jachten.Point(b,0.,0.,0.),f=jachten.Point(b,1.,0.,0.),u=jachten.Point(b,0.,0.,1.); return {s.x,s.y,s.z,f.x-o.x,f.y-o.y,f.z-o.z,u.x-o.x,u.y-o.y,u.z-o.z}; }
    if(on==Crane) { const double x=PortEdge-hoist.out+1.7,y=PortY+46.+hoist.along; return {x+1.4,y,27.6,-1.,0.,0.,0.,0.,1.}; }
    a=on==Cockpit?InJet(7.98,-.56,CabinFloor+.46):InJet(.13,side*.96,CabinFloor+.50); turn=on==Cockpit?0.:side*.25;
    const double cp=std::cos(a.pitch); Seat q; q.x=a.x; q.y=a.y; q.z=a.z; q.fx=std::cos(a.yaw+turn)*cp; q.fy=std::sin(a.yaw+turn)*cp; q.fz=std::sin(a.pitch);
    const At u=InJet(0.,0.,1.),o=InJet(0.,0.,0.); q.ux=u.x-o.x; q.uy=u.y-o.y; q.uz=u.z-o.z; return q;
}

Werf::Offer Werf::Near(const Game& g) const
{
    if(!ready) return Offer::Nothing;
    if(on==Crane || on==Cannon || on==Scooped || on==Beam || on==Blown) return Offer::Off;
    if(on==Earth) return Offer::Nothing;                                     // E is head over heels there (Use)
    if(on==Plons) return redding.t>redding.Slides-1.2 && redding.t<redding.Leaps+.6?Offer::Nothing:Offer::Off;             // not while it falls and dives
    if(on==Zoef || on==Draak || zwaai.mine) return Offer::Off;
    if(on==Eend) return jachten.t>Jachten::Lowers-.8 && jachten.t<Jachten::Lowers+.5?Offer::Nothing:Offer::Off;            // not while it splashes down
    if(on!=None) return jet.leg==Jet::Stand && jet.door>.9?Offer::Off:jet.at.z>60.?Offer::Jump:Offer::Nothing;
    if(roei.Near(g)) return Offer::Row;                                      // also out of the water
    if(g.active!=Foot || g.airborne || g.Swimming()) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)];
    switch(sloop.Near(g)) { case Sloop::Offer::Lever: return Offer::Lever; case Sloop::Offer::Flat: return Offer::Flat; case Sloop::Offer::Pipe: return Offer::Pipe; case Sloop::Offer::Gun: return Offer::Cannon; default: break; }
    if(schijn.Near(g)>=0) return Offer::Shine;
    switch(wind.Near(g)) { case Windhal::Offer::Wheel: return Offer::Wheel; case Windhal::Offer::In: return Offer::Float; default: break; }
    switch(aarde.Near(g)) { case Aarde::Offer::Lever: return Offer::Drill; case Aarde::Offer::Hole: return Offer::Hole; default: break; }
    if(vangst.Near(g)>=0) return Offer::Winch;
    switch(redding.Near(g)) { case Redding::Offer::In: return Offer::Boat; case Redding::Offer::Valve: return Offer::Valve; default: break; }
    switch(zwaai.Near(g)) { case Zwaai::Offer::Wave: return Offer::Wand; case Zwaai::Offer::In: return Offer::Zoef; case Zwaai::Offer::Swap: return Offer::Swap; default: break; }
    switch(jachten.Near(g)) { case Jachten::Offer::Hoist: return Offer::Sail; case Jachten::Offer::Strike: return Offer::Strike; case Jachten::Offer::In: return Offer::Duck; case Jachten::Offer::Button: return Offer::Foam; default: break; }
    if(jet.leg==Jet::Stand && jet.t<jet.standFor-9.5 && std::hypot(p.x-StandX,(p.y-at::VY(-63.))*.45)<2.4 && p.z>4.6) return Offer::Board;
    if(std::hypot(p.x-(PortEdge+CraneDoorX),p.y-(PortY+46.+hoist.along+CraneDoorY))<2.6 && p.z<6.) return Offer::Crane;
    return Offer::Nothing;
}

bool Werf::Use(Game& g)
{
    Pose& p=g.fleet[size_t(Foot)];
    switch(Near(g)) {
    case Offer::Nothing: if(on==Earth) aarde.Tumble(); return on!=None;
    case Offer::Board: {
        // In front when he stands by the flight deck, else at the window on his side. The plane does not let him wait.
        const double lx=-(p.y-StandY); on=lx>7.2?Cockpit:Window; side=p.x>StandX?1:-1; since=0.; ++trips;
        const double all=jet.standFor+jet.pushFor+jet.when.round,want=jet.standFor-13.;
        if(jet.t<want) { jet.shift+=want-jet.t; jet.shift-=all*std::floor(jet.shift/all); }
        told.push_back({JetAway,0,jet.shift-jet.lag,0.,0.,0.}); Tell(Say::Steps,p.x,p.y,p.z); p.speed=0.; g.airborne=false; return true; }
    case Offer::Off: if(since>.6) Drop(g); return true;
    case Offer::Jump: {
        // Out of the back door with a parachute: over the island he is free to go wherever he likes.
        const At a=InJet(-13.5,0.,1.2); on=None; p.x=a.x; p.y=a.y; p.z=a.z; p.yaw=a.yaw; p.pitch=p.bank=0.; p.speed=14.; p.vz=-1.; g.airborne=true; g.skydive=true; g.chute=false; Tell(Say::Chute,a.x,a.y,a.z); g.sound=Cue::Lift; return true; }
    case Offer::Crane: on=Crane; since=0.; hoist.mine=false; Tell(Say::Steps,p.x,p.y,p.z); g.sound=Cue::Switch; return true;
    case Offer::Wheel: g.sound=Cue::Switch; return wind.Use(g,*this) || true;
    case Offer::Float: if(wind.Use(g,*this)) { on=Blown; since=0.; p.speed=0.; g.airborne=false; } return true;
    case Offer::Drill: aarde.Use(g,*this); g.sound=Cue::Switch; return true;
    case Offer::Hole: if(aarde.Use(g,*this)) { on=Earth; since=0.; p.speed=0.; g.airborne=false; } return true;
    case Offer::Shine: if(schijn.Use(g,*this)) { on=Beam; since=0.; p.speed=0.; g.airborne=false; g.sound=Cue::Switch; } return true;
    case Offer::Winch: g.sound=Cue::Switch; return vangst.Use(g,*this);
    case Offer::Valve: g.sound=Cue::Switch; return redding.Use(g,*this);
    case Offer::Boat: if(redding.Use(g,*this)) { on=Plons; since=0.; p.speed=0.; g.airborne=false; g.sound=Cue::Switch; } return true;
    case Offer::Sail: case Offer::Strike: case Offer::Foam: g.sound=Cue::Switch; return jachten.Use(g,*this);
    case Offer::Duck: if(jachten.Use(g,*this)) { on=Eend; since=0.; p.speed=0.; g.airborne=false; g.sound=Cue::Switch; } return true;
    case Offer::Wand: case Offer::Swap: g.sound=Cue::Switch; return zwaai.Use(g,*this);
    case Offer::Zoef: if(zwaai.Use(g,*this)) { on=Zoef; since=0.; p.speed=0.; g.airborne=false; g.sound=Cue::Switch; } return true;
    case Offer::Row: if(roei.Use(g,*this)) { on=Draak; since=0.; p.speed=0.; g.airborne=false; g.sound=Cue::Switch; } return true;
    case Offer::Lever: case Offer::Flat: case Offer::Pipe: g.sound=Cue::Switch; return sloop.Use(g,*this);
    case Offer::Cannon: if(sloop.Use(g,*this)) { on=Cannon; since=0.; p.speed=0.; g.airborne=false; g.sound=Cue::Switch; } return true;
    }
    return false;
}

void Werf::Drop(Game& g)
{
    if(on==None) return;
    Pose& p=g.fleet[size_t(Foot)]; const Ride from=on; on=None; p.pitch=p.bank=p.speed=p.vz=0.; g.airborne=false; g.sound=Cue::Switch;
    if(from==Cannon) { const auto s=sloop.Stands(std::max(0,sloop.gun)); sloop.gun=-1; p.x=s.x; p.y=s.y; p.z=g.Floor(s.x,s.y,s.z+.5); p.yaw=s.yaw; return; }
    if(from==Beam) { schijn.Leave(g,*this,p); return; }
    if(from==Earth) { aarde.Leave(g,false); return; }
    if(from==Blown) { wind.in=false; wind.shot=-1.; wind.Leave(p); wind.Tell(Windhal::Say::Out,{p.x,p.y,p.z},1,true); return; }
    if(from==Scooped) { const auto s=vangst.Hangs(); vangst.scoops=false; p.x=s.x; p.y=s.y; p.z=s.z; p.vz=-.5; g.airborne=true; g.sound=Cue::None; return; }        // out of the net: onto the planks, or splash
    if(from==Plons) { redding.Leave(p); told.push_back({Redding::Sitting,(g.words.me&7)|redding.place<<3,0.,0.,0.,0.}); g.airborne=p.vz>0.; g.sound=g.airborne?Cue::Lift:Cue::None; return; }
    if(from==Zoef) {                                                    // beside it; or out of the air with a parachute
        const bool air=zwaai.plane.at.z>Zwaai::Floor+1.2; const double fast=zwaai.v; zwaai.Leave(p); told.push_back({Zwaai::Sitting,(g.words.me&7)|zwaai.place<<3,0.,0.,0.,0.});
        if(air) { p.z=zwaai.plane.at.z-.6; p.yaw=zwaai.plane.yaw; p.speed=fast*.5; p.vz=-1.; g.airborne=true; g.skydive=zwaai.plane.at.z>30.; g.chute=!g.skydive; g.sound=Cue::Lift; } return;
    }
    if(from==Draak) { roei.Leave(g,p); told.push_back({Roei::Sitting,(g.words.me&7)|roei.place<<3,0.,0.,0.,0.}); g.sound=Cue::None; return; }
    if(from==Eend) { jachten.Leave(p); told.push_back({Jachten::Sitting,(g.words.me&7)|jachten.place<<3,0.,0.,0.,0.}); g.airborne=p.vz>0.; g.sound=g.airborne?Cue::Lift:Cue::None; return; }
    if(from==Crane) { p.x=PortEdge+CraneDoorX; p.y=PortY+46.+hoist.along+CraneDoorY; p.z=g.Floor(p.x,p.y,3.6); p.yaw=PI_; return; }
    if(jet.leg==Jet::Stand) { p.x=StandX-.20; p.y=StandY-5.5; p.z=3.012+CabinFloor; p.yaw=PI_; return; }
    // Anywhere else (a call, a trip, the reset key): beside the hall.
    p.x=at::VX(440.); p.y=at::VY(-50.); p.z=g.Floor(at::VX(440.),at::VY(-50.),3.6); p.yaw=PI_*.5;
}

void Werf::Step(Game& g,const Control& c,double dt)
{
    if(!ready) return;
    if(!outside) clock+=dt;
    since+=dt;
    for(const Note& n:heard) if(n.kind<30) g.ruimte.Hear({n.kind,n.which,n.a,n.b,n.c,n.d}); else g.space.Hear(g,n.kind,n.which,n.a,n.b,n.c,n.d);
    heard.clear();
    if(outside) for(const auto& n:g.ruimte.told) told.push_back({n.kind,n.which,n.a,n.b,n.c,n.d});
    g.ruimte.told.clear();
    // Who comes in later finds it as it stands: the colour of the station, the flag on the moon, how often the net went down.
    if(const uint8_t now=g.words.on?g.words.who:uint8_t(0); now!=met) { if(now&~met) greet=1.2; met=now; }
    if(greet>0. && (greet-=dt)<=0.) {
        if(g.ruimte.colour && g.words.Leads()) told.push_back({Ruimte::Lamps,g.ruimte.colour,0.,0.,0.,0.});
        if(g.ruimte.flag) told.push_back({Ruimte::Planted,1,0.,0.,0.,0.});
        if(vangst.count) told.push_back({Vangst::Counts,0,double(vangst.count),0.,0.,0.});
        if(on==Zoef) told.push_back({Zwaai::Sitting,(g.words.me&7)|1<<4|zwaai.place<<3,0.,0.,0.,0.});
        if(on==Draak) told.push_back({Roei::Sitting,(g.words.me&7)|1<<4|roei.place<<3,0.,0.,0.,0.});
        schijn.Greets(g,*this); aarde.Greets(g,*this); zwaai.Greets(g,*this); wind.Greets(g,*this);
        for(int i=0;i<Jachten::Yachts;i++) if(jachten.sails[size_t(i)].up && g.words.Leads()) told.push_back({Jachten::Hauls,i|1<<4,0.,0.,0.,0.});
    }
    if((sight-=dt)<=0.) { sight=.08; Look(g); }
    if(hoist.mine && (hoist.wait-=dt)<=0. && on!=Crane) hoist.mine=false;
    Fly(g,c,dt);
    for(Rider& r:riders) {                                                          // which round: by the clock, but it may be a little behind
        const double u=(clock+r.phase)/r.when.round; int lap=int(std::floor(u)); const double due=r.when.S(clock+r.phase),whole=r.way.Long();
        if(r.s>whole*.75 && due<whole*.35) --lap; else if(r.s<whole*.25 && due>whole*.75) ++lap;
        r.lap=lap;
    }
    pendel.Step(g,*this,dt);
    for(size_t i=0;i<riders.size();i++) if(riders[i].what==What::Train || riders[i].what==What::Tank || riders[i].what==What::Pendel?awakeField:veer::Mine(riders[i].what)?awakeRide && (cut==int(i) || [&] { const At q=riders[i].Pose(); return std::hypot(q.x-him.x,q.y-him.y)<300.; }()):awakePort) Run(g,riders[i],int(i),dt); else { Rider& r=riders[i]; r.s=r.when.S(clock+r.phase); r.v=r.when.Pace(clock+r.phase-r.when.round*std::floor((clock+r.phase)/r.when.round)); r.blocked=0.; }
    veer::Shove(g,*this,dt);
    if(awakePort || on==Crane) Port(g,c,dt);
    if(on!=Cannon) sloop.gun=-1;
    sloop.Step(g,*this,c,dt); vangst.Step(g,*this,c,dt); redding.Step(g,*this,c,dt); if(on==Plons && !redding.Away()) Drop(g);
    zwaai.Step(g,*this,c,dt); toren.Step(g,dt); roei.Step(g,*this,c,dt); schijn.Step(g,*this,c,dt); if(on==Beam && schijn.mine<0) on=None; aarde.Step(g,*this,c,dt); wind.Step(g,*this,c,dt);
    jachten.Step(g,*this,c,dt); if(on==Eend && !jachten.Away()) Drop(g);
    if(on==None) { if(awakeField || awakePort || awakeRide) Carry(g); else cut=-1; }
    else {
        const Seat q=Sits(); Pose& p=g.fleet[size_t(Foot)]; p.x=q.x; p.y=q.y; p.z=q.z-.46; p.yaw=std::atan2(q.fy,q.fx); p.speed=p.vz=0.; p.pitch=p.bank=0.; g.airborne=false;
        if(on==Window && std::abs(c.steer)>.5 && since>.5) { const int now=c.steer>0.?1:-1; if(now!=side) { side=now; since=0.; Tell(Say::Steps,p.x,p.y,p.z,.6); } }
        if(on==Window && c.go>.5 && jet.at.z>60. && since>.8) { on=Cockpit; since=0.; Tell(Say::Ding,p.x,p.y,p.z); }
    }
    // The scales: who and what stands on the plate.
    double load=0.;
    if(awakeField) {
        const auto On=[&](double x,double y) { return std::abs(x-ScaleX)<3.2 && std::abs(y-ScaleY)<1.9; };
        const auto Heavy=[&](Vehicle v) { return v==Foot?24.:std::clamp(std::pow(g.Ride(v).length,2.4)*26.,180.,9000.); };
        if(!him.flies && him.z<5. && On(him.x,him.y)) load+=Heavy(g.active);
        for(size_t i=0;i<g.fleet.size();i++) if(int(i)!=g.active && i!=size_t(Foot) && On(g.fleet[i].x,g.fleet[i].y) && g.fleet[i].z<5.) load+=Heavy(Vehicle(i));
        for(const V& o:others) if(On(o.x,o.y)) load+=24.;
    }
    if(load>weight+1. || load<weight-1.) Tell(Say::Clank,ScaleX,ScaleY,3.2,load>weight?1.:.5);
    weight=load; const double aim=load<=0.?0.:std::clamp(std::log(load/4.)/std::log(1500.),.08,1.);
    swing+=((aim-pointer)*34.-swing*3.4)*dt; pointer+=swing*dt; if(pointer<-.01) { pointer=-.01; swing=std::abs(swing)*.3; }
    // The scanner looks into whoever rides through it.
    const Pose& p=g.fleet[size_t(Foot)]; const double lx=p.x-HalInside.x,ly=p.y-HalInside.y;
    const bool now=awakeField && g.active==Foot && on==None && lx>hal_::ScanFrom-.5 && lx<hal_::ScanTo+.9 && std::abs(ly-hal_::BeltY)<.7;
    if(now && !scanning) Tell(Say::Scan,p.x,p.y,p.z+.6);
    scanning=now; scan=Toward(scan,now?1.:0.,dt*(now?6.:.55));
}
}
