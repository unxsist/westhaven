// Five balls between two hands: no ball jumps, none goes through another one, they stay above the ground and out of his face; and the tune ends on its chord.
#include "IslandArtiest.h"
#include "IslandVlieger.h"
#include <cstdio>
int main()
{
    using namespace island::artiest; int bad=0; double least=9.,most=0.,high=0.,jump=0.; Where was[Balls]; int inair=0,seen=0;
    for(double t=Opens;t<Ends+.5;t+=.001) {
        Where now[Balls]; int there=0;
        for(int i=0;i<Balls;i++) {
            now[i]=Ball(i,t); there+=now[i].there; inair=std::max(inair,int(now[i].flies)); if(!now[i].there) continue;
            high=std::max(high,now[i].at.z); if(now[i].at.z<.25) bad++;
            if(was[i].there) { const double d=std::hypot(now[i].at.x-was[i].at.x,now[i].at.y-was[i].at.y,now[i].at.z-was[i].at.z); if(d>.012 && jump<=.012) std::printf("jump of ball %d at %.3f\n",i,t); jump=std::max(jump,d); most=std::max(most,d/.001); }
            if(now[i].at.z>1.40 && now[i].at.z<1.80 && now[i].at.y<.25) bad++;                     // through his face
        }
        seen=std::max(seen,there);
        if(t>Flight && t<Throws*Beat-Five) for(int i=0;i<Balls;i++) for(int j=0;j<i;j++) if(now[i].there && now[j].there) least=std::min(least,std::hypot(now[i].at.x-now[j].at.x,now[i].at.y-now[j].at.y,now[i].at.z-now[j].at.z));
        for(int i=0;i<Balls;i++) was[i]=now[i];
    }
    int notes=0; for(int k=0;k<Song;k++) { const Notes n=At(k); notes+=n.count; for(int i=0;i<n.count;i++) if(n.key[i]<-20 || n.key[i]>26) bad++; }
    // The bubbles: they stay within reach of a child, off the ground, and drift gently.
    double low=9.,up=0.,fast=0.; int near=0,all=0;
    for(int n=0;n<200;n++) {
        Bubble b; b.on=true; b.luck=n*.0137; const Point r=RingAt(Leaves[n%4]); b.x=r.x; b.y=r.y; b.z=r.z; b.wide=Broad[n%4]; b.life=8.+n%7; b.hangs=.95+.004*n; b.vx=.9; b.vy=.3;
        for(;b.age<b.life;) { b.Step(1./60.,.25,-.1,0.); low=std::min(low,b.z-b.Size()*.5); up=std::max(up,b.z); fast=std::max(fast,std::hypot(b.vx,b.vy,b.vz)); if(b.age>4.) { all++; near+=b.z-b.Size()*.5<1.75; } }
        if(!b.Touched(b.x+.2,b.y,b.z-.6,b.z+.7,.25) || b.Touched(b.x+3.,b.y,b.z-.6,b.z+.7,.25)) bad++;
    }
    if(low<.0 || up>6. || fast>1.3 || near<all*8/10) bad++;
    std::printf("bubbles: lowest %.2f m, highest %.2f m, fastest %.2f m/s, in reach %.0f%%\n",low,up,fast,100.*near/std::max(1,all));
    // The kites: high enough to walk under, never faster than a gull, no jump when a loop begins or ends, and in his hands when the line is in.
    double under=99.,over=0.,swift=0.,sharp=0.;
    for(int k=0;k<16;k++) {
        const double luck=std::fmod(.137+k*.618034,1.); island::vlieger::Place a=island::vlieger::At(0.,.7,luck,1.),b=a; double vx=0.,vy=0.,vz=0.;
        for(int i=1;i<60*180;i++) {
            const auto c=island::vlieger::At(i/60.,.7,luck,1.); const double wx=(c.x-b.x)*60.,wy=(c.y-b.y)*60.,wz=(c.z-b.z)*60.; under=std::min(under,c.z); over=std::max(over,c.z); swift=std::max(swift,std::hypot(wx,wy,wz));
            if(i>1) sharp=std::max(sharp,std::hypot(wx-vx,wy-vy,wz-vz)*60.);
            vx=wx; vy=wy; vz=wz; b=c;
        }
        const auto in=island::vlieger::At(5.,.7,luck,0.); if(std::hypot(in.x,in.y,in.z)>1.2) bad++;
    }
    if(under<8. || over>26. || swift>14. || sharp>45.) bad++;
    std::printf("kites: lowest %.1f m, highest %.1f m, fastest %.1f m/s, sharpest %.0f m/s2\n",under,over,swift,sharp);
    const bool ok=!bad && seen==Balls && jump<.012 && least>.095 && high>2.4 && high<3.1 && At(Song-8).key[0]==-12;
    std::printf("ARTIEST %s: %d balls, highest %.2f m, nearest to each other %.3f m, longest step in a thousandth %.4f m, %d notes, %d wrong\n",ok?"OK":"FAIL",seen,high,least,jump,notes,bad); return ok?0:1;
}
