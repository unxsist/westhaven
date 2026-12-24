// The rivers: their water, from the spring to the sea. The bed lies in the land (Bedded in IslandShape.cpp), the current carries him (Game::Downstream).
// Part of FIslandBuilder, included by IslandWorld.cpp after IslandVondsten.inl.

void FIslandBuilder::RiverWater()
{
    auto* Brook=MaterialAt(TEXT("M_Brook")); auto* Veils=MaterialAt(TEXT("M_Fall")); auto* Froth=MaterialAt(TEXT("M_Foam")); auto* Mist=MaterialAt(TEXT("M_Spray")); if(!Brook) return;
    // The water of the big rivers knows how deep it is: its edge fades over wet gravel into the bank (Tools/TochtArt.py). Is the file not there, then it is the water of the brooks.
    UMaterialInterface* Own=FPackageName::DoesPackageExist(TEXT("/Game/Island/Tocht/M_Rivier"))?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Tocht/M_Rivier.M_Rivier"),nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
    FRandomStream Luck(4177); TMap<FString,TArray<FTransform>> Rows; int Falls2=0; double All=0.;
    // A cloth of rows of points: normals from its own triangles, turned towards Face.
    const auto Cloth=[&](const TArray<FVector>& P,const TArray<FVector2D>& UV,int Row,UMaterialInterface* Skin,int Sort,const TArray<FVector2D>& Deep=TArray<FVector2D>()) {
        TArray<int32> I; TArray<FVector> N; N.Init(FVector::ZeroVector,P.Num());
        for(int j=1;j<P.Num()/Row;j++) for(int i=1;i<Row;i++) { const int A=j*Row+i; for(const int T:{A-Row-1,A-1,A,A-Row-1,A,A-Row}) I.Add(T); }
        for(int k=0;k<I.Num();k+=3) { FVector Nn=FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]); if(Nn.Z<0.) { Swap(I[k+1],I[k+2]); Nn=-Nn; } for(int m=0;m<3;m++) N[I[k+m]]+=Nn; }
        for(FVector& V:N) V=V.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
        auto* Mesh=Part<UProceduralMeshComponent>(); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,Deep,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Mesh->SetMaterial(0,Skin); if(Sort) Mesh->SetTranslucentSortPriority(Sort); return Mesh;
    };
    for(const auto& Line:shape::Rivers()) {
        const int Count=int(Line.size()); if(Count<4) continue; const double Long=Line.back().run; All+=Long;
        // Anywhere on it: the place, how high the water, half its width, and which way it goes.
        struct FSpot { FVector At,Way; double Half=1.,Slope=0.; bool bUnder=false; };
        const auto Along=[&](double Run) {
            Run=FMath::Clamp(Run,0.,Long); int K=FMath::Clamp(int(Run/Long*(Count-1)),0,Count-2); while(K>0 && Line[size_t(K)].run>Run) K--; while(K<Count-2 && Line[size_t(K+1)].run<Run) K++;
            const auto &A=Line[size_t(K)],&B=Line[size_t(K+1)]; const double T=(Run-A.run)/FMath::Max(.01,B.run-A.run); FSpot S;
            const auto Way=[&](int k) { const auto &P=Line[size_t(FMath::Max(0,k-1))],&Q=Line[size_t(FMath::Min(Count-1,k+1))]; return FVector(Q.x-P.x,Q.y-P.y,0.).GetSafeNormal(); };
            S.At=FVector(FMath::Lerp(A.x,B.x,T),FMath::Lerp(A.y,B.y,T),FMath::Lerp(A.z,B.z,FMath::SmoothStep(0.,1.,T)*.5+T*.5)); S.Way=FMath::Lerp(Way(K),Way(K+1),T).GetSafeNormal(); S.Half=FMath::Lerp(A.half,B.half,T); S.Slope=FMath::Lerp(A.slope,B.slope,T); S.bUnder=A.under; return S;
        };
        // The water, in lengths of sixty metres that each disappear on their own when nobody looks.
        constexpr double Bit=2.,Length=60.; const int Row=Own?17:11;
        const auto Wide=[&](const FSpot& S) { return S.Half*1.12+1.1; };
        // How far it reaches on both sides: to where the ground, as it is drawn (in planes of a few metres), really stands above the water. Without that its own straight edge lay bare in the open.
        const int Rows2=FMath::CeilToInt(Long/Bit)+1; TArray<FVector2D> Kant; TArray<bool> Dicht; Kant.SetNum(Rows2); Dicht.SetNum(Rows2);
        for(int j=0;j<Rows2;j++) { const FSpot S=Along(j*Bit); const double W=Wide(S); Kant[j]={W,W}; Dicht[j]=S.bUnder; }
        if(Own) {
            for(int j=0;j<Rows2;j++) if(!Dicht[j]) { const FSpot S=Along(j*Bit); const FVector Side(-S.Way.Y,S.Way.X,0.);
                for(int E=0;E<2;E++) for(double D=S.Half*.7;D<S.Half*1.12+5.;D+=.4) { const FVector Q=S.At+Side*(E?D:-D); if(Drawn(Q.X,Q.Y)>S.At.Z+.10) { Kant[j][E]=D+.6; break; } } }
            for(int Pass=0;Pass<2;Pass++) { const TArray<FVector2D> Was=Kant; for(int j=1;j+1<Rows2;j++) Kant[j]=FVector2D::Max(Was[j],(Was[j-1]+Was[j]*2.+Was[j+1])*.25); }
        }
        for(double From=0.;From<Long-.5;From+=Length) {
            const double To=FMath::Min(Long,From+Length); const int Steps=FMath::Max(1,FMath::CeilToInt((To-From)/Bit)); TArray<FVector> P; TArray<FVector2D> UV,Deep;
            for(int j=0;j<=Steps;j++) {
                const double Run=FMath::Lerp(From,To,double(j)/Steps); const FSpot S=Along(Run); const FVector Side(-S.Way.Y,S.Way.X,0.);
                const double K=FMath::Clamp(Run/Bit,0.,Rows2-1.001); const int K0=int(K); const FVector2D W=FMath::Lerp(Kant[K0],Kant[K0+1],K-K0);
                bool bCave=false; for(int k=FMath::Max(0,K0-10);k<=FMath::Min(Rows2-1,K0+10);k++) bCave|=Dicht[k];      // under the mountain, and just before it, the drawn land says nothing about the bed
                // Where it ends in the sea it dives under the waves, so that there is no edge to be seen.
                const double Sink=S.At.Z<.12?-.30*(1.-S.At.Z/.12):0.;
                for(int i=0;i<Row;i++) {
                    const double U=double(i)/(Row-1),Off=FMath::Lerp(-W.X,W.Y,U); FVector Q=S.At+Side*Off+FVector(0.,0.,Sink+.03*FMath::Sin(Run*1.3+i)-.05*FMath::Square((U-.5)*2.));
                    if(Own) {
                        double Under=.9*(1.-FMath::Square(FMath::Min(1.,FMath::Abs(Off)/S.Half)))+.12;
                        if(!bCave) { const double Land=Drawn(Q.X,Q.Y); if(i==0 || i==Row-1) Q.Z=FMath::Min(Q.Z,Land-.06); Under=Q.Z-Land; }      // the outer hem always goes into the ground
                        if(S.At.Z<.6) Under=FMath::Max(Under,.12*(1.-S.At.Z/.6));
                        Deep.Add({Under,Off});
                    }
                    P.Add(Q*100.); UV.Add({U,Run});
                }
            }
            Cloth(P,UV,Row,Own?Own:Brook,0,Deep);
        }
        for(double Run=3.;Run<Long;Run+=7.) { const FSpot S=Along(Run); if(S.At.Z>.1) Pawn->Growth.Muds.Add({S.At,S.Half*.8,0.,true}); }
        // Where it goes down as steeply as a stair, water hangs in the air: veils, foam where it lands, and mist over the high ones.
        for(int k=1;k+1<Count;k++) {
            if(Line[size_t(k)].slope<.62) continue; const int First=k-1; while(k+1<Count && Line[size_t(k)].slope>.42) k++; const auto &Top=Line[size_t(First)],&Foot=Line[size_t(FMath::Min(Count-1,k))]; const double Fall=Top.z-Foot.z; if(Fall<2.2 || !Veils || !Froth) continue;
            Falls2++; const FSpot Land=Along(Foot.run); const double Shift=FMath::Frac(Falls2*.618)*6.;
            for(int Layer=0;Layer<(Fall>5.?2:1);Layer++) {
                TArray<FVector> P; TArray<FVector2D> UV; constexpr int Across=17; const int Steps=FMath::CeilToInt((Foot.run-Top.run)/.7)+2; double Down=0.; FVector Last;
                for(int j=0;j<=Steps;j++) {
                    const double T=double(j)/Steps; const FSpot S=Along(FMath::Lerp(Top.run-.6,Foot.run+.4,T)); const FVector Side(-S.Way.Y,S.Way.X,0.); const FVector Mid=S.At+S.Way*(Layer*.55*T)+FVector(0.,0.,.14+Layer*.16+.35*FMath::Sin(PI*T)); if(j) Down+=(Mid-Last).Size(); Last=Mid;
                    for(int i=0;i<Across;i++) { const double U=double(i)/(Across-1); P.Add((Mid+Side*((U-.5)*2.*S.Half*(1.02-.1*Layer))+FVector(0.,0.,.10*FMath::Sin(U*11.+Shift+Layer*2.)))*100.); UV.Add({U,Down}); }
                }
                auto* Skin=UMaterialInstanceDynamic::Create(Veils,Pawn); Skin->SetScalarParameterValue(TEXT("Shift"),float(Shift+Layer*1.4)); Skin->SetScalarParameterValue(TEXT("Thin"),Layer?.35f:.05f); Skin->SetScalarParameterValue(TEXT("Wide"),float(Land.Half*2.)); Pawn->GrowthSkins.Add(Skin);
                Cloth(P,UV,Across,Skin,1+Layer);
            }
            {   // The first UV of the foam is metres from the middle of the fall: across is its long side.
                const double Far=FMath::Clamp(3.+Fall*.55,4.,9.); TArray<FVector> P; TArray<FVector2D> UV; constexpr int Side2=15;
                for(int j=0;j<Side2;j++) { const double F=(double(j)/(Side2-1)*1.25-.25)*Far; const FSpot S=Along(Foot.run+F); const FVector Side(-S.Way.Y,S.Way.X,0.); for(int i=0;i<Side2;i++) { const double A=(double(i)/(Side2-1)-.5)*2.*Wide(S)*.96; P.Add((S.At+Side*A+FVector(0.,0.,.06))*100.); UV.Add({F,A}); } }
                auto* Skin=UMaterialInstanceDynamic::Create(Froth,Pawn); Skin->SetScalarParameterValue(TEXT("Half"),float(Land.Half*.75)); Skin->SetScalarParameterValue(TEXT("Far"),float(Far)); Pawn->GrowthSkins.Add(Skin); Cloth(P,UV,Side2,Skin,1);
            }
            if(Mist && Fall>4.) {
                TArray<FVector> P,N; TArray<FVector2D> UV,Kind; TArray<int32> I; const FVector Side(-Land.Way.Y,Land.Way.X,0.);
                for(int m=0;m<8;m++) { const FVector At=Land.At+Land.Way*(.4+1.1*(m%3))+Side*((m/7.-.5)*1.7*Land.Half)+FVector(0.,0.,.3); const int A=P.Num(); for(int c=0;c<4;c++) { P.Add(At*100.); N.Add(FVector::UpVector); UV.Add({double(c==1 || c==2),double(c>=2)}); Kind.Add({FMath::Frac(m*.6180339+Falls2*.27),0.}); } for(const int c:{0,1,2,0,2,3}) I.Add(A+c); }
                auto* Mesh=Part<UProceduralMeshComponent>(); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false); Mesh->SetBoundsScale(3.f);
                Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,Kind,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Mesh->SetMaterial(0,Mist); Mesh->SetTranslucentSortPriority(6); Pawn->Ocean.Above.Add(Mesh);
            }
        }
        // Stones where the water meets the bank, in clumps and gaps; more of them where it hurries. Red ones in the dry lands.
        static const TCHAR* Mossy[]={TEXT("stone_moss_b1"),TEXT("stone_moss_b2"),TEXT("stone_moss_b3"),TEXT("stone_moss_b4"),TEXT("stone_moss_b6"),TEXT("stone_moss_a6"),TEXT("stone_moss_a4")};
        static const TCHAR* Bare2[]={TEXT("stone_boulder_b"),TEXT("stone_boulder_c"),TEXT("stone_boulder_d")};
        for(double Run=2.;Run<Long-10.;Run+=Luck.FRandRange(1.1f,2.6f)) {
            const FSpot S=Along(Run); if(S.At.Z<.5) continue; const double Hurry=FMath::Clamp(S.Slope*3.,0.,1.); const FVector Side(-S.Way.Y,S.Way.X,0.);
            const shape::Country Here=shape::CountryAt(S.At.X,S.At.Y); const bool Dry=Here.first==shape::Biome::Desert || Here.first==shape::Biome::Lava,Cold=Here.first==shape::Biome::Snow || Here.first==shape::Biome::Tundra;
            for(double E:{-1.,1.}) {
                if(FMath::PerlinNoise2D(FVector2D(S.At.X*.045+E*7.,S.At.Y*.045))<.16-.5*Hurry || Luck.FRand()>.45+.5*Hurry) continue;
                const double Off=S.Half*Luck.FRandRange(.98f,1.22f)+.3,Size=Luck.FRandRange(.35f,.95f)*(1.+.6*Hurry); const FVector Q=S.At+Side*(E*Off); if(OnRoad(Q.X,Q.Y) || RailKeep(Q.X,Q.Y) || (S.bUnder && Off>S.Half*1.1)) continue;
                Rows.FindOrAdd(Dry || S.bUnder?Bare2[Luck.RandRange(0,2)]:Mossy[Luck.RandRange(0,6)]).Add(FTransform(FRotator(Luck.FRandRange(-12.f,12.f),Luck.FRandRange(0.f,360.f),Luck.FRandRange(-12.f,12.f)),FVector(Q.X,Q.Y,S.At.Z-.16-.12*Size)*100.,FVector(Size*(Dry || S.bUnder?.55:1.))));
            }
            // Reeds stand in the quiet water of the pools, ferns lean over it.
            if(!Dry && !Cold && !S.bUnder && S.Slope<.05 && Luck.FRand()<.5f) for(double E:{-1.,1.}) if(FMath::PerlinNoise2D(FVector2D(S.At.X*.03+E*3.,S.At.Y*.03+5.))>.12) { const FVector Q=S.At+Side*(E*S.Half*Luck.FRandRange(.92f,1.08f)); if(!OnRoad(Q.X,Q.Y)) Rows.FindOrAdd(Luck.FRand()<.65f?TEXT("reeds_a"):TEXT("fern_a")).Add(FTransform(FRotator(0.,Luck.FRandRange(0.f,360.f),0.),FVector(Q.X,Q.Y,S.At.Z-.22)*100.,FVector(Luck.FRandRange(.6f,1.05f)))); }
        }
        // Underground: crystals on both walls that light his way.
        if(auto* Shine=MaterialAt(TEXT("M_Crystal"))) {
            static const FLinearColor Hues[]={{.16f,.62f,1.f},{.62f,.22f,1.f},{.12f,1.f,.62f}}; UInstancedStaticMeshComponent* Sets[3]={}; int Nth=0;
            for(double Run=0.;Run<Long;Run+=3.4) {
                const FSpot S=Along(Run); if(!S.bUnder) continue; const int H=(Nth++/4)%3; const FVector Side(-S.Way.Y,S.Way.X,0.);
                if(!Sets[H]) {
                    auto* Glow=UMaterialInstanceDynamic::Create(Shine,Pawn); Glow->SetVectorParameterValue(TEXT("Tint"),Hues[H]); Glow->SetScalarParameterValue(TEXT("Glow"),1.5f); Pawn->GrowthSkins.Add(Glow);
                    Sets[H]=Part<UInstancedStaticMeshComponent>(); Sets[H]->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sets[H]->SetStaticMesh(Pawn->LandModel(TEXT("crystal_a"))); if(!Sets[H]->GetStaticMesh()) break; for(int m=0;m<Sets[H]->GetNumMaterials();m++) Sets[H]->SetMaterial(m,Glow);
                }
                const double E=Nth%2?1.:-1.; double Off=S.Half+1.; while(Off<S.Half+14. && shape::Below(S.At.X+Side.X*E*(Off+.6),S.At.Y+Side.Y*E*(Off+.6),S.At.Z+1.2,-99.)>-50. && shape::Below(S.At.X+Side.X*E*(Off+.6),S.At.Y+Side.Y*E*(Off+.6),S.At.Z+1.2,-99.)<S.At.Z+2.) Off+=.3;
                const FVector Q=S.At+Side*(E*Off); Sets[H]->AddInstance(FTransform(FRotator(E*14.+Luck.FRandRange(-9.f,9.f),Luck.FRandRange(0.f,360.f),Luck.FRandRange(-9.f,9.f)),FVector(Q.X,Q.Y,S.At.Z+.15)*100.,FVector(Luck.FRandRange(.8f,2.1f))));
                if(Nth%4==1) Pawn->Galas.Add({FVector(Q.X-Side.X*E*1.2,Q.Y-Side.Y*E*1.2,S.At.Z+2.),Hues[H],1300.f,15.f,Nth%3});
            }
        }
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key,true,0.f)) Group->AddInstances(Row.Value,false,false);
    UE_LOG(LogTemp,Display,TEXT("ISLAND_RIVERS %d rivers, %.0f m, %d falls"),int(shape::Rivers().size()),All,Falls2);
}

// A yellow duck of rubber with a hole in the middle, a metre across: he sits in it, and it stands beside the river as high as a house door.
void FIslandBuilder::Duck(UProceduralMeshComponent* Mesh)
{
    int Section=0; TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV;
    const auto Grid=[&](int A,int B,auto&& At) { const int First=P.Num(); for(int j=0;j<=A;j++) for(int i=0;i<=B;i++) { FVector Q,M; At(2.*PI*j/A,double(i)/B,Q,M); P.Add(Q*100.); N.Add(M); UV.Add({double(j)/A,double(i)/B}); if(i && j) { const int K=First+j*(B+1)+i,R=B+1; I.Append({K-R-1,K-1,K,K-R-1,K,K-R}); } } };
    const auto Ball=[&](FVector C,FVector Half) { Grid(16,10,[&](double A,double V,FVector& Q,FVector& M) { const double E=PI*V; const FVector D(FMath::Sin(E)*FMath::Cos(A),FMath::Sin(E)*FMath::Sin(A),FMath::Cos(E)); Q=C+D*Half; M=(D/Half).GetSafeNormal(); }); };
    const auto Done=[&](int32 Hex) { for(int k=0;k<I.Num();k+=3) if((FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]])|(N[I[k]]+N[I[k+1]]+N[I[k+2]]))<0.) Swap(I[k+1],I[k+2]);
        Mesh->CreateMeshSection_LinearColor(Section,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Mesh->SetMaterial(Section++,Color(Hex)); P.Reset(); N.Reset(); I.Reset(); UV.Reset(); };
    constexpr double Big=.45,Small=.165;
    Grid(36,14,[&](double A,double V,FVector& Q,FVector& M) { const double E=2.*PI*V; M=FVector(FMath::Cos(E)*FMath::Cos(A),FMath::Cos(E)*FMath::Sin(A),FMath::Sin(E)); Q=FVector(Big*FMath::Cos(A),Big*FMath::Sin(A),0.)+M*Small; });
    Ball({Big+.07,0.,.20},{.105,.10,.17}); Ball({Big+.10,0.,.42},{.145,.135,.135}); Ball({-Big-.13,0.,.12},{.13,.09,.09}); Done(0xffc81e);
    Ball({Big+.255,0.,.395},{.085,.075,.030}); Done(0xf2701c);
    for(double E:{-1.,1.}) Ball({Big+.175,E*.088,.465},{.032,.026,.036}); Done(0x17181c);
    for(double E:{-1.,1.}) Ball({Big+.196,E*.099,.478},{.011,.010,.012}); Done(0xffffff);
}
void FIslandBuilder::Ring()
{
    const auto Loose=[&] { auto* Mesh=NewObject<UProceduralMeshComponent>(Pawn); Mesh->SetupAttachment(Pawn->GetRootComponent()); Mesh->SetMobility(EComponentMobility::Movable); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetUsingAbsoluteLocation(true); Mesh->SetUsingAbsoluteRotation(true); Mesh->SetUsingAbsoluteScale(true); Mesh->SetVisibility(false); Mesh->RegisterComponent(); Duck(Mesh); return Mesh; };
    Pawn->Band=Loose(); for(int k=0;k<3;k++) Pawn->MateBands.Add(Loose());
    // Where he gets in and where he comes to the sea: a jetty, a pile of rings, and a duck as big as a van that looks out over the water.
    const auto Show=[&](const FVector& At,double Yaw,double Size,double Tip=0.) { auto* D=Part<UProceduralMeshComponent>(); D->SetCollisionEnabled(ECollisionEnabled::NoCollision); Duck(D); D->SetWorldTransform(FTransform(FRotator(Tip,Yaw,0.),At*100.,FVector(Size))); };
    for(int End=0;End<2;End++) {
        double Looks=0.; const Waypoint Q=End?shape::DuckEnd(&Looks):shape::DuckStart(&Looks); const FVector To(FMath::Cos(Looks),FMath::Sin(Looks),0.),Side(-To.Y,To.X,0.),Bank(Q.x,Q.y,Q.z); const double Yaw=FMath::RadiansToDegrees(Looks);
        const auto On=[&](double Ahead,double Aside) { const FVector P=Bank+To*Ahead+Side*Aside; return FVector(P.X,P.Y,Terrain(P.X,P.Y)); };
        {   const FVector P=On(-4.5,8.); Show(P+FVector(0.,0.,.55),Yaw-24.,3.6); Wall_(P,Yaw-24.,2.2,2.1,P.Z+1.1); Mark(P.X,P.Y,3.4,3.4,Yaw,3); }
        if(End) continue;
        shape::Flow F; const FVector Mid=Bank+To*5.; const double Water=shape::Current(Mid.X,Mid.Y,F)?F.z:Q.z-.3,Top=Water+.42;
        // Planks from the bank to a third of the way across, on posts.
        for(int k=0;k<17;k++) { const FVector P=Bank+To*(-1.6+k*.46); Put(Box,k%5==2?0x8a5a33:k%2?0xa87443:0x976342,{P.X,P.Y,Top-.05},{.42,2.6-.05*((k*7)%3),.1},FRotator(0.,Yaw+((k*13)%5-2)*.5,0.)); }
        { const FVector P=Bank+To*2.1; Wall_(P,Yaw,3.9,1.3,Top); Mark(P.X,P.Y,4.4,1.8,Yaw,3); }
        for(double A:{-1.2,2.2,5.6}) for(double E:{-1.36,1.36}) { const FVector P=Bank+To*A+Side*E; Put(Cylinder,0x6b4423,{P.X,P.Y,Top-.5},{.2,.2,2.4}); }
        // The rings hang on a post and lie in a heap; one of them half in the water.
        const FVector Pile=On(-2.6,-3.2); for(int k=0;k<4;k++) Show(Pile+FVector(.05*(k%2),.04*(k%3),.18+.31*k),Yaw+k*67.,1.05); Wall_(Pile,Yaw,.62,.62,Pile.Z+1.3); Mark(Pile.X,Pile.Y,1.2,1.2,Yaw,3);
        { const FVector P=Bank+To*3.2-Side*2.3; Show({P.X,P.Y,Water+.05},Yaw+140.,1.05,-4.); }
    }
}

// Whoever plays along and floats down a river sits in a ring too: that follows from where he is.
template<class T> static void MatesAfloat(const T& Pilot,TArray<FTransform>& Out,double Time)
{
    if constexpr(requires { Pilot.HomeOthers; }) for(const auto& O:Pilot.HomeOthers) {
        shape::Flow F; if(!O.bFoot || !shape::Current(O.At.X,O.At.Y,F) || O.At.Z>F.z+.35 || O.At.Z<F.z-2.2) continue; const double Rough=FMath::Min(1.,F.pace*.16);
        Out.Add(FTransform(FRotator(4.*Rough*FMath::Sin(Time*3.1+O.Who),FMath::RadiansToDegrees(double(O.Yaw)),5.*Rough*FMath::Sin(Time*2.3+1.+O.Who)),FVector(O.At.X,O.At.Y,F.z+.03)*100.,FVector(1.05)));
    }
}
void AIslandPilot::RingUp(double Dt)
{
    if(MateBands.Num()) { TArray<FTransform> Mates; MatesAfloat(*this,Mates,Game.time); for(int k=0;k<MateBands.Num();k++) if(auto* M=MateBands[k].Get()) { const bool bOn=k<Mates.Num(); if(bOn) M->SetWorldTransform(Mates[k]); if(M->IsVisible()!=bOn) M->SetVisibility(bOn); } }
    if(!Band) return; const auto& R=Game.raft; const bool bShow=R.band>.03 && Game.active==Foot;
    if(!bShow) { if(Band->IsVisible()) Band->SetVisibility(false); return; }
    const Pose& P=Game.Player(); BandTime+=Dt;
    // It lies on the water, or goes along with him through the air; it blows up a little too far and springs back.
    const double Level=Game.swim?Game.tide:P.z+.62,Blow=FMath::Min(1.,R.band),Size=Blow<1.?1.12*FMath::Sin(Blow*PI*.62):1.05,Rough=FMath::Min(1.,R.pace*.16);
    const FRotator Turn(FMath::RadiansToDegrees(P.pitch)+4.*Rough*FMath::Sin(BandTime*3.1),FMath::RadiansToDegrees(P.yaw),5.*Rough*FMath::Sin(BandTime*2.3+1.));
    Band->SetWorldTransform(FTransform(Turn,FVector(P.x,P.y,Level+.03+.02*FMath::Sin(BandTime*2.1))*100.,FVector(FMath::Max(.05,Size)))); if(!Band->IsVisible()) Band->SetVisibility(true);
}
