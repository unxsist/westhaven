// The very last thing the builder does: whatever looks solid and is not gets a wall as large as it is drawn (IslandSolid.cpp). Part of
// IslandWorld.cpp. Everything is looked at that was put down in rows, whoever built it; so a new street or a new rail needs nothing of
// its own. Left out: what bends or flies, what he may knock over (that is solid through IslandCrash) and what moves about.
void FIslandBuilder::Solids()
{
    const double Began=FPlatformTime::Seconds();
    island::tocht::Boven(Pawn->Game.walls);      // the cliffs of the volcano have no underside: they stood unseen in the hall below it (tocht)
    TSet<TPair<const UInstancedStaticMeshComponent*,int32>> Weak; Weak.Reserve(Pawn->Wreck.Pieces.Num());
    for(const auto& Part:Pawn->Wreck.Pieces) Weak.Add({Part.Mesh,Part.Instance});
    TSet<const UActorComponent*> Moves;
    for(const auto* Each:Pawn->ToyMesh) Moves.Add(Each);
    for(const auto* Each:Pawn->Making.Row) Moves.Add(Each);
    for(const auto* Each:Pawn->PickupMesh) Moves.Add(Each);
    for(const auto* Each:Pawn->Plek.Fans) Moves.Add(Each);
    for(const auto* Each:Pawn->SuitRack) Moves.Add(Each);
    Moves.Append({Pawn->Plek.Flags,Pawn->Workshop.Furrows,Pawn->Workshop.Straw,Pawn->Fair.Cans,Pawn->Growth.HeapRow,Pawn->Wreck.Clump,Pawn->Hero.Get(),Pawn->Mirrors.Get(),Pawn->Kerst.Ropes});
    for(const auto& Each:Pawn->Growth.Sorts) Moves.Add(Each.Row);
    // What is only there at Christmas has walls that come and go with it (KerstWall).
    for(const auto& Each:Pawn->Kerst.Rows) if(Each.bDress) Moves.Add(Each.Mesh);
    const auto Skin=[](const UMeshComponent* Mesh) {
        UMaterialInterface* Coat=Mesh->GetNumMaterials()?Mesh->GetMaterial(0):nullptr;
        if(const auto* Made=Cast<UMaterialInstanceDynamic>(Coat)) return std::string(Made->Parent?TCHAR_TO_ANSI(*Made->Parent->GetName()):"");
        return std::string(Coat?TCHAR_TO_ANSI(*Coat->GetName()):"");
    };
    Firm All(Pawn->Game);
    if(!Pawn->Atlas) Pawn->Atlas=MakeUnique<island::Atlas>();
    const Lanes Free(*Pawn->Atlas,Pawn->Roads);
    All.keep=[&](const Block& B) { return Free.Touches(B); };
    const auto Place=[](const std::vector<Cut>* Cuts,const FTransform& At) {
        Firm::Drawn D; const FVector P=At.GetLocation()*.01,Big=At.GetScale3D();
        D.cuts=Cuts; D.x=P.X; D.y=P.Y; D.z=P.Z;
        const FVector Axis[3]={At.GetUnitAxis(EAxis::X),At.GetUnitAxis(EAxis::Y),At.GetUnitAxis(EAxis::Z)};
        for(int k=0;k<3;k++) { D.size[k]=Big[k]; for(int n=0;n<3;n++) D.ax[k][n]=Axis[k][n]; }
        return D;
    };
    const auto CutsFor=[](const std::string& Name) { return Name=="Cube"?&CutsOf(Round::Box):Name=="Cylinder"?&CutsOf(Round::Cylinder):Name=="Cone"?&CutsOf(Round::Cone):Name=="Sphere"?&CutsOf(Round::Ball):CutsOf(Name); };
    // A stall or a terrace has a wall already, which goes when he knocks it over: that one becomes as large as what is drawn.
    for(int Id=0;Id<Pawn->Wreck.First.Num() && Id<int(Pawn->Game.crash.frails.size());Id++) {
        const Frail& F=Pawn->Game.crash.frails[Id];
        if(F.wall<0 || F.kind==Brittle::Tree || F.kind==Brittle::Oak) continue;
        for(int k=Pawn->Wreck.First[Id];k>=0;k=Pawn->Wreck.Pieces[k].Next) {
            const auto& Part=Pawn->Wreck.Pieces[k];
            const std::string Way(TCHAR_TO_ANSI(*Part.Mesh->GetStaticMesh()->GetOutermost()->GetName()));
            if(!Yields(Way,Skin(Part.Mesh))) All.Weak(F.wall,Place(CutsFor(Way.substr(Way.rfind('/')+1)),Part.Home));
        }
    }
    TArray<FString> Names;
    struct FFrom { UStaticMeshComponent* Body; int32 Instance,First,End; FTransform At; };          // which things the pieces came from, for what moves (IslandSolidMoves.cpp)
    TArray<FFrom> From;
    TInlineComponentArray<UInstancedStaticMeshComponent*> Rows; Pawn->GetComponents(Rows);
    for(auto* Row:Rows) {
        const UStaticMesh* Mesh=Row->GetStaticMesh();
        if(!Mesh || !Row->IsVisible() || Row->bHiddenInGame || Moves.Contains(Row) || Row->ComponentHasTag(TEXT("Zacht")) || Row->GetAttachParent()!=Pawn->GetRootComponent()) continue;
        const FString Path=Mesh->GetOutermost()->GetName(); const std::string Way(TCHAR_TO_ANSI(*Path)),Name=Way.substr(Way.rfind('/')+1);
        if(Yields(Way,Skin(Row))) continue;
        const std::vector<Cut>* Cuts=CutsFor(Name);
        if(!Cuts) continue;
        const int Tag=Names.Add(FString(Name.c_str())+TEXT("/")+Skin(Row).c_str());
        const bool bWild=Name.find("SM_stone_")==0,bGiant=GiantTree(Name);
        for(int32 i=0;i<Row->GetInstanceCount();i++) {
            FTransform At;
            if(!Row->GetInstanceTransform(i,At,true) || At.GetLocation().Z<-2000. || (!bGiant && Weak.Contains({Row,i}))) continue;
            const FVector Half=Mesh->GetBoundingBox().GetExtent()*At.GetScale3D().GetAbs()*.01;
            Firm::Drawn D=Place(Cuts,At); D.wild=bWild; D.stays=Stays(Name,Half.X,Half.Y,Half.Z); D.goes=!D.stays && Goes(Half.X,Half.Y);
            const int32 Before=int32(All.pieces.size());
            All.Add(D,Tag);
            if(Pawn->bTest) From.Add({Row,i,Before,int32(All.pieces.size()),At});
        }
    }
    // The large models that stand there once (the ship, his house, the launch centre, the fair): what their own plan leaves open. Their
    // rooms are hidden while he is far away, so what is not visible counts as well.
    TInlineComponentArray<UStaticMeshComponent*> Alone; Pawn->GetComponents(Alone);
    for(auto* One:Alone) {
        const UStaticMesh* Mesh=One->GetStaticMesh();
        if(!Mesh || One->IsA<UInstancedStaticMeshComponent>() || One->ComponentHasTag(TEXT("Zacht")) || One->GetAttachParent()!=Pawn->GetRootComponent()) continue;
        const std::string Name(TCHAR_TO_ANSI(*Mesh->GetName()));
        Firm::Drawn D=Place(nullptr,One->GetComponentTransform());
        D.cuts=PlugsOf(Name,D);
        const int32 Before=int32(All.pieces.size());
        if(D.cuts) { All.Add(D,Names.Add(FString(Name.c_str()))); From.Add({One,-1,Before,int32(All.pieces.size()),One->GetComponentTransform()}); }
    }
    const double Laid=FPlatformTime::Seconds();
    const int Gave=All.Settle([](int Count,const std::function<void(int)>& One) { ParallelFor(Count,[&](int32 k) { One(k); }); });
    auto& Moving=Pawn->Moving; Moving.Alone.Reset(); Moving.Rows.Reset();
    for(const FFrom& Of:From) {
        TArray<int32> Walls;
        for(int32 k=Of.First;k<Of.End;k++) for(int n=0;n<All.pieces[size_t(k)].walls;n++) Walls.Add(All.pieces[size_t(k)].wall+n);
        if(!Walls.Num()) continue;
        if(Of.Instance<0) Moving.Alone.Add({Of.Body,Of.At,MoveTemp(Walls),{},false});
        else Moving.Rows.Add({Cast<UInstancedStaticMeshComponent>(Of.Body),Of.Instance,Of.At.GetLocation()});
    }
    TArray<int> Each; Each.SetNumZeroed(Names.Num());
    for(const auto& P:All.pieces) if(P.why==Firm::Added) ++Each[P.tag];
    TArray<int> Order; for(int i=0;i<Names.Num();i++) if(Each[i]) Order.Add(i);
    Order.Sort([&](int A,int B) { return Each[A]>Each[B]; });
    FString Most; for(int i=0;i<FMath::Min(12,Order.Num());i++) Most+=FString::Printf(TEXT(" %s %d"),*Names[Order[i]],Each[Order[i]]);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SOLID %d things in %d pieces: %d walls, %d floors, %d on a road, %d by the rails, %d in somebody's place, %d stalls larger; %.0f ms to look up, %.0f ms to judge. Most:%s"),
        All.things,int(All.pieces.size()),Gave,All.count[Firm::Tread],All.count[Firm::Road],All.count[Firm::Rails],All.count[Firm::Taken],All.grown,(Laid-Began)*1000.,(FPlatformTime::Seconds()-Laid)*1000.,*Most);
}
