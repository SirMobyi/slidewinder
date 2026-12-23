"""Plays every key on both harps at two velocities and fails on noise, wrong pitch, bad levels or NaN. usage: check_audio.py <host> <plugin binary>"""
import sys,subprocess,numpy as np
HOST,BIN=sys.argv[1:3];SR=44100;KEYS=list(range(48,99));bad=[]
def run(ev,end):
    ev=sorted(ev,key=lambda e:(e[0],'pfn'.index(e[1])));open('build/in.txt','w').write(''.join('%f %s %g %g\n'%e for e in ev)+f'{end} x 0 0\n')
    print(subprocess.run([HOST,BIN,'build/in.txt','build/out.raw',str(SR)],capture_output=True,text=True,check=True).stdout.strip());return np.fromfile('build/out.raw','f4').reshape(-1,2)
for harp in(0,1):
    for vel in(.5,.8):
        ev=[(0,'p',0,harp)]+[(0,'p',i,0) for i in(3,4,5,6,11)]                      # no air, scoop, hands, vibrato or room
        for i,n in enumerate(KEYS):ev+=[(i+.02,'n',n,vel),(i+.9,'f',n,0)]
        x=run(ev,len(KEYS))
        if not np.isfinite(x).all():bad.append('NaN')
        m=x.mean(1);worst=0;lv=[];cl=[]
        for i,n in enumerate(KEYS):
            y=m[int((i+.35)*SR):int((i+.85)*SR)];y=y-y.mean();g=440*2**((n-69)/12);p=SR/g;z=np.fft.irfft(abs(np.fft.rfft(y,1<<17))**2)
            for K in(4,16,48):
                a=int(K*p*(1-.35/K));b=int(K*p*(1+.35/K))+2;k=a+z[a:b].argmax();u,v,w=z[k-1:k+2];p=(k+.5*(u-w)/(u-2*v+w))/K
            k4=int(round(4*p));clarity=z[k4]/z[0]*len(y)/(len(y)-k4);c=1200*np.log2(SR/p/g);l=20*np.log10(y.std()+1e-9);lv.append(l);cl.append(clarity);worst=max(worst,abs(c))
            if abs(c)>15:bad.append(f'harp {harp} key {n} is {c:.0f} cents off')
            if clarity<.8:bad.append(f'harp {harp} vel {vel} key {n} sounds like noise ({clarity:.2f})')
            if not -40<l<-10:bad.append(f'harp {harp} key {n} level {l:.0f} dB')
        print(f'harp {harp} vel {vel}: worst pitch error {worst:.1f} cents, lowest clarity {min(cl):.2f}, level {min(lv):.0f} to {max(lv):.0f} dB')
x=run([(0,'p',11,0)]+[(.1+i*.02,'n',48+i,.9) for i in range(40)]+[(2+i*.02,'f',48+i,0) for i in range(40)],5)   # 40 overlapping notes
if abs(x).max()>=1:bad.append('clips')
if abs(x[int(4.5*SR):]).max()>1e-4:bad.append('stuck note')
print('\n'.join(bad) or 'all audio checks passed');sys.exit(bool(bad))
