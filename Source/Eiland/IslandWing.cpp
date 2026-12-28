// Everything that flies: planes, helicopters, the balloon, the flying car and the parachute. No engine types.
#include "IslandInner.h"
#include "IslandStrook.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace wing
{
// Character per plane: what follows from its size unless it has a line of its own.
struct Frame
{
    double bank;      // how far it leans with the stick right over, rad
    double roll;      // how quickly it gets there, 1/s
    double quick;     // how soon the wings make it go where the nose points, 1/s
    double pull;      // the most they can carry on top of its weight, m/s2
    double bumps;     // what a gust does to it
};
Frame FrameOf(const Model& m)
{
    struct Known { const char* id; Frame frame; };
    static const Known known[]={
        //              bank  roll quick pull bumps
        {"Plane",      { 1.,  5.2, 3.6,  40., 1.}},
        {"Cessna172",  { .95, 4.6, 3.3,  38., 1.}},
        {"Gulfstream", { .85, 3.4, 2.7,  34., .6}},
        {"Liner",      { .68, 2.4, 2.1,  28., .4}},
        {"Boeing747",  { .6,  1.9, 1.8,  25., .3}}};
    for(const Known& k:known) if(!std::strcmp(k.id,m.id)) return k.frame;
    if(const wagen::Row* w=m.wagen; w && w->bank>0.) return {w->bank,w->rolls,w->quick,w->pull,w->bumps};
    const double big=std::clamp((m.length-7.)/20.,0.,1.);
    return {1.-.35*big,5.-2.8*big,3.5-1.6*big,40.-14.*big,1.-.65*big};
}
// And per rotor.
struct Rotor
{
    double lean;      // how far it leans forward to go, rad. It leans back further than that to stop.
    double swing;     // how fast it nods to and fro, 1/s: a light one quicker
    double still;     // how soon that ends
    double fin;       // how soon it goes where its nose points after a turn, 1/s
};
Rotor RotorOf(const Model& m)
{
    if(m.shifts) return {.30,6.4,.80,4.4};
    if(const wagen::Row* w=m.wagen; w && w->tilt>0.) return {w->tilt,w->swing,w->still,w->fin};
    if(!std::strcmp(m.id,"Ecureuil")) return {.40,4.8,.48,3.6};
    if(!std::strcmp(m.id,"AW139")) return {.34,3.8,.55,3.1};
    return {.38,4.4,.46,3.4};
}
constexpr double Weight=11.;      // gravity along the way of a plane. A toy has to show it, so for a fast one, that climbs at a small angle, it is more
// How hard the wheels brake: firmly at speed, and the last bit it rolls.
double Wheels(double speed) { const double v=std::abs(speed); return 5.+.35*v+std::clamp((v-16.)*.9,0.,10.); }
// Three sines that never meet, between -1 and 1.
double Gusts(double time,double phase) { return .5*std::sin(time*.83+phase)+.3*std::sin(time*1.93+phase*2.1+1.)+.2*std::sin(time*3.71+phase*.7+2.2); }
}

// The wind he feels at a height, in metres a second. It comes from the west and turns a little, and it blows in gusts:
// hardly any on a fine day, and a good push now and then in a storm.
Breeze Game::Wind(double z) const
{
    const double gust=1.+(.12+.22*weather.wind)*wing::Gusts(time,0.);
    const double strong=weather.wind*(7.+std::min(6.,std::max(0.,z)*.04))*gust,way=.35*std::sin(time*.021)+.2+.10*wing::Gusts(time*.6,4.);
    return {strong*std::cos(way),strong*std::sin(way)};
}

void Game::Fly(const Control& c,double dt)
{
    Pose& p=fleet[active];
    const Handling craft=Ride().drive;
    const wing::Frame f=wing::FrameOf(Ride());
    const double gas=std::clamp(c.go,0.,1.), brake=std::clamp(c.brake,0.,1.);
    double steer=std::clamp(c.steer,-1.,1.);
    const bool freeInput=std::abs(steer)>.19 || std::abs(c.up)>.2 || c.boost;
    const bool story=active==Aircraft;
    if (freeInput || brake>.05) guided=false;
    // Everything about the first flight is counted from where the first strip of the list begins (IslandStrook.h), so it moves along with the airfield.
    constexpr double From=strook::Strips[0].x0,Middle=strook::Strips[0].y0;
    if (story && airborne && !touchedDown && !freeInput && !autoLand && p.x>From+510. && p.x<From+704. &&
        std::abs(p.y-Middle)<40. && std::abs(Wrap(p.yaw))<.32 && brake<.1) guided=true;
    handje::Vlucht& air=stuurhand.vlucht;                  // the height he chose, and the way down onto a strip (IslandHulpVlucht.cpp)
    // The first flight is flown for him: rings along the way must not stretch the landing.
    const double rush=padBoost>0. && !guided && !autoLand?.35:0.;
    const double full=craft.top*(1.+.6*boost+rush+kindness), power=1.09*craft.power+boost*15.+rush*50.;
    aloft.touch=std::max(0.,aloft.touch-dt);
    // The propeller pulls hardest at first; the faster it goes, the more the air holds it back.
    const auto pull=[&](double goal) { const double u=std::max(0.,p.speed)/std::max(1.,goal); p.speed=std::min(goal,p.speed+power*(1.-u*u*u*u)*dt); };
    if(!airborne) {
        const double goal=autoLand || brake>.03 || pause>0.?0.:full*(gas>.04?gas:0.);
        // Standing still with the brake held for a moment it rolls back, at a walk: that is how he gets away from a wall.
        aloft.back=brake>.5 && gas<.1 && !autoLand && std::abs(p.speed)<(aloft.back>.5?9.:.3)?aloft.back+dt:0.;
        if(aloft.back>.5) p.speed=Approach(p.speed,-3.6,2.4*dt);
        else if(p.speed<0. && goal>0.) p.speed=Approach(p.speed,0.,8.*dt);
        else if(goal>p.speed) pull(goal);
        // Rolling out: the brakes bite at speed and let it come to a stop gently.
        else {
            // After the first flight a car stands waiting further along the strip: it brakes as hard as it takes to stop before it.
            const bool first=story && touchedDown && p.x>From+812. && p.x<From+912.;
            const double firm=first?std::min(24.,p.speed*p.speed*.5/std::max(1.,From+912.-p.x)):0.;
            p.speed=Approach(p.speed,goal,(goal>0.?12.:std::max(firm,wing::Wheels(p.speed)))*dt);
        }
        aloft.turn+=(steer*1.55*craft.agility/(1.+std::abs(p.speed)*.012)-aloft.turn)*(1.-std::exp(-dt*9.));
        p.yaw=Wrap(p.yaw+aloft.turn*dt);
        aloft.roll=aloft.nod=aloft.lift=0.;
        air.Rest();
        // It only leaves the ground when he wants it to: rolling out with the throttle closed it stays down, however fast.
        if (p.speed>craft.top*(Ride().wagen?Ride().wagen->lift:.37) && (gas>.04 || c.up>.2) && brake<.05 && !guided && pause<=0. && c.up>-.2) { airborne=true; sound=Cue::Lift; flightTime=0.; aloft.touch=0.; p.vz=.7; aloft.lift=3.; }
        if (!airborne) return;
    }
    // ---- In the air
    const bool lands=!wens.oud && air.Land(*this,c,dt);
    if(lands) steer=air.steer;
    const bool helped=guided || autoLand || brake>.04 || lands;
    double under=Floor(p.x,p.y,p.z);
    if(under>p.z+.5) under=Terrain(p.x,p.y);                // a bridge overhead
    const double high=std::max(0.,p.z-std::max(0.,under)-.13);
    // Landing for him it comes down steeply and slowly, and near the ground so slowly that nothing it meets there is a bang.
    const double slowest=craft.top*.33+(std::min(15.,craft.top*.33)-craft.top*.33)*inner::Ease((34.-high)/22.);
    const double goal=lands?std::max(air.speed,slowest):autoLand || brake>.03?slowest:guided?craft.top*(.56+(1.-.56)*std::clamp((From+858.-p.x)/120.,0.,1.))*std::max(gas,.56):gas>.04?full*gas:craft.top*.56;
    if(aloft.touch>0.) p.speed=Approach(p.speed,0.,wing::Wheels(p.speed)*dt);
    else if(goal>p.speed) pull(goal);
    else p.speed=Approach(p.speed,goal,(helped?20.:std::min(12.,1.5+.38*(p.speed-goal)))*dt);
    // Climbing costs speed and diving gives it. A steep bend costs a little.
    const double steep=p.vz/std::max(12.,std::hypot(p.speed,p.vz)),edge=std::sin(p.bank);
    if(!helped) p.speed-=(wing::Weight*std::max(1.,craft.top/57.)*steep+(roll>0.?0.:2.6*edge*edge))*dt;
    p.speed=std::max(p.speed,0.);

    // Where he wants it to go, as metres a second up.
    double lift=0.;
    if (guided) lift=std::clamp((Ground+std::max(0.,(From+848.-p.x)*.2)-p.z)*2.2,-19.,7.);
    else if (lands) lift=air.lift;
    else if (autoLand || brake>.04) lift=-17.;
    else if (!wens.oud) lift=air.Lift(*this,c,gas<=.08?0.:Ground+((p.x<From-8. || p.x>From+1032. || std::abs(p.y-Middle)>130.)?218.:64.),dt);
    else if (std::abs(c.up)>.08) lift=c.up*24.;
    else {
        // With the throttle open it finds a good height by itself; gliding it stays where it is. Hills it always clears.
        const double cruise=gas<=.08?-1.e3:(p.x<From-8. || p.x>From+1032. || std::abs(p.y-Middle)>130.)?218.:64.;
        double wanted=Ground+cruise;
        double over=0.;                      // what it takes to clear whatever stands in the way
        const double stride=std::max(45.,p.speed*.9);
        for(int ahead=1;ahead<=6;ahead++) {
            const double a=stride*ahead,top=Terrain(p.x+std::cos(p.yaw)*a,p.y+std::sin(p.yaw)*a)+38.;
            if(ahead<=4) wanted=std::max(wanted,top);
            over=std::max(over,(top-p.z)*p.speed/a);
        }
        // Keep whatever height the pilot chose above the cruising floor.
        lift=p.z>wanted?0.:std::clamp((wanted-p.z)*.65,0.,cruise>100. || gas<=.08?32.:15.);
        if(over>1.) lift=std::max(lift,std::min(over*1.15,48.));
    }
    // Too slow the wings carry less and less: it sinks, the nose goes down, and that gives it its speed back.
    // (They carry from the speed at which it leaves the ground: a gyrocopter does that at half the speed of the others, and used to drop straight back.)
    const double carries=inner::Ease((p.speed/craft.top-((Ride().wagen?Ride().wagen->lift:.37)-.15))/.16);
    if(!helped && aloft.touch<=0.) lift=std::min(lift,lift*carries-(gas>.5 && c.up>-.2?2.5:9.)*(1.-carries));
    // Near the ground the air under the wings holds it up: it floats, and comes down softly. Not when he dives at it with the throttle open.
    if(lift<0. && (helped || gas<.5 || aloft.touch>0.)) lift=std::max(lift,-(1.2+(helped?.95:.8)*high));
    if(air.wants) { air.wants=false; if(wagens.Loop(*this)) { sound=Cue::Lift; return; } }
    // The sea does not get it: with wheels under it, or with the gas open, it skims on.
    if(!wens.oud && !guided && !(autoLand && !lands) && !(Floats(active) && gas<.25)) lift=std::max(lift,air.Sea(*this));
    const double grip=std::clamp(p.speed*p.speed/(.3*craft.top*craft.top),.35,1.2);
    const double quick=high<45. && lift<0.?std::max(3.6,f.quick):f.quick;         // the flare comes in time, also for a big one
    const double asked=std::clamp((lift-p.vz)*quick*(helped?1.35:1.),-f.pull*(high<30. && lift>-20.?1.2:1.),f.pull*grip*(high<25.?1.4:1.));
    aloft.lift+=(asked-aloft.lift)*(1.-std::exp(-dt*3.4*quick));
    // Gusts rock it, but never when it is being flown for him or close to the ground.
    const double rough=helped?0.:weather.wind*weather.wind*f.bumps*inner::Ease((high-12.)/40.);
    if(aloft.touch>0.) { aloft.lift=0.; p.vz-=9.8*dt; }          // between two hops
    p.vz+=(aloft.lift+rough*5.*wing::Gusts(time*1.7,1.3))*dt;
    if (p.z>=875.) p.vz=std::min(0.,p.vz);
    p.z+=p.vz*dt;

    // The stick leans it over, and the wings pull it round the bend.
    double banked=0.;
    if(roll>0.) {
        roll+=dt;
        p.bank=inner::Tau*inner::Ease(roll/1.26);
        if (roll>=1.26) { roll=p.bank=0.; }
        aloft.roll=0.; banked=steer*.7;
    } else {
        double want=steer*f.bank*(high<6.?.4:1.);
        if(guided) want=std::clamp(Wrap(std::atan2(Middle-p.y,std::max(12.,From+852.-p.x))-p.yaw)*1.4,-.3,.3);
        if(aloft.touch>0.) want=0.;
        aloft.roll+=((want-p.bank)*f.roll*f.roll-1.75*f.roll*aloft.roll+rough*1.9*wing::Gusts(time*1.3,2.9))*dt;
        p.bank+=aloft.roll*dt;
        banked=std::sin(p.bank)/std::sin(f.bank);
    }
    const double pace=std::clamp(std::pow(craft.top/std::max(10.,p.speed),.3),.86,1.18);
    const double turn=.89*craft.agility*pace*(.82*banked+.18*steer);
    aloft.turn+=(turn-aloft.turn)*(1.-std::exp(-dt*12.));
    p.yaw=Wrap(p.yaw+(guided?0.:aloft.turn)*dt);
    if (guided) p.yaw=Approach(p.yaw,std::atan2(Middle-p.y,std::max(12.,From+852.-p.x)),dt*.82);
    // The wind takes it along a little.
    const Breeze wind=Wind(high);
    const double loose=helped?0.:.2*inner::Ease((high-8.)/40.);
    p.x+=wind.x*loose*dt; p.y+=wind.y*loose*dt;
    // The nose points where it goes, and a little above that when the wings have to work for it.
    const double slow=std::clamp(.62*craft.top/std::max(12.,p.speed),.5,1.7);
    const double work=std::clamp((.030+.045*slow*slow)*(1.+aloft.lift/22.)-.035,-.06,.16);
    // Low over the strip a long one keeps its tail off the ground.
    const double clear=std::asin(std::clamp((std::max(0.,high)+1.)/(.46*Ride().length),.02,.9));
    const double nose=std::min(clear,std::atan2(p.vz,std::max(30.,p.speed))+work), w=1.3*f.roll+.6;
    aloft.nod+=((nose-p.pitch)*w*w-1.7*w*aloft.nod)*dt;
    p.pitch+=aloft.nod*dt;
}

// Wheels on the ground. A plane hops once or twice, softly, and then it rolls out. False while it is still hopping.
bool Game::Alight(double floor)
{
    Pose& p=fleet[active];
    const double fall=-p.vz;
    motion.landing=.39;
    if(Is(Kind::Plane)) {
        const bool first=aloft.touch<=0.;
        if(fall>.8 && (first || (aloft.touch>1.5 && fall>1.5))) {
            if(first) sound=Cue::Thud;
            aloft.touch=first?2.5:1.4;
            p.vz=first?std::min(2.5,.6+.22*fall):.45*fall; p.z=floor+.14; aloft.lift=0.;
            return false;
        }
    } else if(fall>3.) sound=Cue::Thud;
    if(Is(Kind::Plane)) p.speed=std::max(0.,p.speed); else p.speed=0.;
    aloft.touch=0.; aloft.lift=aloft.nod=aloft.roll=0.;
    p.vz=0.;
    return true;
}

// Helicopters. The rotor pulls along its own axis: lean it forward and it goes, lean it back and it stops. The throttle
// flies forwards, the two face buttons climb and descend, and hands off it holds its place against the wind.
void Game::Hover(const Control& c,double dt)
{
    if(Ride().drive.top<20.) { Drift(c,dt); return; }
    Pose& p=fleet[active];
    const Handling craft=Ride().drive;
    const wing::Rotor f=wing::RotorOf(Ride());
    const double gas=std::clamp(c.go,0.,1.), brake=std::clamp(c.brake,0.,1.);
    const double steer=std::clamp(c.steer,-1.,1.);
    if (!airborne) {
        p.speed=Approach(p.speed,0.,dt*24.);
        p.pitch=Approach(p.pitch,0.,dt*2.); p.bank=Approach(p.bank,0.,dt*2.);
        aloft=Airs{};
        if (pause<=0. && (c.up>.2 || (gas>.25 && c.up>-.2))) {
            airborne=true; autoLand=false;
            sound=Cue::Lift;
            hold=p.z+(c.up>.2?3.:16.);
            p.vz=1.5;
        }
        return;
    }
    if (c.up>.2 || gas>.25) autoLand=false;
    const double rush=padBoost>0.?.35:0.;
    const bool jet=Ride().shifts;            // the flying car is as quick as a plane
    const double top=craft.top*(jet?1.2:1.);
    double target=autoLand?0.:(gas-.55*brake)*top*(1.+.5*boost+rush+kindness);

    const bool sets=!wens.oud && !jet && stuurhand.daal.Step(*this,c,dt,bounceCooldown>.15);       // he sets it down (IslandHulpHeli.cpp)
    const handje::Daal& down=stuurhand.daal;
    // A hillside steeper than it can climb: it goes slower in time, and up along it.
    if(!autoLand && target>0.) for(int step=1;step<=6;step++) {
        const double a=(.4+.5*std::abs(p.speed))*step,need=Surface(p.x+std::cos(p.yaw)*a,p.y+std::sin(p.yaw)*a)+5.-p.z;
        if(need>0. && c.up>-.2) target=std::min(target,std::max(5.,a*(jet?26.:11.)/need));
    }

    // ---- Along and across. What it does across its nose is kept in the knock, like the skid of a boat.
    double nx=std::cos(p.yaw),ny=std::sin(p.yaw);
    p.speed+=crash.kickX*nx+crash.kickY*ny;
    double side=crash.kickY*nx-crash.kickX*ny;
    const double turn=steer*1.5*craft.agility;
    aloft.turn+=(turn-aloft.turn)*(1.-std::exp(-dt*(jet?8.:5.5)));
    const double bend=aloft.turn*dt,ahead=p.speed*std::cos(bend)+side*std::sin(bend);
    side=side*std::cos(bend)-p.speed*std::sin(bend);
    p.speed=ahead; p.yaw=Wrap(p.yaw+bend);
    nx=std::cos(p.yaw); ny=std::sin(p.yaw);
    const double was=side;
    double across=0.;
    const Breeze wind=Wind(p.z);
    if(sets) { target=down.vx*nx+down.vy*ny; across=down.vy*nx-down.vx*ny; aloft.held=false; }
    else if(gas<.04 && brake<.04 && bounceCooldown<=0.) {
        // Nobody at the stick: it stays over one spot, and only a gust moves it a little.
        if(!aloft.held && std::hypot(p.speed,side)<2.2) { aloft.held=true; aloft.x=p.x+.6*(p.speed*nx-side*ny); aloft.y=p.y+.6*(p.speed*ny+side*nx); }
        if(aloft.held) {
            const double sway=.12+.75*weather.wind*weather.wind;
            const double ox=aloft.x+sway*wing::Gusts(time*.8,.4)-p.x,oy=aloft.y+sway*wing::Gusts(time*.7,5.)-p.y,far=std::hypot(ox,oy);
            if(far>12.) aloft.held=false;
            const double hurry=far>.01?std::min(.7,2.5/far):.7;
            target=(ox*nx+oy*ny)*hurry; across=(oy*nx-ox*ny)*hurry;
        }
    } else aloft.held=false;
    // How strongly it pulls for every bit of lean, and what the air holds back at speed: at the top they are equal.
    const double strong=1.45*craft.power/f.lean,level=.2*strong/top;
    const double limit=target<p.speed?f.lean*1.12:f.lean*(1.+.3*boost+rush);
    const double want=std::clamp(level*target/strong+(target-p.speed)*(jet?2.2:aloft.held?1.35:1.7)/strong,-limit,limit);
    const double rate=f.swing*(std::abs(p.speed)<3. && aloft.held?.8:1.);
    aloft.nod+=((want-aloft.nose)*rate*rate-2.*f.still*rate*aloft.nod)*dt;
    aloft.nose+=aloft.nod*dt;
    // A rotor that is lifting hard has less left to pull it along: first up, then away.
    const double busy=.32*std::clamp(p.vz/13.,0.,1.)*std::max(0.,1.-std::abs(p.speed)/30.);
    p.speed+=(strong*(1.-busy)*aloft.nose-level*p.speed)*dt;
    side=across+(side-across)*std::exp(-f.fin*dt);
    if(std::abs(p.speed)>2. && std::abs(was)>std::abs(side)) p.speed+=.8*(std::copysign(std::sqrt(p.speed*p.speed+was*was-side*side),p.speed)-p.speed);
    crash.kickX=-ny*side; crash.kickY=nx*side;

    // ---- Up and down.
    double under=Floor(p.x,p.y,p.z);
    if(under>p.z+.5) under=Terrain(p.x,p.y);
    const double high=std::max(0.,p.z-std::max(0.,under)-.13);
    double climb;
    if (sets) { climb=down.climb; hold=p.z+p.vz*.28; }
    else if (autoLand) climb=jet?-std::clamp((p.z-Floor(p.x,p.y,p.z))*.8,3.,16.):-9.;
    // Letting go levels off where the machine can stop, instead of sinking back.
    else if (std::abs(c.up)>.08) { climb=c.up*(c.up>0.?jet?24.:15.:jet?18.:12.); hold=p.z+p.vz*.28; }
    else {
        // Rise over whatever lies ahead, so flying into a hillside is never a dead end.
        double wanted=hold;
        for(int step=0;step<=3;step++) {
            const double a=(.4+.5*std::abs(p.speed))*step*(p.speed<-1.?-1.:1.);
            wanted=std::max(wanted,Surface(p.x+nx*a,p.y+ny*a)+7.);
        }
        if(wanted>hold) hold=std::min(wanted,hold+dt*30.);
        climb=std::clamp((wanted-p.z)*1.7,-7.,jet?30.:13.);
    }
    // Just above the ground it rides on the air it blows down itself.
    if(!jet && climb<0. && !sets) climb=std::max(climb,-(1.1+1.7*high));
    const double asked=std::clamp((climb-p.vz)*5.,-28.,28.);
    aloft.lift+=(asked-aloft.lift)*(1.-std::exp(-dt*14.));
    p.vz+=aloft.lift*dt;
    if (p.z>=(jet?875.:640.)) p.vz=std::min(0.,p.vz);
    p.z+=p.vz*dt;

    // ---- How it lies in the aloft.
    const double pace=std::min(1.,std::abs(p.speed)/(jet?40.:22.));
    const double lean=steer*(jet?.14+.5*pace:.07+.27*pace);
    const double q=jet?5.:f.swing;
    aloft.roll+=((lean-p.bank)*q*q-(jet?1.8:1.15)*q*aloft.roll)*dt;
    if (jet) {
        // Nose up when it climbs and leaning deep into the bends.
        // Just above the ground it comes level, so that it lands on its wheels and not on its nose.
        const double flare=p.vz<0.?std::clamp((p.z-std::max(0.,Floor(p.x,p.y,p.z))-.6)/std::max(2.,-p.vz*.8),0.,1.):1.;
        p.pitch=Approach(p.pitch,(.75*std::atan2(p.vz,std::max(34.,std::abs(p.speed)))-.45*(aloft.nose-.1*std::clamp(p.speed/top,-1.,1.)))*flare,dt*(flare<1.?2.4:1.9));
        p.bank+=aloft.roll*dt;
        return;
    }
    if(bounceCooldown>0.) { aloft.nod*=1.-std::min(1.,dt*8.); aloft.roll*=1.-std::min(1.,dt*8.); }      // pushed against a wall it does not shake its head
    // Into the wind a little, or it would blow away.
    const double brace=aloft.held?.011:0.;
    p.pitch+=(-aloft.nose-brace*(wind.x*-nx+wind.y*-ny)-p.pitch)*(1.-std::exp(-dt*16.));
    p.bank+=aloft.roll*dt;
}

// The balloon. Hot air is slow: the burner works, and a moment later it rises. It goes where the wind goes, and with the
// stick he pushes it along. The basket swings under it.
void Game::Drift(const Control& c,double dt)
{
    Pose& p=fleet[active];
    const Handling craft=Ride().drive;
    const double gas=std::clamp(c.go,0.,1.), brake=std::clamp(c.brake,0.,1.);
    const double steer=std::clamp(c.steer,-1.,1.);
    if (!airborne) {
        p.speed=Approach(p.speed,0.,dt*10.);
        p.pitch=Approach(p.pitch,0.,dt*1.); p.bank=Approach(p.bank,0.,dt*1.);
        aloft=Airs{};
        if (pause<=0. && (c.up>.2 || (gas>.25 && c.up>-.2))) {
            airborne=true; autoLand=false;
            sound=Cue::Lift;
            hold=p.z+(c.up>.2?3.:16.);
            p.vz=.6;
        }
        return;
    }
    if (c.up>.2 || gas>.25) autoLand=false;
    const double before=p.speed,rush=padBoost>0.?.35:0.;
    const double target=autoLand?0.:(gas-.55*brake)*craft.top*(1.+.5*boost+rush+kindness);
    p.speed+=(target-p.speed)*(1.-std::exp(-dt*.95));
    const double turned=aloft.turn;
    aloft.turn+=(steer*1.5*craft.agility-aloft.turn)*(1.-std::exp(-dt*3.));
    p.yaw=Wrap(p.yaw+aloft.turn*dt);
    const double nx=std::cos(p.yaw),ny=std::sin(p.yaw);
    const double high=std::max(0.,p.z-std::max(0.,Floor(p.x,p.y,p.z))-.13);
    // The wind has it, but not down between the houses, and not out of the world.
    const Breeze wind=Wind(p.z);
    const double loose=(autoLand?.1:.5)*inner::Ease((high-4.)/22.)*std::clamp((4700.-Outward(p.x,p.y))/300.,0.,1.)*(bounceCooldown>0.?0.:1.);
    const double wx=aloft.x,wy=aloft.y;
    aloft.x+=(wind.x*loose-aloft.x)*(1.-std::exp(-dt*.5)); aloft.y+=(wind.y*loose-aloft.y)*(1.-std::exp(-dt*.5));
    p.x+=aloft.x*dt; p.y+=aloft.y*dt;
    double climb;
    if (autoLand) climb=-7.;
    else if (std::abs(c.up)>.08) { climb=c.up*(c.up>0.?11.:8.); hold=p.z+p.vz*.9; }
    else {
        double wanted=hold;
        const double vx=p.speed*nx+aloft.x,vy=p.speed*ny+aloft.y,v=std::hypot(vx,vy);
        for(int step=0;step<=4;step++) {
            const double a=(.6+1.1*v)*step/std::max(.1,v);
            wanted=std::max(wanted,Surface(p.x+vx*a,p.y+vy*a)+9.);
        }
        if(wanted>hold) hold=std::min(wanted,hold+dt*30.);
        climb=std::clamp((wanted-p.z)*.8,-5.,12.)+.22*std::sin(time*.7);
    }
    if(climb<0.) climb=std::max(climb,-(.9+.8*high));
    const double lag=climb>p.vz && high<14.?2.6:1.35;
    p.vz+=(climb-p.vz)*(1.-std::exp(-dt*lag));
    if (p.z>=640.) p.vz=std::min(0.,p.vz);
    p.z+=p.vz*dt;
    // A basket on ropes: it lags behind whatever the balloon does, and swings on for a while.
    const double push=(p.speed-before)/dt+((aloft.x-wx)*nx+(aloft.y-wy)*ny)/dt,aside=p.speed*aloft.turn+((aloft.y-wy)*nx-(aloft.x-wx)*ny)/dt;
    (void)turned;
    aloft.nod+=(-push*.085-p.pitch*2.6-.5*aloft.nod)*dt; aloft.roll+=(aside*.045-p.bank*2.6-.55*aloft.roll+.05*wind.x*.02)*dt;
    p.pitch=std::clamp(p.pitch+aloft.nod*dt,-.22,.22); p.bank=std::clamp(p.bank+aloft.roll*dt,-.22,.22);
}

// Under the canopy, or falling freely: he hangs below it, so every turn and every gust makes him swing.
// `turned` is how fast he comes round, `faster` what he gained along his way, both per second.
void Game::Dangle(double turned,double faster,double dt)
{
    Pose& p=fleet[Foot];
    double under=Floor(p.x,p.y,p.z);
    if(under>p.z+.5) under=Terrain(p.x,p.y);
    const double high=std::max(0.,p.z-std::max(0.,under));
    const Breeze wind=Wind(std::min(60.,high));
    const double loose=(chute?.38:.15)*inner::Ease((high-3.)/30.)*std::clamp((4500.-std::hypot(p.x,p.y))/300.,0.,1.);
    p.x+=wind.x*loose*dt; p.y+=wind.y*loose*dt;
    if(chute && !aloft.held) { aloft.held=true; aloft.nod+=1.5; }        // it opens with a jerk
    const double stiff=chute?3.4:9.,calm=chute?.75:4.,low=inner::Ease((high-.5)/5.);
    const double gust=(chute?.7:.3)*weather.wind*wing::Gusts(time*1.1,3.3);
    const double wantBank=std::clamp(turned*(chute?.16:.11),-.42,.42)*low,wantPitch=std::clamp(-faster*.018,-.2,.2)*low;
    aloft.roll+=((wantBank-p.bank)*stiff-calm*aloft.roll+gust)*dt;
    aloft.nod+=((wantPitch-p.pitch)*stiff-calm*aloft.nod)*dt;
    p.bank=std::clamp(p.bank+aloft.roll*dt,-.6,.6)*(high<5.?1.-dt*4.:1.);
    p.pitch=std::clamp(p.pitch+aloft.nod*dt,-.5,.5)*(high<5.?1.-dt*4.:1.);
}
}
