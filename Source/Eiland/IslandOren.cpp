// Which loudspeakers the game plays on. A PlayStation controller on a cable is a pair of loudspeakers to Windows, and Windows likes to choose
// the newest one: then the whole island comes out of a hole of one centimetre in his hands. So the game goes along with what Windows chooses,
// except when that is a controller: then it stays where it was, or takes what it played on last time, or the first real one there is.
#include "IslandGame.h"
#include "AudioDevice.h"
#include "AudioMixerDevice.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
const TCHAR* const Page=TEXT("Westhaven.Sound");
// "Luidsprekers (DualSense Wireless Controller)", and the one of the 4 is only called "Wireless Controller".
bool IsController(const FString& Name)
{
    static const FString Also=[] { FString N; FParse::Value(FCommandLine::Get(),TEXT("OrenNiet="),N); return N; }();      // for the test: pretend that this one is
    for(const TCHAR* Word:{TEXT("DualSense"),TEXT("DualShock"),TEXT("Wireless Controller"),TEXT("Xbox Controller"),TEXT("Gamepad")}) if(Name.Contains(Word)) return true;
    return !Also.IsEmpty() && Name.Contains(Also);
}
// Without a memory: loudspeakers and headphones before a plug at the back where nothing may hang.
int Likely(const FString& Name)
{
    int Is=0;
    for(const TCHAR* Word:{TEXT("speaker"),TEXT("luidspreker"),TEXT("headphone"),TEXT("hoofdtelefoon"),TEXT("headset"),TEXT("koptelefoon")}) if(Name.Contains(Word)) { Is+=2; break; }
    for(const TCHAR* Word:{TEXT("digital output"),TEXT("spdif"),TEXT("s/pdif"),TEXT("optical")}) if(Name.Contains(Word)) { Is-=2; break; }
    return Is;
}
}

void AIslandPilot::WatchEars()
{
    static double Again=0.,Swapped=-9.; static FString Held,Told; static bool bRead=false;
    const double Now=FPlatformTime::Seconds();
    if(Now<Again) return;
    Again=Now+.4;
    FAudioDevice* Device=GEngine?GEngine->GetMainAudioDeviceRaw():nullptr;
    if(!Device) return;
    Audio::IAudioMixerPlatformInterface* Out=static_cast<Audio::FMixerDevice*>(Device)->GetAudioMixerPlatform();
    if(!Out) return;
    if(!bRead) { bRead=true; if(GConfig) GConfig->GetString(Page,TEXT("Last"),Held,GGameUserSettingsIni); }
    Out->SetIsListeningForDeviceEvents(false);            // the engine would jump along at once, also onto a controller
    using FInfo=Audio::FAudioPlatformDeviceInfo;
    FInfo First; if(!Out->GetOutputDeviceInfo(AUDIO_MIXER_DEFAULT_DEVICE_INDEX,First)) return;
    FInfo Want=First;
    if(IsController(First.Name)) {
        uint32 Count=0; Out->GetNumOutputDevices(Count); int Best=-99;
        for(uint32 i=0;i<Count;i++) {
            FInfo Each; if(!Out->GetOutputDeviceInfo(i,Each) || IsController(Each.Name)) continue;
            const int Is=Each.DeviceId==Held?9:Likely(Each.Name);
            if(Is>Best) { Best=Is; Want=Each; }
        }
    }
    const FInfo Is=Out->GetPlatformDeviceInfo();
    if(!IsController(Want.Name) && Want.DeviceId!=Held) { Held=Want.DeviceId; if(GConfig && !bTest) { GConfig->SetString(Page,TEXT("Last"),*Held,GGameUserSettingsIni); GConfig->Flush(false,GGameUserSettingsIni); } }
    if(const FString Say=First.Name+TEXT(" / ")+Want.Name; Say!=Told) { Told=Say; UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_EARS Windows says %s, the game plays on %s (was on %s)"),*First.Name,*Want.Name,*Is.Name); }
    if(Want.DeviceId==Is.DeviceId || Now-Swapped<1.5) return;
    Swapped=Now; Out->RequestDeviceSwap(Want.DeviceId,true,TEXT("Westhaven: never the loudspeaker of a controller"));
}
