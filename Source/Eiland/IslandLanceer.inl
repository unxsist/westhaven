// The launch centre by the sea: the platform with its tower, the rocket in all its parts, mission control, the assembly hall, the cushion, the garden of
// old rockets. The models come from Tools/werf (lanceer.py, lanceerhal.py, vlucht.py), the walls and floors from Tools/werf/lanceerplan.py; how it flies is
// in IslandRocket.cpp, how that looks in IslandRaketShow.cpp. Everything lies round RocketX, RocketY. Part of IslandWorld.cpp.
void FIslandBuilder::RaketParts()
{
    using P_=Spaceport; auto& S=Pawn->Raket; const TCHAR* const Kit=TEXT("Werf"); const double X=RocketX,Y=RocketY; Pawn->RocketRest=FVector(X,Y,P_::Table);
    const auto Wears=[&](UStaticMeshComponent* One) { for(const TCHAR* Slot:{TEXT("lak"),TEXT("laknieuw"),TEXT("glowpaint")}) if(auto* Skin=PlekSkin(One,Slot)) S.Coats.Add(Skin); return One; };
    // Every part hangs on the root by itself: they go their own ways.
    const auto Loose=[&](const TCHAR* Name,const FVector& At=FVector::ZeroVector,double Yaw=0.) { auto* One=KitPiece(nullptr,Kit,Name,At,Yaw); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); } return One; };
    S.Body=Wears(Loose(TEXT("RaketRomp"),{X,Y,P_::Table}));
    for(int i=0;i<2;i++) {
        S.Side[i]=Wears(Loose(TEXT("RaketZij"),{X+(i?1.:-1.)*P_::SideX,Y,P_::Table},i?180.:0.)); if(!S.Side[i]) continue;
        for(int k=0;k<4;k++) S.Leg[i][k]=KitPiece(S.Side[i],Kit,TEXT("RaketBeen"),FVector::ZeroVector,0.);
    }
    S.Nose=Wears(Loose(TEXT("RaketNeus"),{X,Y,P_::Table+P_::NoseFoot},180.));
    S.Capsule=Wears(Loose(TEXT("Capsule"))); for(int k=0;k<3;k++) S.Chute[k]=Loose(k==1?TEXT("Parachute1"):TEXT("Parachute0"));
    S.Cabin=Wears(Loose(TEXT("RaketCabine"))); S.Dog=Loose(TEXT("RaketHond")); S.Head=Loose(TEXT("RaketHondKop")); S.Plush=Loose(TEXT("RaketKnuffel"));
    for(auto* One:{S.Capsule,S.Chute[0],S.Chute[1],S.Chute[2],S.Cabin,S.Dog,S.Head,S.Plush}) if(One) One->SetVisibility(false);
    if(S.Cabin) S.Cabin->SetCastShadow(false);
    S.Glim=Part<UPointLightComponent>(); S.Glim->SetIntensityUnits(ELightUnits::Candelas); S.Glim->SetIntensity(7.f); S.Glim->SetAttenuationRadius(520.f); S.Glim->SetCastShadows(false); S.Glim->SetVisibility(false);
    S.Bridge=Loose(TEXT("LanceerArm"),{X,Y,P_::Seat}); S.Sled=Loose(TEXT("LanceerSlede"));
    for(int k=0;k<2;k++) { S.Grab[k]=Loose(TEXT("LanceerVang")); if(S.Grab[k] && !k) S.Grab[k]->SetRelativeScale3D(FVector(-1.,1.,1.)); S.Lid[k]=Loose(TEXT("LanceerDeksel"),FVector::ZeroVector,k?180.:0.); }
    S.Crane=Loose(TEXT("LanceerKraanTop"),{X,P_::TowerY,94.8}); S.Hook=Loose(TEXT("LanceerHaak")); S.Rope=Loose(TEXT("RaketKabel"));
    S.Pillow=Loose(TEXT("LanceerKussen"),{P_::LandX,P_::LandY,Ground}); S.Dish=Loose(TEXT("LanceerSchotelTop"),{X-200.,Y+200.,Ground+10.4});
    // Its hats, and the stand on the square: a little rocket that tries them on, and the others on their pegs (Tools/werf/muts.py).
    static const TCHAR* const Hats[]={TEXT("MutsHaai"),TEXT("MutsEenhoorn"),TEXT("MutsKroon"),TEXT("MutsPet"),TEXT("MutsKat"),TEXT("MutsKerst")};
    const double Way=P_::HatWay; const FVector Stand(P_::HatX,P_::HatY,Ground+.02); KitPiece(nullptr,Kit,TEXT("MutsTafel"),Stand,FMath::RadiansToDegrees(Way));
    const auto Tiny=[&](const TCHAR* Name,const FVector& At,double Size) { auto* One=Loose(Name,At,FMath::RadiansToDegrees(Way)+180.); if(One) { One->SetRelativeScale3D(FVector(Size)); One->SetCullDistance(16000.f); } return One; };
    S.Toy=Wears(Tiny(TEXT("RaketNeus"),Stand+FVector(0.,0.,.88),.1)); S.HatFan=Loose(TEXT("MutsPetMolen")); S.ToyFan=Tiny(TEXT("MutsPetMolen"),Stand+FVector(0.,0.,.88+2.935),.1);
    for(int k=0;k<6;k++) {
        S.Hats[k]=Loose(Hats[k]); S.ToyHats[k]=Tiny(Hats[k],Stand+FVector(0.,0.,.88),.1);
        const double A=Way+PI+(k%2?1.:-1.)*(.92+.62*(k/2)); const FVector Peg=Stand+FVector(1.62*FMath::Cos(A),1.62*FMath::Sin(A),1.0-20.*.07); S.Pegs[k]=Tiny(Hats[k],Peg,.07); if(k==3) S.PegFan=Tiny(TEXT("MutsPetMolen"),Peg+FVector(0.,0.,29.35*.07),.07);
    }
    for(auto* One:{S.Hats[0],S.Hats[1],S.Hats[2],S.Hats[3],S.Hats[4],S.Hats[5],S.HatFan,S.ToyFan}) if(One) One->SetVisibility(false);
    Mark(P_::HatX,P_::HatY,2.6,2.6,0.,3);
    // The searchlights; what they do is in IslandRaketShow.cpp (RaketBeams).
    for(int i=0;i<FRaketShow::Rays;i++) {
        const FVector Foot(X+FRaketShow::RayAt[i][0],Y+FRaketShow::RayAt[i][1],Ground); S.Fork[i]=Loose(TEXT("ZoeklichtVoet"),Foot); S.Drum[i]=Loose(TEXT("Zoeklicht"),Foot+FVector(0.,0.,1.35)); Wall(Foot.X,Foot.Y,1.9,1.9,Ground+2.1); S.RayWay[i]=FVector::UpVector;
        if(auto* Ray=S.Ray[i]=KitPiece(nullptr,TEXT("Stadion"),TEXT("Straal"),Foot+FVector(0.,0.,1.35),0.)) { Ray->SetMobility(EComponentMobility::Movable); Ray->SetCastShadow(false); Ray->SetVisibility(false); Ray->ComponentTags.Add(TEXT("Zacht")); S.RaySkin[i]=PlekSkin(Ray,TEXT("straal")); }
    }
    for(int k=0;k<2;k++) {
        auto* L=S.Flood[k]=Part<USpotLightComponent>(); L->SetRelativeLocation(FVector(X+FRaketShow::RayAt[k?4:1][0],Y+FRaketShow::RayAt[k?4:1][1],Ground+2.4)*100.); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f);
        L->SetAttenuationRadius(15000.f); L->SetInnerConeAngle(15.f); L->SetOuterConeAngle(31.f); L->SetSourceRadius(60.f); L->SetCastShadows(false); L->SetVisibility(false); L->SetLightColor(k?FLinearColor(1.f,.86f,.68f):FLinearColor(.80f,.90f,1.f));
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_RAKET %s, %d coats"),S.Body && S.Nose && S.Cabin && S.Bridge && S.Crane && S.Pillow && S.Dish?TEXT("ready"):TEXT("incomplete"),S.Coats.Num());
}

void FIslandBuilder::RocketBase()
{
    auto& G=Pawn->Game;
    const double X=RocketX,Y=RocketY,Z=Ground;
    bPlanting=true;
    KitPiece(nullptr,TEXT("Werf"),TEXT("LanceerGrond"),{X,Y,0.},0.);
    // What is paved (lanceer.py, grond()): a little smaller than the slabs, so that the lawn reaches their edge. The rest of the base is mown grass.
    static constexpr double Paved[][4]={{-157.5,0.,114.,6.8},{-56.,-24.7,13.,16.5},{-56.,19.7,13.,11.5},{0.,-6.,30.,31.},{-15.,-103.,15.2,64.5},{-15.,-154.,46.2,13.2},{46.,-6.,15.2,31.2},{103.,-82.,36.,33.},{77.,-37.,14.2,10.2},
        {1.,146.,36.2,27.2},{-43.,100.,6.2,67.},{-88.,58.,29.,29.},{-204.,200.,17.,13.},{-181.,175.,50.,14.},{68.,153.,30.,2.4},{95.,170.,2.4,19.},{-112.,-34.,15.,13.}};
    for(const auto& P:Paved) Mark(X+P[0],Y+P[1],P[2],P[3],0.,3);
    Mark(X-118.,Y+174.,68.,5.4,-10.,3); Mark(X-66.,Y+20.,206.,192.,0.,8); RocketGarden();
    for(int k=0;k<2;k++) Mark(Spaceport::PadX[k],Spaceport::PadY[k],22.,22.,0.,3); Mark(Spaceport::PadX[0],Spaceport::PadY[0]+40.,5.,24.,0.,3); Mark(Spaceport::PadX[1]-20.5,Spaceport::PadY[1],5.,4.,0.,3);      // the walkway between them, the steps out of the sea
    RaketParts();
    // The gate burns with little lamps; round the platform three masts, and lamps in the colour of a warm evening along the avenue.
    Lantern({Spaceport::LiftX,Spaceport::LiftY,Z+7.6},FLinearColor(1.f,.72f,.42f),2600.,.5);
    for(const auto& Mast:{FVector2D(-50.,40.),FVector2D(52.,44.),FVector2D(52.,-66.)}) Lantern({X+Mast.X,Y+Mast.Y,Z+38.},FLinearColor(.92f,.96f,1.f),16000.,1.2);
    // Before the stand (lanceerplan.py) a board that counts down.
    Mark(X-228.,Y-34.,14.,25.,0.,3);
    for(double S:{-1.,1.}) Wall(X-112.,Y-34.+S*9.,1.4,1.4,Z+10.);
    RocketShow();                                                       // the frame of the board, the path of the planets, the astronaut (IslandPlekRuimte.inl)
    auto* Sign=Part<UTextRenderComponent>();
    Sign->SetWorldSize(430.f); Sign->SetHorizontalAlignment(EHTA_Center); Sign->SetVerticalAlignment(EVRTA_TextCenter);
    Sign->SetTextRenderColor(FColor(255,190,60)); Sign->SetRelativeLocationAndRotation(Point(X-112.75,Y-34.,Z+11.4),FRotator(0.,180.,0.));
    if(auto* Shine=MaterialNamed(TEXT("Sign"))) Sign->SetTextMaterial(Shine);
    Pawn->Countdown=Sign;
    Welcome(TEXT("RAKETBASIS"),X-250.,Y+22.,Z,180.,0x14306b,2.);
    Motor(1,X-176.,Y+26.,Z+.08,0.,3); Motor(4,X-186.,Y+26.,Z+.08,0.,1);
    G.AddPickup(Item::Star,X-150.,Y+2.,Z+1.4); G.AddPickup(Item::Star,X,Y,Z+230.); G.AddPickup(Item::Star,X-236.5,Y-34.,Z+5.);
    G.AddPickup(Item::Ring,X-200.,Y+2.,Z+1.8,0.); G.AddPickup(Item::Pad,X-330.,Y-8.,Z,0.);
    bPlanting=false;
}

// The lawns between the paths: palms and banners along the avenue, so that the eye runs straight to the rocket, and three pictures of tulips. On foot they are
// beds to run through; from the lift, the tower and the window of the rocket he sees what they are: a paw, a sun that laughs, a moon with a star.
void FIslandBuilder::RocketGarden()
{
    const double X=RocketX,Y=RocketY,Z=Ground;
    const auto Bloom=[&](const TCHAR* Id,double Cx,double Cy,double R,auto In) {
        TArray<FTransform> All;
        for(double V=-R;V<=R;V+=1.56) {
            double From=1.e9;
            for(double U=-R;U<=R+.3;U+=.25) {
                const bool Is=U<=R && In(U,V);
                if(Is && From>1.e8) From=U;
                else if(!Is && From<1.e8) {
                    const double Long=U-From; const int N=FMath::Max(1,FMath::RoundToInt(Long/3.95));
                    if(Long>1.2) for(int n=0;n<N;n++) All.Add(FTransform(FRotator::ZeroRotator,Point(X+Cx+From+(n+.5)*Long/N,Y+Cy+V,Z-.02),FVector(Long/N/3.95,1.,1.)));
                    From=1.e9;
                }
            }
        }
        auto* Row=All.Num()?Pawn->LandRow(Id,false,900.f):nullptr;
        if(Row) { Row->WorldPositionOffsetDisableDistance=6000; Row->AddInstances(All,false,false); }
    };
    const auto Egg=[](double U,double V,double Cx,double Cy,double Rx,double Ry) { return FMath::Square((U-Cx)/Rx)+FMath::Square((V-Cy)/Ry)<1.; };
    // The numbers are those of the white lines round them (lanceerplan.py: PAW, SUN, MOON).
    Bloom(TEXT("tulips_violet"),-185.,92.,17.,[&](double U,double V) { return Egg(U,V,5.,0.,8.,10.); });
    Bloom(TEXT("tulips_pink"),-185.,92.,17.,[&](double U,double V) { const double W=FMath::Abs(V); return Egg(U,W,-6.,12.5,4.4,3.7) || Egg(U,W,-12.4,4.8,4.4,3.7); });
    const auto Face=[&](double U,double V) { const double W=FMath::Abs(V),R=FMath::Sqrt(U*U+V*V); return Egg(U,W,-3.2,4.,1.9,1.7) || (R>4.9 && R<7.1 && U>1.6); };       // up is west: he looks from the tower
    Bloom(TEXT("tulips_yellow"),-185.,-108.,11.,[&](double U,double V) { return U*U+V*V<10.4*10.4 && !Face(U,V); });
    Bloom(TEXT("tulips_red"),-185.,-108.,11.,Face);
    Bloom(TEXT("tulips_orange"),-185.,-108.,19.5,[&](double U,double V) { const double R=FMath::Sqrt(U*U+V*V); if(R<12. || R>19.) return false; const double Step=PI/6.,A=FMath::Atan2(V,U),Off=A-Step*FMath::RoundToDouble(A/Step); return FMath::Abs(Off)*R<2.6*(19.-R)/7.; });
    Bloom(TEXT("tulips_white"),104.,58.,14.,[&](double U,double V) { return U*U+V*V<13.*13. && U*U+FMath::Square(V-6.)>11.4*11.4; });
    Bloom(TEXT("tulips_yellow"),104.,58.,22.,[&](double U,double V) { const double Dx=U,Dy=V-12.5,R=FMath::Sqrt(Dx*Dx+Dy*Dy),Fifth=TWO_PI/5.,A=FMath::Atan2(Dx,Dy),Off=FMath::Abs(A-Fifth*FMath::RoundToDouble(A/Fifth)); return R*FMath::Cos(Off)+R*FMath::Sin(Off)*1.9<8.6; });
    // Palms, each with a turn and a size of its own; not where the stand is, nor where the car waits.
    int Nth=0;
    for(double Px=-262.;Px<-128.;Px+=16.5) for(double S:{-1.,1.}) {
        const double Py=S<0.?-13.4:16.6; const int i=Nth++;
        if(S<0. && Px>-247. && Px<-205.) continue;
        if(S>0. && ((Px>-184. && Px<-155.) || FMath::Abs(Px+250.)<7.)) continue;          // between the car and the rocket nothing stands
        Weak(Brittle::Tree,[&]{ Put(PalmTree,0,{X+Px,Y+Py,Z-.1},FVector(1.02+.09*((i*5)%4)),FRotator(0.,(i*137)%360,0.)); });
    }
    // Banners on white masts, with a lamp on top that shows the way in the evening.
    Nth=0;
    for(double Px=-253.;Px<-128.;Px+=33.) for(double S:{-1.,1.}) {
        const int i=Nth++; const double Mx=X+Px,My=Y+S*9.1;
        if((S<0. && Px>-240. && Px<-205.) || (S>0. && FMath::Abs(Px+187.)<1.)) continue;          // nor where he steps out of the car on a trip: there stands the rocket
        Wall(Mx,My,.3,.3,Z+7.);
        Weak(Brittle::Lamp,[&]{ KitPiece(nullptr,TEXT("Werf"),*FString::Printf(TEXT("LanceerVaan%d"),i%3),{Mx,My,Z},S>0.?90.:-90.); Lantern({Mx,My,Z+7.5},FLinearColor(1.f,.78f,.5f),620.,.4); },LastWall());
    }
}

// Mission control, the suits, the assembly hall and the tower, with everybody who works there. Later than the pad: its doors and lifts come with the houses.
void FIslandBuilder::SpaceCentre()
{
#if __has_include("IslandSpace.inl")
    Furnish(SpaceInside,TEXT("Werf"));
    // The crane in the hall is one of the rooms, but it runs; the rocket in the making and the two boosters beside it wear the same colour as the one outside.
    for(auto* One:Pawn->Homes.Last().Rooms) if(auto* Room=Cast<UStaticMeshComponent>(One); Room && Room->GetStaticMesh()) {
        const FString Name=Room->GetStaticMesh()->GetName();
        if(Name==TEXT("SM_WerfLanceerKraan")) Pawn->Raket.Rail=Room;
        if(Name==TEXT("SM_WerfLanceerHalBinnen")) if(auto* Skin=PlekSkin(Room,TEXT("laknieuw"))) Pawn->Raket.Coats.Add(Skin);
    }
#endif
    // No trees or grass in mission control, the hall, the tower or under the dish.
    Mark(RocketX,RocketY+146.,31.,17.,0.,3); Mark(RocketX-15.,RocketY-198.,46.,31.,0.,3); Mark(RocketX-200.,RocketY+200.,8.,8.,0.,3);
    {
        const double X=RocketX, Y=RocketY;
        // At the desks of mission control and walking about in it, the flight director by the red button, the crew in the assembly hall.
        static const double Tiers[3][2]={{140.,3.5},{146.,3.95},{152.,4.4}};       // lanceerplan.py TIERS: front edge, floor
        int Nth=0;
        for(int t=0;t<3;t++) for(int Side=0;Side<2;Side++) {
            const double D0=Side?12.:-9.8, D1=Side?27.6:6.;
            int k=0;
            for(double Desk=D0+.5;Desk<D1-.8;Desk+=1.6,k++) {
                if((k+t*2+Side)%3==1) continue;                                   // a free chair here and there
                Pawn->Folk[Pawn->AddFolk(EFigure::Seated,Nth++,X+Desk+.5,Y+Tiers[t][0]+2.42,Tiers[t][1]+.02,-90.,0.,true)].bDeck=true;
            }
        }
        Stroll({X-4.,Y+138.},{X+25.,Y+138.},3.06,EFigure::Town,3,true);
        Stroll({X+25.,Y+158.6},{X-8.,Y+158.6},4.41,EFigure::Town,8,true);
        Pawn->Folk[Pawn->AddFolk(EFigure::Town,5,X+16.,Y+136.8,3.06,-110.,0.,false)].bDeck=true;
        static const double Crew[][4]={{-24.,-190.,7.06,-90.},{-6.,-206.,7.06,140.},{-20.,-206.5,7.06,60.},{6.,-179.,3.06,180.},{-40.,-200.,3.06,0.},{18.,-176.,3.06,-60.},{-30.,-221.5,43.06,90.},{-54.4,-203.,3.06,180.}};
        for(int i=0;i<int(UE_ARRAY_COUNT(Crew));i++) Pawn->Folk[Pawn->AddFolk(EFigure::Crew,i,X+Crew[i][0],Y+Crew[i][1],Crew[i][2],Crew[i][3],0.,true)].bDeck=true;
        Stroll({X-48.,Y-181.5},{X+20.,Y-181.5},3.06,EFigure::Crew,4,true);
        // The big wall: the countdown and the height of the rocket, live (IslandLive.cpp), in its two dark panels.
        Pawn->SpaceBoard[0]=Label(TEXT("--"),FVector(X+29.34,Y+140.95,8.65),1.9,180.,0xffd23a);
        Pawn->SpaceBoard[1]=Label(TEXT("0 m"),FVector(X+29.34,Y+146.85,8.65),1.3,180.,0x8fe0ff);
    }
    SpaceHigh();
    // Himself in the white suit: shown in his place while he wears it, should his own figure be missing.
    Pawn->SpaceSuit=KitPiece(nullptr,TEXT("Space"),TEXT("Astronaut"),FVector::ZeroVector,0.);
    if(Pawn->SpaceSuit) Pawn->SpaceSuit->SetVisibility(false,true);
    UE_LOG(LogTemp,Display,TEXT("ISLAND_SPACE ready"));
}

// Far above: the station with its rooms and what floats in them, the sledge, and the moon. All of it only shows up there (IslandRuimteShow.cpp moves it).
void FIslandBuilder::SpaceHigh()
{
    auto& S=Pawn->Ster; const TCHAR* const Kit=TEXT("Werf");
    const auto Clean=[](UStaticMeshComponent* One) { if(One) One->SetCustomPrimitiveDataFloat(7,0.f); return One; };                      // it never snows up there
    const auto Loose=[&](const TCHAR* Name,const FVector& At=FVector::ZeroVector) { auto* One=Clean(KitPiece(nullptr,Kit,Name,At,0.)); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetVisibility(false); } return One; };
    Pawn->SpaceHull=Part<USceneComponent>();
    Pawn->SpaceHull->SetRelativeLocation(FVector(Spaceport::StationX,Spaceport::StationY,Spaceport::StationZ)*100.);
    for(const TCHAR* Name:{TEXT("SterHuis"),TEXT("SterBinnen")}) Clean(KitPiece(Pawn->SpaceHull,Kit,Name,FVector::ZeroVector,0.));
    if(auto* Panes=Clean(KitPiece(Pawn->SpaceHull,Kit,TEXT("SterGlas"),FVector::ZeroVector,0.))) Panes->SetCastShadow(false);
    static const FVector Doors[3]={{0.,-31.,0.},{0.,0.,9.4},{0.,34.5,0.}}, Outward[3]={{0.,-1.,0.},{0.,0.,1.},{0.,1.,0.}};
    for(int i=0;i<3;i++) if((S.Skin[i]=Clean(KitPiece(Pawn->SpaceHull,Kit,TEXT("SterVlies"),Doors[i],0.)))) {
        S.Skin[i]->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,Outward[i])); S.Skin[i]->SetCastShadow(false); S.Light[i]=PlekSkin(S.Skin[i],TEXT("vlies"));
    }
    Pawn->SpaceHull->SetVisibility(false,true);
    static const TCHAR* const Names[]={TEXT("SterBal0"),TEXT("SterBeer"),TEXT("SterBanaan"),TEXT("SterDruppel"),TEXT("SterBoek"),TEXT("SterKubus"),TEXT("SterSter"),TEXT("SterEend"),TEXT("SterHelper")};
    int Nth=0;
    for(const auto& Home:ruimte_::Homes) {
        auto* One=Loose(Home.kind==Ruimte::Ball && Nth%2?TEXT("SterBal1"):Names[Home.kind]); Nth++;
        if(One && Home.kind==Ruimte::Helper) if(auto* Skin=PlekSkin(One,TEXT("laknieuw"))) Skin->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(Nth%2?FColor(0xf3,0xb6,0x1f):FColor(0x3f,0x7f,0xb8)));
        S.Items.Add(One);
    }
    S.Sled=Loose(TEXT("SterSlee")); if(auto* Skin=S.Sled?PlekSkin(S.Sled,TEXT("laknieuw")):nullptr) Skin->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor(0xe4,0x45,0x2b)));
    // The lamps of the rooms. No shadows: they hang in the middle of what they light.
    struct FLamp { double X,Y,Z,Reach,Power; int Tint; };
    static const FLamp Lamps[FRuimteShow::Lamps]={{0.,0.,3.6,15.,120.,0xfff8ee},{-26.5,0.,2.8,13.,34.,0xcfe6ff},{29.,0.,5.4,15.,115.,0xfff6dc},{0.,25.,3.4,14.,105.,0xfff0d8},{0.,-22.,3.,12.,52.,0xffdcb0},{0.,0.,-4.,11.,30.,0xe8f3ff},
        {-14.5,0.,1.6,8.,16.,0xf2f7ff},{14.5,0.,1.6,8.,16.,0xf2f7ff},{0.,-12.,1.5,8.,15.,0xf2f7ff},{0.,12.8,1.5,8.,15.,0xf2f7ff}};
    for(int i=0;i<FRuimteShow::Lamps;i++) {
        auto* L=S.Lamp[i]=Part<UPointLightComponent>(); L->SetRelativeLocation(FVector(Spaceport::StationX+Lamps[i].X,Spaceport::StationY+Lamps[i].Y,Spaceport::StationZ+Lamps[i].Z)*100.);
        L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(float(Lamps[i].Power)); L->SetAttenuationRadius(float(Lamps[i].Reach*100.)); L->SetSourceRadius(60.f); L->SetCastShadows(false); L->SetVisibility(false);
        L->SetLightColor(FLinearColor::FromSRGBColor(FColor((Lamps[i].Tint>>16)&255,(Lamps[i].Tint>>8)&255,Lamps[i].Tint&255)));
    }
    S.Fill=Part<UPointLightComponent>(); S.Fill->SetIntensityUnits(ELightUnits::Candelas); S.Fill->SetIntensity(9.f); S.Fill->SetAttenuationRadius(1100.f); S.Fill->SetSourceRadius(90.f); S.Fill->SetSpecularScale(.15f); S.Fill->SetCastShadows(false); S.Fill->SetVisibility(false);
    S.Fill->SetLightColor(FLinearColor(1.f,.95f,.88f));
    // The moon.
    const double Mx=Ruimte::MoonX,My=Ruimte::MoonY; const auto On=[&](double x,double y) { return FVector(x,y,Ruimte::Moon(Mx+x,My+y)-Ruimte::MoonZ); };
    S.Moon=Part<USceneComponent>(); S.Moon->SetRelativeLocation(FVector(Mx,My,Ruimte::MoonZ)*100.);
    for(const TCHAR* Name:{TEXT("MaanBol"),TEXT("MaanKaas")}) Clean(KitPiece(S.Moon,Kit,Name,FVector::ZeroVector,0.));
    S.Eagle=Clean(KitPiece(S.Moon,Kit,TEXT("MaanAdelaar"),On(Ruimte::EagleX,Ruimte::EagleY),0.));
    S.Moon->SetVisibility(false,true);
    S.Flag=Loose(TEXT("MaanVlag")); if((S.Bowl=Loose(TEXT("MaanHelm")))) S.Bowl->SetCastShadow(false);
    if((S.Mice=Pawn->CastMesh(TEXT("/Game/Werf/SM_WerfMaanMuis.SM_WerfMaanMuis"),Ruimte::MouseCount,20000.f))) { S.MiceNow.Init(FTransform(FQuat::Identity,FVector(0.,0.,-90000.)),Ruimte::MouseCount); S.MiceWas=S.MiceNow; }
    S.Steps=Pawn->CastMesh(TEXT("/Game/Werf/SM_WerfMaanStap.SM_WerfMaanStap"),260,9000.f); S.Bites=Pawn->CastMesh(TEXT("/Game/Werf/SM_WerfMaanHap.SM_WerfMaanHap"),24,9000.f);
    for(auto* One:{S.Steps,S.Bites}) if(One) One->SetCastShadow(false);
    if((S.Jets=Pawn->CastMesh(TEXT("/Game/Werf/SM_WerfRaketVlam.SM_WerfRaketVlam"),4,0.f))) { S.Jets->SetCastShadow(false); S.JetsNow.Init(FTransform(FQuat::Identity,FVector(0.,0.,-90000.)),4); S.JetsWas=S.JetsNow; }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_RUIMTE %s, %d things"),S.Sled && S.Eagle && S.Flag && S.Mice && S.Steps && S.Bites && S.Jets && S.Light[0]?TEXT("ready"):TEXT("incomplete"),S.Items.Num());
}

// Stars that were not there before round six come after all the others: which ones he has is saved by their order.
void FIslandBuilder::WerfStars()
{
    auto& G=Pawn->Game;
    G.AddPickup(Item::Star,HalInside.x+22.,HalInside.y+15.2,Ground+2.2);                                   // where the belt with the cases comes out: whoever rides along finds it
    G.AddPickup(Item::Star,PortEdge+kade_::TopX+.3,PortY+kade_::TopY+4.4,Ground+kade_::TopZ+1.2);           // on top of the giraffe
    G.AddPickup(Item::Star,PortEdge-13.+7.3,PortY-61.,schip_::HoldFloor+1.2);                              // down in the hold of the ship
    for(const auto& At:{FVector2D(-52.,38.),FVector2D(96.,-70.)}) {                                        // on the moon: in the cheese, and far out
        const double X=Ruimte::MoonX+At.X,Y=Ruimte::MoonY+At.Y; G.AddPickup(Item::Star,X,Y,Ruimte::Moon(X,Y)+2.6);
    }
}
