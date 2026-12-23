// The zip lines over both cities (IslandKabel.h says where): cables with lanterns between them, the railings on the backs of the giraffes, the arches with a bell
// where they come in, and the lines themselves for the game. The giraffes come with the play gardens (IslandHof.inl). -KabelKaal: without them.
void FIslandBuilder::Kabels()
{
    namespace kb=island::kabel;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("KabelKaal"));
    if(bBare || !HofOpen() || !Stock(TEXT("gevel/HofGiraf3")).Group || !Stock(TEXT("gevel/KabelRol")).Group) return;
    auto& G=Pawn->Game; auto& Life=Pawn->Kabel; const auto Posts=kb::Posts(); const auto All=kb::Lines();
    const auto Batch=[&](const TCHAR* Id,double Far) -> UInstancedStaticMeshComponent* {
        const FStock& Item=Stock(Id); if(!Item.Group) return nullptr;
        if(!Item.Group->GetInstanceCount()) { Item.Group->SetCullDistances(float(Far*80.),float(Far*100.)); Item.Group->bAffectDistanceFieldLighting=false; }
        return Item.Group; };
    const auto Stand=[&](const TCHAR* Id,double Far,const FVector& At,double Yaw,const FVector& Size=FVector(1.)) { if(bDry) return; if(auto* Group=Batch(Id,Far)) Group->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(Yaw)-90.,0.),At*100.,Size)); };
    // ---- The heads: each turns on its neck and looks at who is there (IslandKabelShow.cpp).
    for(const kb::Post& P:Posts) {
        auto& Head=Life.Heads.AddDefaulted_GetRef(); Head.At={P.x,P.y,P.z+kb::Crown+3.3}; Head.Rest=Head.Yaw=P.yaw+UE_DOUBLE_PI;
        Head.Body=Solo(nullptr,TEXT("gevel/KabelKop"),Head.At,FMath::RadiansToDegrees(Head.Yaw)+180.); if(Head.Body) Head.Body->bAffectDistanceFieldLighting=false;
    }
    // ---- The railings: what stops him is as wide as what he sees.
    for(const kb::Piece& R:kb::Rails()) { Stand(TEXT("gevel/KabelHek"),260.,{R.x,R.y,R.z},R.yaw,{R.wide,1.,1.}); Bar(R.x,R.y,.06,.72*R.wide,R.yaw,R.z+1.05,R.z-.2); }
    for(const kb::Piece& R:kb::Mats()) { Stand(TEXT("gevel/KabelMat"),260.,{R.x,R.y,R.z},R.yaw); Bar(R.x,R.y,.18,1.62,R.yaw,R.z+.68,R.z-.2); }
    // ---- The arches: two posts, and the heap of cushions that he lands in.
    for(const kb::Arch& A:kb::Arches()) {
        Stand(TEXT("gevel/KabelPoort"),420.,{A.x,A.y,A.z},A.yaw); const FVector2D Out(FMath::Cos(A.yaw),FMath::Sin(A.yaw)),Side(Out.Y,-Out.X);
        for(double E:{-1.,1.}) Bar(A.x+Side.X*E*2.05,A.y+Side.Y*E*2.05,.12,.12,A.yaw,A.z+2.55,A.z-.2);
        Bar(A.x-Out.X*.47,A.y-Out.Y*.47,.34,1.85,A.yaw,A.z+1.25,A.z-.2);
    }
    // ---- The cables: from the yoke under the chin, over his path, to the arch; between them a third one with lanterns.
    const auto Rope=[&](const FVector& A,const FVector& B,double Thick,int Tint) { const FVector D=B-A; Put(Box,Tint,(A+B)*.5,{D.Size()+.02,Thick,Thick},D.Rotation()); };
    const auto Arches=kb::Arches(); int Lamps=0; double Whole=0.;
    for(size_t i=0;i<All.size();i++) {
        const kb::Line& L=All[i]; const kb::Arch& A=Arches[i]; const FVector D(L.dx,L.dy,0.),Right(-L.dy,L.dx,0.); Whole+=L.length; const size_t N=L.path[0].size();
        const auto On=[&](int e,size_t k) { const auto& W=L.cable[e][k]; return FVector(W.x,W.y,W.z); };
        TArray<FVector> Way[3];
        for(int e:{0,1}) { Way[e].Add(On(e,0)-D*(L.from<0?1.0:2.68)+FVector(0.,0.,L.from<0?2.30:2.22)); for(size_t k=0;k+1<N;k++) Way[e].Add(On(e,k)+FVector(0.,0.,kb::Hang)); Way[e].Add(FVector(A.x,A.y,A.z+2.30)-D*.16+Right*(e?kb::Apart:-kb::Apart)); }
        if(L.from>=0) Way[2].Add((Way[0][0]+Way[1][0])*.5+FVector(0.,0.,.12));
        for(size_t k=L.from<0?1:0;k+1<N;k++) Way[2].Add((On(0,k)+On(1,k))*.5+FVector(0.,0.,kb::Hang+.45)); Way[2].Add(FVector(A.x,A.y,A.z+2.78));
        for(int e:{0,1,2}) for(int k=1;k<Way[e].Num();k++) Rope(Way[e][k-1],Way[e][k],e==2?.028:.045,e==0?0xc23a30:e==1?0x2f6fc0:0x4a4f57);
        double To=9.,Run=0.; for(int k=1;k<Way[2].Num();k++) { const FVector P=Way[2][k-1],Q=Way[2][k]; const double Far=FVector::Dist(P,Q); for(;To<Run+Far;To+=12.5) { Stand(TEXT("gevel/KabelLampion"),520.,FMath::Lerp(P,Q,(To-Run)/Far),A.yaw); Lamps++; } Run+=Far; }
        // ---- What he rides on.
        for(int e:{0,1}) { Chute R{kb::Id,L.path[e],{},L.speed,false,false}; double Far=0.; for(size_t k=0;k<N;k++) { if(k) { const auto &a=L.path[e][k-1],&b=L.path[e][k]; Far+=FMath::Sqrt(FMath::Square(b.x-a.x)+FMath::Square(b.y-a.y)+FMath::Square(b.z-a.z)); } R.far.push_back(Far); } G.chutes.push_back(std::move(R)); }
        // ---- The grips that wait for him, and the bear.
        const double Look=FMath::RadiansToDegrees(FMath::Atan2(-L.dy,-L.dx));
        for(int e:{0,1}) { auto& Grip=Life.Grips.AddDefaulted_GetRef(); Grip.Body=Solo(nullptr,TEXT("gevel/KabelRol"),On(e,0),Look); if(Grip.Body) { Grip.Body->SetCullDistance(42000.f); Grip.Body->bAffectDistanceFieldLighting=false; } }
        auto* Bear=Solo(nullptr,TEXT("gevel/KabelBeer"),On(0,0),Look); Life.Bears.Add(Bear); if(Bear) { Bear->SetCullDistance(42000.f); Bear->bAffectDistanceFieldLighting=false; Bear->SetVisibility(false); }
        UE_LOG(LogTemp,Display,TEXT("KABEL %d: %d to %d, %.0f m from %.1f %.1f %.1f to %.1f %.1f %.1f"),int(i),L.from,L.to,L.length,On(0,0).X,On(0,0).Y,On(0,0).Z,On(0,N-1).X,On(0,N-1).Y,On(0,N-1).Z);
    }
    UE_LOG(LogTemp,Display,TEXT("KABELS %d giraffes, %d pairs, %.0f m, %d lanterns"),int(Posts.size()),int(All.size()),Whole,Lamps);
}
