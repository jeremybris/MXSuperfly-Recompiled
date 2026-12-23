"""Level of each second of a sound capture's mix. usage: soundstat.py <mix.wav>"""
import sys,struct,array,math
b=open(sys.argv[1],'rb').read(); i=b.find(b'fmt '); fmt,ch,rate,_,al,bits=struct.unpack_from('<HHIIHH',b,i+8); raw=b[b.find(b'data')+8:]
a=array.array('f' if bits==32 else 'h'); a.frombytes(raw[:len(raw)//al*al]); k=1 if bits==32 else 32768
n=len(a)//ch; print(ch,'channels',rate,'Hz',bits,'bit',round(n/rate,1),'s')
for c in range(ch):
    s=a[c::ch]; print('channel',c,'peak %.3f'%(max(max(s),-min(s))/k),'full scale %.5f'%(sum(1 for v in s if abs(v)>=.999*k)/n),'RMS',' '.join('%.3f'%(math.sqrt(sum(v*v for v in s[t:t+rate:7])/(rate/7))/k) for t in range(0,n-rate,rate)))
    z=sum(1 for x,y in zip(s,s[1:]) if (x<0)!=(y<0)); print('   zero crossings/s',round(z/(n/rate)))
