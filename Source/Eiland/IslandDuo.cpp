#include "IslandDuo.h"

namespace island
{
namespace duo
{
namespace
{
constexpr double Pi=3.14159265358979;
double Lerp(double A,double B,double T) { return A+(B-A)*T; }
double Turned(double A,double B,double T) { return A+Round(B-A)*T; }
Dot Less(const Dot& A) { return {-A.x,-A.y,-A.z}; }
Dot Plus(const Dot& A,const Dot& B,double K=1.) { return {A.x+B.x*K,A.y+B.y*K,A.z+B.z*K}; }
// How far apart two stand who face each other, and how far each is to the left of the line between them; metres of the boy.
struct Apart { double far,aside; };
Apart Of2(EDuo What)
{
    switch(What) { case EDuo::Five: return {.66,.075}; case EDuo::Hug: return {.235,.052}; case EDuo::Duet: return {.60,0.}; default: return {.6,0.}; }
}
double Sways(double T) { return std::sin(Pi*T/Beat); }           // of a dance: there in a beat and back in the next
}

Dot BallAt(double T,const Spot& From,const Spot& To)
{
    const Dot A=Of(From,0.,.40,.86), B=Of(To,0.,.335,.80);
    const double Fly=Flight(std::hypot(To.x-From.x,To.y-From.y)), U=(T-Leaves)/Fly;
    if(U<=0.) {
        // In both hands: down to his belly, and out.
        const double Back=Soft(0.,.24,T)*(1.-Soft(.27,Leaves,T)), Out=Soft(.27,Leaves,T);
        return Of(From,0.,Lerp(.25,.40,Out)-.035*Back,Lerp(.76,.86,Out)-.05*Back);
    }
    if(U>=1.) { const double In=Soft(0.,.30,T-Leaves-Fly); return Of(To,0.,Lerp(.335,.25,In),Lerp(.80,.76,In)-.05*In*(1.-In)*4.); }
    Dot P=Between(A,B,U); P.z+=.5*9.81*Fly*Fly*U*(1.-U); return P;
}

void Places(EDuo What,double T,const Spot& A,const Spot& B,Spot& At,Spot& Bt)
{
    At=A; Bt=B;
    const double K=Soft(0.,Slides,T), Size=(A.tall+B.tall)*.5;
    double Dx=B.x-A.x,Dy=B.y-A.y; const double D=std::hypot(Dx,Dy); if(D>.02) { Dx/=D; Dy/=D; } else { Dx=std::cos(A.yaw); Dy=std::sin(A.yaw); }
    const double Mx=(A.x+B.x)*.5,My=(A.y+B.y)*.5;
    const auto Goes=[&](Spot& S,double X,double Y,double Yaw,double Part) { S.x=Lerp(S.x,X,Part); S.y=Lerp(S.y,Y,Part); S.yaw=Turned(S.yaw,Yaw,Part); };
    switch(What) {
    case EDuo::Five: case EDuo::Hug: case EDuo::Duet: {
        Apart P=Of2(What); if(What==EDuo::Five) P.far-=.20*Soft(.3,.9,std::fabs(A.z-B.z)); double Face=std::atan2(Dy,Dx);
        // Dancing they turn round each other, a step on every beat.
        if(What==EDuo::Duet) { const double N=std::max(0.,T-Slides)/(2.*Beat), Whole=std::floor(N); Face+=(Whole+Soft(.1,.9,N-Whole))*.62; }
        const double C=std::cos(Face),S=std::sin(Face),F=P.far*Size*.5,L=P.aside*Size, Sw=What==EDuo::Duet?.045*Size*Sways(T)*K:0.;
        // Left of A is (sin, -cos). They sway the same way in the world.
        Goes(At,Mx-C*F+S*L+S*Sw,My-S*F-C*L-C*Sw,Face,K); Goes(Bt,Mx+C*F-S*L+S*Sw,My+S*F+C*L-C*Sw,Face+Pi,K);
        break; }
    case EDuo::Selfie: {
        // Side by side, B at A's left, both to where A looked.
        const double L=.165*Size,C=std::cos(A.yaw),S=std::sin(A.yaw);
        Goes(At,Mx-S*L,My+C*L,A.yaw,K); Goes(Bt,Mx+S*L,My-C*L,A.yaw+.10,K);
        break; }
    case EDuo::Hands: {
        const double C=std::cos(A.yaw),S=std::sin(A.yaw), Left=(B.x-A.x)*S-(B.y-A.y)*C, Sg=Left<0.?-1.:1., L=Sg*.27*(A.tall+B.tall)*.5*1.75;
        Goes(Bt,A.x+S*L+C*.02,A.y-C*L+S*.02,A.yaw,K);
        break; }
    case EDuo::Piggyback: {
        const Dot P=Of(A,0.,-.165-.05*(B.tall-1.),0.); Goes(Bt,P.x,P.y,A.yaw,K);
        // He hops up behind him: over it, and down on his back.
        const double Up=A.z+.62*A.tall-.332*B.tall; Bt.z=Lerp(B.z,Up,Soft(.04,Slides,T))+.12*std::sin(Pi*Soft(0.,Slides+.05,T));
        break; }
    case EDuo::Ball: {
        // Where they are: only face to face.
        const double Face=std::atan2(Dy,Dx); At.yaw=Turned(A.yaw,Face,K); Bt.yaw=Turned(B.yaw,Face+Pi,K);
        break; }
    default: break;
    }
}

Hold Touch(EDuo What,double T,const Spot& Me,const Spot& You,bool bFirst)
{
    Hold H; const double Size=(Me.tall+You.tall)*.5;
    const Dot Ahead=Way(Me,0.,1.,0.), Up{0.,0.,1.};
    switch(What) {
    case EDuo::Five: {
        // As high as the lower one of them can reach with ease; whoever stands high above that goes down to it.
        const double Mine=Me.z+1.255*Me.tall,Yours=You.z+1.255*You.tall, Z=std::min(Mine,Yours)+.085*Soft(.15,.6,std::fabs(Mine-Yours));
        Dot M=Between(Of(Me,0.,0.,0.),Of(You,0.,0.,0.),Me.tall/(Me.tall+You.tall)); M.z=Z;
        // Swinging in from beside his ear, and off again a hand's breadth after the clap.
        const double On=.467, Off=T-On, Apart=Off<0.?.26*Soft(0.,.20,-Off):.10*Soft(.05,.22,Off);
        const Dot To=Way(Me,0.,1.,0.); M=Plus(M,To,-.010*Me.tall-Apart); M=Plus(M,Up,-.10*Soft(0.,.20,-Off));
        const double Far=Soft(.15,.8,std::fabs(Mine-Yours)); H.firm[1]=Soft(.27-.07*Far,.42,T)*(1.-Soft(.56+.12*Far,.86+.34*Far,T)); H.palm[1]=M; H.faces[1]=To; H.fingers[1]=Plus(Up,To,Off>0.?.15:-.25); H.curl[1]=.02; H.elbow[1]=You.z+.35<Me.z?Dot{.8,-.7,-.1}:Dot{.75,-.35,-.55};
        H.sinks=std::min(.32*Me.tall,std::max(0.,Me.z+.80*Me.tall-Z))*Soft(.04,.36,T)*(1.-Soft(.60,1.12,T));
        break; }
    case EDuo::Hug: {
        const double K=Soft(.42,.72,T)*(1.-Soft(2.1,2.42,T)), HighMe=Me.z+.80*Me.tall,HighYou=You.z+.80*You.tall;
        H.sinks=std::min(.30*Me.tall,std::max(0.,HighMe-HighYou-.02))*Soft(.08,.55,T)*(1.-Soft(2.25,2.7,T));
        const double Lower=You.tall>Me.tall || You.z>Me.z?std::max(0.,HighYou-HighMe-.02):0.;      // the other one comes down to me by so much
        Spot Y=You; Y.z-=Lower;
        // My right arm goes over a left shoulder to between the blades, my left one under an arm.
        const double Pat=1.05<T && T<1.9?std::max(0.,std::sin(2.*Pi*(T-1.05)/.283-.8))*.028:0.;
        H.firm[0]=H.firm[1]=K;
        H.palm[1]=Of(Y,.050,-.045-Pat,.865); H.palm[0]=Of(Y,-.045,-.072,.700);
        H.faces[1]=Way(You,-.15,.95,0.); H.faces[0]=Way(You,.15,.95,.05);
        H.fingers[1]=Way(You,-.75,0.,-.55); H.fingers[0]=Way(You,.90,0.,.25);
        H.curl[0]=H.curl[1]=.12; H.elbow[1]={.9,-.1,.05}; H.elbow[0]={.7,-.3,-.6};
        H.tips=6.*K;
        break; }
    case EDuo::Duet: {
        Dot M=Between(Of(Me,0.,0.,.80),Of(You,0.,0.,.80)); { const double Lower=std::min(Me.z+.80*Me.tall,You.z+.80*You.tall); M.z=std::min(M.z,Lower+.09); } const double K=Soft(.12,.45,T), Sw=Sways(T);
        for(int e=0;e<2;e++) {
            // His left hand holds the right one of the other. One pair goes up while the other goes down.
            const double Sg=e?-1.:1., Pair=bFirst?Sg:-Sg;
            const Dot Side=Way(Me,Sg,0.,0.);
            Dot P=Plus(M,Side,(.185+.015*std::cos(2.*Pi*T/Beat))*Size); P.z+=(.085*Pair*Sw+.018*std::cos(2.*Pi*T/Beat))*Size;
            // One palm lies on the other: A's hands on top.
            H.palm[e]=Plus(P,Up,bFirst?.014:-.014); H.faces[e]=Plus(bFirst?Less(Up):Up,Side,.12); H.fingers[e]=Plus(Ahead,Side,bFirst?-.35:-.35);
            H.firm[e]=K; H.curl[e]=.46;
            H.sinks=std::min(.22*Me.tall,std::max(0.,Me.z+.80*Me.tall-M.z-.06))*K;
        }
        break; }
    case EDuo::Hands: {
        // Which of my hands is on the side of the other one.
        const double C=std::cos(Me.yaw),S=std::sin(Me.yaw), Left=(You.x-Me.x)*S-(You.y-Me.y)*C; const int e=Left>0.?0:1;
        const double Mine=Me.z+.525*Me.tall,Yours=You.z+.525*You.tall;
        Dot P=Between(Of(Me,e?-.13:.13,0.,0.),Of(You,e?.13:-.13,0.,0.)); P.z=std::max(std::min(Mine,Yours),std::max(Mine,Yours)-.055);
        // It swings with where they are on the way, so that it does so on both sides alike.
        const Spot& Leads=bFirst?Me:You; const double Goes=Leads.x*std::cos(Leads.yaw)+Leads.y*std::sin(Leads.yaw), Swing=std::sin(Goes*2.*Pi/1.7);
        P=Plus(P,Ahead,(.03+.075*Swing)*Size); P.z+=.030*Swing*Swing*Size;
        const Dot To=Way(Me,e?-1.:1.,0.,0.);
        H.firm[e]=Soft(.10,.42,T); H.palm[e]=Plus(P,To,-.013); H.faces[e]=To; H.fingers[e]=Plus(Less(Up),Ahead,.35+.5*Swing); H.curl[e]=.50; H.elbow[e]={.30,-1.,-.05};
        break; }
    case EDuo::Piggyback: {
        const double K=Soft(.16,.40,T);
        for(int e=0;e<2;e++) {
            const double Sg=e?-1.:1.;
            if(bFirst) { H.palm[e]=Of(Me,Sg*.155,.075,.545); H.faces[e]=Way(Me,-Sg*.25,-.15,.95); H.fingers[e]=Way(Me,-Sg*.35,1.,.1); H.curl[e]=.40; H.elbow[e]={.45,-1.,-.05}; }
            else { H.palm[e]=Of(You,Sg*(e?.030:.045),e?.235:.215,e?.790:.765); H.faces[e]=Way(You,-Sg*.2,-1.,0.); H.fingers[e]=Way(You,-Sg*.9,.1,-.45); H.curl[e]=.35; H.elbow[e]={.8,-.2,-.35}; }
            H.firm[e]=K;
        }
        break; }
    case EDuo::Ball: {
        const Spot& From=bFirst?Me:You; const Spot& To=bFirst?You:Me; const double Fly=Flight(std::hypot(To.x-From.x,To.y-From.y)), Comes=Leaves+Fly;
        const double K=bFirst?Soft(0.,.13,T)*(1.-Soft(Leaves-.02,Leaves+.10,T)):Soft(Comes-.30,Comes-.03,T);
        const Dot P=bFirst?BallAt(std::min(T,Leaves),From,To):BallAt(std::max(T,Comes),From,To);
        const double Open=bFirst?0.:.075*(1.-Soft(Comes-.10,Comes,T));                  // his hands are wide, and close round it
        for(int e=0;e<2;e++) {
            const double Sg=e?-1.:1.; const Dot Side=Way(Me,Sg,0.,0.);
            H.palm[e]=Plus(P,Side,(BallSize+.004)+Open); H.faces[e]=Plus(Less(Side),Ahead,bFirst?.25*Soft(.27,Leaves,T):-.05); H.fingers[e]=Plus(Ahead,Up,.35); H.firm[e]=K; H.curl[e]=.16; H.elbow[e]={.85,-.3,-.35};
        }
        break; }
    case EDuo::Swing: {
        // Against the back of whoever sits on it, for as long as that is within his reach.
        if(!bFirst) break;
        const double Reach=(Way(Me,0.,1.,0.).x*(You.x-Me.x)+Way(Me,0.,1.,0.).y*(You.y-Me.y))/Me.tall-.12*You.tall/Me.tall, K=Soft(.12,.20,Reach)*(1.-Soft(.31,.42,Reach))*Soft(.08,.22,T)*(1.-Soft(.80,1.0,T));
        for(int e=0;e<2;e++) { const double Sg=e?-1.:1.; H.palm[e]=Of(You,Sg*.075,-.125,.62); H.faces[e]=Way(You,0.,1.,0.); H.fingers[e]=Way(You,Sg*.18,.1,1.); H.firm[e]=K; H.curl[e]=.05; }
        H.sinks=std::min(.24*Me.tall,std::max(0.,Me.z+.70*Me.tall-You.z-.62*You.tall))*Soft(.02,.24,T)*(1.-Soft(.85,1.2,T));      // down to a little one
        break; }
    case EDuo::Selfie: {
        const double K=Soft(.22,.55,T)*(1.-Soft(2.75,3.1,T));
        // B's right arm lies round A's shoulders. Their heads lean to each other.
        H.tips=(bFirst?1.:-1.)*K*5.;
        if(!bFirst) {
            const double Far=std::min(1.,std::max(0.,(You.tall/Me.tall-1.)/.28));       // round somebody bigger his arm does not go all the way
            H.palm[1]=Of(You,-.125+.17*Far,-.045-.03*Far,.925-.19*Far); H.faces[1]=Way(You,.45,.25,-.85); H.fingers[1]=Way(You,-.9,.35,-.25); H.firm[1]=K; H.curl[1]=.25; H.elbow[1]={.1,-.55,-.85}; }
        break; }
    default: break;
    }
    return H;
}
}
}
