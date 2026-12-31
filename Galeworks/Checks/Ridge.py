"""Replay real controller events in Unreal's game mode; compare state, image dimensions and freshness."""
import argparse, os, re, struct, subprocess
from pathlib import Path
BASE=Path(__file__).resolve().parent.parent
CHECKS=BASE/'Checks'
def need(ok,reason):
    if not ok:raise AssertionError(reason)
def records(log,tag):
    return [{k:int(v)for k,v in re.findall(r'(\w+)=(-?\d+)',s)} for s in re.findall(tag+r' (.*)',log)]
import sys
sys.path.insert(0,str(CHECKS))
from Forecast import KIT,ROUTE,simulate
def audit(log,kit=False,wh=None):
    text=log.read_text('utf8',errors='replace')
    need('LoadMap: /Engine/Maps/Entry'in text and f'VALE_START drill={int(kit)} replay=1'in text,'no game entry or wrong mode')
    need(not any(s in text for s in (': Error:','Fatal error:','Ensure condition failed')),'engine errors')
    data=records(text,'VALE_SHOT')
    ref=simulate(KIT if kit else ROUTE,kit)
    need(len(data)==len(ref) and f'VALE_END pictures={len(ref)}'in text,'incomplete replay')
    if not kit:
        need({a['page']for a in ref}==set(range(6)),'coverage')
        need([(a['points'],a['hp'])for a in ref if a['page']==3]==[(1235,8),(1214,8)],'wins')
        need(ref[27]['points']==875 and ref[27]['cut']==1<<17,'one-key storm control')
    for row,want in zip(data,ref):
        need(row==want,f"checkpoint {want['i']} got {row}, expected {want}")
    if wh:
        for r in data:
            p=log.parent/f"Vale_{r['i']:02d}.png"
            raw=p.read_bytes()
            need(len(raw)>12000 and raw[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',raw[16:24])==wh,f'image {p.name}')
    print('KIT PASS'if kit else'VALE PASS',len(data),'screens',len(data)*len(data[0]),'values checked by Python model')
def run(a):
    if a.read:return audit(a.read,a.kit)
    game=BASE/('Starter' if a.kit or a.candidate else'Reference')
    project=game/('GaleKit.uproject' if a.kit or a.candidate else 'Galeworks.uproject')
    dest=game/'Saved';dest.mkdir(exist_ok=True)
    log=dest/'ValeCheck.log'
    w,h=(1280,960)if a.tall else(1440,810)
    ue=Path(os.environ['UE59'])/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    args=[str(ue),str(project),'-game','-windowed',f'-ResX={w}',f'-ResY={h}','-NoSound','-NoSplash','-NoScreenMessages','-unattended','-RenderOffscreen','-NoP4','-NoLiveCoding','-nomcp','-ExecCmds=t.MaxFPS 60','-ValeRoute='+(KIT if a.kit else ROUTE),'-abslog='+str(log)]
    if a.adapter is not None:args+=['-graphicsadapter='+str(a.adapter)]
    if a.local_cache:
        cache=a.cache.resolve() if a.cache else CHECKS/'Local'/'Shaders'
        cache.mkdir(parents=True,exist_ok=True)
        args+=['-DDC=(EnginePak=InstalledEnginePak,Local)','-LocalDataCachePath='+str(cache),'-noshaderworker']
    prior={p.name:p.stat().st_mtime_ns for p in dest.glob('Vale*')if p.is_file()}
    subprocess.run(args,timeout=960,stdout=subprocess.DEVNULL,check=True)
    for p in [log]+[dest/f'Vale_{i+1:02d}.png' for i in range(10 if a.kit else 37)]:
        need(p.is_file() and p.stat().st_mtime_ns!=prior.get(p.name),'stale '+p.name)
    audit(log,a.kit,(w,h))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    mode=p.add_mutually_exclusive_group()
    for name in ['kit','candidate']:mode.add_argument('--'+name,action='store_true')
    p.add_argument('--tall',action='store_true')
    p.add_argument('--adapter',type=int)
    p.add_argument('--local-cache',action='store_true')
    p.add_argument('--cache',type=Path)
    p.add_argument('--read',type=Path,help='Audit an existing UE log only')
    run(p.parse_args())

