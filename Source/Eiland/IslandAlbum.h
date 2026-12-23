#pragma once

// Real photographs of what he did, alone or together: taken by a second camera in the world, kept as small files in Saved/Fotoboek,
// and hung in the hall, in his room and in the big book on the landing. The file name is all there is to remember:
// 0012-plek-3.jpg = the twelfth, at place 3. IslandAlbum.cpp.
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include <atomic>

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneCaptureComponent2D;
class UTexture2D;
class FRHIGPUTextureReadback;

struct FAlbum
{
    static constexpr int Wide=720,High=492,Most=200;
    struct FMade { TArray<uint8> Pixels; int W=0,H=0; int64 Number=0; std::atomic<bool> bReady{false}; };      // pixels with all their smaller copies behind each other
    struct FPhoto { FString File; FName Why; int Place=-1, Number=0; TStrongObjectPtr<UTexture2D> Picture; TSharedPtr<FMade,ESPMode::ThreadSafe> Coming; double Used=0.; bool bBad=false; };
    TArray<TSharedPtr<FPhoto>> All;
    FString Folder; int Next=1;
    // The camera, and the way of a picture from the card to a file.
    TStrongObjectPtr<USceneCaptureComponent2D> Lens;
    TSharedPtr<FRHIGPUTextureReadback,ESPMode::ThreadSafe> Back; TSharedPtr<FMade,ESPMode::ThreadSafe> Raw;
    int Stage=0, Again=0; double Age=99., Last=-99., Wait=0.; FName Why; int With=-1, Place=-1;                    // of the last one
    // Asked for, and taken a moment later, when he stands still for it.
    FName Soon; double SoonIn=-1.; int SoonWith=-1, SoonPlace=-1;
    // Where they hang.
    struct FFrame { UStaticMeshComponent* Body=nullptr; UMaterialInstanceDynamic* Skin=nullptr; int Shows=-1; };
    TArray<FFrame> Wall, Room, Cabin, Prize; FFrame Page[4]; UStaticMeshComponent *Corner[4]{},*Leaf=nullptr;            // left, right, front and back of the turning leaf
    int Spread=-1; double Flip=0.; int FlipTo=0;
    // What he did since.
    int Stars=-1, Cakes=-1, Won=-1, Rode=-1; double Riding=0.;
};
