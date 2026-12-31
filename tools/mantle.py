"""Write the original hinge rig for the three sections of the mantle."""
from math import sin,cos,pi
from pathlib import Path
import struct,json
data=bytearray()
views=[]
access=[]
def track(rows,kind):
    start=len(data)
    for r in rows:data.extend(struct.pack('<'+'f'*len(r), *r))
    views.append(dict(buffer=0,byteOffset=start,byteLength=len(data)-start))
    access.append(dict(bufferView=len(views)-1,componentType=5126,count=len(rows),type=kind))
    return len(access)-1
nodes=[dict(name='panel'+str(j),translation=[0,-.34 if j else 0,0],**(dict(children=[j+1]) if j<2 else {})) for j in range(3)]
clips=[]
for i,title in enumerate(['Breathe','Ride']):
    t=track([[j*(.125 if i else .375)] for j in range(9)],'SCALAR')
    access[t].update(min=[0],max=[1 if i else 3])
    samplers=[];channels=[]
    for j in range(3):
        angles=[(.61 if i else .26) / (1+j*3) + (.16 if i else .05)*sin(k*pi/4-j*1.2) for k in range(9)]
        q=track([[sin(a/2),0,0,cos(a/2)] for a in angles],'VEC4')
        samplers.append(dict(input=t,output=q,interpolation='LINEAR'))
        channels.append(dict(sampler=j,target=dict(node=j,path='rotation')))
    clips.append(dict(name=title,samplers=samplers,channels=channels))
path=Path('assets/models/mantle.bin')
path.write_bytes(data)
path.with_suffix('.gltf').write_text(json.dumps(dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0])],nodes=nodes,animations=clips,buffers=[dict(uri=path.name,byteLength=len(data))],bufferViews=views,accessors=access),indent=2))
