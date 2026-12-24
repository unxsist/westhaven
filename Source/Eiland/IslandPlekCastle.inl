// The castle in the bay. The walls, stairs and floors that stop or carry him are in IslandCastle.inl, made by Tools/plek/burcht.py
// from the same measures as the models (Tools/plek/kasteel.py and draak.py). What moves is in IslandPlekCastle.cpp.
void FIslandBuilder::Castle()
{
    using namespace castle_;
    const TCHAR* const Kit=plekkit::Kit;
    const FVector Base(CastleX,CastleY,CastleZ);
    auto& Show=Pawn->Plek;
    Furnish(CastleInside,Kit);
    const auto Set=[&](const TCHAR* Name,const FVector& At,double Heading=0.,bool bShadow=true) {
        auto* One=KitPiece(nullptr,Kit,Name,Base+At,Heading);
        if(One && !bShadow) { One->SetCastShadow(false); One->SetAffectDynamicIndirectLighting(false); }
        return One;
    };
    if(auto* Ring=Set(TEXT("KMuren"),FVector::ZeroVector)) Ring->SetAffectDistanceFieldLighting(false);      // its coarse shape would keep the light of the sky from its own stones
    Set(TEXT("KOever"),FVector::ZeroVector,0.,false);
    Set(TEXT("KWater"),{0.,0.,castle_::Water},0.,false);
    for(double S:{-1.,1.}) Set(TEXT("KBanier"),{S*7.3,-37.50,11.});
    // ---- The way in: the bridge comes down and the portcullis goes up when he comes near.
    Show.Leaf=Set(TEXT("KKlep"),{0.,-36.5,0.});
    Show.Grate=Set(TEXT("KHek"),{0.,-34.,0.});
    for(int i=0;i<2;i++) Show.Chain[i]=Set(TEXT("KKetting"),{0.,-36.7,9.},0.,false);
    // They move: no wall of their own (IslandSolids.inl). The portcullis hangs low while the world is made, and kept him out for ever as something he could not see.
    for(auto* Each:{Show.Leaf,Show.Grate,Show.Chain[0],Show.Chain[1]}) if(Each) Each->ComponentTags.AddUnique(TEXT("Zacht"));
    // ---- On the high tower, and the friend on the roof of the keep.
    Show.Flag=Set(TEXT("KVlag"),{TowerX,TowerY,TowerTop+4.2},24.);
    if(Show.Flag) Show.Flag->SetBoundsScale(1.4f);
    Show.Dragon=Set(TEXT("KDraak"),{DragonX,DragonY,Roof});
    Show.Head=Set(TEXT("KDraakKop"),{DragonX-4.75,DragonY+1.15,Roof+.78},165.);
    if(Show.Head) for(int i=0;i<2;i++) {
        const double S=i?-1.:1.;
        Show.Eye[i]=KitPiece(Show.Head,Kit,TEXT("KDraakOog"),{.92,S*.40,.50},S*28.);
        Show.Lid[i]=KitPiece(Show.Head,Kit,TEXT("KDraakLid"),{.92,S*.40,.50},S*28.);
    }
    for(int i=0;i<4;i++) if(auto* Ring=Show.Ring[i]=Set(TEXT("KRook"),{DragonX,DragonY,Roof+3.},0.,false)) {
        Ring->SetVisibility(false);
        Show.Smoke[i]=PlekSkin(Ring,TEXT("rook"));
    }
    // ---- The evening: the lanterns in the yard, the torches at the gate and the stair, and a warm glow on the walls.
    const FLinearColor Warm(1.f,.70f,.38f);
    for(const FVector2D& P:{FVector2D(-5.4,-26.),FVector2D(5.4,-26.),FVector2D(-5.4,-10.5),FVector2D(5.4,-10.5),FVector2D(22.,-26.),FVector2D(22.,-2.5),FVector2D(-20.,-26.),FVector2D(13.,5.),FVector2D(13.,27.)})
        Pawn->Lanterns.Add({Base+FVector(P.X,P.Y,3.1),Warm,520.f,.5f});
    for(double S:{-1.,1.}) { Pawn->Lanterns.Add({Base+FVector(S*4.6,-37.3,4.4),Warm,380.f,.5f}); Pawn->Lanterns.Add({Base+FVector(S*4.6,-30.7,4.4),Warm,300.f,.5f}); Pawn->Lanterns.Add({Base+FVector(-13.4+S*1.75,4.9,3.),Warm,360.f,.4f}); }
    Pawn->Galas.Add({Base+FVector(0.,-62.,7.),FLinearColor(1.f,.74f,.45f),900.f,60.f,0});
    Pawn->Galas.Add({Base+FVector(2.,-8.,11.),FLinearColor(1.f,.72f,.42f),1900.f,46.f,0});
    Pawn->Galas.Add({Base+FVector(-8.,4.,27.),FLinearColor(1.f,.76f,.50f),2400.f,42.f,0});
}
