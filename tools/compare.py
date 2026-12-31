"""Run paired v2.6 / v2.7 frame_lab builds, each from its own game directory."""
import argparse, csv, io, os, subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('old',type=Path)
p.add_argument('new',type=Path)
p.add_argument('output',type=Path)
p.add_argument('--repeat',type=int,default=3)
p.add_argument('--samples',type=int,default=40)
args=p.parse_args()
with args.output.open('x') as out:
    results=None
    for run in range(args.repeat):
        for scene in 'map city world land500 land1000 land2000 land5000 sea10 sea25 sea50 sea100'.split():
            for api in ('sdl','gl'):
                for version in ([26,27] if run%2==0 else [27,26]):
                    exe=(args.old if version==26 else args.new).resolve()
                    cmd=[str(exe),scene,str(args.samples)]
                    if api=='gl':cmd.append('gl')
                    env=dict(os.environ,SDL_AUDIODRIVER='dummy',SDL_VIDEODRIVER='offscreen' if api=='gl' else 'dummy')
                    proc=subprocess.run(cmd,cwd=exe.parent,check=True,capture_output=True,env=env,text=True,timeout=120)
                    row=list(csv.DictReader(io.StringIO(proc.stdout)))[0]
                    assert row['scene']==scene and row['backend']==api
                    if not results:
                        results=csv.DictWriter(out,['version','repeat',*row.keys()])
                        results.writeheader()
                    results.writerow(dict(version=version,repeat=run+1,**row))
                    out.flush()
                    print(run,version,scene,api,row['fps'],flush=True)
