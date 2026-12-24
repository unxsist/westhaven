// The country: the village with its steam railway, and the farm. Built from the library's
// cottages, barns and mills, with gardens, washing on the line and beasts in the meadow.

// A picket fence with a gate in the middle, in front of a garden. `Heading` is where it looks.
void FIslandBuilder::Garden(double X,double Y,double Z,double Heading,double Deep,FRandomStream& Luck)
{
    const double A=FMath::DegreesToRadians(Heading);
    const FVector Out(FMath::Cos(A),FMath::Sin(A),0.), Along(-Out.Y,Out.X,0.), Mid(X,Y,Z);
    for(double S:{-1.,1.}) {
        const FVector At=Mid+Out*Deep+Along*S*5.1;
        Centre(TEXT("prop/prop_village_fence_picket_8m"),At.X,At.Y,Z,Heading,1.,false);
        const FVector Flank=Mid+Out*(Deep-4.)+Along*S*9.1;
        Centre(TEXT("prop/prop_village_fence_picket_8m"),Flank.X,Flank.Y,Z,Heading+90.,1.,false);
    }
    Put(Box,0xb59a6a,Mid+Out*Deep*.5+FVector(0.,0.,.02),{Deep,1.5,.05},FRotator(0.,Heading,0.));
    for(int i=0;i<9;i++) {
        const FVector At=Mid+Out*Luck.FRandRange(1.,Deep-.8)+Along*(i%2?1.:-1.)*Luck.FRandRange(1.8,8.);
        Stock(Luck.FRand()<.5?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group->AddInstance(FTransform(FRotator(0.,i*61.,0.),At*100.,FVector(Luck.FRandRange(.8,1.3))));
    }
}

// ---- The sunny village: a square with a fountain and a market between old shops, a church,
// cottages with gardens, and a steam train that calls at the station all day.
void FIslandBuilder::SunVillage()
{
    auto& G=Pawn->Game;
    FRandomStream Luck(2040);
    const double X=VillageX,Y=VillageY,Z=Ground;
    bPlanting=true;
    DorpZon(Luck);                     // the village itself: IslandDorpPlek.inl; here lie its rails
    bPlanting=true;
    // The railway: an oval round the village, with a crossing where the lane comes in.
    DorpStuk(TEXT("Zonnespoor"),{X,Y,Z},0.,0.f);
    const double Cross=FMath::Asin(32./RailY), Cx=X-FMath::Cos(Cross)*RailX;
    Put(Box,0x6b4423,{Cx,Y+32.,Z+.16},{3.4,7.4,.16});
    for(double S:{-1.,1.}) {
        Centre(TEXT("prop/prop_rail_crossing_barrier_1965"),Cx+S*4.,Y+32.+S*5.,Z,S>0.?0.:180.,1.,false);
        Lantern({Cx+S*4.,Y+32.+S*5.,Z+2.8},FLinearColor(1.f,.15f,.08f),60.,.3);
    }
    // Where the way to the hills in the east crosses the rails.
    { const double At=FMath::Asin(9./RailY),Ex=X+FMath::Cos(At)*RailX; Put(Box,0x6b4423,{Ex,Y+9.,Z+.16},{3.4,4.6,.16}); }
    // The train itself: a green engine with its rods, and three coaches. IslandLive.cpp drives it.
    const auto Hang=[&](USceneComponent* Body,const TCHAR* Name,double Ahead,double Side,double Up) {
        // The library's own axes: front to +Y. The whole body is turned a quarter, so that is ahead.
        auto* Item=Solo(Body,FString(TEXT("rolling/"))+Name,FVector::ZeroVector,90.);
        if(Item) Item->SetRelativeLocation(FVector(Side,Ahead,Up)*100.);
        return Item;
    };
    for(int i=0;i<4;i++) {
        auto* Coach=Part<USceneComponent>();
        auto* Body=Part<USceneComponent>(Coach);
        Body->SetRelativeRotation(FRotator(0.,-90.,0.));
        Pawn->Wagons.Add(Coach);
        const auto Axle=[&](const TCHAR* Name,double Ahead,double Radius) {
            auto* Pin=Part<USceneComponent>(Body); Pin->SetRelativeLocation(FVector(0.,Ahead,Radius)*100.);       // it turns round this, however the wheels hang in it
            if(Hang(Pin,Name,0.,0.,0.)) Pawn->Axles.Add({Pin,Radius});
        };
        if(i==0) {
            Hang(Body,TEXT("loco_mixed_1906_a"),0.,0.,0.); Hang(Body,TEXT("loco_mixed_1906_a_lead_truck"),3.9,0.,0.);
            for(double Ahead:{1.75,-.35,-2.45}) Axle(TEXT("loco_mixed_1906_a_driver"),Ahead,.915);
            for(double Ahead:{4.95,2.85}) Axle(TEXT("loco_mixed_1906_a_lead_wheelset"),Ahead,.48);
            for(int k=0;k<2;k++) {
                const FString End=k?TEXT("_right"):TEXT("_left");
                Pawn->Rods.Add({Hang(Body,*(TEXT("loco_mixed_1906_a_coupling_rod")+End),1.75,k?.905:-.905,.585),
                                Hang(Body,*(TEXT("loco_mixed_1906_a_crosshead")+End),2.6,k?1.05:-1.05,.915),
                                Hang(Body,*(TEXT("loco_mixed_1906_a_connecting_rod")+End),2.6,k?1.05:-1.05,.915),k?PI*.5:0.,k?1.:-1.});
            }
        } else {
            if(i<3) Hang(Body,TEXT("coach_saloon_1905_a"),0.,0.,0.);
            else if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Island/Dorp/SM_DorpZomerwagen.SM_DorpZomerwagen"))) { auto* Open=Part<UStaticMeshComponent>(Coach); Open->SetStaticMesh(Mesh); Open->SetCollisionEnabled(ECollisionEnabled::NoCollision); }       // the open summer carriage he can ride in
            for(double E:{4.2,-4.2}) {
                Hang(Body,TEXT("coach_a_bogie"),E,0.,0.);
                for(double W:{1.2,-1.2}) Axle(TEXT("coach_a_wheelset"),E+W,.525);
            }
        }
    }
    G.AddPickup(Item::Star,X-16.,Y-99.6,Z+2.6); G.AddPickup(Item::Star,X+42.,Y+66.,Z+1.4); G.AddPickup(Item::Star,X+61.6,Y+27.,Z+1.4); G.AddPickup(Item::Star,X,Y,Z+38.);     // these four after that ring, as there were: the save counts them
    bPlanting=false;
}

// ---- The farm: fields of tulips, three real windmills, a yard with a barn, and a meadow
// full of cows, sheep and horses behind a fence that gives way.
void FIslandBuilder::Farm()
{
    auto& G=Pawn->Game;
    FRandomStream Luck(1150);
    const double X=FarmX,Y=FarmY,Z=Ground;
    bPlanting=true;
    // The rows of tulips, the corn and the sunflowers are planted by Crops() (IslandGrowth.inl), when the ground is there.
    Mark(X-118.,Y+18.+6.5*8.4,95.,59.,0.,3);
    Pawn->Growth.Fields={FBox2D(FVector2D(X-214.,Y+13.6),FVector2D(X-22.,Y+131.6)),FBox2D(FVector2D(X-207.,Y-82.),FVector2D(X-113.,Y-12.)),FBox2D(FVector2D(X-99.,Y-84.),FVector2D(X-7.,Y-14.))};
    // Real mills, half as large again so they still stand out from the air.
    for(int i=0;i<3;i++) {
        const double Mx=X-170.+i*170., My=Y-104.-(i==1?26.:0.), Turn=62.+i*14.;
        Place(TEXT("building/windmill_tower_a"),{Mx,My,Z},Turn,1.5);
        auto* Mount=Part<USceneComponent>();
        const FVector2D Front(FMath::Cos(FMath::DegreesToRadians(Turn)),FMath::Sin(FMath::DegreesToRadians(Turn)));
        Mount->SetRelativeLocationAndRotation(Point(Mx+Front.X*3.25*1.5,My+Front.Y*3.25*1.5,Z+14.55*1.5),FRotator(0.,Turn,0.));
        auto* Hub=Part<USceneComponent>(Mount);
        Pawn->Windmills.Add(Hub);
        Solo(Hub,TEXT("building/windmill_tower_a_sails"),FVector::ZeroVector,0.,1.5);
        Garden(Mx+Front.X*9.,My+Front.Y*9.,Z,Turn,7.,Luck);
        Centre(TEXT("prop/prop_life_sacks"),Mx-6.,My+9.,Z,30.,1.2,false);
    }
    // The yard: a farmhouse under thatch, the hay barn, the cow stable, silos, the pen of the piglets, the henhouse and the mill with its swings (Tools/dorp, IslandDorpPlek.inl).
    DorpBoer();
    Garden(X-2.,Y+66.5,Z,90.,5.,Luck);
    Wagon(TEXT("prop/prop_life_cart_hay"),X+37.,Y+68.,Z,30.,Brittle::Hay); Centre(TEXT("prop/prop_life_water_trough"),X+58.,Y+65.,Z+.05,0.);
    Centre(TEXT("prop/prop_life_milk_churns"),X+36.6,Y+61.5,Z+.05,90.,1.,false); Centre(TEXT("prop/prop_life_plough"),X+54.,Y+92.,Z+.05,70.,1.,false);
    Centre(TEXT("prop/prop_life_woodpile"),X+12.,Y+50.,Z+.05,90.,1.,false); Centre(TEXT("prop/prop_life_beehives"),X-18.,Y+64.,Z,0.,1.2,false);
    for(int i=0;i<3;i++) { Centre(TEXT("prop/prop_life_scarecrow"),X-60.-i*52.,Y+20.+i*50.,Z+.2,-60.+i*40.,1.3,false); }
    for(int i=0;i<5;i++) Centre(TEXT("nature/haystack_a"),X+78.+(i%3)*7.,Y+101.+(i/3)*7.,Z,i*50.,1.1);
    for(int i=0;i<3;i++) G.AddBarrel(X+39.+i*1.1,Y+58.);
    for(int i=0;i<12;i++) G.AddProp(Toy::Bale,X+37.+(i%4)*3.8,Y+88.+(i/4)*3.,(i%2)*.3,1.);
    Pawn->AddFolk(EFigure::Farmer,0,X+26.,Y+74.,Z+.06,60.,0.,true); Pawn->AddFolk(EFigure::Farmer,1,X-40.,Y+10.,Z,90.,0.,true); Pawn->AddFolk(EFigure::Kids,4,X+12.,Y+76.,Z+.06,0.,9.);
    Pawn->AddFolk(EFigure::Dog,0,X+20.,Y+70.,Z+.06,10.,18.); Pawn->AddFolk(EFigure::Washing,0,X-17.,Y+50.,Z,0.);
    for(int i=0;i<9;i++) Pawn->AddFolk(EFigure::Hen,i,X+52.+(i%3)*2.4,Y+80.+(i/3)*2.2,Z+.06,i*47.,1.5+(i%3),true);
    StreetLight(X+36.6,Y+66.,90.,2,Z); StreetLight(X+50.,Y+86.5,-90.,2,Z); StreetLight(X+11.5,Y+94.,180.,2,Z);
    // The stall by the road and a heap of hay that flies about.
    Wall(X+32.,Y+95.,1.4,2.8,Z+2.); Stad(TEXT("Boerenkraam"),X+32.,Y+95.,Z+.06,180.);
    Wall(X+44.,Y+70.,2.4,2.,Z+1.2); Weak(Brittle::Hay,[&]{ Stad(TEXT("Hooiberg"),X+44.,Y+70.,Z+.05,70.); },LastWall());
    Wall(X+12.5,Y+66.,1.9,1.1,Z+.6); Stad(TEXT("Pomp"),X+12.5,Y+65.5,Z+.06,90.);
    // The meadow. He can drive in at the gate, or simply through the fence.
    const double Mx=X+158., My=Y+10.;
    for(int i=0;i<16;i++) {
        const double At=Mx-60.+i*8.;
        Centre(TEXT("prop/prop_rail_fence_8m"),At,My+44.,Z,90.,1.,false);
        if(i!=7 && i!=8) Centre(TEXT("prop/prop_rail_fence_8m"),At,My-44.,Z,-90.,1.,false);
        if(i<11) for(double S:{-1.,1.}) Centre(TEXT("prop/prop_rail_fence_8m"),Mx+S*64.,My-40.+i*8.,Z,S>0.?0.:180.,1.,false);
    }
    const auto Beasts=[&](EFigure Who,int Count,double Reach) {
        for(int i=0;i<Count;i++) {
            const double Heading=Luck.FRandRange(0.,360.), A=FMath::DegreesToRadians(Heading);
            const double Bx=Mx+Luck.FRandRange(-52.,52.), By=My+Luck.FRandRange(-34.,34.);
            const double Room=FMath::Abs(Bx+FMath::Cos(A)*Reach-Mx)<58. && FMath::Abs(By+FMath::Sin(A)*Reach-My)<40.?Reach:0.;
            Pawn->AddFolk(Who,i,Bx,By,Z,Heading,i%3?Room:0.,true);
        }
    };
    Beasts(EFigure::Cow,12,9.); Beasts(EFigure::LyingCow,4,0.); Beasts(EFigure::Sheep,14,7.); Beasts(EFigure::LyingSheep,4,0.); Beasts(EFigure::Horse,4,14.);
    Centre(TEXT("prop/prop_life_water_trough"),Mx+20.,My+20.,Z,0.,1.2);
    Mark(X+150.,Y+96.,21.,13.,0.,3);        // the water itself is laid by Pond() (IslandGrowth.inl), when the land is drawn
    for(int i=0;i<7;i++) Pawn->AddFolk(EFigure::Duck,0,X+140.+(i%4)*5.,Y+93.+(i/4)*5.,Z+.06,i*51.,4.,true);
    Street({{X+24.,Y+96.},{X+24.,shape::Avenue(X+24.)-13.}},6.,0xb59a6a,false);
    Welcome(TEXT("BOERDERIJ"),X+37.,shape::Avenue(X+37.)-30.,Z,90.,0x2f6b2c,1.8);
    for(int i=0;i<34;i++) {
        const double A=i*2.*PI/34.;
        Tree(X+FMath::Cos(A)*262.,Y+FMath::Sin(A)*164.,Luck.FRandRange(9.,17.));
    }
    const auto Gem=[&](double Gx,double Gy) { G.AddPickup(Item::Star,Gx,Gy,FMath::Max(0.,Terrain(Gx,Gy))+1.4); };
    Gem(X-118.,Y+72.); Gem(X-170.,Y-86.); Gem(Mx,My); Gem(X-5.,Y+107.);
    bPlanting=false;
}
