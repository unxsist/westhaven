#include "IslandGame.h"
#include "Misc/FileHelper.h"

// Opt-in verification on a staged game. Input files are private QA data, never cooked.
// Run only before music or narration starts so the copies have no active audio pointers.
void AIslandPilot::QualityChecks()
{
    FString Folder;
    if(!bTest || !FParse::Value(FCommandLine::Get(),TEXT("IslandAudit="),Folder)) return;

    FString Old;
    if(!FFileHelper::LoadFileToString(Old,*(Folder/TEXT("Before.sav"))) || Old.IsEmpty()) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_SAVE_FAIL missing test file"));
        return;
    }
    ReadProgress(Old);
    const FString RoundTrip=ProgressText(UTF8_TO_TCHAR(Saga.Pack().c_str()));
    TArray<FString> Fields;
    Old.ParseIntoArrayLines(Fields);
    int Errors=0;
    for(const FString& SavedField:Fields) if(!RoundTrip.Contains(TEXT("\n")+SavedField+TEXT("\n"),ESearchCase::CaseSensitive) &&
                                         !RoundTrip.StartsWith(SavedField+TEXT("\n"),ESearchCase::CaseSensitive)) {
        FString Key,Value;
        SavedField.Split(TEXT("="),&Key,&Value);
        UE_LOG(LogTemp,Error,TEXT("ISLAND_SAVE_FAIL changed field %s"),*Key);
        ++Errors;
    }
    const int Initial=Voice.Mode();
    if(!Old.Contains(TEXT("voice=")) && Initial!=1) ++Errors;
    const int Music=Voice.Volume;
    for(int i=0;i<3;i++) {
        Voice.SetMode(i);
        const FString Saved=ProgressText(Lore.Saved);
        Voice.SetMode((i+1)%3);
        ReadProgress(Saved);
        if(Voice.Mode()!=i || Voice.Volume!=Music || ProgressText(Lore.Saved)!=Saved) ++Errors;
    }
    ReadProgress(Old);
    if(Errors || Voice.Mode()!=Initial) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_SAVE_FAIL %d differences"),Errors);
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("ISLAND_SAVE_CHECKED %d fields + 3 speech settings"),Fields.Num());

    // These are actual starts from a previous log, with no names or world states.
    // Re-offer ALL the events, even the automatic countdowns the guide now skips.
    // This measures the mixer and the scheduler, not a reconstruction of player movement.
    TArray<FString> Log;
    if(!FFileHelper::LoadFileToStringArray(Log,*(Folder/TEXT("voice.txt"))) || Log.IsEmpty()) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_VOICE_FAIL missing trace"));
        return;
    }
    struct FEvent { FName Key; double At,Again,Wait; };
    TArray<FEvent> Events;
    for(const FString& Row:Log) {
        FString Id,Time;
        if(!Row.Split(TEXT(" "),&Id,&Time) || !Time.IsNumeric()) { UE_LOG(LogTemp,Error,TEXT("ISLAND_VOICE_FAIL invalid row")); return; }
        const FName Key(*Id);
        const double At=FCString::Atod(*Time);
        if(!Voice.Has(Key) || At<0. || At>86400. || (Events.Num() && Events.Last().At>At)) {
            UE_LOG(LogTemp,Error,TEXT("ISLAND_VOICE_FAIL invalid event %d"),Events.Num());
            return;
        }
        const bool Story=Id.StartsWith(TEXT("film_")) || Id.StartsWith(TEXT("q_"));
        const bool Count=Id.StartsWith(TEXT("count_"));
        Events.Add({Key,At,Story?0.:Count?.1:60.,Story?30.:Count?(Id.Equals(TEXT("count_0"),ESearchCase::IgnoreCase)?1.:.3):5.});
    }
    for(int Mode=0;Mode<=2;Mode++) {
        FIslandVoice Replay=Voice;
        TUniquePtr<klank::Mixer> Quiet=MakeUnique<klank::Mixer>();      // a mixer of its own, which nobody hears
        TArray<float> Sound,Alone; Sound.SetNumZeroed(2*1600); Alone.SetNumZeroed(3*1600);
        Replay.Mixer=Quiet.Get();
        Replay.SetMode(Mode);
        UE_LOG(LogTemp,Display,TEXT("ISLAND_AUDIT_BEGIN mode %d events %d"),Mode,Events.Num());
        int At=0,Starts=0,Frames=0;
        for(int Step=0;Step<=FMath::CeilToInt((Events.Last().At+32.)*30.);Step++) {
            while(At<Events.Num() && Events[At].At<=Step/30.) {
                const FEvent& Event=Events[At++];
                Replay.Say(Event.Key,Event.Again,Event.Wait);
            }
            const bool Silent=Replay.Silence()>0.;
            Replay.Tick(1./30.);
            if(Replay.Silence()>0.) continue;
            if(Silent) ++Starts;
            ++Frames;
            Quiet->Render(Sound.GetData(),1600,Alone.GetData());
            for(int j=0;j<1600;j++) if(!FMath::IsFinite(Sound[2*j]+Sound[2*j+1]) || (!Mode && Alone[3*j]!=0.f)) {
                UE_LOG(LogTemp,Error,TEXT("ISLAND_VOICE_FAIL mix"));
                return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("ISLAND_AUDIT_END mode %d starts %d spoken %.1fs"),Mode,Starts,Frames/30.);
        if((Mode==0 && Frames!=0) || (Mode!=0 && Starts==0)) UE_LOG(LogTemp,Error,TEXT("ISLAND_VOICE_FAIL mode %d"),Mode);
    }
}

// In an offscreen run, the fixed simulation clock is unrelated to real render
// time. Measure wall time between frames, excluding startup and PNG readback.
void AIslandPilot::QualityTiming(bool Done)
{
    if(!Done) {
        const double Now=FPlatformTime::Seconds();
        if(SkipTimings>0) --SkipTimings;
        else TestTimes.Add(1000.*(Now-LastTestFrame));
        LastTestFrame=Now;
        return;
    }
    const int N=TestTimes.Num();
    if(N<100) return;
    TestTimes.Sort();
    int Slow=0;
    for(double Ms:TestTimes) if(Ms>33.333) Slow++;
    UE_LOG(LogTemp,Display,TEXT("ISLAND_TIMING frames %d median %.2f ms p95 %.2f ms p99 %.2f ms over33 %d max %.2f ms"),
        N,TestTimes[N/2],TestTimes[N*95/100],TestTimes[N*99/100],Slow,TestTimes.Last());
}
