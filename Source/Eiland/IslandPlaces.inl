// Places built from the library's own models: the two cities, the old town by the harbour,
// the container port, the rocket base, the frontier town in the red canyons and the winter
// village in the mountains. And the gear that makes a street a street.

// The faces are chosen one after another, each by its place and by all that stands already. So nobody's face changes when a place moves, what stands on one that moved on
// 27 December is asked for where it stood before.
static FVector2D StoodAt(const FVector2D& Where)
{
    for(const island::Site& Each:island::Sites()) for(const char* Name:{"stadion","stuntpark","kermis","werkplaats","vliegveld"})
        if(!FCStringAnsi::Strcmp(Each.name,Name) && FMath::Abs(Where.X-Each.nx)<=Each.hx && FMath::Abs(Where.Y-Each.ny)<=Each.hy) return {Where.X-Each.nx+Each.x,Where.Y-Each.ny+Each.y};
    return Where;
}

// Stand a model with the middle of its footprint exactly on a point.
bool FIslandBuilder::Centre(const FString& Id,double X,double Y,double Z,double Heading,double Scale,bool Stands)
{
    const FStock& Item=Stock(Id);
    bSwapped=false;
    // An old box: a building with a face takes its place, its front on the same line (IslandGevel.inl).
    if(Stands && Item.Hi.X>Item.Lo.X) if(const char* New=GevelFor(Id,(Item.Hi.X-Item.Lo.X)*Scale,(Item.Hi.Y-Item.Lo.Y)*Scale,{X,Y})) {
        const double A=FMath::DegreesToRadians(Heading),Half=(Item.Hi.Y-Item.Lo.Y)*.5*Scale;
        const FVector2D Front(X+FMath::Cos(A)*Half,Y+FMath::Sin(A)*Half);
        const FVector2D Stood=StoodAt({X,Y}); bSwapped=Gevel(New,Front,A,Z,int(FMath::Abs(Stood.X*3.1+Stood.Y*1.7))%16);
        // In the two cities Gevel sees to its bare side walls itself; here, in the town at the end of his runway and in the villages, it is asked for.
        if(bSwapped && !bDry && !InCityZone(Front.X,Front.Y)) FlankOf(UTF8_TO_TCHAR(New+6),Front,A,Z);
        if(bSwapped) return true;
    }
    if(!Item.Group) return false;
    const FVector Off=FRotator(0.,Heading-90.,0.).RotateVector((Item.Lo+Item.Hi)*.5*Scale);
    return Place(Id,{X-Off.X,Y-Off.Y,Z},Heading,Scale,Stands);
}

// A street front: buildings shoulder to shoulder from one point to another, all facing
// the same way, each standing back from the line by its own depth.
void FIslandBuilder::Frontage(const TArray<const TCHAR*>& Kinds,FVector2D From,FVector2D To,double Heading,double Z,FRandomStream& Luck,double Gap,double Deepest)
{
    const double Long=FVector2D::Distance(From,To), A=FMath::DegreesToRadians(Heading);
    const FVector2D Along=(To-From)/FMath::Max(1.,Long), Face(FMath::Cos(A),FMath::Sin(A));
    TArray<TPair<const TCHAR*,FVector2D>> Picked;
    double Used=0.;
    const TCHAR* Last=nullptr;
    for(int Tries=0;Tries<40 && Used<Long-6.;Tries++) {
        const TCHAR* Kind=Kinds[Luck.RandRange(0,Kinds.Num()-1)];
        if(Kind==Last && Kinds.Num()>2) continue;
        const FVector2D Size=Footprint(Kind);
        if(Size.X<1. || Size.Y>Deepest || Used+Size.X>Long) continue;
        Picked.Add({Kind,Size}); Used+=Size.X+Gap; Last=Kind;
    }
    // Share out what is left between them.
    const double Spare=Picked.Num()?FMath::Max(0.,(Long-Used+Gap)/(Picked.Num()+1)):0.;
    double At=FMath::Min(Spare,4.);
    const double Each=Picked.Num()>1?FMath::Max(0.,(Long-Used+Gap-2.*At)/(Picked.Num()-1)):0.;
    for(const auto& Item:Picked) {
        const FVector2D C=From+Along*(At+Item.Value.X*.5)-Face*(Item.Value.Y*.5);
        Centre(Item.Key,C.X,C.Y,Z,Heading,1.,true);
        At+=Item.Value.X+Gap+Each;
        if(bEnds && !bSwapped && (&Item==&Picked[0] || &Item==&Picked.Last())) for(double E:{-1.,1.}) if((E<0. && &Item==&Picked[0]) || (E>0. && &Item==&Picked.Last())) EndWall(Item.Key,C,Along*E,Face,Z);
    }
}

// The wagons of the library come without wheels: they get four of their own, on two axles.
void FIslandBuilder::Wagon(const TCHAR* Id,double X,double Y,double Z,double Heading,Brittle Kind)
{
    const FStock& Item=Stock(Id);
    if(!Item.Group) return;
    const FRotator Turn(0.,Heading-90.,0.);
    const FVector Off=Turn.RotateVector((Item.Lo+Item.Hi)*.5), At(X-Off.X,Y-Off.Y,Z);
    const FRotator Rolled=FRotationMatrix::MakeFromZ(Turn.RotateVector(FVector(1.,0.,0.))).Rotator();
    Wall(X,Y,1.9,1.9,Z+2.6);
    Weak(Kind,[&]{
        Place(Id,At,Heading,1.,false);
        for(double Fore:{-1.05,.85}) {
            const double R=Fore<0.?.62:.5;
            Put(Box,0x5a3a20,At+Turn.RotateVector(FVector(0.,Fore,R)),{1.8,.14,.14},Turn);
            Put(Box,0x5a3a20,At+Turn.RotateVector(FVector(0.,Fore,(R+.85)*.5)),{.9,.16,.95-R},Turn);
            for(double S:{-1.,1.}) {
                Put(Cylinder,0x6b4423,At+Turn.RotateVector(FVector(S*.98,Fore,R)),{2.*R,2.*R,.09},Rolled);
                Put(Cylinder,Ink,At+Turn.RotateVector(FVector(S*1.,Fore,R)),{.2,.2,.14},Rolled);
            }
        }
    },LastWall());
}

// A large old-fashioned sign on posts: the name of a place, lit after dark.
void FIslandBuilder::Welcome(const TCHAR* Words,double X,double Y,double Z,double Heading,int Tint,double Size)
{
    const double A=FMath::DegreesToRadians(Heading);
    const FVector Face(FMath::Cos(A),FMath::Sin(A),0.), Along(-Face.Y,Face.X,0.);
    const double Wide=FMath::Max(7.,FCString::Strlen(Words)*Size*.74+2.);
    for(double S:{-1.,1.}) Put(Box,0x6b4423,FVector(X,Y,Z+2.8)+Along*(S*(Wide*.5-.5)),{.36,.36,5.6},FRotator(0.,Heading,0.));
    Put(Box,0x6b4423,{X,Y,Z+5.4},{.34,Wide+.5,Size*2.1+.5},FRotator(0.,Heading,0.));
    Put(Box,Tint,{X,Y,Z+5.4},{.42,Wide,Size*2.1},FRotator(0.,Heading,0.));
    Label(Words,FVector(X,Y,Z+5.4)+Face*.26,Size,Heading);
    Label(Words,FVector(X,Y,Z+5.4)-Face*.26,Size,Heading+180.);
    for(double S:{-1.,1.}) Lantern(FVector(X,Y,Z+5.6+Size*1.2)+Along*(S*Wide*.28)+Face*1.2,FLinearColor(1.f,.78f,.5f),90.,.2);
    Wall(X,Y,FMath::Max(.6,FMath::Abs(Along.X)*Wide),FMath::Max(.6,FMath::Abs(Along.Y)*Wide),Z+3.);
}
// A string of coloured bulbs that hangs between two points.
void FIslandBuilder::Garland(const FVector& A,const FVector& B,double Sag,bool Colours)
{
    static const int Tints[]={0xff3b2a,0xffc31f,0x2fd85a,0x3d8bff,0xff5fb0};
    const int Bulbs=FMath::Max(4,int(FVector::Dist(A,B)/1.5));
    FVector Last=A;
    for(int i=1;i<=Bulbs;i++) {
        const double T=double(i)/Bulbs;
        const FVector At=FMath::Lerp(A,B,T)-FVector(0.,0.,Sag*4.*T*(1.-T));
        Beam(Last,At,.035,0x1a1a1c);
        if(i<Bulbs) Put(Sphere,Colours?Tints[i%5]:0xffd9a0,At-FVector(0.,0.,.14),FVector(.24),FRotator::ZeroRotator,false);
        Last=At;
    }
}
// A road that follows the ground from point to point.
void FIslandBuilder::Street(const TArray<FVector2D>& Points,double Width,int Tint,bool Lines)
{
    TArray<FVector> Path;
    for(int k=0;k+1<Points.Num();k++) {
        const int Steps=FMath::Max(1,int(FVector2D::Distance(Points[k],Points[k+1])/8.));
        for(int i=0;i<Steps;i++) {
            const FVector2D P=FMath::Lerp(Points[k],Points[k+1],double(i)/Steps);
            Path.Add({P.X,P.Y,FMath::Max(.6,Terrain(P.X,P.Y))+.06});
        }
    }
    Path.Add({Points.Last().X,Points.Last().Y,Terrain(Points.Last().X,Points.Last().Y)+.06});
    Lay(Path,Width,Tint,Lines);
}

// ---- The old town: a square with a town hall and a market, narrow streets of shops and
// houses, a church, a school, a park with a bandstand and gas lamps everywhere.
void FIslandBuilder::OldTown()
{
    auto& G=Pawn->Game;
    FRandomStream Luck(8812);
    const double X=TownX,Y=TownY,Z=Ground;
    const TArray<const TCHAR*> Shops={TEXT("building/shop_1890_a"),TEXT("building/shop_1890_b"),TEXT("building/shop_1890_c"),TEXT("building/house_1890_terrace_f"),TEXT("building/shop_1890_a"),TEXT("building/shop_1890_b")};
    const TArray<const TCHAR*> Homes={TEXT("building/house_1890_terrace_a"),TEXT("building/house_1890_terrace_b"),TEXT("building/house_1890_terrace_c"),TEXT("building/house_1890_terrace_d"),TEXT("building/house_1890_terrace_e"),
        TEXT("building/house_1890_terrace_f"),TEXT("building/shop_1890_c"),TEXT("building/house_terrace_a"),TEXT("building/shop_a"),TEXT("building/house_timber_a"),TEXT("building/shop_b")};
    const TArray<const TCHAR*> Villas={TEXT("building/house_1880_villa_a"),TEXT("building/house_1930_detached_a"),TEXT("building/house_1930_semi_a"),TEXT("building/house_villa_a"),TEXT("building/house_1925_council_a"),TEXT("building/house_cottage_a"),TEXT("building/house_cottage_b"),TEXT("building/house_cottage_c")};
    // The square and the streets that leave it.
    Put(Box,Cobbles,{X,Y,Z+.04},{84.,62.,.12});
    Put(Box,Cobbles,{X-102.,Y,Z+.035},{122.,11.,.12}); Put(Box,Cobbles,{X+102.,Y,Z+.035},{122.,11.,.12});
    Put(Box,Cobbles,{X,Y-92.,Z+.03},{11.,124.,.12});
    Put(Box,Cobbles,{X,Y+104.,Z+.03},{236.,9.,.12});
    for(double S:{-1.,1.}) Put(Box,Cobbles,{X+S*114.,Y+52.,Z+.025},{9.,106.,.12});
    Put(Box,Cobbles,{X,Y-100.,Z+.025},{236.,9.,.12});
    for(double S:{-1.,1.}) Put(Box,Cobbles,{X+S*114.,Y-50.,Z+.025},{9.,104.,.12});
    // Round the square.
    Centre(TEXT("building/civic_1880_townhall_a"),X,Y+45.,Z,-90.);
    // Small houses with stepped and bell gables, a shop in each of them (IslandStreets.inl).
    FRandomStream Gables(1652);
    HouseRow({X-58.,Y+32.},{X-17.,Y+32.},-90.,Z,1,2,true,Gables); HouseRow({X+17.,Y+32.},{X+58.,Y+32.},-90.,Z,1,2,true,Gables);
    Centre(TEXT("building/market_1880_hall_a"),X+26.,Y-44.,Z,90.);
    Centre(TEXT("building/bank_1890_a"),X-15.,Y-40.,Z,90.);
    if(!bSwapped) { const FVector2D Size=Footprint(TEXT("building/bank_1890_a")); Stad(TEXT("Schildering"),X-15.+Size.X*.5-.2,Y-41.5,Z+2.2,0.,-1,2,1.,.85); }     // a painting on its blind wall (a narrower house stands there now, with a wall that dresses itself: the painting hung two metres off it, in the air)
    HouseRow({X-58.,Y-32.},{X-24.,Y-32.},90.,Z,1,2,true,Gables);
    Centre(TEXT("building/shop_1890_corner_a"),X+51.,Y-40.,Z,90.);
    Centre(TEXT("building/inn_a"),X-47.,Y+16.,Z,0.); Centre(TEXT("building/shop_1890_c"),X-51.,Y-15.5,Z,0.);
    Centre(TEXT("building/library_1905_a"),X+50.,Y+18.,Z,180.); Centre(TEXT("building/post_1905_a"),X+50.,Y-15.5,Z,180.);
    // The streets.
    for(double S:{-1.,1.}) {
        HouseRow({X+S*62.,Y+7.4},{X+S*108.,Y+7.4},-90.,Z,1,2,true,Gables);
        HouseRow({X+S*62.,Y-7.4},{X+S*108.,Y-7.4},90.,Z,1,2,true,Gables);
        HouseRow({X+S*7.4,Y-58.},{X+S*7.4,Y-94.},S>0.?180.:0.,Z,1,2,true,Gables);
        Frontage(Villas,{X+S*120.,Y+92.},{X+S*120.,Y+10.},S>0.?180.:0.,Z,Luck,3.,17.);
        Frontage(Villas,{X+S*120.,Y-92.},{X+S*120.,Y-10.},S>0.?180.:0.,Z,Luck,3.,17.);
    }
    Frontage(Homes,{X-106.,Y+110.},{X+106.,Y+110.},-90.,Z,Luck,1.4,17.);
    Frontage(Homes,{X-108.,Y-106.},{X-10.,Y-106.},90.,Z,Luck,1.4,17.); Frontage(Homes,{X+10.,Y-106.},{X+108.,Y-106.},90.,Z,Luck,1.4,17.);
    // Church, school and park in the corners inside the ring.
    Centre(TEXT("building/church_a"),X-84.,Y+76.,Z,-90.);
    for(int i=0;i<5;i++) Tree(X-104.+i*10.,Y+97.,10.,true);
    Centre(TEXT("building/school_1895_board_a"),X+84.,Y+72.,Z,-90.);
    Centre(TEXT("prop/prop_town_playground_1965_a"),X+62.,Y+90.,Z+.05,0.);
    Put(Box,0x3f7d33,{X+72.,Y-64.,Z+.05},{66.,50.,.1});
    Centre(TEXT("building/park_1890_bandstand_a"),X+74.,Y-66.,Z+.06,90.);
    Centre(TEXT("building/police_1890_a"),X-40.,Y-74.,Z,0.); Centre(TEXT("building/smithy_a"),X-84.,Y-58.,Z,90.); Centre(TEXT("building/pub_1935_roadhouse_a"),X-82.,Y-80.,Z,-90.);
    bPlanting=true;
    for(int i=0;i<9;i++) { const double A=i*2.*PI/9.; Tree(X+74.+FMath::Cos(A)*25.,Y-66.+FMath::Sin(A)*18.,Luck.FRandRange(9.,14.),true); }
    for(int i=0;i<8;i++) Place(TEXT("prop/prop_life_bench_a"),{X+74.+FMath::Cos(i*.785)*15.,Y-66.+FMath::Sin(i*.785)*13.,Z+.1},i*45.,1.,false);
    // Life on the square: a fountain, market stalls, garlands and gas lamps.
    Put(Cylinder,0xa7a297,{X-20.,Y,Z+.5},{9.,9.,1.}); Put(Cylinder,0x3f9fd6,{X-20.,Y,Z+1.},{8.,8.,.06});
    Put(Cylinder,0xa7a297,{X-20.,Y,Z+2.},{1.,1.,3.}); Put(Cylinder,0xa7a297,{X-20.,Y,Z+3.5},{3.6,3.6,.35}); Put(Cylinder,0xa7a297,{X-20.,Y,Z+4.6},{.6,.6,2.});
    Wall(X-20.,Y,8.6,8.6,Z+1.1);
    for(int i=0;i<10;i++) Loose(*FString::Printf(TEXT("Kraam%d"),(i+i/5)%4+1),Brittle::Stall,X+4.+(i%5)*7.,Y+(i<5?-7.:6.),Z+.1,i<5?90.:-90.,1.,2.4);
    for(double S:{-1.,1.}) {
        for(int i=0;i<2;i++) Loose(*FString::Printf(TEXT("Terras%d"),i+1),Brittle::Parasol,X+S*(27.+i*14.),Y+28.6,Z+.1,-90.);
        Loose(TEXT("Bloemkuip"),Brittle::Bollard,X+S*20.,Y+24.5,Z+.1,0.,.8,1.); Loose(TEXT("Bloemkuip"),Brittle::Bollard,X+S*20.,Y-24.5,Z+.1,0.,.8,1.);
    }
    // Lamps that make the fronts round the square glow after dark.
    for(const FVector2D& At:{FVector2D(-2.,-28.),FVector2D(16.,-28.),FVector2D(36.,-28.),FVector2D(38.5,-6.),FVector2D(38.5,26.),FVector2D(-38.5,-4.),FVector2D(-10.,27.),FVector2D(10.,27.)}) {
        const FVector2D P(X+At.X,Y+At.Y);
        Wall(P.X,P.Y,.4,.4,Z+4.); Weak(Brittle::Lamp,[&]{ Stad(TEXT("Lantaarn"),P.X,P.Y,Z+.1,45.); Lantern({P.X,P.Y,Z+4.9},FLinearColor(1.f,.74f,.42f),760.,.3); },LastWall());
    }
    Loose(TEXT("Rek"),Brittle::Fence,X-28.,Y-28.4,Z+.1,-90.,.6,1.); Loose(TEXT("Bank"),Brittle::Bench,X-27.,Y+3.,Z+.1,0.,.4,.6); Loose(TEXT("Bank"),Brittle::Bench,X-20.,Y+7.4,Z+.1,90.,.4,.6);
    Loose(TEXT("Peperbus"),Brittle::Sign,X-38.,Y+20.,Z+.1,0.,.75,3.); Loose(TEXT("Kiosk"),Brittle::Stall,X-36.,Y-16.,Z+.1,0.,1.5,3.2);
    for(int i=0;i<8;i++) G.AddProp(i%3?Toy::Box:Toy::Barrel,X+6.+(i%4)*7.,Y-1.+(i/4)*1.6,i*.4,1.);
    for(int i=0;i<5;i++) {
        const double Gx=X-36.+i*18.;
        for(double S:{-1.,1.}) Put(Cylinder,0x2b4946,{Gx,Y+S*28.,Z+3.4},{.18,.18,6.8});
        Garland({Gx,Y-28.,Z+6.7},{Gx,Y+28.,Z+6.7},2.1,true);
    }
    for(double S:{-1.,1.}) {
        for(int i=0;i<4;i++) StreetLight(X-30.+i*20.,Y+S*23.,0.,3,Z);
        for(int i=0;i<6;i++) StreetLight(X+S*(62.+i*17.),Y+(i%2?4.7:-4.7),0.,3,Z);
        for(int i=0;i<12;i++) StreetLight(X-104.+i*19.,S>0.?Y+100.:Y-96.,0.,3,Z);
        for(int i=0;i<10;i++) StreetLight(X+S*109.5,Y-88.+i*19.5,0.,3,Z);
    }
    for(int i=0;i<5;i++) StreetLight(X+(i%2?4.7:-4.7),Y-42.-i*14.,0.,3,Z);
    for(int k=0;k<4;k++) Pawn->Galas.Add({FVector(X-27.+k*18.,Y,Z+8.),FLinearColor(1.f,.7f,.4f),420.f,34.f,0});
    Welcome(TEXT("OUDE STAD"),X+160.,Y-13.,Z,0.,0x1c4f3a,1.8);
    // Roads to the harbour bridge and to the west city.
    Street({{X+163.,Y},{X+200.,Y-12.},{X+240.,Y-48.},{X+300.,Y-92.},{-684.,236.}},10.,Road,true);
    Street({{X-163.,Y},{X-190.,Y-18.},{-1290.,272.},{-1424.,278.}},10.,Road,true);
    G.AddPickup(Item::Star,X-20.,Y,Z+6.6); G.AddPickup(Item::Star,X,Y+45.,Z+42.); G.AddPickup(Item::Star,X+74.,Y-66.,Z+2.);
    G.AddPickup(Item::Ring,X+150.,Y,Z+1.8,0.); G.AddPickup(Item::Ring,X,Y-84.,Z+1.8,PI*.5);
    bPlanting=false;
}

// The container port across the channel: IslandWerfKade.inl.

// ---- A frontier town among the red rocks: a dusty street with a saloon, a sheriff and a
// bank, a water tower, a mine, and cactus as far as he can see.
void FIslandBuilder::Frontier()
{
    auto& G=Pawn->Game;
    FRandomStream Luck(1881);
    const double X=WestX,Y=WestY,Z=WestHigh;
    bPlanting=true;
    DorpGoud();                                                  // the houses, the ground, the red rock with its mine (IslandDorpPlek.inl)
    GoldStreet(X,Y+2.,Z);
    // The gate over the road at both ends, with the name of the town.
    for(double S:{-1.,1.}) {
        const double Gx=X+S*110.;
        for(double E:{-1.,1.}) { Put(Cylinder,0x6b4423,{Gx,Y+2.+E*9.,Z+4.2},{.7,.7,8.6}); Wall(Gx,Y+2.+E*9.,.8,.8,Z+8.); }
        Put(Cylinder,0x6b4423,{Gx,Y+2.,Z+8.},{.6,.6,20.},FRotator(0.,0.,90.));
        Put(Box,0x8a5a33,{Gx,Y+2.,Z+6.6},{.3,13.,1.9});
        for(double E:{-1.,1.}) Label(TEXT("GOUDSTAD"),{Gx+E*.22,Y+2.,Z+6.6},1.5,E>0.?0.:180.,0xf7d98a);
        Wagon(TEXT("prop/prop_life_wagon_delivery"),Gx-S*14.,Y+2.+S*11.,Z,30.*S,Brittle::Stall);
    }
    // A stone arch over the canyon road, on the way to the town.
    const auto& Way=SideRoad(0);
    const Waypoint &Ga=Way[26],&Gb=Way[27];
    const double Turn=FMath::Atan2(Gb.y-Ga.y,Gb.x-Ga.x);
    for(int i=0;i<=12;i++) {
        const double A=PI*i/12., R=17.;
        const FVector Off(-FMath::Sin(Turn)*FMath::Cos(A)*R,FMath::Cos(Turn)*FMath::Cos(A)*R,FMath::Sin(A)*18.);
        Put(Boulder,Cliffs,FVector(Ga.x,Ga.y,Ga.z-2.)+Off,FVector(6.6+1.8*FMath::Abs(FMath::Cos(A))),FRotator(i*21.,i*47.,0.));
        if(i<2 || i>10) Wall(Ga.x+Off.X,Ga.y+Off.Y,5.5,5.5,Ga.z-2.+Off.Z+3.);
    }
    for(int i=0;i<44;i++) {
        const double A=Luck.FRandRange(0.,2.*PI), R=Luck.FRandRange(1.,1.5), Cx=X+FMath::Cos(A)*118.*R, Cy=Y+FMath::Sin(A)*84.*R;
        if(GroundUsed(Cx,Cy)) continue;
        if(i%3) Cactus(Cx,Cy,Terrain(Cx,Cy),Luck.FRandRange(.7,1.6),i*40.);
        else Put(Boulder,Cliffs,{Cx,Cy,Terrain(Cx,Cy)-.6},FVector(Luck.FRandRange(1.5,5.)),FRotator(0.,i*61.,0.));
    }
    for(int i=0;i<12;i++) G.AddProp(i%3?Toy::Barrel:Toy::Bale,X-60.+(i%6)*24.,Y+2.+(i<6?9.5:-9.5),i*.5,1.1);
    for(int k=0;k<4;k++) Pawn->Galas.Add({FVector(X-70.+k*46.,Y+2.,Z+7.),FLinearColor(1.f,.6f,.3f),1500.f,46.f,0});
    G.AddPickup(Item::Star,X-31.,Y+33.,Z+11.6); G.AddPickup(Item::Star,X-4.,Y-34.,Z+1.4); G.AddPickup(Item::Star,Ga.x,Ga.y,Ga.z+24.);
    G.AddPickup(Item::Ring,X-60.,Y+2.,Z+1.8,0.); G.AddPickup(Item::Ring,X+60.,Y+2.,Z+1.8,0.); G.AddPickup(Item::Ring,Ga.x,Ga.y,Ga.z+3.,Turn);
    bPlanting=false;
}

// ---- The winter village: timber houses under the snow, a great lit tree, a frozen pond to
// slide over, snowmen and a market with lights.
void FIslandBuilder::WinterVillage()
{
    auto& G=Pawn->Game;
    FRandomStream Luck(2412);
    const double X=WinterX,Y=WinterY,Z=WinterHigh;
    bPlanting=true;
    DorpWinter();                                                // the houses, the church, the paths, lamps (IslandDorpPlek.inl)
    // The tree: as tall as a block of flats, with lights wound round it and a star on top.
    const double Tx=X+17., Ty=Y+6.;
    {
        FRandomStream Own(77);
        KerstTree(Tx,Ty,Z,1.92,false,Own,true);              // the same tree as on the squares, twice as large (IslandKerst.inl)
    }
    Lantern({Tx,Ty,Z+33.6},FLinearColor(1.f,.8f,.3f),0.,2.2);
    Pawn->Galas.Add({FVector(Tx-9.,Ty-5.,Z+9.),FLinearColor(1.f,.6f,.3f),620.f,44.f,0}); Pawn->Galas.Add({FVector(Tx+7.,Ty+8.,Z+14.),FLinearColor::White,420.f,44.f,1});
    // The pond, and a string of lights all round it.
    Put(Cylinder,0xd9ecf7,{PondX,PondY,Z+.02},{PondSize*2.,PondSize*2.,.1});
    Mark(PondX,PondY,PondSize+2.,PondSize+2.,0.,3);
    FVector Last;
    for(int i=0;i<=16;i++) {
        const double A=i*2.*PI/16.+.2;
        const FVector Top(PondX+FMath::Cos(A)*(PondSize+2.5),PondY+FMath::Sin(A)*(PondSize+2.5),Z+4.4);
        if(i<16) Put(Cylinder,0x6b4423,Top-FVector(0.,0.,2.2),{.2,.2,4.5});
        if(i) Garland(Last,Top,1.,true);
        Last=Top;
    }
    for(int k=0;k<3;k++) Pawn->Galas.Add({FVector(PondX+FMath::Cos(k*2.1)*36.,PondY+FMath::Sin(k*2.1)*36.,Z+7.),FLinearColor(.7f,.85f,1.f),900.f,48.f,0});
    for(double S:{-1.,1.}) Garland({X-30.,Y+S*15.,Z+5.4},{X+6.,Y+S*15.,Z+5.4},1.2,true);
    for(double S:{-1.,1.}) for(double E:{-30.,6.}) Put(Cylinder,0x6b4423,{X+E,Y+S*15.,Z+2.7},{.2,.2,5.4});
    // Snowmen with a carrot and a hat, taller than he is. A snowball knocks off the hat (IslandKerst.inl).
    const FVector2D Men[]={{-16.,34.},{12.,-30.},{-44.,-8.},{30.,36.},{-70.,-50.}};
    for(int i=0;i<5;i++) KerstMan(X+Men[i].X,Y+Men[i].Y,Z,FMath::Atan2(-Men[i].Y,-Men[i].X),1.45+.22*((i*3)%4),false);
    for(int i=0;i<64;i++) { const double A=Luck.FRandRange(0.,2.*PI), R=Luck.FRandRange(88.,140.), Px=X+FMath::Cos(A)*R, Py=Y-20.+FMath::Sin(A)*R; const double High=Luck.FRandRange(10.,19.); if(!GroundUsed(Px,Py)) Tree(Px,Py,High,true); }
    Welcome(TEXT("WINTERDORP"),X-15.,Y+78.,Z,90.,0x8a1f1a,1.5);
    G.AddPickup(Item::Star,PondX,PondY,Z+1.4); G.AddPickup(Item::Star,Tx,Ty,Z+37.); G.AddPickup(Item::Star,X+66.,Y+30.,Z+1.4);
    G.AddPickup(Item::Ring,PondX,PondY+34.,Z+1.8,0.); G.AddPickup(Item::Ring,PondX,PondY-34.,Z+1.8,0.);
    bPlanting=false;
}

// The rocket base (RocketBase) is in IslandLanceer.inl.

// The yard where things may break (Wreckers) is in IslandSloop.inl.
