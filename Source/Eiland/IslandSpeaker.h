#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "IslandKlank.h"
#include "IslandSpeaker.generated.h"

// The way out: the thread of the sound card asks for the next moment, the mixer (IslandKlank.h) makes it.
// A picture that comes late is not heard any more.
UCLASS()
class UIslandSpeaker : public USynthComponent
{
    GENERATED_BODY()
public:
    UIslandSpeaker(const FObjectInitializer& Initializer);
    TSharedPtr<klank::Mixer,ESPMode::ThreadSafe> Mixer;       // set before Start()
protected:
    virtual bool Init(int32& SampleRate) override;
    virtual int32 OnGenerateAudio(float* OutAudio,int32 NumSamples) override;
};
