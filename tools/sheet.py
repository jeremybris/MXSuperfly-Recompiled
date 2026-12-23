"""Contact sheet of analysis/<name>-<seconds>.png. usage: sheet.py <name> <seconds,seconds,...> [columns]"""
import sys,os
from PIL import Image, ImageDraw
n=sys.argv[1]; c=int(sys.argv[3]) if len(sys.argv)>3 else 3
f=[(t,'analysis/%s-%s.png'%(n,t)) for t in sys.argv[2].split(',')]; f=[x for x in f if os.path.exists(x[1])]
if not f: sys.exit('no images')
w,h=640,480; s=Image.new('RGB',(w*c,h*((len(f)+c-1)//c)))
for i,(t,p) in enumerate(f):
    im=Image.open(p).convert('RGB'); im.thumbnail((w,h)); s.paste(im,(i%c*w,i//c*h)); ImageDraw.Draw(s).text((i%c*w+6,i//c*h+4),t,fill=(255,255,0))
s.save('analysis/%s-sheet.png'%n); print(len(f),s.size)
