// Boats, and the water they lie on. No engine types.
#include "IslandInner.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace hull
{
// ---- The coast, as the waves feel it. One map for the whole world, made the first time somebody asks.
constexpr double Cell=12.5,Edge=world::Far;
constexpr int Side=int(2.*Edge/Cell)+1;
struct Chart { std::vector<float> open,near,deep; };
const Chart& Map()
{
    static const Chart chart=[] {
        Chart c;
        const size_t all=size_t(Side)*Side;
        c.open.resize(all); c.near.resize(all); c.deep.resize(all);
        for(int j=0;j<Side;j++) for(int i=0;i<Side;i++) {
            const double z=Terrain(i*Cell-Edge,j*Cell-Edge);
            c.deep[size_t(j)*Side+i]=float(std::clamp(-z,-3.,60.));
            c.near[size_t(j)*Side+i]=z>-.35?0.f:1.e6f;
        }
        // How far to the nearest land, along the cells and across their corners.
        const float straight=float(Cell),slant=float(Cell*1.41421356);
        const auto pass=[&](int from,int to,int way) {
            for(int j=from;j!=to;j+=way) for(int i=from;i!=to;i+=way) {
                float& here=c.near[size_t(j)*Side+i];
                if(here<=0.f) continue;
                const auto see=[&](int x,int y,float more) { if(x>=0 && y>=0 && x<Side && y<Side) here=std::min(here,c.near[size_t(y)*Side+x]+more); };
                see(i-way,j,straight); see(i,j-way,straight); see(i-way,j-way,slant); see(i+way,j-way,slant);
            }
        };
        pass(0,Side,1); pass(Side-1,-1,-1);
        // How much water there is all round, half a kilometre each way: little in the bay and between the islands.
        constexpr int Reach=40;
        std::vector<double> sum(size_t(Side+1)*(Side+1),0.);
        for(int j=0;j<Side;j++) for(int i=0;i<Side;i++)
            sum[size_t(j+1)*(Side+1)+i+1]=(c.near[size_t(j)*Side+i]>0.f?1.:0.)+sum[size_t(j)*(Side+1)+i+1]+sum[size_t(j+1)*(Side+1)+i]-sum[size_t(j)*(Side+1)+i];
        for(int j=0;j<Side;j++) for(int i=0;i<Side;i++) {
            const int x0=std::max(0,i-Reach),x1=std::min(Side,i+Reach+1),y0=std::max(0,j-Reach),y1=std::min(Side,j+Reach+1);
            const double wet=(sum[size_t(y1)*(Side+1)+x1]-sum[size_t(y0)*(Side+1)+x1]-sum[size_t(y1)*(Side+1)+x0]+sum[size_t(y0)*(Side+1)+x0])/((x1-x0)*(y1-y0));
            double open=inner::Ease((wet-.5)/.45)*inner::Ease(c.near[size_t(j)*Side+i]/420.);
            // A lake is no sea, however wide it is.
            const double x=i*Cell-Edge,y=j*Cell-Edge;
            for(const Lake& l:Lakes) if(std::hypot((x-l.x)/(l.rx*1.25),(y-l.y)/(l.ry*1.25))<1.) open=0.;
            c.open[size_t(j)*Side+i]=float(open);
        }
        // Behind the cruise ship at its quay and round the floating ramps the water is as quiet as along a shore.
        const auto quiet=[&](double x0,double x1,double y0,double y1) {
            for(int j=int(std::floor((y0+Edge)/Cell+.5));j<=int(std::floor((y1+Edge)/Cell+.5));j++)
                for(int i=int(std::floor((x0+Edge)/Cell+.5));i<=int(std::floor((x1+Edge)/Cell+.5));i++) c.near[size_t(j)*Side+i]=0.f;
        };
        quiet(LinerX-20.,LinerX+20.,LinerY-.5*LinerLong,LinerY+.5*LinerLong);
        for(const Ramp& r:Ramps) if(r.base<=Afloat) quiet(r.y,r.y,r.start+r.dir*r.run*.5,r.start+r.dir*r.run*.5);
        pass(0,Side,1); pass(Side-1,-1,-1);
        return c;
    }();
    return chart;
}

// The waves: how long they are, which way they run and how high each is in sheltered water and at sea.
struct Train { double length,way,bay,sea; };
constexpr Train Trains[]={{8.5,.95,.30,.055},{14.,-.35,.40,.12},{24.,.55,.26,.25},{41.,.02,.05,.32},{67.,.33,0.,.24}};
constexpr int Many=int(std::size(Trains));
struct Going { double kx,ky,w,fade; };
const std::array<Going,Many>& Goings()
{
    static const std::array<Going,Many> all=[] {
        std::array<Going,Many> a{};
        for(int i=0;i<Many;i++) {
            const double k=inner::Tau/Trains[i].length;
            a[size_t(i)]={k*std::cos(Trains[i].way),k*std::sin(Trains[i].way),std::sqrt(9.81*k),1./(Trains[i].length*1.1)};
        }
        return a;
    }();
    return all;
}
// The sum of all of them at full strength, in metres: a ripple on a fine day, and something to hold on to in a storm.
double Sheltered(double strong) { return .085+.31*strong*strong; }
double AtSea(double strong) { return .25+1.15*std::pow(strong,1.6); }

constexpr double Heavy=15.;       // gravity for boats in the air and on the water: what his jumps were always made with
}

Coast CoastAt(double x,double y)
{
    const hull::Chart& c=hull::Map();
    const double u=std::clamp((x+hull::Edge)/hull::Cell,0.,hull::Side-1.001),v=std::clamp((y+hull::Edge)/hull::Cell,0.,hull::Side-1.001);
    const int i=int(u),j=int(v);
    const double a=u-i,b=v-j;
    const size_t at=size_t(j)*hull::Side+i;
    const auto mix=[&](const std::vector<float>& f) {
        return (double(f[at])*(1.-a)+double(f[at+1])*a)*(1.-b)+(double(f[at+hull::Side])*(1.-a)+double(f[at+hull::Side+1])*a)*b;
    };
    Coast out{mix(c.open),mix(c.near),mix(c.deep)};
    const double p=c.near[at],q=c.near[at+1],r=c.near[at+hull::Side],t=c.near[at+hull::Side+1];
    out.nx=((q-p)*(1.-b)+(t-r)*b)/hull::Cell; out.ny=((r-p)*(1.-a)+(t-q)*a)/hull::Cell;
    return out;
}

Swell Seaway(double x,double y,double time,double strong,double fine)
{
    const Coast c=CoastAt(x,y);
    Swell out;
    if(c.near<=0. || c.deep<=0.) return out;
    const double shallow=inner::Ease(c.deep/1.6);
    if(c.near<40. && (fine<=0. || fine<3.)) {
        // Little rollers that come in to the beach, as far apart as the lines of foam there.
        const double high=(.03+.05*strong)*inner::Ease((c.near-2.)/7.)*(1.-inner::Ease((c.near-16.)/22.))*inner::Ease(c.deep/.9);
        if(high>.0005) {
            constexpr double k=.21*inner::Tau;
            const double p=k*c.near+.34*inner::Tau*time+.9*std::sin(x*.045)+.8*std::sin(y*.05),s=std::sin(p),slope=high*std::cos(p)*(1.+.44*s);
            out.z+=high*(s+.22*(s*s-.5));
            out.sx+=slope*(k*c.nx+.0405*std::cos(x*.045)); out.sy+=slope*(k*c.ny+.04*std::cos(y*.05));
        }
    }
    const double bay=hull::Sheltered(strong)*shallow,sea=hull::AtSea(strong)*shallow;
    const auto& going=hull::Goings();
    for(int i=0;i<hull::Many;i++) {
        const hull::Train& t=hull::Trains[i];
        double high=bay*t.bay*(1.-c.open)+sea*t.sea*c.open;
        if(high<.0005) continue;
        // The longer a wave, the further from the beach it dies.
        high*=inner::Ease((c.near-3.)*going[size_t(i)].fade);
        if(fine>0.) high*=std::clamp(t.length/fine-1.,0.,1.);
        if(high<.0005) continue;
        const hull::Going& g=going[size_t(i)];
        const double p=g.kx*x+g.ky*y-g.w*time,s=std::sin(p),slope=high*std::cos(p)*(1.+.44*s);
        out.z+=high*(s+.22*(s*s-.5));        // the crests are sharper than the troughs
        out.sx+=slope*g.kx; out.sy+=slope*g.ky;
    }
    return out;
}

// ---- Wakes

void Wake::Pass(double x,double y,double speed,double time)
{
    if(count>0) {
        const Knot& newest=knots[size_t(head)];
        if(time<newest.time || std::hypot(x-newest.x,y-newest.y)>30.) count=0;        // put somewhere else
        else if(time-newest.time<Every) return;
    }
    head=count?(head+1)%Most:0;
    count=std::min(Most,count+1);
    knots[size_t(head)]={x,y,time,speed};
}
void Wake::Fit(double time)
{
    while(count>0 && time-knots[size_t((head-count+1+Most)%Most)].time>Life) --count;
    x0=y0=1.e9; x1=y1=-1.e9;
    for(int i=0;i<count;i++) {
        const Knot& k=knots[size_t((head-i+Most)%Most)];
        const double r=wide+2.5+(time-k.time)*2.6;
        x0=std::min(x0,k.x-r); y0=std::min(y0,k.y-r); x1=std::max(x1,k.x+r); y1=std::max(y1,k.y+r);
    }
}
void Wake::Add(double x,double y,double time,Swell& out) const
{
    if(count<2 || x<x0 || x>x1 || y<y0 || y>y1) return;
    // The nearest piece of the way it went. Both arms of the V run away from there as it gets older.
    double best=1.e9,side=0.,age=0.,speed=0.,ux=0.,uy=0.;
    for(int i=0;i+1<count;i++) {
        const Knot &a=knots[size_t((head-i+Most)%Most)],&b=knots[size_t((head-i-1+Most)%Most)];       // newer, older
        const double dx=b.x-a.x,dy=b.y-a.y,size=dx*dx+dy*dy;
        if(size<1.e-4) continue;
        double t=((x-a.x)*dx+(y-a.y)*dy)/size;
        if(t<0. && i==0) continue;                       // ahead of the boat there is nothing
        t=std::clamp(t,0.,1.);
        const double ox=x-a.x-dx*t,oy=y-a.y-dy*t,far=ox*ox+oy*oy;
        if(far>=best) continue;
        const double root=std::sqrt(size);
        best=far; age=time-a.time-(b.time-a.time)*t; speed=a.speed+(b.speed-a.speed)*t;
        ux=-dy/root; uy=dx/root; side=ox*ux+oy*uy;
    }
    if(best>=1.e9 || age<0. || age>Life) return;
    const double off=std::abs(side),arm=wide*.5+1.7*age,thick=.75+.42*age;
    const double strength=high*inner::Ease(speed/9.)*(1.-inner::Ease(age/Life))*inner::Ease((age+.1)*3.);
    if(strength<.004 || off>arm+3.*thick) return;
    const double q=(off-arm)/thick,crest=std::exp(-q*q);
    // Two walls of water with a trough between them, that fills up again.
    const double r=off/std::max(.3,arm),hollow=.55*std::exp(-2.2*r*r)*std::exp(-age*1.1);
    out.z+=strength*(crest-hollow);
    const double slope=strength*(-2.*q/thick*crest+hollow*4.4*r/std::max(.3,arm))*(side<0.?-1.:1.);
    out.sx+=slope*ux; out.sy+=slope*uy;
}

// ---- Hulls

// Character per model. What is not in the list follows from its size.
Keel KeelOf(const Model& m)
{
    struct Known { const char* id; Keel keel; };
    static const Known known[]={
        //               draft damp  trim  plane lean  grip helm  coast drag brake
        {"Waverunner", { .42,  3.6,  .105, .20,  .44,  3.1, 7.,   1.6,  .50, 15.}},
        {"Duikboot",   {1.05,  3.4,  .030, .0,   .16,  3.2, 3.2,  1.3,  .36, 11.}},
        {"Boat",       { .62,  3.6,  .085, .20,  .30,  3.4, 5.,   1.6,  .42, 14.}},
        {"Tecnomar",   { .72,  3.5,  .075, .22,  .26,  3.2, 4.5,  1.6,  .36, 15.}},
        {"SeaRay",     {1.15,  3.,   .050, .14,  .15,  2.8, 2.2,  1.1,  .24,  9.}},
        {"Yacht",      {1.25,  2.9,  .040, .10,  .12,  2.8, 2.,   1.,   .24,  8.}},
        {"Ferry",      {2.1,   2.4,  .014, .0,   .055, 2.4, 1.2,  .8,   .20,  5.5}},
        {"Sail",       { .95,  2.6,  .012, .0,   .05,  5.,  3.,   .8,   .24,  5.}},
        {"Arrenslee",  { .35,  3.6,  .030, .06,  .10,  3.2, 5.,   1.6,  .42, 14.}},
        {"Vliegauto",  { .60,  3.8,  .080, .16,  .24,  3.6, 6.,   1.8,  .42, 16.}}};
    for(const Known& k:known) if(!std::strcmp(k.id,m.id)) return k.keel;
    if(m.wagen && m.wagen->keel.draft>0.) return m.wagen->keel;
    const double big=std::clamp((m.length-4.)/20.,0.,1.);
    return {.5+1.6*big,3.6-1.1*big,.09*(1.-big)+.01,.2*(1.-big),.3*(1.-big)+.05,3.4-big,5.-3.5*big,1.6-.8*big,.42-.22*big,14.-8.*big};
}

// The surface with everything on it. `own` is a wake that does not count while it is young: nobody climbs his own bow wave.
Swell Game::Surf(double x,double y,double fine,int own) const
{
    Swell s=Seaway(x,y,time,weather.wind,fine);
    for(const Wake& w:wakes) if(w.id!=own) w.Add(x,y,time,s);
    return s;
}

// How high the water stands here and now, waves and all. `z` tells the upper pool from the lower one.
double Game::Water(double x,double y,double z) const
{
    if(const Basin* pool=Pool(x,y,z)) return pool->level;
    return Surf(x,y).z;
}

// A hull that only goes along with the water: the ships that keep their own course, buoys, a duck.
Pose Game::Riding(Pose p,double length,double width) const
{
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),l=std::max(.3,length*.36),w=std::max(.3,width*.4),fine=std::max(length,width)*.9;
    const double bow=Surf(p.x+c*l,p.y+s*l,fine).z,stern=Surf(p.x-c*l,p.y-s*l,fine).z;
    const double right=Surf(p.x-s*w,p.y+c*w,fine).z,left=Surf(p.x+s*w,p.y-c*w,fine).z;
    p.z+=(bow+stern+right+left)*.25;
    p.pitch+=std::atan((bow-stern)/(2.*l))*.8;
    p.bank-=std::atan((right-left)/(2.*w))*.6;
    return p;
}

// One step of one hull. The water pushes up at six places, as deep as each of them lies in it, and it brakes whatever
// moves through it. Bow and stern, left and right, every bob and roll follow from that. `trim` and `lean` are what the
// engine and the rudder do to it, as an angle it would come to rest at; `lift` is how far speed raises it.
void Game::Heave(Pose& p,Buoy& h,double length,double width,const Keel& k,double trim,double lean,double lift,double dt,int own)
{
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),nose=std::sin(p.pitch),heel=std::sin(p.bank);
    const double reach=length*.42,beam=width*.4,long2=.084*length*length,wide2=.1156*width*width;
    double up=0.,nod=0.,tip=0.,wet=0.;
    for(int i=0;i<6;i++) {
        const double along=(1-i/2)*reach,aside=i%2?beam:-beam;
        const double water=Surf(p.x+c*along-s*aside,p.y+s*along+c*aside,0.,own).z;
        const double z=p.z+along*nose-aside*heel,deep=(water+Afloat+k.draft-z)/k.draft;
        const double rise=h.fresh?0.:std::clamp((water-h.last[size_t(i)])/dt,-14.,14.),sink=p.vz+along*h.nod-aside*h.roll;
        h.last[size_t(i)]=water;
        if(deep<=0.) continue;
        const double in=std::min(1.,deep);
        // Pushed right under, the closed deck makes it come up the harder.
        const double over=std::max(0.,deep-1.35);
        const double push=std::clamp(hull::Heavy*(std::min(deep,2.8)+1.6*over*over)+k.damp*(in+.8*std::min(1.5,over))*(rise-sink),0.,140.);
        up+=push; nod+=push*along; tip-=push*aside; wet+=in;
    }
    h.fresh=false;
    h.wet=wet/6.;
    const double stiff=hull::Heavy/k.draft*1.39*h.wet;
    p.vz+=(up/6.-hull::Heavy+lift*hull::Heavy/k.draft*h.wet)*dt;
    h.nod+=(nod/6./long2+trim*stiff)*dt;
    h.roll+=(tip/6./wide2+lean*stiff)*dt;
    if(h.wet<=0.) {
        // In the air it looks where it goes, and comes down flat enough.
        const double ahead=std::clamp(std::atan2(p.vz,std::max(12.,std::abs(p.speed)))*.7,-.45,.5);
        h.nod+=((ahead-p.pitch)*9.-h.nod*3.2)*dt;
        h.roll+=(-p.bank*7.-h.roll*2.6)*dt;
        h.dry+=dt;
    } else h.dry=0.;
    // It rights itself, whatever the sea does.
    if(std::abs(p.bank)>.5) h.roll-=((p.bank-std::copysign(.5,p.bank))*80.+h.roll*5.)*dt;
    if(std::abs(p.pitch)>.45) h.nod-=((p.pitch-std::copysign(.45,p.pitch))*80.+h.nod*5.)*dt;
    // On the turbo a wave throws it up, but never higher than a house: that is fun, and higher is only frightening.
    if(h.wet>0. && p.vz>6.) p.vz-=(p.vz-6.)*std::min(1.,14.*dt);
    p.vz=std::clamp(p.vz,-40.,30.);
    h.nod=std::clamp(h.nod,-4.,4.); h.roll=std::clamp(h.roll,-5.,5.);
    p.z+=p.vz*dt;
    p.pitch+=h.nod*dt; p.bank+=h.roll*dt;
}

// Somebody bumps into his boat, or into what he flies. Jolt sends it off and turns it round; this makes it rock, and
// the water or the air brings it to rest again. Pushed above its middle it leans away, pushed up at the bow the bow rises.
void Game::Buffet(double x,double y,double z,double jx,double jy,double jz)
{
    if(active==Foot || Driving()) return;
    Pose& p=fleet[active];
    const Model& m=Ride();
    const double mass=std::max(.3,Crash::Mass(m)),cy=std::cos(p.yaw),sy=std::sin(p.yaw),rx=x-p.x,ry=y-p.y;
    const double ahead=(jx*cy+jy*sy)/mass,aside=(jy*cy-jx*sy)/mass,up=std::clamp(jz/mass,-6.,6.);
    const double a=rx*cy+ry*sy,s=ry*cy-rx*sy,high=std::clamp(z-p.z-.4,-.5,1.5);
    const double nod=std::clamp((up*a-ahead*high)/(.084*m.length*m.length),-.8,.8),tip=std::clamp((aside*high-up*s)/(.1156*m.width*m.width),-1.4,1.4);
    if(Sailing()) { hulls[active].nod+=nod; hulls[active].roll+=tip; p.vz+=up; }
    else if(airborne) { aloft.nod+=nod*.5; aloft.roll+=tip*.5; p.vz+=up; }
}

void Game::Sail(const Control& c,double dt)
{
    Pose& p=fleet[active];
    Buoy& h=hulls[active];
    const Handling hull=Ride().drive;
    const Keel k=KeelOf(Ride());
    const double gas=std::clamp(c.go,0.,1.), brake=std::clamp(c.brake,0.,1.);
    const double steer=std::clamp(c.steer,-1.,1.);
    const double rush=padBoost>0.?.35:0.;
    const double wet=std::min(1.,h.wet*1.5);
    // What a knock left on it, along and across.
    double nx=std::cos(p.yaw),ny=std::sin(p.yaw);
    p.speed+=crash.kickX*nx+crash.kickY*ny;
    double side=crash.kickY*nx-crash.kickX*ny;
    double target=brake>.03?-10.*brake:std::max(gas,rush>0.?1.:0.)*hull.top*wagens.pull*(1.+boost*.45+rush+wagens.Rush(Ride())+kindness);
    if (towing) {
        hitch=std::max(0.,hitch-dt);
        if(std::abs(steer)<.15) {
            // Assist the turn and find the middle of the arch. Steering always wins.
            const double goal=std::atan2(std::min(-8.,std::max(-106.,174.-p.y)),PierX+7.-p.x);
            p.yaw=Wrap(p.yaw+std::clamp(Wrap(goal-p.yaw),-dt*2.35,dt*2.35));
        }
        target=hitch>.15?0.:std::min(target,22.);
    }
    if (pause>0.) target=0.;
    // With nobody at the wheel it goes along with the wind, but not onto the shore.
    Breeze drift=Wind(2.);
    const double loose=.055*inner::Ease((CoastAt(p.x,p.y).near-25.)/60.)*(towing || pause>0.?0.:1.);
    drift.x*=loose; drift.y*=loose;
    const double v=p.speed;
    h.thrust=Approach(h.thrust,target>v+.2 && brake<.03?1.:0.,dt*3.5);
    if (wet>0.) {
        if(brake>.03) p.speed=Approach(v,target,(v>0.?k.brake+.3*v:std::min(9.,hull.power))*wet*dt);
        else if(target>v) {
            // The propeller pulls hard at first; the water holds it back more and more.
            const double held=std::max(0.,v)/std::max(1.,target),power=hull.power+boost*10.+rush*40.;
            p.speed=std::min(target,v+1.3*power*(.35+.65*h.thrust)*(1.-held*held*held)*wet*dt);
        }
        else { const double rest=target>.1?target:drift.x*nx+drift.y*ny; p.speed=Approach(v,rest,(k.coast+k.drag*std::abs(v-rest))*wet*dt); }
        // Down a wave it runs, up a wave it climbs.
        const double slope=(h.last[0]+h.last[1]-h.last[4]-h.last[5])/(1.68*Ride().length);
        p.speed-=4.5*std::clamp(slope,-.35,.35)*wet*std::min(1.,std::abs(p.speed)/4.)*dt;
    }
    const double turn=1.12*hull.agility/(1.+std::abs(p.speed)*.024)*steer*(p.speed<-.2?-1.:1.)*(airborne?.4:1.);
    h.turn+=(turn-h.turn)*(1.-std::exp(-k.helm*dt));
    const double bend=h.turn*dt;
    p.yaw=Wrap(p.yaw+bend);
    // The bow comes round first. The boat itself still goes the old way for a moment: that is the skid.
    const double ahead=p.speed*std::cos(bend)+side*std::sin(bend);
    side=side*std::cos(bend)-p.speed*std::sin(bend);
    p.speed=ahead;
    nx=std::cos(p.yaw); ny=std::sin(p.yaw);
    const double calm=drift.y*nx-drift.x*ny,was=side;
    side=calm+(side-calm)*std::exp(-k.grip*wet*dt);
    if(std::abs(p.speed)>2. && std::abs(was)>std::abs(side)) p.speed+=.75*(std::copysign(std::sqrt(p.speed*p.speed+was*was-side*side),p.speed)-p.speed);
    crash.kickX=-ny*side; crash.kickY=nx*side;
}

bool Game::Dives(Vehicle v) const { return !std::strcmp(Ride(v).id,"Duikboot"); }

double Game::Depth(const Pose& p) const
{
    // The bottom under it, and what is coming: it climbs over a reef before it is there.
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),go=p.speed<-.5?-1.:1.,look=5.+std::abs(p.speed)*2.6;
    double top=Bed(p.x,p.y);
    for(double ahead:{.15,.32,.55,.8,1.}) top=std::max(top,Bed(p.x+c*go*look*ahead,p.y+s*go*look*ahead));
    // To both sides as far as it can get in a bend: a jetty he turns towards counts before its bow points at it.
    for(double side:{-.85,-.5,.5,.85}) for(double ahead:{.25,.5,.75}) if(ahead<.6 || std::abs(side)<.6) top=std::max(top,Bed(p.x+std::cos(p.yaw+side)*go*look*ahead,p.y+std::sin(p.yaw+side)*go*look*ahead));
    for(double side:{-3.,3.}) top=std::max(top,Bed(p.x-s*side,p.y+c*side));
    const double room=std::min(-top-2.6,24.);
    return room<2.?0.:room;
}

// Down and up again. True while it is so deep that the waves have no hold on it.
bool Game::Submerge(const Control& c,double dt)
{
    Pose& p=fleet[active];
    Buoy& h=hulls[active];
    p.z+=fathoms;                                               // where it would float; Wallow takes it off again
    if(airborne) { fathoms=sinking=0.; return false; }
    if(c.up<-.3 && !dives && Depth(p)>0.) dives=true;
    const double want=dives?Depth(p):0.;
    const double rate=std::clamp((want-fathoms)*1.1,-7.5,3.2);      // up faster than down: the shores are steep in places
    sinking+=(rate-sinking)*(1.-std::exp(-dt*2.4));
    fathoms=std::max(0.,fathoms+sinking*dt);
    // Whatever happens it never touches the bottom.
    const double most=std::max(0.,-Bed(p.x,p.y)-1.5);
    if(fathoms>most) { fathoms=std::max(most,fathoms-(fathoms<1.6?7.:14.)*dt); sinking=std::min(0.,sinking); }
    if(want<=0. && fathoms<.03) fathoms=sinking=0.;
    if(fathoms<.9) return false;
    p.z+=(Afloat-p.z)*(1.-std::exp(-dt*2.));
    p.vz=0.; h.nod=h.roll=0.; h.wet=1.; h.dry=0.; h.fresh=true; h.last.fill(0.);
    p.pitch+=(-std::atan2(sinking,std::max(6.,std::abs(p.speed)))*.75-p.pitch)*(1.-std::exp(-dt*2.2));
    const double tilt=.30*std::clamp(h.turn,-1.,1.)*std::min(1.,std::abs(p.speed)/8.);
    p.bank+=(tilt-p.bank)*(1.-std::exp(-dt*2.6));
    return true;
}

// After it has moved: up and down with the water, over a floating ramp, through the air, along the beach.
// False when that was the end of it.
bool Game::Wallow(const Control& c,const Pose& prev,double floor,double dt)
{
    Pose& p=fleet[active];
    Buoy& h=hulls[active];
    const Model& m=Ride();
    const Keel k=KeelOf(m);
    const double dx=std::cos(p.yaw),dy=std::sin(p.yaw);
    const bool under=diver && Submerge(c,dt);
    const Ramp* ramp=under?nullptr:inner::OnRamp(p.x,p.y);
    const Ramp* last=under?nullptr:inner::OnRamp(prev.x,prev.y);
    if (ramp && ramp->base>1.) ramp=nullptr;
    if (last && last->base>1.) last=nullptr;
    if (!airborne && ramp && !last && floor>1.3) {
        // The tall end and the sides of a floating ramp are a soft bumper.
        p.x=prev.x; p.y=prev.y; p.speed*=-.31; ramp=nullptr;
    }
    // Slow it lies deep, under power the bow comes up, and at speed it runs on top.
    const double pace=std::abs(p.speed)/std::max(1.,m.drive.top),quick=std::min(1.2,pace);
    const double hump=p.speed>0.?std::min(1.,quick*2.2)*(1.-.5*inner::Ease((quick-.4)/.6)):0.;
    const double trim=k.trim*(hump*(.55+.45*h.thrust)-(h.thrust<.1?.35*quick:0.));
    const double wheel=1.12*m.drive.agility/(1.+std::abs(p.speed)*.024);
    double lean=k.lean*std::clamp(h.turn/std::max(.05,wheel),-1.,1.)*std::min(1.,std::abs(p.speed)/12.)*(p.speed<0.?-.4:1.);
    if(!std::strcmp(m.id,"Sail")) { const Breeze w=Wind(6.); lean+=std::clamp((w.y*dx-w.x*dy)*.02,-.3,.3); }     // the wind in its sail
    else if(m.wagen && m.wagen->sail>0.) lean+=wagens.heel*(m.wagen->gait==wagen::Gait::Sails?.34:.08);
    const double fall=-p.vz;
    if(!under) Heave(p,h,m.length,m.width,k,trim,lean,k.plane*inner::Ease((quick-.25)/.75),dt,OwnWake);
    if (ramp && !airborne) {
        // From the side it is pushed up onto it, quickly but not in one frame.
        const double slope=ramp->rise/ramp->run,climb=(ramp->north?dy:dx)*ramp->dir;
        if(p.z<floor) {
            p.z=std::min(floor,std::max(p.z,prev.z+dt*(5.+std::abs(p.speed)*.4)));
            p.vz=std::max(std::min(p.vz,0.)+std::max(0.,p.speed*climb*slope),p.speed*climb*slope);
            p.pitch=Approach(p.pitch,std::atan(slope)*climb,dt*5.);
            p.bank=Approach(p.bank,0.,dt*2.);
            h.nod=h.roll=0.; h.wet=1.; h.fresh=true;
        }
    } else if (last && !airborne && inner::Along(*last,p.x,p.y)>last->run && prev.z>1.) {
        airborne=true;
        p.vz=std::max(2.,p.speed*(last->north?dy:dx)*last->dir*last->rise/last->run);
        h.nod=0.; h.wet=0.; h.fresh=true;
        sound=Cue::Lift;
    }
    if (!airborne && !ramp && fathoms<=0. && h.dry>.12 && p.z-Surf(p.x,p.y,0.,OwnWake).z>.45) airborne=true;       // off the top of a wave
    else if (airborne && h.wet>.15) {
        airborne=false;
        h.slam=fall;
        if(fall>2.6 && airTime>.2) {
            spray=p; spray.z=Surf(p.x,p.y).z;
            if(fall>5.) splash=.95;
            sound=Cue::Splash;
            motion.landing=.39;
            // The flat bottom meets the water: it loses some of its speed there.
            p.speed*=1.-std::min(.16,fall*.012);
        }
    }
    if (Floater()) {
        // Up the beach on its wheels. A quay wall is still a wall.
        const double bed=Terrain(p.x,p.y);
        if (bed>-.3 && bed<.9 && Surface(p.x,p.y)<1.2) { heave=p.z-bed; p.vz=0.; airborne=false; Shift(Kind::Car); }
    }
    if (Is(Kind::Boat) && Terrain(p.x,p.y)>-.08) {
        if (crash.Aground(*this,prev)) return false;
        // Head on he bounces back. Otherwise he runs along the beach, and slowly turns away from it.
        const double sx=Terrain(prev.x+1.5,prev.y)-Terrain(prev.x-1.5,prev.y),sy=Terrain(prev.x,prev.y+1.5)-Terrain(prev.x,prev.y-1.5),rise=std::hypot(sx,sy);
        const double ux=rise>.01?sx/rise:0.,uy=rise>.01?sy/rise:0.,mx=p.x-prev.x,my=p.y-prev.y,size=std::hypot(mx,my),into=mx*ux+my*uy,off=into+.15*dt;
        const double x=prev.x+mx-ux*off,y=prev.y+my-uy*off;
        if (rise>.01 && (into<.7*size || std::abs(p.speed)<3.) && Terrain(x,y)<=std::max(-.08,Terrain(prev.x,prev.y))) {
            p.x=x; p.y=y;
            // Only what goes inland is taken off it. What goes along the beach stays, whichever way the bow points.
            const double hx=std::cos(p.yaw),hy=std::sin(p.yaw);
            double vx=p.speed*hx+crash.kickX,vy=p.speed*hy+crash.kickY;
            const double inward=std::max(0.,vx*ux+vy*uy);
            vx-=inward*ux; vy-=inward*uy;
            p.speed=vx*hx+vy*hy;
            const double aside=vy*hx-vx*hy;
            crash.kickX=-hy*aside; crash.kickY=hx*aside;
            const double push=c.brake>.03 || p.speed<-.5?-1.:1.,nose=push*(hx*ux+hy*uy);
            if(nose>0.) {
                const double side=hy*ux-hx*uy;       // which way is nearest along it
                // His rudder only chooses while the bow is square to the beach: after that it never turns back into the sand.
                const double way=std::abs(c.steer)>.2 && nose>.92?(c.steer>0.?1.:-1.):(side<0.?-1.:1.)*push;
                p.yaw=Wrap(p.yaw+way*nose*1.1*dt);
            }
        }
        else {
            p.x=prev.x; p.y=prev.y; p.speed*=-.31; crash.kickX=crash.kickY=0.;
            if(rise>.01 && std::abs(p.speed)<1.) {
                // Caught in a notch of the shore: it slides back off the sand, and the bow comes round to the open side.
                const double x2=prev.x-ux*1.4*dt,y2=prev.y-uy*1.4*dt,push=c.brake>.03?-1.:1.;
                if(Terrain(x2,y2)<=Terrain(prev.x,prev.y)) { p.x=x2; p.y=y2; }
                const double nose=push*(std::cos(p.yaw)*ux+std::sin(p.yaw)*uy),side=std::sin(p.yaw)*ux-std::cos(p.yaw)*uy;
                if(nose>0.) p.yaw=Wrap(p.yaw+(side<0.?-1.:1.)*push*nose*.9*dt);
            }
        }
        if(std::hypot(p.x-ashoreX,p.y-ashoreY)>2.5) { ashoreX=p.x; ashoreY=p.y; ashore=0.; }
        ashore=std::min(3.,ashore+dt);
    }
    else if(!Is(Kind::Boat) || std::hypot(p.x-ashoreX,p.y-ashoreY)>2.5) { ashoreX=p.x; ashoreY=p.y; ashore=0.; }
    // A long boat touches the beach with its bow while its middle still lies in deep water: that counts as well, or he pushes against the sand for ever.
    else if(const double tip=(c.brake>.03?-.5:.5)*m.length+(c.brake>.03?-1.:1.);!airborne && c.go+c.brake>.1 && std::abs(p.speed)<3. && Terrain(p.x+dx*tip,p.y+dy*tip)>-.08) ashore=std::min(3.,ashore+dt);
    else if(ashore>0.) ashore=std::min(3.,ashore+dt);
    if(ashore>.8 && Is(Kind::Boat) && c.go+c.brake>.1) {
        // In a nook of the shore he may push whichever way he likes: after a moment the waves lift it off, and the bow comes round to the deepest water.
        double ox=0.,oy=0.;
        for(int n=0;n<24;n++) { const double a=n*inner::Tau/12.,far_=n<12?7.:18.,depth=std::clamp(-Terrain(p.x+far_*std::cos(a),p.y+far_*std::sin(a)),-1.,3.); ox+=depth*std::cos(a); oy+=depth*std::sin(a); }
        if(const double l=std::hypot(ox,oy);l>.2) {
            const double much=std::min(1.,(ashore-.8)*1.6),reach=2.6*much*dt,astern=c.brake>.03?-1.:1.;
            // Straight out if it can, and else along the side of whatever lies there.
            for(double turn:{0.,.7,-.7,1.3,-1.3}) {
                const double a=std::atan2(oy,ox)+turn,x2=p.x+std::cos(a)*reach,y2=p.y+std::sin(a)*reach;
                if(Terrain(x2,y2)>std::max(-.08,Terrain(p.x,p.y))) continue;
                p.x=x2; p.y=y2; break;
            }
            const double off=Wrap(std::atan2(oy,ox)+(astern<0.?inner::Tau*.5:0.)-p.yaw); p.yaw=Wrap(p.yaw+std::clamp(off,-2.2*much*dt,2.2*much*dt));
            // As long as it still looks at the land the screw only churns up sand.
            if(std::cos(off)<.6 && p.speed*astern>0.) p.speed*=std::exp(-(6.+30.*std::clamp(ashore-1.4,0.,1.))*much*dt);      // and after a second and a half, in a notch where it cannot turn, not even that: first it goes out backwards
        }
    }
    p.z-=fathoms;
    return true;
}

// Once a frame, before anything moves: the wakes of whatever sails near him.
void Game::Tide()
{
    const Pose& me=Player();
    for(Wake& w:wakes) if(w.id==OwnWake && !Sailing()) w.Fit(time);
    const auto track=[&](int id) -> Wake& {
        for(Wake& w:wakes) if(w.id==id) return w;
        wakes.emplace_back();
        wakes.back().id=id;
        return wakes.back();
    };
    if(Sailing()) {
        Wake& w=track(OwnWake);
        w.wide=Ride().width; w.high=.03+.06*Ride().width;
        const double stern=Ride().length*.3;
        if(hulls[active].wet>.2 && !Submerged()) w.Pass(me.x-stern*std::cos(me.yaw),me.y-stern*std::sin(me.yaw),std::max(0.,me.speed),time);
        w.Fit(time);
    }
    Ships(me);
    for(size_t i=0;i<wakes.size();) {
        if(wakes[i].id!=OwnWake) wakes[i].Fit(time);
        if(wakes[i].count==0) { wakes[i]=wakes.back(); wakes.pop_back(); } else ++i;
    }
}
// For whoever else leaves one: the boats he races against.
void Game::Furrow(int id,const Pose& boat,double length,double width)
{
    Wake* mine=nullptr;
    for(Wake& w:wakes) if(w.id==id) mine=&w;
    if(!mine) { wakes.emplace_back(); mine=&wakes.back(); mine->id=id; }
    mine->wide=width; mine->high=.03+.06*width;
    mine->Pass(boat.x-length*.3*std::cos(boat.yaw),boat.y-length*.3*std::sin(boat.yaw),boat.speed,time);
}

// The boats he is not in. Near him they lie at their moorings in real water: they bob, they swing on their line and
// a passing wake rocks them. Further away they wait.
void Game::Moor(double dt)
{
    const Pose& me=Player();
    for(int v=1;v<VehicleCount;v++) {
        if(v==active || !present[v] || KindOf(Vehicle(v))!=Kind::Boat) continue;
        Pose& p=fleet[v];
        Buoy& h=hulls[size_t(v)];
        if(std::abs(p.x-me.x)>170. || std::abs(p.y-me.y)>170. || p.z>6.) { h.fresh=true; h.moored=false; continue; }
        if(crash.Tossed(v)) { h.moored=false; continue; }
        if(p.z<-1.2 && Dives(Vehicle(v))) {
            // He swam out of it: it hangs there waiting for him. When he is up again it comes up too.
            h.fresh=true; h.moored=false; p.speed=p.vz=0.;
            p.pitch*=std::exp(-dt); p.bank*=std::exp(-dt);
            if(!Swimming() || std::hypot(p.x-me.x,p.y-me.y)>45.) p.z=std::min(-1.19,p.z+1.6*dt);
            continue;
        }
        if(!h.moored || std::hypot(p.x-h.ax,p.y-h.ay)>2.5) {
            h=Buoy{}; h.moored=true;
            h.ax=p.x; h.ay=p.y; h.ayaw=p.yaw;
            p.vz=p.speed=0.;
        }
        const Model& m=Ride(Vehicle(v));
        const Keel k=KeelOf(m);
        const Swell s=Surf(p.x,p.y,m.length*.7);
        const double heavy=1./(1.+m.length*.08);
        h.vx+=(-s.sx*9.*heavy-(p.x-h.ax)*.8-h.vx*.9)*dt;
        h.vy+=(-s.sy*9.*heavy-(p.y-h.ay)*.8-h.vy*.9)*dt;
        h.turn+=(-Wrap(p.yaw-h.ayaw)*.7-h.turn*.8+(s.sx*std::sin(p.yaw)-s.sy*std::cos(p.yaw))*.5*heavy)*dt;
        p.x+=h.vx*dt; p.y+=h.vy*dt;
        const double far=std::hypot(p.x-h.ax,p.y-h.ay);
        if(far>.7) { p.x=h.ax+(p.x-h.ax)*.7/far; p.y=h.ay+(p.y-h.ay)*.7/far; h.vx*=.5; h.vy*=.5; }
        p.yaw=Wrap(p.yaw+h.turn*dt);
        Heave(p,h,m.length,m.width,k,0.,0.,0.,dt,-2);
    }
}
}
