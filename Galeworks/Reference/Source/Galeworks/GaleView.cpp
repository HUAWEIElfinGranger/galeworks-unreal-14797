#include "GaleMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
#include <cmath>

namespace Zephyr
{
using Col=FLinearColor;
using Pt=FVector2D;
inline Col Color(const uint32 RGB)
{
    return Col::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255));
}
inline FString N(int V){return FString::FromInt(V);}
inline FString D2(int V){return FString::Printf(TEXT("%02d"),V);}
inline FString Sign(int V){return (V>0?TEXT("+"):TEXT(""))+N(V);}

class InkRun final : public FCanvasTextItem
{
public:
    using FCanvasTextItem::FCanvasTextItem;
    Pt Measure() const {return GetTextSize(1.f);}
};
class Pen
{
public:
    ASkyBoard& H;
    UCanvas* Sheet;
    UFont* Font;

    TArray<FCanvasUVTri> Tris;
    Pen(ASkyBoard& In,UCanvas* C):H(In),Sheet(C),Font(UEngine::GetLargeFont())
    {

        Tris.Reserve(22000);
    }
    Pt XY(Pt V)const{return V*double(H.Unit)+Pt(H.Left,H.Top);}
    void Tri(Pt A,Pt B,Pt C,Col C1,Col C2,Col C3)
    {
        auto& T=Tris.AddDefaulted_GetRef();
        T.V0_Pos=XY(A); T.V1_Pos=XY(B); T.V2_Pos=XY(C);
        T.V0_Color=C1; T.V1_Color=C2; T.V2_Color=C3;
        T.V0_UV=T.V1_UV=T.V2_UV=Pt::ZeroVector;
    }
    void Face(Pt A,Pt B,Pt C,Col V){Tri(A,B,C,V,V,V);}
    void Quad(Pt A,Pt B,Pt C,Pt D,Col V){Face(A,B,C,V);Face(C,D,A,V);}
    void Sky(float X,float Y,float W,float B,Col Sun,Col Sea)
    {
        Tri({X,Y},{X+W,Y},{X,Y+B},Sun,Sun,Sea);
        Tri({X+W,Y},{X+W,Y+B},{X,Y+B},Sun,Sea,Sea);
    }
    void Block(float X,float Y,float W,float B,Col C){Sky(X,Y,W,B,C,C);}
    void Disk(float X,float Y,float Rx,float Ry,Col Ink,int Count=28)
    {
        Pt Prev(X+Rx,Y);
        for(int I=1;I<=Count;++I)
        {
            const float V=2*PI*I/Count;
            const Pt Next(X+Rx*FMath::Cos(V),Y+Ry*FMath::Sin(V));
            Face(Pt(X,Y),Prev,Next,Ink);
            Prev=Next;
        }
    }
    void Flush()
    {
        if(Tris.Num()){Sheet->K2_DrawTriangle(nullptr,MoveTemp(Tris));Tris.Reset();}
    }
    void Rect(float X,float Y,float W,float Height,Col C)
    {
        H.DrawRect(C,H.Left+X*H.Unit,H.Top+Y*H.Unit,W*H.Unit,Height*H.Unit);
    }
    void Label(float X,float Y,float Size,const FString& S,Col C,float Limit=1000,float Align=0)
    {
        if(S.IsEmpty()) return;
        auto Info=Font->GetLegacySlateFontInfo();
        Info.Size=FMath::Max(7.f,FMath::RoundToFloat(Size*H.Unit*.672f));
        if(Size>=20) Info.TypefaceFontName=FName(TEXT("Bold"));
        InkRun Run(Pt::ZeroVector,FText::AsCultureInvariant(S),Info,C);
        const Pt Dim=Run.Measure();
        const float Fit=FMath::Min(1.f,float(Limit*H.Unit/FMath::Max(1.,Dim.X)));
        Run.Scale=Pt(Fit,Fit);
        Run.Position=Pt(FMath::RoundToDouble(H.Left+X*H.Unit-Dim.X*Fit*Align),
                        FMath::RoundToDouble(H.Top+Y*H.Unit-Dim.Y*Fit*.50));
        Sheet->DrawItem(Run);
    }
    static Pt dir(double A){return {std::cos(A),std::sin(A)};}
    void Dot(Pt O,double R,Col C,int J=24){Disk(O.X,O.Y,R,R,C,J);}
    void Wire(Pt A,Pt B,double W,Col C){
        const auto D=B-A;
        const Pt Nrm=Pt(-D.Y,D.X).GetSafeNormal()*(W*.5);
        Quad(A+Nrm,B+Nrm,B-Nrm,A-Nrm,C);
    }
    void Ring(Pt O,double R,double W,Col C,int S=54,double Start=0.,double Extent=6.283185307){
        Pt P=dir(Start);
        for(int I=1;I<=S;I++){
            const auto Q=dir(Start+Extent*I/S);
            Quad(O+P*R,O+P*(R+W),O+Q*(R+W),O+Q*R,C);P=Q;
        }
    }
    void Star(Pt O,double R,Col C,double A=0){
        Pt Prev=dir(A)*R;
        for(int I=1;I<=8;I++){
            const auto Q=dir(A+PI*I/4.)*(I%2?R*.33:R);
            Face(O,O+Prev,O+Q,C);Prev=Q;
        }
    }
    void Arrow(Pt O,double A,double R,Col C){
        const Pt D=dir(A), Rgt=dir(A+HALF_PI);
        Face(O+D*R,O-D*R*.53+Rgt*R*.78,O-D*R*.53-Rgt*R*.78,C);
    }
    void Halo(Pt O,double R,Col C,Col Outer){
        Pt Prev(R,0);
        for(int I=1;I<=40;I++){
            const auto Q=dir(2*PI*I/40.)*R;
            Tri(O,O+Prev,O+Q,C,Outer,Outer);Prev=Q;
        }
    }

    void Jewel(Pt o,double r,Col c){
        Quad(o+Pt(0,-r),o+Pt(.7*r,0),o+Pt(0,r),o-Pt(.7*r,0),c);
    }
    void Box(float x,float y,float w,float h,Col c,float bevel=9){
        Block(x+bevel,y,w-2*bevel,h,c);
        Quad({x,y+bevel},{x+bevel,y},{x+bevel,y+h},{x,y+h-bevel},c);
        Quad({x+w-bevel,y},{x+w,y+bevel},{x+w,y+h-bevel},{x+w-bevel,y+h},c);
    }
};
using Kite::Game;
const Col deep=Color(0x102b3b), dark=Color(0x0a2031), blue=Color(0x1b424e),
    aqua=Color(0x54dfca),ice=Color(0xb8f5dd), white=Color(0xfff6d6), gray=Color(0xabcccb),
    sky=Color(0x73bbbe), sun=Color(0xffce66), corn=Color(0xf7b541),burn=Color(0xc47136),
    bark=Color(0x713c33), clay=Color(0x9e5032), coral=Color(0xf57248), fire=Color(0xff805e),
    leaf=Color(0x467667), pine=Color(0x235e59), grass=Color(0xa0bc69), sand=Color(0xeaba70),
    wheat=Color(0xf9d882),rock=Color(0x447287),slate=Color(0x315266),rim=Color(0x533630);
inline Pt At(int j){return {164.+158*(j%5),197.+104*(j/5)};}
FString Cell(int j){return j<0?TEXT("None"):FString::Printf(TEXT("%c%d"),'A'+j%5,1+j/5);}
const char* const Names[]={"Open ground","Cedar grove","Copper seam","Wind ridge","Lift platform","Dispatch hall","Copper line","Windmill","Dew still","Terrace farm","Sky lift"};
const char* const Notes[]={"Select C2 with W. Place a line with 1.","Surveying. Move the cursor with WASD.","Gathered four units. The land is clear.","Structure placed. Cyan means linked.","Missing supplies. No work spent.","Wrong site or already fitted.","No grove or copper to gather here.","Line braced against all gusts.","Repaired and braced for future gusts.","Waited for one work shift.","New day. Check the next gust.","Dusk priority changed for free.","Only one of this facility may be built.","Meal used. Colony health restored.","Already at full health.","Training uses E and 1 only.","An unbraced line snapped."};
const char* const Modes[]={"Water   >   Food   >   Lift","Food   >   Water   >   Lift","Lift   >   Water   >   Food"};
FString SiteText(const Game& g)
{
    int v=g.site[g.tile];int b=Kite::Bit(g.tile);
    if(v==Kite::Timber)return TEXT("E    Gather 4 timber");
    if(v==Kite::Rock)return TEXT("E    Gather 4 copper");
    if(v==Kite::TurbinePad)return TEXT("2    Build a windmill");
    if(v==Kite::Quay)return TEXT("5    Build the sky lift");
    if(v==Kite::Soil)return TEXT("1    Line      3    Still      4    Farm");
    if(g.cut&b)return TEXT("F    Repair and brace");
    if(v==Kite::Link&&!(g.seal&b))return TEXT("F    Brace before the gust");
    if(v==Kite::Hub)return TEXT("Relay origin    /    four sides");
    return (g.Scan().live&b)?TEXT("Connected to dispatch"):TEXT("Offline    /    add a line");
}
void Cloud(Pen& p,Pt h,double r,Col c)
{
    p.Disk(h.X,h.Y,r,r*.12,c);
    p.Disk(h.X-r*.27,h.Y-r*.08,r*.32,r*.20,c);
    p.Disk(h.X+r*.10,h.Y-r*.15,r*.33,r*.26,c);
    p.Disk(h.X+r*.43,h.Y-r*.07,r*.26,r*.19,c);
}
void Horizon(Pen& p,double time)
{
    p.Sky(0,0,1440,810,Color(0x72bfce),Color(0xffd29a));
    p.Halo({328,240},338,Color(0xffdf98),Color(0x94cace));
    p.Dot({328,240},105,Color(0xffedae),80);
    for(int i=0;i<8;++i)Cloud(p,{19.+197*i+std::sin(time*.17+i)*36,134.+(i*83)%160},48.+i*7,Color(0xffedca));
    for(int level=0;level<3;++level){
        Col c[]={Color(0x87b3b3),Color(0x548f9c),Color(0x366a7e)};
        Col shade[]={Color(0x6aa5ac),Color(0x427888),Color(0x255469)};
        for(int j=-1;j<13;++j){
            double x=135*j+level*53,y=258+level*124+((j+2)*167+level*42)%146;
            p.Face({x,y},{x-223,810},{x+82,810},c[level]);
            p.Face({x,y},{x+82,810},{x+269,810},shade[level]);
            p.Face({x,y},{x-41,y+101},{x-4,y+62},level?sky:ice);
        }
        for(int j=0;j<5;++j)Cloud(p,{359.*j+38*std::sin(j*.7+time*.2),450.+level*129+19*std::sin(double(j))},99+level*23,level?Color(0x649fa2):Color(0xc4d6bf));
    }
    for(int m=0;m<9;++m){
        Pt o(120.+m*87.,126.+((m*89)%180));
        for(int d:{-1,1})p.Wire(o,o+Pt(d*11.,-6.),2.6,blue);
    }
}
void Tree(Pen& p,Pt o,double r)
{
    p.Block(o.X-3*r,o.Y-32*r,6*r,35*r,bark);
    for(int i=0;i<3;++i){
        Pt h=o-Pt(0,(8+i*14)*r);
        double w=(21-i*4)*r;
        p.Face(h+Pt(-w,0),h+Pt(3,-33*r),h+Pt(w,0),pine);
        p.Face(h+Pt(-w,0),h+Pt(3,-33*r),h+Pt(-1,4*r),i==2?grass:leaf);
        p.Face(h+Pt(3,-33*r),h-Pt(8*r,17*r),h-Pt(0,21*r),wheat);
    }
}
void Ore(Pen& p,Pt o,double r)
{
    auto a=[&](double x,double y){return o+Pt(x,y)*r;};
    p.Quad(a(-18,-5),a(-13,-30),a(5,-49),a(0,3),slate);
    p.Face(a(-18,-5),a(-13,-30),a(1,-21),rock);
    p.Face(a(5,-49),a(-13,-30),a(1,-21),white);
    p.Face(a(5,-49),a(15,-26),a(1,-21),fire);
    p.Quad(a(1,-21),a(15,-26),a(10,-2),a(0,3),clay);
    p.Face(a(-13,-30),a(1,-21),a(0,-5),coral);
}
void Lodge(Pen& p,Pt o,double r)
{
    auto a=[&](double x,double y){return o+Pt(x,y)*r;};
    p.Quad(a(-34,-4),a(-34,-30),a(28,-30),a(28,-4),burn);
    p.Block(o.X-33*r,o.Y-34*r,38*r,31*r,white);
    p.Block(o.X-27*r,o.Y-24*r,11*r,21*r,bark);
    p.Block(o.X-10*r,o.Y-24*r,9*r,10*r,slate);
    p.Block(o.X+10*r,o.Y-25*r,12*r,13*r,deep);
    p.Block(o.X+16*r,o.Y-48*r,9*r,18*r,bark);
    p.Quad(a(-42,-30),a(-18,-57),a(17,-57),a(39,-30),bark);
    p.Quad(a(-41,-34),a(-18,-59),a(17,-59),a(38,-34),clay);
    p.Face(a(-41,-34),a(-18,-59),a(9,-34),coral);
    p.Wire(a(-18,-59),a(-18,-82),3*r,rim);
    p.Face(a(-18,-81),a(5,-75),a(-18,-68),aqua);
}
void Fan(Pen& p,Pt o,double r,double turn)
{
    auto a=[&](double x,double y){return o+Pt(x,y)*r;};
    p.Quad(a(-20,0),a(-9,-49),a(8,-49),a(21,0),clay);
    p.Quad(a(-16,-4),a(-8,-46),a(3,-46),a(6,-4),white);
    p.Block(o.X-9*r,o.Y-16*r,9*r,16*r,deep);
    p.Face(a(-15,-44),a(0,-64),a(15,-44),coral);
    Pt u=a(0,-46);
    for(int i=0;i<4;++i){
        Pt d=Pen::dir(turn+i*PI/2)*r,v(-d.Y,d.X);
        p.Wire(u,u+d*40,3*r,bark);
        p.Quad(u+d*14,u+d*39,u+d*39+v*13,u+d*14+v*7,white);
        p.Quad(u+d*32,u+d*39,u+d*39+v*13,u+d*32+v*11,coral);
        p.Wire(u+d*14,u+d*39,2*r,rim);
    }
    p.Dot(u,7*r,deep);p.Dot(u,4*r,corn);
}
void Dirigible(Pen& p,Pt o,double r,double time)
{
    o.Y+=std::sin(time*.85)*r*3;
    auto a=[&](double x,double y){return o+Pt(x,y)*r;};
    for(int m:{-1,1}){
        p.Wire(a(m*21,6),a(m*9,32),2*r,bark);
        p.Face(a(-33,m*4),a(-55,m*20),a(-52,0),coral);
    }
    p.Quad(a(-17,28),a(17,28),a(11,38),a(-12,38),rim);
    p.Wire(a(-14,30),a(14,30),3*r,sun);
    for(int i=0;i<4;++i)p.Disk(o.X,o.Y-2*i*r,(48.-i*2)*r,(23.-i*4)*r,(i==0?clay:i==1?coral:i==2?corn:white),48);
    for(int i=0;i<3;++i){
        Pt h=a(-23.+19*i,0);
        double sy=(i==0?18:i==1?22:21);
        p.Wire(h-Pt(0,r*sy),h+Pt(0,r*sy),3*r,burn);
    }
    p.Dot(a(23,0),9*r,clay);p.Dot(a(23,0),5*r,aqua);
}
void Place(Pen& p,Pt o,int item,double time,bool online)
{
    auto a=[&](double x,double y){return o+Pt(x,y);};
    if(item==Kite::Soil){
        for(int m=0;m<5;++m){
            Pt h=a(-35.+16*m,9-9*(m%2));
            p.Wire(h,h+Pt(-4,-9),2,leaf);p.Wire(h,h+Pt(5,-6),3,pine);
        }
        return;
    }
    p.Disk(o.X,o.Y+14,46,12,Color(0x967040));
    switch(item)
    {
        case Kite::Timber:
            Tree(p,a(-26,12),.73);Tree(p,a(20,9),.93);Tree(p,a(-5,19),1.12);break;
        case Kite::Rock:
            Ore(p,a(-21,11),.77);Ore(p,a(3,5),1.15);Ore(p,a(26,16),.8);break;
        case Kite::TurbinePad:
            p.Disk(o.X,o.Y+5,47,20,leaf);
            for(int i=0;i<3;++i){
                Pt h=a(i==1?-29:-21,-7+i*11);
                p.Wire(h,h+Pt(i==1?54:41,0),4,ice);
                p.Ring(h+Pt(i==1?54:41,-5),5,3,ice,14,-PI*.5,PI);
            }
            break;
        case Kite::Quay:
            p.Disk(o.X,o.Y+2,49,22,slate);
            for(int m:{-1,1})for(int i:{0,1})p.Wire(a(0,-14+16*i),a(17*m,-2+16*i),5,white);
            break;
        case Kite::Hub:Lodge(p,a(0,21),.82);break;
        case Kite::Link:
            p.Disk(o.X,o.Y+3,22,17,deep);p.Disk(o.X,o.Y-2,19,14,burn);
            p.Disk(o.X,o.Y-5,16,11,sun);p.Disk(o.X,o.Y-5,10,7,online?aqua:slate);break;
        case Kite::Mill:Fan(p,a(0,21),.84,online?.7+time*1.4:.28);break;
        case Kite::Still:
            for(int m:{-1,1}){
                Pt u=a(m*19,-3);
                p.Block(u.X-15,u.Y-25,30,41,slate);
                p.Block(u.X-12,u.Y-24,17,38,aqua);
                p.Disk(u.X,u.Y-25,16,7,deep);
                p.Disk(u.X,u.Y-26,13,5,ice);
                p.Wire(u-Pt(14,4),u+Pt(13,-4),4,blue);
            }
            p.Jewel(a(0,-36),14,rock);p.Jewel(a(-2,-36),9,white);break;
        case Kite::Farm:
            for(int j=0;j<3;++j){
                p.Box(o.X-42,o.Y-20+j*15,84,13,bark,4);
                for(int k=0;k<5;++k){
                    Pt u=a(k*15.-30,j*15.-11);
                    p.Wire(u,u+Pt(0,-14),3,pine);p.Wire(u+Pt(0,-6),u+Pt(-5,-12),4,grass);
                    p.Dot(u+Pt(0,-15),4,sun);
                }
            }
            break;
        case Kite::Lift:Dirigible(p,a(0,-16),1.,time);break;
        default:break;
    }
}

void Village(Pen& p,const Game& g,double time,bool kit)
{
    auto f=g.Scan();
    auto fore=g.Forecast();
    p.Box(68,139,824,550,deep,23);
    p.Box(74,145,812,538,rim,19);
    for(int j=0;j<25;++j){
        Pt h=At(j);
        int item=g.site[j];
        Col ground=(item==Kite::Timber||item==Kite::Farm)?Color(0xc5ca7c):
            item==Kite::TurbinePad||item==Kite::Mill?Color(0x80bb9c):
            item==Kite::Hub?Color(0xfbdc95):item==Kite::Quay||item==Kite::Lift?Color(0xb2a7a1):sand;
        p.Box(h.X-77,h.Y-40,154,101,clay,8);p.Box(h.X-77,h.Y-44,154,95,burn,7);
        p.Box(h.X-77,h.Y-47,154,93,ground,6);
        p.Wire(h+Pt(-68,-45),h+Pt(69,-45),2,wheat);
        for(int k=0;k<8;++k)p.Dot(h+Pt(-58+(j*27+k*39)%119,-33+(j*13+k*29)%68),1.8,k%2?burn:wheat,6);
    }
    for(int j=0;j<25;++j)if(g.site[j]>=Kite::Hub){
        for(int k:{j+1,j+5}){
            if(k>=25||(k==j+1&&j/5!=k/5)||g.site[k]<Kite::Hub)continue;
            if(g.site[k]>Kite::Link&&g.site[j]>Kite::Link)continue;
            int path=Kite::Bit(j)|Kite::Bit(k);
            p.Wire(At(j),At(k),17,rim);
            p.Wire(At(j),At(k),11,blue);
            p.Wire(At(j),At(k),5,(path&f.live)==path?aqua:(path&g.cut)?coral:burn);
        }
    }
    for(int j=0;j<25;++j){
        Pt h=At(j);
        int b=Kite::Bit(j);
        bool hazard=!kit&&g.Hazard()==j;
        Place(p,h,g.site[j],time,(b&f.live)!=0);
        if(g.site[j]>=Kite::Link){
            p.Dot(h+Pt(-61,-28),8,deep);
            p.Dot(h+Pt(-61,-28),5,b&f.live?aqua:fire);
        }
        if(g.seal&b){
            p.Ring(h,23,4,deep);p.Ring(h,24,2,ice);p.Star(h+Pt(16,16),9,white);
        }
        if(g.cut&b)for(int m:{-1,1}){
            p.Wire(h-Pt(23,m*23),h+Pt(23,m*23),10,deep);
            p.Wire(h-Pt(23,m*23),h+Pt(23,m*23),5,fire);
        }
        if(hazard){
            p.Face(h+Pt(57,-43),h+Pt(39,-13),h+Pt(74,-13),clay);
            p.Wire(h+Pt(57,-34),h+Pt(57,-25),3.5,white);p.Dot(h+Pt(57,-20),2,white);
        }
        if(g.site[j]!=Kite::Soil)p.Box(h.X-39,h.Y+24,78,20,deep,6);
        if(j==g.tile){
            for(int x:{-1,1})for(int y:{-1,1}){
                Pt a=h+Pt(73*x,42*y);
                Pt u=a-Pt(26*x,0),v=a-Pt(0,24*y);
                p.Wire(a,u,11,dark);p.Wire(a,v,11,dark);
                p.Wire(a,u,5,white);p.Wire(a,v,5,white);
            }
        }
    }
    for(int i=0;i<5;++i){
        p.Box(At(i).X-19,103,38,31,deep,7);
        p.Box(32,At(i*5).Y-16,33,32,deep,7);
    }
    p.Box(32,704,866,75,dark,14);
    p.Box(47,719,55,45,aqua,9);
    p.Block(415,717,2,48,blue);
    p.Flush();
    for(int j=0;j<5;++j){
        p.Label(At(j).X,118,20,Cell(j).Left(1),white,34,.5);
        p.Label(48,At(j*5).Y,20,N(j+1),white,30,.5);
    }
    for(int j=0;j<25;++j){
        int item=g.site[j];if(item==Kite::Soil)continue;
        const char* captions[]={"","CEDAR","COPPER","WIND","DOCK","HUB","LINE","MILL","STILL","FARM","LIFT"};
        const char* label=g.cut&Kite::Bit(j)?"BROKEN":g.seal&Kite::Bit(j)?"BRACED":captions[item];
        p.Label(At(j).X,At(j).Y+34,15,UTF8_TO_TCHAR(label),g.cut&Kite::Bit(j)?fire:white,72,.5);
    }
    p.Label(75,742,22,Cell(g.tile),dark,45,.5);
    p.Label(121,729,23,UTF8_TO_TCHAR(Names[g.site[g.tile]]),white,278);
    p.Label(121,755,17,kit?TEXT("E   Gather      1   Lay line"):SiteText(g),aqua,278);
    p.Label(438,728,18,kit?TEXT("Free survey   /   No storms or upkeep"):UTF8_TO_TCHAR(Notes[g.note]),sun,439);
    FString hint=kit?TEXT("Practice only     /     R   Title     H   Help"):
        fore.damage>0?TEXT("Forecast    /    Lose ")+N(fore.damage)+TEXT(" health tonight"):
        (fore.cut&~g.cut)?TEXT("Gust will break the line. Brace with F."):TEXT("Tonight    /    No shortage predicted");
    if(!kit&&g.page!=Kite::Build){
        hint=g.note==Kite::Shock?TEXT("Line broken at ")+Cell(g.Hazard()):
            g.page==Kite::Dead?TEXT("Supplies ran out before dawn."):
            g.page==Kite::Airborne?TEXT("Lift launched. Colony evacuated."):
            g.page==Kite::Marooned?TEXT("Check the lift link and charge."):TEXT("Shift complete. Review the dusk report.");
    }
    p.Label(438,755,18,hint,fore.damage>0||g.note==Kite::Shock?fire:ice,437);
}
void Header(Pen& p,const Game& g,bool kit)
{
    p.Block(0,0,1440,84,dark);
    p.Block(0,81,1440,3,sun);
    for(int j=0;j<8;++j){
        int x=346+j*19;
        p.Box(x,45,15,16,j<g.hp?fire:blue,3);
    }
    for(int j=0;j<5;++j)p.Box(1223+34*j,43,27,17,j<g.moves?sun:blue,3);
    p.Flush();
    p.Label(32,33,33,TEXT("GALEWORKS"),white,272);
    p.Label(34,62,14,kit?TEXT("SURVEY    /    STARTER"):TEXT("THE  WINDWELL  COLONY"),aqua,270);
    p.Label(347,27,17,TEXT("HEALTH     ")+N(g.hp)+TEXT(" / 8"),white,168);
    const char* keys[]={"TIMBER","COPPER","WATER","FOOD","DAY"};
    int val[]={g.wood,g.ore,g.water,g.food,g.day};
    for(int i=0;i<5;++i){
        int x=537+136*i;
        p.Label(x,25,16,UTF8_TO_TCHAR(keys[i]),gray,119);
        p.Label(x,53,26,i==4?N(val[i])+TEXT(" / 5"):D2(val[i]),i==2?aqua:i==3?sun:white,115);
    }
    p.Label(1223,25,16,kit?TEXT("FREE BUILD"):TEXT("WORK     ")+N(g.moves)+TEXT(" / 5"),white,172);
}
void Desk(Pen& p,const Game& g,bool kit)
{
    auto a=g.Forecast();auto b=a.recent;
    p.Box(925,101,486,681,dark,22);
    p.Box(941,117,454,174,blue,14);
    for(int j=0;j<6;++j)p.Box(962+69*j,174,63,21,g.charge>j?aqua:a.charge>j?corn:deep,4);
    for(int i:{397,575,681})p.Block(958,i,418,1,blue);
    p.Flush();
    auto text=[&](int y,int z,FString s,Col c){p.Label(961,y,z,s,c,411);};
    auto pair=[&](int y,FString s,FString v,Col c){
        p.Label(961,y,18,s,gray,193);p.Label(1373,y,20,v,c,214,1);
    };
    text(146,23,kit?TEXT("SURVEY THE MESA"):TEXT("LIFT CHARGE    ")+N(g.charge)+TEXT(" / 6"),white);
    if(!kit)p.Label(1372,146,17,b.lift?TEXT("LINKED"):TEXT("OFFLINE"),b.lift?aqua:fire,117,1);
    text(218,18,kit?TEXT("WASD moves the survey brackets."):TEXT("Goal by day 5    /    Live lift and 6 cells"),white);
    text(244,17,kit?TEXT("Clear a grove or seam, then lay a line."):TEXT("Cyan stored    /    Gold forecast tonight"),ice);
    text(269,17,kit?TEXT("No work cost. No power or survival cycle."):TEXT("Lines relay power. Buildings do not."),gray);
    pair(317,TEXT("WIND   /   MILLS"),N(g.Wind())+TEXT("   x   ")+N(b.mills)+TEXT("   =   ")+N(b.power),aqua);
    pair(348,TEXT("GUST HITS"),kit?TEXT("None"):Cell(g.Hazard()),kit||g.Hazard()<0?white:fire);
    pair(377,TEXT("UPKEEP"),kit?TEXT("None"):N(g.Demand())+TEXT(" water   /   2 food"),white);
    text(425,20,kit?TEXT("TRAINING COMMANDS"):TEXT("BUILD               TIMBER   /   COPPER"),sun);
    const char* kitLines[]={"WASD     Move to any tile","E             Gather timber or copper","1              Lay line for 1 copper","H             Toggle handbook","R             Return to title"};
    const char* houses[]={"1      Line      /     Ground","2      Mill        /     Wind","3      Still       /     Ground","4      Farm     /     Ground","5      Lift        /     Dock"};
    for(int j=0;j<5;++j){
        p.Label(961,454+26*j,18,UTF8_TO_TCHAR(kit?kitLines[j]:houses[j]),white,kit?413:252);
        if(!kit)p.Label(1337,454+26*j,19,N(Kite::woodCost[j])+TEXT("     /     ")+N(Kite::oreCost[j]),ice,115,1);
    }
    if(kit){
        text(608,20,TEXT("IN THE FULL GAME"),aqua);
        text(644,18,TEXT("Gusts cut lines before dusk production."),white);
        text(716,18,TEXT("Run the survey first. Then finish the"),gray);
        text(744,18,TEXT("building rules from the original brief."),gray);
        return;
    }
    text(602,19,TEXT("Q     ")+FString(UTF8_TO_TCHAR(Modes[g.mode])),aqua);
    text(630,18,TEXT("Dusk     +")+N(b.dew)+TEXT(" water     +")+N(b.meal)+TEXT(" food     +")+N(b.cells)+TEXT(" charge"),white);
    text(658,17,TEXT("After costs     ")+N(a.water)+TEXT(" water     ")+N(a.food)+TEXT(" food     ")+N(a.hp)+TEXT(" health"),a.hp<g.hp?fire:gray);
    text(706,17,TEXT("E    Gather      F    Brace (1 timber)      M    Heal"),white);
    text(732,17,TEXT("WASD    Move      Space    Wait       H    Guide"),ice);
    text(757,16,TEXT("R    Reset          Esc    Quit"),gray);
}

void Opening(Pen& p,double t,bool kit)
{
    p.Box(772,62,595,686,dark,30);
    p.Block(821,175,496,2,blue);p.Block(821,553,496,2,blue);
    for(int i=0;i<7;++i){
        Pt top(61.+i*92.,454.+(i%2?4:-21));
        p.Face(top+Pt(-26,0),top+Pt(119,0),top+Pt(43,157+(i*59)%121),i%2?clay:bark);
        p.Face(top+Pt(119,0),top+Pt(43,157+(i*59)%121),top+Pt(74,35),burn);
    }
    p.Disk(382,437,357,63,bark,74);
    p.Disk(382,422,356,59,clay,72);
    p.Disk(382,404,355,61,sand,72);
    p.Disk(382,399,322,43,grass,72);
    Tree(p,{122,394},1.4);Tree(p,{196,419},1.9);Tree(p,{660,414},1.5);
    Lodge(p,{452,416},1.94);Fan(p,{316,443},2.8,t*.42+.3);
    Ore(p,{544,447},1.3);Ore(p,{570,454},.9);
    Dirigible(p,{557,163},2.25,t);
    Cloud(p,{187,616},128,ice);Cloud(p,{545,665},175,Color(0xffebbd));
    p.Box(818,599,504,78,sun,12);
    p.Flush();
    auto line=[&](int y,int z,FString v,Col c){p.Label(822,y,z,v,c,497);};
    line(125,18,kit?TEXT("THE  SURVEYOR'S  FIELD  KIT"):TEXT("SURVIVAL    /    FIVE DAYS ABOVE THE CLOUDS"),aqua);
    line(242,67,TEXT("GALEWORKS"),white);
    line(310,24,kit?TEXT("FIRST FLIGHT     /     PRACTICE"):TEXT("THE  WINDWELL  COLONY"),sun);
    line(382,22,kit?TEXT("Survey the floating mesa."):TEXT("The lowlands have disappeared."),white);
    line(418,21,kit?TEXT("E harvests a grove or copper seam."):TEXT("Build a wind grid. Feed the colony."),white);
    line(454,21,kit?TEXT("Press 1 to build a copper line."):TEXT("Charge your lift by the fifth dusk."),white);
    line(513,18,TEXT("WASD    Survey      /      H    Field guide"),gray);
    p.Label(854,638,26,kit?TEXT("ENTER      /      SURVEY"):TEXT("ENTER      /      START COLONY"),dark,432);
    line(714,16,TEXT("R    Reset         /         Esc    Quit"),gray);
}
void Tally(Pen& p,const Game& g)
{
    bool won=g.page==Kite::Airborne,day=g.page==Kite::Report;
    Col accent=day?sun:won?aqua:fire;
    p.Box(94,178,773,480,deep,24);p.Box(101,185,759,466,accent,22);p.Box(103,187,755,462,dark,21);
    p.Block(160,335,639,2,blue);p.Block(160,535,639,2,blue);
    p.Flush();
    auto line=[&](int y,int z,FString v,Col c){p.Label(481,y,z,v,c,659,.5);};
    line(227,18,TEXT("DUSK    /    DAY  ")+N(g.day)+TEXT("      +      SCORE  ")+N(g.Score()),gray);
    line(283,44,won?TEXT("ABOVE THE STORM"):day?TEXT("NIGHT SECURED"):g.page==Kite::Dead?TEXT("COLONY LOST"):TEXT("LIFT GROUNDED"),accent);
    line(379,21,TEXT("Wind output   ")+N(g.recent.power)+TEXT("       /       Lift   +")+N(g.recent.cells)+TEXT("       /       Stored   ")+N(g.charge)+TEXT(" of 6"),ice);
    line(420,21,TEXT("Water   ")+N(g.water)+TEXT("       Food   ")+N(g.food)+TEXT("       Health   ")+N(g.hp)+TEXT("       Damage   ")+N(g.damage),white);
    if(day)line(482,21,TEXT("Tomorrow     Wind  ")+N(Kite::wind[g.day])+TEXT("     /     Gust  ")+Cell(Kite::strike[g.day])+TEXT("     /     Water cost  ")+N(Kite::needWater[g.day]),sun);
    else line(482,20,won?TEXT("The sky lift carries the colony to higher ground."):g.page==Kite::Dead?TEXT("Cover water first. Each missing unit costs 2 health."):g.recent.lift?TEXT("Generate spare power earlier or put the lift first."):TEXT("Link the lift at C5 and protect the line at C4."),gray);
    line(588,24,day?TEXT("ENTER     /     Next morning"):TEXT("ENTER     /     New colony"),accent);
}
void FieldGuide(Pen& p,bool kit)
{
    p.Box(99,57,1242,696,dark,27);p.Box(112,70,1216,670,blue,20);
    p.Block(155,164,1130,2,leaf);p.Flush();
    p.Label(157,119,32,kit?TEXT("Survey drill     /     Full task preview"):TEXT("Field guide     /     Charge the sky lift"),sun,907);
    p.Label(1278,122,20,TEXT("H     Close"),aqua,168,1);
    const char* notes[]={
        "Start at C3. Press W, 1, W, 2 to feed your first mill through a line. E clears one grove or seam for 4 units.",
        "WASD surveys freely. Five successful jobs trigger dusk. Invalid jobs are free. Structures are permanent.",
        "1 line, 3 still and 4 farm need open ground. 2 mill needs a wind ridge. Only C5 supports 5 lift.",
        "Link each building to the hub directly or via lines. Only four directions count. No relay through a building.",
        "A gust cuts an exposed line before production. F spends 1 timber to brace a line or fix and brace a break.",
        "Each linked mill gives wind power. Q changes priority freely. The still and farm each need 1 power to yield 3.",
        "Build at most one still and one farm. The lift banks up to 3 power each dusk. Six cells fill its battery.",
        "Water and food cap at 8 before upkeep. Lose 2 health per missing water and 1 per missing food. Zero ends play.",
        "M trades 2 food to restore 2 health, up to 8. Space waits one job. Enter starts the next day after a report.",
        "Stay alive through dusk 5 with 6 cells and a working lift connection. R resets. Esc quits.",
        "Gusts    1 none    2 C2    3 B3    4 D3    5 C4        /        Wind    2   1   2   1   3        /        Water    2   3   2   3   4"};
    if(kit){
        notes[0]="Training only. W selects C2. Press 1 to lay a line. Move to A1 and press E to gather 4 timber.";
        notes[1]="Survey mode has unlimited time. The rest of this guide describes the full game you will build.";
    }
    for(int i=0;i<11;++i)p.Label(158,200+i*49,20,UTF8_TO_TCHAR(notes[i]),i==0||i==10?aqua:i==4||i==9?sun:white,1122);
}
}
void ASkyBoard::DrawHUD()
{
    Super::DrawHUD();
    auto* k=Cast<ASkyBuilder>(GetOwningPlayerController());
    if(!Canvas||!k||Canvas->SizeX<=0||Canvas->SizeY<=0)return;
    Unit=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    Left=(Canvas->SizeX-1440*Unit)*.5f;Top=(Canvas->SizeY-810*Unit)*.5f;
    using namespace Zephyr;
    const auto& g=k->Site;
    bool kit=k->Workshop;
    double t=k->Review?0.:FPlatformTime::Seconds();
    Pen p(*this,Canvas);
    Horizon(p,t);
    if(g.page==Kite::Title)Opening(p,t,kit);
    else{
        Village(p,g,t,kit);Header(p,g,kit);Desk(p,g,kit);
        if(g.page!=Kite::Build)Tally(p,g);
    }
    if(g.guide)FieldGuide(p,kit);
    if(Left>0){DrawRect(dark,0,0,Left,Canvas->SizeY);DrawRect(dark,Canvas->SizeX-Left,0,Left,Canvas->SizeY);}
    if(Top>0){DrawRect(dark,0,0,Canvas->SizeX,Top);DrawRect(dark,0,Canvas->SizeY-Top,Canvas->SizeX,Top);}
    k->ReviewStep();
}
