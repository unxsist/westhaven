// Koepeldorp, the white village in the wall of the Kettle (IslandKoepel.h says what stands where): nine terraces round a little harbour, white houses, blue
// domes that throw him up, the gate with the bells, two mills, the cabin and the slide. `-KoepelKaal`: without it, to measure what it costs.
void FIslandBuilder::Koepel()
{
    namespace kd=island::koepel;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("KoepelKaal"));
    if(bBare || !kd::Open) return;
    kd::Build(Pawn->Game);
    const auto Deg=[](double A) { return FMath::RadiansToDegrees(A); };
    // Nothing grows through it.
    for(double PX=kd::X-128.;PX<kd::X+30.;PX+=4.) for(double PY=kd::Y-124.;PY<kd::Y+124.;PY+=4.) if(kd::Taken(PX,PY,0.)) Mark(PX,PY,2.1,2.1,0.,3);
    if(bDry) return;
    FRandomStream Dice(7423);
    // ---- The terraces with their stairs, in pieces that lie in world directions round the middle of the harbour.
    for(int Row=0;Row<kd::Rows;Row++) {
        const int Pieces=FMath::Max(2,FMath::RoundToInt(2.*kd::Wide*(kd::First+kd::Deep*(Row+1))/26.));
        for(int k=0;k<Pieces;k++) Stad(*FString::Printf(TEXT("Koepelrij%d%c"),Row,TEXT('a')+k),kd::X,kd::Y,0.,90.);
    }
    for(const TCHAR* Whole:{TEXT("Bovenplein"),TEXT("Cabinespoor"),TEXT("Glijgoot")}) Stad(Whole,kd::X,kd::Y,0.,90.);
    // ---- The houses, and a warm light in every second lamp beside a door.
    int Nth=0;
    for(const auto& H:kd::Houses()) {
        Stad(ANSI_TO_TCHAR(H.model),H.x,H.y,H.z,Deg(H.yaw));
        if(FVector Lamp;DoorLamp(H.model,{H.x,H.y,H.z},H.yaw,Lamp) && Nth++%2==0) Lantern(Lamp,FLinearColor(1.f,.74f,.42f),260.,.2);
    }
    Nth=0;
    for(const auto& L:kd::Lamps()) {
        Stad(TEXT("Paallicht"),L.x,L.y,L.z,Deg(L.yaw)+180.);
        if(Nth++%2==0) Lantern({L.x-.53*FMath::Cos(L.yaw),L.y-.53*FMath::Sin(L.yaw),L.z+1.92},FLinearColor(1.f,.68f,.34f),300.,.3);
    }
    for(const auto& T:kd::Things()) {
        const FString Name=ANSI_TO_TCHAR(T.model); const double H=Deg(T.yaw);
        if(T.sort==0) Loose(*Name,Brittle::Bollard,T.x,T.y,T.z,H,.85,1.5);
        else if(T.sort==1) Loose(*Name,Brittle::Bench,T.x,T.y,T.z,H,.95,.6);
        else if(T.sort==2) Loose(*Name,Brittle::Stall,T.x,T.y,T.z,H,1.,2.4);
        else Loose(*Name,Brittle::Stall,T.x,T.y,T.z,H,1.,2.4);
    }
    // ---- The hanging garden on both slopes.
    {
        static const struct { const TCHAR* Id; const TCHAR* Parts[2]; } Kinds[kd::Kinds]={
            {TEXT("bush_hibis"),{TEXT("_wood"),TEXT("_foliage")}},{TEXT("bush_azalea_a"),{TEXT("_wood"),TEXT("_foliage")}},{TEXT("bush_azalea_b"),{TEXT("_wood"),TEXT("_foliage")}},{TEXT("bush_roos_a"),{TEXT("_wood"),TEXT("_foliage")}},
            {TEXT("bush_heliconia_a"),{TEXT("_foliage"),nullptr}},{TEXT("agave_zilver_a"),{TEXT(""),nullptr}},{TEXT("bush_naupaka_a"),{TEXT("_foliage"),nullptr}},{TEXT("flowers_patch_a"),{TEXT(""),nullptr}}};
        for(const auto& P:kd::Garden()) {
            // On the land as it is drawn: out here in squares of three metres at best, and beside the steep wall those lie up to a metre above the real slope.
            double Z=1.e9;
            for(int k=0;k<4;k++) Z=FMath::Min(Z,Drawn(P.x+FMath::Cos(k*HALF_PI)*.4*P.size,P.y+FMath::Sin(k*HALF_PI)*.4*P.size));
            for(const TCHAR* Part_:Kinds[P.kind].Parts) if(Part_) if(auto* Bed=Stock(FString(TEXT("nature/"))+Kinds[P.kind].Id+Part_).Group)
                Bed->AddInstance(FTransform(FRotator(0.,Deg(P.yaw),0.),FVector(P.x,P.y,Z-.05)*100.,FVector(P.size)));
        }
    }
    // ---- The little square half way, with its well and its olive tree; the gate and the mills on the rim.
    { const Waypoint Well=kd::At(kd::Edge(4)+5.4,0.,kd::Level(4)),Tree=kd::At(kd::Edge(4)+5.6,.062,kd::Level(4)); Stad(TEXT("Put"),Well.x,Well.y,Well.z,0.); Stad(TEXT("Olijf"),Tree.x,Tree.y,Tree.z,30.); }
    const Waypoint Gate=kd::At(kd::PoortR,0.,kd::Level(kd::Rows-1)); Stad(TEXT("Klokpoort"),Gate.x,Gate.y,Gate.z,0.);
    auto& V=Pawn->Koepel;
    for(int k=0;k<2 && k<int(kd::Mills().size());k++) {
        const auto& M=kd::Mills()[size_t(k)]; Stad(TEXT("Molen"),M.x,M.y,M.z,Deg(M.yaw));
        V.Sails[k]=Solo(nullptr,TEXT("stad/Molenwiek"),{M.x+3.05*FMath::Cos(M.yaw),M.y+3.05*FMath::Sin(M.yaw),M.z+7.15},Deg(M.yaw)); if(V.Sails[k]) V.Sails[k]->SetCullDistance(120000.f);
    }
    for(int k=0;k<5;k++) { V.Bells[k]=Solo(nullptr,TEXT("stad/Dorpsbel"),{kd::Hang(k).x,kd::Hang(k).y,kd::Hang(k).z},0.); if(V.Bells[k]) V.Bells[k]->SetCullDistance(40000.f); }
    for(int k=0;k<int(kd::Domes().size()) && k<16;k++) { const auto& D=kd::Domes()[size_t(k)]; V.Domes[k]=Solo(nullptr,TEXT("stad/Koepelkap"),{D.x,D.y,D.z},0.); if(V.Domes[k]) V.Domes[k]->SetCullDistance(150000.f); }
    for(int k=0;k<int(kd::Boats().size()) && k<5;k++) { const auto& B=kd::Boats()[size_t(k)]; V.Boats[k]=Solo(nullptr,FString::Printf(TEXT("stad/%hs"),B.model),{B.x,B.y,0.},Deg(B.yaw)+90.); if(V.Boats[k]) V.Boats[k]->SetCullDistance(40000.f); }
    { const Waypoint Low=kd::At(kd::RopeLowR,kd::RopeA,kd::Level(0)); V.Cabin=Solo(nullptr,TEXT("stad/Cabine"),{Low.x,Low.y,Low.z},Deg(kd::Around(kd::RopeA))); if(V.Cabin) V.Cabin->SetCullDistance(90000.f); }
    // ---- People: on the square of the rim, on the little one, along the streets.
    { const Waypoint P=kd::At(97.,0.); Mill(P.x,P.y,6.,9.,9,.45,EFigure::Town,Dice,kd::Level(kd::Rows-1)); const Waypoint Q=kd::At(kd::Edge(4)+3.,0.); Mill(Q.x,Q.y,1.6,6.,5,.5,EFigure::Town,Dice,kd::Level(4)); const Waypoint S=kd::At(kd::Edge(0)+2.7,.12); Mill(S.x,S.y,1.4,5.,5,.4,EFigure::Town,Dice,kd::Level(0)); }
    Nth=0;
    for(int Row=1;Row<kd::Rows;Row++) for(double A:{-.78,-.12,.52}) {
        const double R=kd::Edge(Row)+(Nth%2?1.3:2.3),Turn=A+(Row%3)*.09,Half=5.5/R; const Waypoint P=kd::At(R,Turn-Half),Q=kd::At(R,Turn+Half);
        Stroll({P.x,P.y},{Q.x,Q.y},kd::Level(Row),Nth%3==1?EFigure::Kids:EFigure::Town,Dice.RandRange(0,999),true); Nth++; }
    UE_LOG(LogTemp,Display,TEXT("KOEPEL %d houses, %d domes, %d lanterns, %d things, %d plants"),int(kd::Houses().size()),int(kd::Domes().size()),int(kd::Lamps().size()),int(kd::Things().size()),int(kd::Garden().size()));
}
