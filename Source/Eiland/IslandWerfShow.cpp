// The working places, drawn and heard: the plane with its bridge, the train of carts, lorries, cranes and boxes, the belts with cases, the scanner that
// shows his bones, the scales; and his own picture at a window, in front with the wheel, or up in a crane. Game.werf (IslandWerf.cpp) moves it all.
#include "IslandGame.h"
#include "IslandStir.h"
#include "IslandNaamklank.h"
#include "IslandHal.inl"
#include "IslandSchip.inl"
#include "IslandKade.inl"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace werfshow
{
struct FKindOf { const TCHAR* Mesh; int Count; float Cull; };
// In the order of FWerfShow::EKind.
constexpr FKindOf Kinds[]={
    {TEXT("Trekker"),1,45000.f},{TEXT("KarVol"),3,45000.f},{TEXT("KarHalf"),3,45000.f},{TEXT("KarLeeg"),3,45000.f},{TEXT("Tankwagen"),1,60000.f},{TEXT("Duwer"),1,45000.f},{TEXT("Laadband"),1,45000.f},
    {TEXT("KofferA"),8,9000.f},{TEXT("KofferB"),8,9000.f},{TEXT("KofferC"),8,9000.f},
    {TEXT("Trekwagen"),4,90000.f},{TEXT("Bak0"),16,160000.f},{TEXT("Bak1"),16,160000.f},{TEXT("Bak2"),16,160000.f},{TEXT("Bak3"),16,160000.f},{TEXT("Straddle"),2,120000.f},{TEXT("Heftruck"),2,45000.f},{TEXT("KraanKat"),3,160000.f},{TEXT("KraanGrijper"),3,160000.f},{TEXT("KraanKabel"),3,90000.f}};
static_assert(UE_ARRAY_COUNT(Kinds)==FWerfShow::KindCount);
constexpr int Paints[]={0xe4572e,0x2f7fd0,0xf3b61f,0x5b9a3c,0x8a4fbf,0xe8559a,0x17a2b8,0xf2711c,0x74899a,0x2f9d8f};
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FTransform Stands(const Werf::At& A,double Up=0.) { return FTransform(FRotator(FMath::RadiansToDegrees(A.pitch),FMath::RadiansToDegrees(A.yaw),FMath::RadiansToDegrees(A.roll)),FVector(A.x,A.y,A.z+Up)*100.); }
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }

// Along the belt in the hall, in metres from where it begins: where a case lies, and which way.
FTransform OnBelt(double S)
{
    using namespace hal_;
    const int N=UE_ARRAY_COUNT(Band);
    for(int i=1;i<N;i++) {
        const FVector A(Band[i-1].x,Band[i-1].y,Band[i-1].z),B(Band[i].x,Band[i].y,Band[i].z); const double L=FVector::Dist(A,B);
        if(S<=L || i==N-1) { const FVector P=FMath::Lerp(A,B,FMath::Clamp(S/L,0.,1.)); FRotator R=(B-A).Rotation(); return FTransform(R,(P+FVector(HalInside.x,HalInside.y,HalInside.z))*100.); }
        S-=L;
    }
    return Away;
}
double BeltLong() { static const double L=[] { double Sum=0.; for(int i=1;i<int(UE_ARRAY_COUNT(hal_::Band));i++) Sum+=FMath::Sqrt(FMath::Square(hal_::Band[i].x-hal_::Band[i-1].x)+FMath::Square(hal_::Band[i].y-hal_::Band[i-1].y)+FMath::Square(hal_::Band[i].z-hal_::Band[i-1].z)); return Sum; }(); return L; }
}

bool AIslandPilot::DressWerf()
{
    auto& S=WerfShow;
    if(S.bTried) return S.Rows[0].Body!=nullptr;
    S.bTried=true;
    for(int k=0;k<FWerfShow::KindCount;k++) {
        const auto& Kind=werfshow::Kinds[k]; auto& Row=S.Rows[k];
        Row.Body=CastMesh(*FString::Printf(TEXT("/Game/Werf/SM_Werf%s.SM_Werf%s"),Kind.Mesh,Kind.Mesh),Kind.Count,Kind.Cull);
        if(!Row.Body) continue;
        for(int i=0;i<Kind.Count;i++) {
            const bool Case=k>=FWerfShow::CaseA && k<=FWerfShow::CaseC, Boxes=k>=FWerfShow::Box && k<=FWerfShow::BoxD;
            const FLinearColor C=werfshow::Pigment(k==FWerfShow::Tug?0xf3b61f:k==FWerfShow::Tanker?0xf4f5f3:k==FWerfShow::Pusher?0xffc21e:k==FWerfShow::Loader?0x0f8f9c:Case?werfshow::Paints[(i*3+k)%10]:Boxes?werfshow::Paints[k-FWerfShow::Box]:
                k==FWerfShow::Lorry?werfshow::Paints[(i*2+1)%8]:k==FWerfShow::Straddle?0xf2711c:k==FWerfShow::Fork?0xf3b61f:0x0f8f9c);
            const float Data[7]={C.R,C.G,C.B,-1.f,-1.f,-1.f,0.f};
            for(int d=0;d<7;d++) Row.Body->SetCustomDataValue(i,d,Data[d],false);
        }
        Row.Body->MarkRenderStateDirty();
        Row.Now.Init(werfshow::Away,Kind.Count); Row.Was=Row.Now;
    }
    // One lamp on the nose of the plane: it only burns after dark, when it rolls and he is near.
    S.Beam=NewObject<USpotLightComponent>(this);
    S.Beam->SetupAttachment(S.Jet?static_cast<USceneComponent*>(S.Jet):GetRootComponent()); S.Beam->SetMobility(EComponentMobility::Movable);
    S.Beam->SetRelativeLocationAndRotation(FVector(1090.,0.,165.),FRotator(-6.,0.,0.));
    S.Beam->SetIntensityUnits(ELightUnits::Candelas); S.Beam->SetIntensity(0.f); S.Beam->SetAttenuationRadius(7000.f); S.Beam->SetInnerConeAngle(9.f); S.Beam->SetOuterConeAngle(24.f);
    S.Beam->SetLightColor(FLinearColor(1.f,.95f,.84f)); S.Beam->SetCastShadows(false); S.Beam->SetVisibility(false); S.Beam->RegisterComponent();
    if(S.Bones) for(int m=0;m<S.Bones->GetNumMaterials();m++) S.Bones->SetCastShadow(false);
    return S.Rows[0].Body!=nullptr;
}

void AIslandPilot::AnimateWerf(double Dt)
{
    using K=FWerfShow; using namespace werfshow;
    auto& S=WerfShow; auto& W=Game.werf;
    AnimateSloop(Dt); AnimateVisser(Dt); AnimateRedding(Dt); AnimateJacht(Dt); AnimateZwaai(Dt); AnimateToren(Dt); AnimateRoei(Dt); AnimateSchijn(Dt); AnimateAarde(Dt); AnimateWindhal(Dt); WerfShow.Kleed.Step(*this,Dt);
    if(!W.ready || !DressWerf()) return;
    if(W.told.size()>64) W.told.clear();                                  // nobody plays along: nobody has to hear it
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const Pose& P=Game.Player();
    const bool Shown=!bGarage && !bDress, Moves=Dt>0. || S.bNew;
    const bool Yard=Shown && FMath::Abs(Eye.X-at::VX(480.))<760. && FMath::Abs(Eye.Y-at::VY(-30.))<700., Quay=Shown && FMath::Abs(Eye.X-PortEdge-50.)<1500. && FMath::Abs(Eye.Y-PortY)<1500.;
    const bool New=S.bNew || Yard!=S.bField || Quay!=S.bPort; S.bNew=false; S.bField=Yard; S.bPort=Quay;
    const auto Put=[&](int Kind,int i,const FTransform& At) { auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(i)) R.Now[i]=At; };
    const auto Clear=[&](int Kind) { for(auto& One:S.Rows[Kind].Now) One=Away; };
    if(Moves) for(int k=0;k<K::KindCount;k++) Clear(k);

    // ---- The plane.
    const auto& J=W.jet; const FVector JetAt(J.at.x,J.at.y,J.at.z); const double JetFar=FVector::Dist(Eye,JetAt);
    if(S.Jet) {
        const bool Up=Shown && JetFar<3600.;
        if(Up!=S.bJet || New) { S.Jet->SetVisibility(Up,true); S.bJet=Up; S.bRoom=true; }
        if(Up) {
            S.Jet->SetRelativeTransform(Stands(J.at));
            S.FanTurn=FMath::Fmod(S.FanTurn+Dt*(J.fan*2600.+(J.leg==Werf::Jet::Stand?20.:0.)),360.);
            for(auto* Fan:S.JetFan) if(Fan) Fan->SetRelativeRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(S.FanTurn)));
            if(S.JetGear) { S.JetGear->SetRelativeLocation(FVector(0.,0.,150.*(1.-J.wheels))); S.JetGear->SetVisibility(J.wheels>.03); }
            if(S.JetDoor) S.JetDoor->SetRelativeLocation(FVector(7.10+.95*FMath::SmoothStep(.15,1.,J.door),-.13*FMath::SmoothStep(0.,.2,J.door),0.)*100.);
            const bool Room=JetFar<70. || W.on==Werf::Window || W.on==Werf::Cockpit;
            if(S.JetRoom && Room!=S.bRoom) S.JetRoom->SetVisibility(Room); 
            S.bRoom=Room;
        }
        const bool Lit=Up && Game.weather.Night()>.35 && JetFar<420. && J.leg!=Werf::Jet::Stand && J.at.z<60.;
        if(S.Beam) { if(S.Beam->IsVisible()!=Lit) S.Beam->SetVisibility(Lit); if(Lit) S.Beam->SetIntensity(5200.f*float(Game.weather.Night())); }
    }

    if(Yard && Moves) {
        // The bridge, the tug, the belt loader, the steps for the crew.
        if(S.Bridge) S.Bridge->SetRelativeLocation(FVector(HalInside.x+hal_::EastWall+.16+6.9-3.*(1.-FMath::SmoothStep(0.,1.,J.bridge)),HalInside.y,HalInside.z)*100.);
        Put(K::Pusher,0,Stands(W.Tug()));
        const auto L=W.Loader(); Put(K::Loader,0,Stands(L));
        // Carts and lorry.
        for(const auto& R:W.riders) {
            if(R.what==werf::What::Train) {
                Put(K::Tug,0,Stands(R.Pose()));
                const bool Full=R.s<R.halts[0].s-.5 || (R.s<R.halts[0].s+.6 && R.v<.05);
                for(int w=1;w<=R.wagons;w++) Put(Full?(w==2?K::CartHalf:K::CartFull):(w==2?K::CartHalf:K::CartEmpty),w-1,Stands(R.Pose(w)));
            } else if(R.what==werf::What::Tank) Put(K::Tanker,0,Stands(R.Pose()));
        }
        // Cases on the belt of the hall: every five and a half metres one, and his own.
        const double Long=BeltLong(),Gap=5.6; int Next[3]={0,0,0};
        const auto Lay=[&](int Kind,const FTransform& At) { if(Next[Kind]<Kinds[K::CaseA+Kind].Count) Put(K::CaseA+Kind,Next[Kind]++,At); };
        S.BeltRun+=Dt*2.1;
        const bool Inside=FVector::Dist2D(Eye,FVector(HalInside.x,HalInside.y,0.))<95.;
        if(Inside) {
            const int First=int(FMath::FloorToDouble(S.BeltRun/Gap));
            for(int n=0;n*Gap<Long+Gap;n++) {
                const double At=S.BeltRun-Gap*(First-n); if(At<.1 || At>Long-.05) continue;
                const int Which=First-n; const uint32 Luck=GetTypeHash(Which*7919+13);
                FTransform T=OnBelt(At); T.ConcatenateRotation(FRotator(0.,(Luck>>8)%50-25.,0.).Quaternion());
                if(S.Mine>=0. && FMath::Abs(At-S.Mine)<1.1) continue;                  // his own lies there
                Lay(int(Luck%3),T);
            }
            if(S.Mine>=0.) { S.Mine+=Dt*2.1; if(S.Mine>Long) S.Mine=-1.; else Lay(S.MineKind,OnBelt(S.Mine)); }
        }
        if(S.Belt) S.Belt->SetScalarParameterValue(TEXT("Run"),float(FMath::Fmod(S.BeltRun,840.)));
        // Up the belt of the loader when the plane is filled, down when it has just come in.
        const double Work=W.Loads();
        if(Work>.98 && JetFar<160.) {
            const double Way=J.t<J.standFor*.42?-1.:1.,A=FMath::DegreesToRadians(17.);
            for(int n=0;n<4;n++) {
                const double U=FMath::Fmod(FMath::Fmod(J.t*.75*Way+n*2.,8.)+8.,8.); if(U<.25 || U>7.7) continue;
                const double X=-3.4+U; const FVector At(-.2+X*FMath::Cos(A),-.42,1.44+X*FMath::Sin(A));
                FTransform T(FRotator(17.,(n*37)%30-15.,0.),At*100.); Lay((n+1)%3,T*Stands(L));
            }
        }
        // The scales, the windsocks.
        if(S.Pointer) S.Pointer->SetRelativeRotation(FRotator(120.-240.*FMath::Clamp(W.pointer,-.03,1.06),0.,0.));
        for(int k=0;k<2;k++) if(S.Sock[k]) { const double T=Game.time*.31+k*1.7; S.Sock[k]->SetRelativeRotation(FRotator(-9.-7.*FMath::Sin(T*1.9)-3.*FMath::Sin(T*7.3),205.+16.*FMath::Sin(T)+5.*FMath::Sin(T*4.1),0.)); }
        // On the screen of the scanner: his own bones when he rides through on the belt, and otherwise what is in the cases.
        const double Middle=(hal_::ScanFrom+hal_::ScanTo)*.5,Wide=(hal_::ScanTo-hal_::ScanFrom)*.5-.5;
        const auto OnScreen=[&](UStaticMeshComponent* What,double X,bool bShow) {
            if(!What) return;
            if(What->IsVisible()!=bShow) What->SetVisibility(bShow);
            if(bShow) What->SetRelativeLocation(FVector(HalInside.x+Middle+FMath::Clamp(X,-Wide+.66,Wide-.66),HalInside.y+hal_::BeltY+1.368,HalInside.z+1.65)*100.);
        };
        const bool His=Inside && W.scan>.04;
        OnScreen(S.Bones,P.x-HalInside.x-Middle,His);
        if(Inside) {
            const int First=int(FMath::FloorToDouble(S.BeltRun/Gap)); const double From=hal_::ScanFrom+11.6,To=hal_::ScanTo+11.6; int Case=-1; double X=0.;
            for(int n=0;n*Gap<Long;n++) { const double At=S.BeltRun-Gap*(First-n); if(At>From-.2 && At<To+.3) { Case=First-n; X=At-11.6-Middle; } }
            for(int k=0;k<4;k++) OnScreen(S.BonesOf[k],X,!His && Case>=0 && int(GetTypeHash(Case*7919+13)/3%4)==k);
        } else for(auto* One:S.BonesOf) if(One && One->IsVisible()) One->SetVisibility(false);
    }

    if(Quay && Moves) DrawPort(Dt);
    if(Moves) for(int k=0;k<K::KindCount;k++) {
        auto& R=S.Rows[k]; if(!R.Body) continue;
        const bool Up=k<K::Lorry?Yard:Quay; if(R.Body->IsVisible()!=Up) R.Body->SetVisibility(Up);
        if(!Up) continue;
        for(int i=0;i<R.Now.Num();i++) if(New || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>160000.) R.Was[i]=R.Now[i];
        stir::Rows(R.Body,0,R.Now,R.Was);
        R.Was=R.Now;
    }
    WerfNooks();
    if(Dt>0. && Shown) WerfSounds(Dt);
}

// What he does in the hall: a case on the belt, checking in, an ice cream.
void AIslandPilot::WerfNooks()
{
    auto& S=WerfShow;
    if(Game.used<0 || Game.used>=int(Game.spots.size())) return;
    const char* Id=Game.spots[Game.used].id; const auto Is=[&](const char* Name) { return !FCStringAnsi::Strcmp(Id,Name); };
    auto& Dice=Effects.Random;
    if(Is("halband") && (S.Mine<0. || S.Mine>4.)) {
        S.Mine=.3; S.MineKind=S.Laid++%3; Sounds.Play(KlankOf(TEXT("werf_koffer"),ESound::landing_thud),.5,0.,1.+.08*(S.Laid%3)); Sounds.Play(ESound::ding,.25,0.,1.2,.3);
    } else if(Is("halbalie")) {
        Sounds.Play(KlankOf(TEXT("werf_dingdong"),ESound::ding),.5); Voice.Say(FName(*FString::Printf(TEXT("werf_omroep_%d"),1+S.Laid%2)),5.,3.); ++S.Laid;
        const FVector At(HalInside.x-4.5,HalInside.y+2.5,HalInside.z+3.3);
        for(int i=0;i<26;i++) { const double A=i*2.4; Effects.Emit(At,FVector(FMath::Cos(A)*2.2,FMath::Sin(A)*2.2,2.+Dice.FRand()*1.6),werfshow::Pigment(werfshow::Paints[i%10]),EIslandMask::Paper,2.2,.06,0.,2.6,Dice.FRandRange(-6.f,6.f)); }
    } else if(Is("halijs")) {
        Sounds.Play(ESound::pop,.6,0.,.9+.12*(S.Laid++%4)); Sounds.Play(ESound::magic_sparkle,.3);
        HomeLife.Scope=0.;
    } else if(Is("halkijker") || Is("schipkijker") || Is("torenkijker")) HomeLife.Scope=HomeLife.Scope>0.?0.:20.;
    else if(Is("schiptoeter")) {
        // The dolphin toots: low and long, then twice short, and the third time it sings.
        const int n=S.Horns++%3; Wreck.Jolt=FMath::Max(Wreck.Jolt,n==0?.16:.08);
        if(const ESound Horn=KlankOf(TEXT("werf_scheepshoorn")),Sings=KlankOf(TEXT("werf_dolfijnhoorn")); Horn!=ESound::Count) { if(n==1) { Sounds.Play(Horn,.8,0.,1.35); Sounds.Play(Horn,.7,0.,1.5,.55); } else Sounds.Play(n==2 && Sings!=ESound::Count?Sings:Horn,1.); }
        else if(n==0) { Sounds.Play(ESound::horn_boat,1.,0.,.46); Sounds.Play(ESound::horn_boat,.8,0.,.58); }
        else if(n==1) { Sounds.Play(ESound::horn_boat,.9,0.,.72); Sounds.Play(ESound::horn_boat,.8,0.,.92); }
        else { Sounds.Play(ESound::horn_boat,.75,0.,1.3); Sounds.Play(ESound::horn_boat,.6,0.,1.65); Sounds.Play(ESound::kids_yay,.35); }
        const FVector Mouth(PortEdge-13.,PortY+schip_::FunnelY,schip_::FunnelZ+.8);
        for(int i=0;i<34;i++) Effects.Emit(Mouth+FVector(Dice.FRandRange(-.9f,.9f),Dice.FRandRange(-.4f,.4f),i*.05),FVector(Dice.FRandRange(-.8f,.8f)+1.2,Dice.FRandRange(-.8f,.8f),Dice.FRandRange(4.f,9.f)),n==2?FLinearColor::MakeFromHSV8(uint8(i*7),150,255).CopyWithNewOpacity(.8f):FLinearColor(.96f,.97f,1.f,.75f),EIslandMask::Smoke,Dice.FRandRange(2.2f,4.f),.7,1.9,-.2);
        // All around the ship the water jumps up.
        for(int i=0;i<60;i++) { const double Sy=PortY-86.+i*3.,Sx=PortEdge-26.5-Dice.FRandRange(0.f,3.f); Effects.Emit(FVector(Sx,Sy,.1),FVector(Dice.FRandRange(-1.f,.3f),Dice.FRandRange(-.6f,.6f),Dice.FRandRange(3.f,7.f)),FLinearColor(.85f,.95f,1.f,.7f),EIslandMask::Drop,1.4,.10,.2,9.); }
    } else if(Is("bakeend")) {
        // Out they come: all the ducks at once, out of the door and over the quay. Next time they go another way.
        const int n=S.Spilt++; Sounds.Play(KlankOf(TEXT("werf_eendjes"),ESound::whoosh),.75); Sounds.Play(ESound::kids_yay,.4);
        for(int i=0;i<S.Ducks.Num();i++) {
            const int Which=S.Ducks[i]; if(Which<0 || Which>=int(Game.props.size())) continue;
            auto& T=Game.props[size_t(Which)]; if(FVector::Dist2D(FVector(T.x,T.y,0.),FVector(T.hx,T.hy,0.))<2.5 || n%2==1 || i%2==n%4/2) {
                T.x=T.hx; T.y=T.hy; T.z=T.hz+.35*(i%3); T.vx=-5.-Dice.FRand()*4.; T.vy=(i%5-2)*(.4+.3*(n%3)); T.vz=1.5+Dice.FRand()*2.5; T.awake=T.moved=true; T.rest=0.;
                if(T.body>=0) { auto& B=Game.bodies.bodies[size_t(T.body)]; B.x={T.x,T.y,T.z+.3}; B.v={T.vx,T.vy,T.vz}; B.w={Dice.FRandRange(-6.f,6.f),Dice.FRandRange(-6.f,6.f),0.}; Game.bodies.Moved(T.body); Game.bodies.Wake(T.body); }
            }
        }
        for(int i=0;i<20;i++) Effects.Emit(FVector(PortEdge+kade_::ToyX-5.6,PortY+kade_::ToyY,4.4),FVector(Dice.FRandRange(-8.f,-3.f),Dice.FRandRange(-2.f,2.f),Dice.FRandRange(1.f,4.f)),werfshow::Pigment(werfshow::Paints[i%8]),EIslandMask::Paper,2.4,.06,0.,3.,Dice.FRandRange(-6.f,6.f));
    }
}

// Everything that happened, from where it happened; and what hums as long as it runs.
void AIslandPilot::WerfSounds(double Dt)
{
    using Say=Werf::Say; using N=ESound; using Mask=EIslandMask;
    auto& S=WerfShow; auto& W=Game.werf; auto& R=Effects.Random;
    const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const auto Sound=[&](N Which,const FVector& At,double Gain,double Reach,double Rate) {
        const FVector To=At-Eye; const double Far=To.Size(),K=Gain*FMath::Square(FMath::Clamp(1.06-Far/Reach,0.,1.));
        if(K>.012) Sounds.Play(Which,K,.75*FVector::DotProduct(To/FMath::Max(1.,Far),Side),Rate);
    };
    // The sound that was made for this, when it is there; else what follows after the "or".
    const auto Own=[&](const TCHAR* Name,const FVector& At,double Gain,double Reach,double Rate=1.) { const N Which=KlankOf(Name); if(Which==N::Count) return false; Sound(Which,At,Gain,Reach,Rate); return true; };
    const auto Hum=[&](N Which,const FVector& At,double Gain,double Reach,double Rate) { const double K=Gain*FMath::Square(FMath::Clamp(1.04-FVector::Dist(At,Eye)/Reach,0.,1.)); if(K>.01) Sounds.Hold(Which,K,Rate); };
    if(W.events-S.Heard>32 || W.events<S.Heard) S.Heard=FMath::Max(0,W.events-32);
    for(;S.Heard<W.events;++S.Heard) {
        const auto& E=W.ring[size_t(S.Heard&31)]; const FVector At(E.x,E.y,E.z); const double Var=R.FRandRange(-.06f,.06f),Far=FVector::Dist(At,Eye);
        switch(E.what) {
        case Say::Toot: Sound(E.size>1.1?N::horn_truck:N::horn_small,At,.5*E.size,150.,1.1+Var*2.); break;
        case Say::Wave: Sound(N::horn_small,At,.28,60.,1.5+Var); break;
        case Say::Brake: Sound(N::tyre_skid,At,.16,70.,1.3+Var); break;
        case Say::Beep: if(!Own(TEXT("werf_piep"),At,.34,60.)) Sound(N::warn_beep,At,.30,60.,1.); break;
        case Say::Bridge: Sound(N::lift_hum,At,.42,70.,.8); break;
        case Say::Door: { static const N Shuts=KlankOf(TEXT("werf_deurvlieg"),N::door_slide); Sound(Shuts,At,.55,45.,Shuts==N::door_slide?.85:1.); break; }
        case Say::Engine: Sound(N::boost_whoosh,At,.4,220.,.6); break;
        case Say::Touch:                                                              // rubber on the runway: two puffs and a chirp
            if(!Own(TEXT("werf_touchdown"),At,.8,420.,1.+Var)) Sound(N::skid_hit,At,.6,420.,1.1+Var);
            if(Far<700.) for(int k=0;k<14;k++) Effects.Emit(At+FVector(R.FRandRange(-1.f,1.f),(k%2?1.9:-1.9)+R.FRandRange(-.4f,.4f),.15),FVector(R.FRandRange(4.f,13.f),R.FRandRange(-1.6f,1.6f),R.FRandRange(.6f,2.2f)),FLinearColor(.72f,.74f,.78f,.55f),Mask::Smoke,1.5,.5,2.6,-.2,R.FRandRange(-1.f,1.f));
            break;
        case Say::Clank: Sound(N::metal_clank,At,.30*E.size,60.,.85+Var); break;
        case Say::Grab: if(!Own(TEXT("werf_pak"),At,.7,160.,1.+Var)) Sound(N::post_clang,At,.5,140.,.7+Var); break;
        case Say::Set: if(!Own(TEXT("werf_zet"),At,.8,170.,1.+Var)) { Sound(N::landing_thud,At,.7,150.,.7+Var); Sound(N::metal_clank,At,.35,110.,.6); } if(Far<120.) for(int k=0;k<12;k++) { const double A=k*.524; Effects.Emit(At+FVector(FMath::Cos(A)*1.4,FMath::Sin(A)*3.,.1),FVector(FMath::Cos(A)*2.4,FMath::Sin(A)*2.4,.6),FLinearColor(.62f,.58f,.52f,.4f),Mask::Smoke,1.1,.35,1.3,-.1); } break;
        case Say::Splash:
            Sound(N::splash_big,At,.8*FMath::Max(.5,E.size),240.,.85+Var);
            if(Far<400.) for(int k=0;k<46;k++) { const double A=R.FRand()*2.*PI; Effects.Emit(At+FVector(FMath::Cos(A)*1.6,FMath::Sin(A)*4.6,.2),FVector(FMath::Cos(A)*R.FRandRange(1.f,4.f),FMath::Sin(A)*R.FRandRange(1.f,4.f),R.FRandRange(4.f,11.f)*E.size),FLinearColor(.86f,.94f,.98f,.8f),k%3?Mask::Spray:Mask::Foam,1.6,.35,1.1,9.8); }
            break;
        case Say::Cheer: if(!Own(TEXT("werf_giraf"),At,.8,90.,1.+Var)) Sound(N::kids_yay,At,.6,60.,1.); Sound(N::whoosh,At,.6,90.,.8); break;
        case Say::Ding: Sound(N::ding,At,.4,40.,1.); break;
        case Say::Scan: if(!Own(TEXT("werf_scan"),At,.6,40.)) Sound(N::radio_beep,At,.5,30.,1.25+Var); Sound(N::camera_flash,At,.3,30.,1.); break;
        case Say::Steps: Sound(N::door_slide,At,.25,20.,1.4); break;
        case Say::Chute: Sound(N::whoosh,At,.8,60.,.8); break;
        default: break;
        }
    }
    // The engines of the plane, and of whatever drives closest by.
    const auto& J=W.jet; const FVector Jet(J.at.x,J.at.y,J.at.z+3.);
    const bool Aboard=W.on==Werf::Window || W.on==Werf::Cockpit;
    if(J.fan>.02) { const N Fan=KlankOf(TEXT("werf_motoren"),N::jet_engine); if(Aboard) Sounds.Hold(Fan,.10+.26*J.fan,.55+.42*J.fan); else Hum(Fan,Jet,1.05*J.fan,J.leg==Werf::Jet::Up?1100.:520.,.62+.5*J.fan); }
    if(Aboard && J.at.z>20.) Sounds.Hold(N::wind_fast,.12+.10*FMath::Abs(J.steer),.7);
    double Best=1e9; const werf::Rider* Close=nullptr; FVector There;
    for(const auto& Q:W.riders) { const auto A=Q.Pose(); const FVector V(A.x,A.y,A.z+1.); const double D=FVector::Dist(V,Eye); if(D<Best) { Best=D; Close=&Q; There=V; } }
    if(Close && Best<130.) { const bool Small=Close->what==werf::What::Train || Close->what==werf::What::Fork; Hum(Small?N::engine_electric:N::engine_truck,There,Small?.30:.42,Small?55.:110.,.6+.09*Close->v); }
    // Inside the hall: people and the belt.
    const double In=FVector::Dist2D(Eye,FVector(HalInside.x,HalInside.y,0.)); if(In<42.) { Sounds.Hold(N::crowd_murmur,.16*FMath::Clamp((42.-In)/14.,0.,1.),1.); Hum(N::lift_hum,FVector(HalInside.x+6.,HalInside.y+hal_::BeltY,HalInside.z+.5),.12,24.,1.1); }
    if(W.on==Werf::Crane || (W.hoist.idle<2. && Best<400.)) { const double V=FMath::Abs(W.hoist.vo)+FMath::Abs(W.hoist.va)+FMath::Abs(W.hoist.vh); if(V>.1) Hum(KlankOf(TEXT("werf_kraan"),N::lift_hum),FVector(PortEdge-W.hoist.out,PortY+46.+W.hoist.along,24.),.4,160.,.55+.06*V); }
    // White lines behind the wing tips in a steep bend, dust from the engines on the ground.
    if(FVector::Dist(Jet,Eye)<900.) {
        if(FMath::Abs(J.at.roll)>.35 && J.at.z>30.) for(double Y:{-10.9,10.9}) { const auto Tip=W.InJet(-4.6,Y,3.3); Effects.Emit(FVector(Tip.x,Tip.y,Tip.z),FVector::ZeroVector,FLinearColor(.95f,.97f,1.f,.45f),Mask::Smoke,1.5,.16,.35,0.); }
        if(J.leg==Werf::Jet::Up && J.at.z<9. && R.FRand()<.6) { const auto Out=W.InJet(-8.5,R.FRand()<.5?-2.6:2.6,3.4); Effects.Emit(FVector(Out.x,Out.y,Out.z-1.),FVector(FMath::Cos(J.at.yaw)*-9.,FMath::Sin(J.at.yaw)*-9.,.8),FLinearColor(.6f,.6f,.62f,.22f),Mask::Smoke,1.7,.7,2.2,-.1,R.FRandRange(-1.f,1.f)); }
    }
    (void)Dt;
}

// The words for what E does here.
const TCHAR* AIslandPilot::WerfWords() const
{
    switch(Game.werf.Near(Game)) {
    case Werf::Offer::Board: return TEXT("Meevliegen!");
    case Werf::Offer::Off: return Game.werf.on==Werf::Blown || Game.werf.on==Werf::Cannon || Game.werf.on==Werf::Beam || Game.werf.zwaai.mine?TEXT("Klaar"):(Game.werf.on==Werf::Zoef && Game.werf.zwaai.plane.at.z>Zwaai::Floor+1.2)?TEXT("Springen!"):Game.werf.on==Werf::Scooped || (Game.werf.on==Werf::Plons && Game.werf.redding.t>Redding::Waits) || (Game.werf.on==Werf::Eend && Game.werf.jachten.t>Jachten::Waits+2.4)?TEXT("Springen!"):TEXT("Uitstappen");
    case Werf::Offer::Jump: return TEXT("Springen!");
    case Werf::Offer::Crane: return TEXT("Hijskraan!");
    case Werf::Offer::Wand: return TEXT("Zwaaien!");
    case Werf::Offer::Lever: return TEXT("Hap!");
    case Werf::Offer::Flat: case Werf::Offer::Pipe: return TEXT("Boem!");
    case Werf::Offer::Cannon: return TEXT("Verfkanon!");
    case Werf::Offer::Shine: return TEXT("Zoeklicht!");
    case Werf::Offer::Drill: return Game.werf.aarde.Open()?TEXT("Hendel!"):TEXT("Boren!");
    case Werf::Offer::Hole: return TEXT("Spring erin!");
    case Werf::Offer::Winch: case Werf::Offer::Valve: return TEXT("Draaien!");
    case Werf::Offer::Boat: return TEXT("Plons!");
    case Werf::Offer::Sail: return TEXT("Hijsen!");
    case Werf::Offer::Strike: { int k=0; Game.werf.jachten.Near(Game,&k); const auto& Q=Game.werf.jachten.sails[size_t(k)]; return Q.by>=0 && Game.werf.outside && Q.by!=int8_t(Game.words.me&7) && Q.since<6. && !Q.two?TEXT("Meetrekken!"):TEXT("Zeil neer"); }
    case Werf::Offer::Duck: return TEXT("Instappen!");
    case Werf::Offer::Zoef: return TEXT("Meevliegen!");
    case Werf::Offer::Swap: return TEXT("Wissel!");
    case Werf::Offer::Wheel: return Game.werf.wind.Fires()>=0.?TEXT(""):Game.werf.wind.power>=Windhal::Hardest?TEXT("Dak open!"):TEXT("Harder!");
    case Werf::Offer::Float: return TEXT("Zweven!");
    case Werf::Offer::Row: return Game.werf.roei.Mates()?TEXT("Meeroeien!"):TEXT("Roeien!");
    case Werf::Offer::Foam: return TEXT("Schuim!");
    default: return Game.werf.Busy()?TEXT(""):nullptr;
    }
}

// ---- His seat and his picture.
bool AIslandPilot::WerfSeat(FTransform& At) const
{
    if(Game.space.Hidden() && Raket.Within()) { At=RaketSeat(0); return true; }          // in the rocket, beside the window
    if(Game.space.trip==Spaceport::Floating && Game.ruimte.rides && Ster.Sled) { At=RuimteSeat(0); return true; }      // on the sledge between the stars
    if(!Game.werf.Busy()) return false;
    if(Game.werf.on==Werf::Draak) { At=DraakSeat(Game.werf.roei.place); return true; }
    const Werf::Seat Q=Game.werf.Sits();
    At=FTransform(FRotationMatrix::MakeFromXZ(FVector(Q.fx,Q.fy,Q.fz),FVector(Q.ux,Q.uy,Q.uz)).ToQuat(),FVector(Q.x,Q.y,Q.z)*100.);
    return true;
}

void AIslandPilot::WerfCamera(double Dt,const FTransform& Before,double Angle)
{
    auto& S=WerfShow; auto& W=Game.werf;
    const int Seat=int(W.on)*4+(W.on==Werf::Earth?W.aarde.out>=0.?2:W.aarde.Inside()?1:0:W.side>0?1:0);          // a new number is a new picture
    const bool Fresh=!S.bRiding || S.Seat!=Seat;
    if(Fresh) {
        S.bRiding=true; S.Seat=Seat; S.In=0.; S.From=Before.GetLocation(); S.FromTurn=Before.GetRotation(); S.FromFov=Angle; S.LookX=S.LookY=0.; S.Still=9.; S.Ease=0.; if(W.on==Werf::Cannon) S.LookY=.06; if(W.on==Werf::Beam && W.schijn.mine>=0) { const auto& L=W.schijn.lamps[size_t(W.schijn.mine)]; S.LookX=L.yaw; S.LookY=FMath::Max(.42,L.pitch); }
        S.Eye=FVector::ZeroVector; DinoShow.HandX=Chase.handX; DinoShow.HandY=Chase.handY;
    }
    const double Dx=Chase.handX-DinoShow.HandX,Dy=Chase.handY-DinoShow.HandY; DinoShow.HandX=Chase.handX; DinoShow.HandY=Chase.handY;
    if(FMath::Abs(Dx)+FMath::Abs(Dy)>1e-6) S.Still=0.; else S.Still+=Dt;
    const bool Shines=W.on==Werf::Beam,Gun=W.on==Werf::Cannon || Shines;                     // where he looks is where it points
    S.LookX=Gun?FMath::UnwindRadians(S.LookX+Dx+(Shines?W.schijn.keys:W.sloop.keys)*Dt*1.25):FMath::Clamp(S.LookX+Dx,-2.7,2.7); S.LookY=FMath::Clamp(S.LookY+Dy,Gun?-.24:-1.,Shines?1.22:.9);
    if(S.Still>4. && W.on!=Werf::Window && !Gun) { const double K=1.-FMath::Exp(-Dt*1.4); S.LookX-=S.LookX*K; S.LookY-=S.LookY*K; }
    FVector Eye; FQuat Turn; double Fov=78.;
    if(Shines) SchijnCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(W.on==Werf::Earth) AardeCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(W.on==Werf::Blown) WindhalCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(Gun) {
        // Behind the cannon and a little to the right of it, over his own head: where he looks is where it shoots. Every shot pushes the lens a hair back.
        const auto& B=W.sloop; const int k=FMath::Max(0,B.gun); const FRotator Way(FMath::RadiansToDegrees(S.LookY),FMath::RadiansToDegrees(S.LookX),0.); const FVector Ahead=FRotator(FMath::RadiansToDegrees(S.LookY)*.55,Way.Yaw,0.).Vector(),Right=FRotationMatrix(FRotator(0.,Way.Yaw,0.)).GetUnitAxis(EAxis::Y);
        const FVector Mid(BoomX+Sloop::GunX,BoomY+Sloop::GunY[k],Ground+Sloop::GunZ+Sloop::GunHigh);
        Eye=(Mid-Ahead*(4.7+.10*B.guns[k].kick)+Right*.95+FVector(0.,0.,1.35))*100.; Turn=Way.Quaternion(); Fov=80.; S.Boem.bGun=true;
    } else if(W.on==Werf::Crane) {
        // From behind his cabin, over the hook: what hangs in it and the ground below it are always in the picture.
        const auto& H=W.hoist; const FVector Hook(PortEdge-H.out+H.swayX,PortY+46.+H.along+H.swayY,H.high);
        const FVector Goal(PortEdge-H.out+8.6,PortY+46.+H.along+4.9,30.6);
        if(S.Eye.IsZero()) S.Eye=Goal; S.Eye+=(Goal-S.Eye)*(1.-FMath::Exp(-Dt*3.2));
        const FVector Aim=FMath::Lerp(Hook,FVector(Hook.X,Hook.Y,3.),.45)-S.Eye;
        FRotator Way=Aim.Rotation(); Way.Yaw+=FMath::RadiansToDegrees(S.LookX); Way.Pitch=FMath::Clamp(Way.Pitch+FMath::RadiansToDegrees(S.LookY),-88.,40.); Way.Roll=0.;
        Eye=S.Eye*100.; Turn=Way.Quaternion(); Fov=74.;
    } else if(W.on==Werf::Plons) ReddingCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(W.on==Werf::Zoef || W.zwaai.mine) ZwaaiCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(W.on==Werf::Draak) RoeiCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(W.on==Werf::Eend) JachtCamera(Dt,Fresh,Eye,Turn,Fov);
    else if(W.on==Werf::Scooped) {
        // In the net: from the side of the sea, a little above him, with the pier and whoever turns the winch behind him.
        const Werf::Seat Q=W.Sits(); const FVector Him(Q.x,Q.y,Q.z); const double A=-PI*.5+S.LookX; const FVector Ahead(FMath::Cos(A)*FMath::Cos(S.LookY),FMath::Sin(A)*FMath::Cos(S.LookY),FMath::Sin(S.LookY)-.16);
        const FVector Goal=Him-Ahead*7.4+FVector(0.,0.,1.2); if(S.Eye.IsZero()) S.Eye=Goal; S.Eye+=(Goal-S.Eye)*(1.-FMath::Exp(-Dt*5.)); S.Eye.Z=FMath::Max(S.Eye.Z,.9);
        Eye=S.Eye*100.; Turn=(Him+FVector(0.,0.,.4)-S.Eye).Rotation().Quaternion(); Fov=74.;
    } else {
        // Inside the plane: beside his head, so that he sees himself in the corner, the wing and the world. The picture leans with the plane, half as far.
        const bool Front=W.on==Werf::Cockpit;
        const Werf::At A=Front?W.InJet(6.62,.12,Werf::CabinFloor+1.42):W.InJet(-.62,W.side*.28,Werf::CabinFloor+1.24);
        FRotator Way(FMath::RadiansToDegrees(A.pitch),FMath::RadiansToDegrees(A.yaw),FMath::RadiansToDegrees(A.roll));
        const FRotator Look(FMath::RadiansToDegrees(S.LookY)+(Front?-5.:-9.),FMath::RadiansToDegrees(S.LookX)+(Front?-3.:W.side*58.),0.);
        Turn=Way.Quaternion()*Look.Quaternion(); Eye=FVector(A.x,A.y,A.z)*100.; Fov=Front?82.:80.;
        S.Eye=Eye*.01;
    }
    S.In=FMath::Min(1.,S.In+Dt/1.1);
    const double K=S.In*S.In*S.In*(S.In*(S.In*6.-15.)+10.);
    const bool Far=FVector::Dist(S.From,Eye)>2500.;                        // from somewhere else altogether: a cut, not a flight through walls
    if(Far && Fresh) { S.In=1.; if(auto* PC=Cast<APlayerController>(GetController())) if(PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
    Camera->SetWorldLocationAndRotation(S.In>=1.?Eye:FMath::Lerp(S.From,Eye,K),S.In>=1.?Turn:FQuat::Slerp(S.FromTurn,Turn,K));
    Camera->SetFieldOfView(float(S.In>=1.?Fov:FMath::Lerp(S.FromFov,Fov,K)));
    Camera->PostProcessSettings.MotionBlurAmount=.06f;
    const FRotator Now=Camera->GetComponentRotation(); ViewYaw=FMath::DegreesToRadians(Now.Yaw); ViewPitch=Gun?S.LookY:FMath::Clamp(FMath::DegreesToRadians(Now.Pitch),-.5,.2); if(Gun) ViewYaw=S.LookX;
    ViewClip=.1;
    // The same out of his own eyes (Q); at the cannon the picture is the aim, and stays.
    if(!Gun && W.Busy()) { const auto Q=W.Sits(); PerchCamera({320+Seat,{Q.x,Q.y,Q.z},{Q.fx,Q.fy,Q.fz},{Q.ux,Q.uy,Q.uz}},0,Dt); }
}

// The port: IslandWerfKade.inl puts down what stands, here is what moves.
void AIslandPilot::DrawPort(double Dt)
{
    using K=FWerfShow; using namespace werfshow;
    auto& S=WerfShow; const auto& W=Game.werf;
    const auto Put=[&](int Kind,int i,const FTransform& At) { auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(i)) R.Now[i]=At; };
    // A box: its colour also says which animal is on it. Repainted only when another one takes its place in the row.
    int Next[4]={0,0,0,0};
    const auto Crate=[&](int Colour,const FTransform& At) {
        const int k=Colour&3,i=Next[k]++; auto& R=S.Rows[K::Box+k]; if(!R.Body || !R.Now.IsValidIndex(i) || i>=16) return;
        R.Now[i]=At; if(S.Ink[k][i]==Colour+1) return;
        S.Ink[k][i]=Colour+1; R.Was[i]=At; const FLinearColor C=Pigment(Paints[Colour%8]); R.Body->SetCustomDataValue(i,0,C.R,false); R.Body->SetCustomDataValue(i,1,C.G,false); R.Body->SetCustomDataValue(i,2,C.B,true);
    };
    for(const auto& B:W.boxes) Crate(B.colour,FTransform(FRotator(0.,FMath::RadiansToDegrees(B.yaw),B.z<2.?2.2*FMath::Sin(W.clock*.9+B.colour):0.),FVector(B.x,B.y,B.z)*100.));
    int Lorry=0,High=0,Fork=0;
    for(const auto& R:W.riders) {
        const auto A=R.Pose();
        if(R.what==werf::What::Truck) { Put(K::Lorry,Lorry++,Stands(A)); if(R.load) Crate(R.cargo,FTransform(FRotator::ZeroRotator,FVector(-Werf::LorryBed,0.,1.38+4.5*FMath::SmoothStep(0.,1.,R.hold))*100.)*Stands(A)); }
        else if(R.what==werf::What::Straddle) { Put(K::Straddle,High++,Stands(A)); Werf::At B; W.Carries(R,B); Crate(R.colour?6:1,Stands(B)); }
        else if(R.what==werf::What::Fork) Put(K::Fork,Fork++,Stands(A));
    }
    // The cranes: [0] and [1] by themselves, [2] his: the giraffe.
    constexpr double Boom=3.09+29.35;
    for(int k=0;k<3;k++) {
        const bool His=k==2; const double Y=His?PortY+46.+W.hoist.along:W.lifters[size_t(k)].y,Out=His?W.hoist.out:W.lifters[size_t(k)].out,Up=His?W.hoist.high:W.lifters[size_t(k)].high;
        if(S.Crane[k]) S.Crane[k]->SetRelativeLocation(FVector(PortEdge+10.,Y,3.09)*100.);
        const double Sx=His?W.hoist.swayX:0.,Sy=His?W.hoist.swayY:0.;
        Put(K::Trolley,k,FTransform(FRotator::ZeroRotator,FVector(PortEdge-Out,Y,3.09)*100.));
        const FVector Top(PortEdge-Out,Y,Boom),Low(PortEdge-Out+Sx,Y+Sy,Up); const FVector Fall=Top-Low; const FQuat Lean=FQuat::FindBetweenNormals(FVector::UpVector,Fall.GetSafeNormal());
        Put(K::Grip,k,FTransform(Lean,Low*100.));
        Put(K::Cable,k,FTransform(Lean,(Low+Fall.GetSafeNormal()*1.02)*100.,FVector(1.,1.,FMath::Max(.1,Fall.Size()-1.02))));
        if(His) continue;
        const auto& L=W.lifters[size_t(k)];
        if(L.holds) Crate(L.colour,FTransform(FRotator(0.,90.,0.),FVector(PortEdge-Out,Y,Up-2.6)*100.));
        // The one that is next waits below in the hold, or comes up there.
        const double Z=W.Rises(k); if(Z>-900.) Crate(W.HoldColour(k),FTransform(FRotator(0.,90.,0.),FVector(PortEdge+Werf::ShipX,Y,Z)*100.));
    }
    // The great screen: a line of light that opens, and then what is in it.
    for(int k=0;k<6;k++) {
        auto* One=S.Seen[k]; if(!One) continue;
        const int Kind=W.inside<0?-1:W.inside/8,Which=Kind==1?W.inside%8:Kind==2?4:Kind==3?5:-1; const bool Up=k==Which && W.glance>.03;
        if(One->IsVisible()!=Up) One->SetVisibility(Up);
        if(Up) { const double G=FMath::Min(1.,W.glance*1.05),Nod=k>=4?.35*FMath::Sin(Game.time*2.1):0.; One->SetRelativeTransform(FTransform(FRotator::ZeroRotator,FVector(PortEdge+34.+Nod,PortY+Werf::HallY+13.60,3.09+10.4+(k==4?.1:.35))*100.,FVector(5.6,4.,5.6*FMath::Max(.02,G)))); }
    }
    // The barrier at the gate opens for whoever comes.
    { const Pose& P=Game.Player(); const bool Near=FMath::Abs(P.x-PortEdge-58.)<14. && FMath::Abs(P.y-PortY-207.)<20. && P.z<12.; const double Was=S.Open;
      S.Open=FMath::Clamp(S.Open+(Near?Dt*1.5:-Dt*.8),0.,1.); if(Was==0. && S.Open>0.) { Sounds.Play(ESound::lift_hum,.22,0.,1.5); Sounds.Play(ESound::ding,.2,0.,1.4); }
      if(S.Open!=Was || S.bNew) for(int k=0;k<2;k++) if(S.Arm[k]) S.Arm[k]->SetRelativeRotation(FRotator(4.+78.*FMath::InterpEaseInOut(0.,1.,S.Open,2.)+(S.Open>.98?1.5*FMath::Sin(Game.time*9.)*FMath::Max(0.,1.-Game.time):0.),k?180.:0.,0.)); }
}
