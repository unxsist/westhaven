// Two at once, without the engine: every hand that holds a hand, a back or a ball is really there, in every picture, on both sides, with a
// boy and his father, and with one of them standing higher; and nothing leaps.
//   Duo                                     the test
//   Duo bones <name> <size> <higher> <seconds> <file>   the bones of both (and their places), for loop/duo.py
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandHouse.inl"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "IslandZit.inl"
#include "IslandGrijp.inl"
#include "IslandDuo.h"
#include "IslandDuo.inl"
using namespace alive;
using island::EDuo; namespace duo=island::duo;

// What FTransform does: the mesh looks along +y with x to its left; the world is Unreal's.
struct Placed {
    duo::Spot s; FQuat4f turn; double z=0.; double GetX() const { return s.x; }
    static Placed Of(const duo::Spot& s) { Placed p; p.s=s; const float a=float((s.yaw-PI/2)*.5); p.turn=FQuat4f(0.f,0.f,std::sin(a),std::cos(a)); return p; }
    FQuat4f GetRotation() const { return turn; }
    struct At { double X,Y,Z; }; At GetLocation() const { return {s.x*100.,s.y*100.,s.z*100.}; }
    FVector3f In(const duo::Dot& d) const { return turn.Inverse().RotateVector(FVector3f(float((d.x-s.x)*100./s.tall),float((d.y-s.y)*100./s.tall),float((d.z-s.z)*100./s.tall))); }
    FVector3f To(const duo::Dot& d) const { return turn.Inverse().RotateVector(FVector3f(float(d.x),float(d.y),float(d.z))); }
    FVector3f Out(const FVector3f& p) const { const FVector3f q=turn.RotateVector(p*float(s.tall)); return FVector3f(q.X+float(s.x*100.),q.Y+float(s.y*100.),q.Z+float(s.z*100.)); }
};
struct One { FGang gang; FDuoHands hands; FBody bones,was,older; int have=0; double leap=0.,when=0.; int which=0; double phase=0.; bool worn=false; duo::Spot at; };

static void Play(One& o,EDuo what,double t,bool first,const duo::Spot& me,const duo::Spot& you,double speed,double ground,double dt)
{
    static FStance s; const double fly=duo::Flight(std::hypot(you.x-me.x,you.y-me.y)); const Placed body=Placed::Of(me); o.at=me;
    EClip clip=EClip::Idle; double row=(t+5.)*30.; const bool own=what==EDuo::None || !Together(what,t,first,fly,clip,row);
    if(own) { clip=speed>4.2?EClip::Sprint:speed>2.1?EClip::Run:speed>.1?EClip::Walk:EClip::Idle; row=(t+5.)*30.; }
    o.phase=FMath::Frac(o.phase+(speed>.05?dt*speed/me.tall/island::tred::Stride(speed/me.tall):0.));
    o.gang.bTogether=what!=EDuo::None;
    o.gang.Play(clip,row,Kin(clip)?speed/me.tall:-1.,o.phase,dt,.16,s);
    o.hands.Lean(what,duo::Touch(what,t,me,you,first),first,[&](const duo::Dot& d) { return body.In(d); },[&](const duo::Dot& d) { return body.To(d); },me.tall,dt,s,o.bones);
    FSeated::All(s,o.bones);
    const bool hangs=what==EDuo::Piggyback && !first;
    if(hangs || !OwnFeet(clip)) o.gang.Feet.Forget(); else o.gang.Stand(o.bones,body,o.phase,speed,speed>.12,true,true,false,0.,dt,[&](double,double,double) { return ground; },me.tall);
    o.hands.Take(o.bones); o.gang.Halve(o.bones);
}
int main(int n,char** v)
{
    const bool bones=n>6 && !std::strcmp(v[1],"bones"); int bad=0,cases=0;
    struct Case { const char* name; EDuo what; double end; double speed; };
    const Case all[]={{"five",EDuo::Five,1.2,0.},{"hug",EDuo::Hug,2.8,0.},{"duet",EDuo::Duet,6.,0.},{"hands",EDuo::Hands,4.,1.3},{"handsrun",EDuo::Hands,4.,4.6},{"stand",EDuo::Hands,3.,0.},{"carry",EDuo::Piggyback,4.,0.},{"carryrun",EDuo::Piggyback,4.,3.4},{"ball",EDuo::Ball,2.2,0.},{"swing",EDuo::Swing,1.4,0.},{"selfie",EDuo::Selfie,3.2,0.}};
    for(const auto& c:all) for(double size:{1.,1.28}) for(double higher:{0.,.25,1.}) for(int side:{0,1}) {
        if(bones && (c.name!=std::string(v[2]) || std::fabs(size-std::atof(v[3]))>.01 || std::fabs(higher-std::atof(v[4]))>.01 || side)) continue;
        if(higher>.5 && c.what!=EDuo::Five && c.what!=EDuo::Ball) continue;
        if(higher>0. && (c.speed>0. || c.what==EDuo::Piggyback || c.what==EDuo::Selfie || c.what==EDuo::Swing)) continue;
        // side 0: the big one or the higher one is B; 1: it is A.
        duo::Spot a,b; a.x=0.; a.y=0.; a.yaw=.3; const double far=c.what==EDuo::Ball?3.:c.what==EDuo::Hands || c.what==EDuo::Selfie?.6:.95; const double way=c.what==EDuo::Hands || c.what==EDuo::Selfie?-1.2:c.what==EDuo::Piggyback?2.9:.1;
        b.x=std::cos(way)*far; b.y=std::sin(way)*far; b.yaw=2.2; (side?a:b).tall=size; (side?a:b).z=higher;
        if(c.what==EDuo::Swing) { b.x=.45*std::cos(.3); b.y=.45*std::sin(.3); b.yaw=.3; }
        if(c.what==EDuo::Hands || c.what==EDuo::Piggyback) b.yaw=a.yaw;
        const double groundA=a.z,groundB=b.z; const duo::Spot a0=a,b0=b;
        static One p[2]; p[0]=One(); p[1]=One(); double apart=0.,off=0.; ++cases; const double dt=1./60., last=bones?std::atof(v[5]):c.end+.8;
        double told=0.;
        duo::Spot endA,endB;
        for(double t=-.6;t<=last+1.e-9;t+=dt) {
            const bool on=t>=0. && t<c.end; const EDuo what=on?c.what:EDuo::None; duo::Spot A=a0,B=b0;
            if(c.speed>0.) { const double go=c.speed*std::max(0.,t+.6); A.x+=std::cos(A.yaw)*go; A.y+=std::sin(A.yaw)*go; }
            duo::Spot At=A,Bt=B; if(t>=0.) { duo::Spot begin=b0; if(c.speed>0.) { begin.x+=A.x-a0.x; begin.y+=A.y-a0.y; } duo::Places(c.what,std::min(t,c.end),A,begin,At,Bt); if(on) { endA=At; endB=Bt; } else if(c.speed<=0.) { At=endA; Bt=endB; if(c.what==EDuo::Piggyback) Bt.z=b0.z; } }
            else if(c.speed>0.) { Bt.x+=A.x-a0.x; Bt.y+=A.y-a0.y; }
            if(c.what==EDuo::Swing) { const double k=.45+.42*(1.-std::cos((t-.3)*2.6))*(t>.3); Bt=b0; Bt.x=std::cos(.3)*k; Bt.y=std::sin(.3)*k; At=a0; }
            Play(p[0],what,t,true,At,Bt,c.speed,groundA,dt);
            if(c.what==EDuo::Piggyback && t>=0.) {
                // On the back as it is drawn.
                const FVector3f w=Placed::Of(At).Out(OnBack(p[0].bones.P[B::Pelvis],float(B.tall/A.tall))); const double k=duo::Soft(.12,.45,t);
                Bt.x+=(w.X*.01-Bt.x)*k; Bt.y+=(w.Y*.01-Bt.y)*k; Bt.z+=(w.Z*.01-Bt.z)*k;
            }
            Play(p[1],what,t,false,Bt,At,c.what==EDuo::Piggyback?0.:c.speed,groundB,dt);
            // ---- Counted: the palms of both against each other, or against what they should be on.
            const duo::Hold h[2]={duo::Touch(what,t,At,Bt,true),duo::Touch(what,t,Bt,At,false)}; const Placed body[2]={Placed::Of(At),Placed::Of(Bt)};
            for(int w=0;w<2;w++) for(int e=0;e<2;e++) if(h[w].firm[e]>.985) {
                const FVector3f P=body[w].Out(p[w].hands.PalmOf(p[w].bones,e)), G(float(h[w].palm[e].x*100.),float(h[w].palm[e].y*100.),float(h[w].palm[e].z*100.)); const double d=(P-G).Size();
                if(d>off) { off=d; told=t; }
            }
            const auto two=[&](int e,int f) { if(h[0].firm[e]>.985 && h[1].firm[f]>.985) apart=std::max(apart,double((body[0].Out(p[0].hands.PalmOf(p[0].bones,e))-body[1].Out(p[1].hands.PalmOf(p[1].bones,f))).Size())); };
            if(c.what==EDuo::Five && std::fabs(t-.467)<.03) two(1,1);
            if(c.what==EDuo::Duet) { two(0,1); two(1,0); }
            if(c.what==EDuo::Hands) { two(0,1); two(1,0); }
            for(int w=0;w<2;w++) {
                One& o=p[w]; if(o.have>1) for(int i=0;i<Kinds;i++) {
                    const int k=B::Keep[i].Bone; if(k>=B::Tail1 || FHands::Finger(k,0) || FHands::Finger(k,1) || (c.what==EDuo::Piggyback && t>c.end)) continue; const auto spin=[&](const FQuat4f& x,const FQuat4f& y) { FQuat4f q=y*x.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); return FVector3f(q.X,q.Y,q.Z)*(2.f*180.f/float(PI)); };
                    const double l=(spin(o.was.G[k],o.bones.G[k])-spin(o.older.G[k],o.was.G[k])).Size()*60.; if(t>-.3 && l>o.leap) { o.leap=l; o.when=t; o.which=k; }
                }
                o.older=o.was; o.was=o.bones; ++o.have;
            }
        }
        if(bones) {
            FILE* f=std::fopen(v[6],"wb"); if(!f) return 1;
            for(int w=0;w<2;w++) { const float at[5]={float(p[w].at.x),float(p[w].at.y),float(p[w].at.z),float(p[w].at.yaw),float(p[w].at.tall)}; std::fwrite(at,4,5,f); std::fwrite(p[w].bones.G,sizeof(FQuat4f),B::Bones,f); std::fwrite(p[w].bones.P,sizeof(FVector3f),B::Bones,f); }
            const duo::Dot b2=duo::BallAt(last,p[0].at,p[1].at); const float ball[3]={float(b2.x),float(b2.y),float(b2.z)}; std::fwrite(ball,4,3,f); std::fclose(f); return 0;
        }
        const double leap=std::max(p[0].leap,p[1].leap); const int who=p[1].leap>p[0].leap; const bool wrong=off>(higher>.9?8.:3.2) || apart>(higher>.9?6.:4.5) || leap>(higher>.9?4600.:2900.); bad+=wrong;
        std::printf("%-9s size %.2f higher %.2f %s  hands off %5.2f cm (at %.2f)  apart %5.2f  leap %5.0f (%s %.2f s bone %d)%s\n",c.name,size,higher,side?"A":"B",off,told,apart,leap,who?"B":"A",p[who].when,p[who].which,wrong?"  <<":"");
    }
    std::printf(bad?"DUO %d of %d wrong\n":"DUO OK\n",bad,cases); return bad?1:0;
}
