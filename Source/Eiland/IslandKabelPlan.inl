// Written by Tests/Kabel.cpp (obj/kabel maak). Do not edit.
struct Paal { int town; double x,y,yaw; bool mirror; int to; };        // to: the next one, -1: down to the landing
constexpr Paal Palen[]={
    {0,2207.15,-253.50,-2.4547,true,1},
    {0,2433.67,-67.74,1.6720,false,2},
    {0,2463.45,-360.78,0.4204,false,3},
    {0,2218.42,-470.31,-2.0936,false,4},
    {0,2368.63,-209.63,0.5428,true,5},
    {0,2121.82,-358.50,-0.9001,false,6},
    {0,1890.92,-67.45,2.6098,false,0},
    {1,-1648.50,810.50,2.7278,true,8},
    {1,-1526.81,757.06,1.6702,false,9},
    {1,-1514.21,630.80,-1.9694,true,10},
    {1,-1399.06,904.21,0.3594,true,7},
    {1,-1838.50,1370.50,1.1071,false,12},
    {1,-1948.50,1150.50,2.8872,true,13},
    {1,-1448.50,1020.50,-2.5307,true,-1},
};
struct Neer { int from; double x,y; };                                 // where a round ends on the ground
constexpr Neer Landings[]={{13,-1305.15,1120.88},{-9,0.,0.}};
constexpr int Needle=0;                                               // to which one the long pair goes
