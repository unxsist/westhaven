// Whoever is close to him, played without the engine at sixty pictures a second: the people of the town (a man, a woman, a child) and his
// seven friends, with exactly the bones and feet of the game (IslandVolkLeeft.inl). They stand, set off, stop, turn round, step aside for a car,
// hop, wave and talk, on the flat, over kerbs and up a slope. Counted from the bones as they are drawn: how far a standing foot slides, how
// much a limb changes its speed from one picture to the next, and how far a sole is in the ground.
//   Volk                    the test
//   Volk bones <figure> <scene> <seconds> <file>     his bones at that moment (in the centimetres of the model), for zien/volk.py
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandHouse.inl"
#include "IslandDuo.h"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include "IslandZit.inl"
#include "IslandGrijp.inl"
#include "IslandDuo.inl"
#include "IslandVolkLeeft.inl"
#include "IslandTownsfolk.inl"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace alive;
using IslandTown::EDo;

struct Placed { FQuat4f turn; double x=0.,y=0.,z=0.; FQuat4f GetRotation() const { return turn; } struct At { double X,Y,Z; }; At GetLocation() const { return {x,y,z}; } FVector3f Rel(const FVector3f& p) const { return turn.RotateVector(p); } };
struct Scene { const char* name; int ground; };
static const Scene Scenes[]={{"heen",0},{"stoep",1},{"helling",2},{"opzij",0},{"zwaai",0},{"praat",0},{"hup",0},{"five",0},{"ijsje",0}};

constexpr int Count=int(sizeof(Scenes)/sizeof(Scenes[0]));
static double Ground(int kind,double x,double y)
{
    if(kind==1) return x>2.1 && x<4.4?.14:x>5.5?.12:0.;
    if(kind==2) return .22*x+.05*y;
    return 0.;
}
struct Told { double slid=0.,worst=0.,leap=0.,when=0.,under=0.,off=0.,deep=0.; int steps=0,limb=0; };

static Told Play(int which,int scene,const char* file,double until)
{
    const bool town=which<3; const FKin& K=KinOf(which); FVolkAlive A; const double size=1.03, Big=size*K.Tall; const int kind=Scenes[scene].ground; const std::string s=Scenes[scene].name;
    const int idle=0, stand=town?int(EDo::Stand):0, walk=town?int(EDo::Walk):4, jog=town?int(EDo::Jog):-1, wave=town?int(EDo::Wave):2, talk=town?int(EDo::Talk):1, hop=town?int(EDo::Hop):3;
    const double strolls=K.Of->Strips[walk].Speed*size;
    double x=0.,y=0.,face=0.,swivel=0.,pace=0.,row=40.,z=Ground(kind,0.,0.),hopT=0.; int last=-1; unsigned dice=77u+which; Told out;
    FBody bones,was,older; FVector3f trod[2][2]; double over[2][2]{},held[2]{}; bool on[2]{}; int have=0; const double dt=1./60.; double wasZ=z;
    for(double t=0.;t<7.5;t+=dt) {
        FVolkWants W; W.Stands=t<3.?idle:stand; W.Walks=walk; W.Runs=jog; W.Does=W.Stands; double want=0.,to=0.,lift=0.;
        if(s=="heen" || s=="stoep" || s=="helling") { want=(t>.8 && t<3.6) || t>5.2?strolls:0.; to=t>4.2?180.:0.; W.Look=t>1.5 && t<3.?50.:t>5.5?-40.:0.; }
        if(s=="opzij") { if(t>1. && t<1.45) { want=6.; to=80.; } else if(t>3. && t<3.3) { want=9.; to=-60.; hopT=t<3.02?1.:hopT; } else to=0.; }
        if(s=="zwaai" && t>1. && t<3.6) { W.bKin=false; W.Does=wave; W.Glad=1.; }
        if(s=="praat" && t>1.) { W.bKin=false; W.Does=t<4.?talk:town?int(EDo::Eat):talk; }
        if(s=="ijsje") { W.bKin=false; W.Does=town?int(EDo::Eat):talk; if(t>1.5 && t<4.) { W.Hails=wave; W.HailRow=(t-1.5)*30.; W.Glad=1.; } }
        if(s=="hup" && t>1. && t<3.) { W.bKin=false; W.Does=hop; W.bOwn=false; }
        W.Beat=.95; if(last!=W.Does) { if(!W.bKin) row=0.; last=W.Does; } row+=30.*dt*W.Beat; W.Row=row;
        const bool runs=want>4.; pace+=FMath::Clamp(want-pace,-(runs?99.:2.6)*dt,(runs?99.:1.9)*dt); if(s=="opzij" && want==0.) pace=0.;
        double turn=to-face; while(turn>180.) turn-=360.; while(turn<-180.) turn+=360.; const double fast=runs?720.:210., go=FMath::Clamp(turn*(runs?16.:6.5),-fast,fast);
        swivel+=FMath::Clamp(go-swivel,-fast*7.*dt,fast*7.*dt); face+=FMath::Clamp(swivel*dt,-FMath::Abs(turn),FMath::Abs(turn));
        const double a=runs?to:(t>4.2?180.:0.); if(FMath::Abs(turn)<50. || runs) { x+=std::cos(FMath::DegreesToRadians(a))*pace*dt; y+=std::sin(FMath::DegreesToRadians(a))*pace*dt; } else pace=0.;
        hopT=FMath::Max(0.,hopT-dt*2.1); lift=.62*std::sin(PI*hopT); z=Ground(kind,x,y); const double drawn=z+lift; W.Speed=pace; W.bGround=lift<.02; W.Climb=t>0.?(drawn-wasZ)/dt:0.; if(W.bGround) W.Climb=0.; W.Gap=lift; wasZ=drawn;
        island::duo::Spot Me,You; island::duo::Hold H; const bool five=s=="five" && t>1. && t<2.2;
        Me.tall=Big; Me.x=x; Me.y=y; Me.z=z; Me.yaw=FMath::DegreesToRadians(face); You=Me; You.tall=1.; You.x+=.66*(Big+1.)*.5; You.yaw+=PI;
        if(five) { double Row=0.; EClip Which=EClip::Idle; Together(island::EDuo::Five,t-1.,false,0.,Which,Row); W.Two=Which; W.TwoRow=Row; H=island::duo::Touch(island::EDuo::Five,t-1.,Me,You,false); W.Fade=.16; }
        Placed P; const double h=FMath::DegreesToRadians(face-90.)*.5; P.turn=FQuat4f(0.f,0.f,float(std::sin(h)),float(std::cos(h))); P.x=x*100.; P.y=y*100.; P.z=drawn*100.;
        const auto In=[&](const island::duo::Dot& D) { return P.turn.Inverse().RotateVector(FVector3f(float(D.x*100.-P.x),float(D.y*100.-P.y),float(D.z*100.-P.z)))*float(1./Big); };
        const auto To=[&](const island::duo::Dot& D) { return P.turn.Inverse().RotateVector(FVector3f(float(D.x),float(D.y),float(D.z))); };
        Enliven(K,A,W,P,Big,FMath::DegreesToRadians(face),dt,[&](double gx,double gy,double) { return Ground(kind,gx,gy); },[&] { dice=dice*1103515245u+12345u; return double((dice>>16)&1023u)/1024.; },
            [&](FStance& S,FBody& B0) { A.Two.Lean(five?island::EDuo::Five:island::EDuo::None,H,false,In,To,Big,dt,S,B0); },bones);
        if(five && t>1.42 && t<1.5) out.off=FMath::Max(out.off,A.Two.Off);
        if(file && t>=until) {
            FILE* f=std::fopen(file,"wb"); assert(f); for(int i=0;i<B::Bones;i++) { const auto& Q=bones.G[i]; const float q[4]={Q.X,Q.Y,Q.Z,Q.W}; std::fwrite(q,4,4,f); }
            for(int i=0;i<B::Bones;i++) { const FVector3f v=bones.P[i]*K.Tall; const float p[3]={v.X,v.Y,v.Z}; std::fwrite(p,4,3,f); } std::fclose(f); std::printf("%.3f %.3f %.3f %.1f\n",x,y,drawn,face); return out;
        }
        // Count.
        for(int e=0;e<2;e++) {
            const int F=e?B::FootR:B::FootL; double by=1.e9; bool low=false;
            for(int k=0;k<2;k++) {
                const FVector3f r=P.Rel(bones.P[F]+bones.G[F].RotateVector(FVector3f(0.f,k?7.4f:-4.f,-K.Rest[F].Z+(k?1.2f:.4f))))*float(Big), p(float(P.x+r.X),float(P.y+r.Y),float(P.z+r.Z));
                const double up=p.Z-Ground(kind,p.X*.01,p.Y*.01)*100.-(k?1.2:.4)*Big; if(have>30 && up<out.under) { out.under=up; out.deep=t; }
                if(have>2 && up<.7 && over[e][k]<.7) by=FMath::Min(by,double(FVector3f(p.X-trod[e][k].X,p.Y-trod[e][k].Y,0.f).Size()));
                trod[e][k]=p; over[e][k]=up; low|=up<.7;
            }
            const bool ours=W.bOwn && W.bGround && have>20;
            if(by<1.e8 && ours) { held[e]+=by; on[e]=true; } else if(on[e]) { out.steps++; out.slid+=held[e]; out.worst=FMath::Max(out.worst,held[e]); held[e]=0.; on[e]=false; }
        }
        if(have>2) for(int k:{int(B::Chest),int(B::Head),int(B::UarmL),int(B::FarmL),int(B::UarmR),int(B::FarmR),int(B::ThighL),int(B::ShinL),int(B::ThighR),int(B::ShinR)}) {
            const auto spun=[](const FQuat4f& now,const FQuat4f& old) { FQuat4f q=now*old.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); return FVector3f(q.X,q.Y,q.Z)*2.f; };
            const double l=double((spun(bones.G[k],was.G[k])-spun(was.G[k],older.G[k])).Size())*57.3*60.; if(l>out.leap) { out.leap=l; out.when=t; out.limb=k; }
        }
        older=was; was=bones; ++have;
    }
    for(int e=0;e<2;e++) if(on[e]) { out.steps++; out.slid+=held[e]; out.worst=FMath::Max(out.worst,held[e]); }
    return out;
}
int main(int n,char** v)
{
    if(n>5 && !std::strcmp(v[1],"bones")) { int scene=0; for(int i=0;i<Count;i++) if(!std::strcmp(Scenes[i].name,v[3])) scene=i; Play(std::atoi(v[2]),scene,v[5],std::atof(v[4])); return 0; }
    int bad=0,all=0;
    for(int w=0;w<Kins;w++) for(int s=0;s<Count;s++) {
        const Told o=Play(w,s,nullptr,0.); const bool runs=!std::strcmp(Scenes[s].name,"opzij"), hops=!std::strcmp(Scenes[s].name,"hup"), wrong=o.worst>(runs?3.:2.) || o.leap>(runs?5000.:hops?3000.:2600.) || o.under<(runs?-5.:-1.) || o.off>3.; bad+=wrong; ++all; char name[24]; for(int i=0;i<23;i++) { name[i]=char(KinOf(w).Of->Name[i]); if(!name[i]) break; }
        std::printf("%-7s %-8s %2d steps, slid %.2f cm, %.2f at most; under %.2f (%.2f s); leap %5.0f (%.2f s, bone %d); hand off %.2f%s\n",name,Scenes[s].name,o.steps,o.steps?o.slid/o.steps:0.,o.worst,o.under,o.deep,o.leap,o.when,o.limb,o.off,wrong?"  <<":"");
    }
    std::printf(bad?"VOLK %d of %d wrong\n":"VOLK OK, %d of %d\n",bad?bad:all,all); return bad?1:0;
}
