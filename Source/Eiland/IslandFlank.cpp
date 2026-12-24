#include "IslandFlank.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace island::flank
{
const char* const Names[Many]={"Raam1","Raam2","Raam3","Raam4","Raam5","Raam6","Raam7","Raam8","RaamRond","Balkon1","Balkon2","Klimop1","Klimop2","Klimop3","Pijp","PijpTon","Katten","Potten","Lampje",
    "Walvis","Giraf","Octopus","Ballon","Vos","Vogel","Maan","Dino"};
namespace
{
struct Dice { uint32_t s; uint32_t Next() { s^=s<<13; s^=s>>17; s^=s<<5; return s; } int Of(int n) { return int(Next()%uint32_t(n)); } bool Luck(double p) { return (Next()%10000u)<p*10000.; } };
struct Art { int what; double wide,high; };
constexpr Art Arts[]={{Walvis,8.,6.5},{Giraf,3.5,10.4},{Octopus,8.,7.},{Ballon,5.2,8.4},{Vos,7.7,3.8},{Vogel,4.7,6.3},{Maan,4.,9.7},{Dino,7.8,7.}};
constexpr double Storey=3.3,Cell=.5;
}

std::vector<Piece> Dress(const std::vector<Wall>& walls,const std::function<bool(double,double,double)>& solid,const std::function<double(double,double)>& ground,Sum* sum)
{
    std::vector<Piece> all; std::vector<Piece> paintings;
    for(const Wall& w:walls) {
        const double ox=std::cos(w.yaw),oy=std::sin(w.yaw),rx=oy,ry=-ox;
        const int nu=int(w.half*2./Cell),nz=int((w.high-w.low)/Cell); if(nu<4 || nz<5) continue;
        const double left=-nu*Cell*.5;
        const uint32_t seed=uint32_t(std::lround(w.x*7.))*73856093u^uint32_t(std::lround(w.y*7.))*19349663u^uint32_t(std::lround(w.yaw*50.))*83492791u;
        Dice dice{seed|1u}; for(int k=0;k<4;k++) dice.Next();
        // Which part of it can be seen: nothing stands before it, and it is above the ground.
        std::vector<char> open(size_t(nu*nz),0); double most=-1e9; int seen=0;
        for(int i=0;i<nu;i++) {
            const double u=left+(i+.5)*Cell,px=w.x+rx*u,py=w.y+ry*u; const double soil=ground(px+ox*.5,py+oy*.5); most=std::max(most,soil);
            for(int j=0;j<nz;j++) {
                const double z=w.low+(j+.5)*Cell; if(z<soil+.2) continue;
                bool free=true; for(double far:{.45,1.15}) free=free && !solid(px+ox*far,py+oy*far,z);
                open[size_t(i*nz+j)]=free; seen+=free;
            }
        }
        if(seen*Cell*Cell<5.) continue;
        if(sum) { sum->bare+=seen*Cell*Cell; sum->walls++; }
        // The largest free rectangles of it, one after another.
        for(int round=0;round<4;round++) {
            int best=0,i0=0,i1=0,j0=0,j1=0; std::vector<int> run(size_t(nz)+1,0);
            for(int i=0;i<nu;i++) {
                for(int j=0;j<nz;j++) run[size_t(j)]=open[size_t(i*nz+j)]?run[size_t(j)]+1:0;
                std::vector<std::pair<int,int>> stack;
                for(int j=0;j<=nz;j++) {
                    int from=j;
                    while(!stack.empty() && stack.back().second>=run[size_t(j)]) { const auto [a,h]=stack.back(); stack.pop_back(); from=a; if(h>=4 && j-a>=5 && h*(j-a)>best) { best=h*(j-a); i0=i+1-h; i1=i+1; j0=a; j1=j; } }
                    stack.push_back({from,run[size_t(j)]});
                }
            }
            if(best*Cell*Cell<5.) break;
            for(int i=i0;i<i1;i++) for(int j=j0;j<j1;j++) open[size_t(i*nz+j)]=0;
            const double a=left+i0*Cell,b=left+i1*Cell,z0=w.low+j0*Cell,z1=w.low+j1*Cell,wide=b-a,high=z1-z0,mid=(a+b)*.5; const bool foot=z0<most+.9;
            const auto put=[&](int what,double u,double z,double scale=1.) { all.push_back({what,w.x+rx*u,w.y+ry*u,z,w.yaw,scale}); };
            if(sum) sum->dressed+=best*Cell*Cell;
            // A painting where there is room for one, never the same one twice within sight.
            double lonely=400.; for(const Piece& p:paintings) lonely=std::min(lonely,std::hypot(p.x-w.x,p.y-w.y));
            if(wide>=3.2 && high>=4.4 && dice.Luck(wide>=6. && high>=8. && lonely>45.?.80:wide>=5.?.42:.26)) {
                const Art* pick=nullptr; double score=.0,size=1.;
                for(const Art& art:Arts) {
                    const double s=std::min({(wide-.5)/art.wide,(high-(foot?1.3:.7))/art.high,1.7}); if(s<.5) continue;
                    double near=260.; for(const Piece& p:paintings) if(p.what==art.what) near=std::min(near,std::hypot(p.x-w.x,p.y-w.y)); if(near<90.) continue;
                    const double cover=s*s*art.wide*art.high/(wide*high),now=cover+near/500.+dice.Of(100)*.002; if(cover>.36 && now>score) { score=now; pick=&art; size=s; }
                }
                if(pick) {
                    const double rest=high-pick->high*size,z=z0+std::min(rest*.5,foot?1.1+rest*.2:rest*.5);
                    put(pick->what,mid,z,size); paintings.push_back(all.back()); if(sum) sum->paintings++;
                    if(rest-(z-z0)>.45) put(Lampje,mid,z+pick->high*size+.12);
                    if(foot && wide-pick->wide*size>1.4 && high>4.) { double top=z1-.05; for(;top-3.1>=z0+3.0;top-=3.1) put(Pijp,b-.28,top-3.1); put(PijpTon,b-.28,std::max(z0,top-3.1)); }
                    continue;
                }
            }
            // Ivy from the ground, on one side; the windows keep the rest of the wall.
            double from=a,till=b;
            if(foot && high>=4.6 && dice.Luck(.24)) {
                const int kind=high>=7. && dice.Luck(.5)?Klimop2:dice.Luck(.5)?Klimop1:Klimop3; const double broad=kind==Klimop2?2.4:3.4;
                if(wide>=broad+.2) {
                    const bool right=dice.Luck(.5); put(kind,right?b-broad*.5:a+broad*.5,z0,std::min(1.35,(high-.3)/(kind==Klimop1?4.2:kind==Klimop2?6.4:5.2)));
                    if(right) till-=broad+.1; else from+=broad+.1;
                }
            }
            else if(foot && high>=6.6 && wide>=3.4 && dice.Luck(.10)) { put(Katten,a+1.6,z0); from+=3.2; }
            else if(foot && high>=3.4 && wide>=3.6 && dice.Luck(.16)) { put(Potten,mid,z0+.55); if(high>6.4) for(int i=i0;i<i1;i++) for(int j=j0+7;j<j1;j++) open[size_t(i*nz+j)]=1; continue; }      // what is above them comes in the next round
            // A pipe down the corner, over a barrel.
            if(foot && high>4.2 && till-from>3.2 && dice.Luck(.6)) {
                double top=z1-.05; for(;top-3.1>=z0+3.0;top-=3.1) put(Pijp,till-.30,top-3.1);
                put(PijpTon,till-.30,std::max(z0,top-3.1)); till-=.75;
            }
            const double room=till-from; if(room<1.7) continue;
            static const int Old[]={Raam1,Raam2,Raam3,Raam1,Raam4},New[]={Raam6,Raam8,Raam7};
            const int kind=w.old?Old[dice.Of(5)]:New[dice.Of(3)]; const double need=kind==Raam2 || kind==Raam3?2.5:kind==Raam6 || kind==Raam8?2.6:2.0;
            const bool plain=room<need; const int use=plain?(w.old?int(Raam1):int(Raam7)):kind; const double pitch=std::max(plain?1.9:need,w.old?2.5:2.8); const int columns=std::max(1,int((room-.1)/pitch)); const double step=room/columns;
            const int balcony=room>=4.8 && dice.Luck(.6)?dice.Of(columns):-1;
            const double tall=use==Raam7?2.3:use==Raam3?1.95:1.8;
            int rows=0;
            for(double sill=w.floor+.95+Storey*std::ceil((z0+.15-w.floor-.95)/Storey);sill+tall<=z1-.1;sill+=Storey,rows++) for(int c=0;c<columns;c++) {
                const double u=from+step*(c+.5);
                if(c==balcony && sill-1.05>=z0+.1 && sill-.95>most+2.9 && sill+1.75<z1) { put(w.old?Balkon1:Balkon2,u,sill-1.05); if(sum) sum->windows++; continue; }
                if(dice.Luck(.11)) continue;
                const int one=w.old && dice.Luck(.13)?(step>2.9?Raam4:Raam5):use;
                put(one,u,sill); if(sum) sum->windows++;
            }
            // Under the gable, or on a wall too low for a storey: a round one.
            if(!rows && high>=1.6 && wide>=1.6) { put(RaamRond,(from+till)*.5,z0+std::max(.3,(high-1.1)*.5)); if(sum) sum->windows++; }
        }
    }
    return all;
}
}
