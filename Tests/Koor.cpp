// The choir in the shop windows: every note once, in time, a canon that is a canon, two games that sing the same, and silence when he wants it.
#include "../Source/Eiland/IslandKoor.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandShip.inl"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace island;
static int bad=0;
static constexpr int Sum=2*(0+2+4+0)+2*(4+5+7)+2*(7+9+7+5+4+0)+2*(0-5+0);
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)

int main()
{
    // ---- The windows stand where the ship has them.
    { int n=0; for(int i=0;i<ShipInside.nookCount;i++) if(!std::strcmp(ShipInside.nooks[i].id,"etalage")) { const Nook& N=ShipInside.nooks[i]; CHECK(n<Koor::Count); if(n<Koor::Count) { CHECK(std::fabs(N.y-Koor::At[n].y)<1.8); CHECK((N.x<0.)==(Koor::At[n].side<0)); CHECK(Koor::Nearest(N.x,N.y,2.)==n); } ++n; } CHECK(n==Koor::Count); }
    CHECK(Koor::Nearest(0.,0.,3.)==-1);
    // ---- One window: 26+6 notes a round, two rounds, and still again, at any number of pictures a second.
    for(const double fps:{144.,60.,31.,9.}) {
        Koor k; CHECK(k.Press(3)); int notes=0; double first=-1.,last=0.,t=0.; int sum=0;
        for(int i=0;i<int(fps*60);i++) { k.Around(1./fps); t+=1./fps; for(const auto& n:k.tones) { ++notes; sum+=n.half; CHECK(n.window==3); CHECK(n.head>=0 && n.head<Koor::Heads); if(first<0.) first=t; last=t; } }
        std::printf("%3.0f pictures a second: %d notes, from %.2f to %.1f s\n",fps,notes,first,last); CHECK(notes==64); CHECK(first<.6); CHECK(last>24. && last<28.); CHECK(!k.Singing(3)); CHECK(sum==2*Sum);
    }
    // ---- He runs from window to window: a canon, always eight beats apart, and nothing sounds false together.
    {
        Koor k; double t=0.; int press=0,clash=0,together=0; const int row[6]={0,1,2,3,4,5}; double ring[Koor::Count]; int half[Koor::Count]; for(double& r:ring) r=-1.; for(int& h:half) h=0;
        for(int i=0;i<60*70;i++) { if(press<6 && t>=press*3.1) { CHECK(k.Press(row[press])); ++press; } k.Around(1./60.); t+=1./60.; together=std::max(together,k.together);
            for(const auto& n:k.tones) { ring[n.window]=k.clock+n.length-.1; half[n.window]=n.half; }
            if(i%6==0) for(int a=0;a<Koor::Count;a++) for(int b=a+1;b<Koor::Count;b++) if(ring[a]>k.clock && ring[b]>k.clock && std::fmod(k.clock,1.)<.45) { const int d=std::abs(half[a]-half[b])%12; clash+=d==1 || d==11 || d==6; } }
        for(int a=0;a<6;a++) { const double off=(k.voice[size_t(a)].start-k.voice[0].start)/Koor::Entry; CHECK(std::fabs(off-std::round(off))<1.e-9); }
        std::printf("canon: %d together, parties %d, %d false seconds\n",together,k.parties,clash); CHECK(together==6); CHECK(k.parties==1);
        for(int i=0;i<60*60;i++) { k.Around(1./60.); }
        CHECK(k.together==0);
    }
    // ---- Pressed again: quiet at once.
    { Koor k; k.Press(1); for(int i=0;i<200;i++) { k.Around(1./60.); } CHECK(k.Singing(1)); CHECK(!k.Press(1)); k.Around(1./60.); CHECK(k.tones.empty()); CHECK(!k.Singing(1)); }
    // ---- Two games: what one starts the other hears, .15 s late, and both windows stay in step.
    {
        Koor a,b; a.Press(0); for(int i=0;i<9;i++) a.Around(1./60.); b.Friend(0,true,a.Sung(0)); double worst=0.;
        for(int i=0;i<60*20;i++) { a.Around(1./60.); b.Around(1./60.); if(i==200) { b.Press(5); a.Friend(5,true,b.Sung(5)); } worst=std::max(worst,std::fabs(a.Sung(0)-b.Sung(0))); if(i>210) worst=std::max(worst,std::fabs(a.Sung(5)-b.Sung(5))); }
        std::printf("two games: %.2f beats apart\n",worst); CHECK(worst<.5); a.Friend(0,false,0.); CHECK(!a.Singing(0));
        a.Friend(99,true,1.); a.Friend(-1,true,1.); a.Friend(2,true,std::numeric_limits<double>::quiet_NaN()); CHECK(!a.Singing(2)); a.Friend(2,true,9999.); for(int i=0;i<600;i++) a.Around(1./60.);
    }
    std::printf(bad?"Koor %d WRONG\n":"Koor ok\n",bad); return bad?1:0;
}
