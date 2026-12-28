// The great control tower of the airfield: a room of glass he can walk into, a lift, a double slide full of air, and the two fire engines that make a gate of
// water over the runway. What happens there is in IslandToren.cpp and drawn by IslandTorenShow.cpp; models: Tools/werf/toren.py. Part of IslandWorld.cpp.

void FIslandBuilder::GreatTower()
{
    using T=Toren; auto& Show=Pawn->WerfShow.Tower; const TCHAR* const Kit=TEXT("Werf"); const FRandomStream Kept=Random; const FVector At(T::X,T::Y,T::Below);
    T::Stand(Pawn->Game); Mark(T::X,T::Y,7.5,10.,0.,3); Mark(T::X-20.,T::Y+13.6,24.,3.6,0.,3); for(double S:{-1.,1.}) Mark(T::GateX,T::LineY+S*(T::GateY+1.6),2.4,6.5,0.,3);
    KitPiece(nullptr,Kit,TEXT("Toren"),At,0.); KitPiece(nullptr,Kit,TEXT("TorenGlij"),At,0.);
    if(auto* Desks=KitPiece(nullptr,Kit,TEXT("TorenBinnen"),At,0.)) Desks->SetCullDistance(26000.f);
    if(auto* Panes=KitPiece(nullptr,Kit,TEXT("TorenGlas"),At,0.)) { Panes->SetCastShadow(false); Panes->SetCullDistance(90000.f); }
    const auto Soft=[&](UStaticMeshComponent* One) { if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); } return One; };
    Show.Knob=Soft(KitPiece(nullptr,Kit,TEXT("TorenKnop"),At+FVector(0.,-3.36,T::Deck-T::Below+.97),0.)); if(Show.Knob) Show.Knob->SetCullDistance(9000.f);
    Show.Radar=Soft(KitPiece(nullptr,plekkit::Kit,TEXT("LRadar"),At+FVector(0.,0.,T::Deck-T::Below+6.75),0.));
    { auto* Cage=Part<USceneComponent>(); Cage->SetRelativeLocation(Point(T::LiftX,T::LiftY,T::Below+.02)); Soft(KitPiece(Cage,Kit,TEXT("JachtLiftbak"),{0.,0.,0.},90.));
      auto& New=Pawn->Town.Cages.AddDefaulted_GetRef(); New.Body=Cage; New.Lift=FName(TEXT("torenlift2")); New.At=FVector(T::LiftX,T::LiftY,T::Below+.02); New.Up=T::Deck-T::Below-.02; }
    // The engines, each at its own side of the runway with its nose to it.
    for(double S:{-1.,1.}) { KitPiece(nullptr,Kit,TEXT("TorenBlusser"),{T::GateX,T::LineY+S*(T::GateY+.4),T::Below},-90.*S); KitPiece(nullptr,Kit,TEXT("TorenSlang"),{T::GateX,T::LineY+S*(T::GateY+.4),T::Below},-90.*S); }
    // Light: warm in the room, over the door, at the slide; a red one on the roof that costs nothing.
    const FLinearColor Warm(1.f,.80f,.54f);
    Lantern({T::X,T::Y+.4,T::Deck+3.1},Warm,520.,.5); Lantern({T::X,T::Y-6.2,T::Below+2.6},Warm,520.,.3); Lantern({T::X-3.4,T::Y+6.6,T::Deck+2.2},FLinearColor(1.f,.72f,.86f),620.,.35); Lantern({T::X,T::Y,T::Deck+9.4},FLinearColor(1.f,.12f,.06f),0.,.6);
    Pawn->Galas.Add({FVector(T::X-5.,T::Y-11.,T::Below+9.),FLinearColor(.95f,.97f,1.f),4200.f,42.f,0});
    // Who works here: two at the desks, one with a mug on the gallery, the firemen, and two children who race each other all day.
    const auto Up=[&](EFigure Who,int Nth,double X,double Y,double Heading,bool bAct=true) { Pawn->Folk[Pawn->AddFolk(Who,Nth,T::X+X,T::Y+Y,T::Deck+.02,Heading,0.,bAct)].bDeck=true; };
    Up(EFigure::Crew,5,-2.05,-1.55,-142.); Up(EFigure::Crew,8,2.75,-.35,-14.); Up(EFigure::Town,4,5.7,-1.6,-20.); Up(EFigure::Kids,5,-5.4,2.2,150.);
    for(double S:{-1.,1.}) Pawn->AddFolk(EFigure::Crew,S>0.?1:7,T::GateX+S*2.5,T::LineY+S*(T::GateY-1.2),T::Below+.02,-90.*S,0.,true);
    Random=Kept;
}
