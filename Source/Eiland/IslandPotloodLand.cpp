// The magic pencil and the land: the hills he draws, and the road that unrolls in front of his wheels. See IslandPotlood.h.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"

namespace island
{
namespace pen
{
namespace
{
double Held(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Turned(double a) { while(a>3.141592653589793) a-=6.283185307179586; while(a<-3.141592653589793) a+=6.283185307179586; return a; }
constexpr double Never=1.e9;
constexpr double Flank=.52;                                  // no steeper than this beside a road or a house

// How high this place may be lifted.
double Room(const Game& g,const Pencil& all,double x,double y,double land)
{
    double free=Never;
    const auto from=[&](double d,double start) { free=std::min(free,std::max(0.,d-start)*Flank); };
    from(all.Table().world.Off(x,y),3.5);
    double along=0.,side=0.,rails=0.;
    if(RailNear(x,y,30.,along,side,rails) && rails>land-4.5) from(std::abs(side),4.5);
    g.crash.Walls(g.walls).Near(x,y,14.,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        for(const auto& r:all.Table().risen) if(r.wall==i) return;      // it went up with an older hill
        // A rock, a bench or a fence lies in the hill as if it had always been there. A house, a floor or a tower does not.
        if((b.halfX<.8 && b.halfY<.8) || b.top<land-.5 || b.low>land+HillTop || (b.top<land+3.2 && !b.deck)) return;
        from(b.Away(x,y),1.2);
    });
    if(g.toybox.Covers(x,y)) free=0.;
    for(const auto& s:g.yards.sites) if(s.pit.In(x,y)) free=0.;
    // What else he drew stays as it is: the hill lies round it, or below it.
    all.Around(x,y,20.,[&](const Line& l,size_t i) {
        if(l.sort==Sort::Hill || l.open) return;
        const Spec& s=Of(l.sort); const Node& q=l.nodes[i]; const double under=q.z-s.heart-s.below-land;
        free=std::min(free,std::max(0.,under-.2)+std::max(0.,std::hypot(q.x-x,q.y-y)-s.half-1.)*Flank);
    });
    return free;
}
double Mixed(const std::vector<float>& of,double u,double v)
{
    // Exactly the two triangles that are drawn.
    const int a=std::min(int(u),MoundNet-2),b=std::min(int(v),MoundNet-2); u-=a; v-=b;
    const float* q=&of[size_t(b*MoundNet+a)]; const double q00=double(q[0]),q10=double(q[1]),q01=double(q[MoundNet]),q11=double(q[MoundNet+1]);
    return u>v?q00+(q10-q00)*u+(q11-q10)*v:q00+(q11-q01)*u+(q01-q00)*v;
}
}

double Pencil::Raise(double x,double y,bool soon) const
{
    if(desk->mounds.empty()) return 0.;
    const int i=SquareOf(x),j=SquareOf(y);
    const auto it=desk->mounds.find(MoundName(i,j));
    if(it==desk->mounds.end() || it->second.up.empty()) return 0.;
    return Mixed(soon?it->second.want:it->second.up,(x-i*MoundWide)/MoundStep,(y-j*MoundWide)/MoundStep);
}

namespace
{
// Trees, posts and rocks go up with the ground they stand on. When this square lies still their walls follow.
void Settle(Game& g,const Pencil& all,Desk& desk,const Mound& m)
{
    const double x0=m.i*MoundWide,y0=m.j*MoundWide;
    for(size_t k=desk.risen.size();k-->0;) {
        Block& b=g.walls[size_t(desk.risen[k].wall)];
        if(b.x<x0 || b.y<y0 || b.x>=x0+MoundWide || b.y>=y0+MoundWide) continue;
        b.top-=desk.risen[k].by; b.low-=desk.risen[k].by; desk.risen[k]=desk.risen.back(); desk.risen.pop_back();
    }
    g.crash.Walls(g.walls).Near(x0+MoundWide*.5,y0+MoundWide*.5,MoundWide*.71,[&](int i) {
        Block& b=g.walls[size_t(i)];
        if(b.x<x0 || b.y<y0 || b.x>=x0+MoundWide || b.y>=y0+MoundWide || b.halfX>2.4 || b.halfY>2.4) return;
        for(const auto& r:desk.risen) if(r.wall==i) return;
        const double by=all.Raise(b.x,b.y,true),land=Surface(b.x,b.y);
        if(by<.05 || b.low>land+1.2 || (b.top>-1.e5 && b.top<land-.2)) return;
        b.top+=by; b.low+=by; desk.risen.push_back({i,by,b.low});
    });
}
}

// Every hill is a row of round heaps, a metre and a half apart. Where two of his hills lie over each other they pile up.
void Heap(Game& g,const Pencil& all,Desk& desk,double dt,int most)
{
    const auto& lines=all.lines;
    bool any=!desk.mounds.empty() || !desk.heaped.empty(); for(const Line& l:lines) any=any || l.sort==Sort::Hill;
    if(!any) return;
    const auto spoil=[&](const std::vector<int64_t>& at) { for(int64_t k:at) if(const auto it=desk.mounds.find(k);it!=desk.mounds.end()) it->second.stale=true; };
    // What changed: a hill that grew, went, or became something else.
    for(size_t k=desk.heaped.size();k-->0;) {
        const int i=all.Index(desk.heaped[k].id);
        if(i<0 || lines[size_t(i)].sort!=Sort::Hill) { spoil(desk.heaped[k].at); desk.heaped.erase(desk.heaped.begin()+int(k)); }
    }
    uint64_t others=1469598103934665603ull;
    for(const Line& l:lines) {
        if(l.sort!=Sort::Hill) { if(!l.open) others=(others^uint64_t(l.id*4099+l.stamp))*1099511628211ull; continue; }
        size_t h=0; while(h<desk.heaped.size() && desk.heaped[h].id!=l.id) h++;
        if(h==desk.heaped.size()) desk.heaped.push_back({l.id,-1,0,{}});
        Heaped& own=desk.heaped[h];
        if(own.stamp==l.stamp || l.nodes.size()<3) continue;
        // Under his hand only the last piece changes.
        const bool grows=l.open && own.stamp>=0; const size_t since=grows?(own.firm>4?own.firm-4:0):0;
        if(!grows) spoil(own.at);
        own.stamp=l.stamp; own.firm=l.firm; if(!grows) own.at.clear();
        for(size_t k=since;k<l.nodes.size();k+=3) {
            const Node& q=l.nodes[k]; const double land=Surface(q.x,q.y),wide=HillWide(Held(q.z-land,0.,HillTop));
            for(int j=SquareOf(q.y-wide);j<=SquareOf(q.y+wide);j++) for(int i=SquareOf(q.x-wide);i<=SquareOf(q.x+wide);i++) {
                const int64_t name=MoundName(i,j); Mound& m=desk.mounds[name]; m.i=i; m.j=j; m.stale=true;
                if(std::find(own.at.begin(),own.at.end(),name)==own.at.end()) own.at.push_back(name);
            }
        }
    }
    if(others!=desk.laidOut) { desk.laidOut=others; for(auto& each:desk.mounds) each.second.fresh=each.second.stale=true; }
    const size_t net=size_t(MoundNet*MoundNet);
    // After a restart the island is new: its trees still stand on the old ground.
    bool renewed=false; for(const auto& r:desk.risen) renewed=renewed || r.wall>=int(g.walls.size()) || std::abs(g.walls[size_t(r.wall)].low-r.low)>1.e-6;
    if(renewed) { desk.risen.clear(); for(const auto& each:desk.mounds) if(!each.second.moves && !each.second.up.empty()) Settle(g,all,desk,each.second); }
    const double ease=1.-std::exp(-4.2*dt),step=11.*dt;
    for(auto it=desk.mounds.begin();it!=desk.mounds.end();) {
        Mound& m=it->second;
        const auto place=[&](int k,double& x,double& y) { x=m.i*MoundWide+(k%MoundNet)*MoundStep; y=m.j*MoundWide+(k/MoundNet)*MoundStep; };
        if(m.stale && most>0) {
            most-=m.fresh?4:1; double x=0.,y=0.;                                     // looking at every house, road and rail round it takes four times as long as heaping it up
            if(m.land.empty()) { m.land.resize(net); m.up.assign(net,0.f); m.want.assign(net,0.f); for(int k=0;k<int(net);k++) { place(k,x,y); m.land[size_t(k)]=float(Surface(x,y)); } }
            if(m.fresh) { m.room.resize(net); for(int k=0;k<int(net);k++) { place(k,x,y); m.room[size_t(k)]=float(Room(g,all,x,y,double(m.land[size_t(k)]))); } m.fresh=false; }
            std::vector<double> sum(net,0.),one(net,0.);
            const double cx=(m.i+.5)*MoundWide,cy=(m.j+.5)*MoundWide;
            for(const Line& l:lines) if(l.sort==Sort::Hill && l.nodes.size()>2) {
                bool here=false;
                const size_t n=l.nodes.size();
                for(size_t k=0;k<n;k+=k+4>n && k+1<n?1:3) {
                    const Node& q=l.nodes[k]; const double land=Surface(q.x,q.y),deep=std::max(0.,-land),high=Held(q.z-land,0.,HillTop+std::min(deep,34.)),wide=HillWide(std::min(high,HillTop));
                    if(std::abs(q.x-cx)>wide+MoundWide*.5 || std::abs(q.y-cy)>wide+MoundWide*.5) continue;
                    here=true;
                    const int a0=std::max(0,int(std::ceil((q.x-wide-m.i*MoundWide)/MoundStep))),a1=std::min(MoundNet-1,int((q.x+wide-m.i*MoundWide)/MoundStep));
                    const int b0=std::max(0,int(std::ceil((q.y-wide-m.j*MoundWide)/MoundStep))),b1=std::min(MoundNet-1,int((q.y+wide-m.j*MoundWide)/MoundStep));
                    for(int b=b0;b<=b1;b++) for(int a=a0;a<=a1;a++) {
                        const double dx=m.i*MoundWide+a*MoundStep-q.x,dy=m.j*MoundWide+b*MoundStep-q.y,t=1.-(dx*dx+dy*dy)/(wide*wide);
                        if(t<=0.) continue;
                        double& o=one[size_t(b*MoundNet+a)]; o=std::max(o,high*t*t);
                    }
                }
                if(here) for(size_t k=0;k<net;k++) { sum[k]+=one[k]*one[k]; one[k]=0.; }
            }
            for(size_t k=0;k<net;k++) {
                // Softly under what it may be: like a hill that was always there.
                const double high=std::min(std::sqrt(sum[k]),HillTop*2.4),free=double(m.room[k]);
                m.want[k]=float(high<=.01 || free<=.01?0.:high/std::cbrt(1.+(high/free)*(high/free)*(high/free)));
            }
            m.stale=false; m.moves=true;
        }
        if(m.moves && !m.up.empty()) {
            bool still=true,flat=true;
            for(size_t k=0;k<net;k++) {
                const double miss=double(m.want[k]-m.up[k]);
                if(std::abs(miss)<.004) m.up[k]=m.want[k]; else { m.up[k]+=float(Held(miss*ease,-step,step)); still=false; }
                flat=flat && m.up[k]==0.f;
            }
            ++m.stamp; m.moves=!still;
            if(still) Settle(g,all,desk,m);
            if(still && flat && !m.stale) {
                bool used=false; for(const Heaped& h:desk.heaped) used=used || std::find(h.at.begin(),h.at.end(),it->first)!=h.at.end();
                if(!used) { it=desk.mounds.erase(it); continue; }
            }
        }
        ++it;
    }
}

// ---- The road in front of his wheels.
bool Pencil::Paves(const Game& g) const
{
    return (open || carpet.on) && !Busy() && (sort==Sort::Road || sort==Sort::Rainbow) && g.active!=Foot && g.Driving() && !g.Hauled() && !g.space.Busy();
}

// 120 times a second: where it lies now.
void Pencil::Unroll(Game& g,double dt)
{
    Carpet& r=carpet;
    const Pose& me=g.Player();
    // The floor without it.
    const auto bare=[&](double x,double y,double z) { const bool was=r.on; r.on=false; const double f=g.Floor(x,y,z); r.on=was; return f; };
    if(!r.on) {
        r.off+=dt;
        if(!open || !Paves(g) || me.speed<1.5 || int(lines.size())>=Most || Metres()>MostNodes-200) return;
        // Up, because he asks for it; or because the ground stops there. Then it goes on over the abyss.
        bool gap=false;
        if(r.lift<=.3) {
            const double ahead=3.+.12*me.speed,x=me.x+ahead*std::cos(me.yaw),y=me.y+ahead*std::sin(me.yaw),f=std::max(bare(x,y,me.z+.5),-.4);
            gap=r.lift>-.3 && me.z-f>1.3+.35*ahead && me.z>1.2;
            if(!gap) return;
        }
        const double lift=r.lift; r=Carpet{}; r.on=true; r.lift=lift;
        r.x=me.x; r.y=me.y; r.yaw=me.yaw; r.z=g.airborne?me.z-.08:bare(me.x,me.y,me.z+.3);
        r.grade=Held(g.airborne?0.:std::tan(Held(me.pitch,-.5,.5)),-.4,.4);
        Tell(Did::Begin,me.x,me.y,r.z);
        return;
    }
    r.age+=dt;
    if(r.waits) {
        bool busy=false; for(const Job& j:desk->jobs) busy=busy || j.id==desk->last;
        if(!busy && !draws) { r.on=false; r.off=0.; }
        return;
    }
    const double dx=me.x-r.x,dy=me.y-r.y,far=std::hypot(dx,dy);
    // Out of his car up there, or the wheel to another sort: it keeps holding him until the road itself is there.
    if(far<9. && std::abs(me.z-r.z)<6. && !Paves(g) && draws) { Lift(g); return; }
    if(far>9. || !Paves(g) || std::abs(me.z-r.z)>6.) { r.on=false; r.off=0.; if(draws) Lift(g); return; }
    // Backwards he drives over what lies there already; and it goes on a little before his front wheels, for when he comes back.
    if(me.speed<-.8 && draws) { Lift(g); return; }
    if(far>1.e-4 && me.speed>.3) {
        const double way=std::atan2(dy,dx),turn=Turned(way-r.yaw);
        if(std::abs(turn)<1.2) { r.bend+=(Held(turn/far,-.12,.12)-r.bend)*(1.-std::exp(-far*.35)); r.yaw=Turned(r.yaw+turn*(1.-std::exp(-far*1.5))); }
        else r.yaw=me.yaw;
    }
    const double along=dx*std::cos(r.yaw)+dy*std::sin(r.yaw);
    const Spec& s=Of(sort); const double steep=s.up*.86;
    double aim=r.home?-steep*.72:r.lift>.3?steep:r.lift<-.3?-steep*.8:0.;
    aim=std::max(aim,std::min(steep,r.must));
    if(r.z>330.) aim=std::min(aim,0.);
    // Near the ground it flattens out, and lies down on it.
    const double under=bare(me.x,me.y,std::max(me.z,r.z)+.3),wet=Surface(me.x,me.y),floor=std::max(under,wet<-.3?1.1:-Never),room=r.z-floor;
    const double pace=std::max(6.,std::abs(me.speed)),fast=pace*pace;
    if(aim<0.) aim=std::max(aim,-std::sqrt(std::max(0.,room))*std::min(.17,6.8/pace)-.015);
    // The faster he goes, the wider the bend: over a crest his wheels stay on the road, and in a dip he is not pressed through it.
    r.grade+=Held(aim-r.grade,-std::abs(along)*std::min(1./30.,7./fast),std::abs(along)*std::min(1./30.,28./fast));
    const double was=r.z;
    r.x=me.x; r.y=me.y; r.z+=r.grade*along;
    // And when they come off after all, the road comes along under them: down with him, never higher than it was going to be plus a hand.
    if(g.airborne && me.z>r.z && me.z-r.z<6.) { r.z=std::min(me.z-.01,std::max(r.z,was)+.05); r.grade=std::min(r.grade,Held(me.vz/pace,-s.down*.95,steep)); }
    if(r.z<=floor+.03) {
        r.z=std::max(r.z,floor);
        if(r.grade<0. && floor>under-.01) r.grade=0.;
        // Down on the land again: from here on it is an ordinary road over the ground.
        // With the pencil away it brings him to the ground itself: not to a roof, nor to a road of his own up there.
        const double land=std::max(0.,Surface(me.x,me.y)+Raise(me.x,me.y)); double street=0.;
        const bool there=!r.home || r.z-land<1.8 || (Table().world.Road(me.x,me.y,0.,street) && std::abs(street-r.z)<1.8);
        if(there && under>=floor-.02 && aim<=0. && r.lift<=.3) {
            const double ahead=9.,f=bare(me.x+ahead*std::cos(r.yaw),me.y+ahead*std::sin(r.yaw),r.z+2.);
            if(std::abs(f-r.z)<2.5) { const bool home=r.home; r.on=false; r.off=0.; if(home && draws) Lift(g); }
        }
    }
}

// Once for each picture: what is under his wheels is drawn, and he looks ahead for houses.
void Pencil::Pave(Game& g,const Control& c,double dt)
{
    Carpet& r=carpet;
    r.lift=Paves(g) && open?c.up:0.;
    if(!r.on) return;
    if(!r.waits) {
        r.must=0.;
        const double pace=std::max(6.,g.Player().speed);
        for(double d=6.;d<std::min(95.,14.+pace*2.6);d+=3.) {
            const double yaw=r.yaw+r.bend*d*.5,x=r.x+d*std::cos(yaw),y=r.y+d*std::sin(yaw),z=r.z+r.grade*d;
            const auto over=[&](double top) { if(top>z-.2) r.must=std::max(r.must,(top+1.-r.z)/std::max(4.,d-6.)); };
            if(const double land=Surface(x,y)+Raise(x,y);land>z-.4 && d>12.) over(land-.4);
            g.crash.Walls(g.walls).Near(x,y,3.4,[&](int i) { const Block& b=g.walls[size_t(i)]; if((b.halfX>.8 || b.halfY>.8) && b.low<z+4.2 && b.top<z+45. && b.Touches(x,y,3.2)) over(b.top); });
        }
        tip=true; tipX=r.x; tipY=r.y; tipZ=r.z;
        if(!draws) { desk->held=false; desk->trailing=true; Begin(r.x,r.y,r.z); if(!draws) { r.home=true; } }
        else { desk->trailing=true; Dot(g,r.x,r.y,r.z); }
    }
    rises=draws?Held(desk->drawn/260.,0.,1.):0.;
    (void)dt;
}
}
}
