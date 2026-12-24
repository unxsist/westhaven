#pragma once
// The sharks round Westhaven: friendly, curious and calm. Two sharks and a hammerhead come and look at him, swim along
// beside him for a while and wander off again; now and then the whale shark passes, slowly, in the deep water.
// No engine in here: Tests/Sharks.cpp plays hours of swimming, sailing and diving with it.
//
// What never happens: a shark straight at him or from behind out of nowhere, closer than Keep, faster than he goes himself
// (or than a calm 3.5 m/s), through the bottom, the shore, a pier or a boat, and none comes or goes where he can see it.
// Metres, radians, z up from the still water. Everything is eased with the time that went by, so 30 and 144 pictures
// a second look the same; choices are made ten times a second.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace island
{
class Sharks
{
public:
    enum Sort { First, Second, Hammer, Giant, Count };
    enum class Doing : unsigned char { Gone, Pass, Round, Beside, Leave };
    static constexpr double Keep=2.5,Calm=3.5,Fastest=9.;   // never nearer than Keep; never faster than Calm, or 1.2 x his own speed up to Fastest

    /** Where he is and what he sees. */
    struct Guest
    {
        double x=0.,y=0.,z=0.;            // the middle of him, or of his boat
        double yaw=0.,speed=0.;           // which way he goes and how fast
        double half=.5,wide=.3;           // half his length and half his width: he himself, his boat or his submarine
        double eyeX=0.,eyeY=0.,look=0.;   // the camera, and which way it looks
        double angle=.8;                  // half the width of the picture
        bool wet=false,under=false;       // in or on the sea; seen from under water
        bool away=false;                  // flying, indoors, on the moon: nobody comes
    };
    struct Fish
    {
        double x=0.,y=0.,z=-3.,yaw=0.,pitch=0.,bank=0.,speed=1.4;
        double beat=0.;                   // strokes of the tail so apart
        double tumble=-1.;                // strokes since it began to roll over, or -1
        Doing doing=Doing::Gone;
        bool Here() const { return doing!=Doing::Gone; }
        double Speed() const { return std::hypot(goX,goY); }

        double goX=0.,goY=0.,goZ=0.;      // the speed it really has
        double slideX=0.,slideY=0.,turn=0.,aim=0.,pace=1.4,wantZ=-2.,floor=-3.;
        double clock=0.,rest=0.,span=20.,phase=0.,radius=8.,lineYaw=0.,lineFar=16.,anchorX=0.,anchorY=0.,think=0.,held=0.,outX=0.,outY=0.,bend=0.,fear=0.;
        int side=1,rolls=0,dodge=1,visit=0;
        bool anchored=false,running=false;
    };
    Fish all[Count];
    /** The ships that sail by there: a shark goes round them, or under the keel. Whoever calls Step fills them in, the nearest will do. */
    struct Ship { double x=0.,y=0.,yaw=0.,speed=0.,half=4.,wide=1.2; };
    static constexpr int Room=8;
    Ship ships[Room]; int sailing=0;

    static constexpr double Long(int i) { return i==Giant?4.5:i==Hammer?1.6:1.5; }   // half its length, as it is drawn
    static constexpr double Thick(int i) { return i==Giant?1.15:i==Hammer?.42:.32; }
    static constexpr double Tall(int i) { return i==Giant?2.2:1.6; }                  // half as high as it and he together
    static constexpr double Need(int i) { return i==Giant?6.4:i==Hammer?3.2:2.5; }    // the least water it swims in
    static constexpr double Belly(int i) { return i==Giant?2.1:1.; }                  // the middle stays this apart off the bottom
    static constexpr double Keel(int i) { return i==Giant?-4.7:-3.3; }                // so deep that a ship can sail over it
    static constexpr double Fin(int i) { return i==Giant?-2.05:-.36; }                // so high that its back fin is out of the water (the whale shark's: just under it)
    static constexpr double Rolling=4.;                                               // strokes the roll takes

    explicit Sharks(uint32_t seed=20261222u):dice(seed?seed:1u) { Anew(); }

    /** After a jump on the map: nobody is there, and they come again from wherever he cannot see. */
    void Anew() { for(int i=0;i<Count;i++) { const double had=all[i].rest; all[i]=Fish(); all[i].rest=i==Giant?std::max(had,Any(10.,24.)):i==Second?Any(9.,20.):i==Hammer?Any(20.,45.):Any(1.5,4.); all[i].beat=Any(0.,1.); } fresh=true; }

    /** water(x,y): how deep the clear water is there, in metres; 0 on land, under a pier and where a boat lies. */
    template<class Water> void Step(double dt,const Guest& him,Water&& water)
    {
        if(!(dt>0.)) return;
        dt=std::min(dt,.25);
        if(fresh) { last=him; gaze=him.look; course=him.yaw; swift=him.speed; fresh=false; }
        else if(std::hypot(him.x-last.x,him.y-last.y)>25.+30.*dt) { Anew(); last=him; gaze=him.look; course=him.yaw; swift=him.speed; fresh=false; }
        if(him.under && !last.under) Dived();
        // He dived and nobody shows: one that he cannot see comes in from a better side.
        bool company=!him.under || !him.wet;
        for(int i=0;i<Giant && !company;i++) company=all[i].Here() && Pictured(i,him,-.12) && std::hypot(all[i].x-him.eyeX,all[i].y-him.eyeY)<24.;
        alone=company?0.:alone+dt;
        if(alone>4.2) {
            alone=2.2; int n=0;
            for(int i=0;i<Hammer && n<1;i++) if(!all[i].Here()) { if(all[i].rest>0.) { all[i].rest=0.; ++n; } } else if(all[i].clock>3. && Hidden(i,him) && std::hypot(all[i].x-him.x,all[i].y-him.y)>9.) { Go(i,him); all[i].rest=0.; ++n; }
        }
        const int parts=std::max(1,int(std::ceil(dt*30.-1.e-6)));
        const double h=dt/parts;
        const Guest from=last;
        sinking+=((from.z-him.z)/dt-sinking)*Ease(dt,.15); swing+=(Wrap(him.yaw-from.yaw)/dt-swing)*Ease(dt,.25);
        for(int n=1;n<=parts;n++) {
            Guest now=him; const double k=double(n)/parts;
            now.x=from.x+(him.x-from.x)*k; now.y=from.y+(him.y-from.y)*k; now.z=from.z+(him.z-from.z)*k;
            gaze=Wrap(gaze+Wrap(him.look-gaze)*Ease(h,.8)); course=Wrap(course+Wrap(him.yaw-course)*Ease(h,.5));
            swift=him.speed>swift?him.speed:swift+(him.speed-swift)*Ease(h,.9);
            moving=moving?him.speed>.7:him.speed>1.4;
            for(int i=0;i<Count;i++) Move(i,h,now,water);
        }
        last=him;
    }

    /** How apart the skin of fish i is from him: both as long as they are. */
    double Gap(int i,const Guest& him) const { return Apart(i,him,0.,0.,0.); }
    /** Where he will be by then, when he goes on turning as he does now. */
    void Later(const Guest& him,double ahead,double& x,double& y,double& yaw) const
    {
        const double bend=him.half<1.5?0.:Held(swing*ahead,-1.7,1.7);   // a boat; a swimmer turns too quickly to reckon with
        x=him.x+std::cos(him.yaw+bend*.5)*him.speed*ahead; y=him.y+std::sin(him.yaw+bend*.5)*him.speed*ahead; yaw=him.yaw+bend;
    }
    /** The same, that many seconds from now. */
    double Apart(int i,const Guest& him,double ahead,double ownX,double ownY) const
    {
        const Fish& f=all[i];
        double hx,hy,hyaw; Later(him,ahead,hx,hy,hyaw);
        const double fx=f.x+ownX*ahead,fy=f.y+ownY*ahead;
        const double flat=Between(fx,fy,f.yaw,Long(i),hx,hy,hyaw,std::max(0.,him.half-him.wide));
        return std::hypot(std::max(0.,flat-him.wide-Thick(i)),std::max(0.,std::abs(f.z-him.z)-Tall(i)));
    }
    /** Is it in his picture? The nose, the middle or the tail. */
    static bool Pictured(const Guest& him,double x,double y,double more=0.)
    {
        const double d=std::hypot(x-him.eyeX,y-him.eyeY);
        return d<1. || std::abs(Wrap(std::atan2(y-him.eyeY,x-him.eyeX)-him.look))<him.angle+more+std::min(.6,1.8/d);
    }
    bool Pictured(int i,const Guest& him,double more=0.) const
    {
        const Fish& f=all[i]; const double c=std::cos(f.yaw)*Long(i),s=std::sin(f.yaw)*Long(i);
        return Pictured(him,f.x,f.y,more) || Pictured(him,f.x+c,f.y+s,more) || Pictured(him,f.x-c,f.y-s,more);
    }
    /** Nobody sees it come or go here: outside the picture, deep below the surface or lost in the blue. */
    bool Hidden(int i,const Guest& him) const
    {
        const Fish& f=all[i]; const double d=std::hypot(f.x-him.eyeX,f.y-him.eyeY);
        if(d>(i==Giant?190.:150.) || (!Pictured(i,him,.12) && d>6.+Long(i))) return true;
        return him.under?d>(i==Giant?66.:58.):f.z<(i==Giant?-5.2:-2.2) && d>(i==Giant?30.:19.);
    }
    static double Wrap(double a) { while(a>Half) a-=2.*Half; while(a<-Half) a+=2.*Half; return a; }

    /** How far fish i is from that ship, seen from above, that many seconds from now. */
    double Clear(int i,const Ship& b,double ahead,double ownX,double ownY) const
    {
        const Fish& f=all[i];
        return Between(f.x+ownX*ahead,f.y+ownY*ahead,f.yaw,Long(i),b.x+std::cos(b.yaw)*b.speed*ahead,b.y+std::sin(b.yaw)*b.speed*ahead,b.yaw,std::max(0.,b.half-b.wide))-b.wide-Thick(i);
    }

private:
    static constexpr double Half=3.14159265358979;
    uint32_t dice;
    bool fresh=true,moving=false;
    Guest last;
    double gaze=0.,course=0.,swift=0.,alone=0.,sinking=0.,swing=0.;   // his look, his course and his speed, calmer than they are

    double Any(double a,double b) { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; return a+(b-a)*double(dice>>8)/16777216.; }
    static double Ease(double h,double tau) { return 1.-std::exp(-h/tau); }
    static double Held(double v,double a,double b) { return v<a?a:v>b?b:v; }
    double Cap(int i) const { return std::max(i==Giant?2.4:Calm,std::min(Fastest,1.2*swift)); }

    /** The least distance between two bodies seen from above, each a line of half length la and lb. */
    static double Between(double ax,double ay,double ayaw,double la,double bx,double by,double byaw,double lb)
    {
        const double ac=std::cos(ayaw),as=std::sin(ayaw),bc=std::cos(byaw),bs=std::sin(byaw);
        const auto to=[](double px,double py,double x,double y,double c,double s,double l) { const double t=Held((px-x)*c+(py-y)*s,-l,l); return std::hypot(px-x-c*t,py-y-s*t); };
        double best=std::min(std::min(to(ax+ac*la,ay+as*la,bx,by,bc,bs,lb),to(ax-ac*la,ay-as*la,bx,by,bc,bs,lb)),std::min(to(bx+bc*lb,by+bs*lb,ax,ay,ac,as,la),to(bx-bc*lb,by-bs*lb,ax,ay,ac,as,la)));
        const double cross=ac*bs-as*bc;
        if(std::abs(cross)>1.e-6) { const double dx=bx-ax,dy=by-ay,t=(dx*bs-dy*bc)/cross,u=(dx*as-dy*ac)/cross; if(std::abs(t)<=la && std::abs(u)<=lb) best=0.; }
        return best;
    }

    void Dived()
    {
        all[First].rest=std::min(all[First].rest,Any(.2,.8)); all[Second].rest=std::min(all[Second].rest,Any(6.,18.)); all[Hammer].rest=std::min(all[Hammer].rest,Any(12.,34.));
        for(int i=0;i<Giant;i++) if(all[i].doing==Doing::Pass) Take(all[i],Doing::Beside,Any(16.,26.));
    }
    void Take(Fish& f,Doing what,double time) { f.doing=what; f.clock=0.; f.span=time; f.rolls=0; f.phase=0.; f.running=false; }

    /** The whole of it lies in deep enough water, and there is room between it and the bottom. */
    template<class Water> bool Fits(int i,double x,double y,double yaw,Water& water) const
    {
        const double c=std::cos(yaw)*Long(i),s=std::sin(yaw)*Long(i);
        return water(x,y)>=Need(i) && water(x+c,y+s)>=Need(i)*.92 && water(x-c,y-s)>=Need(i)*.92;
    }

    // ---- Coming

    template<class Water> void Arrive(int i,const Guest& him,Water& water)
    {
        Fish& f=all[i];
        if(him.away) return;
        const double beam=him.wide+Thick(i);
        f.anchored=false;
        double cx=him.x,cy=him.y;                    // round which point its line lies
        if(!him.wet) {                               // from the beach, the pier or the quay: a fin further out
            const double way=gaze+Any(-.75,.75),apart=Any(20.,66.);
            cx=him.x+std::cos(way)*apart; cy=him.y+std::sin(way)*apart;
            if(i==Hammer || water(cx,cy)<(i==Giant?9.:3.6)) { f.rest=.25; return; }
            f.anchored=true; f.anchorX=cx; f.anchorY=cy; f.lineYaw=way; f.lineFar=0.;
            f.side=Any(0.,1.)<.5?1:-1;
        }
        else {
            const double here=water(him.x,him.y);
            if(here<(i==Giant?8.:i==Hammer?5.:3.) && !(i<Hammer && him.under && here>=2.6)) { f.rest=.5; return; }
            f.side=Any(0.,1.)<.5?1:-1;
        }
        const bool fast=him.wet && him.speed>(i==Giant?2.:him.under?7.:4.);
        double x=0.,y=0.,yaw=0.; Doing next=Doing::Pass;
        if(f.anchored) {                             // along the shore
            const double tx=-std::sin(f.lineYaw)*f.side,ty=std::cos(f.lineYaw)*f.side,back=Any(14.,24.);
            x=cx-tx*back; y=cy-ty*back; yaw=std::atan2(ty,tx);
        }
        else if(fast) {                              // he sails: it swims ahead of him, the same way, and he draws level
            const double off=(i==Giant?Any(9.,13.):Any(8.,13.))+beam,ahead=Any(30.,56.);
            const double c=std::cos(course),s=std::sin(course);
            x=him.x+c*ahead-s*off*f.side; y=him.y+s*ahead+c*off*f.side; yaw=Wrap(course-f.side*Any(0.,.2)); f.lineYaw=course; f.lineFar=off;
        }
        else if(him.under && i<Giant) {              // from the side of the picture, on its wide circle
            const bool goes=him.speed>1.5;                                   // he swims on: ahead of him, and already along with him
            const double off=him.angle+(goes?Any(.36,.85):Any(.4,1.2)),apart=goes?Any(9.,14.)+him.speed*.5:Any(9.,16.);
            const double at=him.look-f.side*off;
            x=him.x+std::cos(at)*apart; y=him.y+std::sin(at)*apart; yaw=goes?Wrap(course+f.side*Any(.2,.6)):Wrap(at+f.side*1.25); next=Doing::Round;
            f.radius=i==First?Any(6.4,7.6):i==Second?Any(7.6,9.):Any(8.4,10.);
        }
        else {                                       // straight across the picture, from one side to the other
            f.lineFar=(i==Giant?(him.under?Any(8.5,10.5):Any(11.,14.)):Any(13.,19.))+beam; f.lineYaw=Wrap(gaze+Any(-.25,.25));
            const double back=f.lineFar*std::tan(std::min(1.15,him.angle))+Any(3.,9.)+Long(i),c=std::cos(f.lineYaw),s=std::sin(f.lineYaw);
            const double lead=i==Giant?him.speed*9.:him.speed*3.;
            x=him.x+std::cos(course)*lead+c*f.lineFar+s*f.side*back; y=him.y+std::sin(course)*lead+s*f.lineFar-c*f.side*back; yaw=std::atan2(c*f.side,-s*f.side);
        }
        const double deep=water(x,y);
        if(deep<Need(i)+.3 || !Fits(i,x,y,yaw,water)) return;
        for(int n=1;n<=4;n++) if(water(x+std::cos(yaw)*n*2.2,y+std::sin(yaw)*n*2.2)<Need(i)) return;
        if(!f.anchored) for(int n=1;n<4;n++) if(water(x+(him.x-x)*n*.25,y+(him.y-y)*n*.25)<Need(i)*.8) return;   // not from behind a pier or a spit of land
        const Fish had=f; ++f.visit;
        f.x=x; f.y=y; f.yaw=yaw; f.floor=-deep+Belly(i);
        f.z=std::max(f.floor,him.under && him.wet?std::min(him.z,Fin(i)-.7):i==Giant?-6.:-2.7);
        bool good=Hidden(i,him) && (f.anchored || Gap(i,him)>(him.under?6.5:9.));
        for(int j=0;j<Count && good;j++) if(j!=i && all[j].Here() && Between(x,y,yaw,Long(i),all[j].x,all[j].y,all[j].yaw,Long(j))<5.) good=false;
        for(int j=0;j<sailing;j++) if(Clear(i,ships[j],0.,0.,0.)<8. || Clear(i,ships[j],3.,0.,0.)<5.) good=false;
        if(!good) { f=had; return; }
        f.speed=f.pace=i==Giant?1.4:fast?std::min(Cap(i),him.speed*.8):next==Doing::Round?std::max(2.2,std::min(Cap(i),him.speed*.95)):2.2; f.goX=std::cos(yaw)*f.speed; f.goY=std::sin(yaw)*f.speed; f.goZ=0.;
        f.aim=yaw; f.turn=f.pitch=f.bank=f.slideX=f.slideY=0.; f.tumble=-1.; f.think=0.; f.held=0.;
        Take(f,next,next==Doing::Round?Any(9.,14.):i==Giant?70.:45.);
    }
    void Go(int i,const Guest& him)
    {
        Fish& f=all[i]; const double was=f.beat; const Doing none=Doing::Gone;
        f.doing=none; f.tumble=-1.; f.beat=was-std::floor(was);
        f.rest=i==Giant?Any(110.,190.):him.under?(i==First?Any(5.,12.):i==Second?Any(9.,22.):Any(30.,60.)):him.wet?(i==First?Any(30.,60.):i==Second?Any(38.,80.):Any(60.,110.)):Any(28.,65.);
    }

    // ---- Where to

    struct Wish { double x=0.,y=0.,z=0.,vx=0.,vy=0.,pace=0.; bool chase=false; };

    Wish Want(int i,const Guest& him)
    {
        Fish& f=all[i]; Wish w;
        const double beam=him.wide+Thick(i),hx=std::cos(him.yaw)*him.speed,hy=std::sin(him.yaw)*him.speed,top=Fin(i);
        const double drift=.35*std::sin(f.beat*.9+i);
        w.z=him.under && him.wet?std::min(him.z+.15+drift-(i==Giant?.9:0.),top-(i==Giant?.9:.75)):top;
        switch(f.doing) {
        case Doing::Pass: {
            if(f.anchored) {
                const double tx=-std::sin(f.lineYaw)*f.side,ty=std::cos(f.lineYaw)*f.side,s=(f.x-f.anchorX)*tx+(f.y-f.anchorY)*ty;
                w.x=f.anchorX+tx*(s+7.); w.y=f.anchorY+ty*(s+7.); w.pace=i==Giant?1.4:1.9; f.running=s>15.;
            }
            else if(him.speed>(i==Giant?2.:him.under?7.:4.)) {    // he sails past it, or it goes with him
                const double c=std::cos(course),s=std::sin(course),along=(f.x-him.x)*c+(f.y-him.y)*s;
                w.x=him.x+c*(along+9.)-s*f.lineFar*f.side; w.y=him.y+s*(along+9.)+c*f.lineFar*f.side; w.pace=std::min(Cap(i)*.92,him.speed*(along>9.?.72:.95)); f.running=along<(i==Giant?-14.:6.);
            }
            else {
                const double c=std::cos(f.lineYaw),s=std::sin(f.lineYaw),tx=-s*f.side,ty=c*f.side,so=(f.x-him.x)*tx+(f.y-him.y)*ty;
                w.x=him.x+c*f.lineFar+tx*(so+7.); w.y=him.y+s*f.lineFar+ty*(so+7.); w.pace=(i==Giant?1.5:2.1)+him.speed*.25; w.vx=hx*.6; w.vy=hy*.6; f.running=so>(i==Giant?22.:6.);
            }
            break; }
        case Doing::Round: {                         // a wide calm circle at his own depth
            const double r=f.radius+beam,at=std::atan2(f.y-him.y,f.x-him.x)+f.side*Held(3.4/r,.2,.7);
            w.x=him.x+std::cos(at)*r; w.y=him.y+std::sin(at)*r; w.vx=hx; w.vy=hy; w.pace=2.1; w.chase=him.speed>.8;
            break; }
        case Doing::Beside: {
            const double nigh=him.under?4.4:6.2;
            if(moving) {                             // along with him, a little ahead, where he sees it
                const double at=course+f.side*(him.half>1.5?.95:.8),r=nigh+beam+him.half*.35;
                w.x=him.x+std::cos(at)*r; w.y=him.y+std::sin(at)*r; w.vx=hx; w.vy=hy; w.pace=2.; w.chase=true;
            }
            else {                                   // he lies still: slowly to and fro in front of him, in a long eight
                const double mid=(him.under?6.6:10.)+beam+him.half*.6,wideness=him.under?5.:7.5,c=std::cos(gaze),s=std::sin(gaze);
                const auto spot=[&](double ph) { const double a=std::sin(ph)*wideness*f.side,b=std::sin(2.*ph)*1.5; w.x=him.x+c*(mid+b)-s*a; w.y=him.y+s*(mid+b)+c*a; };
                spot(f.phase);
                for(int n=0;n<8 && std::hypot(w.x-f.x,w.y-f.y)<3.2;n++) { f.phase+=.12; spot(f.phase); }
                w.pace=him.under?1.7:1.9;
            }
            break; }
        case Doing::Leave: case Doing::Gone: {
            const double at=std::atan2(f.y-him.y,f.x-him.x)+Held(Wrap(f.yaw-std::atan2(f.y-him.y,f.x-him.x)),-.9,.9);
            w.x=him.x+std::cos(at)*90.; w.y=him.y+std::sin(at)*90.; w.pace=i==Giant?1.7:2.7;
            if(!him.under) w.z=i==Giant?-6.5:-3.2; else if(!him.wet) w.z=-3.;
            break; }
        }
        return w;
    }

    /** Ten times a second: which way, and how fast. Round the shore, piers, boats, him and each other. */
    template<class Water> void Think(int i,const Guest& him,Water& water)
    {
        Fish& f=all[i];
        const Wish w=Want(i,him);
        const double cap=Cap(i);
        double dx=w.x-f.x,dy=w.y-f.y;
        if(w.chase) {                                // as fast as he goes, and a little on top to get to its place
            const double apart=std::hypot(dx,dy),pull=std::min(apart*.55,w.pace+.6);
            dx=w.vx+(apart>1.e-6?dx/apart*pull:0.); dy=w.vy+(apart>1.e-6?dy/apart*pull:0.);
            f.pace=Held(std::hypot(dx,dy),.9,cap*.97);
        }
        else f.pace=std::min(w.pace,cap*.97);
        const double want=std::atan2(dy,dx),stretch=i==Giant?9.:3.2+1.5*f.speed;
        static constexpr double Tries[]={0.,.3,-.3,.65,-.65,1.05,-1.05,1.5,-1.5,2.1,-2.1,2.8,-2.8};
        double best=1.e9; const double before=f.aim;
        const double Soon[]={.5,1.1,him.speed>6.?1.9:1.6,him.speed>6.?3.:2.}; double spotX[4],spotY[4],spotYaw[4];   // where he will be
        for(int n=0;n<4;n++) Later(him,Soon[n],spotX[n],spotY[n],spotYaw[n]);
        for(double t:Tries) {
            const double a=Wrap(want+t),c=std::cos(a),s=std::sin(a);
            double cost=std::abs(t)+.30*std::abs(Wrap(a-f.yaw))+.22*std::abs(Wrap(a-before));
            for(double part:{.45,1.}) {
                const double px=f.x+c*(stretch*part+Long(i)*.7),py=f.y+s*(stretch*part+Long(i)*.7),deep=water(px,py);
                if(deep<Need(i)) cost+=part<1.?9.:4.5; else if(deep<Need(i)+.8) cost+=.5;
            }
            int n=0;
            for(double soon:Soon) {          // where he will be, and where it would be
                const double v=std::max(f.pace,1.2),px=f.x+c*v*soon,py=f.y+s*v*soon,hx=spotX[n],hy=spotY[n],hyaw=spotYaw[n]; ++n;
                const double g=Between(px,py,a,Long(i),hx,hy,hyaw,std::max(0.,him.half-him.wide))-him.wide-Thick(i);
                if(g<Keep+1.1) cost+=(Keep+1.1-std::max(0.,g))*(soon<1.?2.2:1.3);
            }
            for(int j=0;j<Count;j++) if(j!=i && all[j].Here()) {
                const double g=Between(f.x+c*2.4,f.y+s*2.4,a,Long(i),all[j].x+all[j].goX,all[j].y+all[j].goY,all[j].yaw,Long(j))-Thick(i)-Thick(j);
                if(g<1.8) cost+=(1.8-g)*1.2;
            }
            for(int j=0;j<sailing;j++) for(double soon:{1.,2.5}) {
                const Ship& b=ships[j]; if(std::abs(b.x-f.x)+std::abs(b.y-f.y)>16.+3.2*b.speed+b.half) break;
                const double g=Clear(i,b,soon,c*std::max(f.pace,1.2),s*std::max(f.pace,1.2)); if(g<3.) cost+=(3.-g)*.9;
            }
            if(cost<best) { best=cost; f.aim=a; }
        }
        // Room for it here and a little ahead: that is how deep it can go.
        const double c=std::cos(f.yaw),s=std::sin(f.yaw);
        double deep=water(f.x,f.y);
        for(double on:{Long(i)+.6,Long(i)+.6+f.speed*1.3}) { const double d=water(f.x+c*on,f.y+s*on); if(d>=Need(i)*.9) deep=std::min(deep,d); }
        f.floor=std::min(Fin(i)-.05,-deep+Belly(i));
        f.wantZ=std::max(f.floor,w.z);
        if(f.held>0.) {                              // against something: which way is out?
            double most=-1.; for(int n=0;n<8;n++) { const double a=n*Half*.25,ox=std::cos(a),oy=std::sin(a),d=std::min(water(f.x+ox*(Long(i)+1.),f.y+oy*(Long(i)+1.)),12.)+.4*std::min(water(f.x+ox*1.2,f.y+oy*1.2),12.)+std::cos(Wrap(a-f.aim)); if(d>most) { most=d; f.outX=ox; f.outY=oy; } }
        }
    }

    // ---- Swimming

    template<class Water> void Move(int i,double h,const Guest& him,Water& water)
    {
        Fish& f=all[i];
        if(!f.Here()) {
            f.rest-=h; f.think-=h;
            if(f.rest<=0. && f.think<=0.) { f.think=.1; Arrive(i,him,water); }
            return;
        }
        f.clock+=h;
        const double apart=std::hypot(f.x-him.x,f.y-him.y);
        const bool gone=Hidden(i,him);
        if(apart>260. || (gone && ((f.doing==Doing::Leave && f.clock>2.) || him.away || apart>85.))) { Go(i,him); return; }
        // What next?
        const bool ashore=!him.wet && !f.anchored;
        if(f.doing!=Doing::Leave && (him.away || ashore || (f.anchored && him.wet) || apart>75.)) Take(f,Doing::Leave,0.);
        if(f.anchored && f.doing==Doing::Leave) f.anchored=false;
        if(f.doing==Doing::Pass && (f.running || f.clock>f.span)) {
            if(i==Giant || f.anchored || him.speed>7.6 || Any(0.,1.)<(i==First?.12:.35)) Take(f,Doing::Leave,0.); else Take(f,Doing::Beside,Any(14.,26.));
        }
        if(f.doing==Doing::Round && ((f.clock>f.span && Pictured(i,him,-.15)) || f.clock>f.span+12. || !him.under || (moving && f.clock>.8))) { const double over=-(f.x-him.x)*std::sin(course)+(f.y-him.y)*std::cos(course); if(moving) f.side=over>0.?1:-1; Take(f,Doing::Beside,Any(15.,24.)); }
        if(f.doing==Doing::Beside && f.clock>f.span && f.tumble<0.) Take(f,Doing::Leave,0.);
        if(f.doing==Doing::Beside && him.speed>8.4) Take(f,Doing::Leave,0.);

        f.think-=h;
        if(f.think<=0.) { f.think=std::max(0.,f.think+.1); Think(i,him,water); }

        // The way it looks and the speed forward.
        const double off=Wrap(f.aim-f.yaw),quick=i==Giant?.28:std::min(1.7,.85+.16*him.speed);
        const double turnTo=Held(off*(i==Giant?.55:1.5),-quick,quick);
        f.turn+=Held((turnTo-f.turn)*Ease(h,.28),-4.*h,4.*h);
        {   // Its nose and its tail need room to turn as well.
            const double to=Wrap(f.yaw+f.turn*h);
            const auto room=[&](double a) { const double c=std::cos(a)*Long(i),s=std::sin(a)*Long(i); return std::min(water(f.x+c,f.y+s),water(f.x-c,f.y-s)); };
            const double then=room(to);
            if(then>=Need(i)*.72 || then>=room(f.yaw)) f.yaw=to;
            else { f.turn*=1.-Ease(h,.1); f.held=std::max(f.held,.5); }
        }
        const double cap=Cap(i),forward=std::min((f.fear>.8?std::max(f.pace,std::min(cap,f.fear)):f.pace)*(.62+.38*std::max(0.,std::cos(off))),cap);
        f.speed+=Held(forward-f.speed,-(i==Giant?.5:2.4)*h,(i==Giant?.4:2.2)*h);
        // Aside for him: where will he be, and how fast must it go to keep its distance?
        double px=0.,py=0.,haste=0.,closest=99.,when=0.; const double closestNow=Apart(i,him,0.,0.,0.);
        const double ownX=f.goX-f.slideX,ownY=f.goY-f.slideY,late=i==Giant?3.4:him.speed>6.?2.8:1.8;
        for(double part:{0.,.16,.34,.55,.78,1.}) {
            const double soon=part*late,g=Apart(i,him,soon,ownX,ownY),must=(Keep+(i==Giant?4.:1.3)-g)/std::max(.32,soon*.9);
            if(must>haste) { haste=must; when=soon; }
            closest=std::min(closest,g);
        }
        const double beside=Between(f.x,f.y,f.yaw,Long(i),him.x,him.y,him.yaw,him.half)-him.wide-Thick(i);
        if(beside<1.6 && haste<6.) { haste=std::max(haste,sinking>.3?6.:f.floor>him.z-Tall(i)-Keep-.3?4.:1.2); when=.3; }                                // right under him: out from there, slowly
        f.fear=haste;
        if(haste<=0.) f.bend=0.;
        if(haste>0.) {
            double hx,hy,hyaw; Later(him,when,hx,hy,hyaw);
            const double hc=std::cos(hyaw),hs=std::sin(hyaw),bx=f.x+ownX*when-hx,by=f.y+ownY*when-hy,t=Held(bx*hc+by*hs,-him.half,him.half);
            double ax=bx-hc*t,ay=by-hs*t; const double al=std::hypot(ax,ay);
            if(al>.05) { ax/=al; ay/=al; } else { ax=ay=0.; }
            // He comes from behind it: never back towards him, though he would be past it by then.
            if((f.x-him.x)*hc+(f.y-him.y)*hs>him.half) { const double back=ax*hc+ay*hs; if(back<0.) { ax-=back*hc; ay-=back*hs; } }
            // To the side, not on before his nose; the side it is on now.
            const double over=-bx*hs+by*hc,sg=std::abs(over)>.35?(over>0.?1.:-1.):double(f.dodge),lean=cap>1.12*him.speed && beside>1.?Held((Apart(i,him,0.,0.,0.)-3.)*.35,.12,.9):Held(him.speed*.22,0.,1.6);   // it can outrun him: away from him; a fast boat: out of its way
            f.dodge=sg>0.?1:-1; ax-=hs*sg*lean; ay+=hc*sg*lean;
            if(beside<1.6 && sinking<.3 && cap>1.12*him.speed && std::cos(f.yaw-him.yaw)>-.3) { ax=ax*.35+std::cos(f.yaw); ay=ay*.35+std::sin(f.yaw); }   // right over it: straight on, that is the quickest way out
            const double way=std::atan2(ay,ax),push=std::min(haste*Held(.8+haste*.45,1.,1.9),cap);
            if(haste>.4 && std::cos(f.yaw-way)<.1) f.speed=std::max(.6,f.speed-6.*h);     // it was on its way to his path
            double flee=way,least=1.e9,turned=0.;
            for(double bow:{0.,.45,-.45,.9,-.9,1.4,-1.4}) {                   // not onto the shore either
                const double c=std::cos(way+bow),s=std::sin(way+bow),here=1.2+Long(i)*.6,there=Long(i)+1.+std::max(f.speed,push)*1.2;
                const double cost=std::abs(bow)+(bow*f.bend<0.?1.1:0.)+(water(f.x+c*here,f.y+s*here)<Need(i)*.8?4.:0.)+(water(f.x+c*(here+there)*.5,f.y+s*(here+there)*.5)<Need(i)*.8?2.:0.)+(water(f.x+c*there,f.y+s*there)<Need(i)*.8?1.2:0.);
                if(cost<least) { least=cost; flee=way+bow; turned=bow; }
            }
            if(turned!=0.) f.bend=turned;                                     // left or right: it keeps to its choice
            const double full=push+std::max(0.,-std::cos(f.yaw-flee)*f.speed);      // and make up for its own way, if that is the wrong one
            px=std::cos(flee)*full; py=std::sin(flee)*full;
            if(haste>.8) f.aim=Wrap(flee);
        }
        // A ship comes: under the keel, and aside for as long as it is not that deep.
        bool below=false;
        for(int j=0;j<sailing;j++) {
            const Ship& b=ships[j]; if(std::abs(b.x-f.x)+std::abs(b.y-f.y)>14.+3.4*b.speed+b.half) continue;
            for(double soon:{0.,.6,1.3,2.2,3.2}) {
                const double g=Clear(i,b,soon,ownX,ownY); if(g>1.6) continue;
                below=true;
                if(f.z>Keel(i)+.2) {
                    const double bc=std::cos(b.yaw),bs=std::sin(b.yaw),over=-(f.x+ownX*soon-b.x)*bs+(f.y+ownY*soon-b.y)*bc,sg=over>0.?1.:-1.,push=std::min(cap,(1.6-g)/std::max(.35,soon));
                    px+=(-bs*sg-px/std::max(cap,1.))*push; py+=(bc*sg-py/std::max(cap,1.))*push;
                }
                break;
            }
        }
        if(f.held>0.) { px+=f.outX*1.2; py+=f.outY*1.2; }
        {   // Calm while there is room, quick when he is almost there.
            const double soft=Ease(h,haste>2.?.12:.3),most=Held(66.-14.*(closestNow-Keep),9.,66.)*h;
            double ax=(px-f.slideX)*soft,ay=(py-f.slideY)*soft; const double al=std::hypot(ax,ay); if(al>most) { ax*=most/al; ay*=most/al; }
            f.slideX+=ax; f.slideY+=ay;
        }
        double vx=std::cos(f.yaw)*f.speed+f.slideX,vy=std::sin(f.yaw)*f.speed+f.slideY; const double v=std::hypot(vx,vy);
        if(v>cap) { vx*=cap/v; vy*=cap/v; }
        // Up and down.
        const bool under=!him.under && ((closest<Keep+.6 && him.speed>4.5) || (f.held>.2 && closest<Keep+1.6));   // a boat right at it, or a pier behind it and he before it: down, below the keel
        const bool past=!under && beside<Keep+.5 && std::abs(f.z-him.z)>Tall(i)+1.2;   // right under him or over him: it stays there
        const double goal=std::max(f.floor-(below || under || past?Belly(i)*.32:0.),below && !past?std::min(f.wantZ,Keel(i)-.3):under?std::min(f.wantZ,-4.6):past?std::min(Fin(i),him.z+(f.z<him.z?-1.:1.)*(Tall(i)+Keep+.6)):f.wantZ),lift=i==Giant?(below || under || (haste>.5 && goal>f.z)?1.5:.55):below || under || (goal>f.z && f.z<f.floor)?2.4:std::max(1.1,std::min(2.4,him.speed*.5));
        f.goZ+=(Held((goal-f.z)*(under || below?2.2:1.1),-lift,lift)-f.goZ)*Ease(h,under || below?.2:.45);
        f.z=std::min(f.z+f.goZ*h,Fin(i)+.04);
        // Never into the bottom, the shore or a boat: it brakes in time, and otherwise it stays where it is and turns away.
        const double shoal=Need(i)*(haste>.5?.72:.9);
        const auto passes=[&](double x,double y) { const double d=water(x,y); return d>=shoal && f.z>=-d+Belly(i)*.6; };
        const double wx=f.x+vx*h,wy=f.y+vy*h,c=std::cos(f.yaw)*Long(i),s=std::sin(f.yaw)*Long(i);
        const bool clear=passes(wx,wy) && passes(wx+c,wy+s) && (i!=Giant || passes(wx-c,wy-s)),soonClear=clear && passes(wx+c+vx*.6,wy+s+vy*.6);
        f.held=clear?std::max(0.,f.held-h*1.2):std::min(1.,f.held+h*4.);
        if(!soonClear) f.speed=std::max(.5,f.speed-7.*h);
        if(!clear) {
            const double much=std::min(cap,std::hypot(f.slideX,f.slideY)),way=std::atan2(f.slideY,f.slideX); vx=vy=0.;
            if(much>.05) for(double t:{0.,.5,-.5,1.,-1.,1.5,-1.5}) {      // along the shore, then
                const double gx=std::cos(way+t)*much,gy=std::sin(way+t)*much,ox=f.x+gx*h,oy=f.y+gy*h;
                if(passes(ox,oy) && passes(ox+c,oy+s) && passes(ox-c,oy-s)) { vx=gx; vy=gy; break; }
            }
            if(vx==0. && vy==0. && passes(f.x+f.outX*.3,f.y+f.outY*.3)) { vx=f.outX*std::max(.8,much*.6); vy=f.outY*std::max(.8,much*.6); }   // out of the corner
            f.speed=std::max(.35,f.speed-7.*h);
            if(f.z<f.floor && f.goZ<.8) f.z=std::min(f.floor,f.z+(.8-std::max(0.,f.goZ))*h);
        }
        f.x+=vx*h; f.y+=vy*h;
        f.goX+=(vx-f.goX)*Ease(h,.08); f.goY+=(vy-f.goY)*Ease(h,.08);
        // How it lies in the water, and its tail.
        f.pitch+=(Held(std::atan2(f.goZ,std::max(1.,f.speed))*.85,-.55,.55)-f.pitch)*Ease(h,.35);
        f.bank+=(Held(f.turn*(i==Giant?.7:.5),-.55,.55)-f.bank)*Ease(h,.4);
        const double stroke=i==Giant?.13+.075*f.speed:.34+.155*std::max(f.speed,std::hypot(vx,vy)*.8),was=f.beat;
        f.beat+=stroke*h;
        if(f.tumble>=0.) { f.tumble+=stroke*h; if(f.tumble>=Rolling) f.tumble=-1.; }
        else if(i<Hammer && f.doing==Doing::Beside && f.clock>2.5 && f.rolls<2 && f.z<-1. && f.z-Thick(i)>f.floor-.5 && Pictured(i,him,-.2) && Gap(i,him)<7.5 && Gap(i,him)>2.6 && std::floor(f.beat)>std::floor(was) && f.clock<f.span-4.) {
            f.tumble=f.beat-std::floor(f.beat); ++f.rolls;
            f.clock=std::max(f.clock,f.rolls>1?f.span-6.:0.);
        }
    }
};
}
