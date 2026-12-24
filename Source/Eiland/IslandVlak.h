#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "IslandVlak.generated.h"

// Two faces of one model in exactly the same plane: the card cannot choose, and the picture shows jagged pieces of both that change when he moves.
// This looks through every model and lifts the smaller one a few millimetres off the other. After an import: UnrealEditor-Cmd Eiland.uproject -run=IslandVlak -Do
//   without -Do it only says what it finds; -Only=Gevel,Stad: paths with one of these words; -Part=0 -Of=3: a third of the models (three side by side); -Known: they are good as they are now (Saved/Vlak); -Warm: only makes what the engine derives from them (light, coarse shapes).
UCLASS()
class UIslandVlakCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    virtual int32 Main(const FString& Params) override;
};
