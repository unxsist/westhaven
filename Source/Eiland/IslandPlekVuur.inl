// The lighthouse at the mouth of the harbour: on its own rock, with a white stair round it to the gallery, a horn up there, a pole to
// come down by and the keeper's little house. What carries him is in IslandVuur.inl, made by Tools/plek/vuur.py from the same measures as
// the models. The lamp and the horn are in IslandPlekVuur.cpp.
void FIslandBuilder::Lighthouse()
{
    const TCHAR* const Kit=plekkit::Kit;
    const FVector Base(LightX,LightY,0.);
    Furnish(VuurInside,Kit);
    Pawn->Plek.Lens=KitPiece(nullptr,Kit,TEXT("VLens"),Base+FVector(0.,0.,33.4),0.);
    if(auto* Lens=Pawn->Plek.Lens) Lens->SetCastShadow(false);
    const FLinearColor Warm(1.f,.72f,.42f);
    Pawn->Galas.Add({Base+FVector(24.,14.,9.),Warm,1700.f,44.f,0});
    Pawn->Galas.Add({Base+FVector(14.,-16.,16.),Warm,2400.f,44.f,0});
    Pawn->Lanterns.Add({Base+FVector(9.,8.4,5.6),Warm,460.f,.4f});
    Pawn->Lanterns.Add({Base+FVector(13.4,-3.6,5.4),Warm,520.f,.4f});
}
