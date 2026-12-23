// What stands at the launch centre for him: a gate with the sun on it, a blue path to the lift with the eight planets beside it, an
// astronaut full of air, and the frame round the board that counts down. The models come from Tools/plek/ruimte.py; what turns, sings
// and waves is in IslandPlekRuimte.cpp.
void FIslandBuilder::RocketShow()
{
    const TCHAR* const Kit=plekkit::Kit;
    auto& Show=Pawn->Plek;
    const double Z=Ground, From=RocketX-89., Y=Spaceport::LiftY;
    KitPiece(nullptr,Kit,TEXT("XBord"),{RocketX-112.,RocketY-34.,Z},270.);
    Mark(RocketX-68.,Y,23.,6.2,0.,3);
    KitPiece(nullptr,Kit,TEXT("XPad"),{From,Y,Z},0.);
    KitPiece(nullptr,Kit,TEXT("XPoort"),{From-1.5,Y,Z},270.);
    for(double S:{-1.,1.}) Wall(From-1.5,Y+S*4.7,1.8,1.8,Z+7.);
    constexpr double Size[]={.62,.86,.92,.74,1.55,1.18,1.02,1.0};
    for(int i=0;i<8;i++) {
        const FVector At(From+5.+i*4.9,Y+(i%2?-4.7:4.7),Z);
        const double Yaw=i%2?180.:0.;                                   // the studs look at the path
        KitPiece(nullptr,Kit,*FString::Printf(TEXT("XVoet%d"),i),At,Yaw);
        Show.PlanetAt[i]=At+FVector(0.,0.,1.45+Size[i]);
        Show.Planet[i]=KitPiece(nullptr,Kit,*FString::Printf(TEXT("XPlaneet%d"),i),Show.PlanetAt[i],Yaw);
        const double Wide=FMath::Max(1.5,Size[i]*1.5);
        Wall(At.X,At.Y,Wide,Wide,Z+1.4+Size[i]*2.);
    }
    const FVector Man(RocketX-74.,RocketY+27.,Z);
    Mark(Man.X,Man.Y,4.6,4.6,0.,3);
    Show.Spaceman=KitPiece(nullptr,Kit,TEXT("XMan"),Man,270.);
    if(Show.Spaceman) Show.Waver=KitPiece(Show.Spaceman,Kit,TEXT("XArm"),{1.62,0.,4.95},0.);
    Wall(Man.X,Man.Y,3.4,4.2,Z+9.);
    Pawn->Galas.Add({FVector(From+9.,Y-9.,Z+7.),FLinearColor(1.f,.86f,.62f),2600.f,40.f,0});
    Pawn->Galas.Add({FVector(From+30.,Y+9.,Z+7.),FLinearColor(1.f,.86f,.62f),2400.f,40.f,0});
    Pawn->Galas.Add({Man+FVector(-9.,-5.,3.),FLinearColor(1.f,.92f,.78f),2200.f,26.f,0});
}
