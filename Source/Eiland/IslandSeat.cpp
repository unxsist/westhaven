// The view from his own seat (IslandSeat.h). The rule for all of it: the horizon stays level and nothing jerks. The cabin
// is drawn a little calmer than the ride moves, and his eyes calmer still, so a kerb is a nod of the dashboard and no more.
#include "IslandSeat.h"
#include "IslandGuests.h"
#include <cstring>

namespace island
{
namespace seat
{
namespace inner
{
using sight::Mix;
using sight::Part;
using sight::Soft;
constexpr double Pi=3.14159265358979;
double Keep(double v,double most) { return std::clamp(v,-most,most); }
// Goes along with v for a small part, and never further than `most`.
double Band(double v,double gain,double most) { return most*std::tanh(v*gain/most); }

const Cabin Table[]={
#include "IslandCabins.inl"
};
}
using namespace inner;

const Cabin* Known(const char* body)
{
    for(const Cabin& c:Table) if(body && !std::strcmp(c.id,body)) return &c;
    return nullptr;
}

Cabin CabinOf(const Model& ride)
{
    if(const Cabin* c=Known(ride.body?ride.body:ride.id)) return *c;
    if(const Cabin* c=Known(ride.id)) return *c;
    // No inside of its own: on the bonnet, the nose or the bow, so high that a little of the ride itself is still in the picture.
    Cabin c; c.id=ride.id; c.tilt=-.09;
    if(ride.kind==Kind::Boat) c.eye={ride.length*.12,0.,std::clamp(ride.length*.17,1.1,4.5)};
    else if(ride.kind==Kind::Plane || ride.kind==Kind::Heli) c.eye={ride.length*.34,0.,std::clamp(ride.length*.12,1.5,5.)};
    else c.eye={ride.length*.12,0.,ride.length<3.?1.25:ride.length<5.4?1.32:2.5};
    return c;
}

Point Place(const Stand& s,const Point& p)
{
    const double cp=std::cos(s.pitch),sp=std::sin(s.pitch),cy=std::cos(s.yaw),sy=std::sin(s.yaw),cr=std::cos(s.roll),sr=std::sin(s.roll);
    return {s.x+p.x*cp*cy+p.y*(sr*sp*cy-cr*sy)-p.z*(cr*sp*cy+sr*sy),
            s.y+p.x*cp*sy+p.y*(sr*sp*sy+cr*cy)+p.z*(cy*sr-cr*sp*sy),
            s.z+p.x*sp-p.y*sr*cp+p.z*cr*cp};
}
Point Own(const Stand& s,const Point& p)
{
    const double cp=std::cos(s.pitch),sp=std::sin(s.pitch),cy=std::cos(s.yaw),sy=std::sin(s.yaw),cr=std::cos(s.roll),sr=std::sin(s.roll);
    const double dx=p.x-s.x,dy=p.y-s.y,dz=p.z-s.z;
    return {dx*cp*cy+dy*cp*sy+dz*sp,
            dx*(sr*sp*cy-cr*sy)+dy*(sr*sp*sy+cr*cy)-dz*sr*cp,
            -dx*(cr*sp*cy+sr*sy)+dy*(cy*sr-cr*sp*sy)+dz*cr*cp};
}

void Glide::Step(double goal,double going,double w,double most,double dt)
{
    if(dt<=0.) return;
    const int parts=std::max(1,int(std::ceil(dt*120.-1e-6)));
    const double h=dt/parts;
    for(int i=1;i<=parts;i++) {
        const double off=goal-going*(dt-i*h)-at,gap=going-vel;
        const double come=std::sqrt(1.1*most*std::abs(off));       // no faster than it can stop again
        vel+=std::clamp(2.*w*(Keep(.5*w*off,come)+gap),-most,most)*h; at+=vel*h;
    }
}

Mover MoverOf(const Game& g)
{
    Mover m; const Pose& p=g.Player();
    m.who=int(g.active); m.model=g.model[g.active]; m.kind=g.KindOf(g.active);
    m.x=p.x; m.y=p.y; m.z=p.z; m.yaw=p.yaw; m.pitch=p.pitch; m.bank=p.bank; m.speed=p.speed; m.vz=p.vz;
    m.steering=g.motion.steering; m.acceleration=g.motion.acceleration; m.rush=std::max(g.boost,g.padBoost>0.?1.:0.);
    m.airborne=g.airborne; m.tumbles=g.flip || g.roll>0. || g.toybox.round.piece>=0 || g.towing || g.framing.hold || g.toybox.open;
    return m;
}

// Where the one who rides along is drawn (IslandGuests.h, measured in the models), his eyes are too: 72 cm over what he sits on, 1.45 m
// over where he stands. Behind a driver he looks past his head. Not in that table: beside the one at the wheel, as far to the other
// side of the middle; is there no seat beside him, then behind him, a little higher.
static Point Beside(const Cabin& c,const Model& ride,int place);
// Where he would look into a headrest, a bulkhead, the neck of a duck or the back of a head from there: he sits up, or leans aside
// (seen and measured in the models with everybody in them).
static const struct { const char* id; int place; Point eye; } Freer[]={
    {"Badeend",1,{.72,.36,3.2}},{"Dubbeldekker",1,{.52,0.,2.3}},{"Tandem",1,{-.53,0.,1.75}},{"Bobslee",1,{-.75,0.,1.12}},{"Dragster",1,{-1.4,.12,1.62}},{"Sleepboot",1,{.95,.62,3.62}},
    {"Vikingschip",1,{-2.54,-.45,1.55}},{"Zweefvliegtuig",1,{.25,.14,1.38}},{"Stuntjet",1,{.45,.16,2.34}},{"SeaRay",1,{1.4,1.1,3.2}},
    {"Badeend",2,{.72,-.36,3.2}},{"Vikingschip",2,{-2.54,.45,1.55}},{"Sleepboot",2,{.8,-.62,3.55}},{"Sleepboot",3,{1.1,-.45,3.62}},{"Bus",3,{2.8,.2,1.65}},{"Schoolbus",3,{1.4,-.3,2.15}},
    {"MonsterTruck",2,{-.15,.21,2.78}},{"MonsterTruck",3,{-.25,-.23,2.78}},{"Dinojeep",2,{-1.04,.36,1.95}},{"Dinojeep",3,{-1.04,-.36,1.95}},{"Tractor",3,{-1.6,.3,2.75}},{"SeaRay",2,{-4.17,-1.13,5.1}},
    {"Ferry",3,{6.6,-1.6,6.5}},{"Treintje",2,{-1.2,-.62,1.75}},{"Treintje",3,{-1.5,.75,1.75}},{"Luchtschip",3,{-.4,0.,2.76}},{"Stuntjet",2,{.75,-.1,2.34}},{"Stuntjet",3,{.45,-.2,2.38}},{"Dragster",2,{-1.5,.45,1.6}},{"Dragster",3,{-1.5,-.45,1.6}},
    {"Hovercraft",3,{-.97,.34,1.95}},{"Pistenbully",3,{.3,-.3,2.3}},{"Gyrocopter",2,{-.4,-.17,1.5}},{"Tecnomar",3,{-1.49,0.,1.85}}
};
// On the back seat he would see two backrests: he leans forward between the two in front, as every child does. In a bus he has a window of
// his own, and where there is no roof he looks over the heads of those two.
static bool Forward(const Cabin& c,const Model& ride,int place,Point& e)
{
    if(place<2 || c.room==Room::Nose) return false;
    if(c.room==Room::Car || c.room==Room::Truck || c.room==Room::Plane || c.room==Room::Heli) {
        const Point one=Beside(c,ride,1);
        if(one.x<c.eye.x-.5 || std::abs(one.y-c.eye.y)<.4) return false;
        e={std::min(one.x,c.eye.x)-.22,(one.y+c.eye.y)*.5+(place==2?.07:-.07),c.eye.z}; return true;
    }
    return false;
}
static Point Beside(const Cabin& c,const Model& ride,int place)
{
    for(const auto& f:Freer) if(f.place==place && c.room!=Room::Nose && !std::strcmp(f.id,ride.id)) return f.eye;
    if(Point e; Forward(c,ride,place,e)) return e;
    if(FGuestPlace at; place>0 && c.room!=Room::Nose && GuestPlaceOf(ride.id,ride.body?ride.body:c.id,nullptr,false,place,at)) {
        if(at.How==EGuest::Stands) return {at.X+.06,at.Y,at.Z+1.45};
        const double back=std::sin(at.Back*Degree)*.62;
        if(at.How==EGuest::Behind) return {std::min(at.X+.08,c.eye.x-.26),at.Y+.17,std::max(at.Z+.80,c.eye.z+.05)};
        return {at.X+.06-std::max(0.,back-.09),at.Y,at.Z+.72};
    }
    if(place<=0 || c.room==Room::Nose) return place<=0?c.eye:Point{c.eye.x,c.eye.y+(place%2?.3:-.3),c.eye.z};
    const double aside=std::abs(c.eye.y);
    if(place==1 && c.beside.z>.01) return {std::min(c.eye.x,c.beside.x+.12),c.beside.y,c.eye.z};
    if(place==1 && aside>.18) return {c.eye.x,-c.eye.y,c.eye.z};
    if(place==1) return {c.eye.x-(ride.length<3.6?.46:.9),aside>.05?0.:.12,c.eye.z+(ride.length<3.6?.14:.1)};
    const double wide=std::max(aside,.3);
    return {c.eye.x-.95,place==2?(c.eye.y<0.?-wide:wide):(c.eye.y<0.?wide:-wide),c.eye.z+(c.own?.03:.3)};
}

// On a skateboard two of them stand close together: never with his eyes in the back of the other one's head.
Point EyeOf(const Cabin& c,const Model& ride,int place)
{
    const Point e=Beside(c,ride,place),d=e-c.eye; const double off=sight::Long(d);
    if(place<=0 || c.room==Room::Nose || off>=.36) return e;
    return off<.05?Point{c.eye.x-.36,c.eye.y,c.eye.z+.05}:c.eye+d*(.36/off);
}

bool Seat::Toggle(const Game& g)
{
    if(!Seated(g)) return false;
    bool& now=wish[Slot(ModelAt(Now(g).model))];
    now=!now; asked=0.; rest=9.; wild=9.;
    return true;
}

// What nobody should see from the inside: a somersault, a roll, the loop out of the toy box, a spin, and work with an arm.
bool Seat::Wild(const Mover& m) const
{
    const bool car=m.kind==Kind::Car;
    return m.tumbles || std::abs(Wrap(m.bank))>(car?.62:1.35) || std::abs(m.pitch)>(car?.72:1.2) || spin>.22 || (car && m.airborne && m.vz<-19.);
}

void Seat::Look(const Game& g,double dx,double dy,bool aims,double toward,double dt)
{
    const bool looked=dx!=0. || dy!=0.;
    points=aims && in>0.;
    if(in<=0.) { headYaw=headPitch=0.; glanceYaw.Set(0.); glancePitch.Set(0.); looks=0.; return; }
    if(aims) {
        // He points, the ride comes round: his eyes are there before it is.
        glanceYaw.Step(Keep(Wrap(toward-yaw.at*Degree),1.1)/Degree,0.,9.,TurnKick/Degree,dt); glanceYaw.vel=Keep(glanceYaw.vel+yaw.vel+bend.vel,TurnMost/Degree)-yaw.vel-bend.vel; headYaw=glanceYaw.at*Degree; headPitch=std::clamp(headPitch+dy,-.55,.5); glancePitch.Set(headPitch/Degree); looks=0.;
    } else {
        headYaw=Keep(headYaw+dx,HeadYaw); headPitch=std::clamp(headPitch+dy,-.75,.62);
        if(looked) { looks=std::abs(Now(g).speed)>1.2?place>0?4.5:1.1:place>0?9.:3.2; glanceYaw.Set(headYaw/Degree); glancePitch.Set(headPitch/Degree); }
    }
    looks=std::max(0.,looks-dt);
}

// Which way in is free: through the window on his own side, through the other one, or from above.
int Seat::Gap(const Game& g,const Stand& frame,const Point& from,const Point& eye) const
{
    if(cabin.room==Room::Nose || cabin.room==Room::Open || cabin.room==Room::Bars || cabin.room==Room::Boat) return 0;
    const int own=eyes.y>.05?1:-1;
    for(const int way:{own,-own}) {
        Point at[4]; Curve(from,eye,way,at);
        const Point home=Place(frame,eye);
        Point was=Place(frame,at[0]);
        bool free=true;
        for(int k=1;k<=8 && free;k++) {
            const double t=k/8.,s=1.-t;
            const Point q=Place(frame,at[0]*(s*s*s)+at[1]*(3.*s*s*t)+at[2]*(3.*s*t*t)+at[3]*(t*t*t));
            // Seen from his own place, which is free: whatever stands beside the window lies between.
            free=k<3 || (sight::Walls(g,home,q,.1)>.98 && sight::Walls(g,was,q,.1)>.98); was=q;
        }
        if(free) return way;
    }
    return 0;
}

void Seat::Curve(const Point& from,const Point& e,int way,Point (&at)[4]) const
{
    const Model& m=ModelAt(std::max(0,model));
    const double half=m.kind==Kind::Plane || m.kind==Kind::Heli?std::clamp(m.length*.055,.75,2.2):m.width*.5;
    at[0]=from; at[3]=e;
    if(way==0) {
        const double back=std::min(1.6,m.length*.3);
        at[1]={e.x-back*1.8,e.y*.5,std::max(from.z*.8,e.z+1.3)}; at[2]={e.x-back*.55,e.y,e.z+.75};
    } else {
        at[1]={e.x-1.6-.12*std::max(0.,-from.x-7.),way*(half+2.1),std::max(e.z+.55,e.z+(from.z-e.z)*.55)};
        at[2]={e.x+.32,way*(half+1.05),e.z+.03};
    }
}

// How high the ride was, so long ago.
double Seat::Been(double ago) const
{
    if(trails<1) return high;
    for(int i=1;i<trails;i++) if(trail[i].x>=ago) { const double k=(ago-trail[i-1].x)/std::max(1e-6,trail[i].x-trail[i-1].x); return trail[i-1].z+(trail[i].z-trail[i-1].z)*std::clamp(k,0.,1.); }
    return trail[trails-1].z;
}

// He falls, and the ground is coming: his eyes brake all the way down to it, no harder than they must, instead of stopping dead with
// the wheels. The ride he sits in is drawn round him, so all he sees of it is that the ground comes up more softly. Down a rock
// at 29 m/s that was a stop within a single picture.
double Seat::Brace(const Game& g,const Mover& p,double off,double low) const
{
    const double vx=p.speed*std::cos(p.yaw),vy=p.speed*std::sin(p.yaw);
    const auto ground=[&](double s,double from) { return std::max(g.Floor(p.x+vx*s,p.y+vy*s,from),-1.); };
    double t=0.,land=p.z;
    if(p.airborne) {
        double h=p.z,v=p.vz; bool hits=false;
        if(v>-4.) return 0.;
        while(t<.7 && !hits) { t+=.02; v-=15.*.02; h+=v*.02; land=ground(t,h-v*.02+.5); hits=land>=h; }
        if(!hits) return 0.;
    } else if(!braces) return 0.;
    // How fast the ground runs up or down under him there, and what he falls more than that.
    const double along=Keep((ground(t+.1,land+.8)-land)/.1,2.+.6*std::abs(p.speed)),down=z.vel-along;
    if(down>-1.5) return 0.;
    const double room=z.at-(land+off-along*t)+low,need=down*down/(2.*std::max(.25,room));
    return braces?need<8.?0.:std::min(need,140.):room<=5.9 && need>=18.?need:0.;
}

Stand Seat::Step(const Game& g,const Stand& real,double pivot,const sight::Scene& scene,double dt)
{
    Mover p=Now(g); Stand drawn=real;
    // A looping he sees from beside (IslandWagens.cpp). On the way out there his eyes stay as high as it began, looking ahead, and do not
    // shoot up along with the nose.
    const bool loops=p.kind==Kind::Plane && !g.wens.oud && p.who==int(g.active) && g.wagens.loop>=0.;
    if(loops) {
        if(!looped) { floats=0.; rises=in>0.?z.vel:0.; }
        nose*=std::exp(-2.5*std::max(0.,dt)); wing*=std::exp(-2.5*std::max(0.,dt));
        const double up=p.z-g.wagens.loopZ; p.z-=up; p.vz=rises; drawn.z-=up; drawn.yaw=p.yaw; drawn.pitch=nose; drawn.roll=wing;
    } else { nose=Keep(real.pitch,1.); wing=Keep(Wrap(real.roll),1.); }
    plain=loops?in>=1. || in<=0.?1.:std::min(1.,plain+3.*std::max(0.,dt)):in<=0. || in>=1.?0.:std::max(0.,plain-2.*std::max(0.,dt));
    // (He was going up already: that dies out, it does not stop dead.)
    looped=loops;
    if(in<=0.) floats=rises=0.; else if(floats!=0. || rises!=0.) { const double h=std::max(0.,dt); floats+=rises*h; rises*=std::exp(-1.8*h); if(!loops) floats*=std::exp(-2.*h); p.z+=floats; drawn.z+=floats; }
    const Kind kind=p.kind; const Model& type=ModelAt(p.model);
    const bool sits=Seated(g),car=kind==Kind::Car,air=kind==Kind::Plane || kind==Kind::Heli,boat=kind==Kind::Boat;
    const bool swap=p.who!=ride || p.model!=model || p.place!=place;
    const double jump=std::hypot(drawn.x-body.x,drawn.y-body.y);
    const bool cut=scene.cut || dt<=0. || fresh || swap || jump>6.+3.*std::abs(p.speed)*std::max(0.,dt);
    if(swap) { cabin=CabinOf(type); model=p.model; place=p.place; eyes=EyeOf(cabin,type,place); if(ride==int(Foot) || !sits) in=0.; rest=0.; wild=0.; }
    const bool boarded=swap;
    ride=p.who; fresh=false;
    asked+=dt; rest+=dt;
    // How fast it really turns.
    const double turn=cut || dt<=0.?0.:Keep(Wrap(p.yaw-wasYaw)/dt,12.);
    wasYaw=p.yaw;
    turning=cut?0.:turning+(turn-turning)*Part(10.,dt);
    spin=std::abs(turning)>2.9?spin+dt:0.;
    away=sits && Wild(p);
    wild=away?0.:wild+dt;

    // ---- In or out. He sits down first, and after something wild it waits until that is over.
    const bool goes=Wants(g) && !boarded && rest>1.05 && wild>(asked<1.?.0:.9);
    if(cut && !scene.snap && (swap || dt<=0.)) in=dt<=0. && Wants(g) && !away?1.:0.;
    // Back by itself it takes the time that the distance asks for: behind a jet the lens is far away. And the further the one
    // picture looks another way than the other, the longer it takes: nobody is swung round.
    const double time=std::max(asked<1.2?.5+std::clamp((type.length-9.)*.012,0.,.35):std::clamp(std::sqrt(6.*reach/45.),.75,2.4),std::abs(Wrap(apart))*1.5/((asked<1.2?230.:135.)*Degree));
    if(goes!=on) on=goes;
    if((in<=0. && on) || (in>=1. && !on)) moves=true;
    // He changes his mind halfway: the picture slows down and turns, it does not bounce back.
    const double go=(on?1.:-1.)/time;
    pace=in<=0. || in>=1.?go:pace+std::clamp(go-pace,-9.*dt/time,9.*dt/time);
    if(dt>0.) in=std::clamp(in+pace*dt,0.,1.);
    if(dt<=0.) rest=wild=9.;

    // ---- The cabin: where the ride is, without what shakes it. All in one place, so what he sees around him never slides about.
    const double speed=std::abs(p.speed),vx=p.speed*std::cos(p.yaw),vy=p.speed*std::sin(p.yaw);
    if(cut || in<=0.) {
        x.Set(drawn.x,vx); y.Set(drawn.y,vy); z.Set(drawn.z,p.vz); yaw.Set(drawn.yaw/Degree,turning/Degree); turned=drawn.yaw/Degree;
        pitch.Set(drawn.pitch/Degree); roll.Set(Wrap(drawn.roll)/Degree); nod.Set(0.); rock.Set(0.); bend.Set(0.);
        braces=false; pull=push=0.; lead=0.; rise=p.vz; sway={}; fov=cabin.fov+9.*Soft(1.9,1.2,shape);
    } else {
        // A wall stops the ride in one step. He goes on for a hand's breadth, softly.
        x.Step(drawn.x,20.,dt); y.Step(drawn.y,20.,dt);
        const double loose=.55; x.at=std::clamp(x.at,drawn.x-loose,drawn.x+loose); y.at=std::clamp(y.at,drawn.y-loose,drawn.y+loose);
        // Falling and the ground is near: it already slows down, instead of stopping dead with the wheels. Nobody inside sees that
        // the ride is drawn a little higher than it is.
        double going=(drawn.z-high)/dt;
        going=Keep(going,std::max(3.,speed*.5)+std::abs(p.vz));
        rise+=(going-rise)*Part(p.airborne?30.:9.,dt);
        double heads=rise,goal=drawn.z;
        if(!boat) {
            // His eyes take the road as a pencil would that is drawn over it once: what is just behind him and what comes in the
            // next third of a second, averaged. So he is on his way up before the wheels are, and a kerb is a slope to him.
            const double even=(car?1.:Soft(30.,5.,p.z-g.Floor(p.x,p.y,p.z)))*Soft(1.,4.,speed+std::abs(p.vz));
            if(even>0.) {
                double sum=0.,slope=0.,h=p.z,climb=p.airborne?p.vz:rise; bool wall=false;
                for(int k=1;k<Looks;k++) {
                    const double t=k*Every,way=p.yaw+Keep(turning,1.5)*t*.5,part=.5+.5*std::cos(Pi*k/Looks),edge=.5*Pi/Looks*std::sin(Pi*k/Looks)/Every;
                    const double falls=air?h+climb*Every:h+climb*Every-.5*15.*Every*Every;
                    const double land=std::max(g.Floor(p.x+p.speed*std::cos(way)*t,p.y+p.speed*std::sin(way)*t,h+.5+speed*Every*.8),-1.);
                    wall|=land-h>.35+speed*Every*.9;                    // a cliff he will not climb
                    const double next=wall?h:std::max(land,falls);
                    climb=(next-h)/Every; h=next;
                    sum+=part*(h-p.z); slope+=edge*(h-p.z);
                    const double before=Been(t)-drawn.z;
                    sum+=part*before; slope-=edge*before;
                }
                goal+=even*sum/Looks; heads+=even*(slope/Looks-heads);
            }
        }
        // High in the air nothing is near enough to see a jolt by, and there he stays where the plane is. Close to the ground it is soft.
        const double over=air?std::max(0.,p.z-g.Floor(p.x,p.y,p.z)):0.,loft=Soft(5.,30.,over);
        const double far=std::abs(goal-z.at)/(air?1.:.32);
        const double firm=1.+.6*std::min(4.,far*far);
        const double brace=car?Brace(g,p,drawn.z-p.z,.36):0.; braces=brace>0.;
        if(braces) { z.vel+=brace*dt; z.at+=z.vel*dt; }
        else z.Step(goal,heads,boat?2.4*(1.+.35*std::min(3.,far*far)):air?Mix(6.,9.,loft):10.*(1.+.35*std::min(3.,far*far)),(boat?9.:air?Mix(26.,60.,loft):30.)*firm,dt);
        // Never far off: near the end of what there is he is taken along, more and more firmly.
        const double low=air?std::min(2.,.5+.8*over):.65,top=air?2.:1.6,off=z.at-drawn.z;
        const double ease=boat?.85:.6;                                           // a boat on the waves may rise and fall round him
        if(braces) {} else if(off<-ease*low) z.vel+=std::max(0.,rise+(-ease*low-off)*6.-z.vel)*Part(10.,dt); else if(off>ease*top) z.vel+=std::min(0.,rise+(ease*top-off)*6.-z.vel)*Part(10.,dt);
        const double hard=std::clamp(eyes.z-.25,low,low+.5)+(air?Soft(1.,4.,over):0.);             // his eyes stay above the ground, whatever happens
        if(!braces && off<-low) z.vel+=std::max(0.,rise+8.*(-low-off)+2.-z.vel)*Part(24.,dt);
        if(off<-hard) { z.at=drawn.z-hard; z.vel=std::max(z.vel,rise); } else if(off>top) { z.at=drawn.z+top; z.vel=std::min(z.vel,rise); }
        turned+=Wrap(drawn.yaw-turned*Degree)/Degree;
        yaw.Step(turned,Keep(turning,1.75)/Degree,car?9.:7.,TurnKick/Degree,dt); 
        // On the spot a small car whirls round faster than anybody likes to look: his eyes follow at their own pace.
        const double late=std::abs(turned-yaw.at);
        yaw.vel=Keep(yaw.vel,TurnMost/Degree-std::abs(bend.vel)+std::min(60.,1.2*std::max(0.,late-50.)));
        // At the edge of the world his ride is turned round in one step: his eyes come after it.
        if(late>200.) yaw.at=turned+(yaw.at>turned?200.:-200.);
        // Up and down hill he goes along, slowly. In the air the nose of a car may drop without him.
        const double steep=drawn.pitch/Degree;
        const double wants=car?(p.airborne?.3*steep:steep>0.?.86*steep:steep):boat?.3*steep:kind==Kind::Plane?.72*steep:.4*steep;
        pitch.Step(wants,0.,car?(p.airborne?1.6:3.6):boat?1.1:2.2,NodKick/Degree,dt); pitch.vel=Keep(pitch.vel,NodMost/Degree);
        const double lean=Wrap(drawn.roll)/Degree;
        roll.Step(car?Band(lean,.22,RollCar/Degree):boat?Band(lean,.18,RollBoat/Degree):Band(lean,.2,RollAir/Degree),0.,car?2.6:boat?1.:1.7,90.,dt);
        // And what is left of it, the dashboard shows: it nods and rocks a little before his eyes.
        nod.Step(Band(steep-pitch.at,.5,car?1.6:boat?3.4:2.6),0.,car?8.:3.4,220.,dt);
        rock.Step(Band(lean-roll.at,car?.45:.4,car?1.8:boat?4.:5.),0.,car?7.:3.2,220.,dt);
    }
    high=drawn.z;
    if(cut) trails=0;
    for(int i=0;i<trails;i++) trail[i].x+=std::max(0.,dt);
    if(trails<1 || trail[0].x>.007) { for(int i=std::min(trails,Trail-1);i>0;i--) trail[i]=trail[i-1]; trail[0]={0.,0.,drawn.z}; trails=std::min(trails+1,Trail); }
    if(in<=0.) { body=real; hinge=pivot; return real; }
    // It leans round its own middle, as it does without him. A car that starts to fly has another one: that comes slowly.
    hinge=cut?pivot:hinge+(pivot-hinge)*Part(4.,dt); pivot=hinge;
    const auto stand=[&](double px,double py,double pz,double way,double nose,double wing) {
        const Point was=Place({0.,0.,0.,drawn.yaw,drawn.pitch,drawn.roll},{0.,0.,pivot}),now=Place({0.,0.,0.,way,nose,wing},{0.,0.,pivot});
        return Stand{px+was.x-now.x,py+was.y-now.y,pz+was.z-now.z,way,nose,wing};
    };
    soft=stand(x.at,y.at,z.at,yaw.at*Degree,(pitch.at+nod.at)*Degree,(roll.at+rock.at)*Degree);
    // On the way out the ride goes back to how it really is, before he sees it from behind.
    const double u=on?1.:Soft(0.,.9,in);
    body=u>=1.?soft:stand(Mix(drawn.x,x.at,u),Mix(drawn.y,y.at,u),Mix(drawn.z,z.at,u),drawn.yaw+Wrap(soft.yaw-drawn.yaw)*u,Mix(drawn.pitch,soft.pitch,u),drawn.roll+Wrap(soft.roll-drawn.roll)*u);
    if(loops) body={real.x+(soft.x-drawn.x)*u,real.y+(soft.y-drawn.y)*u,real.z+(soft.z-drawn.z)*u,real.yaw,real.pitch,real.roll};

    // ---- His head. Into the bend before the ride goes there, and a little aside and back when it pulls.
    const double fast=Soft(0.,67.,speed),rush=p.rush;
    const double wheel=car?p.steering:Keep(turning*.8,1.);
    const double into=(p.speed<-.5?0.:1.)*Keep(8.*wheel*Soft(1.5,9.,speed)+7.*Keep(turning,1.4),car?12.:9.);
    bend.Step(into,0.,2.6,120.,dt); lead=bend.at*Degree;
    const double drag=Keep(car?p.acceleration*.0016:0.,.014),side2=Keep(turning*p.speed*.0011,.016);
    pull+=(drag-pull)*Part(3.,dt); push+=(side2-push)*Part(3.,dt);
    // Back to the road by itself, after he looked round.
    if(looks<=0. && !points) {
        glanceYaw.Step(0.,0.,4.,TurnKick/Degree,dt); glancePitch.Step(0.,0.,4.,NodKick/Degree,dt);
        glanceYaw.vel=Keep(glanceYaw.vel+yaw.vel+bend.vel,TurnMost/Degree)-yaw.vel-bend.vel;
        headYaw=glanceYaw.at*Degree; headPitch=glancePitch.at*Degree;
    }
    // Looking over his shoulder he leans past his own headrest.
    const double back=Soft(1.2,2.3,std::abs(headYaw));
    const Point goal{-pull+.10*back,-push+(headYaw>0.?.13:-.05)*back,.02*back};
    sway=sway+(goal-sway)*Part(9.,dt);
    // A narrow picture, two of them side by side on one screen: a wider lens, or he looks through a letter box.
    const double narrow=Soft(1.9,1.2,shape);
    const double angle=cabin.fov+9.*narrow+5.*fast+3.*rush;
    fov+=std::clamp((angle-fov)*Part(2.2,dt),-LensMost*dt,LensMost*dt);
    return body;
}

void Seat::Hand(const Game& g,sight::Chase& chase)
{
    const int now=Seated(g)?Now(g).who:int(Foot);
    if(seated!=int(Foot) && seated!=now) chase.Adopt(last.eye,last.yaw,last.pitch,last.fov);
    if(seated!=now) seated=int(Foot);
}

sight::Lens Seat::View(const Game& g,const sight::Lens& outside)
{
    seated=int(Foot);
    const bool sits=Seated(g);
    if(in<=0. || !sits) { apart=sits?Wrap(yaw.at*Degree-outside.yaw):0.; reach=sits?sight::Long(Place(body,eyes+lift)-outside.eye):0.; return outside; }
    seated=Now(g).who;
    sight::Lens own=outside;
    own.eye=Place(soft,eyes+lift+sway);
    // The horizon is his own and not that of the ride: what the ride does more than his eyes shows in the cabin round him.
    own.yaw=Wrap(yaw.at*Degree+lead+headYaw);
    const double ahead=std::cos(headYaw);
    own.pitch=pitch.at*Degree*ahead+roll.at*Degree*-std::sin(headYaw)+cabin.tilt+headPitch;
    own.roll=roll.at*Degree*ahead+pitch.at*Degree*std::sin(headYaw)*.6; own.fov=fov; own.clip=.045;
    apart=Wrap(own.yaw-outside.yaw); reach=sight::Long(own.eye-outside.eye);
    if(in>=1.) return last=own;
    const double u=Soft(0.,1.,in);
    // The way there runs beside a ride that stands upright, however this one lies at the moment.
    const Stand frame{soft.x,soft.y,soft.z,soft.yaw,Keep(soft.pitch,.3),0.};
    const Point from=Own(frame,outside.eye),to=Own(frame,own.eye);
    if(moves) { moves=false; side=Gap(g,frame,from,to); }
    Point at[4]; Curve(from,to,side,at);
    if(const double even=Soft(0.,1.,plain);even>0.) { at[1]=at[1]*(1.-even)+(from*(2./3.)+to*(1./3.))*even; at[2]=at[2]*(1.-even)+(from*(1./3.)+to*(2./3.))*even; }           // out of a looping straight to the still picture beside it
    const double t=u,s=1.-t;
    sight::Lens out=own;
    out.eye=Place(frame,at[0]*(s*s*s)+at[1]*(3.*s*s*t)+at[2]*(3.*s*t*t)+at[3]*(t*t*t));
    out.yaw=Wrap(outside.yaw+Wrap(own.yaw-outside.yaw)*u); out.pitch=Mix(outside.pitch,own.pitch,u); out.roll=Mix(outside.roll,own.roll,u); out.fov=Mix(outside.fov,own.fov,u);
    if(const double even=Soft(0.,1.,plain);even>0. && Now(g).kind==Kind::Plane) {
        // Out of his seat into a looping: the plane goes up while the picture is still on its way. From the moment there is room between
        // the two it stands as far from the middle as it will in the picture beside it; or he would see it leave over the top.
        const Mover p=Now(g); const Point middle{p.x,p.y,p.z+1.};
        const auto angle=[&](const Point& from_) { return std::atan2(middle.z-from_.z,std::hypot(middle.x-from_.x,middle.y-from_.y)); };
        const double size=ModelAt(p.model).length,part=even*Soft(.7*size,2.2*size,sight::Long(middle-out.eye));
        out.pitch=Mix(out.pitch,angle(out.eye)+outside.pitch-angle(outside.eye),part);
    }
    out.clip=Mix(outside.clip,.045,Soft(0.,.45,u));
    out.cut=outside.cut;
    // No room beside it, and a roof over his head: then the picture begins where his eyes are, and nothing of the roof is in it.
    if(side==0 && cabin.room!=Room::Nose && cabin.room!=Room::Open && cabin.room!=Room::Bars && cabin.room!=Room::Boat) {
        const Point d=own.eye-out.eye,way=sight::Along(out.yaw,out.pitch);
        out.clip=std::max(out.clip,d.x*way.x+d.y*way.y+d.z*way.z);
    }
    return last=out;
}

// ---------------------------------------------------------------- on his own feet
bool Eyes::Free(const Game& g)
{
    return g.active==Foot && !g.Hauled() && !g.space.Busy() && !g.framing.hold && !g.toybox.open && g.toybox.round.piece<0 &&
        !(g.riding>=0 && g.chutes[size_t(g.riding)].called) && !g.Swinging() && !g.Lifting();
}

bool Eyes::Toggle(const Game& g)
{
    if(!Free(g)) return false;
    wish=!wish; asked=0.; rest=9.;
    return true;
}

void Eyes::Look(const Game& g,double dx,double dy,double dt)
{
    if(in<=0.) { pitch=-.05; nod.Set(pitch/Degree); looks=0.; return; }
    if(dx!=0. || dy!=0.) looks=g.Swimming() || g.skydive || g.chute?6.:3.;
    if(dy!=0.) { pitch=std::clamp(pitch+dy*1.15,-1.2,1.05); nod.Set(pitch/Degree); }
    looks=std::max(0.,looks-dt);
}

sight::Lens Eyes::View(const Game& g,const sight::Lens& outside,double toward,const sight::Lens* before,const sight::Scene& scene,double shape,double dt)
{
    const Pose& p=g.Player();
    const bool foot=g.active==Foot,free=Free(g);
    const Point here{p.x,p.y,p.z};
    const double speed=std::abs(p.speed),leap=sight::Long(here-at0); at0=here;
    const bool cut=scene.cut || dt<=0. || fresh || leap>6.+3.*(speed+std::abs(p.vz))*std::max(0.,dt);
    asked+=dt; rest=free?rest+dt:0.;
    if(!foot) { in=0.; fresh=true; return outside; }
    const bool goes=wish && free && (rest>.6 || asked<1. || before);
    if(cut && !scene.snap) in=wish && free?1.:0.;
    if(in<=0. && !goes && !before) { fresh=false; over=false; pace=0.; body=p.yaw; if(cut) fresh=false; x.Set(p.x); y.Set(p.y); z.Set(p.z,p.vz); return outside; }

    // ---- Where his eyes are.
    const double depth=g.Under();
    const bool swims=g.Swimming(),slides=g.Sliding();
    const double big=tall/1.2,wants=swims?Mix(1.16,.62,Soft(.12,.6,depth))*std::min(big,1.3):slides?.62*big:g.skydive?.75:g.throne>.1?1.42*big:tall;
    if(cut || (in<=0. && !before) || fresh) {
        x.Set(p.x,p.speed*std::cos(p.yaw)); y.Set(p.y,p.speed*std::sin(p.yaw)); z.Set(p.z,p.vz); high.Set(wants); rise=p.vz; slope=0.; was=p.z; body=toward; fov=78.+9.*Soft(1.9,1.2,shape);
        fresh=false;
    } else {
        const double keep=slides || g.skydive || g.chute?.45:.13;
        x.Step(p.x,22.,dt); y.Step(p.y,22.,dt); x.at=std::clamp(x.at,p.x-keep,p.x+keep); y.at=std::clamp(y.at,p.y-keep,p.y+keep);
        const double going=Keep((p.z-was)/dt,std::max(3.,speed)+std::abs(p.vz)); was=p.z;
        rise+=(going-rise)*Part(g.airborne?28.:5.,dt);
        // He falls and the ground is near: his knees already bend.
        double heads=rise;
        if(g.airborne && rise<-2. && !g.chute) { const double ahead=std::clamp(-rise/48.,.10,.34),floor=std::max(g.Floor(p.x+x.vel*ahead,p.y+y.vel*ahead,p.z),-1.); heads=std::min(0.,std::max(p.z+rise*ahead*.5,floor)-p.z)/(ahead*.5); }
        const double far=std::abs(p.z-z.at)/.3;
        z.Step(p.z,heads,g.airborne?11.:swims?5.:7.,(g.airborne?52.:34.)*(1.+.6*std::min(4.,far*far)),dt);
        z.at=std::clamp(z.at,p.z-.62,p.z+.75);
        high.Step(wants,0.,6.,20.,dt);
        const double up=std::atan2(z.vel,std::max(2.5,speed));
        slope+=(Keep(g.airborne?0.:up,.45)-slope)*Part(1.6,dt);
        body=Wrap(body+Wrap(toward-body)*Part(9.,dt));
        fov+=std::clamp((78.+9.*Soft(1.9,1.2,shape)+3.*Soft(3.,8.,speed)-fov)*Part(2.,dt),-sight::LensMost*dt,sight::LensMost*dt);
    }
    // Back to the horizon by itself while he walks.
    if(looks<=0. && (speed>.8 || slides)) { nod.Step((-.05+.45*slope+(slides?.45*p.pitch:0.))/Degree,0.,1.6,60.,dt); nod.vel=Keep(nod.vel,30.); pitch=nod.at*Degree; } else nod.vel=0.;

    // ---- In or out.
    if(before && in<=0.) { from=*before; over=true; pace=0.; }
    if(!goes && in>0.) over=false;
    const double time=over?.75:.5,go=(goes?1.:-1.)/time;
    pace=in<=0. || in>=1.?go:pace+std::clamp(go-pace,-9.*dt/time,9.*dt/time);
    if(dt>0. && !cut) in=std::clamp(in+pace*dt,0.,1.);
    if(in>=1.) over=false;

    sight::Lens own=outside;
    own.eye={x.at,y.at,z.at+high.at};
    own.yaw=toward; own.pitch=pitch; own.roll=0.; own.fov=fov; own.clip=.045;
    if(cut) own.cut=outside.cut;
    if(in<=0.) return outside;
    if(in>=1.) return last=own;
    const sight::Lens& start=over?from:outside;
    const double u=Soft(0.,1.,in);
    sight::Lens out=own;
    // From behind he comes in over his own shoulder.
    const Point d=own.eye-start.eye;
    out.eye=start.eye+d*u; out.eye.z+=.16*std::sin(Pi*u)*std::min(1.,sight::Long(d));
    out.yaw=Wrap(start.yaw+Wrap(own.yaw-start.yaw)*u); out.pitch=Mix(start.pitch,own.pitch,u); out.roll=Mix(start.roll,0.,u); out.fov=Mix(start.fov,own.fov,u); out.clip=Mix(start.clip,.045,Soft(.3,1.,u));
    return last=out;
}

// ---------------------------------------------------------------- carried by something else
void Perch::Look(double dx,double dy,double dt)
{
    if(in<=0.) { headYaw=headPitch=looks=0.; glanceYaw.Set(0.); glancePitch.Set(0.); return; }
    if(dx!=0. || dy!=0.) {
        looks=2.6; headYaw=std::clamp(headYaw+dx,-HeadYaw,HeadYaw); headPitch=std::clamp(headPitch+dy*1.1,-1.1,.95);
        glanceYaw.Set(headYaw/Degree); glancePitch.Set(headPitch/Degree);
    }
    looks=std::max(0.,looks-dt);
    if(looks<=0.) { glanceYaw.Step(0.,0.,2.2,170.,dt); glancePitch.Step(0.,0.,2.2,110.,dt); headYaw=glanceYaw.at*Degree; headPitch=glancePitch.at*Degree; }
}

sight::Lens Perch::View(const Carrier& c,int kind,const sight::Lens& outside,double shape,double dt)
{
    const double flat=std::hypot(c.ahead.x,c.ahead.y);
    asked+=dt; rest+=dt;
    if(c.who!=who) { who=c.who; fresh=true; in=was=0.; away=false; upright=9.; }
    // Upside down, or straight down: no young child should have that before his eyes. A moment later he is back in his seat by himself.
    const bool over=c.wild || c.up.z<.34 || (c.ahead.z<-.93 && kind==0);
    upright=over?0.:upright+dt;
    if(over) away=true; else if(upright>.8 && c.up.z>.8) away=false;
    const bool goes=wish[kind] && !away && (rest>.5 || asked<1.);

    // ---- Where his eyes are, and which way his seat points.
    const Point eye=c.at+c.up*c.high+c.ahead*.10;
    const double heads=flat>.22?std::atan2(c.ahead.y,c.ahead.x):yaw.at*Degree;
    const double leans=std::asin(std::clamp(c.ahead.z,-1.,1.));
    // How far it leans over, seen along the way it goes.
    const Point side{-std::sin(heads),std::cos(heads),0.};
    const double tips=std::atan2(side.x*c.up.x+side.y*c.up.y,std::max(.2,c.up.z*std::cos(leans)-(std::cos(heads)*c.up.x+std::sin(heads)*c.up.y)*std::sin(leans)));
    const double lean=c.steps>.5?0.:std::clamp(tips*.5,-14.*Degree,14.*Degree), dip=(-.05+leans*(c.steps>.5?.35:.74))/Degree;
    const double lens=79.+9.*Soft(1.9,1.2,shape);
    const bool far=sight::Long(eye-Point{x.at,y.at,z.at})>3.;
    if(fresh || dt<=0. || far) {
        x.Set(eye.x); y.Set(eye.y); z.Set(eye.z); yaw.Set(heads/Degree); nod.Set(dip); roll.Set(lean/Degree); wasYaw=heads; rate=0.; wasZ=eye.z; rise=0.; fov=lens; fresh=false;
    } else {
        const double give=c.steps>.5?.10:.05;
        x.Step(eye.x,30.,dt); y.Step(eye.y,30.,dt); x.at=std::clamp(x.at,eye.x-give,eye.x+give); y.at=std::clamp(y.at,eye.y-give,eye.y+give);
        const double going=std::clamp((eye.z-wasZ)/dt,-45.,45.); wasZ=eye.z;
        rise+=(going-rise)*Part(c.steps>.5?2.4:26.,dt);
        z.Step(eye.z,rise,c.steps>.5?3.2:24.,c.steps>.5?30.:240.,dt);
        const double play=c.steps>.5?.30:.10; z.at=std::clamp(z.at,eye.z-play,eye.z+play);
        const double turning=std::clamp(Wrap(heads-wasYaw)/dt,-3.6,3.6); wasYaw=heads;
        rate+=(turning-rate)*Part(9.,dt);
        // Along with the seat, and a little into the bend that comes.
        const bool loose=c.loose>.5;
        const double lags=Wrap(heads-yaw.at*Degree),goal=yaw.at+(lags+(loose?0.:Keep(rate*.22,.26)))/Degree;
        yaw.Step(goal,loose?0.:rate/Degree,loose?3.4:6.5,(loose?.62:1.)*TurnKick/Degree,dt);
        yaw.vel=Keep(yaw.vel,(loose?Mix(.46,.60,Soft(.7,1.6,std::abs(lags))):1.)*TurnMost/Degree);
        nod.Step(dip,0.,4.4,2.*NodKick/Degree,dt); nod.vel=Keep(nod.vel,1.6*NodMost/Degree);
        roll.Step(lean/Degree,0.,4.,90.,dt); roll.vel=Keep(roll.vel,30.);
        fov+=std::clamp((lens-fov)*Part(2.,dt),-LensMost*dt,LensMost*dt);
    }
    // ---- In or out.
    const double go=(goes?1.:-1.)/(away?.5:.7);
    pace=in<=0. || in>=1.?go:pace+std::clamp(go-pace,-20.*dt,20.*dt);
    if(dt>0.) in=std::clamp(in+pace*dt,0.,1.);
    // From the far side of a rocket nobody flies in through its wall: that is another picture, at once.
    bool jumps=false;
    if(sight::Long(outside.eye-eye)>25.) { const double to=goes?1.:0.; jumps=(to>.5)!=(was>.5); in=to; }
    was=in;
    if(in<=0.) { sight::Lens out=outside; out.cut|=jumps; return out; }
    sight::Lens own=outside; own.cut|=jumps;
    own.eye={x.at,y.at,z.at}; own.yaw=Wrap(yaw.at*Degree+headYaw); own.pitch=std::clamp(nod.at*Degree*(1.-.6*std::min(1.,std::abs(headYaw)))+headPitch,-1.35,1.2);
    own.roll=roll.at*Degree*std::max(0.,1.-std::abs(headYaw)); own.fov=fov; own.clip=.045;
    if(in>=1.) return last=own;
    const double u=Soft(0.,1.,in);
    sight::Lens out=own;
    out.eye=outside.eye+(own.eye-outside.eye)*u;
    out.yaw=Wrap(outside.yaw+Wrap(own.yaw-outside.yaw)*u); out.pitch=Mix(outside.pitch,own.pitch,u); out.roll=Mix(outside.roll,own.roll,u); out.fov=Mix(outside.fov,own.fov,u); out.clip=Mix(outside.clip,.045,Soft(.4,1.,in));
    return last=out;
}
}
}
