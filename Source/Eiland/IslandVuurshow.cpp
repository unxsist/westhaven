#include "IslandVuurshow.h"
#include <algorithm>
#include <cmath>

namespace island::vuur
{
// Light, not paint: strong enough to glow, never pure, so that a white heart still fits in.
const float Colours[Dyes][3]={
    {1.f,.56f,.14f},{1.f,.07f,.05f},{.10f,1.f,.16f},{.10f,.26f,1.f},{1.f,.14f,.62f},{.08f,.80f,1.f},{1.f,.92f,.78f},{1.f,.27f,.03f},{.46f,.12f,1.f},{.55f,1.f,.10f},{.80f,.90f,1.f},{1.f,.38f,.07f}};

int LetterOf(char C)
{
    if(C>='a' && C<='z') C=char(C-32);
    if(C>='A' && C<='Z') return C-'A';
    if(C>='0' && C<='9') return 26+C-'0';
    return C=='!'?36:C=='<'?37:-1;
}

namespace
{
// How each kind is made. push: how fast it is thrown out (m/s), drag: how soon the air stops it (1/s): push/drag is how far it gets.
struct Make { int form; double life,push,drag,fall,inner; int stars,tails; double tail,wide; double loose,hang,sink,gleam; double change; double split,burst,beat; double extra; double light; int quads; };
const Make Makes[int(Soort::Count)]={
    // form life push drag fall inner|stars tails tail wide |loose hang sink gleam|change|split burst beat|extra|light|quads
    {0, 2.8,140.,2.25, 7.0,.24, 320, 4, .26,.50, 1.8, .70,3., .70, .52, 0.,  0., 0., 0., 3.0, 3840},       // Peony
    {0, 3.5,124.,2.05, 7.4,.00, 190, 9,1.05,.38, 2.2,1.15,3.,1.25, .60, 0.,  0., 0., 0., 2.7, 6144},       // Chrysanthemum
    {0, 6.6, 70.,1.15, 9.6,.00, 210,17,4.40,.30, 1.6,2.10,4.,1.60,1.10, 0.,  0., 0., 0., 2.1, 6144},       // Willow
    {2, 4.1,112.,1.45, 9.6,.00,  96,14,1.90,.52, 3.0,1.30,5.,1.50,1.10, 0.,  0., 0.,11., 2.4, 6144},       // Palm
    {1, 2.9,140.,2.30, 5.0,.00, 160, 5, .30,.54, 1.6, .80,3., .80, .60, 0.,  0., 0., 0., 3.2, 3840},       // Rings
    {1, 3.0,146.,2.30, 5.0,.00, 200, 5, .30,.52, 1.6, .80,3., .80,1.10, 0.,  0., 0., 1., 3.2, 3840},       // Saturn
    {0, 2.8,112.,1.90, 7.0,.00, 128, 9, .60,.50, 1.8, .80,3., .90,1.10,.82, 52., 0., 0., 3.0, 3840},       // Crossette
    {0, 5.4,104.,2.30, 6.4,.30, 340, 0, .10,.46, 0.6, .40,1., .16,1.10, 0.,  0.,4.6, 0., 2.6, 2048},       // Strobe
    {0, 1.75,116.,2.0, 7.0,.00, 130, 7, .70,.36, 0.0, .40,3., .00,1.10,1.25,-24.,0., 0., 2.4, 6144},       // Crackle
    {0, 7.4, 74.,1.55, 3.4,.45, 150, 7, .80,.60, 0.8, .90,1., .80,1.10, 0.,  0., 0.,3.0, 2.8, 2048},       // Leaves
    {3, 6.6,118.,1.05,11.5,.62, 220,16,4.20,.34, 2.0,2.10,4.,1.70,1.10, 0.,  0., 0.,.62, 2.1, 6144},       // Horsetail
    {0, 3.2,150.,2.25, 7.0,.38, 340, 5, .40,.46, 1.8, .80,3., .80, .45, 0.,  0., 0., 0., 2.9, 6144},       // Double
    {4, 4.6,130.,2.60, 2.0,.00, 256, 2, .05,.66, 0.0, .00,2., .00,1.10, 0.,  0., 0., 0., 5.4,  512},       // Figure: no glitter, it fills the drawing
    {4, 5.4, 52.,2.60, 1.2,.00,  64, 2, .05,.70, 0.0, .00,2., .00,1.10, 0.,  0., 0., 0., 6.5,  512},       // Letter
    {5, 1.7,  3.4,1.60,5.5,.00,   0, 0, .06,.22, 0.0,1.35,0.,1.00,1.10, 0.,  0., 0.,.9,  2.0, 2048},       // Comet
    {3, 2.0, 66.,1.25, 9.8,.60, 170, 6, .30,.26, 1.4, .50,4., .55,1.10, 0.,  0., 0.,.20, 1.9, 2048},       // Mine
    {3, 2.1, 36., .42, 9.8,.06,  12,14, .55,.26, 1.2, .55,5.,1.00,1.10, 0.,  0., 0.,.07, 2.4,  512},       // Candle
    {6, 9.0, 19., .75, 9.8,.00,   0, 0, .05,.030,0.0,1.70,0.,1.00,1.10, 0.,  0., 0.,.17, 1.6, 3840},       // Fountain
    {7, 9.0, 13.,1.90, 9.8,.00,   0, 0, .05,.030,0.0, .85,0.,1.00,1.10,13.,  0., 0.,1.1, 1.5, 2048},       // Wheel
    {8,15.0, 1.5, .42, 9.8,.00,   0, 0, .06,.10, 0.0,2.70,0.,1.00,1.10, 0.,  0., 0., 5., 1.8, 6144},       // Curtain
    {0, 1.0, 11.,3.00, 5.0,.30,  90, 3, .12,.028,1.2, .45,3., .60,1.10, 0.,  0., 0., 0., 1.6,  512},       // Glitter
    {0, 2.6,130.,2.20, 7.0,.00, 220, 7, .40,.40, 2.0, .60,3., .80,1.10, 0.,  0.,7.0, 0., 3.0, 3840}};      // Silver
}

Row Dress(const Shell& S,double windX,double windY,double floor,double share,double bright)
{
    const Make& M=Makes[int(S.kind)];
    const bool ground=S.kind>=Soort::Comet && S.kind<=Soort::Curtain;
    const double big=S.size, slow=ground?1.:.72+.28*big;                       // small ones are over sooner
    const double life=S.life>0.?S.life:M.life*slow;
    int stars=M.stars, quads=M.quads;
    if(share<1. && quads>512) {
        // Far away fewer sparks do: a smaller mesh, and the same shape.
        const int less=share<.34?std::max(512,quads/6):2048;
        if(less<quads) { quads=less<2048?512:2048; stars=std::max(24,int(stars*(share<.34?.45:.72))); }
    }
    if(S.kind==Soort::Crossette) stars=stars/4*4;
    int tails=M.tails;
    while(tails>0 && stars*(1+tails)>quads*7/10) tails--;
    const float* one=Colours[S.one%Dyes]; const float* two=Colours[S.two%Dyes];
    const double wide=M.wide*(ground?1.:std::pow(big,.62)), reach=ground?1.:big;
    double tail=M.tail; const double extra=S.kind==Soort::Figure?S.picture:S.kind==Soort::Letter?16+S.picture:S.kind==Soort::Leaves?M.extra*big:S.kind==Soort::Curtain?S.size:S.kind==Soort::Wheel || S.kind==Soort::Fountain?M.extra*1.:M.extra;
    const double push=M.push*(S.kind==Soort::Fountain || S.kind==Soort::Wheel || S.kind==Soort::Candle?std::sqrt(big):S.kind==Soort::Comet || S.kind==Soort::Curtain?1.:reach);
    Row R{};
    const double rows[36]={
        std::fmod(S.born,4096.), double(M.form)+std::min(.99,std::max(0.,.9*S.flash)), double(S.seed%1000003u), life,
        one[0],one[1],one[2], M.light*bright,
        two[0],two[1],two[2], M.change,
        push, M.drag, M.fall*(ground?1.:std::pow(big,.8)), M.inner,
        tail, double(stars), double(tails), wide,
        M.loose*(ground?1.:std::pow(big,.7)), M.hang*(ground?1.:slow), M.sink, M.gleam,
        windX, windY, M.split*(S.kind==Soort::Wheel?1.:slow), M.burst*reach,
        S.ax,S.ay,S.az, S.kind==Soort::Wheel?M.extra*std::sqrt(big):extra,
        floor, 0., M.beat, S.kind==Soort::Candle?.46:0.};
    for(int i=0;i<36;i++) R.d[i]=float(rows[i]);
    R.quads=quads;
    R.lasts=life*1.3+M.hang+(M.burst<0.?1.6:0.)+(S.kind==Soort::Candle?.46*stars:0.);
    R.reach=ground?60.:push/M.drag*1.25+20.*big;
    return R;
}

Row Smoke(const Shell& S,Haze how,double windX,double windY,double thick,uint32_t seed)
{
    const double big=S.size; const float* c=Colours[S.one%Dyes]; const float* d=Colours[S.two%Dyes];
    struct Way { double life,push,drag,small,large,rise; int arms,pieces; double step,fall,grey; };
    static const Way Ways[]={
        {15.,62.,2.1,5.,19.,.55,16,1,0.,0.,1.},          // Cloud
        {10.,96.,1.9,1.2,7.5,.30,16,11,.085,6.,0.},       // Arms
        {11.,0.,1.,.7,5.2,.25,1,20,.10,0.,1.},            // Trail
        {13.,2.2,.6,1.4,8.5,.50,3,14,.62,-1.2,1.}};       // Bank
    const Way& w=Ways[int(how)]; const double scale=how==Haze::Trail || how==Haze::Bank?std::sqrt(big):big;
    Row R{};
    const double rows[36]={
        std::fmod(S.born,4096.), double(int(how)), double(seed%1000003u), w.life*(.6+.4*std::min(1.4,big)),
        .10+.55*c[0],.10+.55*c[1],.10+.55*c[2], thick,
        .10+.55*d[0],.10+.55*d[1],.10+.55*d[2], w.grey,
        w.push*scale, w.drag, w.fall*scale, w.rise,
        w.small*scale, w.large*scale, double(w.arms), double(w.pieces),
        windX, windY, w.step, 0.,
        S.ax,S.ay,S.az, S.life,
        0.,0.,0.,0., 0.,0.,0.,0.};
    for(int i=0;i<36;i++) R.d[i]=float(rows[i]);
    R.quads=512; R.lasts=rows[3]+(w.pieces-1)*w.step; R.reach=w.push/w.drag*scale+60.;
    return R;
}

bool Tempo(const char* track,double& beat,double& first)
{
    static const struct { const char* name; double beat,first; } Pieces[]={
        {"mu_boat",.6,.581},{"mu_drive",.5085,.010},{"mu_fly",.6,.538},{"mu_hero",.46875,.078},{"mu_kerst",.375,.290},{"mu_night",.6,.384},{"mu_race",.4,.390},
        {"mu_sea",.41667,.394},{"mu_story",.375,.037},{"mu_walk",.54545,.344},{"mu_west",.5357,.291},{"mu_winter",.6,.069}};
    for(const auto& q:Pieces) if(std::string(track)==q.name) { beat=q.beat; first=q.first; return true; }
    return false;
}

namespace
{
// Somebody who makes a show: he thinks in "to the side, towards the public, up" and in the moment of the bang.
struct Maker
{
    Place P; Show S; uint32_t dice; double fx=1.,fy=0.,away=0.,far=330.,roomy=1.; int main=Gold,second=Red,third=White; double big=1.,wide=1.,high=1.;
    Maker(const Place& p,uint32_t seed) : P(p),dice(seed*2654435761u+977u)
    {
        const double x=p.toX-p.x,y=p.toY-p.y,l=std::hypot(x,y);
        if(l>1.) { fx=x/l; fy=y/l; }
        for(int i=0;i<4;i++) roll();
    }
    uint32_t roll() { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; return dice; }
    double any(double a,double b) { return a+(b-a)*double(roll()>>8)/16777216.; }
    // Colours that go together; every part of a show has its own three.
    void palette()
    {
        static const int Sets[][3]={{Gold,Red,White},{Blue,Silver2,Cyan},{Pink,Purple,White},{Lime,Gold,White},{Cyan,White,Blue},{Orange,Blue,Gold},{Purple,Lime,Gold},{Red,White,Blue},{Pink,Cyan,Gold}};
        const auto& q=Sets[roll()%9]; main=q[0]; second=q[1]; third=q[2];
    }
    double sx() const { return fy; }        // to the right, for somebody who stands with the public
    double sy() const { return -fx; }
    Shell make(Soort k,double side,double near_,double up,double size)
    {
        side*=P.spread; Shell q; q.kind=k; q.x=P.x+sx()*side+fx*(near_-away); q.y=P.y+sy()*side+fy*(near_-away); q.z=P.z+up; q.size=size; q.one=main; q.two=second; q.seed=roll()%900000u+1u;
        const double a=any(0.,6.28),z=any(.25,.95),r=std::sqrt(1.-z*z); q.ax=std::cos(a)*r; q.ay=std::sin(a)*r; q.az=z;
        return q;
    }
    // One that goes up and bursts at t, `side` metres from the middle and `up` high.
    Shell& air(double t,Soort k,double side,double up,double size,double from=0.,double near_=0.)
    {
        Cue c; c.shell=make(k,side*wide*roomy,near_,up*high,size*big); c.climb=1.05+up*high/150.; c.at=t-c.climb;
        from*=wide*P.spread; c.fromX=P.x+sx()*from-fx*away; c.fromY=P.y+sy()*from-fy*away; c.fromZ=P.z;
        if(k==Soort::Horsetail) { c.shell.ax=c.shell.ay=0.; c.shell.az=1.; }
        S.cues.push_back(c); return S.cues.back().shell;
    }
    // The one he talks about at breakfast: as large as his picture is high, from the water up to the edge.
    Shell& giant(double t,Soort k,int one,int two,double size=1.65)
    {
        const double r=std::min(43.*size*big,far*.27), up=std::clamp(far*.47-r,46.,185.); Shell& q=air(t,k,0.,up/high,r/(43.*big)); S.cues.back().giant=true; dye(q,one,two); q.flash=1.; return q;
    }
    // Something that burns where it stands. lean: to the side.
    Shell& ground(double t,Soort k,double side,double size,double life=0.,double lean=0.,double near_=0.,double up=0.)
    {
        Cue c; c.shell=make(k,side*wide,near_,up,size); c.shell.life=life; c.shell.ax=sx()*lean; c.shell.ay=sy()*lean; c.shell.az=1.; c.at=t; c.climb=0.;
        if(k==Soort::Wheel) { c.shell.ax=fx; c.shell.ay=fy; c.shell.az=.05; }
        c.fromX=c.shell.x; c.fromY=c.shell.y; c.fromZ=c.shell.z; S.cues.push_back(c); return S.cues.back().shell;
    }
    void dye(Shell& q,int one,int two) { q.one=one; q.two=two; }

    // ---- Figures of the dance
    void pair(double t,Soort k,double side,double up,double size) { Shell a=air(t,k,-side,up,size,-side*.6); Shell& b=air(t+.02,k,side,up,size,side*.6); b.one=a.one; b.two=a.two; }
    void fountains(double t,int n,double span,double life,double size=1.) { for(int i=0;i<n;i++) { Shell& q=ground(t+i*.0,Soort::Fountain,n>1?-span+2.*span*i/(n-1):0.,size,life); dye(q,i%2?second:Gold,White); } }
    void wheels(double t,double span,double life,double size=1.) { for(int s=-1;s<=1;s+=2) { Shell& q=ground(t,Soort::Wheel,s*span,size,life,0.,2.,3.2*std::sqrt(size)); dye(q,main,Gold); q.az=.05*s; } }
    void mines(double t,int n,double span,double step,double tilt) { for(int i=0;i<n;i++) { const double u=n>1?2.*i/(n-1)-1.:0.; Shell& q=ground(t+i*step,Soort::Mine,u*span,big,0.,u*tilt); dye(q,i%2?second:main,third); } }
    void candles(double t,int n,double span,double tilt,double size=1.) { for(int i=0;i<n;i++) { const double u=n>1?2.*i/(n-1)-1.:0.; Shell& q=ground(t+i*.15,Soort::Candle,u*span,size,0.,-u*tilt); dye(q,i%2?second:main,White); } }
    // From left to right, or from the middle outwards, each one a little later.
    void run(double t,int n,Soort k,double span,double up,double arch,double size,double step) { for(int i=0;i<n;i++) { const double u=n>1?2.*i/(n-1)-1.:0.; Shell& q=air(t+i*step,k,u*span,up+arch*(1.-u*u),size,u*span*.55); if(i%2) std::swap(q.one,q.two); } }
    void picture(double t,int which,double side,double up,double size)
    {
        static const int Dress_[Pictures][2]={{Red,Pink},{Gold,White},{Gold,White},{Lime,Orange},{Red,Cyan},{Gold,White},{Gold,Red},{White,Orange},{Orange,Pink}};
        Shell& q=air(t,Soort::Figure,side,up,size); q.picture=which; dye(q,Dress_[which][0],Dress_[which][1]); q.flash=.35;
    }
    void barrage(double t0,double t1,double step,double span,double low,double top,double size)
    {
        static const Soort Kinds[]={Soort::Peony,Soort::Chrysanthemum,Soort::Double,Soort::Crossette,Soort::Peony,Soort::Rings,Soort::Strobe,Soort::Crackle};
        int i=int(roll()%8u);
        for(double t=t0;t<t1;i++) {
            const double u=(t-t0)/(t1-t0); if(i%3==0) palette();
            Shell& q=air(t,Kinds[i%8],any(-span,span),low+(top-low)*(.25*any(0.,1.)+.75*u),size*any(.8,1.05),any(-span,span)*.6); if(roll()%4u==0u) std::swap(q.one,q.two);
            t+=step*(1.25-.5*u);
        }
    }
    void willows(double t,int n,double span,double up,double size) { for(int i=0;i<n;i++) { const double u=n>1?2.*i/(n-1)-1.:0.; Shell& q=air(t+.12*std::abs(i-(n-1)*.5),Soort::Willow,u*span,up*(1.+.12*(1.-u*u)),size,u*span*.5); dye(q,Gold,Amber); q.flash=i==n/2?1.:.1; } }
    void letters(double t,const std::string& text,double up,double most)
    {
        std::vector<int> row; for(char c:text) { const int k=LetterOf(c); if(k>=0 && row.size()<14) row.push_back(k); else if(c==' ') row.push_back(-1); }
        if(row.empty()) return;
        const double size=std::min(2.1,most/(17.*double(row.size()))), step=33.*size; int i=0;
        static const int Rainbow[]={Red,Orange,Gold,Lime,Cyan,Blue,Purple,Pink};
        for(int k:row) { const double side=step*(i-.5*(double(row.size())-1.)); if(k>=0) { Shell& q=air(t+i*.16,Soort::Letter,side/wide,up*roomy/high,size*roomy/big,side*.35/wide); q.picture=k; dye(q,Rainbow[i%8],White); q.flash=0.; q.life=6.4; } i++; }
    }

    // It is ready: in order, on the beat, and never more than three bright flashes in one second.
    Show finish(double beat)
    {
        double first=1.e9; for(const Cue& c:S.cues) first=std::min(first,c.at);
        for(Cue& c:S.cues) c.at-=first;
        if(beat>0.) {
            // The first bang lies on a whole beat, counted from the start of the show.
            const double half=beat*.5; double lead=0.;
            for(Cue& c:S.cues) { const double burst=std::round((c.at+c.climb)/half)*half; c.at=burst-c.climb; lead=std::min(lead,c.at); }
            const double push=std::ceil(-lead/beat-1.e-9)*beat; for(Cue& c:S.cues) c.at+=push;
        }
        std::stable_sort(S.cues.begin(),S.cues.end(),[](const Cue& a,const Cue& b) { return a.at+a.climb<b.at+b.climb; });
        double last=-9.;
        for(Cue& c:S.cues) {
            const double t=c.at+c.climb;
            if(c.shell.kind>=Soort::Comet && c.shell.kind<=Soort::Curtain && c.shell.kind!=Soort::Mine) { c.shell.flash=0.; continue; }
            if(c.shell.flash>.2) { if(t-last<Quick) c.shell.flash=.15; else last=t; }
        }
        std::stable_sort(S.cues.begin(),S.cues.end(),[](const Cue& a,const Cue& b) { return a.at<b.at; });
        for(const Cue& c:S.cues) S.length=std::max(S.length,c.at+c.climb+(c.shell.life>0.?c.shell.life:Makes[int(c.shell.kind)].life));
        return S;
    }
};
}

Show Plan(const Place& P,uint32_t seed,const std::string& name,double beat)
{
    using K=Soort; Maker m(P,seed); m.palette(); double t=3.;
    // Close by it stays lower and smaller: his picture ends some twenty-five degrees above the horizon. From further away it is a larger one, so that it does not shrink to a toy.
    { const double far=std::hypot(P.toX-P.x,P.toY-P.y)+(P.stage==Stage::Beach?Out:0.); m.far=std::clamp(far,150.,500.); m.high=std::clamp(far/340.,.55,P.stage==Stage::Beach?1.:1.45); m.big=m.high<1.?.5+.5*m.high:m.high; m.roomy=std::max(1.,m.high); }
    const uint32_t v=m.roll()%3u;
    switch(P.stage) {
    case Stage::Town: {
        // Quiet: one golden palm, answered left and right.
        m.giant(t,v==0?K::Double:v==1?K::Willow:K::Chrysanthemum,Gold,v==0?Red:Amber,1.5);
        m.pair(t+2.6,K::Peony,62.,92.,.85); m.pair(t+4.4,K::Peony,30.,122.,.85); t+=7.;
        m.palette(); m.run(t,5,K::Chrysanthemum,96.,92.,34.,.85,.55); m.candles(t+1.,4,70.,.35,1.3); t+=5.6;
        m.picture(t,int(m.roll()%9u),0.,108.,1.1); m.pair(t+1.7,K::Palm,92.,88.,.8); t+=5.;
        m.palette(); m.run(t,4,v==1?K::Crossette:K::Rings,80.,96.,22.,.9,.7); m.mines(t+1.2,5,80.,.14,.35); m.pair(t+3.6,K::Strobe,58.,112.,1.); t+=6.2;
        m.palette(); m.pair(t,K::Leaves,52.,104.,1.); m.air(t+1.,K::Saturn,0.,128.,1.05); m.mines(t+2.4,7,96.,.10,.5); t+=5.2;
        m.barrage(t,t+8.5,.42,100.,76.,124.,.95); m.mines(t+5.,7,96.,.08,.45); t+=9.2;
        m.giant(t,K::Double,Red,Gold); m.willows(t+1.4,5,110.,108.,1.05); m.picture(t+6.8,Heart,0.,104.,1.3);
        break; }
    case Stage::Stadium: {
        m.wide=.8;
        m.fountains(P.brief?2.:t-2.,6,52.,P.brief?6.:11.); if(P.brief) { t=2.4; m.mines(t,5,56.,.12,.45); m.run(t+1.1,5,K::Peony,70.,74.,20.,.62,.36); m.picture(t+3.4,v==0?Star:v==1?Smile:Heart,0.,92.,.9); m.mines(t+4.6,7,60.,.07,.5); m.willows(t+5.6,3,64.,96.,.8); break; }
        m.giant(t,K::Chrysanthemum,Gold,Red,1.5); t+=3.; m.run(t,6,K::Peony,84.,86.,24.,.8,.42); m.mines(t+2.6,6,56.,.12,.45); t+=5.; m.palette(); m.candles(t,6,58.,.4,1.3); m.run(t+1.4,4,K::Crossette,72.,100.,14.,.85,.7); t+=5.;
        m.picture(t,v==0?Star:v==1?Crown:Smile,0.,104.,1.15); m.pair(t+1.9,K::Rings,78.,98.,.85); m.pair(t+3.2,K::Strobe,46.,120.,.9); t+=5.2;
        m.barrage(t,t+6.,.38,92.,76.,122.,.9); m.mines(t+3.,7,64.,.08,.55); t+=6.6; m.giant(t,K::Double,Blue,Gold,1.6); m.willows(t+1.4,3,72.,108.,1.05);
        break; }
    case Stage::Harbour: {
        // Low and wide over the water: what hangs down is what the sea shows twice.
        m.wide=1.25; m.giant(t,K::Willow,Gold,Amber); m.pair(t+2.8,K::Chrysanthemum,84.,80.,.85); t+=5.6;
        m.palette(); m.mines(t,7,110.,.16,.4); m.run(t+1.6,6,K::Peony,110.,74.,30.,.8,.45); t+=6.; m.picture(t,v==0?Cat:v==1?Moon:Heart,0.,100.,1.15); m.fountains(t+.4,6,100.,9.,1.5); t+=4.6;
        m.palette(); m.pair(t,K::Horsetail,84.,96.,.95); m.pair(t+1.8,K::Leaves,40.,116.,1.); m.air(t+3.6,K::Saturn,0.,120.,1.1); t+=6.4;
        m.candles(t,6,110.,.45,1.4); m.barrage(t+.6,t+8.4,.42,112.,72.,122.,.95); t+=9.; m.giant(t,K::Double,Pink,Gold); m.willows(t+1.4,6,130.,104.,1.1);
        break; }
    case Stage::Castle: {
        m.giant(t,K::Chrysanthemum,Gold,Purple,1.55); m.pair(t+2.4,K::Palm,72.,98.,.8); t+=4.8;
        if(P.brief) { m.palette(); m.run(t,5,K::Peony,76.,86.,24.,.75,.42); m.picture(t+3.,v==0?Crown:v==1?Heart:Star,0.,110.,1.05); m.pair(t+4.6,K::Rings,66.,94.,.8); m.willows(t+6.4,3,70.,116.,1.); break; }
        m.main=Purple; m.second=Gold; m.third=White; m.fountains(t-1.,4,46.,10.,1.4); m.run(t,5,K::Chrysanthemum,80.,90.,26.,.8,.6); t+=4.8; m.picture(t,Crown,0.,114.,1.15); m.pair(t+1.8,K::Crossette,76.,96.,.85); t+=4.8;
        m.palette(); m.run(t,4,K::Rings,72.,98.,20.,.85,.6); m.mines(t+1.4,5,52.,.14,.4); t+=4.6; m.barrage(t,t+6.4,.40,84.,78.,124.,.9); t+=7.; m.giant(t,K::Double,Purple,Gold); m.willows(t+1.4,3,76.,110.,1.05); m.picture(t+6.6,Dino,0.,100.,1.3);
        break; }
    case Stage::Ship: {
        // From bow to stern along her whole length.
        m.main=Red; m.second=White; m.third=Blue; t=1.8; m.mines(t,7,130.,.13,.3); m.run(t+1.3,6,K::Peony,130.,70.,26.,.72,.32); m.fountains(t+.4,5,120.,7.,1.2); t+=4.2;
        m.palette(); m.picture(t,v==0?Heart:v==1?Star:Smile,0.,96.,1.05); m.pair(t+1.4,K::Palm,96.,86.,.85); m.pair(t+2.5,K::Crossette,52.,108.,.85); t+=3.8; m.mines(t,9,130.,.07,.5); m.barrage(t+.6,t+3.6,.36,120.,80.,120.,.8); t+=4.3; m.giant(t,K::Double,Red,White,1.5); m.willows(t+1.3,5,130.,104.,.95);
        break; }
    case Stage::Bell: {
        // Red, green and white, and snow of light.
        m.main=Red; m.second=White; m.third=Gold; t=2.4; m.pair(t,K::Peony,34.,70.,.7); m.main=Green; m.pair(t+1.1,K::Peony,62.,82.,.7); t+=2.8; m.picture(t,v==1?Heart:Star,0.,92.,.95); m.fountains(t-1.,4,30.,8.); t+=2.6;
        m.main=Silver2; m.second=White; m.pair(t,K::Strobe,48.,96.,.9); m.main=Red; m.second=Green; m.run(t+1.4,5,K::Chrysanthemum,70.,82.,18.,.7,.34); t+=4.6; m.giant(t,K::Strobe,Silver2,White); m.willows(t+1.5,3,62.,86.,.95);
        break; }
    case Stage::Launch: {
        t=2.; m.main=White; m.second=Orange; m.third=Gold; m.mines(t,7,84.,.10,.4); m.run(t+1.2,5,K::Horsetail,96.,84.,20.,.75,.36); t+=3.6; m.picture(t,Rocket,0.,108.,1.15); m.pair(t+1.6,K::Saturn,82.,100.,.9); t+=3.4; m.main=Cyan; m.second=White; m.pair(t,K::Strobe,54.,110.,.9); m.barrage(t+.8,t+4.4,.38,90.,86.,130.,.85); t+=5.; m.willows(t,3,80.,108.,1.);
        break; }
    case Stage::Finish: {
        m.wide=.72; t=.9; m.mines(t,2,40.,.05,-.5); m.candles(t+.2,4,46.,.5,1.2); m.run(t+1.4,5,K::Peony,74.,66.,20.,.62,.32); m.picture(t+3.6,v==0?Star:v==1?Crown:Car,0.,86.,.95); m.mines(t+4.9,6,56.,.08,.5); m.pair(t+5.6,K::Crossette,58.,84.,.75); m.willows(t+7.,3,62.,94.,.9);
        break; }
    case Stage::Light: {
        t=2.2; for(int i=0;i<4;i++) { Shell& q=m.air(t+i*.62,i%2?K::Chrysanthemum:K::Willow,-84.+56.*i,78.+i%2*24.,.85); m.dye(q,Gold,i%2?Red:Amber); } t+=3.6; m.palette(); m.pair(t,K::Rings,46.,100.,.85); m.picture(t+1.5,v==0?Moon:Star,0.,104.,1.); m.run(t+3.2,4,K::Horsetail,88.,88.,14.,.8,.3);
        break; }
    case Stage::Bridge: {
        t=1.; for(int s=-1;s<=1;s+=2) { Shell& q=m.ground(t,K::Curtain,s*4.,7.,24.); m.dye(q,Silver2,Gold); q.ax=m.sx()*s*150.; q.ay=m.sy()*s*150.; q.az=0.; }
        t+=9.; m.mines(t,2,150.,.05,-.35); m.pair(t+1.4,K::Peony,120.,80.,.85); m.pair(t+2.6,K::Chrysanthemum,60.,96.,.9); m.picture(t+4.2,Star,0.,110.,1.1); m.run(t+6.4,6,K::Peony,140.,80.,26.,.8,.36); m.giant(t+9.6,K::Chrysanthemum,Silver2,Blue); m.willows(t+11.,5,130.,106.,1.);
        break; }
    case Stage::Party: {
        t=1.8; m.pair(t,K::Peony,30.,60.,.6); m.picture(t+1.3,int(m.roll()%9u),0.,78.,.9); m.palette(); m.run(t+2.6,5,K::Chrysanthemum,60.,66.,18.,.62,.3); m.willows(t+4.8,3,52.,84.,.85);
        break; }
    case Stage::Together: {
        // Of two children: one has the left side and his own colours, the other the right side. They answer each other, come closer, and in the end it is one.
        static const int Mine[][2]={{Red,Pink},{Orange,Gold},{Pink,Purple}}, Yours[][2]={{Blue,Cyan},{Cyan,White},{Lime,Green}};
        const int* a=Mine[v]; const int* b=Yours[(v+m.roll()%3u)%3u];
        const auto two=[&](double at,K k,double side,double up,double size,double later) { Shell& p=m.air(at,k,-side,up,size,-side*.7); m.dye(p,a[0],a[1]); Shell& q=m.air(at+later,k,side,up,size,side*.7); m.dye(q,b[0],b[1]); };
        m.main=a[0]; m.second=b[0]; m.third=White; t=1.9; m.mines(t,2,44.,.05,-.5);
        for(int s=-1;s<=1;s+=2) { Shell& q=m.ground(t-.4,K::Fountain,s*40.,1.3,9.); m.dye(q,s<0?a[0]:b[0],White); }
        two(t+1.6,K::Peony,86.,84.,.9,.5); two(t+3.,K::Chrysanthemum,70.,100.,.95,.5); two(t+4.4,K::Rings,54.,88.,.9,.5); t+=6.4;
        m.picture(t,Smile,-46.,96.,1.05); m.picture(t+.5,Smile,46.,96.,1.05); m.candles(t+1.4,6,70.,.5,1.5); t+=4.4;
        two(t,K::Crossette,64.,98.,.95,.4); two(t+1.3,K::Strobe,44.,112.,.95,.4); two(t+2.6,K::Double,26.,96.,1.,.4); m.mines(t+3.2,8,84.,.08,.5); t+=4.6;
        m.barrage(t,t+6.6,.36,104.,76.,124.,1.); m.mines(t+3.,9,96.,.07,.55); t+=7.2;
        m.giant(t,K::Double,a[0],b[0],1.9); m.willows(t+1.3,7,140.,106.,1.15);
        m.picture(t+7.4,Heart,0.,104.,1.5);
        break; }
    case Stage::Beach: {
        // His own, the best of all. First what burns on the sand close to him, then out over the sea: gold first, then every colour.
        // (He stands right behind his rack: what burns on the ground stands at the edge of the water, and has gone out when the first one leaves. A moment of dark, and then that one, all alone.)
        t=2.2; m.away=21.; m.fountains(t-1.8,4,10.,7.6,.62); m.wheels(t+.6,16.,6.6,.9); m.candles(t+2.2,4,13.,.30,.8); t+=9.; m.away=Out;
        // These two leave from his own rack: he sees that he did it.
        { m.giant(t,K::Willow,Gold,Amber,1.6); Cue& c=m.S.cues.back(); c.fromX=P.x; c.fromY=P.y; }
        for(int s=-1;s<=1;s+=2) { m.air(t+2.4,K::Peony,s*74.,84.,.95); Cue& c=m.S.cues.back(); c.fromX=P.x+m.sx()*s*2.; c.fromY=P.y+m.sy()*s*2.; }
        m.palette(); m.pair(t+3.3,K::Chrysanthemum,28.,104.,.95); t+=5.6;
        static const int Loves[][4]={{Heart,Dino,Car,Smile},{Smile,Cat,Rocket,Star},{Dino,Crown,Moon,Heart}};
        m.picture(t,Loves[v][0],-50.,92.,1.05); m.picture(t+1.5,Loves[v][1],50.,92.,1.05); m.mines(t+2.6,7,76.,.12,.45); t+=4.4; m.palette(); m.run(t,5,K::Crossette,92.,82.,22.,.9,.5); m.pair(t+2.6,K::Strobe,54.,106.,1.); m.picture(t+4.1,Loves[v][2],0.,98.,1.2); t+=6.2;
        m.palette(); m.air(t,K::Saturn,-54.,98.,1.05); m.air(t+.7,K::Rings,54.,98.,1.05); m.pair(t+1.9,K::Leaves,88.,94.,1.); m.pair(t+3.,K::Horsetail,34.,92.,.95); m.candles(t+1.2,6,70.,.5,1.9); t+=5.6;
        m.barrage(t,t+8.6,.36,112.,74.,130.,1.); m.mines(t+3.,9,96.,.08,.5); m.mines(t+6.4,9,96.,.06,.55); t+=9.2; m.giant(t,K::Double,Red,Gold,1.9); m.willows(t+1.4,7,150.,108.,1.15);
        // The gold has to have come down first: then his name stands all alone in a dark sky, and the heart above it.
        if(!name.empty()) m.letters(t+8.4,name,76.,225.);
        m.picture(t+(name.empty()?7.6:10.6),name.empty()?Loves[v][3]:Heart,0.,name.empty()?98.:146.,name.empty()?1.3:.8);
        break; }
    case Stage::Eve: default: {
        // Midnight: long, and it keeps on growing.
        m.wide=1.2; m.giant(t,K::Willow,Gold,Amber,1.75); m.pair(t+2.4,K::Palm,84.,100.,.95); t+=4.6;
        if(!name.empty()) { m.letters(t+1.,name,120.,150.); t+=5.6; }
        for(int part=0;part<3;part++) {
            m.palette(); m.run(t,6,part==0?K::Peony:part==1?K::Chrysanthemum:K::Crossette,112.,88.,32.,.9,.42); m.mines(t+1.6,7,104.,.12,.4); t+=4.2;
            m.picture(t,part==0?Star:part==1?Smile:Heart,part==1?40.:part==0?-40.:0.,112.,1.15); m.pair(t+1.5,part==0?K::Rings:part==1?K::Strobe:K::Saturn,88.,106.,1.); m.pair(t+2.7,part==1?K::Horsetail:K::Leaves,46.,122.,.95); m.candles(t+.6,6,100.,.45,1.7); t+=4.8;
        }
        m.barrage(t,t+10.,.36,124.,76.,128.,1.); m.mines(t+4.,9,110.,.08,.5); m.mines(t+8.,9,110.,.06,.55); t+=10.6; m.giant(t,K::Double,Gold,White,1.9); m.willows(t+1.4,7,150.,108.,1.2); m.picture(t+7.6,Heart,0.,108.,1.5);
        break; }
    }
    return m.finish(beat);
}
}
