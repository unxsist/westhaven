// How the dinosaurs move: see IslandDinoBody.h. No engine types.
#include "IslandDinoBody.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace island
{
namespace dino
{
#include "IslandDinoRig.inl"
#include "IslandDierenRig.inl"
const Rig& Skeleton(Breed b) { return b>Breed::Count?BeestRigs[size_t(b)-size_t(Breed::Count)-1]:Rigs[size_t(b)]; }
namespace bodily
{
constexpr double Round=6.28318530718, Pi=3.14159265359;
V3 operator+(V3 a,V3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
V3 operator-(V3 a,V3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
V3 operator*(V3 a,double s) { return {a.x*s,a.y*s,a.z*s}; }
double Dot(V3 a,V3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V3 Cross(V3 a,V3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double Long(V3 a) { return std::sqrt(Dot(a,a)); }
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
// About x: plus is nose down, tail up. About y: plus leans towards +x. About z: plus turns the nose to its left.
M3 Nod(double a) { const double c=std::cos(a),s=std::sin(a); return {{{1,0,0},{0,c,-s},{0,s,c}}}; }
M3 Roll(double a) { const double c=std::cos(a),s=std::sin(a); return {{{c,0,s},{0,1,0},{-s,0,c}}}; }
M3 Yaw(double a) { const double c=std::cos(a),s=std::sin(a); return {{{c,-s,0},{s,c,0},{0,0,1}}}; }
M3 Spin(const double (&k)[3],double a)
{
    const double c=std::cos(a),s=std::sin(a),t=1.-c,x=k[0],y=k[1],z=k[2];
    return {{{t*x*x+c,t*x*y-s*z,t*x*z+s*y},{t*x*y+s*z,t*y*y+c,t*y*z-s*x},{t*x*z-s*y,t*y*z+s*x,t*z*z+c}}};
}
M3 Axes(V3 along,V3 side)
{
    const V3 z=Norm(along); V3 x=Norm(side-z*Dot(side,z)); const V3 y=Cross(z,x);
    return {{{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}}};
}
double Wrapped(double a) { while(a>Pi) a-=Round; while(a<-Pi) a+=Round; return a; }
double Soft(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }
double Part(double x) { return x-std::floor(x); }
double Go(double a,double b,double rate,double dt) { return a+(b-a)*(1.-std::exp(-rate*dt)); }

// What is different between them, in parts of the height of the hips.
struct Build {
    double lie,sit,sitNose;       // how far the hips sink, and how far it leans back when it sits
    double keep;                  // how much of a slope the trunk follows
    double waggle;                // of the tail when it walks
    double tailThick;             // radius at the root
    double lookNeck;              // how much of a look the neck does; the head does the rest
    double stoop,kneel;           // to reach the ground: how far the trunk tips over, and how far it goes through its forelegs
    double rise;                  // how steep it stands on its hind legs, radians
};
constexpr Build Builds[]={
    {.56,.50,.56,.30,.10,.15,.45,.16,.02,.0},      // rex
    {.36,.30,.20,.95,.07,.16,.35,.15,.05,.30},      // triceratops
    {.38,.30,.20,.95,.10,.13,.45,.12,.03,.30},      // stegosaurus
    {.44,.30,.20,.95,.06,.14,.55,.03,.0,.20},      // long-neck
    {.55,.46,.50,.30,.12,.09,.50,.66,.05,.0},      // the small ones
    {.0,.0,.0,.0,.0,.03,.40,.0,.0,.0},           // pterosaur
    {.40,.34,.45,.90,.12,.17,.35,.20,.08,.55},      // baby
    {},                                           // nobody
    {.63,.40,.35,.90,.05,.05,.62,.10,.03,.80},      // horse
    {.50,.34,.25,.95,.04,.03,.40,.05,.02,.38},      // elephant
    {.62,.52,.75,.90,.09,.05,.50,.22,.06,1.05},      // snow bear
    {.60,.44,.35,.90,.05,.06,.66,.08,.02,.62},      // llama
    {.58,.46,.55,.90,.09,.12,.60,.16,.04,.72},      // dragon
    {.66,.62,.80,.85,.12,.13,.50,.30,.06,.95},      // fox
    {.66,.44,.35,.90,.05,.05,.66,.10,.03,.55},      // deer
    {.52,.55,.75,.85,.16,.16,.50,.30,.06,1.10},      // otter
    {.60,.56,.80,.85,.16,.15,.45,.26,.06,.90},      // fox cub
    {.70,.44,.35,.90,.07,.05,.60,.10,.03,.55},      // fawn
    {.30,.20,.10,.60,.20,.10,.45,.10,.0,.0},      // penguin
    {.20,.0,.0,.40,.0,.05,.20,.20,.0,.0},      // owl
    {.70,.0,.0,.40,.04,.05,.60,.80,.0,.0},      // stork
    {.63,.40,.35,.90,.05,.05,.62,.10,.03,.80},      // zebra
    {.66,.40,.30,.90,.04,.04,.72,.12,.05,.30},      // giraffe
    {.62,.54,.70,.88,.10,.05,.50,.22,.05,.90},      // lion
    {.62,.54,.70,.88,.10,.05,.50,.22,.05,.90},      // lioness
    {.58,.54,.75,.85,.14,.08,.45,.26,.06,.95},      // lion cub
    {.60,.60,.90,.85,.10,.10,.50,.30,.06,1.22},      // meerkat
    {.55,.50,.80,.85,.03,.10,.45,.34,.05,1.05},      // rabbit
    {.45,.10,.10,.95,.16,.16,.30,.04,.02,.0},      // crocodile
    {.55,.56,.75,.85,.10,.05,.45,.30,.08,1.15},      // monkey
    {.55,.30,.10,.50,.14,.10,.45,.30,.0,.0},      // duck
    {.55,.30,.10,.50,.16,.10,.45,.30,.0,.0},      // duckling
    {.72,.0,.0,.40,.04,.05,.72,.90,.0,.0},      // flamingo
    {},{},                                        // the seal and her pup: Rob
    {.24,.0,.0,.40,.0,.05,.25,.20,.0,.0},      // toucan
};
static_assert(sizeof(Builds)/sizeof(Builds[0])==size_t(Breed::Alle),"a row for every breed");
}
using namespace bodily;

int Body::Find(const char* name) const { for(int i=0;i<rig->count;i++) if(!std::strcmp(rig->joint[i].name,name)) return i; return -1; }

static bool Bird(Breed b) { return b==Breed::Uil || b==Breed::Ooievaar || b==Breed::Flamingo || b==Breed::Eend || b==Breed::Eendje || b==Breed::Toekan; }

void Body::Make(Breed b)
{
    breed=b; rig=&Skeleton(b); fresh=true; legs.clear(); neck.clear(); tail.clear();
    hips=std::max(0,Find("hips")); back=Find("back"); chest=std::max(0,Find("chest")); head=Find("head"); jaw=Find("jaw");
    char n[16];
    for(int i=1;i<9;i++) { std::snprintf(n,sizeof(n),"neck%d",i); if(const int k=Find(n);k>=0) neck.push_back(k); std::snprintf(n,sizeof(n),"tail%d",i); if(const int k=Find(n);k>=0) tail.push_back(k); }
    eye[0]=Find("eye_l"); eye[1]=Find("eye_r"); lids[0]=Find("lid_l"); lids[1]=Find("lid_r"); arm[0]=Find("arm_l"); arm[1]=Find("arm_r");
    ear[0]=Find("ear_l"); ear[1]=Find("ear_r"); wingAt[0]=Find("wing1_l"); wingAt[1]=Find("wing1_r"); wingLong=Find("wing4_l")>=0?4:Find("wing3_l")>=0?3:0; trunk.clear();
    for(int i=1;i<8;i++) { std::snprintf(n,sizeof(n),"trunk%d",i); if(const int k=Find(n);k>=0) trunk.push_back(k); }
    trunkNod.fill(0.); trunkYaw.fill(0.);
    mouthAt={rig->mouth[0],rig->mouth[1],rig->mouth[2]};
    seed=77u+31u*unsigned(b);
    high=Rest(0).z; feet=0;
    if(b==Breed::Zeehond || b==Breed::Zeehondje) { high*=2.6; return; }
    if(b==Breed::Ptero) return;
    const bool two=Find("shank_l")>=0;
    for(int s=0;s<2;s++) for(int f=0;f<(two?1:2);f++) {
        const char* side=s?"r":"l"; Leg l; l.fore=f==1; l.q=s?-1.:1.;
        const auto at=[&](const char* k) { std::snprintf(n,sizeof(n),"%s_%s",k,side); return Find(n); };
        l.up=at(f?"arm":"thigh"); l.low=at(f?"fore":"shin"); l.end=at(f?"hand":two?"shank":"foot"); l.toes=two?at("toes"):at(f?"nail":"hoof"); l.hoof=!two && l.toes>=0;
        const double* z=f?rig->fore:rig->hind; l.sole={l.q*z[0],z[1],z[2]};
        const V3 a=Rest(l.up),k=Rest(l.low),e=Rest(l.end); l.la=Long(k-a); l.lb=Long(e-k);
        const V3 dir=Norm(e-a); l.pole=Norm((k-a)-dir*Dot(k-a,dir));
        legs.push_back(l);
    }
    if(!two) arm[0]=arm[1]=-1;
    feet=int(legs.size()); high=Rest(legs[0].up).z;
}

V3 Body::Out(V3 p) const { const double c=std::cos(on.yaw),s=std::sin(on.yaw); p=p*on.scale; return {on.x-p.y*c+p.x*s,on.y-p.y*s-p.x*c,on.z+p.z}; }
V3 Body::In(V3 w) const { const double c=std::cos(on.yaw),s=std::sin(on.yaw),dx=w.x-on.x,dy=w.y-on.y,k=1./on.scale; return {(dx*s-dy*c)*k,-(dx*c+dy*s)*k,(w.z-on.z)*k}; }
V3 Body::World(int bone,V3 rest) const { const Bend& B=bones[size_t(bone)]; return Out(B.r*rest+B.t); }

double Body::SlideLong() const
{
    double l=0.;
    for(int i=1;i<rig->slides;i++) l+=std::hypot(rig->slide[i].y-rig->slide[i-1].y,rig->slide[i].z-rig->slide[i-1].z);
    return l*on.scale;
}
V3 Body::Slide(double s) const
{
    if(!rig->slides) return Mouth();
    double all=0., want; const Ridge* r=rig->slide; const int n=rig->slides;
    for(int i=1;i<n;i++) all+=std::hypot(r[i].y-r[i-1].y,r[i].z-r[i-1].z);
    want=std::clamp(s,0.,1.)*all;
    const auto at=[&](int i) { const V3 p{0.,r[i].y,r[i].z}; return Mix(World(r[i].b,p),World(r[i].a,p),r[i].w); };
    for(int i=1;i<n;i++) { const double d=std::hypot(r[i].y-r[i-1].y,r[i].z-r[i-1].z); if(want<=d || i==n-1) return Mix(at(i-1),at(i),std::clamp(want/std::max(1.e-6,d),0.,1.)); want-=d; }
    return at(n-1);
}

void Body::Export(float* out) const
{
    for(int k=0;k<MostBones;k++) {
        const Bend& b=bones[size_t(k)];
        static constexpr double F[3]={1.,-1.,1.};
        for(int i=0;i<3;i++) {
            for(int j=0;j<3;j++) *out++=float(F[i]*b.r.m[i][j]*F[j]);
            *out++=float(F[i]*(i==0?b.t.x:i==1?b.t.y:b.t.z)*100.);
        }
    }
}

void Body::Child(int b,const M3& local)
{
    const int p=rig->joint[b].parent;
    R[size_t(b)]=R[size_t(p)]*local; T[size_t(b)]=T[size_t(p)]+R[size_t(p)]*(Rest(b)-Rest(p));
}

void Body::Step(const Place& at,const Feel& wish,double dt,const Ground& floor)
{
    const bool first=fresh; on=at;
    dt=std::clamp(dt,0.,.1); clock+=dt;
    const Build& B=Builds[size_t(breed)];
    const double L=high, w=std::sqrt(9.81/(L*at.scale));          // the bigger, the slower
    const auto ease=[&](double& a,double b,double rate) { a=first?b:Go(a,b,rate,dt); };
    ease(now.lie,wish.lie,.85*w); ease(now.sleep,wish.sleep,.5*w); ease(now.sit,wish.sit,1.5*w); ease(now.happy,wish.happy,1.6*w); ease(now.dance,wish.dance,1.6*w); ease(now.alert,wish.alert,2.*w); ease(now.stroke,wish.stroke,2.*w);
    ease(now.open,wish.open,3.+2.4*w); ease(now.chew,wish.chew,4.); ease(now.roar,wish.roar,2.6*w); ease(now.flap,wish.flap,2.2); ease(now.fold,wish.fold,2.);
    ease(now.hoist,wish.hoist,2.*w); ease(now.ears,wish.ears,6.); ease(now.curl,wish.curl,1.2*w); ease(now.rise,wish.rise,2.3*w); ease(now.belly,wish.belly,2.6*w);
    if(first) { pace=at.speed; lastYaw=at.yaw; lastZ=at.z; turn=lift=slope=tilt=jolt=joltV=trailY=trailYV=trailP=trailPV=0.; reached=at.reach; bendA=bendB=bendY=nod=0.; lookYaw=lookPitch=0.; phase=Rand(); breath=Rand(); wag=Rand()*6.; blink=1.+3.*Rand(); }
    else if(dt>0.) {
        turn=Go(turn,std::clamp(Wrapped(at.yaw-lastYaw)/dt,-6.,6.),3.*w,dt);
        if(std::abs(at.z-lastZ)<.8*at.scale*L) lift+=(at.z-lastZ)/at.scale; else lift=0.;
        lift=Go(std::clamp(lift,-.25*L,.25*L),0.,2.6*w,dt);
    }
    lastYaw=at.yaw; lastZ=at.z;
    ease(pace,at.speed,4.*w);
    if(breed==Breed::Ptero) { fresh=false; Wings(at,dt); return; }
    if(breed==Breed::Zeehond || breed==Breed::Zeehondje) { fresh=false; Rob(at,dt,floor); return; }

    // ---- The gait. Long legs take long slow strides (Alexander: stride = 2.3 hips (v/sqrt(g hips))^0.6).
    const bool wings=wingAt[0]>=0 && at.flying; const double go=wings?0.:std::abs(pace),v=go/at.scale, u=go/std::sqrt(9.81*L*at.scale);
    const double dancing=Soft(now.dance), low=std::max({Soft(now.lie),Soft(now.sit),Soft(now.belly)});
    const bool two=feet==2,bird=two && (breed==Breed::Pinguin || breed==Breed::Uil || breed==Breed::Ooievaar || breed==Breed::Eend || breed==Breed::Eendje || breed==Breed::Flamingo || breed==Breed::Toekan);
    const double stride=std::max(.62*L,(bird?(breed==Breed::Ooievaar || breed==Breed::Flamingo?1.25:1.75):two?2.2:1.95)*L*std::pow(std::max(u,1.e-4),.6));      // legs like columns reach less far, and the straight thin legs of a bird least of all
    beat=v/stride+(dancing>.02 && v<.1*L?dancing*.42*w:0.);
    const double duty=std::clamp(.70-.19*u,.34,.68)*(1.-dancing)+.56*dancing;
    ease(trot,Soft((u-.62)/.35),3.*w); ease(run,two?0.:Soft((u-1.45)/.5),3.*w);
    const double before=phase;
    phase=Part(phase+beat*dt*(pace<0.?-1.:1.));
    (void)before;
    const double P=phase*Round, Mid=Pi*duty;                      // Mid: the first foot is under the hip
    const double moving=std::max(Soft(u/.10)*(1.-low),dancing);
    const double aerial=std::clamp((.5-duty)/.14,0.,1.);
    breath+=dt*(.10+.05*now.happy+.10*Soft(u))*w*(1.-.35*now.sleep);
    const double puff=std::sin(breath*Round);
    // ---- The trunk.
    double hipX=0.,hipY=0.,hipZ=0.,nose=0.,backNod=0.,chestNod=0.,rollB=0.,yawB=0.;
    const double legWide=std::abs(legs[0].sole.x);
    if(two) {
        // From one leg to the other: over the leg it stands on, highest there in a walk and lowest there in a run.
        hipX+=moving*legWide*(.46-.30*trot+.35*dancing)*std::cos(P-Mid);
        hipZ+=moving*L*((1.-aerial)*.016*std::cos(2.*(P-Mid))-aerial*.040*std::cos(2.*(P-Mid))-.010-.045*aerial-(bird?.035+.035*trot:0.));
        const double sway=breed==Breed::Pinguin?3.6:breed==Breed::Eend || breed==Breed::Eendje?2.6:1.;               // a penguin goes from one foot to the other with all of itself
        rollB+=moving*(.045*sway+.10*dancing)*std::cos(P-Mid);
        yawB-=moving*(.085*(sway>1.?1.8:1.)-.03*trot+.10*dancing)*std::cos(P);
        nose+=moving*(.012*std::sin(2.*P)+.05*trot);
    } else {
        hipX+=moving*(1.-trot)*legWide*.16*std::cos(P-Mid);
        hipZ+=moving*L*((1.-trot)*.009*std::cos(2.*(P-Mid))-trot*(1.-run)*.026*std::cos(2.*(P-Mid))+run*(.045*std::cos(P-2.2)-.03)-.022-.02*trot);
        rollB+=moving*(1.-run)*(.030-.012*trot)*std::cos(P-Mid);
        yawB-=moving*(1.-run)*.050*std::cos(P);
        nose+=moving*(run*-.075*std::cos(P-.35)+(1.-run)*.010*std::cos(2.*P+.6)); backNod+=moving*run*.07*std::cos(P+2.7); chestNod+=moving*run*.06*std::cos(P+2.6);
    }
    rollB-=std::clamp(turn*pace*.018,-.12,.12);
    const double pull=std::clamp((at.speed-pace)/at.scale*.10/std::max(.4,L*.5),-.10,.10); nose+=pull;
    hipZ+=.0035*L*puff*(1.-moving)*(1.+.8*now.sleep);
    const double Li=Soft(now.lie),Si=Soft(now.sit)*(1.-Li),Ro=Soft(now.roar)*(1.-Li);
    hipZ-=L*(B.lie*Li+B.sit*Si); nose-=B.sitNose*Si; backNod+=B.sitNose*.12*Si;
    if(two) { nose+=Ro*.06; hipZ-=Ro*.05*L; hipY-=Ro*.05*L; }
    // Up on its hind legs, over its own feet; and flat on its belly, a little hollow, its head up.
    const double Up=two?0.:Soft(now.rise)*(1.-Li),Be=two && breed!=Breed::Pinguin?0.:Soft(now.belly)*(1.-Up);
    if(two && Be>0.) { nose+=1.38*Be; hipZ+=(.62*L-L)*Be; }                       // a penguin tips over forwards onto its white front
    else { nose-=B.rise*Up; hipZ-=.13*L*Up; hipY-=.10*L*Up; backNod-=.12*Up; hipZ-=std::min(.72,B.lie+.05)*L*Be; backNod-=.05*Be; chestNod-=.08*Be; }
    // Glad: it bounces on its legs. A hiccup throws all of it up.
    const double joy=now.happy*(1.-Li)*(1.-moving);
    hipZ+=joy*L*.022*(std::cos(clock*w*4.2)-1.); rollB+=joy*.03*std::sin(clock*w*2.1);
    joltV+=(now.hiccup<wish.hiccup?wish.hiccup-now.hiccup:0.)*L*.9*w; now.hiccup=wish.hiccup;
    joltV+=(-jolt*w*w*16.-joltV*w*3.6)*dt; jolt=std::clamp(jolt+joltV*dt,-.10*L,.14*L);
    hipZ+=jolt; nose-=jolt/L*.6;
    // Down to the ground with its mouth: the trunk helps.
    if(reached>.002 || at.reach>.001) { const double down=Soft(reached)*std::clamp(1.4-In(at.to).z/(.45*L),0.,1.); nose+=B.stoop*down; hipZ-=B.kneel*L*down; chestNod+=B.stoop*(two?0.:.55)*down; }
    nose-=slope*B.keep*(1.-.4*Li); rollB-=tilt*B.keep;

    double bankB=0.;
    if(wingAt[0]>=0) {
        // On its wings: it hangs in the air, and every beat lifts it a little.
        const double was=wing; wing=Part(wing+dt*(.42+.62*now.flap)*std::sqrt(w/2.6)); if(wing<was) ++beats;
        if(wings) { hipZ+=.09*L*now.flap*std::cos(wing*Round); nose=-at.pitch+.05*now.flap*std::sin(wing*Round)+(breed==Breed::Uil || breed==Breed::Toekan?.85:breed==Breed::Ooievaar || breed==Breed::Flamingo?.30:0.); bankB=-at.bank; backNod*=.3; chestNod=.04*now.flap*std::sin(wing*Round+.5); slope=tilt=0.; }
    }
    const V3 h0=Rest(hips); const double about=two?h0.y:.5*(legs[0].sole.y+legs[1].sole.y);
    const V3 lever=Mix(V3{0.,about-h0.y,0.},V3{0.,0.,0.},std::max(Si,Up));
    const M3 torso=Yaw(yawB)*Nod(nose)*Roll(rollB+bankB);
    R[size_t(hips)]=torso; T[size_t(hips)]=V3{h0.x+hipX,h0.y+hipY,h0.z+hipZ-lift*.8}+lever-torso*lever;
    const double curls=Soft(now.curl)*Li, bend=std::clamp(turn*.10/w,-.22,.22)*(1.-low)+curls*.62;
    if(back>=0) Child(back,Nod(backNod)*Yaw(-yawB*.55+bend*.5));
    Child(chest,Nod(chestNod)*Yaw(-yawB*.75+bend*.5)*Roll(-rollB*.35));

    // ---- The neck: it looks, it walks, it reaches.
    const double bodyNose=nose+backNod+chestNod, cy=std::cos(at.yaw), sy=std::sin(at.yaw);
    const int joints=int(neck.size())+1;
    double wantYaw=std::clamp(turn*.22/w,-.6,.6), wantPitch=0.;
    if(at.watching) {
        const V3 to=In(at.look), d=to-T[size_t(head)];
        const double wide=std::hypot(d.x,d.y);
        wantYaw=std::atan2(d.x,-d.y); wantPitch=-std::atan2(d.z,std::max(.3*L,wide));
        if(first) { wantPitch=0.; }
        if(std::abs(wantYaw)>2.6) wantYaw=0.;
        const double most=breed==Breed::Uil?2.5:breed==Breed::Lang || breed==Breed::Toekan?1.7:breed==Breed::Rex || breed==Breed::Klein?1.25:.95;
        wantYaw=std::clamp(wantYaw,-most,most); wantPitch=std::clamp(wantPitch,-.75,breed==Breed::Lang?1.15:.62);
    }
    const double quick=1.6*w*(1.+.8*now.alert);
    ease(lookYaw,wantYaw,quick); ease(lookPitch,wantPitch,quick);
    const double nodding=moving*(1.-run)*(two?.055:.045)*std::sin(2.*P-(two?.4:1.1))*(1.-.5*trot);
    const bool deep=trunk.empty() && (at.reach>.001 || reached>.002);
    ease(reached,at.reach,1.15*w);
    const double Re=Soft(reached);
    std::array<double,8> pitch{},yaw{};
    for(int i=0;i<joints;i++) {
        const bool last=i==joints-1; const double share=last?1.-B.lookNeck:B.lookNeck/std::max(1,joints-1), even=1./joints;
        double p=lookPitch*share*(last?1.:.75)-bodyNose*even*(wings?.45:.92)+(last?-nodding*.6:nodding/std::max(1,joints-1));
        double y=lookYaw*(breed==Breed::Uil || breed==Breed::Toekan?(last?.94:.06):last?.42:.58/std::max(1,joints-1));            // an owl turns only its head, nearly all the way round
        if(breed==Breed::Ooievaar) p-=Ro*(last?.30:1.25/std::max(1,joints-1))*std::min(1.,1.6*Ro);                 // a stork that claps with its bill throws its head back
        if(breed==Breed::Lang && !last) { p+=.018*std::sin(clock*.47*w-i*.55); y+=.026*std::sin(clock*.31*w-i*.5+1.); }       // a long neck is never quite still
        else if(!last) p+=.012*puff;
        p+=Ro*(last?-.30:.34/std::max(1,joints-1)); p-=now.alert*(last?-.10:.16/std::max(1,joints-1));
        p+=Si*(last?-.05:.12/std::max(1,joints-1)); p-=trot*moving*(two?(last?.10:-.14/std::max(1,joints-1)):0.);
        if(curls>0.) { p=p*(1.-.5*curls)+curls*(last?.10:.34/std::max(1,joints-1)); y=y*(1.-curls)+curls*(last?.35:.85/std::max(1,joints-1)); }
        if(wings) { y+=at.bank*.10; p+=(last?-.06:.10/std::max(1,joints-1)); }
        pitch[size_t(i)]=p; yaw[size_t(i)]=y;
    }
    if(deep) {
        // Two bends and a turn, so that the mouth comes where it has to be: worked out again from where they were.
        const V3 goal=In(at.to);
        const auto weights=[&](int i) { const double f=(i+.5)/joints; return std::pair<double,double>{2.*(1.-f)/joints,2.*f/joints}; };
        // To the side it turns at the root of its neck.
        const auto side=[&](int i) { return joints<4?2.*(joints-i)/double(joints*(joints+1)):i==0?.46:i==1?.32:i==2?.22:0.; };
        const auto mouthWith=[&](double a,double b,double y,double extra,double* nosed) {
            M3 r=R[size_t(chest)]; V3 t=T[size_t(chest)]; int p=chest;
            for(int i=0;i<joints;i++) { const int j=i<joints-1?neck[size_t(i)]:head; const auto ww=weights(i); t=t+r*(Rest(j)-Rest(p)); r=r*Yaw(y*side(i))*Nod(a*ww.first+b*ww.second+(i==joints-1?extra:0.)); p=j; }
            if(nosed) { const V3 f=r*V3{0.,-1.,0.}; *nosed=-std::asin(std::clamp(f.z,-1.,1.)); }
            return t+r*(mouthAt-Rest(head));
        };
        const int turns=first || (reached<.03)?24:2;
        const double most=first || reached<.03?.5:std::min(.5,2.4*w*dt+.002);
        for(int k=0;k<turns;k++) {
            double faced=0.; (void)mouthWith(bendA,bendB,bendY,nod,&faced);
            nod=std::clamp(nod+std::clamp((at.nose-faced)*.5,-most,most),-1.25,1.25);
            const V3 m=mouthWith(bendA,bendB,bendY,nod,nullptr);
            constexpr double e=1.e-3;
            const V3 ja=(mouthWith(bendA+e,bendB,bendY,nod,nullptr)-m)*(1./e),jb=(mouthWith(bendA,bendB+e,bendY,nod,nullptr)-m)*(1./e),jy=(mouthWith(bendA,bendB,bendY+e,nod,nullptr)-m)*(1./e);
            // Least squares with a brake: (JtJ + d) x = Jt miss.
            V3 miss=goal-m; if(const double far=Long(miss);far>.3*L) miss=miss*(.3*L/far);
            const double brake=.05*L*L;
            double A[3][4]={{Dot(ja,ja)+brake,Dot(ja,jb),Dot(ja,jy),Dot(ja,miss)-brake*.01*bendA},{Dot(jb,ja),Dot(jb,jb)+brake,Dot(jb,jy),Dot(jb,miss)-brake*.01*bendB},{Dot(jy,ja),Dot(jy,jb),Dot(jy,jy)+brake,Dot(jy,miss)}};
            for(int i=0;i<3;i++) for(int j=i+1;j<3;j++) { const double f=A[j][i]/A[i][i]; for(int q=i;q<4;q++) A[j][q]-=f*A[i][q]; }
            double x[3]; for(int i=2;i>=0;i--) { x[i]=A[i][3]; for(int j=i+1;j<3;j++) x[i]-=A[i][j]*x[j]; x[i]/=A[i][i]; }
            const double tame=std::min(1.,most/std::max({1.e-9,std::abs(x[0]),std::abs(x[1]),std::abs(x[2])}));
            bendA=std::clamp(bendA+x[0]*tame,-2.6,2.6); bendB=std::clamp(bendB+x[1]*tame,-2.6,2.6); bendY=std::clamp(bendY+x[2]*tame,-2.2,2.2);
        }
        for(int i=0;i<joints;i++) {
            const auto ww=weights(i);
            pitch[size_t(i)]=pitch[size_t(i)]*(1.-Re)+Re*(bendA*ww.first+bendB*ww.second+(i==joints-1?nod:0.)); yaw[size_t(i)]=yaw[size_t(i)]*(1.-Re)+Re*bendY*side(i);
        }
    }
    const double lean=now.stroke*.16*std::sin(clock*1.5)+joy*.10*std::sin(clock*w*2.1+1.)+dancing*.16*std::sin(P);
    for(int i=0;i<joints;i++) { const bool last=i==joints-1; Child(last?head:neck[size_t(i)],Yaw(yaw[size_t(i)])*Nod(pitch[size_t(i)])*Roll(last?lean+Ro*.05*std::sin(clock*19.):0.)); }

    // ---- The mouth: in the model it stands open.
    chewing+=dt*(1.1+.30*w);
    const double open=std::max({now.open,now.chew*(.20+.22*std::sin(chewing*Round)),.16*now.happy*(1.-now.sleep)*(1.-now.chew)});
    if(breed==Breed::Ooievaar && Ro>.2) mouth=.55+.55*std::sin(clock*62.); else if(breed==Breed::Toekan && Ro>.2) mouth=.42+.42*std::sin(clock*47.); else ease(mouth,open,26.);
    Child(jaw,Nod(rig->gape*(Pi/180.)*(mouth*1.32-1.)));
    // ---- The eyes: they wander, they blink, asleep they close.
    nextGlance-=dt; if(nextGlance<0.) { nextGlance=.7+2.6*Rand(); glance=(Rand()-.5)*.34; glanceUp=(Rand()-.5)*.20; }
    blink-=dt; if(blink<0.) blink=2.4+4.2*Rand();
    const double wink=std::clamp(.16+.05/w,.16,.24), shut=std::max({blink<wink?std::sin(blink/wink*Pi):0.,Soft(now.sleep*1.3-.2),.55*now.stroke,.30*now.happy*(1.-now.sleep)*(1.-Ro)});
    ease(lid,shut,26.);
    for(int s=0;s<2;s++) {
        if(eye[s]>=0) Child(eye[s],Yaw(glance)*Nod(-glanceUp));
        if(lids[s]>=0) Child(lids[s],Spin(s?rig->lidR:rig->lidL,-rig->lidturn*(Pi/180.)*lid));
    }
    // ---- The ears listen, each on its own; those of an elephant are fans.
    if(ear[0]>=0) {
        flickNext-=dt; if(flickNext<0.) { flickNext=.8+3.2*Rand(); flick[Rand()<.5?0:1]=1.; }
        for(int s=0;s<2;s++) {
            const double q=s?-1.:1.; flick[s]=Go(flick[s],0.,7.,dt);
            if(breed==Breed::Olifant) { const double fan=.16+.14*std::sin(clock*1.15+s*.25)+.45*Ro+.25*now.happy*std::sin(clock*4.6)+.10*moving*std::sin(P); Child(ear[s],Yaw(q*fan)*Roll(-q*.10*std::sin(clock*1.15-.7))); }
            else Child(ear[s],Yaw(q*(.55*flick[s]*std::sin(flick[s]*9.)-.35*std::max(0.,now.ears)+.20*std::max(0.,-now.ears)))*Nod(.75*std::max(0.,now.ears)-.18*std::max(0.,-now.ears)+.10*trot*moving*std::sin(2.*P)));
        }
    }
    Trunk(at,dt,moving);
    // ---- The little arms of the ones that stand on two legs.
    for(int s=0;s<2;s++) if(arm[s]>=0) {
        const double q=s?-1.:1., swing=moving*.16*std::cos(P+(s?0.:Pi)), up=std::max(Ro,.8*joy), beatA=dancing*.5*std::sin(2.*P+(s?0.:Pi));
        if(breed==Breed::Pinguin) {                                   // flippers: a little away from it, up when it is glad, back when it slides
            const double flapA=(now.happy*.35+Ro*.6)*std::sin(clock*w*5.2), away=.22+.16*moving+.55*std::max(Ro,.7*joy)+.18*Soft(now.belly);
            Child(arm[s],Roll(-q*(away+flapA))*Nod(.10+.5*Soft(now.belly)+.10*moving*std::cos(P+(s?0.:Pi)))); if(rig->joint[arm[s]+1].parent==arm[s]) Child(arm[s]+1,Roll(-q*.35*flapA)); if(arm[s]+2<rig->count && rig->joint[arm[s]+2].parent==arm[s]+1) Child(arm[s]+2,Roll(-q*.25*flapA)); continue;
        }
        if(Bird(breed)) {                                              // its folded wing: shrugged now and then, a little open when it is glad, gone when it flies
            const double closed=std::clamp((Soft(now.fold)-.45)*2.4,.001,1.),shrug=.10*std::max(0.,std::sin(clock*.9+1.3*s))*std::max(0.,std::sin(clock*7.)*.5+.5)*(1.-now.sleep);
            Child(arm[s],Roll(-q*(.30*std::max(Ro,joy)+.4*shrug))*Nod(-.10*moving*std::cos(2.*P))); for(auto& row:R[size_t(arm[s])].m) for(double& e:row) e*=closed; continue;
        }
        Child(arm[s],Nod(-.10+swing-.75*up-beatA-.30*std::max(0.,trot))*Roll(q*(.10+.35*up+.25*dancing)));
        Child(arm[s]+1,Nod(-.12+.35*up*std::sin(clock*w*7.)*now.happy-.25*up+.4*beatA)); Child(arm[s]+2,Nod(.15+.3*up));
    }
    // ---- The tail: a rudder and a balance. It hangs on springs and it does not go into the ground.
    wag+=dt*w*(1.5+3.4*now.happy);
    {
        const double wantY=std::clamp(-turn*.20/w,-.55,.55), wantP=two?.02-.10*Ro+.05*trot:(breed==Breed::Lang?.05+.10*trot:.10*trot);
        trailYV+=((wantY-trailY)*w*w*5.-trailYV*w*2.4)*dt; trailY+=trailYV*dt;
        trailPV+=((wantP-trailP)*w*w*5.-trailPV*w*2.4)*dt; trailP+=trailPV*dt;
        const int n=int(tail.size()); const double idle=(1.-moving)*(1.-.85*now.sleep)*.055, wide=(moving*B.waggle*(1.+dancing)+idle+.17*now.happy*(1.-.6*moving));
        for(int i=0;i<n;i++) {
            const double k=double(i)/n, root=i==0?1.:0.;
            const double wave=moving>.4?std::cos(P-.75*i+.4)*moving+(1.-moving)*std::sin(wag-.8*i):std::sin(wag-.8*i);
            double y=wave*wide*(.7+.9*k)+trailY*(.30+.25*k)-yawB*root*1.2, p=trailP*(root*.7+.15)-(i==0?nose*(two?.75:.55)*(1.-.6*Si):0.)+moving*.018*std::sin(2.*P-1.-.7*i);
            // Down to rest when it lies: each part comes no lower than its own thickness.
            p-=low*(two?.10:.08);
            if(curls>0.) y=y*(1.-curls)-curls*.62;
            if(breed==Breed::Paard) p+=(i==0?.55:-.10)*(.35*trot+.65*run)*moving;
            if(wings) p+=(i==0?.10:.02)-.05*now.flap*std::cos(wing*Round-1.1-.5*i);
            Child(tail[size_t(i)],Yaw(y)*Nod(p));
            const V3 next=i+1<n?Rest(tail[size_t(i)+1]):i>0?Rest(tail[size_t(i)])*2.-Rest(tail[size_t(i)-1]):Rest(tail[size_t(i)])+V3{0.,.22*L,0.};       // a tail of one joint: a little way on, backwards
            const V3 arm0=R[size_t(tail[size_t(i)])]*(next-Rest(tail[size_t(i)]));
            const double thick=B.tailThick*L*(1.-.85*(i+1.)/n)+.012*L, far=std::max(.05,Long(arm0)), miss=thick+slope*-(T[size_t(tail[size_t(i)])].y+arm0.y)-(T[size_t(tail[size_t(i)])].z+arm0.z);
            if(miss>0.) Child(tail[size_t(i)],Yaw(y)*Nod(p+std::asin(std::clamp((arm0.z+miss)/far,-1.,1.))-std::asin(std::clamp(arm0.z/far,-1.,1.))));
        }
    }
    if(wingLong) Feathers(now.flap*(1.-Soft(now.fold)),Soft(now.fold),at.bank);
    Legs(at,dt,floor,duty,moving,u);
    for(int i=0;i<rig->count;i++) bones[size_t(i)]={R[size_t(i)],T[size_t(i)]-R[size_t(i)]*Rest(i)};
    for(int i=rig->count;i<MostBones;i++) bones[size_t(i)]={};
    // Where the ground goes up and down under it.
    if(!first) {
        const double c=cy,s=sy,k=at.scale, f=(two?.35*L:std::abs(legs[1].sole.y)),r=(two?.35*L:std::abs(legs[0].sole.y)),q=legWide+.1*L;
        const double sp=std::atan2(floor(at.x+f*c*k,at.y+f*s*k)-floor(at.x-r*c*k,at.y-r*s*k),(f+r)*k), sb=std::atan2(floor(at.x-q*s*k,at.y+q*c*k)-floor(at.x+q*s*k,at.y-q*c*k),2.*q*k);
        slope=Go(slope,std::clamp(sp,-.45,.45),2.4*w,dt); tilt=Go(tilt,std::clamp(-sb,-.2,.2),2.4*w,dt);
    }
}

void Body::Legs(const Place& at,double dt,const Ground& floor,double duty,double moving,double u)
{
    const bool first=fresh || Long(In(step[0].at)-legs[0].sole)>3.5*high; fresh=false;
    const double L=high, k=at.scale, w=std::sqrt(9.81/(L*k));
    const double Li=Soft(now.lie), Si=Soft(now.sit)*(1.-Li), Up=feet==4?Soft(now.rise)*(1.-Li):0., Be=feet==4 || breed==Breed::Pinguin?Soft(now.belly)*(1.-Up):0., low=std::max(Li,Si), v=std::abs(pace);
    static constexpr double WalkAt[4]={0.,.25,.5,.75}, TrotAt[4]={0.,.5,.5,1.}, RunAt[4]={0.,.52,.14,.66};
    const bool paced=(u>.045 && low<.5) || now.dance>.35;
    const double swingShare=1.-duty, rate=std::max(.25*w/Round,beat);
    slid=0.; sunk=0.;
    int lifted=0; for(int i=0;i<feet;i++) lifted+=!step[i].down;
    V3 sole[4]; double airborne[4]={};
    for(int i=0;i<feet;i++) {
        const Leg& l=legs[size_t(i)]; Foot& f=step[i];
        const double off=feet==2?(i?.5:0.):(WalkAt[i]*(1.-trot)+TrotAt[i]*trot)*(1.-run)+RunAt[i]*run;
        V3 home=l.sole;
        home.x*=(feet==2?1.-.42*moving*(1.-now.dance):1.-.16*moving)+(feet==2?.35*Si+.30*Li:.22*low);
        if(feet==2) home.y-=L*(.16*Li+.20*Si); else home.y+=l.fore?-L*(.17*Li-.04*Si):-L*(.12*Li+.24*Si);
        if(at.flying && wingAt[0]>=0) {                          // on its wings: tucked up under it, the hind ones stretched back
            const V3 h0=Rest(hips),d=V3{home.x*.8,home.y+(l.fore?.10:.42)*L,home.z+(l.fore?.42:.30)*L+.03*L*std::sin(clock*1.7+i)}-h0; const V3 q=T[size_t(hips)]+R[size_t(hips)]*d;
            f.at=Out(q); f.down=true; f.t=0.; f.took=0.; sole[i]=q; airborne[i]=.8; foot[i]=f.at; planted[i]=false; f.quick=true; jumped=true; continue;
        }
        if(at.flying) {                                          // it jumps: the legs come along, a little drawn up
            home.z=.16*L; home.y+=(l.fore?-.10:.12)*L; f.at=Out(home); f.down=true; f.t=0.; f.took=0.; sole[i]=home; airborne[i]=.45; foot[i]=f.at; planted[i]=false; f.quick=true; jumped=true; continue;
        }
        const V3 spot=Out(home);
        if(jumped) { f.at=spot; f.at.z=floor(spot.x,spot.y); f.down=true; if(i==feet-1) jumped=false; }
        if(first) { f.at=spot; f.at.z=floor(spot.x,spot.y); f.down=true; f.took=.2; }
        const double wide=std::hypot(f.at.x-spot.x,f.at.y-spot.y)/k, p=Part(phase-off), travel=v/k*duty/std::max(.05,rate);
        if(f.down) {
            const bool lead=paced && ((p>=duty && p<duty+.5*swingShare) || wide>travel*.95+.20*L);
            const bool mend=!paced && wide>.10*L && lifted<(low>.3?2:1);
            if(lead || mend) { f.down=false; f.from=f.at; f.t=0.; f.quick=!paced || p<duty || p>duty+.5*swingShare; f.took=f.quick?.62/w:0.; if(f.quick && paced) f.took=.34/w; ++lifted; }
        }
        if(!f.down) {
            double s=0.,left=0.;
            if(f.quick) { f.t+=dt; s=f.t/f.took; left=std::max(0.,f.took-f.t); }
            else {
                s=p>=duty?(p-duty)/swingShare:1.; left=(1.-s)*swingShare/std::max(.05,rate);
                if(!paced) { f.quick=true; f.took=.45/w; f.from=f.at; s=0.; f.t=0.; left=f.took; }
                else { if(s<f.t) s=1.; f.t=s; }
            }
            const double ahead=left+(paced?duty/std::max(.05,rate)*.5:0.), yawThen=at.yaw+turn*std::min(ahead,.8/w), half=at.yaw+turn*std::min(ahead,.8/w)*.5;
            const double cc=std::cos(yawThen),ss=std::sin(yawThen);
            V3 aim{at.x+k*(-home.y*cc+home.x*ss)+std::cos(half)*pace*ahead,at.y+k*(-home.y*ss-home.x*cc)+std::sin(half)*pace*ahead,0.};
            aim.z=floor(aim.x,aim.y); if(std::abs(aim.z-at.z)>.7*L*k) aim.z=at.z;
            const double g=Soft(s), lifts=k*L*(f.quick && !paced?.05:feet==2?.12+.10*std::min(u,1.2)+.10*now.dance:.085+.07*std::min(u,1.6))+std::max(0.,aim.z-f.from.z)*.6;
            V3 q=Mix(f.from,aim,g); q.z=f.from.z+(aim.z-f.from.z)*Soft(s*1.3)+lifts*std::sin(Pi*std::min(1.,s*1.02));
            airborne[i]=std::sin(Pi*std::clamp(s,0.,1.)); f.at=q;
            if(s>=1.) { f.at=aim; f.down=true; f.t=0.; --lifted; airborne[i]=0.; const int e=falls&3; fallAt[e]=aim; fallHard[e]=f.quick && !paced?.35:std::min(1.6,.65+.45*u+.5*now.dance); ++falls; }
        }
        sole[i]=In(f.at); foot[i]=f.at; planted[i]=f.down;
        // Its forelegs off the ground, pawing; on its belly all four are out, before it and behind it.
        const auto carried=[&](int bone,V3 rest) { return T[size_t(bone)]+R[size_t(bone)]*(rest-Rest(bone)); };
        if(l.fore && Up>.01) { const double paw=.10*L*std::sin(clock*w*3.1+i*2.2); sole[i]=Mix(sole[i],carried(chest,{l.sole.x*.95,l.sole.y-(.16*L+.6*paw),.40*L+paw}),Soft(Up*1.6)); airborne[i]=std::max(airborne[i],.8*Up); planted[i]=planted[i] && Up<.1; }
        if(Be>.01 && feet==2) { sole[i]=Mix(sole[i],carried(hips,{l.sole.x*.8,l.sole.y+.10*L,l.sole.z+.12*L}),Be); planted[i]=planted[i] && Be<.1; if(Be>.5) jumped=true; }
        else if(Be>.01) { const double kick=.03*L*std::sin(clock*w*5.+i*1.7); sole[i]=Mix(sole[i],l.fore?carried(chest,{l.sole.x*1.35,l.sole.y-.52*L,.52*L+kick}):carried(hips,{l.sole.x*1.25,l.sole.y+.62*L,.55*L+kick}),Be); airborne[i]=std::max(airborne[i],.85*Be); planted[i]=planted[i] && Be<.1; if(Be>.5) jumped=true; }
    }
    for(int i=0;i<feet;i++) {
        const Leg& l=legs[size_t(i)];
        const double along=(sole[i].y-l.sole.y)/L, air=airborne[i];
        Child(l.up,M3{});
        // The hip and the shoulder blade go along with the leg.
        T[size_t(l.up)].y+=(l.hoof && l.fore?std::clamp(along*.42,-.13,.14):std::clamp(along*(l.fore?.34:.22),-.085,.085))*L*(1.-low);
        const V3 A0=T[size_t(l.up)]; const M3 rump=R[size_t(rig->joint[l.up].parent)];
        double tip, bow=0.,heel=0.; V3 pivot;
        const V3 endAt=Rest(l.end);
        if(l.toes>=0) {
            pivot=Rest(l.toes);
            tip=std::clamp(along*(l.hoof && l.fore?1.05:.95),l.hoof && l.fore?-.5:-.35,.75)*(1.-low)+air*(l.hoof?(l.fore?1.15:.62)*(.6+.4*std::min(1.,u)):.55)*(1.-low)-(l.hoof && l.fore?1.42:1.02)*low;
            // On its long foot it stands: when the leg is stretched behind it, the heel comes up by itself.
        } else {
            tip=(std::clamp((along-.10)*1.5,0.,.55)+std::clamp((along+.12)*1.1,-.30,0.))*(1.-low)*(1.-air)+air*(l.fore?.85:.70)*(.55+.45*std::min(1.,u))*(1.-low)+(l.fore?Li*-.9:Si*-.7-Li*.25);
            pivot={l.sole.x,l.sole.y-(tip>0.?.085:-.07)*L,0.}; if(Li>.01 && l.fore) pivot.y=l.sole.y+.02*L;
        }
        const M3 foot1=Nod(tip);
        V3 ankle=sole[i]+(pivot-l.sole)+foot1*(endAt-pivot);
        V3 d=ankle-A0; double len=Long(d);
        const double most=(l.la+l.lb)*.9975,least=std::abs(l.la-l.lb)+.06*L;
        if(len>most && l.hoof) {
            // On hooves: the long bone goes in line with the leg, and behind him he comes up on the tip of the hoof.
            const V3 toe{l.sole.x,l.sole.y-.05*L,0.},pv=sole[i]+(pivot-l.sole); const double best=std::atan2(pv.y-A0.y,std::max(.1*L,A0.z-pv.z)),own=tip;
            for(int n=1;n<=10 && len>most;n++) { const double q=n*.1; tip=own+(best-own)*q; heel=(along>0.?.95:-.22)*q; const V3 up=toe+Nod(heel)*(pivot-toe); ankle=sole[i]+(up-l.sole)+Nod(tip)*(endAt-pivot); d=ankle-A0; len=Long(d); }
            if(len>most) { sunk=std::max(sunk,len-most); ankle=A0+d*(most/len); d=ankle-A0; len=most; }
        }
        if(len>most) {
            // It does not reach: the heel comes up further until it does, over the toes.
            double extra=0.; for(int n=0;n<10 && len>most;n++) { extra+=along<0. && l.toes<0?-.05:.07; const M3 t=Nod(tip+extra); ankle=sole[i]+(pivot-l.sole)+t*(endAt-pivot); d=ankle-A0; len=Long(d); }
            bow=extra;
            if(len>most) { sunk=std::max(sunk,len-most); ankle=A0+d*(most/len); d=ankle-A0; len=most; }
        }
        if(len<least) { ankle=A0+Norm(d)*least; d=ankle-A0; len=least; }
        const V3 dir=d*(1./len);
        const double x=(l.la*l.la-l.lb*l.lb+len*len)/(2.*len),h=std::sqrt(std::max(1.e-6,l.la*l.la-x*x));
        V3 pole=rump*(l.pole+V3{l.q*(l.hoof?.35*low:.9*Li+.45*Si),l.toes>=0 && !(l.hoof && l.fore)?-.6*low:0.,l.toes<0?.5*Li:0.}); pole=Norm(pole-dir*Dot(pole,dir));
        const V3 knee=A0+dir*x+pole*h, a0=Rest(l.up),k0=Rest(l.low);
        const V3 side0=Norm(Cross(k0-a0,endAt-a0)),side1=Norm(Cross(knee-A0,ankle-A0));
        R[size_t(l.up)]=Axes(knee-A0,side1)*Flip(Axes(k0-a0,side0)); R[size_t(l.low)]=Axes(ankle-knee,side1)*Flip(Axes(endAt-k0,side0)); T[size_t(l.low)]=knee;
        R[size_t(l.end)]=Nod(tip+bow); T[size_t(l.end)]=ankle;
        if(l.toes>=0) { R[size_t(l.toes)]=Nod(air*(l.hoof?.95:.75)*(1.-low)+(l.hoof?.9*low:0.)+heel); T[size_t(l.toes)]=ankle+R[size_t(l.end)]*(Rest(l.toes)-endAt); }
    }
}

// The trunk of an elephant: it hangs and swings, curls its tip, goes up when it calls out, and comes to him when he strokes it.
void Body::Trunk(const Place& at,double dt,double moving)
{
    const int n=int(trunk.size()); if(!n) return;
    const double up=Soft(now.hoist),Re=Soft(reached),P=phase*Round;
    std::array<double,8> bow{},yaw{};
    for(int i=0;i<n;i++) {
        const double k=double(i)/std::max(1,n-1);
        bow[size_t(i)]=.05*std::sin(clock*.83-i*.7)+moving*.07*std::sin(2.*P-.8-i*.6)-.20*k*(.5+.5*std::sin(clock*.29))-up*(i==0?1.35:i==1?.62:i==n-1?-.10:.24)+now.happy*.10*std::sin(clock*3.1-i);
        yaw[size_t(i)]=.07*std::sin(clock*.61-i*.6)+moving*.05*std::sin(P-i*.7)-std::clamp(turn*.05,-.12,.12);
    }
    if(at.reach>.001 || reached>.002) {
        // It feels its way there: from the tip back, every joint turns a little towards it.
        const V3 goal=In(at.to); const auto lay=[&]() { for(int i=0;i<n;i++) Child(trunk[size_t(i)],Yaw(trunkYaw[size_t(i)])*Nod(trunkNod[size_t(i)])); };
        for(int k=0;k<(dt>0.?2:20);k++) {
            for(int j=n-1;j>=0;j--) {
                lay(); const int b=trunk[size_t(j)]; const M3 r=R[size_t(b)]; const V3 o=T[size_t(b)],tip=T[size_t(trunk[size_t(n-1)])]+R[size_t(trunk[size_t(n-1)])]*(mouthAt-Rest(trunk[size_t(n-1)]));
                const M3 back0=Flip(r); const V3 a=back0*(tip-o),g=back0*(goal-o); const double most=.10;
                const double turnBy=Wrapped(std::atan2(g.z,g.y)-std::atan2(a.z,a.y)); if(std::hypot(g.y,g.z)>.02*high) trunkNod[size_t(j)]=std::clamp(trunkNod[size_t(j)]+std::clamp(turnBy*.5,-most,most),-1.5,1.5);
                const double side=std::atan2(g.x,std::hypot(g.y,g.z)+.1*high)-std::atan2(a.x,std::hypot(a.y,a.z)+.1*high); trunkYaw[size_t(j)]=std::clamp(trunkYaw[size_t(j)]-std::clamp(side*.25*(a.y<0.?-1.:1.),-most,most),-.7,.7);
            }
        }
    }
    for(int i=0;i<n;i++) {
        trunkNod[size_t(i)]=Go(trunkNod[size_t(i)],bow[size_t(i)],(1.-Re)*6.,dt); trunkYaw[size_t(i)]=Go(trunkYaw[size_t(i)],yaw[size_t(i)],(1.-Re)*6.,dt);
        Child(trunk[size_t(i)],Yaw(trunkYaw[size_t(i)])*Nod(trunkNod[size_t(i)]));
    }
}

// The wings of a dragon: big slow beats in the air, a bend on the way up; on its feet they lie along its sides, and when it is glad they go open.
void Body::Feathers(double hard,double folded,double bank)
{
    const double P=wing*Round,big=.10+.58*hard,breathe=.015*std::sin(breath*Round);
    if(Bird(breed)) {
        // A bird has two pairs: the one it flies with is there as soon as the one against its body is gone.
        const double there=std::clamp(1.4-2.2*folded,.001,1.),rowed=breed==Breed::Uil?1.25:1.;
        for(int s=0;s<2;s++) {
            const double q=s?-1.:1.; const int a=wingAt[s]; const double up=rowed*(big*std::cos(P)+.12)+bank*q*.12+breathe, pulled=hard*.35*std::max(0.,std::sin(P+.5)), late=rowed*big*.60*std::cos(P-.95), tip=rowed*big*.75*std::cos(P-1.6)+.05;
            Child(a,Roll(-q*up)*Yaw(q*(-.5*pulled+.9*folded))); for(auto& row:R[size_t(a)].m) for(double& e:row) e*=there;
            Child(a+1,Roll(-q*late*.5)*Yaw(q*(pulled-1.4*folded))); Child(a+2,Roll(-q*(late*.3+tip*.5))*Yaw(q*(-.7*pulled+1.2*folded)));
        }
        return;
    }
    for(int s=0;s<2;s++) {
        const double q=s?-1.:1.; int a=wingAt[s];
        const double up=big*std::cos(P)+.16+bank*q*.12+breathe, bentIn=hard*.40*std::max(0.,std::sin(P+.5)), late=big*.55*std::cos(P-.95), tip=big*.70*std::cos(P-1.6)+.05;
        Child(a,Roll(-q*(up*(1.-folded)+.34*folded))*Yaw(q*(-bentIn*.6*(1.-folded)+1.05*folded)));
        Child(a+1,Roll(-q*late*.45*(1.-folded))*Yaw(q*(bentIn*1.1*(1.-folded)-2.15*folded)));
        if(wingLong>2) Child(a+2,Roll(-q*late*.55*(1.-folded))*Yaw(q*(-bentIn*.9*(1.-folded)+2.25*folded)));
        if(wingLong>3) Child(a+3,Roll(-q*tip*.5*(1.-folded))*Yaw(q*(-bentIn*.5*(1.-folded)+.18*folded)));
    }
}

// A pterosaur: long slow beats with a bend in the wing, and then it hangs on them.
void Body::Wings(const Place& at,double dt)
{
    const double Fo=Soft(now.fold), hard=now.flap*(1.-Fo);
    const double was=wing; wing=Part(wing+dt*(.55+.75*hard)); if(wing<was) ++beats;
    beat=.55+.75*hard;
    const double P=wing*Round, big=.10+.62*hard;
    breath+=dt*.3;
    const double bob=hard*.10*std::cos(P);
    const M3 torso=Nod(-at.pitch)*Roll(-at.bank);
    const V3 h0=Rest(0);
    R[0]=torso; T[0]=V3{h0.x,h0.y,h0.z+bob};
    Child(chest,Nod(-.03*hard*std::sin(P)));
    const int joints=int(neck.size())+1;
    double wantYaw=std::clamp(turn*.5,-.5,.5),wantPitch=at.pitch*.7;
    if(at.watching) { const V3 d=In(at.look)-h0; wantYaw=std::clamp(std::atan2(d.x,-d.y),-1.2,1.2); wantPitch=std::clamp(at.pitch-std::atan2(d.z,std::hypot(d.x,d.y)),-.7,.7); if(std::abs(std::atan2(d.x,-d.y))>2.5) wantYaw=0.; }
    const double komt=std::clamp(at.reach,0.,1.); reached=Go(reached,komt,komt>reached?11.:4.,dt);       // down to his hand, and with the apple slowly up again: never in one picture
    lookYaw=Go(lookYaw,wantYaw,3.,dt); lookPitch=Go(lookPitch,wantPitch,3.,dt);
    for(int i=0;i<joints;i++) Child(i<joints-1?neck[size_t(i)]:head,Yaw(lookYaw/joints)*Nod(lookPitch/joints-bob*.25+.9*Fo*(1.-reached)/joints)*Roll(i==joints-1?at.bank*.6:0.));
    mouth=Go(mouth,std::max(now.open,.1*now.happy),16.,dt);
    Child(jaw,Nod(rig->gape*(Pi/180.)*(mouth*1.5-1.)));
    blink-=dt; if(blink<0.) blink=2.4+4.2*Rand();
    lid=Go(lid,std::max(blink<.16?std::sin(blink/.16*Pi):0.,Soft(now.sleep*1.3-.2)),26.,dt);
    for(int s=0;s<2;s++) { Child(eye[s],M3{}); Child(lids[s],Spin(s?rig->lidR:rig->lidL,-rig->lidturn*(Pi/180.)*lid)); }
    for(int t:tail) Child(t,Nod(.10*std::sin(P-1.4)*hard-at.pitch*.2)*Yaw(-turn*.2));
    for(int s=0;s<2;s++) {
        const double q=s?-1.:1.; const int a=arm[s];
        // Up with a bent wing, down with a long one; the tip comes after.
        const double up=big*std::cos(P)+.13+at.bank*q*.10, bentIn=hard*.34*std::max(0.,std::sin(P+.5)), late=big*.55*std::cos(P-.95), tip=big*.70*std::cos(P-1.6)+.05;
        const M3 out=Roll(-q*up*(1.-Fo))*Yaw(q*(-bentIn*.6)), foldA=Yaw(q*-1.15)*Nod(.2);
        (void)foldA;
        Child(a,out*Yaw(q*-1.25*Fo));
        Child(a+1,Roll(-q*late*.45*(1.-Fo))*Yaw(q*(bentIn*1.1+2.3*Fo)));
        Child(a+2,Roll(-q*late*.55*(1.-Fo))*Yaw(q*(-bentIn*.9-2.35*Fo)));
        Child(a+3,Roll(-q*tip*.5*(1.-Fo))*Yaw(q*(-bentIn*.5-.15*Fo)));
    }
    for(int s=0;s<2;s++) { const int t=Find(s?"thigh_r":"thigh_l"); Child(t,Nod(.12*std::sin(P-1.)*hard+.1)); Child(t+1,Nod(.10)); }
    for(int i=0;i<rig->count;i++) bones[size_t(i)]={R[size_t(i)],T[size_t(i)]-R[size_t(i)]*Rest(i)};
    for(int i=rig->count;i<MostBones;i++) bones[size_t(i)]={};
}

// ---- The seal. On land it humps along like a caterpillar: chest up, chest down, and its behind comes after. It rests as a banana, head and tail up;
// glad it claps with its flippers; in the water it is one long wave from side to side. rise: the banana; dance: clapping; happy: it bobs.
void Body::Rob(const Place& at,double dt,const Ground& floor)
{
    const double k=at.scale,L=high*k,w=std::sqrt(9.81/L),v=std::abs(pace)/k,Wa=at.flying?1.:0.; tilt=Go(tilt,at.pitch,7.,dt); wing=Go(wing,Wa,5.,dt); const double Sw=Soft(wing),La=1.-Sw,Sl=Soft(now.sleep),Ba=Soft(now.rise)*La,Cl=Soft(now.dance)*(1.-Sl),Ro=Soft(now.roar);
    beat=La>.5?v/(high*2.1):.45+.55*v/(high*4.); phase=Part(phase+beat*dt); const double P=phase*Round,go=Soft(v/(.35*high))*La*(1.-Sl),swim=Sw*(.35+.65*Soft(v/(high*3.)));
    breath+=dt*(.16+.10*now.happy)*(1.-.4*Sl); const double puff=std::sin(breath*Round),up=std::sin(P),later=std::sin(P-1.5);
    // Out of the wave of the ground: chest up while its behind rests, then the chest lands and its behind is drawn in.
    const double chestUp=std::max(0.,up),hump=std::max(0.,-up);
    const double bend=std::clamp(turn*.16/std::max(1.,w*.4),-.45,.45),sway=swim*.16*std::sin(P);
    const double roll=La*(Ba*.20*std::sin(clock*.55)+.10*now.stroke*std::sin(clock*1.3)),nose=-.16*go*chestUp+.05*go*hump-slope*La-Sw*tilt;
    const V3 h0=Rest(hips); const M3 torso=Yaw(-sway*.5+bend*.3)*Nod(nose)*Roll(roll-Sw*(at.bank+.9*bend));
    R[size_t(hips)]=torso; T[size_t(hips)]=V3{h0.x,h0.y,h0.z+high*(.16*go*hump+.012*puff*La*(1.+Sl)+.05*now.happy*La*(1.-go)*std::max(0.,std::sin(clock*w*1.7)))-lift*.8*La};
    const double c1=-.20*go*chestUp+.26*go*hump-.13*Ba-.03*puff*La,c2=-.26*go*chestUp+.16*go*hump-.20*Ba-.10*La*(1.-Sl)*std::max(now.alert,Cl);
    Child(back,Nod(c1)*Yaw(-sway*.8+bend*.4)); Child(chest,Nod(c2)*Yaw(-sway*.5+bend*.5));
    // ---- Its neck comes a long way up out of its fat when it looks, and goes all the way in when it sleeps.
    const double nosed=nose+c1+c2; double wantYaw=std::clamp(turn*.25,-.6,.6),wantPitch=0.; bool sees=false;
    if(at.watching) { const V3 d=In(at.look)-T[size_t(head)]; const double y=std::atan2(d.x,-d.y); if(std::abs(y)<2.5) { sees=true; wantYaw=std::clamp(y,-1.35,1.35); wantPitch=std::clamp(-std::atan2(d.z,std::max(.3*high,std::hypot(d.x,d.y))),-1.05,.5); } }
    lookYaw=Go(lookYaw,wantYaw,6.,dt); lookPitch=Go(lookPitch,wantPitch,6.,dt); reached=Go(reached,sees || Cl>.3?1.:0.,4.,dt); const double lang=Soft(reached)*(1.-Sl)*La;
    const int joints=int(neck.size())+1;
    for(int i=0;i<joints;i++) {
        const bool last=i==joints-1; double p=(lookPitch-nosed*.95*(1.-.25*Sw))/joints,y=lookYaw*(last?.42:.58/std::max(1,joints-1));
        p+=lang*(last?.62:-.62/std::max(1,joints-1))+Sl*La*(last?-.10:.16)-.15*Ba*(last?.4:1.)-Ro*(last?.35:.12)-(at.flying?0.:.03*puff)+(last?.05*go*later:0.)+Cl*.05*std::sin(clock*13.);
        Child(last?head:neck[size_t(i)],Yaw(y-(last?-.9:.0)*sway)*Nod(p)*Roll(last?.16*now.stroke*std::sin(clock*1.5)+.14*Cl*std::sin(clock*6.5)-.12*Ba:0.));
    }
    mouth=Go(mouth,std::max({now.open,.25*now.happy*(1.-Sl),Ro,now.chew*(.2+.22*std::sin(clock*9.))}),24.,dt); Child(jaw,Nod(rig->gape*(Pi/180.)*(mouth*2.1-1.)));
    nextGlance-=dt; if(nextGlance<0.) { nextGlance=.7+2.6*Rand(); glance=(Rand()-.5)*.34; glanceUp=(Rand()-.5)*.20; }
    blink-=dt; if(blink<0.) blink=2.4+4.2*Rand();
    lid=Go(lid,std::max({blink<.2?std::sin(blink/.2*Pi):0.,Soft(now.sleep*1.3-.2),.5*now.stroke,.45*Ba,.25*now.happy*(1.-Sl)}),24.,dt);
    for(int s=0;s<2;s++) { if(eye[s]>=0) Child(eye[s],Yaw(glance)*Nod(-glanceUp)); if(lids[s]>=0) Child(lids[s],Spin(s?rig->lidR:rig->lidL,-rig->lidturn*(Pi/180.)*lid)); }
    // ---- Its tail and what it has at the end of it: like two hands behind its back.
    const double tailUp=.34*Ba-.10*go*hump*1.6+.05*go*chestUp-slope*0.;
    for(size_t i=0;i<tail.size();i++) Child(tail[i],Yaw(-(i==0?1.1:1.6)*swim*.24*std::sin(P-1.1-.8*double(i))-bend*.25+La*.05*now.happy*std::sin(clock*4.))*Nod(tailUp*(i==0?1.:1.25)));
    for(int s=0;s<2;s++) {
        const double q=s?-1.:1.; const int a=Find(s?"arm_r":"arm_l"),b=Find(s?"vin_r":"vin_l"); if(a<0 || b<0) continue;
        // On land it pushes off with them, both at once; it claps: together before its chest and wide again; in the water they lie along it, and steer.
        const double clap=Cl*(.5+.5*std::sin(clock*13.)),row=go*(.42*std::cos(P)),rust=La*(1.-Cl);
        const M3 armTurn=Yaw(q*(row-Cl*(.95+.55*clap)+Sw*(.75+.25*std::sin(P*.5+q)-q*bend*.6)))*Roll(-q*(rust*.02-Cl*(.10+.45*clap)+Sw*(-.18+.22*std::sin(P*.5)+q*bend*.5)+.25*go*chestUp))*Nod(-.35*Cl);
        Child(a,armTurn); Child(a+1,Yaw(q*(-.35*Cl*clap+.25*Sw+.2*row))*Roll(-q*(.10*go*hump-.3*Cl*clap)));
        const double fan=.10+.14*Ba*(1.+std::sin(clock*1.1+q))+.20*now.happy*std::max(0.,std::sin(clock*5.))+.10*Cl; Child(b,Yaw(q*fan-1.8*swim*.24*std::sin(P-2.6))*Nod(.25*Ba)); Child(b+1,Yaw(q*fan*.6-2.*swim*.24*std::sin(P-3.3)));
    }
    for(int i=0;i<rig->count;i++) bones[size_t(i)]={R[size_t(i)],T[size_t(i)]-R[size_t(i)]*Rest(i)};
    for(int i=rig->count;i<MostBones;i++) bones[size_t(i)]={};
    const double f=1.6*high,cs=std::cos(at.yaw),sn=std::sin(at.yaw),sp=std::atan2(floor(at.x+f*cs*k,at.y+f*sn*k)-floor(at.x-f*cs*k,at.y-f*sn*k),2.*f*k); slope=Go(slope,std::clamp(sp,-.5,.5)*La,2.*w,dt);
}
}
}
