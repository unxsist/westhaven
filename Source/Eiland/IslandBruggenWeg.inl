// What stands along the country roads: guard rails that belong to the land, cat posts with eyes that shine, arrows in the bends, signposts with a
// figure on top. The places are those of IslandWegen.inl and Signs(); here only the looks. As long as a model is missing they say false and the old one is drawn.
bool FIslandBuilder::Wegding_(const TCHAR* Name,const FVector& At,double Yaw,double Scale,float Far,int Kind,double Pitch,double Long)
{
    auto*& Many=Wegrijen.FindOrAdd(Name); if(!Many) { Many=KitRow(TEXT("Bruggen"),Name,Far); if(!Many) return false; }
    const int I=Many->AddInstance(FTransform(FRotator(Pitch,Yaw,0.),At*100.,FVector(Scale*Long,Scale,Scale)));
    if(Kind>=0) Pawn->Breakable(Many,I,Brittle(Kind));
    return true;
}
// A post is a cat that looks at whoever comes. Its colour changes along the road.
bool FIslandBuilder::Kat_(double X,double Y,double Z,double Yaw,int Nth)
{
    static const TCHAR* const Cats[]={TEXT("KatRood"),TEXT("KatGrijs"),TEXT("KatRood"),TEXT("KatZwart")}; return Wegding_(Cats[Nth&3],{X,Y,Z-.02},Yaw,1.18,190.f,int(Brittle::Bollard));
}
// One piece of rail: stone in the mountains and by the volcano, logs in the woods and by the sea, logs under snow, steel elsewhere.
bool FIslandBuilder::Rail_(const FVector& A,const FVector& B,bool Wood)
{
    using shape::Biome; const FVector D=B-A,M=(A+B)*.5; const double Flat=D.Size2D(); if(Flat<.3) return true;
    const Biome L=shape::CountryAt(M.X,M.Y).first; const TCHAR* Name=TEXT("RailStaal");
    if(L==Biome::Snow || L==Biome::Tundra) Name=TEXT("RailSneeuw");
    else if(Wood || L==Biome::Wood || L==Biome::Pine || L==Biome::Giants || L==Biome::Palms || L==Biome::Jungle || L==Biome::Swamp || L==Biome::Flowers) Name=TEXT("RailHout");
    else if(L==Biome::Lava || L==Biome::Heath || L==Biome::Desert || M.Z>70.) Name=TEXT("RailMuur");
    return Wegding_(Name,M,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),1.,520.f,-1,FMath::RadiansToDegrees(FMath::Atan2(D.Z,Flat)),D.Size()/4.);
}
// On the outside of a bend: the arrows point to the inside, for both directions alike. In: towards the middle of the road.
bool FIslandBuilder::Bocht_(double X,double Y,double Z,const FVector& In) { return Wegding_(TEXT("Pijlbord"),{X,Y,Z},FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X)),1.,300.f,int(Brittle::Sign)); }
// Where a road leaves: a figure of what lies at its end, and at the other end the way home.
bool FIslandBuilder::Wijzers_()
{
    struct FTo { const char* Way; const TCHAR* What; };
    static const FTo Where[]={{"ring",TEXT("WijsKoe")},{"wad",TEXT("WijsBoot")},{"pas",TEXT("WijsBerg")},{"hoog",TEXT("WijsVlok")},{"goud",TEXT("WijsGoud")},{"goud-2",TEXT("WijsGoud")},{"kust",TEXT("WijsBoot")},{"dorp",TEXT("WijsPalm")},
        {"raket",TEXT("WijsRaket")},{"race",TEXT("WijsVlag")},{"strand",TEXT("WijsBal")},{"zuid",TEXT("WijsKart")},{"kart",TEXT("WijsKart")},{"loch",TEXT("WijsDrakar")},{"reus",TEXT("WijsBoom")},{"reus-2",TEXT("WijsBoom")},
        {"zout",TEXT("WijsFlamingo")},{"zout-2",TEXT("WijsFlamingo")},{"kaap",TEXT("WijsToren")},{"vuur",TEXT("WijsVulkaan")},{"kloofpad",TEXT("WijsBrug")},{"heuvel",TEXT("WijsSchaap")}};
    const auto& All=CountryRoads();
    for(const FTo& T:Where) for(size_t N=0;N<All.size();N++) if(!FCStringAnsi::Strcmp(All[N].id,T.Way)) {
        const CountryRoad& R=All[N]; const double Long=RoadLength(R);
        for(int End=0;End<(R.rank==3 || Long<400.?1:2);End++) { bool bDone=false;
            for(double S=8.;S<46. && !bDone;S+=3.) for(double Side:{1.,-1.}) {
                double Yaw=0.; const Waypoint P=RoadAt(R,End?Long-S:S,&Yaw); if(End) Yaw+=PI; const double Off=Side*(R.half+2.2),X=P.x-FMath::Sin(Yaw)*Off,Y=P.y+FMath::Cos(Yaw)*Off,Z=Terrain(X,Y);
                bool bFree=!OnRoad(X,Y) && !RailKeep(X,Y) && Z>1. && FMath::Abs(Z-P.z)<1.6 && !RoadSpanAt(int(N),End?Long-S:S);
                if(bFree) for(const CountryRoad& O:All) if(&O!=&R) for(const Waypoint& Q:O.line) bFree&=FMath::Square(Q.x-X)+FMath::Square(Q.y-Y)>FMath::Square(O.half+4.);
                if(!bFree) continue;
                if(!Wegding_(End?TEXT("WijsHuis"):T.What,{X,Y,Z},FMath::RadiansToDegrees(Yaw),1.55,420.f,int(Brittle::Sign))) return false;
                bDone=true; break;
            }
        }
    }
    return true;
}
// The landing of an island without a bridge: a gate of driftwood with the figure of the island on it, a shelter, a small light at the end of the jetty.
// True when they stand there: then the bench and the lamp of the old one are left out.
bool FIslandBuilder::Landing_(const Haven& Bay,int Nth)
{
    const auto At=[&](double Out,double Beside,double Up) { return FVector(Bay.Along(Out,Beside),Bay.Across(Out,Beside),Up); };
    const auto Solid=[&](double Out,double Beside,double HalfOut,double HalfSide,double Low,double Top,bool Deck=false) { const FVector P=At(Out,Beside,0.); Block B{P.X,P.Y,HalfOut,HalfSide,Top,Low,Deck}; B.turn=FMath::DegreesToRadians(Bay.dir); Pawn->Game.walls.push_back(B); };
    double Low=1.e9,High=-1.e9; for(double S:{-1.95,0.,1.95}) { const FVector P=At(-4.,S,0.); const double Z=Terrain(P.X,P.Y); Low=FMath::Min(Low,Z); High=FMath::Max(High,Z); }
    const double Z=FMath::Max(1.15,High-.1); auto* Gate=KitPiece(nullptr,TEXT("Bruggen"),TEXT("LandPoort"),At(-4.,0.,Z),Bay.dir,true); if(!Gate) return false;
    for(double S:{-1.95,1.95}) Solid(-4.,S,.34,.34,Low-1.,Z+3.7);
    Solid(-4.,0.,.2,2.5,Z+3.25,Z+3.6); if(auto* Who=KitPiece(nullptr,TEXT("Bruggen"),*FString::Printf(TEXT("Eiland%d"),Nth),At(-4.,0.,Z+3.55),Bay.dir)) Who->SetRelativeScale3D(FVector(1.35));
    Lantern(At(-4.45,0.,Z+2.3),FLinearColor(1.f,.76f,.42f),420.,.3);
    // The shelter stands with its back to the land.
    double Floor=-1.e9,Under=1.e9; for(double O:{-10.,-8.2}) for(double S:{-8.2,-5.2}) { const FVector P=At(O,S,0.); const double H=Terrain(P.X,P.Y); Floor=FMath::Max(Floor,H); Under=FMath::Min(Under,H); }
    if(Under>.6 && Floor-Under<1.1) {
        KitPiece(nullptr,TEXT("Bruggen"),TEXT("Wachthuis"),At(-9.1,-6.7,Floor),Bay.dir+90.); Mark(At(-9.1,-6.7,0.).X,At(-9.1,-6.7,0.).Y,2.6,2.6,Bay.dir,3);
        Solid(-9.1,-6.7,1.,1.8,Under-1.,Floor+.06,true); Solid(-9.96,-6.7,.07,1.72,Under-1.,Floor+2.4); for(double S:{-1.66,1.66}) Solid(-9.27,-6.7+S,.7,.07,Under-1.,Floor+2.4); Solid(-9.64,-6.7,.24,1.5,Floor,Floor+.52); Solid(-9.1,-6.7,1.3,2.1,Floor+2.45,Floor+3.1);
    }
    const double Far=Bay.Long(); KitPiece(nullptr,TEXT("Bruggen"),TEXT("SteigerLicht"),At(Far-.8,-1.55,1.30),Bay.dir); Solid(Far-.8,-1.55,.32,.32,1.,3.8); Lantern(At(Far-.8,-1.55,3.4),FLinearColor(1.f,.80f,.46f),620.,.3);
    return true;
}
// A view point: flat stones, a bent wall with teak on top, half a trunk to sit on, a painted board with two holes for faces, and the brass telescope.
bool FIslandBuilder::Uitzicht_(double X,double Y,double Heading,bool Glass)
{
    constexpr double R=6.2; const double Z=Terrain(X,Y)+.16; if(!KitPiece(nullptr,TEXT("Bruggen"),TEXT("Uitzicht"),{X,Y,Z},Heading,true)) return false;
    const FVector D=FRotator(0.,Heading,0.).Vector(),S(-D.Y,D.X,0.); const auto At=[&](double Ahead,double Right,double Up=0.) { return FVector(X,Y,Z+Up)+D*Ahead+S*Right; };
    Pawn->Game.walls.push_back({X,Y,R*.72,R*.72,Z}); Mark(X,Y,R+1.,R+1.,0.,3);
    for(int i=-7;i<7;i++) { const double A=FMath::DegreesToRadians(Heading+i*15.),B=FMath::DegreesToRadians(Heading+(i+1)*15.); Fence_({X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R,Z},{X+FMath::Cos(B)*R,Y+FMath::Sin(B)*R,Z},.95,.46,-1.5); }
    for(double E:{-108.5,108.5}) { const double A=FMath::DegreesToRadians(Heading+E); Wall_({X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R,Z},Heading,.36,.36,Z+1.); }
    Wall_(At(-.2,0.),Heading,.3,1.25,Z+.475);
    static int Nth=0; const bool bWhale=(Nth++&1)==0; const double Face=Heading-90.; KitPiece(nullptr,TEXT("Bruggen"),bWhale?TEXT("BordWalvis"):TEXT("BordDraak"),At(1.7,3.1),Face,true);
    Wall_(At(1.7,3.1),Heading,.07,1.45,Z+2.17); for(double E:{-1.,1.}) Wall_(At(2.1,3.1+E),Heading,.36,.06,Z+.7);
    if(!Glass) return true;
    KitPiece(nullptr,TEXT("Bruggen"),TEXT("Kijker"),At(R-1.5,0.),Heading,true); Wall_(At(R-1.5,0.),Heading,.28,.28,Z+1.4);
    const FVector Eye=At(R-2.4,0.); Pawn->Game.spots.push_back({"telescoop",Eye.X,Eye.Y,Z,FMath::DegreesToRadians(Heading),1.5});
    return true;
}
