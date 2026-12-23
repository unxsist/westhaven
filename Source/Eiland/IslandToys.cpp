// Loose things: cones, crates, barrels, balls, pins. What they weigh and are made of, when one counts as knocked over,
// and when it goes back to where it stood. How they move is in IslandBody.cpp. No engine types.
#include "IslandInner.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace toys
{
using namespace body;
// From the ground up, as the model stands there. `middle` is the centre of mass, `sink` how deep it floats.
struct Stuff { Form form; double middle,mass,power,friction,bounce,roll,sink,drag; };
const Stuff& Of(Toy kind)
{
    static const Stuff table[int(Toy::Count)]={
        {LatheForm({{.34,0.},{.34,.06},{.05,.82}}),.2,.004,2.,.6,.3,.02,.55,.014},                 // Cone
        {BoxForm({.5,.5,.5},{0.,0.,.5}),.5,.022,3.,.52,.22,0.,.5,.004},                             // Box
        {LatheForm({{.3,0.},{.335,.2},{.335,.7},{.3,.9}}),.45,.02,2.,.5,.34,.014,.24,.005},         // Barrel
        {BallForm(.6,{0.,0.,.6}),.6,.0016,2.,.6,.74,.02,.1,.09},                                    // Ball
        {LatheForm({{.13,0.},{.335,.43},{.2,1.2},{.12,1.35}}),.65,.012,2.,.5,.4,.03,.35,.005},        // Pin
        {BoxForm({.675,.45,.42},{0.,0.,.42}),.42,.14,3.,.55,.06,0.,.55,.003},                       // Bale
        {BoxForm({.33,.38,.53},{0.,0.,.53}),.46,.013,2.,.5,.25,0.,.4,.006},                         // Bin
        {LatheForm({{.33,0.},{.43,.08},{.43,.18},{.33,.26}}),.13,.012,3.,.75,.45,.012,.75,.004},    // Tyre
        {BallForm(1.,{0.,0.,1.}),1.,.007,2.,.6,.66,.035,.12,.03},                                   // Football
        {BoxForm({.8,.52,.42},{0.,0.,.5}),.36,.016,2.,.55,.4,0.,.22,.03},                           // Duck
        {LatheForm({{.3,0.},{.335,.2},{.335,.7},{.3,.9}}),.45,.16,3.,.5,.2,.014,.86,.002},          // Fuel
        {BoxForm({.17,.6,1.2},{0.,0.,1.2}),1.2,.05,3.,.5,.05,0.,.5,.003},                           // Domino
        {BoxForm({2.7,.5,.07},{0.,0.,.07}),.07,.09,3.,.7,.1,0.,.5,.003},                            // Plank
        {BallForm(1.,{0.,0.,1.}),1.,2.6,3.,.5,.1,.02,0.,.0005},                                     // Wrecker
        // Out of the toy box: blocks that are twice as long as they are high, and painted dominoes.
        {BoxForm({.6,.3,.3},{0.,0.,.3}),.3,.016,3.,.62,.12,0.,.4,.004},{BoxForm({.6,.3,.3},{0.,0.,.3}),.3,.016,3.,.62,.12,0.,.4,.004},
        {BoxForm({.6,.3,.3},{0.,0.,.3}),.3,.016,3.,.62,.12,0.,.4,.004},{BoxForm({.6,.3,.3},{0.,0.,.3}),.3,.016,3.,.62,.12,0.,.4,.004},
        {BoxForm({.17,.6,1.2},{0.,0.,1.2}),1.2,.05,3.,.5,.05,0.,.5,.003},{BoxForm({.17,.6,1.2},{0.,0.,1.2}),1.2,.05,3.,.5,.05,0.,.5,.003},
        {BoxForm({.17,.6,1.2},{0.,0.,1.2}),1.2,.05,3.,.5,.05,0.,.5,.003},{BoxForm({.17,.6,1.2},{0.,0.,1.2}),1.2,.05,3.,.5,.05,0.,.5,.003},
        {BoxForm({.17,.6,1.2},{0.,0.,1.2}),1.2,.05,3.,.5,.05,0.,.5,.003}};
    return table[int(kind)];
}
// The sound it makes, as an index for CrashSounds: 0 wood, 1 metal, 2 rubber and straw, 3 a ball, 4 a pin.
int Voice(Toy kind)
{
    switch(kind) {
    case Toy::Box: case Toy::Domino: case Toy::Plank: return 0;
    case Toy::BrickRed: case Toy::BrickYellow: case Toy::BrickBlue: case Toy::BrickGreen: return 0;
    case Toy::DominoRed: case Toy::DominoYellow: case Toy::DominoGreen: case Toy::DominoBlue: case Toy::DominoPink: return 0;
    case Toy::Barrel: case Toy::Fuel: case Toy::Bin: return 1;
    case Toy::Ball: case Toy::Football: case Toy::Duck: return 3;
    case Toy::Pin: return 4;
    case Toy::Wrecker: return 5;
    default: return 2;
    }
}
Vec Centre(const Prop& p)
{
    return {p.x,p.y,p.z+Of(p.kind).middle*p.size};
}
}

double ToyMiddle(Toy kind) { return toys::Of(kind).middle; }
int ToyVoice(Toy kind) { return toys::Voice(kind); }

void Game::Lay(int prop,double pitch,double bank)
{
    Prop& p=props[size_t(prop)];
    p.q=p.hq=body::Attitude(p.hyaw,pitch,bank);
}
int Game::AddWrecker(double x,double y,double z,double length,double size)
{
    // It hangs still at the end of its chain. The hook of the chain is on top of the ball.
    const int i=AddProp(Toy::Wrecker,x,y,0.,size,-1,z-length-2.*size);
    props[size_t(i)].held=true;
    hooks.push_back({i,x,y,z,length});
    return i;
}
int Game::AddSeesaw(double x,double y,double yaw,double size)
{
    const double floor=Floor(x,y,1000.),up=.62*size;
    const int i=AddProp(Toy::Plank,x,y,yaw,size,-1,floor+up);
    props[size_t(i)].held=true;
    Lay(i,-std::asin(std::min(.9,(up+.02)/(2.7*size))),0.);       // one end lies on the ground
    hooks.push_back({i,x,y,floor+up+.07*size,0.});
    return i;
}

// Every toy gets its weight once. They start asleep, as they were put down.
void Game::Unpack()
{
    for(;unpacked<props.size();++unpacked) if(!props[unpacked].gone) Weigh(int(unpacked));
}
void Game::Weigh(int i)
{
    {
        Prop& p=props[size_t(i)];
        const toys::Stuff& s=toys::Of(p.kind);
        body::Form f=s.form;
        if(f.type==body::Form::Lathe) for(body::Ring& r:f.ring) r.z-=s.middle;
        else f.off.z-=s.middle;
        f.Grow(p.size);
        const double mass=s.mass*std::pow(p.size,s.power);
        p.body=bodies.Add(body::Tag::Toy,i,f,mass,toys::Centre(p),p.q);
        if(p.kind==Toy::Duck) {
            body::Form head=body::BallForm(.4,{.62,0.,1.3-s.middle});
            head.Grow(p.size);
            bodies.Join(p.body,head,mass);
        }
        body::Body& b=bodies.bodies[size_t(p.body)];
        if(p.z<.3 && s.sink>0. && Terrain(p.x,p.y)<-.4) swimmers.push_back(i);
        b.friction=s.friction; b.bounce=s.bounce; b.roll=s.roll*p.size; b.sink=s.sink; b.drag=s.drag/p.size;
        for(const Hook& h:hooks) if(h.prop==i) {
            body::Link l;
            l.body=p.body; l.rope=h.length; l.at={h.x,h.y,h.z};
            if(h.length>0.) { l.local={0.,0.,p.size}; bodies.links.push_back(l); continue; }
            // An axle is held at both ends.
            for(double side:{-.45,.45}) {
                l.local={0.,side*p.size,0.}; l.at=b.At(l.local);
                bodies.links.push_back(l);
            }
        }
    }
}

void Game::PutBack(Prop& toy)
{
    toy.x=toy.hx; toy.y=toy.hy; toy.z=toy.hz; toy.yaw=toy.hyaw; toy.q=toy.hq;
    toy.vx=toy.vy=toy.vz=toy.rest=0.; toy.moved=toy.awake=false;
    if(toy.body<0) return;
    body::Body& b=bodies.bodies[size_t(toy.body)];
    b.v=b.w={}; b.touched=false; b.ghost=0.;
    b.Place(toys::Centre(toy),toy.q);
    bodies.Moved(toy.body);
    bodies.Sleep(toy.body);
}

// Counting, scoring and tidying up. The moving itself was done by Crash::Bodies, together with everything else that is loose.
void Game::Toys(double dt)
{
    Unpack();
    const Pose& p=Player();
    const double heading=p.yaw-motion.slip;
    knock=std::max(0.,knock-dt);
    // What floats rides the waves and drifts with the wind while he is near, and lies in its old place when he is not.
    for(size_t s=0;s<swimmers.size();s++) {
        const int i=swimmers[s];
        Prop& toy=props[size_t(i)];
        if(toy.gone) { swimmers.erase(swimmers.begin()+long(s)); --s; continue; }
        const double far=std::abs(toy.x-p.x)+std::abs(toy.y-p.y),home=std::abs(toy.hx-p.x)+std::abs(toy.hy-p.y);
        if(!toy.awake && far<130. && toy.z>-200.) bodies.Wake(toy.body);
        else if(far>190. && home>190. && (toy.awake || toy.moved)) PutBack(toy);
    }
    for(int i=0;i<int(props.size());i++) {
        Prop& toy=props[size_t(i)];
        if(toy.body<0 || (!toy.awake && !toy.moved && !bodies.bodies[size_t(toy.body)].awake)) continue;
        body::Body& b=bodies.bodies[size_t(toy.body)];
        const double ox=toy.x-p.x,oy=toy.y-p.y;
        if(toy.z<-200.) {                    // it went up in smoke: a new one comes when he is gone
            toy.rest+=dt;
            if((std::abs(ox)+std::abs(oy)>70. && toy.rest>9.) || (toy.rest>75. && crash.Unseen(toy.hx,toy.hy,60.))) PutBack(toy);
            continue;
        }
        const double oldX=toy.x;
        // Between two steps of the bodies it goes on as it went.
        const double ahead=b.awake?crash.Lead():0.;
        const body::Vec at=b.x+b.v*ahead;
        toy.x=at.x; toy.y=at.y; toy.z=at.z-ToyMiddle(toy.kind)*toy.size;
        toy.q=b.awake && ahead>0.?body::Spun(b.q,b.w*ahead):b.q;
        toy.vx=b.v.x; toy.vy=b.v.y; toy.vz=b.v.z;
        toy.awake=b.awake;
        if(toy.laid) {
            // Where it comes to rest it belongs from now on. Until then nobody knocked it over.
            toy.hx=toy.x; toy.hy=toy.y; toy.hz=toy.z; toy.hq=toy.q; toy.hyaw=std::atan2(b.R.a.y,b.R.a.x);
            if(!b.awake || b.afloat) {
                toy.laid=false; b.touched=false;
                if(b.afloat && std::find(swimmers.begin(),swimmers.end(),i)==swimmers.end()) swimmers.push_back(i);     // it bobs along with the waves from now on
            }
        }
        if(b.awake && !toy.moved && !toy.held && b.touched) {
            const double gone=std::hypot(toy.x-toy.hx,toy.y-toy.hy)+std::abs(toy.z-toy.hz);
            const body::Mat home=body::Frame(toy.hq);
            if(gone>.45*toy.size || body::Dot(home.c,b.R.c)<.8) {
                toy.moved=true; ++smashed;
                if(toy.group>=0 && groupClock[size_t(toy.group)]<0.) groupClock[size_t(toy.group)]=1.7;
                else if(toy.mine && toy.group>=0 && groupClock[size_t(toy.group)]>0.) groupClock[size_t(toy.group)]=1.2;     // his row is counted when the last one lies
                if(knock<=0. && std::abs(ox)+std::abs(oy)<30.) { knock=.22; lastProp=i; if(sound==Cue::None) sound=Cue::Smash; }
            }
        }
        if(!b.awake || b.afloat) {
            // Tidied up when nobody looks. A tower comes back as a whole, not while one of its crates still rolls.
            toy.rest+=dt;
            if(toy.held || (!toy.moved && std::hypot(toy.x-toy.hx,toy.y-toy.hy)<(b.afloat?60.:.1))) continue;
            const bool far=std::abs(ox)+std::abs(oy)>70.,leather=toy.kind==Toy::Football;
            const bool hidden=crash.Unseen(toy.x,toy.y,90.) && crash.Unseen(toy.hx,toy.hy,90.) && std::hypot(toy.hx-p.x,toy.hy-p.y)>12.;
            if(!((far && toy.rest>9.) || (toy.rest>(leather?40.:75.) && (hidden || leather)))) continue;
            bool ready=true;
            if(toy.group>=0) for(const Prop& o:props) if(o.group==toy.group && o.moved && o.rest<5.) ready=false;
            if(!ready) continue;
            if(toy.group<0) PutBack(toy);
            else for(Prop& o:props) if(o.group==toy.group) PutBack(o);
            continue;
        }
        toy.rest=0.;
        // What rolls comes to rest at the side of the road, so that nothing from the ramp by the stadium ends up among the cars.
        if((toy.kind==Toy::Barrel || toy.kind==Toy::Tyre) && !toy.mine && crash.roads && toy.z<Surface(toy.x,toy.y)+.8 && b.v.x*b.v.x+b.v.y*b.v.y>.2) {
            Pose near; near.x=toy.x+b.v.x*.8; near.y=toy.y+b.v.y*.8; near.z=toy.z;
            if(crash.roads->Touches(near,.6,.6)) { const double keep=std::exp(-dt*5.); b.v.x*=keep; b.v.y*=keep; b.w=b.w*keep; }
        }
        if(toy.kind==Toy::Football) {
            // Dribbling: what lies just in front of his nose is drawn back to the middle of it, softly.
            const double fx=std::cos(heading),fy=std::sin(heading),along=ox*fx+oy*fy,aside=oy*fx-ox*fy;
            const double reach=dieren.Busy()?dieren.Neus()+2.:active==Foot?1.6:Ride().length*.5+2.2,pace=dieren.Busy()?dieren.Pace():p.speed;
            if(b.touched && b.grounded && pace>2. && along>0. && along<reach+1.5 && std::abs(aside)<1.6) {
                const double side=b.v.y*fx-b.v.x*fy,pull=std::clamp(-5.*aside-2.2*side,-9.,9.)*dt;
                b.v.x-=fy*pull; b.v.y+=fx*pull;
            }
            // Either goal counts. The posts stand four metres either side of the middle.
            const double r=toy.size,side=toy.x-PitchX;
            if(ballTimer<=0. && std::abs(side)>52.5+r*.4 && std::abs(side)<60. && std::abs(toy.y)<4. && toy.z<Ground+3.2 &&
                std::abs(oldX-PitchX)<=52.5+r*.4) {
                ++goals;
                ballTimer=3.6; celebration=std::max(celebration,5.8);
                Announce(Toast::Goal,goals);
                sound=Cue::Goal;
            }
        }
    }
    if(ballTimer>0.) {
        ballTimer-=dt;
        if(ballTimer<=0.) for(Prop& toy:props) if(toy.kind==Toy::Football) {
            // It drops back onto the centre spot.
            if(toy.size<.6 && std::hypot(toy.x-toy.hx,toy.y-toy.hy)<.5) continue;      // the small one still lies ready
            const double high=toy.size<.6?1.1:3.;
            PutBack(toy);
            body::Body& b=bodies.bodies[size_t(toy.body)];
            b.x.z+=high;
            bodies.Moved(toy.body); bodies.Wake(toy.body);
            toy.z+=high; toy.awake=true;
        }
    }
    for(int g=0;g<int(groupClock.size());g++) {
        if(groupClock[size_t(g)]<0.) continue;
        if(groupClock[size_t(g)]>0.) {
            groupClock[size_t(g)]-=dt;
            if(groupClock[size_t(g)]>0.) continue;
            int total=0,down=0;
            bool pins=false;
            for(const Prop& toy:props) if(toy.group==g) { ++total; down+=toy.moved; pins|=toy.kind==Toy::Pin; }
            if(down>=3) {
                Announce(pins && down==total?Toast::Strike:Toast::Smash,down);
                sound=down==total?Cue::Cheer:Cue::Smash;
            }
            groupClock[size_t(g)]=0.;
        } else {
            // Ready for another go once everything stands again.
            if((int(bodies.steps)+g)&31) continue;
            bool standing=true;
            for(const Prop& toy:props) if(toy.group==g && toy.moved) standing=false;
            if(standing) groupClock[size_t(g)]=-1.;
        }
    }
    // The fire engine sprays the nearest fire by itself while its lights are on.
    hose=-1; pour=std::max(0.,pour-dt);
    for(int i=0;i<int(fires.size());i++) {
        Blaze& fire=fires[size_t(i)];
        if(fire.heat<=0.) {
            fire.heat+=dt;
            if(fire.heat>=0.) fire.heat=1.;
            continue;
        }
        // The fire of a call is sprayed without asking for the siren and stays out.
        const bool called=i==callFire;
        // Water from the sky: whatever burns under the plane goes out at once.
        if(pour>0. && Flying() && std::hypot(fire.x-p.x,fire.y-p.y)<70. && p.z>fire.z+2.) { fire.heat-=dt*1.6; if(fire.heat<=0.) { fire.heat=called?-1.e9:-45.; if(!called) { Announce(Toast::Fire,0); sound=Cue::Cheer; } } continue; }
        if((siren || called) && Ride().trick==Trick::Hose && hose<0 && std::hypot(fire.x-p.x,fire.y-p.y)<34.) {
            hose=i;
            fire.heat-=dt/(called?4.6:3.2);
            if(fire.heat<=0.) {
                fire.heat=called?-1.e9:-45.;
                if(!called) { Announce(Toast::Fire,0); sound=Cue::Cheer; }
            }
        } else fire.heat=std::min(1.,fire.heat+dt*.08);
    }
}
}
