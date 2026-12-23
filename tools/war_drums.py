"""Generate the original 1.3 march and field effects (NumPy, SciPy)."""
import wave
from pathlib import Path
import numpy as np
from scipy.signal import butter,sosfilt

R=22050
rng=np.random.default_rng(1280)
def clock(d):
    return np.arange(round(d*R))/R
def tone(t,f):
    return np.sin(2*np.pi*f*t)
def noise(t,f):
    return sosfilt(butter(3,f,fs=R,output="sos"),rng.standard_normal(len(t)))
def output(name,s):
    pcm=np.int16(25400*s/np.max(np.abs(s)))
    with wave.open(str(Path("assets/sound")/(name+".wav")),"wb") as w:
        w.setparams((1,2,R,len(s),"NONE",""))
        w.writeframes(pcm.tobytes())

t=clock(.86)
thud=np.exp(-7*t)*(tone(t,64+43*np.exp(-25*t))+.3*tone(t,127)+noise(t,2400))
t=clock(1.62)
output('masonry',np.tanh(2.4*noise(t,460)*np.exp(-2.6*t)+
    noise(t,5700)*np.exp(-4.2*t)*(.52+.3*tone(t,7))+.6*tone(t,70-19*t)*np.exp(-8*t)))
t=clock(.68)
output('hooves',sum((t>d)*np.exp(-36*np.maximum(t-d,0))*
    (.58*tone(t-d,f)+noise(t,2700)) for d,f in [(0,155),(.11,177),(.32,128),(.39,192)]))
t=clock(2.4)
crowd=np.zeros_like(t)
for i in range(72):
    v=t-rng.uniform(0,.71)
    wavelet=rng.uniform(98,227)*(1+.08*np.sin(4*v)+.02*np.sin(13*v))
    crowd+=np.maximum(0,np.sin(v*np.pi/1.64))**2*(tone(v,wavelet)+.3*tone(v,2*wavelet)+noise(t,2900))
output("rally",crowd*np.minimum(1,(2.4-t)*8))

track=np.zeros(R*32)
def add(at,voice):
    start=round(R*at)
    stop=min(len(track),start+len(voice))
    track[start:stop]+=voice[:stop-start]
    if stop-start<len(voice):
        track[:len(voice)-(stop-start)]+=voice[stop-start:]
def reed(note,duration):
    t=clock(duration)
    f=146.832*2**(note/12.)
    v=t+.0007*tone(t,4.7)
    return (.8*tone(v,f)+.31*tone(v,2*f)+.18*tone(v,3*f)+.07*tone(v,4*f))*np.minimum(1,t*18)*np.minimum(1,(duration-t)*7)
motifs=[[0,7,5,3],[2,3,7,10],[8,7,5,3],[2,-2,0,0],[12,10,7,10],[8,5,7,3],[5,7,3,2],[0,-2,-5,-2]]
for bar in range(16):
    at=2*bar
    root=[0,-2,-4,-5,0,-4,-5,-5][bar%8]
    add(at,.31*reed(root-12,2.1))
    add(at,.12*reed(root-5,2.13))
    for j,key in enumerate(motifs[bar%8]):
        hit=at+j*.5
        add(hit,thud*(.7 if j==0 else .44 if j==2 else .2))
        if j==3:
            add(hit+.25,.22*thud)
        t=clock(.75)
        hz=146.832*2**(key/12.)
        pluck=np.exp(-6*t)*(.5*tone(t,hz*2)+.18*tone(t,hz*4)+.09*tone(t,hz*6))
        add(hit+.25,pluck*.55)
        if bar%4!=3 or j!=3:
            add(hit,reed(key+(12 if bar>=8 else 0),.55)*.32)
        if j%2==0:
            add(hit,.19*reed(key,1.05))
track+=.19*np.roll(track,round(.368*R))+.11*np.roll(track,round(.673*R))
output("standards",np.tanh(track*.74))
