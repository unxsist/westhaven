// The fishing harbour at the pier: planks on posts, ropes and lamps, the net crane at its end, two cutters he can walk aboard over a plank, the stall with
// fish and chips, and the red boat house where a dragon boat is being built. What moves (the net, what comes up in it, who lives below) is in IslandVangst.cpp
// and drawn by IslandVisserShow.cpp; the models are made by Tools/werf/visser.py. Part of IslandWorld.cpp.

void FIslandBuilder::FishingHarbour()
{
    using V=Vangst; auto& G=Pawn->Game; auto& Show=Pawn->WerfShow.Visser; const TCHAR* const Kit=TEXT("Werf");
    constexpr double Z=V::Deck,Y0=85.,Unit=93./16.; const double X=PierX;
    const auto Spot=[&](UInstancedStaticMeshComponent* Row,double Px,double Py,double Pz,double Heading,FVector Scale=FVector(1.)) { return Row?Row->AddInstance(FTransform(FRotator(0.,Heading,0.),FVector(Px,Py,Pz)*100.,Scale)):-1; };
    const auto Loose1=[&](const TCHAR* Name) { auto* One=KitPiece(nullptr,Kit,Name,FVector::ZeroVector,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); One->SetVisibility(false); } return One; };

    // ---- The pier, and beside it the yard of the boat house.
    if(auto* Row=KitRow(Kit,TEXT("PierVak"))) {
        for(int i=0;i<16;i++) Spot(Row,X,Y0+i*Unit,Z,0.,FVector(1.,Unit/6.,1.));
        for(int i=0;i<3;i++) Spot(Row,X-20.45+i*5.15,111.,Z-.012,-90.,FVector(1.,5.15/6.,1.));
    }
    G.walls.push_back({X,131.5,5.,46.5,Z,Z-.54,true}); G.walls.push_back({X-12.7,111.,7.75,5.05,Z,Z-.54,true});
    Mark(X,131.5,6.,48.,0.,3); Mark(X-12.7,111.,9.,6.,0.,3);
    // Ropes where the ground falls away, open at the yard; past them nothing stands between him and a jump into the water.
    if(auto* Row=KitRow(Kit,TEXT("PierTouw"),260.f)) for(double S:{-1.,1.}) for(int i=1;i<7;i++) {
        const double Y=Y0+i*Unit; if(S<0. && i>2 && i<6) continue;
        Spot(Row,X+S*4.62,Y,Z,0.,FVector(1.,Unit/6.,1.)); G.walls.push_back({X+S*4.62,Y+Unit*.5,.08,Unit*.5,Z+1.02,Z-.5});
    }
    // Lamps by turns, with bulbs from one to the other.
    if(auto* Row=KitRow(Kit,TEXT("PierLamp"),0.f)) {
        FVector Last=FVector::ZeroVector;
        for(int i=0;i<8;i++) {
            const double S=i%2?1.:-1.,Y=88.+i*10.6; Spot(Row,X+S*4.5,Y,Z,S>0.?180.:0.); Wall(X+S*4.5,Y,.26,.26,Z+3.4);
            const FVector Head(X+S*3.62,Y,Z+3.12); Lantern(Head,FLinearColor(1.f,.80f,.50f),900.,.42);
            if(i) Garland(Last,Head+FVector(0.,0.,.32),.55,true); Last=Head+FVector(0.,0.,.32);
        }
    }
    for(int i=0;i<5;i++) for(double S:{-1.,1.}) if(!(S>0. && (i==2 || i==0)) && !(S<0. && i==1)) Mooring(X+S*4.72,130.5+i*8.6,Z,i*2+(S>0.?1:0),S>0.?180.:0.);

    // ---- The crane with the net at the end, its two winches, and everything that may hang in it.
    KitPiece(nullptr,Kit,TEXT("VangstMast"),{X,V::MastY,Z},90.); Wall(X,V::MastY,.8,.8,Z+4.3);
    for(int k=0;k<2;k++) { const double Wx=X+(k?V::WinchX:-V::WinchX); KitPiece(nullptr,Kit,TEXT("VangstLier"),{Wx,V::WinchY,Z},0.); Wall(Wx,V::WinchY,.84,.92,Z+1.15); if((Show.Crank[k]=Loose1(TEXT("VangstSlinger")))) Show.Crank[k]->SetVisibility(true); }
    if((Show.Arm=Loose1(TEXT("VangstArm")))) Show.Arm->SetVisibility(true);
    Show.Rope=Loose1(TEXT("VangstTouw")); Show.Net=Loose1(TEXT("VangstNet")); Show.Wide=Loose1(TEXT("VangstNetOpen"));
    Show.Boot=Loose1(TEXT("VangstLaars")); Show.Crab=Loose1(TEXT("VangstKrab")); Show.Chest=Loose1(TEXT("VangstKist")); Show.Lid=Loose1(TEXT("VangstDeksel")); Show.Bike=Loose1(TEXT("VangstFiets")); Show.Duck=Loose1(TEXT("SterEend"));
    Show.Head=Loose1(TEXT("OctoKop")); for(int k=0;k<2;k++) Show.Eye[k]=Loose1(TEXT("OctoOog"));

    // ---- What lies about there: nets that dry, lobster pots, boxes, life belts.
    KitPiece(nullptr,Kit,TEXT("NettenRek"),{X+4.05,134.2,Z},90.); Wall(X+4.05,134.2,.5,5.4,Z+2.1);
    if(auto* Row=KitRow(Kit,TEXT("Kreeftkorf"),160.f)) { for(int i=0;i<9;i++) Spot(Row,X+4.1-.06*(i%2),141.2+(i%4)*.63,Z+.46*(i/4),i*3.-4.); Wall(X+4.1,142.1,.95,2.6,Z+1.3); }
    if(auto* Row=KitRow(Kit,TEXT("Viskist"),160.f)) { const int Tints[]={0x2f7fd0,0xe4572e,0xf3b61f}; (void)Tints; for(int i=0;i<6;i++) Spot(Row,X-4.0+.05*(i%3),146.6+(i%3)*.66,Z+.27*(i/3),i*5.-8.); Wall(X-4.,147.3,.85,2.,Z+.55); }
    if(auto* Row=KitRow(Kit,TEXT("Reddingspaal"),300.f)) for(int k=0;k<3;k++) { const double S=k%2?1.:-1.,Y=k==0?129.4:k==1?158.4:170.6; Spot(Row,X+S*4.62,Y,Z,S>0.?180.:0.); Wall(X+S*4.62,Y,.3,.3,Z+2.); }

    // ---- Two cutters with eyes on their bows, a plank from the pier to each of them.
    const int Hulls[]={0x2f7fd0,0x2f9d6a};
    for(int k=0;k<2;k++) {
        const double S=k?1.:-1.,Kx=X+S*9.6,Ky=k?150.:139.; const auto On=[&](double Along,double Aside,double Hx,double Hy,double Top,double Low,bool bDeck) { G.walls.push_back({Kx-Aside,Ky+Along,Hy,Hx,Top,Low,bDeck}); };
        if(auto* Hull=KitPiece(nullptr,Kit,TEXT("Kotter"),{Kx,Ky,0.},90.)) if(auto* Skin=PlekSkin(Hull,TEXT("laknieuw"))) { (void)Skin; Hull->SetCustomPrimitiveDataFloat(0,Pigment(Hulls[k]).R); Hull->SetCustomPrimitiveDataFloat(1,Pigment(Hulls[k]).G); Hull->SetCustomPrimitiveDataFloat(2,Pigment(Hulls[k]).B); }
        // The deck as it is drawn: low in the middle, up to the bow. {middle, half its length, half its width, height}
        static constexpr double Planks[][4]={{-6.3,.8,2.,.85},{-4.,1.5,2.3,.73},{-1.25,1.25,2.35,.71},{.75,.75,2.3,.81},{2.1,.6,2.25,.92},{3.1,.4,2.1,1.06},{3.85,.35,1.95,1.20},{4.6,.4,1.75,1.34},{5.4,.4,1.4,1.55},{6.15,.35,1.05,1.76},{6.8,.3,.65,1.97}};
        for(const auto& D:Planks) On(D[0],0.,D[1],D[2],D[3],-2.,true);
        On(-4.45,0.,1.7,1.3,3.3,.6,true); On(-1.6,0.,.14,.14,7.4,.6,false); On(-.4,0.,.24,.62,1.6,.6,false);
        const double Py=Ky-2.1; KitPiece(nullptr,Kit,TEXT("Loopplank"),{X+S*4.98,Py,Z},S>0.?0.:180.);
        G.stairs.push_back({X+S*4.9,Py,Z,X+S*8.68,Py,.78,.5}); Mark(Kx,Ky,4.,9.,90.,3);
        Lantern({Kx,Ky-1.6,7.55},FLinearColor(1.f,.90f,.68f),700.,.4); Lantern({Kx,Ky-2.6,2.4},FLinearColor(1.f,.74f,.42f),240.,.3);
        Pawn->AddFolk(EFigure::Angler,k*3+1,Kx-S*.6,Ky+2.9,1.05,k?200.:-20.,0.,true);
    }

    // ---- The stall, and those who stand in front of it.
    KitPiece(nullptr,Kit,TEXT("Viskraam"),{X+11.5,99.,Ground},180.); Wall(X+11.55,99.,2.3,4.3,Ground+2.9); Lantern({X+11.2,99.,Ground+2.4},FLinearColor(1.f,.82f,.52f),1100.,.45);
    Pawn->AddFolk(EFigure::Town,7,X+8.9,98.1,Ground+.02,0.,0.,true); Pawn->AddFolk(EFigure::Kids,3,X+8.8,99.4,Ground+.02,10.,0.,true); Pawn->AddFolk(EFigure::Town,11,X+7.9,100.9,Ground+.02,-60.,0.,true);
    // On the pier itself: with a line over the edge, or on the way to the end.
    Pawn->AddFolk(EFigure::Angler,2,X+4.5,163.2,Z+.02,0.,0.,true); Pawn->AddFolk(EFigure::Angler,5,X-4.5,156.4,Z+.02,180.,0.,true); Pawn->AddFolk(EFigure::Town,4,X-1.8,93.,Z+.02,90.,34.); Pawn->AddFolk(EFigure::Kids,8,X+1.6,128.,Z+.02,90.,22.);

    // ---- The boat house: open towards the pier, and in there the dragon boat on its cradle.
    const double Hx=-439.,Hy=111.,F=Ground+.05;
    Put(Box,Concrete,{Hx,Hy,.4},{29.8,20.8,5.18}); KitPiece(nullptr,Kit,TEXT("Botenloods"),{Hx,Hy,Ground},0.); Mark(Hx,Hy,18.,13.,0.,3);
    G.walls.push_back({Hx,Hy,14.9,10.4,F,-3.,true});
    for(double S:{-1.,1.}) { G.walls.push_back({Hx,Hy+S*10.,14.65,.2,Ground+6.2,Ground-.5}); G.walls.push_back({Hx+14.6,Hy+S*8.6,.25,1.6,Ground+6.2,Ground-.5}); G.walls.push_back({Hx-3.5,Hy+S*9.25,5.55,.46,F+.88,Ground}); }
    G.walls.push_back({Hx-14.5,Hy,.2,10.1,Ground+8.,Ground-.5}); G.walls.push_back({Hx+14.55,Hy,.2,7.,Ground+11.,Ground+5.35});
    for(int i=0;i<10;i++) { const double Off=-9.63+i*2.14,Top=Ground+11.2-4.8*FMath::Abs(Off)/10.; G.walls.push_back({Hx,Hy+Off,15.2,1.07,Top,Top-.75,true}); }
    KitPiece(nullptr,Kit,TEXT("Werfboot"),{Hx-1.,Hy,Ground+.03},0.); G.walls.push_back({Hx-1.2,Hy,5.4,1.75,Ground+2.6,Ground+.9}); for(double U:{-4.,-.4,3.2}) G.walls.push_back({Hx-1.+U,Hy,.2,1.9,Ground+1.,Ground});
    for(double U:{-8.,-2.,4.,10.}) Lantern({Hx+U,Hy,Ground+4.8},FLinearColor(1.f,.82f,.55f),1000.,.34);
    for(int k=0;k<2;k++) {
        auto* L=Show.Shed[k]=Part<UPointLightComponent>(); L->SetRelativeLocation(FVector(Hx+(k?7.:-5.5),Hy+(k?2.5:-2.),Ground+5.6)*100.); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(210.f);
        L->SetAttenuationRadius(1450.f); L->SetSourceRadius(80.f); L->SetCastShadows(false); L->SetLightColor(FLinearColor(1.f,.86f,.64f)); L->SetVisibility(false);
    }
    Pawn->AddFolk(EFigure::Crew,3,Hx+1.4,Hy+3.1,F,-100.,0.,true); Pawn->AddFolk(EFigure::Crew,6,Hx-5.2,Hy-3.2,F,80.,0.,true); Pawn->AddFolk(EFigure::Crew,9,Hx-2.,Hy+8.2,F,90.,0.,true); Pawn->AddFolk(EFigure::Kids,5,Hx+9.4,Hy-2.2,F,170.,0.,true);
}
