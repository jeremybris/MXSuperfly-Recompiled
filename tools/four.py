"""Puts four contact sheets into analysis/all.png. usage: four.py <name> <name> <name> <name>"""
import sys
from PIL import Image
s=Image.new('RGB',(1920,1440))
for k,n in enumerate(sys.argv[1:5]): s.paste(Image.open('analysis/%s-sheet.png'%n).resize((960,720)),(960*(k%2),720*(k//2)))
s.save('analysis/all.png')
