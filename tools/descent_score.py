"""Generate the new world music, soundscapes and gameplay cues for The Descent.

The two new arrangements share 24 bars with the percussion and guardian parts
in score.py. They run in phase so moving to another region can happen on any beat.
"""
from score import (np, sr, time, hz, effect, ogg, noise, bp, osc, bend, boom,
                   envelope, resonators, hit, smooth, swish, reverb, rng, tau)


def effects():
    # A two-part call and response: offer, then take a blessing.
    for name, notes, stride in (
        ('offer', [62,69,74,77,81], .072),
        ('accept', [57,69,74,81,86], .036),
        ('draw', [84,81,79,77], .037),
        ('ready', [74,81,86], .092),
        ('trade', [69,74,77], .064),
        ('heal', [65,72,77], .091)
    ):
        t=time(1.11)
        sound=swish(t,-.03,.153)*.119
        for i,k in enumerate(notes):
            u=np.maximum(0,t-stride*i)
            f=hz(k)
            sound+=(.72+i*.07)*resonators(u,f,.234,[1,1.006,2.01,2.973,4.7],.008)
        effect(name,sound,.48,.41)
    t=time(1.57)
    entrance=boom(t,47)*1.8+swish(t,-.025,.63)*1.24
    entrance+=.52*bend(t,76,281,.63)*envelope(t,.21,.516)
    entrance+=.57*noise(t,42,110)*envelope(t,.026,.26)
    entrance+=resonators(t,hz(57),.48,[.5,1,1.5,2,2.5],.15)
    effect('unseal',entrance,.76,.53)
    effect('travel',np.roll(entrance,4100)*.717+swish(t,-.013,.29)*1.64,.71,.36)
    t=time(1.95)
    chorus=.68*bend(t,103,55,.56)*envelope(t,.124,.62)
    for k in (38,45,50,53,57,62):
        f=hz(k)
        chorus+=.37*np.tanh(osc(f,t)+.39*osc(f*2.013,t))*envelope(t,.183,.522)
    effect('arrival',chorus+boom(t,41)*.881+swish(t,-.03,.28)*.55,.69,.38)
    effect('ascend',1.31*boom(t,65)+.39*swish(t,.022,.298)+
           .347*noise(t,83,243)*envelope(t,.032,.241)+
           resonators(t,hz(62),.484,[1,1.506,2,2.5,3],.089),.79,.448)
    t=time(.72)
    cracks=np.zeros_like(t)
    for j in range(10):
        u=np.maximum(0,t-rng.uniform(.002,.155))
        cracks+=noise(t,1290,7737)*envelope(u,.00014,.0055)*rng.uniform(.24,1.24)
    effect('arc',cracks*.78+noise(t,131,416)*envelope(t,.002,.091)+
           .56*bend(t,2001,132,.037)*envelope(t,.002,.09),.73,.239)
    effect('frost',cracks*.361+swish(t,.014,.196)*.379+
           resonators(t,1334,.136,[1,1.21,1.34,2,2.7],.008),.604,.326)
    effect('blaze',boom(t,63)+.529*noise(t,213,638)*envelope(t,.011,.179)+
           .361*swish(t,.031,.18),.64,.21)
    effect('shade',.64*swish(t,-.04,.214)+.29*bend(t,1145,221,.156)*envelope(t,.056,.117),.482,.469)
    effect('wardbreak',cracks+hit(t,250)+.76*resonators(t,466,.143,[1,1.62,2.3,4.3]),.826,.291)
    t=time(.471)
    effect('coins',resonators(t,1568,.074,[1,1.004,2.128,3.257])+
           .64*resonators(np.maximum(0,t-.046),2093,.082,[1,1.008,2.46,3.67]),.41,.138)
    pots=hit(t,204)
    for i in range(18):
        x=np.maximum(0,t-rng.uniform(.006,.185))
        pots+=resonators(x,rng.uniform(544,2222),.043,[1,2.38,4.11])*rng.uniform(.08,.422)
    effect('urn',pots,.61,.173)
    effect('thorn',hit(t,530)*.42+resonators(t,716,.041,[1,1.87,2.355],.001),.39,.18)


def regions():
    # Both arrangements have a natural loop point on the downbeat.
    length=48*sr
    deep=np.zeros((length,2))
    sky=np.zeros_like(deep)

    def put(bus,at,note,gain,pan=0):
        i=int(at*.5*sr)%length
        part=note[:,None]*gain*np.sqrt([[.5-pan*.5,.5+pan*.5]])
        n=min(length-i,len(part))
        bus[i:i+n]+=part[:n]
        bus[:len(part)-n]+=part[n:]

    def chime(key):
        t=time(2.84)
        f=hz(key)
        glass=resonators(t,f,.82,[1,1.005,2.02,3.01,3.591,6.439],.012)
        glass+=.107*noise(t,2000,5300)*envelope(t,.001,.012)
        return glass*(1-smooth(t,2.15,2.838))

    def breath(key,span):
        f=hz(key)
        t=time(span+.69)
        phase=t+.000239*osc(4.44,t+.0024*osc(3.21,t))
        v=.71*osc(f,phase)+.28*osc(f*2.004,phase)+.11*osc(f*3,phase)+.042*noise(t,f*2,2980)
        return v*smooth(t,0,.146)*(1-smooth(t,span*.71,span+.637))

    def choir(key,span,vibrato):
        # Slightly different vibrato, formants and breath for each voice.
        t=time(span+.421)
        f=hz(key)
        out=np.zeros_like(t)
        phase=t+.000213*osc(vibrato,t,rng.uniform(-1,1))
        for j in range(1,12):
            freq=f*j
            formant=(.7*np.exp(-((freq-670)/238)**2)+.32*np.exp(-((freq-1326)/355)**2)+
                     .13*np.exp(-((freq-2400)/326)**2))
            out+=osc(freq,phase,rng.uniform(-2,2))*(.36+formant)/j**.884
        return out*smooth(t,0,.316)*(1-smooth(t,span*.731,span+.399))

    chords=[38,38,39,38,34,36,39,33,38,38,41,39,34,36,39,33,38,39,38,36,34,31,33,33]
    rise=[62,65,67,69,65,63,62,61,62,69,72,70,65,67,63,61,69,70,65,63,62,58,57,61]
    for i,(root,high) in enumerate(zip(chords,rise)):
        at=i*4
        for j,p in enumerate((-.54,.32)):
            note=choir(root+12*j,2.37,3.86+j*.75)
            put(deep,at-.35,note,.231,p)
            put(sky,at-.29,note,.337,p)
        put(deep,at+.19,chime(root+24),.135,-.42)
        for j in range(4):
            if (i+j)%3!=0:
                put(deep,at+1.25+j*.64,chime(high+[0,7,12,7][j]),.069-(j*.007),.63-.342*j)
        if i%2==0:
            put(deep,at+.49,breath(high+7,2.47),.157,.19)
            put(deep,at+6,breath(rise[i+1],.71),.124,-.19)
        for j in range(4):
            key=root+[12,19,24,31][j]
            put(sky,at+j*.51,chime(key),.069,-.46+.3*j)
            put(sky,at+j*.517+2,chime(key-(12 if j>1 else 0)),.038,.68-.36*j)
        put(sky,at+.328,choir(high,1.77,4.37),.182,-.22)
        put(sky,at+.437,choir(high-12,1.68,5.08),.151,.41)
        if i%4==3:
            put(sky,at+1.9,breath(high+12,1.01),.132,.28)
        t=time(.79)
        throb=boom(t,46)*.48+resonators(t,hz(root),.179,[1,2.011,3.004,4],.011)*.72
        for moment in [0,.75,1.5,2,3]:
            put(sky,at+moment,throb,.157 if moment==0 else .081,.186)
    for name,bus,level,wet in (('abyss',deep,.129,.511),('eclipse',sky,.135,.337)):
        for ch in range(2):
            bus[:,ch]=reverb(bus[:,ch],2.74,wet,True)
        ogg(name,bus,level)

    t=time(16)
    tide=[]
    wind=[]
    env=smooth(t,0,.195)*(1-smooth(t,15.79,16))
    for ch in (-1,1):
        z=.616+.172*osc(.25,t,ch*.77)+.137*osc(.125,t,-ch*.49)
        wash=noise(t,67,349)+.34*noise(t,450,3822)
        waves=wash*z+.37*noise(t,34,98)
        for _ in range(180):
            at=int(sr*rng.uniform(.1,15.74))
            u=time(.186)
            waves[at:at+len(u)]+=.303*bend(u,rng.uniform(166,790),rng.uniform(985,1559),.041)*envelope(u,.003,.024)
        tide.append(waves*env)
        air=noise(t,108,297)*z+noise(t,27,73)*.48+noise(t,1991,5991)*.056
        for j in range(13):
            at=int(sr*rng.uniform(0,14.2))
            u=time(1.7)
            air[at:at+len(u)]+=.298*resonators(u,hz(rng.choice([74,81,86])),.29,[1,1.008,2.124],.014)
        wind.append(air*env)
    ogg('falls',np.stack(tide,axis=-1),.065)
    ogg('breeze',np.stack(wind,axis=-1),.064)


if __name__=="__main__":
    effects()
    regions()
