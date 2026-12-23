// The space station "Sterrenhuis", everything that floats there, the sledge for two and the moon with its mice, drawn and heard. Where it all is comes from
// Game.ruimte (IslandRuimte.cpp, without the engine). Here are the light in the rooms, the skins of light in the doors that ripple when he goes through, the
// pearls of a ball of water, the dust that falls as on the moon, the prints of his boots that stay, and the picture: always inside the walls he sees.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "IslandView.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace ruimteshow
{
constexpr double Sx=Spaceport::StationX,Sy=Spaceport::StationY,Sz=Spaceport::StationZ,Mx=Ruimte::MoonX,My=Ruimte::MoonY,Mz=Ruimte::MoonZ;
constexpr int Prints=260,Bitten=24,Mouses=Ruimte::MouseCount;
constexpr int Colours[]={0xfff0d8,0xff5a3a,0x58d08a,0x58a8ff,0xff7ad8};                                  // the lamps of the play room
FLinearColor Shade(int C,float A=1.f) { FLinearColor L=FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); L.A=A; return L; }
FVector Up(double x,double y)                                                                            // which way is up on the ground of the moon
{
    const double e=.35; return FVector(Ruimte::Moon(x-e,y)-Ruimte::Moon(x+e,y),Ruimte::Moon(x,y-e)-Ruimte::Moon(x,y+e),2.*e).GetSafeNormal();
}
FQuat Along(const FVector& Normal,double Yaw) { return FRotationMatrix::MakeFromZX(Normal,FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)).ToQuat(); }
}

// What E does up there. Nullptr: he is not up there.
const TCHAR* AIslandPilot::RuimteWords() const
{
    if(Game.space.trip!=Spaceport::Floating) return nullptr;
    switch(Game.ruimte.Near(Game)) {
    case Ruimte::Offer::Sledge: return TEXT("Ruimteslee!");
    case Ruimte::Offer::Off: return TEXT("Uitstappen");
    case Ruimte::Offer::Lights: return TEXT("Lichtjes!");
    case Ruimte::Offer::Flag: return TEXT("Vlag planten!");
    case Ruimte::Offer::Bite: return TEXT("Happen!");
    case Ruimte::Offer::Home: return TEXT("Naar huis");
    case Ruimte::Offer::Zoef: return TEXT("Zoef!");
    default: return TEXT("");
    }
}

FTransform AIslandPilot::RuimteSled() const
{
    const auto& Q=Game.ruimte.sledge; const double Hang=Q.stands || Q.v>2.?0.:.06*FMath::Sin(Game.time*.8);
    return FTransform(FRotator(FMath::RadiansToDegrees(Q.pitch),FMath::RadiansToDegrees(Q.yaw),FMath::RadiansToDegrees(Q.lean)),FVector(Q.x,Q.y,Q.z-.25+Hang)*100.);
}
FTransform AIslandPilot::RuimteSeat(int Which) const { return FTransform(FQuat(FVector::RightVector,FMath::DegreesToRadians(-6.)),FVector(Which?-66.:24.,0.,50.))*RuimteSled(); }

void AIslandPilot::RuimteEvents(double Dt)
{
    using namespace ruimteshow; using S_=Ruimte::Say; using E=ESound; using Mask=EIslandMask;
    auto& S=Ster; const auto& R=Game.ruimte; auto& Dice=Effects.Random; const Pose& Me=Game.Player(); const FVector Ear(Me.x,Me.y,Me.z+.6);
    const int Size=int(R.ring.size()); S.Heard=FMath::Clamp(S.Heard,FMath::Max(0,R.events-Size),R.events);
    const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    for(;S.Heard<R.events;S.Heard++) {
        const auto& V=R.ring[size_t(S.Heard%Size)]; const FVector At(V.x,V.y,V.z); const double Away=FVector::Dist(At,Ear),K=FMath::Clamp(1.15-Away/45.,0.,1.); if(Dt<=0. || K<=0.) continue;
        const auto Play=[&](E Which,double Gain,double Rate) { Sounds.Play(Which,Gain*K,0.,Rate*Any(.94,1.06)); };
        const auto Kind=V.which>=0 && V.which<int(R.things.size())?R.things[size_t(V.which)].kind:Ruimte::Ball;
        switch(V.what) {
        case S_::Bump:
            if(V.which<0) { Play(E::landing_thud,.25+.4*V.size,1.5); S.Bump=FMath::Max(S.Bump,V.size*.6); }
            else Play(Kind==Ruimte::Ball?E::boing:Kind==Ruimte::Duck?E::duck_quack:E::pop,.10+.3*V.size,Kind==Ruimte::Ball?1.35:1.1);
            break;
        case S_::Push:
            // Each of them says something of its own.
            switch(Kind) {
            case Ruimte::Ball: Play(E::boing,.3+.4*V.size,1.); break;
            case Ruimte::Duck: Play(E::duck_quack,.7,1.25); break;
            case Ruimte::Star: Play(E::magic_sparkle,.6,1.2); for(int i=0;i<14;i++) Effects.Emit(At,Dice.GetUnitVector()*Any(.4,1.8),FLinearColor(1.f,.85f,.3f,1.f),Mask::Core,1.6,.04,.1,0.); break;
            case Ruimte::Helper: Play(E::radio_beep,.6,Any(.8,1.5)); Play(E::ding,.3,1.6); break;
            case Ruimte::Bear: Play(E::poof_new,.4,1.4); break;
            case Ruimte::Banana: Play(E::pop,.6,1.6); break;
            default: Play(E::pop,.35+.3*V.size,.9); break;
            }
            break;
        case S_::Burst:
            Play(E::splash_small,.8,1.2); Play(E::bubbles,.5,1.5);
            for(int i=0;i<90;i++) { const FVector W=Dice.GetUnitVector(); Effects.Emit(At+W*V.size*.35,W*Any(.3,2.6)+FVector(Me.x-At.X,Me.y-At.Y,0.)*-.2,FLinearColor(.75f,.9f,1.f,.9f),Mask::Drop,Any(2.5,6.),Any(.02,.07),0.,0.); }
            break;
        case S_::Glow: S.Pulse=1.; Play(E::chime_star,.6,1.); Play(E::level_up,.35,1.2); for(int i=0;i<40;i++) Effects.Emit(At+Dice.GetUnitVector()*Any(1.,5.),Dice.GetUnitVector()*.4,Shade(Colours[FMath::Clamp(V.which,0,4)]),Mask::Halo,2.6,.05,.1,0.); break;
        case S_::Aboard: Play(E::metal_clank,.3,1.5); Play(E::door_slide,.35,1.5); break;
        case S_::Hop: Play(E::whoosh,.35,1.3); break;
        case S_::Puff: {
            // A puff out of the pack on his back; each in a row a little higher and in a colour of its own, the third with a whoop and stars all round.
            const int Turn_=(V.which+2)%3; const bool bBig=Turn_==2; const FVector Way=FVector(Game.space.vx,Game.space.vy,Game.space.vz).GetSafeNormal();
            Play(E::whoosh,.3,1.05+.16*Turn_); Play(KlankOf(TEXT("ruimte_puf"),E::poof_new),.55,.95+.14*Turn_); if(bBig) { Play(E::kids_yay,.35,1.15); Play(E::magic_sparkle,.5,1.1); }
            for(int i=0;i<(bBig?46:26);i++) { const FVector W=Dice.GetUnitVector(); Effects.Emit(At+W*.12,Way*-Any(1.6,4.6)+W*Any(.2,1.1),i%3?FLinearColor(.92f,.96f,1.f,.75f):Shade(Colours[1+(Turn_+i)%4],.8f),Mask::Smoke,Any(.6,1.3),Any(.05,.10),.55,0.); }
            if(bBig) for(int i=0;i<36;i++) Effects.Emit(FVector(Me.x,Me.y,Me.z+.6)+Dice.GetUnitVector()*.5,Dice.GetUnitVector()*Any(.8,2.6),Shade(Colours[1+i%4]),Mask::Core,Any(1.,2.2),.045,.08,0.);
            break; }
        case S_::Touch: {
            Play(E::landing_thud,.3+.4*V.size,.75); const FVector N=Up(V.x,V.y); const bool bCheese=FVector::Dist2D(At,FVector(Mx+Ruimte::CheeseX,My+Ruimte::CheeseY,0.))<23.;
            for(int i=0;i<int(18+34*V.size);i++) { const double A=Dice.FRand()*2.*PI,W=Any(.6,2.4)*(.5+V.size); Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*.25+N*.05,FVector(FMath::Cos(A),FMath::Sin(A),0.)*W+N*Any(.4,1.7),bCheese?FLinearColor(.95f,.76f,.25f,.8f):FLinearColor(.62f,.61f,.58f,.7f),Mask::Smoke,Any(1.1,2.2),.05,.22,1.6,Any(-1.,1.)); }
            break; }
        case S_::Squeak: Play(E::dino_peep,.55,2.1); for(int i=0;i<8;i++) Effects.Emit(At,FVector(Any(-.7,.7),Any(-.7,.7),Any(.6,1.6)),FLinearColor(.95f,.76f,.25f,.8f),Mask::Smoke,1.2,.05,.1,1.6); break;
        case S_::Flag: S.Planted=0.; Play(E::fanfare_hero,.55,1.); Play(E::kids_yay,.4,1.); for(int i=0;i<60;i++) { const double A=Dice.FRand()*2.*PI; Effects.Emit(At+FVector(0.,0.,2.4),FVector(FMath::Cos(A)*Any(.4,2.),FMath::Sin(A)*Any(.4,2.),Any(.8,3.2)),Shade(Colours[1+i%4]),Mask::Paper,Any(3.,6.),.05,0.,1.1,Any(-5.,5.)); } break;
        case S_::Bite: {
            Play(E::dino_crunch,.55,1.3+.1*(V.which%3)); if(V.which%3==0) Voice.Say(TEXT("huis_mjam"),4.,1.); if(V.which%3==1) if(const E Choir=KlankOf(TEXT("maan_piep")); Choir!=E::Count) Play(Choir,.6,1.);
            for(int i=0;i<16;i++) Effects.Emit(At+FVector(FMath::Cos(Me.yaw),FMath::Sin(Me.yaw),1.5)*FVector(.35,.35,1.),FVector(Any(-1.,1.),Any(-1.,1.),Any(.3,1.6)),FLinearColor(1.f,.8f,.25f,1.f),Mask::Core,1.6,.035,0.,1.6);
            if(S.Bites) {
                const FVector To(V.x+FMath::Cos(Me.yaw)*.75,V.y+FMath::Sin(Me.yaw)*.75,0.); const FVector There(To.X,To.Y,Ruimte::Moon(To.X,To.Y));
                S.Bites->SetVisibility(true); const TArray<FTransform> Put{FTransform(Along(Up(To.X,To.Y),Me.yaw),There*100.)}; S.Bites->BatchUpdateInstancesTransforms(S.Bite++%Bitten,Put,Put,true,true,true);
            }
            break; }
        case S_::Dance: S.Beats=0; S.Beat=0.; Play(E::magic_sparkle,.5,1.); break;
        case S_::Membrane: if(const E Skin=KlankOf(TEXT("ruimte_vlies")); Skin!=E::Count) Play(Skin,.55,1.); else { Play(E::magic_sparkle,.35,.7); Play(E::whoosh,.3,.6); } break;
        default: break;
        }
    }
}

void AIslandPilot::AnimateRuimte(double Dt)
{
    using namespace ruimteshow; using Mask=EIslandMask;
    auto& S=Ster; const auto& R=Game.ruimte; const Spaceport& P=Game.space; const Pose& Me=Game.Player(); const double T=Game.time; auto& Dice=Effects.Random;
    const auto Show=[](USceneComponent* What,bool bOn,bool bAll=false) { if(What && What->IsVisible()!=bOn) What->SetVisibility(bOn,bAll); };
    const bool bFloats=P.trip==Spaceport::Floating,bUp=SpaceSky>0. || bFloats;
    if(S.bUp!=bUp) {
        S.bUp=bUp; Show(S.Moon,bUp,true); Show(S.Sled,bUp); Show(S.Flag,bUp && R.flag); for(auto* One:S.Items) Show(One,bUp);
        for(auto* One:{S.Mice,S.Jets}) if(One) One->SetVisibility(false);
        if(!bUp) { if(S.Steps) S.Steps->SetVisibility(false); if(S.Bites) S.Bites->SetVisibility(false); for(auto* L:S.Lamp) if(L) L->SetVisibility(false); if(S.Fill) S.Fill->SetVisibility(false); S.bLit=false; S.Heard=R.events; }
    }
    if(!bUp) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Home(Sx,Sy,Sz),Moon_(Mx,My,Mz);
    // ---- The light in the rooms: only for who is there.
    const bool bLit=bFloats && FVector::Dist(Eye,Home)<260.;
    S.Pulse=FMath::Max(0.,S.Pulse-Dt*.7);
    for(int i=0;i<FRuimteShow::Lamps;i++) if(auto* L=S.Lamp[i]) {
        if(bLit!=S.bLit) L->SetVisibility(bLit);
        if(bLit && i==3) { L->SetLightColor(FMath::Lerp(L->GetLightColor(),Shade(Colours[FMath::Clamp(R.colour,0,4)]),float(1.-FMath::Exp(-Dt*5.)))); L->SetIntensity(float(105.*(R.colour?1.5:1.)*(1.+1.2*S.Pulse+(R.colour?.18*FMath::Sin(T*2.2):0.)))); }
    }
    S.bLit=bLit;
    if(S.Fill) {
        // From over the shoulder of whoever looks. In the rooms the full glow, outside in the sun only a breath of it, on the moon and on the sledge none.
        const double Room=Ruimte::Rooms(Me.x-Sx,Me.y-Sy,Me.z+.6-Sz); const bool bFill=bLit && !R.rides && !R.walks; Show(S.Fill,bFill);
        if(bFill) { S.Fill->SetWorldLocation(Camera->GetComponentLocation()+Camera->GetComponentQuat().RotateVector(FVector(-20.,70.,95.))); S.Fill->SetIntensity(float(FMath::Lerp(2.5,9.,1.-FMath::SmoothStep(-1.,1.5,Room)))); }
    }
    // ---- The skins of light in the doors: a ripple when somebody goes through.
    static const double Gate[3][4]={{0.,-31.,0.,1.},{0.,0.,9.4,2.},{0.,34.5,0.,1.}};
    for(int i=0;i<3;i++) if(S.Light[i]) {
        const FVector At=Home+FVector(Gate[i][0],Gate[i][1],Gate[i][2]); const FVector D=FVector(Me.x,Me.y,Me.z+.6)-At; const bool bUpward=Gate[i][3]>1.5;
        if(S.Ripple[i]>1. && FMath::Abs(bUpward?D.Z:D.Y)<.5 && FMath::Square(D.X)+FMath::Square(bUpward?D.Y:D.Z)<3.2 && Dt>0. && bFloats) {
            S.Ripple[i]=0.; if(const ESound Skin=KlankOf(TEXT("ruimte_vlies")); Skin!=ESound::Count) Sounds.Play(Skin,.55); else { Sounds.Play(ESound::magic_sparkle,.35,0.,.7); Sounds.Play(ESound::whoosh,.3,0.,.6); }
            for(int k=0;k<24;k++) { const double A=k*PI/12.; const FVector Rim=bUpward?FVector(FMath::Cos(A),FMath::Sin(A),0.):FVector(FMath::Cos(A),0.,FMath::Sin(A)); Effects.Emit(At+Rim*1.5,Rim*-.5+FVector(P.vx,P.vy,P.vz)*.25,FLinearColor(.5f,1.f,.8f,.9f),Mask::Halo,1.4,.05,.1,0.); }
        }
        if(S.Ripple[i]<3.) { S.Ripple[i]+=Dt; S.Light[i]->SetScalarParameterValue(TEXT("Ripple"),float(S.Ripple[i])); }
    }
    // ---- What floats about.
    for(int i=0;i<S.Items.Num() && i<int(R.things.size());i++) if(auto* One=S.Items[i]) {
        const auto& Q=R.things[size_t(i)]; const FVector At(Q.x,Q.y,Q.z);
        const double Grow=Q.there?1.:0.,Fresh=Q.there && Q.kind==Ruimte::Water?FMath::SmoothStep(9.,10.2,Q.age):1.;
        const bool bSee=Grow>0. && FVector::DistSquared(Eye,At)<FMath::Square(420.); Show(One,bSee); if(!bSee) continue;
        FVector Size(Q.r*FMath::Max(.05,Fresh)); FQuat Turn;
        if(Q.kind==Ruimte::Water) { const double W=.05+.10*FMath::Exp(-Q.age*.6); Size*=FVector(1.+W*FMath::Sin(T*3.1+i),1.+W*FMath::Sin(T*2.6+i*2.+2.),1.+W*FMath::Sin(T*3.7+i+4.)); Turn=FQuat::Identity; }
        else if(Q.kind==Ruimte::Helper) {
            // It keeps an eye on him, hangs up and down a little, and turns head over heels after a push.
            const FVector To=FVector(Me.x,Me.y,Me.z+.6)-At; const double Roll=Q.age<1.6?FMath::SmoothStep(0.,1.6,Q.age)*2.*PI:0.;
            Turn=FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(To.GetSafeNormal().Z,-1.,1.))),-35.,35.),FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X))+7.*FMath::Sin(T*.7+i),8.*FMath::Sin(T*.9+i)).Quaternion()*FQuat(FVector::RightVector,Roll);
        } else { const FVector Pin_=FVector(FMath::Sin(i*2.1),FMath::Cos(i*3.3),.8).GetSafeNormal(); Turn=FQuat(Pin_,Q.turn)*FQuat(FVector::ForwardVector,.4*FMath::Sin(T*.23+i)); }
        One->SetRelativeTransform(FTransform(Turn,At*100.,Size));
    }
    // ---- The sledge, its flames and its trail of stars.
    if(S.Sled) {
        const auto& Q=R.sledge; const FTransform Now=RuimteSled(); S.Sled->SetRelativeTransform(Now);
        const double Gas=R.rides?FMath::Clamp(FMath::Abs(Q.v)/60.,.06,1.):0.;
        if(S.Jets) {
            Show(S.Jets,Gas>0.); S.JetsWas=S.JetsNow; const bool bLong=Gas>.6;
            for(int k=0;k<4;k++) { const double L=(.35+1.5*Gas)*(1.+.12*FMath::Sin(T*61.+k*2.)); S.JetsNow[k]=FTransform(FQuat(FVector::RightVector,PI*.5),FVector(-1.76,k&1?-.22:.22,k&2?.12:.40)*100.,FVector(.055,.055,.055*L))*Now; }
            if(Gas>0.) S.Jets->BatchUpdateInstancesTransforms(0,S.JetsNow,S.JetsWas,true,true,false);
            if(Gas>0. && Dt>0. && T>=S.NextTrail) {
                S.NextTrail=T+(bLong?.02:.05); const FVector Back=Now.TransformPosition(FVector(-190.,0.,25.))*.01;
                Effects.Emit(Back+Dice.GetUnitVector()*.2,Now.GetUnitAxis(EAxis::X)*-Dice.FRandRange(1.f,4.f)+Dice.GetUnitVector()*.4,Shade(Colours[1+int(T*8.)%4],.95f),Mask::Core,Dice.FRandRange(1.4f,3.2f),.06,.05,0.);
            }
            if(Gas>0.) { Sounds.Hold(ESound::jet_engine,.05+.10*Gas,.9+.5*Gas); Sounds.Hold(ESound::engine_electric,.10+.10*Gas,.6+.9*Gas); if(bLong) Sounds.Hold(ESound::wind_fast,.12*Gas,.6); }
            // Low over the moon it blows the dust aside.
            if(Gas>.05 && R.low<9. && T>=S.NextHum && Dt>0.) {
                S.NextHum=T+.04; const double A=Dice.FRand()*2.*PI; const FVector G(Q.x+FMath::Cos(A)*1.2,Q.y+FMath::Sin(A)*1.2,Ruimte::Moon(Q.x,Q.y)+.08);
                Effects.Emit(G,FVector(FMath::Cos(A),FMath::Sin(A),.25)*Dice.FRandRange(2.f,5.f),FLinearColor(.62f,.61f,.58f,float(.6*(1.-R.low/9.))),Mask::Smoke,1.6,.15,.5,1.4);
            }
        }
    }
    // ---- The moon.
    const double ToMoon=FVector::Dist2D(Eye,Moon_); const bool bThere=ToMoon<260. && Eye.Z>Mz-150.;
    if(S.Flag) {
        Show(S.Flag,R.flag);
        if(R.flag && S.Planted<4.) {
            // Down into the ground with a bang, and it trembles for a while.
            S.Planted+=Dt; const double Fall=FMath::Max(0.,1.-S.Planted/.28),Shake=S.Planted>.28?FMath::Exp(-(S.Planted-.28)*2.2)*FMath::Sin(S.Planted*24.)*9.:0.; const double Fx=Mx+Ruimte::FlagX,Fy=My+Ruimte::FlagY;
            S.Flag->SetRelativeLocationAndRotation(FVector(Fx,Fy,Ruimte::Moon(Fx,Fy)+Fall*Fall*1.6)*100.,FRotator(Shake*.4,-150.,Shake));
        }
    }
    if(S.Mice) {
        Show(S.Mice,bThere);
        if(bThere) {
            S.MiceWas=S.MiceNow;
            for(int i=0;i<Mouses;i++) {
                const auto& M=R.mice[size_t(i)]; const bool bDances=R.dance>0. && M.comes,bRuns=M.comes; const double Ground_=Ruimte::Moon(M.x,M.y),Hop=bRuns?FMath::Abs(FMath::Sin(M.hop*(bDances?3.2:5.)+i))*(bDances?.34:.22):0.;
                const double Peep=bRuns?0.:-.24-.62*(1.-M.out)+.03*FMath::Sin(T*3.+i*2.),Nod=bDances?18.*FMath::Sin(T*7.+i):6.*FMath::Sin(T*1.7+i*1.3);
                const FQuat Turn=FQuat(FVector::UpVector,M.yaw+(bDances?FMath::DegreesToRadians(24.)*FMath::Sin(T*3.5+i):0.))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Nod));
                S.MiceNow[i]=M.out<=.01 && !bRuns?FTransform(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.001)):FTransform(Turn,FVector(M.x,M.y,Ground_+Peep+Hop)*100.,FVector(1.35));
            }
            S.Mice->BatchUpdateInstancesTransforms(0,S.MiceNow,S.MiceWas,true,true,false);
        }
    }
    if(bFloats && R.walks) {
        // The print of every step stays: nobody sweeps the moon.
        const FVector Here(Me.x,Me.y,0.); const bool bCheese=FVector::Dist2D(Here,FVector(Mx+Ruimte::CheeseX,My+Ruimte::CheeseY,0.))<23.5;
        if(S.Steps && R.low<.05 && FVector::Dist2D(Here,S.LastStep)>.62 && Dt>0.) {
            S.LastStep=Here; S.Side=1-S.Side; const double Q=S.Side?.13:-.13,X=Me.x-FMath::Sin(Me.yaw)*Q,Y=Me.y+FMath::Cos(Me.yaw)*Q; const FVector N=Up(X,Y);
            if(!bCheese) { S.Steps->SetVisibility(true); const TArray<FTransform> Print{FTransform(Along(N,Me.yaw),FVector(X,Y,Ruimte::Moon(X,Y))*100.)}; S.Steps->BatchUpdateInstancesTransforms(S.Step++%Prints,Print,Print,true,true,true); }
            if(const ESound Boot=KlankOf(TEXT("maan_stap")); Boot!=ESound::Count) Sounds.Play(Boot,.4,0.,bCheese?1.25:1.); else Sounds.Play(ESound::snow_step,.22,0.,bCheese?1.5:.8);
            for(int i=0;i<4;i++) Effects.Emit(FVector(X,Y,Ruimte::Moon(X,Y)+.03),FVector(Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(.3f,1.1f)),bCheese?FLinearColor(.95f,.76f,.25f,.6f):FLinearColor(.62f,.61f,.58f,.5f),Mask::Smoke,1.3,.04,.12,1.6);
        }
        // The mice dance to a song of their own.
        if(R.dance>0.) {
            S.Beat-=Dt; if(S.Beat<=0. && Dt>0.) { static const int Tune_[]={0,4,7,4,5,9,7,-1,0,4,7,12,11,7,9,-1}; const int N=Tune_[S.Beats++%16]; S.Beat=.24; if(N>=0) Sounds.Play(ESound::piano_note,.45,0.,FMath::Pow(2.,(N+7)/12.)); if(S.Beats%4==1) Sounds.Play(ESound::dino_peep,.25,0.,2.3); }
        }
    }
    // Inside it hums softly.
    if(bFloats && FVector::Dist(Eye,Home)<60. && Ruimte::Rooms(Eye.X-Sx,Eye.Y-Sy,Eye.Z-Sz)<.5) { const ESound Fans=KlankOf(TEXT("ruimte_stil")); Sounds.Hold(Fans!=ESound::Count?Fans:ESound::lift_hum,Fans!=ESound::Count?.22:.05,Fans!=ESound::Count?1.:.7); }
    else if(bFloats) if(const ESound Breath=KlankOf(TEXT("ruimte_adem")); Breath!=ESound::Count) Sounds.Hold(Breath,.16);          // outside there is only his own breath
    RuimteEvents(Dt);
}

// Behind him, as far as the walls that he sees allow: the station and the moon say themselves how far away they are, so the picture never goes through one.
void AIslandPilot::RuimteCamera(double Dt)
{
    using namespace ruimteshow;
    auto& S=Ster; const auto& R=Game.ruimte; const Pose& Me=Game.Player();
    if(Game.space.trip!=Spaceport::Floating || bPhoto) { S.bRiding=false; return; }
    const FRotator Was=Camera->GetComponentRotation(); const double Room=Ruimte::Rooms(Me.x-Sx,Me.y-Sy,Me.z+.6-Sz); const bool bIn=Room<0.;
    const FVector Aim(Me.x,Me.y,Me.z+(R.rides?1.1:R.walks?1.45:.95));
    const double Want=R.rides?7.2+.045*FMath::Abs(R.sledge.v):R.walks?5.4+FMath::Min(3.,R.low*.45):bIn?3.9:5.6,Angle=(R.rides?74.+.10*FMath::Min(150.,FMath::Abs(R.sledge.v)):bIn?80.:72.)+(R.rides || R.walks?0.:9.*FMath::Exp(-R.puff*1.6));
    const bool bFresh=!S.bRiding || FVector::Dist(S.Mid,Aim)>12.;
    if(bFresh) { S.bRiding=true; S.Mid=Aim; S.Reach=Want; S.Wide=Angle; if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
    const double Soft=1.-FMath::Exp(-Dt*(R.rides?30.:18.)); S.Mid+=(Aim-S.Mid)*Soft; if(R.rides) S.Mid=Aim;
    const FRotator Look(FMath::Clamp(Was.Pitch+(R.walks || R.rides?0.:6.),-86.,80.),Was.Yaw,0.); const FVector Way=-Look.Vector();
    // Along the line backwards in steps that are as long as there is room.
    constexpr double Thick=.34; double Free=0.;
    const auto Space=[&](const FVector& V) {
        double D=Ruimte::Hull(V.X-Sx,V.Y-Sy,V.Z-Sz);
        const double X=V.X-Mx,Y=V.Y-My; if(X*X+Y*Y<FMath::Square(Ruimte::MoonEdge+60.) && V.Z>Mz-200.) D=FMath::Min(D,(V.Z-Ruimte::Moon(V.X,V.Y))*.75);
        else { const double Zed=V.Z-(Mz-Ruimte::MoonRound); D=FMath::Min(D,FMath::Sqrt(X*X+Y*Y+Zed*Zed)-Ruimte::MoonRound-3.); }
        const auto& Q=R.sledge; if(!R.rides) D=FMath::Min(D,FVector::Dist(V,FVector(Q.x,Q.y,Q.z))-1.6);
        if(R.walks) D=FMath::Min(D,FVector::Dist(V,FVector(Mx+Ruimte::EagleX,My+Ruimte::EagleY,Ruimte::Moon(Mx+Ruimte::EagleX,My+Ruimte::EagleY)+2.8))-3.1);
        return D-Thick;
    };
    for(int i=0;i<40 && Free<Want;i++) { const double D=Space(S.Mid+Way*Free); if(D<.012 && i>0) break; Free+=FMath::Clamp(D,.02,.8); }
    Free=FMath::Clamp(Free,.35,Want);
    if(Free<S.Reach) S.Reach+=(Free-S.Reach)*(1.-FMath::Exp(-Dt*22.)); else S.Reach+=(Free-S.Reach)*(1.-FMath::Exp(-Dt*2.6));
    if(Space(S.Mid+Way*S.Reach)<-.12) S.Reach=Free;                       // never a picture from inside a wall
    S.Wide+=(Angle-S.Wide)*(1.-FMath::Exp(-Dt*2.));
    S.Bump=FMath::Max(0.,S.Bump-Dt*2.5);
    FVector Eye=S.Mid+Way*S.Reach; if(S.Bump>0.) Eye+=Look.RotateVector(FVector(0.,.03*FMath::Sin(Game.time*31.),.03*FMath::Sin(Game.time*27.)))*S.Bump;
    Camera->SetWorldLocationAndRotation(Eye*100.,Look); Camera->SetFieldOfView(float(S.Wide));
    Camera->PostProcessSettings.MotionBlurAmount=.05f;
    ViewClip=S.Reach<1.3?FMath::Max(.1,S.Reach*.55):.1; ClipEye=Camera->GetComponentLocation();
}
