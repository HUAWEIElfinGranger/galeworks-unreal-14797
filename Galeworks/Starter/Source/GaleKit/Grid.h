#pragma once
#include "Mesa.h"
namespace Kite
{
struct Game:Ledger
{
    // Isolated sandbox: navigate, gather and put down copper lines.
    Flow Scan()const{Flow f;f.live=Bit(12);return f;}
    Game Forecast()const{return *this;}
    void Key(char k)
    {
        if(k=='R'){*this=Game{};return;}
        if(k=='H'){guide=!guide;return;}
        if(guide)return;
        if(page==Title){if(k=='X')page=Build;return;}
        if(Move(k))return;
        if(k=='E'){Harvest();return;}
        if(k=='1'&&site[tile]==Soil&&ore>0){--ore;site[tile]=Link;note=Built;return;}
        note=Training;
    }
};
}
