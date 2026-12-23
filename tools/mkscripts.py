"""Writes analysis/<mode>.txt: pad scripts from boot to each main menu entry (reached at about 32 s), then A every 3 s."""
skip=[]; t=8.0
while t<20: skip.append((t,'START')); t+=1.7
skip+=[(22,'START'),(25,'START')]
for n,name in enumerate(('exhib','free','mini','career','editor','options')):
    l=list(skip); t=31.0
    for i in range(n): l.append((t,'DOWN')); t+=.5
    t=35.0
    while t<100: l.append((t,'A')); t+=3
    open('analysis/'+name+'.txt','w').write(''.join('%.2f %.2f %s\n'%(a,a+.15,b) for a,b in l))
