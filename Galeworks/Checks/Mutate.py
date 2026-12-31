"""Build deliberately faulty temporary rules and require the expected failure, not just a crash."""
from pathlib import Path
import shutil,subprocess,tempfile
BASE=Path(__file__).resolve().parent
SRC=BASE.parent/'Reference'/'Source'/'Galeworks'
variants=[
('dusk','Grid','--moves==0','--moves==1','report locked'),
('grove','Mesa','wood+=4','wood+=3','grove once'),
('copper','Mesa','ore+=4','ore+=5','seam yield'),
('pay','Grid','wood<trees||ore<stones','wood<trees&&ore<stones','no partial spend'),
('still','Grid','item==Still||item==Farm','item==Farm','one still'),
('relay','Grid','if(kind==Link)queue','if(kind==Link||kind==Still)queue','terminal cannot relay'),
('gust','Grid','&&!(seal&Bit(hit))','&&((seal&Bit(hit))!=0)','gust forecast'),
('repair','Grid','cut&=~mask','cut|=mask','repair flow'),
('transfer','Grid','3,units,6-charge','2,units,6-charge','charge priority'),
('cap','Grid','std::min(8,water+','std::min(9,water+','store cap then consume'),
('escape','Grid','recent.lift&&charge==6','charge==6','live lift required'),
('hunger','Grid','2*std::max(0,-water)','std::max(0,-water)','shortage'),
('heal','Grid','food-=2;hp','food-=1;hp','medicine')]
def check():
    local=BASE/'Local';local.mkdir(exist_ok=True)
    if not shutil.which('cl.exe'):raise RuntimeError('Use an x64 Native Tools Command Prompt')
    with tempfile.TemporaryDirectory(dir=local)as temp:
        work=Path(temp)
        for name,hdr,orig,bad,expect in [('control','Grid','','','TRIAL PASS')]+variants:
            for stem in ['Mesa','Grid']:
                file=(SRC/(stem+'.h')).read_text('utf8')
                if orig and stem==hdr:
                    if file.count(orig)!=1:raise AssertionError('source changed: '+name)
                    file=file.replace(orig,bad)
                (work/(stem+'.h')).write_text(file,'utf8')
            subprocess.run(['cl.exe','/nologo','/std:c++20','/EHsc','/W4','/WX','/fp:precise','/I',str(work),str(BASE/'Trial.cpp'),'/FeTrial.exe'],cwd=work,stdout=subprocess.DEVNULL,check=True)
            p=subprocess.run([str(work/'Trial.exe')],cwd=work,capture_output=True,text=True,timeout=8)
            checkline='FAIL '+expect if orig else ''
            if orig and (p.returncode!=1 or p.stderr.strip()!=checkline):raise AssertionError((name,p.stderr,p.returncode))
            if not orig and (p.returncode!=0 or expect not in p.stdout):raise AssertionError('bad control')
            print(name,checkline or p.stdout.strip().splitlines()[-1],flush=True)
    print('NEGATIVE PASS',len(variants))
if __name__=='__main__':check()
