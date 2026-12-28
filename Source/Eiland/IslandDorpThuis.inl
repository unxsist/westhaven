// The village at home, part of FIslandBuilder::Village (IslandWorld.cpp): which house stands where along its lanes. Along: metres from the beginning of the road; Side: which hand.
const auto Homestead=[&]() {
    struct FPlot { const char* Way; double Along; int Side; const TCHAR* Lot; };
    // The west end of the play street stays an open meadow, as the middle of the valley always was: whoever drew his own roads there finds them on free land.
    static const FPlot Plots[]={
        {"tuinlaan",36.,1,TEXT("building/house_2005_town_a")},{"tuinlaan",104.,1,TEXT("building/library_1905_a")},{"tuinlaan",40.,-1,TEXT("building/pub_1935_roadhouse_a")},{"tuinlaan",84.,-1,TEXT("building/house_2005_town_a")},
        {"brink",62.,1,TEXT("building/post_1905_a")},{"brink",100.,1,TEXT("building/shop_1890_corner_a")},{"brink",134.,1,TEXT("building/house_2005_town_a")},{"brink",174.,1,TEXT("building/bank_1890_a")},{"brink",172.,-1,TEXT("building/garage_1930_a")},
        {"havenwest",52.,-1,TEXT("building/cinema_1935_a")},{"havenwest",88.,-1,TEXT("building/shop_1890_corner_a")},{"havenwest",212.,-1,TEXT("building/house_2005_town_a")},{"havenwest",248.,-1,TEXT("building/flats_2000_row_a")},
        {"havenwest",284.,-1,TEXT("building/pub_1935_roadhouse_a")},{"havenwest",262.,1,TEXT("building/post_1905_a")},
        {"speelstraat",258.,1,TEXT("building/house_2005_town_a")},{"speelstraat",296.,1,TEXT("building/shop_1890_corner_a")},
        {"kust",56.,1,TEXT("building/building_2050_market_a")},{"kust",92.,1,TEXT("building/house_2005_town_a")},{"kust",66.,-1,TEXT("building/shop_1890_corner_a")},{"kust",104.,-1,TEXT("building/library_1905_a")}};
    TArray<FVector> Stands_; int Nth=0;
    for(const FPlot& P:Plots) {
        const island::CountryRoad& Way=island::RoadOf(P.Way); double Yaw=0.; const auto At=island::RoadAt(Way,P.Along,&Yaw);
        const FVector2D Off(-FMath::Sin(Yaw)*P.Side,FMath::Cos(Yaw)*P.Side); const FVector2D Size=Footprint(P.Lot); const double Deep=FMath::Clamp(Size.Y,8.,24.),Wide=FMath::Clamp(Size.X,8.,30.);
        const FVector2D Mid=FVector2D(At.x,At.y)+Off*(Way.half+8.+Deep*.5),Front=Mid-Off*(Deep*.5+1.); const double Heading=FMath::RadiansToDegrees(FMath::Atan2(-Off.Y,-Off.X)),Z=Terrain(Front.X,Front.Y)+.12;
        // A floor of stone under it, deep enough where the ground falls away behind.
        Put(Box,0x93918a,{Mid.X,Mid.Y,Z-.72},{Deep+5.,Wide+3.,1.5},FRotator(0.,Heading,0.)); Bar(Mid.X,Mid.Y,Deep*.5+2.5,Wide*.5+1.5,FMath::DegreesToRadians(Heading),Z+.03);
        Centre(P.Lot,Mid.X,Mid.Y,Z+.05,Heading);
        if(Nth%2==0) { const FVector2D Kerb=FVector2D(At.x,At.y)+Off*(Way.half+1.6)+FVector2D(FMath::Cos(Yaw),FMath::Sin(Yaw))*(Wide*.5+4.); StreetLight(Kerb.X,Kerb.Y,Heading,3); }
        Stands_.Add({Mid.X,Mid.Y,FMath::Max(Deep,Wide)*.5+3.}); Nth++;
    }
    return Stands_;
};
