// He on one of his animals (IslandDieren.h): he strokes it, hops up, sits, and his arms go up. Part of IslandCast.cpp.
bool AIslandPilot::SeatAtDier(double Dt)
{
    FTransform At;
    if(!DierenSeat(At)) return false;
    auto& C=Cast2; const auto& D=Game.dieren; using Stap=island::Dieren::Stap;
    C.Time+=Dt;
    const bool Strokes=D.stap==Stap::Aai,Slurf=D.stap==Stap::Sprong && island::Dieren::Slurf(D.Wat()) && D.since>.62,Hops=(D.stap==Stap::Sprong && !Slurf) || D.stap==Stap::Eraf;      // Slurf: he sits on the end of her trunk
    if(Strokes || Hops) {
        // On his feet: one hand up against its side; and through the air.
        const auto& B=D.Onder(); const bool Low=island::Dieren::Van(D.Wat()).tall*B.scale<1.4;
        const FClip* Now=&Clips[int(Hops?EClip::Air:Low?EClip::Land:EClip::Wave)];
        const double Frame=Hops?C.Time*30.:Low?.30*Now->Frames+.5*FMath::Sin(C.Time*7.):.42*Now->Frames+1.6*FMath::Sin(C.Time*5.);
        const FVector Feet=At.GetLocation()-FVector(0.,0.,85.);
        Perform(C.Hero,Now,Frame,Dt,.16);
        Stand(C.Hero,FTransform(FRotator(0.,At.Rotator().Yaw-90.,0.),Feet),true);
        DierShow.Arms=0.; C.bAway=true;
        return true;
    }
    const double Aim=D.cheer>0.?1.:0.;
    DierShow.Arms+=(Aim-DierShow.Arms)*(1.-FMath::Exp(-6.*Dt));
    const double Arms=DierShow.Arms<.004?0.:DierShow.Arms;
    At.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*SeatHeight);
    Perform(C.Hero,&Clips[int(EClip::Ride)],C.Time*30.,Dt,.25);
    const bool Up=Arms>0. && C.Hero.Mix>=1.;
    if(Up) {
        const float Row=RowOf(Clips[int(EClip::Chute)],C.Time*30.);
        const float Sits=C.Hero.Rows[4],Sat=C.Hero.Rows[5],Was=FMath::Abs(DierShow.HisRow-Row)<4.f?DierShow.HisRow:Row;
        C.Hero.Rows[2]=Sits; C.Hero.Rows[3]=Sat; C.Hero.Rows[4]=Row; C.Hero.Rows[5]=Was; C.Hero.Rows[6]=float(Arms);
        DierShow.HisRow=Row;
        At.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*30.*Arms);
    }
    Stand(C.Hero,FTransform(FRotator(0.,-90.,0.))*At,true);
    if(Up) { const float Back=RowOf(Clips[int(EClip::Ride)],C.Time*30.); C.Hero.Rows[4]=C.Hero.Rows[5]=Back; }
    C.bAway=true;
    return true;
}
