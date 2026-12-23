#include "IslandNoordSpel.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace island::noord
{
namespace
{
double Off(const Hand& h,const Wonder& w) { return std::hypot(h.x-w.x,h.y-w.y); }
void Own(const Wonder& w,double x,double y,double& u,double& v) { const double c=std::cos(w.yaw),s=std::sin(w.yaw),dx=x-w.x,dy=y-w.y; u=(dx*c+dy*s)/w.size; v=(dy*c-dx*s)/w.size; }
constexpr double Reach=90.,WindX=.911,WindY=.412;      // further away nothing has to live
}
double Lump::Shown() const { return size*std::clamp((150.-age)/25.,0.,1.); }
double Devil::Shown() const { const double t=std::min({1.,age/3.,(life-age)/4.}); return t<=0.?0.:t*t*(3.-2.*t); }
void Play::Bob(int floe,double time,double& down,double& lx,double& ly)
{
    const Floe& f=Floes()[size_t(floe)]; const double own=floe*2.39996,pace=1.05/std::sqrt(std::max(.6,f.size*.7)),much=.030/std::max(1.,f.size*.8); down=much*std::sin(time*pace+own); lx=much*.22*std::sin(time*pace*.83+own*1.7); ly=much*.22*std::sin(time*pace*.71+own*2.3);
}
void Play::Cap(const Wonder& w,int k,double& x,double& y) { const double a=w.yaw+k*6.28318530718/Caps; x=w.x+std::cos(a)*3.1*w.size; y=w.y+std::sin(a)*3.1*w.size; }
void Play::Start()
{
    ready=true; const auto& all=Wonders(); int group=-1;
    for(int i=0;i<int(all.size());i++) switch(all[size_t(i)].what) {
        case What::Rocker: rockers.push_back({i}); break;
        case What::Mole: if(all[size_t(i)].group!=group) { group=all[size_t(i)].group; moles.push_back({i,0}); } moles.back().many++; break;
        case What::Ring: rings.push_back({i}); break;
        case What::Heap: heaps.push_back({i}); break;
        case What::Ribs: ribs.push_back({i,{}}); break;
        case What::Bell: bells.push_back({i}); break;
        case What::Front: fronts.push_back(i); break;
        default: break;
    }
}
// Floes in squares of 32 metres, so that the one under his feet is found at once.
int Play::FloeAt(double x,double y)
{
    constexpr double Cell=32.; static const int W=int(2*world::HalfX/Cell)+1,H=int(2*world::HalfY/Cell)+1; const auto& all=Floes();
    static const std::vector<std::vector<int>> at=[&] { std::vector<std::vector<int>> v(size_t(W)*size_t(H)); for(int k=0;k<int(all.size());k++) { const Floe& f=all[size_t(k)]; const double r=FloeWide[f.kind]*f.size; for(int j=int((f.y-r+world::HalfY)/Cell);j<=int((f.y+r+world::HalfY)/Cell);j++) for(int i=int((f.x-r+world::HalfX)/Cell);i<=int((f.x+r+world::HalfX)/Cell);i++) if(i>=0 && j>=0 && i<W && j<H) v[size_t(j)*size_t(W)+size_t(i)].push_back(k); } return v; }();
    const int i=int((x+world::HalfX)/Cell),j=int((y+world::HalfY)/Cell); if(x<-world::HalfX || y<-world::HalfY || i>=W || j>=H) return -1;
    for(const int k:at[size_t(j)*size_t(W)+size_t(i)]) { const Floe& f=all[size_t(k)]; if(std::hypot(f.x-x,f.y-y)<FloeWide[f.kind]*f.size) return k; }
    return -1;
}
// A piece comes off the front: one great block and what goes with it. Never where somebody could be under it.
void Play::Crash(int front,std::span<const Hand> hands)
{
    const Wonder& w=Wonders()[size_t(front)]; const double c=std::cos(w.yaw),s=std::sin(w.yaw),side=(Luck()*2.-1.)*7.*w.size,ahead=6.8*w.size,high=(8.5+3.5*Luck())*w.size;
    const double x=w.x+c*ahead-s*side,y=w.y+s*ahead+c*side; for(const Hand& h:hands) if(std::hypot(h.x-(x+c*7.),h.y-(y+s*7.))<20.) return;
    int made=0; for(Lump& l:lumps) if(!l.on && made<7) {
        const bool big=!made; l=Lump{}; l.on=true; l.kind=big?0:1+int(Luck()*1.99); l.size=big?2.3+1.3*Luck():.9+1.5*Luck();
        l.x=x+(big?0.:(Luck()-.5)*5.); l.y=y+(big?0.:(Luck()-.5)*5.); l.z=w.z+high+(big?0.:(Luck()-.2)*4.); l.yaw=w.yaw; l.vx=c*(1.1+Luck()*1.4); l.vy=s*(1.1+Luck()*1.4); l.vp=.25+.6*Luck(); l.vr=(Luck()-.5)*.9; l.age=big?0.:-.25*Luck(); made++;
    }
    if(made) signs.push_back({Sign::Break,x,y,w.z+high,1.,0});
}
void Play::Step(double dt,const Air& air,std::span<const Hand> hands)
{
    signs.clear(); if(dt<=0. || hands.empty()) return; if(!ready) Start(); dt=std::min(dt,.1); const auto& all=Wonders();
    const auto nearest=[&](const Wonder& w) { double d=1e9; for(const Hand& h:hands) d=std::min(d,Off(h,w)); return d; };
    for(Rocker& r:rockers) {
        const Wonder& w=all[size_t(r.id)]; const double away=nearest(w); if(away>Reach && !r.on) continue;
        double ax=-4.4*r.tx-.34*r.vx,ay=-4.4*r.ty-.34*r.vy;                             // ten tons: three seconds there and back, and it goes on for a long time
        for(const Hand& h:hands) {
            const double dx=w.x-h.x,dy=w.y-h.y,d=std::max(.01,std::hypot(dx,dy)); if(d>2.3*w.size+h.half) continue;
            if(h.z>w.z+2.4*w.size) { if(d<1.9*w.size) { ax-=dx*.16; ay-=dy*.16; } continue; }         // on top: it leans to where he stands
            const double push=(h.vx*dx+h.vy*dy)/d; if(push>.25 && h.z>w.z-1.5) { const double f=std::min(1.7,.42*push*(h.foot?1.:1.3)); ax+=dx/d*f; ay+=dy/d*f; }
        }
        const double before=r.tx*r.vx+r.ty*r.vy; r.vx+=ax*dt; r.vy+=ay*dt; r.tx+=r.vx*dt; r.ty+=r.vy*dt;
        const double lean=std::hypot(r.tx,r.ty),pace=std::hypot(r.vx,r.vy);
        if(lean>Lean) { const double k=Lean/lean,out=(r.tx*r.vx+r.ty*r.vy)/lean; r.tx*=k; r.ty*=k; if(out>0.) { if(out>.05) signs.push_back({Sign::Tok,w.x,w.y,w.z+RockOn*w.size,std::min(1.,out*5.),1}); r.vx-=1.45*out*r.tx/Lean; r.vy-=1.45*out*r.ty/Lean; } }
        else if(before<0. && r.tx*r.vx+r.ty*r.vy>=0. && pace>.03) signs.push_back({Sign::Tok,w.x,w.y,w.z+RockOn*w.size,std::min(.7,pace*3.),0});      // through its middle: tok
        r.on=lean>.0008 || pace>.0015; if(!r.on) r.tx=r.ty=r.vx=r.vy=0.;
    }
    // ---- Snow devils. Two at most, only on open ground where snow lies (or on the dry steppe), only by day and when it is dry.
    { const Hand& me=hands[0]; nextDevil-=dt;
      if(nextDevil<=0.) { nextDevil=9.+14.*Luck(); Devil* d=nullptr; for(Devil& e:devils) if(!e.on) d=&e;
          if(d && air.night<.5 && air.rain<.1) for(int turn=0;turn<6;turn++) {
              const double a=Luck()*6.2831853,far=38.+45.*Luck(),x=me.x+std::cos(a)*far,y=me.y+std::sin(a)*far; if(std::abs(x)>world::HalfX-60. || std::abs(y)>world::HalfY-60.) continue;
              const auto b=shape::CountryAt(x,y).first; const bool white=b==shape::Biome::Snow || b==shape::Biome::Tundra,dry=b==shape::Biome::Steppe; const double z=Terrain(x,y); if(!(white || dry) || z<1.5 || std::abs(Terrain(x+4.,y)-z)+std::abs(Terrain(x,y+4.)-z)>2.2) continue;
              *d=Devil{}; d->on=true; d->dust=dry; d->x=x; d->y=y; d->z=z; d->way=Luck()*6.28; d->life=22.+20.*Luck(); d->high=4.5+4.5*Luck(); break; } }
      for(Devil& d:devils) if(d.on) {
          d.age+=dt; const double off=std::hypot(me.x-d.x,me.y-d.y); if(d.age>=d.life || off>130.) { d.on=false; continue; }
          if(off<1.6+me.half && d.with<=0. && d.life-d.age>5.) { d.with=.01; d.life=d.age+7.5; signs.push_back({Sign::Whirl,d.x,d.y,d.z,1.,d.dust}); }
          double vx,vy; if(d.with>0. && d.with<3.6) { d.with+=dt; vx=(me.x-d.x)*4.; vy=(me.y-d.y)*4.; const double v=std::hypot(vx,vy); if(v>7.) { vx*=7./v; vy*=7./v; } }        // it dances with him
          else { d.way+=(1.7*std::sin(air.time*.53+d.high*9.)+.8*std::sin(air.time*1.27+d.high*5.))*dt; const double v=2.1+1.2*std::sin(air.time*.31+d.high); vx=.9*WindX*1.6+std::cos(d.way)*v; vy=.9*WindY*1.6+std::sin(d.way)*v; }
          if(Terrain(d.x+vx*1.4,d.y+vy*1.4)<1.) { vx=vy=0.; d.way+=2.6*dt; }          // the sea is no place for it: it stays where it is and turns until there is land before it
          d.x+=vx*dt; d.y+=vy*dt; const double z=Terrain(d.x,d.y); if(z<.6 || std::abs(z-d.z)>1.5) d.life=std::min(d.life,d.age+1.5); d.z+=(z-d.z)*std::min(1.,dt*6.);
      } }
    // ---- The floes round him, asked again twice a second.
    look-=dt; if(look<=0.) { look=.5; bobs.clear(); const Hand& me=hands[0]; if(FloeAt(me.x,me.y)>=0 || shape::SeabedAt(me.x,me.y)==shape::Seabed::Ice) { const auto& f=Floes(); for(double y=-24.;y<=24.;y+=4.) for(double x=-24.;x<=24.;x+=4.) { const int k=FloeAt(me.x+x,me.y+y); if(k>=0 && FloeWide[f[size_t(k)].kind]*f[size_t(k)].size<9. && bobs.size()<24 && std::find(bobs.begin(),bobs.end(),k)==bobs.end()) bobs.push_back(k); } } }
    for(Moles& m:moles) {
        const Wonder& first=all[size_t(m.from)]; double d=nearest(first); if(d>45. && !m.out && m.up<=0.) continue;
        if(m.out) { // it is up, looks round, and is gone as soon as he comes too near
            const Wonder& w=all[size_t(m.at)]; const Hand* h=&hands[0]; for(const Hand& q:hands) if(Off(q,w)<Off(*h,w)) h=&q; d=Off(*h,w);
            m.up=std::min(1.,m.up+dt*4.5); m.wait-=dt; const double to=std::atan2(h->y-w.y,h->x-w.x); m.look+=std::remainder(to-m.look,6.28318530718)*std::min(1.,dt*5.);
            if(d<1.7+h->half+.12*std::hypot(h->vx,h->vy) || m.wait<0.) { m.out=false; m.wait=(d<4.?.35:1.2)+1.3*Luck(); signs.push_back({Sign::Hide,w.x,w.y,w.z,d<4.?1.:.4,0}); }
        } else {
            m.up=std::max(0.,m.up-dt*7.); m.wait-=dt; if(m.wait>0. || m.up>0. || d>24.) continue;
            int pick=-1; double best=1e9; for(int k=0;k<m.many;k++) { const Wonder& w=all[size_t(m.from+k)]; const double q=nearest(w); if(m.from+k==m.at || q<2.6) continue; const double v=q+7.*Luck(); if(v<best) { best=v; pick=m.from+k; } }
            if(pick<0) { m.wait=.6; continue; }
            m.at=pick; m.out=true; m.up=0.; m.wait=3.5+3.*Luck(); const Wonder& w=all[size_t(pick)]; m.look=w.yaw; signs.push_back({Sign::Peek,w.x,w.y,w.z,1.,int(Luck()*3.)});
        }
    }
    for(Ring& r:rings) {
        const Wonder& w=all[size_t(r.id)]; const double d=nearest(w); r.rest=std::max(0.,r.rest-dt); if(d>Reach) { r.run=-1.; continue; }
        bool in=false; for(const Hand& h:hands) in|=h.foot && Off(h,w)<2.6*w.size && std::abs(h.z-w.z)<2.;
        if(r.run<0.) { if(in && r.rest<=0.) r.run=0.; else continue; }
        const int was=int(r.run); r.run+=dt*(r.run<Caps?6.2:3.); for(int k=was;k<int(r.run) && k<Caps;k++) { double x,y; Cap(w,k,x,y); signs.push_back({Sign::Glow,x,y,w.z+.45*w.size,1.,k}); }
        if(was<Caps && r.run>=Caps) signs.push_back({Sign::Tune,w.x,w.y,w.z+.3,1.,0});
        if(r.run>Caps+18.) { r.run=-1.; r.rest=in?4.:1.; }
    }
    for(Heap& p:heaps) {
        const Wonder& w=all[size_t(p.id)]; const double d=nearest(w); if(d>Reach) { p.flat=0.; continue; }
        for(const Hand& h:hands) { const double v=std::hypot(h.vx,h.vy)+std::max(0.,-h.vz)*1.2; if(p.flat<.35 && Off(h,w)<1.15*w.size+h.half && h.z<w.z+1.3*w.size && v>1.8) { p.flat=1.; p.again=14.; signs.push_back({Sign::Heap,w.x,w.y,w.z,std::min(1.,v/9.),h.foot?0:1}); } }
        if(p.flat>0.) { p.again-=dt; if(p.again<0. && d>5.) p.flat=std::max(0.,p.flat-dt*.16); }      // the wind brings it together again
    }
    // The ribs stand from x 4 to x -6; he plays them by walking through or along them. Five tones and their octaves: whatever he does, it sounds well.
    for(Ribs& r:ribs) {
        const Wonder& w=all[size_t(r.id)]; if(nearest(w)>Reach) continue;
        for(int k=0;k<18;k++) { bool in=false; double x=0.,y=0.,much=0.; for(const Hand& h:hands) { double u,v; Own(w,h.x,h.y,u,v); const double at=5.-k*.60; if(std::abs(u-at)<.30 && std::abs(v)<2.6+h.half && h.z<w.z+3. && std::hypot(h.vx,h.vy)>.4) { in=true; x=h.x; y=h.y; much=std::min(1.,std::hypot(h.vx,h.vy)/5.); } }
            if(in && !r.in[size_t(k)]) signs.push_back({Sign::Note,x,y,w.z+1.2,.35+.65*much,k});
            r.in[size_t(k)]=in; }
    }
    for(Bell& b:bells) {
        const Wonder& w=all[size_t(b.id)]; b.next-=dt; if(b.next>0. || nearest(w)>25.) continue;
        for(const Hand& h:hands) { double u,v; Own(w,h.x,h.y,u,v); if(u>-.6 && u<4.6 && std::abs(v)<6.5 && std::hypot(h.vx,h.vy)>.6 && h.z<w.z+6.) { b.next=.09+.22*Luck(); signs.push_back({Sign::Chime,h.x,h.y,h.z+2.2,.4+.6*Luck(),int(Luck()*8.)}); break; } }
        if(b.next<=0. && air.wind>.45) { b.next=.8+3.*Luck()/air.wind; const double q=(Luck()*2.-1.)*5.; signs.push_back({Sign::Chime,w.x-std::sin(w.yaw)*q,w.y+std::cos(w.yaw)*q,w.z+3.+6.*Luck(),.18,int(Luck()*8.)}); }
    }
    // The glacier: now and then by itself, and sooner when he blows his horn at it.
    if(!fronts.empty()) {
        double d=1e9; int at=-1; for(const int k:fronts) { const double q=nearest(all[size_t(k)])*(1.+.5*Luck()); if(q<d) { d=q; at=k; } }
        if(d<420.) { nextBreak-=dt; if(air.horn && d<170. && nextBreak>1.6) { nextBreak=.7+.8*Luck(); signs.push_back({Sign::Crack,all[size_t(at)].x,all[size_t(at)].y,8.,.7,0}); } if(nextBreak<0.) { const size_t n=signs.size(); Crash(at,hands); nextBreak=signs.size()>n?26.+40.*Luck():3.; } }
    }
    for(Lump& l:lumps) if(l.on) {
        l.age+=dt; if(l.age<0.) continue; const double floor=std::max(-1.e9,Terrain(l.x,l.y)),half=.9*l.size; if(l.age>150.) { l.on=false; continue; }
        if(l.z>.25*l.size && !l.wet) { l.vz-=9.8*dt; }
        else { // in the water: up again, and it rocks itself quiet
            if(!l.wet) { l.wet=true; signs.push_back({Sign::Plunge,l.x,l.y,0.,std::min(1.,l.size/3.*(-l.vz)/11.),l.kind}); l.vz*=.35; l.vp*=1.8; }
            const double rest=-.38*l.size+.05*std::sin(air.time*1.3+l.x),k=std::exp(-1.1*dt); l.vz+=((rest-l.z)*5.5)*dt; l.vz*=k; l.vx*=std::exp(-.35*dt); l.vy*=std::exp(-.35*dt); l.vp*=std::exp(-.8*dt); l.vr*=std::exp(-.8*dt);
            l.vx+=.05*dt*.91; l.vy+=.05*dt*.41;
            for(const Hand& h:hands) { const double dx=l.x-h.x,dy=l.y-h.y,q=std::hypot(dx,dy),r=half+h.half+1.2; if(q<r && h.z<3.) { const double f=(r-q)*9.*dt/std::max(.2,q); l.vx+=dx*f; l.vy+=dy*f; } }      // it makes way for a boat
        }
        l.x+=l.vx*dt; l.y+=l.vy*dt; l.z+=l.vz*dt; l.pitch+=l.vp*dt; l.roll+=l.vr*dt;
        if(floor>l.z-half*.7) { if(floor>-.3 && l.wet) { l.vx*=std::exp(-3.*dt); l.vy*=std::exp(-3.*dt); } if(l.z<floor+half*.7) { l.z=floor+half*.7; if(l.vz<0.) { if(!l.wet && l.vz<-2.) signs.push_back({Sign::Plunge,l.x,l.y,floor,.5,3}); l.vz*=-.2; l.wet=true; } } }
    }
    // The floe under his feet: it gives way a hand's breadth, leans to his side, and comes up again when he is gone.
    for(const Hand& h:hands) {
        if(!h.foot || h.z>1.6 || h.z<-.4 || h.y>-1500.) continue;
        const int k=FloeAt(h.x,h.y); if(k<0 || h.z>FloeHigh*Floes()[size_t(k)].tall+.35) continue;
        Dip* mine=nullptr; for(Dip& d:dips) if(d.floe==k) mine=&d; if(!mine) { for(Dip& d:dips) if(!mine || std::abs(d.down)+std::abs(d.v)<std::abs(mine->down)+std::abs(mine->v)) mine=&d; *mine=Dip{k}; mine->v=std::clamp(.25+.10*std::max(0.,-h.vz)+.03*std::hypot(h.vx,h.vy),.2,.9); signs.push_back({Sign::Dip,h.x,h.y,.2,std::min(1.,mine->v),Luck()<.5?0:1}); }
        const Floe& f=Floes()[size_t(k)]; const double r=FloeWide[f.kind]*f.size; mine->lx+=((h.x-f.x)/r*.045*std::min(1.,3./r)-mine->lx)*std::min(1.,dt*3.); mine->ly+=((h.y-f.y)/r*.045*std::min(1.,3./r)-mine->ly)*std::min(1.,dt*3.); mine->v+=dt*.55*std::min(1.,9./(r*r));
    }
    for(Dip& d:dips) if(d.floe>=0) { const double r=FloeWide[Floes()[size_t(d.floe)].kind]*Floes()[size_t(d.floe)].size; d.v+=(-9.*d.down-1.9*d.v)*dt; d.down=std::clamp(d.down+d.v*dt*std::min(1.,6./r),-.05,.16); bool on=false; for(const Hand& h:hands) on|=FloeAt(h.x,h.y)==d.floe && h.z<1.6; if(!on) { const double k=std::exp(-2.*dt); d.lx*=k; d.ly*=k; if(std::abs(d.down)<.002 && std::abs(d.v)<.01 && std::hypot(d.lx,d.ly)<.001) d=Dip{}; } }
}
}
