// Paints pieces of the map from a dump of the world, to look at without the game:
//   schilder <dump> <out folder> name:x:y:cell:w:h[:view]  [...]      view: n night, s snow, c the fourth number itself
#include <cstdlib>
#include "../../Tests/ChartWorld.h"
#include "baked.h"
#include <chrono>
using namespace island;
static double Now() { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int main(int n,char** a)
{
    if(n<4) return 1;
    double t=Now();
    static Game g; static RoadNetwork net; net.Build(); static Atlas atlas; static chart::Plan plan;
    std::printf("roads %.0f ms\n",Now()-t); t=Now();
    const char* land=std::getenv("LAND"); if(land) { baked::Load(land); plan.railway=false; }
    if(!land && !chartworld::Dump(plan,a[1])) std::printf("no dump\n");
    std::printf("dump %.0f ms: %zu pieces, %zu facets, %zu lamps\n",Now()-t,plan.pieces.size(),plan.facets.size(),plan.lamps.size()); t=Now();
    if(!land) chartworld::Roads(plan,net,atlas,chartworld::Cover(a[1])); std::printf("roads %.0f ms: %zu courses, %zu corners\n",Now()-t,plan.courses.size(),plan.corners.size()); t=Now();
    plan.Settle(chartworld::Crowd); std::printf("settled %.0f ms\n",Now()-t);
    for(int i=3;i<n;i++) {
        char name[64],view[8]=""; double x,y,cell; int w,h;
        if(std::sscanf(a[i],"%63[^:]:%lf:%lf:%lf:%d:%d:%7s",name,&x,&y,&cell,&w,&h,view)<6) continue;
        std::vector<uint8_t> px(size_t(w)*h*4),lit(size_t(w)*h);
        const int Part=std::getenv("PART")?std::atoi(std::getenv("PART")):256; const int nx=(w+Part-1)/Part,ny=(h+Part-1)/Part;
        std::atomic<int> spent{0};
        t=Now();
        chartworld::Crowd(nx*ny,[&](int k) {
            const int i0=k%nx*Part,j0=k/nx*Part; const double at=Now();
            plan.Paint(x+(i0-w*.5)*cell,y+(j0-h*.5)*cell,cell,std::min(Part,w-i0),std::min(Part,h-j0),&px[(size_t(j0)*w+i0)*4],w*4,&lit[size_t(j0)*w+i0],w);
            spent+=int((Now()-at)*1000.);
        });
        std::printf("%s: %d x %d of %.2f m in %.0f ms, %.1f ms for every 256 x 256\n",name,w,h,cell,Now()-t,spent/1000./(nx*ny));
        FILE* f=std::fopen((std::string(a[2])+"/"+name+".ppm").c_str(),"wb"); std::fprintf(f,"P6 %d %d 255\n",w,h);
        for(size_t k=0;k<px.size();k+=4) {
            double c[3]={px[k+2]/255.,px[k+1]/255.,px[k]/255.}; const double s=px[k+3]/255.,glow=lit[k/4]/255.;
            // The same as Tools/Kaart.py does on the card; b: waves on the beach, r: rain.
            const auto ease=[](double a0,double b0,double v) { const double q=std::clamp((v-a0)/(b0-a0),0.,1.); return q*q*(3.-2.*q); };
            const double grey=.30*c[0]+.59*c[1]+.11*c[2],sea=(1.-2.*s)*64.;
            if(s<.497 && std::strchr("bnr",view[0]) && view[0]) {
                const double wide=std::max(cell,.02),near=1.-ease(2.5,7.,wide),T=2.3,far=sea/17.+T*.11,crest=std::abs(far-std::floor(far)-.5)*17.,size=(.55+.35*std::sin(std::floor(far)*2.4))*(1.-ease(12.,34.,sea));
                double foam=(1.-ease(.7,.7+std::max(1.1,wide*1.2),crest))*size*.62; const double lap=1.6+1.1*std::sin(T*.7); foam=std::max(foam,(1.-ease(lap,lap+std::max(.8,wide),sea))*.75)*near;
                const double w3[3]={.95,.99,1.}; for(int q=0;q<3;q++) c[q]+=(w3[q]-c[q])*foam;
            }
            if(view[0]=='s' && s>.503) { const double keep=std::clamp((s-.5)*2.,0.,1.),cover=ease(0.,.9,1.1-(1.-keep)*.95)*.86,w3[3]={.93,.965,1.}; for(int q=0;q<3;q++) c[q]+=(w3[q]*(.60+.48*grey)-c[q])*cover; }
            if(view[0]=='r') for(int q=0;q<3;q++) c[q]=(grey+(c[q]-grey)*(s<.5?.72:.92))*.84;
            if(view[0]=='n') { const double night[3]={.22,.28,.53},lamp[3]={1.,.80,.42}; for(int q=0;q<3;q++) { const double d=c[q]*night[q],l=lamp[q]*.75+c[q]*.25; c[q]=d+(l-d)*glow; } }
            if(view[0]=='c') c[0]=c[1]=c[2]=s;
            uint8_t out[3]; for(int q=0;q<3;q++) out[q]=uint8_t(std::clamp(c[q],0.,1.)*255.+.5);
            std::fwrite(out,1,3,f);
        }
        std::fclose(f);
    }
}
