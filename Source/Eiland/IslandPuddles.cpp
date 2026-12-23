#include "IslandGame.h"
#include "IslandChassis.h"
#include "IslandPace.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

// What the rain leaves behind. Puddles grow on flat ground under the open sky and dry up again from the rim.
// One sheet draws them (M_Puddle in Tools/Light.py) from two small maps: where water gathers, the same for ever, and how
// high the ground round him lies. The game reads the same maps, so whatever he sees he can splash through: with his boots,
// with a jump, with every wheel. It is only show: no puddle slows a ride down.
using namespace island;

double IslandTune(const TCHAR* Key,double Value);

namespace puddle {
uint32 Mixed(uint32 V) { V^=V>>16; V*=0x7feb352dU; V^=V>>15; V*=0x846ca68bU; V^=V>>16; return V; }
double Slope(int X,int Y,int Period,uint32 Seed,double Dx,double Dy)
{
    const uint32 K=Mixed(uint32((X%Period+Period)%Period)*7919u+uint32((Y%Period+Period)%Period)*104729u+Seed);
    const double A=(K>>8)*(6.283185/16777216.);
    return FMath::Cos(A)*Dx+FMath::Sin(A)*Dy;
}
// Hills that repeat after `Period` cells.
double Hills(double X,double Y,int Period,uint32 Seed)
{
    const int I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y); const double Fx=X-I,Fy=Y-J;
    const auto Soft=[](double T) { return T*T*T*(T*(T*6.-15.)+10.); };
    const double U=Soft(Fx),V=Soft(Fy);
    return FMath::Lerp(FMath::Lerp(Slope(I,J,Period,Seed,Fx,Fy),Slope(I+1,J,Period,Seed,Fx-1.,Fy),U),
        FMath::Lerp(Slope(I,J+1,Period,Seed,Fx,Fy-1.),Slope(I+1,J+1,Period,Seed,Fx-1.,Fy-1.),U),V);
}
double Rise(double A,double B,double X) { const double T=FMath::Clamp((X-A)/(B-A),0.,1.); return T*T*(3.-2.*T); }
}

void AIslandPilot::LayPuddles()
{
    auto& S=Puddles;
    constexpr int N=FPuddles::Fine;
    auto* Stuff=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Puddle.M_Puddle"));
    if(!Stuff) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_PUDDLE_MISSING")); return; }
    // Where water gathers, as a rank between 0 and 1: `Level` above 1-x means that a share x of the ground is wet there.
    TArray<TPair<float,int32>> Rank; Rank.SetNumUninitialized(N*N);
    for(int j=0;j<N;j++) for(int i=0;i<N;i++) {
        const double X=double(i)/N,Y=double(j)/N;
        const double Bend=.035*puddle::Hills(X*24.,Y*24.,24,5u);
        Rank[j*N+i]={float(.62*puddle::Hills((X+Bend)*30.,(Y-Bend)*30.,30,1u)+.3*puddle::Hills(X*67.,Y*67.,67,2u)+.12*puddle::Hills(X*150.,Y*150.,150,3u)+.34*puddle::Hills(X*9.,Y*9.,9,4u)),j*N+i};
    }
    Rank.Sort([](const TPair<float,int32>& A,const TPair<float,int32>& B) { return A.Key<B.Key; });
    S.Level.SetNumUninitialized(N*N);
    for(int k=0;k<N*N;k++) S.Level[Rank[k].Value]=float(k)/(N*N-1);
    auto* Map=UTexture2D::CreateTransient(N,N,PF_R16F);
    Map->SRGB=0; Map->Filter=TF_Bilinear; Map->CompressionSettings=TC_HDR; Map->NeverStream=true;
    { auto& Mip=Map->GetPlatformData()->Mips[0]; auto* To=static_cast<FFloat16*>(Mip.BulkData.Lock(LOCK_READ_WRITE)); for(int k=0;k<N*N;k++) To[k]=FFloat16(S.Level[k]); Mip.BulkData.Unlock(); }
    Map->UpdateResource();
    constexpr int G=FPuddles::Grid;
    S.Floors=UTexture2D::CreateTransient(G,G,PF_G32R32F);
    S.Floors->SRGB=0; S.Floors->Filter=TF_Bilinear; S.Floors->CompressionSettings=TC_HDR; S.Floors->NeverStream=true;
    { auto& Mip=S.Floors->GetPlatformData()->Mips[0]; FMemory::Memzero(Mip.BulkData.Lock(LOCK_READ_WRITE),G*G*sizeof(FVector2f)); Mip.BulkData.Unlock(); }
    S.Floors->UpdateResource();
    S.High.Init(-1.e6f,G*G); S.Open.Init(0.f,G*G); S.Give.Init(0.f,G*G); S.Of.Init(FIntPoint(MAX_int32,0),G*G);
    S.Look=UMaterialInstanceDynamic::Create(Stuff,this);
    S.Look->SetTextureParameterValue(TEXT("Puddles"),Map); S.Look->SetTextureParameterValue(TEXT("Ground"),S.Floors);
    S.Sheet=NewObject<UDecalComponent>(this);
    S.Sheet->SetupAttachment(GetRootComponent());
    S.Sheet->SetUsingAbsoluteLocation(true); S.Sheet->SetUsingAbsoluteRotation(true);
    S.Sheet->DecalSize=FVector(1600.,6700.,6700.);
    S.Sheet->SetDecalMaterial(S.Look);
    S.Sheet->SetFadeScreenSize(0.f);
    S.Sheet->SetRelativeRotation(FRotator(-90.,0.,0.));
    S.Sheet->RegisterComponent();
    S.Sheet->SetVisibility(false);
    LightKeep.Add(Map); LightKeep.Add(S.Floors); LightKeep.Add(S.Look);
}

// How deep a puddle is under this point: 0 for dry, 1 for a good one.
double AIslandPilot::PuddleAt(double X,double Y,double Z) const
{
    const auto& S=Puddles;
    const double Wet=Game.weather.wet;
    if(!S.Sheet || Wet<.05 || !S.Level.Num()) return 0.;
    constexpr int G=FPuddles::Grid,N=FPuddles::Fine;
    const FIntPoint C(FMath::FloorToInt(X/FPuddles::Cell),FMath::FloorToInt(Y/FPuddles::Cell));
    const int K=((C.Y%G+G)%G)*G+(C.X%G+G)%G;
    if(S.Of[K]!=C || S.Give[K]<=0.f || FMath::Abs(Z-S.High[K])>.4) return 0.;
    const auto At=[&](int I,int J) { return double(S.Level[((J%N+N)%N)*N+(I%N+N)%N]); };
    const double U=X/FPuddles::Span*N-.5,V=Y/FPuddles::Span*N-.5; const int I=FMath::FloorToInt(U),J=FMath::FloorToInt(V);
    const double P=FMath::Lerp(FMath::Lerp(At(I,J),At(I+1,J),U-I),FMath::Lerp(At(I,J+1),At(I+1,J+1),U-I),V-J);
    return puddle::Rise(0.,.05,P-(1.-Wet*FPuddles::Much))*S.Give[K];
}

// A ring that spreads over a puddle, a pool or the sea.
void AIslandPilot::Ripple(double X,double Y,double Power)
{
    auto& S=Puddles;
    S.Rings[S.Next]={FVector2D(X,Y),Game.time,Power}; S.Next=(S.Next+1)%8;
}

void AIslandPilot::UpdatePuddles(double Dt)
{
    PACE(Puddles);
    using Mask=EIslandMask;
    auto& S=Puddles;
    auto& Fx=Effects;
    const double T=Game.time, Wet=Game.weather.wet;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // The rings, for every material that draws water.
    if(Heavens.Dials) if(auto* Set3=GetWorld()->GetParameterCollectionInstance(Heavens.Dials)) {
        static const FName Names[8]={TEXT("Ring0"),TEXT("Ring1"),TEXT("Ring2"),TEXT("Ring3"),TEXT("Ring4"),TEXT("Ring5"),TEXT("Ring6"),TEXT("Ring7")};
        for(int i=0;i<8;i++) {
            const auto& R=S.Rings[i]; const double Age=T-R.Born; const bool On=R.Power>0. && Age>=0. && Age<3.4;
            if(On || S.bRing[i]) Set3->SetVectorParameterValue(Names[i],On?FLinearColor(float(R.At.X),float(R.At.Y),float(Age),float(R.Power)):FLinearColor(0.f,0.f,0.f,0.f));
            S.bRing[i]=On;
        }
    }
    if(!S.Sheet) return;
    const auto Sample=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const bool Near=FVector::DistSquared(Eye,FVector(P.x,P.y,P.z))<60.*60.;
    const FVector Middle=Near?FVector(P.x,P.y,P.z):FVector(Eye.X,Eye.Y,FMath::Max(0.,Surface(Eye.X,Eye.Y)));
    const bool Show=(Wet>.03 || Terrain(Middle.X,Middle.Y)<5.) && !Ocean.bUnder && Eye.Z-Middle.Z<70.;      // on the beach there is always wet sand
    if(Show!=S.bShown) { S.bShown=Show; S.Sheet->SetVisibility(Show); }
    if(Show) {
        // The ground round him, a few hundred squares a frame. The map goes round and round, so only what is new is looked up.
        constexpr int G=FPuddles::Grid;
        if(FMath::Abs(Middle.Z-S.Storey)>3.2) { S.Storey=Middle.Z; if(FVector2D::Distance(FVector2D(Middle),S.Was)>30. || Dt<=0.) for(auto& C:S.Of) C=FIntPoint(MAX_int32,0); }
        S.Was=FVector2D(Middle);
        const int Ci=FMath::FloorToInt(Middle.X/FPuddles::Cell),Cj=FMath::FloorToInt(Middle.Y/FPuddles::Cell);
        int Budget=Dt<=0. || bPhoto || bWaking?2600:260; bool Changed=false;
        for(int Ring=0;Ring<G/2 && Budget>0;Ring++) for(int j=-Ring;j<=Ring && Budget>0;j++) for(int i=-Ring;i<=Ring;i+=(FMath::Abs(j)==Ring?1:FMath::Max(1,2*Ring))) {
            const FIntPoint C(Ci+i,Cj+j); const int K=((C.Y%G+G)%G)*G+(C.X%G+G)%G;
            if(S.Of[K]==C) continue;
            const double X=(C.X+.5)*FPuddles::Cell,Y=(C.Y+.5)*FPuddles::Cell, Land=Surface(X,Y);
            S.Of[K]=C; Changed=true; Budget--;
            if(Land<.95 && !(Game.paved && Game.paved(X,Y,Land))) { S.High[K]=float(Land); S.Open[K]=-1.f; continue; }      // the beach: wet sand along the water instead of puddles
            const double Z=Game.Floor(X,Y,FMath::Max(S.Storey,Land)+1.2);
            const bool Sky=Game.Floor(X,Y,Z+45.)<Z+.5;
            const bool Firm=Game.paved && Game.paved(X,Y,Z);
            S.High[K]=float(Z);
            S.Open[K]=Sky?float((Firm?1.:.55*(1.-Desert(X,Y)))*(1.-Snowfield(X,Y,Z))*(1.-Strand(X,Y))):0.f;
            if(Budget<=0) break;
        }
        if(Changed) {
            // Only where the ground is level: water runs off a slope.
            auto* Copy=new TArray<FVector2f>(); Copy->SetNumUninitialized(G*G);
            for(int j=0;j<G;j++) for(int i=0;i<G;i++) {
                const int K=j*G+i,L=j*G+(i+G-1)%G,R=j*G+(i+1)%G,D=((j+G-1)%G)*G+i,U=((j+1)%G)*G+i;
                const float H=S.High[K]; const double Tilt=FMath::Max(FMath::Max(FMath::Abs(S.High[L]-H),FMath::Abs(S.High[R]-H)),FMath::Max(FMath::Abs(S.High[D]-H),FMath::Abs(S.High[U]-H)))/FPuddles::Cell;
                S.Give[K]=S.Open[K]<0.f?-1.f:S.Open[K]*float(1.-puddle::Rise(.035,.11,Tilt));
                (*Copy)[K]=FVector2f(H,S.Give[K]);
            }
            static const FUpdateTextureRegion2D Whole(0,0,0,0,G,G);
            S.Floors->UpdateTextureRegions(0,1,&Whole,G*sizeof(FVector2f),sizeof(FVector2f),reinterpret_cast<uint8*>(Copy->GetData()),[Copy](uint8*,const FUpdateTextureRegion2D*) { delete Copy; });
        }
        S.Sheet->SetWorldLocation(FVector(Middle.X,Middle.Y,Middle.Z)*100.);
        S.Look->SetVectorParameterValue(TEXT("Middle"),FLinearColor(float(Middle.X),float(Middle.Y),0.f,0.f));
        S.Look->SetScalarParameterValue(TEXT("Much"),float(FPuddles::Much));
    }
    if(Dt<=0.) { S.bUp=false; S.Road=0.; for(bool& In:S.bIn) In=false; return; }
    const FLinearColor Water(.74f,.82f,.9f,.8f);
    const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Side(-Ahead.Y,Ahead.X,0.);
    const double Speed=FMath::Abs(P.speed);
    // Everything a wheel throws up: a sheet that leans out to the side and tears, drops that fly on from its edge, and a little mist.
    const auto Throw=[&](const FVector& At,const FVector& Out,const FVector& Go,double Power,int Many) {
        for(int k=0;k<Many;k++) {
            if(k%3==0 && (Many>3 || Fx.Random.FRand()<.55f)) {
                auto& M=Fx.Emit(At+Out*.10+Go.GetSafeNormal()*Sample(-.35,.35),Out*Sample(3.4,7.2)*Power+Go*Sample(.40,.62),Water.CopyWithNewOpacity(float(Sample(.55,.85))),Mask::Splash,Sample(.34,.58),Sample(.26,.46)*(.4+.6*Power),Sample(.75,1.55)*(.35+.65*Power),0.);
                M.Pose=FIslandEffects::FMote::Standing; M.Drag=.6;
            }
            const FVector Way=Out*Sample(1.2,5.6)*Power+Go*Sample(.12,.42)+FVector(0.,0.,Sample(1.4,4.8)*Power);
            if(k%2==0) { auto& M=Fx.Emit(At+Out*.12,Way,Water.CopyWithNewOpacity(.55f),Mask::Spray,Sample(.35,.65),.10,.85*Power,8.5); M.Pose=FIslandEffects::FMote::Flying; }
            for(int n=0;n<2;n++) Fx.Emit(At+Out*.1,Way*Sample(.9,1.35)+FVector(Sample(-.8,.8),Sample(-.8,.8),Sample(0.,1.4)),FLinearColor(.82f,.9f,.97f,.9f),Mask::Drop,Sample(.5,.95),Sample(.010,.034),.0,12.);
        }
        if(Many>3) Fx.Emit(At,Go*.3+FVector(0.,0.,.8),Water.CopyWithNewOpacity(.07f),Mask::Smoke,Sample(.5,.9),.3,1.4*Power,.8,Sample(-1.,1.));
    };
    if(Game.Driving() && !Game.airborne && Wet>.05 && Near) {
        const Undercart& Frame=UndercartOf(Game.Ride());
        S.Clock+=Dt;
        const bool Beat=S.Clock>.018; if(Beat) S.Clock=0.;
        for(int i=0;i<4;i++) {
            const double D=i%2?1.:-1.;
            const FVector Tyre=FVector(P.x,P.y,P.z)+Ahead*(i<2?Frame.front:-Frame.rear)+Side*(D*(Frame.half+.05))+FVector(0.,0.,.06);
            const double Deep=PuddleAt(Tyre.X,Tyre.Y,P.z);
            const bool In=Deep>.25 && Speed>1.2;
            const double Power=FMath::Clamp(Speed/20.,.22,1.5)*FMath::Min(1.,Deep+.3);
            if(In && !S.bIn[i]) {
                Throw(Tyre,Side*D,Ahead*P.speed,Power,int(8+10*Power));
                if(T-S.Splash>.16) { S.Splash=T; Sounds.Play(Speed>13.?ESound::splash_big:ESound::splash_small,FMath::Min(.62,.16+.026*Speed),.35*D,FMath::Lerp(1.5,1.05,FMath::Min(1.,Speed/30.))+Sample(-.08,.08)); }
                Ripple(Tyre.X,Tyre.Y,.5+.4*Power);
            } else if(In && Beat) Throw(Tyre,Side*D,Ahead*P.speed,Power,Speed>9.?2:1);
            S.bIn[i]=In;
        }
        if(Beat && Speed>1. && T-S.Trail>.35) for(int i=0;i<4;i++) if(S.bIn[i]) { S.Trail=T; Ripple(P.x+Ahead.X*(i<2?Frame.front:-Frame.rear)+Side.X*(i%2?.8:-.8),P.y+Ahead.Y*(i<2?Frame.front:-Frame.rear)+Side.Y*(i%2?.8:-.8),.4); break; }
    }
    if(Game.active==Foot && !Game.swim && Near) {
        const double Top=Terrain(P.x,P.y)<.6?WaterTop(FVector(P.x,P.y,0.)):-9.;
        const bool Wading=Top>P.z+.04 && Top<P.z+1.4;
        const double Deep=Wading?1.:PuddleAt(P.x,P.y,P.z);
        const bool Up=P.z>Game.Floor(P.x,P.y,P.z+.3)+.3;
        S.Fall=Up?FMath::Min(S.Fall,P.vz):S.Fall;
        const FVector Foot3(P.x,P.y,(Wading?Top:P.z)+.04);
        if(!Up && S.bUp && Deep>.25) {
            // Both boots at once: the whole puddle jumps up around him.
            const double Power=FMath::Clamp(-S.Fall/6.,.55,1.4);
            for(int i=0;i<70;i++) {
                const double A=i*2.399+Sample(-.2,.2); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                const bool Drop=(i&1)!=0;
                Fx.Emit(Foot3+Out*Sample(.15,.4),(Out*Sample(1.,3.4)+FVector(0.,0.,Sample(2.2,5.6)))*Power,Drop?FLinearColor(.82f,.9f,.97f,.9f):Water,Drop?Mask::Drop:(i&3)!=0?Mask::Spray:Mask::Foam,Sample(.5,1.),Drop?Sample(.014,.04):.1,Drop?0.:.95,Drop?11.:9.,Sample(-1.,1.));
            }
            for(int i=0;i<3;i++) Ripple(P.x+Sample(-.25,.25),P.y+Sample(-.25,.25),1.);
            Sounds.Play(ESound::splash_big,.42+.12*Power,0.,1.3+Sample(-.1,.1));
            if(T-S.Cheer>25.) { S.Cheer=T; Sounds.Play(ESound::kids_yay,.2,.2,1.12); }
        } else if(!Up && Deep>.25 && Speed>.4) {
            S.Road+=Speed*Dt;
            if(S.Road>.72) {
                S.Road=0.; S.bLeft=!S.bLeft;
                const FVector At=Foot3+Side*(S.bLeft?.14:-.14)+Ahead*.15;
                const double Power=FMath::Clamp(Speed/5.,.35,1.1);
                for(int i=0;i<int(7+9*Power);i++) {
                    const double A=Sample(0.,6.283); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); const bool Drop=i%3!=0;
                    Fx.Emit(At+Out*.08,Out*Sample(.4,1.7)*Power+Ahead*Speed*.45+FVector(0.,0.,Sample(.8,2.6)*Power),Water,Drop?Mask::Drop:Mask::Spray,Sample(.25,.5),Drop?Sample(.008,.022):.05,Drop?0.:.5,9.5,Sample(-1.,1.));
                }
                Ripple(At.X,At.Y,.65*Power);
                if(T-S.Splash>.1) { S.Splash=T; Sounds.Play(ESound::splash_small,.1+.16*Power,S.bLeft?.12:-.12,1.35+Sample(-.15,.2)); }
            }
        }
        if(!Up) S.Fall=0.;
        S.bUp=Up;
    } else S.bUp=false;
    // The others splash through them as well.
    if(Wet>.2) for(int i=0;i<Cars.Num();i++) {
        if(!Cars[i].Root || Cars[i].Driver<0) continue;
        const FTransform& Now=Cars[i].Root->GetComponentTransform(); const FVector At=Now.GetLocation()*.01;
        if(FVector::DistSquared(At,Eye)>42.*42. || Fx.Random.FRand()>Dt*30.) continue;
        const FVector Front=Now.GetUnitAxis(EAxis::X),Over=Now.GetUnitAxis(EAxis::Y);
        const FVector Was=S.Seen.FindOrAdd(i,At); const FVector Go=(At-Was); S.Seen[i]=At;
        if(Go.SizeSquared()<.01 || Go.SizeSquared()>9.) continue;
        for(double D:{-1.,1.}) { const FVector Tyre=At+Over*(D*.8)-Front*1.3; if(PuddleAt(Tyre.X,Tyre.Y,At.Z)>.3) Throw(FVector(Tyre.X,Tyre.Y,At.Z+.05),Over*D,Front*9.,.6,2); }
    }
    // Where the sea meets something steep, a quay or a rock, the waves jump up against it: a little on a fine day, man-high in a storm.
    const FLinearColor White(.9f,.96f,1.f,.72f);
    if(!Ocean.bUnder && Eye.Z<60.) {
        S.Surge+=Dt*(5.+26.*Game.weather.wind);
        for(;S.Surge>1.;S.Surge-=1.) {
            const double A=Sample(0.,6.283),R=8.+62.*FMath::Sqrt(Sample(0.,1.)); const FVector2D To(FMath::Cos(A),FMath::Sin(A));
            const double X=Eye.X+Camera->GetForwardVector().X*26.+To.X*R,Y=Eye.Y+Camera->GetForwardVector().Y*26.+To.Y*R;
            if(Terrain(X,Y)>-1.2) continue;
            for(int k=0;k<8;k++) {
                const double B=k*.7854; const FVector Out2(FMath::Cos(B),FMath::Sin(B),0.);
                if(Surface(X+Out2.X*3.,Y+Out2.Y*3.)<.9 && !Game.Obstructed(X+Out2.X*3.,Y+Out2.Y*3.,.6,.3)) continue;
                const double Wild=.35+1.5*Game.weather.wind*Sample(.5,1.); const FVector Foot4(X+Out2.X*1.7,Y+Out2.Y*1.7,WaterTop(FVector(X,Y,0.))+.1), Run(-Out2.Y,Out2.X,0.);
                for(int n=0;n<int(5+9*Wild);n++) {
                    const bool Drop=(n&1)!=0;
                    Fx.Emit(Foot4+Run*Sample(-1.4,1.4),Out2*Sample(-1.,.3)*Wild+Run*Sample(-.9,.9)+FVector(0.,0.,Sample(1.8,4.6)*Wild),White,Drop?Mask::Drop:Mask::Spray,Sample(.55,1.15),Drop?Sample(.015,.04):.16,Drop?0.:1.1*Wild,Drop?10.:7.,Sample(-1.,1.));
                }
                break;
            }
        }
    }
    // His own bow that comes down on a wave: water flies out to both sides.
    if(Game.Sailing() && !Game.airborne && Near) {
        const double Climb=(P.z-S.Keel)/FMath::Max(Dt,.001),Jolt=Climb-S.Climb;
        if(Speed>7. && Jolt>.9 && T-S.Slam>.32) {
            S.Slam=T;
            const double Long=Game.Ride().length,Wide=Game.Ride().width,Power=FMath::Clamp(.45+.18*Jolt+Speed*.012,.5,1.5);
            for(int i=0;i<int(34*Power);i++) {
                const double D=(i&1)!=0?1.:-1.; const bool Drop=i%3==0;
                Fx.Emit(FVector(P.x,P.y,P.z+.1)+Ahead*(Long*Sample(.1,.44))+Side*(D*Wide*.4),Ahead*Speed*Sample(.35,.7)+Side*(D*Sample(2.,7.)*Power)+FVector(0.,0.,Sample(1.5,5.)*Power),White,Drop?Mask::Drop:Mask::Spray,Sample(.5,1.),Drop?Sample(.018,.05):.24,Drop?0.:1.9*Power,Drop?11.:8.,Sample(-1.,1.));
            }
            Sounds.Play(ESound::splash_small,.16+.14*Power,0.,.95+Sample(-.1,.1));
        }
        S.Climb=Climb; S.Keel=P.z;
    } else { S.Keel=P.z; S.Climb=0.; }
}
