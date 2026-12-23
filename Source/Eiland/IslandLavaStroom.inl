// Two things that run: lava down the volcano, and water over the brim of a fountain (part of IslandWorld.cpp).
// The streams of lava lie on the land as it is drawn. Where they go stands in IslandLavaStroom.cpp, what they look like in Tools/vuur/stroom.hlsl.
// First half: nothing grows there, and the light and the steam know the way. That happens before the land is planted.
void FIslandBuilder::LavaWeg()
{
    auto& Berg=Pawn->Vuur.Berg; { const auto& S=island::stroom::Flows()[1].line[2]; Berg.Vent=FVector(S.x,S.y,Terrain(S.x,S.y)); }
    for(const auto& F:island::stroom::Flows()) for(size_t I=0;I<F.line.size();I++) {
        const auto& S=F.line[I]; const double Z=Terrain(S.x,S.y);
        Mark(S.x,S.y,2.2,S.half*1.7+1.,FMath::RadiansToDegrees(FMath::Atan2(S.ay,S.ax)),2);
        if(I%6==1 && S.hot>.2) Berg.Stream.Add(FVector4(S.x,S.y,Z,S.half*(.8+.8*S.hot)));
        if(I%10==4 && S.hot>.3 && Z>0.) Pawn->Galas.Add({FVector(S.x,S.y,Z+3.2),FLinearColor(1.f,.30f,.05f),float(1700.*S.hot),float(18.+S.half*1.6),0});
        if(F.sea && I+1==F.line.size()) Berg.Seas.Add(FVector(S.x,S.y,0.));
    }
    const auto& Lake=island::stroom::Crater();
    for(int J=0;J<Lake.ny;J+=3) for(int I=0;I<Lake.nx;I+=3) { const double X=Lake.x0+I*Lake.step,Y=Lake.y0+J*Lake.step; if(Lake.Wet(I,J,Terrain(X,Y))) Mark(X,Y,3.8,3.8,0.,2); }
}
// The lake in the crater, from shore to shore round the little cone, as high as it carries him. (It has the skin of M_Lavameer; the ring that came with the cone is no longer drawn.)
void FIslandBuilder::LavaMeer()
{
    const auto& Lake=island::stroom::Crater(); TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I,Corner; TArray<double> Land; Corner.Init(-1,Lake.nx*Lake.ny); Land.Init(0.,Lake.nx*Lake.ny);
    for(int J=0;J<Lake.ny;J++) for(int K=0;K<Lake.nx;K++) Land[J*Lake.nx+K]=Drawn(Lake.x0+K*Lake.step,Lake.y0+J*Lake.step);
    const auto Wet=[&](int K,int J) { return Lake.Wet(K,J,Land[J*Lake.nx+K]); };
    const auto At=[&](int K,int J) {
        int32& C=Corner[J*Lake.nx+K]; if(C>=0) return C; const double X=Lake.x0+K*Lake.step,Y=Lake.y0+J*Lake.step;
        C=P.Add(Point(X,Y,Lake.Top(K,J,Land[J*Lake.nx+K]))); N.Add(FVector(0.,0.,1.)); UV.Add({X-VolcanoX,Y-VolcanoY}); return C;
    };
    for(int J=0;J+1<Lake.ny;J++) for(int K=0;K+1<Lake.nx;K++) if(Wet(K,J) || Wet(K+1,J) || Wet(K,J+1) || Wet(K+1,J+1)) {
        const int32 A=At(K,J),B=At(K+1,J),C=At(K,J+1),D=At(K+1,J+1); for(const int32 T:{A,B,C,B,D,C}) I.Add(T);
    }
    if(!I.Num()) { UE_LOG(LogTemp,Error,TEXT("KNAL no lava in the crater")); return; }
    for(int T=0;T<I.Num();T+=3) if(FVector::CrossProduct(P[I[T+2]]-P[I[T]],P[I[T+1]]-P[I[T]]).Z<0.) Swap(I[T+1],I[T+2]);
    // The material reckons its shore round the middle of the thing it is on; a point deep in the mountain moves that middle away, for this lake has bays.
    { const int32 Far=P.Add(Point(VolcanoX+420.,VolcanoY,-20.)); N.Add(FVector(0.,0.,1.)); UV.Add(FVector2D::ZeroVector); I.Append({Far,Far,Far}); }
    auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false);
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Lavameer.M_Lavameer"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false); Sheet->SetMaterial(0,Skin?Skin:Color(0xff4a0b));
    UE_LOG(LogTemp,Display,TEXT("KNAL lake in the crater: level %.2f, %d triangles"),Lake.level,I.Num()/3-1);
}
// The little cone in the middle of it, with the mouth of the chimney: as KraterVloer has it (his feet go by that), with lumps no higher than his ankles. Its fire: Tools/vuur/kegel.hlsl.
void FIslandBuilder::LavaKegel()
{
    namespace hol=island::tocht::hol; constexpr int Round=168; TArray<FVector2D> Line{{25.,237.6},{23.2,240.6}};
    for(int K=0;K<=26;K++) { const double R=FMath::Lerp(22.,8.2,K/26.); Line.Add({R,K?hol::KraterVloer(R+.001):hol::KraterVloer(21.999)}); }
    for(const FVector2D& Q:{FVector2D(7.6,251.5),FVector2D(7.1,251.2),FVector2D(6.8,250.4),FVector2D(6.6,249.)}) Line.Add(Q);
    const int Rows=Line.Num(); TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I; const double A0=2.*UE_DOUBLE_PI/Round;
    for(int J=0;J<=Round;J++) for(const FVector2D& Q:Line) {
        const double A=(J%Round)*A0,R=Q.X,Lump=.24*FMath::SmoothStep(8.3,11.,R)*(.5*FMath::Sin(A*9.+2.*FMath::Sin(R*.35))+.32*FMath::Sin(A*17.+1.3*FMath::Sin(R*.8+A*3.))+.22*FMath::Sin(R*1.9+2.*FMath::Sin(A*5.))+.16*FMath::Sin(A*31.+R*1.1));
        const double X=R*FMath::Cos(A),Y=R*FMath::Sin(A); P.Add(Point(hol::Cx+X,hol::Cy+Y,Q.Y+Lump)); UV.Add({X,Y});
    }
    N.Init(FVector::ZeroVector,P.Num());
    for(int J=0;J<Round;J++) for(int K=0;K+1<Rows;K++) { const int32 A=J*Rows+K,B=A+Rows; for(const int32 T:{A,B,A+1,B,B+1,A+1}) I.Add(T); }
    for(int T=0;T<I.Num();T+=3) {
        FVector Way=FVector::CrossProduct(P[I[T+2]]-P[I[T]],P[I[T+1]]-P[I[T]]); const FVector2D M=(UV[I[T]]+UV[I[T+1]]+UV[I[T+2]])/3.; const double Out=M.X*Way.X+M.Y*Way.Y;
        if(M.Size()>8.?Way.Z<0.:Out>0.) { Swap(I[T+1],I[T+2]); Way=-Way; }       // the slope looks up, the mouth looks inward
        for(int K=0;K<3;K++) N[I[T+K]]+=Way;
    }
    for(int K=0;K<Rows;K++) { const FVector Both=N[K]+N[Round*Rows+K]; N[K]=N[Round*Rows+K]=Both; }
    for(FVector& V:N) V=V.GetSafeNormal();
    auto* Cone=Part<UProceduralMeshComponent>(); Cone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Lavakegel.M_Lavakegel"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Skin) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING M_Lavakegel"));
    Cone->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false); Cone->SetMaterial(0,Skin?Skin:Color(0x2c2828));
}
void FIslandBuilder::LavaStroom()
{
    LavaMeer(); LavaKegel();
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_LavaStroom.M_LavaStroom"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Skin) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING M_LavaStroom")); return; }
    constexpr int Row=19,Piece_=36; int Sheets=0,Faces=0;
    const auto Any=[](double A,double B) { const double Q=FMath::Sin(A*12.9898+B*78.233)*43758.5453; return Q-FMath::FloorToDouble(Q); };
    for(const auto& F:island::stroom::Flows()) {
        // How far along: metres at the pace of .8 a second, counted in the time it takes there. Quick lava so draws out what floats on it (stroom.hlsl).
        TArray<double> Far; for(const auto& S:F.line) {
            const int J=Far.Num(); if(!J) { Far.Add(0.); continue; } const auto& Q=F.line[size_t(J-1)];
            Far.Add(Far[J-1]+FVector(S.x-Q.x,S.y-Q.y,Drawn(S.x,S.y)-Drawn(Q.x,Q.y)).Size()*.8/(FMath::Lerp(.35,2.2,FMath::Min(1.,S.steep*1.1))*(.4+.6*S.hot)));
        }
        for(int From=0;From+1<int(F.line.size());From+=Piece_) {
        const int To=FMath::Min(From+Piece_,int(F.line.size())-1);
        TArray<FVector> P,N; TArray<FVector2D> UV,How; TArray<int32> I; TArray<FLinearColor> C; const int Steps=FMath::Clamp(FMath::RoundToInt((Far[From]+Far[To])*.125),0,255);
        for(int J=From;J<=To;J++) {
            const auto& S=F.line[size_t(J)]; const double Level=Drawn(S.x,S.y)+S.lift;
            for(int K=0;K<Row;K++) {
                const double U=(K*2./(Row-1)-1.)*1.7,Q=FMath::Abs(U),X=S.x-S.ay*U*S.half,Y=S.y+S.ax*U*S.half;
                // The fire lies a little round between two banks of black blocks that it has pushed aside itself; outside those it runs out into the ground.
                const double Bank=FMath::Exp(-FMath::Square((Q-1.2)/.17))*(.14+.24*Any(J*1.,K*1.)),Bed=Q<1.?.16+.14*(1.-Q*Q):FMath::Lerp(.16,-.10,FMath::Clamp((Q-1.)/.7,0.,1.));
                // Across it lies level, as far as the land lets it.
                const double Land=Drawn(X,Y),Fill=FMath::Clamp(Level-Land,0.,island::stroom::Shin)*(1.-FMath::SmoothStep(1.05,1.6,Q));
                P.Add(Point(X,Y,Land+Fill+Bed+Bank)); UV.Add({U,Far[J]-Steps*4.}); How.Add({S.half,S.steep}); C.Add(FLinearColor(float(S.hot),Steps/255.f,0.f,1.f));
                if(J>From && K) { const int A=(J-From)*Row+K; for(const int T:{A-Row-1,A-1,A,A-Row-1,A,A-Row}) I.Add(T); }
            }
        }
        // The light side up.
        for(int T=0;T<I.Num();T+=3) if(FVector::CrossProduct(P[I[T+2]]-P[I[T]],P[I[T+1]]-P[I[T]]).Z<0.) Swap(I[T+1],I[T+2]);
        const int Long=To-From+1; N.SetNum(P.Num());
        for(int J=0;J<Long;J++) for(int K=0;K<Row;K++) {
            const FVector A=P[FMath::Min(J+1,Long-1)*Row+K]-P[FMath::Max(J-1,0)*Row+K],B=P[J*Row+FMath::Min(K+1,Row-1)]-P[J*Row+FMath::Max(K-1,0)]; FVector Up=FVector::CrossProduct(A,B).GetSafeNormal(); N[J*Row+K]=Up.Z<0.?-Up:Up;
        }
        auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false);
        Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,How,TArray<FVector2D>(),TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Skin);
        Sheets++; Faces+=I.Num()/3;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("KNAL lava: %d streams in %d sheets, %d triangles, into the sea: %d"),int(island::stroom::Flows().size()),Sheets,Faces,Pawn->Vuur.Berg.Seas.Num());
}
// Water that runs over the brim of a round bowl: a skirt round it that follows the way of the fall (Tools/vuur/kraag.hlsl). Brim: the middle, as high as the water stands.
void FIslandBuilder::Waterkraag(const FVector& Brim,double R,double Down)
{
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Kraag.M_Kraag"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Skin) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING M_Kraag")); return; }
    constexpr int Round=49,Rows=11; TArray<FVector> P,N; TArray<FVector2D> UV,How; TArray<int32> I;
    for(int J=0;J<Rows;J++) for(int K=0;K<Round;K++) {
        const double A=K*2.*PI/(Round-1),S=double(J)/(Rows-1),Fall=Down*S*S,Out=R+.05+.45*FMath::Sqrt(Fall*.2039);
        P.Add(Point(Brim.X+FMath::Cos(A)*Out,Brim.Y+FMath::Sin(A)*Out,Brim.Z-Fall)); N.Add(FVector(FMath::Cos(A),FMath::Sin(A),0.)); UV.Add({(A-PI)*R,Fall}); How.Add({Down,R});
        if(J && K) { const int T=J*Round+K; for(const int Q:{T-Round-1,T-1,T,T-Round-1,T,T-Round}) I.Add(Q); }
    }
    auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->SetCullDistance(14000.f);
    Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,How,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Skin);
}
