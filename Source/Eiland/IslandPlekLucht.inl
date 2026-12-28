// The airfield: a hall with big doors that open for him and a stunt plane inside, control towers with a room of glass and a turning radar,
// the yellow car that shows the way, and lamps that lie in both runways. The models come from Tools/plek/lucht.py and so does what stops
// him in the hall (IslandLoods.inl); what moves is in IslandPlekLucht.cpp.
void FIslandBuilder::ControlTower(double X,double Y,int Which)
{
    const TCHAR* const Kit=plekkit::Kit;
    const double Z=Ground;
    KitPiece(nullptr,Kit,TEXT("LToren"),{X,Y,Z},0.);
    Pawn->Plek.Radar[Which]=KitPiece(nullptr,Kit,TEXT("LRadar"),{X,Y,Z+27.7},Which*70.);
    Wall(X,Y,10.6,10.6,Z+4.4); Wall(X,Y,6.4,6.4,Z+26.);
    Pawn->Game.walls.push_back({X,Y,5.4,5.4,Z+26.4,Z+19.8});
    const FLinearColor Warm(1.f,.78f,.5f);
    Lantern({X,Y-6.2,Z+3.4},Warm,520.,.35); Lantern({X,Y,Z+31.},FLinearColor(1.f,.12f,.06f),0.,.6);
    Pawn->Galas.Add({FVector(X-5.,Y-11.,Z+9.),FLinearColor(.95f,.97f,1.f),4200.f,42.f,0});
}

void FIslandBuilder::AirShow()
{
    using namespace loods_;
    const TCHAR* const Kit=plekkit::Kit;
    auto& Show=Pawn->Plek;
    const double Z=Ground;
    const FVector Hall(HallX,HallY,Z);
    Furnish(LoodsInside,Kit);
    Mark(HallX,HallY-1.,14.,12.,0.,3); Mark(HallX+23.,HallY-1.,6.,6.,0.,3);
    Put(Box,Concrete,{HallX+8.,at::VY(48.5),2.93},{52.,5.,.155});
    Show.StuntProp=KitPiece(nullptr,Kit,TEXT("LProp"),Hall+FVector(0.,-3.90,1.62),0.);
    GreatTower();                                        // the one he can go up into (IslandToren.inl)
    for(double S:{-1.,1.}) Lantern({HallX+S*10.6,HallY-11.4,Z+5.4},FLinearColor(1.f,.8f,.52f),620.,.35);
    Pawn->Galas.Add({Hall+FVector(0.,-19.,7.),FLinearColor(1.f,.86f,.64f),4600.f,46.f,0});
    // The car that goes in front.
    Show.Guide=KitPiece(nullptr,Kit,TEXT("LVolg"),{at::VX(262.),FPlekShow::GuideLane,Z+.02},0.);
    for(int k=0;k<2;k++) if(Show.Guide) if((Show.GuideLamp[k]=KitPiece(Show.Guide,Kit,k?TEXT("LZwaaiB"):TEXT("LZwaaiA"),FVector::ZeroVector,0.))!=nullptr) Show.GuideLamp[k]->SetCastShadow(false);
    // Lamps in the runways: white along the edges and the middle, green where it begins, red where it ends.
    UInstancedStaticMeshComponent* Rows[3]={KitRow(Kit,TEXT("LBaanWit"),900.f),KitRow(Kit,TEXT("LBaanGroen"),900.f),KitRow(Kit,TEXT("LBaanRood"),900.f)};
    const auto Lamp=[&](int Kind,double X,double Y) { if(Rows[Kind]) Rows[Kind]->AddInstance(FTransform(FVector(X,at::VY(Y),3.068)*100.)); };
    {
        const double Middle=at::VX((werfgrond::RunwayA+werfgrond::RunwayB)*.5),Half=(werfgrond::RunwayB-werfgrond::RunwayA)*.5;
        for(double D=-Half+4.;D<Half-3.;D+=8.) for(double S:{-1.,1.}) Lamp(0,Middle+D,S*16.1);
        for(double D=-Half+46.5;D<Half-30.;D+=17.) Lamp(0,Middle+D,0.);
        for(int i=-7;i<=7;i++) { Lamp(1,Middle-Half+2.2,i*2.1); Lamp(2,Middle+Half-2.2,i*2.1); }
    }
    for(int k=0;k<3;k++) if(Rows[k]) { Rows[k]->SetCastShadow(false); Rows[k]->SetAffectDynamicIndirectLighting(false); Show.Strips[k]=PlekSkin(Rows[k],TEXT("brugbol")); }
}
