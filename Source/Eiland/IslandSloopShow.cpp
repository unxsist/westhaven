// The Boemterrein, drawn and heard: the press with eyes that follow him and a jaw that chews, the flat with its face, that comes down, lies there blinking
// and hops back together, the chimney, what flies out of them, the plungers and the board that counts, the paint cannons and the paint on the walls.
// Game.werf.sloop (IslandSloop.cpp) moves it all; what stands still is put down by IslandSloop.inl.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace sloopshow
{
using K=FSloopShow;
constexpr double Up=.09;                                                     // the gravel lies this much above the ground he walks on
struct FKindOf { const TCHAR* Mesh; int Count; float Cull; bool bShadow; };
// In the order of FSloopShow::EKind; the panels are counted when they are given out.
constexpr FKindOf Kinds[]={
    {TEXT("FlatRaam"),0,0.f,true},{TEXT("FlatBloem"),0,0.f,true},{TEXT("FlatBalkon"),0,0.f,true},{TEXT("FlatDicht"),0,0.f,true},{TEXT("FlatDeur"),0,0.f,true},{TEXT("FlatVloer"),0,0.f,true},{TEXT("FlatDak"),0,0.f,true},
    {TEXT("PijpRing"),5,0.f,true},{TEXT("PijpBand"),2,0.f,true},{TEXT("PijpKroon"),1,0.f,true},
    {TEXT("VerfBallon"),24,30000.f,true},{TEXT("FeestBallon"),64,60000.f,true},{TEXT("SterEend"),64,20000.f,true},{TEXT("Popcorn"),64,16000.f,true},
    {TEXT("Klodder0"),74,40000.f,false},{TEXT("Klodder1"),74,40000.f,false},{TEXT("Klodder2"),74,40000.f,false}};
static_assert(UE_ARRAY_COUNT(Kinds)==K::KindCount);
constexpr int Dyes[Sloop::Colours]={0xe5322d,0xffc21e,0x2f9bff,0x49b83f,0xf056a8,0x8b4fd8};
constexpr int Balloons[]={0xe5322d,0xffc21e,0x2f9bff,0x49b83f,0xf056a8,0x8b4fd8,0xf2711c,0x17a2b8};
constexpr int Coats[]={0xd98f6b,0x7fa8b8,0xd8c27a,0x9bb58a,0xc98a9b};         // the painted panels between the windows
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
FTransform Of(const Sloop::Spot& S,double High=Up) { return FTransform(FRotator(FMath::RadiansToDegrees(S.pitch),FMath::RadiansToDegrees(S.yaw),FMath::RadiansToDegrees(S.roll)),FVector(S.x,S.y,S.z+High)*100.,FVector(S.size)); }

// Which model stands where in the flat.
int Panel(int k)
{
    constexpr K::EKind Mix[]={K::Raam,K::Bloem,K::Balkon,K::Raam,K::Dicht}; constexpr int Front=Sloop::Bays*Sloop::Storeys;
    if(k<Front) { const int Row=k/Sloop::Bays,Col=k%Sloop::Bays; if((Row==3 && (Col==1 || Col==4)) || (Row==1 && (Col==2 || Col==3))) return K::Dicht; return Row==0 && (Col==1 || Col==4)?K::Deur:Mix[(Row*7+Col*3)%4]; }
    if(k<Front*2) { const int i=k-Front; return Mix[((i/Sloop::Bays)*5+(i%Sloop::Bays)*2+1)%5]; }
    if(k<Sloop::Panels) { const int i=(k-Front*2)%(Sloop::Storeys*2); return (i/2+i%2)%2?K::Dicht:K::Raam; }
    return (k-Sloop::Panels)/3==Sloop::Storeys-1?K::Dak:K::Vloer;
}
void Paint(UInstancedStaticMeshComponent* Body,int i,const FLinearColor& C) { const float Data[7]={C.R,C.G,C.B,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<7;d++) Body->SetCustomDataValue(i,d,Data[d],false); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
double Toward(double Value,double Goal,double Rate,double Dt) { return Value+(Goal-Value)*(1.-FMath::Exp(-Rate*Dt)); }
}

bool AIslandPilot::DressSloop()
{
    using namespace sloopshow;
    auto& S=WerfShow.Boem;
    if(S.bTried) return S.Rows[0].Body!=nullptr;
    S.bTried=true;
    int Many[K::KindCount]{}; S.Place.Reset();
    for(int k=0;k<Sloop::Pieces;k++) { const int Kind=Panel(k); S.Place.Add({uint8(Kind),Many[Kind]++}); }
    for(int k=0;k<K::KindCount;k++) {
        const auto& Kind=Kinds[k]; auto& Row=S.Rows[k]; const int Count=Kind.Count?Kind.Count:Many[k];
        Row.Body=CastMesh(*FString::Printf(TEXT("/Game/Werf/SM_Werf%s.SM_Werf%s"),Kind.Mesh,Kind.Mesh),Count,Kind.Cull);
        if(!Row.Body) continue;
        Row.Body->SetCastShadow(Kind.bShadow);
        for(int i=0;i<Count;i++) Paint(Row.Body,i,Pigment(k==K::Feest?Balloons[(i*5)%8]:k==K::Popcorn?0xfff2cf:Coats[(i*3+k)%5]));
        Row.Body->MarkRenderStateDirty();
        Row.Now.Init(Away,Count); Row.Was=Row.Now;
    }
    return S.Rows[0].Body!=nullptr;
}

void AIslandPilot::AnimateSloop(double Dt)
{
    using namespace sloopshow;
    auto& S=WerfShow.Boem; auto& W=Game.werf; auto& B=W.sloop;
    if(!DressSloop()) return;
    if(S.bGun && W.on!=Werf::Cannon && W.on!=Werf::Beam) { S.bGun=false; ViewPitch=FMath::Min(ViewPitch,.05); }        // the lens behind him does not look that far up
    const FVector Eye=Camera->GetComponentLocation()*.01; const Pose& P=Game.Player();
    const FVector Him(P.x,P.y,P.z+(Game.active==Foot?1.1:1.4)); const double Far=FVector::Dist2D(Eye,FVector(BoomX,BoomY,0.));
    const bool bUp=!bGarage && !bDress && Far<2600.,bNew=S.bNew || bUp!=S.bUp; S.bNew=false; S.bUp=bUp;
    const auto Show=[&](int Kind,bool bOn) { auto& R=S.Rows[Kind]; if(R.Body && R.bUp!=bOn) { R.Body->SetVisibility(bOn); R.bUp=bOn; if(bOn) R.Was=R.Now; } };
    const auto Send=[&](int Kind) { auto& R=S.Rows[Kind]; if(!R.Body) return; for(int i=0;i<R.Now.Num();i++) if(bNew || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>90000.) R.Was[i]=R.Now[i]; R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now; };

    // ---- His ride, flat as a pancake, wherever he drives with it.
    const int Flat=B.flatRide; const double Q=B.Squash();
    if(S.Flat>=0 && S.Flat!=Flat && Rides[S.Flat]) Rides[S.Flat]->SetRelativeScale3D(FVector(1.));
    if(Flat>0 && Flat<VehicleCount && Rides[Flat]) Rides[Flat]->SetRelativeScale3D(FVector(1.+.16*(1.-Q),1.+.30*(1.-Q),Q));
    S.Flat=Flat;
    if(!bUp) { if(bNew) { for(int k=0;k<K::KindCount;k++) Show(k,false); for(auto* One:S.Mouth) See(One,false); } S.Heard=B.events; return; }

    // ---- The press. Its eyes go with him, its lids say how it likes it.
    {
        const double Hx=BoomX+Sloop::HapX,Hy=BoomY+Sloop::HapY,T=B.hap.t; const bool bNear=B.hap.near>.05;
        const FVector To=Him-FVector(Hx,Hy-3.3,Ground+Sloop::HapHigh+5.8); const double Way=FMath::Clamp(FMath::Atan2(To.X,-To.Y),-1.15,1.15),High=FMath::Clamp(FMath::Atan2(To.Z,FMath::Max(1.,To.Size2D())),-.55,.35);
        const double Idle=Game.time*.37,Wx=bNear?Way:.7*FMath::Sin(Idle)*FMath::Sin(Idle*.41),Wy=bNear?High:-.12+.10*FMath::Sin(Idle*.7);
        S.LookX=Toward(S.LookX,Wx,9.,Dt); S.LookY=Toward(S.LookY,Wy,9.,Dt);
        if((S.Blink-=Dt)<-.16) S.Blink=1.6+3.4*FMath::FRand();
        double Lid=bNear?74.:46.;
        if(B.hap.kind==0 && T<Sloop::Chewed) Lid=8.+10.*FMath::Sin(T*14.); else if(B.hap.kind==0 && T<4.5) Lid=T>2.15 && T<2.8?86.:22.;
        else if(B.hap.kind==1 && T<Sloop::Sneeze) Lid=70.-125.*FMath::SmoothStep(.35,.95,T); else if(B.hap.kind==1 && T<2.) Lid=88.; else if(B.hap.kind==2 && T<1.4) Lid=T<.4?-30.:86.;
        if(S.Blink<0.) Lid=-48.;
        S.Open=Toward(S.Open,Lid,S.Blink<0.?44.:16.,Dt);
        const double Jaw=B.Jaw(),Jelly=T<2.3 && B.hap.kind==0?.022*FMath::Sin(T*21.)*FMath::Exp(-T*.6):B.hap.kind==1 && T>.2 && T<1.8?.03*FMath::Sin(T*17.)*(T<Sloop::Sneeze?T:1.):.0045*FMath::Sin(Game.time*1.9);
        const FVector Fat(1.-Jelly*.5,1.-Jelly*.5,1.+Jelly);
        if(S.Body) S.Body->SetRelativeScale3D(Fat);
        const FVector Foot0(Hx,Hy,Ground+Up);
        if(S.Jaw) S.Jaw->SetRelativeLocation((Foot0+FVector(0.,0.,Sloop::HapHigh*Jaw*Fat.Z))*100.);
        for(int k=0;k<2;k++) {
            const double Sg=k?1.:-1.; const FVector At=(Foot0+FVector(Sg*2.05,-3.3,(Sloop::HapHigh+5.75))*Fat)*100.;
            const double Squint=Sg*(bNear?-3.:4.);
            if(S.Eye[k]) S.Eye[k]->SetRelativeLocationAndRotation(At,FRotator(FMath::RadiansToDegrees(S.LookY),-90.+FMath::RadiansToDegrees(S.LookX)+Squint,0.));
            if(S.Lid[k]) S.Lid[k]->SetRelativeLocationAndRotation(At,FRotator(S.Open+(k?0.:3.*FMath::Sin(Game.time*.9)),-90.,Sg*(B.hap.kind==0 && T<3.?-6.:3.)));
        }
        S.Pull=Toward(S.Pull,B.hap.t<.55 && B.hap.kind==2?36.:-32.,B.hap.t<.55?24.:7.,Dt);
        if(S.Handle) S.Handle->SetRelativeRotation(FRotator(S.Pull,0.,0.));
    }

    // ---- The flat and the chimney: only while something of it moves.
    const bool Falls[2]={B.falls[0].t<Sloop::Whole+.6,B.falls[1].t<Sloop::Whole+.6};
    const auto Piece=[&](int k) { return Of(B.Piece(k)); };
    if(bNew || (Falls[0] && Dt>0.)) {
        for(int k=0;k<Sloop::Pieces;k++) { const auto& Q1=S.Place[k]; auto& R=S.Rows[Q1.Key]; if(R.Now.IsValidIndex(Q1.Value)) R.Now[Q1.Value]=Piece(k); }
        for(int Kind=K::Raam;Kind<=K::Dak;Kind++) { Show(Kind,true); Send(Kind); }
        const double Heap=B.Heap(); See(S.Rubble,Heap>.02); if(S.Rubble) S.Rubble->SetRelativeScale3D(FVector(.55+.45*Heap,.55+.45*Heap,FMath::Max(.02,Heap)));
    }
    if(bNew || (Falls[1] && Dt>0.)) {
        for(int k=0;k<Sloop::Rings;k++) { const int Kind=k==Sloop::Rings-1?K::Kroon:k==3 || k==6?K::Band:K::Ring,i=Kind==K::Kroon?0:Kind==K::Band?(k==6?1:0):k-(k>3?1:0); auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(i)) R.Now[i]=Of(B.Ring(k)); }
        for(int Kind=K::Ring;Kind<=K::Kroon;Kind++) { Show(Kind,true); Send(Kind); }
    }
    // Its face hangs on its own panels: also when it lies there, it goes on looking at him.
    {
        constexpr int EyeAt[2]={3*Sloop::Bays+1,3*Sloop::Bays+4}; const double T=B.falls[0].t;
        if((S.Wink-=Dt)<-.14) S.Wink=2.+4.*FMath::FRand();
        if(T>Sloop::Whole && T<Sloop::Whole+.2) S.Glad=40.; S.Glad=FMath::Max(0.,S.Glad-Dt);
        const bool bScared=T>.5 && T<1.2; const int Mood=T<Sloop::Whole?(bScared?1:T<Sloop::Bang?2:T<Sloop::Bang+4.?1:2):S.Glad>0.?2:0;
        const FTransform Mid=Piece(Sloop::Bays+2);
        for(int k=0;k<3;k++) { See(S.Mouth[k],k==Mood); if(S.Mouth[k] && k==Mood) S.Mouth[k]->SetRelativeTransform(FTransform(FRotator::ZeroRotator,FVector(18.,220.,.05*Sloop::Storey*100.))*Mid); }
        for(int k=0;k<2;k++) {
            const FTransform At=FTransform(FRotator::ZeroRotator,FVector(18.,0.,0.))*Piece(EyeAt[k]);
            const FVector To=At.InverseTransformPositionNoScale(Him*100.).GetSafeNormal(); const FVector2D Goal=FVector2D(To.Y,To.Z)*.62;
            if(!k) { S.Look.X=Toward(S.Look.X,Goal.X,7.,Dt); S.Look.Y=Toward(S.Look.Y,Goal.Y,7.,Dt); }
            const double Shut=S.Wink<0.?.08:1.;
            if(S.Glance[k]) S.Glance[k]->SetRelativeTransform(At);
            if(S.Pupil[k]) S.Pupil[k]->SetRelativeTransform(FTransform(FRotator::ZeroRotator,FVector(24.,S.Look.X*100.,S.Look.Y*100.),FVector(1.,1.,Shut))*At);
            const double Lift=Mood==1?55.:Mood==2?26.+6.*FMath::Sin(Game.time*3.):0.;
            if(S.Brow[k]) S.Brow[k]->SetRelativeTransform(FTransform(FRotator(0.,0.,(k?1.:-1.)*(Mood==0?0.:Mood==1?-16.:-6.)),FVector(0.,0.,220.+Lift))*At);
        }
    }
    // ---- What flew out of it.
    {
        const auto Holds=B.Holds(); const bool bOut=B.falls[0].count>0 && B.falls[0].t>Sloop::Bang && B.falls[0].t<Sloop::Bang+30.; const int First=K::Feest;
        if(bOut && Dt>0.) {
            for(int k=0;k<3;k++) for(auto& One:S.Rows[First+k].Now) One=Away;
            bool bAny[3]{};
            for(int i=0;i<Sloop::Things;i++) { Sloop::Spot At; if(!B.Thing(i,At)) continue; const int k=Holds==Sloop::Inside::Everything?i%3:int(Holds); S.Rows[First+k].Now[i]=Of(At); bAny[k]=true; }
            for(int k=0;k<3;k++) { Show(First+k,bAny[k]); if(bAny[k]) Send(First+k); }
        } else if(!bOut) for(int k=0;k<3;k++) Show(First+k,false);
    }
    // ---- The plungers, and the board: three, two, one.
    for(int k=0;k<2;k++) if(S.Knob[k]) { const bool bDown=B.falls[k].t<Sloop::Whole; S.Down[k]=Toward(S.Down[k],bDown?1.:0.,bDown?30.:5.,Dt); S.Knob[k]->SetRelativeLocation(FVector(BoomX+Sloop::KnobX+(k?.5:-.5)*Sloop::KnobGap,BoomY+Sloop::KnobY+.55,Ground+Up+.80-.40*S.Down[k])*100.); }
    {
        const double T=FMath::Min(B.falls[0].t,B.falls[1].t); const int Count=T<.2?-1:T<1.2?0:T<2.2?1:T<Sloop::Bang?2:T<Sloop::Bang+3.6?3:-1;
        if(Count!=S.Count) { for(int k=0;k<4;k++) See(S.Digit[k],k==Count); if(Count>=0 && Count<3) { const double Near=FMath::Square(FMath::Clamp(1.1-Far/190.,0.,1.)); Sounds.Play(KlankOf(TEXT("boem_tel"),ESound::warn_beep),.5*Near,0.,.9+.12*Count); } S.Count=Count; }
        if(Count>=0 && S.Digit[Count]) { const double Since=Count==3?T-Sloop::Bang:T-.2-Count; const double Big=1.+.55*FMath::Exp(-9.*Since)+(Count==3?.07*FMath::Sin(T*16.):0.); S.Digit[Count]->SetRelativeScale3D(FVector(1.,Big,Big)); }
    }
    // ---- The cannons, what they shoot, and what sticks to the walls.
    for(int k=0;k<2;k++) {
        const auto& U=B.guns[k]; const double Yaw=FMath::RadiansToDegrees(U.yaw);
        if(S.Turret[k]) S.Turret[k]->SetRelativeRotation(FRotator(0.,Yaw,0.));
        if(S.Barrel[k]) { const FRotator Way(FMath::RadiansToDegrees(U.pitch)+4.*U.kick*FMath::Exp(-3.*(1.-U.kick)),Yaw,0.); S.Barrel[k]->SetRelativeLocationAndRotation((FVector(BoomX+Sloop::GunX,BoomY+Sloop::GunY[k],Ground+Sloop::GunZ+Sloop::GunHigh+Up)-Way.Vector()*.42*U.kick)*100.,Way); }
    }
    {
        auto& R=S.Rows[K::Bal]; bool bAny=false;
        for(int i=0;i<R.Now.Num();i++) {
            const auto& One=B.shots[size_t(i)]; if(One.age>=9.) { R.Now[i]=Away; continue; }
            bAny=true; const double Wob=.16*FMath::Sin(One.age*34.)*FMath::Exp(-2.*One.age);
            R.Now[i]=FTransform(FVector(One.vx,One.vy,One.vz).Rotation(),FVector(One.x,One.y,One.z)*100.,FVector(1.45+Wob,1.45-Wob*.5,1.45-Wob*.5));
            if(S.ShotDye[i]!=One.colour+1 && R.Body) { S.ShotDye[i]=One.colour+1; Paint(R.Body,i,Pigment(Dyes[One.colour%Sloop::Colours])); R.Body->MarkRenderStateDirty(); }
        }
        Show(K::Bal,bAny); if(bAny && Dt>0.) Send(K::Bal);
        bool bWet=bNew || S.Painted!=B.splat;
        for(const auto& One:B.splats) if(One.age<.7) { bWet=true; break; }
        if(B.falls[0].t<Sloop::Bang+.3 || B.falls[1].t<Sloop::Bang+.6) bWet=true;
        if(bWet || S.bWet) {
            // Of the ones that came since the last picture: their colour.
            for(int n=FMath::Max(S.Painted,B.splat-Sloop::MostSplats);n<B.splat;n++) { const int i=n%Sloop::MostSplats; auto& Row=S.Rows[K::Klodder0+i%3]; if(Row.Body) Paint(Row.Body,i/3,Pigment(Dyes[B.splats[size_t(i)].colour%Sloop::Colours])); }
            if(S.Painted!=B.splat) for(int k=0;k<3;k++) if(auto* Body=S.Rows[K::Klodder0+k].Body) Body->MarkRenderStateDirty();
            S.Painted=B.splat;
            for(int i=0;i<Sloop::MostSplats;i++) {
                const auto& One=B.splats[size_t(i)]; auto& Row=S.Rows[K::Klodder0+i%3]; if(!Row.Now.IsValidIndex(i/3)) continue;
                if(One.age>1e8) { Row.Now[i/3]=Away; continue; }
                const double Grow=FMath::Min(1.,One.age*9.)*(1.+.22*FMath::Exp(-7.*One.age)*FMath::Sin(One.age*26.)); const FVector N(One.nx,One.ny,One.nz);
                const FQuat Turn=(N.Z>.5?FQuat(FRotator(90.,0.,0.)):FQuat(FRotationMatrix::MakeFromXZ(N,FVector::UpVector)))*FQuat(FVector::ForwardVector,N.Z>.5?One.turn:FMath::Sin(One.turn)*.35);
                Row.Now[i/3]=FTransform(Turn,FVector(One.x,One.y,One.z+(N.Z>.5?Up:0.))*100.,FVector(1.,One.size*Grow,One.size*Grow));
            }
            for(int k=0;k<3;k++) { Show(K::Klodder0+k,B.splat>k); Send(K::Klodder0+k); }
        }
        S.bWet=bWet;
    }
    if(Dt>0.) SloopSounds();
}

void AIslandPilot::SloopSounds()
{
    using namespace sloopshow; using Say=Sloop::Say; using N=ESound; using Mask=EIslandMask;
    auto& S=WerfShow.Boem; auto& B=Game.werf.sloop; auto& R=Effects.Random;
    const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const auto Sound=[&](N Which,const FVector& At,double Gain,double Reach,double Rate) {
        const FVector To=At-Eye; const double Off=To.Size(),K1=Gain*FMath::Square(FMath::Clamp(1.06-Off/Reach,0.,1.));
        if(K1>.012) Sounds.Play(Which,K1,.75*FVector::DotProduct(To/FMath::Max(1.,Off),Side),Rate);
    };
    // The sound that was made for this, when it is there; else what follows after the "or".
    const auto Own=[&](const TCHAR* Name,const FVector& At,double Gain,double Reach,double Rate=1.) { const N Which=KlankOf(Name); if(Which==N::Count) return false; Sound(Which,At,Gain,Reach,Rate); return true; };
    const auto Any=[&](float A,float Z) { return double(R.FRandRange(A,Z)); };
    const auto Dust=[&](const FVector& At,int Many,double Wide,double Deep,double Rise,double Size,double Life,FLinearColor Tint=FLinearColor(.74f,.70f,.63f,.62f)) {
        for(int k=0;k<Many;k++) { const FVector Off(Any(-1.f,1.f)*Wide,Any(-1.f,1.f)*Deep,Any(0.f,1.f)*Rise); const double L=Any(.75f,1.3f); Effects.Emit(At+Off,FVector(Off.X*.28+Any(-1.f,1.f),Off.Y*.55+Any(-1.4f,1.4f),Any(.4f,2.6f)),Tint*float(Any(.86f,1.08f)),Mask::Smoke,Life*L,Size*L,Size*.9,-.05,Any(-.3f,.3f)); }
    };
    const auto Drops=[&](const FVector& At,const FVector& Out,int Many,FLinearColor Tint,double Fast) {
        for(int k=0;k<Many;k++) Effects.Emit(At,(Out*Any(.2f,1.f)+FVector(Any(-1.f,1.f),Any(-1.f,1.f),Any(-.2f,1.2f))*.7)*Fast,Tint,Mask::Drop,Any(.35f,.8f),Any(.05f,.13f),0.,9.8,Any(-4.f,4.f));
    };
    const auto Paper=[&](const FVector& At,int Many,double Fast) { for(int k=0;k<Many;k++) { const double A=Any(0.f,6.283f); Effects.Emit(At,FVector(FMath::Cos(A)*Any(.2f,1.f),FMath::Sin(A)*Any(.2f,1.f),Any(.8f,2.f))*Fast,Pigment(Balloons[k%8]),Mask::Paper,Any(2.4f,4.6f),Any(.07f,.13f),0.,2.4,Any(-7.f,7.f)); } };
    // The chimney goes over: one long sound that was made for it, with its thud exactly when it lies.
    { constexpr double Goes=Sloop::Bang+.21; const double Now=B.falls[1].t; if(S.Tips<Goes && Now>=Goes && Now<Goes+.5) Own(TEXT("boem_schoorsteen"),FVector(BoomX+Sloop::PipeX-8.,BoomY+Sloop::PipeY,Ground+8.),1.,700.); S.Tips=Now; }
    if(B.events-S.Heard>48 || B.events<S.Heard) S.Heard=FMath::Max(0,B.events-48);
    for(;S.Heard<B.events;++S.Heard) {
        const auto& E=B.ring[size_t(S.Heard%48)]; const FVector At(E.x,E.y,E.z); const double Var=Any(-.06f,.06f); const bool bSeen=FVector::Dist(At,Eye)<700.; const FLinearColor Dye=Pigment(Dyes[FMath::Max(0,E.which)%Sloop::Colours]);
        switch(E.what) {
        case Say::Snap: if(!Own(TEXT("boem_hap"),At,1.,190.,1.+Var)) { Sound(N::metal_clank,At,.6,170.,.62); Sound(N::crunch_mid,At,.8,170.,.95+Var); Sound(N::landing_thud,At,.8,170.,.75); } if(bSeen) Dust(At-FVector(0.,0.,1.8),16,2.8,4.6,.3,.7,.9); break;
        case Say::Chew: if(!Own(TEXT("boem_kauw"),At,.9,130.,.92+.08*E.which+Var)) { Sound(N::dino_crunch,At,.9,120.,.78+.10*E.which+Var); Sound(N::crunch_small,At,.55,120.,.9+Var); } if(bSeen) for(int k=0;k<8;k++) Effects.Emit(At+FVector(Any(-2.f,2.f),Any(-4.4f,4.4f),-.6),FVector(Any(-2.f,2.f),Any(-3.f,3.f),Any(1.f,4.f)),FLinearColor(1.f,.72f,.25f,1.f),Mask::Core,Any(.2f,.5f),.05,0.,9.); break;
        case Say::Burp:
            if(!Own(TEXT("boem_boer"),At,1.,210.,1.+Var)) Sound(N::dino_burp,At,1.,190.,.74+Var);
            if(bSeen) for(int k=0;k<22;k++) Effects.Emit(At+FVector(Any(-1.8f,1.8f),.2,Any(-.6f,.6f)),FVector(Any(-1.4f,1.4f),-Any(3.f,8.f),Any(.4f,1.8f)),E.which>=0?FLinearColor(Dye.R,Dye.G,Dye.B,.62f):FLinearColor(.70f,.86f,.42f,.46f),Mask::Smoke,Any(.9f,1.7f),Any(.35f,.6f),.9,-.1,Any(-.6f,.6f));
            for(double Sg:{-1.,1.}) if(bSeen) for(int k=0;k<7;k++) Effects.Emit(FVector(BoomX+Sloop::HapX+Sg*5.45,BoomY+Sloop::HapY+1.8,Ground+Sloop::HapHigh+7.7),FVector(Sg*.5,0.,Any(2.f,5.f)),FLinearColor(.95f,.95f,.95f,.5f),Mask::Smoke,Any(.8f,1.5f),.32,.6,-.2);
            break;
        case Say::Sniff: if(!Own(TEXT("boem_hatsjie"),At,1.,150.)) { Sound(N::dino_snort,At,.55,80.,1.55); Sound(N::whoosh,At,.35,80.,.6); } break;         // the whole of it in one, the sneeze included
        case Say::Sneeze:
            if(KlankOf(TEXT("boem_hatsjie"))==N::Count) Sound(N::dino_snort,At,1.,150.,.72); Sound(N::boost_whoosh,At,.7,150.,1.35);
            if(bSeen) { for(int k=0;k<34;k++) Effects.Emit(At+FVector(Any(-2.f,2.f),0.,Any(-1.4f,1.f)),FVector(Any(-2.f,2.f),-Any(6.f,17.f),Any(-.5f,3.f)),FLinearColor(.80f,.93f,1.f,.75f),k%3?Mask::Drop:Mask::Smoke,Any(.4f,1.f),k%3?.09:.5,k%3?0.:.9,k%3?7.:0.); }
            break;
        case Say::Air: Sound(N::post_clang,At,.7,150.,.7+Var); Sound(N::boing,At,.35,120.,.7); if(bSeen) Dust(At-FVector(0.,0.,1.8),9,2.8,4.6,.3,.55,.8); break;
        case Say::Pop: if(!Own(TEXT("boem_plop"),At,1.,130.,1.+Var)) { Sound(N::boing,At,.85,110.,.85+Var); Sound(N::pop,At,.9,110.,.6); Sound(N::horn_small,At,.4,110.,1.35); } Paper(At,18,3.); break;
        case Say::Plunge: Sound(N::metal_clank,At,.5,60.,.8); Sound(N::door_slide,At,.4,60.,1.9); break;
        case Say::Siren: if(!Own(TEXT("boem_sirene"),At,.6,300.)) Sound(N::foghorn,At,.42,260.,1.9); break;
        case Say::Giggle: if(!Own(TEXT("boem_giechel"),At,.8,220.)) Sound(N::kids_yay,At,.42,200.,1.42); break;
        case Say::Charge:
            Sound(N::boom_near,At,.55,420.,1.25+.05*E.which);
            if(bSeen) { Effects.Emit(At,FVector::ZeroVector,FLinearColor(4.f,2.4f,.8f,1.f),Mask::Core,.12,1.9,2.,0.); Dust(At,7,.8,.6,.6,.8,1.2); for(int k=0;k<6;k++) Effects.Emit(At,FVector(Any(-7.f,7.f),-Any(1.f,9.f),Any(2.f,8.f)),FLinearColor(3.f,1.6f,.4f,1.f),Mask::Core,Any(.3f,.6f),.07,0.,9.8); }
            break;
        case Say::Crash: if(!Own(TEXT("boem_flat"),At,1.,900.)) { Sound(N::boom_big,At,1.,900.,.9); Sound(N::crunch_big,At,.9,600.,.8); } Sound(N::glass_smash,At,.6,320.,.9); if(bSeen) Dust(At-FVector(0.,0.,3.6),46,14.,6.,5.,2.6,3.4); break;
        case Say::Thud:
            Sound(N::landing_thud,At,E.which && KlankOf(TEXT("boem_schoorsteen"))!=N::Count?.45:1.,600.,.5); Sound(N::debris_patter,At,.9,300.,.85+Var); Sound(N::crunch_roll,At,.7,300.,.9); if(E.which) Sound(N::boom_near,At,.8,600.,.7);
            if(bSeen) { if(E.which) Dust(At,44,14.,2.2,1.,1.9,2.8,FLinearColor(.72f,.55f,.46f,.6f)); else Dust(At,30,14.,5.,1.,2.2,3.); }
            break;
        case Say::Plop: Sound(KlankOf(TEXT("boem_blokje"),N::pop),At,.75,260.,(KlankOf(TEXT("boem_blokje"))==N::Count?.62:.8)*FMath::Pow(2.,E.which*2./12.)); if(bSeen) Dust(At,5,E.size*8.,.6,.4,.6,.7); break;
        case Say::Ready: Sound(N::chime_win,At,.55,240.,1.); Sound(N::boing,At,.5,240.,.6); if(bSeen) Paper(At,40,5.); break;
        case Say::Finale: Sound(N::fanfare_hero,At,.5,120.,1.); Sound(N::kids_yay,At,.7,120.,1.); Paper(At,60,6.); break;
        case Say::Shoot: if(!Own(TEXT("boem_verf"),At,.9,200.,.94+.03*E.which+Var)) { Sound(N::pop,At,.8,190.,.55+.04*E.which+Var); Sound(N::whoosh,At,.35,120.,1.5); } if(bSeen) for(int k=0;k<7;k++) Effects.Emit(At,FVector(Any(-1.f,1.f),Any(-1.f,1.f),Any(-.4f,1.f))*1.6,FLinearColor(Dye.R,Dye.G,Dye.B,.55f),Mask::Smoke,Any(.3f,.6f),.16,.9,0.); break;
        case Say::Splash: Sound(KlankOf(TEXT("boem_klodder"),N::mud_splash),At,.65*E.size,120.,1.+Var); if(bSeen) Drops(At,FVector(0.,0.,1.),16,Dye,4.5); break;
        case Say::Colour: Sound(N::mud_splash,At,.5,130.,1.25+Var*2.); if(bSeen) Drops(At,FVector(B.guns[0].kick>B.guns[1].kick?-1.:-1.,0.,.6),10,Dye,3.4); break;
        case Say::Steps: Sound(N::post_clang,At,.22,30.,1.2+Var); break;
        default: break;
        }
    }
    // A drum of bubbles in the jars under his hands, and the press that breathes when he is near.
    if(B.gun>=0) Sounds.Hold(N::bubbles,.10,1.2);
    if(B.falls[0].t>1.1 && B.falls[0].t<Sloop::Bang) { const double Near=FMath::Clamp(1.1-FVector::Dist(Eye,FVector(BoomX+Sloop::FlatX,BoomY+Sloop::FlatY,8.))/160.,0.,1.); if(Near>0.) Sounds.Hold(N::crunch_roll,.35*Near*B.Shiver(),1.4); }
}
