#pragma once
// How evenly the frames follow each other. PACE(Name) times one piece of our own work; when a frame takes too long the
// pieces are written down beside the threads, the card, the shaders made in it and the rubbish collected in it.
// Costs one test of a bool while nobody measures (-IslandPace).
#include "CoreMinimal.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace pace
{
extern bool bOn;
void Add(const TCHAR* Name,double Ms);
void Start();                                   // from now on every frame counts
void Scene(const TCHAR* Name);                  // what he is doing now
void Skip(int Frames);                          // a photograph is being written: those frames do not count
void Dark(int How);                             // 1 behind the curtain, 2 just set down by the script: counted apart
void Where(double X,double Y);                   // where his own ride stands in the picture, in points
void Finish();                                  // the tables in the log, every frame in Saved/Pace.csv
struct FSpan
{
    const TCHAR* Name; double At;
    explicit FSpan(const TCHAR* Who):Name(Who),At(bOn?FPlatformTime::Seconds():0.) {}
    ~FSpan() { if(bOn) Add(Name,(FPlatformTime::Seconds()-At)*1000.); }
};
}
#define PACE(Name) TRACE_CPUPROFILER_EVENT_SCOPE(Island_##Name); const pace::FSpan PaceSpan_##Name(TEXT(#Name))
