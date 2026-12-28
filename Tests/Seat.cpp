// The view from his own seat (IslandSeat.h), in the real game and the real city: the places themselves, the way in and out,
// what happens beside a wall, in a somersault and when he gets out, and then hours of play by the child of Tests/Camera.cpp,
// against limits of its own.
//   (nothing)          all of it, for Tests/run.sh
//   SEAT_HOURS=2       that much play (SEAT_FROM first episode, SEAT_JOBS threads)
//   and then a while beside a friend who drives, and on foot through his own eyes
//   SEAT_VERSUS=1      the same play from behind as well, beside it: only that says whether his seat is the calmer place
#define main CameraMain
#include "Camera.cpp"
#undef main
#undef MUST
#define MUST(x,...) do { if(!(x)) { std::printf("seat: %s\n  ",#x); std::printf(__VA_ARGS__); std::puts(""); std::fflush(stdout); std::abort(); } } while(0)

namespace
{
using seat::Room;

// One ride on a quiet place, with the button under his finger.
struct Bench
{
    Game g; Eye eye; Control c; double dt; sight::Lens lens; double t=0.;
    explicit Bench(const Game& world,double rate=60.):g(world),dt(1./rate) { eye.seated=true; }
    void Ride(const char* id,double x,double y,double yaw,double up=0.,double speed=0.)
    {
        g.model[Garage]=FindModel(id); MUST(g.model[Garage]>=0,"%s",id); g.present[Garage]=true;
        Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.speed=speed;
        p.z=ModelAt(g.model[Garage]).kind==Kind::Boat?Afloat:g.Floor(x,y,std::max(0.,Surface(x,y))+.5)+up;
        g.SetActiveForTest(Garage); g.airborne=up>0.; eye.Set(yaw);
        g.Step({},dt); eye.Follow(g,{},0.); For(1.);
    }
    void Step() { eye.Look(g,c,0.,0.,false,dt); g.Step(c,dt); lens=eye.Follow(g,c,dt); t+=dt; }
    template<class See> void For(double s,See&& see) { for(double end=t+s-1e-9;t<end;) { Step(); see(); } }
    void For(double s) { For(s,[]{}); }
    void Sit(bool in) { if((eye.inside.in>=1.)!=in) { MUST(eye.inside.Toggle(g),"the button does nothing"); For(1.6); } MUST(eye.inside.in==(in?1.:0.),"%s: %s after 1.6 s it is %.2f",g.Ride().id,in?"in":"out",eye.inside.in); }
};

void Places()
{
    int own=0,noses=0;
    for(int i=0;i<ModelCount();i++) {
        const Model& m=ModelAt(i); if(m.kind==Kind::Walk) continue;
        const seat::Cabin c=seat::CabinOf(m);
        MUST(std::isfinite(c.eye.x+c.eye.y+c.eye.z) && c.eye.z>.3 && c.eye.z<14. && std::abs(c.eye.x)<m.length*.5+.6 && std::abs(c.eye.y)<m.width*.5+(m.kind==Kind::Plane?1.:.1),"%s: his eyes are at %.2f %.2f %.2f",m.id,c.eye.x,c.eye.y,c.eye.z);
        MUST(c.fov>=70. && c.fov<=82. && std::abs(c.tilt)<.35,"%s: lens %.0f, tilt %.2f",m.id,c.fov,c.tilt);
        if(!c.own) { ++noses; continue; }
        ++own;
        if(c.rim>0.) MUST(sight::Long(c.hub-c.eye)<1.7 && c.hub.x>c.eye.x-.05 && c.hub.z<c.eye.z,"%s: the wheel is at %.2f %.2f %.2f",m.id,c.hub.x,c.hub.y,c.hub.z);
        if(c.hold>0.) MUST(c.hold<c.rim && c.hold>c.rim*.6 && std::abs(c.deep-c.plane)<.09,"%s: his hands are at %.3f of a rim of %.3f, %.3f before it",m.id,c.hold,c.rim,c.deep-c.plane);
        if(c.hands) MUST(sight::Long(c.grip[0]-c.eye)<1.9,"%s: out of reach of his hands",m.id);
        if(c.beside.z>0.) MUST(std::abs(c.beside.y-c.eye.y)>.3 && std::abs(c.beside.y-c.eye.y)<1.9,"%s: the dog sits on his lap",m.id);
    }
    std::printf("  %d rides with an inside of their own, %d from the bonnet, the nose or the bow\n",own,noses);
    // Whoever rides along: on a place of his own, in or on the ride, and never with his eyes in the back of a head.
    double near=99.; const char* tight="";
    for(int i=0;i<ModelCount();i++) {
        const Model& m=ModelAt(i); if(m.kind==Kind::Walk) continue;
        const seat::Cabin c=seat::CabinOf(m);
        for(int place=1;place<4;place++) {
            const auto e=seat::EyeOf(c,m,place);
            MUST(std::isfinite(e.x+e.y+e.z) && e.z>.5 && e.z<14. && std::abs(e.x)<m.length*.5+.9 && std::abs(e.y)<m.width*.5+(m.kind==Kind::Plane?1.:.25),"%s: his passenger %d looks from %.2f %.2f %.2f",m.id,place,e.x,e.y,e.z);
            const double off=sight::Long(e-c.eye); if(c.room!=seat::Room::Nose && off<near) { near=off; tight=m.id; }
            MUST(off>(c.room==seat::Room::Nose?.28:.32),"%s: passenger %d and the driver share their eyes (%.2f m)",m.id,place,off);
        }
    }
    std::printf("  and three places for whoever rides along, %.2f m from the eyes of the driver at the nearest (%s)\n",near,tight);
    if(own==0) std::puts("  (the insides come with the vehicle mods, and there are none here)"); else MUST(own>=40,"only %d",own);
}

// In and out, everywhere the same: half a second, in one line, and never through the roof or a pillar.
void Ways(const Game& world)
{
    double longest=0.,fastest=0.,hardest=0.; int seen=0;
    for(const double rate:{30.,60.,144.}) for(int i=0;i<ModelCount();i++) {
        const Model& m=ModelAt(i); if(m.kind==Kind::Walk || !seat::Known(m.body?m.body:m.id) || (rate!=60. && i%5)) continue;
        Bench s(world,rate);
        if(m.kind==Kind::Boat) s.Ride(m.id,PierX-60.,520.,1.57); else s.Ride(m.id,at::PX(-1060.),at::PY(0.),0.);
        const seat::Cabin cab=seat::CabinOf(m);
        for(const bool in:{true,false}) {
            MUST(s.eye.inside.Toggle(s.g),"%s: the button does nothing",m.id);
            const double from=s.t; double there=-1.; Point was=s.lens.eye,go{}; bool first=true;
            s.For(1.6,[&] {
                const Point v=(s.lens.eye-was)*(1./s.dt); was=s.lens.eye;
                fastest=std::max(fastest,sight::Long(v)); if(!first) hardest=std::max(hardest,sight::Long(v-go)/s.dt); go=v; first=false;
                if(there<0. && s.eye.inside.in==(in?1.:0.)) there=s.t-from;
                // Through the roof or the sill it would be cut open: beside his seat it passes at the height of the window.
                const Point e=seat::Own(s.eye.inside.body,s.lens.eye);
                const double half=m.kind==Kind::Plane || m.kind==Kind::Heli?.5:m.width*.5;
                if((cab.room==Room::Car || cab.room==Room::Truck) && std::abs(e.y)<half-.06 && e.x>cab.eye.x-1.5 && e.x<cab.eye.x+1. && s.eye.inside.side!=0)
                    MUST(std::abs(e.z-cab.eye.z)<.42,"%s: it goes in at %.2f %.2f %.2f, his eyes are at %.2f",m.id,e.x,e.y,e.z,cab.eye.z);
            });
            MUST(there>.3 && there<1.,"%s: %s takes %.2f s",m.id,in?"in":"out",there);
            longest=std::max(longest,there);
        }
        ++seen;
    }
    std::printf("  in and out of %d rides: %.2f s at most, %.0f m/s, gathers speed with %.0f m/s2\n",seen,longest,fastest,hardest);
}

// A wall beside his window: then through the other one. Walls on both sides: from above, and the picture begins behind the roof.
void Close(const Game& world)
{
    // Without the vehicle mods no ride has an inside of its own: every view is from the bonnet, and that one always comes from above.
    bool own=false; for(int i=0;i<ModelCount();i++) own|=seat::CabinOf(ModelAt(i)).own;
    if(!own) { std::puts("  (no windows to go in by: the insides come with the vehicle mods)"); return; }
    for(int k=0;k<4;k++) {
        Bench s(world); s.Ride("Suv",at::PX(-1060.),at::PY(0.),0.);
        const Pose p=s.g.Player(); const seat::Cabin cab=seat::CabinOf(s.g.Ride());
        const double own=cab.eye.y>0.?1.:-1.,half=s.g.Ride().width*.5+.5;
        for(const double side:{own,-own}) if(k&(side==own?1:2)) { Block b{}; b.x=p.x; b.y=p.y+side*(half+.3); b.halfX=12.; b.halfY=.3; b.low=p.z-1.; b.top=p.z+6.; s.g.walls.push_back(b); }
        s.For(.1);
        s.Sit(true);
        const int expected=k&1?(k&2?0:int(-own)):int(own);
        MUST(s.eye.inside.side==expected,"walls %d: it went in on side %d",k,s.eye.inside.side);
    }
    std::puts("  with a wall beside the window it takes the other one, between two walls it comes from above");
}

// The mirrors: every car with an inside has one, they hang before him, within sight when he turns his head, and they face backwards.
void Mirrors()
{
    int rides=0,glasses=0; double furthest=0.;
    for(int i=0;i<ModelCount();i++) {
        const Model& m=ModelAt(i); const seat::Cabin c=seat::CabinOf(m); int here=0;
        if(!c.own) continue;
        for(const auto& g:c.mirror) if(g.wide>0.) {
            const Point d=g.mid-c.eye; const double far=sight::Long(d),yaw=std::abs(std::atan2(d.y,d.x)),up=std::abs(std::atan2(d.z,std::hypot(d.x,d.y)));
            here++; glasses++; furthest=std::max(furthest,yaw);
            MUST(g.wide>.05 && g.wide<.5 && g.tall>.025 && g.tall<.5,"%s: a mirror of %.2f by %.2f",m.id,g.wide,g.tall);
            MUST(far>.25 && far<2.6 && yaw<82.*Degree && up<34.*Degree,"%s: a mirror at %.2f m, %.0f and %.0f degrees",m.id,far,yaw/Degree,up/Degree);
            MUST(g.normal.x<-.6 && std::abs(sight::Long(g.normal)-1.)<.02,"%s: a mirror that does not face him",m.id);
            MUST(g.side==0 || g.mid.y*g.side>.3,"%s: a mirror on the wrong door",m.id);
        }
        if(c.room==seat::Room::Car || c.room==seat::Room::Truck) { rides++; MUST(here>0,"%s: no mirror",m.id); }
    }
    std::printf("  %d mirrors, every one of %d cars has one; the furthest %.0f degrees to the side\n",glasses,rides,furthest/Degree);
}

void Moments(const Game& world)
{
    // On foot the button is nothing, and nothing of the inside is left after he got out.
    { Bench s(world); s.Ride("Suv",at::PX(-1060.),at::PY(0.),0.); s.Sit(true); s.c.go=1.; s.For(1.5); s.c={}; s.c.brake=1.; s.For(1.5); s.c={}; s.For(.6);
      s.c.use=true; s.Step(); s.c={}; Point was=s.lens.eye; double yaw=s.lens.yaw,leap=0.,turn=0.; int n=0;
      s.For(2.5,[&] { if(s.g.active!=Foot) return; if(n++) { leap=std::max(leap,sight::Long(s.lens.eye-was)/s.dt); turn=std::max(turn,std::abs(Wrap(s.lens.yaw-yaw))/s.dt); } was=s.lens.eye; yaw=s.lens.yaw; });
      MUST(s.g.active==Foot,"he does not get out"); MUST(!s.eye.inside.Toggle(s.g),"the button works on foot");
      MUST(s.lens.fov>80. || s.lens.clip>0.,"no picture"); MUST(leap<40. && turn<200.*Degree,"getting out the picture flies %.0f m/s, turns %.0f degrees/s",leap,turn/Degree);
      s.c.use=true; s.Step(); s.c={}; s.For(2.6); MUST(s.g.active!=Foot && s.eye.inside.in>=1.,"back in the same car he sits behind it (%.2f)",s.eye.inside.in); }
    // A somersault is seen from outside, and he is back by himself.
    { Bench s(world); s.Ride("Suv",at::PX(-1060.),at::PY(0.),0.); s.Sit(true); s.g.flip=true; s.g.airborne=true; s.g.fleet[Garage].z+=14.; s.g.fleet[Garage].vz=5.;
      double out=1.; s.For(1.4,[&] { out=std::min(out,s.eye.inside.in); }); MUST(out<=0.,"in a somersault he stays inside (%.2f)",out);
      s.For(6.); MUST(s.eye.inside.in>=1.,"after a somersault he has to press again"); }
    // The flying car: one button on the ground and in the air.
    { Bench s(world); s.Ride("Vliegauto",at::PX(-1060.),at::PY(0.),0.); s.Sit(true); double least=1.; bool flew=false;
      s.c.jump=true; s.Step(); s.c={}; s.c.go=1.; s.c.up=1.; s.For(6.,[&] { least=std::min(least,s.eye.inside.in); flew|=s.g.KindOf(s.g.active)!=Kind::Car; });
      MUST(flew && least>=1.,"the flying car: flew %d, inside %.2f",flew,least); }
    // Halfway he changes his mind.
    { Bench s(world); s.Ride("Suv",at::PX(-1060.),at::PY(0.),0.); s.eye.inside.Toggle(s.g); s.For(.25); s.eye.inside.Toggle(s.g); Point was=s.lens.eye,go{}; double hard=0.; int n=0;
      s.For(1.5,[&] { const Point v=(s.lens.eye-was)*(1./s.dt); was=s.lens.eye; if(n++) hard=std::max(hard,sight::Long(v-go)/s.dt); go=v; });
      MUST(s.eye.inside.in<=0. && hard<1200.,"halfway back: %.2f, %.0f m/s2",s.eye.inside.in,hard); }
    std::puts("  getting out, a somersault, the flying car, halfway back: as it should be");
}

// On the rides of the fair: his eyes where he sits, no wilder than the picture from behind him, and never upside down.
void Carried()
{
    bool good=true;
    for(int k=1;k<Park::Rides;k++) {
        const auto ride=Park::Ride(k); const double dt=1./60.;
        auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot);
        g->walls.push_back(Block{(Park::DeckX0+Park::DeckX1)*.5,(Park::DeckY0+Park::DeckY1)*.5,(Park::DeckX1-Park::DeckX0)*.5,(Park::DeckY1-Park::DeckY0)*.5,Dragon::DeckZ});
        const auto put=[&] { Pose p=g->fair.Gate(ride); p.speed=p.vz=0.; g->fleet[Foot]=p; g->airborne=false; };
        Control c; for(int i=0;i<60*11;i++) g->Step(c,dt);
        for(int i=0;i<60*9;i++) { put(); g->Step(c,dt); }
        c.use=true; g->Step(c,dt); c.use=false; MUST(g->fair.on==ride,"cannot get in: %s",Park::Name(ride));
        ParkView v; seat::Perch eyes; eyes.wish[0]=true; std::vector<double> turn,nod,hard,back,dips; double tip=0.,out=0.,t=0.; int goes=0; bool gone=false;
        sight::Lens was{}; Point go{}; double wy=0.,wp=0.; bool first=true;
        for(;t<(k==Park::Draak?110.:60.) && g->fair.on==ride;t+=dt) {
            if(k==Park::Bumpers) { c.go=1.; c.steer=(std::sin(t*.9)>.2?1.:std::sin(t*.9)<-.4?-1.:0.)*seat::BumperSteer(eyes.in); }
            g->Step(c,dt); v.Step(g->fair,0.,0.,0,dt,first);
            sight::Lens from; from.eye={v.x,v.y,v.z}; from.yaw=v.yaw; from.pitch=v.pitch; from.roll=v.roll; from.fov=v.fov;
            const Perched s=g->fair.Seat(); seat::Carrier on; on.who=k; on.at={s.x,s.y,s.z}; on.ahead={s.fx,s.fy,s.fz}; on.up={s.ux,s.uy,s.uz}; on.loose=k==Park::Bumpers?1.:0.;
            const sight::Lens l=eyes.View(on,0,from,2.389,dt);
            MUST(std::isfinite(l.eye.x+l.eye.y+l.eye.z+l.yaw+l.pitch+l.roll+l.fov),"%s: nonsense at %.1f s",Park::Name(ride),t);
            if(eyes.in>=1.) tip=std::max(tip,std::abs(l.roll)/Degree);
            out+=eyes.in<=0.?dt:0.; if((eyes.in<1.)!=gone) { gone=!gone; goes+=gone; }
            if(!first && t>1.) {
                turn.push_back(std::abs(Wrap(l.yaw-was.yaw))/dt/Degree); nod.push_back(std::abs(l.pitch-was.pitch)/dt/Degree); back.push_back(std::abs(Wrap(v.yaw-wy))/dt/Degree); dips.push_back(std::abs(v.pitch-wp)/dt/Degree);
                const Point w=(l.eye-was.eye)*(1./dt); hard.push_back(sight::Long(w-go)/dt); go=w;
            }
            first=false; was=l; wy=v.yaw; wp=v.pitch;
        }
        const auto at=[](std::vector<double>& a,double q) { std::sort(a.begin(),a.end()); return a.empty()?0.:a[size_t(q*double(a.size()-1))]; };
        const double t99=at(turn,.99),n99=at(nod,.99);
        std::printf("  %-9s %4.0f s | turns %4.0f (99%%), from behind %4.0f | nods %3.0f (99%%) %3.0f, from behind %3.0f | %4.0f m/s2 (99%%) | tilt %4.1f | outside %d times, %.0f s\n",Park::Name(ride),t,t99,at(back,.99),n99,at(nod,1.),at(dips,.99),at(hard,.99),tip,goes,out);
        good&=t99<150. && (n99<70. || n99<at(dips,.99)) && tip<15.;
    }
    MUST(good,"on a ride of the fair his eyes have a rough time");
}

void Judge2(std::vector<Tally>& all)
{
    bool good=true;
    const auto most=[&](int a,const char* what,double v,double limit) { if(v>limit) { std::printf("seat: %s %s is %.2f, at most %.2f\n",AreaName[a],what,v,limit); good=false; } };
    for(int a=0;a<Areas;a++) {
        Tally& t=all[size_t(a)]; if(t.seconds<=0.) continue;
        const bool wild=a==Mountain || a==Rough;
        std::printf("  %-10s %5.2f h | turns %4.0f (99%%) %4.0f | nods %3.0f (99%%) %3.0f | up and down %3.0f (99%%) %4.0f m/s2 | tilt %.1f | lens %.0f\n",AreaName[a],t.seconds/3600.,At(t.turn,.99)/1.,At(t.turn,1.),At(t.nod,.99),At(t.nod,1.),At(t.bounce,.99),At(t.bounce,1.),At(t.roll,.99),At(t.lens,1.));
        // Where the shocks are: in his seat itself, on the way in or out (a somersault shows him from outside), or behind the ride as in Tests/Camera.cpp.
        const double whole=double(std::max<size_t>(1,t.bounce.size()));
        std::printf("             of it in his seat %3.0f%%: %3.0f (99%%) %4.0f | on the way %2.0f%%: %3.0f (99%%) | behind it %3.0f%%: %3.0f (99%%)\n",100.*double(t.seat[0].size())/whole,At(t.seat[0],.99),At(t.seat[0],1.),100.*double(t.seat[1].size())/whole,At(t.seat[1],.99),100.*double(t.seat[2].size())/whole,At(t.seat[2],.99));
        most(a,"turning, 99% (degrees/s)",At(t.turn,.99),131.); most(a,"nodding, 99% (degrees/s)",At(t.nod,.99),wild?80.:60.);
        most(a,"up and down, 99% (m/s2)",At(t.bounce,.99),wild?130.:a==Boats?35.:a==Flycar?120.:100.); most(a,"up and down, 98% (m/s2)",At(t.bounce,.98),wild?100.:a==Boats?28.:80.);
        most(a,"tilt, 99% (degrees)",At(t.roll,.99),a==Planes || a==Helis || a==Flycar?15.:18.); most(a,"lens (degrees/s)",At(t.lens,1.),40.);
    }
    MUST(good,"his seat is too rough for a young child");
}
}

int main()
{
    // What stops it outside MUST (no memory left on a full machine) would leave no word behind: said here, and nothing stays in the buffer.
    std::setvbuf(stdout,nullptr,_IONBF,0);
    std::set_terminate([] { try { if(auto e=std::current_exception()) std::rethrow_exception(e); std::puts("seat: stopped without a reason"); } catch(const std::exception& e) { std::printf("seat: stopped by %s\n",e.what()); } catch(...) { std::puts("seat: stopped by something unknown"); } std::abort(); });
    setenv("CAMERA_SEAT","1",1);
    const auto number=[](const char* name,double otherwise) { const char* s=std::getenv(name); return s?std::atof(s):otherwise; };
    const std::unique_ptr<Game> world=Build();
    std::vector<Tally> all(Areas);
    const double hours=number("SEAT_HOURS",0.); const int jobs=int(number("SEAT_JOBS",4.));
    // SEAT_PART 1 to 3: only that part of the places themselves; 4 to 8: only those lands of the driving; 9 beside a friend, 10 on foot.
    // So that they can run beside each other; without it everything, as always.
    const int part=int(number("SEAT_PART",0.));
    if(hours<=0.) {
        if(part==0 || part==1) { Places(); Mirrors(); Close(*world); Moments(*world); }
        if(part==0 || part==2) Ways(*world);
        if(part==0 || part==3) Carried();
    }
    if(number("SEAT_ONLY",0.)>0. || (part>0 && part<4)) return 0;
    std::vector<int> Rides{City,Mountain,Rough,Boats,Planes,Helis,Flycar};
    if(part>0) Rides=part==4?std::vector<int>{City}:part==5?std::vector<int>{Mountain}:part==6?std::vector<int>{Rough}:part==7?std::vector<int>{Boats,Planes}:part==8?std::vector<int>{Helis,Flycar}:std::vector<int>{};
    for(const int a:Rides) {
        auto one=PlayAll(*world,hours>0.?std::max(1,int(hours*60./7.)):4,uint64_t(number("SEAT_FROM",1.)),60.,false,jobs,a,false);
        all[size_t(a)]=std::move(one[size_t(a)]);
    }
    if(number("SEAT_VERSUS",0.)>0.) {
        unsetenv("CAMERA_SEAT");
        for(const int a:Rides) {
            auto one=PlayAll(*world,hours>0.?std::max(1,int(hours*60./7.)):4,uint64_t(number("SEAT_FROM",1.)),60.,false,jobs,a,false);
            Tally& in=all[size_t(a)]; Tally& out=one[size_t(a)];
            std::printf("  %-10s inside/outside, 99%%: turns %.0f/%.0f, nods %.0f/%.0f, up and down %.0f/%.0f\n",AreaName[a],At(in.turn,.99),At(out.turn,.99),At(in.nod,.99),At(out.nod,.99),At(in.bounce,.99),At(out.bounce,.99));
        }
    }
    Judge2(all);
    // The seat beside a friend who drives, as it comes over the line: no rougher than behind the wheel.
    const int some=hours>0.?std::max(1,int(hours*60./7.)):2;
    if(part==0 || part==9) {
        setenv("CAMERA_SEAT","1",1); setenv("CAMERA_MATE","1",1);
        std::vector<Tally> mate(Areas);
        for(const int a:{int(City),int(Mountain)}) { auto one=PlayAll(*world,2*some,uint64_t(number("SEAT_FROM",1.)),60.,false,jobs,a,false); mate[size_t(a)]=std::move(one[size_t(a)]); }
        std::puts("  beside a friend:"); Judge2(mate);
        unsetenv("CAMERA_MATE"); unsetenv("CAMERA_SEAT");
    }
    // And on his own feet, through his own eyes: stairs, corridors, the water.
    if(part==0 || part==10) {
        setenv("CAMERA_EYES","1",1); bool good=true;
        for(const int a:{int(Town),int(House),int(Water)}) {
            auto one=PlayAll(*world,some,uint64_t(number("SEAT_FROM",1.)),60.,false,jobs,a,false); Tally& t=one[size_t(a)];
            const double nod=At(t.nod,.99),bounce=At(t.bounce,.99);
            std::printf("  own eyes, %-8s %5.2f h | nods %3.0f (99%%) | up and down %3.0f (99%%) m/s2\n",AreaName[a],t.seconds/3600.,nod,bounce);
            good&=nod<60. && bounce<90.;
        }
        unsetenv("CAMERA_EYES"); MUST(good,"through his own eyes it is too rough");
    }
    std::puts("ok seat");
}
