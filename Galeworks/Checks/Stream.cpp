#include "Grid.h"
#include <string>
#include <iostream>
void emit(const Kite::Game& g,int i)
{
    const auto f=g.Scan();
    const int fields[]={i,g.page,g.day,g.moves,g.tile,g.wood,g.ore,g.water,g.food,g.hp,g.mode,
        g.charge,g.night,g.note,int(g.guide),f.mills,int(f.still),int(f.field),int(f.lift),f.power,
        f.live,g.seal,g.cut,g.Signature(),g.Score()};
    for(auto v:fields)std::cout<<v<<' ';
    std::cout<<'\n';
}
int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string route;
    while(std::getline(std::cin,route))
    {
        int i=0;
        Kite::Game g;
        for(char c:route)
        {
            g.Key(c);
            emit(g,++i);
            emit(g.Forecast(),i);
        }
    }
}
