#include "IslandTaal.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Actor.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace taal
{
namespace
{
struct FWoord { const TCHAR* Dutch; const TCHAR* English; };
const FWoord Woorden[]={
#include "IslandTaal.inl"
};
int Taal=Nederlands;
TMap<FString,FString> Vast,Gezien;             // the table (upper and lower case count as the same), and what came by already, exactly as it was written
struct FMal { TArray<FString> Dutch,English; };
TArray<FMal> Mallen;                            // with a name in them: "HOI *!"
TSet<FString> Gemist;

FString Boek() { return FPaths::ProjectSavedDir()/TEXT("Taal.txt"); }
bool Hoofd(const FString& W) { return W.Equals(W.ToUpper(),ESearchCase::CaseSensitive) && !W.Equals(W.ToLower(),ESearchCase::CaseSensitive); }

void Lees()
{
    if(Vast.Num()) return;
    for(const FWoord& W:Woorden) {
        const FString D(W.Dutch),E(W.English);
        if(!D.Contains(TEXT("*"))) { Vast.Add(D,E); continue; }
        FMal& M=Mallen.AddDefaulted_GetRef(); D.ParseIntoArray(M.Dutch,TEXT("*"),false); E.ParseIntoArray(M.English,TEXT("*"),false);
    }
    Mallen.Sort([](const FMal& A,const FMal& B) { int La=0,Lb=0; for(const auto& P:A.Dutch) La+=P.Len(); for(const auto& P:B.Dutch) Lb+=P.Len(); return La>Lb; });      // the most particular one first
}

// Straight from the table, or the same with the numbers taken out and put back.
bool Uit(const FString& Words,FString& Out)
{
    if(const FString* Has=Vast.Find(Words)) { Out=Hoofd(Words)?Has->ToUpper():*Has; return true; }
    FString Bare; TArray<FString> Numbers;
    for(int i=0;i<Words.Len();) { if(!FChar::IsDigit(Words[i])) { Bare.AppendChar(Words[i++]); continue; } const int From=i; while(i<Words.Len() && FChar::IsDigit(Words[i])) i++; Numbers.Add(Words.Mid(From,i-From)); Bare.AppendChar(TEXT('#')); }
    const FString* Has=Numbers.Num()?Vast.Find(Bare):nullptr; if(!Has) return false;
    const FString Shape=Hoofd(Words)?Has->ToUpper():*Has; Out.Reset(); int n=0;
    for(const TCHAR C:Shape) if(C==TEXT('#')) { if(Numbers.IsValidIndex(n)) Out+=Numbers[n]; n++; } else Out.AppendChar(C);
    return true;
}

FString Reken(const FString& Words,int Deep)
{
    FString Out; if(Uit(Words,Out)) return Out;
    if(Deep<2) for(const FMal& M:Mallen) {
        const FString& Head=M.Dutch[0]; if(!Head.IsEmpty() && !Words.StartsWith(Head)) continue;       // (nothing at all is no beginning, says StartsWith)
        int At=Head.Len(); TArray<FString> Names; bool bGoed=true;
        for(int k=1;k<M.Dutch.Num();k++) {
            const FString& Next=M.Dutch[k]; const int Found=k+1==M.Dutch.Num()?(Next.IsEmpty() || Words.EndsWith(Next)?Words.Len()-Next.Len():-1):Words.Find(Next,ESearchCase::IgnoreCase,ESearchDir::FromStart,At);
            if(Found<=At && !(Found==At && k>1)) { bGoed=false; break; }
            Names.Add(Words.Mid(At,Found-At)); At=Found+Next.Len();
        }
        if(!bGoed || Names.Num()!=M.Dutch.Num()-1) continue;
        for(int k=0;k<M.English.Num();k++) { Out+=M.English[k]; if(Names.IsValidIndex(k) && k+1<M.English.Num()) Out+=Reken(Names[k],Deep+1); }
        return Out;
    }
    int Letters=0; for(const TCHAR C:Words) Letters+=FChar::IsAlpha(C)?1:0;
    if(!Deep && Letters>2 && Gemist.Num()<900 && !Gemist.Contains(Words)) { Gemist.Add(Words); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TAAL_MIST %s"),*Words); }
    return Words;
}
}

int Nu() { return Taal; }

void Begin(bool bHadGame)
{
    FString Text; int Asked=-1;
    if(FParse::Value(FCommandLine::Get(),TEXT("IslandTaal="),Asked)) Taal=FMath::Clamp(Asked,0,int(Talen)-1);
    else if(FFileHelper::LoadFileToString(Text,*Boek())) Taal=FMath::Clamp(FCString::Atoi(*Text),0,int(Talen)-1);
    else {
        const FString Windows=FInternationalization::Get().GetDefaultLanguage()->GetTwoLetterISOLanguageName();
        Taal=bHadGame || Windows==TEXT("nl")?Nederlands:Engels; FFileHelper::SaveStringToFile(FString::FromInt(Taal),*Boek());
    }
    if(Anders()) Lees();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TAAL %s, %d words"),Taal==Engels?TEXT("English"):TEXT("Dutch"),int(UE_ARRAY_COUNT(Woorden)));
}

void Volgende()
{
    Taal=(Taal+1)%Talen; if(Anders()) Lees();
    FFileHelper::SaveStringToFile(FString::FromInt(Taal),*Boek()); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TAAL %d chosen"),Taal);
}

FString Zeg(const FString& Words)
{
    if(!Anders() || Words.IsEmpty()) return Words;
    // Case matters here, and FString does not look at it: the first letters are part of the key.
    FString Key=Words; Key.AppendChar(Hoofd(Words)?TEXT('\x1'):TEXT('\x2'));
    if(const FString* Has=Gezien.Find(Key)) return *Has;
    if(Gezien.Num()>6000) Gezien.Reset();       // names and numbers that keep changing
    const FString Out=Reken(Words,0); Gezien.Add(MoveTemp(Key),Out); return Out;
}

void Ken(const FString& Words)
{
    if(!Anders() || Words.IsEmpty() || !Words.Contains(TEXT(" "))) return;
    FString Key=Words; Key.AppendChar(Hoofd(Words)?TEXT('\x1'):TEXT('\x2')); Gezien.FindOrAdd(MoveTemp(Key),Words);
}

void Borden(AActor* Of)
{
    static TMap<TWeakObjectPtr<UTextRenderComponent>,TPair<FString,FString>> Eigen;        // what it says in Dutch, and what we put there
    if(!Of || (!Anders() && !Eigen.Num())) return;
    TInlineComponentArray<UTextRenderComponent*> All(Of); int n=0;
    for(auto* Each:All) {
        const FString Now=Each->Text.ToString(); auto& Own=Eigen.FindOrAdd(Each); if(Now!=Own.Value || Own.Key.IsEmpty()) Own.Key=Now;
        const FString Says=Zeg(Own.Key); Own.Value=Says; if(Says!=Now) { Each->SetText(FText::FromString(Says)); n++; }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TAAL %d boards, %d changed"),All.Num(),n);
}
}
