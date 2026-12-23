// The fireworks without the engine: every show has a beginning, a build-up and a finale, never flashes more than three times a second,
// and never asks for more than there is.
#include "IslandVuurshow.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace island::vuur;
static int Bad=0;
#define CHECK(x,...) do { if(!(x)) { Bad++; printf("FAILED %s: ",#x); printf(__VA_ARGS__); printf("\n"); } } while(0)
static bool OnGround(Soort k) { return k>=Soort::Comet && k<=Soort::Curtain; }

int main()
{
    // ---- Every kind, near and far, big and small.
    for(int k=0;k<int(Soort::Count);k++) for(double share:{1.,.5,.2}) for(double size:{.27,1.,2.}) {
        Shell s; s.kind=Soort(k); s.size=size; s.born=5000.25; s.seed=77; const Row r=Dress(s,2.,1.,-90.,share);
        for(float d:r.d) CHECK(std::isfinite(d),"kind %d",k);
        CHECK(r.quads==512 || r.quads==2048 || r.quads==3840 || r.quads==6144,"kind %d has %d quads",k,r.quads);
        CHECK(r.d[17]*(1.f+r.d[18])<=float(r.quads),"kind %d: %g stars with %g tails do not fit in %d",k,double(r.d[17]),double(r.d[18]),r.quads);
        CHECK(r.lasts>.5 && r.lasts<24.,"kind %d lasts %g",k,r.lasts); CHECK(r.d[0]>=0.f && r.d[0]<4096.f,"clock");
        CHECK(r.reach>1. && r.reach<340.,"kind %d reaches %g m",k,r.reach);
    }
    CHECK(LetterOf('a')==0 && LetterOf('Z')==25 && LetterOf('7')==33 && LetterOf('?')==-1,"letters");
    // ---- Every show.
    static const char* Names[]={"Town","Stadium","Harbour","Castle","Ship","Bell","Launch","Finish","Light","Beach","Eve","Bridge","Party","Together"};
    int most=0,mostQuads=0;
    for(int st=0;st<int(Stage::Count);st++) for(int brief=0;brief<2;brief++) for(double beat:{0.,.6,.375}) for(uint32_t seed=1;seed<=40;seed++) {
        Place p; p.stage=Stage(st); p.x=100.; p.y=-50.; p.z=3.; p.toX=100.; p.toY=300.; p.brief=brief==1;
        const std::string name=p.stage==Stage::Beach?"Testkind":p.stage==Stage::Eve?"2027":"";
        const Show s=Plan(p,seed,name,beat), again=Plan(p,seed,name,beat);
        CHECK(s.cues.size()>=6,"%s has %zu",Names[st],s.cues.size()); CHECK(s.length>6. && s.length<95.,"%s lasts %.1f s",Names[st],s.length);
        CHECK(s.cues.size()==again.cues.size() && s.cues[3].shell.seed==again.cues[3].shell.seed && s.cues[3].at==again.cues[3].at,"the same twice");
        std::vector<double> bright,bang; double before=-1.; int letters=0;
        for(const Cue& c:s.cues) {
            CHECK(c.at>=-1.e-9 && c.at>=before-1.e-9,"%s: not in order",Names[st]); before=c.at;
            CHECK(OnGround(c.shell.kind)?c.climb==0.:c.climb>1. && c.climb<2.6,"%s climb %.2f",Names[st],c.climb);
            if(!OnGround(c.shell.kind)) { CHECK(c.shell.z>p.z+45. && c.shell.z<p.z+190.,"%s bursts %.0f m up",Names[st],c.shell.z); bang.push_back(c.at+c.climb); }
            CHECK(std::hypot(c.shell.x-p.x,c.shell.y-p.y)<330.,"%s: %.0f m away from its place",Names[st],std::hypot(c.shell.x-p.x,c.shell.y-p.y));
            if(c.shell.flash>.2) bright.push_back(c.at+c.climb);
            if(c.shell.kind==Soort::Letter) { letters++; CHECK(c.shell.flash==0.,"a letter flashes"); }
            if(beat>0. && c.climb>0.) { const double b=(c.at+c.climb)/(beat*.5); CHECK(std::abs(b-std::round(b))<1.e-6,"%s off the beat",Names[st]); }
        }
        CHECK(letters==int(name.size()),"%d letters of %zu",letters,name.size());
        std::sort(bright.begin(),bright.end()); for(size_t i=1;i<bright.size();i++) CHECK(bright[i]-bright[i-1]>=Quick-1.e-9,"%s: flashes %.2f s apart",Names[st],bright[i]-bright[i-1]);
        // It grows: the last third of the bangs before the end is thicker than the first.
        std::sort(bang.begin(),bang.end());
        if(st!=int(Stage::Light) && st!=int(Stage::Bridge) && s.length>30.) {
            const double third=(bang.back()-bang.front())/3.; int early=0,late=0; for(double b:bang) { if(b<bang.front()+third) early++; if(b>bang.back()-third) late++; }
            CHECK(late>early,"%s does not build up: %d, then %d",Names[st],early,late);
        }
        // How much burns at once.
        std::vector<Row> rows; for(const Cue& c:s.cues) rows.push_back(Dress(c.shell,1.,1.,0.));
        for(double t=0.;t<s.length;t+=.25) {
            int alive=0,quads=0;
            for(size_t i=0;i<rows.size();i++) {
                const Cue& c=s.cues[i]; const Row& r=rows[i]; const double born=c.at+c.climb;
                if(t>=born && t<born+r.lasts) { alive++; quads+=r.quads; }
                if(c.climb>0. && t>=c.at && t<born+.7) { alive++; quads+=512; }
            }
            most=std::max(most,alive); mostQuads=std::max(mostQuads,quads); CHECK(alive<=Pool,"%s: %d at once",Names[st],alive);
        }
    }
    // From every distance he may stand at: nothing bursts in the ground, nothing out of sight, and the opening is large and wholly in his picture (which ends some 27 degrees up).
    for(int st=0;st<int(Stage::Count);st++) for(double far:{40.,120.,160.,250.,330.,450.,700.,1900.}) for(uint32_t seed=1;seed<=30;seed++) {
        Place p; p.stage=Stage(st); p.x=0.; p.y=0.; p.z=2.; p.toX=0.; p.toY=far; const Show s=Plan(p,seed,"",0.); const double off=far+(p.stage==Stage::Beach?Out:0.);
        double first=1.e9,most=0.,top=0.; Shell one;
        for(const Cue& c:s.cues) if(!OnGround(c.shell.kind)) {
            CHECK(c.shell.z>p.z+30. && c.shell.z<p.z+195.,"%s from %.0f m bursts %.0f m up",Names[st],off,c.shell.z); CHECK(c.climb>1. && c.climb<2.6,"%s from %.0f m climbs %.2f s",Names[st],off,c.climb);
            CHECK(std::hypot(c.shell.x-p.x,c.shell.y-p.y)<400.,"%s from %.0f m: %.0f m away from its place",Names[st],off,std::hypot(c.shell.x-p.x,c.shell.y-p.y));
            if(c.at+c.climb<first) { first=c.at+c.climb; one=c.shell; } most=std::max(most,c.shell.size); top=std::max(top,c.shell.z);
        }
        int giants=0; for(const Cue& c:s.cues) giants+=c.giant; CHECK(giants<=2,"%s has %d giants",Names[st],giants);
        const bool opens=p.stage==Stage::Town || p.stage==Stage::Harbour || p.stage==Stage::Castle || p.stage==Stage::Beach || p.stage==Stage::Eve;
        if(opens) CHECK(giants==2,"%s: %d giants",Names[st],giants);
        if(opens && off>=250. && off<=450. && (p.stage!=Stage::Beach || far==40.)) { const double high=(one.z-p.z)/off, half=43.*one.size/off; CHECK(half>.17 && half<.29,"%s from %.0f m opens %.3f wide",Names[st],off,half); CHECK(high+half<.56,"%s from %.0f m opens out of the picture: %.2f",Names[st],off,high+half); }
    }
    double beat=0.,first=0.; CHECK(Tempo("mu_night",beat,first) && beat>.3,"tempo"); CHECK(!Tempo("boom_big",beat,first),"no tempo");
    printf("fireworks: %d kinds, %d shows; at most %d at once, %d quads\n",int(Soort::Count),int(Stage::Count),most,mostQuads);
    if(!Bad) puts("VUURWERK PASS");
    return Bad?1:0;
}
