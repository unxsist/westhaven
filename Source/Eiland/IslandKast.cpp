// The game boxes: what falls, who catches it, and the picture in dots.
#include "IslandKast.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace
{
constexpr double Tau=6.283185307179586;
double Between(double v,double lo,double hi) { return v<lo?lo:v>hi?hi:v; }
unsigned Mix(unsigned a) { a^=a>>15; a*=0x85ebca6bu; a^=a>>13; a*=0xc2b2ae35u; return a^a>>16; }
constexpr int Tall=6;                                                       // his ride: seven dots wide, six high

// A letter a dot: K black, W white, R red, O orange, Y yellow, G green, D dark green, B blue, C light blue, N night, P purple, M pink, T brown, S grey, L skin.
constexpr const char* Letters="KWRYGBCNPMTSOLDE";
int Colour(char c) { const char* p=std::strchr(Letters,c); return p && c?int(p-Letters):-1; }

const char* const Rides[Kast::Worlds]={
    "...R...""..RRR..""..WCW..""..WWW..""RRWWWRR""R..W..R",
    "...K...""...WW..""...WWW.""RRRRRRR"".RWWWR.""..RRR..",
    ".....SS""..SSS..""RRRRRCC""RYRYRRW""RRRRRRR"".K...K.",
    "...OOO.""...OKOO""...OOOO""O.OOY..""OOOYO..""..O.O.."};
const char* const Falling[Kast::Worlds]={
    "..Y...YYY.YYYYY.YYY..Y.Y.",
    ".....OO.OOOKOOOOO.OO.....",
    ".MM..MMMM.MWMM..TT...T...",
    ".....WWW.WWGWWWGWWW.WWW.."};
const char* const Chicken="..R...WW..OWKW..WWWW..O..";
}

// In the order of Letters: black, white, red, yellow, green, blue, light blue, night, purple, pink, brown, grey, orange, skin, dark green, deep sea.
const std::uint8_t Kast::Paint[16][3]={{16,18,30},{255,255,255},{238,58,50},{255,214,44},{74,206,88},{38,110,232},{124,216,255},{20,24,74},{142,88,232},{255,112,186},{158,98,48},{150,160,176},{255,146,34},{236,176,128},{26,120,66},{16,78,138}};

int Kast::Column(int k) const { return 4+int(Mix(unsigned(k)*7919u+unsigned(world)*104729u+13u)%unsigned(Wide-8)); }

bool Kast::Begin(Game& g,const char* nook,double x)
{
    if(std::strcmp(nook,"speelkast")) return false;
    int box=std::fabs(x-LinerX-BoxX(0))<std::fabs(x-LinerX-BoxX(1))?0:1;
    if(crew[size_t(box)].here && crew[size_t(1-box)].here) return false;
    if(crew[size_t(box)].here) box=1-box;                                   // a friend stands there: the other one
    if(!Played() && quiet>1.5) { world=0; caught=0; tau=0.; done.fill(0); launch=-1.; }
    mine=box; at=0.; use=jump=false; missed=0;
    Crew& he=crew[size_t(box)]; he=Crew{}; he.here=true; he.x=he.want=box?20.:12.;
    g.hoistFrom=g.fleet[Foot]; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+BoxX(box)+(box?Aside:-Aside); g.hoistTo.y=LinerY+StandY; g.hoistTo.z=Ground; g.hoistTo.yaw=Tau*.25; g.hoist=g.hoistTime=.35; g.hoistArc=.1;
    return true;
}

void Kast::Keys(Game& g,Control& c)
{
    if(!On()) return;
    if(g.active!=Foot || g.riding>=0 || g.swim) { crew[size_t(mine)].here=false; mine=-1; return; }
    use=use || c.use; jump=jump || c.jump;
    c.use=c.jump=c.boost=c.build=false;
}

void Kast::Stop(Game& g)
{
    if(!On()) return;
    crew[size_t(mine)].here=false; mine=-1; use=jump=false;
    g.fleet[Foot].speed=g.fleet[Foot].vz=0.; g.motion.gait=0.;
}

void Kast::Beam(int box)
{
    Crew& he=crew[size_t(box&1)];
    if(he.beam<.8 || launch>=0.) return;
    he.beam=0.; ++beams; lastBy=box&1;
}

bool Kast::Step(Game& g,const Control& c,double dt)
{
    if(!On()) return false;
    if(g.active!=Foot || g.riding>=0 || g.swim) { crew[size_t(mine)].here=false; mine=-1; return false; }
    at+=dt;
    if(use && at>.4) { Stop(g); return true; }
    if(at<=.4) use=false;
    Crew& he=crew[size_t(mine)]; Pose& me=g.fleet[Foot];
    Drive(he,Between(c.steer,-1.,1.),dt);
    if(jump || c.go>.5 || c.up>.5) Beam(mine);
    jump=false;
    // Beside the box, his hand at the stick; the picture stays with the screen.
    const double x=LinerX+BoxX(mine)+(mine?Aside:-Aside),y=LinerY+StandY,yaw=Tau*.25+(mine?.62:-.62),k=1.-std::exp(-dt*14.);
    me.x+=(x-me.x)*k; me.y+=(y-me.y)*k; me.z=Ground; me.yaw+=std::remainder(yaw-me.yaw,Tau)*(1.-std::exp(-dt*11.)); me.speed=me.vz=0.; me.pitch=0.;
    g.airborne=false; g.motion.gait=0.;
    g.framing.hold=true; g.framing.x=LinerX+BoxX(mine); g.framing.y=LinerY+ScreenY; g.framing.z=ScreenZ-.03; g.framing.yaw=Tau*.25; g.framing.tilt=.10; g.framing.away=.84;
    return true;
}

void Kast::Drive(Crew& he,double side,double dt)
{
    he.v+=(side*21.-he.v)*(1.-std::exp(-dt*13.));
    he.x+=he.v*dt;
    if(he.x<3.5 || he.x>Wide-3.5) { he.x=Between(he.x,3.5,Wide-3.5); he.v=0.; }
}

void Kast::Next()
{
    ++world; caught=0; tau=0.; launch=-1.; done.fill(0); missed=0;
    for(Crew& he:crew) he.glad=9.;
}

void Kast::Fall(double dt)
{
    if(launch>=0.) { if((launch+=dt)>2.7) Next(); return; }
    tau+=dt;
    const int newest=int(std::floor((tau-1.1)/Gap()));
    if(newest>=0) done[size_t((newest+Falls/2)%Falls)]=0;                   // its place in the row is free again long before it comes round
    for(int k=std::max(0,newest-12);k<=newest;k++) {
        unsigned char& is=done[size_t(k%Falls)];
        if(is) continue;
        const double z=Drop(k); const int x=Column(k);
        for(int b=0;b<Boxes && !is;b++) {
            Crew& he=crew[size_t(b)];
            if(!he.here && Played()) continue;
            if(!Played() && b) continue;
            const double off=std::fabs(x-he.x), wide=4.5+.4*std::min(missed,4);        // the oftener he misses, the wider it catches
            if((z>High-Tall-3.5 && z<High-1. && off<wide) || (he.beam<.32 && z>1. && off<3.6)) {
                is=1; he.glad=0.; missed=0; lastX=x; lastZ=z; lastBy=b;
                if(!Played()) { caught=(caught+1)%Goal; break; }
                ++catches; if(Hen(k)) ++hens;
                if(++caught>=Goal) { launch=0.; ++launches; }
            }
        }
        if(!is && z>High-2.) { is=2; if(Played()) { ++bonks; ++missed; lastX=x; } }
    }
}

void Kast::Around(double dt)
{
    for(int b=0;b<Boxes;b++) {
        Crew& he=crew[size_t(b)]; he.beam+=dt; he.glad+=dt;
        if(b!=mine && he.here) { he.heard+=dt; if(he.heard>2.) he.here=false; const double was=he.x; he.x+=(he.want-he.x)*(1.-std::exp(-dt*9.)); he.v=(he.x-was)/std::max(1.e-4,dt); }
    }
    if(Played()) quiet=0.;
    else {
        if(quiet<=1.5 && quiet+dt>1.5) { world=0; caught=0; tau=0.; launch=-1.; done.fill(0); }
        quiet+=dt;
        if(tau>90.) { world=(world+1)%Worlds; caught=0; tau=0.; done.fill(0); }        // by itself it shows all four worlds
        // It plays by itself, not too cleverly: towards the lowest thing that is still falling.
        double low=-1.; int to=-1; for(int k=std::max(0,int((tau-1.1)/Gap())-8);k<=int((tau-1.1)/Gap());k++) if(!done[size_t(k%Falls)] && Drop(k)>low) { low=Drop(k); to=Column(k); }
        Crew& it=crew[0]; Drive(it,to<0?0.:Between((to-it.x)*.35,-.8,.8),dt);
    }
    Fall(dt);
}

void Kast::Follow(int box,double x,double clock,int its,int count)
{
    box&=1;
    if(box==mine || !(x>=0.) || !(clock>=0.) || its<0 || its>100000) return;
    Crew& he=crew[size_t(box)];
    if(!he.here) { he=Crew{}; he.here=true; he.x=x; }
    he.want=Between(x,3.5,Wide-3.5); he.heard=0.;
    clock=std::min(clock,1.e6);
    // The one who is furthest leads: his world, his clock.
    if(its>world || (its==world && clock>tau+.35 && launch<0.)) {
        if(its>world) { const int was=launches; Next(); launches=was; world=its; }
        tau=clock; done.fill(0);
        // What was already down before I came is not mine to miss.
        const int newest=int(std::floor((tau-1.1)/Gap())); for(int k=std::max(0,newest-12);k<=newest;k++) if(Drop(k)>High-Tall) done[size_t(k%Falls)]=2;
    }
    if(its==world && count>caught && count<Goal) caught=count;
}

// ---------------------------------------------------------------- the picture
void Kast::Draw()
{
    const int kind=world%Worlds; const double t=launch>=0.?tau+launch:tau;
    const auto Put=[&](int x,int y,int c) { if(c>=0 && x>=0 && x<Wide && y>=0 && y<High) dots[size_t(y*Wide+x)]=std::uint8_t(c); };
    const auto Shape=[&](const char* s,int w,int h,double cx,double top,int all=-1) {
        const int x0=int(std::lround(cx-(w-1)*.5)),y0=int(std::lround(top));
        for(int y=0;y<h;y++) for(int x=0;x<w;x++) if(const int c=Colour(s[y*w+x]);c>=0) Put(x0+x,y0+y,all>=0?all:c);
    };
    // ---- The place: night with stars, a sea, a street with houses, a jungle.
    static const int Sky[Worlds]={7,6,8,14};
    dots.fill(std::uint8_t(Sky[kind]));
    const double rush=launch>=0.?launch*launch*9.:0.;
    if(kind==0) for(int i=0;i<22;i++) { const int x=int(Mix(unsigned(i)*31u+5u)%unsigned(Wide)),y=(int(Mix(unsigned(i)*77u+9u)%unsigned(High))+int(t*(1+i%3)+rush*2.))%High; Put(x,y,i%4?11:std::fmod(t*2.+i,2.)<1.?1:3); }
    if(kind==1) {
        for(int y=High-4;y<High;y++) for(int x=0;x<Wide;x++) Put(x,y,y==High-4?(int(x+t*4.)%6<3?1:5):y<High-2?5:15);
        for(int i=0;i<3;i++) { const int x=(int(i*13+t*1.2)%(Wide+10))-5,y=2+i*3; for(int k=-3;k<=3;k++) { Put(x+k,y,1); if(k>-3 && k<2) Put(x+k,y-1,1); } }
    }
    if(kind==2) {
        for(int i=0;i<5;i++) { const int x=i*7-1,h=6+int(Mix(unsigned(i)*13u+3u)%6u); for(int y=High-2-h;y<High-2;y++) for(int k=0;k<6;k++) Put(x+k,y,((k==1 || k==4) && (High-2-y)%3==2)?(int(t+i+y)%5?3:7):7); }
        for(int x=0;x<Wide;x++) { Put(x,High-2,11); Put(x,High-1,(x+int(t*3.))%6<3?1:0); }
    }
    if(kind==3) {
        for(int i=0;i<6;i++) { const int x=2+i*6,y=High-9-int(Mix(unsigned(i)*17u+1u)%4u); for(int k=-3;k<=3;k++) { Put(x+k,y+std::abs(k)/2,4); if(std::abs(k)<2) Put(x+k,y-1,4); } for(int q=y+1;q<High-1;q++) Put(x,q,10); }
        for(int x=0;x<Wide;x++) { Put(x,High-1,4); if((x*7+3)%5==0) Put(x,High-2,4); }
    }
    // ---- What falls; what he missed bounces away once.
    if(launch<0.) {
        const int newest=int(std::floor((tau-1.1)/Gap()));
        for(int k=std::max(0,newest-14);k<=newest;k++) {
            const int is=done[size_t(k%Falls)]; double z=Drop(k); if(is==1) continue;
            double x=Column(k);
            if(is==2) { const double u=(z-(High-2.))/Pace(); if(u>.8) continue; z=High-2.-14.*u*(1.-u); x+=(k%2?9.:-9.)*u; if(int(u*16.)%2) continue; }
            Shape(Hen(k)?Chicken:Falling[kind],5,5,x,z-4.);
        }
    }
    // ---- The rides: his own, and that of whoever stands at the other box, with a flag of its own colour.
    for(int b=Boxes-1;b>=0;b--) {
        const Crew& he=crew[size_t(b)]; if(!he.here && (Played() || b)) continue;
        const double bob=he.glad<.45?-2.6*std::sin(he.glad/.45*(Tau*.5)):0.; double top=High-Tall-(kind==1?1.2+.6*std::sin(t*3.):1.)+bob;
        if(launch>=0.) top-=std::max(0.,launch-.35)*std::max(0.,launch-.35)*9.;
        if(he.beam<.32 && launch<0.) for(int y=0;y<int(top);y++) for(int q=-2;q<=2;q++) if((y+q+int(he.beam*60.))%2==0) Put(int(std::lround(he.x))+q,y,b?9:3);
        Shape(Rides[kind],7,Tall,he.x,top);
        if(crew[0].here && crew[1].here) { const int fx=int(std::lround(he.x)),fy=int(std::lround(top)); Put(fx,fy-1,b?9:3); Put(fx,fy-2,b?9:3); Put(fx+1,fy-2,b?9:3); }
        // Fire under it: a little while it flies, a lot when it goes.
        if(kind==0 || launch>=.2) { const int lick=launch>=.2?4+int(t*20.)%3:1+int(t*12.)%2; for(int y=0;y<lick;y++) for(int q=-1;q<=1;q++) if(y<lick-std::abs(q)) Put(int(std::lround(he.x))+q,int(std::lround(top))+Tall+y,y?12:3); }
    }
    // ---- What they have: eight little lamps on top.
    for(int i=0;i<Goal;i++) { const int c=launch>=0.?(int(launch*14.)+i)%6+2:i<caught?3:0; for(int k=0;k<2;k++) Put(4+i*3+k,0,c); }
    if(launch>=0.) for(int i=0;i<26;i++) { const double a=i*2.4,r=launch*(7.+i%5*2.4); Put(int(Wide*.5+std::cos(a)*r*1.3),int(High*.55+std::sin(a)*r),2+(i%8==5?1:i%8)); }
    // ---- Nobody there: a hand of dots that waves him in.
    if(!Played() && std::fmod(tau,4.)>2.2) { static const char* const Hand=".W.W.W.W.""WLWLWLWLW""WLWLWLWLW""WLLLLLLLW"".WLLLLLW.""..WWWWW.."; Shape(Hand,9,6,Wide*.5+1.6*std::sin(tau*9.),8.); }
}
}
