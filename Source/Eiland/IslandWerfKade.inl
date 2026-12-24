// The container port, what stands still of it: the quay with its wall, rails and paint, the ship De Dikke Dolfijn, the feet of the cranes, stacks of boxes with
// animals on them (three of them to climb, with a chute down), the hall that looks through things, a box full of ducks, the gate. What drives, lifts and swings is in
// IslandWerf.cpp and drawn in IslandWerfShow.cpp. Measures from the edge of the quay (x) and the middle of the port (y). Part of IslandWorld.cpp.
#include "IslandSchip.inl"
#include "IslandKade.inl"

void FIslandBuilder::Harbour()
{
    using namespace werfgrond;
    auto& G=Pawn->Game; auto& Show=Pawn->WerfShow; const TCHAR* const Kit=TEXT("Werf");
    FRandomStream Luck(3317);
    const double Y=PortY,E=PortEdge,Z=3.09;
    const auto At=[&](double U,double V,double Up=0.) { return FVector(E+U,Y+V,Z+Up); };
    const auto Spot=[&](UInstancedStaticMeshComponent* Row,double U,double V,double Up,double Heading,double Scale=1.) { if(Row) Row->AddInstance(FTransform(FRotator(0.,Heading,0.),At(U,V,Up)*100.,FVector(Scale))); };

    // ---- Ground and wall, rails, bollards, paint.
    Put(Box,Kade,{E+77.,Y,Z-.2},{154.,430.,.4}); Mark(E+77.,Y,78.,216.,0.,3);
    Put(Box,0x6d7073,{E+1.05,Y,Z-5.1},{2.,430.,9.8});
    if(auto* Row=KitRow(Kit,TEXT("Kademuur"))) for(int i=0;i<33;i++) Spot(Row,0.,-204.8+i*12.8,0.,0.);
    for(double S:{-1.,1.}) Put(Box,Concrete,{E-.05,Y+S*213.1,Z-.47},{1.36,3.7,.96});
    Wall(E-.36,Y,.78,430.,Z+.01);
    if(auto* Row=KitRow(Kit,TEXT("KraanRail"),500.f)) { for(int i=0;i<35;i++) for(double U:{3.4,17.4}) Spot(Row,U,-204.+i*12.,0.,0.); Row->SetCastShadow(false); }
    if(auto* Row=KitRow(Kit,TEXT("Bolder"),400.f)) for(int i=0;i<17;i++) { const double V=-204.+i*25.6; Spot(Row,1.6,V,0.,0.); Wall(E+1.6,Y+V,.74,.74,Z+.7); }
    if(auto* Stripes=KitPiece(nullptr,Kit,TEXT("VerfKade"),At(0.,0.),0.)) { Stripes->SetCastShadow(false); Stripes->SetCustomPrimitiveDataFloat(7,0.f); }

    // ---- The ship, and two barges of the inland waters before and behind it.
    Furnish(SchipInside,Kit);
    Place(TEXT("ship/ship_motorbarge_1965_a"),{E-6.,Y+138.,0.},90.); Place(TEXT("ship/ship_motorbarge_1965_a_covers"),{E-6.,Y+138.,0.},90.,1.,false);
    Place(TEXT("ship/ship_containerbarge_1990_a"),{E-7.,Y-146.,0.},-90.); Place(TEXT("ship/ship_containerbarge_1990_a_boxes"),{E-7.,Y-146.,0.},-90.,1.,false);

    // ---- The cranes. Two work by themselves; the third is Gerrit the giraffe, and his.
    for(int k=0;k<3;k++) {
        Show.Crane[k]=KitPiece(nullptr,Kit,k==2?TEXT("KraanGiraf"):TEXT("Kraan"),At(10.,k==0?-58.:k==1?-6.:46.),0.);
        if(Show.Crane[k] && k<2) for(const TCHAR* Slot:{TEXT("lak"),TEXT("laknieuw")}) if(auto* Skin=PlekSkin(Show.Crane[k],Slot)) Skin->SetVectorParameterValue(TEXT("Tint"),Pigment(k?0xd9482b:0x2f7fd0));
        Pawn->Galas.Add({At(2.,k==0?-58.:k==1?-6.:46.,27.5),FLinearColor(1.f,.93f,.80f),6400.f,54.f,0});
    }

    // ---- Boxes. Every one brings its own colour; what is on its side is one of four animals.
    const int Colours[]={0xe4572e,0x2f7fd0,0xf3b61f,0x5b9a3c,0x8a4fbf,0xe8559a,0x17a2b8,0xf2711c,0x74899a,0x2f9d8f,0xb5432a,0x35558c};
    UInstancedStaticMeshComponent* Rows[6]; const TCHAR* const Kinds[]={TEXT("Bak0"),TEXT("Bak1"),TEXT("Bak2"),TEXT("Bak3"),TEXT("BakKoel"),TEXT("BakTank")};
    for(int k=0;k<6;k++) { Rows[k]=KitRow(Kit,Kinds[k]); if(Rows[k]) Rows[k]->SetNumCustomDataFloats(3); }
    const auto Crate=[&](double X,double Yy,double Up,double Heading,int Kind=-1) {
        const int k=Kind>=0?Kind:Luck.FRand()<.06?5:Luck.FRand()<.10?4:Luck.RandRange(0,3); auto* Row=Rows[k]; const FLinearColor C=Pigment(k==5?0x35558c:Colours[Luck.RandRange(0,11)]); if(!Row) return;
        const int i=Row->AddInstance(FTransform(FRotator(0.,Heading+(Luck.FRand()<.5?180.:0.)+Luck.FRandRange(-.25f,.25f),0.),FVector(X,Yy,Up)*100.));
        Row->SetCustomDataValue(i,0,C.R,false); Row->SetCustomDataValue(i,1,C.G,false); Row->SetCustomDataValue(i,2,C.B,false);
    };
    constexpr double High=2.59;
    const auto Stack=[&](double U,double V,int N) { for(int h=0;h<N;h++) Crate(E+U+Luck.FRandRange(-.04f,.04f),Y+V+Luck.FRandRange(-.05f,.05f),Z+h*High,90.); Wall(E+U,Y+V,2.46,12.2,Z+N*High); };
    // The rows of the carriers: one high, with an open place where its own box stands.
    for(double V:{-126.,-112.,-98.,-70.,-56.}) Stack(44.,V,1);
    for(double V:{-118.,-104.,-90.,-62.,-48.}) Stack(64.,V,1);
    for(double V:{28.,42.,70.,84.}) Stack(44.,V,1);
    for(double V:{22.,36.,50.,78.}) Stack(64.,V,1);
    // The high stacks behind them, with streets between, wide enough for a lorry and good for hide and seek. Not all full: from one street he sees the next.
    const double Lines[]={78.,80.6,92.,94.6,97.2,108.4};
    for(int c=0;c<6;c++) for(int j=0;j<22;j++) {
        const double V=-196.+j*13.; if(j%5==4 || (c<2 && V>56.) || V>90.) continue;
        const bool Fork=c==5 && (FMath::Abs(V+70.)<18. || FMath::Abs(V-80.)<18.);
        const double Wave=.5+.5*FMath::Sin(j*.9+c*1.7); int N=1+int(Wave*2.4+Luck.FRand()*1.3); if(Luck.FRand()<.13) N=0; if(Fork) N=FMath::Min(N,1);
        if(N) Stack(Lines[c],V,N);
    }
    for(const auto& One:{FVector(78.,118.8,1.),FVector(78.,106.45,2.),FVector(78.,94.1,3.)}) for(int h=0;h<int(One.Z);h++) Crate(E+One.X,Y+One.Y,Z+h*High,90.,(h+int(One.Z))%4);       // these he can climb
    Stack(80.6,112.5,2); Stack(80.6,99.5,3); Stack(80.6,86.5,2);
    // On the ship: on the hatch between the holds, and in the holds beside the one that the crane empties.
    for(int c=0;c<6;c++) for(int b=0;b<3;b++) {
        const int N=1+int(1.4+1.3*FMath::Sin(c*1.3+b*2.1)+Luck.FRand()); const double X=E-13.-6.5+c*2.6,V=-44.6+b*12.55;
        for(int h=0;h<N;h++) Crate(X,Y+V,schip_::Hatch+h*High,90.);
        Wall(X,Y+V,2.46,12.2,schip_::Hatch+N*High);
    }
    for(double V:{-58.,-6.}) for(int c:{-2,-1,1,2}) { const int N=c==-2 || c==2?1:2; for(int h=0;h<N;h++) Crate(E-13.+c*2.55,Y+V,schip_::HoldFloor+h*High,90.); Wall(E-13.+c*2.55,Y+V,2.46,12.2,schip_::HoldFloor+N*High); }

    // ---- The steps, the chute, the box full of ducks.
    Furnish(KadeInside,Kit);
    for(int i=0;i<16;i++) { const double U=kade_::ToyX-4.3+(i/3)*.92,V=kade_::ToyY-.62+(i%3)*.62; Show.Ducks.Add(G.AddProp(Toy::Duck,E+U,Y+V,2.6+i*.5,.62+.1*(i%3),-1,Z+.17)); }

    // ---- The hall that looks through things, with its great screen towards the south.
    KitPiece(nullptr,Kit,TEXT("Scanhal"),At(34.,Werf::HallY),0.); if(auto* One=KitPiece(nullptr,Kit,TEXT("Slierten"),At(34.,Werf::HallY),0.)) One->SetCastShadow(false);
    const TCHAR* const Pictures[]={TEXT("InhoudBeer"),TEXT("InhoudDino"),TEXT("InhoudEend"),TEXT("InhoudBanaan"),TEXT("Rontgen"),TEXT("InhoudAuto")};
    for(int k=0;k<6;k++) if(auto* One=Show.Seen[k]=KitPiece(nullptr,Kit,Pictures[k],At(34.,Werf::HallY+13.6,10.4),0.)) { One->SetCastShadow(false); One->SetCustomPrimitiveDataFloat(7,0.f); One->SetVisibility(false); }
    for(double S:{-1.,1.}) {
        Wall(E+34.+S*4.6,Y+Werf::HallY,.34,26.,Z+9.7);
        for(double V:{-13.,13.}) Wall(E+34.+S*3.5,Y+Werf::HallY+V,2.3,.4,Z+9.7);
        for(double V:{-4.,0.,4.}) Wall(E+34.+S*2.75,Y+Werf::HallY+V,.42,.6,Z+5.4);
        Lantern(At(34.+S*1.4,Werf::HallY+(S>0.?6.:-6.),5.),FLinearColor(.62f,1.f,.82f),900.,.3);
    }
    G.walls.push_back({E+34.,Y+Werf::HallY,4.8,13.3,Z+9.95,Z+5.42});
    Pawn->Galas.Add({At(34.,Werf::HallY+17.,10.),FLinearColor(.45f,1.f,.85f),1500.f,22.f,0});

    // ---- The gate: two stacks with a box across, letters on top, a barrier that opens by itself.
    for(double S:{-1.,1.}) { for(int h=0;h<2;h++) Crate(E+58.+S*5.8,Y+207.,Z+h*High,90.,h?0:2); Wall(E+58.+S*5.8,Y+207.,2.46,12.2,Z+2.*High); }
    Crate(E+58.,Y+207.,Z+2.*High,0.,1); G.walls.push_back({E+58.,Y+207.,6.1,1.23,Z+3.*High,Z+2.*High-.02});
    KitPiece(nullptr,Kit,TEXT("PoortLetters"),At(58.,208.05,3.*High),0.);
    Lantern(At(58.,207.,2.*High-.3),FLinearColor(1.f,.86f,.6f),1400.,.35);
    for(int k=0;k<2;k++) { const double U=k?62.1:53.9,V=k?201.9:200.7; KitPiece(nullptr,Kit,TEXT("SlagboomPaal"),At(U,V),k?180.:0.); Show.Arm[k]=KitPiece(nullptr,Kit,TEXT("Slagboom"),At(U,V,1.05),k?180.:0.); Wall(E+U,Y+V-(k?-.2:.2),.42,.42,Z+1.2); }

    // ---- High lamps, the sheds and what is parked.
    if(auto* Row=KitRow(Kit,TEXT("Mast"))) for(const FVector2D& P:{FVector2D(27.2,-150.),FVector2D(27.2,98.),FVector2D(87.,-150.),FVector2D(128.,-10.),FVector2D(87.,132.),FVector2D(128.,150.)}) {
        Spot(Row,P.X,P.Y,0.,0.,1.4); Wall(E+P.X,Y+P.Y,1.5,1.5,Z+26.); Pawn->Galas.Add({At(P.X,P.Y,26.),FLinearColor(1.f,.93f,.80f),7600.f,64.f,0});
    }
    Centre(TEXT("building/warehouse_1880_quay_a"),E+139.,Y-70.,Ground,180.); Centre(TEXT("building/warehouse_1880_quay_a"),E+139.,Y-46.,Ground,180.); Centre(TEXT("building/unit_1965_light_a"),E+139.,Y+90.,Ground,180.);
    for(int i=0;i<9;i++) Motor(i%4==3?3:i%2,E+(i%2?128.:86.4),Y-186.5+(i+2)*27.,Z,i%3?180.:0.,i);
    Welcome(TEXT("CONTAINERHAVEN"),E+144.,Y+196.,Ground,90.,0x123a66,1.7);
    Street({{1460.,-91.},{1460.,-172.}},12.,Road,true);
    for(int i=0;i<10;i++) G.AddProp(i%2?Toy::Barrel:Toy::Box,E+24.+(i%3)*2.,Y+150.+(i/3)*2.2,i*.7,1.2);
    for(int i=0;i<9;i++) G.AddBarrel(E+121.+(i%3)*1.1,Y+18.+(i/3)*1.1);
    for(int i=0;i<4;i++) G.AddBarrel(E+24.+(i%2)*1.1,Y+137.+(i/2)*1.1);
    for(int i=0;i<8;i++) G.AddProp(Toy::Cone,E+50.+(i%2)*13.4,Y+196.-(i/2)*9.,0.,1.);
    for(const FVector2D& P:{FVector2D(27.6,-196.),FVector2D(30.4,-201.2),FVector2D(71.6,-201.2),FVector2D(74.2,-196.),FVector2D(74.2,-162.),FVector2D(71.6,-156.8),FVector2D(44.6,-161.3),FVector2D(60.4,-161.3),FVector2D(44.6,-196.7),FVector2D(60.4,-196.7)}) G.AddProp(Toy::Cone,E+P.X,Y+P.Y,0.,1.);          // round the painted road
    if(auto* Row=KitRow(Kit,TEXT("Blok"),120.f)) for(int i=0;i<6;i++) Spot(Row,21.6+(i%2)*.8,-34.+i*.7,.004,i*37.);

    // ---- To find and to fly through.
    G.AddPickup(Item::Star,E+54.,Y-25.,Z+1.3); G.AddPickup(Item::Star,E-13.,Y+20.,34.); G.AddPickup(Item::Star,E+104.,Y+90.,Z+1.3);
    G.AddPickup(Item::Ring,E+34.,Y-40.,Z+1.8,PI*.5); G.AddPickup(Item::Ring,E+34.,Y+70.,Z+1.8,PI*.5); G.AddPickup(Item::Pad,E+34.,Y-190.,Ground,PI*.5);

    // ---- Men at work, and who comes to look.
    const auto Man=[&](double U,double V,double Heading,int Which,double Reach=0.,bool Act=true,double Up=.01) { Pawn->AddFolk(EFigure::Crew,Which,E+U,Y+V,Z+Up,Heading,Reach,Act); };
    Man(24.2,-66.,150.,1); Man(23.2,-65.2,200.,4); Man(24.4,8.,190.,7); Man(38.9,6.,180.,2); Man(28.2,16.,20.,5,9.,false); Man(52.,-30.,90.,8,14.,false); Man(20.9,38.5,120.,3); Man(55.4,196.5,70.,6);
    Man(-3.4,-30.,-90.,9,12.,false,schip_::Deck-Z); Man(-16.,58.,-60.,2,0.,true,schip_::Hatch-Z); Man(-12.,-75.,-90.,10,0.,true,6.2-Z);
    Pawn->AddFolk(EFigure::Guard,1,E-13.+2.9,Y+78.4,schip_::BridgeZ,-90.,0.,true);                                              // the captain
    for(int k=0;k<4;k++) Pawn->AddFolk(k%2?EFigure::Kids:EFigure::Town,k*3+1,E+88.+k*1.5,Y+171.+(k%2)*2.,Z+.01,40.+k*70.,k==0?6.:0.,true);
    // What moves gets no wall of its own where it was put down (IslandSolids.inl).
    for(auto* One:{Show.Crane[2],Show.Arm[0],Show.Arm[1]}) if(One) One->ComponentTags.Add(TEXT("Zacht"));
    for(auto* One:Show.Seen) if(One) One->ComponentTags.Add(TEXT("Zacht"));
}
