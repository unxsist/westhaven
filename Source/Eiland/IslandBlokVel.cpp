// See IslandBlokVel.h.
#include "IslandBlokVel.h"
#include "IslandBlokIn.h"
#include "LocalVertexFactory.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "PrimitiveSceneProxy.h"
#include "PrimitiveUniformShaderParametersBuilder.h"
#include "RawIndexBuffer.h"
#include "RenderingThread.h"
#include "SceneInterface.h"
#include "SceneManagement.h"
#include "StaticMeshResources.h"

struct FBlokHuid
{
    FStaticMeshVertexBuffers Punten; FRawStaticIndexBuffer Hoeken; FLocalVertexFactory Fabriek;
    int32 Van[blokhuid::Lagen]{},Aantal[blokhuid::Lagen]{}; uint32 Eerste[blokhuid::Lagen]{},Laatste[blokhuid::Lagen]{}; FBox Doos{ForceInit};
    std::atomic<bool> bOpKaart{false};
    FBlokHuid() : Hoeken(false),Fabriek(GMaxRHIFeatureLevel,"FBlokHuid") {}
    // Once, on the drawing thread.
    void Begin(FRHICommandListBase& List)
    {
        Punten.PositionVertexBuffer.InitResource(List); Punten.StaticMeshVertexBuffer.InitResource(List); Punten.ColorVertexBuffer.InitResource(List); Hoeken.InitResource(List);
        FLocalVertexFactory::FDataType Data;
        Punten.PositionVertexBuffer.BindPositionVertexBuffer(&Fabriek,Data); Punten.StaticMeshVertexBuffer.BindTangentVertexBuffer(&Fabriek,Data);
        Punten.StaticMeshVertexBuffer.BindPackedTexCoordVertexBuffer(&Fabriek,Data); Punten.ColorVertexBuffer.BindColorVertexBuffer(&Fabriek,Data); Data.LightMapCoordinateIndex=0;
        Fabriek.SetData(List,Data); Fabriek.InitResource(List);
    }
    void Eind() { Punten.PositionVertexBuffer.ReleaseResource(); Punten.StaticMeshVertexBuffer.ReleaseResource(); Punten.ColorVertexBuffer.ReleaseResource(); Hoeken.ReleaseResource(); Fabriek.ReleaseResource(); }
};

namespace
{
// Whoever lets go of it last: it goes when the drawing thread has done with it.
void Weg(FBlokHuid* Huid)
{
    ENQUEUE_RENDER_COMMAND(BlokHuidWeg)([Huid](FRHICommandListImmediate&) { if(Huid->bOpKaart) Huid->Eind(); delete Huid; });
}

FBlokHuidRef Naai3(const island::blok::Laag* const (&Lagen)[3],double X0,double Y0,double Z0)
{
    using island::blok::Punt;
    static const FVector3f Neus[7]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1}},Rechts[7]={{1,0,0},{1,0,0},{0,-1,0},{0,1,0},{1,0,0},{-1,0,0},{1,0,0}},Omlaag[7]={{0,1,0},{0,-1,0},{0,0,-1},{0,0,-1},{0,0,-1},{0,0,-1},{0,1,0}};
    size_t Punten=0,Hoeken=0; for(const auto* L:Lagen) if(L) { Punten+=L->punt.size(); Hoeken+=L->hoek.size(); }
    if(!Punten || !Hoeken) return nullptr;
    FBlokHuid* const H=new FBlokHuid; const FBlokHuidRef Uit=MakeShareable(H,[](FBlokHuid* Oud) { Weg(Oud); });
    auto &Plek=H->Punten.PositionVertexBuffer; auto& Vlak=H->Punten.StaticMeshVertexBuffer; auto& Kleur=H->Punten.ColorVertexBuffer;
    Plek.Init(uint32(Punten),false); Vlak.Init(uint32(Punten),3,false); Kleur.Init(uint32(Punten),false);
    TArray<uint32> Lijst; Lijst.Reserve(int32(Hoeken)); uint32 n=0;
    for(int l=0;l<3;l++) {
        H->Van[l]=Lijst.Num(); H->Eerste[l]=n; if(!Lagen[l] || Lagen[l]->hoek.empty()) { H->Laatste[l]=n; continue; }
        const uint32 Begin=n; const std::vector<Punt>& P=Lagen[l]->punt; float Lot=0.f;
        for(size_t k=0;k<P.size();k++,n++) {
            const Punt& p=P[k]; const int Kant=p.kant>5?6:p.kant;
            const FVector3f Hier(float((double(p.x)-X0)*100.),float((double(p.y)-Y0)*100.),float((double(p.z)-Z0)*100.));
            // Every block a shade of its own: the same for all its sides, so it hangs on where the block is and not on the side.
            if(k%4==0 && k+3<P.size()) { const Punt& q=P[k+3]; const float s=p.kant>5?0.f:.5f; const int a=FMath::FloorToInt32((p.x+q.x)*.5f-Neus[Kant].X*s),b=FMath::FloorToInt32((p.y+q.y)*.5f-Neus[Kant].Y*s),c=FMath::FloorToInt32((p.z+q.z)*.5f-Neus[Kant].Z*s);
                uint32 h=uint32(a)*374761393u+uint32(b)*668265263u+uint32(c)*2147483647u; h=(h^(h>>13))*1274126177u; Lot=float((h^(h>>16))&1023u)/1023.f; }
            Plek.VertexPosition(n)=Hier; H->Doos+=FVector(Hier);
            Vlak.SetVertexTangents(n,Rechts[Kant],Omlaag[Kant],Neus[Kant]);
            Vlak.SetVertexUV(n,0,FVector2f(p.u,p.v)); Vlak.SetVertexUV(n,1,FVector2f(float(p.tegel),float(p.wuif)/255.f)); Vlak.SetVertexUV(n,2,FVector2f(float(p.gloed)/255.f,Lot*.96f+.02f+float(p.nat)));
            Kleur.VertexColor(n)=FColor(p.dag,p.rood,p.groen,p.blauw);
        }
        const auto& Hoek=Lagen[l]->hoek; for(size_t h=0;h+2<Hoek.size();h+=3) { Lijst.Add(Begin+uint32(Hoek[h])); Lijst.Add(Begin+uint32(Hoek[h+2])); Lijst.Add(Begin+uint32(Hoek[h+1])); }      // the engine is left-handed: the other way round
        H->Aantal[l]=Lijst.Num()-H->Van[l]; H->Laatste[l]=n-1;
    }
    H->Hoeken.SetIndices(Lijst,EIndexBufferStride::AutoDetect);
    return Uit;
}

namespace { FMaterialRelevance Soortig(const UIslandBlokVel& Vel,EShaderPlatform Platform) { FMaterialRelevance R; for(int l=0;l<blokhuid::Lagen;l++) if(const UMaterialInterface* M=Vel.GetMaterial(l)) R|=M->GetRelevance_Concurrent(Platform); return R; } }

class FBlokBeeld final : public FPrimitiveSceneProxy
{
public:
    FBlokBeeld(const UIslandBlokVel* Vel,const FBlokHuidRef& In) : FPrimitiveSceneProxy(Vel),Huid(In),Bijzonder(Soortig(*Vel,GetScene().GetShaderPlatform()))
    {
        EnableGPUSceneSupportFlags(); bSupportsDistanceFieldRepresentation=false;
        for(int l=0;l<blokhuid::Lagen;l++) { const UMaterialInterface* M=Vel->GetMaterial(l); if(!M) M=UMaterial::GetDefaultMaterial(MD_Surface); Stof[l]=M->GetRenderProxy(); }
    }
    virtual SIZE_T GetTypeHash() const override { static size_t Uniek; return reinterpret_cast<size_t>(&Uniek); }
    virtual void CreateRenderThreadResources(FRHICommandListBase& List) override { if(!Huid->bOpKaart.exchange(true)) Huid->Begin(List); }
    void Teken(FMeshBatch& Mesh,int l) const
    {
        FMeshBatchElement& Deel=Mesh.Elements[0]; Deel.IndexBuffer=&Huid->Hoeken; Deel.FirstIndex=uint32(Huid->Van[l]); Deel.NumPrimitives=uint32(Huid->Aantal[l]/3); Deel.MinVertexIndex=Huid->Eerste[l]; Deel.MaxVertexIndex=Huid->Laatste[l];
        Deel.PrimitiveUniformBuffer=GetUniformBuffer();
        Mesh.VertexFactory=&Huid->Fabriek; Mesh.MaterialRenderProxy=Stof[l]; Mesh.Type=PT_TriangleList; Mesh.DepthPriorityGroup=SDPG_World; Mesh.ReverseCulling=IsLocalToWorldDeterminantNegative();
        Mesh.LODIndex=0; Mesh.SegmentIndex=uint8(l); Mesh.MeshIdInPrimitive=uint16(l); Mesh.CastShadow=l!=blokhuid::Nat; Mesh.bUseForMaterial=true; Mesh.bUseForDepthPass=l!=blokhuid::Nat; Mesh.bUseAsOccluder=l==blokhuid::Vol; Mesh.bCanApplyViewModeOverrides=false;
    }
    virtual void DrawStaticElements(FStaticPrimitiveDrawInterface* Pen) override
    {
        Pen->ReserveMemoryForMeshes(blokhuid::Lagen);
        for(int l=0;l<blokhuid::Lagen;l++) if(Huid->Aantal[l]>0) { FMeshBatch Mesh; Teken(Mesh,l); Pen->DrawMesh(Mesh,FLT_MAX); }
    }
    virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
    {
        FPrimitiveViewRelevance R; R.bDrawRelevance=IsShown(View); R.bShadowRelevance=IsShadowCast(View); R.bStaticRelevance=true; R.bDynamicRelevance=false; R.bRenderInMainPass=ShouldRenderInMainPass();
        R.bUsesLightingChannels=GetLightingChannelMask()!=GetDefaultLightingChannelMask(); R.bRenderCustomDepth=ShouldRenderCustomDepth(); R.bTranslucentSelfShadow=bCastVolumetricTranslucentShadow;
        Bijzonder.SetPrimitiveViewRelevance(R); R.bVelocityRelevance=DrawsVelocity() && R.bOpaque && R.bRenderInMainPass; return R;
    }
    virtual bool CanBeOccluded() const override { return true; }
    virtual uint32 GetMemoryFootprint() const override { return uint32(sizeof(*this)+GetAllocatedSize()); }
private:
    FBlokHuidRef Huid; const FMaterialRenderProxy* Stof[blokhuid::Lagen]; FMaterialRelevance Bijzonder;
};
}

FBlokHuidRef blokhuid::Maak(const island::blok::Net& Net,double X0,double Y0,double Z0) { return Naai3({&Net.vol,&Net.gaten,&Net.nat},X0,Y0,Z0); }
FBlokHuidRef blokhuid::Maak(const island::blok::Laag& Laag,double X0,double Y0,double Z0) { return Naai3({&Laag,nullptr,nullptr},X0,Y0,Z0); }
int blokhuid::Vlakken(const FBlokHuidRef& Huid) { return Huid.IsValid()?(Huid->Aantal[0]+Huid->Aantal[1]+Huid->Aantal[2])/6:0; }

UIslandBlokVel::UIslandBlokVel(const FObjectInitializer& Init) : Super(Init)
{
    PrimaryComponentTick.bCanEverTick=false; SetCollisionEnabled(ECollisionEnabled::NoCollision); SetGenerateOverlapEvents(false); bCanEverAffectNavigation=false;
    CastShadow=true; bCastContactShadow=false;                   // those of the screen take a flower against the sun for a wall and make it black; the corners have a shade of their own
    bAffectDistanceFieldLighting=false; bAffectDynamicIndirectLighting=false; bVisibleInRayTracing=false; bReceivesDecals=false;
    ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;                       // the shadow of a flower is drawn once: it does not sway
}
void UIslandBlokVel::Draag(FBlokHuidRef Nieuw) { Huid=MoveTemp(Nieuw); UpdateBounds(); MarkRenderStateDirty(); }
void UIslandBlokVel::Kleed(UMaterialInterface* Vol,UMaterialInterface* Gaten,UMaterialInterface* Nat) { Stoffen={Vol,Gaten,Nat}; MarkRenderStateDirty(); }
FPrimitiveSceneProxy* UIslandBlokVel::CreateSceneProxy() { return Huid.IsValid()?new FBlokBeeld(this,Huid):nullptr; }
FBoxSphereBounds UIslandBlokVel::CalcBounds(const FTransform& Aan) const { return Huid.IsValid()?FBoxSphereBounds(Huid->Doos).TransformBy(Aan):FBoxSphereBounds(Aan.GetLocation(),FVector::ZeroVector,0.f); }
