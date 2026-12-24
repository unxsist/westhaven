// Regenboogbaai, the fishing hamlet (IslandRegenboog.h says what stands where): the boardwalk along the cliff, the quay with its coloured houses, the round deck
// with the nets, boats that rock, the harbour light with its bell, and the whale. `-RegenboogKaal`: without it, to measure what it costs.
void FIslandBuilder::Regenboog()
{
    namespace vs=island::regenboog;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("RegenboogKaal"));
    if(bBare) return;
    vs::Build(Pawn->Game);
    const auto& W=vs::Works();
    const auto Deg=[](double A) { return FMath::RadiansToDegrees(A); };
    // Nothing grows through it.
    for(const auto& J:W.jetties) for(size_t k=0;k<J.line.size();k+=3) Mark(J.line[k].x,J.line[k].y,J.half+.7,J.half+.7,0.,3);
    for(const auto& H:W.houses) { const double Ox=FMath::Cos(H.yaw),Oy=FMath::Sin(H.yaw),D=H.deep*.5; Mark(H.x-Ox*D,H.y-Oy*D,D+.5,H.wide*.5+.5,Deg(H.yaw),3); }
    Mark(vs::PleinX,vs::PleinY,9.6,9.6,0.,3); Mark(vs::StaartX,vs::StaartY,6.,6.,0.,3);
    if(bDry) return;
    FRandomStream Dice(7311);
    // ---- The boards.
    static const TCHAR* const Planks[4]={TEXT("stad/Steiger1"),TEXT("stad/Steiger2"),TEXT("stad/Steiger3"),TEXT("stad/Steiger4")};
    for(const auto& B:W.boards) if(const FStock& Item=Stock(Planks[B.look&3]); Item.Group)
        Item.Group->AddInstance(FTransform(FRotator(Deg(B.pitch),Deg(B.yaw),0.),FVector(B.x,B.y,B.z)*100.,FVector(1.,B.wide,1.)));
    if(const FStock& Item=Stock(TEXT("stad/Steigerrand")); Item.Group)
        for(const auto& R:W.rims) Item.Group->AddInstance(FTransform(FRotator(0.,Deg(R.yaw),0.),FVector(R.x,R.y,R.z)*100.,FVector(R.length*.5,1.,1.)));
    for(const auto& P:W.posts) Stad(TEXT("Steigerpaal"),P.x,P.y,P.z,Dice.FRandRange(0.,360.));
    for(const auto& L:W.lamps) {
        Stad(TEXT("Paallicht"),L.x,L.y,L.z,Deg(L.yaw));
        Lantern({L.x+.53*FMath::Cos(L.yaw),L.y+.53*FMath::Sin(L.yaw),L.z+1.92},FLinearColor(1.f,.68f,.34f),280.,.3);
    }
    // ---- The houses, with a warm light at every door.
    for(const auto& H:W.houses) {
        Stad(ANSI_TO_TCHAR(H.model),H.x,H.y,H.z,Deg(H.yaw));
        if(FVector Lamp;DoorLamp(H.model,{H.x,H.y,H.z},H.yaw,Lamp)) Lantern(Lamp,FLinearColor(1.f,.74f,.42f),240.,.2);
    }
    // ---- The round deck: racks with fish, a stall, people.
    const double X=vs::PleinX,Y=vs::PleinY,Z=vs::Deck;
    Stad(TEXT("Paalplein"),X,Y,Z,0.);
    for(int k=0;k<10;k++) if(const FStock& Item=Stock(Planks[k&3]); Item.Group) Item.Group->AddInstance(FTransform(FRotator(0.,90.,0.),FVector(X,Y-9.9+k*.23,Z-.012)*100.,FVector(1.,1.6,1.)));
    for(const vs::Thing& T:vs::Things()) {
        const FString Name=ANSI_TO_TCHAR(T.model); const double H=Deg(T.yaw);
        if(T.sort==1) Loose(*Name,Brittle::Stall,T.x,T.y,Z,H,1.,2.4);
        else if(T.sort==2) Loose(*Name,Brittle::Bollard,T.x,T.y,Z,H,.85,1.);
        else if(T.sort==3) Loose(*Name,Brittle::Bench,T.x,T.y,Z,H,.95,1.);
        else Loose(*Name,Brittle::Fence,T.x,T.y,Z,H,1.1,2.4);
    }
    Mill(X,Y,6.,6.,8,.45,EFigure::Town,Dice,Z);
    int Nth=0;
    for(int j:{1,2,0}) { const auto& L=W.jetties[size_t(j)].line; for(size_t k=20;k+46<L.size();k+=j?52:110) {
        const Waypoint &A=L[k],&B=L[k+22]; if(FMath::Abs(A.z-B.z)>.01) continue;
        const double Side=(Nth%2?.8:-.8),Yaw=FMath::Atan2(B.y-A.y,B.x-A.x),Sx=-FMath::Sin(Yaw)*Side,Sy=FMath::Cos(Yaw)*Side;
        Stroll({A.x+Sx,A.y+Sy},{B.x+Sx,B.y+Sy},Z,Nth%3==1?EFigure::Kids:EFigure::Town,Dice.RandRange(0,999),true); Nth++; } }
    // ---- The light, its bell, the boats and the whale.
    Stad(TEXT("Havenlicht"),vs::LichtX,vs::LichtY,Z,-90.);
    Lantern({vs::LichtX,vs::LichtY,Z+5.2},FLinearColor(1.f,.82f,.50f),1600.,.7);
    auto& V=Pawn->Regenboog;
    V.Bell=Solo(nullptr,TEXT("stad/Havenbel"),{vs::BelX+.01,vs::BelY,Z+2.80},-90.); if(V.Bell) V.Bell->SetCullDistance(20000.f);
    int k=0;
    for(const vs::Boat& B:vs::Boats()) { if(auto* One=Solo(nullptr,FString::Printf(TEXT("stad/%hs"),B.model),{B.x,B.y,0.},Deg(B.yaw)+90.)) { One->SetCullDistance(40000.f); V.Boats[k]=One; } if(++k>=8) break; }
    V.Tail=Solo(nullptr,TEXT("stad/Walvisstaart"),{vs::StaartX,vs::StaartY,-4.},-90.); V.Back=Solo(nullptr,TEXT("stad/Walvisrug"),{vs::StaartX,vs::StaartY,-4.},0.);
    for(auto* One:{V.Tail,V.Back}) if(One) { One->SetVisibility(false); One->SetCullDistance(40000.f); }
    UE_LOG(LogTemp,Display,TEXT("REGENBOOG %d houses, %d boards, %d posts, %d lanterns, %d boats"),int(W.houses.size()),int(W.boards.size()),int(W.posts.size()),int(W.lamps.size()),int(vs::Boats().size()));
}
