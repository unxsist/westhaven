#include "IslandRace.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>

namespace island
{
using std::abs;
using std::clamp;
using std::max;
using std::min;
namespace
{
constexpr double Tau=6.283185307179586;
double Ease(double p) { p=clamp(p,0.,1.); return p*p*(3.-2.*p); }
double Cycle(double a,double n) { a=std::fmod(a,n); return a<0.?a+n:a; }

Loop Trace(const std::vector<Waypoint>& raw,double step,double half,Kind kind,const char* name)
{
    Loop out;
    out.half=half; out.kind=kind; out.name=name;
    const int n=int(raw.size());
    std::vector<double> marks{0.};
    for(int i=0;i<n;i++) marks.push_back(marks.back()+std::hypot(raw[(i+1)%n].x-raw[i].x,raw[(i+1)%n].y-raw[i].y));
    out.length=marks.back();
    const int count=max(8,int(out.length/step));
    out.step=out.length/count;
    int k=0;
    for(int i=0;i<count;i++) {
        const double s=i*out.step;
        while(k<n-1 && marks[k+1]<=s) k++;
        const Waypoint &a=raw[k],&b=raw[(k+1)%n];
        const double t=(s-marks[k])/max(1e-6,marks[k+1]-marks[k]);
        out.points.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,0.,0.,0.,half});
    }
    const auto at=[&](int i) -> Loop::Point& { return out.points[(i%count+count)%count]; };
    for(int i=0;i<count;i++) {
        at(i).yaw=std::atan2(at(i+1).y-at(i-1).y,at(i+1).x-at(i-1).x);
        at(i).pitch=std::atan2(at(i+1).z-at(i-1).z,2.*out.step);
    }
    std::vector<double> bend(count);
    for(int i=0;i<count;i++) bend[i]=Wrap(at(i+2).yaw-at(i-2).yaw)/(4.*out.step);
    for(int i=0;i<count;i++) {
        double sum=0.;
        for(int j=-3;j<=3;j++) sum+=bend[((i+j)%count+count)%count];
        out.points[i].bend=sum/7.;
    }
    return out;
}
std::vector<Waypoint> Round(const std::vector<Waypoint>& p,double piece)
{
    std::vector<Waypoint> out;
    const int n=int(p.size());
    for(int k=0;k<n;k++) {
        const Waypoint &a=p[(k+n-1)%n],&b=p[k],&c=p[(k+1)%n],&d=p[(k+2)%n];
        const int pieces=max(2,int(std::hypot(c.x-b.x,c.y-b.y)/piece));
        for(int i=0;i<pieces;i++) {
            const double t=double(i)/pieces;
            const auto mix=[&](double e,double u,double v,double w) {
                return .5*(2.*u+(v-e)*t+(2.*e-5.*u+4.*v-w)*t*t+(3.*u-e-3.*v+w)*t*t*t);
            };
            out.push_back({mix(a.x,b.x,c.x,d.x),mix(a.y,b.y,c.y,d.y),b.z+(c.z-b.z)*Ease(t)});
        }
    }
    return out;
}
std::vector<Waypoint> Oval()
{
    // The kart track on its own island: two straights and two half circles.
    std::vector<Waypoint> out;
    constexpr double Half=150., Bend=110.;
    for(int i=0;i<30;i++) out.push_back({CircuitX-Half+10.*i,CircuitY+Bend,Ground});
    for(int i=0;i<36;i++) { const double a=Tau*.25-Tau*.5*i/36.; out.push_back({CircuitX+Half+Bend*std::cos(a),CircuitY+Bend*std::sin(a),Ground}); }
    for(int i=0;i<30;i++) out.push_back({CircuitX+Half-10.*i,CircuitY-Bend,Ground});
    for(int i=0;i<36;i++) { const double a=-Tau*.25-Tau*.5*i/36.; out.push_back({CircuitX-Half+Bend*std::cos(a),CircuitY+Bend*std::sin(a),Ground}); }
    return out;
}
// The streets of a city. Where they are narrow there is less room beside the line.
Loop Streets(int town,const char* name)
{
    const wijk::Course way=wijk::RaceCourse(town);
    std::vector<Waypoint> raw;
    for(const Waypoint& q:way.line) raw.push_back({q.x,q.y,Ground+q.z});
    Loop out=Trace(raw,4.,8.,Kind::Car,name);
    size_t near=0;
    for(Loop::Point& p:out.points) {
        const auto far=[&](size_t i) { return std::hypot(raw[i].x-p.x,raw[i].y-p.y); };
        for(size_t i=near;i<raw.size() && i<near+60;i++) if(far(i)<far(near)) near=i;      // a corner may bring it nearer again after a step away
        p.room=min(out.half,way.room[near]);
    }
    return out;
}
struct Entrant { const char* name; double pace; };
constexpr Entrant Names[]={{"Rikkie",1.035},{"Noor",1.02},{"Daan",1.},{"Saar",.985},{"Bo",.97},{"Finn",.955},{"Mila",.94}};
}

Loop::Point Loop::At(double s) const
{
    const int n=int(points.size());
    const double f=Cycle(s,length)/step;
    const int i=int(f)%n;
    const double t=f-std::floor(f);
    const Point &a=points[i],&b=points[(i+1)%n];
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.yaw+Wrap(b.yaw-a.yaw)*t,a.bend+(b.bend-a.bend)*t,a.pitch+(b.pitch-a.pitch)*t,a.room+(b.room-a.room)*t};
}

double Loop::Find(double x,double y,double hint,double& aside) const
{
    const int n=int(points.size());
    const int reach=hint<0.?n/2:min(n/2,int(90./step));
    const int from=hint<0.?0:int(Cycle(hint,length)/step);
    double best=1.e18; int at=from;
    for(int k=-reach;k<=reach;k++) {
        const int i=((from+k)%n+n)%n;
        const double d=(points[i].x-x)*(points[i].x-x)+(points[i].y-y)*(points[i].y-y);
        if(d<best) { best=d; at=i; }
    }
    const Point& p=points[at];
    const double dx=x-p.x,dy=y-p.y;
    aside=dy*std::cos(p.yaw)-dx*std::sin(p.yaw);
    return Cycle(at*step+dx*std::cos(p.yaw)+dy*std::sin(p.yaw),length);
}

const Loop& ArenaLoop(Arena which)
{
    static const Loop loops[int(Arena::Count)]={
        Trace(TrackLine(),4.,TrackWidth*.5-1.3,Kind::Car,"Circuit Westhaven"),
        Trace(Oval(),4.,7.2,Kind::Car,"Kartbaan"),
        // Out of the bay, round the green rock that stands in it, close past the big wheel of the fair island, and home along the west side.
        Trace(Round({{PierX+10.,640.,Afloat},{-340.,900.,Afloat},{-320.,1130.,Afloat},{-190.,1330.,Afloat},{10.,1430.,Afloat},{80.,1620.,Afloat},
                     {40.,1830.,Afloat},{-60.,2000.,Afloat},{-230.,2050.,Afloat},{-380.,1990.,Afloat},{-415.,1870.,Afloat},{-335.,1770.,Afloat},{-215.,1700.,Afloat},
                     {-190.,1570.,Afloat},{-280.,1455.,Afloat},{-450.,1400.,Afloat},{-580.,1290.,Afloat},{-620.,1090.,Afloat},{-640.,930.,Afloat},{-590.,740.,Afloat},{-500.,600.,Afloat}},8.),6.,20.,Kind::Boat,"Botenrace"),
        Trace(Round({{80.,40.,78.},{420.,40.,84.},{760.,150.,92.},{880.,480.,104.},{760.,820.,120.},{420.,1000.,156.},{60.,960.,130.},
                     {-230.,760.,74.},{-420.,480.,58.},{-640.,330.,70.},{-760.,110.,86.},{-560.,-20.,80.},{-240.,10.,74.}},10.),8.,16.,Kind::Plane,"Luchtrace"),
        Streets(wijk::OldTown,"Door de oude stad"),
        Streets(wijk::NewTown,"Rond de haven")
    };
    return loops[int(which)];
}

double Contest::Luck()
{
    seed=seed*1664525u+1013904223u;
    return double(seed>>8)/16777216.;
}

int Contest::RideFor(Arena where)
{
    switch(where) {
    case Arena::Oval: return PickModel({"Kart","Buggy"});
    case Arena::Bay: return PickModel({"Boat"});
    case Arena::Sky: return PickModel({"Plane"});
    case Arena::Old: case Arena::New: return PickModel({"Aventador","SportGT"});
    default: return PickModel({"RedBullF1","SportGT"});
    }
}

bool Contest::Begin(Game& g,Arena where,int rounds,double skill,int model)
{
    if(g.space.Busy() || g.Hauled()) return false;
    arena=where;
    const Loop& line=Line();
    // His own ride is fine when it can keep up here: no buses on the racetrack, no yachts in the bay.
    int mine=model;
    if(mine<0) {
        mine=g.active==Foot?RideFor(where):g.model[g.active];
        const Model& ride=ModelAt(mine);
        if(ride.kind!=line.kind || ride.drive.top<(line.kind==Kind::Boat?25.:33.) || ride.length>(line.kind==Kind::Plane?10.:8.)) mine=RideFor(where);
        if(where==Arena::Oval) mine=RideFor(where);
    }
    g.Summon(mine);
    if(g.active!=Garage) return false;
    const Model& own=ModelAt(mine);
    laps=max(1,rounds); lap=0; result=0; clock=lapTime=lastLap=bestLap=finishTime=0.; since=0.; lamps=0;
    green=wrong=lost=flying=false; throttle=-1.; off=idle=0.;
    ease=clamp(skill,0.,1.); fete=-1.; split=Split(); passed.fill(0.);
    starters=Rivals+1;
    // Who he meets depends on what he drives.
    std::vector<int> field;
    const auto add=[&](std::initializer_list<const char*> ids) { for(const char* id:ids) if(const int m=FindModel(id); m>0) field.push_back(m); };
    const bool formula=FindModel("RedBullF1")==mine, small=own.drive.top<60.;
    if(line.kind==Kind::Boat) add({"Boat","Tecnomar","Waverunner"});
    else if(line.kind==Kind::Plane) add({"Plane"});
    else if(where==Arena::Oval) add({"Kart"});
    else if(formula) add({"RedBullF1"});
    else if(own.trick==Trick::Hop) { field.assign(1,mine); }
    else if(small) add({"Mini","Rally","Kever","Politie","Rio"});
    else add({"Porsche911","Aventador","Chiron","LaFerrari","McLarenP1"});
    if(field.empty()) field.push_back(mine);
    shared=false;
    racers.clear();
    static constexpr int paints[]={0x22b14c,0xd21f2a,0x1d76ad,0xf2b200,0x8a3fd0,0xf2f2f2,0xff6a13};
    const double rowGap=line.kind==Kind::Boat?17.:line.kind==Kind::Plane?34.:max(9.,own.length+4.);
    const double side=line.kind==Kind::Boat?9.:line.kind==Kind::Plane?11.:3.4;
    // He starts fifth: somebody to catch, and somebody behind him.
    constexpr int His=4;
    for(int i=0,slot=0;i<Rivals;i++,slot++) {
        if(slot==His) slot++;
        Racer r;
        r.name=Names[i].name; r.pace=Names[i].pace; r.paint=paints[i];
        r.model=field[i%field.size()];
        r.top=own.drive.top*.985; r.power=own.drive.power*.9; r.grip=own.drive.grip;
        r.along=-6.-rowGap*slot;
        r.lane=r.want=slot%2?side:-side;
        r.mood=Luck()*Tau;
        racers.push_back(r);
    }
    along=-6.-rowGap*His;
    const double lane=His%2?side:-side;
    const Loop::Point at=line.At(along);
    Pose& p=g.fleet[g.active];
    p={at.x-lane*std::sin(at.yaw),at.y+lane*std::cos(at.yaw),at.z,at.yaw};
    aside=lane;
    if(line.kind==Kind::Plane) { p.speed=own.drive.top*.7; flying=true; }
    place=starters;
    for(Racer& r:racers) { Drive(r,int(&r-racers.data()),g,0.); if(r.along<along) place--; }
    stage=Grid;
    events=OnGrid;
    return true;
}

bool Contest::Meet(Game& g,Arena where,int rounds,const std::vector<Rival>& spots,double left)
{
    // Everything as in a race against the computer, and then the field is another one.
    if(!Begin(g,where,rounds,.5)) return false;
    const Loop& line=Line();
    const Model& own=g.Ride();
    const double rowGap=line.kind==Kind::Boat?17.:11., side=line.kind==Kind::Boat?9.:line.kind==Kind::Plane?9.:3.4;
    racers.clear();
    for(size_t i=0;i<spots.size();i++) {
        // Aeroplanes fly up to the line in one row, wing beside wing; everybody else stands two by two.
        const bool fly=line.kind==Kind::Plane;
        const double back=fly?-30.:-6.-rowGap*double(i), lane=(i%2?side:-side)*(fly?1.+2.*double(i/2):1.);
        if(spots[i].guest<0) {
            along=back; aside=lane;
            const Loop::Point at=line.At(along);
            Pose& p=g.fleet[g.active];
            p={at.x-lane*std::sin(at.yaw),at.y+lane*std::cos(at.yaw),at.z,at.yaw};
            if(line.kind==Kind::Plane) p.speed=own.drive.top*.7;
            continue;
        }
        if(racers.size()>=size_t(Rivals)) continue;
        Racer r; r.name=""; r.guest=spots[i].guest; r.model=spots[i].model; r.paint=spots[i].paint; r.along=back; r.lane=r.want=lane;
        const Loop::Point at=line.At(back); r.p={at.x-lane*std::sin(at.yaw),at.y+lane*std::cos(at.yaw),at.z,at.yaw};
        racers.push_back(r);
    }
    starters=int(racers.size())+1; place=1; for(const Racer& r:racers) if(r.along>along) place++;
    wait=left; shared=true;
    return true;
}
void Contest::Follow(int guest,const Pose& p,int model)
{
    for(Racer& r:racers) if(r.guest==guest) {
        r.p=p; r.model=model;
        const Loop& line=Line();
        double beside=0.;
        const double step=std::remainder(line.Find(p.x,p.y,r.along,beside)-r.along,line.length);
        const double wide=line.half+(line.kind==Kind::Car?24.:line.kind==Kind::Boat?60.:90.);
        if(!Holding() && abs(beside)<wide && abs(step)<max(60.,abs(p.speed)+30.)) { r.along+=step; r.lane=beside; }
    }
}
double Contest::Wind(bool grown) const
{
    if(!shared || stage!=Running || racers.empty()) return 0.;
    double first=-1.e9; for(const Racer& r:racers) if(r.finish<0.) first=max(first,r.along);
    if(first<-1.e8) return 0.;                                   // they are all in: he drives on as he likes
    const double behind=first-along,ahead=along-first;
    if(behind>12.) return min(.12,(behind-12.)/500.);
    if(grown && ahead>12.) return -min(.10,(ahead-12.)/600.);
    return 0.;
}
void Contest::Arrives(int guest,double time) { for(Racer& r:racers) if(r.guest==guest && r.finish<0.) r.finish=max(0.,time); }
void Contest::Drop(int guest) { std::erase_if(racers,[guest](const Racer& r) { return r.guest==guest; }); starters=int(racers.size())+1; }

void Contest::Quit(Game&)
{
    shared=false; fete=-1.;
    stage=Idle; racers.clear(); lamps=0; green=false; since=0.;
}

void Contest::Before(Game& g,Control& c,double dt)
{
    if(!Active()) return;
    // In another ride, or far away on the map: the race is over.
    if(g.active!=Garage) { Quit(g); return; }
    Pose& p=g.fleet[g.active];
    const Loop& line=Line();
    if(Holding()) {
        if(stage==Lights && c.go>.5) { if(throttle<0.) throttle=since; } else throttle=-1.;
        c.go=0.; c.brake=0.; c.steer=0.; c.up=0.; c.boost=c.jump=c.horn=c.use=c.reset=false;
        if(line.kind==Kind::Plane) {
            // Aeroplanes cannot wait, so the field flies up to the line together.
            const double pace=max(26.,g.Ride().drive.top*.62);
            const double left=Shared()?wait:GridTime+LightTime-(stage==Lights?GridTime:0.)-since;
            along=-pace*max(0.,left)-30.;
            const double lane=aside;
            const Loop::Point at=line.At(along);
            p={at.x-lane*std::sin(at.yaw),at.y+lane*std::cos(at.yaw),at.z,at.yaw,at.pitch,0.,pace,0.};
            g.airborne=true;
        } else p.speed=0.;
        return;
    }
    if(Podium()>=0.) {
        // He stands on the stage. His ride waits for him where it came to rest; an aeroplane goes round by itself.
        const double brake=line.kind!=Kind::Plane && p.speed>1.?.8:0.;
        c=Control(); c.brake=brake;
        if(line.kind==Kind::Plane) {
            along+=p.speed*dt; const Loop::Point at=line.At(along);
            p={at.x-aside*std::sin(at.yaw),at.y+aside*std::cos(at.yaw),at.z,at.yaw,at.pitch,0.,p.speed,0.}; g.airborne=true;
        }
        return;
    }
    if(c.reset && stage==Running) {
        // Back on the track, where he left it.
        c.reset=false;
        g.Recover();
        const Loop::Point at=line.At(along);
        Pose& q=g.fleet[g.active];
        q={at.x,at.y,line.kind==Kind::Car?Surface(at.x,at.y):at.z,at.yaw,0.,0.,line.kind==Kind::Plane?g.Ride().drive.top*.7:8.,0.};
        g.airborne=line.kind==Kind::Plane;
        aside=off=0.; lost=false;
    }
    if(line.kind==Kind::Plane && stage==Running && abs(c.up)<.08) {
        // Between the gates he keeps the height of the course by himself.
        const double want=line.At(along+45.).z;
        c.up=clamp((want-p.z)*.045,-.55,.6);
        if(abs(c.up)<.085) c.up=c.up<0.?-.085:.085;
    }
    (void)dt;
}

void Contest::Drive(Racer& r,int index,const Game& g,double dt)
{
    const Loop& line=Line();
    const bool car=line.kind==Kind::Car, boat=line.kind==Kind::Boat;
    const Loop::Point here=line.At(r.along);
    const double v=r.p.speed;
    // Rubber band: hurry from behind, take it easy in front. Easier races start easing off sooner.
    // Each of them has a place of its own around him, so there is always one to chase and one to
    // stay ahead of, and towards the end the leaders tire a little.
    static constexpr double Places[Rivals]={62.,30.,8.,-14.,-38.,-64.,-92.};
    const double tired=Ease((along/(line.length*laps)-.6)/.35)*(1.-ease)*55.;
    const double lead=r.along-along-Places[index%Rivals]*(.55+.8*ease)+tired;
    const double hope=lead>0.?-Ease((lead+8.)/(80.+190.*ease))*(.52-.2*ease):Ease(-lead/260.)*.16;
    const double ability=r.pace*(.84+.14*ease)+hope+(stage==Finished?-.12:0.);
    double target=r.top*ability;
    // Look ahead along the bends and brake in time.
    const double hold=car?6.+r.grip*1.05:boat?9.:26.;
    for(double d=4.;d<v*2.6+30.;d+=line.step*2.) {
        const double bend=abs(line.At(r.along+d).bend);
        if(bend<.0008) continue;
        const double through=std::sqrt(hold/bend)*min(1.04,.12+.9*ability);
        target=min(target,std::sqrt(through*through+2.*(car?16.:8.)*max(0.,d-6.)));
    }
    if(Holding()) target=0.;
    // The fast line: towards the inside of the next bend, and out of each other's way.
    const double next=line.At(r.along+22.+v*.55).bend;
    const double room=here.room;
    double ideal=clamp(next*(car?330.:520.),-.72,.72)*room+(index%3-1)*room*.24+std::sin(r.mood+r.along*.006)*room*.12;
    const auto dodge=[&](double ahead,double lane,double pace,double wide) {
        if(ahead<1. || ahead>13.+v*.42 || abs(lane-r.lane)>wide+.5) return;
        const double side=lane>0.?-1.:1.;
        const double past=lane+side*(wide+.7);
        ideal=clamp(past,-room,room);
        if(abs(past)>room) ideal=clamp(lane-side*(wide+.7),-room,room);
        if(ahead<9.+v*.16 && abs(lane-r.lane)<wide-.2) target=min(target,max(0.,pace+(ahead-7.5)*.8));
    };
    const double wide=car?2.5:boat?4.6:9.;
    for(const Racer& o:racers) if(&o!=&r) dodge(o.along-r.along,o.lane,o.p.speed,wide);
    if(stage==Running || stage==Finished) dodge(along-r.along,aside,g.Player().speed,wide);
    r.want=ideal;
    const double gain=target>v?r.power*(1.-.45*min(1.,v/r.top)):car?24.:10.;
    r.brake+=((target<v-1.5?1.:0.)-r.brake)*(1.-std::exp(-dt*12.));
    r.p.speed=Approach(v,target,gain*dt);
    const double before=r.lane;
    const double slideRate=min(car?4.6:boat?3.4:6.,.4+v*.11);
    r.lane+=clamp((r.want-r.lane)*1.5,-slideRate,slideRate)*dt+r.bumpY*dt;
    r.lane=clamp(r.lane,-room-2.5,room+2.5);
    r.along+=(r.p.speed+r.bumpX)*dt;
    r.bumpX*=std::exp(-dt*3.2); r.bumpY*=std::exp(-dt*3.2);
    const Loop::Point at=line.At(r.along);
    const double drift=dt>0.?(r.lane-before)/dt:0.;
    const double turn=std::atan2(drift,max(8.,r.p.speed));
    const double wasYaw=r.p.yaw;
    r.p.x=at.x-r.lane*std::sin(at.yaw); r.p.y=at.y+r.lane*std::cos(at.yaw);
    r.p.yaw=dt>0.?Wrap(wasYaw+Wrap(at.yaw+turn-wasYaw)*(1.-std::exp(-dt*9.))):at.yaw;
    const double spin=dt>0.?Wrap(r.p.yaw-wasYaw)/dt:0.;
    r.steer+=(clamp(spin*(car?4.5/max(6.,r.p.speed):.3),-.5,.5)-r.steer)*(1.-std::exp(-dt*9.));
    r.wheels+=r.p.speed*dt;
    if(car) {
        r.p.z=Surface(r.p.x,r.p.y); r.p.pitch=at.pitch;
        r.p.bank+=(clamp(-spin*r.p.speed*.0021,-.07,.07)-r.p.bank)*(1.-std::exp(-dt*8.));
    } else if(boat) {
        // Over the same waves as he, on top of them at speed.
        const Model& m=ModelAt(r.model);
        r.heel+=(clamp(spin*.5,-.3,.3)-r.heel)*(1.-std::exp(-dt*4.));
        r.p.z=Afloat+.12*Ease(v/16.); r.p.pitch=.05*Ease(v/16.); r.p.bank=r.heel;
        r.p=g.Riding(r.p,m.length,m.width);
    } else {
        r.p.z=at.z+(index%3-1)*3.5+1.6*std::sin(r.mood+r.along*.011);
        r.p.pitch=at.pitch;
        r.p.bank+=(clamp(spin*1.5,-1.,1.)-r.p.bank)*(1.-std::exp(-dt*3.));
    }
}

// Opponents never drive through each other: side by side they lean apart, nose to tail one lifts.
void Contest::Spread()
{
    const Kind kind=Line().kind;
    for(size_t a=0;a<racers.size();a++) for(size_t b=a+1;b<racers.size();b++) {
        Racer &first=racers[a].along>racers[b].along?racers[a]:racers[b], &second=&first==&racers[a]?racers[b]:racers[a];
        const Model &m=ModelAt(first.model),&n=ModelAt(second.model);
        const double longer=(m.length+n.length)*.5+.6, wider=kind==Kind::Plane?7.:(m.width+n.width)*.5+.35;
        const double ahead=first.along-second.along, beside=first.lane-second.lane;
        if(ahead>=longer || abs(beside)>=wider) continue;
        if(longer-ahead<(wider-abs(beside))*1.6) {
            second.along-=(longer-ahead)*.5; first.along+=(longer-ahead)*.08;
            second.p.speed=min(second.p.speed,first.p.speed);
        } else {
            const double push=(wider-abs(beside))*.25*(beside<0.?-1.:1.);
            first.lane+=push; second.lane-=push;
        }
    }
}

// Bumpers are for bumping: both cars get a shove, nothing breaks and nobody spins.
void Contest::Knock(Game& g)
{
    Pose& me=g.fleet[g.active];
    const Model& mine=g.Ride();
    Body2 a; a.halfL=mine.length*.5; a.halfW=mine.width*.5; a.mass=Crash::Mass(mine);
    const Loop& line=Line();
    if(line.kind==Kind::Plane) return;
    for(Racer& r:racers) {
        if(abs(r.p.x-me.x)>14. || abs(r.p.y-me.y)>14. || abs(r.p.z-me.z)>2.5) continue;
        const Model& theirs=ModelAt(r.model);
        a.x=me.x; a.y=me.y; a.z=me.z; a.yaw=me.yaw;
        a.vx=me.speed*std::cos(me.yaw-g.motion.slip)+g.crash.kickX; a.vy=me.speed*std::sin(me.yaw-g.motion.slip)+g.crash.kickY;
        Body2 b; b.x=r.p.x; b.y=r.p.y; b.z=r.p.z; b.yaw=r.p.yaw; b.halfL=theirs.length*.5; b.halfW=theirs.width*.5; b.mass=a.mass;
        b.vx=r.p.speed*std::cos(r.p.yaw); b.vy=r.p.speed*std::sin(r.p.yaw);
        Contact c;
        if(!Touching(a,b,c)) continue;
        // Apart first, half each. Then a soft exchange of speed.
        me.x-=c.nx*c.depth*.5; me.y-=c.ny*c.depth*.5;
        const double cx=std::cos(r.p.yaw),sy=std::sin(r.p.yaw);
        r.along+=(c.nx*cx+c.ny*sy)*c.depth*.5; r.lane+=(c.ny*cx-c.nx*sy)*c.depth*.5;
        const double avx=a.vx,avy=a.vy,bvx=b.vx,bvy=b.vy;
        const double hit=Collide(a,b,c,.25);
        if(hit<=0.) continue;
        g.crash.kickX=clamp(g.crash.kickX+(a.vx-avx)*.55,-9.,9.); g.crash.kickY=clamp(g.crash.kickY+(a.vy-avy)*.55,-9.,9.);
        me.speed=max(me.speed*.97,me.speed-hit*.18);
        const double dx=b.vx-bvx,dy=b.vy-bvy;
        r.bumpX=clamp(r.bumpX+dx*cx+dy*sy,-10.,12.); r.bumpY=clamp(r.bumpY+dy*cx-dx*sy,-7.,7.);
        if(hit>2.) events|=Bump;
    }
}

void Contest::Mark(const Game& g,double dt)
{
    const Pose& p=g.Player();
    const Loop& line=Line();
    double beside=0.;
    const double found=line.Find(p.x,p.y,along,beside);
    const double wide=line.half+(line.kind==Kind::Car?24.:line.kind==Kind::Boat?60.:90.);
    const double step=std::remainder(found-along,line.length);
    if(abs(beside)<wide && abs(step)<max(40.,abs(p.speed)*dt*3.+30.)) { along+=step; off=0.; }
    else off+=dt;
    aside=beside;
    lost=off>2.5;
    const double facing=std::cos(p.yaw-line.At(along).yaw);
    idle=facing<-.35 && p.speed>4.?idle+dt:0.;
    wrong=idle>1.;
}

std::vector<int> Contest::Order() const
{
    std::vector<int> out{-1};
    for(int i=0;i<int(racers.size());i++) out.push_back(i);
    const auto score=[&](int i) {
        const double time=i<0?(result?finishTime:-1.):racers[i].finish;
        return time>=0.?1.e7-time*1000.:i<0?along:racers[i].along;
    };
    std::stable_sort(out.begin(),out.end(),[&](int a,int b) { return score(a)>score(b); });
    return out;
}

void Contest::Step(Game& g,double dt)
{
    if(!Active()) return;
    const Loop& line=Line();
    since+=dt;
    // One clock for everybody during the race as well. A game that hangs for a moment takes at most a tenth of a second in one step, so its own count
    // falls behind; whoever was ten seconds behind came in after the stage was over for him, and never saw it.
    const auto runs=[&] { const double late=Shared()?-wait-clock-dt:0., goes=late>.05?dt+late:dt; clock+=goes; return goes; };
    if(Shared() && Holding()) {
        // One clock for everybody: the lamps count down to the moment that the server gave.
        if(stage==Grid) since=min(since,GridTime*.99);
        if(stage==Grid && wait<=LightTime) { stage=Lights; throttle=-1.; }
        if(stage==Lights) since=LightTime-wait;
    } else if(stage==Grid && since>=GridTime) { stage=Lights; since=0.; throttle=-1.; }
    if(stage==Lights) {
        const int lit=min(5,1+int(since/.62));
        if(lit>lamps) events|=Lamp;
        lamps=lit;
        if(since>=LightTime) {
            stage=Running; since=0.; lamps=0; green=true; clock=0.;
            events|=Go;
            // A quick foot on the green light is rewarded with a flying start.
            if(Shared()) clock=since=max(0.,-wait);
            if(line.kind!=Kind::Plane && throttle>LightTime-1.1) { g.padBoost=max(g.padBoost,1.5); events|=Rocket; }
        }
    }
    const double length=line.length*laps;
    if(Holding() && line.kind==Kind::Plane && !Shared()) {
        // The others fly up to the line with him.
        for(int i=0;i<int(racers.size());i++) {
            Racer& r=racers[i];
            const int slot=i>=4?i+1:i;
            r.along=along+34.*(4-slot);
            r.p.speed=g.Player().speed;
            const double keep=r.along;
            Drive(r,i,g,1.e-4);
            r.p.speed=g.Player().speed; r.along=keep;
            const Loop::Point at=line.At(keep);
            r.p.x=at.x-r.lane*std::sin(at.yaw); r.p.y=at.y+r.lane*std::cos(at.yaw); r.p.yaw=at.yaw;
        }
        return;
    }
    if(Holding()) return;
    const int count=max(1,int(std::ceil(dt*60.)));
    for(int k=0;k<count;k++) {
        for(int i=0;i<int(racers.size());i++) {
            Racer& r=racers[i];
            if(r.guest>=0) { r.lap=clamp(int(std::floor(r.along/line.length))+1,1,laps); continue; }
            Drive(r,i,g,dt/count);
            r.lap=clamp(int(std::floor(r.along/line.length))+1,1,laps);
            if(r.finish<0. && r.along>=length) r.finish=clock+dt*(k+1)/count;
        }
        if(Shared()) break;                                  // friends bump by themselves (IslandSamenSpel.cpp)
        Spread();
        Knock(g);
    }
    if(line.kind==Kind::Boat && !Shared()) for(int i=0;i<int(racers.size());i++) {
        const Pose &theirs=racers[size_t(i)].p,&mine=g.Player();
        if(theirs.speed>1. && abs(theirs.x-mine.x)<130. && abs(theirs.y-mine.y)<130.) g.Furrow(2000+i,theirs,ModelAt(racers[size_t(i)].model).length,ModelAt(racers[size_t(i)].model).width);
    }
    if(stage==Running) {
        lapTime+=runs();
        const double was=along;
        const int old=place;
        Mark(g,dt);
        place=1;
        for(const Racer& r:racers) if(r.finish>=0. || r.along>along) place++;
        split.ago+=dt;
        if(Shared()) for(size_t k=0;k<passed.size();k++) {
            const double there=length*double(k+1)*.25;
            if(passed[k]<=0. && along>=there) passed[k]=clock;
            for(Racer& r:racers) {
                const bool had=r.passed[k]>0.; if(!had && r.along>=there) r.passed[k]=clock;
                // Whoever comes by last makes it known, on both sides.
                if(passed[k]>0. && r.passed[k]>0. && (!had || passed[k]==clock)) split={r.guest,passed[k]-r.passed[k],0.};
            }
        }
        if(clock>4.) { if(place<old) events|=Passed; else if(place>old) events|=Overtaken; }
        const int now=clamp(int(std::floor(along/line.length))+1,1,laps);
        if(lap==0) lap=1;
        if(now>lap) {
            lap=now; lastLap=lapTime; lapTime=0.;
            if(bestLap<=0. || lastLap<bestLap) bestLap=lastLap;
            events|=lap==laps?LastLap:NewLap;
        }
        if(was<length && along>=length) {
            lastLap=lapTime;
            if(bestLap<=0. || lastLap<bestLap) bestLap=lastLap;
            result=place; finishTime=Shared()?std::round(clock*1000.)*.001:clock; finished++;
            stage=Finished; since=0.;
            events|=Done|(result==1?Won:0);
        }
        // He wandered off for a minute or two: the marshals pack up.
        if(off>45.) Quit(g);
    } else if(stage==Finished) {
        runs();
        Mark(g,dt);
        if(Shared()) {
            wait-=dt;
            double first=finishTime,last=finishTime; bool all=true;
            for(const Racer& r:racers) if(r.finish<0.) all=false; else { first=min(first,r.finish); last=max(last,r.finish); }
            result=1; for(const Racer& r:racers) if(r.finish>=0. && r.finish<finishTime) result++;      // by the times, so that both agree
            const double due=max(finishTime,all?last:first+Lingers)+1.4;
            if(fete<0. && !racers.empty() && -wait>=due) fete=due;
        }
        if(since>90. || (fete>=0.?Podium()>Shows:since>14. && (!Shared() || racers.empty()))) Quit(g);
    }
}
}
