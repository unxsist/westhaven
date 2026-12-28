// The rides of round six in Unreal: every piece on its own place, so that IslandWagensShow.cpp only has to turn it. Included by
// IslandWorld.cpp. What the pieces are stands in IslandWagensParts.inl, written by Tools/wagens/build.py.
void FIslandBuilder::Wagen(AIslandPilot::FRig& R,const Model& Rides)
{
    // A ride whose own model is not here wears one of these (IslandStandIn.h): in its own colour, and without wagons behind it.
    const bool bBorrowed=!Rides.wagen && Rides.body;
    const Model& M=bBorrowed?ModelAt(FMath::Max(1,FindModel(Rides.body))):Rides;
    int Count=0;
    const wagen::Piece* First=wagen::PiecesOf(M.id,Count);
    if(!First || !M.wagen) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MODEL %hs"),M.id); return; }
    auto& W=R.Wagen;
    W.Row=M.wagen; W.Type=&M;
    // Between where it is and its springs hangs one more joint: that leans, rears, twirls and loops, with everything on it.
    W.Tilt=Part<USceneComponent>(R.Root);
    R.Body->AttachToComponent(W.Tilt,FAttachmentTransformRules::KeepRelativeTransform);
    static UMaterialInterface* Lacquer=nullptr;
    if(!Lacquer) { Lacquer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Mods/M_ModPaint.M_ModPaint")); if(Lacquer) Lacquer->AddToRoot(); }
    UMaterialInstanceDynamic* Coat=nullptr;
    const auto Find=[&](const char* Name) { for(int i=0;i<Count;i++) if(!FCStringAnsi::Strcmp(First[i].name,Name)) return i; return -1; };
    const auto Car=[&](int i) { for(int n=0;n<6 && i>=0;n++) { if(First[i].move==wagen::Move::Wagon) return i; if(!*First[i].on) return -1; i=Find(First[i].on); } return -1; };
    const int Cars=bBorrowed?0:FMath::Min(wagen::MostWagons,FMath::Max(M.wagen->train,M.wagen->deed.calls));
    for(int k=0;k<Cars;k++) W.Train.Add(Part<USceneComponent>(R.Root));
    // One of the pieces, on the one it hangs on (which is made first).
    TArray<TArray<USceneComponent*>> Made; Made.SetNum(FMath::Max(1,Cars));
    for(auto& Row:Made) Row.Init(nullptr,Count);
    TFunction<USceneComponent*(int,int)> Make=[&](int i,int k)->USceneComponent* {
        if(Made[k][i]) return Made[k][i];
        const wagen::Piece& P=First[i];
        const int Owner=Car(i),Under=*P.on?Find(P.on):-1;
        const bool Wheel=P.move==wagen::Move::Wheel,Hub=Wheel && Owner<0;
        USceneComponent* Parent=Under>=0?Make(Under,k):Owner>=0?W.Train[k]:Hub?W.Tilt:R.Body;
        const FVector From=Under>=0?Point(First[Under].at[0],First[Under].at[1],First[Under].at[2]):FVector::ZeroVector;
        const FVector At=Point(P.at[0],P.at[1],P.at[2])-From;
        USceneComponent* Joint=nullptr;
        if(Wheel) {
            // The springs move this joint up and down and round (TurnWheels); the wheel itself only looks outward.
            Joint=Part<USceneComponent>(Parent);
            Joint->SetRelativeLocation(At);
            if(Hub) R.Axle[FMath::Clamp(int(P.phase),0,5)]=Joint;
            Parent=Joint;
        }
        auto* Mesh=KitPiece(Parent,TEXT("Wagens"),*FString::Printf(TEXT("%hs%hs"),M.id,P.name),FVector::ZeroVector,Wheel && P.at[1]<-.01?180.:0.);
        if(!Wheel && Mesh) Mesh->SetRelativeLocation(At);
        if(Mesh) {
            if(P.clear) Mesh->SetCastShadow(false);
            if(P.coat && Lacquer) {
                if(!Coat) { auto* Eigen=UIslandBlokRitShow::Lak(M.id); Coat=UMaterialInstanceDynamic::Create(Eigen?Eigen:Lacquer,Pawn); Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(Rides.paint)); R.Coat.Add(Coat); }
                for(int m=0;m<Mesh->GetNumMaterials();m++) Mesh->SetMaterial(m,Coat);
            }
            Mesh->SetCustomPrimitiveDataFloat(8,6.f); Mesh->SetCustomPrimitiveDataFloat(9,0.f);       // after the eight of its lamps (IslandShine.h); how its cloth flutters: centimetres, and how far on it is
        }
        if(!Joint) Joint=Mesh?static_cast<USceneComponent*>(Mesh):Part<USceneComponent>(Parent);
        Made[k][i]=Joint;
        if(P.move!=wagen::Move::Fixed && P.move!=wagen::Move::Wagon && !Hub) W.Bits.Add({Joint,&P,At,0.,1.e9,1.e9,Owner>=0?k:-1});
        if(Mesh && Mesh->GetStaticMesh()) for(const FStaticMaterial& Slot:Mesh->GetStaticMesh()->GetStaticMaterials()) if(Slot.MaterialSlotName==TEXT("cloth")) { W.Cloth.Add(Mesh); break; }
        return Joint;
    };
    for(int i=0;i<Count;i++) {
        const int Owner=Car(i);
        // A wagon that is only for one place in the row says which: 1 is the first behind him.
        for(int k=0;k<(Owner>=0?Cars:1);k++) if(Owner<0 || First[Owner].phase<.5 || int(First[Owner].phase)==k+1) Make(i,k);
    }
}
