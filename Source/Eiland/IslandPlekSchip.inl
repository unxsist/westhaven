// The pirate ships: one on the beach of the treasure island that he can board, and an old one that lies on its side off the coast.
// The ship is Poly Haven's ship_pinnace (CC0), made ready by Tools/plek/schip.py; plank, wheel, bell, chest and flag come from
// Tools/plek/boot.py, and so does what carries him (IslandPiraat.inl). What moves is in IslandPlekSchip.cpp.
void FIslandBuilder::Galleon(const FTransform& Ship)
{
    const TCHAR* const Kit=plekkit::Kit;
    const auto Set=[&](const TCHAR* Name,const FVector& At) {
        auto* One=KitPiece(nullptr,Kit,Name,FVector::ZeroVector,0.);
        if(One) One->SetRelativeLocationAndRotation(Ship.TransformPosition(At)*100.,Ship.GetRotation());
        return One;
    };
    Set(TEXT("SchipRomp"),FVector::ZeroVector); Set(TEXT("SchipZeil"),FVector::ZeroVector); Set(TEXT("PVlag"),{2.,0.,41.6});
    const auto At=[&](double X,double Y,double Z) { return Ship.TransformPosition(FVector(X,Y,Z)); };
    for(double S:{-1.,1.}) Lantern(At(-21.7,S*2.2,15.),FLinearColor(1.f,.66f,.3f),420.,.4);
    const FVector Middle=At(0.,0.,0.);
    Bulk(Middle.X,Middle.Y,21.,5.4,Ship.Rotator().Yaw,Middle.Z+8.);
    const FVector Nest=At(3.,0.,26.6), Cabin=At(-5.,0.,10.6);
    Pawn->Game.AddPickup(Item::Star,Nest.X,Nest.Y,Nest.Z); Pawn->Game.AddPickup(Item::Star,Cabin.X,Cabin.Y,Cabin.Z);
}

void FIslandBuilder::Pirates()
{
    using namespace piraat_;
    const TCHAR* const Kit=plekkit::Kit;
    const FVector Base(PirateX,PirateY,PirateZ);
    auto& Show=Pawn->Plek;
    Mark(PirateX,PirateY-4.,26.,17.,0.,3);
    Furnish(PiraatInside,Kit);
    const auto Set=[&](const TCHAR* Name,const FVector& At,double Heading=0.) { return KitPiece(nullptr,Kit,Name,Base+At,Heading); };
    if(auto* Cloth=Set(TEXT("SchipZeil"),FVector::ZeroVector)) { Cloth->SetBoundsScale(1.1f); Show.Sails=PlekSkin(Cloth,TEXT("schipzeil")); }
    if(auto* Jack=Set(TEXT("PVlag"),{2.,0.,41.6})) Jack->SetBoundsScale(1.3f);
    Show.Helm=Set(TEXT("PRoer"),{WheelX,0.,WheelZ+1.05});
    Show.Bell=Set(TEXT("PBel"),{BellX,BellY,BellZ+1.95});
    Set(TEXT("PKist"),{ChestX,ChestY,ChestZ});
    Show.ChestLid=Set(TEXT("PDeksel"),{ChestX-.5,ChestY,ChestZ+.64});
    Show.Parrot=Set(TEXT("PPapegaai"),{8.25,1.4,9.85},180.);
    const FLinearColor Warm(1.f,.66f,.34f);
    for(const FVector& P:{FVector(-4.2,2.2,10.9),FVector(8.8,-2.2,10.6),FVector(6.4,-16.4,4.4),FVector(-21.4,0.,15.2),FVector(-2.6,1.8,8.4)}) Pawn->Lanterns.Add({Base+P,Warm,520.f,.4f});
    Pawn->Galas.Add({Base+FVector(4.,-14.,6.),FLinearColor(1.f,.74f,.46f),4200.f,52.f,0});
    Pawn->Galas.Add({Base+FVector(-6.,10.,16.),FLinearColor(1.f,.72f,.44f),3200.f,48.f,0});
    // The crew, merry as can be.
    const FVector Nest=Base+FVector(3.,0.,26.6), Cabin=Base+FVector(-8.,0.,11.1);
    Pawn->Game.AddPickup(Item::Star,Nest.X,Nest.Y,Nest.Z); Pawn->Game.AddPickup(Item::Star,Cabin.X,Cabin.Y,Cabin.Z);
}
