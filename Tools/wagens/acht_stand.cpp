// Prints Tools/wagens/acht_stand.py: where every piece of the block robot is (Source/Eiland/IslandBlokRobot.cpp), for its model. Run it again when that body changes:
//   g++ -std=c++20 -ISource/Eiland Tools/wagens/acht_stand.cpp Source/Eiland/IslandBlokRobot.cpp -o /tmp/stand && /tmp/stand > Tools/wagens/acht_stand.py
#include "IslandBlokRobot.h"
#include <cstdio>
using namespace island::blok::robot;
int main()
{
    std::puts("\"\"\"Written by Tools/wagens/acht_stand.cpp: place (ahead, right, up) and turn (x, y, z, w) of every piece of the block robot.\"\"\"");
    const auto tafel=[](const char* naam,const Plaats (&p)[Delen]) { std::printf("%s = {\n",naam); for(int k=0;k<Delen;k++) std::printf("    \"%s\": ((%.4f, %.4f, %.4f), (%.6f, %.6f, %.6f, %.6f)),\n",Naam(k),p[k].x,p[k].y,p[k].z,p[k].q[0],p[k].q[1],p[k].q[2],p[k].q[3]); std::puts("}"); };
    Plaats d[Delen]; Recht(d); tafel("RECHT",d); Stand s; s.vouw=0.; Houding(s,d); tafel("AUTO",d); s={}; s.snel=9.; s.fase=.12; Houding(s,d); tafel("LOOP",d); s={}; s.zwaai=1.; s.tijd=.3; Houding(s,d); tafel("ZWAAI",d);
}
