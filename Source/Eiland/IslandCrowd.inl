// Everybody who is out and about: in the squares, on the quay, at the fair, on the beach,
// in the stands, and the beasts in the fields. How they behave is in IslandFolk.cpp.

// Nothing solid within `R` metres, and dry ground.
bool FIslandBuilder::Roomy(double X,double Y,double R) const
{
    if(Terrain(X,Y)<.4) return false;
    for(const Block& W:Pawn->Game.walls)
        if(W.Touches(X,Y,R)) return false;
    // Nobody stands and talks in the jets of a fountain.
    for(const auto& Spout:Pawn->Town.Spouts) for(const FVector& Foot:Spout.Feet) if(FMath::Square(Foot.X-X)+FMath::Square(Foot.Y-Y)<FMath::Square(R+.7)) return false;
    return true;
}
// Somebody who walks to and fro between two points.
void FIslandBuilder::Stroll(FVector2D From,FVector2D To,double Z,EFigure Set,int Nth,bool Deck)
{
    const FVector2D Way=To-From;
    auto& One=Pawn->Folk[Pawn->AddFolk(Set,Nth,From.X,From.Y,Z,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),Way.Size())];
    One.bDeck=Deck; One.bBack=One.Luck>.5;
}
// A crowd about its business: some walk, some stand in twos and talk, some only look.
void FIslandBuilder::Mill(double X,double Y,double HalfX,double HalfY,int Count,double Children,EFigure Set,FRandomStream& Luck,double Z)
{
    const auto Floor=[&](double Px,double Py) { return Z>-50.?Z:FMath::Max(0.,Terrain(Px,Py))+.06; };
    for(int n=0,Tries=0;n<Count && Tries<Count*12;Tries++) {
        const double Px=X+Luck.FRandRange(-HalfX,HalfX), Py=Y+Luck.FRandRange(-HalfY,HalfY), Heading=Luck.FRandRange(0.,360.), Dice=Luck.FRand();
        if(!Roomy(Px,Py,.9)) continue;
        const int Nth=Luck.RandRange(0,999);
        const EFigure Who=Luck.FRand()<Children?EFigure::Kids:Set;
        if(Dice<.42) {
            const double A=FMath::DegreesToRadians(Heading), Reach=Luck.FRandRange(6.,16.);
            const FVector2D End(Px+FMath::Cos(A)*Reach,Py+FMath::Sin(A)*Reach);
            bool Open=FMath::Abs(End.X-X)<HalfX && FMath::Abs(End.Y-Y)<HalfY;
            for(int k=1;k<=4 && Open;k++) Open=Roomy(Px+FMath::Cos(A)*Reach*k/4.,Py+FMath::Sin(A)*Reach*k/4.,.8);
            if(!Open) continue;
            Stroll({Px,Py},End,Floor(Px,Py),Who,Nth); Pawn->Folk.Last().ZEnd=Floor(End.X,End.Y); n++;
        } else if(Dice<.78) {
            const double A=FMath::DegreesToRadians(Heading), C=FMath::Cos(A)*.62, S=FMath::Sin(A)*.62;
            Pawn->AddFolk(Who,Nth,Px-C,Py-S,Floor(Px,Py),Heading,0.,true); Pawn->AddFolk(Set,Nth+7,Px+C,Py+S,Floor(Px,Py),Heading+180.,0.,true);
            n+=2;
        } else { Pawn->AddFolk(Who,Nth,Px,Py,Floor(Px,Py),Heading); n++; }
    }
}

// Where the people of the towns can sit, buy and look (IslandBurgers.h): told while the streets are furnished.
void FIslandBuilder::BurgerSeat(const TCHAR* Name,double X,double Y,double Z,double Heading)
{
    using B=Burgers; auto& Spots=Pawn->Burg.Live.offered;
    if(!island::wijk::Planned(X,Y)) return;
    const double Yaw=FMath::DegreesToRadians(Heading),C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
    // `U` to the right of whoever looks at it, `V` out of its front: the axes of the model.
    const auto Add=[&](B::Sort Sort,double U,double V,double Turn,int Id=0,int Table=-1) { Spots.push_back({Sort,X+S*U+C*V,Y-C*U+S*V,Z,Turn,Id,1.,Table}); };
    if(!FCString::Strncmp(Name,TEXT("Terras"),6)) {
        // Two tables with four chairs each (terras in Tools/stad/straat.py).
        static const double At[]={.2,HALF_PI+.3,PI-.1,PI*1.5+.2};
        for(double T:{-1.6,1.6}) { const int Table=int(Spots.size()); for(int k=0;k<4;k++) { const double U=T+.76*FMath::Cos(At[k]),V=.76*FMath::Sin(At[k]),Lu=-FMath::Cos(At[k]),Lv=-FMath::Sin(At[k]); Add(B::Sort::Chair,U,V,FMath::Atan2(-C*Lu+S*Lv,S*Lu+C*Lv),k,Table); } }
    }
    else if(!FCString::Strcmp(Name,TEXT("Bank"))) Add(B::Sort::Bench,0.,0.,Yaw);
    else if(!FCString::Strncmp(Name,TEXT("Kraam"),5)) for(double E:{-.8,.8}) Add(B::Sort::Stall,E,1.6,Yaw+PI);
    else if(!FCString::Strcmp(Name,TEXT("Kiosk"))) Add(B::Sort::Stall,0.,2.1,Yaw+PI);
}
// The front of a house: its door, and the shop windows beside it.
void FIslandBuilder::BurgerDoor(double X,double Y,double Z,double Heading,int Id,double Wide)
{
    using B=Burgers; auto& Spots=Pawn->Burg.Live.offered; const auto& F=burgerfront::Of(Id);
    const double Yaw=FMath::DegreesToRadians(Heading),C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
    Spots.push_back({Id>16?B::Sort::Home:B::Sort::Shop,X+S*F.X*Wide,Y-C*F.X*Wide,Z+F.Up,Yaw,Id,Wide,-1});
    if(Id<17) for(double G:F.Glass) Spots.push_back({B::Sort::Window,X+S*G*Wide+C*1.15,Y-C*G*Wide+S*1.15,Z,Yaw+PI,Id,1.,-1});
}
// The doors that open for them: a dark hall, and a door that swings. Six are enough, each goes to whichever door is open.
void FIslandBuilder::BurgerLeaves()
{
    for(int n=0;n<6;n++) {
        AIslandPilot::FBurgLeaf L; L.Hole=Moving(nullptr,Box,0x2a180c+n,{0.,0.,-60.},{.02,1.,1.},FRotator::ZeroRotator,false); L.Wing=Moving(nullptr,Box,0x5a3a20+n,{0.,0.,-60.},{.04,1.,1.}); L.Panel=Moving(nullptr,Box,0x6a4a30+n,{0.,0.,-60.},{.05,1.,1.});
        for(auto* Part_:{L.Hole.Get(),L.Wing.Get(),L.Panel.Get()}) { Part_->SetVisibility(false); Part_->SetCullDistance(9000.f); Part_->SetAffectDynamicIndirectLighting(false); }
        Pawn->Burg.Leaves.Add(L);
    }
}

void FIslandBuilder::People()
{
    FRandomStream Luck(60606);
    const double Z=Ground;
    const auto Height=[](double X,double Y) { return FMath::Max(0.,Terrain(X,Y)); };
    // The old town: the market, the streets, the playground and the park.
    Mill(TownX+4.,TownY,40.,26.,34,.25,EFigure::Town,Luck,Z+.1);
    for(int i=0;i<10;i++) Pawn->AddFolk(EFigure::Town,i*3,TownX+4.+(i%5)*7.,TownY+(i<5?-9.:8.),Z+.1,i<5?90.:-90.);
    for(double S:{-1.,1.}) {
        for(int i=0;i<3;i++) Stroll({TownX+S*60.,TownY+3.4-i*3.3},{TownX+S*108.,TownY+3.4-i*3.3},Z+.1,i==2?EFigure::Kids:EFigure::Town,i*5+int(S)+1);
        for(int i=0;i<4;i++) Stroll({TownX-100.+i*50.,TownY+(S>0.?101.2:-97.4)},{TownX-62.+i*50.,TownY+(S>0.?101.2:-97.4)},Z+.1,EFigure::Town,i*7+int(S)+2);
    }
    for(int i=0;i<5;i++) Pawn->AddFolk(EFigure::Kids,i,TownX+62.+FMath::Cos(i*1.26)*5.4,TownY+90.+FMath::Sin(i*1.26)*5.4,Z+.06,i*72.+180.,0.,i%2==0);
    for(int i=0;i<8;i+=2) Pawn->AddFolk(EFigure::Seated,i/2,TownX+74.+FMath::Cos(i*.785)*15.,TownY-66.+FMath::Sin(i*.785)*13.,Z+.1,i*45.,0.,true);
    Pawn->AddFolk(EFigure::Dog,0,TownX+60.,TownY-76.,Z+.08,20.,22.); for(int i=0;i<4;i++) Pawn->AddFolk(EFigure::Hen,i,TownX-84.+i*1.4,TownY-67.+(i%2)*1.6,Z+.05,i*90.,2.,true);
    // The port: its men are in IslandWerfKade.inl; here only who fishes.
    Pawn->AddFolk(EFigure::Angler,0,PortEdge+2.,PortY-178.,Z+.09,180.,0.,true); Pawn->AddFolk(EFigure::Angler,0,PortEdge+2.,PortY+186.,Z+.09,180.,0.,true);
    // The frontier town: boots on the boardwalks, horses at the rail.
    DorpVolk();                                  // whoever works and lives there, in the winter village and on the summit too (IslandDorpPlek.inl)
    Mill(WestX,WestY+2.,84.,8.,14,.0,EFigure::West,Luck,WestHigh+.1);
    for(int i=0;i<7;i++) Pawn->AddFolk(EFigure::Horse,i,WestX-70.+i*24.,WestY+2.+(i%2?10.4:-10.4),WestHigh+.09,i%2?90.:-90.,0.,i%3==0);
    Pawn->AddFolk(EFigure::Dog,0,WestX-30.,WestY-2.,WestHigh+.09,4.,30.); for(int i=0;i<5;i++) Pawn->AddFolk(EFigure::Hen,i,WestX+80.+i*1.6,WestY+25.+(i%2)*2.,WestHigh+.03,i*71.,2.,true);
    // The winter village: round the tree, at the stalls and out on the ice.
    Mill(WinterX-8.,WinterY-4.,34.,28.,26,.4,EFigure::Town,Luck,WinterHigh+.05);
    for(int i=0;i<10;i++) {
        const double A=i*.63, R=14.+(i%4)*8.;
        Stroll({PondX+FMath::Cos(A)*R,PondY+FMath::Sin(A)*R},{PondX+FMath::Cos(A+2.4)*R,PondY+FMath::Sin(A+2.4)*R},WinterHigh+.07,i%3?EFigure::Kids:EFigure::Town,i);
    }
    // The rocket base: a full stand, and crew by the hangar.
    for(int Row=0;Row<6;Row++) for(int i=0;i<9;i++) {
        if((Row*5+i*3)%7==0) continue;
        Pawn->Folk[Pawn->AddFolk((Row+i)%4==0?EFigure::Kids:EFigure::Town,Row*11+i*5,RocketX-222.4-Row*1.6,RocketY-54.+i*4.7+(Row%2)*1.4,Z+.45*(Row+1)+.02,0.,0.,(Row+i)%5==0)].bDeck=true;
    }
    Mill(RocketX-170.,RocketY+4.,34.,22.,14,.4,EFigure::Town,Luck); Mill(RocketX-150.,RocketY+34.,30.,8.,6,0.,EFigure::Crew,Luck);
    // The fair, the stunt park, the beach, the circuit, the castle and the building yard's gate.
    ParkPeople(); SpeelweiPeople();
    for(int Town=0;Town<island::wijk::Towns();Town++) { Enter(Town); TownPeople(); }
    Mill(BeachX-42.,BeachY-18.,26.,16.,12,.5,EFigure::Town,Luck); Mill(BeachX+12.,BeachY+28.,18.,16.,12,.6,EFigure::Town,Luck); Mill(BeachX+58.,BeachY+82.,14.,18.,8,.5,EFigure::Town,Luck);      // over the sand, along the bay
    for(int i=0;i<2;i++) Pawn->AddFolk(EFigure::Dog,0,BeachX-34.+i*46.,BeachY-20.+i*42.,Height(BeachX-34.+i*46.,BeachY-20.+i*42.)+.04,90.,26.);
    Mill(CircuitX-60.,CircuitY+40.,60.,18.,30,.3,EFigure::Town,Luck); Mill(CircuitX-10.,CircuitY+72.,40.,8.,8,0.,EFigure::Crew,Luck);
    Mill(CastleX,CastleY,30.,30.,16,.4,EFigure::West,Luck);
    Mill(SummitX+6.,SummitY-32.,24.,7.,6,.3,EFigure::Town,Luck); Mill(SummitX-2.,SummitY+30.,20.,6.,5,.4,EFigure::Travel,Luck);
    for(int i=0;i<16;i++) { const double X=at::PX(-1400.+i*41.),Y=at::PY(116.5); if(Roomy(X,Y,.8)) Pawn->AddFolk(i%2?EFigure::Kids:EFigure::Town,i*3,X,Y,Height(X,Y)+.05,-90.,0.,i%3==0); }
    for(int i=0;i<5;i++) Pawn->AddFolk(EFigure::Crew,i,BoomX-8.+i*4.,BoomY-118.,Z+.04,90.,0.,i%2==0);
    // Travellers at the airport, gardeners and dogs in between, and ducks on the water.
    for(int i=0;i<10;i++) { const double X=at::VX(-292.+i*9.), Y=at::VY(-40.); if(Roomy(X,Y,.8)) Stroll({X,Y},{X+12.,Y},Height(X,Y)+.06,EFigure::Travel,i); }
    for(const Lake& L:Lakes) for(int i=0;i<22;i++) {
        const double A=i*.61, X=L.x+FMath::Cos(A)*L.rx*(.86-.05*(i%3)), Y=L.y+FMath::Sin(A)*L.ry*(.84-.05*(i%3));
        if(Terrain(X,Y)<-.6) Pawn->Folk[Pawn->AddFolk(EFigure::Duck,0,X,Y,.02,i*47.,9.,true)].bDeck=true;
    }
    // Herds in the meadows along the roads.
    struct FHerd { double X,Y; EFigure Who,Lies; int Count; };                    // which and where: Herds::Fields, IslandHerd.cpp
    std::vector<FHerd> Herds; for(const auto& F:island::Herds::Fields()) { const bool bCow=F.kind==island::Herds::Kind::Cow,bSheep=F.kind==island::Herds::Kind::Sheep;
        Herds.push_back({F.x,F.y,bCow?EFigure::Cow:bSheep?EFigure::Sheep:EFigure::Horse,bCow?EFigure::LyingCow:bSheep?EFigure::LyingSheep:EFigure::Horse,F.count}); }
    int Beasts=0;
    for(const FHerd& Herd:Herds) for(int i=0,Tries=0;i<Herd.Count && Tries<60;Tries++) {
        // Sheep stand together, cows a little further apart; wider where the first places are taken.
        const double Wide=(Herd.Who==EFigure::Sheep?13.:Herd.Who==EFigure::Cow?22.:26.)+Tries*.6;
        const double X=Herd.X+Luck.FRandRange(-Wide,Wide), Y=Herd.Y+Luck.FRandRange(-Wide,Wide), Turn=Luck.FRandRange(0.,360.), H=Terrain(X,Y);
        const double Ex=X+FMath::Cos(FMath::DegreesToRadians(Turn))*8., Ey=Y+FMath::Sin(FMath::DegreesToRadians(Turn))*8.;
        if(H<2. || GroundUsed(X,Y) || GroundUsed(Ex,Ey) || FMath::Abs(Terrain(Ex,Ey)-H)>2.2 || !Roomy(X,Y,1.5)) continue;
        const bool Lies=i%4==3 && Herd.Lies!=Herd.Who;
        auto& One=Pawn->Folk[Pawn->AddFolk(Lies?Herd.Lies:Herd.Who,i,X,Y,H,Turn,Lies || i%3==0?0.:8.,true)];
        One.ZEnd=Lies || i%3==0?H:Terrain(Ex,Ey);
        i++; Beasts++;
    }
    // The shopping streets of the village: north of the square nobody walked at all. Some go up and down there, others stand before the windows.
    for(int i=0;i<4;i++) {
        const double X=TownX-3.9+i*2.6,North=TownY-(i%2?95.:88.),South=TownY-(i%2?44.:52.); bool Open=true;
        for(double Y=North;Y<=South && Open;Y+=2.) Open=Roomy(X,Y,.6);
        if(Open) Stroll({X,North},{X,South},Z+.1,i==2?EFigure::Kids:EFigure::Town,i*11+3);
    }
    struct FShopper { double X,Y,Heading; bool bTwo; };
    static const FShopper Shoppers[]={{-5.8,-89.4,180.,true},{-5.8,-75.,180.,false},{-5.8,-67.8,180.,true},{5.8,-82.2,0.,false},{5.8,-75.,0.,true},{5.8,-60.6,0.,true},
        {-73.5,-5.8,-90.,true},{-96.5,-5.8,-90.,false},{-81.2,5.8,90.,true},{-104.2,5.8,90.,false},{73.5,-5.8,-90.,false},{88.8,-5.8,-90.,true},{66.,5.8,90.,true},{96.5,5.8,90.,false}};
    for(int i=0;i<int(UE_ARRAY_COUNT(Shoppers));i++) {
        const FShopper& S=Shoppers[i]; const bool bNorth=FMath::Abs(S.X)<10.;                // along the front: north and south in the one street, east and west in the other
        for(double Aside:{0.,1.1,-1.1}) {
            const double X=TownX+S.X+(bNorth?0.:Aside),Y=TownY+S.Y+(bNorth?Aside:0.),Dx=bNorth?0.:.42,Dy=bNorth?.42:0.;
            if(!Roomy(X-Dx,Y-Dy,.5) || !Roomy(X+Dx,Y+Dy,.5)) continue;
            Pawn->AddFolk(i%3==1?EFigure::Kids:EFigure::Town,i*13+5,X-Dx,Y-Dy,Z+.1,S.Heading); if(S.bTwo) Pawn->AddFolk(EFigure::Town,i*13+9,X+Dx,Y+Dy,Z+.1,S.Heading);
            break;
        }
    }
    Company(); Artists(); Outdoors();
    BurgerLeaves(); Pawn->HouseBurgers(); Pawn->HouseHall();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_PEOPLE %d, %d of them in the meadows"),Pawn->Folk.Num(),Beasts);
}
