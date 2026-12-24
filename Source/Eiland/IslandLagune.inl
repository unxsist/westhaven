// The village on piles in the lagoon (IslandLagune.h says what stands where): jetties of loose boards that wind over the water, gevel's houses on legs beside
// them, a round deck where the village comes together, and the diving tower with its jury. `-LaguneKaal`: without it, to measure what it costs.
void FIslandBuilder::Lagune()
{
    namespace lg=island::lagune;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("LaguneKaal"));
    if(bBare) return;
    lg::Build(Pawn->Game);
    for(const lg::House& H:lg::Houses()) Gevel(H.model,{H.x,H.y},H.yaw,H.z,H.hue);
    // Nothing grows through it: no weed, no palm, no coral that sticks out between the boards.
    for(const lg::Jetty& J:lg::Jetties()) for(size_t k=0;k<J.line.size();k+=3) Mark(J.line[k].x,J.line[k].y,2.2,2.2,0.,3);
    for(const lg::House& H:lg::Houses()) { const double Ox=FMath::Cos(H.yaw),Oy=FMath::Sin(H.yaw); Mark(H.x-Ox*5.6,H.y-Oy*5.6,6.,6.2,FMath::RadiansToDegrees(H.yaw),3); }
    Mark(lg::PlazaX,lg::PlazaY,9.6,9.6,0.,3); Mark(lg::TowerX,lg::TowerY+8.,10.,16.,0.,3);
    if(bDry) return;
    const auto Deg=[](double A) { return FMath::RadiansToDegrees(A); };
    FRandomStream Dice(5150);
    // ---- The jetties.
    static const TCHAR* const Planks[4]={TEXT("stad/Steiger1"),TEXT("stad/Steiger2"),TEXT("stad/Steiger3"),TEXT("stad/Steiger4")};
    for(const lg::Board& B:lg::Boards()) {
        const FStock& Item=Stock(Planks[B.look&3]); if(!Item.Group) continue;
        Item.Group->AddInstance(FTransform(FRotator(Deg(B.pitch),Deg(B.yaw),0.),FVector(B.x,B.y,B.z)*100.));
    }
    if(const FStock& Item=Stock(TEXT("stad/Steigerrand")); Item.Group)
        for(const lg::Rim& R:lg::Rims()) Item.Group->AddInstance(FTransform(FRotator(0.,Deg(R.yaw),0.),FVector(R.x,R.y,R.z)*100.,FVector(R.length*.5,1.,1.)));
    for(const lg::Post& P:lg::Posts()) Stad(TEXT("Steigerpaal"),P.x,P.y,P.z,Dice.FRandRange(0.,360.));
    for(const lg::Lamp& L:lg::Lamps()) {
        Stad(TEXT("Paallicht"),L.x,L.y,L.z,Deg(L.yaw));
        Lantern({L.x+.53*FMath::Cos(L.yaw),L.y+.53*FMath::Sin(L.yaw),L.z+1.92},FLinearColor(1.f,.68f,.34f),280.,.3);
    }
    // ---- The round deck: a market of the sea, flowers, lanterns on four piles of its rim, and people.
    const double X=lg::PlazaX,Y=lg::PlazaY,Z=lg::Deck;
    Stad(TEXT("Paalplein"),X,Y,Z,0.);
    for(int k=0;k<3;k++) {
        const double A=PI*.25+k*PI*.5; const FVector2D P(X+FMath::Cos(A)*6.3,Y+FMath::Sin(A)*6.3);
        Loose(*FString::Printf(TEXT("Kraam%d"),k+1),Brittle::Stall,P.X,P.Y,Z,Deg(A)+180.,1.,2.4);
    }
    { const double A=-PI*.25; for(double E:{-.32,0.,.32}) Loose(TEXT("Bloemkuip"),Brittle::Bollard,X+FMath::Cos(A+E)*7.1,Y+FMath::Sin(A+E)*7.1,Z,Deg(A)+180.,.85,1.); }
    Mill(X,Y,6.4,6.4,9,.45,EFigure::Town,Dice,Z);
    // Who lives here walks to and fro over the jetties, in the middle of a straight piece.
    int Nth=0;
    for(int j:{1,2}) { const auto& L=lg::Jetties()[size_t(j)].line; for(size_t k=16;k+44<L.size();k+=38) {
        const Waypoint &A=L[k],&B=L[k+24]; const double Side=Nth%2?.5:-.5,Yaw=FMath::Atan2(B.y-A.y,B.x-A.x),Sx=-FMath::Sin(Yaw)*Side,Sy=FMath::Cos(Yaw)*Side;
        Stroll({A.x+Sx,A.y+Sy},{B.x+Sx,B.y+Sy},Z,Nth%3==1?EFigure::Kids:EFigure::Town,Dice.RandRange(0,999),true); Nth++; } }
    // ---- The tower, and the three who judge.
    Stad(TEXT("Duiktoren"),lg::TowerX,lg::TowerY,Z,-90.);
    // Its lamps are the yellow balls on the masts: two beside the boards, over the water he dives into, and one at the very top.
    for(double S:{-1.,1.}) Lantern({lg::TowerX+S*3.25,lg::TowerY+4.35,Z+4.18},FLinearColor(1.f,.90f,.70f),800.,.34);
    Lantern({lg::TowerX+3.25,lg::TowerY-5.05,Z+8.68},FLinearColor(1.f,.90f,.70f),700.,.34);
    auto& Life=Pawn->Lagune; int k=0;
    for(const lg::Judge& J:lg::Judges()) {
        Stad(TEXT("Steigerpaal"),J.x,J.y,J.z-.81,37.*k);
        Life.Bird[k]=Solo(nullptr,TEXT("stad/Pelikaan"),{J.x,J.y,J.z},Deg(J.yaw)+90.); if(Life.Bird[k]) Life.Bird[k]->SetCullDistance(22000.f);
        for(int n=0;n<5;n++) if(auto* Card=Solo(nullptr,FString::Printf(TEXT("stad/Keurkaart%d"),n+6),{J.x,J.y,J.z+.3},Deg(J.yaw)+90.)) { Card->SetVisibility(false); Card->SetCullDistance(12000.f); Card->SetCastShadow(true); Life.Card[k][n]=Card; }
        k++;
    }
    UE_LOG(LogTemp,Display,TEXT("LAGUNE %d houses, %d boards, %d posts, %d lanterns"),int(lg::Houses().size()),int(lg::Boards().size()),int(lg::Posts().size()),int(lg::Lamps().size()));
}
