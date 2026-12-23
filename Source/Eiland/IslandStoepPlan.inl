// Made by Tools/ship/zee.py. Do not edit: change the plan there and run it again. The painted sea on the quay, in the ship's own metres.
#pragma once
namespace island
{
namespace stoep_
{
struct Pad { double x,y,yaw; int line; };
struct Bow { double west,east,y; };
inline constexpr double Paved=3.03,From=-84.00,Till=63.00,HoleX=37.20,HoleY=22.00,TailX=37.20,TailY=33.40,OctoX=35.70,OctoY=53.60,ArmIn=1.15,ArmOut=4.05,Swirl=0.30;
inline constexpr Pad Fishes[]={
    {36.23,-39.50,1.21,0},{37.56,-36.00,1.67,0},{37.22,-32.50,1.08,0},{39.07,-29.00,1.82,0},{38.17,-25.50,1.27,0},{39.27,-22.00,1.77,0},{38.55,-18.50,1.27,0},{39.65,-15.00,1.89,0},{38.50,-11.50,1.36,0},{39.25,-8.00,1.88,0},{38.11,-4.50,1.24,0},{39.32,-1.00,1.81,0},{38.48,2.50,1.26,0},{39.59,6.00,2.08,0},{36.60,11.40,-2.40,0},{36.28,48.00,-1.08,1},{38.14,44.50,-2.09,1},{36.14,41.00,-1.15,1},{37.70,37.50,-2.59,1},{32.30,34.20,-1.68,1},{31.95,31.00,-1.57,1},{31.95,27.80,-1.55,1},{32.00,24.70,-1.57,1},{32.00,21.20,-1.36,1},{32.70,18.00,-1.20,1},{33.80,15.20,-1.54,1}
};
inline constexpr int FishMany=26,FishFirst=15;
inline constexpr Bow Bows[]={{33.90,39.50,-73.00},{33.90,39.50,-67.00},{33.90,39.50,-61.00},{33.90,39.50,-55.00},{33.90,39.50,-49.00},{33.90,39.50,-43.00}};
inline constexpr int BowMany=6;
}
}
