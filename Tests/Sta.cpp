// How he stands on a board, on skates and in the ball, without the engine: his feet where they belong, his face ahead, and never a jump.
//   Sta                                                          the test
//   Sta bones <id> <speed> <steers> <trick, -1 = none> <seconds> <file>     his bones, for a picture
#undef NDEBUG
#include "CoreMinimal.h"
#include "IslandHouse.inl"
#include "IslandTred.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandGang.inl"
#include "IslandFittings.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "IslandZit.inl"
#include "IslandWagensStand.inl"
using namespace alive;

int main(int n,char** v)
{
    const char* ids[]={"Skateboard","Surfplank","Rolschaatsen","Hamsterbal"};
    FSaddle s; s.bUp=true;
    if(n>7 && !std::strcmp(v[1],"bones")) {
        FSeated sits; FStands stands; static FBody b; FStance st; const double speed=std::atof(v[3]),steers=std::atof(v[4]),trick=std::atof(v[5]),until=std::atof(v[6]);
        for(double t=0.;t<=until;t+=1./60.) { Read(EClip::Idle,t*30.,st); sits.Feel(0.,0.,0.,1./60.); sits.Sit(nullptr,s,steers,1.,1./60.,st,b); stands.Stand(FeetOf(v[2]),speed,steers,false,trick,island::wagen::BeatOf(t),island::wagen::PushOf(speed,1.),1./60.,st,b); }
        for(const auto& h:B::Halves) { b.G[h.Bone]=Nlerp(b.G[h.From],b.G[h.To],.5f); b.P[h.Bone]=b.P[h.To]; }
        FILE* f=std::fopen(v[7],"wb"); if(!f) return 2; std::fwrite(b.G,sizeof(FQuat4f),size_t(B::Bones),f); std::fwrite(b.P,sizeof(FVector3f),size_t(B::Bones),f); std::fclose(f);
        return 0;
    }
    int bad=0;
    for(const char* id:ids) {
        const EFeet how=FeetOf(id); FSeated sits; FStands stands; FBody was,older; int have=0;
        double leap=0.,when=0.,face=0.,low=1e9,high=0.,foot=0.,gap=1e9,wide=0.; int limb=0;
        for(double t=0.;t<24.;t+=1./60.) {
            // Away from standing still, bends, a trick, a jump, full brake, backwards, and off again.
            const double speed=t<2.?0.:t<8.?std::min(22.,(t-2.)*6.):t<16.?22.:t<18.?22.-(t-16.)*13.:-4.,gas=t<2. || (t>12. && t<14.) || t>16.?0.:1.,steers=t<8.?0.:t<16.?std::sin(t*2.2):.4;
            const bool air=(t>10. && t<11.2) || (t>15. && t<15.6); const double trick=t>5. && t<6.1?(t-5.)/1.1:-1.;
            FStance st; static FBody b; Read(EClip::Idle,t*30.,st); sits.Feel(3.*std::sin(t),steers*7.,t>13. && t<13.04?40.:0.,1./60.);
            sits.Sit(nullptr,s,steers,gas,1./60.,st,b);
            static double push=0.; if(t==0.) push=0.; push+=(island::wagen::PushOf(speed,gas)-push)*(1.-std::exp(-4./60.));
            const double beat=island::wagen::BeatOf(t); stands.Stand(how,speed,steers,air,trick,beat,push,1./60.,st,b);
            for(int k:{int(B::Head),int(B::HandL),int(B::HandR),int(B::FootL),int(B::FootR),int(B::Pelvis),int(B::ShinL),int(B::ShinR)}) if(!std::isfinite(b.P[k].X+b.P[k].Y+b.P[k].Z)) { std::printf("%s: no number at %.2f\n",id,t); return 1; }
            const FVector3f look=b.G[B::Head].RotateVector(FVector3f(0.f,1.f,0.f)); face=std::max(face,std::abs(std::atan2(double(look.X),double(look.Y)))*57.3);
            if(how!=EFeet::Ball) for(int e=0;e<2;e++) {
                const double knee=double(b.P[e?B::ShinR:B::ShinL].Z); low=std::min(low,knee);
            }
            foot=std::max(foot,stands.Far); high=std::max(high,double(b.P[B::Head].Z)); wide=std::max(wide,double((b.P[B::HandL]-b.P[B::HandR]).Size())); gap=std::min(gap,double((b.P[B::FootL]-b.P[B::FootR]).Size()));
            if(have>1) for(int k:{int(B::Pelvis),int(B::Chest),int(B::Head),int(B::UarmL),int(B::FarmL),int(B::UarmR),int(B::FarmR),int(B::ThighL),int(B::ShinL),int(B::ThighR),int(B::ShinR)}) {
                const auto spun=[](const FQuat4f& now,const FQuat4f& old) { FQuat4f q=now*old.Inverse(); if(q.W<0.f) q=FQuat4f(-q.X,-q.Y,-q.Z,-q.W); return FVector3f(q.X,q.Y,q.Z)*2.f; };
                const double l=double((spun(b.G[k],was.G[k])-spun(was.G[k],older.G[k])).Size())*57.3*60.; if(l>leap) { leap=l; when=t; limb=k; }
            }
            older=was; was=b; ++have;
        }
        const bool wrong=leap>(how==EFeet::Ball?1500.:900.) || face>42. || foot>1. || (how!=EFeet::Ball && gap<16.); bad+=wrong;
        std::printf("%-13s greatest leap %4.0f of bone %d (%.2f), face at most %.0f degrees off, feet %.1f cm off and never nearer than %.0f, hands %.0f cm apart, knees no lower than %.0f%s\n",id,leap,limb,when,face,foot,gap,wide,low,wrong?"  <<":"");
    }
    std::printf(bad?"STA: %d wrong\n":"STA OK\n",bad); return bad!=0;
}
