"""Original 48-bar 6/8 court dance: The Juniper Road."""
import numpy as np,wave
sr=22050
beat=.285
size=round(sr*beat*48*6)
mix=np.zeros(size)
rng=np.random.default_rng(16)
def note(at,midi,dur,amp,voice):
 n=int(sr*beat*dur)
 t=np.arange(n)/sr
 phase=2*np.pi*440*2**((midi-69)/12)*t
 if voice==0:
  y=sum(v*np.sin(k*phase*(1+.00005*k*k))*np.exp(-t*(2+k*1.1)) for k,v in enumerate([0,1,.49,.28,.13,.06]))
 elif voice==1:
  ph=phase+.047*np.sin(33*t)
  y=(np.sin(ph)+.12*np.sin(2*ph)+.055*np.sin(3*ph)+.014*rng.normal(size=n))*(1-np.exp(-19*t))*np.exp(-t*.46)
 elif voice==2:y=(np.sin(phase)+.23*np.sin(phase*2))*(1-np.exp(-9*t))
 else:y=np.exp(-t*14)*(np.sin(420*t-6*np.exp(-t*27))+.16*rng.normal(size=n))
 y*=amp*np.minimum(t*230,1)*np.minimum(1,(n/sr-t)*13)
 off=round(sr*at*beat);mix[(off+np.arange(n))%size]+=y
chords=[(38,45,50,53,57),(36,43,48,52,55),(34,41,46,50,53),(41,48,53,57,60),(43,50,55,58,62),(33,40,45,49,52)]
progress=[0,1,2,3,4,0,5,0,3,1,4,0,2,4,5,0]
tune=[[69,72,74,76],[76,74,72,67],[70,72,74,77],[76,77,72,69],[70,69,67,65],[65,67,69,74],[73,69,71,73],[74,69,65,62],[77,76,77,81],[79,76,72,74],[70,74,79,77],[76,74,72,69],[70,72,74,65],[67,69,70,74],[73,76,69,73],[74,72,69,74]]
for j in range(48):
 b=6*j;c=chords[progress[j%16]]
 for h,k in enumerate([0,2,3,1,4,3]):note(b+h,c[k],3,.18 if h%3==0 else .109,0)
 note(b,c[0],6.1,.056,2)
 if j>=8 and j<44:
  note(b,36,1.4,.15,3);note(b+3,36,1.3,.09,3)
 for h,k in enumerate(tune[j%16]):
  if j>=16 and j<32 and h==1:note(b+1.6,k+2,.45,.085,1)
  note(b+[0,2,3,5][h],k,[2,1,2,1][h],.115 if j>=4 and j<44 else .102,int(4<=j<44))
for offset,amt in [(.104,.15),(.232,.105),(.442,.055)]:mix+=np.roll(mix,int(sr*offset))*amt
mix/=np.abs(mix).max()
with wave.open('assets/juniper.wav','wb') as f:
 f.setparams((1,2,sr,0,'NONE',''));f.writeframes((mix*11800).astype('<i2').tobytes())
print(size/sr,np.sqrt(np.mean(mix**2)))
