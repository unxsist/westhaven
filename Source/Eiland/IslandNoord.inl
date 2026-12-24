// The cold half (natuur-noord): the wonders and the pack ice put into the world. Included by IslandWorld.cpp. What grows there comes from the tables (IslandBiomeNoord.inl);
// what moves (rocking stones, moles, petals, ice that breaks off) is drawn by IslandNoord.cpp. Where everything stands: IslandNoordPlekken.inl, found by land/vinder.cpp.
#include "IslandNoordHart.h"
#include "Algo/Reverse.h"

// Before anything grows: what is solid, and that nothing takes root under it.
void FIslandBuilder::NoordVoor()
{
    using namespace island::noord;
    auto& List=Pawn->Game.walls; const int Before=int(List.size()); Walls(List);
    // The floors of the floes are the last ones: a floe that dips under his feet takes its floor along.
    Pawn->NoordFloors.Reset(); int At=Before; const auto& Ice=Floes();
    for(int K=int(List.size())-1,F=int(Ice.size())-1;F>=0;F--) { const int Two=FloeWide[Ice[size_t(F)].kind]*Ice[size_t(F)].size>4.?2:1; K-=Two; At=K+1; Pawn->NoordFloors.Add(At); }
    Algo::Reverse(Pawn->NoordFloors);
    for(const Wonder& W:Wonders()) {
        const FString Name(ANSI_TO_TCHAR(W.name)); const double Solid=Wide(W.name),Half=Solid>0.?Solid*W.size*.9:Name.StartsWith(TEXT("tree_"))?1.5*W.size:Name==TEXT("mushroom_kring")?4.*W.size:1.1*W.size;
        if(W.z>-1.) Mark(W.x,W.y,Half,Half,FMath::RadiansToDegrees(W.yaw),3);
    }
    UE_LOG(LogTemp,Display,TEXT("NOORD %d wonders, %d floes, %d walls"),int(Wonders().size()),int(Ice.size()),int(List.size())-Before);
}

void FIslandBuilder::Noord()
{
    if(bDry) return;
    using namespace island::noord; const double Began=FPlatformTime::Seconds(); FString Missing; Shells(); Slides(); Crags(); const double Listed=FPlatformTime::Seconds()-Began; double Tided=0.;
    const auto Turn=[](double Yaw) { return FRotator(0.,FMath::RadiansToDegrees(Yaw),0.); };
    const TCHAR* const Halves[]={TEXT(""),TEXT("_wood"),TEXT("_foliage"),TEXT("_blossom")};
    // Which pieces a model comes in is asked once for each sort: LandModel remembers what it found and not what is not there, so every field of the mud flats looked on the disk again for three pieces that do not exist.
    TMap<FString,TArray<FString>> Known; double Loaded=0.; int ShellFields=0;
    const auto Pieces=[&](const FString& Sort)->const TArray<FString>& { if(const auto* Had=Known.Find(Sort)) return *Had; const double Asked=FPlatformTime::Seconds(); TArray<FString> Found; for(const TCHAR* Half:Halves) if(AIslandPilot::LandModel(Sort+Half)) Found.Add(Sort+Half); Loaded+=FPlatformTime::Seconds()-Asked; return Known.Add(Sort,MoveTemp(Found)); };
    TMap<FString,TArray<FTransform>> Rows;
    for(const Wonder& W:Wonders()) {
        const FString Name(ANSI_TO_TCHAR(W.name)); const FTransform At(Turn(W.yaw),Point(W.x,W.y,W.z),FVector(W.size));
        switch(W.what) {
        case What::Heap: break;                                                         // drawn by IslandNoord.cpp: it moves
        case What::Rocker: Rows.FindOrAdd(TEXT("stone_wiebel_voet")).Add(At); break;    // its head as well
        case What::Lantern: Rows.FindOrAdd(Name).Add(At); Lantern(FVector(W.x,W.y,W.z+1.18*W.size),FLinearColor(1.f,.70f,.36f),260.,.15); break;
        case What::Door:
            Rows.FindOrAdd(Name).Add(At);
            if(Name==TEXT("tree_reus_hol")) {
                // Inside it is never quite dark: toadstools along the wall that give light, and a warm glow above them.
                for(int K=0;K<9;K++) { const double A=W.yaw+HALF_PI+.75+K*.60,R=(1.55+.18*FMath::Sin(K*5.1))*W.size,X=W.x+FMath::Cos(A)*R,Y=W.y+FMath::Sin(A)*R; Rows.FindOrAdd(K%3==1?TEXT("mushroom_gloei_b"):TEXT("mushroom_gloei_a")).Add(FTransform(Turn(K*1.7),Point(X,Y,Terrain(X,Y)-.02),FVector(1.1+.5*FMath::Frac(K*.37)))); }
                Lantern(FVector(W.x,W.y,W.z+3.1),FLinearColor(1.f,.62f,.30f),170.,.10);
            }
            break;
        default: Rows.FindOrAdd(Name).Add(At);
        }
    }
    for(auto& Row:Rows) {
        bool bAny=false; const bool bOwn=Wide(TCHAR_TO_ANSI(*Row.Key))>0.;             // it brought its own walls
        for(const FString& Piece:Pieces(Row.Key)) if(auto* Group=Bed(Piece,true,0.f)) { Group->AddInstances(Row.Value,false,false); if(bOwn) Group->ComponentTags.AddUnique(TEXT("Zacht")); bAny=true; }
        if(!bAny) Missing+=TEXT(" ")+Row.Key;
    }
    // The mud flats: mussels, what the worms leave, branches along the fairway, plants that can stand salt. In fields of 128 metres, for they are small: further than a stone's throw nothing of them is drawn.
    { TMap<FIntVector,TArray<FTransform>> Fields; for(const Shell& S:Shells()) Fields.FindOrAdd(FIntVector(FMath::FloorToInt(S.x/128.f),FMath::FloorToInt(S.y/128.f),S.kind)).Add(FTransform(Turn(S.yaw),Point(S.x,S.y,S.z),FVector(S.size)));
      ShellFields=Fields.Num();
      for(auto& Field:Fields) { const FString Name(ANSI_TO_TCHAR(ShellName[Field.Key.Z])); bool bAny=false;
          for(const FString& Piece:Pieces(Name)) if(auto* Group=Pawn->LandRow(Piece,Field.Key.Z==2 || Field.Key.Z==3,ShellFar[Field.Key.Z])) { Group->AddInstances(Field.Value,false,false); Group->ComponentTags.AddUnique(TEXT("Zacht")); bAny=true; }
          if(!bAny && !Missing.Contains(Name)) Missing+=TEXT(" ")+Name; } }
    // Ridges and plates of ice on penguin island, banks of snow wherever it lies open. The ice is hard (what is drawn decides), snow gives way.
    { TMap<FIntVector,TArray<FTransform>> Fields; for(const Crag& C:Crags()) Fields.FindOrAdd(FIntVector(FMath::FloorToInt(C.x/256.f),FMath::FloorToInt(C.y/256.f),C.kind)).Add(FTransform(Turn(C.yaw),Point(C.x,C.y,C.z),FVector(C.size)));
      for(auto& Field:Fields) { const int K=Field.Key.Z; if(auto* Group=Pawn->LandRow(ANSI_TO_TCHAR(CragName[K]),K<6,K<6?0.f:K==6?420.f:K==7?300.f:180.f)) { Group->AddInstances(Field.Value,false,false); if(K>5) Group->ComponentTags.AddUnique(TEXT("Zacht")); } else if(!Missing.Contains(ANSI_TO_TCHAR(CragName[K]))) Missing+=FString(TEXT(" "))+ANSI_TO_TCHAR(CragName[K]); } }
    // Slides of ice down the white slopes: troughs one behind the other along the line, a gate of ice blocks where it begins. The slide itself is one of the game's own (IslandRooms.inl).
    { auto* Trough=Pawn->LandRow(TEXT("ijs_glij"),true,700.f); auto* Gate=Pawn->LandRow(TEXT("ijs_poort"),true,1400.f); if(!Trough || !Gate) Missing+=TEXT(" ijs_glij/ijs_poort"); else { Trough->ComponentTags.AddUnique(TEXT("Zacht")); TArray<FTransform> Parts,Gates;
      for(const auto& Line:Slides()) {
          Chute Down{"ijsglijbaan",{},{},7.6,false}; double Far=0.; for(size_t K=0;K<Line.size();K++) { const Dot& P=Line[K]; if(K) { const Dot& Q=Line[K-1]; Far+=FMath::Sqrt(FMath::Square(P.x-Q.x)+FMath::Square(P.y-Q.y)+FMath::Square(P.z-Q.z)); } Down.line.push_back({P.x,P.y,P.z}); Down.far.push_back(Far); }
          for(size_t K=0;K+1<Line.size();K++) { const FVector A=Point(Line[K].x,Line[K].y,Line[K].z),B=Point(Line[K+1].x,Line[K+1].y,Line[K+1].z); Parts.Add(FTransform((B-A).Rotation(),(A+B)*.5,FVector((B-A).Size()/250.,1.,1.))); }
          const Dot &P=Line[0],&Q=Line[1]; Gates.Add(FTransform(Turn(FMath::Atan2(Q.y-P.y,Q.x-P.x)),Point(P.x,P.y,P.z-.1),FVector(1.))); Pawn->Game.chutes.push_back(std::move(Down)); }
      Trough->AddInstances(Parts,false,false); Gate->AddInstances(Gates,false,false); } }
    // The tide: a sheet of the sea's own water over the flats that PlayNoord lifts and lowers. Its height in the mesh is the share each spot gets; round it lies a rim of cells that goes down
    // under the sea, so that it has no edge anywhere. The points know how deep it is there at half tide, as those of the sea do (M_Ocean, IslandWorld.cpp), but never less than 60 cm: M_Ocean makes foam of what is shallower;
    // the shore is called far away everywhere, for on the flats no surf breaks.
    {
        Tided=FPlatformTime::Seconds(); constexpr double Step=9.; TArray<FVector> P,Up; TArray<FVector2D> UV,Deep; TArray<int32> I; TMap<FIntPoint,int32> At; double X0=1.e9,X1=-1.e9,Y0=1.e9,Y1=-1.e9; for(const Shell& S:Shells()) { X0=FMath::Min(X0,double(S.x)); X1=FMath::Max(X1,double(S.x)); Y0=FMath::Min(Y0,double(S.y)); Y1=FMath::Max(Y1,double(S.y)); }
        const int West=FMath::FloorToInt((X0-90.)/Step),East=FMath::CeilToInt((X1+90.)/Step),North=FMath::FloorToInt((Y0-90.)/Step),South=FMath::CeilToInt((Y1+90.)/Step),Across=East-West+1;
        const std::vector<double> Shares=TideNet(West,North,Across,South-North+1,Step); const auto Share=[&](int A,int B) { return Shares[size_t(B-North)*size_t(Across)+size_t(A-West)]; };
        const auto Corner=[&](int A,int B) {
            if(const int32* K=At.Find({A,B})) return *K;
            const double X=A*Step,Y=B*Step,Much=Share(A,B);
            P.Add(Point(X,Y,Much>0.?Much:-.6)); Up.Add(FVector::UpVector); UV.Add({X*.01,Y*.01}); Deep.Add({FMath::Max(.6,.17-Terrain(X,Y)),90.}); return At.Add({A,B},P.Num()-1); };
        for(int B=North;B<South;B++) for(int A=West;A<East;A++) {
            if(FMath::Max(FMath::Max(Share(A,B),Share(A+1,B)),FMath::Max(Share(A,B+1),Share(A+1,B+1)))<=0.) continue;
            const int32 Q[4]={Corner(A,B),Corner(A+1,B),Corner(A+1,B+1),Corner(A,B+1)}; for(const int T:{0,2,1,0,3,2}) I.Add(Q[T]);
        }
        if(I.Num()) { for(int K=0;K<I.Num();K+=3) if(FVector::CrossProduct(P[I[K+2]]-P[I[K]],P[I[K+1]]-P[I[K]]).Z<0.) Swap(I[K+1],I[K+2]);
            auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetMobility(EComponentMobility::Movable); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->ComponentTags.AddUnique(TEXT("Zacht"));
            Sheet->CreateMeshSection_LinearColor(0,P,I,Up,UV,Deep,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,MaterialNamed(TEXT("Ocean"))); Pawn->NoordTide=Sheet; }
        UE_LOG(LogTemp,Display,TEXT("NOORD tide over %d cells"),I.Num()/6); Tided=FPlatformTime::Seconds()-Tided;
    }
    // The pack ice: a row for each shape, the great sheets apart, for those are to be seen from everywhere. The small ones reach far as well: without them the great
    // ones lay from the air like white confetti, all of one size, in open water.
    const TCHAR* const Shapes[3]={TEXT("ijs_schots_a"),TEXT("ijs_schots_b"),TEXT("ijs_schots_c")}; TArray<FTransform> Ice[3][2]; Pawn->NoordFloes.Reset(); UInstancedStaticMeshComponent* Sheets[3][2]={};
    for(int K=0;K<3;K++) if(AIslandPilot::LandModel(Shapes[K])) for(int B=0;B<2;B++) { Sheets[K][B]=Pawn->LandRow(Shapes[K],B==1,B?0.f:5200.f); if(Sheets[K][B]) Sheets[K][B]->ComponentTags.AddUnique(TEXT("Zacht")); } else Missing+=FString(TEXT(" "))+Shapes[K];
    for(const Floe& F:Floes()) { const int B=F.size>1.6f; auto& List=Ice[F.kind][B]; Pawn->NoordFloes.Add({Sheets[F.kind][B],List.Num()}); List.Add(FTransform(Turn(F.yaw),Point(F.x,F.y,0.),FVector(F.size,F.size,F.tall))); }
    for(int K=0;K<3;K++) for(int B=0;B<2;B++) if(Sheets[K][B]) Sheets[K][B]->AddInstances(Ice[K][B],false,false);
    UE_LOG(LogTemp,Display,TEXT("NOORD built: %d sorts, %.2f s (lists %.2f, tide %.2f, models %.2f, %d fields of shells)"),Rows.Num(),FPlatformTime::Seconds()-Began,Listed,Tided,Loaded,ShellFields);
    if(!Missing.IsEmpty()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING noord%s"),*Missing);
}
