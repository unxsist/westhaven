#pragma once
#ifndef WESTHAVEN_PLAIN        // Tests/Guidance.cpp reads only the rules, without the engine
#include "CoreMinimal.h"
#endif
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// ---------------------------------------------------------------- when she may speak
// Plain arithmetic, without the renderer or the sound. The story, the film, the countdown and
// whatever he asks for are always said. Everything else has to earn its place: it needs silence
// before it, a good while since the last line of its sort, and it has to be said right away.
// What cannot be said in time is dropped and forgotten, never saved up.
namespace island
{
// How much a line matters, from the least to the most.
enum class SpeechKind : uint8_t
{
    Street,    // a hello from somebody he passes
    Chat,      // what he can see for himself: places, rides, weather, bumps, jumps
    Cheer,     // something he really did: stars, a record, a finished job
    Help,      // how something works
    Task,      // what he needs to know now
    Story,     // the film and the friends
    Count,     // the numbers before a launch
    Asked,     // he pressed the button to hear it
    Number
};
// What a line is about, so that it stops once that is over.
enum class SpeechTopic : uint8_t { Free, Menu, Ride, Call, Race, Film, Tale };

class SpeechRules
{
public:
    enum Amount : int { Off, Quiet, More };
    struct Line
    {
        std::string key;
        SpeechKind kind=SpeechKind::Chat;
        SpeechTopic topic=SpeechTopic::Free;
        double rest=0.;            // its own seconds before it may come back, or 0 for what its kind does
        double length=0.;          // seconds
        double heard=Never;
    };
    static constexpr double Never=-1.e12;
    std::vector<Line> lines;
    double clock=0.;
    int said=0; double talked=0.;  // lines and seconds since the beginning: for measuring

    // Every line finds its place here by the beginning of its name, and the longest match counts.
    // A name that is not in the list is chat, so a new recording is quiet until it is put here.
    struct Place { const char* stem; SpeechKind kind; SpeechTopic topic; double rest; };
    static const Place& PlaceOf(const std::string& key)
    {
        using K=SpeechKind; using T=SpeechTopic;
        static constexpr Place Chatter={"",K::Chat,T::Free,0.};
        static constexpr Place List[]={
            {"film_",K::Story,T::Film,0.},{"q_",K::Story,T::Tale,0.},{"count_",K::Count,T::Free,0.},
            // A friend says hello when he walks up to him, but not every time.
            {"hallo_",K::Help,T::Free,600.},{"schip_kapitein_",K::Task,T::Free,8.},{"straat_",K::Street,T::Free,0.},
            // Who he is: part of the beginning.
            {"kleding_eerste",K::Task,T::Menu,0.},{"naam",K::Task,T::Menu,1.e9},
            {"kleding",K::Chat,T::Menu,0.},{"kleding_slot",K::Help,T::Menu,0.},{"garage_open",K::Chat,T::Menu,0.},{"kaart",K::Help,T::Menu,0.},
            // How things work.
            {"reset_",K::Task,T::Ride,600.},{"swim_",K::Task,T::Free,1.e9},{"enter_",K::Help,T::Free,0.},
            {"drive_",K::Help,T::Ride,0.},{"fly_",K::Help,T::Ride,0.},{"heli_",K::Help,T::Ride,0.},{"boat",K::Help,T::Ride,0.},
            {"vliegauto_key",K::Help,T::Ride,0.},{"vliegauto_pad",K::Help,T::Ride,0.},{"vliegauto_",K::Chat,T::Ride,0.},{"ride_",K::Chat,T::Ride,0.},
            {"turbo_",K::Help,T::Ride,0.},{"mouse_key",K::Help,T::Ride,0.},{"chute",K::Help,T::Ride,0.},{"smoke_",K::Help,T::Ride,0.},
            {"map_",K::Help,T::Free,0.},{"garage_",K::Help,T::Free,0.},{"sky_key",K::Help,T::Free,0.},{"sky_pad",K::Help,T::Free,0.},
            {"pijlen",K::Help,T::Free,0.},{"kaart_weg",K::Help,T::Free,0.},{"rail_cab",K::Help,T::Free,0.},
            {"hond_",K::Help,T::Free,600.},{"dier_",K::Help,T::Free,600.},{"hond_kiezen",K::Help,T::Menu,0.},
            // The emergency calls. Only the call itself cannot be missed.
            {"call_",K::Task,T::Call,0.},{"call_new",K::Chat,T::Call,0.},{"call_there",K::Chat,T::Call,0.},{"call_bring",K::Chat,T::Call,0.},
            {"call_medal",K::Chat,T::Free,0.},{"done_",K::Cheer,T::Free,0.},
            // The work: what to do, and well done.
            {"werk_",K::Task,T::Ride,0.},{"werk_hallo",K::Help,T::Free,1.e9},{"werk_zand_klaar",K::Cheer,T::Free,0.},{"werk_zwembad_klaar",K::Cheer,T::Free,0.},{"werk_laad_klaar",K::Cheer,T::Free,0.},
            {"werk_toren_klaar",K::Cheer,T::Free,0.},{"werk_bakken_klaar",K::Cheer,T::Free,0.},{"werk_ploeg_klaar",K::Cheer,T::Free,0.},{"werk_balen_klaar",K::Cheer,T::Free,0.},
            // The races.
            {"race_",K::Chat,T::Race,0.},{"rikkie_",K::Chat,T::Race,0.},{"race_verkeerd",K::Task,T::Race,0.},{"race_klaar",K::Help,T::Race,0.},
            {"race_gewonnen",K::Cheer,T::Free,0.},{"race_podium",K::Cheer,T::Free,0.},{"race_gedaan",K::Cheer,T::Free,0.},
            // Space: what he has to do next.
            {"space_suit",K::Help,T::Free,0.},{"space_suited",K::Chat,T::Free,0.},{"space_button",K::Help,T::Free,0.},
            {"space_lift",K::Task,T::Free,0.},{"space_wait",K::Task,T::Free,0.},{"space_orbit",K::Task,T::Free,1800.},
            {"space_home",K::Help,T::Free,600.},{"space_far",K::Help,T::Free,600.},
            // Worth a cheer.
            {"welcome",K::Cheer,T::Free,0.},{"huis_thuis",K::Cheer,T::Free,0.},{"schip_welkom",K::Cheer,T::Free,0.},
            {"stars_",K::Cheer,T::Free,0.},{"stars_all",K::Task,T::Free,0.},{"record",K::Cheer,T::Free,0.},{"goal",K::Cheer,T::Free,0.},
            {"tow",K::Cheer,T::Free,0.},{"level_2",K::Cheer,T::Free,0.},{"dieren_",K::Cheer,T::Free,0.}};
        const Place* best=&Chatter; size_t longest=0;
        for(const Place& each:List) {
            const size_t size=std::char_traits<char>::length(each.stem);
            if(size>longest && key.compare(0,size,each.stem)==0) { best=&each; longest=size; }
        }
        return *best;
    }
    static const char* NameOf(SpeechKind kind)
    {
        static constexpr const char* Names[]={"street","chat","cheer","help","task","story","count","asked"};
        return kind<SpeechKind::Number?Names[int(kind)]:"";
    }

    // Seconds: the silence a line needs before it, the time since the last one of its sort, how long
    // before the same line may come back, and the longest it may wait to be said.
    struct Manner { double calm, apart, rest, wait; bool ever; };
    static const Manner& MannerOf(SpeechKind kind,int amount)
    {
        static constexpr double Once=1.e9;
        static constexpr Manner Rules[2][int(SpeechKind::Number)]={
            {{0.,0.,0.,0.,false},{0.,0.,0.,0.,false},{90.,240.,900.,2.,true},{12.,60.,Once,4.,true},{1.5,0.,45.,16.,true},{.55,0.,0.,30.,true},{0.,0.,0.,1.,true},{0.,0.,0.,2.,true}},
            {{60.,180.,Once,.6,true},{25.,60.,900.,2.,true},{15.,60.,600.,2.,true},{6.,25.,600.,6.,true},{1.,0.,20.,16.,true},{.55,0.,0.,30.,true},{0.,0.,0.,1.,true},{0.,0.,0.,2.,true}}};
        return Rules[amount>=More?1:0][int(kind)];
    }

    int Add(const std::string& key,double seconds)
    {
        const Place& place=PlaceOf(key);
        Line line; line.key=key; line.kind=place.kind; line.topic=place.topic; line.rest=place.rest; line.length=seconds;
        lines.push_back(line);
        return int(lines.size())-1;
    }

    // May this line be said, now or within `patience` seconds? `again` is how long ago the same line
    // has to be. With `again` 0 somebody is saying it to him, with the words on the screen: that is story.
    // `idle` talk never waits for another line.
    bool Want(int index,double again,double patience,bool idle=false)
    {
        Line& line=lines[size_t(index)];
        const bool scene=again<=0.;
        if((line.kind==SpeechKind::Story && line.topic!=SpeechTopic::Film) || (line.kind==SpeechKind::Task && line.topic==SpeechTopic::Call)) latest=index;
        if(amount==Off) return false;
        // Quiet keeps the last three numbers and liftoff. The on-screen clock
        // always runs for the full count, including on an automatic launch.
        if(amount==Quiet && line.kind==SpeechKind::Count &&
           (line.key.size()!=7 || line.key.back()>'3')) return false;
        const SpeechKind kind=scene && line.rest<=0.?std::max(line.kind,SpeechKind::Story):line.kind;
        const Manner& manner=MannerOf(kind,amount);
        if(!manner.ever || Pending(index) || (idle && (now.index>=0 || !waiting.empty()))) return false;
        if(clock-line.heard<(kind>=SpeechKind::Story?again:std::max(again,line.rest>0.?line.rest:manner.rest))) return false;
        // When would it be its turn? What is being said ends by itself, or makes way.
        const bool cut=now.index>=0 && Yields(kind,line.topic);
        double ready=now.index<0?ended:clock+(cut || now.cut?Fade:std::max(0.,lines[size_t(now.index)].length-now.age));
        for(const Turn& turn:waiting) if(turn.kind>=kind) ready=std::max(clock,ready+MannerOf(turn.kind,amount).calm)+lines[size_t(turn.index)].length;
        patience=std::min(patience,manner.wait);
        double start=std::max(ready+manner.calm,last[int(kind)]+manner.apart);
        if(kind<=SpeechKind::Help) start=std::max(start,settled);
        if(kind<SpeechKind::Story && start>clock+patience) return false;
        if(cut) now.cut=true;
        Turn turn; turn.index=index; turn.kind=kind; turn.scene=scene; turn.until=clock+patience; turn.before=line.heard;
        const auto behind=std::find_if(waiting.begin(),waiting.end(),[&](const Turn& each) { return each.kind<kind; });
        waiting.insert(behind,turn);
        line.heard=clock;         // at once, so that the same thing is not asked for every frame
        return true;
    }
    // He asked to hear it: whatever is going on stops, and it is said.
    bool Ask(int index)
    {
        if(amount==Off) return false;
        for(const Turn& turn:waiting) lines[size_t(turn.index)].heard=turn.before;
        waiting.clear();
        if(now.index>=0) now.cut=true;
        Turn turn; turn.index=index; turn.kind=SpeechKind::Asked; turn.scene=true; turn.until=clock+2.; turn.before=lines[size_t(index)].heard;
        waiting.push_back(turn);
        lines[size_t(index)].heard=clock;
        return true;
    }

    // A moment later. Gives the line that begins now, or -1.
    int Step(double dt)
    {
        clock+=dt;
        if(now.index>=0) { now.age+=dt; talked+=dt; if(now.cut) now.fading+=dt; return -1; }
        for(size_t i=waiting.size();i-->0;) if(waiting[i].until+.12<clock) Forget(i);
        if(waiting.empty()) return -1;
        const Turn next=waiting.front();
        const Manner& manner=MannerOf(next.kind,amount);
        if(clock<ended+manner.calm-1.e-6 || clock<last[int(next.kind)]+manner.apart-1.e-6) return -1;
        waiting.erase(waiting.begin());
        calm=clock-ended;
        now=next; now.age=now.fading=0.; now.cut=false;
        lines[size_t(next.index)].heard=last[int(next.kind)]=clock;
        said++;
        return next.index;
    }
    // The line has ended, by itself or because it was cut short.
    void Over()
    {
        if(now.index<0) return;
        // Hardly begun and cut off already: it may come back when it matters.
        Line& line=lines[size_t(now.index)];
        if(now.cut && now.age<line.length*.4) line.heard=now.before;
        now=Turn(); ended=clock;
    }
    bool Cut() const { return now.index>=0 && now.cut; }
    // Nobody is listening, for instance because there is no sound card. The line ends all the same.
    bool Lost() const { return now.index>=0 && (now.age>lines[size_t(now.index)].length+3. || now.fading>.5); }

    // What this was about is over.
    void Moot(SpeechTopic topic)
    {
        for(size_t i=waiting.size();i-->0;) if(lines[size_t(waiting[i].index)].topic==topic && waiting[i].kind!=SpeechKind::Asked) Forget(i);
        if(now.index>=0 && lines[size_t(now.index)].topic==topic && now.kind!=SpeechKind::Asked) now.cut=true;
    }
    // He just came back to the game: let him look around first.
    void Settle(double seconds) { settled=std::max(settled,clock+seconds); }

    void SetAmount(int wanted)
    {
        wanted=std::clamp(wanted,int(Off),int(More));
        if(wanted==amount) return;
        const bool silent=amount==Off;
        amount=wanted;
        // Back on: the silence starts counting here, and nothing from before is said after all.
        if(silent) { ended=clock; return; }
        for(size_t i=waiting.size();i-->0;) if(amount==Off || !MannerOf(waiting[i].kind,amount).ever) Forget(i);
        if(now.index>=0 && (amount==Off || !MannerOf(now.kind,amount).ever)) now.cut=true;
    }
    int AmountNow() const { return amount; }

    bool Speaking() const { return now.index>=0; }
    SpeechKind SpeakingKind() const { return now.kind; }
    // Somebody is talking to him, with the words on the screen, or is about to.
    bool Scene() const
    {
        if(now.index>=0 && now.scene && !now.cut) return true;
        for(const Turn& turn:waiting) if(turn.scene) return true;
        return false;
    }
    double Silence() const { return now.index>=0?0.:clock-ended; }
    double CalmBefore() const { return calm; }             // the silence before the line that is said now
    size_t Waiting() const { return waiting.size(); }
    int Latest() const { return latest; }                  // the last thing he was asked to do

private:
    static constexpr double Fade=.06;
    struct Turn { int index=-1; SpeechKind kind=SpeechKind::Chat; bool scene=false, cut=false; double until=0., before=Never, age=0., fading=0.; };
    Turn now;
    std::vector<Turn> waiting;           // the most important first
    double ended=-99., settled=0., calm=0.;
    double last[int(SpeechKind::Number)]={Never,Never,Never,Never,Never,Never,Never,Never};
    int amount=Quiet, latest=-1;

    bool Pending(int index) const
    {
        if(now.index==index && !now.cut) return true;
        for(const Turn& turn:waiting) if(turn.index==index) return true;
        return false;
    }
    // Does she stop in the middle of a line for this one?
    bool Yields(SpeechKind kind,SpeechTopic topic) const
    {
        const SpeechTopic about=lines[size_t(now.index)].topic;
        if(about==SpeechTopic::Film && topic!=SpeechTopic::Film) return kind==SpeechKind::Story || topic==SpeechTopic::Menu;   // he skipped the rest of it
        if(kind==SpeechKind::Story || kind==SpeechKind::Count) return now.kind<SpeechKind::Task;
        return kind==SpeechKind::Task && now.kind<SpeechKind::Help;
    }
    void Forget(size_t at)
    {
        lines[size_t(waiting[at].index)].heard=waiting[at].before;
        waiting.erase(waiting.begin()+std::ptrdiff_t(at));
    }
};
}

#ifndef WESTHAVEN_PLAIN
#include "IslandKlank.h"
// The guide who talks to him and the music underneath. Both come from Art/Sounds:
// vo_<key>.wav is a spoken line (mono), mu_<name>.wav a piece of music (stereo), all
// 16 bit. A file that is not there is simply never heard. What is said and when is decided here, by the rules;
// the mixer (IslandKlank.h) plays it and tells when a line is over.
struct FIslandVoice
{
    struct FClip { TArray<int16> Wave; int Channels=1; int Frames=0; int Line=-1; float Rate=24000.f; };
    TMap<FName,FClip> Lines, Tracks;
    int Loaded=0;
    void Load(const FString& Folder);
    // The spoken lines in the other language (Art/Sounds/en), or back: read at the first change, kept after that. A line that is not there stays Dutch.
    void Taal(bool bEnglish);
    bool Has(FName Key) const { return Lines.Contains(Key); }
    bool Knows(FName Track) const { return Tracks.Contains(Track); }

    // How much she talks: 0 not at all, 1 only what matters, 2 more guidance. It works at once, also
    // in the middle of a word. The music does not change with it.
    void SetMode(int32 Amount) { Rules.SetAmount(Amount); }
    int32 Mode() const { return Rules.AmountNow(); }

    // Asks for a line. SpeechRules decides whether it is said, by what the line is and how quiet it
    // has been. It is dropped when its turn does not come within `Patience` seconds, and is not
    // repeated within `Again` seconds (or longer, if the rules say so). `Again` 0 is for somebody
    // who says it to him, with the words on the screen. Small talk never waits for another line.
    bool Say(FName Key,double Again=60.,double Patience=5.,bool SmallTalk=false);
    // Explanations are said once in a session.
    bool Once(FName Key,double Patience=14.) { return Say(Key,1.e9,Patience); }
    // He pressed a button to hear this: said right now, whatever was going on. Not when she is off.
    bool Ask(FName Key);
    // The same for the last thing he was asked to do: the story, a job or an emergency call.
    bool Repeat() { return Ask(Latest()); }
    FName Latest() const;
    bool Said(FName Key) const;
    // A friend, the story or the film is speaking, or will in a moment: the words stay on the screen.
    bool Talking() const { return Rules.Scene(); }
    // Seconds since the last line ended. Zero while one is being said.
    double Silence() const { return Rules.Silence(); }
    // What these lines are about is over: they stop, and the ones that wait are forgotten.
    void Moot(island::SpeechTopic Topic) { Rules.Moot(Topic); }
    // No chat, cheers or tips for a moment.
    void Settle(double Seconds) { Rules.Settle(Seconds); }

    // What Narrate() remembers, to see whether he needs help at all.
    struct FNeed
    {
        double Seated=0.;      // in this ride
        double Swum=0., Desk=0., Cab=0.;
        uint32 Able=0;         // sorts of ride he has shown he can move, one bit each
        bool bTold=false;      // this ride has had its line
        bool bDived=false, bMap=false, bShop=false;    // he found these by himself
        bool bTipped=false;    // one idea each time he stands still
        bool bMenu=false;
    } Need;

    // The music for what he is doing. Changing it fades the old piece into the new one,
    // and a piece picks up where it was left.
    void Music(FName Track);
    // A second piece that belongs to a place and is heard near it, like the fair organ.
    void Organ(FName Track,double Gain);
    int Volume=2;             // of the music: 0 off, 1 soft, 2 normal
    void Tick(double Dt);
    double Loudness() const { return bMute?0.:Volume>=2?.28:Volume==1?.12:0.; }      // of the music in the mix
    klank::Mixer* Mixer=nullptr;
    bool bMute=false;         // a film has music of its own: nothing is said and nothing plays
    // Which piece of music is on, and how many seconds of it have passed: a firework show falls on its beat.
    bool Playing(FName& Track,double& Seconds) const;
private:
    FString Bron; TMap<FName,FClip> Ander; bool bAnders=false, bGelezen=false;      // the lines of the language that is not on
    island::SpeechRules Rules;
    const FClip* Speaking=nullptr;
    uint32 Tag=0;             // the number of the line in the mixer
    double Left_=0.;          // seconds until it must be over, also when no sound card answers
    bool bStopped=false;      // the mixer knows that it is cut short
    void Finish() { Speaking=nullptr; Rules.Over(); }
    struct FDeck { FName Name; const FClip* Clip=nullptr; bool bTold=true; double Aim=0., From=0.; };
    FDeck Decks[2], Place;
    int Live=0;
    double PlaceTold=0., Nag=0.;
    TMap<FName,double> Left;  // where each piece of music was left, in seconds
    void Tell(int Deck);
};
#endif
