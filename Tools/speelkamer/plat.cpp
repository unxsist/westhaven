// plat.cpp x0 x1 y0 y1 z [step]: a map in letters of what stands on a floor of his house (. free, 0-9 tenths of a metre high, # higher). g++ -std=c++20 -O2 -ISource/Eiland -ITests, with the three IslandRacebaan*.cpp
#include "RacebaanWereld.h"
#include <cstdio>
#include <cstdlib>
int main(int n,char** a){ racetest::Huis h; double x0=atof(a[1]),x1=atof(a[2]),y0=atof(a[3]),y1=atof(a[4]),z=atof(a[5]),st=n>6?atof(a[6]):.2;
 std::printf("       "); for(double x=x0;x<x1;x+=st) std::printf("%c",std::fabs(x-std::round(x))<st*.49?'0'+int(std::fmod(std::round(x)+100,10)):' '); std::puts("");
 for(double y=y0;y<y1;y+=st){ std::printf("%6.2f ",y); for(double x=x0;x<x1;x+=st){ // highest solid below z+2.0 that is over floor
   double top=0; for(double q=2.2;q>.03;q-=.04) if(!h.Vrij({x,y,z+q})) { top=q; break; }
   std::printf("%c",top<=0?'.':top<.1?',':top<1.?'0'+int(top*10):'#'); } std::puts(""); } }
