// Places to find outside the cities, and what is hollow under the land: tunnels of the roads, the cave by the hidden beach, the hot
// springs in the snow, the rope bridge over the red canyon, the lookout on the north cape, the wreck where the desert meets the sea, and arches of rock.
// The shapes that he can feel come from IslandShape.cpp (Halls, Tarns, Below). Included by IslandWorld.cpp after IslandWegen.inl.

// Flat stones of any shape, gathered into one mesh. Corners go round; the side they show is the one `Out` points to.
struct FIslandBuilder::FMason
{
    TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> U;
    void Quad(const FVector& A,const FVector& B,const FVector& C,const FVector& D,const FVector& Out)
    {
        const int K=P.Num(); const FVector Along=(B-A).GetSafeNormal(),Up=FVector::CrossProduct(Out,Along).GetSafeNormal();
        for(const FVector& V:{A,B,C,D}) { P.Add(V*100.); N.Add(Out); U.Add({FVector::DotProduct(V,Along)/3.,FVector::DotProduct(V,Up)/3.}); }
        if(FVector::DotProduct(FVector::CrossProduct(C-A,B-A),Out)>0.) I.Append({K,K+1,K+2,K,K+2,K+3}); else I.Append({K,K+2,K+1,K,K+3,K+2});
    }
    UProceduralMeshComponent* Done(FIslandBuilder& By,UMaterialInterface* Skin,bool bShadow=true)
    {
        if(!I.Num()) return nullptr;
        auto* Mesh=By.Part<UProceduralMeshComponent>(); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(bShadow);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,U,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Mesh->SetMaterial(0,Skin);
        P.Reset(); N.Reset(); I.Reset(); U.Reset(); return Mesh;
    }
};

// The inside of a tunnel or a cave: walls and vault a hand wider than what stops him, a floor, and at every open end a front.
void FIslandBuilder::Hollowed()
{
    UMaterialInterface* Masonry=Finishes.FindRef(0x9a968c); UMaterialInterface* Bare=MaterialNamed(TEXT("Limestone")); if(!Masonry) Masonry=Color(0x9a968c,true,true); if(!Bare) Bare=Masonry;
    TMap<FString,TArray<FTransform>> Rows;
    for(const auto& H:shape::Halls()) if(!brug::Eigen(H.name) && FCStringAnsi::Strncmp(H.name,"vuur",4)) {     // those with a face of their own stand in IslandBruggen.inl, the volcano in IslandTochtPlek.inl
        // Walked through again in even steps: what is drawn of a tunnel begins just inside its front, and a cave is fine enough for its folds.
        std::vector<Waypoint> Line; std::vector<double> Halves,Highs;
        { std::vector<double> Sum{0.}; for(size_t k=1;k<H.line.size();k++) Sum.push_back(Sum.back()+FMath::Sqrt(FMath::Square(H.line[k].x-H.line[k-1].x)+FMath::Square(H.line[k].y-H.line[k-1].y)));
          const double All=Sum.back(); const int Bits=FMath::CeilToInt(All/(H.cave?1.3:5.)); size_t K=1;
          for(int k=0;k<=Bits;k++) { const double S=All*k/Bits; while(K+1<Sum.size() && Sum[K]<S) K++; const double T=FMath::Clamp((S-Sum[K-1])/FMath::Max(.01,Sum[K]-Sum[K-1]),0.,1.); const Waypoint &A=H.line[K-1],&B=H.line[K];
              Line.push_back({FMath::Lerp(A.x,B.x,T),FMath::Lerp(A.y,B.y,T),FMath::Lerp(A.z,B.z,T)}); Halves.push_back(FMath::Lerp(H.half[K-1],H.half[K],T)); Highs.push_back(FMath::Lerp(H.high[K-1],H.high[K],T)); } }
        const int Count=int(Line.size()),Round=H.cave?34:22; double Run=0.;
        const auto At=[&](int i) { const Waypoint& W=Line[size_t(FMath::Clamp(i,0,Count-1))]; return FVector(W.x,W.y,W.z); };
        const auto Ahead=[&](int i) { return (At(i+1)-At(i-1)).GetSafeNormal2D(); };
        TArray<FVector> P,N; TArray<FVector2D> U; TArray<int32> I;
        const int Start=H.cave?4:2;      // the first rows stand in front of the rock
        for(int i=H.open0?Start:0;i<(H.open1?Count-Start:Count);i++) {
            const FVector C=At(i),D=Ahead(i),S(-D.Y,D.X,0.); const double Half=Halves[size_t(i)],High=Highs[size_t(i)]; if(i) Run+=(C-At(i-1)).Size2D();
            for(int k=0;k<=Round;k++) {
                // Up along one wall, over, and down along the other.
                const double A=PI*(double(k-2)/(Round-4)); const bool Wall0=k<2,Wall1=k>Round-2;
                double Off=Wall0?-1.:Wall1?1.:-FMath::Cos(A),Up=Wall0 || Wall1?((k==0 || k==Round)?-.6:High*.25):High*(.5+.5*FMath::Sin(A));
                double More=.12; if(H.cave) { const FVector2D Q(C.X+S.X*Off*Half,C.Y+S.Y*Off*Half); More=.15+FMath::Max(0.,.9*FMath::PerlinNoise3D(FVector(Q.X*.23,Q.Y*.23,Up*.31))+.5*FMath::PerlinNoise3D(FVector(Q.X*.71,Q.Y*.71,Up*.8))+.35)*FMath::Min(1.,Half/5.); }
                const FVector Inward=(-S*Off*FMath::Max(.2,1.-FMath::Max(0.,Up/High-.5))-FVector(0.,0.,1.)*FMath::Max(0.,Up/High-.45)).GetSafeNormal();
                P.Add((C+S*Off*Half+FVector(0.,0.,Up)-Inward*More)*100.); N.Add(Inward); U.Add({Run/3.,k*(PI*Half+High)/Round/3.});
                if(P.Num()>Round+1 && k) { const int B=P.Num()-1,Row=Round+1; I.Append({B-Row-1,B-1,B,B-Row-1,B,B-Row}); }
            }
        }
        for(int k=0;k<I.Num();k+=3) { const FVector F=FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]); if((F|(N[I[k]]+N[I[k+1]]+N[I[k+2]]))<0.) Swap(I[k+1],I[k+2]); }
        if(H.cave) { // the noise bends the wall: what it looks like follows from the triangles
            for(FVector& V:N) V=FVector::ZeroVector;
            for(int k=0;k<I.Num();k+=3) { const FVector F=FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]); for(int m=0;m<3;m++) N[I[k+m]]+=F; }
            for(FVector& V:N) V=V.GetSafeNormal();
        }
        auto* Lining=Part<UProceduralMeshComponent>(); Lining->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Lining->CreateMeshSection_LinearColor(0,P,I,N,U,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Lining->SetMaterial(0,H.cave?Bare:Masonry);
        // The floor. In a cave it dips where a lake lies.
        P.Reset(); N.Reset(); U.Reset(); I.Reset(); constexpr int Across=16; Run=0.;
        for(int i=0;i<Count;i++) {
            const FVector C=At(i),D=Ahead(i),S(-D.Y,D.X,0.); const double Half=Halves[size_t(i)]+.4; if(i) Run+=(C-At(i-1)).Size2D();
            for(int k=0;k<=Across;k++) {
                const double Off=(2.*k/Across-1.)*Half; const FVector Q=C+S*Off; const double In=FMath::Clamp(Off,-Half+.5,Half-.5);
                const double Z=H.cave?shape::Below(C.X+S.X*In,C.Y+S.Y*In,C.Z+1.,C.Z):C.Z;
                P.Add(FVector(Q.X,Q.Y,Z+(H.cave?.0:.02))*100.); N.Add(FVector::UpVector); U.Add({Run/3.,Off/3.});
                if(i && k) { const int B=P.Num()-1,Row=Across+1; I.Append({B-Row-1,B-1,B,B-Row-1,B,B-Row}); }
            }
        }
        for(int k=0;k<I.Num();k+=3) if(FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]).Z<0.) Swap(I[k+1],I[k+2]);
        auto* Bottom=Part<UProceduralMeshComponent>(); Bottom->SetCollisionEnabled(ECollisionEnabled::NoCollision); Bottom->SetCastShadow(false);
        Bottom->CreateMeshSection_LinearColor(0,P,I,N,U,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        if(auto* Skin=Finishes.FindRef(H.cave?0xb59a6a:0x8f897d)) Bottom->SetMaterial(0,Skin);
        for(int End=0;End<2;End++) if(End?H.open1:H.open0) {
            const int First=End?Count-1:0,Way=End?-1:1; const FVector In=Ahead(First)*double(Way),Side(-In.Y,In.X,0.),Foot=At(First); const double Half=Halves[size_t(First)],High=Highs[size_t(First)];
            Mark(Foot.X+In.X*8.,Foot.Y+In.Y*8.,14.,Half+9.,FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X)),3);
            if(H.cave) {
                // Rocks round the mouth, half in the hill: a dark hole that he has to discover.
                static const TCHAR* Stones[]={TEXT("stone_moss_a2"),TEXT("stone_moss_a4"),TEXT("stone_moss_a1"),TEXT("stone_moss_a5"),TEXT("stone_moss_a6"),TEXT("stone_moss_a3")};
                for(int k=0;k<9;k++) {
                    const double A=PI*(k/8.),R=1.+.18*(k%2),Off=-FMath::Cos(A)*(Half+1.9)*R,Up=FMath::Sin(A)*(High+1.1)*R-.8;
                    const FVector Q=Foot+In*(7.2+.9*(k%3))+Side*Off+FVector(0.,0.,Up);
                    Rows.FindOrAdd(Stones[(k*5+1)%6]).Add(FTransform(FRotator(k*17.,k*71.,k*29.),Q*100.,FVector(1.5+.25*(k%3))));
                }
                for(double E:{-1.,1.}) { const FVector Q=Foot+In*8.+Side*E*(Half+2.2); Wall_(Q,FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X)),2.6,1.7,Foot.Z+High*.7); }
                continue;
            }
            // The front of a tunnel: a wall of stone with a round opening, wings that step down into the hill, a coping, its name and a lamp on either side.
            const double Near=5.6,Far=10.6,Wing=Half+11.; constexpr int Bits=44; FMason M;
            const auto Crown=[&](double X) { const double A=FMath::Abs(X); return A<Half+3.?High+5.2:FMath::Lerp(High+4.,3.2,FMath::Clamp((A-Half-3.)/8.,0.,1.)); };
            const auto Arch=[&](double X) { const double T=FMath::Abs(X)/Half; return T<1.?High*(.5+.5*FMath::Sqrt(1.-T*T)):-3.; };
            const auto Spot=[&](double X,double Deep,double Up) { return Foot+Side*X+In*Deep+FVector(0.,0.,Up); };
            for(int k=0;k<Bits;k++) {
                double A=FMath::Lerp(-Wing,Wing,double(k)/Bits),B=FMath::Lerp(-Wing,Wing,double(k+1)/Bits); for(double E:{-Half,Half}) { if(FMath::Abs(A-E)<Wing/Bits) A=E; if(FMath::Abs(B-E)<Wing/Bits) B=E; } if(B-A<.02) continue;
                const double Mid=(A+B)*.5; const bool Open=FMath::Abs(Mid)<Half; const double La=Open?Arch(A):-3.,Lb=Open?Arch(B):-3.,Ta=Crown(A),Tb=Crown(B);
                M.Quad(Spot(A,Near,La),Spot(B,Near,Lb),Spot(B,Near,Tb),Spot(A,Near,Ta),-In); M.Quad(Spot(A,Near,Ta),Spot(B,Near,Tb),Spot(B,Far,Tb),Spot(A,Far,Ta),FVector::UpVector);
                if(Open) M.Quad(Spot(A,Near,La),Spot(B,Near,Lb),Spot(B,Far,Lb),Spot(A,Far,La),(Spot(0.,Near,High*.4)-Spot(Mid,Near,(La+Lb)*.5)).GetSafeNormal());
            }
            for(double E:{-1.,1.}) { M.Quad(Spot(E*Half,Near,-1.),Spot(E*Half,Far,-1.),Spot(E*Half,Far,High*.5),Spot(E*Half,Near,High*.5),-Side*E); M.Quad(Spot(E*Wing,Near,-3.),Spot(E*Wing,Far,-3.),Spot(E*Wing,Far,Crown(Wing)),Spot(E*Wing,Near,Crown(Wing)),Side*E); }
            M.Done(*this,Finishes.FindRef(0xa7a297)?Finishes.FindRef(0xa7a297):Masonry);
            const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X));
            // The stones of the arch stand out a little, and so does the coping.
            for(int k=0;k<=14;k++) { const double A=PI*k/14.; const FVector Q=Spot(-FMath::Cos(A)*(Half+.45),Near-.12,High*.5+FMath::Sin(A)*(High*.5+.45)); Put(Box,k==7?0xe0d6c2:0xc4b8a3,Q,{.5,1.02,k==7?1.5:1.05},FRotator(0.,Yaw,0.)+FRotator(0.,0.,0.)); }
            Put(Box,0xd3c8b4,Spot(0.,Near-.1,High+5.3),{1.1,Half*2.+6.8,.42},FRotator(0.,Yaw,0.));
            Label(*FString(UTF8_TO_TCHAR(H.name)).ToUpper(),Spot(0.,Near-.16,High+3.3),1.5,Yaw+180.,0x3a3a36);
            for(double E:{-1.,1.}) {
                const FVector Q=Spot(E*(Half+1.8),Near-.45,High*.62); Put(Box,Ink,Q,{.5,.34,.7},FRotator(0.,Yaw,0.)); Put(Sphere,0xfff0d0,Q-In*.1-FVector(0.,0.,.1),FVector(.34),FRotator::ZeroRotator,false); Lantern(Q-In*.5,FLinearColor(1.f,.78f,.5f),420.,.4);
                Wall_(Spot(E*(Half+.15+(Wing-Half)*.5),(Near+Far)*.5,0.),Yaw,(Far-Near)*.5,(Wing-Half)*.5,Foot.Z+High+4.);
                // Red and white posts lead him in.
                for(int k=0;k<4;k++) { const FVector B=Spot(E*(Half-.55),Near-5.-k*5.,0.); Weak(Brittle::Bollard,[&]{ const double Z=Terrain(B.X,B.Y); Put(Cylinder,White,{B.X,B.Y,Z+.55},{.16,.16,1.1}); Put(Cylinder,Red,{B.X,B.Y,Z+.8},{.17,.17,.3}); }); }
            }
            { Block Lintel{Spot(0.,(Near+Far)*.5,0.).X,Spot(0.,(Near+Far)*.5,0.).Y,(Far-Near)*.5,Half+.3,Foot.Z+High+5.2,Foot.Z+High+.1}; Lintel.turn=FMath::DegreesToRadians(Yaw); Pawn->Game.walls.push_back(Lintel); }
        }
        if(!H.cave) {
            // Lamps along both sides, and a kerb.
            double Next=12.; Run=0.;
            for(int i=1;i<Count;i++) {
                const FVector A=At(i-1),B=At(i),D=Ahead(i),S(-D.Y,D.X,0.),D0=Ahead(i-1),S0(-D0.Y,D0.X,0.); const double Half=Halves[size_t(i)]; Run+=(B-A).Size2D();
                for(double E:{-1.,1.}) { Beam(A+S0*E*(Half-.35)+FVector(0.,0.,.1),B+S*E*(Half-.35)+FVector(0.,0.,.1),.7,0xbdb6a6,.3); Beam(A+S0*E*(Half-.02)+FVector(0.,0.,1.),B+S*E*(Half-.02)+FVector(0.,0.,1.),.1,i%2?0xe8e4d8:0xc0392b,.34); }
                if(Run<Next) continue; Next+=15.;
                for(double E:{-1.,1.}) { const FVector Q=B+S*E*(Half-.25)+FVector(0.,0.,4.3); Put(Box,0xffe6b4,Q,{1.5,.16,.3},FRotator(0.,D.Rotation().Yaw,0.),false); Lantern(Q-S*E*.5,FLinearColor(1.f,.80f,.54f),560.,.5); }
            }
        }
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key)) Group->AddInstances(Row.Value,false,false);
}

// Water that stands higher than the sea.
void FIslandBuilder::HighWater()
{
    auto* Wet=MaterialNamed(TEXT("Pool")); auto* Mist=MaterialAt(TEXT("M_Spray"));
    FRandomStream Luck(6121); TMap<FString,TArray<FTransform>> Rows;
    for(const Basin& B:shape::Tarns()) {
        if(island::zuid::Mine(B.x,B.y)) continue;      // the south draws its own
        double Vault; const bool Inside=shape::Vault(B.x,B.y,Vault),Spring=!Inside && B.halfX<20.; const double R=B.halfX+(Inside?0.:2.);
        constexpr int Rings=9,Row=41; TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I;
        for(int j=0;j<=Rings;j++) for(int i=0;i<Row;i++) {
            const double A=i*2.*PI/(Row-1),X=B.x+FMath::Cos(A)*R*j/Rings,Y=B.y+FMath::Sin(A)*R*j/Rings; P.Add(Point(X,Y,B.level)); N.Add(FVector::UpVector); UV.Add({X-B.x,Y-B.y});
            if(i && j) { const int K=j*Row+i; for(const int T:{K-Row-1,K-1,K,K-Row-1,K,K-Row}) I.Add(T); }
        }
        for(int k=0;k<I.Num();k+=3) if(FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]).Z<0.) Swap(I[k+1],I[k+2]);
        auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false);
        Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Wet);
        Mark(B.x,B.y,B.halfX,B.halfX,0.,3);
        if(Inside) {
            // Crystals that light the cave up, along the far wall of the lake.
            if(auto* Shine2=MaterialAt(TEXT("M_Crystal"))) {
                static const FLinearColor Hues[]={{.16f,.62f,1.f},{.62f,.22f,1.f},{.12f,1.f,.62f}};
                for(int h=0;h<3;h++) {
                    auto* Glow=UMaterialInstanceDynamic::Create(Shine2,Pawn); Glow->SetVectorParameterValue(TEXT("Tint"),Hues[h]); Glow->SetScalarParameterValue(TEXT("Glow"),1.5f); Pawn->GrowthSkins.Add(Glow);
                    auto* Set=Part<UInstancedStaticMeshComponent>(); Set->SetCollisionEnabled(ECollisionEnabled::NoCollision); Set->SetStaticMesh(Pawn->LandModel(TEXT("crystal_a"))); if(!Set->GetStaticMesh()) break;
                    for(int m=0;m<Set->GetNumMaterials();m++) Set->SetMaterial(m,Glow);
                    for(int i=h;i<30;i+=3) {
                        const double A=.9+i*.155,Far=B.halfX+3.2+1.6*(i%3); const FVector Q(B.x+FMath::Cos(A)*Far,B.y+FMath::Sin(A)*Far,0.); const double Z=shape::Below(Q.X,Q.Y,B.level+1.,-99.); if(Z<-50.) continue;
                        Set->AddInstance(FTransform(FRotator(-12.+(i%4)*7.,i*53.,-10.+(i%3)*9.),FVector(Q.X,Q.Y,Z-.1)*100.,FVector(.8+.35*(i%4)))); if(i%5==h) Pawn->Galas.Add({FVector(Q.X,Q.Y,Z+2.2),Hues[h],1100.f,13.f,i%3});
                    }
                }
            }
            continue;
        }
        // Stones round the edge, with gaps where he walks in.
        const int Count=int(B.halfX*(Spring?3.2:1.7));
        for(int i=0;i<Count;i++) {
            const double A=i*2.*PI/Count+Luck.FRandRange(-.12f,.12f); if(FMath::Sin(A*(Spring?2.:3.)+B.x)>.35) continue;
            const double D=B.halfX*(Spring?1.02:.72)+Luck.FRandRange(-.3f,1.1f),X=B.x+FMath::Cos(A)*D,Y=B.y+FMath::Sin(A)*D,Z=Terrain(X,Y),Size=Luck.FRandRange(.45f,Spring?.95f:1.5f);
            static const TCHAR* Stones[]={TEXT("stone_moss_b1"),TEXT("stone_moss_b2"),TEXT("stone_moss_b3"),TEXT("stone_moss_b4"),TEXT("stone_moss_b6")};
            Rows.FindOrAdd(Stones[Luck.RandRange(0,4)]).Add(FTransform(FRotator(0.,Luck.FRandRange(0.f,360.f),0.),Point(X,Y,Z-.18*Size),FVector(Size)));
        }
        if(!Spring) continue;
        Pawn->Growth.Muds.Add({FVector(B.x,B.y,B.level),B.halfX*.9,0.,true});
        // Steam over the hot springs.
        if(Mist) {
            TArray<FVector> Mp,Mn; TArray<FVector2D> Mu,Kind; TArray<int32> Mi;
            for(int k=0;k<7;k++) { const double A=k*2.4,D=B.halfX*.62*FMath::Sqrt((k+.5)/7.); const FVector At(B.x+FMath::Cos(A)*D,B.y+FMath::Sin(A)*D,B.level+.6+.25*(k%3)); const int F=Mp.Num();
                for(int c=0;c<4;c++) { Mp.Add(At*100.); Mn.Add(FVector::UpVector); Mu.Add({double(c==1 || c==2),double(c>=2)}); Kind.Add({FMath::Frac(k*.6180339+B.x*.1),1.}); } for(const int c:{0,1,2,0,2,3}) Mi.Add(F+c); }
            auto* Steam=Part<UProceduralMeshComponent>(); Steam->SetCollisionEnabled(ECollisionEnabled::NoCollision); Steam->SetCastShadow(false); Steam->SetBoundsScale(3.f);
            Steam->CreateMeshSection_LinearColor(0,Mp,Mi,Mn,Mu,Kind,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
            Steam->SetMaterial(0,Mist); Steam->SetTranslucentSortPriority(6); Pawn->Ocean.Above.Add(Steam);
        }
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key,true,0.f)) Group->AddInstances(Row.Value,false,false);
}

// The rope bridge over the gorge: planks on two ropes, hand ropes that hang from posts at both ends.
void FIslandBuilder::RopeBridge(const RoadSpan& S)
{
    const CountryRoad& R=CountryRoads()[size_t(S.way)]; const double Long=S.to-S.from,Half=R.half;
    const auto At=[&](double Along,double Side,double Up) { double Turn=0.; const Waypoint P=RoadAt(R,Along,&Turn); return FVector(P.x-FMath::Sin(Turn)*Side,P.y+FMath::Cos(Turn)*Side,P.z+Up); };
    const int Planks=int(Long/.42);
    for(int i=0;i<=Planks;i++) {
        const double A=S.from+Long*i/Planks; const FVector D=(At(A+.3,0.,0.)-At(A-.3,0.,0.)).GetSafeNormal(); FRotator Lie=D.Rotation(); Lie.Yaw+=((i*37)%7-3)*.7; Lie.Roll=((i*23)%5-2)*.8;
        Put(Box,i%5?(i%3?0x8a5a33:0x976342):0x6b4423,At(A,0.,-.05),{.34,Half*2.-.06*((i*13)%4),.075},Lie);
    }
    const int Bits=FMath::CeilToInt(Long/2.1);
    for(double E:{-1.,1.}) {
        for(int i=0;i<Bits;i++) {
            const double A=S.from+Long*i/Bits,B=S.from+Long*(i+1)/Bits; const auto Hang=[&](int k) { return 1.15+.06*FMath::Sin(k*1.7); };
            Beam(At(A,E*Half,Hang(i)),At(B,E*Half,Hang(i+1)),.07,0xc9ad7a); Beam(At(A,E*(Half-.12),-.12),At(B,E*(Half-.12),-.12),.09,0xa98d5c); Beam(At(A,E*Half,.55),At(B,E*Half,.55),.045,0xc9ad7a);
            Beam(At(A,E*(Half-.06),-.1),At(A,E*Half,Hang(i)),.045,0xb79c6a); Beam(At(A,E*(Half-.06),-.1),At(B,E*Half,Hang(i+1)),.03,0xb79c6a);
            Fence_(At(A,E*(Half+.1),0.),At(B,E*(Half+.1),0.),1.2,.2,-.5);
        }
        for(double End:{S.from-.4,S.to+.4}) {
            const FVector Foot=At(End,E*(Half+.16),0.); const double Z=Terrain(Foot.X,Foot.Y);
            Put(Cylinder,0x6b4423,{Foot.X,Foot.Y,Z+1.1},{.42,.42,3.8}); Put(Cylinder,0x5a3a1e,{Foot.X,Foot.Y,Z+3.05},{.5,.5,.16}); for(double U:{.55,1.15}) Put(Cylinder,0xc9ad7a,{Foot.X,Foot.Y,Foot.Z+U},{.52,.52,.2}); Wall_(Foot,0.,.24,.24,Z+3.);
            const FVector Out=(At(End,0.,0.)-At(End<S.from?S.from+3.:S.to-3.,0.,0.)).GetSafeNormal2D()*3.4+Foot; Beam({Foot.X,Foot.Y,Z+2.8},{Out.X,Out.Y,Terrain(Out.X,Out.Y)},.08,0xa98d5c);
        }
    }
}

// Ribs of an old ship that stick out of the sand: he walks in between them.
void FIslandBuilder::Wreck(double X,double Y,double Heading)
{
    const FVector Mid(X,Y,Terrain(X,Y)-.9); const FQuat Lie=FQuat(FRotator(3.5,Heading,0.))*FQuat(FVector(1.,0.,0.),FMath::DegreesToRadians(17.));
    const auto At=[&](double Along,double Side,double Up) { return Mid+Lie.RotateVector(FVector(Along,Side,Up)); };
    const auto Broad=[](double U) { const double T=FMath::Abs(U)/16.5; return 4.5*FMath::Sqrt(FMath::Max(0.,1.-FMath::Pow(T,U>0.?2.2:4.))); };
    // How far out the skin of the ship is at a height: round below, straight above.
    const auto Skin=[&](double U,double H) { return Broad(U)*FMath::Pow(FMath::Clamp(H/4.2,0.,1.),.42); };
    Beam(At(-15.5,0.,0.),At(13.,0.,0.),.62,0x5a3a1e,.7); Beam(At(13.,0.,0.),At(17.2,0.,4.6),.55,0x5a3a1e,.6); Beam(At(17.2,0.,4.6),At(22.5,0.,6.6),.34,0x6b4423,.34); Beam(At(-15.5,0.,0.),At(-17.,0.,5.4),.6,0x5a3a1e,.62);
    int Nth=0;
    for(double U=-14.4;U<15.;U+=1.75,Nth++) for(double E:{-1.,1.}) {
        const double Tall=E>0.?(Nth%4==2?2.6:5.2+.5*((Nth*7)%3)):(Nth%5==1?1.8:3.6+.6*((Nth*5)%3)); FVector Last=At(U,0.,.1);
        for(int k=1;k<=7;k++) { const double H=Tall*k/7.; const FVector Next=At(U,E*Skin(U,H),H); Beam(Last,Next,.34,Nth%3?0x6b4423:0x5a3a1e,.3); Last=Next; }
        const FVector F=At(U,E*Skin(U,2.2),0.); if(Tall>2.) { Block One{F.X,F.Y,.3,.3,F.Z+5.}; Pawn->Game.walls.push_back(One); }
    }
    // Planks that still hold: rows with holes in them.
    for(int Rowe=0;Rowe<8;Rowe++) for(double E:{-1.,1.}) for(double U=-14.4;U<13.3;U+=1.75) {
        const int Dice=(Rowe*31+int((U+20.)*7.)+(E>0.?0:13))%10; const double H=.55+Rowe*.52; if(H>(E>0.?4.6:2.7) || Dice<(Rowe>3?6:3)) continue;
        Beam(At(U-.1,E*(Skin(U,H)+.1),H),At(U+1.85,E*(Skin(U+1.75,H)+.1),H),.09,Dice%2?0x7d5a3a:0x6b4a2c,.42);
    }
    for(double U:{-10.,-3.,4.}) Beam(At(U,-Skin(U,3.4),3.4),At(U,Skin(U,3.4),3.6),.3,0x6b4423,.3);
    // A piece of the deck, the mast that broke off beside it, and a chest under the stern.
    for(int k=0;k<9;k++) Beam(At(-14.5,-2.6+k*.62,3.9),At(-9.6-.5*(k%3),-2.6+k*.62,3.9),.56,k%2?0x8a5a33:0x7d5a3a,.1);
    Beam(At(1.,0.,.3),At(1.6,.4,6.6),.55,0x6b4423,.55); const FVector Fall=Mid+FRotator(0.,Heading+62.,0.).RotateVector(FVector(9.,3.,0.)),Tip=Fall+FRotator(0.,Heading+62.,0.).RotateVector(FVector(11.,0.,0.));
    Beam({Fall.X,Fall.Y,Terrain(Fall.X,Fall.Y)+.3},{Tip.X,Tip.Y,Terrain(Tip.X,Tip.Y)+.2},.5,0x6b4423,.5); Beam({Tip.X-1.5,Tip.Y-2.5,Terrain(Tip.X,Tip.Y)+.4},{Tip.X+.6,Tip.Y+2.6,Terrain(Tip.X,Tip.Y)+.5},.22,0x7d5a3a,.22);
    Fence_({Fall.X,Fall.Y,Terrain(Fall.X,Fall.Y)},{Tip.X,Tip.Y,Terrain(Tip.X,Tip.Y)},.55,.5); { const FVector K=At(-15.5,0.,0.),L=At(13.,0.,0.); Fence_({K.X,K.Y,K.Z},{L.X,L.Y,L.Z},.42,.6); }
    const FVector C=At(-11.6,1.4,1.1); const double Z=Terrain(C.X,C.Y);
    Put(Box,0x6b4423,{C.X,C.Y,Z+.30},{.80,1.30,.60}); Put(Box,0xffc21e,{C.X,C.Y,Z+.56},{.66,1.14,.14}); for(double E:{-1.,0.,1.}) Put(Box,0xd9a520,{C.X,C.Y+E*.52,Z+.31},{.84,.09,.64});
    Put(Box,0x7d5230,{C.X+.46,C.Y,Z+.92},{.16,1.30,.68}); for(int i=0;i<22;i++) Put(Cylinder,i%5?0xffd23a:0xfff0a8,{C.X-.24+.024*((i*7)%22),C.Y-.48+.045*((i*13)%22),Z+.64+.02*(i%4)},{.13,.13,.03}); Wall(C.X,C.Y,.9,1.4,Z+.7);
    Mark(X,Y,20.,8.,Heading,3);
}

// A rock with a hole in it, out in the water off the northern cliffs: a boat fits through.
void FIslandBuilder::SeaArch(double X,double Y,double Heading,double Wide,double Tall)
{
    const FVector D=FRotator(0.,Heading,0.).Vector(),S(-D.Y,D.X,0.); const double K=Wide/32.;
    for(int i=0;i<13;i++) {
        const double T=i*PI/12.; const FVector Q=FVector(X,Y,0.)+D*(Wide*FMath::Cos(T));
        Put(Boulder,0,{Q.X,Q.Y,Tall*FMath::Sin(T)},FVector(285.,245.,504.)*K,FRotator(90.-i*15.,Heading,0.)); const FVector R=Q+S*11.*K; Put(Boulder,0,{R.X,R.Y,Tall*FMath::Sin(T)+1.5},FVector(340.,172.,490.)*K,FRotator(90.-i*15.,Heading+7.,6.));
    }
    struct Layer { double Low,Top,Left,Right; };
    static const Layer Parts[]={{-99.,10.,-35.2,-13.5},{10.,18.,-35.4,-9.5},{18.,26.,-34.6,-4.},{-99.,10.,15.,32.2},{10.,18.,10.,32.8},{18.,26.,3.,31.8},{26.,34.,-30.,28.4},{34.,40.,-24.,24.},{40.,43.,-17.,20.}};      // measured on the arch by the marina (Water)
    for(const Layer& L:Parts) { const FVector Q=FVector(X,Y,0.)+D*((L.Left+L.Right)*.5*K)+S*5.5*K; Block One{Q.X,Q.Y,(L.Right-L.Left)*.5*K,20.*K,L.Top*Tall/26.,L.Low<-50.?-99.:L.Low*Tall/26.}; One.turn=FMath::DegreesToRadians(Heading); Pawn->Game.walls.push_back(One); }
}

// A place with a view: a floor of stone, a wall to lean on, a bench, a telescope that works, and room to park.
void FIslandBuilder::Outlook(double X,double Y,double Heading,bool Glass)
{
    if(Uitzicht_(X,Y,Heading,Glass)) return;                              // the stone one of the crossings (IslandBruggenWeg.inl)
    const double Z=Terrain(X,Y),R=6.2; const FVector D=FRotator(0.,Heading,0.).Vector();
    Put(Cylinder,0x86827a,{X,Y,Z-.35},{R*2.+.8,R*2.+.8,1.}); Put(Cylinder,0xa7a297,{X,Y,Z-.3},{R*2.,R*2.,.92}); Pawn->Game.walls.push_back({X,Y,R*.72,R*.72,Z+.16}); Mark(X,Y,R+1.,R+1.,0.,3);
    for(int i=-7;i<7;i++) {
        const double A=FMath::DegreesToRadians(Heading+i*15.),B=FMath::DegreesToRadians(Heading+(i+1)*15.); const FVector P(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R,Z+.16),Q(X+FMath::Cos(B)*R,Y+FMath::Sin(B)*R,Z+.16);
        Beam(P+FVector(0.,0.,.4),Q+FVector(0.,0.,.4),.36,0xa7a297,.84); Beam(P+FVector(0.,0.,.88),Q+FVector(0.,0.,.88),.52,0xd3c8b4,.13); Fence_(P,Q,.95,.42,-1.5);
    }
    const FVector Seat=FVector(X,Y,Z+.16)-D*2.6; Place(TEXT("prop/prop_life_bench_a"),Seat,Heading);
    if(!Glass) return;
    const FVector T=FVector(X,Y,Z+.16)+D*(R-1.5);
    Put(Cylinder,0x2b5f8a,T+FVector(0.,0.,.55),{.2,.2,1.1}); Put(Cylinder,0x24272a,T+FVector(0.,0.,.03),{.8,.8,.06}); Put(Cylinder,0xd9a520,T+FVector(0.,0.,1.28)+D*.12,{.3,.3,1.15},FRotator(80.,Heading,0.)); Put(Cylinder,0x24272a,T+FVector(0.,0.,1.36)+D*.7,{.36,.36,.16},FRotator(80.,Heading,0.));
    Put(Box,0x2b5f8a,T+FVector(0.,0.,1.1),{.24,.4,.2},FRotator(0.,Heading,0.)); Wall_(T,Heading,.3,.3,Z+1.6);
    const FVector Eye=T-D*.9; Pawn->Game.spots.push_back({"telescoop",Eye.X,Eye.Y,Z+.16,FMath::DegreesToRadians(Heading),1.5});
}

// A brown board with a white picture: he cannot read, but he sees where the way goes.
void FIslandBuilder::Picture_(double X,double Y,double Heading,int What)
{
    using V=FVector2D;
    static const TArray<TArray<V>> Drawn[]={
        {{V(-.72,-.62),V(-.72,.1),V(-.5,.52),V(0.,.72),V(.5,.52),V(.72,.1),V(.72,-.62)},{V(-.42,-.3),V(-.2,-.18),V(0.,-.3),V(.2,-.18),V(.42,-.3)},{V(-.3,-.6),V(-.1,-.48),V(.1,-.6),V(.3,-.48)}},                                  // 0 a cave with water in it
        {{V(-.7,-.2),V(-.5,-.6),V(.5,-.6),V(.7,-.2)},{V(-.36,-.06),V(-.22,.16),V(-.44,.4),V(-.3,.66)},{V(0.,-.06),V(.14,.16),V(-.08,.4),V(.06,.66)},{V(.36,-.06),V(.5,.16),V(.28,.4),V(.42,.66)}},                                    // 1 a hot spring
        {{V(-.75,-.1),V(-.5,-.55),V(.4,-.55),V(.72,.06),V(-.75,-.1)},{V(-.1,-.1),V(.14,.7)},{V(-.3,.3),V(.4,.42)},{V(-.8,-.7),V(-.4,-.62),V(0.,-.7),V(.4,-.62),V(.8,-.7)}},                                                              // 2 a wreck
        {{V(-.72,-.55),V(-.72,.62)},{V(.72,-.55),V(.72,.62)},{V(-.72,.5),V(-.36,.2),V(0.,.1),V(.36,.2),V(.72,.5)},{V(-.72,-.1),V(-.36,-.32),V(0.,-.4),V(.36,-.32),V(.72,-.1)},{V(-.36,.2),V(-.36,-.32)},{V(0.,.1),V(0.,-.4)},{V(.36,.2),V(.36,-.32)}},      // 3 the rope bridge
        {{V(-.7,.1),V(.62,.56)},{V(-.1,.28),V(-.42,-.64)},{V(-.1,.28),V(.22,-.64)},{V(-.1,.28),V(-.1,-.64)},{V(.56,.72),V(.7,.36)}},                                                                                                     // 4 a telescope
        {{V(-.8,-.6),V(-.24,.3),V(-.08,.18),V(.08,.18),V(.24,.3),V(.8,-.6),V(-.8,-.6)},{V(-.16,.36),V(-.34,.7)},{V(0.,.36),V(0.,.76)},{V(.16,.36),V(.34,.7)}},                                                                           // 5 the volcano
        {{V(-.78,0.),V(-.4,.34),V(0.,.46),V(.4,.34),V(.78,0.),V(.4,-.34),V(0.,-.46),V(-.4,-.34),V(-.78,0.)},{V(0.,.32),V(.12,0.),V(0.,-.32),V(-.12,0.),V(0.,.32)}},                                                                       // 6 the eye of the dragon
        {{V(-.62,.12),V(-.36,.5),V(0.,.64),V(.36,.5),V(.62,.12),V(-.62,.12)},{V(0.,.12),V(0.,-.6)},{V(-.8,-.6),V(-.4,-.5),V(0.,-.6),V(.4,-.5),V(.8,-.6)}}};                                                                               // 7 a beach
    const double Z=Terrain(X,Y); const FVector D=FRotator(0.,Heading,0.).Vector(),S(-D.Y,D.X,0.),Mid(X,Y,Z+2.35);
    Weak(Brittle::Sign,[&]{
        for(double E:{-.75,.75}) Put(Box,0x6b4423,FVector(X,Y,Z+1.6)+S*E-D*.05,{.14,.14,3.4},FRotator(0.,Heading,0.));
        Put(Box,White,Mid,{.07,2.16,1.96},FRotator(0.,Heading,0.)); Put(Box,0x7a4a24,Mid+D*.02,{.07,2.02,1.82},FRotator(0.,Heading,0.));
        for(const auto& Line:Drawn[What]) for(int i=0;i+1<Line.Num();i++) Beam(Mid+D*.075-S*Line[i].X*.95+FVector(0.,0.,Line[i].Y*.95),Mid+D*.075-S*Line[i+1].X*.95+FVector(0.,0.,Line[i+1].Y*.95),.1,White,.1);
    });
}

// Signs along the roads outside the cities: red and white arrows on the outside of every tight bend, a picture where a road leaves for somewhere special.
void FIslandBuilder::Signs()
{
    const auto& All=CountryRoads();
    for(const CountryRoad& R:All) if(R.rank<3) {
        const double Long=RoadLength(R); double Last=-99.;
        const auto Bend=[&](double S) { double A=0.,B=0.; RoadAt(R,FMath::Max(0.,S-9.),&A); RoadAt(R,FMath::Min(Long,S+9.),&B); return FMath::FindDeltaAngleRadians(A,B)/18.; };
        for(double S=24.;S<Long-24.;S+=3.) {
            const double B=Bend(S); if(FMath::Abs(B)<1./58. || S-Last<13.) continue;
            double Yaw=0.; const Waypoint P=RoadAt(R,S,&Yaw); const double Out=B>0.?-1.:1.; const FVector D(FMath::Cos(Yaw),FMath::Sin(Yaw),0.),N(-D.Y*Out,D.X*Out,0.),At=FVector(P.x,P.y,0.)+N*(R.half+2.1);
            if(OnRoad(At.X,At.Y) || RailKeep(At.X,At.Y) || RoadSpanAt(int(&R-All.data()),S)) continue;
            Last=S; const double Z=Terrain(At.X,At.Y),Face=FMath::RadiansToDegrees(FMath::Atan2(-N.Y,-N.X)); if(Z<P.z-1.6 || Z>P.z+1.8) continue;
            if(Bocht_(At.X,At.Y,Z,-N)) continue;
            // Two arrows, one for either way; both faces look at the road.
            Weak(Brittle::Sign,[&]{
                Put(Box,0x8b9298,{At.X,At.Y,Z+.7},{.08,.08,1.4}); Put(Box,0xc0392b,{At.X,At.Y,Z+1.25},{.05,1.5,.62},FRotator(0.,Face,0.));
                const FVector F=-N*.045,C(At.X,At.Y,Z+1.25);
                for(double E:{-.38,.38}) for(double U:{-1.,1.}) Beam(C+F+D*(E+(E>0.?-.14:.14))+FVector(0.,0.,U*.24),C+F+D*(E+(E>0.?.14:-.14)),.03,White,.13);
            });
        }
    }
    if(Wijzers_()) return;
    struct FTo { const char* Way; double Along; int What; };
    static const FTo Where[]={{"raket",30.,0},{"strand",30.,7},{"kaap",30.,4},{"hoog",930.,1},{"hoog",2420.,2},{"dorp",30.,7},{"vuur",30.,5},{"kloofpad",7.,3},{"kloofpad",-7.,3}};
    for(const FTo& T:Where) for(const CountryRoad& R:All) if(!FCStringAnsi::Strcmp(R.id,T.Way)) {
        const double Long=RoadLength(R),S=T.Along<0.?Long+T.Along:T.Along; double Yaw=0.; const Waypoint P=RoadAt(R,S,&Yaw); if(T.Along<0.) Yaw+=PI;
        for(double Off:{R.half+3.2,-R.half-3.2}) { const double X=P.x-FMath::Sin(Yaw)*Off,Y=P.y+FMath::Cos(Yaw)*Off; if(OnRoad(X,Y) || RailKeep(X,Y) || Terrain(X,Y)<1.) continue; Picture_(X,Y,FMath::RadiansToDegrees(Yaw)+180.,T.What); break; }
    }
}

// All of them together.
void FIslandBuilder::Finds()
{
    Hollowed(); HighWater(); Ring();                                      // the water of the rivers follows the drawn ground: a step of its own, after GroundMesh
    for(const RoadSpan& S:RoadSpans()) if(S.look==3 && !brug::Eigen(S)) RopeBridge(S);
    Wreck(1112.,-2052.,64.);                                              // where the desert runs into the sea
    SeaArch(560.,-3830.,20.,30.,25.); SeaArch(-3880.,-1500.,60.,26.,22.); SeaArch(5480.,-420.,118.,24.,20.);
    Outlook(738.,-3652.,-32.,true);                                       // from the north cape over the pack ice to the penguins
    for(const shape::Bay& B:shape::Laybys()) {
        // A lay-by: gravel up to the asphalt, a wall towards the view, a bench.
        Put(Cylinder,0xb59a6a,{B.x,B.y,B.z-.32},{18.4,18.4,.74}); Mark(B.x,B.y,9.4,9.4,0.,3); const FVector D=FRotator(0.,B.yaw,0.).Vector(); Outlook(B.x+D.X*1.8,B.y+D.Y*1.8,B.yaw,B.glass);
    }
    // Poles in the sand show where one can cross to the other island.
    TArray<FVector2D> Poles; { const auto& Bar=shape::Bar(); for(size_t k=0;k+1<Bar.size();k++) for(double T:{0.,.5}) { const FVector2D A(Bar[k].x,Bar[k].y),B(Bar[k+1].x,Bar[k+1].y),D=(B-A).GetSafeNormal(); const FVector2D P=FMath::Lerp(A,B,T); Poles.Add(P+FVector2D(-D.Y,D.X)*9.); } }
    for(const FVector2D& P:Poles) Weak(Brittle::Bollard,[&]{ const double Z=Terrain(P.X,P.Y); Put(Cylinder,0x7d5a3a,{P.X,P.Y,Z+1.1},{.14,.14,3.2}); for(int k=0;k<3;k++) Put(Cylinder,k%2?White:Red,{P.X,P.Y,Z+2.1+k*.22},{.2,.2,.22}); });
    Signs();
}
