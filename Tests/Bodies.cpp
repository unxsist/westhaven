// Everything loose, against the numbers of a physics book: a stack that stands still, a ball down a slope, how high a
// ball comes back, how deep things float, a thousand throws, big piles, what it costs and the same world at any frame rate.
#include "IslandSim.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace island;
using namespace island::body;

#define CHECK(yes,...) do { if(!(yes)) { std::printf("FAIL  " __VA_ARGS__); std::printf("\n"); std::exit(1); } } while(0)

namespace
{
double Clock() { return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
// A flat field without anything on it.
constexpr double FieldX=at::PX(-1000.),FieldY=at::PY(62.),Half=1.5707963267948966;
struct Dice { uint32_t s=77; double operator()(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double(s>>8)/double(1u<<24); } };
Form Shape(int k)
{
    switch(k%5) {
    case 0: return LatheForm({{.31,-.45},{.335,-.2},{.335,.2},{.31,.45}});
    case 1: return BallForm(.5);
    case 2: return LatheForm({{.3,-.3},{.3,-.24},{.04,.52}});
    case 3: return BoxForm({.675,.45,.42});
    default: return BoxForm({.5,.5,.5});
    }
}

void Stack()
{
    auto g=std::make_unique<Game>();
    World& w=g->bodies;
    int id[10]; Vec home[10];
    for(int k=0;k<10;k++) id[k]=w.Add(Tag::Toy,k,BoxForm({.5,.5,.5}),.022,{FieldX+(k%2)*.12,FieldY+(k%3)*.05,Ground+.5+k});
    for(int i:id) w.Wake(i);
    // Five seconds to lean on each other, and then a minute in which it is not allowed to fall asleep.
    double creep=0.,after=0.;
    for(int s=0;s<65*120;s++) {
        for(int i:id) w.bodies[size_t(i)].calm=0.;
        w.Step(*g);
        if(s==600) for(int k=0;k<10;k++) home[k]=w.bodies[size_t(id[k])].x;
        if(s>600) for(int k=0;k<10;k++) creep=std::max(creep,Size(w.bodies[size_t(id[k])].x-home[k]));
    }
    const double sunk=Ground+9.5-w.bodies[size_t(id[9])].x.z;
    for(int s=0;s<240;s++) w.Step(*g);
    for(int k=0;k<10;k++) after=std::max(after,Size(w.bodies[size_t(id[k])].x-home[k]));
    CHECK(creep<.004 && after<.004 && sunk<.06 && !w.Awake(),"stack: creeps %.2f mm, %.0f mm lower at the top, awake %d",creep*1000.,sunk*1000.,w.Awake());
    std::printf("PASS  bodies: 10 crates stand for 60 s, move %.2f mm, the top one is %.0f mm low, asleep after that\n",creep*1000.,sunk*1000.);
}

void Slope()
{
    // Ramps[1] climbs 16 m in 34. A ball here is between a solid one (.4) and a hollow one (.67).
    const Ramp& r=Ramps[1];
    const double tilt=std::atan(r.rise/r.run),T=1.5;
    struct { const char* name; Form form; double share,friction; } const runs[]={
        {"ball",BallForm(.5),.55,.8},{"barrel",LatheForm({{.5,-.4},{.5,.4}}),.7,.8},{"crate",BoxForm({.5,.5,.5}),-1.,.2}};
    for(const auto& run:runs) {
        auto g=std::make_unique<Game>();
        World& w=g->bodies;
        const bool box=run.share<0.;
        const double far=r.run-3.,nz=std::cos(tilt);
        const Quat q=run.form.type==Form::Lathe?Turned({1.,0.,0.},Half):box?Turned({0.,1.,0.},-tilt*r.dir):Quat{};
        const int i=w.Add(Tag::Toy,0,run.form,.02,{r.start+r.dir*far,r.y,r.base+r.rise*far/r.run+.5/nz},q);
        body::Body& b=w.bodies[size_t(i)];
        b.friction=run.friction; b.bounce=0.;
        // What its own inertia says, so that the form itself is tested too.
        const double share=box?0.:b.inertia.y/(b.mass*.25);
        const double turning=run.form.type==Form::Lathe?b.inertia.z/(b.mass*.25):share;
        w.Wake(i);
        // Air slows its turning by 6% a second. The first second it settles on the slope; what counts is how fast it gains speed after that.
        const Vec from=b.x;
        double before=0.;
        for(int s=0;s<int(T*120.);s++) { w.Step(*g); if(s==119) before=Size(w.bodies[size_t(i)].v); }
        const double went=Size(w.bodies[size_t(i)].x-from),grip=std::sqrt(run.friction*.75),gains=(Size(w.bodies[size_t(i)].v)-before)/(T-1.);
        const double book=box?Gravity*(std::sin(tilt)-grip*std::cos(tilt)):(Gravity*std::sin(tilt)-turning*.06*before*1.25)/(1.+turning);
        std::printf("      %s down %.0f degrees: gains %.3f m/s2, the book says %.3f; %.2f m in 1.5 s, the book %.2f\n",run.name,tilt*90./Half,gains,book,went,.5*T*T*book);
        CHECK(std::abs(gains/book-1.)<.02,"slope: %s %.3f against %.3f",run.name,gains,book);
        if(!box) CHECK(std::abs(turning-run.share)<.02,"inertia of a %s: %.3f",run.name,turning);
    }
    std::printf("PASS  bodies: ball, barrel and crate down a slope gain speed within 2%% of the book\n");
}

void Bounce()
{
    for(double e:{.3,.5,.74}) {
        auto g=std::make_unique<Game>();
        World& w=g->bodies;
        const int i=w.Add(Tag::Toy,0,BallForm(.5),.02,{FieldX,FieldY,Ground+4.5});
        w.bodies[size_t(i)].bounce=e;
        w.Wake(i);
        double top=0.; bool up=false;
        for(int s=0;s<400;s++) {
            w.Step(*g);
            const body::Body& b=w.bodies[size_t(i)];
            if(b.v.z>0.) up=true;
            if(up && b.v.z<0.) break;
            if(up) top=std::max(top,b.x.z-Ground-.5);
        }
        const double book=4.*e*e;
        CHECK(std::abs(top/book-1.)<.06,"bounce %.2f: %.3f m against %.3f",e,top,book);
        std::printf("      dropped 4 m with restitution %.2f: back to %.2f m, the book says %.2f\n",e,top,book);
    }
    std::printf("PASS  bodies: a ball comes back within 6%% of the book\n");
}

// Elastic balls and crates flying into each other. No push may ever add energy.
void Energy()
{
    double worst=0.;
    Dice roll;
    for(int round=0;round<40;round++) {
        auto g=std::make_unique<Game>();
        World& w=g->bodies;
        for(int k=0;k<24;k++) {
            const int i=w.Add(Tag::Toy,k,Shape(k+round),roll(.01,.1),{FieldX+(k%4)*1.8,FieldY+(k/4%3)*1.8,Ground+1.2+(k/12)*1.8},Turned({roll(-1.,1.),roll(-1.,1.),1.},roll(0.,6.)));
            body::Body& b=w.bodies[size_t(i)];
            b.v={roll(-12.,12.),roll(-12.,12.),roll(-6.,6.)}; b.w={roll(-5.,5.),roll(-5.,5.),roll(-5.,5.)};
            b.bounce=roll(0.,.8); b.friction=roll(.1,.8);
        }
        for(int k=0;k<24;k++) w.Wake(k);
        const double start=w.Energy();
        double least=start;
        for(int s=0;s<120*6;s++) { w.Step(*g); const double e=w.Energy(); worst=std::max(worst,(e-least)/start); least=std::min(least,e); }
    }
    CHECK(worst<.01,"energy grew %.3f%%",worst*100.);
    std::printf("PASS  bodies: in 40 brawls of 24 the energy never came back up more than %.2f%% of what it began with\n",worst*100.);
}

void Floating()
{
    // Out at sea in calm weather, where it is deep.
    struct { Toy kind; const char* name; } const things[]={{Toy::Duck,"duck"},{Toy::Ball,"ball"},{Toy::Box,"crate"},{Toy::Barrel,"barrel"},{Toy::Fuel,"fuel barrel"},{Toy::Wrecker,"iron ball"}};
    std::printf("      floats with this much under water:");
    double part[6]{};
    for(int k=0;k<6;k++) {
        auto g=std::make_unique<Game>();
        const double x=-4600.,y=300.;
        const int i=g->AddProp(things[k].kind,x,y,0.,1.,-1,2.);
        g->fleet[Foot]={x+20.,y,0.};
        g->Step({},1./120.);
        body::Body& b=g->bodies.bodies[size_t(g->props[size_t(i)].body)];
        g->bodies.Wake(g->props[size_t(i)].body);
        double deep=0.; int n=0;
        for(int s=0;s<120*20;s++) {
            g->bodies.Step(*g);
            if(s<120*12 || s%12) continue;
            // Its share under water, counted in little cubes.
            double in=0.; int all=0;
            const double fine=b.reach/14.;
            for(int a=-14;a<=14;a++) for(int c=-14;c<=14;c++) for(int d=-14;d<=14;d++) {
                const Vec l{a*fine,c*fine,d*fine};
                bool inside=false;
                for(int f=0;f<b.forms;f++) {
                    const Form& form=b.form[f]; const Vec o=l-form.off;
                    if(form.type==Form::Box) inside|=std::abs(o.x)<=form.half.x && std::abs(o.y)<=form.half.y && std::abs(o.z)<=form.half.z;
                    else if(form.type==Form::Ball) inside|=Dot(o,o)<=form.half.x*form.half.x;
                    else for(int q=0;q+1<form.rings;q++) if(l.z>=form.ring[q].z && l.z<=form.ring[q+1].z) {
                        const double at=(l.z-form.ring[q].z)/(form.ring[q+1].z-form.ring[q].z);
                        inside|=std::hypot(l.x,l.y)<=form.ring[q].r+(form.ring[q+1].r-form.ring[q].r)*at;
                    }
                }
                if(!inside) continue;
                const Vec p=b.At(l); ++all;
                if(p.z<g->Water(p.x,p.y,p.z)) ++in;
            }
            if(all) { deep+=in/all; ++n; }
        }
        part[k]=n?deep/n:0.;
        std::printf(" %s %.0f%%",things[k].name,part[k]*100.);
    }
    std::printf("\n");
    CHECK(part[0]<.35 && part[1]<.2 && part[2]>.35 && part[2]<.65 && part[4]>.7 && part[4]<1. && part[5]>.999,"floating depths");
    std::printf("PASS  bodies: a duck and a ball float high, a crate half, a fuel barrel low, and iron goes down\n");
}

// A thousand throws against blocks, the land, ramps and each other. None may end up in a wall or under the ground.
void Throws()
{
    Dice roll;
    int bad=0; double fastest=0.;
    auto g=std::make_unique<Game>();
    const size_t first=g->walls.size();
    for(int k=0;k<12;k++) g->walls.push_back({FieldX+(k%4)*9.,FieldY+(k/4)*9.,.15+(k%3)*1.2,k%2?.15:2.5,Ground+2.+k%5*2.,-1.e9});
    g->Step({},1./60.);
    World& w=g->bodies;
    for(int round=0;round<50;round++) {
        std::vector<int> id;
        for(int k=0;k<20;k++) {
            Vec at{};
            for(int tries=0;tries<50;tries++) {
                at={FieldX+roll(-6.,33.),FieldY+roll(-6.,24.),Ground+roll(1.,9.)};
                bool open=true;
                for(size_t b=first;b<g->walls.size();b++) { const Block& q=g->walls[b]; open&=std::abs(at.x-q.x)>q.halfX+1. || std::abs(at.y-q.y)>q.halfY+1. || at.z>q.top+1.; }
                if(open) break;
            }
            const int i=w.Add(Tag::Toy,k,Shape(k),.02,at,Turned({roll(-1.,1.),roll(-1.,1.),.5},roll(0.,6.)));
            body::Body& b=w.bodies[size_t(i)];
            b.v={roll(-60.,60.),roll(-60.,60.),roll(-30.,20.)}; b.w={roll(-9.,9.),roll(-9.,9.),roll(-9.,9.)};
            b.roll=.01; fastest=std::max(fastest,Size(b.v));
            w.Wake(i); id.push_back(i);
        }
        for(int s=0;s<120*5;s++) w.Step(*g);
        for(int i:id) {
            const body::Body& b=w.bodies[size_t(i)];
            bool in=b.x.z<World::Soil(*g,b.x.x,b.x.y,b.x.z+.5)+.02;
            for(size_t k=first;k<g->walls.size();k++) { const Block& q=g->walls[k]; in|=q.Touches(b.x.x,b.x.y) && b.x.z<q.top-.02; }
            if(in) { ++bad; std::printf("      throw %d: %.2f %.2f %.2f\n",round,b.x.x,b.x.y,b.x.z); }
            w.Drop(i);
        }
    }
    CHECK(!bad,"%d of 1000 throws end in a wall or under the ground",bad);
    std::printf("PASS  bodies: 1000 throws at up to %.0f m/s, none in a wall (the thinnest is .3 m) or below the land\n",fastest);
}

void Piles()
{
    for(int n:{20,60,160}) {
        auto g=std::make_unique<Game>();
        World& w=g->bodies;
        for(int k=0;k<n;k++) {
            const int i=w.Add(Tag::Toy,k,Shape(k),.02,{FieldX+(k%4)*1.25-1.9+.1*(k%3),FieldY+(k/4%4)*1.25-1.9,Ground+.8+(k/16)*1.35},Turned({1.,.3,.2},k*.7));
            w.bodies[size_t(i)].roll=.01;
        }
        for(int k=0;k<n;k++) w.Wake(k);
        double most=0.,sum=0.,low=1.e9; int s=0,peak=0;
        for(;s<120*40 && w.Awake();s++) {
            const double a=Clock(); w.Step(*g); const double took=Clock()-a;
            sum+=took; most=std::max(most,took); peak=std::max(peak,w.touches);
        }
        for(const body::Body& b:w.bodies) low=std::min(low,b.x.z-Ground);
        const double a=Clock(); for(int k=0;k<1000;k++) w.Step(*g); const double idle=(Clock()-a)/1000.;
        std::printf("      %3d in one heap: asleep after %.1f s, %.0f us a step, %.0f at most, %d contacts, asleep %.2f us\n",n,s/120.,sum/s,most,peak,idle);
        CHECK(s<120*40 && low>.02,"a heap of %d: %.1f s, lowest %.2f",n,s/120.,low);
    }
    std::printf("PASS  bodies: heaps of 20, 60 and 160 come to rest and then cost nothing\n");
}

// He drives a Kia through a tower of crates at 30, 60 and 144 pictures a second.
void SameWorld()
{
    std::vector<Vec> ends[3];
    const double rates[3]={30.,60.,144.};
    for(int r=0;r<3;r++) {
        auto g=std::make_unique<Game>();
        for(int h=0;h<5;h++) for(int k=0;k<3;k++) g->AddProp(Toy::Box,FieldX,FieldY+(k-1)*1.05,(k-h)*.01,1.,-1,Ground+h);
        // Set off by itself: a ball thrown into the tower, so that only the bodies are compared.
        const int ball=g->AddProp(Toy::Bale,FieldX-8.,FieldY+.2,0.,1.,-1,Ground+1.2);
        g->fleet[Foot]={FieldX-40.,FieldY-30.,Ground};
        const double dt=1./rates[r];
        g->Step({},1./120.);
        body::Body& b=g->bodies.bodies[size_t(g->props[size_t(ball)].body)];
        g->bodies.Wake(g->props[size_t(ball)].body);
        b.v={22.,0.,3.};
        for(int s=0;s<int(std::lround(8.*rates[r]));s++) g->Step({},dt);
        for(const Prop& p:g->props) ends[r].push_back(g->bodies.bodies[size_t(p.body)].x);
    }
    double off=0.;
    for(int r=1;r<3;r++) for(size_t i=0;i<ends[0].size();i++) off=std::max(off,Size(ends[r][i]-ends[0][i]));
    double far=0.; for(size_t i=0;i<ends[0].size();i++) far=std::max(far,std::abs(ends[0][i].x-FieldX));
    CHECK(off<.01,"frame rates: %.3f m apart",off);
    std::printf("PASS  bodies: a tower hit by a bale ends in the same places at 30, 60 and 144 pictures a second, %.2f mm apart (furthest crate %.1f m)\n",off*1000.,far);
}

// Explosions in the traffic. Cars fly, roll, come to rest, hop back on their wheels and drive on.
void Wrecks()
{
    int thrown=0,rolled=0,under=0,left=0; double longest=0.,fastest=0.;
    for(int round=0;round<24;round++) {
        auto g=std::make_unique<Game>();
        auto roads=std::make_unique<RoadNetwork>();
        roads->Build();
        g->crash.roads=roads.get();
        const Pose at=roads->Cars()[size_t(round*23+5)].p;
        g->fleet[Foot]={at.x+25.,at.y+25.,Surface(at.x+25.,at.y+25.)};
        g->Step({},1./60.);
        g->crash.Blast(*g,at.x+(round%3-1)*2.2,at.y+(round%5-2)*1.3,at.z+.3,1.+.5*(round%3));
        std::vector<char> over,side;
        size_t most=0;
        for(int s=0;s<60*40;s++) {
            g->Step({},1./60.);
            roads->Step(1./60.,g->Player(),true,false);
            most=std::max(most,g->crash.loose.size());
            over.resize(std::max(over.size(),g->crash.loose.size())); side.resize(over.size());
            for(size_t i=0;i<g->crash.loose.size();i++) {
                const Loose& l=g->crash.loose[i];
                const body::Body& b=g->bodies.bodies[size_t(l.body)];
                if(b.R.c.z<-.5) over[i]=1;
                if(!b.awake && b.R.c.z<.7) side[i]=1;
                fastest=std::max(fastest,Size(b.v));
                if(const double soil=World::Soil(*g,b.x.x,b.x.y,b.x.z+.6);!b.afloat && b.x.z<soil && (soil-b.x.z<1.2 || b.x.z<Terrain(b.x.x,b.x.y))) ++under;      // two metres below a deck with the land far under it: it flies through under a viaduct
            }
            if(!g->crash.loose.empty()) longest=std::max(longest,s/60.);
        }
        thrown+=int(most); left+=int(g->crash.loose.size());
        for(char c:over) rolled+=c;
    }
    std::printf("      24 explosions: %d cars thrown at up to %.0f m/s, %d went over the roof, the last one back on its way after %.0f s\n",thrown,fastest,rolled,longest);
    CHECK(thrown>20 && rolled>3 && under==0 && longest<39. && left==0,"wrecks: %d thrown, %d rolled, %d below ground, %d still lie there",thrown,rolled,under,left);
    std::printf("PASS  bodies: wrecks roll, come to rest and get up again\n");
}

// What he sees: between two steps a thing is drawn a little further along its way. How evenly it goes, at any frame rate.
void Smooth()
{
    for(double rate:{30.,50.,60.,90.,144.}) {
        auto g=std::make_unique<Game>();
        const int i=g->AddProp(Toy::Football,FieldX,FieldY,0.,1.);
        g->fleet[Foot]={FieldX-9.,FieldY,Ground};
        g->Step({},1./120.);
        body::Body& b=g->bodies.bodies[size_t(g->props[size_t(i)].body)];
        g->bodies.Wake(g->props[size_t(i)].body);
        b.v={9.,0.,0.}; b.w={0.,9.,0.};
        std::vector<double> x;
        for(int s=0;s<int(rate*1.5);s++) { g->Step({},1./rate); x.push_back(g->props[size_t(i)].x); }
        double rough=0.;
        for(size_t k=size_t(rate*.2);k+1<x.size();k++) rough=std::max(rough,std::abs((x[k+1]-x[k])/(x[k]-x[k-1])-1.));
        CHECK(rough<.03,"a rolling ball at %.0f fps goes by fits and starts: %.1f%%",rate,rough*100.);
        std::printf("      a ball that rolls at %3.0f pictures a second: no step differs more than %.2f%% from the one before\n",rate,rough*100.);
    }
    std::printf("PASS  bodies: smooth at every frame rate\n");
}

// The whole game in front of a pile: what a step costs, and what a kart, a car and a bus make of it.
void Rides()
{
    struct { const char* id; const char* name; } const rides[]={{"Kart","kart"},{"Rio","car"},{"Bus","bus"}};
    for(int kind=0;kind<3;kind++) {
        const Toy toy=kind==0?Toy::Cone:kind==1?Toy::Box:Toy::Bale;
        const char* name=kind==0?"cone":kind==1?"tower of 15 crates":"wall of 12 bales";
        std::printf("      %s at 20 m/s:",name);
        // What it costs: the biggest difference with the same stretch without anything on it.
        double lost[3]{};
        for(int m=0;m<3;m++) {
            double pace[2][72]{};
            for(int with=0;with<2;with++) {
                auto g=std::make_unique<Game>();
                const int n=!with?0:kind==0?1:kind==1?15:12,wide=kind==0?1:3;
                for(int k=0;k<n;k++) g->AddProp(toy,FieldX,FieldY+(k%wide-(wide-1)*.5)*(kind==2?1.4:1.05),kind==2?Half:0.,1.,-1,Ground+(k/wide)*(kind==2?.84:1.));
                g->fleet[Foot]={FieldX-60.,FieldY,Ground,0.};
                g->Summon(FindModel(rides[m].id));
                for(int s=0;s<60;s++) g->Step({},1./60.);
                g->fleet[Garage]={FieldX-14.,FieldY,Ground,0.,0.,0.,20.,0.};
                Control c; c.go=.5;
                for(int s=0;s<72;s++) { g->Step(c,1./60.); pace[with][s]=g->Player().speed; }
            }
            for(int s=0;s<72;s++) lost[m]=std::max(lost[m],pace[0][s]-pace[1][s]);
            std::printf(" %s loses %.1f",rides[m].name,lost[m]);
        }
        std::printf(" m/s\n");
        if(kind==0) CHECK(lost[2]<.05 && lost[1]<.4 && lost[0]<.8,"a cone stops a ride");
        if(kind==2) CHECK(lost[0]>8. && lost[2]<4. && lost[0]>lost[1] && lost[1]>lost[2],"bales: %.1f %.1f %.1f",lost[0],lost[1],lost[2]);
    }
    std::printf("PASS  bodies: a cone is nothing for a bus, a wall of bales nearly stops a kart\n");
}

// He himself: what he runs into, kicks, shoves and stands on, and that nothing loose ever keeps him in.
void Child()
{
    const double dt=1./60.;
    const auto stand=[](Game& g,double x,double y,double yaw) { g.fleet[Foot]={x,y,Ground,yaw}; g.active=Foot; };
    Control run; run.go=1.;
    std::printf("      he runs at");
    struct { Toy toy; const char* name; } const things[]={{Toy::Cone,"cone"},{Toy::Box,"crate"},{Toy::Bale,"bale"}};
    double far[3]{},least[3]{};
    for(int k=0;k<3;k++) {
        auto g=std::make_unique<Game>();
        const int i=g->AddProp(things[k].toy,FieldX+4.,FieldY,k==2?Half:0.,1.);
        stand(*g,FieldX,FieldY,0.);
        least[k]=99.;
        for(int s=0;s<60*3;s++) { g->Step(run,dt); if(s>30) least[k]=std::min(least[k],g->Player().speed); }
        far[k]=std::hypot(g->props[size_t(i)].x-FieldX-4.,g->props[size_t(i)].y-FieldY);
        std::printf(" a %s: goes on at %.1f m/s, it moves %.1f m;",things[k].name,least[k],far[k]);
    }
    std::printf("\n");
    CHECK(least[0]>4. && least[2]<least[1] && least[1]<least[0] && far[2]>.4 && far[0]>1.,"he pushes wrong");
    {
        auto g=std::make_unique<Game>();
        const int i=g->AddProp(Toy::Football,FieldX+5.,FieldY+.15,0.,1.);
        stand(*g,FieldX,FieldY,0.);
        double high=0.,fast=0.;
        for(int s=0;s<60*5;s++) { g->Step(s<70?run:Control{},dt); const body::Body& b=g->bodies.bodies[size_t(g->props[size_t(i)].body)]; high=std::max(high,b.x.z-Ground-1.); fast=std::max(fast,Size(b.v)); }
        const Prop& p=g->props[size_t(i)];
        std::printf("      a kick at the football: %.1f m/s, %.2f m up, %.0f m away, %.1f m aside\n",fast,high,p.x-FieldX-5.,p.y-FieldY-.15);
        CHECK(fast>6. && p.x-FieldX>12.,"the football hardly moves");
    }
    {
        // A crate that sticks out over another one stands by itself. With him on the far end it tips.
        auto g=std::make_unique<Game>();
        g->AddProp(Toy::Box,FieldX,FieldY,0.,1.);
        const int i=g->AddProp(Toy::Box,FieldX+.33,FieldY,0.,1.,-1,Ground+1.);
        stand(*g,FieldX-9.,FieldY,0.);
        g->Step({},dt); g->bodies.Wake(g->props[size_t(i)].body);
        for(int s=0;s<120;s++) g->Step({},dt);
        const double alone=g->bodies.bodies[size_t(g->props[size_t(i)].body)].R.c.z;
        g->fleet[Foot]={FieldX+.33,FieldY,Ground+2.,0.};
        double lowest=1.,feet=0.;
        for(int s=0;s<120;s++) { g->Step({},dt); if(s==30) feet=g->Player().z; }
        const double still=g->bodies.bodies[size_t(g->props[size_t(i)].body)].R.c.z;
        Control slow; slow.go=.4;
        for(int s=0;s<90;s++) { g->Step(slow,dt); lowest=std::min(lowest,g->bodies.bodies[size_t(g->props[size_t(i)].body)].R.c.z); }
        std::printf("      a crate that sticks out: upright %.3f by itself, %.3f with him in the middle (feet at %.2f), %.2f when he walks to its edge\n",alone,still,feet-Ground,lowest);
        CHECK(alone>.999 && still>.99 && feet>Ground+1.9 && lowest<.9,"standing on crates");
    }
    {
        // The slim towers in his garden: two wide, six high. He runs at one and pushes on.
        int over=0;
        for(double off:{-.6,-.2,0.,.3,.7}) {
            auto g=std::make_unique<Game>();
            for(int h=0;h<6;h++) for(int k=0;k<2;k++) g->AddProp(Toy::Box,FieldX,FieldY+(k-.5)*1.05,((k*5+h*3)%7-3)*.01,1.,0,Ground+h);
            stand(*g,FieldX-6.,FieldY+off,0.);
            Control dash; dash.go=1.; dash.boost=true;
            for(int s=0;s<60*9;s++) g->Step(dash,dt);
            int down=0;
            for(const Prop& p:g->props) down+=p.z<p.hz-.5;
            over+=down>2;
        }
        std::printf("      he runs at a tower of 2 by 6 crates, five times: it comes down %d times\n",over);
        CHECK(over>=4,"he cannot push a tower over: %d of 5",over);
    }
    double worst=0.;
    for(int round=0;round<24;round++) {
        // Shut in between bales, crates or fuel barrels, two high. He has to get out in every direction.
        auto g=std::make_unique<Game>();
        const Toy toy=round%3==0?Toy::Bale:round%3==1?Toy::Box:Toy::Fuel;
        const int n=toy==Toy::Bale?7:toy==Toy::Box?8:14;
        const double r=toy==Toy::Bale?1.55:1.5;
        for(int h=0;h<2;h++) for(int k=0;k<n;k++) { const double a=4.*Half*k/n; g->AddProp(toy,FieldX+r*std::cos(a),FieldY+r*std::sin(a),a+Half,1.,-1,Ground+h*(toy==Toy::Bale?.84:toy==Toy::Box?1.:.9)); }
        stand(*g,FieldX,FieldY,4.*Half*round/24.);
        run.viewYaw=4.*Half*round/24.;
        double out=99.;
        for(int s=0;s<60*12 && out>90.;s++) { g->Step(run,dt); if(std::hypot(g->Player().x-FieldX,g->Player().y-FieldY)>3.2) out=s*dt; }
        worst=std::max(worst,out);
    }
    CHECK(worst<6.,"a wall of bales keeps him in: %.1f s",worst);
    std::printf("PASS  bodies: he pushes, kicks and tips things, and gets out of 24 rings of bales, crates and barrels in %.1f s at most\n",worst);
}

// A heap of crates gives way because he heaves at it, not because it turns to air.
void Heaps()
{
    int walks=0,through=0,stood=0; double inside=0.;
    const int wide[]={1,2,3,5,4},deep[]={2,2,3,3,4},high[]={3,3,3,2,4};
    for(int k=0;k<5;k++) for(double size:{1.,1.5}) for(int a=0;a<12;a++) {
        auto g=std::make_unique<Game>();
        for(int h=0;h<high[k];h++) for(int i=0;i<wide[k];i++) for(int j=0;j<deep[k];j++)
            g->AddProp(Toy::Box,FieldX+(i-(wide[k]-1)*.5)*(size+.02),FieldY+(j-(deep[k]-1)*.5)*(size+.02),0.,size,-1,Ground+h*size);
        const double yaw=a*.5235987756+.05;
        g->fleet[Foot]={FieldX-7.*std::cos(yaw),FieldY-7.*std::sin(yaw),Ground,yaw};
        Control c; c.go=1.; c.boost=a&1; c.viewYaw=yaw;
        bool was=false,past=false;
        for(int s=0;s<60*15 && !past;s++) {
            g->Step(c,1./60.);
            const Pose& he=g->fleet[Foot];
            past=(he.x-FieldX)*std::cos(yaw)+(he.y-FieldY)*std::sin(yaw)>3.;
            bool now=false;
            g->bodies.Near(he.x,he.y,3.,[&](int q) {
                const body::Body& b=g->bodies.bodies[size_t(q)];
                if(b.mover || b.tag!=body::Tag::Toy) return;
                const body::Vec at=b.R.Back({he.x-b.x.x,he.y-b.x.y,he.z+.6-b.x.z}),half=b.form[0].half;
                now|=std::abs(at.x)<half.x-.05 && std::abs(at.y)<half.y-.05 && std::abs(at.z)<half.z-.05;
            });
            inside+=now/60.; was|=now;
        }
        ++walks; through+=was; stood+=!past;
    }
    CHECK(through*8<walks && inside<walks*.15,"he is inside a crate in %d of %d walks, %.1f s in all",through,walks,inside);
    CHECK(stood*12<walks,"after 15 s he still stands before the heap: %d of %d",stood,walks);
    std::printf("PASS  bodies: he walks into heaps of 6 to 64 crates %d times, is inside one %d times (%.1f s in all), and not past it after 15 s %d times\n",walks,through,inside,stood);
}

void Cost()
{
    for(int n:{0,60,160}) {
        auto g=std::make_unique<Game>();
        for(int k=0;k<n;k++) g->AddProp(Toy(k%5),FieldX+(k%8)*1.5,FieldY+(k/8%5)*1.5,0.,1.,-1,Ground+(k/40)*1.4);
        for(int k=0;k<400;k++) g->AddProp(Toy(k%9),FieldX-2000.+(k%40)*6.,FieldY+600.+(k/40)*6.,0.,1.);
        g->fleet[Foot]={FieldX-12.,FieldY,Ground};
        g->Step({},1./60.);
        for(int k=0;k<n;k++) { const int b=g->props[size_t(k)].body; g->bodies.Wake(b); g->bodies.bodies[size_t(b)].v={double(k%7)-3.,double(k%5)-2.,3.}; }
        double sum=0.,most=0.,awake=0.; const int steps=60*4;
        for(int s=0;s<steps;s++) { awake+=g->bodies.Awake(); const double a=Clock(); g->Step({},1./60.); const double took=Clock()-a; sum+=took; most=std::max(most,took); }
        std::printf("      whole game, %3d loose things thrown about him: %.0f us a frame of 1/60 s, %.0f at most (%.0f awake on average)\n",n,sum/steps,most,awake/steps);
    }
}
}

int main()
{
    Stack(); Slope(); Bounce(); Energy(); Floating(); Throws(); Piles(); SameWorld(); Wrecks(); Smooth(); Rides(); Child(); Heaps(); Cost();
    return 0;
}
