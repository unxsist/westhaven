// SPUTTER, drawn and heard: penguins that row on the beat of the drum, a head that looks at him and roars bubbles, two red paddles at the back that go with the
// hands of whoever sits there, and the ring of bells on the water that plays Vader Jacob. Where it is comes from Game.werf.roei (IslandRoei.cpp), so friends see
// the same.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace roeishow
{
using R=Roei;
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Of(const R::V& P) { return FVector(P.x,P.y,P.z); }
FTransform Of(const R::Body& B) { return FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),Of(B.at)*100.); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
double Any(double A,double B) { return FMath::FRandRange(A,B); }
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
void Spring(double& At,double& Speed,double Goal,double Hard,double Dt) { for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double Q=FMath::Min(Left,1./120.); Speed+=((Goal-At)*Hard*Hard-Speed*2.*Hard)*Q; At+=Speed*Q; Left-=Q; } }
// The colour of a tone, low to high as in a rainbow, and how fast its bell has to be played.
FLinearColor Tone(int High) { const int All[]={0x8a5bd6,0xe2362b,0xff7a1f,0xffc62b,0x3aa655,0x2f7fd0,0xff7fae}; return Pigment(All[High<0?0:High<2?1:High<4?2:High<5?3:High<7?4:High<9?5:6]); }
double Rate(int High) { return FMath::Pow(2.,High/12.); }

// One stroke, 0 to 1: the blade goes in ahead, comes back through the water, and swings forward over it. Pitch and how far the blade is lifted outwards, radians.
struct FStroke { double Pitch,Lift; };
FStroke Pull(double U,double Works)
{
    U-=FMath::FloorToDouble(U); const bool bIn=U<.46; const double K=bIn?FMath::SmoothStep(0.,1.,U/.46):FMath::SmoothStep(0.,1.,(U-.46)/.54);
    const FStroke Q{bIn?FMath::Lerp(.44,-.40,K):FMath::Lerp(-.40,.44,K),bIn?0.:.34*FMath::Sin(PI*(U-.46)/.54)};
    return {FMath::Lerp(-.12,Q.Pitch,Works),FMath::Lerp(.05,Q.Lift,Works)};
}
// The two places on the red paddle where he holds it, and the way of its shaft, in the frame of the model.
const FVector Grip0(.40,.16,.36),Shaft=(FVector(.46,.98,-1.32)-FVector(.40,.16,.36)).GetSafeNormal();
}

// Where his hands belong on his paddle: 0 his left one, 1 his right one; the way the shaft points up out of the hand.
bool AIslandPilot::RoeiHands(FVector Grip[2],FVector Axis[2]) const
{
    using namespace roeishow; const auto& Q=Game.werf.roei; const auto& S=WerfShow.Draak; if(Game.werf.on!=Werf::Draak) return false;
    const FTransform Boat=Of(Q.Now()); const double Side=Q.place?-1.:1.; const bool bOwn=Q.pulled<.62; const FStroke Do=Pull(bOwn?.46*FMath::Min(1.,Q.pulled/.34)+.30*FMath::Max(0.,Q.pulled-.34):Q.phase,bOwn?1.15:S.Works);
    // His arms are shorter than those of a penguin: the paddle turns about a point nearer to him and lower.
    const FTransform In=FTransform(FQuat(FVector::ForwardVector,Side*Do.Lift*.8)*FRotator(FMath::RadiansToDegrees(Do.Pitch*.8),0.,0.).Quaternion(),FVector(-3.13,Side*.35,.93+.10*Do.Lift)*100.)*Boat;
    const auto At=[&](const FVector& P) { return In.TransformPosition(FVector(P.X,Side*P.Y,P.Z)*100.); };
    const FVector Top=At(Grip0),Low=At(Grip0+Shaft*.56),Up=(Top-Low).GetSafeNormal(); const int Inner=Q.place?1:0;                 // on the right side his left hand is on top, on the left side his right one
    Grip[Inner]=Top; Grip[1-Inner]=Low; Axis[0]=Axis[1]=Up; return true;
}

FTransform AIslandPilot::DraakSeat(int Which) const
{
    using namespace roeishow; const auto& Q=Game.werf.roei; const R::Body B=Q.Now(); FTransform At=Of(B); At.SetLocation(Of(R::Sits(B,Which))*100.);
    // He goes along with his stroke: ahead when the blade goes in, back when he pulls.
    const bool bHis=Game.werf.on==Werf::Draak && Q.place==Which; const double T=bHis?Q.pulled:Q.theirs,Lean=T<.62?FMath::Lerp(9.,-9.,FMath::SmoothStep(0.,.34,T))*(1.-FMath::SmoothStep(.40,.62,T)):FMath::RadiansToDegrees(-Pull(Q.phase,1.).Pitch)*.30*WerfShow.Draak.Works*-1.;
    return FTransform(FRotator(-Lean,0.,0.))*At;
}

void AIslandPilot::AnimateRoei(double Dt)
{
    using namespace roeishow; using E=ESound; using W=R::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Draak; const auto& Q=Game.werf.roei; if(!S.Boat) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Mid=Of(Q.boat.at),Middle(R::RingX,R::RingY,0.); const double Far=FVector::Dist(Eye,Mid),FarRing=FVector::Dist(Eye,Middle),T=Game.time; const bool bShown=!bGarage && !bDress,bIn=Game.werf.on==Werf::Draak;
    if(!S.bTried) {
        S.bTried=true; for(double& One:S.Ring) One=9.;
        const auto Row=[&](FRoeiShow::FRow& One,const TCHAR* Name,bool bTint) {
            One.Body=CastMesh(Name,R::Notes,0.f); if(!One.Body) return;
            for(int i=0;i<R::Notes;i++) { const FLinearColor C=bTint?Tone(R::Pitch(i)):FLinearColor::White; const float Data[7]={C.R,C.G,C.B,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<7;d++) One.Body->SetCustomDataValue(i,d,Data[d],false); }
            One.Body->MarkRenderStateDirty(); One.Now.Init(Away,R::Notes); One.Was=One.Now;
        };
        Row(S.Floats,TEXT("/Game/Werf/SM_WerfRoeiBoei.SM_WerfRoeiBoei"),true); Row(S.Bells,TEXT("/Game/Werf/SM_WerfRoeiKlok.SM_WerfRoeiKlok"),false);
    }

    // ---- The ring of bells.
    const bool bRing=bShown && FarRing<620.; for(double& One:S.Ring) One+=Dt;
    if(bRing) for(int i=0;i<R::Notes;i++) {
        const auto B=R::Buoy(i); const double A=T*1.25+i*1.9,Shock=S.Ring[i]<3.?FMath::Exp(-1.5*S.Ring[i])*FMath::Sin(S.Ring[i]*11.):0.;
        const FTransform At(FRotator(3.2*FMath::Sin(A*.83)+7.*Shock,i*47.,3.6*FMath::Sin(A)),FVector(B.x,B.y,B.z+.05*FMath::Sin(A*1.2+1.)+.10*FMath::Abs(Shock))*100.);
        S.Floats.Now[i]=At; S.Bells.Now[i]=FTransform(FRotator(34.*Shock+3.*FMath::Sin(A*1.4),0.,0.),FVector(0.,0.,98.))*At;
    }
    for(auto* One:{&S.Floats,&S.Bells}) if(One->Body) {
        if(One->bUp!=bRing) { One->bUp=bRing; One->Body->SetVisibility(bRing); One->Was=One->Now; }
        if(bRing && (Dt>0. || One->Was[0].GetLocation().Z<-1000.)) { for(int i=0;i<One->Now.Num();i++) if(FVector::DistSquared(One->Now[i].GetLocation(),One->Was[i].GetLocation())>90000.) One->Was[i]=One->Now[i]; One->Body->BatchUpdateInstancesTransforms(0,One->Now,One->Was,true,true,true); One->Was=One->Now; }
    }

    // ---- The boat and who sits in it.
    const bool bUp=bShown && Far<900.; if(bUp!=S.bUp) { S.bUp=bUp; S.Boat->SetVisibility(bUp,true); }
    const FTransform Boat=Of(Q.Now());
    S.Roar+=Dt; S.Glad+=Dt; S.Cheer+=Dt;
    if(bUp) {
        S.Boat->SetWorldTransform(Boat);
        const double Goes=FMath::Clamp(FMath::Abs(Q.v)/2.2,0.,1.); S.Works+=(Goes-S.Works)*(1.-FMath::Exp(-4.*Dt)); const double Glad=S.Glad<3.?FMath::Exp(-S.Glad)*FMath::Abs(FMath::Sin(S.Glad*8.)):0.;
        const FVector Him(Game.Player().x,Game.Player().y,Game.Player().z+1.); const FVector ToHim=Boat.InverseTransformPosition(Him*100.)*.01; const bool bNear=ToHim.Size()<26.;
        const double Own_=Q.pulled<.5 || Q.paired<.5?1.:0.;
        for(int i=0;i<FRoeiShow::Rowers;i++) {
            const double Side=i%2?-1.:1.,X=R::Rows[i/2],Late=(2-i/2)*.018,Leap=.22*Glad*FMath::Abs(FMath::Sin(S.Glad*8.-i*.35)); const FStroke Do=Pull(Q.phase-Late,S.Works*(1.+.2*Own_));
            // When it lies still they look about, and at him when he comes near.
            const double Idle=1.-S.Works,Turn=FMath::Clamp(bNear?FMath::RadiansToDegrees(FMath::Atan2(ToHim.Y-Side*.44,ToHim.X-X)):0.,-62.,62.)*.8*Idle+9.*Idle*FMath::Sin(T*.7+i*2.1);
            if(S.Rower[i]) S.Rower[i]->SetRelativeTransform(FTransform(FRotator(-13.*Do.Pitch/.44*S.Works-3.*Idle*FMath::Sin(T*1.3+i),Turn,2.5*Idle*FMath::Sin(T*1.1+i*1.7)),FVector(X,Side*.44,.52+Leap+.012*Idle*FMath::Sin(T*2.1+i))*100.));
            if(S.Paddle[i]) S.Paddle[i]->SetRelativeTransform(FTransform(FQuat(FVector::ForwardVector,-Side*(Do.Lift+.9*Leap))*FRotator(FMath::RadiansToDegrees(Do.Pitch),0.,0.).Quaternion(),FVector(X,Side*.44,1.02+Leap+.12*Do.Lift)*100.,FVector(1.,Side,1.)));
        }
        // The red paddles: in his hands as those are drawn; that of a friend goes with the stroke; else it lies over the bench.
        for(int k=0;k<2;k++) if(S.Own[k]) {
            const double Side=k?-1.:1.; const bool bHis=bIn && Q.place==k,bFriend=Q.Other(k); FVector G[2],A[2]; const int Inner=k?1:0;
            if(bHis && HeroWand(0,G[0],A[0]) && HeroWand(1,G[1],A[1])) {
                const FVector Down=(G[1-Inner]-G[Inner]).GetSafeNormal(),Ahead=Boat.GetUnitAxis(EAxis::X); const FVector D(Shaft.X,Side*Shaft.Y,Shaft.Z);
                const FQuat From=FRotationMatrix::MakeFromZX(D,FVector::ForwardVector).ToQuat(),To=FRotationMatrix::MakeFromZX(Down,Ahead).ToQuat(); const FQuat Way=To*From.Inverse();
                S.Own[k]->SetWorldTransform(FTransform(Way,G[Inner]-Way.RotateVector(FVector(Grip0.X,Side*Grip0.Y,Grip0.Z)*100.),FVector(1.,Side,1.)));
            } else if(bHis || bFriend) {
                const double P=bHis?Q.pulled:Q.theirs; const FStroke Do=Pull(P<.62?.46*FMath::Min(1.,P/.34)+.30*FMath::Max(0.,P-.34):Q.phase,P<.62?1.15:S.Works);
                S.Own[k]->SetRelativeTransform(FTransform(FQuat(FVector::ForwardVector,-Side*Do.Lift*.8)*FRotator(FMath::RadiansToDegrees(Do.Pitch*.8),0.,0.).Quaternion(),FVector(-3.13,Side*.35,.93)*100.,FVector(1.,Side,1.)));
            } else S.Own[k]->SetRelativeTransform(FTransform(FQuat(FVector::UpVector,Side*1.35)*FQuat(FVector::ForwardVector,Side*-1.02),FVector(-2.35,Side*.30,1.02)*100.,FVector(1.,Side,1.)));
        }
        // The drum: one stick when the blades go in, the other in between.
        const double Beat=Q.phase*2.; for(int k=0;k<2;k++) if(S.Stick[k]) { const double U=FMath::Frac(Beat*.5+k*.5),Hit=FMath::Pow(FMath::Abs(1.-2.*FMath::Abs(U-.5)),.6); S.Stick[k]->SetRelativeRotation(FRotator(FMath::Lerp(4.+3.*FMath::Sin(T*1.7+k),-12.+52.*(1.-Hit)*0.+44.*(1.-Hit),S.Works)+30.*Glad,k?7.:-7.,0.)); }
        if(S.Drummer) S.Drummer->SetRelativeTransform(FTransform(FRotator(4.*S.Works*FMath::Sin(Beat*PI),180.+7.*(1.-S.Works)*FMath::Sin(T*.8),0.),FVector(4.10,0.,.55+.10*Glad)*100.));
        // Its head: round to where it goes, and to him while it waits; it nods with the stroke, and throws itself back for a roar.
        if(S.Head) {
            const double Him2=bNear && !bIn?FMath::Clamp(FMath::Atan2(ToHim.Y,ToHim.X-6.2),-1.75,1.75):0.,Want=FMath::Lerp(Him2,FMath::Clamp(Q.turn*1.1,-.6,.6),S.Works)+.10*FMath::Sin(T*.6); S.Look+=(Want-S.Look)*(1.-FMath::Exp(-2.6*Dt));
            const double Roar=S.Roar<2.?FMath::SmoothStep(0.,.16,S.Roar)*(1.-FMath::SmoothStep(1.3,2.,S.Roar)):0.; const double Nod=.07*S.Works*FMath::Sin(Q.phase*2.*PI)+.03*FMath::Sin(T*1.2)+.34*Roar+(bNear && !bIn?-.12*(1.-S.Works):0.); S.Tilt+=(Nod-S.Tilt)*(1.-FMath::Exp(-9.*Dt));
            S.Head->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(S.Tilt),FMath::RadiansToDegrees(S.Look),4.*FMath::Sin(T*.9)*(1.-S.Works)));
            if(S.Jaw) S.Jaw->SetRelativeRotation(FRotator(-(5.+3.*FMath::Sin(T*1.6)+34.*Roar*(1.+.12*FMath::Sin(T*41.))),0.,0.));
        }
    } else S.Works=0.;
    const FVector Mouth=(S.Head?S.Head->GetComponentTransform().TransformPosition(FVector(120.,0.,2.)):Boat.TransformPosition(FVector(700.,0.,270.)))*.01,Nose=S.Head?S.Head->GetComponentTransform().GetUnitAxis(EAxis::X):Boat.GetUnitAxis(EAxis::X);

    // ---- What goes on as long as it lasts.
    if(Dt>0. && bUp && Far<260.) {
        const FVector Way=Boat.GetUnitAxis(EAxis::X),Right=Boat.GetUnitAxis(EAxis::Y); const double L=bIn?1.:FMath::Clamp(1.1-Far/70.,0.,1.);
        // The beat, and the blades that go in: six times a little splash, and foam that stays behind.
        const double Now=Q.phase; if(FMath::FloorToInt(Now*2.)!=FMath::FloorToInt(S.Phase*2.) && FMath::Abs(Now-S.Phase)<.5) {
            const bool bCatch=(FMath::FloorToInt(Now*2.)&1)==0; if(L>.02) Sounds.Play(KlankOf(TEXT("roei_trommel"),E::stadium_drum),(bCatch?.30:.18)*L,0.,bCatch?1.25:1.5);
            if(bCatch && Q.v>.4) { if(L>.02) Sounds.Play(E::splash_small,.16*L,0.,Any(1.3,1.6),.05); for(int i=0;i<FRoeiShow::Rowers;i++) { const double Side=i%2?-1.:1.; const FVector P=Boat.TransformPosition(FVector(R::Rows[i/2]+.95,Side*1.36,.02)*100.)*.01; for(int k=0;k<4;k++) Effects.Emit(FVector(P.X,P.Y,.05),-Way*Any(.2,1.4)+Right*Side*Any(.1,1.)+FVector(0.,0.,Any(.8,2.1)),FLinearColor(.86f,.95f,1.f,.8f),Mask::Drop,Any(.35,.6),.035,.02,9.8,0.); Effects.Emit(FVector(P.X,P.Y,.02),-Way*.5,FLinearColor(.95f,.98f,1.f,.45f),Mask::Foam,1.6,.14,.32,0.,Any(-.4,.4)); } }
        }
        // Before its chest and behind it.
        const double Fast=FMath::Abs(Q.v); if(Fast>1.4 && T>=S.NextWash && Q.Leaps()<.2) {
            S.NextWash=T+.055; const double K=FMath::Min(1.,Fast/9.),Sg=Q.v<0.?-1.:1.; const FVector Front=Boat.TransformPosition(FVector(Sg*470.,0.,0.))*.01,Back=Boat.TransformPosition(FVector(Sg*-560.,0.,0.))*.01;
            for(double Side:{-1.,1.}) { Effects.Emit(FVector(Front.X,Front.Y,.06)+Right*Side*.38,Right*Side*(.7+1.6*K)+Way*Sg*Fast*.35+FVector(0.,0.,.5+1.6*K),FLinearColor(.93f,.98f,1.f,.55f),Mask::Splash,Any(.35,.6),.14+.16*K,.5,8.,Any(-1.,1.)); Effects.Emit(FVector(Back.X,Back.Y,.02)+Right*Side*Any(.1,.5),Right*Side*Any(.15,.45),FLinearColor(.94f,.98f,1.f,.34f),Mask::Foam,Any(2.2,3.2),.24,.42,0.,Any(-.3,.3)); }
        }
        // It breathes: a bubble or two out of its nose while it waits.
        if(T>=S.NextPuff) { S.NextPuff=T+Any(2.6,5.5); if(S.Works<.3 && Q.dive<0.) { Toon(EToon::Bubbels,Mouth+FVector(0.,0.,.3),.35); if(L>.05) Sounds.Play(E::bubbles,.10*L,0.,1.5); } }
    }
    S.Phase=Q.phase;
    // Down again after a leap.
    if(Q.hop>=1.10 && Q.hop<1.6 && S.bLeapt) { S.bLeapt=false; const FVector P(Mid.X,Mid.Y,0.); const FVector Way(FMath::Cos(Q.boat.yaw),FMath::Sin(Q.boat.yaw),0.); for(double K:{4.6,-.5,-4.4}) Toon(EToon::Plons,P+Way*K,K>3.?1.7:1.1); if(Far<220.) Sounds.Play(E::splash_big,bIn?.6:.6*FMath::Clamp(1.1-Far/200.,0.,1.),0.,1.1); if(bIn) Wreck.Jolt=FMath::Max(Wreck.Jolt,.06); }
    if(Q.hop<.6) S.bLeapt=true;

    // ---- The whole song: the bells play it by themselves, a second voice comes in after two lines, and a fountain stands in the middle.
    const auto Bell=[&](int i,double Gain,double Up,double Late=0.) {
        const auto B=R::Buoy(i); S.Ring[i]=0.; const double Gap=FVector::Dist(Eye,FVector(B.x,B.y,1.)),K=FMath::Clamp(1.25-Gap/230.,0.,1.); if(K>.02) Sounds.Play(KlankOf(TEXT("boei_bel"),E::ding),Gain*K,0.,Rate(R::Pitch(i))*Up,Late);
        if(Gap<240.) { auto C=Tone(R::Pitch(i)); C.A=.95f; const FVector P(B.x,B.y,1.15); for(int k=0;k<6;k++) { const double A=2.*PI*k/6.+i; Effects.Emit(P,FVector(FMath::Cos(A)*1.6,FMath::Sin(A)*1.6,Any(1.2,2.2)),C,Mask::Core,Any(.5,.9),.11,-.02,3.,0.); } }
    };
    if(S.Party>=0. && Dt>0.) {
        const double Was=S.Party; S.Party+=Dt; constexpr double Pace=2.7,Second=8.; const double B0=Was*Pace,B1=S.Party*Pace;
        if(FarRing<420.) {
            for(int i=0;i<R::Notes;i++) { const double At=R::Beat(i); if(At>=B0 && At<B1) Bell(i,.62,1.); if(At+Second>=B0 && At+Second<B1) Bell(i,.34,2.); }
            const double K=FMath::SmoothStep(0.,1.,S.Party)*(1.-FMath::SmoothStep(14.,16.,S.Party)); const int Beat=FMath::FloorToInt(B1);
            if(K>.02) for(int k=0;k<5;k++) { auto C=FLinearColor::MakeFromHSV8(uint8((Beat*23+k*9)&255),110,255); C.A=.8f; const double A=Any(0.,2.*PI),Q2=Any(.1,1.); Effects.Emit(FVector(R::RingX,R::RingY,.1),FVector(FMath::Cos(A)*2.2*Q2,FMath::Sin(A)*2.2*Q2,(12.5+3.*FMath::Abs(FMath::Sin(B1*PI)))*K*Any(.75,1.)),C,Mask::Splash,Any(1.6,2.4),.22,.35,9.8,Any(-1.,1.)); }
            if(Beat!=FMath::FloorToInt(B0) && (Beat&3)==0) Toon(Beat&4?EToon::Bubbels:EToon::Confetti,FVector(R::RingX,R::RingY,8.),2.2);
        }
        if(S.Party>16.5) S.Party=-1.;
    }

    // ---- What happened.
    if(Q.events-S.Heard>24 || Q.events<S.Heard) S.Heard=FMath::Max(0,Q.events-24);
    const FVector Ear(Game.Player().x,Game.Player().y,Game.Player().z);
    for(;S.Heard<Q.events;S.Heard++) {
        const auto& N=Q.ring[size_t(S.Heard&31)]; const FVector P(N.x,N.y,N.z); const double Gap=FVector::Dist(Ear,P),Wide=N.what==W::Double || N.what==W::Song?260.:95.,L=bIn?1.:FMath::Clamp(1.15-Gap/Wide,0.,1.);
        if(N.what==W::Song) { S.Party=0.; S.Glad=0.; S.Roar=0.; }
        if(Gap>700. || Dt<=0.) continue;
        const auto Play=[&](E What,double Gain,double Rate_=1.,double Late=0.) { if(L>.02) Sounds.Play(What,Gain*L,0.,Rate_,Late); };
        switch(N.what) {
        case W::Aboard: S.Glad=.4; Play(E::boing,.3,1.4); Play(E::splash_small,.25,1.1); Play(E::kids_yay,.22,1.6,.2); if(N.size>=1.) { S.Roar=1.0; Play(KlankOf(TEXT("sputter_snuif"),E::dino_glad),.4,1.35,.35); } break;
        case W::Out: Play(E::boing,.25,1.1); break;
        case W::Pull: Play(E::splash_small,.42*N.size,Any(1.,1.2)); Play(E::whoosh,.22*N.size,1.3); if(const E Hup=KlankOf(TEXT("roei_hup")); Hup!=E::Count) Play(Hup,.5*N.size,1.); for(int k=0;k<9;k++) Effects.Emit(FVector(P.X,P.Y,.1),FVector(Any(-1.2,1.2),Any(-1.2,1.2),Any(1.2,3.)),FLinearColor(.88f,.96f,1.f,.85f),Mask::Drop,Any(.4,.8),.045,.02,9.8,0.); break;
        case W::Hup: S.Glad=0.; Play(E::kids_yay,.35,1.5); Toon(EToon::Glitter,P+FVector(0.,0.,1.4),1.2); break;
        case W::Double: {
            // Together: out of the water, and it roars bubbles.
            S.Glad=0.; S.Roar=0.; Play(KlankOf(TEXT("sputter_brul"),E::dino_roar),.62,1.35+.06*(N.which%3)); Play(E::kids_yay,.45,1.35,.15); Play(E::boost_whoosh,.4,.9); Toon(EToon::Bubbels,Mouth,2.4); if(N.which%3==0) Toon(EToon::Hartjes,Mouth+FVector(0.,0.,1.),1.6); if(N.which%3==1) Toon(EToon::Confetti,Mouth,1.8);
            for(int k=0;k<46;k++) { auto C=FLinearColor::MakeFromHSV8(uint8(FMath::RandRange(0,255)),70,255); C.A=.75f; const double Q2=Any(.3,1.); Effects.Emit(Mouth+Nose*.2,Nose*Any(4.,13.)*Q2+FVector(Any(-2.4,2.4),Any(-2.4,2.4),Any(-.6,2.6)),C,Mask::Halo,Any(1.6,3.2),Any(.10,.30),.05,-.45,0.); }
            break; }
        case W::Bump: Play(E::bumper_bonk,.35*N.size,.9); Play(KlankOf(TEXT("sputter_snuif"),E::dino_hiccup),.4,1.2,.12); Toon(EToon::Plons,FVector(P.X,P.Y,0.),.7*N.size); break;
        case W::Bell: Bell(N.which,.75,1.); break;
        case W::Song: Play(E::fanfare_hero,.4,1.1); Play(E::crowd_cheer,.4,1.1,.5); break;
        case W::Dive: Toon(EToon::Plons,FVector(P.X,P.Y,0.),2.6); Toon(EToon::Bubbels,FVector(P.X,P.Y,.4),2.); Play(E::splash_big,.6,.9); Play(E::bubbles,.5,.8,.4); break;
        case W::Up: Toon(EToon::Plons,FVector(P.X,P.Y,0.),2.8); Toon(EToon::Glitter,P+FVector(0.,0.,2.),1.4); Play(E::splash_big,.6,1.1); S.Roar=.9; S.Glad=0.; break;
        default: break;
        }
    }
}

// Behind the tail, high enough to see where it goes over everybody's hat; it comes round after the boat, and gives way when they leap. Never a roll.
void AIslandPilot::RoeiCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov)
{
    using namespace roeishow; auto& S=WerfShow.Draak; const auto& L=WerfShow; const auto& Q=Game.werf.roei; const FVector At=Of(Q.boat.at);
    if(bFresh) { S.Yaw=Q.boat.yaw; S.YawV=0.; S.Away=9.6; S.AwayV=0.; S.At=At; }
    double Gap=FMath::UnwindRadians(Q.boat.yaw-S.Yaw); double Goal=S.Yaw+Gap; Spring(S.Yaw,S.YawV,Goal,1.7,Dt); Spring(S.Away,S.AwayV,9.4+.24*FMath::Abs(Q.v)+1.3*Q.Leaps(),2.2,Dt);
    S.At=FVector::Dist(S.At,At)>12.?At:S.At+(At-S.At)*(1.-FMath::Exp(-14.*Dt));
    const double A=S.Yaw+L.LookX,High=3.7+.05*S.Away-L.LookY*6.; const FVector Way(FMath::Cos(A),FMath::Sin(A),0.),Aim=S.At+FVector(0.,0.,1.55+.35*Q.Leaps())+Way*1.4; FVector From=S.At-Way*S.Away+FVector(0.,0.,FMath::Clamp(High,1.1,9.));
    // Not through a pillar of the pier or the viaduct: a little nearer when something stands between, softly.
    From.Z=FMath::Max(From.Z,FMath::Max(0.,Terrain(From.X,From.Y))+1.1); Eye=From*100.; Turn=(Aim-From).Rotation().Quaternion(); Fov=77.;
}
