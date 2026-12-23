// Films only: somebody who goes along, without a second computer. maat=1 (2, 3): how many sit with him in his ride; doet=12: what they do with
// their arms (an EClip). On foot: duo=1..8: what he does with the first of them (an EDuo), again and again from second 1; duob=1: the other one asks;
// bij=1..7: he begins in front of the nearest of the townspeople of that kind (a child, a grown-up, grandma or grandpa, somebody with something
// in the hand, somebody who walks by, the one with the camera, a clown); op=1.2: at how many metres.
// groot=1.28: how big the other one is, held=1.28: how big he is himself. Everything that they are and do comes from what IslandSamenShow.cpp calls as well: GuestOf, GuestAt, EnlivenMate, Stand.
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"

using namespace island;
using namespace IslandHero;

// Both of them on foot: what IslandSamenShow.cpp does with a real one.
void AIslandPilot::TogetherOnFilm(FPuppet& One,EDuo What,double Big,double Dt)
{
    static duo::Spot From[2]; static double Began=-1.; const bool bAsks=FilmKey(TEXT("duob"),0.)>.5; const double Lets=FilmKey(TEXT("los"),1.e9);
    const double Long=What==EDuo::Ball?1.9:duo::Long(What)>0.?duo::Long(What):1.e9, Starts=1.; double T=Game.time-Starts;
    const bool bGoes=What==EDuo::Hands || What==EDuo::Piggyback; const duo::Spot Here=DuoHere();
    const auto By=[&](double Left,double Ahead,double Turn) { const duo::Dot D=duo::Of(Here,Left/Here.tall,Ahead/Here.tall,0.); duo::Spot S; S.x=D.x; S.y=D.y; S.z=Game.Floor(D.x,D.y,Here.z+.5); S.yaw=Here.yaw+Turn; S.tall=Big; return S; };
    if(Dt<=0. || Began<0. || T<0.) {
        Began=0.; From[0]=Here; const double Far=What==EDuo::Ball?FilmKey(TEXT("ver"),3.):What==EDuo::Swing?.5:.95;
        From[1]=bGoes || What==EDuo::Selfie?By(.55,0.,0.):By(0.,Far,What==EDuo::Swing?0.:PI);
    }
    int Round=0; if(T>=0. && Long<1.e8) { Round=int(T/(Long+.9)); T-=Round*(Long+.9); }
    const bool bOn=T>=0. && T<Long && T<Lets+.35, bFirst=What==EDuo::Ball?Round%2==0:!bAsks; const duo::Spot Now=bGoes?By(.55,0.,0.):From[1];
    FTransform Theirs=DuoAt(Now); FMateDoes Does; Does.Tall=Big;
    if(bOn) DuoStep(What,T,bFirst,0,From[0],From[1],Now,Does,Theirs,T-Lets);
    Does.Speed=bGoes && !(What==EDuo::Piggyback && bFirst && bOn && T<Lets)?FMath::Abs(Game.motion.gait):0.;
    Does.Clip=int(Does.Speed>4.2?EClip::Sprint:Does.Speed>2.1?EClip::Run:Does.Speed>.12?EClip::Walk:EClip::Idle); Does.Frame=Game.time*30.;
    EnlivenMate(0,One,Does,Dt,Theirs); Stand(One,Theirs,true);
}
void AIslandPilot::MeetOnFilm()
{
    static bool bDone=false; const int Kind=int(FilmKey(TEXT("bij"),0.)); if(Game.time>.3) { bDone=false; return; }
    if(!Kind || bDone || !Troupes.Num()) return;
    Pose& P=Game.fleet[Foot]; int Best=-1; double Least=1.e9;
    for(int i=0;i<Folk.Num();i++) {
        const FFolk& F=Folk[i]; if(F.Person<0 || F.Rolls!=255 || F.Mate>=0 || F.bDeck || TownSits(F) || F.Size<.3) continue;
        const FString Name=TownMesh(F.Person); const bool bOld=Name.Contains(TEXT("_oma")) || Name.Contains(TEXT("_opa")), bClown=Name.Contains(TEXT("_clown")), bPhoto=F.Does==5, bWalks=F.Reach>4.;
        const bool bFits=Kind==1?TownChild(F) && !bWalks:Kind==2?!TownChild(F) && !bWalks && !bOld && !bPhoto && F.Holds==255:Kind==3?bOld:Kind==4?F.Holds!=255 && !bPhoto && !bWalks:Kind==5?bWalks:Kind==6?bPhoto:bClown;
        const double Far=FMath::Square(F.Spot.X-P.x)+FMath::Square(F.Spot.Y-P.y); if(bFits && Far<Least) { Least=Far; Best=i; }
    }
    bDone=true; if(Best<0) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_FILM nobody of kind %d"),Kind); return; }
    const FFolk& F=Folk[Best]; const double Way=FMath::DegreesToRadians(F.Face), Far=FilmKey(TEXT("op"),1.2);
    P.x=F.Spot.X+FMath::Cos(Way)*Far; P.y=F.Spot.Y+FMath::Sin(Way)*Far; P.z=Game.Floor(P.x,P.y,F.Height+.4); P.yaw=Way+PI; P.speed=0.;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_MEET %s at %.1f %.1f, %.0f m away"),*TownMesh(F.Person),F.Spot.X,F.Spot.Y,FMath::Sqrt(Least));
}
void AIslandPilot::Understudy(double Dt)
{
    MeetOnFilm();
    const EDuo What=EDuo(FMath::Clamp(int(FilmKey(TEXT("duo"),0.)),0,int(EDuo::Count)-1)); const bool bFoot=Game.active==Foot;
    const int Many=FMath::Max(What!=EDuo::None && bFoot?1:0,FMath::Clamp(int(FilmKey(TEXT("maat"),0.)),0,3)); const double Other=FilmKey(TEXT("groot"),1.);
    HeroTall=FilmKey(TEXT("held"),1.); HeroDuo=FTwo();
    for(int n=0;n<3;n++) {
        FPuppet& One=Extras[n];
        if(n>=Many) { if(One.bSeen) Stand(One,One.Was,false); continue; }
        if(!One.Body[0]) {
            static const EHead Hair[]={EHead::Ponytail,EHead::Buzz,EHead::Curly}; static const EOutfit Wears[]={EOutfit::Tee,EOutfit::Football,EOutfit::Hoodie};
            const FPart* Wanted[]={&Heads[int(Hair[n])],&Outfits[int(Wears[n])]};
            static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")};
            for(int k=0;k<2;k++) {
                One.Body[k]=CastMesh(Wanted[k]->Mesh,1,0.f); if(!One.Body[k]) continue;
                for(int m=0;m<One.Body[k]->GetNumMaterials();m++) if(auto* Paint=One.Body[k]->CreateDynamicMaterialInstance(m)) for(int t=0;t<4;t++) Paint->SetVectorParameterValue(Slots[t],k==1 && t==3?Wanted[0]->Tint[0]:Wanted[k]->Tint[t]);
            }
        }
        if(bFoot && What!=EDuo::None && n==0) { TogetherOnFilm(One,What,Other,Dt); continue; }
        if(bFoot) { if(One.bSeen) Stand(One,One.Was,false); continue; }
        FGuestSpot Spot;
        if(!GuestOf(Game.Ride(),n+1,Spot)) { if(One.bSeen) Stand(One,One.Was,false); continue; }
        Spot.Big=BigIn(Spot.Ride,n==0?Other:1.); Spot.DriverBig=BigIn(Spot.Ride,HeroTall);
        const FTransform At=GuestAt(Spot,RideBody());
        FMateDoes Does; Does.Guest=&Spot; Does.Tall=Spot.Big; Does.Clip=int(FilmKey(TEXT("doet"),0.)); Does.Frame=Game.time*30.;
        const FVector Him=Cast2.Hero.Was.TransformPosition(FVector(0.,0.,110.));
        if(FMath::Fmod(Game.time+n*1.3,4.)<2.2 && Cast2.Hero.bSeen) Does.Looks=&Him;
        EnlivenMate(n,One,Does,Dt,At); Stand(One,At,true);
    }
}
