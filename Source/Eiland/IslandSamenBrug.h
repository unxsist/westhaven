#pragma once

// Playing together leans on what others make: the view from the second seat and the buttons of whoever rides along (IslandSeatShow.cpp,
// IslandMaatShow.cpp), and figures that really sit, hold on and look at each other (IslandAlive.cpp, IslandGuests.h, IslandDuo.h).
// Each of these asks whether it is there, so that this compiles with and without it. Once everything is in one tree the questions can go.
#include "IslandGame.h"
#include "IslandSamen.h"
#include "IslandSamenHand.h"
#include "IslandSamenWoord.h"
#if __has_include("IslandDuo.h")
#include "IslandDuo.h"
#define SAMEN_DUO 1
#else
#define SAMEN_DUO 0
#endif

// A struct and not a namespace: AIslandPilot has it for a friend. What is private there does not exist for a question that a stranger
// asks, and then all of this would quietly do nothing.
struct samenbrug
{
using State=island::samen::State; using Mode=island::samen::Mode; using Flag=island::samen::Flag;

// What he presses and where he looks, into what is told of him.
template<class T> static void Tells(T& Who,State& M,double Yaw)
{
    M.does=0; M.aim=Yaw; M.lift=0.;
    if constexpr(requires { Who.MaatAsk.bits; }) {
        M.does=uint8_t(Who.MaatAsk.bits); M.aim=Who.MaatAsk.yaw; M.lift=Who.MaatAsk.pitch;
        if(M.does&4u) M.flags|=island::samen::Flag::Work;
    }
    if constexpr(requires(double& A) { Who.SeatLook(A,A); }) Who.SeatLook(M.lookYaw,M.lookPitch);
    else { M.lookYaw=FMath::Clamp(FMath::FindDeltaAngleRadians(Yaw,Who.ViewYaw),-1.2,1.2); M.lookPitch=FMath::Clamp(Who.ViewPitch+.17,-.7,.7); }
}
// He at the wheel hears what the one beside him presses.
template<class T> static void Hears(T& Who,int From,const State& M)
{
    if constexpr(requires { Who.MaatAsk; Who.MaatHeard(From,Who.MaatAsk); }) { auto Ask=Who.MaatAsk; Ask.bits=M.does; Ask.yaw=M.aim; Ask.pitch=M.lift; Who.MaatHeard(From,Ask); }
}
// Water out of the cannon of a fire engine, for everybody to see.
template<class T> static void Sprays(T& Who,int From,int Model,const FTransform& Ride,const FVector& Speed,const State& M)
{
    if constexpr(requires { Who.MaatWater(From,Model,Ride,Speed,M.aim,M.lift); }) Who.MaatWater(From,Model,Ride,Speed,M.aim,M.lift);
}
// The ride of a friend that he himself sits in, just before it is drawn: his own eyes may be in it.
template<class T,class FRig> static void Aboard(T& Who,const FRig& Rig,int Host,int Place,int Model,island::Kind Sort,FTransform& Ride,const State& M,double Dt)
{
    if constexpr(requires { typename T::FSeatTold; }) {
        typename T::FSeatTold Told; Told.Host=Host; Told.Place=Place; Told.Speed=FVector(M.vx,M.vy,M.vz); Told.Steer=M.steer; Told.Gas=M.gas; Told.Revs=M.revs;
        Told.bAloft=(M.flags&island::samen::Flag::Aloft)!=0; Told.bSiren=(M.flags&island::samen::Flag::Siren)!=0;
        Who.SeatAboard(Rig,Model,Sort,Ride,Told,Dt);
    }
}
template<class T> static void Beside(T& Who,int Place,FTransform& Where) { if constexpr(requires { Who.SeatOther(Place,Where); }) Who.SeatOther(Place,Where); }

// Somebody who rides along, with his own place in every ride. False: that is not there yet, or there is no room.
template<class T,class FBody> static bool Sits(T& Who,int Which,FBody& Body,const island::Model& Type,int Place,const FTransform& Ride,int Clip,double Big,const FVector* Looks,double Dt,FTransform& At,bool bDraw,double Rolled=0.)
{
    if constexpr(requires { typename T::FMateDoes; T::GuestAt; }) {
        using FSpot=std::remove_cvref_t<decltype(*std::declval<typename T::FMateDoes>().Guest)>;
        FSpot Seat1; if(!T::GuestOf(Type,Place,Seat1)) return false;
        At=T::GuestAt(Seat1,Ride); At.SetScale3D(FVector(Big));
        typename T::FMateDoes Does; Does.Guest=&Seat1; Does.Clip=Clip; Does.Looks=Looks; Does.Tall=Big; Does.Frame=Body.At; Does.Rolled=Rolled;
        if(bDraw) Who.EnlivenMate(Which,Body,Does,Dt,At);
        return true;
    } else return false;
}
// And whoever steers: his hands really on the wheel or the bars of that model, his feet on what is there, his body giving way as his own does here.
// Front: how far the front wheels are drawn turned, degrees. False: nobody knows where he sits in that one, and then he sits where his own game says.
template<class T,class FBody> static bool Steers(T& Who,int Which,FBody& Body,const island::Model& Type,const FTransform& Ride,int Clip,double Steer,double Front,double Rolled,double Big,const FVector* Looks,double Dt,FTransform& At)
{
    double Saddle[4]={0.,0.,0.,0.}; bool bWheel=false,bStands=false;
    if(Type.shifts || !T::SeatIn(Type,Saddle,bWheel,bStands) || !bWheel) return false;
    At=T::SeatAt(Type.id,Saddle,bStands,Big,Ride);
    typename T::FMateDoes Does; Does.Clip=Clip; Does.Looks=Looks; Does.Tall=At.GetScale3D().X; Does.Frame=Body.At;
    Does.Saddle=Saddle; Does.bStands=bStands; Does.Ride=Type.id; Does.RideBody=Type.body; Does.Steers=Steer; Does.Rolled=Rolled; Does.Front=Front; Does.bFront=Type.wagen!=nullptr;
    Who.EnlivenMate(Which,Body,Does,Dt,At); return true;
}
template<class T> static bool HeroSits(T& Who,const island::Model& Type,int Place,const FTransform& Ride,double Dt)
{
    if constexpr(requires { typename T::FMateDoes; T::GuestAt; }) {
        using FSpot=std::remove_cvref_t<decltype(*std::declval<typename T::FMateDoes>().Guest)>;
        static FSpot Seat1; if(!T::GuestOf(Type,Place,Seat1)) return false;
        Who.GuestHero(Seat1,Ride,Dt,true); return true;
    } else return false;
}
// Somebody on his feet or at the wheel, made alive: his feet on the ground, his eyes on whoever is near.
template<class T,class FBody> static bool Lives(T& Who,int Which,FBody& Body,int Clip,double Frame,double Speed,bool bGround,double Big,const FVector* Looks,double Dt,const FTransform& At,double Fade=.2)
{
    if constexpr(requires { typename T::FMateDoes; }) {
        typename T::FMateDoes Does; Does.Clip=Clip; Does.Frame=Frame; Does.Speed=Speed; Does.bGround=bGround; Does.Looks=Looks; Does.Tall=Big; Does.Fade=Fade;
        Who.EnlivenMate(Which,Body,Does,Dt,At); return true;
    } else return false;
}
// A real picture of the two of them, for the book in his house (thuis).
template<class T> static void Snaps(T& Who,const TCHAR* Why,int With) { if constexpr(requires { Who.AlbumSnap(FName(),0); }) Who.AlbumSnap(FName(Why),With); }

// Two at once: where the friend with whom he does something is drawn, and how. Of himself it tells AnimateHero, that comes after this.
// False: that is not in this tree, and then they stand opposite each other as they are.
static double YawOf(const State& M) { return FMath::Atan2(2.*(M.q.w*M.q.z+M.q.x*M.q.y),1.-2.*(M.q.y*M.q.y+M.q.z*M.q.z)); }
template<class T,class FBody> static bool Together(T& Who,int Which,FBody& Body,const island::Twosome& Two,const State& M,double Big,int Clip,double Frame,double Speed,double Dt,FTransform& Place)
{
#if SAMEN_DUO
    if constexpr(requires { typename T::FMateDoes; Who.DuoHere(); }) {
        using FSpot1=island::duo::Spot; const FSpot1 Here=Who.DuoHere();
        const auto Spot=[](const island::Twosome::Place& P,double Tall) { FSpot1 S; S.x=P.x; S.y=P.y; S.z=P.z; S.yaw=P.yaw; S.tall=Tall; return S; };
        FSpot1 Now; Now.x=M.x; Now.y=M.y; Now.z=M.z; Now.yaw=YawOf(M); Now.tall=Big;
        const bool bBall=Two.what==island::Twosome::Does::Ball;
        // With a ball everybody stands where he stands; it begins again with every throw.
        const double Since=bBall?(Two.throwing?Two.Flown():0.):island::Twosome::Moves(Two.what,Two.Since()); const bool bFirst=bBall?Two.holds:Two.first;
        typename T::FMateDoes Does; FTransform Theirs=Place;
        Who.DuoStep(island::EDuo(int(Two.what)),Since,bFirst,Which,bBall?Here:Spot(Two.me,Here.tall),bBall?Now:Spot(Two.you,Big),Now,Does,Theirs,Two.off);
        Does.Clip=Clip; Does.Frame=Frame; Does.Speed=Speed; Does.Tall=Big;
        Who.EnlivenMate(Which,Body,Does,Dt,Theirs); Place=Theirs;
        return true;
    }
    else
#endif
    { (void)Who; (void)Which; (void)Body; (void)Two; (void)M; (void)Big; (void)Clip; (void)Frame; (void)Speed; (void)Dt; (void)Place; return false; }
}
// He himself does nothing with anybody any more.
template<class T> static void Apart(T& Who) { if constexpr(requires { Who.HeroDuo; }) Who.HeroDuo=std::remove_cvref_t<decltype(Who.HeroDuo)>(); }
// Two friends with each other, as he sees them: where they stand they say themselves.
template<class T,class FBody> static bool Others(T& Who,int Which,FBody& Body,int What,double Since,bool bFirst,const FTransform& Other,double Big,double Dt,const FTransform& Place)
{
#if SAMEN_DUO
    if constexpr(requires { typename T::FMateDoes; Who.DuoHere(); }) {
        typename T::FMateDoes Does; Does.Duo.What=island::EDuo(What); Does.Duo.T=Since; Does.Duo.bFirst=bFirst; Does.Duo.Other=Other; Does.Tall=Big;
        Who.EnlivenMate(Which,Body,Does,Dt,Place); return true;
    }
    else
#endif
    { (void)Who; (void)Which; (void)Body; (void)What; (void)Since; (void)bFirst; (void)Other; (void)Big; (void)Dt; (void)Place; return false; }
}
// Where the ball between them is, in metres.
template<class T> static bool BallAt(T& Who,const island::Twosome& Two,const State& M,double Big,FVector& At)
{
    const island::Pose& P=Who.Game.fleet[island::Foot]; const double Since=Two.throwing?Two.Flown():0.;
#if SAMEN_DUO
    if constexpr(requires { Who.DuoHere(); }) {
        const island::duo::Spot Me=Who.DuoHere(); island::duo::Spot He; He.x=M.x; He.y=M.y; He.z=M.z; He.yaw=YawOf(M); He.tall=Big;
        const island::duo::Dot D=Two.holds?island::duo::BallAt(Since,Me,He):island::duo::BallAt(Since,He,Me); At=FVector(D.x,D.y,D.z); return true;
    }
    else
#endif
    {
    // Out of the hands of the one, over in a bow, into those of the other.
    const FVector Me(P.x+.3*FMath::Cos(P.yaw),P.y+.3*FMath::Sin(P.yaw),P.z+.85); const double Yaw=YawOf(M); const FVector He(M.x+.3*FMath::Cos(Yaw),M.y+.3*FMath::Sin(Yaw),M.z+.85*Big);
    const FVector &A=Two.holds?Me:He, &B=Two.holds?He:Me; const double Far=FVector::Dist(A,B), K=FMath::Clamp((Since-.4)/(.34+.105*FMath::Min(12.,Far)),0.,1.);
    At=FMath::Lerp(A,B,K)+FVector(0.,0.,4.*K*(1.-K)*(.4+Far*.09)); return true;
    }
}

// ---- What the others' things tell each other, over the one line for it (IslandSamenWoord.h). Whoever talks through `Game.words` himself needs nothing here.
struct FPlace { int Who; FVector At; double Yaw; bool bFoot; FVector Berth; };        // Berth: aboard the ship that sails, where he would be at the quay; else the same as At
using Words=island::Words; using Topic=island::Topic; using Bag=island::Bag; using Unbag=island::Unbag;
static Bag& Spot(Bag& B,const FVector& At) { return B.Fix(At.X,.005,3).Fix(At.Y,.005,3).Fix(At.Z,.005,3); }
static FVector Spot(Unbag& U) { const double X=U.Fix(.005,3), Y=U.Fix(.005,3), Z=U.Fix(.005,3); return FVector(X,Y,Z); }

// thuis: who is in the house, what he touches there, and what a friend touches.
template<class T> static void House(T& Who,Words& W,const TArray<FPlace>& All)
{
    if constexpr(requires { Who.HomeOthers.Reset(); Who.HomeTold.Num(); }) {
        Who.HomeOthers.Reset(); using FOther=std::remove_cvref_t<decltype(Who.HomeOthers[0])>;
        for(const FPlace& P:All) { FOther O; O.Who=P.Who; O.At=P.Berth; O.Yaw=P.Yaw; O.bFoot=P.bFoot; Who.HomeOthers.Add(O); }
        for(const auto& Each:Who.HomeTold) { Bag B; B.Four(T::HomeNook(Each.Nook)).Four(Each.Seed); Spot(B,Each.At).Fix(Each.A,.001,4).Fix(Each.B,.001,4).Fix(Each.C,.001,4).Fix(Each.D,.001,4); W.Tell(Topic::Thuis,B.bytes); }
        Who.HomeTold.Reset(); using FTouch=std::remove_cvref_t<decltype(Who.HomeTold[0])>;
        for(Words::Word M;W.Take(Topic::Thuis,M);) {
            Unbag U(M.bytes); FTouch E; const uint32 Nook=U.Four(); E.Seed=U.Four(); E.At=Spot(U); E.A=float(U.Fix(.001,4)); E.B=float(U.Fix(.001,4)); E.C=float(U.Fix(.001,4)); E.D=float(U.Fix(.001,4));
            if(U.End()) { E.Nook=T::HomeNook(Nook); if(!E.Nook.IsNone()) Who.HomeTouched(M.who,E); }
        }
    }
}
// gevel: he rang at a door, and who came out.
template<class T> static void Doors(T& Who,Words& W,const TArray<FPlace>& All)
{
    if constexpr(requires { Who.Gevel.Told.Num(); Who.GevelRing(FVector(),0); }) {
        Who.Gevel.Others.Reset(); for(const FPlace& P:All) Who.Gevel.Others.Add(P.At);
        for(const auto& Each:Who.Gevel.Told) { Bag B; Spot(B,FVector(Each.X,Each.Y,Each.Z)).Two(uint32(FMath::Clamp(FMath::RoundToInt32(Each.W),0,65535))); W.Tell(Topic::Gevel,B.bytes); }
        Who.Gevel.Told.Reset();
        for(Words::Word M;W.Take(Topic::Gevel,M);) { Unbag U(M.bytes); const FVector At=Spot(U); const int What=int(U.Two()); if(U.End()) Who.GevelRing(At,What); }
    }
}
// bruggen: a lever, a rope, the pearl: what one of them pulls moves with all; and where the others are, for the lifts.
template<class T> static void Bridges(T& Who,Words& W,const TArray<FPlace>& All)
{
    if constexpr(requires { Who.Brug.Leven.verteld.size(); Who.Brug.Leven.Raak(0); Who.Brug.Leven.anderen.clear(); }) {
        auto& L=Who.Brug.Leven; L.anderen.clear(); using FOther=std::remove_cvref_t<decltype(L.anderen[0])>;
        for(const FPlace& P:All) if(P.bFoot) { FOther O{}; O.wie=P.Who; O.x=P.At.X; O.y=P.At.Y; O.z=P.At.Z; L.anderen.push_back(O); }
        for(const int Each:L.verteld) { Bag B; B.Byte(uint32(Each)&255u); W.Tell(Topic::Brug,B.bytes); }
        L.verteld.clear();
        for(Words::Word M;W.Take(Topic::Brug,M);) { Unbag U(M.bytes); const int Which=int(U.Byte()); if(U.End()) L.Raak(Which); }
    }
}
// dieren: the animal he rides and the little one that walks behind him.
template<class T> static void Animals(T& Who,Words& W,double& Next)
{
    if constexpr(requires { Who.DierVrienden.Reset(); }) {
        using FOne=std::remove_cvref_t<decltype(Who.DierVrienden[0])>;
        if(W.on && W.clock>=Next) {
            Bag B; for(int Nth=0;Nth<2;Nth++) if(FOne Mine;Who.DierVerteld(Nth,Mine)) Spot(B.Byte(uint32(Nth)<<7|uint32(Mine.Soort&127)).Four(Mine.Vlag),Mine.At).Fix(FMath::UnwindRadians(Mine.Yaw),.0002,2).Fix(Mine.Speed,.01,2).Fix(Mine.Pitch,.001,2).Fix(Mine.Size,.001,2);
            if(!B.bytes.empty()) { W.Show(Topic::Dier,B.bytes); Next=W.clock+.066; }
        }
        Who.DierVrienden.Reset();
        const auto Read=[](const std::string& From,int Friend,FOne (&Is)[2]) { bool bHas[2]={}; Unbag U(From); int Here=0;
            while(U.ok && U.at<From.size()) { const uint32 Sort=U.Byte(); const int Nth=int(Sort>>7); FOne& O=Is[Nth]; O.Who=Friend; O.Soort=int(Sort&127); O.Vlag=U.Four(); O.At=Spot(U); O.Yaw=U.Fix(.0002,2); O.Speed=U.Fix(.01,2); O.Pitch=U.Fix(.001,2); O.Size=U.Fix(.001,2); if(U.ok) { bHas[Nth]=true; Here|=1<<Nth; } }
            return Here; };
        for(int i=0;i<Words::Friends;i++) {
            const Words::Shown *A=nullptr,*B=nullptr; double K=0.; if(!W.Two(Topic::Dier,i,A,B,K,.13) || W.clock-B->at>1.5) continue;
            FOne Old[2],Now[2]; const int Had=Read(A->bytes,i,Old), Has=Read(B->bytes,i,Now);
            for(int Nth=0;Nth<2;Nth++) if(Has>>Nth&1) {
                FOne O=Now[Nth];
                if((Had>>Nth&1) && Old[Nth].Soort==O.Soort && FVector::Dist(Old[Nth].At,O.At)<20.) { O.At=FMath::Lerp(Old[Nth].At,O.At,K); O.Yaw=Old[Nth].Yaw+FMath::FindDeltaAngleRadians(Old[Nth].Yaw,O.Yaw)*K; O.Speed=FMath::Lerp(Old[Nth].Speed,O.Speed,K); O.Pitch=FMath::Lerp(Old[Nth].Pitch,O.Pitch,K); O.Size=FMath::Lerp(Old[Nth].Size,O.Size,K); }
                O.Age=W.clock-B->at; Who.DierVrienden.Add(O);
            }
        }
    }
}
// spoor: a friend in a carriage or on the footplate of a train.
template<class T> static bool OnTrain(T& Who,int Friend,FTransform& Seat,bool& bStands,bool& bDrives) { if constexpr(requires { Who.RailVriend(Friend,Seat,bStands,bDrives); }) return Who.RailVriend(Friend,Seat,bStands,bDrives); else return false; }
// Where friend `Friend` sits when he rides an animal.
template<class T> static bool OnAnimal(T& Who,int Friend,FTransform& Seat) { if constexpr(requires { Who.RaketZit(Friend,Seat); }) if(Who.RaketZit(Friend,Seat)) return true; if constexpr(requires { Who.TochtZit(Friend,Seat); }) if(Who.TochtZit(Friend,Seat)) return true; if constexpr(requires { Who.DinoZit(Friend,Seat); }) if(Who.DinoZit(Friend,Seat)) return true; if constexpr(requires { Who.DierZit(Friend,Seat); }) return Who.DierZit(Friend,Seat); else return false; }
// Both of them on the back of a beast: a dinosaur, or an animal of dieren.
template<class T> static bool BothRide(T& Who,int Friend)
{
    FTransform Seat; bool Me=Who.Game.dinos.Busy(), He=Who.DinoZit(Friend,Seat);
    if constexpr(requires { Who.Game.dieren.Busy(); Who.DierZit(Friend,Seat); }) { Me|=Who.Game.dieren.Busy(); He|=Who.DierZit(Friend,Seat); }
    return Me && He;
}
// potlood: a line in the air that becomes a roller coaster.
template<class T> static void Pencil(T& Who,Words& W,uint8 Came,uint8 Went)
{
    if constexpr(requires { Who.Game.pencil.told; Who.Game.pencil.shares; }) {
        auto& P=Who.Game.pencil; P.shares=W.on; if(W.on) P.shared=W.clock;
        for(int i=0;i<Words::Friends;i++) { if(Came>>i&1) P.Hello(i); if(Went>>i&1) { if constexpr(requires { P.Gone(Who.Game,i); }) P.Gone(Who.Game,i); else P.Gone(i); } }
        size_t Done=0; while(Done<P.told.size() && W.out.size()<400) W.Tell(Topic::Potlood,P.told[Done++]);
        if(!W.on) P.told.clear(); else P.told.erase(P.told.begin(),P.told.begin()+long(Done));
        for(Words::Word M;W.Take(Topic::Potlood,M);) P.Heard(Who.Game,M.who,M.bytes);
    }
}
// werf: planes, cranes and carts run by one clock; only what somebody does himself is told.
template<class T> static void Yard(T& Who,Words& W,const TArray<FPlace>& All)
{
    if constexpr(requires { Who.Game.werf.told; Who.Game.werf.outside; Who.Game.werf.others; }) {
        auto& Y=Who.Game.werf; Y.outside=W.on; if(W.on) Y.clock=W.clock;
        Y.others.clear(); for(const auto& One:All) { typename std::decay_t<decltype(Y.others)>::value_type V{}; V.x=One.At.X; V.y=One.At.Y; if constexpr(requires { V.z; }) V.z=One.At.Z; Y.others.push_back(V); }
        if(W.on) for(const auto& N:Y.told) { Bag B; B.Byte(uint32(N.kind)).Two(uint32(N.which)).Fix(N.a,.001,4).Fix(N.b,.001,4).Fix(N.c,.001,4).Fix(N.d,.001,4); if(Y.Newest(N.kind)) W.Show(Topic::Werf,B.bytes); else W.Tell(Topic::Werf,B.bytes); }
        Y.told.clear();
        const auto Heard=[&](const std::string& Bytes) { Unbag U(Bytes); typename std::decay_t<decltype(Y.told)>::value_type N{}; N.kind=int(U.Byte()); N.which=int(U.Two()); N.a=U.Fix(.001,4); N.b=U.Fix(.001,4); N.c=U.Fix(.001,4); N.d=U.Fix(.001,4); if(U.End()) Y.Hear(N); };
        for(Words::Word M;W.Take(Topic::Werf,M);) Heard(M.bytes);
        static double Last[Words::Friends]{};
        for(int i=0;i<Words::Friends;i++) if(const auto* One=W.See(Topic::Werf,i); One && One->at!=Last[i]) { Last[i]=One->at; Heard(One->bytes); }
    }
}
// knal: he lights the show at a rack; the same show, from the same number, on the other island. Two halves on one PC draw half the sparks.
template<class T> static void Sparks(T& Who,Words& W,bool bHalf)
{
    if constexpr(requires { Who.VuurTold; }) {
        if(W.on) for(const auto& One:Who.VuurTold) { Bag B; B.Byte(uint32(One.Sort)).Four(One.Seed).Fix(One.At.X,.01,3).Fix(One.At.Y,.01,3).Fix(One.At.Z,.01,3); W.Tell(Topic::Knal,B.bytes); }
        Who.VuurTold.Reset();
        for(Words::Word M;W.Take(Topic::Knal,M);) {
            Unbag U(M.bytes); typename std::decay_t<decltype(Who.VuurTold)>::ElementType One{}; One.Sort=int(U.Byte()); One.Seed=U.Four(); const double X=U.Fix(.01,3),Y=U.Fix(.01,3),Z=U.Fix(.01,3); One.At=FVector(X,Y,Z);
            if(U.End()) Who.VuurHeard(M.who,One);
        }
    }
    if constexpr(requires { Who.Vuur.Thrift; }) Who.Vuur.Thrift=bHalf?.5:1.;
    if constexpr(requires { Who.Effects.Thrift; }) Who.Effects.Thrift=bHalf?.5:1.;
    (void)bHalf;
}
template<class T> static void Whose(T& Shell,int Who) { if constexpr(requires { Shell.Who; }) Shell.Who=Who; (void)Shell; (void)Who; }
template<class T> static constexpr bool Sees=requires(T& Who) { Who.SamenMeets(); };        // a private one
};
static_assert(samenbrug::Sees<AIslandPilot>,"AIslandPilot has to have samenbrug for a friend: without it none of this does anything");
