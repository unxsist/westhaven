#include "IslandSim.h"
#include "IslandTraffic.h"
#include <cstdlib>

// The rules of winter and Christmas. See IslandKerst.h.
namespace island
{
namespace
{
constexpr double Pi=3.14159265358979323846;
double Far(double ax,double ay,double bx,double by) { return std::hypot(ax-bx,ay-by); }
}

// ---- When it is ----------------------------------------------------------------------------------------------------------------
bool Yule::Sane(int year,int month,int day)
{
    if(year<2024 || year>2099 || month<1 || month>12 || day<1) return false;
    static constexpr int Days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    const bool leap=(year%4==0 && year%100!=0) || year%400==0;
    return day<=Days[month-1]+(month==2 && leap?1:0);
}
bool Yule::Season(int year,int month,int day)
{
    return Sane(year,month,day) && ((month==12 && day>=10) || (month==1 && day<=6));
}
bool Yule::Eve(int year,int month,int day) { return Sane(year,month,day) && month==12 && day==31; }

void Yule::Calendar(Game& g,int year,int month,int day,int hour)
{
    season=Season(year,month,day);
    holy=Sane(year,month,day) && month==12 && (day==24 || day==25);
    eve=Eve(year,month,day) || (Sane(year,month,day) && month==1 && day==1 && hour>=0 && hour<4);
    if(g.weather.winter==Dressed()) return;
    g.weather.Winter(Dressed());
    // In those weeks the game begins with snow falling: that is the first thing he sees.
    if(Dressed() && g.time<8. && g.weather.now==Climate::Sunny) g.weather.Set(Climate::Snow,g.weather.hour);
}

// The bell knows three words, but he only ever hears two: there is Christmas now, or there is not.
void Yule::Pull(Game& g)
{
    const bool want=!Dressed();
    lever=want==season?Lever::Auto:want?Lever::On:Lever::Off;
    rung++;
    g.weather.Winter(want);
    if(want && g.weather.now!=Climate::Snow) { g.weather.now=Climate::Snow; g.weather.hold=150.; }
    // Going, it goes at once: no more flakes, blue sky, and in a few seconds everything is green. It used to take minutes to
    // melt, and whoever rang the bell thought that it did not work.
    if(!want) {
        if(g.weather.now==Climate::Snow || g.weather.snow>.02) { g.weather.now=Climate::Sunny; g.weather.hold=180.; g.weather.rush=6.; }
        g.weather.thaw=12.;
    } else g.weather.thaw=0.;
    g.sound=Cue::Chime;
}

std::string Yule::Save() const
{
    return std::to_string(int(lever))+","+std::to_string(total);
}
void Yule::Load(const std::string& words)
{
    lever=Lever::Auto; total=0;
    const char* at=words.c_str();
    char* end=nullptr;
    const long how=std::strtol(at,&end,10);
    if(end==at) return;
    if(how>=0 && how<=2) lever=Lever(how);
    if(*end!=',') return;
    const char* next=end+1;
    const long long many=std::strtoll(next,&end,10);
    if(end!=next && many>=0 && many<=100000000) total=int(many);
}

double Yule::Chance() { luck^=luck<<13; luck^=luck>>17; luck^=luck<<5; return (luck&0xffffff)/double(0x1000000); }

void Yule::Restart()
{
    gifts.clear(); balls.clear(); splats.clear();
    now={}; calm=70.; pause=arm=0.;
    for(Snowman& m:men) { m.wobble=m.push=0.; m.hat=-1.; m.hits=0; }
}

// ---- Presents ------------------------------------------------------------------------------------------------------------------
int Yule::HouseAt(double x,double y) const
{
    for(int i=0;i<int(houses.size());i++) if(const House& h=houses[i];std::abs((x-h.x)*h.turn.c+(y-h.y)*h.turn.s)<=h.halfX+.3 && std::abs((y-h.y)*h.turn.c-(x-h.x)*h.turn.s)<=h.halfY+.3) return i;
    return -1;
}

void Yule::Drop(Game& g)
{
    if(pause>0.) return;
    pause=.26;
    const Pose& me=g.Player();
    const double back=2.4, c=std::cos(me.yaw), s=std::sin(me.yaw);
    Gift gift;
    const double aside=(dropped%2?1.:-1.)*1.5;
    gift.x=me.x-c*back-s*aside; gift.y=me.y-s*back+c*aside; gift.z=me.z+1.3;
    // Over the side with a little throw. On the ground he sets them down beside him.
    gift.vx=c*me.speed*.55-s*aside*1.1; gift.vy=s*me.speed*.55+c*aside*1.1; gift.vz=g.airborne?1.2:2.4;
    gift.yaw=me.yaw+dropped*1.7; gift.look=dropped%4; gift.swing=dropped*.9;
    if(g.airborne) Aim(g,gift);
    if(int(gifts.size())>=MostGifts) {
        // The one that has been lying longest makes room.
        size_t old=0;
        for(size_t i=1;i<gifts.size();i++) if(gifts[i].rest>gifts[old].rest) old=i;
        gifts.erase(gifts.begin()+long(old));
    }
    gifts.push_back(gift);
    dropped++; total++;
}

// From the air every present goes ahead of him, so that he sees it sail down, land and light the house: to a roof that lies in his way,
// rather one that has none yet, and only when nothing stands between.
void Yule::Aim(const Game& g,Gift& p) const
{
    const Pose& me=g.Player();
    const double c=std::cos(me.yaw), s=std::sin(me.yaw), v=std::max(0.,me.speed);
    double best=1.e9;
    for(const Block& b:g.walls) {
        const double dx=b.x-me.x, dy=b.y-me.y, on=dx*c+dy*s, off=std::abs(dy*c-dx*s);
        if(b.firm || on<14. || on>290. || off>34.+.18*on || b.deck || b.halfX<2.6 || b.halfY<2.6 || b.halfX>60. || b.halfY>60. || b.top>me.z-4. || b.top<2.5) continue;
        if(b.top-Terrain(b.x,b.y)<3.2) continue;
        const double high=me.z-b.top, time=std::clamp(2.3+high*.034-std::max(0.,v-30.)*.022,2.4,5.2), want=std::min(v*time+46.,235.);
        double score=std::abs(on-want)+1.1*off;
        score+=1.6*std::max(0.,v*time+14.-on);                                        // he would be past it before it is down
        if(HouseAt(b.x,b.y)>=0) score+=75.;
        for(const Gift& q:gifts) if(!q.landed && q.flight>0. && b.Touches(q.tx,q.ty,1.e-9)) score+=60.;
        if(score>=best || score>130.) continue;
        double x, y;
        { Block core=b; core.halfX*=.45; core.halfY*=.45; core.Nearest(p.x,p.y,x,y); }
        if(std::abs(g.Floor(x,y,me.z)-b.top)>.15) continue;                            // something else stands on it
        Gift q=p; q.flight=time; q.fx=p.x; q.fy=p.y; q.fz=p.z; q.tx=x; q.ty=y; q.tz=b.top;
        bool free=true;
        for(int k=1;free && k<16;k++) { const auto at=Sail(q,k/17.); free=!g.Obstructed(at.x,at.y,at.z-.2,.5,1.4); }
        if(free) { best=score; p=q; }
    }
}

Yule::Flight Yule::Sail(const Gift& p,double u)
{
    // Fast ahead and down at first, slower and slower under the open cloth.
    const double along=1.-std::pow(1.-u,1.6), down=1.-std::pow(1.-u,1.45);
    return {p.fx+(p.tx-p.fx)*along,p.fy+(p.ty-p.fy)*along,p.fz+(p.tz-p.fz)*down+9.*u*(1.-u)*(1.-u),0.,0.};
}

void Yule::Fall(Game& g,Gift& p,double dt)
{
    p.age+=dt;
    if(p.landed) { p.rest+=dt; return; }
    const double was=p.z;
    if(p.flight>0.) {
        const double u=std::min(1.,p.age/p.flight);
        const Flight at=Sail(p,u);
        p.x=at.x; p.y=at.y; p.z=at.z; p.open=std::clamp(u*4.-.6,0.,1.);
        if(u<1.) return;
        p.flight=p.vx=p.vy=p.vz=0.;
    } else {
    const double low=g.Floor(p.x,p.y,p.z);
    // A short drop, then the cloth opens: from then on it sails down at an easy pace.
    if(p.age>.45 && p.z-low>3.) p.open=std::min(1.,p.open+dt*2.6);
    const double sink=p.open>0.?-(8.-5.2*p.open):-30.;
    p.vz=p.open>0.?p.vz+(sink-p.vz)*std::min(1.,dt*(2.+4.*p.open)):p.vz-9.8*dt;
    const Breeze air=g.Wind(p.z);
    const double drag=.25+1.9*p.open;
    double wantX=air.x*.12*p.open, wantY=air.y*.12*p.open;
    // It has a feeling for chimneys: a roof close by, lower than itself, draws it in. So a present nearly always finds a house.
    if(p.his) { wantX=std::clamp((p.tx-p.x)*.8,-7.,7.); wantY=std::clamp((p.ty-p.y)*.8,-7.,7.); }
    else if(p.open>.2 && p.z-Terrain(p.x,p.y)>3.) {
        double best=26., toX=0., toY=0.;
        g.crash.Walls(g.walls).Near(p.x,p.y,26.,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(b.top>p.z-.5 || b.halfX<2.6 || b.halfY<2.6 || b.halfX>60. || b.halfY>60. || b.deck) return;
            const double ground=Terrain(b.x,b.y);
            if(b.top-ground<3.2 || b.top<2.5) return;
            double inX, inY;
            { Block core=b; core.halfX-=1.3; core.halfY-=1.3; core.Nearest(p.x,p.y,inX,inY); }
            // Reached before it is down there? And rather one that has none yet.
            double away=Far(p.x,p.y,inX,inY);
            if(away>1.+(p.z-b.top)*1.7) return;
            if(HouseAt(b.x,b.y)>=0) away+=9.;
            if(away<best) { best=away; toX=inX-p.x; toY=inY-p.y; }
        });
        if(best<26.) { const double d=std::max(1.,std::hypot(toX,toY)); wantX+=toX/d*4.6; wantY+=toY/d*4.6; if(std::hypot(toX,toY)<1.) { wantX=toX*2.; wantY=toY*2.; } }
    }
    p.vx+=(wantX-p.vx)*std::min(1.,drag*dt); p.vy+=(wantY-p.vy)*std::min(1.,drag*dt);
    const double nx=p.x+p.vx*dt, ny=p.y+p.vy*dt;
    if(!g.Obstructed(nx,ny,p.z+.1,.25,.4)) { p.x=nx; p.y=ny; } else { p.vx*=-.2; p.vy*=-.2; }
    p.z+=p.vz*dt;
    }
    const double floor=g.Floor(p.x,p.y,std::max(p.z,was)+.1);
    const bool sea=floor<0.;
    const double rest=sea?.05:floor;
    if(p.z<=rest) {
        p.z=rest; p.vx=p.vy=p.vz=0.; p.landed=true; p.wet=sea;
        landings++; lastX=p.x; lastY=p.y; lastZ=p.z;
        // On a roof? Then that house gets its lights.
        int found=-1; double low_=1.e9;
        g.crash.Walls(g.walls).Near(p.x,p.y,.5,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(b.Touches(p.x,p.y,.05) && std::abs(b.top-p.z)<.4 && !b.deck && b.halfX>=2.2 && b.halfY>=2.2 && b.top-Terrain(b.x,b.y)>2.8 && b.halfX*b.halfY<low_) { found=i; low_=b.halfX*b.halfY; }
        });
        if(found>=0) {
            const Block b=g.walls[size_t(found)];
            p.roof=true; roofs++;
            p.house=HouseAt(b.x,b.y);
            if(p.house<0) {
                if(int(houses.size())>=MostHouses) { houses.erase(houses.begin()); for(Gift& q:gifts) q.house--; }
                houses.push_back({b.x,b.y,b.halfX,b.halfY,b.top,Terrain(b.x,b.y),0.,b.turn});
                p.house=int(houses.size())-1;
            }
        }
    }
}

// ---- Snow ----------------------------------------------------------------------------------------------------------------------
bool Yule::Snowy(const Game& g) const
{
    const Pose& me=g.Player();
    if(g.active!=Foot || g.swim) return false;
    // Not in a room: there is a roof over his head and a floor that is not the land.
    if(g.Roof(me.x,me.y,me.z)<me.z+9. && me.z>Surface(me.x,me.y)+.02) return false;
    // And only where he can bend down for it: not under his parachute, and not in space, which is higher than any mountain.
    if(me.z>Surface(me.x,me.y)+400. || me.z>g.Floor(me.x,me.y,me.z+.3)+1.5) return false;
    return Surface(me.x,me.y)>.2 && std::max(g.weather.white,Snowfield(me.x,me.y,me.z))>.4;
}

void Yule::Throw(Game& g,double yaw)
{
    if(arm>.45 || balls.size()>40) return;
    const Pose& me=g.fleet[Foot];
    // Towards where he looks. A snowman nearly in line gets it for sure: it is no test of his aim.
    double to=yaw, speed=15., rise=4.6;
    double best=.42;
    for(const Snowman& m:men) if(Stands(m)) {
        const double d=Far(me.x,me.y,m.x,m.y);
        if(d<2.2 || d>24. || std::abs(m.z-me.z)>6.) continue;
        const double off=std::abs(Wrap(std::atan2(m.y-me.y,m.x-me.x)-yaw));
        if(off<best) { best=off; to=std::atan2(m.y-me.y,m.x-me.x); const double t=d/speed; rise=std::clamp((m.z+1.25-me.z-1.25)/t+4.9*t,-2.,14.); }
    }
    const double c=std::cos(to), s=std::sin(to);
    balls.push_back({me.x+c*.5-s*.22,me.y+s*.5+c*.22,me.z+1.25,c*speed+std::cos(me.yaw)*me.speed*.5,s*speed+std::sin(me.yaw)*me.speed*.5,rise,0.,0});
    g.fleet[Foot].yaw=to;
    thrown++; arm=1.;
}

bool Yule::Wet(const Game& g,double x,double y,double z) { return std::max(g.weather.white,Snowfield(x,y,z))<=.4; }

void Yule::Lob(Game& g,double yaw,int many,double helps)
{
    if(arm>.45 || balls.size()>40) return;
    const Pose& me=g.fleet[Foot]; double to=yaw, speed=16., rise=3.6, best=helps;
    for(const Company::Friend& f:g.company.all) if(f.here && !f.guest) {
        const double d=Far(me.x,me.y,f.x,f.y); if(d<1. || d>30. || std::abs(f.z-me.z)>7.) continue;
        const double off=std::abs(Wrap(std::atan2(f.y-me.y,f.x-me.x)-yaw)); if(off>=best) continue;
        // Where he will be by then.
        const double t=std::max(.12,(d-.4)/speed), x=f.x+f.vx*t*.8, y=f.y+f.vy*t*.8;
        best=off; to=std::atan2(y-me.y,x-me.x); rise=std::clamp((f.z+.85-me.z-1.25)/t+4.9*t,-3.,14.);
    }
    for(int k=0;k<many;k++) {
        const double a=to+(k==1?.10:k==2?-.10:0.), c=std::cos(a), s=std::sin(a);
        balls.push_back({me.x+c*.5-s*.22,me.y+s*.5+c*.22,me.z+1.25,c*speed,s*speed,rise+(k?.3:0.),0.,0});
    }
    g.fleet[Foot].yaw=to; thrown++; arm=1.;
}

void Yule::Burst(const Snowball& b,bool mild)
{
    burst++;
    if(splats.size()>=24) splats.erase(splats.begin());
    splats.push_back({b.x,b.y,b.z,0.,mild});
}

void Yule::Fly(Game& g,Snowball& b,double dt)
{
    b.age+=dt; b.vz-=9.8*dt;
    b.x+=b.vx*dt; b.y+=b.vy*dt; b.z+=b.vz*dt;
    if(b.age>6.) { b.age=1.e3; return; }
    for(Snowman& m:men) if(Stands(m) && Far(b.x,b.y,m.x,m.y)<.72 && b.z>m.z && b.z<m.z+2.3) {
        m.wobble=1.; m.push=std::atan2(b.vy,b.vx); m.hits++;
        if(m.hat<0.) { m.hat=0.; hats++; }
        Burst(b,false); b.age=1.e3; return;
    }
    // Never on somebody's nose: a good step before him it falls apart in powder. He laughs, and throws one at a snowman himself.
    if(b.from==0 && b.age>.1 && someone) {
        const double v=std::max(1.,std::hypot(b.vx,b.vy));
        const int who=someone(b.x+b.vx/v*1.1,b.y+b.vy/v*1.1,b.z,1.0);
        if(who>=0) {
            Burst(b,true); b.age=1.e3;
            laughs++; amused=who; amusedX=b.x+b.vx/v*1.6; amusedY=b.y+b.vy/v*1.6; amusedZ=b.z;
            const Snowman* near=nullptr; double least=26.;
            for(const Snowman& m:men) if(Stands(m)) if(const double d=Far(amusedX,amusedY,m.x,m.y);d<least && d>2.) { least=d; near=&m; }
            // No snowman about? Then a high one over his head, into the snow behind him.
            const Pose& me=g.Player();
            const double tx=near?near->x:me.x+(me.x-amusedX)*.8+1.5, ty=near?near->y:me.y+(me.y-amusedY)*.8+1.5, tz=near?near->z+1.3:me.z;
            const double d=Far(amusedX,amusedY,tx,ty), t=near?std::max(.5,d/14.):std::max(1.35,d/9.);
            balls.push_back({amusedX+(tx-amusedX)/std::max(1.,d)*.6,amusedY+(ty-amusedY)/std::max(1.,d)*.6,amusedZ+.3,(tx-amusedX)/t,(ty-amusedY)/t,(tz-amusedZ-.3)/t+4.9*t,-.7,1});
            return;
        }
    }
    // Playing together: one that reaches a friend, or one of a friend that reaches him (from 2), is powder and a laugh as well.
    if(!g.company.Alone()) {
        const Pose& me=g.fleet[Foot];
        if((b.from==0 && b.age>.05 && g.company.Struck(b.x,b.y,b.z,-1)>=0) || (b.from==2 && b.age>.15 && g.active==Foot && b.z>me.z-.2 && b.z<me.z+1.6 && Far(b.x,b.y,me.x,me.y)<.75)) {
            if(b.from==2) hit++; else { struck++; struckWho=g.company.Struck(b.x,b.y,b.z,-1); }
            Burst(b,true); b.age=1.e3; return;
        }
    }
    if(b.z<=g.Floor(b.x,b.y,b.z+.5) || g.Obstructed(b.x,b.y,b.z,.05,.1)) { Burst(b,false); b.age=1.e3; }
}

int Yule::AddSnowman(double x,double y,double z,double yaw,bool dressed) { men.push_back({x,y,z,yaw}); men.back().dressed=dressed; return int(men.size())-1; }

// ---- The big things ------------------------------------------------------------------------------------------------------------
bool Yule::Free(const Game& g) const
{
    return g.run==Run::Free && g.call.stage==0 && !g.space.Busy() && !g.toybox.open && !g.Splashing() && g.riding<0 && !g.Hauled();
}

bool Yule::Clear(const Game& g,double x,double y,double z) const
{
    const Pose& me=g.Player();
    const double ez=me.z+2.6, whole=Far(me.x,me.y,x,y);
    for(double d=9.;d<std::min(whole-20.,520.);d+=d<120.?6.:20.) {
        const double u=d/whole, px=me.x+(x-me.x)*u, py=me.y+(y-me.y)*u, pz=ez+(z-ez)*u;
        if(Terrain(px,py)>pz || (d<200. && g.Obstructed(px,py,pz-.5,.4,1.))) return false;
    }
    return true;
}

// Everything is put where his camera looks, and only when he can see it from there.
bool Yule::Fits(const Game& g,Wonder what,Happening& out)
{
    const Pose& me=g.Player();
    out={}; out.what=what; out.seed=int(Chance()*1000.);
    const double hour=g.weather.hour, eye=look<1.e8?look:me.yaw;
    const bool day=hour>6.8 && hour<20.2, fine=g.weather.rain<.2 && g.weather.mist<.35 && g.weather.snow<.5;
    struct Spot { double x,y; }; std::vector<Spot> boats;
    const auto sea=[&](double r,double wide,double deep) {
        for(int k=0;k<9;k++) {
            const double a=eye+((k+1)/2)*(k%2?1.:-1.)*.2, x=me.x+std::cos(a)*r, y=me.y+std::sin(a)*r;
            bool open=true;
            // Deep enough all the way that they swim, which is across before him, and never against the side of the big ship.
            for(double e=-1.;open && e<1.1;e+=.25) for(double w:{-.2,.2}) {
                const double u=x-std::sin(a)*wide*e+std::cos(a)*wide*w, v=y+std::cos(a)*wide*e+std::sin(a)*wide*w;
                open&=Terrain(u,v)<-deep && !(std::abs(u-LinerX)<62. && std::abs(v-LinerY)<LinerLong*.5+34.);
            }
            // No boat sails there as long as it lasts: their course is known.
            if(open && boats.empty()) for(int j=0;j<SeaCount;j++) for(double t=0.;t<=30.;t+=3.) { const Pose b=SeaTraffic(j,g.time+t).pose; boats.push_back({b.x,b.y}); }
            for(size_t j=0;open && j<boats.size();j++) open=Far(boats[j].x,boats[j].y,x,y)>wide*.75+9.;
            if(open && Clear(g,x,y,1.5)) { out.x=x; out.y=y; out.yaw=a+Pi*.5; return true; }
        }
        return false;
    };
    const auto ahead=[&](double r) { out.x=me.x+std::cos(eye)*r; out.y=me.y+std::sin(eye)*r; };
    switch(what) {
    case Wonder::Whale: out.span=26.; return day && me.z<60. && me.z>-1.2 && (sea(78.,36.,4.5) || sea(98.,36.,4.5) || sea(120.,38.,4.5) || sea(150.,40.,4.5) || sea(190.,42.,4.5) || sea(240.,44.,4.5));
    case Wonder::Dolphins: out.span=30.; return day && me.z<60. && me.z>-1.2 && (sea(38.,30.,2.6) || sea(48.,30.,2.6) || sea(60.,32.,2.6) || sea(76.,34.,2.6) || sea(96.,36.,2.6) || sea(125.,38.,2.6));
    // The heart is as big as a street, and stands above the trees but not over his head.
    case Wonder::Planes: out.span=34.; out.yaw=eye+Pi*.5; ahead(460.); out.z=me.z+88.; return day && fine && me.z<140. && Terrain(out.x,out.y)<me.z+30. && Clear(g,out.x,out.y,out.z-62.);
    case Wonder::Balloons: {
        out.span=150.; out.yaw=eye+(out.seed%2?1.:-1.)*Pi*.5; ahead(300.); out.z=std::max(Terrain(out.x,out.y),0.);
        if(!fine || !((hour>5.6 && hour<10.) || (hour>17. && hour<20.)) || me.z>200. || out.z>me.z+45.) return false;
        for(int k=0;k<6;k++) for(double s:{0.,1.}) { const double a=k*2.4+out.seed, r=26.+k*13., x=out.x+std::cos(a)*r+std::cos(out.yaw)*70.*s, y=out.y+std::sin(a)*r+std::sin(out.yaw)*70.*s; if(g.Obstructed(x,y,std::max(0.,Terrain(x,y))+2.+s*60.,9.,30.)) return false; }
        return Clear(g,out.x,out.y,std::max(out.z,me.z)+38.);
    }
    case Wonder::Engine: out.span=30.; out.x=StationX; out.y=StationY; out.yaw=Pi; return Far(me.x,me.y,StationX,StationY)<170.;
    case Wonder::Circus: out.span=112.; out.x=TownX; out.y=TownY; return day && Far(me.x,me.y,TownX,TownY)<120.;
    // It stands opposite the sun: only when that is where he looks (the turn of the sun is the one of IslandWeather.cpp).
    case Wonder::Rainbow: {
        out.span=45.; out.yaw=(-112.+184.*(hour-6.25)/12.5)*Pi/180.+Pi;
        ahead(400.);
        return day && g.weather.Sun()>.1 && g.weather.bow<.05 && fine && g.weather.snow<.05 && std::abs(std::remainder(out.yaw-eye,2.*Pi))<.6 && Clear(g,out.x,out.y,me.z+45.);
    }
    case Wonder::Santa: {
        out.span=31.; out.yaw=eye;
        if(!Dressed() || !(holy || hour<6.6 || hour>17.) || std::abs(me.speed)>4. || me.z>Terrain(me.x,me.y)+30. || g.Roof(me.x,me.y,me.z)<me.z+40.) return false;
        // A piece of free ground before him, under the open sky.
        bool found=false;
        // (At first only where he can walk to in a straight line; the car on his drive may stand in between everywhere.)
        for(bool straight:{true,false}) for(double r:{8.,6.,11.}) for(int k=0;k<7 && !found;k++) {
            const double a=eye+((k+1)/2)*(k%2?1.:-1.)*.3, x=me.x+std::cos(a)*r, y=me.y+std::sin(a)*r, f=g.Floor(x,y,me.z+2.);
            if(Surface(x,y)<.4 || std::abs(f-me.z)>1.2 || g.Obstructed(x,y,f+.4,1.1,1.6) || g.Roof(x,y,f+.5)<f+30.) continue;
            bool shut=false; for(double d=.6;straight && d<r-.3 && !shut;d+=.3) shut=g.Hits(me,me.x+std::cos(a)*d,me.y+std::sin(a)*d,me.z+.1,.3,true);
            if(shut) continue;
            found=true; out.tx=x; out.ty=y;
        }
        if(!found) return false;
        // Low when it can be, higher when there are houses or trees in his way.
        for(double lift:{0.,5.,11.,16.,22.,30.}) for(double bend:{1.,1.4}) for(double from:{1.,-1.}) {
            out.side=from; out.wide=bend; out.x=me.x; out.y=me.y; out.z=me.z+lift;
            bool free=true;
            // First in big steps, which is enough to find most houses, and only then in small ones.
            for(double step:{2.,.4}) for(double t=0.;free && t<=out.span;t+=step) { const Flight f=SantaAt(out,t); free=Terrain(f.x,f.y)<f.z-5. && !g.Obstructed(f.x,f.y,f.z-2.5,6.,8.); }
            int seen=0;
            for(double t:{4.6,6.,7.6}) { const Flight f=SantaAt(out,t); seen+=free && Clear(g,f.x,f.y,f.z); }
            if(seen>1) return true;
        }
        return false;
    }
    default: return false;
    }
}

Yule::Flight Yule::SantaAt(const Happening& n,double age)
{
    // Ahead of him, to his right, and above his feet, at the seconds in the first column.
    static constexpr double Way[][4]={{0.,122.,-190.,32.},{4.2,74.,-46.,11.5},{6.6,64.,8.,8.5},{9.2,76.,62.,11.},{12.,118.,80.,16.},{15.,132.,14.,15.},{17.4,78.,-9.,11.5},{19.3,28.,0.,10.},{21.2,-32.,3.,13.5},{25.,-170.,-6.,42.},{31.,-430.,-30.,125.}};
    constexpr int Last=int(sizeof Way/sizeof Way[0])-1;
    const auto at=[&](double t,double* p) {
        int i=0; while(i<Last-1 && Way[i+1][0]<t) i++;
        const double span=Way[i+1][0]-Way[i][0], u=std::clamp((t-Way[i][0])/span,-.2,1.2);
        for(int k=0;k<3;k++) {
            const auto slope=[&](int j) { const int a=std::max(0,j-1), b=std::min(Last,j+1); return (Way[b][k+1]-Way[a][k+1])/(Way[b][0]-Way[a][0])*span; };
            const double a=Way[i][k+1], b=Way[i+1][k+1], m=slope(i), q=slope(i+1);
            p[k]=(2*u*u*u-3*u*u+1)*a+(u*u*u-2*u*u+u)*m+(3*u*u-2*u*u*u)*b+(u*u*u-u*u)*q;
        }
    };
    double p[3], s[3]; at(age,p); at(age+.05,s);
    const double c=std::cos(n.yaw), w=std::sin(n.yaw); double dx=0., dy=0.;
    // In a wide bend he comes in further away, and still right over him at the end.
    const auto bend=[&](double t) { const double u=std::clamp((t-15.)/4.3,0.,1.); return n.wide+(1.-n.wide)*u*u*(3.-2.*u); };
    const double now2=bend(age), soon=bend(age+.05);
    dx=s[0]*soon-p[0]*now2; dy=s[1]*soon-p[1]*now2; p[0]*=now2; p[1]*=now2;
    p[1]*=n.side; dy*=n.side;
    return {n.x+c*p[0]-w*p[1],n.y+w*p[0]+c*p[1],n.z+p[2],n.yaw+std::atan2(dy,dx),std::atan2(s[2]-p[2],std::hypot(dx,dy))};
}

void Yule::Begin(Game& g,Wonder what)
{
    // For a picture he may stand with his back to it: then it comes a little beside him.
    Happening next; const double was=look;
    if(look>1.e8) look=g.Player().yaw;
    const double ahead=look;
    for(double turn:{0.,.4,-.4,.8,-.8,1.3,-1.3}) { look=ahead+turn; if(Fits(g,what,next)) break; }
    look=was;
    Start(g,next);
}

void Yule::Start(Game& g,const Happening& h)
{
    const Wonder what=h.what;
    idle=0; now=h; now.age=0.; if(now.span<=0.) now.span=30.;
    happened++; latest=1u<<unsigned(what); done|=latest;
    if(what==Wonder::Rainbow) { g.weather.bowTime=40.; g.weather.bowShown=true; }     // it comes up by itself, gently; the voice is ours
}

// A present from his brother comes down where he sees it and gets to it by himself: a few steps ahead, on open ground as high as he is, with nothing over it.
bool Yule::Cadeau(Game& g,int van)
{
    const Pose& me=g.Player(); const bool walks=g.active==Foot; const double eye=look<1.e8?look:me.yaw;
    // His own rides stand about as well: nothing comes down on one, or behind it.
    const auto parked=[&](double x,double y,double z) {
        for(int i=1;i<VehicleCount;i++) if(g.present[size_t(i)] && i!=int(g.active) && std::abs(g.fleet[size_t(i)].z-z)<4.) {
            const Pose& r=g.fleet[size_t(i)]; const double c=std::cos(r.yaw), n=std::sin(r.yaw), half=ModelAt(g.model[size_t(i)]).length*.5, along=(x-r.x)*c+(y-r.y)*n, side=std::abs((y-r.y)*c-(x-r.x)*n);
            if(std::hypot(std::max(0.,std::abs(along)-half),side)<std::clamp(half*(ModelAt(g.model[size_t(i)]).kind==Kind::Plane?1.35:.5),1.7,14.)) return true;      // a plane has wings
        }
        return false;
    };
    if(!Free(g) || g.airborne || std::abs(me.speed)>(walks?7.:3.) || std::abs(me.z-Terrain(me.x,me.y))>1.2) return false;
    for(const double far:{walks?6.5:13.,walks?9.:17.}) for(const double turn:{0.,.35,-.35,.8,-.8}) {
        const double x=me.x+far*std::cos(eye+turn), y=me.y+far*std::sin(eye+turn), ground=Terrain(x,y);
        if(ground<.6 || std::abs(ground-me.z)>1.6 || g.Obstructed(x,y,ground+.3,1.3,3.) || g.Floor(x,y,ground+26.)>ground+.6) continue;
        bool open=true; double was=me.z; const int parts=int(std::ceil(far/.4));              // the way to it: nothing to walk round, no step, no ditch
        for(int i=1;i<=parts && open;i++) { const double u=double(i)/parts, wx=me.x+(x-me.x)*u, wy=me.y+(y-me.y)*u, low=g.Floor(wx,wy,was+.5); open=std::abs(low-was)<.32 && !g.Obstructed(wx,wy,low+.34,.42,1.) && !parked(wx,wy,low); was=low; }      // tall 1: a low deck counts as well
        if(!open) continue;
        Gift p; p.x=x; p.y=y; p.z=ground+22.; p.yaw=eye; p.look=van%4; p.swing=1.; p.his=true; p.tx=x; p.ty=y; p.van=van; gifts.push_back(p); return true;
    }
    return false;
}

void Yule::Step(Game& g,const Control& c,double dt)
{
    tooted=c.horn?0.:tooted+dt;
    pause=std::max(0.,pause-dt); arm=std::max(0.,arm-dt*1.9);
    if(c.horn && g.active==Foot && !g.toybox.open && Snowy(g)) Throw(g,c.viewYaw);
    for(Gift& p:gifts) Fall(g,p,dt);
    // They lie there until he has gone far away, and never longer than some minutes.
    const Pose& me=g.Player();
    std::erase_if(gifts,[&](const Gift& p) { return p.landed && (p.rest>(p.his?900.:240.) || (p.rest>20. && Far(p.x,p.y,me.x,me.y)>700.)); });
    // The one from the Kerstman is for him: it opens as soon as he is there.
    std::erase_if(gifts,[&](const Gift& p) {
        if(!p.his || !p.landed || p.rest<.4 || std::abs(p.z-me.z)>2.5 || Far(p.x,p.y,me.x,me.y)>(g.active==Foot?1.9:3.6)) return false;
        if(p.van>=0) gaf=p.van;
        unwrapped++; openX=p.x; openY=p.y; openZ=p.z; g.rings+=5; return true;
    });
    for(House& h:houses) h.age+=dt;
    // In small steps: at a low frame rate a ball still does not go through anything.
    const int parts=std::max(1,int(std::ceil(dt*60.)));
    for(int k=0;k<parts;k++) for(size_t i=0;i<balls.size();i++) { Snowball b=balls[i]; if(b.age<100.) Fly(g,b,dt/parts); balls[i]=b; }
    std::erase_if(balls,[](const Snowball& b) { return b.age>100.; });
    for(Splat& s:splats) s.age+=dt;
    std::erase_if(splats,[](const Splat& s) { return s.age>1.4; });
    for(Snowman& m:men) {
        m.wobble=std::max(0.,m.wobble-dt*.8);
        if(m.hat>=0.) { m.hat+=dt; if(m.hat>HatTime) m.hat=-1.; }
    }
    if(now.what!=Wonder::None) {
        now.age+=dt;
        if(now.what==Wonder::Santa && !now.gave && now.age>=SantaDrop) {
            now.gave=true;
            const Flight f=SantaAt(now,now.age), then=SantaAt(now,now.age+.1);
            Gift p; p.x=f.x; p.y=f.y; p.z=f.z-.6; p.vx=(then.x-f.x)*4.; p.vy=(then.y-f.y)*4.; p.yaw=f.yaw; p.look=now.seed%4; p.swing=1.;
            p.his=true; p.tx=now.tx; p.ty=now.ty;
            gifts.push_back(p);
        }
        if(now.age>now.span) { now={}; calm=95.+110.*Chance(); }
        return;
    }
    if(quiet || !Free(g)) return;
    calm-=dt;
    if(calm>0.) return;
    constexpr unsigned First=1u<<unsigned(Wonder::Santa);
    if(Happening h; holy && !(done&First)) {
        if(Fits(g,Wonder::Santa,h)) { Start(g,h); return; }
        if(patience<300.) { patience+=3.; calm=3.; return; }
    }
    // One that he has not had for the longest time, of those that fit where he is.
    constexpr unsigned All=(1u<<unsigned(Wonder::Count))-2u;
    for(int round=0;round<2;round++) {
        std::vector<Happening> can;
        for(int k=1;k<int(Wonder::Count);k++) { Happening h; if(!(done&(1u<<k)) && Fits(g,Wonder(k),h)) can.push_back(h); }
        if(!can.empty()) { Start(g,can[size_t(Chance()*can.size())%can.size()]); return; }
        // Everything that fits has been: a new round, and rather not the same one twice in a row. Only that one fits? A little later then.
        if(round==0) done=latest;
    }
    // The same one again only after he has had nothing for a good while.
    if(++idle>2) { done&=~All; idle=0; }
    calm=latest?90.:20.;
}
}
