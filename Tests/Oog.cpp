// His eyes are in his own head: in every ride with a place for his eyes (IslandCabins.inl) the picture begins where his drawn head is. Behind it he looks at
// his own back, before it he sits in the windscreen. Without the engine. 
// Oog all: says it of every ride, not only of the wrong ones. Oog eyes: where his head is, for Tools/wagens/ogen.py.
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandHouse.inl"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include "IslandSeat.h"
#include <cstdio>
#include <cstring>
#include "IslandZit.inl"
#include "IslandWagensStand.inl"
using namespace alive;

struct Row { const char* Id; double X,Y,Z; bool Wheel,Up; double Back; };
static const Row Seats[]={
#include "IslandSeats.inl"
};
namespace island { namespace seat {
static const Cabin Rows[]={
#include "IslandCabins.inl"
};
} }
int main(int n,char** v)
{
    const bool all=n>1 && !std::strcmp(v[1],"all"),tell=n>1 && !std::strcmp(v[1],"eyes"); int bad=0,rides=0,sat=0;
    for(const island::seat::Cabin& c:island::seat::Rows) {
        const Row* r=nullptr; for(const Row& s:Seats) if(!std::strcmp(s.Id,c.id)) r=&s;
        if(!r || c.own) continue;                             // with a model of its inside he is put round his own eyes (IslandSeatShow.cpp)
        FSaddle s; s.X=r->X; s.Y=r->Y; s.Z=r->Z; s.Back=r->Back; s.bUp=r->Up;
        const FGrasp* h=r->Wheel?GraspOf(c.id,nullptr):nullptr; const EFeet how=r->Up?FeetOf(c.id):EFeet::None;
        FSeated sits; FStands stands; static FBody b; FStance st;
        for(int i=0;i<60;i++) { Read(r->Up?EClip::Idle:r->Wheel?EClip::Drive:EClip::Ride,0.,st); sits.Feel(0.,0.,0.,1./60.); if(h || r->Up) sits.Sit(h,s,0.,0.,1./60.,st,b); else FSeated::All(st,b); if(how!=EFeet::None) stands.Stand(how,8.,0.,false,-1.,0.,0.,1./60.,st,b); }
        // The bone of the head is where it turns on his neck: his eyes are 13 cm above that and 9 cm before it.
        const FVector3f e=b.P[B::Head]+b.G[B::Head].RotateVector(FVector3f(0.f,9.f,13.f));
        const double k=s.Back/57.29578,ahead=double(e.Y),up=double(e.Z)-(s.bUp?0.:double(IslandHero::SeatHeight));
        const double x=s.X+.01*(ahead*std::cos(k)-up*std::sin(k)),y=s.Y-.01*double(e.X),z=s.Z+.01*(up*std::cos(k)+ahead*std::sin(k));
        if(tell) { std::printf("%s %.3f %.3f %.3f\n",c.id,x,y,z); continue; }
        const double dx=c.eye.x-x,dy=c.eye.y-y,dz=c.eye.z-z; ++rides;
        const bool within=dx>=-.10 && dx<=.22 && std::abs(dy)<=.10 && dz>=-.16 && dz<=.24;
        // Or he sits up and looks over it, because a wheel, a paddle or a rim stood in the middle of the picture: then his own neck (9 cm
        // behind his eyes and 16 below them), which has no head on it for him, must be behind the lens or 60 degrees down: the picture ends at 45.
        const double neck=-dx-.09,under=dz+.16; const bool over=dz>=.0 && dz<=.6 && dx>=-.42 && dx<=.10 && std::abs(dy)<=.32 && (neck<=0. || under>=neck*1.73);
        const bool wrong=!within && !over; bad+=wrong; sat+=!within && over;
        if(wrong || all) std::printf("%-15s his head is at %5.2f %5.2f %5.2f, his eyes look from %+4.0f cm ahead, %+4.0f to the right, %+4.0f up of that%s\n",c.id,x,y,z,100.*dx,100.*dy,100.*dz,wrong?"  <<":"");
    }
    if(tell) return 0;
    std::printf("%s: %d of %d rides, his eyes are not in his head; in %d he looks over it\n",bad?"FAIL":"PASS",bad,rides,sat); return bad!=0;
}
