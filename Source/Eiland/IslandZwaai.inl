// The field of ZOEF beside the hangars of the old airfield: a round floor with a sun on it, a yellow dot for whoever waves, a shed with tins of smoke, pins and a
// great ball to push over. What happens there is in IslandZwaai.cpp and drawn by IslandZwaaiShow.cpp; models: Tools/werf/zoef.py. Part of IslandWorld.cpp.

void FIslandBuilder::ZoefField()
{
    using Z=Zwaai; auto& G=Pawn->Game; auto& Show=Pawn->WerfShow.Zoef; const TCHAR* const Kit=TEXT("Werf");
    const FRandomStream Kept=Random;
    Z::Stand(G); Mark(Z::X,Z::Y,Z::Round+2.6,Z::Round+1.4,0.,3); Mark(Z::SpotX,Z::SpotY-1.6,9.,3.4,0.,3); Mark(Z::ShedX+4.,Z::ShedY,6.5,6.,0.,3);
    KitPiece(nullptr,Kit,TEXT("ZoefVeld"),{Z::X,Z::Y,Ground},0.); KitPiece(nullptr,Kit,TEXT("ZoefLoods"),{Z::ShedX,Z::ShedY,Ground},0.); KitPiece(nullptr,Kit,TEXT("ZoefBank"),{Z::BenchX,Z::BenchY,Ground},90.);
    const auto Loose1=[&](USceneComponent* On,const TCHAR* Name,const FVector& At,bool bUp) { auto* One=KitPiece(On,Kit,Name,At,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); One->SetVisibility(bUp); } return One; };
    Show.Plane=Loose1(nullptr,TEXT("Zoef"),{0.,0.,0.},false); if(Show.Plane) Show.Prop=Loose1(Show.Plane,TEXT("ZoefProp"),{2.44,0.,1.25},false); for(auto*& One:Show.Wand) One=Loose1(nullptr,TEXT("Staf"),{0.,0.,0.},false);
    // The six kinds of each of its four parts, the tiles that change them, and the slate on the floor with the name that comes of it.
    static const TCHAR* const Bits[]={TEXT("Neus"),TEXT("Vleugel"),TEXT("Romp"),TEXT("Staart")}; Show.bBuilt=Show.Plane!=nullptr;
    for(int i=0;i<Z::Parts;i++) for(int k=0;k<Z::Kinds;k++) { auto* Mesh=KitMesh(Kit,*FString::Printf(TEXT("Zoef%s%d"),Bits[i],k),true); Show.Kinds[i][k]=Mesh; if(Mesh) Mesh->AddToRoot(); else Show.bBuilt=false; }
    if(Show.bBuilt) {
        KitPiece(nullptr,Kit,TEXT("ZoefTegels"),{Z::X,Z::Y,Ground},0.); Show.Plane->SetStaticMesh(nullptr);
        for(int i=0;i<Z::Parts;i++) { Show.Bits[i]=Loose1(Show.Plane,*FString::Printf(TEXT("Zoef%s0"),Bits[i]),{0.,0.,0.},false); Show.Loose[i]=Loose1(nullptr,*FString::Printf(TEXT("Zoef%s0"),Bits[i]),{0.,0.,0.},false); if(Show.Loose[i]) Show.Loose[i]->SetCastShadow(false); }
        Show.Name=Label(TEXT("ZOEF"),{Z::X,Z::HomeY-7.4,Ground+.10},1.35,0.,0xfff6dc); Show.Name->SetWorldRotation(FRotator(90.,-90.,0.)); Show.Name->SetCullDistance(14000.f); Show.Name->ComponentTags.Add(TEXT("Zacht"));
    }
    // Blue lamps round its edge as along the runway, one over the tins, one on each side of the dot.
    if(auto* Row=KitRow(Kit,TEXT("Randlamp"),320.f)) { for(int k=0;k<20;k++) { const double A=PI*(k+.5)/10.,X=Z::X+(Z::Round+.1)*FMath::Cos(A),Y=Z::Y+(Z::Round+.1)*FMath::Sin(A); Row->AddInstance(FTransform(FVector(X,Y,Z::Floor)*100.)); Lantern({X,Y,Z::Floor+.4},FLinearColor(.2f,.45f,1.f),0.,.22); } Row->SetCastShadow(false); }
    Lantern({Z::ShedX+4.,Z::ShedY,Ground+3.95},FLinearColor(1.f,.80f,.52f),1500.,.4);
    for(double S:{-1.,1.}) { const double X=Z::X+S*9.2,Y=Z::SpotY+.6; Stad(TEXT("Lantaarn"),X,Y,Ground,90.); Wall(X,Y,.3,.3,Ground+4.); Lantern({X,Y,Ground+4.2},FLinearColor(1.f,.84f,.58f),1300.,.42); }
    // The pins and the ball, as big as fits the plane.
    int& Group=Formation; for(int Row=0;Row<4;Row++) for(int K=0;K<=Row;K++) G.AddProp(Toy::Pin,Z::PinX+Row*1.5,Z::PinY+(K-Row*.5)*1.5,0.,1.6,Group,Z::Floor); ++Group;
    G.AddProp(Toy::Ball,Z::BallX,Z::BallY,0.,1.2,Group,Z::Floor); ++Group;
    // The man with the ear muffs, who waves when nobody else does; two who tinker in the shed; and who came to watch.
    Pawn->AddFolk(EFigure::Crew,2,Z::ManX,Z::ManY,Z::Floor-.04,90.,0.,true); Pawn->AddFolk(EFigure::Crew,6,Z::ShedX+6.6,Z::ShedY-1.2,Ground+.05,0.,0.,true);
    Pawn->AddFolk(EFigure::Kids,3,Z::BenchX-1.1,Z::BenchY-1.3,Ground+.02,90.,0.,true); Pawn->AddFolk(EFigure::Kids,8,Z::BenchX+.2,Z::BenchY-1.5,Ground+.02,100.,0.,true); Pawn->AddFolk(EFigure::Town,6,Z::BenchX+1.5,Z::BenchY-1.4,Ground+.02,95.,0.,true);
    Random=Kept;
}
