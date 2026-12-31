#pragma once
#include <array>
#include <algorithm>
namespace Kite
{
enum Part { Soil, Timber, Rock, TurbinePad, Quay, Hub, Link, Mill, Still, Farm, Lift };
enum View { Title, Build, Report, Airborne, Dead, Marooned };
enum Notice { Hello, Shift, Taken, Built, NotEnough, Occupied, Dry, Braced, Repaired,
              Rested, Calm, Priority, Existing, Treated, Healthy, Training, Shock };
constexpr int wind[]={2,1,2,1,3};
constexpr int needWater[]={2,3,2,3,4};
constexpr int strike[]={-1,7,11,13,17};
constexpr int woodCost[]={0,2,2,2,2};
constexpr int oreCost[]={1,1,1,0,2};
constexpr int Bit(int i){return 1<<i;}
struct Flow
{
    int live=0,mills=0,power=0,dew=0,meal=0,cells=0;
    bool still=false,field=false,lift=false;
};
struct Ledger
{
    int page=Title,day=1,moves=5,tile=12,wood=3,ore=3,water=3,food=3,hp=8;
    int mode=0,charge=0,night=0,note=Hello,seal=0,cut=0,damage=0;
    bool guide=false;
    std::array<int,25> site{{
        Timber,Rock,TurbinePad,Rock,Timber,
        Soil,Soil,Soil,Soil,Soil,
        TurbinePad,Soil,Hub,Soil,TurbinePad,
        Rock,Soil,Soil,Soil,Rock,
        Timber,Soil,Quay,Soil,Timber}};
    Flow recent;
    int Hazard()const{return strike[day-1];}
    int Wind()const{return wind[day-1];}
    int Demand()const{return needWater[day-1];}
    bool Move(char ch)
    {
        int dx=(ch=='D')-(ch=='A'),dy=(ch=='S')-(ch=='W');
        if(dx==0&&dy==0)return false;
        tile=std::clamp(tile%5+dx,0,4)+5*std::clamp(tile/5+dy,0,4);
        note=Shift;return true;
    }
    int Signature()const
    {
        long long sign=17;
        for(auto v:site)sign=(sign*13+v+1)%1000000007;
        return int(sign);
    }
    int Score()const{return 100*night+20*hp+40*charge+3*(water+food)+wood+ore+(page==Airborne?300:0);}
    bool Harvest()
    {
        int part=site[tile];
        if(part!=Timber&&part!=Rock){note=Dry;return false;}
        if(part==Timber)wood+=4;else ore+=4;
        site[tile]=Soil;note=Taken;
        return true;
    }
};
}
