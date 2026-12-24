#include "IslandHerd.h"
#include "IslandSim.h"
#include "IslandTraffic.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>

namespace island
{
const std::vector<Herds::Field>& Herds::Fields()
{
    static const std::vector<Field> fields=[]() {
        using shape::Biome;
        std::vector<Field> t;
        const auto flat=[](double x,double y) {
            const double z=Terrain(x,y); if(z<2.4 || Snowfield(x,y,z)>.25 || Reserved(x,y) || SiteAt(x,y,45.)) return false;
            double away=0.,high=0.,along=0.; int which=0; if(RoadNear(x,y,24.,away,high,which,along)) return false;
            for(int k=0;k<12;k++) { const double r=k%2?26.:13.,a=k*.5236,q=Terrain(x+r*std::cos(a),y+r*std::sin(a)); if(std::abs(q-z)>.21*r || q<1.2) return false; }
            return true;
        };
        // A stream or a tarn within thirty metres: a cow would walk over the bottom of it. Looked at when all are chosen, so that the others stay where they were.
        const auto wet=[](double x,double y) {
            for(int r=0;r<=30;r+=3) for(int k=0,n=r?int(r*2.1):1;k<n;k++) { const double a=k*6.2831853/n,px=x+r*std::cos(a),py=y+r*std::sin(a); if(shape::Flow f;shape::Current(px,py,f) && f.z>Terrain(px,py)+.12) return true; }
            for(const Basin& b:shape::Tarns()) if(std::hypot(x-b.x,y-b.y)<b.halfX+30. && Terrain(b.x,b.y)<b.level && std::abs(Terrain(x,y)-b.level)<12.) return true;
            return false; };
        const auto dry=[&]() { t.erase(std::remove_if(t.begin(),t.end(),[&](const Field& f) { return wet(f.x,f.y); }),t.end()); };
        const auto good=[&](double x,double y) { return shape::Part(Biome::Meadow,x,y)+shape::Part(Biome::Heath,x,y)+shape::Part(Biome::Flowers,x,y)>=.55 && flat(x,y); };
        // The four of the old island, where the land still has room for them.
        for(const Field& f:std::initializer_list<Field>{{-860.,690.,Kind::Cow,9},{-590.,-575.,Kind::Sheep,12},{420.,360.,Kind::Horse,5},{620.,-430.,Kind::Sheep,9}}) if(flat(f.x,f.y)) t.push_back(f);
        unsigned dice=20261223u; const auto roll=[&]() { dice=dice*1664525u+1013904223u; return double(dice>>8)*(1./16777216.); };
        for(const CountryRoad& way:CountryRoads()) if(way.rank<3) for(double s=140.;s<RoadLength(way)-100.;s+=70.) for(double side:{-1.,1.,-2.1,2.1}) {
            if(t.size()>=34) { dry(); return t; }
            double yaw=0.; const Waypoint p=RoadAt(way,s,&yaw); const double off=side*(34.+22.*roll()),x=p.x-off*std::sin(yaw),y=p.y+off*std::cos(yaw); bool near=false;
            for(const Field& f:t) near|=std::hypot(f.x-x,f.y-y)<340.;
            if(near || !good(x,y)) continue;
            const double luck=roll(); const Kind kind=luck<.42?Kind::Cow:luck<.76?Kind::Sheep:Kind::Horse; t.push_back({x,y,kind,kind==Kind::Cow?8:kind==Kind::Sheep?11:5});
        }
        dry(); return t; }();
    return fields;
}
namespace herd
{
constexpr double Cell=2.;
struct Nature {
    double halfL,halfW;        // its body
    double walk,trot,most;     // metres a second: at its ease, in a hurry, and when it really has to
    double turn;               // radians a second
    double shy,shyCar;         // from how far it walks away from him on foot, and from a car
    double sees,seesCar;       // and from how far it looks at him
    double apart;              // how close they stand to each other
    double room;               // round where they were set out
};
const Nature& Of(Herds::Kind k)
{
    static const Nature all[]={
        {1.15,.42,.93,1.7,9.,2.3,2.1,3.4,13.,27.,2.3,14.},       // cow
        {.62,.30,.88,2.7,9.,5.,8.5,12.,14.,24.,1.15,18.},        // sheep
        {1.20,.36,1.3,3.3,9.,2.8,2.2,4.,17.,48.,2.4,16.},        // horse
        {.20,.14,.30,2.4,7.,9.,3.6,6.5,7.,12.,.45,4.},           // hen
        {.24,.15,.40,1.9,7.,6.,4.6,11.,9.,16.,.8,10.}};          // duck
    return all[int(k)];
}
double Rand(double a,double b) { const double v=std::sin(a*127.1+b*311.7)*43758.5453; return v-std::floor(v); }
double Near(const std::vector<Waypoint>& line,double x,double y)
{
    double least=1.e9;
    for(size_t i=0;i+1<line.size();i++) {
        const double ax=line[i].x,ay=line[i].y,dx=line[i+1].x-ax,dy=line[i+1].y-ay,l=dx*dx+dy*dy;
        const double k=l>0.?std::clamp(((x-ax)*dx+(y-ay)*dy)/l,0.,1.):0.;
        least=std::min(least,std::hypot(x-ax-k*dx,y-ay-k*dy));
    }
    return least;
}
}

double Herds::HalfLong(Kind k) { return herd::Of(k).halfL; }
double Herds::HalfWide(Kind k) { return herd::Of(k).halfW; }

int Herds::Add(Kind kind,double x,double y,double z,double yaw,bool lies,double luck)
{
    Beast b;
    b.kind=kind; b.homeX=b.x=x; b.homeY=b.y=y; b.z=z; b.yaw=yaw; b.lies=lies; b.luck=luck;
    b.lift=kind==Kind::Duck?0.:z-Surface(x,y);
    b.rest=12.*luck; b.clip=lies?Clip::Stand:Clip::Graze;
    all.push_back(b);
    flocks.clear();
    return int(all.size())-1;
}

void Herds::Gather(const Game& g)
{
    flocks.clear();
    for(Beast& b:all) b.flock=-1;
    // Whoever is of one sort and stands near belongs together.
    for(size_t i=0;i<all.size();i++) if(all[i].flock<0) {
        const int id=int(flocks.size());
        flocks.emplace_back();
        Flock& f=flocks.back();
        f.kind=all[i].kind; f.first=int(i);
        std::vector<size_t> open{i};
        all[i].flock=id;
        double x0=1.e9,x1=-1.e9,y0=1.e9,y1=-1.e9;
        const double reach=f.kind==Kind::Duck?60.:f.kind==Kind::Hen?9.:46.;
        while(!open.empty()) {
            const size_t a=open.back(); open.pop_back(); ++f.count;
            x0=std::min(x0,all[a].homeX); x1=std::max(x1,all[a].homeX); y0=std::min(y0,all[a].homeY); y1=std::max(y1,all[a].homeY);
            for(size_t j=0;j<all.size();j++) if(all[j].flock<0 && all[j].kind==f.kind && std::hypot(all[j].homeX-all[a].homeX,all[j].homeY-all[a].homeY)<reach) { all[j].flock=id; open.push_back(j); }
        }
        // Round the farm there is a fence; elsewhere they have the meadow to themselves.
        const bool farm=std::abs((x0+x1)*.5-FarmX)<260. && std::abs((y0+y1)*.5-FarmY)<260.;
        const double room=farm && f.kind!=Kind::Hen?5.:herd::Of(f.kind).room;
        f.x=(x0+x1)*.5; f.y=(y0+y1)*.5; f.halfX=(x1-x0)*.5+room; f.halfY=(y1-y0)*.5+room;
        f.wide=std::max(1,int(std::ceil(2.*f.halfX/herd::Cell))); f.high=std::max(1,int(std::ceil(2.*f.halfY/herd::Cell)));
        f.shut.assign(size_t(f.wide)*size_t(f.high),0);
        std::vector<const Block*> blocks;
        for(const Block& w:g.walls) if(std::abs(w.x-f.x)<w.SpanX()+f.halfX+2. && std::abs(w.y-f.y)<w.SpanY()+f.halfY+2.) blocks.push_back(&w);
        const double body=herd::Of(f.kind).halfW+.35;
        for(int cy=0;cy<f.high;cy++) for(int cx=0;cx<f.wide;cx++) {
            const double x=f.x-f.halfX+(cx+.5)*herd::Cell,y=f.y-f.halfY+(cy+.5)*herd::Cell,land=Terrain(x,y);
            bool no=f.kind==Kind::Duck?false:land<.5;
            const double own=f.kind==Kind::Duck?0.:land;
            for(size_t k=0;k<blocks.size() && !no;k++) {
                const Block& w=*blocks[k];
                no=w.Touches(x,y,body+herd::Cell*.5) && w.top>own+.25 && w.low<own+1.8;
            }
            if(f.kind!=Kind::Duck && !no) {
                const double side=herd::Cell;
                no=std::abs(Terrain(x+side,y)-land)>1.5 || std::abs(Terrain(x,y+side)-land)>1.5;
                if(!no && used) no=used(x,y);
                else if(!no) {
                    double away=0.,high=0.,along=0.; int which=0; no=RoadNear(x,y,9.5,away,high,which,along) && away<CountryRoads()[size_t(which)].half+2.5;
                    for(int r=0;r<2 && !no;r++) no=herd::Near(Drive(r),x,y)<8.;
                }
            } else if(f.kind==Kind::Duck && land<-.5) no=false;
            f.shut[size_t(cy)*size_t(f.wide)+size_t(cx)]=no?1:0;
        }
    }
}

bool Herds::Shut(const Flock& f,double x,double y) const
{
    const int cx=int(std::floor((x-f.x+f.halfX)/herd::Cell)),cy=int(std::floor((y-f.y+f.halfY)/herd::Cell));
    if(cx<0 || cy<0 || cx>=f.wide || cy>=f.high) return true;
    return f.shut[size_t(cy)*size_t(f.wide)+size_t(cx)]!=0;
}

int Herds::Close(double x,double y,double within,unsigned kinds) const
{
    int best=-1; double least=within;
    for(const Flock& f:flocks) if(f.awake && (kinds>>int(f.kind)&1u)) for(size_t i=0;i<all.size();i++) if(all[i].flock==int(&f-flocks.data())) {
        const double d=std::hypot(all[i].x-x,all[i].y-y);
        if(d<least) { least=d; best=int(i); }
    }
    return best;
}

void Herds::Cry(const Beast& b)
{
    if(quiet>0.) return;
    quiet=2.6+2.*herd::Rand(b.luck,double(cries));
    ++cries; cried=b.kind; criedX=b.x; criedY=b.y;
}

void Herds::Step(Game& g,double dt)
{
    if(all.empty()) return;
    if(flocks.empty()) Gather(g);
    quiet=std::max(0.,quiet-dt);
    const Pose& he=g.Player();
    const bool foot=g.active==Foot;
    // Whoever is far away does not have to think.
    wake-=dt;
    if(wake<=0.) {
        wake=.4;
        for(Flock& f:flocks) f.awake=std::abs(he.x-f.x)<f.halfX+170. && std::abs(he.y-f.y)<f.halfY+170.;
    }
    const bool gone=g.space.Busy() || g.Hauled();
    if(foot && !gone && std::hypot(he.x-hisX,he.y-hisY)<.02*dt*120.) still+=dt; else still=0.;
    hisX=he.x; hisY=he.y;

    struct Threat { double x,y,z,vx,vy,v,halfL,halfW; bool car,dog; };
    Threat who[8]; int n=0;
    if(!gone) {
        const double c=std::cos(he.yaw),s=std::sin(he.yaw);
        who[n++]={he.x,he.y,he.z,he.speed*c,he.speed*s,std::abs(he.speed),foot?.3:g.Ride().length*.5,foot?.3:g.Ride().width*.5,!foot,false};
    }
    if(g.pet.on && g.pet.ride<0 && g.pet.Visible()) {
        const Pet& d=g.pet;
        who[n++]={d.x,d.y,d.z,d.speed*std::cos(d.yaw),d.speed*std::sin(d.yaw),d.speed,.5,.2,false,true};
    }
    // The trains on what he drew: they step aside for those, and look up at the ones that pass overhead.
    for(const pen::Line& l:g.pencil.lines) if(n<8 && !l.open && l.train.phase==pen::Train::Goes && l.train.v>1.5 && l.nodes.size()>8) {
        const pen::Spec& s=pen::Of(l.sort); const pen::Node q=g.pencil.Car(l,l.Cars()/2);
        who[n++]={q.x,q.y,q.z-s.heart,q.fx*l.train.v,q.fy*l.train.v,l.train.v,l.Cars()*s.gap*.5,s.half,true,false};
    }

    for(size_t fi=0;fi<flocks.size();fi++) {
        Flock& f=flocks[fi];
        if(!f.awake || f.led>=0) continue;
        const herd::Nature& is=herd::Of(f.kind);
        // Where the flock is and how many of them are frightened.
        double mx=0.,my=0.; int count=0,scared=0;
        for(const Beast& b:all) if(b.flock==int(fi)) { mx+=b.x; my+=b.y; ++count; scared+=b.fright>0.?1:0; }
        mx/=std::max(1,count); my/=std::max(1,count);
        // Somebody who stands still for a while gets a visit from the one that is nearest.
        if(f.visitor>=0 && (still<.1 || f.alarm)) { all[size_t(f.visitor)].guest=false; f.visitor=-1; }
        if(f.visitor<0 && still>2.2 && f.kind!=Kind::Duck && scared==0) {
            double least=f.kind==Kind::Hen?9.:42.;
            for(size_t i=0;i<all.size();i++) if(all[i].flock==int(fi) && !all[i].lies) {
                const double d=std::hypot(all[i].x-he.x,all[i].y-he.y);
                if(d<least && std::abs(all[i].z-he.z)<3.) { least=d; f.visitor=int(i); }
            }
            if(f.visitor>=0) all[size_t(f.visitor)].guest=true;
        }
        bool alarm=false;
        for(size_t i=0;i<all.size();i++) {
            Beast& b=all[i];
            if(b.flock!=int(fi)) continue;
            b.fright=std::max(0.,b.fright-dt); b.look=std::max(0.,b.look-dt); b.met=std::max(0.,b.met-dt); b.run=std::max(0.,b.run-dt);
            double ax=0.,ay=0.,want=0.,face=b.yaw; bool urgent=false,turns=false;
            // ---- Is anything coming this way?
            double nearest=1.e9; const Threat* mostNear=nullptr;
            for(int t=0;t<n;t++) {
                const Threat& w=who[t];
                if(std::abs(w.z-b.z)>4.) { if(w.z>b.z && w.v>1.5 && std::hypot(b.x-w.x,b.y-w.y)<45.) b.look=std::max(b.look,.6); continue; }
                const double dx=b.x-w.x,dy=b.y-w.y,d=std::hypot(dx,dy);
                if(d<nearest && !w.dog) { nearest=d; mostNear=&w; }
                if(w.dog && d<nearest) { nearest=d; mostNear=&w; }
                const double reach=is.halfL+.25;
                if(w.v>1.2) {
                    const double c=w.vx/w.v,s=w.vy/w.v,ahead=dx*c+dy*s,side=-dx*s+dy*c,clear=w.halfW+reach+(w.car?.75:.15);
                    if(ahead>-w.halfL-.8 && ahead<w.halfL+3.+w.v*2.6 && std::abs(side)<clear && !w.dog) {
                        const double time=std::max(.12,(ahead-w.halfL-reach)/w.v),need=clear-std::abs(side)+.25;
                        const double sign=std::abs(side)<.06?(b.luck<.5?-1.:1.):side>0.?1.:-1.;
                        if(time<need/is.trot+.9) {
                            if(b.run<=0.) { ++dodged; if(b.luck<.45) Cry(b); }
                            ax=-s*sign; ay=c*sign; want=std::clamp(need/time*1.25,is.trot*.8,is.most); urgent=true; b.run=.35; b.dirX=ax; b.dirY=ay; b.look=2.5+2.*b.luck;
                            b.fright=std::max(b.fright,f.kind==Kind::Cow || f.kind==Kind::Horse?.4:1.6);
                        } else b.look=std::max(b.look,1.);
                    }
                }
                // Shy: sheep long before the others.
                const bool calmGuest=b.guest && !w.car;
                const double far=(w.dog?(f.kind==Kind::Cow || f.kind==Kind::Horse?1.4:is.shy*(.55+.06*std::min(8.,w.v))):w.car?is.shyCar:is.shy*(w.v>2.4?1.15:w.v>.3?.8:.42))+(w.car?w.halfL*.6:0.);
                if(!urgent && !calmGuest && d<far && d>.01) {
                    const double k=1.-d/far;
                    ax+=dx/d*(.5+k); ay+=dy/d*(.5+k); want=std::max(want,is.walk+(is.trot*1.25-is.walk)*std::min(1.,k*1.5+(w.v>2.?.35:0.)));
                    if(b.fright<=0. && b.met<=0.) { Cry(b); b.met=9.; }
                    b.fright=std::max(b.fright,f.kind==Kind::Cow || f.kind==Kind::Horse?.5:1.1+.8*b.luck);
                }
            }
            const bool flees=b.fright>0.;
            if(flees && !urgent) {
                // They run together: to the middle of the flock and the way the others go.
                if(f.kind==Kind::Sheep || f.kind==Kind::Duck) {
                    const double hx=mx-b.x,hy=my-b.y,h=std::hypot(hx,hy);
                    if(h>3.) { ax+=.45*hx/h; ay+=.45*hy/h; }
                    double wx=0.,wy=0.;
                    for(const Beast& o:all) if(o.flock==int(fi) && &o!=&b && o.fright>0. && std::abs(o.x-b.x)<9. && std::abs(o.y-b.y)<9.) { wx+=o.dirX; wy+=o.dirY; }
                    const double w=std::hypot(wx,wy);
                    if(w>.1) { ax+=.5*wx/w; ay+=.5*wy/w; }
                } else if(f.kind==Kind::Hen) { const double a=6.2832*herd::Rand(b.luck,std::floor(g.time*1.6)); ax+=.8*std::cos(a); ay+=.8*std::sin(a); }
                if(want<=0.) { want=is.walk+(is.trot-is.walk)*std::min(1.,b.fright); ax+=b.dirX*.6; ay+=b.dirY*.6; }
                alarm=true;
            }
            // ---- The horses run along with whoever drives past.
            if(!flees && !urgent && f.kind==Kind::Horse && mostNear && mostNear->car && mostNear->v>2.5 && mostNear->v<26. && nearest<46. && nearest>6.) {
                ax=mostNear->vx/mostNear->v; ay=mostNear->vy/mostNear->v; want=std::min(is.trot*1.1,mostNear->v)*(.8+.3*b.luck); b.look=1.5;
                if(Shut(f,b.x+ax*4.,b.y+ay*4.)) want=0.;
            }
            // ---- Curious: on its way to him, and then it sniffs.
            bool sniffs=false;
            if(b.guest && !flees && !urgent && want<=0.) {
                const double dx=he.x-b.x,dy=he.y-b.y,d=std::hypot(dx,dy),stop=is.halfL+.62;
                face=std::atan2(dy,dx); turns=true;
                // The dog sits in between: then the dog gets the sniff.
                bool nose=false;
                for(int t=0;t<n;t++) if(who[t].dog) {
                    const double ex=who[t].x-b.x,ey=who[t].y-b.y,e=std::hypot(ex,ey);
                    if(e<is.halfL+.75 && ex*dx+ey*dy>0.) { nose=true; face=std::atan2(ey,ex); }
                }
                if(d>stop+.08 && !nose) { ax=dx/d; ay=dy/d; want=std::min(is.walk*1.15,.25+(d-stop)*1.4); }
                else { sniffs=true; if(b.met<=0.) { Cry(b); b.met=14.; } }
            }
            // ---- It looks at him.
            const double seen=mostNear?(mostNear->car?is.seesCar:is.sees):0.;
            const bool interested=herd::Rand(b.luck,std::floor(g.time/7.+b.luck*3.))<.55;
            if(want<=0. && !sniffs && mostNear && nearest<seen && (b.look>0. || interested)) {
                face=std::atan2(mostNear->y-b.y,mostNear->x-b.x);
                turns=std::abs(Wrap(face-b.yaw))>.75 || b.look>0.;
                if(interested) b.look=std::max(b.look,.2);
                if(nearest<9. && b.met<=0. && b.luck>.6) { Cry(b); b.met=16.; }
            }
            // ---- Hay! He brought it with the tractor (IslandWork.h).
            bool eats=false;
            if(want<=0. && !sniffs && !flees && !urgent && !b.lies && f.kind==Kind::Cow) {
                double tx,ty,way;
                if(g.yards.Fodder(int(&b-all.data()),b.x,b.y,tx,ty,way)) {
                    const double dx=tx-b.x,dy=ty-b.y,d=std::hypot(dx,dy);
                    eats=true; b.going=false; b.rest=4.; b.look=0.;
                    if(d>.35) { ax=dx/d; ay=dy/d; want=std::min(is.walk*1.4,.3+d); }
                    else { face=way; turns=std::abs(Wrap(way-b.yaw))>.12; }
                }
            }
            // ---- Nothing the matter: grazing, and now and then a few steps.
            if(want<=0. && !sniffs && !eats && b.look<=0.) {
                b.rest-=dt;
                if(!b.going && b.rest<=0. && !b.lies) {
                    const double a=6.2832*herd::Rand(b.luck,g.time),r=(f.kind==Kind::Hen?1.6:f.kind==Kind::Duck?5.:7.)*std::sqrt(herd::Rand(g.time,b.luck));
                    b.goX=b.homeX+r*std::cos(a); b.goY=b.homeY+r*std::sin(a); b.going=true; b.rest=9.;
                }
                if(b.lies && std::hypot(b.homeX-b.x,b.homeY-b.y)>.6) { b.going=true; b.goX=b.homeX; b.goY=b.homeY; b.rest=30.; }
                if(b.going) {
                    const double dx=b.goX-b.x,dy=b.goY-b.y,d=std::hypot(dx,dy);
                    if(d<.5 || b.rest<=0.) { b.going=false; b.rest=5.+16.*herd::Rand(b.luck,g.time*.37); }
                    else { ax=dx/d; ay=dy/d; want=std::min(is.walk,.3+d); }
                }
            }
            // ---- Never on top of each other.
            double px=0.,py=0.;
            for(const Beast& o:all) if(o.flock==int(fi) && &o!=&b) {
                const double dx=b.x-o.x,dy=b.y-o.y;
                if(std::abs(dx)>is.apart || std::abs(dy)>is.apart) continue;
                const double d=std::hypot(dx,dy);
                if(d<is.apart && d>.001) { const double k=(is.apart-d)/is.apart; px+=dx/d*k; py+=dy/d*k; }
            }
            if(want>0.) { ax+=px*1.4; ay+=py*1.4; }
            // ---- And off it goes.
            const double len=std::hypot(ax,ay);
            double goal=0.;
            if(want>0. && len>.01) {
                ax/=len; ay/=len; goal=want;
                const auto free=[&](double x,double y) { const double l=is.halfL*.8+.4; return !Shut(f,b.x+x*l,b.y+y*l); };
                // Along the edge of its meadow, whichever side is closest to where it was going.
                if(!free(ax,ay)) {
                    bool found=false;
                    const double lean=ax*b.dirY-ay*b.dirX<0.?1.:-1.;
                    for(double turn:{.5,-.5,1.,-1.,1.6,-1.6,2.3,-2.3}) {
                        const double a=std::atan2(ay,ax)+turn*lean,cx=std::cos(a),cy=std::sin(a);
                        if(free(cx,cy)) { ax=cx; ay=cy; found=true; break; }
                    }
                    if(!found) { goal=urgent?goal:0.; b.going=false; }
                }
                b.dirX+=(ax-b.dirX)*(1.-std::exp(-dt*(urgent?30.:6.))); b.dirY+=(ay-b.dirY)*(1.-std::exp(-dt*(urgent?30.:6.)));
                face=std::atan2(ay,ax); turns=true;
            }
            if(b.lies) {
                // It gets up first, and lies down again when it is back.
                const bool stands=goal>0. || b.fright>0.;
                b.rise=std::clamp(b.rise+(stands?dt*3.5:-dt*.4),0.,1.);
                b.up=b.rise>.5 || (b.up && b.rise>.01);
                if(!b.up && !urgent) goal=0.;
            }
            const double off=Wrap(face-b.yaw);
            if(turns) { const double rate=is.turn*(urgent?2.6:b.fright>0.?1.5:want>0.?1.:.55)*dt; b.yaw=Wrap(b.yaw+std::clamp(off,-rate,rate)); }
            const double turned=std::max(0.,std::cos(off));
            const double wish=goal*(urgent?.45+.55*turned:turned*turned);
            const double gain=(urgent?40.:b.fright>0.?9.:3.2)*dt;
            b.speed+=std::clamp(wish-b.speed,-gain*1.4,gain);
            if(b.speed>0.) {
                const double vx=(urgent?ax:std::cos(b.yaw))*b.speed*dt,vy=(urgent?ay:std::sin(b.yaw))*b.speed*dt;
                const bool out=Shut(f,b.x,b.y);
                if(urgent || out || !Shut(f,b.x+vx,b.y+vy)) { b.x+=vx; b.y+=vy; } else b.speed=0.;
            }
            // Whatever happens: the car goes past, not through.
            for(int t=0;t<n;t++) if(const Threat& w=who[t];!w.dog && std::abs(w.z-b.z)<5.) {
                const double c=std::cos(he.yaw),s=std::sin(he.yaw),dx=b.x-w.x,dy=b.y-w.y,along=dx*c+dy*s,side=-dx*s+dy*c;
                const double a=std::cos(b.yaw-he.yaw),e=std::abs(std::sin(b.yaw-he.yaw)),bl=is.halfL*std::abs(a)+is.halfW*e,bw=is.halfL*e+is.halfW*std::abs(a);
                const double over=w.halfW+bw+.04-std::abs(side);
                if(foot) {
                    // He walks up against it: it gives way, the way he is going.
                    const double d=std::max(.001,std::hypot(dx,dy)),nx=dx/d,ny=dy/d,cb=std::cos(b.yaw),sb=std::sin(b.yaw);
                    const double deep=w.halfW+is.halfL*std::abs(nx*cb+ny*sb)+is.halfW*std::abs(-nx*sb+ny*cb)-d;
                    if(b.lies && deep>-.5) b.fright=std::max(b.fright,.6);
                    if(deep>0. && (!b.lies || b.up)) { const double give=std::min(deep,dt*6.); b.x+=nx*give; b.y+=ny*give; b.speed=std::max(b.speed,std::min(1.2,is.trot)); b.fright=std::max(b.fright,.5); b.dirX=nx; b.dirY=ny; }
                    continue;
                }
                if(std::abs(along)<w.halfL+bl+.04 && over>0.) {
                    const double give=over,sign=side>=0.?1.:-1.;
                    b.x+=-s*sign*give; b.y+=c*sign*give;
                    if(over>.15) ++pushed;
                }
            }
            // And it does not stand in the dog either.
            for(int t=0;t<n;t++) if(const Threat& w=who[t];w.dog && std::abs(w.z-b.z)<1.5 && (!b.lies || b.up)) {
                const double dx=b.x-w.x,dy=b.y-w.y,d=std::max(.001,std::hypot(dx,dy)),cb=std::cos(b.yaw),sb=std::sin(b.yaw);
                const double deep=.30+is.halfL*std::abs(dx/d*cb+dy/d*sb)+is.halfW*std::abs(-dx/d*sb+dy/d*cb)-d;
                if(deep>0.) { const double give=std::min(deep,dt*1.6); b.x+=dx/d*give; b.y+=dy/d*give; }
            }
            b.z=f.kind==Kind::Duck && b.lift==0. && Terrain(b.x,b.y)<-.3?0.:f.kind==Kind::Duck?b.z:Surface(b.x,b.y)+b.lift+g.pencil.Raise(b.x,b.y);        // also up the hill he drew
            b.pace=b.speed;
            b.clip=b.speed>.12?(b.speed>is.walk*1.7?Clip::Run:Clip::Walk):b.look>0. || turns || b.lies?(sniffs?Clip::Graze:Clip::Stand):Clip::Graze;
            if(sniffs) b.clip=Clip::Graze;
        }
        f.alarm=alarm;
    }
}
}
