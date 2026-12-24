// He falls on his belly with arms and legs wide, his back to the lens; E or space turns him head over heels.
bool AIslandPilot::SeatInEarth(double Dt)
{
    const auto Of=[](const Aarde::V& P) { return FVector(P.x,P.y,P.z); }; const auto& Q=Game.werf.aarde; auto& S=WerfShow.Diep; auto& C=Cast2; if(Game.werf.on!=Werf::Earth) return false;
    C.Time+=Dt; const auto B=Q.Body(); const FVector At=Of(B.at),Ahead=Of(B.ahead),Up=Of(B.up); FTransform Place; EClip Which=EClip::Fall;
    if(!Q.Inside()) {
        const double Yaw=Aarde::Ends[Q.out>=0.?1-FMath::Max(0,Q.from):FMath::Max(0,Q.from)].yaw; Which=EClip::Air; Place=FTransform(FQuat(FVector::UpVector,Yaw),At*100.); S.Lean=S.Nod=0.;
    } else {
        const double K=1.-FMath::Exp(-7.*Dt); S.Lean+=(FMath::Clamp(Q.vr*.11,-.6,.6)-S.Lean)*K; S.Nod+=(FMath::Clamp(Q.vu*.09,-.5,.5)-S.Nod)*K;
        const FQuat Turn=FRotationMatrix::MakeFromXZ(Up,-Ahead).ToQuat()*FQuat(FVector::UpVector,S.Lean*.7)*FQuat(FVector::ForwardVector,-S.Lean)*FQuat(FVector::RightVector,-S.Nod-2.*PI*Q.Turned());
        Place=FTransform(Turn,(At-Turn.GetUpVector()*.65)*100.);
    }
    Perform(C.Hero,&Clips[int(Which)],C.Time*30.,Dt,.22); Stand(C.Hero,FTransform(FRotator(0.,-90.,0.))*Place,true); C.bAway=true; return true;
}

// He lies on the wind: on his belly with arms and legs wide, and leans into where he goes; space turns him head over heels. When it blows him out he stands up straight.
bool AIslandPilot::SeatInWind(double Dt)
{
    const auto& Q=Game.werf.wind; auto& S=WerfShow.Waait; auto& C=Cast2; if(Game.werf.on!=Werf::Blown) return false;
    C.Time+=Dt; const FVector At(Q.at.x,Q.at.y,Q.at.z); const bool bLies=Q.Floats() && Q.shot<0.; const double K=1.-FMath::Exp(-6.*Dt),Ahead=Q.v.x*FMath::Cos(Q.yaw)+Q.v.y*FMath::Sin(Q.yaw),Aside=Q.v.y*FMath::Cos(Q.yaw)-Q.v.x*FMath::Sin(Q.yaw);
    S.Lean+=(FMath::Clamp(Aside*.14,-.6,.6)-S.Lean)*K; S.Nod+=(FMath::Clamp(Ahead*.10-Q.v.z*.06,-.5,.5)-S.Nod)*K;
    const double T=Game.time; const FQuat Turn=FQuat(FVector::UpVector,Q.yaw)*(bLies?FQuat(FVector::ForwardVector,S.Lean+.05*FMath::Sin(T*2.7))*FQuat(FVector::RightVector,S.Nod+.05*FMath::Sin(T*3.3+1.)-2.*PI*Q.Turned()):FQuat::Identity);
    const FTransform Place(Turn,(At-Turn.GetUpVector()*(bLies?.65:.9))*100.);
    Perform(C.Hero,&Clips[int(bLies?EClip::Fall:EClip::Air)],C.Time*30.,Dt,.25); Stand(C.Hero,FTransform(FRotator(0.,-90.,0.))*Place,true); C.bAway=true; return true;
}

// At a window of the plane, in front with the wheel, or up in the crane: he sits, and his arms go up when it rolls right over. Part of IslandCast.cpp.
bool AIslandPilot::SeatAtWerf(double Dt)
{
    if(Game.werf.on==Werf::Earth) return SeatInEarth(Dt);
    if(Game.werf.on==Werf::Blown) return SeatInWind(Dt);
    FTransform At;
    if(!WerfSeat(At)) return false;
    auto& C=Cast2; auto& S=WerfShow; const auto& W=Game.werf;
    C.Time+=Dt;
    const bool Space=Game.space.Hidden(),Wheel=!Space && W.on!=Werf::Window && W.on!=Werf::Scooped && W.on!=Werf::Plons && W.on!=Werf::Eend && W.on!=Werf::Zoef && W.on!=Werf::Draak;
    const double Aim=Space?(Game.space.Weightless() || (Game.space.stage==Spaceport::Rising && Game.space.height<90.)?1.:0.):W.on==Werf::Scooped || (W.on==Werf::Plons && W.redding.t>W.redding.Slides-.5 && W.redding.t<W.redding.Leaps+.5) || (W.on==Werf::Draak && W.roei.paired<1.1) || (W.on==Werf::Zoef && W.zwaai.Flies() && W.zwaai.Tricky(W.zwaai.t)>.25) || (W.on==Werf::Eend && ((W.jachten.t>Jachten::Rolls-.4 && W.jachten.t<Jachten::Foams) || W.jachten.t>Jachten::Lowers-1.))?1.:W.on==Werf::Window && (W.jet.rolls>0. || (W.jet.leg==Werf::Jet::Up && W.jet.at.z>4. && W.jet.at.z<40.))?1.:0.;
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
