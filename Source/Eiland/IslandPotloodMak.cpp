// The magic pencil for a small hand (Hand::easy, the way he has it in the game). One button draws and letting go is
// done. It goes where he points and not half a kilometre further; it bites its own tail and is a round; whoever scribbles gets a
// neat round or the clean part of it; a lift is a cable straight from here to there; drawing over an old one takes its place; and
// what was made or rubbed out last comes back with one press.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"
#include <algorithm>

namespace island
{
namespace pen
{
namespace
{
constexpr double Grain=3.;                                    // his stroke, a point every so many metres as seen from above
struct Spot { double x,y,z; size_t raw; };                   // raw: up to this point of his hand
std::vector<Spot> Paced(const std::vector<Raw>& hand,size_t from)
{
    std::vector<Spot> way; if(from>=hand.size()) return way;
    way.push_back({hand[from].x,hand[from].y,hand[from].z,from});
    for(size_t i=from+1;i<hand.size();i++) {
        const Raw& r=hand[i];
        for(int k=0;k<200;k++) {
            const Spot& s=way.back(); const double dx=r.x-s.x,dy=r.y-s.y,d=std::hypot(dx,dy); if(d<Grain) break;
            const double t=Grain/d; way.push_back({s.x+dx*t,s.y+dy*t,s.z+(r.z-s.z)*t,i});
        }
    }
    return way;
}
// How far round it went up to every point: to the left is more.
std::vector<double> Wound(const std::vector<Spot>& way)
{
    std::vector<double> all(way.size(),0.);
    for(size_t i=2;i<way.size();i++) {
        const double ax=way[i-1].x-way[i-2].x,ay=way[i-1].y-way[i-2].y,bx=way[i].x-way[i-1].x,by=way[i].y-way[i-1].y;
        all[i]=all[i-1]+std::atan2(ax*by-ay*bx,ax*bx+ay*by);
    }
    return all;
}
// So near is on it: as wide as the thing itself.
double Breadth(Sort sort) { return std::max(7.,2.*Of(sort).half+3.); }
// The first point that lies on what he drew before, and how many of them do.
int Again(const std::vector<Spot>& way,size_t& first,double near)
{
    int many=0; first=way.size();
    for(size_t i=12;i<way.size();i++) for(size_t j=0;j+12<=i;j++) if(std::hypot(way[i].x-way[j].x,way[i].y-way[j].y)<near && std::abs(way[i].z-way[j].z)<6.) { if(!many) first=i; many++; break; }
    return many;
}
constexpr double Whole=6.283185307179586;
double Sea(double x,double y) { return std::max(0.,Surface(x,y)); }
}

bool Pencil::Enough()
{
    std::vector<Raw> hand=desk->laid; hand.insert(hand.end(),desk->live.hand.begin(),desk->live.hand.end());
    if(hand.size()<3) return false;
    const size_t from=std::min(size_t(desk->cut),hand.size()-1);
    const std::vector<Spot> way=Paced(hand,from); const double long_=Grain*double(way.size()-1);
    if(long_>=EasyStroke) return true;
    const Raw &a=hand.front(),&b=hand.back(); double total=long_; for(size_t i=1;i<=from;i++) total+=std::hypot(hand[i].x-hand[i-1].x,hand[i].y-hand[i-1].y);
    if(total>=EasyWhole) return true;
    if(Of(sort).cars && sort!=Sort::Zip && long_>24. && total>78. && std::hypot(a.x-b.x,a.y-b.y)<11. && std::abs(a.z-b.z)<14.) return true;      // it is a round
    if(way.size()<14) return false;
    // Water does not climb over itself: where a river meets itself it is done. Rails may cross, but not again and again.
    size_t first=0;
    return std::abs(Wound(way).back())>Whole*1.3 || Again(way,first,Breadth(sort))*Grain>(sort==Sort::River?4.:45.);
}

// Four metres of rails are no coaster, and ten metres of cable no lift. A small stroke keeps its shape and grows from where he began.
void Pencil::Ample(Sort what,std::vector<Raw>& hand)
{
    if(!Of(what).cars || hand.size()<2) return;
    double long_=0.; for(size_t k=1;k<hand.size();k++) long_+=std::hypot(hand[k].x-hand[k-1].x,hand[k].y-hand[k-1].y);
    const double least=what==Sort::Zip?44.:32.; if(long_<3. || long_>=least) return;
    const Raw a=hand.front(); const double more=std::min(least/long_,what==Sort::Zip?12.:5.);
    for(Raw& r:hand) { const double x=std::clamp(a.x+(r.x-a.x)*more,60.-world::TurnX,world::TurnX-60.),y=std::clamp(a.y+(r.y-a.y)*more,60.-world::TurnY,world::TurnY-60.); r.z+=Sea(x,y)-Sea(r.x,r.y); r.x=x; r.y=y; }
}

bool Pencil::Neat(const Game& g,std::vector<Raw>& hand)
{
    if(hand.size()<4 || !Of(sort).cars) return false;
    const size_t from=std::min(size_t(desk->cut),hand.size()-1);
    const std::vector<Spot> way=Paced(hand,from); const std::vector<double> wound=Wound(way);
    if(way.size()<10) return false;
    size_t first=0; const int again=Again(way,first,Breadth(sort)); const bool meets=sort==Sort::River && again>1;
    // No scribble: that is how he wants it. Unless it is a round so small that nothing could ride it.
    const bool tight=!from && std::hypot(way.front().x-way.back().x,way.front().y-way.back().y)<18. && std::abs(wound.back())>Whole*.62 && Grain*double(way.size()-1)<Whole*Of(sort).radius*1.5;
    if(std::abs(wound.back())<Whole*1.15 && again*Grain<33. && !tight && !meets) return false;
    if(!from) {
        // The largest round he made in there, once about: that is what he meant.
        std::vector<double> area(way.size(),0.); for(size_t i=1;i<way.size();i++) area[i]=area[i-1]+(way[i-1].x-way[0].x)*(way[i].y-way[0].y)-(way[i].x-way[0].x)*(way[i-1].y-way[0].y);
        double most=0.; size_t i0=0,i1=0;
        for(size_t i=0;i<way.size();i++) for(size_t j=i+12;j<way.size();j++) {
            if(std::hypot(way[i].x-way[j].x,way[i].y-way[j].y)>(meets?Breadth(sort)+2.:9.) || std::abs(way[i].z-way[j].z)>14.) continue;
            const double turn=std::abs(wound[j]-wound[i])/Whole; if(turn<.6 || turn>1.35) continue;
            const double close=(way[j].x-way[0].x)*(way[i].y-way[0].y)-(way[i].x-way[0].x)*(way[j].y-way[0].y),in=std::abs(area[j]-area[i]+close)*.5,round=in*2.*Whole/std::pow(Grain*double(j-i)+9.,2.);
            if(round>.28 && in>most) { most=in; i0=i; i1=j; }
        }
        if(most<=0. && tight) { most=1.; i0=0; i1=way.size()-1; }              // its ends did not quite meet
        if(most>0.) {
            std::vector<Raw> ring; double cx=0.,cy=0.; for(size_t i=i0;i<=i1;i++) { cx+=way[i].x; cy+=way[i].y; } cx/=double(i1-i0+1); cy/=double(i1-i0+1);
            // A small one is drawn larger, or nothing could ride round it.
            const double big=std::clamp(std::max(90.,Whole*Of(sort).radius*1.5)/(Grain*double(i1-i0)),1.,2.6);
            // And the smaller it is the more it looks like a real circle: there is no room for corners.
            const double long_=Grain*double(i1-i0)*big,least=Whole*Of(sort).radius,mean=long_/Whole,true_=std::clamp(1.-(long_/least-1.4)/1.6,0.,.75),begin=std::atan2(way[i0].y-cy,way[i0].x-cx),about=wound[i1]>wound[i0]?1.:-1.;
            for(size_t i=i0;i<=i1;i++) {
                const double a=begin+about*Whole*double(i-i0)/double(i1-i0),ox=cx+(way[i].x-cx)*big,oy=cy+(way[i].y-cy)*big,x=ox+(cx+mean*std::cos(a)-ox)*true_,y=oy+(cy+mean*std::sin(a)-oy)*true_;
                ring.push_back({x,y,way[i].z+Sea(x,y)-Sea(way[i].x,way[i].y)});
            }
            // From end to end without a step.
            const Raw e=ring.back(); const double dx=ring[0].x-e.x,dy=ring[0].y-e.y,dz=ring[0].z-e.z; const size_t n=ring.size();
            for(size_t k=0;k<n;k++) { const double t=double(k)/double(n-1)*.8; ring[k].x+=dx*t; ring[k].y+=dy*t; ring[k].z+=dz*t; }
            // On a slope with a road across it: high enough there, and gently towards it, for a small round has no length to climb in.
            const Spec& s=Of(sort); const double gentle=std::min(s.up,.7)*.6,all=Grain*double(n)*big; std::vector<double> need(n,-1.e9);
            for(size_t k=0;k<n;k++) { const double z=std::max(ring[k].z,Sea(ring[k].x,ring[k].y)+s.clear+s.heart); if(const double low=desk->world.Ask(g,s,ring[k].x,ring[k].y,z,false,0,0).built;low>-1.e3) need[k]=low+.3; }
            for(size_t k=0;k<n;k++) for(size_t j=0;j<n;j++) if(need[j]>-1.e3) { const double d=all*double(k>j?k-j:j-k)/double(n); ring[k].z=std::max(ring[k].z,need[j]-gentle*std::min(d,all-d)); }
            // The last metres are left to the line itself: it needs room to come back to its beginning without a kink.
            for(double gone=0.;ring.size()>8 && gone<11.;) { gone+=std::hypot(ring.back().x-ring[ring.size()-2].x,ring.back().y-ring[ring.size()-2].y); ring.pop_back(); }
            hand.swap(ring); return true;
        }
    }
    // Scratching to and fro: what he did before it lay on itself.
    if(!tight && first<way.size() && first>11) {
        size_t to=first-6; double far=0.;
        for(size_t i=0;i<first;i++) if(const double d=std::hypot(way[i].x-way[0].x,way[i].y-way[0].y);d>far) { far=d; to=i; }
        if(far>24. || from) { const Spot e=way[to]; hand.resize(std::max<size_t>(from+1,e.raw)); hand.push_back({e.x,e.y,e.z}); }
    }
    return false;
}

void Pencil::Taut(Game& g,double x,double y,double z)
{
    const int i=Index(desk->mine); Line& l=lines[size_t(i)];
    if(desk->live.hand.size()>1 && std::hypot(std::hypot(x-desk->lastX,y-desk->lastY),z-desk->lastZ)<.8) return;
    const Raw a=desk->live.hand.front();
    desk->live.from=Weaver::State{}; desk->live.hand={a,{x,y,z}}; desk->lastX=x; desk->lastY=y; desk->lastZ=z; desk->drawn=std::hypot(x-a.x,y-a.y);
    l.firm=0; desk->live.Weave(g,*this,l,true); Run(l); ++l.stamp;
}

void Pencil::Over(Game& g,int id)
{
    const int at=Index(id); if(at<0 || desk->jobs.empty() || desk->jobs.back().id!=id) return;
    const Job& job=desk->jobs.back(); const Sort what=job.made.sort; const std::vector<Raw>& hand=job.made.hand;
    std::vector<Spot> mine=Paced(hand,0); if(mine.size()<4) return;
    double x0=1.e9,x1=-1.e9,y0=1.e9,y1=-1.e9; for(const Spot& s:mine) { x0=std::min(x0,s.x-8.); x1=std::max(x1,s.x+8.); y0=std::min(y0,s.y-8.); y1=std::max(y1,s.y+8.); }
    std::vector<int> gone; int same=-1;
    for(const Line& o:lines) {
        if(o.id==id || o.open || o.owner || o.both || o.sort!=what || on==o.id || o.nodes.size()<9 || o.x1<x0 || o.x0>x1 || o.y1<y0 || o.y0>y1) continue;
        if(what==Sort::Zip) {
            const Node &p=o.nodes.front(),&q=o.nodes.back(); const Spot &a=mine.front(),&b=mine.back(); const auto off=[](const Node& n,const Spot& s) { return std::hypot(n.x-s.x,n.y-s.y); };
            if((off(p,a)<16. && off(q,b)<16.) || (off(p,b)<16. && off(q,a)<16.)) gone.push_back(o.id);
            continue;
        }
        const auto on_=[&](double x,double y,double z) { for(size_t k=0;k<o.nodes.size();k+=2) if(const Node& n=o.nodes[k];std::hypot(n.x-x,n.y-y)<8. && std::abs(n.z-z)<10.) return true; return false; };
        int his=0,all=0; for(const Spot& s:mine) his+=on_(s.x,s.y,s.z);
        if(!his) continue;
        int under=0; for(size_t k=0;k<o.nodes.size();k+=4) { all++; for(const Spot& s:mine) if(std::hypot(o.nodes[k].x-s.x,o.nodes[k].y-s.y)<8. && std::abs(o.nodes[k].z-s.z)<10.) { under++; break; } }
        if(under*100>=all*65) gone.push_back(o.id);
        else if(his*100>=int(mine.size())*85) same=o.id;
    }
    if(gone.empty() && same<0) return;
    if(gone.empty()) {
        // It lies on a longer one of the same sort and adds nothing: that one shines, and there is no second one through it.
        const Line& o=*Find(same); const Node& d=o.nodes[o.nodes.size()/2]; Tell(Did::Same,mine.back().x,mine.back().y,mine.back().z+1.,o.id); (void)d;
        { char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(lines[size_t(at)].key)); Word(bit); }
        if(!desk->strokes.empty() && desk->strokes.back().id==id) return;         // it went on with something: then it stays
        Erase(g,Index(id)); desk->last=same; desk->fresh=false;
        return;
    }
    if(desk->strokes.empty() || desk->strokes.back().id!=id) desk->strokes.push_back({id,{}});
    for(int each:gone) {
        const Line& o=*Find(each);
        desk->strokes.back().were.push_back({o.hand,o.sort,o.look,o.closed,0,false,o.id});
        { char bit[24]; std::snprintf(bit,sizeof bit,"R %x",unsigned(o.key)); Word(bit); }
        Erase(g,Index(each));
    }
    ++edits;
}

void Pencil::Gum(Game& g,double dt)
{
    if(dt<=0.) { desk->sweep=0; desk->rubbing=0.; return; }
    desk->rubbing-=dt;
    const int i=aimed<0?-1:Index(aimed);
    if(i<0 || desk->rubbing>0. || on==aimed) return;
    if(!desk->sweep) desk->sweep=++desk->rubs;               // what goes in one sweep comes back in one press
    Rub(g,i); desk->rubbing=.28; aimed=-1;
}

void Pencil::Undo(Game& g)
{
    if(const int i=Index(desk->last);desk->fresh && i>=0) { if(!Unstroke(g,desk->last)) Rub(g,i); return; }
    // What he rubbed out in the last two minutes, the last first. Never anything else: hammering on this button can only bring back.
    while(!desk->rubbed.empty() && desk->rubbed.front().when<g.time-120.) desk->rubbed.erase(desk->rubbed.begin());
    Back(g);
}
}
}
