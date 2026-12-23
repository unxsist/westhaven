// The voyage of the cruise ship. See IslandReis.h. No engine types.
#include "IslandInner.h"
#include "IslandSim.h"
#include "IslandReis.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace reis
{
double (*Bottom)(double,double)=Terrain;      // the test puts another land under it
struct Dot { double x,y; };
// Off the quay, stern first, out of the bay with the bow swinging east ... (from the third dot to the last but two)
constexpr Dot Back[]={{LinerX,LinerY-300.},{LinerX,LinerY-150.},{LinerX,LinerY},{LinerX-3.,LinerY+170.},{-322.,1055.},{-420.,1235.},{-600.,1350.},{-850.,1385.},{-1100.,1390.}};
// ... then round the volcano with the sea on her left, past the treasure island and the rim of the Kettle, and in again.
constexpr Dot Round[]={{-1100.,1390.},{-850.,1385.},{-600.,1350.},{-330.,1345.},{60.,1360.},{480.,1270.},{860.,1190.},{1190.,1270.},{1440.,1510.},{1590.,1860.},{1640.,2260.},{1570.,2640.},
    {1330.,2910.},{960.,3060.},{560.,3050.},{180.,2960.},{-160.,2730.},{-440.,2430.},{-700.,2120.},{-800.,1800.},{-690.,1500.},{-470.,1270.},{-335.,1070.},{-292.,890.},{LinerX,LinerY},{LinerX,LinerY-150.},{LinerX,LinerY-300.}};

constexpr double Pi=3.14159265358979323846;
double Hold(double v,double lo,double hi) { return std::max(lo,std::min(hi,v)); }
double Ease(double t) { t=Hold(t,0.,1.); return t*t*(3.-2.*t); }
double Turn(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }

// A smooth line through the dots, a point every SeaWay::Step metres. It runs from dot `from` to dot `to`; the dots before and after them only make sure that it goes smoothly there too.
std::vector<SeaWay::Spot> Line(const Dot* d,int n,int from,int to,bool backwards)
{
    std::vector<Dot> fine; std::vector<int> mark(size_t(n),0);
    for(int i=1;i+2<n;i++) for(int k=0;k<200;k++) {
        if(!k) mark[size_t(i)]=int(fine.size());
        // centripetal: no loops and no kinks where the dots lie close together
        const Dot &a=d[i-1],&b=d[i],&c=d[i+1],&e=d[i+2];
        const double t0=0.,t1=t0+std::sqrt(std::hypot(b.x-a.x,b.y-a.y)),t2=t1+std::sqrt(std::hypot(c.x-b.x,c.y-b.y)),t3=t2+std::sqrt(std::hypot(e.x-c.x,e.y-c.y));
        const double t=t1+(t2-t1)*k/200.;
        const auto mix=[](Dot p,Dot q,double u) { return Dot{p.x+(q.x-p.x)*u,p.y+(q.y-p.y)*u}; };
        const Dot a1=mix(a,b,(t-t0)/(t1-t0)),a2=mix(b,c,(t-t1)/(t2-t1)),a3=mix(c,e,(t-t2)/(t3-t2)),b1=mix(a1,a2,(t-t0)/(t2-t0)),b2=mix(a2,a3,(t-t1)/(t3-t1));
        fine.push_back(mix(b1,b2,(t-t1)/(t2-t1)));
    }
    mark[size_t(n-2)]=int(fine.size()); fine.push_back(d[n-2]);
    std::vector<double> far(fine.size(),0.);
    const auto measure=[&] { for(size_t i=1;i<fine.size();i++) far[i]=far[i-1]+std::hypot(fine[i].x-fine[i-1].x,fine[i].y-fine[i-1].y); };
    // points at even distances along it, from..till in metres
    const auto even=[&](double at0,double at1) {
        const int many=int((at1-at0)/SeaWay::Step+.5)+1; std::vector<Dot> out; size_t at=0;
        for(int i=0;i<many;i++) {
            const double want=at0+(at1-at0)*i/(many-1);
            while(at+2<fine.size() && far[at+1]<want) ++at;
            const double u=far[at+1]>far[at]?(want-far[at])/(far[at+1]-far[at]):0.;
            out.push_back({fine[at].x+(fine[at+1].x-fine[at].x)*u,fine[at].y+(fine[at+1].y-fine[at].y)*u});
        }
        return out;
    };
    measure();
    const double share0=far[size_t(mark[size_t(from)])]/far.back(),share1=far[size_t(mark[size_t(to)])]/far.back();
    std::vector<Dot> all=even(0.,far.back());
    // A ship of 366 metres has no corners: a few rounds of ironing.
    for(int r=0;r<260;r++) { const std::vector<Dot> old=all; for(size_t i=1;i+1<all.size();i++) { all[i].x=.5*old[i].x+.25*(old[i-1].x+old[i+1].x); all[i].y=.5*old[i].y+.25*(old[i-1].y+old[i+1].y); } }
    fine=all; far.assign(fine.size(),0.); measure();
    // Where the quay is it ends exactly there.
    double begin=share0*far.back(),end=share1*far.back(); const Dot quay{LinerX,LinerY};
    const auto nearest=[&](double guess) { double best=1.e9,where=guess; for(size_t i=0;i+1<fine.size();i++) { const double ux=fine[i+1].x-fine[i].x,uy=fine[i+1].y-fine[i].y,l=ux*ux+uy*uy,u=Hold(((quay.x-fine[i].x)*ux+(quay.y-fine[i].y)*uy)/l,0.,1.),g=std::hypot(fine[i].x+ux*u-quay.x,fine[i].y+uy*u-quay.y); if(g<best) { best=g; where=far[i]+u*std::sqrt(l); } } return where; };
    if(backwards) begin=nearest(begin); else end=nearest(end);
    const std::vector<Dot> line=even(begin,end); const int many=int(line.size());
    std::vector<SeaWay::Spot> out;
    for(int i=0;i<many;i++) {
        const Dot p=i?line[size_t(i-1)]:line[0],q=i+1<many?line[size_t(i+1)]:line[size_t(i)];
        const double u=Ease(double(backwards?i:many-1-i)/14.),yaw=Turn(std::atan2(q.y-p.y,q.x-p.x)+Pi*.5+(backwards?Pi:0.));      // at the quay the bow points to -y: that is 0
        out.push_back({LinerX+(line[size_t(i)].x-LinerX)*u,line[size_t(i)].y,yaw*u,0.,0.,0.});
    }
    (backwards?out.front():out.back()).y=LinerY;
    return out;
}
void Bends(std::vector<SeaWay::Spot>& w)
{
    const int many=int(w.size());
    for(int r=0;r<30;r++) { const std::vector<SeaWay::Spot> old=w; for(size_t i=1;i+1<w.size();i++) w[i].yaw=old[i].yaw+.25*(Turn(old[i-1].yaw-old[i].yaw)+Turn(old[i+1].yaw-old[i].yaw)); }
    for(int i=0;i<many;i++) {
        const auto &p=w[size_t(std::max(0,i-3))],&q=w[size_t(std::min(many-1,i+3))];
        w[size_t(i)].bend=Turn(q.yaw-p.yaw)/(SeaWay::Step*(std::min(many-1,i+3)-std::max(0,i-3)));
    }
}

// Is there water enough for the whole ship when her middle is here?
bool Swims(double x,double y,double yaw)
{
    const double c=std::cos(yaw),s=std::sin(yaw);
    for(double along=-190.;along<=190.;along+=38.) for(double over:{-30.,0.,30.})
        if(Bottom(x+over*c-along*s,y+over*s+along*c)>-3.2) return false;
    return true;
}
}

SeaWay::Spot SeaWay::On(const std::vector<Spot>& w,double s)
{
    const double u=reis::Hold(s/Step,0.,double(w.size())-1.-1.e-9); const size_t i=size_t(u); const double f=u-double(i);
    const Spot &a=w[i],&b=w[i+1];
    const auto mix=[&](double p,double q) { return p+(q-p)*f; };
    // Through the points as a flowing line: straight pieces of ten metres would give her a small push at every point.
    const Spot &z=w[i?i-1:0],&e=w[std::min(i+2,w.size()-1)];
    const auto flow=[&](double p,double q,double r,double t) { return .5*(2.*q+(r-p)*f+(2.*p-5.*q+4.*r-t)*f*f+(3.*q-p-3.*r+t)*f*f*f); };
    const double zx=i?z.x:2.*a.x-b.x,zy=i?z.y:2.*a.y-b.y,ex=i+2<w.size()?e.x:2.*b.x-a.x,ey=i+2<w.size()?e.y:2.*b.y-a.y;
    return {flow(zx,a.x,b.x,ex),flow(zy,a.y,b.y,ey),a.yaw+flow(reis::Turn(z.yaw-a.yaw),0.,reis::Turn(b.yaw-a.yaw),i+2<w.size()?reis::Turn(e.yaw-a.yaw):2.*reis::Turn(b.yaw-a.yaw)),mix(a.left,b.left),mix(a.right,b.right),mix(a.bend,b.bend)};
}

const SeaWay& TheSeaWay()
{
    static const SeaWay course=[] {
        SeaWay c;
        c.astern=reis::Line(reis::Back,int(std::size(reis::Back)),2,6,true);
        c.ahead=reis::Line(reis::Round,int(std::size(reis::Round)),2,int(std::size(reis::Round))-3,false);
        // She goes ahead from where she lay still.
        const SeaWay::Spot turn=c.astern.back();
        for(size_t i=0;i<40 && i<c.ahead.size();i++) {
            const double k=1.-reis::Ease(double(i)/40.);
            c.ahead[i].x+=(turn.x-c.ahead.front().x)*(i?k:0.); c.ahead[i].y+=(turn.y-c.ahead.front().y)*(i?k:0.);
            c.ahead[i].yaw=reis::Turn(c.ahead[i].yaw+reis::Turn(turn.yaw-c.ahead[i].yaw)*k);
        }
        c.ahead.front()=turn;
        reis::Bends(c.astern); reis::Bends(c.ahead);
        // How far the wheel may take her aside: as far as there is water, never more than 150 metres, and nothing in the bay.
        const double all=SeaWay::Long(c.ahead);
        for(size_t i=0;i<c.ahead.size();i++) {
            SeaWay::Spot& p=c.ahead[i];
            const double at=double(i)*SeaWay::Step;
            for(int side:{-1,1}) {
                double free=0.;
                for(double d=15.;d<=195.;d+=15.) { if(!reis::Swims(p.x+side*d*std::cos(p.yaw),p.y+side*d*std::sin(p.yaw),p.yaw)) break; free=d; }
                (side<0?p.left:p.right)=std::min(150.,std::max(0.,free-15.))*reis::Ease((at-250.)/400.)*reis::Ease((all-900.-at)/500.);
            }
        }
        // The room narrows before the narrow place, not in it.
        for(int way:{1,-1}) for(size_t k=1;k<c.ahead.size();k++) {
            const size_t i=way>0?k:c.ahead.size()-1-k,j=way>0?i-1:i+1;
            c.ahead[i].left=std::min(c.ahead[i].left,c.ahead[j].left+1.2); c.ahead[i].right=std::min(c.ahead[i].right,c.ahead[j].right+1.2);
        }
        return c;
    }();
    return course;
}

Voyage::Voyage() { x=LinerX; y=LinerY; }

bool Voyage::Cast()
{
    if(stage!=Moored) return false;
    stage=Casting; clock=0.; s=speed=surge=side=drift=veer=helm=0.; wish=.55; late=lateSide=0.; ++horns;
    return true;
}

double Voyage::Left() const
{
    if(stage==Moored || stage==Berthing) return 0.;
    const SeaWay& c=TheSeaWay();
    return stage==Ahead?std::max(0.,SeaWay::Long(c.ahead)-s):SeaWay::Long(c.ahead)+std::max(0.,SeaWay::Long(c.astern)-(stage==Astern?s:0.));
}

double Voyage::Gone() const
{
    if(stage==Moored) return 0.;
    if(stage==Berthing) return 1.;
    const SeaWay& c=TheSeaWay();
    return 1.-Left()/(SeaWay::Long(c.ahead)+SeaWay::Long(c.astern));
}

void Voyage::Place()
{
    if(!Away()) { x=LinerX; y=LinerY; yaw=0.; heel=nod=heave=turning=0.; return; }
    const SeaWay& c=TheSeaWay();
    const SeaWay::Spot p=SeaWay::On(stage==Astern?c.astern:c.ahead,s);
    // She points a little to where she drifts, as a ship does that is being steered.
    const double crab=stage==Ahead?std::atan(drift/std::hypot(speed,13.)):0.;
    yaw=reis::Turn(p.yaw+crab); x=p.x+side*std::cos(p.yaw); y=p.y+side*std::sin(p.yaw);
}

void Voyage::Step(double dt,double wheel,double telegraph,double strong)
{
    if(dt<=0.) return;
    using reis::Hold; using reis::Ease;
    clock+=dt;
    const double before=yaw;
    if(stage==Moored) { gang=1.; Place(); return; }
    if(stage==Casting) {
        gang=1.-Ease((clock-2.5)/5.); Place();
        if(clock>=Casts) { stage=Astern; clock=0.; s=0.; speed=0.; ++horns; }
        return;
    }
    if(stage==Berthing) {
        gang=Ease((clock-1.)/4.5); Place();
        if(clock>=Berths) { stage=Moored; clock=0.; ++trips; gang=1.; }
        return;
    }
    gang=0.; sea+=dt;
    const SeaWay& c=TheSeaWay();
    const auto& way=stage==Astern?c.astern:c.ahead;
    const double all=SeaWay::Long(way),rest=std::max(0.,all-s);
    // The telegraph: half ahead gives a calm trip; as far as it goes she flies over the water as no cruise ship can.
    if(stage==Ahead) wish=Hold(wish+telegraph*dt*.45,.12,1.);
    double want=stage==Astern?7.5:5.+15.*Hold(wish/.6,0.,1.)+24.*Ease((wish-.6)/.4);
    const SeaWay::Spot here=SeaWay::On(way,s),soon=SeaWay::On(way,s+speed*7.);
    want=std::min(want,Hold(.036/std::max(1.e-4,std::max(std::abs(here.bend),std::abs(soon.bend))),6.,60.));     // slower in a sharp bend
    if(stage==Ahead && rest<1060.) want=std::min(want,4.5+42.*Ease((rest-160.)/900.));                             // into the bay with care
    const double brake=.42;
    want=std::min(want,std::sqrt(2.*brake*rest)+.004);
    const double pull=stage==Astern?.55:.9,ease=Hold((want-speed)*1.2,-std::max(1.6,(speed-want)*.5),pull);
    if(rest>60. || s<60.) { surge+=(ease-surge)*(1.-std::exp(-dt*2.2)); speed=std::max(0.,speed+surge*dt); }
    else { surge=Hold(want-speed,-brake*1.5*dt,pull*dt)/dt; speed+=surge*dt; }            // to the inch, at the end
    double go=speed*dt;
    if(late!=0.) { const double k=std::max(-.5*go,late*(1.-std::exp(-dt*.7))); go+=k; late-=k; }
    s+=go;
    // The wheel: the rudder takes a moment, and she drifts aside, less and less towards the edge of the deep water.
    helm+=(Hold(wheel,-1.,1.)-helm)*(1.-std::exp(-dt*1.6));
    if(stage==Ahead) {
        const double most=std::min(5.5,.24*speed);
        const double room=helm>=0.?here.right-side:here.left+side;
        const double push=helm*most*Ease(room/45.);
        // Left alone she comes back to her line, slowly.
        const double home=std::abs(wheel)<.05?-Hold(side*.03,-1.6,1.6):0.;
        // Where it gets narrow she is taken in towards it.
        const double in=side>here.right?-(side-here.right)*.25:side<-here.left?-(side+here.left)*.25:0.;
        const double big=std::max(6.,speed),most2=std::max(most,5.);
        // So long a ship answers late: no more than two and a half degrees a second, and that builds up slowly.
        const double pull2=Hold((Hold(push+home+in,-most2,most2)-drift)*.5,-.03*big,.03*big);
        veer+=(pull2-veer)*(1.-std::exp(-dt*1.3)); drift+=veer*dt;
        side+=drift*dt;
        if(lateSide!=0.) { const double k=lateSide*(1.-std::exp(-dt*.8)); side+=k; lateSide-=k; }
        const double calm=Ease(rest/120.); side*=std::min(1.,calm+(1.-calm)*std::exp(-dt)); 
    }
    Place();
    turning=reis::Turn(yaw-before)/dt;
    // The swell: slow and small, more at sea than in the bay and more in a storm; she leans outwards in a bend.
    const double open=stage==Astern?.15*Ease(s/300.):Ease(rest/700.)*Ease((s+200.)/500.),rough=open*(.55+1.1*strong);
    const auto toward=[&](double& v,double to,double rate) { v+=(to-v)*(1.-std::exp(-dt*rate)); };
    toward(heel,rough*.0042*std::sin(sea*.52)+rough*.0022*std::sin(sea*.31+1.)-Hold(turning*speed*.028,-.012,.012),.9);
    toward(nod,rough*.0016*std::sin(sea*.43+.7),.9);
    toward(heave,rough*.16*std::sin(sea*.47+2.1),.9);
    if(stage==Astern && ((rest<.002) || s>=all)) { stage=Ahead; clock=0.; s=0.; speed=surge=0.; side=drift=veer=0.; ++horns; Place(); }
    else if(stage==Ahead && ((rest<.002) || s>=all)) { stage=Berthing; clock=0.; s=0.; speed=surge=side=drift=veer=helm=0.; ++horns; Place(); }
}

void Voyage::OutFlat(double& px,double& py) const
{
    const double a=px-LinerX,b=py-LinerY,c=std::cos(yaw),s_=std::sin(yaw);
    px=x+a*c-b*s_; py=y+a*s_+b*c;
}

void Voyage::Out(double& px,double& py,double& pz) const
{
    if(!Away()) return;
    // Roll about her length and pitch about her middle, small enough to add up; about a point near the waterline.
    const double a=px-LinerX,b=py-LinerY,h=pz-2.;
    const double a1=a*std::cos(heel)+h*std::sin(heel),h1=h*std::cos(heel)-a*std::sin(heel);
    const double b1=b*std::cos(nod)+h1*std::sin(nod),h2=h1*std::cos(nod)-b*std::sin(nod);
    const double c=std::cos(yaw),s_=std::sin(yaw);
    px=x+a1*c-b1*s_; py=y+a1*s_+b1*c; pz=h2+2.+heave;
}

void Voyage::In(double& px,double& py,double& pz) const
{
    if(!Away()) return;
    const double c=std::cos(yaw),s_=std::sin(yaw),u=px-x,v=py-y;
    const double a1=u*c+v*s_,b1=-u*s_+v*c,h2=pz-2.-heave;
    const double b=b1*std::cos(nod)-h2*std::sin(nod),h1=b1*std::sin(nod)+h2*std::cos(nod);
    const double a=a1*std::cos(heel)-h1*std::sin(heel),h=a1*std::sin(heel)+h1*std::cos(heel);
    px=LinerX+a; py=LinerY+b; pz=h+2.;
}

bool Voyage::Within(double px,double py,double pz) { return std::abs(px-LinerX)<Half && std::abs(py-LinerY)<Length*.5+3. && pz>-9. && pz<95.; }

bool Voyage::Round(double px,double py,double more)
{
    const double b=std::abs(py-LinerY)/(Length*.5);
    const double half=b<.62?24.:24.*std::sqrt(std::max(0.,1.-reis::Hold((b-.62)/.38,0.,1.)));
    return b<1.+more/(Length*.5) && std::abs(px-LinerX)<half+more;
}

bool Voyage::Hits(double px,double py,double more) const
{
    double z=0.; if(Away()) In(px,py,z);
    return Round(px,py,more);
}

void Voyage::Hear(const Word& w,double age)
{
    if(w.stage<Moored || w.stage>Berthing || !(std::abs(w.s)<1.e5) || !(std::abs(w.side)<400.) || !(std::abs(w.speed)<80.) || !(age>=0.)) return;
    age=std::min(age,2.);
    if(w.stage!=stage) {
        // Another part of the trip. Just before a change by myself I need not jump: the other is only a moment ahead.
        const bool soon=w.stage==stage+1 && ((stage==Casting && clock>Casts-1.5) || (stage==Berthing-1 && Left()<30.) || (stage==Astern && SeaWay::Long(TheSeaWay().astern)-s<20.));
        if(soon) return;
        if(w.stage<stage && !(stage==Berthing && w.stage<=Astern) && w.stage!=Moored && stage-w.stage==1 && clock<1.5) return;
        stage=w.stage; clock=w.clock+age; s=w.s+w.speed*age; speed=w.speed; side=w.side; helm=w.helm; wish=w.wish; drift=0.; late=lateSide=0.; gang=stage==Moored?1.:Away()?0.:gang;
        Place(); return;
    }
    if(!Away()) { if(std::abs(w.clock+age-clock)>.6) clock=w.clock+age; return; }
    const double gap=w.s+w.speed*age-s;
    if(std::abs(gap)>60.) { s+=gap; side=w.side; speed=w.speed; late=lateSide=0.; Place(); }
    else { late=gap; lateSide=w.side-side; }
    helm=w.helm; wish=w.wish;
}

// ---- What the voyage means for him

// The parts of the ship, or those of the quay beside her, go far down out of everybody's way; 0 brings everything back.
constexpr double DeepDown=3000.;
void Game::Deepen(int which)
{
    if(berth.deep==which) return;
    constexpr double Far=DeepDown;
    const auto shift=[&](int side,double by) {
        // Her own parts begin inside her hull; the wings of the bridge and the bar over the water stick out, high up.
        const auto hers=[&](double from,double low) { return (from<LinerX+23.9 || low>19.)==(side==1); };
        // Heights as they are when nothing is out of the way: only what lies down there is lifted. (Every piece was, and the gangway hung three kilometres up after a voyage.)
        const auto own=[](double z) { return z<-DeepDown*.5?z+DeepDown:z; };
        for(int i=berth.wall[0];i<berth.wall[1];i++) { Block& b=walls[size_t(i)]; if(hers(b.x-b.halfX,own(b.low))) { b.low+=by; b.top+=by; } }
        for(int i=berth.stair[0];i<berth.stair[1];i++) { Stair& s=stairs[size_t(i)]; if(hers(std::min(s.x0,s.x1),own(std::min(s.z0,s.z1)))) { s.z0+=by; s.z1+=by; } }
        for(int i=berth.basin[0];i<berth.basin[1];i++) { Basin& b=basins[size_t(i)]; if(hers(b.x-b.halfX,own(b.level))) b.level+=by; }
        for(int i=berth.chute[0];i<berth.chute[1];i++) {
            // The dragon's tongue and the lift to the roof of the terminal stand on the quay (Tools/ship/layout.py, dak()).
            Chute& c=chutes[size_t(i)]; double from=1e9,low=1e9; for(const Waypoint& w:c.line) { from=std::min(from,w.x); low=std::min(low,w.z); }
            if(hers(from,own(low))) for(Waypoint& w:c.line) w.z+=by;
        }
        for(int i=berth.spot[0];i<berth.spot[1];i++) { Spot3& s=spots[size_t(i)]; if(hers(s.x,own(s.z))) s.z+=by; }
    };
    if(berth.deep) shift(berth.deep,Far);
    if(which) shift(which,-Far);
    berth.deep=which;
    // Balls and toys on her decks lie where they belong as long as nobody is there to play with them.
    if(which==1) for(Prop& p:props) if((p.awake || p.moved) && p.hz>4. && p.hz<100. && Voyage::Within(p.hx,p.hy,p.hz) && p.hx<LinerX+24.) PutBack(p);
}

Pose Game::Out(const Pose& p) const
{
    if(!voyage.Away()) return p;
    Pose q=p; voyage.Out(q.x,q.y,q.z); q.yaw=Wrap(q.yaw+voyage.yaw);
    return q;
}

// From the ship into the world or the other way round, without him noticing: his way and his speed go on.
void Game::Cross(bool on)
{
    if(on==aboard || !voyage.Away()) return;
    Pose& p=fleet[active];
    const double c=std::cos(voyage.yaw),s=std::sin(voyage.yaw);
    // her own way over the water
    const double go=voyage.stage==Voyage::Astern?-voyage.speed:voyage.speed,sx=go*s,sy=-go*c;
    double vx=p.speed*std::cos(p.yaw),vy=p.speed*std::sin(p.yaw);
    if(on) { vx-=sx; vy-=sy; voyage.In(p.x,p.y,p.z); p.yaw=Wrap(p.yaw-voyage.yaw); const double ax=vx*c+vy*s,ay=-vx*s+vy*c; vx=ax; vy=ay; }
    else { voyage.Out(p.x,p.y,p.z); p.yaw=Wrap(p.yaw+voyage.yaw); const double ax=vx*c-vy*s,ay=vx*s+vy*c; vx=ax+sx; vy=ay+sy; }
    p.speed=reis::Hold(vx*std::cos(p.yaw)+vy*std::sin(p.yaw),-12.,active==Foot?(airborne?30.:8.):90.);
    aboard=on; sinceAboard=sinceAshore=0.; crossed=on?1:-1; crossedYaw=on?-voyage.yaw:voyage.yaw;
    Deepen(on?2:1);
    motion.path=p.yaw; hailing=0.; helming=false;
}

void Game::JoinAboard(const Pose& at)
{
    if(!voyage.Away()) { Teleport(at.x,at.y,at.yaw); return; }
    Teleport(voyage.x,voyage.y,at.yaw);                    // leaves whatever he was in
    if(active!=Foot) { fleet[active]=base[active]; SetActive(Foot); }
    aboard=true; crossed=0; sinceAboard=sinceAshore=0.; Deepen(2);
    Pose to=at; to.speed=to.vz=to.pitch=to.bank=0.;
    fleet[Foot]=Place(Kind::Walk,to); airborne=swim=chute=skydive=false; helming=false;
    motion.path=fleet[Foot].yaw; hailing=0.;
}

bool Game::Hail() const
{
    if(!voyage.Away() || aboard || active!=Foot || !swim || hoist>0. || space.Busy()) return false;
    const Pose& p=fleet[Foot];
    return voyage.Hits(p.x,p.y,110.);
}

void Game::Sail(Control& c,double dt)
{
    crossed=0;
    Pose& me=fleet[active];
    double wheel=0.,gas=0.;
    if(helming) {
        // At the wheel. Left and right are the rudder, forward and back the telegraph; every other key means enough.
        const double x=LinerX,y=LinerY-134.55,z=37.5;
        helmAt+=dt;
        if(active!=Foot || swim || riding>=0 || std::hypot(me.x-x,me.y-y)>3. || std::abs(me.z-z)>1.5) helming=false;
        else if((c.use || c.jump) && helmAt>.5) { helming=false; c.use=c.jump=false; me.speed=me.vz=0.; }
        else {
            wheel=std::clamp(c.steer,-1.,1.); gas=std::clamp(c.go-c.brake,-1.,1.);
            const double k=1.-std::exp(-dt*9.);
            me.x+=(x-me.x)*k; me.y+=(y-me.y)*k; me.z=z; me.yaw=Wrap(me.yaw+Wrap(-inner::Tau*.25-me.yaw)*k);
            me.speed=me.vz=me.pitch=me.bank=0.; airborne=false; airTime=0.;
            motion.gait=0.; motion.lean*=std::exp(-dt*8.); motion.squat*=std::exp(-dt*8.);
            if(c.horn) { ++voyage.horns; }
            c.go=c.brake=c.steer=c.up=0.; c.use=c.jump=c.boost=c.build=c.horn=false;
        }
    }
    const bool away=voyage.Away();
    voyage.Step(dt,wheel,gas,weather.wind);
    const auto deck=[&](const Pose& p,double more) { return Voyage::Within(p.x,p.y,p.z) && Voyage::Round(p.x,p.y,more); };
    if(!away) {
        if(voyage.stage==Voyage::Casting && active==Foot && voyage.gang<.9 && me.z>7.5 && me.z<13.5 && me.x>LinerX+23.6 && me.x<LinerX+40. && std::abs(me.y-LinerY+18.)<8.) {
            // Whoever dawdles on the gangway is shown on board, or back to the quay.
            const bool in=me.x<LinerX+29.5 || voyage.gang>.55;
            const double to=in?LinerX+22.2:me.x;
            me.x+=reis::Hold(to-me.x,-4.5*dt,4.5*dt); if(in) me.y+=reis::Hold(LinerY-19.-me.y,-3.*dt,3.*dt);
        }
        if(voyage.Away()) {
            // Off she goes. Whoever is on board stays on board.
            aboard=me.x<LinerX+24.5 && Voyage::Within(me.x,me.y,me.z) && !(active==Foot && swim && me.z<1.5) && KindOf(active)!=Kind::Boat;
            Deepen(aboard?2:1);
        }
        return;
    }
    if(!voyage.Away()) {
        // Moored again: her places are those of the world once more.
        if(!aboard && deck(me,1.) && me.z<36.) { me.x=LinerX+27.3; me.z=std::min(me.z,.4); }
        aboard=false; Deepen(0); hailing=0.;
        return;
    }
    const Kind kind=KindOf(active);
    if(aboard) {
        const double over=std::abs(me.x-LinerX); sinceAboard+=dt;
        // Called away, on a trip, in the rocket: then he is simply somewhere else.
        if(over>70. || std::abs(me.y-LinerY)>260. || me.z>240. || space.Busy() || rail.aboard>=0) { aboard=false; Deepen(1); return; }
        if(hoist>0. || riding>=0) return;
        if(active==Foot) {
            // The doors to the quay are shut now.
            if(me.z<13.4 && me.x>LinerX+23.4 && me.x<LinerX+26. && me.z>1.5 && !airborne) me.x=LinerX+23.4;
            // Overboard! With a splash into the real sea, and she sails on.
            if(me.z<1.6 && !Voyage::Round(me.x,me.y,0.)) Cross(false);
            else if(me.z<4.4 && over>27.5) Cross(false);
            else if(airborne && over>33.) Cross(false);          // blown past her, under his parachute
        } else if(kind==Kind::Heli) {
            // Over the bow she takes a helicopter along, as if the deck draws it: he need not chase a moving ship.
            if(sinceAboard<1.4) me.speed*=std::exp(-dt*3.2);
            if(me.z>66. || over>44. || me.y>LinerY-126. || me.y<LinerY-222.) Cross(false);
        } else if(kind==Kind::Plane) { if(me.z>34. || !deck(me,3.)) Cross(false); }
        else if(!deck(me,4.)) Cross(false);
        return;
    }
    // In the world, and she sails there too.
    sinceAshore+=dt;
    Pose at=me; voyage.In(at.x,at.y,at.z);
    const bool above=std::abs(at.x-LinerX)<23.5 && std::abs(at.y-LinerY)<181. && Voyage::Round(at.x,at.y,-.5);
    if(above && at.z>2.6 && at.z<72. && !space.Busy() && rail.aboard<0) {
        if(active==Foot && !swim && hoist<=0.) { Cross(true); return; }                 // with a parachute on the pool deck
    }
    // A helicopter above her bow, for the round deck.
    if(kind==Kind::Heli && !space.Busy() && at.z>20. && at.z<56. && std::abs(at.x-LinerX)<34. && at.y<LinerY-139. && at.y>LinerY-208. && sinceAshore>1.5) { Cross(true); return; }
    // Whoever flies against her (her own parts lie out of the way, straight below where they are): the same bang and the same parachute as with any wall.
    if((kind==Kind::Heli || kind==Kind::Plane) && airborne && !space.Busy() && at.z>18. && at.z<90. && std::abs(at.x-LinerX)<40. && std::abs(at.y-LinerY)<190. && Obstructed(at.x,at.y,at.z-DeepDown,2.2,2.)) { crash.Boom(*this); return; }
    // Nobody gets under her: she pushes aside what floats in her way, with her bow wave.
    if((active==Foot?swim || at.z<3.:kind==Kind::Boat || at.z<40.) && !(kind==Kind::Heli && at.z>31.)) {
        const double wide=active==Foot?1.2:1.+Ride().width*.5+.25*Ride().length;
        if(Voyage::Round(at.x,at.y,wide)) {
            const double side=at.x<LinerX?-1.:1.,to=LinerX+side*(24.+wide+.05);
            double x=at.x+reis::Hold(to-at.x,-14.*dt,14.*dt),y=at.y,z=at.z;
            voyage.Out(x,y,z); me.x=x; me.y=y;
            if(active!=Foot) me.speed*=std::exp(-dt*.8);
        }
    }
    hailing=Hail()?hailing+dt:0.;
    if(hailing>.6 && c.use) {
        // A ring on a line comes down, and up he goes to the pool deck.
        c.use=false; hailing=0.;
        swim=false; Cross(true);
        const double side=fleet[Foot].x<LinerX?-1.:1.;
        hoistFrom=fleet[Foot]; hoistFrom.speed=hoistFrom.vz=0.; hoistTo=hoistFrom;
        double best=1.e9;
        for(double y=-86.;y<=96.;y+=2.) for(double x:{20.5,18.5}) {
            const double px=LinerX+side*x,py=LinerY+y;
            if(Pool(px,py,42.) || Obstructed(px,py,43.05,.9) || std::abs(Floor(px,py,43.4)-43.)>.12) continue;
            if(const double far=std::abs(py-hoistFrom.y);far<best) { best=far; hoistTo.x=px; hoistTo.y=py; }
        }
        hoistTo.z=43.; hoistTo.yaw=side<0.?0.:inner::Tau*.5; hoistTo.pitch=hoistTo.bank=0.;
        hoist=hoistTime=reis::Hold(std::hypot(std::hypot(hoistTo.x-hoistFrom.x,hoistTo.y-hoistFrom.y),hoistTo.z-hoistFrom.z)/15.,3.8,8.5); hoistArc=1.6; swim=false; airborne=false; notice=0.;
    }
}
}
