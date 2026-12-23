// What he holds from the shops, as it looks and sounds: the tower of ice that sways on his cone, the bunch of balloons, the ones that flew away, and what
// comes after the juice. The rules are in IslandLekker.cpp; the cone and the first balloon are those of the fair (IslandParkShow.cpp). Drawn after he
// himself is drawn. His friends' things are drawn as well: they come in as "lekker" (IslandThuis.cpp, HomeTouched).
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include <cmath>

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandLekkerShow
{
    const FLinearColor Tastes[6]={{.93f,.30f,.42f,1.f},{.98f,.86f,.58f,1.f},{.22f,.10f,.05f,1.f},{.45f,.80f,.45f,1.f},{.20f,.55f,.95f,1.f},{1.f,.46f,.08f,1.f}};
    const FLinearColor Shades[7]={{.9f,.08f,.08f,1.f},{.1f,.35f,.9f,1.f},{1.f,.8f,.1f,1.f},{.15f,.7f,.25f,1.f},{.95f,.35f,.65f,1.f},{.55f,.25f,.85f,1.f},{1.f,.5f,.1f,1.f}};
    // Where a balloon of the bunch floats, seen from his hand: out to all sides of the first one.
    constexpr double Out[5][3]={{0.,0.,1.35},{.46,.10,1.22},{-.40,.26,1.28},{.10,-.46,1.18},{-.14,.42,1.62}};
}

void AIslandPilot::LekkerHeard(int Who,const FTouch& What)
{
    FThuis::FLekker& L=Thuiswerk->Lekker;
    FThuis::FLekker::FMate* Seat=nullptr;
    for(auto& M:L.Mates) if(M.Who==Who) Seat=&M;
    if(!Seat) for(auto& M:L.Mates) if(M.Who<0 || Game.time-M.Heard>12. || M.Heard>Game.time) { Seat=&M; break; }
    if(!Seat) return;
    const int Burp=int(What.Seed>>16&7u); const bool bKnown=Seat->Who==Who;
    Seat->Who=Who; Seat->Heard=Game.time; Seat->Scoops=FMath::Min(int(What.Seed>>4&15u),Lekker::MostScoops); Seat->Balloons=(What.Seed&15u)==uint32(Treats::Balloon)?1+int(What.Seed>>8&7u):0; Seat->Shade=int(What.Seed>>11&31u)%7;
    Seat->bCone=(What.Seed&15u)==uint32(Treats::Cornet);
    if(bKnown && Burp!=Seat->Burp) LekkerBurp(What.At,What.A,int(What.Seed>>19&3u),FMath::Clamp(1.2-FVector::Dist(What.At,EyeIn(Game.aboard))/30.,0.,1.));
    Seat->Burp=Burp;
}

void AIslandPilot::LekkerBurp(const FVector& Feet,double Yaw,int Big,double Loud)
{
    using namespace IslandLekkerShow;
    static constexpr double Rate[3]={1.75,1.25,.85}, Hard[3]={.35,.6,.95};
    Big=FMath::Clamp(Big,0,2);
    Sounds.Play(ESound::dino_burp,Hard[Big]*Loud,0.,Rate[Big]);
    if(Loud<=0.) return;
    const FVector Way(FMath::Cos(Yaw),FMath::Sin(Yaw),0.), Mouth=Feet+Way*.24+FVector(0.,0.,1.02);
    auto& Luck=Effects.Random;
    for(int i=0;i<14+22*Big;i++) Effects.Emit(AanM(Mouth,Game.aboard),(bVaart && Game.aboard?Vaart.TransformVectorNoScale(Way):Way)*Luck.FRandRange(.6f,1.6f+1.2f*Big)+FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),Luck.FRandRange(.1f,1.f)),FMath::Lerp(FLinearColor(1.f,.72f,.25f,.6f),FLinearColor(1.f,1.f,1.f,.7f),Luck.FRand()),EIslandMask::Halo,2.6,Luck.FRandRange(.03f,.07f+.05f*Big),.01,-.35);
}

void AIslandPilot::AnimateLekker(double Dt)
{
    using namespace IslandLekkerShow;
    if(!Thuiswerk || !Thuiswerk->Lekker.Balls[0]) return;
    FThuis::FLekker& L=Thuiswerk->Lekker;
    const Lekker& Q=Game.lekker; const Treats& H=Game.fair.treats;
    auto& Luck=Effects.Random;
    const double Now=Game.time;
    const Pose& P=Game.Player();
    const bool bFoot=Game.active==Foot && !Game.Hauled() && Game.riding<0 && !Game.space.Busy() && !bDress;
    const FVector Me(P.x,P.y,P.z), Way(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Way.Y,Way.X,0.);
    // At sea what he holds goes along with him.
    if(bVaart && Game.aboard) for(int i=1;i<Treats::Kinds;i++) if(auto* One=Fair.Held[i]; One && One->IsVisible() && !One->GetComponentLocation().Equals(L.HeldWas,.01)) { One->SetWorldTransform(One->GetComponentTransform()*Vaart); L.HeldWas=One->GetComponentLocation(); }
    // For the films (ijs= and ballon= in a list of pictures): one more every picture until he has that many.
    const int WantIce=int(IslandTune(TEXT("ijs"),0.)), WantAir=int(IslandTune(TEXT("ballon"),0.));
    if(!bTest || WantIce+WantAir<=0) L.bGave=false;
    else if(!L.bGave && Dt>0.) { const bool bIce=WantIce>0; if(bIce?Q.scoops+(H.holds==Treats::Cornet?1:0)>=WantIce:Q.Balloons(Game)>=WantAir) L.bGave=true; else if(!L.bJust) Game.fair.treats.Give(bIce?Treats::Cornet:Treats::Balloon); L.bJust=!L.bJust; }
    // ---- What is new since the last picture.
    const int Counts[10]={Q.stacked,Q.fell,Q.splats,Q.licks,Q.towers,Q.freed,Q.bunches,Q.sips,Q.burps,H.gifts};
    const auto Heard=[&](int k) { return L.bKnown && Counts[k]>L.Was[k] && Dt>0.; };
    if(Heard(0)) { Sounds.Play(ESound::pop,.55,.15,.8+.07*Q.scoops); L.Grown=0.; }
    if(Heard(9) && H.holds==Treats::Balloon) { Sounds.Play(ESound::boing,.22,.2,1.6+.14*Q.more); L.Blown=0.; }
    if(Heard(1)) { Sounds.Play(ESound::whoosh,.22,.2,1.7); Sounds.Play(ESound::kids_scream,.12,0.,1.3); }
    if(Heard(2)) { Sounds.Play(ESound::splash_small,.35,0.,1.8); Sounds.Play(ESound::mud_splash,.4,0.,1.4); for(const auto& D:Q.drops) if(D.age>=0. && D.lies && D.age<1.5) for(int i=0;i<9;i++) { const double A=Luck.FRand()*2.*PI; Effects.Emit(AanM(FVector(D.x,D.y,D.z+.03),Game.aboard),FVector(FMath::Cos(A),FMath::Sin(A),1.3)*Luck.FRandRange(.5f,1.3f),Tastes[D.taste%6],EIslandMask::Drop,.7,.035,0.,7.); } }
    if(Heard(3)) { Sounds.Play(ESound::crunch_small,.10,0.,2.1); if(Q.licks%3==0) Voice.Say(TEXT("huis_mjam"),25.,1.); }
    if(Heard(4)) { Sounds.Play(ESound::fanfare_hero,.5); Sounds.Play(ESound::kids_yay,.6); Lore.Confetti=FMath::Max(Lore.Confetti,1.4); AlbumAsk(TEXT("ijs"),-1,-1,.5); }
    if(Heard(5)) { Sounds.Play(ESound::whoosh,.25,0.,1.5); Sounds.Play(ESound::magic_sparkle,.3); }
    if(Heard(6)) { Sounds.Play(ESound::kids_yay,.45); AlbumAsk(TEXT("ballon"),-1,-1,1.2); }
    if(Heard(7)) L.Gulp=0;
    if(Q.drinks>=0. && L.Gulp<3 && Q.drinks>.12+.36*L.Gulp) { Sounds.Play(ESound::bubbles,.5,0.,1.5+.2*L.Gulp); Sounds.Play(ESound::pop,.3,0.,.6+.1*L.Gulp); ++L.Gulp; }
    if(Heard(8)) {
        LekkerBurp(Me,P.yaw,Q.big,1.); L.Later=Now+.55;
        if(Q.big==2) { Wreck.Jolt=FMath::Max(Wreck.Jolt,.10); AlbumAsk(TEXT("boer"),-1,-1,.05); }
    }
    if(L.Later>0. && Now>L.Later) { L.Later=0.; Sounds.Play(ESound::kids_yay,.3+.2*Q.big); if(Q.big==2) Sounds.Play(ESound::crowd_cheer,.35); Cast2.Cheer=1.2; }
    if(!L.bKnown && Dt>0.) L.bKnown=true;
    FMemory::Memcpy(L.Was,Counts,sizeof(Counts));
    L.Grown+=Dt; L.Blown+=Dt;
    // Told to whoever plays along: at every change, and now and then.
    const uint32 Tell=uint32(H.holds==Treats::Cornet || H.holds==Treats::Balloon?H.holds:0)|uint32(Q.scoops)<<4|uint32(Q.more)<<8|uint32(H.shade%7)<<11|uint32(Q.burps&7)<<16|uint32(Q.big)<<19;
    if(Dt>0. && (Tell!=L.Told || ((Tell&15u) && (Now>L.NextTell || L.NextTell>Now+9.))) && HomeTold.Num()<16) { L.Told=Tell; L.NextTell=Now+4.; HomeTold.Add({FName(TEXT("lekker")),Tell,Me,float(P.yaw)}); }
    // Bubbles that keep coming up while he walks on.
    if(Q.fizz>0. && Dt>0. && Luck.FRand()<Dt*7.) Effects.Emit(AanM(Me+Way*.24+FVector(0.,0.,1.),Game.aboard),FVector(Luck.FRandRange(-.2f,.2f),Luck.FRandRange(-.2f,.2f),.35),FLinearColor(1.f,.9f,.6f,.6f),EIslandMask::Halo,2.2,Luck.FRandRange(.02f,.05f),.005,-.25);

    // ---- The scoops.
    int Used[6]{}; TArray<FTransform> Rows[6]; for(auto& R:Rows) R.Reserve(FThuis::FLekker::PerTaste);
    const auto Ball=[&](int Taste,const FVector& At,const FVector& Big,double Turn) { const int k=Taste%6; if(Rows[k].Num()<FThuis::FLekker::PerTaste) { Rows[k].Add(Aan(FTransform(FRotator(0.,Turn,0.),At*100.,Big),Game.aboard)); ++Used[k]; } };
    if(bFoot && H.holds==Treats::Cornet && Q.scoops>0 && Fair.Held[Treats::Cornet]) {
        const auto* Cone=Fair.Held[Treats::Cornet]; const FTransform Hand=bVaart && Game.aboard?Cone->GetComponentTransform().GetRelativeTransform(Vaart):Cone->GetComponentTransform();
        const FBoxSphereBounds Size=Cone->GetStaticMesh()?Cone->GetStaticMesh()->GetBounds():FBoxSphereBounds(ForceInit);
        const FVector Top=Hand.TransformPosition(FVector(Size.Origin.X,Size.Origin.Y,Size.Origin.Z+Size.BoxExtent.Z-4.))*.01;
        for(int i=0;i<Q.scoops;i++) {
            const double Up=double(i+1)/Lekker::MostScoops, B=Q.Bend(Up);
            // A new one lands with a squash that runs down the tower.
            const double Wait=L.Grown-(Q.scoops-1-i)*.03, Squash=Wait>0.?.34*FMath::Exp(-Wait*9.)*FMath::Cos(Wait*26.):0., Small=1.-.022*i;
            Ball(Q.tastes[size_t(i)],Top+FVector(Q.leanX*B,Q.leanY*B,.045+i*Lekker::Scoop-.12*B*B*std::hypot(Q.leanX,Q.leanY)),FVector(Small*(1.+.5*Squash),Small*(1.+.5*Squash),Small*(1.-Squash)),i*67.);
        }
    }
    for(const auto& D:Q.drops) if(D.age>=0.) Ball(D.taste,FVector(D.x,D.y,D.z+(D.lies?.012:0.)),D.lies?FVector(1.5,1.4,.32)*FMath::Clamp((9.-D.age)*1.5,.01,1.):FVector::OneVector,D.taste*50.);
    // ---- The balloons: his bunch, those of his friends and the ones on their way to the clouds.
    TArray<FTransform> Bunch[7]; int Any=0;
    const auto Float=[&](int Shade,const FTransform& At) { const int k=((Shade%7)+7)%7; if(Bunch[k].Num()<FThuis::FLekker::PerShade) { Bunch[k].Add(Aan(At,Game.aboard)); ++Any; } };
    const auto Hold=[&](const FVector& Hand,const FVector& Ahead,double Pace,int From,int Many,int Shade,int Key) {
        const FVector Sideways(-Ahead.Y,Ahead.X,0.);
        for(int i=From;i<Many;i++) {
            const double A=Now*(.8+.07*i)+i*2.1+Key; const double Pop=i==Many-1 && Key==0?FMath::Min(1.,L.Blown*3.2)+.25*FMath::Exp(-L.Blown*5.)*FMath::Sin(L.Blown*24.):1.;
            const FVector Aim=(Ahead*(Out[i][0]-FMath::Min(.85,Pace*.10))+Sideways*Out[i][1]+FVector(.05*FMath::Sin(A),.05*FMath::Cos(A*.8),Out[i][2])); const FVector Up=Aim.GetSafeNormal();
            Float(Shade+i,FTransform(FRotationMatrix::MakeFromZX(Up,Ahead).ToQuat(),(Hand+Up*Aim.Size())*100.,FVector(1.22*FMath::Max(.02,Pop))));
        }
    };
    if(H.holds==Treats::Balloon && !bDress) {
        const double Pace=FMath::Abs(P.speed);
        if(bFoot) {
            if(Q.more>0) { FVector Hand=Me+Way*.10+Side*.30+FVector(0.,0.,.64); Hold(Hand,Way,Pace,1,1+Q.more,H.shade,0); }
        } else if(Game.active!=Foot && Game.riding<0 && !Game.space.Busy() && !Game.Hauled()) {
            // In a ride they are tied on behind and fly along.
            const auto& Kind=Game.Ride(); const FVector Tail=Me-Way*FMath::Min(6.,double(Kind.length)*.42)+FVector(0.,0.,.9+.35*double(Kind.width)); Hold(Tail,Way,Pace*.8,0,1+Q.more,H.shade,1);
        }
    }
    for(const auto& M:L.Mates) if(M.Who>=0 && Now-M.Heard<12. && M.Heard<=Now) for(const FOther& Mate:HomeOthers) if(Mate.Who==M.Who && Mate.bFoot) {
        const FVector Ahead(FMath::Cos(Mate.Yaw),FMath::Sin(Mate.Yaw),0.), Sideways(-Ahead.Y,Ahead.X,0.);
        if(M.Balloons>1) Hold(Mate.At+Ahead*.10+Sideways*.30+FVector(0.,0.,.64),Ahead,1.,1,M.Balloons,M.Shade,2+M.Who);
        if(M.bCone) for(int i=0;i<M.Scoops;i++) Ball(i+M.Who,Mate.At+Ahead*.30+Sideways*.19+FVector(.02*i*FMath::Sin(Now*2.+M.Who),.02*i*FMath::Cos(Now*1.7),.66+.20+i*Lekker::Scoop),FVector(1.-.022*i),i*67.);
    }
    for(const auto& B:Q.loose) if(B.age>=0.) Float(B.shade,FTransform(FRotator(8.*FMath::Sin(B.age*2.1),B.shade*40.,6.*FMath::Cos(B.age*1.7)),FVector(B.x,B.y,B.z)*100.,FVector(1.22*FMath::Clamp((14.-B.age)*.6,.02,1.))));
    // ---- Into the rows; whatever is not used is as small as nothing, and a row without anything is not drawn at all.
    const auto Fill=[](UInstancedStaticMeshComponent* Row,TArray<FTransform>& What,int Room) {
        if(!Row) return;
        const bool bShow=What.Num()>0; if(bShow!=Row->IsVisible()) Row->SetVisibility(bShow);
        if(!bShow) return;
        const FVector Sideways=What[0].GetLocation(); while(What.Num()<Room) What.Add(FTransform(FQuat::Identity,Sideways,FVector(.0005)));
        Row->BatchUpdateInstancesTransforms(0,What,true,true,false);
    };
    for(int k=0;k<6;k++) Fill(L.Balls[k],Rows[k],FThuis::FLekker::PerTaste);
    for(int k=0;k<7;k++) Fill(L.Balloons[k],Bunch[k],FThuis::FLekker::PerShade);
}
