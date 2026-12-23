// How the dog moves: see IslandPaws.h. No engine types.
#include "IslandPaws.h"
#include <algorithm>

namespace island
{
namespace paws
{
namespace
{
constexpr double Half=1.57079632679, Round=6.28318530718, Deg=.01745329252;
V3 operator+(V3 a,V3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
V3 operator-(V3 a,V3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
V3 operator*(V3 a,double s) { return {a.x*s,a.y*s,a.z*s}; }
double Dot3(V3 a,V3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V3 Cross3(V3 a,V3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double Long(V3 a) { return std::sqrt(Dot3(a,a)); }
V3 Norm(V3 a) { const double l=Long(a); return l>1.e-9?a*(1./l):V3{0.,0.,1.}; }
V3 Mix(V3 a,V3 b,double k) { return a+(b-a)*k; }
M3 operator*(const M3& a,const M3& b)
{
    M3 c;
    for(int i=0;i<3;i++) for(int j=0;j<3;j++) c.m[i][j]=a.m[i][0]*b.m[0][j]+a.m[i][1]*b.m[1][j]+a.m[i][2]*b.m[2][j];
    return c;
}
V3 operator*(const M3& a,V3 v) { return {a.m[0][0]*v.x+a.m[0][1]*v.y+a.m[0][2]*v.z,a.m[1][0]*v.x+a.m[1][1]*v.y+a.m[1][2]*v.z,a.m[2][0]*v.x+a.m[2][1]*v.y+a.m[2][2]*v.z}; }
M3 Flip(const M3& a) { M3 c; for(int i=0;i<3;i++) for(int j=0;j<3;j++) c.m[i][j]=a.m[j][i]; return c; }
// About x: plus is nose down. About y: plus leans towards +x going up to down. About z: plus turns the nose to its left.
M3 Nod(double a) { const double c=std::cos(a),s=std::sin(a); return {{{1,0,0},{0,c,-s},{0,s,c}}}; }
M3 Roll(double a) { const double c=std::cos(a),s=std::sin(a); return {{{c,0,s},{0,1,0},{-s,0,c}}}; }
M3 Yaw(double a) { const double c=std::cos(a),s=std::sin(a); return {{{c,-s,0},{s,c,0},{0,0,1}}}; }
M3 Axes(V3 along,V3 side)                     // a frame with `along` as its z and `side` roughly its x
{
    const V3 z=Norm(along); V3 x=Norm(side-z*Dot3(side,z)); const V3 y=Cross3(z,x);
    return {{{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}}};
}
double Wrapped(double a) { while(a>3.14159265358979) a-=Round; while(a<-3.14159265358979) a+=Round; return a; }
double Soft(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }
double Part(double x) { return x-std::floor(x); }
double Go(double a,double b,double rate,double dt) { return a+(b-a)*(1.-std::exp(-rate*dt)); }
V3 Rest(Bone b) { const Joint& j=Joints[int(b)]; return {j.x,j.y,j.z}; }
int N(Bone b) { return int(b); }

// Hind left, fore left, hind right, fore right.
constexpr Bone Upper[4]={Bone::ThighL,Bone::ArmL,Bone::ThighR,Bone::ArmR}, Lower[4]={Bone::ShinL,Bone::ForeL,Bone::ShinR,Bone::ForeR};
constexpr Bone Ankle[4]={Bone::HockL,Bone::HandL,Bone::HockR,Bone::HandR};
constexpr double Sided[4]={1.,1.,-1.,-1.};
bool IsFore(int i) { return i&1; }
V3 Sole(int i) { return IsFore(i)?V3{Sided[i]*.0735,-.168,0.}:V3{Sided[i]*.074,.212,0.}; }    // where the paw stands at rest
}

double Dog::Rand() { seed=seed*1664525u+1013904223u; return double(seed>>8&0xffffff)/16777216.; }

V3 Dog::World(Bone b,V3 rest) const
{
    const Bend& B=bones[size_t(N(b))];
    const V3 p=B.r*rest+B.t;
    const double c=std::cos(on.yaw),s=std::sin(on.yaw);
    return {on.x-p.y*c+p.x*s,on.y-p.y*s-p.x*c,on.z+p.z};
}

void Dog::Export(float* out) const
{
    for(const Bend& b:bones) {
        static constexpr double F[3]={1.,-1.,1.};
        for(int i=0;i<3;i++) {
            for(int j=0;j<3;j++) *out++=float(F[i]*b.r.m[i][j]*F[j]);
            *out++=float(F[i]*(i==0?b.t.x:i==1?b.t.y:b.t.z)*100.);
        }
    }
}

void Dog::Step(const Stance& at,const Mood& wish,double dt,const Ground& floor)
{
    const bool first=fresh;
    fresh=false;
    on=at;
    if(first) { now=wish; pace=at.speed; lastYaw=at.yaw; lastZ=at.z; turn=0.; rise=0.; lift=0.; bounce=bounceV=0.; }
    dt=std::clamp(dt,0.,.1);
    clock+=dt;
    // ---- What it feels like, made smooth.
    const auto ease=[&](double& a,double b,double rate) { a=first?b:Go(a,b,rate,dt); };
    const bool still=std::abs(at.speed)<.25;
    ease(now.sit,wish.sit,still?7.:11.); ease(now.lie,wish.lie,wish.lie>now.lie?4.2:6.5); ease(now.sleep,wish.sleep,2.2); ease(now.bow,wish.bow,9.);
    ease(now.sniff,wish.sniff,6.); ease(now.dig,wish.dig,7.); ease(now.shake,wish.shake,wish.shake>now.shake?9.:6.); ease(now.swim,wish.swim,6.); ease(now.air,at.flying?1.:0.,at.flying?13.:17.);
    ease(now.tuck,wish.tuck,8.); ease(now.wag,wish.wag,5.); ease(now.pant,wish.pant,2.5); ease(now.carry,wish.carry,14.); ease(now.happy,wish.happy,5.); ease(now.alert,wish.alert,8.); ease(now.stroke,wish.stroke,6.); ease(now.head,wish.head,5.); ease(now.sill,wish.sill,6.);
    now.bark=wish.bark;
    if(!first && dt>0.) {
        const double w=Wrapped(at.yaw-lastYaw)/dt;
        turn=Go(turn,std::clamp(w,-9.,9.),12.,dt);
        // What its legs do not follow at once: it sinks through them after a landing and over a kerb.
        const double v=(at.z-lastZ)/dt;
        if(!at.flying && std::abs(at.z-lastZ)<.8 && !at.rides) lift+=at.z-lastZ; else if(std::abs(at.z-lastZ)>=.8) lift=0.;
        if(at.flying) lift=Go(lift,0.,8.,dt);
        const double knock=at.flying?0.:std::clamp(lastV,-7.,0.);
        if(lastV<-2. && !at.flying) bounceV+=knock*.30;
        lastV=at.flying?v:0.;
        lift=std::clamp(lift,-.5,.5);
        lift=Go(lift,0.,9.,dt);
        bounceV+=(-bounce*260.-bounceV*21.)*dt; bounce=std::clamp(bounce+bounceV*dt,-.13,.06);
    }
    lastYaw=at.yaw; lastZ=at.z;
    pace=first?at.speed:Go(pace,at.speed,14.,dt);
    const double v=std::abs(pace), poseLow=std::max(now.sit,now.lie);
    const double free=(1.-now.swim)*(1.-now.air)*(at.rides?0.:1.);

    // ---- The gait: which paw when. One turn of `phase` is one stride.
    const double wantGait=v<1.35?0.:v<3.9?1.:2.;
    // It does not waver between two gaits at the border.
    if(!(std::abs(wantGait-gait)<1.4 && ((v>1.15 && v<1.6) || (v>3.5 && v<4.3)))) gait=first?wantGait:gait+std::clamp(wantGait-gait,-dt*4.5,dt*4.5);
    const double trot=std::clamp(gait,0.,1.), run=std::clamp(gait-1.,0.,1.);
    const double stride=std::max(.30,(.42+.30*v)*(1.-trot)+(.62+.27*v)*trot*(1.-run)+(1.15+.235*v)*run);
    const double beat=v/stride;                                   // strides a second
    const double duty=(.66*(1.-trot)+.46*trot)*(1.-run)+.30*run;
    phase=Part(phase+beat*dt*(pace<0.?-1.:1.));
    static constexpr double WalkAt[4]={0.,.25,.5,.75}, TrotAt[4]={0.,.5,.5,1.}, RunAt[4]={0.,.52,.14,.66};
    double off[4];
    for(int i=0;i<4;i++) off[i]=(WalkAt[i]*(1.-trot)+TrotAt[i]*trot)*(1.-run)+RunAt[i]*run;

    // ---- The trunk. Where the hips are and how it leans, as a mix of the poses.
    const double P=phase*Round;
    const double moving=Soft(v/.5)*free;
    breath+=dt*(1.3+3.4*now.pant);
    sway+=dt;
    double hipY=0., hipZ=0., nose=0., loinNod=0., chestNod=0., rollB=0., yawB=0.;
    // Walking: the trunk rolls and swings a little. Trotting: it bounces twice a stride. At a gallop it bends and stretches.
    hipZ+=moving*((1.-trot)*(1.-run)*.006*std::cos(2.*P+1.)+trot*(1.-run)*(.013*std::cos(2.*P-.6))+run*(.030*std::cos(P-2.2)-.012));
    nose+=moving*run*(-.135*std::cos(P-.35)); loinNod+=moving*run*(.20*std::cos(P+2.7)+.05); chestNod+=moving*run*(.13*std::cos(P+2.6));
    yawB+=moving*(1.-run)*.045*std::cos(P)*(1.-.4*trot); rollB+=moving*(1.-run)*.035*std::sin(P);
    rollB-=std::clamp(turn*v*.020,-.22,.22)*free;                 // into the bend
    const double pull=std::clamp((at.speed-pace)*.16,-.16,.16)*free; nose+=pull; hipZ-=std::abs(pull)*.12;
    hipZ+=.0022*std::sin(breath*Round)*(1.-moving);
    // Sitting, lying, bowing. Each is one trunk position; they follow each other without a jump.
    const double S=Soft(now.sit)*(1.-Soft(now.lie)), L=Soft(now.lie), B=Soft(now.bow)*(1.-S)*(1.-L), D=Soft(now.dig), W=now.swim, A=now.air*(1.-W);
    hipY+=S*-.030+L*-.005; hipZ+=S*-.312+L*-.287; nose+=S*-.80+L*.035;
    loinNod+=S*.10; chestNod+=S*.17;
    nose+=B*.46; hipZ+=B*.012; chestNod+=B*.05;
    nose+=D*.34; hipZ+=-.030*D;
    nose+=Soft(now.sniff)*(1.-S)*(1.-L)*.15;
    // Swimming: nearly under, the nose up. `z` is then the surface.
    if(W>0.) { hipZ+=W*(-.665+.010*std::sin(paddling*Round)); nose+=W*(-.13+.02*std::sin(paddling*Round+1.)); rollB+=W*.05*std::sin(paddling*Round*.5); }
    paddling+=dt*(1.25+.22*v);
    // In the air: up with the nose and then down with it.
    if(A>0.) { const double up=std::clamp(at.vz,-7.,7.); nose+=A*std::clamp(-up*.055,-.36,.30); loinNod+=A*.10*(up>0.?-1.:1.)*std::min(1.,std::abs(up)/3.); hipZ+=A*.02; }
    hipZ+=bounce*(1.-poseLow)*(1.-W);
    nose+=-slopeP*free;                                           // along the slope (found below, one picture later)
    nose+=at.rides || at.flying?-at.pitch:0.;
    const double bankB=(at.rides || at.flying?at.bank:slopeB*free);
    // Shaking itself dry: from the head to the tail, quickly to and fro.
    shaking+=dt*(now.shake>.02?1.:0.); if(now.shake<.02) shaking=0.;
    const double rattle=now.shake*Soft(shaking/.12);
    const auto Shiver=[&](double lag) { return std::sin((shaking*6.2-lag)*Round)*rattle; };
    const double wagBody=now.happy*(1.-moving)*std::sin(wagging)*.12*(1.-L);

    const V3 hips=Rest(Bone::Hips);
    std::array<M3,size_t(BoneCount)> R;                           // the turn of each bone in the dog's own space
    std::array<V3,size_t(BoneCount)> T;                           // where its joint is
    const auto set=[&](Bone b,const M3& turned,V3 joint) { R[size_t(N(b))]=turned; T[size_t(N(b))]=joint; };
    const auto child=[&](Bone b,const M3& local) {
        const int p=Joints[N(b)].parent;
        const V3 rel=Rest(b)-Rest(Bone(p));
        set(b,R[size_t(p)]*local,T[size_t(p)]+R[size_t(p)]*rel);
    };
    // The trunk turns about a point between the shoulders and the hips, so that neither end drives into the ground on a slope.
    // With the haunches on the ground it turns about the hips.
    const double about=-.15*(1.-S)*(1.-B);
    const M3 trunk=Yaw(yawB)*Nod(nose)*Roll(rollB-bankB);
    const V3 lever{0.,about,0.};
    V3 root=V3{hips.x,hips.y+hipY,hips.z+hipZ-lift*free*.75}+lever-trunk*lever;
    set(Bone::Hips,trunk*Roll(.42*Shiver(.20))*Yaw(wagBody),root);
    child(Bone::Loin,Nod(loinNod)*Yaw(-wagBody*1.2-std::clamp(turn*.035,-.16,.16)*free)*Roll(-.10*Shiver(.14)));
    child(Bone::Chest,Nod(chestNod)*Yaw(-wagBody*.6-std::clamp(turn*.035,-.16,.16)*free)*Roll(.34*Shiver(.06)-.32*Shiver(.20)));

    // ---- The head: where it looks, and what it does with its neck.
    const double cy=std::cos(at.yaw),sy=std::sin(at.yaw);
    const M3 chest=R[size_t(N(Bone::Chest))];
    double wantYaw=0., wantPitch=0.;
    if(at.watching && now.sniff<.5 && now.dig<.5) {
        const V3 eye=T[size_t(N(Bone::Chest))]+chest*V3{0.,-.28,.22};
        const double dx=at.lookX-at.x,dy=at.lookY-at.y;
        const V3 to{dx*sy-dy*cy,-(dx*cy+dy*sy),at.lookZ-at.z};
        const V3 d=to-eye;
        wantYaw=std::atan2(d.x,-d.y); wantPitch=-std::atan2(d.z,std::max(.15,std::hypot(d.x,d.y)));
        if(std::abs(wantYaw)>2.5) wantYaw=0.;                     // right behind it: it does not break its neck, it turns round
        // On the run it only glances aside, with its head low along its back it would look like an owl.
        const double reach=1.35-.70*std::clamp((v-1.)/2.,0.,1.); wantYaw=std::clamp(wantYaw,-reach,reach); wantPitch=std::clamp(wantPitch,-.85,.55);
    } else wantYaw=std::clamp(-turn*.16,-.6,.6)*free;
    // Now and then it holds its head to one side: what did you say?
    nextTilt-=dt; if(nextTilt<0.) { nextTilt=3.+5.*Rand(); tilt=(poseLow>.5 || now.alert>.5) && at.watching && Rand()<.55?(Rand()<.5?-.34:.34):0.; }
    lookYaw=first?wantYaw:Go(lookYaw,wantYaw,v>1.5?5.:7.5,dt); lookPitch=first?wantPitch:Go(lookPitch,wantPitch,6.5,dt);
    const double bodyNose=nose+loinNod+chestNod;                  // what the neck has to undo to keep the head level
    const double sniffing=Soft(now.sniff)*(1.-S)*(1.-L), snuffle=sniffing*(.05*std::sin(clock*9.)+.05*std::sin(clock*2.3));
    const double bob=moving*((1.-trot)*.050*std::sin(2.*P+.4)+trot*(1.-run)*.020*std::sin(2.*P));
    double neck=-.02-bodyNose*.42+lookPitch*.28+bob+run*moving*.34+trot*(1.-run)*moving*.10, nape=-bodyNose*.30+lookPitch*.22-run*moving*.06, head=-bodyNose*.28+lookPitch*.50-bob*.8-run*moving*.26-trot*(1.-run)*moving*.06;
    neck+=sniffing*1.42+snuffle; nape+=sniffing*.50; head+=sniffing*-.42+snuffle*.5;
    neck+=D*.75; nape+=D*.25; head+=D*.10+D*.08*std::sin(digging*Round*2.);
    neck+=W*-.36; nape+=W*-.16; head+=W*.40;
    neck+=S*.20; nape+=S*.02; head+=S*-.22;                       // sitting: the neck leans forward over the chest
    neck+=now.sill*.52; nape+=now.sill*.10; head+=now.sill*-.60;
    neck+=L*-.10; nape+=L*-.12; head+=L*.20;
    neck+=L*now.sleep*.98; nape+=L*now.sleep*.36; head+=L*now.sleep*-.62;
    neck+=now.stroke*-.10; head+=now.stroke*-.22;
    const double barked=now.bark>0.?std::sin(std::clamp(now.bark/.22,0.,1.)*3.14159):0.;
    neck+=-.12*barked; head+=-.26*barked;
    const double yawN=lookYaw*(1.-sniffing)*(1.-D)*(1.-.8*now.sleep*L)+sniffing*.22*std::sin(clock*1.1);
    const double lean=tilt*Soft(poseLow+now.alert)*(1.-now.sleep)+now.stroke*.20*std::sin(clock*1.7);
    child(Bone::Neck,Yaw(yawN*.36)*Nod(neck)*Roll(-.20*Shiver(.06)));
    child(Bone::Nape,Yaw(yawN*.30)*Nod(nape));
    child(Bone::Head,Yaw(yawN*.34)*Nod(head)*Roll(lean+.62*Shiver(0.)-.2*Shiver(.06)));
    // Larger from here on: the head, the jaw, the ears and the eyes.
    const M3 skull=R[size_t(N(Bone::Head))];
    // The mouth. Panting, barking, a ball between its teeth.
    panting+=dt*3.1;
    const double gape=std::max({.30*now.pant*(.80+.20*std::sin(panting*Round)),.46*barked,.42*now.carry,.10*now.happy*(1.-now.sleep)});
    jaw=first?gape:Go(jaw,gape,30.,dt); tongue=first?now.pant:Go(tongue,now.pant*(1.-now.carry),4.,dt);
    const auto grown=[&](Bone b,const M3& local) {
        const int p=Joints[N(b)].parent;
        const V3 rel=Rest(b)-Rest(Bone(p));
        set(b,R[size_t(p)]*local,T[size_t(p)]+R[size_t(p)]*(rel*at.large));
    };
    grown(Bone::Jaw,Nod(jaw)); grown(Bone::Tongue,Nod(.22*tongue+.10*tongue*std::sin(panting*Round-.8)));
    // The ears hang on springs: they fly up when it runs and flap when it shakes itself.
    {
        const double swing=std::clamp((v*.085*(1.-now.swim)+now.head*.75)+moving*trot*.13*std::sin(2.*P)+moving*run*.30*std::sin(P+.6),-.2,1.);
        flopV+=((swing-flop)*210.-flopV*17.)*dt; flop=std::clamp(flop+flopV*dt,-.5,1.3);
        earTwitch=Go(earTwitch,0.,7.,dt); if(Rand()<dt*.16 && v<.5) earTwitch=1.;
    }
    const double back=.5*flop-.10*now.alert+.25*now.stroke, flutter=now.head*.18*std::sin(clock*31.);
    for(int s=0;s<2;s++) {
        const double q=s?-1.:1.;
        const double fly=.95*std::abs(Shiver(.04))+flop*.42+flutter*(s?1.:-1.);
        grown(s?Bone::EarR:Bone::EarL,Nod(-back*.45)*Roll(-q*fly*.7)*Yaw(-q*.12*now.alert+(s?0.:.3*earTwitch)));
        grown(s?Bone::TipR:Bone::TipL,Nod(-back*.50)*Roll(-q*(fly*.8+.2*flutter)));
    }
    // The eyes blink; asleep and when it is stroked they close.
    blink-=dt; if(blink<0.) blink=2.2+3.8*Rand();
    const double shut=std::max({blink<.14?std::sin(blink/.14*3.14159):0.,now.sleep*L,.62*now.stroke,.8*std::min(1.,rattle*1.4)});
    lid=first?shut:Go(lid,shut,34.,dt);
    grown(Bone::LidL,Nod(1.42*lid-.10)); grown(Bone::LidR,Nod(1.42*lid-.10));
    // The tail. High when it is glad, low when it runs, a rudder when it swims. The wag runs down it like a wave.
    wagging+=dt*(9.+9.*now.wag+4.*now.happy);
    {
        const double want=.02-.42*moving*run-.10*moving*trot+.25*now.alert+.14*now.wag-.02*S-.35*W-L*.78+D*.30+B*.10-.25*A+now.head*-.2;
        trailV+=((want-trailP)*70.-trailV*11.)*dt; trailP+=trailV*dt; if(first) { trailP=want; trailV=0.; }
        const double wide=(.10+.52*now.wag)*(1.-.75*now.sleep)*(1.-.5*moving*run), lagging=std::clamp(-turn*.07,-.35,.35);
        const Bone links[5]={Bone::Tail1,Bone::Tail2,Bone::Tail3,Bone::Tail4,Bone::Tail5};
        const double rudder=W*.30*std::sin(paddling*Round*.5);
        for(int i=0;i<5;i++) {
            const double wave=std::sin(wagging-i*.62)*wide*(i==0?.75:.42)+(lagging+rudder)*(i==0?.6:.3);
            const double up=i==0?trailP-nose*.35*(1.-S):-.02+at.curl*(.20+.16*i)*(1.-.6*W)-.07*moving*run+.16*L+(moving*trot*.05+.05*now.wag)*std::sin(2.*P-i*.7)*(1.-S)-S*.06;
            child(links[i],Yaw(wave+(i==1?.5*Shiver(.26):0.))*Nod(i==0?up:up));
        }
    }

    // ---- The paws. Each one is either down, and stays where it is, or on its way to where it will be needed.
    const double c=cy,s0=sy;
    const auto Out=[&](V3 p) { return V3{at.x-p.y*c+p.x*s0,at.y-p.y*s0-p.x*c,at.z+p.z}; };
    const auto In=[&](V3 w) { const double dx=w.x-at.x,dy=w.y-at.y; return V3{dx*s0-dy*c,-(dx*c+dy*s0),w.z-at.z}; };
    digging+=dt*2.7;
    slid=0.;
    V3 sole[4]; double heel[4]={0.,0.,0.,0.}, airborne[4]={0.,0.,0.,0.};
    const double swingShare=1.-duty;
    const bool locked=!at.rides && !at.flying && now.swim<.5;
    int lifted=0; for(int i=0;i<4;i++) lifted+=!foot[i].down;
    for(int i=0;i<4;i++) {
        Foot& f=foot[i];
        const bool fore=IsFore(i);
        const double q=Sided[i];
        // Where it stands when nothing moves, in each pose.
        V3 home=Sole(i);
        if(fore) home=Mix(Mix(Mix(home,{q*.078,-.150,0.},S),{q*.088,-.455,0.},L),{q*.085,-.415,0.},B);
        else home=Mix(Mix(home,{q*.118,.030,0.},S),{q*.135,.075,0.},L);
        home.x*=1.-.18*moving*trot;                               // faster means closer to the middle line
        V3 spot=Out(home);
        if(locked) {
            if(first || Long(f.at-spot)>1.3) { f.at=spot; f.at.z=floor(spot.x,spot.y,at.z+.35); f.down=true; }
            const double wide=std::hypot(f.at.x-spot.x,f.at.y-spot.y);
            const double p=Part(phase-off[i]);
            const bool paced=v>.22 && moving>.2;
            const double far=std::max(.10,v*duty/std::max(.2,beat)*.5);
            if(f.down) {
                const bool lead=paced && (p>=duty || wide>far*1.9+.10);
                // Standing still it puts right what stands wrong: one paw after the other.
                const bool mend=!paced && wide>(poseLow>.3 || now.bow>.3?.030:.060) && lifted<(poseLow>.3 || std::abs(turn)>1.5?2:1) && !(i>=2?!foot[i-2].down:!foot[i+2].down);
                if(lead || mend) { f.down=false; f.from=f.at; f.t=0.; f.quick=!paced || p<duty; f.took=f.quick?(v>1.?.11:.19):0.; ++lifted; }
            }
            if(!f.down) {
                double s=0., left=0.;
                if(f.quick) { f.t+=dt; s=f.t/f.took; left=std::max(0.,f.took-f.t); }
                else {
                    s=p>=duty?(p-duty)/swingShare:1.; left=(1.-s)*swingShare/std::max(.2,beat);
                    if(!paced) { f.quick=true; f.took=.16; f.t=s*f.took; f.from=f.at; s=0.; f.t=0.; }
                    if(s<f.t) s=1.;                                // the stride went round: it is down
                    f.t=s;
                }
                // The place it will be in the middle of its next time on the ground.
                const double ahead=left+(paced?duty/std::max(.2,beat)*.5:0.), yawThen=at.yaw+turn*std::min(ahead,.25);
                const double fx=std::cos(at.yaw+turn*left*.5),fy=std::sin(at.yaw+turn*left*.5);
                const double cc=std::cos(yawThen),ss=std::sin(yawThen);
                V3 aim{at.x-home.y*cc+home.x*ss+fx*pace*ahead,at.y-home.y*ss-home.x*cc+fy*pace*ahead,0.};
                aim.z=floor(aim.x,aim.y,at.z+.35);
                if(std::abs(aim.z-at.z)>.62) aim.z=at.z;
                const double g=Soft(s), high=(f.quick?.035:(.045+.016*std::min(v,6.)))+std::max(0.,aim.z-f.from.z)*.7;
                V3 w=Mix(f.from,aim,g); w.z=f.from.z+(aim.z-f.from.z)*Soft(s*1.35)+high*std::sin(3.14159*std::min(1.,s*1.04));
                airborne[i]=std::sin(3.14159*std::clamp(s,0.,1.));
                f.at=w;
                if(s>=1.) { f.at=aim; f.down=true; f.t=0.; --lifted; if(paced) ++steps; }
            }
            sole[i]=In(f.at);
        } else {
            f.down=!at.flying && at.rides; f.at=spot;
            sole[i]=home; sole[i].z=0.; if(fore) sole[i].y+=.06*now.sill;
        }
        // Digging: the forepaws scratch by turns.
        if(fore && D>.01) {
            const double k=Part(digging+(q>0.?0.:.5)), a=k*Round;
            const V3 scratch{q*.052,-.300-.100*std::cos(a),.002+.085*std::max(0.,std::sin(a))};
            sole[i]=Mix(sole[i],scratch,D); heel[i]+=D*.5*std::max(0.,std::sin(a));
        }
        if(W>0.) {                                                // paddling, one after the other
            const double a=(paddling+(fore?0.:.25)+(q>0.?0.:.5))*Round;
            const V3 paddle=fore?V3{q*.085,-.235-.115*std::cos(a),-.335+.085*std::sin(a)}:V3{q*.085,.290-.100*std::cos(a),-.365+.070*std::sin(a)};
            sole[i]=Mix(sole[i],paddle,W); heel[i]+=W*(fore?.5:.35)*(.5+.5*std::sin(a));
        }
        if(A>0.) {                                                // stretched on the way up, reaching for the ground on the way down
            const double up=std::clamp(at.vz*.22,-1.,1.);
            const V3 leap=fore?V3{q*.070,-.325-.06*up,.135+.10*up}:V3{q*.070,.395+.11*up,.120-.02*up};
            const V3 hang=fore?V3{q*.085,-.22,.10}:V3{q*.090,.17,.07};          // under a parachute
            V3 w=Mix(leap,hang,now.tuck);
            w=trunk*(w-hips)+hips;
            sole[i]=Mix(sole[i],w,A); heel[i]+=A*(1.-now.tuck)*(fore?-.25:.6); airborne[i]=std::max(airborne[i],A*.6);
        }
    }
    // Where the ground goes up and down between its paws.
    if(locked && !first) {
        const double front=.5*(floor(at.x+.17*c,at.y+.17*s0,at.z+.35)),aft=.5*floor(at.x-.21*c,at.y-.21*s0,at.z+.35);
        const double sp=std::clamp(std::atan2(2.*(front-aft),.38),-.60,.60);
        const double l=floor(at.x+.10*s0,at.y-.10*c,at.z+.35),r=floor(at.x-.10*s0,at.y+.10*c,at.z+.35);
        slopeP=Go(slopeP,sp,8.,dt); slopeB=Go(slopeB,std::clamp(std::atan2(l-r,.20),-.3,.3),7.,dt);
    } else { slopeP=Go(slopeP,0.,8.,dt); slopeB=Go(slopeB,0.,8.,dt); }

    // ---- The legs: from the shoulder or the hip to the paw.
    for(int i=0;i<4;i++) {
        const bool fore=IsFore(i);
        const double q=Sided[i];
        const Bone up=Upper[i],low=Lower[i],end=Ankle[i];
        const double fold=airborne[i]*(fore?1.10:.55)*std::clamp(.35+v*.16,0.,1.);
        const double along=sole[i].y-Sole(i).y;
        // The shoulder blade goes along with the leg, the thigh hangs on the hip.
        if(fore) {
            const double blade=std::clamp(-along*1.15,-.42,.42)-.30*L+.10*S;
            child(q>0.?Bone::BladeL:Bone::BladeR,Nod(-blade)*Roll(q*-.05*L));
        }
        child(up,M3{});                                           // gives the joint; its turn comes below
        const V3 A0=T[size_t(N(up))];
        // The last part: the hand, or the long foot of the hind leg. It tips with the stride and lies flat when it sits.
        double tip=heel[i]+fold;
        if(fore) tip+=std::clamp(along*1.1,-.35,.55)*(1.-airborne[i])-L*.42;
        else tip=tip*.8+std::clamp(along*1.5,-.45,.55)*(1.-.6*airborne[i])-Soft(std::max(S,L))*1.22;
        const V3 lay=Sole(i);
        const M3 foot1=Yaw(0.)*Nod(tip);
        const V3 rel=Rest(end)-lay;                               // from the sole to the joint above it
        // It tips over its toes, so the sole does not go into the ground.
        const V3 toe{0.,fore?-.030:-.026,0.};
        V3 ankle=sole[i]+toe+foot1*(rel-toe);
        if(!fore) ankle.z=std::max(ankle.z,sole[i].z+.018);
        // Two bones and a joint between them that bends one way only: the elbow back, the knee forwards.
        const V3 a0=Rest(up),k0=Rest(low),e0=Rest(end);
        const double la=Long(k0-a0),lb=Long(e0-k0);
        V3 d=ankle-A0; double len=Long(d);
        const double most=(la+lb)*.992,least=std::abs(la-lb)*1.02+.02;
        if(len>most) { ankle=A0+d*(most/len); d=ankle-A0; len=most; }
        if(len<least) { ankle=A0+Norm(d)*least; d=ankle-A0; len=least; }
        const V3 dir=d*(1./len);
        const double x=(la*la-lb*lb+len*len)/(2.*len),h=std::sqrt(std::max(1.e-6,la*la-x*x));
        const M3 rump=fore?chest:R[size_t(N(Bone::Hips))];
        V3 pole=fore?rump*V3{q*(.10+.30*L),1.,-.25}:rump*V3{q*(.16+.42*S+.55*L),-1.,.30*(S+L)};
        pole=Norm(pole-dir*Dot3(pole,dir));
        const V3 knee=A0+dir*x+pole*h;
        const V3 side0=Norm(Cross3(k0-a0,e0-a0)),side1=Norm(Cross3(knee-A0,ankle-A0));
        const M3 upTurn=Axes(knee-A0,side1)*Flip(Axes(k0-a0,side0)), lowTurn=Axes(ankle-knee,side1)*Flip(Axes(e0-k0,side0));
        set(up,upTurn,A0); set(low,lowTurn,knee);
        if(fore) set(end,foot1,ankle);
        else {
            set(end,foot1,ankle);
            const Bone t=q>0.?Bone::ToesL:Bone::ToesR;
            // The toes stay flat as long as the paw is down.
            const M3 toes1=Nod(tip*(airborne[i]>.05 || A>.3 || W>.3?.8:.35*(1.-Soft(std::max(S,L)))));
            set(t,toes1,ankle+foot1*(Rest(t)-Rest(end)));
        }
        paw[i]=Out(sole[i]); planted[i]=foot[i].down;
    }

    // ---- From turns and joints to what the skin needs.
    for(int i=0;i<BoneCount;i++) {
        const Bone b=Bone(i);
        M3 r=R[size_t(i)];
        const bool big=b==Bone::Head || b==Bone::Jaw || b==Bone::Tongue || b==Bone::EarL || b==Bone::EarR || b==Bone::TipL || b==Bone::TipR || b==Bone::LidL || b==Bone::LidR;
        double k=big?at.large:1.;
        if(b==Bone::Tongue) k*=.75+.5*tongue;
        for(auto& row:r.m) for(double& e:row) e*=k;
        bones[size_t(i)]={r,T[size_t(i)]-r*Rest(b)};
    }
    (void)skull;
}
}
}
