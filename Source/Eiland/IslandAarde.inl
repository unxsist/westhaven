// The drill on the oil rig, the hole at the rocket, and what lies under the ground between them: eight rooms and the cave with the heart, high above the rig where
// nobody comes, and only seen by whoever falls. How it goes is in IslandAarde.cpp, drawn by IslandAardeShow.cpp; models: Tools/werf/aarde.py. Part of IslandWorld.cpp.

void FIslandBuilder::ThroughTheEarth()
{
    using A=Aarde; auto& G=Pawn->Game; auto& S=Pawn->WerfShow.Diep; const TCHAR* const Kit=TEXT("Werf"); const FRandomStream Kept=Random; const FVector Deep(A::Mid.x,A::Mid.y,A::Mid.z);
    const auto Loose=[&](const TCHAR* Name,const FVector& At,bool bSeen) { auto* One=KitPiece(nullptr,Kit,Name,At,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); if(!bSeen) One->SetVisibility(false); } return One; };
    // Down there only his own two lamps shine. The walls of the rooms keep the sky out (Lumen sees them through their distance fields); the small things need none.
    const auto Below=[&](const FString& Name,const FVector& At) { auto* One=Loose(*Name,At,false); if(One) { if(!Name.Contains(TEXT("Kamer")) && !Name.Contains(TEXT("Grot"))) One->SetAffectDistanceFieldLighting(false); One->SetReceivesDecals(false); } return One; };
    if(!KitPiece(nullptr,Kit,TEXT("AardePijp"),{A::Ends[0].x,A::Ends[0].y,A::Ends[0].z},0.)) { G.werf.aarde.gone=true; Random=Kept; return; }
    A::Stand(G);
    for(int i=0;i<2;i++) {
        const auto& E=A::Ends[i]; const FVector Foot(E.x,E.y,E.z);
        if(i) { KitPiece(nullptr,Kit,TEXT("AardePijp"),Foot,0.); KitPiece(nullptr,Kit,TEXT("AardeHoop"),Foot,0.); Mark(E.x,E.y,5.,5.,0.,3); }
        KitPiece(nullptr,Kit,TEXT("AardeBord"),Foot+FVector(0.,A::BoardY,0.),0.); S.Lid[i]=Loose(TEXT("AardeDeksel"),Foot+FVector(0.,0.,A::Rim+.02),true); S.LidAt[i]=i?3.28:0.;
        S.Drill[i]=Loose(TEXT("AardeBoor"),Foot+FVector(2.06,A::BoardY+.13,3.1),true); for(int k=0;k<2;k++) S.Child[i][k]=Loose(TEXT("AardeKind"),Foot+FVector(2.06,A::BoardY+.18,3.1),false);
    }
    { const auto& E=A::Ends[0]; KitPiece(nullptr,Kit,TEXT("AardeHendel"),{E.x+A::LeverX,E.y+A::LeverY,E.z},0.); S.Arm=Loose(TEXT("AardeArm"),{E.x+A::LeverX,E.y+A::LeverY,E.z+.98},true); }
    const auto Floor=[&](int k) { return Deep+FVector((k<4?-1.:1.)*A::Side,0.,k<4?A::High-30.*(k+1):A::Cave+30.*(k-5)); };
    for(int k=0;k<FAardeShow::Rooms;k++) {
        S.Room[k]=k==4?Below(TEXT("AardeGrot"),Deep):Below(FString::Printf(TEXT("AardeKamer%d"),k),Floor(k)); if(k==4) continue;
        if(auto* One=Below(FString::Printf(TEXT("AardeDing%d"),k),Floor(k))) S.Thing[k]=One->GetStaticMesh();
    }
    S.Heart=Below(TEXT("AardeHart"),Deep); S.Awake=Below(TEXT("AardeWakker"),Deep); S.Asleep=Below(TEXT("AardeSlaapt"),Deep); for(auto*& One:S.Rock) One=Below(TEXT("AardeBrok"),Deep);
    S.Fish=Below(TEXT("AardeVissen"),Floor(0)); S.Jaw=Below(TEXT("AardeKaak"),Floor(1)); S.Dragon=Below(TEXT("AardeDraak"),Floor(3)); S.Bears=Below(TEXT("AardeBeren"),Floor(5)); S.Socks=Below(TEXT("AardeSokken"),Floor(6));
    S.Train=Below(TEXT("AardeTrein"),Floor(7)); S.Mole=Below(TEXT("AardeMol"),Floor(7)); S.MoleArm=Below(TEXT("AardeMolArm"),Floor(7)); for(auto*& One:S.Rabbit) One=Below(TEXT("AardeKonijn"),Floor(8));
    static const int Lies[8]={0,1,2,3,5,6,7,8};
    for(int k=0;k<A::Toys;k++) S.Toy[k]=Below(FString::Printf(TEXT("AardeDing%d"),Lies[k/4]),Floor(Lies[k/4]));
    for(auto& F:S.Fly) { F.Part=Loose(TEXT("AardeDing0"),{A::Ends[0].x,A::Ends[0].y,A::Ends[0].z-60.},false); if(F.Part) F.Part->SetCastShadow(false); }
    for(auto*& L:S.Lamp) {
        L=NewObject<UPointLightComponent>(Pawn); L->SetupAttachment(Pawn->GetRootComponent()); L->SetMobility(EComponentMobility::Movable); L->SetUsingAbsoluteLocation(true); L->SetUsingAbsoluteRotation(true); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f);
        L->SetAttenuationRadius(4200.f); L->SetSourceRadius(40.f); L->SetCastShadows(false); L->SetVisibility(false); L->RegisterComponent();
    }
    S.bReady=S.Lid[0] && S.Room[4] && S.Heart && S.Room[0] && S.Room[8];
    if(!S.bReady) G.werf.aarde.gone=true;
    Random=Kept;
}
