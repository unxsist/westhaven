// What he hears, once a picture: the game says what happens (PlaySounds, IslandGame.cpp), his ears get the place he is in
// (IslandGehoor.cpp), and the mixer (IslandKlank.cpp) makes the sound on the thread of the sound card.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "IslandSpeaker.h"
#if __has_include("IslandCityPlan.h")
#include "IslandCityPlan.h"
#endif
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace island;

// Where the trees stand, in squares of 32 metres: a wood sounds like a wood.
double IslandTune(const TCHAR* Key,double Else);      // IslandWeather.cpp
void AIslandPilot::HearWoods(const TArray<FVector>& Trunks)
{
    Groves.Empty(Trunks.Num()/6);
    for(const FVector& S:Trunks) Groves.FindOrAdd(FIntPoint(FMath::FloorToInt32(S.X/32.),FMath::FloorToInt32(S.Y/32.)))++;
}

// Somebody drives or flies past. How fast it comes closer makes it higher, how fast it goes away makes it lower.
void AIslandPilot::HearPasser(double Dt,const FVector& Offset,double Away,double Speed,gehoor::Voice Sort,bool bPlane)
{
    auto& Q=bPlane?EarScene.plane:EarScene.car;
    const double Reach=bPlane?900.:130.;
    const bool bNew=!Q.on || FMath::Abs(Q.away-Away)>90.*FMath::Max(Dt,.01)+2.;
    const double Closing=bNew || Dt<=0.?0.:(Q.away-Away)/Dt;
    Q.closing=bNew?0.:Q.closing+(FMath::Clamp(Closing,-90.,90.)-Q.closing)*FMath::Min(1.,Dt*9.);
    Q.on=Away<Reach; Q.away=Away; Q.speed=Speed; Q.voice=Sort;
    const double Side=(Offset.Y*FMath::Cos(ViewYaw)-Offset.X*FMath::Sin(ViewYaw))/FMath::Max(4.,Offset.Size());
    Q.side+=(Side-Q.side)*(bNew?1.:FMath::Min(1.,Dt*12.));
}

// The place he is in, as only the renderer knows it.
void AIslandPilot::Listen(double Dt)
{
    const Pose& P=Game.Player();
    auto& H=EarScene;
    H.yaw=ViewYaw; H.menu=false; H.under=Ocean.bUnder; H.gone=FMath::Clamp(double(SpaceSky),0.,1.);
#if __has_include("IslandCityGrown.inl")
    H.city=FMath::Clamp(wijk::Built(P.x,P.y),0.,1.);
#else
    H.city=wijk::Amid(P.x,P.y);
#endif
    H.shore=FMath::Max(Game.Sailing()?1.:0.,FMath::Max(Birds,Boats));
    // Behind the wheel or at the window of a train: the world comes through the glass.
#if __has_include("IslandSeat.h")
    H.inside=OwnSeat.Inside();
    H.eyes=OwnEyes.in;
#endif
#if __has_include("IslandRailShow.h")
    H.inside=FMath::Max(H.inside,RailInside());
#endif
    // The trees in the four squares round him, weighed by how close they are.
    const double U=P.x/32.-.5, V=P.y/32.-.5; const int A=FMath::FloorToInt32(U), B=FMath::FloorToInt32(V); double Trees=0.;
    for(int i=0;i<2;i++) for(int j=0;j<2;j++) if(const int32* N=Groves.Find(FIntPoint(A+i,B+j))) Trees+=*N*(i?U-A:1.-(U-A))*(j?V-B:1.-(V-B));
    const double Thick=FMath::Clamp(Trees/6.,0.,1.);
    H.trees+=(Thick-H.trees)*FMath::Min(1.,Dt*2.);
    Sounds.bAboard=Game.rail.aboard>=0;
    if(bTape) Sounds.Half(int(IslandTune(TEXT("half"),0.)));      // half=1 in a film: what the right one of two halves hears, -1 the left one
    Sounds.Ears.Step(Game,H,Dt);
}

void AIslandPilot::UpdateSound()
{
    if(!Sounds.Mixer.IsValid()) return;
    klank::Mixer& Mix=*Sounds.Mixer;
    const bool Real=Sounds.bReady, Paused=InMenu() && !bFilm;
    const double Dt=bTest?(bReel?1./60.:TestStep):FMath::Clamp(Game.time-HeardAt,0.,.1);
    HeardAt=Game.time;
    if(Real) {
        PlaySounds();
        if(!Paused) {
            Listen(Dt);
            // The puffs of the steam engine: one for every beat of its wheels (RailSounds says how fast and how loud).
            if(ChuffAim>.02) {
                const double Was=ChuffPhase; ChuffPhase+=Dt*ChuffRate;
                if(FMath::FloorToDouble(ChuffPhase)>FMath::FloorToDouble(Was)) Sounds.Play(ESound::spoor_puf,.6*ChuffAim*(int64(ChuffPhase)%4?.86:1.),0.,.94+.03*(int64(ChuffPhase)%3));
            }
            if(ChimeAge<=0.) Sounds.Play(ESound::chime_win,.26);
            Sounds.Flush(Dt);
        } else Sounds.Flush(Dt,true);                         // a menu: the motor in the garage hall
        Sounds.Quiet();                                       // only now: the world (UpdateWorld) asks for its loops BEFORE this function, and they have to reach Flush
    }
    ButtonAge+=Dt; ChimeAge+=Dt;
    // In a menu the game holds its breath. The guide and the music play on.
    const double Loud=Voice.Loudness(), Hears=Paused?0.:1.;
    if((Loud!=HeardLoud || Hears!=HeardGame) && Mix.Volume(float(Loud),float(Hears))) { HeardLoud=Loud; HeardGame=Hears; }
    Voice.bMute=(bTape && FilmQuiet()) || Sounds.WhichHalf()>0;           // a trailer has its own music; the right half of two leaves both to the left one
    if(!bTape && !bReel) return;

    // The tape and the film: exactly as much sound as belongs to this picture, and nothing by the clock of the sound card.
    const int Count=bReel?klank::Rate/60:FMath::RoundToInt(klank::Rate*TestStep);
    TArray<float> Out,Three; Out.SetNumUninitialized(Count*2); Three.SetNumUninitialized(Count*3);
    Mix.Render(Out.GetData(),Count,Three.GetData());
    TArray<int16> Audio; Audio.SetNumUninitialized(Count*2);
    for(int i=0;i<Count*2;i++) Audio[i]=int16(FMath::RoundToInt(32000.f*FMath::Clamp(Out[i],-1.f,1.f)));
    const auto* Bytes=reinterpret_cast<const uint8*>(Audio.GetData());
    if(Recording()) ReelAudio.Append(Bytes,2*Count*sizeof(int16));
    if(!bTape) return;
    Tape.Append(Bytes,2*Count*sizeof(int16));
    // Three tracks: her voice, then the rest left and right; 16000 is full scale, so twice too loud still fits.
    for(float Value:Three) { const int16 Kept=int16(FMath::Clamp(Value*16000.f,-32767.f,32767.f)); Stems.Append(reinterpret_cast<const uint8*>(&Kept),sizeof(Kept)); }
    TapeSamples+=Count;
    // What is on it, every three seconds: so that nothing sounds twice without anybody noticing.
    if((TapeSamples-Count)/(klank::Rate*3)!=TapeSamples/(klank::Rate*3)) {
        const Pose& P=Game.Player();
        UE_LOG(LogTemp,Display,TEXT("ISLAND_HEARD %.1f at %.0f %.0f %.0f hour %.1f:%s"),TapeSamples/double(klank::Rate),P.x,P.y,P.z,Game.weather.hour,*Sounds.Tell(.02));
    }
    if(Tape.Num()>=klank::Rate*4*4) {
        FFileHelper::SaveArrayToFile(Tape,*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Tape.raw")),&IFileManager::Get(),FILEWRITE_Append);
        Tape.Reset();
        FFileHelper::SaveArrayToFile(Stems,*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Stems.raw")),&IFileManager::Get(),FILEWRITE_Append);
        Stems.Reset();
    }
}
