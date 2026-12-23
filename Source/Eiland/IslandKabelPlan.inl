// Written by Tests/Kabel.cpp (obj/kabel maak). Do not edit.
struct Paal { int town; double x,y,yaw; bool mirror; int to; };        // to: the next one, -1: down to the landing
constexpr Paal Palen[]={
    {0,2211.58,-253.50,-0.3598,false,1},
    {0,1976.11,-164.93,2.0582,true,2},
    {0,2144.26,-482.16,-3.0771,true,3},
    {0,2310.42,-471.42,-0.6640,true,4},
    {0,2049.09,-266.91,2.9415,true,5},
    {0,2377.50,-333.50,-1.7782,true,6},
    {0,2433.87,-65.55,0.7019,true,0},
    {1,-1648.50,810.50,2.7278,true,8},
    {1,-1526.81,757.06,1.6702,false,9},
    {1,-1514.21,630.80,-1.9694,true,10},
    {1,-1399.06,904.21,0.3594,true,7},
    {1,-1838.50,1370.50,1.1071,false,12},
    {1,-1948.50,1150.50,-2.5000,true,13},
    {1,-1533.50,1460.50,1.7175,false,14},
    {1,-1468.50,1020.50,-2.7925,true,-1},
};
struct Neer { int from; double x,y; };                                 // where a round ends on the ground
constexpr Neer Landings[]={{14,-1304.05,1080.35},{-9,0.,0.}};
constexpr int Needle=4;                                               // to which one the long pair goes
