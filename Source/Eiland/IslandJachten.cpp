// The marina (IslandJachten.h): the sails he hoists, the little boats that follow him like ducklings, and the duck that goes through the wash.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.14159265358979;
double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Turned(double a) { return std::remainder(a,2.*PI_); }
double Part(double at,double from,double to) { return std::clamp((at-from)/(to-from),0.,1.); }
constexpr double First=9.,Next=5.4,Brisk=9.5;                                         // the first little boat sails this far behind, the others this far behind each other; how fast they can
}

Jachten::Jachten()
{
    teacher=Taught(0.);
    for(int k=0;k<Little;k++) { const Body b=Taught(-(First+k*Next)/2.); little[size_t(k)]={b.at.x,b.at.y,b.yaw,2.}; }
}

// ------------------------------------------------------------------ what stands there
const std::vector<Jachten::Guest>& Jachten::Guests()
{
    static const std::vector<Guest> all=[] {
        std::vector<Guest> a; const double north=JettyY(0),south=JettyY(2);
        for(int k=0;k<9;k++) { const int s=k%2?1:-1; a.push_back({Hull::Cruiser,1314.+k*15.,north+s*(JettyHalf+6.1),s*PI_*.5,k%6}); }
        for(int k=0;k<3;k++) a.push_back({Hull::House,1322.+k*42.,south+JettyHalf+2.75,0.,k});                       // the door looks north, to the jetty
        for(int k=0;k<8;k++) a.push_back({Hull::Sloop,1313.+k*16.,south-JettyHalf-3.65,-PI_*.5,k%6});
        return a;
    }();
    return all;
}
std::vector<Jachten::V> Jachten::Slide()
{
    std::vector<V> line; constexpr int N=60; constexpr double Bend=.9; const auto A=[](double t) { return -PI_*.5+2.*PI_*2.25*std::min(1.,t/Bend); };
    double ex=0.,ey=0.,at=0.;
    for(int i=0;i<=N;i++) {
        const double t=double(i)/N,a=A(t),r=3.65+.35*t; V p{r*std::cos(a),r*std::sin(a),11.1-10.4*t};
        if(t<=Bend) { ex=p.x; ey=p.y; at=t; } else { p.x=ex-std::sin(a)*(t-at)*44.; p.y=ey+std::cos(a)*(t-at)*44.; }
        line.push_back({TowerX+p.x,TowerY+p.y,Quay+p.z});
    }
    return line;
}
void Jachten::Stand(Game& g)
{
    const auto Deck=[&](double x,double y,double hx,double hy,double top,double thick) { g.walls.push_back({x,y,hx,hy,top,top-thick,true}); };
    const auto Wall=[&](double x,double y,double hx,double hy,double top,double low) { g.walls.push_back({x,y,hx,hy,top,low}); };
    // The quay, open where the landing of the duck goes down; the three jetties with their ways down to them, and the narrow ones between the boats.
    Deck(QuayX+14.,271.,14.,120.,Quay,9.);
    for(int k=0;k<3;k++) {
        const double y=JettyY(k); Deck((JettyX0+JettyX1)*.5,y,(JettyX1-JettyX0)*.5,JettyHalf,JettyZ,.5); g.stairs.push_back({JettyX1-1.,y,JettyZ,QuayX+.05,y,Quay+.02,1.55});
        for(double s:{-1.,1.}) for(double u:{-1.,0.,1.}) Wall(JettyX1+1.5+u*1.7,y+s*1.66,.85,.06,JettyZ+1.95+u*.62,JettyZ-.6+u*.6);
        Wall(JettyX0+1.,y,.55,.55,JettyZ+3.9,-1.);
    }
    for(int i=0;i<Yachts;i++) {
        const Berth b=Lies(i); const double s=b.side; Deck(b.x+2.95,Y+s*(JettyHalf+5.1),.62,5.05,JettyZ-.1,.35);
        Deck(b.x,b.y-s*.2,1.42,4.8,1.02,1.7); Deck(b.x,b.y+s*.6,.86,2.1,1.56,.6); Wall(b.x,b.y+s*.9,.10,.10,14.,1.);                  // hull, house, mast
        Wall(b.x,b.y-s*3.75,.10,.10,1.86,1.);
    }
    for(const Guest& a:Guests()) {
        const double s=std::sin(a.yaw)>=0.?1.:-1.;
        if(a.what==Hull::Cruiser) { Deck(a.x+2.75,JettyY(0)+s*(JettyHalf+5.1),.62,5.05,JettyZ-.1,.35); Deck(a.x,a.y-s*.2,1.36,4.3,1.12,1.8); Deck(a.x,a.y+s*.3,.95,2.1,2.1,1.1); }
        else if(a.what==Hull::Sloop) { Deck(a.x,a.y,.85,2.5,.46,1.); }
        else { Deck(a.x,a.y,6.5,2.3,.84,1.4); Deck(a.x-.15,a.y,5.1,2.05,3.51,2.7); }
    }
    // The way of the lift over the water, the landing between, its stairs, the wash.
    for(double s:{-1.,1.}) { Deck(QuayX-7.6,DuckY+s*5.2,7.9,.30,Quay,.56); Wall(QuayX-15.6,DuckY+s*5.2,.16,.34,Quay+.42,Quay-.6); }
    Deck(QuayX-5.6,DuckY+2.9,5.2,.95,.62,.34); g.stairs.push_back({QuayX-4.4,DuckY+2.9,.62,QuayX+.35,DuckY+2.9,Quay,.8});
    for(double s:{-1.,1.}) { Wall(BrushX,DuckY+s*3.65,1.02,.40,Quay+6.6,Quay-.2); Wall(BrushX,DuckY+s*4.95,.66,.66,Quay+2.4,Quay-.2); Wall(PaintX,DuckY+s*3.7,2.3,.25,Quay+5.9,Quay-.2); }
    Wall(DryX+8.,DuckY,1.3,1.3,Quay+4.9,Quay-.2); Wall(ButtonX,ButtonY+.75,.6,.38,Quay+.92,Quay-.2);
    // The gate, the tower with its lift and its slide, the shops.
    for(double s:{-1.,1.}) Wall(QuayX+2.5,Y+s*2.6,.30,.30,Quay+5.4,Quay-.2);
    Deck(TowerX,TowerY,2.35,2.35,Balcony,11.3); Deck(TowerX,TowerY,3.45,2.6,Balcony,.18); Deck(TowerX,TowerY,2.6,3.45,Balcony,.18); Wall(TowerX,TowerY,1.75,1.75,Balcony+2.5,Balcony);
    for(double s:{-1.,1.}) { Wall(TowerX-3.5,TowerY+s*1.1,.06,1.1,Balcony+1.05,Balcony-.2); Wall(TowerX+3.5,TowerY+s*1.1,.06,1.1,Balcony+1.05,Balcony-.2); Wall(TowerX+s*1.7,TowerY+3.5,.75,.06,Balcony+1.05,Balcony-.2); Wall(TowerX+s*1.8,TowerY-3.5,.8,.06,Balcony+1.05,Balcony-.2); Wall(TowerX+s*.98,TowerY+4.3,.06,.8,Balcony+1.05,Balcony-.2); }
    Deck(TowerX,TowerY+4.2,.95,.85,Balcony,.14);                                                               // from the lift over the slide to the balcony
    Deck(TowerX,LiftY,.95,.95,Balcony,.14); Wall(TowerX,LiftY+1.02,1.0,.05,Balcony+1.05,Balcony-.1); for(double s:{-1.,1.}) Wall(TowerX+s*1.02,LiftY,.05,.92,Balcony+1.05,Balcony-.1);      // and he steps out of it onto something
    for(double s:{-1.,1.}) for(double e:{-1.,1.}) Wall(TowerX+s*3.05,TowerY+e*3.05,.45,.06,Balcony+1.05,Balcony-.2);
    { Chute c; c.id="havenlift"; c.line={{TowerX,LiftY,Quay},{TowerX,LiftY,Balcony}}; c.far={0.,Balcony-Quay}; c.speed=3.6; c.lift=true; g.chutes.push_back(std::move(c)); }
    { Chute c; c.id="havenglijbaan"; double far_=0.; V was{}; for(const V& p:Slide()) { if(!c.line.empty()) far_+=std::sqrt((p.x-was.x)*(p.x-was.x)+(p.y-was.y)*(p.y-was.y)+(p.z-was.z)*(p.z-was.z)); c.line.push_back({p.x,p.y,p.z}); c.far.push_back(far_); was=p; } c.speed=7.5; c.lift=false; g.chutes.push_back(std::move(c)); }
    Wall(ShopsX+4.,ShopsY,4.05,12.,Quay+6.2,Quay-.2);
}

// ------------------------------------------------------------------ the sails
void Jachten::Haul(int yacht,bool up,int who)
{
    Sail& s=sails[size_t(yacht)]; const Berth b=Lies(yacht); const V at{b.x,b.y,2.4};
    // Two at one rope: the big balloon sail blows open in front.
    if(up && s.up && s.by>=0 && who!=s.by && s.since<6. && !s.two) { s.two=true; Tell(Say::Pull,at,1.2,yacht); return; }
    if(up==s.up) return;
    s.up=up; s.since=0.; s.by=int8_t(who); s.two=false; if(up) ++s.pulls; Tell(up?Say::Pull:Say::Drop,at,1.,yacht);
}

// ------------------------------------------------------------------ the little boats
Jachten::Body Jachten::Taught(double clock) const
{
    const double a=std::fmod(clock,RoundTime)*2.*PI_/RoundTime; Body b;
    b.at={RoundX+RoundA*std::cos(a),RoundY+RoundB*std::sin(a),0.}; b.yaw=std::atan2(RoundB*std::cos(a),-RoundA*std::sin(a)); return b;
}
void Jachten::Lay(double x,double y)
{
    if(way.empty()) { way.push_back({x,y,0.}); return; }
    const double d=std::hypot(x-way.back().x,y-way.back().y); if(d<.7) return;
    way.push_back({x,y,way.back().s+d}); if(way.size()>400) way.erase(way.begin(),way.begin()+200);
}
Jachten::V Jachten::OnWay(double s) const
{
    if(way.empty()) return {RoundX,RoundY,0.};
    if(s<=way.front().s) return {way.front().x,way.front().y,0.};
    if(s>=way.back().s) return {way.back().x,way.back().y,0.};
    const auto at=std::lower_bound(way.begin(),way.end(),s,[](const Mark& m,double v) { return m.s<v; }); const Mark &b=*at,&a=*(at-1); const double k=(s-a.s)/std::max(1e-9,b.s-a.s);
    return {a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,0.};
}

void Jachten::School(Game& g,Werf& w,double dt)
{
    const double clock=w.clock; teacher=Taught(clock); pause=std::max(0.,pause-dt); for(Boat& b:little) { b.wob+=dt; b.cheer+=dt; }
    const int me=w.outside?g.words.me&7:0; const Pose& his=g.fleet[size_t(g.active)];
    const bool sails_=g.active!=Foot && g.Is(Kind::Boat) && !g.airborne && his.z<2.5 && Terrain(his.x,his.y)<-.8;
    const auto Begin=[&](int who,double x,double y) {
        if(leads<0 && !homeward) { crumbs.clear(); crumbs.push_back({teacher.at.x,teacher.at.y,0.}); }
        way.clear(); for(int k=Little-1;k>=0;k--) Lay(little[size_t(k)].x,little[size_t(k)].y); Lay(x,y);
        leads=who; homeward=false; lost=0.; chief={x,y,0.}; ++joined; for(Boat& b:little) b.cheer=0.; Tell(Say::Follow,{little[0].x,little[0].y,.8},1.,who);
    };
    // He sails close past them: there they come.
    if(sails_ && leads!=me && pause<=0. && std::abs(his.speed)>1.2) {
        double near=1e9; for(const Boat& b:little) near=std::min(near,std::hypot(b.x-his.x,b.y-his.y));
        if(near<12.+g.Ride().length*.35) { Begin(me,his.x,his.y); told=2.; w.told.push_back({Leads,me|1<<3,his.x,his.y,0.,0.}); }
    }
    const auto Part_=[&] { homeward=true; leads=-1; back=crumbs.empty()?0.:crumbs.back().s; pause=7.; Tell(Say::Bye,{little[0].x,little[0].y,.8}); for(Boat& b:little) b.cheer=0.; };
    if(leads==me) {
        if(sails_) { chief={his.x,his.y,0.}; Lay(his.x,his.y); lost=std::max(0.,lost-dt*.5); } else lost+=dt;
        const V goal=OnWay(Trail()-First-g.Ride().length*.5); if(std::hypot(goal.x-little[0].x,goal.y-little[0].y)>70.) lost+=dt*2.;
        if((told-=dt)<=0.) { told=1.2; w.told.push_back({Leads,me|1<<3,chief.x,chief.y,0.,0.}); }
        if(lost>4. || (!crumbs.empty() && crumbs.back().s>1100.)) { w.told.push_back({Leads,me,0.,0.,0.,0.}); Part_(); }
    } else if(leads>=0) {
        // A friend has them: where he is follows from his notes, and between those from whoever of the friends is nearest to there.
        double best=14.+Brisk*2.*dt; V at=chief; for(const auto& o:w.others) if(const double d=std::hypot(o.x-chief.x,o.y-chief.y); d<best) { best=d; at={o.x,o.y,0.}; }
        chief=at; Lay(chief.x,chief.y); if((lost+=dt)>8.) Part_();
    }
    // The way back to their own water: where they came along, without the loops.
    if(leads>=0 && (crumbs.empty() || std::hypot(chief.x-crumbs.back().x,chief.y-crumbs.back().y)>3.)) {
        for(size_t i=0;i+8<crumbs.size();i++) if(std::hypot(chief.x-crumbs[i].x,chief.y-crumbs[i].y)<2.8) { crumbs.resize(i+1); break; }
        const double s=crumbs.empty()?0.:crumbs.back().s+std::hypot(chief.x-crumbs.back().x,chief.y-crumbs.back().y); crumbs.push_back({chief.x,chief.y,s});
    }
    if(homeward) {
        back-=dt*6.5; if(back<=0. || crumbs.size()<2) { homeward=false; for(Boat& b:little) b.cheer=0.; Tell(Say::Join,{little[0].x,little[0].y,.8}); }
        else { const auto at=std::lower_bound(crumbs.begin(),crumbs.end(),back,[](const Mark& m,double v) { return m.s<v; }); const Mark &b=*at,&a=at==crumbs.begin()?*at:*(at-1); const double k=b.s>a.s?(back-a.s)/(b.s-a.s):0.; chief={a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,0.}; Lay(chief.x,chief.y); }
    }
    const double nose=leads==me?g.Ride().length*.5:leads>=0?3.:0.;
    for(int k=0;k<Little;k++) {
        Boat& b=little[size_t(k)]; V goal;
        if(leads<0 && !homeward) { const Body t_=Taught(clock-(First-3.+k*Next)/2.05); goal=t_.at; } else goal=OnWay(Trail()-First-nose-k*Next);
        const double dx=goal.x-b.x,dy=goal.y-b.y,d=std::hypot(dx,dy),want=std::min(leads<0 && !homeward?6.:Brisk,d*1.4); b.v+=(want-b.v)*std::min(1.,dt*2.2);
        if(d>1e-6) { const double step=std::min(d,b.v*dt); b.x+=dx/d*step; b.y+=dy/d*step; if(b.v>.35) b.yaw+=std::clamp(Turned(std::atan2(dy,dx)-b.yaw)*2.6,-1.9,1.9)*dt; }
        // Whatever comes too close pushes it aside; it wobbles, and sails back into the row.
        const auto Push=[&](double x,double y,double size,double fast) {
            const double ex=b.x+b.ox-x,ey=b.y+b.oy-y,far_=std::hypot(ex,ey),reach=size+1.5; if(far_>=reach || far_<1e-6) return;
            b.ox+=ex/far_*(reach-far_); b.oy+=ey/far_*(reach-far_); if(b.wob>1.2 && fast>1.) { Tell(Say::Bump,{b.x+b.ox,b.y+b.oy,.6},std::min(1.,fast/10.),k); }
            if(fast>1.) b.wob=0.;
        };
        if(his.z<2.5) Push(his.x,his.y,g.active==Foot?.4:g.Ride().width*.62+.5,std::abs(his.speed));
        for(const auto& o:w.others) if(o.z<2.5) Push(o.x,o.y,1.6,2.);
        const double calm=std::exp(-dt*.7); b.ox*=calm; b.oy*=calm;
    }
}

// ------------------------------------------------------------------ the duck and the wash
double Jachten::Lift(double at) const
{
    constexpr double Park=1462.5;
    if(at>=Home+5.) return Park;
    if(at<Waits+2.4) return Park+(DuckX-Park)*Soft(at/3.4);
    if(at>=Home-1.) return DuckX+(Park-DuckX)*Soft((at-Home+1.)/5.);
    return Duck(at).at.x;
}
double Jachten::Strap(double at) const
{
    if(at>=Home+5. || at<.2) return 3.6;
    if(at<Waits+2.4) return 3.6+(-1.1-3.6)*Soft((at-.2)/3.2);
    if(at>=Lowers) return at<Home-1.?-1.1:-1.1+4.7*Soft((at-Home+1.)/3.);
    return Duck(at).at.z-1.05;
}
Jachten::Body Jachten::Duck(double at) const
{
    Body b; b.at={DuckX,DuckY,Float}; const double begins=Waits+2.4;
    if(at<begins || at>=Lowers) {
        const double r=at>=Lowers && at<Home+6.?at-Lowers:-1.; b.at.z+=.05*std::sin(at*1.7); b.roll=.05*std::sin(at*1.3); b.pitch=.04*std::sin(at*1.7+1.);
        if(at>1e5) b.at.z=Float,b.roll=b.pitch=0.;
        if(r>=0.) { b.at.z-=.62*std::exp(-1.5*r)*std::sin(4.6*r); b.pitch+=.16*std::exp(-1.3*r)*std::sin(4.2*r); }
        return b;
    }
    const double up=Soft(Part(at,begins,Lifts)); b.at.z=Float+(HighZ-Float)*up;
    if(at>=Lifts) b.at.x=DuckX+(BrushX-DuckX)*Soft(Part(at,Lifts,Rolls));
    if(at>=Rolls && at<Foams) b.at.x=BrushX+.8*std::sin((at-Rolls)*PI_*2./(Foams-Rolls));
    if(at>=Foams) b.at.x=BrushX+(PaintX-BrushX)*Soft(Part(at,Foams,ToPaint));
    if(at>=Paints) b.at.x=PaintX+(DryX-PaintX)*Soft(Part(at,Paints,ToDry));
    if(at>=Dries) b.at.x=DryX+(DuckX-DryX)*Soft(Part(at,Dries,Backs));
    if(at>=Backs) { const double hang=Lowers-.62; b.at.z=at<hang?HighZ+(2.2-HighZ)*Soft(Part(at,Backs,hang)):2.2-.5*9.81*(at-hang)*(at-hang); b.at.z=std::max(b.at.z,Float); }
    // It swings in its slings when they start and stop; the brushes tickle it, and the wind of the dryer blows it backwards.
    const double e=.12,pace=[&] { const auto Way=[&](double q) { return q<Lifts?DuckX:q<Rolls?DuckX+(BrushX-DuckX)*Soft(Part(q,Lifts,Rolls)):q<Foams?BrushX:q<Paints?BrushX+(PaintX-BrushX)*Soft(Part(q,Foams,ToPaint)):q<Dries?PaintX+(DryX-PaintX)*Soft(Part(q,Paints,ToDry)):DryX+(DuckX-DryX)*Soft(Part(q,Dries,Backs)); }; return (Way(at+e)-2.*Way(at)+Way(at-e))/(e*e); }();
    b.pitch=std::clamp(pace*.05,-.16,.16)+.03*std::sin(at*1.9)*up;
    if(at>=Rolls && at<Foams) { const double k=std::sin(Part(at,Rolls,Foams)*PI_); b.roll=.13*k*std::sin(at*9.); b.at.z+=.07*k*std::sin(at*13.); }
    if(at>=ToDry && at<Dries) { const double k=std::sin(Part(at,ToDry,Dries)*PI_); b.pitch+=.20*std::sqrt(k); b.roll=.04*k*std::sin(at*21.); }
    if(squeeze<.7) b.at.z+=.18*std::sin(squeeze/.7*PI_);
    return b;
}
double Jachten::Foam() const
{
    if(!Away()) return 0.;
    const double brush=Soft(Part(t,Rolls+.6,Rolls+4.))*(1.-Soft(Part(t,ToPaint+.6,ToPaint+3.))),hand=t>Lifts && t<Dries && squirts>0?Soft(squeeze/.4)*(1.-Soft((squeeze-2.6)/2.)):0.; return std::max(brush,hand);
}
Jachten::V Jachten::Point(const Body& b,double x,double y,double z) const
{
    const double cy=std::cos(b.yaw),sy=std::sin(b.yaw),cp=std::cos(b.pitch),sp=std::sin(b.pitch),cr=std::cos(b.roll),sr=std::sin(b.roll);
    const double ry=y*cr-z*sr,rz=y*sr+z*cr,fx=x*cp-rz*sp,fz=x*sp+rz*cp; return {b.at.x+fx*cy-ry*sy,b.at.y+fx*sy+ry*cy,b.at.z+fz};
}
Jachten::V Jachten::Sits(int which,double at) const { return Point(Duck(at),which?-1.05:-.15,0.,.80); }
void Jachten::Press(double x,double y)
{
    ++squirts; squirt=0.; (void)x; (void)y;
    if(Away() && t>Lifts && t<Dries) { squeeze=0.; const Body b=Duck(); Tell(Say::Squirt,b.at,1.,squirts); Tell(Say::Kwak,Point(b,1.9,0.,1.9),1.,squirts); }
    else { Tell(Say::Squirt,{BrushX,DuckY,Quay+3.},.8,squirts); }
}
bool Jachten::Solid(double x,double y,double z,double radius,double tall) const
{
    if(!Away() || t<Waits) { const double dx=std::abs(x-DuckX),dy=std::abs(y-DuckY); if(dx<2.6+radius && dy<1.25+radius && z<1.35 && z+tall>-.6) return true; }
    if(!Away() || t<.05) { const double at=Lift(t); for(double s:{-1.,1.}) for(double e:{-Wide,Wide}) if(std::abs(x-at-e)<.32+radius && std::abs(y-DuckY-s*Leg)<.32+radius && z<9. && z+tall>Quay-1.) return true; }
    return false;
}
void Jachten::Leave(Pose& p) const
{
    const Body b=Duck();
    if(!Away() || t<Waits+2.4 || t>Lowers+.4) { p.x=StepX; p.y=StepY; p.z=.62; p.yaw=-PI_*.5; p.vz=0.; return; }
    const V o=Point(b,-.4,place?2.:-2.,.9); p.x=o.x; p.y=o.y; p.z=std::max(o.z,Quay+.1); p.yaw=place?PI_*.5:-PI_*.5; p.vz=3.6;
}

// ------------------------------------------------------------------ what it means to him
Jachten::Offer Jachten::Near(const Game& g,int* which) const
{
    if(g.active!=Foot || g.airborne || g.Swimming()) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)]; if(std::abs(p.x-X-20.)>140. || std::abs(p.y-Y)>70. || p.z>6.) return Offer::Nothing;
    if(std::hypot(p.x-StepX,p.y-StepY)<2.3) return !Away() || t<Waits+2.?Offer::In:Offer::Nothing;
    if(std::hypot(p.x-ButtonX,p.y-ButtonY)<2.2) return squirt>.35?Offer::Button:Offer::Nothing;
    for(int i=0;i<Yachts;i++) {
        const Berth b=Lies(i); const double along=std::abs(p.x-b.x),out=(p.y-Y)*b.side; if(along>3.1 || out<-.9 || out>JettyHalf+13.) continue;
        if(which) *which=i;
        const Sail& s=sails[size_t(i)]; return s.since<.9?Offer::Nothing:s.up?Offer::Strike:Offer::Hoist;
    }
    return Offer::Nothing;
}
bool Jachten::Use(Game& g,Werf& w)
{
    int k=0; const int me=w.outside?g.words.me&7:0;
    switch(Near(g,&k)) {
    case Offer::Hoist: Haul(k,true,me); w.told.push_back({Hauls,k|1<<4|me<<5,0.,0.,0.,0.}); return true;
    case Offer::Strike: {
        // Somebody else has only just hoisted it: then he pulls along.
        Sail& s=sails[size_t(k)]; const bool along=s.by>=0 && s.by!=me && s.since<6. && !s.two; Haul(k,along,me); w.told.push_back({Hauls,k|int(along)<<4|me<<5,0.,0.,0.,0.}); return true; }
    case Offer::In:
        place=Away() && Other(0)?1:0; if(!Away()) { t=0.; ++washed; mates.fill(-1); w.told.push_back({Washes,1,0.,double(washed),0.,0.}); }
        w.told.push_back({Sitting,me|place<<3|1<<4,0.,0.,0.,0.}); Tell(Say::Aboard,Duck().at); return true;
    case Offer::Button:
        // With nobody in it the duck goes by itself: so that he sees what happens there.
        if(!Away()) { t=0.; ++washed; mates.fill(-1); w.told.push_back({Washes,0,0.,double(washed),0.,0.}); Tell(Say::Aboard,Duck().at); }
        Press(g.fleet[size_t(Foot)].x,g.fleet[size_t(Foot)].y); w.told.push_back({Presses,1,0.,0.,0.,0.}); return true;
    default: return false;
    }
}
void Jachten::Hear(int kind,int which,double a,double b,double c)
{
    if(!std::isfinite(a+b+c) || which<0) return;
    switch(kind) {
    case Hauls: if((which&15)<Yachts) Haul(which&15,(which>>4&1)!=0,which>>5&7); break;
    case Leads: {
        const int who=which&7; if(!(which>>3&1)) { if(leads==who) { homeward=true; leads=-1; back=crumbs.empty()?0.:crumbs.back().s; pause=3.; Tell(Say::Bye,{little[0].x,little[0].y,.8}); } break; }
        if(std::abs(a)>world::HalfX || std::abs(b)>world::HalfY) break;
        if(leads!=who) {
            if(leads<0 && !homeward) { crumbs.clear(); crumbs.push_back({teacher.at.x,teacher.at.y,0.}); }
            way.clear(); for(int k=Little-1;k>=0;k--) Lay(little[size_t(k)].x,little[size_t(k)].y); leads=who; homeward=false; pause=2.; for(Boat& o:little) o.cheer=0.; Tell(Say::Follow,{little[0].x,little[0].y,.8},1.,who);
        }
        chief={a,b,0.}; Lay(a,b); lost=0.; break; }
    case Washes: if(!Away()) { t=0.; ++washed; mates.fill(-1); Tell(Say::Aboard,Duck().at); } if(b>=0. && b<1e6) washed=int(b+.5); break;
    case Presses: Press(ButtonX,ButtonY); break;
    case Sitting: mates[size_t(which&7)]=which>>4&1?int8_t(which>>3&1):int8_t(-1); break;
    default: break;
    }
}

void Jachten::Step(Game& g,Werf& w,const Control&,double dt)
{
    bool all=true;
    for(int i=0;i<Yachts;i++) {
        Sail& s=sails[size_t(i)]; const double was=s.high,old=s.balloon; s.since+=dt; s.high=std::clamp(s.high+(s.up?(s.two?.62:.40):-.75)*dt,0.,1.); s.balloon=std::clamp(s.balloon+(s.two && s.high>.98?.7:-.9)*dt,0.,1.);
        const Berth b=Lies(i); if(was<1. && s.high>=1.) Tell(Say::Top,{b.x,b.y,14.},1.,i); if(old<=0. && s.balloon>0.) Tell(Say::Balloon,{b.x,b.y+b.side*5.,8.},1.,i); all&=s.up && s.high>=1.;
    }
    party+=dt; if(all && !started) { started=true; party=0.; ++parties; Tell(Say::Party,{X,Y,14.},1.,parties); } if(!all && Up()<Yachts-1) started=false;
    School(g,w,dt);
    squirt+=dt; squeeze+=dt;
    if(t>=Home+8.) { t=std::max(t,1e6); mates.fill(-1); return; }
    if(Pose& p=g.fleet[size_t(Foot)]; g.active==Foot && w.on==Werf::None && p.z>Quay-.5 && p.z<9.) {                  // a leg that rolls by pushes him gently aside, away from the rail
        const double at=Lift(t); for(double s:{-1.,1.}) for(double e:{-Wide,Wide}) if(const double dx=p.x-at-e,dy=p.y-DuckY-s*Leg; std::abs(dx)<.68 && std::abs(dy)<.68) { const double to=p.y+(dy>=0.?1.:-1.)*std::min(.69-std::abs(dy),dt*5.); if(!g.Obstructed(p.x,to,p.z+.05,.3)) p.y=to; }
    }
    const double was=t; t+=dt; const Body b=Duck(); const auto Over=[&](double at) { return was<at && t>=at; };
    if(Over(Waits+2.4)) Tell(Say::Lift,b.at);
    if(Over(Lifts)) Tell(Say::Roll,b.at,1.);
    if(Over(Rolls-.6)) { Tell(Say::Brush,b.at); Tell(Say::Kwak,b.at,1.,0); }
    if(Over((Rolls+Foams)*.5)) Tell(Say::Kwak,b.at,1.,1);
    if(Over(Foams)) Tell(Say::Roll,b.at,.4);
    if(Over(ToPaint-.2)) Tell(Say::Paint,b.at,1.,Colour());
    if(Over(ToDry-.3)) Tell(Say::Dry,b.at);
    if(Over(Dries)) Tell(Say::Roll,b.at,1.,1);
    if(Over(Lowers-.62)) Tell(Say::Kwak,b.at,1.,2);
    if(was<Lowers && t>=Lowers-.18 && was<Lowers-.18) Tell(Say::Splash,{DuckX,DuckY,0.},1.);
    if(Over(Home)) Tell(Say::Out,b.at);
}
}
