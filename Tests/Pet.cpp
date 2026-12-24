// His dog: it has a place in everything he drives, it comes when he calls, fetches, swims, is stroked, and it is never hit, lost,
// stuck, or put back where he can see it. The long part is the robot child of Child.cpp, with the dog along and the herds in the
// meadows; PET_HOURS=20 plays twenty hours.
#include <cstdlib>
#define main ChildMain
#include "Child.cpp"
#undef main
#include <chrono>

namespace
{
int poor=0;
void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
void Steps(Game& g,const Control& c,double seconds,double view=0.) { for(double t=0.;t<seconds;t+=1./60.) { PetWatch::Eye(g,view); g.Step(c,1./60.); } }
double Apart(const Game& g) { const Pose d=g.pet.World(g); return std::hypot(d.x-g.Player().x,d.y-g.Player().y); }
// An open, flat meadow on the land as it lies now.
constexpr double VeldX=-1350.,VeldY=-300.;
void With(Game& g,double x,double y,double yaw)
{
    Pose p; p.x=x; p.y=y; p.z=g.Floor(x,y,Terrain(x,y)+.5); p.yaw=yaw;
    g.fleet[Foot]=p; g.SetActiveForTest(Foot);
    g.pet.on=g.pet.met=true; g.pet.Place(g,x+1.2*std::cos(yaw+.8),y+1.2*std::sin(yaw+.8),p.z,yaw);
}

void Saving()
{
    Pet a; a.breed=3; a.collar=6; a.met=true;
    Pet b; b.Unpack(a.Pack()); Must(b.breed==3 && b.collar==6 && b.met,"what he chose is kept");
    for(const char* bad:{"","9,9,9","-1,-4,1","99999999999999999999,3","3","abc,def","2,","5,7,1,8,8,8","1;2;3",",,,"}) { Pet c; c.Unpack(bad); Must(c.breed>=0 && c.breed<Pet::Breeds && c.collar>=0 && c.collar<Pet::Collars,std::string("a broken line: ")+bad); }
    Pet d; d.Unpack("4"); Must(d.breed==4 && d.collar==0 && !d.met,"a line that was cut off");
}

// In and out of everything there is.
void Rides(const Game& world)
{
    int with=0,without=0; std::string none;
    for(int m=0;m<ModelCount();m++) {
        const Model& type=ModelAt(m);
        if(type.kind==Kind::Walk) continue;
        Game g=world;
        const bool boat=type.kind==Kind::Boat;
        With(g,boat?-150.:-300.,boat?235.:-30.,0.);
        g.Summon(m);
        Control c; c.viewYaw=g.Player().yaw;
        Steps(g,c,.5,c.viewYaw);
        if(g.active==Foot) { c.use=true; Steps(g,c,1./60.); c.use=false; }
        if(g.active==Foot) {                                         // it was set down somewhere else: straight in
            g.SetActiveForTest(Garage);
            g.model[Garage]=m;
        }
        Steps(g,c,2.2,g.Player().yaw);
        const bool place=Pet::PlaceIn(g.Ride().id)!=nullptr;
        if(!place) { ++without; none+=std::string(" ")+type.id; continue; }
        ++with;
        const Model& in=g.Ride();
        Must(g.pet.where==Pet::Where::Riding && g.pet.ride==int(g.active),std::string("the dog sits in the ")+in.id);
        // The boats bump into things with a hull that is shorter than what he sees: its place at the stern is measured on the picture.
        const double over=in.kind==Kind::Boat?3.1:0.;
        Must(std::abs(g.pet.x)<in.length*.5+over && std::abs(g.pet.y)<in.width*.5+.12 && g.pet.z>-.2,std::string("and inside it: ")+in.id);
        c.go=1.; Steps(g,c,4.,g.Player().yaw);
        Must(g.pet.where==Pet::Where::Riding,std::string("and stays in the ")+in.id);
        c.go=0.; c.brake=0.; g.fleet[g.active].speed=0.; Steps(g,c,1.5,g.Player().yaw);
        if(!g.CanExit()) continue;
        c.use=true; Steps(g,c,1./60.); c.use=false;
        if(g.active!=Foot || g.skydive) continue;
        Steps(g,c,2.5,g.Player().yaw);
        Must(g.pet.ride<0 && Apart(g)<5.,std::string("out again with him: ")+in.id);
    }
    std::printf("rides: a place in %d, none in %d:%s\n",with,without,none.c_str());
    Must(without<=3,"there is a place for it in nearly everything");
}

void Habits(const Game& world)
{
    // He calls it from far away.
    {
        Game g=world; With(g,VeldX,VeldY,0.); Control c; Steps(g,c,.2);
        g.pet.Place(g,VeldX+25.,VeldY+8.,Terrain(VeldX+25.,VeldY+8.),0.);
        c.whistle=true; Steps(g,c,1./60.); c.whistle=false;
        double t=0.; while(t<9. && Apart(g)>2.2) { Steps(g,c,.1); t+=.1; }
        std::printf("called from 26 m: there after %.1f s\n",t); Must(t<6.,"it comes when he calls");
    }
    // He stands still: it sits by him, looks at him, and E strokes it.
    {
        Game g=world; With(g,VeldX,VeldY,0.); Control c; Steps(g,c,5.);
        Must(g.pet.mood.sit>.5 || g.pet.doing!=Pet::Doing::Nothing,"it sits down"); Must(Apart(g)<3.,"near him");
        bool asked=false;
        for(double t=0.;t<30. && !asked;t+=1./60.) {
            const Pose& p=g.Player(); const double to=Wrap(std::atan2(g.pet.y-p.y,g.pet.x-p.x)-p.yaw);
            c=Control{}; if(std::abs(to)>.45) { c.viewYaw=p.yaw+to; c.go=.2; }
            if(g.pet.strokable) { c=Control{}; c.use=true; asked=true; }
            Steps(g,c,1./60.);
        }
        c=Control{}; Steps(g,c,.3); Must(asked && g.pet.doing==Pet::Doing::Stroke && g.active==Foot,"E strokes it");
        Steps(g,c,3.2); Must(g.pet.hearts>3 && g.pet.doing!=Pet::Doing::Stroke,"with hearts, and then it is over");
    }
    // A ball.
    {
        Game g=world; With(g,VeldX,VeldY,0.); Control c; Steps(g,c,1.);
        PetWatch w; w.Kick(g); Steps(g,c,1./60.); w.Shoot(g);
        const int ball=int(g.props.size())-1; double far=0.,t=0.;
        for(;t<15. && !g.pet.brought;t+=.1) { Steps(g,c,.1); far=std::max(far,std::hypot(g.props[size_t(ball)].x-g.Player().x,g.props[size_t(ball)].y-g.Player().y)); }
        Steps(g,c,.6);
        const double near=std::hypot(g.props[size_t(ball)].x-g.Player().x,g.props[size_t(ball)].y-g.Player().y);
        std::printf("a ball that went %.1f m away: back after %.1f s, %.1f m from his feet\n",far,t,near);
        Must(g.pet.brought==1 && near<3.2,"it brings the ball back");
    }
    // Standing about in the grass: first it digs up a coin, the next time its ball, from far away at home, and brings that.
    {
        Game g=world; With(g,VeldX,VeldY,0.); Control c;
        const int ball=g.AddProp(Toy::Ball,HomeX-17.2,HomeY+3.4,0.,.24,-1,HomeZ);
        double t=0.; for(;t<400. && !g.pet.brought;t+=.5) { c.viewYaw=int(t/15.)%2*3.14159; c.go=std::fmod(t,15.)<1.?.5:0.; Steps(g,c,.5,c.viewYaw); }
        c.go=0.; Steps(g,c,1.);
        std::printf("digs: %d coins, its ball after %.0f s, %.1f m from his feet\n",g.pet.coins,t,std::hypot(g.props[size_t(ball)].x-g.Player().x,g.props[size_t(ball)].y-g.Player().y));
        Must(g.pet.coins>0,"it digs up a coin"); Must(g.pet.unearthed==1 && g.pet.brought==1 && std::hypot(g.props[size_t(ball)].x-g.Player().x,g.props[size_t(ball)].y-g.Player().y)<3.2,"and its ball");
    }
    // Into the sea with him and out again.
    {
        Game g=world; Control c;
        double x=BeachX; while(x<BeachX+400. && Terrain(x,BeachY)>.3) x+=.5;          // where the beach meets the water, whichever way that is
        double way=0.; if(Terrain(x,BeachY)>.3) { x=BeachX; way=3.14159265; while(x>BeachX-400. && Terrain(x,BeachY)>.3) x-=.5; }
        With(g,x-8.*std::cos(way),BeachY,way);
        c.viewYaw=way; c.go=1.; double wet=0.; Steps(g,c,22.,way);
        wet=Apart(g); Must(g.Swimming() && g.pet.where==Pet::Where::Water && wet<7.,"it swims along");
        c.viewYaw=way+3.14159265; Steps(g,c,30.,c.viewYaw); c.go=0.; Steps(g,c,6.,c.viewYaw);
        std::printf("swimming: %.1f m from him, on land again: shook itself %d times, %.1f m from him\n",wet,g.pet.shakes,Apart(g));
        Must(!g.Swimming() && g.pet.where==Pet::Where::Walking && Apart(g)<4. && g.pet.shakes>0,"out of the water it shakes itself dry");
    }
    // Down with him from a great height.
    {
        Game g=world; With(g,VeldX,VeldY,0.); g.fleet[Foot].z+=500.; g.skydive=true; g.airborne=true; g.pet.where=Pet::Where::Riding; Control c;
        Steps(g,c,4.); c.use=true; Steps(g,c,1./60.); c.use=false; double t=0.;
        while(t<120. && (g.skydive || g.chute || g.airborne)) { Steps(g,c,.25); t+=.25; }
        Steps(g,c,6.);
        std::printf("by parachute: %.1f m from him on the ground\n",Apart(g)); Must(Apart(g)<6. && g.pet.where==Pet::Where::Walking,"it lands with him");
    }
}

// In the middle of the street with everybody on the road.
void Street(const Game& world)
{
    RoadNetwork roads; roads.Build();
    int under=0,dodges=0; double quickest=0.; int minutes=0;
    for(int k=0;k<24;k++) {
        Game g=world; g.crash.roads=&roads;
        const auto& cars=roads.Cars(); const Driver& d=cars[size_t(k*37)%cars.size()];
        // In front of this car, but not in the middle of another one that stands there.
        double ahead=26.;
        const auto taken=[&] { return std::any_of(cars.begin(),cars.end(),[&](const Driver& o) { return std::hypot(o.p.x-d.p.x-ahead*std::cos(d.p.yaw),o.p.y-d.p.y-ahead*std::sin(d.p.yaw))<8.; }); };
        while(ahead<60. && taken()) ahead+=2.;
        With(g,d.p.x+ahead*std::cos(d.p.yaw),d.p.y+ahead*std::sin(d.p.yaw),d.p.yaw+(k%3)*1.1);
        Control c; c.viewYaw=g.Player().yaw; c.go=k%4==3?.6:0.;
        bool was=false; ++minutes;
        for(double t=0.;t<60.;t+=1./60.) {
            roads.Step(1./60.,g.Player(),true,false); Steps(g,c,1./60.,c.viewYaw);
            if(c.go>0.) c.viewYaw+=.004;
            const Pose p=g.pet.World(g); bool in=false;
            if(g.pet.where==Pet::Where::Walking || g.pet.where==Pet::Where::Leaping) for(const Driver& o:roads.Cars()) {
                if(std::abs(o.p.x-p.x)+std::abs(o.p.y-p.y)>12. || std::abs(o.p.speed)<1.) continue;
                const double dx=p.x-o.p.x,dy=p.y-o.p.y,a=dx*std::cos(o.p.yaw)+dy*std::sin(o.p.yaw),r=-dx*std::sin(o.p.yaw)+dy*std::cos(o.p.yaw);
                if(std::abs(a)<(o.type==Body::Bus?5.3:2.3) && std::abs(r)<(o.type==Body::Bus?1.25:.95) && std::abs(p.z-o.p.z)<1.3) { in=true; quickest=std::max(quickest,o.p.speed); }
            }
            if(in && !was) ++under;
            was=in;
        }
        dodges+=g.pet.tally.dodges;
    }
    std::printf("%d minutes in the middle of the street: jumped aside %d times, under a car %d times (%.1f m/s)\n",minutes,dodges,under,quickest);
    Must(under==0,"no car ever drives over it");
}

// A fresh session in the same world: the dog, the beasts and the gulls are still there, on foot and from behind a wheel.
void Afresh(const Game& world)
{
    for(int rides=0;rides<2;rides++) {
        Game g=world; With(g,VeldX,VeldY,0.); g.pet.on=true; g.pet.breed=3; g.pet.collar=4;
        unsigned dice=9u; meadows::Fill(g,[&](double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; });
        g.gulls.Settle(g);
        Control c; PetWatch::Eye(g,0.);
        for(int i=0;i<240;i++) g.Step(c,1./60.);
        if(rides) { g.active=Rally; for(int i=0;i<180;i++) g.Step(c,1./60.); }
        const size_t beasts=g.herds.all.size(),gulls=g.gulls.all.size();
        g.Restart();
        Must(g.pet.on && g.pet.breed==3 && g.pet.collar==4,"after a fresh start it is still his own dog");
        Must(beasts>50 && g.herds.all.size()==beasts && gulls>0 && g.gulls.all.size()==gulls,"the beasts and the gulls live on");
        for(int i=0;i<300;i++) { PetWatch::Eye(g,0.); g.Step(c,1./60.); }
        const Pose at=g.pet.World(g),&he=g.Player();
        Must(std::hypot(at.x-he.x,at.y-he.y)<6.,"and the dog is with him");
        std::printf("a fresh start %s: dog %.1f m from him, %d beasts, %d gulls\n",rides?"from a car":"on foot",std::hypot(at.x-he.x,at.y-he.y),int(beasts),int(gulls));
    }
}

// He walks to his front door with the dog round him and stops: then it sits where the camera behind him sees it, beside
// him or a little ahead, not between the two of them and not right behind him.
void Seen(const Game& world)
{
    double poorly=0.,all=0.;
    for(int run=0;run<12;run++) {
        Game g=world; With(g,-736.-run%4,520.+.35*(run/2),0.); g.pet.breed=run%6;
        if(run&1) { g.pet.met=true; g.pet.Place(g,g.Player().x+1.3,g.Player().y-.8,g.Player().z,0.); }
        double still=0.,yaw=0.;
        for(int f=0;f<60*12;f++) {
            const double t=f/60.; Control c; if(t>1. && t<3.5+.2*run) c.go=t<3.?.5:1.;
            const Pose& p=g.Player();
            g.crash.eye={p.x-5.*std::cos(yaw),p.y-5.*std::sin(yaw),p.z+1.9,yaw}; g.crash.watched=true; c.viewYaw=yaw;
            g.Step(c,1./60.);
            still=c.go>0. || t<=1.?0.:still+1./60.;
            if(still<3.) continue;
            const double dx=g.pet.x-p.x,dy=g.pet.y-p.y,deep=dx*std::cos(yaw)+dy*std::sin(yaw),side=std::abs(dy*std::cos(yaw)-dx*std::sin(yaw));
            all+=1./60.; poorly+=deep<-.6 || (deep>.5 && side<.25)?1./60.:0.;
        }
    }
    std::printf("at the front door the dog stands badly for the camera %.1f%% of %.0f s\n",100.*poorly/all,all);
    Must(all>40. && poorly<.1*all,"he sees his dog when he stands still");
}

void Cost(const Game& world)
{
    double each[2];
    for(int on=0;on<2;on++) {
        Game g=world; With(g,VeldX,VeldY,0.); g.pet.on=on==1; if(on) { unsigned dice=7u; meadows::Fill(g,[&](double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; }); }
        Control c; c.go=.7; PetWatch::Eye(g,0.);
        const auto from=std::chrono::steady_clock::now();
        for(int i=0;i<7200;i++) { c.viewYaw=i*.002; g.Step(c,1./60.); }
        each[on]=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-from).count()/7200.;
    }
    std::printf("a frame of the game: %.1f microseconds, with the dog and the herd awake %.1f\n",each[0],each[1]);
    Must(each[1]-each[0]<250.,"cheap enough");
}
}

int main()
{
    const std::unique_ptr<Game> world=Build();
    { Gulls birds; birds.Settle(*world); std::printf("spots for gulls:"); for(int i=0;i<Gulls::Places;i++) std::printf(" %d",birds.Spots(i)); std::puts(""); }
    Saving(); Rides(*world); Habits(*world); Street(*world); Seen(*world); Cost(*world); Afresh(*world);
    if(!std::getenv("PET_SHORT")) {
        const char* long1=std::getenv("PET_HOURS");
        setenv("CHILD_PET","1",1); setenv("CHILD_HOURS",long1?long1:"4",1); setenv("CHILD_FROM","900",0); setenv("CHILD_SORT","hond",0);
        poor+=ChildMain();
    }
    if(poor) { std::printf("PET: %d WRONG\n",poor); return 1; }
    std::puts("PET PASS");
    return 0;
}
