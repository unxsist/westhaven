// The toy box: putting down, snapping, taking back, saving; never locked in; the loop with a kart, a car and a bus at
// three frame rates; sixty dominoes; what it costs; and traffic with a wall across the road.
#include "IslandSim.h"
#include "IslandTraffic.h"
#include "IslandWay.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace island;
using build::Part;

#define CHECK(yes,...) do { if(!(yes)) { std::printf("FAIL  " __VA_ARGS__); std::printf("\n"); std::exit(1); } } while(0)

namespace
{
constexpr double FieldX=at::PX(-1000.),FieldY=at::PY(62.),Tau=6.283185307179586;
double Clock() { return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
struct Dice { uint32_t s=77; double operator()(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double(s>>8)/double(1u<<24); } };
std::unique_ptr<Game> World(double x=FieldX,double y=FieldY,double yaw=0.)
{
    auto g=std::make_unique<Game>();
    g->SetActiveForTest(Foot);
    Pose& p=g->fleet[Foot];
    p=Pose{}; p.x=x; p.y=y; p.z=g->Floor(x,y,1000.); p.yaw=yaw;
    g->Step({},1./60.);
    return g;
}
int At(Part p) { for(int i=0;i<build::Offered;i++) if(build::Row[i]==p) return i; return 0; }
Control Pick(Part p) { Control c; c.make.pick=At(p); return c; }
// Points from above at a place.
Control Point(const Game& g,double x,double y,bool click=false)
{
    Control c;
    const Pose& p=g.Player();
    const double ex=p.x-6.,ey=p.y,ez=p.z+5.,z=g.Floor(x,y,p.z+3.),n=std::sqrt((x-ex)*(x-ex)+(y-ey)*(y-ey)+(z-ez)*(z-ez));
    c.make.aimed=true; c.make.eye[0]=ex; c.make.eye[1]=ey; c.make.eye[2]=ez;
    c.make.line[0]=(x-ex)/n; c.make.line[1]=(y-ey)/n; c.make.line[2]=(z-ez)/n;
    c.make.place=click;
    return c;
}
void Open(Game& g) { if(!g.toybox.open) { Control c; c.build=true; g.Step(c,1./60.); } }
int Count(const Game& g,Part part) { int n=0; for(const build::Piece& p:g.toybox.pieces) n+=p.part==part; return n; }

void Placing()
{
    auto g=World();
    Open(*g);
    CHECK(g->toybox.open,"B opens the box");
    g->Step(Pick(Part::Domino),1./60.);
    CHECK(g->toybox.Chosen()==Part::Domino && g->toybox.ghost.shown && g->toybox.ghost.fits,"the example stands in front of him");
    // Click, click, click with a mouse that does not move.
    for(int k=0;k<12;k++) { g->Step(Point(*g,FieldX+4.,FieldY,true),1./60.); for(int s=0;s<6;s++) g->Step(Point(*g,FieldX+4.,FieldY),1./60.); }
    CHECK(Count(*g,Part::Domino)==12,"twelve clicks are twelve dominoes, not %d",Count(*g,Part::Domino));
    for(size_t k=1;k<g->toybox.pieces.size();k++) {
        const auto &a=g->toybox.pieces[k-1],&b=g->toybox.pieces[k];
        CHECK(std::abs(std::hypot(a.x-b.x,a.y-b.y)-1.02)<.01,"dominoes stand a step apart: %.2f",std::hypot(a.x-b.x,a.y-b.y));
    }
    // Back one by one, and no further than nothing.
    for(int k=0;k<14;k++) { Control c; c.make.undo=true; g->Step(c,1./60.); g->Step({},1./60.); }
    CHECK(g->toybox.pieces.empty() && g->toybox.loose==0,"undo takes everything back");
    // A crate on a crate on a crate.
    g->Step(Pick(Part::Crate),1./60.);
    for(int k=0;k<4;k++) { g->Step(Point(*g,FieldX+4.,FieldY),1./60.); g->Step(Point(*g,FieldX+4.,FieldY,true),1./60.); }
    CHECK(Count(*g,Part::Crate)==4,"four crates, not %d",Count(*g,Part::Crate));
    double top=0.;
    for(const auto& p:g->toybox.pieces) top=std::max(top,p.z);
    CHECK(std::abs(top-Ground-3.)<.05,"four crates are a tower: the last one stands at %.2f",top-Ground);
    // While he walks with the button held a row grows behind him.
    g->Step(Pick(Part::Domino),1./60.);
    const int before=Count(*g,Part::Domino);
    Control walk; walk.go=.6; walk.viewYaw=Tau*.25; walk.make.hold=true;
    Control first=walk; first.make.place=true;
    g->Step(first,1./60.);
    for(int s=0;s<60*8;s++) g->Step(walk,1./60.);
    const int row=Count(*g,Part::Domino)-before;
    CHECK(row>12,"a row grows behind him while he walks: %d",row);
    CHECK(g->framing.aside>.6 && g->framing.pitch>.3 && g->framing.range>3.5,"and he sees it from beside and from above: %.2f aside, %.2f further down, %.1f m back",g->framing.aside,g->framing.pitch,g->framing.range);
    CHECK(g->toybox.open,"and the box is still open");
    Control shut; shut.build=true; g->Step(shut,1./60.);
    CHECK(!g->toybox.open && !g->toybox.ghost.shown,"B closes it");
    // Hold the button that clears all.
    Open(*g);
    for(int s=0;s<100;s++) { Control c; c.make.clear=s/60.; g->Step(c,1./60.); }
    CHECK(g->toybox.pieces.empty() && g->toybox.loose==0 && !g->toybox.Solids(),"everything is cleared");
    std::printf("PASS  build: click, stack, a row of %d behind him while he walks, undo and clear\n",row);
}

void Snapping()
{
    auto g=World();
    Open(*g);
    g->Step(Pick(Part::Track),1./60.);
    const auto click=[&] { g->Step(Point(*g,FieldX+7.,FieldY,true),1./60.); g->Step(Point(*g,FieldX+7.,FieldY),1./60.); };
    click(); click();
    g->Step(Pick(Part::Bend),1./60.); g->Step(Point(*g,FieldX+7.,FieldY),1./60.);
    for(int k=0;k<4;k++) click();
    g->Step(Pick(Part::Ramp),1./60.); g->Step(Point(*g,FieldX+7.,FieldY),1./60.);
    click();
    const auto& all=g->toybox.pieces;
    if(all.size()!=7) { const auto& h=g->toybox.ghost; std::printf("   %d %s %.2f %.2f %.2f yaw %.2f shown %d fits %d snapped %d\n",int(all.size()),build::Name(h.part),h.x,h.y,h.z,h.yaw,h.shown,h.fits,h.snapped); for(const auto& p:all) std::printf("   %s %.2f %.2f %.2f %.2f rise %.2f\n",build::Name(p.part),p.x,p.y,p.z,p.yaw,p.rise); }
    CHECK(all.size()==7,"seven pieces of track, not %d",int(all.size()));
    // Drive along the middle of it: no step and no gap anywhere.
    double worst=0.,x=all[0].x-3.9*std::cos(all[0].yaw),y=all[0].y-3.9*std::sin(all[0].yaw),yaw=all[0].yaw,z=g->Floor(x,y,Ground+.5),far=0.;
    for(int s=0;s<5900;s++) {
        x+=.01*std::cos(yaw); y+=.01*std::sin(yaw); far+=.01;
        if(far>15.9 && far<15.9+4.*12.*Tau/8.) yaw+=.01/12.*(all[2].yaw>all[1].yaw?1.:-1.);
        CHECK(g->toybox.On(x,y),"a gap in the track after %.2f m",far);
        const double now=g->Floor(x,y,z+.2);
        worst=std::max(worst,std::abs(now-z)); z=now;
    }
    CHECK(worst<.06,"a step of %.3f m in the track",worst);
    const double turned=std::abs(Wrap(all[5].yaw-all[1].yaw));
    CHECK(turned>2.7 && turned<3.2,"four bends are half a circle: %.2f",turned);
    // The turn button bends the other way.
    g->toybox.Undo(*g);
    g->Step(Pick(Part::Bend),1./60.); g->Step(Point(*g,FieldX+7.,FieldY),1./60.);
    const double one=g->toybox.ghost.yaw;
    Control turn=Point(*g,FieldX+7.,FieldY); turn.make.turn=true; g->Step(turn,1./60.);
    CHECK(g->toybox.ghost.snapped && std::abs(Wrap(g->toybox.ghost.yaw-one))>.5,"one press of the button and the bend goes the other way");
    std::printf("PASS  build: track clicks together, %.0f mm at the worst seam, bends go either way\n",worst*1000.);
}

void Saving()
{
    Dice dice;
    auto g=World();
    for(int k=0;k<170;k++) {
        const Part part=Part(k%build::Parts);
        if(part==Part::Tower || part==Part::Wall || part==Part::Pins) { if(k>60) continue; }
        g->toybox.Add(*g,part,FieldX+dice(-300.,300.),FieldY+dice(-60.,60.),Ground,dice(-3.,3.),part==Part::Track?.4:0.,k%7);
    }
    while(g->toybox.pieces.size()<200) g->toybox.Add(*g,Part::Crate,FieldX+dice(-300.,300.),FieldY+dice(-60.,60.),Ground,0.);
    const std::string text=g->toybox.Text();
    auto h=World();
    h->toybox.Read(*h,text);
    CHECK(h->toybox.pieces.size()==200 && h->toybox.Text()==text,"200 pieces come back the same: %d",int(h->toybox.pieces.size()));
    CHECK(h->toybox.loose==g->toybox.loose && h->toybox.Solids(),"with all their toys");
    for(int s=0;s<30;s++) h->Step({},1./60.);
    // And after a new session too.
    h->Restart();
    for(int s=0;s<30;s++) h->Step({},1./60.);
    CHECK(h->toybox.Text()==text,"a new session keeps them");
    int bodies=0;
    for(const Prop& p:h->props) if(p.mine && !p.gone) { CHECK(p.body>=0 && h->bodies.bodies[size_t(p.body)].tag==body::Tag::Toy,"a toy without a body"); ++bodies; }
    CHECK(bodies==h->toybox.loose,"%d bodies for %d toys",bodies,h->toybox.loose);
    // Damage of every kind: never more than it can hold, never out of the world, and never a crash.
    int most=0;
    for(int k=0;k<400;k++) {
        std::string bad=text.substr(0,size_t(dice(0.,double(text.size()))));
        const int hits=int(dice(1.,40.));
        for(int i=0;i<hits && !bad.empty();i++) {
            const size_t at=size_t(dice(0.,double(bad.size())-.5));
            const int what=int(dice(0.,5.));
            if(what==0) bad[at]=char(int(dice(1.,255.)));
            else if(what==1) bad.insert(at,"999999999999999999");
            else if(what==2) bad.erase(at,size_t(dice(1.,9.)));
            else if(what==3) bad.insert(at,";;,,--");
            else bad[at]='-';
        }
        auto b=World();
        b->toybox.Read(*b,bad);
        most=std::max(most,int(b->toybox.pieces.size()));
        for(const auto& p:b->toybox.pieces) CHECK(std::abs(p.x)<=4800. && std::abs(p.y)<=4800. && p.z>-71. && p.z<901. && std::isfinite(p.yaw),"a piece outside the world");
        for(int s=0;s<3;s++) b->Step({},1./60.);
    }
    for(const char* odd:{"","nonsense","0","0,0,0,0,0,0,0","99,0,0,0,0,0,0;","0,0,nan,inf,0,0,0;","-1,0,0,0,0,0,0;",";;;;;;","0,0,99999999999999999999,0,0,0,0;"}) {
        auto b=World(); b->toybox.Read(*b,odd);
        CHECK(b->toybox.pieces.empty(),"nothing in \"%s\"",odd);
    }
    std::string many;
    for(int k=0;k<3000;k++) many+="3,0,"+std::to_string(-1000000+k*900)+",62000,3000,0,0;";
    auto b=World(); b->toybox.Read(*b,many);
    CHECK(int(b->toybox.pieces.size())<=build::Most,"no more than the box can hold");
    std::printf("PASS  build: 200 pieces in %d bytes come back the same, 400 damaged saves are harmless (most %d)\n",int(text.size()),most);
}

// What he built on the island as it was stands on the new land: dry, on the ground, off the roads, and what clicked together still does.
void NewLand()
{
    const double places[][2]={{-1000.,62.},{40.,-1500.},{-3300.,-2300.},{1900.,1900.},{-2500.,1500.},{800.,-1100.},{3300.,-600.},{-3500.,300.},{300.,1600.},{1500.,-1900.}};
    int moved=0,same=0;
    for(const auto& at:places) {
        const double x=at[0],y=at[1],old=Former(x,y); if(old<.5) continue;
        auto g=World(); auto& box=g->toybox;
        box.Add(*g,Part::Track,x,y,old,0.,0.); box.Add(*g,Part::Track,x+build::TrackLong,y,old,0.,0.); box.Add(*g,Part::Ramp,x-build::TrackLong,y,old,0.,0.);
        box.Add(*g,Part::Crate,x+30.,y,Former(x+30.,y),0.); box.Add(*g,Part::Crate,x+30.,y,Former(x+30.,y)+1.,0.); box.Add(*g,Part::Domino,x+40.,y+9.,Former(x+40.,y+9.),0.);
        double hang=0.; for(const auto& q:box.pieces) hang=std::max(hang,q.z-Former(q.x,q.y));
        const std::string text=box.Text();
        auto h=World(); h->toybox.Read(*h,text,true);
        const auto& p=h->toybox.pieces;
        CHECK(p.size()==6,"six pieces come along: %d",int(p.size()));
        CHECK(std::abs(p[1].x-p[0].x-build::TrackLong)<.002 && std::abs(p[1].y-p[0].y)<.002 && std::abs(p[1].z-p[0].z)<.002 && std::abs(p[2].z-p[0].z)<.002,"the track stays clicked together");
        CHECK(std::abs(p[4].z-p[3].z-1.)<.01,"the crate stays on the crate");
        for(size_t k=0;k<p.size();k++) {
            const double land=Terrain(p[k].x,p[k].y),up=p[k].z-land-(k==4?1.:0.);
            CHECK(land>.3 && up>-.06 && up<1.6+hang,"piece %d of (%.0f,%.0f) stands %.2f over the ground at %.1f",int(k),x,y,up,land);
        }
        (std::hypot(p[0].x-x,p[0].y-y)>.1?moved:same)++;
        const std::string now=h->toybox.Text();
        auto i=World(); i->toybox.Read(*i,now);
        CHECK(i->toybox.Text()==now,"and the next time it stays there");
        for(int s=0;s<120;s++) h->Step({},1./60.);
        CHECK(h->toybox.pieces.size()==6,"nothing got lost");
    }
    std::printf("PASS  build: from the old island to the new: %d stand where they stood, %d a little beside it\n",same,moved);
}

// Sixty dominoes in a winding row: he pushes the first.
void Dominoes()
{
    auto g=World(FieldX-34.,FieldY);
    Open(*g);
    double x=FieldX-30.,y=FieldY,yaw=0.;
    for(int k=0;k<60;k++) {
        g->toybox.Add(*g,Part::Domino,x,y,g->Floor(x,y,100.),yaw,0.,k);
        yaw+=.16*std::sin(k*.35); x+=1.02*std::cos(yaw); y+=1.02*std::sin(yaw);
    }
    Control shut; shut.build=true; g->Step(shut,1./60.);
    for(int s=0;s<60;s++) g->Step({},1./60.);
    int down=0;
    for(const Prop& p:g->props) down+=p.mine && p.moved;
    CHECK(down==0,"they stand until he comes: %d down",down);
    Control run; run.go=1.; run.viewYaw=0.;
    int said=0; double time=0.;
    for(int s=0;s<60*22;s++) { g->Step(s<110?run:Control{},1./60.); if(g->toast==Toast::Smash) said=std::max(said,g->toastValue); int n=0; for(const Prop& p:g->props) n+=p.mine && p.moved; if(n<60) time=s/60.; }
    down=0;
    for(const Prop& p:g->props) down+=p.mine && p.moved;
    CHECK(down==60,"all sixty fall: %d",down);
    CHECK(said==60,"and he is told how many: %d",said);
    Open(*g);
    Control up; up.make.upright=true; g->Step(up,1./60.);
    down=0;
    for(const Prop& p:g->props) if(p.mine) down+=p.moved || std::abs(p.x-p.hx)>.01;
    CHECK(down==0,"one button and they all stand again: %d do not",down);
    std::printf("PASS  build: 60 dominoes fall in %.1f s, he hears \"60\", one button and they stand\n",time);
}

int Sit(Game& g,const char* id,double x,double y,double yaw,double speed)
{
    const int m=FindModel(id);
    CHECK(m>=0,"no %s",id);
    g.Summon(m);
    Pose& p=g.fleet[g.active];
    p=Pose{}; p.x=x; p.y=y; p.z=g.Floor(x,y,100.); p.yaw=yaw; p.speed=speed;
    g.motion=Motion{};
    g.airborne=false;
    return m;
}
void Loops()
{
    for(const char* id:{"Kart","Sport","Bus"}) for(int rate:{30,60,144}) for(double speed:{6.,12.,18.,26.,40.}) for(int back=0;back<2;back++) {
        auto g=World();
        g->toybox.Add(*g,Part::Loop,FieldX,FieldY,Ground,0.);
        const double way=back?-1.:1.;
        // A little beside the middle and a little askew: a child drives it.
        Sit(*g,id,FieldX-way*24.,FieldY+way*(2.5+(speed>20.?.7:-.9)),(back?Tau*.5:0.)+.06,speed);
        Control c; c.go=speed>7.?1.:0.;
        double high=0.,turn=0.; int loops=0; bool inside=false; double least=1e9,out=0.;
        for(int s=0;s<rate*12;s++) {
            if(speed<7.) c.go=!g->toybox.round.turned && !out && g->Player().speed<speed?.3:0.;
            g->Step(c,1./rate);
            const Pose& p=g->Player();
            CHECK(std::isfinite(p.x) && std::isfinite(p.z) && std::isfinite(p.speed) && p.z<Ground+20. && p.z>Ground-1.,"%s at %d: thrown out of the world",id,rate);
            high=std::max(high,p.z-Ground); inside|=g->toybox.round.piece>=0; turn=std::max(turn,g->toybox.round.top);
            loops=g->toybox.loops;
            if(inside && g->toybox.round.piece<0) { least=std::min(least,std::abs(p.y-FieldY)); out=std::max(out,way*(p.x-FieldX)); if(loops && out>30.) break; }
        }
        if(speed>7.) CHECK(loops==1 && high>14.,"%s with %.0f m/s at %d pictures a second goes round: loops %d, %.1f m high",id,speed,rate,loops,high);
        else CHECK(loops==0 && high<9. && g->toybox.round.piece<0,"%s with %.0f m/s at %d rolls back: loops %d, %.1f m high",id,speed,rate,loops,high);
    }
    // Without the gas it is honest energy: 5 g r.
    double need=0.;
    for(double speed=15.;speed<30.;speed+=.5) {
        auto g=World();
        g->toybox.Add(*g,Part::Loop,FieldX,FieldY,Ground,0.);
        Sit(*g,"Kart",FieldX-1.,FieldY+2.5,0.,speed);
        for(int s=0;s<60*8 && !g->toybox.loops;s++) g->Step({},1./60.);
        if(g->toybox.loops) { need=speed; break; }
    }
    CHECK(need>18. && need<26.,"rolling without gas he needs %.1f m/s",need);
    std::printf("PASS  build: kart, car and bus go round the loop both ways at 30, 60 and 144; slow ones roll back; without gas it takes %.1f m/s\n",need);
}

void Ramps1()
{
    for(const char* id:{"Kart","Sport","Bus"}) for(int rate:{30,60,144}) {
        double far[2]={0.,0.};
        for(int big=0;big<2;big++) {
            auto g=World();
            g->toybox.Add(*g,big?Part::High:Part::Ramp,FieldX,FieldY,Ground,0.);
            Sit(*g,id,FieldX-45.,FieldY+.3,0.,18.);
            Control c; c.go=1.;
            double high=0.,up=0.,left=0.; bool air=false;
            for(int s=0;s<rate*7;s++) {
                g->Step(c,1./rate);
                const Pose& p=g->Player();
                high=std::max(high,p.z-Ground);
                if(g->airborne && !air && p.x>FieldX) { air=true; left=p.x; }
                if(air && !g->airborne && far[big]==0.) far[big]=p.x-left;
                up=std::max(up,p.x);
            }
            CHECK(air && high>(big?5.:1.6) && far[big]>(big?18.:6.),"%s at %d: the %s ramp throws it %.1f m far, %.1f high",id,rate,big?"big":"small",far[big],high);
        }
        static double first[2]; if(rate==30) { first[0]=far[0]; first[1]=far[1]; }
        for(int b=0;b<2;b++) CHECK(std::abs(far[b]-first[b])<4.5,"%s: the same jump at %d as at 30: %.1f and %.1f",id,rate,far[b],first[b]);
        if(rate==60) std::printf("      %s: small ramp %.1f m, big ramp %.1f m\n",id,far[0],far[1]);
    }
    std::printf("PASS  build: ramps throw kart, car and bus, the same at every frame rate\n");
}

// Built over him, over his car, all around him: he always gets out.
void Never()
{
    Dice dice;
    int refused=0,placed=0,walks=0,worst=0,nets=0;
    for(int k=0;k<220;k++) {
        auto g=World(FieldX+dice(-20.,20.),FieldY+dice(-8.,8.),dice(-3.,3.));
        const bool rides=k%3==2;
        if(rides) Sit(*g,k%2?"Kart":"Bus",g->Player().x,g->Player().y,dice(-3.,3.),0.);
        Open(*g);
        // Twelve things as close around him as the box allows.
        for(int n=0;n<12;n++) {
            g->Step(Pick(Part(int(dice(0.,double(build::Parts)-.01)))),1./60.);
            Control c=Point(*g,g->Player().x+dice(-5.,5.),g->Player().y+dice(-5.,5.),true);
            if(dice(0.,1.)>.5) { Control t=c; t.make.place=false; t.make.turn=true; g->Step(t,1./60.); }
            const size_t had=g->toybox.pieces.size();
            g->Step(c,1./60.);
            if(g->toybox.pieces.size()>had) ++placed; else ++refused;
            // Nothing that stands fast is put where he is.
            const Pose& p=g->Player();
            CHECK(!g->toybox.Solid(p.x,p.y,p.z,.25,1.6),"built over him");
        }
        Control shut; shut.build=true; g->Step(shut,1./60.);
        const Pose from=g->Player();
        double far=0.; int s=0;
        Pose mark=from,last2=from;
        bool back=false;
        double way=dice(-3.,3.);
        for(;s<60*40 && far<24.;s++) {
            Control c; c.go=1.;
            // On in one direction, and another one when that leads nowhere.
            if(s%150==0) { if(Distance(mark,g->Player())<4.) way=dice(-3.,3.); mark=g->Player(); }
            // A ride that gets no further goes back a bit and tries another way.
            if(rides) { c.steer=std::clamp(way,-1.,1.); if(s%150==0) back=!back && Distance(last2,g->Player())<4.; if(s%150==0) last2=g->Player(); if(back) { c.go=0.; c.brake=1.; } } else c.viewYaw=way;
            if(!rides && s%97==0) c.jump=true;
            g->Step(c,1./60.);
            far=std::max(far,Distance(from,g->Player()));
            if(std::getenv("TRACE") && k==std::atoi(std::getenv("TRACE")) && s%30==0) std::printf("%4.1f x %.1f y %.1f z %.2f yaw %.2f v %.1f air %d shoving %.2f nets %d go %.0f\n",s/60.,g->Player().x-from.x,g->Player().y-from.y,g->Player().z,g->Player().yaw,g->Player().speed,g->airborne,g->shoving,g->nets,c.go);
        }
        if(far<24.) for(const auto& q:g->toybox.pieces) std::printf("   %s %.1f %.1f (%.1f)\n",build::Name(q.part),q.x-from.x,q.y-from.y,q.yaw);
        CHECK(far>=24.,"shut in after building (round %d, %s): no further than %.1f m",k,rides?"a ride":"on foot",far);
        worst=std::max(worst,s); ++walks; nets+=g->nets;
    }
    std::printf("PASS  build: %d things put down around him (%d refused), he walks or drives away every time, at worst in %.0f s, lifted out %d times in %d\n",placed,refused,worst/60.,nets,walks);
}

void Cost()
{
    auto g=World();
    const double start=Clock();
    for(int s=0;s<600;s++) g->Step({},1./60.);
    const double bare=(Clock()-start)/600.;
    // 150 pieces around him: half of it track and ramps.
    Dice dice;
    for(int k=0;k<150;k++) {
        static const Part some[]={Part::Track,Part::Crate,Part::Bend,Part::Domino,Part::Ramp,Part::Barrel,Part::Loop,Part::Tower,Part::Domino,Part::Tyre};
        const Part part=k%10==7 && k>90?Part::Wall:some[k%10];
        g->toybox.Add(*g,part,FieldX+8.+(k%15)*17.,FieldY-70.+(k/15)*15.,Ground,0.);
    }
    for(int s=0;s<60;s++) g->Step({},1./60.);
    const double t0=Clock();
    for(int s=0;s<600;s++) g->Step({},1./60.);
    const double rest=(Clock()-t0)/600.;
    // And then everything comes down at once.
    const int toys=g->toybox.loose;
    for(const Prop& p:g->props) if(p.mine && !p.gone) { g->bodies.Wake(p.body); g->bodies.bodies[size_t(p.body)].v={dice(-3.,3.),dice(-3.,3.),dice(0.,4.)}; }
    double sum=0.,top=0.;
    for(int s=0;s<120;s++) { const double a=Clock(); g->Step({},1./60.); const double b=Clock()-a; sum+=b; top=std::max(top,b); }
    std::printf("PASS  build: a step costs %.0f us, with 150 pieces at rest %.0f us, with %d toys flying about %.0f us (worst %.0f)\n",bare,rest,toys,sum/120.,top);
    CHECK(rest-bare<120.,"150 pieces at rest cost %.0f us",rest-bare);
}

// He drives his bus into a tower of blocks: it flies, and the bus goes on.
void Smash()
{
    auto g=World();
    g->toybox.Add(*g,Part::Tower,FieldX+20.,FieldY,Ground,0.);
    g->toybox.Add(*g,Part::Wall,FieldX+26.,FieldY,Ground,0.);
    Sit(*g,"Bus",FieldX-25.,FieldY,0.,15.);
    Control c; c.go=1.;
    double slow=99.;
    for(int s=0;s<60*5;s++) { g->Step(c,1./60.); if(g->Player().x>FieldX+14. && g->Player().x<FieldX+40.) slow=std::min(slow,g->Player().speed); }
    int down=0,all=0;
    for(const Prop& p:g->props) if(p.mine) { ++all; down+=p.moved; }
    CHECK(down>all*3/4 && slow>8.,"the bus smashes it: %d of %d, and goes on with %.1f m/s",down,all,slow);
    std::printf("PASS  build: a bus sends %d of %d blocks flying and goes on with %.1f m/s\n",down,all,slow);
}

// On the beach, in the sea, on a roof: everywhere.
void Places()
{
    struct Where { const char* name; double x,y; } places[]={{"the garden",HomeX+14.,HomeY+6.},{"the stadium",PitchX-70.,50.},{"the field",FieldX,FieldY}};
    for(const Where& w:places) {
        auto g=World(w.x,w.y);
        Open(*g);
        for(Part part:{Part::Ramp,Part::Track,Part::Domino,Part::Crate,Part::Tower}) {
            g->Step(Pick(part),1./60.);
            const size_t had=g->toybox.pieces.size();
            for(int k=0;k<8 && g->toybox.pieces.size()==had;k++) g->Step(Point(*g,w.x+7.*std::cos(k*.8),w.y+7.*std::sin(k*.8),true),1./60.);
            CHECK(g->toybox.pieces.size()>had,"no %s at %s",build::Name(part),w.name);
        }
    }
    // Barrels float, and track on the water is a bridge for his kart.
    double sx=0.,sy=0.;
    for(double y=200.;y<900. && sx==0.;y+=10.) { bool deep=true; for(double d=-40.;d<=40.;d+=8.) deep&=Surface(-404.+d,y)<-2. && Surface(-404.,y+d)<-2.; if(deep) { sx=-404.; sy=y; } }
    CHECK(sx!=0.,"no sea found");
    auto g=World();
    const int barrel=g->toybox.Add(*g,Part::Barrel,sx+6.,sy+9.,0.,0.);
    for(int k=0;k<4;k++) g->toybox.Add(*g,Part::Track,sx+k*8.,sy,.35,0.);
    Sit(*g,"Kart",sx-2.,sy,0.,0.);
    Control c; c.go=.35;
    for(int s=0;s<60*2;s++) { g->Step(c,1./60.); CHECK(g->Player().z>.3,"the track on the water carries him: %.2f",g->Player().z); }
    for(int s=0;s<60*6;s++) g->Step({},1./60.);
    const Prop& b=g->props[size_t(g->toybox.pieces[size_t(barrel)].toys[0])];
    CHECK(b.z>-1.2 && b.z<.6,"a barrel floats: %.2f",b.z);
    // A boat stops against it and gets away again; from the water he climbs onto it.
    for(const char* id:{"Boat","Waverunner","Yacht"}) {
        Sit(*g,id,sx+12.,sy-30.,Tau*.25,9.);
        Pose& ship=g->fleet[g->active];
        for(int s=0;s<60*8;s++) { Control gas; gas.go=1.; g->Step(gas,1./60.); CHECK(ship.y<sy+1. || ship.x<sx-4.5 || ship.x>sx+28.5,"%s sails through the track: %.1f",id,ship.y-sy); }        // round the end of it is not through it
        const double there=ship.y;
        for(int s=0;s<60*8;s++) { Control away; away.brake=1.; g->Step(away,1./60.); }
        CHECK(ship.y<there-3.,"%s does not get away from the track: %.1f m",id,there-ship.y);
    }
    g->SetActiveForTest(Foot);
    Pose& he=g->fleet[Foot];
    he=Pose{}; he.x=sx+12.; he.y=sy-9.; he.z=-.9; g->swim=true;
    bool dry=false;
    for(int s=0;s<60*20 && !dry;s++) { Control swims; swims.go=1.; swims.viewYaw=Tau*.25; swims.jump=s%30==0; g->Step(swims,1./60.); dry=!g->swim && he.z>.3 && std::abs(he.y-sy)<3.; }
    CHECK(dry,"he does not get onto his track out of the water: %.1f %.2f",he.y-sy,he.z);
    std::printf("PASS  build: in the garden, by the stadium, in the field; track on the sea carries his kart, stops a boat and he climbs onto it; barrels float\n");
}

// What has work to do: the trampoline, the boost strip, the arch with its flags and the rockets. And stepping aside
// for a race, a goal and a landing; and a doorway that stays open.
// He builds on the railway: what stands fast is refused there, what is loose the train pushes aside, and it does not wait.
void Rails()
{
    auto g=World();
    const size_t which=0;
    // An open stretch on land, far from a station.
    double spot=0.;
    for(double s=0.;s<RailLength() && spot==0.;s+=50.) {
        bool open=true;
        for(double d=-300.;d<=200.;d+=20.) { const double at=std::fmod(s+d+RailLength(),RailLength()); const RailSpan* r=RailSpanAt(at); open&=!r || r->on==Footing::Land; }
        for(const Station& q:Stations()) open&=RailAhead(s-300.,q.at)>640.;
        if(open) spot=s;
    }
    CHECK(spot>0.,"a place for it along the railway");
    const RailPoint o=RailAt(spot);
    double took[2]={0.,0.}; int moved=0,toys=0,left=0;
    for(int with=0;with<2;with++) {
        g=World(o.x-25.*std::sin(o.yaw),o.y+25.*std::cos(o.yaw),o.yaw);
        for(Train& q:g->rail.trains) q.s=std::fmod(spot+RailLength()*.5+900.*double(&q-g->rail.trains.data()),RailLength());
        Train& one=g->rail.trains[which]; one.s=spot-260.; one.speed=25.; one.stop=-1; one.dwell=0.;
        if(with) {
            for(int k=0;k<6;k++) g->toybox.Add(*g,Part::Domino,o.x+k*1.1*std::cos(o.yaw),o.y+k*1.1*std::sin(o.yaw),o.z,o.yaw);
            const RailPoint w=RailAt(spot+14.),c=RailAt(spot+20.);
            g->toybox.Add(*g,Part::Wall,w.x,w.y,w.z,w.yaw); g->toybox.Add(*g,Part::Crate,c.x,c.y,c.z,c.yaw); g->toybox.Add(*g,Part::Giant,RailAt(spot+26.).x,RailAt(spot+26.).y,c.z,c.yaw);
        }
        for(int s=0;s<60*40 && took[with]==0.;s++) {
            g->Step({},1./60.);
            const double past=RailAhead(spot+30.,g->rail.trains[which].s);
            if(past>120. && past<600.) took[with]=s/60.;
        }
        const Pose& he=g->Player();
        CHECK(g->active==Foot && std::hypot(he.x-o.x,he.y-o.y)<40. && !g->airborne,"he was standing beside it and is now %.0f m away",std::hypot(he.x-o.x,he.y-o.y));
        for(int s=0;with && s<60*8;s++) g->Step({},1./60.);
        if(with) for(const auto& q:g->toybox.pieces) for(int k:q.toys) { const Prop& b=g->props[size_t(k)]; ++toys; moved+=std::hypot(b.x-q.x,b.y-q.y)>1.5; double at=0.,side=0.,zr=0.; left+=RailNear(b.x,b.y,1.2,at,side,zr); CHECK(std::isfinite(b.x) && b.z>o.z-6. && b.z<o.z+40.,"a toy that the train hit is at %.1f",b.z-o.z); }
    }
    CHECK(took[0]>0. && std::abs(took[1]-took[0])<.5,"the train passes as if nothing stood there: %.1f s and %.1f s",took[0],took[1]);
    CHECK(moved>toys*2/3,"and pushes it away: %d of %d",moved,toys);
    // A ramp is not for the rails, but beside them it is.
    int stood[2]={0,0};
    for(int beside=0;beside<2;beside++) {
        const double out=beside?16.:0.;
        g=World(o.x-(out+9.)*std::sin(o.yaw),o.y+(out+9.)*std::cos(o.yaw),o.yaw-Tau*.25);
        Open(*g);
        g->Step(Pick(Part::Ramp),1./60.);
        for(int s=0;s<12;s++) g->Step(Point(*g,o.x-out*std::sin(o.yaw),o.y+out*std::cos(o.yaw),s==8),1./60.);
        stood[beside]=Count(*g,Part::Ramp);
        if(!beside) CHECK(g->toybox.ghost.shown && !g->toybox.ghost.fits,"the example on the rails says that it fits");
    }
    CHECK(stood[0]==0 && stood[1]==1,"a ramp on the rails %d, beside them %d",stood[0],stood[1]);
    std::printf("PASS  build: the train goes through %d toys on the rails without waiting (%.1f s, without them %.1f s; %d pushed away, %d still lie between the rails), and nothing solid stands there\n",toys,took[1],took[0],moved,left);
}

void Works()
{
    {
        // On the trampoline he goes higher every time, and comes down on his feet.
        auto g=World();
        g->toybox.Add(*g,Part::Jump,FieldX+3.,FieldY,Ground,0.);
        double tops[5]={}; int hops=-1; double top=0.;
        for(int s=0;s<60*20 && hops<5;s++) {
            Control c; const Pose& p=g->Player();
            if(!g->airborne) { c.viewYaw=std::atan2(FieldY-p.y,FieldX+3.-p.x); c.go=std::hypot(FieldX+3.-p.x,FieldY-p.y)>.3?.6:0.; }
            g->Step(c,1./60.);
            top=std::max(top,g->Player().z-Ground);
            for(const auto& e:g->toybox.events) if(e.what==build::Did::Bounce) { if(hops>=0) tops[hops]=top; ++hops; top=0.; }
            g->toybox.events.clear();
        }
        CHECK(hops==5 && tops[0]>3. && tops[3]>tops[0]*1.3 && tops[4]<12.,"trampoline: %d jumps, %.1f %.1f %.1f %.1f %.1f m",hops,tops[0],tops[1],tops[2],tops[3],tops[4]);
        std::printf("      the trampoline throws him %.1f, %.1f, %.1f, %.1f and %.1f m high\n",tops[0],tops[1],tops[2],tops[3],tops[4]);
    }
    {
        // Over the strip through the arch, and the rockets beside it go up.
        auto g=World();
        Sit(*g,"Kart",FieldX,FieldY,0.,6.);
        g->toybox.Add(*g,Part::Boost,FieldX+14.,FieldY,Ground,0.);
        g->toybox.Add(*g,Part::Arch,FieldX+60.,FieldY,Ground,0.);
        g->toybox.Add(*g,Part::Rockets,FieldX+64.,FieldY+9.,Ground,0.);
        double before=0.,after=0.; int boosts=0,flags=0,rockets=0;
        for(int s=0;s<60*8;s++) {
            Control c; c.go=s<200?1.:0.;
            const double pace=g->Player().speed;
            g->Step(c,1./60.);
            for(const auto& e:g->toybox.events) { if(e.what==build::Did::Boost) { ++boosts; before=pace; after=g->Player().speed; } flags+=e.what==build::Did::Finish; rockets+=e.what==build::Did::Rocket; }
            g->toybox.events.clear();
        }
        CHECK(boosts==1 && after>before+5. && flags==1 && rockets==5,"boost %d times (%.1f to %.1f m/s), arch %d, rockets %d",boosts,before,after,flags,rockets);
        std::printf("      the strip: from %.1f to %.1f m/s; through the arch the flags wave and 5 rockets go up\n",before,after);
        // A row of dominoes that ends at the rockets lights them too.
        g=World();
        for(int i=0;i<10;i++) g->toybox.Add(*g,Part::Domino,FieldX+5.+i*1.02,FieldY,Ground,0.);
        g->toybox.Add(*g,Part::Rockets,FieldX+5.+10.6,FieldY,Ground,0.);
        for(int s=0;s<90;s++) g->Step({},1./60.);
        const Prop& first=g->props[size_t(g->toybox.pieces[0].toys[0])];
        g->bodies.Wake(first.body); g->bodies.bodies[size_t(first.body)].w={0.,2.5,0.};
        rockets=0;
        for(int s=0;s<60*12;s++) { g->Step({},1./60.); for(const auto& e:g->toybox.events) rockets+=e.what==build::Did::Rocket; g->toybox.events.clear(); }
        CHECK(rockets==5,"the last domino lights the rockets: %d",rockets);
    }
    {
        // A race line right through his loop, his ramp and his tower: they fade, and come back when it is over.
        auto g=World();
        auto& box=g->toybox;
        box.Add(*g,Part::Loop,FieldX+30.,FieldY,Ground,0.); box.Add(*g,Part::High,FieldX+30.,FieldY+30.,Ground,0.); box.Add(*g,Part::Tower,FieldX+30.,FieldY-20.,Ground,0.);
        const std::string saved=box.Text();
        for(int s=0;s<30;s++) g->Step({},1./60.);
        for(double y=-40.;y<=40.;y+=4.) box.needs.push_back({FieldX+30.,FieldY+y,Ground,9.});
        for(int s=0;s<90;s++) g->Step({},1./60.);
        for(const auto& q:box.pieces) { CHECK(q.aside && q.out>=1.,"%s stays in the race line",build::Name(q.part)); for(int t:q.toys) CHECK(g->props[size_t(t)].gone,"blocks stay in the race line"); }
        CHECK(!box.Solids() && !box.Solid(FieldX+35.5,FieldY+build::LoopLane,Ground,.5,1.6),"what stepped aside still stops him");
        CHECK(box.Text()==saved,"stepping aside changes the save");
        box.needs.clear();
        for(int s=0;s<90;s++) g->Step({},1./60.);
        for(const auto& q:box.pieces) CHECK(!q.aside && q.out<=0.,"%s does not come back after the race",build::Name(q.part));
        // Not while he stands there himself.
        Pose& me=g->fleet[Foot];
        box.needs.push_back({FieldX+30.,FieldY+30.,Ground,5.});
        for(int s=0;s<60;s++) g->Step({},1./60.);
        me.x=FieldX+30.; me.y=FieldY+30.; me.z=g->Floor(me.x,me.y,Ground+1.);
        box.needs.clear();
        for(int s=0;s<90;s++) g->Step({},1./60.);
        CHECK(box.pieces[1].aside,"the ramp comes back on top of him");
        me.x-=25.;
        for(int s=0;s<90;s++) g->Step({},1./60.);
        CHECK(!box.pieces[1].aside,"the ramp comes back once he has gone");
    }
    {
        // Everything upright while he stands in the middle of it: it waits for him to walk out.
        auto g=World();
        g->toybox.Add(*g,Part::Tower,FieldX+6.,FieldY,Ground,0.); g->toybox.Add(*g,Part::Wall,FieldX+9.,FieldY,Ground,0.);
        g->Step({},1./60.);
        for(const Prop& p:g->props) if(p.mine && !p.gone) { g->bodies.Wake(p.body); auto& b=g->bodies.bodies[size_t(p.body)]; b.v={p.x-FieldX-6.,p.y-FieldY+3.*(p.z-Ground),4.}; b.touched=true; }
        for(int s=0;s<60*8;s++) g->Step({},1./60.);
        Pose& me=g->fleet[Foot];
        me.x=FieldX+6.; me.y=FieldY; me.z=g->Floor(me.x,me.y,Ground+.5); me.yaw=0.;
        Open(*g);
        Control up; up.make.upright=true; g->Step(up,1./60.);
        for(const Prop& p:g->props) if(p.mine && !p.gone) CHECK(std::hypot(p.x-p.hx,p.y-p.hy)<.05,"not everything stands up again");
        Control shut; shut.build=true; g->Step(shut,1./60.);
        const Pose from=me;
        for(int s=0;s<60*6;s++) { Control c; c.go=1.; c.viewYaw=1.57; g->Step(c,1./60.); }
        CHECK(Distance(from,g->Player())>8. && std::abs(g->Player().z-Ground)<1.2,"he is stuck in a tower that stood up round him: %.1f m, %.1f high",Distance(from,g->Player()),g->Player().z-Ground);
        // And by themselves, once he has been away for a while.
        for(const Prop& p:g->props) if(p.mine && !p.gone) { g->bodies.Wake(p.body); auto& b=g->bodies.bodies[size_t(p.body)]; b.v={2.,1.,3.}; b.touched=true; }
        me.x=FieldX-150.; me.z=g->Floor(me.x,me.y,1000.);
        int s=0,down=1;
        for(;s<60*60 && down;s++) { g->Step({},1./60.); down=0; for(const Prop& p:g->props) down+=p.mine && !p.gone && (p.moved || p.awake || std::hypot(p.x-p.hx,p.y-p.hy)>.05); }
        CHECK(!down,"%d blocks still lie there after a minute",down);
        std::printf("      knocked over and left alone: everything stands again after %.0f s\n",s/60.);
    }
    {
        // The arrows on the ground go round a big ramp and a loop on the line, and are back when he takes them away.
        auto g=World();
        Atlas atlas;
        Guide guide; WayRibbon way;
        const auto look=[&](int& seen,int& inside) {
            for(int i=0;i<90;i++) { guide.To(FieldX+70.,FieldY,Ground,4.); guide.Step(atlas,*g,1./30.); way.Step(*g,guide,60.,2.,1./30.); }
            seen=inside=0;
            for(const auto& row:way.rows) if(row.alpha>.25) { ++seen; inside+=g->toybox.Solid(row.x,row.y,row.z,.2,1.6); }
        };
        int seen=0,inside=0,bare=0;
        look(bare,inside);
        g->toybox.Add(*g,Part::High,FieldX+22.,FieldY,Ground,Tau*.25);
        look(seen,inside);
        CHECK(bare>10 && seen>3 && !inside,"the arrows lead through his ramp: %d of %d rows in it (%d without it)",inside,seen,bare);
        g->toybox.Clear(*g);
        int again=0; look(again,inside);
        CHECK(again>=bare-2,"the arrows do not come back: %d rows, before %d",again,bare);
        std::printf("      the arrows: %d rows, %d with a big ramp across the line and none of them in it\n",bare,seen);
    }
    {
        // A house with a door of 1.4 m: no ramp, track or loop in it or right in front of it. Crates may, he pushes those away.
        auto g=World();
        for(double side:{-1.,1.}) g->walls.push_back({FieldX+8.,FieldY+side*(.7+3.),.2,3.,Ground+3.});
        g->Step({},1./60.);
        Open(*g);
        const auto tries=[&](Part part,double x,double y) {
            const size_t had=g->toybox.pieces.size();
            for(int turn=0;turn<2;turn++) {
                g->Step(Pick(part),1./60.);
                g->Step(Point(*g,x,y,true),1./60.);
                Control t; t.make.turn=true; g->Step(t,1./60.);
            }
            return g->toybox.pieces.size()-had;
        };
        for(Part part:{Part::Ramp,Part::High,Part::Track,Part::Loop,Part::Bend}) for(double x:{6.8,8.,9.2}) CHECK(!tries(part,FieldX+x,FieldY),"%s in the doorway",build::Name(part));
        CHECK(tries(Part::Crate,FieldX+8.,FieldY),"a crate in the doorway is fun");
        Control shut; shut.build=true; g->Step(shut,1./60.);
        for(int s=0;s<60*8;s++) { Control c; c.go=1.; c.viewYaw=std::atan2(FieldY-g->Player().y,FieldX+14.-g->Player().x); g->Step(c,1./60.); }
        CHECK(g->Player().x>FieldX+11.,"a crate in the doorway stops him: %.1f",g->Player().x-FieldX);
    }
    std::printf("PASS  build: the trampoline, the strip, the arch and the rockets work; all steps aside for a race; upright round him is no trap; doorways stay open\n");
}

// The traffic near something that he put across the whole road. It may wait for a moment, but it never grows into a
// queue for minutes: they push blocks aside, and turn round for a ramp or a loop.
void Roads()
{
    struct Barrier { const char* name; Part part; int rows; double wide; };
    const Barrier sorts[]={{"nothing",Part::Boost,0,0.},{"a wall of blocks",Part::Wall,3,4.9},{"dominoes",Part::Domino,11,1.3},{"big ramps",Part::High,3,6.5},{"a loop",Part::Loop,1,0.},{"track",Part::Track,3,5.5}};
    for(const Barrier& b:sorts) {
        double worst=0.,total=0.; int turned=0,places=0,most=0; long passed=0;
        for(int where=0;where<6;where++) {
            auto g=World(0.,0.);
            RoadNetwork roads;
            roads.Build();
            g->crash.roads=&roads;
            Pose still; still.x=9000.;
            for(int s=0;s<40*10;s++) roads.Step(.1,still,true,false);
            // Somewhere in the middle of a lane with a car on it.
            Dice dice; dice.s=uint32_t(where*7919+13);
            Pose at; bool found=false;
            for(int tries=0;tries<4000 && !found;tries++) {
                const int i=int(dice(0.,double(roads.Cars().size())-1.));
                const auto way=roads.Where(i);
                at=roads.Cars()[size_t(i)].p;
                if(way.junction>=0 || at.speed<6. || std::abs(at.z-Terrain(at.x,at.y))>3. || std::abs(at.pitch)>.05) continue;
                bool near=false;
                for(double d:{-28.,-14.,14.,28.}) near|=!roads.Touches([&] { Pose q=at; q.x+=d*std::cos(at.yaw); q.y+=d*std::sin(at.yaw); return q; }(),.2,.2);
                found=!near;
            }
            CHECK(found,"no road to build on");
            ++places;
            Pose& me=g->fleet[Foot];
            me=Pose{}; me.x=at.x-11.*std::sin(at.yaw)-6.*std::cos(at.yaw); me.y=at.y+11.*std::cos(at.yaw)-6.*std::sin(at.yaw); me.z=g->Floor(me.x,me.y,1000.);
            for(int k=0;k<b.rows;k++) {
                const double v=(k-(b.rows-1)*.5)*b.wide-2.9;
                const double x=at.x+v*std::sin(at.yaw),y=at.y-v*std::cos(at.yaw);
                g->toybox.Add(*g,b.part,x,y,g->Floor(x,y,at.z+2.),b.part==Part::Loop?at.yaw+1.57:at.yaw);
            }
            std::vector<double> stands(roads.Cars().size(),0.);
            std::vector<int> side(roads.Cars().size(),0);
            for(int s=0;s<30*180;s++) {
                g->Step({},1./30.);
                roads.Step(1./30.,g->Player(),true,false);
                int queue=0;
                for(size_t i=0;i<roads.Cars().size();i++) {
                    const Driver& c=roads.Cars()[i];
                    const double dx=c.p.x-at.x,dy=c.p.y-at.y;
                    if(std::abs(dx)>150. || std::abs(dy)>150. || c.loose) { stands[i]=0.; side[i]=0; continue; }
                    stands[i]=std::abs(c.p.speed)<.4?stands[i]+1./30.:0.;
                    worst=std::max(worst,stands[i]); queue+=stands[i]>3.;
                    const double along=dx*std::cos(at.yaw)+dy*std::sin(at.yaw),aside=dy*std::cos(at.yaw)-dx*std::sin(at.yaw);
                    const int now=std::abs(aside)<14. && std::abs(along)<30.?(along>0.?1:-1):0;
                    if(now && side[i] && now!=side[i]) ++passed;
                    side[i]=now;
                }
                most=std::max(most,queue); total+=queue/30.;
            }
            turned+=roads.Turned();
            g->crash.roads=nullptr;
        }
        std::printf("      %-18s across %d roads for 3 minutes: longest wait %.0f s, at most %d standing at once, %.1f on average, %ld drove by, %d turned round\n",
            b.name,places,worst,most,total/(places*180.),passed,turned);
        // Without anything in the way the longest wait there is at a busy crossing: more than two minutes. And at a red light on the
        // boulevard some always stand; what counts is how many more he keeps waiting (two of the six places are in the heart of the new city).
        static double usual=0.;
        if(!b.rows) usual=total/(places*180.);
        CHECK(!b.rows || (worst<80. && most<40 && total/(places*180.)-usual<4.),"%s across the road: somebody waits %.0f s",b.name,worst);
        CHECK(!b.rows || passed+turned>40,"%s across the road: nobody gets anywhere",b.name);
    }
}
}

int main(int count,char** names)
{
    const auto run=[&](const char* name,void (*what)()) { if(count<2) { what(); return; } for(int i=1;i<count;i++) if(!std::strcmp(names[i],name)) what(); };
    run("placing",Placing); run("snapping",Snapping); run("saving",Saving); run("newland",NewLand); run("dominoes",Dominoes); run("loop",Loops); run("ramps",Ramps1);
    run("never",Never); run("smash",Smash); run("places",Places); run("works",Works); run("rails",Rails); run("roads",Roads); run("cost",Cost);
    return 0;
}
