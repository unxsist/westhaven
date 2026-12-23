// Where the artists of the squares stand, and who stands round them. What they do is in IslandArtiestShow.inl. Included at the end of IslandWorld.cpp.
#include "IslandArtiest.h"
#include "IslandTownsfolk.inl"
#include "IslandCityPlaces.h"
void FIslandBuilder::Artists()
{
    using IslandTown::EDo; using IslandTown::EHold; using W=AIslandPilot::FArtiest;
    if(!AIslandPilot::TownFits()) return;
    struct FStand { W::EWhat What; wijk::Stek On; const TCHAR* Who; double Far; };
    static constexpr double Wide=16.;
    const FStand Stands[]={
        {W::EWhat::Juggles,wijk::Place("oud/Markt"),TEXT("_clown."),Wide},{W::EWhat::Plays,wijk::Place("oud/Vismarkt"),TEXT("_jay."),Wide},{W::EWhat::Golden,wijk::Place("oud/Kerkplein"),TEXT("_sheriff."),Wide},
        {W::EWhat::Juggles,wijk::Place("nieuw/Waterplein"),TEXT("_clownin."),Wide},{W::EWhat::Plays,wijk::Place("nieuw/Havenplein"),TEXT("_jay."),Wide},{W::EWhat::Golden,wijk::Place("nieuw/Kaapplein"),TEXT("_dame."),Wide},
        {W::EWhat::Soaps,wijk::Place("oud/Burchtplein"),TEXT("_yara."),Wide},{W::EWhat::Soaps,wijk::Place("nieuw/Stadspark"),TEXT("_sofie."),24.},{W::EWhat::Soaps,{"thuis",HomeX+8.,HomeY-26.,Terrain(HomeX+8.,HomeY-26.),0.,0,0.},TEXT("_amira."),34.}};      // the last one close to his own house
    UMaterialInterface* const Film=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Hero/Materials/M_HeroBel.M_HeroBel"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    FRandomStream Luck(7321);
    const auto Named=[](const TCHAR* Part_) { for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) if(FString(IslandTown::People[i].Mesh).Contains(FString(TEXT("SM_town"))+Part_)) return i; return -1; };
    for(const FStand& S:Stands) {
        if(S.What==W::EWhat::Soaps && !Film) continue;
        double X=S.On.x,Y=S.On.y; if(!Room(X,Y,2.7,S.Far,true)) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_ARTIST no room near %.0f %.0f"),S.On.x,S.On.y); continue; }
        W One; One.What=S.What; const int Person=Named(S.Who); if(Person<0) continue;
        One.At={X,Y,Pawn->Game.Floor(X,Y,S.On.z+1.2)}; const double Z_=One.At.Z;
        // He looks to where the people come from: the middle of the square, or whichever side has the most room.
        double Turn=FMath::Atan2(S.On.y-Y,S.On.x-X),Best=-1.; for(int k=0;k<16;k++) { const double A=k*PI/8.; double Free=0.; for(double R=3.;R<9.;R+=1.) { if(!Roomy(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R,.5)) break; Free=R; } const double Good=Free+1.5*FMath::Cos(A-Turn); if(Good>Best) { Best=Good; One.Yaw=A; } }
        // Whoever strolled over this place goes somewhere else today.
        const auto Passes=[&](const AIslandPilot::FFolk& F,double Px,double Py,double R) {
            const FVector2D Q=FVector2D(Px,Py)-F.Home; if(F.Round>0.) return FMath::Abs(Q.Size()-F.Round)<R;
            const double Run=F.Reach>0.?FMath::DegreesToRadians(F.Heading):0.; const FVector2D Way(FMath::Cos(Run),FMath::Sin(Run)); return (Q-Way*FMath::Clamp(Q|Way,0.,F.Reach)).Size()<R;
        };
        for(auto& F:Pawn->Folk) if(F.Person>=0 && F.Burger==-1 && F.Mate<0 && FMath::Abs(F.Home.X-X)<60. && FMath::Abs(F.Home.Y-Y)<60. && Passes(F,X,Y,2.3)) F.bAway=true;
        const auto At=[&](double Ahead,double Left) { return FVector2D(X+FMath::Cos(One.Yaw)*Ahead+FMath::Sin(One.Yaw)*Left,Y+FMath::Sin(One.Yaw)*Ahead-FMath::Cos(One.Yaw)*Left); };
        const double Deg_=FMath::RadiansToDegrees(One.Yaw);
        if(S.What==W::EWhat::Golden) {
            // On a white drum with a golden rim. The figure itself is no part of the crowd: it stands still.
            One.At.Z+=.52; One.Person=Person;
            Put(Cylinder,0xf2ede0,{X,Y,Z_+.23},{1.10,1.10,.46}); Put(Cylinder,0xe0a92c,{X,Y,Z_+.49},{1.20,1.20,.06}); Put(Cylinder,0xe0a92c,{X,Y,Z_+.03},{1.24,1.24,.06}); Wall(X,Y,1.04,1.04,Z_+.52);
        } else {
            const int Id=Pawn->AddFolk(EFigure::Town,0,X,Y,Z_,Deg_,0.,true); auto& F=Pawn->Folk[Id];
            F.Person=int16(Person); Pawn->Recast(Id); F.Size=1.; F.bDeck=true; F.Rest=uint8(EDo::Hips); F.Holds=S.What==W::EWhat::Plays?uint8(EHold::Guitar):S.What==W::EWhat::Soaps?uint8(EHold::Hoop):uint8(255);
            F.Does=uint8(S.What==W::EWhat::Plays?EDo::Strum:S.What==W::EWhat::Soaps?EDo::Soap:EDo::Juggle); One.Who=Id;
            if(S.What==W::EWhat::Juggles) {
                // The box where the balls live: five of them jump out of it, and back into it.
                const double Small=IslandTown::People[Person].Tall/1.76; const FVector2D P=At(artiest::Chest.y*Small,artiest::Chest.x*Small); const FRotator R(0.,Deg_+24.,0.);
                Put(Box,0xd8342c,{P.X,P.Y,Z_+.16},{.44,.44,.32},R); Put(Box,0xf6c32c,{P.X,P.Y,Z_+.30},{.48,.48,.05},R); Put(Box,0x2a62c8,{P.X,P.Y,Z_+.04},{.48,.48,.05},R); Put(Cylinder,0x1a1320,{P.X,P.Y,Z_+.328},{.36,.36,.01}); Wall(P.X,P.Y,.5,.5,Z_+.33);
            }
            if(S.What==W::EWhat::Soaps) {
                // The pail with the soap, foam up to its rim.
                F.Rest=uint8(EDo::Idle); const FVector2D P=At(artiest::Pail.y,artiest::Pail.x); Put(Cylinder,0x2f7de0,{P.X,P.Y,Z_+.215},{.40,.40,.43}); Put(Cylinder,0xf6c32c,{P.X,P.Y,Z_+.30},{.415,.415,.05}); Put(Cylinder,0xf4faff,{P.X,P.Y,Z_+.425},{.37,.37,.02}); Wall(P.X,P.Y,.40,.40,Z_+.43);
                for(int i=0;i<7;i++) { const double A=i*.9; Put(Sphere,0xf4faff,{P.X+FMath::Cos(A)*.10,P.Y+FMath::Sin(A)*.10,Z_+.43},FVector(.09+.02*(i%3))); }
            }
            // His hat lies before him, and there is something in it already.
            if(S.What!=W::EWhat::Soaps) { const FVector2D H=At(1.55,-.30); One.Hat={H.X,H.Y,Z_};
            One.Brim[0]=Moving(nullptr,Cylinder,0x2b2430,{H.X,H.Y,Z_+.012},{.46,.46,.02}); One.Brim[1]=Moving(nullptr,Cylinder,0x2b2430,{H.X,H.Y,Z_+.07},{.29,.29,.14}); One.Brim[2]=Moving(nullptr,Cylinder,0xf0b93a,{H.X,H.Y,Z_+.143},{.23,.23,.01}); }
        }
        // Whoever has stopped to look: children in front, grown-ups behind them, each on a place where he can stand.
        const int Many=S.What==W::EWhat::Golden?4:7;
        for(int i=0,Tries=0;i<Many && Tries<40;Tries++) {
            const bool Child=i<(S.What==W::EWhat::Juggles?4:S.What==W::EWhat::Soaps?5:2); const double A=(Tries%7-3)*.29+Luck.FRandRange(-.10,.10),R=(Child?3.1:4.2)+Luck.FRandRange(-.2,.5)+(Tries/7)*.55;
            const FVector2D P=At(FMath::Cos(A)*R,FMath::Sin(A)*R); if(!Roomy(P.X,P.Y,.4) || OnStreet(P.X,P.Y)) continue;
            bool Close=false; for(int Other:One.Crowd) Close|=FVector2D::DistSquared(Pawn->Folk[Other].Home,P)<.62; for(const auto& F:Pawn->Folk) if(!F.bAway && F.Person>=0 && F.Burger==-1 && FMath::Abs(F.Home.X-P.X)<60. && FMath::Abs(F.Home.Y-P.Y)<60.) Close|=Passes(F,P.X,P.Y,.75); if(Close) continue;
            const double Floor_=Pawn->Game.Floor(P.X,P.Y,Z_+.6); if(FMath::Abs(Floor_-Z_)>.45) continue;
            const int Id=Pawn->AddFolk(Child?EFigure::Kids:EFigure::Town,Luck.RandRange(0,9999),P.X,P.Y,Floor_,FMath::RadiansToDegrees(FMath::Atan2(Y-P.Y,X-P.X))+Luck.FRandRange(-7.,7.),0.,true); auto& F=Pawn->Folk[Id]; F.bDeck=true;
            if(F.Person<0) break;
            Pawn->Another(Id,One.Crowd);                // nobody twice in one ring
            const double Which=Luck.FRand();
            if(S.What==W::EWhat::Soaps && Child) { Pawn->Busy(Id,int(i%2?EDo::Hop:EDo::Point)); One.Crowd.Add(Id); i++; continue; }
            if(S.What==W::EWhat::Golden && i==3) Pawn->Busy(Id,int(EDo::Photo),int(EHold::Camera));
            else Pawn->Busy(Id,int(S.What==W::EWhat::Plays && Child?EDo::Dance:Which<.34?EDo::Clap:Which<.55 && !Child?EDo::Hips:Which<.72?EDo::Point:EDo::Stand));
            One.Crowd.Add(Id); i++;
        }
        // And whoever lives here comes and looks for a while on his way through the town (IslandBurgers.h).
        for(int i=0;i<5;i++) { const double A=(i-2)*.40; const FVector2D P=At(FMath::Cos(A)*5.9,FMath::Sin(A)*5.9); if(Roomy(P.X,P.Y,.45) && !OnStreet(P.X,P.Y)) Pawn->Burg.Live.offered.push_back({Burgers::Sort::View,P.X,P.Y,Pawn->Game.Floor(P.X,P.Y,Z_+.6),FMath::Atan2(Y-P.Y,X-P.X),0,1.,-1}); }
        Taken2.Add(FVector(X,Y,3.));
        Pawn->Artiesten.All.Add(MoveTemp(One));
    }
    static const int Paints[artiest::Balls]={0xe5322d,0xffc21a,0x2f7de0,0x38b54a,0xff7a1c};
    for(int i=0;i<artiest::Balls;i++) { auto* One=Moving(nullptr,Sphere,Paints[i],{0.,0.,-60.},FVector(.096)); One->SetVisibility(false); One->SetAffectDynamicIndirectLighting(false); Pawn->Artiesten.Ball[i]=One; }
    if(Film) for(int i=0;i<artiest::Bubbles;i++) { auto* One=Moving(nullptr,Sphere,0xffffff,{0.,0.,-60.},FVector(.4)); One->bDisallowNanite=true; One->SetMaterial(0,Film); One->SetCastShadow(false); One->SetVisibility(false); One->SetAffectDynamicIndirectLighting(false); One->SetCullDistance(9000.f); Pawn->Artiesten.Soap[i]=One; }
    Pawn->Artiesten.Coin=Moving(nullptr,Cylinder,0xf0b93a,{0.,0.,-60.},{.05,.05,.012}); Pawn->Artiesten.Coin->SetVisibility(false);
    for(const auto& One:Pawn->Artiesten.All) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_ARTIST %d at %.1f %.1f %.2f yaw %.2f, %d look on"),int(One.What),One.At.X,One.At.Y,One.At.Z,One.Yaw,One.Crowd.Num());
}
