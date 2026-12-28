// His feet: walls, corners, doorways, stairs, kerbs, slides and lifts. Nothing may catch him, and nothing may let him through.
// Walks with the real steps of the game, in his real house, the ship and the launch centre, and in little made-up rooms.
#undef NDEBUG
#include "IslandInside.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandHangar.inl"
#include "IslandSpook.inl"
#include "IslandBroer.inl"
#include "IslandBoor.inl"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

using namespace island;

constexpr double Circle=6.283185307179586;
static int bad=0;
static void Check(bool ok,const char* what) { if(!ok) { ++bad; std::printf("FAIL  %s\n",what); } }

// A made-up place, on a floor high above the island so that the land does not matter.
constexpr double Aloft_=600.;
struct Room {
    Game g;
    Room() { g.wens.hulp=speler::Gewoon; g.SetActiveForTest(Foot); Add(0.,0.,60.,60.,-1.,0.); g.walls.back().deck=true; }
    void Add(double x,double y,double halfX,double halfY,double low,double top) { g.walls.push_back({x,y,halfX,halfY,top+Aloft_,low+Aloft_}); }
    Pose& Me() { return g.fleet[Foot]; }
    void Put(double x,double y,double yaw,double z=0.) { g.SetActiveForTest(Foot); Pose p; p.x=x; p.y=y; p.z=z+Aloft_; p.yaw=yaw; Me()=p; }
    void Go(double yaw,double seconds,bool run=false,double fps=60.) {
        Control c; c.go=1.; c.boost=run; c.viewYaw=yaw;
        for(int i=0;i<int(seconds*fps);i++) g.Step(c,1./fps);
    }
};

static Pose Stand(Game& g,const Inside& place,double x,double y,double z,double yaw)
{
    g.SetActiveForTest(Foot);
    // The rocket stays on the ground: its flames blow whoever stands near off his feet, as they should, and that is not what is asked here.
    g.space.stage=Spaceport::Waiting; g.space.made=0.; g.space.clock=99.; g.space.apart=-1.;
    Pose p; p.x=place.x+x; p.y=place.y+y; p.yaw=yaw;
    p.z=g.Floor(p.x,p.y,place.z+z+.4);
    return g.fleet[Foot]=p;
}

// A slope as broad as a square is a floor with things on it (the roof of the cruise terminal: a wave of 31 metres broad with loungers, palms and a dragon).
// There he walks lane after lane over the whole breadth, every free piece of a lane up and down, and must come to its end.
static void Slopes(const Inside& place,int i,int& climbs,int& stuck,int& loose,int& lanes,int& pieces,double& walked,int& thrown,int& taken)
{
    Game g; g.wens.hulp=speler::Gewoon; g.Furnish(place); Pose& me=g.fleet[Foot];
    const Stair& s=place.stairs[i]; const double length=std::hypot(s.x1-s.x0,s.y1-s.y0),ux=(s.x1-s.x0)/length,uy=(s.y1-s.y0)/length;
    const auto at=[&](double t,double aside,double& x,double& y,double& z) { x=place.x+s.x0+ux*t-uy*aside; y=place.y+s.y0+uy*t+ux*aside; z=place.z+s.z0+(s.z1-s.z0)*t/length; };
    const auto stands=[&](double x,double y,double z,double r) { const Block* hit=nullptr; g.crash.Walls(g.walls).Near(x,y,r,[&](int k) { const Block& b=g.walls[size_t(k)]; if(b.top>z+.3 && b.low<z+1.6 && b.Touches(x,y,r)) hit=&b; }); return hit; };
    for(double aside=-s.half+.6;aside<s.half-.5;aside+=1.) {
        ++lanes; double from=-1.;
        for(double t=0.;t<length+.11;t+=.1) {      // one step past the end, so that a lane with nothing on it is a piece as well
            double x,y,z; at(std::min(t,length),aside,x,y,z); const bool free=t<=length && !stands(x,y,z,.5);
            if(free && from<0.) from=t;
            if(free || from<0.) continue;
            const double to=std::min(t-.1,length),far=to-from; const double begin=from; from=-1.; if(far<1.) continue;
            ++pieces; walked+=far;
            for(int down=0;down<2;down++) for(double fps:{20.,60.,144.}) for(bool run:{false,true}) {
                double x0,y0,z0,x1,y1,z1; at(down?to:begin,aside,x0,y0,z0); at(down?begin:to,aside,x1,y1,z1);
                const double yaw=std::atan2(y1-y0,x1-x0),cx=std::cos(yaw),cy=std::sin(yaw);
                Stand(g,place,x0-place.x,y0-place.y,z0-place.z,yaw);
                const bool thing=down?begin>.05:to<length-.05;               // the piece ends against a thing: his belly touches it before his feet are there
                const double reach=thing?.4:.15;
                Control c; c.go=1.; c.boost=run; c.viewYaw=yaw; bool there=false,fell=false,up=false;
                for(double q=0.;q<12. && !there && !up && g.riding<0;q+=1./fps) {
                    g.Step(c,1./fps); const double along=(me.x-x0)*cx+(me.y-y0)*cy,ground=z0+(z1-z0)*along/far;
                    there=along>far-reach && std::abs(me.z-ground)<.5; up=me.z>ground+.9;      // a jellyfish has thrown him (only the ship has them)
                    fell|=g.airborne && along<far-.5;
                }
                const bool rides=g.riding>=0;                               // the tongue of the dragon: he sat down on a slide
                const bool toss=up && !std::strcmp(place.id,"schip");
                ++climbs; thrown+=toss; taken+=rides; if(!toss && !rides) loose+=fell;
                if(!there && !toss && !rides) {
                    const Block* b=stands(me.x,me.y,me.z,.6);
                    if(stuck++<40) std::printf("  %s slope %d lane %.1f %s from %.1f to %.1f m: stuck at (%.2f,%.2f,%.2f), against %s (%.2f,%.2f half %.2f %.2f, %.2f..%.2f)\n",place.id,i,aside,down?"down":"up",begin,to,me.x-place.x,me.y-place.y,me.z-place.z,b?"a wall":"nothing",b?b->x-place.x:0.,b?b->y-place.y:0.,b?b->halfX:0.,b?b->halfY:0.,b?b->low:0.,b?b->top:0.);
                }
            }
        }
    }
}

// Up and down every stair, at any pace, across its whole width, and never off his feet.
static void Stairs(const char* only=nullptr,bool not_=false)
{
    int lanes=0,pieces=0,thrown=0,taken=0; double walked=0.;
    int climbs=0,stuck=0,loose=0;
    for(const Inside* place:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside,&HangarInside,&SpookInside,&BroerInside}) {
        if(only && (std::strcmp(place->id,only)==0)==not_) continue;
        Game g; g.wens.hulp=speler::Gewoon; g.Furnish(*place);
        Pose& me=g.fleet[Foot];
        for(int i=0;i<place->stairCount;i++) if(place->stairs[i].half>4.) Slopes(*place,i,climbs,stuck,loose,lanes,pieces,walked,thrown,taken);
        for(int i=0;i<place->stairCount;i++) if(place->stairs[i].half<=4.) for(int down=0;down<2;down++) for(double fps:{20.,60.,144.}) for(bool run:{false,true}) for(double aside=-.8;aside<.81;aside+=.4) {
            const Stair& s=place->stairs[i];
            if(std::abs(aside)>s.half-.35) continue;
            const double length=std::hypot(s.x1-s.x0,s.y1-s.y0),ux=(s.x1-s.x0)/length*(down?-1.:1.),uy=(s.y1-s.y0)/length*(down?-1.:1.);
            const double fromX=down?s.x1:s.x0,fromY=down?s.y1:s.y0,fromZ=down?s.z1:s.z0,toZ=down?s.z0:s.z1;
            Stand(g,*place,fromX+ux*.1-uy*aside,fromY+uy*.1+ux*aside,fromZ,std::atan2(uy,ux));
            Control c; c.go=1.; c.boost=run; c.viewYaw=me.yaw;
            bool there=false,fell=false; double off=0.,offZ=0.;
            for(double t=0.;t<12. && !there && g.riding<0;t+=1./fps) {
                g.Step(c,1./fps);
                const double along=(me.x-place->x-fromX)*ux+(me.y-place->y-fromY)*uy;
                there=along>length-.05 && std::abs(me.z-place->z-toZ)<.5;
                if(g.airborne && along<length-.5 && !fell) { fell=true; off=along; offZ=me.z-place->z; }
            }
            if(fell && loose<40) std::printf("  %s stair %d %s, %.1f aside, %.0f pictures a second%s: off his feet at %.2f of %.2f m, height %.2f\n",place->id,i,down?"down":"up",aside,fps,run?", running":"",off,length,offZ);
            ++climbs; loose+=fell;
            if(!there && stuck++<40) std::printf("  %s stair %d %s, %.1f aside: stuck at (%.2f,%.2f,%.2f)\n",place->id,i,down?"down":"up",aside,me.x-place->x,me.y-place->y,me.z-place->z);
        }
    }
    std::printf("  %d times up or down a stair, %d stuck, %d times off his feet\n",climbs,stuck,loose);
    if(lanes) std::printf("  broad slopes: %d lanes, %d free pieces, %.0f m of them walked up and down, %d times a jellyfish threw him, %d times he sat down on a slide\n",lanes,pieces,walked,thrown,taken);
    Check(stuck==0 && loose==0,"every stair goes up and down");
}

// What lies under a stair is only out of the way for someone on that stair.
static void Filling()
{
    Room r;
    r.g.stairs.push_back({0.,0.,Aloft_,6.,0.,Aloft_+3.,1.});
    r.Add(2.5,0.,.5,1.,0.,.94);
    r.Add(4.5,0.,1.5,1.,0.,1.45);
    r.Put(-1.,0.,0.); r.Go(0.,3.);
    Check(r.Me().z>Aloft_+2.5 || r.Me().x>6.,"up a made-up stair with blocks under it");
    // From aside he may walk over its lowest treads (they are no higher than a step), but never into what lies under it (in this made-up one that begins at 2 m).
    r.Put(2.5,-3.,Circle/4.); bool in=false; for(int i=0;i<30;i++) { r.Go(Circle/4.,.1); const Pose& m=r.Me(); if(m.x>2. && m.x<6. && std::abs(m.y)<1.) in|=m.z-Aloft_<m.x*.5-.1; }
    Check(!in,"the side of a stair still stops him");
    // Against its back he may be led round it (IslandHulpVoet.cpp), but never into it.
    r.Put(9.,0.,Circle/2.); bool into=false; for(int i=0;i<30;i++) { r.Go(Circle/2.,.1); into|=r.Me().x>.3 && r.Me().x<6.27 && std::abs(r.Me().y)<1.27; }
    Check(!into && r.Me().z<Aloft_+.01,"the back of a stair still stops him");
}

// Through every doorway of his house, from both sides, also when he runs at the frame a little beside it.
static void Doors()
{
    Game g; g.wens.hulp=speler::Gewoon; g.Furnish(HouseInside);
    Pose& me=g.fleet[Foot];
    int tried=0,through=0,shut=0;
    for(int i=0;i<HouseInside.doorCount;i++) {
        const Door& d=HouseInside.doors[i];
        const bool northSouth=std::abs(std::cos(d.yaw))>.7;      // the opening runs along y
        // A door that swings has its origin at the hinge.
        const double middle=d.sort==0?d.width*.5-(northSouth?.32:0.):0.;
        bool any=false;
        for(double side:{-1.,1.}) for(double off:{-.5,0.,.5}) {
            const double across=middle+off*(d.width-.2);
            const double x=d.x+(northSouth?-side:across),y=d.y+(northSouth?across:-side);
            const double yaw=northSouth?(side>0.?0.:Circle/2.):side*Circle/4.;
            Stand(g,HouseInside,x,y,d.z,yaw);
            if(g.Obstructed(me.x,me.y,me.z+.05,.28)) continue;    // a plant or a sofa stands there
            Control c; c.go=1.; c.viewYaw=yaw;
            bool past=false;
            for(int t=0;t<150 && !past && g.riding<0;t++) {
                g.Step(c,1./60.);
                past=((northSouth?me.x-HomeX-d.x:me.y-HomeY-d.y)*side)>.6;
            }
            ++tried; through+=past; any|=past;
        }
        if(!any) {
            ++shut;
            std::printf("WARN  door %d (%.1f %.1f %.1f): the layout itself has a wall across it\n",i,d.x,d.y,d.z);
        }
    }
    std::printf("  doorways: %d of %d walks straight at them got through, %d doors shut by the layout\n",through,tried,shut);
    Check(shut==0,"no doorway walled up");
    Check(g.Obstructed(HomeX+12.875,HomeY-10.3,HomeZ+.05,.15),"solid pane beside kitchen door");
    Check(!g.Obstructed(HomeX+12.875,HomeY-13.1,HomeZ+.05,.15),"pool door open from kitchen");
    Check(through>=tried*9/10-6*shut,"he slips past the door frames");
}

static void Corners()
{
    // A doorway of 1 m in a wall of 30 cm, missed by up to 22 cm on either side.
    for(double fps:{20.,60.,144.}) for(bool run:{false,true}) for(double miss:{-.44,-.3,-.23,0.,.23,.3,.44}) {
        Room r; r.Add(3.,-3.5,.15,3.,0.,3.); r.Add(3.,3.5,.15,3.,0.,3.);
        r.Put(1.,miss,0.); r.Go(0.,2.5,run,fps);
        if(r.Me().x<3.5) std::printf("  caught at %.2f %.2f (missed by %.2f, %.0f frames/s)\n",r.Me().x,r.Me().y,miss,fps);
        Check(r.Me().x>3.5,"past the frame of a doorway");
    }
    // But the middle of a wall is a wall, and so is a gap that is too narrow.
    { Room r; r.Add(3.,0.,.04,5.,0.,3.); r.Put(1.,0.,0.); r.Go(0.,3.,true); Check(r.Me().x<2.69 && std::abs(r.Me().y)<.01,"stands still against a wall"); }
    { Room r; r.Add(3.,-3.25,.15,3.,0.,3.); r.Add(3.,3.25,.15,3.,0.,3.); r.Put(1.,0.,0.); r.Go(0.,3.,true); Check(r.Me().x<2.6,"not through a gap narrower than he is"); }
    // Along a wall with ridges of 3 cm, leaning into it.
    for(double lean:{.1,.4,.78,1.1}) {
        Room r;
        for(int i=0;i<8;i++) r.Add(i*3.,2.,1.5,.15+(i%2?.03:0.),0.,3.);
        r.Put(0.,1.,lean); r.Go(lean,4.);
        const double want=std::cos(lean)*5.*3.;
        if(r.Me().x<want*.8) std::printf("  leaning %.2f: only %.1f m along the wall\n",lean,r.Me().x);
        Check(r.Me().x>want*.8,"ridges in a wall do not stop him");
    }
    // Into an inside corner he comes to rest, without a tremble.
    {
        Room r; r.Add(3.,0.,.15,5.,0.,3.); r.Add(0.,3.,5.,.15,0.,3.);
        r.Put(1.,1.,.78); r.Go(.78,3.,true);
        const Pose rest=r.Me(); double shake=0.; bool off=false;
        Control c; c.go=1.; c.boost=true; c.viewYaw=.78;
        for(int i=0;i<240;i++) { r.g.Step(c,1./60.); shake=std::max(shake,Distance(rest,r.Me())); off|=r.g.airborne; }
        Check(shake<1.e-6 && !off,"no trembling in a corner");
        r.Go(.78+Circle/2.,1.); Check(Distance(rest,r.Me())>2.,"and he walks away from it");
    }
    // Around a post.
    { Room r; r.Add(3.,0.,.1,.1,0.,3.); r.Put(1.,.15,0.); r.Go(0.,2.); Check(r.Me().x>4.,"around a thin post"); }
    // The way around must never take him off an edge.
    {
        Game g; g.wens.hulp=speler::Gewoon; g.SetActiveForTest(Foot);
        g.walls.push_back({0.,0.,4.,3.,Aloft_,Aloft_-1.,true});
        g.walls.push_back({2.,-.2,.1,3.,Aloft_+1.,Aloft_});        // a railing that stops 20 cm before the edge
        Pose& me=g.fleet[Foot]; me={}; me.x=0.; me.y=2.95; me.z=Aloft_;
        Control c; c.go=1.; c.viewYaw=0.;
        for(int i=0;i<180;i++) g.Step(c,1./60.);
        Check(!g.airborne && std::abs(me.z-Aloft_)<.01 && me.x<2.,"no help over the edge of a roof");
    }
}

// Nothing is thin enough to slip through: any angle, any speed, any frame rate, jumping or not.
static void Thin()
{
    std::mt19937 dice(7);
    const auto roll=[&](double a,double b) { return a+(b-a)*(dice()/4294967296.); };
    int out=0;
    for(double half:{.02,.04,.15}) for(double fps:{15.,30.,60.}) {
        Room r;
        r.Add(5.,0.,half,5.+half,0.,3.); r.Add(-5.,0.,half,5.+half,0.,3.); r.Add(0.,5.,5.+half,half,0.,3.); r.Add(0.,-5.,5.+half,half,0.,3.);
        r.Add(1.,0.,half,2.,0.,1.1); r.Add(1.,2.,1.,half,0.,1.1);
        r.Put(-2.,0.,0.);
        Control c; c.go=1.; c.boost=true;
        for(int i=0;i<int(fps*60.);i++) {
            if(roll(0.,1.)<2./fps) c.viewYaw=roll(-Circle/2.,Circle/2.);
            c.jump=roll(0.,1.)<1./fps;
            r.g.Step(c,1./fps);
            if(std::max(std::abs(r.Me().x),std::abs(r.Me().y))>4.73-half+1.e-6) { ++out; r.Put(-2.,0.,0.); }
        }
    }
    std::printf("  thin walls: out of the box %d times\n",out);
    Check(out==0,"no way through a thin wall");
    // And in the house itself: never inside a wall that is higher than he can jump.
    Game g; g.wens.hulp=speler::Gewoon; g.Furnish(HouseInside);
    Pose& me=g.fleet[Foot];
    int inside=0,checks=0;
    for(int n=0;n<HouseInside.nookCount;n++) {
        const Nook& k=HouseInside.nooks[n];
        Stand(g,HouseInside,k.x,k.y,k.z,0.);
        Control c; c.go=1.; c.boost=true;
        for(int i=0;i<30*20;i++) {
            if(roll(0.,1.)<.04) c.viewYaw=roll(-Circle/2.,Circle/2.);
            c.jump=roll(0.,1.)<.03;
            g.Step(c,1./30.);
            if(g.riding>=0 || g.swim || g.hoist>0. || g.airborne) continue;
            ++checks;
            for(const Block& b:g.walls) if(!b.deck && b.low<me.z+1. && b.top>me.z+1.6 && b.Touches(me.x,me.y)) { ++inside; break; }
        }
    }
    std::printf("  his house: %d moments on his feet, %d of them inside a wall\n",checks,inside);
    Check(inside==0,"never inside a wall of the house");
}

// Low platforms, the side of a bridge, and the shore below one.
static void Steps()
{
    { Room r; r.Add(5.,0.,3.,3.,0.,.3); r.Put(0.,0.,0.); r.Go(0.,1.2); Check(std::abs(r.Me().z-Aloft_-.3)<.01 && r.Me().x>2.,"onto a low platform"); }
    { Room r; r.Add(5.,0.,3.,3.,0.,.7); r.Put(0.,0.,0.); double up=0.; for(int i=0;i<25;i++) { r.Go(0.,.1); if(!r.g.airborne) up=std::max(up,r.Me().z-Aloft_); } Check(std::abs(up-.7)<.02,"onto a higher one with a hop"); }
    { Room r; r.g.wens.hulp=speler::Groot; r.Add(5.,0.,3.,3.,0.,.7); r.Put(0.,0.,0.); r.Go(0.,2.); Check(r.Me().z<Aloft_+.01 && r.Me().x<1.73,"without the light hand he does that himself"); }
    { Room r; r.Add(5.,0.,3.,3.,0.,1.1); r.Put(0.,0.,0.); r.Go(0.,2.); Check(r.Me().z<Aloft_+.01 && r.Me().x<1.73,"not onto a high one"); }
    { Room r; r.Add(5.,0.,3.,3.,0.,.7); r.Put(0.,0.,0.); Control c; c.go=1.; for(int i=0;i<150;i++) { c.jump=i==20; r.g.Step(c,1./60.); } Check(r.Me().z>Aloft_+.69 || r.Me().x>8.,"but he can jump onto it"); }
    // The jump itself is as high as it always was.
    { Room r; r.Put(0.,0.,0.); Control c; c.jump=true; double top=0.; for(int i=0;i<60;i++) { r.g.Step(c,1./60.); c.jump=false; top=std::max(top,r.Me().z-Aloft_); } Check(top>1.4 && top<1.52 && !r.g.airborne,"the height of a jump"); }
    // Along the side of the ramp of the west bridge: no bouncing back, no leap onto the road far above.
    double worst=0.; int froze=0,walks=0;
    for(double x=-235.;x<-205.;x+=5.) for(bool north:{false,true}) for(double lean:{-.9,-.5,.5,.9}) for(bool jumps:{false,true}) {
        const double y=242.+(north?14.:-14.),yaw=(north?-1.:1.)*(Circle/4.+lean);
        if(Surface(x,y)<1.5 || Surface(x,242.)-Surface(x,y)<2.) continue;
        Game g; g.wens.hulp=speler::Gewoon; g.SetActiveForTest(Foot);
        Pose& me=g.fleet[Foot]; me={}; me.x=x; me.y=y; me.z=Surface(x,y); me.yaw=yaw;
        Control c; c.go=1.; c.viewYaw=yaw;
        ++walks; bool back=false;
        for(int i=0;i<240;i++) {
            const Pose was=me;
            c.jump=jumps && i%45==20;
            g.Step(c,1./60.);
            worst=std::max(worst,me.z-was.z);
            back|=me.speed<0.;
        }
        froze+=back || std::abs(me.x-x)<1.5;
    }
    std::printf("  side of the bridge: %d walks, %d bounced or frozen, biggest rise in one frame %.2f m\n",walks,froze,worst);
    Check(walks>20 && froze==0 && worst<2.1,"he slides along the side of a bridge");
    // Out of the sea onto the shore below the bridge: wherever he stops, he can go on.
    int landed=0,trapped=0;
    Game g; g.wens.hulp=speler::Gewoon; Pose& me=g.fleet[Foot];
    for(double x:{-590.,-580.,-262.,-258.}) for(double y:{238.,242.,246.}) for(int way=0;way<4;way++) {
        double from=x;
        while(Terrain(from,y)>-1.2 && std::abs(from-x)<30.) from+=x<-400.?1.:-1.;
        g.SetActiveForTest(Foot); me={}; me.x=from; me.y=y; me.z=-1.; g.swim=true;
        Control c; c.go=1.; c.boost=true; c.viewYaw=way*Circle/4.;
        int still=0;
        for(int i=0;i<60*12 && still<60;i++) { const Pose was=me; g.Step(c,1./60.); still=!g.swim && g.hoist<=0. && !g.airborne && Distance(was,me)<1.e-6?still+1:0; }
        if(still<60) continue;
        ++landed;
        const Pose rest=me; double far=0.;
        for(int k=0;k<8;k++) {
            g.SetActiveForTest(Foot); me=rest; me.speed=0.; c.viewYaw=k*Circle/8.;
            for(int i=0;i<120;i++) g.Step(c,1./60.);
            far=std::max(far,std::hypot(me.x-rest.x,me.y-rest.y));
        }
        if(far<2.) { if(!trapped++) std::printf("  trapped at %.1f %.1f %.1f\n",rest.x,rest.y,rest.z); }
    }
    std::printf("  below the bridge: %d times against something, %d times trapped\n",landed,trapped);
    Check(trapped==0,"he gets away from below the bridge");
}

// At the end of every slide and lift he can simply walk on.
static void Rides()
{
    int ends=0,shut=0;
    for(const Inside* place:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside,&HangarInside,&SpookInside,&BroerInside}) for(int i=0;i<place->glideCount;i++) for(int back=0;back<(place->glides[i].lift?2:1);back++) {
        const Glide& ride=place->glides[i];
        const Waypoint& a=back?ride.line[ride.count-1]:ride.line[0];
        int ways=0;
        for(int k=0;k<8;k++) {
            Game g; g.wens.hulp=speler::Gewoon; g.Furnish(*place); g.SetActiveForTest(Foot);
            Pose& me=g.fleet[Foot]; me={}; me.x=place->x+a.x; me.y=place->y+a.y; me.z=place->z+a.z;
            Control none; g.Step(none,1./60.);
            assert(g.riding==i);
            for(int t=0;t<60*90 && g.riding>=0;t++) g.Step(none,1./60.);
            for(int t=0;t<60;t++) g.Step(none,1./60.);
            const Pose rest=me; Control c; c.go=1.; c.viewYaw=k*Circle/8.;
            for(int t=0;t<180;t++) g.Step(c,1./60.);
            ways+=std::hypot(me.x-rest.x,me.y-rest.y)>2.2;
        }
        ++ends;
        if(ways<2) { ++shut; std::printf("  %s %s: only %d of 8 ways out\n",place->id,ride.id,ways); }
    }
    std::printf("  %d ends of slides and lifts, %d without a way out\n",ends,shut);
    Check(shut==0,"he walks on after every slide and lift");
}

// Nobody is offered a car through a wall: only what he can walk to. A hedge, a post or an open doorway does not matter.
static void Boarding()
{
    const auto offered=[](double wallLow,double wallTop,double halfY,double shift) {
        Room r; r.Put(0.,0.,0.);
        for(int i=1;i<VehicleCount;i++) r.g.present[i]=false;
        r.g.present[Rally]=true;
        Pose car; car.x=5.; car.y=0.; car.z=Aloft_; car.yaw=Circle*.25; r.g.fleet[Rally]=car;
        if(wallTop>0.) r.Add(2.2,shift,.15,halfY,wallLow,wallTop);
        return r.g.Nearby()==Rally;
    };
    Check(offered(0.,0.,0.,0.),"a car close by is offered");
    Check(!offered(0.,3.,9.,0.),"not through a wall");
    Check(offered(0.,1.2,9.,0.),"over a hedge it is");
    Check(offered(0.,4.,.2,0.),"a post in between does not matter");
    Check(offered(0.,3.,9.,10.2),"past the end of a wall it is");
    Check(offered(2.6,4.,9.,0.),"under a canopy it is");
}

// Out of the sea, along all the coasts: as soon as he can stand he stands, and nobody swims over dry sand.
static void Ashore()
{
    double worst=0.; int shores=0,left=0;
    for(double y=-4400.;y<=4400.;y+=74.) for(const double side:{-1.,1.}) {
        const double edge=world::TurnX-100.;
        double x=side*edge;
        while(Terrain(x,y)<-2.) { x-=side*5.; if(x*side<-edge+10.) break; }
        if(Surface(x,y)>.5 || Terrain(x,y)>3.) continue;
        Game g; g.wens.hulp=speler::Gewoon; g.SetActiveForTest(Foot);
        Pose p; p.x=x+side*12.; p.y=y; p.z=-1.; p.yaw=side>0.?Circle*.5:0.;
        g.fleet[Foot]=p; g.swim=true;
        Control c; c.go=1.; c.viewYaw=p.yaw;
        double dry=0.;
        for(int i=0;i<900;i++) {
            g.Step(c,1./30.);
            const Pose& me=g.fleet[Foot];
            if(g.Swimming() && Terrain(me.x,me.y)>-.5 && Surface(me.x,me.y)<.5) dry+=1./30.;
        }
        ++shores; worst=std::max(worst,dry);
        if(dry>.4) ++left;
    }
    Check(shores>60,"enough coasts to swim to");
    Check(!left,"he stands up as soon as it is shallow");
    std::printf("ashore at %d places, at most %.2f s late\n",shores,worst);
}

int main(int n,char** a)
{
    // "stairs schip" or "stairs -schip": all the others
    if(n>1 && !std::strcmp(a[1],"stairs")) { const bool Not=n>2 && a[2][0]=='-'; Stairs(n>2?a[2]+Not:nullptr,Not); std::puts(bad?"FOOTING NOT YET":"FOOTING PASS"); return bad?1:0; }
    Boarding();
    Ashore();
    Stairs();
    Filling();
    Doors();
    Corners();
    Thin();
    Steps();
    Rides();
    std::puts(bad?"FOOTING NOT YET":"FOOTING PASS");
    return bad?1:0;
}
