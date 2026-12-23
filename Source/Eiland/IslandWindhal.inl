// The three hangars of the old airfield: two shut ones with a number, and the eastern one, that stands open for the wind (IslandWindhal.h). What happens there is
// in IslandWindhal.cpp and drawn by IslandWindhalShow.cpp; models: Tools/werf/windhal.py. Part of IslandWorld.cpp.

void FIslandBuilder::Hangars()
{
    using Q=Windhal; auto& G=Pawn->Game; auto& S=Pawn->WerfShow.Waait; const TCHAR* const Kit=TEXT("Werf"); const FRandomStream Kept=Random;
    // Without the models the old three stand there, as they always did.
    const bool bNew=KitMesh(Kit,TEXT("WindHal"),true) && KitMesh(Kit,TEXT("WindBuis"),true) && KitMesh(Kit,TEXT("Loods1"),true) && KitMesh(Kit,TEXT("Loods2"),true);
    if(!bNew) { for(int i=0;i<3;i++) Centre(TEXT("airport/hangar_2000_a"),-268.+i*46.,-54.,Ground,90.); Random=Kept; return; }
    for(int i=0;i<2;i++) {
        const double X=-268.+i*46.; KitPiece(nullptr,Kit,i?TEXT("Loods2"):TEXT("Loods1"),{X,Q::Y,Ground},0.); Bulk(X,Q::Y,Q::Half+.2,Q::Half+.25,0.,Ground+Q::Top+.25); Mark(X,Q::Y+1.5,Q::Half+1.4,Q::Half+3.,0.,3); Tops.Add(FTop{FVector(X-4.5,Q::Y+.25,Ground+19.92),3.5,true});
        Wall(X-14.8,Q::Y+Q::Half+.95,2.8,1.1,Ground+1.1);
    }
    const FVector At(Q::X,Q::Y,Ground),Foot(Q::CX,Q::CY,Ground); G.werf.wind.gone=false; Q::Stand(G); Mark(Q::X,Q::Y+1.5,Q::Half+1.4,Q::Half+3.,0.,3); Tops.Add(FTop{FVector(Q::X-12.,Q::Y+9.,Ground+19.92),3.5,true});      // as high as it was: the stars on the roofs are counted from high to low
    KitPiece(nullptr,Kit,TEXT("WindHal"),At,0.); if(auto* Hall=KitPiece(nullptr,Kit,TEXT("WindZaal"),At,0.)) Hall->SetCustomPrimitiveDataFloat(7,0.f);      // inside lies no snow
    if(auto* Glass=KitPiece(nullptr,Kit,TEXT("WindBuis"),Foot,0.)) { Glass->SetCustomPrimitiveDataFloat(7,0.f); Glass->SetCastShadow(false); }
    const auto Loose=[&](const TCHAR* Name,const FVector& P,double Scale=1.) { auto* One=KitPiece(nullptr,Kit,Name,P,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); if(Scale!=1.) One->SetWorldScale3D(FVector(Scale)); } return One; };
    S.Fan[0]=Loose(TEXT("WindWaaier"),Foot+FVector(0.,0.,.24),1.84); for(int k=0;k<2;k++) S.Fan[k+1]=Loose(TEXT("WindWaaier"),{Q::CX+(k?8.6:-8.6),Q::CY-5.7,Ground+3.75});
    for(int k=0;k<4;k++) { S.Ring[k]=Loose(TEXT("WindRing"),{Q::CX,Q::CY,Q::Net+Q::Rises(k+1)}); S.Lamp[k]=Loose(TEXT("WindLamp"),{Q::WheelX-.63+.42*k,Q::WheelY-.185,Ground+2.75}); S.Ball[k]=Loose(TEXT("WindBal"),{Q::CX+.7*k-1.,Q::CY,Q::Net+1.+k}); S.At[k]=FVector(Q::CX+.7*k-1.,Q::CY,Q::Net+1.+k); S.V[k]=FVector::ZeroVector; for(auto* One:{S.Ring[k],S.Lamp[k]}) if(One) { One->SetCastShadow(false); One->SetVisibility(false); } }
    for(int k=0;k<2;k++) { S.Lid[k]=Loose(TEXT("WindLuik"),{Q::CX+(k?Q::Lid:-Q::Lid),Q::CY,Ground+Q::Top}); if(S.Lid[k]) { S.Lid[k]->SetWorldRotation(FRotator(0.,k?180.:0.,0.)); S.Lid[k]->SetCustomPrimitiveDataFloat(7,1.f); } }
    S.Wheel=Loose(TEXT("WindWiel"),{Q::WheelX,Q::WheelY+.15,Ground+1.45}); for(auto* One:S.Ball) if(One) One->SetVisibility(false);
    // Light: four lamps under the roof that shine on the floor, two before the door, and one warm one that makes the tube glow from the street at night.
    for(double SX:{-1.,1.}) for(double DY:{-11.,8.}) Lantern({Q::X+SX*10.8,Q::Y+DY,Ground+16.5},FLinearColor(1.f,.93f,.80f),5200.,.5);
    Lantern({Q::CX,Q::CY+1.,Ground+13.0},FLinearColor(1.f,.80f,.46f),3600.,.3); for(double SX:{-6.5,6.5}) Lantern({Q::X+SX,Q::Y+Q::Half+1.5,Ground+13.0},FLinearColor(1.f,.88f,.66f),2600.,.3);
    // The man at the wheel, one who comes out of it dizzy, and children with their noses against the glass.
    Pawn->AddFolk(EFigure::Crew,4,Q::WheelX+1.75,Q::WheelY+.5,Q::Floor,-150.,0.,true); Pawn->AddFolk(EFigure::Crew,1,Q::X-12.2,Q::CY+10.6,Q::Floor,-60.,0.,true);
    Pawn->AddFolk(EFigure::Kids,2,Q::CX-4.9,Q::CY+4.6,Q::Floor,-45.,0.,true); Pawn->AddFolk(EFigure::Kids,7,Q::CX-6.0,Q::CY+3.1,Q::Floor,-30.,0.,true); Pawn->AddFolk(EFigure::Town,9,Q::X+12.4,Q::CY+10.7,Q::Floor,-120.,0.,true);
    S.bReady=S.Fan[0] && S.Lid[0] && S.Lid[1] && S.Wheel; if(!S.bReady) G.werf.wind.gone=true;
    Random=Kept;
}
