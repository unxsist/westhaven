// Places worth a detour: the fair with its rides, the airfield with old planes to admire,
// oil wells that nod in the desert, the observatory on the summit and the racing paddock.

// Somebody who takes part in a ride: one figure from the crowd, sitting still on what moves.
USceneComponent* FIslandBuilder::Figure(USceneComponent* Parent,const TCHAR* Id,const FVector& At,double Heading,double Size,float Row)
{
    auto* Mesh=Library(Id);
    if(!Mesh) return nullptr;
    auto* Body=NewObject<UInstancedStaticMeshComponent>(Pawn);
    Body->SetupAttachment(Parent?Parent:Pawn->GetRootComponent());
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetStaticMesh(Mesh);
    Body->SetNumCustomDataFloats(7);
    Body->SetRelativeTransform(FTransform(FRotator(0.,Heading-90.,0.),At*100.,FVector(Size)));
    Body->AddInstance(FTransform::Identity,false);
    const float Data[7]={.3f,1.f,Row,Row,Row,Row,0.f};
    for(int i=0;i<7;i++) Body->SetCustomDataValue(0,i,Data[i],false);
    Body->SetCullDistance(22000.f);
    Body->bAffectDistanceFieldLighting=false;
    Body->RegisterComponent();
    return Body;
}

// A lorry or a van from the library, parked: the body, its wheels and the name on its side.
void FIslandBuilder::Motor(int Kind,double X,double Y,double Z,double Heading,int Load)
{
    struct FMake { const TCHAR *Id,*Front,*Rear,*Year; double Fx,Fy,Fr,Rx,Ry,Rr; };
    static const FMake Makes[]={
        {TEXT("lorry_1985_a"),TEXT("wheel_heavy_1985_a"),TEXT("wheel_heavy_1985_dual_a"),TEXT("van_1995"),1.01,3.,.5,.93,-1.9,.5},
        {TEXT("lorry_2022_ev_a"),TEXT("wheel_heavy_2020_a"),TEXT("wheel_heavy_2020_dual_a"),TEXT("van_1995"),1.02,2.85,.5,.93,-1.9,.5},
        {TEXT("van_2000_a"),TEXT("wheel_van_2000_b"),TEXT("wheel_van_2000_b"),TEXT("van_1995"),.851,1.97,.35,.851,-1.65,.35},
        {TEXT("lorry_1962_box_a"),TEXT("wheel_heavy_1962_a"),TEXT("wheel_heavy_1960_dual_a"),TEXT("van_1965"),.95,2.65,.47,.9,-1.9,.5},
        {TEXT("van_2045_a"),TEXT("wheel_van_2045_a"),TEXT("wheel_van_2045_a"),TEXT("van_2045"),.826,1.65,.34,.826,-1.65,.34}};
    static const TCHAR* Trades[]={TEXT("baker"),TEXT("dairy"),TEXT("grocer"),TEXT("builder")};
    const FMake& M=Makes[FMath::Abs(Kind)%5];
    const FString Base=FString(TEXT("roadveh/"));
    const FVector At(X,Y,Z);
    if(!Place(Base+M.Id,At,Heading)) return;
    Place(Base+M.Id+TEXT("_sign_")+M.Year+TEXT("_")+Trades[FMath::Abs(Load)%4],At,Heading,1.,false);
    const FRotator Turn(0.,Heading-90.,0.);
    for(double S:{-1.,1.}) {
        Place(Base+M.Front,At+Turn.RotateVector({S*M.Fx,M.Fy,M.Fr}),Heading+(S<0.?180.:0.),1.,false);
        Place(Base+M.Rear,At+Turn.RotateVector({S*M.Rx,M.Ry,M.Rr}),Heading+(S<0.?180.:0.),1.,false);
    }
}

// ---- The racing circuit's paddock: lorries, awnings, a podium, and a stand full of people.
void FIslandBuilder::Paddock()
{
    constexpr double X=CircuitX,Y=CircuitY,Z=Ground;
    DorpKart();                  // the homes of the teams along their street, where the karts of everybody are looked after
    // The podium, with the numbers on it.
    const double Wx=X-64.,Wy=Y+84.;
    RacePodium(Wx,Wy,Z,-90.);
    // Boards along the straights, flood lights on tall masts.
    static const TCHAR* Words[]={TEXT("VROEM!"),TEXT("WESTHAVEN"),TEXT("PLANKGAS"),TEXT("BANDEN"),TEXT("TURBO"),TEXT("FINISH!")};
    const int Coat[]={0xe13b3a,0x2f7dff,0xf2c230,0x15191e,0x35b56a,0xff7a1a};
    for(double S:{-1.,1.}) for(int i=0;i<12;i++) {
        const double Bx=X-138.+i*25., By=Y+S*110.+(S>0.?-13.5:-14.);
        if(S>0. && FMath::Abs(Bx-X-10.)<72.) continue;
        Put(Box,Coat[i%6],{Bx,By,Z+.75},{22.,.22,1.5}); Label(Words[i%6],{Bx,By+.14,Z+.75},1.15,90.,i%6==2?0x15191e:White); Label(Words[i%6],{Bx,By-.14,Z+.75},1.15,-90.,i%6==2?0x15191e:White);
    }
    for(int i=0;i<6;i++) {
        const double Lx=X-125.+i*50.;
        Centre(TEXT("building/prop_light_mast_1975_a"),Lx,Y+92.,Z,90.,.8,true); Lantern({Lx,Y+92.88,Z+21.8},FLinearColor(.94f,.97f,1.f),15000.,1.2);
        Centre(TEXT("building/prop_light_mast_1975_a"),Lx,Y-92.,Z,-90.,.8,true); Lantern({Lx,Y-92.88,Z+21.8},FLinearColor(.94f,.97f,1.f),15000.,1.2);
    }
    Mill(X+2.,Y+70.5,58.,2.4,16,.4,EFigure::Town,Random);
}

// ---- Oil wells in the desert behind the frontier town: four pumps that nod all day.
void FIslandBuilder::OilField()
{
    const double X=WestX+12.,Y=WestY+68.,Z=WestHigh;
    if(!Place(TEXT("building/industry_oilwells_1970_a"),{X,Y,Z+.02},90.,1.,false)) return;
    Mark(X,Y,17.,17.,0.,3);
    struct FUnit { double X,Y,Period,Phase; };
    for(const FUnit& U:{FUnit{-6.5,-9.2,5.66,0.},{8.,-10.2,6.08,133.2},{-5.5,.8,5.48,266.4},{7.5,1.8,5.42,39.6}}) {
        AIslandPilot::FPump P;
        P.Hub=FVector(X+U.X,Y+U.Y,Z+5.02); P.Pin=FVector(X+U.X-2.6,Y+U.Y,Z+1.92); P.Period=U.Period; P.Phase=FMath::DegreesToRadians(U.Phase);
        P.Beam=Solo(nullptr,TEXT("building/industry_oilwells_1970_a_beam"),P.Hub,90.);
        P.Crank=Solo(nullptr,TEXT("building/industry_oilwells_1970_a_crank"),P.Pin,90.);
        P.Link=Solo(nullptr,TEXT("building/industry_oilwells_1970_a_pitman"),P.Pin,90.);
        if(P.Beam && P.Crank && P.Link) Pawn->Pumps.Add(P);
        Wall(X+U.X-.5,Y+U.Y,6.,2.4,Z+4.);
    }
    Wall(X+11.,Y+11.,7.,7.,Z+4.);
    Street({{X-24.,Y-24.},{X-21.,Y-14.}},6.,0xb59a6a,false);
    Welcome(TEXT("OLIEVELD"),X-19.,Y-17.,Z,-90.,0x8a2d1f,1.2);
    for(double S:{-1.,1.}) Lantern({X+S*14.,Y,Z+7.},FLinearColor(1.f,.72f,.4f),900.,.4);
    Motor(3,X-27.,Y+6.,Z,90.,3); Motor(0,X-24.,Y-4.,Z,90.,3);
    Torch(X+26.,Y-10.,Z,7.);
    for(int i=0;i<12;i++) Pawn->Game.AddBarrel(X+20.5+(i%4)*1.1,Y-2.+(i/4)*1.1);
    Pawn->Game.AddPickup(Item::Star,X,Y-4.,Z+1.4);
}

// A thin stack with a flame on top that never goes out.
void FIslandBuilder::Torch(double X,double Y,double Z,double High)
{
    Put(Cylinder,0x4a4f55,{X,Y,Z+High*.5},{.34,.34,High}); Put(Cylinder,0x2b2f34,{X,Y,Z+High},{.6,.6,.7});
    Pawn->Torches.Add(FVector(X,Y,Z+High+.5));
    Pawn->Galas.Add({FVector(X,Y,Z+High+2.5),FLinearColor(1.f,.5f,.16f),3600.f,60.f,0});
}

// ---- The airfield: a terminal by the runway and a row of old planes to walk past.
void FIslandBuilder::Airfield()
{
    const double Z=Ground;
    const double X=at::VX(335.),Y=at::VY(0.);          // the numbers behind them are those of the old island
    Put(Box,werfgrond::Plaat,{X,Y+33.,2.93},{196.,27.,.16}); Mark(X,Y+44.,100.,26.,0.,3);
    for(double S:{-1.,1.}) Put(Box,Yellow,{X,Y+33.+S*13.,3.02},{196.,.28,.025});
    Centre(TEXT("airport/terminal_2000_a"),X+8.,Y+56.,Z,-90.);
    // Its street side has one black slab, 24 m wide: windows with what goes along on a journey stand before it (Tools/werf/toren.py, pui).
    KitPiece(nullptr,TEXT("Werf"),TEXT("Pui"),{X+8.,Y+56.,Z},0.); Wall(X+8.,Y+63.99,24.2,1.36,Z+3.36);
    if(auto* Panes=KitPiece(nullptr,TEXT("Werf"),TEXT("PuiGlas"),{X+8.,Y+56.,Z},0.)) { Panes->SetCastShadow(false); Panes->SetCullDistance(20000.f); }
    for(double S:{-1.,1.}) Lantern({X+8.+S*6.4,Y+64.3,Z+2.75},FLinearColor(1.f,.84f,.60f),420.,.3);
    Centre(TEXT("airport/hangar_1960_a"),X-74.,Y+55.,Z,-90.,.82); Centre(TEXT("airport/hangar_1930_a"),X+62.,Y+56.,Z,-90.);
    Centre(TEXT("airport/airport_windsock_a"),X+92.,Y+48.,Z,0.);
    Put(Box,0x14306b,{X+8.,Y+45.2,Z+12.6},{27.,.5,3.}); Label(TEXT("VLIEGVELD"),{X+8.,Y+44.9,Z+12.6},2.2,-90.); Label(TEXT("VLIEGVELD"),{X+8.,Y+45.5,Z+12.6},2.2,90.);
    struct FCraft { const TCHAR* Id; double X; TArray<FVector> Props; };
    // Their propellers, as left, forward and up from the middle of each plane.
    const FCraft Row[]={
        {TEXT("aircraft_1922_biplane_a"),-80.,{{0.,4.99,2.38}}},
        {TEXT("aircraft_1928_trimotor_a"),-54.,{{0.,7.44,2.62},{2.9,6.47,2.75},{-2.9,6.47,2.75}}},
        {TEXT("aircraft_1933_feeder_a"),-28.,{{2.35,4.14,1.68},{-2.35,4.14,1.68}}},
        {TEXT("aircraft_1962_commuter_a"),6.,{{4.3,5.07,3.67},{-4.3,5.07,3.67}}},
        {TEXT("aircraft_1922_biplane_a"),38.,{{0.,4.99,2.38}}},
        {TEXT("aircraft_1933_feeder_a"),62.,{{2.35,4.14,1.68},{-2.35,4.14,1.68}}}};
    for(const FCraft& C:Row) {
        const FString Id=FString(TEXT("aircraft/"))+C.Id;
        const FVector At(X+C.X,Y+33.,Z+.1);
        const double Heading=-90.;
        Place(Id,At,Heading);
        const FRotator Turn(0.,Heading-90.,0.);
        for(const FVector& P:C.Props) Place(Id+TEXT("_prop"),At+Turn.RotateVector(P),Heading,1.,false);
        if(FString(C.Id).Contains(TEXT("1962"))) {
            Place(Id+TEXT("_gear_main_r"),At+Turn.RotateVector({4.3,1.27,3.27}),Heading,1.,false); Place(Id+TEXT("_gear_main_l"),At+Turn.RotateVector({-4.3,1.27,3.27}),Heading,1.,false);
            Place(Id+TEXT("_gear_nose"),At+Turn.RotateVector({0.,9.9,1.25}),Heading,1.,false);
        }
    }
    Centre(TEXT("prop/prop_air_fuel_a"),X-12.,Y+40.,Z+.1,0.); Centre(TEXT("prop/prop_air_tug_a"),X+24.,Y+38.,Z+.1,-60.); Centre(TEXT("prop/prop_air_cart_a"),X+24.,Y+42.5,Z+.1,-60.);
    Centre(TEXT("prop/prop_air_stairs_a"),X+51.,Y+38.,Z+.1,0.); Centre(TEXT("prop/prop_air_uld_a"),X+76.,Y+42.,Z+.1,0.); Centre(TEXT("prop/prop_air_uld_a"),X+79.,Y+42.,Z+.1,0.);
    for(int i=0;i<4;i++) { const double Lx=X-72.+i*48.; Centre(TEXT("prop/prop_air_floodlight_a"),Lx,Y+45.5,Z,-90.,1.,true); Lantern({Lx,Y+44.85,Z+18.3},FLinearColor(1.f,.93f,.82f),5600.,1.); }
    for(int i=0;i<8;i++) if(Roomy(X-30.+i*9.,Y+45.5,.8)) Pawn->AddFolk(EFigure::Travel,i*3,X-30.+i*9.,Y+45.,Z+.1,-90.,i%2?8.:0.);
    Motor(4,X+40.,Y+43.5,Z+.1,180.,2); Motor(2,X-92.,Y+40.,Z+.1,90.,0);
    for(int i=0;i<3;i++) Pawn->AddFolk(EFigure::Crew,i*5,X-66.+i*46.,Y+40.5,Z+.1,-90.,0.,true);
    for(int i=0;i<6;i++) Pawn->Game.AddBarrel(X-17.+(i%3)*1.1,Y+39.+(i/3)*1.1);
    Pawn->Game.AddPickup(Item::Star,X-67.,Y+40.,Z+1.4);
    AirShow();
    WerfField(); Kleed();
}
