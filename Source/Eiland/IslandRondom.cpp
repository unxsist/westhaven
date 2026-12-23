// What the land tells his ears: see IslandRondom.h.
#include "IslandRondom.h"
#include <algorithm>
#include <cmath>

namespace gehoor
{
namespace
{
constexpr double Turn=6.28318530717959;
double Clamp(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Share(double v,double a,double b) { return Clamp((v-a)/(b-a),0.,1.); }
}

// One direction: how high the land rises there, how it falls, and where it meets the water.
void Rondom::Look(int k,double x,double y,double z,double here)
{
    const double a=Turn*k/Rays, cx=std::cos(a), cy=std::sin(a);
    Ray r; double before=here, was=0., open=0.; const bool wet=here<0.;
    for(double d:Far) {
        const double h=Ask(x+cx*d,y+cy*d), rise=(h-z)/d, steep=(h-before)/(d-was);
        if(d<200. && rise>r.rise) { r.rise=rise; r.at=d; }
        if(d>40. && steep>r.steep && rise>.2) { r.steep=steep; r.steepAt=.5*(d+was); }
        if(d>90. && d<200.) r.fall=std::max(r.fall,(here-h)/d);
        // The water's edge lies between two spots: about where the slope between them comes through zero.
        if(r.shore>1.e8 && (h<0.)!=(before<0.)) r.shore=was+(d-was)*Clamp(before/(before-h),0.,1.);
        if(h<0.) open+=d-was;
        before=h; was=d;
    }
    // Does the water go on after that? Two spots further out are enough to tell a harbour from the sea.
    if(before<0.) { if(Ask(x+cx*620.,y+cy*620.)<0.) { open+=320.; if(Ask(x+cx*1250.,y+cy*1250.)<0.) open+=630.; } }
    r.reach=wet || r.shore<1.e8?open:0.;
    if(kinds) { constexpr double Spots[]={26.,95.,300.}; for(size_t n=0;n<3;n++) r.land[n]=kinds(x+cx*Spots[n],y+cy*Spots[n]); }
    rays[size_t(k)]=r;
}

void Rondom::Judge(double x,double y,double here)
{
    aim=Lie();
    aim.afloat=here<0.;
    double falls=0., tall=0.;
    int near=0;
    for(int k=0;k<Rays;k++) {
        const Ray& r=rays[size_t(k)];
        falls+=Share(r.fall,.1,.34)/Rays;
        if(r.shore<rays[size_t(near)].shore) near=k;
        const double s=Share(r.steep,.5,1.1)*Share(r.rise,.2,.5)*(r.steepAt>40.?1.:0.);
        if(s>tall) { tall=s; aim.wall=r.steepAt; }
        if(k<Rays/2) {
            const Ray& o=rays[size_t(k+Rays/2)];
            const double g=Share(std::min(r.rise,o.rise),.36,.9);
            if(g>aim.gorge) aim.gorge=g;
        }
    }
    aim.face=tall;
    aim.top=Share(falls,.5,.88)*Share(here,25.,80.);
    if(aim.gorge>.1) { double d=0., n=0.; for(const Ray& r:rays) if(r.rise>.36) { d+=r.at; n+=1.; } if(n>0.) aim.wall=std::min(aim.gorge>aim.face?300.:aim.wall,std::max(18.,d/n)); }
    const Ray& w=rays[size_t(near)];
    if(w.shore<1.e8) {
        // Exactly where: halve the piece in which the land meets the water a few times, and look how high the land stands beside it.
        const double a=Turn*near/Rays, cx=std::cos(a), cy=std::sin(a);
        double in=0., out=0., last=0.; for(double d:Far) { if(d>=w.shore) { out=d; break; } last=d; } in=last;
        for(int n=0;n<5;n++) { const double m=.5*(in+out); if((Ask(x+cx*m,y+cy*m)<0.)==aim.afloat) in=m; else out=m; }
        aim.water=.5*(in+out); aim.sideX=cx; aim.sideY=cy;
        // Five metres in: a beach is low there, a quay as high as a man. Sixteen metres in only a rocky coast is really high.
        const double in5=aim.afloat?aim.water+5.:aim.water-5., in16=aim.afloat?aim.water+16.:aim.water-16.;
        aim.edge=std::max({0.,Ask(x+cx*in5,y+cy*in5),.5*Ask(x+cx*in16,y+cy*in16)});
    }
    // How far the water reaches: over all looks at it on the side where it is, the narrow ones as well. A fjord is long, but not wide.
    double sum=0., looks=0.;
    for(int k=0;k<Rays;k++) if(aim.afloat || (rays[size_t(k)].reach>0. && std::cos(Turn*(k-near)/Rays)>.3)) { sum+=rays[size_t(k)].reach; looks+=1.; }
    if(looks>0.) aim.wide=sum/looks;
    if(kinds) {
        const auto add=[&](const Kinds& k,double much) {
            aim.country[size_t(std::clamp(k.first,0,23))]+=float(much*(1.-k.share)); aim.country[size_t(std::clamp(k.second,0,23))]+=float(much*k.share); };
        constexpr double Much[]={.9,.7,.4};
        add(kinds(x,y),1./3.);
        for(const Ray& r:rays) for(size_t n=0;n<3;n++) add(r.land[n],Much[n]/3./Rays);
    }
}

void Rondom::Feel(double x,double y,double z,double dt)
{
    if(!ground || dt<=0.) return;
    const double here=Ask(x,y);
    const bool jump=std::hypot(x-lastX,y-lastY)>180.;         // set down somewhere else: look all round at once
    if(jump) { for(int k=0;k<Rays;k++) Look(k,x,y,z+1.6,here); Judge(x,y,here); now=aim; turn=0; lastX=x; lastY=y; return; }
    lastX=x; lastY=y;
    // One direction every other frame, all sixteen in half a second; not next to each other, so that a quick turn of the road is noticed.
    if(++turn%2==0) { const int k=turn/2%Rays*7%Rays; Look(k,x,y,z+1.6,here); if(k==0) Judge(x,y,here); }
    const double k=1.-std::exp(-dt*2.2);
    const auto glide=[&](double& a,double b) { a+=(b-a)*k; };
    glide(now.top,aim.top); glide(now.gorge,aim.gorge); glide(now.face,aim.face); glide(now.edge,aim.edge); glide(now.wide,aim.wide); glide(now.sideX,aim.sideX); glide(now.sideY,aim.sideY);
    for(size_t n=0;n<now.country.size();n++) now.country[n]+=float((aim.country[n]-now.country[n])*k);
    now.wall=aim.wall; now.afloat=aim.afloat;
    if(aim.water>1.e8 || now.water>1.e8) now.water=aim.water; else glide(now.water,aim.water);
}
}
