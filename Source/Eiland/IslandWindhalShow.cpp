// The wind hall, drawn and heard: three fans, a ring of light for every step of the wind, balls that dance in it, a roof that opens, and the picture: from outside the
// glass while he floats, and from under him when the siren sounds, up after him into the sky. How it goes is in Game.werf.wind (IslandWindhal.cpp).
#include "IslandGame.h"
#include "IslandNaamklank.h"
double IslandTune(const TCHAR* Key,double Value);
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

using namespace island;

namespace windhalshow
{
using Q_=Windhal;
FVector Of(const Q_::V& P) { return FVector(P.x,P.y,P.z); }
double Any(double A,double B) { return FMath::FRandRange(A,B); }
FLinearColor Pigment(int C,float A=1.f) { FLinearColor L=FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); L.A=A; return L; }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
void Spring(FVector& At,FVector& Speed,const FVector& Goal,double Hard,double Dt) { for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double Q=FMath::Min(Left,1./120.); Speed+=((Goal-At)*Hard*Hard-Speed*2.*Hard)*Q; At+=Speed*Q; Left-=Q; } }
const FVector Mid(Q_::CX,Q_::CY,Q_::Net);
}

void AIslandPilot::AnimateWindhal(double Dt)
{
    using namespace windhalshow; using E=ESound; using Say=Q_::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Waait; const auto& Q=Game.werf.wind; if(!S.bReady) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Heart=Mid+FVector(0.,0.,6.); const double Far=FVector::Dist(Eye,Heart),T=Game.time,F=Q.Fires(); const bool bIn=Game.werf.on==Werf::Blown,bNear=Far<260. && !bGarage && !bDress;
    const auto Loud=[&](double Near_) { return FMath::Clamp(1.12-Far/Near_,0.,1.); };
    if(bNear!=S.bNear) { S.bNear=bNear; for(auto* One:S.Ball) See(One,bNear); if(!bNear) { for(auto* One:S.Ring) See(One,false); for(auto* One:S.Lamp) See(One,false); } }

    // ---- What happened. Before the drawing, so that what he does answers in the same picture.
    if(Q.events-S.Heard>12 || Q.events<S.Heard) S.Heard=FMath::Max(0,Q.events-12);
    for(;S.Heard<Q.events;S.Heard++) {
        const auto& N=Q.ring[size_t(S.Heard&15)]; const FVector P(N.x,N.y,N.z); if(Dt<=0.) continue; const double L=N.his?1.:Loud(N.what==Say::Siren || N.what==Say::Beep || N.what==Say::Shot?420.:70.);
        const auto Play=[&](E What,double Gain,double Rate=1.,double Late=0.) { if(L>.02) Sounds.Play(What,Gain*L,0.,Rate,Late); };
        switch(N.what) {
        case Say::Wheel: S.SpinV+=9.; S.Pulse=0.; Play(KlankOf(TEXT("wind_wiel"),E::stadion_hendel),.5,1.1); Play(E::boost_whoosh,.30+.08*N.which,.7+.12*N.which,.1); Play(E::chime_star,.34,.8+.16*N.which,.12); if(N.his) Play(E::kids_yay,.22,1.1,.3); break;
        case Say::Siren: S.SpinV+=16.; S.Pulse=0.; Play(E::stadion_hendel,.6,.8); Play(KlankOf(TEXT("wind_dak"),E::hydrauliek),.5,1.,.1); Play(E::drum_fill,.45,1.,1.5); break;
        case Say::Beep: Play(E::warn_beep,.42,1.+.12*N.which); if(N.which==0) Play(bIn?E::kids_scream:E::crowd_murmur,.30,1.1,.5); break;
        case Say::Shot: {
            // Out: a bang of wind, paper and dust out of the roof, and the balls go along.
            Play(KlankOf(TEXT("wind_knal"),E::raket_druk),.6,1.); Play(E::boost_whoosh,.9,.8); Play(E::kids_scream,.5,1.1,.1); Play(E::fanfare_hero,.35,1.,.6); Play(E::crowd_cheer,.40,1.,.5); Wreck.Jolt=FMath::Max(Wreck.Jolt,(bIn?.22:.12)*FMath::Clamp(1.2-Far/80.,0.,1.));
            const FVector Roof(Q_::CX,Q_::CY,Ground+Q_::Top+.6);
            if(Far<900.) { Toon(EToon::Confetti,Roof+FVector(0.,0.,3.),4.5); Toon(EToon::Glitter,Roof+FVector(0.,0.,6.),4.); for(int i=0;i<44;i++) { const double A=Any(0.,2.*PI),R=Any(0.,3.6); Effects.Emit(Roof+FVector(R*FMath::Cos(A),R*FMath::Sin(A),Any(-2.,1.)),FVector(FMath::Cos(A)*Any(.5,3.5),FMath::Sin(A)*Any(.5,3.5),Any(9.,24.)),i%3?Pigment(0xf4f8fa,.5f):Pigment(0xffd24a,.7f),Mask::Smoke,Any(1.4,2.6),Any(.5,1.1),1.1,-.4,Any(-1.,1.)); } }
            for(int k=0;k<4;k++) if(S.Ball[k]) { S.bAway[k]=true; S.V[k]=FVector(Any(-2.,2.),Any(-2.,2.),Any(24.,33.)); }
            break; }
        case Say::In: Play(E::whoosh,.45,.8); Play(E::surface_up,.25,1.2,.1); Play(E::kids_yay,.30,1.15,.7); break;
        case Say::Flip: Play(E::whoosh,.34,1.2+.12*(N.which%3)); if(N.which%3==2) Play(E::magic_sparkle,.30,1.2,.1); if(N.which%3==0) Play(E::kids_yay,.34,1.2,.2); Toon(EToon::Glitter,P,.9); break;
        case Say::Bump: Play(E::kussen,.35,1.2); Play(E::boing,.22,1.5,.03); break;
        case Say::Meet: Play(E::samen_highfive,.55); Play(E::samen_giechel,.40,1.,.25); Toon(EToon::Hartjes,P,1.6); Toon(EToon::Confetti,P,.9); break;
        case Say::Out: if(N.which) { Play(E::whoosh,.3,.7); Play(E::landing_thud,.2,1.4,.15); } else { Play(E::wind_gusts,.4,1.2); Play(E::kids_yay,.5,1.1,.2); } break;
        default: break;
        }
    }

    // ---- The lids: seen from far away as well.
    const double Open=Q.Open(); if(FMath::Abs(Open-S.Open)>1e-4) { S.Open=Open; for(int k=0;k<2;k++) if(S.Lid[k]) S.Lid[k]->SetWorldRotation(FQuat(FVector::UpVector,k?PI:0.)*FQuat(FVector::RightVector,-FMath::DegreesToRadians(104.)*Open)); }
    // By day the lamps of the street are off and the sun does not come in here: then the great lamps under the roof burn. They reach no further than the walls.
    const bool bLamps=bNear && Far<110. && Game.weather.Night()<.97;
    if(bLamps && !S.Day[0]) for(int k=0;k<2;k++) {
        auto* Lamp=NewObject<UPointLightComponent>(this); Lamp->SetupAttachment(RootComponent); Lamp->SetMobility(EComponentMobility::Movable); Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetAttenuationRadius(2300.f); Lamp->SetSourceRadius(60.f);
        Lamp->SetCastShadows(false); Lamp->SetLightColor(k?FLinearColor(1.f,.95f,.86f):FLinearColor(1.f,.90f,.74f)); Lamp->RegisterComponent(); Lamp->SetWorldLocation((k?FVector(Q_::X,Q_::Y+9.5,Ground+13.5):FVector(Q_::CX,Q_::CY+.5,Ground+15.))*100.); S.Day[k]=Lamp;
    }
    if(S.Day[0]) { const double Gives=IslandTune(TEXT("windlamp"),520.)*(1.-Game.weather.Night())*FMath::SmoothStep(0.,1.,(110.-Far)/25.); for(auto* Lamp:S.Day) { if(Lamp->IsVisible()!=bLamps) Lamp->SetVisibility(bLamps); if(bLamps) Lamp->SetIntensity(float(Gives)); } }
    if(!bNear) return;

    // ---- The fans: the harder it blows, the faster; the wheel turns on with every pull and comes to rest.
    const double Want=F>=0.?FMath::Lerp(5.2,8.6,FMath::Clamp(F/Q_::Siren,0.,1.)):1.4+.95*Q.power; S.Speed+=(Want-S.Speed)*(1.-FMath::Exp(-1.6*Dt)); S.Turn=FMath::Fmod(S.Turn+S.Speed*3.*Dt,2.*PI);
    if(S.Fan[0]) S.Fan[0]->SetWorldRotation(FQuat(FVector::UpVector,S.Turn)); for(int k=1;k<3;k++) if(S.Fan[k]) S.Fan[k]->SetWorldRotation(FQuat(FVector::ForwardVector,-.5*PI)*FQuat(FVector::UpVector,(k==1?1.:-1.)*S.Turn*1.2));
    S.SpinV-=(S.SpinV*2.4+0.)*Dt; S.Spin=FMath::Fmod(S.Spin+S.SpinV*Dt,2.*PI); if(S.Wheel) S.Wheel->SetWorldRotation(FQuat(FVector::RightVector,-S.Spin));
    // The rings and the lamps: as many as it blows hard; all of them blink while the siren sounds.
    S.Pulse+=Dt; for(int k=0;k<4;k++) { const bool Lit=F>=0.?FMath::Fmod(F*(3.+2.*F)+k*.25,1.)<.55:k<Q.power; See(S.Ring[k],Lit); See(S.Lamp[k],Lit); if(S.Ring[k] && Lit) { const double Jump=k==Q.power-1?1.+.10*FMath::Exp(-5.*S.Pulse)*FMath::Cos(18.*S.Pulse):1.; S.Ring[k]->SetWorldScale3D(FVector(1.,1.,1.)*Jump); } }
    if(Dt<=0.) return;
    Sounds.Hold(KlankOf(TEXT("wind_tunnel"),E::wind_fast),(bIn?.34:.30*Loud(48.))*(.55+.12*Q.power+(F>=0.?.35:0.)),.62+.13*Q.power+(F>=0.?.16*F:0.)); if(Far<60.) Sounds.Hold(E::lift_hum,.12*Loud(60.),.8+.12*S.Speed);

    // ---- The balls on the wind: each looks for its own height, they push each other and whoever floats there.
    const FVector Him=bIn?Of(Q.at):FVector(1e6);
    for(int k=0;k<4;k++) {
        auto* One=S.Ball[k]; if(!One) continue; FVector& P=S.At[k]; FVector& V=S.V[k]; const double Small=k==3?.8:1.;
        if(S.bAway[k]) {
            // In the sky and down again somewhere; it is back in the tube when nobody looks up any more.
            V.Z-=9.*Dt; V*=FMath::Exp(-.35*Dt); if(P.Z>Q_::Floor+18.) V+=FVector(2.4,.7*(k-1.5),0.)*Dt; else { V.X=(Q_::CX-P.X)*3.; V.Y=(Q_::CY-P.Y)*3.; if(V.Z<0. && F<0.) { S.bAway[k]=false; P=Mid+FVector(0.,0.,4.+k); V=FVector::ZeroVector; } } P+=V*Dt;
            if(P.Z<Q_::Floor+24. && V.Z<0. && FVector::Dist2D(P,Mid)>4.) { Toon(EToon::Pof,P,.7); S.bAway[k]=false; P=Mid+FVector(.6*k-1.,.4,.6); V=FVector(0.,0.,3.); }
        } else {
            const double Aim=Q_::Net+.5+Q_::Rises(Q.power)*(.55+.17*k)+.5*FMath::Sin(T*(.9+.2*k)+k*2.); FVector A((Q_::CX-P.X)*.9+2.6*FMath::Sin(T*1.3+k*1.9),(Q_::CY-P.Y)*.9+2.6*FMath::Cos(T*1.1+k*2.3),(Aim-P.Z)*6.);
            for(int j=0;j<4;j++) if(j!=k && !S.bAway[j]) { const FVector D=P-S.At[j]; const double L=D.Size(); if(L<1. && L>.01) A+=D/L*(1.-L)*46.; }
            { const FVector D=P-Him; const double L=D.Size(); if(L<1.25 && L>.01) { A+=D/L*(1.25-L)*70.; if(V.Size()<2. && L<.95) Sounds.Play(E::boing,.18,0.,Any(1.4,1.9)); } }
            V+=(A-V*1.8)*Dt; P+=V*Dt; const FVector2D Off(P.X-Q_::CX,P.Y-Q_::CY); if(const double R=Off.Size(),Most=Q_::R-.55;R>Most) { P.X=Q_::CX+Off.X/R*Most; P.Y=Q_::CY+Off.Y/R*Most; const double Hard=(V.X*Off.X+V.Y*Off.Y)/R; if(Hard>0.) { V.X-=Off.X/R*Hard*1.7; V.Y-=Off.Y/R*Hard*1.7; } } P.Z=FMath::Max(P.Z,Q_::Net+.42);
        }
        One->SetWorldLocationAndRotation(P*100.,FQuat(FVector(.3,.8,.5).GetSafeNormal(),T*(.8+.3*k)+k)); if(One->GetComponentScale().X!=float(Small)) One->SetWorldScale3D(FVector(Small));
    }
    // ---- The wind itself: white streaks that shoot up through the glass, denser as it blows harder; round him they bend aside.
    if(Far<70. && T>=S.NextStreak) {
        S.NextStreak=T+(F>=0.?.012:.075-.012*Q.power); const double A=Any(0.,2.*PI),R=Q_::R*FMath::Sqrt(Any(.02,.86)),Fast=F>=0.?17.:6.+2.2*Q.power; const FVector P(Q_::CX+R*FMath::Cos(A),Q_::CY+R*FMath::Sin(A),Q_::Net+Any(.0,3.));
        Effects.Emit(P,FVector(-FMath::Sin(A)*.8,FMath::Cos(A)*.8,Fast),Pigment(0xf2fbff,.42f),Mask::Glint,(Q_::High_-3.)/Fast*Any(.6,1.),float(Any(.05,.10)),0.f,0.f,0.f);
        if(F>=0. && FMath::FRand()<.4) Effects.Emit(P,FVector(0.,0.,Fast),Pigment(0xffd24a,.8f),Mask::Glint,.6,.10f,0.f,0.f,0.f);
        if(bIn && Q.with>=0 && FMath::FRand()<.25) Effects.Emit(Him+FMath::VRand()*.9,FMath::VRand()*.6+FVector(0.,0.,1.5),Pigment(0xffd86a,.95f),Mask::Glint,.8,.09f,-.02f,0.f,0.f);
    }
}

// The lens. Outside the glass, a little under him, so that he sees how high he is; and it goes round the tube with his hand. When the siren sounds it glides in
// under him and looks up past him at the roof that opens; and when it blows he is gone, and the lens goes up after him.
void AIslandPilot::WindhalCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov)
{
    using namespace windhalshow; auto& W=WerfShow; auto& S=W.Waait; const auto& Q=Game.werf.wind; const FVector Him=Of(Q.at); const double F=Q.Fires();
    const double A=.5*PI+.30+W.LookX,Up=F>=0.?FMath::SmoothStep(.35,1.75,F):0.,High=FMath::Max(Q_::Floor+1.25,Q_::Net+.9+(Him.Z-Q_::Net)*.72-W.LookY*5.);
    const FVector Beside(Q_::CX+8.9*FMath::Cos(A),Q_::CY+8.9*FMath::Sin(A),High),Below(Q_::CX+.9*FMath::Cos(A),Q_::CY+.9*FMath::Sin(A),FMath::Max(Q_::Net+.55,Q.shot>=0.?Him.Z-8.:0.));
    const FVector Goal=FMath::Lerp(Beside,Below,Up),Look=FMath::Lerp(FVector(FMath::Lerp(Q_::CX,Him.X,.65),FMath::Lerp(Q_::CY,Him.Y,.5),Him.Z+.35),Him+FVector(0.,0.,.4),Up);
    if(bFresh) { S.Eye=FVector(W.From.X*.01,W.From.Y*.01,W.From.Z*.01); if(FVector::Dist(S.Eye,Goal)>16.) S.Eye=Goal; S.EyeV=FVector::ZeroVector; S.Aim=Him; S.AimV=FVector::ZeroVector; }
    Spring(S.Eye,S.EyeV,Goal,Q.shot>=0.?9.:Up>0.?4.2:3.,Dt); Spring(S.Aim,S.AimV,Look,Q.shot>=0.?16.:6.,Dt);
    // Straight up there is no right and left: the top of the picture stays where it was, away from the door.
    const FVector Way=(S.Aim-S.Eye).GetSafeNormal(),Top=FMath::Lerp(FVector::UpVector,FVector(-FMath::Cos(A),-FMath::Sin(A),.25),Up); Eye=S.Eye*100.; Turn=FRotationMatrix::MakeFromXZ(Way,Top).ToQuat(); Fov=FMath::Lerp(74.,96.,Up);
}
