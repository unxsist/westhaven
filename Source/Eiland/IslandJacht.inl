// The marina east of the great bridge: a quay of planks and stones with palms, three jetties, twelve yachts whose sails he hoists, cruisers, sloops and
// houseboats, the wash for the duck, the harbour tower with its slide, and three little shops. What moves there is in IslandJachten.cpp and drawn by
// IslandJachtShow.cpp; the models are made by Tools/werf/jacht.py. Part of IslandWorld.cpp.

void FIslandBuilder::Marina()
{
    using J=Jachten; auto& G=Pawn->Game; auto& Show=Pawn->WerfShow.Jacht; const TCHAR* const Kit=TEXT("Werf"); constexpr double Q=J::Quay,Z=J::JettyZ;
    const FRandomStream Kept=Random;                                                 // everything that is planted after this keeps the dice it always had
    const auto Spot=[&](UInstancedStaticMeshComponent* Row,double Px,double Py,double Pz,double Heading,int Tint=0xffffff,double Size=1.) {
        if(!Row) return; const int I=Row->AddInstance(FTransform(FRotator(0.,Heading,0.),FVector(Px,Py,Pz)*100.,FVector(Size)));
        if(Tint!=0xffffff) { if(Row->NumCustomDataFloats<3) Row->SetNumCustomDataFloats(3); const auto C=Pigment(Tint); for(int k=0;k<3;k++) Row->SetCustomDataValue(I,k,k==0?C.R:k==1?C.G:C.B); }
    };
    const auto Loose1=[&](const TCHAR* Name,bool bUp=true) { auto* One=KitPiece(nullptr,Kit,Name,FVector::ZeroVector,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); One->SetVisibility(bUp); } return One; };
    J::Stand(G);

    // ---- The quay: twelve pieces of twenty metres, and the ground behind it.
    if(auto* Row=KitRow(Kit,TEXT("JachtKade"))) for(int i=0;i<12;i++) Spot(Row,J::QuayX,161.+20.*i,Q,0.);
    Mark(J::QuayX+14.,271.,16.,122.,0.,3);
    // Lamps along the water, by turns with palms on the town side; not where a jetty begins or the lift of the duck rolls.
    const auto Free=[&](double Y,double Gap) { for(int k=0;k<3;k++) if(FMath::Abs(Y-J::JettyY(k))<Gap) return false; return FMath::Abs(Y-J::DuckY)>7.5+Gap*.3; };
    FVector Last=FVector::ZeroVector;
    for(int i=0;i<13;i++) {
        const double Y=157.+i*17.6; if(Y>375.) break;
        const double At=Free(Y,3.)?Y:Free(Y+4.,3.)?Y+4.:Y-5.; if(!Free(At,2.6)) { Last=FVector::ZeroVector; continue; }
        Stad(TEXT("Lantaarn"),J::QuayX+6.05,At,Q,180.); Wall(J::QuayX+6.05,At,.3,.3,Q+4.); const FVector Head(J::QuayX+6.05,At,Q+4.2); Lantern(Head,FLinearColor(1.f,.80f,.52f),i%2?0.:1000.,.42);
        if(!Last.IsZero() && FVector::Dist(Last,Head)<24. && FMath::Abs((Last.Y+Head.Y)*.5-J::DuckY)>12.) Garland(Last,Head,.9,true); Last=Head;
    }
    for(double Y:{165.,197.,206.,246.,256.,338.,352.,376.}) Palm(J::QuayX+20.5,Y,.95+.03*FMath::Fmod(Y,7.));
    for(double Y:{190.,244.,322.,344.}) Loose(TEXT("Bank"),Brittle::Bench,J::QuayX+7.6,Y,Q,180.,.45,.9);
    for(double Y:{187.2,192.8,241.,319.,347.}) Loose(TEXT("Bloemkuip"),Brittle::Bollard,J::QuayX+7.7,Y,Q,0.,.8,1.);

    // ---- The jetties: planks, posts with water and light, a little tower at the head of each.
    const int Heads[]={0x36a853,0xffc62b,0xe2362b};
    if(auto* Row=KitRow(Kit,TEXT("JachtSteiger"))) for(int k=0;k<3;k++) for(int i=0;i<19;i++) Spot(Row,J::JettyX0+4.+8.*i,J::JettyY(k),Z,0.);
    if(auto* Row=KitRow(Kit,TEXT("JachtBrug"))) for(int k=0;k<3;k++) Spot(Row,J::JettyX1-1.,J::JettyY(k),Z,0.);
    if(auto* Row=KitRow(Kit,TEXT("JachtLicht"),0.f)) for(int k=0;k<3;k++) { Spot(Row,J::JettyX0+1.,J::JettyY(k),Z,0.,Heads[k]); Lantern({J::JettyX0+1.,J::JettyY(k),Z+3.35},k==0?FLinearColor(.3f,1.f,.5f):k==1?FLinearColor(1.f,.9f,.6f):FLinearColor(1.f,.25f,.2f),0.,.9); }
    if(auto* Row=KitRow(Kit,TEXT("JachtKast"),220.f)) for(int k=0;k<3;k++) for(int i=0;i<9;i++) {
        const double S=(i+k)%2?1.:-1.,X=J::JettyX0+9.5+i*16.5; Spot(Row,X,J::JettyY(k)+S*2.02,Z,S>0.?-90.:90.); Wall(X,J::JettyY(k)+S*2.02,.32,.32,Z+1.2);
        Lantern({X,J::JettyY(k)+S*1.9,Z+1.14},FLinearColor(1.f,.84f,.58f),k==1 && i%3==1?420.:0.,.22);
    }
    if(auto* Row=KitRow(Kit,TEXT("JachtVinger"))) {
        for(int i=0;i<J::Yachts;i++) { const auto B=J::Lies(i); Spot(Row,B.x+2.95,J::Y+B.side*2.36,Z-.1,B.side>0?0.:180.); }
        for(const auto& A:J::Guests()) if(A.what==J::Hull::Cruiser) { const double S=A.yaw>0.?1.:-1.; Spot(Row,A.x+2.75,J::JettyY(0)+S*2.36,Z-.1,S>0.?0.:180.); }
    }
    KitPiece(nullptr,Kit,TEXT("JachtPoort"),{J::QuayX+2.5,J::Y,Q},0.); for(double S:{-1.,1.}) Lantern({J::QuayX+2.5,J::Y+S*2.6,Q+5.62},FLinearColor(1.f,.86f,.6f),S>0.?900.:0.,.5);
    // Houseboats: they hardly move. Their colour is that of their walls.
    { const int Tints[]={0x3f8fb0,0xffc62b,0xe07a9a}; if(auto* Row=KitRow(Kit,TEXT("JachtWoonboot"))) for(const auto& A:J::Guests()) if(A.what==J::Hull::House) { Spot(Row,A.x,A.y,0.,0.,Tints[A.colour%3]); Lantern({A.x+1.05,A.y-2.4,2.9},FLinearColor(1.f,.76f,.45f),260.,.2); } }

    // ---- What moves: hulls, sails, the duck and its lift (IslandJachtShow.cpp).
    for(int k=0;k<J::Yachts;k++) Show.Sail[k]=Loose1(*FString::Printf(TEXT("JachtZeil%d"),k),false);
    Show.Duck=Loose1(TEXT("JachtEend")); Show.Foam=Loose1(TEXT("JachtSchuim"),false); Show.Lift=Loose1(TEXT("JachtLift")); Show.Band=Loose1(TEXT("JachtBand")); Show.Strap=Loose1(TEXT("JachtRiem"));
    for(int k=0;k<2;k++) Show.Brush[k]=Loose1(TEXT("JachtBorstel")); Show.Knob=Loose1(TEXT("JachtKnopDop"));
    KitPiece(nullptr,Kit,TEXT("JachtBaan"),{J::QuayX,J::DuckY,Q},0.); Lantern({J::QuayX-10.4,J::DuckY+3.98,1.7},FLinearColor(1.f,.86f,.6f),420.,.3);
    for(double H:{0.,180.}) { KitPiece(nullptr,Kit,TEXT("JachtWastoren"),{J::BrushX,J::DuckY,Q},H); KitPiece(nullptr,Kit,TEXT("JachtVerf"),{J::PaintX,J::DuckY,Q},H); }
    KitPiece(nullptr,Kit,TEXT("JachtDroger"),{J::DryX+6.,J::DuckY,Q},0.); KitPiece(nullptr,Kit,TEXT("JachtKnop"),{J::ButtonX,J::ButtonY+.75,Q},0.);
    Lantern({J::BrushX+1.15,J::DuckY-3.9,Q+6.5},FLinearColor(1.f,.92f,.8f),1500.,.4); Lantern({J::BrushX+1.15,J::DuckY+3.9,Q+6.5},FLinearColor(.75f,.92f,1.f),0.,.4); Mark(J::QuayX+20.,J::DuckY,24.,8.,0.,3);

    // ---- The tower with its lift and slide, the shops.
    KitPiece(nullptr,Kit,TEXT("JachtToren"),{J::TowerX,J::TowerY,Q},0.); Mark(J::TowerX,J::TowerY,6.,8.,0.,3); Lantern({J::TowerX,J::TowerY,J::Balcony+3.75},FLinearColor(1.f,.9f,.65f),2600.,1.1); Lantern({J::TowerX-3.4,J::TowerY,Q+3.},FLinearColor(1.f,.84f,.58f),500.,.3);
    { auto* Cage=Part<USceneComponent>(); Cage->SetRelativeLocation(Point(J::TowerX,J::LiftY,Q)); KitPiece(Cage,Kit,TEXT("JachtLiftbak"),{0.,0.,0.},90.);
      auto& New=Pawn->Town.Cages.AddDefaulted_GetRef(); New.Body=Cage; New.Lift=FName(TEXT("havenlift")); New.At=FVector(J::TowerX,J::LiftY,Q); New.Up=J::Balcony-Q; }
    KitPiece(nullptr,Kit,TEXT("JachtWinkels"),{J::ShopsX,J::ShopsY,Q},0.); Mark(J::ShopsX+4.,J::ShopsY,6.,14.,0.,3);
    for(int k=0;k<3;k++) Lantern({J::ShopsX-1.1,J::ShopsY-9.6+8.*k,Q+2.35},FLinearColor(1.f,.80f,.5f),650.,.26);

    // ---- A yacht on the quay that gets new paint, buoys in the water, who lives and works here.
    const double Bx=J::QuayX+15.5,By=359.; if(auto* Row=KitRow(Kit,TEXT("JachtBok"))) Spot(Row,Bx,By,Q,90.); if(auto* Hull=KitPiece(nullptr,Kit,TEXT("JachtKruiser"),{Bx,By,Q+1.42},90.)) { const auto C=Pigment(0x3fc1c9); Hull->SetCustomPrimitiveDataFloat(0,C.R); Hull->SetCustomPrimitiveDataFloat(1,C.G); Hull->SetCustomPrimitiveDataFloat(2,C.B); }
    G.walls.push_back({Bx,By,1.55,4.4,Q+2.9,Q+1.}); for(double U:{-2.2,1.6}) G.walls.push_back({Bx,By+U,1.5,.16,Q+1.3,Q});
    Pawn->AddFolk(EFigure::Crew,4,Bx-2.3,By+1.,Q+.02,0.,0.,true); Pawn->AddFolk(EFigure::Crew,7,Bx+2.2,By-2.,Q+.02,180.,0.,true); Pawn->AddFolk(EFigure::Crew,1,J::ButtonX+3.2,J::ButtonY+.2,Q+.02,90.,0.,true);
    Pawn->AddFolk(EFigure::Town,3,J::ShopsX-2.2,J::ShopsY-9.2,Q+.02,0.,0.,true); Pawn->AddFolk(EFigure::Kids,2,J::ShopsX-2.4,J::ShopsY-8.2,Q+.02,20.,0.,true); Pawn->AddFolk(EFigure::Kids,6,J::ShopsX-3.4,J::ShopsY-9.8,Q+.02,-10.,0.,true); Pawn->AddFolk(EFigure::Town,9,J::ShopsX-2.1,J::ShopsY+7.4,Q+.02,0.,0.,true);
    Pawn->AddFolk(EFigure::Town,12,J::QuayX+3.4,184.,Q+.02,90.,32.); Pawn->AddFolk(EFigure::Town,5,J::QuayX+3.,292.,Q+.02,90.,60.); Pawn->AddFolk(EFigure::Kids,9,J::QuayX+4.2,300.,Q+.02,90.,40.); Pawn->AddFolk(EFigure::Town,8,1340.,J::Y-1.1,Z+.02,0.,70.); Pawn->AddFolk(EFigure::Kids,1,1420.,J::JettyY(2)+1.,Z+.02,180.,60.);
    for(const auto& A:J::Guests()) if(A.what==J::Hull::House && A.colour!=1) { Pawn->AddFolk(EFigure::Town,14+A.colour,A.x-2.8,A.y-.6,3.53,-90.,0.,true); Pawn->AddFolk(EFigure::Kids,4+A.colour,A.x+1.,A.y+.6,3.53,-70.,0.,true); }
    Pawn->AddFolk(EFigure::Angler,8,J::JettyX0+4.,J::JettyY(1)+1.8,Z+.02,90.,0.,true);
    Random=Kept;
}
