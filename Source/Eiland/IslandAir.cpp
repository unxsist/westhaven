// The small life around him: butterflies over the flowers, leaves that fall and whirl up behind
// a fast car, fluff in the sun, glow-worms at night, snowflakes in the hills, two airships, and
// what the gamepad feels of it all.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

using namespace island;

void AIslandPilot::UpdateAir(double Dt)
{
    auto& A=SmallLife;
    auto& Fx=Effects;
    const auto Grassy=[this](double X,double Y) {
        const double Z=Terrain(X,Y);
        return Z>2.6 && Z<170. && !(GroundAt(X,Y)&3) && Desert(X,Y)<.3 && Strand(X,Y)<.2 && Snowfield(X,Y,Z)<.2;
    };
    auto& Dice=Fx.Random;
    const double T=Game.time;
    const Weather& Wx=Game.weather;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const double Floor=FMath::Max(0.,Terrain(Eye.X,Eye.Y)), High=Eye.Z-Floor;
    const double Speed=FMath::Abs(P.speed);

    // ---- The airships: one over the racetrack, one over the harbour with his own name on it.
    for(int i=0;i<2;i++) if(A.Ship[i]) {
        static const double Cx[]={at::racebaan.X(-2760.),-330.}, Cy[]={at::racebaan.Y(40.),60.}, Rx[]={330.,520.}, Ry[]={250.,300.}, Up[]={128.,150.}, Pace[]={.021,.0145};
        const double W=T*Pace[i]+i*2.2;
        const FVector At(Cx[i]+Rx[i]*FMath::Cos(W),Cy[i]+Ry[i]*FMath::Sin(W),FMath::Max(Up[i],i?0.:Terrain(Cx[0],Cy[0])+110.)+6.*FMath::Sin(T*.13+i));
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Ry[i]*FMath::Cos(W),-Rx[i]*FMath::Sin(W)));
        A.Ship[i]->SetRelativeLocationAndRotation(At*100.,FRotator(2.*FMath::Sin(T*.21+i),Yaw,3.*FMath::Sin(T*.17)));
    }
    if(A.Ship[1] && A.Name!=Saga.look.name) {
        A.Name=Saga.look.name;
        const FString Words=A.Name.empty()?FString(TEXT("WESTHAVEN")):TEXT("HUP ")+FString(UTF8_TO_TCHAR(A.Name.c_str())).ToUpper()+TEXT("!");
        for(auto* Each:A.Words) if(Each) { Each->SetText(FText::FromString(Words)); Each->SetWorldSize(float(FMath::Min(330.,2500./FMath::Max(4,Words.Len())))); }
    }

    const bool Still=Dt<=0. || InMenu() || bHelp || Ocean.bUnder || Game.space.Busy() || High>45.;

    // ---- Butterflies. Twenty-two of them, always near him, each busy with its own flowers.
    const bool Sunny=!Still && Wx.Daylight()>.45 && Wx.rain<.1 && Wx.white<.3 && High<16.;
    if(Sunny || A.bWings) {
        constexpr int Many=22;
        if(!A.Wings) {
            A.Wings=NewObject<UProceduralMeshComponent>(this);
            A.Wings->SetupAttachment(RootComponent); A.Wings->SetUsingAbsoluteLocation(true); A.Wings->SetUsingAbsoluteRotation(true);
            A.Wings->SetCollisionEnabled(ECollisionEnabled::NoCollision); A.Wings->SetCastShadow(false);
            A.Wings->RegisterComponent(); A.Wings->SetWorldTransform(FTransform::Identity);
            A.Homes.SetNumZeroed(Many);
            for(FVector& Each:A.Homes) Each=FVector(1.e6,0.,0.);
        }
        // Brimstone, peacock, blue and white, with a body, instead of plates of one colour: he gets them right before his nose (natuur-noord). Without the models the old ones fly.
        static const FTransform Nowhere(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.001));
        if(!A.bFlyers) {
            A.bFlyers=true; static const TCHAR* const Kinds[]={TEXT("citroen"),TEXT("pauw"),TEXT("blauw"),TEXT("wit")}; bool All=LandModel(TEXT("vlinder_lijf"))!=nullptr;
            for(int k=0;k<8;k++) All=All && LandModel(FString::Printf(TEXT("vlinder_%s_%s"),Kinds[k/2],k%2?TEXT("rechts"):TEXT("links")));
            for(int k=0;All && k<9;k++) if(auto* Part=LandRow(k==8?FString(TEXT("vlinder_lijf")):FString::Printf(TEXT("vlinder_%s_%s"),Kinds[k/2],k%2?TEXT("rechts"):TEXT("links")),false,60.f)) {
                auto& F=A.Flyers[k]; F.Part=Part; F.Now.Init(Nowhere,Many); F.Was=F.Now; Part->SetHasPerInstancePrevTransforms(true); Part->SetCastShadow(false); Part->AddInstances(F.Now,false,false); Part->SetVisibility(false);
            }
        }
        const bool Real=A.Flyers[8].Part!=nullptr; if(Real) for(auto& F:A.Flyers) for(FTransform& Each:F.Now) Each=Nowhere;
        TArray<FVector> V,N; TArray<int32> I; TArray<FLinearColor> C;
        static const FLinearColor Coats[]={{1.f,.42f,.04f},{1.f,.85f,.12f},{.12f,.42f,1.f},{.95f,.95f,.9f},{.9f,.2f,.5f},{.35f,.9f,.75f}};
        int Tries=3; bool Any=false;
        for(int i=0;i<Many;i++) {
            FVector& Home=A.Homes[i];
            if(FVector::DistSquared2D(Home,Eye)>26.*26. && Sunny && Tries>0) {
                Tries--;
                const double Way=Dice.FRandRange(0.f,6.283f), Far=Dice.FRandRange(5.f,24.f);
                const double X=P.x+FMath::Cos(Way)*Far, Y=P.y+FMath::Sin(Way)*Far;
                if(Grassy(X,Y)) Home=FVector(X,Y,Terrain(X,Y));
            }
            if(FVector::DistSquared2D(Home,Eye)>32.*32.) continue;
            Any=true;
            const double S=i*7.31;
            const auto Spot=[&](double Time) {
                return Home+FVector(FMath::Sin(Time*.8+S)*1.9+FMath::Sin(Time*2.1+S*2.)*.45,FMath::Cos(Time*.63+S*1.3)*1.9+FMath::Cos(Time*1.9+S)*.4,.75+.4*FMath::Sin(Time*1.3+S)+.22*FMath::Sin(Time*3.7+S*3.));
            };
            FVector At=Spot(T), Ahead=(Spot(T+.06)-At).GetSafeNormal2D(); double Flap=.2+1.15*FMath::Abs(FMath::Sin(T*(9.+i%4)+S)); DierVlinder(i,T,At,Ahead,Flap); const FVector Side(-Ahead.Y,Ahead.X,0.);
            if(Real) {
                const FQuat Lie(FRotator(Flap<.3?0.:12.,FMath::RadiansToDegrees(FMath::Atan2(Ahead.Y,Ahead.X)),0.)); const FVector There=At*100.,Size(1.05+.55*FMath::Frac(i*.377)); const int Sort=(i*5+i/4)%4; const double Beat=FMath::RadiansToDegrees(Flap)-8.;
                A.Flyers[8].Now[i]=FTransform(Lie,There,Size); A.Flyers[Sort*2].Now[i]=FTransform(Lie*FQuat(FRotator(0.,0.,Beat)),There,Size); A.Flyers[Sort*2+1].Now[i]=FTransform(Lie*FQuat(FRotator(0.,0.,-Beat)),There,Size);
                continue;
            }
            const double Big=.75+.5*FMath::Frac(i*.377);
            const FLinearColor Coat=Coats[i%6], Rim=Coat*.12f;
            for(double D:{-1.,1.}) {
                const FVector Out=(Side*D*FMath::Cos(Flap)+FVector(0.,0.,FMath::Sin(Flap)))*Big;
                const int B=V.Num();
                // The front wing and the smaller hind wing, dark at the rim.
                const auto Add=[&](double X,double Y,const FLinearColor& Tint) { V.Add((At+Ahead*X*Big+Out*Y)*100.); N.Add(FVector::UpVector); C.Add(Tint); };
                Add(.03,.0,Rim); Add(.1,.1,Rim); Add(.055,.145,Rim); Add(.0,.075,Coat); Add(-.005,.0,Coat);
                Add(-.07,.1,Rim); Add(-.105,.045,Rim); Add(-.05,.0,Coat);
                I.Append({B,B+1,B+3, B+1,B+2,B+3, B,B+3,B+4, B+4,B+3,B+5, B+4,B+5,B+6, B+4,B+6,B+7});
            }
        }
        A.bWings=Any && Sunny;
        A.Wings->SetVisibility(A.bWings && !Real);
        if(Real) for(auto& F:A.Flyers) if(F.Part) {
            for(int k=0;k<Many;k++) if(F.Was[k].GetLocation().Z<-80000. || F.Now[k].GetLocation().Z<-80000. || FVector::DistSquared(F.Was[k].GetLocation(),F.Now[k].GetLocation())>90000.) F.Was[k]=F.Now[k];      // where it comes from nowhere it leaves no streak
            F.Part->SetVisibility(A.bWings); if(A.bWings) F.Part->BatchUpdateInstancesTransforms(0,F.Now,F.Was,true,true,true); F.Was=F.Now;
        }
        if(A.bWings && !Real) {
            A.Wings->CreateMeshSection_LinearColor(0,V,I,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false,false);
            A.Wings->SetMaterial(0,WingSkin);
        }
    }
    if(Still) return;
    const bool Wet=Drowned(Eye);                         // under water no leaf, no fluff and no flake
    if(Wet) A.Leaf=A.Whirl=A.Fluff=A.Flake=A.Dust=0.;

    const FVector Ahead=Camera->GetForwardVector();
    const auto Gust=Game.Wind(3.);                       // the same gusts that push his boat and swing his parachute
    const FVector2D Blow(.3+Gust.x*.45,.2+Gust.y*.45);
    // How many are due this frame. Asked once per frame, so that no rate can keep the game waiting.
    const auto Due=[&](double PerSecond,double& Left) { Left+=PerSecond*FMath::Min(Dt,.1); const int Many=Wet?0:FMath::Min(12,int(Left)); Left=FMath::Min(Left-Many,1.); return Many; };
    const bool High2=Snowfield(Eye.X,Eye.Y,FMath::Max(Floor,Eye.Z))>.3, Frosty=High2 || Game.weather.white>.3, Dry=Desert(Eye.X,Eye.Y)>.5 && !Frosty;

    // ---- Leaves. Every tree nearby lets one go now and then, more of them in the wind.
    if(!A.bTrees && Game.crash.frails.size()) {
        A.bTrees=true;
        for(int i=0;i<int(Game.crash.frails.size());i++) if(const Frail& F=Game.crash.frails[i]; F.kind==Brittle::Oak) A.Trees.Add(i,F.x,F.y,.5,.5);
    }
    static const FLinearColor Greens[]={{.28f,.5f,.07f,.95f},{.55f,.6f,.08f,.95f},{.75f,.48f,.06f,.95f},{.8f,.3f,.05f,.95f}};
    if(!Frosty && !Dry && High<22.) {
        A.Tops.Reset();
        A.Trees.Near(Eye.X+Ahead.X*14.,Eye.Y+Ahead.Y*14.,16.,[&](int Id) { if(A.Tops.Num()<24) A.Tops.Add(Id); });
        if(A.Tops.Num()) for(int n=Due(FMath::Min(15.,A.Tops.Num()*(.3+2.4*Wx.wind)),A.Leaf);n>0;n--) {
            const Frail& F=Game.crash.frails[A.Tops[Dice.RandRange(0,A.Tops.Num()-1)]];
            const double Crown=FMath::Clamp(F.high,3.,14.);
            const FVector At(F.x+Dice.FRandRange(-2.4f,2.4f),F.y+Dice.FRandRange(-2.4f,2.4f),F.z+Crown*Dice.FRandRange(.45f,.8f));
            Fx.Emit(At,FVector(Blow.X+Dice.FRandRange(-.4f,.4f),Blow.Y+Dice.FRandRange(-.4f,.4f),-.75),Greens[Dice.RandRange(0,3)],EIslandMask::Paper,
                Dice.FRandRange(3.5f,6.f),Dice.FRandRange(.035f,.06f),0.,.12,Dice.FRandRange(-4.f,4.f));
        }
        // What lies along the road flies up behind him.
        if(Game.Driving() && Speed>15. && !Game.airborne && A.Tops.Num()>1 && Wx.rain<.3) for(int n=Due(FMath::Min(26.,Speed*.6),A.Whirl);n>0;n--) {
            const FVector Nose(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Nose.Y,Nose.X,0.);
            const double Hand=Dice.FRandRange(-1.f,1.f);
            Fx.Emit(FVector(P.x,P.y,P.z+.15)-Nose*(Game.Ride().length*.5+Dice.FRandRange(0.f,1.5f))+Side*Hand*1.3,Nose*Speed*.3+Side*Hand*2.4+FVector(0.,0.,Dice.FRandRange(1.5f,4.2f)),
                Greens[Dice.RandRange(0,3)],EIslandMask::Paper,Dice.FRandRange(.9f,1.9f),Dice.FRandRange(.035f,.06f),0.,2.8,Dice.FRandRange(-9.f,9.f));
        }
    }

    // ---- Fluff drifting in the sunlight, and glow-worms when it is dark.
    const bool Field1=!Frosty && Grassy(Eye.X+Ahead.X*6.,Eye.Y+Ahead.Y*6.);
    if(Field1 && High<12.) {
        if(Wx.Daylight()>.5 && Wx.rain<.05 && Speed<14.) for(int n=Due(9.,A.Fluff);n>0;n--) {
            const FVector At=Eye+Ahead*Dice.FRandRange(2.f,14.f)+Dice.VRand()*Dice.FRandRange(1.f,6.f);
            if(At.Z>Terrain(At.X,At.Y)+.2) Fx.Emit(At,FVector(Blow.X*.4,Blow.Y*.4,Dice.FRandRange(-.12f,.16f)),FLinearColor(1.f,.97f,.85f,.42f),EIslandMask::Core,4.5,Dice.FRandRange(.008f,.02f),0.,0.);
        }
        if(Wx.Night()>.45 && Wx.rain<.05 && Speed<20.) for(int n=Due(11.,A.Fluff);n>0;n--) {
            const double Way=Dice.FRandRange(0.f,6.283f), Far=Dice.FRandRange(3.f,20.f);
            const FVector At(Eye.X+FMath::Cos(Way)*Far,Eye.Y+FMath::Sin(Way)*Far,0.);
            if(Grassy(At.X,At.Y)) {
                const FVector Up(0.,0.,Terrain(At.X,At.Y)+Dice.FRandRange(.3f,2.2f));
                const FVector Drift(Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.05f,.2f));
                Fx.Emit(At+Up,Drift,FLinearColor(.75f,1.f,.16f,1.f),EIslandMask::Core,2.6,.026,0.,0.);
                Fx.Emit(At+Up,Drift,FLinearColor(.55f,1.f,.12f,.35f),EIslandMask::Halo,2.6,.2,0.,0.);
            }
        }
    }
    // ---- Snowflakes up in the hills and in the winter village.
    if(High2 && Game.weather.snow<.2 && High<30. && !Game.kerst.Snowless()) for(int n=Due(FMath::Min(120.,70.+Speed*2.),A.Flake);n>0;n--) {
        const FVector At=Eye+Ahead*Dice.FRandRange(0.f,16.f)*FMath::Min(2.,1.+Speed*.05)+FVector(Dice.FRandRange(-12.f,12.f),Dice.FRandRange(-12.f,12.f),Dice.FRandRange(0.f,7.f));
        Fx.Emit(At,FVector(Blow.X*.7+Dice.FRandRange(-.3f,.3f),Blow.Y*.7+Dice.FRandRange(-.3f,.3f),-1.25),FLinearColor(.95f,.98f,1.f,.8f),EIslandMask::Core,4.,Dice.FRandRange(.011f,.026f),0.,0.);
    }
    // ---- Dust that creeps over the desert.
    if(Dry && High<20.) for(int n=Due(2.5+7.*Wx.wind,A.Dust);n>0;n--) {
        const FVector At(Eye.X+Ahead.X*16.+Dice.FRandRange(-22.f,22.f),Eye.Y+Ahead.Y*16.+Dice.FRandRange(-22.f,22.f),0.);
        const double Z=Terrain(At.X,At.Y);
        if(Z>0.) Fx.Emit(FVector(At.X,At.Y,Z+.35),FVector(Blow.X*2.2,Blow.Y*2.2,.12),FLinearColor(.78f,.56f,.34f,.085f),EIslandMask::Smoke,3.2,.7,.75,-.02,Dice.FRandRange(-.4f,.4f));
    }

    // ---- What his hands feel.
    if(auto* PC=Cast<APlayerController>(GetController()); PC && bPad && !bTest) {
        double Kick=0., Long=.16;
        for(const Happening& E:Game.crash.events) {
            if(E.mine && (E.type==Happening::Crunch || E.type==Happening::Wall)) Kick=FMath::Max(Kick,FMath::Clamp(E.power*.05,.25,1.));
            if(E.type==Happening::Blast) { const double Near=1.-FVector2D(E.x-P.x,E.y-P.y).Size()/130.; if(Near>0.) { Kick=FMath::Max(Kick,Near); Long=.5; } }
        }
        if(A.bAloft && !Game.airborne && Speed>6.) Kick=FMath::Max(Kick,.55);
        A.bAloft=Game.airborne;
        if(Kick>.1 && T-A.Kicked>.12) { A.Kicked=T; PC->PlayDynamicForceFeedback(float(Kick),float(Long),true,true,true,true,EDynamicForceFeedbackAction::Start); }
        // The engine, the skid and the turbo hum softly in the background.
        const double Hum=Game.Driving()?.16*FMath::Clamp((Game.motion.skid-.25)*1.6,0.,1.)+.12*Game.boost:Rumble*.5;
        if(Hum>.02 && T-A.Hummed>.1) { A.Hummed=T; PC->PlayDynamicForceFeedback(float(Hum),.12f,false,true,false,true,EDynamicForceFeedbackAction::Start); }
    }
}
