// How he sits, without the engine: in every ride his hands on the wheel, the bars or the stick of that model, all the way round, and never a jump.
//   Zit                                     the test
//   Zit bones <id> <steers> <gas> <file>    his bones in that ride, for rit/zit.py
//   Zit guest <id> <body> <place> <file>    those of a second one in it, for rit/twee.py
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandHouse.inl"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "IslandZit.inl"
using namespace alive;

struct Row { const char* Id; double X,Y,Z; bool Wheel,Up; double Back; };
static const Row Seats[]={
#include "IslandSeats.inl"
};
static bool SaddleOf(const char* id,FSaddle& s,bool& wheel,bool& up)
{
    for(const Row& r:Seats) if(!std::strcmp(r.Id,id)) { s={r.X,r.Y,r.Z,r.Back,r.Up}; wheel=r.Wheel; up=r.Up; return true; }
    if(!std::strcmp(id,"Botsauto")) { s=FSaddle(); wheel=true; up=false; return true; }      // at the fair: measured from where he sits
    const auto* f=island::FittingOf(id); if(!f || !island::Fitting::Has(f->seat)) return false;
    s={f->seat[0]+.05,f->seat[1],f->seat[2]-.10,8.}; wheel=true; up=false; return true;
}
// A second one in it, and how he sits: false where there is no room.
static bool GuestOf(const char* id,const char* body,int place,FGuestPlace& g,FSaddle& own,FSaddle& s)
{
    bool wheel=false,up=false; if(!SaddleOf(id,own,wheel,up) && !SaddleOf(body,own,wheel,up)) return false;
    const double d[4]={own.X,own.Y,own.Z,own.Back}; if(!GuestPlaceOf(id,body,d,up,place,g)) return false;
    s={g.X,g.Y,g.Z,g.Back,g.How==EGuest::Stands}; return true;
}
static void Seated(const FGuestPlace& g,double at,FStance& st)
{
    Read(g.How==EGuest::Stands?EClip::Idle:EClip::Ride,at*30.,st);
    if(g.How==EGuest::Sits) { static FStance under; Read(EClip::Drive,0.,under); Legs(st,under); }
}
// GROOT=1.28: how big whoever sits beside him is; HELD=1.28: he himself (for the drawings).
static double Env(const char* name) { const char* e=std::getenv(name); return e?std::atof(e):1.; }
// Ten seconds in a ride: how far his hands are off at most, and the greatest leap of a bone.
struct Told { double Far=0.,Leap=0.,When=0.,Off=0.,Bend=0.,Slide=0.,Hinge=0.,Step=0.,Beside=0.,Across=0.; int Limb=0; };
// What he holds has to run through his closed fist, and not under his wrist: in the bones of his fingers. How far it is from the middle
// of his fist (centimetres), and how much aslant it lies across the row of his knuckles (degrees). Of what turns only a wheel is measured.
static void Clasps(const FGrasp& h,const FSaddle& s,const FBody& b,int e,double& beside,double& across)
{
    const int In1=e?B::In1R:B::In1L,In2=e?B::In2R:B::In2L,Pi1=e?B::Pi1R:B::Pi1L,Pi2=e?B::Pi2R:B::Pi2L,H=e?B::HandR:B::HandL;
    // Between the knuckles and the second row, and from there back to the palm as far as a fist is deep.
    FVector3f row=b.P[In1]-b.P[Pi1]; row.Normalize(); const FVector3f knuckles=(b.P[In1]+b.P[Pi1])*.5f,second=(b.P[In2]+b.P[Pi2])*.5f; FVector3f back=b.P[H]-knuckles; back=back-row*(back|row); back.Normalize();
    const FVector3f mid=(knuckles+second)*.5f+back*1.8f; FVector3f at,along;
    if(h.Kind==EGrasp::Wheel) {
        const double t=FMath::DegreesToRadians(double(h.Tilt)); FVector3f axis=FSeated::Along(s,-std::cos(t),0.,std::sin(t)); axis.Normalize();
        const FVector3f hub=FSeated::Into(s,h.X,h.Y,h.Z); FVector3f out=mid-hub; out=out-axis*(out|axis); out.Normalize(); at=hub+out*float(h.R*100./s.Big); along=axis^out;
    } else { const auto g=FSeated::Real(h,s,e,0.); at=g.At; along=g.Thumb; }
    along.Normalize(); FVector3f off=mid-at; beside=double((h.Kind==EGrasp::Wheel?off:off-along*(off|along)).Size()); across=std::acos(std::min(1.,std::fabs(double(along|row))))*57.3;
}
static Told Ride(const FGrasp& h,const FSaddle& s,bool up)
{
    FSeated sits; Told r; FBody was,older; int have=0;
    for(double t=0.;t<10.;t+=1./60.) {
        FStance st; static FBody b; Read(up?EClip::Idle:EClip::Drive,t*30.,st);
        const double steer=t<1.?0.:t<2.?1.:t<3.5?-1.:std::sin(t*5.);
        // The last seconds: full gas and turbo over bumps, from one bend into the other.
        if(t<6.) sits.Feel(t>4.&&t<4.05?-60.:3.*std::sin(t),steer*7.,t>5.&&t<5.04?40.:0.,1./60.);
        else sits.Feel(t<8.?20.:-14.*std::sin(t*3.),steer*13.,30.*std::sin(t*17.)*(std::sin(t*5.)>0.),1./60.);
        sits.Rolled=t*4.; sits.Sit(&h,s,steer,t>1.,1./60.,st,b); r.Step=std::max(r.Step,sits.Loses); if(t>.5 && sits.Far>r.Far) { r.Far=sits.Far; r.Off=t; }
        if(t>.5 && sits.Far<.5 && (h.Kind==EGrasp::Wheel || (!PostOf(h) && std::strcmp(h.Id,"Crossmotor")))) for(int e=0;e<2;e++) if(h.Kind!=EGrasp::Stick || e==(h.Y<s.Y-.10?0:1)) {
            double beside,across; Clasps(h,s,b,e,beside,across); r.Beside=std::max(r.Beside,beside); r.Across=std::max(r.Across,across);
        }
        if(const char* at=std::getenv("AT"); at && std::fabs(t-std::atof(at))<.07) for(int e=0;e<2;e++) { const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL; const FVector3f x=b.G[E].RotateVector(FVector3f(1.f,0.f,0.f)),y=b.G[E].RotateVector(FVector3f(0.f,0.f,1.f)); std::printf("%.3f %d given %.3f steer %.2f far %.2f shoulder %.1f %.1f %.1f elbow %.1f %.1f %.1f hand %.1f %.1f %.1f x %.2f %.2f %.2f z %.2f %.2f %.2f\n",t,e,sits.Given,steer,sits.Far,double(b.P[A].X),double(b.P[A].Y),double(b.P[A].Z),double(b.P[M].X),double(b.P[M].Y),double(b.P[M].Z),double(b.P[E].X),double(b.P[E].Y),double(b.P[E].Z),double(x.X),double(x.Y),double(x.Z),double(y.X),double(y.Y),double(y.Z)); }
        if(have>1) for(int k:{int(B::Chest),int(B::Head),int(B::UarmL),int(B::FarmL),int(B::HandL),int(B::UarmR),int(B::FarmR),int(B::HandR),int(B::ShinL)}) {
            const auto spun=[](const FQuat4f& now,const FQuat4f& old) { FQuat4f q=now*old.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); return FVector3f(q.X,q.Y,q.Z)*2.f; };
            const double l=double((spun(b.G[k],was.G[k])-spun(was.G[k],older.G[k])).Size())*57.3*60.; if(l>r.Leap) { r.Leap=l; r.When=t; r.Limb=k; }
        }
        older=was; was=b; ++have;
    }
    r.Bend=sits.Bend; r.Slide=sits.Slide; r.Hinge=sits.Hinge; return r;
}
int main(int n,char** v)
{
    if(n>5 && !std::strcmp(v[1],"guest")) {
        FGuestPlace g; FSaddle own,s; if(!GuestOf(v[2],v[3],std::atoi(v[4]),g,own,s)) return 2; own.Big=BigIn(v[2],Env("HELD")); s.Big=std::atoi(v[4])==1?BigIn(v[2],Env("GROOT")):1.; s.X-=GuestShoves(g.How,s.Big,own.Big);
        FStance st; static FBody b; FSeated sits; for(int i=0;i<3;i++) { Seated(g,0.,st); sits.Guest(g,s,GraspOf(v[2],v[3]),own,st,b); }
        for(const auto& h:B::Halves) { b.G[h.Bone]=Nlerp(b.G[h.From],b.G[h.To],.5f); b.P[h.Bone]=b.P[h.To]; }
        FILE* f=std::fopen(v[5],"wb"); assert(f); std::fwrite(b.G,sizeof(FQuat4f),size_t(B::Bones),f); std::fwrite(b.P,sizeof(FVector3f),size_t(B::Bones),f); std::fclose(f);
        std::printf("%.3f %.3f %.3f %.1f %d %d %.0f far %.2f big %.3f\n",s.X,s.Y,s.Z,s.Back,int(s.bUp),int(g.How),g.Yaw,sits.Far,s.Big); return 0;
    }
    if(n>5 && !std::strcmp(v[1],"bones")) {
        FSaddle s; bool wheel=false,up=false; if(!SaddleOf(v[2],s,wheel,up)) return 2; s.Big=BigIn(v[2],Env("HELD"));
        FStance st; static FBody b; FSeated sits; Read(up?EClip::Idle:wheel?EClip::Drive:EClip::Ride,0.,st);
        if(wheel) for(int i=0;i<60;i++) { Read(up?EClip::Idle:EClip::Drive,0.,st); sits.Sit(GraspOf(v[2],nullptr),s,std::atof(v[3]),std::atof(v[4]),1./60.,st,b); } else FSeated::All(st,b);
        for(const auto& h:B::Halves) { b.G[h.Bone]=Nlerp(b.G[h.From],b.G[h.To],.5f); b.P[h.Bone]=b.P[h.To]; }
        FILE* f=std::fopen(v[5],"wb"); assert(f); std::fwrite(b.G,sizeof(FQuat4f),size_t(B::Bones),f); std::fwrite(b.P,sizeof(FVector3f),size_t(B::Bones),f); std::fclose(f);
        std::printf("%s bend %.1f slide %.1f far %.2f big %.3f\n",v[2],sits.Bend,sits.Slide,sits.Far,s.Big); return 0;
    }
    // Zit body <id> <x> <y> <z>: where his shoulders, hips and hands are (his left, ahead, up in centimetres), steering not at all and all the way to both sides.
    if(n>5 && !std::strcmp(v[1],"body")) {
        const FGrasp* h=GraspOf(v[2],nullptr); FSaddle s; bool wheel=false,up=false; if(!h || !SaddleOf(v[2],s,wheel,up)) return 2; s.X=std::atof(v[3]); s.Y=std::atof(v[4]); s.Z=std::atof(v[5]);
        for(const double steer:{0.,1.,-1.}) {
            FStance st; static FBody b; FSeated sits; for(int i=0;i<90;i++) { Read(up?EClip::Idle:EClip::Drive,0.,st); sits.Sit(h,s,steer,0.,1./60.,st,b); }
            std::printf("%s steer %+.0f bends %.1f hips %.1f up %.1f off %.1f\n",v[2],steer,sits.Bend,sits.Hinge,sits.Slide,sits.Far);
            for(const auto& k:{std::pair<const char*,int>{"pelvis",B::Pelvis},{"thigh",B::ThighL},{"chest",B::Chest},{"head",B::Head},{"shoulder L",B::UarmL},{"elbow L",B::FarmL},{"hand L",B::HandL},{"shoulder R",B::UarmR},{"hand R",B::HandR}}) std::printf("   %-10s %6.1f %6.1f %6.1f\n",k.first,double(b.P[k.second].X),double(b.P[k.second].Y),double(b.P[k.second].Z));
        }
        return 0;
    }
    // Zit nearer: how far ahead (and how far to the middle) the seat has to go in every ride that is too far away, so that the boy and his father both reach.
    if(n>1 && !std::strcmp(v[1],"nearer")) {
        for(const FGrasp& h:Grasps) {
            FSaddle s; bool wheel=false,up=false; if(!SaddleOf(h.Id,s,wheel,up)) continue; const FSaddle own=s; const double most=2.5;
            const auto far=[&](double x) { double m=0.; for(const double size:{1.,1.28}) { s=own; s.X+=x; s.Big=size; m=std::max(m,Ride(h,s,up).Far); } return m; };
            const auto leap=[&](double x) { double m=0.; for(const double size:{1.,1.28}) { s=own; s.X+=x; s.Big=size; m=std::max(m,Ride(h,s,up).Leap); } return m; };
            const double f0=far(0.),l0=leap(0.); if(f0<=most && l0<900.) continue;
            double x=0.; while(x<.6 && far(x)>most) x+=.02;
            std::printf("%-15s off %4.1f leap %4.0f; %.2f m nearer: off %4.1f leap %4.0f\n",h.Id,f0,l0,x,far(x),leap(x)); std::fflush(stdout);
        }
        return 0;
    }
    // Zit back <id> <x0> <x1> ...: the seat of a ride as far back as the boy can still reach from it, between x0 (where its maker put it) and x1.
    if(n>4 && !std::strcmp(v[1],"back")) {
        for(int k=2;k+2<n;k+=3) {
            const FGrasp* h=GraspOf(v[k],nullptr); FSaddle s; bool wheel=false,up=false; if(!h || !SaddleOf(v[k],s,wheel,up)) return 2;
            double lo=std::atof(v[k+1]),hi=std::atof(v[k+2]); const double step=(hi-lo)/32.; const auto at=[&](double x) { s.X=x; return Ride(*h,s,up); };
            const auto fine=[](const Told& r) { return r.Far<=.8 && r.Leap<900.; };
            const Told first=at(lo); if(!fine(first)) { for(int i=0;i<5;i++) { const double x=(lo+hi)*.5; (fine(at(x))?hi:lo)=x; } } else hi=lo;
            const Told r=at(hi); std::printf("%-14s %.3f off %4.1f leap %4.0f | %.3f off %4.1f leap %4.0f bends %4.1f hips %4.1f up %4.1f (steps of %.3f)\n",v[k],std::atof(v[k+1]),first.Far,first.Leap,hi,r.Far,r.Leap,r.Bend,r.Hinge,r.Slide,step); std::fflush(stdout);
        }
        return 0;
    }
    // Zit seat <id> <up 0|1> <x> <y> <z> ...: how far off his hands are with the seat there, for the boy and his father.
    if(n>3 && !std::strcmp(v[1],"seat")) {
        const FGrasp* h=GraspOf(v[2],nullptr); FSaddle s; bool wheel=false,up=false; if(!h || !SaddleOf(v[2],s,wheel,up)) return 2; up=std::atoi(v[3])!=0; s.bUp=up; if(std::getenv("BACK")) s.Back=Env("BACK");
        for(int k=4;k+2<n;k+=3) { s.X=std::atof(v[k]); s.Y=std::atof(v[k+1]); s.Z=std::atof(v[k+2]); std::printf("%s %.2f %.2f %.2f",v[2],s.X,s.Y,s.Z);
            for(const double size:{1.,1.28}) { s.Big=size; const Told r=Ride(*h,s,up); std::printf("  | bends %4.1f hips %4.1f up %5.1f off %4.1f (%.2f) leap %4.0f of %d (%.2f)",r.Bend,r.Hinge,r.Slide,r.Far,r.Off,r.Leap,r.Limb,r.When); } std::printf("\n"); }
        return 0;
    }
    int bad=0,rides=0;
    // The boy, and his father.
    for(const double size:{1.,1.28}) for(const FGrasp& h:Grasps) {
        FSaddle s; bool wheel=false,up=false; if(!SaddleOf(h.Id,s,wheel,up)) { std::printf("%-15s no seat\n",h.Id); ++bad; continue; } s.Big=size;
        const Told r=Ride(h,s,up); ++rides;
        const bool wrong=r.Far>3.2 || r.Leap>(r.When<6.?900.:1000.) || r.Beside>1.8 || r.Across>50.; bad+=wrong;
        std::printf("%-15s %.2f bends over %4.1f, up %4.1f cm; hands at most %4.1f cm off (%.2f), what he holds %.1f cm beside the middle of his fist, %2.0f aslant, greatest leap %4.0f of bone %d (%.2f)%s\n",h.Id,size,r.Bend,r.Slide,r.Far,r.Off,r.Beside,r.Across,r.Leap,r.Limb,r.When,wrong?"  <<":"");
        if(PedalsOf(h.Id,0)) std::printf("%-15s %.2f his feet at most %.1f cm off the pedals\n",h.Id,size,r.Step);
    }
    // Whoever sits beside or behind him: where he holds on he keeps hold, and never a jump.
    int guests=0;
    for(const double size:{1.,1.28}) for(const char* id:{"DaytonaSP3","Jesko","Buggy","Stinger","YellowCab","Wrangler","Sprinter","LionsCity","SprinterBrand","AmarokPolitie","Cirrus","Hornet","Bell407","Balloon","Niniette","SeaRay510","Ferry","Sail","AW139","Ambulance","Aventador","Boeing747","Brandweer","Cessna172","Chiron","Ecureuil","GKlasse","Gulfstream","Kart","Kever","LaFerrari","McLarenP1","Mini","MonsterTruck","Politie","Porsche911","Quad","Rally","Raptor","RedBullF1","Scania","Schoolbus","SeaRay","Tecnomar","Tractor","Waverunner","Graafmachine","Hijskraan","LadderTruck","Borismaster","HotRod","Canadair","Crossmotor","Watervliegtuig","Duikboot","Arrenslee","Dinojeep"}) {
        int places=0;
        for(int place=1;place<4;place++) {
            FGuestPlace g; FSaddle own,s; if(!GuestOf(id,id,place,g,own,s)) continue;
            s.Big=size; own.Big=2.28-size; s.X-=GuestShoves(g.How,s.Big,own.Big);                       // a big one beside or behind a little one, and the other way round
            ++places; ++guests; FSeated sits; double far=0.,leap=0.; FBody was,older; int have=0,limb=0;
            for(double t=0.;t<8.;t+=1./60.) {
                FStance st; static FBody b; Seated(g,t,st);
                if(t<4.) sits.Feel(3.*std::sin(t),7.*std::sin(t*4.),t>3.&&t<3.04?40.:0.,1./60.); else sits.Feel(t<6.?20.:-14.*std::sin(t*3.),std::sin(t*5.)*13.,30.*std::sin(t*17.)*(std::sin(t*5.)>0.),1./60.);
                sits.Guest(g,s,GraspOf(id,nullptr),own,st,b); far=std::max(far,sits.Far);
                if(have>1) for(int k:{int(B::Chest),int(B::Head),int(B::UarmL),int(B::FarmL),int(B::HandL),int(B::UarmR),int(B::FarmR),int(B::HandR),int(B::ShinL)}) {
                    const auto spun=[](const FQuat4f& now,const FQuat4f& old) { FQuat4f q=now*old.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); return FVector3f(q.X,q.Y,q.Z)*2.f; };
                    const double l=double((spun(b.G[k],was.G[k])-spun(was.G[k],older.G[k])).Size())*57.3*60.; if(l>leap) { leap=l; limb=k; }
                }
                older=was; was=b; ++have;
            }
            const bool wrong=far>4. || leap>1000.; bad+=wrong;
            if(wrong || n>1) std::printf("%-15s %.2f guest %d: hands at most %.1f cm off, leap %.0f of bone %d%s\n",id,size,place,far,leap,limb,wrong?"  <<":"");
        }
        if(!places) { std::printf("%-15s has no room for a second one  <<\n",id); ++bad; }
    }
    std::printf("%d places for somebody else\n",guests);
    // Whoever drives in the traffic keeps his hair under the roof, in every model that has one, and does not become a dwarf for it.
    for(const auto& R:GuestRoofs) for(int rig=0;rig<3;rig++) for(double down:{0.,.05,.10}) {
        const double big=RiderFits(R.Id,nullptr,rig,down,rig==2?1.03:.95),top=big*RiderTop[rig]-down; ++rides;
        if(top>.79+R.Room-.015 || (big<.72 && rig<2)) { std::printf("%-15s somebody of kind %d: head %.2f m over the seat, roof at %.2f, size %.2f  <<\n",R.Id,rig,top,.79+R.Room,big); ++bad; }
    }
    std::printf(bad?"ZIT: %d of %d rides are wrong\n":"ZIT OK, %d of %d\n",bad?bad:rides,rides);
    return bad?1:0;
}
