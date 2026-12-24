#include "IslandVoice.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
// Plain 16 bit PCM, one or two channels.
bool ReadWave(const FString& Path,FIslandVoice::FClip& Clip)
{
    TArray<uint8> File; klank::Tune Tune;
    if(!FFileHelper::LoadFileToArray(File,*Path,FILEREAD_Silent) || !klank::Read(File.GetData(),size_t(File.Num()),Tune) || Tune.data.size()<2000) return false;
    Clip.Channels=Tune.channels; Clip.Rate=Tune.rate; Clip.Frames=int(Tune.data.size())/Tune.channels;
    Clip.Wave=TArray<int16>(Tune.data.data(),Clip.Frames*Clip.Channels);
    return true;
}
}

void FIslandVoice::Load(const FString& Folder)
{
    TArray<FString> Files; Bron=Folder;
    IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.wav")),true,false);
    int Spoken=0, Played=0;
    for(const FString& File:Files) {
        const bool Line=File.StartsWith(TEXT("vo_")), Track=File.StartsWith(TEXT("mu_"));
        if(!Line && !Track) continue;
        FClip Clip;
        if(!ReadWave(Folder/File,Clip)) continue;
        const FString Stem=FPaths::GetBaseFilename(File);
        if(Line) {
            Clip.Line=Rules.Add(TCHAR_TO_UTF8(*Stem.Mid(3).ToLower()),Clip.Frames/Clip.Rate);
            Lines.Add(FName(*Stem.Mid(3)),MoveTemp(Clip)); Spoken++;
        }
        else { Tracks.Add(FName(*Stem),MoveTemp(Clip)); Played++; }
    }
    Loaded=Spoken+Played;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_VOICE %d lines, %d pieces of music"),Spoken,Played);
}

void FIslandVoice::Taal(bool bEnglish)
{
    if(bEnglish==bAnders) return;
    if(!bGelezen) {
        bGelezen=true; TArray<FString> Files; IFileManager::Get().FindFiles(Files,*(Bron/TEXT("en/vo_*.wav")),true,false);
        for(const FString& File:Files) { FClip Clip; const FName Key(*FPaths::GetBaseFilename(File).Mid(3)); if(const FClip* Dutch=Lines.Find(Key); Dutch && ReadWave(Bron/TEXT("en")/File,Clip)) { Clip.Line=Dutch->Line; Ander.Add(Key,MoveTemp(Clip)); } }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_VOICE %d of %d lines in English"),Ander.Num(),Lines.Num());
    }
    // The two change places. The samples themselves stay where they are, so the mixer may finish what it is saying.
    for(auto& Each:Ander) if(FClip* Here=Lines.Find(Each.Key)) { Swap(*Here,Each.Value); Rules.lines[size_t(Here->Line)].length=Here->Frames/Here->Rate; }
    bAnders=bEnglish;
}

bool FIslandVoice::Say(FName Key,double Again,double Patience,bool SmallTalk)
{
    const FClip* Clip=Lines.Find(Key);
    return Clip && Rules.Want(Clip->Line,Again,Patience,SmallTalk);
}

bool FIslandVoice::Ask(FName Key)
{
    const FClip* Clip=Lines.Find(Key);
    return Clip && Rules.Ask(Clip->Line);
}

bool FIslandVoice::Said(FName Key) const
{
    const FClip* Clip=Lines.Find(Key);
    return Clip && Rules.lines[size_t(Clip->Line)].heard>island::SpeechRules::Never;
}

FName FIslandVoice::Latest() const
{
    const int Last=Rules.Latest();
    return Last<0?FName():FName(UTF8_TO_TCHAR(Rules.lines[size_t(Last)].key.c_str()));
}

bool FIslandVoice::Playing(FName& Track,double& Seconds) const
{
    const FDeck& D=Decks[Live];
    Track=D.Name; Seconds=Mixer && D.Clip?Mixer->deckAt[Live].load(std::memory_order_relaxed)/double(D.Clip->Rate):0.;
    return Volume>0 && !bMute && Mixer && D.Clip && D.bTold && D.Aim>.3;
}

// The mixer hears of a piece of music when it begins and when it has to go.
void FIslandVoice::Tell(int Which)
{
    FDeck& Deck=Decks[Which];
    klank::Order O; O.what=klank::Do::Music; O.slot=uint16(Which); O.v[0]=float(Deck.Aim);
    if(Deck.From>=0.) {
        if(Deck.Clip) { O.data=Deck.Clip->Wave.GetData(); O.frames=Deck.Clip->Frames; O.more=uint8(Deck.Clip->Channels); O.v[1]=Deck.Clip->Rate; O.v[2]=float(Deck.From); }
        else O.id=-2;
    }
    if(Mixer && Mixer->Send(O)) { Deck.bTold=true; Deck.From=-1.; }
}

void FIslandVoice::Music(FName Track)
{
    if(Decks[Live].Name==Track) { if(Decks[Live].Aim<1.) { Decks[Live].Aim=1.; Decks[Live].bTold=false; } return; }
    FDeck& Old=Decks[Live];
    if(Old.Clip && Mixer) Left.Add(Old.Name,Mixer->deckAt[Live].load()/double(Old.Clip->Rate));
    Old.Aim=0.; Old.bTold=false;
    Live^=1;
    FDeck& Deck=Decks[Live];
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_MUSIC %s at %.1f"),*Track.ToString(),Rules.clock);
    Deck.Name=Track;
    Deck.Clip=Tracks.Find(Track);
    const double* Kept=Left.Find(Track);
    Deck.From=Kept && Deck.Clip && *Kept<Deck.Clip->Frames/double(Deck.Clip->Rate)?*Kept:0.;
    Deck.Aim=1.; Deck.bTold=false;
}

void FIslandVoice::Organ(FName Track,double Gain)
{
    if(Place.Name!=Track) { Place.Name=Track; Place.Clip=Tracks.Find(Track); Place.bTold=false; }
    Place.Aim=FMath::Clamp(Gain,0.,1.);
}

void FIslandVoice::Tick(double Dt)
{
    if(Speaking) {
        Left_-=Dt;
        if((Mixer && int32(Mixer->spoken.load(std::memory_order_acquire)-Tag)>=0) || Left_<0.) Finish();
        else if(Rules.Cut() && !bStopped && Mixer) { klank::Order O; O.what=klank::Do::Quiet; bStopped=Mixer->Send(O); Left_=FMath::Min(Left_,.4); }
    }
    if(Rules.Lost()) Finish();
    const int Next=Rules.Step(Dt);
    if(Next>=0) {
        // What was really said, for the tests and for looking back at an afternoon of playing: what
        // sort of line, how quiet it was before it, and how much was said since the beginning.
        const auto& Line=Rules.lines[size_t(Next)];
        Speaking=Lines.Find(FName(UTF8_TO_TCHAR(Line.key.c_str())));
        bStopped=false; ++Tag; Left_=Line.length+1.;
        if(Speaking && Mixer && !bMute) {
            klank::Order O; O.what=klank::Do::Speak; O.id=int(Tag); O.data=Speaking->Wave.GetData(); O.frames=Speaking->Frames; O.v[0]=Speaking->Rate;
            Mixer->Send(O);
        }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SAYS %s at %.1f, %s of %.1f s after %.1f s of quiet, %d lines and %.0f s in all"),UTF8_TO_TCHAR(Line.key.c_str()),
            Rules.clock,UTF8_TO_TCHAR(island::SpeechRules::NameOf(Rules.SpeakingKind())),Line.length,Rules.CalmBefore(),Rules.said,Rules.talked);
    }
    for(int i=0;i<2;i++) if(!Decks[i].bTold) Tell(i);
    if(Mixer && (!Place.bTold || FMath::Abs(Place.Aim-PlaceTold)>.01 || (Place.Aim<=0. && PlaceTold>0.) || (Place.Aim>0. && (Nag-=Dt)<0.))) {
        Nag=.5;                   // another organ only starts when the first one has faded
        klank::Order O; O.what=klank::Do::Organ; O.v[0]=Place.Clip?float(Place.Aim):0.f;
        if(Place.Clip) { O.data=Place.Clip->Wave.GetData(); O.frames=Place.Clip->Frames; O.more=uint8(Place.Clip->Channels); O.v[1]=Place.Clip->Rate; }
        if(Mixer->Send(O)) { Place.bTold=true; PlaceTold=Place.Aim; }
    }
}
