// The gulls: see IslandGull.h. No engine types.
#include "IslandSim.h"
#include "IslandGull.h"
#include "IslandPaws.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace gull
{
constexpr double Round=6.28318530718;
// Where they like to be: the middle, half the size to both sides, the height to look for a floor from.
struct Haunt { double x,y,halfX,halfY,z; };
constexpr Haunt Haunts[Gulls::Places]={
    {HomeX+88.,HomeY+20.,7.,11.,3.},{HomeX+118.,HomeY+2.,7.,1.2,2.2},{QuayEdge+24.,LinerY-60.,12.,16.,4.},{QuayEdge+24.,LinerY+70.,12.,16.,4.},{PierX+74.,150.,22.,22.,4.},
    {at::KX(-540.),at::KY(180.),22.,22.,4.},{1000.,120.,22.,22.,4.},{862.,640.,14.,14.,4.},{HomeX+86.,HomeY-28.,7.,11.,3.}};
double Soft(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }
double Go(double a,double b,double rate,double dt) { return a+(b-a)*(1.-std::exp(-rate*dt)); }
struct Joint { double x,y,z; };
// Body, head, left wing, its tip, right wing, its tip, the legs.
constexpr Joint Joints[Gulls::Bones]={{0.,.02,.220},{0.,-.120,.275},{.050,-.050,.262},{.290,-.075,.262},{-.050,-.050,.262},{-.290,-.075,.262},{.030,.030,.165},{-.030,.030,.165}};
using paws::M3; using paws::V3;
M3 Times(const M3& a,const M3& b) { M3 c; for(int i=0;i<3;i++) for(int j=0;j<3;j++) c.m[i][j]=a.m[i][0]*b.m[0][j]+a.m[i][1]*b.m[1][j]+a.m[i][2]*b.m[2][j]; return c; }
V3 Put(const M3& a,V3 v) { return {a.m[0][0]*v.x+a.m[0][1]*v.y+a.m[0][2]*v.z,a.m[1][0]*v.x+a.m[1][1]*v.y+a.m[1][2]*v.z,a.m[2][0]*v.x+a.m[2][1]*v.y+a.m[2][2]*v.z}; }
M3 Nod(double a) { const double c=std::cos(a),s=std::sin(a); return {{{1,0,0},{0,c,-s},{0,s,c}}}; }
M3 Roll(double a) { const double c=std::cos(a),s=std::sin(a); return {{{c,0,s},{0,1,0},{-s,0,c}}}; }
M3 Yaw(double a) { const double c=std::cos(a),s=std::sin(a); return {{{c,-s,0},{s,c,0},{0,0,1}}}; }
// Between two frames, column by column.
M3 Mix(const M3& a,const M3& b,double k)
{
    M3 c;
    for(int j=0;j<3;j++) {
        double v[3],la=0.,lb=0.,l=0.;
        for(int i=0;i<3;i++) { v[i]=a.m[i][j]*(1.-k)+b.m[i][j]*k; la+=a.m[i][j]*a.m[i][j]; lb+=b.m[i][j]*b.m[i][j]; l+=v[i]*v[i]; }
        const double to=(std::sqrt(la)*(1.-k)+std::sqrt(lb)*k)/std::max(1.e-6,std::sqrt(l));
        for(int i=0;i<3;i++) c.m[i][j]=v[i]*to;
    }
    return c;
}
}

double Gulls::Rand() { seed=seed*1664525u+1013904223u; return double(seed>>8&0xffffff)/16777216.; }

void Gulls::Settle(const Game& g)
{
    using namespace gull;
    on=true;
    for(int p=0;p<Places;p++) {
        const Haunt& h=Haunts[p];
        auto& list=spots[size_t(p)];
        list.clear();
        for(int tries=0;tries<1600 && list.size()<40;tries++) {
            const double x=h.x+h.halfX*(2.*Rand()-1.),y=h.y+h.halfY*(2.*Rand()-1.),z=g.Stand(x,y,h.z);
            if(z<.12 || std::abs(z-h.z)>6. || g.Obstructed(x,y,z+.05,.35,1.)) continue;
            if(!list.empty() && std::hypot(list[0].x-x,list[0].y-y)>12.) continue;       // together
            bool flat=true;
            for(int k=0;k<4 && flat;k++) flat=std::abs(g.Stand(x+.5*std::cos(k*1.5708),y+.5*std::sin(k*1.5708),h.z)-z)<.35;
            for(const Spot& s:list) flat&=std::hypot(s.x-x,s.y-y)>1.1;
            if(flat) list.push_back({x,y,z});
        }
    }
}

int Gulls::Close(double x,double y,double z,double within) const
{
    int best=-1;
    if(place>=0) for(int i=0;i<Count;i++) {
        const Gull& b=all[size_t(i)];
        const double d=std::hypot(b.x-x,b.y-y);
        if(b.mode==Mode::Stand && b.spot>=0 && d<within && std::abs(b.z-z)<1.5) { within=d; best=i; }
    }
    return best;
}

// A spot where no other one is, and nobody else near; as close by as can be.
int Gulls::Free(int which,double x,double y,double near,const double* hazard,int hazards) const
{
    const auto& list=spots[size_t(which)];
    int best=-1; double least=1.e9;
    for(size_t i=0;i<list.size();i++) {
        bool good=true;
        for(const Gull& b:all) good&=b.spot!=int(i);
        for(int k=0;k<hazards;k++) good&=std::hypot(list[i].x-hazard[2*k],list[i].y-hazard[2*k+1])>near;
        const double d=std::hypot(list[i].x-x,list[i].y-y);
        if(good && d<least) { least=d; best=int(i); }
    }
    return best;
}

void Gulls::Arrive(int which)
{
    place=which;
    const auto& list=spots[size_t(which)];
    const auto& h=gull::Haunts[which];
    middleX=h.x; middleY=h.y; middleZ=0.;
    if(!list.empty()) { middleX=middleY=0.; for(const Spot& s:list) { middleX+=s.x/double(list.size()); middleY+=s.y/double(list.size()); middleZ=std::max(middleZ,s.z); } }
    for(Gull& b:all) b.spot=-1;
    for(int i=0;i<Count;i++) {
        Gull& b=all[size_t(i)];
        b=Gull{}; b.luck=Rand(); b.wing=Rand(); b.yaw=gull::Round*Rand(); b.wait=3.*Rand();
        if(size_t(i)>=list.size()) continue;                       // a small place has fewer of them
        b.spot=i; b.x=list[size_t(i)].x; b.y=list[size_t(i)].y; b.z=list[size_t(i)].z;
    }
}

void Gulls::Step(const Game& g,double dt)
{
    using namespace gull;
    if(!on) return;
    const Pose& he=g.Player();
    // The place that is nearest to him. They change over when he is far from both.
    int near=-1; double least=260.;
    for(int p=0;p<Places;p++) if(spots[size_t(p)].size()>4) {
        const double d=std::hypot(he.x-Haunts[p].x,he.y-Haunts[p].y);
        if(d<least) { least=d; near=p; }
    }
    if(place>=0 && std::hypot(he.x-middleX,he.y-middleY)>170.) place=-1;
    if(place<0) { if(near<0) return; Arrive(near); }

    struct Threat { double x,y,z,v,r; bool dog; } who[2]; int n=0; double hazard[4];
    const bool foot=g.active==Foot;
    if(!g.space.Busy()) who[n++]={he.x,he.y,he.z,std::abs(he.speed),foot?(std::abs(he.speed)<.4?1.5:std::abs(he.speed)<2.6?3.2:5.5):12.+std::abs(he.speed)*1.05+g.Ride().length*.5,false};
    if(g.pet.on && g.pet.ride<0 && g.pet.Visible()) who[n++]={g.pet.x,g.pet.y,g.pet.z,g.pet.speed,g.pet.speed>2.5?5.:1.1,true};
    for(int t=0;t<n;t++) { hazard[2*t]=who[t].x; hazard[2*t+1]=who[t].y; }

    bool alarm=false;
    for(int i=0;i<Count;i++) {
        Gull& b=all[size_t(i)];
        if(b.spot<0 && b.mode==Mode::Stand) continue;
        b.time+=dt; b.wait-=dt;
        double wantYaw=b.yaw;
        if(b.mode==Mode::Stand) {
            b.fold=Go(b.fold,0.,6.,dt); b.pitch=Go(b.pitch,0.,8.,dt); b.bank=Go(b.bank,0.,8.,dt); b.vx=b.vy=b.vz=0.;
            double close=1.e9,ox=0.,oy=0.;
            for(int t=0;t<n;t++) {
                if(std::abs(who[t].z-b.z)>14.) continue;
                const double d=std::hypot(who[t].x-b.x,who[t].y-b.y);
                if(d<close) { close=d; ox=who[t].x; oy=who[t].y; }
                if(d<who[t].r) { b.mode=Mode::Rise; alarm=true; }
            }
            if(b.mode==Mode::Rise) { b.time=0.; b.wait=0.; const double a=std::atan2(b.y-oy,b.x-ox)+1.2*(b.luck-.5); b.vx=1.2*std::cos(a); b.vy=1.2*std::sin(a); b.look=a; continue; }
            // Standing about: a look, a peck, a few steps.
            if(b.wait<0.) {
                b.wait=1.2+4.*Rand();
                const double k=Rand();
                if(k<.40) b.peck=1.; else if(k<.65) { b.hop=.7+.7*Rand(); b.look=b.yaw+1.6*(Rand()-.5); } else b.nod=1.1*(Rand()-.5);
            }
            b.peck=std::max(0.,b.peck-dt*1.1);
            if(b.hop>0.) {
                b.hop-=dt; b.step+=dt*2.6; wantYaw=b.look;
                const double px=b.x+.32*dt*std::cos(b.yaw),py=b.y+.32*dt*std::sin(b.yaw);
                const auto& home=spots[size_t(place)][size_t(b.spot)];
                if(std::hypot(px-home.x,py-home.y)<.7) { const double z=g.Stand(px,py,b.z+.4); if(std::abs(z-b.z)<.3) { b.x=px; b.y=py; b.z=z; } else b.hop=0.; } else { b.look=std::atan2(home.y-b.y,home.x-b.x); b.x+=.2*dt*std::cos(b.look); b.y+=.2*dt*std::sin(b.look); }
            } else if(close<7.) { wantYaw=b.yaw; b.nod=Go(b.nod,std::clamp(Wrap(std::atan2(oy-b.y,ox-b.x)-b.yaw),-1.3,1.3),5.,dt); }
            b.yaw=Wrap(b.yaw+std::clamp(Wrap(wantYaw-b.yaw),-dt*3.,dt*3.));
            continue;
        }
        // ---- In the air.
        b.fold=Go(b.fold,1.,14.,dt); b.nod=Go(b.nod,0.,5.,dt); b.peck=0.;
        double wx=0.,wy=0.,wz=0.,hard=9.;
        const double turn=b.luck<.5?1.:-1.;
        if(b.mode==Mode::Rise) {
            b.beat=4.6+1.1*b.luck;
            wx=5.5*std::cos(b.look); wy=5.5*std::sin(b.look); wz=5.2; hard=20.;
            if(b.time>1.5+.6*b.luck) { b.mode=Mode::Circle; b.wait=6.5+5.*Rand(); }
        } else if(b.mode==Mode::Circle) {
            const double rx=b.x-middleX,ry=b.y-middleY,r=std::max(.5,std::hypot(rx,ry)),ring=11.+7.*b.luck,high=middleZ+8.5+5.5*b.luck+1.2*std::sin(b.time*.6+b.luck*9.);
            const double a=std::atan2(ry,rx)+turn*(.55+.25*std::clamp((ring-r)/ring,-1.,1.));
            wx=middleX+ring*std::cos(a)-b.x; wy=middleY+ring*std::sin(a)-b.y;
            const double l=std::max(.5,std::hypot(wx,wy)); wx*=7.4/l; wy*=7.4/l; wz=std::clamp((high-b.z)*.8,-2.,3.);
            // Now a few beats, then gliding.
            b.beat=std::sin(b.time*.9+b.luck*20.)>-.1 || wz>1.?2.9:0.;
            if(b.wait<0.) {
                const bool calm=foot && std::abs(he.speed)<.4 && (n<2 || who[1].v<.6);          // round him, when he stands still
                const int to=Free(place,b.x,b.y,calm?3.2:11.,hazard,n);
                if(to>=0) { b.spot=to; b.mode=Mode::Land; b.time=0.; } else b.wait=1.5+Rand();
            }
        } else {
            const Spot& s=spots[size_t(place)][size_t(b.spot)];
            const double dx=s.x-b.x,dy=s.y-b.y,d=std::hypot(dx,dy),v=std::clamp(d*1.15,.7,7.);
            wx=dx/std::max(.05,d)*v; wy=dy/std::max(.05,d)*v; if(d<.3) { wx=dx*3.; wy=dy*3.; }
            const double path=s.z+std::min(9.,d*.55);
            wz=std::clamp((path-b.z)*1.8,-4.2,2.); hard=13.;
            b.beat=d<4.?4.6:wz>.5?3.:0.;
            bool scared=false;
            for(int t=0;t<n;t++) scared|=std::hypot(who[t].x-s.x,who[t].y-s.y)<std::max(who[t].v<.6?2.2:4.5,who[t].r+1.) && std::abs(who[t].z-s.z)<14.;
            if(scared) { b.mode=Mode::Circle; b.wait=3.+3.*Rand(); b.spot=-1; }
            else if(d<.12 && b.z<s.z+.10) { b.mode=Mode::Stand; b.x=s.x; b.y=s.y; b.z=s.z; b.time=0.; b.wait=1.+2.*Rand(); b.step=0.; b.hop=0.; continue; }
        }
        if(b.mode==Mode::Rise || b.mode==Mode::Circle) if(b.spot>=0) b.spot=-1;
        // Whatever flies or drives their way: out of its path in time.
        if(n>0 && !foot) {
            const double px=b.x-he.x,py=b.y-he.y,pz=b.z-(he.z+1.),gx=he.speed*std::cos(he.yaw),gy=he.speed*std::sin(he.yaw),ux=b.vx-gx,uy=b.vy-gy,uz=b.vz-he.vz;
            const double near2=std::clamp(-(px*ux+py*uy+pz*uz)/std::max(1.,ux*ux+uy*uy+uz*uz),0.,2.6);
            double mx=px+ux*near2,my=py+uy*near2,mz=pz+uz*near2; const double miss=std::sqrt(mx*mx+my*my+mz*mz),room=5.+g.Ride().length*.5+g.Ride().width*.5;
            if(miss<room && px*px+py*py+pz*pz<90.*90.) {
                if(miss<.5) { mx=-gy; my=gx; mz=1.; }
                const double l=std::max(.1,std::sqrt(mx*mx+my*my+mz*mz)); wx=12.*mx/l; wy=12.*my/l; wz=std::max(b.z<middleZ+3.?3.:-4.,9.*mz/l); hard=34.;
                if(b.mode==Mode::Land) { b.mode=Mode::Circle; b.wait=3.+3.*Rand(); b.spot=-1; }
            }
        }
        const double ax=wx-b.vx,ay=wy-b.vy,az=wz-b.vz,l=std::sqrt(ax*ax+ay*ay+az*az),k=l>0.?std::min(1.,hard*dt/l):0.;
        b.vx+=ax*k; b.vy+=ay*k; b.vz+=az*k;
        b.x+=b.vx*dt; b.y+=b.vy*dt; b.z+=b.vz*dt;
        if(const double floor=g.Stand(b.x,b.y,b.z+.5);b.z<floor) { b.z=floor; b.vz=std::max(0.,b.vz); }
        const double v=std::hypot(b.vx,b.vy),was=b.yaw;
        if(v>.5) wantYaw=std::atan2(b.vy,b.vx);
        b.yaw=Wrap(b.yaw+std::clamp(Wrap(wantYaw-b.yaw),-dt*7.,dt*7.));
        b.bank=Go(b.bank,std::clamp(Wrap(b.yaw-was)/dt*.42,-.75,.75),5.,dt);
        b.pitch=Go(b.pitch,b.mode==Mode::Rise?.45:b.mode==Mode::Land && v<3.?.40:std::clamp(std::atan2(b.vz,std::max(2.,v)),-.35,.4)*.7,6.,dt);
        b.wing+=dt*b.beat;
    }
    if(alarm) {
        // One goes, they all go: the rest right behind the first.
        ++rose;
        for(Gull& b:all) if(b.mode==Mode::Stand && b.spot>=0 && b.wait>-5.) {
            b.mode=Mode::Rise; b.time=0.; b.look=std::atan2(b.y-who[0].y,b.x-who[0].x)+1.4*(b.luck-.5); b.vx=1.*std::cos(b.look); b.vy=1.*std::sin(b.look);
        }
    }
}

void Gulls::Bend(int i,float* out) const
{
    using namespace gull;
    const Gull& b=all[size_t(i)];
    std::array<M3,Bones> r; std::array<V3,Bones> at;
    const double open=Soft(b.fold), flies=open;
    // The beat: down hard, up with the hand trailing. Gliding the wings stay a little raised.
    const double a=b.wing*Round, much=b.beat>0.?(b.beat>4.?.66:.46):.06;
    const double up=.14+much*std::sin(a), hand=-.08+much*.50*std::sin(a-1.05);
    r[0]=Times(Nod(-b.pitch),Roll(-b.bank)); at[0]={Joints[0].x,Joints[0].y,Joints[0].z-flies*much*.06*std::sin(a)};
    const auto child=[&](int k,int p,const M3& local) {
        const V3 rel=Put(r[size_t(p)],{Joints[k].x-Joints[p].x,Joints[k].y-Joints[p].y,Joints[k].z-Joints[p].z});
        r[size_t(k)]=Times(r[size_t(p)],local); at[size_t(k)]={at[size_t(p)].x+rel.x,at[size_t(p)].y+rel.y,at[size_t(p)].z+rel.z};
    };
    const double peck=std::sin(std::min(1.,b.peck)*3.14159)*(1.-flies);
    if(peck>0.) r[0]=Times(Nod(.62*peck),r[0]);
    child(1,0,Times(Yaw(-b.nod*(1.-peck)),Nod(.75*peck+flies*.30+b.pitch*.6)));
    for(int side=0;side<2;side++) {
        const double s=side==0?1.:-1.; const int in=2+2*side;
        // Closed: back along the body, the top outwards, a good deal shorter than it is spread. The right one is its mirror image.
        M3 shut=Times(M3{{{.10,0.,.95},{.97,-.10,-.12},{-.04,.99,.22}}},M3{{{.60,0.,0.},{0.,.70,0.},{0.,0.,.9}}});
        if(side==1) { const M3 mirror{{{-1,0,0},{0,1,0},{0,0,1}}}; shut=Times(mirror,Times(shut,mirror)); }
        child(in,0,Mix(shut,Roll(-s*up),open));
        const M3 tip=Times(M3{{{1.02,0.,0.},{0.,.8,0.},{0.,0.,1.}}},Yaw(s*.06));
        child(in+1,in,Mix(tip,Roll(-s*hand),open));
    }
    for(int side=0;side<2;side++) child(6+side,0,Times(r[0].m[2][2]>0. && flies<.5?Nod(-.62*peck):Nod(0.),Nod(flies*1.35+(1.-flies)*(b.hop>0.?.5*std::sin(b.step*Round+side*3.1416):0.))));
    for(int k=0;k<Bones;k++) {
        const V3 o=Put(r[size_t(k)],{Joints[k].x,Joints[k].y,Joints[k].z});
        const double t[3]={at[size_t(k)].x-o.x,at[size_t(k)].y-o.y,at[size_t(k)].z-o.z};
        // The engine's y runs the other way, and it counts in centimetres (as in Dog::Export).
        static constexpr double F[3]={1.,-1.,1.};
        for(int row=0;row<3;row++) { for(int c=0;c<3;c++) out[k*12+row*4+c]=float(F[row]*r[size_t(k)].m[row][c]*F[c]); out[k*12+row*4+3]=float(F[row]*t[row]*100.); }
    }
}
}
