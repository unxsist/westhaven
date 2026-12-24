// Draws the crossings of the country roads from their plan (IslandBruggen.cpp): rows of the same part, what moves, the lamps. Included by IslandWorld.cpp.
void FIslandBuilder::Bruggen()
{
    using namespace island::brug;
    const Plan& P=Overgangen(); Zet(Pawn->Game);
    TMap<FString,TArray<const Stuk*>> Rows; for(const Stuk& S:P.stuk) Rows.FindOrAdd(UTF8_TO_TCHAR(S.mesh)).Add(&S);
    for(const auto& Row:Rows) {
        float Far=0.f; bool bAlways=false; for(const Stuk* S:Row.Value) { Far=FMath::Max(Far,S->ver); bAlways|=S->ver<=0.f; }
        auto* Many=KitRow(TEXT("Bruggen"),*Row.Key,bAlways?0.f:Far); if(!Many) continue;
        for(const Stuk* S:Row.Value) Many->AddInstance(FTransform(FRotator(S->pitch,S->yaw,S->roll),FVector(S->x,S->y,S->z)*100.,FVector(S->sx,S->sy,S->sz)));
        if(Row.Key==TEXT("Lampje")) { if(auto* Skin=Many->GetMaterial(0)) { Pawn->Brug.Lampen=UMaterialInstanceDynamic::Create(Skin,Many); Many->SetMaterial(0,Pawn->Brug.Lampen); } Many->SetCastShadow(false); }
        if(Row.Key==TEXT("Balkon")) Many->ComponentTags.Add(TEXT("Vloer"));
    }
    auto& B=Pawn->Brug; B.Leven.Begin();
    for(const Los& L:P.los) {
        if(!strcmp(L.mesh,"Tij")) {
            // The water of the flood wears the skin of the sea. In every corner: how deep it is there, and how far the edge.
            TArray<FVector> V,N; TArray<int32> I; TArray<FVector2D> Uv,Deep; constexpr int Nx=108,Ny=72; const FTransform At(FRotator(0.,L.yaw,0.),FVector(L.x,L.y,0.));
            const auto Lip=[](double U,double Vast) { const double T=FMath::Clamp((FMath::Abs(U)-Vast)/(1.-Vast),0.,1.); return T*T*(3.-2.*T); };
            for(int j=0;j<=Ny;j++) for(int i=0;i<=Nx;i++) {
                const double U=i*2./Nx-1.,W=j*2./Ny-1.,Low=FMath::Max(Lip(U,.72),Lip(W,.42))*1.62; const FVector Q=At.TransformPosition(FVector(U*324.,W*216.,0.));
                V.Add(FVector(Q.X-L.x,Q.Y-L.y,-Low)*100.); N.Add(FVector::UpVector); Uv.Add({Q.X*.01,Q.Y*.01}); const double Bed=1.36-Low-Terrain(Q.X,Q.Y); Deep.Add({FMath::Max(-2.,Bed),30.});
                if(i && j) { const int a=V.Num()-1; I.Append({a-Nx-2,a-1,a,a-Nx-2,a,a-Nx-1}); }
            }
            auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false);
            Sheet->CreateMeshSection_LinearColor(0,V,I,N,Uv,Deep,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
            Sheet->SetMaterial(0,Pawn->Living(MaterialNamed(TEXT("Ocean"))));      // the sea itself is only made after the bridges (GroundMesh): asked for its skin, there was none, and at high water a chessboard of 648 by 432 metres lay in the bay (mooi)
            Sheet->SetVisibility(false); Sheet->ComponentTags.Add(TEXT("Zacht")); B.Vloed=Sheet; B.Los.Add(nullptr); B.Was.Add(FVector(1.e9)); B.Gloed.Add(-1.f); continue;
        }
        auto* One=KitPiece(nullptr,TEXT("Bruggen"),UTF8_TO_TCHAR(L.mesh),FVector(L.x,L.y,L.z),L.yaw); B.Los.Add(One); B.Was.Add(FVector(1.e9)); B.Gloed.Add(-1.f);
        if(!One) continue;
        if(!std::strcmp(L.mesh,"KwalGroot")) One->SetCastShadow(false);      // it glows: its tentacles would lay black bars on the road
        One->ComponentTags.Add(TEXT("Zacht")); One->SetRelativeScale3D(FVector(L.maat*L.lx,L.maat,L.maat*L.lz)); if(L.ver>0.f) One->SetCullDistance(L.ver*100.f);
    }
    for(const Licht& L:P.licht) { Lantern(FVector(L.x,L.y,L.z),FLinearColor(L.r,L.g,L.b),L.sterk,L.kaal?-1.:.3); auto& Post=Pawn->Lanterns.Last(); Post.bDay=L.altijd; Post.Way=FVector(L.dx,L.dy,L.dz); }
    for(const Vlak& V:P.vlak) Mark(V.x,V.y,V.halfX,V.halfY,V.yaw,V.zand?11:3);
}
