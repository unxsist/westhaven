// The airfield, what stands still of it: asphalt and concrete with their paint, the hall with its bridge, the stand of the plane, the scales, the fence, the
// lamps, the people. The models come from Tools/werf; what drives and flies is in IslandWerf.cpp and drawn in IslandWerfShow.cpp. Part of IslandWorld.cpp.
#include "IslandHal.inl"

void FIslandBuilder::WerfField()
{
    using namespace werfgrond;
    const TCHAR* const Kit=TEXT("Werf");
    auto& Show=Pawn->WerfShow;
    const double Z=Ground;
    const auto Floor_=[&](int Kind,double X0,double X1,double Y0,double Y1,double Top,double Thick=.22) { Put(Box,Kind,{(X0+X1)*.5,(Y0+Y1)*.5,Top-Thick*.5},{X1-X0,Y1-Y0,Thick}); };
    const auto Sheet=[&](const TCHAR* Name,const FVector& At) { if(auto* One=KitPiece(nullptr,Kit,Name,At,0.)) { One->SetCastShadow(false); One->SetCustomPrimitiveDataFloat(7,0.f); } };
    // A piece that brings its own colour.
    const auto Tinted=[&](const TCHAR* Name,const FVector& At,double Heading,int Colour) {
        auto* One=KitPiece(nullptr,Kit,Name,At,Heading); if(!One) return One;
        for(const TCHAR* Slot:{TEXT("lak"),TEXT("laknieuw")}) if(auto* Skin=PlekSkin(One,Slot)) Skin->SetVectorParameterValue(TEXT("Tint"),Pigment(Colour));
        return One;
    };

    // ---- The ground.
    Floor_(Baan0,-312.,-62.,-19.,19.,3.07); Floor_(Baan1,302.,622.,-19.,19.,3.07);
    Floor_(Taxi,-296.,-78.,-35.5,-18.5,3.035,.19); Floor_(Taxi,338.,586.,-35.5,-18.5,3.035,.19);
    Floor_(Plaat,372.,616.,-77.,-35.3,3.012);
    Sheet(TEXT("VerfBaan0"),{-187.,0.,3.07}); Sheet(TEXT("VerfBaan1"),{462.,0.,3.07}); Sheet(TEXT("VerfTaxi0"),{-187.,-27.,3.035}); Sheet(TEXT("VerfTaxi"),{462.,0.,3.035});
    Sheet(TEXT("VerfPlaat"),{462.,0.,3.012}); Sheet(TEXT("VerfStand2"),{JumboX-16.,55.,3.03});

    // ---- The hall and its bridge.
    Furnish(HalInside,Kit);
    for(auto* Room:Pawn->Homes.Last().Rooms) if(auto* Skin=PlekSkin(Room,TEXT("band"))) { Show.Belt=Skin; break; }
    const FVector Desk(HalInside.x,HalInside.y,HalInside.z);
    KitPiece(nullptr,Kit,TEXT("BrugVast"),Desk+FVector(hal_::EastWall+.16,0.,0.),0.);
    Show.Bridge=KitPiece(nullptr,Kit,TEXT("BrugSchuif"),Desk+FVector(hal_::EastWall+7.06,0.,0.),0.);
    const TCHAR* const Held[]={TEXT("InhoudBeer"),TEXT("InhoudDino"),TEXT("InhoudEend"),TEXT("InhoudBanaan")};
    Show.Bones=KitPiece(nullptr,Kit,TEXT("Rontgen"),Desk,0.);
    for(int k=0;k<4;k++) Show.BonesOf[k]=KitPiece(nullptr,Kit,Held[k],Desk,0.);
    for(auto* One:{Show.Bones,Show.BonesOf[0],Show.BonesOf[1],Show.BonesOf[2],Show.BonesOf[3]}) if(One) { One->SetCastShadow(false); One->SetCustomPrimitiveDataFloat(7,0.f); One->SetVisibility(false); }

    // ---- The plane. It is put together here and moves as one.
    if(auto* Jet=Show.Jet=KitPiece(nullptr,Kit,TEXT("Jet"),{Werf::StandX,Werf::StandY,Z},-90.)) {
        Jet->SetCustomPrimitiveDataFloat(7,0.f);
        Show.JetGlass=KitPiece(Jet,Kit,TEXT("JetGlas"),FVector::ZeroVector,0.); Show.JetRoom=KitPiece(Jet,Kit,TEXT("JetBinnen"),FVector::ZeroVector,0.);
        Show.JetDoor=KitPiece(Jet,Kit,TEXT("JetDeur"),{7.10,0.,0.},0.); Show.JetGear=KitPiece(Jet,Kit,TEXT("JetWielen"),FVector::ZeroVector,0.);
        for(int k=0;k<2;k++) Show.JetFan[k]=KitPiece(Jet,Kit,TEXT("JetFan"),{-5.85,k?2.62:-2.62,3.72},0.);
        if(Show.JetGlass) Show.JetGlass->SetCastShadow(false);
    }

    // ---- Scales on which everything may stand, with animals from a mouse to a dinosaur.
    const double Sx=Werf::ScaleX,Sy=Werf::ScaleY;
    KitPiece(nullptr,Kit,TEXT("Weegschaal"),{Sx,Sy,Z},0.);
    Show.Pointer=KitPiece(nullptr,Kit,TEXT("WeegWijzer"),{Sx,Sy-2.56,Z+4.},0.);
    Wall(Sx,Sy-2.8,1.2,.7,Z+2.2); Pawn->Game.walls.push_back({Sx,Sy-2.8,2.05,.26,Z+6.05,Z+1.95});
    Lantern({Sx,Sy-1.6,Z+6.6},FLinearColor(1.f,.86f,.62f),420.,.3);

    // ---- What waits for its turn beside the hall: steps, empty carts, another tug.
    Tinted(TEXT("Trapwagen"),{377.7,-48.4,Z},90.,0x0f8f9c); Wall(377.7,-50.,1.5,5.,Z+1.5); Wall(377.7,-47.9,1.5,2.4,Z+3.4);
    const int Cloths[]={0xe4572e,0x2f7fd0,0x5b9a3c};
    for(int k=0;k<3;k++) { Tinted(k==1?TEXT("KarHalf"):TEXT("KarLeeg"),{381.1+3.4*k,-49.,Z},90.,Cloths[k]); Wall(381.1+3.4*k,-49.,1.64,3.2,Z+2.); }
    Tinted(TEXT("Trekker"),{391.3,-49.2,Z},90.,0xe4572e); Wall(391.3,-49.2,1.3,3.,Z+1.95);

    // ---- The fence along the avenue, with a gate he can drive through; high lamps; blue lamps along the taxiway; boards that say where he is.
    auto *Mesh=KitRow(Kit,TEXT("Hek"),260.f),*Rods=KitRow(Kit,TEXT("HekStaaf"),0.f);
    const auto Fence=[&](FVector2D From,FVector2D To) {
        const FVector2D Way=To-From; const int N=FMath::Max(1,FMath::RoundToInt(Way.Size()/3.)); const FRotator Turn(0.,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),0.);
        for(int k=0;k<N;k++) { const FVector2D At=From+Way*(double(k)/N); const FTransform T(Turn,FVector(At.X,At.Y,Z)*100.,FVector(Way.Size()/N/3.,1.,1.)); if(Mesh) Mesh->AddInstance(T); if(Rods) Rods->AddInstance(T); }
        const FVector2D Mid=(From+To)*.5; Wall(Mid.X,Mid.Y,FMath::Abs(Way.X)+.12,FMath::Abs(Way.Y)+.12,Z+2.2);
    };
    Fence({474.,-76.8},{615.8,-76.8}); Fence({615.8,-76.8},{615.8,-46.}); Fence({372.2,-76.8},{384.,-76.8}); Fence({396.,-76.8},{407.,-76.8}); Fence({372.2,-76.8},{372.2,-54.});
    if(Mesh) Mesh->SetCastShadow(false);
    if(auto* Row=KitRow(Kit,TEXT("Mast"),0.f)) for(const FVector2D& At:{FVector2D(403.,-51.),FVector2D(484.,-75.2),FVector2D(531.,-46.6),FVector2D(605.,-47.),FVector2D(604.,-74.6)}) {
        Row->AddInstance(FTransform(FVector(At.X,At.Y,Z)*100.)); Wall(At.X,At.Y,1.1,1.1,Z+19.);
        Pawn->Galas.Add({FVector(At.X,At.Y,Z+18.4),FLinearColor(1.f,.93f,.80f),5200.f,46.f,0});
    }
    if(auto* Row=KitRow(Kit,TEXT("Randlamp"),320.f)) {
        const auto Blue=[&](double X,double Y) { Row->AddInstance(FTransform(FVector(X,Y,Z+.012)*100.)); Lantern({X,Y,Z+.4},FLinearColor(.2f,.45f,1.f),0.,.22); };
        for(double X=344.;X<588.;X+=12.) if(FMath::Abs(X-Werf::StandX)>7.) Blue(X,-35.0);
        for(double X=-292.;X<-80.;X+=12.) if(FMath::Abs(X-Zwaai::X)>9.5) Blue(X,-35.9);
        Row->SetCastShadow(false);
    }
    const auto Board=[&](const TCHAR* Name,double X,double Y) { KitPiece(nullptr,Kit,Name,{X,Y,Z},0.); Wall(X,Y,2.4,.3,Z+1.); };
    Board(TEXT("BordA"),554.,-36.6); Board(TEXT("BordB"),482.,-36.0); Board(TEXT("BordC"),352.,-36.9); Board(TEXT("BordA"),-108.,-37.);
    int Nth=0;
    for(const FVector2D& At:{FVector2D(-54.,-32.),FVector2D(300.,-30.)}) { KitPiece(nullptr,Kit,TEXT("WindzakMast"),{At.X,At.Y,Z},0.); Show.Sock[Nth++]=KitPiece(nullptr,Kit,TEXT("Windzak"),{At.X,At.Y,Z+5.7},205.); Wall(At.X,At.Y,.3,.3,Z+6.); }
    if(auto* Row=KitRow(Kit,TEXT("Blok"),120.f)) for(const FVector2D& At:{FVector2D(494.2,-58.9),FVector2D(498.9,-58.9)}) Row->AddInstance(FTransform(FRotator(0.,90.,0.),FVector(At.X,At.Y,Z+.012)*100.));
    // Cones that may fall over, round the nose of the plane and along the road of the carts.
    for(int k=0;k<9;k++) { const double A=PI*(1.08+.105*k); Pawn->Game.AddProp(Toy::Cone,Werf::StandX+7.2*FMath::Cos(A)+(k<4?-1.4:1.4),-70.4+4.4*FMath::Sin(A)*.8,0.,1.); }
    for(int k=0;k<5;k++) Pawn->Game.AddProp(Toy::Cone,412.+k*7.,-44.6,0.,1.);

    // ---- The people: men at work round the plane, travellers in the hall and up at the gate, somebody behind every desk.
    const auto Works=[&](double X,double Y,double Heading,int Which,double Reach=0.,bool Act=true) { Pawn->AddFolk(EFigure::Crew,Which,X,Y,Z+.02,Heading,Reach,Act); };
    Works(507.2,-62.1,180.,1); Works(506.6,-58.0,160.,4); Works(501.2,-73.4,90.,7); Works(489.6,-70.2,60.,2); Works(520.5,-55.4,200.,5,9.,false); Works(471.4,-48.6,120.,3); Works(566.,-74.8,90.,6); Works(545.,-46.8,0.,8,12.,false);
    const auto Inside_=[&](double U,double V,double Heading,EFigure Who,int Which,double Reach=0.,bool Act=false,double High=.07) { Pawn->AddFolk(Who,Which,HalInside.x+U,HalInside.y+V,HalInside.z+High,Heading,Reach,Act); };
    for(int k=0;k<4;k++) Inside_(-28.2+3.4*k,-7.0,90.,EFigure::Station,k*3+1);
    Inside_(-4.5,2.5,90.,EFigure::Station,5); Inside_(-26.,9.5,-90.,EFigure::Station,8);
    Inside_(-28.4,-3.9,-90.,EFigure::Travel,1); Inside_(-25.,-3.7,-90.,EFigure::Travel,4); Inside_(-24.6,-2.6,-80.,EFigure::Kids,2); Inside_(-17.9,-3.9,-90.,EFigure::Travel,7);
    Inside_(-22.,.6,0.,EFigure::Travel,9,17.); Inside_(-2.,-3.,0.,EFigure::Travel,12,8.); Inside_(6.,5.2,180.,EFigure::Travel,3,9.); Inside_(-10.8,-1.2,20.,EFigure::Travel,6,0.,true); Inside_(-9.9,-.8,200.,EFigure::Kids,4,0.,true);
    Inside_(17.5,8.6,90.,EFigure::Travel,2,0.,true,2.41); Inside_(19.4,8.4,90.,EFigure::Kids,6,0.,true,2.41); Inside_(26.4,1.8,0.,EFigure::Travel,10,0.,false,2.41); Inside_(29.2,-3.9,90.,EFigure::Station,3,0.,false,2.41);
    for(double S:{-11.,5.}) Lantern(Desk+FVector(S,-12.6,3.6),FLinearColor(1.f,.80f,.54f),900.,.4);
    Lantern(Desk+FVector(-19.,12.6,3.6),FLinearColor(1.f,.80f,.54f),900.,.4);
    // What moves gets no wall of its own where it was put down (IslandSolids.inl).
    for(auto* One:{Show.Bridge,Show.Bones,Show.BonesOf[0],Show.BonesOf[1],Show.BonesOf[2],Show.BonesOf[3],Show.Jet,Show.Pointer,Show.Sock[0],Show.Sock[1]}) if(One) One->ComponentTags.Add(TEXT("Zacht"));
}
