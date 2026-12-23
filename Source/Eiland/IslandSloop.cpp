// The Boemterrein (IslandSloop.h): the press with its appetite, the flat and the chimney that come down and stand up again, the paint cannons. Every piece of
// what falls is a sum of the seconds since the plunger went down; only shots and splashes have a life of their own.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.14159265358979,Quarter=PI_*.5;
double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
// The same dice for everybody: a number from 0 to 1 that belongs to a piece and to how often it fell.
double Dice(int a,int b,int c=0) { unsigned h=unsigned(a)*374761393u+unsigned(b)*668265263u+unsigned(c)*2147483647u+97u; h=(h^(h>>13))*1274126177u; h^=h>>16; return double(h&0xffffffu)/16777216.; }
double Wide(int a,int b,int c=0) { return Dice(a,b,c)*2.-1.; }
constexpr double Pull=9.5,RowEvery=.78,Hop=.75,PipeStart=Sloop::Bang+.2,PipeLong=Sloop::PipeHigh/Sloop::Rings,Lands=PipeStart+3.31;
double Leans(double t) { return t<=0.?0.:std::min(Quarter,.022*(std::cosh(1.5*std::min(t,4.))-1.)); }
Sloop::Spot Between(const Sloop::Spot& a,const Sloop::Spot& b,double k)
{
    Sloop::Spot o; const auto Way=[&](double p,double q) { return p+std::remainder(q-p,2.*PI_)*k; };
    o.x=a.x+(b.x-a.x)*k; o.y=a.y+(b.y-a.y)*k; o.z=a.z+(b.z-a.z)*k; o.yaw=Way(a.yaw,b.yaw); o.pitch=a.pitch+(b.pitch-a.pitch)*k; o.roll=a.roll+(b.roll-a.roll)*k; return o;
}
double Pulse(double since) { return since<=0. || since>1.?1.:1.+.10*std::exp(-7.*since)*std::sin(21.*since); }
}

// ------------------------------------------------------------------ the press
double Sloop::Jaw() const
{
    const double t=hap.t,idle=1.-.05*hap.near*(.5+.5*std::sin(clock*2.1));
    if(hap.kind==1) return t<.85?1.+.12*Soft(t/.7):t<Sneeze?1.12-.72*Soft((t-.85)/.2):t<2.?.40+.60*Soft((t-Sneeze)/.5):idle;
    const double low=hap.empty?0.:.13;
    if(t<Slam) return 1.-(1.-low)*(t/Slam)*(t/Slam);
    if(hap.kind==2) return t<.45?low:t<1.3?low+(1.-low)*Soft((t-.45)/.85):idle;
    if(t<1.45) { const double u=(t-Slam)/(1.45-Slam)*3.; return low+.20*std::pow(std::sin(PI_*u),2.); }
    if(t<Chewed) return low+(1.-low)*Soft((t-1.45)/(Chewed-1.45));
    if(t>2.15 && t<2.9) return 1.-.45*std::sin(PI_*(t-2.15)/.75);                    // and a burp
    return idle;
}

double Sloop::Squash() const
{
    if(flatRide<0) return 1.;
    if(hap.t<Chewed && hap.kind==0) return hap.t<Slam?1.-.7*hap.t/Slam:.30+.10*std::pow(std::sin(PI_*(hap.t-Slam)*2.3),2.);
    if(flat>0.) return .30+(flat<2.?.05*(2.-flat)*std::sin(clock*34.):0.);
    if(popped<1.2) return popped<.09?.3+.95*popped/.09:1.+.25*std::exp(-4.5*(popped-.09))*std::cos(17.*(popped-.09));
    return 1.;
}

void Sloop::Bite(Game&,int kind)
{
    hap.t=0.; hap.kind=kind; ++hap.count; if(kind==1) Tell(Say::Sniff,BoomX+HapX,BoomY+HapY,Ground+3.);
}

void Sloop::Eat(Game& g,double dt)
{
    const double X=BoomX+HapX,Y=BoomY+HapY; Pose& p=g.fleet[size_t(g.active)]; const double was=hap.t; hap.t=std::min(99.,hap.t+dt); popped=std::min(9.,popped+dt);
    const auto In=[&](const Pose& q,double deep) { return std::abs(q.x-X)<HapHalf-.4 && std::abs(q.y-Y)<deep && q.z<Ground+3.; };
    const bool drives=g.active!=Foot && g.KindOf(g.active)==Kind::Car && g.crash.lost<0,fits=drives && g.Ride().length<11.;
    const double gone=std::hypot(p.x-X,p.y-Y); hap.near=std::clamp(hap.near+(gone<26.?dt*1.5:-dt),0.,1.); hap.look=gone<60.?std::atan2(p.x-X,-(p.y-Y)):0.;
    if(gone>HapDeep+3.5) armed=true;
    const bool rests=hap.t>3.1;
    if(waiting>=0) {                                                                  // a friend pulled the handle, or his ride was eaten
        const int kind=waiting; waiting=-1; if(hap.t>2.2) { hap.empty=kind==2; Bite(g,kind); if(kind!=1 && fits && In(p,2.6)) { hap.empty=false; hap.kind=0; held=true; armed=false; } }
    } else if(rests && armed && fits && In(p,1.5)) {
        armed=false; const bool fast=std::abs(p.speed)>17.; hap.empty=fast; Bite(g,fast?2:0); held=!fast; pending[0]=fast?2:0;
    } else if(rests && armed && g.active==Foot && !g.airborne && !g.werf.Busy() && In(p,2.2)) { armed=false; hap.empty=true; Bite(g,1); pending[0]=1; }
    if(held) {
        if(was<=0. || hap.t<=dt*1.5) { heldX=p.x; heldY=p.y; heldYaw=p.yaw; heldSpeed=p.speed; flatRide=int(g.active); flat=0.; }
        if(!drives || flatRide!=int(g.active)) held=false;
        else if(hap.t<Chewed) {
            // It has him: he rocks along with the chewing, and he can sound his horn in there.
            const double k=Soft(hap.t/.25); p.x=heldX+(X-heldX)*k; p.y=heldY+(Y-heldY)*k*.6; p.yaw=heldYaw; p.speed=0.; g.crash.kickX=g.crash.kickY=g.crash.twist=0.; if(!g.airborne) p.vz=0.;
        } else { held=false; flat=FlatFor; p.speed=heldSpeed<-.5?-6.5:6.5; }
    }
    if(flat>0. && !held && (flat-=dt)<=0.) {
        flat=0.; popped=0.; const Pose& r=g.fleet[size_t(flatRide)]; Tell(Say::Pop,r.x,r.y,r.z+.8);
        if(int(g.active)==flatRide && drives && !g.airborne) { p.vz=3.4; g.airborne=true; }
    }
    if(flatRide>=0 && flat<=0. && popped>1.3 && !held && hap.t>Chewed) flatRide=-1;
    // What it sounds like, in turn.
    const auto At=[&](double when) { return was<when && hap.t>=when; };
    if(hap.kind==0) {
        if(At(Slam)) Tell(Say::Snap,X,Y,Ground+2.,1.);
        for(int i=0;i<3;i++) if(At(Slam+.30+.43*i)) Tell(Say::Chew,X,Y,Ground+2.,1.,i);
        if(At(2.2)) Tell(Say::Burp,X,Y-HapDeep,Ground+3.,1.,-1);
    } else if(hap.kind==2) { if(At(Slam)) Tell(Say::Air,X,Y,Ground+2.); }
    else if(At(Sneeze)) {
        Tell(Say::Sneeze,X,Y-HapDeep,Ground+2.4);
        if(g.active==Foot && !g.werf.Busy() && In(p,6.)) { g.crash.kickX+=Wide(hap.count,3)*1.5; g.crash.kickY-=12.; p.vz=6.4; g.airborne=true; }
    }
}

// ------------------------------------------------------------------ what comes down
int Sloop::Side(int k) { return k<Bays*Storeys?0:k<Bays*Storeys*2?1:k<Bays*Storeys*2+Storeys*2?2:k<Panels?3:4; }

double Sloop::Shiver() const { const double t=falls[0].t; return t<1.1 || t>=Bang+.6?0.:Soft((t-1.1)/1.2); }

Sloop::Spot Sloop::Piece(int k) const
{
    const Fall& f=falls[0]; const double t=f.t,X=BoomX+FlatX,Y=BoomY+FlatY,Hx=Bays*Bay*.5,Hy=FlatDeep*.5; const int side=Side(k),n=f.count; const bool turned=n&1;
    Spot home,rest; int row=0; double order=0.;
    if(side<2) { const int i=k-(side?Bays*Storeys:0),col=i%Bays; row=i/Bays; order=turned?Bays-1-col:col; home.x=X+(col-(Bays-1)*.5)*Bay; home.y=Y+(side?Hy-.18:-Hy+.18); home.yaw=side?Quarter:-Quarter; }
    else if(side<4) { const int i=k-Bays*Storeys*2-(side==3?Storeys*2:0); row=i/2; order=(side==3)!=turned?Bays-1:0; home.x=X+(side==3?Hx-.18:-Hx+.18); home.y=Y+(i%2?1.:-1.)*FlatDeep*.25; home.yaw=side==3?0.:PI_; }
    else { const int i=k-Panels; row=i/3; order=(turned?2-i%3:i%3)*2.+.5; home.x=X+(i%3-1)*Bay*2.; home.y=Y; }
    home.z=Ground+(side==4?(row+1.)*Storey:(row+.5)*Storey);
    if(t>=Whole) return home;
    const double out=side==4?0.:1.9+row*(side<2?1.72:1.5)+Dice(k,n)*.7,cx=std::cos(home.yaw),cy=std::sin(home.yaw);
    rest=home; rest.x=home.x+(side==4?0.:cx*out-cy*Wide(k,n,1)*.8+(side<2?(home.x-X)*.05:0.)); rest.y=home.y+(side==4?0.:cy*out+cx*Wide(k,n,1)*.8);
    rest.z=side==4?Ground-1.-.35*row:Ground+.17+.10*(row%2)+.05*Dice(k,n,2); rest.pitch=side==4?Wide(k,n,3)*.05:Quarter+Wide(k,n,3)*.07; rest.yaw=home.yaw+(side==4?0.:Wide(k,n,4)*.28); rest.roll=side==4?Wide(k,n,5)*.05:0.;
    if(t<Rest) {
        const double begin=Bang+.085*order+.05*Dice(k,n,6),s=t-begin,drop=home.z-rest.z; Spot o=home;
        if(const double giggle=Shiver();giggle>0. && s<=0.) { const double up=(home.z-Ground)/16.; o.x+=giggle*.10*up*std::sin(t*23.); o.roll=giggle*.006*std::sin(t*23.+.6)*(side<2?1.:0.); o.z+=giggle*.03*std::sin(t*31.+row); }
        if(s<=0.) return o;
        const double u=std::min(1.,.5*Pull*s*s/drop),w=Soft((u-.30)/.70),after=s-std::sqrt(2.*drop/Pull); o=Between(home,rest,w); o.z=home.z-drop*u;
        if(after>0. && side!=4) { o.z+=.22*std::exp(-4.*after)*std::abs(std::sin(7.*after)); o.pitch-=.13*std::exp(-5.*after)*std::abs(std::sin(9.*after)); }
        return o;
    }
    // Back up, a row at a time: every piece hops into its place.
    const double begin=Rest+row*RowEvery+order*.06+(side==4?.34:0.),hop=Hop+.10*row,v=(t-begin)/hop; if(v<=0.) return rest;
    Spot o=Between(rest,home,Soft(v)); if(v<1.) o.z+=1.7*std::sin(PI_*v); o.size=Pulse(t-begin-hop); return o;
}

Sloop::Spot Sloop::Ring(int k) const
{
    const double t=falls[1].t,X=BoomX+PipeX,Y=BoomY+PipeY; const int n=falls[1].count;
    Spot home; home.x=X; home.y=Y; home.z=Ground+(k+.5)*PipeLong; if(t>=Whole) return home;
    const auto Falling=[&](double when) {
        // One stiff stick of stones, whose top stays behind a little, as real ones do.
        Spot o; double x=X,z=Ground,a=0.; for(int j=0;j<=k;j++) { a=Leans(when-PipeStart-.055*j); const double l=j==k?.5*PipeLong:PipeLong; x-=std::sin(a)*l; z+=std::cos(a)*l; }
        o.x=x; o.y=Y; o.z=z+(1.35-.045*k)*std::sin(a); o.pitch=a; return o;
    };
    const auto Lies=[&] { Spot o=Falling(Rest); o.x-=.16*k; o.y+=Wide(k,n)*.45; o.yaw=Wide(k,n,1)*.16; o.z=Ground+1.30-.045*k; o.pitch=Quarter; return o; };
    if(t<Rest) {
        Spot o=Falling(t); const double after=t-Lands-.055*k;
        if(t<PipeStart && t>1.1) o.x+=.05*Soft((t-1.1)/1.2)*(k/double(Rings))*std::sin(t*23.);
        if(after>0.) { const double w=Soft(after/.5); o=Between(o,Lies(),w); o.z+=.35*std::exp(-4.*after)*std::abs(std::sin(7.*after)); }
        return o;
    }
    const double begin=Rest+.2+k*.45,v=(t-begin)/1.5; if(v<=0.) return Lies();
    Spot o=Between(Lies(),home,Soft(v)); if(v<1.) o.z+=3.*std::sin(PI_*v); o.size=Pulse(t-begin-1.5); return o;
}

double Sloop::Heap() const { const double t=falls[0].t; return t<Rest?Soft((t-Bang-.7)/1.3):1.-Soft((t-Rest-.2)/2.6); }

double Sloop::High() const
{
    const double t=falls[0].t,all=Storeys*Storey+.8; if(t>=Whole) return all;
    if(t<Rest) { const double s=t-Bang-.30; return s<=0.?all:std::max(0.,all-.5*Pull*s*s); }
    return all*std::clamp((t-Rest-.55)/(Storeys*RowEvery),0.,1.);
}

bool Sloop::Thing(int i,Spot& at) const
{
    const Fall& f=falls[0]; if(f.count<=0 || f.t>=Bang+30.) return false;
    const Inside what=Holds(); const int kind=what==Inside::Everything?i%3:int(what),n=f.count; const double s=f.t-Bang-.55-.012*i; if(s<=0.) return false;
    const double X=BoomX+FlatX,Y=BoomY+FlatY,sx=X+Wide(i,n,11)*11.,sy=Y+Wide(i,n,12)*3.5,sz=Ground+1.5+Dice(i,n,13)*7.;
    at=Spot(); at.yaw=Wide(i,n,14)*PI_;
    if(kind==0) {
        const double a=Dice(i,n,15)*2.*PI_,k=4.*(1.-std::exp(-1.3*s)); at.x=sx+std::cos(a)*k+.7*std::sin(s*.7+i)+.22*s; at.y=sy+std::sin(a)*k+.6*std::sin(s*.6+i*2.); at.z=sz+(2.6+.9*Dice(i,n,16))*s; at.roll=.12*std::sin(s*1.3+i); at.size=.85+.5*Dice(i,n,17);
        return at.z<Ground+88.;
    }
    if(f.t>=Whole) return false;
    // Out in a bow, a few hops, and there they lie until the walls come back: then they jump in again.
    const double a=-Quarter+Wide(i,n,15)*(i%4?1.15:3.1),v=(kind==1?4.+8.*Dice(i,n,16):3.+9.*Dice(i,n,16)),bounce=kind==1?.48:.34,g=11.; double x=sx,y=sy,z=sz,vx=std::cos(a)*v,vy=std::sin(a)*v,vz=5.+6.*Dice(i,n,18),left=std::min(s,Rest+.4+.03*i-Bang-.55-.012*i);
    const double low=Ground+(kind==1?.02:.10); double tumble=0.;
    for(int hop=0;hop<6 && left>0.;hop++) {
        const double fly=(vz+std::sqrt(vz*vz+2.*g*std::max(0.,z-low)))/g,d=std::min(left,fly); x+=vx*d; y+=vy*d; z+=vz*d-.5*g*d*d; tumble+=d*(5.-hop); left-=d;
        if(d>=fly) { z=low; vz=(vz-g*fly)*-bounce; vx*=.62; vy*=.62; if(vz<.5) break; } else { vz-=g*d; break; }
    }
    at.x=x; at.y=y; at.z=std::max(low,z); at.pitch=z>low+.05?std::sin(tumble)*.9:0.; at.yaw+=tumble*.7; at.size=kind==1?.9+.5*Dice(i,n,17):.8+.6*Dice(i,n,17);
    const double back=f.t-Rest-.4-.03*i;
    if(back>0.) { const double k=back/.8; if(k>=1.) return false; at.x+=(X-at.x)*Soft(k); at.y+=(Y-at.y)*Soft(k); at.z+=(Ground+3.-at.z)*k+4.*std::sin(PI_*k); at.size*=1.-.6*Soft((k-.6)/.4); }
    return true;
}

bool Sloop::Push(Game&,int which,bool told)
{
    if(which<0 || which>1 || falls[which].t<Whole) return false;
    Fall &f=falls[which],&o=falls[1-which]; ++f.count; f.t=0.; f.both=false; blew[which]=false;
    if(o.t<Bang-.15) { f.t=o.t; f.both=o.both=true; Tell(Say::Finale,BoomX+KnobX,BoomY+KnobY,Ground+3.); }               // two of them, one bang
    Tell(Say::Plunge,BoomX+KnobX+(which?KnobGap:-KnobGap)*.5,BoomY+KnobY,Ground+1.,1.,which); Tell(Say::Siren,BoomX+KnobX,BoomY+KnobY,Ground+6.);
    if(!told) pending[1+which]=1;
    return true;
}

void Sloop::Tumble(Game& g,double dt)
{
    const double X=BoomX+FlatX,Y=BoomY+FlatY,Px=BoomX+PipeX,Py=BoomY+PipeY; Pose& p=g.fleet[size_t(g.active)];
    const bool light=!g.werf.Busy() && !g.space.Busy() && (g.active==Foot || g.Driving()) && p.z<Ground+3.;
    const auto Blow=[&](double nx,double ny,double v) {
        // Only air: it carries him a little way off, and nothing comes down where he lands.
        if(g.active==Foot) { g.crash.kickX+=nx*v; g.crash.kickY+=ny*v; p.vz=5.2; g.airborne=true; } else { g.crash.kickX+=nx*v*.7; g.crash.kickY+=ny*v*.7; }
    };
    for(int w=0;w<2;w++) {
        Fall& f=falls[w]; const double was=f.t; if(f.t>=99.) continue;
        f.t=std::min(99.,f.t+dt); const auto At=[&](double when) { return was<when && f.t>=when; };
        if(At(1.15) && !w) Tell(Say::Giggle,X,Y-5.,Ground+9.);
        const int loads=w?2:Bays; const bool turned=f.count&1;
        for(int i=0;i<loads;i++) if(At(Bang-.45+.085*i)) {
            const double cx=w?Px-1.7+i*.6:X+((turned?Bays-1-i:i)-(Bays-1)*.5)*Bay,cy=w?Py+(i?1.2:-1.2):Y-FlatDeep*.5-.3; Tell(Say::Charge,cx,cy,Ground+.8,.6,i); g.crash.quake=std::max(g.crash.quake,.35); g.crash.quakeX=cx; g.crash.quakeY=cy;
        }
        if(!w) {
            if(At(Bang)) {
                Tell(Say::Crash,X,Y,Ground+4.,1.,0); g.crash.quake=1.; g.crash.quakeX=X; g.crash.quakeY=Y;
                for(Splat& s:splats) if(s.on==1) s.age=1e9;
                const double dx=p.x-X,dy=p.y-Y,hx=Bays*Bay*.5,hy=FlatDeep*.5,ox=std::max(0.,std::abs(dx)-hx),oy=std::max(0.,std::abs(dy)-hy),off=std::hypot(ox,oy);
                if(light && off<11.) { if(ox>oy) Blow(dx>0.?1.:-1.,0.,13.-off*.6); else Blow(dx*.02,dy>0.?1.:-1.,13.-off*.6); }
            }
            if(At(Bang+1.5)) Tell(Say::Thud,X,Y-6.,Ground,1.,0);
            for(int r=0;r<Storeys;r++) if(At(Rest+r*(RowEvery+.10)+Hop)) Tell(Say::Plop,X,Y-FlatDeep*.5,Ground+(r+.5)*Storey,1.,r);
        } else {
            if(At(PipeStart)) for(Splat& s:splats) if(s.on==2) s.age=1e9;
            // Whoever is where the chimney is about to lie is gone before it is.
            if(f.t>Lands-1.5 && f.t<Lands && !blew[1] && light && std::abs(p.y-Py)<4.2 && p.x>Px-PipeHigh-3.5 && p.x<Px+2.) { blew[1]=true; Blow(0.,p.y>Py?1.:-1.,13.); }
            if(At(Lands)) { Tell(Say::Thud,Px-PipeHigh*.6,Py,Ground,1.4,1); g.crash.quake=1.; g.crash.quakeX=Px-14.; g.crash.quakeY=Py; }
            for(int r=0;r<Rings;r++) if(At(Rest+1.65+r*.45)) Tell(Say::Plop,Px,Py,Ground+(r+.5)*PipeLong,1.,r);
        }
        if(At(Whole)) { Tell(Say::Ready,w?Px:X,w?Py:Y,Ground+(w?PipeHigh:16.),1.,w); f.both=false; }
        else if(f.t<Whole) f.both=f.both && falls[1-w].t<Whole;
    }
    // What stops him is what stands: the walls go down and come up again with it. Whoever is on that spot by then rides up on the roof.
    if(flatWall>=0) { const double h=High(); g.walls[size_t(flatWall)].top=h>0.?Ground+h:Ground-60.; }
    const double t=falls[1].t;
    if(pipeWall>=0) g.walls[size_t(pipeWall)].top=t<PipeStart+1.6 || t>=Whole?Ground+PipeHigh:t<Rest?Ground-60.:Ground+std::clamp((t-Rest-1.65)/(Rings*.45),0.,1.)*PipeHigh;
    if(lieWall>=0) g.walls[size_t(lieWall)].top=t>Lands-.1 && t<Rest+.4?Ground+2.35:Ground-60.;
}

// ------------------------------------------------------------------ paint
Sloop::Spot Sloop::Muzzle(int which) const
{
    const Gun& u=guns[which]; Spot o; const double c=std::cos(u.pitch); o.x=BoomX+GunX+std::cos(u.yaw)*c*GunLong; o.y=BoomY+GunY[which]+std::sin(u.yaw)*c*GunLong; o.z=Ground+GunZ+GunHigh+std::sin(u.pitch)*GunLong; o.yaw=u.yaw; o.pitch=u.pitch; return o;
}
Sloop::Spot Sloop::Stands(int which) const { const Gun& u=guns[which]; Spot o; o.x=BoomX+GunX-std::cos(u.yaw)*1.75; o.y=BoomY+GunY[which]-std::sin(u.yaw)*1.75; o.z=Ground+GunZ; o.yaw=u.yaw; return o; }

void Sloop::Fire(Game&,Werf& w,int which,double yaw,double pitch,int colour,bool mine)
{
    Gun& u=guns[which]; u.yaw=yaw; u.pitch=pitch; u.kick=1.; const Spot m=Muzzle(which); Shot& s=shots[size_t(shot++%int(shots.size()))]; const double c=std::cos(pitch);
    s={m.x,m.y,m.z,std::cos(yaw)*c*Speed,std::sin(yaw)*c*Speed,std::sin(pitch)*Speed,0.,colour%Colours,mine}; Tell(Say::Shoot,m.x,m.y,m.z,1.,colour%Colours);
    if(mine) w.told.push_back({Shoots,which,yaw,pitch,double(colour%Colours),0.});
}

void Sloop::Mark(const Game&,double x,double y,double z,double nx,double ny,double nz,int colour,int on)
{
    // Never two exactly in one plane: each lies a hair in front of the one before.
    Splat& s=splats[size_t(splat%MostSplats)]; const double lift=.012+.0004*(splat%40); s={x+nx*lift,y+ny*lift,z+nz*lift,nx,ny,nz,Dice(splat,5)*2.*PI_,.75+.65*Dice(splat,6),0.,colour,on}; ++splat;
}

void Sloop::Paint(Game& g,Werf& w,double dt)
{
    for(Splat& s:splats) if(s.age<1e8) s.age+=dt;
    for(Gun& u:guns) { u.kick=std::max(0.,u.kick-dt*5.); u.load=std::max(0.,u.load-dt); }
    for(Shot& s:shots) {
        if(s.age>=9.) continue;
        s.age+=dt; const double ox=s.x,oy=s.y,oz=s.z; s.vz-=Weight*dt; s.x+=s.vx*dt; s.y+=s.vy*dt; s.z+=s.vz*dt;
        bool hit=false;
        const auto Done=[&](Say what,double size=1.) { hit=true; s.age=99.; Tell(what,s.x,s.y,s.z,size,s.colour); };
        // Into the mouth: it eats everything, and then burps in that colour.
        if(std::abs(s.x-BoomX-HapX)<HapHalf && std::abs(s.y-BoomY-HapY)<HapDeep && s.z<Ground+HapHigh-.4) { Done(Say::Burp); if(hap.t>3.1) { hap.empty=true; Bite(g,2); } continue; }
        for(const auto& o:w.others) if(std::abs(s.x-o.x)<.7 && std::abs(s.y-o.y)<.7 && s.z>o.z && s.z<o.z+1.6 && s.age>.12) { Done(Say::Splash,1.3); break; }
        if(hit) continue;
        g.crash.Walls(g.walls).Near(s.x,s.y,.2,[&](int i) {
            const Block& b=g.walls[size_t(i)]; if(hit || s.z>=b.top || s.z<=b.low || std::abs(s.x-b.x)>=b.halfX || std::abs(s.y-b.y)>=b.halfY) return;
            // The face it came through: the one it was outside of a moment ago.
            const double tx=s.vx>1e-6?(s.x-b.x+b.halfX)/s.vx:s.vx<-1e-6?(b.x+b.halfX-s.x)/-s.vx:1e9,ty=s.vy>1e-6?(s.y-b.y+b.halfY)/s.vy:s.vy<-1e-6?(b.y+b.halfY-s.y)/-s.vy:1e9,tz=s.vz<-1e-6?(b.top-s.z)/-s.vz:1e9;
            const double t=std::min({tx,ty,tz}); double nx=0.,ny=0.,nz=0.; s.x-=s.vx*t; s.y-=s.vy*t; s.z-=s.vz*t; if(t==tz) nz=1.; else if(t==tx) nx=s.vx>0.?-1.:1.; else ny=s.vy>0.?-1.:1.;
            Mark(g,s.x,s.y,s.z,nx,ny,nz,s.colour,i==flatWall?1:i==pipeWall?2:0); Done(Say::Colour);
        });
        if(hit) continue;
        const double floor=Surface(s.x,s.y);
        if(s.z<=floor) { const double k=(oz-floor)/std::max(1e-6,oz-s.z); s.x=ox+(s.x-ox)*k; s.y=oy+(s.y-oy)*k; s.z=floor; if(floor>.1) { Mark(g,s.x,s.y,s.z,0.,0.,1.,s.colour,0); Done(Say::Colour); } else Done(Say::Splash,.6); }
    }
}

// ------------------------------------------------------------------ what he does with it
Sloop::Offer Sloop::Near(const Game& g) const
{
    if(!awake || g.active!=Foot || g.airborne) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)]; const double x=p.x-BoomX,y=p.y-BoomY; if(p.z>Ground+3.) return Offer::Nothing;
    if(std::hypot(x-HapX-LeverX,y-HapY-LeverY)<2. && hap.t>2.6) return Offer::Lever;
    for(int w=0;w<2;w++) if(std::hypot(x-KnobX-(w?KnobGap:-KnobGap)*.5,y-KnobY)<1.25 && falls[w].t>=Whole) return w?Offer::Pipe:Offer::Flat;
    for(int w=0;w<2;w++) if(std::hypot(x-GunX,y-GunY[w])<2.7 && std::abs(p.z-Ground-GunZ)<.8) return Offer::Gun;
    return Offer::Nothing;
}

bool Sloop::Use(Game& g,Werf& w)
{
    const Pose& p=g.fleet[size_t(Foot)];
    switch(Near(g)) {
    case Offer::Nothing: return false;
    case Offer::Lever: waiting=2; pending[0]=2; Tell(Say::Steps,p.x,p.y,p.z+1.); return true;
    case Offer::Flat: return Push(g,0);
    case Offer::Pipe: return Push(g,1);
    case Offer::Gun: {
        gun=std::abs(p.y-BoomY-GunY[0])<std::abs(p.y-BoomY-GunY[1])?0:1; 
        for(const auto& o:w.others) if(const Spot s=Stands(gun);std::hypot(o.x-s.x,o.y-s.y)<1.) { gun=1-gun; break; }                       // that one is taken: the other
        guns[gun].load=.35; guns[gun].colour=gun*3; Tell(Say::Steps,p.x,p.y,p.z); return true; }
    }
    return false;
}

void Sloop::Hear(Game* g,int kind,int which,double a,double b,double c,double)
{
    if(!std::isfinite(a+b+c)) return;
    if(kind==Bitten && which>=0 && which<3) waiting=which;
    if(kind==Pushed && which>=0 && which<2) heard|=1<<which;
    if(kind==Shoots && which>=0 && which<2 && gun!=which && std::abs(a)<7. && std::abs(b)<1.6 && c>=0. && c<Colours) { Gun& u=guns[which]; u.yaw=a; u.pitch=b; u.kick=1.; const Spot m=Muzzle(which); const double k=std::cos(b);
        shots[size_t(shot++%int(shots.size()))]={m.x,m.y,m.z,std::cos(a)*k*Speed,std::sin(a)*k*Speed,std::sin(b)*Speed,0.,int(c),false}; Tell(Say::Shoot,m.x,m.y,m.z,.8,int(c)); }
    (void)g;
}

void Sloop::Settle(const Game& g)
{
    flatWall=pipeWall=lieWall=-1;
    const auto Is=[](const Block& b,double x,double y,double hx) { return std::abs(b.x-BoomX-x)<.02 && std::abs(b.y-BoomY-y)<.02 && std::abs(b.halfX-hx)<.02; };
    for(size_t i=0;i<g.walls.size();i++) { const Block& b=g.walls[i]; if(Is(b,FlatX,FlatY,Bays*Bay*.5)) flatWall=int(i); else if(Is(b,PipeX,PipeY,1.35)) pipeWall=int(i); else if(Is(b,PipeX-PipeHigh*.5-1.,PipeY,PipeHigh*.5)) lieWall=int(i); }
}

void Sloop::Step(Game& g,Werf& w,const Control& c,double dt)
{
    clock+=dt; const Pose& p=g.Player(); awake=std::hypot(p.x-BoomX,p.y-BoomY)<320.;
    if(heard) { for(int k=0;k<2;k++) if(heard&(1<<k)) Push(g,k,true); heard=0; }
    if(awake || falls[0].t<Whole || falls[1].t<Whole) Tumble(g,dt);
    if(awake || held || flat>0. || flatRide>=0) Eat(g,dt); else waiting=-1;
    Paint(g,w,dt);
    keys=gun>=0?c.steer:0.;
    if(gun>=0) {
        Gun& u=guns[gun]; const double turn=std::remainder(c.viewYaw-u.yaw,2.*PI_),k=std::min(1.,dt*16.); u.yaw=std::remainder(u.yaw+turn*k,2.*PI_); u.pitch+=(std::clamp(c.viewPitch+.09,-.22,1.05)-u.pitch)*k;
        if((c.go>.5 || c.jump || c.boost) && u.load<=0.) { u.load=.21; Fire(g,w,gun,u.yaw,u.pitch,u.colour,true); u.colour=(u.colour+1)%Colours; }
    }
    // What he did himself goes to his friends.
    if(pending[0]>=0) w.told.push_back({Bitten,pending[0],0.,0.,0.,0.});
    for(int k=0;k<2;k++) if(pending[1+k]>=0) w.told.push_back({Pushed,k,0.,0.,0.,0.});
    pending[0]=pending[1]=pending[2]=-1;
}
}
