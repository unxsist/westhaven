// What hangs on the side walls of the houses. A row bends, climbs and ends: everywhere a bit of a side wall shows that nobody drew. Here is
// worked out which bits he can see, and what hangs there: windows with somebody behind them, washing, roses, ivy, old advertising on the plaster.
// Without the engine (Tests/CityPlan.cpp looks at it); IslandWest.inl draws it.
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <mutex>

namespace island::wijk
{
namespace
{
constexpr double Shop=4.7,Storey=3.3,Step=.4,Roof=2.2;      // the houses of the kit (IslandPlan.inl): the ground floor, a storey, and how far a roof rises about
struct Dice {
    uint32_t seed;
    double Next() { seed=1664525u*seed+1013904223u; return (seed>>8)*(1./16777216.); }
    int Of(int a,int b) { return a+int(Next()*(b-a+1)*.999999); }
};
bool Kit(const Lot& l) { return l.kind==Build::Row && !l.name[0]; }
// How high the walls of a house stand above its own floor. What we do not know counts as higher than anything.
double Tall(const Lot& l) { return Kit(l)?Shop+l.storeys*Storey:l.kind==Build::Gate?3.5:60.; }

// All houses of a town in a net, to ask how high what stands at a place is.
struct Around {
    static constexpr double Net=16.;
    const std::vector<Lot>& lots; double x0,y0; int nx,ny; std::vector<std::vector<int>> in;
    Around(const Plan& p,const std::vector<Lot>& all):lots(all),x0(p.x0),y0(p.y0),nx(int((p.x1-p.x0)/Net)+1),ny(int((p.y1-p.y0)/Net)+1),in(size_t(nx)*size_t(ny))
    {
        for(size_t k=0;k<lots.size();k++) {
            const Lot& l=lots[k]; const Waypoint m=Heart(l); const double r=std::hypot(l.front,l.depth)*.5;
            for(int j=std::max(0,int((m.y-r-y0)/Net));j<=std::min(ny-1,int((m.y+r-y0)/Net));j++) for(int i=std::max(0,int((m.x-r-x0)/Net));i<=std::min(nx-1,int((m.x+r-x0)/Net));i++) in[size_t(j)*size_t(nx)+size_t(i)].push_back(int(k));
        }
    }
    // The height above Ground up to which this place is taken by another house; far below when it is free.
    double Covered(double x,double y,int but) const
    {
        const int i=int((x-x0)/Net),j=int((y-y0)/Net); double top=-1.e3;
        if(i<0 || j<0 || i>=nx || j>=ny) return top;
        for(int k:in[size_t(j)*size_t(nx)+size_t(i)]) if(k!=but) {
            const Lot& l=lots[size_t(k)]; const double c=std::cos(l.yaw),s=std::sin(l.yaw),dx=x-l.x,dy=y-l.y,u=-dx*s+dy*c,v=-(dx*c+dy*s);
            if(std::abs(u)<l.front*.5+.05 && v>-.05 && v<(l.kind==Build::Gate?.7:l.depth)+.05) top=std::max(top,l.z+Tall(l)+Roof);
        }
        return top;
    }
};

std::vector<Dressing> Make(int town)
{
    const Plan& plan=Of(town); const std::vector<Lot>& lots=Lots(town); const Around around(plan,lots);
    std::vector<Dressing> out;
    for(size_t n=0;n<lots.size();n++) {
        const Lot& l=lots[n]; if(!Kit(l) || !l.storeys) continue;
        const double ox=std::cos(l.yaw),oy=std::sin(l.yaw),tall=Tall(l);
        for(int e:{-1,1}) {
            Dice dice{uint32_t(l.seed*2+(e>0))*7919u+uint32_t(n)*31u+17u};
            const double wx=-oy*e,wy=ox*e;                                                     // where this wall looks
            const double cx=l.x+wx*l.front*.5,cy=l.y+wy*l.front*.5;                             // its front edge
            const int many=int((l.depth-.7)/Step)+1;
            std::vector<double> top(static_cast<size_t>(many)),foot(static_cast<size_t>(many)); bool any=false;
            for(int i=0;i<many;i++) {
                const double u=.35+i*Step,x=cx-ox*u,y=cy-oy*u;
                top[size_t(i)]=std::max(around.Covered(x+wx*.55,y+wy*.55,int(n)),around.Covered(x+wx*1.25,y+wy*1.25,int(n)))-l.z;
                foot[size_t(i)]=Level(x+wx*.5,y+wy*.5)-l.z;
                any|=top[size_t(i)]<tall-2.;
            }
            if(!any) continue;
            const auto put=[&](Hang what,double u,double z,double size,int pick) { out.push_back({cx-ox*u,cy-oy*u,l.z+z,std::atan2(wy,wx),what,size,pick,int(n)}); };
            // The bits of one storey that are free: from where to where along the wall.
            const auto runs=[&](double low,double high,auto&& what) {
                for(int i=0;i<many;) {
                    const auto free=[&](int k) { return top[size_t(k)]<low+.25 && foot[size_t(k)]<low+.35 && high<=tall+.01; };
                    if(!free(i)) { i++; continue; }
                    int j=i; while(j+1<many && free(j+1)) j++;
                    what(.35+i*Step-.2,.35+j*Step+.2); i=j+1;
                }
            };
            // A painting where a wide piece is free from the street to the eaves and somebody can stand before it to see it.
            const double farx=cx-ox*l.depth*.5+wx*13.,fary=cy-oy*l.depth*.5+wy*13.;
            const bool seen=Clear(plan,farx,fary,20.,false)<0.;
            double from=0.,until=0.; runs(.9,tall,[&](double a,double b) { if(b-a>until-from) { from=a; until=b; } });
            if(until-from>5.4 && tall>7.5 && dice.Next()<(seen?.42:.14)) {
                const double size=std::min({(until-from-.8)/8.3,(tall-1.5)/12.7,.95});
                put(Hang::Painting,(from+until)*.5,.9,size,dice.Of(0,5));
                continue;
            }
            // Ivy over everything now and then, more often on the shady backs of narrow streets.
            const bool green=dice.Next()<.13; int last=-1;
            for(int storey=0;storey<=l.storeys;storey++) {
                const double low=storey?Shop+(storey-1)*Storey:0.;
                runs(low,storey?low+Storey:Shop,[&](double a,double b) {
                    const double wide=b-a; if(wide<1.55) return;
                    const int count=std::max(1,int((wide+.25)/2.55)); const double each=wide/count;
                    for(int k=0;k<count;k++) {
                        const double u=a+each*(k+.5); const int i=std::clamp(int((u-.35)/Step+.5),0,many-1);
                        // Bare plaster belongs to it too: now and then nothing, but never two next to each other.
                        if(last!=0 && !green && dice.Next()<.12) { last=0; continue; }
                        int what=0;
                        if(!storey) {
                            const double g=foot[size_t(i)];      // where the ground lies against this wall
                            if(g<-1.3) { put(green?Hang::Ivy:Hang::Window,u,green?0.:.2,1.,green?0:dice.Of(1,2)); last=1; continue; }
                            const bool paved=Clear(plan,cx-ox*u+wx*.6,cy-oy*u+wy*.6,4.)<0.;
                            what=green?4:dice.Of(1,5); if(what==5 && !paved) what=3; if(what==4 && !green && dice.Next()<.6) what=1;
                            if(what==last) what=what%3+1;
                            // On the pavement, or on the grass: it stands on what is there.
                            put(Hang::Foot,u,std::max(g,-1.3),1.,what); last=what; continue;
                        }
                        if(green && dice.Next()<.75) { put(Hang::Ivy,u,low,1.,0); last=8; continue; }
                        // Old advertising takes two storeys, where they are both free.
                        if(l.storeys>=2 && storey==1 && each>2.2 && dice.Next()<.10 && top[size_t(i)]<low+.25) { put(Hang::Painted,u,low+.35,.95,dice.Of(1,8)); last=11; continue; }
                        static constexpr int Weight[]={0,24,14,14,7,10,9,8,3,6,10};
                        const int all=[&] { int s=0; for(int q=1;q<=10;q++) s+=q==6 && plan.kind==Kind::New?2:Weight[q]; return s; }();
                        for(int turn=0;turn<3;turn++) { int pick=dice.Of(0,all-1); for(what=1;what<10;what++) { const int w=what==6 && plan.kind==Kind::New?2:Weight[what]; if(pick<w) break; pick-=w; } if(what!=last) break; }
                        // A balcony needs air before it.
                        if(what==3 || what==6) { const double x=cx-ox*u+wx*2.4,y=cy-oy*u+wy*2.4; if(around.Covered(x,y,int(n))>l.z+low-1.) what=1; }
                        put(Hang::Window,u,low,1.,what); last=what;
                    }
                });
            }
        }
    }
    return out;
}
}

const std::vector<Dressing>& Walls(int town)
{
    static std::vector<std::vector<Dressing>> all(static_cast<size_t>(Towns()));
    static std::vector<std::once_flag> once(static_cast<size_t>(Towns()));
    const size_t k=size_t(std::clamp(town,0,Towns()-1));
    std::call_once(once[k],[k] { all[k]=Make(int(k)); });
    return all[k];
}
}
