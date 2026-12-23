#include "IslandShipGuests.inl"

// Hundreds of passengers at the rails of the ship. They stand still for the processor: M_ShipGast dresses them and lets them wave.
void FIslandBuilder::OwnShip()
{
    if(!Pawn->Thuiswerk) Pawn->Thuiswerk=MakeShared<FThuis>();
    FThuis& T=*Pawn->Thuiswerk;
    const FVector Middle(LinerX,LinerY,0.);
    UInstancedStaticMeshComponent* Rows[3]={KitRow(TEXT("Ship"),TEXT("Gast0"),420.f),KitRow(TEXT("Ship"),TEXT("Gast1"),420.f),KitRow(TEXT("Ship"),TEXT("Gast2"),420.f)};
    if(Rows[0]) T.Guests=Rows[0]->CreateDynamicMaterialInstance(0);
    TArray<FTransform> Places[3]; TArray<float> Data[3];
    FRandomStream Luck(2212);
    for(const auto& G:shipkit::RailGuests) {
        const int k=Luck.FRand()<.36?2:Luck.FRand()<.5?1:0;
        const double Turn=G.Side*90.+Luck.FRandRange(-14.,14.), A=FMath::DegreesToRadians(Turn), Size=k==2?Luck.FRandRange(.76,.86):Luck.FRandRange(.95,1.05);
        const FVector At(G.X*.01-(k==2?G.Side*-.05:0.),G.Y*.01,G.Z*.01);
        Places[k].Add(FTransform(FRotator(0.,Turn,0.),(Middle+At)*100.,FVector(Size)));
        Data[k].Append({float(FMath::Cos(A)),float(FMath::Sin(A)),float(Luck.FRand()),float(At.X),float(At.Y),float(At.Z)});
    }
    for(int k=0;k<3;k++) if(auto* Row=Rows[k]) {
        Row->SetNumCustomDataFloats(6);
        if(T.Guests) Row->SetMaterial(0,T.Guests);
        Row->SetCastShadow(false); Row->SetAffectDynamicIndirectLighting(false); Row->bAffectDistanceFieldLighting=false; Row->SetReceivesDecals(false);
        Row->WorldPositionOffsetDisableDistance=20000;
        Row->AddInstances(Places[k],false,false,false);
        Row->SetCustomData(0,Places[k].Num()-1,TConstArrayView<float>(Data[k]),true);
        Row->MarkRenderStateDirty();
        T.Rails.Add(Row);
    }
    // The engine room: what moves in it. The places are those of Tools/ship/layout.py (ENGINES) and machine.py.
    const auto Row=[&](const TCHAR* Name,int Count) {
        auto* Many=KitRow(TEXT("Ship"),Name,90.f);
        if(Many) { TArray<FTransform> Still; Still.Init(FTransform(Middle*100.),Count); Many->AddInstances(Still,false,true,false); Many->SetCastShadow(false); }
        return Many;
    };
    T.Pistons=Row(TEXT("Zuiger"),16); T.Wheels=Row(TEXT("Vliegwiel"),2); T.Hands=Row(TEXT("Wijzer"),5);
    T.Lever=KitPiece(nullptr,TEXT("Ship"),TEXT("Hendel"),Middle+FVector(-16.2,64.5,3.03+1.04),0.);
    if(T.Lever) T.Lever->SetCustomPrimitiveDataFloat(7,0.f);
    // The wheel on the bridge turns.
    T.Wheel=KitPiece(nullptr,TEXT("Ship"),TEXT("Stuurwiel"),Middle+FVector(0.,-135.26,37.5+.88),0.);
    if(T.Wheel) T.Wheel->SetCustomPrimitiveDataFloat(7,0.f);
    // All of it sails along with her.
    const auto Aboard=[&](USceneComponent* One) { if(One && Pawn->Dek) One->AttachToComponent(Pawn->Dek,FAttachmentTransformRules::KeepRelativeTransform); };
    for(auto* One:T.Rails) Aboard(One);
    for(auto* One:{T.Pistons,T.Wheels,T.Hands}) Aboard(One);
    Aboard(T.Lever); Aboard(T.Wheel);
    if(auto* Hatch=KitPiece(nullptr,TEXT("Ship"),TEXT("Luik"),Middle+FVector(24.25,64.5+5.5,3.03),0.)) { Hatch->SetCustomPrimitiveDataFloat(7,0.f); Pawn->Luik=Hatch; Aboard(Hatch); }
    // Her pool deck: thirty-two chessmen, three balls for the basket, a surfboard for him and for three friends (IslandDekShow.cpp).
    {
        constexpr int Many[6]={8,2,2,2,1,1};
        for(int k=0;k<12;k++) { auto* One=KitRow(TEXT("Ship"),*FString::Printf(TEXT("Stuk%d"),k),140.f); if(One) { TArray<FTransform> Still; Still.Init(FTransform(Middle*100.),Many[k%6]); One->AddInstances(Still,false,true,false); Aboard(One); } T.Men.Add(One); }
        T.Hoops=Row(TEXT("Basket"),3); Aboard(T.Hoops);
        T.Golfballs=Row(TEXT("Golfbal"),9); T.Dots=Row(TEXT("Golfstip"),12);
        T.Club=KitPiece(nullptr,TEXT("Ship"),TEXT("Golfclub"),Middle,0.); if(T.Club) { T.Club->SetCustomPrimitiveDataFloat(7,0.f); T.Club->SetVisibility(false); }
        for(int k=0;k<4;k++) if(auto* Plank=KitPiece(nullptr,TEXT("Ship"),TEXT("Plank"),Middle,0.)) { Plank->SetCustomPrimitiveDataFloat(7,0.f); Plank->SetVisibility(false); Aboard(Plank); T.Boards.Add(Plank); }
        Pawn->Game.dek.Set();
    }
    // In his hand (IslandLekkerShow.cpp): scoops and balloons. They stand in the world, not on the ship.
    {
        const auto Held=[&](const TCHAR* Folder,const FString& Name,int Room) {
            auto* Many=KitRow(Folder,*Name,Folder[0]==TEXT('S')?70.f:260.f);
            if(Many) { TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,Middle*100.,FVector(.0005)),Room); Many->AddInstances(Still,false,true,false); Many->SetAffectDynamicIndirectLighting(false); Many->SetVisibility(false); }
            return Many;
        };
        for(int k=0;k<6;k++) T.Lekker.Balls[k]=Held(TEXT("Ship"),FString::Printf(TEXT("Bol%d"),k),FThuis::FLekker::PerTaste);
        for(int k=0;k<7;k++) T.Lekker.Balloons[k]=Held(TEXT("Park"),FString::Printf(TEXT("Balloon%c"),TCHAR('A'+k)),FThuis::FLekker::PerShade);
    }
    // On stage (Tools/ship/toneel.py): the curtain, the cardboard sea, the rabbit, the doves, the stars round the frame, two lamps and the people.
    {
        FThuis::FShow& S=T.Show;
        const auto Piece=[&](const TCHAR* Name,const FVector& At) { auto* One=KitPiece(nullptr,TEXT("Ship"),Name,Middle+At,0.); if(One) { One->SetCustomPrimitiveDataFloat(7,0.f); Aboard(One); } return One; };
        for(int i=0;i<2;i++) S.Doek[i]=Piece(TEXT("Doek"),FVector(i?-5.45:5.45,-35.62,9.5));
        S.Golf[0]=Piece(TEXT("GolfA"),FVector(0.,-42.7,9.5)); S.Golf[1]=Piece(TEXT("GolfB"),FVector(0.,-42.,9.5)); S.Boot=Piece(TEXT("Bootje"),FVector(0.,-42.35,9.98));
        S.Hare=Piece(TEXT("Konijn"),FVector(3.3,-40.7,10.3)); if(S.Hare) S.Hare->SetVisibility(false);
        S.Birds=Row(TEXT("Duif"),8); S.Wings=Row(TEXT("Duifvleugel"),8); S.Stars=Row(TEXT("Toneelster"),Toneel::Stars); S.Dark=Row(TEXT("Toneelnacht"),Toneel::Stars);
        for(auto* One:{S.Birds,S.Wings,S.Stars,S.Dark}) Aboard(One);
        for(auto* One:{S.Birds,S.Wings}) if(One) One->SetVisibility(false);
        // Up the left post, along the valance and down the right one.
        for(int i=0;i<Toneel::Stars;i++) { const double K=double(i)/(Toneel::Stars-1)*17.2; S.StarAt.Add(K<3.4?FVector(-5.85,-34.76,11.1+K):K>13.8?FVector(5.85,-34.76,14.5-(K-13.8)):FVector(-5.2+(K-3.4),-33.22-.15*FMath::Max(0.,FMath::Abs(-5.2+(K-3.4))-2.2),14.74)); }
        const auto Beamer=[&](auto* Lampje,double Reach) { Lampje->SetupAttachment(Pawn->Dek?Pawn->Dek:Pawn->GetRootComponent()); Lampje->SetMobility(EComponentMobility::Movable); Lampje->SetIntensityUnits(ELightUnits::Candelas); Lampje->SetIntensity(0.f); Lampje->SetAttenuationRadius(float(Reach*100.)); Lampje->SetVisibility(false); };
        S.Spot=NewObject<USpotLightComponent>(Pawn); Beamer(S.Spot,18.); S.Spot->SetInnerConeAngle(8.f); S.Spot->SetOuterConeAngle(11.5f); S.Spot->SetCastShadows(true); S.Spot->SetVolumetricScatteringIntensity(2.f); S.Spot->RegisterComponent();
        S.Wash=NewObject<UPointLightComponent>(Pawn); Beamer(S.Wash,11.); S.Wash->SetCastShadows(false); S.Wash->RegisterComponent();
        // Eighteen people: where they stand in the hall and at the stern.
        FRandomStream Pick(515);
        int Many[3]{};
        for(int i=0;i<18;i++) {
            const int s=i%2?1:-1, Line=i/6, Slot=(i%6)/2;
            FThuis::FShow::FSeat Q; Q.Kind=i%5==1 || i%5==3?2:i%3==0?1:0; Q.Turn=Pick.FRandRange(-9.f,9.f); Q.Size=Q.Kind==2?Pick.FRandRange(.76f,.86f):Pick.FRandRange(.95f,1.05f); Q.Lag=Pick.FRand();
            Q.Hall=FVector(s*(1.55+Slot*1.28+(Line%2)*.5+Pick.FRandRange(-.12f,.12f)),-31.9+Line*1.15+Pick.FRandRange(-.12f,.12f),9.); if(FMath::Abs(Q.Hall.X)>5.3 && Q.Hall.Y>-32.4) Q.Hall.X=s*5.3;
            Q.Stern=FVector(s*(1.7+Slot*1.7+Pick.FRandRange(-.15f,.15f)),130.2+Line*2.2+Pick.FRandRange(-.1f,.1f),21.);
            if(Q.Kind==2) { Q.Hall.Y=FMath::Min(Q.Hall.Y,-31.); }
            S.Seats.Add(Q); ++Many[Q.Kind];
        }
        static const TCHAR* Sorts2[3]={TEXT("Gast0"),TEXT("Gast1"),TEXT("Gast2")};
        for(int k=0;k<3;k++) if(auto* Folks=KitRow(TEXT("Ship"),Sorts2[k],90.f)) {
            if(!S.Cheerers) S.Cheerers=Folks->CreateDynamicMaterialInstance(0); if(S.Cheerers) Folks->SetMaterial(0,S.Cheerers);
            Folks->SetNumCustomDataFloats(6); Folks->SetCastShadow(true);
            TArray<FTransform> Still; Still.Init(FTransform(Middle*100.),Many[k]); TArray<float> Data;
            for(const auto& Q:S.Seats) if(Q.Kind==k) Data.Append({1.f,0.f,Pick.FRand(),float(Q.Hall.X),float(Q.Hall.Y),float(Q.Hall.Z)});
            Folks->AddInstances(Still,false,true,false); Folks->SetCustomData(0,Many[k]-1,TConstArrayView<float>(Data),true); Folks->SetVisibility(false); Aboard(Folks);
            S.People[k]=Folks;
        }
        if(S.Cheerers) S.Cheerers->SetVectorParameterValue(TEXT("Him"),FLinearColor(9999.f,9999.f,0.f,0.f));
        S.bBuilt=true;
    }
    // The arcade (Tools/ship/speel.py).
    {
        FThuis::FSpeel& S=T.Speel;
        const auto Many=[&](const FString& Name,int Room) {
            auto* Rows=KitRow(TEXT("Ship"),*Name,60.f);
            if(Rows) { TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,(Middle+FVector(-14.6,-17.8,8.))*100.,FVector(.0005)),Room); Rows->AddInstances(Still,false,true,false); Rows->SetAffectDynamicIndirectLighting(false); Aboard(Rows); S.All.Add(Rows); }
            return Rows;
        };
        for(int k=0;k<7;k++) if((S.Tiles[k]=Many(FString::Printf(TEXT("Tegel%d"),k),Speel::Tiles))!=nullptr) S.Tiles[k]->SetCastShadow(false);
        for(int k=0;k<5;k++) if((S.Beasts[k]=Many(FString::Printf(TEXT("Licht%d"),k),5))!=nullptr) S.Beasts[k]->SetCastShadow(false);
        for(int k=0;k<8;k++) S.Pals[k]=Many(FString::Printf(TEXT("Knuffel%d"),k),7);
        // The choir in the shop windows: of the five at a window three are A and two are B.
        for(int k=0;k<12;k++) {
            int Room=0; for(const auto& W:Koor::At) Room+=int(W.sort)==k/2?(k%2?2:3):0;
            auto* Row=KitRow(TEXT("Ship"),*FString::Printf(TEXT("Koor%d%s"),k/2,k%2?TEXT("B"):TEXT("A")),60.f); if(!Row) continue;
            TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,(Middle+FVector(-9.3,0.,9.5))*100.,FVector(.0005)),Room); Row->AddInstances(Still,false,true,false); Row->SetAffectDynamicIndirectLighting(false); Aboard(Row); T.Koortje.Rows[k]=Row;
        }
        T.Koortje.bBuilt=true;
        // The belt of the suitcases in the terminal: it stays on the quay.
        {
            auto& Belt=T.Koffers;
            for(int k=0;k<Koffer::Kinds;k++) if(auto* Row=KitRow(TEXT("Ship"),*FString::Printf(TEXT("Koffer%d"),k),110.f)) {
                TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,(Middle+FVector(60.2,-23.,4.))*100.,FVector(.0005)),6); Row->AddInstances(Still,false,true,false); Row->SetAffectDynamicIndirectLighting(false); Belt.Rows[k]=Row;
            }
            for(int k=0;k<7;k++) Belt.Pictures[k]=TStrongObjectPtr<UStaticMesh>(KitMesh(TEXT("Ship"),*FString::Printf(TEXT("Rontgen%d"),k)));
            auto* Light=NewObject<UPointLightComponent>(Pawn); Light->SetupAttachment(Pawn->GetRootComponent()); Light->SetMobility(EComponentMobility::Movable); Light->SetRelativeLocation((Middle+FVector(56.,1.6,5.4))*100.);
            Light->SetIntensityUnits(ELightUnits::Candelas); Light->SetIntensity(0.f); Light->SetAttenuationRadius(700.f); Light->SetLightColor(FLinearColor(.35f,.85f,1.f)); Light->SetCastShadows(false); Light->SetVisibility(false); Light->RegisterComponent(); Belt.Light=Light;
            Belt.bBuilt=true;
        }
        S.Car=Many(TEXT("Grijpkar"),2); S.Cable=Many(TEXT("Grijpkabel"),2); S.Head=Many(TEXT("Grijpkop"),2); S.Finger=Many(TEXT("Grijpvinger"),6);
        for(int k=0;k<8;k++) {
            S.Tower[k]=KitPiece(nullptr,TEXT("Ship"),*FString::Printf(TEXT("Toren%d"),k),Middle,0.); if(S.Tower[k]) { S.Tower[k]->SetVisibility(false); S.Tower[k]->SetCastShadow(false); Aboard(S.Tower[k]); }
            S.Home[k]=KitPiece(nullptr,TEXT("Ship"),*FString::Printf(TEXT("Knuffel%d"),k),FVector(HomeX+13.62+(k%2?0.:.10),HomeY+11.42+k*.37,HomeZ+5.535),180.+(k%3-1)*9.); if(S.Home[k]) { S.Home[k]->SetRelativeScale3D(FVector(1.35)); S.Home[k]->SetVisibility(false); }
        }
        // What he won sits in his cabin as well, on the shelf over the painted waves.
        for(int k=0;k<8;k++) if((S.Berth[k]=KitPiece(nullptr,TEXT("Ship"),*FString::Printf(TEXT("Knuffel%d"),k),Middle+FVector(-17.93+k*.235,-5.45,10.82),90.+(k%3-1)*8.))!=nullptr) { S.Berth[k]->SetRelativeScale3D(FVector(1.15)); S.Berth[k]->SetVisibility(false); Aboard(S.Berth[k]); }
        for(int i=0;i<Kast::Boxes;i++) if((T.Kast.Glass[i]=KitPiece(nullptr,TEXT("Ship"),TEXT("Kastbeeld"),Middle+FVector(Kast::BoxX(i),Kast::ScreenY-.012,Kast::ScreenZ),0.))!=nullptr) { T.Kast.Glass[i]->SetCastShadow(false); Aboard(T.Kast.Glass[i]); }
        // The hungry penguins on the promenade.
        static constexpr double Bins[3][3]={{-6.9,-20.5,.25},{6.6,24.2,PI-.25},{-6.9,10.2,.25}};
        for(int i=0;i<3;i++) {
            auto& One=S.Hap[i]; One.X=Bins[i][0]; One.Y=Bins[i][1]; One.Yaw=Bins[i][2];
            One.Body=KitPiece(nullptr,TEXT("Ship"),TEXT("HapBak"),Middle+FVector(One.X,One.Y,9.),FMath::RadiansToDegrees(One.Yaw)); One.Head=KitPiece(nullptr,TEXT("Ship"),TEXT("HapKop"),Middle+FVector(One.X,One.Y,9.66),FMath::RadiansToDegrees(One.Yaw));
            Aboard(One.Body); Aboard(One.Head);
        }
        for(int i=0;i<4;i++) if((S.Print[i]=KitPiece(nullptr,TEXT("House"),TEXT("Foto"),Middle+FVector(-13.125,-21.516,10.6),90.))!=nullptr) { S.Print[i]->SetRelativeScale3D(FVector(1.,.33,.25)); S.Print[i]->SetCastShadow(false); S.Print[i]->SetVisibility(false); Aboard(S.Print[i]); }
        const auto Lampje=[&](const FVector& At,double Reach,FLinearColor Tint) { auto* L=NewObject<UPointLightComponent>(Pawn); L->SetupAttachment(Pawn->Dek?Pawn->Dek:Pawn->GetRootComponent()); L->SetMobility(EComponentMobility::Movable); L->SetRelativeLocation((Middle+At)*100.); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetAttenuationRadius(float(Reach*100.)); L->SetLightColor(Tint); L->SetCastShadows(false); L->SetVisibility(false); L->RegisterComponent(); return L; };
        S.Glow=Lampje(FVector(-14.6,-17.8,10.4),9.,FLinearColor::White); S.Bulb=Lampje(FVector(-13.6,-22.4,10.7),6.,FLinearColor(1.f,.97f,.9f));
        S.bBuilt=true;
    }
    // The painted sea on the quay (Tools/ship/zee.py): these stay behind when she sails.
    {
        FThuis::FSea& S=T.Sea; const FTransform Under(FQuat::Identity,(Middle+FVector(stoep_::HoleX,stoep_::HoleY,1.))*100.,FVector(.0005));
        const auto Many=[&](const TCHAR* Name,int Room,bool bShade) { auto* Rows=KitRow(TEXT("Ship"),Name,170.f); if(Rows) { TArray<FTransform> Still; Still.Init(Under,Room); Rows->AddInstances(Still,false,true,false); Rows->SetAffectDynamicIndirectLighting(false); Rows->SetCastShadow(bShade); S.All.Add(Rows); } return Rows; };
        S.Drops=Many(TEXT("StoepDrop"),9+11*Stoep::Bows,false); S.Arms=Many(TEXT("StoepArm"),Stoep::Arms,false); S.Rings=Many(TEXT("StoepRing"),12,false);
        for(int k=0;k<3;k++) S.Fish[k]=Many(*FString::Printf(TEXT("StoepVis%d"),k),6,true);
    }
    // Something to play with in her pools: beach balls and a duck.
    for(int i=0;i<ShipInside.basinCount;i++) if(const Basin& B=ShipInside.basins[i]; B.depth>1.2 && B.halfX>3. && B.halfY>3.5)
        for(int k=0;k<3;k++) Pawn->Game.AddProp(k==1?Toy::Duck:Toy::Ball,LinerX+B.x+(k-1)*B.halfX*.5,LinerY+B.y+(k%2?.4:-.3)*B.halfY,k*1.3+i,k==1?1.1:.55,-1,B.level-.1);
    // Two curls of white water from her bow and the road of foam behind her: the same carpets that lie behind the boats (IslandWorld.cpp).
    const auto Carpet=[&]() {
        auto* Foam=Part<UProceduralMeshComponent>();
        Foam->SetCollisionEnabled(ECollisionEnabled::NoCollision); Foam->SetCastShadow(false);
        TArray<FVector> Pts; TArray<FVector2D> Map; TArray<int32> Idx;
        for(int n=0;n<=AIslandPilot::FoamLong;n++) for(int k=0;k<=AIslandPilot::FoamWide;k++) {
            const double U=double(n)/AIslandPilot::FoamLong,V=double(k)/AIslandPilot::FoamWide;
            Pts.Add(Point(2.6-41.*U,-11.+22.*V,0.)); Map.Add(FVector2D(U,V));
            if(n && k) { const int C=Pts.Num()-1,B=C-AIslandPilot::FoamWide-1; Idx.Append({B-1,C,B,B-1,C-1,C}); }
        }
        Foam->CreateMeshSection_LinearColor(0,Pts,Idx,TArray<FVector>(),Map,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Foam->SetMaterial(0,MaterialNamed(TEXT("Foam"))); Foam->SetVisibility(false);
        return Foam;
    };
    Pawn->BowFoam=Carpet(); Pawn->PortFoam=Carpet(); Pawn->SternFoam=Carpet();
}

// A ball pit: the model with its hundreds of balls that lie still, and the ones that fly (IslandBallen.cpp).
void FIslandBuilder::BallPit(const FVector& At,double Turn,bool bShip)
{
    FThuis& T=*Pawn->Thuiswerk;
    const auto Aboard=[&](USceneComponent* One) { if(One && bShip && Pawn->Dek) One->AttachToComponent(Pawn->Dek,FAttachmentTransformRules::KeepRelativeTransform); };
    auto* Tub=KitPiece(nullptr,TEXT("House"),TEXT("BallPit"),At,Turn);
    if(!Tub) return;
    Aboard(Tub);
    FThuis::FPit& Pit=T.Pits.AddDefaulted_GetRef();
    Pit.At=At; Pit.bShip=bShip;
    FRandomStream Luck(28+int(bShip));
    constexpr int Many=276;
    for(int i=0;i<Many;i++) { Pit.Pos.Add(FVector(Luck.FRandRange(-2.08f,2.08f),Luck.FRandRange(-2.08f,2.08f),.38)); Pit.Vel.Add(FVector::ZeroVector); }
    for(int c=0;c<6;c++) {
        auto* Row=KitRow(TEXT("House"),*FString::Printf(TEXT("Bal%d"),c),60.f);
        if(!Row) continue;
        TArray<FTransform> Still; for(int i=c;i<Many;i+=6) Still.Add(FTransform((At+Pit.Pos[i])*100.));
        Row->AddInstances(Still,false,true,false); Row->SetCastShadow(false); Aboard(Row);
        Pit.Balls[c]=Row;
    }
}

// What moves and answers in his own house: put in its place once. IslandThuis.cpp makes it live.
void FIslandBuilder::OwnHouse()
{
    if(!Pawn->Thuiswerk) Pawn->Thuiswerk=MakeShared<FThuis>();
    FThuis& T=*Pawn->Thuiswerk;
    T.Base=FVector(HomeX,HomeY,HomeZ);
    const auto Set=[&](const TCHAR* Name,const FVector& At,double Yaw=0.) {
        auto* Shape=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/House/%s.%s"),Name,Name));
        if(!Shape) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH House/%s"),Name); return static_cast<UStaticMeshComponent*>(nullptr); }
        auto* One=Part<UStaticMeshComponent>();
        One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(Shape);
        One->SetRelativeLocationAndRotation((T.Base+At)*100.,FRotator(0.,Yaw,0.));
        One->SetCustomPrimitiveDataFloat(7,0.f);                                    // under a roof, or swept: no snow
        return One;
    };
    const auto Glower=[&](const FVector& At,FLinearColor Tint,double Reach) {
        auto* Lampje=NewObject<UPointLightComponent>(Pawn);
        Lampje->SetupAttachment(Pawn->GetRootComponent()); Lampje->SetMobility(EComponentMobility::Movable);
        Lampje->SetRelativeLocation((T.Base+At)*100.); Lampje->SetIntensityUnits(ELightUnits::Candelas); Lampje->SetIntensity(0.f);
        Lampje->SetAttenuationRadius(float(Reach*100.)); Lampje->SetLightColor(Tint); Lampje->SetCastShadows(false); Lampje->SetVisibility(false);
        Lampje->RegisterComponent();
        return Lampje;
    };
    // ---- The rainbow of keys on the way to the front door.
    for(int i=0;i<Thuis::Keys;i++) {
        T.Keys.Add(Set(*FString::Printf(TEXT("SM_Toets%d"),i+1),FVector(Thuis::KeyX+(i+.5)*Thuis::KeyWide,0.,0.)));
        T.Lit.Add(0.);
    }
    T.Dull=TStrongObjectPtr<UMaterialInterface>(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/House/MI_House_Gloss.MI_House_Gloss")));
    T.Bright=TStrongObjectPtr<UMaterialInterface>(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/House/MI_House_Neon.MI_House_Neon")));
    T.KeyGlow=Glower({-18.5,0.,.7},FLinearColor::White,5.);
    T.Rocket=Glower({2.6,16.25,6.35},FLinearColor(1.f,.55f,.2f),9.);
    // ---- The hopscotch on the roof terrace.
    for(int i=0;i<Hinkel::Squares;i++) {
        auto* One=T.Hink.Plates[i]=Set(*FString::Printf(TEXT("SM_Hinkel%d"),i),FVector(Hinkel::At[i].x,Hinkel::At[i].y,Hinkel::Floor));
        T.Hink.Slot[i]=-1; if(One) for(int k=0;k<One->GetNumMaterials();k++) if(const auto* Skin=One->GetMaterial(k); Skin && Skin->GetName()==TEXT("MI_House_Gloss")) T.Hink.Slot[i]=k;
    }
    // ---- His room: the train, the photographs and the stars.
    static const TCHAR* Cars[]={TEXT("SM_TreinLoc"),TEXT("SM_Trein1"),TEXT("SM_Trein2"),TEXT("SM_Trein3")};
    for(int i=0;i<4;i++) T.Train[i]=Set(Cars[i],FVector(Thuis::RailX0+2.-i*.5,Thuis::RailY0,Thuis::RailZ));
    for(int i=0;i<TripCount;i++) {
        auto* Photo=Set(*FString::Printf(TEXT("SM_Reis%d"),i),FVector(2.55+(i%14)*.72,7.4+.031,5.+3.40-(i/14)*.45),90.);
        if(Photo) Photo->SetVisibility(false);
        T.Photos.Add(Photo);
    }
    if(auto* Star=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/House/SM_Plafondster.SM_Plafondster"))) {
        T.Stars=Part<UInstancedStaticMeshComponent>();
        T.Stars->SetCollisionEnabled(ECollisionEnabled::NoCollision); T.Stars->SetCastShadow(false);
        T.Stars->SetStaticMesh(Star);
        const int Most=160;
        for(int i=0;i<Most;i++) {
            const double R=FMath::Sqrt((i+.5)/Most),A=i*2.39996;
            T.StarAt.Add(FTransform(FRotator(0.,i*47.,0.),(T.Base+FVector(8.3+4.5*R*FMath::Cos(A),15.+5.4*R*FMath::Sin(A),9.145))*100.,FVector(i%5==0?1.35:i%3==0?.75:1.)));
        }
    }
    // ---- Real photographs: six in the hall, one for every place in his room, and the big book on the landing.
    if(!Pawn->Album) Pawn->AlbumOpen();
    FAlbum& Book=*Pawn->Album;
    const auto Frame=[&](const FVector& At,double Yaw,double Across,double High) {
        FAlbum::FFrame F; F.Body=Set(TEXT("SM_Foto"),At,Yaw);
        if(F.Body) { F.Body->SetRelativeScale3D(FVector(1.,Across,High)); F.Body->SetCastShadow(false); F.Skin=F.Body->CreateDynamicMaterialInstance(0); F.Body->SetVisibility(false); }
        return F;
    };
    for(int i=0;i<6;i++) Book.Wall.Add(Frame(FVector(i%2?-6.90:-7.76,-3.388+.0335,2.72-.58*(i/2)),90.,.76,.52));
    for(int i=0;i<TripCount;i++) Book.Room.Add(Frame(FVector(2.55+(i%14)*.72,7.4+.0325,5.+3.40-(i/14)*.45),90.,.60,.41));
    for(int i=0;i<6;i++) Book.Prize.Add(Frame(FVector(-5.4+.012+.036,-11.-i*1.6,5.+1.72),0.,1.16,.79));
    // Three of the newest stuck to the wall of his cabin on the ship, not quite straight.
    for(int i=0;i<3 && Pawn->Dek;i++) {
        FAlbum::FFrame F=Frame(FVector::ZeroVector,0.,.72,.49); static constexpr double Tilt[3]={-2.6,1.8,-1.2};
        if(F.Body) { F.Body->AttachToComponent(Pawn->Dek,FAttachmentTransformRules::KeepRelativeTransform); F.Body->SetRelativeLocationAndRotation(FVector(LinerX-20.05+i*.86,LinerY-5.6+.035,9.+2.08+.05*(i&1))*100.,FQuat(FVector(0.,1.,0.),FMath::DegreesToRadians(Tilt[i]))*FQuat(FVector::UpVector,UE_DOUBLE_HALF_PI)); }
        Book.Cabin.Add(F);
    }
    Set(TEXT("SM_AlbumBoek"),FVector(3.,-4.15,5.355));
    Book.Leaf=Set(TEXT("SM_AlbumBlad"),FVector(3.,-4.15,5.40));
    for(int i=0;i<4;i++) {
        Book.Page[i]=Frame(FVector(3.,-4.15,5.40),0.,.385,.263);
        Book.Corner[i]=Set(TEXT("SM_AlbumHoek"),FVector(3.,-4.15,5.40));
        if(Book.Corner[i]) { Book.Corner[i]->SetRelativeScale3D(FVector(1.,.385,.263)); Book.Corner[i]->SetVisibility(false); }
    }
    if(Book.Leaf) Book.Leaf->SetVisibility(false);
    // ---- The game room.
    for(int i=0;i<2;i++) T.Bats[i]=Set(i?TEXT("SM_HockeyBat1"):TEXT("SM_HockeyBat0"),FVector(Hockey::X+(i?.78:-.78),Hockey::Y,Hockey::Top));
    T.Puck=Set(TEXT("SM_HockeySchijf"),FVector(Hockey::X,Hockey::Y,Hockey::Top));
    if(auto* Star=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/House/SM_HockeySter.SM_HockeySter"))) {
        T.Goals=Part<UInstancedStaticMeshComponent>();
        T.Goals->SetCollisionEnabled(ECollisionEnabled::NoCollision); T.Goals->SetCastShadow(false); T.Goals->SetStaticMesh(Star);
    }
    static const TCHAR* Bliep[]={TEXT("SM_BliepLijf"),TEXT("SM_BliepKop"),TEXT("SM_BliepGewoon"),TEXT("SM_BliepBlij"),TEXT("SM_BliepOh")};
    T.BliepAt=FVector(4.7,12.6,0.); T.BliepYaw=1.571;
    for(int i=0;i<5;i++) T.Robot[i]=Set(Bliep[i],T.BliepAt);
    for(int i=0;i<2;i++) { T.Arms[i]=Set(TEXT("SM_BliepArm"),T.BliepAt); T.Palms[i]=Set(TEXT("SM_BliepHand"),T.BliepAt); T.BliepHands[i]=T.BliepAt+FVector(0.,0.,.3); }
    static const TCHAR* Bars[]={TEXT("SM_Stang1R"),TEXT("SM_Stang2R"),TEXT("SM_Stang3B"),TEXT("SM_Stang5R"),TEXT("SM_Stang5B"),TEXT("SM_Stang3R"),TEXT("SM_Stang2B"),TEXT("SM_Stang1B")};
    for(int i=0;i<8;i++) T.Rods.Add(Set(Bars[i],FVector(2.6-.61+i*.174286,14.4,.88)));
    T.Football=Set(TEXT("SM_Voetbalbal"),FVector(2.73,14.48,.746));
    for(int i=0;i<2;i++) { T.Cymbals[i]=Set(i?TEXT("SM_Bekken1"):TEXT("SM_Bekken0"),FVector::ZeroVector); T.Sticks[i]=Set(TEXT("SM_Trommelstok"),FVector::ZeroVector); }
    // ---- The kitchen: everything he bakes with stands on the island.
    T.Cold[0]=Set(TEXT("SM_KoelDeurR"),FVector(-2.4+.74,-14.742,.78)); T.Cold[1]=Set(TEXT("SM_KoelDeurL"),FVector(-2.4+.74,-13.258,.78));
    T.ColdLight=Glower(FVector(-1.75,-14.,1.75),FLinearColor(.86f,.95f,1.f),3.4);
    const FVector Oven(3.45,-15.62,.93);
    T.Bowl=Set(TEXT("SM_BakKom"),Oven+FVector(-.86,-.12,0.)); T.Whisk=Set(TEXT("SM_BakGarde"),Oven+FVector(-.86,-.12,.06));
    T.Tin=Set(TEXT("SM_BakVorm"),Oven+FVector(0.,0.,.175)); T.Dough=Set(TEXT("SM_BakDeeg"),Oven+FVector(0.,0.,.185));
    T.Door=Set(TEXT("SM_BakDeur"),Oven+FVector(0.,-.325,.09),-90.);
    T.Fire=Glower(Oven+FVector(0.,-.05,.42),FLinearColor(1.f,.42f,.12f),2.6);
    for(int i=0;i<Thuis::Recipes;i++) {
        const FVector At(1.95+i*.82,-14.93,.93);
        T.Stands.Add(Set(TEXT("SM_Taartstandaard"),At));
        T.Cakes.Add(Set(*FString::Printf(TEXT("SM_Taart%d"),i+1),At+FVector(0.,0.,.128),i*37.));
    }
    // ---- The case of books that is a door: IslandHome.cpp only opens it when the rules say so.
    for(auto& Home:Pawn->Homes) if(Home.Plan==&HouseInside) {
        for(auto& D:Home.Doors) if(const auto* Leaf=Cast<UStaticMeshComponent>(D.Body); Leaf && Leaf->GetStaticMesh() && Leaf->GetStaticMesh()->GetName()==TEXT("SM_DoorBook")) T.Case=D.Body;
        for(int i=0;i<Home.Lamps.Num();i++) {
            const FVector L=Home.Lamps[i].At-T.Base;
            if(L.X>2.6 && L.X<10.25 && L.Y>-20.9 && L.Y<-7.7 && L.Z>5.) T.Bulbs.Add(i);
        }
    }
    // ---- The zip line.
    for(auto*& Grip:T.Grips) Grip=Set(TEXT("SM_KabelKar"),FVector(12.3,40.7,5.35));
    // ---- The puffer fish.
    T.Bol.Body=Set(TEXT("SM_Bolvis"),FVector(7.4,7.44,2.)); T.Bol.Spines=Set(TEXT("SM_BolStekels"),FVector(7.4,7.44,2.)); T.Bol.Mouth=Set(TEXT("SM_BolMond"),FVector(7.4,7.44,2.)); T.Bol.Tail=Set(TEXT("SM_BolStaart"),FVector(7.4,7.44,2.));
    for(int i=0;i<2;i++) { T.Bol.Eyes[i]=Set(TEXT("SM_BolOog"),FVector(7.4,7.44,2.)); T.Bol.Fins[i]=Set(TEXT("SM_BolVin"),FVector(7.4,7.44,2.)); }
    for(auto* Bit:{T.Bol.Body,T.Bol.Spines,T.Bol.Mouth,T.Bol.Tail,T.Bol.Eyes[0],T.Bol.Eyes[1],T.Bol.Fins[0],T.Bol.Fins[1]}) if(Bit) Bit->SetCastShadow(false);
    T.Bol.Food=KitRow(TEXT("House"),TEXT("BolVlok"),30.f);
    // ---- Blow-up animals: five in his pool, four on her deck.
    for(int i=0;i<Drijf::Many;i++) {
        static constexpr int Kinds[Drijf::Many]={0,1,3,2,4,4,0,2,1};
        T.Toys.Body[i]=Set(*FString::Printf(TEXT("SM_Drijf%d"),Kinds[i]),FVector(24.,1.,-.1));
        if(i>=Drijf::AtHome && T.Toys.Body[i] && Pawn->Dek) T.Toys.Body[i]->AttachToComponent(Pawn->Dek,FAttachmentTransformRules::KeepRelativeTransform);
    }
    // ---- The pillow fight: a penguin in his room, one on the promenade of his ship.
    for(int i=0;i<2;i++) { T.Fight.Pops[i]=Set(TEXT("SM_Tuimel"),FVector(11.2,19.2,5.)); if(i && T.Fight.Pops[i] && Pawn->Dek) T.Fight.Pops[i]->AttachToComponent(Pawn->Dek,FAttachmentTransformRules::KeepRelativeTransform); }
    T.Fight.Pillows=KitRow(TEXT("House"),TEXT("Kussen"),260.f);
    if(T.Fight.Pillows) { TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,(T.Base+FVector(13.8,12.5,5.7))*100.,FVector(.0005)),FThuis::FFight::Room); T.Fight.Pillows->AddInstances(Still,false,true,false); T.Fight.Pillows->SetAffectDynamicIndirectLighting(false); T.Fight.Pillows->SetVisibility(false); }
    // ---- Pancakes: the pan on the hob, the plate beside it, and as many cakes as can be about at once.
    T.Cook.Dish=Set(TEXT("SM_Koekbord"),FVector(Pan::PlateX,Pan::PlateY,Pan::PlateZ)); T.Cook.Top=Set(TEXT("SM_Koekboter"),FVector(Pan::PlateX,Pan::PlateY,Pan::PlateZ)); if(T.Cook.Top) T.Cook.Top->SetVisibility(false);
    T.Cook.Hat=Set(TEXT("SM_Koksmuts"),FVector(Pan::PlateX,Pan::PlateY,Pan::PlateZ)); if(T.Cook.Hat) T.Cook.Hat->SetVisibility(false);
    T.Cook.Cakes=KitRow(TEXT("House"),TEXT("Pannenkoek"),70.f); T.Cook.Pans=KitRow(TEXT("House"),TEXT("Koekenpan"),90.f);
    for(auto* Row:{T.Cook.Cakes,T.Cook.Pans}) if(Row) { TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,(T.Base+FVector(Pan::PlateX,Pan::PlateY,Pan::PlateZ))*100.,FVector(.0005)),Row==T.Cook.Cakes?FThuis::FCook::CakeRoom:FThuis::FCook::PanRoom); Row->AddInstances(Still,false,true,false); Row->SetAffectDynamicIndirectLighting(false); }
    // ---- Good night: a blanket for each of the four beds, and the dream.
    for(int i=0;i<Slaap::Beds;i++) if(auto* Sheet=T.Night.Sheets[i]=Set(TEXT("SM_Deken"),FVector(2.7,14.6+i,5.6))) Sheet->SetVisibility(false);
    T.Night.Cloud=Set(TEXT("SM_Droomwolk"),FVector(2.4,15.,7.1)); T.Night.Image=Set(TEXT("SM_Droombeeld"),FVector(2.4,15.,7.1));
    for(auto* Part2:{T.Night.Cloud,T.Night.Image}) if(Part2) { Part2->SetVisibility(false); Part2->SetCastShadow(false); }
    // The picture gives its own light, softly: on full strength the grass of a sunny day burned out in his dark room, and the lamp of the cloud stood in it as a white spot.
    if(T.Night.Image) if((T.Night.Skin=T.Night.Image->CreateDynamicMaterialInstance(0))!=nullptr) { T.Night.Skin->SetScalarParameterValue(TEXT("Day"),.85f); T.Night.Skin->SetScalarParameterValue(TEXT("Dark"),.95f); T.Night.Skin->SetScalarParameterValue(TEXT("Rough"),.95f); }
    // His bear, and the one of who stays the night: they sit on the pillow, and lie down beside whoever sleeps there (IslandSlaapShow.cpp).
    for(int i=0;i<2;i++) if(auto* Bear=T.Night.Bears[i]=Set(TEXT("SM_Beer"),FVector(2.52,i?20.45:14.35,5.6),i?17.:9.)) Bear->SetRelativeScale3D(FVector(i?.82:1.));
    // The little world in the terminal: two trains, two ships and their wakes.
    if(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Ship/SM_ShipWereldSchip1.SM_ShipWereldSchip1"),nullptr,LOAD_Quiet|LOAD_NoWarn)) {
        auto& Kl=T.Wereldje; const auto Toy=[&](const TCHAR* Name) { auto* One=KitPiece(nullptr,TEXT("Ship"),Name,FVector(LinerX+WereldLane[0],LinerY+WereldFrom,WereldSea),0.); if(One) { One->SetCustomPrimitiveDataFloat(7,0.f); One->SetCastShadow(false); } return One; };
        for(int i=0;i<2;i++) { for(int k=0;k<Wereld::Cars;k++) Kl.Cars[i][k]=Toy(*FString::Printf(TEXT("WereldTrein%d"),k?1+(k+i)%3:0)); Kl.Ships[i]=Toy(i?TEXT("WereldSchip1"):TEXT("WereldSchip0")); Kl.Wakes[i]=Toy(TEXT("WereldGolf")); }
        Kl.bBuilt=true; for(int i=0;i<2;i++) { Kl.bBuilt=Kl.bBuilt && Kl.Ships[i] && Kl.Wakes[i]; for(auto* One:Kl.Cars[i]) Kl.bBuilt=Kl.bBuilt && One; }
    }
    if(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/House/SM_Meetvogel0.SM_Meetvogel0"),nullptr,LOAD_Quiet|LOAD_NoWarn)) for(int i=0;i<2;i++) T.Giraf.Birds[i]=Set(i?TEXT("SM_Meetvogel1"):TEXT("SM_Meetvogel0"),FVector(Meetlat::X+(i?-.37:.37),Meetlat::Y-.115,1.6));
    // The singing toadstools: quiet when their models are not there yet.
    { int N=0; for(int I=0;I<HouseInside.softCount && N<Paddo::Many;I++) if(const Soft& S=HouseInside.softs[I]; S.kind==5) {
        const FString Name=FString::Printf(TEXT("SM_Paddo%d"),N); if(!LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/House/")+Name+TEXT(".")+Name),nullptr,LOAD_Quiet|LOAD_NoWarn)) break;
        auto& H=T.Padden.R.hats[N]; H.x=S.x; H.y=S.y; H.top=S.top; H.yaw=1.2; T.Padden.Body[N]=Set(*Name,FVector(S.x,S.y,T.Padden.Ground),70.); if(T.Padden.Body[N]) T.Padden.Body[N]->SetCustomPrimitiveDataFloat(7,1.f); ++N; }
      T.Padden.bBuilt=N==Paddo::Many; }
    T.Night.Puffs=KitRow(TEXT("House"),TEXT("Droombel"),60.f);
    if(T.Night.Puffs) { TArray<FTransform> Still; Still.Init(FTransform(FQuat::Identity,(T.Base+FVector(2.4,15.,6.5))*100.,FVector(.001)),3); T.Night.Puffs->AddInstances(Still,false,true,false); T.Night.Puffs->SetCastShadow(false); T.Night.Puffs->SetVisibility(false); }
    T.Night.Glow=Glower({2.4,15.,6.8},FLinearColor(.62f,.74f,1.f),4.2); T.Night.Glow->SetSpecularScale(0.f);
    // ---- The cinema.
    for(int i=0;i<2;i++) T.Cloth[i]=Set(TEXT("SM_Gordijn"),FVector(6.42+(i?3.28:-3.28),-20.9+1.0,5.29),i?180.:0.);
    T.Canvas=Set(TEXT("SM_Doek"),FVector(6.42,-20.28,7.05),90.);
    T.Bag=Set(TEXT("SM_Popcornbak"),FVector(8.75-.3,-8.35-.30,5.97));
    if(T.Bag) T.Bag->SetVisibility(false);
    if(T.Canvas) T.Picture=T.Canvas->CreateDynamicMaterialInstance(0);
}
