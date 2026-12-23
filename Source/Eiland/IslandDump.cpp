// -IslandDump writes everything that was placed to Saved/Screenshots/World.txt and World.bin, for the headless check
// of the world (Tests/Placed.cpp, Tests/Solid.cpp): every mesh with its place, the ground and the roads as triangles, and the walls.
// Mesh.bin has the triangles of each mesh once, in metres: as they were imported, else its most detailed level.
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"

void AIslandPilot::DumpWorld() const
{
    FString Text; Text.Reserve(64<<20);
    TArray<uint8> Raw;
    const auto Bytes=[&](const void* At,int64 Count) { Raw.Append(static_cast<const uint8*>(At),int32(Count)); };
    const auto Coat=[](const UMeshComponent* Mesh) {
        UMaterialInterface* Skin=Mesh->GetNumMaterials()?Mesh->GetMaterial(0):nullptr;
        if(!Skin) return FString(TEXT("none"));
        if(const auto* Made=Cast<UMaterialInstanceDynamic>(Skin)) {
            FLinearColor Tint(0.f,0.f,0.f);
            Made->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Tint")),Tint);
            return (Made->Parent?Made->Parent->GetName():FString(TEXT("?")))+TEXT(":")+Tint.ToFColor(true).ToHex().Left(6);
        }
        return Skin->GetName();
    };
    const auto Line=[&](const TCHAR* Sort,const UStaticMeshComponent* Mesh,int Index,const FTransform& At) {
        const FVector P=At.GetLocation()*.01, S=At.GetScale3D(); const FQuat Q=At.GetRotation();
        Text+=FString::Printf(TEXT("%s %u %d %.3f %.3f %.3f %.6f %.6f %.6f %.6f %.4f %.4f %.4f\n"),Sort,Mesh->GetUniqueID(),Index,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
    };
    TArray<uint8> Shapes; TSet<const UStaticMesh*> Written;
    const auto Shape=[&](const UStaticMesh* Mesh) {
        if(Written.Contains(Mesh)) return;
        Written.Add(Mesh);
#if WITH_EDITOR
        static const bool bFine=FParse::Param(FCommandLine::Get(),TEXT("IslandFijn"));
        // Run from the editor there is better: what was imported itself, for Nanite falls back on something a hand thinner here and there.
        // Only with -IslandFijn: it makes Mesh.bin four times as large.
        if(const FMeshDescription* Full=bFine && Mesh->IsNaniteEnabled()?Mesh->GetMeshDescription(0):nullptr; Full && !Full->IsEmpty()) {
            const auto Places=FStaticMeshConstAttributes(*Full).GetVertexPositions(); const FVector3f Big(Mesh->GetSourceModel(0).BuildSettings.BuildScale3D*.01);
            char Call[160]{}; FCStringAnsi::Strncpy(Call,TCHAR_TO_ANSI(*Mesh->GetOutermost()->GetName()),159);
            const int32 Points=Full->Vertices().Num(),Corners=Full->Triangles().Num()*3;
            Shapes.Append(reinterpret_cast<const uint8*>(Call),160); Shapes.Append(reinterpret_cast<const uint8*>(&Points),4); Shapes.Append(reinterpret_cast<const uint8*>(&Corners),4);
            TMap<int32,uint32> Turn; Turn.Reserve(Points);
            for(const FVertexID V:Full->Vertices().GetElementIDs()) { Turn.Add(V.GetValue(),uint32(Turn.Num())); const FVector3f P=Places[V]*Big; Shapes.Append(reinterpret_cast<const uint8*>(&P),12); }
            for(const FTriangleID T:Full->Triangles().GetElementIDs()) for(const FVertexID V:Full->GetTriangleVertices(T)) { const uint32 At=Turn[V.GetValue()]; Shapes.Append(reinterpret_cast<const uint8*>(&At),4); }
            return;
        }
#endif
        const FStaticMeshRenderData* Data=Mesh->GetRenderData();
        if(!Data || Data->LODResources.IsEmpty()) return;
        const FStaticMeshLODResources& Most=Data->LODResources[0];
        const FPositionVertexBuffer& Points=Most.VertexBuffers.PositionVertexBuffer;
        const FIndexArrayView Corners=Most.IndexBuffer.GetArrayView();
        char Name[160]{}; FCStringAnsi::Strncpy(Name,TCHAR_TO_ANSI(*Mesh->GetOutermost()->GetName()),159);
        const int32 Count=Points.GetVertexData()?int32(Points.GetNumVertices()):0, Many=Count?Corners.Num():0;
        Shapes.Append(reinterpret_cast<const uint8*>(Name),160); Shapes.Append(reinterpret_cast<const uint8*>(&Count),4); Shapes.Append(reinterpret_cast<const uint8*>(&Many),4);
        for(int32 i=0;i<Count;i++) { const FVector3f P=Points.VertexPosition(uint32(i))*.01f; Shapes.Append(reinterpret_cast<const uint8*>(&P),12); }
        for(int32 i=0;i<Many;i++) { const uint32 At=Corners[i]; Shapes.Append(reinterpret_cast<const uint8*>(&At),4); }
    };
    TInlineComponentArray<UActorComponent*> Parts; GetComponents(Parts);
    for(const UActorComponent* Each:Parts) {
        if(const auto* Mesh=Cast<UStaticMeshComponent>(Each)) {
            if(!Mesh->GetStaticMesh()) continue;
            const FBox Box=Mesh->GetStaticMesh()->GetBoundingBox();
            Shape(Mesh->GetStaticMesh());
            // m <id> <mesh> <skin> <visible> <shadow> lo hi
            Text+=FString::Printf(TEXT("m %u %s %s %d %d %.4f %.4f %.4f %.4f %.4f %.4f\n"),Mesh->GetUniqueID(),*Mesh->GetStaticMesh()->GetOutermost()->GetName(),*((Mesh->ComponentHasTag(TEXT("Zacht"))?TEXT("Zacht_"):TEXT(""))+Coat(Mesh).Replace(TEXT(" "),TEXT("_"))),
                int(Mesh->IsVisible()),int(Mesh->CastShadow),Box.Min.X*.01,Box.Min.Y*.01,Box.Min.Z*.01,Box.Max.X*.01,Box.Max.Y*.01,Box.Max.Z*.01);
            if(const auto* Row=Cast<UInstancedStaticMeshComponent>(Mesh)) {
                for(int i=0;i<Row->GetInstanceCount();i++) { FTransform At; Row->GetInstanceTransform(i,At,true); Line(TEXT("i"),Row,i,At); }
            } else Line(Mesh->GetAttachParent()==GetRootComponent()?TEXT("s"):TEXT("c"),Mesh,0,Mesh->GetComponentTransform());
        } else if(const auto* Words=Cast<UTextRenderComponent>(Each)) {
            const FVector P=Words->GetComponentLocation()*.01;
            Text+=FString::Printf(TEXT("t %.3f %.3f %.3f %.2f %.2f %s\n"),P.X,P.Y,P.Z,Words->GetComponentRotation().Yaw,Words->WorldSize*.01,*Words->Text.ToString().Replace(TEXT("\n"),TEXT("|")));
        } else if(const auto* Made=Cast<UProceduralMeshComponent>(Each)) {
            auto* Own=const_cast<UProceduralMeshComponent*>(Made);
            for(int s=0;s<Made->GetNumSections();s++) if(const FProcMeshSection* Section=Own->GetProcMeshSection(s)) {
                const FString Skin=Coat(Made);
                char Name[32]{}; FCStringAnsi::Strncpy(Name,TCHAR_TO_ANSI(*Skin),31);
                const int32 Count=Section->ProcVertexBuffer.Num(), Corners=Section->ProcIndexBuffer.Num();
                Bytes(Name,32); Bytes(&Count,4); Bytes(&Corners,4);
                const FTransform At=Made->GetComponentTransform();
                for(const FProcMeshVertex& V:Section->ProcVertexBuffer) { const FVector3f P(At.TransformPosition(V.Position)*.01); Bytes(&P,12); }
                Bytes(Section->ProcIndexBuffer.GetData(),int64(Corners)*4);
            }
        }
    }
    for(const auto& W:Game.walls) Text+=FString::Printf(TEXT("w %.3f %.3f %.3f %.3f %.3f %.3f %d %.5f %d\n"),W.x,W.y,W.halfX,W.halfY,W.top,FMath::Max(-1000.,W.low),int(W.deck),W.turn.angle,W.firm?W.stays?2:W.goes?3:1:0);
    for(const auto& S:Game.stairs) Text+=FString::Printf(TEXT("a %.3f %.3f %.3f %.3f %.3f %.3f %.3f\n"),S.x0,S.y0,S.z0,S.x1,S.y1,S.z1,S.half);
    for(const auto& P:Game.props) Text+=FString::Printf(TEXT("p %d %.3f %.3f %.3f %.2f\n"),int(P.kind),P.x,P.y,P.z,P.size);
    for(const auto& L:Lanterns) Text+=FString::Printf(TEXT("l %.3f %.3f %.3f %.1f\n"),L.At.X,L.At.Y,L.At.Z,L.Power);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Screenshots");
    FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("World.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FFileHelper::SaveArrayToFile(Raw,*(Folder/TEXT("World.bin")));
    FFileHelper::SaveArrayToFile(Cover,*(Folder/TEXT("Cover.bin")));
    FFileHelper::SaveArrayToFile(Shapes,*(Folder/TEXT("Mesh.bin")));
    UE_LOG(LogTemp,Display,TEXT("ISLAND_DUMP %d parts, %d characters, %d bytes, %d shapes in %d bytes"),Parts.Num(),Text.Len(),Raw.Num(),Written.Num(),Shapes.Num());
}
