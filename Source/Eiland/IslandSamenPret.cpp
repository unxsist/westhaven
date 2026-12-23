#include "IslandSamenPret.h"
#include "IslandSim.h"
#include <cmath>

namespace island
{
namespace pret
{
using samen::Fun; using samen::Phase;
double Within(double v,double low,double high) { return v<low?low:v>high?high:v; }
double Ease1(double low,double high,double v) { const double t=Within((v-low)/(high-low),0.,1.); return t*t*(3.-2.*t); }
// From the outside of one to the outside of the other, seen from above.
double Gap(const Game& g,const Company::Friend& f)
{
    const Pose& p=g.Player();
    const double c=std::cos(f.yaw),s=std::sin(f.yaw),dx=p.x-f.x,dy=p.y-f.y;
    double gap=std::hypot(std::max(0.,std::abs(dx*c+dy*s)-f.length*.5),std::max(0.,std::abs(dy*c-dx*s)-f.width*.5));
    if(g.active!=Foot) {
        // His own ride as well: from its side to the friend's middle or side, whichever is nearer.
        const Model& m=g.Ride(); const double a=std::cos(p.yaw),b=std::sin(p.yaw);
        const double own=std::hypot(std::max(0.,std::abs(dx*a+dy*b)-m.length*.5),std::max(0.,std::abs(dy*a-dx*b)-m.width*.5));
        const double far=std::hypot(dx,dy); gap=std::max(0.,gap+own-far);
    }
    return gap;
}
constexpr double Den=62.;                          // hide and seek stays within this of where it began, in metres
}
using namespace pret;

double Romp::Left() const { return round.id?double(int32_t(round.till-uint32_t(int64_t(clock))))*.001:0.; }
double Romp::Age() const { return round.id?double(int32_t(uint32_t(int64_t(clock))-round.from))*.001:0.; }

bool Romp::Fits(const Game& g,Guise what)
{
    const Pose& p=g.Player();
    switch(what) {
    case Guise::Snowman: return g.weather.white>.4 || g.kerst.Snowy(g);
    case Guise::Present: return g.weather.winter;
    case Guise::Duck: return !g.weather.winter;
    case Guise::Barrel: return Terrain(p.x+18.,p.y)<-.2 || Terrain(p.x-18.,p.y)<-.2 || Terrain(p.x,p.y+18.)<-.2 || Terrain(p.x,p.y-18.)<-.2;      // by the water
    case Guise::Bush: case Guise::Hay: return g.Floor(p.x,p.y,p.z+.4)-Terrain(p.x,p.y)<.03;      // on the land itself, and not on a street
    case Guise::Crate: case Guise::Cone: return true;
    default: return false;
    }
}

// What the server says now is different from a moment ago.
void Romp::Changed(Game& g)
{
    const auto tell=[&](What w,int who=-1,int by=-1) { moments.push_back({w,who,by}); };
    const bool was=old.Has(slot);
    if(round.id!=old.id || (round.phase!=old.phase || round.turn!=old.turn)) counted=-1;
    if(!In()) { if(was && old.phase!=Phase::Over && old.phase!=Phase::Asks) tell(What::Off); return; }
    if(round.phase==Phase::Ready && (old.phase!=Phase::Ready || old.id!=round.id || old.turn!=round.turn || !was)) { tell(old.id==round.id && old.turn!=round.turn?What::Turn:What::Begins,round.lead); hint={}; lost=0.; if(g.toybox.open) g.toybox.Shut(g); }
    if(round.phase==Phase::Plays && old.phase!=Phase::Plays) { tell(What::Go,round.lead); tagAt=clock; lost=0.; hint={}; }
    if(round.sort==Fun::Tag && round.phase==Phase::Plays && old.phase==Phase::Plays && round.lead!=old.lead) { tell(What::Tagged,round.lead,old.lead); tagAt=clock; lost=0.; }
    if(round.sort==Fun::Hide && round.id==old.id) for(int i=0;i<8;i++) if((round.done&~old.done)>>i&1) tell(What::Found,i,round.lead);
    if(round.sort==Fun::Dash && round.id==old.id) for(int i=0;i<8;i++) if((round.done&~old.done)>>i&1) tell(What::Arrives,i);
    if(round.sort==Fun::Fight && round.id==old.id && round.turn!=old.turn) { int by=-1; for(int i=0;i<8;i++) if(round.points[size_t(i)]>old.points[size_t(i)]) by=i; tell(What::Hit,round.lead,by); }
    if(round.phase==Phase::Over && old.phase!=Phase::Over && old.id==round.id) tell(What::Over);
}

void Romp::Step(Game& g,Control& c,double seconds)
{
    if(!(round==old)) { Changed(g); old=round; }
    frozen=false; pace=1.; aim=Aim(); tagged=-1;
    if(!Hiding()) guise=Guise::None;
    if(built && !(Is(Fun::Fight) && round.phase!=Phase::Over)) { if(g.toybox.Unshare(g,Umpire)) built=false; }
    if(!Busy()) return;
    // The last three seconds of the lamps, one by one.
    if(round.phase==Phase::Ready) { const int left=int(std::ceil(Left())); if(left!=counted && left>0 && left<=(Counts()?10:3)) moments.push_back({What::Count,left}); counted=left; }
    switch(round.sort) {
    case Fun::Tag: Tag(g,seconds); break;
    case Fun::Hide: Hide(g,c,seconds); break;
    case Fun::Dash: Dash(g,seconds); break;
    case Fun::Fight: Fight(g,c,seconds); break;
    default: break;
    }
    if(frozen) {
        // His feet stand still; he can look round.
        c.go=c.steer=0.; c.jump=c.boost=false; c.brake=0.;
        if(g.active!=Foot && !g.Aloft()) c.brake=g.Player().speed>.3?1.:0.;
    }
}

void Romp::Tag(Game& g,double)
{
    if(round.phase==Phase::Ready) { frozen=It(); return; }
    if(round.phase!=Phase::Plays) return;
    const double since=(clock-tagAt)*.001;
    const bool child=!grown[size_t(slot)];
    if(It()) {
        // Tagged just now: he counts to three, and the others run.
        frozen=since<samen::Breath*.001;
        // Faster the longer it takes. A child is faster than his father from the start.
        pace=child?1.12+.45*Ease1(3.,17.,since):1.+.34*Ease1(6.,24.,since);
        double best=1.e9;
        for(int i=0;i<8;i++) {
            const Company::Friend& f=g.company.all[size_t(i)];
            if(!round.Has(i) || i==slot || !f.here) continue;
            const double far=std::hypot(f.x-g.Player().x,f.y-g.Player().y);
            if(far<best) { best=far; aim={true,i,f.x,f.y,f.z,far}; }
        }
        if(aim.on && best>70.) pace*=1.35;
        if(aim.on && !frozen) {
            const Company::Friend& f=g.company.all[size_t(aim.who)];
            const double reach=g.active==Foot && !f.rides?1.05:g.active==Foot?1.1:.55;
            // What he sees of the other one is a moment old: his arm is a little longer when he runs at him.
            const double pull=Within(.10*std::hypot(f.vx,f.vy),0.,.5);
            if(!f.still && std::abs(f.z-g.Player().z)<2.2 && Gap(g,f)<reach+pull) { tagged=aim.who; if(clock-said>350.) { said=clock; says.push_back({1,aim.who}); } }
        }
    } else {
        pace=(child?1.:.9)*(1.-.10*Ease1(8.,20.,since));
        // Alone on the other side of the island is no fun: he is told where the others are.
        const Company::Friend& f=g.company.all[size_t(round.lead)];
        if(f.here) { const double far=std::hypot(f.x-g.Player().x,f.y-g.Player().y); if(far>55.) aim={true,round.lead,f.x,f.y,f.z,far}; }
    }
}

void Romp::Hide(Game& g,Control& c,double seconds)
{
    const Pose& p=g.Player();
    const double fromHome=std::hypot(p.x-round.x,p.y-round.y);
    if(Counts()) { frozen=true; return; }
    if(Hiding()) {
        // The button dresses him up, as the next thing that belongs here.
        if(c.use && g.active==Foot && !g.company.Busy()) {
            c.use=false;
            for(int n=1;n<=int(Guise::Count);n++) { const Guise next=Guise((int(guise)+n)%int(Guise::Count)); if(next==Guise::None || Fits(g,next)) { guise=next; break; } }
            moments.push_back({What::Dresses,int(guise)});
        }
        if(g.active!=Foot || g.swim) guise=Guise::None;
        pace=guise==Guise::None?1.12:.42;
        // Not too far away. Whoever wanders off is called back, and gets no further.
        if(fromHome>Den*.8) aim={true,-1,round.x,round.y,round.z,fromHome};
        if(fromHome>Den) { const double out=std::cos(Wrap(std::atan2(p.y-round.y,p.x-round.x)-p.yaw)); if(out>-.03) pace*=1.-Ease1(Den,Den+9.,fromHome); }
        return;
    }
    if(round.phase!=Phase::Plays) return;
    if(It() || Out()) {
        // What is given away of them, bit by bit. For a child sooner.
        const bool child=!grown[size_t(round.lead)];
        lost+=seconds;
        const double t=lost*(child?1.:.6);
        double best=1.e9; int nearest=-1;
        for(int i=0;i<8;i++) {
            const Company::Friend& f=g.company.all[size_t(i)];
            hint[size_t(i)]=0;
            if(!round.Has(i) || i==round.lead || i==slot || (round.done>>i&1) || !f.here) continue;
            hint[size_t(i)]=t>105.?4:t>75.?3:t>45.?2:t>18.?1:0;
            const double far=std::hypot(f.x-p.x,f.y-p.y);
            if(far<best) { best=far; nearest=i; }
        }
        if(nearest<0) return;
        const Company::Friend& f=g.company.all[size_t(nearest)];
        if(hint[size_t(nearest)]>=3) aim={true,nearest,f.x,f.y,f.z,best};
        if(!It()) return;
        // Found: he stands right before him, or he looks at him from close by and presses the button.
        const double off=std::abs(Wrap(std::atan2(f.y-p.y,f.x-p.x)-p.yaw)), up=std::abs(f.z-p.z);
        const bool bumps=best<1.25 && up<2., points=c.use && best<3.4 && off<.8 && up<3.;
        if(best<3.4 && off<.8 && up<3.) tagged=nearest;
        if((bumps || points) && clock-said>350.) { said=clock; says.push_back({1,nearest}); if(points) c.use=false; }
        pace=child?1.12:1.;
    }
}

void Romp::Dash(Game& g,double)
{
    const Pose& p=g.Player();
    const double far=std::hypot(round.x-p.x,round.y-p.y);
    if(round.phase==Phase::Ready) { frozen=true; aim={true,-1,round.x,round.y,round.z,far}; return; }
    if(round.phase!=Phase::Plays || (round.done>>slot&1)) return;
    aim={true,-1,round.x,round.y,round.z,far};
    // Whoever is behind has the wind in his back.
    double least=1.e9;
    for(int i=0;i<8;i++) if(const Company::Friend& f=g.company.all[size_t(i)]; i!=slot && round.Has(i) && f.here) least=std::min(least,(round.done>>i&1)?0.:std::hypot(round.x-f.x,round.y-f.y));
    const double behind=far-least;
    if(least<1.e8 && behind>12.) {
        pace=1.+.30*Ease1(12.,70.,behind)*(grown[size_t(slot)]?.5:1.);
        if(g.Driving() && !g.airborne && behind>45. && !grown[size_t(slot)]) g.Tailwind(.25);
    }
    const double half=g.active==Foot?.3:g.Ride().length*.5;
    if(far<8.+half && std::abs(p.z-round.z)<30. && clock-said>350.) { said=clock; says.push_back({1,slot}); }
}

// ---- Snowballs, and in summer balloons full of water.
int Romp::Behind() const { int best=0; for(int i=0;i<8;i++) if(round.in>>i&1) best=std::max(best,int(round.points[size_t(i)])); return slot<0?0:best-int(round.points[size_t(slot)]); }

Romp::Fort Romp::Stand(int who) const
{
    Fort f=forts[Side(who)]; int nth=0; for(int i=0;i<who;i++) if((round.in>>i&1) && Side(i)==Side(who)) nth++;
    const double off=(nth%2?1.:-1.)*((nth+1)/2)*1.3; f.x+=-std::cos(f.yaw)*1.9-std::sin(f.yaw)*off; f.y+=-std::sin(f.yaw)*1.9+std::cos(f.yaw)*off;
    return f;
}

// Where they stand follows from the land alone: the way over which it is most level.
void Romp::Build(Game& g)
{
    built=true; double best=1.e9; forts[0]=forts[1]=Fort();
    for(int k=0;k<8;k++) {
        const double yaw=k*3.14159265358979/8.; double worst=0.;
        for(double d=-13.;d<=13.;d+=2.) for(double e:{-2.5,0.,2.5}) {
            const double x=round.x+std::cos(yaw)*d-std::sin(yaw)*e,y=round.y+std::sin(yaw)*d+std::cos(yaw)*e,z=g.Floor(x,y,round.z+1.2);
            worst=std::max(worst,std::abs(z-round.z)+(g.Obstructed(x,y,z+.1,.4)?3.:0.)+(Terrain(x,y)<.1?4.:0.));
        }
        if(worst<best-.05) { best=worst; for(int s=0;s<2;s++) { const double a=yaw+(s?3.14159265358979:0.); forts[s]={round.x-std::cos(a)*8.,round.y-std::sin(a)*8.,0.,Wrap(a)}; } }
    }
    for(int s=0;s<2;s++) {
        Fort& f=forts[s]; f.z=g.Floor(f.x,f.y,round.z+1.2);
        // Three bales in a bow before him, and one on either side to look round.
        const double row[5][2]={{.35,0.},{.15,1.55},{.15,-1.55},{-.95,2.7},{-.95,-2.7}};
        for(int i=0;i<5;i++) {
            build::Ghost what; what.part=build::Part::Bale; what.look=i; what.yaw=f.yaw+(i<3?0.:(i==3?.9:-.9)); what.shown=what.fits=true;
            what.x=f.x+std::cos(f.yaw)*row[i][0]-std::sin(f.yaw)*row[i][1]; what.y=f.y+std::sin(f.yaw)*row[i][0]+std::cos(f.yaw)*row[i][1]; what.z=g.Floor(what.x,what.y,f.z+.6);
            if(std::abs(what.z-f.z)<1.2) g.toybox.Share(g,Umpire,uint32_t(1+s*8+i),what);
        }
    }
}

void Romp::Fight(Game& g,Control& c,double)
{
    if(!built && round.phase!=Phase::Over) Build(g);
    const Pose& p=g.Player(); const bool child=!grown[size_t(slot)];
    double best=1.e9; int nearest=-1;
    for(int i=0;i<8;i++) if(const Company::Friend& f=g.company.all[size_t(i)]; round.Has(i) && i!=slot && f.here) if(const double far=std::hypot(f.x-p.x,f.y-p.y);far<best) { best=far; nearest=i; }
    if(nearest>=0 && best>24.) { const Company::Friend& f=g.company.all[size_t(nearest)]; aim={true,nearest,f.x,f.y,f.z,best}; }
    if(round.phase==Phase::Ready) { struck=g.kerst.struck; if(c.use) c.use=false; return; }
    if(round.phase!=Phase::Plays) return;
    pace=child?1.06:1.;
    // Everywhere, not only where there is snow. Whoever is behind throws three at a time.
    if(c.use && g.active==Foot && !g.swim && !g.company.Busy()) { c.use=false; g.kerst.Lob(g,c.viewYaw,Behind()>=3?3:1,child?.62:.24); }
    if(g.kerst.struck!=struck) { struck=g.kerst.struck; if(round.Has(g.kerst.struckWho)) says.push_back({1,g.kerst.struckWho}); }
}
}
