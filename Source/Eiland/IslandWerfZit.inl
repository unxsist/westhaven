// At a window of the plane, in front with the wheel, or up in the crane: he sits, and his arms go up when it rolls right over. Part of IslandCast.cpp.
bool AIslandPilot::SeatAtWerf(double Dt)
{
    FTransform At;
    if(!WerfSeat(At)) return false;
    auto& C=Cast2; auto& S=WerfShow; const auto& W=Game.werf;
    C.Time+=Dt;
    const bool Space=Game.space.Hidden(),Wheel=!Space && W.on!=Werf::Window && W.on!=Werf::Scooped && W.on!=Werf::Plons && W.on!=Werf::Eend && W.on!=Werf::Zoef;
    const double Aim=Space?(Game.space.Weightless() || (Game.space.stage==Spaceport::Rising && Game.space.height<90.)?1.:0.):W.on==Werf::Scooped || (W.on==Werf::Plons && W.redding.t>W.redding.Slides-.5 && W.redding.t<W.redding.Leaps+.5) || (W.on==Werf::Zoef && W.zwaai.Flies() && W.zwaai.Tricky(W.zwaai.t)>.25) || (W.on==Werf::Eend && ((W.jachten.t>Jachten::Rolls-.4 && W.jachten.t<Jachten::Foams) || W.jachten.t>Jachten::Lowers-1.))?1.:W.on==Werf::Window && (W.jet.rolls>0. || (W.jet.leg==Werf::Jet::Up && W.jet.at.z>4. && W.jet.at.z<40.))?1.:0.;
    S.Arms+=(Aim-S.Arms)*(1.-FMath::Exp(-6.*Dt));
    const double Arms=S.Arms<.004?0.:S.Arms;
    At.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*SeatHeight);
    Perform(C.Hero,&Clips[int(Wheel?EClip::Drive:EClip::Ride)],C.Time*30.,Dt,.25);
    const bool Up=Arms>0. && C.Hero.Mix>=1.;
    if(Up) {
        const float Row=RowOf(Clips[int(EClip::Chute)],C.Time*30.);
        const float Sits=C.Hero.Rows[4],Sat=C.Hero.Rows[5],Was=FMath::Abs(S.HisRow-Row)<4.f?S.HisRow:Row;
        C.Hero.Rows[2]=Sits; C.Hero.Rows[3]=Sat; C.Hero.Rows[4]=Row; C.Hero.Rows[5]=Was; C.Hero.Rows[6]=float(Arms);
        S.HisRow=Row;
        At.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*30.*Arms);
    }
    Stand(C.Hero,FTransform(FRotator(0.,-90.,0.))*At,true);
    if(Up) { const float Back=RowOf(Clips[int(EClip::Ride)],C.Time*30.); C.Hero.Rows[4]=C.Hero.Rows[5]=Back; }
    C.bAway=true;
    return true;
}
