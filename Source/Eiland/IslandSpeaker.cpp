#include "IslandSpeaker.h"

UIslandSpeaker::UIslandSpeaker(const FObjectInitializer& Initializer) : Super(Initializer)
{
    bAutoActivate=false;
    bAllowSpatialization=false;
    bStopWhenOwnerDestroyed=true;
    PreferredBufferLength=512;
}

bool UIslandSpeaker::Init(int32& SampleRate)
{
    NumChannels=2;
    SampleRate=klank::Rate;            // the engine converts it when the card runs at another speed
    return true;
}

int32 UIslandSpeaker::OnGenerateAudio(float* OutAudio,int32 NumSamples)
{
    if(Mixer.IsValid()) Mixer->Render(OutAudio,NumSamples/2);
    else FMemory::Memzero(OutAudio,NumSamples*sizeof(float));
    return NumSamples;
}
