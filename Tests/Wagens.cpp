// The rides of round six (IslandWagens.h): each of them drives, sails or flies, stops, turns, does its trick and comes home again,
// and each does the thing it was made for. `Wagens 0/2` does every second one, so that two halves can run side by side; `Wagens Motor` one.
#include "Measure.h"
#include <chrono>
using namespace island;
using namespace measure;

constexpr double Tau=6.283185307179586;
int failed=0;
const char* who="";
template<class... A> void need(bool good,const char* what,A... a)
{
    if(good) return;
    failed++; std::printf("FAIL  %-14s %s",who,what); ((std::printf(" %.4g",double(a))),...); std::printf("\n");
}
bool Sound(const Game& g)
{
    const Pose& p=g.Player();
    for(double v:{p.x,p.y,p.z,p.yaw,p.pitch,p.bank,p.speed,p.vz,g.wagens.lean,g.wagens.boom,g.wagens.pull}) if(!std::isfinite(v)) return false;
    for(int i=0;i<g.wagens.wagons;i++) if(!std::isfinite(g.wagens.train[size_t(i)].x+g.wagens.train[size_t(i)].z)) return false;
    return true;
}
Game Seat(int model,double x,double y,double yaw,double from=1000.)
{
    Game g; g.present.fill(false); g.model[Garage]=model; g.present[Garage]=true;
    Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.z=g.Floor(x,y,from);
    g.SetActiveForTest(Garage);
    return g;
}
// The runway is as long as it has to be; what follows him comes along.
void Keep(Game& g)
{
    Pose& p=g.fleet[Garage]; double dx=0.,dy=0.;
    if(p.x>at::VX(200.)) dx=-400.;
    if(p.x<at::VX(-300.)) dx=400.;
    if(p.y>at::VY(60.)) dy=-60.;
    if(p.y<at::VY(-60.)) dy=60.;
    p.x+=dx; p.y+=dy;
    for(auto& t:g.wagens.train) { t.x+=dx; t.y+=dy; }
}

void Land(int model,const wagen::Row& w)
{
    const Model& m=ModelAt(model);
    const double top=m.drive.top*w.pace[0];
    Control gas,none,brake,turn,horn,jump; gas.go=1.; brake.brake=1.; turn.go=std::min(.6,14./top); turn.steer=1.;   // the bend: at 50 km/h, as Chassis.cpp measures it
    horn.horn=true; jump.jump=true; gas.boost=blok::Rit::Is(m,blok::Rit::Robot);      // that one walks, and with this button it runs
    double most=0.,t80=0.,stop=0.,high=0.;
    {
        Game g=Seat(model,at::VX(-250.),at::VY(0.),0.);
        for(int i=0;i<60*22;i++) { g.Step(gas,Dt); Keep(g); most=std::max(most,g.Player().speed); if(t80==0. && g.Player().speed>.8*top) t80=i*Dt; high=std::max(high,g.Player().z-Ground); }
        need(Sound(g),"numbers");
        need(most>.80*top && most<1.45*top,"top speed",most,top);
        need(t80>0. && t80<(w.sail>0. || w.coast<1.?9.:6.5),"0 to 80%",t80);
        need(w.hops>0.?high>.5 && high<4.5:high<.6,"stays where it belongs",high);
        for(int i=0;i<60*20 && std::abs(g.Player().speed)>.3;i++) { const double v=g.Player().speed; g.Step(brake,Dt); Keep(g); stop+=std::max(0.,v)*Dt; if(g.Player().speed<.3) break; }
        need(stop<m.drive.top*1.6,"stops",stop);
    }
    double round=0.,slip=0.,lean=0.;
    {
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.);
        for(int i=0;i<60*3;i++) { g.Step(turn,Dt); Keep(g); }
        double yaw=g.Player().yaw,all=0.,way=0.;
        for(int i=0;i<60*4;i++) { const Pose was=g.Player(); g.Step(turn,Dt); way+=std::hypot(g.Player().x-was.x,g.Player().y-was.y); all+=Wrap(g.Player().yaw-yaw); yaw=g.Player().yaw; slip=std::max(slip,std::abs(g.motion.slip)); lean=std::max(lean,std::abs(g.wagens.lean)); Keep(g); }
        round=way/std::max(1e-3,std::abs(all));
        need(all>0. && round<(m.length>7.?26.:19.),"turns",all,round);
        need(w.leans<=0. || lean>.35*w.leans,"leans over",lean,w.leans);
        need(Sound(g),"numbers in a bend");
        for(int i=0;i<60*2;i++) { g.Step(none,Dt); Keep(g); }
    }
    // Backwards, out of a corner.
    { Game g=Seat(model,at::VX(0.),at::VY(0.),0.); for(int i=0;i<60*3;i++) g.Step(brake,Dt); need(g.Player().speed<-1.5,"goes back",g.Player().speed); }
    // Off the road, and up a hill.
    double grass=0.;
    { Game g=Seat(model,-1150.,-440.,0.); g.paved=[](double,double,double) { return false; }; for(int i=0;i<60*8;i++) { g.Step(gas,Dt); grass=std::max(grass,g.Player().speed); } need(grass>.35*m.drive.top,"over grass",grass); need(Sound(g),"numbers on grass"); }
    // The button of the horn, standing still and on the move, ten times over; and the jump, with a turn over in the air.
    double up=0.;
    {
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.);
        for(int k=0;k<10;k++) { g.Step(k%3?horn:Control{.go=1.,.horn=true},Dt); for(int i=0;i<30+20*k;i++) { g.Step(k>3?gas:none,Dt); Keep(g); up=std::max(up,g.Player().z-Ground); } }
        need(g.wagens.count>0 || g.blokken.rit.gevouwen>2,"has a trick",g.wagens.count);      // or it folds into the other one
        need(up<14.,"comes down again",up);
        need(Sound(g),"numbers of the trick");
        for(int k=0;k<4;k++) { g.Step(jump,Dt); for(int i=0;i<12;i++) { g.Step(gas,Dt); Keep(g); } g.Step(jump,Dt); for(int i=0;i<90;i++) { g.Step(none,Dt); Keep(g); } }
        for(int i=0;i<60*6;i++) { g.Step(none,Dt); Keep(g); }
        need(!g.airborne,"lies down in the end",g.Player().z);
    }
    std::printf("%-14s land   top %5.1f (%3.0f%%)  0-80%% %4.1f s  stops in %5.1f m  bend %4.1f m  slip %.2f  lean %.2f  grass %4.1f  trick %4.1f m up\n",m.id,most,100.*most/m.drive.top,t80,stop,round,slip,lean,grass,up);
    std::fflush(stdout);
}

// Into the sea and out of it again: it neither stops nor is fetched.
void Amphibious(int model)
{
    const Model& m=ModelAt(model);
    Control gas; gas.go=1.;
    // The wide beach in the west: from the sand straight into the sea, half a minute round, and back onto the land.
    Game g=Seat(model,BeachX+20.,BeachY+60.,Tau*.5);
    int wet=-1; double out=0.;
    for(int i=0;i<60*22 && wet<0;i++) { g.Step(gas,Dt); if(g.Sailing()) wet=i; }
    need(wet>=0,"floats",g.Player().x,g.Player().z);
    for(int i=0;i<60*6;i++) { g.Step(gas,Dt); out=std::max(out,g.Player().speed); }
    need(g.Sailing() && out>.45*m.drive.top,"sails on",out,m.drive.top);
    for(int i=0;i<60*20;i++) { Control c=gas; c.steer=std::clamp(Wrap(0.-g.Player().yaw)*2.,-1.,1.); g.Step(c,Dt); if(g.Driving() && g.Player().x>BeachX) break; }
    need(g.Driving(),"comes ashore",g.Player().x,g.Player().y,g.Player().z);
    need(Sound(g),"numbers at sea");
    std::printf("%-14s sea    after %.1f s, %4.1f m/s on the water\n",m.id,wet*Dt,out);
}

void Water(int model,const wagen::Row& w)
{
    const Model& m=ModelAt(model);
    const Sailing s=Boat(m.id);
    need(s.top>.8*m.drive.top*(w.sail>0.?.55:1.) && s.top<1.5*m.drive.top,"top speed",s.top);
    need(s.quick<9.,"gets going",s.quick);
    need(s.brakeTime<9.,"stops",s.brakeTime,s.brake);
    need(s.circle<60.,"turns",s.circle);
    need(s.back<-1.,"goes back",s.back);
    Game g=Seated(m.id,Open()); Control gas,horn; gas.go=1.; horn.horn=true; horn.go=1.;
    double high=0.;
    for(int k=0;k<9;k++) { g.Step(horn,Dt); for(int i=0;i<60*2;i++) { g.Step(gas,Dt); high=std::max(high,g.Player().z); } }
    need(Sound(g) && g.wagens.count>0,"trick",g.wagens.count);
    need(high<9.,"stays low enough",high);
    if(w.deed.calls) {
        need(g.wagens.wagons==w.deed.calls,"the little ones",g.wagens.wagons);
        for(int i=0;i<60*12;i++) { Control c=gas; c.steer=std::sin(i*.01); g.Step(c,Dt); }
        double far=0.; const Pose& p=g.Player();
        for(int i=0;i<g.wagens.wagons;i++) { const auto& t=g.wagens.train[size_t(i)]; far=std::max(far,std::hypot(t.x-p.x,t.y-p.y)); }
        need(far<45.,"they keep up",far);
    }
    if(w.gait==wagen::Gait::Foils) { double mean=0.; for(int i=0;i<60*12;i++) g.Step(gas,Dt); for(int i=0;i<60*4;i++) { g.Step(gas,Dt); mean+=g.Player().z/240.; } need(mean>.8,"flies above the water",mean); std::printf("%-14s foils  %.2f m above the water\n",m.id,mean); }
    std::printf("%-14s water  top %5.1f  90%% in %4.1f s  brakes %4.1f m  circle %5.1f m  lean %+.2f  back %.1f\n",m.id,s.top,s.quick,s.brake,s.circle,s.lean,s.back);
    std::fflush(stdout);
}

void Air(int model,const wagen::Row& w)
{
    const Model& m=ModelAt(model);
    if(m.kind==Kind::Plane) {
        const Flying f=Plane(m.id);
        need(f.top>.85*m.drive.top && f.top<1.25*m.drive.top,"top speed",f.top);
        need(f.run<260.,"off the ground",f.run);
        need(f.climb>5.,"climbs",f.climb);
        need(f.landTime<45.,"lands by itself",f.landTime,f.land);
        need(f.turn>.25,"turns",f.turn);
        std::printf("%-14s air    top %5.1f  off after %5.1f m  climbs %4.1f  turns %.2f rad/s  lands in %4.1f s, %4.0f m\n",m.id,f.top,f.run,f.climb,f.turn,f.landTime,f.land);
        Game g=Seated(m.id,{-1500.,3900.,240.,0.}); g.fleet[Garage].speed=m.drive.top*.8; g.airborne=true;
        Control gas,horn; gas.go=1.; horn.go=1.; horn.horn=true;
        for(int i=0;i<60*4;i++) g.Step(gas,Dt);
        const double z=g.Player().z,v=g.Player().speed; double most=0.; bool looped=false;
        g.Step(horn,Dt);
        for(int i=0;i<60*7;i++) { g.Step(gas,Dt); most=std::max(most,g.Player().z-z); looped|=g.wagens.loop>3.; }
        if(w.deed.loop) { need(looped && g.wagens.loop<0.,"loops the loop",g.wagens.loop); need(most>14. && most<70.,"as high as a tower",most); need(std::abs(g.Player().z-z)<22. && std::abs(g.Player().speed-v)<12.,"and comes out as it went in",g.Player().z-z,g.Player().speed-v); std::printf("%-14s loop   %.1f m high\n",m.id,most); }
        if(w.deed.lifts>0.) need(most>8.,"is lifted",most);
        need(Sound(g),"numbers in the air");
        // Beside a hill: a looping never ends in the ground.
        if(w.deed.loop) { Game h=Seated(m.id,{at::VX(-140.),at::VY(0.),Ground,0.}); for(int i=0;i<60*20 && !h.airborne;i++) h.Step(gas,Dt); for(int k=0;k<6;k++) { h.Step(horn,Dt); double low=1e9; for(int i=0;i<60*4;i++) { h.Step(gas,Dt); low=std::min(low,h.Player().z-h.Floor(h.Player().x,h.Player().y,h.Player().z)); } need(low>-.3,"stays above the ground",low); } }
    } else {
        const Hovering h=Heli(m.id);
        need(h.top>.8*m.drive.top,"top speed",h.top);
        need(h.stopTime<12.,"stops",h.stopTime,h.stop);
        need(h.climb>3. && h.sink<-3.,"up and down",h.climb,h.sink);
        std::printf("%-14s air    top %5.1f  90%% in %4.1f s  stops in %4.1f s, %4.0f m  climbs %4.1f  sinks %5.1f  turns %.2f rad/s  leans %.2f\n",m.id,h.top,h.quick,h.stopTime,h.stop,h.climb,h.sink,h.turn,h.lean);
        Game g=Seated(m.id,{at::VX(-140.),at::VY(0.),Ground,0.}); Control up,horn,none,down; up.up=1.; horn.horn=true; down.up=-1.;
        for(int i=0;i<60*4;i++) g.Step(up,Dt);
        need(g.airborne && g.Player().z>Ground+8.,"takes off",g.Player().z);
        for(int k=0;k<4;k++) { g.Step(horn,Dt); for(int i=0;i<150;i++) g.Step(none,Dt); }
        need(g.wagens.count>0 && Sound(g),"trick",g.wagens.count);
        for(int i=0;i<60*40 && g.airborne;i++) g.Step(down,Dt);
        need(!g.airborne,"lands",g.Player().z);
    }
    std::fflush(stdout);
}

// ---- What each was made for
void Special(int model,const wagen::Row& w)
{
    const Model& m=ModelAt(model);
    const auto is=[&](const char* id) { return !std::strcmp(m.id,id); };
    Control gas,none; gas.go=1.;
    if(is("Slee") || is("Bobslee")) {
        // Down the snow above the winter village without a hand on anything.
        double best=0.,bx=0.,by=0.,yaw=0.;
        for(int i=-20;i<=20;i++) for(int j=-20;j<=20;j++) {
            const double x=WinterX+i*24.,y=WinterY+j*24.; const double sx=Terrain(x+6.,y)-Terrain(x-6.,y),sy=Terrain(x,y+6.)-Terrain(x,y-6.),steep=std::hypot(sx,sy)/12.;
            if(Snowfield(x,y,Terrain(x,y))>.8 && steep>best && steep<.38) { best=steep; bx=x; by=y; yaw=std::atan2(-sy,-sx); }
        }
        Game g=Seat(model,bx,by,yaw); double fast=0.; const double z=g.Player().z;
        for(int i=0;i<60*10;i++) { g.Step(none,Dt); fast=std::max(fast,g.Player().speed); }
        need(fast>6. && g.Player().z<z-4.,"slides down by itself",fast,g.Player().z-z,best);
        std::printf("%-14s snow   slope %.2f: %.1f m/s by itself, %.0f m down in 10 s\n",m.id,best,fast,z-g.Player().z);
    }
    if(w.gait==wagen::Gait::Slides || w.gait==wagen::Gait::Tracks) {
        Game a=Seat(model,WinterX,WinterY+40.,0.); a.paved=[](double,double,double) { return false; };
        const double road=wagen::Holds(w,1.,true,0.,false),snow=wagen::Holds(w,.5,false,1.,false);
        need(snow>=road-.02 || w.gait==wagen::Gait::Tracks,"is at home in the snow",snow,road);
        need(wagen::Pace(w,false,1.)>=wagen::Pace(w,true,0.),"and faster there");
    }
    if(w.train) {
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.); double worst=0.,bent=0.;
        for(int i=0;i<60*14;i++) {
            Control c=gas; c.steer=std::sin(i*.012); g.Step(c,Dt); Keep(g);
            const Pose& p=g.Player(); double hx=p.x-std::cos(p.yaw)*w.hitch,hy=p.y-std::sin(p.yaw)*w.hitch,yaw=p.yaw;
            for(int k=0;k<g.wagens.wagons;k++) { const auto& t=g.wagens.train[size_t(k)]; worst=std::max(worst,std::abs(std::hypot(hx-t.x,hy-t.y)-w.span)); bent=std::max(bent,std::abs(Wrap(t.yaw-yaw))); hx=t.x-std::cos(t.yaw)*w.tail; hy=t.y-std::sin(t.yaw)*w.tail; yaw=t.yaw; if(i>60) { const double under=g.Floor(t.x,t.y,t.z+1.); need(std::abs(t.z-under)<.4,"on the road",t.z,under); }      // the road under it; the first second it still comes down from where it was put
            }
        }
        need(g.wagens.wagons==w.train,"wagons",g.wagens.wagons);
        need(worst<.05 && bent<1.36,"hang on their hooks",worst,bent);
        std::printf("%-14s train  %d wagons, hooks within %.3f m, bent at most %.2f rad\n",m.id,g.wagens.wagons,worst,bent);
        // They are as solid as they look: he cannot walk through them, and what stands where only they come falls over.
        wagen::Slab behind[wagen::MostWagons]; const int many=wagen::Behind(g,Garage,behind); need(many==w.train,"solid wagons",many);
        Game f=g; f.SetActiveForTest(Foot); int through=0;
        for(int i=0;i<many;i++) { const wagen::Slab& b=behind[i]; const double c=std::cos(b.yaw),s=std::sin(b.yaw),side=b.halfW+.6; Pose from; from.x=b.x-s*side; from.y=b.y+c*side; from.z=b.z; from.yaw=b.yaw; through+=!f.Hits(from,b.x-s*(b.halfW-.1),b.y+c*(b.halfW-.1),b.z,.28); }
        need(!through,"walks through its wagons",through);
        Game r=Seat(model,at::VX(0.),at::VY(0.),0.); Control bend; bend.go=.45; bend.steer=1.; std::vector<Pose> track;
        for(int i=0;i<60*24;i++) { r.Step(bend,Dt); r.fleet[Garage].speed=std::min(r.fleet[Garage].speed,6.); if(i>60*12) track.push_back(r.Player()); }
        wagen::Behind(r,Garage,behind); const wagen::Slab& last=behind[many-1]; const Pose& p=r.Player();
        // On the inside of the bend, just within the way of the last one, a second ahead of it.
        double mx=0.,my=0.; for(const Pose& q:track) { mx+=q.x/track.size(); my+=q.y/track.size(); }
        const double his=std::hypot(p.x-mx,p.y-my),its=std::hypot(last.x-mx,last.y-my),a=std::atan2(last.y-my,last.x-mx)+(Wrap(p.yaw-std::atan2(p.y-my,p.x-mx))>0.?1.:-1.)*(last.halfL+2.5)/std::max(3.,its),at=its-last.halfW+std::min(.45,.8*last.halfW);
        if(his-its>.95) {
            const int cone=r.AddProp(Toy::Cone,mx+at*std::cos(a),my+at*std::sin(a),0.,1.,-1,Terrain(mx+at*std::cos(a),my+at*std::sin(a)));
            double near=1.e9; int when=-1;
            for(int i=0;i<60*6 && when<0;i++) { r.Step(bend,Dt); r.fleet[Garage].speed=std::min(r.fleet[Garage].speed,6.); const Prop& t=r.props[size_t(cone)]; near=std::min(near,std::hypot(r.Player().x-t.hx,r.Player().y-t.hy)); if(t.moved) when=i; }
            need(when>=0,"its wagons push nothing over",his,its,near);
            std::printf("%-14s cuts in %.1f m, the last wagon knocks a cone over after %.1f s (he himself stayed %.1f m from it)\n",m.id,his-its,when*Dt,near);
        }
    }
    if(w.sail>0.) {
        // Round the compass in a breeze: slow against the wind and never still, fastest across it, and the boom always hangs away from it.
        double low=1e9,high=0.; int wrong=0;
        for(int k=0;k<12;k++) {
            Game g=m.kind==Kind::Boat?Seated(m.id,Pose{-1500.,3900.,Afloat,k*Tau/12.}):Seat(model,at::VX(0.),at::VY(0.),k*Tau/12.);
            g.weather.Set(Climate::Sunny,12.); g.weather.hold=1e9;
            for(int i=0;i<60*8;i++) { g.Step(gas,Dt); if(m.kind==Kind::Car) Keep(g); }
            low=std::min(low,g.wagens.pull); high=std::max(high,g.wagens.pull);
            const Breeze wind=g.Wind(4.); const double rel=Wrap(std::atan2(wind.y,wind.x)-g.Player().yaw);
            if(std::abs(std::sin(rel))>.3 && g.wagens.boom*rel<0.) ++wrong;
        }
        need(low>(w.sail>.9?.45:.8) && high>low+.1*w.sail,"feels the wind",low,high); need(wrong==0,"the boom is on the side away from the wind",wrong);
        std::printf("%-14s sail   from %.0f%% of its speed against the wind to %.0f%% across it\n",m.id,100.*low,100.*high);
    }
    if(w.deed.blows>0.) {
        // The wind behind it: a ball takes off, a duck slides away, a bale of straw does not care; and nothing at all in front of it.
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.); Control horn; horn.horn=true; for(int i=0;i<60;i++) g.Step(none,Dt);
        const double x=g.Player().x,y=g.Player().y,back=m.length*.5+2.5; const Toy kinds[]{Toy::Ball,Toy::Duck,Toy::Cone,Toy::Bale}; int toys[5]; double way[5];
        for(int k=0;k<4;k++) toys[k]=g.AddProp(kinds[k],x-back-(k%2)*1.6,y+(k-1.5)*1.1);
        toys[4]=g.AddProp(Toy::Ball,x+back+1.,y);
        g.Step(none,Dt); g.Step(horn,Dt); int most=0; for(int i=0;i<60*5;i++) { g.Step(none,Dt); most=std::max(most,g.wagens.blown); }
        for(int k=0;k<5;k++) { const Prop& q=g.props[size_t(toys[k])]; way[k]=std::hypot(q.x-q.hx,q.y-q.hy); }
        need(way[0]>8. && way[1]>1.5,"blows away what is light",way[0],way[1],way[2]); need(way[3]<.1,"not what is heavy",way[3]); need(way[4]<.1,"and nothing in front",way[4]); need(g.wagens.blown==0 && Sound(g),"and stops",g.wagens.blown);
        std::printf("%-14s blows  ball %.1f m, duck %.1f, cone %.1f, bale %.1f; %d at once\n",m.id,way[0],way[1],way[2],way[3],most);
    }
    if(w.deed.tips!=0.) {
        // On two wheels: well over, for a good while, and back again; what stays on the ground stays there.
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.); Control horn; horn.horn=true; for(int i=0;i<60*3;i++) { g.Step(gas,Dt); Keep(g); }
        g.Step(horn,Dt); double most=0.,over=0.; for(int i=0;i<60*6;i++) { g.Step(gas,Dt); Keep(g); const auto t=g.wagens.Turned(w); most=std::max(most,std::abs(t.lean)); over+=std::abs(t.lean)>.3?Dt:0.; }
        const auto t=g.wagens.Turned(w); need(most>.35 && most<.75 && over>1.2,"goes on two wheels",most,over); need(std::abs(t.lean)<.12 && std::abs(t.rear)<.02,"and comes down",t.lean,t.rear);
        std::printf("%-14s tips   %.2f rad over, %.1f s on two wheels\n",m.id,most,over);
    }
    if(w.deed.lays>=0) {
        // What comes off it is real: it falls, lies still, stays where it fell, and he can drive into it. And there is no end to it.
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.); g.loads.Stock(g); Control horn; horn.horn=true; const size_t all=g.props.size();
        const auto out=[&] { int n=0; for(int i:g.loads.stock) n+=int(g.props[size_t(i)].kind)==w.deed.lays && !g.props[size_t(i)].gone; return n; };
        const auto press=[&] { g.Step(horn,Dt); for(int i=0;i<60*std::max(6.,w.deed.secs+1.);i++) { g.Step(none,Dt); Keep(g); } if(w.deed.keeps) { g.Step(horn,Dt); for(int i=0;i<60*5;i++) g.Step(none,Dt); } };
        press(); need(out()==w.deed.many,"lays",out(),w.deed.many);
        int still=0; double far=0.,high=-1e9; for(int i:g.loads.stock) { const Prop& t=g.props[size_t(i)]; if(t.gone) continue; still+=!t.awake && !t.moved && !t.laid; far=std::max(far,std::hypot(t.x-g.Player().x,t.y-g.Player().y)); high=std::max(high,t.z-Terrain(t.x,t.y)); }
        need(still==w.deed.many || w.deed.lays==int(Toy::Ball),"lies still",still); need(far<24.,"near by",far); need(high<1.6 && high>-.1,"on the ground",high);
        need(g.smashed==0,"nobody knocked it over",g.smashed);
        for(int k=0;k<16;k++) { for(int i=0;i<60*3;i++) { g.Step(gas,Dt); Keep(g); } for(int i=0;i<60*3;i++) { Control stop; stop.brake=std::abs(g.Player().speed)>1.?1.:0.; g.Step(stop,Dt); } press(); }
        need(g.props.size()==all && Sound(g),"makes nothing new",double(g.props.size()),double(all)); need(g.loads.laid==17*w.deed.many,"goes on for ever",g.loads.laid);
        // Backwards into the heap.
        const int was=g.smashed; Control back; back.brake=1.; for(int i=0;i<60*5;i++) g.Step(back,Dt);
        std::printf("%-14s lays   %d each time, %.1f m away at most, %d of them knocked over on the way back, all together %d\n",m.id,w.deed.many,far,g.smashed-was,g.loads.laid);
    }
    if(w.deed.draws>0.) {
        // The ray: what lies loose under it comes up, travels along as long as it shines, and falls when it goes out. What is heavy stays.
        Game g=Seat(model,-1150.,-440.,0.); const double x=g.Player().x,y=g.Player().y; Control climb,horn; climb.up=1.; horn.horn=true;
        std::vector<int> toys; const Toy kinds[]{Toy::Cone,Toy::Box,Toy::Football,Toy::Bale,Toy::Barrel,Toy::Duck};
        for(int k=0;k<6;k++) toys.push_back(g.AddProp(kinds[k],x+2.1*std::cos(k*Tau/6.),y+2.1*std::sin(k*Tau/6.)));
        const int heavy=g.AddProp(Toy::Wrecker,x,y+.2);
        for(int i=0;i<60*12 && g.Player().z<Terrain(x,y)+10.;i++) g.Step(climb,Dt);
        for(int i=0;i<60;i++) g.Step(none,Dt);
        const auto over=[&](const Prop& q) { return q.z-std::max(0.,g.Floor(q.x,q.y,q.z)); };
        const auto lifted=[&] { int n=0; for(int t:toys) n+=over(g.props[size_t(t)])>2.; return n; };
        need(lifted()==0,"nothing hangs before the press",lifted());
        g.Step(horn,Dt); for(int i=0;i<60*3;i++) g.Step(none,Dt);
        const int first=lifted(); need(first==6 && g.wagens.drawn==6,"the ray lifts what lies under it",first,g.wagens.drawn);
        need(g.props[size_t(heavy)].z<Terrain(x,y)+1.,"what is heavy stays",g.props[size_t(heavy)].z);
        for(int i=0;i<60*3;i++) g.Step(gas,Dt);
        const double way=std::hypot(g.Player().x-x,g.Player().y-y); const int along=lifted();
        double off=0.,hit=-1.e9; for(int t:toys) { const Prop& q=g.props[size_t(t)]; if(over(q)>2.) { off=std::max(off,std::hypot(q.x-g.Player().x,q.y-g.Player().y)); hit=std::max(hit,q.z-g.Player().z); } }
        need(along>=4 && way>12.,"and takes it along",along,way,off); need(hit<0.,"it stays under the belly",hit);
        for(int i=0;i<60*6;i++) g.Step(none,Dt);
        need(lifted()==0 && g.wagens.drawn==0,"and lets go",lifted()); need(Sound(g),"numbers of the ray");
        std::printf("%-14s ray    lifts %d of 6, takes %d along over %.0f m, at most %.1f m beside it\n",m.id,first,along,way,off);
    }
    if(w.deed.keeps) {
        Game g=Seat(model,at::VX(0.),at::VY(0.),0.); Control horn; horn.horn=true; g.Step(horn,Dt); for(int i=0;i<60*6;i++) g.Step(none,Dt);
        need(g.wagens.open>.99,"opens",g.wagens.open); for(int i=0;i<60*8;i++) { g.Step(gas,Dt); Keep(g); } need(g.wagens.open<.01,"folds itself when he drives",g.wagens.open);
    }
}

int main(int argc,char** argv)
{
    int lane=0,lanes=1; const char* only=nullptr;
    if(argc>1 && std::sscanf(argv[1],"%d/%d",&lane,&lanes)!=2) { only=argv[1]; lane=0; lanes=1; }
    const auto start=std::chrono::steady_clock::now();
    int rides=0;
    // The tall ones have a place of their own for the camera (the first and the last of that table as well: a lookup that forgets one is not seen otherwise).
    for(const char* tall:{"Badkuip","Badeend","Tuktuk","Kampeerbus","Treintje","Roadtrain","Mijntruck","Popcornwagen","Hotdogwagen","Monowiel","Hamsterbal","Pistenbully","Rupsauto","Maaidorser","Zwaan","Moerasboot","Sleepboot","Vikingschip"}) {
        const wagen::Lens* l=wagen::LensFor(tall); who=tall;
        need(l && l->back>4. && l->up>l->look && l->Down()>.12 && l->Down()<.24,"the camera sees over it",l?l->Down():0.);
    }
    for(int i=0;i<wagen::Count();i++) {
        const wagen::Row& w=wagen::At(i);
        if(only?std::strcmp(only,w.id)!=0:i%lanes!=lane) continue;
        who=w.id;
        const int model=FindModel(w.id);
        need(model>0 && ModelAt(std::max(0,model)).wagen==&w && ModelAt(std::max(0,model)).trick==Trick::Own,"stands in the table",model);
        if(model<=0) continue;
        rides++;
        const Kind kind=ModelAt(model).kind;
        if(kind==Kind::Car) Land(model,w); else if(kind==Kind::Boat) Water(model,w); else Air(model,w);
        if(w.floats) Amphibious(model);
        Special(model,w);
        // In and out again, wherever that is: he never gets stuck in it.
        Game g; g.Summon(model); need(g.active==Garage,"gets in"); Control use; use.use=true; for(int k=0;k<60;k++) g.Step({},Dt); g.Step(use,Dt); for(int k=0;k<60;k++) g.Step({},Dt); need(g.active==Foot,"gets out",g.active);
    }
    std::printf("%s  %d rides of round six in %.0f s\n",failed?"FAILED":"PASS",rides,std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
    return failed!=0;
}
