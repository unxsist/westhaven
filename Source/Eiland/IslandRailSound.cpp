// What the railway sounds like: the whistle, the horns and the bell, the puffs of the steam engine in step with its wheels, the fire, the
// hiss when it stands, the wheels over the rail joints, the doors, the gong and the station master's whistle, the points, the bells of the
// crossings and the cows in the goods train. Every sound that is not there yet has an older one that stands in for it.
#include "IslandGame.h"
#include "IslandRailShow.h"

using namespace island;

void AIslandPilot::RailSounds(const Pose& P)
{
    using S=ESound;
    if(!RailShow) return;
    auto& Show=*RailShow;
    const Railway& Line=Game.rail;
    const double Dt=FMath::Clamp(Game.time-RailHeardAt,0.,.25);
    RailHeardAt=Game.time;
    const FVector Me(P.x,P.y,P.z);
    const double Within=RailInside();                       // in his own seat the wheels are close and the outside is dull
    const auto PanOf=[&](double X,double Y) { return FMath::Clamp((Y-P.y)*FMath::Cos(ViewYaw)-(X-P.x)*FMath::Sin(ViewYaw),-60.,60.)/60.; };
    const auto Own=[&](S New,S Old) { return Sounds.Has(New)?New:Old; };
    const auto Has=[&](S New) { return Sounds.Has(New); };
    FRandomStream Luck(int32(Game.time*977.));
    double Roll=0., Pace=0., Bore=0., Steam=0., PuffSpeed=0., Hum=0., HumPace=0., Diesel=0., DieselPull=0., Fire=0.;
    for(int t=0;t<TrainCount;t++) {
        const Train& Ride=Line.trains[size_t(t)];
        auto& H=Show.Heard[t];
        const Pose C=Line.CarPose(t,0);
        const bool Mine=Line.aboard==t;
        const FVector Front(C.x,C.y,C.z);
        const double Gap=FVector::Dist(Front,Me), Pan=Mine?0.:PanOf(C.x,C.y);
        const double Far=Mine?1.:FMath::Clamp(1.15-Gap/(Ride.look==Train::Steam?700.:850.),0.,1.);
        if(Show.bFirst) { H.Horns=Ride.horns; H.Whistles=Ride.whistles; H.Bells=Ride.bells; H.Coals=Ride.coals; H.Stop=Ride.stop; }
        const bool bCalls=Ride.horns!=H.Horns || Ride.whistles!=H.Whistles;
        if(Ride.horns!=H.Horns) { H.Horns=Ride.horns; if(Far>0.) Sounds.Play(Own(S::spoor_hoorn,S::train_horn),(Mine?.46:.6)*Far,Pan,Ride.look==Train::Freight?.80:Ride.look==Train::Panorama?1.16:1.); }
        if(Ride.whistles!=H.Whistles) { H.Whistles=Ride.whistles; if(Far>0.) { const bool bNew=Has(S::spoor_stoomfluit); Sounds.Play(bNew?S::spoor_stoomfluit:S::train_horn,(Mine?.5:.62)*Far,Pan,bNew?1.:1.5); } }
        if(Ride.bells!=H.Bells) { H.Bells=Ride.bells; const double Near=Mine?1.:FMath::Clamp(1.15-Gap/240.,0.,1.); if(Near>0.) { if(Has(S::spoor_bel)) Sounds.Play(S::spoor_bel,.42*Near,Pan); else Sounds.Play(S::ship_bell,.3*Near,Pan,1.35); } }
        if(Ride.coals!=H.Coals) { H.Coals=Ride.coals; if(Mine) { Sounds.Play(Own(S::spoor_kolen,S::debris_patter),.5); Sounds.Play(S::fire_burn,.16,0.,1.2); } }
        // Whoever hears him: the station master whistles back, and the cows answer.
        if(bCalls && Mine) {
            HornEcho=FMath::Max(HornEcho,1.8);
            const int Near=StationNearest(Me,190.); if(Near>=0) { Show.AnswerAt=Near; Show.Answer=.9; }
        }
        // The nearest carriage counts for the wheels and the doors.
        double Close=1.e9; double CloseX=C.x,CloseY=C.y;
        for(int k=0;k<=Ride.cars;k++) { const Pose K=Line.CarPose(t,k); const double D=FVector::Dist(FVector(K.x,K.y,K.z),Me); if(D<Close) { Close=D; CloseX=K.x; CloseY=K.y; } }
        const double Beside=Mine?1.:FMath::Clamp(1.1-Close/180.,0.,1.), Side=Mine?0.:PanOf(CloseX,CloseY);
        const bool bOpen=Line.Doors(t)>.02;
        if(bOpen!=H.bOpen) {
            H.bOpen=bOpen;
            const double Near=Mine?.9:FMath::Clamp(1.2-Close/45.,0.,1.);
            if(Near>0. && Ride.look!=Train::Steam) Sounds.Play(Own(S::spoor_deur,S::door_slide),.44*Near,Side,bOpen?1.:.94);
        }
        if(Ride.stop!=H.Stop) {
            // It pulls away, or it came to a stand: then the steam goes out of it.
            const bool bGoes=Ride.stop<0; H.Stop=Ride.stop; H.bGong=false;
            const double Near=Mine?.9:FMath::Clamp(1.2-Gap/90.,0.,1.);
            if(Near>0.) {
                if(Ride.look==Train::Steam) Sounds.Play(Own(S::spoor_stoom_sis,S::water_hose),(bGoes?.4:.5)*Near,Pan,bGoes?1.1:1.);
                else if(bGoes && Ride.look!=Train::Freight && Has(S::spoor_optrek)) Sounds.Play(S::spoor_optrek,.34*Near,Side);
            }
        }
        // The gong before a train comes in, for whoever waits and for whoever sits in it.
        if(!H.bGong && Ride.stop<0 && Ride.Passengers()) {
            const int Next=Mine?Line.next:StationNearest(Me,70.);
            if(Next>=0 && Next<StationCount) if(const double Left=RailAhead(Ride.s,StopMark(Next));Left<(Mine?230.:300.) && Left>40. && Ride.speed>3.) { H.bGong=true; if(Has(S::spoor_gong)) Sounds.Play(S::spoor_gong,Mine?.34:.40); else Sounds.Play(S::ding,.3); }
        }
        const double Speed=FMath::Abs(Ride.speed), Loud=Beside*FMath::Clamp(Speed/20.,0.,1.);
        if(Loud>Roll) { Roll=Loud; Pace=Speed; Bore=InTunnel(C.x,C.y,C.z+2.)?1.:0.; }
        // Every rail joint, twice: ka-dum. A carriage has gone over it once in twelve metres.
        H.Joint+=Speed*Dt;
        if(H.Joint>=(Speed>22.?24.:12.)) {
            H.Joint=0.;
            if(Loud>.04 && Loud>=Roll-1.e-6) { const bool bNew=Has(S::spoor_dadum); Sounds.Play(bNew?S::spoor_dadum:S::metal_clank,FMath::Min(.42,(bNew?.34:.13)*(.35+.65*Loud)*(1.+.7*Bore)*(1.+.25*Within)),Side*.7+Luck.FRandRange(-.12f,.12f),(bNew?1.:1.55)*(.94+FMath::Min(.22,Speed*.006))*Luck.FRandRange(.98f,1.03f)); }
        }
        if(Ride.look==Train::Steam) {
            const double Near=Mine?1.:FMath::Clamp(1.15-Gap/280.,0.,1.);
            if(Speed>.35 && Near>0.) {
                Steam=Near; PuffSpeed=Speed;
                // Four beats to a turn of the wheels; when it runs fast every other one, or it is one long noise.
                H.Stroke+=Speed*Dt; const double Each=Speed<7.5?1.413:Speed<13.?2.826:5.65;
                if(H.Stroke>=Each) { H.Stroke=0.; const double Pull=FMath::Lerp(1.,.62,FMath::Min(1.,Speed/16.))*(.8+.35*Ride.fire)*(1.-.35*Within); if(Has(S::spoor_puf)) Sounds.Play(S::spoor_puf,.46*Near*Pull,Pan,(.9+FMath::Min(.22,Speed*.012))*Luck.FRandRange(.97f,1.03f)); }
            }
            if(Mine && Line.cab) Fire=.35+.65*Ride.fire;
        } else if(Ride.look==Train::Freight) {
            const double Near=Mine?1.:FMath::Clamp(1.15-Gap/230.,0.,1.);
            if(Near>Diesel) { Diesel=Near; DieselPull=Speed; }
        } else {
            const double Near=Mine?.8:FMath::Clamp(1.1-Close/140.,0.,1.);
            if(Near*FMath::Clamp(Speed/12.,0.,1.)>Hum) { Hum=Near*FMath::Clamp(Speed/12.,0.,1.); HumPace=Speed; }
        }
        // The points of a siding: a rattle under every wheel.
        if(Speed>2. && Beside>.2) for(const RailSiding& Yard:RailSidings()) {
            const double At=RailAhead(Yard.from+3.,Ride.s);
            if(At<Speed*Dt+.01 && Has(S::spoor_wissel)) Sounds.Play(S::spoor_wissel,.4*Beside,Side);
        }
        // The cows in the goods train.
        if(Ride.look==Train::Freight && Ride.cars>=6 && Game.time>=Show.NextMoo) {
            const Pose K=Line.CarPose(t,6);
            const double Near=FMath::Clamp(1.1-FVector::Dist(FVector(K.x,K.y,K.z),Me)/75.,0.,1.);
            if(Near>0. || (Mine && bCalls)) { Show.NextMoo=Game.time+(bCalls || HornEcho>0.?2.5:7.+9.*Luck.FRand()); Sounds.Play(Own(S::spoor_koe,S::cow_moo),.4*FMath::Max(Near,Mine?.35:0.),PanOf(K.x,K.y),Luck.FRandRange(.92f,1.1f)); }
        }
    }
    // The loops: wheels on steel, louder in a tunnel; the motor of the fast train; the diesel; the fire on the footplate.
    const double Tube=1.+.7*Bore;
    if(Roll>0.) {
        if(Has(S::spoor_rijden)) Sounds.Hold(S::spoor_rijden,FMath::Min(.9,.55*Roll*Tube*(1.-.2*Within)),(.72+FMath::Min(.5,Pace*.016))*(Bore>0.?.94:1.));
        else Sounds.Hold(S::road_roll,FMath::Min(.85,.48*Roll*Tube),(.5+Pace*.011)*(Bore>0.?.92:1.));
    }
    if(Hum>0. && Has(S::spoor_zoef)) Sounds.Hold(S::spoor_zoef,.42*Hum,.62+FMath::Min(.75,HumPace*.022));
    if(Diesel>0.) Sounds.Hold(Own(S::spoor_diesel,S::engine_truck),(.26+.18*FMath::Min(1.,DieselPull/8.))*Diesel,.84+FMath::Min(.4,DieselPull*.028));
    if(Fire>0.) Sounds.Hold(Own(S::spoor_vuur,S::fire_crackle),.34*Fire);
    // Without puffs of its own the steam engine has the ones that are made while it goes.
    const bool bPuffs=Has(S::spoor_puf);
    ChuffAim=bPuffs?0.:Steam*(.5+.5*FMath::Min(1.,PuffSpeed/6.));
    ChuffRate=FMath::Clamp(PuffSpeed*.75,.6,7.5);
    // The bell of the nearest shut crossing: one stroke as each lamp lights, and the barriers that come down.
    const int Stroke=int(FMath::FloorToDouble(Game.time/BellBeat));
    double Best=0., BestPan=0.;
    for(int g=0;g<CrossingCount && g<int(Crossings().size());g++) {
        const bool bShut=Line.shut[size_t(g)];
        const bool bTurned=bShut!=Show.bGates[g]; Show.bGates[g]=bShut;
        if(!bShut && !bTurned) continue;
        const RailPoint X=RailAt(Crossings()[size_t(g)].at);
        const double Away=FVector::Dist(FVector(X.x,X.y,X.z),Me), Near=FMath::Clamp(1.15-Away/220.,0.,1.);
        if(bTurned && Away<90. && Has(S::spoor_slagboom) && !Show.bFirst) Sounds.Play(S::spoor_slagboom,.34*FMath::Clamp(1.2-Away/80.,0.,1.),PanOf(X.x,X.y));
        if(bShut && Near>Best) { Best=Near; BestPan=PanOf(X.x,X.y); }
    }
    if(Stroke!=HeardBell) { HeardBell=Stroke; if(Best>0.) Sounds.Play(S::ding,.3*Best,BestPan,Stroke%2?.78:.74); }
    // The station master: he whistles the train away, and he whistles back.
    if(const int Near=StationNearest(Me,80.);Near>=0) {
        const RailPoint Mid=RailAt(Stations()[size_t(Near)].at);
        const double Share=FMath::Clamp(1.2-FVector::Dist(FVector(Mid.x,Mid.y,Mid.z),Me)/90.,.15,1.);
        Show.Whistled[Near]=FMath::Max(0.,Show.Whistled[Near]-Dt);
        const auto Blow=[&](double Gain,double Rate) { Sounds.Play(Own(S::spoor_conducteur,S::radio_beep),Gain*Share,PanOf(Mid.x,Mid.y),Rate); };
        for(const Train& Ride:Line.trains) if(Ride.stop==Near && Ride.Passengers() && Ride.dwell<3.4 && Ride.stood>3. && Show.Whistled[Near]<=0.) { Show.Whistled[Near]=14.; Blow(.42,1.); if(Near==3) Show.ChimeSwing=1.6; }
        if(News.Whistle<.05+Dt && Game.active==Foot && Line.aboard<0 && Show.Answer<=0.) { Show.AnswerAt=Near; Show.Answer=.8; }
        if(Show.Answer>0.) { Show.Answer-=Dt; if(Show.Answer<=0. && Show.AnswerAt==Near) Blow(.36,1.12); }
    } else Show.Answer=0.;
    // The lever: the points rattle over, and the gong says that it has been heard.
    if(Line.pulls!=Show.HeardPulls) { Show.HeardPulls=Line.pulls; if(!Show.bFirst) { Sounds.Play(Own(S::spoor_wissel,S::metal_clank),.5); if(Has(S::spoor_gong)) Sounds.Play(S::spoor_gong,.22); else Sounds.Play(S::ding,.24); } }
    // He asked to get out on the way: a gong in the train says that it halts for him.
    if(Line.leaving && !Show.bOut) Sounds.Play(Own(S::spoor_gong,S::ding),.30);
    Show.bOut=Line.leaving;
    Show.bFirst=false;
}

// The station within so many metres of the middle of its platform, or -1.
int AIslandPilot::StationNearest(const FVector& Who,double Within)
{
    int Best=-1; double Least=Within;
    for(int k=0;k<StationCount;k++) { const RailPoint Mid=RailAt(Stations()[size_t(k)].at); const double Far=FVector::Dist(FVector(Mid.x,Mid.y,Mid.z),Who); if(Far<Least) { Least=Far; Best=k; } }
    return Best;
}
