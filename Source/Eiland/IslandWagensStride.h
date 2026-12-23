#pragma once
// Where a roller skate is in the stroke: the boots of the model (IslandWagensShow.cpp) and his feet in them (IslandWagensStand.inl) both ask it here.
#include <algorithm>
#include <cmath>
namespace island::wagen
{
struct Stride { double x=0.,y=0.,z=0.,yaw=0.,tip=0.; };          // metres ahead, away from the middle and up of where it stands at rest; radians, toes out and toes down
inline double BeatOf(double time) { return time*.92-std::floor(time*.92); }      // strokes left and right together, a little under one a second; from the clock, so that everybody who looks has the same
inline double PushOf(double speed,double gas) { const double u=std::clamp((std::abs(speed)-.4)/2.6,0.,1.); return u*u*(3.-2.*u)*(.18+.82*std::clamp(gas,0.,1.)); }
// beat: 0 to 1; the left one pushes in the first half, the right one in the second. push: how wide, 0 to 1. side: -1 left, +1 right.
inline Stride StrideOf(double beat,double push,int side)
{
    double u=side<0?beat:beat+.5; u-=std::floor(u);
    const auto ease=[](double t) { t=std::clamp(t,0.,1.); return t*t*t*(t*(t*6.-15.)+10.); };
    // Out to the side and back over the floor; then up, and in again under him; then it glides until it is its turn.
    const double out=u<.46?ease(u/.46):1.-ease((u-.46)/.34),air=u>.46 && u<.80?ease((u-.46)/.10)*ease((.80-u)/.10):0.;
    const double ahead=u<.46?.07-.30*ease(u/.46):-.23+.30*ease((u-.46)/.38);
    return {push*ahead,push*.205*out,push*.10*air,push*(.10+.42*out),push*.34*air};
}
}
