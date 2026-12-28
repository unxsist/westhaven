// What the story puts into the world: the Golden Star on the lighthouse, an exclamation mark
// over whoever needs him, everything a goal asks for, the way there, and the rings of the jobs.
#include "IslandWay.h"

void FIslandBuilder::Storyland()
{
    auto& L=Pawn->Lore;
    const auto Thing=[&](const TCHAR* Name,double Size=1.) {
        auto* Mesh=Piece(nullptr,Name);
        Mesh->SetRelativeScale3D(FVector(Size));
        Mesh->SetVisibility(false,true);
        return Mesh;
    };
    for(int i=0;i<10;i++) L.Gates.Add(Thing(TEXT("SM_Gate")));
    for(int i=0;i<6;i++) L.Coins.Add(Thing(TEXT("SM_Coin"),1.5));
    for(int i=0;i<6;i++) L.Ducks.Add(Thing(TEXT("SM_Duck"),1.));
    for(int i=0;i<5;i++) L.Chests.Add(Thing(TEXT("SM_Chest"),1.25));
    for(int i=0;i<4;i++) L.Parts.Add(Thing(TEXT("SM_RocketPart"),1.35));
    L.Pizza=Thing(TEXT("SM_Pizza"),1.6);
    L.StarPiece=Thing(TEXT("SM_StarPart0"),2.2);
    for(int i=1;i<int(Who::Count);i++) L.Signs[i]=Thing(TEXT("SM_Exclaim"),.8);
    // The star itself, three metres wide, over the lamp of the lighthouse.
    for(int i=0;i<6;i++) {
        L.Crown[i]=Thing(*FString::Printf(TEXT("SM_StarPart%d"),i),3.1);
        L.Crown[i]->SetRelativeLocation(Point(-247.,382.,41.2));
    }
    Put(Cylinder,0xc9d1d9,{-247.,382.,37.2},{.4,.4,2.6});

    // The arrows over the road: always as many lines of three points, which DrawWay lays where they belong.
    L.Way=Part<UProceduralMeshComponent>();
    L.Way->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    L.Way->SetCastShadow(false);
    L.Way->SetVisibleInRayTracing(false);
    L.Way->SetTranslucentSortPriority(2);
    L.WaySkin=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Guide")),Pawn);
    {
        TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV; TArray<FLinearColor> C;
        for(int i=0;i<island::WayRibbon::Rows;i++) for(int k=0;k<3;k++) {
            P.Add(FVector::ZeroVector); N.Add(FVector::UpVector); UV.Add(FVector2D(k-1.,0.)); C.Add(FLinearColor(1.f,1.f,1.f,0.f));
            if(i && k<2) { const int J=i*3+k; I.Append({J-3,J,J+1,J-3,J+1,J-2}); }
        }
        L.Way->CreateMeshSection_LinearColor(0,P,I,N,UV,C,TArray<FProcMeshTangent>(),false,false);
    }
    L.Way->SetMaterial(0,L.WaySkin);
    L.Way->SetVisibility(false);
    L.Pointer=Thing(TEXT("SM_WayArrow"),.62);
    L.Pointer->SetCastShadow(false);

    // Pillars and rings of light: a tube without ends, one metre wide and high.
    const auto Tube=[&](UMaterialInterface* Skin) {
        TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV;
        constexpr int Round=40;
        for(int i=0;i<=Round;i++) for(int k=0;k<2;k++) {
            const double A=2.*PI*i/Round;
            P.Add({FMath::Cos(A)*100.,FMath::Sin(A)*100.,k*100.}); N.Add({FMath::Cos(A),FMath::Sin(A),0.}); UV.Add({double(i)/Round,double(k)});
            if(i && k) { const int J=P.Num()-1; I.Append({J-3,J-2,J,J-3,J,J-1}); }
        }
        auto* Mesh=Part<UProceduralMeshComponent>();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Mesh->SetMaterial(0,Skin);
        Mesh->SetVisibility(false);
        return Mesh;
    };
    L.PillarSkin=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Beacon")),Pawn);
    L.Pillar=Tube(L.PillarSkin);
    L.CircleSkin=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Beacon")),Pawn);
    L.CircleSkin->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.05f,.55f,1.f));
    L.CircleSkin->SetScalarParameterValue(TEXT("Power"),3.f);
    // Where a job starts: drive or walk into the ring and stand still for a moment.
    for(int i=StoryQuests;i<int(Quests().size());i++) {
        const auto& First=Quests()[i].goals[0];
        double X=First.x,Y=First.y;
        if(!First.spots.empty() && X==0.) { X=First.spots[0].x; Y=First.spots[0].y; }
        if(Quests()[i].giver!=Who::None) {
            // Beside the friend it belongs to, not on their toes.
            const Friend& F=FriendOf(Quests()[i].giver);
            X=F.x+FMath::Cos(F.yaw)*9.; Y=F.y+FMath::Sin(F.yaw)*9.;
        }
        if(First.what==Do::Race && Arena(First.a)==Arena::Oval) { X=CircuitX-18.; Y=CircuitY+92.; }
        auto* Ring=Tube(L.CircleSkin);
        Ring->SetRelativeLocation(Point(X,Y,FMath::Max(0.,Surface(X,Y))));
        Ring->SetRelativeScale3D(FVector(3.4,3.4,2.4));
        L.Circles.Add(Ring); L.CircleJob.Add(i);
    }

    // What grows on the bottom of the sea (IslandSea.cpp plants it wherever he swims).
    auto& S=Pawn->Ocean;
    static const TCHAR* Growth[]={TEXT("SM_CoralA"),TEXT("SM_CoralB"),TEXT("SM_CoralFan"),TEXT("SM_CoralBrain"),TEXT("SM_CoralTubes"),TEXT("SM_Kelp"),TEXT("SM_Shell"),TEXT("SM_SeaStar")};
    for(int i=0;i<AIslandPilot::FSea::Kinds;i++) {
        S.Bed[i]=Crowd(Growth[i],11000.f);
        S.Bed[i]->SetAffectDynamicIndirectLighting(false);     // hundreds of small ones, planted anew wherever he sails: 27 ms a frame for the bounce of light off them
        S.Bed[i]->SetCastShadow(i<6);
        if(i==5) for(int k=0;k<S.Bed[i]->GetNumMaterials();k++) {
            auto* Weed=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Kelp")),Pawn);
            Weed->SetVectorParameterValue(TEXT("Tint"),k?FLinearColor(.2f,.33f,.03f):FLinearColor(.12f,.27f,.035f));
            S.Bed[i]->SetMaterial(k,Weed);
        }
    }
    S.Roof=Part<UStaticMeshComponent>();
    S.Roof->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    S.Roof->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    S.Roof->SetCastShadow(false);
    S.Roof->SetMaterial(0,UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Under")),Pawn));
    S.Roof->SetRelativeScale3D(FVector(900.,900.,1.));
    S.Roof->SetVisibility(false);
    if(auto* Glass=MaterialNamed(TEXT("Lens"))) {
        Pawn->Lens=UMaterialInstanceDynamic::Create(Glass,Pawn);
        Pawn->Camera->PostProcessSettings.AddBlendable(Pawn->Lens,1.f);
    }
    Pawn->Caustic=MaterialNamed(TEXT("Caustic"));
    Pawn->WingSkin=MaterialNamed(TEXT("Wing"));
    // Two airships. The second one carries his name, so the letters are filled in later.
    for(int i=0;i<2;i++) {
        auto* Ship=Pawn->SmallLife.Ship[i]=Part<USceneComponent>();
        const int Coat=i?0x2463d6:0xd9272e, Band=i?0xffd21c:0x1c2f6b;
        Moving(Ship,Sphere,0xf6f5ef,{0.,0.,0.},{26.,7.6,7.6});
        Moving(Ship,Sphere,Coat,{0.,0.,-.55},{25.2,7.75,5.3});       // the belly
        Moving(Ship,Sphere,Band,{0.,0.,2.1},{20.6,6.35,1.9});
        Moving(Ship,Box,0x232b3d,{1.6,0.,-4.35},{5.2,1.7,1.5});      // the cabin under it
        Moving(Ship,Box,0x9fd2ea,{1.9,0.,-4.2},{4.4,1.76,.7});
        for(double Hand:{-1.,1.}) {
            Moving(Ship,Box,Coat,{-11.,Hand*2.9,0.},{3.6,4.6,.3},FRotator(0.,Hand*16.,0.));
            Moving(Ship,Box,Coat,{-11.,0.,Hand*2.9},{3.6,.3,4.6},FRotator(Hand*16.,0.,0.));
            Moving(Ship,Cylinder,0x232b3d,{1.2,Hand*2.,-4.1},{.7,.7,1.6},FRotator(90.,0.,0.));
            auto* Words=Part<UTextRenderComponent>(Ship);
            Words->SetText(FText::FromString(TEXT("GROTE PRIJS")));
            Words->SetWorldSize(230.f); Words->SetCullDistance(160000.f);
            Words->SetHorizontalAlignment(EHTA_Center); Words->SetVerticalAlignment(EVRTA_TextCenter);
            Words->SetTextRenderColor(Pigment(i?0xfff3c4:0xffffff).ToFColorSRGB());
            if(auto* Neon=MaterialNamed(TEXT("Sign"))) Words->SetTextMaterial(Neon);
            Words->SetRelativeLocationAndRotation(FVector(40.,Hand*398.,-60.),FRotator(0.,Hand*90.,0.));
            if(i) Pawn->SmallLife.Words[Hand>0.?1:0]=Words;
        }
    }
    // The old ship Flip swims to, on its side in the sand, and a smaller one off the beach.
    {
        const double X=at::WrakX,Y=at::WrakY;
        Galleon(FTransform(FRotator(6.,52.,23.),FVector(X,Y,Terrain(X,Y)+.6)));
    }
}
