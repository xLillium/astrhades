"""Original procedural score and foley for Ashen Vow. Requires NumPy, SciPy, ffmpeg."""
import math
from pathlib import Path
import subprocess
import numpy as np
from scipy import signal
from scipy.io import wavfile

OUT=Path(__file__).resolve().parents[1]/'assets'/'audio'
OUT.mkdir(exist_ok=True,parents=True)
sr=32000
rng=np.random.default_rng(81471)
tau=2*math.pi

def time(sec):
    return np.arange(round(sec*sr),dtype=np.float64)/sr

def envelope(t,attack,decay):
    x=np.maximum(0,t)
    return (1-np.exp(-x/attack))*np.exp(-x/decay)

def smooth(t,a,b):
    f=np.clip((t-a)/(b-a),0,1)
    return f*f*(3-2*f)

def osc(freq,t,offset=0):
    return np.sin(tau*freq*t+offset)

def bend(t,start,end,speed,phase=0):
    return np.sin(tau*(t*end+(start-end)*speed*(1-np.exp(-t/speed)))+phase)

def bp(a,lo,hi):
    return signal.sosfilt(signal.butter(2,[lo,hi],fs=sr,btype='band',output='sos'),a)

def noise(t,lo=180,hi=3800):
    x=bp(rng.standard_normal(len(t)),lo,hi)
    return x/(np.std(x)+1e-8)

def resonators(t,freq,decay,rates,attack=.001,damping=.24):
    out=np.zeros_like(t)
    for i,r in enumerate(rates):
        out+=osc(freq*r,t,rng.uniform(-1,1))*envelope(t,attack,decay/(1+i*damping))/(1+i*.82)
    return out

def boom(t,base=55):
    return bend(t,base*4.9,base,.024)*envelope(t,.0013,.145)+.26*noise(t,42,197)*envelope(t,.001,.2)

def hit(t,freq=270):
    return .43*noise(t,1300,8100)*envelope(t,.0001,.014)+.5*noise(t,420,1450)*envelope(t,.0006,.036)+.53*bend(t,freq*2.85,freq,.007)*envelope(t,.0001,.05)

def swish(t,start=0,tr=.22):
    t=t-start
    h=smooth(t,.001,tr*.59)*(1-smooth(t,tr*.54,tr*1.41))
    v=smooth(t,0,tr)
    return h*(noise(t,130,570)*(1-v)*.68+noise(t,821,2220)*.26+noise(t,2800,6670)*v*.17)

def reverb(x,size,amount,loop=False):
    tr=time(size)
    ir=noise(tr,126,6200)*np.exp(-tr*5.87/size)*smooth(tr,.008,.036)
    ir=ir/np.sqrt(np.dot(ir,ir))
    for f,level in ((.026,.117),(.049,.124),(.069,.09),(.092,.075),(.143,.065)):
        ir[int(f*sr)]+=level
    wet=signal.fftconvolve(x,ir)
    if loop:
        wet[:len(ir)-1]+=wet[len(x):]
    return x+amount*wet[:len(x)]

def effect(name,raw,peak=.77,room=.17):
    t=np.arange(len(raw))/sr
    x=reverb(raw,.55,room) if room else raw
    x=np.tanh(x*1.42/(np.max(abs(x))+1e-8))
    x*=peak/np.max(abs(x))
    x*=smooth(t,0,.00036)*(1-smooth(t,t[-1]-.046,t[-1]))
    wavfile.write(OUT/(name+'.wav'),sr,(32767*x).astype('<i2'))

def effects():
    for i in range(3):
        t=time(.68)
        f=[703,869,541][i]
        air=swish(t,-.024,[.147,.128,.211][i])
        blade=resonators(t,f,.154,[1,1.34,2.52,3.98],.049)
        effect('slash'+str(i),air*.93+blade*.32+boom(t-.0,101)*(.36 if i==2 else .21),.55)
        t=time(.786)
        metal=resonators(t,[605,779,669][i],.18,[1,1.555,2.739,3.41,5.46,6.53])
        effect('impact'+str(i),hit(t,173+i*25)*1.24+metal*.432+boom(t,76-i*6)*.94,.88)
        t=time(.281)
        effect('step'+str(i),bp(hit(t,110+i*11),71,1872)+noise(t,1131,2432)*envelope(t,.021,.039)*.23,.423,.095)
    t=time(.896)
    effect('dash',swish(t,-.063,.16)*.79+noise(t,63,471)*envelope(t,.006,.113)*.511+
           bend(t,799,187,.088)*envelope(t,.019,.157)*.224+.115*osc(1105,t)*envelope(t,.12,.15),.62,.24)
    effect('evade',.3*swish(t,-.024,.245)+resonators(t,1108.73,.197,[1,1.51,2.007,2.456],.007),.69,.32)
    effect('lance',.92*boom(t,80)+1.2*swish(t,-.012,.192)+
           .509*bend(t,2248,316,.08)*envelope(t,.006,.126)+
           .41*resonators(t,897,.251,[1,1.5,2.001,2.26,3.01],.026),.87,.21)
    effect('shatter',hit(t,261)+boom(t,63)*.817+
           resonators(t,1283,.157,[1,1.537,1.83,2.756,4.633])*.48,.86,.27)
    effect('hurt',1.22*boom(t,66)+hit(t,144)+noise(t,70,453)*envelope(t,.009,.121)*.72+
           bend(t,328,52,.096)*envelope(t,.006,.188)*.47,.86)
    effect('fall',boom(t,56)*.74+swish(t,.0,.312)*.87+hit(t,273)*.89+
           bend(t,807,191,.129)*envelope(t,.017,.155)*.212,.72,.24)
    t=time(1.34)
    # Audio silhouettes correspond to the attack shape.
    growl=noise(t,83,261)*(.65+.28*osc(37,t))
    effect('snarl',(growl+np.tanh(2.4*bend(t,106,82,.105))*.76)*envelope(t,.063,.149)+
              noise(t,427,891)*envelope(t,.048,.12)*.299,.61)
    effect('rush',swish(t,-.064,.231)+boom(t,77)*.51+growl*envelope(t,.021,.087)*.7,.67)
    effect('brace',hit(t,231)*.63+resonators(t,246,.408,[1,1.335,2.651,3.33,4.76,8.42])*.48+
           noise(t,70,310)*smooth(t,0,.85)*(1-smooth(t,.69,.981))*.18,.69,.28)
    effect('invocation',resonators(t,561.3,.492,[1,1.503,2.012,4.01],.053)*.51+
           bend(t,375,961,.52)*envelope(t,.22,.343)*.57+swish(t,.33,.32)*.21,.543,.26)
    effect('bolt',swish(t,-.02,.16)+bend(t,1329,243,.066)*envelope(t,.001,.135)*.67+
           .273*resonators(t,610,.147,[1,1.34,2.01]),.55,.29)
    effect('crash',boom(t,47)*1.18+hit(t,169)*1.21+noise(t,59,335)*envelope(t,.0007,.244)*.954+
           noise(t,263,1814)*envelope(t,.001,.132)*.466+resonators(t,123,.315,[1,1.83,3.33,5.68])*.483,.891,.26)
    effect('summon',noise(t,66,273)*envelope(t,.019,.344)*.7+swish(t,.01,.329)*.49+
           .281*resonators(t,279.51,.25,[1,1.008,1.498,2.25],.153),.546,.31)
    t=time(2.74)
    effect('fury',boom(t,43)*1.26+noise(t,55,167)*envelope(t,.12,.514)*.68+
           .83*np.tanh(1.86*bend(t,126,53,.422))*envelope(t,.054,.712)+
           hit(t,321)*.47+.465*resonators(t,90,.63,[1,1.033,1.49,2.15,3.029],.092),.81,.36)
    effect('wave',boom(t,62)*.73+hit(t,202)*.34+resonators(t,146.83,.753,[1,1.499,2.22,3.413,4.21],.046),.62,.31)
    effect('clear',sum(resonators(t-i*.061,f,.58,[1,2.008,2.98,5.1],.017)*.52
              for i,f in enumerate([293.66,440,587.33,880])),.565,.39)
    t=time(.532)
    effect('focus',noise(t,1488,5410)*envelope(t,.0001,.008)+
           resonators(t,760,.061,[1,1.499,2.92,4.6])*.9,.401)
    effect('decide',hit(t,357)*.443+resonators(t,440,.17,[1,1.5,2.005,3.46])*.72+boom(t,104)*.575,.637)
    t=time(4.4)
    for win in (True,False):
        x=boom(t,56)*.657
        chord=[146.83,220,293.66,369.99,440,587.33,880] if win else [146.83,174.61,155.56,146.83,110,73.42]
        for i,f in enumerate(chord):
            x+=resonators(t-i*(.124 if win else .281),f,.839,[1,1.999,3.012,4.17],.016)*.35
        x+=noise(t,56,341)*envelope(t,.111,.876)*.216
        effect('victory' if win else 'defeat',x,.679,.45)

def ogg(name,a,level):
    x=a*(level/np.sqrt(np.mean(a*a)))
    y=np.tanh(x)
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','s16le','-ar',str(sr),
         '-ac','2','-i','-','-c:a','libvorbis','-q:a','5',str(OUT/(name+'.ogg'))],
         check=True,input=(32767*y).astype('<i2').tobytes())

def ambience():
    t=time(12)
    out=[]
    for i in range(2):
        rumble=noise(t,36,118)+.32*noise(t,333,544)+.13*noise(t,2350,7100)
        x=rumble*(.6+.158*osc(.25,t)+.089*osc(.75,t,.12*i))
        for _ in range(154):
            n=int(rng.uniform(0,11.88)*sr)
            k=time(.114)
            x[n:n+len(k)]+=rng.uniform(.1,2.5)*noise(k,690,4521)*envelope(k,.0003,rng.uniform(.002,.021))
        out.append(x*smooth(t,0,.062)*(1-smooth(t,11.896,12)))
    ogg('caldera',np.stack(out,axis=-1),.065)

def hz(midi):
    return 440*2**((midi-69)/12)

def score():
    # 24 bars. Three synchronized parts are blended by the encounter director.
    beat=.5
    bars=24
    count=int(bars*4*beat*sr)
    theme,drums,boss=[np.zeros((count,2)) for _ in range(3)]
    def place(bus,seq,mono,gain,pan=0):
        i=int(seq*beat*sr)%count
        stereo=mono[:,None]*(gain*np.sqrt(np.array([[.5-pan*.5,.5+pan*.5]])))
        n=min(count-i,len(mono))
        bus[i:i+n]+=stereo[:n]
        bus[:len(mono)-n]+=stereo[n:]
    def lyre(note,span=1.84,mute=False):
        t=time(span)
        f=hz(note)
        wave=t+.000024*osc(3.1,t)
        decay=.455 if not mute else .131
        z=np.zeros_like(t)
        for j,r in enumerate([1,1.005,2.002,2.007,3.012,4.019,5.04,7.03,8.07]):
            amp=[.9,.65,.56,.27,.39,.166,.205,.135,.079][j]
            z+=amp*osc(f*r,wave,rng.uniform(-.45,.45))*envelope(t,.00151,decay/(1+j*.31))
        z+=noise(t,1237,4685)*envelope(t,.0006,.009)*.14
        return z*(1-smooth(t,span*.71,span))
    def bowed(note,sec,open=False):
        t=time(sec+.41)
        f=hz(note)
        z=np.zeros_like(t)
        for k in range(3):
            wave=t*rng.uniform(.997,1.003)+.00013*osc(rng.uniform(3.9,5.1),t,rng.uniform(0,tau))
            for j in range(1,9 if open else 6):
                z+=osc(f*j,wave,rng.uniform(0,tau))/(j**1.26)
        return (z*.336+.017*noise(t,310,2173))*smooth(t,0,min(sec*.29,.448))*(1-smooth(t,sec*.774,sec+.41))
    def drum(f,hollow=False):
        t=time(.748)
        x=bend(t,f*3.58,f,.021)*envelope(t,.0012,.136)
        x+=.4*bend(t,f*3.3,f*1.562,.018)*envelope(t,.0003,.129)
        x+=.438*noise(t,70,402)*envelope(t,.001,.079)
        x+=.279*noise(t,1210,3820)*envelope(t,.0004,.018)
        if hollow:x+=resonators(t,f*1.43,.16,[1,1.425,1.805,2.114])*.46
        return np.tanh(x*1.34)
    # D Phrygian, with the C-sharp cadence in the last bars.
    root=[38,38,39,38,34,36,39,33,38,38,41,39,34,36,39,33,38,39,38,36,34,31,33,33]
    hook=[
        (0,62),(.75,65),(1.5,64),(2,63),(2.5,62),(3.25,57),(4,55),(5.5,57),(6,60),
        (8,63),(8.75,62),(9.5,60),(10.5,55),(11,58),(12,57),(13.5,53),(14.5,50),
        (16,53),(17,57),(17.5,58),(18,62),(19.5,65),(20,67),(21,65),(21.5,63),(22,60),
        (24,63),(25.5,62),(26.5,58),(27,55),(28,57),(29.5,61),(30.25,64),(31,61)]
    for cycle in range(3):
        for j,(b,note) in enumerate(hook):
            if cycle==0 and j%2==1:continue
            if cycle==1 and j>21:note+=12
            if cycle==2 and j<5:note+=12
            if cycle==2 and b>=24:note=[65,62,58,55,57,61,64,61][j-len(hook)]
            place(theme,cycle*32+b,lyre(note),rng.uniform(.109,.161),rng.uniform(-.36,.1))
            place(theme,cycle*32+b+.743,lyre(note),.027,.69)
    for i,base in enumerate(root):
        offset=i*4
        place(theme,offset-.3,bowed(base-12,2.18),.219,-.08)
        place(theme,offset-.18,bowed(base,1.94),.107,.4)
        place(theme,offset+.38,bowed(base+7,1.6),.072,-.53)
        if i%2==0:
            place(theme,offset,bowed(base+12,3.63),.055,.33)
        for j,u in enumerate([0,.75,1,1.75,2,2.5,3,3.25,3.5]):
            if i%4==0 and j in [1,3,8]:continue
            if i%3==0 and j==2:continue
            if i%8==7 and j>5:continue
            note=base+[0,12,0,7,0,12,7,12,0][j]
            place(drums,offset+u,lyre(note,.646,True),.124 if j%2==0 else .085,.198)
        for j,u in enumerate([0,.75,1.5,2,2.75,3,3.75]):
            if i%4<2 and j in (1,4,6):continue
            if i%4==3 and j==4:continue
            f=[52,101,87,56,112,78,94][j]
            gain=[.472,.119,.338,.351,.156,.329,.09][j]
            place(drums,offset+u,drum(f,j%2==0),gain,(j%3-1)*.243)
        for j in range(8):
            t=time(.177)
            z=noise(t,3661,10731)*envelope(t,.001,.018+j%2*.01)
            place(drums,offset+j*.5+rng.uniform(-.012,.013),z,rng.uniform(.019,.046),(-1)**j*.39)
        if i%4==3:
            for j in range(4):
                place(drums,offset+3+j*.25,drum(123-j*12,True),.106+.056*j,-.4+.22*j)
        if i%8==0:
            t=time(2.84)
            cym=(noise(t,2508,8771)*.52+noise(t,6002,12809)*.59)*envelope(t,.003,.48)
            place(drums,offset,cym,.135,.14)
        # Horn and low tremolo strings for Avar.
        t=time(2.224)
        f=hz(base)
        z=np.zeros_like(t)
        for j in range(1,11):
            z+=osc(f*j,t+.00011*osc(4.44,t),j*.16)/(j**.856)
        z=np.tanh(z)*smooth(t,0,.26)*(1-smooth(t,1.31,2.21))
        place(boss,offset,z,.316,-.24)
        if i%2==0:place(boss,offset+1,bowed(base+19,2.46,True),.169,.375)
        for j in range(8):
            y=lyre(base+[0,0,12,7,0,0,7,12][j],.48,True)
            place(boss,offset+j*.5,y,.131,-.167)
        for j in (0,1.5,2.5,3):
            place(boss,offset+j,drum(47 if j==0 else 76),.274,.174)
    for name,bus,level,amt in (('oath',theme,.13,.394),('war',drums,.123,.16),('avar',boss,.115,.246)):
        for ch in range(2):
            bus[:,ch]=reverb(bus[:,ch],1.763,amt,True)
        ogg(name,bus,level)

if __name__=="__main__":
    effects()
    ambience()
    score()
