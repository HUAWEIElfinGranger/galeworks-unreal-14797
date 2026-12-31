"""Separate coordinate-based rule oracle and public replay routes. No game code loaded."""
from dataclasses import dataclass,field
from string import ascii_uppercase
def cell(j):return ascii_uppercase[j%5]+str(j//5+1)
POS=[cell(i) for i in range(25)]
ORIGIN=dict(zip(POS,('TRWRT'+'.....'+'WCHCW'+'R...R'+'T.D.T').replace('C','.')))
TYPE='.TRWDHLMSFA'
DELTA={'W':(0,-1),'A':(-1,0),'S':(0,1),'D':(1,0)}
STORM=['','C2','B3','D3','C4']
WIND=[2,1,2,1,3]
THIRST=[2,3,2,3,4]
def distance(a,b):
    return abs(ord(a[0])-ord(b[0]))+abs(int(a[1])-int(b[1]))
def bitmap(names):return sum(1<<POS.index(i) for i in names)
@dataclass
class Grid:
    page:int=0
    day:int=1
    moves:int=5
    pos:str='C3'
    wood:int=3
    ore:int=3
    water:int=3
    food:int=3
    hp:int=8
    mode:int=0
    charge:int=0
    night:int=0
    note:int=0
    help:int=0
    board:dict=field(default_factory=lambda:ORIGIN.copy())
    seal:set=field(default_factory=set)
    cut:set=field(default_factory=set)
    def scan(self,kit):
        linked={'C3'}
        if not kit:
            lines={p for p,s in self.board.items()if s=='L'}-self.cut
            while True:
                more={p for p in lines-linked if any(distance(p,z)==1 for z in linked)}
                if not more:break
                linked.update(more)
            ends={p for p,s in self.board.items()if s in 'MSFA' and any(distance(p,z)==1 for z in linked)}
            linked.update(ends)
        used=[self.board[x]for x in linked]
        return linked,used.count('M'),int('S'in used),int('F'in used),int('A'in used)
    def row(self,n,kit):
        names,m,s,f,a=self.scan(kit)
        sig=17
        for x in POS:sig=(sig*13+1+TYPE.index(self.board[x]))%1000000007
        pts=self.night*100+self.hp*20+40*self.charge+3*(self.water+self.food)+self.wood+self.ore+300*(self.page==3)
        return dict(i=n,page=self.page,day=self.day,moves=self.moves,tile=POS.index(self.pos),wood=self.wood,ore=self.ore,
                    water=self.water,food=self.food,hp=self.hp,mode=self.mode,charge=self.charge,night=self.night,note=self.note,help=self.help,
                    mills=m,still=s,field=f,lift=a,flow=m*WIND[self.day-1],live=bitmap(names),seal=bitmap(self.seal),cut=bitmap(self.cut),stamp=sig,points=pts)
    def dusk(self):
        h=STORM[self.day-1]
        if self.board.get(h)=='L'and h not in self.seal:
            self.cut.add(h);self.note=16
        _,m,s,f,a=self.scan(False)
        supply=m*WIND[self.day-1]
        for thing in ['sfa','fsa','asf'][self.mode]:
            if not supply:break
            if thing=='a'and a:
                add=min(6-self.charge,supply,3)
                self.charge+=add;supply-=add
            if thing=='s'and s:
                self.water=min(self.water+3,8);supply-=1
            if thing=='f'and f:
                self.food=min(self.food+3,8);supply-=1
        for _ in range(THIRST[self.day-1]):
            if self.water:self.water-=1
            else:self.hp-=2
        for _ in range(2):
            if self.food:self.food-=1
            else:self.hp-=1
        if self.hp<=0:
            self.hp=0;self.page=4
            return
        self.night+=1
        self.page=2 if self.day<5 else 3 if self.charge==6 and a else 5
    def act(self,k,kit):
        p=self.pos
        if k=='R':
            self.__init__();return
        if k=='H':self.help^=1;return
        if self.help:return
        if self.page in (0,3,4,5):
            if k=='X':
                if not kit:self.__init__()
                self.page=1
            return
        if self.page==2:
            if k=='X':self.day+=1;self.page=1;self.moves=5;self.note=10
            return
        if k in DELTA:
            dx,dy=DELTA[k]
            q=chr(ord(p[0])+dx)+str(int(p[1])+dy)
            if q in self.board:self.pos=q
            self.note=1;return
        if k=='E':
            if self.board[p]=='T':self.wood+=4
            elif self.board[p]=='R':self.ore+=4
            else:self.note=6;return
            self.board[p]='.';self.note=2
        elif kit:
            if k=='1' and self.ore and self.board[p]=='.':
                self.ore-=1;self.board[p]='L';self.note=3
            else:self.note=15
            return
        elif k=='Q':
            self.mode=(self.mode+1)%3;self.note=11;return
        elif k in '12345':
            part,ground,cost,metal={'1':('L','.',0,1),'2':('M','W',2,1),'3':('S','.',2,1),'4':('F','.',2,0),'5':('A','D',2,2)}[k]
            if self.board[p]!=ground:self.note=5;return
            if part in 'SF' and part in self.board.values():self.note=12;return
            if self.wood<cost or self.ore<metal:self.note=4;return
            self.wood-=cost;self.ore-=metal
            self.board[p]=part;self.note=3
        elif k=='F':
            if self.board[p]!='L' or p in self.seal:self.note=5;return
            if not self.wood:self.note=4;return
            self.wood-=1;self.seal.add(p)
            self.note=8 if p in self.cut else 7
            self.cut.discard(p)
        elif k=='M':
            if self.hp==8:self.note=14;return
            if self.food<2:self.note=4;return
            self.hp=min(8,self.hp+2);self.food-=2;self.note=13
        elif k=='Z':self.note=9
        else:return
        if not kit:
            self.moves-=1
            if not self.moves:self.dusk()
KIT='@X@W1@W2@AAE@E@D1E@S1@H@HR@'
INTRO='@X@5@H@E1WFH@W1@W2@AAE@DS3@DD4@'
FIRST='RXW1W2AAEDS3DD4'
SECOND='XAF@AWEDDDEASS1D2@'
THIRD='XAAS1DWWWEASSSS5@AAEDDW'
FOURTH='XDWF@AA1A2@DDDDSSEZ@'
LAST='XZZZZ@Z@'
A=INTRO+SECOND+THIRD+'F@'+FOURTH+LAST
B=FIRST+SECOND.replace('@','')+THIRD.replace('@','')+'QQ@F@XDWFZZZZ@XQ@ZZZZZ@'
BROKEN=FIRST+SECOND.replace('@','')+THIRD.replace('@','')+'QQZ@XDWFZZZZ@XQZZZZ@Z@'
REPAIR=FIRST+'XZZZZ@Z@XAF@F@'
LOSS='RXZZZZZ@XZZZZZ@XZZZZZ@X@R@'
ROUTE=A+B+BROKEN+REPAIR+LOSS
def simulate(keys,kit=False):
    g=Grid();data=[]
    for k in keys:
        if k=='@':data.append(g.row(len(data)+1,kit))
        else:g.act(k,kit)
    return data
if __name__=='__main__':
    for row in simulate(ROUTE):
        print(*(row[k]for k in 'i page day moves wood ore water food hp mode charge mills flow cut points'.split()))
    print('sequence',len(ROUTE),len(simulate(ROUTE)),len(simulate(KIT,True)))
