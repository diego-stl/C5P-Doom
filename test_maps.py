from pathlib import Path
import subprocess, os, re, json, sys
from build import ROOT,TMP,UI
(ROOT/'dist').mkdir(exist_ok=True)
results=[]
env=dict(os.environ,TEST_OUT=str(TMP))
subprocess.run([str(TMP/'test.exe')],cwd=UI,env=env,check=True,timeout=12,stdout=subprocess.DEVNULL)
for phase,total in ((1,36),(2,32)):
    for m in range(1,total+1):
        args=[str(TMP/'test.exe')]+[str(phase),str(m)]
        try:
            r=subprocess.run(args,cwd=UI,capture_output=True,timeout=12,env=dict(os.environ,TEST_OUT=str(TMP)))
            s=(r.stdout+r.stderr).decode('utf-8','replace')
            ep=(m-1)//9+1 if phase==1 else 1
            n=(m-1)%9+1 if phase==1 else m
            ok=r.returncode==0 and 'PASS:' in s and (f'Phase {phase} E{ep}/M{n}:' in s)
            if not ok:print('Issue',phase,m,r.returncode,s[-240:],flush=True)
            results.append(dict(phase=phase,map=m,ok=ok,exit=r.returncode))
        except subprocess.TimeoutExpired:
            print("timeout",phase,m,flush=True)
            results.append(dict(phase=phase,map=m,ok=False,exit='timeout'))
print('Host / levels loaded:',sum(i['ok'] for i in results),'/',len(results))
(ROOT/'dist'/'prueba-mapas.json').write_text(json.dumps(results,indent=2))
sys.exit(any(not i['ok'] for i in results))
