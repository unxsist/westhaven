// How he stands on what has neither a seat nor a wheel: sideways on a board with his knees bent and his arms out, on roller skates that push off
// left and right, and running in a ball. Included after IslandZit.inl; IslandAlive.cpp plays it after FSeated::Sit, Tests/Sta.cpp counts it.
#pragma once
#include "IslandWagensStride.h"

namespace alive
{
enum class EFeet : uint8 { None, Board, Surf, Skates, Ball };
EFeet FeetOf(const char* Id)
{
    if(!Id) return EFeet::None;
    return !std::strcmp(Id,"Skateboard")?EFeet::Board:!std::strcmp(Id,"Surfplank")?EFeet::Surf:!std::strcmp(Id,"Rolschaatsen")?EFeet::Skates:!std::strcmp(Id,"Hamsterbal")?EFeet::Ball:EFeet::None;
}

struct FStands
{
    FEase Fast, Leans, Flies, Does; double Ran=0., Clock=0.; bool bFresh=true;
    double Far=0.;                                             // how far a foot is from where it belongs, centimetres (for the test)
    void Forget() { *this=FStands(); }

    // After FSeated::Sit. Speed: metres a second ahead; Steers: -1 to 1, + = to the right; Trick: 0 to 1 through it, below zero = none; Beat and Push: of the skates (wagen::StrideOf).
    void Stand(EFeet How,double Speed,double Steers,bool bAir,double Trick,double Beat,double Push,double Dt,FStance& St,FBody& Bones)
    {
        Far=0.; if(How==EFeet::None) return;
        const FVector3f X(1.f,0.f,0.f),Y(0.f,1.f,0.f),Z(0.f,0.f,1.f);
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=St.Turn[Place(Bone)]; T=T*Q; };
        const double Goal=FMath::Clamp(FMath::Abs(Speed)/15.,0.,1.),Tricks=Trick>=0.?1.:0.;
        if(bFresh || Dt<=0.) { Fast.At=Goal; Leans.At=Steers; Flies.At=bAir?1.:0.; Does.At=Tricks; bFresh=false; }
        else { Fast.To(Goal,3.,Dt); Leans.To(Steers,8.,Dt); Flies.To(bAir?1.:0.,11.,Dt); Does.To(Tricks,12.,Dt); }
        Clock+=Dt; const double Fly=FMath::Clamp(Flies.At,0.,1.),Lean=FMath::Clamp(Leans.At,-1.,1.),On=FMath::Clamp(Fast.At,0.,1.);
        if(How==EFeet::Ball) {
            // He runs, as a hamster does: the faster the ball rolls the faster he goes, and backwards as well. In the air his legs go on.
            const double Pace=FMath::Clamp(Speed*.34,-2.6,4.7),Run=FMath::SmoothStep(1.6,3.6,FMath::Abs(Pace)),Goes=FMath::SmoothStep(.05,.8,FMath::Abs(Pace));
            Ran=FMath::Fmod(Ran+Dt*Pace/FMath::Lerp(1.02*26./30.,2.9*18./30.,Run)+64.,64.);
            static FStance A,B1; const double At=Ran-FMath::FloorToDouble(Ran); Read(EClip::Walk,At*26.,A); Read(EClip::Run,At*18.,B1); Mix(A,B1,float(Run)); Mix(St,A,float(Goes));
            By(B::Spine,About(X,-5.*On)*About(Y,-Lean*7.)); By(B::Chest,About(X,-3.*On)*About(Y,-Lean*5.)); By(B::Neck,About(X,4.*On)*About(Y,Lean*6.)); By(B::Head,About(X,3.*On)*About(Y,Lean*4.));
            FSeated::All(St,Bones); return;
        }
        auto& Hips=St.Shift[B::Keep[Place(B::Pelvis)].Moves]; auto& Pel=St.Turn[Place(B::Pelvis)];
        const float Sole=-B::Rest[B::FootL].Z+1.2f; const double Sway=FMath::Sin(Clock*2.1)*.6+FMath::Sin(Clock*3.7+1.)*.4;
        // A foot flat on what he stands on: the ball of it there, his toes that way.
        const auto Foot=[&](int e,const FVector3f& Ball,double Toes,double Tips,const FVector3f& Pole) {
            const int A=e?B::ThighR:B::ThighL,M=e?B::ShinR:B::ShinL,E=e?B::FootR:B::FootL; const FQuat4f Lies=About(Z,Toes)*About(X,Tips);
            Far=FMath::Max(Far,double(FSeated::Reach(St,Bones,A,M,E,Ball-Lies.RotateVector(FVector3f(0.f,7.4f,Sole)),Pole))); Bones.G[E]=Lies; FSeated::Keep(St,Bones,E,Lies);
        };
        // A hand that far from his shoulder, as parts of the length of his arm.
        const auto Hand=[&](int e,const FVector3f& Off,const FVector3f& Pole) {
            const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL; const float L=(Bones.P[M]-Bones.P[A]).Size()+(Bones.P[E]-Bones.P[M]).Size();
            const FQuat4f Was=Bones.G[M].Inverse()*Bones.G[E]; FSeated::Reach(St,Bones,A,M,E,Bones.P[A]+Off*L,Pole); Bones.G[E]=Bones.G[M]*Was; FSeated::Keep(St,Bones,E,Bones.G[E]);
        };
        if(How==EFeet::Skates) {
            // One leg pushes away to the side, the other glides under him; his body goes along to that one, and his arms swing against it. Through the trick: tall, his arms up in the air.
            const double Up=FMath::Clamp(Does.At,0.,1.),P=Push*(1.-Up),W=FMath::Sin(2.*PI*Beat);
            Hips.X+=float(-6.5*W*P); Hips.Z+=float(-(5.+7.*On+5.5*P)*(1.-Up)-1.6*Up-6.*Fly); Hips.Y+=float(-(3.+5.*On)*(1.-Up));
            const double Bows=(7.+17.*On)*(1.-Up);
            By(B::Pelvis,About(Y,W*P*5.)*About(X,-Bows*.35)); By(B::Spine,About(X,-Bows*.4)*About(Y,-W*P*3.-Lean*4.)*About(Z,-W*P*7.)); By(B::Chest,About(X,-Bows*.35)*About(Y,-Lean*4.)*About(Z,-W*P*7.));
            By(B::Neck,About(X,Bows*.4)*About(Z,W*P*7.)); By(B::Head,About(X,Bows*.45)*About(Z,W*P*7.)*About(Y,Lean*4.));
            FSeated::All(St,Bones);
            for(int e=0;e<2;e++) {
                const double Sg=e?-1.:1.; const auto S=island::wagen::StrideOf(Beat,P,e?1:-1);
                Foot(e,FVector3f(float(Sg*(12.5+S.y*100.)),float(4.+S.x*100.),float(S.z*100.)),-Sg*FMath::RadiansToDegrees(S.yaw),-FMath::RadiansToDegrees(S.tip),FVector3f(float(Sg*.25),1.f,.2f));
                const double A=Sg*W*P;                                                       // this arm ahead when this leg pushes
                FVector3f Off(float(Sg*(.42-.18*A+.10*Sway*Sg*.3)),float(.10+.58*A),float(-.70+.14*FMath::Abs(A)+.22*Fly));
                Off=FMath::Lerp(Off,FVector3f(float(Sg*.44),.06f,.80f),float(Up))+FVector3f(float(Sg*.45*FMath::Sin(PI*Up)),0.f,0.f);        // up along the outside
                Hand(e,Off,FMath::Lerp(FVector3f(float(Sg*.5),-.7f,-.5f),FVector3f(float(Sg*.4),-1.f,.1f),float(Up)));
            }
            FSeated::All(St,Bones); return;
        }
        // Sideways, his left foot ahead: his hips turned away to the right and his face where he goes.
        const bool bSurf=How==EFeet::Surf; const double Hop=Trick>=0. && !bSurf?FMath::Sin(PI*FMath::Clamp(Trick,0.,1.)):0.,Deep=(bSurf?11.:7.)+(bSurf?6.:8.)*On+3.*FMath::Abs(Lean)+5.*Fly-4.*Hop;
        const double Yaw=bSurf?58.:64.,Bows=(bSurf?16.:9.)+11.*On+9.*Lean;                         // to the right he hangs over his toes, to the left back on his heels
        Pel=About(Z,Yaw)*Pel; Hips.Z+=float(-Deep); Hips.X+=float(Deep*.45-Lean*3.); Hips.Y+=float(1.5*Sway*(bSurf?1.:.5));
        By(B::Pelvis,About(X,-Bows*.3)); By(B::Spine,About(X,-Bows*.4)*About(Z,-Yaw*.20)); By(B::Chest,About(X,-Bows*.3)*About(Z,-Yaw*.20));
        By(B::Neck,About(Z,-Yaw*.26)*About(X,Bows*.4)); By(B::Head,About(Z,-Yaw*.30)*About(X,Bows*.45));
        FSeated::All(St,Bones);
        const double Apart=bSurf?28.:22.,Legs1=30.*Hop;
        for(int e=0;e<2;e++) {
            const double Ahead=e?-1.:1.;
            Foot(e,FVector3f(bSurf?-3.f:-4.f,float(Ahead*Apart*(1.-.25*Hop)),float(Legs1)),e?80.:52.,-10.*Hop,FVector3f(-1.f,float(Ahead*.35),.25f));
            // His arms out, the one ahead and the other behind him, up and down with whatever he keeps in balance.
            const double Bob=.10*Sway*Ahead-.16*Lean*Ahead+.30*Fly+.34*Hop;
            Hand(e,FVector3f(float(e?.05-.10*On:-.30-.06*On),float(Ahead*(e?.80:.76)),float((e?.10:-.14)+Bob)),FVector3f(.35f,float(-Ahead*.15),-1.f));
        }
        FSeated::All(St,Bones);
    }
};
}
