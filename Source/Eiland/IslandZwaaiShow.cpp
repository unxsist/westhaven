// ZOEF, drawn and heard: the little plane that rolls where he points, its tail of coloured smoke, the two wands of light in his hands, and the picture: over his
// shoulder while he waves, beside the loop while he sits in it. Where it is comes from Game.werf.zwaai (IslandZwaai.cpp), so friends see the same.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace zwaaishow
{
using Z=Zwaai;
FVector Of(const Z::V& P) { return FVector(P.x,P.y,P.z); }
FTransform Of(const Z::Body& B) { return FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),Of(B.at)*100.); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
double Any(double A,double B) { return FMath::FRandRange(A,B); }
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
constexpr int Tails[]={0xff4f7a,0xffc62b,0x38b6ff,0x4fd16a,0xff8a3c,0xa86bff};      // the tins on the shelf of its shed, in the same order
void Spring(double& At,double& Speed,double Goal,double Hard,double Dt) { for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double Q=FMath::Min(Left,1./120.); Speed+=((Goal-At)*Hard*Hard-Speed*2.*Hard)*Q; At+=Speed*Q; Left-=Q; } }
}

void AIslandPilot::AnimateZwaai(double Dt)
{
    using namespace zwaaishow; using E=ESound; using W=Z::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Zoef; const auto& R=Game.werf.zwaai; if(!S.Plane) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,At=Of(R.plane.at); const double Far=FVector::Dist(Eye,At),T=Game.time; const bool bIn=Game.werf.on==Werf::Zoef,bUp=Far<1500. && !bGarage && !bDress;
    if(bUp!=S.bUp) { S.bUp=bUp; S.Plane->SetVisibility(bUp,true); }
    const FTransform Body=Of(R.plane);
    if(bUp) {
        // It trembles a little as long as its engine runs, and looks about when nobody waves.
        const double Runs=R.prop*(R.Flies()?.35:1.),Shake=Runs*.35*FMath::Sin(T*71.); S.Plane->SetWorldTransform(FTransform(FRotator(.4*Shake,0.,Shake),FVector::ZeroVector)*Body);
        S.Turn=FMath::Fmod(S.Turn+Dt*(R.prop*(R.Flies()?1900.:1250.)),360.); if(S.Prop) S.Prop->SetRelativeRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(S.Turn)));
    }

    // ---- The wands: in his hands as they are drawn (IslandAlive.cpp).
    for(int e=0;e<2;e++) { FVector Grip=FVector::ZeroVector,Axis=FVector::UpVector; const bool Shows=R.mine && !bDress && !bGarage && HeroWand(e,Grip,Axis); See(S.Wand[e],Shows); if(Shows && S.Wand[e]) S.Wand[e]->SetWorldLocationAndRotation(Grip,FRotationMatrix::MakeFromZ(Axis).ToQuat()); }

    // ---- What goes on as long as it lasts.
    if(Dt>0. && bUp) {
        // Its engine: higher when it comes towards him, lower when it goes.
        const double Gain=bIn?.42:FMath::Clamp(1.1-Far/(R.Flies()?430.:75.),0.,1.)*(R.Flies()?.75:.38); const double Comes=S.WasFar>0.?FMath::Clamp((S.WasFar-Far)/Dt/17.,-1.,1.):0.; S.Pace+=(Comes-S.Pace)*(1.-FMath::Exp(-4.*Dt));
        if(R.prop>.04 && Gain>.01) Sounds.Hold(E::plane_prop,Gain*FMath::Min(1.,R.prop*1.6),.86+.30*R.prop+.012*FMath::Abs(R.v)+(R.Flies()?.10*S.Pace+.12*FMath::Sin(R.plane.pitch):0.));
        if(bIn && R.Flies()) Sounds.Hold(E::wind_fast,.05+.02*FMath::Abs(R.v),1.1);
        // The tail, a cloud for every metre and a bit, so that a loop stands in the sky as a ring.
        const FVector Out=Of(R.Point(R.plane,-2.7,0.,1.1)); const bool bTail=R.Flies() && R.Smokes(R.t) && Far<1200.;
        if(bTail) {
            auto C=Pigment(Tails[R.Smoke()]); const auto C2=Pigment(Tails[(R.Smoke()+(R.Which()==Z::Eight?1:3))%6]); if(!S.bTail) S.Tail=Out; const FVector Step=Out-S.Tail; const double L=Step.Size(); constexpr double Each=1.05;
            if(L<40.) { int k=0; for(double Q=Each;Q<=L;Q+=Each) { const FVector P=S.Tail+Step*(Q/L); S.Beat+=1.; auto Tone=int(S.Beat)%9<6?C:C2; Tone.A=.78f; Effects.Emit(P,FVector(Any(-.12,.12),Any(-.12,.12),Any(-.1,.12)),Tone,Mask::Smoke,Any(9.,11.),.62,.13,0.,Any(-.3,.3)); ++k; } if(k) S.Tail+=Step*(k*Each/L); } else S.Tail=Out;
        } else S.Tail=Out;
        S.bTail=bTail;
        // On the ground: puffs out of its pipes while it cannot wait, dust when it goes.
        if(R.prop>.1 && (!R.Flies() || R.t<4.) && Far<120. && T>=S.NextPuff) {
            const bool Eager=R.Flies(); S.NextPuff=T+(Eager?.05:.55-.05*FMath::Min(6.,FMath::Abs(R.v))); const double Side=FMath::RandBool()?1.:-1.; const FVector P=Of(R.Point(R.plane,1.1,Side*.75,.75));
            Effects.Emit(P,FVector(-FMath::Cos(R.plane.yaw)*Any(.8,2.),-FMath::Sin(R.plane.yaw)*Any(.8,2.),Any(.1,.6)),FLinearColor(.80f,.80f,.82f,.40f),Mask::Smoke,Any(.6,1.),.12,.5,-.15,Any(-1.,1.));
            if(Eager) Effects.Emit(At+FVector(-FMath::Cos(R.plane.yaw)*2.+Any(-1.2,1.2),-FMath::Sin(R.plane.yaw)*2.+Any(-1.2,1.2),.15),FVector(-FMath::Cos(R.plane.yaw)*Any(3.,7.),-FMath::Sin(R.plane.yaw)*Any(3.,7.),Any(.2,1.)),FLinearColor(.78f,.72f,.60f,.22f),Mask::Dust,Any(.8,1.3),.5,1.4,-.1);
        }
    } else S.bTail=false;
    S.WasFar=Far;

    // ---- What happened.
    if(R.events-S.Heard>24 || R.events<S.Heard) S.Heard=FMath::Max(0,R.events-24);
    const FVector Ear(Game.Player().x,Game.Player().y,Game.Player().z);
    for(;S.Heard<R.events;S.Heard++) {
        const auto& N=R.ring[size_t(S.Heard&31)]; const FVector P(N.x,N.y,N.z); const double Gap=FVector::Dist(Ear,P),L=bIn?1.:FMath::Clamp(1.15-Gap/(N.what==W::Trick || N.what==W::Off?330.:110.),0.,1.); if(Gap>900. || Dt<=0.) continue;
        const auto Play=[&](E What,double Gain,double Rate=1.,double Late=0.) { if(L>.02) Sounds.Play(What,Gain*L,0.,Rate,Late); };
        switch(N.what) {
        case W::Take: Play(E::radio_beep,.35,1.2); Play(KlankOf(TEXT("zwaai_brabbel"),E::boing),.4,1.5,.25); Toon(EToon::Glitter,P+FVector(0.,0.,1.2),.7); break;
        case W::Give: Play(E::radio_beep,.25,.8); break;
        case W::Point: Play(E::whoosh,.16,1.7+.1*N.which); break;
        case W::Nod: Play(E::horn_small,.35,1.35); Play(E::horn_small,.30,1.15,.16); break;                                      // to here and no further
        case W::Rev: Play(E::engine_motocross,.45,.8); Play(E::kids_yay,.4,1.1,.4); Toon(EToon::Stofring,FVector(P.X,P.Y,Z::Floor),1.6); break;
        case W::Off: Play(E::boost_whoosh,.8,.9); if(bIn) { Play(E::kids_yay,.45,1.1,.8); Wreck.Jolt=FMath::Max(Wreck.Jolt,.08); } break;
        case W::Trick: Play(E::fanfare_hero,.32,1.15+.05*N.which); Play(bIn?E::kids_scream:E::crowd_cheer,.40,1.1,1.6); Toon(EToon::Glitter,P,2.6); break;
        case W::Low: Play(E::f1_flyby,.55,.9); Play(E::whoosh,.8,.7,.1); Toon(EToon::Confetti,P,3.2); Toon(EToon::Glitter,P,2.); Play(E::kids_yay,.45,1.2,.5); break;       // right over his head, with paper
        case W::Land: Play(E::skid_hit,.22,1.5); Play(E::landing_thud,.3,1.5); Toon(EToon::Stofring,FVector(P.X,P.Y,Z::Floor),1.1); break;
        case W::Home: Toon(EToon::Hartjes,P+FVector(0.,0.,2.),1.5); Play(E::chime_win,.45); Play(E::horn_small,.35,1.5,.5); Play(E::horn_small,.35,1.5,.68); break;
        case W::Pins: Play(E::pins_strike,.35*N.size+.1,1.1); Play(E::kids_yay,.3,1.2,.4); break;
        case W::Ball: Play(E::ball_kick,.5*N.size,.8); Play(E::boing,.3,.9,.05); break;
        case W::Aboard: Play(E::metal_clank,.25,1.5); Play(E::horn_small,.35,1.5,.2); break;
        case W::Out: Play(E::metal_clank,.22,1.3); break;
        case W::Toot: Play(E::horn_small,.5,1.3); Play(E::horn_small,.45,1.6,.14); break;
        default: break;
        }
    }
}

// While he waves: over his shoulder, and it turns after the plane into the sky without ever leaving him. In the plane: behind it, and beside it for the trick,
// so that the loop stands before him as a ring and he sees himself hang upside down. Never a roll and never a whip.
void AIslandPilot::ZwaaiCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov)
{
    using namespace zwaaishow; auto& S=WerfShow.Zoef; const auto& L=WerfShow; const auto& R=Game.werf.zwaai; const FVector At=Of(R.plane.at);
    if(R.mine) {
        const Pose& P=Game.fleet[size_t(Foot)]; const FVector Him(P.x,P.y,P.z),To=At+FVector(0.,0.,1.)-Him; const double Gap=To.Size2D(),Rel=FMath::UnwindRadians(FMath::Atan2(To.Y,To.X)-.5*PI);
        const bool bAir=R.Flies() && R.plane.at.z>4.;
        if(Gap>9.) S.Want=FMath::Clamp(Rel,-1.8,1.8)*(R.Flies()?1.:.55);                       // when it comes right over him the picture waits for it on the other side
        const double High=bAir?FMath::Clamp(FMath::Atan2(To.Z-1.,FMath::Max(9.,Gap))*.85,-.13,.40):-.17;
        if(bFresh) { S.Side=S.Want; S.Up=High; S.SideV=S.UpV=0.; }
        Spring(S.Side,S.SideV,S.Want,bAir?2.1:1.7,Dt); Spring(S.Up,S.UpV,High,1.8,Dt);
        const double Yaw=.5*PI+S.Side+L.LookX,Pitch=FMath::Clamp(S.Up+L.LookY,-.7,.75),Down=FMath::SmoothStep(-.10,.34,Pitch); const FVector Way(FMath::Cos(Yaw),FMath::Sin(Yaw),0.),Right(-Way.Y,Way.X,0.);
        Eye=(Him-Way*FMath::Lerp(5.0,3.9,Down)-Right*.85+FVector(0.,0.,FMath::Lerp(2.45,.75,Down)))*100.; Turn=FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(Yaw),0.).Quaternion(); Fov=78.; return;
    }
    const bool bAir=R.Flies(); const FVector Mid=bAir?Of(R.Calm(R.t)):At,Nose(FMath::Cos(R.plane.yaw)*FMath::Cos(bAir?0.:R.plane.pitch),FMath::Sin(R.plane.yaw),0.);
    FVector Way=Nose.GetSafeNormal2D(); if(bAir) { const FVector D=Of(R.Calm(R.t+1.4))-Of(R.Calm(R.t-1.4)); const double Q=D.Size2D(); Way=FMath::Lerp(Way,D.GetSafeNormal2D(),FMath::Clamp((Q-2.)/7.,0.,1.)).GetSafeNormal2D(); if(Way.IsNearlyZero()) Way=D.GetSafeNormal2D(); }
    const double K=bAir?R.Tricky(R.t):0.,A=L.LookX,C=FMath::Cos(A),N=FMath::Sin(A); const FVector Right(-Way.Y,Way.X,0.),Behind=-Way*8.2-Right*1.6+FVector(0.,0.,3.0),Beside=-Way*5.-Right*19.+FVector(0.,0.,1.4);
    FVector Off=FMath::Lerp(Behind,Beside,K); Off=FVector(Off.X*C-Off.Y*N,Off.X*N+Off.Y*C,Off.Z-L.LookY*7.);
    if(bFresh) { S.Off=Off; S.OffV=FVector::ZeroVector; }
    const double Hard=bAir?1.9:1.4; for(int i=0;i<3;i++) Spring(S.Off[i],S.OffV[i],Off[i],Hard,Dt);
    FVector From=Mid+S.Off; From.Z=FMath::Max(From.Z,FMath::Max(Z::Floor,Terrain(From.X,From.Y))+1.2);
    Eye=From*100.; Turn=(FMath::Lerp(At,Mid,.45*K)+FVector(0.,0.,1.)-From).Rotation().Quaternion(); Fov=76.;
}
