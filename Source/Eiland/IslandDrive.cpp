// How a car drives: engine, tyres, springs. No engine types; Tests/ runs it as it is.
// Everything that moves the body is a force on it: the ground under each wheel through its spring, the tyres, its own
// weight. The help for a small driver (a hand on the steering wheel, brakes that do not lock, a car that likes to come
// down on its wheels) is a force as well. IslandChassis.h has the parts, Tests/Chassis.cpp the sums.
#include "IslandInner.h"
#include "IslandGrounding.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace wheels
{
constexpr double Weight=15.;          // the gravity of this island, also for a car in the air
constexpr double Sag=.07;             // how far a corner drops when its wheel finds no ground: there the sill rests on the edge
inline double Sq(double a) { return a*a; }
// How much of its grip a tyre gives at a slip, measured in the slip where it holds best. Past that it gives a little less.
inline double Hold(double s)
{
    const double a=std::abs(s),f=a<1.?a*(1.5-.5*a*a):1.-.16*inner::Ease((a-1.)/2.6);
    return s<0.?-f:f;
}
// The other way round: the slip that gives this part of the grip.
inline double Slip(double part) { return 2.*std::sin(std::asin(std::clamp(part,-1.,1.))/3.); }

// Molehills, tufts and old tracks: between -1 and 1, the same ones every time.
inline double Bumps(double x,double y)
{
    return .45*std::sin(1.31*x+.62*y)+.33*std::sin(-.83*x+1.94*y+1.7)+.22*std::sin(2.63*x-1.17*y+.4);
}

struct Temper { const char* id; double spring,damp,bump,droop,high,nose,peak; };
constexpr Temper Tempers[]={
    //                spring damp  bump droop high nose peak
    {"Sport", 10.4, 0.45, 0.09, 0.065, .27, 0.,  .11},
    {"SportGT", 10.8, 0.47, 0.085, 0.06,  .27, 0.,  .11},
    {"Aventador", 10.8, 0.5, 0.08, 0.055, .28, .35, .105},
    {"Chiron", 10.6, 0.5, 0.08, 0.055,  .28, .4,  .105},
    {"LaFerrari", 10.8, 0.5, 0.08, 0.055, .28, 0.,  .105},
    {"McLarenP1", 10.8, 0.5, 0.08, 0.055, .28, 0.,  .105},
    {"Porsche911", 10.8, 0.46, 0.085, 0.06,  .28, 0.,  .11},
    {"Vliegauto", 10.6, 0.45, 0.085, 0.065, .24, .4,  .11},
    {"Arrenslee", 9.5, 0.50, 0.05, 0.05, .20, 0.,  .10},
    {"RedBullF1", 18, 0.6, 0.04, 0.04,  .14, 0.,  .09},
    {"Kart", 23, 0.36, 0.03, 0.03,  .11, 0.,  .10},
    {"Quad", 14.5, 0.34, 0.11, 0.09,  .17, 0.,  .13},
    {"Crossmotor",13.5, .32,  .14, .11,  .17, 0.,  .13},
    {"IJscowagen", 9.5,  .30,  .13, .12,  .42, 1.,  .14},
    {"LadderTruck",8.5,  .32,  .13, .12,  .50, 0.,  .15},
    {"Borismaster",7.5,  .27,  .12, .12,  .50, 0.,  .15},
    {"Buggy",          10.5, .34,  .19, .15,  .29, 0.,  .14},
    {"Rally",          12.5, .48,  .14, .11,  .27, .5,  .13},
    {"Mini",           14.,  .42,  .09, .07,  .26, 1.,  .11},
    {"Rio",            12.,  .38,  .11, .09,  .28, 1.,  .12},
    {"Taxi",           11.,  .34,  .12, .10,  .29, 1.,  .12},
    {"Kever",          10.5, .30,  .12, .11,  .30, 0.,  .13},
    {"Politie",        13.,  .44,  .10, .08,  .28, 1.,  .115},
    {"PoliceSuv",      11.,  .42,  .13, .11,  .34, .5,  .12},
    {"Suv",            10.,  .36,  .15, .13,  .36, .5,  .13},
    {"Dinojeep",       9.5,  .32,  .19, .15,  .38, 0.,  .14},
    {"GKlasse",        9.5,  .34,  .16, .14,  .38, .5,  .13},
    {"Raptor",         9.,   .32,  .18, .15,  .38, .5,  .14},
    {"Van",            9.5,  .30,  .13, .12,  .42, 1.,  .14},
    {"FireVan",        9.5,  .30,  .13, .12,  .42, 1.,  .14},
    {"Ambulance",      9.,   .30,  .13, .12,  .42, 0.,  .14},
    {"Bus",            7.5,  .27,  .14, .14,  .50, 0.,  .15},
    {"Schoolbus",      7.5,  .24,  .15, .14,  .52, 0.,  .15},
    {"Brandweer",      8.5,  .32,  .13, .12,  .50, 0.,  .15},
    {"Scania",         8.5,  .30,  .13, .12,  .50, 0.,  .15},
    {"Vuilniswagen",   8.5,  .32,  .12, .11,  .50, 0.,  .15},
    {"Hijskraan",      8.,   .34,  .11, .10,  .50, 0.,  .15},
    {"Graafmachine",   17.,  .50,  .04, .04,  .34, 0.,  .20},
    {"Tractor",        15.,  .20,  .07, .06,  .42, 0.,  .16},
    {"MonsterTruck",   6.6,  .20,  .42, .34,  .42, .5,  .16}};

Undercart Made(const Model& m)
{
    Undercart f;
    const double base=m.wheelbase>.5?m.wheelbase:m.length*.6;
    f.front=f.rear=base*.5; f.third=m.thirdAxle;
    f.half=(m.track>.5?m.track:m.width*.8)*.5;
    f.radius[0]=m.wheel>0.?m.wheel:.35; f.radius[1]=m.rearWheel>0.?m.rearWheel:f.radius[0];
    // Without a line of its own: the longer and the wider, the softer and the higher.
    f.spring=std::clamp(17.-m.length*.95,7.5,15.); f.damp=.36; f.high=std::clamp(.13*m.width,.2,.5);
    for(const Temper& t:Tempers) if(!std::strcmp(t.id,m.id)) {
        f.spring=t.spring; f.damp=t.damp; f.bump=t.bump; f.droop=t.droop; f.high=t.high; f.nose=t.nose; f.peak=t.peak;
    }
    if(const wagen::Row* w=m.wagen; w && w->spring>0.) { f.spring=w->spring; f.damp=w->damp; f.bump=w->bump; f.droop=w->droop; f.high=w->high; f.nose=w->nose; f.peak=w->peak; }
    f.longWay=.27*m.length; f.sideWay=.36*m.width; f.round=.29*m.length;
    f.bar=f.high>.4?.7:.5;
    f.lock=std::clamp(std::atan(base*.34*m.drive.agility)+.16,.6,1.2);
    f.wheels=f.third!=0.?6:4;
    const double x[3]={f.front,-f.rear,f.third};
    // A third axle takes over a part of the axle beside it, so that the middle stays in balance.
    const double tail=f.third!=0.?.5*f.front/(f.front+.5*(f.rear-f.third)):0.;
    for(int i=0;i<f.wheels;i++) {
        f.a[i]=x[i/2]; f.b[i]=(i%2?1.:-1.)*f.half;
        f.share[i]=f.third==0.?.25:i<2?.5-tail:tail*.5;
    }
    // Enough to follow the stick at any speed in town, and at full tilt a little less than he asks for.
    const double ask=2.4*m.drive.top/(1.+.045*m.drive.top)*m.drive.agility;
    f.side=std::min(.9*ask,.9*Weight*f.half/f.high);
    f.along=std::max(44.,1.9*m.drive.power);
    return f;
}
}

const Undercart& UndercartOf(const Model& ride)
{
    static const std::vector<Undercart> all=[] {
        std::vector<Undercart> made;
        for(int i=0;i<ModelCount();i++) made.push_back(wheels::Made(ModelAt(i)));
        return made;
    }();
    return all[size_t(std::clamp(int(&ride-&ModelAt(0)),0,ModelCount()-1))];
}

void Sway::Step(double spring,double damp,double stiffLong,double stiffSide,double tipLong,double tipSide,double pull,double push,double lift,double dt)
{
    const double k=spring*spring,c=2.*damp*spring;
    up+=(-k*heave-c*(up-lift))*dt; heave+=(up-lift)*dt;                  // `up` against the world, `heave` above its wheels
    dip+=(-k*stiffLong*dive-c*dip+pull*tipLong)*dt; dive+=dip*dt;
    roll+=(-k*stiffSide*lean-c*roll-push*tipSide)*dt; lean+=roll*dt;
}
// The same car as the one he drives, as far as these three numbers can tell.
void Sway::Step(const Undercart& f,double pull,double push,double lift,double dt)
{
    const double longer=f.longWay*f.longWay,wider=f.sideWay*f.sideWay,along=.5*(f.front*f.front+f.rear*f.rear);
    const int steps=std::clamp(int(std::ceil(dt*f.spring/.35)),1,12);
    for(int i=0;i<steps;i++) Step(f.spring,f.damp,along/longer,f.half*f.half*(1.+f.bar)/wider,f.high/longer,f.high/wider,pull,push,lift,dt/steps);
    heave=std::clamp(heave,-f.bump,f.droop);
}

// How well a tyre holds here, against dry asphalt.
double Game::Grip(double x,double y,double z,double* rough) const
{
    if(rough) *rough=0.;
    if(OnIce(x,y,z) || stadion.Icy(x,y,z)) return .15;
    const bool road=!paved || paved(x,y,z);
    const double snow=Snowfield(x,y,z);
    // The weather never spoils a trip: a wet road holds as well as a dry one. Only snow that is there to stay is slippery.
    const double hard=1.-.12*snow;
    if(road) return hard;
    const double sand=std::max(Strand(x,y),.7*Desert(x,y));
    if(rough) *rough=(.022+.012*sand)*(1.-.5*snow);
    return std::min(hard,.7-.14*sand-.2*snow);
}

// The same, but for what he sits in.
double Game::Tread(double x,double y,double z,double* rough) const
{
    const double tyre=Grip(x,y,z,rough);
    const wagen::Row* w=Ride().wagen;
    if(!w) return tyre;
    if(rough) *rough*=w->soft;
    return wagen::Holds(*w,tyre,!paved || paved(x,y,z),Snowfield(x,y,z),OnIce(x,y,z));
}

// Engine, brakes, steering and tyres: what they do to the speed and the heading of the car. Roll() does the rest.
void Game::Drive(const Control& c,double dt)
{
    Pose& p=fleet[active];
    Motion& m=motion;
    Chassis& b=m.chassis;
    const Undercart& f=UndercartOf(Ride());
    Handling car=Ride().drive;
    // What the ground, the wind and his trick make of it (IslandWagens.h).
    const wagen::Row* sort=Ride().wagen;
    if(sort) car.top*=wagen::Pace(*sort,!paved || paved(p.x,p.y,p.z),Snowfield(p.x,p.y,p.z))*wagens.pull*(1.+wagens.Rush(Ride()));
    const double gas=std::clamp(c.go,0.,1.), brake=std::clamp(c.brake,0.,1.);
    const double steering=std::clamp(c.steer,-1.,1.);
    auto filter=[&](double& value,double goal,double rate){ value+=(goal-value)*(1.-std::exp(-dt*rate)); };

    // Where it goes: along its nose and across, with everything that others gave it.
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw);
    double vx=p.speed*std::cos(p.yaw-m.slip)+crash.kickX,vy=p.speed*std::sin(p.yaw-m.slip)+crash.kickY;
    crash.kickX=crash.kickY=0.;
    const double u=vx*cy+vy*sy,w=vy*cy-vx*sy,v=std::abs(u),v0=std::hypot(u,w);

    filter(m.steering,steering*(.63+.37*std::abs(steering)),std::abs(steering)>.01?10.:16.);
    filter(m.handbrake,!airborne && c.up<-.5 && v0>4. && u>-2.?1.:0.,c.up<-.5?13.:16.);
    const double lever=m.handbrake;
    // The automatic stop only applies to the hands-off introductory jump.
    const double remaining=fleet[Aircraft].x-p.x-8.1;
    const bool park=active==Rally && didJump && !firstStop && remaining<66. && remaining> -1. &&
        std::abs(p.y-fleet[Aircraft].y)<5. && std::abs(p.yaw)<.11 && std::abs(steering)<.1 && !c.boost && brake<.04 &&
        (!airborne || p.z<Ground+.7);
    const double rush=padBoost>0.?.3:0.;
    double target=brake>.03?-11.*brake:std::max(gas,rush>0.?1.:0.)*car.top*(1.+boost*.40+rush+kindness);
    bool halt=false;
    if(park) {
        target=std::min(target,std::sqrt(std::max(0.,2.*29.*remaining)));
        if(remaining<.12) { firstStop=true; pause=3.; halt=true; }
    }
    if(pause>0.) target=0.;
    // In a tight bend the back wheels cut the corner and the middle swings out: it goes faster than the nose points.
    if(target>0. && !airborne) target*=std::cos(std::atan(.62*m.yawRate*f.rear/std::max(4.,v)));
    const bool backing=target<0. && u<.05;                               // he stands still and wants to go back: no brakes, but the engine
    const bool slowing=u>target+.3 && (park || brake>.03) && !backing;
    filter(m.braking,slowing || lever>.3?1.:0.,18.);
    filter(m.throttle,slowing || pause>0.?0.:gas,11.);

    // Shift with hysteresis so a short lift at the top of a gear never chatters.
    constexpr double limits[]={0.,.27,.46,.66,.85,1.05,1.46};
    m.shift=std::max(0.,m.shift-dt);
    if(!airborne && m.shift<=0.) {
        if(v>car.top*limits[m.gear] && m.gear<6) { ++m.gear; m.shift=.15; }
        else if(m.gear>1 && v<car.top*limits[m.gear-1]*.83) { --m.gear; m.shift=.11; }
    }
    // The engine turns with the wheels it drives, also when those spin or hang in the air.
    const int driven=f.nose>.6?0:2;
    const double mill=std::max(v,std::min(car.top*1.1,.5*(b.speed[driven]+b.speed[driven+1])));
    const double ratio=mill/(car.top*limits[m.gear]);
    const double rpm=airborne?.42+.53*gas:.13+.84*ratio+.05*m.throttle;
    filter(m.revs,std::clamp(rpm,.13,1.),13.);

    // ---- What the wheels stand on, and the weight on each of them
    double front=0.,rear=0.,all=0.,holds[2]={0.,0.};
    {
        // One wheel looks at its ground in every step: that is often enough, and cheap.
        const int i=b.look=(b.look+1)%4;
        b.grip[i]=Tread(p.x+f.a[i]*cy-f.b[i]*sy,p.y+f.a[i]*sy+f.b[i]*cy,p.z,&b.rough[i]);
        for(int k=0;k<f.wheels;k++) {
            (k<2?front:rear)+=b.load[k]; all+=b.load[k];
            holds[k>=2]+=b.load[k]*b.grip[k<4?k:k-2];
        }
        holds[0]=front>1e-6?holds[0]/front:b.grip[0]; holds[1]=rear>1e-6?holds[1]/rear:b.grip[2];
    }
    const double one=1./wheels::Weight, sure=(holds[0]*front+holds[1]*rear)/std::max(1e-6,all);
    // The most each axle can do across, and along.
    const double loose=f.side*(1.-.6*inner::Ease(b.daze/.3));
    const double across[2]={loose*holds[0]*front*one,loose*holds[1]*rear*one};
    const double along[2]={f.along*holds[0]*front*one,f.along*holds[1]*rear*one};

    // ---- Steering. The stick asks for a rate of turn, as it always did: short when parking, calmer at speed.
    const double response=std::min(v*.34,2.4/(1.+.045*v))*car.agility;
    double wish=m.steering*response*(u<0.?-1.:1.)*(1.+.83*lever);
    const double drift=v0>.5?std::atan2(u<0.?-w:w,std::abs(u)):0.;      // which way it goes, seen from its nose
    if(!airborne) {
        // The nose never turns much faster than the tyres can take the car round. On loose ground and on ice a bit more:
        // there it slides through the bend. With the handbrake the tail comes round, until it hangs out far enough.
        const double can=f.side*sure*all*one/std::max(4.,v0)*(1.04+.75*(1.-sure)+1.4*lever);
        if(!sort || !sort->loose) wish=std::clamp(wish,-can,can);
        const double out=-drift*(wish<0.?-1.:1.);
        if(out>0.) wish*=1.-.9*inner::Ease((out-.36)/.36);
        // Let go of the handbrake and the nose comes back to where the car goes, as castor does with the front wheels.
        const double tail=v0>.5?std::atan2((w-m.yawRate*f.rear)*(u<0.?-1.:1.),std::max(.6,v)):0.,astray=std::abs(tail)-1.4*f.peak;
        if(astray>0.) wish+=(tail<0.?-1.:1.)*std::min(4.2,8.*astray)*(1.-lever)*inner::Ease(v0/14.)*sure;
    }
    double turn=m.yawRate;
    const double hurry=airborne?4.:11.+7.*inner::Ease((std::abs(drift)-.2)/.3)*(1.-lever),want=(airborne?wish*.25:wish)-turn;
    const double bend=want*(1.-std::exp(-dt*hurry))/dt;                  // how fast the rate of turn should change
    double fx=0.,fy=0.;                                                  // what the tyres do to the car, along and across
    const double wide=f.round*f.round,apart=f.front+f.rear;
    double wheelSlip[2]={0.,0.},locked=0.,spinning=0.;
    double climb=std::sin(p.pitch);
    if(climb>.12) if(const Ramp* ramp=inner::OnRamp(p.x,p.y);ramp && ramp->base>=1.) climb=0.;      // a ramp is there to fly from: it takes no speed
    if(climb>.12 && toybox.Solids() && toybox.Under(p,p,cy,sy).on) climb=0.;

    if(all>1e-6) {
        // The front wheels: turned where they go, and then just so much further as the bend asks for. In a slide that is
        // against the slide, without him having to know it.
        const double way=u<0.?-1.:1.;
        const double goesF=std::atan2(w+turn*f.front,std::max(.6,v)),goesR=std::atan2(w-turn*f.rear,std::max(.6,v));
        const double ask=(u*wish*f.rear+wide*bend)/apart;
        const double angle=std::clamp(goesF*way+f.peak*wheels::Slip(std::clamp(ask/std::max(.1,across[0]),-.985,.985))*way,-f.lock,f.lock);
        b.steer=angle;
        // Standing still a tyre does not push, and it never pushes further than to a stop.
        const double slipF=(angle*way-goesF)/f.peak,slipR=-goesR/f.peak;
        const double stopF=.45*std::abs(w+turn*f.front-std::tan(std::clamp(angle,-1.2,1.2))*u)/dt,stopR=.45*std::abs(w-turn*f.rear)/dt;
        const double keep=1.-lever;
        double fyF=across[0]*wheels::Hold(slipF),fyR=across[1]*wheels::Hold(slipR)*keep;
        fyF=std::clamp(fyF,-stopF,stopF); fyR=std::clamp(fyR,-stopR,stopR);
        wheelSlip[0]=std::abs(slipF)*inner::Ease(v0/9.); wheelSlip[1]=std::abs(slipR)*inner::Ease(v0/9.);

        // ---- Along: the engine, the engine's own drag and the brakes, as much as the tyres can pass on.
        const double hill=wheels::Weight*climb;
        const double drive=car.power*(1.-.49*std::min(1.,v/car.top))*(m.shift>.065?.28:1.)+boost*12.+rush*60.;
        const double coast=sort?sort->coast+.0016*sort->air*u*u:2.8+.0016*u*u;
        const double accel=slowing?34.:backing?std::max(drive,16.):target<0.?10.:target<u?coast:drive;
        // In a bend the front wheels hold the car back a little. The engine makes good for that.
        const double scrub=fyF*std::sin(angle);
        double force=(Approach(u,target,accel*dt)-u)/dt;
        const double go=backing?-1.:way,up=std::max(0.,hill*go),able=backing?std::max(drive,16.):drive;
        if(force*go>=0. && !slowing) force=std::min(std::abs(force),able)*(force<0.?-1.:1.)+(.8*up+std::abs(scrub)*.8)*(force<0.?-1.:1.);
        const bool still=target==0. && v<.35 && std::abs(w)<.35 && !(sort && sort->coast<1. && climb<-.045 && Snowfield(p.x,p.y,p.z)>.3);      // on snow a sledge starts to slide by itself
        double pullF=0.,pullR=0.;
        const auto spare=[&](int axle,double fyThere) {
            const double taken=across[axle]>1e-6?std::min(.94,std::abs(fyThere)/across[axle]):0.;
            return along[axle]*std::sqrt(1.-taken*taken);
        };
        const bool engine=force*go>=0. || (!slowing && target>=0.);
        if(engine) {
            const double share=f.nose,wantF=force*share,wantR=force*(1.-share);
            // Full gas from a standstill on grass or sand is more than the ground can take: some of it goes into the wheels.
            const double dig=1.-.24*inner::Ease((.86-sure)/.13)*(1.-inner::Ease((v-5.)/12.))*inner::Ease((gas-.5)/.4);
            const double mostF=std::min(spare(0,fyF),dig<.999?dig*std::abs(wantF):1e9),mostR=std::min(spare(1,fyR)*(1.-.9*lever),dig<.999?dig*std::abs(wantR):1e9);
            pullF=std::clamp(wantF,-mostF,mostF); pullR=std::clamp(wantR,-mostR,mostR);
            // What the tyres cannot pass on goes into the wheels themselves: they spin.
            if(force*go>0.) spinning=std::max(std::abs(wantF)-mostF,std::abs(wantR)-mostR);
        } else {
            // The brakes pull at every wheel as hard as its weight allows, and let go just before it would lock.
            const double most=spare(0,fyF)+spare(1,fyR),part=std::min(1.,std::abs(force)/std::max(1e-6,most));
            pullF=(force<0.?-1.:1.)*part*spare(0,fyF); pullR=(force<0.?-1.:1.)*part*spare(1,fyR);
        }
        fx=pullF*std::cos(angle)-fyF*std::sin(angle)+pullR;
        fy=fyF*std::cos(angle)+pullF*std::sin(angle)+fyR;
        if(lever>.001 && v0>.05) {
            // Locked rear wheels slide: they pull straight against the way the tail goes, whatever way that is.
            const double tail=w-turn*f.rear,pace=std::hypot(u,tail),grab=lever*.92*f.side*holds[1]*rear*one*std::min(1.,pace/2.);
            fx-=grab*u/std::max(.1,pace); fy-=grab*tail/std::max(.1,pace);
            fyR-=grab*tail/std::max(.1,pace);
            locked=lever;
        }
        // The turn that follows from the tyres, and a helping hand that is only so strong.
        const double own=(f.front*(fyF*std::cos(angle)+pullF*std::sin(angle))-f.rear*fyR)/wide;
        const double help=(b.daze>0.?2.5:lever>.2?16.:22.)*std::min(1.,all*one*1.3)*(sort && sort->loose?1.:.35+.65*sure);
        if(b.swung<=0.) {
            turn+=(own+std::clamp(bend-own,-help,help))*dt;
            if(v0<1.) turn*=std::exp(-dt*9.*(1.-v0));
        }
        // Its own weight pulls it down a slope. Standing still the brake holds it.
        b.pull=fx; b.push=fy;
        double gx=-hill;
        if(still) { fx=std::clamp(-u/dt,-30.,30.); gx=0.; fy=std::clamp(-w/dt,-30.,30.); b.pull=hill; }
        if(sure<.3) fy+=wheels::Weight*std::sin(p.bank)*.8;               // over ice it slides down sideways, too
        vx+=((fx+gx)*cy-fy*sy)*dt; vy+=((fx+gx)*sy+fy*cy)*dt;
        if(still && v0<.02) { vx=vy=0.; b.pull=hill; b.push=0.; }
        if(park && !airborne) {
            // For the first stop of all he may count on a soft hand, even when a wheel is in the air.
            const double now=vx*cy+vy*sy,cut=std::max(0.,now-std::max(target,now-34.*dt));
            vx-=cut*cy; vy-=cut*sy;
        }
    } else {
        // In the air: a little drag, and the stick turns the nose.
        turn+=bend*dt;
        const double drag=1.-.00005*v0*dt;
        vx*=drag; vy*=drag;
        b.pull=b.push=0.;
        b.steer+=(m.steering*.5-b.steer)*(1.-std::exp(-dt*10.));
    }
    if(halt) vx=vy=0.;
    b.daze=std::max(0.,b.daze-dt); b.swung=std::max(0.,b.swung-dt);
    m.yawRate=turn;
    p.yaw=Wrap(p.yaw+turn*dt);

    // Back to what the others know: a speed, the angle between nose and road, and what is left over for a car that goes
    // more sideways than that.
    {
        const double ny=std::cos(p.yaw),ns=std::sin(p.yaw),ahead=vx*ny+vy*ns,aside=vy*ny-vx*ns;
        const bool back=ahead<0. && (p.speed<0. || std::abs(ahead)>std::abs(aside));
        const double at=std::hypot(ahead,aside)>.02?-std::atan2(back?-aside:aside,back?-ahead:ahead):0.;
        m.slip=std::clamp(at,-.71,.71);
        const double was=p.speed;
        p.speed=ahead*std::cos(m.slip)-aside*std::sin(m.slip);
        if(std::abs(p.speed)<1e-4 && target==0.) p.speed=0.;
        const double rx=vx-p.speed*std::cos(p.yaw-m.slip),ry=vy-p.speed*std::sin(p.yaw-m.slip);
        if(std::hypot(rx,ry)>1e-6) { crash.kickX=rx; crash.kickY=ry; }
        filter(m.acceleration,std::clamp((p.speed-was)/dt,-34.,28.),10.);
    }

    // ---- The wheels themselves: as fast as the road, unless they spin, are locked or hang in the air.
    double loud=0.;
    for(int i=0;i<f.wheels;i++) {
        const int axle=i>=2;
        const bool pulls=axle?f.nose<1.:f.nose>0.,down=b.load[i]>.4;
        const double road=u-turn*f.b[i];
        double& s=b.speed[i];
        if(!down) {
            const double goal=brake>.03 || (axle && lever>.3)?0.:pulls && gas>.05?gas*car.top*.8:s;
            s=Approach(s,goal,(goal<s?30.:22.)*dt);
        } else if(axle && locked>.05) s=Approach(s,road*(1.-locked),400.*dt);
        else if(pulls && spinning>0.) {
            // On loose ground they dig themselves free at once.
            const double gain=spinning*(sure<.86?22.:6.)*dt;
            s=b.pull<0.?std::max(s-gain,std::min(road,0.)-3.):std::min(s+gain,std::max(road,0.)+3.+.1*car.top);
        }
        else s=Approach(s,road,(60.+12.*std::abs(s-road))*dt);
        b.turn[i]=Wrap(b.turn[i]+s*dt/f.radius[axle]);
        // How much rubber it leaves behind.
        const double over=std::abs(s-road)/5.5,bite=std::max((wheelSlip[axle]-.93)*1.7,over);
        filter(b.slide[i],down && v0+std::abs(s)>2.?std::clamp(bite,0.,1.):0.,b.slide[i]>bite?9.:14.);
        if(down) loud=std::max(loud,b.slide[i]);
    }
    filter(m.skid,airborne?0.:loud,14.);
}

// ---- The body on its springs, the ground under the wheels, and the air.

// Puts the car down at rest, with every spring where it belongs.
void Game::Seat(Chassis& b,double z,double nose,double side) const
{
    const Undercart& f=UndercartOf(Ride());
    const Chassis old=b;
    b=Chassis{};
    b.turn=old.turn; b.grip=old.grip; b.look=old.look;
    b.live=true; b.z=z; b.nose=nose; b.side=side;
    for(int i=0;i<f.wheels;i++) { b.foot[i]=b.ground[i]=z+f.a[i]*nose+f.b[i]*side; b.load[i]=f.share[i]*wheels::Weight; b.held[i]=true; }
}

// A push of (jx,jy,jz) tonne metres a second at a point of the ride he sits in: a crate, a wave, a bang.
void Game::Jolt(double x,double y,double z,double jx,double jy,double jz)
{
    if(active==Foot) return;
    const Pose& p=fleet[active];
    const double mass=std::max(.3,Crash::Mass(Ride())),rx=x-p.x,ry=y-p.y,arm=rx*jy-ry*jx;
    if(!Driving()) {
        crash.kickX+=jx/mass; crash.kickY+=jy/mass;
        crash.twist+=arm/(mass*std::max(1.,Ride().length*Ride().length/9.));
        Buffet(x,y,z,jx,jy,jz);
        return;
    }
    const Undercart& f=UndercartOf(Ride());
    Chassis& b=motion.chassis;
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw);
    const double ahead=(jx*cy+jy*sy)/mass,aside=(jy*cy-jx*sy)/mass,up=jz/mass;
    const double a=rx*cy+ry*sy,s=ry*cy-rx*sy,high=std::clamp(z-p.z-f.Middle(),-.8,1.8);
    crash.kickX+=jx/mass; crash.kickY+=jy/mass;
    const double spin=arm/(mass*f.round*f.round);
    motion.yawRate=std::clamp(motion.yawRate+spin,-4.5,4.5);
    if(std::abs(spin)>.25) b.daze=std::max(b.daze,std::min(.6,.25+.12*std::abs(spin)));
    b.vz+=up;
    // Above the middle of gravity a push from behind brings the nose down, one from the left the right side.
    b.nod=std::clamp(b.nod+(up*a-ahead*high)/(f.longWay*f.longWay),-3.,3.);
    b.rock=std::clamp(b.rock+(up*s-aside*high)/(f.sideWay*f.sideWay),-3.5,3.5);
}

// One step of the springs. `under` is the ground under the middle of the car.
void Game::Springs(double under,const WheelStance* stood,double dt)
{
    Pose& p=fleet[active];
    Chassis& b=motion.chassis;
    const Undercart& f=UndercartOf(Ride());
    const double cy=std::cos(p.yaw),sy=std::sin(p.yaw),pace=std::abs(p.speed)+std::hypot(crash.kickX,crash.kickY);
    const double G=wheels::Weight;
    const std::array<double,6> before=b.ground;
    // ---- The ground each wheel touches
    double flat=std::tan(std::clamp(p.pitch,-1.,1.)),slant=airborne?0.:-std::tan(std::clamp(p.bank,-1.,1.))/std::cos(p.pitch);
    if(airborne) {
        const bool near=b.z-under<3.+.1*pace;
        for(int i=0;i<f.wheels;i++) {
            b.held[i]=false;
            if(!near || flip) continue;
            const double x=p.x+f.a[i]*cy-f.b[i]*sy,y=p.y+f.a[i]*sy+f.b[i]*cy,h=b.z+f.a[i]*b.nose+f.b[i]*b.side;
            Pose at; at.x=x; at.y=y; at.z=h;
            b.ground[i]=crash.Hump(*this,at,Floor(x,y,std::max(h,under)+.2),true);
            b.held[i]=b.ground[i]<h+.9;
        }
        if(b.astride && b.held[0] && b.held[1] && b.held[2] && b.held[3]) {
            flat=(b.ground[0]+b.ground[1]-b.ground[2]-b.ground[3])/(2.*(f.front+f.rear)); slant=(b.ground[1]+b.ground[3]-b.ground[0]-b.ground[2])/(4.*f.half);
        } else if(b.astride) { flat=b.nose; slant=b.side; }
    } else {
        const WheelStance stance=stood?*stood:StandOnWheels(*this,p,Ride(),under);
        for(int i=0;i<4;i++) { b.held[i]=stance.held[i]; b.ground[i]=stance.ground[i]; }
        if(f.wheels>4) {
            double middle=under;
            const bool firm=grounding::Walk(*this,true,p.x,p.y,f.third*cy,f.third*sy,middle);
            for(int i=4;i<6;i++) {
                double at=middle;
                b.held[i]=firm && grounding::Walk(*this,true,p.x+f.third*cy,p.y+f.third*sy,-f.b[i]*sy,f.b[i]*cy,at);
                b.ground[i]=at;
            }
        }
        const double middle=p.z+stance.lift;
        // Grass and sand are never quite flat. At speed a wheel skims over the tops.
        const double skim=1./(1.+wheels::Sq(pace/22.));
        for(int i=0;i<f.wheels;i++) if(const double rough=b.rough[i<4?i:i-2]; b.held[i] && (rough>0. || relief)) {
            const double x=p.x+f.a[i]*cy-f.b[i]*sy,y=p.y+f.a[i]*sy+f.b[i]*cy;
            b.ground[i]+=relief?relief(x,y):rough*skim*wheels::Bumps(x,y);
        }
        for(int i=0;i<f.wheels;i++) if(!b.held[i]) b.ground[i]=middle+f.a[i]*std::tan(stance.pitch)+f.b[i]*(-std::tan(stance.bank)/std::cos(stance.pitch))-wheels::Sag;
    }
    // ---- What the springs do, each with its own part of the weight
    const double k=f.spring*f.spring,kDown=G/f.droop;
    const double most=(1.5+1.05*pace)*dt;
    std::array<double,6> push{},in{};
    double lift=0.,nods=0.,rocks=0.;
    for(int i=0;i<f.wheels;i++) {
        const double h=b.z+f.a[i]*b.nose+f.b[i]*b.side,was=b.foot[i];
        const bool can=!airborne || b.held[i];
        // A tyre rolls up a kerb and does not leap onto it. Down it goes as fast as the spring throws it.
        if(const double step=b.ground[i]-before[i]; can && !airborne && step>.03+std::clamp(6.*f.bump,.2,.6)*pace*dt) b.edge[i]=std::min(.6,b.edge[i]+step);
        // It climbs as fast as its spring has room: a low car that hits a kerb squares up to it instead of being shot into the air.
        const double held=b.edge[i],above=can?b.ground[i]-(h+f.bump+.008):0.;
        b.edge[i]=std::max(0.,std::max(held-(1.+.11*pace)*dt,std::min(held,above)));
        double goal=can?b.ground[i]-b.edge[i]:h-f.droop;
        if(goal<h-f.droop) goal=h-f.droop;
        double foot=std::clamp(goal,was-std::max(most,4.*dt),was+most);
        if(foot<h-f.droop) foot=h-f.droop;
        b.foot[i]=foot;
        const double x=foot-h,rate=(foot-was)/dt-(b.vz+f.a[i]*b.nod+f.b[i]*b.rock);
        in[i]=x;
        if(x<=-f.droop+1e-9 || !can) { push[i]=0.; continue; }
        const double deep=std::min(x,f.bump+.1);
        const double rest=x<0.?G+kDown*x:G+k*deep+(deep>f.bump?k*9.*(deep-f.bump):0.);
        // A damper opens when the wheel is hit hard, or every stone would throw the whole car.
        const double stroke=rate>1.5?1.5+.3*std::min(rate-1.5,9.):std::max(rate,-9.);
        const double damp=2.*f.damp*f.spring*(rate>0.?.8:1.25)*stroke;
        push[i]=std::max(0.,rest+damp)*f.share[i];
    }
    for(int axle=0;axle*2<f.wheels;axle++) {
        // The bar between left and right. It can take the weight off a wheel, but not pull at the ground.
        const int l=axle*2,r=l+1;
        if(push[l]+push[r]<=0.) continue;
        double bar=.5*f.bar*k*(in[l]-in[r])*f.share[l];
        bar=std::clamp(bar,-push[l],push[r]);
        push[l]+=bar; push[r]-=bar;
    }
    for(int i=0;i<f.wheels;i++) {
        b.load[i]=airborne && !b.held[i]?0.:push[i];
        lift+=push[i]; nods+=push[i]*f.a[i]; rocks+=push[i]*f.b[i];
        b.hang[i]=in[i];
    }
    // ---- The body
    const double longer=f.longWay*f.longWay,wider=f.sideWay*f.sideWay,flying=lift<=0.;
    const double slopeSide=airborne && !b.astride?0.:G*std::sin(p.bank);           // what the tyres hold on a slant, and the body feels
    const double coming=b.vz;
    b.vz+=(lift-G)*dt;
    b.nod+=(nods+b.pull*f.high)/longer*dt;
    b.rock+=(rocks+(b.push-slopeSide)*f.high)/wider*dt;
    if(airborne) {
        // Gently level by itself: the nose towards where it flies, and just above the ground the way that ground lies.
        const double fly=std::atan2(b.vz,std::max(15.,std::abs(p.speed)));
        const double high=b.z-under,soon=b.vz<-.5?high/-b.vz:9.;
        double goalNose=std::tan(std::clamp(fly*(p.speed<0.?-1.:1.),-.75,.75)),goalSide=0.,firm=1.5,calm=1.1;
        if(soon<.45 && high>-.5) {
            const double part=inner::Ease((.45-soon)/.3);
            double n=0.,s=0.; bool sees=true;
            for(int i=0;i<4;i++) sees&=b.held[i];
            if(sees) {
                n=(b.ground[0]+b.ground[1]-b.ground[2]-b.ground[3])/(2.*(f.front+f.rear));
                s=(b.ground[1]+b.ground[3]-b.ground[0]-b.ground[2])/(4.*f.half);
                goalNose+=(std::clamp(n,-1.,1.)-goalNose)*part*.85; goalSide+=(std::clamp(s,-1.,1.)-goalSide)*part;
                firm+=9.*part; calm+=.5*part;
            }
        }
        b.nod+=(firm*firm*(goalNose-b.nose)-2.*calm*firm*.6*b.nod)*dt*flying;
        b.rock+=(std::max(9.,firm*firm)*(goalSide-b.side)-2.*std::max(3.,firm)*b.rock)*dt*flying;
    }
    b.nod=std::clamp(b.nod,-3.2,3.2); b.rock=std::clamp(b.rock,-3.6,3.6);
    b.z+=b.vz*dt; b.nose+=b.nod*dt; b.side+=b.rock*dt;
    // A tall one may lift its inner wheels. Further than that the weight in its floor pulls it back.
    if(!airborne || b.astride) {
        const double lean=b.side-slant,far=std::abs(lean)-.2;
        if(far>0.) b.rock+=(-(lean<0.?-1.:1.)*far*160.-b.rock*6.)*dt;
        const double dive=b.nose-flat,deep=std::abs(dive)-.3;
        if(deep>0.) b.nod+=(-(dive<0.?-1.:1.)*deep*160.-b.nod*6.)*dt;
    }
    b.nose=std::clamp(b.nose,-1.3,1.3); b.side=std::clamp(b.side,-1.5,1.5);
    // The springs are all the way in: rubber on steel. A hard knock at that corner, and it comes back up with a part of it.
    double blow=0.;
    const double room=f.bump+.05+.25*f.bump;
    for(int i=0;i<f.wheels;i++) {
        // A wheel that hangs free goes down with the body.
        const bool can=!airborne || b.held[i];
        if(in[i]<=-f.droop+1e-9) b.foot[i]=std::max(can?b.ground[i]-b.edge[i]:-1e9,std::min(b.foot[i],b.z+f.a[i]*b.nose+f.b[i]*b.side-f.droop));
        if(!can) continue;
        const double deep=b.foot[i]-(b.z+f.a[i]*b.nose+f.b[i]*b.side)-room;
        if(deep<=0.) continue;
        const double ease=1./(1.+f.a[i]*f.a[i]/longer+f.b[i]*f.b[i]/wider);
        const double into=-(b.vz+f.a[i]*b.nod+f.b[i]*b.rock);
        const double j=into>0.?ease*into*(1.+(into>3.?.22:0.)):0.;
        b.vz+=j; b.nod+=j*f.a[i]/longer; b.rock+=j*f.b[i]/wider;
        const double out=std::min(deep*ease*.6,.12);
        b.z+=out; b.nose+=out*f.a[i]/longer; b.side+=out*f.b[i]/wider;
        blow=std::max(blow,into);
    }
    // However steep or broken the land is: the ground never throws him up faster than he climbs it, and a bounce.
    {
        double n=flat,s=slant;
        if(b.held[0] && b.held[1] && b.held[2] && b.held[3]) {
            n=(b.ground[0]+b.ground[1]-b.ground[2]-b.ground[3])/(2.*(f.front+f.rear));
            s=(b.ground[1]+b.ground[3]-b.ground[0]-b.ground[2])/(4.*f.half);
        }
        const double climbing=std::abs(p.speed)*std::abs(std::clamp(n,-1.3,1.3))+.35*std::abs(p.speed)*std::abs(std::clamp(s,-1.3,1.3));
        if(blow>0. || lift>0.) b.vz=std::min(b.vz,std::max(coming,climbing+3.+.4*std::max(0.,-coming)));
    }
    b.nose=std::clamp(b.nose,-1.3,1.3); b.side=std::clamp(b.side,-1.5,1.5);
    b.nod=std::clamp(b.nod,-3.2,3.2); b.rock=std::clamp(b.rock,-3.6,3.6);
    b.nick=std::max(0.,b.nick-dt);
    if(blow>4. && b.nick<=0.) { b.nick=.3; sound=Cue::Thud; motion.landing=.39; }
}

// The car over the ground: which layer it drives on, when it leaves that, and where it comes down. False when a step in
// the land stopped it and there is nothing left to do.
bool Game::Roll(const Pose& prev,double floor,double gas,double steer,double dt)
{
    Pose& p=fleet[active];
    Motion& m=motion;
    Chassis& b=m.chassis;
    const double dx=std::cos(p.yaw-m.slip),dy=std::sin(p.yaw-m.slip);
    const auto slopes=[&](double& nose,double& side) { nose=std::tan(std::clamp(p.pitch,-1.2,1.2)); side=-std::tan(std::clamp(Wrap(p.bank),-1.2,1.2))/std::cos(p.pitch); };
    const bool held=b.live && std::hypot(prev.x-b.x,prev.y-b.y)<3.;
    if(!held) { double nose=0.,side=0.; slopes(nose,side); Seat(b,prev.z,nose,side); b.vz=prev.vz; b.at=prev.z; }
    else if(std::abs(prev.z-b.at)>1e-6) {
        // Somebody lifted it: body and wheels go along.
        const double by=prev.z-b.at;
        b.z+=by;
        for(double& foot:b.foot) foot+=by;
    }
    // Astride a gully its wheels stand on both sides and its middle never comes down. For him and for everybody else that is a car on the
    // ground: it steers, it hops, he can get out. Only in here it goes on like one that hangs, with each wheel on the ground it finds.
    if(airborne || !held) { if(b.astride || !held) b.rest=0.; b.astride=false; }
    const bool astride=b.astride;
    if(astride) airborne=true;
    if(airborne && !astride && (!held || std::abs(prev.vz-b.vz)>1e-6)) b.vz=prev.vz;
    if(m.springSpeed!=0.) { b.vz-=.6*m.springSpeed; m.springSpeed=0.; }      // a knock on the roof or against the nose

    // Do its wheels carry it, in front and behind, and does it go along with the ground?
    const auto carried=[&] {
        const Undercart& f=UndercartOf(Ride());
        double fore=0.,aft=0.;
        for(int i=0;i<f.wheels;i++) (f.a[i]>0.?fore:aft)+=b.load[i];
        return fore>.1*wheels::Weight && aft>.1*wheels::Weight && fore+aft>.5*wheels::Weight && std::abs(b.vz-p.speed*b.nose)<1.;
    };
    WheelStance stance;
    bool stands=false,scales=false;
    if(!airborne) {
        const Ramp* ramp=inner::OnRamp(prev.x,prev.y);
        if(ramp && ramp->base<1.) ramp=nullptr;
        // Where its wheels were, without what is left of the last kerb. The flying car brings its heave from the water.
        const double level=prev.z-heave;
        build::Kick kick=toybox.Under(prev,p,dx,dy);                        // one that he built himself
        if(!kick.on) stadion.Kick(prev,p,dx,dy,kick.on,kick.lip,kick.slope); // or one of the monster trucks
        const bool lip=ramp?inner::Along(*ramp,p.x,p.y)>ramp->run:kick.lip;
        if((Floater()?prev.z:level)-floor>grounding::Drop || lip) {
            airborne=true;
            // Off the tall end of a ramp it goes on the way the ramp pointed. Over the side, or off a level deck, it just falls.
            const double climb=ramp?p.speed*(ramp->north?dy:dx)*ramp->dir*ramp->rise/ramp->run:kick.on?p.speed*kick.slope:0.;
            if(lip && (!ramp || ramp->rise>0.)) {
                // The body may still swing on its springs when it leaves, but only so much.
                const double loose=.1*std::abs(climb);
                b.vz=std::max(2.,climb+std::clamp(b.vz-climb,-loose,.5*loose));
                b.nod=std::clamp(b.nod,-.5,.35);
            } else if(ramp || kick.on) b.vz=climb;
            else b.vz=std::clamp(b.vz,-6.,std::max(1.5,.16*std::abs(p.speed)));
            if(ramp || (kick.lip && p.speed*kick.slope>3. && (run==Free || run==Jump))) {
                didJump=true; sound=Cue::Lift;
                run=Jump; takeoff=prev; flips=0; elapsed=show=0.;
            }
        } else if(floor>(Floater()?prev.z+std::abs(heave):level)+grounding::Climb) {
            // A step in the land stops it like a wall does: it runs along it and turns clear of it.
            if(!crash.Ledge(*this,prev,Radius(active),gas,steer,dt)) { p=prev; p.speed*=-.3; }
            b.x=p.x; b.y=p.y; b.at=p.z;
            return false;
        } else {
            if(std::abs(floor-level)>.02) {
                // A low kerb or the edge of a floor comes all at once, a slope evenly.
                double kerb=grounding::Kerb(*this,prev,p,level,floor);
                // Up a cliff it climbs no faster than this. At 65 m/s straight up it stood still in one picture at the top.
                const double up=floor-level-kerb,most=std::max(12.,.42*std::abs(p.speed))*dt;
                scales=!ramp && (up>.8*std::hypot(p.x-prev.x,p.y-prev.y) || (up>0. && p.pitch>.6));
                if(!ramp && up>most) {
                    const double part=std::max(.1,most/up);
                    p.x=prev.x+(p.x-prev.x)*part; p.y=prev.y+(p.y-prev.y)*part;
                    floor=std::min(floor,crash.Hump(*this,p,Floor(p.x,p.y,std::max(prev.z,level)+.2)));
                    kerb*=part;
                    p.speed*=1.-(1.-part)*(1.-std::exp(-dt*2.5));
                }
                heave=std::clamp(heave-kerb,std::min(heave,-.12),std::max(heave,.12));
            }
            p.z=floor+heave;
            // All four wheels decide how it stands, so a step of a hand high is a small tilt and a level floor none.
            stance=StandOnWheels(*this,p,Ride(),floor);
            stands=true;
            const double ease=1.-std::exp(-dt*(13.+std::abs(p.speed)*.35)),most=dt*(3.1+std::abs(p.speed)*.09);
            // The same for one that stands still on a wall of rock: it holds on, or it would tremble there for ever.
            if(!ramp && std::abs(p.speed)<2. && std::max(std::abs(stance.pitch),std::abs(stance.bank))>.6) scales=true;
            // On a wall of rock the body says how it stands, so letting go of it changes nothing at once.
            const double nose=stance.pitch,side=stance.bank;
            p.pitch+=std::clamp((nose-p.pitch)*ease,-most,most);
            p.bank+=std::clamp(Wrap(side-p.bank)*ease,-most,most);
        }
    }
    // A cliff or the side of a bridge is a wall for a ride in the air as well: it falls down beside it.
    if(airborne && floor>std::max(p.z,prev.z)+grounding::Climb+std::abs(p.speed)*dt*1.5) {
        const double before=Floor(prev.x,prev.y,std::max(p.z,prev.z));
        if(before<=std::max(p.z,prev.z)+grounding::Climb) {
            p.x=prev.x; p.y=prev.y; p.speed*=-.3; crash.kickX*=-.3; crash.kickY*=-.3;
            floor=before;
            if(bounceCooldown<=0.) { sound=Cue::Thud; bounceCooldown=.6; }
        }
    }
    Springs(floor,stands?&stance:nullptr,dt);
    if(airborne) {
        if(flip) {
            // On top of how it leaned when it took off, and always round before the ground is there.
            const double high=b.z-floor,left=b.vz<0.?high/std::max(1.,-b.vz):(b.vz+std::sqrt(b.vz*b.vz+30.*std::max(0.,high)))/wheels::Weight;
            flipClock+=dt*std::clamp((.84-flipClock)/std::max(.05,left-.12),1.,4.);
            if(flipClock>=.84) { ++flips; flip=false; }
        }
        p.z=b.z; p.vz=b.vz;
        p.pitch=std::atan(b.nose);
        p.bank=Wrap(-std::atan(b.side*std::cos(p.pitch))+(flip?inner::Tau*inner::Ease(flipClock/.84):0.));
        if(const double under=floor-b.z-.3-std::abs(p.speed)*dt; under>0. && under<3.2) {
            // Into a hillside as steep as a wall: that stops it, and it is pushed up out of it, not put on top at once.
            p.x=prev.x; p.y=prev.y;
            // A little further than where this rule ends, or its weight would pull it back into it every step and it hung there.
            const double up=std::min(under+.08,16.*dt);
            b.z+=up; b.vz=std::max(b.vz,0.); p.z=b.z; p.vz=b.vz;
            p.speed*=std::exp(-dt*3.);
        } else if(b.z<=floor || (astride && b.z<floor+.05)) {
            // Down. What is left of the fall is for the springs.
            if(flip) { flip=false; ++flips; }
            const double fall=-b.vz;
            airborne=b.astride=false; b.rest=0.; heave=std::max(0.,b.z-floor); p.z=floor+heave; p.vz=0.;
            stance=StandOnWheels(*this,p,Ride(),floor);
            // Down on a steep rock it comes to lie against it, not all at once.
            if(std::abs(stance.pitch-p.pitch)+std::abs(Wrap(stance.bank-p.bank))<.25 || std::max(std::abs(stance.pitch),std::abs(stance.bank))<.45) { p.pitch=stance.pitch; p.bank=stance.bank; }
            if(fall>8. && b.nick<=0.) { b.nick=.3; sound=Cue::Thud; }
            if(fall>5.) m.landing=.39;
        } else if(!flip) {
            b.rest=std::clamp(b.rest+(carried()?dt:-2.*dt),0.,.15);
            b.astride=b.rest>(astride?0.:.12);
            if(b.astride) { airborne=false; heave=p.z-floor; p.vz=0.; }
        }
    } else {
        const Undercart& f=UndercartOf(Ride());
        const Ramp* ramp=inner::OnRamp(p.x,p.y);
        if(ramp && ramp->base<1.) ramp=nullptr;
        build::Kick kick=toybox.Under(p,p,dx,dy); if(!kick.on) stadion.Kick(p,p,dx,dy,kick.on,kick.lip,kick.slope);
        if(ramp || kick.on) {
            // The foot of a ramp at full speed is a hard kink. The jump is at the other end, so the car is pressed onto it.
            const double climb=ramp?p.speed*(ramp->north?dy:dx)*ramp->dir*ramp->rise/ramp->run:p.speed*kick.slope,ease=1.-std::exp(-dt*16.);
            if(b.vz>climb) b.vz+=(climb-b.vz)*ease;
            b.nod-=b.nod*ease*.6;
        }
        double least=1e9;
        for(int i=0;i<f.wheels;i++) if(b.held[i]) least=std::min(least,b.z+f.a[i]*b.nose+f.b[i]*b.side-f.droop-b.ground[i]);
        const double over=b.z-p.z-f.droop;
        if(scales) {
            // On a wall of rock it holds on. Letting go and getting hold again, a few times a second, shook all of it.
            if(over>.2) { b.z-=over-.2; b.vz=std::min(b.vz,(p.z-prev.z)/dt); }
        } else if(!ramp && !kick.on && least<1e8 && (least>0. || over>.3)) {
            // None of its wheels reaches the ground. Over the top of a hill the air presses it down, the harder the faster
            // it goes, and so it keeps following the road. What is too much for that is a jump.
            const double rise=p.speed*std::tan(std::clamp(stance.pitch,-1.,1.)),away=b.vz-rise;
            if(away>0.) b.vz-=std::min(away,std::min(75.,1.5*std::abs(p.speed))*inner::Ease(least/.1)*dt);
            if((least>.12 && away>1.2) || over>.24) {
                p.z=b.z; p.pitch=std::atan(b.nose); p.bank=-std::atan(b.side*std::cos(p.pitch));
                b.astride=carried();
                if(b.astride) { b.rest=.15; heave=p.z-floor; p.vz=0.; }
                else { airborne=true; heave=0.; p.vz=b.vz; }
            }
        }
    }
    b.x=p.x; b.y=p.y; b.at=p.z;
    Shown();
    return true;
}

// Where the body and the wheels are, seen from the pose that everybody else knows.
void Game::Shown()
{
    const Pose& p=fleet[active];
    Motion& m=motion;
    const Chassis& b=m.chassis;
    const Undercart& f=UndercartOf(Ride());
    const bool hangs=airborne || b.astride;                            // its pose is that of its body, not of the ground under it
    if(hangs) { m.compression=m.squat=m.lean=0.; }
    else {
        m.compression=p.z-b.z;
        m.squat=std::atan(b.nose)-p.pitch;
        m.lean=Wrap(-std::atan(b.side*std::cos(std::atan(b.nose)))-p.bank);
    }
    const double nose=hangs?b.nose:std::tan(p.pitch),side=hangs?b.side:-std::tan(p.bank)/std::cos(p.pitch);
    for(int i=0;i<f.wheels;i++) m.hub[i]=b.foot[i]-(p.z+f.a[i]*nose+f.b[i]*side);
}
}
