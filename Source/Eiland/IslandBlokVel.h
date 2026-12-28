#pragma once
// A piece of the island of blocks as the graphics card holds it: points, corners and three layers (solid, with holes, water), made ready on another thread. The component only
// hangs it in the world: a new skin costs the game a hundredth of a millisecond, and drawing it costs nothing but the drawing.
#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "IslandBlokVel.generated.h"

struct FBlokHuid;
using FBlokHuidRef=TSharedPtr<FBlokHuid,ESPMode::ThreadSafe>;
namespace island::blok { struct Net; struct Laag; }

namespace blokhuid
{
enum { Vol,Gaten,Nat,Lagen };
// From any thread. The points count from (X0,Y0,Z0) in metres, and that is where the component has to stand. Null: there is nothing to draw.
FBlokHuidRef Maak(const island::blok::Net& Net,double X0,double Y0,double Z0);
FBlokHuidRef Maak(const island::blok::Laag& Laag,double X0,double Y0,double Z0);
int Vlakken(const FBlokHuidRef& Huid);
}

UCLASS()
class UIslandBlokVel : public UPrimitiveComponent
{
    GENERATED_BODY()
public:
    UIslandBlokVel(const FObjectInitializer& Init);
    void Draag(FBlokHuidRef Nieuw);                                            // from the next picture on it looks like this
    void Kleed(UMaterialInterface* Vol,UMaterialInterface* Gaten,UMaterialInterface* Nat);
    bool Bloot() const { return !Huid.IsValid(); }
    virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
    virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
    virtual int32 GetNumMaterials() const override { return Stoffen.Num(); }
    virtual UMaterialInterface* GetMaterial(int32 Index) const override { return Stoffen.IsValidIndex(Index)?Stoffen[Index].Get():nullptr; }
    virtual void GetUsedMaterials(TArray<UMaterialInterface*>& Uit,bool bGetDebugMaterials=false) const override { for(const auto& Each:Stoffen) if(Each) Uit.Add(Each); }
private:
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Stoffen;
    FBlokHuidRef Huid;
};
