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
    const TArray<const TCHAR*> Shops={TEXT("building/shop_a"),TEXT("building/house_timber_a"),TEXT("building/shop_b"),TEXT("building/inn_a"),TEXT("building/house_terrace_a"),TEXT("building/smithy_a")};
    const TArray<const TCHAR*> Cottages={TEXT("building/house_cottage_a"),TEXT("building/house_cottage_b"),TEXT("building/house_cottage_c"),TEXT("building/house_timber_a"),TEXT("building/farmhouse_a")};
    Put(Box,0x857c6d,{X,Y,Z+.04},{64.,52.,.1});
    // Round the square, shoulder to shoulder. The road comes in between two of the rows.
    Frontage(Shops,{X-31.,Y-27.},{X-4.5,Y-27.},90.,Z,Luck,.15,16.);
    Frontage(Shops,{X+4.5,Y-27.},{X+33.,Y-27.},90.,Z,Luck,.15,16.);
    Frontage(Shops,{X+33.,Y-22.},{X+33.,Y+24.},180.,Z,Luck,.3,16.);
    Frontage(Shops,{X-33.,Y-22.},{X-33.,Y-1.},0.,Z,Luck,.3,12.);
    Frontage(Cottages,{X-33.,Y+17.},{X-33.,Y+34.},0.,Z,Luck,1.,12.);
    Centre(TEXT("building/church_a"),X+6.,Y+42.,Z,-90.,1.15);
    Centre(TEXT("building/house_villa_a"),X-15.,Y+34.,Z,-90.); Centre(TEXT("building/inn_a"),X+25.,Y+33.,Z,-90.);
    // Cottages with gardens outside the ring, all of them looking at the square.
    const FVector2D Plots[]={{-68.,-28.},{-70.,40.},{68.,-34.},{70.,8.},{-22.,66.},{30.,68.},{-50.,62.},{-44.,-60.},{-20.,-64.},{24.,-62.},{52.,-58.},{54.,46.}};
    int Nth=0;
    for(const FVector2D& At:Plots) {
        const bool Sideways=FMath::Abs(At.X)>FMath::Abs(At.Y)*1.02;
        const double Heading=Sideways?(At.X<0.?0.:180.):(At.Y<0.?90.:-90.);
        Centre(Cottages[Nth%5],X+At.X,Y+At.Y,Z,Heading,1.1);
        const double A=FMath::DegreesToRadians(Heading);
        Garden(X+At.X+FMath::Cos(A)*4.2,Y+At.Y+FMath::Sin(A)*4.2,Z,Heading,7.,Luck);
        const FVector2D Back(X+At.X-FMath::Cos(A)*8.5,Y+At.Y-FMath::Sin(A)*8.5);
        if(Nth%3==0) Pawn->AddFolk(EFigure::Washing,0,Back.X,Back.Y,Z,Heading+12.);
        else if(Nth%3==1) Centre(TEXT("prop/prop_garden_shed_a"),Back.X,Back.Y,Z,Heading);
        else { Centre(TEXT("prop/prop_town_allotment_a"),Back.X,Back.Y,Z,Heading,1.,false); Pawn->AddFolk(EFigure::Farmer,Nth,Back.X+2.,Back.Y+1.,Z,Heading+50.,0.,true); }
        for(double S:{-1.,1.}) Tree(X+At.X-FMath::Cos(A)*3.+FMath::Sin(A)*S*9.5,Y+At.Y-FMath::Sin(A)*3.-FMath::Cos(A)*S*9.5,Luck.FRandRange(5.,8.),true);
        Nth++;
    }
    // The square: a fountain, market stalls, benches, gas lamps and bunting.
    Put(Cylinder,0xa7a297,{X,Y,Z+.45},{7.,7.,.9}); Put(Cylinder,0x3f9fd6,{X,Y,Z+.92},{6.2,6.2,.06});
    Put(Cylinder,0xa7a297,{X,Y,Z+1.7},{.8,.8,2.4}); Put(Cylinder,0xa7a297,{X,Y,Z+2.9},{2.8,2.8,.3}); Put(Sphere,0x9fd6f2,{X,Y,Z+3.5},FVector(1.1),FRotator::ZeroRotator,false);
    Wall(X,Y,7.,7.,Z+1.);
    for(int i=0;i<4;i++) {
        const double Sx=X+9.+i*6.2, Sy=Y-13.;
        Centre(i%2?TEXT("prop/prop_village_market_stall_a"):TEXT("prop/prop_village_market_stall_b"),Sx,Sy,Z+.09,90.);
        Pawn->AddFolk(EFigure::Town,i*5+1,Sx,Sy-1.5,Z+.09,90.);
        Pawn->AddFolk(i%2?EFigure::Town:EFigure::Kids,i*3,Sx+.6,Sy+2.4,Z+.09,-90.,0.,true);
    }
    Centre(TEXT("prop/prop_life_crates"),X+6.5,Y-16.,Z+.09,0.,1.,false); Centre(TEXT("prop/prop_life_sacks"),X+13.,Y-16.6,Z+.09,20.,1.,false);
    for(int i=0;i<8;i++) G.AddProp(i%3?Toy::Box:Toy::Barrel,X+12.+(i%4)*1.5,Y-18.5-(i/4)*1.5,(i%2)*.4,1.);
    for(double S:{-1.,1.}) for(double E:{-1.,1.}) {
        StreetLight(X+S*27.,Y+E*21.,S>0.?180.:0.,2,Z);
        Tree(X+S*21.,Y+E*18.,8.5);
        const double Heading=S>0.?180.:0.;
        Centre(TEXT("prop/prop_life_bench_a"),X+S*9.5,Y+E*8.,Z+.09,Heading,1.,false);
        if(S*E>0.) Pawn->AddFolk(EFigure::Seated,int(S+2.*E+3.),X+S*9.5,Y+E*8.,Z+.09,Heading,0.,true);
    }
    for(int i=0;i<4;i++) {
        const double Gx=X-24.+i*16.;
        for(double S:{-1.,1.}) Put(Cylinder,0x2b4946,{Gx,Y+S*24.6,Z+3.},{.16,.16,6.});
        Garland({Gx,Y-24.6,Z+5.9},{Gx,Y+24.6,Z+5.9},1.7,true);
        Pawn->Galas.Add({FVector(Gx,Y,Z+7.),FLinearColor(1.f,.72f,.42f),360.f,30.f,0});
    }
    Motor(3,X+26.,Y+12.,Z+.09,-90.,0); Motor(3,X-20.,Y-19.,Z+.09,0.,1);
    Centre(TEXT("prop/prop_life_postbox"),X-29.,Y-20.,Z+.09,0.,1.,false); Centre(TEXT("prop/prop_life_well"),X-24.,Y+21.,Z+.09,0.,1.1);
    Centre(TEXT("prop/prop_life_signpost"),X-36.,Y+16.,Z,0.,1.,false);
    // Trees and lamps between the houses and the railway.
    for(int i=0;i<44;i++) {
        const double A=i*2.*PI/44., Far=i%2?.87:.78;
        const double Tx=X+FMath::Cos(A)*RailX*Far, Ty=Y+FMath::Sin(A)*RailY*Far;
        if((Tx<X-60. && FMath::Abs(Ty-Y-26.)<18.) || (FMath::Abs(Tx-X)<46. && Ty<Y-70.) || GroundUsed(Tx,Ty)) continue;
        Tree(Tx,Ty,Luck.FRandRange(6.5,12.));
    }
    // The lane from the city, and the name of the place where it comes in.
    Street({{X-155.,Y+20.},{X-90.,Y+32.},{X-28.,Y+2.}},7.,0x857c6d,false);
    // Old cobbles have no straight edge: round corners where lane and square meet, and loose stones and grass along both.
    {
        const FVector2D Gate(X-90.,Y+32.),Far(X-155.,Y+20.),Dir=(FVector2D(X-28.,Y+2.)-Gate).GetSafeNormal(),Side(-Dir.Y,Dir.X),Down=(Gate-Far).GetSafeNormal(),Flank(-Down.Y,Down.X);
        const double Skew=3.5/FMath::Abs(Dir.X), Mid=Y+32.+Dir.Y/Dir.X*58.;     // where the lane passes the west edge of the square
        for(double E:{-1.,1.}) {
            Put(Box,0x857c6d,{X-32.,Mid+E*Skew,Z+.035},{5.4,5.4,.1},FRotator(0.,45.,0.));
            Verge(Gate+Side*(E*3.5)+Dir*(E>0.?0.:1.6),FVector2D(X-32.,Mid)+Side*(E*3.5)-Dir*(E>0.?4.4:2.4),Side*E,Z+.075,0x857c6d);
            for(const FVector2D& Part:{FVector2D(2.,64.),FVector2D(76.,FVector2D::Distance(Far,Gate))}) Verge(Far+Down*Part.X+Flank*(E*3.5),Far+Down*Part.Y+Flank*(E*3.5),Flank*E,Z+.075,0x857c6d);
        }
        Verge({X-32.,Mid+Skew+3.6},{X-32.,Y+26.},{-1.,0.},Z+.07,0x857c6d);
        Verge({X-32.,Y+26.},{X+32.,Y+26.},{0.,1.},Z+.07,0x857c6d);
        for(double E:{-1.,1.}) Verge({X+E*2.4,Y-26.},{X+E*5.,Y-26.},{0.,-1.},Z+.07,0x857c6d);
    }
    for(int i=0;i<7;i++) StreetLight(X-143.+i*17.,Y+36.+(i%2?0.:.4),-90.,2,Z);
    Welcome(TEXT("ZONNEDORP"),X-144.,Y+44.,Z,180.,0x2f6b2c,1.6);
    G.AddPickup(Item::Ring,X-150.,Y+32.,Z+1.7,0.);
    // The railway: an oval round the village, with a crossing where the lane comes in.
    constexpr int Sleepers=640, Spans=160;
    for(int i=0;i<Sleepers;i++) {
        const double A=i*2.*PI/Sleepers;
        const double Turn=FMath::RadiansToDegrees(FMath::Atan2(RailY*FMath::Cos(A),-RailX*FMath::Sin(A)));
        Put(Box,0x6b4423,{X+FMath::Cos(A)*RailX,Y+FMath::Sin(A)*RailY,Z+.1},{.28,2.6,.14},FRotator(0.,Turn,0.));
    }
    for(double S:{-.72,0.,.72}) {
        FVector Last=FVector::ZeroVector;
        for(int i=0;i<=Spans;i++) {
            const double A=i*2.*PI/Spans;
            const FVector2D Out=FVector2D(FMath::Cos(A)/RailX,FMath::Sin(A)/RailY).GetSafeNormal();
            const FVector Next(X+FMath::Cos(A)*RailX+Out.X*S,Y+FMath::Sin(A)*RailY+Out.Y*S,Z+(S==0.?.03:.21));
            if(i) { if(S==0.) Beam(Last,Next,3.9,0x8f897d,.06); else Beam(Last,Next,.1,0x6f7379,.14); }
            Last=Next;
        }
    }
    const double Cross=FMath::Asin(32./RailY), Cx=X-FMath::Cos(Cross)*RailX;
    Put(Box,0x6b4423,{Cx,Y+32.,Z+.16},{3.4,7.4,.16});
    for(double S:{-1.,1.}) {
        Centre(TEXT("prop/prop_rail_crossing_barrier_1965"),Cx+S*4.,Y+32.+S*5.,Z,S>0.?0.:180.,1.,false);
        Lantern({Cx+S*4.,Y+32.+S*5.,Z+2.8},FLinearColor(1.f,.15f,.08f),60.,.3);
    }
    // The station on the south side: a platform with people waiting, and a red-brick building.
    const double Py=Y-RailY+5.2;
    Put(Box,0x93918a,{X,Py,Z+.4},{62.,4.4,.8}); Put(Box,0xf1ead6,{X,Py-1.9,Z+.805},{62.,.3,.03});
    Centre(TEXT("building/station_building_a"),X-18.,Py+6.6,Z,-90.); Centre(TEXT("building/signal_box_a"),X+38.,Py+3.4,Z,-90.);
    for(double E:{-9.,9.}) { Centre(TEXT("prop/prop_life_bench_a"),X+6.+E,Py+1.3,Z+.8,-90.,1.,false); Pawn->Folk[Pawn->AddFolk(EFigure::Seated,int(E+12.),X+6.+E,Py+1.3,Z+.8,-90.,0.,true)].bDeck=true; }
    Centre(TEXT("prop/prop_life_luggage_trolley"),X-4.,Py+.8,Z+.8,15.,1.,false); Centre(TEXT("prop/prop_life_trunks"),X+21.,Py+1.,Z+.8,80.,1.,false);
    Centre(TEXT("prop/prop_rail_water_crane"),X+34.,Py-1.4,Z+.02,90.,1.,false); Centre(TEXT("prop/prop_rail_signal_semaphore_a"),X+46.,Y-RailY+3.6,Z,0.,1.,false);
    for(int i=0;i<4;i++) StreetLight(X-26.+i*17.,Py+1.9,-90.,3,Z+.8);
    for(int i=0;i<9;i++) {
        const EFigure Who=i==0?EFigure::Station:i==8?EFigure::Guard:i%3?EFigure::Travel:EFigure::Kids;
        Pawn->Folk[Pawn->AddFolk(Who,i,X-27.+i*6.4,Py-.7+(i%2)*.8,Z+.8,-90.,i==4?9.:0.)].bDeck=true;
    }
    Welcome(TEXT("STATION"),X+26.,Py+8.,Z,-90.,0x1c2f6b,1.1);
    Street({{X,Py+3.4},{X,Y-26.}},4.4,0xb59a6a,false);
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
        const auto Axle=[&](const TCHAR* Name,double Ahead,double Radius) { if(auto* Wheel=Hang(Body,Name,Ahead,0.,Radius)) Pawn->Axles.Add({Wheel,Radius}); };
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
            Hang(Body,i==3?TEXT("coach_a"):TEXT("coach_saloon_1905_a"),0.,0.,0.);
            for(double E:{4.2,-4.2}) {
                Hang(Body,TEXT("coach_a_bogie"),E,0.,0.);
                for(double W:{1.2,-1.2}) Axle(TEXT("coach_a_wheelset"),E+W,.525);
            }
        }
    }
    // Strollers, chatterers and a dog.
    Mill(X,Y,28.,22.,20,.3,EFigure::Town,Luck);
    for(int i=0;i<3;i++) Pawn->AddFolk(EFigure::Hen,i,X-72.+i*1.6,Y-38.+(i%2)*2.,Z,i*80.,2.5,true);
    Pawn->AddFolk(EFigure::Dog,0,X-12.,Y+10.,Z+.09,15.,16.);
    G.AddPickup(Item::Star,X,Py,Z+2.6); G.AddPickup(Item::Star,X+10.,Y+60.,Z+1.4); G.AddPickup(Item::Star,X+66.,Y+28.,Z+1.4); G.AddPickup(Item::Star,X+6.,Y+35.,Z+40.);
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
