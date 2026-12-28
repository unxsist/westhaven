// Who is on the square on the day of a match: they queue for a ticket and for chips, take a picture at the plinth, children hop and wave at the coach.
void FIslandBuilder::StadiumFolk()
{
    using IslandTown::EDo;
    if(!KitMesh(stadionbouw::Kit,TEXT("Halo"),true)) return;
    const EFigure Big=EFigure::Town, Small=EFigure::Kids; int Nth=17;
    const auto Here=[&](EFigure Set,double X,double Y,double Heading,EDo Act) {
        const int Index=Pawn->AddFolk(Set,Nth++,X,Y,Ground+.05,Heading,0.,true); Pawn->Folk[Index].bDeck=true; Pawn->Busy(Index,int(Act));
    };
    // The two queues for chips and ice cream, with somebody who has his already. The other half of the counter is free for him.
    for(double Y:{-66.,38.5}) { Here(Big,at::SX(662.6),Y+1.2,180.,EDo::Point); Here(Small,at::SX(663.7),Y+1.4,178.,EDo::Hop); Here(Big,at::SX(664.9),Y+1.1,182.,EDo::Phone); Here(Small,at::SX(662.5),Y+2.9,-60.,EDo::Eat); Here(Big,at::SX(664.1),Y+3.9,-140.,EDo::Eat); }
    // Tickets.
    Here(Big,at::SX(663.6),at::SY(-36.),180.,EDo::Talk); Here(Small,at::SX(664.7),at::SY(-35.7),180.,EDo::Stand); Here(Big,at::SX(663.6),at::SY(-54.),180.,EDo::Stand); Here(Small,at::SX(663.8),at::SY(-52.9),150.,EDo::Hop); Here(Big,at::SX(663.7),at::SY(62.),180.,EDo::Talk);
    // His plinth: a family and somebody who takes the picture.
    Here(Big,at::SX(666.4),at::SY(-47.2),20.,EDo::Point); Here(Small,at::SX(666.2),at::SY(-48.4),0.,EDo::Cheer); Here(Big,at::SX(664.6),at::SY(-49.6),20.,EDo::Photo); Here(Small,at::SX(672.),at::SY(-46.6),-150.,EDo::Wave);
    // The coach: they wait for the players, hands up.
    Here(Small,at::SX(662.),at::SY(-18.4),-90.,EDo::Wave); Here(Small,at::SX(663.4),at::SY(-18.3),-92.,EDo::Hop); Here(Big,at::SX(664.9),at::SY(-18.2),-88.,EDo::Clap); Here(Small,at::SX(666.3),at::SY(-18.4),-95.,EDo::Cheer); Here(Big,at::SX(667.8),at::SY(-18.3),-100.,EDo::Photo);
    // On the football of stones they sing already.
    for(int k=0;k<6;k++) { const double A=k*UE_DOUBLE_PI/3.; Here(k%2?Small:Big,at::SX(669.)+3.2*FMath::Cos(A),48.+3.2*FMath::Sin(A),FMath::RadiansToDegrees(A)+180.,k%3==0?EDo::Dance:k%3==1?EDo::Cheer:EDo::Clap); }
    // Round the cage they cheer for whoever plays in it.
    Here(Small,at::SX(671.3),at::SY(21.6),180.,EDo::Cheer); Here(Small,at::SX(671.2),at::SY(28.2),-170.,EDo::Hop); Here(Big,at::SX(671.7),at::SY(29.4),-160.,EDo::Clap); Here(Small,at::SX(662.7),at::SY(22.6),10.,EDo::Wave); Here(Small,at::SX(662.8),at::SY(26.8),-5.,EDo::Cheer);
    // By the bicycles.
    Here(Big,at::SX(670.4),at::SY(-71.9),-90.,EDo::Talk); Here(Small,at::SX(671.5),at::SY(-71.6),-150.,EDo::Hop); Here(Big,at::SX(671.6),at::SY(69.8),90.,EDo::Phone);
    // And by the turnstiles.
    Here(Big,at::SX(672.2),at::SY(-13.8),15.,EDo::Stand); Here(Small,at::SX(672.4),at::SY(-16.2),0.,EDo::Hop); Here(Big,at::SX(672.),at::SY(14.6),-10.,EDo::Phone); Here(Small,at::SX(672.6),at::SY(17.),0.,EDo::Wave);
}
