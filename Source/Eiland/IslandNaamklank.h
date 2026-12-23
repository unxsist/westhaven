#pragma once
// A sound by its name. The part "klank" makes them one after another and adds their names to the list of IslandSounds.h; whoever asks for one here gets it as
// soon as it is there, and until then whatever he plays instead: KlankOf(TEXT("boem_hap")) is ESound::Count while there is none.
#include "IslandSounds.h"

inline ESound KlankOf(const TCHAR* Name,ESound Else=ESound::Count)
{
    static const TMap<FString,ESound> All=[] {
        TMap<FString,ESound> Names;
#define X(Which) Names.Add(TEXT(#Which),ESound::Which);
        ISLAND_SOUNDS(X)
#undef X
        return Names;
    }();
    const ESound* Found=All.Find(Name); return Found?*Found:Else;
}
