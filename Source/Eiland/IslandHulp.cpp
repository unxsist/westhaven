// What a tap and what holding a key means, and the light hand on the wheel. IslandHulp.h says what it is for.
#include "IslandInner.h"
#include "IslandAtlas.h"
#include "IslandHulp.h"
#include <algorithm>
#include <cmath>

namespace island::handje
{
struct Way3 { double x,y,z; };
namespace
{
// A key, in metres a second squared to the side: what a touch of it is, and how that grows while he holds it. The first moment slowly, so that a tap
// is a tap; then quickly, to what every ordinary bend takes; and from there slower to the whole wheel. Measured with Tests/Hulp.cpp.
constexpr double First=5.4,Tapped=.12,Slow=40.,Quick=90.,Plenty=12.,Lock=25.;
// From this speed on (m/s) a tap grows along with it, up to so many times: else nobody gets round a bend by tapping at a hundred and twenty.
constexpr double Brisk=19.,Keenest=2.2;
// The light hand: how much it may ever do, by itself and for every radian he goes askew; how it turns him back; and what the edge of the road adds.
constexpr double Light=2.8,Askew=15.,Heading=2.3,Edge=4.6;
// How soon it is there again after he let go (s), how long it goes on when he does nothing at all (s), and how fast it sees that he wants to leave the road.
constexpr double Returns=.15,Long=6.,Leaves=3.5;
double Soft(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
}

double Fingers::Step(double asked,By by,double most,double first,double build,bool sharp,double dt)
{
    last*=std::exp(-dt/.5); held+=dt;
    if(by==Number || most<=first) { push=asked*std::max(most,0.); if(asked==0.) held=0.; return asked; }
    const double side=asked<0.?-1.:1.,want=std::abs(asked)*most;
    if(std::abs(asked)<.004) { push=held=0.; return 0.; }                                     // let go comes back at once
    double now=push*side;                                                                     // what he already had to this side
    if(now<=0.) held=0.;
    if(sharp) now=want;
    else if(by==Keys) now=now<=0.?std::max(first,-last*side):now+(held<Tapped?Slow*keen:now<Plenty?Quick:Lock)*dt;
    else now=std::max(std::min(want,2.2*first),now+4.*build*dt);                              // a thumb: only the flick is rounded off
    now=std::min(now,want);
    push=now*side;
    if(push*last<=0.?now>std::abs(last):now>std::abs(last)) last=push;
    return push/most;
}

// ---- The roads

int Ways::Square(double x,double y)
{
    const int i=int((x+Edge)/Cell),j=int((y+Edge)/Cell);
    return i<0 || j<0 || i>=Side || j>=Side?-1:j*Side+i;
}

Ways::Ways(const Atlas& atlas)
{
    first.assign(size_t(Side)*Side,-1);
    std::vector<Way3> line;
    for(const Street& s:atlas.Roads()) {
        line.clear(); for(const Waypoint& q:s.line) line.push_back({q.x,q.y,q.z});
        Add(line,s.width*.5,s.closed);
    }
    // The kart track is no road on the map.
    const Loop& karts=ArenaLoop(Arena::Oval);
    line.clear(); for(const Loop::Point& q:karts.points) line.push_back({q.x,q.y,q.z});
    Add(line,karts.half,true);
}

void Ways::Add(const std::vector<Way3>& raw,double half,bool closed)
{
    if(raw.size()<2) return;
    // Evenly spaced, and with the kinks of a line of few points rounded off: twice the middle of its neighbours.
    std::vector<Way3> line; double left=0.;
    const size_t n=raw.size();
    for(size_t i=0;i+(closed?0:1)<n;i++) {
        const Way3 &a=raw[i],&b=raw[(i+1)%n]; const double d=std::hypot(b.x-a.x,b.y-a.y);
        for(;left<d;left+=3.) { const double t=left/d; line.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t}); }
        left-=d;
    }
    if(!closed) line.push_back(raw.back());
    const int count=int(line.size()); if(count<3) return;
    for(int pass=0;pass<6;pass++) {
        const std::vector<Way3> was=line;
        for(int i=closed?0:1;i<(closed?count:count-1);i++) {
            const Way3 &a=was[size_t((i+count-1)%count)],&b=was[size_t((i+1)%count)]; Way3& q=line[size_t(i)];
            q.x=.5*q.x+.25*(a.x+b.x); q.y=.5*q.y+.25*(a.y+b.y);
        }
    }
    const int base=int(points.size());
    for(int i=0;i<count;i++) {
        const bool ends=!closed && (i==0 || i==count-1);
        const Way3 &a=line[size_t(closed?(i+count-1)%count:std::max(0,i-1))],&b=line[size_t(closed?(i+1)%count:std::min(count-1,i+1))],&q=line[size_t(i)];
        const double in=std::atan2(q.y-a.y,q.x-a.x),out=std::atan2(b.y-q.y,b.x-q.x),far=.5*(std::hypot(b.x-q.x,b.y-q.y)+std::hypot(q.x-a.x,q.y-a.y));
        points.push_back({float(q.x),float(q.y),float(q.z),float(std::atan2(b.y-a.y,b.x-a.x)),float(ends || far<.1?0.:Wrap(out-in)/far),float(half),roads,
            i+1<count?base+i+1:closed?base:-1,i>0?base+i-1:closed?base+count-1:-1});
        const int s=Square(q.x,q.y); after.push_back(-1);
        if(s>=0) { after.back()=first[size_t(s)]; first[size_t(s)]=base+i; }
    }
    ++roads;
}

bool Ways::Find(double x,double y,double z,double course,double ahead,int road,Spot& out) const
{
    out=Spot{};
    double best=1e9;
    for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) {
        const int s=Square(x+i*Cell,y+j*Cell); if(s<0) continue;
        for(int k=first[size_t(s)];k>=0;k=after[size_t(k)]) {
            const Point& q=points[size_t(k)];
            const double dx=x-q.x,dy=y-q.y,c=std::cos(double(q.yaw)),n=std::sin(double(q.yaw)),run=dx*c+dy*n,aside=dy*c-dx*n;
            if(std::abs(run)>2.2 || std::abs(aside)>q.half+1.5 || std::abs(z-q.z)>2.5) continue;
            double off=Wrap(course-q.yaw); if(std::abs(off)>1.5707963) off=Wrap(off+3.14159265358979);
            // The one that runs his way, and at a fork the one he was on.
            const double worth=std::abs(off)*9.+std::abs(aside)/q.half*1.2+std::abs(run)*.15-(q.road==road?1.:0.);
            if(worth<best) { best=worth; out.at=k; }
        }
    }
    if(out.at<0) return false;
    const Point& q=points[size_t(out.at)];
    const bool with=std::cos(course-q.yaw)>=0.; const double way=with?1.:-1.;
    const double dx=x-q.x,dy=y-q.y,c=std::cos(double(q.yaw)),n=std::sin(double(q.yaw));
    out.aside=(dy*c-dx*n)*way; out.half=q.half;
    // A little further on: a road that bends is followed in time.
    int k=out.at; for(double far=(dx*c+dy*n)*way+ahead;far>3.;far-=3.) { const int next=with?points[size_t(k)].next:points[size_t(k)].prev; if(next<0) break; k=next; }
    const Point& t=points[size_t(k)];
    out.yaw=Wrap(t.yaw+(with?0.:3.14159265358979)); out.bend=t.bend*way;
    out.off=Wrap(course-Wrap(q.yaw+(with?0.:3.14159265358979)+q.bend*(dx*c+dy*n)));
    return true;
}

// ---- The light hand

// What it wants on a road, in metres a second squared to the right; nothing when he goes his own way.
double Hand::Road(Game& g,double v,double dt)
{
    const Pose& p=g.Player(); const double course=p.yaw-g.motion.slip;
    Ways::Spot at;
    if(!ways || !ways->Find(p.x,p.y,p.z,course,v*.32,road,at)) { along=false; road=-1; leaves=std::max(0.,leaves-dt*.6); return 0.; }
    road=ways->RoadOf(at.at);
    const double wide=.5*g.Ride().width,edge=std::max(1.,at.half-wide-.5);
    // He goes along with it, or he crosses it. Far aslant he is on his way to somewhere else.
    along=along?std::abs(at.off)<.45 && std::abs(at.aside)<at.half+.7:std::abs(at.off)<.24 && std::abs(at.aside)<at.half;
    if(!along) { leaves=std::max(0.,leaves-dt*.6); return 0.; }
    const double drift=v*std::sin(at.off),soon=at.aside+drift*.9,out=soon<0.?-1.:1.;           // where he is in a moment
    // Steering over the edge, twice or for a while: he wants to go there.
    if(trust<.6 && std::abs(soon)>edge && fingers.push*out>0.) leaves=std::min(1.6,leaves+dt*(1.7+Leaves*Soft((std::abs(at.off)-.1)/.14))); else leaves=std::max(0.,leaves-dt*.45);
    const double off=Wrap(at.yaw-course),near_=Soft((std::abs(soon)-edge+.9)/1.8);
    const double inward=near_*std::clamp(.09*(std::abs(at.aside)-edge+1.2),0.,.10)*-out;
    // Just after he let go it helps him to come out straight, and a while longer the edge of the road pushes back a little. Whoever never steers at all
    // is not driven round the island: the road is his own to follow.
    const double fresh=1.-Soft((quiet-Long)/1.2),edges=1.-Soft((quiet-2.5)/1.5);
    const double want=v*(v*at.bend+Heading*(off+inward)),most=fresh*(Light+Askew*std::abs(off)+std::abs(v*v*at.bend))+edges*Edge*near_*(want*out<0.?1.:0.);
    need=want*(1.-Soft((leaves-.5)/.35));
    return std::clamp(want,-most,most)*(1.-Soft((leaves-.5)/.35));
}

// On the water: his bow would graze a quay or run onto a shallow, and beside it there is room. Straight at it he means it.
double Hand::Water(Game& g,double v,double dt)
{
    if(--look>0) return veer;
    look=std::max(1,int(.05/std::max(1e-4,dt)));
    const Pose& p=g.Player(); const double length=g.Ride().length,half=.5*g.Ride().width+.6;
    const auto room=[&](double turn) {
        const double c=std::cos(p.yaw+turn),s=std::sin(p.yaw+turn),far=std::clamp(2.7*v,14.,70.)+.5*length;
        double d=.5*length+1.;
        for(;d<far;d+=4.) { const double x=p.x+c*d,y=p.y+s*d; if(Terrain(x,y)>-1.1 || g.Obstructed(x,y,p.z+.3,half)) break; }
        return std::min(1.,d/far);
    };
    veer=0.;
    const double ahead=room(0.); if(ahead>=1.) return 0.;
    double best=0.; for(double turn:{.16,-.16,.32,-.32,.5,-.5}) if(room(turn)>=1.) { best=turn; break; }
    if(best!=0.) veer=std::copysign((1.8+3.4*(1.-ahead))*Soft((v-4.)/5.),best);
    return veer;
}

void Hand::Ride(Game& g,Control& c,double dt)
{
    const bool car=g.Driving(),boat=g.Sailing();
    if(g.wens.oud || (!car && !boat)) { Rest(); return; }
    if(c.by==Number && g.wens.hulp==speler::Groot) { const double had=fingers.last*std::exp(-dt/.5); Rest(); fingers.last=had; return; }                         // a robot without help: not a bit of it changes
    const Handling& ride=g.Ride().drive;
    const double asked=std::clamp(c.steer,-1.,1.),v=std::abs(g.Player().speed);
    // The same sums as Game::Drive and Game::Sail.
    const double turn=car?std::min(v*.34,2.4/(1.+.045*v))*ride.agility:1.12*ride.agility/(1.+v*.024),most=v*turn;
    const bool sharp=car && (c.up<-.4 || g.motion.handbrake>.2 || std::abs(g.motion.slip)>.24);
    // Drive() bends the number it gets a little: .63 + .37 of itself. Here everything is counted in the part of the bend that comes out.
    const double bent=car?asked*(.63+.37*std::abs(asked)):asked;
    // The light hand lets go in less than a tenth of a second, and comes back calmly.
    const double free=1.-Soft((std::abs(asked)-.05)/.16);
    quiet=std::abs(asked)>.05?0.:quiet+dt;
    trust=free<trust?std::max(free,trust-dt/.07):std::min(free,trust+dt/Returns);
    double want=0.; need=0.;
    if(g.wens.hulp!=speler::Groot && !g.airborne && g.Player().speed>4. && !sharp && !g.towing && !g.toybox.open && g.toybox.round.piece<0) {
        want=car?Road(g,v,dt):Water(g,v,dt);
        // Something to jump from, to pick up or to crash into lies in front of him: that is where he is going.
        if(car && --look<=0) {
            look=12; aims=false;
            const Pose& p=g.Player(); const double cy=std::cos(p.yaw-g.motion.slip),sy=std::sin(p.yaw-g.motion.slip),far=std::clamp(2.*v,20.,70.),beside=.5*g.Ride().width+.7;
            const auto before=[&](double x,double y,double z,double wide) { const double dx=x-p.x,dy=y-p.y,d=dx*cy+dy*sy; return d>1. && d<far && std::abs(dy*cy-dx*sy)<beside+wide && std::abs(z-p.z)<6.; };
            for(double d=4.;d<far && !aims;d+=3.) aims=inner::OnRamp(p.x+cy*d,p.y+sy*d)!=nullptr || g.toybox.On(p.x+cy*d,p.y+sy*d);
            for(size_t i=0;i<g.pickups.size() && !aims;i++) { const Pickup& q=g.pickups[i]; aims=!q.taken && q.gone<=0. && before(q.x,q.y,q.z,1.2); }
            for(size_t i=0;i<g.props.size() && !aims;i++) { const Prop& q=g.props[i]; aims=before(q.x,q.y,q.z,.4); }
        }
        if(car && aims) want=0.;
        want*=Soft((v-4.)/5.);
    } else { along=false; road=-1; aims=false; }
    // He steers the way the road goes: then he gets at once what this bend takes.
    fingers.keen=car?std::clamp(v/Brisk,1.,Keenest):1.;
    const double first=car?std::max(First*fingers.keen,want*asked>0.?std::min(std::abs(need),.8*most):0.):3.4;
    double part=fingers.Step(bent,c.by,most,first,car?40.:16.,sharp,dt);
    want*=trust;
    pull=trust<.5?want:pull+std::clamp(want-pull,-13.*dt,13.*dt);
    if(std::abs(pull)<1e-3 && want==0.) pull=0.;
    if(most>.5) part=std::clamp(part+pull*(1.-Soft(std::abs(part)/.3))/most,-1.,1.);
    if(part==bent) return;                                                                    // nothing to add: the number stays what it was
    c.steer=car?std::copysign((std::sqrt(.3969+1.48*std::abs(part))-.63)/.74,part):part;
}

void Hand::Beast(const Game& g,Control& c,double dt)
{
    if(g.wens.oud || c.by==Number) return;
    const Dieren::Dier& b=g.dieren.Onder(); const double v=std::abs(b.speed),turn=Dieren::Van(int(b.soort)).turn/(1.+v/14.);
    c.steer=fingers.Step(std::clamp(c.steer,-1.,1.),c.by,v*turn,4.2,22.,false,dt);
}
}
