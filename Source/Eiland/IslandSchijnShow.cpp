// The great lamps, drawn and heard: the bear with one eye that turns with him, the wheel with its eight glasses, the beam, and the picture on the clouds that stands
// upright for whoever looks up, wherever he is. Two pictures that meet dance round each other, and the sky sets off one of them as fireworks.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "IslandVuurshow.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace schijnshow
{
using Q_=Schijn;
constexpr double Radius=46.;                                              // of a picture, metres
const int Tint[Q_::Pictures]={0x8fd0ff,0xffdf7a,0xff86ac,0xf2f6ff,0xffcf94,0xa2f0b0,0xcfa4ff,0xffc678};
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
FVector Of(const Q_::V& P) { return FVector(P.x,P.y,P.z); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
void Spring(double& At,double& Speed,double Goal,double Hard,double Damp,double Dt) { for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double H=FMath::Min(Left,1./120.); Speed+=((Goal-At)*Hard*Hard-Speed*2.*Hard*Damp)*H; At+=Speed*H; Left-=H; } }
}

void AIslandPilot::AnimateSchijn(double Dt)
{
    using namespace schijnshow; using E=ESound; using Say=Q_::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Lampen; const auto& Q=Game.werf.schijn; if(!S.bReady) return;
    if(S.bAim && Game.werf.on!=Werf::Beam) { S.bAim=false; ViewPitch=FMath::Min(ViewPitch,.05); }          // the lens behind him does not look that far up
    const FVector Eye=Camera->GetComponentLocation()*.01; const double T=Game.time,Night=Game.weather.Night(),Rain=FMath::Clamp(Game.weather.rain,0.,1.); const bool bWorld=!bGarage && !bDress;
    const double Dancing=Q.one>=0?FMath::SmoothStep(.35,1.8,Q.together):0.; S.Dance=FMath::Fmod(S.Dance+Dt*(.55+.35*Dancing),2.*PI); int Lit=0;
    for(int i=0;i<Q_::Lamps;i++) {
        auto& L=S.Of[i]; const auto& P=Q.lamps[size_t(i)]; const auto& F=Q_::Feet[i]; const FVector Mid(F.x,F.y,F.z+Q_::Axle); const double Far=FVector::Dist(Eye,Mid); const bool bUp=bWorld && Far<700.;
        // The bear itself.
        const FRotator Way(FMath::RadiansToDegrees(P.pitch),FMath::RadiansToDegrees(P.yaw),0.); const FTransform Head(Way,Mid*100.);
        const double Goal=P.picture*45.; if(L.Holds<0) { L.Turn=Goal; } const double Off=FRotator::NormalizeAxis(Goal-L.Turn); Spring(L.Turn,L.TurnV,L.Turn+Off,17.,.55,Dt); if(FMath::Abs(L.Turn)>720.) L.Turn=FMath::Fmod(L.Turn,360.);
        if(bUp || L.bUp!=bUp) {
            if(L.Fork) L.Fork->SetWorldRotation(FRotator(0.,Way.Yaw,0.)); if(L.Head) L.Head->SetWorldTransform(Head);
            if(L.Glass) L.Glass->SetWorldTransform(Head); if(L.Wheel) L.Wheel->SetWorldTransform(FTransform(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(L.Turn)),FVector(-66.,0.,80.))*Head); L.bUp=bUp;
        }
        const bool bLit=bWorld && P.lit>.01 && SpaceSky<.5; See(L.Glass,bLit && bUp);
        // The beam: soft, wider towards the sky; a wink when another glass comes before the lamp.
        const double Wink=P.slide<.32?FMath::Abs(FMath::Cos(PI*FMath::Clamp(P.slide/.32,0.,1.))):1.; FLinearColor Dye=FMath::Lerp(FLinearColor(1.f,.95f,.84f),Pigment(Tint[P.picture]),.55f);
        if(Dancing>0. && (i==Q.one || i==Q.two)) Dye=FMath::Lerp(Dye,FLinearColor::MakeFromHSV8(uint8(FMath::Fmod(T*60.+(i==Q.one?0.:128.),256.)),150,255),float(.7*Dancing));
        const bool bBeam=bLit && Far<9000.; See(L.Beam,bBeam); const double Long=Q.Far(i);
        if(bBeam && L.Beam) {
            const FVector From=Of(Q.From(i)); L.Beam->SetWorldTransform(FTransform(Way,From*100.,FVector(Long,.75+Q_::Wide*Long*1.8,.75+Q_::Wide*Long*1.8)));
            if(L.BeamSkin) { const auto D=Q.Way(i); L.BeamSkin->SetVectorParameterValue(TEXT("Axis"),FLinearColor(float(D.x),float(D.y),float(D.z))); L.BeamSkin->SetVectorParameterValue(TEXT("Tint"),Dye); L.BeamSkin->SetScalarParameterValue(TEXT("Power"),float(P.lit*Wink*(1.+.5*Rain))); }
        }
        // The picture: a spring lets it pop up; it breathes like something on a cloud, and always stands upright for him who looks.
        const bool bSky=bLit && (P.shown>.01 || L.Big>.02) && Q.Paints(i); Spring(L.Big,L.BigV,Q.Paints(i) && P.shown>.05 && P.slide>.16?1.:0.,9.,.42,Dt); if(L.Big<0.) L.Big=L.BigV=0.;
        if(bSky && L.Sky) {
            if(L.Holds!=P.picture && (P.slide>.16 || L.Holds<0)) { L.Holds=P.picture; if(S.Drawing[P.picture]) L.Sky->SetStaticMesh(S.Drawing[P.picture]->GetStaticMesh()); }
            FVector Place=Of(Q.Sky(i)); double Size=Radius*(1.+.35*FMath::Clamp((FVector::Dist(Eye,Place)-900.)/3500.,0.,1.5)),Tilt=3.*FMath::Sin(T*.5+i);
            if(Dancing>0. && (i==Q.one || i==Q.two)) {
                const FVector Heart=(Of(Q.Sky(Q.one))+Of(Q.Sky(Q.two)))*.5,Look=(Heart-Eye).GetSafeNormal(),Right=FVector::CrossProduct(FVector::UpVector,Look).GetSafeNormal(),Up=FVector::CrossProduct(Look,Right); const double A=S.Dance*2.+(i==Q.one?0.:PI),W=Size*.98;
                Place=FMath::Lerp(Place,Heart+Right*W*FMath::Cos(A)+Up*W*.62*FMath::Sin(A),Dancing); Tilt+=16.*Dancing*FMath::Sin(T*3.2+(i==Q.one?0.:PI)); Size*=1.+.10*Dancing*FMath::Abs(FMath::Sin(T*3.2));
            }
            const FVector To=(Place-Eye).GetSafeNormal(); const FQuat Faces=FRotationMatrix::MakeFromXZ(To,FVector::UpVector).ToQuat()*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Tilt));
            const double Full=Size*FMath::Max(.02,L.Big)*(1.+.018*FMath::Sin(T*1.3+i*2.)); L.Sky->SetWorldTransform(FTransform(Faces,Place*100.,FVector(1.,Full,Full))); L.Place=Place;
            if(L.SkySkin) { L.SkySkin->SetScalarParameterValue(TEXT("Power"),float(FMath::Clamp(L.Big,0.,1.15)*P.lit*(1.+.9*Dancing*FMath::Square(FMath::Sin(T*3.2))))); L.SkySkin->SetScalarParameterValue(TEXT("Phase"),float(i*3.7)); }
        }
        L.bSky=bSky && L.Big>.3; Lit+=L.bSky; See(L.Sky,bSky && L.Big>.02);
        // It hums while it burns, and moths of light turn in the beam.
        if(bLit && Far<26.) Sounds.Hold(E::lift_hum,.05*P.lit*(1.-Far/26.),1.7);
        if(bLit && Far<60. && Dt>0. && Night>.3 && FMath::FRand()<Dt*7.) { const FVector D=Of(Q.Way(i)),B=Mid+D*FMath::FRandRange(3.,16.)+FMath::VRand()*.5; Effects.Emit(B,FMath::VRand()*.35+D*.3,FLinearColor(1.f,.95f,.78f,.6f),Mask::Glint,FMath::FRandRange(.7f,1.6f),.05f,.02f,-.05f,0.f); }
    }

    S.Lit=Lit;

    // ---- What happened.
    const auto Loud=[&](const FVector& At,double Near) { return FMath::Clamp(1.15-FVector::Dist(Eye,At)/Near,0.,1.); };
    const auto Voice=[&](int Picture,double L) {
        switch(Picture) {
        case Q_::Whale: Sounds.Play(E::whale_song,.38*L,0.,1.25,.12); break;
        case Q_::Star: Sounds.Play(E::chime_star,.42*L,0.,1.,.10); break;
        case Q_::Heart: Sounds.Play(E::magic_sparkle,.40*L,0.,1.1,.10); break;
        case Q_::Rocket: Sounds.Play(E::vuur_woesj,.40*L,0.,1.1,.10); break;
        case Q_::Dog: Sounds.Play(E::dog_bark,.42*L,0.,1.1,.10); break;
        case Q_::Dino: Sounds.Play(E::dino_glad,.40*L,0.,1.1,.10); break;
        case Q_::Octo: Sounds.Play(KlankOf(TEXT("haven_octopus"),E::bubbles),.46*L,0.,1.,.10); break;
        default: Sounds.Play(E::level_up,.36*L,0.,1.,.10); break;
        }
    };
    if(Q.events-S.Heard>16) S.Heard=Q.events-16;
    for(;S.Heard<Q.events;S.Heard++) {
        const auto& R=Q.ring[size_t(S.Heard&15)]; const FVector At(R.x,R.y,R.z);
        switch(R.what) {
        case Say::On: { const double L=R.his?1.:Loud(At,90.); if(L>.02) { Sounds.Play(KlankOf(TEXT("schijn_aan"),E::stadion_licht),.55*L,0.,1.); Voice(R.which,L); } break; }
        case Say::Slide: { const double L=R.his?1.:Loud(At,90.); if(L>.02) { Sounds.Play(KlankOf(TEXT("schijn_glas"),E::blok_klik),.55*L,0.,1.); Sounds.Play(E::camera_flash,.18*L,0.,1.4,.06); Voice(R.which,L); } break; }
        case Say::Catch: {                                                 // somebody walks, drives or flies into the light
            const double L=R.his?1.:Loud(At,140.); if(L>.02) Sounds.Play(E::chime_star,.34*L,0.,1.3+.1*(Q.caught%4)); if(FVector::Dist(Eye,At)<700.) Toon(EToon::Glitter,At+FVector(0.,0.,.4),R.which==Q_::Friends && Game.active==Foot?1.1:2.2); break; }
        case Say::Meet: Sounds.Play(KlankOf(TEXT("schijn_dans"),E::chime_win),.5*(R.his?1.:Loud(At,1500.)),0.,1.); Sounds.Play(E::kids_yay,.30*(R.his?1.:Loud(At,700.)),0.,1.,.35); S.NextBang=T+.7; S.Bangs=0; break;
        }
    }
    // Together: every time another firework between the two, first their own pictures in sparks.
    if(Q.one>=0 && Q.together>.4 && Dt>0.) {
        const FVector Heart=(Of(Q.Sky(Q.one))+Of(Q.Sky(Q.two)))*.5; const double Far=FVector::Dist(Eye,Heart);
        if(T>=S.NextBang && Far<4000. && S.Bangs<40) {
            using namespace vuur; static const int Draws[Q_::Pictures]={-1,vuur::Star,vuur::Heart,vuur::Rocket,-1,vuur::Dino,-1,vuur::Crown}; const int n=S.Bangs++; S.NextBang=T+(n<3?1.1:FMath::FRandRange(1.5,2.8));
            Shell B; const int Own=Draws[Q.lamps[size_t(n&1?Q.two:Q.one)].picture]; const double A=n*2.4; B.kind=n<6 && Own>=0?Soort::Figure:n%4==1?Soort::Rings:n%4==2?Soort::Willow:n%4==3?Soort::Saturn:Soort::Chrysanthemum; B.picture=FMath::Max(0,Own);
            B.born=T+.02; B.x=Heart.X+(n<2?0.:70.*FMath::Cos(A)); B.y=Heart.Y+(n<2?0.:70.*FMath::Sin(A)); B.z=Heart.Z+(n<2?0.:18.*FMath::Sin(A*1.7)); B.size=B.kind==Soort::Figure?.62:.55+.2*FMath::FRand(); B.one=int(FMath::RandRange(0,Dyes-1)); B.two=int(FMath::RandRange(0,Dyes-1)); B.seed=uint32(n*7919+Q.meets*131+1); LightShell(B,T);
        }
    }
    // Whoever stands in the light glitters.
    if(Dt>0. && T>=S.NextGlint) {
        S.NextGlint=T+.07; for(int who=0;who<=Q_::Friends;who++) if(Q.bathes[size_t(who)]>=0.) {
            const Pose& Me=Game.Player(); if(who<Q_::Friends && who>=int(Game.werf.others.size())) continue; const FVector At=who==Q_::Friends?FVector(Me.x,Me.y,Me.z):FVector(Game.werf.others[size_t(who)].x,Game.werf.others[size_t(who)].y,Game.werf.others[size_t(who)].z); if(FVector::Dist(Eye,At)>500.) continue;
            const double Wide=who==Q_::Friends && Game.active!=Foot?1.7:.6,A=FMath::FRandRange(0.,2.*PI); Effects.Emit(At+FVector(Wide*FMath::Cos(A),Wide*FMath::Sin(A),FMath::FRandRange(.1,1.7)),FVector(0.,0.,FMath::FRandRange(.2,.7)),FLinearColor(1.f,.92f,.62f,.95f),Mask::Glint,FMath::FRandRange(.5f,1.f),FMath::FRandRange(.05f,.12f),-.02f,-.1f,0.f);
        }
    }
}

// Behind the bear and a little to the right of it, low over the ground: he looks along the beam to his picture.
void AIslandPilot::SchijnCamera(double,bool,FVector& Eye,FQuat& Turn,double& Fov)
{
    using namespace schijnshow; auto& W=WerfShow; const auto& Q=Game.werf.schijn; const int i=FMath::Max(0,Q.mine); const auto& F=Q_::Feet[i];
    const double Pitch=FMath::RadiansToDegrees(W.LookY),Yaw=FMath::RadiansToDegrees(W.LookX); const FVector Ahead=FRotator(Pitch*.42,Yaw,0.).Vector(),Right=FRotationMatrix(FRotator(0.,Yaw,0.)).GetUnitAxis(EAxis::Y);
    FVector At=FVector(F.x,F.y,F.z+Q_::Axle)-Ahead*5.4+Right*1.25+FVector(0.,0.,1.15); At.Z=FMath::Max(At.Z,F.z+.75); Eye=At*100.; Turn=FRotator(Pitch,Yaw,0.).Quaternion(); Fov=84.; W.Lampen.bAim=true;
}
