#include "IslandCoaster.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace dragon
{
#include "IslandCoasterLine.inl"
constexpr int Count=int(sizeof(DragonLine)/sizeof(DragonLine[0]));
constexpr double G=9.81, Rolling=.009, Air=.00034;
struct Metre { double slope,bend; };                    // how steep, and how sharp a bend: 1/m
struct Table {
    double length=Count*DragonStep;
    std::vector<Metre> row;
    double start[24];
    Table() {
        row.resize(Count);
        std::fill(std::begin(start),std::end(start),-1.);
        const auto at=[](int i,int k) { const DragonPoint& p=DragonLine[(i+4*Count)%Count]; return double(k==0?p.x:k==1?p.y:p.z); };
        for(int i=0;i<Count;i++) {
            double d2=0.;
            for(int k=0;k<3;k++) { const double c=(at(i+2,k)-2.*at(i,k)+at(i-2,k))/(4.*DragonStep*DragonStep); d2+=c*c; }
            row[size_t(i)]={(at(i+1,2)-at(i-1,2))/(2.*DragonStep),std::sqrt(d2)};
            if(start[DragonLine[i].part]<0.) start[DragonLine[i].part]=i*DragonStep;
        }
    }
};
const Table& Rows() { static const Table t; return t; }
Metre RowAt(double s)
{
    const auto& t=Rows();
    double u=std::fmod(s,t.length); if(u<0.) u+=t.length;
    u/=DragonStep;
    const int i=int(u)%Count; const double k=u-std::floor(u);
    const Metre &a=t.row[size_t(i)],&b=t.row[size_t((i+1)%Count)];
    return {a.slope+(b.slope-a.slope)*k,a.bend+(b.bend-a.bend)*k};
}
}

double DragonLength() { return dragon::Rows().length; }

TrackPoint DragonAt(double s)
{
    using namespace dragon;
    const double all=Rows().length;
    double u=std::fmod(s,all); if(u<0.) u+=all;
    u/=DragonStep;
    const int i=int(u)%Count; const double t=u-std::floor(u);
    const DragonPoint &a=DragonLine[(i+Count-1)%Count],&b=DragonLine[i],&c=DragonLine[(i+1)%Count],&d=DragonLine[(i+2)%Count];
    const auto spline=[&](double p,double q,double r,double w,double& way) {
        const double m=(r-p)*.5,n=(w-q)*.5,t2=t*t,t3=t2*t;
        way=(6.*t2-6.*t)*q+(3.*t2-4.*t+1.)*m+(6.*t-6.*t2)*r+(3.*t2-2.*t)*n;
        return (2.*t3-3.*t2+1.)*q+(t3-2.*t2+t)*m+(3.*t2-2.*t3)*r+(t3-t2)*n;
    };
    TrackPoint o{};
    o.x=at::KX(spline(a.x,b.x,c.x,d.x,o.fx)); o.y=at::KY(spline(a.y,b.y,c.y,d.y,o.fy));      // the table lies where the fair stood before 27 December
    o.z=spline(a.z,b.z,c.z,d.z,o.fz);
    double n=std::sqrt(o.fx*o.fx+o.fy*o.fy+o.fz*o.fz);
    o.fx/=n; o.fy/=n; o.fz/=n;
    double none=0.;
    o.ux=spline(a.ux,b.ux,c.ux,d.ux,none); o.uy=spline(a.uy,b.uy,c.uy,d.uy,none); o.uz=spline(a.uz,b.uz,c.uz,d.uz,none);
    const double along=o.ux*o.fx+o.uy*o.fy+o.uz*o.fz;
    o.ux-=along*o.fx; o.uy-=along*o.fy; o.uz-=along*o.fz;
    n=std::sqrt(o.ux*o.ux+o.uy*o.uy+o.uz*o.uz);
    o.ux/=n; o.uy/=n; o.uz/=n;
    return o;
}

Dragon::On DragonPart(double s)
{
    using namespace dragon;
    using On=Dragon::On;
    double u=std::fmod(s,Rows().length); if(u<0.) u+=Rows().length;
    switch(DragonLine[int(u/DragonStep)%Count].part) {
    case D_station: return On::Station;
    case D_depart: case D_turn0: case D_foot: return On::Curve;
    case D_lift: return On::Lift;
    case D_crest: return On::Crest;
    case D_drop: return On::Drop;
    case D_splash: return On::Splash;
    case D_climb: return On::Climb;
    case D_over: case D_swoop: return On::Over;
    case D_hill: case D_run: return On::Hill;
    case D_loop: return On::Loop;
    case D_hop: return On::Hop;
    case D_west: case D_turn1: case D_pre: return On::Turn;
    case D_cork: return On::Cork;
    case D_rise: return On::Rise;
    case D_ledge: return On::Ledge;
    case D_cave: return On::Cave;
    default: return On::Brakes;
    }
}

double DragonFind(Dragon::On part)
{
    for(double s=0.;s<DragonLength();s+=.5) if(DragonPart(s)==part) return s;
    return 0.;
}

std::vector<Beam> DragonPillars()
{
    std::vector<Beam> out;
    for(const auto& b:dragon::DragonBeams) out.push_back({at::KX(b.ax),at::KY(b.ay),b.az,at::KX(b.bx),at::KY(b.by),b.bz,b.r});
    return out;
}

Coaster::Coaster()
{
    trains[0].s=Dragon::Stop;
    trains[1].s=DragonLength()+Dragon::Hold; trains[1].phase=CoasterTrain::Braked; trains[1].bars=1.;
}

int Coaster::Standing() const
{
    for(int i=0;i<2;i++) if(trains[i].phase==CoasterTrain::Open) return i;
    return -1;
}

bool Coaster::Free(int train) const
{
    const CoasterTrain& other=trains[1-train];
    static const double past=DragonFind(Dragon::On::Splash);
    return other.phase!=CoasterTrain::Out || other.s>past;
}

void Coaster::Step(double dt,int his,bool waits,bool blocked,unsigned mates)
{
    const auto rides=[&](int i) { return his==i || (mates>>i&1u); };
    using namespace dragon;
    using T=CoasterTrain;
    const double all=DragonLength();
    static const double hill=DragonFind(Dragon::On::Lift),crest=DragonFind(Dragon::On::Crest),drop=DragonFind(Dragon::On::Drop),brakes=DragonFind(Dragon::On::Brakes),
        water=DragonFind(Dragon::On::Splash),climb=DragonFind(Dragon::On::Climb);
    for(int i=0;i<2;i++) {
        T& t=trains[i];
        const T& other=trains[1-i];
        t.clock+=dt;
        const double was=t.v, from=t.s;
        switch(t.phase) {
        case T::Open:
            t.v=0.; t.bars=std::max(0.,t.bars-dt*1.1);
            // Somebody has to be able to come home: when the other one is out with him in it, this one makes room in time.
            if(rides(1-i) && other.phase==T::Out && other.s>crest && t.clock>4.) { t.phase=T::Closing; t.clock=0.; }
            else if(!rides(i) && !waits && t.clock>14. && Free(i)) { t.phase=T::Closing; t.clock=0.; }
            else if(!rides(i) && !waits && rides(1-i) && t.clock>6. && Free(i)) { t.phase=T::Closing; t.clock=0.; }
            break;
        case T::Closing:
            t.v=0.; t.bars=std::min(1.,t.bars+dt*.8);
            if(t.clock>2.6 && Free(i) && !blocked) { t.phase=T::Out; t.clock=0.; ++leaves; }
            break;
        case T::Braked:
            t.v=0.;
            // The station is empty once the last car of the other is well away.
            if(!blocked && (other.phase==T::Out || other.phase==T::Braked) && !(other.phase==T::Out && other.s<Dragon::Stop+Dragon::Cars*Dragon::Gap+6.)) { t.phase=T::Coming; t.clock=0.; }
            break;
        case T::Out: case T::Coming: {
            double slope=0.,load=0.;
            for(int k=0;k<Dragon::Cars;k++) { const Metre m=RowAt(t.Car(k)); slope+=m.slope; load+=m.bend; }
            slope/=Dragon::Cars; load/=Dragon::Cars;
            t.a=-G*slope-(t.v>0.?Rolling*(G+t.v*t.v*load)+Air*t.v*t.v:0.);
            const double nose=t.Car(0),tail=t.Car(Dragon::Cars-1);
            if(t.phase==T::Out) {
                // Wheels under the train take it out of the station to the foot of the hill, and there the chain has it.
                if(nose<hill) t.a=std::clamp((4.2-t.v)*2.,-1.5,1.1);
                else if(tail<crest || (t.s<drop && slope>-.05)) {
                    if(tail<hill) t.a=std::max(t.a,std::clamp((Dragon::Chain-t.v)*3.,-1.2,1.2));
                    else if(t.v<=Dragon::Chain+.02) t.a=std::max(t.a,std::clamp((Dragon::Chain-t.v)*4.,-3.,3.));
                }
                // The water takes a bite out of its speed.
                if(nose>water && nose<climb) t.a-=1.1;
                if(from<water+3. && from+t.v*dt>=water+3.) { ++splashes; splashed=i; }
                // The camera of the fair stands where the drop is steepest.
                const double smile=drop+26.;
                if(from<smile && from+t.v*dt>=smile) { ++flashes; flashed=i; }
                if(nose>=brakes) {
                    // On the brakes: to a walk, or to a standstill when the station is still taken.
                    const double left=all+Dragon::Hold-t.s;
                    const bool taken=other.phase==T::Open || other.phase==T::Closing || (other.phase==T::Out && other.s<Dragon::Stop+Dragon::Cars*Dragon::Gap+6.) || other.phase==T::Coming;
                    const double least=taken || blocked?0.:2.3, want=std::sqrt(std::max(0.,2.*3.1*std::max(0.,left)))+least;
                    if(t.v>want) t.a=std::min(t.a,std::max(-6.,(want-t.v)*8.)); else t.a=std::clamp((std::max(want,.5)-t.v)*2.,-1.,1.);
                    if(left<=.05 || (t.v<.25 && taken && left<1.2)) {
                        if(taken || blocked) { t.phase=T::Braked; t.clock=0.; t.v=0.; t.a=0.; break; }
                        t.phase=T::Coming; t.clock=0.;
                    }
                }
                // Whatever happens, it comes home.
                else if(t.v<1.) t.a=std::max(t.a,2.);
            }
            if(t.phase==T::Coming) {
                const double left=(t.s>all*.5?all:0.)+Dragon::Stop-t.s;
                const double want=blocked?0.:std::min(2.3,std::sqrt(std::max(0.,2.*.9*left)));
                t.a=std::clamp((want-t.v)*(want<t.v?6.:2.),-4.,1.);
                if(left<.02 || (left<.25 && t.v<.12)) { t.phase=T::Open; t.clock=0.; t.v=0.; t.a=0.; ++t.rounds; ++stops; if(t.s>all*.5) t.s-=all; break; }
            }
            t.v=std::max(0.,t.v+t.a*dt);
            t.s+=t.v*dt;
            if(t.phase==T::Out && from<crest && t.s>=crest) ++chains;
            if(t.s>=all) t.s-=all;
            break; }
        }
        if(dt>0.) t.a=(t.v-was)/dt;
    }
}
}
