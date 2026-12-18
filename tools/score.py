"""Render the original 1.0 music and sound bank. Run from the repository root."""
from pathlib import Path
import wave
import numpy as np
from scipy import signal

OUT = Path("assets/sound")
OUT.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(8321)
rate = 22050
tau = 2*np.pi

def time(seconds):
    return np.arange(round(seconds * rate)) / rate

def noise(t, low, high):
    wavelet = signal.sosfilt(signal.butter(3, (low, high), btype="bandpass",
                                          fs=rate, output="sos"), rng.normal(size=len(t)))
    return wavelet / wavelet.std()

def write(name, samples, rms, loop=False):
    samples -= samples.mean()
    if not loop:
        fade = min(len(samples)//4, 420)
        samples[-fade:] *= np.linspace(1, 0, fade)
        samples[:24] *= np.linspace(0, 1, 24)
    samples *= rms / samples.std()
    samples = .92 * np.tanh(samples/.92)
    with wave.open(str(OUT / (name+".wav")), "wb") as stream:
        stream.setparams((1,2,rate,0,"NONE",""))
        stream.writeframes((samples*32765).astype("<i2").tobytes())

def layer(track, at, sound):
    idx = (round(at*rate) + np.arange(len(sound))) % len(track)
    track[idx] += sound

def voice(key, seconds, style):
    t = time(seconds)
    f = 440 * 2**((key-69)/12)
    ph = tau*f*t
    if style == "lute":
        y = sum(amp*np.sin(ph*i*(1+.00004*i*i))*np.exp(-t*(2+.93*i))
                for i,amp in enumerate([0,1,.6,.22,.11,.08,.04]))
        y += .04*noise(t,800,4000)*np.exp(-71*t)
        attack = .003
    elif style == "drum":
        y = np.sin(ph-4*np.exp(-47*t))*np.exp(-9*t)
        y += .6*np.sin(1.48*ph)*np.exp(-14*t)+.38*noise(t,150,2300)*np.exp(-30*t)
        attack = .002
    elif style == "pipe":
        ph += .095*np.sin(33*t)+.026*np.sin(7*t)
        y = np.sin(ph)+.17*np.sin(2*ph)+.065*np.sin(3*ph)+.021*noise(t,640,4200)
        attack = .061
    elif style == "brass":
        ph += .2*np.sin(29*t)+.9*np.exp(-15*t)
        y = sum(np.sin(ph*i)*a for i,a in enumerate([0,.66,.54,.41,.26,.13,.06,.02]))
        attack = .094
    else:
        y = sum(np.sin(ph*i*d+.13*np.sin(29*t))/i**1.7
                for d in (.997,1.003) for i in range(1,7))*.43
        attack = .17
    return y * np.minimum(1,t/attack) * np.minimum(1,(seconds-t)/min(seconds*.25,.17))

# Eight eighth notes per bar. The winter theme uses the same modal palette at half speed.
def suite(name, beat, bass, tune, style):
    track = np.zeros(round(rate*beat*8*len(bass)*2))
    def play(offset, note, beats, gain, timbre):
        layer(track,(bar*8+offset)*beat,voice(note,beats*beat,timbre)*gain)
    martial = style in ("march","siege")
    for bar, root in enumerate(bass*2):
        third = 3 if root%12 in (2,7,9) else 4
        chord = [root,root+7,root+12,root+12+third,root+19]
        play(0,root,8.35,.17,"viol")
        play(0,root+7,7.92,.1,"viol")
        if martial:
            for beat_at in ([0,1.5,3,4,6,7] if style=="march" else [0,2,2.5,5,6]):
                play(beat_at,32 if beat_at%2==0 else 41,2,.48 if beat_at%4==0 else .23,"drum")
            for j in range(8):
                play(j,chord[[0,1,2,1,0,2,3,1][j]],.91,.145,"viol")
            if bar%4==3:
                for j in range(4):
                    play(6+j*.5,46,.55,.13+j*.033,"drum")
        else:
            for j, index in enumerate([0,2,1,3,4,1,2,3]):
                play(j+.022*(j%2),chord[index]+(12 if style=="folk" else 0),3,.25 if j%4==0 else .14,"lute")
            if style=="folk":
                for j in (0,3,4,6):
                    play(j,39 if j in (0,4) else 51,1.5,.15,"drum")
        phrase=tune[bar%len(tune)]
        lengths = [3,1,2,2] if bar%2==0 else [2,2,3,1]
        if bar%4==3:
            lengths=[2,1,1,4]
        offset=0
        for j,(key,dur) in enumerate(zip(phrase,lengths)):
            if key:
                if martial:
                    play(offset,key-12,dur*.96,.135,"brass" if bar%4!=2 else "viol")
                else:
                    play(offset,key,dur*1.04,.135,"pipe" if style=="folk" or bar%8>3 else "viol")
                if bar>=len(bass):
                    play(offset,key-12,dur*1.14,.11,"viol" if style!="winter" else "lute")
            offset+=dur
    for delay, strength in ((.075,.17),(.193,.12),(.372,.082),(.691,.053)):
        track += strength*np.roll(track,round(rate*delay))
    write(name,track,.135,True)

suite("hearth",.225,[38,43,36,41,38,34,36,38,41,36,43,38,34,43,33,38],[
 (74,76,77,81),(79,77,74,72),(76,79,76,72),(69,72,76,77),
 (81,79,77,74),(77,74,72,70),(72,76,79,76),(74,72,69,74),
 (69,72,77,79),(76,74,72,67),(70,74,79,77),(76,77,76,74),
 (70,74,77,81),(79,74,70,67),(69,73,76,79),(77,76,73,74)],"folk")
suite("frost",.46,[38,34,41,36,43,38,33,38,34,36,38,38],[
 (65,0,69,72),(70,69,65,0),(69,72,77,76),(72,67,0,64),
 (67,69,70,74),(69,65,62,0),(64,67,69,61),(62,65,69,74),
 (77,76,74,0),(72,69,67,64),(65,69,74,72),(69,65,64,62)],"winter")
suite("banners",.197,[38,38,36,34,38,41,43,33,38,36,34,33,43,41,33,38],[
 (62,69,74,0),(74,76,77,74),(72,67,72,76),(77,74,70,65),
 (69,69,74,76),(77,81,77,72),(79,77,74,70),(69,73,76,0),
 (81,77,74,69),(79,76,72,67),(77,74,70,69),(73,76,79,81),
 (79,74,70,67),(69,72,77,81),(76,73,69,64),(65,69,73,74)],"march")
suite("breach",.297,[38,39,38,33,34,36,38,38,43,39,33,38],[
 (62,0,69,0),(70,67,63,0),(65,64,62,0),(69,73,76,0),
 (77,74,70,65),(67,72,76,72),(74,69,65,0),(62,0,65,69),
 (70,74,79,77),(75,70,67,63),(64,69,73,76),(74,69,65,62)],"siege")

for name, notes in [("signal",[50,57,62]),("victory",[62,66,69,74]),("defeat",[58,53,50,45])]:
    sound=time(3.2)*0
    for j,key in enumerate(notes):
        layer(sound,.37*j,voice(key,1.75 if j==len(notes)-1 else .36,"brass"))
    write(name,sound,.14)
for i,f in enumerate((815,655,940)):
    t=time(.92)
    y=sum(np.sin(t*tau*f*ratio)*np.exp(-t*(6+3*j))/(1+j*.21)
          for j,ratio in enumerate((1,1.46,2.68,3.8,5.1)))
    write("iron"+str(i),.55*y+noise(t,500,6300)*np.exp(-67*t),.091)
t=time(.82)
write("ram",voice(33,.82,"drum")+.36*noise(t,55,520)*np.exp(-6*t)+.18*noise(t,1200,3100)*np.exp(-22*t),.18)
write("arrow",noise(t,1200,4200)*np.exp(-65*(t-.21)**2)+.37*np.sin(tau*(1730*t-900*t*t))*np.exp(-68*(t-.22)**2)+.65*noise(t,100,850)*np.exp(-85*abs(t-.47)),.075)
write("step",voice(45,.82,"drum")*.68+np.exp(-28*abs(t-.108))*noise(t,210,740)*.38,.092)
write("click",voice(76,.21,"lute"),.089)
t=time(5)
write("thunder",noise(t,38,180)*np.exp(-t*.94)*(.68+.32*np.cos(8*t))+noise(t,70,740)*np.exp(-t*4)*.26,.125)
for name in ("rain","wind","birds","surf"):
    t=time(14)
    if name=="rain":
        y=noise(t,850,5600)*.47+noise(t,220,1700)*.6
        for j in range(420):
            d=time(.057)
            layer(y,rng.uniform(0,14),np.sin(tau*(rng.uniform(650,2700)*d+3500*d*d))*np.exp(-94*d)*2)
    if name=="wind":
        y=noise(t,90,680)*(.56+.29*np.sin(t*1.7)+.15*np.cos(5*t))+.15*noise(t,395,444)
    if name=="surf":
        y=(noise(t,110,740)+.33*noise(t,700,4000))*(.2+.8*np.sin(t*.85)**4)
    if name=="birds":
        y=noise(t,120,520)*.034
        for start in [1.32,4.78,10.58]:
            for j in range(4):
                d=time(.166)
                layer(y,start+j*.212,np.sin(tau*((2120+j*101)*d+2400*d*d))*np.sin(d*np.pi/.166)**2*.18)
    y*=np.minimum(1,t*3)*np.minimum(1,(14-t)*3)
    write(name,y,.031 if name=="birds" else .067,True)
