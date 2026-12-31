#pragma once
#include "Mesa.h"
namespace Kite
{
struct Game:Ledger
{
    Flow Scan()const
    {
        // Only the central hub and sound lines relay. End devices never relay.
        Flow f;
        int queue[25]={12};
        int front=0,tail=1;
        f.live=Bit(12);
        while(front<tail)
        {
            int a=queue[front++];
            for(int v:{a-5,a+5,a-1,a+1})
            {
                if(v<0||v>=25||((v-a==1||v-a==-1)&&v/5!=a/5))continue;
                if((f.live&Bit(v))||(cut&Bit(v)))continue;
                int kind=site[v];
                if(kind<Link)continue;
                f.live|=Bit(v);
                if(kind==Link)queue[tail++]=v;
                else if(kind==Mill)++f.mills;
                else if(kind==Still)f.still=true;
                else if(kind==Farm)f.field=true;
                else if(kind==Lift)f.lift=true;
            }
        }
        f.power=f.mills*Wind();
        int units=f.power;
        auto pump=[&](){if(units>0&&f.still){f.dew=3;--units;}};
        auto grow=[&](){if(units>0&&f.field){f.meal=3;--units;}};
        auto load=[&](){if(f.lift){f.cells=std::min({3,units,6-charge});units-=f.cells;}};
        if(mode==2){load();pump();grow();}
        else if(mode==1){grow();pump();load();}
        else {pump();grow();load();}
        return f;
    }
    void Dusk()
    {
        int hit=Hazard();
        if(hit>=0&&site[hit]==Link&&!(seal&Bit(hit)))
        {
            cut|=Bit(hit);note=Shock;
        }
        recent=Scan();
        charge+=recent.cells;
        water=std::min(8,water+recent.dew)-Demand();
        food=std::min(8,food+recent.meal)-2;
        damage=2*std::max(0,-water)+std::max(0,-food);
        hp=std::max(0,hp-damage);
        water=std::max(0,water);food=std::max(0,food);
        if(!hp){page=Dead;return;}
        ++night;
        if(day==5)page=(recent.lift&&charge==6)?Airborne:Marooned;
        else page=Report;
    }
    Game Forecast()const
    {
        Game copy=*this;
        if(page==Build)copy.Dusk();
        return copy;
    }
    bool Pay(int trees,int stones)
    {
        if(wood<trees||ore<stones){note=NotEnough;return false;}
        wood-=trees;ore-=stones;return true;
    }
    bool Place(int n)
    {
        const int part=site[tile],item=Link+n;
        const int terrain=item==Mill?TurbinePad:item==Lift?Quay:Soil;
        if(part!=terrain){note=Occupied;return false;}
        if((item==Still||item==Farm)&&std::find(site.begin(),site.end(),item)!=site.end())
        {note=Existing;return false;}
        if(!Pay(woodCost[n],oreCost[n]))return false;
        site[tile]=item;note=Built;return true;
    }
    bool Reinforce()
    {
        int mask=Bit(tile);
        if(site[tile]!=Link||(seal&mask)){note=Occupied;return false;}
        if(!Pay(1,0))return false;
        note=(cut&mask)?Repaired:Braced;
        cut&=~mask;seal|=mask;return true;
    }
    bool Job(char k)
    {
        if(k>='1'&&k<='5')return Place(k-'1');
        if(k=='E')return Harvest();
        if(k=='F')return Reinforce();
        if(k=='Z'){note=Rested;return true;}
        if(k=='M')
        {
            if(hp>=8){note=Healthy;return false;}
            if(food<2){note=NotEnough;return false;}
            food-=2;hp=std::min(8,hp+2);note=Treated;return true;
        }
        return false;
    }
    void Key(char k)
    {
        if(k=='R'){*this=Game{};return;}
        if(k=='H'){guide=!guide;return;}
        if(guide)return;
        if(page==Title||page>=Airborne)
        {
            if(k=='X'){*this=Game{};page=Build;}
            return;
        }
        if(page==Report)
        {
            if(k=='X'){++day;moves=5;page=Build;note=Calm;damage=0;}
            return;
        }
        if(Move(k))return;
        if(k=='Q'){mode=(mode+1)%3;note=Priority;return;}
        if(Job(k)&&--moves==0)Dusk();
    }
};
}
