// From how high there is always snow on the island, as a picture of 640 x 490 pixels of 20 m: (metres + 100) / 900, the number of IslandSim's Snowline.
// The materials of buildings and streets read it (frost() in Tools/StadArt.py): Art/Stad/Tex/T_StadSneeuwgrens.png. Again whenever the land changes:
//   make -s -f Tools/gevel/toets.mk obj/n/alles.a && c++ -std=c++20 -O1 -ISource/Eiland -o obj/sneeuwgrens Tools/gevel/sneeuwgrens.cpp obj/n/alles.a && ./obj/sneeuwgrens | python3 Tools/gevel/sneeuwgrens.py
#include "IslandSim.h"
#include <algorithm>
#include <cstdio>
namespace island { double Snowline(double x,double y); }
int main()
{
    for(int j=0;j<490;j++) for(int i=0;i<640;i++) std::putchar(int(std::clamp((island::Snowline(-6390.+i*20.,-4890.+j*20.)+100.)/900.,0.,1.)*255.+.5));
}
