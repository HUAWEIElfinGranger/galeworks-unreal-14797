// Contract checks and full input routes. The same tests run against the candidate interface.
#include "Grid.h"
#include <iostream>
#include <string>
#include <cstdlib>
using namespace Kite;
int total=0;
void test(bool ok,const char* name)
{
    if(!ok){std::cerr<<"FAIL "<<name<<'\n';std::exit(1);}
    ++total;std::cout<<"OK "<<name<<'\n';
}
void press(Game& g,const std::string& route){for(char k:route)g.Key(k);}
Game run(const std::string& keys)
{
    Game g;press(g,keys);return g;
}
int main()
{
    const std::string one="XW1W2AAEDS3DD4", two=one+"XAFAWEDDDEASS1D2";
    const std::string three=two+"XAAS1DWWWEASSSS5AAEDDW";
    const std::string a=three+"FXDWFAA1A2DDDDSSEZXZZZZZ";
    const std::string b=three+"QQFXDWFZZZZXQZZZZZ";
    const std::string broken=three+"QQZXDWFZZZZXQZZZZZ";
    Game g=run("QZE1D");
    test(g.page==Title&&g.tile==12&&g.moves==5,"title locked");
    g=run("XZZZZZ");
    test(g.page==Report&&g.night==1&&g.hp==8&&g.food==1&&g.water==1,"first dusk");
    press(g,"12DMZQ");
    test(g.tile==12&&g.mode==0&&g.day==1&&g.moves==0,"report locked");
    g.Key('X');test(g.moves==5&&g.day==2&&g.Demand()==3&&g.Hazard()==7,"next day");
    g=run("XWWWWAAAA");test(g.tile==0&&g.moves==5,"boundaries");
    press(g,"EE");test(g.wood==7&&g.moves==4&&g.site[0]==Soil,"grove once");
    press(g,"DE");test(g.ore==7&&g.moves==3&&g.site[1]==Soil,"seam yield");
    press(g,"1");test(g.ore==6&&g.site[1]==Link&&g.moves==2,"build cleared");
    press(g,"1E");test(g.moves==2&&g.ore==6&&g.wood==7,"occupied");
    g=run("XHEW142MZQ");test(g.guide&&g.tile==12&&g.moves==5&&g.mode==0&&g.wood==3,"help freeze");
    press(g,"HR");test(!g.guide&&g.page==Title,"help close");
    g=run("X12345FME");test(g.moves==5&&g.ore==3&&g.wood==3&&g.site[12]==Hub,"hub guarded");
    g=run("XWW12345");test(g.site[2]==Mill&&g.moves==4&&g.Scan().mills==0,"stranded mill");
    g.Key('S');g.Key('1');test(g.Scan().power==2&&g.Scan().mills==1&&g.wood==1&&g.ore==1,"connect mill");
    g.Key('D');g.Key('3');test(g.site[8]==Soil&&g.moves==3&&g.ore==1&&g.note==NotEnough,"no partial spend");
    g=run("XW3D3");test(g.site[7]==Still&&g.site[8]==Soil&&g.note==Existing&&g.moves==4,"one still");
    g=run("XA4W4");test(g.site[11]==Farm&&g.note==Existing&&g.moves==4,"one farm");
    g=run("XSS15");test(g.site[22]==Lift&&g.moves==4&&g.wood==1&&g.ore==1&&!g.Scan().lift,"dock only");
    g=run("XWF1FF");test(g.seal==Bit(7)&&g.moves==3&&g.wood==2,"brace once");
    g=run("XQQQ");test(g.mode==0&&g.moves==5,"priority loop");
    g=run("XW1W2");
    g.site[6]=Link;g.site[11]=Link;g.site[8]=Link;g.site[13]=Link;
    test(g.Scan().mills==1&&g.Scan().power==2,"loop dedup");
    g.cut=Bit(7);test(g.Scan().mills==0,"cut removes relay");
    g.site[1]=Link;test(g.Scan().mills==1,"alternate path");
    g=run("X");
    g.site[7]=Still;g.site[2]=Mill;
    test(g.Scan().still&&g.Scan().mills==0,"terminal cannot relay");
    g=run("X");g.site[6]=Mill;
    test(g.Scan().mills==0,"no diagonals");
    g.site[11]=Link;g.site[10]=Link;g.site[9]=Mill;g.site[6]=Soil;
    test(g.Scan().mills==0,"no row wrap");
    g=run("XW1W2AAEDS3DD");
    Game pred=g.Forecast();
    test(g.night==0&&g.moves==1&&pred.water==4&&pred.food==1,"preview is pure");
    g.Key('4');
    test(g.page==Report&&g.water==4&&g.food==4&&g.hp==8&&g.wood==1&&g.ore==0&&g.recent.meal==3,"last job counts");
    Game h=g;press(h,"XZZZZ");
    pred=h.Forecast();
    test(h.cut==0&&pred.cut==Bit(7)&&pred.recent.power==0,"gust forecast");
    h.Key('Z');
    test(h.cut==Bit(7)&&h.recent.power==0&&h.water==1&&h.food==2&&h.note==Shock,"strike before flow");
    press(h,"XAF");
    test(h.cut==0&&h.seal==Bit(7)&&h.wood==0&&h.moves==4&&h.Scan().power==2&&h.note==Repaired,"repair flow");
    press(g,"XAF");
    test(g.Scan().dew==3&&g.Scan().meal==0,"water first");
    g.Key('Q');test(g.Scan().meal==3&&g.Scan().dew==0&&g.moves==4,"food first");
    press(g,"ZZZZ");test(g.water==1&&g.food==5&&g.cut==0&&g.hp==8,"braced in storm");
    g=run(two);test(g.night==2&&g.hp==8&&g.water==4&&g.food==5&&g.Scan().mills==2,"double wind");
    g=run(three);test(g.day==3&&g.moves==1&&g.charge==0&&g.Scan().cells==2&&g.Scan().lift,"charge from surplus");
    g.Key('Q');g.Key('Q');
    test(g.Scan().cells==3&&g.Scan().meal==0&&g.Scan().dew==3,"charge priority");
    g.Key('F');test(g.charge==3&&g.hp==8&&g.food==3&&g.water==5,"bank charge");
    g=run("X");g.day=5;g.charge=5;g.site[7]=Mill;g.site[13]=Mill;g.site[17]=Link;g.site[22]=Lift;g.seal=Bit(17);
    test(g.Scan().power==6&&g.Scan().cells==1,"charge ceiling");
    g.water=7;g.food=8;g.site[6]=Farm;g.site[11]=Link;g.site[16]=Still;
    pred=g.Forecast();
    test(pred.water==4&&pred.food==6&&pred.charge==6&&pred.page==Airborne,"store cap then consume");
    g.seal=0;g.charge=6;
    test(g.Forecast().page==Marooned,"live lift required");
    g=run("XZZZZZXZZZZZ");
    test(g.hp==3&&g.water==0&&g.food==0&&g.night==2,"shortage");
    press(g,"XM");test(g.hp==3&&g.moves==5&&g.note==NotEnough,"empty medicine");
    g.food=3;g.Key('M');test(g.hp==5&&g.food==1&&g.moves==4,"medicine");
    g.hp=7;g.food=4;press(g,"MM");test(g.hp==8&&g.food==2&&g.moves==3&&g.note==Healthy,"heal cap");
    g=run("XZZZZZXZZZZZXZZZZZ");
    test(g.day==3&&g.night==2&&g.hp==0&&g.page==Dead&&g.Score()==206,"death stops");
    press(g,"DQ1");test(g.page==Dead&&g.mode==0&&g.moves==0,"loss locked");
    g.Key('X');test(g.page==Build&&g.hp==8&&g.tile==12&&g.day==1&&g.moves==5,"retry");
    g=run(a);test(g.page==Airborne&&g.hp==8&&g.charge==6&&g.Scan().mills==3&&g.Score()==1235,"three mill win");
    g=run(b);test(g.page==Airborne&&g.hp==8&&g.charge==6&&g.Scan().mills==2&&g.Score()==1214,"two mill win");
    int changes=0;for(size_t i=0;i<b.size();++i)changes+=b[i]!=broken[i]?1:0;
    test(changes==1&&b.size()==broken.size(),"one key control");
    g=run(broken);test(g.page==Marooned&&g.hp==8&&g.cut==Bit(17)&&g.charge==5&&g.Score()==875,"missed brace");
    g.Key('R');test(g.tile==12&&g.hp==8&&g.page==Title&&g.charge==0&&g.seal==0&&g.cut==0,"reset");
    std::cout<<"TRIAL PASS "<<total<<"\n";
}
