#pragma once

// Two at once: a high five, a hug, dancing with both hands held, hand in hand, a piggyback, throwing and catching, pushing a swing, a
// picture together. Who, what and when comes from IslandSamen*; here is where each of them stands and where every hand has to be, worked
// out from nothing but the two places and the time. So both PCs draw the same, and two hands that hold each other are always really together.
// No engine types. Metres and radians in the world: x and y over the ground, z up, a yaw of 0 looks along +x and turns towards +y (his right).
#include <algorithm>
#include <cmath>

namespace island
{
enum class EDuo : unsigned char { None, Five, Hug, Duet, Hands, Piggyback, Ball, Swing, Selfie, Count };

namespace duo
{
struct Spot { double x=0.,y=0.,z=0.,yaw=0.,tall=1.; };         // tall: how many times as big as the boy (his father is 1.28)
struct Dot { double x=0.,y=0.,z=0.; };
inline double Soft(double a,double b,double t) { t=(t-a)/(b-a); t=t<0.?0.:t>1.?1.:t; return t*t*(3.-2.*t); }
inline double Round(double a) { while(a>3.14159265358979) a-=6.28318530717959; while(a<-3.14159265358979) a+=6.28318530717959; return a; }
inline Dot Of(const Spot& S,double Left,double Ahead,double Up)         // a place on somebody, in metres of the boy
{
    const double C=std::cos(S.yaw),N=std::sin(S.yaw); Left*=S.tall; Ahead*=S.tall;
    return {S.x+C*Ahead+N*Left,S.y+N*Ahead-C*Left,S.z+Up*S.tall};
}
inline Dot Way(const Spot& S,double Left,double Ahead,double Up) { Spot O=S; O.x=O.y=O.z=0.; O.tall=1.; return Of(O,Left,Ahead,Up); }
inline Dot Between(const Dot& A,const Dot& B,double Part=.5) { return {A.x+(B.x-A.x)*Part,A.y+(B.y-A.y)*Part,A.z+(B.z-A.z)*Part}; }

constexpr double Slides=.35;                                   // seconds in which both go to their places
constexpr double Beat=.6;                                      // of a dance: a hundred a minute
constexpr double Leaves=.40;                                   // a ball leaves the hands of whoever throws
constexpr double BallSize=.105;                                // its radius

// How long it lasts by itself; 0 = until one of them lets go.
inline double Long(EDuo What)
{
    switch(What) { case EDuo::Five: return 1.2; case EDuo::Hug: return 2.8; case EDuo::Selfie: return 3.2; case EDuo::Swing: return 1.45; default: return 0.; }
}
// The seconds at which something happens (a clap, a squeeze, a hop on the beat, the click of the camera): sound, sparks and a trembling
// controller belong there, on both sides. Below zero: no more.
inline double Moment(EDuo What,int N)
{
    if(N<0) return -1.;
    switch(What) {
    case EDuo::Five: return N==0?.467:-1.;
    case EDuo::Hug: return N==0?.72:-1.;
    case EDuo::Duet: return N*Beat;
    case EDuo::Ball: return N==0?Leaves:-1.;                    // and it is caught at Leaves+Flight
    case EDuo::Swing: return N==0?.27:-1.;
    case EDuo::Selfie: return N<3?.7+.6*N:N==3?2.5:-1.;          // three beeps, and the click
    default: return -1.;
    }
}
// How long a ball is on its way over so many metres, and where it is: T from the moment that the throw began.
inline double Flight(double Metres) { return .34+.105*std::min(12.,Metres); }
Dot BallAt(double T,const Spot& From,const Spot& To);

// Where both of them stand at time T, from where they stood when it began. A is whoever asked. With Hands and Piggyback A goes where he
// goes himself (give his place of now), and only B follows from it; give B's place of the beginning every time: it says on which side he walks.
void Places(EDuo What,double T,const Spot& A,const Spot& B,Spot& At,Spot& Bt);

// The hands of one of them. Me and You: as they are drawn now. bFirst: he is A (or he who throws).
struct Hold
{
    double firm[2]={0.,0.};                                     // left, right: 0 = as the movement has it, 1 = the palm really is there
    Dot palm[2],faces[2],fingers[2];                            // the middle of the palm, what it looks at, and where the fingers point
    double curl[2]={0.,0.};                                     // 0 flat, 1 a fist
    Dot elbow[2]={{.75,-.3,-.55},{.75,-.3,-.55}};               // which way his elbow points, in his own space: out to its side, ahead, up
    double sinks=0.;                                            // metres that he goes down through his knees, to be as high as the other one
    double nods=0.,tips=0.;                                     // degrees: his head forward, and to his left
};
Hold Touch(EDuo What,double T,const Spot& Me,const Spot& You,bool bFirst);
}
}
