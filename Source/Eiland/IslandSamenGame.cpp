// Playing together, the game's end of the line: a socket that is asked once a picture and never waited for, and what he tells
// about himself: his figure and his ride exactly as they were just drawn. Without a server this calls over the home network now
// and then, 160 bytes, and that is all it does. Nothing in here can stop the game or put an error on the screen.
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"
#include "Async/Async.h"
#include "Components/SceneComponent.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "IslandHero.inl"

using namespace island;

namespace samengame
{
// The last address of every home network that this PC has a place in: there everybody hears it.
TArray<uint32> Networks()
{
    TArray<uint32> All;
    TArray<TSharedPtr<FInternetAddr>> Mine;
    if(auto* Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM); Sockets && Sockets->GetLocalAdapterAddresses(Mine))
        for(const auto& Each:Mine) if(Each.IsValid() && Each->GetProtocolType()==FNetworkProtocolTypes::IPv4) {
            uint32 Ip=0; Each->GetIp(Ip);
            if(samen::HomeNetwork(Ip) && (Ip>>24)!=127u) All.AddUnique(Ip|255u);
        }
    return All;
}
uint32 AddressOf(const FString& Text)
{
    TArray<FString> Parts; Text.TrimStartAndEnd().ParseIntoArray(Parts,TEXT("."));
    if(Parts.Num()!=4) return 0;
    uint32 Ip=0;
    for(const FString& Each:Parts) { const int N=FCString::Atoi(*Each); if(!Each.IsNumeric() || N<0 || N>255) return 0; Ip=Ip<<8|uint32(N); }
    return samen::HomeNetwork(Ip)?Ip:0;
}
// Two games that differ in what there is on the island do not belong together.
uint32 IslandStamp()
{
    uint32 H=2166136261u;
    const auto Mix=[&H](const char* Text) { for(;*Text;++Text) H=(H^uint8(*Text))*16777619u; H=(H^10u)*16777619u; };
    for(int i=0;i<ModelCount();i++) Mix(ModelAt(i).id);
    for(int N:{int(Toy::Count),int(build::Part::Count),int(IslandHero::EClip::Count),int(IslandHero::EOutfit::Count),int(IslandHero::EHat::Count)}) H=(H^uint32(N))*16777619u;
    // And the land itself: a game with another island under it has roads and houses elsewhere.
    for(int i=0;i<24;i++) H=(H^uint32(int(std::lround(Terrain(-2900.+i*250.,900.*std::sin(i*1.7))*.5))))*16777619u;
    return H?H:1u;
}
}
using namespace samengame;

FSamen::~FSamen()
{
    Link.Leave();
    if(Socket) { Socket->Close(); if(auto* Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) Sockets->DestroySocket(Socket); }
}

double FSamen::Now() const { return bFilm?Clock:FPlatformTime::Seconds()-Born; }

void FSamen::Open()
{
    auto* Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if(!Sockets) return;
    Socket=Sockets->CreateSocket(NAME_DGram,TEXT("Samen"),FNetworkProtocolTypes::IPv4);
    if(!Socket) { UE_LOG(LogTemp,Warning,TEXT("SAMEN_NET no socket: %d"),int(Sockets->GetLastErrorCode())); return; }
    // It is given no place of its own: the first word it sends finds it one. So it listens to nobody who was not spoken to.
    Socket->SetNonBlocking(true); Socket->SetBroadcast(true);
    int32 Got=0; Socket->SetReceiveBufferSize(262144,Got);
    Link.send=[this](const samen::Where& To,const uint8_t* Data,int Size) { Call(To,Data,Size); };
}

void FSamen::Call(const samen::Where& To,const uint8* Data,int Size)
{
    auto* Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if(!Socket || !Sockets) return;
    const auto Send=[&](uint32 Ip) {
        auto Address=Sockets->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
        Address->SetIp(Ip); Address->SetPort(To.port);
        int32 Sent=0; if(Socket->SendTo(Data,Size,Sent,*Address)) Went[0]++; else { Went[1]++; NetError=int(Sockets->GetLastErrorCode()); }
    };
    if(To.ip==samen::AllOfThem) { Send(To.ip); for(uint32 Ip:Nets) Send(Ip); }
    else if(samen::HomeNetwork(To.ip)) Send(To.ip);
}

void FSamen::Fetch()
{
    if(bFilm) { Deliver(); return; }
    auto* Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if(!Socket || !Sockets) return;
    uint8 Box[samen::Room+8];
    auto From=Sockets->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
    // One that is no good does not stand in the way of the next, but never does it take longer than this.
    for(int i=0,Bad=0,None=0;i<256 && Bad<16;i++) {
        int32 Size=0;
        if(!Socket->RecvFrom(Box,sizeof(Box),Size,*From)) { ++Bad; continue; }
        if(Size<=0) { if(++None>3) break; continue; }      // nothing there, or a packet with nothing in it: the engine does not tell which
        Went[2]++;
        uint32 Ip=0; From->GetIp(Ip);
        Link.Hear({Ip,uint16(From->GetPort())},Box,Size,Now());
    }
}

// ---------------------------------------------------------------- the friends of the film tests
void FSamen::Post(int To,const samen::Where& From,const uint8* Data,int Size)
{
    if(Dice.FRand()<Lost) return;
    Mail.Add({Clock+Late+Dice.FRand()*Shake,To,From,TArray<uint8>(Data,Size)});
}
void FSamen::Deliver()
{
    for(int i=0;i<Mail.Num();) {
        if(Mail[i].When>Clock) { ++i; continue; }
        const FMail One=MoveTemp(Mail[i]); Mail.RemoveAt(i);
        if(One.To<0) Hub->Hear(One.From,One.Bytes.GetData(),One.Bytes.Num(),Clock);
        else if(One.To==0) Link.Hear(One.From,One.Bytes.GetData(),One.Bytes.Num(),Clock);
        else if(Bots.IsValidIndex(One.To-1)) Bots[One.To-1]->Link.Hear(One.From,One.Bytes.GetData(),One.Bytes.Num(),Clock);
    }
}

// `Count` friends who do what he does, each a little later and beside him (metres along the world), over a line that is as bad as asked.
void AIslandPilot::SamenFilm(int Count,double X,double Y,double Behind,double Late,double Shake,double Lost)
{
    SamenChestAway(); Samen.Reset();
    if(Count<0) { Game.words.Alone(); return; }      // else the clock of the friends of the last film stands still, and with it everything that goes by it
    constexpr uint32 Home=0x7f000001u;
    Samen=MakeShared<FSamen>(11u);
    FSamen& S=*Samen;
    S.bFilm=true; S.Late=Late; S.Shake=Shake; S.Lost=Lost; S.Link.stamp=IslandStamp();
    S.Hub=MakeUnique<samen::Hub>(5u);
    S.Hub->send=[&S](const samen::Where& To,const uint8_t* Data,int Size) { S.Post(int(To.port)-1000,{Home,samen::Port},Data,Size); };
    S.Link.send=[&S](const samen::Where&,const uint8_t* Data,int Size) { S.Post(-1,{Home,1000},Data,Size); };
    const samen::Sky Heaven{Game.weather.hour,uint8(Game.weather.now),Game.weather.winter,0};
    S.Link.seek=.5; S.Link.Join(Heaven);
    for(int i=0;i<FMath::Min(Count,samen::Most-1);i++) {
        auto& B=*S.Bots.Add_GetRef(MakeUnique<FSamen::FBot>(uint32(100+i)));
        B.Slot=i+1; B.Behind=Behind*(1.+.35*(i/2)); B.Off=FVector(X,Y,0.)*(i%2?-1.:1.)*(1+i/2);
        B.Link.stamp=S.Link.stamp; B.Link.seek=.5;
        B.Link.send=[&S,i](const samen::Where&,const uint8_t* Data,int Size) { S.Post(-1,{Home,uint16(1001+i)},Data,Size); };
        samen::Face& F=B.Link.face; F.head=uint8(1+i*2); F.outfit=uint8(1+i); F.hat=uint8(i%3==0?1+i:0); F.hair=uint8(i); F.skin=uint8(i%4); F.top=uint8(2+i);
        B.Link.Join(Heaven);
    }
}

// The same for a photograph: samen=3 (0: a server, and nobody there yet), samenbuiten=1 he himself has not pressed the button, samenbord=1 the screen with all of them.
void AIslandPilot::SamenStill(TFunctionRef<double(const TCHAR*,double)> Tune)
{
    bank::Pretend(int(Tune(TEXT("knoppen"),0.)));                 // knoppen=3 with pad=1: as with a controller of the PlayStation 5 (2: of the 4; 13: and Steam runs beside it)
    SamenFilm(int(Tune(TEXT("samen"),-1.)),Tune(TEXT("samenx"),0.),Tune(TEXT("sameny"),3.),.3,.02,.01,0.);
    bSamen=Samen && Tune(TEXT("samenbord"),0.)>0.;
    if(!Samen) return;
    // samenboek=1 (or 2: the second leaf): the picture book, partly filled.
    if(const int Leaf=int(Tune(TEXT("samenboek"),0.)); Leaf>0) {
        bSamen=Samen->Book.bOpen=true; Samen->Book.Leaf=FMath::Clamp(Leaf,1,int(Gedaan::Leaves))-1; SamenDeeds=Gedaan();
        samen::Face One; One.head=3; One.outfit=2; One.hair=1; One.hat=1; One.tall=56; for(int i=0;i<Gedaan::Many;i++) if(i%5!=3 && i%7!=6) SamenDeeds.Did(i,One);
    }
    // samenmuur=9: so many stickers on the board in his trophy room.
    if(const int Up=int(Tune(TEXT("samenmuur"),0.)); Up>0) {
        SamenDeeds=Gedaan(); samen::Face One; One.head=3; One.outfit=2; One.hair=1; One.hat=1; One.tall=56;
        for(int i=0;i<FMath::Min(Up,int(Gedaan::Many));i++) SamenDeeds.Did((i*7)%Gedaan::Many,One);
    }
    const Pose& P=Game.Player();
    Samen->Heading=P.yaw; Samen->Began=FVector(P.x,P.y,P.z); Samen->Pick=1;
    for(const TCHAR* Key:{TEXT("samenx"),TEXT("sameny"),TEXT("samenrijd"),TEXT("samenvaart"),TEXT("samenweg1"),TEXT("samenroep"),TEXT("samenrace"),TEXT("samenspel"),TEXT("samenpaar"),TEXT("samenplak"),TEXT("samengast"),TEXT("samentot"),TEXT("samenmee")}) if(const double Set=Tune(Key,-1.e9); Set>-1.e8) Samen->Wish.Add(Key,Set);
    if(Tune(TEXT("samenbuiten"),0.)>0.) Samen->Link.Leave();
}

// ---------------------------------------------------------------- once a picture
void AIslandPilot::SamenHear(double Dt)
{
    if(!Samen) {
        if(bTest) return;
        Samen=MakeShared<FSamen>(uint32(FPlatformTime::Cycles64()*2654435769u)|1u);
        FSamen& S=*Samen;
        S.Born=FPlatformTime::Seconds()-1.; S.Clock=1.; S.Link.stamp=IslandStamp();
        // Where the server is, for a network that does not carry a call to everybody: one address in Saved/Samen.txt.
        FString Where;
        if(!FParse::Value(FCommandLine::Get(),TEXT("Samen="),Where)) FFileHelper::LoadFileToString(Where,*(FPaths::ProjectSavedDir()/TEXT("Samen.txt")));
        if(const uint32 Ip=AddressOf(Where)) S.Link.fixed={Ip,samen::Port};
        S.Open();
        UE_LOG(LogTemp,Display,TEXT("SAMEN_ISLAND %u, %s"),S.Link.stamp,ANSI_TO_TCHAR(samen::Mark()));
        if(FParse::Param(FCommandLine::Get(),TEXT("SamenIn"))) S.Link.Join({Game.weather.hour,uint8(Game.weather.now),Game.weather.winter,0});
    }
    FSamen& S=*Samen;
    S.Clock+=Dt;
    if(!S.bFilm) {
        const double Off=S.Now()-S.Clock;
        S.Clock=FMath::Abs(Off)>.25?S.Now():S.Clock+Off*FMath::Min(1.,Dt*1.5);
        // Which networks there are: that takes Windows a few milliseconds, so it is asked beside the game, and again now and then.
        if(S.Looking.IsValid()) { if(S.Looking.IsReady()) { S.Nets=S.Looking.Get(); S.Looking=TFuture<TArray<uint32>>(); } }
        else if(S.Clock>S.NextNets && !S.Link.In()) { S.NextNets=S.Clock+60.; S.Looking=Async(EAsyncExecution::ThreadPool,[] { return Networks(); }); }
    }
    S.Fetch();
    // A server that was built from older or newer sources: they would play each on his own island and nobody would know why.
    if(static bool bSaid=false; !bSaid && !S.bFilm && (S.Link.found.trouble==samen::Link::Trouble::OldServer || S.Link.found.trouble==samen::Link::Trouble::OldGame)) {
        bSaid=true; UE_LOG(LogTemp,Error,TEXT("SAMEN_VERSION NOT GOOD: the server is %s than this game, which speaks packets %d: build Tools/samen from the same sources"),S.Link.found.trouble==samen::Link::Trouble::OldServer?TEXT("older"):TEXT("newer"),int(samen::Version));
    }
    // Once, after ten seconds in which nobody answered: what the line did. No addresses, no names.
    if(!S.bFilm && !S.bToldNet && S.Clock>11. && !S.Link.In()) { S.bToldNet=true; UE_LOG(LogTemp,Display,TEXT("SAMEN_NET sent %d, not sent %d (%d), heard %d, thrown away %d, a server %s"),S.Went[0],S.Went[1],S.NetError,S.Went[2],int(S.Link.dropped),S.Link.found.here?TEXT("is there"):TEXT("is not there")); }
    if(S.Hub) S.Hub->Tick(S.Clock);
    const double Moment=S.Link.Clock(S.Clock);
    for(int i=0;i<samen::Most;i++) {
        auto& F=S.Link.friends[size_t(i)]; auto& B=S.Buddies[i];
        if(F.here!=B.bHere) {
            B.bHere=F.here;
            if(F.here) { B.Since=0.; B.Gone=9.; B.bKnown=false; }
            else B.Gone=0.;
        }
        if(!F.here) { B.Gone+=Dt; continue; }
        B.Since+=Dt; B.Face=F.face;
        const bool Knew=B.bKnown;
        B.bKnown=F.track.Step(Moment,Dt,B.Now);
        B.bLeapt=B.bKnown && (!Knew || F.track.Leapt());
        // The cruise ship at sea: he may be aboard, and so may I.
        B.Raw=B.Now; auto& N=B.Now; B.bDeck=B.bKnown && N.deck && bVaart; B.Real=AanM(FVector(N.x,N.y,N.z),B.bDeck);
        if(bVaart && B.bKnown && B.bDeck!=Game.aboard) {
            const FTransform He(FQuat(N.q.x,N.q.y,N.q.z,N.q.w),FVector(N.x,N.y,N.z)*100.), Is=B.bDeck?He*Vaart:He.GetRelativeTransform(Vaart); const FQuat Q=Is.GetRotation(); const FVector At=Is.GetLocation()*.01;
            const FVector V=B.bDeck?Vaart.TransformVectorNoScale(FVector(N.vx,N.vy,N.vz)):Vaart.InverseTransformVectorNoScale(FVector(N.vx,N.vy,N.vz));
            N.x=At.X; N.y=At.Y; N.z=At.Z; N.q={Q.X,Q.Y,Q.Z,Q.W}; N.vx=V.X; N.vy=V.Y; N.vz=V.Z;
        }
    }
    SamenNews(Dt); SamenWords(Dt); SamenPoints(Dt);
    S.Link.news.clear();
    SamenRomp(Dt);
    SamenStory(Dt);
    SamenHands(Dt); SamenChest(Dt); SamenBeams(Dt); SamenBook(Dt); SamenWall(Dt);
    SamenWheel(Dt);
    SamenBank(Dt);
}

void AIslandPilot::SamenSend(double Dt)
{
    if(!Samen) return;
    FSamen& S=*Samen;
    samen::State& M=S.Mine;
    const Look& L=Saga.look;
    samen::Face& F=S.Link.face;
    F.head=uint8(L.head); F.outfit=uint8(L.outfit); F.hat=uint8(L.hat); F.skin=uint8(L.skin); F.hair=uint8(L.hair); F.top=uint8(L.top); F.lower=uint8(L.lower); F.shoes=uint8(L.shoes); F.hatTint=uint8(L.hatTint);
    F.breed=uint8(Game.pet.breed); F.collar=uint8(Game.pet.collar); F.tall=L.grown?56:0;
    S.Link.seek=S.Link.In()?0.:bTitle || bHelp?1.:5.;
    using samen::Flag;
    if((InMenu() || LaunchCam>=0.) && S.bMine) {
        // He looks at a menu: the others see him wait.
        M.vx=M.vy=M.vz=0.; M.flags|=Flag::Menu; M.gas=0.; M.dog.speed=0.;
        if(M.mode==samen::Mode::Foot && M.clip>=uint8(IslandHero::EClip::Walk) && M.clip<=uint8(IslandHero::EClip::Sprint)) M.clip=uint8(IslandHero::EClip::Idle);
    } else if(!InMenu() && Dt>0. && LastRide==Game.active) {
        const Pose& P=Game.Player();
        const auto& One=Cast2.Hero;
        const bool bFoot=Game.active==Foot;
        // His figure looks along +Y, the game along +X.
        const FTransform Face(FRotator(0.,-90.,0.));
        FTransform Place;
        M.flags=0; M.mode=bFoot?samen::Mode::Foot:samen::Mode::Ride; M.sits=0; M.wear=0; M.deck=bFoot && bVaart && Game.aboard;
        if(bFoot) {
            if(One.bSeen) { Place=Face.Inverse()*One.Was; if(M.deck) Place=Place.GetRelativeTransform(Vaart); }      // he is drawn where she sails now
            else Place=FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.),WorldPoint(P));
            // In the train they see him in his seat (IslandRailSamen.cpp). In the big wheel: that moves on his own island only. Then they see just his face over the place.
            if((!One.bSeen && !Game.space.Hidden() && Game.rail.aboard<0) || Game.fair.Busy()) M.flags|=Flag::Hides;
        } else {
            const FRig* Own=RigOf(Game.active);
            Place=(Own && Own->Root?Own->Root:Rides[Game.active])->GetComponentTransform();
            M.model=uint8(Game.model[Game.active]); M.paint=uint32(Game.paint[Game.active])&0xffffffu; M.form=uint8(Game.KindOf(Game.active));
            M.wear=uint8(Game.crash.fuse>0. && Game.crash.fused==Game.active?31:FMath::Clamp(FMath::RoundToInt(Game.crash.Wear()*30.),0,30));      // his friends see it smoke and burn as well
            M.steer=Game.motion.steering; M.gas=Game.motion.throttle; M.revs=Game.motion.revs;
            if(One.bSeen) {
                const FTransform In=Face.Inverse()*One.Was.GetRelativeTransform(Place);
                const FVector Seat=In.GetLocation()*.01;
                const bool Stands=HeroClip()==int(IslandHero::EClip::Idle), Wheel=HeroClip()==int(IslandHero::EClip::Drive);
                M.sits=uint8(1|(Wheel?2:0)|(Stands?4:0)); M.sx=Seat.X; M.sy=Seat.Y; M.sz=Seat.Z; M.back=FMath::DegreesToRadians(In.Rotator().Pitch);
            }
        }
        if(Game.company.Busy()) { M.mode=samen::Mode::Guest; M.host=uint8(Game.company.host); M.seat=uint8(Game.company.seat); M.flags&=uint16(~Flag::Hides); }
        const FQuat Q=Place.GetRotation(); M.q={Q.X,Q.Y,Q.Z,Q.W};
        const FVector At=Place.GetLocation()*.01, Went=At-S.At;
        // Another ride, or another place: nothing glides from the one to the other.
        const int Key=int(M.mode)*100000+int(Game.active)*300+int(M.model);
        const bool Leaps=Key!=S.Key || Went.Size()>.6+260.*Dt;
        if(Leaps) M.jump=uint8((M.jump+1)&15);
        const FVector V=Leaps?FVector(FMath::Cos(P.yaw)*P.speed,FMath::Sin(P.yaw)*P.speed,0.):Went/Dt;
        M.x=At.X; M.y=At.Y; M.z=At.Z; M.vx=V.X; M.vy=V.Y; M.vz=V.Z;
        S.At=At; S.Key=Key; S.bMine=true;
        if(One.Clip) {
            const int Which=HeroClip();
            const auto& K=IslandHero::Clips[Which];
            M.clip=uint8(Which); M.frame=K.Loop && K.Frames>0?FMath::Fmod(FMath::Max(0.,One.At),double(K.Frames)):FMath::Clamp(One.At,0.,double(K.Frames));
        }
        const bool Air=Game.airborne || Game.Aloft() || Game.skydive || Game.chute;
        if(Game.siren) M.flags|=Flag::Siren;
        if(!bFoot && Game.motion.braking>.34) M.flags|=Flag::Brake;
        if(Game.boost>.1) M.flags|=Flag::Turbo;
        if(Air) M.flags|=Flag::Aloft;
        if(Game.Swimming()) M.flags|=Flag::Swims;
        if(Game.Under()>.35) M.flags|=Flag::Under;
        if(Game.toybox.open) M.flags|=Flag::Builds;
        if(Contest.Active()) M.flags|=Flag::Races;
        if(Game.chute) M.flags|=Flag::Hangs;
        if(!bFoot && P.speed<-.4) M.flags|=Flag::Astern;
        M.guise=bFoot?uint8(Game.romp.guise):0;
        samenbrug::Tells(*this,M,P.yaw);
        SamenWalkies(M);
        SamenTells(Dt);
    }
    S.Link.Tick(S.Clock,S.bMine?&S.Mine:nullptr);
    for(auto& Bot:S.Bots) {
        // What he did so long ago, beside him.
        auto& B=*Bot;
        B.Past.PushLast(M);
        while(B.Past.Num()>2 && B.Past.Num()*Dt>B.Behind) B.Past.PopFirst();
        samen::State Echo=B.Past.First();
        if(Echo.mode==samen::Mode::Guest) Echo.mode=samen::Mode::Foot;
        Echo.x+=B.Off.X; Echo.y+=B.Off.Y; Echo.z+=B.Off.Z;
        if(Echo.mode==samen::Mode::Ride) Echo.paint=samen::Colours[B.Slot%samen::Most];
        SamenBot(B.Slot,Echo,Dt);
        B.Link.Tick(S.Clock,&Echo);
        B.Link.news.clear();
    }
}
