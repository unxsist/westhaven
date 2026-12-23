// What his hands do with the animals, for IslandAlive.cpp (HandsBusy, one line before `A.Hands.Do`): the apple lies on his open palm, the egg between
// both hands, and whom he strokes gets a hand on its head, or against its side when it is much taller than he is.
namespace alive
{
inline void DierHanden(const island::Game& G,const FTransform& Body,FHandsWant& W)
{
    const auto& D=G.dieren; if(!W.bFree || !D.awake || D.Busy()) return;
    if(D.appel>0. && !G.airborne) { W.Holds=EHolds::Flat; W.Bite=9.; if(D.Reikt()) { W.Out=1.f; W.Up=float(D.hoogte*100.); } }
    if(D.Held()) { W.bPush=true; W.High=96.f; W.Face[0]=W.Face[1]=27.f; return; }
    if(D.petting<=.12 || D.pats<0) return;
    double High=1.; D.Geaaid(&High); const island::dino::V3 K=D.Kop(); const FVector To=Body.InverseTransformPosition(FVector(K.x,K.y,K.z)*100.);
    if(To.Y>10. && To.Y<82. && FMath::Abs(To.X)<45. && To.Z>12. && To.Z<128.) { W.bPat=true; W.bFlank=false; W.Spot=FVector3f(To); }
    else if(High>=1.1) { W.bPat=W.bFlank=true; W.Spot=FVector3f(-12.f,float(FMath::Clamp(D.Langszij()*100.,18.,46.)),float(FMath::Clamp(High*62.,60.,104.))); }
}
}
