// The two circuits: stands full of people who cheer him on, pit boxes he can drive into, race control, the gantry over the start, a
// big screen with his name. The pieces come from Tools/plek/race.py; what moves is in IslandPlekRace.cpp.
namespace plekkit
{
struct FStand { const TCHAR* Name; int Rows; };
constexpr FStand RaceStands[]={{TEXT("Rood"),14},{TEXT("Blauw"),12},{TEXT("Geel"),10},{TEXT("Groen"),14}};
constexpr double Bay=32./3.;
}

// People on a set of seats; Skin is their own material, Cx and Cy the place they are counted from.
void FIslandBuilder::Audience(const TArray<FSeat>& Seats,UMaterialInstanceDynamic* Skin,double Cx,double Cy,double Share,int Seed)
{
    UInstancedStaticMeshComponent* Rows[2]={KitRow(plekkit::Kit,TEXT("Fan0"),420.f),KitRow(plekkit::Kit,TEXT("Fan1"),420.f)};
    TArray<FTransform> Places[2]; TArray<float> Data[2];
    FRandomStream Luck(Seed);
    for(const FSeat& Seat:Seats) {
        if(Luck.FRand()>Share) continue;
        const int k=Luck.FRand()<.42?1:0;
        const double Turn=Seat.Yaw+Luck.FRandRange(-9.,9.), A=FMath::DegreesToRadians(Turn), Size=Luck.FRand()<.30?Luck.FRandRange(.72,.84):Luck.FRandRange(.93,1.06);
        Places[k].Add(FTransform(FRotator(0.,Turn,0.),Seat.At*100.+FVector(0.,0.,(1.-Size)*43.),FVector(Size)));
        Data[k].Append({float(FMath::Cos(A)),float(FMath::Sin(A)),float(Luck.FRand()),float(Seat.At.X-Cx),float(Seat.At.Y-Cy)});
    }
    for(int k=0;k<2;k++) if(auto* Row=Rows[k]) if(Places[k].Num()) {
        Row->SetNumCustomDataFloats(5);
        Row->SetMaterial(0,Skin);
        Row->SetCastShadow(false); Row->SetAffectDynamicIndirectLighting(false); Row->bAffectDistanceFieldLighting=false; Row->SetReceivesDecals(false);
        Row->WorldPositionOffsetDisableDistance=22000;
        Row->AddInstances(Places[k],false,false,false);
        Row->SetCustomData(0,Places[k].Num()-1,TConstArrayView<float>(Data[k]),true);
        Row->MarkRenderStateDirty();
    }
}

// A stand along a track. X and Y: the middle of its front, Heading is where they look, Kind picks the colour and the number of rows.
void FIslandBuilder::Tribune(double X,double Y,double Z,double Heading,double Length,int Kind,int Which)
{
    using namespace plekkit;
    const FStand& S=RaceStands[Kind];
    const FFront F{X,Y,Heading+90.};
    const int Parts=FMath::Max(1,FMath::RoundToInt(Length/10.)); const double Wide=Length/Parts;
    TArray<FSeat> Seats;
    for(int i=0;i<Parts;i++) {
        const double Along=(i-(Parts-1)*.5)*Wide;
        Plek(*FString::Printf(TEXT("RVak%s"),S.Name),F.At(Along,0.,Z),F.Yaw,{Wide/10.,1.,1.});
        for(int r=0;r<S.Rows;r++) for(int k=0;k<13;k++) Seats.Add({F.At(Along+(-3.38+k*.63)*Wide/10.,1.4+r*.95+.42,Z+.95+r*.62),F.Yaw,false});
    }
    for(double E:{-1.,1.}) Plek(*FString::Printf(TEXT("RZij%s"),S.Name),F.At(E*Length*.5-(E<0.?.26:0.),0.,Z),F.Yaw);
    // What stops him, as steep as the stand is.
    const double Deep=1.4+S.Rows*.95+.3;
    const bool Across=FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Heading)))>.7;
    for(int c=0;c<4;c++) {
        const double From=c*Deep/4., High=c?.95+FMath::Max(0.,(From-1.4)/.95+1.8)*.62:1.6;
        const FVector M=F.At(0.,From+Deep/8.,0.);
        Wall(M.X,M.Y,Across?Length:Deep/4.,Across?Deep/4.:Length,Z+High);
    }
    // In the evening the lamps under the roof light the people and the track.
    for(double Half:{-1.,1.}) Pawn->Galas.Add({F.At(Half*Length*.26,-7.,Z+10.),FLinearColor(1.f,.94f,.82f),4800.f,62.f,0});
    auto& Skin=Pawn->Plek.RaceSkin[Which];
    if(!Skin) if(auto* Look=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Plek/M_PlekFan.M_PlekFan"))) {
        Skin=UMaterialInstanceDynamic::Create(Look,Pawn);
        Skin->SetScalarParameterValue(TEXT("Kleur"),1.f); Skin->SetScalarParameterValue(TEXT("Reach"),42.f);
    }
    if(Skin) Audience(Seats,Skin,Which>1?FKleedShow::StuntX:Which?CircuitX:TrackStartX,Which>1?FKleedShow::StuntY:Which?CircuitY:TrackStartY,.72,int(1903+X*3.+Y));
}

// A row of pit boxes. X and Y: the middle of its front, Heading is where it looks. Rear: the big building of the great circuit has another half.
void FIslandBuilder::Pits(double X,double Y,double Z,double Heading,int Count,bool Rear)
{
    using namespace plekkit;
    const FFront F{X,Y,Heading+90.};
    const bool Across=FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Heading)))>.7;
    const double Long=Count*Bay;
    { const FVector M=F.At(0.,5.2,0.); Mark(M.X,M.Y,Across?Long*.5+2.:13.,Across?13.:Long*.5+2.,0.,3); }
    const auto Block=[&](double Along,double Deep,double Wide,double Thick,double Top,double Low=-1.e9) {
        const FVector M=F.At(Along,Deep,0.);
        Pawn->Game.walls.push_back({M.X,M.Y,(Across?Wide:Thick)*.5,(Across?Thick:Wide)*.5,Top,Low});
    };
    for(int i=0;i<Count;i++) {
        const double Along=(i-(Count-1)*.5)*Bay;
        Plek(*FString::Printf(TEXT("RBox%d"),i%4),F.At(Along,0.,Z),F.Yaw);
        Plek(Rear?TEXT("RRug"):TEXT("RRugDun"),F.At(Along,9.,Z),F.Yaw);
        Label(*FString::FromInt(Rear?i+1:Count-i),F.At(Along,-1.71,Z+5.14),1.12,Heading,0x15191e);
        // From the back of the box to the start of the plate with the arrow: whoever stops on the arrow is helped as well.
        const FVector M=F.At(Along,1.1,Z);
        Pawn->Plek.Boxes.Add({M,Across?FVector2D(Bay*.5,7.5):FVector2D(7.5,Bay*.5)});
        if(i%2==0) Pawn->Lanterns.Add({F.At(Along,3.6,Z+3.7),FLinearColor(.92f,.97f,1.f),700.f,.3f});
    }
    for(int i=0;i<=Count;i++) {
        const double Along=-Long*.5+i*Bay;
        Block(Along,4.5,.34,9.,Z+4.4); Block(Along,.05,i%Count?1.72:1.8,.5,Z+4.4);
    }
    Block(0.,Rear?12.4:9.1,Long,Rear?7.2:.6,Z+8.7);
    Block(0.,3.6,Long+.4,11.2,Z+8.7,Z+4.4);         // the floor above: he can stand on the roof, and drives in below
    Plek(Rear?TEXT("REind16"):TEXT("REind9"),F.At(Long*.5,0.,Z),F.Yaw); Plek(Rear?TEXT("REind16"):TEXT("REind9"),F.At(-Long*.5-.2,0.,Z),F.Yaw);
    for(double S:{-1.,1.}) Pawn->Galas.Add({F.At(S*Long*.25,-9.,Z+9.),FLinearColor(1.f,.90f,.74f),4200.f,60.f,0});
    const FVector Mid=F.At(0.,0.,Z);
    Pawn->Plek.Rows.Add({Mid,F.At(1.,0.,Z)-Mid,F.At(0.,1.,Z)-Mid,Long*.5});
    for(auto*& Glow:Pawn->Plek.PitLamp) if(!Glow) {
        Glow=NewObject<UPointLightComponent>(Pawn);
        Glow->SetupAttachment(Pawn->GetRootComponent()); Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetIntensity(0.f); Glow->SetAttenuationRadius(1500.f);
        Glow->SetLightColor(FLinearColor(1.f,.95f,.86f)); Glow->SetSourceRadius(40.f); Glow->SetCastShadows(false); Glow->SetVisibility(false);
        Glow->RegisterComponent();
    }
}

// Race control, the gantry, the screen and the steps for the winners.
void FIslandBuilder::RacePost(double X,double Y,double Z,double Heading,double Size)
{
    if(auto* One=KitPiece(nullptr,plekkit::Kit,TEXT("RToren"),{X,Y,Z},Heading+90.)) One->SetRelativeScale3D(FVector(Size));
    Wall(X,Y,10.8*Size,10.8*Size,Z+17.4*Size);
    Lantern({X,Y,Z+25.*Size},FLinearColor(1.f,.1f,.05f),0.,1.4);
}
void FIslandBuilder::RaceGate(double X,double Y,double Z,double Heading)
{
    const plekkit::FFront F{X,Y,Heading+90.};
    KitPiece(nullptr,plekkit::Kit,TEXT("RPoort"),{X,Y,Z},F.Yaw);
    for(double S:{-1.,1.}) { const FVector M=F.At(S*10.1,0.,0.); Wall(M.X,M.Y,1.3,1.3,Z+10.5); }
}
void FIslandBuilder::RaceScreen(double X,double Y,double Z,double Heading)
{
    const plekkit::FFront F{X,Y,Heading+90.};
    if(auto* One=KitPiece(nullptr,plekkit::Kit,TEXT("RScherm"),{X,Y,Z},F.Yaw)) if(auto* Skin=PlekSkin(One,TEXT("beeld"))) Pawn->Plek.RaceBoards.Add(Skin);
    for(double S:{-1.,1.}) { const FVector M=F.At(S*4.6,.5,0.); Wall(M.X,M.Y,1.2,1.2,Z+9.); }
}
void FIslandBuilder::RacePodium(double X,double Y,double Z,double Heading)
{
    const plekkit::FFront F{X,Y,Heading+90.};
    KitPiece(nullptr,plekkit::Kit,TEXT("RPodium"),{X,Y,Z},F.Yaw);
    const bool Across=FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Heading)))>.7;
    const double Off[]={0.,-3.2,3.2}, High[]={1.5,1.1,.8};
    for(int i=0;i<3;i++) { const FVector M=F.At(Off[i],0.,0.); Wall(M.X,M.Y,Across?3.1:2.6,Across?2.6:3.1,Z+High[i]); }
    const FVector M=F.At(0.,2.75,0.); Wall(M.X,M.Y,Across?14.:.4,Across?.4:14.,Z+5.8);
}
