// The far north and the mud flats: every ice slide carries him down and lets him go on his feet, nothing takes root on the ice of the sea, nothing stands on a slide, and boats find their way out of the bay.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandBiomes.h"
#include "IslandNoordHart.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>
#include <vector>
using namespace island;
static int bad=0; static void Must(bool ok,const char* what) { if(!ok) { printf("NOORDPOOL_FAIL %s\n",what); bad++; } }
// The way of a boat with this much under it from the harbour of the bay to deep water, in squares of four metres; its hull is six metres wide.
static int Sail(double hx,double hy,double keel)
{
    constexpr double d=4.; constexpr int W=500,H=400; constexpr double x0=-3300.,y0=-1650.; std::vector<int> from(size_t(W*H),-1),q; const auto at=[&](int i,int j) { return size_t(j*W+i); };
    const int s=int(at(int((hx-x0)/d),int((hy-y0)/d))); from[size_t(s)]=s; q.push_back(s);
    for(size_t n=0;n<q.size();n++) {
        const int i=q[n]%W,j=q[n]/W; const double x=x0+(i+.5)*d,y=y0+(j+.5)*d; if(x<-2990. && Terrain(x,y)<-9.) { int legs=0; for(int k=q[n];k!=s;k=from[size_t(k)]) legs++;
            return int(legs*d); }
        for(int k=0;k<4;k++) { const int a=i+(k==0)-(k==1),b=j+(k==2)-(k==3); if(a<0 || b<0 || a>=W || b>=H || from[at(a,b)]>=0) continue; const double u=x0+(a+.5)*d,v=y0+(b+.5)*d;
            if(std::max({Terrain(u,v),Terrain(u+3.,v),Terrain(u-3.,v),Terrain(u,v+3.),Terrain(u,v-3.)})>-keel) continue;
            from[at(a,b)]=q[n]; q.push_back(int(at(a,b))); }
    }
    return -1;
}
int main()
{
    const auto& lines=noord::Slides(); int ices=0;
    for(const auto& line:lines) {
        const noord::Dot &a=line.front(),&b=line.back(); const bool ice=noord::Polar(a.x,a.y); ices+=ice;
        Game g; Chute c{"ijsglijbaan",{},{},7.6,false}; double far=0.; for(size_t k=0;k<line.size();k++) { const auto& p=line[k]; if(k) far+=std::hypot(std::hypot(p.x-line[k-1].x,p.y-line[k-1].y),p.z-line[k-1].z); c.line.push_back({p.x,p.y,p.z}); c.far.push_back(far); }
        g.chutes.push_back(c);
        const double way=std::atan2(line[1].y-a.y,line[1].x-a.x); Pose& p=g.fleet[Foot]; p=Pose{}; p.x=a.x-3.*std::cos(way); p.y=a.y-3.*std::sin(way); p.z=g.Floor(p.x,p.y,Terrain(p.x,p.y)+.5); p.yaw=way;
        double on=-1.,off=-1.,under=0.,quick=0.; for(int i=0;i<120*40;i++) { const double t=i/120.; Control k; k.viewYaw=way; k.go=on<0. && t<6.?1.:0.; g.Step(k,1./120.); if(g.Sliding()) { if(on<0.) on=t; if(t>on+1.5) under=std::max(under,Terrain(p.x,p.y)-p.z); quick=std::max(quick,g.rideSpeed); } else if(on>=0. && off<0.) off=t; if(off>=0. && t>off+2.) break; }
        printf("%s slide from (%.0f, %.0f, %.0f) to (%.0f, %.0f, %.0f): %.0f m, %.1f s, %.1f m/s\n",ice?"polar":"snow ",a.x,a.y,a.z,b.x,b.y,b.z,far,off-on,quick);
        Must(on>=0.,"a slide he walks up to and does not get on"); Must(off>0.,"a slide that never lets go of him"); Must(under<.12,"a slide that goes through the ground"); Must(std::hypot(p.x-b.x,p.y-b.y)<9. && !g.airborne,"he does not stand at the foot of it"); Must(b.z>.8,"a slide into the sea");
    }
    printf("%d slides on the ice, %zu in the snow\n",ices,lines.size()-size_t(ices)); Must(ices>=2,"no slides on penguin island"); Must(lines.size()-size_t(ices)>=4,"no slides in the snow");
    int hard=0,soft=0,polar=0; for(const noord::Crag& k:noord::Crags()) { (k.kind<6?hard:soft)++; polar+=k.kind<6 && noord::Polar(k.x,k.y); for(const auto& line:lines) if(std::hypot(line[0].x-k.x,line[0].y-k.y)<100.) for(const auto& p:line) if(std::hypot(p.x-k.x,p.y-k.y)<2.2) { Must(false,"ice or snow in the way of a slide"); break; } }
    printf("%d ridges and plates of ice, %d banks of snow\n",hard,soft); Must(hard==polar,"a ridge of sea ice on land"); Must(hard>60 && hard<4000,"ridges"); Must(soft>300 && soft<20000,"banks of snow");
    for(double y=-4700.;y<-3900.;y+=37.) for(double x=1020.;x<4000.;x+=41.) if(noord::Polar(x,y)) { const double z=Terrain(x,y); Must(z<=0. || noord::Fits(6.,false,x,y,z)==0.,"a tree on the ice"); }
    for(double keel:{.8,1.2}) { const int way=Sail(-2040.,-1090.,keel); printf("a boat with %.1f m under it: %d m from the harbour to the sea\n",keel,way); Must(way>0,"no way out of the bay for a boat"); }
    // The land is changed by many hands: does every wonder still stand on it? (The bergs and the wall of the glacier stand in the sea.)
    { int off=0; for(const noord::Wonder& w:noord::Wonders()) { const std::string_view n=w.name; if(n.starts_with("ijs_berg") || n.starts_with("ijs_muur") || n=="ijs_val_rots") continue; if(n=="trunk_dam" || n=="trunk_burcht") { double z,h,dx,dy; const bool bay=w.z<-.5 && Terrain(w.x,w.y)>-1.5 && Terrain(w.x,w.y)<-.3; if(!bay && (!shape::River(w.x,w.y,z,h,dx,dy) || z-w.z<.5 || z-w.z>1.7)) { off++; printf("  %s at (%.0f, %.0f) does not stand in the water of its brook\n",w.name,w.x,w.y); } continue; } if(n=="ijs_val") { const double z=Terrain(w.x,w.y); if(std::abs(z-w.z-.15)>.9) { off++; printf("  %s at (%.0f, %.0f): its foot at %.2f, the land %.2f\n",w.name,w.x,w.y,w.z,z); } continue; } double low=1e9,high=-1e9; const double r=std::clamp(noord::Wide(w.name)*w.size*.7,.4,9.); for(int i=0;i<12;i++) for(double q:{.0,.5,1.}) { const double z=Terrain(w.x+std::cos(i*.5236)*r*q,w.y+std::sin(i*.5236)*r*q); low=std::min(low,z); high=std::max(high,z); }
        if(w.z>low+1.0 || w.z<low-3.2) { if(off++<25) printf("  %s at (%.0f, %.0f): its foot at %.2f, the land from %.2f to %.2f\n",w.name,w.x,w.y,w.z,low,high); } } printf("%d of %zu wonders in the air or buried\n",off,noord::Wonders().size()); Must(off==0,"a wonder in the air or buried"); }
    // A path is there to walk on: over the open country they run on for long stretches, and nothing grows on them.
    { int on=0,all=0,grown=0,brief=0; for(double y0=-4500.;y0<4500.;y0+=33.2) for(double x0=-6000.;x0<6000.;x0+=30.8) { const shape::Country near=shape::CountryAt(x0+15.,y0+15.); if(near.first!=shape::Biome::Heath && near.second!=shape::Biome::Heath) continue;      // only where there is heath: sixteen times as quick
      for(int part=0;part<16;part++) { const double x=x0+part%4*7.7,y=y0+part/4*8.3; if(shape::CountryAt(x,y).first!=shape::Biome::Heath || Terrain(x,y)<2.) continue; all++; double way; if(noord::Track(x,y,&way)<.45) { on++; const double z=Terrain(x,y),d[3]={.3,.3,.3}; for(int turn=0;turn<3;turn++) grown+=flora::LowAt(x,y,z,.05,turn,0.,d)>=0;
        double u=x,v=y,far=0.; for(int k=0;k<60;k++) { u+=std::cos(way)*.5; v+=std::sin(way)*.5; double w2; const double off=noord::Track(u,v,&w2); if(off<.8) far+=.5; if(std::cos(w2-way)<0) w2+=3.14159265; way=w2; } brief+=far<=18.; } } } printf("paths on the heath: %.1f%% of it trodden (%d of %d), %d times it ends within eighteen metres\n",100.*on/std::max(1,all),on,all,brief); Must(brief*4<=on,"paths that end after a few steps"); Must(on>0,"no path on the heath"); Must(grown==0,"something grows on a path"); }
    // Every crevice: he walks in at one end and out at the other, both ways, between walls that are really there.
    { std::vector<Block> walls; noord::Walls(walls); int all=0,stuck=0; for(const noord::Wonder& w:noord::Wonders()) { const std::string_view n=w.name; if(!n.starts_with("ijs_kloof")) continue; all++; const int i=n.back()-'a'; const double L[3]={17.,12.5,8.5},K[3]={0.,2.1,4.4},c=std::cos(w.yaw),s=std::sin(w.yaw);
        const auto at=[&](double u) { const double v=-(.95*std::sin(u*.62+K[i])+.34*std::sin(u*1.55+K[i]*2.)); return noord::Dot{w.x+(u*c-v*s)*w.size,w.y+(u*s+v*c)*w.size,w.z}; };
        for(double way:{-1.,1.}) { Game g; g.walls=walls; Pose& p=g.fleet[Foot]; double u=-way*(L[i]*.5+1.5); noord::Dot a=at(u); p=Pose{}; p.x=a.x; p.y=a.y; p.z=g.Floor(a.x,a.y,Terrain(a.x,a.y)+.6); double t=0.; for(;t<40. && u*way<L[i]*.5+1.;t+=1./120.) { a=at(u); if(std::hypot(a.x-p.x,a.y-p.y)<.6) u+=way*.15; Control k; k.viewYaw=std::atan2(a.y-p.y,a.x-p.x); k.go=1.; g.Step(k,1./120.); }
            if(t>=40.) { stuck++; printf("  he stands still in %s at (%.1f, %.1f), %.1f m along it\n",w.name,p.x,p.y,u); } } }
      printf("%d crevices, %d times he did not come through\n",all,stuck); Must(stuck==0,"a crevice he cannot walk through"); }
    double dry=0.; for(double y=-1650.;y<-420.;y+=8.) for(double x=-2750.;x<-1700.;x+=8.) if(shape::SeabedAt(x,y)==shape::Seabed::Mud && Terrain(x,y)>0.) dry+=64.; printf("%.1f hectares of the flats fall dry\n",dry/1e4); Must(dry>8e4,"mud flats that are never dry");
    puts(bad?"NOORDPOOL FAIL":"NOORDPOOL OK"); return bad!=0;
}
