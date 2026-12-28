// The platform at sea: a deck of green steel on four yellow legs, a drilling tower he can climb with a big red button, a house for the
// crew with an orange lifeboat, the old plant with its flame, a crane and containers. The models and what carries him come from
// Tools/plek/rig.py (IslandBoor.inl); the drilling is in IslandPlekRig.cpp.
void FIslandBuilder::Platform()
{
    using namespace boor_;
    const TCHAR* const Kit=plekkit::Kit;
    auto& G=Pawn->Game;
    auto& Show=Pawn->Plek;
    const double Rx=RigX, Ry=RigY, Top=RigDeck;
    const size_t Before=G.walls.size();
    Furnish(BoorInside,Kit);
    const FVector Tower(Rx+TowerX,Ry+TowerY,Top);
    Show.DrillBlock=KitPiece(nullptr,Kit,TEXT("OKop"),Tower+FVector(0.,0.,21.),0.);
    Show.DrillPipe=KitPiece(nullptr,Kit,TEXT("OBuis"),Tower+FVector(0.,0.,21.),0.);
    if(auto* Bulbs=KitPiece(nullptr,Kit,TEXT("OLicht"),Tower,0.)) { Bulbs->SetCastShadow(false); Bulbs->SetAffectDynamicIndirectLighting(false); Show.DrillLamps=PlekSkin(Bulbs,TEXT("brugbol")); }
    // A whole plant on the west half, with its own flare. A tower crane unloads on the east side.
    Centre(TEXT("building/industry_refinery_1970_a"),Rx-21.,Ry,Top+.05,90.,.55,false);
    // (Round it stood one block of 20 by 20 by 14 metres: he flew into nothing above the tanks, and a helicopter set itself down on it in the air. Its own walls are measured, IslandCuts.inl.)
    Pawn->Torches.Add(FVector(Rx-21.+8.7,Ry-8.8,Top+23.4));
    Pawn->Galas.Add({FVector(Rx-21.+8.7,Ry-8.8,Top+26.),FLinearColor(1.f,.5f,.16f),9000.f,90.f,0});
    Pawn->Galas.Add({Tower+FVector(9.,9.,8.),FLinearColor(1.f,.86f,.66f),5200.f,56.f,0});
    Pawn->Galas.Add({FVector(Rx,Ry,Top-14.),FLinearColor(1.f,.84f,.6f),5200.f,60.f,0});
    // Every lamp hangs on something: the drill tower, the house, the stack of containers and the crane.
    Lantern({Rx-19.9,Ry-14.7,Top+9.2},FLinearColor(1.f,.78f,.5f),3600.,.5); Lantern({Rx-21.,Ry+14.15,Top+6.7},FLinearColor(1.f,.78f,.5f),3600.,.5);
    Lantern({Rx+27.3,Ry-21.,Top+6.},FLinearColor(.95f,.97f,1.f),3000.,.5); Lantern({Rx+28.,Ry+16.62,Top+5.75},FLinearColor(.95f,.97f,1.f),3000.,.5);
    Centre(TEXT("prop/prop_site_crane_1960_a"),Rx+28.,Ry+16.,Top,0.,.6);
    for(int i=0;i<4;i++) G.AddBarrel(Rx+17.+(i%2)*1.1,Ry+18.+(i/2)*1.1,1.,Top);
    if(auto* Jib=Solo(nullptr,TEXT("prop/prop_site_crane_1960_a_jib"),{Rx+28.,Ry+16.,Top+17.4},90.,.5)) Pawn->Jibs.Add(Jib);
    Centre(TEXT("building/container_stack_1975_a"),Rx+14.,Ry-18.5,Top,0.,.8); Centre(TEXT("building/container_stack_1975_b"),Rx+24.,Ry-18.5,Top,0.,.8);
    Centre(TEXT("prop/load_tank_a"),Rx+3.,Ry+18.,Top,0.); Centre(TEXT("prop/load_drums_a"),Rx+8.,Ry+18.,Top,0.); Centre(TEXT("prop/prop_quay_crates_a"),Rx+13.,Ry+19.,Top,0.);
    for(int i=0;i<6;i++) Pawn->Folk[Pawn->AddFolk(EFigure::Crew,i,Rx-(i?4.:7.6)+i*5.,Ry+(i%2?13.:-12.),Top+.04,i*70.,0.,i%2==0)].bDeck=true;
    if(!KitPiece(nullptr,TEXT("Werf"),TEXT("BoorHeli"),{Rx+8.,Ry,Top},0.)) if(auto* Landing=Piece(nullptr,TEXT("SM_Helipad"))) Landing->SetRelativeLocation(Point(Rx+8.,Ry,Top+.03));
    // Plons, the lifeboat on its slide over the edge, the gantry that fetches it back, and the two valves of the flame (Tools/werf/boor.py, IslandRedding.h).
    {
        using R=Redding; const TCHAR* const Yard=TEXT("Werf"); auto& Boat=Pawn->WerfShow.Plons; const double Lx=Rx+R::LieX,Ly=Ry+R::LieY;
        const auto Loose=[&](const TCHAR* Name,const FVector& At,double Turn=0.) { auto* One=KitPiece(nullptr,Yard,Name,At,Turn); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); } return One; };
        const auto Hidden=[&](const TCHAR* Name) { auto* One=Loose(Name,FVector::ZeroVector); if(One) One->SetVisibility(false); return One; };
        KitPiece(nullptr,Yard,TEXT("BoorHelling"),{Lx,Ly,Top},0.);
        G.walls.push_back({Lx-5.25,Ly,1.25,1.75,Top+R::Platform,Top+R::Platform-.25,true});
        G.stairs.push_back({Lx-5.28,Ly+1.75+33.*.262,Top,Lx-5.28,Ly+1.75,Top+R::Platform,.72});
        G.stairs.push_back({Lx-3.93,Ly,Top+R::LieZ+1.10,Lx+7.97,Ly,Top+R::LieZ-6.63,1.25});                       // without the boat it is a slide for whoever dares
        for(double S:{-1.,1.}) { G.walls.push_back({Lx-5.25,Ly+S*1.72,S>0.?.35:1.25,.05,Top+R::Platform+1.1,Top+R::Platform-.2}); G.walls.push_back({Lx-4.02,Ly+S*1.25,.05,.45,Top+R::Platform+1.1,Top+R::Platform-.2}); for(double X:{-3.4,2.9}) Wall(Lx+X,Ly+S*3.55,.5,.5,Top+4.); }
        G.walls.push_back({Lx-6.47,Ly,.05,1.75,Top+R::Platform+1.1,Top+R::Platform-.2});
        Boat.Boat=Loose(TEXT("BoorBoot"),{Lx,Ly,Top+R::LieZ}); Boat.Cat=Loose(TEXT("BoorKat"),{Lx,Ly,Top+R::Beam}); Boat.Hook=Hidden(TEXT("BoorHaak")); Boat.Rope=Hidden(TEXT("KraanKabel"));
        for(int k=0;k<3;k++) { const FVector At(Lx-.22,Ly-2.37,Top+4.2+.7*k); KitPiece(nullptr,Yard,TEXT("BoorLamp"),At,0.); if((Boat.Glow[k]=Loose(k==2?TEXT("BoorGloei1"):TEXT("BoorGloei0"),At))) { Boat.Glow[k]->SetVisibility(false); Boat.Glow[k]->SetCastShadow(false); } }
        for(int k=0;k<2;k++) { const FVector At(Rx+R::ValveX[k],Ry+R::ValveY[k],Top); KitPiece(nullptr,Yard,TEXT("BoorKraan"),At,0.); Boat.Wheel[k]=Loose(TEXT("BoorWiel"),At+FVector(.35,0.,1.45)); Wall(At.X,At.Y,.8,.8,Top+1.5); Lantern(At+FVector(0.,0.,1.52),FLinearColor(1.f,.80f,.50f),700.,.24); }
        for(int k=0;k<3;k++) Boat.Ducks[k]=Hidden(TEXT("SterEend")); Boat.Octo=Hidden(TEXT("OctoKop")); for(int k=0;k<2;k++) Boat.OctoEye[k]=Hidden(TEXT("OctoOog")); Boat.Crab=Hidden(TEXT("VangstKrab"));
        Pawn->Galas.Add({FVector(Lx,Ly-3.,Top+9.),FLinearColor(1.f,.86f,.66f),4200.f,40.f,0});
    }
    // What stands on the deck stops nobody who sails under it. The legs do.
    for(size_t i=Before;i<G.walls.size();i++) G.walls[i].low=FMath::Max(G.walls[i].low,Top-2.4);
    for(double S:{-1.,1.}) for(double E:{-1.,1.}) Wall(Rx+S*26.,Ry+E*18.,4.6,4.6,Top-2.);
    Label(TEXT("BOOREILAND"),{Rx,Ry-24.13,Top-1.3},1.5,-90.,White);
    Label(TEXT("BOOREILAND"),{Rx,Ry+24.13,Top-1.3},1.5,90.,White);
    Label(TEXT("BOOREILAND"),{Rx+33.13,Ry,Top-1.3},1.5,0.,White);
    G.AddPickup(Item::Star,Rx+2.,Ry+12.,Top+1.4);
    G.AddPickup(Item::Star,Rx-16.,Ry,Top+39.);
    G.AddPickup(Item::Ring,Rx+70.,Ry,Top+14.,0.);
}
