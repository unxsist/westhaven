// What a crash needs besides IslandWreck.cpp: the groups the debris is drawn with, the
// lights of the fires and the red paint of the barrels that go bang.
void FIslandBuilder::Wrecks()
{
    auto& W=Pawn->Wreck;
    // The colours a piece can have. Paint of a car goes to the nearest one.
    constexpr int Shades[]={0xe82118,0xff7a12,0xffd21f,0x21a052,0x1e88ff,0x1d2fa8,0x8e44d6,0xff5fa2,0xf4f4f0,0x15171c,
                            0x83898f,0x9a6a42,0x4c8a36,0xbfe3f2,0x7a1a14};
    const auto Heap=[&](UStaticMesh* Mesh,int Tint,int Of=0) {
        auto* Group=Part<UInstancedStaticMeshComponent>();
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetStaticMesh(Mesh);
        Group->SetHasPerInstancePrevTransforms(true);
        FIslandWreck::FHeap New;
        New.Mesh=Group; New.Tint=Pigment(Tint); New.Of=Of;
        W.Heaps.Add(New);
        return Group;
    };
    // Leaves are the only thing in that green (IslandCrash.cpp): round ones, no tiles.
    for(int Tint:Shades) Heap(Meshes[Tint==0x4c8a36?Sphere:Box],Tint)->SetMaterial(0,Shine(Tint));
    // A piece of a car is a bent sheet in its paint, a piece of a wall a lump of its stone: no flat boxes, they looked like paving.
    auto* Sheet=FIslandWreck::Splinter(false);
    for(int Tint:Shades) if(Tint!=0x4c8a36 && Tint!=0x9a6a42 && Tint!=0xbfe3f2) Heap(Sheet,Tint,1)->SetMaterial(0,Shine(Tint));
    auto* Lump=FIslandWreck::Splinter(true);
    for(int Tint:{0xa9a496,0x7a3a2a}) Heap(Lump,Tint,2)->SetMaterial(0,Color(Tint));
    W.Wheels=W.Heaps.Num();
    Dress(Heap(Scenery(TEXT("SM_RoadWheel")),0x15171c));
    if(auto* Earth=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Island/Stad/SM_StadKluit.SM_StadKluit"))) {
        W.Clump=Part<UInstancedStaticMeshComponent>();
        W.Clump->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        W.Clump->SetStaticMesh(Earth);
    }
    // Three lights follow the latest fires. They cast no shadows: they flicker too fast for that.
    for(auto*& Bulb:W.Flare) {
        Bulb=NewObject<UPointLightComponent>(Pawn);
        Bulb->SetupAttachment(Pawn->GetRootComponent());
        Bulb->SetMobility(EComponentMobility::Movable);
        Bulb->IntensityUnits=ELightUnits::Unitless;
        Bulb->Intensity=0.f;
        Bulb->AttenuationRadius=8500.f;
        Bulb->SourceRadius=120.f;
        Bulb->CastShadows=false;
        Bulb->LightColor=FColor(255,158,82);
        Bulb->RegisterComponent();
        Bulb->SetVisibility(false);
    }
    int Kinds[int(Brittle::Count)]{};
    for(const Frail& F:Pawn->Game.crash.frails) ++Kinds[int(F.kind)];
    FString Tally;
    for(int Number:Kinds) Tally+=FString::Printf(TEXT(" %d"),Number);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BREAKABLE %d in %d parts, by kind%s"),int(Pawn->Game.crash.frails.size()),W.Pieces.Num(),*Tally);
}

void FIslandBuilder::Redden(UInstancedStaticMeshComponent* Barrels)
{
    const auto Slots=Barrels->GetMaterialSlotNames();
    for(int i=0;i<Slots.Num();i++) {
        const FString Slot=Slots[i].ToString();
        if(Slot.EndsWith(TEXT("1c6fd6"))) Barrels->SetMaterial(i,Shine(0xe01414));
        else if(Slot.EndsWith(TEXT("f4c21c"))) Barrels->SetMaterial(i,Shine(0xf6f1e4));
    }
}
