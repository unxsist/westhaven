// Surprise me: the wildest line from here. It thinks up a dozen, looks what each of them would meet on the way, and lays the
// best. It draws like he does, in points, so that everything that holds for his lines holds for these. See IslandPotlood.h.
#include "IslandSim.h"
#include "IslandPotloodLijn.h"

namespace island
{
namespace pen
{
namespace
{
struct Luck { uint32_t s; double operator()(double a,double b) { s=s*1664525u+1013904223u; return a+(b-a)*double((s>>9)&0xfffff)/1048576.; } bool one(double p) { return (*this)(0.,1.)<p; } };
constexpr double Turn1=6.283185307179586;
double Way(double a) { while(a>Turn1*.5) a-=Turn1; while(a<-Turn1*.5) a+=Turn1; return a; }

// A hand that walks and turns.
struct Turtle {
    std::vector<Raw> out; double x,y,z,yaw; double ground=0.;
    double Land(double px,double py) const { return std::max(0.,Surface(px,py)); }
    void Dot(uint8_t what=0,double r=0.) { Raw p; p.x=x; p.y=y; p.z=z; p.what=what; p.r=r; out.push_back(p); }
    // Over `far` metres to this height, turning by `turn`. free: also through the ground and under water.
    void Go(double far,double to,double turn,bool free=false,bool jump=false)
    {
        const int n=std::max(1,int(far/3.5)); const double from=z,at=yaw;
        for(int i=1;i<=n;i++) {
            const double t=double(i)/n,s=t*t*(3.-2.*t); yaw=at+turn*t;
            x+=std::cos(yaw)*far/n; y+=std::sin(yaw)*far/n; z=from+(to-from)*s;
            if(!free) z=std::max(z,Land(x,y)+1.5);
            if(!jump || i==n) Dot(jump?2:0);
        }
        yaw=Way(at+turn);
    }
};
}

void Wild(const Game& g,const Pencil& all,Dream& d)
{
    const Sort sort=d.sort; const double x=d.x,y=d.y,yaw=d.yaw; const uint32_t seed=d.seed,k=d.k++;
    const Spec& s=Of(sort);
    {
        Luck luck{seed*2654435761u+k*7919u+13u}; for(int i=0;i<4;i++) luck(0.,1.);
        // He has to see it come. It begins before him, at one side of what he sees, and runs across to the other. Between houses there is no room for that:
        // then it begins close by and runs away from him, up over the roofs. Only when nothing fits there it may be elsewhere.
        const bool away=k>8 && k<14,past=k>=14;
        struct Out1 { double ahead,aside,turn; };
        const Out1 out=sort==Sort::Road?Out1{17.,9.,.8}:sort==Sort::Rainbow?Out1{34.,24.,.95}:sort==Sort::Zip?Out1{15.,9.,.35}:sort==Sort::Lamps?Out1{24.,12.,1.3}:sort==Sort::Hill?Out1{52.,30.,1.45}:Out1{40.,27.,1.45};
        const double hand=((seed>>4)^k)&1?1.:-1.,look=Way(yaw+(past?luck(-1.2,1.2)+(k>15?Turn1*.5:0.):luck(-.12,.12)*(1.+.18*k)));
        const double ahead=away?std::max(14.,out.ahead*.6)*luck(.9,1.5):out.ahead*luck(.85,1.25)*(k>4?luck(.75,1.4):1.),aside=-hand*(away?luck(1.,6.):out.aside*(k>4?luck(.3,.9):luck(.7,1.1)));
        Turtle t; t.yaw=Way(look+hand*(away?luck(.05,.5):out.turn*luck(.8,1.12)));
        t.x=x+std::cos(look)*ahead-std::sin(look)*aside; t.y=y+std::sin(look)*ahead+std::cos(look)*aside; t.z=t.Land(t.x,t.y)+1.;
        // But it does not begin on a road, in a house or against a rock: there he has to be able to get in. And low as it still is there, no road crosses
        // the first metres, nor the last ones on the way home.
        const auto poor=[&](double px,double py,double at) {
            int worse=0;
            for(double off:{0.,7.,14.,21.,28.,-8.,-16.}) {
                const double ax=px+off*std::cos(at),ay=py+off*std::sin(at),land=t.Land(ax,ay); double h=0.,along=0.,side=0.;
                if(all.Table().world.Road(ax,ay,s.half+(off==0.?4.:1.),h) || RailNear(ax,ay,s.half+(off==0.?4.:1.),along,side,h)) worse+=off==0.?4:1;
                if(std::abs(off)>8.) continue;
                bool hit=false;
                g.crash.Walls(g.walls).Near(ax,ay,3.6,[&](int i) { const Block& b=g.walls[size_t(i)]; hit=hit || ((b.halfX>.8 || b.halfY>.8) && b.top>land+.4 && b.low<land+3. && b.Touches(ax,ay,3.4)); });
                if(hit) worse+=off==0.?5:1;
            }
            return worse;
        };
        int trouble=poor(t.x,t.y,t.yaw); const double front=t.yaw,bx0=t.x,by0=t.y;
        for(int i=1;i<44 && trouble>0;i++) {
            static const double Bends[4]={0.,.7,-.7,Turn1*.5};
            const double a=front+i*2.399,far=3.+i*1.3,at=Way(front+Bends[i%4]),px=bx0+std::cos(a)*far,py=by0+std::sin(a)*far;
            if(std::hypot(px-x,py-y)<11. || (!past && std::abs(Way(std::atan2(py-y,px-x)-yaw))>.56)) continue;
            if(const int now=poor(px,py,at);now<trouble) { trouble=now; t.x=px; t.y=py; t.yaw=at; t.z=t.Land(px,py)+1.; }
        }
        const double sx=t.x,sy=t.y,syaw=t.yaw;
        t.Dot();
        double joy=0.;
        const auto home=[&](double most1) { return std::clamp(Way(std::atan2(sy-t.y,sx-t.x)-t.yaw),-most1,most1); };
        if(sort==Sort::Coaster || sort==Sort::Mine || sort==Sort::Slide) {
            const bool slide=sort==Sort::Slide;
            const double top=(sort==Sort::Mine?luck(18.,30.):luck(30.,58.));
            t.Go(24.,t.z,0.);
            t.Go(top/(slide?.75:1.15),t.z+top,luck(-.3,.3)); t.Go(12.,t.z,luck(-.5,.5));
            const int parts=5+int(luck(0.,6.));
            for(int i=0;i<parts && t.out.size()<420;i++) {
                const bool back=i>=parts/2; const double turn=back?home(1.9):luck(-1.6,1.6),land=t.Land(t.x,t.y);
                const double ax=t.x+std::cos(t.yaw)*70.,ay=t.y+std::sin(t.yaw)*70.,rises=t.Land(ax,ay),deep=Surface(ax,ay);
                if(rises>land+14. && t.z<rises && !slide) { const double far=luck(120.,170.); t.Go(far,std::min(t.z,rises-9.),0.,true); joy+=9.; continue; }       // right through the hill
                if(deep<-8. && t.z<40. && t.z>9. && !slide) { t.Go(45.,-3.6,0.,true); t.Go(34.,-4.2,turn*.3,true); t.Go(45.,12.,turn*.3,true); joy+=12.; continue; }  // into the sea and out again
                const double pick=luck(0.,1.);
                if(t.z>land+16.) {
                    t.Go((t.z-land)/(slide?.55:1.5)+14.,land+3.,turn*.35);
                    if(s.loops && luck.one(slide?.35:.8)) { const int n=luck.one(.35)?2:1; for(int q=0;q<n;q++) { t.Go(20.,t.z,0.); t.Dot(1,luck(6.6,10.5)); } t.Go(22.,t.z,0.); joy+=4.*n; }
                } else if(pick<.3) { const double r=luck(17.,24.),round=(luck.one(.5)?1.:-1.)*luck(5.2,8.2); t.Go(std::abs(round)*r*.5,t.z+9.,round*.5); t.Go(std::abs(round)*r*.5,land+4.,round*.5); joy+=4.; }
                else if(pick<.55 && !slide) { t.Go(26.,t.z+11.,turn*.2); t.Go(30.,t.z+1.,0.,false,true); t.Go(30.,land+3.,0.); joy+=6.; }                          // a leap
                else { const double h=luck(13.,30.); t.Go(h/(slide?.5:.95)+10.,land+h,turn*.6); t.Go(8.,t.z,turn*.2); joy+=2.; }
            }
            if(slide) {
                // Down to the water, if there is any near; that is where a slide wants to be.
                for(int i=0;i<40 && Surface(t.x,t.y)>-2. && t.out.size()<560;i++) {
                    double low=1.e9,way=0.; for(double a=-1.2;a<=1.21;a+=.4) { const double h=Surface(t.x+std::cos(t.yaw+a)*60.,t.y+std::sin(t.yaw+a)*60.)+std::abs(a)*1.5; if(h<low) { low=h; way=a; } }
                    t.Go(18.,std::max(t.Land(t.x,t.y)+2.,t.z-6.),way*.5);
                }
                if(Surface(t.x,t.y)<-1.5) { t.Go(16.,.4,0.); joy+=10.; } else t.Go(16.,t.Land(t.x,t.y)+1.,0.);
            } else {
                // Home: first towards a place behind the beginning, then in line with it.
                const double bx=sx-std::cos(syaw)*46.,by=sy-std::sin(syaw)*46.;
                for(int i=0;i<46 && std::hypot(bx-t.x,by-t.y)>22.;i++) { const double a=std::clamp(Way(std::atan2(by-t.y,bx-t.x)-t.yaw),-.62,.62); t.Go(12.,std::max(t.Land(t.x,t.y)+3.,t.z+(luck.one(.3)?6.:-4.)),a); }
                for(int i=0;i<12 && std::hypot(sx-t.x,sy-t.y)>13.;i++) { const double a=std::clamp(Way(std::atan2(sy-t.y,sx-t.x)-t.yaw),-.5,.5); t.Go(8.,std::max(t.Land(t.x,t.y)+1.5,t.z-3.),a); }
                if(std::hypot(sx-t.x,sy-t.y)<17.) joy+=8.;
            }
        } else if(sort==Sort::Road) {
            const int parts=7+int(luck(0.,4.));
            for(int i=0;i<parts;i++) { const bool back=i>parts/2; t.Go(luck(45.,90.),t.Land(t.x,t.y)+(i%2?luck(8.,20.):luck(1.,5.)),back?home(1.4):luck(-1.5,1.5)); }
            t.Go(40.,t.Land(t.x+std::cos(t.yaw)*40.,t.y+std::sin(t.yaw)*40.),0.);
        } else if(sort==Sort::Zip) { t.Go(30.,t.z+luck(20.,34.),0.); t.Go(luck(220.,420.),t.Land(t.x+std::cos(t.yaw)*300.,t.y+std::sin(t.yaw)*300.)+3.,luck(-.3,.3)); joy+=Surface(t.x,t.y)<0.?-6.:4.; }
        else if(sort==Sort::Rainbow) t.Go(luck(150.,320.),t.Land(t.x+std::cos(t.yaw)*230.,t.y+std::sin(t.yaw)*230.)+.5,luck(-.5,.5));
        else if(sort==Sort::River) {
            // From as high as it can be, always down, to the sea if that is near; with a waterfall on the way.
            const double top=luck(16.,30.); t.z=t.Land(t.x,t.y)+top; t.out.clear(); t.Dot(); t.Go(16.,t.z-.4,luck(-.4,.4));
            for(int i=0;i<34 && t.out.size()<420 && (i<4 || Surface(t.x,t.y)>-1.5);i++) {            // out at sea: a waterfall out of the sky
                double low=1.e9,way=0.; for(double a=-1.4;a<=1.41;a+=.35) { const double h=Surface(t.x+std::cos(t.yaw+a)*50.,t.y+std::sin(t.yaw+a)*50.)+std::abs(a)*1.2; if(h<low) { low=h; way=a; } }
                const double land=t.Land(t.x,t.y); const bool fall=t.z>land+9. && luck.one(.4);
                t.Go(fall?13.:luck(16.,26.),std::max(land+.8,t.z-(fall?9.:luck(.6,2.4))),way*.55+luck(-.5,.5)); joy+=fall?5.:.6;
            }
            // Over every road on the way there is room for a lorry; and because water does not climb, it is that high all the way from its spring.
            double least=-1.e9;
            for(size_t i=t.out.size();i-->0;) {
                Raw& r=t.out[i]; double h=0.; if(all.Table().world.Road(r.x,r.y,s.half+3.,h)) least=std::max(least,h+5.6+s.heart+s.below);
                else if(i+1<t.out.size() && all.Table().world.Road((r.x+t.out[i+1].x)*.5,(r.y+t.out[i+1].y)*.5,s.half+3.,h)) least=std::max(least,h+5.6+s.heart+s.below);
                r.z=std::max(r.z,least); least=std::max(least,r.z)+.03;
            }
            if(Surface(t.x,t.y)<-1.) joy+=8.;
        } else if(sort==Sort::Hill) {
            // A row of tops, with a last one that is higher than all the others.
            const int tops=1+int(luck(0.,2.99)); t.Go(18.,t.Land(t.x,t.y)+2.,0.);
            for(int i=0;i<=tops;i++) { const double high=i==tops?luck(18.,25.):luck(7.,13.),far=high*1.5+8.; t.Go(far,t.Land(t.x+std::cos(t.yaw)*far,t.y+std::sin(t.yaw)*far)+high,luck(-.5,.5)); t.Go(far*.9,t.Land(t.x+std::cos(t.yaw)*far,t.y+std::sin(t.yaw)*far)+(i==tops?1.:4.),luck(-.7,.7)); joy+=4.; }
        }
        else { const double r=away?luck(7.,11.):luck(14.,26.); for(int i=0;i<6;i++) t.Go(r*Turn1/6.,t.Land(t.x,t.y)+2.,Turn1/6.+(i%2?.35:-.35)); }
        // A rainbow becomes a bow, high over houses and streets (Weave does that): so it has to be judged, not as the flat line it is drawn with.
        std::vector<Raw> bow; const bool arch=sort==Sort::Rainbow && t.out.size()>2;
        if(arch) {
            bow=t.out; const size_t last=bow.size()-1; double length=0.; for(size_t i=1;i<=last;i++) length+=std::hypot(bow[i].x-bow[i-1].x,bow[i].y-bow[i-1].y);
            const double high1=std::clamp(length*.17,2.,46.),low1=bow.front().z,end1=bow.back().z;
            for(size_t i=0;i<=last;i++) { const double part=double(i)/double(last); bow[i].z=std::max(bow[i].z,low1+(end1-low1)*part+high1*4.*part*(1.-part)); }
        }
        const std::vector<Raw>& line=arch?bow:t.out;
        // How much of it he sees from where he stands: not beside the picture, not behind a house or a hill.
        const double eye=t.Land(x,y)+2.4;
        const auto seen=[&](const Raw& r) {
            const double dx=r.x-x,dy=r.y-y,off=std::hypot(dx,dy); if(off<9. || off>300. || std::abs(Way(std::atan2(dy,dx)-yaw))>.60 || r.z-eye>off*.52) return false;
            bool free=true;
            for(int i=1;i<9 && free;i++) {
                const double q=i/9.,ax=x+dx*q,ay=y+dy*q,az=eye+(r.z-eye)*q; free=Surface(ax,ay)+all.Raise(ax,ay)<az;
                if(free) g.crash.Walls(g.walls).Near(ax,ay,1.,[&](int w) { const Block& b=g.walls[size_t(w)]; free=free && !((b.halfX>.8 || b.halfY>.8) && b.top>az && b.low<az && b.Touches(ax,ay)); });
            }
            return free;
        };
        int shown=0; for(size_t i=0;i<line.size() && i<110;i+=2) shown+=seen(line[i]);
        // What it meets.
        double far=0.,high=0.; int inside=0,near=0;
        for(size_t i=0;i<line.size();i++) {
            const Raw& r=line[i];
            if(i) far+=std::hypot(r.x-line[i-1].x,r.y-line[i-1].y);
            // Low over a street is where a lorry drives through his train.
            if(double h=0.;sort!=Sort::Road && sort!=Sort::Hill && all.Table().world.Road(r.x,r.y,s.half+.4,h) && r.z>h-2. && r.z<h+5.2+s.heart+s.below) inside+=far<40.?4:1;
            if(std::abs(r.x)>world::HalfX-240. || std::abs(r.y)>world::HalfY-240.) inside+=50;
            high=std::max(high,r.z);
            if(i%2) continue;
            const World::Room room=all.Table().world.Ask(g,s,r.x,r.y,r.z,false);
            if(room.through) inside++;
            if(room.low>r.z+9.) inside++;
            if(!room.through) g.crash.Walls(g.walls).Near(r.x,r.y,16.,[&](int q) { near+=g.walls[size_t(q)].top>r.z && near<60; });
        }
        const double worth=joy+std::min(far,900.)*.012-inside*2.4+std::min(near,30)*.12-(far>1700.?8.:0.)+std::min(shown,30)*.55+(seen(line.front())?7.:0.)-(shown<10?3.*(10-shown):0.);
        if(worth>d.most && t.out.size()>5) { d.most=worth; d.best=t.out; }
    }
}
}
}
