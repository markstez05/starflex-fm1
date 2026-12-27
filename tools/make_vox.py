# the choir: one cycle of a sung vowel every three semitones, built from the resonances of a voice (formants), not from a recording
import numpy as np
F={0:[(330,70,0),(760,90,-13),(2650,160,-34),(3500,200,-38)],1:[(470,80,0),(850,100,-8),(2800,170,-24),(3500,200,-28)],2:[(790,95,0),(1180,110,-5),(2850,170,-17),(3600,220,-21),(4600,260,-30)]}
rng=np.random.RandomState(4);ph=rng.rand(80)*2*np.pi;Z=17;o=[]
for z in range(Z):
    f0=440*2**((36+z*3-69)/12)
    for v in range(3):
        y=np.zeros(128);t=np.arange(128)/128
        for h in range(1,49):
            f=h*f0
            if f>9000:break
            a=sum(10**(g/20)/np.sqrt(1+((f-c)/(b*1.6))**2) for c,b,g in F[v])*h**-.35+(.10 if h==1 else 0);y+=a*np.sin(2*np.pi*h*t+ph[h])
        y/=np.sqrt(np.mean(y**2));y=np.clip(y*.30,-1,1);y=np.append(y,y[0]);o+=list(np.round(y*32000).astype(int))
open('vox.h','w').write('static const short VT_[%d*3*129]={%s};\n'%(Z,','.join(map(str,o))));print('vox bytes',len(o)*2)
