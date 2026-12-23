// The berth of SPUTTER, the dragon boat, on the west side of the pier, and the ring of bells in the bay. How it rows is in IslandRoei.cpp, drawn by
// IslandRoeiShow.cpp; models: Tools/werf/roei.py. Part of IslandWorld.cpp.

void FIslandBuilder::DragonBoat()
{
    using R=Roei; auto& G=Pawn->Game; auto& Show=Pawn->WerfShow.Draak; const TCHAR* const Kit=TEXT("Werf"); const FRandomStream Kept=Random; const double Deck=Vangst::Deck;
    R::Stand(G);
    const auto Loose1=[&](USceneComponent* On,const TCHAR* Name,const FVector& At) { auto* One=KitPiece(On,Kit,Name,At,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); } return One; };
    const auto Own=[&](UStaticMeshComponent* One,int Tint) { if(!One) return; const auto C=Pigment(Tint); One->SetCustomPrimitiveDataFloat(0,C.R); One->SetCustomPrimitiveDataFloat(1,C.G); One->SetCustomPrimitiveDataFloat(2,C.B); };
    Show.Boat=Loose1(nullptr,TEXT("RoeiRomp"),{R::HomeX,R::HomeY,R::Water}); if(!Show.Boat) { Random=Kept; return; }
    Show.Boat->SetWorldRotation(FRotator(0.,FMath::RadiansToDegrees(R::HomeYaw),0.));
    Show.Head=Loose1(Show.Boat,TEXT("RoeiKop"),{R::HeadX,0.,R::HeadZ}); if(Show.Head) Show.Jaw=Loose1(Show.Head,TEXT("RoeiKaak"),{.10,0.,-.06});
    const int Hats[]={0xe2362b,0x2f7fd0,0xffc62b,0x3aa655,0xff7a1f,0x8a5bd6};
    for(int i=0;i<FRoeiShow::Rowers;i++) {
        const double Side=i%2?-1.:1.,X=R::Rows[i/2]; if((Show.Rower[i]=Loose1(Show.Boat,TEXT("RoeiPinguin"),{X,Side*.44,.52}))!=nullptr) Own(Show.Rower[i],Hats[i]);
        if((Show.Paddle[i]=Loose1(Show.Boat,TEXT("RoeiPeddel"),{X,Side*.44,1.02}))!=nullptr) Show.Paddle[i]->SetRelativeScale3D(FVector(1.,Side,1.));
    }
    for(int k=0;k<2;k++) if((Show.Own[k]=Loose1(Show.Boat,TEXT("RoeiSpaan"),{-3.05,k?-.44:.44,1.05}))!=nullptr) Show.Own[k]->SetRelativeScale3D(FVector(1.,k?-1.:1.,1.));
    if((Show.Drummer=Loose1(Show.Boat,TEXT("RoeiBever"),{4.10,0.,.55}))!=nullptr) { Show.Drummer->SetRelativeRotation(FRotator(0.,180.,0.)); for(int k=0;k<2;k++) Show.Stick[k]=Loose1(Show.Drummer,TEXT("RoeiStok"),{.12,k?-.17:.17,.43}); }
    // The board on the pier: a picture for who cannot read, turned to whoever walks there.
    KitPiece(nullptr,Kit,TEXT("RoeiBord"),{PierX-4.55,R::HomeY+4.3,Deck},0.); Mark(R::HomeX,R::HomeY,2.2,6.8,0.,3);
    Random=Kept;
}
