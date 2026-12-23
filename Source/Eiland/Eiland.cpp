#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "IslandSamenBank.h"

class FWesthavenModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override { bank::Begin(); }       // two on one sofa: that has to be known before there is a window
};

IMPLEMENT_PRIMARY_GAME_MODULE(FWesthavenModule, Eiland, "Eiland");
