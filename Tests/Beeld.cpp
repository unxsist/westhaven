// Are the two of them in the picture? Two whole games play every toy of the meadow and the rides of the fair (with the child of tin at the keys), and of every
// picture is reckoned out, with the real rules of the lens, where both heads are, whether that is on the glass and not under the map, and whether it is a face or
// the back of a head. What stands in between (posts, other children) it does not know: for that there are films. With words only those: 1..7 the meadow, 11..18 the fair.
#include "SpelYard.h"
#include "IslandSpelRobot.h"
#include "IslandSpelSport.h"
#include <cstdlib>
#include <map>

struct Lens
{
    ParkView fair; bool on=false,ride=false; int toy=0; double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.,fov=70.;
    void Step(const Game& g,double dt)
    {
        if(g.fair.on!=Park::None) { fair.Step(g.fair,0.,0.,0,dt,!ride); ride=true; on=false; x=fair.x; y=fair.y; z=fair.z; yaw=fair.yaw; pitch=fair.pitch; roll=fair.roll; fov=fair.fov; return; }
        ride=false; const Weide& m=g.spel.Play().weide; if(m.me.on==Weide::None) { on=false; return; }
        double ex=0.,ey=0.,ez=0.,w=0.,p=0.,f=70.; m.Watch(0.,0.,0.,ex,ey,ez,w,p,f); const double turn=std::remainder(w-yaw,6.283185307); const bool cut=!on || toy!=int(m.me.on) || std::abs(turn)>1.5 || std::hypot(ex-x,ey-y,ez-z)>15.;      // as in AIslandPilot::WeideCamera
        on=true; toy=int(m.me.on); roll=0.; if(cut) { x=ex; y=ey; z=ez; yaw=w; pitch=p; fov=f; return; }
        const bool rolls=(m.me.on==Weide::Reus || m.me.on==Weide::Baan) && m.lanes[size_t(Weide::LaneOf(m.me.on,m.Place(m.me)))].phase==Weide::Lane::Rolls; const double k=1.-std::exp(-dt*(rolls?9.:5.)),q=1.-std::exp(-dt*6.);
        x+=(ex-x)*k; y+=(ey-y)*k; z+=(ez-z)*k; yaw+=turn*q; pitch+=(p-pitch)*q; fov+=(f-fov)*(1.-std::exp(-dt*4.));
    }
    // Where on the glass, -1 to 1 both ways (wide screens show more at the sides, half a screen the same: IslandSpelLens.h); how big a head is, as a part of the height; face: how much of it looks at him.
    struct Seen { double x=9.,y=9.,big=0.,face=-1.; bool good=false; };
    Seen At(const Perched& p,double high) const
    {
        const double hx=p.x+p.ux*high-x,hy=p.y+p.uy*high-y,hz=p.z+p.uz*high-z,cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),far=hx*cy*cp+hy*sy*cp+hz*sp; Seen o; if(far<.15) return o;
        double r=(-hx*sy+hy*cy)/far,u=(-hx*cy*sp-hy*sy*sp+hz*cp)/far; const double cr=std::cos(roll),sr=std::sin(roll),r2=r*cr-u*sr,u2=r*sr+u*cr; const double t=std::tan(fov*.008726646),v=t*.5625;
        o.x=r2/t; o.y=u2/v; o.big=.36/(2.*far*v); const double d=std::hypot(hx,hy,hz); o.face=-(p.fx*hx+p.fy*hy+p.fz*hz)/d; 
        // The map with its buttons lies over the picture at the bottom left: on his whole screen (3440x1440) and on half of it (1720x1440, where it reaches further to the middle).
        const bool whole=o.x<-.74 && o.y<.12, half=o.x<-.53 && o.y<-.58; o.good=std::abs(o.x)<.96 && o.y<.97 && o.y>-.93 && !whole && !half; return o;
    }
};

static void Film(int what,double seconds)
{
    static const char* names[]={"","giant pins","board","tub","rope","lanes","swing","cow","","","","dragon","horses","swings","tower","ship","bumpers","wheel","logs"};
    static std::string where; where=names[what]; Where1=where.c_str(); Yard w(2,Lines[1],uint32_t(1500+what)); w.Run(8.); SpelRobot robots[2]; const double start=w.now; Lens lens[2];
    struct Sum { double all=0.,me=0.,he=0.,both=0.,myface=0.,hisface=0.,big=0.,small=9.,out=0.,longest=0.,when=0.; }; std::map<int,Sum> sums; double last[2]={-1.,-1.};
    for(int i=0;i<2;i++) { robots[i].wants=what; robots[i].side=i; robots[i].from=.6+2.*i; robots[i].luck=uint32_t(21+97*i); }
    for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) { k.c=Control(); robots[i].Step(*k.g,k.c,now-start,1./60.); };
    for(int i=0;i<2;i++) w.kids[size_t(i)]->then=[&,i](Yard::Kid& k,double now) {
        const Game& g=*k.g; const double dt=last[i]<0.?1./60.:std::clamp(now-last[i],.001,.1); last[i]=now; lens[i].Step(g,dt); Perched me,he; int key=-1; double mine=1.05,his=1.05;
        if(g.fair.on!=Park::None) { const int pal=g.fair.Buddy(); if(pal<0) return; me=g.fair.Seat(); he=g.fair.Place(g.fair.on,g.fair.MatePlace(pal)); key=0; mine=his=.62; if(g.fair.clock<4.) return; }
        else { const Weide& m=g.spel.Play().weide; const auto t=m.me.on; if(t==Weide::None) return; const int place=m.Place(m.me); if(!m.Real(m.Who(t,1-place)) || now-start<8.) return; me=m.Seat(t,place); he=m.Seat(t,1-place); key=place; if((t==Weide::Plons || t==Weide::Zwaai) && !(t==Weide::Zwaai && m.swing.away)) (place?his:mine)=.62; }
        // Among the giant pins, which jump up again, there is nothing to see but white paint.
        if(what==1 && g.spel.Play().weide.me.on==Weide::Reus) { const Weide::Frame f=Weide::Stands(Weide::Reus); const auto& sim=g.spel.Play().weide.lanes[0].sim; const double dx=lens[i].x-f.x,dy=lens[i].y-f.y,along=dx*std::cos(f.yaw)+dy*std::sin(f.yaw),aside=-dx*std::sin(f.yaw)+dy*std::cos(f.yaw); Check(along<sim.run-2. || std::abs(aside)>5.6 || lens[i].z-Weide::Ground>5.6,"the lens stands clear of the pins",along,aside); }
        const auto a=lens[i].At(me,mine),b=lens[i].At(he,his); Sum& s=sums[key]; s.all+=dt; s.me+=a.good*dt; s.he+=b.good*dt; s.both+=(a.good && b.good)*dt; s.myface+=(a.good && a.face>-.12)*dt; s.hisface+=(b.good && b.face>-.12)*dt; s.big+=(b.good?b.big:0.)*dt; if(b.good) s.small=std::min(s.small,b.big);
        if(a.good) s.out=0.; else { s.out+=dt; if(s.out>s.longest) { s.longest=s.out; s.when=now-start; } }
        static const bool tells=std::getenv("KIJK"); if(tells && !i && int(now*4.)!=int((now-dt)*4.)) std::printf("  %5.1f place %d: he (%5.2f %5.2f) face %5.2f; friend (%5.2f %5.2f) face %5.2f, %4.1f %%; lens %.1f %.1f %.1f, %.0f degrees\n",now-start,key,a.x,a.y,a.face,b.x,b.y,b.face,b.big*100.,lens[i].x,lens[i].y,lens[i].z,lens[i].fov);
    };
    w.Run(seconds);
    for(const auto& [place,s]:sums) if(s.all>3.) {
        const double p=100./s.all; std::printf("beeld %-10s %s: %4.0f s; himself in it %3.0f %%, his friend %3.0f %%, both %3.0f %%; own face %3.0f %%, his friend's face %3.0f %%; a head is %.1f %% of the picture high; himself gone %.1f s at most (%.1f s)\n",names[what],what>10?"      ":place?"place 1":"place 0",s.all,s.me*p,s.he*p,s.both*p,s.myface*p,s.hisface*p,100.*s.big/std::max(.01,s.he),s.longest,s.when);
        // The lanes are an exception: there he looks at the pins. And at the tub both look at whoever falls in: the thrower sees only his friend, and the one in the tub first his own wet face
        // and then, while he climbs out, his friend who laughs (this robot throws again at once and hits nearly always, so that is short here).
        const bool pins=what==1 || what==5,tub=what==3; if(!pins) { if(!(tub && place)) Check(s.me*p>80.,"he sees himself",s.me*p,place); Check(s.he*p>(tub?(place?90.:10.):75.),"he sees his friend",s.he*p,place); }
    }
    Check(!sums.empty(),"they play together");
}

int main(int count,char** words)
{
    std::vector<int> all; for(int i=1;i<count;i++) all.push_back(std::atoi(words[i])); if(all.empty()) all={1,2,3,4,5,6,7,11,12,13,14,15,17,18};
    for(int what:all) Film(what,what==11?75.:what==6?70.:what>10?55.:45.);
    if(Bad) { std::printf("%d FAILED\n",Bad); return 1; }
    std::printf("PASS beeld\n"); return 0;
}
