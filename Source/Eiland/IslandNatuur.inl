// Everything that grows and lies in the open country, from the tables of the biomes (IslandBiomes.h): trees, bushes, stones, things on the bottom of the sea.
// The machine says what stands where; here it becomes models. Nothing here stops him by itself: whatever is drawn with a trunk gets its wall from the one place
// that makes them all, and a tree goes down when a car means it.
void FIslandBuilder::Nature()
{
    Planted=Stems.Num();
    if(bDry) return;
    const double Began=FPlatformTime::Seconds();
    const auto Rows=flora::Plants();
    constexpr int Wide=2*int(world::HalfX/flora::Square)+2,Tall=2*int(world::HalfY/flora::Square)+2;
    TArray<std::vector<flora::Grown>> Squares; Squares.SetNum(Wide*Tall);
    // Where he drives, walks, fetches or lives nothing takes root.
    TMap<FIntPoint,TArray<FVector2D>> Things; for(const Pickup& Each:Pawn->Game.pickups) Things.FindOrAdd(FIntPoint(FMath::FloorToInt(Each.x/16.),FMath::FloorToInt(Each.y/16.))).Add({Each.x,Each.y});
    TMap<FIntPoint,TArray<FVector2D>> Hand; for(const FVector& S:Stems) Hand.FindOrAdd(FIntPoint(FMath::FloorToInt(S.X/16.),FMath::FloorToInt(S.Y/16.))).Add({S.X,S.Y});
    const auto Beside=[](const TMap<FIntPoint,TArray<FVector2D>>& In,double X,double Y,double Far) {
        const FIntPoint C(FMath::FloorToInt(X/16.),FMath::FloorToInt(Y/16.));
        for(int J=-1;J<=1;J++) for(int I=-1;I<=1;I++) if(const auto* Few=In.Find(C+FIntPoint(I,J))) for(const FVector2D& P:*Few) if(FMath::Square(P.X-X)+FMath::Square(P.Y-Y)<Far*Far) return true;
        return false; };
    const auto Taken_=[&](double X,double Y,double Within) {
        if(Pawn->GroundAt(X,Y)&11) return true;
        const int Rings=Within>3.6?2:1;
        for(int R=1;R<=Rings;R++) { const double Far=Within*R/Rings; const int N=Far>2.5?12:8; for(int K=0;K<N;K++) if(Pawn->GroundAt(X+FMath::Cos(K*TWO_PI/N)*Far,Y+FMath::Sin(K*TWO_PI/N)*Far)&(Within>2.?11:9)) return true; }
        return InPark(X,Y) || Cleared(X,Y) || RailKeep(X,Y) || TrackDistance(X,Y)<TrackWidth*.5+Within+2. || Beside(Things,X,Y,FMath::Min(15.,Within+3.)) || Beside(Hand,X,Y,FMath::Min(15.,Within)); };
    ParallelFor(Squares.Num(),[&](int32 K) { flora::Sow((K%Wide-Wide/2)*flora::Square,(K/Wide-Tall/2)*flora::Square,Taken_,Squares[K]); });
    // Which models each row is made of.
    struct FSort { TArray<UInstancedStaticMeshComponent*,TInlineAllocator<3>> Parts; TArray<int32,TInlineAllocator<3>> First; TArray<FTransform> At; bool bTree=false; double Tall=0.; };
    TArray<FSort> Sorts; Sorts.SetNum(int(Rows.size())); FString Missing;
    TMap<UInstancedStaticMeshComponent*,int32> Count;
    for(int R=0;R<Sorts.Num();R++) {
        const flora::Plant& P=Rows[size_t(R)]; FSort& S=Sorts[R]; const FString Name(ANSI_TO_TCHAR(P.model)); S.bTree=P.trunk>0. && !P.rock; S.Tall=P.tall;
        const auto Join=[&](const FString& Id) {
            if(!AIslandPilot::LandModel(Id)) return;
            auto* Group=P.far>0.f || Id==TEXT("Coconut")?Bed(Id,P.shadow,P.far):Stock(TEXT("nature/")+Id).Group;
            if(Group) S.Parts.Add(Group); };
        if(Name==TEXT("palm")) Join(TEXT("Coconut")); else { for(const TCHAR* Half:{TEXT("_wood"),TEXT("_foliage"),TEXT("_blossom")}) Join(Name+Half); if(!S.Parts.Num()) Join(Name); }
        if(!S.Parts.Num()) Missing+=TEXT(" ")+Name;
    }
    int Trees=0,All=0;
    for(const auto& Square:Squares) for(const flora::Grown& G:Square) {
        const flora::Plant& P=Rows[G.row]; FSort& S=Sorts[G.row]; if(!S.Parts.Num()) continue;
        const double X=G.x,Y=G.y; double Z=Drawn(X,Y);
        FQuat Lie=FQuat(FRotator(0.,G.yaw,0.));
        if(P.tilt>0.) Lie=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(FVector::UpVector,FVector(Drawn(X-1.5,Y)-Drawn(X+1.5,Y),Drawn(X,Y-1.5)-Drawn(X,Y+1.5),3.).GetSafeNormal()),P.tilt)*Lie;
        else if(P.trunk>0.) for(double Dx:{-.45,.45}) for(double Dy:{-.45,.45}) Z=FMath::Min(Z,Drawn(X+Dx,Y+Dy));      // on a slope the lowest side of the foot counts
        const double Mix=.94+.12*FMath::Frac(G.yaw*7.13);
        S.At.Add(FTransform(Lie,Point(X,Y,Z-P.sink*G.size),FVector(G.size,G.size,P.rock?G.size:G.size*Mix))); All++;
        if(!P.rock) Pawn->GrownAt(int(G.row),X,Y,Z,G.size); if(P.crown>0.) { Stems.Add({X,Y,FMath::Max(3.,P.crown*G.size*2.4)}); Trees++; }
    }
    for(FSort& S:Sorts) for(auto* Group:S.Parts) { S.First.Add(Group->GetInstanceCount()); if(S.At.Num()) Group->AddInstances(S.At,false,false); }
    for(FSort& S:Sorts) if(S.bTree) for(int I=0;I<S.At.Num();I++) { int Id=-1; for(int K=0;K<S.Parts.Num();K++) Id=Pawn->Breakable(S.Parts[K],S.First[K]+I,S.Tall*S.At[I].GetScale3D().X>12.?Brittle::Oak:Brittle::Tree,-1,-1,Id); }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_NATURE %d plants, %d of them trees, %d rows, %.2f s"),All,Trees,Sorts.Num(),FPlatformTime::Seconds()-Began);
    if(!Missing.IsEmpty()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING natuur%s"),*Missing);
}
