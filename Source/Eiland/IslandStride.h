#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "IslandStride.generated.h"

// A native animation graph for the pilot. Read movement on the game thread and
// give the animation worker a snapshot, including the distance-driven foot phase.
UCLASS(Transient)
class UIslandStride : public UAnimInstance
{
    GENERATED_BODY()
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
