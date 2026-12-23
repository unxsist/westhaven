// The two great bridges: a red suspension bridge to the city in the west, and one with the cables of a rainbow in the east. The road, the
// towers and the pillars stand where they always stood; what is seen comes from Tools/plek/brug.py, on the same line as Bridge() and
// Crossing(). The lights on them follow him (IslandPlek.cpp: AnimateBridges).
void FIslandBuilder::Viaduct(bool East)
{
    const TCHAR* const Kit=plekkit::Kit;
    const double A=East?EastBridgeStart:-680.,B=East?EastBridgeEnd:-141.,Y=East?-90.:242.;
    const double Span=B-A, Half=East?11.7:8.4, Middle=(A+B)*.5, H=East?105.:76.;
    auto Deck=East?Crossing:Bridge;
    const int Steps=East?104:80;
    const auto Part_=[&](const TCHAR* What) { return FString(East?TEXT("BrugOost"):TEXT("BrugWest"))+What; };
    for(int i=0;i<Steps;i++) {
        const double X=A+Span*i/Steps, End=A+Span*(i+1)/Steps;
        const double Z=Deck(X), Next=Deck(End);
        Beam({X,Y,Z-.92},{End,Y,Next-.92},Half*2.+.08,Concrete,1.67);   // wider than the road on it: their sides flickered
        Beam({X,Y,Z-.04},{End,Y,Next-.04},Half*2.,Road,.21);
        if(i%2==0) Beam({X,Y,Z+.09},{End,Y,Next+.09},.2,0xdfb865,.033);
        for(double S:{-1.,1.}) {
            const double Edge=Y+S*(Half-.19);
            Beam({X,Edge-S*.99,Z+.085},{End,Edge-S*.99,Next+.085},.15,White,.02);
            if(East && i%2) Beam({X,Y+S*5.2,Z+.1},{End,Y+S*5.2,Next+.1},.16,White,.023);
            if(i%5==1) Lantern({X,Edge-S*2.9,Z+10.1},FLinearColor(1.f,.74f,.42f),620.,.42);
        }
        if(i%6==0 && FMath::Abs(X-Middle)>Span*.16) {
            for(double S:{-1.,1.}) {
                const double PY=Y+S*Half*.64;
                if(Z>5.) Plek(TEXT("BrugPijler"),{X,PY,-6.5},0.,{1.,1.,Z-(East?5.2:3.8)+6.5});
                Wall(X,PY,2.4,2.4,Z-1.6);
            }
            if(Z>5.) Plek(*Part_(TEXT("Kop")),{X,Y,Z-(East?3.35:1.72)});
        }
    }
    Railings(Pawn->Game.walls,East);
    const auto Long=[&](const TCHAR* What,bool bShadow) {
        auto* One=KitPiece(nullptr,Kit,*Part_(What),{Middle,Y,0.},0.);
        if(One) { One->SetCastShadow(bShadow); One->SetAffectDynamicIndirectLighting(false); }
        return One;
    };
    Long(TEXT("Rand"),true);
    Long(TEXT("Kabel"),true);
    if(auto* Bulbs=Long(TEXT("Licht"),false)) Pawn->Plek.Bulbs[East]=PlekSkin(Bulbs,TEXT("brugbol"));
    for(double S:{-1.,1.}) {
        const double X=Middle+S*Span*.167, Z=Deck(X);
        KitPiece(nullptr,Kit,*Part_(TEXT("Toren")),{X,Y,Z},0.);
        KitPiece(nullptr,Kit,*Part_(TEXT("Voet")),{X,Y,0.},0.);
        for(double T:{-1.,1.}) {
            Wall(X,Y+T*(Half+1.51),8.,5.2,Z+H);
            // Light from below on the legs, so the towers stand there after dark as well.
            Pawn->Galas.Add({FVector(X-S*9.,Y+T*(Half+4.5),Z+16.),East?FLinearColor(.55f,.80f,1.f):FLinearColor(1.f,.66f,.40f),5200.f,64.f,0});
        }
    }
}
