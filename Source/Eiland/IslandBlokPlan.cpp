// The eight things that Bouwbot can build: see IslandBlokPlan.h. All of them are made for him to go into: a door without a threshold, stairs of one block at a time, light inside.
#include "IslandBlokPlan.h"
#include "IslandBlokWereld.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
int Vl(double v) { return int(std::floor(v)); }

// A house to live in: a red roof, a chimney, a bed and a table, a stair to the loft and flowers before the door.
Tekening Huis()
{
    Tekening t(13,12,13); const int a=1,b=11,v=2,h=10;         // the walls, from a to b and from v to h
    t.Doos(0,1,1,12,11,12,Lucht); t.Doos(0,0,1,12,0,4,Lucht); t.Doos(a,v,0,b,h,0,Plank); t.Doos(5,0,0,7,1,0,Pad);
    t.Muren(a,v,1,b,h,4,WolWit); t.Muren(a,v,1,b,h,1,SteenGlad); t.Muren(a,v,5,b,h,5,PlankDonker);
    for(int i:{a,b}) for(int j:{v,h}) t.Doos(i,j,1,i,j,5,Stam);
    t.Doos(6,v,1,7,v,2,Lucht); t.Doos(5,v,1,5,v,3,PlankDonker); t.Doos(8,v,1,8,v,3,PlankDonker); t.Doos(6,v,3,7,v,3,PlankDonker);
    for(int i:{3,10}) t.Doos(i-(i==10),v,2,i,v,3,Glas);
    for(int i:{a,b}) { t.Doos(i,4,2,i,5,3,Glas); t.Doos(i,8,2,i,8,3,Glas); } t.Doos(3,h,2,4,h,3,Glas); t.Doos(8,h,2,9,h,3,Glas);
    // The loft, and the roof over it.
    t.Doos(a+1,v+1,5,b-1,h-1,5,PlankDonker);
    for(int n=0;n<6;n++) { t.Doos(a-1+n,v-1,6+n-1,a-1+n,h+1,6+n-1,Baksteen); t.Doos(b+1-n,v-1,6+n-1,b+1-n,h+1,6+n-1,Baksteen); for(int i=a+n;i<=b-n;i++) { if(n) t.Zet(i,v,5+n,WolWit); if(n) t.Zet(i,h,5+n,WolWit); if(n && i>a+n && i<b-n) t.Doos(i,v+1,5+n,i,h-1,5+n,Lucht); } }
    t.Doos(6,v-1,11,6,h+1,11,Baksteen); for(int j:{v,h}) t.Doos(5,j,7,7,j,8,Glas);
    // The stair along the back wall, and the hole above it.
    for(int n=0;n<5;n++) t.Doos(2+n,h-1,1,2+n,h-1,1+n,n==4?PlankDonker:Plank);
    t.Doos(3,h-1,5,5,h-1,5,Lucht); t.Doos(3,h-1,6,5,h-1,7,Lucht);
    // What stands in it.
    t.Doos(9,8,1,10,8,1,WolRood); t.Doos(9,9,1,10,9,1,WolWit); t.Zet(8,9,1,PlankDonker); t.Zet(8,9,2,Lamp); t.Zet(2,4,1,HalfPlank); t.Zet(2,5,1,HalfPlank); t.Zet(10,4,1,PlankDonker); t.Zet(10,4,2,PompoenLach); t.Zet(6,6,4,Lamp);
    t.Doos(8,4,6,8,6,6,WolHemel); t.Zet(9,7,6,WolGeel); t.Zet(4,4,6,Lamp); t.Doos(3,5,8,3,5,12,SteenGlad);
    for(int i:{2,3,4,9,10}) t.Zet(i,1,1,i%3==0?BloemRood:i%3==1?BloemGeel:BloemBlauw);
    t.Zet(0,1,1,Lantaarn); t.Zet(12,1,1,Lantaarn); return t;
}

// A castle: four towers, a wall that he can walk on all the way round, a gate, a throne and flags in every colour.
Tekening Kasteel()
{
    constexpr int B=21; Tekening t(B,B,16); const uint8_t steen=SteenGlad;
    t.Doos(0,0,1,B-1,B-1,15,Lucht); t.Doos(2,2,0,B-3,B-3,0,Kei); t.Doos(9,0,0,11,14,0,Pad);
    // The walls: two blocks thick on top, so that he can walk there, with teeth on the outside.
    t.Muren(2,2,1,B-3,B-3,5,steen); t.Muren(3,3,5,B-4,B-4,5,Plank);
    for(int n=2;n<=B-3;n++) for(int m:{2,B-3}) { if(n%2==0) { t.Zet(n,m,6,steen); t.Zet(m,n,6,steen); } }
    for(int n=6;n<B-6;n+=4) for(int m:{2,B-3}) { t.Zet(m,n,3,Glas); if(m!=2) t.Zet(n,m,3,Glas); }
    // The towers.
    static constexpr uint8_t vlag[4]={WolRood,WolBlauw,WolGeel,WolPaars}; int w=0;
    for(int j:{0,B-5}) for(int i:{0,B-5}) {
        t.Doos(i,j,0,i+4,j+4,0,Kei); t.Muren(i,j,1,i+4,j+4,9,steen); t.Doos(i+1,j+1,1,i+3,j+3,8,Lucht); t.Doos(i,j,9,i+4,j+4,9,Plank); t.Doos(i+1,j+1,5,i+3,j+3,5,Plank);
        for(int a=0;a<5;a+=2) for(int b=0;b<5;b++) if(a==0 || a==4 || b==0 || b==4) { t.Zet(i+a,j+b,10,b%2?uint8_t(Lucht):steen); t.Zet(i+b,j+a,10,b%2?uint8_t(Lucht):steen); }
        t.Zet(i+2,j+(j?4:0),7,Glas); t.Zet(i+(i?4:0),j+2,7,Glas); t.Zet(i+2,j+(j?4:0),3,Glas); t.Zet(i+2,j+2,4,Lamp);
        // From the wall into the tower, and from the yard as well.
        const int di=i?i:i+4,dj=j?j:j+4; t.Doos(di,j?j+1:j+3,6,di,j?j+1:j+3,7,Lucht); t.Doos(i?i+1:i+3,dj,6,i?i+1:i+3,dj,7,Lucht);
        t.Doos(i+2,j+2,10,i+2,j+2,13,Berk); t.Doos(i+3,j+2,12,i+4,j+2,13,vlag[w]);
        // Inside it a stair to the top, and below it a small room with a treasure. Counted from the corner that looks at the yard.
        const auto op=[&](int a,int b,int k0,int k1,uint8_t s) { t.Doos(i+(i?4-a:a),j+(j?4-b:b),k0,i+(i?4-a:a),j+(j?4-b:b),k1,s); }; op(2,3,6,6,steen); op(1,3,6,7,steen); op(1,2,8,8,steen); op(2,3,9,9,Lucht); op(1,3,9,9,Lucht); op(1,2,9,9,Lucht); op(3,4,1,2,Lucht);
        static constexpr uint8_t schat[4]={KristalBlauw,KristalRoze,KristalGroen,Goud}; op(1,1,1,1,schat[w]); ++w;
    }
    // The gate.
    t.Doos(8,2,1,8,2,7,PlankDonker); t.Doos(12,2,1,12,2,7,PlankDonker); t.Doos(9,2,1,11,2,4,Lucht); t.Doos(9,2,5,11,2,5,PlankDonker); t.Doos(9,2,6,11,2,6,steen); t.Zet(10,2,7,Goud); t.Zet(8,2,8,Lantaarn); t.Zet(12,2,8,Lantaarn); for(int i:{8,12}) t.Zet(i,1,1,Lantaarn);
    // Two stairs from the yard to the wall.
    for(int n=0;n<5;n++) for(int kant:{0,1}) { const int i=kant?B-5:4,j=5+n; t.Doos(i,j,1,i,j,1+n,steen); t.Doos(i,j,2+n,i,j,4+n,Lucht); }
    // The hall at the back, with the throne.
    t.Doos(7,14,1,13,17,1,WolRood); t.Doos(9,15,1,11,17,1,Goud); t.Doos(9,17,2,11,17,2,Goud); t.Zet(10,16,2,WolPaars); t.Zet(9,16,2,Goud); t.Zet(11,16,2,Goud); t.Doos(10,17,3,10,17,4,Goud); t.Zet(10,17,5,KristalRoze); t.Zet(7,17,2,KristalBlauw); t.Zet(13,17,2,KristalGroen);
    t.Doos(9,8,1,11,10,1,Laat); t.Zet(7,8,1,BloemRood); t.Zet(13,8,1,BloemRood); t.Zet(7,11,1,BloemGeel); t.Zet(13,11,1,BloemGeel);
    return t;
}

// A lighthouse, red and white, with a stair that winds up along the inside and a lamp as large as a car.
Tekening Vuurtoren()
{
    constexpr int B=11,M=5,Op=20; Tekening t(B,B,28); const auto straal=[](int i,int j) { return std::hypot(double(i-M),double(j-M)); };
    for(int k=1;k<28;k++) for(int j=0;j<B;j++) for(int i=0;i<B;i++) if(straal(i,j)<5.6) t.Zet(i,j,k,Lucht);
    for(int j=0;j<B;j++) for(int i=0;i<B;i++) if(straal(i,j)<4.6) t.Zet(i,j,0,Kei);
    for(int k=1;k<=Op;k++) for(int j=0;j<B;j++) for(int i=0;i<B;i++) { const double r=straal(i,j); if(r<4.6 && r>=3.55) t.Zet(i,j,k,(k-1)/4%2?uint8_t(WolWit):uint8_t(WolRood)); }
    t.Doos(M,M,1,M,M,Op+1,SteenGlad);
    // The stair: one block up for every step round.
    std::vector<std::pair<int,int>> rond; for(int q=0;q<360;q++) { const double a=q*3.14159265/180.; const std::pair<int,int> c{M+int(std::lround(2.4*std::cos(a))),M+int(std::lround(2.4*std::sin(a)))}; if(rond.empty() || (rond.back()!=c && rond.front()!=c)) rond.push_back(c); }
    // Only steps to the side, never over a corner: between two that lie corner to corner comes a landing.
    std::vector<std::pair<int,int>> pad; for(size_t n=0;n<rond.size();n++) { const auto a=rond[n],b=rond[(n+1)%rond.size()]; pad.push_back(a); if(a.first!=b.first && a.second!=b.second) { const std::pair<int,int> c1{a.first,b.second},c2{b.first,a.second}; pad.push_back(straal(c1.first,c1.second)<straal(c2.first,c2.second)?c1:c2); } }
    size_t p=0; for(size_t n=0;n<pad.size();n++) if(pad[n].second<pad[p].second || (pad[n].second==pad[p].second && pad[n].first>pad[p].first)) p=n;      // it begins behind the door
    p=(p+3)%pad.size(); for(int k=1;k<=Op;k++) { const auto c=pad[p]; t.Zet(c.first,c.second,k,Plank); p=(p+1)%pad.size(); }
    for(int k:{6,12,17}) t.Zet(M,M,k,Lamp);
    // The door and the windows.
    t.Doos(M-1,0,1,M+1,1,1,Lucht); t.Doos(M,0,1,M,2,2,Lucht); t.Doos(M,1,3,M,1,3,PlankDonker); t.Doos(M-1,0,0,M+1,0,0,Pad); t.Zet(M-1,0,1,Lantaarn); t.Zet(M+1,0,1,Lantaarn); for(int k:{7,14}) { t.Zet(M,1,k,Glas); t.Zet(M,B-2,k,Glas); t.Zet(1,M,k+3,Glas); t.Zet(B-2,M,k+3,Glas); }
    // The gallery on top, the lamp and its hat.
    const auto voor=pad[(p+pad.size()-2)%pad.size()],daarvoor=pad[(p+pad.size()-3)%pad.size()];
    for(int j=0;j<B;j++) for(int i=0;i<B;i++) { const double r=straal(i,j); if(r<5.6) t.Zet(i,j,Op,t.At(i,j,Op)==Plank?uint8_t(Plank):uint8_t(PlankDonker)); if(r<5.6 && r>=4.7) t.Zet(i,j,Op+1,Hek); }
    for(const auto& c:{voor,daarvoor}) t.Zet(c.first,c.second,Op,Lucht);
    t.Zet(voor.first,voor.second,Op-1,Plank); { const auto c4=pad[(p+pad.size()-4)%pad.size()]; t.Zet(c4.first,c4.second,Op,Lucht); }
    for(int j=M-1;j<=M+1;j++) for(int i=M-1;i<=M+1;i++) t.Doos(i,j,Op+2,i,j,Op+4,GlimGeel);
    t.Doos(M,M,Op+1,M,M,Op+4,Lamp); for(int j=M-1;j<=M+1;j++) for(int i=M-1;i<=M+1;i++) if(i!=M || j!=M) t.Zet(i,j,Op+1,Lucht);
    for(int j=0;j<B;j++) for(int i=0;i<B;i++) { const double r=straal(i,j); if(r<3.3) t.Zet(i,j,Op+5,WolRood); if(r<1.6) t.Zet(i,j,Op+6,WolRood); }
    t.Zet(M,M,Op+7,Goud);
    return t;
}

// A bridge in a bow, away from him: wide enough for a car, with lanterns.
Tekening Brug()
{
    constexpr int L=25,B=7; Tekening t(B,L,9); const auto dek=[](int j) { return int(std::lround(3.*std::sin(3.14159265*(j+.5)/L)*1.18-.1)); };
    for(int j=0;j<L;j++) { const int h=std::clamp(dek(j),0,3); for(int i=0;i<B;i++) { t.Zet(i,j,h,i==0 || i==B-1?uint8_t(SteenGlad):j%4==1?uint8_t(PlankDonker):uint8_t(Plank)); for(int k=h+1;k<h+5;k++) t.Zet(i,j,k,Lucht); }
        for(int i:{0,B-1}) { t.Zet(i,j,h+1,j%6==0?uint8_t(SteenGlad):uint8_t(Hek)); if(j%6==0) t.Zet(i,j,h+2,Lantaarn); } if(h>0) for(int i=0;i<B;i++) if(const int o=j<L/2?dek(j-1):dek(j+1);o<h) t.Zet(i,j,h-1,SteenGlad); }
    return t;
}

// A ship with a mast, a sail in all the colours, a cabin, a wheel and a lookout.
Tekening Schip()
{
    constexpr int B=15,L=23,M=7; Tekening t(B,L,20); t.Doos(0,0,1,B-1,L-1,19,Lucht);
    const auto half=[](int j,int k) { double w=j<14?4.:4.-(j-13)*.42; w-=k==0?1.5:k==1?.7:0.; if(j<1) w-=1.; return std::max(0,int(std::floor(w+.3))); };
    for(int k=0;k<=4;k++) for(int j=0;j<L;j++) { const int w=half(j,k); if(j>20+k/2 || (k==0 && (j<1 || j>18))) continue; for(int i=M-w;i<=M+w;i++) t.Zet(i,j,k,k==3 && std::abs(i-M)==w?uint8_t(WolGeel):uint8_t(PlankDonker)); }
    // The hold is hollow, the deck lies over it.
    for(int k=1;k<=3;k++) for(int j=2;j<=18;j++) { const int w=half(j,k)-1; for(int i=M-w;i<=M+w && w>0;i++) t.Zet(i,j,k,k==3?uint8_t(Plank):uint8_t(Lucht)); }
    for(int j=1;j<=20;j++) { const int w=half(j,4); for(int i=M-w+1;i<=M+w-1;i++) t.Zet(i,j,4,Lucht); if(w<1) t.Zet(M,j,4,PlankDonker); } t.Doos(M,19,3,M,20,3,Plank);
    // The cabin at the back, with the wheel on top of it.
    t.Doos(M-3,1,4,M+3,5,6,WolWit); t.Doos(M-2,2,4,M+2,4,6,Lucht); t.Doos(M,5,4,M,5,5,Lucht); t.Zet(M-3,3,5,Glas); t.Zet(M+3,3,5,Glas); t.Doos(M-3,0,7,M+3,5,7,Plank); t.Zet(M-2,3,4,HalfPlank); t.Zet(M+2,2,4,WolRood); t.Zet(M-2,2,4,Lamp); t.Doos(M-2,0,4,M+2,0,6,PlankDonker); t.Doos(M-1,0,5,M-1,1,5,Glas); t.Doos(M+1,0,5,M+1,1,5,Glas);
    for(int i=M-3;i<=M+3;i++) t.Zet(i,0,8,Hek);
    for(int j=1;j<=5;j++) { t.Zet(M-3,j,8,Hek); t.Zet(M+3,j,8,Hek); } t.Zet(M,4,8,Hek); t.Zet(M,4,9,PlankDonker); t.Zet(M-3,0,9,Lantaarn); t.Zet(M+3,0,9,Lantaarn);
    for(int n=0;n<3;n++) t.Doos(M+2,8-n,4,M+2,8-n,4+n,Plank);
    t.Doos(M+2,5,8,M+2,5,9,Lucht);
    // The mast, the sail that bulges, the lookout and the flag.
    t.Doos(M,11,3,M,11,17,Stam); 
    static constexpr uint8_t wol[7]={WolRood,WolOranje,WolGeel,WolGroen,WolHemel,WolBlauw,WolPaars};
    for(int k=7;k<=13;k++) { const int buik=k==7 || k==13?12:13; for(int i=M-4;i<=M+4;i++) t.Zet(i,buik,k,wol[13-k]); if(buik==13 && (k==8 || k==12)) for(int i=M-4;i<=M+4;i++) t.Zet(i,12,k,wol[13-k]); } t.Doos(M-4,11,14,M+4,11,14,PlankDonker);
    t.Doos(M-1,10,15,M+1,12,15,Plank); t.Doos(M,11,16,M,11,18,Stam); for(int j=10;j<=12;j++) for(int i=M-1;i<=M+1;i++) if(i!=M || j!=11) t.Zet(i,j,16,Hek); t.Doos(M,9,17,M,10,18,WolRood);
    // The bowsprit and a lantern before it. And planks to come on board.
    t.Doos(M,21,4,M,22,5,Stam); t.Zet(M,21,5,Stam); t.Zet(M,22,4,Lucht); t.Zet(M,22,6,Lantaarn); t.Zet(M-1,16,4,Hooi); t.Zet(M+1,17,4,Pompoen);
    // Steps to come on board, from the land or out of the water; and a hatch to the hold, where something shines.
    for(int n=0;n<3;n++) t.Doos(M+5+n,14,0,M+5+n,15,3-n,Plank);
    t.Doos(M+4,14,4,M+4,15,4,Lucht); t.Doos(M+5,14,4,M+7,15,6,Lucht); t.Doos(M+3,14,3,M+4,15,3,Plank);
    t.Doos(M-2,8,3,M-2,10,3,Lucht); t.Zet(M-2,8,2,Plank); t.Zet(M-2,8,1,Plank); t.Zet(M-2,9,1,Plank); t.Zet(M-1,17,1,Goud); t.Zet(M,17,1,Goud); t.Zet(M,17,2,KristalRoze); t.Zet(M+1,16,1,KristalBlauw); t.Zet(M,4,2,Lamp);
    return t;
}

// A rocket on three fins, with a round window, seats inside and fire of light under it.
Tekening Raket()
{
    constexpr int B=11,M=5; Tekening t(B,B,26); const auto r=[](int i,int j) { return std::hypot(double(i-M),double(j-M)); }; t.Doos(0,0,1,B-1,B-1,25,Lucht);
    for(int j=0;j<B;j++) for(int i=0;i<B;i++) if(r(i,j)<5.3) t.Zet(i,j,0,(i+j)%2?SteenDonker:SteenGlad);
    for(int k=3;k<=23;k++) { const double w=k<18?3.4:3.4-(k-17)*.52; for(int j=0;j<B;j++) for(int i=0;i<B;i++) { const double a=r(i,j); if(a>=w) continue; const bool rand=a>=w-1.05 || k==3 || k>=22; const uint8_t kleur=k>=18?WolRood:k==17 || k==4?WolHemel:k==10?WolHemel:WolWit; t.Zet(i,j,k,rand?kleur:uint8_t(Lucht)); } }
    t.Doos(M,M,24,M,M,25,Goud);
    // The fins, and the fire.
    for(int n=0;n<4;n++) { const int di=n==0?1:n==1?-1:0,dj=n==2?1:n==3?-1:0; if(dj==-1) continue; for(int a=3;a<=5;a++) t.Doos(M+di*a,M+dj*a,a==3?2:1,M+di*a,M+dj*a,a==3?8:a==4?6:4,WolRood); }
    t.Doos(M-1,M-1,1,M+1,M+1,2,GlimOranje); t.Doos(M,M,1,M,M,2,GlimGeel); t.Zet(M-1,M-1,1,GlimRood); t.Zet(M+1,M+1,1,GlimRood);
    // The stair to the door, and the rooms: seats below, a bed under the roof.
    for(int n=0;n<3;n++) t.Doos(M-1,n,1,M,n,1+n,SteenGlad);
    t.Doos(M-1,2,4,M,2,5,Lucht); t.Doos(M-1,3,4,M,3,5,Lucht); t.Doos(M-1,2,3,M,2,3,SteenGlad); t.Zet(M+1,2,6,Lucht); t.Zet(M+1,0,1,Lantaarn); for(int i:{M-1,M}) for(int k:{4,5}) t.Zet(i,1,k,Lucht);
    t.Zet(M,2,8,Glas); t.Zet(M-1,2,8,Glas); t.Zet(M,2,9,Glas); t.Zet(M-1,2,9,Glas); for(int i:{M-3,M+3}) t.Doos(i,M,7,i,M,8,Glas); t.Doos(M-1,2,13,M,2,14,Glas);
    for(int j=M-2;j<=M+2;j++) for(int i=M-2;i<=M+2;i++) if(r(i,j)<2.35 && t.At(i,j,10)==Lucht && !(j==M+2 && i>=M-1 && i<=M+1)) t.Zet(i,j,10,SteenGlad);
    static constexpr int trap[6][2]={{2,0},{2,1},{1,1},{1,2},{0,2},{-1,2}}; for(int n=0;n<6;n++) t.Zet(M+trap[n][0],M+trap[n][1],4+n,WolHemel);
    t.Zet(M-2,M,4,WolBlauw); t.Zet(M-2,M+1,4,WolBlauw); t.Zet(M,M,17,Lamp); t.Zet(M+1,M-2,11,WolGeel); t.Zet(M-1,M-2,11,GlimBlauw); t.Zet(M+2,M,11,GlimGroen); t.Zet(M,M,10,Lamp);
    return t;
}

// A hen as high as a house, on her egg of gold. Through the door in her belly he comes into her warm inside.
Tekening Kip()
{
    constexpr int B=13,L=17,M=6; Tekening t(B,L,20); t.Doos(0,0,1,B-1,L-1,19,Lucht);
    const auto bol=[&](double ci,double cj,double ck,double ri,double rj,double rk,uint8_t s,bool hol,double dun=1.05) { for(int k=1;k<20;k++) for(int j=0;j<L;j++) for(int i=0;i<B;i++) { const double a=(i-ci)/ri,b=(j-cj)/rj,c=(k-ck)/rk,d=a*a+b*b+c*c; if(d>1.) continue; const double e=(i-ci)/(ri-dun),f=(j-cj)/(rj-dun),h=(k-ck)/(rk-dun); if(hol && e*e+f*f+h*h<1.) t.Zet(i,j,k,Lucht); else t.Zet(i,j,k,s); } };
    // She looks at him: her head is at the front, her tail behind.
    bol(M,9.,7.5,5.6,6.2,4.7,WolWit,true); t.Doos(M-1,14,9,M+1,15,12,WolWit); t.Doos(M,16,11,M,16,14,WolWit); t.Doos(M-1,15,12,M+1,15,13,WolWit); t.Doos(M-2,14,10,M+2,14,11,WolWit);
    bol(M,4.,13.,3.1,3.1,4.2,WolWit,true); t.Doos(M-1,4,9,M+1,6,11,Lucht);
    for(int n=0;n<3;n++) t.Doos(M,2+n*2,17,M,3+n*2,17+(n==1?2:1),WolRood);
    t.Doos(M-1,0,13,M+1,0,13,WolOranje); t.Doos(M-1,0,12,M+1,1,12,WolOranje); t.Doos(M-1,1,13,M+1,1,13,WolOranje); t.Doos(M,0,10,M,0,11,WolRood); t.Zet(M,1,11,WolRood);
    for(int i:{M-2,M+2}) { t.Doos(i,1,14,i,1,15,WolZwart); t.Zet(i,1,15,WolWit); t.Zet(i,1,14,WolZwart); }
    // Wings, legs and the nest.
    for(int kant:{-1,1}) { const int i=M+kant*6; t.Doos(i,7,6,i,12,8,WolGrijs); t.Doos(i,8,5,i,11,5,WolGrijs); t.Doos(i,12,9,i,13,9,WolGrijs); }
    for(int i:{M-3,M+3}) { t.Doos(i,8,1,i,8,3,WolOranje); t.Doos(i-1,6,1,i+1,7,1,WolOranje); t.Zet(i,5,1,WolOranje); }
    t.Doos(M-1,11,1,M+1,12,2,Goud); t.Doos(M-1,10,1,M+1,10,1,Goud); for(int i=M-3;i<=M+3;i++) for(int j:{9,14}) if(std::abs(i-M)<3) t.Zet(i,j,1,Hooi); for(int j=10;j<=13;j++) for(int i:{M-2,M+2}) t.Zet(i,j,1,Hooi); t.Doos(M-1,13,1,M+1,13,1,Hooi);
    // A stair to the door in her breast, a floor of hay, and light.
    for(int j=3;j<=15;j++) for(int i=0;i<B;i++) { const double a=(i-M)/4.9,b=(j-9.)/5.5; if(a*a+b*b<.62) t.Zet(i,j,4,Hooi); }
    for(int n=0;n<5;n++) t.Doos(M-1,n,1,M,n,std::min(4,n),Plank);
    t.Doos(M-1,0,1,M,0,1,Plank); t.Doos(M-1,0,2,M,0,4,Lucht); for(int j=1;j<=5;j++) t.Doos(M-1,j,std::min(4,std::max(1,j))+1,M,j,std::min(4,std::max(1,j))+2,Lucht); t.Doos(M-1,3,5,M,5,6,Lucht);
    t.Zet(M,9,11,Lamp); t.Zet(M-3,10,5,WolGeel); t.Zet(M+3,10,5,WolGeel); t.Zet(M+2,11,5,WolGeel); t.Zet(M,4,16,Lamp);
    return t;
}

// A slide: up a stair in a tower, and down over the ice with a bend in it.
Tekening Glijbaan()
{
    constexpr int B=11,L=23,H=9; Tekening t(B,L,16); t.Doos(0,0,1,B-1,L-1,15,Lucht);
    // The stair on the left goes up away from him; the platform at the back; the ice comes back on the right.
    for(int n=0;n<H;n++) { const int j=L-6-(H-1-n); t.Doos(1,j,1,2,j,1+n,n%2?uint8_t(Plank):uint8_t(PlankDonker)); t.Zet(0,j,2+n,Hek); }
    t.Doos(0,L-5,1,B-1,L-1,H-1,WolHemel); t.Doos(1,L-4,1,B-2,L-2,H-1,Lucht); t.Doos(0,L-5,H,B-1,L-1,H,Plank); t.Doos(4,L-5,1,5,L-5,2,Lucht); t.Zet(5,L-3,H-1,Lamp);
    for(int i=0;i<B;i++) { t.Zet(i,L-1,H+1,Hek); if(i==0 || i==B-1 || i==3 || i==4 || i==5) t.Zet(i,L-5,H+1,Hek); } for(int j=L-5;j<L;j++) { t.Zet(0,j,H+1,Hek); t.Zet(B-1,j,H+1,Hek); }
    for(int i:{0,B-1}) for(int j:{L-5,L-1}) t.Doos(i,j,H+1,i,j,H+4,Berk);
    t.Doos(0,L-5,H+5,B-1,L-1,H+5,WolRood); t.Doos(1,L-4,H+6,B-2,L-2,H+6,WolGeel); t.Zet(5,L-3,H+7,Lantaarn);
    // The ice: a step down every other block, with a rim on both sides.
    const int van=L-6; for(int n=0;n<=van;n++) { const int j=van-n,h=std::max(1,H-(n+1)/2); for(int i=6;i<=10;i++) { const bool rand=i==6 || i==10; t.Doos(i,j,1,i,j,h-1,rand?uint8_t(WolBlauw):n%4<2?uint8_t(WolWit):uint8_t(WolHemel)); t.Zet(i,j,h,rand?uint8_t(WolBlauw):uint8_t(Ijs)); t.Doos(i,j,h+1,i,j,h+4,Lucht); if(rand) t.Zet(i,j,h+1,WolBlauw); } }
    t.Doos(7,L-5,H,9,L-5,H,Ijs); t.Doos(7,L-5,H+1,9,L-5,H+1,Lucht); return t;
}
}

const Tekening& TekeningVan(int bouwsel)
{
    static const std::array<Tekening,Bouwsels> alle={Huis(),Kasteel(),Vuurtoren(),Brug(),Schip(),Raket(),Kip(),Glijbaan()};
    return alle[size_t(std::clamp(bouwsel,0,Bouwsels-1))];
}

Cel Van(const Tekening& t,const Plaats& p,int i,int j,int k)
{
    const int r=i-t.breed/2; switch(p.draai&3) { case 0: return {p.i+j,p.j+r,p.k+k}; case 1: return {p.i-r,p.j+j,p.k+k}; case 2: return {p.i-j,p.j-r,p.k+k}; default: return {p.i+r,p.j-j,p.k+k}; }
}
void Kader(const Tekening& t,const Plaats& p,Cel& van,Cel& tot)
{
    const Cel a=Van(t,p,0,0,0),b=Van(t,p,t.breed-1,t.diep-1,t.hoog-1); van={std::min(a.i,b.i),std::min(a.j,b.j),a.k}; tot={std::max(a.i,b.i),std::max(a.j,b.j),b.k};
}

namespace
{
bool Groen(uint8_t s) { const Vorm v=Van(s).vorm; return v==Vorm::Leeg || v==Vorm::Kruis || v==Vorm::Plat || v==Vorm::Loof || s==Stam || s==Berk || s==StamOerwoud || s==Cactus || s==HoedRood || s==Steel || s==HoedGloei; }      // what grows makes way
// The level of the land there: the layer of the highest block that is ground, or of the water on it.
int Maaiveld(const Grond& g,int i,int j,int van)
{
    for(int k=std::clamp(van,0,Hoog-1);k>=0;k--) { const uint8_t s=g.At(i,j,k); if(!Groen(s) || (k<Vloed && s==Lucht)) return k<Vloed && Groen(s)?Vloed-1:k; }
    return 0;
}
}

bool Zoek(const Grond& g,int bouwsel,double x,double y,double z,int draai,const std::vector<Bezet>& bezet,Plaats& uit)
{
    const Tekening& t=TekeningVan(bouwsel); const std::vector<uint8_t>& eerst=Basis().Alles(); const bool brug=bouwsel==int(Bouwsel::Brug),schip=bouwsel==int(Bouwsel::Schip);
    const Doorgang& poort=Hier(); const double px=poort.x-HoekX,py=poort.y-HoekY; const int van=Vl(z-Onder)+7;
    const auto past=[&](int ci,int cj,Plaats& p) {
        p={ci,cj,0,draai}; Cel a,b; Kader(t,p,a,b); if(a.i<2 || a.j<2 || b.i>Breed-3 || b.j>Breed-3) return false;
        // Room before and behind the gate, for him and for a car.
        if(b.i>px-7. && a.i<px+9. && b.j>py-6. && a.j<py+6.) return false;
        for(const Bezet& q:bezet) if(q.x>a.i-q.r && q.x<b.i+1+q.r && q.y>a.j-q.r && q.y<b.j+1+q.r) return false;
        // How the land lies there: what is most of it counts, and no part of it may be a cliff.
        int hoeveel[Hoog]={},n=0,nat=0; const auto telt=[&](int i,int j) { const Cel c=Van(t,p,i,j,0); const int h=Maaiveld(g,c.i,c.j,van); ++hoeveel[h]; ++n; const uint8_t s=g.At(c.i,c.j,h); nat+=Van(s).vorm==Vorm::Nat || Groen(s); };
        if(brug) { for(int i=0;i<t.breed;i++) telt(i,0); } else for(int j=0;j<t.diep;j+=2) for(int i=0;i<t.breed;i+=2) telt(i,j);
        int h=0; for(int k=0;k<Hoog;k++) if(hoeveel[k]>hoeveel[h]) h=k;
        if(!brug) { int weg=0; for(int k=0;k<Hoog;k++) if(std::abs(k-h)>4) weg+=hoeveel[k]; if(weg>n/8) return false; }
        p.k=h+(schip && nat<n/2?1:0); if(p.k<1 || p.k+t.hoog>Hoog-3) return false;
        // Nothing of what he made himself makes way for it, and no chest.
        for(int k=0;k<t.hoog;k++) for(int j=0;j<t.diep;j++) for(int i=0;i<t.breed;i++) { if(t.At(i,j,k)==Laat) continue; const Cel c=Van(t,p,i,j,k); const uint8_t s=g.At(c); if(s==Lucht) continue; if(s==Kist || s==Bodem || (s!=eerst[size_t(Plek(c.i,c.j,c.k))] && Van(s).vorm!=Vorm::Kruis)) return false; }
        return true;
    };
    const int ci=Vl(x),cj=Vl(y); for(int r=0;r<=30;r++) { double beste=1.e9; Plaats p; bool is=false; for(int b=-r;b<=r;b++) for(int a=-r;a<=r;a+=(std::abs(b)==r || r==0)?1:2*r) if(const double d=std::hypot(double(a),double(b));d<beste && past(ci+a,cj+b,p)) { beste=d; uit=p; is=true; } if(is) return true; }
    return false;
}

void Lijst(const Grond& g,int bouwsel,const Plaats& p,std::vector<Ruil>& uit)
{
    const Tekening& t=TekeningVan(bouwsel); uit.clear(); std::vector<uint8_t> staat;      // what stands there once it is ready to be built on
    const bool brug=bouwsel==int(Bouwsel::Brug),schip=bouwsel==int(Bouwsel::Schip); const auto zet=[&](const Cel& c,uint8_t s) { if(Binnen(c.i,c.j,c.k) && g.At(c)!=s) uit.push_back({Plek(c.i,c.j,c.k),g.At(c),s}); };
    for(int k=t.hoog-1;k>=0;k--) for(int n=0;n<t.breed*t.diep;n++) { const int j=n/t.breed,i=j%2?t.breed-1-n%t.breed:n%t.breed; if(t.At(i,j,k)!=Lucht) continue; const Cel c=Van(t,p,i,j,k); const uint8_t s=g.At(c); if(Van(s).vorm!=Vorm::Nat) zet(c,Lucht); else if(!schip || k>0) zet(c,Lucht); }
    // What stood on what went away, or leans on nothing now: a tree without its trunk. Leaves above it that were cut through stay as they are.
    if(!brug && !schip) for(int j=0;j<t.diep;j++) for(int i=0;i<t.breed;i++) if(t.At(i,j,0)!=Laat) {
        const Cel c=Van(t,p,i,j,0); int k=c.k-1; while(k>=std::max(0,c.k-9) && !Van(g.At(c.i,c.j,k)).Vast()) --k; for(int q=k+1;q<c.k;q++) zet({c.i,c.j,q},q<Vloed?uint8_t(PlankDonker):uint8_t(Kei)); }
    for(int k=0;k<t.hoog;k++) for(int n=0;n<t.breed*t.diep;n++) { const int j=n/t.breed,i=j%2?t.breed-1-n%t.breed:n%t.breed; const uint8_t s=t.At(i,j,k); if(s==Laat || s==Lucht) continue; const Cel c=Van(t,p,i,j,k);
        // A bridge does not go into the hill at its other end: there it is a step on it.
        if(brug && g.Vast(c.i,c.j,c.k) && !Groen(g.At(c)) && k<2 && j>3) continue;
        zet(c,s); }
    // Two pillars under a bridge, down to what is there.
    if(brug) for(int j:{t.diep/2-5,t.diep/2+5}) for(int i:{1,t.breed-2}) { int k=0; while(k<t.hoog && (t.At(i,j,k)==Laat || t.At(i,j,k)==Lucht)) ++k; for(int q=Van(t,p,i,j,k).k-1;q>=0;q--) { const Cel c=Van(t,p,i,j,0); if(g.Vast(c.i,c.j,q) && !Groen(g.At(c.i,c.j,q))) break; zet({c.i,c.j,q},SteenGlad); } }
}

// Seen from the corner, as if it stood on his hand: every point of the picture looks along its own line into the drawing.
void Teken(int bouwsel,std::vector<uint32_t>& uit) { Teken(TekeningVan(bouwsel),uit,.62,.50); }
void Teken(const Tekening& t,std::vector<uint32_t>& uit,double az,double op)
{
    uit.assign(size_t(Prent*Prent),0u);
    // From the front and a little from the right and above. The front of the drawing is j=0.
    const double dx=-std::sin(az)*std::cos(op),dy=std::cos(az)*std::cos(op),dz=-std::sin(op); const double rx=std::cos(az),ry=std::sin(az); const double ux=dy*0.-dz*ry,uy=dz*rx-dx*0.,uz=dx*ry-dy*rx; const double um=uz<0.?-1.:1.;
    double lo[2]={1.e9,1.e9},hi[2]={-1.e9,-1.e9}; for(int k=0;k<t.hoog;k++) for(int j=0;j<t.diep;j++) for(int i=0;i<t.breed;i++) if(const uint8_t s=t.At(i,j,k);s!=Laat && s!=Lucht) for(int q=0;q<8;q++) { const double X=i+(q&1),Y=j+(q>>1&1),Z=k+(q>>2&1),a=X*rx+Y*ry,b=(X*ux+Y*uy+Z*uz)*um; lo[0]=std::min(lo[0],a); hi[0]=std::max(hi[0],a); lo[1]=std::min(lo[1],b); hi[1]=std::max(hi[1],b); }
    const double maat=std::max(hi[0]-lo[0],hi[1]-lo[1])/(Prent-10.),ma=(lo[0]+hi[0])*.5,mb=(lo[1]+hi[1])*.5;
    constexpr int Fijn=2; const auto schiet=[&](double a,double b,double (&c)[4]) {
        double x=a*rx+b*ux*um-dx*90.,y=a*ry+b*uy*um-dy*90.,z=b*uz*um-dz*90.; double door=1.; c[0]=c[1]=c[2]=c[3]=0.;
        double s=0.; const double g0[3]={x,y,z},d[3]={dx,dy,dz},m[3]={double(t.breed),double(t.diep),double(t.hoog)}; double e=1.e9; for(int q=0;q<3;q++) { if(std::abs(d[q])<1.e-9) continue; double t0=(0.-g0[q])/d[q],t1=(m[q]-g0[q])/d[q]; if(t0>t1) std::swap(t0,t1); s=std::max(s,t0); e=std::min(e,t1); }
        int kant=2; for(int stap=0;s<e && stap<200;stap++) {
            const double w=s+1.e-6; const int i=Vl(x+dx*w),j=Vl(y+dy*w),k=Vl(z+dz*w); const uint8_t soort=t.At(i,j,k);
            if(stap==0) { double beste=1.e9; for(int q=0;q<3;q++) { const double v=g0[q]+d[q]*s,af=std::min(std::abs(v),std::abs(v-m[q])); if(af<beste) { beste=af; kant=q; } } }
            if(soort!=Laat && soort!=Lucht) {
                const Aard& A=Van(soort); const double fx=x+dx*w-i,fy=y+dy*w-j,fz=z+dz*w-k; bool raak=true; if(A.vorm==Vorm::Kruis) raak=false; else if(A.vorm==Vorm::Paal) raak=std::abs(((fx+dx*.4)-.5))<.3 && std::abs(((fy+dy*.4)-.5))<.3; else if(A.vorm==Vorm::Half) raak=fz<.55 || kant==2;
                if(raak) {
                    // Its colour, a little grain, and a dark line round every block.
                    const double licht=kant==2?1.10:kant==1?.86:.64; const double u=kant==0?fy:fx,v=kant==2?fy:fz; const double rand=std::min({u,1.-u,v,1.-v})<.07?.88:1.; const unsigned h=(unsigned(i*73+Vl(u*4.)*7)*2654435761u)^(unsigned(j*91+k*57+Vl(v*4.)*13)*2246822519u); const double korrel=.95+.10*double(h>>16&255u)/255.;
                    const double vlak=A.vorm==Vorm::Ruit?.55:1.,f=licht*rand*korrel; for(int q=0;q<3;q++) c[q]+=door*vlak*std::min(255.,double(A.kruimel>>(16-8*q)&255u)*f); c[3]+=door*vlak; door*=1.-vlak; if(door<.05) return;
                }
            }
            double beste=1.e9; int welk=2; for(int q=0;q<3;q++) { if(std::abs(d[q])<1.e-9) continue; const double p=g0[q]+d[q]*w,naar=d[q]>0.?std::floor(p)+1.:std::ceil(p)-1.; const double n=(naar-g0[q])/d[q]; if(n>s+1.e-7 && n<beste) { beste=n; welk=q; } } s=beste; kant=welk;
        }
    };
    for(int py=0;py<Prent;py++) for(int px=0;px<Prent;px++) { double som[4]={}; for(int q=0;q<Fijn*Fijn;q++) { double c[4]; schiet(ma+(px+(q%Fijn+.5)/Fijn-Prent*.5)*maat,mb-(py+(q/Fijn+.5)/Fijn-Prent*.5)*maat,c); for(int e=0;e<4;e++) som[e]+=c[e]/(Fijn*Fijn); }
        if(som[3]>.004) { const auto b=[&](double v) { return uint32_t(std::clamp(v,0.,255.)); }; uit[size_t(py*Prent+px)]=b(som[3]*255.)<<24|b(som[0]/som[3])<<16|b(som[1]/som[3])<<8|b(som[2]/som[3]); } }
}
}
