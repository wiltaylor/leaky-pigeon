"""Synthesize original instrument one-shots and Foley. Pack into SPU ADPCM."""
from pathlib import Path
import numpy as np
from scipy.signal import butter, sosfilt

OUT = Path("build/art")
SR = 22050
RNG = np.random.default_rng(42986)
bank = bytearray()
ids = []
offsets = []
pi = np.pi

def adpcm(pcm):
    """Encode 28 PCM samples per 16-byte ADPCM block, tracking SPU history."""
    out = bytearray(16)
    data = np.pad(pcm,(0,(-len(pcm))%28)).tolist()
    last = prev = 0
    for pos in range(0,len(data),28):
        block = data[pos:pos+28]
        best = None
        for index, (c0,c1) in enumerate([(0,0),(60,0),(115,-52),(98,-55),(122,-60)]):
            a,b = last,prev
            peak = 0
            for sample in block:
                residual = sample-((a*c0 + b*c1 + 32)>>6)
                peak = max(peak,abs(residual))
                a,b = sample,a
            shift = max(0, min(12, 15 - (peak + peak//14).bit_length()))
            step = 1<<(12-shift)
            vals=[]
            error=0
            a,b = last,prev
            for sample in block:
                prediction=(a*c0+b*c1+32)>>6
                quant = (sample-prediction+step//2)//step
                quant = max(-8,min(7,quant))
                a,b = max(-32768,min(32767,prediction+quant*step)),a
                error += (a-sample)**2
                vals.append(quant&15)
            if best is None or error<best[0]:
                best=(error,index,shift,a,b,vals)
        _,idx,shift,last,prev,vals=best
        out.extend([idx*16+shift,0])
        out.extend(a+16*b for a,b in zip(vals[::2], vals[1::2]))
    # Terminal silent block: key off, no repeat.
    out.extend(bytes([0,1])+bytes(14))
    out.extend(bytes((-len(out))%64))
    return out

def put(name, wave):
    ids.append("S_"+name)
    offsets.append(len(bank))
    shape = np.linspace(0,1,19)
    wave[:len(shape)] *= shape
    wave[-88:] *= np.linspace(1,0,88)
    wave = np.clip(wave/max(1e-8,np.max(np.abs(wave))),-1,1)
    bank.extend(adpcm(np.rint(wave*26900).astype(np.int16)))

def time(sec):
    return np.arange(round(sec*SR))/SR

def osc(f):
    return np.sin(2*pi*np.cumsum(f)/SR)

def env(t, attack, release):
    return np.minimum(1,t/attack)*np.exp(-t/release)

def noise(t, low=0, high=0):
    n=RNG.normal(size=len(t))
    if low and high:
        filt=butter(2,[low,high],btype="bandpass",output="sos",fs=SR)
    elif low: filt=butter(2,low,btype="high",output="sos",fs=SR)
    else: filt=butter(2,high,btype="low",output="sos",fs=SR)
    return sosfilt(filt,n)

def place(dest, seq, seconds, vol=1.0):
    offset=round(seconds*SR)
    n=min(len(seq),len(dest)-offset)
    if n>0: dest[offset:offset+n]+=vol*seq[:n]

def note(f, sec, decay, timbre=.5):
    t=time(sec)
    phase=2*pi*t*f
    return (np.sin(phase+timbre*np.sin(2*phase)*np.exp(-t*13)) +
            0.15*np.sin(3*phase))*env(t,.004,decay)

def riff(notes, step, decay=.1):
    buf = time(step*len(notes)+4*decay)*0
    for i, f in enumerate(notes):
        if f: place(buf,note(f,4*decay,decay),step*i)
    return buf

# Effects are kept in the same order as enum Sound in game.h.
t=time(.78)
coo = np.zeros(len(t))
for at,f,d in [(0,515,.16),(.13,422,.56)]:
    x=time(d)
    freq=f*(.89+.19*np.sin(pi*x/d)+.013*np.sin(x*2*pi*17))
    a=osc(freq) + .23*osc(2*freq)+.11*osc(3*freq)
    place(coo,a*np.sin(pi*x/d)**.6,at)
put("COO",coo)
put("TAP",riff([704,1056],.041,.025))
t=time(.17)
put("RELEASE", (osc(95+210*np.exp(-t*29)+30*np.sin(152*t))+
                .42*noise(t,220,890))*env(t,.003,.049))
t=time(.39)
slap=noise(t,100,1400)*env(t,.002,.052)+.85*osc(75+240*np.exp(-t*55))*env(t,.002,.06)
for i in range(18):
    dur=RNG.uniform(.04,.12)
    x=time(dur)
    p=RNG.uniform(220,930)
    place(slap,osc(p+p*1.3*x/dur)*np.sin(x*pi/dur)**2,RNG.uniform(.012,.217),RNG.uniform(.05,.23))
put("PLOP",slap)
t=time(.68)
put("BELL", (np.sin(2*pi*1440*t)+.7*np.sin(2*pi*1470*t)+
              .3*np.sin(2*pi*2770*t))*env(t,.001,.16))
t=time(.34)
paper=noise(t,550,4700)*np.sin(t*pi/.34)**.7*(.3+.6*np.sin(51*t)**8)
place(paper,riff([785,1176],.061,.06),.037,1.35)
put("PAPER",paper)
put("CASH",riff([659,830,988,1319],.064,.111))
t=time(.43)
yelp=osc(370+425*np.sin(11*t)+64*np.sin(85*t))
put("OUCH",np.tanh(2*yelp)*np.sin(t*pi/.43)**.55)
t=time(.23)
put("WARNING",(osc(555+210*np.cos(60*t))+osc(1110+420*np.cos(60*t))*.33)*env(t,.005,.08))
t=time(.35)
put("TOAST",noise(t,430,6000)*env(t,.007,.095)*np.cos(67*t)**4+.46*riff([391,659],.07,.0525))
put("CHEER",riff([392,523,659,784],.106,.12))
t=time(.38)
put("VAN",osc(770+340*np.sin(t*10)+30*np.sin(110*t))*np.sin(pi*t/.38)**1.5)
put("STING",riff([293.66,311.13,0,220,146.83],.134,.17))
put("WIN",riff([523.25,659.25,783.99,0,1046.5,987.77,1046.5],.087,.138))
put("FAIL",riff([349.23,329.63,311.13,293.66,0,146.83],.149,.159))

# Original compact funk kit for the in-game score.
t=time(.29)
put("KICK", (osc(53+141*np.exp(-t*50)+15*np.exp(-t*15))+
             .14*noise(t,3000)*np.exp(-t*150))*env(t,.001,.068))
t=time(.22)
put("SNARE", noise(t,520,8500)*env(t,.001,.046)+
             1.15*osc(170+141*np.exp(-t*45))*env(t,.002,.043))
t=time(.098)
put("HAT",noise(t,6900)*env(t,.001,.015))
t=time(.29)
put("OPEN",noise(t,6300)*env(t,.001,.061))
t=time(.216)
put("RIM", (np.sin(1352*2*pi*t)+.8*np.sin(868*2*pi*t)+noise(t,400,6000)*.32)*env(t,.0008,.026))
t=time(.50)
p=2*pi*65.406*t
put("BASS",np.tanh(1.45*(np.sin(p+.63*np.sin(2*p)*np.exp(-t*25))+
     .38*np.sin(2*p)*np.exp(-t*9)+.32*np.sin(3*p)*np.exp(-t*14))) * env(t,.005,.178))
t=time(.84)
p=2*pi*261.626*t
put("KEY", (np.sin(p+.26*np.sin(2*p)*np.exp(-t*4))+.27*np.sin(2.006*p)+
            .23*np.sin(6.99*p)*np.exp(-t*19))*env(t,.006,.256))
t=time(.42)
p=2*pi*261.626*t-.6*(1-np.exp(-t*30))+.078*np.sin(t*37)
brass=sum((np.sin(k*p)+np.sin(k*1.006*p))/(1+abs(k-2)) for k in range(1,8))
put("HORN",np.tanh(.54*brass)*env(t,.021,.14)*np.minimum(1,(.42-t)*9))
t=time(.51)
p=2*pi*523.251*t+.12*np.sin(t*38)
put("FLUTE",(np.sin(p)+.31*np.sin(2*p)+.14*np.sin(3*p)+
             .07*noise(t,500,6000)*np.exp(-t*20))*env(t,.008,.18))
t=time(.80)
p=2*pi*523.251*t
put("CHIME",(np.sin(p)+.45*np.sin(2.003*p)+.24*np.sin(5.96*p)*np.exp(-t*10))*env(t,.002,.19))

assert len(bank)<0x80000-0x1100
(OUT / "sounds.bin").write_bytes(bank)
with (OUT / "samples.h").open("w") as header:
    print("#pragma once\n#include <stdint.h>",file=header)
    print("enum Sample {"+",".join(ids)+"};",file=header)
    print("static const uint16_t addresses[]={"+",".join(str((0x1100+x)//8) for x in offsets)+"};",file=header)
    steps=[round(2048*2**(i/12)) for i in range(-36,36)]
    print("static const uint16_t pitches[]={"+",".join(map(str,steps))+"};",file=header)
print(f"SPU bank uses {len(bank)} bytes for {len(ids)} samples")
