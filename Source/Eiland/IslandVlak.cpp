#include "IslandVlak.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "DistanceFieldAtlas.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "MeshCardBuild.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectGlobals.h"

namespace
{
// The coarse shape that the light of the sky asks for is made beside the program. A game that has to make hundreds at once takes more memory than there is: so here, one by one.
void Settle()
{
    if(GDistanceFieldAsyncQueue) GDistanceFieldAsyncQueue->BlockUntilAllBuildsComplete();
    if(GCardRepresentationAsyncQueue) GCardRepresentationAsyncQueue->BlockUntilAllBuildsComplete();
}

struct FFace { FVector3f P[3]; FVector3f N; double D,Area; int Group; FVertexID V[3]; FVector2d Q[3],Lo,Hi; };

// What two triangles in one plane have in common, in square centimetres.
double Shared(const FVector2d (&A)[3],const FVector2d (&B)[3])
{
    TArray<FVector2d,TInlineAllocator<12>> Shape{A[0],A[1],A[2]},Next;
    const double Turn=FVector2d::CrossProduct(B[1]-B[0],B[2]-B[0])>0.?1.:-1.;
    for(int e=0;e<3 && Shape.Num()>2;e++) {
        const FVector2d From=B[e],Along=(B[(e+1)%3]-From)*Turn; Next.Reset();
        for(int i=0;i<Shape.Num();i++) {
            const FVector2d X=Shape[i],Y=Shape[(i+1)%Shape.Num()]; const double Sx=FVector2d::CrossProduct(Along,X-From),Sy=FVector2d::CrossProduct(Along,Y-From);
            if(Sx>=0.) Next.Add(X);
            if((Sx>=0.)!=(Sy>=0.)) Next.Add(X+(Y-X)*(Sx/(Sx-Sy)));
        }
        Swap(Shape,Next);
    }
    double Twice=0.; for(int i=1;i+1<Shape.Num();i++) Twice+=FVector2d::CrossProduct(Shape[i]-Shape[0],Shape[i+1]-Shape[0]);
    return FMath::Abs(Twice)*.5;
}

struct FLift { FVector3f N; float Up; };

// Square metres that fight; Lifts: how far each corner has to go, and which way.
double Fights(const FMeshDescription& Mesh,double Up,TMap<FVertexID,TArray<FLift,TInlineAllocator<3>>>& Lifts,int& Patches)
{
    FStaticMeshConstAttributes Has(Mesh); const auto Where=Has.GetVertexPositions(); const auto Stands=Has.GetVertexInstanceNormals();
    // Which way is outside? The normals of the model know; the order of the corners is the other way round in this engine.
    double Vote=0.; for(const FTriangleID T:Mesh.Triangles().GetElementIDs()) { const auto C=Mesh.GetTriangleVertices(T); const auto I=Mesh.GetTriangleVertexInstances(T); Vote+=FVector3f::DotProduct(FVector3f::CrossProduct(Where[C[1]]-Where[C[0]],Where[C[2]]-Where[C[0]]),Stands[I[0]]+Stands[I[1]]+Stands[I[2]]); }
    const float Out=Vote<0.?-1.f:1.f;
    TArray<FFace> F; F.Reserve(Mesh.Triangles().Num());
    for(const FTriangleID T:Mesh.Triangles().GetElementIDs()) {
        FFace X; const auto C=Mesh.GetTriangleVertices(T); for(int i=0;i<3;i++) { X.V[i]=C[i]; X.P[i]=Where[C[i]]; }
        FVector3f N=FVector3f::CrossProduct(X.P[1]-X.P[0],X.P[2]-X.P[0]); const float L=N.Size(); if(L<8.f) continue;       // four square centimetres
        X.N=N*(Out/L); X.Area=L*.5; X.D=FVector3f::DotProduct(X.N,X.P[0]); X.Group=Mesh.GetTrianglePolygonGroup(T).GetValue(); F.Add(X);
    }
    TMap<FIntVector,TArray<int>> Ways;
    for(int i=0;i<F.Num();i++) Ways.FindOrAdd(FIntVector(FMath::RoundToInt(F[i].N.X*48.f),FMath::RoundToInt(F[i].N.Y*48.f),FMath::RoundToInt(F[i].N.Z*48.f))).Add(i);
    double Bad=0.; Patches=0;
    for(auto& Way:Ways) {
        TArray<int>& W=Way.Value; if(W.Num()<2) continue;
        FVector3d N=FVector3d::ZeroVector; for(const int i:W) N+=FVector3d(F[i].N)*F[i].Area; N.Normalize();
        const FVector3d U=FVector3d::CrossProduct(N,FMath::Abs(N.Z)<.9?FVector3d::UpVector:FVector3d::ForwardVector).GetSafeNormal(),R=FVector3d::CrossProduct(N,U);
        for(const int i:W) {
            FFace& X=F[i]; for(int k=0;k<3;k++) X.Q[k]=FVector2d(FVector3d(X.P[k]).Dot(U),FVector3d(X.P[k]).Dot(R));
            X.Lo=FVector2d::Min(FVector2d::Min(X.Q[0],X.Q[1]),X.Q[2]); X.Hi=FVector2d::Max(FVector2d::Max(X.Q[0],X.Q[1]),X.Q[2]); X.D=FVector3d(X.P[0]+X.P[1]+X.P[2]).Dot(N)/3.;
        }
        W.Sort([&](int A,int B) { return F[A].D!=F[B].D?F[A].D<F[B].D:A<B; });
        struct FPair { int A,B; double Area; }; TArray<FPair> Pairs;
        for(int a=0;a<W.Num();a++) for(int b=a+1;b<W.Num() && F[W[b]].D-F[W[a]].D<.26;b++) {
            const FFace &A=F[W[a]],&B=F[W[b]];
            if(A.Lo.X>=B.Hi.X-.2 || B.Lo.X>=A.Hi.X-.2 || A.Lo.Y>=B.Hi.Y-.2 || B.Lo.Y>=A.Hi.Y-.2) continue;
            const double Both=Shared(A.Q,B.Q); if(Both>5.) Pairs.Add({a,b,Both});
        }
        if(!Pairs.Num()) continue;
        // What hangs together (the same skin, sharing a corner, in the same plane) goes up together.
        TArray<int> Top; Top.SetNum(W.Num()); for(int i=0;i<Top.Num();i++) Top[i]=i;
        const auto Find=[&](int i) { while(Top[i]!=i) { Top[i]=Top[Top[i]]; i=Top[i]; } return i; };
        TMap<TPair<FVertexID,int>,TArray<int,TInlineAllocator<4>>> At;
        for(int i=0;i<W.Num();i++) for(const FVertexID V:F[W[i]].V) {
            auto& Here=At.FindOrAdd({V,F[W[i]].Group}); for(const int j:Here) if(FMath::Abs(F[W[j]].D-F[W[i]].D)<.26) { const int A=Find(i),B=Find(j); if(A!=B) Top[FMath::Max(A,B)]=FMath::Min(A,B); }
            Here.Add(i); }
        TMap<int,double> Size; for(int i=0;i<W.Num();i++) Size.FindOrAdd(Find(i))+=F[W[i]].Area;
        TMap<int,TSet<int>> Meets;
        for(const FPair& P:Pairs) { const int A=Find(P.A),B=Find(P.B); if(A==B) continue; Bad+=P.Area*1.e-4; Meets.FindOrAdd(A).Add(B); Meets.FindOrAdd(B).Add(A); }
        TArray<int> Row; Meets.GenerateKeyArray(Row); Row.Sort([&](int A,int B) { return Size[A]!=Size[B]?Size[A]>Size[B]:A<B; });
        TMap<int,int> Level;
        for(const int A:Row) { int Most=0; for(const int B:Meets[A]) if(const int* L=Level.Find(B)) Most=FMath::Max(Most,*L+1); Level.Add(A,FMath::Min(Most,4)); if(Most) Patches++; }
        for(int i=0;i<W.Num();i++) if(const int* L=Level.Find(Find(i)); L && *L) for(const FVertexID V:F[W[i]].V) {
            auto& Mine=Lifts.FindOrAdd(V); const float Rise=float(*L*Up); bool bSame=false;
            for(FLift& X:Mine) if(FVector3f::DotProduct(X.N,FVector3f(N))>.6f) { X.Up=FMath::Max(X.Up,Rise); bSame=true; break; }
            if(!bSame) Mine.Add({FVector3f(N),Rise});
        }
    }
    return Bad;
}
}
#endif

int32 UIslandVlakCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    const bool bDo=FParse::Param(*Params,TEXT("Do")); int Part=0,Of=1; FParse::Value(*Params,TEXT("Part="),Part); FParse::Value(*Params,TEXT("Of="),Of);
    // What stands still and is built. Animals and people are not in it: their poses are kept as copies in one place.
    FString Words=TEXT("Island/Gevel,Island/Stad,Island/Dorp,Island/Cabin,Island/Mods,Island/Tocht,Island/Scenery,Generated/Assets,Generated/Rail,Game/Werf,Game/Rail,Game/Bruggen,Game/Ship,Game/Plek,Game/House,Game/Wagens,Game/Park,"
        "Game/Work,Game/Wonder,Game/Stadion,Game/Kerst,Game/Space,Game/Ride,Game/Spel,Game/Pen,Game/Build,Game/Klein,Game/Samen");
    FParse::Value(*Params,TEXT("Only="),Words,false); TArray<FString> Only; Words.ParseIntoArray(Only,TEXT(","));
    // What has been looked at and has not changed since is left alone: that is quicker, and a model that never gets quite clean does not grow a little with every import.
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Vlak"); const bool bKnown=FParse::Param(*Params,TEXT("Known")), bWarm=FParse::Param(*Params,TEXT("Warm")); TSet<FString> Known; TArray<FString> Lists,Lines; IFileManager::Get().FindFiles(Lists,*(Folder/TEXT("*.txt")),true,false);
    for(const FString& L:Lists) if(FFileHelper::LoadFileToStringArray(Lines,*(Folder/L))) for(const FString& X:Lines) Known.Add(X);
    const auto Mark=[](const FString& Name) { const FFileStatData A=IFileManager::Get().GetStatData(*FPackageName::LongPackageNameToFilename(Name,FPackageName::GetAssetPackageExtension())); return FString::Printf(TEXT("%s %lld %lld"),*Name,A.FileSize,A.ModificationTime.GetTicks()); };
    TArray<FString> Good;
    IAssetRegistry& Book=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get(); Book.SearchAllAssets(true);
    TArray<FAssetData> All; FARFilter Want; Want.PackagePaths.Add(TEXT("/Game")); Want.bRecursivePaths=true; Want.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName()); Book.GetAssets(Want,All);
    All.RemoveAll([&](const FAssetData& A) { const FString Path=A.PackageName.ToString(); return Only.Num() && !Only.ContainsByPredicate([&](const FString& O) { return Path.Contains(O); }); });
    All.Sort([](const FAssetData& A,const FAssetData& B) { return A.PackageName.LexicalLess(B.PackageName); });
    int Seen=0,Same=0,Bad=0,Fixed=0,Left=0; double Metres=0.,Rest=0.;
    for(int i=Part;i<All.Num();i+=FMath::Max(1,Of)) {
        const FString Name=All[i].PackageName.ToString(); if(bDo && Known.Contains(Mark(Name))) { Same++; continue; }
        if(bKnown) { Good.Add(Mark(Name)); continue; }                  // -Known: as they are now they are good
        if(bWarm) { if(All[i].GetAsset()) Seen++; Settle(); if(i%64<Of) CollectGarbage(RF_NoFlags); continue; }
        bool bSaved=true;
        auto* Mesh=Cast<UStaticMesh>(All[i].GetAsset()); if(!Mesh || !Mesh->IsSourceModelValid(0)) continue;
        FMeshDescription* D=Mesh->GetMeshDescription(0); if(!D) continue; Seen++;
        // A car is looked at from close by, a house from the street.
        const double Up=Mesh->GetBoundingBox().GetExtent().GetMax()<700.?.25:.6; bool bTouched=false; double First=0.,Now=0.; int Lifted=0;
        for(int Round=0;Round<4;Round++) {
            TMap<FVertexID,TArray<FLift,TInlineAllocator<3>>> Lifts; int Patches=0; Now=Fights(*D,Up,Lifts,Patches); if(!Round) First=Now;
            if(Now<.01 || !bDo || Round==3) break;
            auto Where=FStaticMeshAttributes(*D).GetVertexPositions(); for(const auto& L:Lifts) for(const FLift& X:L.Value) Where[L.Key]+=X.N*X.Up;
            Lifted+=Patches; bTouched=true;
        }
        if(First>=.01) { Bad++; Metres+=First; Rest+=bDo?Now:First; Left+=Now>=.01?1:0; UE_LOG(LogTemp,Display,TEXT("VLAK %s %.2f m2, %d lifted, left %.2f"),*All[i].PackageName.ToString(),First,Lifted,bDo?Now:First); }
        if(bTouched) {
            Mesh->Modify(); Mesh->CommitMeshDescription(0); Mesh->Build(true); UPackage* Pack=Mesh->GetOutermost(); Pack->MarkPackageDirty();
            const FString File=FPackageName::LongPackageNameToFilename(Pack->GetName(),FPackageName::GetAssetPackageExtension()); FSavePackageArgs How; How.TopLevelFlags=RF_Public|RF_Standalone; How.SaveFlags=SAVE_NoError;
            if(UPackage::SavePackage(Pack,Mesh,*File,How)) Fixed++; else { bSaved=false; UE_LOG(LogTemp,Error,TEXT("VLAK_FAILED %s"),*File); }
        }
        if(bTouched) Settle();
        if(bDo && bSaved) Good.Add(Mark(Name));
        if(Seen%64==0) CollectGarbage(RF_NoFlags);
    }
    Known.Append(Good); if(bDo || bKnown) FFileHelper::SaveStringArrayToFile(Known.Array(),*(Folder/FString::Printf(TEXT("%d-%d.txt"),Part,Of)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UE_LOG(LogTemp,Display,TEXT("VLAK_READY %d models (%d known), %d with a fight, %.0f m2, %d saved, %d not clean, %.1f m2 left"),Seen,Same,Bad,Metres,Fixed,Left,Rest);
#endif
    return 0;
}
