"""Compare the compiled rules with a separate coordinate-based model after each input."""
from pathlib import Path
import random,subprocess,sys,shutil,copy
BASE=Path(__file__).resolve().parent
sys.path.insert(0,str(BASE))
from Forecast import Grid,A,B,BROKEN,REPAIR,LOSS
def cases():
    seeded=random.Random(5785)
    starts=[r.replace('@','')for r in (A,B,BROKEN,REPAIR,LOSS)]
    paths=starts[:]
    # Probe the impact of every individual omission in both winning scripts.
    for route in starts[:2]:
        for i in range(len(route)):paths.append(route[:i]+route[i+1:])
    while len(paths)<256:
        route=seeded.choice(starts)
        begin=route[:seeded.randint(2,len(route))]
        paths.append(begin+''.join(seeded.choice('WWAASSDDEF12345XZQMHZ')for _ in range(72)))
    if len(paths)!=256:raise AssertionError('case count')
    return paths
def main():
    if not shutil.which('cl.exe'):raise RuntimeError('Use an x64 Native Tools Command Prompt')
    local=BASE/'Local';local.mkdir(exist_ok=True)
    target=BASE.parent/('Starter/Source/GaleKit' if '--candidate'in sys.argv else'Reference/Source/Galeworks')
    subprocess.run(['cl.exe','/nologo','/std:c++20','/EHsc','/W4','/WX','/O2','/I',str(target),str(BASE/'Stream.cpp'),'/FeStream.exe'],check=True,cwd=local)
    paths=cases()
    text=subprocess.run([str(local/'Stream.exe')],input='\n'.join(paths)+'\n',text=True,capture_output=True,cwd=local,timeout=30,check=True).stdout
    stream=iter(text.splitlines())
    steps=0
    for j,route in enumerate(paths):
        g=Grid()
        for i,c in enumerate(route,1):
            steps+=1
            g.act(c,False)
            future=copy.deepcopy(g)
            if future.page==1:future.dusk()
            for kind,game in [('state',g),('forecast',future)]:
                found=list(map(int,next(stream).split()))
                fields=game.row(i,False)
                if found!=list(fields.values()):
                    raise AssertionError((j,i,kind,route[:i],found,fields))
    if next(stream,None)is not None:raise AssertionError('extra states')
    print('MATRIX PASS',len(paths),'routes',steps,'inputs',steps*2,'rows',steps*2*25,'fields')
if __name__=='__main__':main()
