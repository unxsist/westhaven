// What makes the whole beautiful, as far as it can be counted: the mist of the morning lies in valleys, on land, spread over the archipelago.
#include "IslandNevel.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <cmath>
#include <cstdio>
using namespace island;
static int bad=0;
#define SAY(ok,...) do { if(!(ok)) { bad++; std::printf("FAILED " __VA_ARGS__); std::printf("\n"); } } while(0)
int main()
{
    LandShape(0.,0.);
    const auto t0=std::chrono::steady_clock::now(); const std::clock_t c0=std::clock(); const auto& all=nevel::Banks(); const double ms=1000.*double(std::clock()-c0)/CLOCKS_PER_SEC,wall=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();      // processor time: with fifty others on the machine the clock on the wall measures the queue
    std::printf("%zu banks of mist, found in %.0f ms of processor time (%.0f on the clock)\n",all.size(),ms,wall);
    SAY(all.size()>=10 && int(all.size())<=nevel::Most,"%zu banks",all.size());
    SAY(ms<900.,"looking for them takes %.0f ms",ms);
    int giants=0;
    for(const auto& b:all) {
        const auto c=shape::CountryAt(b.x,b.y); giants+=c.first==shape::Biome::Giants;
        std::printf("  (%6.0f,%6.0f) floor %4.0f reach %3.0f thick %.2f %s\n",b.x,b.y,b.z,b.reach,b.thick,shape::BiomeNames[int(c.first)]);
        SAY(b.z>=0. && b.z<700.,"a floor at %.1f",b.z); SAY(b.reach>=250. && b.reach<=600.,"reach %.0f",b.reach); SAY(b.thick>0. && b.thick<=1.,"thick %.2f",b.thick);
        for(const auto& o:all) SAY(&o==&b || std::hypot(o.x-b.x,o.y-b.y)>250.,"two banks at one spot (%.0f,%.0f)",b.x,b.y);
    }
    SAY(giants>=1,"no mist between the giant trees");
    // Where natuur-noord laid the path: well inside a bank, and among giants.
    { double best=1.e9; for(const auto& b:all) best=std::min(best,std::hypot(b.x+2463.,b.y+2585.)/b.reach); SAY(best<.75,"the path between the giants lies at %.2f of the reach of the nearest bank",best); }
    { const auto c=shape::CountryAt(all.front().x,all.front().y); SAY(c.first==shape::Biome::Giants || c.second==shape::Biome::Giants,"the first bank lies in %s",shape::BiomeNames[int(c.first)]); }
    // It comes and goes softly, is there at sunrise and gone at noon and at night, and no weather makes it more than whole.
    double was=nevel::Morning(0.); for(double h=0.;h<=24.;h+=.01) { const double m=nevel::Morning(h); SAY(std::abs(m-was)<.02,"it jumps at %.2f",h); SAY(m>=0. && m<=1.,"%.2f at %.2f",m,h); was=m; }
    SAY(nevel::Morning(6.6)>.8 && nevel::Morning(12.)==0. && nevel::Morning(22.)==0.,"the clock of the mist");
    Weather w; for(int k=0;k<int(Climate::Count);k++) for(double h=0.;h<24.;h+=.5) { w.Set(Climate(k),h); const double m=nevel::Much(w); SAY(m>=0. && m<=1.,"%.2f in weather %d at %.1f",m,k,h); if(Climate(k)==Climate::Storm) SAY(m<.35,"mist in a storm: %.2f at %.1f",m,h); }
    std::puts(bad?"FAILED":"Mooi: ALL PASS"); return bad!=0;
}
