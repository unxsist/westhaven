// The picture while he rides on his own line. It climbs, dives and rolls as the train does, but in an ordinary bend the horizon
// leans over less than the rails, and every little wobble of his hand is left out of it. See IslandPotloodLijn.h.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"

namespace island
{
namespace pen
{
void View::Step(const Pencil& p,double dx,double dy,int wheel,double dt,bool fresh)
{
    const Line* l=p.Riding();
    if(!l || l->nodes.size()<4) return;
    struct V { double x,y,z; };
    const auto unit=[](V v) { const double n=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); return n<1e-9?V{1.,0.,0.}:V{v.x/n,v.y/n,v.z/n}; };
    const auto cross=[](V a,V b) { return V{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; };
    const auto soft=[](double a,double b,double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3.-2.*t); };
    if(fresh) { lookX=lookY=0.; still=9.; calm=0.; near=own?1.:0.; }
    if(dx!=0. || dy!=0.) still=0.; else still+=dt;
    lookX=std::clamp(lookX+dx,-2.7,2.7); lookY=std::clamp(lookY+dy,-.9,.8);
    // He let go of the mouse: after a while it looks ahead again, without any hurry.
    if(still>1.8) { const double k=1.-std::exp(-dt*1.6*soft(1.8,3.2,still)); lookX-=lookX*k; lookY-=lookY*k; }
    if(wheel) { zoom=std::clamp(zoom*std::pow(.88,double(wheel)),.72,2.4); own=zoom<.76; }
    near+=((own?1.:0.)-near)*(1.-std::exp(-dt*5.));
    const Spec& s=Of(l->sort);
    const double here=l->train.s-.25;
    // Behind the front row. On the slide it looks over the boat behind him; under the cable nothing is in the way.
    const double off=(Watery(l->sort)?4.5:l->sort==Sort::Zip?4.2:l->sort==Sort::Rainbow?4.6:2.7)*zoom,high=(Watery(l->sort)?2.25:l->sort==Sort::Rainbow?2.4:l->sort==Sort::Zip?1.5:1.05)+.5*(zoom-1.);
    const double back=off*(1.-near)-.12*near,rise=high*(1.-near)+(s.heart>0.?.42:1.5)*near;
    // A handful of metres together: the line is his own, with all the little bumps of his hand.
    V eye{0.,0.,0.},aim{0.,0.,0.},over{0.,0.,0.};
    for(int i=-2;i<=2;i++) {
        const double w=i==0?.34:std::abs(i)==1?.22:.11; const Node q=At(*l,here-back+i*.9*(1.-.7*near));
        eye.x+=w*(q.x+q.ux*rise); eye.y+=w*(q.y+q.uy*rise); eye.z+=w*(q.z+q.uz*rise);
        const Node u=At(*l,here-.8+i*1.4); over.x+=w*u.ux; over.y+=w*u.uy; over.z+=w*u.uz;
    }
    double turned=0.,steep=0.;
    for(int i=0;i<=5;i++) { const double w=i==0||i==5?.1:.2; const Node a=At(*l,here+3.+i*2.2); aim.x+=w*(a.x+a.ux*.3); aim.y+=w*(a.y+a.uy*.3); aim.z+=w*(a.z+a.uz*.3); }
    for(int i=-4;i<=4;i++) { const Node q=At(*l,here+i*3.5); turned+=(1.-soft(.2,.62,q.nz))*(1.-std::abs(i)*.2)/5.; }
    for(int i=0;i<9;i++) steep+=At(*l,here+i*2.5-4.).fz/9.;
    V way=unit({aim.x-eye.x,aim.y-eye.y,aim.z-eye.z}); over=unit(over);
    const double share=std::max(.55+.45*soft(0.,.35,turned),near*.8);
    const V flat=unit(cross(way,cross({0.,0.,1.},way)));
    // Up a steep hill there is only sky ahead: it comes up beside him and looks past him, over the island.
    const double wish=soft(.42,.7,steep)*(1.-soft(0.,.2,turned))*(1.-near)*soft(.5,3.,l->train.clock+(l->train.phase==Train::Goes?0.:-9.));
    if(calm<.02 || fresh) { const Node m=At(*l,here+40.); side=(m.x-eye.x)*-way.y+(m.y-eye.y)*way.x>0.?1.:-1.; }
    calm+=(wish-calm)*(1.-std::exp(-dt*1.5));
    if(calm>.001) {
        const Node m=At(*l,here); const double run=std::max(.02,std::hypot(m.fx,m.fy)),hx=m.fx/run,hy=m.fy/run;
        const V past=unit({hx*.84-hy*.54*side,hy*.84+hx*.54*side,.02});
        eye.x+=(m.ux*.9+hy*side*.9)*calm; eye.y+=(m.uy*.9-hx*side*.9)*calm; eye.z+=m.uz*.9*calm;
        way=unit({way.x+(past.x-way.x)*calm,way.y+(past.y-way.y)*calm,way.z+(past.z-way.z)*calm});
    }
    const double k=share*(1.-calm);
    V up=unit({flat.x+(over.x-flat.x)*k,flat.y+(over.y-flat.y)*k,flat.z+(over.z-flat.z)*k});
    fov=78.+11.*soft(9.,28.,l->train.v)+4.*near;
    V right=unit(cross(up,way)); up=cross(way,right);
    const auto turn=[&](V v,const V& a,double by) { const double c=std::cos(by),sa=std::sin(by),d=(v.x*a.x+v.y*a.y+v.z*a.z)*(1.-c); const V w=cross(a,v); return V{v.x*c+w.x*sa+a.x*d,v.y*c+w.y*sa+a.y*d,v.z*c+w.z*sa+a.z*d}; };
    way=turn(way,up,lookX); right=cross(up,way);
    way=turn(way,right,-lookY); up=cross(way,right);
    x=eye.x; y=eye.y; z=eye.z;
    yaw=std::atan2(way.y,way.x); pitch=std::asin(std::clamp(way.z,-1.,1.));
    const V beside{-std::sin(yaw),std::cos(yaw),0.},above=cross(way,beside);
    roll=std::atan2(up.x*beside.x+up.y*beside.y+up.z*beside.z,up.x*above.x+up.y*above.y+up.z*above.z);
}
}
}
