// Turned blocks (Block::turn in IslandSim.h). First against an exact calculation: is a circle in it, how far is a place from it, the
// squares it is found in, the ray of the camera, the floor on top of it and the way out of it. Then a world that is turned as a whole:
// whoever walks, drives and rides along a wall, round its corner or through a door at 30 degrees ends up where he does at 0. And a wall that
// bends (WallAlong) lets nobody through and stops nobody who drives along it.
#include "IslandSim.h"
#include "IslandView.h"
#include "IslandSolid.h"
#include "IslandBiomes.h"
#include <set>
#include <string>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
using namespace island;
static int bad=0;
static void need(bool ok,const char* what,double a=0.,double b=0.,double c=0.,double d=0.) { if(!ok && ++bad<=40) std::printf("FAIL  %s: %.4f %.4f %.4f %.4f\n",what,a,b,c,d); }
constexpr double Pi=3.141592653589793;

// From nothing but its four corners: the distance to the outline, below zero inside.
static double Exact(const Block& b,double x,double y)
{
    double at[4][2]; b.Corners(at);
    double best=1e9; bool in=true;
    for(int k=0;k<4;k++) {
        const double ax=at[k][0],ay=at[k][1],bx=at[(k+1)%4][0],by=at[(k+1)%4][1],dx=bx-ax,dy=by-ay;
        const double t=std::clamp(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy),0.,1.);
        best=std::min(best,std::hypot(x-ax-t*dx,y-ay-t*dy));
        in&=dx*(y-ay)-dy*(x-ax)>=0.;
    }
    return in?-best:best;
}
static void Shapes(std::mt19937& dice)
{
    const auto R=[&](double a,double b) { return std::uniform_real_distribution<double>(a,b)(dice); };
    int asked=0;
    double worst=0.;
    for(int n=0;n<4000;n++) {
        Block b{R(-900.,900.),R(-900.,900.),std::exp(R(-2.5,4.)),std::exp(R(-2.5,3.)),R(3.,12.),R(-2.,2.)};
        b.turn=n%7?R(-4.,7.):n%2?Pi*.5:2.*Pi;
        double sx=0.,sy=0.,at[4][2]; b.Corners(at);
        for(const auto& c:at) { sx=std::max(sx,std::abs(c[0]-b.x)); sy=std::max(sy,std::abs(c[1]-b.y)); need(std::abs(b.Away(c[0],c[1]))<1e-9,"a corner lies on it",b.Away(c[0],c[1])); }
        need(std::abs(sx-b.SpanX())<1e-9 && std::abs(sy-b.SpanY())<1e-9,"span",sx,b.SpanX(),sy,b.SpanY());
        for(int k=0;k<60;k++,asked++) {
            const double r=k%3?R(0.,2.5):0.,x=b.x+R(-1.,1.)*(sx+3.),y=b.y+R(-1.,1.)*(sy+3.),far=Exact(b,x,y);
            worst=std::max(worst,std::abs(far-b.Away(x,y)));
            need(std::abs(far-b.Away(x,y))<1e-7,"distance",far,b.Away(x,y),b.turn);
            if(std::abs(far-r)>1e-7) need(b.Touches(x,y,r)==(far<r),"circle inside",far,r,b.turn);
            double u,v,qx,qy; b.Own(x,y,u,v); b.Out(u,v,qx,qy);
            need(std::hypot(qx-x,qy-y)<1e-9,"there and back",qx-x,qy-y);
            b.Nearest(x,y,qx,qy);
            need(std::abs(std::hypot(qx-x,qy-y)-std::max(0.,far))<1e-7,"nearest place",std::hypot(qx-x,qy-y),far);
        }
    }
    // An unturned one answers with the very same comparisons as before there were turned ones.
    for(int n=0;n<400000;n++) {
        const Block b{R(-900.,900.),R(-900.,900.),std::exp(R(-2.5,4.)),std::exp(R(-2.5,3.)),5.};
        const double r=n%3?R(0.,2.5):0.,x=b.x+R(-1.,1.)*(b.halfX+3.),y=b.y+R(-1.,1.)*(b.halfY+3.);
        need(b.Touches(x,y,r)==(std::abs(x-b.x)<b.halfX+r && std::abs(y-b.y)<b.halfY+r),"unturned as ever",x,y,r);
    }
    std::printf("%d places round 4000 turned blocks, worst difference with the exact distance %.1e m\n",asked,worst);
}
// Found from every side: the squares, and with them walking, the floor, the roof and the lens.
static void Finding(const Game& fresh,std::mt19937& dice)
{
    const auto R=[&](double a,double b) { return std::uniform_real_distribution<double>(a,b)(dice); };
    auto g=std::make_unique<Game>(fresh);
    g->walls.clear(); g->stairs.clear(); g->basins.clear();
    std::vector<Block> all;
    for(int n=0;n<500;n++) {
        Block b{3300.+R(-300.,300.),-2300.+R(-300.,300.),std::exp(R(-2.,4.6)),std::exp(R(-2.,2.5)),R(405.,412.),R(396.,403.)};
        b.turn=R(-Pi,Pi); b.deck=n%3==0;
        all.push_back(b); g->walls.push_back(b);
    }
    int hits=0,floors=0,rays=0;
    for(int n=0;n<60000;n++) {
        const double x=3300.+R(-330.,330.),y=-2300.+R(-330.,330.),z=R(398.,410.),r=n%2?.28:R(.5,1.7);
        bool in=false; double top=-1e9;
        for(const Block& b:all) {
            in|=b.At(z) && !(b.deck && b.top<=z+.55) && Exact(b,x,y)<r;
            if(b.top<=z+.6 && (b.deck || (b.halfX>2.2 && b.halfY>2.2)) && Exact(b,x,y)<0.) top=std::max(top,b.top);
        }
        need(g->Obstructed(x,y,z,r)==in,"obstructed",x,y,z,r); hits+=in;
        const double f=g->Floor(x,y,z);
        need(top<-1e8?f<390.:std::abs(f-top)<1e-9,"floor",x,y,f,top); floors+=top>-1e8;
    }
    // The ray of the lens against small steps along it.
    for(int n=0;n<3000;n++) {
        const sight::Point a{3300.+R(-280.,280.),-2300.+R(-280.,280.),R(398.,409.)},b=a+sight::Point{R(-9.,9.),R(-9.,9.),R(-2.,3.)};
        double first=1.; bool inside=false;
        for(const Block& w:all) { if(sight::Post(w)) continue; inside|=sight::Within(w,a,.02); for(int k=1;k<=400 && k/400.<first;k++) { const auto q=sight::Mix(a,b,k/400.); if(q.z>w.low && q.z<w.top && w.Touches(q.x,q.y)) { first=k/400.; break; } } }
        if(inside) continue;
        const double free=sight::Walls(*g,a,b,1e-6); rays++;
        need(std::abs(free-first)<.006 || (first==1. && free>.0),"the lens sees through it",free,first,a.x,a.y);
        if(first<1.) need(free<=first+1e-6,"the lens sees through it",free,first,a.x,a.y);
    }
    std::printf("%d of 60000 places solid, %d on a turned floor, %d rays of the lens\n",hits,floors,rays);
}

// ---- The same manoeuvre at several angles, on a level deck high above the sea.
constexpr double Cx=3300.,Cy=-2300.,Up=400.;
static std::unique_ptr<Game> Yard(const Game& fresh,double turn,int plan)
{
    auto g=std::make_unique<Game>(fresh);
    g->walls.clear(); g->stairs.clear(); g->basins.clear();
    const auto add=[&](double u,double v,double hx,double hy,double top,double low,bool deck=false) {
        Block b{Cx+u*std::cos(turn)-v*std::sin(turn),Cy+u*std::sin(turn)+v*std::cos(turn),hx,hy,Up+top,Up+low};
        b.deck=deck; b.turn=turn;
        g->walls.push_back(b);
    };
    add(0.,0.,400.,400.,0.,-2.,true);
    if(plan==0) add(0.,8.,150.,.2,4.,-1.);                                    // a long wall
    if(plan==1) add(0.,8.,12.,4.,4.,-1.);                                     // a house
    if(plan==2) { add(-20.6,8.,20.,.2,4.,-1.); add(20.6,8.,20.,.2,4.,-1.); }  // a door of 1.2 m
    if(plan==3) { add(0.,8.,150.,.2,4.,-1.); add(30.,0.,.2,8.,4.,-1.); }      // a corner to end up in
    return g;
}
struct Track { double u=0.,v=0.,yaw=0.,speed=0.,through=-1e9,slowest=1e9; int hits=0; };
static Track Go(const Game& fresh,double turn,int plan,Vehicle ride,double u,double v,double yaw,double speed,double steer,double seconds)
{
    auto g=Yard(fresh,turn,plan);
    Pose p; p.x=Cx+u*std::cos(turn)-v*std::sin(turn); p.y=Cy+u*std::sin(turn)+v*std::cos(turn); p.z=Up; p.yaw=Wrap(yaw+turn); p.speed=speed;
    g->active=ride; g->fleet[size_t(ride)]=p; g->airborne=false;
    Control go; go.go=1.; go.steer=steer;
    Track t;
    for(int i=0;i<int(seconds*120);i++) {
        if(ride==Foot) go.viewYaw=Wrap(yaw+turn);
        g->Step(go,1./120.);
        const Pose& q=g->Player(); const double dx=q.x-Cx,dy=q.y-Cy;
        t.u=dx*std::cos(turn)+dy*std::sin(turn); t.v=dy*std::cos(turn)-dx*std::sin(turn);
        for(size_t k=1;k<g->walls.size();k++) t.through=std::max(t.through,-g->walls[k].Away(q.x,q.y));
        if(i>60) t.slowest=std::min(t.slowest,std::abs(q.speed));
    }
    t.yaw=Wrap(g->Player().yaw-turn); t.speed=g->Player().speed; t.hits=g->crash.hits;
    return t;
}
static void Alike(const Game& fresh)
{
    // From how far away it comes and at what angle; what happens along the axes is the measure for the others. The corners of an
    // unturned block are square and those of a turned one round, so a whole turn (2 pi) stands for 0 wherever a corner matters.
    struct Case { const char* what; int plan; Vehicle ride; double u,v,yaw,speed,steer,time,may; };
    const Case cases[]={
        {"walks along a wall",0,Foot,-20.,3.,.5,3.,0.,6.,.05},{"walks against a wall",0,Foot,0.,3.,Pi*.5,3.,0.,3.,.05},{"walks through a door",2,Foot,0.,3.,Pi*.5,3.,0.,4.,.05},
        {"walks beside a door",2,Foot,.55,3.,Pi*.5,3.,0.,4.,.4},{"walks past the corner of a house",1,Foot,-16.,4.2,.0,3.,0.,8.,.4},
        {"grazes a wall by car",0,Rally,-60.,2.,.15,15.,0.,4.,1.5},{"drives into a wall by car",0,Rally,-20.,-12.,.8,14.,0.,3.,1.5},{"drives straight at a wall",0,Rally,0.,-14.,Pi*.5,14.,0.,2.,1.},
        {"parks its nose on a wall and pushes",0,Rally,0.,4.,Pi*.5,1.,.4,6.,3.},{"drives into a corner",3,Rally,0.,0.,.3,12.,0.,5.,3.},{"clips the corner of a house",1,Rally,-40.,3.6,.0,14.,0.,4.,3.}};
    for(const Case& c:cases) {
        const Track a=Go(fresh,c.plan==1 || c.plan==2?2.*Pi:0.,c.plan,c.ride,c.u,c.v,c.yaw,c.speed,c.steer,c.time);
        double off=0.;
        for(double turn:{Pi/6.,-1.1,2.5,Pi*.5,Pi}) {
            const Track b=Go(fresh,turn,c.plan,c.ride,c.u,c.v,c.yaw,c.speed,c.steer,c.time);
            off=std::max(off,std::hypot(a.u-b.u,a.v-b.v));
            need(b.through<0.,"the middle of him went into it",turn,b.through,b.u,b.v);
            need(std::hypot(a.u-b.u,a.v-b.v)<c.may*(c.ride==Foot?1.:2.),c.what,turn,b.u-a.u,b.v-a.v,b.speed-a.speed);
        }
        std::printf("  %-38s ends at %7.2f %6.2f, %5.1f m/s, %d hits; turned at most %.2f m from there\n",c.what,a.u,a.v,a.speed,a.hits,off);
    }
}
// A quay that bends to the left and then to the right: along it with the throttle down, always leaning on it a little. The same
// along one straight unturned block is the measure: whoever hangs there hangs here as well.
static int Bend(const Game& fresh,int sort,double& most)
{
    int hung=0,runs=0; most=0.;
    std::vector<Waypoint> line;
    double way=0.,x=Cx-60.,y=Cy+6.;
    for(int k=0;k<=60;k++) { line.push_back({x,y,Up}); x+=3.*std::cos(way); y+=3.*std::sin(way); way+=sort<2 || k<8?0.:k<26?-.06:k<46?.075:0.; }
    for(int v=0;v<VehicleCount;v+=v?7:1) {
        if(v && (!fresh.present[size_t(v)] || fresh.KindOf(Vehicle(v))!=Kind::Car)) continue;
        for(double speed:{4.,14.,26.}) for(double lean:{.12,.35}) {
            auto g=std::make_unique<Game>(fresh);
            g->walls.clear(); g->stairs.clear(); g->basins.clear();
            Block deck{Cx,Cy,400.,400.,Up,Up-2.}; deck.deck=true; g->walls.push_back(deck);
            if(sort) need(WallAlong(g->walls,line,.2,1.2)==60,"pieces");
            else g->walls.push_back({Cx+30.,Cy+6.,90.,.2,Up+1.2,Up-1.});
            Pose p; p.x=Cx-58.; p.y=Cy+2.5; p.z=Up; p.yaw=lean; p.speed=v?speed:std::min(speed,5.);
            g->active=Vehicle(v); g->fleet[size_t(v)]=p;
            Control go; go.go=1.;
            double through=-1e9,gone=0.,still=0.; Pose was=p;
            for(int i=0;i<120*8;i++) {
                // He leans on the wall all the time: aims a little to its side of the way it runs there.
                const Pose& q=g->Player();
                size_t near=0; double best=1e9;
                for(size_t k=1;k<g->walls.size();k++) { const double away=g->walls[k].Away(q.x,q.y); if(q.z<g->walls[k].top-.4) through=std::max(through,-away); if(away<best)   // the hopper ball jumps onto it and over it
                     { best=away; near=k; } }
                if((sort && near+3>=g->walls.size()) || q.x>Cx+114.) break;
                const double wish=Wrap(double(g->walls[near].turn)+lean-q.yaw);
                go.viewYaw=Wrap(double(g->walls[near].turn)+lean); go.steer=v?std::clamp(wish*2.,-1.,1.):0.;
                g->Step(go,1./120.);
                const double d=Distance(g->Player(),was); was=g->Player();
                gone+=d; still=d<.004?still+1./120.:0.;
                if(still>=1.2) break;
            }
            need(through<0.,"through the bend",v,speed,lean,through);
            ++runs; hung+=still>=1.2; most+=gone;
            if(std::getenv("BLOCKS_SAY") && still>=1.2) std::printf("    sort %d ride %d speed %.0f lean %.2f hangs at %.1f %.1f after %.1f m\n",sort,v,speed,lean,was.x-Cx,was.y-Cy,gone);
        }
    }
    most/=runs;
    std::printf("  %s: %d runs, %d held up, %.1f m on average\n",sort==0?"along one straight block":sort==1?"along a straight row   ":"along a bending row    ",runs,hung,most);
    return hung;
}
// Every tree that grows in the open country stops him where its trunk is drawn (23 Dec: he walked straight through 1995 giants of 7 m thick, because
// their model was in no table). A new model fails here until Tools/Cuts.cpp has seen it.
static void Trees(const Game& fresh)
{
    std::set<std::string> done; int giants=0,posts=0;
    for(const flora::Plant& p:flora::Plants()) {
        const std::string model=p.model,name="SM_"+model+(model.find("tree_spook_")==0?"_foliage":"_wood"); if(model.find("tree_")!=0 || p.trunk<.12 || !done.insert(model).second) continue;
        double x=0.,y=0.; const double trunk=TrunkOf(name,x,y); const bool giant=GiantTree(name);
        // One that never goes down has no post, so it must be a wall. Every other one has a post, and that must be as thick as it is drawn (below).
        if(p.rock) need(giant,("a giant is a wall: "+model).c_str(),p.trunk,trunk);
        if(!giant) { ++posts; need(trunk>.5*p.trunk && trunk<4.*p.trunk && std::hypot(x,y)<1.6,("its trunk is known: "+model).c_str(),p.trunk,trunk,x,y); continue; }
        ++giants;
        auto g=Yard(fresh,0.,9); for(const Cut& c:*CutsOf(name)) { Block b{Cx+c.x,Cy+c.y,c.halfX,c.halfY,Up+c.high,Up+c.low}; b.turn=c.turn; b.firm=true; g->walls.push_back(b); }
        const bool lies=model.find("_dood")!=std::string::npos || model.find("_val")!=std::string::npos; int through=0; double least=1e9;
        for(int k=0;k<24;k++) {
            const double way=k*Pi/12.; Pose q; q.x=Cx-14.*std::cos(way); q.y=Cy-14.*std::sin(way); q.z=Up; q.yaw=way; g->active=Foot; g->fleet[Foot]=q; g->airborne=false;
            Control go; go.go=1.; go.boost=true; go.viewYaw=way; double near=1e9; for(int i=0;i<60*3;i++) { g->Step(go,1./60.); near=std::min(near,std::hypot(g->Player().x-Cx,g->Player().y-Cy)); }
            /* the strangler fig is hollow, and has a door */ least=std::min(least,near); through+=near<(lies?.1:.7*p.trunk);
        }
        need(through<=(lies?4:model=="tree_wurg_a"?8:0),("he does not walk into the wood: "+model).c_str(),through,least,p.trunk);
    }
    std::printf("trees: %d giants he walks round, %d trunks\n",giants,posts); need(giants>=8 && posts>=90,"the trees are there",giants,posts);
}
int main()
{
    std::mt19937 dice(7);
    auto fresh=std::make_unique<Game>();
    Shapes(dice); Finding(*fresh,dice); Alike(*fresh); Trees(*fresh);
    double far[3]; const int held[3]={Bend(*fresh,0,far[0]),Bend(*fresh,1,far[1]),Bend(*fresh,2,far[2])};
    need(held[1]<=held[0]+1 && held[2]<=held[0]+2,"nobody is held up on the joints",held[0],held[1],held[2]);
    need(far[1]>.9*far[0] && far[2]>.7*far[0],"he gets on along it",far[0],far[1],far[2]);
    // What it costs, with everything solid that the game itself brings along.
    { using Clock=std::chrono::steady_clock; int n=0; const auto t0=Clock::now();
      for(int i=0;i<400000;i++) n+=fresh->Obstructed(HomeX+(i%97)*.8-40.,HomeY+(i%89)*.8-36.,HomeZ+.2,1.1);
      std::printf("a look for walls in his house: %.0f ns (%d solid)\n",std::chrono::duration<double,std::nano>(Clock::now()-t0).count()/400000.,n); }
    if(bad) { std::printf("%d failures\n",bad); return 1; }
    std::puts("PASS  turned blocks");
}
